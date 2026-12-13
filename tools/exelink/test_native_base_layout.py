# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import CLASS_STATIC, ObjectWriter, REL_DIR32
from native_base_layout import BITS, DIRECTION, INI_NAME, LITERAL, VISIBLE, building, has_name
from native_rules_data import section_by_name, section_symbols
from place_reconstructed import Object


def sample(addend=16, after=b"_\0"):
    mask = struct.pack("<4I", 1, 2, 4, 8)
    flags = struct.pack("<2I", 28, 1)
    other = bytes(range(48))
    image = bytearray(mask + flags + other + b"Structures\0" + bytes(5))
    writer = ObjectWriter()
    writer.sections.append((".data", 0xC0400040, flags + mask + other, [DIRECTION, VISIBLE, BITS], False))
    types = [b".?AV?$VectorClass@PAVInfantryClass@@@@", b".?AV?$DynamicVectorClass@PAVInfantryClass@@@@",
             b".?AVBuildingClass@@"]
    for name in types:
        image.extend(bytes(-len(image) % 8))
        image.extend(struct.pack("<II", 0x007F9594, 0) + name + b"\0")
    image += b"_\0\0\0"
    for name in types[-1:] + types[:2]:
        writer.sections.append((".data", 0xC0401040, bytes(8) + name + b"\0",
                                ["??_R0" + name[1:].decode() + "@8"], True, [(0, "??_7type_info@@6B@", REL_DIR32)]))
    writer.sections.append((".data", 0xC0301040, after, ["_underscore"], True))
    refs = [(4*i, name, REL_DIR32) for i, name in enumerate([DIRECTION, VISIBLE, VISIBLE, BITS, BITS])]
    writer.add_code_comdat(["_reader"], 20, fill=bytes(16) + struct.pack("<I", addend), relocs=refs)
    obj = Object(writer.build())
    for i, name in enumerate((DIRECTION, VISIBLE, BITS)):
        rec = obj.records[obj.externals[name].index]
        struct.pack_into("<I", rec, 8, 4*i)
        struct.pack_into("<H", rec, 14, 0)
        rec[16] = CLASS_STATIC
    return obj.build(), lambda va, n: bytes(image[va-0x818CA0:va-0x818CA0+n])


class BaseLayoutTests(unittest.TestCase):
    def test_pointer_must_relocate_to_the_base_literal(self):
        writer = ObjectWriter()
        writer.sections.extend([
            (".rdata", 0x40400040, bytes(20), [INI_NAME], False, [(16, LITERAL, REL_DIR32)]),
            (".data", 0xC0301040, b"Base\0", [LITERAL], True)])
        obj = Object(writer.build())
        struct.pack_into("<I", obj.records[obj.externals[INI_NAME].index], 8, 16)
        image = {0x7E3868: bytes(16), 0x7E3878: struct.pack("<I", 0x8188B0), 0x8188B0: b"Base" + bytes(4)}
        self.assertTrue(has_name(obj.build(), lambda a, n: image[a][:n]))
        image[0x7E3878] = struct.pack("<I", 0x8188B8)
        self.assertFalse(has_name(obj.build(), lambda a, n: image[a][:n]))

    def test_laser_fence_bounds_survive_descriptor_reordering(self):
        raw, read = sample()
        result = Object(building(raw, read))
        section = section_by_name(result, ".data")
        self.assertEqual(section.data, read(0x818CA0, 72))
        self.assertEqual({s.name: s.value for s in section_symbols(result, section).values()},
                         {BITS: 0, DIRECTION: 16, VISIBLE: 20})
        self.assertEqual([s.data[8:-1] for s in result.coff.sections if s.data[8:10] == b".?"],
                         [b".?AV?$VectorClass@PAVInfantryClass@@@@", b".?AV?$DynamicVectorClass@PAVInfantryClass@@@@",
                          b".?AVBuildingClass@@"])
        code = next(s for s in result.coff.sections if s.is_code)
        self.assertEqual(code.data[16:], struct.pack("<I", 16))
        self.assertEqual(result.coff.by_index[code.relocs[-1].symbol].name, BITS)

    def test_crossing_the_array_or_changing_the_neighbor_rejects_the_run(self):
        for args in ({"addend": 20}, {"after": b"new\0"}):
            with self.subTest(args=args), self.assertRaises(ValueError):
                building(*sample(**args))
