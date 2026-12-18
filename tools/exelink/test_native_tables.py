# SPDX-License-Identifier: MIT
"""Spacing a local table keeps its callers and definition in the same COFF object."""

import struct
import unittest

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, REL_DIR32, read_symbols
from implib import DATA_RW4, _Names, _coff, _sym
from native_tables import space_tables
from place_reconstructed import Object


class LocalTableTests(unittest.TestCase):
    def setUp(self):
        names = _Names()
        labels = ("first", "second", "third")
        symbols = [_sym(names, ".data", 0, 2, CLASS_STATIC, 1), struct.pack("<I14x", 16),
                   _sym(names, "_lookup", 0, 1, CLASS_EXTERNAL)]
        symbols.extend(_sym(names, name, i * 4, 2, CLASS_STATIC) for i, name in enumerate(labels))
        self.data = bytes(range(16))
        self.code = struct.pack("<4I", 0, 0, 4, 4)
        refs = [(i * 4, index, REL_DIR32) for i, index in enumerate((3, 4, 5, 5))]
        self.raw = _coff([(".text", 0x60300020, self.code, refs), (".data", DATA_RW4, self.data, [])],
                         symbols, bytes(names.table))
        self.rows = [{"symbol": "_lookup", "size": 16, "address": 100}]
        self.retail = {100: struct.pack("<I", 200), 104: struct.pack("<I", 204),
                       108: struct.pack("<I", 216), 112: struct.pack("<I", 216),
                       200: self.data[:8] + bytes(4) + self.data[8:]}

    def aligned(self):
        return space_tables(self.raw, self.rows, lambda addr, size: self.retail[addr][:size],
                            base=200, sizes=(4, 4, 8), names=("first", "second", "third"),
                            uses={(0, 0): 1, (4, 0): 1, (8, 4): 2}, alignment=4)

    def test_keeps_static_labels_and_interior_references(self):
        raw = self.aligned()
        obj = Object(raw)
        self.assertEqual(obj.data, [self.code, self.retail[200]])
        self.assertEqual(obj.relocations, Object(self.raw).relocations)
        self.assertEqual(list(read_symbols(raw))[-1], (5, "third", 12, 2, CLASS_STATIC, 0))
        self.assertEqual(struct.unpack_from("<I", obj.records[1])[0], 20)

    def test_rejects_disagreement_at_either_inlined_use(self):
        self.retail[112] = struct.pack("<I", 212)
        self.assertIsNone(self.aligned())

    def test_rejects_nonzero_gap(self):
        self.retail[200] = self.data[:8] + bytes([1, 0, 0, 0]) + self.data[8:]
        self.assertIsNone(self.aligned())
