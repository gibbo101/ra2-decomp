from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import build_receipt as receipt


class ReceiptTests(unittest.TestCase):
    def test_inputs_include_headers_but_not_progress(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for name in ("src", "include", "reference/tibsun/code", "toolchain/vc6sp3", "tools", "data"):
                (root / name).mkdir(parents=True)
            for name in ("tools/check.py", "tools/wcl", "tools/wml", "tools/wineenv.sh"):
                (root / name).write_bytes(b"")
            first = receipt.inputs(root)
            (root / "data/progress.csv").write_text("changed")
            self.assertEqual(receipt.inputs(root), first)
            (root / "include/types.h").write_text("changed")
            self.assertNotEqual(receipt.inputs(root), first)

    def test_recheck_rejects_changed_object_before_scoring(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            recorded = dict(tree="fixed", cpp=[], asm=[], environment={})
            obj = root / "src/unit.cpp.obj"
            obj.parent.mkdir()
            obj.write_bytes(b"stale")
            with patch.object(receipt.check, "ROOT", root), patch.object(receipt.check, "Original"), \
                    patch.object(receipt.check, "known_names"), patch.object(receipt, "inputs", return_value=recorded), \
                    patch.object(receipt.checkall, "main", side_effect=lambda run, *_: run(root / "src/unit.cpp")), \
                    patch.object(receipt.check, "report") as report:
                with self.assertRaisesRegex(ValueError, "object missing from receipt or changed"):
                    receipt.gate(root, False, {"inputs": recorded, "objects": {"src/unit.cpp.obj": "old"}})
                report.assert_not_called()

    def test_source_changes_invalidate_only_that_unit_unless_sources_include_sources(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for d in ("src", "include", "reference/tibsun/code", "toolchain/vc6sp3", "tools"):
                (root / d).mkdir(parents=True)
            for f in ("tools/check.py", "tools/wcl", "tools/wml", "tools/wineenv.sh", "src/a.cpp", "src/b.cpp"):
                (root / f).touch()
            first = receipt.inputs(root)
            (root / "src/b.cpp").write_text("int b;")
            second = receipt.inputs(root)
            self.assertTrue(receipt.can_reuse(first, second, "src/a.cpp.obj"))
            self.assertFalse(receipt.can_reuse(first, second, "src/b.cpp.obj"))
            (root / "include/unit.h").write_text('#include "b.cpp"')
            (root / "src/a.cpp").write_text('#include "unit.h"')
            included = receipt.inputs(root)
            (root / "src/b.cpp").write_text("float b;")
            self.assertFalse(receipt.can_reuse(included, receipt.inputs(root), "src/a.cpp.obj"))

    def test_transitive_shadow_and_unknown_dependencies(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            files = {"src/a.cpp": '#/**/include"Layer.h"', "include/layer.h": '#include <detail/Foo.h>',
                     "reference/tibsun/code/detail/foo.h": "old", "src/b.cpp": "int b;",
                     "src/c.cpp": "#include SELECT_HEADER", "src/d.asm": "", "toolchain/vc6sp3/INCLUDE/sdk.h": "",
                     **dict.fromkeys(("tools/check.py", "tools/wcl", "tools/wml", "tools/wineenv.sh"), "")}
            for name, body in files.items():
                (root / name).parent.mkdir(parents=True, exist_ok=True)
                (root / name).write_text(body)
            old = receipt.inputs(root)
            (root / "include/detail").mkdir()
            (root / "include/detail/foo.h").write_text("override")
            new = receipt.inputs(root)
            self.assertEqual([receipt.can_reuse(old, new, n) for n in sorted(new["header_keys"])],
                             [False, True, False, False])
            (root / "toolchain/vc6sp3/INCLUDE/sdk.h").write_text("new SDK")
            self.assertFalse(receipt.can_reuse(new, receipt.inputs(root), "src/b.cpp.obj"))


    def test_dependency_scanner_accounts_for_preprocessor_spelling(self):
        from header_inputs import includes
        self.assertEqual(includes(b'#/* line\r\nbreak */include "a.h"\r#inc\\\r\nlude "b.h"'), {"a.h", "b.h"})
        self.assertIsNone(includes(b'#pragma include_alias("a.h", "b.h")'))
        self.assertIsNone(includes(b'#include SELECT_HEADER'))

    def test_record_rebinds_callers_from_the_receipt_after_a_rename(self):
        import contextlib
        import io

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "src").mkdir()
            (root / "data").mkdir()
            folder = root / "build/gate"
            (folder / "src").mkdir(parents=True)
            progress = root / "data/progress.csv"
            table = ("address,name,result,size,source,symbol\n"
                     "0x00401000,F,MATCH,1,src/f.cpp,_Old\n"
                     "0x00401010,G,MATCH,1,src/g.cpp,_G\n")
            progress.write_text(table)
            recorded = dict(tree="fixed", cpp=[], asm=[], environment={})
            manifest = {"inputs": recorded, "objects": {}}
            for name, data in (("src/f.cpp", b"_New"), ("src/g.cpp", b"_G _New")):
                (root / name).touch()
                (folder / (name + ".obj")).write_bytes(data)
                manifest["objects"][name + ".obj"] = receipt.digest(data)

            def report(src, raw, original, names, annotations, summary):
                renamed = "_New" in original.decorated_addresses
                if src.name == "f.cpp":
                    print("0x00401000 F: MATCH (1/1 bytes) _New")
                elif renamed:
                    print("0x00401010 G: WRONG TARGETS (1/1 bytes) _G")
                    print("CHECK-SUMMARY: checked=1 failed=1")
                    return 1
                else:
                    print("0x00401010 G: MATCH (1/1 bytes) _G")
                print("CHECK-SUMMARY: checked=1 failed=0")
                return 0

            original = receipt.check.Original
            with patch.object(receipt.check, "ROOT", root), patch.object(receipt.checkall, "ROOT", root), \
                    patch.object(receipt.checkall, "PROGRESS", progress), \
                    patch.object(receipt.sys, "argv", ["checkall.py", "--record"]), \
                    patch.object(receipt.check, "Original", side_effect=lambda: object.__new__(original)), \
                    patch.object(receipt.check, "known_names"), patch.object(receipt, "inputs", return_value=recorded), \
                    patch.object(receipt.check, "report", side_effect=report), contextlib.redirect_stdout(io.StringIO()):
                cold = root / "build/obj/src/g.obj"
                cold.parent.mkdir(parents=True)
                for stale in (False, True):
                    with self.subTest(stale=stale):
                        progress.write_text(table)
                        if stale:
                            cold.write_bytes(b"_G unrelated object")
                        with self.assertRaises(SystemExit) as failure:
                            receipt.gate(folder, False, manifest)
                        self.assertEqual(failure.exception.code, 1)
                        self.assertEqual(progress.read_text(), table)

    def test_inline_assembly_depends_on_archive_even_without_includes(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for name in ("include", "toolchain/vc6sp3", "tools", "src", "reference/tibsun/code"):
                (root / name).mkdir(parents=True)
            for name in ("tools/check.py", "tools/wcl", "tools/wml", "tools/wineenv.sh", "src/plain.cpp"):
                (root / name).touch()
            text = "void f() { __asm { nop } }"
            (root / "src/a.cpp").write_text(text)
            archive = root / "reference/tibsun/code/original.cpp"
            archive.write_text(text)
            old = receipt.inputs(root)
            archive.write_text("void f() {}")
            new = receipt.inputs(root)
            self.assertFalse(receipt.can_reuse(old, new, "src/a.cpp.obj"))
            self.assertTrue(receipt.can_reuse(old, new, "src/plain.cpp.obj"))
