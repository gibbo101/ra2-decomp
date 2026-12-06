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

    def test_partial_grouped_profiles_keep_separate_objects(self):
        import tempfile
        import build
        import paths

        sources = [paths.ROOT / "src/a.cpp", paths.ROOT / "src/b.cpp", paths.ROOT / "src/c.asm"]
        with tempfile.TemporaryDirectory() as tmp:
            selection = Path(tmp) / "group.txt"
            selection.write_text("src/a.cpp\n")
            first = build.grouped_profile(selection, sources)
            self.assertEqual(first[1], {"src/a.cpp"})
            selection.write_text("src/b.cpp src/a.cpp")
            second = build.grouped_profile(selection, sources)
            self.assertNotEqual(first[0], second[0])
            selection.write_text("src/a.cpp\nsrc/b.cpp")
            self.assertEqual(second, build.grouped_profile(selection, sources))
            self.assertNotEqual(first[0], build.grouped_profile(None, sources)[0])
            selection.write_text("src/c.asm")
            with self.assertRaisesRegex(ValueError, "unknown C\\+\\+ sources"):
                build.grouped_profile(selection, sources)

    def test_grouped_flags_invalidate_both_object_profiles(self):
        import tempfile
        from unittest.mock import patch
        import build
        import paths

        sources = [paths.ROOT / "src/a.cpp", paths.ROOT / "src/b.cpp"]
        flags = build.grouped_flags()
        self.assertIn("/Gf", flags)
        self.assertNotIn("/GF", flags)
        with tempfile.TemporaryDirectory() as tmp:
            selection = Path(tmp) / "group.txt"
            selection.write_text("src/a.cpp")
            for group in (selection, "*"):
                with self.subTest(group=group):
                    current = build.grouped_profile(group, sources)
                    with patch.object(build, "grouped_flags", return_value=[
                        "/GF" if flag == "/Gf" else flag for flag in flags
                    ]):
                        previous = build.grouped_profile(group, sources)
                    self.assertNotEqual(current[0], previous[0])
                    self.assertEqual(current[1], previous[1])
