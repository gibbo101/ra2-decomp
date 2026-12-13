# SPDX-License-Identifier: MIT
"""Synthetic checks for the AlphaShape tail and shared rotation scale."""
from pathlib import Path
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import ALIGN, CLASS_STATIC, ObjectWriter, REL_DIR32, SCN_CNT_INITIALIZED_DATA, SCN_MEM_READ, section_alignment
from native_alphashape import TILE_MASK, VECTOR, stage
from native_readonly_literals import ANIM_SCALE, BOUNCE_SCALE, SHARED
from place_reconstructed import Object


class AlphaShapeTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.out = Path(folder.name)
        self.paths = [self.out / name for name in ("alphashp.obj", "anim.obj", "bounce.obj")]
        mask = bytes(16) + b"M" * 1801
        flags = SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ
        writer = ObjectWriter()
        writer.sections.append((".rdata", flags | ALIGN[8], mask, [], False))
        writer.add_code_comdat(["_vector"], 32, section=".rdata", align=4, interior_labels=[(VECTOR, 4)])
        obj = Object(writer.build())
        obj.add_symbol(TILE_MASK, 16, 1, 0, CLASS_STATIC)
        self.paths[0].write_bytes(obj.build())

        scale = struct.pack("<f", 0.5)
        self.retail = {0x007E2B10: mask, 0x007E322C: struct.pack("<II", 254, 254), 0x007E3560: scale}
        function, sites = SHARED[0][6:8]
        start = sites[0] - 2
        self.rows = [{"symbol": function, "address": start}]
        for path, name in zip(self.paths[1:], (ANIM_SCALE, BOUNCE_SCALE)):
            writer = ObjectWriter()
            writer.add_code_comdat([name], 4, section=".rdata", align=4, fill=scale)
            if name == BOUNCE_SCALE:
                for site in sites:
                    self.retail[site - 2] = b"\xd8\x0d" + struct.pack("<I", 0x007E3560) + bytes(2)
                code = bytearray(sites[-1] - start + 6)
                for site in sites:
                    code[site - start - 2:site - start] = b"\xd8\x0d"
                writer.add_code_comdat([function], len(code), fill=code,
                                       relocs=[(site - start, name, REL_DIR32) for site in sites])
            obj = Object(writer.build())
            struct.pack_into("<H", obj.records[obj.externals[name].index], 14, 0)
            path.write_bytes(obj.build())

    def run_stage(self, paths):
        return stage(paths, self.out, self.rows, lambda a, n: self.retail[a][:n])

    def test_aligned_pair_and_shared_scale_are_staged_together(self):
        paths = self.run_stage(self.paths)
        raw = paths[0].read_bytes()
        alpha, anim, bounce = (Object(p.read_bytes()) for p in paths)
        self.assertEqual(alpha.coff.sections[1].data, struct.pack("<II", 254, 254))
        self.assertEqual(section_alignment(raw, 2), 4)
        self.assertEqual(alpha.externals[VECTOR].section, 3)
        self.assertEqual(anim.externals[BOUNCE_SCALE].section, anim.externals[ANIM_SCALE].section)
        self.assertEqual(bounce.externals[BOUNCE_SCALE].section, 0)
        self.assertEqual(self.run_stage(paths), paths)

    def test_changed_mask_pair_or_operand_leaves_every_object_alone(self):
        for address in (0x007E2B10, 0x007E322C, 0x004398C8 - 2):
            with self.subTest(address=address):
                old = self.retail[address]
                self.retail[address] = bytes(len(old))
                self.assertEqual(self.run_stage(self.paths), self.paths)
                self.retail[address] = old

    def test_another_owner_prevents_sharing(self):
        other = self.out / "other.obj"
        other.write_bytes(self.paths[2].read_bytes())
        paths = self.paths + [other]
        self.assertEqual(self.run_stage(paths), paths)
