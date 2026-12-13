# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32
from native_rtti import COMPILED_ENDS, RUNS, coopcamp_prefix, descriptors, verified_order


class CoopCampRTTITests(unittest.TestCase):
    def test_coopcamp_vector_pairs_precede_campaign_strings(self):
        start, end = RUNS["coopcamp.obj"]
        names = [".?AV?$" + kind + "@" + element + "@@"
                 for element in ("PAD", "PAV?$DynamicVectorClass@PAD@@")
                 for kind in ("VectorClass", "DynamicVectorClass")]
        retail = bytearray()
        for name in names:
            retail.extend(bytes(-len(retail) % 8))
            retail.extend(bytes.fromhex("94957f00") + bytes(4) + name.encode() + b"\0")
        self.assertEqual(start + len(retail), end)
        writer = ObjectWriter()
        for index in [2, 3, 0, 1]:
            name = names[index]
            writer.sections.append((".data", 0xC0400040, bytes(8) + name.encode() + b"\0",
                                    ["??_R0" + name[1:] + "@8"], True,
                                    [(0, "??_7type_info@@6B@", REL_DIR32)]))
        raw = writer.build()
        obj = CoffObject(raw)
        read = lambda va, size: retail[va - start:va - start + size]
        args = (raw, obj, descriptors(raw, obj), {}, start, end, read)
        self.assertEqual(verified_order(*args), [])
        ends = COMPILED_ENDS["coopcamp.obj"]
        self.assertEqual(verified_order(*args, compiled_ends=ends), [3, 4, 1, 2])
        args[3]["??_R0" + names[0][1:] + "@8"] = b""
        self.assertEqual(verified_order(*args, compiled_ends=ends), [])

    def test_coopcamp_requires_the_retail_cell_and_const_contributions(self):
        def read(address, size):
            return bytes([address & 0xff]) * size

        def write(path, start, size, pointers):
            writer = ObjectWriter()
            data = bytes(pointers) + read(start + pointers, size - pointers)
            refs = [(i, "name", REL_DIR32) for i in range(0, pointers, 4)]
            writer.sections.append((".data", 0xC0300040, data, [], False, refs))
            path.write_bytes(writer.build())

        with TemporaryDirectory() as folder:
            cell, conquer, const = [Path(folder) / name for name in ("cell.obj", "conquer.obj", "const.obj")]
            write(cell, 0x81C900, 1136, 0)
            write(conquer, 0x81D4E0, 8, 0)
            write(const, 0x81DA28, 252, 100)
            self.assertTrue(coopcamp_prefix([cell, conquer, const], read))
            self.assertFalse(coopcamp_prefix([cell, const], read))
            write(cell, 0x81C900, 1084, 0)
            self.assertFalse(coopcamp_prefix([cell, conquer, const], read))
