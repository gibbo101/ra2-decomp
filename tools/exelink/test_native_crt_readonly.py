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

    def test_plain_readonly_prefix_requires_direct_sdk_and_common_layout(self):
        source = Path(__file__).resolve().parents[2] / "data/native_crt_readonly.csv"
        for direct, common, keep, count in ((True, True, False, 56), (True, True, True, 1),
                                            (False, True, False, 0), (True, False, False, 0)):
            with self.subTest(direct=direct, common=common, keep=keep):
                layout = readonly_blocks(source, lambda _, size: bytes(size), direct_sdk=direct,
                                         common_layout=common, root_order="callbacks" if keep else None)
                blocks = sorted((b for lib in layout.values() for group in lib.values() for b in group),
                                key=lambda b: b.address)
                self.assertEqual([b for b in blocks if b.subsection == ".rdata"], blocks[:count])
                self.assertEqual(blocks[0].alignment, 4 if count else 16)

    def test_address_order_keeps_plain_readonly_through_comraise(self):
        source = Path(__file__).resolve().parents[2] / "data/native_crt_readonly.csv"
        layout = readonly_blocks(source, lambda _, size: bytes(size), direct_sdk=True,
                                 common_layout=True, root_order="address")
        blocks = sorted((b for lib in layout.values() for group in lib.values() for b in group),
                        key=lambda b: b.address)
        self.assertEqual([b for b in blocks if b.subsection == ".rdata"], blocks[:264])
        self.assertTrue(blocks[263].member.endswith("comraise.obj"))
        self.assertEqual(blocks[264].subsection, ".rdata$R")
        self.assertTrue(blocks[264].member.endswith("initcon.obj"))
        self.assertEqual([b.section for b in layout["libcmt.lib"][262] if b.address in (0x7F98E4, 0x7F98E8)],
                         [3, 4])

    def test_data_roots_keep_initcon_plain_without_moving_rtti(self):
        source = Path(__file__).resolve().parents[2] / "data/native_crt_readonly.csv"
        layout = readonly_blocks(source, lambda _, size: bytes(size), direct_sdk=True,
                                 common_layout=True, root_order="members")
        blocks = sorted((b for lib in layout.values() for group in lib.values() for b in group),
                        key=lambda b: b.address)
        self.assertEqual([b for b in blocks if b.subsection == ".rdata"], blocks[:266])
        self.assertEqual(blocks[266].subsection, ".rdata$r")

    def test_plain_readonly_block_still_checks_the_archive(self):
        block = BLOCK._replace(subsection=".rdata", alignment=BLOCK.compiled_alignment)
        names = {}
        raw = fixture()
        self.assertEqual(stage_readonly(raw, MEMBER, [block], names, lambda *_: RETAIL), raw)
        self.assertEqual(names, {})
        with self.assertRaisesRegex(ValueError, "payload differs"):
            stage_readonly(raw, MEMBER, [block], {}, lambda *_: bytes(8))

    def test_rejects_different_compiled_data_or_renamed_target(self):
        for raw in (fixture(bytes(4)+b"FAIL"), fixture(target="_other")):
            with self.assertRaisesRegex(ValueError, "unexpected CRT read-only relocations|payload differs"):
                stage_readonly(raw, MEMBER, [BLOCK], {}, lambda *_: RETAIL)

    def test_compare_literals_follow_common_and_precede_map(self):
        source = Path(__file__).resolve().parents[2] / "data/native_crt_readonly.csv"
        blocks = readonly_blocks(source, lambda address, size: bytes(size), root_order="callbacks")["libcmt.lib"]
        common = blocks[601][-1]
        literal, wide = blocks[259][:2]
        table = blocks[262][0]
        self.assertEqual(literal, ReadonlyBlock(r"build\intel\mt_obj\a_cmp.obj", 3,
                                                0x007F98E4, 2, 4, 4, ".rdata$9", ()))
        self.assertEqual(wide, ReadonlyBlock(r"build\intel\mt_obj\a_cmp.obj", 4,
                                             0x007F98E8, 4, 4, 4, ".rdata$9", ()))
        self.assertEqual(common.address + common.size, literal.address)
        self.assertLess(common.subsection, literal.subsection)
        self.assertLess(literal.subsection, table.subsection)
        self.assertEqual(table.address, 0x007F98F0)
        self.assertEqual(table.alignment, table.compiled_alignment)

        members = {259: "a_cmp.obj", 262: "a_map.obj", 319: "w_map.obj"}
        for keep, common, owners in ((True, True, [259]), (True, False, [259]),
                                     (False, True, [262]), (False, False, [262, 319])):
            layout = readonly_blocks(source, lambda address, size: bytes(size),
                                     root_order="callbacks" if keep else None, common_layout=common)
            runtime = layout["libcmt.lib"]
            selected = {i: [b for b in entries if b.subsection == ".rdata$9"]
                        for i, entries in runtime.items()}
            self.assertEqual(sorted(i for i, pair in selected.items() if pair), owners)
            for i in owners:
                self.assertEqual([b[1:] for b in selected[i]], [literal[1:], wide[1:]])
                self.assertTrue(all(b.member.endswith(members[i]) for b in selected[i]))

    def test_rtti_uses_archive_sections_until_extraction_order_diverges(self):
        source = Path(__file__).resolve().parents[2] / "data/native_crt_readonly.csv"
        for keep, expected in ((False, 24), (True, 4)):
            layout = readonly_blocks(source, lambda address, size: bytes(size), root_order="callbacks" if keep else None)
            rtti = [b for archive in layout.values() for entries in archive.values()
                    for b in entries if b.address >= RTTI_START]
            self.assertEqual(len(rtti), 24)
            preserved = [b for b in rtti if b.subsection == ".rdata$r"]
            self.assertEqual(len(preserved), expected)
            if keep:
                self.assertTrue(all(b.member.endswith("typinfo.obj") for b in preserved))

    def test_unmodified_rtti_still_checks_payload(self):
        writer = ObjectWriter()
        writer.sections.append((".rdata$r", 0x40300040, b"RTTI", ["_item"], False))
        raw = writer.build()
        block = ReadonlyBlock(MEMBER, 1, RTTI_START, 4, 4, 4, ".rdata$r", ())
        names = {}
        self.assertEqual(stage_readonly(raw, MEMBER, [block], names, lambda *_: b"RTTI"), raw)
        self.assertEqual(names, {})
        with self.assertRaisesRegex(ValueError, "payload differs"):
            stage_readonly(raw, MEMBER, [block], names, lambda *_: b"FAIL")

    def test_compare_literal_keys_must_match_even_with_the_right_size(self):
        for address, width, key in ((0x007F98E4, 2, "??_C@_01A@?$AA?$AA@"),
                                    (0x007F98E8, 4, "??_C@_13A@?$AA?$AA?$AA?$AA@")):
            block = ReadonlyBlock(r"build\intel\mt_obj\a_cmp.obj", 1, address, width, 4, 4, ".rdata$9", ())
            writer = ObjectWriter()
            writer.sections.append((".rdata", 0x40301040, bytes(width), [key], True, ()))
            raw = writer.build()
            names = {}
            stage_readonly(raw, block.member, [block], names, lambda address, size: bytes(size))
            self.assertEqual(names, {1: ".rdata$9"})
            bad = raw.replace(b"??_C@", b"other")
            with self.assertRaisesRegex(ValueError, "compare literal key"):
                stage_readonly(bad, block.member, [block], {}, lambda address, size: bytes(size))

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
            self.assertEqual(count, 292)
            self.assertEqual(blocks["libcmt.lib"][77][-1].subsection, ".rdata$r")
            copy.write_text(catalogue.replace(",8,4,16,.rdata$0,", ",8,4,8,.rdata$0,", 1),
                            encoding="ascii")
            with self.assertRaisesRegex(ValueError, "alignment gap"):
                readonly_blocks(copy, read_retail)
