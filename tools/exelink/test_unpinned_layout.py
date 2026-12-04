#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile and run the same cross-module Base64 decode with two class layouts."""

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


@unittest.skipUnless(shutil.which("wine") and (paths.BIN / "LINK.EXE").is_file() and check.TIBSUN.is_dir(),
                     "requires Wine, VC6 and the reference headers")
class UnpinnedLayoutTest(unittest.TestCase):
    def test_base64pipe_decode_after_layout_change(self):
        caller = Path(__file__).resolve().parent / "fixtures/base64pipe_layout.cpp"
        sources = [paths.ROOT / "src" / name for name in ("base64.cpp", "b64pipe.cpp", "pipe.cpp",
                                                          "xpipe.cpp", "buff.cpp")]
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)
            headers = check.prepare_headers(None)
            self.addCleanup(shutil.rmtree, headers)
            for size in (28, 32):
                with self.subTest(size=size):
                    if size == 32:
                        header = headers / "b64pipe.h"
                        text = header.read_text()
                        self.assertEqual(text.count("int Counter;"), 1)
                        header.write_text(text.replace("int Counter;", "__int64 Counter;"))
                    objects = []
                    for src in [*sources, caller]:
                        flags = ("/Gy", f"/DEXPECTED_PIPE_SIZE={size}") if src == caller else ("/Gy",)
                        obj, log = check.compile_source(src, headers=headers, out=out / (src.stem + ".obj"),
                                                        extra=flags)
                        self.assertIsNotNone(obj, log)
                        objects.append(check.winpath(obj))

                    exe = out / f"decode{size}.exe"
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
