# SPDX-License-Identifier: MIT
"""Verify the writable Diplomacy table with the Progress type change, keeping MapGen and Particle
together and separating double literals only where retail operands prove their use."""
import struct

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, COMDAT_ANY, REL_DIR32, SCN_LNK_COMDAT
from native_comdats import reorder
from native_control_layout import ordinary
from native_readonly_literals import (MAPGEN_LITERALS, VEGETATION, VEGETATION_USERS, incoming,
                                      read_scalar, resize_readonly, verified_operand)
from native_sections import replace_section, section_by_name
from place_reconstructed import Object


MEMBERS = ("abstract.obj", "mapgen.obj", "particle.obj", "partsys.obj", "progress.obj", "radar.obj")
# (table, dialog operands, update operands). The dialog skips entry 0
# and walks the two checkbox arrays to their one-past-the-end pointers.
CONTROLS = (
    ("_DiplomacyNameIDs", ((0x657DF5, 0), (0x65800A, 4)), ((0x658352, 0),)),
    ("_DiplomacyKillsIDs", ((0x657E14, 0), (0x65804E, 4)), ((0x658349, 0),)),
    ("_DiplomacyAllianceIDs", ((0x657E62, 4), (0x6581E2, 0), (0x6581EF, 32),
                               (0x658221, 0), (0x65822F, 32)), ((0x658498, 0),)),
    ("_DiplomacyChatIDs", ((0x657E72, 4), (0x6581F6, 0), (0x658203, 32), (0x658299, 0),
                           (0x6582AC, 32)), ((0x658532, 0), (0x65855C, 0))),
)
DIALOG = "?Diplomacy_Dialog_Proc@@YGHPAUHWND__@@IIJ@Z"
UPDATE = "?FUN_00658330@RadarClass@@QAEXPAUHWND__@@HPAVHouseClass@@@Z"
FIRE = "?Fire_Behavior_AI@ParticleClass@@QAEXXZ"
GAS = "?Gas_Motion_AI@ParticleClass@@QAEXXZ"
SMOKE = "?Smoke_AI@ParticleSystemClass@@AAEXXZ"


def check_addends(obj, section, boundaries, *, one_past=False):
    """A symbol moves with its block. An addend into another block would not."""
    symbols = {s.index: s.value for s in ordinary(obj, section, len(section.data))}
    ends = {i: next(end for end in boundaries if pos < end)
            for i, pos in symbols.items() if pos < len(section.data)}
    if len(ends) != len(symbols):
        raise ValueError("unexpected symbol outside contribution")
    for user in obj.coff.sections:
        if user.name.startswith(".debug$"):
            continue
        for reloc in user.relocs:
            if reloc.symbol not in symbols:
                continue
            off = reloc.offset
            if reloc.type != REL_DIR32 or off + 4 > len(user.data):
                raise ValueError("unexpected data reference")
            addend, = struct.unpack_from("<I", user.data, off)
            end = ends[reloc.symbol]
            if symbols[reloc.symbol] + addend >= end + int(one_past and end == len(section.data)):
                raise ValueError("reference crosses a moved contribution")


NAMES = CONTROLS[0][0]


def split_controls(obj, starts, read):
    rd = section_by_name(obj, ".rdata")
    wr = section_by_name(obj, ".data")
    tables = [s for s in ordinary(obj, rd, 112) if s.value >= 16]
    buttons = list(ordinary(obj, wr, 40))
    controls = ("Kills", "Alliance", "Chat")
    if (rd.flags != 0x40400040 or wr.flags != 0xC0300040 or rd.relocs
            or wr.data[8:] + rd.data[16:] != read(0x008391FC, 128) or any(wr.data[:8])
            or sorted((s.value, s.name) for s in tables) != [
                (16 + 32 * i, "_Diplomacy" + label + "IDs") for i, label in enumerate(controls)]
            or sorted((s.value, s.name) for s in buttons) != [
                (0, "?BriefingButtonShapeName@@3PBDB"), (4, "?OptionsButtonShapeName@@3PBDB"), (8, NAMES)]
            or [(r.offset, r.type) for r in wr.relocs] != [(0, REL_DIR32), (4, REL_DIR32)]):
        raise ValueError("unexpected Radar controls")
    # The second dialog reference points at entry 1, not the start of the array.
    sites = set()
    for function, va, addend in ((DIALOG, 0x00657DF5, 0), (DIALOG, 0x0065800A, 4),
                                 (UPDATE, 0x00658352, 0)):
        fn = obj.externals[function]
        if fn.section <= 0:
            raise ValueError("missing Diplomacy reader")
        section = obj.coff.sections[fn.section - 1]
        offset = fn.value + va - starts[function]
        if (not section.is_code or offset < 0 or section.data[offset:offset + 4] != struct.pack("<I", addend)
                or read(va, 4) != struct.pack("<I", 0x008391FC + addend)):
            raise ValueError("unexpected Diplomacy operand")
        sites.update((section.number, i) for i, r in enumerate(section.relocs)
                     if r.offset == offset and r.type == REL_DIR32 and obj.coff.by_index[r.symbol].name == NAMES)
    if len(sites) != 3 or sites != incoming(obj, NAMES):
        raise ValueError("unexpected Diplomacy references")


def radar(obj, starts, read):
    if len(section_by_name(obj, ".data").data) == 40:
        return split_controls(obj, starts, read)
    rd = section_by_name(obj, ".rdata")
    wr = section_by_name(obj, ".data")
    buttons = [(0, "?BriefingButtonShapeName@@3PBDB"), (4, "?OptionsButtonShapeName@@3PBDB")]
    buttons.extend((8 + i * 32, name) for i, (name, _, _) in enumerate(CONTROLS))
    ordinary(obj, rd, 16)
    if (rd.flags != 0x40400040 or wr.flags != 0xC0300040 or rd.relocs
            or wr.data[8:] != read(0x008391FC, 128) or any(wr.data[:8])
            or sorted((s.value, s.name) for s in ordinary(obj, wr, 136)) != buttons
            or [(r.offset, r.type) for r in wr.relocs] != [(0, REL_DIR32), (4, REL_DIR32)]):
        raise ValueError("unexpected Radar controls")
    for i, (name, dialog, update) in enumerate(CONTROLS):
        target = 0x008391FC + 32 * i
        found = set()
        for function, operands in ((DIALOG, dialog), (UPDATE, update)):
            fn = obj.externals.get(function)
            if fn is None or fn.section <= 0 or function not in starts:
                raise ValueError("missing Diplomacy reader")
            section = obj.coff.sections[fn.section - 1]
            for va, addend in operands:
                offset = fn.value + va - starts[function]
                if (not section.is_code or offset < 0
                        or section.data[offset:offset + 4] != struct.pack("<I", addend)
                        or read(va, 4) != struct.pack("<I", target + addend)):
                    raise ValueError("unexpected Diplomacy operand")
                matches = [j for j, r in enumerate(section.relocs) if r.offset == offset
                           and r.type == REL_DIR32 and obj.coff.by_index[r.symbol].name == name]
                if len(matches) != 1:
                    raise ValueError("missing Diplomacy relocation")
                found.add((section.number, matches[0]))
        if len(found) != len(dialog) + len(update) or found != incoming(obj, name):
            raise ValueError("unexpected Diplomacy references")


def separate(obj, section, offset, entry, starts, read):
    fn, va, target, literal, name = entry
    existing = read_scalar(obj, literal, 8, target, read)
    site = verified_operand(obj, fn, va, target, literal, starts, read)
    if not existing or not site or any(s.name == name for s in obj.coff.symbols):
        raise ValueError("unexpected pooled constant")
    number, rank = site
    index = obj.add_symbol(name, offset, section.number, 0, CLASS_STATIC)
    pos, _, kind = obj.relocations[number - 1][rank]
    obj.relocations[number - 1][rank] = (pos, index, kind)
    return existing[2]


def particle(obj, systems, starts, read):
    """The Particle vtables separate the divisor from the three motion scales."""
    scales = ((obj, FIRE, 0x0062CB5B, 0, "?ParticleFireStep@@3NB"),
              (obj, GAS, 0x0062D4D8, 8, "?ParticleGasLevelScale@@3NB"),
              (systems, SMOKE, 0x0062F1CC, 16, "_SmokeSpeedDecay"))
    for owner, base, size, labels in (
            (obj, 0x007EF900, 20, [(16, "?ParticleFireDivisor@@3HB")]),
            (systems, 0x007EFB40, 44, [(offset, name) for _, _, _, offset, name in scales])):
        section = section_by_name(owner, ".rdata")
        symbols = {(s.value, s.name) for s in ordinary(owner, section, size)}
        if (section.flags != 0x40400040 or section.relocs or section.data != read(base, size)
                or not symbols.issuperset(labels)):
            raise ValueError("unexpected Particle storage")
    for owner, function, operand, offset, name in scales:
        site = verified_operand(owner, function, operand, 0x007EFB40 + offset, name, starts, read)
        if not site or incoming(owner, name) != {site}:
            raise ValueError("unexpected Particle scale reference")


ROAD = "?Find_Dirt_Road_Tile@MapGeneratorClass@@SI_NW4FacingType@@ABVCell@@HAAW4IsometricTileType@@AAV3@AAH@Z"


def road_weight(obj, section, starts, read, split):
    """Bind the road and vegetation reads of 0.7 after separating Seed_River."""
    name, va = VEGETATION[1]
    symbol, literal, value = read_scalar(obj, name, 8, 0x007ED838, read) or (None, None, None)
    if (not symbol or symbol.value or len(literal.data) != 8 or literal.flags != 0x40401040
            or value != read(va, 8) or list(ordinary(obj, literal, 8)) != [symbol]
            or obj.records[obj.section_definition(literal).index + 1][14] != COMDAT_ANY):
        raise ValueError("unexpected road weight")
    road = verified_operand(obj, ROAD, 0x005A8FFD, 0x007ED838, name, starts, read)
    sites = {verified_operand(obj, fn, operand, va, name, starts, read)
             for fn, operand in VEGETATION_USERS}
    if not road or None in sites or len(sites) != 2 or incoming(obj, name) != sites | {road}:
        raise ValueError("unexpected road or vegetation references")
    if split:
        return separate(obj, section, 344, (ROAD, 0x005A8FFD, 0x007ED838, name, "_mapgen_road_literal"),
                        starts, read)
    if not resize_readonly(obj, literal, b"", True):
        raise ValueError("cannot move road weight")
    struct.pack_into("<Ih", obj.records[symbol.index], 8, 344, section.number)
    return value


def vegetation(obj, read):
    # Keep the original literal between 25.0 and 84.0 for the vegetation readers.
    slots = []
    for name, va in VEGETATION:
        symbol, section, _ = read_scalar(obj, name, 8, va, read) or (None, None, None)
        if (not symbol or symbol.value or len(section.data) != 8 or section.flags != 0x40401040
                or obj.records[obj.section_definition(section).index + 1][14] != COMDAT_ANY):
            raise ValueError("unexpected Vegetation literals")
        slots.append(section.number)
    left, center, right = slots
    if left < center < right:
        return obj.build()
    if not center < left < right:
        raise ValueError("unexpected Vegetation order")
    group = [s.number for s in obj.coff.sections if s.name == ".rdata" and center < s.number <= left]
    raw = obj.build()
    return reorder(raw, Object(raw).coff, [group + [center]])


def mapgen(obj, starts, read):
    section = section_by_name(obj, ".rdata")
    size = len(section.data)
    if size == 564 and not section.relocs and section.data == read(0x007ED620, 564):
        return vegetation(obj, read)
    if size not in (344, 352) or section.flags != 0x40400040:
        raise ValueError("unexpected MapGen data")
    symbols = list(ordinary(obj, section, size))
    by_pos = {s.value: s.name for s in symbols}
    if (len(by_pos) != len(symbols) or by_pos.get(160, "").split("@")[0] != "_?_height_max"
            or not by_pos.get(40, "").startswith("_?_angle_weight@?1??Get_Angle_Score@")
            or not by_pos.get(48, "").startswith("_?_length_weight@?1??Get_Angle_Score@")
            or any(i > 344 for i in by_pos)
            or {i for i in by_pos if 40 <= i < 56} != {40, 48}
            or section.data[40:48] != read(0x007ED6B8, 8)
            or section.data[48:56] != read(0x007ED6B0, 8)
            or [by_pos.get(i, "").split("@")[0] for i in (188, 192, 196)] != [
                "_?scale", "_?_random_range", "_?_step_weight"]
            or [by_pos.get(i) for i in range(200, 224, 8)] != [
                f"?DAT_{va:08X}@@3NB" for va in (0x007ED740, 0x007ED748, 0x007ED750)]
            or {i for i in by_pos if 160 < i < 224} != {188, 192, 196, 200, 208, 216}
            or section.data[160:188] != read(0x007ED688, 28)
            or section.data[188:200] != read(0x007ED764, 12)
            or section.data[200:224] != read(0x007ED740, 24)):
        raise ValueError("unexpected MapGen spread data")
    pairs = (
        (0, 0x007ED620, "_ISO_TILE_SIZE", "_ONE_RAD"),
        (56, 0x007ED6D8, "_?lo@?1??Build_Neighbor_Region_Mask@", "_?hi@?1??Build_Neighbor_Region_Mask@"),
        (224, 0x007ED790, "_?_random_weight@?1??Get_Angle_Score@MapGeneratorClass@",
         "_?_angle_weight@?1??Get_Angle_Score@MapGeneratorClass@"),
    )
    for pos, address, left, right in pairs:
        if ({i for i in by_pos if pos <= i < pos + 16} != {pos, pos + 8}
                or not by_pos[pos].startswith(left) or not by_pos[pos + 8].startswith(right)
                or section.data[pos:pos + 16] != read(address, 16)):
            raise ValueError("unexpected MapGen double pair")
    # The two land fraction triples have the same shape. Their operands
    # use different bases, separated by 32 bytes.
    if ([by_pos.get(i) for i in (16, 24, 32)] != [
            f"?DAT_{va:08X}@@3NB" for va in (0x007ED720, 0x007ED728, 0x007ED730)]
            or {i for i in by_pos if 16 <= i < 40} != {16, 24, 32}
            or section.data[16:40] != read(0x007ED720, 24)):
        raise ValueError("unexpected MapGen land weights")
    runs = ((248, 264, 0x007ED7C0), (288, 304, 0x007ED7F0), (304, 320, 0x007ED800),
            (320, 328, 0x007ED818), (328, 344, 0x007ED844))
    if ({i for i in by_pos if 248 <= i < 344} != set(range(248, 329, 8))
            or any(section.data[i:j] != read(address, j - i) for i, j, address in runs)):
        raise ValueError("unexpected MapGen score and light constants")
    check_addends(obj, section, (16, 40, 48, 56, 72, 188, 200, 224, 240,
                                 248, 256, 264, 288, 304, 320, 328, 344, size))
    river = separate(obj, section, 240, MAPGEN_LITERALS[1], starts, read)
    # The Init-to-Startup pass may have already separated the region weight.
    if size == 344:
        angle = MAPGEN_LITERALS[0]
        weight = separate(obj, section, 200, (*angle[:4], "_mapgen_region_angle_literal"), starts, read)
    elif by_pos.get(344) != "_mapgen_region_angle_literal" or section.data[344:] != read(0x007ED6A8, 8):
        raise ValueError("missing MapRegion weight")

    road = road_weight(obj, section, starts, read, size == 352)
    data = bytearray()

    def append(begin, end):
        # Each group moves with its symbols. Preserve interior offsets.
        for symbol in symbols:
            if begin <= symbol.value < end:
                offset = len(data) + symbol.value - begin
                struct.pack_into("<I", obj.records[symbol.index], 8, offset)
        data.extend(section.data[begin:end])

    # Keep the spread floats and score pairs intact ahead of the geometry pair.
    append(188, 200)
    data.extend(bytes(-len(data) % 8))
    for begin, end in ((224, 240), (304, 320), (328, 344), (0, 16), (72, 188)):
        append(begin, end)
    data.extend(bytes(-len(data) % 8))
    if size == 344:
        data.extend(weight)
    else:
        append(344, 352)
    append(48, 56)
    append(40, 48)
    append(248, 264)
    data.extend(river)
    for begin, end in ((56, 72), (240, 248), (288, 304), (264, 288), (320, 328)):
        append(begin, end)
    # Keep the land triples 32 bytes apart, with the road weight between them.
    append(16, 40)
    data.extend(road)
    append(200, 224)
    if len(data) != 376 or not resize_readonly(obj, section, data, False):
        raise ValueError("cannot place MapGen literals")
    return obj.build() if size == 344 else vegetation(obj, read)


def rtti_record(obj, name):
    symbol = obj.externals.get(name)
    if symbol is None or symbol.section <= 0 or symbol.value or symbol.type:
        raise ValueError(f"missing ordinary RTTI definition {name}")
    section = obj.coff.sections[symbol.section - 1]
    definition = obj.section_definition(section)
    if (section.name != ".rdata$r" or not section.flags & SCN_LNK_COMDAT
            or obj.records[definition.index + 1][14] != COMDAT_ANY
            or obj.lines[section.number - 1]
            or {s.index for s in obj.coff.symbols if s.section == section.number}
            != {symbol.index, definition.index}):
        raise ValueError(f"unsupported RTTI COMDAT {name}")
    return section


def targets(obj, section, offsets):
    """Return the compiled pointer targets after validating their relocations."""
    if tuple(r.offset for r in section.relocs) != tuple(offsets):
        raise ValueError("unexpected RTTI pointer offsets")
    labels = [obj.coff.by_index[r.symbol] for r in section.relocs]
    if any(r.type != REL_DIR32 or section.data[r.offset:r.offset + 4] != bytes(4)
           or s.storage != CLASS_EXTERNAL for r, s in zip(section.relocs, labels)):
        raise ValueError("unexpected RTTI pointer relocation")
    return [s.name for s in labels]


def screen_base(progress, abstract, read):
    """Give ProgressScreenClass the private INoticeSource base that the CD array at 0x808160
    records (offset zero, attributes 9), sharing the earlier type record."""
    from coffgen import rename_symbols
    from native_rtti import descriptors

    old_type = "??_R0?AVProgressNotifier@@@8"
    old_base = "??_R1A@?0A@A@ProgressNotifier@@8"
    new_type = "??_R0?AVINoticeSource@@@8"
    new_base = "??_R1A@?0A@8INoticeSource@@8"
    screen = "??_R1A@?0A@A@ProgressScreenClass@@8"
    array = "??_R2ProgressScreenClass@@8"
    obj = Object(progress)
    earlier = Object(abstract)
    donor = descriptors(abstract, earlier.coff).get(new_type)
    prior = descriptors(progress, obj.coff).get(old_type)
    base = rtti_record(obj, old_base)
    parents = rtti_record(obj, array)
    if (new_type in obj.externals or new_base in obj.externals
            or donor is None or prior is None or donor.flags != prior.flags
            or donor.data != bytes(8) + b".?AVINoticeSource@@\0"
            or prior.data != bytes(8) + b".?AVProgressNotifier@@\0"
            or targets(obj, parents, (0, 4)) != [screen, old_base]
            or parents.data != bytes(9)
            or targets(obj, base, (0,)) != [old_type]
            or base.data != struct.pack("<6I", 0, 0, 0, 0xFFFFFFFF, 0, 0)
            or incoming(obj, old_type) != {(base.number, 0)}
            or incoming(obj, old_base) != {(parents.number, 1)}):
        raise ValueError("unexpected ProgressNotifier hierarchy")
    private = base.data[:20] + struct.pack("<I", 9)
    if (read(0x00808160, 9) != struct.pack("<IIB", 0x00808148, 0x00808130, 0)
            or read(0x00808148, 8) != struct.pack("<II", 0x00836E90, 1)
            or read(0x00808130, 24) != struct.pack("<I", 0x008177E8) + private[4:]
            or read(0x008177EC, len(donor.data) - 4) != donor.data[4:]):
        raise ValueError("unexpected CD progress hierarchy")
    for section, data in ((prior, donor.data), (base, private)):
        replace_section(obj, section, data, obj.relocations[section.number - 1])
    result, count = rename_symbols(obj.build(), {old_type: new_type, old_base: new_base}, retarget=False)
    if count != 2:
        raise ValueError("incomplete progress hierarchy")
    return result


def stage(objects, out, rows, read):
    members = [p for p in objects if p.name in MEMBERS]
    if tuple(p.name for p in members) != MEMBERS:
        return objects
    abstract, gen, particles, systems, progress, controls = members
    starts = {r["symbol"]: r["address"] for r in rows}
    try:
        panel = Object(controls.read_bytes())
        radar(panel, starts, read)
        particle(Object(particles.read_bytes()), Object(systems.read_bytes()), starts, read)
        result = {progress: screen_base(progress.read_bytes(), abstract.read_bytes(), read),
                  gen: mapgen(Object(gen.read_bytes()), starts, read)}
    except (KeyError, ValueError):
        return objects
    folder = out / "native-radar"
    folder.mkdir(parents=True, exist_ok=True)
    for path, data in result.items():
        (folder / path.name).write_bytes(data)
    return [folder / p.name if p in result else p for p in objects]
