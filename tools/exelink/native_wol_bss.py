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


# Keep the final WOL records together through the WorldDom boundary.
# The channel queue remains at +12800. The displaced tail starts after
# the packed player records in both compiler layouts.
TAIL = 0xB77E0C
TAIL_OFFSET = 18412
WIDE_SIZE = TAIL_OFFSET + (0xB77EB0 - TAIL)


def wide_positions(slots, extent):
    """Keep the wait, chat, channel and player runs at their CD distances from ChanListQueue."""
    # Identify the detached OnPublicGameOptions timer and byte guard,
    # the adjacent records and the unbound OLE initializer before moving them.
    origin = 0xB76520 - 12800
    if extent == 18596:
        timer, guard = 1552, 13624
    elif extent == 18604:
        timer, guard = 1848, 13632
    else:
        return {}
    anchors = {0xB78608: (timer, 8), 0xB78600: (guard, 1), 0xB76AF0: (guard + 1, 3),
               0xB76AF4: (guard + 4, 4), 0xB76188: (guard + 8, 12), 0: (guard + 20, 4)}
    widths = {0xB73684: 72, 0xB73BE8: 268, 0xB73E40: 4, 0xB73E44: 8192,
              0xB75E58: 260, 0xB76520: 12, 0xB766C0: 512, 0xB76E40: 2368,
              0xB77900: 12, 0xB77AD0: 512, 0xB77CD8: 8, 0xB77D70: 4, 0xB77D74: 4,
              0xB77D80: 56, 0xB77E00: 4, 0xB77E04: 4, 0xB77E08: 4, TAIL: 4,
              0xB77EA8: 4, 0xB785C0: 64, 0xB78620: 512}
    retained = {}
    pending = []
    end = 0
    for va in sorted(slots):
        offset, size = slots[va]
        if va < end or size <= 0 or size != widths.pop(va, size):
            return {}
        end = va + size
        if va in anchors and (offset, size) != anchors.pop(va):
            return {}
        # Keep the two words after the packed ladder dictionary and the
        # existing LEPTONS_PER_PIXEL slot in the gap before MessageOfTheDay.
        if va in (0xB77D70, 0xB77D74):
            offset = 18400 + (va - 0xB77D70)
        elif va == 0xB77CD8:
            offset = 0xB73AD8 - origin
        elif TAIL <= va < 0xB77EB0:
            offset = TAIL_OFFSET + va - TAIL
        elif 0xB73680 <= va < 0xB77AD0 and va != 0xB73BE8:
            offset = va - origin
        elif 0xB77AD0 <= va < TAIL or va in (0, 0xB73BE8, 0xB785C0, 0xB78600, 0xB78608, 0xB78620):
            pending.append((va, size))
            continue
        else:
            return {}
        if offset in retained:
            return {}
        retained[offset] = va, size
    if widths or anchors or sum(size for _, size in slots.values()) != 18510:
        return {}

    # The 512-byte error and key buffers fit before the wait globals
    # and in the temporary channel span. Keep small records in CD order.
    # The three checksums are written and consumed together.
    pending = [(va, 12 if va == 0xB77E00 else size) for va, size in pending
               if va not in (0xB77E04, 0xB77E08)]
    pending.sort(key=lambda item: -item[1] if item[1] > 4 else 0)
    result = {}
    gaps = []
    cursor = 0
    for limit in [*sorted(retained), WIDE_SIZE]:
        if limit - cursor > 4:
            cursor = fill_window(cursor, limit, pending, result)
        if not 0 <= limit - cursor <= 4:
            return {}
        if cursor < limit:
            gaps.append((cursor, limit))
        if limit in retained:
            va, size = retained[limit]
            result[va] = limit
            cursor = limit + size
    # Only the remaining small definitions need inter-record alignment space.
    for start, limit in reversed(gaps):
        fill_window(start, limit, pending, result)
    if pending:
        return {}
    for delta in (4, 8):
        result[0xB77E00 + delta] = result[0xB77E00] + delta
    if result[0xB77D80] + 56 != result[0xB77D70]:
        return {}
    return result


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
    """Recognise the two WOL layouts with 235 known bindings and one OLE initializer."""
    if len(symbols) != 236 or len(entries) != 235:
        return []
    bindings = {normal_name(name): (va, size) for va, size, name in entries}
    # The OLE initializer has no CD binding. Account for its full slot.
    bindings["?g_OLEInitializer@@3VOLEInitializer@@A"] = (0, 4)
    slots = {}
    members = {}
    for symbol, end in zip(symbols, ends):
        va, size = bindings.get(normal_name(symbol.name), (None, 0))
        if va is None or va in slots or not 0 < size <= end - symbol.value:
            return []
        slots[va] = symbol.value, size
        members[va] = symbol
    positions = wide_positions(slots, ends[-1])
    return [(members[va], offset) for va, offset in positions.items()]



# The kick buffer, guard, timer and key buffer sit between the final CRT
# contribution and the first COMMON. Their CD offsets follow from VC6
# alignment, including the gap after the byte guard. Keep local symbols
# local and retain all four original relocation targets.
LATE = (
    (0xB785C0, 64, "?_kickmessage@@3PADA"),
    (0xB78600, 1, "_?$S373@?1??OnPublicGameOptions@CChatEventSink@@UAGJJPAUChannel@@PAUUser@@PBD@Z@4EA"),
    (0xB78608, 8, "_?timer@?1??OnPublicGameOptions@CChatEventSink@@UAGJJPAUChannel@@PAUUser@@PBD@Z@4V?$BasicTimerClass@VSystemTimerClass@@@@A"),
    (0xB78620, 512, "_?keys@?4??OnUserList@CChatEventSink@@UAGJJPAUChannel@@PAUUser@@@Z@4PADA"),
)
BEGIN, END = 0xB73680, 0xB77EB0
OLE = "?g_OLEInitializer@@3VOLEInitializer@@A"


def order_complete(raw, entries, section, symbols, ends, definition):
    """Emit the four detached slots after CRT storage and before COMMONs."""
    from place_reconstructed import Object

    if (len(section.data) not in (18604, 18612) or len(symbols) != 237 or len(entries) != 236
            or section.flags != 0xC0400080 or definition.value or definition.storage != CLASS_STATIC
            or struct.unpack_from("<I", raw, 20 + 40 * (section.number - 1) + 20)[0]):
        return raw
    obj = Object(raw)
    if any(s.name.startswith(".bss$y") for s in obj.coff.sections):
        return raw
    slots = {normal_name(s.name): s for s in symbols}
    bindings = {normal_name(n): (va, size) for va, size, n in entries}
    if (len(slots) != len(symbols) or slots.keys() != bindings.keys() | {OLE}
            or any(bindings.get(n) != (va, size) for va, size, n in LATE)):
        return raw
    # The empty OLE initializer is unreferenced. Retain its complete
    # four-byte slot in the open interval immediately after DAT_00B73A20.
    bindings[OLE] = (0xB73A24, 4)
    # Placement can include the alignment gap before the WDT dictionary
    # in the extent of the preceding 32-bit SNMP function pointer.
    query = "?SnmpExtensionQueryPtr@@3P6GHEPAUSnmpVarBindList@@PAJ1@ZA"
    teams = "?g_WDTTeams@@3V?$Dictionary@VWstring@@H@@A"
    if bindings.get(query) == (0xB76678, 8) and bindings.get(teams) == (0xB76680, 56):
        bindings[query] = (0xB76678, 4)
    if any(r.symbol == slots[OLE].index for sc in obj.coff.sections for r in sc.relocs):
        return raw
    if any(not 0 < bindings[normal_name(s.name)][1] <= end - s.value for s, end in zip(symbols, ends)):
        return raw
    if (bindings.get("?DAT_00B77E18@@3HA") != (0xB77E18, 4) or
            bindings.get("?DAT_00B77E75@@3DA") != (0xB77E75, 3) or
            sum(w for v, w in bindings.values()) != 18515):
        return raw
    for va, width, name in LATE:
        del bindings[name]
    cursor = BEGIN
    for va, width in sorted(bindings.values()):
        if va < cursor or va + width > END:
            return raw
        cursor = va + width
    if min(bindings.values())[0] != BEGIN or cursor != END - 4:
        return raw
    if obj.records[definition.index][17] != 1:
        return raw
    aux = obj.records[definition.index + 1]
    if struct.unpack_from("<IHH", aux) != (len(section.data), 0, 0):
        return raw
    struct.pack_into("<I", aux, 0, END - BEGIN)
    obj.data[section.number - 1] = bytes(END - BEGIN)
    for name, (va, _) in bindings.items():
        struct.pack_into("<I", obj.records[slots[name].index], 8, va - BEGIN)
    cursor = 0xB785B0
    for i, (va, width, name) in enumerate(LATE):
        align = 32 if width > 16 else 8 if width > 4 else 4
        if (cursor + align - 1) & -align != va:
            return raw
        cursor = va + width
        label = f".bss$y{i}"
        hdr = obj.headers[section.number - 1].copy()
        hdr[0] = label.encode()
        hdr[9] = 0xC0000080 | align.bit_length() << 20
        obj.headers.append(hdr)
        obj.data.append(bytes(width))
        obj.relocations.append([])
        obj.lines.append([])
        index = len(obj.headers)
        obj.add_symbol(label, 0, index, 0, CLASS_STATIC, (struct.pack("<I14x", width),))
        struct.pack_into("<Ih", obj.records[slots[name].index], 8, 0, index)
    return obj.build() if cursor == 0xB78820 else raw


def has_late_storage(raw):
    """Only the four separate, aligned BSS subsections allow compacting the CPU block."""
    sections = [s for s in CoffObject(raw).sections if s.name.startswith(".bss$y")]
    return [(s.name, len(s.data), section_alignment(raw, s.number)) for s in sections] == [
        (".bss$y0", 64, 32), (".bss$y1", 1, 4), (".bss$y2", 8, 8), (".bss$y3", 512, 32)]


def order(raw, entries, *, combined=False):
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
    if combined:
        return order_complete(raw, entries, section, symbols, ends, defs[0])
    if len(section.data) in (18596, 18604):
        # The empty OLE initializer has no CD address. Only repack its slot
        # when its constructor and destructor take no address of the object.
        ole = next((s for s in symbols if s.name == "?g_OLEInitializer@@3VOLEInitializer@@A"), None)
        if ole and any(r.symbol == ole.index for sc in obj.sections for r in sc.relocs):
            return raw
        positions = wide_order(symbols, ends, entries)
        if positions:
            # Drop only unused inter-record space. LINK reads the section
            # size and the COFF auxiliary record must describe the same span.
            header = 20 + 40 * (section.number - 1)
            auxiliary = table + 18 * (defs[0].index + 1)
            if (section.flags != 0xC0400080 or defs[0].storage != CLASS_STATIC
                    or defs[0].value or struct.unpack_from("<I", raw, header + 20)[0]
                    or raw[auxiliary - 1] != 1
                    or struct.unpack_from("<IHH", raw, auxiliary) != (len(section.data), 0, 0)):
                return raw
            struct.pack_into("<I", result, header + 16, WIDE_SIZE)
            struct.pack_into("<I", result, auxiliary, WIDE_SIZE)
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
