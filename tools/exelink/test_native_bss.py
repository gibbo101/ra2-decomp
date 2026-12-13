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
from native_bss import (PLAYER_NEXT, PLAYER_STORAGE, PLAYER_WINDOW, RULES_WINDOWS, block_entries,
                        order_data_only, order_rules_windows, order_surface_storage, reorder,
                        reorder_player_storage, stage)

BINDINGS = {"_first": (0x900004, 4), "_second": (0x900000, 4)}


def fixture(target="_first", first_size=4, extra_comdat=False, comdat_size=1):
    writer = ObjectWriter()
    writer.sections.extend((
        (".bss", 0xC0300080, bytes(first_size + 4), ["_first", "_second"], False),
        (".text", 0x60500020, bytes(4), ["_use"], False, [(0, target, REL_DIR32)]),
    ))
    extras = {}
    if isinstance(extra_comdat, dict):
        extras = extra_comdat
    elif extra_comdat:
        name = extra_comdat if isinstance(extra_comdat, str) else "_empty_literal"
        extras[name] = comdat_size
    for name, width in extras.items():
        writer.sections.append((".bss", 0xC0301080, bytes(width), [name], True))
    raw = bytearray(writer.build())
    table, = struct.unpack_from("<I", raw, 8)
    struct.pack_into("<I", raw, 40, 0)  # uninitialized section has no file-backed bytes
    for i in range(len(extras)):
        struct.pack_into("<I", raw, 120 + 40 * i, 0)
    for index, name, *_ in read_symbols(raw):
        if name in BINDINGS:
            struct.pack_into("<IH", raw, table + 18 * index + 8, first_size if name == "_second" else 0, 1)
        if name in BINDINGS or name in extras:
            struct.pack_into("<H", raw, table + 18 * index + 14, 0)
    return bytes(raw)


class NativeBSSTests(unittest.TestCase):
    def test_player_window_preserves_neighbour_and_relocation_indices(self):
        names = [*PLAYER_STORAGE, PLAYER_NEXT]
        writer = ObjectWriter()
        writer.sections.extend((
            (".bss", 0xC0400080, bytes(64), names, False),
            (".text", 0x60500020, bytes(4), ["_use"], False, [(0, names[0], REL_DIR32)]),
        ))
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        struct.pack_into("<I", raw, 40, 0)
        offsets = {name: offset + 8 for name, (_, _, offset) in PLAYER_STORAGE.items()}
        offsets[PLAYER_NEXT] = 40
        indices = {}
        for i, name, _, _, _, _ in read_symbols(raw):
            if name in offsets:
                struct.pack_into("<IHH", raw, table + 18 * i + 8, offsets[name], 1, 0)
                indices[name] = i
        begin, end = PLAYER_WINDOW
        rows = [(address, width, name, "globals.obj") for name, (address, width, _) in PLAYER_STORAGE.items()]
        rows.append((end, 24, PLAYER_NEXT, "globals.obj"))
        before = bytes(raw)
        updated = reorder_player_storage(before, rows)
        after = CoffObject(updated)
        self.assertNotEqual(before, updated)
        self.assertEqual(after.sections, CoffObject(before).sections)
        self.assertEqual({s.name: (s.index, s.value) for s in after.symbols if s.name in offsets},
                         {**{n: (indices[n], a - begin + 8) for n, (a, _, _) in PLAYER_STORAGE.items()},
                          PLAYER_NEXT: (indices[PLAYER_NEXT], 40)})
        self.assertEqual(reorder_player_storage(before, rows[:-1]), before)
        self.assertEqual(reorder_player_storage(before, [*rows, (begin, 1, "_collision", "other.obj")]), before)
        struct.pack_into("<I", raw, table + 18 * indices[names[0]] + 8, 31)
        self.assertEqual(reorder_player_storage(bytes(raw), rows), bytes(raw))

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

    def test_rules_windows_use_retail_order_and_preserve_surrounding_slots(self):
        slots = [("_prefix", 0, 144), ("_middle", 264, 176)]
        for start, members in RULES_WINDOWS:
            for name, width in members:
                slots.append((name, start, width))
                start += width

        writer = ObjectWriter()
        writer.sections.append((".bss", 0xC0400080, bytes(560),
                                [name for name, _, _ in slots], False))
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        struct.pack_into("<I", raw, 40, 0)
        offsets = {name: offset for name, offset, _ in slots}
        for index, name, *_ in read_symbols(raw):
            if name in offsets:
                struct.pack_into("<IHH", raw, table + 18 * index + 8, offsets[name], 1, 0)
        original = bytes(raw)
        bindings = {name: (0x900000 + offset, width) for name, offset, width in slots}
        # Move an eight-byte value ahead of AIINI, and put the slope before RA2MDINI.
        bindings["_LEPTONS_PER_PIXEL"] = (0x901000, 8)
        bindings["_CELL_SLOPE_ANGLE"] = (0x9001B0, 8)
        bindings["?RA2MDINI@@3VCCINIClass@@A"] = (0x9001B8, 88)
        updated = order_rules_windows(original, bindings)
        result = CoffObject(updated)
        positions = {sym.name: sym.value for sym in result.symbols}
        self.assertEqual(result.sections, CoffObject(original).sections)
        self.assertEqual([positions[n] for n in ("_prefix", "_middle", "_LEPTONS_PER_PIXEL",
                                                 "_CELL_SLOPE_ANGLE", "?RA2MDINI@@3VCCINIClass@@A")],
                         [0, 264, 256, 440, 448])
        self.assertEqual(order_rules_windows(updated, bindings), updated)
        self.assertEqual(order_rules_windows(original, {**bindings, "_COORD_NONE": (0x900098, 12)}),
                         original)

    def test_leaves_an_uninitialised_comdat_unchanged(self):
        original = fixture(extra_comdat=True)
        bindings = {**BINDINGS, "_first": (0x90000C, 4)}
        reordered = reorder(original, bindings, (0x900000, 0x900010, 8), ((0x900004, 0x90000C),))
        self.assertNotEqual(reordered, original)
        self.assertEqual(CoffObject(reordered).sections[1:], CoffObject(original).sections[1:])

    def test_audited_block_leaves_both_literal_widths_or_the_atl_triplet_intact(self):
        extent = (0x900000, 0x900008, 8)
        literals = {"??_C@_00A@?$AA@": 1, "??_C@_11A@?$AA?$AA@": 2}
        atl = {"?ATL_CREATE_OBJECT@CComApartment@ATL@@2IA": 4,
               "?m_libid@CComModule@ATL@@2U_GUID@@A": 16, "?_pModule@ATL@@3PAVCComModule@1@A": 4}
        for labels in (literals, atl):
            raw = fixture(extra_comdat=labels)
            self.assertEqual(reorder(raw, BINDINGS), raw)
            result = reorder(raw, BINDINGS, extent)
            self.assertNotEqual(result, raw)
            self.assertEqual(CoffObject(result).sections[1:], CoffObject(raw).sections[1:])
            wrong = {**labels, next(iter(labels)): 8}
            raw = fixture(extra_comdat=wrong)
            self.assertEqual(reorder(raw, BINDINGS, extent), raw)
        module = "?_pModule@ATL@@3PAVCComModule@1@A"
        inside = [(0x900000, 4, "_second"), (0x900004, 4, "_first")]
        raw = fixture(extra_comdat=atl)
        self.assertEqual(block_entries(raw, inside + [(0x910000, 4, module)], extent), inside)
        self.assertEqual(block_entries(raw, inside + [(0x910000, 8, module)], extent), [])
        for labels in (dict(list(atl.items())[:2]), {**literals, "_extra": 4}):
            raw = fixture(extra_comdat=labels)
            self.assertEqual(reorder(raw, BINDINGS, extent), raw)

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

    def test_window_storage_preserves_both_ime_buffers_and_their_neighbours(self):
        from native_bss import order_window_storage

        names = {48: "_CELL_SLOPE_ANGLE", 60: "?IMEResultString@@3PAGA",
                 616: "?IMECompositionString@OwnerDraw@@3PAGA",
                 1204: "?IMECompositionStringLength@OwnerDraw@@3HA", 1216: "?IMEResult@@3HA"}
        widths = (8, 16, 4, 8, 8, 8, 4, 516, 4, 16, 8, 8, 516, 8, 12, 4, 8, 4, 4, 4, 4, 4, 4, 4, 1, 3, 4, 4, 4, 4)
        offsets = (0, 8, 24, 32, 40, 48, 56, 60, 576, 584, 600, 608, 616, 1136, 1144, 1156, 1160, 1168, 1172,
                   1176, 1180, 1184, 1188, 1196, 1200, 1201, 1204, 1208, 1212, 1216)
        source = (16, 48, 68, 120, 8, 152, 88, 164, 92, 104, 40, 0, 688, 80, 136, 680, 96, 1212, 1216,
                  160, 32, 72, 64, 128, 28, 76, 684, 1204, 1208, 24)
        bindings = {names.get(x, str(x)): (0x00B730B0 + x, width) for x, width in zip(offsets, widths)}
        positions = dict(zip(bindings, source))
        writer = ObjectWriter()
        writer.sections.append((".bss", 0xC0400080, bytes(1220), list(bindings), False))
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        struct.pack_into("<I", raw, 40, 0)
        for index, name, *_ in read_symbols(raw):
            if name in positions:
                struct.pack_into("<IH", raw, table + 18 * index + 8, positions[name], 1)
                struct.pack_into("<H", raw, table + 18 * index + 14, 0)
        raw = bytes(raw)
        ordered = order_window_storage(raw, bindings)
        values = {s.name: s.value for s in CoffObject(ordered).symbols if s.name in bindings}
        self.assertEqual([values[names[i]] for i in (48, 60, 616, 1204, 1216)], [152, 164, 688, 1204, 1216])
        self.assertEqual((values["56"], values["576"]), (160, 680))
        self.assertEqual(CoffObject(ordered).sections, CoffObject(raw).sections)
        wrong = {**bindings, names[60]: (0x00B730EC, 514)}
        self.assertEqual(order_window_storage(raw, wrong), raw)

    def test_house_window_preserves_external_slots_and_extent(self):
        from native_bss import order_house_window

        rows = [(0x0089C374, 4, "?DAT_0089C374@@3PAVHouseClass@@A", "house.obj"),
                (0x00A8F040, 4, "?DAT_00A8F040@@3HA", "house.obj")]
        cursor = 0x00A8EF58
        widths = (8, 8, 16, 32, 4, 8, 32, 24, 8, 4, 8, 12, 4, 8, 8, 8, 12, 4, 8, 4, 4)
        names = {0: "_RAD_90", 19: "_LEVEL_LEPTON_H"}
        for i, width in enumerate(widths):
            if width % 8 == 0:
                cursor = (cursor + 7) & ~7
            rows.append((cursor, width, names.get(i, f"_item{i}"), "house.obj"))
            cursor += width
        self.assertEqual(cursor, 0x00A8F040)
        layout = {name: va - 0x00A8EF58 + 16 for va, _, name, _ in rows[2:]}
        layout.update({rows[0][2]: 0, rows[1][2]: 8})
        writer = ObjectWriter()
        writer.sections.append((".bss", 0xC0400080, bytes(248), list(layout), False))
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        struct.pack_into("<I", raw, 40, 0)
        for index, name, *_ in read_symbols(raw):
            if name in layout:
                offset = {16: 24, 24: 16}.get(layout[name], layout[name])
                struct.pack_into("<IhH", raw, table + 18 * index + 8, offset, 1, 0)
        raw = bytes(raw)
        fixed = order_house_window(raw, rows)
        self.assertEqual({s.name: s.value for s in CoffObject(fixed).symbols if s.name in layout}, layout)
        self.assertEqual(CoffObject(raw).sections, CoffObject(fixed).sections)
        self.assertEqual(order_house_window(raw, rows[1:]), raw)
        self.assertEqual(order_house_window(raw, rows + [(0x00A8EF60, 4, "_other", "other.obj")]), raw)

    def test_requires_full_non_overlapping_layout_with_same_extent(self):
        original = fixture()
        for bindings in ({"_first": BINDINGS["_first"]},
                         {**BINDINGS, "_first": (0x900008, 4)},
                         {**BINDINGS, "_first": (0x900000, 4)},
                         {**BINDINGS, "_second": (0x900001, 3)}):
            with self.subTest(bindings=bindings):
                self.assertEqual(reorder(original, bindings), original)

    def test_in_place_requires_exact_bounds_even_when_the_block_size_is_unchanged(self):
        original = fixture(extra_comdat="??_C@_00A@?$AA@")
        self.assertEqual(reorder(original, BINDINGS, keep_size=True), original)
        wrong = (0x900000, 0x900008, 12)
        self.assertEqual(reorder(original, BINDINGS, wrong, keep_size=True), original)
        ordered = reorder(original, BINDINGS, (0x900000, 0x900008, 8), keep_size=True)
        self.assertNotEqual(ordered, original)
        self.assertEqual(CoffObject(ordered).sections, CoffObject(original).sections)
        self.assertEqual(CoffObject(ordered).symbols[-1], CoffObject(original).symbols[-1])

    def test_in_place_layout_preserves_both_size_records_and_rejects_growth(self):
        raw = bytearray(fixture(first_size=8))
        struct.pack_into("<I", raw, 20 + 36, 0xC0400080)
        small = bytes(raw)
        grow = {"_first": (0x900008, 8), "_second": (0x900000, 4)}
        proof = (0x900000, 0x900010, 12)
        self.assertEqual(reorder(small, grow, proof, keep_size=True), small)
        large = reorder(small, grow, proof)
        shrink = {"_first": (0x900000, 8), "_second": (0x900008, 4)}
        ordered = reorder(large, shrink, (0x900000, 0x90000C, 16), keep_size=True)
        self.assertEqual(CoffObject(ordered).sections, CoffObject(large).sections)
        table, = struct.unpack_from("<I", ordered, 8)
        self.assertEqual(struct.unpack_from("<I", ordered, table + 18), (16,))
        self.assertEqual({s.name: s.value for s in CoffObject(ordered).symbols if s.name in shrink},
                         {"_first": 0, "_second": 8})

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


class PairedExtentsTests(unittest.TestCase):
    def test_only_accepts_both_extents_together(self):
        from native_bss import paired_extents

        directory = Path("out/retail-bss")
        tab, tactical, other = Path("tab.obj"), Path("tactical.obj"), Path("other.obj")
        changed = [directory / "src" / tab, directory / tactical, directory / other]
        original = [tab, tactical, other]
        self.assertEqual(paired_extents(original, changed.copy(), directory), changed)
        for first, second in [(tab, changed[1]), (changed[0], tactical), (tab, tactical)]:
            self.assertEqual(paired_extents(original, [first, second, changed[2]], directory),
                             [tab, tactical, changed[2]])
        self.assertEqual(paired_extents([tab], changed[:1], directory), [tab])
        self.assertEqual(paired_extents(original + [tab], changed + [tab], directory),
                         [tab, tactical, changed[2], tab])
        grouped = Path("out/retail-bss-groups/tab.obj")
        self.assertEqual(paired_extents(original, [grouped, *changed[1:]], directory),
                         [grouped, tactical, changed[2]])


if __name__ == "__main__":
    unittest.main()
