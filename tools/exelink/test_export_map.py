#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""export_map: function rows from progress, data rows from the source-data placement."""

import csv
import json
from pathlib import Path
import tempfile
import unittest

import export_map
import link

PROGRESS = """address,name,result,size,source,symbol
0x00401080,F::B,MATCH,25,src/f.cpp,?B@F@@QAEXXZ
0x00401000,F::A,MATCH,117,src/f.cpp,?A@F@@QAEXXZ
0x00402000,F::C,partial,40,src/f.cpp,?C@F@@QAEXXZ
0x00403000,Asm,RECONSTRUCTED,12,src/ra2asm/a.asm,_Asm
"""

PLACEMENT = {"pieces": [], "symbols": [
    [".rdata", 0x7E1668, 68, "??_7F@@6B@", "vtable", "f.obj"],
    [".data", 0x812004, 4, "?static_00403CE0@@YAXXZ", "initialiser", "f.obj"],
    [".data", 0x87E180, 16, "_audioEvents", "bss", "a.obj"],
]}


class ExportMapTest(unittest.TestCase):
    def export(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            (tmp / "progress.csv").write_text(PROGRESS)
            (tmp / "placement.json").write_text(json.dumps(PLACEMENT))
            count = export_map.export(tmp / "out.csv", tmp / "progress.csv", tmp / "placement.json")
            with open(tmp / "out.csv", newline="") as f:
                return count, list(csv.reader(f))

    def test_rows_sorted_with_exact_function_sizes(self):
        count, rows = self.export()
        self.assertEqual(rows[0], ["address", "name", "size", "kind", "object"])
        self.assertEqual(rows[1:], [
            ["0x00401000", "?A@F@@QAEXXZ", "0x75", "function", "f.obj"],
            ["0x00401080", "?B@F@@QAEXXZ", "0x19", "function", "f.obj"],
            ["0x00403000", "_Asm", "0xC", "reconstructed", "a.obj"],
            ["0x007E1668", "??_7F@@6B@", "0x44", "vtable", "f.obj"],
            ["0x00812004", "?static_00403CE0@@YAXXZ", "0x4", "initialiser", "f.obj"],
            ["0x0087E180", "_audioEvents", "0x10", "bss", "a.obj"],
        ])
        self.assertEqual(count, 6)


    def test_data_symbols_take_their_offset_in_the_piece(self):
        piece = {"names": ["??_R4F@@6B@x", "??_7F@@6B@", "??_7G@@6B@"], "offsets": [0, 4, 4], "size": 72}
        self.assertEqual(link.data_symbols(piece),
                         [("??_R4F@@6B@x", 0, 4), ("??_7F@@6B@", 4, 68), ("??_7G@@6B@", 4, 68)])
        self.assertEqual(link.data_symbols({"names": ["_a"], "size": 8}), [("_a", 0, 8)])


if __name__ == "__main__":
    unittest.main()
