# SPDX-License-Identifier: MIT
"""Order the native runtime tail without changing archive extraction or COMDAT selection."""
import struct
from collections import defaultdict
import csv
from itertools import product
from pathlib import Path, PureWindowsPath
from typing import NamedTuple

from coff import CoffObject
from coffgen import REL_DIR32, SCN_CNT_INITIALIZED_DATA, section_alignment, set_alignment, set_section_names
from crt_ident import archive_entries, code_sections
from imports_native import THUNK
from implib import DATA_RW4
from native_crt_readonly import readonly_blocks, stage_readonly


# LINK sorts these after the game's plain .text and before its .text$mmx.
GROUPS = tuple(f".text${major}{minor}" for major, minor in
               product("0123456789abcdefghijk", "0123456789abcdefghijklmnopqrstuvwxyz"))
PROGRAM_TAIL = ".text$0"
UNPLACED = ".text$lz"


def subsection_order(layout):
    """Assign a distinct subsection to each known contribution in the library tail."""
    if layout.get("schema") != 1 or layout["unnamed_thunks"]:
        raise ValueError("invalid CRT tail layout")
    base = int(layout["tail_start"], 16)
    sections = layout["sections"]
    thunks = [row for row in layout["thunks"] if int(row["addr"], 16) >= base]
    addresses = [int(row["addr"], 16) for row in [*sections, *thunks]]
    if (len(addresses) > len(GROUPS) or len(set(addresses)) != len(addresses)
            or any(addr < base for addr in addresses) or len({row["name"] for row in thunks}) != len(thunks)):
        raise ValueError("invalid CRT tail order")
    labels = dict(zip(sorted(addresses), GROUPS))
    return sections, {row["name"]: (int(row["addr"], 16), labels[int(row["addr"], 16)]) for row in thunks}, labels


def write_archive(source, destination, edit):
    """Rewrite equal-size payloads, keeping both archive indexes valid byte for byte."""
    original = source.read_bytes()
    data = bytearray(original)
    for index, (name, start, end) in enumerate(archive_entries(original)):
        body = edit(index, name, original[start:end])
        if len(body) != end - start:
            raise ValueError(f"{source.name}({name}): reordered archive member changed size")
        data[start:end] = body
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


def writable_blocks(path, read_retail):
    """Order the verified LIBCMT and COMSUPP writable contributions."""
    with path.open(newline="", encoding="ascii") as source:
        rows = sorted(csv.DictReader(source), key=lambda row: int(row["address"], 16))
    blocks = defaultdict(dict)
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
        blocks[library][identity] = WritableBlock(
            row["member"].casefold(), identity[1], address, size, cursor, alignment, f".data${index:02x}")
        cursor = address + size
    if (not rows or int(rows[0]["address"], 16) != WRITABLE_START
            or cursor != WRITABLE_END or len(rows) > 256):
        raise ValueError("incomplete CRT writable layout")
    return blocks


def stage_writable(body, member, blocks, names, read_retail):
    """Validate the archived payload and stage a new subsection name and alignment."""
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
        alignment = max(block.alignment, section_alignment(body, block.section))
        if (block.previous_end + alignment - 1) & -alignment != block.address:
            raise ValueError(f"{member}: CRT writable section cannot reproduce the retail spacing")
        names[block.section] = block.subsection
        body = set_alignment(body, block.section, alignment)
    return body


# LINK orders contributions with the same suffix by archive extraction order,
# which differs under /OPT:REF. Keep the XI and XP phases and their sentinels.
CALLBACK_GROUPS = (
    (".CRT$XIC", 0x00815DAC, "BCD", ("___onexitinit", "___initstdio", "___initmbctable")),
    (".CRT$XPX", 0x00815DC4, "WXY", ("___endstdio", "__rmtmp", "___termcon")),
)


def callback_order(rows, read_retail):
    """Identify the C initializers and pre-terminators by their retail function pointers."""
    by_member = defaultdict(dict)
    if read_retail is None:
        return by_member
    by_name = {sym: row for row in rows if row["library"].casefold() == "libcmt.lib"
               for sym, offset in row["symbols"] if offset == 0}
    for group, address, suffixes, symbols in CALLBACK_GROUPS:
        if not all(sym in by_name for sym in symbols):
            continue
        for i, (suffix, symbol) in enumerate(zip(suffixes, symbols, strict=True)):
            row = by_name[symbol]
            slot = address + 4 * i
            if read_retail(slot, 4) != int(row["addr"], 16).to_bytes(4, "little"):
                raise ValueError(f"CRT callback {symbol} does not match retail slot {slot:#x}")
            by_member[row["member_index"]][group] = (symbol, row["section"], group[:-1] + suffix)
    return by_member


def order_callbacks(body, entries):
    """Rename only single-pointer contributions with verified local targets."""
    obj = CoffObject(body)
    names = {}
    for group, (symbol, section, label) in entries.items():
        matches = [s for s in obj.sections if s.name == group]
        if len(matches) != 1 or matches[0].data != bytes(4) or len(matches[0].relocs) != 1:
            raise ValueError(f"unexpected CRT callback section for {symbol}")
        slot, = matches
        reloc, = slot.relocs
        target = obj.by_index[reloc.symbol]
        if (reloc.offset != 0 or reloc.type != REL_DIR32 or target.name != symbol
                or target.section != section or target.value != 0):
            raise ValueError(f"unexpected CRT callback relocation for {symbol}")
        names[slot.number] = label
    return names


def complete_initializer_span(objects):
    """The CD's XI and XP groups follow 3,944 ordinary C++ initializer slots."""
    total = 0
    for path in objects:
        with path.open("rb") as stream:
            header = stream.read(20)
            if len(header) != 20 or header[:2] != b"L\x01" or header[16:18] != b"\0\0":
                return False
            size = int.from_bytes(header[2:4], "little") * 40
            sections = stream.read(size)
            if len(sections) != size:
                return False
        for name, width, flags in struct.iter_unpack("<8s8xI16xI", sections):
            if name == b".CRT$XCU":
                if flags != DATA_RW4 or width % 4:
                    return False
                total += width
    return total == 0x00815DA4 - 0x00812004


def stage_runtime(archive, directory, rows, labels, alignments, *, writable=(), readonly=(),
                  read_retail=None, order_crt=False):
    members = {}
    for row in rows:
        if row["library"].casefold() == archive.name.casefold():
            members.setdefault(row["member_index"], []).append(row)

    writable_by_member = defaultdict(list)
    for (index, _), block in dict(writable).items():
        writable_by_member[index].append(block)

    readonly_by_member = dict(readonly)
    callbacks = callback_order(rows, read_retail) if order_crt and archive.name.casefold() == "libcmt.lib" else {}

    def order_member(index, name, body):
        code = {section["index"]: section for section in code_sections(body)}
        names = dict.fromkeys(code, UNPLACED)
        for row in members.pop(index, ()):
            section = code.get(row["section"])
            if (row["member"] != name or section is None or
                    (section["size"], section["align"], section["comdat"]) !=
                    (row["len"], row["align"], row["comdat"]) or
                    [(symbol, offset) for symbol, offset, external in section["symbols"] if external] !=
                    [tuple(symbol) for symbol in row["symbols"]]):
                raise ValueError(f"{archive.name}({name}): CRT layout does not match archive section {row['section']}")
            address = int(row["addr"], 16)
            names[section["index"]] = labels[address]
            if address in alignments:
                body = set_alignment(body, section["index"], alignments[address])
        if entries := callbacks.pop(index, None):
            names.update(order_callbacks(body, entries))
        if blocks := writable_by_member.pop(index, ()):
            body = stage_writable(body, name, blocks, names, read_retail)
        if blocks := readonly_by_member.pop(index, ()):
            body = stage_readonly(body, name, blocks, names, read_retail)
        return set_section_names(body, names)

    staged = write_archive(archive, directory / archive.name, order_member)
    if members or writable_by_member or readonly_by_member:
        raise ValueError(f"{archive.name}: CRT layout names absent archive members")
    return staged


def stage_imports(archives, directory, thunks):
    seen = set()

    def order_member(_index, name, body):
        names = {}
        for section in code_sections(body):
            entries = sorted((offset, symbol) for symbol, offset, external in section["symbols"] if external)
            start = thunks.get(entries[0][1]) if entries else None
            if start is None or section["data"] != THUNK * len(entries):
                raise ValueError(f"{name}: unexpected CRT import thunk")
            for index, (offset, symbol) in enumerate(entries):
                target = thunks.get(symbol)
                if (target is None or symbol in seen or offset != index * len(THUNK)
                        or target[0] != start[0] + offset):
                    raise ValueError(f"{name}: CRT import thunk layout differs at {symbol}")
                seen.add(symbol)
            names[section["index"]] = start[1]
        return set_section_names(body, names)

    staged = [write_archive(path, directory / path.name, order_member) for path in archives]
    if missing := thunks.keys() - seen:
        raise ValueError("CRT import thunks absent from archives: " + ", ".join(sorted(missing)))
    return staged



def stage_program_tail(layout, objects, imports, directory, rows, reference):
    """Keep the last VQA body and the first import run in the same LINK group."""
    program = next((path for path in imports if path.name == "native-program-thunks.obj"), None)
    assembly = next((path for path in objects if path.name == "vqa_uncomp.obj"), None)
    if program is None or assembly is None:
        return objects, imports

    start = int(layout["tail_start"], 16)
    early = sorted((int(row["addr"], 16), row["name"])
                   for row in layout["thunks"] if int(row["addr"], 16) < start)
    program_data = program.read_bytes()
    thunks = list(code_sections(program_data))
    if (not early or len(early) != len(thunks)
            or any(address != early[0][0] + n * len(THUNK)
                   or section["data"] != THUNK or section["align"] != 2
                   or [(name, offset) for name, offset, external in section["symbols"] if external]
                   != [(name, 0)]
                   for n, ((address, name), section) in enumerate(zip(early, thunks)))):
        raise ValueError("program import run differs from the CRT layout")

    from hybrid import Retail

    entry = "_OLD_VQA_LCW_Uncompress"
    address, = [row["address"] for row in rows if row["symbol"] == entry
                and row["source"] == "src/vqa_uncomp.asm"]
    assembly_data = assembly.read_bytes()
    tail, = [section for section in code_sections(assembly_data) if (entry, 0, True) in section["symbols"]]
    if (address % 16 or address + tail["size"] != early[0][0]
            or tail["data"] != Retail(reference).fill(address, tail["size"])):
        raise ValueError("final VQA code contribution does not end at the retail import run")

    # LINK rounds the end of a subsection to its maximum alignment. Sharing a
    # subsection avoids padding between the VQA body and the two-byte thunks.
    staged_assembly, staged_program = directory / assembly.name, directory / program.name
    staged_assembly.write_bytes(set_section_names(set_alignment(assembly_data, tail["index"], 16),
                                                  {tail["index"]: PROGRAM_TAIL}))
    staged_program.write_bytes(set_section_names(program_data, {section["index"]: PROGRAM_TAIL
                                                                for section in thunks}))
    return ([staged_assembly if path == assembly else path for path in objects],
            [staged_program if path == program else path for path in imports])

def stage(layout, runtime, imports, directory, *, reference=None, writable_layout=None, readonly_layout=None,
          objects=()):
    """Stage archive copies with verified section order and alignment."""
    sections, thunks, labels = subsection_order(layout)
    known = {path.name.casefold() for path in runtime}
    if {row["library"].casefold() for row in sections} - known:
        raise ValueError("CRT layout names an archive outside the link")
    directory = Path(directory)
    directory.mkdir(parents=True, exist_ok=True)
    read_retail = None
    if reference is not None:
        from hybrid import Retail

        read_retail = Retail(reference).fill
    alignments = runtime_alignments(sections, read_retail)
    writable = {}
    if writable_layout is not None:
        if read_retail is None:
            raise ValueError("CRT writable order requires the retail executable")
        writable = writable_blocks(writable_layout, read_retail)
        if writable.keys() - known:
            raise ValueError("CRT writable layout names an archive outside the link")
    readonly = {}
    if readonly_layout is not None:
        if read_retail is None:
            raise ValueError("CRT read-only order requires the retail executable")
        readonly = readonly_blocks(readonly_layout, read_retail)
        if readonly.keys() - known:
            raise ValueError("CRT read-only layout names an archive outside the link")
    order_crt = read_retail is not None and complete_initializer_span(objects)
    return ([stage_runtime(path, directory, sections, labels, alignments,
                           writable=writable.get(path.name.casefold(), ()),
                           readonly=readonly.get(path.name.casefold(), ()), read_retail=read_retail,
                           order_crt=order_crt)
             for path in runtime], stage_imports(imports, directory, thunks))


def retained_symbols(layout, staged_imports):
    """Keep the retail program thunks and each identified CRT contribution."""
    sections, late_thunks, _ = subsection_order(layout)
    names = set(late_thunks)
    names.update(min(row["symbols"], key=lambda symbol: symbol[1])[0]
                 for row in sections if row["symbols"])
    for path in staged_imports:
        if path.name != "native-program-thunks.obj":
            continue
        for section in code_sections(path.read_bytes()):
            names.update(symbol for symbol, _, external in section["symbols"] if external)
    return sorted(names)


def noref_order_roots(layout):
    """Keep the CD extraction order for startup and locale data under LINK 6."""
    # The default compiler profile needs both roots to reproduce the retail
    # read-only and import extents. Use the same pair for CodeView.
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
