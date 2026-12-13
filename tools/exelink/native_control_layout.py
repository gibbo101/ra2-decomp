# SPDX-License-Identifier: MIT
"""Stage MapGen's region weight and Session's descriptors together."""
from coff import CoffObject
from coffgen import CLASS_STATIC, section_alignment
from native_comdats import reorder
from native_readonly_literals import (MAPGEN_LITERALS, read_scalar, resize_readonly,
                                      verified_operand)
from native_rtti import descriptors, verified_order
from native_rules_data import section_by_name, section_symbols
from place_reconstructed import Object


MEMBERS = ("mapgen.obj", "session.obj")


def session_order(raw, obj, earlier, read):
    # The two compiled orders end with MultiMission or PhoneEntryClass.
    # Both align RECORD.BIN at 0x0083EEB0 before the rotation.
    found = descriptors(raw, obj)
    group = verified_order(raw, obj, found, earlier, 0x0083ED60, 0x0083EEA9,
                           read, compiled_ends=(0x0083EEAD, 0x0083EEB0))
    phone_last = group[2:] + group[:2]
    mission_last = group[:2] + group[4:] + group[2:4]
    if (len(group) != 6 or sorted(group) not in (phone_last, mission_last)
            or read(0x0083EEA9, 14) != bytes(3) + b"RECORD.BIN\0"):
        return []
    if read(0x0083ED44, 28) != b"TXT_CWAIT_STAR70" + bytes(4) + b"P\0\0\0T\0\0\0":
        return []
    folded = {s.number for name, s in found.items() if earlier.get(name) == s.data}
    live = [s for s in obj.sections if s.name == ".data" and s.data and s.number not in folded]
    before = [s.data for s in live if s.number < min(group)]
    after = next((s for s in live if s.number > max(group)), None)
    if (before[-3:] != [b"TXT_CWAIT_STAR70\0", b"P\0", b"T\0"] or after is None
            or after.relocs or after.data != b"RECORD.BIN\0" or section_alignment(raw, after.number) != 4):
        return []
    return group


def ordinary(obj, section, size):
    definition = obj.section_definition(section)
    if (len(section.data) != size or obj.lines[section.number - 1]
            or any(r.symbol == definition.index for s in obj.coff.sections for r in s.relocs)):
        raise ValueError("unexpected control contribution")
    return section_symbols(obj, section).values()


def region_weight(obj, starts, read):
    section = section_by_name(obj, ".rdata")
    fn, va, address, old, _ = MAPGEN_LITERALS[0]
    direct = "?DAT_007ED6A8@@3NB"
    if direct in obj.externals:
        weight = read_scalar(obj, direct, 8, address, read)
        if not weight or not verified_operand(obj, fn, va, address, direct, starts, read):
            raise ValueError("unexpected MapRegion weight")
        return
    name = "_mapgen_region_angle_literal"
    existing = read_scalar(obj, old, 8, address, read)
    site = verified_operand(obj, fn, va, address, old, starts, read)
    if (not existing or not site or len(section.data) != 352
            or any(s.name == name for s in obj.coff.symbols)):
        raise ValueError("unexpected region angle constant")
    number, rank = site
    index = obj.add_symbol(name, len(section.data), section.number, 0, CLASS_STATIC)
    offset, _, kind = obj.relocations[number - 1][rank]
    obj.relocations[number - 1][rank] = (offset, index, kind)
    if not resize_readonly(obj, section, section.data + existing[2], False):
        raise ValueError("cannot resize MapGen contribution")


def stage(objects, out, rows, read):
    members = [p for p in objects if p.name in MEMBERS]
    if [p.name for p in members] != list(MEMBERS):
        return objects
    gen, session = members
    raw = session.read_bytes()
    obj = CoffObject(raw)
    earlier = {}
    for path in objects[:objects.index(session)]:
        data = path.read_bytes()
        if b"??_R0?AV?$VectorClass@" in data or b"??_R0?AV?$DynamicVectorClass@" in data:
            for name, section in descriptors(data, CoffObject(data)).items():
                earlier.setdefault(name, section.data)
    group = session_order(raw, obj, earlier, read)
    if not group:
        return objects
    starts = {r["symbol"]: r["address"] for r in rows}
    try:
        generator = Object(gen.read_bytes())
        region_weight(generator, starts, read)
        result = (generator.build(), reorder(raw, obj, [group]))
    except (KeyError, ValueError):
        return objects
    folder = out / "native-controls"
    folder.mkdir(parents=True, exist_ok=True)
    for path, data in zip(members, result):
        (folder / path.name).write_bytes(data)
    return [folder / p.name if p in members else p for p in objects]
