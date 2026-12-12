# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, ObjectWriter
from native_overlay_data import BRIDGE_TABLES, TO_OWN, order_overlay
from native_rules_data import section_by_name, section_symbols
from place_reconstructed import Object


TABLE_BYTES = bytes(range(144))
HOUSE_NONE = bytes.fromhex("ff ff ff ff")


def fixture(scope="FM", extra=False):
    writer = ObjectWriter()
    writer.sections.append((".data", 0xC0300040, TABLE_BYTES + HOUSE_NONE, [], False))
    obj = Object(writer.build())
    for base, suffix in ((0, "EA"), (72, scope)):
        for offset, name in BRIDGE_TABLES:
            obj.add_symbol(f"_?{name}@?{suffix}@??Mark@OverlayClass@@", base + offset, 1, 0, CLASS_STATIC)
    obj.add_symbol(TO_OWN, 144, 1, 0, CLASS_EXTERNAL)
    if extra:
        obj.add_symbol("_alias", 144, 1, 0, CLASS_STATIC)
    return obj.build()


def read(address, size):
    return {(0x008333BC, 148): HOUSE_NONE + TABLE_BYTES}[address, size]


class OverlayDataTests(unittest.TestCase):
    def test_owner_precedes_both_bridge_tables(self):
        raw = fixture()
        moved = order_overlay(raw, read)
        obj = Object(moved)
        section = section_by_name(obj, ".data")
        self.assertEqual(section.data, HOUSE_NONE + TABLE_BYTES)
        symbols = section_symbols(obj, section)
        before = Object(raw)
        for index, s in section_symbols(before, section_by_name(before, ".data")).items():
            self.assertEqual(symbols[index].name, s.name)
            self.assertEqual(symbols[index].value, 0 if s.name == TO_OWN else s.value + 4)
        self.assertEqual(order_overlay(moved, read), moved)

    def test_rejects_unknown_storage_or_retail_bytes(self):
        for raw in (fixture("XX"), fixture(extra=True)):
            self.assertEqual(order_overlay(raw, read), raw)
        raw = fixture()
        self.assertEqual(order_overlay(raw, lambda a, n: bytes(n)), raw)
