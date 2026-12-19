# SPDX-License-Identifier: MIT
"""WinASM alignment and LINK COMDAT ordering."""

import unittest

from coff import CoffObject
from coffgen import ObjectWriter, section_alignment, set_alignment
from comdatize import comdatize
from test_comdatize import grouped_object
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

    def test_alignment_preserves_the_mmx_section_name(self):
        raw = grouped_object(b"\xc3").replace(b"_routine", b"__Int3\0\0")
        staged = align_code(comdatize(raw)[0], "__Int3", 0, 16, lambda a, n: b"\xc3")
        self.assertEqual(CoffObject(staged).sections[1].name, ".text$mmx")
        self.assertEqual(section_alignment(staged, 2), 16)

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
