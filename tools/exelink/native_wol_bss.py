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


def wide_positions(slots):
    """Keep the wait, chat, channel and player runs at their CD distances from ChanListQueue."""
    # The locale dictionary follows the channel queue at offset 12800.
    # Preserve the detached timer and the entire guard through the OLE slot.
    origin = 0xB76520 - 12800
    fixed = {0xB78608: (1848, 8), 0xB78600: (13632, 1), 0xB76AF0: (13633, 3),
             0xB76AF4: (13636, 4), 0xB76188: (13640, 12), 0: (13652, 4)}
    widths = {0xB73684: 72, 0xB73BE8: 268, 0xB73E40: 4, 0xB73E44: 8192,
              0xB75E58: 260, 0xB76520: 12, 0xB766C0: 512, 0xB76E40: 2368,
              0xB77900: 12, 0xB77AD0: 512, 0xB785C0: 64, 0xB78620: 512}
    retained = {}
    pending = []
    end = 0
    for va in sorted(slots):
        offset, size = slots[va]
        if va < end or size <= 0 or size != widths.pop(va, size):
            return {}
        end = va + size
        if va in fixed:
            if (offset, size) != fixed.pop(va):
                return {}
        elif (0xB73680 <= va < 0xB766C0 and va != 0xB73BE8) or 0xB76AC0 <= va < 0xB77AD0:
            offset = va - origin
        elif (0xB766C0 <= va < 0xB76AC0 or 0xB77AD0 <= va < 0xB77EB0
              or va in (0xB73BE8, 0xB785C0, 0xB78620)):
            pending.append((va, size))
            continue
        else:
            return {}
        if offset in retained:
            return {}
        retained[offset] = va, size
    if widths or fixed or sum(size for _, size in slots.values()) != 18510:
        return {}

    # The guard splits the selection array's CD span. Place the larger
    # displaced buffers first and keep the smaller records in CD order.
    pending.sort(key=lambda item: -item[1] if item[1] > 8 else 0)
    result = {}
    cursor = 0
    for limit in [*sorted(retained), 18604]:
        if limit - cursor >= 8:
            cursor = fill_window(cursor, limit, pending, result)
        if not 0 <= limit - cursor <= 4:
            return {}
        if limit in retained:
            va, size = retained[limit]
            result[va] = limit
            cursor = limit + size
    return {} if pending else result


def fill_window(cursor, limit, pending, result):
    """Fit whole records without exceeding the next retained definition."""
    while cursor < limit:
        for i, (va, size) in enumerate(pending):
            alignment = min(8, size & -size)
            start = (cursor + alignment - 1) & -alignment
            if start + size <= limit:
                result[va] = start
                cursor = start + size
                pending.pop(i)
                break
        else:
            break
    return cursor


def wide_order(symbols, ends, entries):
    """Recognise the 18,604-byte layout with the timer at 1848 and the OLE slot at 13652."""
    if len(symbols) != 236 or len(entries) != 235 or ends[-1] != 18604:
        return []
    bindings = {normal_name(name): (va, size) for va, size, name in entries}
    # The OLE initializer has no CD binding. Its four-byte slot is immovable.
    bindings["?g_OLEInitializer@@3VOLEInitializer@@A"] = (0, 4)
    slots = {}
    members = {}
    for symbol, end in zip(symbols, ends):
        va, size = bindings.get(normal_name(symbol.name), (None, 0))
        if va is None or va in slots or not 0 < size <= end - symbol.value:
            return []
        slots[va] = symbol.value, size
        members[va] = symbol
    positions = wide_positions(slots)
    return [(members[va], offset) for va, offset in positions.items()]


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
    if len(section.data) == 18604:
        positions = wide_order(symbols, ends, entries)
        if positions:
            for member, offset in positions:
                struct.pack_into("<I", result, table + 18 * member.index + 8, offset)
            return bytes(result)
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
