# SPDX-License-Identifier: MIT
"""WinASM alignment and LINK COMDAT ordering."""

from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from coff import CoffObject
from coffgen import ObjectWriter, SCN_LNK_COMDAT, section_alignment, set_alignment
from comdatize import comdatize
from implib import DATA_RW4, _coff
from test_comdatize import grouped_object
import winasm_order
from winasm_order import align_code, mmx_order


class WinasmOrderTests(unittest.TestCase):
    def test_link_order_keeps_the_longest_ordered_mmx_suffix(self):
        keys = ["_Adjust_Color_565", "_MMX_Brighten_Color_565", "_Draw_Voxel_Regular_Normals_ASM",
                "_Draw_Voxel_Regular_UNUSED_ASM", "__Int3"]
        catalogue = {keys[i]: {"address": i * 64} for i in reversed(range(len(keys)))}
        catalogue["_Asm_Interpolate"] = {"address": 321}

        def group(*indices):
            writer = ObjectWriter()
            for index in indices:
                writer.add_code_comdat([keys[index]], 16)
            return writer.build()

        prefix = ["Adjust_Color_565", "MMX_Brighten_Color_565", "Draw_Voxel_Regular_Normals_ASM"]
        self.assertEqual(mmx_order(catalogue, [group(0, 1, 3, 4), group(2)]), prefix)
        # Older incremental builds split Int3 before the unused voxel code.
        self.assertEqual(mmx_order(catalogue, [group(0, 1, 4, 3), group(2)]),
                         prefix + ["Draw_Voxel_Regular_UNUSED_ASM"])
        self.assertEqual(mmx_order(catalogue, [group(0, 1), group(2, 3, 4)]), [])
        with self.assertRaisesRegex(ValueError, "missing MMX"):
            mmx_order(catalogue, [group(0, 1, 3, 4)])
        with self.assertRaisesRegex(ValueError, "duplicate MMX"):
            mmx_order(catalogue, [group(0, 1, 3, 4), group(2, 3)])

    def test_line_buffers_use_staged_code_and_only_commit_after_both_neighbours_match(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            prev, audio, source = (root / name for name in ("soscodec.obj", "vqa_sos.obj", "winasm.obj"))
            objects = [prev, audio, source]
            code = _coff([(".data", DATA_RW4, bytes(12), [])], [])
            table = _coff([(".data", DATA_RW4, bytes(9056), [])], [])
            staged = {source: code, prev: _coff([(".data", DATA_RW4, bytes(9060), [])], [])}

            def place():
                return winasm_order.move_line_buffers(objects, source, staged, lambda _, size: bytes(size), [])

            with patch.object(winasm_order, "space_tables", return_value=b"expanded") as expand:
                audio.write_bytes(code)
                self.assertEqual(place(), objects)
                self.assertEqual(staged[source], code)
                self.assertNotIn(audio, staged)
                audio.write_bytes(table)
                self.assertEqual(place(), [prev, source, audio])
                self.assertIs(expand.call_args.args[0], code)
                self.assertEqual(staged[source], b"expanded")
                self.assertEqual(staged[audio], set_alignment(table, 1, 16))
                self.assertEqual(audio.read_bytes(), table)
                self.assertEqual(list(root.iterdir()), [audio])

    def test_keeps_split_alignment_and_checks_code(self):
        raw = set_alignment(comdatize(grouped_object(b"\xc3"))[0], 2, 8)
        self.assertIs(align_code(raw, "_routine", 0x200, None, lambda a, n: b"\xc3"), raw)
        with self.assertRaisesRegex(ValueError, "code extent"):
            align_code(raw, "_routine", 0x200, None, lambda a, n: b"\xcc")
        with self.assertRaisesRegex(ValueError, "invalid alignment"):
            align_code(raw, "_routine", 0x204, None, lambda a, n: b"\xc3")

    def test_page_alignment_is_limited_by_the_group_address(self):
        raw = set_alignment(comdatize(grouped_object(b"\xc3"))[0], 2, 4096)
        for address, expected in [(0x7DE200, 512), (0x7DF7C0, 64), (0x7E0001, 1), (0x800000, 4096)]:
            staged = align_code(raw, "_routine", address, None, lambda a, n: b"\xc3")
            self.assertEqual(staged, set_alignment(raw, 2, expected))

    def test_vqa_split_is_aligned_before_runtime_staging(self):
        entry = "_OLD_VQA_LCW_Uncompress"
        writer = ObjectWriter()
        writer.add_code_comdat([entry], 1, align=2, fill=b"\xc3")
        raw = writer.build()
        staged = align_code(raw, entry, 0x7C8110, 16, lambda a, n: b"\xc3")
        self.assertEqual(staged, set_alignment(raw, 1, 16))
        with self.assertRaisesRegex(ValueError, "split VQA"):
            align_code(staged, entry, 0x7C8110, 16, lambda a, n: b"\xc3")

    def test_stale_voxel_object_would_align_the_import_run(self):
        from coffgen import rename_symbols

        entry = "_Draw_Voxel_Regular_Normals_ASM"
        raw, _ = rename_symbols(comdatize(grouped_object())[0], {"_routine": entry})
        with self.assertRaisesRegex(ValueError, "rebuild"):
            align_code(raw, entry, 0x7DF7C0, None, lambda a, n: bytes(n))

    def test_alignment_preserves_the_mmx_section_name(self):
        raw = grouped_object(b"\xc3").replace(b"_routine", b"__Int3\0\0")
        staged = align_code(comdatize(raw)[0], "__Int3", 0, 16, lambda a, n: b"\xc3")
        self.assertEqual(CoffObject(staged).sections[1].name, ".text$mmx")
        self.assertEqual(section_alignment(staged, 2), 16)

    def test_only_ordered_mmx_code_needs_a_key(self):
        raw = grouped_object(b"\xc3").replace(b"_routine", b"__Int3\0\0")
        for ordered in (False, True):
            out = align_code(raw, "__Int3", 0, 16, lambda a, n: b"\xc3", ordered=ordered)
            self.assertEqual(bool(CoffObject(out).sections[1].flags & SCN_LNK_COMDAT), ordered)
            self.assertEqual(out, comdatize(raw)[0] if ordered else raw)

    def test_discards_proved_trailing_masm_alignment_nop(self):
        writer = ObjectWriter()
        fill = bytes.fromhex("8da42400000000")
        writer.add_code_comdat(["_routine"], 8, fill=b"\xc3" + fill)
        retail = b"\xc3" + b"\xcc" * len(fill)

        def read_retail(address, size):
            return retail[address:address + size]

        staged = align_code(writer.build(), "_routine", 0, 16, read_retail, 1, fill)
        self.assertEqual(CoffObject(staged).sections[0].data, b"\xc3")
        with self.assertRaisesRegex(ValueError, "unproved assembler fill"):
            align_code(writer.build(), "_routine", 0, 16, read_retail, 1, b"\x90" * len(fill))

    def test_rejects_a_mismatched_contribution(self):
        writer = ObjectWriter()
        writer.add_code_comdat(["__Int3"], 1, fill=b"\xc3")
        with self.assertRaisesRegex(ValueError, "MMX contribution"):
            align_code(writer.build(), "__Int3", 0, 16, lambda a, n: b"\xc3")
