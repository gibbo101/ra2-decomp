# SPDX-License-Identifier: MIT
"""Restore shared and distinct literal storage selected by the retail link."""

import struct

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, COMDAT_ANY, REL_DIR32, SCN_LNK_COMDAT, section_alignment
from native_comdats import reorder
from place_reconstructed import Object


ANIM_SCALE = "__real@4@3fef8000800080008000"
MAPGEN_LITERALS = (
    ("?Get_Angle_Score@MapRegionClass@@QAENABVCell@@0N@Z", 0x0058C7D2, 0x007ED6A8,
     "__real@8@4000a000000000000000", "_?_random_weight@?1??Get_Angle_Score@MapRegionClass@@QAENABVCell@@0N@Z@4NB"),
    ("?Seed_River@MapGeneratorClass@@QAE_NABVCell@@N_N@Z", 0x0059E375, 0x007ED778,
     "__real@8@3ffeb333333333333000", "_?_raise_chance@?1??Seed_River@MapGeneratorClass@@QAE_NABVCell@@N_N@Z@4NB"),
)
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


def place_cell_shroud(obj, paths, cell, private, shared, function, starts, read_retail):
    # The next writable CD literal belongs to the MASM shroud draw.
    name = "??_C@_0L@HLOI@SHROUD?4SHP?$AA@"
    donor = obj.coff.sections[private.section - 1]
    host = obj.coff.sections[shared.section - 1]
    if (donor.name not in (".data", ".rdata") or host.name != ".data" or donor.flags & SCN_LNK_COMDAT
            or not host.flags & SCN_LNK_COMDAT or donor.number == host.number
            or donor.data != b"FOG.SHP\0SHROUD.SHP\0" or host.data != donor.data[:8]
            or shared.value or private.value or donor.relocs or host.relocs
            or obj.lines[donor.number - 1] or obj.lines[host.number - 1]
            or read_retail(0x0081CE10, 19) != donor.data):
        return
    if donor.name == ".rdata" and not any(
            s.name == ".data" and len(s.data) == 1136 and s.data == read_retail(0x0081C900, 1136)
            for s in obj.coff.sections):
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
    # The draw routines already share the COMDAT. Keep the private label
    # there too so the old MASM section contributes no second FOG.SHP.
    for symbol in (private, shroud):
        struct.pack_into("<h", obj.records[symbol.index], 12, host.number)
    for section, data in ((host, donor.data), (donor, b"")):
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


def place_vein_probability(raw, starts, read_retail):
    """Keep the idle probability just after Vein's geometry pair."""
    obj = Object(raw)
    literal = "__real@8@3ff783126e978d4fe000"
    target = 0x007F6620
    entry = read_scalar(obj, literal, 8, target, read_retail)
    if entry is None:
        return raw
    symbol, section, _ = entry
    if (symbol.value or len(section.data) != 8 or not section.flags & SCN_LNK_COMDAT
            or section_alignment(raw, section.number) != 8
            or obj.records[obj.section_definition(section).index + 1][14] != COMDAT_ANY):
        return raw
    site = verified_operand(obj, "?AI@VeinholeMonsterClass@@UAEXXZ", 0x0074CF8B,
                            target, literal, starts, read_retail)
    if site is None or incoming(obj, literal) != {site}:
        return raw
    geometry = [s for s in obj.coff.sections if s.name == ".rdata" and not s.flags & SCN_LNK_COMDAT
                and len(s.data) == 16 and s.data == read_retail(0x007F6610, 16) and not s.relocs]
    if len(geometry) != 1:
        return raw
    slots = [s.number for s in obj.coff.sections if s.name == ".rdata" and s.data
             and geometry[0].number < s.number < section.number]
    return reorder(raw, obj.coff, [[section.number, *slots]]) if slots else raw


# Bounce and Anim both divide by 65535.0f. LINK selects the earlier Anim scale.
BOUNCE_INIT = "?Init@BounceClass@@QAEXABVCoord@@NNNN@Z"
BOUNCE_LITERALS = (
    (ANIM_SCALE, 4, 0x007E3560, "?Init@BounceClass@@QAEXABVCoord@@NNNABVVector3@@N@Z",
     (0x004398A9, 0x004398BA, 0x004398C8)),
    ("__real@8@4000a000000000000000", 8, 0x007E3D80, "?AI@BounceClass@@QAE?AW4BounceResultType@@XZ", (0x0043A08E,)),
    ("__real@8@3ffec90fdaa22168c000", 8, 0x007E3D88, BOUNCE_INIT, (0x00439736,)),
    ("__real@8@4000c000000000000000", 8, 0x007E3D90, BOUNCE_INIT, (0x004396E3,)),
)


def order_bounce(raw, starts, read_retail):
    """Order the four compiler literals by their targets in Init and AI."""
    obj = Object(raw)
    slots = []
    for name, width, address, function, uses in BOUNCE_LITERALS:
        entry = read_scalar(obj, name, width, address, read_retail)
        if entry is None:
            return raw
        symbol, section, _ = entry
        if (symbol.value or len(section.data) != width or not section.flags & SCN_LNK_COMDAT
                or section_alignment(raw, section.number) != width or obj.lines[section.number - 1]):
            return raw
        try:
            definition = obj.section_definition(section)
        except ValueError:
            return raw
        if obj.records[definition.index + 1][14] != COMDAT_ANY:
            return raw
        sites = {verified_operand(obj, function, a, address, name, starts, read_retail) for a in uses}
        if None in sites or len(sites) != len(uses) or incoming(obj, name) != sites:
            return raw
        slots.append(section.number)
    scale, threshold, pitch, speed = slots
    if not pitch < speed < scale < threshold:
        return raw
    return reorder(raw, obj.coff, [slots])


def stage(paths, out, rows, read_retail):
    if read_retail is None:
        return paths
    starts = {row["symbol"]: row["address"] for row in rows}
    vein = [p for p in paths if p.name == "vein.obj"]
    if len(vein) == 1:
        source, = vein
        original = source.read_bytes()
        placed = place_vein_probability(original, starts, read_retail)
        if placed != original:
            target = out / "retail-readonly-literals" / source.name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(placed)
            paths = [target if p == source else p for p in paths]
    paths = share_cell_fog(paths, out, starts, read_retail)
    bounce = [p for p in paths if p.name == "bounce.obj"]
    if len(bounce) == 1:
        source, = bounce
        raw = source.read_bytes()
        ordered = order_bounce(raw, starts, read_retail)
        if ordered != raw:
            target = out / "bounce-literals" / source.name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(ordered)
            paths = [target if p == source else p for p in paths]
    return paths
