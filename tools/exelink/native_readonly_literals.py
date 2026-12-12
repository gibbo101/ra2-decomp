# SPDX-License-Identifier: MIT
"""Restore shared and distinct scalar storage selected by the retail link."""

import struct

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, COMDAT_ANY, REL_DIR32, SCN_LNK_COMDAT, section_alignment
from place_reconstructed import Object


BOUNCE_SCALE = "__real@4@3fef8000800000000000"
ANIM_SCALE = "__real@4@3fef8000800080008000"
VOLUME_SCALE = "?DAT_007EAAE0@@3MB"
HOUSE_SCALE = "__real@4@3ff8a3d70a0000000000"
MAPGEN_LITERALS = (
    ("?Get_Angle_Score@MapRegionClass@@QAENABVCell@@0N@Z", 0x0058C7D2, 0x007ED6A8,
     "__real@8@4000a000000000000000", "_?_random_weight@?1??Get_Angle_Score@MapRegionClass@@QAENABVCell@@0N@Z@4NB"),
    ("?Seed_River@MapGeneratorClass@@QAE_NABVCell@@N_N@Z", 0x0059E375, 0x007ED778,
     "__real@8@3ffeb333333333333000", "_?_raise_chance@?1??Seed_River@MapGeneratorClass@@QAE_NABVCell@@N_N@Z@4NB"),
)
# The two array entries describe every non-debug incoming relocation to the
# retired symbols. The original uses the surviving copy at each site.
SHARED = (
    ("bounce.obj", BOUNCE_SCALE, "anim.obj", ANIM_SCALE, 0x007E3560,
     "bounce.obj", "?Init@BounceClass@@QAEXABVCoord@@NNNABVVector3@@N@Z",
     (0x004398A9, 0x004398BA, 0x004398C8), True),
    ("globals.obj", VOLUME_SCALE, "house.obj", HOUSE_SCALE, 0x007EAAE0,
     "voc.obj", "?Read_INI@VocEntry@@QAE_NAAVINIClass@@@Z", (0x00750509, 0x007505A4), False),
)


# Retail shares the map generator's local 5.0 between the out-of-line
# tile-patch score, its inline copy, and Spread_Land.
TILE_PATCH_WEIGHT = "_?_random_range@?1??Get_Tile_Patch_Score@MapGeneratorClass@@QBENABVCell@@0@Z@4NB"
POOLED_FIVE = "__real@8@4001a000000000000000"
TILE_PATCH_STORAGE = 0x007ED808
TILE_PATCH_USERS = (
    ("?Place_Tile_Patch@MapGeneratorClass@@QAEXPAVCellClass@@W4IsometricTileType@@HH_N@Z", 0x005A4E8F),
    ("?Get_Tile_Patch_Score@MapGeneratorClass@@QBENABVCell@@0@Z", 0x005A5001),
)
SPREAD_LAND = "?Spread_Land@MapGeneratorClass@@QAEHHABV?$TRect@H@@ABVPoint2D@@_NABVCell@@N2@Z"

# The retail 0.7 used by both vegetation routines sits between the compiled
# 25.0 and 84.0 contributions, outside Seed_River's literal run.
VEGETATION = (
    ("__real@8@4003c800000000000000", 0x007EDAB8),
    ("__real@8@3ffeb333333333333000", 0x007EDAC0),
    ("__real@8@4005a000000000000000", 0x007EDAC8),
)
VEGETATION_USERS = (
    ("?Generate_Vegetation@MapGeneratorClass@@QAEXXZ", 0x005A3F4C),
    ("?Generate_Arctic_Vegetation@MapGeneratorClass@@QAEXXZ", 0x005A4428),
)


def read_scalar(obj, name, width, address, read_retail):
    return scalar(obj, obj.externals.get(name), width, address, read_retail)


def scalar(obj, symbol, width, address, read_retail):
    if symbol is None or symbol.section <= 0 or symbol.type or obj.extents[symbol.index]:
        return None
    section = obj.coff.sections[symbol.section - 1]
    payload = section.data[symbol.value:symbol.value + width]
    if section.name != ".rdata" or section.relocs or payload != read_retail(address, width):
        return None
    return symbol, section, payload


def verified_operand(obj, function, address, target, literal, starts, read_retail):
    begin = starts.get(function)
    symbol = obj.externals.get(function)
    if begin is None or symbol is None or symbol.section <= 0 or address < begin + 2:
        return None
    section = obj.coff.sections[symbol.section - 1]
    offset = symbol.value + address - begin
    if not section.is_code or offset + 6 > len(section.data):
        return None
    around = read_retail(address - 2, 8)
    if (around[2:6] != struct.pack("<I", target) or section.data[offset - 2:offset] != around[:2]
            or section.data[offset:offset + 4] != bytes(4) or section.data[offset + 4:offset + 6] != around[6:]):
        return None
    matches = [i for i, r in enumerate(section.relocs) if r.offset == offset and r.type == REL_DIR32
               and obj.coff.by_index[r.symbol].name == literal]
    return (section.number, matches[0]) if len(matches) == 1 else None


def incoming(obj, name):
    indices = {s.index for s in obj.coff.symbols if s.name == name}
    return {(sec.number, i) for sec in obj.coff.sections if not sec.name.startswith(".debug$")
            for i, (_, index, _) in enumerate(obj.relocations[sec.number - 1]) if index in indices}


def resize_readonly(obj, section, payload, comdat):
    if (obj.lines[section.number - 1] or bool(section.flags & SCN_LNK_COMDAT) != comdat
            or section.relocs):
        return False
    try:
        definition = obj.section_definition(section)
    except ValueError:
        return False
    if any(r.symbol == definition.index for sec in obj.coff.sections for r in sec.relocs):
        return False
    auxiliary = obj.records[definition.index + 1]
    if (struct.unpack_from("<IHH", auxiliary) != (len(section.data), 0, 0)
            or auxiliary[14] != (COMDAT_ANY if comdat else 0)):
        return False
    if comdat:
        obj.headers[section.number - 1][9] &= ~SCN_LNK_COMDAT
        auxiliary[14] = 0
    struct.pack_into("<I", auxiliary, 0, len(payload))
    obj.data[section.number - 1] = payload
    return True


def share(objects, entry, starts, read_retail):
    source, alias, dest, existing, va, consumer, function, addresses, comdat = entry
    donor, owner, caller = (objects[name] for name in (source, dest, consumer))
    old = read_scalar(donor, alias, 4, va, read_retail)
    keep = read_scalar(owner, existing, 4, va, read_retail)
    if old is None or keep is None or alias in owner.externals:
        return False
    removed, section, _ = old
    retained, _, _ = keep
    sites = {verified_operand(caller, function, a, va, alias, starts, read_retail) for a in addresses}
    if None in sites or len(sites) != len(addresses) or incoming(caller, alias) != sites:
        return False
    if (len(section.data) != removed.value + 4 or comdat and removed.value != 0
            or any(s.value >= removed.value and s.index != removed.index and s.name != section.name
                   for s in donor.coff.symbols if s.section == section.number)):
        return False
    if not resize_readonly(donor, section, section.data[:removed.value], comdat):
        return False
    struct.pack_into("<Ih", donor.records[removed.index], 8, 0, 0)
    owner.add_symbol(alias, retained.value, retained.section, 0, CLASS_EXTERNAL)
    return True


def separate(mapgen, starts, read_retail, expected_size=368):
    sections = [s for s in mapgen.coff.sections if s.name == ".rdata" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(sections) != 1:
        return False
    section, = sections
    if expected_size is not None and len(section.data) != expected_size:
        return False
    payload = bytearray(section.data)
    for function, address, va, old, new in MAPGEN_LITERALS:
        existing = read_scalar(mapgen, old, 8, va, read_retail)
        site = verified_operand(mapgen, function, address, va, old, starts, read_retail)
        if existing is None or site is None or any(s.name == new for s in mapgen.coff.symbols):
            return False
        _, _, data = existing
        number, rank = site
        index = mapgen.add_symbol(new, len(payload), section.number, 0, CLASS_STATIC)
        offset, _, kind = mapgen.relocations[number - 1][rank]
        mapgen.relocations[number - 1][rank] = (offset, index, kind)
        payload.extend(data)
    return resize_readonly(mapgen, section, payload, False)


def share_tile_patch_weight(mapgen, starts, read_retail):
    existing = [s for s in mapgen.coff.symbols if s.name == TILE_PATCH_WEIGHT and s.section > 0]
    if len(existing) != 1:
        return
    keep, = existing
    if (scalar(mapgen, keep, 8, TILE_PATCH_STORAGE, read_retail) is None
            or read_scalar(mapgen, POOLED_FIVE, 8, TILE_PATCH_STORAGE, read_retail) is None):
        return
    sites = {verified_operand(mapgen, fn, addr, TILE_PATCH_STORAGE, TILE_PATCH_WEIGHT, starts, read_retail)
             for fn, addr in TILE_PATCH_USERS}
    spread = verified_operand(mapgen, SPREAD_LAND, 0x0059C213, TILE_PATCH_STORAGE, POOLED_FIVE,
                              starts, read_retail)
    if (None in sites or len(sites) != len(TILE_PATCH_USERS) or incoming(mapgen, TILE_PATCH_WEIGHT) != sites
            or spread is None or incoming(mapgen, POOLED_FIVE) != {spread}):
        return
    number, rank = spread
    offset, _, kind = mapgen.relocations[number - 1][rank]
    mapgen.relocations[number - 1][rank] = (offset, keep.index, kind)


def move_readonly_after(obj, source, predecessor):
    """Rotate the .rdata slots through predecessor, preserving their relocation records."""
    slots = [s.number for s in obj.coff.sections
             if source <= s.number <= predecessor and s.name == ".rdata"]
    if len(slots) < 2 or slots[0] != source or slots[-1] != predecessor:
        return False
    selected = set(slots)
    # These contributions have no associative children in either VC6 profile.
    # A different object may require moving a debug family with its parent.
    for sym in obj.coff.symbols:
        if (sym.section <= 0 or sym.value or sym.storage != CLASS_STATIC or obj.extents[sym.index] != 1
                or sym.name != obj.coff.sections[sym.section - 1].name):
            continue
        aux = obj.records[sym.index + 1]
        parent, = struct.unpack_from("<H", aux, 12)
        if aux[14] == 5 and (parent in selected or sym.section in selected):
            return False
    if any(obj.lines[n - 1] for n in slots):
        return False

    rotated = slots[1:] + slots[:1]
    relocated = dict(zip(rotated, slots))
    for fields in (obj.headers, obj.data, obj.relocations, obj.lines):
        snapshot = [fields[n - 1] for n in rotated]
        for n, field in zip(slots, snapshot):
            fields[n - 1] = field
    for sym in obj.coff.symbols:
        if sym.section in relocated:
            struct.pack_into("<h", obj.records[sym.index], 12, relocated[sym.section])
    return True


def place_vegetation(mapgen, raw, other_paths, starts, read_retail):
    slots = []
    for name, address in VEGETATION:
        result = read_scalar(mapgen, name, 8, address, read_retail)
        if result is None:
            return
        symbol, section, _ = result
        if (symbol.value or len(section.data) != 8 or not section.flags & SCN_LNK_COMDAT
                or section_alignment(raw, section.number) != 8):
            return
        try:
            definition = mapgen.section_definition(section)
        except ValueError:
            return
        if mapgen.records[definition.index + 1][14] != COMDAT_ANY:
            return
        slots.append(symbol.section)
    left, center, right = slots
    if not center < left < right:
        return
    name, va = VEGETATION[1]
    sites = {verified_operand(mapgen, fn, addr, va, name, starts, read_retail) for fn, addr in VEGETATION_USERS}
    if None in sites or len(sites) != len(VEGETATION_USERS) or incoming(mapgen, name) != sites:
        return
    encoded = name.encode() + b"\0"
    if any(encoded in path.read_bytes() for path in other_paths):
        return
    move_readonly_after(mapgen, center, left)


def compatible_owners(paths, selected):
    """Check that later objects cannot supply or silently reuse a retired copy."""
    positions = {path: i for i, path in enumerate(paths)}
    for path in paths:
        raw = path.read_bytes()
        for source, alias, dest, existing, _, consumer, *_ in SHARED:
            check_alias = path not in (selected[source], selected[consumer]) and alias.encode() + b"\0" in raw
            check_owner = positions[path] < positions[selected[dest]] and existing.encode() + b"\0" in raw
            if not (check_alias or check_owner):
                continue
            obj = CoffObject(raw)
            if check_alias:
                if any(s.name == alias and s.section > 0 for s in obj.symbols):
                    return False
                if any(obj.by_index[r.symbol].name == alias for sec in obj.sections
                       if not sec.name.startswith(".debug$") for r in sec.relocs):
                    return False
            if check_owner and any(s.name == existing and s.section > 0 for s in obj.symbols):
                return False
    return True


def stage(paths, out, rows, read_retail):
    if read_retail is None:
        return paths
    required = {name for entry in SHARED for name in (entry[0], entry[2], entry[5])} | {"mapgen.obj"}
    found = {p.name: p for p in paths if p.name in required}
    if found.keys() != required or sum(p.name in required for p in paths) != len(required):
        return paths
    if not compatible_owners(paths, found):
        return paths
    starts = {row["symbol"]: row["address"] for row in rows}
    raw = {name: p.read_bytes() for name, p in found.items()}
    objects = {name: Object(data) for name, data in raw.items()}
    if not all(share(objects, entry, starts, read_retail) for entry in SHARED):
        return paths
    if not separate(objects["mapgen.obj"], starts, read_retail):
        return paths
    share_tile_patch_weight(objects["mapgen.obj"], starts, read_retail)
    other_paths = (p for p in paths if p != found["mapgen.obj"])
    place_vegetation(objects["mapgen.obj"], raw["mapgen.obj"], other_paths, starts, read_retail)
    directory = out / "retail-readonly-literals"
    directory.mkdir(exist_ok=True)
    changed = {name for entry in SHARED for name in (entry[0], entry[2])} | {"mapgen.obj"}
    for name in changed:
        (directory / name).write_bytes(objects[name].build())
    return [directory / p.name if p.name in changed else p for p in paths]


def stage_mapgen_scalars(paths, out, rows, read_retail):
    """Keep the angle weight and river chance distinct on the expanded MapGen layout."""
    candidates = [p for p in paths if p.name == "mapgen.obj"]
    if len(candidates) != 1:
        return paths
    source, = candidates
    obj = Object(source.read_bytes())
    locals_by_name = {s.name: s for s in obj.coff.symbols if s.section > 0}
    for name, address in (
            ("_?_min_patch@?1??Create_Tiberium@MapGeneratorClass@@QAEXXZ@4HB", 0x007ED7B8),
            ("_?_shore_growth@?1??Seed_Vegetation@MapGeneratorClass@@QAEXXZ@4HB", 0x007ED7D0)):
        if scalar(obj, locals_by_name.get(name), 4, address, read_retail) is None:
            return paths
    starts = {row["symbol"]: row["address"] for row in rows}
    if not separate(obj, starts, read_retail, expected_size=None):
        return paths
    target = out / "mapgen-scalars" / source.name
    target.parent.mkdir(exist_ok=True)
    target.write_bytes(obj.build())
    return [target if p == source else p for p in paths]


ROAD_TILE = "?Find_Dirt_Road_Tile@MapGeneratorClass@@SI_NW4FacingType@@ABVCell@@HAAW4IsometricTileType@@AAV3@AAH@Z"
ROAD_STORAGE = 0x007ED838
ROAD_LITERAL = "_mapgen_road_literal"


def mapgen_road_slices(data, read):
    """Verify the expanded table-order layout and return slices of the compiled data."""
    # Group land, water and region thresholds, retaining the geometry offset.
    # Put all three angle weights with the bridge, mask, ramp and start parameters.
    angles = ((488, 496), (8, 16), (0, 8), (16, 96))
    if (len(data) != 504 or data[96:228] != read(0x007ED620, 132)
            or b"".join(data[i:j] for i, j in angles) != read(0x007ED6A8, 104)
            or data[228:256] != read(0x007ED71C, 28) or data[256:264] != read(0x007ED990, 8)
            or data[264:288] != read(0x007ED740, 24) or data[288:292] != read(0x007ED738, 4)
            or data[292:304] != read(0x007ED764, 12) or data[304:308] != read(0x007ED774, 4)
            or data[308:320] != read(0x007ED780, 12) or data[496:504] != read(0x007ED778, 8)
            or data[320:336] != read(0x007ED790, 16)
            or data[336:356] != read(0x007ED7A8, 20) or data[376:380] != read(0x007ED7D0, 4)
            or data[384:440] != read(0x007ED7D8, 56) or data[448:456] != read(0x007ED810, 8)
            or data[440:448] != read(0x007ED818, 8) or data[456:472] != read(0x007ED820, 16)
            or data[472:488] != read(0x007ED844, 16)
            or data[360:376] != read(0x007ED7C0, 16) or data[356:360] + data[380:384] != bytes(8)):
        return None

    # Keep the land sets and angle weights in place. Get_Spread_Score's
    # three parameters are at +0x144 from ISO_TILE_SIZE. The two region
    # thresholds and the tiberium distance scale form one run at +0x188.
    # Retain the temperate and arctic vegetation groups as separate runs.
    return (((472, 488), (448, 472), (352, 356), (308, 320), (424, 448),
             (256, 264), (96, 232)) + angles
            + ((408, 424), (232, 256), (288, 292), (304, 308), (264, 288),
               (368, 380), (292, 304), (384, 408), (496, 504), (320, 336),
               (360, 368), (336, 352)))


def compact_mapgen(obj, starts, read):
    sections = [s for s in obj.coff.sections if s.name == ".rdata" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(sections) != 1:
        return False
    section, = sections
    order = mapgen_road_slices(section.data, read)
    if order is None:
        return False
    shared, vegetation = VEGETATION[1]
    road = verified_operand(obj, ROAD_TILE, 0x005A8FFD, ROAD_STORAGE, shared, starts, read)
    existing = read_scalar(obj, shared, 8, ROAD_STORAGE, read)
    keep = {verified_operand(obj, fn, addr, vegetation, shared, starts, read) for fn, addr in VEGETATION_USERS}
    if (road is None or existing is None or None in keep or len(keep) != len(VEGETATION_USERS)
            or existing[2] != read(vegetation, 8) or incoming(obj, shared) != keep | {road}
            or any(s.name == ROAD_LITERAL for s in obj.coff.symbols)):
        return False

    symbols = [s for s in obj.coff.symbols if s.section == section.number and s.name != section.name]
    if {s.value for s in symbols if s.name.endswith("@4HB") and s.value in (352, 376)} != {352, 376}:
        return False
    payload = bytearray()
    positions = {}
    for begin, end in order:
        if begin == 472:  # Insert the road literal before the light counts.
            position = len(payload)
            payload.extend(existing[2])
        for s in symbols:
            if begin <= s.value < end:
                positions[s.index] = len(payload) + s.value - begin
        payload.extend(section.data[begin:end])
    if (len(positions) != len(symbols) or len(payload) != len(section.data)
            or not resize_readonly(obj, section, payload, False)):
        return False
    for index, value in positions.items():
        struct.pack_into("<I", obj.records[index], 8, value)
    number, rank = road
    offset, _, kind = obj.relocations[number - 1][rank]
    index = obj.add_symbol(ROAD_LITERAL, position, section.number, 0, CLASS_STATIC)
    obj.relocations[number - 1][rank] = offset, index, kind
    return True


def stage_mapgen_road(paths, out, rows, read):
    owners = [p for p in paths if p.name == "mapgen.obj"]
    if len(owners) != 1:
        return paths
    source, = owners
    obj = Object(source.read_bytes())
    starts = {row["symbol"]: row["address"] for row in rows}
    if not compact_mapgen(obj, starts, read):
        return paths
    target = out / "mapgen-road" / source.name
    target.parent.mkdir(exist_ok=True)
    target.write_bytes(obj.build())
    return [target if p == source else p for p in paths]
