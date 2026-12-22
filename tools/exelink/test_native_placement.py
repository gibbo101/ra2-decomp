# SPDX-License-Identifier: MIT
"""Exercise native address recovery without running either linker."""

import json
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import coffgen
import data_layout
import datasource
import libdata
import link_diag
import native_placement
from test_datasource import build, RDATA_FLAGS
from test_hybrid import DATA, RDATA, FakeRetail
from verify_vtable import parse_coff_bytes


TEXT = 0x401000


def row(name, va, size):
    return {"sym": name, "addr": hex(va), "len": hex(size), "status": "matched"}


class NativePlacementTests(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.retail = FakeRetail()

    def test_repeated_names_cannot_anchor_other_objects(self):
        rows = [row("_f", TEXT, 4), row("_g", TEXT + 4, 2), row("_f", TEXT + 6, 4)]
        self.assertEqual(native_placement.code_anchors(rows), [[".text", TEXT + 4, 2, "project", "_g"]])

    def test_grouped_table_uses_containing_function_and_checks_the_relocated_value(self):
        # The second function starts four bytes into the object but 32 bytes
        # after the first in the image. Its label is two bytes into that function.
        path = self.root / "group.obj"
        target = RDATA + 0x180
        code = self.retail.fill(TEXT, 4) + self.retail.fill(TEXT + 32, 4)
        raw = build([(".text", 0x60500020, code, []),
                     (".rdata", RDATA_FLAGS, bytes(4), [(0, 2, coffgen.REL_DIR32)])],
                    [("_first", 0, 1, 2, None), ("_second", 4, 1, 2, None),
                     ("$L1", 6, 1, datasource.CLASS_LABEL, None), ("$T1", 0, 2, 3, None)])
        path.write_bytes(raw)
        pins = {"object": {}, "global": {}, "calls": {}, "comdat": {}}
        rows = [row("_first", TEXT, 4), row("_second", TEXT + 32, 4)]

        def candidates():
            return native_placement.object_candidates(path, {"$T1": target}, rows, pins, {}, {},
                                                      self.retail, datasource.Regions(self.retail))

        self.retail.patch(target, struct.pack("<I", TEXT + 34))
        self.assertEqual([p["va"] for p in candidates()], [target])
        self.retail.patch(target, struct.pack("<I", TEXT + 6))
        self.assertEqual(candidates(), [])
        self.assertEqual(path.read_bytes(), raw)
        self.retail.patch(TEXT + 32, b"\xff")
        with self.assertRaisesRegex(ValueError, "_second"):
            candidates()

    def test_ambiguous_and_out_of_function_labels_are_ignored(self):
        raw = build([(".text", 0x60500020, bytes(16), [])],
                    [("_f", 0, 1, 2, None), ("_g", 4, 1, 2, None),
                     ("$L1", 5, 1, datasource.CLASS_LABEL, None),
                     ("$L2", 8, 1, datasource.CLASS_LABEL, None)])
        symbols = parse_coff_bytes(raw)[2]
        self.assertEqual(native_placement.code_labels(symbols, [row("_f", TEXT, 8), row("_g", TEXT + 32, 4)]), {})

    def test_archive_observations_keep_conflicts_and_respect_span_and_addend(self):
        raw = build([(".text", 0x60500020, struct.pack("<III", 8, 0, 0),
                       [(i, 0, coffgen.REL_DIR32) for i in (0, 4, 8)])], [("_x", 0, 0, 2, None)])
        self.retail.patch(TEXT, struct.pack("<III", DATA + 8, DATA + 4, DATA + 16))
        image = self.retail.pe, self.retail.sections
        parsed = parse_coff_bytes(raw)
        self.assertEqual(libdata.member_references(parsed, {1: TEXT}, {1: 8}, image), {0: {DATA, DATA + 4}})
        with self.assertRaises(ValueError):
            libdata.member_references(parsed, {1: TEXT}, {1: 13}, image)

    def test_native_thunks_are_self_contained_and_old_maps_still_use_the_report(self):
        placement = self.root / "placement.json"
        retail = self.root / "game.exe"
        retail.touch()
        (self.root / "strict.exe").touch()
        (self.root / "strict.map").touch()
        old = [["_old", TEXT]]
        new = [["_new", TEXT + 6]]
        (self.root / "link_report.json").write_text(json.dumps({"thunk_names": old}))
        with patch.object(link_diag.paths, "RETAIL", retail), patch.object(data_layout, "report") as report:
            for inventory, expected in (({"thunk_names": new}, new), ({}, old)):
                placement.write_text(json.dumps(inventory))
                link_diag.data_layout_report(self.root, [], {}, placement)
                self.assertEqual(report.call_args.args[6], expected)
