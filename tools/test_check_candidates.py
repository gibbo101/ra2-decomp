"""Bind complete names, including symbols emitted with C linkage by MASM."""
from types import SimpleNamespace
import unittest

import check
from coff import CODE, CoffObject, Section, Symbol


def compiled(*symbols):
    obj = CoffObject.__new__(CoffObject)
    obj.sections = [Section(1, ".text", b"\xc3" * len(symbols), CODE)]
    obj.symbols = [Symbol(i, name, i, 1, 0x20, 2) for i, name in enumerate(symbols)]
    return obj


class CandidateTests(unittest.TestCase):
    def test_prefix_cannot_prove_a_match(self):
        orig = SimpleNamespace(sizes={0x401000: 1}, read=lambda va, n: b"\xc3")
        obj = compiled("_Asm_Interpolate_Line_Double")
        with self.assertRaisesRegex(SystemExit, "no compiled function"):
            check.compare(orig, obj, b"", 0x401000, "Asm_Interpolate", {}, {})

    def test_c_linkage_and_cpp_overloads(self):
        expected = ["_Open", "_Open@4", "@Open@8", "?Open@@YAXXZ", "?Open@@YAXH@Z"]
        obj = compiled(*expected, "_OpenFile", "?Open@Reader@@QAEXXZ")
        self.assertEqual([f[0].name for f in check.candidates(obj, "Open")], expected)
        self.assertEqual([f[0].name for f in check.candidates(obj, "Reader::Open")],
                         ["?Open@Reader@@QAEXXZ"])
        self.assertEqual([f[0].name for f in check.candidates(obj, "=_Open")], ["_Open"])

    def test_unmarked_proc_sharing_a_prefix_still_merges(self):
        obj = compiled("_Decode", "_DecodeTail", "_Finish")
        check.merge_unmarked(obj, [(0x401000, "Decode"), (0x401002, "Finish")])
        self.assertEqual([(s.name, lo, hi) for s, _, lo, hi in obj.functions()],
                         [("_Decode", 0, 2), ("_Finish", 2, 3)])
