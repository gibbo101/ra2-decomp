# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import ObjectWriter, REL_DIR32, section_alignment
from native_crt_readonly import END, START, RTTI_END, RTTI_START, ReadonlyBlock, readonly_blocks, stage_readonly


MEMBER = "build\\intel\\mt_obj\\typinfo.obj"
BLOCK = ReadonlyBlock(MEMBER, 1, START, 8, 4, 16, ".rdata$0", ((0, "_target"),))
RETAIL = b"\x78\x56\x34\x12DATA"


def fixture(payload=bytes(4)+b"DATA", target="_target"):
    writer = ObjectWriter()
    writer.sections.append((".rdata", 0x40300040, payload, ["_item"], False, [(0, target, REL_DIR32)]))
    return writer.build()


class NativeCrtReadonlyTests(unittest.TestCase):
    def test_stages_alignment_and_keeps_archived_relocations(self):
        raw = fixture()
        names = {}
        result = stage_readonly(raw, MEMBER, [BLOCK], names, lambda *_: RETAIL)
        self.assertEqual(names, {1: ".rdata$0"})
        self.assertEqual(section_alignment(raw, 1), 4)
        self.assertEqual(section_alignment(result, 1), 16)
        self.assertEqual(len(result), len(raw))
        self.assertEqual(result[:56] + result[60:], raw[:56] + raw[60:])

    def test_rejects_different_compiled_data_or_renamed_target(self):
        for raw in (fixture(bytes(4)+b"FAIL"), fixture(target="_other")):
            with self.assertRaisesRegex(ValueError, "unexpected CRT read-only relocations|payload differs"):
                stage_readonly(raw, MEMBER, [BLOCK], {}, lambda *_: RETAIL)

    def test_catalogue_reproduces_only_authenticated_alignment(self):
        source = Path(__file__).resolve().parents[2] / "data/native_crt_readonly.csv"
        with tempfile.TemporaryDirectory() as tmp:
            copy = Path(tmp) / "readonly.csv"
            catalogue = source.read_text("ascii")
            copy.write_text(catalogue, encoding="ascii")
            def read_retail(address, size):
                self.assertTrue(START <= address <= address + size <= END
                                or RTTI_START <= address <= address + size <= RTTI_END)
                return bytes(size)
            blocks = readonly_blocks(copy, read_retail)
            count = sum(len(entries) for archive in blocks.values() for entries in archive.values())
            self.assertEqual(count, 288)
            self.assertEqual(blocks["libcmt.lib"][77][-1].subsection, ".rdata$s")
            copy.write_text(catalogue.replace(",8,4,16,.rdata$0,", ",8,4,8,.rdata$0,", 1),
                            encoding="ascii")
            with self.assertRaisesRegex(ValueError, "alignment gap"):
                readonly_blocks(copy, read_retail)
