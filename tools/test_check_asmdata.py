# SPDX-License-Identifier: MIT
"""Storage may surround archived tables without moving a label inside them."""

from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import check
from coff import CODE, REL_DIR32, STORAGE_EXTERNAL, Reloc, Section, Symbol


def tables(data=b"abcd", **labels):
    return SimpleNamespace(
        sections=[Section(1, ".data", data, 0xC0500040)],
        symbols=[Symbol(i, name, offset, 1, 0, STORAGE_EXTERNAL)
                 for i, (name, offset) in enumerate(labels.items())])


class AssemblyDataTests(unittest.TestCase):
    def setUp(self):
        self.archive = tables(a=0, b=2)

    def test_surrounding_storage_keeps_table_bytes_and_relative_labels(self):
        extended = tables(b"xxabcdyy", left=0, a=2, b=4, right=6)
        extended.sections[0].flags = 0xC0300040
        self.assertTrue(check.preserves_tables(self.archive, extended))
        for bad in (tables(b"xxabxdyy", left=0, a=2, b=4, right=6),
                    tables(b"xxabcdyy", left=0, a=2, b=5, right=6),
                    tables(b"xxabcdyy", left=0, a=2, right=6),
                    tables(b"xxabcdyy", a=2, b=4),
                    tables(a=0, b=2, alias=1)):
            self.assertFalse(check.preserves_tables(self.archive, bad))

    def test_code_fixups_and_extra_sections_are_never_table_data(self):
        for name in (".text", ".drectve", ".debug$S"):
            obj = tables(a=0, b=2)
            obj.sections.append(Section(2, name, b"x", CODE if name != ".drectve" else 0))
            self.assertFalse(check.preserves_tables(self.archive, obj))
        obj = tables(a=0, b=2)
        obj.sections[0].relocs.append(Reloc(0, 0, REL_DIR32))
        self.assertFalse(check.preserves_tables(self.archive, obj))

    def test_only_the_data_directory_can_extend_a_same_named_archive(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive = root / "reference"
            src = root / "src/asmdata/test.asm"
            out = root / "test.obj"
            archive.mkdir()
            src.parent.mkdir(parents=True)
            src.touch()

            def assemble(source, dest):
                dest.write_bytes(b"obj")
                return dest, ""

            with (patch.multiple(check, ROOT=root, TIBSUN=archive),
                  patch.object(check, "run_assembler", side_effect=assemble) as run,
                  patch.object(check, "CoffObject", side_effect=[self.archive, tables(a=0, b=3)])):
                self.assertIsNone(check.assemble_source(src, out)[0])
                run.assert_not_called()
                (archive / src.name).touch()
                self.assertIsNone(check.assemble_source(src, out)[0])
                self.assertFalse(out.exists())
                self.assertEqual([c.args[0] for c in run.call_args_list], [archive / src.name, src])
