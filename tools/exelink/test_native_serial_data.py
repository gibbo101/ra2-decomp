# SPDX-License-Identifier: MIT
import struct
import tempfile
import unittest
from pathlib import Path

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32, read_symbols
from native_serial_data import PORT_NAME, PORTS, RATES, TABLE, ordered


def fixture():
    writer = ObjectWriter()
    names = {s: "serial_literal_%d" % i for i, s in enumerate(PORTS + RATES)}
    pointers = list(reversed(RATES)) + list(reversed(PORTS))
    references = [(4 * i, names[label], REL_DIR32) for i, label in enumerate(pointers)]
    writer.sections.append((".data", 0xC0300040, bytes(44), ["_baudname", PORT_NAME], False, references))
    for label in PORTS + RATES:
        writer.sections.append((".data", 0xC0301040, label, [names[label]], True, []))
    raw = bytearray(writer.build())
    table, = struct.unpack_from("<I", raw, 8)
    for index, name, *_ in read_symbols(raw):
        if name == PORT_NAME:
            struct.pack_into("<I", raw, table + 18 * index + 8, 24)
    return bytes(raw)


def read(address, size):
    data = struct.pack("<11I", *(TABLE + offset for offset in
                       (168, 156, 144, 132, 120, 108, 96, 84, 72, 60, 44)))
    data += b"".join(s + bytes(-len(s) % 4) for s in RATES + PORTS)
    assert address == TABLE and size == len(data)
    return data


class SerialDataTests(unittest.TestCase):
    def test_port_table_and_baud_strings_lead(self):
        raw = fixture()
        updated = ordered(raw, read, [])
        obj = CoffObject(updated)
        self.assertEqual([s.data for s in obj.sections], [bytes(44)] + RATES + PORTS)
        offsets = {s.name: s.value for s in obj.symbols}
        self.assertEqual((offsets[PORT_NAME], offsets["_baudname"]), (0, 20))
        targets = [obj.sections[obj.by_index[r.symbol].section - 1].data for r in obj.sections[0].relocs]
        self.assertEqual(targets, list(reversed(PORTS)) + list(reversed(RATES)))
        self.assertEqual(ordered(updated, read, []), updated)

    def test_earlier_literal_owner(self):
        raw = fixture()
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "earlier.obj"
            path.write_bytes(raw)
            self.assertEqual(ordered(raw, read, [path]), raw)

    def test_different_table_or_literal(self):
        raw = fixture()
        self.assertEqual(ordered(raw, lambda addr, n: bytes(n), []), raw)
        changed = raw.replace(b"TXT_COM1", b"TXT_COM9")
        self.assertEqual(ordered(changed, read, []), changed)
