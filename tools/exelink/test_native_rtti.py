# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32
from native_rtti import (descriptors, readonly_order, readonly_runs, readonly_symbols,
                         verified_order, writable_orders)


def mapped_order(raw, obj, placement, earlier, read, owner):
    anchors, runs = readonly_runs(placement)
    if owner not in runs:
        return []
    (block, following), = runs[owner]
    return readonly_order(raw, obj, readonly_symbols(obj), earlier, read, anchors, block, following)


class SelectionRTTITests(unittest.TestCase):
    def test_wdt_selection_animation_cursor_precedes_territory_cursor(self):
        start, end = 0x848F78, 0x849056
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
        ends = (0x849054,)
        self.assertEqual(verified_order(*args, compiled_ends=ends), [2, 1])
        addresses = {"??_7type_info@@6B@": 0x7F9594, "??_R0" + names[0][1:] + "@8": start,
                     "??_R0" + names[1][1:] + "@8": start + 80}
        self.assertEqual(list(writable_orders(raw, obj, found, {}, addresses, args[-1])), [[2, 1]])
        retail[76] = 1
        self.assertEqual(verified_order(*args, compiled_ends=ends), [])


class WritableRunTests(unittest.TestCase):
    def setUp(self):
        self.addresses = {"??_7type_info@@6B@": 0x800000}
        self.image = bytearray()
        self.names = {}
        for key in ("A", "B", "C"):
            name = ".?AV" + key + "@@"
            symbol = "??_R0" + name[1:] + "@8"
            self.names[key] = symbol
            self.addresses[symbol] = 0x810000 + len(self.image)
            self.image.extend(bytes.fromhex("00008000") + bytes(4) + name.encode() + b"\0")

    def orders(self, emitted="CAB", earlier=None):
        writer = ObjectWriter()
        for key in emitted:
            if key == "-":
                writer.sections.append((".data", 0xC0300040, b"str\0", [], False))
                continue
            body = bytes(8) + b".?AV" + key.encode() + b"@@\0"
            writer.sections.append((".data", 0xC0400040, body, [self.names[key]], True,
                                    [(0, "??_7type_info@@6B@", REL_DIR32)]))
        raw = writer.build()
        obj = CoffObject(raw)

        def read(va, size):
            return self.image[va - 0x810000:va - 0x810000 + size]

        return list(writable_orders(raw, obj, descriptors(raw, obj), earlier or {}, self.addresses, read))

    def test_full_run_needs_unique_addresses_and_the_type_info_vtable(self):
        self.assertEqual(self.orders(), [[2, 3, 1]])
        self.assertEqual(self.orders("ABC"), [])
        for bad in (0x810000, 0x810018, 0x810040):
            self.addresses[self.names["B"]] = bad
            self.assertEqual(self.orders(), [])
        del self.addresses[self.names["B"]]
        self.assertEqual(self.orders(), [])
        self.addresses[self.names["B"]] = 0x810010
        self.addresses["??_7type_info@@6B@"] += 4
        self.assertEqual(self.orders(), [])

    def test_only_identical_earlier_definitions_can_be_skipped(self):
        self.assertEqual(self.orders("BCA", {self.names["C"]: bytes(8) + b".?AVC@@\0"}), [[3, 1]])
        self.assertEqual(self.orders("BCA", {self.names["C"]: b"different"}), [])
        self.assertEqual(self.orders("B-A"), [])
        self.assertEqual(self.orders("ABA"), [])

    def test_reject_unmapped_gaps_and_mismatched_descriptor_bytes(self):
        self.assertEqual(self.orders("CA"), [])
        self.image[-2] ^= 1
        self.assertEqual(self.orders(), [])


class NativeRTTITests(unittest.TestCase):
    def test_waypoint_path_follows_the_two_vectors(self):
        start, end = 0x847F48, 0x847FD0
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
        ends = (0x847FCC,)
        self.assertEqual(verified_order(*args, compiled_ends=ends), [2, 3, 1])
        retail[45] = 1
        self.assertEqual(verified_order(*args, compiled_ends=ends), [])

    def test_a_string_after_the_run_keeps_its_place_whatever_record_was_last(self):
        start = 0x800000
        names = {"??_R0?AVX@@@8": b".?AVX@@\0", "??_R0?AVExample@@@8": b".?AVExample@@\0"}
        writer = ObjectWriter()
        for name in reversed(list(names)):
            writer.sections.append((".data", 0xC0400040, bytes(8) + names[name], [name], True,
                                    [(0, "??_7type_info@@6B@", REL_DIR32)]))
        writer.sections.append((".data", 0xC0300040, b"one\0", [], False))
        raw = writer.build()
        obj = CoffObject(raw)
        pointer = bytes.fromhex("34128000")
        retail = b"".join(pointer + bytes(4) + value for value in names.values())
        addresses = {"??_7type_info@@6B@": 0x801234, "??_R0?AVX@@@8": start, "??_R0?AVExample@@@8": start + 16}
        read = lambda address, size: retail[address - start:address - start + size]
        self.assertEqual(list(writable_orders(raw, obj, descriptors(raw, obj), {}, addresses, read)), [[2, 1]])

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
        placement["symbols"].append((".rdata", end, 4, "next", "global", "other.obj"))
        self.assertEqual(mapped_order(raw, obj, placement, {}, read, owner), [2, 1])
        self.assertEqual(mapped_order(raw, obj, placement, {first: b""}, read, owner), [])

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
        placement["symbols"].append((".rdata", start + 16, 4, "next", "global", "other.obj"))
        self.assertEqual(mapped_order(raw, obj, placement, {}, read, owner), [2, 1])
        self.assertEqual(mapped_order(raw, obj, placement, {first: b""}, read, owner), [])
        placement["symbols"][1] = (".rdata", start + 4, 8, second, "rtti", "other.obj")
        self.assertEqual(mapped_order(raw, obj, placement, {}, read, owner), [])

    def test_house_readonly_records_require_the_complete_chain_and_matching_neighbor(self):
        owner = "house.obj"
        start, end, following = 0x802808, 0x802EB4, 0x802EB8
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
        placement["symbols"].append((".rdata", following, 4, "next", "global", "other.obj"))
        self.assertEqual(mapped_order(raw, obj, placement, {}, read, owner), [2, 1])
        retail[16] ^= 4
        self.assertEqual(mapped_order(raw, obj, placement, {}, read, owner), [])
        retail[16] ^= 4
        retail[-1] = 1
        self.assertEqual(mapped_order(raw, obj, placement, {}, read, owner), [])
        retail[-1] = 0
        placement["symbols"].append((".data", start + 0x1000, 4, second, "global", "other.obj"))
        self.assertEqual(mapped_order(raw, obj, placement, {}, read, owner), [])
        placement["symbols"].pop()
        placement["symbols"].pop()
        self.assertEqual(mapped_order(raw, obj, placement, {}, read, owner), [])
