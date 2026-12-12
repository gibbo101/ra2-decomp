# SPDX-License-Identifier: MIT
import struct
import tempfile
import unittest
from pathlib import Path

from coffgen import CLASS_STATIC, ObjectWriter, REL_DIR32
from native_shared_range import (HUNDREDTH, HUNDREDTH_ADDRESS, HUNDREDTH_USERS, LOCAL_HUNDREDTH,
                                 RANGE, SHARED_RANGE, WAVE_RANGE, stage)
from place_reconstructed import Object


class SharedRangeTests(unittest.TestCase):
    def test_verified_techno_operands_and_wave_range(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            rows = [{"address": 0x0053CA30, "symbol": "_$E127"},
                    {"address": 0x00704E40, "symbol": "_draw_link"}]
            data = struct.pack("<d", 512.0)
            target = struct.pack("<I", WAVE_RANGE)
            ion = ObjectWriter()
            ion.sections.append((".rdata", 0x40400040, data, ["_WaveRange"], False, ()))
            ion.add_code_comdat(["_$E127"], 6, fill=0, relocs=[(2, "_WaveRange", REL_DIR32)])
            entry = ion.sections[-1]
            ion.sections[-1] = (*entry[:2], b"\xdd\x05" + bytes(4), *entry[3:])
            techno = ObjectWriter()
            small = struct.pack("<f", 0.01)
            techno.sections.append((".rdata", 0x40301040, small, [HUNDREDTH], True, ()))
            for start, address in HUNDREDTH_USERS:
                label = "_fn_%08X" % start
                rows.append({"address": start, "symbol": label})
                offset = address - start
                techno.add_code_comdat([label], offset + 6, fill=0, relocs=[(offset, HUNDREDTH, REL_DIR32)])
            techno.sections.append((".rdata", 0x40401040, data, [RANGE], True, ()))
            techno.add_code_comdat(["_draw_link"], 724, fill=0, relocs=[(0x2CE, RANGE, REL_DIR32)])
            paths = [root / "ionblast.obj", root / "techno.obj"]
            for writer, name, dest in zip((ion, techno), ("_WaveRange", RANGE), paths):
                obj = Object(writer.build())
                sym = obj.externals[name]
                struct.pack_into("<H", obj.records[sym.index], 14, 0)
                if name == "_WaveRange":
                    obj.records[sym.index][16] = CLASS_STATIC
                else:
                    struct.pack_into("<H", obj.records[obj.externals[HUNDREDTH].index], 14, 0)
                dest.write_bytes(obj.build())
            retail = {(WAVE_RANGE, 8): data, (0x0053CA30, 6): b"\xdd\x05" + target,
                      (0x0070510C, 8): bytes(2) + target + bytes(2)}
            retail[HUNDREDTH_ADDRESS, 4] = small
            for _, address in HUNDREDTH_USERS:
                retail[address - 2, 8] = bytes(2) + struct.pack("<I", HUNDREDTH_ADDRESS) + bytes(2)
            read = lambda address, width: retail.get((address, width), bytes(width))
            result = stage(paths, root, rows, read)
            self.assertNotEqual(paths, result)
            owner, user = (Object(p.read_bytes()) for p in result)
            self.assertGreater(owner.externals[SHARED_RANGE].section, 0)
            self.assertEqual(user.externals[SHARED_RANGE].section, 0)
            self.assertNotIn(HUNDREDTH, user.externals)
            self.assertGreater(user.externals[LOCAL_HUNDREDTH].section, 0)
            self.assertEqual(result, stage(result, root, rows, read))
            for key, value in retail.items():
                retail[key] = bytes(len(value))
                self.assertEqual(paths, stage(paths, root, rows, read))
                retail[key] = value
