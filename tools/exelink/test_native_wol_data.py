# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter
from native_wol_data import closed_span, closed_run, signature


class NativeWolDataTests(unittest.TestCase):
    def test_closed_span_requires_zero_alignment_bytes(self):
        writer = ObjectWriter()
        writer.sections.append((".data", 0xC0300040, b"one", ["first"], False, []))
        writer.sections.append((".data", 0xC0300040, b"four", ["second"], False, []))
        raw = writer.build()
        obj = CoffObject(raw)
        entries = [(0, obj.sections[0]), (4, obj.sections[1])]
        valid = b"one\0four"
        invalid = b"one\x01four"
        self.assertTrue(closed_span(raw, entries, 0, 8, lambda address, size: valid[address:address + size]))
        self.assertFalse(closed_span(raw, entries, 0, 8, lambda address, size: invalid[address:address + size]))

    def test_unselected_intervening_definition_must_be_identical(self):
        writer = ObjectWriter()
        for name, data in (("first", b"one"), ("folded", b"two"), ("last", b"three")):
            writer.sections.append((".data", 0xC0300040, data, [name], True, []))
        raw = writer.build()
        obj = CoffObject(raw)
        first, folded, last = obj.sections
        self.assertFalse(closed_run(obj, raw, [last, first], 0, 4, {}, ".data"))
        earlier = {"folded": (0, signature(obj, folded))}
        self.assertFalse(closed_run(obj, raw, [last, first], 0, 4, {"folded": (4, signature(obj, folded))}, ".data"))
        self.assertTrue(closed_run(obj, raw, [last, first], 0, 4, earlier, ".data"))

    def test_reordering_rtti_requires_both_aligned_extents(self):
        writer = ObjectWriter()
        writer.sections.append((".data", 0xC0301040, bytes(4), ["literal"], True, []))
        writer.sections.append((".data", 0xC0401040, bytes(12), ["descriptor"], True, []))
        raw = writer.build()
        obj = CoffObject(raw)
        literal, descriptor = obj.sections
        args = (obj, raw, [descriptor, literal], 0, 8, {}, ".data")
        self.assertFalse(closed_run(*args))
        self.assertTrue(closed_run(*args, extents=(24, 16)))
        self.assertFalse(closed_run(*args, extents=(16, 16)))
        self.assertFalse(closed_run(*args, extents=(24, 24)))
