# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32
from native_rtti import COMPILED_ENDS, RUNS, descriptors, verified_order


class IniDropShipTests(unittest.TestCase):
    def test_complete_descriptor_runs_require_a_known_input_extent(self):
        vectors = [f".?AV?{kind}@PAU{effect}@@@@"
                   for effect in ("CrossDissolveEffect", "ButtonFadeEffect")
                   for kind in ("$VectorClass", "$DynamicVectorClass")]
        ini = [".?AV?$List@PAUINIEntry@INIClass@@@@", ".?AV?$Node@PAUINIEntry@INIClass@@@@",
               ".?AUINIEntry@INIClass@@", ".?AV?$Node@PAUINISection@INIClass@@@@", ".?AUINISection@INIClass@@"]
        # Keep the former DropShip layout as a fixture for the three-byte tail
        # difference. Its live object no longer needs descriptor reordering.
        cases = (
            ("ini.obj", ini, (3, 4, 0, 1, 2), RUNS["ini.obj"], COMPILED_ENDS["ini.obj"]),
            ("dropship.obj", vectors, (2, 3, 0, 1), (0x008203A8, 0x00820491), (0x00820494,)),
        )
        for owner, types, emitted, (start, end), compiled_ends in cases:
            with self.subTest(owner=owner):
                writer = ObjectWriter()
                retail = bytearray()
                for body in types:
                    retail.extend(bytes(-len(retail) % 8))
                    retail.extend(bytes.fromhex("94957f00") + bytes(4) + body.encode() + b"\0")
                self.assertEqual(len(retail), end - start)
                for index in emitted:
                    body = types[index]
                    writer.sections.append((".data", 0xC0400040, bytes(8) + body.encode() + b"\0",
                                            ["??_R0" + body[1:] + "@8"], True,
                                            [(0, "??_7type_info@@6B@", REL_DIR32)]))
                raw = writer.build()
                obj = CoffObject(raw)
                found = descriptors(raw, obj)

                def order(earlier, ends):
                    return verified_order(raw, obj, found, earlier, start, end,
                                          lambda a, n: retail[a - start:a - start + n], compiled_ends=ends)

                expected = [emitted.index(i) + 1 for i in range(len(types))]
                self.assertEqual(order({}, compiled_ends), expected)
                self.assertEqual(order({}, ()), [])
                self.assertEqual(order({next(iter(found)): b""}, compiled_ends), [])
                retail[12] ^= 1
                self.assertEqual(order({}, compiled_ends), [])
