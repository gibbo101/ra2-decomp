# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, ObjectWriter, REL_DIR32
from native_readonly_literals import house_tables_ready, infantry_controls
from place_reconstructed import Object


class InfantryDataTests(unittest.TestCase):
    def setUp(self):
        self.retail = {
            0x007EAEE8: struct.pack("<dd", 60, 0.017453292519943295),
            0x007EAEF8: struct.pack("<I", 0x008173D0),
            0x008173D0: b"Infantry\0",
            0x007EAEFC: bytes(range(128)) + bytes(range(168)),
            0x007EB024: struct.pack("<III", 16, 0x00803300, 0x00410590),
        }
        self.data = self.retail[0x007EAEE8] + bytes(4) + self.retail[0x007EAEFC]

    def make(self, controls=148, extra=(), locator="??_R4InfantryClass@@6BINoticeSource@@@",
             callback="?INoticeSource_Unknown@AbstractClass@@UAGXXZ"):
        writer = ObjectWriter()
        writer.sections.extend([
            (".rdata", 0x40400040, self.data, [], False, [(16, "name", REL_DIR32), *extra]),
            (".data", 0xC0301040, b"Infantry\0", ["name"], True),
            (".rdata", 0x40301040, bytes(8), [], True, [(0, locator, REL_DIR32), (4, callback, REL_DIR32)]),
        ])
        obj = Object(writer.build())
        obj.add_symbol("_ISO_TILE_SIZE", 0, 1, 0, CLASS_STATIC)
        obj.add_symbol("_ONE_RAD", 8, 1, 0, CLASS_STATIC)
        obj.add_symbol("?INI_Name@InfantryClass@@0QBDB", 16, 1, 0, CLASS_EXTERNAL)
        obj.add_symbol("?HumanShape@InfantryClass@@2QBHB", 20, 1, 0, CLASS_EXTERNAL)
        obj.add_symbol("?MasterDoControls@InfantryClass@@0QBUDoStruct@@B", controls, 1, 0, CLASS_EXTERNAL)
        obj.add_symbol("??_7InfantryClass@@6BINoticeSource@@@", 4, 3, 0, CLASS_EXTERNAL)
        return obj.build()

    def read(self, address, size):
        return self.retail[address][:size]

    def test_unnamed_word_preserves_the_table_and_its_relocation(self):
        raw = self.make()
        result = infantry_controls(raw, self.read).build()
        before, after = Object(raw), Object(result)
        self.assertEqual(after.data, [self.data + struct.pack("<I", 16), *before.data[1:]])
        self.assertEqual(after.relocations, before.relocations)
        self.assertEqual(after.coff.symbols, before.coff.symbols)
        aux = after.section_definition(after.coff.sections[0]).index + 1
        self.assertEqual(struct.unpack_from("<IH", after.records[aux]), (320, 1))
        self.assertIsNone(infantry_controls(result, self.read))

    def test_requires_both_boundaries_and_the_full_array(self):
        for raw in (self.make(controls=144), self.make(extra=[(20, "name", REL_DIR32)]),
                    self.make(locator="other class"), self.make(callback="other method")):
            self.assertIsNone(infantry_controls(raw, self.read))
        raw = self.make()
        for address, data in self.retail.items():
            with self.subTest(address=address):
                self.retail[address] = bytes(len(data))
                self.assertIsNone(infantry_controls(raw, self.read))
                self.retail[address] = data

    def test_requires_complete_house_prefix_and_writable_cpu_table(self):
        data = bytes(range(88))
        self.retail[0x007EA758] = data

        def make_house(payload):
            w = ObjectWriter()
            w.sections.append((".rdata", 0x40400040, payload, [], False))
            obj = Object(w.build())
            for offset, key in ((0, "_ISO_TILE_SIZE"), (8, "_ONE_RAD"), (16, "_IID_IHouse"),
                                (56, "_wall_step_facings"), (72, "_wall_adjacent_facings")):
                obj.add_symbol(key, offset, 1, 0, CLASS_STATIC)
            return Object(obj.build())

        def cpu(section, count, flags=0xC0300040, name_section=".data"):
            w = ObjectWriter()
            refs = [(i * 4, "name" + str(i), REL_DIR32) for i in range(count)]
            w.sections.append((section, flags, bytes(36), [], False, refs))
            names = (b"486", b"Pentium", b"Pentium Pro", b"Pentium II", b"Pentium III",
                     b"Celeron", b"Pentium 4", b"AMD", b"Cyrix")
            cursor = 0x00822C78
            for i in reversed(range(9)):
                payload = names[i] + bytes(1)
                w.sections.append((name_section, 0xC0301040, payload, ["name" + str(i)], True))
                self.retail[0x00822C54 + 4 * i] = struct.pack("<I", cursor)
                self.retail[cursor] = payload
                cursor += (len(payload) + 3) & ~3
            obj = Object(w.build())
            obj.add_symbol("_?names@?1??Get_CPU_Type_Name@@YIPBDXZ@4QBQBDB", 0, 1, 0, CLASS_STATIC)
            return Object(obj.build())

        house, names = make_house(data), cpu(".data", 9)
        self.assertTrue(house_tables_ready(house, names, self.read))
        self.assertFalse(house_tables_ready(make_house(bytes(88)), names, self.read))
        self.assertFalse(house_tables_ready(house, cpu(".rdata", 9), self.read))
        self.assertFalse(house_tables_ready(house, cpu(".data", 8), self.read))
        self.assertFalse(house_tables_ready(house, cpu(".data", 9, 0x40300040), self.read))
        self.assertFalse(house_tables_ready(house, cpu(".data", 9, name_section=".rdata"), self.read))
        self.retail[0x00822C78] = b"Z" + bytes(1)
        self.assertFalse(house_tables_ready(house, names, self.read))
