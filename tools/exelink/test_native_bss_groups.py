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
