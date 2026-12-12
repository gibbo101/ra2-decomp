# SPDX-License-Identifier: MIT
import struct
import tempfile
import unittest
from pathlib import Path

from coffgen import CLASS_STATIC, ObjectWriter, REL_DIR32
from native_techno_literals import COPIES, RANGE, SHARED_RANGE, WAVE_RANGE, stage
from place_reconstructed import Object


class TechnoLiteralTests(unittest.TestCase):
    def test_only_separates_the_verified_operands(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            writers = {name: ObjectWriter() for name in ("ionblast.obj", "techno.obj", "unit.obj")}
            rows = []
            retail = {}
            for owner, key, address, sites in COPIES:
                value = (struct.pack("<d", 512) if key == RANGE else
                         struct.pack("<f", 0.01 if address == 0x007F4E34 else 0.02))
                retail[address, len(value)] = value
                writer = writers[owner]
                writer.sections.append((".rdata", 0x40301040, value, [key], True, ()))
                for start, operand in sites:
                    name = f"fn_{start:x}"
                    rows.append({"address": start, "symbol": name})
                    at = operand - start
                    writer.add_code_comdat([name], at + 6, fill=0, relocs=[(at, key, REL_DIR32)])
                    retail[operand - 2, 8] = bytes(2) + struct.pack("<I", address) + bytes(2)
            init = "_$E127"
            rows.append({"address": 0x0053CA30, "symbol": init})
            writers["ionblast.obj"].sections.append((".rdata", 0x40400040, retail[WAVE_RANGE, 8],
                                                     ["_WaveRange"], False, ()))
            writers["ionblast.obj"].add_code_comdat([init], 6, fill=b"\xdd\x05" + bytes(4),
                                                    relocs=[(2, "_WaveRange", REL_DIR32)])
            retail[0x0053CA30, 6] = b"\xdd\x05" + struct.pack("<I", WAVE_RANGE)
            paths = []
            for owner, writer in writers.items():
                path = root / owner
                obj = Object(writer.build())
                for symbol in obj.externals.values():
                    if symbol.section > 0 and obj.coff.sections[symbol.section - 1].name == ".rdata":
                        struct.pack_into("<H", obj.records[symbol.index], 14, 0)
                if owner == "ionblast.obj":
                    obj.records[obj.externals["_WaveRange"].index][16] = CLASS_STATIC
                path.write_bytes(obj.build())
                paths.append(path)
            retail[0x007F4E34, 8] = retail[0x007F4E34, 4] + retail[0x007F4E38, 4]
            read = lambda address, width: retail.get((address, width), bytes(width))
            result = stage(paths, root, rows, read)
            self.assertNotEqual(result, paths)
            ion, techno, unit = (Object(p.read_bytes()) for p in result)
            self.assertGreater(ion.externals[SHARED_RANGE].section, 0)
            self.assertEqual(techno.externals[SHARED_RANGE].section, 0)
            for owner, key, _, _ in COPIES[:-1]:
                self.assertIn("_Techno_" + key, (techno if owner == "techno.obj" else unit).externals)
            # The same values with a different pool order cannot fill this span.
            retail[0x007F4E34, 8] = retail[0x007F4E38, 4] + retail[0x007F4E34, 4]
            self.assertEqual(stage(paths, root, rows, read), paths)
            retail[0x007F4E34, 8] = retail[0x007F4E34, 4] + retail[0x007F4E38, 4]
            # A retail operand now selects another identical float.
            retail[0x0073B063 - 2, 8] = bytes(8)
            self.assertEqual(stage(paths, root, rows, read), paths)
