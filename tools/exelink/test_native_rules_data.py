# SPDX-License-Identifier: MIT
"""Exercise the Rules native linker data ordering with synthetic COFF data."""

import struct
import unittest

from coff import CoffObject
from coffgen import (ALIGN, ObjectWriter, REL_DIR32, SCN_CNT_INITIALIZED_DATA, SCN_MEM_READ,
                     SCN_MEM_WRITE, SCN_LNK_COMDAT)
from native_rules_data import (BUTTON_LIST, GEOMETRY_SIZE, LAND_COUNT, LAND_NAMES, RULES_GEOMETRY,
                               SECTION_COUNT, order_land_names, restore)
from place_reconstructed import Object


def fixture():
    writer = ObjectWriter()
    flags = SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ | ALIGN[4]
    titles = [f"Section{i}".encode() + b"\0" for i in range(SECTION_COUNT)]
    land_names = [f"Land{i}".encode() + b"\0" for i in range(LAND_COUNT)]
    literals = titles + land_names
    targets = [f"??_C@name{i}" for i in range(len(literals))]
    sections = [f"_section{i}" for i in range(SECTION_COUNT)]
    payload = b"geometry".ljust(GEOMETRY_SIZE, b"\0")
    w_order = [3, 0] + list(range(4, SECTION_COUNT)) + list(range(SECTION_COUNT, len(literals)))
    w_names = [sections[i] for i in w_order[:SECTION_COUNT - 2]] + ["_?_lands@fixture"]
    w_refs = [(4 * i, targets[k], REL_DIR32) for i, k in enumerate(w_order)]
    writer.sections.append((".data", flags | SCN_MEM_WRITE, bytes(4 * len(w_order)), w_names, False, w_refs))
    r_refs = [(GEOMETRY_SIZE, targets[2], REL_DIR32), (GEOMETRY_SIZE + 4, targets[1], REL_DIR32)]
    writer.sections.append((".rdata", flags, payload + bytes(8), [sections[2], sections[1]], False, r_refs))
    for symbol, literal in zip(targets, literals):
        writer.sections.append((".data", flags | SCN_LNK_COMDAT, literal, [symbol], True, ()))

    obj = Object(writer.build())
    index = obj.externals
    for i, name in enumerate(w_names):
        struct.pack_into("<I", obj.records[index[name].index], 8, 4 * i)
    for name, at in ((sections[2], GEOMETRY_SIZE), (sections[1], GEOMETRY_SIZE + 4)):
        struct.pack_into("<I", obj.records[index[name].index], 8, at)
    base = 0x00820000
    retail = payload + b"".join(struct.pack("<I", base + 64 * i) for i in range(SECTION_COUNT))

    class RetailFixture:
        def fill(self, address, size):
            if address < base:
                at = address - RULES_GEOMETRY
                return retail[at:at + size]
            return titles[(address - base) // 64].ljust(size, b"\0")

    return obj.build(), RetailFixture(), sections, targets


class RulesNativeDataTests(unittest.TestCase):
    def test_reads_retail_order_and_preserves_the_land_table(self):
        raw, retail, names, targets = fixture()
        original = CoffObject(raw)
        actual = CoffObject(restore(raw, retail))
        self.assertEqual(actual.sections[0].data, bytes(LAND_COUNT * 4))
        self.assertEqual(actual.sections[1].data[:GEOMETRY_SIZE], original.sections[1].data[:GEOMETRY_SIZE])
        self.assertEqual([actual.by_index[r.symbol].name for r in actual.sections[1].relocs],
                         targets[:SECTION_COUNT])
        self.assertEqual([actual.by_index[r.symbol].name for r in actual.sections[0].relocs],
                         targets[SECTION_COUNT:])
        positions = {s.name: (s.section, s.value) for s in actual.symbols}
        self.assertEqual([positions[name] for name in names],
                         [(2, GEOMETRY_SIZE + 4 * i) for i in range(SECTION_COUNT)])

    def test_land_table_follows_the_complete_button_list_run(self):
        writer = ObjectWriter()
        titles = [b"ButtonList", b"MultiplayerAdvancedCommandBar", b"AdvancedCommandBar",
                  b"Movies", b"JumpjetControls"]
        names = [f"Land{i}".encode() for i in range(LAND_COUNT)]
        targets = [f"??_C@land{i}" for i in range(LAND_COUNT)]
        flags = SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ | SCN_MEM_WRITE | ALIGN[4]
        refs = [(4 * i, name, REL_DIR32) for i, name in enumerate(targets)]
        writer.sections.append((".data", flags, bytes(4 * LAND_COUNT), ["_?_lands@fixture"], False, refs))
        for name in titles + names:
            writer.sections.append((".data", flags | SCN_LNK_COMDAT, name + b"\0",
                                    ["??_C@" + name.decode().lower()], True, ()))
        compiled = Object(writer.build())
        for symbol in compiled.externals.values():
            struct.pack_into("<H", compiled.records[symbol.index], 14, 0)  # Data, not functions.
        raw = compiled.build()
        base = LAND_NAMES + 4 * LAND_COUNT
        image = bytearray()
        for title in titles:
            image.extend(title + b"\0")
            image.extend(bytes(-len(image) % 4))
        self.assertEqual(BUTTON_LIST + len(image), LAND_NAMES)
        image.extend(b"".join(struct.pack("<I", base + 64 * i) for i in range(LAND_COUNT)))
        image.extend(b"".join(name.ljust(64, b"\0") for name in names))

        def read(address, size):
            offset = address - BUTTON_LIST
            return image[offset:offset + size]

        moved = order_land_names(raw, read)
        obj = CoffObject(moved)
        self.assertEqual([s.data for s in obj.sections[:5]], [name + b"\0" for name in titles])
        self.assertEqual([(r.offset, obj.by_index[r.symbol].name, r.type)
                          for r in obj.sections[5].relocs], refs)
        self.assertEqual(order_land_names(moved, read), moved)
        for offset in (0, 11, LAND_NAMES - BUTTON_LIST - 1, len(image) - 64):
            with self.subTest(offset=offset):
                image[offset] ^= 1
                self.assertEqual(order_land_names(raw, read), raw)
                image[offset] ^= 1

    def test_rejects_a_literal_disagreement(self):
        raw, retail, _, _ = fixture()
        obj = Object(raw)
        obj.data[2] = b"Unknown\0"
        with self.assertRaisesRegex(ValueError, "unknown Rules section pointer"):
            restore(obj.build(), retail)
