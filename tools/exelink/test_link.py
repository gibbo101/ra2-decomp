#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""link: library order, and (with Wine + toolchain) the LINK 6 behaviour the stub layout relies on."""

import os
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
