# SPDX-License-Identifier: MIT
from types import SimpleNamespace
import unittest

import native_readonly_data as native


class ReadOnlyDataTests(unittest.TestCase):
    def test_browser_uses_missing_midl_entries_only_after_verifying_the_full_run(self):
        browser = b"".join(native.BROWSER_IDS.values())
        bindings = {name: (0x007F7C20 + i * 16, "symbol_bindings")
                    for i, name in enumerate(native.BROWSER_IDS)}
        defined = {"_IID_IWOLBrowserEvent", "_IID_IWOLBrowser", "_CLSID_WOLBrowser"}
        spans = {0x007F7C20: browser}
        retail = SimpleNamespace(fill=lambda addr, size: spans.get(addr, b"")[:size])
        pieces = native.missing_wol_guid_pieces(retail, bindings, defined)
        self.assertEqual([(p["names"][0], p["va"], p["data"]) for p in pieces], [
            ("_IID_IWOLBrowserScript", 0x007F7C40, bytes.fromhex("362e994a6a76f94faf048541dc43b2dd")),
            ("_LIBID_WOLBrowserLib", 0x007F7C50, bytes.fromhex("5660323f6d5bcb4e8603b36116d3f857")),
        ])
        bindings["_LIBID_WOLBrowserLib"] = (0, "wrong")
        self.assertEqual(native.missing_wol_guid_pieces(retail, bindings, defined), pieces[:1])
        spans[0x007F7C20] = browser[:-1] + bytes(1)
        self.assertEqual(native.missing_wol_guid_pieces(retail, bindings, defined), [])
