# SPDX-License-Identifier: MIT
import itertools
from types import SimpleNamespace
import unittest

from native_wol_bss import order_run, wide_positions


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

    def test_wide_wol_keeps_the_queue_origin_and_detached_slots(self):
        # CD runs of adjacent definitions. Each width excludes inter-run alignment.
        runs = {
            0xB73680: (4, 72, 32, 4, 4, 4, 12, 4, 12, 256, 4),
            0xB7381C: (512, 4, 4), 0xB73AA8: (12, 4, 4), 0xB73AC0: (8,),
            0xB73ACC: (4, 4), 0xB73AE0: (4, 4, 12), 0xB73AF8: (56, 4, 128, 32),
            0xB73BD8: (12,), 0xB73BE8: (268,), 0xB73DF8: (16, 4),
            0xB73E10: (12, 32, 4, 4, 8192), 0xB75E48: (8, 4), 0xB75E58: (260, 4, 8, 4, 512),
            0xB7617C: (4, 4, 4, 12, 4, 4, 4, 8, 128, 4, 4, 4, 4, 256, 256, 4, 4, 32, 8, 4, 4, 4, 4, 12),
            0xB76488: (136, 12), 0xB76520: (12,), 0xB76530: (56, 132, 4, 4),
            0xB765F8: (12, 4, 56, 56, 4), 0xB76680: (56, 4, 4, 512, 56) + (4,) * 7 + (64, 4, 4),
            0xB76960: (16, 12), 0xB76980: (16, 56, 248, 4, 4, 4), 0xB76AD0: (16, 12, 4, 3),
            0xB76AF4: (4, 8, 12, 4, 268, 4, 4, 512, 4, 12, 4, 4),
            0xB76E40: (2368,) + (4,) * 7, 0xB777A0: (12,), 0xB777B0: (108,),
            0xB77820: (12, 4, 16, 128, 8, 4, 4, 4),
            0xB778D8: (16, 8, 4, 4, 4, 4, 12, 32, 4, 128, 12) + (4,) * 9 + (16, 4, 4, 12, 132, 4, 4, 4, 44, 4),
            0xB77AD0: (512, 4), 0xB77CD8: (8, 4, 4, 128, 4, 4, 4, 4),
            0xB77D80: (56, 4, 4, 1, 1, 2) + (4,) * 14, 0xB77E00: (4,) * 6, 0xB77E1C: (4, 4),
            0xB77E26: (1, 1, 4, 4, 16) + (4,) * 10 + (1,), 0xB77E6C: (4, 4, 1, 2),
            0xB77E78: (20, 4, 4), 0xB77E98: (4,), 0xB77EA0: (4, 4, 4),
            0xB785C0: (64, 1), 0xB78608: (8,), 0xB78620: (512,),
        }
        fixed = {0xB78608: 1848, 0xB78600: 13632, 0xB76AF0: 13633, 0xB76AF4: 13636,
                 0xB76188: 13640, 0: 13652}
        slots = {0: (13652, 4)}
        for va, widths in runs.items():
            for size in widths:
                slots[va] = fixed.get(va), size
                va += size
        offsets = wide_positions(slots)
        self.assertEqual(offsets.keys(), slots.keys())
        self.assertEqual({va: offsets[va] for va in fixed}, fixed)
        self.assertEqual(offsets[0xB76520], 12800)
        for va in (0xB73684, 0xB73AA8, 0xB73E40, 0xB73E44, 0xB75E58, 0xB76530,
                   0xB76E40, 0xB778D8, 0xB77900, 0xB7790C, 0xB77930):
            self.assertEqual(offsets[va] - offsets[0xB76520], va - 0xB76520)
        cursor = 0
        for va in sorted(offsets, key=offsets.get):
            self.assertIn(offsets[va] - cursor, range(5))
            cursor = offsets[va] + slots[va][1]
        self.assertEqual(cursor, 18604)
        self.assertEqual(wide_positions({**slots, 0: (13644, 4)}), {})
        self.assertEqual(wide_positions({**slots, 0xB73684: (1932, 76)}), {})
        self.assertEqual(wide_positions({**slots, 0xB77900: (17816, 8)}), {})
