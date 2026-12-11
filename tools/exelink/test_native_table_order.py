# SPDX-License-Identifier: MIT
"""Validate the compiler storage boundaries used to restore the radar table."""

from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import ALIGN, CLASS_STATIC, ObjectWriter, SCN_CNT_INITIALIZED_DATA, SCN_MEM_READ
from native_rules_data import section_by_name, section_symbols
from native_table_order import order_radar
from place_reconstructed import Object


HISTORY = "_?_radar_event_history_size@?1??Remember_Radar_Event_Cell@@YIXABVCell@@@Z@4HB"
TABLE = "?RadarEventTable@@3QBURadarEventInfo@@B"
HEADER = bytes(range(16))
ENTRIES = b"entry payload".ljust(272, b"\0")
COUNT = b"\x08\0\0\0"


def fixture():
    writer = ObjectWriter()
    flags = SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ | ALIGN[8]
    writer.sections.append((".rdata", flags, HEADER + ENTRIES + COUNT, [], False, ()))
    obj = Object(writer.build())
    obj.add_symbol(TABLE, 16, 1, 0, CLASS_STATIC)
    obj.add_symbol(HISTORY, 288, 1, 0, CLASS_STATIC)
    return Object(obj.build())


class RadarNativeOrderTests(unittest.TestCase):
    def test_restores_the_history_length_and_table_alignment(self):
        obj = fixture()
        expected = COUNT + bytes(4) + ENTRIES
        order_radar(obj, lambda address, size: {(0x007F0990, 280): expected}[address, size])
        actual = Object(obj.build())
        section = section_by_name(actual, ".rdata")
        self.assertEqual(section.data, HEADER + expected)
        self.assertEqual({s.name: s.value for s in section_symbols(actual, section).values()},
                         {HISTORY: 16, TABLE: 24})

    def test_rejects_an_unverified_table(self):
        obj = fixture()
        with self.assertRaisesRegex(ValueError, "unexpected Radar event table"):
            order_radar(obj, lambda address, size: bytes(size))
        self.assertEqual(section_by_name(Object(obj.build()), ".rdata").data, HEADER + ENTRIES + COUNT)
