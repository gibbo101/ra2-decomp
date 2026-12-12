# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import ObjectWriter
from native_rules_data import section_by_name, section_symbols
from native_techno_data import BASE, MEMBERS, order
from place_reconstructed import Object


PATTERNS = bytes(range(44))
FLAG = b"\x01"
EXPECTED = FLAG + bytes(3) + PATTERNS


def fixture(alignment=0xC0300040, extra=False):
    writer = ObjectWriter()
    writer.sections.append((".data", 0xC0300040, PATTERNS + FLAG, [], False, []))
    writer.sections.append((".data", alignment | 0x1000, b"test\0", ["??_C@test"], True, []))
    obj = Object(writer.build())
    for name, (offset, storage) in MEMBERS.items():
        obj.add_symbol(name, offset, 1, 0, storage)
    if extra:
        obj.add_symbol("_alias", 0, 1, 0, 3)
    return obj.build()


class NativeTechnoDataTests(unittest.TestCase):
    def test_offsets_and_following_section(self):
        changed = order(fixture(), lambda a, n: {(BASE, 48): EXPECTED}[a, n])
        obj = Object(changed)
        section = section_by_name(obj, ".data")
        self.assertEqual(section.data, EXPECTED)
        self.assertEqual(obj.coff.sections[1].data, b"test\0")
        self.assertEqual({s.name: s.value for s in section_symbols(obj, section).values()},
                         {name: (0 if name.startswith("?ActionLines@") else offset + 4)
                          for name, (offset, _) in MEMBERS.items()})
        self.assertEqual(order(changed, lambda a, n: EXPECTED), changed)

    def test_different_image_or_layout_keeps_original(self):
        raw = fixture()
        self.assertEqual(order(raw, lambda a, n: bytes(n)), raw)
        for other in (fixture(alignment=0xC0100040), fixture(extra=True)):
            self.assertEqual(order(other, lambda a, n: EXPECTED), other)
