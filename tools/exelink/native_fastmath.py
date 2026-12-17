# SPDX-License-Identifier: MIT
"""Retain the unnamed initialized ranges adjoining the CD fast-math tables."""

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import SCN_CNT_INITIALIZED_DATA, SCN_LNK_COMDAT, section_alignment, set_alignment
from hybrid import Retail
from implib import DATA_RW4, _coff, _Names, _sym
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


def plain_data(obj):
    sections = [s for s in obj.sections if s.name == ".data" and s.data]
    if len(sections) != 1:
        return None
    section, = sections
    if (not section.flags & SCN_CNT_INITIALIZED_DATA
            or section.flags & SCN_LNK_COMDAT or section.relocs):
        return None
    return section


def storage_sections(obj):
    """VC6 puts the explicit zero array in .bss. Both ranges are file-backed in the CD."""
    blocks = {}
    for section in obj.sections:
        if not section.data or section.name == ".drectve" or section.name.startswith(".debug$"):
            continue
        if section.relocs or section.flags & SCN_LNK_COMDAT:
            return None
        labels = [s for s in obj.symbols if s.section == section.number and s.name != section.name]
        if len(labels) != 1:
            return None
        label, = labels
        if (label.storage != STORAGE_EXTERNAL or label.type or label.value or label.name in blocks
                or section.name not in (".data", ".bss")):
            return None
        blocks[label.name] = section.data
    if {name: len(data) for name, data in blocks.items()} != {
            "_DAT_0084E878": TABLE - BEGIN, "_DAT_008750C4": CODEC - TABLE_END}:
        return None
    return blocks


def data_object(name, payload):
    names = _Names()
    symbol = _sym(names, name, 0, 1, STORAGE_EXTERNAL)
    return _coff([(".data", DATA_RW4, payload, [])], [symbol], bytes(names.table))


def stage(objects, out):
    """Write two ordinary data contributions around an already ordered table object."""
    storage = [path for path in objects if path.name == "fastmathdata.obj"]
    if len(storage) != 1:
        return objects
    blocks = storage_sections(CoffObject(storage[0].read_bytes()))
    if blocks is None:
        return objects
    ordered = [path for path in objects if path != storage[0]]
    indexes = [i for i, path in enumerate(ordered) if path.name == "fastmathtab.obj"]
    if len(indexes) != 1 or not paths.RETAIL.is_file():
        return objects
    index, = indexes
    if index + 1 == len(ordered) or ordered[index + 1].name != "olsosdec.obj":
        return objects
    table_path, codec_path = ordered[index:index + 2]
    raw = table_path.read_bytes()
    table = CoffObject(raw)
    codec_raw = codec_path.read_bytes()
    codec = CoffObject(codec_raw)
    section, following = plain_data(table), plain_data(codec)
    if (section is None or following is None or len(following.data) != 210
            or section_alignment(codec_raw, following.number) != 4):
        return objects
    if any(s.data and not s.name.startswith(".debug$") and s != section for s in table.sections):
        return objects
    symbols = [s for s in table.symbols if s.section == section.number and s.name != ".data"]
    if (len(symbols) != len(TABLE_SYMBOLS) or {s.name: s.value for s in symbols} != TABLE_SYMBOLS
            or any(s.storage != STORAGE_EXTERNAL or s.type != 0 for s in symbols)):
        return objects
    if not any(s.name == "wCODECIndexTab" and s.section == following.number and s.value == 0
               for s in codec.symbols):
        return objects

    retail = Retail(paths.RETAIL)
    if (retail.fill(BEGIN, TABLE - BEGIN) != blocks["_DAT_0084E878"]
            or retail.fill(TABLE, TABLE_END - TABLE) != section.data
            or retail.fill(TABLE_END, CODEC - TABLE_END) != blocks["_DAT_008750C4"]
            or retail.fill(CODEC, len(following.data)) != following.data):
        return objects

    directory = out / "fastmath-storage"
    directory.mkdir(exist_ok=True)
    before, aligned, after = (directory / name for name in
                             ("prefix.obj", table_path.name, "suffix.obj"))
    before.write_bytes(data_object("_DAT_0084E878", blocks["_DAT_0084E878"]))
    # The original tables begin at 4 mod 16. Keep the compiled data, symbols
    # and debug records and lower only this contribution's alignment.
    aligned.write_bytes(set_alignment(raw, section.number, 4))
    after.write_bytes(data_object("_DAT_008750C4", blocks["_DAT_008750C4"]))
    return [*ordered[:index], before, aligned, after, *ordered[index + 1:]]
