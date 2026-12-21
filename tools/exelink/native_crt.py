# SPDX-License-Identifier: MIT
"""Order the native runtime tail and its archive retention roots."""
from collections import defaultdict
import csv
from itertools import pairwise, product
from pathlib import Path, PureWindowsPath
from typing import NamedTuple

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import (CLASS_WEAK_EXTERNAL, REL_DIR32, SCN_CNT_INITIALIZED_DATA, SCN_LNK_COMDAT, SCN_LNK_INFO,
                     SCN_LNK_REMOVE, read_symbols, section_alignment, set_alignment, set_section_names)
from crt_ident import archive_entries, code_sections
from imports_native import THUNK
from native_crt_readonly import readonly_blocks, stage_readonly


# LINK sorts these after the game's plain .text and before its .text$mmx.
GROUPS = tuple(f".text${major}{minor}" for major, minor in
               product("0123456789abcdefghijk", "0123456789abcdefghijklmnopqrstuvwxyz"))
PROGRAM_TAIL = ".text$0"


def subsection_order(layout, *, plain_tail=False, natural=False):
    """Assign import and runtime groups, preserving individual labels for diagnostics."""
    if layout.get("schema") != 1 or layout["unnamed_thunks"]:
        raise ValueError("invalid CRT tail layout")
    base = int(layout["tail_start"], 16)
    sections = layout["sections"]
    thunks = [(int(row["addr"], 16), row["name"]) for row in layout["thunks"]
              if plain_tail or int(row["addr"], 16) >= base]
    jumps = {addr for addr, _ in thunks}
    addresses = [int(row["addr"], 16) for row in sections] + [addr for addr in jumps if addr >= base]
    if ((not natural and len(addresses) > len(GROUPS)) or len(set(addresses)) != len(addresses)
            or any(addr < base for addr in addresses) or len(jumps) != len(thunks)
            or len({name for _, name in thunks}) != len(thunks)):
        raise ValueError("invalid CRT tail order")
    if natural:
        # Validate the stock member and thunk inventory without assigning an order.
        return sections, {name: (addr, ".text") for addr, name in thunks}, None
    labels = dict(zip(sorted(addresses), GROUPS))
    if plain_tail:
        # LINK extracts one member per jump. Only separate runs interrupted by CRT code.
        for address in sorted(jumps):
            if address < base:
                labels[address] = ".text"
            elif address - len(THUNK) >= base and address - len(THUNK) in jumps:
                labels[address] = labels[address - len(THUNK)]
    return sections, {name: (addr, labels[addr]) for addr, name in thunks}, labels


def group_member_code(sections, labels):
    """Let LINK keep adjacent byte-aligned sections in archive member order."""
    ordered = sorted(sections, key=lambda r: int(r["addr"], 16))
    for previous, row in pairwise(ordered):
        start, address = int(previous["addr"], 16), int(row["addr"], 16)
        if (previous["library"] == row["library"]
                and previous["member_index"] == row["member_index"]
                and previous["section"] < row["section"]
                and previous["align"] == row["align"] == 1
                and start + previous["len"] == address):
            labels[address] = labels[start]


def write_archive(source, destination, edit, *, verify_only=False):
    """Rewrite equal-size payloads, keeping both archive indexes valid byte for byte."""
    original = source.read_bytes()
    data = None
    for index, (name, start, end) in enumerate(archive_entries(original)):
        member = original[start:end]
        body = edit(index, name, member)
        if body == member:
            continue
        if verify_only:
            raise ValueError(f"{source.name}({name}): expected an unmodified runtime member")
        if data is None:
            data = bytearray(original)
        if len(body) != end - start:
            raise ValueError(f"{source.name}({name}): reordered archive member changed size")
        data[start:end] = body
    if data is None:
        return source
    destination.write_bytes(data)
    return destination


def runtime_alignments(rows, read_retail):
    """Check the alignment fill at the boundary between LIBCMT and COMSUPP."""
    entry = "?_com_issue_error@@YGXJ@Z"
    by_symbol = {name: row for row in rows for name, offset in row["symbols"] if offset == 0}
    if entry not in by_symbol or read_retail is None:
        return {}
    row, previous = by_symbol[entry], by_symbol["_abort"]
    address = int(row["addr"], 16)
    end = int(previous["addr"], 16) + previous["len"]
    alignment = 16
    if (row["library"].casefold() != "comsupp.lib" or not 0 < address - end < alignment
            or address != ((end + alignment - 1) & ~(alignment - 1))
            or read_retail(end, address - end) != b"\xcc" * (address - end)):
        raise ValueError("unexpected alignment between LIBCMT and COMSUPP")
    return {address: alignment}


WRITABLE_START = 0x0087BE90
WRITABLE_END = 0x0087DD88


class WritableBlock(NamedTuple):
    member: str
    section: int
    address: int
    size: int
    previous_end: int
    alignment: int
    subsection: str
    align_plain: bool = False


def writable_blocks(path, read_retail, *, common_layout=False, root_order=None):
    """Order the verified LIBCMT and COMSUPP writable contributions."""
    with path.open(newline="", encoding="ascii") as source:
        rows = sorted(csv.DictReader(source), key=lambda row: int(row["address"], 16))
    blocks = defaultdict(dict)
    keep_manifest = root_order in ("name", "callbacks")
    # Plain .data matches through strftime; grouping wincrt0 would shift mlock's __locktable.
    # With manifest roots, pow is the first member out of order (fpinit keeps its boundary).
    first_grouped = "pow.obj" if keep_manifest else "wincrt0.obj"
    # Only the full REF manifest pulls the console members ahead of COMSUPP.
    if root_order == "address":
        first_grouped = "getch.obj"
    elif root_order == "natural":
        first_grouped = None
    plain = common_layout
    previous = None
    cursor = WRITABLE_START
    for index, row in enumerate(rows):
        address, size = int(row["address"], 16), int(row["size"])
        library = row["library"].casefold()
        identity = (int(row["member_index"]), int(row["section"]))
        alignment = 16 if index == 0 else next(
            (n for n in (1, 2, 4, 8, 16) if (cursor + n - 1) & -n == address), None)
        if (size <= 0 or not cursor <= address < address + size <= WRITABLE_END
                or alignment is None or identity in blocks[library]
                or read_retail(cursor, address - cursor) != bytes(address - cursor)):
            raise ValueError("invalid CRT writable block or alignment gap")
        member = row["member"].casefold()
        if member == first_grouped:
            plain = False
        # With address-ordered roots the two console members already arrive
        # in order. Keep their run together after COMSUPP. In diagnostic
        # links rely on section order only within the same archive member.
        if plain:
            subsection = ".data"
        elif root_order == "address" and common_layout:
            subsection = ".data$c"
        elif (previous is None or previous[:2] != (library, identity[0])
              or previous[2] >= identity[1]):
            subsection = f".data${index:02x}"
        previous = (library, *identity)
        blocks[library][identity] = WritableBlock(
            member, identity[1], address, size, cursor, alignment, subsection,
            align_plain=plain and keep_manifest and member == "fpinit.obj")
        cursor = address + size
    if ((plain and first_grouped is not None) or not rows or int(rows[0]["address"], 16) != WRITABLE_START
            or cursor != WRITABLE_END or len(rows) > 256):
        raise ValueError("incomplete CRT writable layout")
    return blocks


def stage_writable(body, member, blocks, names, read_retail):
    """Check every archived payload, including those LINK places without edits."""
    obj = CoffObject(body)
    for block in blocks:
        if (PureWindowsPath(member).name.casefold() != block.member
                or not 1 <= block.section <= len(obj.sections)):
            raise ValueError(f"{member}: unexpected CRT writable member")
        section = obj.sections[block.section - 1]
        if (section.name != ".data" or not section.flags & SCN_CNT_INITIALIZED_DATA
                or len(section.data) != block.size):
            raise ValueError(f"{member}: unexpected CRT writable section")
        expected = bytearray(read_retail(block.address, block.size))
        for reloc in section.relocs:
            if reloc.type != REL_DIR32 or reloc.offset + 4 > block.size:
                raise ValueError(f"{member}: unexpected CRT writable relocation")
            expected[reloc.offset:reloc.offset + 4] = section.data[reloc.offset:reloc.offset + 4]
        if expected != section.data:
            raise ValueError(f"{member}: CRT writable payload differs from retail")
        compiled = section_alignment(body, block.section)
        alignment = max(block.alignment, compiled)
        if (block.previous_end + alignment - 1) & -alignment != block.address:
            raise ValueError(f"{member}: CRT writable section cannot reproduce the retail spacing")
        if block.subsection != section.name:
            names[block.section] = block.subsection
        if alignment != compiled and (block.subsection != section.name or block.align_plain):
            body = set_alignment(body, block.section, alignment)
    return body


def data_references(obj, refs):
    """Collect table edges and return pointers kept by extracting this member."""
    definitions = defaultdict(list)
    for symbol in obj.symbols:
        if symbol.storage == STORAGE_EXTERNAL and symbol.section > 0:
            definitions[symbol.section].append(symbol.name)

    required = set()
    for section in obj.sections:
        if not (section.name in (".data", ".rdata", ".xdata$x") or section.name.startswith(".CRT$")):
            continue
        if not section.flags & SCN_CNT_INITIALIZED_DATA or section.flags & (SCN_LNK_INFO | SCN_LNK_REMOVE):
            continue
        targets = {obj.by_index[r.symbol].name for r in section.relocs
                   if r.type == REL_DIR32 and r.offset + 4 <= len(section.data)
                   and obj.by_index[r.symbol].storage in (STORAGE_EXTERNAL, CLASS_WEAK_EXTERNAL)}
        if section.flags & SCN_LNK_COMDAT:
            # A referenced table can point at another table before reaching
            # the handler. Follow only edges shared by all copies of its key.
            for name in definitions[section.number]:
                refs.setdefault(name, targets.copy()).intersection_update(targets)
        else:
            required.update(targets)
    return required


class RuntimeReferences:
    """Live edges and the order in which runtime code requests other archive members."""

    def __init__(self):
        self.edges = {}
        self.requests = {}
        self.defaults = defaultdict(set)

    def collect_defaults(self, body, obj):
        """Record only weak fallbacks defined by this same runtime member."""
        from verify_vtable import parse_coff_bytes, resolve_symbol

        weak = [s for s in obj.symbols if s.storage == CLASS_WEAK_EXTERNAL]
        if not weak:
            return
        _, _, symbols, auxiliary = parse_coff_bytes(body)
        local = {s.name for s in obj.symbols if s.storage == STORAGE_EXTERNAL and s.section > 0}
        for symbol in weak:
            target, defaults = resolve_symbol(symbols, auxiliary, symbol.index, allow_library_defaults=True)
            name = target["name"] if (defaults == [symbol.name] and target["name"] in local
                                      and symbol.name not in local) else None
            self.defaults[symbol.name].add(name)

    def resolve_defaults(self, objects, exports):
        """A project definition or library export wins over SEARCH_LIBRARY."""
        candidates = {name for name, targets in self.defaults.items()
                      if len(targets) == 1 and None not in targets and name not in exports}
        for path in objects:
            if not candidates:
                return
            # Another weak record can supply a different default too.
            candidates.difference_update(name for _, name, _, _, storage, _ in read_symbols(path.read_bytes())
                                         if storage in (STORAGE_EXTERNAL, CLASS_WEAK_EXTERNAL))
        for name in candidates:
            self.edges.setdefault(name, self.defaults[name])

    def deferred_roots(self, anchors):
        # LINK scans the undefined symbols of each extracted object in COFF
        # symbol order, which can differ from the order of call instructions.
        # A final run of members can follow the explicit roots on the next
        # scan if earlier objects request them in exactly that order.
        plain = list(anchors)
        first = {}
        for index, key in enumerate(plain):
            for position, name in enumerate(self.requests[key]):
                first.setdefault(name, (index, position))

        limit = (len(plain), 0)
        last_source = -1
        for index in reversed(range(len(plain))):
            name = anchors[plain[index]]
            request = first.get(name)
            if request is None or request >= limit:
                break
            last_source = max(last_source, request[0])
            if last_source >= index:
                break
            yield name
            limit = request


def stage_runtime(archive, directory, rows, labels, alignments, *, writable=(), readonly=(),
                  read_retail=None, retained=(), verify_only=False, code_refs=None):
    members = {}
    for row in rows:
        if row["library"].casefold() == archive.name.casefold():
            members.setdefault(row["member_index"], []).append(row)

    writable_by_member = defaultdict(list)
    for (index, _), block in dict(writable).items():
        writable_by_member[index].append(block)

    retained = dict(retained)
    readonly_by_member = dict(readonly)
    def order_member(index, name, body):
        # Only the catalogued contributions need a LINK subgroup. Leave
        # unselected code in its original section, even in a mixed member.
        code = {s["index"]: s for s in code_sections(body)} if index in members else {}
        names = {}
        names.update(retained.pop(index, {}))
        original = None
        if code_refs is not None and index in members:
            original = CoffObject(body)
            required = data_references(original, code_refs.edges)
            code_refs.collect_defaults(body, original)
            library = archive.name.casefold()
            if labels is not None and (library == "comsupp.lib" or
                                       all(labels[int(row["addr"], 16)] == ".text" for row in members[index])):
                code_refs.requests[library, index] = [
                    s.name for s in original.symbols
                    if s.storage == STORAGE_EXTERNAL and s.section == 0 and not s.value
                ]
        for row in members.pop(index, ()):
            section = code.get(row["section"])
            if (row["member"] != name or section is None or
                    (section["size"], section["align"], section["comdat"]) !=
                    (row["len"], row["align"], row["comdat"]) or
                    [(symbol, offset) for symbol, offset, external in section["symbols"] if external] !=
                    [tuple(symbol) for symbol in row["symbols"]]):
                raise ValueError(f"{archive.name}({name}): CRT layout does not match archive section {row['section']}")
            if code_refs is not None and row["symbols"]:
                root = min(row["symbols"], key=lambda item: item[1])[0]
                targets = {name for _, name in section["calls"] + section["pointers"]}
                # Every retained function extracts its member's ordinary
                # data, including its startup and shutdown callbacks.
                targets.update(required)
                code_refs.edges.setdefault(root, targets).intersection_update(targets)
            address = int(row["addr"], 16)
            if labels is not None and labels[address] != ".text":
                names[section["index"]] = labels[address]
            else:
                if original is None:
                    original = CoffObject(body)
                if original.sections[section["index"] - 1].name != ".text":
                    raise ValueError(f"{name}: expected plain CRT code")
            if address in alignments:
                body = set_alignment(body, section["index"], alignments[address])
        if blocks := writable_by_member.pop(index, ()):
            body = stage_writable(body, name, blocks, names, read_retail)
        if blocks := readonly_by_member.pop(index, ()):
            body = stage_readonly(body, name, blocks, names, read_retail)
        return set_section_names(body, names) if names else body

    staged = write_archive(archive, directory / archive.name, order_member, verify_only=verify_only)
    if members or writable_by_member or readonly_by_member or retained:
        raise ValueError(f"{archive.name}: CRT layout names absent archive members")
    return staged


def verified_imports(archives, thunks):
    """Check the generated archives in place, including every interior label."""
    seen = set()

    def verify_member(name, body):
        sections = CoffObject(body).sections
        for section in code_sections(body):
            entries = sorted((offset, symbol) for symbol, offset, external in section["symbols"] if external)
            start = thunks.get(entries[0][1]) if entries else None
            if (start is None or section["align"] != 2 or section["data"] != THUNK * len(entries)
                    or sections[section["index"] - 1].name != start[1]):
                raise ValueError(f"{name}: unexpected CRT import thunk")
            for index, (offset, symbol) in enumerate(entries):
                target = thunks.get(symbol)
                if (target is None or symbol in seen or offset != index * len(THUNK)
                        or target[0] != start[0] + offset):
                    raise ValueError(f"{name}: CRT import thunk layout differs at {symbol}")
                seen.add(symbol)

    for path in archives:
        raw = path.read_bytes()
        for name, start, end in archive_entries(raw):
            verify_member(name, raw[start:end])
    if missing := thunks.keys() - seen:
        raise ValueError("CRT import thunks absent from archives: " + ", ".join(sorted(missing)))
    return archives


def stage_program_tail(layout, objects, imports, directory, rows, reference, *, plain=False):
    """Keep the last VQA body and the first import run in the same LINK group."""
    program = next((path for path in imports if path.name == "native-program-thunks.obj"), None)
    assembly = next((path for path in objects if path.name == "vqa_uncomp.obj"), None)
    if plain and (assembly is None or program is not None):
        raise ValueError("expected plain VQA tail with archived program imports")
    if not plain and (program is None or assembly is None):
        return objects

    start = int(layout["tail_start"], 16)
    early = sorted((int(row["addr"], 16), row["name"])
                   for row in layout["thunks"] if int(row["addr"], 16) < start)
    if not early or any(address != start - n * len(THUNK)
                        for n, (address, _) in enumerate(reversed(early), 1)):
        raise ValueError("noncontiguous program import run")
    if not plain:
        program_data = program.read_bytes()
        thunks = code_sections(program_data)
        sections = CoffObject(program_data).sections
        if len(early) != len(thunks) or any(
                sections[section["index"] - 1].name != PROGRAM_TAIL
                or section["data"] != THUNK or section["align"] != 2
                or [(name, offset) for name, offset, external in section["symbols"] if external] != [(name, 0)]
                for (_, name), section in zip(early, thunks)):
            raise ValueError("program import run differs from the CRT layout")

    from hybrid import Retail

    entry = "_OLD_VQA_LCW_Uncompress"
    address, = [row["address"] for row in rows if row["symbol"] == entry
                and row["source"] == "src/vqa_uncomp.asm"]
    assembly_data = assembly.read_bytes()
    tail, = [section for section in code_sections(assembly_data) if (entry, 0, True) in section["symbols"]]
    if (address % 16 or tail["align"] != 16 or address + tail["size"] != early[0][0]
            or tail["data"] != Retail(reference).fill(address, tail["size"])):
        raise ValueError("final VQA code contribution does not end at the retail import run")

    if plain:
        if CoffObject(assembly_data).sections[tail["index"] - 1].name != ".text":
            raise ValueError("expected plain VQA code")
        return objects
    staged_assembly = directory / assembly.name
    staged_assembly.write_bytes(set_section_names(assembly_data, {tail["index"]: PROGRAM_TAIL}))
    return [staged_assembly if path == assembly else path for path in objects]


def archive_code_order(rows, labels, boundary):
    """Keep the first LIBCMT scan and the contiguous COMSUPP run in .text."""
    comsupp_end = boundary
    previous = None
    last_section = {}
    previous_end = previous_library = label = None
    for row in sorted(rows, key=lambda row: int(row["addr"], 16)):
        address = int(row["addr"], 16)
        library = row["library"].casefold()
        member = library, row["member_index"]
        if member in last_section and (previous != member or row["section"] <= last_section[member]):
            raise ValueError("CRT code does not follow archive member order")
        previous = member
        last_section[member] = row["section"]
        if address < boundary:
            if library != "libcmt.lib":
                raise ValueError("unexpected member before COMSUPP")
            if labels is not None:
                labels[address] = ".text"
        elif library == "comsupp.lib" and address == comsupp_end:
            # OLDNAMES before COMSUPP lets LINK supply the verified alignment gap.
            comsupp_end += row["len"]
            if labels is not None:
                labels[address] = ".text"
        elif labels is not None:
            # For grouped REF code, split at alignment gaps or LINK aligns
            # the whole run to its strictest member. NOREF stays in .text.
            if library != previous_library or address != previous_end:
                label = labels[address]
            labels[address] = label
            previous_library = library
            previous_end = address + row["len"]


def stage(layout, runtime, imports, directory, *, reference=None, code_groups=None, writable_layout=None, readonly_layout=None,
          order_bss=False, root_order=None, direct_sdk=False, data_roots=None, plain_tail=False,
          stock_imports=False, code_refs=None, no_icf=False):
    """Stage verified archive copies and collect data-only roots for address-ordered links."""
    sections, thunks, labels = subsection_order(layout, plain_tail=plain_tail,
                                                natural=plain_tail and root_order == "natural")
    known = {path.name.casefold() for path in runtime}
    if {row["library"].casefold() for row in sections} - known:
        raise ValueError("CRT layout names an archive outside the link")
    directory = Path(directory)
    directory.mkdir(parents=True, exist_ok=True)
    read_retail = None
    if reference is not None:
        from hybrid import Retail

        read_retail = Retail(reference).fill
    if order_bss and (read_retail is None or {"libcmt.lib", "comsupp.lib"} - known):
        raise ValueError("CRT BSS requires both runtime archives and the retail executable")
    alignments = runtime_alignments(sections, read_retail)
    address_order = root_order in ("address", "natural")
    if address_order and (not order_bss or (root_order == "address" and data_roots is None)):
        raise ValueError("CRT address order requires the complete data layout")
    if plain_tail:
        if not address_order or len(alignments) != 1:
            raise ValueError("plain CRT code requires ordered members and a verified COMSUPP boundary")
        archive_code_order(sections, labels, next(iter(alignments)))
        if code_groups is not None and labels is not None:
            for row in sections:
                key = row["library"].casefold(), row["member_index"]
                label = labels[int(row["addr"], 16)]
                if key[0] == "libcmt.lib" and label != ".text":
                    if code_groups.setdefault(key, label) != label:
                        raise ValueError("CRT member spans different code groups")
        # LINK already aligns the end of the first archive scan.
        alignments = {}
    elif no_icf:
        # Sharing a group can change which identical COMDAT survives folding.
        group_member_code(sections, labels)
    writable = {}
    if writable_layout is not None:
        if read_retail is None:
            raise ValueError("CRT writable order requires the retail executable")
        writable = writable_blocks(writable_layout, read_retail, common_layout=order_bss,
                                   root_order=root_order)
        if writable.keys() - known:
            raise ValueError("CRT writable layout names an archive outside the link")
    readonly = {}
    if readonly_layout is not None:
        if read_retail is None:
            raise ValueError("CRT read-only order requires the retail executable")
        readonly = readonly_blocks(readonly_layout, read_retail, root_order=root_order,
                                   common_layout=order_bss, direct_sdk=direct_sdk)
        if readonly.keys() - known:
            raise ValueError("CRT read-only layout names an archive outside the link")
    retained = {}
    if order_bss:
        from native_crt_bss import retained_sections

        if not writable:
            raise ValueError("retained CRT BSS requires the COMMON and writable layouts")
        retained, before = retained_sections(runtime, sections, writable, read_retail,
                                             root_order=root_order, direct_sdk=direct_sdk and plain_tail)
        if root_order == "address":
            data_roots.update(before)
    # Stock SDK libraries use short imports. The strict link checks the
    # slots in the resulting PE instead of checking synthetic jump bodies.
    if stock_imports and not (plain_tail and direct_sdk and root_order == "natural"):
        raise ValueError("stock imports require a complete native NOREF link")
    return ([stage_runtime(path, directory, sections, labels, alignments,
                           verify_only=labels is None and direct_sdk, code_refs=code_refs,
                           retained=retained.get(path.name.casefold(), ()),
                           writable=writable.get(path.name.casefold(), ()),
                           readonly=readonly.get(path.name.casefold(), ()), read_retail=read_retail)
             for path in runtime], imports if stock_imports else verified_imports(imports, thunks))


def implied_code_roots(sections, references, names):
    """Find CRT functions LINK keeps through verified calls and address references."""
    from native_crt_bss import member_anchors

    # A function with no incoming reference already extracts its member.
    # Each member is a contiguous run, so any such function preserves its
    # place in the archive scan. Only defer an anchor when both the
    # extraction order and the live relocation graph allow it.
    code_refs = references.edges
    targets = set().union(*code_refs.values())
    # Table symbols can carry references but cannot seed the traversal.
    explicit = (code_refs.keys() & names) - targets
    anchors = member_anchors(sections, explicit)
    # Each archive has its own extraction order. The last COMSUPP
    # member, for example, may follow a call from the preceding member.
    runs = defaultdict(dict)
    for key, name in anchors.items():
        if key in references.requests:
            runs[key[0]][key] = name
    deferred = [list(references.deferred_roots(run)) for run in runs.values()]
    explicit.update(set(anchors.values()).difference(*deferred))
    # Cycles unreachable from those roots must also stay explicit.
    live = explicit.copy()
    pending = list(live)
    while pending:
        for target in code_refs.get(pending.pop(), ()):
            if target in code_refs and target not in live:
                live.add(target)
                pending.append(target)
    implied = (live - explicit) & names
    # If even one member still needs its directive, no earlier member
    # can move past it. The candidates run from the end backwards.
    for run in deferred:
        for i, name in enumerate(run):
            if name not in implied:
                implied.difference_update(run[i:])
                break
    return implied


def retained_symbols(layout, staged_imports, *, order="name", before=None, plain_tail=False,
                     code_refs=None):
    """Keep the retail program thunks and each identified CRT contribution."""
    sections, thunks, _ = subsection_order(layout, plain_tail=plain_tail)
    names = set(thunks)
    for path in staged_imports:
        if path.name != "native-program-thunks.obj":
            continue
        for section in code_sections(path.read_bytes()):
            names.update(symbol for symbol, _, external in section["symbols"] if external)
    # LINK orders equal .CRT suffixes by archive extraction. CD order puts
    # onexit before _file and rmtmp before initcon without member overrides.
    priority = {}
    if order == "address":
        priority.update((row["name"], int(row["addr"], 16)) for row in layout["thunks"])
    elif order not in ("name", "callbacks"):
        raise ValueError("unknown CRT root order")
    for row in sections:
        if not row["symbols"]:
            continue
        symbol, offset = min(row["symbols"], key=lambda item: item[1])
        names.add(symbol)
        if order == "address":
            priority[symbol] = int(row["addr"], 16) + offset
        elif order == "callbacks" and row["library"].lower() == "libcmt.lib":
            member = PureWindowsPath(row["member"]).name.lower()
            if member in ("onexit.obj", "initcon.obj"):
                priority[symbol] = -1 if member == "onexit.obj" else 1
    if order == "address" and names - priority.keys():
        raise ValueError("CRT root missing from retail layout")
    ordered = sorted(names, key=lambda name: (priority.get(name, 0), name))
    if before:
        if order != "address" or before.keys() - names:
            raise ValueError("missing CRT data anchor")
        # Insert data-only members before pruning. Their position still
        # matters when another function extracts the following member.
        ordered = [root for name in ordered for root in (*before.get(name, ()), name)]
    if order == "address" and plain_tail and code_refs:
        implied = implied_code_roots(sections, code_refs, names - thunks.keys())
        ordered = [name for name in ordered if name not in implied]
    return ordered


def noref_order_roots(layout):
    """Keep the CD extraction order for startup and locale data under LINK 6."""
    # Fallback for links without the complete CRT COMMON layout.
    roots = (
        ("_WinMainCRTStartup", "wincrt0.obj", 0x007CD80F),
        ("___crtLCMapStringW", "w_map.obj", 0x007DA2B6),
    )
    entries = {
        (name, PureWindowsPath(row["member"]).name.lower(), int(row["addr"], 16))
        for row in layout["sections"] if row["library"].lower() == "libcmt.lib"
        for name, offset in row["symbols"] if offset == 0
    }
    if not all(root in entries for root in roots):
        return ()
    return tuple(name for name, _, _ in roots)
