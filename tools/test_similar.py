import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))

try:
    import similar
except ImportError:  # capstone or pefile missing
    similar = None


@unittest.skipIf(similar is None, "capstone and pefile are needed")
class SimilarScore(unittest.TestCase):
    def test_features_decode_once_and_keep_calls_tail_jumps_and_data_refs(self):
        index = similar.ExeIndex.__new__(similar.ExeIndex)
        index.base, index.t0 = 0x400000, 0x401000
        # mov eax,[0x880000], call 0x402000 twice, jmp 0x403000
        index.code = bytes.fromhex("a1 00008800 e8 f60f0000 e8 f10f0000 e9 ec1f0000")
        index.functions = {index.t0: len(index.code), 0x402000: 1, 0x403000: 1}
        index.code = index.code.ljust(0x2001, b"\x90")
        self.assertEqual(index.calls(index.t0), [0x402000, 0x402000, 0x403000])
        self.assertEqual(index.data_refs(index.t0), {0x880000})
        with patch.object(index, "instructions", wraps=index.instructions) as decode:
            self.assertEqual(similar.features(index, index.t0), {
                "grams": ["mov call call jmp"], "calls": [0x402000, 0x403000],
                "data": [0x880000], "length": 4,
            })
            decode.assert_called_once_with(index.t0)

    def test_cache_follows_function_extents_even_when_code_and_progress_are_unchanged(self):
        index = similar.ExeIndex.__new__(similar.ExeIndex)
        index.base, index.t0 = 0x400000, 0x401000
        index.code = b"\x90" * 17
        index.progress = {index.t0: {"result": "MATCH"}}
        with tempfile.TemporaryDirectory() as tmp, patch.object(similar, "ROOT", Path(tmp)), \
                patch.object(similar, "CACHE", Path(tmp) / "build/similar_cache.json"):
            (Path(tmp) / "data").mkdir()
            (Path(tmp) / "data/progress.csv").write_text("address,result\n0x00401000,MATCH\n")
            for size in (16, 17):
                index.functions = {index.t0: size}
                table = similar.matched_features(index)
                self.assertEqual(table["0x00401000"]["length"], size)
                with patch.object(index, "instructions", side_effect=AssertionError("cache miss")):
                    self.assertEqual(similar.matched_features(index), table)

    def test_identical_features_score_one(self):
        f = {"grams": ["a b c d"], "calls": [1], "data": [2], "length": 10}
        self.assertAlmostEqual(similar.score(f, f), 1.0)

    def test_disjoint_features_score_only_size(self):
        a = {"grams": ["a b c d"], "calls": [1], "data": [2], "length": 10}
        b = {"grams": ["e f g h"], "calls": [3], "data": [4], "length": 20}
        self.assertAlmostEqual(similar.score(a, b), 0.15 * 0.5)

    def test_jaccard_of_empty_sets_is_zero(self):
        self.assertEqual(similar.jaccard(set(), set()), 0.0)


if __name__ == "__main__":
    unittest.main()
