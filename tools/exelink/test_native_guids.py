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
from native_guids import (ATL_FIRST, ATL_GUIDS, BROWSER_GUIDS, GUID_SIZE, ROCKET_SYMBOL, extract,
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

    def test_stages_rocket_between_the_existing_guid_runs(self):
        payloads = [bytes([i]) * GUID_SIZE for i in range(1, 4)]
        names = ["_application", ROCKET_SYMBOL, "_locomotion"]
        with TemporaryDirectory() as temporary:
            root = Path(temporary)
            owners = []
            for name, payload, symbol in zip(("app.obj", "rocket.obj", "loco.obj"), payloads, names):
                path = root / name
                owners.append(path)
                records = _Names()
                path.write_bytes(_coff(
                    [(".rdata", 0x40400040, payload, [])],
                    [_sym(records, ".rdata", 0, 1, CLASS_STATIC, 1),
                     struct.pack("<I14x", GUID_SIZE), _sym(records, symbol, 0, 1, CLASS_EXTERNAL)],
                    bytes(records.table),
                ))
            owners.extend((root / "gdlgsupp.obj", root / "getcpu.obj", root / "globals.obj"))
            output = root / "staged"
            with (patch("native_guids.paths.RETAIL", owners[0]), patch("native_guids.Retail") as retail,
                  patch("native_guids.GUID_START", 0x1000), patch("native_guids.GUID_END", 0x1030),
                  patch("native_guids.ROCKET_ADDRESS", 0x1010)):
                retail.return_value.fill.side_effect = lambda address, _: payloads[(address - 0x1000) // GUID_SIZE]
                staged = stage(owners, output)
            rocket = CoffObject(staged[1].read_bytes())
            definition, = [symbol for symbol in rocket.symbols if symbol.name == ROCKET_SYMBOL]
            self.assertEqual((definition.section, definition.value), (0, 0))
            combined = CoffObject(staged[4].read_bytes())
            self.assertEqual(combined.sections[0].data, b"".join(payloads))
            self.assertEqual([(s.name, s.value) for s in combined.symbols],
                             [(name, i * GUID_SIZE) for i, name in enumerate(names)])
            self.assertEqual(staged[5:], owners[4:])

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
        original = bytes(16) + b"".join(reversed(payloads.values()))
        names = [_sym(strings, ".rdata", 0, 1, CLASS_STATIC, 1),
                 struct.pack("<I14x", len(original))]
        names.extend(_sym(strings, name, 16 + index * GUID_SIZE, 1, CLASS_EXTERNAL)
                     for index, name in enumerate(reversed(BROWSER_GUIDS.values())))
        with TemporaryDirectory() as temporary:
            root = Path(temporary)
            browser, surface = (root / name for name in ("webbrowser.obj", "xsurface.obj"))
            browser.write_bytes(_coff([(".rdata", 0x40400040, original, [])], names, bytes(strings.table)))

            def read(address, size):
                return payloads[address]

            relocated, neighbor, tail = stage_browser([browser, surface], root / "stage", read)
            self.assertEqual(neighbor, surface)
            self.assertEqual(CoffObject(relocated.read_bytes()).sections[0].data, original[:16])
            ordered = CoffObject(tail.read_bytes())
            self.assertEqual(ordered.sections[0].data, b"".join(payloads.values()))
            self.assertEqual([(s.name, s.value) for s in ordered.symbols],
                             [(name, i * GUID_SIZE) for i, name in enumerate(BROWSER_GUIDS.values())])
            self.assertEqual(stage_browser([surface, browser], root, read), [surface, browser])
            payloads[0x007F7C30] = b"X" * GUID_SIZE
            self.assertEqual(stage_browser([browser, surface], root, read), [browser, surface])
            self.assertEqual(stage_browser([browser, surface], root, lambda a, s: bytes(s)),
                             [browser, surface])

    def test_script_iid_requires_the_complete_midl_sequence_and_no_existing_copy(self):
        from native_readonly_data import BROWSER_IDS

        script = "_IID_IWOLBrowserScript"
        names = list(BROWSER_GUIDS.values())
        payload = b"".join(BROWSER_IDS[name] for name in names)
        records = _Names()
        symbols = [_sym(records, ".rdata", 0, 1, CLASS_STATIC, 1), struct.pack("<I14x", len(payload))]
        symbols.extend(_sym(records, name, index * GUID_SIZE, 1, CLASS_EXTERNAL)
                       for index, name in enumerate(names))
        retail = bytearray(b"".join(BROWSER_IDS.values()))

        def read(address, size):
            offset = address - 0x007F7C20
            return bytes(retail[offset:offset + size])

        with TemporaryDirectory() as temporary:
            root = Path(temporary)
            browser, surface = root / "webbrowser.obj", root / "xsurface.obj"
            browser.write_bytes(_coff([(".rdata", 0x40400040, payload, [])], symbols, bytes(records.table)))
            surface.touch()

            def tail():
                paths = stage_browser([browser, surface], root / "stage", read)
                return CoffObject(paths[-1].read_bytes())

            result = tail()
            self.assertEqual(result.sections[0].data, payload[:32] + BROWSER_IDS[script] + payload[32:])
            self.assertEqual([(s.name, s.value) for s in result.symbols],
                             [(names[0], 0), (names[1], 16), (script, 32), (names[2], 48)])
            # A different LIBID invalidates the evidence for the unreferenced IID.
            retail[48] ^= 1
            self.assertEqual(tail().sections[0].data, payload)
            retail[48] ^= 1
            surface.write_bytes(script.encode() + b"\0")
            self.assertEqual(tail().sections[0].data, payload)
