# SPDX-License-Identifier: MIT
from itertools import combinations, product
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from compare_layout import compare, order_changes, read_map


class LayoutComparisonTests(unittest.TestCase):
    def test_ordering_matches_strict_pairwise_comparison_including_aliases(self):
        addresses = range(4)
        layouts = list(product(range(3), repeat=4))
        correct = {v: {p for p in combinations(addresses, 2) if v[p[0]] < v[p[1]]} for v in layouts}
        for a, b in product(layouts, repeat=2):
            self.assertEqual(order_changes(a, b, addresses),
                             (len(correct[a] - correct[b]), len(correct[b] - correct[a])))

    def test_reports_missing_placements_separately_from_order(self):
        result = compare(range(4), [10, 20, None, 40], [20, None, 40, 30])
        self.assertEqual(result, {"placements_lost": [1], "placements_gained": [2],
                                  "jointly_placed": 2, "addresses_moved": 2,
                                  "correct_pairs_lost": 0, "correct_pairs_gained": 0})

    def test_empty_map_is_not_a_successful_comparison(self):
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "empty.map"
            path.touch()
            with self.assertRaisesRegex(ValueError, "no manifest functions"):
                read_map(path, [{"address": 10, "source": "src/a.cpp", "symbol": "_main"}])
