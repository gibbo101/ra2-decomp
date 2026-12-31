# SPDX-License-Identifier: MIT
"""Compare the data an unpinned link places with the original's data addresses.

The original's addresses come from a source-data link (`link.py --hybrid --source-data
--search-literals`), whose placement.json lists every data symbol it put at its original
address with the original's bytes. The unpinned link's addresses come from its map, and,
for a static the map leaves out, from its object's section: a symbol of that section the
map lists, or a relocation in placed code that points into it, gives the section's base.

Offsets are measured from each section's start, and .bss from its first symbol, so a longer
.text or .rdata in the unpinned link does not count against every later symbol.
link_diag.py calls report() after a strict link; the functions below are its parts.
"""

from collections import Counter, defaultdict, deque
from itertools import pairwise
from pathlib import Path
import re
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import crt_ident  # noqa: E402
from coff import CoffObject, STORAGE_EXTERNAL  # noqa: E402
from datasource import scan_initialiser_slots  # noqa: E402
from native_crt_common import common_alignment  # noqa: E402
import order_probe  # noqa: E402

STORAGE_STATIC = 3
REL_DIR32 = 0x06
SCN_CODE = 0x20
SCN_INITIALISED = 0x40
SCN_UNINITIALISED = 0x80
MAP_ROW = re.compile(r"^\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(?:[fi]\s+)*(\S+)\s*$", re.I)
MAP_SECTION = re.compile(r"^\s*([0-9a-f]{4}):([0-9a-f]{8})\s+([0-9a-f]{8})H\s+(\S+)\s+(CODE|DATA)\s*$", re.I)
ANONYMOUS = re.compile(r"\?%[^@]*@")
SEH3_PROLOGUE = b"\x55\x8b\xec\x6a\xff\x68"
SCOPE_SYMBOL = re.compile(r"\$T[0-9]+$")
GROUPS = (".rdata", ".data", ".bss")
SEPARATE = ("import", "initialiser")
SAMPLES = 12
DIRECTORIES = {0: "export", 1: "import", 2: "resource", 4: "security", 5: "relocation", 6: "debug", 12: "iat"}
# Optional-header fields by offset and format, from the linker version to the heap commit size.
OPTIONAL_FIELDS = (("linker_version", 2, "<BB"), ("entry_point", 16, "<I"), ("section_alignment", 32, "<I"),
                   ("file_alignment", 36, "<I"), ("os_version", 40, "<HH"), ("image_version", 44, "<HH"),
                   ("subsystem_version", 48, "<HH"), ("image_size", 56, "<I"), ("headers_size", 60, "<I"),
                   ("checksum", 64, "<I"), ("subsystem", 68, "<H"), ("dll_characteristics", 70, "<H"),
                   ("stack", 72, "<II"), ("heap", 80, "<II"))
DEBUG_TYPES = {1: "COFF", 2: "CodeView", 3: "FPO", 4: "MISC"}


def normal_name(name):
    """A symbol name without the build-specific path and hash of an anonymous namespace."""
    return ANONYMOUS.sub("?%@", name) if "?%" in name else name


def owner_name(owner):
    """Object file name, lower case, of a map owner (`LIBCMT:x.obj`) or a placement owner
    (`LIBCMT.LIB(build\\x.obj)`, `x.obj`)."""
    if owner.endswith(")") and "(" in owner:
        owner = owner[owner.index("(") + 1:-1]
    return re.split(r"[:/\\]", owner)[-1].lower()


def archive_name(owner):
    return owner[:owner.index("(")] if owner.endswith(")") and "(" in owner else "project"


def read_map(text, *, qualify_libraries=False):
    """(contributions [(name, VA, size)], rows [(object, normal name, VA)]) of a LINK map."""
    starts, contributions, rows = {}, [], []
    for line in text.splitlines():
        m = MAP_SECTION.match(line)
        if m:
            contributions.append((m[4], int(m[1], 16), int(m[2], 16), int(m[3], 16)))
            continue
        m = MAP_ROW.match(line)
        if m and int(m[1], 16) > 0:
            owner = owner_name(m[5])
            if qualify_libraries and ":" in m[5]:
                library = m[5].split(":", 1)[0].lower().removesuffix(".lib")
                owner = f"{library}:{owner}"
            rows.append((owner, normal_name(m[3]), int(m[4], 16)))
            starts.setdefault(int(m[1], 16), int(m[4], 16) - int(m[2], 16))
    return [(name, starts[sec] + off, size) for name, sec, off, size in contributions if sec in starts], rows


class Image:
    """Header fields, section table and contents of a PE32 image, read by VA."""

    def __init__(self, data):
        self.data = data
        peoff = struct.unpack_from("<I", data, 0x3C)[0]
        nsec, = struct.unpack_from("<H", data, peoff + 6)
        self.characteristics, = struct.unpack_from("<H", data, peoff + 22)
        optsize, = struct.unpack_from("<H", data, peoff + 20)
        opt = peoff + 24
        self.fields = {"timestamp": struct.unpack_from("<I", data, peoff + 8)[0],
                       "characteristics": self.characteristics}
        for name, offset, form in OPTIONAL_FIELDS:
            value = struct.unpack_from(form, data, opt + offset)
            self.fields[name] = list(value) if len(value) > 1 else value[0]
        self.base, = struct.unpack_from("<I", data, opt + 28)
        count, = struct.unpack_from("<I", data, opt + 92)
        self.directories = [struct.unpack_from("<II", data, opt + 96 + 8 * i) for i in range(min(count, 16))]
        self.directories += [(0, 0)] * (16 - len(self.directories))
        self.sections = []
        for i in range(nsec):
            name, vsize, rva, rawsize, rawptr = struct.unpack_from("<8sIIII", data, opt + optsize + 40 * i)
            self.sections.append((name.rstrip(b"\0").decode("latin-1"), self.base + rva, vsize, rawptr, rawsize))

    def section(self, name):
        return next((s for s in self.sections if s[0] == name), None)

    def read(self, va, size):
        for _, start, vsize, rawptr, rawsize in self.sections:
            if start <= va and va + size <= start + max(vsize, rawsize):
                off = va - start
                chunk = self.data[rawptr + off:rawptr + min(off + size, rawsize)] if off < rawsize else b""
                return chunk + bytes(size - len(chunk))
        return None

    def dword(self, va):
        raw = self.read(va, 4)
        return None if raw is None else struct.unpack("<I", raw)[0]

    def cstring(self, rva):
        return self.data_from(self.base + rva).split(b"\0")[0].decode("latin-1")

    def data_from(self, va):
        for _, start, vsize, rawptr, rawsize in self.sections:
            if start <= va < start + rawsize:
                return self.data[rawptr + va - start:rawptr + min(rawsize, va - start + 512)]
        return b""


def data_symbols(obj):
    """(symbol, its section) for each named data definition of a COFF object."""
    for sym in obj.symbols:
        if not 0 < sym.section <= len(obj.sections) or sym.storage not in (STORAGE_EXTERNAL, STORAGE_STATIC):
            continue
        sec = obj.sections[sym.section - 1]
        if sec.flags & SCN_CODE or sym.name == sec.name or sec.name.startswith((".debug", ".drectve")):
            continue
        yield sym, sec


def anchors(obj):
    """Symbols a LINK map lists under their object: externals, and static functions."""
    for sym in obj.symbols:
        if 0 < sym.section <= len(obj.sections) and (
                sym.storage == STORAGE_EXTERNAL
                or (sym.storage == STORAGE_STATIC and obj.sections[sym.section - 1].flags & SCN_CODE
                    and sym.name != obj.sections[sym.section - 1].name)):
            yield sym


def section_bases(obj, owner, listed, image, shared=frozenset()):
    """Linked VA of each of the object's sections that the map or a placed DIR32 site reveals.
    Names in `shared` are defined by another object of the same file name and reveal nothing."""
    bases = {}
    for sym in anchors(obj):
        name = normal_name(sym.name)
        vas = listed.get((owner, name), ())
        if len(vas) == 1 and name not in shared:
            bases.setdefault(sym.section, vas[0] - sym.value)
    added = True
    while added:
        added = False
        for sec in obj.sections:
            if sec.number not in bases:
                continue
            for rel in sec.relocs:
                target = obj.by_index.get(rel.symbol)
                if (rel.type != REL_DIR32 or target is None or target.section <= 0 or target.section in bases
                        or rel.offset + 4 > len(sec.data)):
                    continue
                site = image.dword(bases[sec.number] + rel.offset)
                if site is None:
                    continue
                addend, = struct.unpack_from("<I", sec.data, rel.offset)
                bases[target.section] = (site - addend - target.value) & 0xFFFFFFFF
                added = True
    return bases


def archive_object_name(library, member):
    return f"{Path(library).stem.lower()}:{owner_name(member)}"


def library_objects(archives, rows):
    """Parse only archive members the linker reported, qualified by library."""
    linked = {owner for owner, _, _ in rows}
    for archive in archives:
        if not archive.is_file():
            continue
        for member, raw in crt_ident.archive_members(archive):
            owner = archive_object_name(archive, member)
            if owner in linked:
                yield owner, CoffObject(raw)


def archive_slots(obj, bases, contributions, image):
    """Recover static CRT function pointers by their relocated value within their LINK subgroup."""
    for sec in obj.sections:
        if (sec.number in bases or not sec.name.startswith(".CRT$") or sec.data != bytes(4)
                or len(sec.relocs) != 1):
            continue
        rel, = sec.relocs
        target = obj.by_index.get(rel.symbol)
        if (rel.offset or rel.type != REL_DIR32 or target is None or target.section not in bases
                or not obj.sections[target.section - 1].flags & SCN_CODE):
            continue
        pointer = bases[target.section] + target.value
        slots = [va for name, start, size in contributions if name == sec.name
                 for va in range(start, start + size - 3, 4) if image.dword(va) == pointer]
        if len(slots) == 1:
            bases[sec.number] = slots[0]


def code_references(obj, bases):
    """Linked DIR32 sites, symbolic targets and COFF addends in placed code."""
    for sec in obj.sections:
        if not sec.flags & SCN_CODE or sec.number not in bases:
            continue
        for rel in sec.relocs:
            target = obj.by_index.get(rel.symbol)
            if rel.type == REL_DIR32 and target is not None and rel.offset + 4 <= len(sec.data):
                addend, = struct.unpack_from("<I", sec.data, rel.offset)
                yield bases[sec.number] + rel.offset, normal_name(target.name), addend


def object_groups(objects, members):
    """Only objects with the same map owner need to be in memory together."""
    paths = defaultdict(list)
    for path in objects:
        paths[path.name.lower()].append(path)
    for owner, group in paths.items():
        yield owner, [CoffObject(path.read_bytes()) for path in group]
    archives = defaultdict(list)
    for owner, obj in members:
        archives[owner].append(obj)
    yield from archives.items()


def stored_table(image, va, body):
    """Require the entire input to be file-backed at this address."""
    section = image.section(".data") if image else None
    return (section and section[1] <= va and va + len(body) <= section[1] + min(section[2], section[4])
            and image.read(va, len(body)) == body)


class InputStorage:
    """COFF extents independent of the original symbol widths."""

    def __init__(self, retail=None, image=None):
        self.retail, self.image = retail, image
        self.tables = set()
        self.sections = set()
        self.commons = defaultdict(set)

    def add(self, obj, bases):
        for number, va in bases.items():
            sec = obj.sections[number - 1]
            if not sec.data:
                continue
            code = (sec.flags >> 20) & 15
            alignment = 1 << (code - 1) if 0 < code < 15 else 0
            if sec.flags & SCN_UNINITIALISED:
                # Identical folded COMDATs have the same extent and alignment.
                self.sections.add((va, len(sec.data), alignment, "input"))
            elif (sec.name == ".data" and sec.flags & SCN_INITIALISED and not sec.relocs
                  and alignment and va % alignment == 0 and stored_table(self.retail, va, sec.data)
                  and stored_table(self.image, va, sec.data)):
                self.tables.add((va, va + len(sec.data), alignment))
        for sym in obj.symbols:
            if sym.storage == STORAGE_EXTERNAL and sym.section == 0 and sym.value:
                self.commons[normal_name(sym.name)].add(sym.value)

    def account_bss(self, rows, start, end, gaps, *, delta=0):
        """Intersect virtual gaps with a complete, independently anchored BSS run."""
        unknown = {"unexplained_bytes": sum(hi - lo for lo, hi in gaps)}
        blocks = set(self.sections)
        for owner, name, va in rows:
            if owner == "<common>" and start <= va < end:
                widths = self.commons.get(name, ())
                if len(widths) != 1:
                    return unknown
                size, = widths
                blocks.add((va, size, common_alignment(size), "common"))
        cursor = start
        counts = Counter()
        pending = deque(gaps)
        for va, size, align, kind in sorted(blocks):
            if not align or delta % align or va != cursor + (-cursor) % align or va + size > end:
                return unknown
            while pending and pending[0][0] < va + size:
                lo, hi = pending[0]
                counts[kind + "_alignment_bytes"] += max(0, min(hi, va) - max(lo, cursor))
                counts[kind + "_bytes"] += max(0, min(hi, va + size) - max(lo, va))
                if hi > va + size:
                    break
                pending.popleft()
            cursor = va + size
        if cursor != end or sum(counts.values()) != unknown["unexplained_bytes"]:
            return unknown
        return {**counts, "unexplained_bytes": 0}


def object_symbols(objects, rows, image, *, members=(), definitions=None, contributions=(),
                   references=None, bss_bases=None, storage=None):
    """{(object, normal name): linked VA} for the data definitions of each object whose
    section's base the map or a relocation reveals."""
    listed = defaultdict(list)
    for owner, name, va in rows:
        listed[owner, name].append(va)
    found = {}
    for owner, group in object_groups(objects, members):
        # Two files may share a basename. Different anonymous namespace paths
        # within a single object can also collapse to the same normalized name.
        defined = Counter(normal_name(name) for obj in group
                          for name in {s.name for s in obj.symbols if s.section > 0})
        shared = {name for name, count in defined.items() if count > 1}
        for obj in group:
            bases = section_bases(obj, owner, listed, image, shared)
            if storage is not None:
                storage.add(obj, bases)
            if references is not None and ":" not in owner:
                references.extend(code_references(obj, bases))
            if ":" in owner and len(group) == 1:
                archive_slots(obj, bases, contributions, image)
                # libdata.section_piece labels the anonymous prefix before a named symbol
                # with the input section number. LINK may have added a subgroup suffix.
                for number, va in bases.items():
                    section = obj.sections[number - 1]
                    if section.name.split("$")[0] == ".rdata":
                        found[owner, f".rdata[{number}]"] = va
            for sym, sec in data_symbols(obj):
                key = (owner, normal_name(sym.name))
                if definitions is not None and ":" not in owner and not sec.name.startswith(".CRT"):
                    kind = ".bss" if sec.flags & SCN_UNINITIALISED else sec.name.split("$")[0]
                    definitions.append((owner, key[1], kind))
                if sym.section in bases and key[1] not in shared:
                    found.setdefault(key, bases[sym.section] + sym.value)
                    if bss_bases is not None and sec.flags & SCN_UNINITIALISED:
                        bss_bases.add((sec.name, bases[sym.section]))
    return found


def linked_bss_start(image, contributions, bss_bases):
    """Walk back from the first .bss group over earlier groups of its PE section (LINK keeps group
    names after /MERGE) while a placed uninitialised COFF section proves each name and base."""
    groups = sorted((va, name, size) for name, va, size in contributions if size)
    for i, (va, name, size) in enumerate(groups):
        if name.split("$")[0] != ".bss":
            continue
        for _, start, length, _, _ in image.sections:
            if start <= va and va + size <= start + length:
                for base, group, count in reversed(groups[:i]):
                    if base < start or base + count > va or (group, base) not in bss_bases:
                        break
                    va = base
                return va
    return 0


def locate(placed, rows, symbols):
    """(linked VA or None, supplying object) of each original data symbol: its own object's
    definition first, else the one definition the map lists under that name."""
    by_pair, by_name = defaultdict(list), defaultdict(set)
    for owner, name, va in rows:
        by_pair[owner, name].append(va)
        by_name[name].add((owner, va))
    out = []
    for sym in placed:
        key = (owner_name(sym["object"]), normal_name(sym["name"]))
        library = archive_name(sym["object"])
        qualified = archive_object_name(library, key[0]) if library != "project" else key[0]
        va, owner = symbols.get((qualified, key[1])), key[0]
        if va is None and library != "project" and key[1].startswith(sym["object"] + ":"):
            va = symbols.get((qualified, key[1].removeprefix(sym["object"] + ":")))
        if va is None and len(by_pair.get(key, ())) == 1:
            va = by_pair[key][0]
        if va is None and len({v for _, v in by_name.get(key[1], ())}) == 1:
            owner, va = next(iter(by_name[key[1]]))
        out.append((va, owner if va is not None else None))
    return out


def locate_aliases(placed, locations, references, rows, symbols, retail, image):
    """Check renamed storage and return the proven definitions of split literals."""
    # A literal COMDAT can have several retail addresses. A name-only
    # fallback to another object can select the wrong copy after a split.
    literals = defaultdict(set)
    for sym in placed:
        if sym["project"] and sym["kind"] in ("string", "float"):
            literals[normal_name(sym["name"])].add(sym["va"])
    missing = defaultdict(list)
    for i, (sym, (va, owner)) in enumerate(zip(placed, locations)):
        if not sym["project"]:
            continue
        absent = va is None and sym["kind"] in ("global", "vtable", "string")
        fallback = (sym["kind"] in ("string", "float") and va is not None
                    and owner != owner_name(sym["object"]) and len(literals[normal_name(sym["name"])]) > 1)
        if absent or fallback:
            missing[sym["va"]].append(i)
    if not missing:
        return set()

    # Several objects can define the same COMDAT. Use the owner selected by LINK
    # when it appears in the map, and the object's own name for a private static.
    owners = defaultdict(set)
    for (owner, name), va in symbols.items():
        owners[va, name].add(owner)
    listed = defaultdict(set)
    for owner, name, va in rows:
        if (va, name) in owners:
            listed[va, name].add(owner)

    # Reject split-literal target conflicts, changed instructions and providerless references. A PUSH
    # imm32 relocated after a pointer passes only intact and with both targets at known placements.
    known = {(s["va"], va) for s, (va, _) in zip(placed, locations) if va is not None}
    operands = {site for site, _, extra in references if not extra}

    def same_suffix(site):
        suffix = image.read(site + 4, 2)
        original = retail.read(site + 4, 2)
        if not suffix or not original:
            return False
        if suffix == original:
            return True
        return (suffix[0] == original[0] == 0x68 and site + 5 in operands
                and (retail.dword(site + 5), image.dword(site + 5)) in known)

    targets = defaultdict(set)
    for site, name, addend in references:
        original = retail.dword(site)
        if original is None:
            continue
        address = (original - addend) & 0xFFFFFFFF
        if address not in missing:
            continue
        pointer = image.dword(site)
        if (pointer is None or image.read(site - 2, 2) != retail.read(site - 2, 2)
                or not same_suffix(site)):
            targets[address].add(None)
            continue
        dest = (pointer - addend) & 0xFFFFFFFF
        providers = listed[dest, name] or owners[dest, name]
        if len(providers) == 1:
            provider, = providers
            targets[address].add((dest, provider, name))
        else:
            targets[address].add(None)

    confirmed = set()
    for address, indices in missing.items():
        matches = targets[address]
        if len(matches) != 1 or None in matches:
            continue
        (dest, owner, name), = matches
        for i in indices:
            # Supersede a fallback only if the renamed copy has the
            # expected owner. A private literal has no public map row.
            split = locations[i][0] is not None
            if split and (owner != owner_name(placed[i]["object"])
                          or name == normal_name(placed[i]["name"])):
                continue
            size = placed[i]["size"]
            expected = retail.read(address, size)
            if expected and any(expected) and expected == image.read(dest, size):
                locations[i] = dest, owner
                if split:
                    confirmed.update((obj, name) for obj in owners[dest, name])
    return confirmed


def label(sym):
    return sym["kind"] + ("" if sym["project"] else " (library)")


def measure(entries, retail_start, linked_start):
    """Placement figures for [(original VA, linked VA or None, symbol)] in one section. Offsets
    count from the section starts given; an alias at its symbol's address is measured once."""
    entries = sorted(entries, key=lambda e: (e[0], e[2]["name"]))
    placed = [e for e in entries if e[1] is not None]
    delta = [(e[1] - linked_start) - (e[0] - retail_start) for e in placed]
    pairs = list(dict.fromkeys((e[0], e[1]) for e in placed))
    in_run = {pairs[i] for i in order_probe.longest_increasing([linked for _, linked in pairs])}
    first = {}
    for e in placed:
        first.setdefault((e[0], e[1]), e)
    breaks = Counter()
    for a, b in zip(pairs, pairs[1:]):
        if b[1] - a[1] != b[0] - a[0]:
            sa, sb = first[a][2], first[b][2]
            breaks["inside a module" if sa["object"] == sb["object"] else "between modules"] += 1
            breaks["at " + label(sb)] += 1
    by_kind, missing = defaultdict(Counter), Counter()
    for e, d in zip(placed, delta):
        k = by_kind[label(e[2])]
        k["placed"] += 1
        k["exact"] += not d
        k["displaced"] += (e[0], e[1]) not in in_run
    for e in entries:
        if e[1] is None:
            by_kind[label(e[2])]["not found"] += 1
            missing[archive_name(e[2]["object"])] += 1
    modal, at_modal = Counter(delta).most_common(1)[0] if delta else (0, 0)
    drift = next((e for e, d in zip(placed, delta) if d), None)
    return {"known": len(entries), "placed": len(placed), "exact": delta.count(0),
            "modal_delta": modal, "at_modal_delta": at_modal,
            "addresses": len(pairs), "in_order": len(in_run),
            "exact_spacings": max(len(pairs) - 1, 0) - breaks["inside a module"] - breaks["between modules"],
            "spacing_breaks": dict(breaks.most_common()),
            "first_drift": drift and [drift[0], drift[1], drift[2]["name"], drift[2]["object"]],
            "by_kind": {k: dict(v) for k, v in sorted(by_kind.items())},
            "not_found_by_archive": dict(missing.most_common()),
            "modules": module_order(placed, retail_start, linked_start),
            "displaced_sample": [[e[0], e[1], e[2]["name"]] for e in placed
                                 if (e[0], e[1]) not in in_run][:SAMPLES]}


def module_order(placed, retail_start, linked_start):
    """Modules whose symbols keep their spacing, modules in the original's order, and modules
    that start at their original offset."""
    members = defaultdict(list)
    for e in placed:
        members[e[2]["object"]].append(e)
    intact = sum(len({e[1] - e[0] for e in group}) == 1 for group in members.values())
    first = sorted((min(e[0] for e in g), min(e[1] for e in g)) for g in members.values())
    run = order_probe.longest_increasing([linked for _, linked in first])
    return {"modules": len(members), "internally_exact": intact, "in_order": len(run),
            "at_original_offset": sum(r - retail_start == l - linked_start for r, l in first)}


def imports(image, *, ranges=None):
    """Imports in directory order, optionally recording the byte ranges actually parsed."""
    rva, out = image.directories[1][0], []
    while rva:
        raw = image.read(image.base + rva, 20)
        lookup, _, _, name, first = struct.unpack("<IIIII", raw)
        if ranges is not None and (name or not any(raw)):
            ranges.append((image.base + rva, 20))
        if not name:
            break
        entries, table = [], lookup or first
        while value := image.dword(image.base + table + 4 * len(entries)):
            text = f"#{value & 0xFFFF}" if value & 0x80000000 else image.cstring(value + 2)
            entries.append((text, image.base + first + 4 * len(entries)))
            if ranges is not None and not (value & 0x80000000):
                ranges.append((image.base + value, 2 + len(text) + 1))
        dll = image.cstring(name)
        if ranges is not None:
            ranges.append((image.base + name, len(dll) + 1))
            for start in {first, table}:
                address = image.base + start
                size = 4 * len(entries)
                ranges.append((address, size + (4 if image.dword(address + size) == 0 else 0)))
        out.append((dll.upper(), entries))
        rva += 20
    return out


def compare_imports(retail, image):
    """The import directories' DLL order, per-DLL function order and IAT slot offsets."""
    want, have = imports(retail), imports(image)
    slots = {(dll, name): va for dll, entries in have for name, va in entries}
    iat_r, iat_l = retail.directories[12][0], image.directories[12][0]
    pairs = [(va - retail.base - iat_r, slots.get((dll, name))) for dll, entries in want for name, va in entries]
    found = [(r, l - image.base - iat_l) for r, l in pairs if l is not None]
    missing = [[dll, name, va - retail.base - iat_r] for dll, entries in want for name, va in entries
               if (dll, name) not in slots]
    mine = dict(have)
    return {"dlls": len(want), "dll_order_equal": [d for d, _ in want] == [d for d, _ in have],
            "functions": len(pairs), "found": len(found), "missing": missing, "slot_exact": sum(r == l for r, l in found),
            "dlls_with_equal_function_order": sum([n for n, _ in entries] == [n for n, _ in mine.get(dll, ())]
                                                  for dll, entries in want),
            "iat": [iat_r, retail.directories[12][1], iat_l, image.directories[12][1]],
            "directory": [retail.directories[1][0], retail.directories[1][1],
                          image.directories[1][0], image.directories[1][1]]}


def scope_table_aliases(placed, retail, image, linked, symbols):
    """Identify renamed VC6 single-entry SEH3 tables by their function and handler offsets."""
    scopes = {(sym["va"], owner_name(sym["object"])): sym["name"] for sym in placed
              if sym["project"] and sym["section"] == ".rdata" and sym["size"] == 12
              and SCOPE_SYMBOL.fullmatch(sym["name"])}
    if not scopes:
        return {}
    native = defaultdict(list)
    for (owner, name), va in symbols.items():
        if SCOPE_SYMBOL.fullmatch(name):
            native[va].append((owner, name))
    aliases = defaultdict(set)
    for original_fn, linked_fn in linked.items():
        if linked_fn is None or retail.read(original_fn, len(SEH3_PROLOGUE)) != SEH3_PROLOGUE:
            continue
        if image.read(linked_fn, len(SEH3_PROLOGUE)) != SEH3_PROLOGUE:
            continue
        original_va = retail.dword(original_fn + len(SEH3_PROLOGUE))
        linked_va = image.dword(linked_fn + len(SEH3_PROLOGUE))
        for owner, name in native.get(linked_va, ()):
            old_name = scopes.get((original_va, owner))
            if old_name is None:
                continue
            original = scope_offsets(retail, original_va, original_fn)
            if original is not None and original == scope_offsets(image, linked_va, linked_fn):
                aliases[owner, old_name].add((name, linked_va))
    return {key: next(iter(matches)) for key, matches in aliases.items() if len(matches) == 1}


def scope_offsets(image, va, function):
    """Check that the table is file-backed and its two handlers point into code."""
    rodata = image.section(".rdata")
    text = image.section(".text")
    if rodata is None or text is None or not rodata[1] <= va <= rodata[1] + min(rodata[2], rodata[4]) - 12:
        return None
    enclosing, first, second = struct.unpack("<III", image.read(va, 12))
    if enclosing != 0xffffffff or any(not function <= a < text[1] + text[2] for a in (first, second)):
        return None
    return first - function, second - function

def compare_vtables(entries, retail, image, linked):
    """Compare function targets inside vtables even when the tables have moved."""
    slots = set()
    matched = missing = 0
    first = None
    for original, address, sym in entries:
        if sym["kind"] != "vtable":
            continue
        for offset in range(0, sym["size"] - 3, 4):
            slot = original + offset
            target = retail.dword(slot)
            location = address + offset if address is not None else None
            if target is None or target not in linked or (slot, location) in slots:
                continue
            slots.add((slot, location))
            expected = linked[target]
            actual = image.dword(location) if location is not None else None
            if actual is None or not expected:
                missing += 1
            elif actual == expected:
                matched += 1
            elif first is None:
                first = {"table": sym["name"], "offset": offset, "retail_slot": slot,
                         "linked_slot": location, "expected": expected, "actual": actual}
    return {"slots": len(slots), "matching": matched, "unresolved": missing,
            "mismatched": len(slots) - matched - missing, "first_mismatch": first}


def compare_initialisers(retail, image, contributions, linked, names):
    """Compare all retail registrations, including ones the pinned source-data link did not place."""
    _, start, _, _, raw_size = retail.section(".data")
    original = sorted((slot, fn) for fn, slots in scan_initialiser_slots(start, raw_size, retail.dword).items()
                      for slot in slots)
    first_l, length = next(((va, size) for name, va, size in contributions if name == ".CRT$XCU"), (0, 0))
    actual = {va: image.dword(va) for va in range(first_l, first_l + length, 4)}
    slots = defaultdict(deque)
    for va, fn in actual.items():
        if fn is not None:
            slots[fn].append(va)
    found, missing = [], []
    for va, fn in original:
        candidates = slots.get(linked.get(fn))
        if candidates:
            found.append((va, candidates.popleft()))
        else:
            missing.append((va, fn))
    unused = set(actual).difference(va for _, va in found)
    extra = [" ".join(names.get(actual[va], [f"0x{actual[va]:08X}"])) if actual[va] is not None else "<unreadable>"
             for va in sorted(unused)]
    first_r = start + 4
    exact = [r - first_r == l - first_l for r, l in found]
    return {"original_slots": len(original), "linked_slots": len(actual), "found": len(found),
            "exact_slot": sum(exact), "first_drift": next((r for r, e in zip(found, exact) if not e), None),
            "in_order": len(order_probe.longest_increasing([l for _, l in found])),
            "exact_spacings": sum(b[1] - a[1] == b[0] - a[0] for a, b in zip(found, found[1:])),
            "missing_original_slots": missing, "linked_without_original_slot": extra}


def compare_thunks(thunks, rows, image=None):
    """Import thunks in .text: [name, original VA] against the map's address for the name."""
    by_name = defaultdict(set)
    wanted = {name for name, _ in thunks}
    iat_rva, iat_size = image.directories[12] if image is not None else (0, 0)
    for owner, name, va in rows:
        if name not in wanted:
            continue
        if owner.endswith(".dll"):
            by_name[name].add(va)
        elif iat_size:
            # The initial run may be an explicit object. Check the linked
            # instruction and its IAT operand before counting that symbol.
            code = image.read(va, 6)
            if code and code[:2] == b"\xff\x25":
                offset = struct.unpack_from("<I", code, 2)[0] - image.base - iat_rva
                if 0 <= offset <= iat_size - 4 and offset % 4 == 0:
                    by_name[name].add(va)
    pairs = sorted((va, next(iter(by_name[name])) if len(by_name.get(name, ())) == 1 else None)
                   for name, va in thunks)
    placed = [p for p in pairs if p[1] is not None]
    return {"known": len(pairs), "placed": len(placed), "exact": sum(r == l for r, l in placed),
            "in_order": len(order_probe.longest_increasing([l for _, l in placed])),
            "exact_spacings": sum(b[1] - a[1] == b[0] - a[0] for a, b in zip(placed, placed[1:])),
            "first": list(placed[0]) if placed else None}


def debug_entries(image):
    """Types of the debug directory entries stored from the debug directory's address: the
    directory's own count, and the run of well-formed entries that a stripped image no longer counts."""
    rva, size = image.directories[6]
    entries = []
    while rva and (raw := image.read(image.base + rva + 28 * len(entries), 28)):
        flags, stamp, _, _, kind = struct.unpack_from("<IIHHI", raw)
        if flags or stamp != image.fields["timestamp"] or kind not in DEBUG_TYPES:
            break
        entries.append(DEBUG_TYPES[kind])
    return {"listed": entries[:size // 28], "stored": entries}


def header_fields(retail, image):
    """{field: [original, linked]} for the PE header fields LINK sets."""
    fields = {k: [v, image.fields.get(k)] for k, v in retail.fields.items()}
    fields["section_order"] = [[s[0] for s in retail.sections], [s[0] for s in image.sections]]
    fields["debug_entries"] = [debug_entries(retail), debug_entries(image)]
    return fields


def headers(retail, image):
    """Section sizes, data directories and header fields of both images."""
    table = {}
    for name in dict.fromkeys([s[0] for s in retail.sections] + [s[0] for s in image.sections]):
        a, b = retail.section(name), image.section(name)
        table[name] = {"original": a and [a[1], a[2], a[4]], "linked": b and [b[1], b[2], b[4]]}
    dirs = {DIRECTORIES.get(i, str(i)): [list(retail.directories[i]), list(image.directories[i])]
            for i in range(16) if any(retail.directories[i]) or any(image.directories[i])}
    return {"sections": table, "directories": dirs,
            "characteristics": [retail.characteristics, image.characteristics],
            "fields": header_fields(retail, image)}


def uncovered_spans(pieces, retail):
    """Gaps in the union of placed ranges, clipped to each virtual section."""
    by_section = defaultdict(list)
    for section, va, size, *_ in pieces:
        if size > 0 and section in (".rdata", ".data"):
            by_section[section].append((va, va + size))
    result = {}
    for name in (".rdata", ".data"):
        section = retail.section(name)
        if section is None:
            continue
        _, start, virtual_size, _, _ = section
        end = start + virtual_size
        cursor = start
        gaps = result[name] = []
        for lo, hi in sorted(by_section[name]):
            if hi <= cursor or lo >= end:
                continue
            if lo > cursor:
                gaps.append((cursor, lo))
            cursor = min(end, hi)
        if cursor < end:
            gaps.append((cursor, end))
    return result


def unknown_bytes(pieces, retail):
    """Bytes of each original data section that no placed piece covers."""
    return {name: sum(hi - lo for lo, hi in spans)
            for name, spans in uncovered_spans(pieces, retail).items()}


def table_bytes(retail):
    """Retail bytes explained independently of a placement map. Count shared names once."""
    ranges = []
    imports(retail, ranges=ranges)
    addresses = {va: "imports" for start, size in ranges for va in range(start, start + size)}
    # Only the names can have odd lengths. Accept a trailing zero byte
    # only when the next record or the end of .rdata proves its extent.
    section = retail.section(".rdata")
    starts = {va for va, _ in ranges}
    if section:
        starts.add(section[1] + section[2])
    for start, size in ranges:
        end = start + size
        if (start % 2 == 0 and size % 2 and end + 1 in starts and end not in addresses
                and retail.read(end, 1) == b"\0"):
            addresses[end] = "import_name_padding"
    debug = retail.base + retail.directories[6][0]
    records = debug_entries(retail)["stored"]
    iat, length = retail.directories[12]
    iat += retail.base
    end = iat + length
    if (records and section and section[1] == iat and 0 < length <= len(addresses)
            and end < debug == ((end + 15) & -16)
            and all(addresses.get(va) == "imports" for va in range(iat, end))
            and retail.read(end, debug - end) == bytes(debug - end)):
        addresses.update(dict.fromkeys(range(end, debug), "iat_padding"))
    for va in range(debug, debug + 28 * len(records)):
        addresses[va] = "debug_directory"
    data, text = retail.section(".data"), retail.section(".text")
    if data and text:
        slots = scan_initialiser_slots(data[1], min(data[2], data[4]), retail.dword)
        if all(text[1] <= fn < text[1] + text[2] for fn in slots):
            for group in slots.values():
                for start in group:
                    addresses.update(dict.fromkeys(range(start, start + 4), "initialisers"))
    return addresses


def file_backed_gaps(pieces, retail, image=None, *, input_padding=(), linked_tables=()):
    """Uncovered spans in the original. A unique byte match in the corresponding
    linked section is a location hint only. Never count it as source coverage."""
    tables = table_bytes(retail)
    padding = {(section, va, size): align for section, va, size, align in input_padding
               if align in (2, 4, 8, 16) and size == (-va) % align}
    # Native assembly tables can have different alignment and internal spacing
    # from the original input map. Require the complete linked sections.
    inputs = deque(sorted(linked_tables))
    for (_, end, _), (start, _, align) in pairwise(inputs):
        if align in (2, 4, 8, 16) and 0 < start - end == (-end) % align:
            padding[".data", end, start - end] = align
    result = {}
    for name, gaps in uncovered_spans(pieces, retail).items():
        _, start, _, _, raw_size = retail.section(name)
        file_end = start + raw_size
        linked = image.section(name) if image else None
        if linked:
            _, base, extent, offset, width = linked
            limit = offset + min(extent, width)
        spans = []
        totals = Counter()
        aligned = 0
        internal = 0
        outside = 0
        for lo, hi in gaps:
            if lo >= file_end:
                break
            hi = min(hi, file_end)
            size = hi - lo
            data = retail.read(lo, size)
            span = {"address": lo, "size": size, "nonzero": size - data.count(0)}
            # Do not count the entire span as table data. A gap can straddle
            # padding, a table and an unrelated definition.
            covered = Counter(tables[va] for va in range(lo, hi) if va in tables)
            align = padding.get((name, lo, size))
            if not covered and not span["nonzero"]:
                if name == ".data":
                    while inputs and inputs[0][1] <= lo:
                        inputs.popleft()
                if name == ".data" and inputs and inputs[0][0] < lo and hi < inputs[0][1]:
                    span["linked_input_bytes"] = size
                    internal += size
                elif align:
                    span["input_alignment"] = align
                    aligned += size
            if covered:
                span["table_bytes"] = dict(covered)
                if covered["debug_directory"]:
                    span["debug_directory_bytes"] = covered["debug_directory"]
                totals.update(covered)
                span["nonzero_outside_tables"] = sum(b != 0 and va not in tables
                                                     for va, b in enumerate(data, lo))
            outside += span.get("nonzero_outside_tables", span["nonzero"])
            if linked and span["nonzero"]:
                pos = image.data.find(data, offset, limit)
                if pos >= 0 and image.data.find(data, pos + 1, limit) < 0:
                    span["unique_linked_va"] = base + pos - offset
            spans.append(span)
        spans.sort(key=lambda span: (-span["nonzero"], span["address"]))
        result[name] = {"bytes": sum(span["size"] for span in spans),
                        "nonzero": sum(span["nonzero"] for span in spans),
                        "spans": spans}
        if totals:
            result[name].update(table_bytes=dict(totals), nonzero_outside_tables=outside)
        if aligned:
            result[name]["input_alignment_bytes"] = aligned
        if internal:
            result[name]["linked_input_bytes"] = internal
        result[name]["unexplained_bytes"] = result[name]["bytes"] - sum(totals.values()) - aligned - internal
    return result


def unmeasured(definitions, known):
    """Data definitions of the project's objects that the original's placement does not name:
    {section: count} and the most frequent names."""
    count, names = Counter(), Counter()
    for owner, name, group in definitions:
        if (owner, name) not in known and name not in known:
            count[group] += 1
            names[group + " " + name.replace("?%@", "")] += 1
    return dict(count.most_common()), names.most_common(SAMPLES)


def report(placement, retail_data, image_data, map_text, objects, linked, thunks=(), *, archives=()):
    """Data layout of an unpinned link against the original. `placement` is a source-data link's
    placement.json; `linked` maps each manifest function's original address to its linked address."""
    retail, image = Image(retail_data), Image(image_data)
    contributions, qualified_rows = read_map(map_text, qualify_libraries=True)
    rows = [(owner.rpartition(":")[2], name, va) for owner, name, va in qualified_rows]
    definitions = []
    references = [] if linked and all(va == target for va, target in linked.items()) else None
    bss_bases = set()
    storage = InputStorage(retail, image)
    symbols = object_symbols(objects, qualified_rows, image, definitions=definitions,
                             members=library_objects(archives, qualified_rows),
                             contributions=contributions, references=references, bss_bases=bss_bases, storage=storage)
    project = {p.name.lower() for p in objects}
    placed = [{"section": s[0], "va": s[1], "size": s[2], "name": s[3], "kind": s[4], "object": s[5],
               "project": owner_name(s[5]) in project} for s in placement["symbols"]]
    ordinary = [s for s in placed if s["kind"] not in SEPARATE]
    scopes = scope_table_aliases(ordinary, retail, image, linked, symbols)
    symbols.update({key: va for key, (_, va) in scopes.items()})
    data_start = retail.section(".data")[1]
    initialised_end = max((s["va"] + s["size"] for s in ordinary if s["kind"] != "bss" and s["va"] >= data_start),
                          default=data_start)
    retail_bss = min((s["va"] for s in ordinary if s["kind"] == "bss" and s["va"] >= initialised_end), default=0)
    linked_bss = linked_bss_start(image, contributions, bss_bases)
    starts = {".rdata": (retail.section(".rdata")[1], image.section(".rdata")[1] if image.section(".rdata") else 0),
              ".data": (data_start, image.section(".data")[1] if image.section(".data") else 0),
              ".bss": (retail_bss, linked_bss)}
    groups, moved = defaultdict(list), 0
    locations = locate(ordinary, rows, symbols)
    confirmed = set()
    if references:
        confirmed = locate_aliases(ordinary, locations, references, rows, symbols, retail, image)
    for sym, (va, owner) in zip(ordinary, locations):
        group = ".rdata" if sym["va"] < data_start else ".bss" if retail_bss and sym["va"] >= retail_bss else ".data"
        groups[group].append((sym["va"], va, sym))
        moved += va is not None and owner != owner_name(sym["object"])
    names = defaultdict(list)
    for owner, name, va in rows:
        names[va].append(f"{owner}:{name}")
    confirmed.update((owner_name(s["object"]), normal_name(s["name"])) for s in placed)
    known = confirmed | {normal_name(s["name"]) for s in placed}
    known.update((owner, native_name) for (owner, _), (native_name, _) in scopes.items())
    counts, common = unmeasured(definitions, known)
    pieces = placement.get("pieces", ())
    uncovered = unknown_bytes(pieces, retail)
    exact_data = groups[".data"] and all(va == target for va, target, _ in groups[".data"])
    files = file_backed_gaps(pieces, retail, image, input_padding=placement.get("input_padding", ()),
                             linked_tables=storage.tables if exact_data else ())
    zero_fill = {name: size - files[name]["bytes"] for name, size in uncovered.items()}
    storage_counts = {"unexplained_bytes": zero_fill.get(".data", 0)}
    original, actual = retail.section(".data"), image.section(".data")
    # A shorter .rdata can move all of .data by a page. Translate the gaps
    # only if the file boundary, BSS start and every measured offset agree.
    delta = actual[1] - original[1] if actual else 0
    if (storage_counts["unexplained_bytes"] and actual and original[2] == actual[2]
            and original[4] == actual[4] and retail_bss and linked_bss and retail_bss + delta == linked_bss
            and all(va + delta == target for va, target, _ in groups[".bss"])):
        file_end = original[1] + original[4]
        gaps = [(max(lo, file_end) + delta, hi + delta)
                for lo, hi in uncovered_spans(pieces, retail)[".data"] if hi > file_end]
        storage_counts = storage.account_bss(qualified_rows, linked_bss, actual[1] + actual[2], gaps, delta=delta)
    return {"sections": {g: dict(measure(groups[g], *starts[g]), start=list(starts[g])) for g in GROUPS},
            "supplied_by_other_object": moved,
            "vtable_targets": compare_vtables(groups[".rdata"], retail, image, linked),
            "initialisers": compare_initialisers(retail, image, contributions, linked, names),
            "imports": compare_imports(retail, image),
            "import_thunks": compare_thunks(thunks, rows, image),
            "headers": headers(retail, image),
            "original_bytes_without_source": uncovered,
            "zero_fill_without_source": zero_fill,
            "bss_storage": storage_counts,
            "file_backed_gaps": files,
            "project_data_without_original_address": counts,
            "project_data_without_original_address_common": common}
