# SPDX-License-Identifier: MIT
"""Restore MainOpt's three label tables ahead of dialog-local state."""

import struct

import paths
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, REL_DIR32, SCN_LNK_COMDAT
from hybrid import Retail
from native_rules_data import replace_section, section_symbols
from place_reconstructed import Object


TABLE_BASE = 0x0082A248
LOCAL_BASE = 0x0082A27C
TABLE_SIZE = LOCAL_BASE - TABLE_BASE
LOCALS = (
    "_?_current_mode@?1??FUN_0055FDB0@@",
    "_?_current_ipx@?1??IPX_Options_Proc@@",
    "_?_current_mode@?1??Display_Options_Dialog_Proc@@",
    "_?_previous_mode@?1??Display_Options_Dialog_Proc@@",
    "_?_initialized@?1??Display_Options_Dialog_Proc@@",
)


def order_mainopt(raw, read):
    obj = Object(raw)
    blocks = [s for s in obj.coff.sections if s.name == ".data" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(blocks) != 1:
        return raw
    section, = blocks
    if (len(section.data) != 72 or section.data[:20] != read(LOCAL_BASE, 20)
            or section.data[20:] != bytes(TABLE_SIZE) or obj.lines[section.number - 1]):
        return raw
    definition = obj.section_definition(section)
    if any(r.symbol == definition.index for s in obj.coff.sections for r in s.relocs):
        return raw
    members = list(section_symbols(obj, section).values())
    slots = {s.value: s for s in members}
    if len(members) != 8 or len(slots) != 8 or any(s.type for s in members):
        return raw
    for index, prefix in enumerate(LOCALS):
        item = slots.get(index * 4)
        if item is None or item.storage != CLASS_STATIC or not item.name.startswith(prefix):
            return raw
    for offset in (0, 12, 24):
        item = slots.get(20 + offset)
        if (item is None or item.storage != CLASS_EXTERNAL
                or item.name != f"?DAT_{TABLE_BASE + offset:08X}@@3PAPBDA"):
            return raw
    if sorted(r.offset for r in section.relocs) != list(range(20, 72, 4)):
        return raw
    relocations = []
    for r in section.relocs:
        target = obj.coff.by_index[r.symbol]
        if r.type != REL_DIR32 or target.section <= 0 or target.value or not target.name.startswith("??_C@"):
            return raw
        literal = obj.coff.sections[target.section - 1].data
        address, = struct.unpack("<I", read(TABLE_BASE + r.offset - 20, 4))
        if not literal or not literal.endswith(b"\0") or read(address, len(literal)) != literal:
            return raw
        relocations.append((r.offset - 20, r.symbol, r.type))
    for item in members:
        offset = item.value + TABLE_SIZE if item.value < 20 else item.value - 20
        struct.pack_into("<I", obj.records[item.index], 8, offset)
    replace_section(obj, section, section.data[20:] + section.data[:20], relocations)
    return obj.build()


def stage(objects, out):
    sources = [path for path in objects if path.name == "mainopt.obj"]
    if len(sources) != 1 or not paths.RETAIL.is_file():
        return objects
    source, = sources
    raw = source.read_bytes()
    ordered = order_mainopt(raw, Retail(paths.RETAIL).fill)
    if ordered == raw:
        return objects
    target = out / "retail-mainopt" / source.name
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(ordered)
    return [target if path == source else path for path in objects]
