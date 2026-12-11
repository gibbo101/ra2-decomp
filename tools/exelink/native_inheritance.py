# SPDX-License-Identifier: MIT
"""Restore the VC6 RTTI for base subobjects currently represented as members."""

import struct

import datasource
from verify_vtable import parse_coff_bytes
from coff import CoffObject
from coffgen import (ALIGN, CLASS_EXTERNAL, CLASS_STATIC, COMDAT_ANY, ObjectWriter, REL_DIR32, read_symbols,
                     SCN_CNT_INITIALIZED_DATA, SCN_LNK_COMDAT, SCN_MEM_READ, SCN_MEM_WRITE)
from hybrid import Retail
from native_rules_data import replace_section
from place_reconstructed import Object
import paths


# The archived Anim and Techno classes inherit these bases. The CD's PMDs
# confirm the subobject offsets in the expanded YR classes.
ANIM_BASE = ("??_R1KM@?0A@A@StageClass@@8", "StageClass", 0xAC)
TECHNO_BASES = (
    ("??_R1PA@?0A@A@FlasherClass@@8", "FlasherClass", 0xF0),
    ("??_R1PI@?0A@A@StageClass@@8", "StageClass", 0xF8),
)
TECHNO_ROOT = "??_R1A@?0A@A@TechnoClass@@8"
OBJECT_ROOT = "??_R1A@?0A@A@ObjectClass@@8"
TYPE_INFO = "??_7type_info@@6B@"
HIERARCHIES = {
    "aircraft.obj": ("AircraftClass", 0x007FB4B0),
    "anim.obj": ("AnimClass", 0x007FBA50),
    "building.obj": ("BuildingClass", 0x007FC350),
    "foot.obj": ("FootClass", 0x00800938),
    "infantry.obj": ("InfantryClass", 0x008033A8),
    "techno.obj": ("TechnoClass", 0x0080C048),
    "unit.obj": ("UnitClass", 0x0080CC58),
}
STAGE_TYPE = 0x00817AB8
FLASHER_TYPE = 0x00817AD8
OBJECT_TYPE = 0x00817AF8


def type_symbol(name):
    return "??_R0?AV" + name + "@@@8"


def rtti_record(obj, name):
    symbol = obj.externals.get(name)
    if symbol is None or symbol.section <= 0 or symbol.value or symbol.type:
        raise ValueError(f"missing ordinary RTTI definition {name}")
    section = obj.coff.sections[symbol.section - 1]
    definition = obj.section_definition(section)
    if (section.name != ".rdata$r" or not section.flags & SCN_LNK_COMDAT
            or obj.records[definition.index + 1][14] != COMDAT_ANY
            or obj.lines[section.number - 1]
            or {s.index for s in obj.coff.symbols if s.section == section.number}
            != {symbol.index, definition.index}):
        raise ValueError(f"unsupported RTTI COMDAT {name}")
    return section


def targets(obj, section, offsets):
    """Return the compiled pointer targets after validating their relocations."""
    if tuple(r.offset for r in section.relocs) != tuple(offsets):
        raise ValueError("unexpected RTTI pointer offsets")
    labels = [obj.coff.by_index[r.symbol] for r in section.relocs]
    if any(r.type != REL_DIR32 or section.data[r.offset:r.offset + 4] != bytes(4)
           or s.storage != CLASS_EXTERNAL for r, s in zip(section.relocs, labels)):
        raise ValueError("unexpected RTTI pointer relocation")
    return [s.name for s in labels]


def words(read, address, count):
    return struct.unpack(f"<{count}I", read(address, count * 4))


def retail_bases(read, address, header):
    original = words(read, address, 4)
    if original[:3] != header or not 0 < header[2] <= 32:
        raise ValueError(f"unexpected retail RTTI hierarchy at {address:#x}")
    for descriptor in words(read, original[3], header[2]):
        type_va, count, offset, pdisp, vdisp, attributes = words(read, descriptor, 6)
        typed_name = read(type_va + 8, 96).partition(b"\0")[0]
        if not typed_name.startswith(b".?") or not typed_name.endswith(b"@@"):
            raise ValueError(f"unexpected retail type name at {type_va:#x}")
        yield "??_R0" + typed_name[1:].decode("ascii") + "@8", (
            count, offset, pdisp, vdisp, attributes)


def read_hierarchy(obj, classname):
    array_name = "??_R2" + classname + "@@8"
    hierarchy = rtti_record(obj, "??_R3" + classname + "@@8")
    array = rtti_record(obj, array_name)
    signature, attributes, count, _ = struct.unpack("<4I", hierarchy.data)
    tail = len(array.data) - 4 * count
    if (targets(obj, hierarchy, (12,)) != [array_name] or not 0 < count <= 30
            or tail not in (0, 1) or array.data != bytes(len(array.data))):
        raise ValueError(f"unexpected RTTI hierarchy for {classname}")
    names = targets(obj, array, range(0, 4 * count, 4))
    if len(set(names)) != count:
        raise ValueError(f"repeated RTTI entries for {classname}")
    return array, hierarchy, tail, names, (signature, attributes)


def external(obj, name):
    symbol = obj.externals.get(name)
    return symbol.index if symbol is not None else obj.add_symbol(name, 0, 0, 0, CLASS_EXTERNAL)


def add_type(obj, name, address, read):
    symbol = type_symbol(name)
    data = bytes(8) + (".?AV" + name + "@@\0").encode("ascii")
    if (symbol in obj.externals or TYPE_INFO not in obj.externals
            or read(address, 4) != read(OBJECT_TYPE, 4)
            or read(address + 4, len(data) - 4) != data[4:]):
        raise ValueError(f"unexpected {name} type descriptor")
    writer = ObjectWriter()
    flags = ALIGN[8] | SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ | SCN_MEM_WRITE | SCN_LNK_COMDAT
    writer.sections.append((".data", flags, data, [], True))
    template = Object(writer.build())
    new = obj.add_data_section(template, template.coff.sections[0])
    auxiliary = obj.records[-1]
    index = obj.add_symbol(symbol, 0, new, 0, CLASS_EXTERNAL)
    obj.relocations[new - 1] = [(0, obj.externals[TYPE_INFO].index, REL_DIR32)]
    struct.pack_into("<H", auxiliary, 4, 1)
    return new, index


def order_aircraft_types(raw, records):
    """Keep the two restored base descriptors before ObjectClass."""
    obj = CoffObject(raw)
    anchor, = [s for s in obj.symbols if s.name == type_symbol("ObjectClass")
               and s.section > 0 and s.value == 0 and s.storage == CLASS_EXTERNAL]
    entries = [s.number for s in obj.sections
               if anchor.section <= s.number and s.name == ".data" and s.data]
    if not entries or entries[0] != anchor.section or entries[-2:] != records:
        raise ValueError("unexpected aircraft writable RTTI order")
    indices = dict(zip(records + entries[:-2], entries))
    ordered = bytearray(raw)
    for old, new in indices.items():
        source, target = (20 + 40 * (number - 1) for number in (old, new))
        ordered[target:target + 40] = raw[source:source + 40]

    symbol_table = struct.unpack_from("<I", raw, 8)[0]
    for index, name, value, section, storage, auxiliary in read_symbols(raw):
        if section <= 0:
            continue
        offset = symbol_table + 18 * index
        current = indices.get(section, section)
        if current != section:
            struct.pack_into("<h", ordered, offset + 12, current)
        # An associative COMDAT's section-definition record follows its symbol.
        if storage == CLASS_STATIC and not value and auxiliary == 1 and raw[offset + 32] == 5:
            parent = struct.unpack_from("<h", raw, offset + 30)[0]
            target = indices.get(parent, parent)
            if target != parent or current != section:
                if target >= current:
                    raise ValueError(f"unexpected associative RTTI section {name}")
                struct.pack_into("<h", ordered, offset + 30, target)
    return bytes(ordered)


def insert_base_records(obj, carrier, bases, *, type_indices=None):
    type_indices = type_indices or {}
    section = rtti_record(obj, carrier)
    definition = obj.section_definition(section)
    if any(index == definition.index for relocations in obj.relocations for _, index, _ in relocations):
        raise ValueError(f"unsupported section-base relocation for {carrier}")
    records, relocations, symbols = bytearray(), [], {}
    for name, clazz, offset in bases:
        if name in obj.externals:
            raise ValueError(f"RTTI base already defined in the carrier: {name}")
        symbols[name] = obj.add_symbol(name, len(records), section.number, 0, CLASS_EXTERNAL)
        target = type_indices.get(clazz)
        if target is None:
            target = external(obj, type_symbol(clazz))
        relocations.append((len(records), target, REL_DIR32))
        records.extend(struct.pack("<IIIiII", 0, 0, offset, -1, 0, 0))
    original = obj.relocations[section.number - 1]
    relocations.extend((offset + len(records), index, kind) for offset, index, kind in original)
    struct.pack_into("<I", obj.records[obj.externals[carrier].index], 8, len(records))
    replace_section(obj, section, records + obj.data[section.number - 1], relocations)
    return symbols


def restore(raw, owner, read):
    classname, address = HIERARCHIES[owner]
    obj = Object(raw)
    is_anim = owner == "anim.obj"
    bases = (ANIM_BASE,) if is_anim else TECHNO_BASES
    array, hierarchy, tail, names, attributes = read_hierarchy(obj, classname)
    records = [rtti_record(obj, name) for name in names]
    old_fields = [struct.unpack("<5I", record.data[4:]) for record in records]
    ancestry = names[0] if is_anim else TECHNO_ROOT
    if ancestry not in names or (is_anim and ancestry != "??_R1A@?0A@A@AnimClass@@8"):
        raise ValueError(f"missing RTTI ancestry for {classname}")
    first = names.index(ancestry)
    split = first + 1 + old_fields[first][0]
    if split > len(names) or (is_anim and split != len(names)):
        raise ValueError(f"invalid RTTI subtree for {classname}")
    array_base = obj.section_definition(array).index
    if any(r.symbol == array_base for section in obj.coff.sections for r in section.relocs):
        raise ValueError(f"unsupported section-base relocation for {classname}")

    updated = [((d[0] + len(bases), *d[1:]) if i <= first < i + 1 + d[0] else d)
               for i, d in enumerate(old_fields)]
    expected = [(targets(obj, record, (0,))[0], fields)
                for record, fields in zip(records, updated)]
    expected[split:split] = [(type_symbol(clazz), (0, offset, 0xFFFFFFFF, 0, 0))
                            for _, clazz, offset in bases]
    header = (*attributes, len(expected))
    if list(retail_bases(read, address, header)) != expected:
        raise ValueError(f"compiled and retail RTTI disagree for {classname}")

    for record, before, after in zip(records, old_fields, updated):
        if before != after:
            replace_section(obj, record, bytes(4) + struct.pack("<5I", *after),
                            obj.relocations[record.number - 1])
    ordered_types = []
    if owner == "aircraft.obj":
        type_indices = {}
        for base, position in (("StageClass", STAGE_TYPE), ("FlasherClass", FLASHER_TYPE)):
            section, index = add_type(obj, base, position, read)
            ordered_types.append(section)
            type_indices[base] = index
        shared = insert_base_records(obj, OBJECT_ROOT, reversed(bases), type_indices=type_indices)
    elif is_anim:
        shared = insert_base_records(obj, names[0], bases)
    else:
        shared = {name: external(obj, name) for name, _, _ in bases}

    indices = [obj.externals[name].index for name in names]
    indices[split:split] = [shared[name] for name, _, _ in bases]
    array_relocations = [(i * 4, index, REL_DIR32) for i, index in enumerate(indices)]
    replace_section(obj, array, bytes(4 * len(indices) + tail), array_relocations)
    replace_section(obj, hierarchy, struct.pack("<4I", *header, 0), obj.relocations[hierarchy.number - 1])
    output = obj.build()
    return order_aircraft_types(output, ordered_types) if ordered_types else output


def pinned_candidates(path, raw, retail, regions, names):
    """Verify the restored hierarchy's bytes and relocation targets for the pinned data link."""
    if path.name not in HIERARCHIES:
        return []
    try:
        restored = restore(raw, path.name, retail.fill)
    except ValueError:
        # Other source revisions can have a different hierarchy. Their compiled
        # records still go through the ordinary source-data placement pass.
        return []
    pieces, _ = datasource.candidates(path, parse_coff_bytes(restored), restored,
                                      lambda _, symbol: names.address(symbol["name"]),
                                      datasource.Resolver(names), retail, regions)
    return [piece for piece in pieces if piece["kind"] == "rtti"]


def stage(objects, out):
    selected = [path for path in objects if path.name in HIERARCHIES]
    if len(selected) != len(HIERARCHIES) or {p.name for p in selected} != HIERARCHIES.keys():
        return objects
    if not paths.RETAIL.is_file():
        return objects
    read = Retail(paths.RETAIL).fill
    rebuilt = {path: restore(path.read_bytes(), path.name, read) for path in selected}
    directory = out / "retail-inheritance"
    directory.mkdir(exist_ok=True)
    copies = {path: directory / path.name for path in rebuilt}
    for path, object_data in rebuilt.items():
        copies[path].write_bytes(object_data)
    return [copies.get(path, path) for path in objects]
