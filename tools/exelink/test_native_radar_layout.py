# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import ObjectWriter, REL_DIR32
from native_radar_layout import DIALOG, FIRE, GAS, NAMES, ROAD, SMOKE, UPDATE, mapgen, particle, radar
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
    names = [f"_Diplomacy{suffix}IDs" for suffix in ("Name", "Kills", "Alliance", "Chat")]
    table = bytes(range(128))
    writer.sections.append((".data", 0xC0300040, bytes(8) + table[:32], buttons + [NAMES], False,
                            [(0, "_brief", REL_DIR32), (4, "_options", REL_DIR32)]))
    writer.sections.append((".rdata", 0x40400040, bytes(16) + table[32:], names[1:], False))
    code = bytearray(624)
    struct.pack_into("<I", code, 0x25A, addend)
    sites = [0x45, 0x25A] + ([0] if extra else [])
    writer.add_code_comdat([DIALOG], len(code), fill=code, relocs=[(i, NAMES, REL_DIR32) for i in sites])
    writer.add_code_comdat([UPDATE], 32, fill=bytes(32), relocs=[(2, NAMES, REL_DIR32)])
    values = {0x8391FC: table, 0x657DF5: struct.pack("<I", 0x8391FC),
              0x65800A: struct.pack("<I", 0x839200), 0x658352: struct.pack("<I", 0x8391FC)}
    obj = positions(writer, dict(zip(buttons + names, (0, 4, 8, 16, 48, 80))))
    return obj, {DIALOG: 0x657DB0, UPDATE: 0x658350}, lambda va, n: values[va][:n]


def generator(existing, stale=False):
    writer = ObjectWriter()
    data = bytes(range(176)) * 2
    labels = {"_ISO_TILE_SIZE": 0, "_ONE_RAD": 8,
              "?DAT_007ED720@@3NB": 16, "?DAT_007ED728@@3NB": 24, "?DAT_007ED730@@3NB": 32,
              "_?lo@?1??Build_Neighbor_Region_Mask@": 56, "_?hi@?1??Build_Neighbor_Region_Mask@": 64,
              "_?_random_weight@?1??Get_Angle_Score@MapGeneratorClass@": 224,
              "_?_angle_weight@?1??Get_Angle_Score@MapGeneratorClass@": 232,
              "_?_angle_weight@?1??Get_Angle_Score@": 40, "_?_length_weight@?1??Get_Angle_Score@": 48,
              "_?_height_max@": 160, "_?scale@": 188, "_?_random_range@": 192, "_?_step_weight@": 196,
              "?DAT_007ED740@@3NB": 200, "?DAT_007ED748@@3NB": 208,
              "?DAT_007ED750@@3NB": 216, "_tail": 240}
    labels.update({f"slot{i}": i for i in range(248, 329, 8)})
    if existing:
        labels["_mapgen_region_angle_literal"] = 344
    writer.sections.append((".rdata", 0x40400040, data[:352 if existing else 344], list(labels), False))
    values = {0x7ED620: data[:16], 0x7ED6D8: data[56:72], 0x7ED790: data[224:240],
              0x7ED6B8: data[40:48], 0x7ED6B0: data[48:56],
              0x7ED688: data[160:188], 0x7ED764: data[188:200],
              0x7ED720: data[16:40], 0x7ED7C0: data[248:264], 0x7ED7F0: data[288:304],
              0x7ED800: data[304:320], 0x7ED818: data[320:328], 0x7ED844: data[328:344],
              0x7ED740: data[200:224], 0x7ED6A8: data[344:], 0x7ED778: struct.pack("<d", 0.7)}
    starts = {}
    literals = {name: values[va] for _, _, va, name, _ in MAPGEN_LITERALS}
    sites = [entry[:4] for entry in MAPGEN_LITERALS]
    values[0x7ED838] = values[0x7ED778]
    sites.append((ROAD, 0x005A8FFD, 0x7ED838, VEGETATION[1][0]))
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
    def test_particle_scales_require_three_distinct_retail_operands(self):
        particles, systems = ObjectWriter(), ObjectWriter()
        geometry = struct.pack("<dd", 60.0, 0.017453292519943295)
        head = geometry + struct.pack("<i", 50)
        tail = struct.pack("<ddf4x", 0.02, 2.5, 0.35) + geometry + struct.pack("<i", 12)
        divisor = "?ParticleFireDivisor@@3HB"
        scales = {"?ParticleFireStep@@3NB": 0, "?ParticleGasLevelScale@@3NB": 8, "_SmokeSpeedDecay": 16}
        particles.sections.append((".rdata", 0x40400040, head, [divisor], False))
        systems.sections.append((".rdata", 0x40400040, tail, list(scales), False))
        retail = {0x7EF900: head, 0x7EFB40: tail}
        starts = {FIRE: 0x62CB59, GAS: 0x62D4D6, SMOKE: 0x62F1CA}
        for (fn, va), (name, offset) in zip(starts.items(), scales.items()):
            writer = systems if fn == SMOKE else particles
            writer.add_code_comdat([fn], 8, fill=bytes(8), relocs=[(2, name, REL_DIR32)])
            retail[va] = struct.pack("<2xI2x", 0x7EFB40 + offset)
        args = (positions(particles, {divisor: 16}), positions(systems, scales), starts,
                lambda va, size: retail[va][:size])
        particle(*args)
        for va, data in list(retail.items()):
            retail[va] = bytes(len(data))
            with self.assertRaises(ValueError):
                particle(*args)
            retail[va] = data

    def test_writable_names_follow_button_pointers(self):
        obj, starts, read = controls()
        before = obj.build()
        radar(obj, starts, read)
        self.assertEqual(obj.build(), before)
        with self.assertRaises(ValueError):
            radar(obj, starts, lambda va, n: bytes(n) if va == 0x8391FC else read(va, n))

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
            self.assertEqual(data[320:344], values[0x7ED720])
            self.assertEqual(data[352:], values[0x7ED740])
            self.assertEqual(changed.externals["?DAT_007ED720@@3NB"].value, 320)
            self.assertEqual(changed.externals["?DAT_007ED740@@3NB"].value, 352)
            for key, pos in ((248, 224), (256, 232), (288, 272), (296, 280), (304, 32), (320, 312), (328, 48)):
                self.assertEqual(changed.externals[f"slot{key}"].value, pos)
                self.assertEqual(data[pos:pos + 8], obj.coff.sections[0].data[key:key + 8])
            self.assertEqual(data[168:196], values[0x7ED688])
            self.assertEqual(data[196:200], bytes(4))
            self.assertEqual(data[200:224], values[0x7ED6A8] + values[0x7ED6B0] + values[0x7ED6B8])
            self.assertEqual(data[344:352], values[0x7ED838])
            angle = [s.value for s in changed.coff.symbols if s.name == "_mapgen_region_angle_literal"]
            self.assertEqual(angle, [200])
            self.assertEqual(changed.externals["_?_angle_weight@?1??Get_Angle_Score@"].value, 216)
            self.assertEqual(data[:12], values[0x7ED764])
            self.assertEqual(data[240:248], values[0x7ED778])
            self.assertEqual(data[64:80], values[0x7ED620])
            self.assertEqual(data[248:264], values[0x7ED6D8])
            self.assertEqual(data[16:32], values[0x7ED790])
            self.assertEqual(changed.externals["_ISO_TILE_SIZE"].value, 64)
            self.assertEqual(changed.externals["_?hi@?1??Build_Neighbor_Region_Mask@"].value, 256)
            self.assertEqual(changed.externals["_tail"].value, 264)
            self.assertEqual(sum(len(s.data) for s in changed.coff.sections if s.name == ".rdata"),
                             sum(len(s.data) for s in obj.coff.sections if s.name == ".rdata") + 24)
            road = changed.coff.sections[changed.externals[ROAD].section - 1]
            target = changed.coff.by_index[road.relocs[0].symbol]
            self.assertEqual((target.section, target.value), (1, 344))
            literal = changed.externals[VEGETATION[1][0]]
            self.assertEqual(literal.index == target.index, not existing)
            for fn, _ in VEGETATION_USERS:
                user = changed.coff.sections[changed.externals[fn].section - 1]
                self.assertEqual(user.relocs[0].symbol, literal.index)

    def test_rejects_changed_dirt_road_operand(self):
        obj, starts, values = generator(True)
        values[0x005A8FFB] = bytes(8)
        with self.assertRaisesRegex(ValueError, "road or vegetation"):
            mapgen(obj, starts, lambda va, n: values[va][:n])

    def test_extra_road_weight_reader_blocks_both_layouts(self):
        for existing in (True, False):
            obj, starts, values = generator(existing)
            index = obj.externals[VEGETATION[1][0]].index
            obj.relocations[-1].append((0, index, REL_DIR32))
            with self.assertRaisesRegex(ValueError, "road or vegetation"):
                mapgen(obj, starts, lambda va, n: values[va][:n])

    def test_rejects_unverified_double_pairs(self):
        for target in (0x7ED620, 0x7ED6D8, 0x7ED790):
            obj, starts, values = generator(False)
            values[target] = bytes(16)
            with self.assertRaisesRegex(ValueError, "unexpected MapGen double pair"):
                mapgen(obj, starts, lambda va, n: values[va][:n])

    def test_rejects_unverified_land_and_score_runs(self):
        for address in (0x7ED720, 0x7ED740, 0x7ED7C0, 0x7ED7F0, 0x7ED800, 0x7ED818, 0x7ED844):
            obj, starts, values = generator(False)
            values[address] = bytes(24)
            with self.assertRaisesRegex(ValueError, "unexpected MapGen"):
                mapgen(obj, starts, lambda va, n: values[va][:n])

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
