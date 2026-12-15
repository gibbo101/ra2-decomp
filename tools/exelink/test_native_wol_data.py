# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter
from native_wol_data import closed_span, closes_neutral, signature


class NativeWolDataTests(unittest.TestCase):
    def test_closed_span_requires_zero_alignment_bytes(self):
        writer = ObjectWriter()
        writer.sections.append((".data", 0xC0300040, b"one", ["first"], False, []))
        writer.sections.append((".data", 0xC0300040, b"four", ["second"], False, []))
        raw = writer.build()
        obj = CoffObject(raw)
        entries = [(0, obj.sections[0]), (4, obj.sections[1])]
        valid = b"one\0four"
        invalid = b"one\x01four"
        self.assertTrue(closed_span(raw, entries, 0, 8, lambda address, size: valid[address:address + size]))
        self.assertFalse(closed_span(raw, entries, 0, 8, lambda address, size: invalid[address:address + size]))

    def test_unselected_intervening_definition_must_be_identical(self):
        writer = ObjectWriter()
        for name, data in (("first", b"one"), ("folded", b"two"), ("last", b"three")):
            writer.sections.append((".data", 0xC0300040, data, [name], True, []))
        raw = writer.build()
        obj = CoffObject(raw)
        first, folded, last = obj.sections
        self.assertFalse(closes_neutral(obj, raw, [last, first], 0, 4, {}, ".data"))
        earlier = {"folded": (0, signature(obj, folded))}
        self.assertFalse(closes_neutral(obj, raw, [last, first], 0, 4, {"folded": (4, signature(obj, folded))}, ".data"))
        self.assertTrue(closes_neutral(obj, raw, [last, first], 0, 4, earlier, ".data"))

    def test_lobby_prefix_moves_only_with_complete_settings_run(self):
        import struct
        from native_wol_data import writable_group

        writer = ObjectWriter()
        records = []
        retail = bytearray(32)
        for name, value, address in (("??_C@setting", b"Set\0", 24),
                                     ("??_C@label", b"One\0", 28),
                                     ("??_C@prefix", b"Lob_41_\0", 0)):
            writer.sections.append((".data", 0xC0301040, value, [name], True, []))
            records.append((".data", address, len(value), name, "string", "wonline.obj"))
            retail[address:address + len(value)] = value
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        for symbol in CoffObject(raw).symbols:
            if symbol.name.startswith("??_C@"):
                struct.pack_into("<H", raw, table + 18 * symbol.index + 14, 0)
        raw = bytes(raw)

        def ordered(rows, earlier):
            result = writable_group(raw, CoffObject(raw), rows, lambda a, w: retail[a:a + w],
                                    earlier, range(0, 8, 8), (24, 32), 3, 4)
            return [s.number for s in result]

        self.assertEqual(ordered(records, {}), [3, 1, 2])
        self.assertEqual(ordered(records[:-1], {}), [])
        self.assertEqual(ordered(records, {"??_C@prefix": None}), [])
        retail[24] ^= 1
        self.assertEqual(ordered(records, {}), [])

    def test_event_ids_require_the_complete_writable_triplet(self):
        from native_wol_data import EVENT_GUIDS, EVENT_IDS, event_guid_group

        writer = ObjectWriter()
        for index in (1, 0, 2):
            guid = EVENT_IDS[index]
            name = "__GUID_" + str(guid).replace("-", "_")
            writer.sections.append((".data", 0xC0401040, guid.bytes_le, [name], True, []))
        obj = CoffObject(writer.build())
        retail = bytearray().join(guid.bytes_le for guid in EVENT_IDS)

        def read(address, size):
            offset = address - EVENT_GUIDS
            return retail[offset:offset + size]

        self.assertEqual([s.number for s in event_guid_group(obj, read, {})], [2, 1, 3])
        self.assertEqual(event_guid_group(obj, read, {name: None}), [])
        retail[-1] ^= 1
        self.assertEqual(event_guid_group(obj, read, {}), [])

    def test_unsplit_player_values_between_buddy_globals_and_settings(self):
        import struct
        from native_wol_data import BUDDY_GLOBALS, DIALOG_SETTINGS, order_dialog_data

        writer = ObjectWriter()
        players = struct.pack("<12I", 1, 2, 0, 1, 1897, 1889, 1892, 1890, 1893, 1896, 1894, 1895)
        buddy = struct.pack("<9i", 1, -1, 14, 4, 210, 227, 240, 257, 416)
        settings = struct.pack("<3i", -1, -1, 7000)
        payload = bytes(8) + settings + players + buddy + bytes(416)
        offsets = {"_PlayerDialogValues": 20, **{n: 68 + 4 * i for i, n in enumerate(BUDDY_GLOBALS)}}
        offsets.update({n: 8 + 4 * i for i, n in enumerate(DIALOG_SETTINGS)})
        writer.sections.append((".data", 0xC0300040, payload, list(offsets), False, []))
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        for symbol in CoffObject(raw).symbols:
            if symbol.name in offsets:
                field = table + 18 * symbol.index
                struct.pack_into("<I", raw, field + 8, offsets[symbol.name])
                struct.pack_into("<H", raw, field + 14, 0)
                if symbol.name == "_PlayerDialogValues":
                    raw[field + 16] = 3
        raw = bytes(raw)
        values = {0x0084A1B8: buddy, 0x0084A1E0: players,
                  0x0084A23C: settings[:8], 0x0084A248: settings[8:]}

        def read(address, size):
            return values[address][:size]

        changed = order_dialog_data(raw, read)
        obj = CoffObject(changed)
        self.assertEqual(obj.sections[0].data, bytes(8) + buddy + players + settings + bytes(416))
        by_name = {s.name: s.value for s in obj.symbols}
        self.assertEqual(by_name["_PlayerDialogValues"], 44)
        self.assertEqual([by_name[n] for n in BUDDY_GLOBALS], list(range(8, 44, 4)))
        self.assertEqual([by_name[n] for n in DIALOG_SETTINGS], [92, 96, 100])
        self.assertEqual(order_dialog_data(changed, read), changed)
        self.assertEqual(order_dialog_data(raw.replace(b"_PlayerDialog", b"_Other_Dialog"), read),
                         raw.replace(b"_PlayerDialog", b"_Other_Dialog"))
        for address, expected in values.items():
            with self.subTest(address=address):
                values[address] = bytes(len(expected))
                self.assertEqual(order_dialog_data(raw, read), raw)
                values[address] = expected
