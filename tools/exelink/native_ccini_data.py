# SPDX-License-Identifier: MIT
"""Restore CCINI's audited ordinary tables, pooled strings and descriptors."""

from collections import Counter, defaultdict
import struct

import paths
from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import CLASS_STATIC, REL_DIR32, read_symbols, section_alignment, truncate_section
from hybrid import Retail
from native_comdats import reorder


BEGIN = 0x0081B958
TABLES_END = 0x0081BAC8
END = 0x0081C1C0
TABLES = {
    "__pips": (0x0081B958, 88),
    "__pipscales": (0x0081B9B0, 40),
    "__foundations": (0x0081B9D8, 176),
    "?_mzones@@3PAPBDA": (0x0081BA88, 52),
    "__vhpscan": (0x0081BABC, 12),
}


def move_tables(raw, obj, definitions, retail_addresses, read_retail):
    """Repack the existing section and update its symbol values and DIR32 sites."""
    if not TABLES.keys() <= definitions.keys():
        return None
    owners = {definitions[name].section for name in TABLES}
    if len(owners) != 1:
        return None
    number, = owners
    section = obj.sections[number - 1]
    header = 20 + 40 * (number - 1)
    if (section.name != ".data" or section.flags != 0xC0400040 or len(section.data) != 372
            or struct.unpack_from("<H", raw, header + 34)[0]):
        return None
    table, = struct.unpack_from("<I", raw, 8)
    members = [s for s in read_symbols(raw) if s[3] == number]
    descriptors = [s[0] for s in members if s[1:] == (".data", 0, number, CLASS_STATIC, 1)]
    if len(descriptors) != 1:
        return None
    descriptor, = descriptors
    if ({s[1] for s in members if s[0] != descriptor} != TABLES.keys()
            or len(members) != len(TABLES) + 1
            or any(s[5] or obj.by_index[s[0]].type for s in members if s[0] != descriptor)
            or any(rel.symbol == descriptor for sec in obj.sections for rel in sec.relocs)):
        return None

    dest = bytearray(TABLES_END - BEGIN)
    expected = bytearray(read_retail(BEGIN, len(dest)))
    bound = {}
    values = {}
    for name, (address, width) in TABLES.items():
        sym = definitions[name]
        if not 0 <= sym.value <= len(section.data) - width:
            return None
        after = address - BEGIN
        for k in range(width):
            if sym.value + k in bound:
                return None
            bound[sym.value + k] = after + k
        dest[after:after + width] = section.data[sym.value:sym.value + width]
        values[sym.index] = after
    if any(byte for off, byte in enumerate(section.data) if off not in bound):
        return None

    relocs = []
    for rel in section.relocs:
        at = bound.get(rel.offset)
        if (rel.type != REL_DIR32 or at is None
                or any(bound.get(rel.offset + k) != at + k for k in range(4))
                or dest[at:at + 4] != bytes(4)):
            return None
        pointer, = struct.unpack_from("<I", expected, at)
        if pointer not in retail_addresses.get(obj.by_index[rel.symbol].name, ()):
            return None
        expected[at:at + 4] = bytes(4)
        relocs.append((at, rel.symbol, rel.type))
    if dest != expected or len({row[0] for row in relocs}) != len(relocs):
        return None

    edited = bytearray(raw)
    body, refs = struct.unpack_from("<II", raw, header + 20)
    edited[body:body + len(dest)] = dest
    for n, rel in enumerate(sorted(relocs)):
        struct.pack_into("<IIH", edited, refs + 10*n, *rel)
    for index, offset in values.items():
        struct.pack_into("<I", edited, table + 18*index + 8, offset)
    return truncate_section(edited, number, len(dest)), number


def reorder_ccini(raw, symbols, read_retail):
    rows = []
    retail = defaultdict(set)
    for sec, va, size, name, kind, owner in symbols:
        retail[name].add(va)
        if sec == ".data" and owner == "ccini.obj" and BEGIN <= va < END:
            rows.append((va, size, name, kind))
    if Counter(kind for _,_,_,kind in rows) != {"string": 117, "rtti": 14, "global": 5}:
        return raw
    if {name: (va,size) for va,size,name,kind in rows if kind == "global"} != TABLES:
        return raw
    obj = CoffObject(raw)
    names = {s.name: s for s in obj.symbols if s.section > 0}
    moved = move_tables(raw, obj, names, retail, read_retail)
    if moved is None:
        return raw
    updated, ordinary = moved
    obj = CoffObject(updated)
    order = [ordinary]
    cursor = TABLES_END
    for va,size,name,kind in sorted(rows):
        if kind == "global":
            continue
        sym = names.get(name)
        if sym is None or sym.value or sym.storage != STORAGE_EXTERNAL:
            return raw
        part = obj.sections[sym.section - 1]
        align = section_alignment(updated, part.number)
        if (part.name != ".data" or len(part.data) != size
                or (cursor + align - 1) & -align != va
                or read_retail(cursor, va-cursor) != bytes(va-cursor)):
            return raw
        expected = read_retail(va, size)
        if kind == "string":
            if part.relocs or part.data != expected:
                return raw
        else:
            if len(part.relocs) != 1:
                return raw
            rel, = part.relocs
            if ((rel.offset, rel.type, obj.by_index[rel.symbol].name)
                    != (0, REL_DIR32, "??_7type_info@@6B@") or part.data != bytes(4) + expected[4:]):
                return raw
        order.append(part.number)
        cursor = va + size
    if cursor > END or len(set(order)) != len(order) or read_retail(cursor, END-cursor) != bytes(END-cursor):
        return raw

    selected = set(order)
    for sec in obj.sections[min(order) - 1:max(order)]:
        if sec.number in selected or sec.name != ".data" or not sec.data:
            continue
        # The unselected writable COMDATs in the range fold to earlier modules.
        names_in_section = [s.name for s in obj.symbols
                            if s.section == sec.number and s.storage == STORAGE_EXTERNAL]
        if (sec.relocs or len(names_in_section) != 1
                or not any(addr < BEGIN and sec.data == read_retail(addr, len(sec.data))
                           for addr in retail[names_in_section[0]])):
            return raw
    changed = reorder(updated, obj, [order])
    return changed if changed != updated else raw


def stage(objects, out, placement):
    matches = [path for path in objects if path.name == "ccini.obj"]
    if len(matches) != 1 or not placement or not paths.RETAIL.is_file():
        return objects
    source, = matches
    raw = source.read_bytes()
    changed = reorder_ccini(raw, placement["symbols"], Retail(paths.RETAIL).fill)
    if changed == raw:
        return objects
    target = out / "retail-ccini" / source.name
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(changed)
    return [target if path == source else path for path in objects]
