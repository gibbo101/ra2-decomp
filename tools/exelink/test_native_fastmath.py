# SPDX-License-Identifier: MIT
import struct
import tempfile
import unittest
from pathlib import Path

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
        # Deliberately different addresses and table sizes from the CD.
        begin = 0x00100008
        tables = begin + len(self.prefix)
        self.table_data = bytes([0x3f]) * 128
        tail = tables + len(self.table_data)
        codec_start = tail + len(self.suffix)
        codec_data = bytes([0x12]) * 210
        self.ranges = {begin: self.prefix, tables: self.table_data, tail: self.suffix, codec_start: codec_data}
        offsets = {"_sin_tab": 0, "_asin_tab": 16, "_tan_tab": 48, "_atan_tab": 64, "_sqrt_tab": 88}
        ends = list(offsets.values())[1:] + [len(self.table_data)]
        self.rows = [
            [".data", begin, len(self.prefix), "_DAT_00100008", "global", self.storage.name],
            *[[".data", tables + start, end - start, name, "global", table.name]
              for (name, start), end in zip(offsets.items(), ends)],
            [".data", tail, len(self.suffix), "_DAT_00100894", "bss", self.tail.name],
            [".data", codec_start, 32, "wCODECIndexTab", "global", codec.name],
            [".data", codec_start + 32, 178, "wCODECStepTab", "global", codec.name],
        ]
        names = _Names()
        symbols = [_sym(names, name, val, 1, CLASS_EXTERNAL) for name, val in offsets.items()]
        table.write_bytes(set_alignment(_coff([(".data", DATA_RW4, self.table_data, [])],
                                              symbols, bytes(names.table)), 1, 16))
        names = _Names()
        index_table = _sym(names, "wCODECIndexTab", 0, 1, CLASS_STATIC)
        step_table = _sym(names, "wCODECStepTab", 32, 1, CLASS_STATIC)
        codec.write_bytes(_coff([(".data", DATA_RW4, codec_data, [])],
                                [index_table, step_table], bytes(names.table)))

    def stage(self, objects):
        return fastmath.stage(objects, self.out, {"symbols": self.rows[::-1]}, self.fill)

    def write_storage(self, prefix, suffix, tail_section=".bss"):
        for path, name, section, data in ((self.storage, "_DAT_00100008", ".data", prefix),
                                         (self.tail, "_DAT_00100894", tail_section, suffix)):
            names = _Names()
            records = [_sym(names, section, 0, 1, CLASS_STATIC, 1), struct.pack("<I14x", len(data)),
                       _sym(names, name, 0, 1, CLASS_EXTERNAL)]
            flags = 0xC0300080 if section == ".bss" else DATA_RW4
            path.write_bytes(_coff([(section, flags, data, [])], records, bytes(names.table)))

    def fill(self, start, size):
        return self.ranges.get(start, b"")[:size]

    def test_retains_both_ranges_at_dword_alignment(self):
        first, table, last, codec = self.stage(self.paths)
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

        for path, name in ((first, "_DAT_00100008"), (last, "_DAT_00100894")):
            self.assertEqual([s.name for s in CoffObject(path.read_bytes()).symbols], [".data", name])

    def test_preserves_compiler_directives_and_tail_symbol_indices(self):
        names = _Names()
        directives = b"-defaultlib:LIBCMT "
        symbols = [_sym(names, "@comp.id", 42, -1, CLASS_STATIC),
                   _sym(names, ".bss", 0, 2, CLASS_STATIC, 1), struct.pack("<I14x", len(self.suffix)),
                   _sym(names, "_DAT_00100894", 0, 2, CLASS_EXTERNAL)]
        raw = _coff([(".drectve", 0x100A00, directives, []), (".bss", 0xC0300080, self.suffix, [])],
                    symbols, bytes(names.table))
        self.tail.write_bytes(raw)
        _, _, tail, _ = self.stage(self.paths)
        result = tail.read_bytes()
        self.assertEqual(CoffObject(result).sections[0].data, directives)
        self.assertEqual(CoffObject(result).sections[1].data, self.suffix)
        self.assertEqual(list(read_symbols(result)), [(i, ".data" if n == ".bss" else n, v, sec, cl, aux)
                                                       for i, n, v, sec, cl, aux in read_symbols(raw)])

    def test_zero_array_is_placed_by_the_storage_run_before_staging(self):
        from link_diag import insert_data_objects

        prefix, table, tail, codec = self.paths
        left = prefix.with_name("previous.obj")
        original = [left, codec, table, tail, prefix]
        rows = [*self.rows, [".data", self.rows[0][1] - 4, 4, "_prev", "global", left.name]]
        ordered = insert_data_objects(original, {left, codec}, {"symbols": rows}, self.fill)
        self.assertEqual(ordered, [left, *self.paths])
        self.assertEqual(self.stage([prefix, table, codec, tail]), [prefix, table, codec, tail])
        self.assertEqual(list(self.out.iterdir()), [])
        first, aligned, last, following = self.stage(ordered[1:])
        self.assertEqual((first, following), (prefix, codec))
        self.assertEqual((aligned.name, last.name), (table.name, tail.name))
        self.assertEqual(CoffObject(last.read_bytes()).sections[0].data, self.suffix)

    def test_requires_complete_unambiguous_placement_and_retail_reader(self):
        rows = self.rows
        extra = [".data", rows[0][1] - 4, 8, "foreign", "global", "other.obj"]
        for invalid in ([], rows[1:], rows[:-1], rows + [rows[1]], rows + [extra]):
            self.assertEqual(fastmath.stage(self.paths, self.out, {"symbols": invalid}, self.fill), self.paths)
        self.assertEqual(fastmath.stage(self.paths, self.out, {"symbols": rows}, None), self.paths)
        self.assertEqual(list(self.out.iterdir()), [])

    def test_rejects_wrong_kind_gaps_and_shifted_labels(self):
        for index, field, value in ((6, 4, "global"), (1, 2, 12), (2, 0, ".rdata"), (4, 2, 0)):
            rows = [r.copy() for r in self.rows]
            rows[index][field] = value
            self.assertEqual(fastmath.stage(self.paths, self.out, {"symbols": rows}, self.fill), self.paths)
        for i in (2, 8):  # Shift a label without changing the contribution's extent.
            with self.subTest(symbol=self.rows[i][3]):
                rows = [r.copy() for r in self.rows]
                rows[i - 1][2] -= 4
                rows[i][1] -= 4
                rows[i][2] += 4
                self.assertEqual(fastmath.stage(self.paths, self.out, {"symbols": rows}, self.fill), self.paths)
        self.assertEqual(list(self.out.iterdir()), [])

    def test_reject_missing_or_duplicate_inputs(self):
        for objects in (self.paths[1:], self.paths[:2] + self.paths[3:], self.paths + [self.storage],
                        self.paths + [self.tail]):
            self.assertEqual(self.stage(objects), objects)
        self.assertEqual(list(self.out.iterdir()), [])

    def test_refuse_wrong_storage_class_or_wrong_prefix(self):
        self.write_storage(self.prefix, self.suffix, ".data")
        self.assertEqual(self.stage(self.paths), self.paths)
        self.write_storage(bytes(len(self.prefix)), self.suffix)
        self.assertEqual(self.stage(self.paths), self.paths)
        self.assertEqual(list(self.out.iterdir()), [])

    def test_stale_retail_data_leaves_the_object_list_unchanged(self):
        self.ranges[self.rows[6][1]] = struct.pack("<I", 2) + self.suffix[4:]
        self.assertEqual(self.stage(self.paths), self.paths)
        self.assertEqual(list(self.out.iterdir()), [])

    def test_does_not_reorder_storage_or_rewrite_an_already_aligned_table(self):
        first, table, last, codec = self.paths
        unordered = [table, codec, first, last]
        self.assertEqual(self.stage(unordered), unordered)
        table.write_bytes(set_alignment(table.read_bytes(), 1, 4))
        self.assertEqual(self.stage(self.paths), self.paths)
        self.assertEqual(list(self.out.iterdir()), [])

    def test_the_codec_must_immediately_follow_the_tables(self):
        order = list(reversed(self.paths))
        self.assertEqual(self.stage(order), order)
        self.assertEqual(list(self.out.iterdir()), [])


if __name__ == "__main__":
    unittest.main()
