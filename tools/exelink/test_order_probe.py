"""An unpinned map can publish the same local name for different objects."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from order_probe import compare, placements


class OrderProbeTests(unittest.TestCase):
    def test_source_qualified_spacing_and_missing_starts(self):
        text = """ 0001:00000000 _$E2 10001000 f a.obj
 0001:00000020 _$E2 10001020 f i support:b.obj
 0001:00000030 _after 10001030 f b.obj
 0001:00000018 _earlier 10001018 f b.obj
"""
        rows = [dict(source=f"src/{owner}.cpp", address=hex(0x4000 + n * 16), symbol=name)
                for n, (owner, name) in enumerate([("a", "_$E2"), ("b", "_$E2"), ("a", "_missing"),
                                                   ("b", "_after"), ("b", "_earlier")])]
        missing, pairs, gaps = compare(rows, placements(text))
        self.assertEqual(missing, [(0x4020, "_missing")])
        self.assertEqual(pairs, 2)
        self.assertEqual(gaps, [(0x4000, 0x4010, 16, 32), (0x4030, 0x4040, 16, -24)])
