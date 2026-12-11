# SPDX-License-Identifier: MIT
import struct
from types import SimpleNamespace
import unittest

from coff import CoffObject, Reloc, Section, Symbol
from coffgen import CLASS_STATIC, REL_DIR32, ObjectWriter, read_symbols
from native_startup import ZERO_RECTANGLE, omit, switch_table_end_of_code


ROWS = [{"symbol": "_left", "address": 0x401000}, {"symbol": "_right", "address": 0x401010}]
INIT = "_$E41"


def fixture(live_rect=False):
    writer = ObjectWriter()
    body = b"\xc3" + b"\x90" * 15
    refs = [(16 + slot, "_RECT_NONE", REL_DIR32) for slot in (3, 8, 13, 18)]
    writer.sections.extend((
        (".text", 0x60500020, body + ZERO_RECTANGLE + body, ["_left", INIT, "_right"], False, refs),
        (".CRT$XCU", 0x40300040, bytes(4), ["_$S42"], False, [(0, INIT, REL_DIR32)]),
        (".bss", 0xC0300080, bytes(16), ["_RECT_NONE"], False),
    ))
    if live_rect:
        writer.sections.append((".data", 0xC0300040, bytes(4), [], False, [(0, "_RECT_NONE", REL_DIR32)]))
    raw = bytearray(writer.build())
    table, = struct.unpack_from("<I", raw, 8)
    for index, name, *_ in read_symbols(raw):
        base = table + 18 * index
        if name == INIT:
            struct.pack_into("<I", raw, base + 8, 16)
            raw[base + 16] = CLASS_STATIC
        elif name == "_right":
            struct.pack_into("<I", raw, base + 8, 48)
        elif name in ("_RECT_NONE", "_$S42"):
            struct.pack_into("<HB", raw, base + 14, 0, CLASS_STATIC)
    return bytes(raw)


class NativeRectangleTests(unittest.TestCase):
    def test_remove_private_initializer_and_close_code_gap(self):
        result = CoffObject(omit(fixture(), INIT, ROWS, {}))
        self.assertEqual(len(result.sections[0].data), 32)
        self.assertFalse(result.sections[0].relocs)
        self.assertFalse(result.sections[1].relocs)
        self.assertFalse(result.sections[2].data)
        self.assertEqual(next(s.value for s in result.symbols if s.name == "_right"), 16)

    def test_preserve_live_storage_and_unproved_code_gaps(self):
        with self.assertRaisesRegex(ValueError, "unused storage has other uses"):
            omit(fixture(live_rect=True), INIT, ROWS, {})
        with self.assertRaisesRegex(ValueError, "code anchors"):
            omit(fixture(), INIT, [ROWS[0], {**ROWS[1], "address": 0x401030}], {})
        with self.assertRaisesRegex(ValueError, "CRT slots"):
            omit(fixture(), INIT, ROWS, {0x401000: [0x800000]})

    def test_multiple_switch_tables_and_vc6_padding(self):
        positions = (16, 24, 28, 36, 4, 8)
        syms = [Symbol(i, f"$L{i}", va, 1, 0, 6) for i, va in enumerate(positions)]
        obj = SimpleNamespace(symbols=syms)
        refs = [Reloc(at, sym, REL_DIR32) for at, sym in ((0, 0), (4, 1), (8, 2), (12, 3), (16, 4),
                                                        (20, 5), (28, 4), (32, 5))]
        body = bytes(24) + bytes.fromhex("00 01 8bff") + bytes(8) + bytes.fromhex("01 8d4900")
        sec = Section(1, ".text", body, 0x60500020, refs)
        self.assertEqual(switch_table_end_of_code(obj, sec, 0, len(body)), 16)
        corrupt = Section(1, ".text", body[:24] + b"\x02" + body[25:], 0x60500020, refs)
        self.assertGreater(switch_table_end_of_code(obj, corrupt, 0, len(body)), 16)


if __name__ == "__main__":
    unittest.main()
