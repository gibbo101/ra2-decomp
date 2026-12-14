# SPDX-License-Identifier: MIT
import unittest

from coffgen import CLASS_STATIC, ObjectWriter
from native_scalar_data import DISTANCE, HEIGHT_MAX, STEP_WEIGHT, pack_mapgen
from place_reconstructed import Object


class MapGenScaleTests(unittest.TestCase):
    def fixture(self, gap=False, alias=False):
        data = bytearray(i % 243 for i in range(352))
        data[188:192] = data[228:232] = bytes(4)
        runs = {0x007ED630: data[72:188], 0x007ED740: data[192:216],
                0x007ED764: data[216:228], 0x007ED790: data[232:248], 0x007ED7B0: data[248:256]}
        self.fill = lambda a, n: runs[a][:n]
        if gap:
            data[231] = 1
        writer = ObjectWriter()
        writer.sections.append((".rdata", 0x40400040, bytes(data), [], False, []))
        obj = Object(writer.build())
        labels = {248: DISTANCE, 160: HEIGHT_MAX, 224: STEP_WEIGHT}
        for pos in (72, 76, 104, 132, 160, 192, 200, 208, 216, 220, 224, *range(232, 337, 8)):
            obj.add_symbol(labels.get(pos, f"slot{pos}"), pos, 1, 0, CLASS_STATIC)
        if alias:
            obj.add_symbol("occupied", 188, 1, 0, CLASS_STATIC)
        return obj.build()

    def test_pack_preserves_every_symbol_payload(self):
        raw = self.fixture()
        packed = pack_mapgen(raw, self)
        old, new = Object(raw), Object(packed)
        self.assertEqual(len(new.data[0]), 344)
        for symbol in old.coff.symbols:
            if symbol.name == ".rdata":
                continue
            width = 28 if symbol.value in (76, 104, 132, 160) else 4 if symbol.value in (72, 216, 220, 224) else 8
            pos = new.coff.by_index[symbol.index].value
            self.assertEqual(new.data[0][pos:pos + width], old.data[0][symbol.value:symbol.value + width])
        self.assertEqual(pack_mapgen(packed, self), packed)

    def test_nonempty_or_named_padding_and_stale_reference_are_preserved(self):
        for options in (dict(gap=True), dict(alias=True)):
            raw = self.fixture(**options)
            self.assertEqual(pack_mapgen(raw, self), raw)
        raw = self.fixture()
        self.fill = lambda a, n: bytes(n)
        self.assertEqual(pack_mapgen(raw, self), raw)
