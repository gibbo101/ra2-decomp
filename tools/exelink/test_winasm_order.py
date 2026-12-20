# SPDX-License-Identifier: MIT
"""WinASM alignment and native assembly inputs."""

from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, ObjectWriter, REL_DIR32, SCN_LNK_COMDAT, section_alignment, set_alignment
from comdatize import comdatize
from implib import DATA_RW4, _coff, _Names, _sym
from test_comdatize import grouped_object
import winasm_order
from winasm_order import align_code, split_voxel_tail


def archive(*, reverse=False, cross_reference=False):
    names = _Names()
    names.table.extend(b".text$mmx\0")
    keys = ["_Adjust_Color_565", "_MMX_Brighten_Color_565", "_Draw_Voxel_Regular_UNUSED_ASM", "__Int3"]
    if reverse:
        keys[-2:] = reversed(keys[-2:])
    sections = [(".data", DATA_RW4, b"data", [])]
    symbols = [_sym(names, key, 0, index, CLASS_EXTERNAL) for index, key in enumerate(keys, 2)]
    symbols.append(_sym(names, "_extern", 0, 0, CLASS_EXTERNAL))
    for i in range(4):
        relocs = [(0, 0 if cross_reference else 4, REL_DIR32)] if i == 2 else []
        sections.append(("/4", 0x60500020, bytes([i]) * 4, relocs))
    return _coff(sections, symbols, names.table)


class WinasmOrderTests(unittest.TestCase):
    def test_split_preserves_mmx_code_and_external_relocations(self):
        raw = archive()
        original = CoffObject(raw)
        first, last = map(CoffObject, split_voxel_tail(raw))
        self.assertEqual(first.sections[0].data, b"data")
        self.assertEqual([s.data for s in first.sections[1:]], [s.data for s in original.sections[1:3]])
        self.assertEqual([s.data for s in last.sections], [s.data for s in original.sections[3:]])
        for s in first.sections[1:] + last.sections:
            self.assertEqual(s.name, ".text$mmx")
            self.assertFalse(s.flags & SCN_LNK_COMDAT)
        reloc, = last.sections[0].relocs
        self.assertEqual(last.by_index[reloc.symbol].name, "_extern")
        self.assertEqual([s.name for s in last.symbols if s.section > 0],
                         ["_Draw_Voxel_Regular_UNUSED_ASM", "__Int3"])

    def test_native_staging_keeps_the_cache_and_uses_plain_inputs(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            original = root / "src/winasm.obj"
            rebuilt = root / "src/ra2asm/winasm.obj"
            rebuilt.parent.mkdir(parents=True)
            original.write_bytes(archive())
            rebuilt.write_bytes(b"rebuilt")
            rows = [{"symbol": key, "source": "src/ra2asm/winasm.asm" if key == winasm_order.MMX_VOXEL
                     else "src/winasm.asm", "address": 0} for key in winasm_order.MMX_ENTRIES]
            with (patch.object(winasm_order.paths, "RETAIL", original),
                  patch.object(winasm_order, "Retail"),
                  patch.object(winasm_order, "COLOUR_ENDS", {}),
                  patch.object(winasm_order, "align_code", side_effect=lambda raw, *args: raw)):
                inputs = winasm_order.stage([original, rebuilt], root, root / "out", rows)
            first, middle, last = inputs
            self.assertEqual(middle.read_bytes(), b"rebuilt")
            self.assertEqual((first.read_bytes(), last.read_bytes()), split_voxel_tail(archive()))
            self.assertEqual(original.read_bytes(), archive())
            self.assertEqual(rebuilt.read_bytes(), b"rebuilt")
            self.assertEqual([p.name for p in inputs], ["winasm.obj"] * 3)

    def test_stale_int3_order_requires_a_rebuild(self):
        with self.assertRaisesRegex(ValueError, "rebuild"):
            split_voxel_tail(archive(reverse=True))

    def test_split_rejects_references_across_the_boundary(self):
        with self.assertRaisesRegex(ValueError, "reference to retired symbol"):
            split_voxel_tail(archive(cross_reference=True))

    def test_line_buffers_use_staged_code_and_only_commit_after_both_neighbours_match(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            prev, audio, source = (root / name for name in ("soscodec.obj", "vqa_sos.obj", "winasm.obj"))
            objects = [prev, audio, source]
            code = _coff([(".data", DATA_RW4, bytes(12), [])], [])
            table = _coff([(".data", DATA_RW4, bytes(9056), [])], [])
            staged = {source: code, prev: _coff([(".data", DATA_RW4, bytes(9060), [])], [])}

            def place():
                return winasm_order.move_line_buffers(objects, source, staged, lambda _, size: bytes(size), [])

            with patch.object(winasm_order, "space_tables", return_value=b"expanded") as expand:
                audio.write_bytes(code)
                self.assertEqual(place(), objects)
                self.assertEqual(staged[source], code)
                self.assertNotIn(audio, staged)
                audio.write_bytes(table)
                self.assertEqual(place(), [prev, source, audio])
                self.assertIs(expand.call_args.args[0], code)
                self.assertEqual(staged[source], b"expanded")
                self.assertEqual(staged[audio], set_alignment(table, 1, 16))
                self.assertEqual(audio.read_bytes(), table)
                self.assertEqual(list(root.iterdir()), [audio])

    def test_keeps_split_alignment_and_checks_code(self):
        raw = set_alignment(comdatize(grouped_object(b"\xc3"))[0], 2, 8)
        self.assertIs(align_code(raw, "_routine", 0x200, None, lambda a, n: b"\xc3"), raw)
        with self.assertRaisesRegex(ValueError, "code extent"):
            align_code(raw, "_routine", 0x200, None, lambda a, n: b"\xcc")
        with self.assertRaisesRegex(ValueError, "invalid alignment"):
            align_code(raw, "_routine", 0x204, None, lambda a, n: b"\xc3")

    def test_page_alignment_is_limited_by_the_group_address(self):
        raw = set_alignment(comdatize(grouped_object(b"\xc3"))[0], 2, 4096)
        for address, expected in [(0x7DE200, 512), (0x7DF7C0, 64), (0x7E0001, 1), (0x800000, 4096)]:
            staged = align_code(raw, "_routine", address, None, lambda a, n: b"\xc3")
            self.assertEqual(staged, set_alignment(raw, 2, expected))

    def test_vqa_split_is_aligned_before_runtime_staging(self):
        entry = "_OLD_VQA_LCW_Uncompress"
        writer = ObjectWriter()
        writer.add_code_comdat([entry], 1, align=2, fill=b"\xc3")
        raw = writer.build()
        staged = align_code(raw, entry, 0x7C8110, 16, lambda a, n: b"\xc3")
        self.assertEqual(staged, set_alignment(raw, 1, 16))
        with self.assertRaisesRegex(ValueError, "split VQA"):
            align_code(staged, entry, 0x7C8110, 16, lambda a, n: b"\xc3")

    def test_stale_voxel_object_would_align_the_import_run(self):
        from coffgen import rename_symbols

        entry = "_Draw_Voxel_Regular_Normals_ASM"
        raw, _ = rename_symbols(comdatize(grouped_object())[0], {"_routine": entry})
        with self.assertRaisesRegex(ValueError, "rebuild"):
            align_code(raw, entry, 0x7DF7C0, None, lambda a, n: bytes(n))

    def test_alignment_preserves_the_mmx_section_name(self):
        raw = grouped_object(b"\xc3").replace(b"_routine", b"__Int3\0\0")
        staged = align_code(comdatize(raw)[0], "__Int3", 0, 16, lambda a, n: b"\xc3")
        self.assertEqual(CoffObject(staged).sections[1].name, ".text$mmx")
        self.assertEqual(section_alignment(staged, 2), 16)

    def test_plain_mmx_stays_plain(self):
        raw = grouped_object(b"\xc3").replace(b"_routine", b"__Int3\0\0")
        self.assertEqual(align_code(raw, "__Int3", 0, 16, lambda a, n: b"\xc3"), raw)

    def test_plain_alignment_needs_adjacent_inputs_and_linker_padding(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "src").mkdir()
            a, b = [root / "src" / name for name in ("a.obj", "b.obj")]
            writer = ObjectWriter()
            writer.add_code_comdat(["first"], 6, align=4)
            a.write_bytes(writer.build())
            writer = ObjectWriter()
            writer.add_code_comdat(["second"], 15, align=4)
            writer.add_code_comdat(["third"], 3, align=1)
            b.write_bytes(writer.build())
            rows = {"first": {"source": "src/a.asm", "address": 0x100},
                    "second": {"source": "src/b.asm", "address": 0x110},
                    "third": {"source": "src/b.asm", "address": 0x120}}

            def gaps(inputs, fill=b"\xcc"):
                return list(winasm_order.plain_code_alignments(inputs, root, rows, lambda a, n: fill * n))

            self.assertEqual(gaps([a, b]), [("second", 16), ("third", 16)])
            self.assertEqual(gaps([a, root / "other.obj", b]), [("third", 16)])
            with self.assertRaisesRegex(ValueError, "unexpected code padding"):
                gaps([a, b], b"\x90")
            rows["first"]["address"] = 0x108  # The existing four-byte alignment suffices.
            self.assertEqual(gaps([a, b]), [("third", 16)])
            rows["first"]["address"] = 0xf0  # A paragraph cannot account for this gap.
            self.assertEqual(gaps([a, b]), [("third", 16)])
            del rows["second"]
            self.assertEqual(gaps([a, b]), [])

    def test_discards_proved_trailing_masm_alignment_nop(self):
        writer = ObjectWriter()
        fill = bytes.fromhex("8da42400000000")
        writer.add_code_comdat(["_routine"], 8, fill=b"\xc3" + fill)
        retail = b"\xc3" + b"\xcc" * len(fill)

        def read_retail(address, size):
            return retail[address:address + size]

        staged = align_code(writer.build(), "_routine", 0, 16, read_retail, 1, 8)
        self.assertEqual(CoffObject(staged).sections[0].data, b"\xc3")
        wrong = writer.build().replace(fill, b"\x90" * len(fill))
        with self.assertRaisesRegex(ValueError, "unproved assembler fill"):
            align_code(wrong, "_routine", 0, 16, read_retail, 1, 8)
        with self.assertRaisesRegex(ValueError, "unproved assembler fill"):
            align_code(writer.build(), "_routine", 0, 16, lambda a, n: b"\xc3" + fill, 1, 8)
        with self.assertRaisesRegex(ValueError, "invalid code extent"):
            align_code(writer.build(), "_routine", 0, 16, read_retail, 9)

    def test_rejects_a_mismatched_contribution(self):
        writer = ObjectWriter()
        writer.add_code_comdat(["__Int3"], 1, fill=b"\xc3")
        with self.assertRaisesRegex(ValueError, "MMX contribution"):
            align_code(writer.build(), "__Int3", 0, 16, lambda a, n: b"\xc3")
