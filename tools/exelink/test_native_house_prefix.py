# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32
from native_rtti import descriptors, verified_order, writable_orders


class HouseDescriptorTests(unittest.TestCase):
    def test_house_requires_the_complete_descriptor_run(self):
        start, end = 0x824418, 0x824714
        names = [
            ".?AV?$VectorClass@PAUBuildChoiceClass@HouseClass@@@@",
            ".?AV?$DynamicVectorClass@PAUBuildChoiceClass@HouseClass@@@@",
            ".?AUIConnectionPointContainer@@",
            ".?AUIPublicHouse@@",
            ".?AUIHouse@@",
            ".?AVHouseClass@@",
            ".?AV?$VectorClass@UScoutStruct@@@@",
            ".?AV?$DynamicVectorClass@UScoutStruct@@@@",
            ".?AV?$VectorClass@UAngerStruct@@@@",
            ".?AV?$DynamicVectorClass@UAngerStruct@@@@",
            ".?AV?$VectorClass@PAUStartingTechnoStruct@HouseClass@@@@",
            ".?AV?$DynamicVectorClass@PAUStartingTechnoStruct@HouseClass@@@@",
            ".?AV?$VectorClass@PBVTeamTypeClass@@@@",
            ".?AV?$DynamicVectorClass@PBVTeamTypeClass@@@@",
            ".?AV?$TypeList@PBVTeamTypeClass@@@@",
        ]
        retail = bytearray()
        addresses = {"??_7type_info@@6B@": 0x7F9594}
        for name in names:
            retail.extend(bytes(-len(retail) % 8))
            addresses["??_R0" + name[1:] + "@8"] = start + len(retail)
            retail.extend(bytes.fromhex("94957f00") + bytes(4) + name.encode() + b"\0")
        self.assertEqual(start + len(retail), end)
        read = lambda va, n: retail[va - start:va - start + n]
        # CodeView order, ending with DynamicVector, TypeList, Vector.
        indices = [0, 1, 10, 11, 8, 9, 6, 7, 2, 3, 4, 5, 13, 14, 12]
        for alignment in (8, 4):
            writer = ObjectWriter()
            for i in indices:
                flags = 0xC0300040 if i == 13 and alignment == 4 else 0xC0400040
                name = names[i]
                writer.sections.append((".data", flags, bytes(8) + name.encode() + b"\0",
                                        ["??_R0" + name[1:] + "@8"], True,
                                        [(0, "??_7type_info@@6B@", REL_DIR32)]))
            raw = writer.build()
            obj = CoffObject(raw)
            found = descriptors(raw, obj)
            self.assertEqual(verified_order(raw, obj, found, {}, start, end, read), [])

            def order(prior):
                return verified_order(raw, obj, found, prior, start, end, read, compiled_ends=(0x824717,))

            self.assertEqual(order({}), [indices.index(i) + 1 for i in range(15)])
            self.assertEqual(list(writable_orders(raw, obj, found, {}, addresses, read)),
                             [order({})] if alignment == 8 else [])
            for offset in (0, len(retail) - 2):
                retail[offset] ^= 1
                self.assertEqual(order({}), [])
                retail[offset] ^= 1
            prior = {"??_R0" + names[-1][1:] + "@8": bytes(8) + names[-1].encode() + b"\0"}
            self.assertEqual(order(prior), [])
