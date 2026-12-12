# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, ObjectWriter, REL_DIR32
from native_readonly_literals import infantry_controls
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

    def make(self, controls=148, extra=(), locator="??_R4InfantryClass@@6BINoticeSource@@@"):
        writer = ObjectWriter()
        writer.sections.extend([
            (".rdata", 0x40400040, self.data, [], False, [(16, "name", REL_DIR32), *extra]),
            (".data", 0xC0301040, b"Infantry\0", ["name"], True),
            (".rdata", 0x40301040, bytes(8), [], True, [(0, locator, REL_DIR32), (4, "callback", REL_DIR32)]),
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
                    self.make(locator="other class")):
            self.assertIsNone(infantry_controls(raw, self.read))
        raw = self.make()
        for address, data in self.retail.items():
            with self.subTest(address=address):
                self.retail[address] = bytes(len(data))
                self.assertIsNone(infantry_controls(raw, self.read))
                self.retail[address] = data
