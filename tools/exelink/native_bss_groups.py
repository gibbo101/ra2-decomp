# SPDX-License-Identifier: MIT
"""Restore relative order within aligned runs of native BSS definitions."""

from collections import Counter
import struct

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import CLASS_STATIC, I386, SCN_LNK_COMDAT, section_alignment
from data_layout import normal_name


# Compiled boundaries of independently verified runs. The CD addresses
# identify the first and last definitions in the input before ordering. Two modules
# have different last definitions in the two verified input layouts.
RUNS = {
    "_astar2.obj": (0, 24, 0x0087F628, 0x0087F5B0),
    "airctype.obj": (0, 24, 0x00889F28, 0x00889ED0),
    "campscor.obj": (0, 360, 0x0089E010, 0x0089E060),
    "capturemanager.obj": (64, 88, 0x0089E170, 0x0089E138),
    "conquer.obj": (32, 152, 0x0089E930, 0x0089E990),
    "const.obj": (56, 624, 0x0089E9F0, 0x0089EC20),
    "enviro.obj": (128, 192, 0x008A3958, 0x008A3930),
    "gdlgsupp.obj": (344, 400, 0x008B40A0, 0x008B40A8),
    "gscreen.obj": (64, 136, 0x00A8EF48, 0x008A0E10),
    "house.obj": (40, 248, 0x00A8EFE0, 0x00A8F038),
    "init.obj": (8, 464, 0x00A8F5A0, 0x00B77E18),
    "ion.obj": (64, 272, 0x00A9FAA0, 0x00A9FA78),
    "ipxaddr.obj": (16, 928, 0x00AA0368, 0x00AA047C),
    "logic.obj": (64, 136, 0x00ABCD18, 0x00ABCCF0),
    "mainloop.obj": (48, 144, 0x00ABCDC0, 0x00ABCD80),
    "mapgen.obj": (40, 3504, 0x00ABE328, 0x00ABED40),
    "modemhst.obj": (72, 120, 0x00ABF100, 0x00ABF0F0),
    "mouse.obj": (24, 120, 0x00ABF248, 0x00ABF294),
    "mpcoop.obj": (56, 160, 0x00ABF448, 0x00ABF498),
    "multiplayerteam2.obj": (8, 88, 0x00ABFE80, 0x00ABFE90),
    "nullmgr.obj": (0, 200, 0x00AC1318, 0x00AC1328),
    "objtype.obj": (0, 128, 0x00AC1440, 0x00AC1408),
    "ownrdraw.obj": (872, 12136, 0x00AC48D4, 0x00AC4898, 0x00AC48C0),
    "parasite.obj": (0, 120, 0x00AC4960, 0x00AC4930),
    "radar.obj": (0, 64, 0x00B048A8, 0x00B04970),
    "restate.obj": (8, 136, 0x00B04CD0, 0x00B04D20),
    "rules.obj": (8, 32, 0x00B05360, 0x00B05380),
    "scenario.obj": (8, 56, 0x00B05468, 0x00B05458),
    "startup.obj": (0, 160, 0x00B0BCB8, 0x00B0BC88),
    "tab.obj": (0, 3048, 0x00B0C1AC, 0x00B0C1B8, 0x00B0CB70),
    "tactical.obj": (6032, 6112, 0x00B0CD58, 0x00B0CE20),
    "txtlabel2.obj": (800, 920, 0x00B0FC44, 0x00B0FAC4),
    "uicmnds.obj": (0, 256, 0x00B0FE28, 0x00B0FE08),
    "unit.obj": (48, 280, 0x00B1CFF8, 0x00B1D0A0),
    "unittype.obj": (0, 120, 0x00B1D110, 0x00B1D120),
    "vein.obj": (0, 128, 0x00B1D2C0, 0x00B1D288),
    "voc.obj": (8, 136, 0x00B1D358, 0x00B1D318),
    "waypoint.obj": (88, 120, 0x00B72654, 0x00B72620),
    "webbrowser.obj": (64, 88, 0x00B72D00, 0x00B72CC8),
    "winstub.obj": (24, 120, 0x00B73570, 0x00B732F8),
    "wolpersonainformation2.obj": (0, 96, 0x00B73648, 0x00B73630),
    "worlddom.obj": (160, 208, 0x00B77F78, 0x00B77F20),
}


def order_groups(raw, entries, run):
    """Move whole alignment groups, including their existing internal padding."""
    start, end, first, *last = run
    machine, _, _, table, _, optional = struct.unpack_from("<HHIIIH", raw)
    if machine != I386 or optional:
        return raw
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(sections) != 1:
        return raw
    section, = sections
    alignment = section_alignment(raw, section.number)
    header = 20 + 40 * (section.number - 1)
    if (not section.flags & 0x80 or section.relocs or struct.unpack_from("<I", raw, header + 20)[0]
            or not 0 <= start < end <= len(section.data) or start % alignment or end % alignment):
        return raw
    symbols = [s for s in obj.symbols if s.section == section.number]
    definitions = [s.index for s in symbols if s.name == ".bss"]
    if len(definitions) != 1 or any(r.symbol == definitions[0] for s in obj.sections for r in s.relocs):
        return raw
    slots = sorted((s for s in symbols if s.name != ".bss"), key=lambda s: s.value)
    boundaries = {s.value for s in slots} | {len(section.data)}
    if start not in boundaries or end not in boundaries or len(boundaries) != len(slots) + 1:
        return raw

    bindings = {name: (va, width) for va, width, name in entries}
    if len(bindings) != len(entries):
        return raw
    groups = []
    ranges = []
    for symbol, limit in zip(slots, [s.value for s in slots[1:]] + [len(section.data)]):
        if not start <= symbol.value < end:
            continue
        address, width = bindings.get(normal_name(symbol.name), (0, 0))
        if (not address or not 0 < width <= limit - symbol.value
                or symbol.storage not in (CLASS_STATIC, STORAGE_EXTERNAL) or symbol.type):
            return raw
        if symbol.value % alignment == 0:
            groups.append([])
        groups[-1].append((address, symbol, limit - symbol.value))
        ranges.append((address, address + width))
    if not groups or groups[0][0][0] != first or groups[-1][-1][0] not in last:
        return raw
    ranges.sort()
    if any(stop > following for (_, stop), (following, _) in zip(ranges, ranges[1:])):
        return raw

    result = bytearray(raw)
    cursor = start
    for group in sorted(groups, key=lambda items: min(va for va, _, _ in items)):
        for _, symbol, size in group:
            struct.pack_into("<I", result, table + 18 * symbol.index + 8, cursor)
            cursor += size
    return bytes(result)


def stage(objects, out, by_owner):
    """Leave already restored blocks and ambiguous owners alone."""
    counts = Counter(path.name for path in objects)
    directory = out / "retail-bss"
    result = []
    for path in objects:
        run = RUNS.get(path.name)
        if run and counts[path.name] == 1 and not path.is_relative_to(directory):
            raw = path.read_bytes()
            ordered = order_groups(raw, by_owner[path.name], run)
            if ordered != raw:
                path = out / "retail-bss-groups" / path.name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(ordered)
        result.append(path)
    return result
