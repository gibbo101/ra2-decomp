# SPDX-License-Identifier: MIT
"""Check the native decimal zero split against COFF relocation evidence."""

import struct
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from coffgen import ObjectWriter, REL_DIR32
from native_mapgen_literal import has_copy, LITERAL, MAPGEN_COPY, SITES, stage


def fixture(sites, extra=False):
    writer = ObjectWriter()
    writer.sections.append((".data", 0xC0301040, b"0\0", [LITERAL], True, ()))
    for address, offset in sites:
        relocs = [(offset, LITERAL, REL_DIR32)]
        if extra:
            relocs.append((offset + 4, LITERAL, REL_DIR32))
        writer.add_code_comdat([f"_fn_{address:08X}"], offset + 8, fill=0, relocs=relocs)
    return writer.build()


def retail_bytes(address, size):
    for name, sites in SITES.items():
        target = 0x00822BA4 if name == "gdlgsupp.obj" else 0x0082BFAC
        if address == target and size == 2:
            return b"0\0"
        if size == 4 and address in {a + o for a, o in sites}:
            return struct.pack("<I", target)
    return bytes(size)


class NativeMapGenLiteralTests(unittest.TestCase):
    def test_stage_keeps_early_copy_and_renames_only_verified_users(self):
        with TemporaryDirectory() as tmp:
            files = []
            rows = []
            for name, sites in SITES.items():
                path = Path(tmp) / name
                path.write_bytes(fixture(sites))
                files.append(path)
                rows.extend({"address": address, "symbol": f"_fn_{address:08X}"} for address, _ in sites)
            result = stage(files, tmp, rows, retail_bytes)
            self.assertEqual(result[0], files[0])
            for path in result[1:]:
                self.assertIn(MAPGEN_COPY.encode() + b"\0", path.read_bytes())
            files[-1].write_bytes(fixture(SITES[files[-1].name], extra=True))
            self.assertEqual(stage(files, tmp, rows, retail_bytes), files)

    def test_literal_with_wrong_retail_operand_is_not_split(self):
        sites = SITES["mapgen.obj"]
        entries = {address: f"_fn_{address:08X}" for address, _ in sites}
        self.assertTrue(has_copy(fixture(sites), sites, entries, 0x82BFAC, retail_bytes))
        self.assertFalse(has_copy(fixture(sites), sites, entries, 0x822BA4, retail_bytes))
