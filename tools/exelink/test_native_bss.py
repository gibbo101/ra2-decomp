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


def fixture(target="_first", first_size=4, extra_comdat=False, comdat_size=1, common=None):
    writer = ObjectWriter()
    if common:
        writer.add_common(*common)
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
    def test_cell_joins_only_the_two_verified_cache_sections(self):
        from native_bss import order_cell_storage

        writer = ObjectWriter()
        writer.sections.extend([
            (".bss", 0xC0400080, bytes(409), ["prefix", "locals", "flags"], False),
            (".bss", 0xC0300080, bytes(9), ["loaded", "shadow", "fog"], False),
            (".text", 0x60500020, bytes(4), ["draw"], False, [(0, "fog", REL_DIR32)]),
        ])
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        offsets = {"prefix": 0, "locals": 363, "flags": 407, "loaded": 0, "shadow": 1, "fog": 5}
        for header in (20, 60):
            struct.pack_into("<I", raw, header + 20, 0)
        for i, name, _, sec, *_ in read_symbols(raw):
            if name in offsets:
                struct.pack_into("<IhHB", raw, table + 18 * i + 8, offsets[name], sec, 0, 3)
        start = 0x89E620
        bindings = {"prefix": (start, 363), "locals": (start + 376, 44), "flags": (start + 422, 2),
                    "fog": (start + 368, 4), "shadow": (start + 372, 4), "loaded": (start + 421, 1)}
        extent = (start, start + 424, 421)
        gap = ((start + 420, start + 421),)
        result = order_cell_storage(raw, bindings, extent, gap)
        obj = CoffObject(result)
        self.assertEqual([len(s.data) for s in obj.sections[:2]], [424, 0])
        self.assertEqual(obj.sections[2].relocs, CoffObject(raw).sections[2].relocs)
        for symbol in obj.symbols:
            if symbol.name in bindings:
                self.assertEqual((symbol.section, symbol.value), (1, bindings[symbol.name][0] - start))
        self.assertEqual(order_cell_storage(raw, bindings, extent, ()), raw)
        self.assertEqual(order_cell_storage(raw, dict(bindings, fog=(start + 372, 4)), extent, gap), raw)
        del bindings["flags"]
        self.assertEqual(order_cell_storage(raw, bindings, extent, gap), raw)

    def test_dialog_span_restores_both_dictionaries_and_keeps_the_next_object_fixed(self):
        from native_bss import DIALOG_BLOCKS, stage_dialog_span

        with TemporaryDirectory() as temp:
            root = Path(temp)
            inputs, entries = [], {}
            for owner, size in (("nullmgr.obj", 216), ("objtype.obj", 192),
                                ("ovrlight.obj", 456), ("ownrdraw.obj", 12226)):
                rows = list(DIALOG_BLOCKS[owner])
                if owner == "ownrdraw.obj":
                    rows.extend([(1676, 0xAC4898, 4), (1728, 0xAC1DF8, 12), (11992, 0xAC4848, 56),
                                 (12068, 0xAC4894, 4), (12072, 0xAC4628, 4), (12076, 0xAC489C, 4),
                                 (12212, 0xAC4624, 4)])
                labels = {0xAC12D8: "_CELL_NONE", 0xAC1300: "_COORD_NONE",
                          0xAC17D0: "_CELL_NONE", 0xAC17F0: "_COORD_NONE"}
                offsets = {labels.get(va, "_field%x" % va): x for x, va, _ in rows}
                entries[owner] = [(va, w, name) for (_, va, w), name in zip(rows, offsets)]
                inputs.append(root / owner)
                inputs[-1].write_bytes(self.dialog_object(list(offsets.items()), size))

            for i, name, size in [(1, "object", 132), (3, "obscure", 0), (4, "options", 124),
                                  (5, "overlay", 212), (6, "overtype", 140)]:
                path = root / (name + ".obj")
                writer = ObjectWriter()
                writer.sections.append((".bss", 0xC0400080, bytes(size), ["_storage"], False))
                path.write_bytes(writer.build())
                inputs.insert(i, path)
            output = stage_dialog_span(inputs, root, entries)
            blocks = [CoffObject(p.read_bytes()) for p in output if p.name in DIALOG_BLOCKS]
            self.assertEqual([len(b.sections[0].data) for b in blocks], [200, 184, 448, 12258])
            for p, block in zip((p for p in inputs if p.name in DIALOG_BLOCKS), blocks):
                self.assertEqual(block.sections[1:], CoffObject(p.read_bytes()).sections[1:])
            light = {s.name: s.value for s in blocks[-2].symbols}
            self.assertEqual(light["_CELL_NONE"], 344)
            self.assertEqual(light["_COORD_NONE"], 348)
            self.assertEqual(light["_fieldac1838"], 440)
            positions = {s.name: s.value + 0xAC17C0 for s in blocks[-1].symbols}
            for va in (0xAC18F8, 0xAC1AF8, 0xAC1B00, 0xAC1B38, 0xAC1B40, 0xAC1B48, 0xAC1B88, 0xAC1BA0):
                self.assertEqual(positions["_field%x" % va], va)
            self.assertEqual(positions["_fieldac4848"], 0xAC46B8)
            self.assertEqual(positions["_fieldac1cb8"], 0xAC17C0)
            self.assertEqual(positions["_fieldac1ca0"], 0xAC1C28)
            self.assertEqual(positions["_fieldac4628"], 0xAC4790)
            self.assertEqual(positions["_fieldac4898"], positions["_fieldac4894"] + 4)
            self.assertEqual(positions["_fieldac489c"], positions["_fieldac4898"] + 4)
            for address in (0xAC4894, 0xAC4628, 0xAC489C):
                bad = dict(entries)
                bad["ownrdraw.obj"] = [(va, 2 if va == address else width, name)
                                       for va, width, name in entries["ownrdraw.obj"]]
                self.assertEqual(stage_dialog_span(inputs, root, bad), inputs)
            self.assertEqual(stage_dialog_span(output, root, entries), output)
            missing = inputs[:3] + inputs[4:]
            self.assertEqual(stage_dialog_span(missing, root, entries), missing)
            self.assertEqual(stage_dialog_span(inputs[::-1], root, entries), inputs[::-1])
            for owner, rows in entries.items():
                bad = dict(entries)
                va, width, name = rows[0]
                bad[owner] = [(va, width + 1, name)] + rows[1:]
                self.assertEqual(stage_dialog_span(inputs, root, bad), inputs)

    def test_keyboard_alignment_requires_the_four_byte_slot_and_matching_run(self):
        from native_bss import KEYBOARD, order_keyboard_block, stage_keyboard_span

        writer = ObjectWriter()
        writer.sections.append((".bss", 0xC0300080, bytes(4), [KEYBOARD], False))
        raw = bytearray(writer.build())
        struct.pack_into("<I", raw, 40, 0)
        raw = bytes(raw)
        entries = [(0x87F770, 4, KEYBOARD)]
        updated = order_keyboard_block(raw, "_keyboar.obj", entries)
        self.assertEqual(CoffObject(updated).sections[0].flags, 0xC0400080)
        self.assertEqual(order_keyboard_block(updated, "_keyboar.obj", entries), updated)
        self.assertEqual(order_keyboard_block(raw, "_keyboar.obj", [(0x87F770, 8, KEYBOARD)]), raw)
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            paths = [root / name for name in ("_keyboar.obj", "_rtti.obj", "_rules.obj",
                                              "_warhead.obj", "_weapon.obj")]
            for path in paths:
                path.write_bytes(raw)
            by_owner = {"_keyboar.obj": entries, "_isotile.obj": [(0x87F768, 4, "_LEVEL_LEPTON_H")],
                        "_logic.obj": [(0x87F778, 24, "?Logic@@3VLogicClass@@A")]}
            self.assertEqual(stage_keyboard_span(paths, root, by_owner), paths)
            self.assertFalse((root / "retail-keyboard").exists())

    @staticmethod
    def keyboard_fixture(slots, size):
        writer = ObjectWriter()
        offsets = {name: offset for _, _, name, offset in slots}
        writer.sections.append((".bss", 0xC0400080, bytes(size), list(offsets), False))
        raw = bytearray(writer.build())
        struct.pack_into("<I", raw, 40, 0)
        table, = struct.unpack_from("<I", raw, 8)
        for index, name, *_ in read_symbols(raw):
            if name in offsets:
                struct.pack_into("<IHH", raw, table + 18 * index + 8, offsets[name], 1, 0)
        return bytes(raw)

    def test_keyboard_rtti_preserves_anchors_and_packs_center_coord(self):
        from native_bss import order_keyboard_block

        slots = [
            (0x00886FC0, 8, "_RAD_90", 16),
            (0x00886FC8, 16, "_RECT_NONE", 32),
            (0x00886FD8, 8, "_CELL_NONE", 48),
            (0x00886FE0, 8, "_CELL_LEPTON_DIAG", 56),
            (0x00886FE8, 8, "_RAD_60", 8),
            (0x00886FF0, 8, "_CELL_SLOPE_ANGLE", 64),
            (0x00886FF8, 16, "_COORD_NONE", 72),
            (0x00887008, 8, "_CELL_DIAG_SLOPE_ANGLE", 24),
            (0x00887010, 8, "_RAD_45", 0),
            (0x00887018, 8, "_PIXELS_PER_LEPTON", 88),
            (0x00887020, 12, "_CELL_CENTER_COORD", 96),
            (0x0088702C, 4, "_BRIDGE_LEPTON_HEIGHT", 120),
            (0x00887030, 8, "_LEPTONS_PER_PIXEL", 112),
            (0x00887038, 4, "_LEVEL_LEPTON_H", 124),
        ]
        original = self.keyboard_fixture(slots, 128)
        entries = [row[:3] for row in slots]
        ordered = order_keyboard_block(original, "_rtti.obj", entries)
        self.assertEqual(CoffObject(ordered).sections, CoffObject(original).sections)
        result = {s.name: s.value for s in CoffObject(ordered).symbols}
        for address, _, name in entries[:-1]:
            self.assertEqual(result[name], address - 0x00886FC0 + 8)
        self.assertEqual(result["_LEVEL_LEPTON_H"], 0)
        self.assertEqual(order_keyboard_block(ordered, "_rtti.obj", entries), ordered)
        entries[-1] = (0x0088703C, 4, "_LEVEL_LEPTON_H")
        self.assertEqual(order_keyboard_block(original, "_rtti.obj", entries), original)

    def test_keyboard_rules_anchors_keep_the_ini_run_together(self):
        from native_bss import order_keyboard_block

        # (CD address, width, symbol, initial offset)
        slots = [
            (0x00887040, 8, "_RAD_90", 16),
            (0x00887048, 4, "?RuleINI@@3PAVCCINIClass@@A", 112),
            (0x0088704C, 4, "_CELL_NONE", 128),
            (0x00887050, 8, "_CELL_LEPTON_DIAG", 144),
            (0x00887058, 88, "?EditorINI@@3VCCINIClass@@A", 152),
            (0x008870B0, 8, "_RAD_60", 8),
            (0x008870B8, 8, "_CELL_SLOPE_ANGLE", 440),
            (0x008870C0, 88, "?RA2MDINI@@3VCCINIClass@@A", 448),
            (0x00887118, 16, "_COORD_NONE", 416),
            (0x00887128, 88, "?AIINI@@3VCCINIClass@@A", 240),
            (0x00887180, 88, "?ArtINI@@3VCCINIClass@@A", 328),
            (0x008871D8, 8, "_CELL_DIAG_SLOPE_ANGLE", 120),
            (0x008871E0, 4, "?Rule@@3PAVRulesClass@@A", 536),
            (0x008871E8, 8, "_RAD_45", 0),
            (0x008871F0, 8, "_PIXELS_PER_LEPTON", 136),
            (0x008871F8, 12, "_CELL_CENTER_COORD", 540),
            (0x00887208, 88, "?UIMDINI@@3VCCINIClass@@A", 24),
            (0x00887260, 4, "_BRIDGE_LEPTON_HEIGHT", 552),
            (0x00887268, 8, "_LEPTONS_PER_PIXEL", 432),
            (0x00887270, 4, "_LEVEL_LEPTON_H", 556),
        ]
        original = self.keyboard_fixture(slots, 560)
        entries = [row[:3] for row in slots]
        ordered = order_keyboard_block(original, "_rules.obj", entries)
        self.assertEqual(CoffObject(ordered).sections, CoffObject(original).sections)
        result = {s.name: s.value for s in CoffObject(ordered).symbols}
        for address, _, name in entries[:15]:
            self.assertEqual(result[name] - result["_CELL_LEPTON_DIAG"], address - 0x00887050)
        self.assertEqual(result["?Rule@@3PAVRulesClass@@A"], 536)
        self.assertEqual(result["_LEVEL_LEPTON_H"], 108)
        self.assertEqual(order_keyboard_block(ordered, "_rules.obj", entries), ordered)
        entries[3] = (0x00887058, 8, "_CELL_LEPTON_DIAG")
        self.assertEqual(order_keyboard_block(original, "_rules.obj", entries), original)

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

    def rules_fixture(self, middle):
        slots = [("_prefix", 0, 144), *middle]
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
        return original, bindings

    def test_rules_ini_run_requires_verified_slots(self):
        ini = "?EditorINI@@3VCCINIClass@@A"
        ai = "?AIINI@@3VCCINIClass@@A"
        art = "?ArtINI@@3VCCINIClass@@A"
        original, bindings = self.rules_fixture([(ini, 264, 88), (art, 352, 88)])
        bindings.update({ini: (0x887058, 88), ai: (0x887128, 88), art: (0x887180, 88),
                         "_CELL_LEPTON_DIAG": (0x887050, 8), "_COORD_NONE": (0x887118, 16),
                         "_LEPTONS_PER_PIXEL": (0x887268, 8)})
        names = ("_CELL_LEPTON_DIAG", ini, ai, art, "_COORD_NONE", "_LEPTONS_PER_PIXEL",
                 "_CELL_SLOPE_ANGLE", "?Rule@@3PAVRulesClass@@A")

        def positions(entries):
            obj = CoffObject(order_rules_windows(original, entries))
            self.assertEqual(obj.sections, CoffObject(original).sections)
            offsets = {s.name: s.value for s in obj.symbols}
            return [offsets[n] for n in names]

        self.assertEqual(positions(bindings), [144, 152, 240, 328, 416, 432, 440, 548])
        # Without the exact pair, only the two original windows are ordered.
        self.assertEqual(positions({**bindings, art: (0x887188, 88)}),
                         [144, 264, 168, 352, 152, 256, 440, 548])

    def test_rules_windows_use_retail_order_and_preserve_surrounding_slots(self):
        original, bindings = self.rules_fixture([("_middle", 264, 176)])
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

    def test_storm_order_preserves_compiled_owner_and_flag_slots(self):
        from native_bss import order_storm_storage

        flag = "?DAT_00A9FA94@@3_NA"
        names = ["_guard", "_prefix", "_LEVEL_LEPTON_H", "?DAT_00A9FA98@@3HA", "_suffix",
                  "?Owner@PsyDom@@2PAVHouseClass@@A",
                 "?Owner@LightningStorm@@2PAVHouseClass@@A", "?TimeToEnd@LightningStorm@@2_NA",
                 "?DAT_00A9FAD1@@3_NA", flag]
        writer = ObjectWriter()
        writer.sections.extend((
            (".bss", 0xC0400080, bytes(312), names, False),
            (".text", 0x60500020, bytes(4), ["_use"], False, [(0, names[5], REL_DIR32)]),
        ))
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        struct.pack_into("<I", raw, 40, 0)
        slots = dict(zip(names, [0, 1, 236, 240, 244, 296, 288, 308, 304, 232]))
        for index, name, *_ in read_symbols(raw):
            if name in slots:
                struct.pack_into("<IHH", raw, table + 18 * index + 8, slots[name], 1, 0)
        original = bytes(raw)
        entries = dict(zip(names, [(0xA9F9A8, 1), (0xA9F9A9, 231), (0xA9FA90, 4),
                                   (0xA9FA98, 4), (0xA9FA9C, 44), (0xA9FAC8, 4),
                                   (0xA9FACC, 4), (0xA9FAD0, 1), (0xA9FAD1, 4), (0xA9FA94, 4)]))
        rows = [(0xA9FA94, 4, flag, "ion.obj")]
        ordered = order_storm_storage(original, entries, rows)
        obj = CoffObject(ordered)
        self.assertEqual(obj.sections, CoffObject(original).sections)
        self.assertEqual({s.name: s.value for s in obj.symbols if s.name in names},
                         dict(zip(names, [0, 1, 232, 240, 244, 288, 296, 304, 308, 236])))
        self.assertEqual(order_storm_storage(ordered, entries, rows), ordered)
        other = (0xA9FA96, 1, "_other", "other.obj")
        self.assertEqual(order_storm_storage(original, entries, rows + [other]), original)
        previous = [(0xA9FA94, 4, flag, "gscreen.obj")]
        self.assertEqual(order_storm_storage(original, entries, previous), original)
        wrong_width = {**entries, flag: (0xA9FA94, 1)}
        self.assertEqual(order_storm_storage(original, wrong_width, rows), original)
        entries[names[5]] = (0xA9FAC8, 8)
        self.assertEqual(order_storm_storage(original, entries, rows), original)

    def test_leaves_an_uninitialised_comdat_unchanged(self):
        original = fixture(extra_comdat=True)
        bindings = {**BINDINGS, "_first": (0x90000C, 4)}
        reordered = reorder(original, bindings, (0x900000, 0x900010, 8), ((0x900004, 0x90000C),))
        self.assertNotEqual(reordered, original)
        self.assertEqual(CoffObject(reordered).sections[1:], CoffObject(original).sections[1:])

    def test_geometry_block_ends_at_the_next_contribution(self):
        from native_bss import GEOMETRY_SLOTS, geometry_extent

        begin = 0x8B3E98
        offsets = [16, 32, 48, 88, 8, 112, 72, 24, 0, 56, 96, 120, 64, 124]
        fields = [(name, offset) for (name, _), offset in zip(GEOMETRY_SLOTS, offsets)]
        raw = self.dialog_object(fields, 128)
        target = [0, 8, 24, 32, 40, 48, 56, 72, 80, 88, 96, 108, 112, 120]
        rows = [(begin + off, width, name) for off, (name, width) in zip(target, GEOMETRY_SLOTS)]
        bindings = {name: (va, width) for va, width, name in rows}
        starts = [va for va, _, _ in rows]
        for distance in (124, 128):
            with self.subTest(distance=distance):
                extent, keep = geometry_extent(rows[::-1], starts + [begin + distance])
                result = reorder(raw, bindings, extent, keep_size=keep)
                obj = CoffObject(result)
                self.assertEqual(len(obj.sections[0].data), distance)
                self.assertEqual(obj.sections[1], CoffObject(raw).sections[1])
                self.assertEqual({s.name: s.value for s in obj.symbols if s.name in bindings},
                                 {name: va - begin for name, (va, _) in bindings.items()})

        for tail in ([], [125], [126, 128], [128, 128], [132]):
            self.assertIsNone(geometry_extent(rows, starts + [begin + x for x in tail]))
        for bad in (rows[:-1], rows + rows[:1], [(begin, 8, "_other")] + rows[1:],
                    [(begin, 4, "_RAD_90")] + rows[1:], [(begin + 4, 8, "_RAD_90")] + rows[1:]):
            self.assertIsNone(geometry_extent(bad, starts + [begin + 128]))

    def test_geometry_runs_preserve_size_and_anchors(self):
        from native_bss import order_geometry_block

        begin = 0x008A0758
        widths = [8, 16, 8, 8, 8, 8, 16, 8, 8, 8, 12, 4, 8, 4]
        rows = [(begin + sum(widths[:i]), width, "_field%d" % i) for i, width in enumerate(widths)]
        for input_slots, expected in [
                ([16, 32, 48, 88, 8, 112, 72, 24, 0, 56, 96, 120, 64, 124],
                 [16, 24, 40, 48, 56, 64, 72, 88, 96, 104, 112, 124, 0, 8]),
                ([16, 24, 40, 88, 8, 112, 48, 64, 0, 72, 96, 120, 80, 124],
                 [96, 104, 120, 88, 72, 80, 0, 16, 24, 32, 40, 52, 56, 64])]:
            names = [n for _, _, n in rows]
            writer = ObjectWriter()
            writer.sections.append((".bss", 0xC0400080, bytes(128), names, False))
            raw = bytearray(writer.build())
            table, = struct.unpack_from("<I", raw, 8)
            struct.pack_into("<I", raw, 40, 0)
            for index, name, *_ in read_symbols(raw):
                if name in names:
                    struct.pack_into("<IhH", raw, table + 18 * index + 8, input_slots[names.index(name)], 1, 0)
            raw = bytes(raw)
            result = order_geometry_block(raw, rows, begin)
            values = {s.name: s.value for s in CoffObject(result).symbols}
            self.assertEqual([values[n] for n in names], expected)
            self.assertEqual(CoffObject(raw).sections, CoffObject(result).sections)
            self.assertEqual(order_geometry_block(result, rows, begin), result)
            self.assertEqual(order_geometry_block(raw, rows, begin + 8), raw)
            self.assertEqual(order_geometry_block(raw, rows[:-1], begin), raw)
            for start in (0x0089E180, 0x0089E200, 0x0089E290, 0x0089E310):
                entries = [(start + a - begin, w, name) for a, w, name in rows]
                changed = order_geometry_block(raw, entries, start)
                values = {s.name: s.value for s in CoffObject(changed).symbols}
                self.assertEqual([values[n] for n in names],
                                 [48, 56, 72, 80, 88, 96, 104, 120, 0, 8, 16, 28, 32, 40])
                self.assertEqual(CoffObject(changed).sections, CoffObject(raw).sections)
                self.assertEqual(order_geometry_block(changed, entries, start), changed)

    def test_surface_channels_keep_full_bss_and_reference(self):
        from native_bss import order_surface_colors

        for grouped in (False, True):
            with self.subTest(grouped=grouped):
                # The color run has eight DWORDs, three WORDs and two flags.
                slots = {0x008A0DC8: (1232, 4), 0x008A0DCC: (1224, 4),
                         0x008A0DEE: (1116, 1), 0x008A0DEF: (1172, 1)}
                slots.update({0x008A0DD0 + i: (1236 + i, 4) for i in range(0, 24, 4)})
                slots.update({0x008A0DE8 + i: (1260 + i, 2) for i in range(0, 6, 2)})
                slots.update({0x008A0980: (88, 1028), 0x008A0DB0: (1184, 12),
                              0x008A0DBC: (1228, 4), 0x008A0DC0: (1136, 8),
                              0x008A0DF1: (1266, 1), 0x008A0970: (8, 8),
                              0x008A0930: (32, 16), 0x008A009C: (16 if grouped else 1128, 4),
                              0x008A0928: (24 if grouped else 16, 8)})
                addresses = (0x008A0DA0, 0x008A0DA8, 0x008A0940, 0x008A0948, 0x008A0D98,
                             0x008A0D88, 0x008A0968, 0x00B1D13C, 0x008A0DFC, 0x008A0978,
                             0x008A0DF4, 0x008A0E00, 0x008A0E04, 0x008A0E08)
                for i, (offset, width) in enumerate([
                        (0, 8), (1128 if grouped else 24, 8), (48, 8), (56, 32), (1120, 8),
                        (1144, 16), (1160, 8), (1168, 4), (1176, 4), (1200, 8),
                        (1208, 4), (1212, 4), (1216, 4), (1220, 4)]):
                    slots[addresses[i]] = offset, width
                names = {address: "_v%X" % address for address in slots}
                rows = [(a, width, names[a]) for a, (_, width) in slots.items()]
                positions = {names[a]: offset for a, (offset, _) in slots.items()}
                writer = ObjectWriter()
                writer.sections.extend((
                    (".bss", 0xC0400080, bytes(1267), list(positions), False),
                    (".text", 0x60500020, bytes(4), ["_use"], False, [(0, names[0x008A0DD0], REL_DIR32)]),
                ))
                raw = bytearray(writer.build())
                table, = struct.unpack_from("<I", raw, 8)
                struct.pack_into("<I", raw, 40, 0)
                for index, name, *_ in read_symbols(raw):
                    if name in positions:
                        struct.pack_into("<IhH", raw, table + 18 * index + 8, positions[name], 1, 0)
                raw = bytes(raw)
                result = order_surface_colors(raw, rows)
                before, after = CoffObject(raw), CoffObject(result)
                self.assertEqual(before.sections, after.sections)
                values = {s.name: s.value for s in after.symbols}
                for a in slots:
                    if 0x008A0DC8 <= a < 0x008A0DF0:
                        expected = 8 + a - 0x008A0DC8 if grouped else 1224 + (a - 0x008A0DE8) % 40
                        self.assertEqual(values[names[a]], expected)
                self.assertEqual(values[names[0x008A0DBC]], 1196)
                if grouped:
                    for address in (0x008A0940, 0x008A0948, 0x008A0968, 0x008A0970, 0x008A0978):
                        self.assertEqual(values[names[address]], 1160 + address - 0x008A0968)
                    self.assertEqual(values[names[0x008A0DFC]] - values[names[0x008A0DF4]], 8)
                    self.assertEqual(values[names[0x00B1D13C]], 1256)
                self.assertEqual(order_surface_colors(result, rows), result)
                self.assertEqual(order_surface_colors(raw, rows[:-1]), raw)
                self.assertEqual(order_surface_colors(raw, [(0x008A0DC8, 3, rows[0][2])] + rows[1:]), raw)

    def test_abstract_type_literal_occupies_a_four_byte_slot_only_at_the_cd_boundary(self):
        from native_bss import WIDE_EMPTY

        extent = (0x008876C8, 0x00887734, 112)
        raw = fixture(extra_comdat={WIDE_EMPTY: 2})
        inside = [(0x00887730, 4, "_first")]
        self.assertEqual(block_entries(raw, inside + [(0x00887734, 4, WIDE_EMPTY)], extent), inside)
        self.assertEqual(block_entries(raw, inside + [(0x00887738, 4, WIDE_EMPTY)], extent), [])
        self.assertEqual(block_entries(raw, inside + [(0x00887734, 8, WIDE_EMPTY)], extent), [])

    def test_slope_block_keeps_the_compiled_end_and_height(self):
        from native_bss import order_slope_block

        # Environment has a 72-byte object between the diagonal and RAD_60.
        begin = 0x008A38B8
        widths = [8, 16, 8, 8, 72, 8, 8, 16, 8, 8, 8, 12, 4, 8, 4]
        names = ["_RAD_90", "_rect", "_cell", "_diag", "_env", "_rad60", "_CELL_SLOPE_ANGLE",
                 "_COORD_NONE", "_angle", "_rad45", "_scale", "_center", "_bridge", "_pixel", "_LEVEL_LEPTON_H"]
        rows = [(begin + sum(widths[:i]), widths[i], n) for i, n in enumerate(names)]
        offsets = dict(zip(names, [0, 8, 24, 160, 32, 104, 184, 144, 112, 120, 128, 168, 192, 136, 196]))
        writer = ObjectWriter()
        writer.sections.append((".bss", 0xC0400080, bytes(200), names, False))
        raw = bytearray(writer.build())
        struct.pack_into("<I", raw, 40, 0)
        table, = struct.unpack_from("<I", raw, 8)
        for index, name, *_ in read_symbols(raw):
            if name in offsets:
                struct.pack_into("<IHH", raw, table + 18 * index + 8, offsets[name], 1, 0)
        original = bytes(raw)
        result = order_slope_block(original, rows, begin)
        self.assertEqual(CoffObject(result).sections, CoffObject(original).sections)
        values = {s.name: s.value for s in CoffObject(result).symbols}
        self.assertEqual([values[name] for name in names],
                         [64, 72, 88, 96, 104, 176, 184, 0, 16, 24, 32, 40, 52, 56, 196])
        self.assertEqual(order_slope_block(result, rows, begin), result)
        self.assertEqual(order_slope_block(original, rows[:-1], begin), original)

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

    def test_audited_block_keeps_atl_and_both_empty_strings_outside_the_ordinary_block(self):
        module = "?_pModule@ATL@@3PAVCComModule@1@A"
        wide = "??_C@_11A@?$AA?$AA@"
        folded = {"?ATL_CREATE_OBJECT@CComApartment@ATL@@2IA": 4,
                  "?m_libid@CComModule@ATL@@2U_GUID@@A": 16, module: 4,
                  "??_C@_00A@?$AA@": 1, wide: 2}
        extent = (0x900000, 0x900008, 8)
        inside = [(0x900000, 4, "_second"), (0x900004, 4, "_first")]
        rows = inside + [(0x910000, 4, module), (0x920000, 2, wide)]
        raw = fixture(extra_comdat=folded)
        self.assertEqual(block_entries(raw, rows, extent), inside)
        self.assertEqual(reorder(raw, BINDINGS), raw)
        result = reorder(raw, BINDINGS, extent)
        self.assertNotEqual(result, raw)
        self.assertEqual(CoffObject(result).sections[1:], CoffObject(raw).sections[1:])

        for labels in ({**folded, module: 8}, {**folded, wide: 1}, {**folded, "_extra": 4},
                       {k: v for k, v in folded.items() if k != module},
                       {k: v for k, v in folded.items() if k != wide}):
            with self.subTest(labels=labels):
                raw = fixture(extra_comdat=labels)
                self.assertEqual(block_entries(raw, rows, extent), [])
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

    def test_wide_empty_string_requires_its_exact_width_and_a_verified_extent(self):
        extent = (0x900000, 0x900008, 8)
        wide = "??_C@_11A@?$AA?$AA@"
        original = fixture(extra_comdat=wide, comdat_size=2)
        self.assertEqual(reorder(original, BINDINGS), original)
        updated = reorder(original, BINDINGS, extent)
        self.assertNotEqual(updated, original)
        self.assertEqual(CoffObject(updated).sections[2], CoffObject(original).sections[2])
        self.assertEqual(CoffObject(updated).symbols[-1], CoffObject(original).symbols[-1])
        for name, size in [(wide, 1), (wide, 4), ("??_C@_00A@?$AA@", 2), ("_other", 2)]:
            wrong = fixture(extra_comdat=name, comdat_size=size)
            self.assertEqual(reorder(wrong, BINDINGS, extent), wrong)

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

    def test_house_extent_leaves_only_alignment_after_cell_none(self):
        # The last dword in Base is no longer a definition in House.
        # Match the VC6 offsets to the CD order, including the final dword.
        offsets = (56, 48, 96, 0, 112, 160, 168, 64, 40, 224, 216, 144, 228, 88, 32, 128, 200, 232, 136, 236, 120, 116)
        widths = (8, 8, 16, 32, 4, 8, 32, 24, 8, 4, 8, 12, 4, 8, 8, 8, 12, 4, 8, 4, 4, 4)
        names = {0: "_RAD_90", 2: "_RECT_NONE", 4: "_CELL_NONE", 5: "_CELL_LEPTON_DIAG", 21: "?DAT_00A8F040@@3HA"}
        fields = [(names.get(i, f"_item{i}"), offset) for i, offset in enumerate(offsets)]
        raw = self.dialog_object(fields, 240)
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            obj = root / "house.obj"
            obj.write_bytes(raw)
            paths = SimpleNamespace(ROOT=Path(__file__).resolve().parents[2], RETAIL=obj, TOTALS=obj)
            image = SimpleNamespace(by_name={".data": (0x00810000, 0x400000, 0, 0x70000)})
            symbols = [(".data", 0x0089C374, 4, "?UnusedHouse@@3PAVHouseClass@@A", "bss", "base.obj")]
            cursor = 0x00A8EF58
            for (name, _), width in zip(fields, widths):
                if width % 8 == 0:
                    cursor = (cursor + 7) & ~7
                symbols.append((".data", cursor, width, name, "bss", obj.name))
                cursor += width
            with patch("native_bss.paths", paths), patch("native_bss.Retail", return_value=image):
                result, = stage([obj], root, root / "out", {"symbols": symbols})
                fixed = CoffObject(result.read_bytes())
                self.assertEqual(len(fixed.sections[0].data), 236)
                self.assertEqual({s.name: s.value for s in fixed.symbols if s.section == 1 and s.name != ".bss"},
                                 {name: va - 0x00A8EF58 for _, va, _, name, _, _ in symbols[1:]})
                self.assertEqual(fixed.sections[1], CoffObject(raw).sections[1])
                self.assertEqual(stage([obj], root, root / "out", {"symbols": symbols[:-1]}), [obj])
                symbols.append((".data", 0x00A8EF9C, 4, "_other", "bss", "other.obj"))
                self.assertEqual(stage([obj], root, root / "out", {"symbols": symbols}), [obj])

    @staticmethod
    def dialog_object(fields, size):
        offsets = {name: value for name, value, *_ in fields}
        writer = ObjectWriter()
        writer.sections.extend((
            (".bss", 0xC0400080, bytes(size), list(offsets), False),
            (".text", 0x60500020, bytes(8), ["_use"], False,
             [(0, fields[0][0], REL_DIR32), (4, "_RECT_NONE", REL_DIR32)]),
        ))
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        struct.pack_into("<I", raw, 40, 0)
        for i, name, *_ in read_symbols(raw):
            if name in offsets:
                struct.pack_into("<IhH", raw, table + 18 * i + 8, offsets[name], 1, 0)
        return bytes(raw)

    def test_techno_block_keeps_only_verified_common_storage_separate(self):
        from native_bss import complete_block

        raw = fixture(first_size=268, common=("_index", 4))
        rows = [(0xB0EA30, 4, "_second"), (0xB0EA34, 268, "_first"), (0xB78824, 4, "_index")]
        obj = CoffObject(complete_block(raw, rows, "techno.obj"))
        symbols = {s.name: (s.section, s.value) for s in obj.symbols}
        self.assertEqual(symbols["_index"], (0, 4))
        self.assertEqual(symbols["_second"], (1, 0))
        self.assertEqual(symbols["_first"], (1, 4))
        self.assertEqual(obj.sections[1], CoffObject(raw).sections[1])
        for extra in ((0xB78824, 8, "_index"), (0xB78824, 4, "_unknown")):
            with self.subTest(extra=extra), self.assertRaises(ValueError):
                complete_block(raw, rows[:2] + [extra], "techno.obj")

    def test_cost_storage_keeps_full_buffers_and_geometry(self):
        from native_bss import complete_block

        suffix = "@?1??Draw_Cost@@YIXHHAAVSurface@@ABVPoint2D@@PBG_NAAVConvertClass@@PBVBlitter@@@Z@4PAGA"
        # (name, compiled offset, CD offset, mapped width)
        fields = [
            ("_RAD_90", 16, 0, 8),
            ("_?cost_text" + suffix, 156, 8, 32),
            ("_RECT_NONE", 32, 40, 16),
            ("_CELL_NONE", 48, 56, 8),
            ("_CELL_LEPTON_DIAG", 88, 64, 8),
            ("_RAD_60", 8, 72, 8),
            ("_CELL_SLOPE_ANGLE", 144, 80, 8),
            ("_?max_text" + suffix, 96, 88, 32),
            ("_COORD_NONE", 72, 120, 16),
            ("_CELL_DIAG_SLOPE_ANGLE", 24, 136, 8),
            ("_RAD_45", 0, 144, 8),
            ("_PIXELS_PER_LEPTON", 56, 152, 8),
            ("_CELL_CENTER_COORD", 128, 160, 12),
            ("_BRIDGE_LEPTON_HEIGHT", 152, 172, 4),
            ("_LEPTONS_PER_PIXEL", 64, 176, 8),
            ("_LEVEL_LEPTON_H", 188, 184, 4),
        ]
        rows = [(0x008A0868 + off, size, n) for n, _, off, size in fields]
        raw = self.dialog_object(fields, 192)
        result = complete_block(raw, rows, "dropship.obj")
        obj = CoffObject(result)
        expected = {n: off for n, _, off, _ in fields}
        self.assertEqual({s.name: s.value for s in obj.symbols if s.name in expected}, expected)
        self.assertEqual(len(obj.sections[0].data), 188)
        for index in (1, 7):
            overlapping = rows.copy()
            address, _, name = rows[index]
            overlapping[index] = (address, 80, name)
            with self.assertRaises(ValueError):
                complete_block(raw, overlapping, "dropship.obj")

    def test_dialog_overlap_requires_both_ninth_entry_stores(self):
        from native_bss import verify_dialog_stores

        start = 0x4E3110
        code = bytearray(0x2000)
        code[0x139E:0x13A3] = b"\xA3" + struct.pack("<I", 96)
        code[0x1E90:0x1E96] = b"\xC7\x05" + struct.pack("<I", 96)
        symbols = [SimpleNamespace(name="?DAT_008B4038@@3PAUGDColorEntry@@A"),
                   SimpleNamespace(name="?DAT_008B3F30@@3PAUGDNameEntry@@A")]
        section = SimpleNamespace(data=code, relocs=[
            SimpleNamespace(offset=0x139F, symbol=0, type=REL_DIR32),
            SimpleNamespace(offset=0x1E92, symbol=1, type=REL_DIR32)])
        cd = {0x4E44AE: b"\xA3" + struct.pack("<I", 0x8B4098),
              0x4E4FA0: b"\xC7\x05" + struct.pack("<I", 0x8B3F90)}

        def check():
            verify_dialog_stores(section, symbols, lambda va, n: cd[va][:n], start)

        check()
        code[0x139F] = 84
        with self.assertRaisesRegex(ValueError, "unverified"):
            check()
        code[0x139F] = 96
        cd[0x4E4FA0] = b"\xC7\x05" + struct.pack("<I", 0x8B3F84)
        with self.assertRaisesRegex(ValueError, "unverified"):
            check()
        section.relocs.pop()
        with self.assertRaisesRegex(ValueError, "missing"):
            check()

    def test_dialog_geometry_keeps_both_ninth_entries(self):
        from native_bss import order_dialog_tables

        # (name, compiled offset, CD offset, mapped width)
        fields = [
            ("_RAD_90", 0, 0, 8),
            ("?DAT_008B3F30@@3PAUGDNameEntry@@A", 8, 8, 96),
            ("_RECT_NONE", 120, 104, 16),
            ("_CELL_NONE", 136, 120, 8),
            ("_RAD_60", 144, 136, 8),
            ("?DAT_008B3FC0@@3PAUGDLetterEntry@@A", 152, 152, 64),
            ("_CELL_DIAG_SLOPE_ANGLE", 216, 264, 8),
            ("?DAT_008B4038@@3PAUGDColorEntry@@A", 224, 272, 96),
            ("_RAD_45", 336, 368, 8),
            ("_CELL_LEPTON_DIAG", 344, 128, 8),
            ("_COORD_NONE", 352, 248, 16),
            ("_PIXELS_PER_LEPTON", 368, 376, 8),
            ("_CELL_CENTER_COORD", 376, 384, 12),
            ("_LEPTONS_PER_PIXEL", 392, 400, 8),
            ("_CELL_SLOPE_ANGLE", 400, 144, 8),
            ("_BRIDGE_LEPTON_HEIGHT", 408, 396, 4),
            ("_LEVEL_LEPTON_H", 412, 408, 4),
        ]
        rows = [(0x008B3F28 + off, size, n, "gdlgsupp.obj") for n, _, off, size in fields]
        raw = self.dialog_object(fields, 416)
        result = order_dialog_tables(raw, rows)
        obj = CoffObject(result)
        expected = {n: off for n, _, off, _ in fields}
        expected.update(_RECT_NONE=216, _RAD_45=232, _PIXELS_PER_LEPTON=240)
        self.assertEqual({s.name: s.value for s in obj.symbols if s.name in expected}, expected)
        self.assertEqual(CoffObject(raw).sections, obj.sections)
        self.assertEqual(order_dialog_tables(result, rows), result)
        self.assertEqual(order_dialog_tables(raw, rows[:-1]), raw)
        self.assertEqual(order_dialog_tables(raw, rows + [(0x008B4000, 4, "_x", "other.obj")]), raw)
        rows[1] = (0x008B3F30, 92, fields[1][0], "gdlgsupp.obj")
        self.assertEqual(order_dialog_tables(raw, rows), raw)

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

    def test_wsproto_reuses_only_the_gap_after_the_last_flag(self):
        from native_bss import wsproto_bindings

        ptr = "?PacketTransport@@3PAVWinsockInterfaceClass@@A"
        flag = "?DAT_00B780A0@@3HA"
        names = {0: "_RAD_90", 1: "_RECT_NONE", 15: flag}
        sizes = (8, 16, 4, 8, 8, 8, 16, 8, 8, 8, 12, 4, 8, 4, 4, 4)
        bindings = {ptr: (0x00887628, 8)}
        cursor = 0x00B78020
        for index, width in enumerate(sizes):
            if width % 8 == 0:
                cursor = (cursor + 7) & ~7
            bindings[names.get(index, str(index))] = cursor, width
            cursor += width
        targets, extent = wsproto_bindings(bindings)
        self.assertEqual(extent, (0, 136, 144))
        self.assertEqual(targets[ptr], (132, 4))
        self.assertEqual(targets[flag], (128, 4))
        self.assertEqual(bindings[ptr], (0x00887628, 8))
        for bad in ({**bindings, ptr: (0x00887630, 8)}, {**bindings, "3": bindings["4"]},
                    {**bindings, flag: (0x00B780A0, 8)}):
            self.assertEqual(wsproto_bindings(bad), (bad, None))

    def test_complete_layout_requires_unique_early_and_late_owners(self):
        from native_bss import COMPANIONS, OWNER_ANCHORS, complete_layout

        counts = dict.fromkeys(COMPANIONS, 1)
        self.assertTrue(complete_layout(counts, OWNER_ANCHORS))
        self.assertFalse(complete_layout({**counts, "_xmouse.obj": 2}, OWNER_ANCHORS))
        self.assertFalse(complete_layout({**counts, "_wsproto.obj": 0}, OWNER_ANCHORS))
        wrong = {**OWNER_ANCHORS, "init.obj": OWNER_ANCHORS["wonline.obj"]}
        self.assertFalse(complete_layout(counts, wrong))
        va, _, name = OWNER_ANCHORS["ownrdraw.obj"][0]
        wrong = {**OWNER_ANCHORS, "ownrdraw.obj": [(va, 256, name)]}
        self.assertFalse(complete_layout(counts, wrong))
        moved = dict(OWNER_ANCHORS)
        moved["mouse.obj"] = moved.pop("_xmouse.obj")
        self.assertFalse(complete_layout(counts, moved))

    def test_worlddom_restores_cd_spacing_before_writepcx(self):
        from native_bss import worlddom_bindings

        sizes = (4, 8, 4, 4, 4, 16, 4, 8, 4, 8, 8, 4, 4, 12, 4, 4, 8, 4, 8, 8,
                 12, 4, 8, 4, 8, 8, 8, 4, 8, 4, 4, 4)
        first = "?g_WDTUnusedPointer1@@3V?$WDTPointer@D@@A"
        second = "?g_WDTUnusedPointer2@@3V?$WDTPointer@D@@A"
        country = "_?eu@?1??WDT_Country_Name@@YIAAVWstring@@H@Z@4V2@A"
        names = {4: country, 5: "_RECT_NONE", 9: "_RAD_60", 19: "_PIXELS_PER_LEPTON",
                 20: "_CELL_CENTER_COORD", 21: first, 23: second, 27: "_BRIDGE_LEPTON_HEIGHT"}
        bindings = {}
        cursor = 0x00B77EB0
        for i, size in enumerate(sizes):
            alignment = min(8, size & -size)
            cursor = (cursor + alignment - 1) & -alignment
            name = names.get(i, str(i))
            bindings[name] = cursor, size
            cursor += size

        targets, extent = worlddom_bindings(bindings)
        self.assertEqual(extent, (0x00B77EB0, 0x00B77F9C, 220))
        self.assertEqual(targets, bindings)
        self.assertEqual(targets[first], (0x00B77F54, 4))
        self.assertEqual(targets[second], (0x00B77F60, 4))
        for bad in (dict(bindings, extra=(0x00B77F64, 4)),
                    {**bindings, country: bindings["2"], "2": bindings[country]},
                    {**bindings, first: (0x00B77F60, 4)},
                    {**bindings, "_PIXELS_PER_LEPTON": bindings["22"], "22": bindings["_PIXELS_PER_LEPTON"]},
                    {**bindings, "25": (0x00B77F70, 4)}):
            self.assertEqual(worlddom_bindings(bad), (bad, None))

    def test_leading_unnamed_span_is_part_of_the_checked_extent(self):
        original = fixture()
        bindings = {"_first": (0x900014, 4), "_second": (0x900008, 4)}
        extent = (0x900000, 0x900018, 8)
        spans = ((0x90000C, 0x900014), (0x900000, 0x900008))
        before = CoffObject(original)
        after = CoffObject(reorder(original, bindings, extent, spans))
        self.assertEqual(len(after.sections[0].data), 24)
        self.assertEqual(after.sections[1:], before.sections[1:])
        self.assertEqual({s.name: s.value for s in after.symbols if s.name in bindings},
                         {"_first": 20, "_second": 8})
        self.assertEqual(reorder(original, bindings, extent, spans[:1]), original)
        self.assertEqual(reorder(original, bindings, extent, spans + ((0x900004, 0x900008),)), original)
        self.assertEqual(reorder(original, bindings, reserved=spans), original)

    def test_leading_span_checks_file_bytes_before_the_first_label(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "data").mkdir()
            (root / "data/native_bss_extents.csv").touch()
            (root / "data/native_bss_unnamed.csv").write_text(
                "object,retail_begin,retail_end,compiled_size,unnamed_spans\n"
                "sample.obj,0x900000,0x900010,8,0x900000:0x900008\n", encoding="ascii")
            obj = root / "sample.obj"
            obj.write_bytes(fixture())
            symbols = [(".data", 0x900008, 4, "_second", "bss", obj.name),
                       (".data", 0x90000C, 4, "_first", "bss", obj.name)]
            files = SimpleNamespace(ROOT=root, RETAIL=obj, TOTALS=obj)
            image = SimpleNamespace(by_name={".data": (0x8FFF00, 0x1000, 0, 0x108)},
                                    fill=lambda _, size: bytes(size))
            with patch("native_bss.paths", files), patch("native_bss.Retail", return_value=image):
                def run(rows):
                    return stage([obj], root, root / "stage", {"symbols": rows})

                result, = run(symbols)
                self.assertEqual(len(CoffObject(result.read_bytes()).sections[0].data), 16)
                for kind in ("global", "bss"):
                    self.assertEqual(run(symbols + [(".data", 0x900004, 4, "_other", kind, "x.obj")]), [obj])
                image.fill = lambda a, n: b"\x01" * n
                self.assertEqual(run(symbols), [obj])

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

    def test_fully_owned_extent_in_file_backed_zero_fill(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            obj = root / "auddev.obj"
            obj.write_bytes(fixture())
            (root / "data").mkdir()
            (root / "data/native_bss_unnamed.csv").touch()
            extent = root / "data/native_bss_extents.csv"
            extent.write_text("object,retail_begin,retail_end,compiled_size\nauddev.obj,0x900000,0x900008,8\n")
            files = SimpleNamespace(ROOT=root, RETAIL=obj, TOTALS=obj)
            symbols = [(".data", va, size, name, "bss", obj.name) for name, (va, size) in BINDINGS.items()]
            image = SimpleNamespace(by_name={".data": (0x8FFF00, 0x1000, 0, 0x108)},
                                    fill=lambda _, size: bytes(size))
            with patch("native_bss.paths", files), patch("native_bss.Retail", return_value=image):
                result, = stage([obj], root, root / "out", {"symbols": symbols})
                self.assertEqual(result.read_bytes(), reorder(obj.read_bytes(), BINDINGS))
                conflict = (".data", 0x900003, 1, "value", "global", "other.obj")
                self.assertEqual(stage([obj], root, root / "out", {"symbols": symbols + [conflict]}), [obj])
                image.fill = lambda _, size: b"\x01" * size
                self.assertEqual(stage([obj], root, root / "out", {"symbols": symbols}), [obj])
                image.fill = lambda _, size: bytes(size)
                extent.write_text("")
                self.assertEqual(stage([obj], root, root / "out", {"symbols": symbols}), [obj])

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

    def test_orders_depth_storage_only_when_both_sections_agree(self):
        from native_bss import order_depth_storage
        with TemporaryDirectory() as directory:
            out = Path(directory)
            depth = out / "_zbuffer.obj"
            abstract = out / "abstract.obj"
            pointer = "?DepthBuffer@@3PAVZBuffer@@A"
            gradients = "?ZGradients@@3PAUZGradStruct@@A"
            writer = ObjectWriter()
            writer.sections.extend((
                (".data", 0xC0300040, bytes(range(96)), [gradients], False),
                (".bss", 0xC0300080, bytes(4), [pointer], False),
            ))
            depth.write_bytes(writer.build())
            rows = [(".data", 0x817710, 96, gradients, "global", depth.name),
                    (".data", 0x817770, 28, "??_R0?AUIRTTITypeInfo@@@8", "rtti", abstract.name),
                    (".bss", 0x887644, 4, pointer, "bss", depth.name)]
            names = ("_RECT_NONE", "_RAD_90", "_RECT_NONE_2", "_CELL_NONE", "_CELL_LEPTON_DIAG",
                     "_RAD_60", "_CELL_SLOPE_ANGLE", "_COORD_NONE", "_CELL_DIAG_SLOPE_ANGLE",
                     "_RAD_45", "_PIXELS_PER_LEPTON", "_CELL_CENTER_COORD", "_BRIDGE_LEPTON_HEIGHT",
                     "_LEPTONS_PER_PIXEL", "_LEVEL_LEPTON_H")
            before = dict(zip(names, (32, 0, 112, 48, 88, 8, 128, 72, 16, 24, 56, 96, 136, 64, 140)))
            expected = dict(zip(names, (24, 0, 104, 76, 80, 88, 96, 120, 8, 16, 40, 48, 60, 64, 72)))
            va = 0x887630
            for name, width in zip(names, (16, 8, 16, 8, 8, 8, 8, 16, 8, 8, 8, 12, 4, 8, 4)):
                if name == "_RAD_90":
                    va = 0x887648
                rows.append((".bss", va, width, name, "bss", abstract.name))
                va += width
            writer = ObjectWriter()
            writer.sections.append((".bss", 0xC0400080, bytes(144), names, False))
            raw = bytearray(writer.build())
            table, = struct.unpack_from("<I", raw, 8)
            struct.pack_into("<I", raw, 40, 0)
            for i, name, *_ in read_symbols(raw):
                if name in before:
                    struct.pack_into("<I", raw, table + 18 * i + 8, before[name])
                    struct.pack_into("<H", raw, table + 18 * i + 14, 0)
            abstract.write_bytes(raw)
            retail = SimpleNamespace(fill=lambda va, size: bytes(range(size)))
            objects = [abstract, depth]
            result = order_depth_storage(objects, out, {"symbols": rows}, retail)
            self.assertEqual(result[0], depth)
            obj = CoffObject(result[1].read_bytes())
            self.assertEqual(len(obj.sections[0].data), 132)
            self.assertEqual({s.name: s.value for s in obj.symbols if s.name in before}, expected)
            self.assertEqual(abstract.read_bytes(), raw)
            for i in range(len(rows)):
                placement = {"symbols": rows[:i] + rows[i+1:]}
                self.assertEqual(order_depth_storage(objects, out, placement, retail), objects)
            retail.fill = lambda va, size: bytes(size)
            self.assertEqual(order_depth_storage(objects, out, {"symbols": rows}, retail), objects)

    def test_cursor_and_depth_share_the_aligned_slot_before_abstract(self):
        from native_bss import pair_cursor_depth

        cursor = "?MouseCursor@@3PAVMouse@@A"
        depth = "?DepthBuffer@@3PAVZBuffer@@A"
        rows = [(0x887640, 4, cursor, "mouse.obj"), (0x887644, 4, depth, "_zbuffer.obj"),
                (0x887648, 8, "_RAD_90", "abstract.obj")]

        def make(name, size, flags=0xC0400080):
            writer = ObjectWriter()
            writer.sections.append((".bss", flags, bytes(size), [name], False))
            if name == cursor:
                writer.sections.append((".text", 0x60500020, bytes(4), ["_use"], False, [(0, cursor, REL_DIR32)]))
            raw = bytearray(writer.build())
            struct.pack_into("<I", raw, 40, 0)
            table, = struct.unpack_from("<I", raw, 8)
            for i, label, *_ in read_symbols(raw):
                if label == name:
                    struct.pack_into("<HB", raw, table + 18 * i + 14, 0, 3 if name == "_RAD_90" else 2)
            return raw

        with TemporaryDirectory() as directory:
            out = Path(directory)
            paths = [out / (m + ".obj") for m in ("_winfix", "_zbuffer", "abstract", "mouse")]
            winfix, zbuf, abstract, mouse = paths
            winfix.write_bytes(make("_win", 144))
            zbuf.write_bytes(make(depth, 4, 0xC0300080))
            abstract.write_bytes(make("_RAD_90", 132))
            mouse.write_bytes(make(cursor, 169))
            before = [p.read_bytes() for p in paths]
            result = pair_cursor_depth(paths, out, rows)
            pair = CoffObject(result[1].read_bytes())
            self.assertEqual(len(pair.sections[0].data), 8)
            self.assertEqual({s.name: s.value for s in pair.symbols if s.section == 1 and s.name != ".bss"},
                             {cursor: 0, depth: 4})
            donor = CoffObject(result[3].read_bytes())
            self.assertEqual(len(donor.sections[0].data), 169)
            ref, = donor.sections[1].relocs
            self.assertEqual(ref.symbol, CoffObject(before[3]).sections[1].relocs[0].symbol)
            self.assertEqual((donor.by_index[ref.symbol].name, donor.by_index[ref.symbol].section), (cursor, 0))
            self.assertEqual([p.read_bytes() for p in paths], before)
            self.assertEqual(pair_cursor_depth(result, out, rows), result)
            for incomplete in (rows[:-1], rows + [(0x887642, 2, "_other", "mouse.obj")]):
                self.assertEqual(pair_cursor_depth(paths, out, incomplete), paths)
            separated = [winfix, zbuf, out / "extra.obj", abstract, mouse]
            self.assertEqual(pair_cursor_depth(separated, out, rows), separated)
            winfix.write_bytes(make("_win", 140))
            self.assertEqual(pair_cursor_depth(paths, out, rows), paths)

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
    def test_missing_tab_keeps_tactical_size_but_orders_its_groups(self):
        import native_bss_groups

        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "data").mkdir()
            (root / "data/native_bss_extents.csv").touch()
            (root / "data/native_bss_unnamed.csv").write_text(
                "object,retail_begin,retail_end,compiled_size,unnamed_spans\n"
                "tactical.obj,0x900000,0x900010,8,0x900004:0x90000C\n", encoding="ascii")
            obj = root / "tactical.obj"
            obj.write_bytes(fixture())
            files = SimpleNamespace(ROOT=root, RETAIL=obj, TOTALS=obj)
            image = SimpleNamespace(by_name={".data": (0x8FFF00, 0x1000, 0, 0x100)})
            symbols = [(".data", 0x90000C, 4, "_first", "bss", obj.name),
                       (".data", 0x900000, 4, "_second", "bss", obj.name)]
            with patch("native_bss.paths", files), patch("native_bss.Retail", return_value=image), \
                    patch.dict(native_bss_groups.RUNS, {obj.name: (0, 8, 0x90000C, 0x900000)}):
                path, = stage([obj], root, root / "out", {"symbols": symbols})
            # The complete extent would grow to 16 bytes. Only its in-place order is safe.
            changed = CoffObject(path.read_bytes())
            self.assertEqual(changed.sections, CoffObject(obj.read_bytes()).sections)
            self.assertEqual({s.name: s.value for s in changed.symbols if s.name in BINDINGS},
                             {"_first": 4, "_second": 0})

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
