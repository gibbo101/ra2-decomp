# SPDX-License-Identifier: MIT
from pathlib import Path
from types import SimpleNamespace
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import ALIGN, ObjectWriter, REL_DIR32, REL_REL32, SCN_CNT_INITIALIZED_DATA, SCN_MEM_READ, read_symbols
from native_readonly_literals import move_readonly_after, place_smoke_decay, verified_operand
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

    def test_smoke_decay_precedes_geometry_only_for_the_retail_operand(self):
        function = "?Smoke_AI@ParticleSystemClass@@AAEXXZ"
        literal = "__real@4@3ffdb333330000000000"
        address = 0x0062F1CC
        target = 0x007EFB50
        geometry = struct.pack("<dd", 60, 0.017453292519943295)
        coefficient = struct.pack("<f", 0.35)
        opcode = bytes.fromhex("D8 0D")
        tail = bytes.fromhex("D8 E9")
        writer = ObjectWriter()
        writer.sections.append((".rdata", SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ | ALIGN[8], geometry, [], False, ()))
        writer.add_code_comdat([function], 8, fill=opcode + bytes(4) + tail,
                               relocs=[(2, literal, REL_DIR32)])
        writer.add_code_comdat([literal], 4, fill=coefficient, align=4, section=".rdata")
        obj = Object(writer.build())
        struct.pack_into("<H", obj.records[obj.externals[literal].index], 14, 0)
        raw = obj.build()
        retail = {address - 2: opcode + struct.pack("<I", target) + tail,
                  target: coefficient, target + 8: geometry}
        read = lambda va, size: retail[va][:size]
        starts = {function: address - 2}
        moved = Object(place_smoke_decay(raw, starts, read))
        self.assertEqual([s.data for s in moved.coff.sections if s.name == ".rdata"],
                         [coefficient, geometry])
        retail[address - 2] = opcode + struct.pack("<I", target + 4) + tail
        self.assertEqual(place_smoke_decay(raw, starts, read), raw)
