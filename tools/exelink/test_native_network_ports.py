# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32, read_symbols
from native_network_ports import DATA_FLAGS, PORTS, extract, order_ipx_modes, port_object


def fixture():
    writer = ObjectWriter()
    names = ["_first", "_p1", "_p2", "_last"]
    writer.sections.extend((
        (".data", DATA_FLAGS, b"ALL_PORT1PT2TAIL", names, False),
        (".text", 0x60300020, bytes(4), ["_code"], False, [(0, "_p1", REL_DIR32)]),
    ))
    data = bytearray(writer.build())
    table, = struct.unpack_from("<I", data, 8)
    offsets = dict(zip(names, (0, 4, 8, 12)))
    for index, name, *_ in read_symbols(data):
        if name in offsets:
            struct.pack_into("<IhH", data, table+18*index+8, offsets[name], 1, 0)
    return data


class NetworkPortsTests(unittest.TestCase):
    def test_ipx_stream_modes_require_the_cd_order_and_operands(self):
        writer = ObjectWriter()
        writer.sections.append((".data", DATA_FLAGS, struct.pack("<I", 1), ["?IPXProtocol@@3HA"], False))
        for name in ("shared", "wb", "rb"):
            writer.sections.append((".data", 0xC0301040, name.encode() + b"\0", ["??_C@" + name], True))
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        for index, name, *_ in read_symbols(raw):
            if name.startswith("??_C@"):
                struct.pack_into("<H", raw, table + 18 * index + 14, 0)
        retail = {0x00828138: b"wb\0\0rb\0\0\x01\0\0\0",
                  0x0053E511: struct.pack("<I", 0x00828138), 0x0053E575: struct.pack("<I", 0x0082813C),
                  0x0053ECFA: struct.pack("<I", 0x00828140)}

        def read(address, size):
            return retail[address][:size]

        ordered = order_ipx_modes(raw, read)
        self.assertEqual([s.data for s in CoffObject(ordered).sections],
                         [b"shared\0", b"wb\0", b"rb\0", struct.pack("<I", 1)])
        self.assertEqual(order_ipx_modes(ordered, read), ordered)
        for address in retail:
            with self.subTest(address=address):
                original = retail[address]
                retail[address] = bytes(len(original))
                self.assertEqual(order_ipx_modes(raw, read), raw)
                retail[address] = original

    def test_extracts_data_and_rebinds_the_relocation_symbol(self):
        raw = fixture()
        ordered, definitions = extract(raw, 16, {"_p1": 4, "_p2": 8})
        self.assertEqual(definitions, {"_p1": b"PORT", "_p2": b"1PT2"})
        relocated = CoffObject(ordered)
        self.assertEqual(relocated.sections[0].data, b"ALL_TAIL")
        symbols = {s.name: s for s in relocated.symbols}
        self.assertEqual(symbols["_last"].value, 4)
        relocation, = relocated.sections[1].relocs
        self.assertEqual(relocation.symbol, symbols["_p1"].index)
        self.assertEqual((symbols["_p1"].section, symbols["_p1"].value), (0, 0))

    def test_rejects_an_unexpected_alias_or_section_extent(self):
        raw = fixture()
        self.assertIsNone(extract(raw, 16, {"_p1": 4, "_different": 8}))
        self.assertIsNone(extract(raw, 20, {"_p1": 4, "_p2": 8}))

    def test_builds_four_ordinary_data_definitions(self):
        payload = bytes(range(16))
        obj = CoffObject(port_object(payload))
        self.assertEqual(obj.sections[0].data, payload)
        names = {name for _, name, _ in PORTS}
        values = [(s.name, s.value, s.type) for s in obj.symbols if s.name in names]
        self.assertEqual(values, [(name, i*4, 0) for i, (_, name, _) in enumerate(PORTS)])
