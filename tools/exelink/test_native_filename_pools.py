# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32, read_symbols
from native_filename_pools import WRITABLE_STRING, literals, match_pool, retire_copies
from native_vendor_string import ADDRESS, LITERAL, VENDOR, bind


NAMES = ("??_C@first", "??_C@second")
PAYLOADS = (b"aa\0", b"bcde\0")
RUN = [(name, data) for name, data in zip(NAMES, PAYLOADS)]
CD = b"aa\0\0bcde\0\0\0\0"


def fixture(order, *, reference=False):
    writer = ObjectWriter()
    for i in order:
        writer.sections.append((".data", WRITABLE_STRING, PAYLOADS[i], [NAMES[i]], True))
    if reference:
        writer.sections.append((".text", 0x60300020, bytes(4), ["_load"], False, [(0, NAMES[0], REL_DIR32)]))
    raw = bytearray(writer.build())
    table, = struct.unpack_from("<I", raw, 8)
    for index, name, *_ in read_symbols(raw):
        if name in NAMES:
            struct.pack_into("<H", raw, table + 18*index + 14, 0)
    return raw


class FilenamePoolTests(unittest.TestCase):
    def test_requires_complete_retail_run_including_alignment(self):
        available = literals(fixture((0, 1)))
        self.assertEqual(match_pool(available, NAMES[0], 100, 112, 2, lambda *_: CD), RUN)
        self.assertEqual(match_pool(available, NAMES[0], 100, 112, 2, lambda *_: b"X"+CD[1:]), [])
        self.assertEqual(match_pool(available, NAMES[0], 100, 112, 2, lambda *_: CD[:-1]+b"X"), [])
        different = literals(fixture((1, 0)))
        self.assertEqual(match_pool(different, NAMES[0], 100, 112, 2, lambda *_: CD), [])

    def test_retires_copies_without_changing_reference_indices(self):
        raw = fixture((1, 0), reference=True)
        before = CoffObject(raw)
        edited = CoffObject(retire_copies(raw, RUN))
        self.assertEqual([s.data for s in edited.sections], [b"", b"", bytes(4)])
        fixup, = before.sections[2].relocs
        self.assertEqual(edited.sections[2].relocs, before.sections[2].relocs)
        self.assertEqual(edited.by_index[fixup.symbol].name, NAMES[0])
        self.assertEqual(edited.by_index[fixup.symbol].section, 0)

    def test_rejects_an_absent_or_different_duplicate(self):
        self.assertIsNone(retire_copies(fixture((0,)), RUN))
        self.assertIsNone(retire_copies(fixture((0, 1)), [(NAMES[0], b"zz\0")]))


class VendorStringTests(unittest.TestCase):
    def test_binds_operand_and_retires_the_last_literal_definition(self):
        writer = ObjectWriter()
        payload = b"Not available\0"
        start = 0x00401000
        code = b"\x8b\x0d" + bytes(4) + b"\x8b\xc8"
        writer.sections.append((".data", WRITABLE_STRING, payload, [LITERAL], True))
        writer.sections.append((".text", 0x60300020, code, ["_log"], False, [(2, LITERAL, REL_DIR32)]))
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        for i, name, *_ in read_symbols(raw):
            if name == LITERAL:
                struct.pack_into("<H", raw, table + 18 * i + 14, 0)

        sites = (("_log", start + 2),)
        starts = {"_log": start}
        witness = code[:2] + struct.pack("<I", ADDRESS) + code[6:]
        edited = CoffObject(bind(raw, sites, starts, lambda *_: witness, payload))
        literal, function = edited.sections
        self.assertEqual(literal.data, b"")
        self.assertEqual(function.data, code)
        operand, = function.relocs
        self.assertEqual(edited.by_index[operand.symbol].name, VENDOR)
        self.assertNotIn(LITERAL, {s.name for s in edited.symbols})
        with self.assertRaisesRegex(ValueError, "unexpected operands"):
            bind(raw, sites, starts, lambda *_: code, payload)
