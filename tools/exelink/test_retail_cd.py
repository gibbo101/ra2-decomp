# SPDX-License-Identifier: MIT
"""Retail envelope regressions. The end-to-end case also runs when a CD link is present."""
import hashlib
import struct
import sys
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pefile

import retail_cd
from test_verify_vtable import pe_image


def native_debug_image(end=retail_cd.MAPPED_END):
    """Make a PE with a fixed raw extent and three ordered LINK streams."""
    image = bytearray(pe_image()[:0x200])
    image.extend(bytes(end - len(image)))
    opt = 0x80 + 24
    section = opt + 224
    struct.pack_into("<I", image, opt + 92, 16)
    struct.pack_into("<II", image, opt + 96 + 6 * 8, 0x1008, 84)
    struct.pack_into("<IIII", image, section + 8, end - 0x1000, 0x1000, end - 0x1000, 0x1000)
    image[0x1000:0x1008] = b"contents"
    image[end - 1] = 0xAB
    width = len(retail_cd.MISC_TRAILER)
    streams = ((4, struct.pack("<II264s", 1, width, b"\0strict.exe")),
               (3, bytes(16)), (2, b"NB11" + bytes(12)))
    for i, (kind, stream) in enumerate(streams):
        retail_cd.DEBUG_ENTRY.pack_into(image, 0x1008 + i * 28, 0, 0, 0, 0,
                                        kind, len(stream), 0, len(image))
        image.extend(stream)
    return bytes(image)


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

    def test_native_debug_strip_preserves_program_bytes_and_padding(self):
        image = native_debug_image()
        result = retail_cd.reconstruct_metadata(image, native=True)
        end = retail_cd.MAPPED_END
        self.assertEqual(result[0x1000:0x1008], image[0x1000:0x1008])
        self.assertEqual(result[0x105c:end], image[0x105c:end])
        self.assertEqual(result[end:], retail_cd.MISC_TRAILER)
        with pefile.PE(data=result, fast_load=True) as pe:
            debug = pe.OPTIONAL_HEADER.DATA_DIRECTORY[6]
            self.assertEqual((debug.VirtualAddress, debug.Size), (0x1008, 28))
            self.assertTrue(pe.FILE_HEADER.Characteristics & 0x0200)
            self.assertEqual(pe.FILE_HEADER.TimeDateStamp, retail_cd.TIMESTAMP)
        fpo = retail_cd.DEBUG_ENTRY.unpack_from(result, 0x1008 + 28)
        self.assertEqual(fpo[4:], (3, 310320, 0, end + 272))
        with self.assertRaisesRegex(ValueError, "whole-file SHA-256"):
            retail_cd.reconstruct(image, native=True)

    def test_comparison_includes_padding_after_stripping_native_debug_streams(self):
        native = bytearray(native_debug_image())
        section = 0x80 + 24 + 224
        struct.pack_into("<I", native, section + 8, 0x100)
        reference = retail_cd.reconstruct_metadata(native, native=True)
        with patch.object(retail_cd, "RETAIL_SHA256", hashlib.sha256(reference).hexdigest()):
            self.assertEqual(retail_cd.reconstruct(native, native=True, reference=reference), reference)
            native[0x1000] ^= 1
            native[retail_cd.MAPPED_END - 1] ^= 1
            struct.pack_into("<I", native, section + 8, 0x108)
            with self.assertRaisesRegex(ValueError, "whole-file SHA-256") as error:
                retail_cd.reconstruct(native, native=True, reference=reference)
        message = str(error.exception)
        self.assertIn("3 differing file bytes", message)
        self.assertIn("headers: differing bytes 1", message)
        self.assertIn(".rdata: differing bytes 1, first file offset 0x1000", message)
        self.assertIn(".rdata padding: differing bytes 1", message)
        self.assertIn(".rdata virtual size: 264 (CD 256)", message)

    def test_comparison_aligns_sections_of_another_extent(self):
        reference = retail_cd.reconstruct_metadata(native_debug_image(), native=True)
        shorter = native_debug_image(retail_cd.MAPPED_END - 0x1000)
        with self.assertRaisesRegex(ValueError, "expected the native CD 1.001 section layout"):
            retail_cd.reconstruct(shorter, native=True)
        with patch.object(retail_cd, "RETAIL_SHA256", hashlib.sha256(reference).hexdigest()):
            with self.assertRaisesRegex(ValueError, "whole-file SHA-256") as error:
                retail_cd.reconstruct(shorter, native=True, reference=reference)
        message = str(error.exception)
        self.assertIn(".rdata virtual size", message)
        self.assertIn(".rdata.SizeOfRawData", message)
        self.assertNotIn("trailer", message)
        self.assertIn("4102 differing file bytes", message)
        self.assertIn(".rdata: differing bytes 4100, first file offset 0x1021", message)

    def test_address_bytes_counts_only_bytes_of_differing_addresses(self):
        expected = struct.pack("<IIB", 0x00812000, 0x00001234, 7)
        actual = struct.pack("<IIB", 0x00812010, 0x00001235, 8)
        self.assertEqual(retail_cd.address_bytes(actual, expected, 0x00800000, 0x00900000), 1)

    def test_comparison_rejects_a_different_edition(self):
        with self.assertRaisesRegex(ValueError, "original CD 1.001"):
            retail_cd.reconstruct(native_debug_image(), native=True, reference=b"another build")

    def test_native_strip_rejects_an_unaccounted_trailer(self):
        with self.assertRaisesRegex(ValueError, "unexpected bytes after"):
            retail_cd.reconstruct_metadata(native_debug_image() + b"extra", native=True)

    def test_native_strip_rejects_a_moved_stream(self):
        image = bytearray(native_debug_image())
        struct.pack_into("<I", image, 0x1008 + 28 + 24, retail_cd.MAPPED_END)
        with self.assertRaisesRegex(ValueError, "unexpected LINK debug stream descriptor"):
            retail_cd.reconstruct_metadata(image, native=True)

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
