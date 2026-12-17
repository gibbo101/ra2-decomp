# SPDX-License-Identifier: MIT
"""Retain the unnamed initialized ranges adjoining the CD fast-math tables."""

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


def plain_data(obj):
    sections = [s for s in obj.sections if s.name == ".data" and s.data]
    if len(sections) != 1:
        return None
    section, = sections
    if (not section.flags & SCN_CNT_INITIALIZED_DATA
            or section.flags & SCN_LNK_COMDAT or section.relocs):
        return None
    return section


def storage_bytes(path, name, size):
    """Require a single file-backed definition at the start of its contribution."""
    raw = path.read_bytes()
    obj = CoffObject(raw)
    section = plain_data(obj)
    if (section is None or len(section.data) != size or section_alignment(raw, section.number) != 4
            or any(s.data and s != section and s.name != ".drectve" and not s.name.startswith(".debug$")
                   for s in obj.sections)):
        return None
    labels = [s for s in obj.symbols if s.section == section.number and s.name != section.name]
    if len(labels) != 1:
        return None
    label, = labels
    if label.name != name or label.storage != STORAGE_EXTERNAL or label.value or label.type:
        return None
    return section.data


def stage(objects, out):
    """Link the two compiled storage objects on either side of the archive tables."""
    prefix = [path for path in objects if path.name == "fastmathdata.obj"]
    suffix = [path for path in objects if path.name == "fastmathtail.obj"]
    if len(prefix) != 1 or len(suffix) != 1:
        return objects
    before, after = prefix[0], suffix[0]
    leading = storage_bytes(before, "_DAT_0084E878", TABLE - BEGIN)
    trailing = storage_bytes(after, "_DAT_008750C4", CODEC - TABLE_END)
    if leading is None or trailing is None:
        return objects
    ordered = [path for path in objects if path not in (before, after)]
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
    if (retail.fill(BEGIN, TABLE - BEGIN) != leading
            or retail.fill(TABLE, TABLE_END - TABLE) != section.data
            or retail.fill(TABLE_END, CODEC - TABLE_END) != trailing
            or retail.fill(CODEC, len(following.data)) != following.data):
        return objects

    directory = out / "fastmath-storage"
    directory.mkdir(exist_ok=True)
    aligned = directory / table_path.name
    # The original tables begin at 4 mod 16. Keep the compiled data, symbols
    # and debug records and lower only this contribution's alignment.
    aligned.write_bytes(set_alignment(raw, section.number, 4))
    return [*ordered[:index], before, aligned, after, *ordered[index + 1:]]
