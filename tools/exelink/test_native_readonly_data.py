# SPDX-License-Identifier: MIT
import struct
import tempfile
from pathlib import Path
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from coff import CoffObject
from coffgen import ObjectWriter
import native_readonly_data as native
from place_reconstructed import Object


def data_object(name, data, bindings):
    writer = ObjectWriter()
    flags = 0x40300040 if name == ".rdata" else 0xC0300040
    writer.sections.append((name, flags, data, list(bindings), False))
    obj = Object(writer.build())
    for symbol in obj.externals.values():
        struct.pack_into("<IhH", obj.records[symbol.index], 8, bindings[symbol.name], 1, 0)
    return obj.build()


class ReadOnlyDataTests(unittest.TestCase):
    def test_sidebar_preserves_external_references_and_uses_the_verified_boundary(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            sidebar, left, right = (root / name for name in ("sidebar.obj", "txtlabel2.obj", "uicmnds.obj"))
            data = bytes(range(32))
            positions = {name: 4 * i for i, name in enumerate(native.SIDEBAR_NAMES)}
            raw = data_object(".data", data, positions)
            sidebar.write_bytes(raw)
            retail = SimpleNamespace(fill=lambda va, size: data if (va, size) == (native.SIDEBAR_CONSTANTS, 32) else b"")
            objects = [sidebar, left, right]
            staged, anchor, constants, following = native.move_sidebar_constants(objects, root, retail)
            self.assertEqual((anchor, following), (left, right))
            readonly = CoffObject(constants.read_bytes())
            self.assertEqual((readonly.sections[0].name, readonly.sections[0].data), (".rdata", data))
            self.assertEqual({s.name: s.value for s in readonly.symbols}, positions)
            converted = Object(staged.read_bytes())
            self.assertTrue(all(converted.externals[name].section == 0 for name in positions))
            self.assertEqual(sidebar.read_bytes(), raw)
            self.assertEqual(native.move_sidebar_constants([sidebar, right, left], root, retail),
                             [sidebar, right, left])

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

    def test_wol_fills_the_archived_slots_and_keeps_the_original_contribution(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive = root / "reference/tibsun/code/wolapi/wolapi_i.c"
            archive.parent.mkdir(parents=True)
            source = "\n".join(f"const IID IID_Test{i} = {{0x{i:X},0,0,{{0,1,2,3,4,5,6,7}}}};"
                               for i in range(16))
            archive.write_text(source, encoding="ascii")
            definitions = native.archive_guids(source)
            selected = list(definitions)[2:11]
            prefix = bytes(range(16))
            data = prefix + b"".join(definitions[name] for name in selected)
            original = data_object(".rdata", data, {name: 16 + 16 * i for i, name in enumerate(selected)})
            wonline = root / "wonline.obj"
            wonline.write_bytes(original)
            archive_bytes = b"".join(definitions.values())
            spans = {native.WOL_GUIDS - 16: prefix, native.WOL_GUIDS: archive_bytes}
            retail = SimpleNamespace(fill=lambda addr, size: spans.get(addr, b"")[:size])
            with patch.object(native.paths, "ROOT", root):
                bindings = {name: (native.WOL_GUIDS + 16 * i, "symbol_bindings")
                            for i, name in enumerate(definitions)}
                pieces = native.missing_wol_guid_pieces(retail, bindings, selected)
                self.assertEqual({p["names"][0]: (p["va"], p["data"]) for p in pieces},
                                 {n: (bindings[n][0], d) for n, d in definitions.items() if n not in selected})
                name = next(iter(definitions))
                self.assertEqual(native.missing_wol_guid_pieces(retail, {name: (0, "wrong")}, []), [])
                staged, = native.restore_wol_guids([wonline], root, retail)
                updated = Object(staged.read_bytes())
                self.assertEqual(updated.data, [prefix + archive_bytes])
                self.assertEqual({name: sym.value for name, sym in updated.externals.items()},
                                 {name: 16 + 16 * i for i, name in enumerate(definitions)})
                self.assertEqual(wonline.read_bytes(), original)
                spans[native.WOL_GUIDS] = bytes(256)
                self.assertEqual(native.missing_wol_guid_pieces(retail, bindings, selected), [])
                self.assertEqual(native.restore_wol_guids([wonline], root, retail), [wonline])


if __name__ == "__main__":
    unittest.main()
