# SPDX-License-Identifier: MIT
"""Order the compiled WOL BSS slots that have known CD addresses."""

import struct

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, SCN_LNK_COMDAT, section_alignment
from data_layout import normal_name


BEGIN, END = 0xB73680, 0xB77EB0
OLE = "?g_OLEInitializer@@3VOLEInitializer@@A"


def event_commons(obj):
    return {s.name: s.value for s in obj.symbols if s.section == 0 and s.storage == CLASS_EXTERNAL and s.value}


def has_complete_storage(raw):
    obj = CoffObject(raw)
    return (sorted(event_commons(obj).values()) == [1, 8, 64, 512]
            and any(s.name == ".bss" and len(s.data) == END - BEGIN for s in obj.sections))


def order_complete(raw, obj, entries, section, symbols, ends, definition):
    """Order only regular definitions. The event handlers own four COMMONs."""
    if (len(section.data) != 18028 or len(symbols) != 233 or len(entries) != 236
            or section.flags != 0xC0400080 or definition.value or definition.storage != CLASS_STATIC
            or struct.unpack_from("<I", raw, 20 + 40 * (section.number - 1) + 20)[0]):
        return raw
    commons = event_commons(obj)
    if sorted((va, size) for va, size, n in entries if n in commons) != [
            (0xB785C0, 64), (0xB78600, 1), (0xB78608, 8), (0xB78620, 512)]:
        return raw
    slots = {normal_name(s.name): s for s in symbols}
    bindings = {normal_name(n): (va, size) for va, size, n in entries if n not in commons}
    if (len(slots) != len(symbols) or slots.keys() != bindings.keys() | {OLE}
            or {n: size for _, size, n in entries if n in commons} != commons):
        return raw
    # The empty OLE initializer is unreferenced. Retain its complete
    # four-byte slot in the open interval immediately after DAT_00B73A20.
    bindings[OLE] = (0xB73A24, 4)
    if any(r.symbol == slots[OLE].index for sc in obj.sections for r in sc.relocs):
        return raw
    if any(not 0 < bindings[normal_name(s.name)][1] <= end - s.value for s, end in zip(symbols, ends)):
        return raw
    if (bindings.get("?DAT_00B77E18@@3HA") != (0xB77E18, 4) or
            bindings.get("?DAT_00B77E75@@3DA") != (0xB77E75, 3) or
            sum(w for v, w in bindings.values()) != 17931):
        return raw
    cursor = BEGIN
    for va, width in sorted(bindings.values()):
        if va < cursor or va + width > END:
            return raw
        cursor = va + width
    if min(bindings.values())[0] != BEGIN or cursor != END - 4:
        return raw
    table, = struct.unpack_from("<I", raw, 8)
    aux = table + 18 * (definition.index + 1)
    if raw[aux - 1] != 1 or struct.unpack_from("<IHH", raw, aux) != (len(section.data), 0, 0):
        return raw
    result = bytearray(raw)
    struct.pack_into("<I", result, 20 + 40 * (section.number - 1) + 16, END - BEGIN)
    struct.pack_into("<I", result, aux, END - BEGIN)
    for name, (va, _) in bindings.items():
        struct.pack_into("<I", result, table + 18 * slots[name].index + 8, va - BEGIN)
    return bytes(result)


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
    # and ends at the start of WorldDom. The event handlers use COMMON storage.
    if (len(by_name) != len(entries) or len(set(by_name.values())) != len(entries)
            or by_name.get("?DAT_00B73680@@3HA") != 0x00B73680
            or by_name.get("?g_ChanListQueue@@3V?$ArrayList@I@@A") != 0x00B76520):
        return raw
    ends = [s.value for s in symbols[1:]] + [len(section.data)]
    return order_complete(raw, obj, entries, section, symbols, ends, defs[0])
