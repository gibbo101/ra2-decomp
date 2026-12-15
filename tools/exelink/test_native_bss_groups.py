# SPDX-License-Identifier: MIT
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import struct
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32, read_symbols
import native_bss
import native_bss_groups


class NativeBSSGroupTests(unittest.TestCase):
    def test_owner_edit_and_surface_cache_runs(self):
        rows = [
            (1680, 0xAC1CA0, 8), (1688, 0xAC1CAC, 4), (1692, 0xAC48D0, 4),
            (1696, 0xAC1CB0, 4), (1700, 0xAC4620, 4), (1704, 0xAC1DD8, 4),
            (1708, 0xAC1DF0, 4), (1712, 0xAC1DE0, 16), (1728, 0xAC1DF8, 12),
            (1744, 0xAC48E8, 4), (1748, 0xAC1E04, 10240), (11992, 0xAC4604, 4),
            (11996, 0xB0FACC, 4), (12000, 0xAC4618, 4), (12004, 0xAC48A8, 4),
            (12008, 0xAC48C4, 4), (12012, 0xAC4628, 4), (12016, 0xAC4838, 8),
            (12024, 0xAC4848, 56), (12080, 0xAC4888, 12), (12092, 0xAC48DC, 4),
            (12096, 0xAC48CC, 4), (12100, 0xAC4894, 4), (12104, 0xAC489C, 4),
            (12108, 0xB0F9EC, 4), (12112, 0xAC48A0, 8), (12120, 0xAC48C8, 4),
            (12124, 0xAC48D8, 4), (12128, 0xAC48D4, 4), (12136, 0xAC48B4, 4),
            (12140, 0xAC48C0, 4), (12144, 0xAC48B0, 4), (12148, 0xAC184C, 4),
            (12152, 0xAC18C0, 56), (12208, 0xAC1AF8, 4), (12212, 0xAC4624, 4),
            (12216, 0xAC48AC, 4), (12220, 0xAC48B8, 2), (12222, 0xAC48BA, 2),
            (12224, 0xAC48BC, 2),
        ]
        slots = {f"_s{va:X}": (offset, va, width) for offset, va, width in rows}
        entries = [(va, w, name) for name, (_, va, w) in slots.items()]
        raw = self.group_fixture(slots, 12226)
        run = native_bss_groups.OWNER_CACHE_RUN
        new = native_bss_groups.order_groups(raw, entries, run)
        positions = {s.name: s.value for s in CoffObject(new).symbols}
        for start, last in ((0xAC1DD8, 0xAC4604), (0xAC4848, 0xAC48DC)):
            delta = positions[f"_s{start:X}"] - start
            for va, _, name in entries:
                if start <= va <= last:
                    self.assertEqual(positions[name], va + delta)
        self.assertEqual(positions["_sAC48B8"], 12104)
        self.assertEqual((positions["_sB0F9EC"], positions["_sB0FACC"]), (12144, 12148))
        self.assertEqual(positions["_sAC18C0"], 12152)
        self.assertEqual(positions["_sAC48E8"], 12220)
        bad_mask = [(va, 1 if va == 0xAC48BA else w, name) for va, w, name in entries]
        self.assertEqual(native_bss_groups.order_groups(raw, bad_mask, run), raw)
        self.assertEqual(native_bss_groups.order_groups(new, entries, run), new)
        short = [(va, 512 if va == 0xAC1E04 else w, name) for va, w, name in entries]
        self.assertEqual(native_bss_groups.order_groups(raw, short, run), raw)
        longer = self.group_fixture(slots, 12232)
        self.assertEqual(native_bss_groups.order_groups(longer, entries, run), longer)

    def test_pair_slots_checks_both_sides_of_anchor(self):
        offsets = {16: 0, 4: 4, 20: 8, 8: 12, 12: 16}
        widths = {address: 4 for address in offsets}
        pairs = ((4, 8, 20), (12, 8, 16))
        self.assertEqual(native_bss_groups.pair_slots(offsets, widths, pairs[:1], 20),
                         offsets)
        offsets = {16: 0, 4: 4, 20: 12, 8: 16, 12: 28, 24: 20, 28: 8, 32: 24}
        widths = {address: 4 for address in offsets}
        pairs = ((4, 8, 20), (12, 8, 24))
        expected = dict(offsets)
        expected.update({4: 12, 20: 4, 12: 20, 24: 28})
        self.assertEqual(native_bss_groups.pair_slots(offsets, widths, pairs, 32), expected)
        self.assertEqual(native_bss_groups.pair_slots(offsets, widths, pairs, 36), offsets)
        widths[24] = 1
        self.assertEqual(native_bss_groups.pair_slots(offsets, widths, pairs, 32), offsets)

    def test_retained_slots_keep_both_sides_and_reject_a_changed_boundary(self):
        slots = {"_last": (0, 0x900018, 8), "_anchor": (8, 0x900008, 8),
                 "_first": (16, 0x900000, 8), "_middle": (24, 0x900010, 8)}
        original = self.group_fixture(slots, 32)
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]
        run = (0, 32, 0x900018, 0x900010)
        fixed = {8: ((0x900008, 8),)}
        ordered = native_bss_groups.order_groups(original, entries, run, fixed)
        values = {s.name: s.value for s in CoffObject(ordered).symbols if s.name in slots}
        self.assertEqual(values, {"_first": 0, "_anchor": 8, "_middle": 16, "_last": 24})
        entries[1] = (0x90000C, 4, "_anchor")
        self.assertEqual(native_bss_groups.order_groups(original, entries, run, fixed), original)

    def test_earliest_group_that_fits_before_retained_slots(self):
        small = [(0x900030, SimpleNamespace(value=0), 8)]
        fixed = [(0x900020, SimpleNamespace(value=8), 4),
                 (0x900034, SimpleNamespace(value=12), 4)]
        large = [(0x900000, SimpleNamespace(value=16), 16)]
        middle = [(0x900010, SimpleNamespace(value=32), 8)]
        groups = [small, fixed, large, middle]
        slots = {8: ((0x900020, 4), (0x900034, 4))}
        self.assertEqual(native_bss_groups.fit_groups(groups, slots, 0, 40), [middle, fixed, large, small])
        self.assertEqual(native_bss_groups.fit_groups(groups, {8: ((0x900020, 8),)}, 0, 40), [])
        self.assertEqual(native_bss_groups.fit_groups([small, large, middle], slots, 0, 32), [])
        self.assertEqual(native_bss_groups.fit_groups([fixed, large], slots, 0, 24), [])

    def test_tracker_joins_both_vector_runs_and_checks_spacing(self):
        # Compiled offsets in CD order, including the two padded geometry slots.
        locations = (128, 64, 224, 360, 152, 96, 168, 304, 72, 248, 392, 32, 352,
                     176, 288, 120, 40, 24, 272, 0, 312, 200, 336, 384, 280, 416)
        widths = (24, 8, 24, 24, 16, 24, 8, 8, 24, 24, 24, 8, 8,
                  24, 16, 8, 24, 8, 8, 24, 24, 24, 12, 4, 8, 4)
        slots = {}
        cursor = 0x00B0F5B8
        for index, (offset, size) in enumerate(zip(locations, widths)):
            slots[f"_v{index}"] = (offset, cursor, size)
            cursor += size
        raw = self.group_fixture(slots, 420)
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]
        run = native_bss_groups.RUNS["tracker.obj"]
        ordered = native_bss_groups.order_groups(raw, entries, run)
        values = {s.name: s.value for s in CoffObject(ordered).symbols if s.name in slots}
        self.assertEqual([values[k] for k in slots],
                         [0, 24, 32, 56, 80, 96, 296, 304, 312, 336, 360, 120, 128,
                          136, 160, 176, 184, 208, 216, 224, 248, 272, 384, 400, 408, 416])
        entries[14] = (0x00B0F6B4, 12, "_v14")
        self.assertEqual(native_bss_groups.order_groups(raw, entries, run), raw)

    def test_owner_draw_rejects_mismatched_retained_buffer(self):
        slots = {
            "_a": (0, 0x00AC4830, 8),
            "_guard": (32, 0x00AC461C, 4),
            "_buffer": (36, 0x00AC462C, 516),
            "_late": (552, 0x00AC4900, 8),
            "_early": (560, 0x00AC1800, 4),
            "_background": (12144, 0x00AC48B0, 4),
            "_caret": (12148, 0x00AC184C, 4),
            "_subclass": (12152, 0x00AC18C0, 56),
            "_tail": (12208, 0x00AC48AC, 4),
        }
        original = self.group_fixture(slots, 12218)
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]
        run = native_bss_groups.RUNS["ownrdraw.obj"]
        self.assertNotEqual(native_bss_groups.order_groups(original, entries, run), original)
        entries[2] = (0x00AC4630, 516, "_buffer")
        self.assertEqual(native_bss_groups.order_groups(original, entries, run), original)

    def test_owner_dialog_procedures_and_caption(self):
        slots = {
            "_rad45": (0, 0xAC4830, 8), "_rad60": (8, 0xAC1B88, 8),
            "_rad90": (16, 0xAC1898, 8), "_retained": (24, 0xAC5000, 8),
            "_messages": (872, 0xAC1858, 56), "_border": (928, 0xAC1CA8, 4),
            "_alpha": (932, 0xAC1890, 4), "_brush": (936, 0xAC18A0, 4),
            "_primary": (944, 0xAC18A4, 4), "_selection": (948, 0xAC4880, 4),
            "_combo": (952, 0xAC18F8, 512), "_dialogs": (1464, 0xAC1B00, 56),
            "_diag": (1520, 0xAC1B40, 8), "_procs": (1528, 0xAC1B48, 56),
            "_accent": (1584, 0xAC1B90, 4), "_overlay": (1588, 0xAC4898, 4),
            "_disabled": (1592, 0xAC1CB4, 4), "_shadow": (1596, 0xAC1B94, 4),
            "_selected": (1600, 0xAC4608, 4), "_light": (1604, 0xAC1B98, 4),
            "_guard": (1608, 0xAC1B9C, 4), "_caption": (1616, 0xAC1BA0, 64),
            "_slope": (1680, 0xAC1CA0, 8),
        }
        original = self.group_fixture(slots, 12226)
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]
        run = native_bss_groups.OWNER_DIALOG_RUN
        result = native_bss_groups.order_groups(original, entries, run)
        offsets = {s.name: s.value for s in CoffObject(result).symbols}
        for name in ("_procs", "_rad60", "_accent", "_shadow", "_light", "_guard", "_caption"):
            self.assertEqual(offsets[name] + 0xAC1570, slots[name][1])
        self.assertEqual((offsets["_messages"], offsets["_slope"]), (872, 1680))
        self.assertEqual(offsets["_diag"], offsets["_procs"] + 56)
        self.assertEqual(native_bss_groups.order_groups(result, entries, run), result)
        entries[6] = (0xAC18A0, 8, "_brush")
        self.assertEqual(native_bss_groups.order_groups(original, entries, run), original)

    def test_txtlabel_short_layout_preserves_boundaries_and_mixed_groups(self):
        slots = {
            "_before": (224, 0x00B0FCA6, 1),
            "_flag": (232, 0x00B0FCA7, 1),
            "_flag2": (233, 0x00B0FCA8, 1),
            "_palette": (236, 0x00B0FBF4, 4),
            "_body": (240, 0x00B0FBE8, 4),
            "_first": (816, 0x00B0FA04, 4),
            "_last": (820, 0x00B0FA20, 4),
            "_after": (824, 0x00B0FA18, 4),
        }
        original = self.group_fixture(slots, 916)
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]
        run = native_bss_groups.RUNS["txtlabel2.obj"]
        ordered = native_bss_groups.order_groups(original, entries, run)
        values = {s.name: s.value for s in CoffObject(ordered).symbols if s.name in slots}
        self.assertEqual(values, {"_before": 224, "_first": 232, "_last": 236,
                                  "_body": 240, "_flag": 816, "_flag2": 817,
                                  "_palette": 820, "_after": 824})
        entries.remove((0x00B0FA20, 4, "_last"))
        self.assertEqual(native_bss_groups.order_groups(original, entries, run), original)

    def test_txtlabel_keeps_slope_slot_in_expanded_layout(self):
        slots = {
            "_late": (744, 0x00B0FD00, 4),
            "_first": (760, 0x00B0F9DC, 4),
            "_slope": (896, 0x00B0FA58, 8),
            "_last": (904, 0x00B0FAC4, 4),
            "_tail": (920, 0x00B0FB58, 4),
        }
        original = self.group_fixture(slots, 924)
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]
        run = native_bss_groups.RUNS["txtlabel2.obj"]
        obj = CoffObject(native_bss_groups.order_groups(original, entries, run))
        values = {s.name: s.value for s in obj.symbols if s.name in slots}
        self.assertEqual(values, {"_first": 744, "_last": 880, "_slope": 896, "_late": 904, "_tail": 920})
        entries[2] = (0x00B0FA50, 8, "_slope")
        self.assertEqual(native_bss_groups.order_groups(original, entries, run), original)

    def test_wol_keeps_detached_groups_and_unbound_initializer(self):
        for size in (18604, 18596):
            fixed = native_bss_groups.wol_groups(size)
            timer, kick, guard, ole = sorted(fixed)
            end = size - 916
            slots = {
                "_first": (1160, 0x00B73680, 4),
                "_later": (1168, 0x00B77EA0, 4),
                "_earlier": (1176, 0x00B73704, 4),
                "_gap": (1184, 0x00B77E94, 4),
                "_between": (timer + 8, 0x00B77E90, 4),
                "_middle": (kick + 144, 0x00B74500, 4),
                "_last": (ole + 16, 0x00B778F8, 4),
                "_after": (end, 0x00B777B0, 4),
            }
            for offset, group in fixed.items():
                for va, width in group:
                    name = "_slot_%x" % va if va else native_bss_groups.WOL_OLE
                    slots[name] = (offset, va, width)
                    offset += width
            entries = [(va, width, name) for name, (_, va, width) in slots.items() if va]
            original = self.group_fixture(slots, size)
            run = native_bss_groups.RUNS["wonline.obj"]
            obj = CoffObject(native_bss_groups.order_groups(original, entries, run))
            values = {s.name: s.value for s in obj.symbols if s.name in slots}
            self.assertEqual(values["_earlier"], 1168)
            self.assertEqual(values[native_bss_groups.WOL_OLE], ole + 12)
            self.assertEqual(values["_slot_b785c0"], kick + 4)
            self.assertEqual(native_bss_groups.order_groups(original, entries[:-1], run), original)

    def test_globals_suffix_packs_debug_flags_without_moving_empty_arrays(self):
        # Coalesce the large runs between the colour, Session and debug flags.
        slots = {
            "_prefix": (0, 0x00400000, 0x1D71B0),
            "?DAT_00A83EC8@@3VRGBClass@@A": (0x1D71B0, 0x00A83EC8, 4),
            "_vectors": (0x1D71B8, 0x00A8B1DC, 92),
            "?Session@@3VSessionClass@@A": (0x1D7218, 0x00A8B238, 12508),
            "_ticks": (0x1DA2F4, 0x00A8E314, 4),
            "_objects": (0x1DA2F8, 0x00A8E318, 2300),
            "?DAT_00A8EDDC@@3_NA": (0x1DAC04, 0x00A8EDDC, 4),
            "?DAT_00A8ED64@@3_NA": (0x1DAC08, 0x00A8ED64, 4),
            "_focus": (0x1DAC18, 0x00A8ED80, 4),
            "?Frame@@3HA": (0x1DAC1C, 0x00A8ED84, 4),
            "_format": (0x1DAC20, 0x00A8ED7C, 4),
            "_dialog": (0x1DAC24, 0x00A8EDA0, 4),
            "?DAT_00887734@@3PAGA": (0x1DAC28, 0x00887734, 4),
            "?DAT_00889F64@@3PADA": (0x1DAC2C, 0x00889F64, 1),
            "_seeds": (0x1DAC30, 0x00A8ED8C, 20),
            "?ReadyToQuit@@3HA": (0x1DAC44, 0x00A8EDD8, 4),
        }
        flags = (0x1DABF4, 0x1DABF8, 0x1DABFC, 0x1DAC00, 0x1DAC0C, 0x1DAC10, 0x1DAC48)
        for offset, va in zip(flags, (0x5C, 0x5D, 0x61, 0x63, 0x6B, 0x72, 0x74)):
            slots[f"?flag{va}@@3_NA"] = (offset, 0x00A8ED00 + va, 1)
        original = self.group_fixture(slots, 0x1DAC4A)
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]
        ordered = native_bss.order_globals_tail(original, entries)
        values = {s.name: s.value for s in CoffObject(ordered).symbols}
        self.assertEqual(values["?DAT_00A8ED64@@3_NA"], 0x1DABF0)
        self.assertEqual(values["?Frame@@3HA"], 0x1DABFC)
        for name in ("?DAT_00887734@@3PAGA", "?DAT_00889F64@@3PADA", "?ReadyToQuit@@3HA"):
            self.assertEqual(values[name], slots[name][0])
            changed = [(va, width + (n == name), n) for va, width, n in entries]
            self.assertEqual(native_bss.order_globals_tail(original, changed), original)

    def test_wol_player_list_uses_the_channel_queue_origin(self):
        records = [
            (15104, 0xB77E2C, 4), (15108, 0xB77E30, 16), (15124, 0xB77E44, 4),
            (15128, 0xB76E24, 4), (15136, 0xB76E40, 2368), (17504, 0xB7782C, 4),
            (17508, 0xB77A94, 44), (17552, 0xB777B0, 108), (17660, 0xB7792C, 4),
            (17664, 0xB77820, 12), (17680, 0xB77830, 16), (17696, 0xB779F0, 4),
            (17700, 0xB77A04, 132), (17832, 0xB778C8, 4), (17840, 0xB77788, 4),
            (17844, 0xB778F8, 4), (17848, 0xB778D8, 16), (17864, 0xB778E8, 8),
            (17872, 0xB778F0, 4), (17876, 0xB779C4, 4), (17880, 0xB779BC, 4),
            (17884, 0xB779D8, 4), (17888, 0xB77900, 12), (17900, 0xB779D4, 4),
            (17904, 0xB76E28, 12), (17916, 0xB77840, 128), (18044, 0xB778CC, 4),
            (18048, 0xB779F8, 12), (18064, 0xB779B0, 12), (18076, 0xB77DC0, 1),
            (18080, 0xB779CC, 4), (18084, 0xB77DC8, 4), (18088, 0xB779C8, 4),
            (18096, 0xB779DC, 4), (18100, 0xB77DCC, 4), (18104, 0xB779F4, 4),
            (18108, 0xB77E58, 4), (18112, 0xB779E0, 16), (18128, 0xB777A0, 12),
            (18140, 0xB77930, 128), (18268, 0xB77A88, 4), (18272, 0xB77D80, 56),
            (18328, 0xB77CD8, 8), (18336, 0xB77AC0, 4), (18340, 0xB77CD0, 4),
            (18344, 0xB77790, 4), (18348, 0xB7790C, 32), (18384, 0xB77E6C, 4),
        ]
        slots = {f"_s{va:X}": (k, va, width) for k, va, width in records}
        entries = [(va, width, n) for n, (_, va, width) in slots.items()]
        raw = self.group_fixture(slots, 18596)
        run = native_bss_groups.WOL_DETAILS
        new = native_bss_groups.order_groups(raw, entries, run)
        offsets = {s.name: s.value for s in CoffObject(new).symbols}
        for va in (0xB76E24, 0xB76E28, 0xB777A0, 0xB7782C, 0xB77840, 0xB7790C,
                   0xB7792C, 0xB77930, 0xB779BC, 0xB779C4, 0xB779CC, 0xB779F4):
            self.assertEqual(offsets[f"_s{va:X}"] - 12800, va - 0xB76520)
        self.assertEqual(offsets["_sB77E6C"], 18384)
        self.assertEqual(native_bss_groups.order_groups(new, entries, run), new)
        short = [(va, 28 if va == 0xB7790C else w, n) for va, w, n in entries]
        self.assertEqual(native_bss_groups.order_groups(raw, short, run), raw)

    def test_wol_channel_fallback_keeps_mixed_groups_and_initializer(self):
        slots = {
            "_before": (0, 0x00B73680, 4),
            "_first": (11216, 0x00B76468, 8),
            "_later": (11224, 0x00B76520, 8),
            "_body": (11232, 0x00B76530, 8),
            "_end": (13432, 0x00B77E80, 16),
            "_next": (13496, 0x00B77DF0, 4),
            "_tail": (13656, 0x00B76C1C, 4),
            "_rect": (15200, 0x00B73DF8, 16),
            "_after": (15216, 0x00B75F5C, 4),
        }
        for offset, group in native_bss_groups.WOL_CHANNEL_FIXED.items():
            for va, width in group:
                name = "_slot_%x" % va if va else native_bss_groups.WOL_OLE
                slots[name] = (offset, va, width)
                offset += width
        entries = [(va, width, name) for name, (_, va, width) in slots.items() if va]
        original = self.group_fixture(slots, 18604)

        def stage(rows):
            with TemporaryDirectory() as folder:
                path = Path(folder) / "wonline.obj"
                path.write_bytes(original)
                ordered, = native_bss_groups.stage([path], Path(folder), {path.name: rows})
                return ordered.read_bytes()

        values = {s.name: s.value for s in CoffObject(stage(entries)).symbols}
        self.assertEqual(values["_rect"], 11216)
        for name in ("_before", "_slot_b77a94", native_bss_groups.WOL_OLE, "_slot_b73be8", "_after"):
            self.assertEqual(values[name], slots[name][0])
        self.assertEqual(stage([r for r in entries if r[0] != 0x00B77A94]), original)

    @staticmethod
    def group_fixture(slots, size):
        writer = ObjectWriter()
        writer.sections.append((".bss", 0xC0400080, bytes(size), list(slots), False))
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        struct.pack_into("<I", raw, 40, 0)
        for index, name, *_ in read_symbols(raw):
            if name in slots:
                struct.pack_into("<I", raw, table + 18 * index + 8, slots[name][0])
                struct.pack_into("<H", raw, table + 18 * index + 14, 0)
        return bytes(raw)

    def test_sidebar_joins_the_ordered_counter_tail_to_the_waypoint_group(self):
        slots = {
            "_counter": (32, 0x00B0B4E8, 4),
            "_counter_tail": (40, 0x00B0B4F8, 4),
            "_angle": (88, 0x00B0B310, 8),
            "_rect": (328, 0x00B07DC8, 16),
            "_shape": (344, 0x00B07BC0, 4),
            "_cell": (348, 0x00B07DD8, 4),
            "_clock": (352, 0x00B0B484, 4),
            "_waypoint": (360, 0x00B0B408, 96),
            "_blit": (456, 0x00B0B518, 1),
            "_diag": (1048, 0x00B07DE0, 8),
        }
        original = self.group_fixture(slots, 1056)
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]

        def stage(bindings):
            with TemporaryDirectory() as tmp:
                path = Path(tmp) / "sidebar.obj"
                path.write_bytes(original)
                result, = native_bss_groups.stage([path], Path(tmp), {path.name: bindings})
                return {s.name: s.value for s in CoffObject(result.read_bytes()).symbols if s.name in slots}

        self.assertEqual(stage(entries), {
            "_angle": 32, "_counter": 272, "_shape": 280, "_cell": 284, "_rect": 288,
            "_waypoint": 304, "_clock": 400, "_counter_tail": 408, "_diag": 456, "_blit": 464,
        })
        changed = [entry for entry in entries if entry[2] != "_waypoint"]
        self.assertEqual(stage(changed)["_counter_tail"], 280)

    def test_compact_wol_places_event_and_buddy_runs_through_readiness(self):
        rows = [
            (0, 0xB736EC, 4), (4, 0xB73714, 256), (260, 0xB76198, 4), (264, 0xB736F4, 4),
            (268, 0xB76230, 4), (272, 0xB73AC0, 8), (280, 0xB76194, 4), (284, 0xB76914, 64),
            (348, 0xB77DD0, 4), (352, 0xB761A0, 8), (360, 0xB76228, 4), (364, 0xB77E54, 4),
            (368, 0xB7622C, 4), (372, 0xB77E5C, 4), (376, 0xB76238, 256), (632, 0xB778C0, 8),
            (640, 0xB77E0C, 4), (644, 0xB77E64, 4), (648, 0xB78620, 512), (1160, 0xB73680, 4),
            (1164, 0xB73704, 4), (1168, 0xB736CC, 32), (1200, 0xB73708, 12), (1212, 0xB73A20, 4),
            (1216, 0xB73AA8, 12), (1228, 0xB73BB4, 32), (1260, 0xB76180, 4), (1264, 0xB73AB4, 4),
            (1272, 0xB73AB8, 4), (1276, 0xB73AD0, 4), (1280, 0xB73ACC, 4), (1288, 0xB73AE0, 4),
            (1292, 0xB73E40, 4), (1296, 0xB73AE4, 4), (1300, 0xB7619C, 4), (1304, 0xB73AE8, 12),
            (1316, 0xB76C20, 4), (1320, 0xB73AF8, 56), (1376, 0xB73B30, 4), (1384, 0xB73B34, 128),
            (1512, 0xB73BD8, 12), (1524, 0xB76234, 4), (1528, 0xB73DF8, 16), (1544, 0xB73E08, 4),
            (1548, 0xB77784, 4), (1552, 0xB78608, 8), (1560, 0xB73E3C, 4), (1568, 0xB778F4, 4),
            (1572, 0xB785C0, 64), (1636, 0xB73684, 72), (1712, 0xB736F0, 4), (1716, 0xB73E1C, 32),
            (1748, 0xB75F6C, 512), (2260, 0xB761A8, 128), (2392, 0xB736F8, 12), (2404, 0xB7381C, 512),
            (2916, 0xB73A1C, 4), (2920, 0xB73814, 4), (2924, 0xB76440, 32), (2956, 0xB766C0, 512),
            (3468, 0xB76C1C, 4), (3472, 0xB73BE8, 268), (3740, 0xB76E38, 4), (3744, 0xB73E10, 12),
            (3756, 0xB778FC, 4), (3760, 0xB73E44, 8192), (11952, 0xB75E48, 8), (11960, 0xB75E50, 4),
            (11964, 0xB76338, 256), (12220, 0xB7643C, 4), (12224, 0xB75E58, 260), (12484, 0xB76474, 4),
            (12488, 0xB75F5C, 4), (12492, 0xB77780, 4), (12496, 0xB75F60, 8), (12504, 0xB75F68, 4),
            (12508, 0xB779C0, 4), (12512, 0xB768C0, 56),
        ]
        slots = {f"_{va:x}": (offset, va, width) for offset, va, width in rows}
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]
        raw = self.group_fixture(slots, 18596)
        run = native_bss_groups.WOL_PREFIX
        ordered = native_bss_groups.order_groups(raw, entries, run)
        values = {s.name: s.value for s in CoffObject(ordered).symbols if s.name in slots}
        for va in (0xB73680, 0xB73684, 0xB736CC, 0xB73708, 0xB73AA8, 0xB73ACC, 0xB73AF8,
                   0xB73B34, 0xB73BB4, 0xB73DF8, 0xB73E10, 0xB73E1C, 0xB73E40,
                   0xB73E44, 0xB75E48, 0xB75E50, 0xB75E58, 0xB75F5C, 0xB75F60, 0xB75F68):
            self.assertEqual(values[f"_{va:x}"], va - 0xB73320)
        for name in ("_b78608", "_b785c0", "_b768c0"):
            self.assertEqual(values[name], slots[name][0])
        end = 0
        for key in sorted(slots, key=values.get):
            self.assertGreaterEqual(values[key], end)
            end = values[key] + slots[key][2]
        wrong = [(va, 76 if va == 0xB73684 else width, name) for va, width, name in entries]
        self.assertEqual(native_bss_groups.order_groups(raw, wrong, run), raw)
        self.assertEqual(native_bss_groups.order_groups(ordered, entries, run), ordered)

    def test_compact_user_run_keeps_aligned_groups_and_rejects_a_changed_slot(self):
        # The two large buffers remain whole when fitting the user records.
        sizes = [(0xB76B10, 272), (0xB76E40, 2368), (0xB777B0, 112), (0xB77820, 16),
                 (0xB77830, 16), (0xB778C8, 8), (0xB778D8, 16), (0xB778E8, 8),
                 (0xB778F0, 8), (0xB77900, 16), (0xB779B0, 16), (0xB779C8, 8),
                 (0xB779E0, 16), (0xB77AC0, 8)]
        start, end, *_ = native_bss_groups.WOL_USERS
        groups = [[(va, None, size)] for va, size in sizes]
        groups.extend([[(0xB77AD0, None, 512)], [(0xB77CE8, None, 128)]])
        remaining = end - start - sum(group[0][2] for group in groups)
        groups.extend([(0xB74000 + offset, None, 8)] for offset in range(0, remaining, 8))
        result = native_bss_groups.user_groups(groups, start, end)
        self.assertCountEqual(result, groups)
        cursor = start
        for group in result:
            va, _, size = group[0]
            if (va, size) in sizes:
                self.assertEqual(cursor - 12800, va - 0xB76520)
            cursor += size
        self.assertEqual(cursor, end)
        groups[9] = [(0xB77900, None, 8)]
        self.assertEqual(native_bss_groups.user_groups(groups, start, end), [])

    def test_compact_channel_block_restores_clan_and_both_dictionaries(self):
        slots = {}
        offset = 12512
        for address, width in (
                (0xB7617C, 4), (0xB76568, 132), (0xB76184, 4), (0xB779D0, 4), (0xB76438, 4),
                (0xB76604, 4), (0xB76460, 8), (0xB76468, 4), (0xB766B8, 4), (0xB7646C, 4),
                (0xB768F8, 4), (0xB76470, 4), (0xB768FC, 4), (0xB76478, 12), (0xB76904, 4),
                (0xB76488, 136), (0xB76510, 12), (0xB778D0, 4), (0xB76520, 12), (0xB7690C, 4),
                (0xB76530, 56), (0xB765EC, 4), (0xB76910, 4), (0xB765F0, 4), (0xB76958, 4),
                (0xB765F8, 12), (0xB76608, 56), (0xB76640, 56), (0xB76678, 4), (0xB76AC0, 4),
                (0xB76680, 56), (0xB766BC, 4), (0xB76AC8, 4), (0xB768C0, 56), (0xB76900, 4),
                (0xB76AEC, 4), (0xB76954, 4)):
            slots[f"_{address:x}"] = offset, address, width
            # The lookup queue has four bytes of alignment before the dictionary.
            offset += 16 if address == 0xB765F8 else width
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]
        raw = self.group_fixture(slots, 18596)
        run = native_bss_groups.LOCALE_RUNS
        ordered = native_bss_groups.order_groups(raw, entries, run)
        values = {s.name: s.value for s in CoffObject(ordered).symbols if s.name in slots}
        self.assertEqual(values["_b76520"], 12800)
        for address in (0xB76460, 0xB76468, 0xB7646C, 0xB76470, 0xB76478, 0xB76488,
                        0xB76510, 0xB76530, 0xB76568, 0xB765EC, 0xB765F0, 0xB765F8,
                        0xB76608, 0xB76640, 0xB76678, 0xB76680):
            self.assertEqual(values[f"_{address:x}"] - values["_b76520"], address - 0xB76520)
        self.assertEqual(native_bss_groups.order_groups(ordered, entries, run), ordered)
        wrong = [(va, 128 if va == 0xB76568 else width, name) for va, width, name in entries]
        self.assertEqual(native_bss_groups.order_groups(raw, wrong, run), raw)
        other = self.group_fixture(slots, 18604)
        self.assertEqual(native_bss_groups.order_groups(other, entries, run), other)

    def test_wol_channel_and_clan_array_in_the_full_locale_run(self):
        slots = {}
        offset = 12536
        for address, width in (
                (0xB76460, 8), (0xB76468, 4), (0xB76568, 132), (0xB7646C, 4), (0xB76604, 4),
                (0xB76478, 12), (0xB766B8, 4), (0xB76488, 136), (0xB76510, 12), (0xB778D0, 4),
                (0xB76520, 12), (0xB768F8, 4), (0xB76530, 56), (0xB765EC, 4), (0xB768FC, 4),
                (0xB765F0, 8), (0xB765F8, 12), (0xB7690C, 4), (0xB76608, 56), (0xB76640, 56), (0xB76678, 8),
                (0xB76680, 56), (0xB766BC, 8), (0xB768C0, 56), (0xB76900, 8), (0xB76AC0, 8),
                (0xB76AC8, 8)):
            slots[f"_{address:x}"] = offset, address, width
            offset += width
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]
        raw = self.group_fixture(slots, 18604)
        run = native_bss_groups.LOCALE_RUNS
        ordered = native_bss_groups.order_groups(raw, entries, run)
        values = {s.name: s.value for s in CoffObject(ordered).symbols if s.name in slots}
        for address in (0xB76460, 0xB76468, 0xB7646C, 0xB76478, 0xB76488, 0xB76510, 0xB76520,
                        0xB76530, 0xB76568, 0xB765EC, 0xB765F0, 0xB765F8, 0xB76608):
            self.assertEqual(values[f"_{address:x}"] - values["_b76520"], address - 0xB76520)
        self.assertEqual(values["_b76ac8"], 13216)
        self.assertEqual(native_bss_groups.order_groups(ordered, entries, run), ordered)
        wrong = [(va, 128 if va == 0xB76568 else width, name) for va, width, name in entries]
        self.assertEqual(native_bss_groups.order_groups(raw, wrong, run), raw)

    def test_wol_channel_fallback_rejoins_the_slope_and_sound_groups(self):
        slots = {}
        offset = 12504
        for address, width in (
                (0xB76468, 4), (0xB76568, 132), (0xB7646C, 4), (0xB76604, 4), (0xB76478, 12),
                (0xB766B8, 4), (0xB76488, 136), (0xB76520, 12), (0xB768F8, 4), (0xB76530, 56),
                (0xB76980, 96), (0xB77830, 16), (0xB778D8, 16), (0xB765EC, 4), (0xB768FC, 4),
                (0xB765F0, 4)):
            slots[f"_{address:x}"] = offset, address, width
            offset += width
        slots.update({
            "_counter": (15216, 0xB75F5C, 8), "_slope": (15224, 0xB76460, 8),
            "_sound": (15232, 0xB76510, 12), "_icon": (15244, 0xB778D0, 4),
            "_after": (15248, 0xB768C0, 56),
            "_owner": (17688, 0xB777B0, 108), "_timer": (17800, 0xB778C8, 4),
            "_alloc": (17808, 0xB778F0, 4), "_users": (17816, 0xB77900, 12),
            "_filter": (17832, 0xB779BC, 4), "_allow": (17840, 0xB779F0, 4),
            "_clan1": (17844, 0xB77A04, 132), "_end": (17976, 0xB77AC0, 4),
        })
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]
        raw = self.group_fixture(slots, 18604)
        run = native_bss_groups.WOL_CHANNEL_TAIL
        ordered = native_bss_groups.order_groups(raw, entries, run)
        values = {s.name: s.value for s in CoffObject(ordered).symbols if s.name in slots}
        for name in ("_slope", "_sound", "_b76468", "_b76568", "_b765ec", "_b765f0", "_timer", "_b778d8"):
            self.assertEqual(values[name] - values["_b76520"], slots[name][1] - 0xB76520)
        self.assertEqual(values["_after"], 15248)
        self.assertEqual(values["_end"], 17976)
        self.assertEqual(native_bss_groups.order_groups(ordered, entries, run), ordered)
        wrong = [(va, 8 if va == 0xB76510 else width, name) for va, width, name in entries]
        self.assertEqual(native_bss_groups.order_groups(raw, wrong, run), raw)

    def test_wol_locale_order_preserves_the_queue_and_displaced_groups(self):
        slots = {
            "_locales": (1632, 0x00B76530, 56),
            "_teams": (1688, 0x00B76680, 56),
            "_pings": (1744, 0x00B76970, 12),
            "_channels": (12800, 0x00B76520, 12),
            "_name": (12816, 0x00B765EC, 4),
            "_column": (12820, 0x00B768FC, 4),
            "_flag": (12824, 0x00B765F0, 4),
            "_queue": (12832, 0x00B765F8, 12),
            "_channel_map": (12848, 0x00B76608, 56),
            "_scores": (12904, 0x00B76640, 56),
            "_query": (12960, 0x00B76678, 4),
            "_last": (12968, 0x00B766BC, 4),
            "_a": (12976, 0x00B76980, 112),
            "_b": (13088, 0x00B76A00, 128),
            "_server": (13216, 0x00B76B10, 248),
            "_tail": (13464, 0x00B77A94, 32),
            "_outside": (13496, 0x00B77DF0, 4),
        }
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]
        original = self.group_fixture(slots, 18604)
        run = native_bss_groups.LOCALE_RUNS
        ordered = native_bss_groups.order_groups(original, entries, run)
        values = {s.name: s.value for s in CoffObject(ordered).symbols if s.name in slots}
        for name in ("_pings", "_channels", "_outside"):
            self.assertEqual(values[name], slots[name][0])
        self.assertEqual(values["_locales"] - values["_channels"], 16)
        self.assertEqual(values["_column"] - values["_name"], 4)
        self.assertEqual(values["_queue"] - values["_locales"], 0xC8)
        self.assertEqual(values["_teams"] - values["_scores"], 64)
        self.assertEqual((values["_a"], values["_b"], values["_tail"]), (1632, 12872, 13464))
        self.assertEqual(native_bss_groups.order_groups(ordered, entries, run), ordered)
        bad = [row for row in entries if row[0] != 0x00B76640]
        self.assertEqual(native_bss_groups.order_groups(original, bad, run), original)

        # With the channel pass absent, two eight-byte slots can occupy
        # the queue's position. Restore the same queue-to-dictionary spacing.
        slots["_channels"] = (12784, 0x00B76520, 12)
        slots["_sku"] = (12800, 0x00B779C8, 4)
        slots["_scale"] = (12808, 0x00B77CD8, 8)
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]
        ordered = native_bss_groups.order_groups(self.group_fixture(slots, 18604), entries, run)
        values = {s.name: s.value for s in CoffObject(ordered).symbols if s.name in slots}
        self.assertEqual((values["_channels"], values["_locales"]), (12800, 12816))
        self.assertEqual(len(set(values.values())), len(slots))

    def test_second_interval_requires_the_first_permutation_and_new_boundaries(self):
        slots = {"_a": (0, 0x900008, 8), "_b": (8, 0x900010, 8), "_c": (16, 0x900000, 8)}
        raw = self.group_fixture(slots, 24)
        owner = "test.obj"
        bindings = {owner: [(va, width, name) for name, (_, va, width) in slots.items()]}
        first = (8, 24, 0x900010, 0x900000)
        second = (0, 16, 0x900008, 0x900000)

        def positions(run, following):
            with TemporaryDirectory() as folder:
                path = Path(folder) / owner
                path.write_bytes(raw)
                with patch.dict(native_bss_groups.RUNS, {owner: run}), \
                        patch.dict(native_bss_groups.ADDITIONAL_RUNS, {owner: following}):
                    result, = native_bss_groups.stage([path], Path(folder), bindings)
                obj = CoffObject(result.read_bytes())
                return {s.name: s.value for s in obj.symbols if s.name in slots}

        self.assertEqual(positions(first, second), {"_a": 8, "_b": 16, "_c": 0})
        self.assertEqual(positions(first, first), {"_a": 0, "_b": 16, "_c": 8})
        invalid = (8, 24, 0x900010, 0x900008)
        self.assertEqual(positions(invalid, (8, 24, 0x900010, 0x900000)), {"_a": 0, "_b": 8, "_c": 16})

    def test_globals_rejoins_anims_to_the_player_and_session_runs(self):
        from native_bss import order_globals_storage

        # Compiled offset, CD address and slot size, in compiler order.
        rows = [
            (0x0, 0x8B40C8, 24), (0x18, 0x8B40E8, 24), (0x30, 0xA8ECD8, 8), (0x38, 0xA8EB20, 8),
            (0x40, 0xA83DB0, 8), (0x48, 0x8B4108, 24), (0x60, 0x8B4120, 24), (0x78, 0x8B4168, 8),
            (0x80, 0x8B41E0, 24), (0x98, 0xA83CD9, 3), (0xA0, 0x8B4138, 24), (0xB8, 0x8B4150, 24),
            (0xD0, 0x8B40E0, 8), (0xD8, 0x8B4190, 24), (0xF0, 0x8B4178, 24), (0x108, 0x8B41A8, 24),
            (0x120, 0x8B41C0, 8), (0x128, 0x8B41C8, 24), (0x140, 0x8B41F8, 1884176), (0x1CC150, 0xA80208, 24),
            (0x1CC168, 0xA80228, 24), (0x1CC180, 0xA8E958, 8), (0x1CC188, 0xA802C8, 14736),
            (0x1CFB18, 0xA83C58, 16), (0x1CFB28, 0xA83C68, 24), (0x1CFB40, 0xA83C80, 24),
            (0x1CFB58, 0xA83C98, 24), (0x1CFB70, 0xA83CB8, 24), (0x1CFB88, 0xA83CD0, 4),
            (0x1CFB90, 0xA83ED0, 29452), (0x1D6E9C, 0xA8ED78, 4), (0x1D6EA0, 0xA83CE0, 24),
            (0x1D6EB8, 0xA83CF8, 24), (0x1D6ED0, 0xA83D10, 48), (0x1D6F00, 0xA8ED9C, 1), (0x1D6F08, 0xA83D50, 24),
            (0x1D6F20, 0xA83D48, 1), (0x1D6F21, 0xA83D49, 3), (0x1D6F24, 0xA83D4C, 4), (0x1D6F28, 0xA83D68, 24),
            (0x1D6F40, 0xA8E8C8, 8), (0x1D6F48, 0xA83D80, 24), (0x1D6F60, 0xA83D98, 24), (0x1D6F78, 0xA83E00, 24),
            (0x1D6F90, 0xA83DC8, 24), (0x1D6FA8, 0xA83DE8, 24), (0x1D6FC0, 0xA80220, 8), (0x1D6FC8, 0xA83E18, 16),
            (0x1D6FD8, 0xA83E30, 24), (0x1D6FF0, 0xA83CDC, 4), (0x1D6FF4, 0xA83E48, 128), (0x1D7074, 0xA83ECC, 4),
            (0x1D7078, 0xA8B1DC, 4), (0x1D7080, 0xA8B1E0, 24), (0x1D7098, 0xA8ED64, 4), (0x1D709C, 0xA8B1F8, 4),
            (0x1D70A0, 0xA8ED81, 3), (0x1D70A8, 0xA8EB58, 8), (0x1D70B0, 0xA8EAE4, 4), (0x1D70B8, 0xA8B200, 24),
            (0x1D70D0, 0xA83DBC, 4), (0x1D70D8, 0xA8B218, 24), (0x1D70F0, 0xA8B230, 8),
            (0x1D70F8, 0xA8B238, 12508), (0x1DA1D4, 0xA8E314, 4), (0x1DA1D8, 0xA8E318, 24),
            (0x1DA1F0, 0xA8EC90, 4), (0x1DA1F8, 0xA8E330, 24), (0x1DA210, 0xA8E348, 24), (0x1DA228, 0xA8E360, 24),
            (0x1DA240, 0xA8EC98, 8), (0x1DA248, 0xA8E378, 8), (0x1DA250, 0xA8E380, 16), (0x1DA260, 0xA83D40, 8),
            (0x1DA268, 0xA8E390, 24), (0x1DA280, 0xA8E3A8, 1024), (0x1DA680, 0xA8E7A8, 4),
            (0x1DA684, 0xA8E7AC, 4), (0x1DA688, 0xA83DC0, 8), (0x1DA690, 0xA8E7B0, 276), (0x1DA7A4, 0xA83DB8, 4),
            (0x1DA7A8, 0xA8E8D0, 24), (0x1DA7C0, 0xA83EC8, 4), (0x1DA7C8, 0xA8E8E8, 112), (0x1DA838, 0xA8E960, 8),
            (0x1DA840, 0xA8E968, 24), (0x1DA858, 0xA8E8C4, 4), (0x1DA860, 0xA8E988, 24), (0x1DA878, 0xA83CD4, 3),
            (0x1DA87B, 0xA8E9A0, 1), (0x1DA87C, 0xA8E980, 4), (0x1DA880, 0xA8E9A8, 24), (0x1DA898, 0xA8E9C0, 176),
            (0x1DA948, 0xA8EA70, 116), (0x1DA9C0, 0xA8EAE8, 24), (0x1DA9D8, 0xA8EB00, 24),
            (0x1DA9F0, 0xA8EC68, 12), (0x1DA9FC, 0xA8ED8C, 4), (0x1DAA00, 0xA83DE0, 8), (0x1DAA08, 0xA8EB28, 24),
            (0x1DAA20, 0xA8EB40, 24), (0x1DAA38, 0xA8EB60, 184), (0x1DAAF0, 0xA8EC18, 24),
            (0x1DAB08, 0xA8EC30, 4), (0x1DAB0C, 0xA8EC34, 4), (0x1DAB10, 0xA8EC38, 24), (0x1DAB28, 0xA8EC50, 24),
            (0x1DAB40, 0xA8EC74, 4), (0x1DAB48, 0xA8EC78, 24), (0x1DAB60, 0xA8EC94, 4), (0x1DAB68, 0xA8ECA0, 24),
            (0x1DAB80, 0xA8ECB8, 24), (0x1DAB98, 0xA8ECD0, 1), (0x1DAB99, 0xA8EDDC, 4), (0x1DABA0, 0xA8ECE0, 72),
            (0x1DABE8, 0xA8ED28, 24), (0x1DAC00, 0xA8ED40, 24), (0x1DAC18, 0xA8ED58, 4), (0x1DAC1C, 0xA8ED84, 4),
            (0x1DAC20, 0xA8ED90, 1), (0x1DAC21, 0xA8ED80, 1), (0x1DAC24, 0xA8EDA0, 4), (0x1DAC28, 0x887734, 4),
            (0x1DAC2C, 0x889F64, 1), (0x1DAC2D, 0xA8ED6B, 1), (0x1DAC2E, 0xA8ED5C, 1), (0x1DAC30, 0xA8ED94, 4),
            (0x1DAC34, 0xA8ED98, 4), (0x1DAC38, 0xA8ED63, 1), (0x1DAC39, 0xA8ED61, 1), (0x1DAC3A, 0xA8ED74, 1),
            (0x1DAC3B, 0xA8ED72, 1), (0x1DAC3C, 0xA8ED91, 3), (0x1DAC40, 0xA8ED7C, 4), (0x1DAC44, 0xA8EDD8, 4),
            (0x1DAC48, 0xA8ED5D, 1), (0x1DAC49, 0xA8ED9D, 1),
        ]
        names = {0x887734: "?DAT_00887734@@3PAGA", 0x889F64: "?DAT_00889F64@@3PADA",
                 0xA8ED84: "?Frame@@3HA", 0xA8ED8C: "?_dialog_count@@3HA"}
        for va in (0x8B41C0, 0xA83D49, 0xA8ED64, 0xA8ED81, 0xA8E378, 0xA8EC74, 0xA8EDDC, 0xA8ED91):
            names[va] = f"?flag_{va:x}@@3_NA"
        slots = {names.get(va, f"_{va:x}"): (off, va, size) for off, va, size in rows}
        entries = [(va, size, name) for name, (_, va, size) in slots.items()]
        raw = self.group_fixture(slots, 0x1DAC4A)
        ordered = order_globals_storage(raw, entries)
        obj = CoffObject(ordered)
        values = {slots[s.name][1]: s.value for s in obj.symbols if s.name in slots}
        self.assertEqual(len(obj.sections[0].data), 0x1DAC4A)
        self.assertEqual(values[0xA802C8] + 14736, values[0xA8EB28])
        self.assertEqual(values[0xA8EC18] + 24, values[0xA83C58])
        for va in (0xA83C58, 0xA83C68, 0xA83C80, 0xA83C98, 0xA83CB8, 0xA83CD0, 0xA83CD4,
                   0xA83D4C, 0xA83DB0, 0xA83ED0, 0xA8B230, 0xA8B238, 0xA8E3A8, 0xA8E7B0,
                   0xA8E8E8, 0xA8E960, 0xA8E968, 0xA8E988, 0xA8E9A0, 0xA8E9A8,
                   0xA8E9C0, 0xA8EA70, 0xA8EAE8, 0xA8EB00):
            self.assertEqual(values[va] - values[0xA83CE0], va - 0xA83CE0)
        self.assertEqual(values[0xA8ED84], 0x1DABFC)
        self.assertEqual(values[0xA8ED8C] - values[0xA8ED84], 8)
        self.assertEqual(values[0xA8EDD8], 0x1DAC44)
        self.assertEqual(values[0xA8EA70] - values[0xA8E9C0], 176)
        self.assertEqual(order_globals_storage(ordered, entries), ordered)
        self.assertEqual(order_globals_storage(raw, entries[:-1]), raw)
        for target in (0xA83C58, 0xA83C98, 0xA83CB8, 0xA8B238, 0xA8E9A8, 0xA8E9C0, 0xA8ED40):
            bad = [(va, size - 4 if va == target else size, name) for va, size, name in entries]
            self.assertEqual(order_globals_storage(raw, bad), raw)


    def test_orders_aligned_groups_and_keeps_their_internal_offsets(self):
        writer = ObjectWriter()
        writer.sections.append((".bss", 0xC0400080, bytes(24), ["_a", "_b", "_c", "_d"], False))
        writer.sections.append((".text", 0x60500020, bytes(4), ["_caller"], False, [(0, "_b", REL_DIR32)]))
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        struct.pack_into("<I", raw, 40, 0)
        offsets = {"_a": 0, "_b": 4, "_c": 8, "_d": 16}
        for index, name, *_ in read_symbols(raw):
            if name in offsets:
                struct.pack_into("<I", raw, table + 18 * index + 8, offsets[name])
                struct.pack_into("<H", raw, table + 18 * index + 14, 0)
        raw = bytes(raw)
        entries = [(0x900010, 4, "_a"), (0x900014, 4, "_b"), (0x900000, 8, "_c"), (0x900020, 8, "_d")]
        run = (0, 16, 0x900010, 0x900000)
        result = CoffObject(native_bss_groups.order_groups(raw, entries, run))
        self.assertEqual({s.name: s.value for s in result.symbols if s.name in offsets},
                         {"_a": 8, "_b": 12, "_c": 0, "_d": 16})
        self.assertEqual(CoffObject(raw).sections, result.sections)
        self.assertEqual(native_bss_groups.order_groups(raw, entries[1:], run), raw)
        self.assertEqual(native_bss_groups.order_groups(raw, entries, (0, 12, 0x900010, 0x900000)), raw)
        self.assertEqual(native_bss_groups.order_groups(raw, entries, (0, 16, 0x900010, 0x900008)), raw)
        self.assertEqual(native_bss_groups.order_groups(raw, [(0x900010, 8, "_a"), *entries[1:]], run), raw)

    def test_group_stage_skips_duplicate_owners_and_already_restored_blocks(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            obj = root / "example.obj"
            restored = root / "retail-bss" / obj.name
            bindings = {obj.name: []}
            with patch.dict(native_bss_groups.RUNS, {obj.name: (0, 8, 1, 2)}):
                two = [obj, root / "second" / obj.name]
                self.assertEqual(native_bss_groups.stage(two, root, bindings), two)
                self.assertEqual(native_bss_groups.stage([restored], root, bindings), [restored])
                obj.write_bytes(b"input")
                with patch.object(native_bss_groups, "order_groups", return_value=b"output"):
                    placed, = native_bss_groups.stage([obj], root, bindings)
                    self.assertEqual(placed.read_bytes(), b"output")
                    self.assertEqual(obj.read_bytes(), b"input")
