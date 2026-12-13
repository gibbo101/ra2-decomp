# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import CLASS_STATIC, ObjectWriter, SCN_LNK_COMDAT, read_symbols
from native_wdt_options import LABELS, TABLE, order_table


def fixture():
    writer = ObjectWriter()
    for index, label in enumerate(LABELS):
        writer.sections.append((".data", 0xC0300040 | SCN_LNK_COMDAT, label,
                                ["??_C@label" + str(index)], True))
    writer.sections.append((".data", 0xC0300040, bytes(range(64)), [TABLE], False))
    raw = bytearray(writer.build())
    offset, = struct.unpack_from("<I", raw, 8)
    for index, name, *_ in read_symbols(raw):
        if name == TABLE:
            raw[offset + 18 * index + 16] = CLASS_STATIC
    return bytes(raw)


class WdtOptionTests(unittest.TestCase):
    def test_reorders_the_complete_writable_run(self):
        raw = fixture()
        expected = bytes(range(64)) + b"".join(s + bytes(-len(s) % 4) for s in LABELS)

        def read(address, size):
            self.assertEqual((address, size), (0x848628, len(expected)))
            return expected

        changed = order_table(raw, read)
        self.assertEqual([s.data for s in CoffObject(changed).sections], [bytes(range(64)), *LABELS])
        self.assertEqual(order_table(changed, read), changed)
        self.assertEqual(order_table(raw, lambda *_: expected[:-1] + b"x"), raw)

        class EarlierObject:
            def read_bytes(self):
                return b"??_C@label0\0"

        self.assertEqual(order_table(raw, read, [EarlierObject()]), raw)
