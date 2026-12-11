# SPDX-License-Identifier: MIT
import contextlib
import io
from pathlib import Path
import struct
import tempfile
import unittest

import score_address_moves as moves
from test_verify_vtable import pe_image


def witness(entries):
    image = bytearray(pe_image())
    page = 0x1000
    block = struct.pack("<II", page, 8 + 2 * len(entries)) + struct.pack(f"<{len(entries)}H", *entries)
    struct.pack_into("<H", image, 0x86, 2)
    image[0x178:0x180] = b".text\0\0\0"
    struct.pack_into("<I", image, 0x98 + 92, 16)
    struct.pack_into("<II", image, 0x98 + 136, 0x2000, len(block))
    struct.pack_into("<8sIIII", image, 0x178 + 40, b".reloc", len(block), 0x2000, len(block), len(image))
    return image + block


class ScoreAddressMoves(unittest.TestCase):
    def test_counts_gross_changes_and_keeps_address_looking_constant_out(self):
        image = witness([0x3000, 0])
        _, start, native = moves.code(image)
        sites = moves.operand_sites(image, start, len(native))
        self.assertEqual(sites, {start})
        retail = struct.pack("<II", 0x411001, 0x401000)
        change = (start, 0x401000, 0x411002)
        self.assertEqual(moves.score([change], sites, start, native, retail), (1, 0))
        self.assertEqual(moves.score([(start, 0x401000, 0x501101)], sites, start, native, retail), (1, 1))
        for plan in [[(start+4, 0x401004, 1)], [change, change], [(start, 0, 1)], [(start, 0x401000, -1)]]:
            with self.assertRaises(ValueError):
                moves.score(plan, sites, start, native, retail)

    def test_cli_scores_each_plan_against_the_same_image_and_rejects_stale_code(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            native = witness([0x3000, 0])
            retail = bytearray(native)
            struct.pack_into("<I", retail, 0x200, 0x401010)
            for name, payload in [("fixed", native), ("relocatable", native), ("retail", retail)]:
                (folder / name).write_bytes(payload)
            (folder / "one.csv").write_text("site,before,after\n0x401000,0x401000,0x401010\n")
            (folder / "two.csv").write_text("site,before,after\n")
            args = [str(folder / name) for name in ("fixed", "relocatable", "retail", "one.csv", "two.csv")]
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                moves.main(args)
            self.assertIn("one.csv: recovered 1, lost 0, predicted differing .text bytes 0", out.getvalue())
            self.assertIn("two.csv: recovered 0, lost 0, predicted differing .text bytes 1", out.getvalue())

            (folder / "relocatable").write_bytes(retail)
            with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
                moves.main(args)

    def test_rejects_malformed_or_ambiguous_witness(self):
        for entries in [[0x3000, 0x3002], [0x3006], [0x4000]]:
            with self.assertRaises(moves.VerifyError):
                moves.operand_sites(witness(entries), 0x401000, 8)
        bad = witness([0x3000, 0])
        struct.pack_into("<I", bad, len(bad)-8, 6)
        with self.assertRaises(moves.VerifyError):
            moves.operand_sites(bad, 0x401000, 8)
