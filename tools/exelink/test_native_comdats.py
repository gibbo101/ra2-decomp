# SPDX-License-Identifier: MIT
"""Check native COMDAT ordering without rewriting code or relocation indices."""
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_REL32, read_symbols
from native_retire import discard
from native_comdats import reorder


def fixture(dependent=".debug$S", split_debug=False):
    first = b"\xe8\0\0\0\0\xc3\xcc\xcc"
    second = b"\x33\xc0\xc3" + b"\xcc" * 5
    writer = ObjectWriter()
    writer.add_code_comdat(["_second"], 8, align=8, fill=second)
    if split_debug:
        writer.sections.append((".rdata", 0x40300040, b"independent", [], False, ()))
    writer.sections.append((dependent, 0x42101040, b"debug", [], True, ()))
    writer.add_code_comdat(["_first"], 8, align=8, fill=first, relocs=[(1, "_second", REL_REL32)])
    data = bytearray(writer.build())
    table, = struct.unpack_from("<I", data, 8)
    debug = next(index for index, name, *_ in read_symbols(data) if name == dependent)
    # This debug COMDAT follows _second, which starts in section 1.
    struct.pack_into("<HB", data, table + debug * 18 + 30, 1, 5)
    return bytes(data)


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
        raw = fixture()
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

    def test_order_rewrites_only_section_inventory_and_association(self):
        raw = fixture()
        obj = CoffObject(raw)
        data = reorder(raw, obj, [[3, 1]])
        staged = CoffObject(data)
        self.assertEqual([s.data for s in staged.sections], [obj.sections[i].data for i in (2, 0, 1)])
        self.assertEqual(staged.sections[0].relocs, obj.sections[2].relocs)
        self.assertEqual([(s.name, s.index) for s in obj.symbols], [(s.name, s.index) for s in staged.symbols])
        positions = {s.name: s.section for s in staged.symbols}
        self.assertEqual((positions["_first"], positions["_second"], positions[".debug$S"]), (1, 2, 3))
        table, = struct.unpack_from("<I", data, 8)
        debug = next(s.index for s in staged.symbols if s.name == ".debug$S")
        self.assertEqual(struct.unpack_from("<HB", data, table + debug * 18 + 30), (2, 5))

    def test_movement_does_not_reorder_associated_loaded_data(self):
        raw = fixture(dependent=".rdata")
        obj = CoffObject(raw)
        self.assertEqual(reorder(raw, obj, [[3, 1]]), raw)

    def test_separated_debug_contribution_moves_with_its_parent(self):
        raw = fixture(split_debug=True)
        obj = CoffObject(raw)
        result = reorder(raw, obj, [[4, 1]])
        staged = CoffObject(result)
        self.assertEqual([s.name for s in staged.sections], [".text", ".rdata", ".text", ".debug$S"])
        table, = struct.unpack_from("<I", result, 8)
        debug = next(s.index for s in staged.symbols if s.name == ".debug$S")
        self.assertEqual(struct.unpack_from("<HB", result, table + debug * 18 + 30), (3, 5))


if __name__ == "__main__":
    unittest.main()
