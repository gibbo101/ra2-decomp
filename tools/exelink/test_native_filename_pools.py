# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32, read_symbols
from native_filename_pools import WRITABLE_STRING, literals, match_pool, retire_copies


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
    def test_dialog_literals_move_as_verified_sections(self):
        from native_filename_pools import order_dialog_literals

        writer = ObjectWriter()
        parts = (b"ComboDropWin\0", b"msctls_hotkey32\0", b"c%ce_i.pcx\0", "...\0".encode("utf-16le"),
                 b"Scrollbar\0", b"Dropd=%p  Master=%p  Dlg=%p\0", b"Looping movie\n\0")
        addresses = (0x008357A0, 0x00835804, 0x00835968, 0x008357D8, 0x008357B0, 0x008357BC, 0x00835958)
        retail = {a: s + bytes(-len(s) % 4) for a, s in zip(addresses, parts)}
        for i, payload in enumerate(parts):
            writer.sections.append((".data", WRITABLE_STRING, payload, [f"??_C@{i}"], True))
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        for index, name, *_ in read_symbols(raw):
            if name.startswith("??_C@"):
                struct.pack_into("<H", raw, table + 18 * index + 14, 0)
        def read(address, size):
            return retail[address][:size]

        ordered = order_dialog_literals(raw, read)
        self.assertEqual([s.data for s in CoffObject(ordered).sections], [parts[i] for i in (0, 4, 5, 3, 1, 6, 2)])
        self.assertEqual(order_dialog_literals(ordered, read), ordered)
        retail[0x008357B0] = b"Scrollbar\0\0!"
        self.assertEqual(order_dialog_literals(raw, read), raw)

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
