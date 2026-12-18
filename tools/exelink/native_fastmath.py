# SPDX-License-Identifier: MIT
"""Verify and align the archived fast-math tables in their compiled data run."""

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import SCN_CNT_INITIALIZED_DATA, SCN_LNK_COMDAT, section_alignment, set_alignment
from hybrid import Retail
import paths


BEGIN = 0x0084E878
TABLE = 0x0084F084
TABLE_END = 0x008750C4
CODEC = 0x008758C4

TABLE_SYMBOLS = {
    "_sin_tab": 0,
    "_asin_tab": 40976,
    "_tan_tab": 57376,
    "_atan_tab": 73776,
    "_sqrt_tab": 90168,
}


def contribution(path, retail, start, end, labels, alignment):
    """Require one initialized contribution with all its symbols and bytes intact."""
    raw = path.read_bytes()
    obj = CoffObject(raw)
    live = [s for s in obj.sections if s.data and s.name != ".drectve" and not s.name.startswith(".debug$")]
    if len(live) != 1:
        return None
    section, = live
    if (section.name != ".data" or not section.flags & SCN_CNT_INITIALIZED_DATA
            or section.flags & SCN_LNK_COMDAT or section.relocs
            or section_alignment(raw, section.number) != alignment
            or len(section.data) != end - start or section.data != retail.fill(start, end - start)):
        return None
    symbols = [s for s in obj.symbols if s.section == section.number and s.name != ".data"]
    if (len(symbols) != len(labels) or {s.name: s.value for s in symbols} != labels
            or any(s.storage != STORAGE_EXTERNAL or s.type for s in symbols)):
        return None
    return raw, section.number


def stage(objects, out):
    """The normal writable-object order places all three inputs before the codec."""
    names = [p.name for p in objects]
    run = ["fastmathdata.obj", "fastmathtab.obj", "fastmathtail.obj", "olsosdec.obj"]
    if any(names.count(name) != 1 for name in run) or not paths.RETAIL.is_file():
        return objects
    index = names.index(run[0])
    if names[index:index + len(run)] != run:
        return objects
    before, table, after, codec = objects[index:index + len(run)]
    retail = Retail(paths.RETAIL)
    if (not contribution(before, retail, BEGIN, TABLE, {"_DAT_0084E878": 0}, 4)
            or not contribution(after, retail, TABLE_END, CODEC, {"_DAT_008750C4": 0}, 4)):
        return objects
    raw = codec.read_bytes()
    obj = CoffObject(raw)
    data = [s for s in obj.sections if s.name == ".data" and s.data]
    if len(data) != 1:
        return objects
    section, = data
    if (not section.flags & SCN_CNT_INITIALIZED_DATA or section.flags & SCN_LNK_COMDAT
            or section.relocs or section_alignment(raw, section.number) != 4
            or len(section.data) != 210 or section.data != retail.fill(CODEC, 210)
            or not any(s.name == "wCODECIndexTab" and s.section == section.number and s.value == 0
                       for s in obj.symbols)):
        return objects

    verified = contribution(table, retail, TABLE, TABLE_END, TABLE_SYMBOLS, 16)
    if not verified:
        return objects
    raw, number = verified
    # MASM emits paragraph alignment. The five CD tables start at 4 mod 16.
    aligned = out / "fastmath-storage" / table.name
    aligned.parent.mkdir(exist_ok=True)
    aligned.write_bytes(set_alignment(raw, number, 4))
    result = list(objects)
    result[index + 1] = aligned
    return result
