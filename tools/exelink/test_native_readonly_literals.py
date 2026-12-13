# SPDX-License-Identifier: MIT
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import (ALIGN, CLASS_STATIC, ObjectWriter, REL_DIR32, REL_REL32, SCN_CNT_INITIALIZED_DATA,
                     SCN_MEM_READ, read_symbols)
from native_readonly_literals import (move_readonly_after, place_cell_shroud, place_smoke_decay,
                                      share_cell_fog, verified_operand)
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

    def test_reconstructed_fog_uses_the_cpp_literal_only_for_a_shared_retail_address(self):
        literal = "??_C@_07BIFH@FOG?4SHP?$AA@"
        suffix = "@CellClass@@QAEXABVPoint2D@@ABV?$TRect@H@@H@Z"
        starts = {"?Draw_Shroud_Or_Fog_Shape" + suffix: 0x47EFE0,
                  "?Draw_Fog_Shape" + suffix: 0x47F250}
        writer = ObjectWriter()
        target = 0x81CE10
        retail = {target: b"FOG.SHP\0"}
        for (name, start), address, following in zip(starts.items(), (0x47F005, 0x47F25F),
                                                      (b"\xA3\0", b"\xC6\x05")):
            offset = address - start
            data = bytes(offset - 2) + b"\xD2\xB9" + bytes(4) + following
            writer.add_code_comdat([name], len(data), fill=data, relocs=[(offset, literal, REL_DIR32)])
            retail[address - 2] = b"\xD2\xB9" + struct.pack("<I", target) + following
        writer.sections.append((".data", 0xC0301040, retail[target], [literal], True, []))
        writer.sections.append((".rdata", 0x40300040, b"FOG.SHP\0SHROUD.SHP\0", [], False, []))
        obj = Object(writer.build())
        private = obj.add_symbol(literal, 0, 4, 0, CLASS_STATIC)
        obj.relocations[0][0] = (0x25, private, REL_DIR32)
        with TemporaryDirectory() as directory:
            folder = Path(directory)
            inputs = [folder / "cell.obj"]
            inputs[0].write_bytes(obj.build())

            def read(address, size):
                return retail[address][:size]

            result = share_cell_fog(inputs, folder, starts, read)
            self.assertNotEqual(result, inputs)
            staged = Object(result[0].read_bytes())
            self.assertEqual(staged.relocations[0][0], (0x25, staged.externals[literal].index, REL_DIR32))
            self.assertEqual(staged.data, obj.data)
            self.assertEqual(share_cell_fog(result, folder, starts, read), result)
            retail[0x47F003] = b"\xD2\xB9" + struct.pack("<I", target + 8) + b"\xA3"
            self.assertEqual(share_cell_fog(inputs, folder, starts, read), inputs)

    def test_writable_shroud_follows_shared_fog(self):
        fog = "??_C@_07BIFH@FOG?4SHP?$AA@"
        shroud = "??_C@_0L@HLOI@SHROUD?4SHP?$AA@"
        filenames = b"FOG.SHP\0SHROUD.SHP\0"
        writer = ObjectWriter()
        code = b"\x90\x68" + bytes(4) + b"\x90\x90"
        writer.add_code_comdat(["draw"], len(code), fill=code, relocs=[(2, fog, REL_DIR32)])
        writer.sections.append((".data", 0xC0301040, filenames[:8], [fog], True, []))
        writer.sections.append((".data", 0xC0300040, filenames, [], False, []))
        obj = Object(writer.build())
        private = obj.add_symbol(fog, 0, 3, 0, CLASS_STATIC)
        label = obj.add_symbol(shroud, 8, 3, 0, CLASS_STATIC)
        obj.relocations[0][0] = (2, label, REL_DIR32)
        raw = obj.build()
        retail = {0x0081CE10: filenames, 0x0047EFF0: code[:2] + struct.pack("<I", 0x0081CE18) + code[6:]}

        def stage(paths, private_reference=False):
            obj = Object(raw)
            if private_reference:
                obj.relocations[0].append((0, private, REL_DIR32))
            place_cell_shroud(obj, paths, paths[0], obj.coff.by_index[private], obj.externals[fog],
                              "draw", {"draw": 0x0047EFF0}, lambda addr, width: retail[addr][:width])
            return Object(obj.build())

        with TemporaryDirectory() as directory:
            cell = Path(directory) / "cell.obj"
            other = Path(directory) / "other.obj"
            other.write_bytes(raw)
            self.assertEqual(stage([cell, other]).data, Object(raw).data)
            self.assertEqual(stage([cell], private_reference=True).data, Object(raw).data)
            result = stage([cell])
            self.assertEqual(result.data[1:], [filenames, b""])
            self.assertEqual((result.coff.by_index[private].section, result.coff.by_index[private].value), (2, 0))
            for section in result.coff.sections[1:]:
                aux = result.records[result.section_definition(section).index + 1]
                self.assertEqual(struct.unpack_from("<I", aux)[0], len(section.data))
            self.assertEqual((result.coff.by_index[label].section, result.coff.by_index[label].value), (2, 8))
            self.assertEqual(result.relocations[0], [(2, label, REL_DIR32)])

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

    def test_vein_probability_follows_geometry_only_for_verified_input(self):
        from native_readonly_literals import place_vein_probability
        function = "?AI@VeinholeMonsterClass@@UAEXXZ"
        literal = "__real@8@3ff783126e978d4fe000"
        address, target = 0x0074CF8B, 0x007F6620
        geometry = struct.pack("<dd", 60, 0.017453292519943295)
        value = struct.pack("<d", 0.004)
        writer = ObjectWriter()
        writer.sections.append((".rdata", 0x40400040, geometry, [], False, ()))
        writer.sections.append((".rdata", 0x40401040, bytes(8), ["_other"], True, ()))
        writer.add_code_comdat([function], 8, fill=bytes(8), relocs=[(2, literal, REL_DIR32)])
        writer.sections.append((".rdata", 0x40401040, value, [literal], True, ()))
        obj = Object(writer.build())
        struct.pack_into("<H", obj.records[obj.externals[literal].index], 14, 0)
        raw = obj.build()
        retail = {address - 2: bytes(2) + struct.pack("<I", target) + bytes(2),
                  target: value, target - 16: geometry}
        starts = {function: address - 2}
        read = lambda va, size: retail[va][:size]
        moved = place_vein_probability(raw, starts, read)
        self.assertEqual([s.data for s in Object(moved).coff.sections if s.name == ".rdata"],
                         [geometry, value, bytes(8)])
        self.assertEqual(place_vein_probability(moved, starts, read), moved)
        for va, expected in list(retail.items()):
            retail[va] = bytes(len(expected))
            self.assertEqual(place_vein_probability(raw, starts, read), raw)
            retail[va] = expected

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
