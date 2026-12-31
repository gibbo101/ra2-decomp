#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check link_diag's log parsing and symbol classification without Wine or retail bytes."""

import hashlib
import io
import json
from pathlib import Path
import struct
import tempfile
import unittest
import unittest.mock
from unittest.mock import patch

import imports_native
import link_diag


LOG = r"""
a.obj : error LNK2001: unresolved external symbol "public: void __thiscall Foo::Bar(int)" (?Bar@Foo@@QAEXH@Z)
b.obj : error LNK2001: unresolved external symbol "public: void __thiscall Foo::Bar(int)" (?Bar@Foo@@QAEXH@Z)
a.obj : error LNK2001: unresolved external symbol "int DAT_00B1CF70" (?DAT_00B1CF70@@3HA)
a.obj : error LNK2001: unresolved external symbol "void (__cdecl* g_hook)(void)" (?g_hook@@3P6AXXZA)
a.obj : error LNK2001: unresolved external symbol "const Foo::`vftable'" (??_7Foo@@6B@)
a.obj : error LNK2001: unresolved external symbol "char VT_007E3584" (?VT_007E3584@@3DA)
a.obj : error LNK2001: unresolved external symbol __imp__BinkPause@8
a.obj : error LNK2001: unresolved external symbol _FUN_007C8B48
a.obj : error LNK2001: unresolved external symbol _FUN_004A0000
a.obj : error LNK2001: unresolved external symbol @lzo_like@20
a.obj : error LNK2001: unresolved external symbol _strlen
a.obj : error LNK2005: "int Twice" (?Twice@@3HA) already defined in c.obj
LINK : warning LNK4088: image being generated due to /FORCE option; image may not run
"""


class LinkDiagTests(unittest.TestCase):
    def setUp(self):
        self.unresolved, self.duplicates = link_diag.parse_link_log(LOG)

    def test_parse_dedupes_symbols_and_keeps_referencers(self):
        self.assertEqual(len(self.unresolved), 10)
        self.assertEqual(self.unresolved["?Bar@Foo@@QAEXH@Z"]["objects"], {"a.obj", "b.obj"})
        self.assertIsNone(self.unresolved["_strlen"]["text"])
        self.assertEqual(self.duplicates, {"?Twice@@3HA": {"a.obj", "c.obj"}})

    def kind(self, sym, libs=()):
        return link_diag.classify(sym, self.unresolved[sym]["text"], set(libs), ())

    def test_classification(self):
        self.assertEqual(self.kind("?Bar@Foo@@QAEXH@Z"), "function")
        self.assertEqual(self.kind("?DAT_00B1CF70@@3HA"), "data")
        self.assertEqual(self.kind("?g_hook@@3P6AXXZA"), "data")  # function-pointer variable
        self.assertEqual(self.kind("??_7Foo@@6B@"), "vtable")
        self.assertEqual(self.kind("?VT_007E3584@@3DA"), "vtable")
        self.assertEqual(self.kind("__imp__BinkPause@8"), "import")
        self.assertEqual(self.kind("_FUN_007C8B48"), "crt")  # placeholder inside the CRT block
        self.assertEqual(self.kind("_FUN_004A0000"), "function")
        self.assertEqual(self.kind("@lzo_like@20"), "function")
        self.assertEqual(self.kind("_strlen", ["_strlen"]), "crt")
        self.assertEqual(self.kind("_strlen"), "data")  # no call relocation seen

    def test_report_counts_and_addresses(self):
        result = link_diag.report(LOG, {"_strlen"}, Path("/nonexistent"))
        self.assertEqual(result["unresolved_total"], 10)
        self.assertEqual(result["counts"], {"function": 3, "data": 2, "vtable": 2, "crt": 2, "import": 1})
        self.assertEqual(result["duplicate_definitions"], 1)
        self.assertEqual(result["distinct_addresses"]["crt"], 1)

    def test_complete_and_partial_object_indices(self):
        import build
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            objdir = root / "obj"
            (objdir / "src").mkdir(parents=True)
            entry = {"source": "src/one.cpp", "object": "src/one.obj"}
            obj = objdir / entry["object"]
            obj.touch()
            index = objdir / "objects.json"
            with patch.object(build.paths, "ROOT", root), patch.object(build, "sources", return_value=[root / entry["source"]]):
                for metadata in ({}, {"success": True}):
                    index.write_text(json.dumps({"objects": [entry], **metadata}))
                    self.assertEqual(link_diag.object_paths(objdir), [obj])
                for record in ({"objects": [], "success": True}, {"objects": [entry, entry]},
                               {"objects": [entry], "success": False},
                               {"objects": [dict(entry, object="wrong.obj")]}):
                    with self.subTest(record=record):
                        index.write_text(json.dumps(record))
                        with self.assertRaises(ValueError):
                            link_diag.object_paths(objdir)
                index.write_text(json.dumps({"objects": [entry]}))
                obj.unlink()
                with self.assertRaises(ValueError):
                    link_diag.object_paths(objdir)

    def test_failed_strict_link_discards_stale_image_and_writes_report(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)
            exe = out / "strict.exe"
            exe.touch()
            with (patch.object(link_diag, "object_paths", return_value=[]),
                  patch.object(link_diag, "archive_symbols", return_value=set()),
                  patch.object(link_diag.subprocess, "run") as run):
                run.return_value.returncode = 96
                run.return_value.stdout = LOG.encode("latin-1")
                self.assertEqual(link_diag.main(["--strict", "--out", str(out)]), 1)
            flags = (out / "link.rsp").read_text().splitlines()
            self.assertIn("/OPT:REF", flags)
            self.assertNotIn("/FORCE", flags)
            self.assertFalse(exe.exists())
            report = json.loads((out / "report.json").read_text())
            self.assertFalse(report["image_written"])
            self.assertEqual(report["unresolved_total"], 10)

    def strict_rsp(self, out, extra=(), retail_match=(True,)):
        """Run a mocked strict link with `extra` options; returns each link's response lines."""
        rsps = []

        def run(*_args, **_kwargs):
            rsps.append((out / "link.rsp").read_text().splitlines())
            (out / "strict.exe").touch()
            proc = unittest.mock.Mock(returncode=0, stdout=b"")
            return proc

        with (patch.object(link_diag, "object_paths", return_value=[]),
              patch.object(link_diag, "archive_symbols", return_value=set()),
              patch.object(link_diag, "layout_report", return_value=({}, {})),
              patch("native_crt.subsection_order", return_value=([], {"_First@0": (0x1000, ".text$00")}, {})) as order,
              patch.object(imports_native, "stage",
                           return_value=([out / "slots.obj"], [out / "thunks.lib"])) as imports,
              patch.object(link_diag, "imports_match", side_effect=list(retail_match)),
              patch.object(link_diag.subprocess, "run", side_effect=run)):
            with patch("builtins.print"):
                link_diag.main(["--strict", "--out", str(out), *extra])
            if imports.called:
                expected = {"_First@0": ".text$00"} if order.called else None
                self.assertEqual(imports.call_args.kwargs["archive_sections"], expected)
        return rsps

    def test_strict_link_does_not_report_a_previous_map(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)
            (out / "strict.map").write_text("previous image")
            self.strict_rsp(out)
            self.assertNotIn("layout", json.loads((out / "report.json").read_text()))

    def test_retail_layout_warns_only_for_the_vc6_dxguid_contribution(self):
        vc6 = """ 0002:00000000 _IID_IDirectDraw2          007f7000     DXGUID:guid3.obj
 0002:00000010 _IID_IDirect3D2            007f7010     DXGUID:guid31.obj
 0002:00000020 _IID_IDirect3DHALDevice    007f7020     DXGUID:guid34.obj
 0002:00000030 _IID_IDirect3DTexture2     007f7030     DXGUID:guid39.obj
"""
        sdk = " 0002:00000040 _CLSID_DirectDraw 007f7040 DXGUID:dxguid.obj\n"
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "strict.map"
            path.write_text(vc6)
            with patch("sys.stderr", new_callable=io.StringIO) as err:
                plain = link_diag.layout_report(path, [])
                self.assertEqual(err.getvalue(), "")
                self.assertEqual(link_diag.layout_report(path, [], retail_order=True), plain)
                self.assertIn("4 of 391 retail GUIDs (6192 fewer .rdata bytes)", err.getvalue())
                self.assertIn("RA2_DXGUID_LIB", err.getvalue())
            for other in (sdk, vc6 + sdk, vc6.splitlines()[0], ""):
                path.write_text(other)
                with patch("sys.stderr", new_callable=io.StringIO) as err:
                    link_diag.layout_report(path, [], retail_order=True)
                    self.assertEqual(err.getvalue(), "")

    def test_retail_debug_keeps_codeview_in_the_image(self):
        with tempfile.TemporaryDirectory() as tmp:
            plain, = self.strict_rsp(Path(tmp))
            debug, = self.strict_rsp(Path(tmp), ["--retail-debug"])
        self.assertNotIn("/DEBUG", plain)
        self.assertEqual(debug[debug.index("/DEBUG") + 1], "/PDB:NONE")

    def test_retail_imports_stages_tables_and_thunks_for_one_link(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)
            args, = self.strict_rsp(out, ["--retail-imports"])
            self.assertIn(f'"{link_diag.wine_path(out / "slots.obj")}"', args)
            self.assertIn(f'"{link_diag.wine_path(out / "thunks.lib")}"', args)
            self.assertNotIn("KERNEL32.LIB", args)
            self.assertEqual(json.loads((out / "report.json").read_text())["retail_imports"],
                             {"links": 1, "slots_match": True})

    def test_full_retail_link_uses_prepared_crt_order_and_retail_imports(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp).resolve() / "link"
            layout = Path(tmp) / "crt_tail_layout.json"
            layout.write_text('{"schema": 1}')
            runtime = out / "native-crt/LIBCMT.LIB"
            thunks = out / "thunks.lib"
            libdir = Path(tmp) / "lib"
            libdir.mkdir()
            uuid, dxguid = libdir / "UUID.LIB", libdir / "DXGUID.LIB"
            uuid.touch()
            dxguid.touch()
            archives = (out / "native-sdk/UUID.LIB", out / "native-sdk/DXGUID.LIB")
            with (patch.object(link_diag.paths, "WORK", Path(tmp)),
                  patch.object(link_diag.paths, "TAIL_LAYOUT", layout),
                  patch.object(link_diag.paths, "LIBDIR", libdir),
                  patch("hybrid.Retail") as retail,
                  patch("native_sdk_guids.stage", return_value=archives) as stage,
                  patch.object(link_diag, "stage_retail_inputs", return_value=[]) as inputs,
                  patch.object(link_diag, "stage_retail_data", return_value=[]) as data,
                  patch.object(link_diag.paths, "dxguid_override", return_value=None),
                  patch("native_resources.build", return_value=out / "resources.obj"),
                  patch("native_crt.stage", return_value=([runtime], [thunks])) as crt):
                args, = self.strict_rsp(out, ["--retail-link"])
            stage.assert_called_once_with(uuid, dxguid, out / "native-sdk", retail.return_value.fill,
                                          keep_manifest=False)
            inputs.assert_called_once()
            data.assert_called_once()
            self.assertFalse(any("/ORDER:" in arg for arg in args))
            self.assertFalse((out / "winasm.order").exists())
            self.assertEqual(crt.call_args.args[0], {"schema": 1})
            self.assertEqual(crt.call_args.args[2:], ([out / "thunks.lib"], out / "native-crt"))
            self.assertIn(f'"{link_diag.wine_path(out / "slots.obj")}"', args)
            self.assertIn(f'"{link_diag.wine_path(out / "resources.obj")}"', args)
            positions = [args.index(f'"{link_diag.wine_path(p)}"') for p in (thunks, *archives, runtime)]
            self.assertEqual(positions, sorted(positions))
            self.assertNotIn("LIBCMT.LIB", args)

    def test_complete_ref_keeps_oldnames_before_comsupp(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp).resolve()
            layout = out / "layout.json"
            layout.write_text('{"schema": 1}')
            vqa = out / "vqa_uncomp.obj"
            runtime = [out / name for name in link_diag.TOOL_LIBS]
            with (patch.object(link_diag.paths, "WORK", out),
                  patch.object(link_diag.paths, "LIBDIR", out),
                  patch.object(link_diag, "sdk_libraries", return_value=((), True)),
                  patch.object(link_diag, "stage_retail_inputs", return_value=[vqa]),
                  patch.object(link_diag, "stage_retail_data", return_value=[vqa]),
                  patch.object(link_diag, "project_rows", return_value=[]),
                  patch.object(link_diag, "manifest_includes", return_value=[]),
                  patch("native_crt_common.common_definitions", return_value=b"commons"),
                  patch("native_crt.stage_program_tail", return_value=[vqa]),
                  patch("native_crt.retained_symbols", return_value=["_abort"]),
                  patch("native_crt.stage", return_value=(runtime, [])) as crt):
                args, = self.strict_rsp(out, ["--retail-order", "--retail-imports", "--keep-manifest",
                                              "--crt-layout", str(layout)])
            self.assertTrue(crt.call_args.kwargs["plain_tail"])
            self.assertEqual(crt.call_args.kwargs["root_order"], "address")
            self.assertIn('"/INCLUDE:_abort"', args)
            self.assertEqual(args[-4:], [f'"{link_diag.wine_path(out / name)}"' for name in
                                         ("LIBCMT.LIB", "OLDNAMES.LIB", "COMSUPP.LIB", "LIBCPMT.LIB")])

    def test_complete_noref_uses_no_include_directives(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp).resolve()
            layout = out / "layout.json"
            layout.write_text('{"schema": 1}')
            vqa = out / "vqa_uncomp.obj"
            runtime = [out / name for name in link_diag.TOOL_LIBS]
            with (patch.object(link_diag.paths, "WORK", out),
                  patch.object(link_diag.paths, "LIBDIR", out),
                  patch.object(link_diag.paths, "dxguid_override", return_value=None),
                  patch.object(link_diag, "stage_retail_inputs", return_value=[vqa]),
                  patch.object(link_diag, "stage_retail_data", return_value=[vqa]),
                  patch.object(link_diag, "project_rows", return_value=[]),
                  patch("native_crt_common.common_definitions", return_value=b"commons"),
                  patch("native_crt.stage_program_tail", return_value=[vqa]),
                  patch("native_crt.stage", return_value=(runtime, [])) as crt):
                args, = self.strict_rsp(out, ["--retail-order", "--retail-imports", "--opt", "NOREF",
                                              "--crt-layout", str(layout)])
            self.assertTrue(crt.call_args.kwargs["plain_tail"])
            self.assertEqual(args[-4:], [f'"{link_diag.wine_path(out / name)}"' for name in
                                         ("LIBCMT.LIB", "OLDNAMES.LIB", "COMSUPP.LIB", "LIBCPMT.LIB")])
            self.assertEqual(crt.call_args.kwargs["root_order"], "natural")
            self.assertFalse(any("/INCLUDE:" in arg or "commons.obj" in arg for arg in args))

    def test_complete_noref_needs_no_prepared_crt_order(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp).resolve()
            vqa = out / "vqa_uncomp.obj"
            with (patch.object(link_diag, "LINK_PREFIX", out / "prefix"),
                  patch.object(link_diag.paths, "WORK", out),
                  patch.object(link_diag.paths, "LIBDIR", out),
                  patch.object(link_diag, "sdk_libraries", return_value=((), True)),
                  patch.object(link_diag, "stage_retail_inputs", return_value=[vqa]),
                  patch.object(link_diag, "stage_retail_data", return_value=[vqa]),
                  patch.object(link_diag, "project_rows", return_value=[]),
                  patch("native_crt_common.common_definitions", return_value=b"commons"),
                  patch.object(link_diag, "manifest_includes") as includes,
                  patch("native_crt.stage") as crt):
                flags = ["--retail-order", "--retail-imports", "--opt", "NOREF"]
                args, = self.strict_rsp(out, flags)
                self.assertIn(f'"{link_diag.wine_path(out / "slots.obj")}"', args)
                link_diag.LINK_PREFIX.mkdir()
                with patch.object(link_diag, "link_runtime", return_value={}) as select:
                    stock, = self.strict_rsp(out, [*flags, "--keep-manifest"])
                select.assert_called_once()
                self.assertEqual(stock[-19:-4], [f'"{link_diag.wine_path(out / name)}"' for name in
                                                 [*link_diag.IMPORT_LIBS, "binkw32.lib"]])
                self.assertFalse(any("slots.obj" in arg or "thunks.lib" in arg for arg in stock))
            includes.assert_not_called()
            crt.assert_not_called()
            self.assertEqual(args[-4:], [f'"{link_diag.wine_path(out / name)}"' for name in
                                         ("LIBCMT.LIB", "OLDNAMES.LIB", "COMSUPP.LIB", "LIBCPMT.LIB")])
            self.assertFalse(any("/INCLUDE:" in arg or "native-crt" in arg for arg in args))

    def test_link_runtime_is_private_and_requires_the_pinned_dll(self):
        original = {"WINEPREFIX": "compiler", "WINEDLLOVERRIDES": "other=b"}
        with tempfile.TemporaryDirectory() as tmp, patch.object(link_diag, "LINK_PREFIX", Path(tmp)):
            for folder in ("system32", "syswow64"):
                dll = Path(tmp) / "drive_c/windows" / folder / "msvcrt.dll"
                dll.parent.mkdir(parents=True)
                dll.write_bytes(b"runtime")
                with self.assertRaisesRegex(ValueError, "unexpected VC6 LINK runtime"):
                    link_diag.link_runtime(original)
                with patch.object(link_diag, "LINK_CRT_SHA256", hashlib.sha256(b"runtime").hexdigest()):
                    self.assertEqual(link_diag.link_runtime(original),
                                     {"WINEPREFIX": tmp, "WINEDLLOVERRIDES": "other=b;msvcrt=n,b"})
        self.assertEqual(original, {"WINEPREFIX": "compiler", "WINEDLLOVERRIDES": "other=b"})

    def test_manifest_roots_and_crt_order_with_and_without_ref(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp).resolve()
            layout = out / "layout.json"
            layout.write_text('{"schema": 1}')
            for opt, commons, order in ((None, b"commons", "address"), ("REF", b"commons", "callbacks"),
                                        ("NOREF", b"commons", "natural"), ("NOREF", None, "callbacks"),
                                        (None, None, "callbacks")):
                with (self.subTest(opt=opt, commons=commons), patch.object(link_diag.paths, "WORK", out),
                      patch.object(link_diag.paths, "LIBDIR", out),
                      patch.object(link_diag.paths, "dxguid_override", return_value=None),
                      patch.object(link_diag, "stage_retail_inputs", return_value=[]),
                      patch.object(link_diag, "stage_retail_data", return_value=[]),
                      patch.object(link_diag, "project_rows", return_value=[]),
                      patch.object(link_diag, "manifest_includes", return_value=['"/INCLUDE:_game"']),
                      patch("native_crt_common.common_definitions", return_value=commons),
                      patch("native_crt_common.zero_fill", return_value=b"commons") as generate,
                      patch("native_bss.retained_atl_bss", return_value=("_atl",)),
                      patch("native_crt.stage", return_value=([], [])) as crt,
                      patch("native_crt.retained_symbols", return_value=[]) as roots):
                    (out / "native-crt").mkdir(exist_ok=True)
                    flags = ["--retail-order", "--retail-imports", "--keep-manifest", "--crt-layout", str(layout)]
                    if opt:
                        flags.extend(["--opt", opt])
                    args, = self.strict_rsp(out, flags)
                    self.assertEqual('"/INCLUDE:_atl"' in args, opt != "NOREF")
                    self.assertIn('"/INCLUDE:_game"', args)
                    self.assertEqual(crt.call_args.kwargs["order_bss"], commons is not None)
                    self.assertEqual(crt.call_args.kwargs["no_icf"], opt is None)
                    self.assertEqual(crt.call_args.kwargs["root_order"], order)
                    self.assertEqual('"/INCLUDE:_setlocale"' in args, order is None)
                    staged = [out / "slots.obj"]
                    fallback = commons is not None and order == "callbacks"
                    self.assertEqual(generate.called, fallback)
                    self.assertEqual(any("commons.obj" in arg for arg in args), fallback)
                    if fallback:
                        staged.append(out / "native-crt/commons.obj")
                    if order == "natural":
                        roots.assert_not_called()
                        self.assertEqual([arg for arg in args if "/INCLUDE:" in arg], ['"/INCLUDE:_game"'])
                    else:
                        roots.assert_called_once_with({"schema": 1}, staged, order=order, before={},
                                                      plain_tail=False, code_refs=None)

    def test_only_verified_original_sdk_archives_allow_plain_crt_data(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            uuid, dx = root / "UUID.LIB", root / "DXGUID.LIB"
            uuid.touch()
            dx.touch()
            with (patch.object(link_diag.paths, "LIBDIR", root),
                  patch.object(link_diag.paths, "dxguid_override", return_value=None) as override,
                  patch("hybrid.Retail"), patch("native_sdk_guids.stage") as stage):
                stage.return_value = (uuid, dx)
                self.assertEqual(link_diag.sdk_libraries(root, True, False), ((uuid, dx), True))
                staged = root / "out" / uuid.name, root / "out" / dx.name
                stage.return_value = staged
                self.assertEqual(link_diag.sdk_libraries(root, True, True), (staged, False))
                stage.return_value = (dx,)
                self.assertEqual(link_diag.sdk_libraries(root, True, False), ((), False))
                override.return_value = dx
                self.assertEqual(link_diag.sdk_libraries(root, True, False), ((dx,), False))

    def test_retail_options_need_a_strict_link(self):
        for flag in ("--retail-debug", "--retail-imports", "--retail-link"):
            with self.subTest(flag=flag), patch("sys.stderr"), self.assertRaises(SystemExit):
                link_diag.main([flag])

    def test_archive_symbols_reads_first_linker_member(self):
        names = [b"_a", b"__imp__b@4"]
        body = struct.pack(">I", len(names)) + b"\0" * 4 * len(names) + b"\0".join(names) + b"\0"
        header = b"/".ljust(16) + b"0".ljust(12) + b"0".ljust(6) + b"0".ljust(6) + b"0".ljust(8)
        header += str(len(body)).encode().ljust(10) + b"`\n"
        with tempfile.TemporaryDirectory() as tmp:
            lib = Path(tmp) / "x.lib"
            lib.write_bytes(b"!<arch>\n" + header + body)
            self.assertEqual(link_diag.archive_symbols(lib), {"_a", "__imp__b@4"})

    def test_retail_object_order_follows_functions_without_a_module_table(self):
        objdir = Path("/o")
        objects = [objdir / name for name in ("src/_astar.obj", "src/asmdata/fastmathtab.obj",
                                              "src/wpaudio/audattr.obj")]
        rows = [{"address": 0x0040AD90, "symbol": "a", "source": "src/_astar.cpp"},
                {"address": 0x00401000, "symbol": "b", "source": "src/wpaudio/audattr.cpp"}]
        self.assertEqual(link_diag.retail_object_order(objdir, objects, rows),
                         [objects[2], objects[0], objects[1]])

    def test_data_only_run_keeps_compiler_order_of_code_and_is_idempotent(self):
        from coffgen import ObjectWriter

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "src").mkdir()
            left, source, surface, theater, right = [
                root / "src" / (name + ".obj") for name in ("_script", "_source", "_surface", "_theater", "_timer")]
            rows = []
            for path in (source, theater):
                writer = ObjectWriter()
                writer.sections.append((".rdata", 0x40300040, b"abcd", [path.stem], False))
                writer.sections.append((".data", 0xC0301040, b"Air\0", ["??_C@pool"], True))
                path.write_bytes(writer.build())
                rows.append((".rdata", 0x1000 + 4 * len(rows), 4, path.stem, "global", path.name))
            writer = ObjectWriter()
            writer.sections.extend([(".data", 0xC0100040, b"\1", ["_flag"], False),
                                    (".bss", 0xC0300080, bytes(4), ["_tile"], False)])
            surface.write_bytes(writer.build())
            rows.extend([(".data", 0x2000, 1, "_flag", "global", surface.name),
                         (".data", 0x4000, 4, "_tile", "bss", surface.name)])
            # The pooled strings in the two read-only inputs tie them to
            # the writable block. Object names alone no longer place a run.
            rows.extend([(".data", 0x1ffc, 4, "s", "string", source.name),
                         (".data", 0x2004, 4, "t", "string", theater.name)])
            anchors = []
            for sec, start, end, kind in ((".rdata", 0x1000, 0x1008, "global"),
                                          (".data", 0x1ffc, 0x2008, "global"),
                                          (".data", 0x4000, 0x4004, "bss")):
                anchors.extend([(sec, start - 4, 4, "left", kind, left.name),
                                (sec, end, 4, "right", kind, right.name)])
            original = [left, right, theater, source, surface]
            expected = [left, source, surface, theater, right]

            def order(objects, symbols=rows, code=(left, right), read=None):
                return link_diag.insert_data_objects(objects, code, {"symbols": symbols + anchors}, read)

            self.assertEqual(link_diag.insert_data_objects(original, {left, right},
                                                          {"symbols": rows}), original)
            self.assertEqual(order(original), expected)
            self.assertEqual(order(expected), expected)
            for objects in ([right, left, surface, source, theater], original[1:], original[:-1],
                            original + [root / surface.name], [left, root / "other.obj", *original[1:]]):
                self.assertEqual(order(objects), objects)
            self.assertEqual(order(original, code=(left, right, source)), original)
            self.assertEqual(order(original, read=lambda address, size: bytes(size)), original)
            for i, row in enumerate(rows):
                if row[4] != "string":
                    self.assertEqual(order(original, rows[:i] + rows[i+1:]), original)
            for extra in (rows[0], (".data", 0x4000, 4, "_other", "bss", "other.obj")):
                self.assertEqual(order(original, rows + [extra]), original)
            writer.sections.append((".text", 0x60300020, b"\xc3", ["_code"], False))
            surface.write_bytes(writer.build())
            self.assertEqual(order(original), original)

    def test_joined_storage_follows_references_and_rejects_opposite_orders(self):
        from coffgen import ObjectWriter

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            left, right, a, z = [root / (n + ".obj") for n in ("left", "right", "a", "z")]
            for path in (a, z):
                writer = ObjectWriter()
                writer.sections.extend([(".data", 0xC0300040, b"abcd", ["_d"], False),
                                        (".rdata", 0x40300040, b"efgh", ["_r"], False)])
                path.write_bytes(writer.build())
            original = [left, right, a, z]

            def order(other):
                rows = []
                for sec, base, sym, pair in ((".data", 100, "_d", (z, a)), (".rdata", 200, "_r", other)):
                    rows.extend((sec, base + i * 4, 4, sym, "global", path.name)
                                for i, path in enumerate([left, *pair, right]))
                return link_diag.insert_data_objects(original, {left, right}, {"symbols": rows[::-1]})

            self.assertEqual(order((z, a)), [left, z, a, right])
            self.assertEqual(order((a, z)), original)

    def test_empty_masm_contribution_can_still_align_the_following_data(self):
        from coffgen import ObjectWriter

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            left, empty, right, data = [root / (n + ".obj") for n in ("a", "b", "c", "tag")]
            writer = ObjectWriter()
            writer.sections.append((".data", 0xC0300040, b"abcd", ["tag"], False))
            data.write_bytes(writer.build())
            original = [left, empty, right, data]

            def order(flags, body=b""):
                writer = ObjectWriter()
                writer.sections.append((".data", flags, body, [], False))
                empty.write_bytes(writer.build())
                rows = [(".data", 0x100, 4, "pool", "string", left.name),
                        (".data", 0x104, 4, "tag", "global", data.name),
                        (".data", 0x110, 4, "next", "global", right.name)]
                return link_diag.insert_data_objects(original, {left, empty, right}, {"symbols": rows})

            self.assertEqual(order(0xC0300040), [left, empty, data, right])
            self.assertEqual(order(0xC0500040), [left, data, empty, right])
            self.assertEqual(order(0xC0300040, b"abcd"), original)

    def test_ambiguous_basename_needs_a_single_section_contributor(self):
        from coffgen import ObjectWriter

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "other").mkdir()
            left, right, data = [root / (n + ".obj") for n in ("a", "b", "data")]
            other = root / "other" / left.name
            writer = ObjectWriter()
            writer.sections.append((".data", 0xC0300040, b"abcd", ["value"], False))
            data.write_bytes(writer.build())
            left.write_bytes(writer.build())
            original = [other, left, right, data]
            rows = [(".data", 0x100, 4, "prev", "global", left.name),
                    (".data", 0x104, 4, "value", "global", data.name),
                    (".data", 0x108, 4, "next", "global", right.name)]

            def order():
                return link_diag.insert_data_objects(original, {other, left, right}, {"symbols": rows})

            self.assertEqual(order(), original)
            other.write_bytes(writer.build())
            self.assertEqual(order(), original)
            writer.sections.clear()
            writer.sections.append((".text", 0x60300020, b"\xc3", [], False))
            other.write_bytes(writer.build())
            self.assertEqual(order(), [other, left, data, right])

    def test_link_list_checks_interior_offsets_and_full_extent(self):
        from implib import _coff, _Names, _sym

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "src").mkdir()
            left, data, right = [root / "src" / (n + ".obj") for n in ("statbtn", "netports", "stats")]
            names = _Names()
            symbols = [_sym(names, "first", 0, 1, 2), _sym(names, "second", 8, 1, 2)]
            data.write_bytes(_coff([(".data", 0xC0300040, bytes(16), [])], symbols, bytes(names.table)))
            original = [left, right, data]

            def order(offset, size):
                rows = [(".data", 0xfc, 4, "prev", "global", left.name),
                        (".data", 0x100, 8, "first", "global", data.name),
                        (".data", 0x100 + offset, size, "second", "global", data.name),
                        (".data", 0x114, 4, "next", "global", right.name)]
                return link_diag.insert_data_objects(original, {left, right}, {"symbols": rows})

            self.assertEqual(order(8, 8), [left, data, right])
            for offset, size in [(4, 12), (12, 4), (8, 4), (8, 0)]:
                self.assertEqual(order(offset, size), original)

    def test_data_only_inference_requires_one_consistent_gap(self):
        from coffgen import ObjectWriter

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            left, mid, right, data, other = [root / (n + ".obj") for n in ("a", "b", "c", "x", "y")]
            writer = ObjectWriter()
            writer.sections.extend([(".data", 0xC0300040, b"abcd", ["_x"], False),
                                    (".bss", 0xC0300080, bytes(4), ["_b"], False)])
            data.write_bytes(writer.build())
            storage = [(".data", 100, 4, "_a", "global", left.name),
                       (".data", 104, 4, "_x", "global", data.name),
                       (".data", 108, 4, "_c", "global", right.name)]

            def order(before, after, objects, extra=()):
                rows = storage + [(".data", 200, 4, "_prev", "bss", before.name),
                                  (".data", 204, 4, "_b", "bss", data.name),
                                  (".data", 208, 4, "_next", "bss", after.name)]
                return link_diag.insert_data_objects(objects, {left, mid, right},
                                                     {"symbols": rows + list(extra)})

            original = [left, mid, right, data]
            expected = [left, mid, data, right]
            self.assertEqual(order(mid, right, original), expected)
            self.assertEqual(order(mid, right, expected), expected)
            for before, after in ((left, right), (right, mid), (other, right)):
                self.assertEqual(order(before, after, original), original)
            for endpoint in (left, mid, right, data):
                duplicate = original + [root / "sub" / endpoint.name]
                self.assertEqual(order(mid, right, duplicate), duplicate)
            conflict = [(".rdata", 300, 4, "_p", "global", mid.name),
                        (".rdata", 304, 4, "_y", "global", other.name),
                        (".rdata", 308, 4, "_q", "global", right.name)]
            self.assertEqual(order(mid, right, original + [other], conflict), original + [other])
            storage[0] = (".rdata", 100, 4, "_a", "global", left.name)
            self.assertEqual(order(mid, right, original), original)

    def test_data_layout_needs_a_placement(self):
        with tempfile.TemporaryDirectory() as tmp:
            self.assertIsNone(link_diag.data_layout_report(Path(tmp), Path(tmp), {}, Path(tmp) / "placement.json"))

    def test_data_layout_summary_lines(self):
        import contextlib
        import io
        import data_layout

        section = data_layout.measure([], 0, 0)
        data = {"sections": {".rdata": section},
                "initialisers": {"exact_slot": 1, "original_slots": 2, "in_order": 2, "linked_slots": 3,
                                 "linked_without_original_slot": ["a.obj:_$E2"]},
                "imports": {"found": 1, "functions": 1, "slot_exact": 0, "dll_order_equal": True,
                            "dlls_with_equal_function_order": 1, "dlls": 1},
                "import_thunks": {"exact": 0, "known": 1, "in_order": 1},
                "project_data_without_original_address": {".rdata": 2},
                "original_bytes_without_source": {".rdata": 8},
                "zero_fill_without_source": {".rdata": 2},
                "file_backed_gaps": {".rdata": {"bytes": 6, "nonzero": 2}},
                "headers": {"sections": {".rsrc": {"original": [0, 16, 16], "linked": None}}}}
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            link_diag.print_data_layout(data)
        text = out.getvalue()
        self.assertIn("data .rdata: 0/0 at their original offset", text)
        self.assertIn("1 with no original", text)
        self.assertIn(".rdata uncovered file-backed bytes: 6 (2 nonzero)", text)
        self.assertIn(".rdata uncovered virtual zero-fill bytes: 2", text)
        self.assertIn(".rsrc   original       16  linked        -", text)

        data["project_data_without_original_address"] = {}
        data["file_backed_gaps"][".rdata"].update(table_bytes={"imports": 4}, nonzero_outside_tables=1)
        data["file_backed_gaps"][".data"] = {"bytes": 4, "nonzero": 0, "linked_input_bytes": 4}
        data["zero_fill_without_source"][".data"] = 4
        data["bss_storage"] = {"input_bytes": 4, "unexplained_bytes": 0}
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            link_diag.print_data_layout(data)
        self.assertIn("unmeasured: 0 project data symbols", out.getvalue())
        self.assertIn("zero bytes inside verified linked inputs: 4", out.getvalue())
        self.assertIn("imports 4; nonzero bytes outside tables: 1", out.getvalue())
        self.assertIn("BSS storage: input_bytes 4, unexplained_bytes 0", out.getvalue())

    def test_wine_path(self):
        self.assertEqual(link_diag.wine_path("/x/y.obj"), "Z:\\x\\y.obj")
        self.assertEqual(link_diag.unix_object("Z:\\x\\y.obj", Path("/o")), "/x/y.obj")


if __name__ == "__main__":
    unittest.main()
