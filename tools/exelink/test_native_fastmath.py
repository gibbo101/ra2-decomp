# SPDX-License-Identifier: MIT
import struct
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

from coff import CoffObject
from coffgen import section_alignment, set_alignment
from implib import DATA_RW4, _coff, _Names, _sym
import native_fastmath as fastmath


class NativeFastMathTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        table = root / "fastmathtab.obj"
        codec = root / "olsosdec.obj"
        self.paths = [table, codec]
        self.out = root / "out"
        self.out.mkdir()
        retail = root / "retail.exe"
        retail.touch()
        self.table_data = bytes([0x3f]) * (fastmath.TABLE_END - fastmath.TABLE)
        codec_data = bytes([0x12]) * 210
        self.ranges = {
            fastmath.BEGIN: fastmath.PREFIX,
            fastmath.TABLE: self.table_data,
            fastmath.TABLE_END: fastmath.SUFFIX,
            fastmath.CODEC: codec_data,
        }
        names = _Names()
        symbols = [_sym(names, name, val, 1, 2) for name, val in fastmath.TABLE_SYMBOLS.items()]
        table.write_bytes(set_alignment(_coff([(".data", DATA_RW4, self.table_data, [])],
                                              symbols, bytes(names.table)), 1, 16))
        names = _Names()
        index_table = _sym(names, "wCODECIndexTab", 0, 1, 3)
        codec.write_bytes(_coff([(".data", DATA_RW4, codec_data, [])],
                               [index_table], bytes(names.table)))
        self.enterContext(patch.object(fastmath.paths, "RETAIL", retail))
        self.enterContext(patch.object(fastmath, "Retail",
                                     return_value=SimpleNamespace(fill=self.fill)))

    def fill(self, start, size):
        return self.ranges.get(start, b"")[:size]

    def test_retains_both_ranges_at_dword_alignment(self):
        first, table, last, codec = fastmath.stage(self.paths, self.out)
        self.assertEqual(codec, self.paths[1])
        for path, expected in zip((first, table, last),
                                  (fastmath.PREFIX, self.table_data, fastmath.SUFFIX)):
            raw = path.read_bytes()
            section, = CoffObject(raw).sections
            self.assertEqual(section.data, expected)
            self.assertEqual(section_alignment(raw, section.number), 4)
        self.assertEqual(section_alignment(self.paths[0].read_bytes(), 1), 16)

    def test_stale_retail_data_leaves_the_object_list_unchanged(self):
        self.ranges[fastmath.TABLE_END] = struct.pack("<I", 2) + fastmath.SUFFIX[4:]
        self.assertEqual(fastmath.stage(self.paths, self.out), self.paths)
        self.assertEqual(list(self.out.iterdir()), [])

    def test_the_codec_must_immediately_follow_the_tables(self):
        order = list(reversed(self.paths))
        self.assertEqual(fastmath.stage(order, self.out), order)
        self.assertEqual(list(self.out.iterdir()), [])


if __name__ == "__main__":
    unittest.main()
