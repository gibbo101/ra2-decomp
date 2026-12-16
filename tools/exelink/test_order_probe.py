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

    def test_bullet_closure_limit_uses_a_separate_retail_profile(self):
        from unittest.mock import patch
        import build
        import paths

        sources = [paths.ROOT / "src/bullet.cpp"]
        retail = build.grouped_profile(None, sources, retail_text=True)
        grouped = build.grouped_profile("*", sources)
        with patch.object(build, "RETAIL_CODEVIEW_SOURCES",
                          build.RETAIL_CODEVIEW_SOURCES - {"src/bullet.cpp"}):
            previous = build.grouped_profile(None, sources, retail_text=True)
            self.assertNotEqual(retail[0], previous[0])
            self.assertEqual(retail[1], previous[1])
            self.assertEqual(grouped, build.grouped_profile("*", sources))

    def test_retail_profile_groups_both_observer_sources(self):
        import build
        import paths

        sources = [paths.ROOT / "src" / name for name in ("mpobserver.cpp", "mpobserverteam.cpp", "c.asm")]
        retail, selected = build.grouped_profile(None, sources, retail_text=True)
        grouped, all_cpp = build.grouped_profile("*", sources)
        self.assertEqual(selected, {"src/mpobserver.cpp", "src/mpobserverteam.cpp"})
        self.assertEqual(selected, all_cpp)
        self.assertEqual(retail, grouped)
        self.assertNotEqual(retail, paths.OBJDIR)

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


    def test_codeview_keeps_default_objects_separate(self):
        import build
        import paths

        sources = [paths.ROOT / "src/a.cpp"]
        normal, _ = build.grouped_profile(None, sources)
        codeview, _ = build.grouped_profile(None, sources, codeview=True)
        grouped, grouped_sources = build.grouped_profile("*", sources)
        grouped_codeview, grouped_codeview_sources = build.grouped_profile("*", sources, codeview=True)
        self.assertEqual(len({normal, codeview, grouped, grouped_codeview}), 4)
        self.assertEqual(normal, paths.OBJDIR)
        self.assertEqual(grouped_sources, grouped_codeview_sources)


class FullLayoutTests(unittest.TestCase):
    MAP = """ 0001:00000000       _first                     00401000 f   a.obj
 0001:00000010       _$E2                       00401010 f   audio.obj
 0001:00000030       _shared                    00401030 f i b.obj
 0001:00000040       _$E2                       00401040 f   audio.obj
 0001:00000050       _late                      00401050 f   b.obj
"""

    def rows(self):
        return [dict(address=a, symbol=s, source=src) for a, s, src in [
            (0x401000, "_first", "src/a.cpp"), (0x401010, "_$E2", "src/audio.cpp"),
            (0x401020, "_shared", "src/a.cpp"), (0x401030, "_late", "src/b.cpp"),
            (0x401040, "_$E2", "src/wpaudio/audio.cpp"), (0x401050, "_gone", "src/b.cpp")]]

    def test_resolve_finds_moved_comdats_and_splits_shared_object_names(self):
        from order_probe import map_symbols, resolve
        found = map_symbols(self.MAP)
        self.assertEqual(found["audio.obj", "_$E2"], [0x401010, 0x401040])
        rows = self.rows()
        linked, moved = resolve(rows, found)
        self.assertEqual((linked[0x401010], linked[0x401040]), (0x401010, 0x401040))
        self.assertEqual(linked[0x401020], 0x401030)
        self.assertIsNone(linked[0x401050])
        self.assertEqual(moved, {0x401020: "b.obj"})

    def test_layout_counts_exact_order_and_shifts(self):
        from order_probe import layout
        linked = {0x401000: 0x401000, 0x401010: 0x401010, 0x401020: 0x401030,
                  0x401030: 0x401050, 0x401040: 0x401020, 0x401050: None}
        result = layout(self.rows(), linked)
        self.assertEqual(result["exact"], 2)
        self.assertEqual(result["missing"], [0x401050])
        self.assertEqual(result["first_drift"], (0x401020, 0x401030))
        self.assertEqual(result["in_order"], 4)
        self.assertEqual(result["displaced"], [(0x401040, 0x401020)])
        self.assertEqual(result["shifts"], [(0x401010, 0x401020, 16), (0x401020, 0x401030, 16)])
        self.assertEqual(result["exact_spacings"], 1)
        self.assertEqual(result["final_delta"], -32)

    def test_longest_increasing_returns_indices(self):
        from order_probe import longest_increasing
        self.assertEqual(longest_increasing([3, 1, 2, 5, 4, 6]), [1, 2, 4, 5])
        self.assertEqual(longest_increasing([]), [])

    def test_retail_order_uses_each_sources_main_module(self):
        from order_probe import retail_order
        modules = [(0x1000, 0x1fff), (0x2000, 0x2fff), (0x3000, 0x3fff)]
        rows = [dict(address=a, source=s) for a, s in [
            (0x1010, "late.cpp"), (0x3000, "late.cpp"), (0x3100, "late.cpp"),
            (0x2000, "mid.cpp"), (0x3080, "asm.asm"), (0x1000, "first.cpp")]]
        order = retail_order(["asm.asm", "data.asm", "first.cpp", "late.cpp", "mid.cpp"], rows, modules)
        self.assertEqual(order, ["first.cpp", "mid.cpp", "late.cpp", "asm.asm", "data.asm"])
