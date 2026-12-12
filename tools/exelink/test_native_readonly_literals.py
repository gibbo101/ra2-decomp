# SPDX-License-Identifier: MIT
from pathlib import Path
from types import SimpleNamespace
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import ObjectWriter, REL_DIR32, REL_REL32, read_symbols
from native_readonly_literals import mapgen_road_slices, move_readonly_after, verified_operand
from place_reconstructed import Object


class NativeReadonlyLiteralTests(unittest.TestCase):
    def check_operand(self, kind=REL_DIR32, addend=0, old="pooled", target=0x007ED778):
        # Grouped code has an offset inside the section as well as the offset
        # from the retail function start. Check that both are used.
        prefix = bytes(9)
        instruction = b"\xdc\x1d" + struct.pack("<I", addend) + b"\x8b\xc8"
        relocation = SimpleNamespace(offset=len(prefix) + 2, type=kind, symbol=2)
        section = SimpleNamespace(is_code=True, number=1, data=prefix + instruction, relocs=[relocation])
        obj = SimpleNamespace(
            externals={"draw": SimpleNamespace(section=1, value=3)},
            coff=SimpleNamespace(sections=[section], by_index={2: SimpleNamespace(name=old)}),
        )
        return verified_operand(obj, "draw", 0x401008, target, "pooled", {"draw": 0x401000},
                                lambda a, n: b"\xdc\x1d\x78\xd7\x7e\x00\x8b\xc8")

    def test_only_rebinds_verified_dir32_operand(self):
        self.assertEqual(self.check_operand(), (1, 0))
        self.assertIsNone(self.check_operand(kind=REL_REL32))
        self.assertIsNone(self.check_operand(addend=4))
        self.assertIsNone(self.check_operand(old="other"))
        self.assertIsNone(self.check_operand(target=0x007ED779))

    def test_rotation_preserves_symbol_identity_and_skips_other_sections(self):
        writer = ObjectWriter()
        writer.add_code_comdat(["_center"], 8, align=8, fill=2, section=".rdata")
        writer.add_code_comdat(["_use"], 8, align=8, relocs=[(1, "_center", REL_DIR32)])
        writer.add_code_comdat(["_left"], 8, align=8, fill=1, section=".rdata")
        obj = Object(writer.build())
        self.assertTrue(move_readonly_after(obj, 1, 3))
        staged = Object(obj.build())
        self.assertEqual([s.data for s in staged.coff.sections],
                         [obj.coff.sections[i].data for i in (2, 1, 0)])
        self.assertEqual(staged.externals["_center"].section, 3)
        self.assertEqual(staged.externals["_left"].section, 1)
        self.assertEqual(staged.coff.sections[1].relocs, obj.coff.sections[1].relocs)
        self.assertEqual(staged.coff.sections[1].relocs[0].symbol, staged.externals["_center"].index)

    def test_rotation_leaves_an_associative_child_alone(self):
        writer = ObjectWriter()
        writer.add_code_comdat(["_center"], 8, align=8, section=".rdata")
        writer.sections.append((".debug$S", 0x42101040, b"debug", [], True, ()))
        writer.add_code_comdat(["_left"], 8, align=8, section=".rdata")
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        debug = next(index for index, name, *_ in read_symbols(raw) if name == ".debug$S")
        struct.pack_into("<HB", raw, table + debug * 18 + 30, 1, 5)
        obj = Object(bytes(raw))
        self.assertFalse(move_readonly_after(obj, 1, 3))
        self.assertEqual(obj.build(), raw)

    def test_mapgen_compaction_retains_all_but_two_alignment_gaps(self):
        original = bytearray(i % 251 for i in range(504))
        original[356:360] = original[380:384] = bytes(4)
        starts = {0x007ED620: 96, 0x007ED71C: 228, 0x007ED990: 256, 0x007ED740: 264,
                  0x007ED738: 288, 0x007ED764: 292, 0x007ED774: 304, 0x007ED780: 308,
                  0x007ED778: 496, 0x007ED790: 320, 0x007ED7A8: 336, 0x007ED7D0: 376, 0x007ED7C0: 360,
                  0x007ED7D8: 384, 0x007ED810: 448, 0x007ED818: 440, 0x007ED820: 456,
                  0x007ED844: 472}
        weights = original[488:496] + original[8:16] + original[:8] + original[16:96]

        def read(address, size):
            if address == 0x007ED6A8:
                return weights
            begin = starts[address]
            return original[begin:begin + size]

        order = mapgen_road_slices(original, read)
        offsets = [i for start, end in order for i in range(start, end)]
        self.assertEqual(len(offsets), 496)
        self.assertEqual(sorted(offsets), [i for i in range(504) if not (356 <= i < 360 or 380 <= i < 384)])
        packed = b"".join(original[i:j] for i, j in order)
        # compact_mapgen inserts the separate road double before the lights.
        packed = bytes(8) + packed
        self.assertEqual(packed[8:24], original[472:488])
        self.assertEqual(packed[96:232], original[96:232])
        self.assertEqual(packed[232:336], weights)
        self.assertEqual(packed[352:376], original[232:256])
        self.assertEqual(packed[24:48], original[448:472])
        self.assertEqual(packed[336:352], original[408:424])
        self.assertEqual(packed[376:384], original[288:292] + original[304:308])
        self.assertEqual(packed[384:408], original[264:288])
        self.assertEqual(packed[420:432], original[292:304])
        self.assertEqual(packed[432:456], original[384:408])
        self.assertEqual(packed[456:464], original[496:504])
        self.assertEqual(packed[464:480], original[320:336])
        self.assertEqual(packed[488:], original[336:352])
        for offset in (0, 56, 232, 264, 288, 292, 304, 320, 336, 356, 380, 384, 440, 448, 456, 472, 496):
            altered = original.copy()
            altered[offset] ^= 1
            self.assertIsNone(mapgen_road_slices(altered, read))
