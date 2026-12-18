# SPDX-License-Identifier: MIT
import struct
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, read_symbols, section_alignment, set_alignment
from implib import DATA_RW4, _coff, _Names, _sym
import native_fastmath as fastmath


class NativeFastMathTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        table = root / "fastmathtab.obj"
        codec = root / "olsosdec.obj"
        self.storage = root / "fastmathdata.obj"
        self.tail = root / "fastmathtail.obj"
        self.paths = [self.storage, table, self.tail, codec]
        self.prefix = b"\x01" + bytes(2059)
        self.suffix = bytes(2048)
        self.write_storage(self.prefix, self.suffix)
        self.out = root / "out"
        self.out.mkdir()
        retail = root / "retail.exe"
        retail.touch()
        self.table_data = bytes([0x3f]) * (fastmath.TABLE_END - fastmath.TABLE)
        codec_data = bytes([0x12]) * 210
        self.ranges = {
            fastmath.BEGIN: self.prefix,
            fastmath.TABLE: self.table_data,
            fastmath.TABLE_END: self.suffix,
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

    def write_storage(self, prefix, suffix, tail_section=".bss"):
        for path, name, section, data in ((self.storage, "_DAT_0084E878", ".data", prefix),
                                         (self.tail, "_DAT_008750C4", tail_section, suffix)):
            names = _Names()
            records = [_sym(names, section, 0, 1, CLASS_STATIC, 1), struct.pack("<I14x", len(data)),
                       _sym(names, name, 0, 1, CLASS_EXTERNAL)]
            flags = 0xC0300080 if section == ".bss" else DATA_RW4
            path.write_bytes(_coff([(section, flags, data, [])], records, bytes(names.table)))

    def fill(self, start, size):
        return self.ranges.get(start, b"")[:size]

    def test_retains_both_ranges_at_dword_alignment(self):
        first, table, last, codec = fastmath.stage(self.paths, self.out)
        self.assertEqual((first, codec), (self.storage, self.paths[-1]))
        self.assertCountEqual(table.parent.iterdir(), [table, last])
        self.assertEqual(CoffObject(self.tail.read_bytes()).sections[0].name, ".bss")
        for path, expected in zip((first, table, last),
                                  (self.prefix, self.table_data, self.suffix)):
            raw = path.read_bytes()
            section, = CoffObject(raw).sections
            self.assertEqual(section.name, ".data")
            self.assertEqual(section.data, expected)
            self.assertEqual(section_alignment(raw, section.number), 4)
        self.assertEqual(section_alignment(self.paths[1].read_bytes(), 1), 16)

        for path, name in ((first, "_DAT_0084E878"), (last, "_DAT_008750C4")):
            self.assertEqual([s.name for s in CoffObject(path.read_bytes()).symbols], [".data", name])

    def test_preserves_compiler_directives_and_tail_symbol_indices(self):
        names = _Names()
        directives = b"-defaultlib:LIBCMT "
        symbols = [_sym(names, "@comp.id", 42, -1, CLASS_STATIC),
                   _sym(names, ".bss", 0, 2, CLASS_STATIC, 1), struct.pack("<I14x", len(self.suffix)),
                   _sym(names, "_DAT_008750C4", 0, 2, CLASS_EXTERNAL)]
        raw = _coff([(".drectve", 0x100A00, directives, []), (".bss", 0xC0300080, self.suffix, [])],
                    symbols, bytes(names.table))
        self.tail.write_bytes(raw)
        _, _, tail, _ = fastmath.stage(self.paths, self.out)
        result = tail.read_bytes()
        self.assertEqual(CoffObject(result).sections[0].data, directives)
        self.assertEqual(CoffObject(result).sections[1].data, self.suffix)
        self.assertEqual(list(read_symbols(result)), [(i, ".data" if n == ".bss" else n, v, sec, cl, aux)
                                                       for i, n, v, sec, cl, aux in read_symbols(raw)])

    def test_zero_array_moves_from_the_bss_run_to_the_end_of_the_tables(self):
        prefix, table, tail, codec = self.paths
        first, aligned, last, following = fastmath.stage([prefix, table, codec, tail], self.out)
        self.assertEqual((first, following), (prefix, codec))
        self.assertEqual((aligned.name, last.name), (table.name, tail.name))
        self.assertEqual(CoffObject(last.read_bytes()).sections[0].data, self.suffix)

    def test_reject_missing_or_duplicate_inputs(self):
        for objects in (self.paths[1:], self.paths[:2] + self.paths[3:], self.paths + [self.storage],
                        self.paths + [self.tail]):
            self.assertEqual(fastmath.stage(objects, self.out), objects)
        self.assertEqual(list(self.out.iterdir()), [])

    def test_refuse_wrong_storage_class_or_wrong_prefix(self):
        self.write_storage(self.prefix, self.suffix, ".data")
        self.assertEqual(fastmath.stage(self.paths, self.out), self.paths)
        self.write_storage(bytes(len(self.prefix)), self.suffix)
        self.assertEqual(fastmath.stage(self.paths, self.out), self.paths)
        self.assertEqual(list(self.out.iterdir()), [])

    def test_stale_retail_data_leaves_the_object_list_unchanged(self):
        self.ranges[fastmath.TABLE_END] = struct.pack("<I", 2) + self.suffix[4:]
        self.assertEqual(fastmath.stage(self.paths, self.out), self.paths)
        self.assertEqual(list(self.out.iterdir()), [])

    def test_does_not_reorder_storage_or_rewrite_an_already_aligned_table(self):
        first, table, last, codec = self.paths
        unordered = [table, codec, first, last]
        self.assertEqual(fastmath.stage(unordered, self.out), unordered)
        table.write_bytes(set_alignment(table.read_bytes(), 1, 4))
        self.assertEqual(fastmath.stage(self.paths, self.out), self.paths)
        self.assertEqual(list(self.out.iterdir()), [])

    def test_the_codec_must_immediately_follow_the_tables(self):
        order = list(reversed(self.paths))
        self.assertEqual(fastmath.stage(order, self.out), order)
        self.assertEqual(list(self.out.iterdir()), [])


if __name__ == "__main__":
    unittest.main()
