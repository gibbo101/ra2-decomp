"""inlinecost_verify generates the same callers for a seed and reads decisions from a listing."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

try:
    import inlinecost_verify as verify
    from inlinecost import Site
except ImportError:  # capstone or pefile missing
    verify = None


@unittest.skipIf(verify is None, "capstone and pefile are needed")
class VerifyTests(unittest.TestCase):
    def test_generator_is_deterministic(self):
        a, b = verify.generate(3, 5), verify.generate(3, 5)
        self.assertEqual([c[1] for c in a], [c[1] for c in b])
        self.assertEqual([c[2] for c in a], [c[2] for c in b])
        self.assertNotEqual([c[1] for c in a], [c[1] for c in verify.generate(4, 5)])

    def test_own_sizes_follow_the_weights(self):
        for caller, src, own, sites in verify.generate(1, 3):
            body = src.split(f"unsigned {caller}(")[1]
            calls = body.count("(x, p);")
            self.assertEqual(calls, len([s for s in sites if not s.name.endswith("_tiny")]))
            self.assertGreaterEqual(own, verify.SCAFFOLD + verify.SITE * calls)

    def test_surviving_calls(self):
        listing = ("?K1@@YIIIPAI@Z PROC NEAR\t\t\t; K1, COMDAT\n\tcall\t?F1@@YIIIPAI@Z\t\t; F1\n"
                   "\tjmp\tSHORT $L1\n\tjmp\t?F2@@YIIIPAI@Z\t\t; F2\n?K1@@YIIIPAI@Z ENDP\t\t\t; K1\n")
        self.assertEqual(verify.surviving_calls(listing), {"K1": ["F1", "F2"]})

    def test_compare_counts_only_visible_sites(self):
        inner = Site("H", 100)
        sites = [Site("L", 100, children=[inner]), Site("T_tiny", 20), Site("M", 2000)]
        seen, wrong = verify.compare(30, sites, ["M"])
        self.assertEqual((seen, wrong), (3, []))
        seen, wrong = verify.compare(30, sites, ["L"])
        self.assertEqual((seen, wrong), (2, ["L", "M"]))


if __name__ == "__main__":
    unittest.main()
