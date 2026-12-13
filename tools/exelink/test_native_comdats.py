# SPDX-License-Identifier: MIT
"""Check native COMDAT ordering without rewriting code or relocation indices."""
import struct
import unittest
from unittest.mock import patch

from coff import CoffObject
from coffgen import ObjectWriter, REL_REL32, read_symbols
from native_retire import discard
from native_comdats import UNUSED_WIN_NODES, order_groups, order_ownerdraw_tail, reorder


def fixture(unmatched=False, dependent=".debug$S", split_debug=False):
    first = b"\xe8\0\0\0\0\xc3\xcc\xcc"
    second = b"\x33\xc0\xc3" + b"\xcc" * 5
    writer = ObjectWriter()
    writer.add_code_comdat(["_second"], 8, align=8, fill=second)
    if split_debug:
        writer.sections.append((".rdata", 0x40300040, b"independent", [], False, ()))
    writer.sections.append((dependent, 0x42101040, b"debug", [], True, ()))
    if unmatched:
        writer.add_code_comdat(["_unknown"], 8, align=8)
    writer.add_code_comdat(["_first"], 8, align=8, fill=first, relocs=[(1, "_second", REL_REL32)])
    data = bytearray(writer.build())
    table, = struct.unpack_from("<I", data, 8)
    debug = next(index for index, name, *_ in read_symbols(data) if name == dependent)
    # This debug COMDAT follows _second, which starts in section 1.
    struct.pack_into("<HB", data, table + debug * 18 + 30, 1, 5)
    text = b"\xe8\x03\0\0\0\xc3\xcc\xcc" + second
    return bytes(data), text, {"_first": [(0x401000, 6)], "_second": [(0x401008, 3)]}


class NativeComdatTests(unittest.TestCase):
    def test_discard_removes_the_matching_undefined_declaration(self):
        from coffgen import CLASS_EXTERNAL, DT_FUNCTION
        from place_reconstructed import Object

        writer = ObjectWriter()
        writer.add_code_comdat(["_retired"], 8)
        writer.add_code_comdat(["_live"], 8)
        obj = Object(writer.build())
        obj.add_symbol("_retired", 0, 0, DT_FUNCTION, CLASS_EXTERNAL)
        result = CoffObject(discard(obj.build(), {1}))
        self.assertFalse(any(s.name == "_retired" for s in result.symbols))
        self.assertEqual([s.name for s in result.symbols if s.storage == CLASS_EXTERNAL], ["_live"])

    def test_discard_requires_a_whole_unreferenced_family(self):
        raw, _, _ = fixture()
        with self.assertRaisesRegex(ValueError, "retained child"):
            discard(raw, {1})
        with self.assertRaisesRegex(ValueError, "reference"):
            discard(raw, {1, 2})

    def test_discard_updates_relocation_and_debug_parent_indices(self):
        writer = ObjectWriter()
        writer.add_code_comdat(["_unused"], 8)
        writer.add_code_comdat(["_live"], 8)
        writer.sections.append((".debug$S", 0x42101040, b"debug", [], True, ()))
        writer.add_code_comdat(["_caller"], 8, relocs=[(1, "_live", REL_REL32)])
        data = bytearray(writer.build())
        table, = struct.unpack_from("<I", data, 8)
        debug = next(i for i, name, *_ in read_symbols(data) if name == ".debug$S")
        struct.pack_into("<HB", data, table + debug * 18 + 30, 2, 5)
        result = discard(data, {1})
        obj = CoffObject(result)
        self.assertEqual([s.name for s in obj.sections], [".text", ".debug$S", ".text"])
        self.assertEqual(obj.by_index[obj.sections[-1].relocs[0].symbol].name, "_live")
        table, = struct.unpack_from("<I", result, 8)
        debug = next(i for i, name, *_ in read_symbols(result) if name == ".debug$S")
        self.assertEqual(struct.unpack_from("<HB", result, table + debug * 18 + 30), (1, 5))

    def test_identical_earlier_comdat_is_not_a_barrier(self):
        shared = b"\xe8\0\0\0\0\xc3\xcc\xcc"
        owner = ObjectWriter()
        owner.add_code_comdat(["_shared"], 8, align=8, fill=shared, relocs=[(1, "_target", REL_REL32)])
        first_object = owner.build()
        text = bytes([1] * 8 + [2] * 8) + shared
        earlier = {}
        list(order_groups(first_object, CoffObject(first_object), {}, text, 0x401000, earlier))
        entries = {"_first": [(0x401000, 8)], "_second": [(0x401008, 8)]}
        for target, expected in (("_target", [[3, 1]]), ("_different_target", [])):
            writer = ObjectWriter()
            writer.add_code_comdat(["_second"], 8, align=8, fill=2)
            writer.add_code_comdat(["_shared"], 8, align=8, fill=shared, relocs=[(1, target, REL_REL32)])
            writer.add_code_comdat(["_first"], 8, align=8, fill=1)
            raw = writer.build()
            with self.subTest(target=target):
                self.assertEqual(list(order_groups(raw, CoffObject(raw), entries, text, 0x401000, dict(earlier))),
                                 expected)
                self.assertFalse(list(order_groups(raw, CoffObject(raw), entries, text, 0x401000)))

    def test_contiguous_tail_skips_unused_helpers_and_preserves_live_references(self):
        unused = sorted(UNUSED_WIN_NODES)
        entries = {"_first": [(0x401000, 8)], "_second": [(0x401008, 8)]}
        text = b"\x01" * 8 + b"\x02" * 8
        for live in (False, True):
            writer = ObjectWriter()
            writer.add_code_comdat(["_second"], 8, align=8, fill=2)
            writer.add_code_comdat([unused[0]], 8, align=8)
            writer.add_code_comdat([unused[1]], 8, align=8)
            writer.add_code_comdat(["_first"], 8, align=8, fill=1)
            if live:
                writer.add_code_comdat(["_other"], 8, align=8, relocs=[(1, unused[0], REL_REL32)])
            raw = writer.build()
            with patch("native_comdats.OWNERDRAW_TAIL", (0x401000, 0x401010)):
                staged = order_ownerdraw_tail(raw, CoffObject(raw), entries, text, 0x401000)
            if live:
                self.assertEqual(staged, raw)
            else:
                obj = CoffObject(staged)
                self.assertEqual([s.data[0] for s in obj.sections], [1, 2])
                self.assertTrue(UNUSED_WIN_NODES.isdisjoint(s.name for s in obj.symbols))

    def test_leaves_already_ordered_neighbours_out_of_a_permutation(self):
        writer = ObjectWriter()
        writer.add_code_comdat(["_second"], 8, align=8, fill=2)
        writer.add_code_comdat(["_first"], 8, align=8, fill=1)
        writer.add_code_comdat(["_third"], 8, align=8, fill=3)
        raw = writer.build()
        text = bytes([1] * 8 + [2] * 8 + [3] * 8)
        entries = {name: [(0x401000 + index * 8, 8)]
                   for index, name in enumerate(("_first", "_second", "_third"))}
        self.assertEqual(list(order_groups(raw, CoffObject(raw), entries, text, 0x401000)), [[2, 1]])

    def test_order_rewrites_only_section_inventory_and_association(self):
        raw, text, entries = fixture()
        obj = CoffObject(raw)
        groups = list(order_groups(raw, obj, entries, text, 0x401000))
        self.assertEqual(groups, [[3, 1]])
        data = reorder(raw, obj, groups)
        staged = CoffObject(data)
        self.assertEqual([s.data for s in staged.sections], [obj.sections[i].data for i in (2, 0, 1)])
        self.assertEqual(staged.sections[0].relocs, obj.sections[2].relocs)
        self.assertEqual([(s.name, s.index) for s in obj.symbols], [(s.name, s.index) for s in staged.symbols])
        positions = {s.name: s.section for s in staged.symbols}
        self.assertEqual((positions["_first"], positions["_second"], positions[".debug$S"]), (1, 2, 3))
        table, = struct.unpack_from("<I", data, 8)
        debug = next(s.index for s in staged.symbols if s.name == ".debug$S")
        self.assertEqual(struct.unpack_from("<HB", data, table + debug * 18 + 30), (2, 5))

    def test_unknown_content_or_gaps_keep_existing_order(self):
        raw, text, entries = fixture()
        obj = CoffObject(raw)
        self.assertFalse(list(order_groups(raw, obj, entries, text[:7] + b"\x90" + text[8:], 0x401000)))
        self.assertFalse(list(order_groups(raw, obj, {**entries, "_second": [(0x401010, 3)]},
                                           text[:8] + b"\xcc" * 8 + text[8:], 0x401000)))
        raw, text, entries = fixture(unmatched=True)
        self.assertFalse(list(order_groups(raw, CoffObject(raw), entries, text, 0x401000)))

    def test_movement_does_not_reorder_associated_loaded_data(self):
        raw, text, entries = fixture(dependent=".rdata")
        obj = CoffObject(raw)
        self.assertEqual(reorder(raw, obj, order_groups(raw, obj, entries, text, 0x401000)), raw)

    def test_separated_debug_contribution_moves_with_its_parent(self):
        raw, text, entries = fixture(split_debug=True)
        obj = CoffObject(raw)
        result = reorder(raw, obj, order_groups(raw, obj, entries, text, 0x401000))
        staged = CoffObject(result)
        self.assertEqual([s.name for s in staged.sections], [".text", ".rdata", ".text", ".debug$S"])
        table, = struct.unpack_from("<I", result, 8)
        debug = next(s.index for s in staged.symbols if s.name == ".debug$S")
        self.assertEqual(struct.unpack_from("<HB", result, table + debug * 18 + 30), (3, 5))


if __name__ == "__main__":
    unittest.main()
