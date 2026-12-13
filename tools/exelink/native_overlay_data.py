# SPDX-License-Identifier: MIT
"""Place OverlayClass::ToOwn before the bridge tables in OverlayClass::Mark."""

import struct

import paths
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, SCN_LNK_COMDAT
from hybrid import Retail
from native_rules_data import section_symbols
from place_reconstructed import Object


TO_OWN = "?ToOwn@OverlayClass@@0W4HousesType@@A"
BRIDGE_TABLES = (
    (0, "_type_to_direction"), (16, "_type_to_overlay"),
    (32, "_type_to_join_direction"), (48, "_overlay_fixup"), (56, "_direction_to_end"),
)


def order_overlay(raw, read):
    obj = Object(raw)
    blocks = [s for s in obj.coff.sections if s.name == ".data" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(blocks) != 1:
        return raw
    section, = blocks
    if len(section.data) != 148 or section.relocs or obj.lines[section.number - 1]:
        return raw
    definition = obj.section_definition(section)
    if any(r.symbol == definition.index for s in obj.coff.sections for r in s.relocs):
        return raw
    members = list(section_symbols(obj, section).values())
    slots = {s.value: s for s in members}
    owner = slots.get(144)
    if (len(slots) != 11 or len(members) != 11 or owner is None or owner.name != TO_OWN
            or owner.storage != CLASS_EXTERNAL or any(s.type for s in members)):
        return raw
    for start, scope in ((0, "EA"), (72, "FM")):
        for offset, name in BRIDGE_TABLES:
            item = slots.get(start + offset)
            if (item is None or item.storage != CLASS_STATIC
                    or not item.name.startswith(f"_?{name}@?{scope}@??Mark@OverlayClass@@")):
                return raw
    payload = section.data[144:] + section.data[:144]
    if payload != read(0x008333BC, 148):
        return raw
    obj.data[section.number - 1] = payload
    for member in members:
        offset = 0 if member is owner else member.value + 4
        struct.pack_into("<I", obj.records[member.index], 8, offset)
    return obj.build()


def stage(objects, out):
    sources = [path for path in objects if path.name == "overlay.obj"]
    if len(sources) != 1 or not paths.RETAIL.is_file():
        return objects
    source, = sources
    raw = source.read_bytes()
    ordered = order_overlay(raw, Retail(paths.RETAIL).fill)
    if ordered == raw:
        return objects
    target = out / "retail-overlay" / source.name
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(ordered)
    return [target if path == source else path for path in objects]
