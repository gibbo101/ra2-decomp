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


def separate(mapgen, starts, read_retail):
    sections = [s for s in mapgen.coff.sections if s.name == ".rdata" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(sections) != 1:
        return False
    section, = sections
    if len(section.data) != 368:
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


def infantry_controls(raw, read):
    """Retain the unnamed DWORD between MasterDoControls and the first Infantry vtable."""
    obj = Object(raw)
    sections = [s for s in obj.coff.sections if s.name == ".rdata" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(sections) != 1:
        return None
    section, = sections
    labels = {s.name: s.value for s in obj.coff.symbols if s.section == section.number and s.name != ".rdata"}
    if (labels != {"_ISO_TILE_SIZE": 0, "_ONE_RAD": 8, "?INI_Name@InfantryClass@@0QBDB": 16,
                   "?HumanShape@InfantryClass@@2QBHB": 20, "?MasterDoControls@InfantryClass@@0QBUDoStruct@@B": 148}
            or len(section.data) != 148 + 42 * 4 or len(section.relocs) != 1
            or section.data[:16] != read(0x007EAEE8, 16) or section.data[16:20] != bytes(4)
            or section.data[20:] != read(0x007EAEFC, 296)):
        return None
    pointer, = section.relocs
    name = obj.coff.by_index[pointer.symbol]
    table = obj.externals.get("??_7InfantryClass@@6BINoticeSource@@@")
    if (pointer.offset != 16 or pointer.type != REL_DIR32 or name.section <= 0 or name.value
            or obj.coff.sections[name.section - 1].data != b"Infantry\0"
            or read(0x007EAEF8, 4) != struct.pack("<I", 0x008173D0) or read(0x008173D0, 9) != b"Infantry\0"
            or table is None or table.section <= section.number or table.value != 4):
        return None
    vtable = obj.coff.sections[table.section - 1]
    # Base RA2 has the same word at 0x007A350C after 38 entries instead of 42.
    # Neither game has a known reference or a source name for it.
    word = struct.pack("<I", 16)
    if ([(r.offset, r.type) for r in vtable.relocs] != [(0, REL_DIR32), (4, REL_DIR32)]
            or obj.coff.by_index[vtable.relocs[0].symbol].name != "??_R4InfantryClass@@6BINoticeSource@@@"
            or vtable.data != bytes(8)
            or read(0x007EB024, 12) != word + struct.pack("<II", 0x00803300, 0x00410590)):
        return None
    definition = obj.section_definition(section)
    aux = obj.records[definition.index + 1]
    if (struct.unpack_from("<IHH", aux) != (len(section.data), 1, 0)
            or any(r.symbol == definition.index for s in obj.coff.sections for r in s.relocs)):
        return None
    obj.data[section.number - 1] = section.data + word
    struct.pack_into("<I", aux, 0, len(section.data) + len(word))
    return obj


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
    if not separate(objects["mapgen.obj"], starts, read_retail):
        infantry = [p for p in paths if p.name == "infantry.obj"]
        controls = infantry_controls(infantry[0].read_bytes(), read_retail) if len(infantry) == 1 else None
        if controls is None or not share(objects, SHARED[1], starts, read_retail):
            return paths
        directory = out / "house-volume"
        directory.mkdir(exist_ok=True)
        objects["infantry.obj"] = controls
        changed = {"globals.obj", "house.obj", "infantry.obj"}
        for name in changed:
            (directory / name).write_bytes(objects[name].build())
        return [directory / p.name if p.name in changed else p for p in paths]
    if not all(share(objects, entry, starts, read_retail) for entry in SHARED):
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
