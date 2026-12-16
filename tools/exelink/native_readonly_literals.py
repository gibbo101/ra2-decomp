# SPDX-License-Identifier: MIT
"""Restore shared and distinct literal storage selected by the retail link."""

import struct

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, COMDAT_ANY, REL_DIR32, SCN_LNK_COMDAT, section_alignment, truncate_section
from native_comdats import reorder
from native_sections import replace_section, section_symbols
from place_reconstructed import Object


ANIM_SCALE = "__real@4@3fef8000800080008000"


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


def trim_anim(raw, _starts, read_retail):
    """CodeView retains a fourth, unreferenced zero beyond the three retail constants."""
    name = "_?_min_stage@?1??Flaming_Guy_AI@AnimClass@@QAEXXZ@4HB"
    obj = CoffObject(raw)
    scalars = [s for s in obj.symbols if s.name == name]
    if len(scalars) != 1:
        return raw
    symbol, = scalars
    if (symbol.section <= 0 or symbol.storage != CLASS_STATIC or symbol.value != 28
            or any(r.symbol == symbol.index for sec in obj.sections for r in sec.relocs)):
        return raw
    section = obj.sections[symbol.section - 1]
    if (section.name != ".rdata" or section.flags != 0x40400040 or section.relocs
            or section.data != read_retail(0x007E3308, 28) + bytes(4)
            or any(other.index != symbol.index and other.section == symbol.section
                   and other.value >= symbol.value for other in obj.symbols)):
        return raw
    data = bytearray(raw)
    # Keep the unreferenced minimum stage as an absolute zero.
    struct.pack_into("<Ih", data, struct.unpack_from("<I", raw, 8)[0] + 18 * symbol.index + 8, 0, -1)
    return truncate_section(data, section.number, symbol.value)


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
                and len(s.data) == 20 and s.data == read_retail(0x007EFB58, 20) and not s.relocs]
    if len(geometry) != 1 or geometry[0].number >= section.number:
        return raw
    slots = [s.number for s in obj.coff.sections if s.name == ".rdata" and s.data
             and geometry[0].number <= s.number < section.number]
    return reorder(raw, obj.coff, [[section.number, *slots]])


def particle_scale(raw, starts, read_retail):
    """Keep the gas constant after the last fire literal, following the vtables."""
    obj = Object(raw)
    fire = "__real@8@3ff9a3d70a3d70a3d800"
    gas = "_?_level_scale@?1??Gas_Motion_AI@ParticleClass@@QAEXXZ@4NB"
    level = [s for s in obj.coff.symbols if s.name == gas]
    if len(level) != 1 or level[0].section <= 0 or level[0].value != 24 or level[0].storage != CLASS_STATIC:
        return raw
    symbol = level[0]
    source = obj.coff.sections[symbol.section - 1]
    if (source.name != ".rdata" or source.flags != 0x40400040 or source.relocs
            or source.data != read_retail(0x007EF900, 24) + read_retail(0x007EFB48, 8)
            or any(s.index != symbol.index and s.value >= 20 for s in section_symbols(obj, source).values())):
        return raw
    step = read_scalar(obj, fire, 8, 0x007EFB40, read_retail)
    if (not step or step[0].value or len(step[1].data) != 8 or section_alignment(raw, step[1].number) != 8
            or not step[1].flags & SCN_LNK_COMDAT or obj.lines[source.number - 1]):
        return raw
    for name, fn, site, target in (
            (fire, "?Fire_Behavior_AI@ParticleClass@@QAEXXZ", 0x0062CB5B, 0x007EFB40),
            (gas, "?Gas_Motion_AI@ParticleClass@@QAEXXZ", 0x0062D4D8, 0x007EFB48)):
        use = verified_operand(obj, fn, site, target, name, starts, read_retail)
        if not use or incoming(obj, name) != {use}:
            return raw
    # Keep the compiled double and its original symbol and relocation indices.
    definition = obj.section_definition(source)
    if any(r.symbol == definition.index for sec in obj.coff.sections for r in sec.relocs):
        return raw
    tail = obj.add_data_section(Object(raw), source)
    obj.data[tail - 1] = source.data[24:]
    struct.pack_into("<I", obj.records[-1], 0, len(obj.data[tail - 1]))
    struct.pack_into("<Ih", obj.records[symbol.index], 8, 0, tail)
    replace_section(obj, source, source.data[:20], [])
    result = obj.build()
    later = [s.number for s in obj.coff.sections[step[1].number:] if s.name == ".rdata" and s.data]
    return reorder(result, CoffObject(result), [[tail, *later]]) if later else result


def order_map_sizes(raw, _starts, read_retail):
    """Init_Map's four local size tables precede the angle and region constants."""
    obj = Object(raw)
    sections = [s for s in obj.coff.sections if s.name == ".rdata" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(sections) != 1:
        return raw
    section, = sections
    data = section.data
    if section.relocs or obj.lines[section.number - 1] or len(data) != 564 or section.flags != 0x40400040:
        return raw
    # The four-byte gap after the waterfall chance becomes the alignment
    # before the first double, following the four seven-element arrays.
    ordered = data[:20] + data[144:256] + data[20:144] + data[256:]
    if ordered != read_retail(0x007ED620, len(data)) or data == ordered:
        return raw
    records = section_symbols(obj, section)
    prefix = [s for s in records.values() if s.value < 256]
    names = {s.value: s.name for s in prefix}
    if len(names) != len(prefix) or set(names) != {0, 8, 16, 24, 32, 40, 48, 72, 80, 88, 120, 144, 172, 200, 228}:
        return raw
    for i, label in enumerate(("width_min", "width_max", "height_min", "height_max")):
        if not names.get(144 + i * 28, "").startswith("_?_" + label + "@?1??Init_Map@"):
            return raw
    for src in obj.coff.sections:
        for ref in src.relocs:
            sym = obj.coff.by_index[ref.symbol]
            if sym.section == section.number and sym.value < 256:
                if (ref.symbol not in records or not src.is_code or ref.type != REL_DIR32
                        or src.data[ref.offset:ref.offset + 4] != bytes(4)):
                    return raw
    for sym in records.values():
        if 20 <= sym.value < 256:
            delta = 112 if sym.value < 144 else -124
            struct.pack_into("<I", obj.records[sym.index], 8, sym.value + delta)
    obj.data[section.number - 1] = ordered
    return obj.build()


def order_ipx_modes(raw, _starts, read):
    """Keep the stream modes ahead of IPXProtocol in ipxaddr.obj."""
    from native_rules_data import literals

    obj = CoffObject(raw)
    protocol = [s for s in obj.symbols if s.name == "?IPXProtocol@@3HA"]
    if len(protocol) != 1 or protocol[0].section <= 0 or protocol[0].value:
        return raw
    first = protocol[0].section
    sec = obj.sections[first - 1]
    if (sec.name != ".data" or sec.flags != 0xC0300040 or sec.relocs
            or sec.data != struct.pack("<I", 1)):
        return raw

    strings = literals(raw)
    modes = [number for number, (_, _, _, text) in strings.items() if text in (b"wb\0", b"rb\0")]
    if len(modes) != 2 or modes[0] <= first or modes[1] != modes[0] + 1:
        return raw
    # Audio_File_Record and Audio_File_Open_Stream reference the two modes.
    # The first IPX constructor that tests the protocol reads the next word.
    block = b"".join(strings[i][3] + b"\0" for i in modes) + sec.data
    if (read(0x00828138, 12) != block or any(
            read(site, 4) != struct.pack("<I", target) for site, target in
            ((0x0053E511, 0x00828138), (0x0053E575, 0x0082813C), (0x0053ECFA, 0x00828140)))):
        return raw
    # Preserve the relative order of any intervening pooled strings.
    run = [s.number for s in obj.sections[first:modes[1]] if s.name == ".data" and s.data]
    if any(i not in strings for i in run):
        return raw
    return reorder(raw, obj, [run + [first]])


def stage(paths, out, rows, read_retail):
    if read_retail is None:
        return paths
    starts = {row["symbol"]: row["address"] for row in rows}
    paths = share_cell_fog(paths, out, starts, read_retail)
    handlers = {"anim.obj": trim_anim, "mapgen.obj": order_map_sizes,
                "particle.obj": particle_scale, "partsys.obj": place_smoke_decay,
                "ipxaddr.obj": order_ipx_modes, "bounce.obj": order_bounce}
    result = list(paths)
    for name, handler in handlers.items():
        sources = [i for i, p in enumerate(paths) if p.name == name]
        if len(sources) != 1:
            continue
        index = sources[0]
        raw = paths[index].read_bytes()
        ordered = handler(raw, starts, read_retail)
        if ordered != raw:
            target = out / "retail-literals" / name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(ordered)
            result[index] = target
    return result
