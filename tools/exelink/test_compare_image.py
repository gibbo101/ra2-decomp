#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""compare_image: bytes by origin."""

import json
import os
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import compare_image  # noqa: E402

from test_verify_vtable import pe_image


class SectionComparison(unittest.TestCase):
    def test_reports_incomplete_or_misplaced_image_and_refreshes_json(self):
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / "linked.exe"
            report = Path(tmp) / "report.json"
            original = pe_image()
            retail = SimpleNamespace(by_name={".rdata": (0x401000, 8, 0x200, 8)},
                                     fill=lambda va, size: original[0x200:0x200 + size])
            missing = bytearray(original)
            struct.pack_into("<H", missing, 0x86, 0)
            moved = bytearray(original)
            struct.pack_into("<I", moved, 0x178 + 12, 0x2000)
            short = bytearray(original)
            struct.pack_into("<I", short, 0x178 + 16, 4)
            empty = bytearray(original)
            struct.pack_into("<I", empty, 0x178 + 8, 0)
            (binary.parent / "placement.json").write_text('{"pieces": []}')
            with patch.object(compare_image.hybrid, "Retail", return_value=retail), patch.dict(os.environ, GAMEMD_BINARY="ref"):
                for data, expected in [(original, 0), (original[:-1], 1), (missing, 1), (moved, 1), (short, 1), (empty, 1)]:
                    with self.subTest(size=len(data), expected=expected):
                        binary.write_bytes(data)
                        self.assertEqual(compare_image.main([str(binary), "--json", str(report)]), expected)
                        self.assertEqual(json.loads(report.read_text())["identical"], expected == 0)

    def test_implicit_zero_tail_matches_explicit_zeroes(self):
        image = bytearray(pe_image(targets=(123, 0)))
        struct.pack_into("<I", image, 0x178 + 16, 4)
        retail = SimpleNamespace(by_name={".rdata": (0x401000, 8, 0x200, 8)},
                                 fill=lambda va, size: image[0x200:0x200 + size])
        self.assertEqual(compare_image.compare(image, retail)[".rdata"]["diff_bytes"], 0)


class OriginCounts(unittest.TestCase):
    def test_pieces_count_by_origin_and_the_rest_is_retail(self):
        sections = [(".text", 0x1000, 0x100, bytes(0x100)), (".data", 0x2000, 0x80, bytes(0x40))]
        pieces = [[".text", 0x1000, 0x20, "project", "a"], [".text", 0x1040, 0x10, "library", "b"],
                  [".data", 0x2030, 0x20, "project", "c"]]
        c = compare_image.origin_counts(sections, pieces)
        self.assertEqual(c[".text"], {"vsize": 0x100, "file": 0x100, "project": 0x20, "library": 0x10, "retail": 0xD0})
        # an uninitialised tail counts in the virtual size
        self.assertEqual(c[".data"]["project"], 0x20)
        self.assertEqual(c[".data"]["retail"], 0x60)

    def test_a_piece_outside_the_section_is_clipped(self):
        c = compare_image.origin_counts([(".text", 0x1000, 0x10, bytes(0x10))], [[".text", 0x1008, 0x100, "project", "a"]])
        self.assertEqual(c[".text"]["project"], 8)


if __name__ == "__main__":
    unittest.main()
