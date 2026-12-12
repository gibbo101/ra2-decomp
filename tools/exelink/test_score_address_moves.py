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

            manifest = folder / "functions.csv"
            manifest.write_text("address,size\n0x401000,4\n")
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                moves.main(args + ["--manifest", str(manifest)])
            self.assertIn("exact functions gained 1, lost 0", out.getvalue())
            self.assertIn("exact functions gained 0, lost 0", out.getvalue())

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

    def test_function_changes_use_whole_ranges_and_ignore_alignment(self):
        with tempfile.TemporaryDirectory() as folder:
            manifest = Path(folder) / "manifest.csv"
            manifest.write_text("address,size,symbol\n0x401008,4,b\n0x401000,6,a\n")
            native = bytes(12)
            target = bytes([1, 2, 0, 0, 3]) + bytes(7)
            index = moves.function_index(manifest, 0x401000, native, target)
            changes = {}
            plan = [(0x401000, 0, 513), (0x401004, 0, 0x10003), (0x401008, 0, 1)]
            sites = {site for site, _, _ in plan}
            moves.score(plan[:1], sites, 0x401000, native, target, changes)
            self.assertEqual(moves.function_changes(index, changes), ([], []))
            moves.score(plan[1:], sites, 0x401000, native, target, changes)
            self.assertEqual(moves.function_changes(index, changes), ([0x401000], [0x401008]))
            self.assertEqual(moves.function_changes(index, {}), ([], []))

    def test_invalid_function_ranges(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "manifest.csv"
            for rows in ("", "2,4\n4,2", "1,0", "0,3", "3,7", "1,invalid"):
                path.write_text("address,size\n" + rows)
                with self.assertRaises(ValueError):
                    moves.function_index(path, 1, bytes(8), bytes(8))
