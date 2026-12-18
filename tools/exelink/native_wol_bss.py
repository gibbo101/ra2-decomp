# SPDX-License-Identifier: MIT
"""Order the compiled WOL BSS slots that have known CD addresses."""

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, SCN_LNK_COMDAT
from data_layout import normal_name


BEGIN, END = 0xB73680, 0xB77EB0
OLE = "?g_OLEInitializer@@3VOLEInitializer@@A"


def event_commons(obj):
    return {s.name: s.value for s in obj.symbols if s.section == 0 and s.storage == CLASS_EXTERNAL and s.value}


# Gaps between the ordinary definitions in the CD. The four event
# handler statics are COMMONs and follow this block in the linked image.
GAPS = ((0xB73818, 0xB7381C), (0xB73A28, 0xB73AA8), (0xB73AC8, 0xB73ACC),
        (0xB73AD4, 0xB73AE0), (0xB73CF4, 0xB73DF8), (0xB7616C, 0xB7617C),
        (0xB77AC4, 0xB77AD0), (0xB77D78, 0xB77D80), (0xB77E24, 0xB77E26))


def order(raw, entries):
    from native_bss import reorder

    obj = CoffObject(raw)
    blocks = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(blocks) != 1 or blocks[0].flags != 0xC0400080 or len(entries) != 236:
        return raw
    commons = event_commons(obj)
    if (sorted((va, w) for va, w, n in entries if n in commons) !=
            [(0xB785C0, 64), (0xB78600, 1), (0xB78608, 8), (0xB78620, 512)]
            or {n: w for _, w, n in entries if n in commons} != commons):
        return raw
    bindings = {normal_name(n): (va, w) for va, w, n in entries if n not in commons}
    if (len(bindings) != 232 or sum(w for _, w in bindings.values()) != 17930
            or bindings.get("?DAT_00B73680@@3HA") != (BEGIN, 4)
            or bindings.get("?g_ChanListQueue@@3V?$ArrayList@I@@A") != (0xB76520, 12)
            or bindings.get("?DAT_00B77E18@@3HA") != (0xB77E18, 4)
            or bindings.get("?DAT_00B77E75@@3DA") != (0xB77E75, 2)
            or max(va + w for va, w in bindings.values()) != END - 4):
        return raw
    # The unreferenced OLE initializer occupies the slot after DAT_00B73A20.
    if OLE in bindings or any(obj.by_index[r.symbol].name == OLE for s in obj.sections for r in s.relocs):
        return raw
    bindings[OLE] = (0xB73A24, 4)
    return reorder(raw, bindings, (BEGIN, END, 18020), GAPS)
