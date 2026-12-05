# SPDX-License-Identifier: MIT
"""Retail envelope regressions. The end-to-end case also runs when a CD link is present."""
import hashlib
import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import retail_cd
from test_verify_vtable import pe_image


class RetailCdTests(unittest.TestCase):
    def test_rich_key_ignores_pe_offset_and_includes_stub_bytes(self):
        stub = bytearray(128)
        encoded = retail_cd.rich_header(stub)
        struct.pack_into("<I", stub, 0x3c, 264)
        self.assertEqual(retail_cd.rich_header(stub), encoded)
        stub[42] = 1
        self.assertNotEqual(retail_cd.rich_header(stub), encoded)

    def test_rejects_other_layouts(self):
        with self.assertRaisesRegex(ValueError, "pinned CD"):
            retail_cd.reconstruct(pe_image())

    def test_cd_link_and_changed_raw_padding(self):
        root = Path(retail_cd.__file__).resolve().parents[2]
        linked = root / "build/exelink/pin-cd/image.exe"
        reference = root / "orig/gamemd.exe"
        if not (linked.is_file() and reference.is_file()):
            self.skipTest("requires the CD reference and pin-cd link")
        expected = reference.read_bytes()
        if hashlib.sha256(expected).hexdigest() != retail_cd.RETAIL_SHA256:
            self.skipTest("the installed reference is another edition")
        image = linked.read_bytes()
        self.assertEqual(retail_cd.reconstruct(image), expected)
        changed = bytearray(image)
        changed[-1] ^= 1
        with self.assertRaisesRegex(ValueError, "whole-file SHA-256"):
            retail_cd.reconstruct(bytes(changed))
