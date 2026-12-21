# SPDX-License-Identifier: MIT
"""Check native CRT archive staging and retention order."""
import tempfile
import unittest
from pathlib import Path

from coffgen import section_alignment, set_section_names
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
        (thunk_object([names], section=".text$00"), [*names, *("__imp_" + name for name in names)])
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

    def test_retained_bss_reconciles_local_and_external_pointers(self):
        from coff import Reloc, Section, Symbol, REL_DIR32, REL_REL32, STORAGE_EXTERNAL
        from native_crt_bss import section_bases

        key = ("libcmt.lib", 12, 3)
        blocks = {key: (8, 4)}
        exports = {"_end": (key, 4)}
        local = Symbol(0, "_base", 0, 3, 0, STORAGE_EXTERNAL)
        external = Symbol(1, "_end", 0, 0, 0, STORAGE_EXTERNAL)
        site = ("libcmt.lib", 12, Section(1, ".text", bytes(4), 0), 0x1000, Reloc(0, 0, REL_DIR32), local)

        def resolve(target=0x2008, addend=4, kind=REL_DIR32, address=0x1010):
            source = Section(1, ".text", addend.to_bytes(4, "little"), 0)
            second = ("libcmt.lib", 20, source, address, Reloc(0, 1, kind), external)

            def read(pointer, size):
                return {0x1000: 0x2000, 0x1010: target}[pointer].to_bytes(size, "little")

            return section_bases(blocks, exports, [site, second], read)

        self.assertEqual(resolve(), ({key: 0x2000}, {0x1000, 0x1010}))
        with self.assertRaisesRegex(ValueError, "conflicting"):
            resolve(target=0x2007)
        with self.assertRaisesRegex(ValueError, "conflicting"):
            resolve(target=0x2009, addend=5)
        with self.assertRaisesRegex(ValueError, "invalid"):
            resolve(kind=REL_REL32)
        with self.assertRaisesRegex(ValueError, "invalid"):
            resolve(address=0x1000)

    def test_retained_bss_uses_only_a_unique_slot_for_the_unreferenced_member(self):
        from native_crt_bss import order_blocks

        blocks = {"first": (4, 4), "orphan": (4, 4), "next": (4, 8), "last": (4, 4)}
        anchors = {"last": 0x100C, "first": 0x1000, "next": 0x1008}
        self.assertEqual(order_blocks(blocks, anchors, "orphan", 0x1000, 0x1010),
                         ["first", "orphan", "next", "last"])
        with self.assertRaisesRegex(ValueError, "no unique"):
            order_blocks(blocks, anchors, "orphan", 0x1000, 0x1013)
        with self.assertRaisesRegex(ValueError, "incomplete"):
            order_blocks(blocks, {"first": 0x1000}, "orphan", 0x1000, 0x1010)
        # Two four-byte alignment gaps would both fit the unreferenced definition.
        blocks["last"] = (4, 8)
        anchors["last"] = 0x1010
        with self.assertRaisesRegex(ValueError, "no unique"):
            order_blocks(blocks, anchors, "orphan", 0x1000, 0x1014)

    def test_retained_bss_keeps_the_plain_prefix_before_setlocal(self):
        from native_crt_bss import ordered_suffix

        order = [("libcmt.lib", i, 2) for i in range(9)] + [("comsupp.lib", 1, 3)]
        locale = order[8]
        suffix = ordered_suffix(order, locale, keep_manifest=False)
        self.assertEqual(suffix, {"libcmt.lib": {8: {2: ".bss$08"}}, "comsupp.lib": {1: {3: ".bss$09"}}})
        full = ordered_suffix(order, locale, keep_manifest=True)
        self.assertEqual(len(full["libcmt.lib"]), 9)
        self.assertEqual(full["libcmt.lib"][0], {2: ".bss$00"})
        self.assertEqual(ordered_suffix(order, None, keep_manifest=False), full)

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
            self.check_archive(runtime[0], after_runtime[0], [".text$02", ".text"])
            self.check_archive(imports[0], after_imports[0], [".text$00"])

    def test_unmapped_code_keeps_its_subsection_and_untouched_library(self):
        from coffgen import ObjectWriter

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            layout, runtime, imports = fixture(root)
            writer = ObjectWriter()
            writer.add_code_comdat(["_f"], 1)
            writer.add_code_comdat(["_other"], 2, section=".text$x")
            member = layout["sections"][0]
            member["comdat"] = True
            runtime[0].write_bytes(write_archive(member["member"], [(writer.build(), ["_f", "_other"])]))
            other = root / "LIBCPMT.LIB"
            other.write_bytes(write_archive("unused.obj", [(obj_with_text(b"\xc3"), ["_f"])]))
            ordered = root / "ordered"
            staged, _ = stage(layout, [*runtime, other], imports, ordered)
            self.check_archive(runtime[0], staged[0], [".text$02"])
            self.assertEqual(staged[1], other)
            self.assertFalse((ordered / other.name).exists())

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

    def test_writable_prefix_follows_archive_extraction(self):
        from native_crt import writable_blocks

        path = Path(__file__).resolve().parents[2] / "data/native_crt_writable.csv"
        for common, keep, count, first in ((True, False, 11, "wincrt0.obj"), (True, True, 2, "pow.obj"),
                                           (False, False, 0, "typinfo.obj"), (False, True, 0, "typinfo.obj")):
            with self.subTest(common=common, keep=keep):
                layout = writable_blocks(path, lambda _, size: bytes(size), common_layout=common,
                                         root_order="callbacks" if keep else None)
                blocks = sorted((b for lib in layout.values() for b in lib.values()), key=lambda b: b.address)
                self.assertEqual(len(blocks), 55)
                self.assertEqual(blocks[count].member, first)
                self.assertEqual([b.member for b in blocks if b.align_plain],
                                 ["fpinit.obj"] if common and keep else [])
                self.assertTrue(all(b.subsection == ".data" for b in blocks[:count]))
                groups = {}
                for index, block in enumerate(blocks[count:], count):
                    expected = groups.setdefault(block.member, f".data${index:02x}")
                    self.assertEqual(block.subsection, expected)

    def test_console_data_shares_one_group_after_comsupp(self):
        from native_crt import writable_blocks

        path = Path(__file__).resolve().parents[2] / "data/native_crt_writable.csv"
        layout = writable_blocks(path, lambda _, size: bytes(size), common_layout=True, root_order="address")
        grouped = [b for lib in layout.values() for b in lib.values() if b.subsection != ".data"]
        self.assertEqual([b.member for b in grouped], ["getch.obj", "initcon.obj"])
        self.assertEqual(grouped[0].subsection, grouped[1].subsection)

    def test_plain_fpinit_can_keep_its_name_and_gain_alignment(self):
        body = _coff([(".data", DATA_RW4, b"abcd", [])], [])
        block = WritableBlock("fpinit.obj", 1, 0x1010, 4, 0x1008, 16, ".data", align_plain=True)
        names = {}
        changed = stage_writable(body, "fpinit.obj", [block], names, lambda *_: b"abcd")
        self.assertEqual(names, {})
        self.assertEqual(section_alignment(changed, 1), 16)
        self.assertEqual(changed[:56] + changed[60:], body[:56] + body[60:])

    def test_plain_writable_block_is_verified_without_realigning_it(self):
        body = _coff([(".data", DATA_RW4, b"abcd", [])], [])
        block = WritableBlock("copy.obj", 1, 0x1010, 4, 0x1008, 16, ".data")
        names = {}
        self.assertEqual(stage_writable(body, "copy.obj", [block], names, lambda *_: b"abcd"), body)
        self.assertEqual(names, {})
        with self.assertRaisesRegex(ValueError, "payload differs"):
            stage_writable(body, "copy.obj", [block], {}, lambda *_: b"FAIL")
        with self.assertRaisesRegex(ValueError, "spacing"):
            stage_writable(body, "copy.obj", [block._replace(address=0x1020)], {}, lambda *_: b"abcd")

    def test_diagnostic_code_groups_follow_contiguous_sections_in_one_member(self):
        from native_crt import group_member_code

        def row(addr, number, member=1, library="a.lib", align=1):
            return dict(addr=hex(addr), section=number, member_index=member,
                        library=library, align=align, len=2)

        rows = [row(0, 1), row(2, 3), row(4, 9), row(8, 10), row(10, 11, member=2),
                row(12, 12, member=2, library="b.lib"), row(14, 13, align=2),
                row(16, 14), row(18, 1)]
        labels = {int(r["addr"], 16): i for i, r in enumerate(rows)}
        group_member_code(rows[::-1], labels)
        self.assertEqual(list(labels.values()), [0, 0, 0, 3, 4, 5, 6, 7, 8])

    def test_plain_tail_archives_program_imports_and_groups_contiguous_late_jumps(self):
        from native_crt import retained_symbols

        with tempfile.TemporaryDirectory() as tmp:
            layout, _, _ = fixture(Path(tmp))
        layout["thunks"].insert(0, dict(addr="0x1020", name="_Last@0"))
        _, thunks, _ = subsection_order(layout, plain_tail=True)
        self.assertEqual(thunks, {"_Program@0": (0xFFA, ".text"), "_First@0": (0x1000, ".text$00"),
                                  "_Second@0": (0x1006, ".text$00"), "_Last@0": (0x1020, ".text$03")})
        self.assertEqual(retained_symbols(layout, [], order="address", plain_tail=True),
                         ["_Program@0", "_First@0", "_Second@0", "_f", "_Last@0"])
        for addr, name in (("0x0FFA", "_Other@0"), ("0x0FF4", "_Last@0")):
            bad = dict(layout, thunks=[*layout["thunks"], dict(addr=addr, name=name)])
            with self.assertRaisesRegex(ValueError, "invalid CRT tail order"):
                subsection_order(bad, plain_tail=True)

    def test_natural_tail_needs_no_import_or_runtime_subsections(self):
        with tempfile.TemporaryDirectory() as tmp:
            layout, _, _ = fixture(Path(tmp))
        _, thunks, labels = subsection_order(layout, plain_tail=True, natural=True)
        self.assertEqual(set(thunks), {"_Program@0", "_First@0", "_Second@0"})
        self.assertIsNone(labels)
        self.assertEqual({group for _, group in thunks.values()}, {".text"})

    def test_verification_cannot_rewrite_a_runtime_member(self):
        from native_crt import write_archive

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            _, (runtime,), _ = fixture(root)
            output = root / "staged.lib"
            self.assertEqual(write_archive(runtime, output, lambda i, n, body: body, verify_only=True), runtime)
            with self.assertRaisesRegex(ValueError, "unmodified runtime member"):
                write_archive(runtime, output, lambda i, n, body: body[::-1], verify_only=True)
            self.assertFalse(output.exists())

    def test_plain_comsupp_run_stops_at_a_gap(self):
        from native_crt import archive_code_order

        rows = [dict(addr=hex(addr), library="comsupp.lib", member_index=i, section=1, len=4)
                for i, addr in enumerate((16, 20, 32, 36))]
        labels = {addr: str(addr) for addr in (16, 20, 32, 36)}
        archive_code_order(rows, labels, 16)
        self.assertEqual(list(labels.values()), [".text", ".text", "32", "32"])

    def test_late_code_groups_stop_at_alignment_gaps(self):
        from native_crt import archive_code_order

        rows = [dict(addr=hex(addr), library="LIBCMT.LIB", member_index=i, section=1, len=4)
                for i, addr in enumerate((4, 8, 16, 20))]
        labels = {addr: str(addr) for addr in (4, 8, 16, 20)}
        archive_code_order(rows[::-1], labels, 4)
        self.assertEqual(list(labels.values()), ["4", "4", "16", "16"])

    def test_archive_code_order_separates_libraries_and_checks_member_order(self):
        from native_crt import archive_code_order

        rows = [dict(addr=hex(i), library=library, member_index=member, section=section, len=1)
                for i, (library, member, section) in enumerate([
                    ("LIBCMT.LIB", 8, 1), ("LIBCMT.LIB", 8, 3),
                    ("COMSUPP.LIB", 2, 3), ("COMSUPP.LIB", 1, 2),
                    ("LIBCMT.LIB", 7, 2), ("LIBCMT.LIB", 7, 4), ("LIBCMT.LIB", 5, 1)])]
        labels = {i: f".text${i}" for i in range(len(rows))}
        archive_code_order(rows[::-1], labels, 2)
        self.assertEqual(list(labels.values()),
                         [".text", ".text", ".text", ".text", ".text$4", ".text$4", ".text$4"])
        with self.assertRaisesRegex(ValueError, "before COMSUPP"):
            archive_code_order(rows, labels, 3)
        rows[-1]["member_index"] = 8
        with self.assertRaisesRegex(ValueError, "member order"):
            archive_code_order(rows, labels, 2)
        rows[-1]["member_index"] = 7
        with self.assertRaisesRegex(ValueError, "member order"):
            archive_code_order(rows, labels, 2)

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

    def test_collect_only_verified_crt_code_references(self):
        from native_crt import RuntimeReferences, stage_runtime

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            layout, (runtime,), _ = fixture(root)
            row, = layout["sections"]
            row["len"] = 4
            for kind, expected in ((0x14, {"_callee"}), (6, {"_callee"}), (7, set())):
                raw = obj_with_text(bytes(4), [0], "_callee", kind)
                runtime.write_bytes(write_archive(row["member"], [(raw, ["_f"])]))
                refs = RuntimeReferences()
                stage_runtime(runtime, root, [row], None, {}, code_refs=refs)
                self.assertEqual(refs.edges, {"_f": expected})

    def test_runtime_vtable_follows_only_an_uncontested_library_default(self):
        from coff import CoffObject
        from native_crt import RuntimeReferences, data_references
        from test_verify_vtable import coff_weak_alias

        weak = "??_EThing@@UAEPAXI@Z"
        target = "??_GThing@@UAEPAXI@Z"

        def edges(*records, objects=(), exports=()):
            refs = RuntimeReferences()
            for record in records:
                obj = CoffObject(record)
                refs.collect_defaults(record, obj)
                self.assertIn(weak, data_references(obj, refs.edges))
            refs.resolve_defaults(objects, exports)
            return refs.edges

        body = coff_weak_alias(characteristics=2)
        self.assertEqual(edges(body, body), {weak: {target}})
        self.assertEqual(edges(body, exports={weak}), {})
        self.assertEqual(edges(body, coff_weak_alias(characteristics=2, target_index=3)), {})
        self.assertEqual(edges(coff_weak_alias(characteristics=3)), {})
        self.assertEqual(edges(coff_weak_alias(characteristics=2, strong_same_name=True)), {})
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "strong.obj"
            path.write_bytes(coff_weak_alias(strong_same_name=True))
            self.assertEqual(edges(body, objects=[path]), {})

    def test_deferred_members_are_independent_across_archives(self):
        from native_crt import RuntimeReferences, implied_code_roots

        rows = [dict(library=lib, member_index=i, addr=hex(address + i), symbols=[[name, 0]])
                for lib, address, names in [("a.lib", 0, ["a", "b"]), ("b.lib", 2, ["c", "d"])]
                for i, name in enumerate(names)]
        refs = RuntimeReferences()
        refs.requests = {("a.lib", 0): ["b"], ("a.lib", 1): [],
                         ("b.lib", 0): ["d"], ("b.lib", 1): []}
        refs.edges = {"a": {"b"}, "b": set(), "c": set(), "d": set()}
        self.assertEqual(implied_code_roots(rows, refs, set("abcd")), {"b"})
        refs.edges["c"].add("d")
        self.assertEqual(implied_code_roots(rows, refs, set("abcd")), {"b", "d"})

    def test_runtime_data_follows_live_tables_and_callbacks(self):
        from coff import CoffObject
        from coffgen import ObjectWriter, REL_DIR32, SCN_LNK_COMDAT, SCN_LNK_REMOVE
        from native_crt import RuntimeReferences, data_references, implied_code_roots

        def table(key, target, section=".xdata$x", flags=SCN_LNK_COMDAT):
            obj = ObjectWriter()
            obj.sections.append((section, DATA_RW4 | flags, bytes(4), [key],
                                 bool(flags & SCN_LNK_COMDAT), [(0, target, REL_DIR32)]))
            return CoffObject(obj.build())

        references = RuntimeReferences()
        refs = references.edges = {"_entry": {"_table"}, "_handler": set(), "_unused": set(), "_end": set()}
        code = set(refs)
        rows = [dict(library="A.lib", member_index=0, addr=hex(i), symbols=[[name, 0]])
                for i, name in enumerate(refs)]
        self.assertEqual(data_references(table("_term", "_end", ".CRT$XPX", 0), refs), {"_end"})
        self.assertFalse(data_references(table("_removed", "_unused", ".data", SCN_LNK_REMOVE), refs))
        refs["_entry"].add("_end")
        data_references(table("_table", "_info"), refs)
        data_references(table("_info", "_handler"), refs)
        data_references(table("_dead", "_unused", ".rdata"), refs)
        self.assertEqual(implied_code_roots(rows, references, code), {"_end", "_handler"})
        data_references(table("_info", "_unused"), refs)
        self.assertEqual(implied_code_roots(rows, references, code), {"_end"})

    def test_defer_only_a_live_suffix_requested_in_member_and_symbol_order(self):
        from native_crt import RuntimeReferences, implied_code_roots

        code = ["_a", "_b", "_c", "_d", "_e"]
        rows = [dict(library="crt.lib", member_index=i, addr=hex(i), symbols=[[name, 0]])
                for i, name in enumerate(code)]
        refs = RuntimeReferences()
        refs.edges = {"_a": {"_c", "_d"}, "_b": {"_e"}, "_c": set(), "_d": set(), "_e": set()}
        refs.requests = {("crt.lib", i): [] for i in range(5)}
        refs.requests["crt.lib", 0] = ["_c", "_d"]
        refs.requests["crt.lib", 1] = ["_e"]
        self.assertEqual(implied_code_roots(rows[::-1], refs, set(code)), {"_c", "_d", "_e"})
        refs.requests["crt.lib", 0].reverse()
        self.assertEqual(implied_code_roots(rows, refs, set(code)), {"_d", "_e"})
        # A symbol table entry alone cannot retain an unreferenced function.
        refs.edges["_b"].clear()
        self.assertEqual(implied_code_roots(rows, refs, set(code)), set())

    def test_crt_references_keep_member_order_and_disconnected_cycles(self):
        from native_crt import RuntimeReferences, retained_symbols

        # Both members have index zero in their respective libraries.
        names = ["_a", "_b", "_c", "_d", "_e", "_f", "_g", "_h"]
        rows = [dict(library="A.lib" if i < 3 else "B.lib", member_index=0,
                     addr=hex(0x1000 + i), symbols=[[name, 0]]) for i, name in enumerate(names)]
        layout = dict(schema=1, tail_start="0x1000", unnamed_thunks=0,
                      sections=rows[::-1], thunks=[])
        refs = RuntimeReferences()
        refs.edges = {"_a": {"_b"}, "_b": {"_d", "_c"}, "_c": {"_b"}, "_d": set(),
                      "_e": {"_f"}, "_f": {"_e"}, "_g": {"_h"}, "_h": set()}
        self.assertEqual(retained_symbols(layout, [], order="address", plain_tail=True,
                                          code_refs=refs, before={"_d": ["_data"]}),
                         ["_a", "_data", "_e", "_f", "_g"])
        # With no other required root in B.lib, keep its first symbol
        # even though _b calls it. A.lib has the same member index.
        refs.edges["_d"] = {"_g"}
        self.assertEqual(retained_symbols(layout, [], order="address", plain_tail=True,
                                          code_refs=refs, before={"_d": ["_data"]}),
                         ["_a", "_data", "_d", "_e", "_f"])
        self.assertEqual(retained_symbols(layout, [], order="address", code_refs=refs), names)
        self.assertEqual(retained_symbols(layout, [], order="address", plain_tail=True), names)

    def test_callback_order_moves_whole_members_without_changing_retention(self):
        from native_crt import retained_symbols

        names = [("initcon", "___initconin"), ("initcon", "___termcon"), ("onexit", "_atexit"),
                 ("onexit", "___onexitinit"), ("_file", "___initstdio"), ("rmtmp", "__rmtmp")]
        rows = [dict(library="libcmt.lib", member=f"obj\\{member}.obj", addr=hex(0x1000 + i),
                     symbols=[[symbol, 0]]) for i, (member, symbol) in enumerate(names)]
        layout = dict(schema=1, tail_start="0x1000", unnamed_thunks=0, sections=rows, thunks=[])
        self.assertEqual(retained_symbols(layout, []), sorted(symbol for _, symbol in names))
        self.assertEqual(retained_symbols(layout, [], order="callbacks"),
                         ["___onexitinit", "_atexit", "___initstdio", "__rmtmp", "___initconin", "___termcon"])

    def test_address_order_merges_retained_thunks_and_sections(self):
        from native_crt import retained_symbols

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            layout, _, _ = fixture(root)
            program = root / "native-program-thunks.obj"
            program.write_bytes(thunk_object([["_Program@0"]]))
            layout["sections"].append(dict(addr="0x1002", symbols=[["_alias", 6], ["_Z", 1]]))
            self.assertEqual(retained_symbols(layout, [program], order="address"),
                             ["_Program@0", "_First@0", "_Z", "_Second@0", "_f"])
            layout["thunks"].pop(0)
            with self.assertRaisesRegex(ValueError, "missing from retail layout"):
                retained_symbols(layout, [program], order="address")

    def test_data_only_members_precede_the_next_code_member(self):
        from native_crt import retained_symbols
        from native_crt_bss import data_only_roots

        a, b, c = [("libcmt.lib", index, 1) for index in range(3)]
        exports = {a: "_first", b: "_second"}
        before = data_only_roots([a, (*a[:2], 2), b, c], {c[:2]: "_f"}, exports)
        self.assertEqual(before, {"_f": ["_first", "_second"]})
        with tempfile.TemporaryDirectory() as tmp:
            layout, _, _ = fixture(Path(tmp))
            self.assertEqual(retained_symbols(layout, [], order="address", before=before),
                             ["_First@0", "_Second@0", "_first", "_second", "_f"])
            with self.assertRaisesRegex(ValueError, "missing CRT data anchor"):
                retained_symbols(layout, [], order="address", before={"_missing": ["_first"]})
        with self.assertRaisesRegex(ValueError, "missing following"):
            data_only_roots([a, b], {}, exports)
        with self.assertRaisesRegex(ValueError, "missing CRT data-only export"):
            data_only_roots([a, c], {c[:2]: "_f"}, {})

    def test_only_verified_same_archive_data_tail_is_implicit(self):
        from coff import CoffObject, REL_DIR32
        from native_crt_bss import referenced_data_tail

        obj = CoffObject(obj_with_text(bytes(4), [0], "_table", REL_DIR32))
        source = obj.sections[0]
        rel, = source.relocs
        records = {(1, 1): WritableBlock("table.obj", 1, 0x1000, 4, 0, 4, ".data")}
        key = ("a.lib", 1, 1)

        def tail(lib, address):
            pointers = [(lib, 0, source, 0x500, rel, obj.by_index[rel.symbol])]
            return referenced_data_tail(records, "a.lib", {key: "_table"}, pointers,
                                        lambda va, size: address.to_bytes(size, "little"))

        self.assertEqual(tail("a.lib", 0x1000), key)
        self.assertIsNone(tail("b.lib", 0x1000))
        self.assertIsNone(tail("a.lib", 0x1004))
        records[2, 1] = WritableBlock("next.obj", 1, 0x1004, 4, 0, 4, ".data")
        self.assertIsNone(tail("a.lib", 0x1000))

    def test_address_order_places_writable_data_through_comraise(self):
        from native_crt import writable_blocks

        path = Path(__file__).resolve().parents[2] / "data/native_crt_writable.csv"
        layout = writable_blocks(path, lambda _, size: bytes(size), common_layout=True, root_order="address")
        blocks = sorted((b for lib in layout.values() for b in lib.values()), key=lambda b: b.address)
        self.assertEqual([b for b in blocks if b.subsection == ".data"], blocks[:53])
        self.assertFalse(any(b.align_plain for b in blocks))
        self.assertEqual([b.member for b in blocks[52:]], ["comraise.obj", "getch.obj", "initcon.obj"])

        layout = writable_blocks(path, lambda _, size: bytes(size), common_layout=True, root_order="natural")
        self.assertEqual({b.subsection for lib in layout.values() for b in lib.values()}, {".data"})
        self.assertFalse(any(b.align_plain for lib in layout.values() for b in lib.values()))

    def test_natural_extraction_requires_the_complete_data_layout(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            layout, runtime, imports = fixture(root)
            with self.assertRaisesRegex(ValueError, "complete data layout"):
                stage(layout, runtime, imports, root / "ordered", root_order="natural")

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
