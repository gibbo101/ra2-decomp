# SPDX-License-Identifier: MIT
"""Resolve shared shroud and fog literals in the reconstructed Cell draw code."""

import struct

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, REL_DIR32, SCN_LNK_COMDAT
from native_comdats import reorder
from place_reconstructed import Object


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


def order_cell_names(raw, starts, read_retail):
    """Place the private assembly string after the fog literal used by both draws."""
    obj = Object(raw)
    fog = "??_C@_07BIFH@FOG?4SHP?$AA@"
    shroud = "??_C@_0L@HLOI@SHROUD?4SHP?$AA@"
    args = "@CellClass@@QAEXABVPoint2D@@ABV?$TRect@H@@H@Z"
    draw = "?Draw_Shroud_Or_Fog_Shape" + args
    sites = (
        (draw, 0x0047F005, 0x0081CE10, fog, 1),
        ("?Draw_Fog_Shape" + args, 0x0047F25F, 0x0081CE10, fog, 2),
        (draw, 0x0047EFF2, 0x0081CE18, shroud, 2),
    )
    targets = []
    for func, site, target, name, suffix in sites:
        ref = verified_operand(obj, func, site, target, name, starts, read_retail, suffix_size=suffix)
        if ref is None:
            return raw
        section, index = ref
        targets.append(obj.relocations[section - 1][index][1])
    if targets[0] != targets[1]:
        return raw
    shared, private = (obj.coff.by_index[t] for t in (targets[0], targets[2]))
    if (shared.storage != CLASS_EXTERNAL or private.storage != CLASS_STATIC
            or shared.value or private.value or not 0 < shared.section < private.section):
        return raw
    first, last = (obj.coff.sections[t.section - 1] for t in (shared, private))
    if (first.name != ".data" or last.name != ".data" or first.data != b"FOG.SHP\0"
            or last.data != b"SHROUD.SHP\0" or not first.flags & SCN_LNK_COMDAT
            or last.flags & SCN_LNK_COMDAT or first.relocs or last.relocs
            or read_retail(0x0081CE10, 19) != first.data + last.data):
        return raw
    between = [s.number for s in obj.coff.sections[shared.section:private.section - 1]
               if s.name == ".data" and s.data]
    if not between:
        return raw
    return reorder(raw, obj.coff, [[private.section, *between]])


def stage(paths, out, rows, read_retail):
    if read_retail is None:
        return paths
    cells = [path for path in paths if path.name == "cell.obj"]
    if len(cells) != 1:
        return paths
    cell, = cells
    raw = cell.read_bytes()
    ordered = order_cell_names(raw, {r["symbol"]: r["address"] for r in rows}, read_retail)
    if ordered == raw:
        return paths
    output = out / "retail-cell-fog" / cell.name
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(ordered)
    return [output if path == cell else path for path in paths]
