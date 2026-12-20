# SPDX-License-Identifier: MIT
"""Check the retained ATL GUID inventory."""

import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

from coffgen import CLASS_EXTERNAL, SCN_LNK_COMDAT
from implib import _Names, _coff, _sym
from native_guids import GUID_SIZE, retained_atl_guids


class NativeGuidTests(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.browser = Path(tmp.name) / "webbrowser.obj"
        self.names = ("_IID_A", "_IID_B", "_IID_C", "_IID_D", "_IID_E", "_CLSID_F", "_LIBID_G")
        self.bindings = {name: hex(0x900000 + i * GUID_SIZE) for i, name in enumerate(self.names)}
        payloads = [bytes([i]) * GUID_SIZE for i in range(len(self.names))]
        self.data = {0x900000 + i * GUID_SIZE: data for i, data in enumerate(payloads)}
        self.sections = [(".rdata", 0x40400040 | SCN_LNK_COMDAT, payload, []) for payload in payloads]
        self.enterContext(patch("native_guids.paths.RETAIL", self.browser))
        self.enterContext(patch("native_guids.prepare.bindings", return_value=self.bindings))
        retail = self.enterContext(patch("native_guids.Retail"))
        retail.return_value.fill.side_effect = lambda va, size: self.data[va][:size]

    def write(self, names):
        records = _Names()
        symbols = [_sym(records, name, 0, i + 1, CLASS_EXTERNAL) for i, name in enumerate(names)]
        self.browser.write_bytes(_coff(self.sections, symbols[::-1], bytes(records.table)))

    def test_follows_compiled_sections_and_checks_each_retail_guid(self):
        self.write(self.names)
        self.assertEqual(retained_atl_guids([self.browser]), self.names)
        self.data[0x900010] = bytes(GUID_SIZE)
        with self.assertRaisesRegex(ValueError, "_IID_B"):
            retained_atl_guids([self.browser])

    def test_rejects_missing_duplicate_or_unmapped_definitions(self):
        for names in (self.names[:-1], self.names[:-1] + ("_IID_B",), self.names[:-1] + ("_IID_Unknown",)):
            self.write(names)
            self.assertEqual(retained_atl_guids([self.browser]), ())

    def test_rejects_noncontiguous_bindings_even_when_bytes_match(self):
        self.write(self.names)
        self.data[0x900100] = self.data[0x900020]
        self.bindings["_IID_C"] = "0x900100"
        with self.assertRaisesRegex(ValueError, "_IID_C"):
            retained_atl_guids([self.browser])


if __name__ == "__main__":
    unittest.main()
