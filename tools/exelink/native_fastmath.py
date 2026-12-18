# SPDX-License-Identifier: MIT
"""Verify and align the archived fast-math tables in their compiled data run."""

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import SCN_CNT_INITIALIZED_DATA, SCN_LNK_COMDAT, section_alignment, set_alignment
from hybrid import Retail
from place_reconstructed import Object
import paths


SCN_CNT_UNINITIALIZED_DATA = 0x80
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


def contribution(path, retail, start, end, labels, alignment, *, bss=False):
    """Require one contribution with all its symbols and bytes intact."""
    raw = path.read_bytes()
    obj = CoffObject(raw)
    live = [s for s in obj.sections if s.data and s.name != ".drectve" and not s.name.startswith(".debug$")]
    if len(live) != 1:
        return None
    section, = live
    if bss:
        if section.name != ".bss" or not section.flags & SCN_CNT_UNINITIALIZED_DATA or any(section.data):
            return None
    elif section.name != ".data" or not section.flags & SCN_CNT_INITIALIZED_DATA:
        return None
    if (section.flags & SCN_LNK_COMDAT or section.relocs
            or section_alignment(raw, section.number) != alignment
            or len(section.data) != end - start or section.data != retail.fill(start, end - start)):
        return None
    symbols = [s for s in obj.symbols if s.section == section.number and s.name != section.name]
    if (len(symbols) != len(labels) or {s.name: s.value for s in symbols} != labels
            or any(s.storage != STORAGE_EXTERNAL or s.type for s in symbols)):
        return None
    return raw, section


def file_backed_zeros(raw, section):
    """Keep the compiler's definition, symbol indices and directives when backing BSS."""
    obj = Object(raw)
    definition = obj.section_definition(section)
    header = obj.headers[section.number - 1]
    header[0] = b".data"
    header[9] = (header[9] & ~SCN_CNT_UNINITIALIZED_DATA) | SCN_CNT_INITIALIZED_DATA
    obj.records[definition.index][:8] = b".data".ljust(8, b"\0")
    return obj.build()


def stage(objects, out):
    """Keep the compiled prefix and supply the file-backed zeros after the tables."""
    names = [p.name for p in objects]
    run = ["fastmathdata.obj", "fastmathtab.obj", "olsosdec.obj"]
    if any(names.count(name) != 1 for name in (*run, "fastmathtail.obj")) or not paths.RETAIL.is_file():
        return objects
    after = objects[names.index("fastmathtail.obj")]
    result = [p for p in objects if p != after]
    index = next(i for i, p in enumerate(result) if p.name == run[0])
    if [p.name for p in result[index:index + 3]] != run:
        return objects
    before, table, codec = result[index:index + 3]
    retail = Retail(paths.RETAIL)
    zeros = contribution(after, retail, TABLE_END, CODEC, {"_DAT_008750C4": 0}, 4, bss=True)
    if not zeros or not contribution(before, retail, BEGIN, TABLE, {"_DAT_0084E878": 0}, 4):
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
    raw, tables = verified
    # MASM emits paragraph alignment. The five CD tables start at 4 mod 16.
    aligned = out / "fastmath-storage" / table.name
    aligned.parent.mkdir(exist_ok=True)
    aligned.write_bytes(set_alignment(raw, tables.number, 4))
    result[index + 1] = aligned
    # VC6 emits the zero array as BSS. The CD stores it in the file before wCODECIndexTab.
    tail = aligned.parent / after.name
    tail.write_bytes(file_backed_zeros(*zeros))
    result.insert(index + 2, tail)
    return result
