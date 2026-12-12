# SPDX-License-Identifier: MIT
"""Restore the retail offsets within completely verified native BSS blocks."""

from collections import Counter, defaultdict
import csv
import struct

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import (CLASS_STATIC, COMDAT_ANY, I386, SCN_LNK_COMDAT, SCN_LNK_NRELOC_OVFL,
                     read_symbols, section_alignment)
from data_layout import normal_name
from hybrid import Retail
import paths

UNINITIALIZED_DATA = 0x80
EMPTY_STRING = "??_C@_00A@?$AA@"


def dense(ranges, size, alignment, exact_padding=False):
    """Require a complete block, with room only for ordinary alignment between variables."""
    cursor = 0
    for start, width in sorted(ranges):
        if width <= 0 or not 0 <= start - cursor < alignment:
            return False
        if exact_padding and not alignment_gap(cursor, start, alignment):
            return False
        cursor = start + width
    return (0 <= size - cursor < alignment
            and (not exact_padding or alignment_gap(cursor, size, alignment)))


def alignment_gap(cursor, offset, maximum):
    # The largest allowed alignment that divides offset supplies the widest possible gap.
    alignment = min(maximum, (offset & -offset) or maximum)
    return (cursor + alignment - 1) & -alignment == offset


def empty_string_comdat(raw, obj, section):
    """Identify VC6's ordinary folded one-byte zero string, outside the BSS block."""
    flags = SCN_LNK_COMDAT | UNINITIALIZED_DATA
    if (section.flags & flags != flags
            or section.data != b"\0" or section.relocs):
        return False
    header = 20 + 40 * (section.number - 1)
    if struct.unpack_from("<I", raw, header + 20)[0]:
        return False
    labels = [sym for sym in obj.symbols if sym.section == section.number and sym.name != ".bss"]
    if (len(labels) != 1
            or (labels[0].name, labels[0].value, labels[0].type, labels[0].storage)
            != (EMPTY_STRING, 0, 0, STORAGE_EXTERNAL)):
        return False
    table, = struct.unpack_from("<I", raw, 8)
    definitions = [i for i, name, value, sec, storage, aux in read_symbols(raw)
                   if name == ".bss" and value == 0 and sec == section.number
                   and storage == CLASS_STATIC and aux == 1]
    return len(definitions) == 1 and raw[table + 18 * (definitions[0] + 1) + 14] == COMDAT_ANY


# The six CD contributions have identical geometry constants, including
# twelve bytes for CELL_CENTER_COORD directly before BRIDGE_LEPTON_HEIGHT.
GEOMETRY_BLOCKS = {
    "cargo.obj": 0x0089E180, "carry.obj": 0x0089E200, "ccini.obj": 0x0089E290,
    "delay.obj": 0x008A00B8, "drive.obj": 0x008A0758, "droppod.obj": 0x008A07E8,
}


def order_geometry_block(raw, entries, begin):
    """Join the verified CD runs without changing the 128-byte contribution."""
    obj = CoffObject(raw)
    blocks = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(blocks) != 1 or len(blocks[0].data) != 128 or section_alignment(raw, blocks[0].number) != 8:
        return raw
    positions = {normal_name(s.name): s.value for s in obj.symbols
                 if s.section == blocks[0].number and s.name != ".bss"}
    slots = sorted(entries)
    widths = [8, 16, 8, 8, 8, 8, 16, 8, 8, 8, 12, 4, 8, 4]
    if [w for _, w, _ in slots] != widths or len(positions) != len(slots):
        return raw
    cursor = begin
    for address, width, _ in slots:
        if address != cursor:
            return raw
        cursor += width

    offsets = [positions.get(name) for _, _, name in slots]
    if offsets == [16, 24, 40, 88, 8, 112, 48, 64, 0, 72, 96, 120, 80, 124]:
        if begin in (GEOMETRY_BLOCKS["cargo.obj"], GEOMETRY_BLOCKS["carry.obj"], GEOMETRY_BLOCKS["ccini.obj"]):
            # Before the Cell block the BSS displacement differs by eight.
            # Preserve RAD_45 and CELL_SLOPE_ANGLE at 0 and 112. The CD run
            # from CELL_CENTER_COORD to LEVEL_LEPTON_H fits just before the slope.
            runs = [(8, 9, 0), (0, 5, 8), (6, 8, 56), (10, 14, 80), (5, 6, 112), (9, 10, 120)]
        else:
            # Retain CELL_LEPTON_DIAG at +88. Put the COORD_NONE through
            # LEVEL_LEPTON_H run first and keep RAD_90, RECT_NONE and CELL_NONE together.
            runs = [(6, 14, 0), (4, 6, 72), (3, 4, 88), (0, 3, 96)]
    elif offsets == [16, 32, 48, 88, 8, 112, 72, 24, 0, 56, 96, 120, 64, 124]:
        # RAD_90 and COORD_NONE agree on the same displacement. Wrap
        # LEPTONS_PER_PIXEL and LEVEL_LEPTON_H into the first aligned slots.
        runs = [(12, 14, 0), (0, 12, 16)]
    else:
        return raw
    bindings = {}
    for first, end, start in runs:
        for address, width, name in slots[first:end]:
            bindings[name] = start + address - slots[first][0], width
    return reorder(raw, bindings, (0, 128, 128))


def order_surface_colors(raw, entries):
    """Restore the adjacent clipper, channel shifts, brightness masks and two flags."""
    obj = CoffObject(raw)
    blocks = [s for s in obj.sections if s.name == ".bss" and s.data]
    if len(blocks) != 1 or len(blocks[0].data) != 1267 or section_alignment(raw, blocks[0].number) != 8:
        return raw
    positions = {normal_name(s.name): s.value for s in obj.symbols
                 if s.section == blocks[0].number and s.name != ".bss"}
    slots = {va: (positions.get(name), size) for va, size, name in entries}
    if len(slots) != 36 or len(entries) != 36 or len(positions) != 36:
        return raw

    # The two layouts share the gradient table, center coordinate and tail.
    # Check the original split of the color run before moving any definition.
    start = 0x008A0DC8
    expected = [(1232, 4), (1224, 4)] + [(i, 4) for i in range(1236, 1260, 4)]
    expected += [(1260, 2), (1262, 2), (1264, 2), (1116, 1), (1172, 1)]
    end = start + 40
    if ([slots[a] for a in sorted(slots) if start <= a < end] != expected
            or slots.get(0x008A0980) != (88, 1028) or slots.get(0x008A0DB0) != (1184, 12)
            or slots.get(0x008A0DBC) != (1228, 4) or slots.get(0x008A0DC0) != (1136, 8)
            or slots.get(0x008A0DF1) != (1266, 1)):
        return raw
    targets = {0x008A0DBC: 1196}  # BRIDGE_LEPTON_HEIGHT follows CELL_CENTER_COORD.
    if slots.get(0x008A009C) == (16, 4):
        # Exchange the four opening groups for the complete 40-byte run.
        # Keep the palette, RAD_90, RECT_NONE and RAD_60 in CD order at the tail.
        if (slots.get(0x008A0970) != (8, 8) or slots.get(0x008A0928) != (24, 8)
                or slots.get(0x008A0930) != (32, 16)):
            return raw
        targets.update({0x008A009C: 1224, 0x008A0928: 1232, 0x008A0930: 1240, 0x008A0970: 1256})
        first, cursor = start, 8
    elif slots.get(0x008A009C) == (1128, 4):
        # Keep LEVEL_LEPTON_H at +1232. The last eight bytes of masks and
        # flags fit immediately before it, leaving room for all six shifts.
        first, cursor = 0x008A0DE8, 1224
    else:
        return raw
    address = start
    for _, width in expected:
        if slots.get(address, (None, 0))[1] != width:
            return raw
        targets[address] = cursor + (address - first) % 40
        address += width
    bindings = {name: (targets.get(va, positions.get(name)), width) for va, width, name in entries}
    if set(bindings) != set(positions):
        return raw
    return reorder(raw, bindings, (0, 1267, 1267))


def reorder(raw, bindings, extent=None, reserved=()):
    """Move verified BSS definitions, resizing only when all extent evidence agrees."""
    machine, _, _, _, _, optional = struct.unpack_from("<HHIIIH", raw)
    if machine != I386 or optional:
        return raw
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data
                and (not reserved or not s.flags & SCN_LNK_COMDAT)]
    separate_literal = False
    if len(sections) == 2 and extent is not None and not reserved:
        main = [s for s in sections if not empty_string_comdat(raw, obj, s)]
        separate_literal = len(main) != len(sections)
        sections = main
    if len(sections) != 1 or any(s.flags & SCN_LNK_NRELOC_OVFL for s in obj.sections):
        return raw
    section, = sections
    header = 20 + 40 * (section.number - 1)
    size, raw_ptr = struct.unpack_from("<II", raw, header + 16)
    if (not section.flags & UNINITIALIZED_DATA or section.flags & SCN_LNK_COMDAT
            or raw_ptr or section.relocs):
        return raw
    definitions = [s for s in obj.symbols if s.section == section.number and s.name != ".bss"]
    names = {normal_name(s.name): s for s in definitions}
    if (len(names) != len(definitions) or names.keys() != bindings.keys()
            or any(s.storage not in (CLASS_STATIC, STORAGE_EXTERNAL) or s.type != 0 for s in definitions)):
        return raw
    section_symbols = [i for i, name, value, sec, storage, aux in read_symbols(raw)
                       if sec == section.number and name == ".bss" and value == 0
                       and storage == CLASS_STATIC and aux == 1]
    if len(section_symbols) != 1:
        return raw
    section_symbol, = section_symbols
    if any(r.symbol == section_symbol for s in obj.sections for r in s.relocs):
        return raw

    origin = min(address for address, _ in bindings.values())
    alignment = section_alignment(raw, section.number)
    end = extent[1] if extent is not None and reserved else max(
        address + width for address, width in bindings.values())
    target_size = end - origin
    resizing = target_size != size
    needs_extent = resizing or reserved or separate_literal or end % alignment
    if origin % alignment or (needs_extent and extent != (origin, end, size)):
        return raw
    before = [(names[name].value, width) for name, (_, width) in bindings.items()]
    after = [(address - origin, width) for address, width in bindings.values()]
    # Audited unnamed spans occupy space in the retail block but supply no
    # symbol. Leave the compiled variable widths and all relocation indices intact.
    after.extend((start - origin, end - start) for start, end in reserved)
    if (not dense(before, size, alignment, exact_padding=resizing)
            or not dense(after, target_size, alignment, exact_padding=resizing)):
        return raw
    if before == after and not resizing:
        return raw

    table, = struct.unpack_from("<I", raw, 8)
    result = bytearray(raw)
    if resizing:
        auxiliary = table + 18 * (section_symbol + 1)
        if struct.unpack_from("<IHH", raw, auxiliary) != (size, 0, 0):
            return raw
        struct.pack_into("<I", result, header + 16, target_size)
        struct.pack_into("<I", result, auxiliary, target_size)
    for name, (address, _) in bindings.items():
        struct.pack_into("<I", result, table + 18 * names[name].index + 8, address - origin)
    return bytes(result)



def order_data_only(objects, rows):
    """Place a standalone BSS definition immediately before its verified neighbour."""
    by_owner = defaultdict(list)
    for row in rows:
        by_owner[row[3]].append(row)
    owners = defaultdict(list)
    for path in objects:
        owners[path.name].append(path)

    proposed = defaultdict(list)
    for path in objects:
        entries = by_owner[path.name]
        if len(entries) != 1 or len(owners[path.name]) != 1:
            continue
        start, size, name, _ = entries[0]
        raw = path.read_bytes()
        obj = CoffObject(raw)
        live = [sec for sec in obj.sections
                if sec.data and not sec.name.startswith((".debug$", ".drectve"))]
        if len(live) != 1:
            continue
        block, = live
        if (block.name != ".bss" or len(block.data) != size or block.relocs
                or not block.flags & UNINITIALIZED_DATA or block.flags & SCN_LNK_COMDAT
                or start % section_alignment(raw, block.number)):
            continue
        symbols = [sym for sym in obj.symbols if sym.section == block.number and sym.name != ".bss"]
        if (len(symbols) != 1 or normal_name(symbols[0].name) != name
                or symbols[0].value != 0 or symbols[0].storage != STORAGE_EXTERNAL):
            continue
        end = start + size
        others = [row for row in rows if row[3] != path.name]
        if any(va < end and va + width > start for va, width, _, _ in others):
            continue
        next_start = min((va for va, _, _, _ in others if va >= end), default=None)
        next_rows = [(symbol, owner) for va, _, symbol, owner in others if va == next_start]
        if len(next_rows) != 1:
            continue
        symbol, owner = next_rows[0]
        if len(owners[owner]) != 1:
            continue
        neighbour, = owners[owner]
        neighbour_raw = neighbour.read_bytes()
        target = CoffObject(neighbour_raw)
        bss = [sec for sec in target.sections if sec.name == ".bss" and sec.data
               and sec.flags & UNINITIALIZED_DATA and not sec.flags & SCN_LNK_COMDAT]
        if len(bss) != 1:
            continue
        section, = bss
        alignment = section_alignment(neighbour_raw, section.number)
        if (next_start == ((end + alignment - 1) & -alignment)
                and any(sym.section == section.number and sym.value == 0 and normal_name(sym.name) == symbol
                        for sym in target.symbols)):
            proposed[neighbour].append(path)

    moved = {neighbour: paths[0] for neighbour, paths in proposed.items() if len(paths) == 1}
    if moved.keys() & set(moved.values()):
        return objects  # Do not reorder ambiguous chains of standalone contributions.
    result = []
    moved_paths = set(moved.values())
    for path in objects:
        if path in moved:
            result.append(moved[path])
        if path not in moved_paths:
            result.append(path)
    return result

def block_entries(raw, entries, extent):
    """Separate verified Commons outside an audited physical BSS block."""
    if extent is None:
        return entries
    begin, end, _ = extent
    inside = []
    outside = []
    for address, size, name in entries:
        if begin <= address < address + size <= end:
            inside.append((address, size, name))
        elif address + size <= begin or address >= end:
            outside.append((size, name))
        else:
            return []
    if not outside:
        return inside
    commons = Counter((normal_name(s.name), s.value) for s in CoffObject(raw).symbols
                      if s.section == 0 and s.storage == STORAGE_EXTERNAL and s.type == 0 and s.value > 0)
    if any(commons[name, size] != 1 for size, name in outside):
        return []
    return inside


def order_surface_storage(objects, rows, initialized_rows, retail):
    """Place the data-only Surface contribution after the verified Script block."""
    surface = [path for path in objects if path.name == "_surface.obj"]
    script = [path for path in objects if path.name == "_script.obj"]
    source = [path for path in objects if path.name == "_source.obj"]
    if len(surface) != 1 or len(script) != 1 or len(source) != 1:
        return objects
    surface, = surface
    script, = script
    source, = source

    raw = surface.read_bytes()
    obj = CoffObject(raw)
    live = [sec for sec in obj.sections
            if sec.data and not sec.name.startswith((".debug$", ".drectve"))]
    if sorted(sec.name for sec in live) != [".bss", ".data"]:
        return objects
    bss, data = sorted(live, key=lambda sec: sec.name)
    if (not bss.flags & UNINITIALIZED_DATA or data.flags & UNINITIALIZED_DATA
            or any(sec.is_code or sec.relocs or sec.flags & SCN_LNK_COMDAT for sec in live)):
        return objects

    start, end = 0x008872FC, 0x00887328
    definitions = {(normal_name(sym.name), sym.value) for sym in obj.symbols
                   if sym.section == bss.number and sym.name != ".bss"}
    expected = {(name, va - start) for va, width, name, owner in rows
                if owner == surface.name and width == 4}
    if (len(bss.data) != end - start or start % section_alignment(raw, bss.number)
            or expected != definitions or {value for _, value in expected} != set(range(0, end - start, 4))
            or any(va < end and va + width > start and owner != surface.name
                   for va, width, _, owner in rows)):
        return objects

    flag = "?HicolorFlag@@3_NA"
    initialized = [(sym.name, sym.value) for sym in obj.symbols
                   if sym.section == data.number and sym.name != ".data"]
    if (initialized != [(flag, 0)] or (0x008175B0, len(data.data), flag, surface.name) not in initialized_rows
            or len(data.data) != 1 or data.data != retail.fill(0x008175B0, 1)):
        return objects

    previous = CoffObject(script.read_bytes())
    blocks = [sec for sec in previous.sections if sec.name == ".bss" and sec.data]
    if len(blocks) != 1:
        return objects
    block, = blocks
    tail = [(sym.value, sym.section) for sym in previous.symbols if sym.name == "_LEVEL_LEPTON_H"]
    if (len(block.data) != 132 or tail != [(128, block.number)]
            or (start - 4, 4, "_LEVEL_LEPTON_H", script.name) not in rows):
        return objects

    # The reinforcement names precede HicolorFlag in initialized storage.
    # Their object has no BSS between the Script and Surface contributions.
    if any(sec.data and (sec.is_code or sec.flags & UNINITIALIZED_DATA)
           for sec in CoffObject(source.read_bytes()).sections):
        return objects
    ordered = [path for path in objects if path != surface]
    after_script = ordered.index(script) + 1
    if after_script == len(ordered) or ordered[after_script] != source:
        return objects
    ordered.insert(after_script + 1, surface)
    return ordered


def stage(objects, objdir, out, placement):
    if not placement or not paths.RETAIL.is_file() or not paths.TOTALS.is_file():
        return objects
    extents = {}
    for filename in ("native_bss_extents.csv", "native_bss_unnamed.csv"):
        with (paths.ROOT / "data" / filename).open(newline="") as file:
            for row in csv.DictReader(file):
                range_text = row.get("unnamed_spans") or ""
                reserved = tuple(tuple(int(va, 16) for va in interval.split(":"))
                                 for interval in range_text.split("|") if interval)
                extent = (int(row["retail_begin"], 16), int(row["retail_end"], 16), int(row["compiled_size"]))
                extents[row["object"]] = extent, reserved
    rows = [(va, size, normal_name(name), owner) for _, va, size, name, kind, owner
            in placement["symbols"] if kind == "bss"]
    by_owner = defaultdict(list)
    for address, size, name, owner in rows:
        by_owner[owner].append((address, size, name))
    retail = Retail(paths.RETAIL)
    object_names = Counter(obj.name for obj in objects)
    staged = stage_blocks(objects, objdir, out, placement, extents, rows, by_owner, retail, object_names)
    for index, path in enumerate(staged):
        if object_names[path.name] != 1:
            continue
        if path.name == "dsurface.obj":
            raw = path.read_bytes()
            ordered = order_surface_colors(raw, by_owner[path.name])
        elif path.name in GEOMETRY_BLOCKS:
            raw = path.read_bytes()
            ordered = order_geometry_block(raw, by_owner[path.name], GEOMETRY_BLOCKS[path.name])
        else:
            continue
        if ordered != raw:
            target = out / "retail-bss-runs" / path.name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(ordered)
            staged[index] = target
    return staged


def stage_blocks(objects, objdir, out, placement, extents, rows, by_owner, retail, object_names):
    data_start, virtual_size, _, raw_size = retail.by_name[".data"]
    qualified_names = Counter(obj.parent.name + "/" + obj.name for obj in objects)

    staged = []
    for path in objects:
        entries = by_owner[path.name]
        owner = path.parent.name + "/" + path.name
        specific = owner in extents and qualified_names[owner] == 1
        if len(entries) < 2 or (object_names[path.name] != 1 and not specific):
            staged.append(path)
            continue
        original = path.read_bytes()
        extent, reserved = extents.get(owner if specific else path.name, (None, ()))
        entries = block_entries(original, entries, extent)
        if len(entries) >= 2:
            begin = min(address for address, _, _ in entries)
            end = extent[1] if reserved else max(address + size for address, size, _ in entries)
            bindings = {name: (address, size) for address, size, name in entries}
            overlap = any(va < end and va + size > begin and owner != path.name
                          for va, size, _, owner in rows)
            raw_end = data_start + raw_size
            in_tail = False
            # The CD's file-backed alignment tail includes early zero-filled
            # globals. Require an audited extent and no initialized owner.
            if reserved and data_start <= begin < min(end, raw_end):
                tail_end = min(end, raw_end)
                in_tail = (not any(retail.fill(begin, tail_end - begin))
                           and not any(kind != "bss" and va < tail_end and va + width > begin
                                       for _, va, width, _, kind, _ in placement["symbols"]))
            if (len(bindings) == len(entries) and not overlap and (raw_end <= begin or in_tail)
                    and begin < end <= data_start + virtual_size):
                if reserved and any(start < va + width and va < end
                                    for start, end in reserved
                                    for _, va, width, _, _, _ in placement["symbols"]):
                    staged.append(path)
                    continue
                reordered = reorder(original, bindings, extent, reserved)
                if reordered != original:
                    name = path.relative_to(objdir) if path.is_relative_to(objdir) else path.name
                    target = out / "retail-bss" / name
                    target.parent.mkdir(parents=True, exist_ok=True)
                    target.write_bytes(reordered)
                    path = target
        staged.append(path)
    initialized = [(va, size, name, owner) for section, va, size, name, kind, owner in placement["symbols"]
                   if section == ".data" and kind == "global"]
    return order_surface_storage(order_data_only(staged, rows), rows, initialized, retail)
