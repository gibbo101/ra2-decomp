# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import tempfile
import unittest

from coffgen import CLASS_STATIC, ObjectWriter, read_symbols
from native_empty_strings import BINDINGS, NARROW, NARROW_GLOBAL, WIDE_GLOBAL, WIDE_UI, stage
from place_reconstructed import Object


def bss(labels, width, comdat=False):
    writer = ObjectWriter()
    writer.sections.append((".bss", 0xC0300080 | (0x1000 if comdat else 0),
                            bytes(width), list(labels), comdat))
    raw = bytearray(writer.build())
    struct.pack_into("<I", raw, 40, 0)
    base, = struct.unpack_from("<I", raw, 8)
    for index, name, *_ in read_symbols(raw):
        if name in labels:
            offset = base + 18 * index
            struct.pack_into("<I", raw, offset + 8, labels[name])
            struct.pack_into("<H", raw, offset + 14, 0)
            if name == WIDE_UI:
                raw[offset + 16] = CLASS_STATIC
    return raw


class EmptyStringTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.paths = []
        for owner, content in (("abstype.obj", bss({WIDE_UI: 2}, 6)),
                               ("airctype.obj", bss({NARROW: 0}, 1, comdat=True)),
                               ("globals.obj", bss({NARROW_GLOBAL: 0, WIDE_GLOBAL: 2}, 4))):
            path = self.root / owner
            path.write_bytes(content)
            self.paths.append(path)
        self.placement = {"symbols": [
            (".data", address, width, name, "bss", file)
            for alias, target, owner, address, width in BINDINGS
            for name, file in ((alias, "globals.obj"), (target, owner))]}

    def staged(self):
        return stage(self.paths, self.root, self.placement, lambda va, size: bytes(size))

    def test_reuses_storage_and_preserves_section_sizes(self):
        staged = self.staged()
        self.assertNotEqual(staged, self.paths)
        abstype, airctype, globals_obj = [Object(p.read_bytes()) for p in staged]
        for obj, name, offset in ((abstype, WIDE_GLOBAL, 2), (airctype, NARROW_GLOBAL, 0)):
            self.assertEqual((obj.externals[name].section, obj.externals[name].value), (1, offset))
            self.assertEqual(globals_obj.externals[name].section, 0)
        for before, after in zip(self.paths, staged):
            self.assertEqual(Object(before.read_bytes()).coff.sections, Object(after.read_bytes()).coff.sections)

    def test_requires_the_first_narrow_provider(self):
        earlier = self.root / "earlier.obj"
        earlier.write_bytes(self.paths[1].read_bytes())
        self.paths.insert(0, earlier)
        self.assertEqual(self.staged(), self.paths)

    def test_ambiguous_destination_leaves_both_bindings_alone(self):
        row = list(self.placement["symbols"][-1])
        row[1] += 4
        self.placement["symbols"].append(row)
        self.assertEqual(self.staged(), self.paths)
