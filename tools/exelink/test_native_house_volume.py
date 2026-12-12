# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import CLASS_EXTERNAL, ObjectWriter, REL_DIR32
from native_readonly_literals import HOUSE_SCALE, SHARED, VOLUME_SCALE, share
from place_reconstructed import Object


class HouseVolumeTests(unittest.TestCase):
    def setUp(self):
        source, alias, owner, scale, address, caller, function, uses, _ = SHARED[1]
        self.starts = {function: uses[0] - 2}
        self.volume = struct.pack("<f", 0.01)
        self.geometry = struct.pack("<dd", 60, 0.017453292519943295)
        self.retail = {address: self.volume, 0x007E9B50: self.geometry}
        self.objects = {}
        for name, label, prefix in ((source, alias, self.geometry), (owner, scale, b"")):
            writer = ObjectWriter()
            writer.sections.append((".rdata", 0x40400040, prefix + self.volume, [], False, []))
            obj = Object(writer.build())
            obj.add_symbol(label, len(prefix), 1, 0, CLASS_EXTERNAL)
            self.objects[name] = Object(obj.build())

        writer = ObjectWriter()
        data = bytearray(uses[-1] - uses[0] + 8)
        relocs = []
        for use in uses:
            offset = use - self.starts[function]
            data[offset - 2:offset] = b"\xd8\x0d"
            data[offset + 4:offset + 6] = b"\xd9\x5c"
            relocs.append((offset, alias, REL_DIR32))
            self.retail[use - 2] = b"\xd8\x0d" + struct.pack("<I", address) + b"\xd9\x5c"
        writer.add_code_comdat([function], len(data), fill=data, relocs=relocs)
        self.objects[caller] = Object(writer.build())

    def move(self, keep=True):
        return share(self.objects, SHARED[1], self.starts, lambda a, n: self.retail[a][:n],
                     keep_volume=keep)

    def test_separate_volume_preserves_compiled_data_and_flags(self):
        before = self.objects["globals.obj"].coff.sections[0]
        self.assertTrue(self.move())
        donor = Object(self.objects["globals.obj"].build())
        house = Object(self.objects["house.obj"].build())
        self.assertEqual(donor.externals[VOLUME_SCALE].section, 0)
        self.assertEqual(house.externals[HOUSE_SCALE].section, 1)
        self.assertEqual(house.externals[VOLUME_SCALE].section, 2)
        self.assertEqual(house.data, [self.volume, self.volume])
        self.assertEqual(donor.data, [self.geometry])
        self.assertEqual(donor.data[0] + house.data[1], before.data)
        self.assertEqual(house.coff.sections[1].flags, before.flags)
        for obj in (donor, house):
            for section in obj.coff.sections:
                aux = obj.records[obj.section_definition(section).index + 1]
                self.assertEqual(struct.unpack_from("<I", aux)[0], len(section.data))

    def test_full_pooling_still_uses_one_definition(self):
        self.assertTrue(self.move(False))
        house = Object(self.objects["house.obj"].build())
        self.assertEqual(house.data, [self.volume])
        self.assertEqual(house.externals[VOLUME_SCALE].section, house.externals[HOUSE_SCALE].section)

    def test_requires_geometry_and_both_volume_references(self):
        self.retail[0x007E9B50] = bytes(16)
        self.assertFalse(self.move())
        self.retail[0x007E9B50] = self.geometry
        self.retail[SHARED[1][7][1] - 2] = bytes(8)
        self.assertFalse(self.move())
        self.assertEqual(self.objects["globals.obj"].data, [self.geometry + self.volume])
