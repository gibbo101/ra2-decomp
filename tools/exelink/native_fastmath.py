# SPDX-License-Identifier: MIT
"""Retain the unnamed initialized ranges adjoining the CD fast-math tables."""

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import SCN_CNT_INITIALIZED_DATA, SCN_LNK_COMDAT, section_alignment, set_alignment
from hybrid import Retail
from implib import DATA_RW4, _coff
import paths


BEGIN = 0x0084E878
TABLE = 0x0084F084
TABLE_END = 0x008750C4
CODEC = 0x008758C4

# The same two ranges bracket the tables in base RA2 1.001. Their original
# declarations are unknown. Neither interval has a verified runtime reference.
PREFIX = b"\x01" + bytes(2059)
SUFFIX = bytes(2048)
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


def stage(objects, out):
    """Write two ordinary data contributions around an already ordered table object."""
    indexes = [i for i, path in enumerate(objects) if path.name == "fastmathtab.obj"]
    if len(indexes) != 1 or not paths.RETAIL.is_file():
        return objects
    index, = indexes
    if index + 1 == len(objects) or objects[index + 1].name != "olsosdec.obj":
        return objects
    table_path, codec_path = objects[index:index + 2]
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
    if (retail.fill(BEGIN, TABLE - BEGIN) != PREFIX
            or retail.fill(TABLE, TABLE_END - TABLE) != section.data
            or retail.fill(TABLE_END, CODEC - TABLE_END) != SUFFIX
            or retail.fill(CODEC, len(following.data)) != following.data):
        return objects

    directory = out / "fastmath-storage"
    directory.mkdir(exist_ok=True)
    before, aligned, after = (directory / name for name in
                             ("prefix.obj", table_path.name, "suffix.obj"))
    before.write_bytes(_coff([(".data", DATA_RW4, PREFIX, [])], []))
    # The original tables begin at 4 mod 16. Keep the compiled data, symbols
    # and debug records and lower only this contribution's alignment.
    aligned.write_bytes(set_alignment(raw, section.number, 4))
    after.write_bytes(_coff([(".data", DATA_RW4, SUFFIX, [])], []))
    return [*objects[:index], before, aligned, after, *objects[index + 1:]]
