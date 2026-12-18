# SPDX-License-Identifier: MIT
import struct
import unittest

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32, read_symbols
from native_retire import retire_data


def archive():
    writer = ObjectWriter()
    writer.sections.append((".data", 0xC0300040, bytes(5), ["_flag", "_type"], False))
    writer.sections.append((".text", 0x60500020, bytes(4), ["_read"], False, [(0, "_type", REL_DIR32)]))
    raw = bytearray(writer.build())
    table, = struct.unpack_from("<I", raw, 8)
    for index, name, *_ in read_symbols(raw):
        if name == "_type":
            struct.pack_into("<I", raw, table + 18 * index + 8, 4)
    return bytes(raw)


class RetireDataTests(unittest.TestCase):
    def test_archive_reader_refers_to_reconstructed_symbol_without_old_offset(self):
        obj = CoffObject(retire_data(archive(), {"_flag", "_type", "_model"}))
        self.assertEqual([s.name for s in obj.sections], [".text"])
        ref, = obj.sections[0].relocs
        symbol = obj.by_index[ref.symbol]
        self.assertEqual((symbol.name, symbol.section, symbol.value), ("_type", 0, 0))
        self.assertEqual(next(s.section for s in obj.symbols if s.name == "_read"), 1)

    def test_partial_replacement_fails_and_unrelated_data_survives(self):
        raw = archive()
        with self.assertRaisesRegex(ValueError, "incomplete replacement"):
            retire_data(raw, {"_type"})
        self.assertEqual(retire_data(raw, {"_other"}), raw)
