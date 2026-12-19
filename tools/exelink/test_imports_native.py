# SPDX-License-Identifier: MIT
"""Check independent descriptor, slot, name-pool and archive ordering."""

from pathlib import Path
from tempfile import TemporaryDirectory
import struct
import unittest
from unittest.mock import patch

from coff import CoffObject
from coffgen import CLASS_WEAK_EXTERNAL, REL_DIR32, WEAK_EXTERN_SEARCH_ALIAS, section_alignment
from crt_ident import archive_members
from imports_native import (Import, Library, canonical_thunk_names, recorded_thunk_groups, slot_object,
                            thunk_library, thunk_object)
from test_data_layout import pe
from link_diag import archive_symbols


NAMED = Import("_Named@4", None, b"Named", 27, 100)
ORDINAL = Import("_Ordinal@0", 41, None, 0, None)
OTHER = Import("_Other@8", None, b"Other", 3, 150)
LAYOUT = [
    Library(b"kernel32.dll", 120, 900, 800, 0, 0, (NAMED, ORDINAL)),
    Library(b"user32.dll", 140, 880, 788, 0, 0, (OTHER,)),
]


class NativeImportTests(unittest.TestCase):
    def test_descriptor_order_is_independent_of_lookup_and_iat_order(self):
        obj = CoffObject(slot_object(LAYOUT))
        desc, null, lookup, iat, pool = obj.sections
        self.assertEqual(desc.name, ".idata$2")
        self.assertEqual(null.data, bytes(20))
        self.assertEqual(pool.name, ".idata$6")
        self.assertTrue(pool.data.startswith(b"\x1b\x00Named\0"))
        self.assertLess(pool.data.index(b"kernel32.dll"), pool.data.index(b"user32.dll"))
        self.assertEqual(list(struct.unpack("<5I", lookup.data)), [0, 0, 0, 0x80000029, 0])
        self.assertEqual(iat.data, lookup.data)
        self.assertEqual([(r.offset, obj.by_index[r.symbol].section, obj.by_index[r.symbol].value) for r in desc.relocs],
                         [(0, 3, 8), (12, 5, 8), (16, 4, 8), (20, 3, 0), (32, 5, 22), (36, 4, 0)])
        self.assertEqual([(s.name, s.value) for s in obj.symbols if s.name.startswith("__native_iat_")],
                         [("__native_iat__Other@8", 0), ("__native_iat__Named@4", 8),
                          ("__native_iat__Ordinal@0", 12)])
        self.assertEqual([r.offset for r in iat.relocs], [0, 8])

    def test_archive_indexes_both_entry_points_but_relocates_to_the_slot_object(self):
        with TemporaryDirectory() as folder:
            path = Path(folder) / "kernel32.lib"
            path.write_bytes(thunk_library(LAYOUT[0]))
            self.assertEqual(archive_symbols(path), {"_Named@4", "__imp__Named@4", "_Ordinal@0", "__imp__Ordinal@0"})
            for (name, member), entry in zip(archive_members(path), LAYOUT[0].entries, strict=True):
                self.assertEqual(name, "kernel32.dll")
                obj = CoffObject(member)
                thunk = obj.sections[0]
                self.assertEqual(thunk.data, b"\xff\x25\0\0\0\0")
                self.assertEqual(section_alignment(member, 1), 2)
                reloc, = thunk.relocs
                alias = next(s for s in obj.symbols if s.name == "__imp_" + entry.symbol)
                symbol_table = struct.unpack_from("<I", member, 8)[0]
                target, kind = struct.unpack_from("<II", member, symbol_table + 18 * (alias.index + 1))
                self.assertEqual(alias.storage, CLASS_WEAK_EXTERNAL)
                self.assertEqual((reloc.offset, reloc.symbol, reloc.type, kind), (2, target, REL_DIR32, WEAK_EXTERN_SEARCH_ALIAS))
                self.assertEqual(obj.by_index[target].name, "__native_iat_" + entry.symbol)

    def test_archive_members_use_their_final_sections_and_keep_both_indexes(self):
        from native_crt import verified_imports

        names = NAMED.symbol, ORDINAL.symbol
        sections = {names[0]: ".text$03", names[1]: ".text$04"}
        thunks = {name: (0x1000 + i * 6, sections[name]) for i, name in enumerate(names)}
        with TemporaryDirectory() as folder:
            path = Path(folder) / "kernel32.lib"
            for group in ((), names):
                with self.subTest(grouped=bool(group)):
                    raw = thunk_library(LAYOUT[0], crt_group=group, sections=sections)
                    path.write_bytes(raw)
                    self.assertEqual(verified_imports([path], thunks), [path])
                    self.assertEqual(path.read_bytes(), raw)
                    self.assertEqual(archive_symbols(path), {*names, *("__imp_" + n for n in names)})
                    emitted = [CoffObject(member).sections[0].name for _, member in archive_members(path)]
                    self.assertEqual(emitted, [".text$03"] if group else [".text$03", ".text$04"])

    def test_reject_missing_misgrouped_and_duplicate_imports(self):
        from native_crt import verified_imports

        sections = {NAMED.symbol: ".text$00", ORDINAL.symbol: ".text$01"}
        thunks = {name: (0x1000 + i * 6, section) for i, (name, section) in enumerate(sections.items())}
        with self.assertRaisesRegex(ValueError, "missing CRT import section"):
            thunk_library(LAYOUT[0], sections={})
        with TemporaryDirectory() as folder:
            path = Path(folder) / "kernel32.lib"
            path.write_bytes(thunk_library(LAYOUT[0]))
            with self.assertRaisesRegex(ValueError, "unexpected CRT import thunk"):
                verified_imports([path], thunks)
            path.write_bytes(thunk_library(LAYOUT[0], sections=sections))
            with self.assertRaisesRegex(ValueError, "layout differs"):
                verified_imports([path, path], thunks)
            with self.assertRaisesRegex(ValueError, "absent from archives"):
                verified_imports([], thunks)

    def test_catalog_keeps_the_program_and_locale_runs_separate(self):
        with TemporaryDirectory() as folder:
            path = Path(folder) / "library.csv"
            path.write_text(
                "address,size,symbol,library,object\n"
                "0x401000,6,_Program,KERNEL32.LIB,KERNEL32.dll\n"
                "0x401006,6,_Another,USER32.LIB,USER32.dll\n"
                "0x40100C,14,_Crt,LIBCMT.LIB,crt.obj\n"
                "0x40101A,6,_Before@0,KERNEL32.LIB,KERNEL32.dll\n"
                "0x401020,6,_IsValidLocale@8,KERNEL32.LIB,KERNEL32.dll\n"
                "0x401026,6,_SetStdHandle@8,KERNEL32.LIB,KERNEL32.dll\n"
                "0x40102C,6,_After@0,KERNEL32.LIB,KERNEL32.dll\n")
            names = tuple(tuple(row["symbol"] for row in group) for group in recorded_thunk_groups(path))
            self.assertEqual(names, (("_Program", "_Another"), ("_IsValidLocale@8", "_SetStdHandle@8")))
            path.write_text(path.read_text().replace("0x401026", "0x401028"))
            with self.assertRaisesRegex(ValueError, "not contiguous"):
                recorded_thunk_groups(path)

    def test_program_thunks_have_separate_keys_and_crt_group_has_interior_labels(self):
        obj = CoffObject(thunk_object([("_Program",), ("_Locale", "_Handle")]))
        definitions = {s.name: (s.section, s.value) for s in obj.symbols if s.section > 0}
        self.assertEqual([len(s.data) for s in obj.sections], [6, 12])
        self.assertEqual([definitions[n] for n in ("_Program", "_Locale", "_Handle")], [(1, 0), (2, 0), (2, 6)])
        self.assertEqual([(r.offset, obj.by_index[r.symbol].name) for r in obj.sections[1].relocs],
                         [(2, "__native_iat__Locale"), (8, "__native_iat__Handle")])

    def test_program_group_keeps_separate_thunks_and_iat_relocations(self):
        from native_crt import PROGRAM_TAIL

        groups = [("_First",), ("_Second",)]
        self.assertEqual([s.name for s in CoffObject(thunk_object(groups)).sections], [".text"] * 2)
        raw = thunk_object(groups, section=PROGRAM_TAIL)
        obj = CoffObject(raw)
        self.assertEqual([s.name for s in obj.sections], [PROGRAM_TAIL] * 2)
        for section, (name,) in zip(obj.sections, groups, strict=True):
            self.assertEqual(section_alignment(raw, section.number), 2)
            reloc, = section.relocs
            self.assertEqual((reloc.offset, reloc.type, obj.by_index[reloc.symbol].name),
                             (2, REL_DIR32, "__native_iat_" + name))

    def test_program_tail_uses_plain_code_or_a_shared_fallback_group(self):
        from coffgen import ObjectWriter, set_section_names
        from native_crt import PROGRAM_TAIL, stage_program_tail

        entry = "_OLD_VQA_LCW_Uncompress"
        rows = [{"symbol": entry, "source": "src/vqa_uncomp.asm", "address": 0x1000}]
        layout = {"tail_start": "0x1008", "thunks": [{"addr": "0x1002", "name": "_First"}]}
        with TemporaryDirectory() as folder, patch("hybrid.Retail") as retail:
            root = Path(folder)
            out = root / "crt"
            out.mkdir()
            writer = ObjectWriter()
            writer.add_code_comdat([entry], 2, align=2)
            assembly = root / "vqa_uncomp.obj"
            assembly.write_bytes(writer.build())
            retail.return_value.fill.return_value = CoffObject(assembly.read_bytes()).sections[0].data
            program = root / "native-program-thunks.obj"
            original = thunk_object([("_First",)], section=PROGRAM_TAIL)
            program.write_bytes(original)
            args = layout, [assembly], [program], out, rows, root / "retail.exe"
            staged, = stage_program_tail(*args)
            self.assertEqual(staged.read_bytes(), set_section_names(assembly.read_bytes(), {1: PROGRAM_TAIL}))
            self.assertEqual(program.read_bytes(), original)
            self.assertFalse((out / program.name).exists())
            program.write_bytes(thunk_object([("_First",)]))
            with self.assertRaisesRegex(ValueError, "program import run"):
                stage_program_tail(*args)

            winasm = root / "ra2asm/winasm.obj"
            winasm.parent.mkdir()
            empty = ObjectWriter()
            empty.sections.append((".text", 0x60500020, b"", [], False))
            winasm.write_bytes(empty.build())
            with self.assertRaisesRegex(ValueError, "archived program imports"):
                stage_program_tail(*args, plain=True)
            args = layout, [assembly, winasm], [], out, rows, root / "retail.exe"
            with self.assertRaisesRegex(ValueError, "noncontiguous program import run"):
                stage_program_tail(dict(layout, thunks=[]), *args[1:], plain=True)
            first, staged = stage_program_tail(*args, plain=True)
            self.assertEqual(first, winasm)
            self.assertEqual(CoffObject(staged.read_bytes()).sections[0].name, ".text")
            self.assertEqual(section_alignment(staged.read_bytes(), 1), 16)
            self.assertEqual(section_alignment(assembly.read_bytes(), 1), 2)
            winasm.write_bytes(assembly.read_bytes())
            with self.assertRaisesRegex(ValueError, "plain WinASM code"):
                stage_program_tail(*args, plain=True)

    def test_recorded_ordinal_jump_resolves_to_its_decorated_name(self):
        code = b"\xff\x25" + struct.pack("<I", 0x400000 + LAYOUT[0].iat_rva + 4)
        groups = ([{"address": "0x401000", "object": "KERNEL32.dll", "symbol": "#41"}],)
        with TemporaryDirectory() as folder:
            path = Path(folder) / "retail.exe"
            image = bytearray(pe([(".text", 0x1000, code)]))
            image[:2] = b"MZ"
            struct.pack_into("<II", image, 0x58 + 32, 0x1000, 0x200)
            struct.pack_into("<II", image, 0x58 + 56, 0x2000, 0x400)
            path.write_bytes(image)
            self.assertEqual(canonical_thunk_names(path, LAYOUT, groups), (("_Ordinal@0",),))
