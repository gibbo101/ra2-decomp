# SPDX-License-Identifier: MIT
"""Check symbol coordinates when a native GUID storage definition moves."""

import struct
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, REL_DIR32, SCN_LNK_COMDAT
from implib import _Names, _coff, _sym
from native_guids import (ATL_FIRST, ATL_GUIDS, BROWSER_GUIDS, GUID_SIZE, extract,
                          retained_atl_guids, stage, stage_browser)


class NativeGuidTests(unittest.TestCase):
    def fixture(self, extra_symbol=False):
        strings = _Names()
        guid = bytes(range(16))
        header = b"12345678"
        tail = b"abcdefgh"
        records = [
            _sym(strings, ".rdata", 0, 1, CLASS_STATIC, 1),
            struct.pack("<I14x", len(header) + len(guid) + len(tail)),
            _sym(strings, "_move", 8, 1, CLASS_EXTERNAL),
            _sym(strings, "_stay", 24, 1, CLASS_EXTERNAL),
        ]
        if extra_symbol:
            records.append(_sym(strings, "_conflict", 12, 1, CLASS_STATIC))
        raw = _coff([
            (".rdata", 0x40400040, header + guid + tail, []),
            (".text", 0x60500020, b"\xb8\0\0\0\0\xc3", [(1, 2, REL_DIR32)]),
        ], records, bytes(strings.table))
        return raw, guid

    def test_extract_keeps_the_reference_and_rebases_remaining_storage(self):
        raw, guid = self.fixture()
        after, names = extract(raw, {guid})
        self.assertEqual(names, {guid: "_move"})
        result = CoffObject(after)
        self.assertEqual(result.sections[0].data, b"12345678abcdefgh")
        symbols = {symbol.name: symbol for symbol in result.symbols}
        self.assertEqual((symbols["_move"].section, symbols["_move"].value), (0, 0))
        self.assertEqual((symbols["_stay"].section, symbols["_stay"].value), (1, 8))
        self.assertEqual(result.sections[1].relocs[0].symbol, symbols["_move"].index)

    def test_extract_refuses_overlapping_storage(self):
        raw, guid = self.fixture(extra_symbol=True)
        with self.assertRaisesRegex(ValueError, "overlaps a moved GUID"):
            extract(raw, {guid})

    def test_incomplete_source_inventory_preserves_the_existing_objects(self):
        raw, _ = self.fixture()
        with TemporaryDirectory() as temporary:
            root = Path(temporary)
            paths = [root / name for name in ("app.obj", "loco.obj", "gdlgsupp.obj", "globals.obj")]
            for path in paths:
                path.write_bytes(raw)
            output = root / "staged"
            with patch("native_guids.paths.RETAIL", paths[0]), patch("native_guids.Retail") as retail:
                retail.return_value.fill.side_effect = lambda address, size: address.to_bytes(size, "little")
                self.assertEqual(stage(paths, output), paths)
            self.assertFalse(output.exists())

    def test_retains_only_the_verified_atl_guid_inventory(self):
        records = _Names()
        payloads = [bytes([i]) * GUID_SIZE for i in range(len(ATL_GUIDS))]
        sections = [(".rdata", 0x40400040 | SCN_LNK_COMDAT, payload, []) for payload in payloads]
        names = [_sym(records, name, 0, i + 1, CLASS_EXTERNAL) for i, name in enumerate(ATL_GUIDS)]
        with TemporaryDirectory() as temporary:
            browser = Path(temporary) / "webbrowser.obj"
            browser.write_bytes(_coff(sections, names, bytes(records.table)))
            with patch("native_guids.paths.RETAIL", browser), patch("native_guids.Retail") as retail:
                retail.return_value.fill.side_effect = lambda va, _: payloads[(va - ATL_FIRST) // GUID_SIZE]
                self.assertEqual(retained_atl_guids([browser]), ATL_GUIDS)
                retail.return_value.fill.side_effect = lambda va, size: bytes(size)
                with self.assertRaisesRegex(ValueError, "_IID_IInternalConnection"):
                    retained_atl_guids([browser])

    def test_moves_compiled_browser_identifiers_after_the_final_project_vtables(self):
        payloads = {address: bytes([index + 1]) * GUID_SIZE
                    for index, address in enumerate(BROWSER_GUIDS)}
        strings = _Names()
        original = b"geometry padding" + b"".join(payloads.values())
        names = [_sym(strings, ".rdata", 0, 1, CLASS_STATIC, 1),
                 struct.pack("<I14x", len(original))]
        names.extend(_sym(strings, name, 16 + index * GUID_SIZE, 1, CLASS_EXTERNAL)
                     for index, name in enumerate(BROWSER_GUIDS.values()))
        with TemporaryDirectory() as temporary:
            root = Path(temporary)
            browser, surface = (root / name for name in ("webbrowser.obj", "xsurface.obj"))
            browser.write_bytes(_coff([(".rdata", 0x40400040, original, [])], names, bytes(strings.table)))
            def read(address, size):
                return payloads[address]

            relocated, neighbor, tail = stage_browser([browser, surface], root / "stage", read)
            self.assertEqual(neighbor, surface)
            self.assertEqual(CoffObject(relocated.read_bytes()).sections[0].data, original[:16])
            self.assertEqual(CoffObject(tail.read_bytes()).sections[0].data, original[16:])
            self.assertEqual(stage_browser([browser, surface], root, lambda a, s: bytes(s)),
                             [browser, surface])
