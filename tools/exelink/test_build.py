# SPDX-License-Identifier: MIT
"""Exercise incremental object builds with real COFF retirement, without MASM."""
from contextlib import ExitStack
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import build
import coffgen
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

    def test_data_exports_change_without_changing_the_reconstructed_routine(self):
        self.replacement = self.replacement.with_name(self.archive.name)
        self.replacement.touch()
        exports = []

        def assemble(src, *, out, **kwargs):
            writer = coffgen.ObjectWriter()
            writer.add_code_comdat(["_replaced"], 1)
            if src == self.archive:
                writer.add_code_comdat(["_live"], 6, fill=b"\xa1\0\0\0\0\xc3",
                                       relocs=[(1, "_state", coffgen.REL_DIR32)])
            labels = ["_state", "_flags"] if src == self.archive else exports
            if labels:
                writer.sections.append((".data", 0xC0500040, b"AB", labels, False))
            out.parent.mkdir(parents=True, exist_ok=True)
            out.write_bytes(writer.build())
            return out, ""

        self.compile.side_effect = assemble
        self.assertEqual(build.main([]), 0)
        self.assertEqual(self.archive_symbols(), {"_live", "_state", "_flags"})
        exports.extend(["_state", "_flags"])
        partial = ["--only", str(self.replacement)]
        self.assertEqual(build.main(partial), 0)
        self.assertEqual(self.archive_symbols(), {"_live"})
        obj = CoffObject((self.objdir / "src/archive.obj").read_bytes())
        self.assertFalse(any(s.name == ".data" for s in obj.sections))
        live, = [s for s in obj.sections if s.is_code]
        ref, = live.relocs
        sym = obj.by_index[ref.symbol]
        self.assertEqual((sym.name, sym.section, sym.value), ("_state", 0, 0))
        self.assertEqual((ref.offset, ref.type, live.data), (1, coffgen.REL_DIR32, b"\xa1\0\0\0\0\xc3"))
        exports.clear()
        self.assertEqual(build.main(partial), 0)
        self.assertEqual(self.archive_symbols(), {"_live", "_state", "_flags"})
        exports.append("_state")
        with self.assertRaisesRegex(ValueError, "incomplete replacement"):
            build.main(partial)
        self.assertFalse((self.objdir / "objects.json").exists())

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
