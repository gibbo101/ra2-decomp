# SPDX-License-Identifier: MIT
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from import_order import options


class ImportOrderTests(unittest.TestCase):
    def setUp(self):
        self.ref = {"x.dll": {"A": 0, 2: 4, "C": 8}}
        self.names = {("x", "A"): "_A@0", ("x", 2): "_B@4", ("x", "C"): "_C@8"}

    def test_inverts_a_three_cycle_with_an_ordinal(self):
        actual = {"x.dll": {2: 0, "C": 4, "A": 8}}
        baseline = options(self.ref, None, self.names)
        corrected = options(self.ref, actual, self.names)
        self.assertEqual([corrected[1], corrected[2], corrected[0]], baseline)

    def test_rejects_changed_slots_or_missing_export(self):
        for actual in ({"other.dll": {}}, {"x.dll": {"A": 0, 2: 4}}, {"x.dll": {"A": 4, 2: 8, "C": 12}}):
            with self.subTest(actual=actual), self.assertRaises(ValueError):
                options(self.ref, actual, self.names)
        with self.assertRaisesRegex(ValueError, "missing import library"):
            options(self.ref, None, {})

    def test_rejects_ambiguous_linker_symbol(self):
        self.names["x", 2] = "_A@0"
        with self.assertRaisesRegex(ValueError, "same linker symbol"):
            options(self.ref, None, self.names)
