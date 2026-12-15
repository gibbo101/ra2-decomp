# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from native_cell_layout import BOUNCE, DRAW, DRAW_FOG, FACINGS, FOG, LIMIT, LOOKUP, RECALC, SHROUD, cell
from coffgen import CLASS_STATIC, ObjectWriter, REL_DIR32, REL_REL32
from place_reconstructed import Object


def fixture(*, addend=16, duplicate=False, private_user=False, wrong_kind=False):
    writer = ObjectWriter()
    facings = struct.pack("<4i", 2, 4, 6, 0)
    lookup = struct.pack("<9i", 7, 0, 1, 6, -1, 2, 5, 4, 3)
    prefix = struct.pack("<dd", 60, 0.01745)
    limit = struct.pack("<i", 254)
    literals = b"FOG.SHP\0SHROUD.SHP\0"
    positions = {"_ISO_TILE_SIZE": 0, "_ONE_RAD": 8, FACINGS: 16, LOOKUP: 32, LIMIT: 68}
    writer.sections.append((".rdata", 0x40400040, prefix + facings + lookup + limit, list(positions), False))
    writer.sections.append((".data", 0xC0301040, literals[:8], [FOG], True))
    writer.sections.append((".rdata", 0x40300040, literals, [SHROUD], False))
    retail = {0x7E4EA8: prefix + limit, 0x81CC20: facings, 0x81CD4C: lookup, 0x81CE10: literals}
    starts = {RECALC: 0x47D930, BOUNCE: 0x4848E0, DRAW: 0x47EFE0, DRAW_FOG: 0x47F250}
    for fn, sites in (
        (RECALC, [(0x47D938, FACINGS, 0x81CC20)]),
        (BOUNCE, [(0x4848F1, LOOKUP, 0x81CD5C)]),
        (DRAW, [(0x47EFF2, SHROUD, 0x81CE18), (0x47F005, FOG, 0x81CE10), (0x47F22D, LIMIT, 0x7E4EB8)]),
        (DRAW_FOG, [(0x47F25F, FOG, 0x81CE10)]),
    ):
        code = bytearray(sites[-1][0] + 8 - starts[fn])
        relocs = []
        for va, name, address in sites:
            offset = va - starts[fn]
            struct.pack_into("<I", code, offset, addend if name == LOOKUP else 0)
            retail[va - 2] = bytes(2) + struct.pack("<I", address) + bytes(2)
            relocs.append((offset, name, REL_REL32 if wrong_kind and name == LOOKUP else REL_DIR32))
        if duplicate and fn == RECALC:
            relocs.append(relocs[0])
        writer.add_code_comdat([fn], len(code), fill=code, relocs=relocs)
    obj = Object(writer.build())
    for name, value in {**positions, FOG: 0, SHROUD: 8}.items():
        symbol = obj.externals[name]
        storage = symbol.storage if name in (FOG, LIMIT) else CLASS_STATIC
        struct.pack_into("<IhHB", obj.records[symbol.index], 8, value, symbol.section, 0, storage)
    alias = obj.add_symbol(FOG, 0, 3, 0, CLASS_STATIC)
    if private_user:
        obj.relocations[obj.externals[DRAW].section - 1][1] = (0x25, alias, REL_DIR32)
    return obj.build(), starts, lambda va, n: retail[va][:n]


class CellLayoutTests(unittest.TestCase):
    def test_move_tables_and_retain_all_labels_and_relocations(self):
        raw, starts, read = fixture()
        before = Object(raw)
        after = Object(cell(raw, starts, read))
        self.assertEqual(after.data[0], read(0x7E4EA8, 20))
        self.assertEqual(after.data[1], b"FOG.SHP\0")
        self.assertEqual(after.data[2], read(0x81CC20, 16) + read(0x81CD4C, 36) + b"SHROUD.SHP\0")
        self.assertEqual(after.data[3:], before.data[3:])
        self.assertEqual(after.relocations, before.relocations)
        self.assertEqual(len(before.records), len(after.records))
        actual = [(s.name, s.section, s.value) for s in after.coff.symbols
                  if s.name in {LIMIT, LOOKUP, FACINGS, FOG, SHROUD}]
        self.assertCountEqual(actual, [(LIMIT, 1, 16), (FACINGS, 3, 0), (LOOKUP, 3, 16),
                                      (FOG, 2, 0), (FOG, 2, 0), (SHROUD, 3, 52)])
        for section in after.coff.sections[:3]:
            aux = after.records[after.section_definition(section).index + 1]
            self.assertEqual(struct.unpack_from("<I", aux)[0], len(section.data))
        with self.assertRaises(ValueError):
            cell(after.build(), starts, read)

    def test_only_the_staged_reader_set_and_center_index_are_valid(self):
        for args in (dict(addend=0), dict(addend=32), dict(private_user=True),
                     dict(wrong_kind=True), dict(duplicate=True)):
            with self.subTest(args=args), self.assertRaises(ValueError):
                cell(*fixture(**args))

    def test_reject_changed_retail_data_or_instruction(self):
        raw, starts, read = fixture()
        for address in (0x7E4EA8, 0x81CC20, 0x81CD4C, 0x81CE10, 0x4848EF, 0x47F003):
            with self.subTest(va=address), self.assertRaises(ValueError):
                cell(raw, starts, lambda va, n: bytes(n) if va == address else read(va, n))

    def test_reject_interior_label_or_section_reference(self):
        raw, starts, read = fixture()
        for i in (0, 2):
            obj = Object(raw)
            obj.add_symbol("_extra", 4, i + 1, 0, CLASS_STATIC)
            with self.assertRaises(ValueError):
                cell(obj.build(), starts, read)
            obj = Object(raw)
            section = obj.section_definition(obj.coff.sections[i])
            obj.relocations[-1].append((0, section.index, REL_DIR32))
            with self.assertRaises(ValueError):
                cell(obj.build(), starts, read)


if __name__ == "__main__":
    unittest.main()
