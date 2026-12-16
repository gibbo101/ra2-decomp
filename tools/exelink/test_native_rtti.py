# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32
from native_rtti import READONLY_RUNS, descriptors, readonly_order, verified_order


class SelectionRTTITests(unittest.TestCase):
    def test_wdt_selection_animation_cursor_precedes_territory_cursor(self):
        from native_rtti import COMPILED_ENDS, RUNS

        start, end = RUNS["wdtsel.obj"]
        names = [
            ".?AV?$VectorCursor@PAVMSAnim@@V?$DynamicVectorClass@PAVMSAnim@@@@@@",
            ".?AV?$VectorCursor@V?$rc_ptr@VTerritory@WorldDominationTour@@@@"
            "V?$DynamicVectorClass@V?$rc_ptr@VTerritory@WorldDominationTour@@@@@@@@",
        ]
        retail = bytearray()
        writer = ObjectWriter()
        for name in names:
            retail.extend(bytes(-len(retail) % 8))
            retail.extend(bytes.fromhex("94957f00") + bytes(4) + name.encode() + b"\0")
        for name in reversed(names):
            writer.sections.append((".data", 0xC0400040, bytes(8) + name.encode() + b"\0",
                                    ["??_R0" + name[1:] + "@8"], True,
                                    [(0, "??_7type_info@@6B@", REL_DIR32)]))
        raw = writer.build()
        obj = CoffObject(raw)
        found = descriptors(raw, obj)
        args = (raw, obj, found, {}, start, end, lambda va, n: retail[va - start:va - start + n])
        self.assertEqual(start + len(retail), end)
        self.assertEqual(verified_order(*args), [])
        ends = COMPILED_ENDS["wdtsel.obj"]
        self.assertEqual(verified_order(*args, compiled_ends=ends), [2, 1])
        retail[76] = 1
        self.assertEqual(verified_order(*args, compiled_ends=ends), [])


class NativeRTTITests(unittest.TestCase):
    def test_building_descriptors_keep_the_following_underscore(self):
        from tempfile import TemporaryDirectory
        import native_rtti

        start, end = native_rtti.RUNS["building.obj"]
        retail = bytearray()
        sections = []
        for name in (".?AV?$VectorClass@PAVInfantryClass@@@@", ".?AV?$DynamicVectorClass@PAVInfantryClass@@@@",
                     ".?AVBuildingClass@@"):
            retail.extend(bytes(-len(retail) % 8))
            data = bytes(8) + name.encode() + b"\0"
            retail.extend(bytes.fromhex("94957f00") + data[4:])
            sections.append((".data", 0xC0401040, data, ["??_R0" + name[1:] + "@8"], True,
                             [(0, "??_7type_info@@6B@", REL_DIR32)]))
        self.assertEqual(start + len(retail), end)
        retail.extend(b"_\0\0\0")
        with TemporaryDirectory() as folder, patch.object(native_rtti, "Retail") as image:
            root = Path(folder)
            src = root / "building.obj"
            image.return_value.fill.side_effect = lambda va, n: retail[va - start:va - start + n]

            def ordered(order, following=b"_\0"):
                writer = ObjectWriter()
                writer.sections.extend(sections[i] for i in order)
                writer.sections.append((".data", 0xC0301040, following, ["_underscore"], True))
                src.write_bytes(writer.build())
                with patch.object(native_rtti.paths, "RETAIL", src):
                    result, = native_rtti.stage([src], root)
                return result

            self.assertEqual(ordered((0, 1, 2)), src)
            self.assertEqual(ordered((1, 0, 2)), src)
            self.assertEqual(ordered((2, 0, 1), b"x\0"), src)
            result = ordered((2, 0, 1))
            self.assertNotEqual(result, src)
            self.assertEqual([s.data for s in CoffObject(result.read_bytes()).sections if s.relocs],
                             [row[2] for row in sections])

    def test_waypoint_path_follows_the_two_vectors(self):
        from native_rtti import COMPILED_ENDS, RUNS

        start, end = RUNS["waypoint.obj"]
        self.assertEqual((start, end), (0x847F48, 0x847FD0))
        pointer = bytes.fromhex("34128000")
        names = [".?AV?$VectorClass@VWaypointClass@@@@",
                 ".?AV?$DynamicVectorClass@VWaypointClass@@@@",
                 ".?AVWaypointPathClass@@"]
        retail = bytearray()
        for name in names:
            retail.extend(bytes(-len(retail) % 8))
            retail.extend(pointer + bytes(4) + name.encode() + b"\0")
        self.assertEqual(start + len(retail), end)
        read = lambda va, size: retail[va - start:va - start + size]
        writer = ObjectWriter()
        for name in (names[2], names[0], names[1]):
            writer.sections.append((".data", 0xC0400040, bytes(8) + name.encode() + b"\0",
                                    ["??_R0" + name[1:] + "@8"], True,
                                    [(0, "??_7type_info@@6B@", REL_DIR32)]))
        raw = writer.build()
        obj = CoffObject(raw)
        args = (raw, obj, descriptors(raw, obj), {}, start, end, read)
        self.assertEqual(verified_order(*args), [])
        ends = COMPILED_ENDS["waypoint.obj"]
        self.assertEqual(verified_order(*args, compiled_ends=ends), [2, 3, 1])
        retail[45] = 1
        self.assertEqual(verified_order(*args, compiled_ends=ends), [])

    def test_mpcoop_prefix_and_score_vectors_are_independent(self):
        from tempfile import TemporaryDirectory
        import native_rtti

        names = [".?AVMPCooperative@@", ".?AV?$VectorClass@PAVCoopCampaignClass@@@@",
                 ".?AV?$DynamicVectorClass@PAVCoopCampaignClass@@@@",
                 ".?AV?$VectorClass@PAUNodeNameType@@@@", ".?AV?$DynamicVectorClass@PAUNodeNameType@@@@",
                 ".?AV?$VectorClass@PAUMPlayerScoreType@@@@", ".?AV?$DynamicVectorClass@PAUMPlayerScoreType@@@@"]
        start = 0x82DB18
        retail = bytearray()
        sections = []
        for i, name in enumerate(names):
            if i == 5:
                self.assertEqual(start + len(retail), 0x82DC15)
                retail.extend(bytes(0x82DF68 - start - len(retail)))
            retail.extend(bytes(-len(retail) % 8))
            body = bytes(8) + name.encode() + b"\0"
            retail.extend(bytes.fromhex("34128000") + body[4:])
            sections.append((".data", 0xC0400040, body, ["??_R0" + name[1:] + "@8"], True,
                             [(0, "??_7type_info@@6B@", REL_DIR32)]))
        self.assertEqual(start + len(retail), 0x82DFD9)
        retail.extend(bytes(3))
        writer = ObjectWriter()
        strings = b"C" * (0x82DF68 - 0x82DC18 - 1) + b"\0"
        retail[0x82DC18 - start:0x82DF68 - start] = strings
        writer.sections.extend(sections[i] for i in (1, 2, 3, 4, 0))
        writer.sections.append((".data", 0xC0300040, strings, [], False))
        writer.sections.extend(sections[i] for i in (6, 5))
        writer.sections.append((".data", 0xC0300040, b"tail", [], False))
        with TemporaryDirectory() as folder, patch.object(native_rtti, "Retail") as image:
            root = Path(folder)
            src = root / "mpcoop.obj"
            src.write_bytes(writer.build())
            image.return_value.fill.side_effect = lambda va, n: retail[va - start:va - start + n]

            def ordered():
                with patch.object(native_rtti.paths, "RETAIL", src):
                    result, = native_rtti.stage([src], root)
                return [s.data for s in CoffObject(result.read_bytes()).sections if s.relocs]

            self.assertEqual(ordered(), [row[2] for row in sections])
            retail[0x82DC18 - start] ^= 1
            self.assertEqual(ordered(), [sections[i][2] for i in (1, 2, 3, 4, 0, 5, 6)])
            retail[0x82DC18 - start] ^= 1
            retail[10] ^= 1
            self.assertEqual(ordered(), [sections[i][2] for i in (1, 2, 3, 4, 0, 5, 6)])

    def test_only_audited_input_extents_allow_moving_the_following_contribution(self):
        start = 0x800000
        short = b".?AVX@@\0"
        long = b".?AVExample@@\0"
        writer = ObjectWriter()
        for name, value in (("??_R0?AVExample@@@8", long), ("??_R0?AVX@@@8", short)):
            writer.sections.append((".data", 0xC0400040, bytes(8) + value, [name], True,
                                    [(0, "??_7type_info@@6B@", REL_DIR32)]))
        raw = writer.build()
        obj = CoffObject(raw)
        pointer = bytes.fromhex("34128000")
        retail = pointer + bytes(4) + short + pointer + bytes(4) + long
        read = lambda address, size: retail[address - start:address - start + size]
        args = (raw, obj, descriptors(raw, obj), {}, start, start + len(retail), read)
        self.assertEqual(verified_order(*args), [])
        self.assertEqual(verified_order(*args, compiled_ends=(start + 32,)), [])
        self.assertEqual(verified_order(*args, compiled_ends=(start + 40,)), [2, 1])

    def test_readonly_run_preserves_its_four_byte_boundary(self):
        owner = "multiplayer.obj"
        start = 0x807080
        first, second = "??_R3First@@8", "??_R3Second@@8"
        writer = ObjectWriter()
        for name, data in ((second, b"22222222"), (first, b"1111")):
            writer.sections.append((".rdata$r", 0x40301040, data, [name], True, []))
        raw = writer.build()
        obj = CoffObject(raw)
        retail = b"111122222222"
        end = start + len(retail)
        placement = {"symbols": [
            (".rdata", start, 4, first, "rtti", owner),
            (".rdata", start + 4, 8, second, "rtti", owner),
        ]}
        read = lambda va, size: retail[va - start:va - start + size]
        with patch.dict(READONLY_RUNS, {owner: (start, end, end, 4)}):
            self.assertEqual(readonly_order(raw, obj, placement, {}, read, owner), [2, 1])
            self.assertEqual(readonly_order(raw, obj, placement, {first: b""}, read, owner), [])

    def test_readonly_run_requires_same_owner_and_first_definition(self):
        start = 0x7FA4B0
        first, second = "??_R2File@@8", "??_R1File@@8"
        writer = ObjectWriter()
        writer.sections.append((".rdata$r", 0x40301040, b"12345678", [second], True, []))
        writer.sections.append((".rdata$r", 0x40301040, bytes(4), [first], True, [(0, second, REL_DIR32)]))
        raw = writer.build()
        obj = CoffObject(raw)
        retail = (start + 4).to_bytes(4, "little") + b"12345678" + bytes(4)
        read = lambda va, size: retail[va - start:va - start + size]
        placement = {"symbols": [
            (".rdata", start, 4, first, "rtti", "animtype.obj"),
            (".rdata", start + 4, 8, second, "rtti", "animtype.obj"),
        ]}
        owner = "animtype.obj"
        with patch.dict(READONLY_RUNS, {owner: (start, start + 12, start + 16, 8)}):
            self.assertEqual(readonly_order(raw, obj, placement, {}, read, owner), [2, 1])
            self.assertEqual(readonly_order(raw, obj, placement, {first: b""}, read, owner), [])
            placement["symbols"][1] = (".rdata", start + 4, 8, second, "rtti", "other.obj")
            self.assertEqual(readonly_order(raw, obj, placement, {}, read, owner), [])

    def test_house_readonly_records_require_the_complete_chain_and_matching_neighbor(self):
        owner = "house.obj"
        start, end, following, alignment = READONLY_RUNS[owner]
        first, second = "??_R4HouseClass@@6BIHouse@@@", "??_R3HouseClass@@8"
        writer = ObjectWriter()
        size = end - start - 20
        writer.sections.append((".rdata$r", 0x40301040, bytes(size), [second], True, []))
        writer.sections.append((".rdata$r", 0x40301040, bytes(20), [first], True, [(16, second, REL_DIR32)]))
        raw = writer.build()
        obj = CoffObject(raw)
        retail = bytearray(following - start)
        retail[16:20] = (start + 20).to_bytes(4, "little")
        read = lambda va, width: retail[va - start:va - start + width]
        placement = {"symbols": [
            (".rdata", start, 20, first, "rtti", owner),
            (".rdata", start + 20, size, second, "rtti", owner),
        ]}
        self.assertEqual(alignment, 8)
        self.assertEqual(readonly_order(raw, obj, placement, {}, read, owner), [2, 1])
        retail[16] ^= 4
        self.assertEqual(readonly_order(raw, obj, placement, {}, read, owner), [])
        retail[16] ^= 4
        retail[-1] = 1
        self.assertEqual(readonly_order(raw, obj, placement, {}, read, owner), [])
        retail[-1] = 0
        placement["symbols"].pop()
        self.assertEqual(readonly_order(raw, obj, placement, {}, read, owner), [])
