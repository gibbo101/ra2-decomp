# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import tempfile
import unittest

from coffgen import ObjectWriter, REL_DIR32, read_symbols
from native_cpu_data import ADDRESS, ARCHIVE, CLASSIFIER, DATA_LABELS, DETECTOR, MODEL, USES, stage
from place_reconstructed import Object


class CPUDataTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.paths = []
        self.retail = {}
        vendor = b"Not available" + bytes(6)
        self.retail[ADDRESS - 4] = bytes(5) + vendor
        obj = ObjectWriter()
        obj.sections.append((".data", 0xC0300040, bytes(4) + vendor, list(DATA_LABELS), False))
        self.write(ARCHIVE, obj, DATA_LABELS)
        for key, symbol, start, sites in USES:
            obj = ObjectWriter()
            if key == CLASSIFIER:
                obj.sections.append((".bss", 0xC0300080, bytes(1), [MODEL], False))
            code = bytearray(max(sites) - start + 6)
            for site in sites:
                offset = site - start
                code[offset - 2:offset + 6] = b"\x8a\x15" + bytes(4) + b"\x84\xd2"
                self.retail[site - 2] = code[offset - 2:offset] + struct.pack("<I", ADDRESS) + code[offset + 4:offset + 6]
            obj.add_code_comdat([symbol], len(code), fill=code,
                                relocs=[(site - start, MODEL, REL_DIR32) for site in sites])
            self.write(key, obj, {MODEL: 0} if key in (CLASSIFIER, DETECTOR) else {})

    def write(self, key, writer, labels):
        data = bytearray(writer.build())
        symbols, = struct.unpack_from("<I", data, 8)
        for index, name, *_ in read_symbols(data):
            if name in labels:
                struct.pack_into("<I", data, symbols + 18 * index + 8, labels[name])
                struct.pack_into("<H", data, symbols + 18 * index + 14, 0)
        path = self.root / key
        path.parent.mkdir(exist_ok=True)
        path.write_bytes(data)
        self.paths.append(path)

    def stage(self):
        return stage(self.paths, self.root, lambda address, width: self.retail[address][:width])

    def test_places_exact_detector_data_with_its_compiled_references(self):
        result = self.stage()
        self.assertNotEqual(result, self.paths)
        archive, _, classifier = [Object(p.read_bytes()) for p in result]
        self.assertEqual(archive.externals[MODEL].value, 4)
        self.assertEqual(archive.externals["_VendorID"].value, 5)
        self.assertEqual(archive.coff.sections[0].data, self.retail[ADDRESS - 4])
        self.assertEqual(classifier.externals[MODEL].section, 0)
        self.assertEqual(classifier.coff.sections[0].data, bytes(1))
        self.assertEqual(result[1], self.root / DETECTOR)

    def test_requires_each_reference_and_the_full_data_record(self):
        for address in (USES[0][3][0] - 2, ADDRESS - 4):
            with self.subTest(address=address):
                original = self.retail[address]
                self.retail[address] = original[:-1] + bytes([original[-1] ^ 1])
                self.assertEqual(self.stage(), self.paths)
                self.retail[address] = original
