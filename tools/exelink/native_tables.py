# SPDX-License-Identifier: MIT
"""Keep local table labels and their relocations in the original object."""

from collections import Counter, defaultdict
import struct

from coffgen import CLASS_STATIC, REL_DIR32, SCN_CNT_INITIALIZED_DATA, SCN_LNK_COMDAT, section_alignment
from place_reconstructed import Object


def space_tables(raw, rows, read_retail, *, base, sizes, names, uses, alignment):
    """Verify three adjacent static tables and the zero word before the last one on CD."""
    first, second, last = sizes
    cut = first + second
    expected = dict(zip(names, (0, first, cut)))
    obj = Object(raw)
    group = [s for s in obj.coff.sections if s.name == ".data" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(group) != 1:
        return None
    section, = group
    if (len(section.data) != cut + last or section.relocs or not section.flags & SCN_CNT_INITIALIZED_DATA
            or section_alignment(raw, section.number) != alignment or obj.lines[section.number - 1]):
        return None
    definition = obj.section_definition(section)
    records = {s.index: s for s in obj.coff.symbols
               if s.section == section.number and s.index != definition.index}
    if (len(records) != 3 or {s.name: s.value for s in records.values()} != expected
            or any(s.type or s.storage != CLASS_STATIC or obj.extents[s.index] for s in records.values())):
        return None
    # Each DIR32 operand in the CD must independently confirm its table address.
    functions = defaultdict(list)
    for row in rows:
        symbol = obj.externals.get(row["symbol"])
        if symbol and symbol.section > 0:
            functions[symbol.section].append((symbol.value, symbol.value + row["size"], row["address"]))
    found = Counter()
    for current in obj.coff.sections:
        for reloc in current.relocs:
            symbol = obj.coff.by_index[reloc.symbol]
            if symbol.section != section.number:
                continue
            if not current.is_code or reloc.type != REL_DIR32 or reloc.symbol not in records:
                return None
            offset = reloc.offset
            sites = [va + offset - lo for lo, hi, va in functions[current.number]
                     if lo <= offset and offset + 4 <= hi]
            if len(sites) != 1 or offset + 4 > len(current.data):
                return None
            addend, = struct.unpack_from("<I", current.data, offset)
            target = base + symbol.value + (4 if symbol.value == cut else 0)
            if ((symbol.value, addend) not in uses
                    or read_retail(sites[0], 4) != struct.pack("<I", target + addend)):
                return None
            found[symbol.value, addend] += 1
    expanded = section.data[:cut] + bytes(4) + section.data[cut:]
    if found != uses or read_retail(base, len(expanded)) != expanded:
        return None
    table, = [s for s in records.values() if s.value == cut]
    struct.pack_into("<I", obj.records[table.index], 8, cut + 4)
    obj.data[section.number - 1] = expanded
    struct.pack_into("<I", obj.records[definition.index + 1], 0, len(expanded))
    return obj.build()
