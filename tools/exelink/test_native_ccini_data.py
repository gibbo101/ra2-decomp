# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32, read_symbols
from native_ccini_data import BEGIN, TABLES, move_tables


OFFSETS = {"__pips": 16, "__pipscales": 280, "__foundations": 104,
           "?_mzones@@3PAPBDA": 320, "__vhpscan": 0}
POINTER = 0x81BB60


def fixture():
    raw = bytearray(372)
    retail = bytearray(368)
    for i, (name, (va, size)) in enumerate(TABLES.items(), 1):
        data = bytes((i,)) * size
        raw[OFFSETS[name]:OFFSETS[name] + size] = data
        retail[va - BEGIN:va - BEGIN + size] = data
    raw[:4] = bytes(4)
    struct.pack_into("<I", retail, TABLES["__vhpscan"][0] - BEGIN, POINTER)
    writer = ObjectWriter()
    writer.sections.append((".data", 0xC0400040, raw, list(TABLES), False, [(0, "_str", REL_DIR32)]))
    obj_bytes = bytearray(writer.build())
    table, = struct.unpack_from("<I", obj_bytes, 8)
    for index, name, _, _, _, _ in read_symbols(obj_bytes):
        if name in OFFSETS:
            struct.pack_into("<IhH", obj_bytes, table + 18*index + 8, OFFSETS[name], 1, 0)
    obj = CoffObject(obj_bytes)
    defs = {s.name: s for s in obj.symbols if s.name in TABLES}
    return obj_bytes, obj, defs, bytes(retail)


class CciniWritableTests(unittest.TestCase):
    def test_moves_each_table_and_its_pointer_site(self):
        raw, obj, defs, expected = fixture()
        updated, section = move_tables(raw,obj,defs,{"_str": {POINTER}},lambda *_: expected)
        self.assertEqual(section, 1)
        moved = CoffObject(updated)
        self.assertEqual(moved.sections[0].data, expected[:-12] + bytes(4) + expected[-8:])
        relocation, = moved.sections[0].relocs
        self.assertEqual((relocation.offset, relocation.type, moved.by_index[relocation.symbol].name),
                         (TABLES["__vhpscan"][0] - BEGIN, REL_DIR32, "_str"))
        self.assertEqual({s.name: s.value for s in moved.symbols if s.name in TABLES},
                         {name: va - BEGIN for name, (va, _) in TABLES.items()})

    def test_rejects_an_unverified_pointer_or_nonzero_padding(self):
        raw, obj, defs, expected = fixture()
        self.assertIsNone(move_tables(raw,obj,defs,{"_str": {POINTER + 4}},lambda *_: expected))
        body, = struct.unpack_from("<I",raw,40)
        raw[body + 12] = 1
        self.assertIsNone(move_tables(raw,CoffObject(raw),defs,{"_str": {POINTER}},lambda *_: expected))
