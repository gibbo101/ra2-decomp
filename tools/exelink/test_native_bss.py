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
from native_bss import block_entries, order_data_only, order_surface_storage, reorder, stage

BINDINGS = {"_first": (0x900004, 4), "_second": (0x900000, 4)}


def fixture(target="_first", first_size=4, extra_comdat=False):
    writer = ObjectWriter()
    writer.sections.extend((
        (".bss", 0xC0300080, bytes(first_size + 4), ["_first", "_second"], False),
        (".text", 0x60500020, bytes(4), ["_use"], False, [(0, target, REL_DIR32)]),
    ))
    if extra_comdat:
        name = extra_comdat if isinstance(extra_comdat, str) else "_empty_literal"
        writer.sections.append((".bss", 0xC0301080, bytes(1), [name], True))
    raw = bytearray(writer.build())
    table, = struct.unpack_from("<I", raw, 8)
    struct.pack_into("<I", raw, 40, 0)  # uninitialized section has no file-backed bytes
    if extra_comdat:
        struct.pack_into("<I", raw, 120, 0)
    for index, name, *_ in read_symbols(raw):
        if name in BINDINGS:
            struct.pack_into("<IH", raw, table + 18 * index + 8, first_size if name == "_second" else 0, 1)
        if name in BINDINGS or name == extra_comdat:
            struct.pack_into("<H", raw, table + 18 * index + 14, 0)
    return bytes(raw)


class NativeBSSTests(unittest.TestCase):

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

    def test_reorders_symbols_with_same_section_and_relocation(self):
        original = fixture()
        raw = reorder(original, BINDINGS)
        before, after = CoffObject(original), CoffObject(raw)
        self.assertEqual(len(raw), len(original))
        self.assertEqual(before.sections, after.sections)
        definitions = {sym.name: (sym.index, sym.section, sym.value) for sym in after.symbols}
        first, second = (next(s for s in before.symbols if s.name == k) for k in BINDINGS)
        self.assertEqual(definitions[first.name], (first.index, first.section, 4))
        self.assertEqual(definitions[second.name], (second.index, second.section, 0))

    def test_leaves_an_uninitialised_comdat_unchanged(self):
        original = fixture(extra_comdat=True)
        bindings = {**BINDINGS, "_first": (0x90000C, 4)}
        reordered = reorder(original, bindings, (0x900000, 0x900010, 8), ((0x900004, 0x90000C),))
        self.assertNotEqual(reordered, original)
        self.assertEqual(CoffObject(reordered).sections[1:], CoffObject(original).sections[1:])

    def test_verified_extent_can_exclude_the_separate_empty_string(self):
        original = fixture(extra_comdat="??_C@_00A@?$AA@")
        extent = (0x900000, 0x900008, 8)
        self.assertEqual(reorder(original, BINDINGS), original)
        self.assertEqual(reorder(original, BINDINGS, (0x900000, 0x90000C, 8)), original)
        updated = reorder(original, BINDINGS, extent)
        self.assertNotEqual(updated, original)
        self.assertEqual(CoffObject(updated).sections[2], CoffObject(original).sections[2])
        self.assertEqual(CoffObject(updated).symbols[-1], CoffObject(original).symbols[-1])
        other = fixture(extra_comdat="_unrelated_bss")
        self.assertEqual(reorder(other, BINDINGS, extent), other)

    def test_requires_full_non_overlapping_layout_with_same_extent(self):
        original = fixture()
        for bindings in ({"_first": BINDINGS["_first"]},
                         {**BINDINGS, "_first": (0x900008, 4)},
                         {**BINDINGS, "_first": (0x900000, 4)},
                         {**BINDINGS, "_second": (0x900001, 3)}):
            with self.subTest(bindings=bindings):
                self.assertEqual(reorder(original, bindings), original)

    def test_resizes_only_when_sizes_addresses_and_padding_are_verified(self):
        raw = bytearray(fixture(first_size=8))
        struct.pack_into("<I", raw, 20 + 36, 0xC0400080)  # eight-byte section alignment
        original = bytes(raw)
        bindings = {"_first": (0x900008, 8), "_second": (0x900000, 4)}
        proof = (0x900000, 0x900010, 12)
        self.assertEqual(reorder(original, bindings), original)
        self.assertEqual(reorder(original, bindings, (*proof[:2], 8)), original)
        self.assertEqual(reorder(original, bindings, (0x900000, 0x900018, 12)), original)
        self.assertEqual(reorder(original, {**bindings, "_first": (0x900006, 10)}, proof), original)
        # Both the section header and its auxiliary symbol record describe the new extent.
        reordered = reorder(original, bindings, proof)
        table, = struct.unpack_from("<I", reordered, 8)
        self.assertEqual(struct.unpack_from("<I", reordered, table + 18), (16,))
        old, new = CoffObject(original), CoffObject(reordered)
        self.assertEqual(new.sections[0].data, bytes(16))
        self.assertEqual(new.sections[1:], old.sections[1:])
        self.assertEqual({s.name: s.value for s in new.symbols if s.name in bindings},
                         {"_first": 8, "_second": 0})

    def test_keeps_a_verified_unnamed_span_without_inventing_symbols(self):
        original = fixture()
        bindings = {**BINDINGS, "_first": (0x901004, 4)}
        extent = (0x900000, 0x901008, 8)
        reserved = ((0x900004, 0x901004),)
        self.assertEqual(reorder(original, bindings, extent), original)
        self.assertEqual(reorder(original, bindings, reserved=reserved), original)
        self.assertEqual(reorder(original, bindings, extent, ((0x900000, 0x901004),)), original)
        updated = CoffObject(reorder(original, bindings, extent, reserved))
        old = CoffObject(original)
        self.assertEqual(updated.sections[0].data, bytes(4104))
        self.assertEqual(updated.sections[1:], old.sections[1:])
        self.assertEqual([sym.name for sym in updated.symbols], [sym.name for sym in old.symbols])
        self.assertEqual({s.name: s.value for s in updated.symbols if s.name in bindings},
                         {"_first": 4100, "_second": 0})
        padded = bytearray(original)
        struct.pack_into("<I", padded, 20 + 36, 0xC0400080)
        padded_end = (0x900000, 0x901008, 8)
        padded_bindings = {**bindings, "_first": (0x901000, 4)}
        padded_span = ((0x900004, 0x901000),)
        section = CoffObject(reorder(bytes(padded), padded_bindings, padded_end, padded_span)).sections[0]
        self.assertEqual(len(section.data), 4104)

    def test_file_backed_bss_requires_zero_bytes_and_a_qualified_owner(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            for name in ("data", "wpaudio", "vqalib"):
                (root / name).mkdir()
            (root / "data/native_bss_extents.csv").touch()
            (root / "data/native_bss_unnamed.csv").write_text(
                "object,retail_begin,retail_end,compiled_size,unnamed_spans\n"
                "wpaudio/audio.obj,0x900000,0x900010,8,0x900004:0x90000C\n",
                encoding="ascii")
            work = [root / name / "audio.obj" for name in ("wpaudio", "vqalib")]
            for path in work:
                path.write_bytes(fixture())
            retail_path, totals = root / "game.exe", root / "totals.json"
            retail_path.touch()
            totals.touch()
            files = SimpleNamespace(ROOT=root, RETAIL=retail_path, TOTALS=totals)
            symbols = [(".data", 0x900000, 4, "_second", "bss", "audio.obj"),
                       (".data", 0x90000C, 4, "_first", "bss", "audio.obj")]
            image = SimpleNamespace(by_name={".data": (0x8FFF00, 0x1000, 0, 0x108)},
                                    fill=lambda _, size: bytes(size))
            with patch("native_bss.paths", files), patch("native_bss.Retail", return_value=image):
                staged = stage(work, root, root / "stage", {"symbols": symbols})
                self.assertNotEqual(staged[0], work[0])
                self.assertEqual(staged[1], work[1])
                self.assertEqual(len(CoffObject(staged[0].read_bytes()).sections[0].data), 16)
                conflicting = symbols + [(".data", 0x900004, 1, "value", "global", "another.obj")]
                self.assertEqual(stage(work, root, root / "stage", {"symbols": conflicting}), work)
                image.fill = lambda _, size: b"\x01" * size
                self.assertEqual(stage(work, root, root / "stage", {"symbols": symbols}), work)

    def test_verified_extent_can_end_before_the_next_section_alignment(self):
        raw = bytearray(fixture(first_size=12))
        struct.pack_into("<I", raw, 20 + 36, 0xC0400080)
        original = bytes(raw)
        bindings = {"_first": (0x900008, 12), "_second": (0x900000, 4)}
        self.assertEqual(reorder(original, bindings), original)
        self.assertEqual(reorder(original, bindings, (0x900000, 0x900017, 16)), original)

        reordered = CoffObject(reorder(original, bindings, (0x900000, 0x900014, 16)))
        self.assertEqual(len(reordered.sections[0].data), 20)
        self.assertEqual({s.name: s.value for s in reordered.symbols if s.name in bindings},
                         {"_first": 8, "_second": 0})

    def test_only_confirmed_commons_outside_the_extent_are_ignored(self):
        writer = ObjectWriter()
        writer.add_common("_common", 4)
        raw = writer.build()
        extent = (0x900000, 0x900008, 8)
        inside = [(0x900000, 4, "_first"), (0x900004, 4, "_second")]
        matched = [*inside, (0x901000, 4, "_common")]
        self.assertEqual(block_entries(raw, matched, None), matched)
        self.assertEqual(block_entries(raw, matched, extent), inside)
        for outlier in ((0x901000, 8, "_common"), (0x900006, 4, "_common"), (0x901000, 4, "_missing")):
            with self.subTest(outlier=outlier):
                self.assertEqual(block_entries(raw, [*inside, outlier], extent), [])

    def test_orders_a_standalone_definition_at_the_next_aligned_block(self):
        with TemporaryDirectory() as directory:
            stand = Path(directory) / "single.obj"
            neighbour = Path(directory) / "next.obj"
            writer = ObjectWriter()
            writer.sections.append((".bss", 0xC0300080, bytes(1), ["_flag"], False))
            raw = bytearray(writer.build())
            struct.pack_into("<I", raw, 40, 0)
            stand.write_bytes(raw)
            raw = bytearray(fixture())
            struct.pack_into("<I", raw, 20 + 36, 0xC0400080)
            neighbour.write_bytes(raw)

            rows = [(0x900000, 1, "_flag", stand.name), (0x900008, 4, "_first", neighbour.name)]
            self.assertEqual(order_data_only([neighbour, stand], rows), [stand, neighbour])
            for misplaced in (
                (0x900010, 4, "_first", neighbour.name),  # a hole larger than alignment
                (0x900008, 4, "_second", neighbour.name),  # inside the next block
                (0x900000, 4, "_first", neighbour.name),  # overlapping ownership
            ):
                with self.subTest(misplaced=misplaced):
                    self.assertEqual(order_data_only([neighbour, stand], [rows[0], misplaced]),
                                     [neighbour, stand])

    def test_orders_surface_after_the_verified_script_boundary(self):
        with TemporaryDirectory() as directory:
            surface = Path(directory) / "_surface.obj"
            script = Path(directory) / "_script.obj"
            source = Path(directory) / "_source.obj"
            names = [f"_surface_{index}" for index in range(10)] + ["?TacticalMap@@3PAVTactical@@A"]
            flag = "?HicolorFlag@@3_NA"
            writer = ObjectWriter()
            writer.sections.extend((
                (".bss", 0xC0300080, bytes(44), names, False),
                (".data", 0xC0100040, b"\1", [flag], False),
            ))
            raw = bytearray(writer.build())
            table, = struct.unpack_from("<I", raw, 8)
            for index, name, *_ in read_symbols(raw):
                if name in names:
                    struct.pack_into("<I", raw, table + 18 * index + 8, names.index(name) * 4)
            surface.write_bytes(raw)

            writer = ObjectWriter()
            writer.sections.append((".bss", 0xC0400080, bytes(132), ["_LEVEL_LEPTON_H"], False))
            raw = bytearray(writer.build())
            table, = struct.unpack_from("<I", raw, 8)
            index, = [index for index, name, *_ in read_symbols(raw) if name == "_LEVEL_LEPTON_H"]
            struct.pack_into("<I", raw, table + 18 * index + 8, 128)
            script.write_bytes(raw)

            writer = ObjectWriter()
            writer.sections.append((".data", 0xC0300040, b"Air\0", ["_direction"], False))
            source.write_bytes(writer.build())

            rows = [(0x8872FC + i * 4, 4, name, surface.name) for i, name in enumerate(names)]
            rows.append((0x8872F8, 4, "_LEVEL_LEPTON_H", script.name))
            objects = [surface, script, source]
            initialized = [(0x8175B0, 1, flag, surface.name)]
            retail = type("Retail", (), {"fill": lambda self, start, size: b"\1"})()
            self.assertEqual(order_surface_storage(objects, rows, initialized, retail), [script, source, surface])
            self.assertEqual(order_surface_storage(objects, rows[1:], initialized, retail), objects)
            self.assertEqual(order_surface_storage(objects, rows, [], retail), objects)

    def test_leaves_sections_referenced_through_the_section_symbol_untouched(self):
        raw = bytearray(fixture())
        reloc, = struct.unpack_from("<I", raw, 20 + 40 + 24)
        struct.pack_into("<I", raw, reloc + 4, 0)  # the .bss section symbol
        self.assertEqual(reorder(bytes(raw), BINDINGS), bytes(raw))


if __name__ == "__main__":
    unittest.main()
