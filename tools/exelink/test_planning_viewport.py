#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Run a planning draw caller with the real, dynamically initialized viewport."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

import coffgen
import paths

sys.path.insert(0, str(paths.ROOT / "tools"))
import check

from coff import CoffObject


@unittest.skipUnless(shutil.which("wine") and (paths.BIN / "LINK.EXE").is_file()
                     and check.TIBSUN.is_dir(), "requires Wine, VC6 and the reference headers")
class PlanningViewportTest(unittest.TestCase):
    def test_renderer_observes_viewport(self):
        headers = check.prepare_headers(None)
        self.addCleanup(shutil.rmtree, headers)
        with tempfile.TemporaryDirectory() as scratch:
            out = Path(scratch)
            sources = (paths.ROOT / "src/_rect.cpp", paths.ROOT / "src/planmgr.cpp",
                       Path(__file__).parent / "fixtures/planning_viewport.cpp")
            objects = []
            for src in sources:
                obj, log = check.compile_source(src, headers=headers, out=out / (src.stem + ".obj"),
                                                extra=("/Gy",))
                self.assertIsNotNone(obj, log)
                if src.name == "planmgr.cpp":
                    # Keep just the production drawing function and its original relocations.
                    # The rest of planmgr.obj initializes unrelated game systems.
                    module = CoffObject(obj.read_bytes())
                    symbol, section, start, end = next(fn for fn in module.functions()
                                                        if fn[0].name.startswith("?Planning_Draw_Line@@"))
                    names = {s.index: s.name for s in module.symbols}
                    relocs = [(r.offset - start, names[r.symbol], r.type) for r in section.relocs
                              if start <= r.offset < end]
                    draw = coffgen.ObjectWriter()
                    draw.add_code_comdat([symbol.name], end - start, fill=section.data[start:end], relocs=relocs)
                    obj = out / "draw.obj"
                    obj.write_bytes(draw.build())
                objects.append(check.winpath(obj))

            exe = out / "viewport.exe"
            link = subprocess.run([str(paths.ROOT / "tools/wlink"), "/SUBSYSTEM:CONSOLE", "/OPT:REF",
                                   "/INCREMENTAL:NO", "/OUT:" + check.winpath(exe), *objects,
                                   "LIBCMT.LIB", "KERNEL32.LIB", "WINMM.LIB"], capture_output=True, text=True)
            self.assertEqual(link.returncode, 0, link.stdout + link.stderr)
            env = dict(os.environ, WINEPREFIX=str(paths.WINEPREFIX), WINEDEBUG="-all")
            run = subprocess.run(["wine", str(exe)], env=env, capture_output=True, timeout=60)
            self.assertEqual(run.returncode, 0, run.stderr)


if __name__ == "__main__":
    unittest.main()
