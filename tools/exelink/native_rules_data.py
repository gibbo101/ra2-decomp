# SPDX-License-Identifier: MIT
"""Restore the Rules INI section pointers to the read-only contribution."""

import struct

from coffgen import REL_DIR32, SCN_LNK_COMDAT
from hybrid import Retail
from native_comdats import reorder
from native_filename_pools import literals
from place_reconstructed import Object
import paths


RULES_GEOMETRY = 0x007F0C68
SECTION_POINTERS = 0x007F0C78
SECTION_COUNT = 32
POINTER_SIZE = 4
GEOMETRY_SIZE = SECTION_POINTERS - RULES_GEOMETRY
LAND_COUNT = 12
BUTTON_LIST = 0x00839D10
LAND_NAMES = 0x00839D68


def c_string(read, address, limit):
    """Read one complete string without including the subsequent literal."""
    value = read(address, limit)
    end = value.find(b"\0")
    if end < 0:
        raise ValueError("unexpected Rules section name")
    return value[:end + 1]


def section_symbols(obj, section):
    definition = obj.section_definition(section)
    return {s.index: s for s in obj.coff.symbols
            if s.section == section.number and s.index != definition.index}


def section_by_name(obj, name):
    section, = [s for s in obj.coff.sections if s.name == name and s.data and not s.flags & SCN_LNK_COMDAT]
    return section


def pointer_string(obj, section, offset, reference):
    if (reference.type != REL_DIR32 or reference.offset != offset
            or section.data[offset:offset + POINTER_SIZE] != bytes(POINTER_SIZE)):
        raise ValueError("unexpected Rules pointer relocation")
    literal = obj.coff.by_index[reference.symbol]
    if literal.section <= 0 or not literal.name.startswith("??_C@"):
        raise ValueError("Rules pointer does not name a compiled string literal")
    payload = obj.coff.sections[literal.section - 1].data
    return c_string(lambda a, n: payload[a:a + n], literal.value, len(payload) - literal.value)


def replace_section(obj, section, payload, relocations):
    slot = section.number - 1
    obj.data[slot] = bytes(payload)
    obj.relocations[slot] = relocations
    record = obj.section_definition(section).index + 1
    struct.pack_into("<IH", obj.records[record], 0, len(payload), len(relocations))


def order_land_names(raw, read):
    """Move the intact land table behind the five section names that precede it on CD."""
    obj = Object(raw)
    data = [s for s in obj.coff.sections if s.name == ".data" and s.data]
    if len(data) < 6:
        return raw
    land, *names = data[:6]
    if (land.flags != 0xC0300040 or land.data != bytes(POINTER_SIZE * LAND_COUNT)
            or len(land.relocs) != LAND_COUNT):
        return raw
    labels = list(section_symbols(obj, land).values())
    if len(labels) != 1 or labels[0].value or not labels[0].name.startswith("_?_lands@"):
        return raw

    # All six sections have four-byte alignment, so both orders end at the
    # same address. Leave the five literal COMDATs independently foldable.
    strings = literals(raw)
    cursor = BUTTON_LIST
    for section in names:
        if section.number not in strings:
            return raw
        size = len(section.data)
        width = (size + 3) & ~3
        if cursor + width > LAND_NAMES or read(cursor, width) != section.data.ljust(width, b"\0"):
            return raw
        cursor += width
    if cursor != LAND_NAMES:
        return raw
    for i, reference in enumerate(land.relocs):
        offset = i * POINTER_SIZE
        address, = struct.unpack("<I", read(LAND_NAMES + offset, POINTER_SIZE))
        if pointer_string(obj, land, offset, reference) != c_string(read, address, 64):
            return raw
    return reorder(raw, obj.coff, [[s.number for s in names + [land]]])


def restore(raw, retail):
    obj = Object(raw)
    writable = section_by_name(obj, ".data")
    readonly = section_by_name(obj, ".rdata")
    read = retail.fill
    fixed_prefix = read(RULES_GEOMETRY, GEOMETRY_SIZE)
    definitions = {obj.section_definition(s).index for s in (writable, readonly)}
    if (readonly.data[:GEOMETRY_SIZE] != fixed_prefix
            or any(obj.lines[s.number - 1] for s in (writable, readonly))
            or any(r.symbol in definitions for s in obj.coff.sections for r in s.relocs)):
        raise ValueError("unexpected references to the Rules data contribution")

    w_symbols = section_symbols(obj, writable)
    r_symbols = section_symbols(obj, readonly)
    land, = [s for s in w_symbols.values() if s.name.startswith("_?_lands@")]
    land_start = land.value
    land_end = land_start + LAND_COUNT * POINTER_SIZE
    locations = {}
    readonly_payload = bytearray(fixed_prefix)
    land_data = writable.data[land_start:land_end]
    land_relocations = []
    for section, names, start in ((writable, w_symbols, 0), (readonly, r_symbols, GEOMETRY_SIZE)):
        fixups = {r.offset: r for r in section.relocs}
        expected_fixups = range(start, len(section.data), POINTER_SIZE)
        if len(section.data) % POINTER_SIZE or len(fixups) != len(section.relocs) or fixups.keys() != set(expected_fixups):
            raise ValueError("Rules pointer table is incomplete")
        offsets = {s.value: s for s in names.values() if s.value >= start}
        if len(offsets) != sum(s.value >= start for s in names.values()):
            raise ValueError("unexpected Rules pointer alias")
        for at in expected_fixups:
            relocation = fixups[at]
            literal = pointer_string(obj, section, at, relocation)
            if section is writable and land_start <= at < land_end:
                if at != land_start and at in offsets:
                    raise ValueError("unexpected symbol inside the land name table")
                land_relocations.append((at - land_start, relocation.symbol, relocation.type))
            else:
                symbol = offsets.get(at)
                if symbol is None or literal in locations:
                    raise ValueError("missing or ambiguous Rules section pointer")
                locations[literal] = (symbol.index, relocation.symbol)
        if any(s.value >= len(section.data) or s.value % POINTER_SIZE for s in names.values()):
            raise ValueError("unexpected Rules data symbol boundary")

    if len(locations) != SECTION_COUNT or len(land_relocations) != LAND_COUNT:
        raise ValueError("unexpected number of Rules section or land name pointers")
    readonly_relocations = []
    for index in range(SECTION_COUNT):
        address = SECTION_POINTERS + index * POINTER_SIZE
        target, = struct.unpack("<I", read(address, POINTER_SIZE))
        literal = c_string(read, target, 64)
        if literal not in locations:
            raise ValueError(f"unknown Rules section pointer at 0x{address:08X}")
        symbol, destination = locations.pop(literal)
        offset = len(readonly_payload)
        struct.pack_into("<Ih", obj.records[symbol], 8, offset, readonly.number)
        readonly_payload.extend(bytes(POINTER_SIZE))
        readonly_relocations.append((offset, destination, REL_DIR32))

    struct.pack_into("<I", obj.records[land.index], 8, 0)
    replace_section(obj, writable, land_data, land_relocations)
    replace_section(obj, readonly, readonly_payload, readonly_relocations)
    return order_land_names(obj.build(), read)


def stage(objects, out):
    if not paths.RETAIL.is_file():
        return objects
    rules = [path for path in objects if path.name.lower() == "rules.obj"]
    if not rules:
        return objects
    source, = rules
    output = out / "retail-rules" / source.name
    converted = restore(source.read_bytes(), Retail(paths.RETAIL))
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(converted)
    return [output if path == source else path for path in objects]
