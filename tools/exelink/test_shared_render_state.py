#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read and write the game frame and render surfaces across VC6 object files."""

import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

import paths

sys.path.insert(0, str(paths.ROOT / "tools"))
import check

OBJCOPY = shutil.which("i686-w64-mingw32-objcopy")


@unittest.skipUnless(OBJCOPY and shutil.which("wine") and (paths.BIN / "LINK.EXE").is_file()
                     and check.TIBSUN.is_dir(), "requires Wine, VC6, MinGW objcopy and the reference headers")
class SharedRenderStateTest(unittest.TestCase):
    def test_read_write_across_translation_units(self):
        fixtures = Path(__file__).resolve().parent / "fixtures"
        sources = (paths.ROOT / "src/globals.cpp", paths.ROOT / "src/_surface.cpp",
                   fixtures / "render_state_main.cpp", fixtures / "render_state_writer.cpp")
        headers = check.prepare_headers(None)
        self.addCleanup(shutil.rmtree, headers)
        with tempfile.TemporaryDirectory() as scratch:
            out = Path(scratch)
            objects = []
            for src in sources:
                obj, log = check.compile_source(src, headers=headers, out=out / (src.stem + ".obj"),
                                                extra=("/Gy",))
                self.assertIsNotNone(obj, log)
                if src.name in ("globals.cpp", "_surface.cpp"):
                    # Keep the actual storage and offsets of the frame and surface globals. The other
                    # sections of these objects initialize unrelated game subsystems at startup.
                    bss = out / (src.stem + "_bss.obj")
                    subprocess.run([OBJCOPY, "--only-section=.bss", "--strip-unneeded",
                                    "--keep-symbol=?Frame@@3HA", "--keep-symbol=?LogicalSurface@@3PAVSurface@@A",
                                    "--keep-symbol=?CompositeSurface@@3PAVDSurface@@A",
                                    "--keep-symbol=?SidebarSurface@@3PAVDSurface@@A",
                                    "--keep-symbol=?VisibleSurface@@3PAVSurface@@A",
                                    "--keep-symbol=?HiddenSurface@@3PAVSurface@@A",
                                    "--keep-symbol=?AlternateSurface@@3PAVSurface@@A", str(obj), str(bss)],
                                   check=True)
                    obj = bss
                objects.append(check.winpath(obj))

            exe = out / "state.exe"
            link = subprocess.run([str(paths.ROOT / "tools/wlink"), "/SUBSYSTEM:CONSOLE", "/OPT:REF",
                                   "/OPT:NOICF", "/INCREMENTAL:NO", "/OUT:" + check.winpath(exe),
                                   *objects, "LIBCMT.LIB", "KERNEL32.LIB"],
                                  capture_output=True, text=True, timeout=60)
            self.assertEqual(link.returncode, 0, link.stdout + link.stderr)
            env = dict(os.environ, WINEPREFIX=str(paths.WINEPREFIX), WINEDEBUG="-all")
            run = subprocess.run(["wine", str(exe)], env=env, capture_output=True, timeout=60)
            self.assertEqual(run.returncode, 0, run.stderr)


if __name__ == "__main__":
    unittest.main()
