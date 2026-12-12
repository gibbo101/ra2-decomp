# SPDX-License-Identifier: MIT
import itertools
from types import SimpleNamespace
import unittest

from native_wol_bss import order_run


class WolBssTests(unittest.TestCase):
    def test_retail_order_with_mixed_slot_widths(self):
        # The first two four-byte slots occupy different halves of an aligned pair.
        widths = [4, 8, 4, 8, 4, 4]
        positions = [0, 4, 12, 16, 24, 28]
        symbols = [SimpleNamespace(value=pos) for pos in positions]
        slots = list(zip([60, 50, 30, 20, 10, 40], symbols, widths))
        ordered = order_run(slots, 8)
        candidates = []
        for permutation in itertools.permutations(slots):
            pos = 0
            for _, symbol, width in permutation:
                if (symbol.value - pos) % 8:
                    break
                pos += width
            else:
                candidates.append([va for va, _, _ in permutation])
        address = {symbol.value: va for va, symbol, _ in slots}
        self.assertEqual([address[s.value] for s, _ in ordered], min(candidates))
        cursor = 0
        for symbol, offset in ordered:
            self.assertEqual(offset, cursor)
            cursor += widths[positions.index(symbol.value)]
        self.assertEqual(cursor, sum(widths))
