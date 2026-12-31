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
from coffgen import ObjectWriter, REL_DIR32, REL_REL32, read_symbols
from native_bss import block_entries, reorder, stage

BINDINGS = {"_first": (0x900004, 4), "_second": (0x900000, 4)}


# Independent CD expectations for the synthetic COFF fixtures.
GEOMETRY_SLOTS = (
    ("_RAD_90", 8), ("_RECT_NONE", 16), ("_CELL_NONE", 8), ("_CELL_LEPTON_DIAG", 8),
    ("_RAD_60", 8), ("_CELL_SLOPE_ANGLE", 8), ("_COORD_NONE", 16),
    ("_CELL_DIAG_SLOPE_ANGLE", 8), ("_RAD_45", 8), ("_PIXELS_PER_LEPTON", 8),
    ("_CELL_CENTER_COORD", 12), ("_BRIDGE_LEPTON_HEIGHT", 4),
    ("_LEPTONS_PER_PIXEL", 8), ("_LEVEL_LEPTON_H", 4),
)
GEOMETRY_WITHOUT_RECT = tuple(slot for slot in GEOMETRY_SLOTS if slot[0] != "_RECT_NONE")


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
    @staticmethod
    def group_fixture(slots, size, reader=None, common=None, literal=None):
        writer = ObjectWriter()
        if common:
            writer.add_common(*common)
        writer.sections.append((".bss", 0xC0400080, bytes(size), list(slots), False))
        if literal:
            writer.sections.append((".bss", 0xC0301080, bytes(literal[1]), [literal[0]], True))
        if isinstance(reader, list):
            relocs = [(1 + 5 * i, n, REL_DIR32) for i, n in enumerate(reader)]
            writer.sections.append((".text", 0x60500020, b"\xb8\x01\0\0\0" * len(reader), ["_read"], False, relocs))
        elif reader:
            writer.sections.append((".text", 0x60500020, bytes(4), ["_read"], False, [(0, reader, REL_DIR32)]))
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        struct.pack_into("<I", raw, 40, 0)
        if literal:
            struct.pack_into("<I", raw, 80, 0)
        for index, name, *_ in read_symbols(raw):
            if literal and name == literal[0]:
                struct.pack_into("<H", raw, table + 18 * index + 14, 0)
            if name in slots:
                struct.pack_into("<I", raw, table + 18 * index + 8, slots[name][0])
                struct.pack_into("<H", raw, table + 18 * index + 14, 0)
        return bytes(raw)

    def test_globals_operands_require_unambiguous_instructions_and_dir32(self):
        from native_bss import globals_references

        operand = struct.pack("<I", 0x900004)
        code = b"\xb8" + operand + b"\x90"
        rel = SimpleNamespace(type=REL_DIR32, offset=1, symbol=1)
        section = SimpleNamespace(data=b"\xb8" + bytes(4) + b"\x90", is_code=True, relocs=[rel])
        obj = SimpleNamespace(sections=[section], by_index={1: SimpleNamespace(name="_first")})
        self.assertEqual(globals_references(obj, BINDINGS, code), {"_first"})
        self.assertIsNone(globals_references(obj, BINDINGS, code * 2))
        self.assertIsNone(globals_references(obj, BINDINGS, code[:-1] + b"\xcc"))
        self.assertIsNone(globals_references(obj, BINDINGS, b"\xb8" + bytes(4) + b"\x90"))
        section.relocs.append(rel)
        self.assertIsNone(globals_references(obj, BINDINGS, code))
        section.relocs.pop()
        rel.offset = 3
        self.assertIsNone(globals_references(obj, BINDINGS, code))
        rel.offset, rel.type = 1, REL_REL32
        self.assertIsNone(globals_references(obj, BINDINGS, code))

    def test_globals_rejoins_anims_to_the_player_and_session_runs(self):
        from native_bss import order_globals_storage

        # Compiled offset, CD address and slot size, in compiler order.
        rows = [
            (0x0, 0x8B40C8, 24), (0x18, 0x8B40E8, 24), (0x30, 0xA8ECD8, 8), (0x38, 0xA8EB20, 8),
            (0x40, 0x8B4100, 8), (0x48, 0xA83DB0, 8), (0x50, 0x8B4108, 24), (0x68, 0x8B4120, 24),
            (0x80, 0x8B4168, 8), (0x88, 0x8B41E0, 24), (0xA0, 0xA83CD9, 3), (0xA8, 0x8B4138, 24),
            (0xC0, 0x8B4150, 24), (0xD8, 0x8B40E0, 8), (0xE0, 0x8B4190, 24), (0xF8, 0x8B4178, 24),
            (0x110, 0x8B4170, 8), (0x118, 0x8B41A8, 24), (0x130, 0x8B41C0, 8), (0x138, 0x8B41C8, 24),
            (0x150, 0x8B41F8, 1884176), (0x1CC160, 0xA80208, 24), (0x1CC178, 0xA80228, 24), (0x1CC190, 0xA8E958, 8),
            (0x1CC198, 0xA80240, 136), (0x1CC220, 0xA802C8, 14736), (0x1CFBB0, 0xA83C58, 16), (0x1CFBC0, 0xA83C68, 24),
            (0x1CFBD8, 0xA83C80, 24), (0x1CFBF0, 0xA83C98, 24), (0x1CFC08, 0xA83CB8, 24), (0x1CFC20, 0xA8EAE4, 4),
            (0x1CFC24, 0xA83CD0, 4), (0x1CFC28, 0xA83ED0, 29452), (0x1D6F38, 0xA83CE0, 24), (0x1D6F50, 0xA83CF8, 24),
            (0x1D6F68, 0xA83D10, 48), (0x1D6F98, 0xA83D50, 24), (0x1D6FB0, 0xA83D48, 1), (0x1D6FB1, 0xA83D49, 3),
            (0x1D6FB4, 0xA83D4C, 4), (0x1D6FB8, 0xA83D68, 24), (0x1D6FD0, 0xA8E8C8, 8), (0x1D6FD8, 0xA83D80, 24),
            (0x1D6FF0, 0xA83D98, 24), (0x1D7008, 0xA83E00, 24), (0x1D7020, 0xA83DC8, 24), (0x1D7038, 0xA83DE8, 24),
            (0x1D7050, 0xA80220, 8), (0x1D7058, 0xA83E18, 16), (0x1D7068, 0xA83E30, 24), (0x1D7080, 0xA83CDC, 4),
            (0x1D7084, 0xA83E48, 128), (0x1D7104, 0xA83ECC, 4), (0x1D7108, 0xA8B1DC, 4), (0x1D7110, 0xA8B1E0, 24),
            (0x1D7128, 0xA8B1F8, 8), (0x1D7130, 0xA8EB58, 8), (0x1D7138, 0xA8B200, 24), (0x1D7150, 0xA83DBC, 4),
            (0x1D7154, 0xA83EC8, 4), (0x1D7158, 0xA8B218, 24), (0x1D7170, 0xA8B230, 8), (0x1D7178, 0xA8B238, 12508),
            (0x1DA254, 0xA8E314, 4), (0x1DA258, 0xA8E318, 24), (0x1DA270, 0xA8E330, 24), (0x1DA288, 0xA8E348, 24),
            (0x1DA2A0, 0xA8E360, 24), (0x1DA2B8, 0xA8EC98, 8), (0x1DA2C0, 0xA8E378, 8), (0x1DA2C8, 0xA8E380, 16),
            (0x1DA2D8, 0xA83D40, 8), (0x1DA2E0, 0xA8E390, 24), (0x1DA2F8, 0xA8E3A8, 1024), (0x1DA6F8, 0xA8E7A8, 4),
            (0x1DA6FC, 0xA8E7AC, 4), (0x1DA700, 0xA83CD7, 2), (0x1DA704, 0xA83DC0, 4), (0x1DA708, 0xA8E7B0, 276),
            (0x1DA81C, 0xA83DB8, 4), (0x1DA820, 0xA8E8D0, 24), (0x1DA838, 0xA8E8E8, 112), (0x1DA8A8, 0xA8E960, 8),
            (0x1DA8B0, 0xA8E968, 24), (0x1DA8C8, 0xA83CB0, 8), (0x1DA8D0, 0xA8E988, 24), (0x1DA8E8, 0xA83CD4, 3),
            (0x1DA8EB, 0xA8E9A0, 1), (0x1DA8EC, 0xA83E28, 8), (0x1DA8F4, 0xA8E980, 4), (0x1DA8F8, 0xA8E9A8, 24),
            (0x1DA910, 0xA8E9C0, 176), (0x1DA9C0, 0xA8EA70, 116), (0x1DAA38, 0xA8EAE8, 24), (0x1DAA50, 0xA8EB00, 24),
            (0x1DAA68, 0xA8EC68, 12), (0x1DAA74, 0xA8EB18, 4), (0x1DAA78, 0xA83DE0, 8), (0x1DAA80, 0xA8EB28, 24),
            (0x1DAA98, 0xA8EB40, 24), (0x1DAAB0, 0xA8EB60, 184), (0x1DAB68, 0xA8EC18, 24), (0x1DAB80, 0xA8EC30, 4),
            (0x1DAB84, 0xA8EC34, 4), (0x1DAB88, 0xA8EC38, 24), (0x1DABA0, 0xA8EC50, 24), (0x1DABB8, 0xA8EC74, 1),
            (0x1DABB9, 0xA8E8C4, 4), (0x1DABC0, 0xA8EC78, 24), (0x1DABD8, 0xA8EC90, 4), (0x1DABDC, 0xA8EC94, 4),
            (0x1DABE0, 0xA8ECA0, 24), (0x1DABF8, 0xA8ECB8, 24), (0x1DAC10, 0xA8ECD0, 8), (0x1DAC18, 0xA8ECE0, 72),
            (0x1DAC60, 0xA8ED28, 24), (0x1DAC78, 0xA8ED40, 24),
        ]
        # The compiler and CD both have 25 consecutive one-byte flags,
        # then Debug_Console and two bytes of alignment before GasSystem.
        tail = (4,) + (1,) * 25 + (3, 4, 4, 1, 3, 4, 4, 4, 1, 3, 4, 4, 1, 3, 4, 4, 40, 4, 4, 4, 1)
        offset, va = 0x1DAC90, 0xA8ED58
        for width in tail:
            rows.append((offset, va, width))
            offset += width
            va += width
        names = {
            0xA8ED84: "?Frame@@3HA", 0xA8ED8C: "?_dialog_count@@3HA", 0xA8ED58: "_LEVEL_LEPTON_H",
            0x8B40E8: "?Teams@", 0x8B4100: "?PathCount@@3HA", 0x8B4108: "?Units@",
            0xA80228: "?Houses@", 0xA80240: "?AnimControl@@3U_VQAConfig@@A", 0xA802C8: "?OutList@",
            0xA8EB00: "?TechnoTypes@", 0xA8EB18: "?SidebarRedraws@@3HA", 0xA8EB20: "_RAD_45",
        }
        for va in (0x8B4170, 0xA83CB0, 0xA83CD7, 0xA83E28):
            names[va] = f"?DAT_{va:08X}@@3PAEA"
        for va in (0x8B41C0, 0xA83D49, 0xA8E378, 0xA8EC74, 0xA8ECD0, 0xA8ED75, 0xA8ED81, 0xA8ED88, 0xA8ED91, 0xA8ED9D, 0xA8EDD4):
            names[va] = f"?flag_{va:x}@@3_NA"
        slots = {names.get(va, f"_{va:x}"): (off, va, size) for off, va, size in rows}
        entries = [(va, size, name) for name, (_, va, size) in slots.items()]
        starts = sorted([va for va, _, _ in entries] + [0xA8EDE0])
        refs = [names[v] for v in (0xA8ED58, 0x8B40E8, 0x8B4108, 0xA80228, 0xA802C8, 0xA8EB00, 0xA8EB20)]
        refs += [n for n in slots if n not in names.values()][:89 - len(refs)]

        def image(readers):
            return b"".join(b"\xb8" + struct.pack("<I", slots[n][1] + 1) for n in readers)

        def order(obj, rows, code=image(refs), boundaries=starts):
            retail = SimpleNamespace(by_name={".data": (0x800000, 0x300000, 0, 0x10000),
                                              ".text": (0x401000, len(code), 0, len(code))},
                                     fill=lambda va, width: code)
            return order_globals_storage(obj, rows, retail, boundaries)

        raw = self.group_fixture(slots, 0x1DAD15, refs)
        # The final 47 symbols already have retail offsets. Never resize Globals.
        self.assertIsNone(order(self.group_fixture(slots, 0x1DAD35, refs), entries))
        ordered = order(raw, entries)
        combined = CoffObject(ordered)
        self.assertEqual(len(combined.sections[0].data), 0xA8EDDD - 0x8B40C8)
        offsets = {slots[s.name][1]: s.value for s in combined.symbols if s.name in slots}
        self.assertEqual(offsets, {va: va - 0x8B40C8 for _, va, _ in slots.values()})
        self.assertEqual(order(ordered, entries), ordered)
        self.assertIsNone(order(raw, entries[:-1]))
        self.assertIsNone(order(raw, entries, boundaries=starts[:-1]))
        self.assertIsNone(order(raw, entries, boundaries=sorted(starts + [0x8B4101])))
        self.assertIsNone(order(raw, entries, image(refs) * 2))
        self.assertIsNone(order(raw, entries, image(refs[::-1])))
        self.assertIsNone(order(raw, entries, image(refs)[:-1]))
        # The same widths and boundaries cannot hide a swapped pair of vectors.
        swapped = [(0x8B4108 if va == 0x8B40E8 else 0x8B40E8 if va == 0x8B4108 else va, w, n)
                   for va, w, n in entries]
        self.assertIsNone(order(raw, swapped))
        # Swapping adjacent flags leaves both blocks dense but breaks the native sequence.
        swapped = [(va ^ 1 if va in (0xA8ED62, 0xA8ED63) else va, size, name)
                   for va, size, name in entries]
        self.assertIsNone(order(raw, swapped))
        # Newly referenced storage requires a fresh identification.
        changed = refs[:-1] + [names[0xA83CD7]]
        referenced = self.group_fixture(slots, 0x1DAD15, changed)
        self.assertIsNone(order(referenced, entries, image(changed)))
        for target in (0x8B4100, 0xA8EB18, 0xA80240, 0xA83C58, 0xA83C98, 0xA83CB8, 0xA8B238, 0xA8E9A8, 0xA8E9C0, 0xA8ED40, 0xA8ED61, 0xA8EDA8):
            bad = [(va, size - 4 if va == target else size, name) for va, size, name in entries]
            self.assertIsNone(order(raw, bad))

    def test_dialog_span_requires_complete_owners_and_aligned_intervening_blocks(self):
        from native_bss import verify_dialog_span

        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            directory = root / "retail-bss"
            directory.mkdir()
            paths = [directory / (name + ".obj") for name in
                     ("nullmgr", "object", "objtype", "obscure", "options", "overlay",
                      "overtype", "ovrlight", "ownrdraw")]
            for path, size in zip(paths, (None, 136, None, 0, 128, 216, 140, None, None)):
                if size is None:
                    continue
                writer = ObjectWriter()
                writer.sections.append((".bss", 0xC0400080, bytes(size), [], False))
                path.write_bytes(writer.build())
            verify_dialog_span(paths, root)
            for altered in (paths[1:], paths + paths[:1], [root / paths[0].name, *paths[1:]],
                            [paths[0], root / "object.obj", *paths[2:]],
                            paths[:4] + [root / "extra.obj"] + paths[4:]):
                with self.assertRaises(ValueError):
                    verify_dialog_span(altered, root)
            paths[4].write_bytes(paths[1].read_bytes())
            with self.assertRaises(ValueError):
                verify_dialog_span(paths, root)

    def test_keyboard_passes_through_between_verified_blocks(self):
        from coffgen import set_alignment
        from native_bss import KEYBOARD, KEYBOARD_SPAN, keyboard_layouts

        raw = set_alignment(self.group_fixture({KEYBOARD: (0,)}, 4), 1, 4)
        retail = SimpleNamespace(by_name={".data": (0x900000, 0x1000, 0, 0x100)})
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            paths = [root / name for name in KEYBOARD_SPAN]
            tile, key, _, _, _, warhead, _ = paths
            key.write_bytes(raw)
            by_owner = {"_keyboar.obj": [(0x900200, 4, KEYBOARD)],
                        "_logic.obj": [(0x900208, 24, "?Logic@@3VLogicClass@@A")]}

            tiles = "?IsometricTiles@@3V?$DynamicVectorClass@PAVIsometricTileClass@@@@A"
            fields = [*GEOMETRY_SLOTS[:-1], (tiles, 24), GEOMETRY_SLOTS[-1]]
            cursor, tile_slots = 0, {}
            for name, width in fields:
                tile_slots[name] = (cursor,)
                cursor += width
            by_owner[tile.name] = [(0x900168 + tile_slots[n][0], w, n) for n, w in fields]
            before = dict(tile_slots, _LEPTONS_PER_PIXEL=(112,), _BRIDGE_LEPTON_HEIGHT=(120,),
                          _LEVEL_LEPTON_H=(152,))
            before[tiles] = (128,)
            tile.write_bytes(self.group_fixture(before, 156))

            def layouts():
                starts = sorted(va for slots in by_owner.values() for va, w, _ in slots if w > 0)
                return keyboard_layouts(paths, by_owner, starts, retail)

            self.assertFalse(layouts())
            fields = list(GEOMETRY_WITHOUT_RECT)
            fields.insert(7, ("?Warheads@@3V?$DynamicVectorClass@PAVWarheadTypeClass@@@@A", 24))
            slots = {}
            cursor = 0
            for name, width in fields:
                slots[name] = (cursor,)
                cursor += width
            by_owner["_warhead.obj"] = [(0x900400 + slots[n][0], w, n) for n, w in fields]
            # VC6 packs the two integers last, after the aligned doubles.
            compiled = dict(slots, _BRIDGE_LEPTON_HEIGHT=(128,), _LEPTONS_PER_PIXEL=(120,),
                            _LEVEL_LEPTON_H=(132,))
            warhead.write_bytes(self.group_fixture(compiled, 136))
            for starts in ([], [0x900484], [0x900488, 0x900488], [0x900490]):
                by_owner["_weapon.obj"] = [(va, 8, "_next") for va in starts]
                self.assertFalse(layouts())
            by_owner["_weapon.obj"] = [(0x900488, 8, "_next")]
            for address in (0x9001F8, 0x9001FC, 0x900204, 0x900208, 0x900404, 0x900484):
                by_owner["extra.obj"] = [(address, 4, "_occupied")]
                self.assertFalse(layouts())
            del by_owner["extra.obj"]
            wrong = dict(compiled, _CELL_LEPTON_DIAG=(8,))
            warhead.write_bytes(self.group_fixture(wrong, 136))
            self.assertFalse(layouts())
            warhead.write_bytes(self.group_fixture(compiled, 136))
            by_owner["_keyboar.obj"] = [(0x900200, 8, KEYBOARD)]
            self.assertFalse(layouts())
            by_owner["_keyboar.obj"] = [(0x900200, 4, KEYBOARD)]
            paths.insert(1, root / "unexpected.obj")
            self.assertFalse(layouts())
            paths.pop(1)
            self.assertEqual(layouts()[tile], ((0x900168, 0x900200, 156), ((0x9001FC, 0x900200),)))
            files = SimpleNamespace(RETAIL=tile, TOTALS=key)
            symbols = [(".data", va, w, n, "bss", owner) for owner, rows in by_owner.items()
                       for va, w, n in rows]

            def run(entries=symbols):
                with (patch("native_bss.paths", files), patch("native_bss.Retail", return_value=retail),
                      patch("native_bss.complete_layout", return_value=True), patch("native_bss.verify_dialog_span")):
                    return stage(paths, root, root / "out", {"symbols": entries})

            staged = run()
            self.assertEqual([p for p, q in zip(paths, staged) if p != q], [tile, warhead])
            self.assertEqual(key.read_bytes(), raw)
            self.assertEqual(len(CoffObject(staged[0].read_bytes()).sections[0].data), 152)
            self.assertEqual(staged[5].read_bytes(), self.group_fixture(slots, 136))
            with self.assertRaises(ValueError):
                run(symbols + [(".data", 0x9001FC, 4, "_extra", "global", "other.obj")])

            # A naturally packed block needs no extra four bytes before Weapon.
            warhead.write_bytes(self.group_fixture(slots, 132))
            self.assertEqual(run(), [staged[0], *paths[1:]])
            key.write_bytes(set_alignment(raw, 1, 8))
            self.assertEqual(run(), [staged[0], *paths[1:]])
            key.write_bytes(set_alignment(raw, 1, 16))
            self.assertFalse(layouts())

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

    def test_shared_geometry_matches_the_cd_slots(self):
        from native_bss import geometry_slots
        self.assertEqual(geometry_slots(), GEOMETRY_SLOTS)

    def test_shared_geometry_requires_independent_agreement(self):
        from native_bss import shared_geometry

        def block(source, base, fields):
            return {f"src/{source}.cpp::{name}": hex(base + 32 * i)
                    for i, (name, _) in enumerate(fields)}

        first = block("one", 0x900000, GEOMETRY_SLOTS)
        other = block("two", 0x910000, GEOMETRY_SLOTS)
        short = block("three", 0x920000, GEOMETRY_WITHOUT_RECT)
        with self.assertRaises(ValueError):
            shared_geometry({**first, **short})
        rows = {**first, **short, **other}
        self.assertEqual(shared_geometry(dict(reversed(rows.items()))), GEOMETRY_SLOTS)
        with self.assertRaises(ValueError):
            shared_geometry({**rows, "src/two.cpp::_RAD_90": first["src/one.cpp::_RAD_90"]})
        with self.assertRaises(ValueError):
            shared_geometry({**rows, "src/other.cpp::_RAD_45": "0x930004"})
        for key in ("src/two.cpp::_RAD_90", "src/three.cpp::_RAD_90"):
            for shift in (32, 40):
                with self.assertRaises(ValueError):
                    shared_geometry({**rows, key: hex(int(rows[key], 16) + shift)})

    def test_geometry_block_ends_at_the_next_contribution(self):
        from native_bss import checked_reorder, geometry_extent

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

        # An aligned neighbour accepts either native length. An unverified
        # input must remain distinguishable from an already ordered one.
        extent, keep = geometry_extent(rows, starts + [begin + 128])
        ordered = [(name, va - begin) for va, _, name in rows]
        for size in (124, 128):
            original = self.dialog_object(ordered, size)
            self.assertIs(checked_reorder(original, bindings, extent, (), keep_size=keep), original)
            corrupt = bytearray(original)
            table, = struct.unpack_from("<I", original, 8)
            section = next(i for i, name, *_ in read_symbols(original) if name == ".bss")
            struct.pack_into("<I", corrupt, table + 18 * (section + 1), size + 4)
            self.assertIsNone(checked_reorder(bytes(corrupt), bindings, extent, (), keep_size=keep))
        for bad in (self.dialog_object(ordered, 132), self.dialog_object(ordered[:-1], 124)):
            self.assertIsNone(checked_reorder(bad, bindings, extent, (), keep_size=True))

        for tail in ([], [125], [126, 128], [128, 128], [132]):
            self.assertIsNone(geometry_extent(rows, starts + [begin + x for x in tail]))
        for bad in (rows[:-1], rows + rows[:1], [(begin, 8, "_other")] + rows[1:],
                    [(begin, 4, "_RAD_90")] + rows[1:], [(begin + 4, 8, "_RAD_90")] + rows[1:]):
            self.assertIsNone(geometry_extent(bad, starts + [begin + 128]))

    def test_geometry_without_rect_keeps_the_compiled_length(self):
        from native_bss import geometry_extent

        begin = 0x89C780  # brain.obj
        slots = [slot for slot in GEOMETRY_SLOTS if slot[0] != "_RECT_NONE"]
        offsets = [16, 32, 72, 8, 96, 56, 24, 0, 40, 80, 104, 48, 108]
        target = [0, 8, 16, 24, 32, 40, 56, 64, 72, 80, 92, 96, 104]
        fields = [(name, off) for (name, _), off in zip(slots, offsets)]
        rows = [(begin + off, width, name) for (name, width), off in zip(slots, target)]
        starts = [va for va, _, _ in rows]
        extent, keep = geometry_extent(rows[::-1], starts + [begin + 112])
        self.assertEqual(extent, (begin, begin + 108, 112))
        self.assertTrue(keep)
        bindings = {name: (va, width) for va, width, name in rows}
        result = reorder(self.dialog_object(fields, 112), bindings, extent, keep_size=keep)
        expected = [(name, off) for (name, _), off in zip(slots, target)]
        self.assertEqual(result, self.dialog_object(expected, 112))

        for tail in ([], [108], [110], [112, 112], [120]):
            self.assertIsNone(geometry_extent(rows, starts + [begin + x for x in tail]))
        for bad in (rows[:-1], [(begin, 8, "_RECT_NONE")] + rows[1:],
                    [(begin, 4, "_RAD_90")] + rows[1:]):
            self.assertIsNone(geometry_extent(bad, starts + [begin + 112]))

    def test_mixed_geometry_preserves_both_coff_lengths_only_at_an_aligned_boundary(self):
        from native_bss import geometry_extent

        begin = 0x87E8B0
        # AStar's search object sits between RAD_90 and RECT_NONE in the CD.
        fields = [("_search", 0)] + [(name, 3200 + off) for (name, _), off in zip(
            GEOMETRY_SLOTS, [16, 32, 48, 88, 8, 112, 72, 24, 0, 56, 96, 120, 64, 124])]
        raw = self.dialog_object(fields, 3328)
        rows = [(begin + 8, 3200, "_search")]
        for off, (name, width) in zip([0, 8, 24, 32, 40, 48, 56, 72, 80, 88, 96, 108, 112, 120],
                                      GEOMETRY_SLOTS):
            rows.append((begin + off + (3200 if off else 0), width, name))
        starts = sorted(va for va, _, _ in rows)
        boundary = begin + 3328
        extent, keep = geometry_extent(rows, starts + [boundary])
        self.assertTrue(keep)
        bindings = {name: (va, width) for va, width, name in rows}
        result = reorder(raw, bindings, extent, keep_size=keep)
        self.assertNotEqual(raw, result)
        self.assertEqual(result, self.dialog_object([(n, bindings[n][0] - begin) for n, _ in fields], 3328))
        wrong_size = self.dialog_object(fields, 3332)
        self.assertEqual(reorder(wrong_size, bindings, extent, keep_size=keep), wrong_size)
        for tail in ([], [boundary - 4], [boundary, boundary], [boundary + 8]):
            self.assertIsNone(geometry_extent(rows, starts + tail))
        for name in ("_RECT_NONE", "_unknown"):
            bad = rows[:1] + [(begin, 8, name)] + rows[2:]
            self.assertIsNone(geometry_extent(bad, starts + [boundary]))

    def test_abstract_type_literal_occupies_a_four_byte_slot_only_at_the_cd_boundary(self):
        from native_bss import WIDE_EMPTY

        extent = (0x008876C8, 0x00887734, 112)
        raw = fixture(extra_comdat={WIDE_EMPTY: 2})
        inside = [(0x00887730, 4, "_first")]
        self.assertEqual(block_entries(raw, inside + [(0x00887734, 4, WIDE_EMPTY)], extent), inside)
        self.assertEqual(block_entries(raw, inside + [(0x00887738, 4, WIDE_EMPTY)], extent), [])
        self.assertEqual(block_entries(raw, inside + [(0x00887734, 8, WIDE_EMPTY)], extent), [])

    def test_atl_roots_require_the_complete_selectany_group_and_exact_gap(self):
        from native_bss import retained_atl_bss

        create = "?ATL_CREATE_OBJECT@CComApartment@ATL@@2IA"
        libid = "?m_libid@CComModule@ATL@@2U_GUID@@A"
        module = "?_pModule@ATL@@3PAVCComModule@1@A"
        labels = {create: 4, libid: 16, module: 4}
        before = (".data", 0x900004, 4, "_last", "bss", "init.obj")
        after = (".data", 0x90001C, 4, module, "bss", "init.obj")
        placement = {"symbols": [after, before]}
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "init.obj"
            path.write_bytes(fixture(extra_comdat=labels))
            self.assertEqual(retained_atl_bss([path], placement), (create, libid))
            flag = (".data", 0x900008, 4, create, "bss", "init.obj")
            guid = (".data", 0x90000C, 16, libid, "bss", "init.obj")

            def roots(*rows):
                return retained_atl_bss([path], {"symbols": [after, *rows, before]})

            self.assertEqual(roots(guid, flag), (create, libid))
            self.assertEqual(roots(flag), ())
            self.assertEqual(roots(guid), ())
            self.assertEqual(roots(flag, flag, guid), ())
            self.assertEqual(roots(flag, (".data", 0x900010, *guid[2:])), ())
            self.assertEqual(roots(flag, (*guid[:2], 12, *guid[3:])), ())
            self.assertEqual(retained_atl_bss([path, path], placement), ())
            self.assertEqual(retained_atl_bss([path], None), ())
            moved = (".data", 0x900020, *after[2:])
            self.assertEqual(retained_atl_bss([path], {"symbols": [before, moved]}), ())
            for bad in ({create: 4, module: 4}, {**labels, libid: 12}, {libid: 16, create: 4, module: 4}):
                path.write_bytes(fixture(extra_comdat=bad))
                self.assertEqual(retained_atl_bss([path], placement), ())

    def test_atl_roots_skip_only_storage_supplied_by_guid_alignment(self):
        from coffgen import set_alignment
        from native_bss import ATL_BSS, retained_atl_bss

        create, libid, module = ATL_BSS
        before = (".data", 0x900008, 4, "_last", "bss", "init.obj")
        after = (".data", 0x900020, 4, module, "bss", "init.obj")
        placement = {"symbols": [before, after]}
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "init.obj"
            raw = fixture(extra_comdat=ATL_BSS)
            path.write_bytes(raw)
            self.assertEqual(retained_atl_bss([path], placement), (create, libid))
            path.write_bytes(set_alignment(raw, 4, 8))
            self.assertEqual(retained_atl_bss([path], placement), (libid,))
            full = {"symbols": [before, (".data", 0x90000C, 4, create, "bss", "init.obj"),
                                (".data", 0x900010, 16, libid, "bss", "init.obj"), after]}
            self.assertEqual(retained_atl_bss([path], full), (create, libid))
            # Moving both addresses preserves the gap but violates the GUID alignment.
            shifted = [(sec, va + 4, w, n, k, o) for sec, va, w, n, k, o in placement["symbols"]]
            self.assertEqual(retained_atl_bss([path], {"symbols": shifted}), ())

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

    def test_house_extent_leaves_only_alignment_after_cell_none(self):
        # The last dword in Base is no longer a definition in House.
        # Match the VC6 offsets to the CD order, including the final dword.
        offsets = (56, 48, 96, 0, 112, 160, 168, 64, 40, 224, 216, 144, 228, 88, 32, 128, 200, 232, 136, 236, 120, 116)
        widths = (8, 8, 16, 32, 4, 8, 32, 24, 8, 4, 8, 12, 4, 8, 8, 8, 12, 4, 8, 4, 4, 4)

        positions = (0, 2, 4, 5, 8, 10, 11, 13, 14, 15, 16, 17, 18, 19)
        names = {i: name for i, (name, _) in zip(positions, GEOMETRY_SLOTS)}
        names[21] = "?LowPowerAnnounced@@3HA"
        fields = [(names.get(i, f"_item{i}"), offset) for i, offset in enumerate(offsets)]
        raw = self.dialog_object(fields, 240)
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            obj = root / "house.obj"
            obj.write_bytes(raw)
            paths = SimpleNamespace(ROOT=Path(__file__).resolve().parents[2], RETAIL=obj, TOTALS=obj)
            image = SimpleNamespace(by_name={".data": (0x00810000, 0x400000, 0, 0x70000)})
            symbols = [(".data", 0x0089C374, 4, "?UnusedHouse@@3PAVHouseClass@@A", "bss", "base.obj")]
            symbols.insert(0, (".data", 0x00A8F048, 8, "_next", "bss", "next.obj"))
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
                                 {name: va - 0x00A8EF58 for _, va, _, name, _, _ in symbols[2:]})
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
        from coffgen import set_alignment
        from native_bss import complete_block

        raw = set_alignment(fixture(first_size=268, common=("_index", 4)), 1, 8)
        rows = [(0xB0EA30, 4, "_second"), (0xB0EA34, 268, "_first"), (0xB78824, 4, "_index")]
        retail = SimpleNamespace(by_name={".data": (0xB0EA30, 0x100000, 0, 0)})

        def order(entries):
            return complete_block(raw, entries, "techno.obj", retail, starts=[0xB0EB40])

        obj = CoffObject(order(rows))
        symbols = {s.name: (s.section, s.value) for s in obj.symbols}
        self.assertEqual(symbols["_index"], (0, 4))
        self.assertEqual(symbols["_second"], (1, 0))
        self.assertEqual(symbols["_first"], (1, 4))
        self.assertEqual(obj.sections[1], CoffObject(raw).sections[1])
        for extra in ((0xB78824, 8, "_index"), (0xB78824, 4, "_unknown")):
            with self.subTest(extra=extra), self.assertRaises(ValueError):
                order(rows[:2] + [extra])

    def test_adjacent_literal_can_bound_a_growing_block(self):
        from native_bss import compiled_extent

        begin = 0x900000
        end = begin + 28
        literal = "??_C@_00A@?$AA@"
        fields = {"_RECT_NONE": (0,), "_value": (16,), "_last": (20,)}
        raw = self.group_fixture(fields, 24, literal=(literal, 1))
        rows = [(begin, 4, "_value"), (begin + 8, 16, "_RECT_NONE"), (begin + 24, 4, "_last")]
        starts = [end, end + 4]
        self.assertEqual(compiled_extent(raw, rows + [(end, 1, literal)], starts, begin),
                         (begin, end, 24))
        for extra in ((end, 2, literal), (end, 1, "_other"), (end - 1, 1, literal)):
            self.assertIsNone(compiled_extent(raw, rows + [extra], starts, begin))
        self.assertIsNone(compiled_extent(raw, rows, starts, begin))

    def test_pointer_vector_requires_known_widths_and_both_orders(self):
        from native_bss import compiled_extent

        base = 0x900000
        vector = "?List@@3V?$DynamicVectorClass@PAVItem@@@@A"
        pointer = "?Current@@3PAVItem@@A"
        raw = self.group_fixture({pointer: (0,), vector: (8,)}, 32)
        rows = [(base, 24, vector), (base + 24, 4, pointer)]
        self.assertEqual(compiled_extent(raw, rows, [base + 32], base), (base, base + 28, 32))
        for width in (20, 28):
            other = [(base, width, vector), (base + width, 4, pointer)]
            self.assertIsNone(compiled_extent(raw, other, [base + 32], base))

    def test_crossing_into_zero_fill_requires_a_zero_prefix(self):
        from native_bss import compiled_extent

        base = 0x900000
        raw = self.group_fixture({"_RECT_NONE": (0,), "_value": (16,)}, 20)
        rows = [(base, 4, "_value"), (base + 8, 16, "_RECT_NONE")]
        image = SimpleNamespace(by_name={".data": (base, 0x1000, 0, 8)}, fill=lambda _, n: bytes(n))
        self.assertEqual(compiled_extent(raw, rows, [base + 24], base + 8, retail=image),
                         (base, base + 24, 20))
        self.assertIsNone(compiled_extent(raw, rows, [base + 24], base + 24, retail=image))
        image.fill = lambda _, n: bytes(n - 1) + b"X"
        self.assertIsNone(compiled_extent(raw, rows, [base + 24], base + 8, retail=image))

    def test_equal_size_crossing_retains_extent_for_owner_checks(self):
        from native_bss import compiled_extent, ordinary_block

        base = 0x900000
        raw = self.group_fixture({"_RECT_NONE": (0,), "_left": (16,), "_right": (20,)}, 24)
        rows = [(base, 4, "_left"), (base + 4, 4, "_right"), (base + 8, 16, "_RECT_NONE")]
        image = SimpleNamespace(by_name={".data": (base, 0x1000, 0, 8)}, fill=lambda _, n: bytes(n))
        extent = compiled_extent(raw, rows, [base + 24], base + 8, retail=image)
        self.assertEqual(extent, (base, base + 24, 24))

        def stage(symbols):
            return ordinary_block(raw, rows, "audio.obj", extent, (), True, image, [], symbols)

        ordered = stage([])
        self.assertIsNotNone(ordered)
        self.assertNotEqual(ordered, raw)
        self.assertEqual(len(CoffObject(ordered).sections[0].data), 24)
        self.assertIsNone(stage([(".data", base + 4, 4, "_other", "data", "other.obj")]))
        image.fill = lambda _, n: bytes(n - 1) + b"X"
        self.assertIsNone(compiled_extent(raw, rows, [base + 24], base + 8, retail=image))
        self.assertIsNone(stage([]))

    def test_duplicate_basename_requires_one_contributor_and_a_known_boundary(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            paths = [root / name / "audio.obj" for name in ("a", "b")] + [root / "play.obj"]
            raw = self.group_fixture({"_RECT_NONE": (0,), "_value": (16,)}, 20)
            empty = ObjectWriter()
            empty.sections.append((".text", 0x60500020, bytes(4), ["_play"], False))
            for path in paths:
                path.parent.mkdir(exist_ok=True)
                path.write_bytes(empty.build())
            paths[0].write_bytes(raw)
            base = 0x900000
            symbols = [(".data", base, 4, "_value", "bss", "audio.obj"),
                       (".data", base + 8, 16, "_RECT_NONE", "bss", "audio.obj"),
                       (".data", base + 32, 4, "_next", "bss", "play.obj")]
            layouts = {paths[2]: ((base + 24, base + 36, 12), ((base + 24, base + 32),))}
            image = SimpleNamespace(by_name={".data": (base, 0x1000, 0, 0)})
            files = SimpleNamespace(RETAIL=paths[0], TOTALS=paths[1])
            with (patch("native_bss.paths", files), patch("native_bss.Retail", return_value=image),
                  patch("native_bss.leading_layouts", return_value=layouts),
                  patch("native_bss.complete_layout", return_value=True), patch("native_bss.verify_dialog_span")):
                staged = stage(paths, root, root / "out", {"symbols": symbols})
                self.assertNotEqual(staged[0], paths[0])
                self.assertEqual(staged[1:], paths[1:])
                paths[1].write_bytes(raw)
                self.assertEqual(stage(paths, root, root / "out", {"symbols": symbols}), paths)
                paths[1].write_bytes(empty.build())
                layouts.clear()
                self.assertEqual(stage(paths, root, root / "out", {"symbols": symbols}), paths)

    def test_rectangle_only_header_after_a_four_byte_global(self):
        from native_bss import compiled_extent

        # Model the former bfiofile2 layout with the volume after the rectangle.
        begin = 0x900000
        fields = {"_RECT_NONE": (0,), "_volume": (16,)}
        raw = self.group_fixture(fields, 20)
        rows = [(begin, 4, "_volume"), (begin + 8, 16, "_RECT_NONE")]
        starts = [begin, begin + 8, begin + 24]
        self.assertEqual(compiled_extent(raw, rows, starts, begin), (begin, begin + 24, 20))
        for name in ("_RAD_90", "_other"):
            # A lone angle or an unrelated field does not establish a rectangle block.
            other = self.group_fixture({name: (0,), "_volume": (8,)}, 12)
            self.assertIsNone(compiled_extent(other, [rows[0], (begin + 8, 8, name)],
                                              [begin, begin + 8, begin + 16], begin))

    def test_geometry_alignment_uses_storage_width_before_padding(self):
        from native_bss import packed_geometry_size

        for name, width in (("_RECT_NONE", 16), ("_COORD_NONE", 12), ("_CELL_CENTER_COORD", 12)):
            with self.subTest(name=name):
                first = (0, 4, "_value")
                self.assertEqual(packed_geometry_size([first, (8, width, name)]), 8 + width)
                self.assertIsNone(packed_geometry_size([first, (4, width, name)]))
        self.assertEqual(packed_geometry_size([(0, 4, "_value"), (4, 4, "_CELL_NONE")]), 8)

    def test_mixed_fields_need_one_alignment_that_explains_both_orders(self):
        from native_bss import compiled_extent

        base = 0x900000
        for width, offset in ((12, 8), (16, 4)):
            raw = self.group_fixture({"_first": (0,), "_field": (offset,), "_RECT_NONE": (24,)}, 40)
            rows = [(base, 16, "_RECT_NONE"), (base + 16, width, "_field"), (base + 16 + width, 4, "_first")]
            end = base + 20 + width
            self.assertEqual(compiled_extent(raw, rows, [base + 40 if width == 16 else end], base),
                             (base, end, 40))
        # The 12-byte field needs eight-byte alignment in COFF but only
        # four could produce the proposed placement after _first.
        raw = self.group_fixture({"_first": (0,), "_field": (8,), "_RECT_NONE": (24,)}, 40)
        bad = [(base, 16, "_RECT_NONE"), (base + 16, 4, "_first"), (base + 20, 12, "_field")]
        self.assertIsNone(compiled_extent(raw, bad, [base + 32], base))

    def test_exact_mixed_blocks_require_both_packings_and_a_unique_neighbour(self):
        from native_bss import complete_block

        base = 0x900000
        retail = SimpleNamespace(by_name={".data": (base, 256, 0, 0)})
        # The pointers occupy different gaps between the geometry fields
        # in VC6. In the target they follow the last geometry constant.
        for owner, offsets, pointers in (
            ("gscreen.obj", [16, 32, 48, 88, 8, 112, 72, 24, 0, 56, 96, 120, 64, 124], [52]),
            ("unittype.obj", [16, 32, 48, 88, 8, 112, 72, 24, 0, 56, 96, 124, 64, 128], [132, 136, 120, 52]),
        ):
            fields = {name: (off,) for (name, _), off in zip(GEOMETRY_SLOTS, offsets)}
            rows = []
            end = base
            for name, width in GEOMETRY_SLOTS:
                rows.append((end, 4 if name == "_CELL_NONE" else width, name))
                end += width
            for i, off in enumerate(pointers):
                name = f"_ptr{i}"
                fields[name] = (off,)
                rows.append((end, 4, name))
                end += 4
            starts = [va for va, _, _ in rows] + [end]
            raw = self.group_fixture(fields, end - base)
            target = {name: (va - base,) for va, _, name in rows}
            with self.subTest(owner=owner):
                result = complete_block(raw, rows[::-1], owner, retail, starts=starts)
                self.assertEqual(result, self.group_fixture(target, end - base))
                for bad in (starts[:-1], starts + [end], starts[:-1] + [end + 1],
                            sorted(starts + [base + 4]), starts[1:]):
                    with self.assertRaises(ValueError):
                        complete_block(raw, rows, owner, retail, starts=bad)
                overlap = self.group_fixture(dict(fields, _ptr0=(48,)), end - base)
                with self.assertRaises(ValueError):
                    complete_block(overlap, rows, owner, retail, starts=starts)
                wrong = rows[:]
                wrong[0] = (base, 4, "_RAD_90")
                with self.assertRaises(ValueError):
                    complete_block(raw, wrong, owner, retail, starts=starts)

    def test_shorter_block_can_end_at_a_unique_four_byte_neighbour(self):
        from native_bss import compiled_extent, fits_before_next_block

        base = 0x900000
        raw = self.group_fixture({"_first": (0,), "_RECT_NONE": (8,)}, 24, common=("_index", 4))
        inside = [(base, 16, "_RECT_NONE"), (base + 16, 4, "_first")]
        rows = inside + [(base + 256, 4, "_index")]
        end = base + 20
        extent = compiled_extent(raw, rows, [end], base)
        self.assertEqual(extent, (base, end, 24))
        self.assertFalse(fits_before_next_block(extent, (), [end]))
        for starts in ([], [end, end], [end + 1], [end + 8]):
            self.assertIsNone(compiled_extent(raw, rows, starts, base))
        for extra in ((base + 256, 8, "_index"), (base + 256, 4, "_other"), (end - 2, 4, "_index")):
            self.assertIsNone(compiled_extent(raw, inside + [extra], [end], base))

    def test_field_widths_use_types_instead_of_addresses(self):
        from native_bss import field_widths

        rows = [(0x900000, 4, "?visible@Panel@@2_NA"), (0x900004, 4, "?flag@@3_NA"),
                (0x900008, 8, "?byte@@3EA"), (0x900010, 3, "_?guard@?1??f@@YAXXZ@4EA"),
                (0xB07BB1, 4, "_int"), (0xB0B519, 4, "?counter@@3HA")]
        self.assertEqual([width for _, width, _ in field_widths(b"", rows)], [1, 1, 1, 1, 4, 4])

    def test_local_static_guard_requires_direct_byte_reads_and_writes(self):
        from coffgen import CLASS_EXTERNAL, CLASS_STATIC
        from native_bss import field_widths

        def width(load=0x8A, store=0x88, modrm=0x0D, addend=0, storage=CLASS_STATIC, name="_$S42"):
            writer = ObjectWriter()
            writer.sections.append((".bss", 0xC0300080, bytes(4), [name], False))
            code = struct.pack("<BBIBBI", load, modrm, addend, store, 0x15, 0)
            writer.sections.append((".text", 0x60500020, code, ["_use"], False,
                                    [(2, name, REL_DIR32), (8, name, REL_DIR32)]))
            raw = bytearray(writer.build())
            table, = struct.unpack_from("<I", raw, 8)
            index, = [i for i, n, *_ in read_symbols(raw) if n == name]
            struct.pack_into("<HB", raw, table + 18 * index + 14, 0, storage)
            return field_widths(raw, [(0x900010, 4, name)])[0][1]

        self.assertEqual(width(), 1)
        for args in (dict(load=0x8B), dict(store=0x89), dict(store=0x8A), dict(modrm=0x05 + 0x40),
                     dict(addend=1), dict(storage=CLASS_EXTERNAL), dict(name="_$Something")):
            with self.subTest(args=args):
                self.assertEqual(width(**args), 4)

    def test_required_block_checks_the_typed_flag_before_deriving_its_extent(self):
        from native_bss import complete_block

        base = 0x900000
        retail = SimpleNamespace(by_name={".data": (base, 64, 0, 0)})
        raw = self.group_fixture({"?flag@@3_NA": (0,), "_RECT_NONE": (8,)}, 24)
        rows = [(base, 16, "_RECT_NONE"), (base + 16, 4, "?flag@@3_NA")]
        result = complete_block(raw, rows, "objtype.obj", retail, starts=[base + 24])
        self.assertEqual(result, self.group_fixture({"?flag@@3_NA": (16,), "_RECT_NONE": (0,)}, 24))
        with self.assertRaises(ValueError):
            complete_block(raw, rows, "objtype.obj", retail, starts=[base + 20])

    def test_mixed_geometry_packing_explains_a_shorter_or_longer_section(self):
        from native_bss import compiled_extent

        # The first vector follows the bridge height in VC6 and precedes the level height on CD.
        # Weapons follows the slope angle in VC6 and precedes the bridge height on CD.
        for slots, offsets, target, extra, size, span in (
            (GEOMETRY_SLOTS, [16, 32, 48, 88, 8, 112, 72, 24, 0, 56, 96, 120, 64, 152],
             [0, 8, 24, 32, 40, 48, 56, 72, 80, 88, 96, 108, 112, 144], (128, 120), 156, 148),
            (GEOMETRY_WITHOUT_RECT, [16, 32, 72, 8, 96, 56, 24, 0, 40, 80, 128, 48, 132],
             [0, 8, 16, 24, 32, 40, 56, 64, 72, 80, 120, 128, 136], (104, 96), 136, 140),
        ):
            begin = 0x900000
            fields = {name: (off,) for (name, _), off in zip(slots, offsets)}
            fields["_vector"] = (extra[0],)
            raw = self.group_fixture(fields, size)
            rows = [(begin + off, 16 if name == "_CELL_CENTER_COORD" and span == 140 else width, name)
                    for (name, width), off in zip(slots, target)]
            rows.append((begin + extra[1], 24, "_vector"))
            boundary = begin + span + 4
            starts = sorted(va for va, _, _ in rows) + [boundary]
            extent = compiled_extent(raw, rows[::-1], starts, begin)
            self.assertEqual(extent, (begin, begin + span, size))
            result = reorder(raw, {n: (a, w) for a, w, n in rows}, extent)
            self.assertEqual(len(CoffObject(result).sections[0].data), span)
            for bad in (rows[:-1], rows + rows[:1], [(begin, 4, "_RAD_90")] + rows[1:],
                        rows[:-1] + [(begin + extra[1] - 4, 24, "_vector")]):
                self.assertIsNone(compiled_extent(raw, bad, starts, begin))
            # An extra word can equal the mapped span for Weapons. Even if
            # the lengths match, the final gap is not valid alignment.
            padded = self.group_fixture(fields, size + 4)
            candidate = compiled_extent(padded, rows, starts, begin)
            self.assertEqual(reorder(padded, {n: (a, w) for a, w, n in rows}, candidate,
                                     keep_size=True), padded)
            for bad in (self.group_fixture(fields, size + 8),
                        self.group_fixture(dict(fields, _vector=(extra[0] - 4,)), size)):
                self.assertIsNone(compiled_extent(bad, rows, starts, begin))
            self.assertIsNone(compiled_extent(raw, rows, starts + [boundary], begin))

    def test_tooltip_and_voxel_animations_have_separate_rectangles(self):
        from native_bss import compiled_extent, reorder

        # _tooltip has a header rectangle and one pointer. LINK aligns _vanim.
        tips = self.group_fixture({"_RECT_NONE": (0,), "_tips": (16,)}, 20)
        start = 0x900000
        self.assertEqual(reorder(tips, {"_RECT_NONE": (start, 16), "_tips": (start + 16, 4)}), tips)

        base = start + 24
        fields = [*GEOMETRY_SLOTS[:2], ("_anims", 24), ("_CELL_NONE", 4), *GEOMETRY_SLOTS[3:]]
        offsets = [16, 32, 48, 72, 112, 8, 136, 96, 24, 0, 80, 120, 144, 88, 148]
        target = [0, 8, 24, 48, 56, 64, 72, 80, 96, 104, 112, 120, 132, 136, 144]
        raw = self.group_fixture({n: (o,) for (n, _), o in zip(fields, offsets)}, 152)
        rows = [(base + o, width, n) for (n, width), o in zip(fields, target)]
        self.assertEqual(compiled_extent(raw, rows, [base + 152], base), (base, base + 148, 152))
        rows[1] = (base + 8, 12, "_RECT_NONE")
        self.assertIsNone(compiled_extent(raw, rows, [base + 152], base))

    def test_compiled_extent_needs_matching_lengths_and_one_aligned_neighbour(self):
        from native_bss import compiled_extent, ordinary_block

        begin = 0x900000
        rows = [(begin, 4, "_second"), (begin + 4, 8, "_first")]
        retail = SimpleNamespace(by_name={".data": (begin, 64, 0, 0)})
        raw = self.group_fixture({"_first": (0,), "_second": (8,)}, 12)
        extent = compiled_extent(raw, rows[::-1], [begin + 16], begin)
        self.assertEqual(extent, (begin, begin + 12, 12))
        result = ordinary_block(raw, rows, "test.obj", extent, (), True, retail, [], [])
        self.assertEqual(result, self.group_fixture({"_first": (4,), "_second": (0,)}, 12))
        for tail in ([], [12], [14, 16], [16, 16], [24]):
            self.assertIsNone(compiled_extent(raw, rows, [begin + n for n in tail], begin))
        self.assertIsNone(compiled_extent(raw, rows, [begin + 16], begin + 4))
        padded = self.group_fixture({"_first": (0,), "_second": (8,)}, 16)
        self.assertIsNone(compiled_extent(padded, rows, [begin + 16], begin))
        damaged = bytearray(raw)
        table, = struct.unpack_from("<I", raw, 8)
        struct.pack_into("<I", damaged, table + 18, 16)
        self.assertIsNone(ordinary_block(damaged, rows, "test.obj", extent, (), True, retail, [], []))

    def test_compiled_extent_preserves_only_recognized_folded_sections(self):
        from coffgen import set_alignment
        from native_bss import compiled_extent, ordinary_block

        begin = 0x900000
        rows = [(va, width, name) for name, (va, width) in BINDINGS.items()]
        retail = SimpleNamespace(by_name={".data": (begin, 64, 0, 0)})
        for name in ("??_C@_00A@?$AA@", "_unknown"):
            raw = set_alignment(fixture(extra_comdat=name), 1, 8)
            extent = compiled_extent(raw, rows, [begin + 8], begin)
            self.assertEqual(extent, (begin, begin + 8, 8))
            result = ordinary_block(raw, rows, "test.obj", extent, (), True, retail, [], [])
            if name == "_unknown":
                self.assertIsNone(result)
            else:
                self.assertNotEqual(result, raw)
                self.assertEqual(CoffObject(result).sections, CoffObject(raw).sections)

    def test_audited_tail_must_fit_before_one_aligned_neighbour(self):
        from native_bss import fits_before_next_block

        # The compiled DSurface ends one byte short of EBolt. Its last
        # pointer in CD order ends four bytes before EBolt.
        begin, end, size = 0x8A0928, 0x8A0E14, 1263
        extent = (begin, end, size)
        boundary = 0x8A0E18
        self.assertTrue(fits_before_next_block(extent, (), [begin, boundary, boundary + 8]))
        for tail in ([], [end], [end + 2, boundary], [boundary, boundary], [boundary + 8]):
            self.assertFalse(fits_before_next_block(extent, (), [begin] + tail))
        for length in (size - 4, size - 3, size + 2):
            self.assertFalse(fits_before_next_block((begin, end, length), (), [boundary]))
        self.assertFalse(fits_before_next_block(extent, [(begin, begin + 8)], [boundary]))

    def partial_stage(self, owner, raw, rows, *, extra=(), code=None):
        if code is None:
            code = b"".join(struct.pack("<I", va) for va, _, _ in rows)
        image = SimpleNamespace(by_name={".data": (0x800000, 0x400000, 0, 0), ".text": (0, len(code), 0, len(code))},
                                fill=lambda va, n: code[va:va + n])
        symbols = [(".data", va, width, name, "bss", owner) for va, width, name in rows]
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            path = root / owner
            path.write_bytes(raw)
            files = SimpleNamespace(RETAIL=path, TOTALS=path)
            with patch("native_bss.paths", files), patch("native_bss.Retail", return_value=image):
                result, = stage([path], root, root / "out", {"symbols": symbols + list(extra)})
                return result.read_bytes()

    def test_mixed_geometry_gaps_require_matching_neighbours(self):
        from native_bss import interior_spans, packed_geometry_size

        rows = []
        end = 0x900000
        for name, width in GEOMETRY_SLOTS:
            rows.append((end, width, name))
            end += width
        self.assertEqual(interior_spans(rows + [(end + 1, 1, "_flag")]), ((end, end + 1),))
        left = (end, 20, "?left@@3PAHA")
        right = (end + 40, 20, "?right@@3PAHA")
        self.assertFalse(interior_spans(rows + [left, right]))
        for other in ((end + 36, 20, right[2]), (right[0], 16, right[2]), (right[0], 20, "?right@@3PADA")):
            self.assertFalse(interior_spans(rows + [left, other]))
        self.assertEqual(packed_geometry_size([(0, 1, "_x"), (1, 2, "?flag@@3_NA")]), 3)
        self.assertIsNone(packed_geometry_size([(0, 1, "_x"), (1, 2, "_short")]))

    def test_required_geometry_gap_preserves_padded_end_and_rejects_collisions(self):
        from native_bss import complete_block

        base = 0x900000
        offset = 0
        fields, rows = {}, []
        for name, width in (*GEOMETRY_SLOTS, ("?flag@@3_NA", 4)):
            fields[name] = (offset,)
            rows.append((base + offset + (8 if offset >= 40 else 0), width, name))
            offset += width
        raw = self.group_fixture(fields, offset)
        end = base + offset + 8
        code = b"".join(struct.pack("<I", va) for va, _, _ in rows)
        image = SimpleNamespace(by_name={".data": (0x800000, 0x400000, 0, 0), ".text": (0, len(code), 0, len(code))},
                                fill=lambda va, n: code[va:va + n])
        symbols = [(".data", va, w, n, "bss", "nullmgr.obj") for va, w, n in rows]

        def stage_block(mapped):
            return complete_block(raw, rows, "nullmgr.obj", image, starts=[end], symbols=mapped)

        bindings = {n: (va, 1 if n.endswith("@@3_NA") else w) for va, w, n in rows}
        expected = reorder(raw, bindings, (base, end, offset), ((base + 40, base + 48),))
        self.assertNotEqual(expected, raw)
        self.assertEqual(stage_block(symbols), expected)
        clash = (".data", base + 47, 1, "_occupied", "global", "other.obj")
        for bad in (None, symbols + [clash]):
            with self.assertRaisesRegex(ValueError, "unverified BSS gap"):
                stage_block(bad)

    def test_init_boundary_follows_the_aligned_atl_sections(self):
        from native_bss import ATL_BSS, atl_boundary

        raw = bytearray(fixture(extra_comdat=ATL_BSS))
        # The GUID between the two four-byte fields is eight-byte aligned.
        struct.pack_into("<I", raw, 20 + 3 * 40 + 36, 0xC0401080)
        obj = CoffObject(raw)
        end = 0x900011
        module = 0x900028
        entries = [(module, 4, "?_pModule@ATL@@3PAVCComModule@1@A")]
        self.assertTrue(atl_boundary(raw, obj, end, [module], entries))
        for starts in ([], [module - 4], [module - 4, module], [module, module], [module + 4]):
            self.assertFalse(atl_boundary(raw, obj, end, starts, entries))
        self.assertFalse(atl_boundary(raw, obj, end, [module], []))

        create, libid, _ = ATL_BSS
        full = [(module - 20, 4, create), (module - 16, 16, libid), *entries]
        starts = [a for a, _, _ in full]
        self.assertTrue(atl_boundary(raw, obj, end, starts, full[::-1]))
        for other in (full[1:], [full[0], *entries], [*full, full[0]],
                      [(module - 21, 4, create), *full[1:]],
                      [full[0], (module - 16, 8, libid), *entries]):
            self.assertFalse(atl_boundary(raw, obj, end, starts, other))
        for other in ([end, *starts], [*starts, module + 1], [*starts[:2], module - 1, module]):
            self.assertFalse(atl_boundary(raw, obj, end, other, full))

    def test_array_limit_requires_the_same_relocated_compare(self):
        from native_bss import text_supports_slots

        base, width = 0x900000, 6000
        limit = base + width
        name = "?SelectableObjects@Tactical@@2PAUSelectable@1@A"
        slots = [(base, width, name)]
        gaps = [(limit, limit + 4)]

        def loop(operand):
            return bytes.fromhex("83c00c3d") + struct.pack("<I", operand) + bytes.fromhex("7cec")

        def accepts(code, addend=width, target=name):
            writer = ObjectWriter()
            writer.sections.append((".text", 0x60500020, loop(addend), ["_walk"], False,
                                    [(4, target, REL_DIR32)]))
            data = struct.pack("<I", base) + code
            image = SimpleNamespace(by_name={".text": (0, len(data), 0, len(data))},
                                    fill=lambda va, n: data[va:va + n])
            return text_supports_slots(image, slots, gaps, CoffObject(writer.build()))

        self.assertTrue(accepts(loop(limit)))
        self.assertFalse(accepts(loop(limit), addend=width - 4))
        self.assertFalse(accepts(loop(limit), target="_other"))
        for bad in (b"", loop(limit)[1:], loop(limit) * 2, loop(limit) + loop(limit + 1)):
            self.assertFalse(accepts(bad))

    def test_dialog_gap_requires_the_letter_table_and_coordinate(self):
        from native_bss import interior_spans

        rows = []
        offset = 0
        for name, width in GEOMETRY_SLOTS:
            if name == "_COORD_NONE":
                table = (offset, 64, "?letters@@3PAUGDLetterEntry@@A")
                rows.append(table)
                offset += 96
            rows.append((offset, width, name))
            offset += width
        self.assertEqual(interior_spans(rows), ((table[0] + 64, table[0] + 96),))
        rows[rows.index(table)] = (table[0], 64, "?other@@3PAHA")
        self.assertFalse(interior_spans(rows))

    def test_interior_word_needs_two_packings_and_unoccupied_storage(self):
        base = 0x900000
        left, right = "?left@@3HA", "?right@@3HA"
        fields = {}
        rows = []
        offset = 0
        for name, width in (*GEOMETRY_SLOTS, (left, 4), (right, 4)):
            fields[name] = (offset,)
            rows.append((base + offset + (4 if name == right else 0), width, name))
            offset += width
        raw = self.group_fixture(fields, offset)
        word = base + offset - 4
        bindings = {n: (va, w) for va, w, n in rows}
        expected = reorder(raw, bindings, (base, base + offset + 4, offset), ((word, word + 4),))
        self.assertNotEqual(expected, raw)
        code = b"".join(struct.pack("<I", va) for va, _, _ in rows)
        self.assertEqual(self.partial_stage("sample.obj", raw, rows), expected)
        for bad in (code[4:], code[:-4], code + struct.pack("<I", word + 1)):
            self.assertEqual(self.partial_stage("sample.obj", raw, rows, code=bad), raw)
        for kind in ("global", "bss"):
            clash = (".data", word + 2, 1, "_occupied", kind, "other.obj")
            self.assertEqual(self.partial_stage("sample.obj", raw, rows, extra=[clash]), raw)
        for bad in (rows[:-1], rows[:-1] + [(word + 8, 4, right)],
                    rows[:-1] + [(word + 4, 2, right)]):
            self.assertEqual(self.partial_stage("sample.obj", raw, bad), raw)
        short = self.group_fixture(fields, offset + 4)
        self.assertEqual(self.partial_stage("sample.obj", short, rows), short)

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
        result = self.partial_stage("dropship.obj", raw, rows)
        self.assertEqual(self.partial_stage("dropship.obj", raw, rows, code=b""), raw)
        obj = CoffObject(result)
        expected = {n: off for n, _, off, _ in fields}
        self.assertEqual({s.name: s.value for s in obj.symbols if s.name in expected}, expected)
        self.assertEqual(len(obj.sections[0].data), 188)
        # With DSurface present, preserve both VC6 length fields and move only the symbols.
        starts = [va for va, _, _ in rows] + [0x008A0928]
        retail = SimpleNamespace(by_name={".data": (0x800000, 0x400000, 0, 0)})
        retained = complete_block(raw, rows, "dropship.obj", retail, starts=starts)
        self.assertEqual(retained, self.dialog_object(list(expected.items()), 192))
        for index in (1, 7):
            overlapping = rows.copy()
            address, _, name = rows[index]
            overlapping[index] = (address, 80, name)
            with self.assertRaises(ValueError):
                complete_block(raw, overlapping, "dropship.obj", retail, starts=starts)

    def test_dialog_tables_require_the_two_startup_overlaps(self):
        from native_bss import DIALOG_COLORS, DIALOG_STARTS, DIALOG_TEAMS, dialog_tables

        entries = {name: (0x2000 + 16 * i, width) for i, (name, width) in enumerate(GEOMETRY_SLOTS)}
        entries.update({DIALOG_STARTS: (0x1000, 96), DIALOG_TEAMS: (0x1100, 64),
                        DIALOG_COLORS: (0x1200, 96), "_RECT_NONE": (0x1060, 16),
                        "_RAD_45": (0x1260, 8), "_PIXELS_PER_LEPTON": (0x1268, 8)})
        self.assertEqual(dialog_tables(entries), {DIALOG_STARTS: 108, DIALOG_TEAMS: 64, DIALOG_COLORS: 108})
        for name, value in [(DIALOG_STARTS, (0x1000, 108)), (DIALOG_TEAMS, (0x1100, 60)),
                            ("_RECT_NONE", (0x1064, 16)), ("_PIXELS_PER_LEPTON", (0x1270, 8)),
                            ("_CELL_NONE", (0x1104, 4)), ("_RAD_45", (0x1260, 4))]:
            with self.subTest(name=name), self.assertRaises(ValueError):
                dialog_tables({**entries, name: value})

    def test_dialog_initializers_require_one_consistent_text_base(self):
        from native_bss import dialog_initializers

        ctors = [SimpleNamespace(name="_$E1", value=0), SimpleNamespace(name="_$E2", value=32)]
        first = dict(tu="src/gdlgsupp.cpp", sym="_$E1", addr="0x410000", len="0x17")
        second = dict(first, sym="_$E2", addr="0x410020")
        rows = [second, dict(first, tu="src/other.cpp"), first]
        self.assertEqual(dialog_initializers(ctors, rows), (0x410000, [(0, 23), (32, 55)]))
        for bad in ([first], [first, first], [first, dict(second, addr="0x410024")],
                    [dict(first, len="0x21"), second], [first, dict(second, len="0")]):
            with self.subTest(rows=bad), self.assertRaises(ValueError):
                dialog_initializers(ctors, bad)

    def test_dialog_overlap_requires_all_three_store_sequences(self):
        from native_bss import DIALOG_COLORS, DIALOG_STARTS, DIALOG_TEAMS, verify_dialog_stores

        start = 0x410000
        code = bytearray(32)
        cd = bytearray(code)
        entries = {DIALOG_COLORS: (0x8000, 96), DIALOG_STARTS: (0x9000, 96), DIALOG_TEAMS: (0xA000, 64)}
        symbols = [SimpleNamespace(name=n) for n in entries]
        relocs = []
        for index, ops in enumerate(([b"\xA3"] * 9, [b"\xC7\x05"] * 9, [b"\xA3"] * 4 + [b"\xC7\x05"])):
            address = entries[symbols[index].name][0]
            for i, op in enumerate(ops):
                relocs.append(SimpleNamespace(offset=len(code) + len(op), symbol=index, type=REL_DIR32))
                code.extend(op + struct.pack("<I", i * 12))
                cd.extend(op + struct.pack("<I", address + i * 12))

        def check(records=relocs, end=32):
            section = SimpleNamespace(data=code, relocs=records)
            verify_dialog_stores(section, symbols, lambda va, n: cd[va-start:va-start+n], start, end, entries)

        check()
        for i, reloc in enumerate(relocs):
            with self.subTest(store=i):
                for payload in (code, cd):
                    payload[reloc.offset] ^= 1
                    with self.assertRaisesRegex(ValueError, "unverified"):
                        check()
                    payload[reloc.offset] ^= 1
        with self.assertRaisesRegex(ValueError, "missing"):
            check(relocs[:-1])
        with self.assertRaisesRegex(ValueError, "unverified"):
            check(relocs + relocs[-1:])
        with self.assertRaisesRegex(ValueError, "unverified"):
            check(end=33)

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

    def test_owner_draw_needs_both_neighbours_and_an_unreferenced_buffer(self):
        from native_bss import OWNER_ANCHORS, leading_layouts

        anchor, = OWNER_ANCHORS["ownrdraw.obj"]
        buffer = "?DAT_00AC1BE0@@3PAEA"
        begin = anchor[0] - 64
        fields = [*GEOMETRY_SLOTS[:5], (anchor[2], anchor[1]), (buffer, 192), *GEOMETRY_SLOTS[5:]]
        offsets, rows = {}, []
        cursor = 0
        for name, width in fields:
            offsets[name] = (cursor,)
            rows.append((begin + cursor + (8 if cursor < 48 else 16), width, name))
            cursor += width
        end = begin + cursor + 16
        following = (end + 7) & -8
        code = b"".join(struct.pack("<I", va) for va, _, n in rows if n != buffer)
        image = SimpleNamespace(by_name={".data": (0x800000, 0x400000, 0, 0), ".text": (0, len(code), 0, len(code))},
                                fill=lambda va, n: code[va:va + n])
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "ownrdraw.obj"
            path.write_bytes(self.group_fixture(offsets, cursor))
            owners = {path.name: rows, "ovrlight.obj": [(begin - 8, 8, "_before")],
                      "palette.obj": [(following, 4, "_after")]}

            def layouts(mapping, complete=True):
                starts = sorted(va for entries in mapping.values() for va, _, _ in entries)
                return leading_layouts([path], mapping, starts, image, complete)

            self.assertEqual(layouts(owners)[path], ((begin, end, cursor),
                             ((begin, begin + 8), (anchor[0] - 8, anchor[0]))))
            self.assertFalse(layouts(owners, complete=False))
            for missing in ("ovrlight.obj", "palette.obj"):
                self.assertFalse(layouts({**owners, missing: []}))
            self.assertFalse(layouts({**owners, "other.obj": [(end, 1, "_collision")]}))
            path.write_bytes(self.group_fixture(offsets, cursor, reader=buffer))
            self.assertFalse(layouts(owners))

    def test_audio_keeps_its_length_and_audplay_passes_through(self):
        base = 0x900000
        thread = base + 32
        fields = [(base, 8, "_a"), (base + 8, 8, "_b"), (base + 16, 4, "_c"), (base + 20, 4, "_d")]
        # VC6 needs two four-byte alignment gaps in Audio. CD order packs
        # its fields together, leaving eight bytes before the thread.
        raw = self.group_fixture({"_a": (8,), "_b": (24,), "_c": (0,), "_d": (16,)}, 32)
        expected = self.group_fixture({n: (va - base,) for va, _, n in fields}, 32)
        rows = [(thread, 128, "_thread"), (thread + 128, 4, "_threadHandle"),
                (thread + 132, 4, "_threadId"), (thread + 136, 24, "_streamLock"),
                (thread + 160, 12, "_streams"), (thread + 172, 4, "_initialized"),
                (thread + 176, 4, "_threadCreated")]
        offsets = {n: (v - thread,) for v, _, n in rows}
        player = self.group_fixture(offsets, 180)
        code = b"".join(struct.pack("<I", v) for v, _, _ in rows)
        symbols = [(".data", va, w, n, "bss", owner) for owner, entries in (
            ("audio.obj", fields), ("audplay.obj", rows), ("audtimer.obj", [(thread + 184, 8, "_timer")]))
                   for va, w, n in entries]
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            audio, play = root / "audio.obj", root / "audplay.obj"
            audio.write_bytes(raw)
            play.write_bytes(player)
            files = SimpleNamespace(RETAIL=audio, TOTALS=play)
            image = SimpleNamespace(by_name={".data": (base, 512, 0, 0), ".text": (0, len(code), 0, len(code))},
                                    fill=lambda va, size: code[va:va + size])

            def run(entries=symbols):
                with (patch("native_bss.paths", files), patch("native_bss.Retail", return_value=image),
                      patch("native_bss.complete_layout", return_value=True), patch("native_bss.verify_dialog_span")):
                    return stage([audio, play], root, root / "out", {"symbols": entries})

            ordered, untouched = run()
            self.assertEqual(ordered.read_bytes(), expected)
            self.assertEqual(untouched, play)
            self.assertFalse((root / "out/retail-bss/audplay.obj").exists())
            self.assertRaises(ValueError, run, symbols[:-1])
            # The last int ends at byte 180. LINK aligns AudTimer to 184.
            padded = symbols.copy()
            padded[-2] = (".data", thread + 176, 8, "_threadCreated", "bss", "audplay.obj")
            self.assertRaisesRegex(ValueError, "unverified Audio / AudPlay", run, padded)
            for kind in ("global", "bss"):
                self.assertRaises(ValueError, run, symbols + [(".data", thread - 1, 1, "_other", kind, "x.obj")])
            image.fill = lambda va, size: bytes(size)
            self.assertRaises(ValueError, run)
            image.fill = lambda va, size: code[va:va + size]
            audio.write_bytes(self.group_fixture({n: (va - base,) for va, _, n in fields}, 24))
            self.assertRaises(ValueError, run)
            audio.write_bytes(raw)
            offsets["_threadHandle"], offsets["_threadId"] = offsets["_threadId"], offsets["_threadHandle"]
            play.write_bytes(self.group_fixture(offsets, 180))
            self.assertRaises(ValueError, run)
            stale = [32, 168, 164, 0, 176, 160, 24]
            play.write_bytes(self.group_fixture({n: (off,) for (_, _, n), off in zip(rows, stale)}, 188))
            self.assertRaises(ValueError, run)
            self.assertEqual(self.partial_stage("audplay.obj", player, rows), player)

    def test_leading_span_checks_file_bytes_before_the_first_label(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            obj = root / "sample.obj"
            obj.write_bytes(fixture())
            symbols = [(".data", 0x900008, 4, "_second", "bss", obj.name),
                       (".data", 0x90000C, 4, "_first", "bss", obj.name)]
            files = SimpleNamespace(ROOT=root, RETAIL=obj, TOTALS=obj)
            image = SimpleNamespace(by_name={".data": (0x8FFF00, 0x1000, 0, 0x108)},
                                    fill=lambda _, size: bytes(size))
            layouts = {obj: ((0x900000, 0x900010, 8), ((0x900000, 0x900008),))}
            with (patch("native_bss.paths", files), patch("native_bss.Retail", return_value=image),
                  patch("native_bss.leading_layouts", return_value=layouts)):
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
            for name in ("wpaudio", "vqalib"):
                (root / name).mkdir()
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
            layouts = {work[0]: ((0x900000, 0x900010, 8), ((0x900004, 0x90000C),))}
            with (patch("native_bss.paths", files), patch("native_bss.Retail", return_value=image),
                  patch("native_bss.leading_layouts", return_value=layouts)):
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
            files = SimpleNamespace(ROOT=root, RETAIL=obj, TOTALS=obj)
            symbols = [(".data", va, size, name, "bss", obj.name) for name, (va, size) in BINDINGS.items()]
            image = SimpleNamespace(by_name={".data": (0x8FFF00, 0x1000, 0, 0x108)},
                                    fill=lambda _, size: bytes(size))
            layouts = {obj: ((0x900000, 0x900008, 8), ())}
            with (patch("native_bss.paths", files), patch("native_bss.Retail", return_value=image),
                  patch("native_bss.leading_layouts", return_value=layouts)):
                result, = stage([obj], root, root / "out", {"symbols": symbols})
                self.assertEqual(result.read_bytes(), reorder(obj.read_bytes(), BINDINGS))
                conflict = (".data", 0x900003, 1, "value", "global", "other.obj")
                self.assertEqual(stage([obj], root, root / "out", {"symbols": symbols + [conflict]}), [obj])
                image.fill = lambda _, size: b"\x01" * size
                self.assertEqual(stage([obj], root, root / "out", {"symbols": symbols}), [obj])
                image.fill = lambda _, size: bytes(size)
                layouts.clear()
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

    def test_leaves_sections_referenced_through_the_section_symbol_untouched(self):
        raw = bytearray(fixture())
        reloc, = struct.unpack_from("<I", raw, 20 + 40 + 24)
        struct.pack_into("<I", raw, reloc + 4, 0)  # the .bss section symbol
        self.assertEqual(reorder(bytes(raw), BINDINGS), bytes(raw))

    def test_tab_and_tactical_stage_independently_at_compiled_size(self):
        for name in ("tab.obj", "tactical.obj"):
            with self.subTest(name=name), TemporaryDirectory() as tmp:
                root = Path(tmp)
                obj = root / name
                obj.write_bytes(fixture())
                files = SimpleNamespace(ROOT=root, RETAIL=obj, TOTALS=obj)
                image = SimpleNamespace(by_name={".data": (0x8FFF00, 0x1000, 0, 0x100)})
                symbols = [(".data", va, width, symbol, "bss", name)
                           for symbol, (va, width) in BINDINGS.items()]
                with patch("native_bss.paths", files), patch("native_bss.Retail", return_value=image):
                    path, = stage([obj], root, root / "out", {"symbols": symbols})
                self.assertNotEqual(path, obj)
                self.assertEqual(path.read_bytes(), reorder(fixture(), BINDINGS))

    def test_batch_reads_latest_image_and_writes_only_final_link_inputs(self):
        from object_batch import materialize, stage_object

        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            out = root / "out"
            first = out / "ordered-comdats/src/tab.obj"
            other = out / "ordered-comdats/src/other.obj"
            original = root / "src/tab.obj"
            original.parent.mkdir()
            original.write_bytes(fixture())
            files = SimpleNamespace(RETAIL=original, TOTALS=original)
            image = SimpleNamespace(by_name={".data": (0x8FFF00, 0x1000, 0, 0x100)})
            symbols = [(".data", va, width, symbol, "bss", first.name)
                       for symbol, (va, width) in BINDINGS.items()]
            pending = {}
            updated = fixture(target="_second")
            stage_object(first, updated, pending)
            stage_object(other, fixture(), pending)
            with patch("native_bss.paths", files), patch("native_bss.Retail", return_value=image):
                result = stage([first, other], original.parent, out, {"symbols": symbols}, pending=pending)
            self.assertFalse(out.exists())
            self.assertEqual(result, [out / "retail-bss/tab.obj", other])
            materialize(result, pending)
            self.assertFalse(first.exists())
            self.assertEqual(result[0].read_bytes(), reorder(updated, BINDINGS))
            self.assertEqual(other.read_bytes(), fixture())
            self.assertEqual(original.read_bytes(), fixture())

    def test_rejects_size_changes_even_with_a_verified_extent(self):
        from native_bss import ordinary_block

        image = SimpleNamespace(by_name={".data": (0x8FFF00, 0x1000, 0, 0x100)})
        compact = {"_wide": (0, 8), "_word": (8, 4)}
        padded = {"_word": (0, 4), "_wide": (8, 8)}
        for before, after, size, target in ((compact, padded, 12, 16), (padded, compact, 16, 12)):
            raw = self.group_fixture(before, size)
            entries = [(0x900000 + offset, width, name) for name, (offset, width) in after.items()]
            extent = (0x900000, 0x900000 + target, size)
            args = (extent, (), False, image, [], [])
            self.assertIsNotNone(ordinary_block(raw, entries, "other.obj", *args))
            for owner in ("tab.obj", "tactical.obj"):
                with self.subTest(owner=owner, size=size):
                    self.assertIsNone(ordinary_block(raw, entries, owner, *args))


if __name__ == "__main__":
    unittest.main()
