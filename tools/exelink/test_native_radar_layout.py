# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import ObjectWriter, REL_DIR32
from native_radar_layout import DIALOG, NAMES, UPDATE, mapgen, radar
from native_readonly_literals import MAPGEN_LITERALS, VEGETATION, VEGETATION_USERS
from native_rules_data import section_by_name
from place_reconstructed import Object


def positions(writer, locations):
    obj = Object(writer.build())
    for name, offset in locations.items():
        struct.pack_into("<I", obj.records[obj.externals[name].index], 8, offset)
    return Object(obj.build())


def controls(addend=4, extra=False):
    writer = ObjectWriter()
    buttons = ["?BriefingButtonShapeName@@3PBDB", "?OptionsButtonShapeName@@3PBDB"]
    writer.sections.append((".data", 0xC0300040, bytes(8), buttons, False,
                            [(0, "_brief", REL_DIR32), (4, "_options", REL_DIR32)]))
    names = [f"_Diplomacy{suffix}IDs" for suffix in ("Name", "Kills", "Alliance", "Chat")]
    table = bytes(range(128))
    writer.sections.append((".rdata", 0x40400040, bytes(16) + table, names, False))
    code = bytearray(624)
    struct.pack_into("<I", code, 0x25A, addend)
    sites = [0x45, 0x25A] + ([0] if extra else [])
    writer.add_code_comdat([DIALOG], len(code), fill=code, relocs=[(i, NAMES, REL_DIR32) for i in sites])
    writer.add_code_comdat([UPDATE], 32, fill=bytes(32), relocs=[(2, NAMES, REL_DIR32)])
    values = {0x8391FC: table, 0x657DF5: struct.pack("<I", 0x8391FC),
              0x65800A: struct.pack("<I", 0x839200), 0x658352: struct.pack("<I", 0x8391FC)}
    obj = positions(writer, dict(zip(buttons + names, (0, 4, 16, 48, 80, 112))))
    return obj, {DIALOG: 0x657DB0, UPDATE: 0x658350}, lambda va, n: values[va][:n]


def generator(existing, stale=False):
    writer = ObjectWriter()
    data = bytes(range(180)) * 2
    labels = {"_?_angle_weight@?1??Get_Angle_Score@": 40, "_?_length_weight@?1??Get_Angle_Score@": 48,
              "_?_height_max@": 160, "_?scale@": 188, "_?_random_range@": 192, "_?_step_weight@": 196,
              "?DAT_007ED990@@3NB": 200, "?DAT_007ED740@@3NB": 208, "?DAT_007ED748@@3NB": 216,
              "?DAT_007ED750@@3NB": 224, "_tail": 232}
    if existing:
        labels["_mapgen_region_angle_literal"] = 352
    writer.sections.append((".rdata", 0x40400040, data[:360 if existing else 352], list(labels), False))
    values = {0x7ED6B8: data[40:48], 0x7ED6B0: data[48:56],
              0x7ED688: data[160:188], 0x7ED764: data[188:200], 0x7ED990: data[200:208],
              0x7ED740: data[208:232], 0x7ED6A8: data[352:], 0x7ED778: struct.pack("<d", 0.7)}
    starts = {}
    literals = {name: values[va] for _, _, va, name, _ in MAPGEN_LITERALS}
    sites = [entry[:4] for entry in MAPGEN_LITERALS]
    if existing:
        for (name, va), value in zip(VEGETATION, (25.0, 0.7, 84.0)):
            values[va] = literals[name] = struct.pack("<d", value)
        sites.extend((fn, va, VEGETATION[1][1], VEGETATION[1][0]) for fn, va in VEGETATION_USERS)
    for name, payload in literals.items():
        writer.sections.append((".rdata", 0x40401040, payload, [name], True, []))
    for fn, va, target, symbol in sites:
        starts[fn] = va - 2
        values[va - 2] = bytes(2) + struct.pack("<I", target) + bytes(2)
        writer.add_code_comdat([fn], 8, fill=bytes(8), relocs=[(2, symbol, REL_DIR32)])
    if stale:
        writer.add_code_comdat(["_other"], 4, fill=struct.pack("<I", 28),
                               relocs=[(0, "_?_height_max@", REL_DIR32)])
    obj = positions(writer, labels)
    for name in literals:
        struct.pack_into("<H", obj.records[obj.externals[name].index], 14, 0)
    return Object(obj.build()), starts, values


class RadarLayoutTests(unittest.TestCase):
    def test_move_only_names_and_preserve_relocations(self):
        obj, starts, read = controls()
        before = obj.build()
        radar(obj, starts, read)
        new = Object(obj.build())
        self.assertEqual(section_by_name(new, ".data").data, bytes(8) + bytes(range(32)))
        self.assertEqual(section_by_name(new, ".rdata").data, bytes(16) + bytes(range(32, 128)))
        self.assertEqual(new.relocations, Object(before).relocations)
        self.assertEqual(new.externals[NAMES].section, 1)
        self.assertEqual(new.externals[NAMES].value, 8)
        self.assertEqual(new.externals["_DiplomacyKillsIDs"].value, 16)

    def test_reject_different_index_or_unaccounted_reader(self):
        for fixture in (controls(0), controls(extra=True)):
            with self.assertRaises(ValueError):
                radar(*fixture)

    def test_mapgen_keeps_aligned_spread_and_distinct_literal_owners(self):
        for existing in (True, False):
            obj, starts, values = generator(existing)
            raw = mapgen(obj, starts, lambda va, n: values[va][:n])
            changed = Object(raw)
            data = section_by_name(changed, ".rdata").data
            self.assertEqual(data[40:64], values[0x7ED6A8] + values[0x7ED6B0] + values[0x7ED6B8])
            self.assertEqual(data[368:], values[0x7ED990])
            angle = [s.value for s in changed.coff.symbols if s.name == "_mapgen_region_angle_literal"]
            self.assertEqual(angle, [40])
            self.assertEqual(changed.externals["_?_angle_weight@?1??Get_Angle_Score@"].value, 56)
            self.assertEqual(changed.externals["?DAT_007ED990@@3NB"].value, 368)
            self.assertEqual(data[224:236], values[0x7ED764])
            self.assertEqual(data[240:248], values[0x7ED778])
            self.assertEqual(changed.externals["_tail"].value, 248)
            self.assertEqual(sum(len(s.data) for s in changed.coff.sections if s.name == ".rdata"),
                             sum(len(s.data) for s in obj.coff.sections if s.name == ".rdata") + 24)
            if existing:
                copy = changed.externals["_mapgen_vegetation_literal"]
                self.assertNotEqual(copy.section, changed.externals[VEGETATION[1][0]].section)
                for fn, _ in VEGETATION_USERS:
                    user = changed.coff.sections[changed.externals[fn].section - 1]
                    self.assertEqual(user.relocs[0].symbol, copy.index)

    def test_rejects_swapped_angle_and_length_inputs(self):
        obj, starts, values = generator(False)
        values[0x7ED6B0], values[0x7ED6B8] = values[0x7ED6B8], values[0x7ED6B0]
        with self.assertRaisesRegex(ValueError, "unexpected MapGen spread data"):
            mapgen(obj, starts, lambda va, n: values[va][:n])

    def test_cross_group_addend_rejects_mapgen(self):
        obj, starts, values = generator(False, stale=True)
        with self.assertRaisesRegex(ValueError, "crosses"):
            mapgen(obj, starts, lambda va, n: values[va][:n])

    def test_changed_river_operand_rejects_mapgen(self):
        obj, starts, values = generator(False)
        values[0x0059E373] = bytes(8)
        with self.assertRaises(ValueError):
            mapgen(obj, starts, lambda va, n: values[va][:n])

class ProgressHierarchyTests(unittest.TestCase):
    def fixture(self):
        flags = 0x40401040
        old = "??_R0?AVProgressNotifier@@@8"
        new = "??_R0?AVINoticeSource@@@8"
        base = "??_R1A@?0A@A@ProgressNotifier@@8"
        root = "??_R1A@?0A@A@ProgressScreenClass@@8"
        array = "??_R2ProgressScreenClass@@8"
        typeinfo = [(0, "??_7type_info@@6B@", REL_DIR32)]
        writer = ObjectWriter()
        writer.sections.extend((
            (".data", flags | 0x80000000, bytes(8) + b".?AVProgressNotifier@@\0", [old], True, typeinfo),
            (".rdata$r", flags, struct.pack("<IIIiII", 0, 0, 0, -1, 0, 0), [base], True, [(0, old, REL_DIR32)]),
            (".rdata$r", flags, bytes(9), [array], True, [(0, root, REL_DIR32), (4, base, REL_DIR32)]),
        ))
        obj = Object(writer.build())
        for name in (base, array):
            struct.pack_into("<H", obj.records[obj.externals[name].index], 14, 0)
        owner = ObjectWriter()
        owner.sections.append((".data", flags | 0x80000000, bytes(8) + b".?AVINoticeSource@@\0",
                               [new], True, typeinfo))
        image = {0x808160: struct.pack("<IIB", 0x808148, 0x808130, 0),
                 0x808148: struct.pack("<II", 0x836E90, 1),
                 0x808130: struct.pack("<IIIiII", 0x8177E8, 0, 0, -1, 0, 9),
                 0x8177EC: bytes(4) + b".?AVINoticeSource@@\0"}
        return obj.build(), owner.build(), image

    def test_private_zero_offset_base_shares_the_interface_descriptor(self):
        from native_radar_layout import screen_base
        from native_inheritance import rtti_record, targets
        source, donor, image = self.fixture()
        obj = Object(screen_base(source, donor, lambda va, width: image[va][:width]))
        interface = "??_R0?AVINoticeSource@@@8"
        base = "??_R1A@?0A@8INoticeSource@@8"
        record = rtti_record(obj, base)
        self.assertEqual(record.data, struct.pack("<IIIiII", 0, 0, 0, -1, 0, 9))
        self.assertEqual(targets(obj, record, (0,)), [interface])
        array = rtti_record(obj, "??_R2ProgressScreenClass@@8")
        self.assertEqual(targets(obj, array, (0, 4))[1], base)
        self.assertNotIn("??_R0?AVProgressNotifier@@@8", obj.externals)
        self.assertEqual(obj.coff.sections[obj.externals[interface].section - 1].data,
                         Object(donor).coff.sections[0].data)

    def test_rejects_another_base_or_access_mode(self):
        from native_radar_layout import screen_base
        for address, offset in ((0x808160, 4), (0x808130, 20), (0x8177EC, 9)):
            source, donor, image = self.fixture()
            data = bytearray(image[address])
            data[offset] ^= 1
            image[address] = bytes(data)
            with self.subTest(address=address), self.assertRaises(ValueError):
                screen_base(source, donor, lambda va, width: image[va][:width])

if __name__ == "__main__":
    unittest.main()
