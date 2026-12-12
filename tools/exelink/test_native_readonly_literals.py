# SPDX-License-Identifier: MIT
from pathlib import Path
from types import SimpleNamespace
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import ObjectWriter, REL_DIR32, REL_REL32, read_symbols
from native_readonly_literals import move_readonly_after, verified_operand
from place_reconstructed import Object


class NativeReadonlyLiteralTests(unittest.TestCase):
    def test_bounce_order_requires_all_six_operands_and_their_original_values(self):
        from native_readonly_literals import BOUNCE_LITERALS, order_bounce

        writer = ObjectWriter()
        retail, starts = {}, {}
        for i in (2, 3, 0, 1):
            name, width, address, function, uses = BOUNCE_LITERALS[i]
            retail[address] = bytes([i + 1]) * width
            flags = 0x40301040 if width == 4 else 0x40401040
            writer.sections.append((".rdata", flags, retail[address], [name], True, ()))
            starts[function] = min(starts.get(function, uses[0] - 2), uses[0] - 2)
        for function, begin in starts.items():
            sites = [(a, name, addr) for name, _, addr, fn, uses in BOUNCE_LITERALS
                     if fn == function for a in uses]
            data = bytearray(max(a for a, _, _ in sites) - begin + 6)
            for a, name, addr in sites:
                retail[a - 2] = bytes(2) + struct.pack("<I", addr) + bytes(2)
            writer.add_code_comdat([function], len(data), fill=data,
                                   relocs=[(a - begin, name, REL_DIR32) for a, name, _ in sites])
        obj = Object(writer.build())
        for name, *_ in BOUNCE_LITERALS:
            struct.pack_into("<H", obj.records[obj.externals[name].index], 14, 0)
        raw = obj.build()

        def read(a, n):
            return retail[a][:n]

        ordered = order_bounce(raw, starts, read)
        self.assertEqual([s.data for s in Object(ordered).coff.sections if s.name == ".rdata"],
                         [retail[addr] for _, _, addr, _, _ in BOUNCE_LITERALS])
        self.assertEqual(order_bounce(ordered, starts, read), ordered)
        for address, old in list(retail.items()):
            retail[address] = bytes(len(old))
            self.assertEqual(order_bounce(raw, starts, read), raw)
            retail[address] = old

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
