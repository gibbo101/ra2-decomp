# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32
from native_rtti import descriptors, verified_order


class NativeRTTITests(unittest.TestCase):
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
