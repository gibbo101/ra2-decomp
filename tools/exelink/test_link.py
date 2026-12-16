#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""link: library order, and (with Wine + toolchain) the LINK 6 behaviour the stub layout relies on."""

from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import coffgen
import link_diag
import link
import mapcheck
import paths
import stubgen


class LibraryOrderTests(unittest.TestCase):
    def test_thunk_block_libraries_bracket_the_crt(self):
        libs = link.library_order("bink.lib")
        self.assertLess(libs.index("WSOCK32.LIB"), libs.index("LIBCMT.LIB"))
        self.assertLess(libs.index("IMM32.LIB"), libs.index("LIBCMT.LIB"))
        self.assertLess(libs.index("COMSUPP.LIB"), libs.index("KERNEL32.LIB"))
        self.assertEqual(libs[-1], "bink.lib")
        self.assertEqual(len(libs), len(set(libs)))
        self.assertEqual(set(link.IMPORT_LIBS) - set(libs), set())


class HybridResponseFile(unittest.TestCase):
    def test_paths_with_spaces_are_single_linker_arguments(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "with spaces"
            out.mkdir()
            with patch.object(link.subprocess, "run", return_value=subprocess.CompletedProcess([], 0, b"")):
                link.link([], [], out)
            lines = (out / "link.rsp").read_text(encoding="latin-1").splitlines()
            for switch, name in (("/ORDER:@", "stubs/order.txt"), ("/OUT:", "image.exe"), ("/MAP:", "image.map")):
                self.assertIn(f'"{switch}{link_diag.wine_path(out / name)}"', lines)


class HybridExitStatus(unittest.TestCase):
    def test_successful_link_returns_image_comparison_status(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            out = root / "hybrid"
            out.mkdir()
            (out / "image.map").touch()
            retail = root / "retail.exe"
            retail.touch()
            summary = dict(link_exit_code=0, unresolved_after_stubs=0, duplicates=[], rounds=[], ordered_entries=0,
                           matched_placed=0, stubs_placed=0, hybrid_rows_demoted_to_retail_bytes=[])
            tail = dict(at_retail_address=0, symbols=0, displaced=0, not_in_map=0)
            with (patch.object(paths, "WORK", root), patch.object(paths, "RETAIL", retail),
                  patch.object(link, "run", return_value=summary), patch.object(mapcheck, "check", return_value={}),
                  patch.object(mapcheck, "print_summary"), patch.object(link.taillink, "load_layout", return_value={}),
                  patch.object(link.taillink, "check_map", return_value=tail),
                  patch.object(link.compare_image, "main", return_value=1) as compare):
                self.assertEqual(link.main(["--hybrid", "--out", str(out)]), 1)
                compare.assert_called_once()



class LinkRunTests(unittest.TestCase):
    def setUp(self):
        root = tempfile.TemporaryDirectory()
        self.addCleanup(root.cleanup)
        self.objdir = Path(root.name)
        self.out = self.objdir / "out"
        self.out.mkdir()
        (self.objdir / "objects.json").write_text('{"objects":[],"success":true}')
        import build
        self.mock(build, "sources", [])
        self.mock(link.implib, "build_from_def", None)
        self.mock(link, "library_symbols", set())
        self.mock(stubgen, "plan", {"objects": [], "order_symbols": [], "text_pieces": [], "_data_pieces": []})

    def mock(self, module, name, value):
        patcher = patch.object(module, name, return_value=value)
        self.addCleanup(patcher.stop)
        return patcher.start()

    def test_rejects_incomplete_build_before_linking(self):
        (self.objdir / "objects.json").write_text('{"objects":[],"success":false}')
        with patch.object(link, "link", return_value=(0, "")) as invoke:
            with self.assertRaisesRegex(ValueError, "unsuccessful build"):
                link.run(self.objdir, self.out)
            invoke.assert_not_called()

    def test_retry_cannot_reuse_executable_or_map_from_previous_round(self):
        def invoke(*args):
            if called.call_count == 1:
                for name in ("image.map", "image.exe"):
                    (self.out / name).touch()
                return 1, "unresolved"
            return 0, ""

        with (patch.object(link, "link", side_effect=invoke) as called,
              patch.object(link_diag, "parse_link_log", side_effect=[({"_x"}, set()), (set(), set())])):
            with self.assertRaisesRegex(RuntimeError, "image.exe"):
                link.run(self.objdir, self.out)
            self.assertEqual(called.call_count, 2)
            self.assertFalse((self.out / "image.map").exists())

    def test_failed_relink_does_not_publish_old_verification(self):
        old = ["placement.json", "data_linked_diff.json", "compare.json", "mapcheck.json", "tailcheck.json"]
        for name in old:
            (self.out / name).touch()
        with patch.object(link, "link", return_value=(1, "failed")):
            self.assertEqual(link.run(self.objdir, self.out)["link_exit_code"], 1)
        self.assertFalse(any((self.out / name).exists() for name in old))

    def test_exhausted_data_retries_do_not_publish_unverified_placement(self):
        def invoke(*args):
            (self.out / "image.map").touch()
            (self.out / "image.exe").touch()
            return 0, ""

        self.mock(link.hybrid_module, "Retail", object())
        self.mock(link.hybrid_module, "data_object", (b"", []))
        self.mock(link.import_thunks, "long_libraries", {})
        self.mock(link.idata, "plan", ([], {}))
        self.mock(link.pindata, "load_retail", (b"", None, []))
        self.mock(link.pindata, "derive", {})
        self.mock(link, "load_manifest", [])
        self.mock(link.datasource, "verify_image", {(0x812000, 4): [(0, 1, 2)]})
        with patch.object(link, "link", side_effect=invoke):
            with self.assertRaisesRegex(RuntimeError, "source data"):
                link.run(self.objdir, self.out, hybrid=True, source_data=True)
        self.assertFalse((self.out / "placement.json").exists())


def toolchain_ready():
    return shutil.which("wine") and (paths.BIN / "LINK.EXE").is_file()


@unittest.skipUnless(toolchain_ready(), "Wine or the VC6 toolchain is not installed")
class LinkProbeTests(unittest.TestCase):
    """/ORDER spelling, per-COMDAT alignment, weak aliases and /OPT:REF,NOICF with
    the anchor table: the four LINK 6 behaviours stubgen depends on."""

    def test_order_alignment_alias_and_anchor(self):
        w = coffgen.ObjectWriter()
        w.add_code_comdat(["_entry"], 3, 16)
        w.add_code_comdat(["?stub_b@@YAXXZ"], 5, 1)
        w.add_code_comdat(["@fast@8"], 4, 4)
        w.add_code_comdat(["_c_name"], 16, 16)          # same size and bytes as below: NOICF keeps both
        w.add_code_comdat(["_c_twin"], 16, 16)
        w.add_code_comdat(["_dropped"], 16, 16)          # neither ordered nor referenced: /OPT:REF drops it
        w.add_alias("?alias@@YAXXZ", "_c_name")
        order = ["_entry", "?stub_b@@YAXXZ", "@fast@8", "_c_twin", "_c_name"]
        w.set_anchor(order + ["?alias@@YAXXZ"])
        _, env = link_diag.toolenv()
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "s.obj").write_bytes(w.build())
            (root / "order.txt").write_text("\n".join(stubgen.order_name(n) for n in order) + "\n")
            wp = link_diag.wine_path
            subprocess.run(["wine", str(paths.BIN / "LINK.EXE"), "/NOLOGO", "/NODEFAULTLIB", "/ENTRY:entry",
                            "/SUBSYSTEM:CONSOLE", "/OPT:REF", "/OPT:NOICF", "/ORDER:@" + wp(root / "order.txt"),
                            "/MAP:" + wp(root / "t.map"), "/OUT:" + wp(root / "t.exe"), wp(root / "s.obj")],
                           env=env, check=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            publics, _ = mapcheck.parse_map((root / "t.map").read_text(encoding="latin-1"))
        self.assertEqual(publics["_entry"], 0x401000)
        self.assertEqual(publics["?stub_b@@YAXXZ"], 0x401003)   # align 1: right after a 3-byte COMDAT
        self.assertEqual(publics["@fast@8"], 0x401008)          # align 4
        self.assertEqual(publics["_c_twin"], 0x401010)          # ordered before _c_name
        self.assertEqual(publics["_c_name"], 0x401020)          # not folded into its twin
        self.assertEqual(publics["?alias@@YAXXZ"], 0x401020)    # weak alias resolves to its target
        self.assertNotIn("_dropped", publics)


if __name__ == "__main__":
    unittest.main()
