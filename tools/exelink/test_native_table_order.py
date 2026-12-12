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


class MapGenOrderTests(unittest.TestCase):
    def fixture(self, extra=None):
        from native_table_order import DISTANCE, MIN_PATCH, TRIES
        # Distinct bytes make a misplaced constant visible in every input slice.
        data = bytearray((n * 31 + 1) % 256 for n in range(384))
        for start in (228, 268, 356):
            data[start:start + 4] = bytes(4)
        positions = {"_ISO_TILE_SIZE": 0, "_ONE_RAD": 8, "__waterfall_chance": 112,
                     "?DAT_007ED990@@3NB": 232, "?DAT_007ED720@@3NB": 240,
                     "?DAT_007ED728@@3NB": 248, "?DAT_007ED730@@3NB": 256,
                     TRIES: 264, MIN_PATCH: 352, DISTANCE: 360}
        if extra:
            positions.update(extra)
        writer = ObjectWriter()
        flags = SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ | ALIGN[8]
        writer.sections.append((".rdata", flags, bytes(data), [], False, ()))
        obj = Object(writer.build())
        for name, value in positions.items():
            obj.add_symbol(name, value, 1, 0, CLASS_STATIC)
        windows = {(0x007ED620, 132): data[:16] + data[112:228],
                   (0x007ED71C, 28): data[264:268] + data[240:264],
                   (0x007ED7B0, 12): data[360:368] + data[352:356],
                   (0x007ED990, 8): data[232:240]}
        return Object(obj.build()), windows

    def test_land_fractions_and_distance_scale_keep_their_own_symbols(self):
        from native_table_order import DISTANCE, MIN_PATCH, TRIES, order_mapgen
        obj, windows = self.fixture()
        self.assertTrue(order_mapgen(obj, lambda a, w: windows[a, w]))
        obj = Object(obj.build())
        section = section_by_name(obj, ".rdata")
        positions = {s.name: s.value for s in section_symbols(obj, section).values()}
        self.assertEqual(len(section.data), 376)
        self.assertEqual(section.data[228:256], windows[0x007ED71C, 28])
        self.assertEqual(positions[TRIES], 228)
        self.assertEqual(positions["?DAT_007ED990@@3NB"], 256)
        self.assertEqual(positions[DISTANCE], 344)
        self.assertEqual(positions[MIN_PATCH], 352)
        self.assertEqual(section.data[96:228], windows[0x007ED620, 132])

    def test_a_named_alignment_byte_prevents_compaction(self):
        from native_table_order import order_mapgen
        obj, windows = self.fixture({"_named": 230})
        original = obj.build()
        with self.assertRaisesRegex(ValueError, "alignment bytes"):
            order_mapgen(obj, lambda a, w: windows[a, w])
        self.assertEqual(obj.build(), original)
