# SPDX-License-Identifier: MIT
"""Verify literal references and place private strings imported with reconstructed code."""

import struct

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, REL_DIR32, SCN_LNK_COMDAT
from native_comdats import reorder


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


def order_imported_string(raw, obj, entry, following, owner, placement, read_retail):
    """Place an appended assembly string beside the pooled literal shared by both routines."""
    last = obj.coff.sections[-1]
    if last.name != ".data" or not last.data or last.relocs or last.flags & SCN_LNK_COMDAT:
        return raw
    slots = [(va, size, name) for sec, va, size, name, kind, source in placement["symbols"]
             if sec == ".data" and source == owner and kind == "string" and size > 0]
    private = [s for s in obj.coff.symbols if s.section == last.number and s.name != last.name]
    if len(private) != 1 or private[0].storage != CLASS_STATIC or private[0].value:
        return raw
    mapped = [(va, size) for va, size, name in slots if name == private[0].name]
    if len(mapped) != 1 or mapped[0][1] != len(last.data):
        return raw
    address, width = mapped[0]
    neighbours = [(va, name) for va, size, name in slots if va + size == address]
    if len(neighbours) != 1:
        return raw
    start, name = neighbours[0]
    shared = obj.externals.get(name)
    if (not shared or shared.value or not 0 < shared.section < last.number
            or sum(label == name for _, _, label in slots) != 1
            or any(va < address + width and va + size > start
                   for va, size, label in slots if label not in (name, private[0].name))):
        return raw
    first = obj.coff.sections[shared.section - 1]
    if (first.name != ".data" or first.relocs or not first.flags & SCN_LNK_COMDAT
            or start + len(first.data) != address
            or read_retail(start, address + width - start) != first.data + last.data):
        return raw

    # Require a single direct reference to each literal in the donor and
    # an independent reference to the pooled literal in its C++ neighbour.
    for row, symbol, target in ((entry, private[0], address), (entry, shared, start), (following, shared, start)):
        function = obj.externals.get(row["symbol"])
        if not function or function.section <= 0:
            return raw
        section = obj.coff.sections[function.section - 1]
        offsets = [r.offset for r in section.relocs if r.symbol == symbol.index
                   and function.value <= r.offset < function.value + row["size"]]
        if len(offsets) != 1:
            return raw
        offset, = offsets
        site = row["address"] + offset - function.value
        # A second address operand can start one opcode byte after this one.
        suffix = 1 if any(r.offset == offset + 5 for r in section.relocs) else 2
        if verified_operand(obj, row["symbol"], site, target, symbol.name,
                            {row["symbol"]: row["address"]}, read_retail, suffix_size=suffix) is None:
            return raw
    between = [s.number for s in obj.coff.sections[shared.section:-1] if s.name == ".data" and s.data]
    return reorder(raw, obj.coff, [[last.number, *between]]) if between else raw
