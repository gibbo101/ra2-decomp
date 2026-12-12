# SPDX-License-Identifier: MIT
"""Order the compiled WOL BSS slots that have known CD addresses."""

from collections import defaultdict
import struct

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, SCN_LNK_COMDAT, section_alignment
from data_layout import normal_name


def order_run(slots, alignment):
    """Return (symbol, offset) pairs, retaining each whole slot and its alignment."""
    if len(slots) < 2:
        return []
    # Each slot connects its starting and ending residues modulo the section
    # alignment. The original order is a complete path. Walk the edges in CD
    # order and splice cycles on return to obtain the earliest feasible order.
    edges = defaultdict(list)
    for address, symbol, width in sorted(slots, key=lambda slot: slot[0], reverse=True):
        edges[symbol.value % alignment].append((symbol, width))
    offset = slots[0][1].value
    path = [(offset % alignment, None)]
    reverse = []
    while path:
        residue, incoming = path[-1]
        if edges[residue]:
            slot = edges[residue].pop()
            path.append(((residue + slot[1]) % alignment, slot))
        else:
            path.pop()
            if incoming is not None:
                reverse.append(incoming)
    positions = []
    for symbol, width in reversed(reverse):
        positions.append((symbol, offset))
        offset += width
    return positions


def order(raw, entries):
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(sections) != 1:
        return raw
    section, = sections
    alignment = section_alignment(raw, section.number)
    if not section.flags & 0x80 or section.relocs or alignment != 8:
        return raw
    symbols = sorted((s for s in obj.symbols if s.section == section.number), key=lambda s: s.value)
    defs = [s for s in symbols if s.name == ".bss"]
    if len(defs) != 1 or any(r.symbol == defs[0].index for sc in obj.sections for r in sc.relocs):
        return raw
    symbols.remove(defs[0])
    if not symbols or symbols[0].value or any(s.storage not in (CLASS_STATIC, CLASS_EXTERNAL)
                                              or s.type for s in symbols):
        return raw
    by_name = {normal_name(name): va for va, _, name in entries}
    # The regular WOL block follows the last WOLPersonaInformation2 global
    # and ends at the start of WorldDom. Detached statics are separate barriers.
    if (len(by_name) != len(entries) or len(set(by_name.values())) != len(entries)
            or by_name.get("?DAT_00B73680@@3HA") != 0x00B73680
            or by_name.get("?g_ChanListQueue@@3V?$ArrayList@I@@A") != 0x00B76520):
        return raw
    result = bytearray(raw)
    table, = struct.unpack_from("<I", raw, 8)
    run = []
    ends = [s.value for s in symbols[1:]] + [len(section.data)]
    for symbol, end in zip(symbols, ends):
        if end <= symbol.value:
            return raw
        va = by_name.get(normal_name(symbol.name), 0)
        if 0x00B73680 <= va < 0x00B77EB0:
            run.append((va, symbol, end - symbol.value))
        else:
            for member, offset in order_run(run, alignment):
                struct.pack_into("<I", result, table + 18 * member.index + 8, offset)
            run = []
    for member, offset in order_run(run, alignment):
        struct.pack_into("<I", result, table + 18 * member.index + 8, offset)
    return bytes(result)
