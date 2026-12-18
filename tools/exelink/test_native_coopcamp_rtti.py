# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32
from native_rtti import descriptors, verified_order


class CoopCampRTTITests(unittest.TestCase):
    def test_coopcamp_vector_pairs_precede_campaign_strings(self):
        start, end = 0x81F240, 0x81F309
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
        ends = (0x81F30F,)
        self.assertEqual(verified_order(*args, compiled_ends=ends), [3, 4, 1, 2])
        args[3]["??_R0" + names[0][1:] + "@8"] = b""
        self.assertEqual(verified_order(*args, compiled_ends=ends), [])
