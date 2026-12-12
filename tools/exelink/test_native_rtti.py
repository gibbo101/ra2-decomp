# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32
from native_rtti import descriptors, verified_order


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
