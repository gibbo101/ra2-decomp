# SPDX-License-Identifier: MIT
"""Place the WDT map-size priority table before the four size labels."""
from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, SCN_LNK_COMDAT, section_alignment
from hybrid import Retail
from native_comdats import reorder
import paths


TABLE = ("_?_table@?1??Get_Display_Priority@MapSizeGameOption@WorldDominationTour"
         "@@UAEHABV?$rc_ptr@VWDTTerritory@@@@@Z@4PAY03HA")
LABELS = (b"WDT:VeryLargeMap\0", b"WDT:LargeMap\0", b"WDT:MediumMap\0", b"WDT:SmallMap\0")


def order_table(raw, read_retail, previous=()):
    obj = CoffObject(raw)
    group = [s for s in obj.sections if s.name.startswith(".data") and s.data][:5]
    if len(group) != 5:
        return raw
    literals = []
    for section, label in zip(group, (*LABELS, None)):
        if (section.name != ".data" or section.relocs
                or section_alignment(raw, section.number) != 4):
            return raw
        symbols = [s for s in obj.symbols if s.section == section.number and s.name != ".data"]
        if len(symbols) != 1 or symbols[0].value:
            return raw
        symbol, = symbols
        if label is None:
            if (symbol.name != TABLE or symbol.storage != CLASS_STATIC
                    or section.flags & SCN_LNK_COMDAT or len(section.data) != 64):
                return raw
        else:
            if (symbol.storage != CLASS_EXTERNAL or not symbol.name.startswith("??_C@")
                    or not section.flags & SCN_LNK_COMDAT or section.data != label):
                return raw
            literals.append(symbol.name.encode("ascii") + b"\0")

    # All five contributions have DWORD alignment, so the following section
    # stays put. Compare the whole CD span, including inter-label padding.
    ordered = group[-1:] + group[:-1]
    actual = b"".join(s.data + bytes(-len(s.data) % 4) for s in ordered)
    if actual != read_retail(0x00848628, 0x008486AC - 0x00848628):
        return raw
    for path in previous:
        data = path.read_bytes()
        if any(name in data for name in literals):
            return raw
    return reorder(raw, obj, [[section.number for section in ordered]])


def stage(objects, out):
    matches = [path for path in objects if path.name == "wdtgameoptions.obj"]
    if len(matches) != 1 or not paths.RETAIL.is_file():
        return objects
    source, = matches
    raw = source.read_bytes()
    ordered = order_table(raw, Retail(paths.RETAIL).fill, objects[:objects.index(source)])
    if ordered == raw:
        return objects
    target = out / "retail-wdt-options" / source.name
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(ordered)
    return [target if path == source else path for path in objects]
