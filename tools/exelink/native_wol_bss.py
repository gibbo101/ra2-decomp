# SPDX-License-Identifier: MIT
"""Verify WOnline storage against the code that addresses it before staging."""

from collections import defaultdict
import struct

from coff import CoffObject
from coffgen import REL_DIR32, SCN_LNK_COMDAT
from data_layout import normal_name


OLE = "?g_OLEInitializer@@3VOLEInitializer@@A"


def code_references(obj, pieces, start, code, slots):
    """Check each DIR32 operand against the corresponding retail instruction."""
    functions = {name: va for section, va, _, kind, name in pieces
                 if section == ".text" and kind == "project"}
    bases = defaultdict(set)
    for symbol in obj.symbols:
        if symbol.section > 0 and symbol.name in functions:
            bases[symbol.section].add(functions[symbol.name] - symbol.value)

    seen = set()
    for section in obj.sections:
        for rel in section.relocs:
            name = normal_name(obj.by_index[rel.symbol].name)
            if name not in slots:
                continue
            i = rel.offset
            if (not section.is_code or rel.type != REL_DIR32 or i + 4 > len(section.data)
                    or len(bases[section.number]) != 1):
                return None
            base, = bases[section.number]
            offset = base + i - start
            if not 0 <= offset <= len(code) - 4:
                return None
            addend, = struct.unpack_from("<I", section.data, i)
            operand, = struct.unpack_from("<I", code, offset)
            if ((operand - addend) & 0xffffffff) != slots[name][0]:
                return None
            seen.add(name)
    return seen


def order(raw, entries, pieces, retail):
    from native_bss import checked_reorder, common_symbols

    obj = CoffObject(raw)
    blocks = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(blocks) != 1 or blocks[0].flags != 0xC0400080 or len(entries) != 246:
        return None
    slots = {normal_name(n): (va, w) for va, w, n in entries}
    start, size, _, backed = retail.by_name[".data"]
    if (len(slots) != len(entries)
            or any(not start + backed <= va < va + w <= start + size for va, w in slots.values())
            or any(n.startswith("?DAT_") and not n.startswith(f"?DAT_{va:08X}@@")
                   for n, (va, _) in slots.items())):
        return None

    text, length, _, _ = retail.by_name[".text"]
    code = retail.fill(text, length)
    seen = code_references(obj, pieces, text, code, slots)
    if seen is None:
        return None
    # LINK allocates the four event statics separately. Their references
    # establish the addresses, and COFF COMMON declarations give the widths.
    commons = common_symbols(obj)
    if len(commons) != 4 or any(count != 1 or n not in seen or slots[n][1] != w
                                for (n, w), count in commons.items()):
        return None
    commons = {n for n, _ in commons}
    bindings = {n: slot for n, slot in slots.items() if n not in commons}
    ordered = sorted((va, w, n) for n, (va, w) in bindings.items())
    begin = ordered[0][0]
    end = ordered[-1][0] + ordered[-1][1]
    queue = bindings.get("?g_ChanListQueue@@3V?$ArrayList@I@@A")
    if (sum(w for _, w in bindings.values()) != 18380 or end > min(slots[n][0] for n in commons)
            or not queue or queue[1] != 12):
        return None

    # Only the initializer and nine unreferenced buffers are inferred.
    # The remaining int is read by MultiplayerTeam and written by Init.
    unused = bindings.keys() - seen
    external = [n for n in unused if n.startswith("?DAT_") and n.endswith("@@3HA")]
    if (len(external) != 1 or OLE not in unused or bindings[OLE][1] != 4
            or bindings[external[0]][1] != 4):
        return None
    if struct.pack("<I", bindings[external[0]][0]) not in code:
        return None
    buffers = unused - {OLE, *external}
    if len(buffers) != 9 or any(not n.startswith("?DAT_") or not n.endswith(("@@3PAEA", "@@3PADA"))
                                for n in buffers):
        return None
    # Each unreferenced allocation ends exactly where the next definition begins.
    starts = {va for va, _, _ in ordered}
    if any(va + w not in starts for va, w, n in ordered if n in unused):
        return None
    return checked_reorder(raw, bindings, (begin, end, len(blocks[0].data)), ())
