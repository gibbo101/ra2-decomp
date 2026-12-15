# SPDX-License-Identifier: MIT
"""Check the retained ATL GUID inventory."""

import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

from coffgen import CLASS_EXTERNAL, SCN_LNK_COMDAT
from implib import _Names, _coff, _sym
from native_guids import ATL_FIRST, ATL_GUIDS, GUID_SIZE, retained_atl_guids


class NativeGuidTests(unittest.TestCase):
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
