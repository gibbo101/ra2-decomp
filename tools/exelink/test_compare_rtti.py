# SPDX-License-Identifier: MIT
"""Compare native class records independently of their addresses."""
import struct
import unittest

import compare_rtti
from test_data_layout import pe


def records(base=0x400000, attributes=1, offset=8, descriptor=0x10C0):
    # Derived has two subobjects of the same type, with independent displacements.
    rdata = bytearray(0x120)
    struct.pack_into("<II", rdata, 0, base + 0x1020, base + 0x5000)
    struct.pack_into("<5I", rdata, 0x20, 0, 0, 0, base + 0x2000, base + 0x1040)
    struct.pack_into("<4I", rdata, 0x40, 0, attributes, 3, base + 0x1060)
    struct.pack_into("<3I", rdata, 0x60, base + 0x1080, base + 0x10A0, base + descriptor)
    struct.pack_into("<6I", rdata, 0x80, base + 0x2000, 2, 0, 0xFFFFFFFF, 0, 0)
    struct.pack_into("<6I", rdata, 0xA0, base + 0x2020, 0, 0, 0xFFFFFFFF, 0, 2)
    struct.pack_into("<6I", rdata, 0xC0, base + 0x2020, 0, offset, 0xFFFFFFFF, 0, 2)
    data = bytes(8) + b".?AVDerived@@\0".ljust(32, b"\0") + b".?AUShared@@\0"
    return compare_rtti.hierarchies(pe([(".rdata", 0x1000, bytes(rdata)), (".data", 0x2000, data)], base=base))


class HierarchyTests(unittest.TestCase):
    def test_relocation_is_ignored_but_repeated_base_offsets_are_not(self):
        self.assertEqual(list(compare_rtti.differences(records(), records(base=0x500000))), [])
        change, = compare_rtti.differences(records(), records(offset=12))
        self.assertIn("bases", change)
        self.assertNotIn("attributes", change)

    def test_attribute_change_is_separate_from_base_changes(self):
        change, = compare_rtti.differences(records(), records(attributes=5))
        self.assertIn("attributes 0x1 -> 0x5", change)
        self.assertNotIn("bases", change)

    def test_invalid_base_pointer_cannot_be_a_match(self):
        with self.assertRaisesRegex(ValueError, "unmapped RTTI"):
            records(descriptor=0x6000)
