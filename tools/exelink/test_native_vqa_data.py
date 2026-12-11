# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, SCN_LNK_COMDAT, read_symbols
from native_vqa_data import PAYLOADS, order_task


LITERALS = (b"5.0\0", b"B" * 40)
TAGS = b"C" * 112


def fixture(extra=False):
    writer = ObjectWriter()
    for index in (2, 0, 1):
        names, _, comdat = PAYLOADS[index]
        flags = 0xC0300040 | (SCN_LNK_COMDAT if comdat else 0)
        writer.sections.append((".data", flags, (*LITERALS, TAGS)[index], list(names), comdat))
    if extra:
        writer.sections.append((".data", 0xC0300040, b"extra", ["_extra"], False))
    raw = bytearray(writer.build())
    table, = struct.unpack_from("<I", raw, 8)
    for index, name, *_ in read_symbols(raw):
        if name == "?ReqTag@@3PADA":
            struct.pack_into("<I", raw, table + 18 * index + 8, 76)
    return bytes(raw)


class VqaDataTests(unittest.TestCase):
    def test_reorders_data_and_keeps_version_tag_offsets(self):
        raw = fixture()
        payload = b"".join((*LITERALS, TAGS))
        result = order_task(raw, lambda address, size: payload)
        obj = CoffObject(result)
        self.assertEqual([sec.data for sec in obj.sections], [*LITERALS, TAGS])
        tags = {sym.name: sym.value for sym in obj.symbols
                if sym.section == 3 and sym.name.startswith("?")}
        self.assertEqual(tags, {"?VerTag@@3PADA": 0, "?ReqTag@@3PADA": 76})
        self.assertEqual(order_task(result, lambda *_: payload), result)

    def test_rejects_wrong_retail_bytes_or_an_unmapped_contribution(self):
        raw = fixture()
        self.assertEqual(order_task(raw, lambda *_: bytes(156)), raw)
        extra = fixture(extra=True)
        self.assertEqual(order_task(extra, lambda *_: b"".join((*LITERALS, TAGS))), extra)
