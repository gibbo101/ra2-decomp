# SPDX-License-Identifier: MIT
"""Restore verified Building, Radar and multiplayer score table contributions."""

import struct

from coffgen import REL_DIR32
from native_rules_data import replace_section, section_by_name, section_symbols
from place_reconstructed import Object


def verify_section(obj, section):
    definition = obj.section_definition(section)
    if obj.lines[section.number - 1] or any(
        r.symbol == definition.index for sec in obj.coff.sections for r in sec.relocs
    ):
        raise ValueError(f"unsupported references to {section.name} contribution")


def order_building(obj, read):
    section = section_by_name(obj, ".data")
    verify_section(obj, section)
    prefix = section.data[8:24] + section.data[:8]
    members = [s for s in section_symbols(obj, section).values() if s.value < 24]
    offsets = {"_dir_adjust": (0, 16), "_make_visible": (4, 20), "_facing_bits": (8, 0)}
    if (section.relocs or len(members) != len(offsets)
            or prefix != read(0x00818CA0, 24)):
        raise ValueError("unexpected Building table prefix")
    for fragment, (compiled, retail) in offsets.items():
        symbol, = [s for s in members if s.value == compiled and fragment in s.name]
        struct.pack_into("<I", obj.records[symbol.index], 8, retail)
    replace_section(obj, section, prefix + section.data[24:], [])


def order_radar(obj, read):
    section = section_by_name(obj, ".rdata")
    verify_section(obj, section)
    members = tuple(section_symbols(obj, section).values())
    table, = [s for s in members if s.name == "?RadarEventTable@@3QBURadarEventInfo@@B"]
    count, = [s for s in members if "_radar_event_history_size@" in s.name]
    prefix, entries, history = section.data[:16], section.data[16:288], section.data[288:]
    padding = bytes(4)
    if (section.relocs or table.value != 16 or count.value != 288
            or sum(s.value >= 16 for s in members) != 2
            or history + padding + entries != read(0x007F0990, 280)):
        raise ValueError("unexpected Radar event table contribution")
    struct.pack_into("<I", obj.records[count.index], 8, 16)
    struct.pack_into("<I", obj.records[table.index], 8, 24)
    replace_section(obj, section, prefix + history + padding + entries, [])


def move_score(obj, read):
    readonly = section_by_name(obj, ".rdata")
    writable = section_by_name(obj, ".data")
    for section in (readonly, writable):
        verify_section(obj, section)
    symbols = section_symbols(obj, readonly).values()
    first, last = (next(s for s in symbols if s.name == name)
                   for name in ("_DAT_0082FDFC", "_DAT_0082FE04"))
    moved = readonly.data[first.value:]
    if (last.value != first.value + 8 or moved != read(0x0082FDFC, 40)
            or {s.index for s in symbols if s.value >= first.value} != {first.index, last.index}
            or readonly.relocs or len(writable.data) != 120
            or len(writable.relocs) != 30 or any(r.type != REL_DIR32 for r in writable.relocs)):
        raise ValueError("unexpected multiplayer score table contribution")
    width = len(moved)
    for symbol in section_symbols(obj, writable).values():
        struct.pack_into("<I", obj.records[symbol.index], 8, symbol.value + width)
    for symbol in (first, last):
        struct.pack_into("<Ih", obj.records[symbol.index], 8, symbol.value - first.value, writable.number)
    replace_section(obj, readonly, readonly.data[:first.value], [])
    replace_section(obj, writable, moved + writable.data,
                    [(r.offset + width, r.symbol, r.type) for r in writable.relocs])


def stage(objects, out, read):
    plans = {"building.obj": order_building, "revent.obj": order_radar, "mpscore.obj": move_score}
    directory = out / "retail-table-order"
    result = []
    for path in objects:
        order = plans.get(path.name)
        if order is not None:
            obj = Object(path.read_bytes())
            order(obj, read)
            directory.mkdir(parents=True, exist_ok=True)
            path = directory / path.name
            path.write_bytes(obj.build())
        result.append(path)
    return result
