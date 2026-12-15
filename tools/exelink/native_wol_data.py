# SPDX-License-Identifier: MIT
"""Restore the closed WOL writable and read-only COMDAT runs."""

from collections import defaultdict
import struct

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import CLASS_STATIC, COMDAT_ANY, REL_DIR32, read_symbols, section_alignment
from hybrid import Retail
from native_comdats import reorder
from native_rtti import descriptors
from rttimap import TYPE_INFO_VTABLE
import paths


WRITABLE = (0x0084A960, 0x0084D6A8)
READONLY = (0x007F76B0, 0x007F7904)
COMDAT_LARGEST = 6
WEAK_EXTERNAL = 105
WEAK_SEARCH_LIBRARY = 2


def align(up_to, boundary):
    return (up_to + boundary - 1) & -boundary


def closed_span(raw, items, start, end, read_retail):
    """Check that the retail slots cover a complete aligned contribution."""
    cursor = start
    for address, section in items:
        if address != align(cursor, section_alignment(raw, section.number)):
            return False
        if read_retail(cursor, address - cursor) != bytes(address - cursor):
            return False
        cursor = address + len(section.data)
    return cursor <= end and read_retail(cursor, end - cursor) == bytes(end - cursor)


def signature(obj, section):
    return (section.data, section.flags,
            tuple((rel.offset, rel.type, obj.by_index[rel.symbol].name) for rel in section.relocs))


def closed_run(obj, raw, sections, start, next_alignment, earlier, section_name, *, extents=None):
    numbers = {section.number for section in sections}
    if len(numbers) != len(sections) or not numbers:
        return False
    for section in obj.sections[min(numbers) - 1:max(numbers)]:
        if section.name != section_name or not section.data or section.number in numbers:
            continue
        label = [s for s in obj.symbols if s.section == section.number and s.storage == STORAGE_EXTERNAL]
        if len(label) != 1 or earlier.get(label[0].name) != (label[0].value, signature(obj, section)):
            return False

    def extent(order):
        position = start
        for section in order:
            position = align(position, section_alignment(raw, section.number)) + len(section.data)
        return align(position, next_alignment)

    before = extent(sorted(sections, key=lambda s: s.number))
    after = extent(sections)
    return before == after if extents is None else (before, after) == extents


WRITABLE_STRING = 0xC0301040  # Four-byte-aligned writable COMDAT.
ASSOCIATIVE = 5


def writable_literals(raw, obj):
    """Collect independent, writable string COMDATs with no section references."""
    table, = struct.unpack_from("<I", raw, 8)
    sections = defaultdict(list)
    dependents = set()
    for record in read_symbols(raw):
        index, name, value, number, storage, auxiliary = record
        if number <= 0:
            continue
        sections[number].append(record)
        if (value == 0 and storage == CLASS_STATIC and auxiliary == 1
                and name == obj.sections[number - 1].name):
            aux_at = table + 18 * (index + 1)
            if raw[aux_at + 14] == ASSOCIATIVE:
                dependents.add(struct.unpack_from("<h", raw, aux_at + 12)[0])

    refs = {r.symbol for sec in obj.sections for r in sec.relocs}
    found = {}
    for sec in obj.sections:
        if (sec.name != ".data" or sec.flags != WRITABLE_STRING or not sec.data
                or sec.relocs or sec.number in dependents or len(sections[sec.number]) != 2):
            continue
        definition, symbol = sorted(sections[sec.number], key=lambda r: r[4] == STORAGE_EXTERNAL)
        def_idx, def_name, def_value, _, storage, aux = definition
        sym_idx, name, value, _, cls, sym_aux = symbol
        def_aux = table + 18 * (def_idx + 1)
        header = 20 + 40 * (sec.number - 1)
        if ((def_name, def_value, storage, aux) != (".data", 0, CLASS_STATIC, 1)
                or cls != STORAGE_EXTERNAL or value or sym_aux or not name.startswith("??_C@")
                or raw[def_aux + 14] != COMDAT_ANY or def_idx in refs
                or struct.unpack_from("<H", raw, header + 34)[0]
                or obj.by_index[sym_idx].type):
            continue
        found[name] = sec
    return found


def writable_group(raw, obj, records, read_retail, earlier):
    available = writable_literals(raw, obj)
    available.update(descriptors(raw, obj))
    expected = sorted((va, size, name, kind) for lane, va, size, name, kind, owner in records
                      if lane == ".data" and owner == "wonline.obj"
                      and WRITABLE[0] <= va < WRITABLE[1])
    type_info = {va for _, va, _, name, _, _ in records if name == TYPE_INFO_VTABLE}
    body = []
    for address, size, name, kind in expected:
        section = available.get(name)
        if section is None or name in earlier or len(section.data) != size or kind not in ("rtti", "string"):
            return []
        skip = 4 if kind == "rtti" else 0
        if skip and type_info != {int.from_bytes(read_retail(address, skip), "little")}:
            return []
        if section.data[skip:] != read_retail(address + skip, size - skip):
            return []
        body.append((address, section))
    if len(body) != 426 or not closed_span(raw, body, *WRITABLE, read_retail):
        return []
    order = [section for _, section in body]
    # In source order all four RTTI descriptors need four bytes of alignment.
    # Retail order needs only two such gaps. Check both extents before sorting.
    if not closed_run(obj, raw, order, WRITABLE[0], 8, earlier, ".data", extents=(WRITABLE[1] + 8, WRITABLE[1])):
        return []
    return order


def readonly_group(raw, obj, records, starts, read_retail, earlier):
    positions = defaultdict(set)
    for _, address, _, name, _, _ in records:
        positions[name].add(address)
    for row in starts:
        positions[row["symbol"]].add(row["address"])
    table, = struct.unpack_from("<I", raw, 8)
    comdats, aliases = set(), {}
    for index, name, value, section, storage, auxiliary in read_symbols(raw):
        if section > 0 and name == ".rdata" and value == 0 and storage == CLASS_STATIC and auxiliary == 1:
            if raw[table + 18 * index + 32] in (COMDAT_ANY, COMDAT_LARGEST):
                comdats.add(section)
        if section == 0 and storage == WEAK_EXTERNAL and auxiliary == 1 and name.startswith("??_E"):
            target, search = struct.unpack_from("<II", raw, table + 18 * (index + 1))
            if (search == WEAK_SEARCH_LIBRARY and target in obj.by_index
                    and obj.by_index[target].name == "??_G" + name[4:]):
                aliases[name] = obj.by_index[target].name

    pieces = {}
    for symbol in obj.symbols:
        if symbol.section not in comdats or symbol.storage != STORAGE_EXTERNAL or symbol.name in earlier:
            continue
        if not symbol.name.startswith(("??_7", "__real@")) or len(positions[symbol.name]) != 1:
            continue
        address = next(iter(positions[symbol.name])) - symbol.value
        if READONLY[0] <= address < READONLY[1]:
            if address in pieces:
                return []
            pieces[address] = obj.sections[symbol.section - 1]
    if len(pieces) != 9:
        return []

    ordered = sorted(pieces.items())
    for address, section in ordered:
        expected = read_retail(address, len(section.data))
        body = bytearray(section.data)
        for rel in section.relocs:
            if rel.type != REL_DIR32 or rel.offset + 4 > len(body):
                return []
            name = obj.by_index[rel.symbol].name
            value, = struct.unpack_from("<I", expected, rel.offset)
            addend, = struct.unpack_from("<I", body, rel.offset)
            if value - addend not in positions[aliases.get(name, name)]:
                return []
            struct.pack_into("<I", body, rel.offset, value)
        if body != expected:
            return []
    if not closed_span(raw, ordered, *READONLY, read_retail):
        return []
    order = [section for _, section in ordered]
    return order if closed_run(obj, raw, order, READONLY[0], 8, earlier, ".rdata") else []


def stage(objects, out, placement, starts):
    if not placement or not paths.RETAIL.is_file():
        return objects
    candidates = [path for path in objects if path.name == "wonline.obj"]
    if len(candidates) != 1:
        return objects
    path, = candidates
    raw = path.read_bytes()
    obj = CoffObject(raw)
    records = placement["symbols"]
    names = {s.name for s in obj.symbols if s.section > 0 and s.storage == STORAGE_EXTERNAL
             and obj.sections[s.section - 1].name in (".data", ".rdata")}
    earlier = {}
    for previous in objects[:objects.index(path)]:
        payload = previous.read_bytes()
        matches = [row for row in read_symbols(payload)
                   if row[3] > 0 and row[4] == STORAGE_EXTERNAL and row[1] in names]
        if not matches:
            continue
        old = CoffObject(payload)
        for index, *_ in matches:
            symbol = old.by_index[index]
            section = old.sections[symbol.section - 1]
            proof = (symbol.value, signature(old, section))
            if earlier.setdefault(symbol.name, proof) != proof:
                earlier[symbol.name] = None
    read = Retail(paths.RETAIL).fill
    writable = writable_group(raw, obj, records, read, earlier)
    readonly = readonly_group(raw, obj, records, starts, read, earlier)
    if not writable or not readonly:
        return objects
    groups = [[section.number for section in order] for order in (writable, readonly)]
    if all(group == sorted(group) for group in groups):
        return objects
    staged = out / "retail-wol-data" / path.name
    staged.parent.mkdir(parents=True, exist_ok=True)
    staged.write_bytes(reorder(raw, obj, groups))
    return [staged if other == path else other for other in objects]
