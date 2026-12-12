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
    data_start, virtual_size, _, raw_size = retail.by_name[".data"]
    object_names = Counter(obj.name for obj in objects)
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

# CD-adjacent pairs. Move a whole aligned slot beside its neighbour.
# Entries give the left address, its width, and which member to move.
GLOBALS_NEIGHBORS = (
    (0x008B41E0, 24, "left"),  # building vector, DoList
    (0x00A83D98, 24, "right"),  # ParticleTypes, RAD_60
    (0x00A8E8C8, 8, "left"),   # TibSunFactory, TaskForces
    (0x00A8E958, 8, "left"),   # CELL_DIAG_SLOPE_ANGLE, Special
    (0x00A8EB20, 8, "left"),   # RAD_45, VoxelAnimTypes
    (0x00A8EB58, 8, "left"),   # PIXELS_PER_LEPTON, Options
    (0x00A8ECD8, 8, "left"),   # DropPodVoxel, VerNum
)


def globals_window(offsets, sizes, size):
    """Recover CD-relative offsets from SuperWeapons through SpecialDialog."""
    anchor, end = 0x00A83CB8, 0x00A8EDA4
    rad, anim = 0x008B4168, 0x008B4150
    white, houses, black = 0x00A80220, 0x00A80228, 0x00A83CD9
    # The two final flags form a separate pair across a 52-byte gap. The
    # narrow/wide zero strings have their own retail owners outside Globals.
    tail = (0x00A8EDD8, 0x00A8EDDC, 0x00887734, 0x00889F64)
    required = {rad: 8, anim: 24, white: 8, houses: 24, black: 3, anchor: 24,
                0x00A8B230: 8, 0x00A8B238: 12508, end - 4: 4,
                **dict(zip(tail, (4, 4, 4, 1)))}
    if offsets.keys() != sizes.keys() or any(sizes.get(va) != width for va, width in required.items()):
        return None
    origin = offsets[anchor]
    if (not offsets[rad] < offsets[black] < offsets[anim] < offsets[houses] < origin <= offsets[white]
            or any(offsets[va] != origin + va - anchor for va in (0x00A8B230, 0x00A8B238))):
        return None

    # Free BlackColor's eight-byte slot for WhiteColor before Houses and
    # move RAD_90 after AnimTypes. All other prefix definitions retain order.
    result = {}
    cursor = 0
    for va in sorted(offsets, key=offsets.get):
        if offsets[va] >= origin:
            break
        if va in (black, rad):
            continue
        if va == houses:
            result[white] = cursor
            cursor += sizes[white]
        result[va] = cursor
        cursor += sizes[va]
        if va == anim:
            result[rad] = cursor
            cursor += sizes[rad]
    if cursor != origin:
        return None

    # Keep the native start and section size. CD gaps in this run are at
    # most eight bytes. A missing definition must not open a larger hole.
    for va in sorted(sizes):
        if anchor <= va < end:
            result[va] = origin + va - anchor
    cursor = origin + end - anchor
    for va in tail:
        result[va] = cursor
        cursor += sizes[va]
    if (result.keys() != offsets.keys() or not dense([(x, sizes[a]) for a, x in result.items()], size, 9)
            or any(x % min(sizes[a] & -sizes[a], 8) for a, x in result.items())):
        return None
    return result


def globals_outlist(offsets, sizes, symbols, size):
    """Extend the verified Globals window back to the outgoing event queue."""
    color, flag = 0x008B40E0, 0x008B41C0
    queue, anchor = 0x00A802C8, 0x00A83CB8
    required = {color: 8, flag: 8, queue: 14736, 0x00A83C58: 16,
                0x00A83C68: 24, 0x00A83C80: 24, 0x00A83C98: 24, anchor: 24}
    if (any(sizes.get(va) != width for va, width in required.items())
            or symbols[color].name != "?DAT_008B40E0@@3VRGBClass@@A"
            or symbols[flag].name != "?PlayerRestarts@@3_NA"):
        return offsets
    # HouseTypes ends eight bytes before SuperWeapons in the CD. The
    # preceding queue, rectangle and three vectors are contiguous in both.
    start, stop = offsets[color], offsets[anchor]
    if (not start + 8 <= offsets[flag] < offsets[queue] < stop
            or any(offsets[va] != stop + va - anchor + 8
                   for va in required if queue <= va < anchor)):
        return offsets
    # The two eight-byte placement spans include alignment. RGBClass is
    # three bytes and PlayerRestarts is a bool. Use the available space
    # after the flag in the native link only, keeping separate names.
    result = {va: pos - 8 if start < pos < stop else pos for va, pos in offsets.items()}
    result[color] = result[flag] + 1
    widths = sizes | {color: 3, flag: 1}
    if (not dense([(pos, widths[va]) for va, pos in result.items()], size, 9)
            or any(pos % min(widths[va] & -widths[va], 8) for va, pos in result.items())):
        return offsets
    return result


def globals_neighbors(raw, entries):
    machine, = struct.unpack_from("<H", raw)
    if machine != I386:
        return raw
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(sections) != 1:
        return raw
    section, = sections
    if not section.flags & UNINITIALIZED_DATA or section.relocs:
        return raw
    records = [s for s in obj.symbols if s.section == section.number]
    section_defs = [s for s in records if s.name == ".bss"]
    if len(section_defs) != 1 or any(r.symbol == section_defs[0].index for s in obj.sections for r in s.relocs):
        return raw
    symbols = sorted((s for s in records if s.name != ".bss"), key=lambda s: s.value)
    bindings = {normal_name(name): (va, width) for va, width, name in entries}
    if (len(bindings) != len(entries) or not symbols or symbols[0].value
            or any(normal_name(s.name) not in bindings for s in symbols)):
        return raw
    slots = {}
    widths = {}
    for i, symbol in enumerate(symbols):
        va, width = bindings[normal_name(symbol.name)]
        end = symbols[i + 1].value if i + 1 < len(symbols) else len(section.data)
        if (symbol.storage not in (CLASS_STATIC, STORAGE_EXTERNAL) or symbol.type
                or va in slots or not 0 < width <= end - symbol.value):
            return raw
        slots[va] = symbol
        widths[symbol.index] = end - symbol.value
    before, after = {}, {}
    moved = set()
    for va, width, member in GLOBALS_NEIGHBORS:
        left, right = slots.get(va), slots.get(va + width)
        if (left is None or right is None or widths[left.index] != width
                or bindings[normal_name(left.name)][1] != width):
            return raw
        if member == "right":
            if widths[right.index] != 8 or bindings[normal_name(right.name)][1] != 8:
                return raw
            after[left.index] = right
            moved.add(right.index)
        else:
            before[right.index] = left
            moved.add(left.index)
    order = []
    for symbol in symbols:
        if symbol.index in moved:
            continue
        if symbol.index in before:
            order.append(before[symbol.index])
        order.append(symbol)
        if symbol.index in after:
            order.append(after[symbol.index])
    result = bytearray(raw)
    table, = struct.unpack_from("<I", raw, 8)
    offset = 0
    offsets = {}
    for symbol in order:
        # Slots divisible by eight preserve the alignment of every other definition.
        if (offset - symbol.value) % 8:
            return raw
        offsets[bindings[normal_name(symbol.name)][0]] = offset
        offset += widths[symbol.index]
    sizes = {va: bindings[normal_name(symbol.name)][1] for va, symbol in slots.items()}
    targets = globals_window(offsets, sizes, len(section.data))
    if targets is not None:
        targets = globals_outlist(targets, sizes, slots, len(section.data))
    else:
        targets = offsets
    for va, symbol in slots.items():
        struct.pack_into("<I", result, table + 18 * symbol.index + 8, targets[va])
    return bytes(result)


def stage_globals_neighbors(objects, out, placement):
    if not placement:
        return objects
    candidates = [p for p in objects if p.name == "globals.obj"]
    if len(candidates) != 1:
        return objects
    source, = candidates
    entries = [(va, size, name) for _, va, size, name, kind, owner in placement["symbols"]
               if owner == source.name and kind == "bss"]
    raw = source.read_bytes()
    placed = globals_neighbors(raw, entries)
    if placed == raw:
        return objects
    target = out / "globals-neighbors" / source.name
    target.parent.mkdir(exist_ok=True)
    target.write_bytes(placed)
    return [target if p == source else p for p in objects]
