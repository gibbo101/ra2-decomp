#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""export_map: function rows from progress, data rows from the source-data placement."""

import csv
import json
from pathlib import Path
import tempfile
import unittest

import export_map

PROGRESS = """address,name,result,size,source,symbol
0x00401080,F::B,MATCH,25,src/f.cpp,?B@F@@QAEXXZ
0x00401000,F::A,MATCH,117,src/f.cpp,?A@F@@QAEXXZ
0x00402000,F::C,partial,40,src/f.cpp,?C@F@@QAEXXZ
0x00403000,Asm,RECONSTRUCTED,12,src/ra2asm/a.asm,_Asm
"""

PLACEMENT = {"pieces": [
    [".text", 0x401000, 128, "project", "?A@F@@QAEXXZ", "code"],
    [".text", 0x7D0000, 64, "library", "_memcpy", "code"],
    [".rdata", 0x7E1664, 72, "project", "??_7F@@6B@", "vtable"],
    [".data", 0x812004, 4, "project", "?static_00403CE0@@YAXXZ", "initialiser"],
    [".data", 0x87E180, 16, "project", "_audioEvents", "bss"],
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
        self.assertEqual(rows[0], ["address", "name", "size", "kind"])
        self.assertEqual(rows[1:], [
            ["0x00401000", "?A@F@@QAEXXZ", "0x75", "function"],
            ["0x00401080", "?B@F@@QAEXXZ", "0x19", "function"],
            ["0x00403000", "_Asm", "0xC", "reconstructed"],
            ["0x007E1664", "??_7F@@6B@", "0x48", "vtable"],
            ["0x00812004", "?static_00403CE0@@YAXXZ", "0x4", "initialiser"],
            ["0x0087E180", "_audioEvents", "0x10", "bss"],
        ])
        self.assertEqual(count, 6)


if __name__ == "__main__":
    unittest.main()
