# SPDX-License-Identifier: MIT
"""Order the compiled WOL BSS slots that have known CD addresses."""

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, SCN_LNK_COMDAT
from data_layout import normal_name


BEGIN, END = 0xB73680, 0xB77EAC
OLE = "?g_OLEInitializer@@3VOLEInitializer@@A"


def event_commons(obj):
    return {s.name: s.value for s in obj.symbols if s.section == 0 and s.storage == CLASS_EXTERNAL and s.value}


def order(raw, entries):
    from native_bss import reorder

    obj = CoffObject(raw)
    blocks = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(blocks) != 1 or blocks[0].flags != 0xC0400080 or len(entries) != 246:
        return raw
    commons = event_commons(obj)
    if (sorted((va, w) for va, w, n in entries if n in commons) !=
            [(0xB785C0, 64), (0xB78600, 1), (0xB78608, 8), (0xB78620, 512)]
            or {n: w for _, w, n in entries if n in commons} != commons):
        return raw
    bindings = {normal_name(n): (va, w) for va, w, n in entries if n not in commons}
    if (len(bindings) != 242 or sum(w for _, w in bindings.values()) != 18377
            or bindings.get("?DAT_00B73680@@3HA") != (BEGIN, 4)
            or bindings.get("?g_ChanListQueue@@3V?$ArrayList@I@@A") != (0xB76520, 12)
            or bindings.get("?DAT_00B77E18@@3HA") != (0xB77E18, 4)
            or bindings.get("?DAT_00B77E75@@3DA") != (0xB77E75, 3)
            or max(va + w for va, w in bindings.values()) != END):
        return raw
    # The initializer and inferred storage have no known readers.
    inferred = {OLE: (0xB73A24, 4), "?DAT_00B73A28@@3PADA": (0xB73A28, 128),
                "?DAT_00B73CF4@@3PADA": (0xB73CF4, 260)}
    for va, width in ((0xB73818, 4), (0xB73AC8, 4), (0xB73AD4, 12), (0xB7616C, 16),
                      (0xB77AC4, 12), (0xB77D78, 8), (0xB77E24, 2)):
        inferred[f"?DAT_{va:08X}@@3PAEA"] = (va, width)
    if (not inferred.items() <= bindings.items()
            or any(obj.by_index[r.symbol].name in inferred for s in obj.sections for r in s.relocs)):
        return raw
    return reorder(raw, bindings, (BEGIN, END, 18468))
