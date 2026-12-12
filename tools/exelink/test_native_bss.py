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
from native_bss import (block_entries, globals_neighbors, globals_window, globals_outlist, order_data_only, order_surface_storage,
                        reorder, stage)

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
    def test_places_the_globals_vector_before_the_queue(self):
        raw = bytearray(fixture(first_size=8))
        table, = struct.unpack_from("<I", raw, 8)
        section = next(index for index, name, *_ in read_symbols(raw) if name == ".bss")
        struct.pack_into("<I", raw, 20 + 16, 32)
        struct.pack_into("<I", raw, table + 18 * (section + 1), 32)
        raw = bytes(raw)
        with patch("native_bss.GLOBALS_NEIGHBORS", ((0x008B41E0, 24, "left"),)):
            entries = [(0x008B41F8, 8, "_first"), (0x008B41E0, 24, "_second")]
            fixed = globals_neighbors(raw, entries)
            self.assertEqual({s.name: s.value for s in CoffObject(fixed).symbols if s.name in BINDINGS},
                             {"_second": 0, "_first": 24})
            self.assertEqual(globals_neighbors(raw, [entries[0], (0x008B41E0, 16, "_second")]), raw)

    def test_adjacent_globals_keep_their_storage_and_relocations(self):
        raw = bytearray(fixture(first_size=8))
        symbol_table, = struct.unpack_from("<I", raw, 8)
        struct.pack_into("<I", raw, 20 + 16, 16)
        section_symbol = next(index for index, name, *_ in read_symbols(raw) if name == ".bss")
        struct.pack_into("<I", raw, symbol_table + 18 * (section_symbol + 1), 16)
        raw = bytes(raw)
        entries = [(0x900008, 8, "_first"), (0x900000, 8, "_second")]
        with patch("native_bss.GLOBALS_NEIGHBORS", ((0x900000, 8, "left"),)):
            placed = globals_neighbors(raw, entries)
            self.assertNotEqual(placed, raw)
            self.assertEqual(CoffObject(placed).sections, CoffObject(raw).sections)
            self.assertEqual({s.name: s.value for s in CoffObject(placed).symbols if s.name in BINDINGS},
                             {"_second": 0, "_first": 8})
            self.assertEqual(globals_neighbors(placed, entries), placed)
            self.assertEqual(globals_neighbors(raw, entries[:1]), raw)
            self.assertEqual(globals_neighbors(raw, [entries[0], (0x900000, 4, "_second")]), raw)

    def test_places_eight_byte_global_after_vector(self):
        raw = bytearray(fixture(first_size=8))
        table, = struct.unpack_from("<I", raw, 8)
        section = next(index for index, name, *_ in read_symbols(raw) if name == ".bss")
        struct.pack_into("<I", raw, 20 + 16, 32)
        struct.pack_into("<I", raw, table + 18 * (section + 1), 32)
        raw = bytes(raw)
        entries = [(0x900018, 8, "_first"), (0x900000, 24, "_second")]
        with patch("native_bss.GLOBALS_NEIGHBORS", ((0x900000, 24, "right"),)):
            placed = globals_neighbors(raw, entries)
            self.assertEqual({s.name: s.value for s in CoffObject(placed).symbols if s.name in BINDINGS},
                             {"_second": 0, "_first": 24})
            self.assertEqual(globals_neighbors(placed, entries), placed)
            self.assertEqual(globals_neighbors(raw, [(0x900018, 4, "_first"), entries[1]]), raw)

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

    def test_globals_window_uses_the_native_anchor_and_preserves_session(self):
        # Collapse unrelated CD runs into ranges. The prefix contains RAD_90,
        # BlackColor, AnimTypes, Houses. WhiteColor occupies a later slot.
        start, end = 0xA83CB8, 0xA8EDA4
        scen, session = 0xA8B230, 0xA8B238
        black, white = 0xA83CD9, 0xA80220
        sizes = {0x8B4168: 8, black: 3, 0x8B4150: 24, 0xA80228: 24, white: 8,
                 start: 24, start + 24: 4, black + 3: scen - black - 3,
                 scen: 8, session: 12508, 0xA8E314: end - 4 - 0xA8E314, end - 4: 4,
                 0xA8EDD8: 4, 0xA8EDDC: 4, 0x887734: 4, 0x889F64: 1}
        origin = 64
        offsets = {a: origin + a - start for a in sizes}
        offsets.update({0x8B4168: 0, black: 8, 0x8B4150: 16, 0xA80228: 40,
                        white: origin + 24, start + 24: origin + 32})
        limit = origin + end - start
        offsets.update({0xA8EDD8: limit, 0xA8EDDC: limit + 4,
                        0x887734: limit + 8, 0x889F64: limit + 12})
        result = globals_window(offsets, sizes, limit + 14)
        self.assertEqual(result[start], origin)
        self.assertEqual(result[scen], offsets[scen])
        self.assertEqual(result[session], offsets[session])
        self.assertEqual(result[black], origin + black - start)
        self.assertEqual(result[white], offsets[0xA80228] - 8)
        self.assertEqual(result[0x8B4168], result[0x8B4150] + 24)
        self.assertIsNone(globals_window(offsets, sizes, limit + 12))
        self.assertIsNone(globals_window(offsets | {session: offsets[session] + 8},
                                         sizes, limit + 14))
        self.assertIsNone(globals_window(offsets, sizes | {start + 24: 10}, limit + 14))

    def test_globals_outlist_preserves_the_superweapons_anchor(self):
        color, flag = 0x8B40E0, 0x8B41C0
        queue, anchor = 0xA802C8, 0xA83CB8
        sizes = {color: 8, flag: 8, queue: 14736, 0xA83C58: 16, 0xA83C68: 24,
                 0xA83C80: 24, 0xA83C98: 24, anchor: 24}
        symbols = {color: SimpleNamespace(name="?DAT_008B40E0@@3VRGBClass@@A"),
                   flag: SimpleNamespace(name="?PlayerRestarts@@3_NA")}
        offsets = {}
        size = 0
        for va, width in sizes.items():
            offsets[va] = size
            size += width
        result = globals_outlist(offsets, sizes, symbols, size)
        self.assertEqual(result[anchor], offsets[anchor])
        self.assertEqual(result[anchor] - result[queue], anchor - queue)
        self.assertEqual(result[color], result[flag] + 1)
        self.assertEqual(globals_outlist(offsets, sizes | {color: 4}, symbols, size), offsets)
        changed = offsets | {queue: offsets[queue] + 4}
        self.assertEqual(globals_outlist(changed, sizes, symbols, size), changed)
        symbols[flag].name = "?PlayerRestarts@@3HA"
        self.assertEqual(globals_outlist(offsets, sizes, symbols, size), offsets)

    def test_leaves_sections_referenced_through_the_section_symbol_untouched(self):
        raw = bytearray(fixture())
        reloc, = struct.unpack_from("<I", raw, 20 + 40 + 24)
        struct.pack_into("<I", raw, reloc + 4, 0)  # the .bss section symbol
        self.assertEqual(reorder(bytes(raw), BINDINGS), bytes(raw))


if __name__ == "__main__":
    unittest.main()
