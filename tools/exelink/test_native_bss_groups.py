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
import native_bss_groups


class NativeBSSGroupTests(unittest.TestCase):
    def test_compact_txtlabel_wraps_palette_and_preserves_shape(self):
        base = 0x00B0F9D8
        widths = {base + i: 4 for i in range(0, 916, 4) if i not in (20, 244, 640)}
        for i in range(652, 744, 4):
            widths[base + i] = widths[base + i + 2] = 2
        offsets = {a: a - base for a in widths}
        for i, slot in ((344, 624), (384, 912), (456, 592), (616, 752)):
            offsets[base + i], offsets[base + slot] = slot, i
        result = native_bss_groups.compact_txtlabel_slots(offsets, widths)
        for i, slot in ((0, 904), (8, 912), (12, 880), (24, 888), (40, 176),
                        (344, 624), (488, 480), (616, 752), (742, 878), (744, 0)):
            self.assertEqual(result[base + i], slot)
        self.assertEqual(native_bss_groups.compact_txtlabel_slots(result, widths), result)
        widths[base + 742] = 4
        self.assertEqual(native_bss_groups.compact_txtlabel_slots(offsets, widths), offsets)
        widths[base + 742] = 2
        offsets[base + 616] = 756
        self.assertEqual(native_bss_groups.compact_txtlabel_slots(offsets, widths), offsets)

    def test_expanded_txtlabel_retains_shapes_and_moves_complete_palette_slots(self):
        base = 0x00B0F9D8
        widths = {base + i: 4 for i in range(0, 920, 4)}
        widths[base + 128] = 8
        del widths[base + 132]
        for i in range(780, 872, 4):
            widths[base + i] = widths[base + i + 2] = 2
        offsets = {a: a - base for a in widths}
        for left, right, width in [(12, 780, 4), (20, 788, 4), (124, 892, 16)]:
            for address, position in list(offsets.items()):
                if left <= position < left + width:
                    offsets[address] = position + right - left
                elif right <= position < right + width:
                    offsets[address] = position + left - right
        offsets[base + 384] = 920
        offsets[base], offsets[base + 4] = 4, 0
        expected = {a: a - base for a in widths}
        expected[base + 384] = 920
        for a, position in list(expected.items()):
            if position < 152:
                expected[a] += 768
            elif 768 <= position < 920:
                expected[a] -= 768
        result = native_bss_groups.txtlabel_slots(offsets, widths)
        self.assertEqual(result, expected)
        self.assertEqual(native_bss_groups.txtlabel_slots(result, widths), result)
        for boundary in (152, 768):
            # An otherwise valid field spanning a cut must stay intact.
            left = base + boundary - 4
            fields = dict(widths)
            fields[left], fields[left + 4] = 6, 2
            shifted = dict(offsets)
            shifted[left + 4] += 2
            self.assertEqual(native_bss_groups.txtlabel_slots(shifted, fields), shifted)
        offsets[base + 128] = 888
        self.assertEqual(native_bss_groups.txtlabel_slots(offsets, widths), offsets)
        offsets[base + 128] = 896
        widths[base + 782] = 4
        self.assertEqual(native_bss_groups.txtlabel_slots(offsets, widths), offsets)

    def test_wol_opponent_words_and_buddy_run(self):
        run = [
            (0xB76AC0, 4), (0xB76954, 4), (0xB76AC8, 4), (0xB76960, 16),
            (0xB76970, 12), (0xB77A8C, 4), (0xB76980, 16), (0xB76990, 56),
            (0xB769C8, 248), (0xB76AC4, 4), (0xB76AEC, 4), (0xB76AD0, 16),
        ]
        offsets = {}
        cursor = 13212
        for address, width in run:
            offsets[address] = cursor
            cursor += width
        widths = dict(run)
        result = native_bss_groups.wol_opponent_slots(offsets, widths)
        pos = 13212
        for address in sorted(result, key=result.get):
            self.assertEqual(result[address], pos)
            self.assertEqual(pos % 8, offsets[address] % 8)
            pos += widths[address]
        self.assertEqual(pos, cursor)
        for address in (0xB76AC0, 0xB76AC4, 0xB76AC8):
            self.assertEqual(result[address] - result[0xB76AC4], address - 0xB76AC4)
        self.assertEqual(native_bss_groups.wol_opponent_slots(result, widths), result)
        widths[0xB769C8] -= 4
        self.assertEqual(native_bss_groups.wol_opponent_slots(offsets, widths), offsets)
        widths[0xB769C8] += 4
        offsets[0xB769CC] = offsets[0xB769C8] + 4
        self.assertEqual(native_bss_groups.wol_opponent_slots(offsets, widths), offsets)

    def test_wol_clan_buffer_preserves_slot_alignment_and_timer_spacing(self):
        run = [
            (0xB76460, 8), (0xB76468, 4), (0xB76568, 132), (0xB7646C, 4),
            (0xB76604, 4), (0xB76478, 12), (0xB766B8, 4), (0xB76488, 136),
            (0xB76510, 12), (0xB778D0, 4), (0xB76520, 12), (0xB768F8, 4),
            (0xB76530, 56), (0xB765EC, 4), (0xB768FC, 4), (0xB765F0, 4),
            (0xB76904, 4), (0xB765F8, 12),
        ]
        offsets = {}
        cursor = 12536
        for address, size in run:
            offsets[address] = cursor
            cursor += size
        widths = dict(run)
        result = native_bss_groups.wol_clan_slots(offsets, widths)
        pos = 12536
        for address in sorted(result, key=result.get):
            self.assertEqual(result[address], pos)
            self.assertEqual(pos % 8, offsets[address] % 8)
            pos += widths[address]
        self.assertEqual(pos, cursor)
        for address in (0xB76478, 0xB76488, 0xB76510, 0xB76520, 0xB76530, 0xB765F8):
            self.assertEqual(result[address] - result[0xB76460], address - 0xB76460)
        self.assertEqual(result[0xB76568] + 132, result[0xB765F0])
        self.assertEqual(native_bss_groups.wol_clan_slots(result, widths), result)
        widths[0xB76568] = 128
        self.assertEqual(native_bss_groups.wol_clan_slots(offsets, widths), offsets)
        widths[0xB76568] = 132
        offsets[0xB7656C] = offsets[0xB76568] + 4
        self.assertEqual(native_bss_groups.wol_clan_slots(offsets, widths), offsets)

    def test_wol_channel_words_require_adjacent_creator_and_language(self):
        offsets = {0xB77E48: 17632, 0xB77E68: 17636, 0xB77E08: 18592,
                   0xB77E4C: 18596, 0xB77E50: 18600}
        widths = dict.fromkeys(offsets, 4)
        expected = dict(offsets)
        expected[0xB77E48], expected[0xB77E08] = 18592, 17632
        self.assertEqual(native_bss_groups.wol_channel_slots(offsets, widths), expected)
        offsets[0xB77E50] = 18604
        self.assertEqual(native_bss_groups.wol_channel_slots(offsets, widths), offsets)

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

    def test_progress_and_persona_keep_the_first_geometry_pair(self):
        for name in ("progress.obj", "wolpersonainformation.obj"):
            run = native_bss_groups.GEOMETRY_RUNS[name]
            _, end, first, last = run
            slots = {"_CELL_LEPTON_DIAG": (0, first, 8), "_RAD_60": (8, first + 8, 8),
                     "_RAD_90": (16, first - 32, 8), "_RECT_NONE": (24, first - 24, 16),
                     "_CELL_NONE": (40, first - 8, 4), "_slope": (48, first + 16, 8),
                     "_tail": (end - 8, last, 8)}
            raw = self.group_fixture(slots, end)
            entries = [(va, width, key) for key, (_, va, width) in slots.items()]
            ordered = native_bss_groups.order_groups(raw, entries, run)
            positions = {s.name: s.value for s in CoffObject(ordered).symbols if s.name in slots}
            self.assertEqual(positions["_CELL_LEPTON_DIAG"], 0)
            self.assertEqual(positions["_RAD_60"], 8)
            self.assertEqual(positions["_slope"], 16)
            self.assertEqual(positions["_RAD_90"], end - 32)
            entries[1] = (first + 12, 4, "_RAD_60")
            self.assertEqual(native_bss_groups.order_groups(raw, entries, run), raw)

    def test_final_interval_checks_post_sort_boundaries(self):
        slots = {"_a": (0, 0x900018, 8), "_b": (8, 0x900008, 8),
                 "_c": (16, 0x900010, 8), "_d": (24, 0x900000, 8)}
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]
        raw = self.group_fixture(slots, 32)
        with TemporaryDirectory() as folder:
            path = Path(folder) / "example.obj"
            path.write_bytes(raw)
            with patch.dict(native_bss_groups.RUNS, {path.name: (0, 16, 0x900018, 0x900008)}), \
                    patch.dict(native_bss_groups.ADDITIONAL_RUNS, {path.name: (8, 24, 0x900018, 0x900010)}), \
                    patch.dict(native_bss_groups.FINAL_RUNS, {path.name: (16, 32, 0x900018, 0x900000)}):
                result, = native_bss_groups.stage([path], Path(folder), {path.name: entries})
                ordered = CoffObject(result.read_bytes())
                self.assertEqual({s.name: s.value for s in ordered.symbols if s.name in slots},
                                 {"_b": 0, "_c": 8, "_d": 16, "_a": 24})
                native_bss_groups.FINAL_RUNS[path.name] = (16, 32, 0x900010, 0x900000)
                result, = native_bss_groups.stage([path], Path(folder), {path.name: entries})
                self.assertEqual(next(s.value for s in CoffObject(result.read_bytes()).symbols
                                      if s.name == "_d"), 24)

    def test_walk_diagonal_requires_the_retail_rad_60_neighbour(self):
        run = native_bss_groups.RUNS["walk.obj"]
        first = run[2]
        slots = {"_RAD_45": (0, first + 8, 8), "_RAD_60": (8, first - 32, 8),
                 "_prefix": (16, first - 88, 8), "_diag": (24, first, 8),
                 "_rest": (32, first - 80, 40), "_coord": (72, first - 16, 16),
                 "_CELL_LEPTON_DIAG": (88, first - 40, 8), "_end": (96, first + 16, 32)}
        raw = self.group_fixture(slots, 128)

        def positions():
            rows = [(va, width, name) for name, (_, va, width) in slots.items()]
            ordered = CoffObject(native_bss_groups.order_groups(raw, rows, run))
            return {s.name: s.value for s in ordered.symbols if s.name in slots}

        self.assertEqual(positions()["_CELL_LEPTON_DIAG"], 0)
        self.assertEqual(positions()["_RAD_45"], 88)
        self.assertEqual(positions()["_RAD_60"], 8)
        slots["_RAD_60"] = (8, first - 24, 8)
        self.assertEqual(positions()["_CELL_LEPTON_DIAG"], 88)
        self.assertEqual(positions()["_RAD_45"], 0)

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

    def test_wol_alternate_intervals_require_every_boundary(self):
        slots = {"_a": (0, 0x900008, 8), "_b": (8, 0x900000, 8),
                 "_c": (16, 0x900018, 8), "_d": (24, 0x900010, 8)}
        entries = [(va, width, name) for name, (_, va, width) in slots.items()]
        raw = self.group_fixture(slots, 32)
        runs = ((0, 16, 0x900008, 0x900000), (16, 32, 0x900018, 0x900010))
        ordered = native_bss_groups.order_wol_flag_runs(raw, entries, runs)
        self.assertEqual({s.name: s.value for s in CoffObject(ordered).symbols if s.name in slots},
                         {"_b": 0, "_a": 8, "_d": 16, "_c": 24})
        self.assertEqual(native_bss_groups.order_wol_flag_runs(raw, entries[:-1], runs), raw)
        self.assertEqual(native_bss_groups.order_wol_flag_runs(ordered, entries, runs), ordered)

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
