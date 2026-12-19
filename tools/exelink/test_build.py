# SPDX-License-Identifier: MIT
"""Exercise incremental object builds with real COFF retirement, without MASM."""
from contextlib import ExitStack
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import build
from coff import CoffObject
from test_comdatize import ml_shaped_object


class PartialBuildTests(unittest.TestCase):
    def setUp(self):
        stack = ExitStack()
        self.addCleanup(stack.close)
        root = Path(stack.enter_context(TemporaryDirectory())).resolve()
        self.objdir = root / "obj"
        self.archive = root / "src/archive.asm"
        self.replacement = root / "src/ra2asm/replacement.asm"
        self.other = root / "src/other.cpp"
        self.replacement.parent.mkdir(parents=True)
        for src in (self.archive, self.other):
            src.touch()
        stack.enter_context(patch.multiple(build.paths, ROOT=root, OBJDIR=self.objdir))
        stack.enter_context(patch.multiple(build.check, RA2ASM=self.replacement.parent,
                                            prepare_headers=lambda _: root / "headers",
                                            asm_object_starts=lambda: {}))
        self.compile = stack.enter_context(patch.object(build.check, "compile_source", side_effect=self.assemble))

    def assemble(self, src, *, out, **kwargs):
        out.parent.mkdir(parents=True, exist_ok=True)
        data = ml_shaped_object()
        if src == self.replacement and src.read_text():
            data = data.replace(b"_label", b"_other")
        out.write_bytes(data)
        return out, ""

    def archive_symbols(self):
        data = (self.objdir / "src/archive.obj").read_bytes()
        return {name for _, name, _, sec, storage, _ in build.coffgen.read_symbols(data)
                if sec > 0 and storage == build.coffgen.CLASS_EXTERNAL}

    def test_add_change_and_remove_reconstructed_definition(self):
        self.assertEqual(build.main([]), 0)
        self.assertEqual(self.archive_symbols(), {"_label"})
        self.replacement.touch()
        self.assertEqual(build.main(["--only", str(self.replacement)]), 0)
        self.assertEqual(self.archive_symbols(), set())
        self.compile.reset_mock()
        self.assertEqual(build.main(["--only", str(self.replacement)]), 0)
        self.assertEqual(self.compile.call_count, 1)
        self.replacement.write_text("different export")
        self.assertEqual(build.main(["--only", str(self.replacement)]), 0)
        self.assertEqual(self.archive_symbols(), {"_label"})
        self.replacement.write_text("")
        self.assertEqual(build.main(["--only", str(self.replacement)]), 0)
        self.replacement.unlink()
        self.assertEqual(build.main(["--only", str(self.other)]), 0)
        self.assertEqual(self.archive_symbols(), {"_label"})
        self.compile.reset_mock()
        self.assertEqual(build.main(["--only", str(self.other)]), 0)
        self.assertEqual(self.compile.call_count, 1)

    def test_retail_text_refreshes_legacy_assembly_once(self):
        with patch.object(build, "grouped_profile", return_value=(self.objdir, set())):
            self.assertEqual(build.main([]), 0)
            path = self.objdir / "src/archive.obj"
            self.assertTrue(CoffObject(path.read_bytes()).sections[0].flags & build.coffgen.SCN_LNK_COMDAT)
            self.compile.reset_mock()
            args = ["--retail-text", "--only", str(self.other)]
            self.assertEqual(build.main(args), 0)
            self.assertEqual(self.compile.call_count, 2)
            self.assertEqual(path.read_bytes(), ml_shaped_object())
            self.compile.reset_mock()
            self.assertEqual(build.main(args), 0)
            self.assertEqual(self.compile.call_count, 1)

    def test_postprocessing_failure_invalidates_previous_success(self):
        self.assertEqual(build.main([]), 0)
        with patch.object(build.comdatize, "comdatize", side_effect=ValueError("bad object")):
            with self.assertRaisesRegex(ValueError, "bad object"):
                build.main(["--only", str(self.archive)])
        index = self.objdir / "objects.json"
        self.assertFalse(index.exists() and json.loads(index.read_text())["success"])
        self.compile.reset_mock()
        self.assertEqual(build.main(["--only", str(self.other)]), 0)
        self.assertIn(self.archive, [call.args[0] for call in self.compile.call_args_list])
