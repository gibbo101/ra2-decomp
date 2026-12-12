# SPDX-License-Identifier: MIT
"""Check that the native CRT ordering changes only COFF section names."""
import tempfile
import unittest
from pathlib import Path

from coffgen import ObjectWriter, REL_DIR32, REL_REL32, section_alignment, set_section_names
from crt_ident import archive_entries
from implib import DATA_RW4, _coff, write_archive
from imports_native import thunk_object
from native_crt import WritableBlock, noref_order_roots, runtime_alignments, stage, stage_writable, subsection_order
from test_crt_ident import obj_with_text


def fixture(root):
    runtime = root / "LIBCMT.LIB"
    runtime.write_bytes(write_archive("long-runtime-member.obj", [
        (obj_with_text(b"\xc3"), ["_f"]),
        (obj_with_text(b"\x90\xc3"), ["_unlisted"]),
    ]))
    imports = root / "KERNEL32.LIB"
    names = ["_First@0", "_Second@0"]
    imports.write_bytes(write_archive("KERNEL32.dll", [
        (thunk_object([names]), [*names, *("__imp_" + name for name in names)])
    ]))
    layout = {
        "schema": 1, "tail_start": "0x1000", "unnamed_thunks": 0,
        "sections": [{"library": runtime.name, "member": "long-runtime-member.obj",
                      "member_index": 0, "section": 1, "addr": "0x1010", "len": 1, "align": 16,
                      "comdat": False, "symbols": [["_f", 0]]}],
        "thunks": [{"addr": "0x0FFA", "name": "_Program@0"}, {"addr": "0x1000", "name": names[0]},
                   {"addr": "0x1006", "name": names[1]}],
    }
    return layout, [runtime], [imports]


class NativeCrtTests(unittest.TestCase):
    def check_archive(self, original, staged, names):
        archive = original.read_bytes()
        expected = bytearray(archive)
        entries = list(archive_entries(archive))
        for (_, start, end), name in zip(entries, names, strict=True):
            expected[start:end] = set_section_names(archive[start:end], {1: name})
        self.assertEqual(staged.read_bytes(), bytes(expected))

    def test_bss_tail_requires_the_retail_pointer_and_its_local_relocation(self):
        from coffgen import ObjectWriter, REL_DIR32, REL_REL32
        from native_crt import order_bss_tail

        def member(kind=REL_DIR32, target="_table", size=12):
            writer = ObjectWriter()
            writer.sections.append((".bss", 0xC0300080, bytes(size), ["_table"], False))
            writer.add_code_comdat(["_f"], 16, fill=0, relocs=[(5, target, kind)])
            return writer.build()

        def checked(body, base=0x7DAE9F, target=0xB78580):
            def read(site, width):
                self.assertEqual((site, width), (0x7DAEA4, 4))
                return target.to_bytes(4, "little")

            return order_bss_tail(body, "crtmbox.obj", 0, {2: base}, read)

        self.assertEqual(checked(member()), {1: ".bss$00"})
        for raw in (member(REL_REL32), member(target="_f"), member(size=8)):
            with self.assertRaisesRegex(ValueError, "CRT BSS"):
                checked(raw)
        with self.assertRaisesRegex(ValueError, "CRT BSS pointer"):
            checked(member(), base=0x7DAEA0)
        with self.assertRaisesRegex(ValueError, "CRT BSS pointer"):
            checked(member(), target=0xB78584)

    def test_crt_commons_have_no_file_payload_and_keep_their_alignment(self):
        from coff import CoffObject
        from native_crt_common import common_definitions, zero_fill

        raw = zero_fill([(0x1000, 4, "_a"), (0x1010, 12, "_b"), (0x1020, 257, "_c")])
        obj = CoffObject(raw)
        self.assertEqual([(s.name, s.flags, len(s.data)) for s in obj.sections],
                         [(".bss$z00", 0xC0300080, 4), (".bss$z01", 0xC0500080, 12),
                          (".bss$z02", 0xC0600080, 257)])
        self.assertEqual([(s.name, s.section, s.type) for s in obj.symbols if s.storage == 2],
                         [("_a", 1, 0), ("_b", 2, 0), ("_c", 3, 0)])
        for i in range(3):
            self.assertEqual(raw[40 + i * 40:44 + i * 40], bytes(4))
        self.assertIsNone(common_definitions([], None, None))
        with self.assertRaisesRegex(ValueError, "spacing"):
            zero_fill([(0x1000, 4, "_a"), (0x1004, 12, "_b")])
        with self.assertRaisesRegex(ValueError, "incomplete"):
            common_definitions([], None, {"symbols": [(".data", 0xB78820, 4, "_a", "bss", "a.obj")]})

    def test_order_preserves_archives_and_grouped_thunk_relocations(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            layout, runtime, imports = fixture(root)
            after_runtime, after_imports = stage(layout, runtime, imports, root / "ordered")
            self.check_archive(runtime[0], after_runtime[0], [".text$02", ".text$lz"])
            self.check_archive(imports[0], after_imports[0], [".text$00"])

    def test_retains_crt_phases_but_orders_callbacks_by_retail_slot(self):
        from native_crt import stage_runtime

        groups = [(".CRT$XIC", 0x815DAC, "BCD", ["___onexitinit", "___initstdio", "___initmbctable"]),
                  (".CRT$XPX", 0x815DC4, "WXY", ["___endstdio", "__rmtmp", "___termcon"])]
        expected, rows, slots, members, labels = [], [], {}, [], {}
        for group, base, suffixes, symbols in groups:
            for i, symbol in enumerate(symbols):
                index = len(rows)
                address = 0x401000 + 16 * index
                writer = ObjectWriter()
                writer.add_code_comdat([symbol], 1)
                writer.sections.append((group, DATA_RW4, bytes(4), [], False, [(0, symbol, REL_DIR32)]))
                body = writer.build()
                members.append((body, [symbol]))
                rows.append(dict(library="LIBCMT.LIB", member="callbacks.obj", member_index=index,
                                 section=1, addr=hex(address), len=1, align=16,
                                 comdat=True, symbols=[[symbol, 0]]))
                labels[address] = f".text$0{index}"
                expected.append(set_section_names(body, {1: labels[address], 2: group[:-1] + suffixes[i]}))
                slots[base + 4 * i] = address.to_bytes(4, "little")

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive, out = root / "LIBCMT.LIB", root / "ordered"
            out.mkdir()
            archive.write_bytes(write_archive("callbacks.obj", members))
            def read(a, size):
                return slots[a][:size]

            staged = stage_runtime(archive, out, rows, labels, {}, read_retail=read, order_crt=True).read_bytes()
            self.assertEqual([staged[start:end] for _, start, end in archive_entries(staged)], expected)
            slots[0x815DAC] = slots[0x815DB0]
            with self.assertRaisesRegex(ValueError, "retail slot"):
                stage_runtime(archive, out, rows, labels, {}, read_retail=read, order_crt=True)

    def test_crt_callback_requires_one_direct_relocation_to_the_selected_function(self):
        from native_crt import order_callbacks

        for kind, addend, target in ((REL_REL32, 0, "_f"), (REL_DIR32, 1, "_f"), (REL_DIR32, 0, "_g")):
            with self.subTest(kind=kind, addend=addend, target=target):
                writer = ObjectWriter()
                writer.add_code_comdat(["_f", "_g"], 1)
                writer.sections.append((".CRT$XPX", DATA_RW4, addend.to_bytes(4, "little"), [], False,
                                        [(0, target, kind)]))
                message = "callback section" if addend else "callback relocation"
                with self.assertRaisesRegex(ValueError, message):
                    order_callbacks(writer.build(), {".CRT$XPX": ("_f", 1, ".CRT$XPY")})

    def test_callback_labels_require_full_initializer_span(self):
        from native_crt import complete_initializer_span

        with tempfile.TemporaryDirectory() as tmp:
            first, last = Path(tmp) / "a.obj", Path(tmp) / "b.obj"
            first.write_bytes(_coff([(".CRT$XCU", DATA_RW4, bytes(3943 * 4), [])], []))
            last.write_bytes(_coff([(".CRT$XCU", DATA_RW4, bytes(4), [])], []))
            self.assertFalse(complete_initializer_span([first]))
            self.assertTrue(complete_initializer_span([first, last]))
            self.assertFalse(complete_initializer_span([first, last, last]))

    def test_writable_order_keeps_payload_and_checks_the_retail_bytes(self):
        body = _coff([(".data", DATA_RW4, b"abcd", [])], [])
        block = WritableBlock("copy.obj", 1, 0x1010, 4, 0x1008, 16, ".data$00")
        names = {}
        changed = stage_writable(body, "copy.obj", [block], names, lambda _, size: b"abcd"[:size])
        self.assertEqual(names, {1: ".data$00"})
        self.assertEqual(section_alignment(changed, 1), 16)
        # Only the section alignment field changes at this stage.
        self.assertEqual(changed[:56] + changed[60:], body[:56] + body[60:])
        with self.assertRaisesRegex(ValueError, "payload differs"):
            stage_writable(body, "copy.obj", [block], {}, lambda _, size: bytes(size))

    def test_runtime_alignment_requires_the_original_int3_fill(self):
        rows = [
            {"addr": "0x100A", "len": 23, "symbols": [["_abort", 0]]},
            {"addr": "0x1030", "library": "COMSUPP.LIB", "symbols": [["?_com_issue_error@@YGXJ@Z", 0]]},
        ]

        def read_fill(start, size):
            self.assertEqual((start, size), (0x1021, 15))
            return b"\xcc" * size

        self.assertEqual(runtime_alignments(rows, read_fill), {0x1030: 16})
        with self.assertRaisesRegex(ValueError, "unexpected alignment"):
            runtime_alignments(rows, lambda _, size: b"\x90" * size)

    def test_noref_roots_require_the_verified_crt_members(self):
        startup = {"library": "LIBCMT.LIB", "member": r"build\intel\wincrt0.obj",
                   "addr": "0x007cd80f", "symbols": [["_WinMainCRTStartup", 0]]}
        locale = {"library": "LIBCMT.LIB", "member": r"build\intel\w_map.obj",
                  "addr": "0x007da2b6", "symbols": [["___crtLCMapStringW", 0]]}
        self.assertEqual(noref_order_roots({"sections": [locale, startup]}),
                         ("_WinMainCRTStartup", "___crtLCMapStringW"))
        self.assertEqual(noref_order_roots({"sections": [startup]}), ())
        self.assertEqual(noref_order_roots({"sections": [startup, {**locale, "member": "a_map.obj"}]}), ())

    def test_stale_member_or_thunk_layout_is_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            layout, runtime, imports = fixture(root)
            layout["sections"][0]["len"] = 2
            with self.assertRaisesRegex(ValueError, "does not match archive section"):
                stage(layout, runtime, imports, root / "ordered")
            layout["sections"][0]["len"] = 1
            layout["thunks"][2]["addr"] = "0x1007"
            with self.assertRaisesRegex(ValueError, "CRT import thunk layout differs"):
                stage(layout, runtime, imports, root / "ordered")
            layout["thunks"][2]["addr"] = "0x1000"
            with self.assertRaisesRegex(ValueError, "invalid CRT tail order"):
                subsection_order(layout)


if __name__ == "__main__":
    unittest.main()
