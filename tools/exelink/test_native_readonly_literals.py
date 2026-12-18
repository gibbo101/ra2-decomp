# SPDX-License-Identifier: MIT
from pathlib import Path
from types import SimpleNamespace
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import CLASS_STATIC, ObjectWriter, REL_DIR32, REL_REL32
from native_readonly_literals import order_imported_string, verified_operand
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

    def test_only_moves_private_shroud_after_shared_fog(self):
        fog = "??_C@_07BIFH@FOG?4SHP?$AA@"
        shroud = "??_C@_0L@HLOI@SHROUD?4SHP?$AA@"
        args = "@CellClass@@QAEXABVPoint2D@@ABV?$TRect@H@@H@Z"
        draw = "?Draw_Shroud_Or_Fog_Shape" + args
        other = "?Draw_Fog_Shape" + args
        entry = dict(symbol=draw, address=0x47EFE0, size=48)
        following = dict(symbol=other, address=0x47F250, size=24)
        slots = [(".data", 0x81CE10, 8, fog, "string", "test.obj"),
                 (".data", 0x81CE18, 11, shroud, "string", "test.obj")]
        writer = ObjectWriter()
        writer.add_code_comdat([draw], 48, fill=bytes(48),
                               relocs=[(18, fog, REL_DIR32), (37, fog, REL_DIR32)])
        writer.add_code_comdat([other], 24, fill=bytes(24), relocs=[(15, fog, REL_DIR32)])
        writer.sections.append((".data", 0xC0301040, b"FOG.SHP\0", [fog], True, []))
        writer.sections.append((".data", 0xC0301040, b"other\0", ["other"], True, []))
        writer.sections.append((".data", 0xC0300040, b"SHROUD.SHP\0", [], False, []))
        obj = Object(writer.build())
        index = obj.add_symbol(shroud, 0, 5, 0, CLASS_STATIC)
        obj.relocations[0][0] = (18, index, REL_DIR32)
        raw = obj.build()
        opcode = bytes(2)
        fog_ref = opcode + struct.pack("<I", 0x81CE10) + bytes(2)
        retail = {0x81CE10: b"FOG.SHP\0SHROUD.SHP\0", 0x47F003: fog_ref, 0x47F25D: fog_ref,
                  0x47EFF0: opcode + struct.pack("<I", 0x81CE18) + bytes(2)}

        def read(addr, size):
            return retail[addr][:size]

        def order(data, rows=slots):
            return order_imported_string(data, Object(data), entry, following, "test.obj", {"symbols": rows}, read)

        for incomplete in [slots[:1], slots[1:], slots + slots[:1], slots + slots[1:]]:
            self.assertEqual(order(raw, incomplete), raw)
        overlap = (".data", 0x81CE13, 4, "alias", "string", "test.obj")
        self.assertEqual(order(raw, slots + [overlap]), raw)
        stale = Object(raw)
        stale.relocations[0][0] = (18, index, REL_REL32)
        self.assertEqual(order(stale.build()), stale.build())
        moved = order(raw)
        result = Object(moved)
        self.assertEqual(result.data[2:], [b"FOG.SHP\0", b"SHROUD.SHP\0", b"other\0"])
        self.assertEqual(result.relocations[:2], obj.relocations[:2])
        self.assertEqual(result.coff.by_index[index].section, 4)
        self.assertEqual(order(moved), moved)
        for addr, payload in retail.items():
            with self.subTest(addr=addr):
                retail[addr] = bytes([payload[0] ^ 1]) + payload[1:]
                self.assertEqual(order(raw), raw)
                retail[addr] = payload
