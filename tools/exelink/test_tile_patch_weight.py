# SPDX-License-Identifier: MIT
from pathlib import Path
from tempfile import TemporaryDirectory
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import ObjectWriter, REL_DIR32
from native_readonly_literals import (POOLED_FIVE, SPREAD_LAND, TILE_PATCH_STORAGE,
                                     TILE_PATCH_USERS, TILE_PATCH_WEIGHT, incoming, stage_tile_patch_weight)
from place_reconstructed import Object


class TilePatchWeightTests(unittest.TestCase):
    def test_tile_patch_binding_with_only_mapgen_present(self):
        writer = ObjectWriter()
        five = struct.pack("<d", 5.0)
        for name in (POOLED_FIVE, TILE_PATCH_WEIGHT):
            writer.sections.append((".rdata", 0x40400040, five, [name], False, ()))
        instruction = b"\xdc\x0d" + bytes(4) + b"\x8b\xc8"
        retail = {TILE_PATCH_STORAGE: five}
        rows = []
        for function, operand in (*TILE_PATCH_USERS, (SPREAD_LAND, 0x0059C213)):
            target = POOLED_FIVE if function == SPREAD_LAND else TILE_PATCH_WEIGHT
            writer.add_code_comdat([function], len(instruction), fill=instruction, relocs=[(2, target, REL_DIR32)])
            rows.append({"symbol": function, "address": operand - 2})
            retail[operand - 2] = instruction[:2] + struct.pack("<I", TILE_PATCH_STORAGE) + instruction[6:]

        obj = Object(writer.build())
        for name in (POOLED_FIVE, TILE_PATCH_WEIGHT):
            # ObjectWriter's external labels default to function type.
            struct.pack_into("<H", obj.records[obj.externals[name].index], 14, 0)
        with TemporaryDirectory() as tmp:
            out = Path(tmp)
            source = out / "mapgen.obj"
            source.write_bytes(obj.build())

            def read(address, size):
                return retail[address][:size]

            result, = stage_tile_patch_weight([source], out, rows, read)
            staged = Object(result.read_bytes())
            self.assertEqual(len(incoming(staged, TILE_PATCH_WEIGHT)), 3)
            self.assertFalse(incoming(staged, POOLED_FIVE))
            self.assertEqual(stage_tile_patch_weight([result], out, rows, read), [result])
            retail[0x0059C211] = bytes(len(instruction))
            self.assertEqual(stage_tile_patch_weight([source], out, rows, read), [source])
