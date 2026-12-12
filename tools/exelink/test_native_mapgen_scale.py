# SPDX-License-Identifier: MIT
import unittest

from coffgen import CLASS_STATIC, ObjectWriter
from native_scalar_data import DISTANCE, HEIGHT_MAX, STEP_WEIGHT, pack_mapgen
from place_reconstructed import Object


class MapGenScaleTests(unittest.TestCase):
    def fixture(self, gap=False, alias=False):
        data = bytearray(i % 251 for i in range(360))
        data[188:192] = data[236:240] = bytes(4)
        runs = {0x007ED630: data[72:188], 0x007ED990: data[192:200], 0x007ED740: data[200:224],
                0x007ED764: data[224:236], 0x007ED790: data[240:256], 0x007ED7B0: data[256:264]}
        self.fill = lambda a, n: runs[a][:n]
        if gap:
            data[239] = 1
        writer = ObjectWriter()
        writer.sections.append((".rdata", 0x40400040, bytes(data), [], False, []))
        obj = Object(writer.build())
        labels = {256: DISTANCE, 160: HEIGHT_MAX, 232: STEP_WEIGHT}
        for pos in (72, 76, 104, 132, 160, 192, 200, 208, 216, 224, 228, 232, *range(240, 345, 8)):
            obj.add_symbol(labels.get(pos, f"slot{pos}"), pos, 1, 0, CLASS_STATIC)
        if alias:
            obj.add_symbol("occupied", 188, 1, 0, CLASS_STATIC)
        return obj.build()

    def test_pack_preserves_every_symbol_payload(self):
        raw = self.fixture()
        packed = pack_mapgen(raw, self)
        old, new = Object(raw), Object(packed)
        self.assertEqual(len(new.data[0]), 352)
        for symbol in old.coff.symbols:
            if symbol.name == ".rdata":
                continue
            width = 28 if symbol.value in (76, 104, 132, 160) else 4 if symbol.value in (72, 224, 228, 232) else 8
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
