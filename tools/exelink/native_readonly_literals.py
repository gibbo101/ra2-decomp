# SPDX-License-Identifier: MIT
"""Restore shared and distinct literal storage selected by the retail link."""

import struct

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, COMDAT_ANY, REL_DIR32, SCN_LNK_COMDAT, SCN_MEM_WRITE, section_alignment
from native_comdats import reorder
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


def verified_operand(obj, function, address, target, literal, starts, read_retail, *, suffix_size=2):
    begin = starts.get(function)
    symbol = obj.externals.get(function)
    if begin is None or symbol is None or symbol.section <= 0 or address < begin + 2:
        return None
    section = obj.coff.sections[symbol.section - 1]
    offset = symbol.value + address - begin
    if not section.is_code or offset + 4 + suffix_size > len(section.data):
        return None
    around = read_retail(address - 2, 6 + suffix_size)
    if (around[2:6] != struct.pack("<I", target) or section.data[offset - 2:offset] != around[:2]
            or section.data[offset:offset + 4] != bytes(4)
            or section.data[offset + 4:offset + 4 + suffix_size] != around[6:]):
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
        return False
    keep, = existing
    if (scalar(mapgen, keep, 8, TILE_PATCH_STORAGE, read_retail) is None
            or read_scalar(mapgen, POOLED_FIVE, 8, TILE_PATCH_STORAGE, read_retail) is None):
        return False
    sites = {verified_operand(mapgen, fn, addr, TILE_PATCH_STORAGE, TILE_PATCH_WEIGHT, starts, read_retail)
             for fn, addr in TILE_PATCH_USERS}
    spread = verified_operand(mapgen, SPREAD_LAND, 0x0059C213, TILE_PATCH_STORAGE, POOLED_FIVE,
                              starts, read_retail)
    if (None in sites or len(sites) != len(TILE_PATCH_USERS) or incoming(mapgen, TILE_PATCH_WEIGHT) != sites
            or spread is None or incoming(mapgen, POOLED_FIVE) != {spread}):
        return False
    number, rank = spread
    offset, _, kind = mapgen.relocations[number - 1][rank]
    mapgen.relocations[number - 1][rank] = (offset, keep.index, kind)
    return True


def stage_tile_patch_weight(paths, out, rows, read_retail):
    """Bind the three MapGen operands even if another literal group is unavailable."""
    mapgens = [path for path in paths if path.name == "mapgen.obj"]
    if len(mapgens) != 1:
        return paths
    source, = mapgens
    mapgen = Object(source.read_bytes())
    starts = {row["symbol"]: row["address"] for row in rows}
    if not share_tile_patch_weight(mapgen, starts, read_retail):
        return paths
    output = out / "retail-tile-patch" / source.name
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(mapgen.build())
    return [output if path == source else path for path in paths]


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


def compatible_owners(paths, selected, entries=SHARED):
    """Check that later objects cannot supply or silently reuse a retired copy."""
    positions = {path: i for i, path in enumerate(paths)}
    for path in paths:
        raw = path.read_bytes()
        for source, alias, dest, existing, _, consumer, *_ in entries:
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
    if (vtable.name != ".rdata" or not vtable.flags & SCN_LNK_COMDAT or vtable.flags & SCN_MEM_WRITE
            or [(r.offset, r.type) for r in vtable.relocs] != [(0, REL_DIR32), (4, REL_DIR32)]
            or obj.coff.by_index[vtable.relocs[0].symbol].name != "??_R4InfantryClass@@6BINoticeSource@@@"
            or obj.coff.by_index[vtable.relocs[1].symbol].name != "?INoticeSource_Unknown@AbstractClass@@UAGXXZ"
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


def house_tables_ready(house, cpu, read):
    """Require the complete wall-facing prefix and the writable CPU name table."""
    headers = [s for s in house.coff.sections if s.name == ".rdata" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(headers) != 1:
        return False
    head, = headers
    if (len(head.data) != 88 or head.relocs or head.data != read(0x007EA758, 88)
            or {s.name: s.value for s in house.coff.symbols if s.section == head.number and s.name != ".rdata"}
            != {"_ISO_TILE_SIZE": 0, "_ONE_RAD": 8, "_IID_IHouse": 16,
                "_wall_step_facings": 56, "_wall_adjacent_facings": 72}):
        return False

    tables = [s for s in cpu.coff.sections if s.name == ".data" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(tables) != 1:
        return False
    table, = tables
    if (table.data != bytes(36) or not table.flags & SCN_MEM_WRITE
            or [(r.offset, r.type) for r in table.relocs] != [(i * 4, REL_DIR32) for i in range(9)]
            or not any(s.section == table.number and s.value == 0 and s.name.startswith("_?names@?1??Get_CPU_Type_Name@@")
                       for s in cpu.coff.symbols)):
        return False
    # VC6 emits the nine names in reverse index order. The first string
    # after them is CyrixInstead, at 0x00822CC8.
    cursor = 0x00822C78
    for index, r in enumerate(reversed(table.relocs), 1):
        symbol = cpu.coff.by_index[r.symbol]
        if symbol.section != table.number + index or symbol.value:
            return False
        literal = cpu.coff.sections[symbol.section - 1]
        address, = struct.unpack("<I", read(0x00822C54 + r.offset, 4))
        if (address != cursor or literal.name != ".data" or not literal.flags & SCN_MEM_WRITE
                or literal.relocs or not literal.data.endswith(bytes(1)) or 0 in literal.data[:-1]
                or read(address, len(literal.data)) != literal.data):
            return False
        cursor += (len(literal.data) + 3) & ~3
    return cursor == 0x00822CC8


def stage_house_volume(paths, out, starts, read):
    # Without the full pool, the volume and Infantry contributions balance
    # only after the preceding read-only tables have their CD storage.
    names = {"getcpu.obj", "globals.obj", "house.obj", "infantry.obj", "voc.obj"}
    selected = {p.name: p for p in paths if p.name in names}
    if selected.keys() != names or sum(p.name in names for p in paths) != len(names):
        return paths
    house = Object(selected["house.obj"].read_bytes())
    if not house_tables_ready(house, Object(selected["getcpu.obj"].read_bytes()), read):
        return paths
    controls = infantry_controls(selected["infantry.obj"].read_bytes(), read)
    if controls is None or not compatible_owners(paths, selected, SHARED[1:]):
        return paths
    objects = {name: Object(selected[name].read_bytes()) for name in ("globals.obj", "voc.obj")}
    objects.update({"house.obj": house, "infantry.obj": controls})
    donor = objects["globals.obj"]
    volume = read_scalar(donor, VOLUME_SCALE, 4, 0x007EAAE0, read)
    if (volume is None or volume[0].value != 16 or volume[1].data[:16] != read(0x007E9B50, 16)
            or incoming(donor, VOLUME_SCALE) or not share(objects, SHARED[1], starts, read)):
        return paths
    directory = out / "house-volume"
    directory.mkdir(exist_ok=True)
    changed = {"globals.obj", "house.obj", "infantry.obj"}
    for name in changed:
        (directory / name).write_bytes(objects[name].build())
    return [directory / p.name if p.name in changed else p for p in paths]


def place_cell_shroud(obj, paths, cell, private, shared, function, starts, read_retail):
    # The next writable CD literal belongs to the MASM shroud draw.
    name = "??_C@_0L@HLOI@SHROUD?4SHP?$AA@"
    donor = obj.coff.sections[private.section - 1]
    host = obj.coff.sections[shared.section - 1]
    if (donor.name != ".data" or host.name != ".data" or donor.flags & SCN_LNK_COMDAT
            or not host.flags & SCN_LNK_COMDAT or donor.number == host.number
            or donor.data != b"FOG.SHP\0SHROUD.SHP\0" or host.data != donor.data[:8]
            or shared.value or private.value or donor.relocs or host.relocs
            or obj.lines[donor.number - 1] or obj.lines[host.number - 1]
            or read_retail(0x0081CE10, 19) != donor.data):
        return
    site = verified_operand(obj, function, 0x0047EFF2, 0x0081CE18, name, starts, read_retail)
    if site is None:
        return
    shroud = obj.coff.by_index[obj.relocations[site[0] - 1][site[1]][1]]
    if shroud.section != donor.number or shroud.value != 8 or shroud.storage != CLASS_STATIC:
        return
    if any(key == private.index for sec in obj.coff.sections if not sec.name.startswith(".debug$")
           for _, key, _ in obj.relocations[sec.number - 1]):
        return
    # A second FOG.SHP COMDAT could discard the contribution carrying the private suffix.
    for path in paths:
        if path == cell:
            continue
        raw = path.read_bytes()
        if shared.name.encode() in raw:
            if path.suffix.lower() != ".obj":
                return
            other = CoffObject(raw)
            if any(s.name == shared.name and s.section > 0 and s.storage == CLASS_EXTERNAL
                   for s in other.symbols):
                return
    for sec, labels in ((host, {shared.index}), (donor, {private.index, shroud.index})):
        definition = obj.section_definition(sec)
        if ({s.index for s in obj.coff.symbols if s.section == sec.number}
                != labels | {definition.index}
                or any(r.symbol == definition.index for section in obj.coff.sections
                       for r in section.relocs)):
            return
    struct.pack_into("<h", obj.records[shroud.index], 12, host.number)
    for section, data in ((host, donor.data), (donor, host.data)):
        obj.data[section.number - 1] = data
        struct.pack_into("<I", obj.records[obj.section_definition(section).index + 1], 0, len(data))


def share_cell_fog(paths, out, starts, read_retail):
    # VC6 and MASM each define FOG.SHP. Both retail load sites reference the same address.
    cells = [path for path in paths if path.name == "cell.obj"]
    if len(cells) != 1:
        return paths
    cell, = cells
    obj = Object(cell.read_bytes())
    name = "??_C@_07BIFH@FOG?4SHP?$AA@"
    args = "@CellClass@@QAEXABVPoint2D@@ABV?$TRect@H@@H@Z"
    target = 0x0081CE10
    # The following A3 instruction has another relocation immediately after its opcode.
    donor = verified_operand(obj, "?Draw_Shroud_Or_Fog_Shape" + args, 0x0047F005,
                             target, name, starts, read_retail, suffix_size=1)
    host = verified_operand(obj, "?Draw_Fog_Shape" + args, 0x0047F25F,
                            target, name, starts, read_retail)
    if donor is None or host is None:
        return paths

    section, index = donor
    offset, old, kind = obj.relocations[section - 1][index]
    keep = obj.relocations[host[0] - 1][host[1]][1]
    payload = b"FOG.SHP\0"
    if read_retail(target, len(payload)) != payload:
        return paths
    for symbol_index, storage in ((old, CLASS_STATIC), (keep, CLASS_EXTERNAL)):
        symbol = obj.coff.by_index[symbol_index]
        if symbol.section <= 0 or symbol.storage != storage:
            return paths
        data = obj.coff.sections[symbol.section - 1].data
        if data[symbol.value:symbol.value + len(payload)] != payload:
            return paths

    obj.relocations[section - 1][index] = (offset, keep, kind)
    place_cell_shroud(obj, paths, cell, obj.coff.by_index[old], obj.coff.by_index[keep],
                      "?Draw_Shroud_Or_Fog_Shape" + args, starts, read_retail)
    output = out / "retail-cell-fog" / cell.name
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(obj.build())
    return [output if path == cell else path for path in paths]


def place_smoke_decay(raw, starts, read_retail):
    """Place Smoke_AI's speed decay immediately before the PartSys geometry constants."""
    obj = Object(raw)
    literal = "__real@4@3ffdb333330000000000"
    target = 0x007EFB50
    scalar = read_scalar(obj, literal, 4, target, read_retail)
    if scalar is None:
        return raw
    symbol, section, _ = scalar
    if (symbol.value or len(section.data) != 4 or not section.flags & SCN_LNK_COMDAT
            or obj.records[obj.section_definition(section).index + 1][14] != COMDAT_ANY):
        return raw
    site = verified_operand(obj, "?Smoke_AI@ParticleSystemClass@@AAEXXZ", 0x0062F1CC,
                            target, literal, starts, read_retail)
    if site is None or incoming(obj, literal) != {site}:
        return raw

    geometry = [s for s in obj.coff.sections if s.name == ".rdata" and not s.flags & SCN_LNK_COMDAT
                and len(s.data) == 16 and s.data == read_retail(0x007EFB58, 16) and not s.relocs]
    if len(geometry) != 1 or geometry[0].number >= section.number:
        return raw
    slots = [s.number for s in obj.coff.sections if s.name == ".rdata" and s.data
             and geometry[0].number <= s.number < section.number]
    return reorder(raw, obj.coff, [[section.number, *slots]])


def stage(paths, out, rows, read_retail):
    if read_retail is None:
        return paths
    starts = {row["symbol"]: row["address"] for row in rows}
    particles = [p for p in paths if p.name == "partsys.obj"]
    if len(particles) == 1:
        original = particles[0].read_bytes()
        placed = place_smoke_decay(original, starts, read_retail)
        if placed != original:
            directory = out / "retail-readonly-literals"
            directory.mkdir(exist_ok=True)
            particle = directory / particles[0].name
            particle.write_bytes(placed)
            paths = [particle if p == particles[0] else p for p in paths]
    paths = share_cell_fog(paths, out, starts, read_retail)
    required = {name for entry in SHARED for name in (entry[0], entry[2], entry[5])} | {"mapgen.obj"}
    found = {p.name: p for p in paths if p.name in required}
    if found.keys() != required or sum(p.name in required for p in paths) != len(required):
        return paths
    if not compatible_owners(paths, found):
        return stage_house_volume(paths, out, starts, read_retail)
    raw = {name: p.read_bytes() for name, p in found.items()}
    objects = {name: Object(data) for name, data in raw.items()}
    if not all(share(objects, entry, starts, read_retail) for entry in SHARED):
        return stage_house_volume(paths, out, starts, read_retail)
    if not separate(objects["mapgen.obj"], starts, read_retail):
        return stage_house_volume(paths, out, starts, read_retail)
    other_paths = (p for p in paths if p != found["mapgen.obj"])
    place_vegetation(objects["mapgen.obj"], raw["mapgen.obj"], other_paths, starts, read_retail)
    directory = out / "retail-readonly-literals"
    directory.mkdir(exist_ok=True)
    changed = {name for entry in SHARED for name in (entry[0], entry[2])} | {"mapgen.obj"}
    for name in changed:
        (directory / name).write_bytes(objects[name].build())
    return [directory / p.name if p.name in changed else p for p in paths]
