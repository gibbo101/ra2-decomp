# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from data_layout import compare_vtables


class Words(dict):
    dword = dict.get


class VtableTargetTests(unittest.TestCase):
    def test_follows_moved_targets_and_reports_wrong_handler(self):
        table = {"kind": "vtable", "name": "Dialog", "size": 12}
        entries = [(100, 200, table)] * 2
        retail = Words({100: 500, 104: 504, 108: 508})
        image = Words({200: 600, 204: 900, 208: 508})
        result = compare_vtables(entries, retail, image, {500: 600, 504: 604, 508: 508})
        self.assertEqual(result, {
            "slots": 3, "matching": 2, "unresolved": 0, "mismatched": 1,
            "first_mismatch": {"table": "Dialog", "offset": 4, "retail_slot": 104,
                               "linked_slot": 204, "expected": 604, "actual": 900},
        })

    def test_distinguishes_missing_addresses_from_wrong_targets(self):
        table = {"kind": "vtable", "name": "Missing", "size": 8}
        entries = [(100, None, table), (200, 400, table), (300, 500, {"kind": "global"})]
        retail = Words({100: 600, 104: 0, 200: 600, 204: 604, 300: 600})
        result = compare_vtables(entries, retail, Words({404: 700}), {600: 800, 604: None})
        self.assertEqual(result, {"slots": 3, "matching": 0, "unresolved": 3,
                                  "mismatched": 0, "first_mismatch": None})
