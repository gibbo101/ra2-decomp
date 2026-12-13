# SPDX-License-Identifier: MIT
"""Restore the Techno action-line flag before the pattern and depth adjustments."""

import struct

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, section_alignment
from hybrid import Retail
from native_rules_data import replace_section, section_by_name, section_symbols
from place_reconstructed import Object
import paths


BASE = 0x00843108
MEMBERS = {
    "_?_pattern@?1??Draw_Target_Laser@TechnoClass@@QBEXXZ@4PA_NA": (0, CLASS_STATIC),
    "_?_techno_zadj_ramp1@?1??Get_Z_Adjust@TechnoClass@@UBEHXZ@4HA": (16, CLASS_STATIC),
    "_?_techno_zadj_ramp2@?1??Get_Z_Adjust@TechnoClass@@UBEHXZ@4HA": (20, CLASS_STATIC),
    "_?_techno_zadj_rock@?1??Get_Z_Adjust@TechnoClass@@UBEHXZ@4HA": (24, CLASS_STATIC),
    "?DAT_00843128@@3PA_NA": (28, CLASS_EXTERNAL),
    "?ActionLines@TechnoClass@@2_NA": (44, CLASS_EXTERNAL),
}


def order(raw, read):
    obj = Object(raw)
    section = section_by_name(obj, ".data")
    members = list(section_symbols(obj, section).values())
    following = next((s for s in obj.coff.sections[section.number:] if s.name == ".data" and s.data), None)
    # Both layouts occupy 48 bytes up to the following aligned string.
    if (section.flags != 0xC0300040 or len(section.data) != 45 or section.relocs
            or following is None or section_alignment(raw, following.number) < 4
            or len(members) != len(MEMBERS)
            or {s.name: (s.value, s.storage) for s in members} != MEMBERS
            or any(s.type or obj.extents[s.index] for s in members)):
        return raw
    definition = obj.section_definition(section)
    if obj.lines[section.number - 1] or any(
            r.symbol == definition.index for s in obj.coff.sections for r in s.relocs):
        return raw

    payload = section.data[-1:] + bytes(3) + section.data[:44]
    if payload != read(BASE, len(payload)):
        return raw
    for member in members:
        offset = 0 if member.value == 44 else member.value + 4
        struct.pack_into("<I", obj.records[member.index], 8, offset)
    replace_section(obj, section, payload, [])
    return obj.build()


def stage(objects, out):
    sources = [p for p in objects if p.name == "techno.obj"]
    if len(sources) != 1 or not paths.RETAIL.is_file():
        return objects
    source, = sources
    raw = source.read_bytes()
    changed = order(raw, Retail(paths.RETAIL).fill)
    if changed == raw:
        return objects
    dest = out / "retail-techno-data" / source.name
    dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_bytes(changed)
    return [dest if p == source else p for p in objects]
