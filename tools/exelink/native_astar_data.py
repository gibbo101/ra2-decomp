# SPDX-License-Identifier: MIT
"""Restore the alignment between the archived AStar lookup tables."""

from collections import Counter
import struct

from coffgen import CLASS_STATIC, REL_DIR32, SCN_CNT_INITIALIZED_DATA, SCN_LNK_COMDAT
from hybrid import Retail
import paths
from place_reconstructed import Object


def align_tables(raw, read_retail):
    obj = Object(raw)
    group = [s for s in obj.coff.sections if s.name == ".data" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(group) != 1:
        return None
    section, = group
    if (len(section.data) != 100 or section.relocs or not section.flags & SCN_CNT_INITIALIZED_DATA
            or obj.lines[section.number - 1]):
        return None
    definition = obj.section_definition(section)
    records = {s.index: s for s in obj.coff.symbols
               if s.section == section.number and s.index != definition.index}
    expected = {
        "_?_costs@?1??Get_Movement_Cost@AStarClass@@AAENPAPAVCellClass@@0_NW4MoveType@@PAVFootClass@@@Z@4PAMA": 0,
        "_?_facing_costs@?1??Find_Path_Regular@AStarClass@@AAEPAUPathStruct@@ABVCell@@0PAVFootClass@@PAW4FacingType@@H_N@Z@4PAMA": 32,
        "_?_table@?1??Facing_Between@@YI?AW4FacingType@@ABVCell@@0@Z@4PAY02W42@A": 64,
    }
    if ({s.name: s.value for s in records.values()} != expected
            or any(s.type or s.storage != CLASS_STATIC or obj.extents[s.index] for s in records.values())):
        return None
    uses = Counter()
    for current in obj.coff.sections:
        for reloc in current.relocs:
            symbol = obj.coff.by_index[reloc.symbol]
            if symbol.section != section.number:
                continue
            if not current.is_code or reloc.type != REL_DIR32 or reloc.symbol not in records:
                return None
            # Both inline table references enter at its middle row.
            addend = 16 if symbol.value == 64 else 0
            if struct.unpack_from("<I", current.data, reloc.offset)[0] != addend:
                return None
            uses[symbol.value] += 1
    if uses != {0:1,32:1,64:2}:
        return None
    # The movement tables end at 0081874C in CD 1.001. Its direction table
    # begins four bytes later, and the original gap contains only zeros.
    expanded = section.data[:64] + bytes(4) + section.data[64:]
    if read_retail(0x0081870C, len(expanded)) != expanded:
        return None
    table, = [s for s in records.values() if s.value == 64]
    struct.pack_into("<I", obj.records[table.index], 8, 68)
    obj.data[section.number - 1] = expanded
    struct.pack_into("<I", obj.records[definition.index + 1], 0, len(expanded))
    return obj.build()


def stage(objects, out):
    candidates = [path for path in objects if path.name == "astar.obj"]
    if len(candidates) != 1 or not paths.RETAIL.is_file():
        return objects
    original, = candidates
    aligned = align_tables(original.read_bytes(), Retail(paths.RETAIL).fill)
    if aligned is None:
        return objects
    directory = out / "astar-writable"
    directory.mkdir(exist_ok=True)
    target = directory / original.name
    target.write_bytes(aligned)
    return [target if path == original else path for path in objects]
