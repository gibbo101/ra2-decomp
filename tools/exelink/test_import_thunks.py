# SPDX-License-Identifier: MIT
"""The archive thunk, its relocation, and its import identity must all agree."""
import shutil
import struct
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

import coffgen
import implib
import import_thunks
import paths
from verify_vtable import parse_coff_bytes


def member(export="Thing", code=b"\xff\x25\0\0\0\0", kind=coffgen.REL_DIR32, target="__imp__Thing@4"):
    flags = coffgen.SCN_CNT_CODE | coffgen.SCN_LNK_COMDAT | coffgen.ALIGN[2]
    names = implib._Names()
    section = [(".text", flags, code, [(2, 1, kind)])]
    syms = [implib._sym(names, "_Thing@4", 0, 1, 2), implib._sym(names, target, 0, 2, 2)]
    if isinstance(export, int):
        section.append((".idata$5", implib.DATA_RW4, struct.pack("<I", 0x80000000 | export), []))
    else:
        section.extend([(".idata$5", implib.DATA_RW4, bytes(4), [(0, 2, implib.DIR32NB)]),
                        (".idata$6", implib.DATA_RW2, b"\x09\x00" + export.encode() + b"\0", [])])
        syms.append(implib._sym(names, ".idata$6", 0, 3, 3))
    syms.append(implib._sym(names, "__IMPORT_DESCRIPTOR_example", 0, 0, 2))
    return implib._coff(section, syms, bytes(names.table))


class ThunkTests(unittest.TestCase):
    def test_named_and_ordinal_members_preserve_code_alignment_and_relocation(self):
        for export in ["Thing", 123]:
            with self.subTest(export=export):
                self.assertEqual(import_thunks.member_thunk(member(export), {"_Thing@4"}, "example"),
                                 ("_Thing@4", export, b"\xff\x25\0\0\0\0", 2, (2, "__imp__Thing@4", 6)))

    def test_mismatched_symbol_opcode_addend_or_relocation_is_rejected(self):
        for obj, name in [(member(), "_Other"), (member(code=b"\xff\x15\0\0\0\0"), "_Thing@4"),
                          (member(code=b"\xff\x25\x04\0\0\0"), "_Thing@4"),
                          (member(kind=coffgen.REL_REL32), "_Thing@4"), (member(target="__imp__Other"), "_Thing@4")]:
            with self.subTest(name=name):
                self.assertIsNone(import_thunks.member_thunk(obj, {name}, "example"))

        self.assertIsNone(import_thunks.member_thunk(member(), {"_Thing@4"}, "different"))

    def test_checks_independent_pe_slot_and_refuses_ambiguous_export(self):
        pe = bytearray(128)
        struct.pack_into("<I", pe, 24 + 28, 0x400000)
        target = 0x405000
        raw = b"\xff\x25" + struct.pack("<I", target)
        retail = SimpleNamespace(pe=pe, sections=[], fill=lambda addr, size: raw)
        archives = {"example": Path("example.lib")}
        thunks = [("_Thing@4", 0x401000)]
        with patch.object(import_thunks.crt_ident, "archive_members", return_value=[("EXAMPLE.dll", member())]):
            for slots, ok in [({target: ("example", "Thing")}, True),
                              ({target + 4: ("example", "Thing")}, False),
                              ({target: ("other", "Thing")}, False),
                              ({target: ("example", "Other")}, False),
                              ({target: ("example", "Thing"), target + 4: ("example", "Thing")}, False)]:
                with self.subTest(slots=slots), patch.object(import_thunks.tail_layout, "import_slots", return_value=slots):
                    results = import_thunks.verified_thunks(archives, thunks, retail)
                    self.assertEqual(bool(results), ok)
                    if ok:
                        body, align, reloc, slot, owner = results["_Thing@4"]
                        self.assertEqual(slot, target)
                        self.assertEqual(owner, "example.lib[0]")
                        writer = coffgen.ObjectWriter()
                        writer.add_code_comdat(["_Thing@4"], len(body), align, fill=body, relocs=[reloc])
                        writer.add_absolute(reloc[1], slot)
                        writer.set_anchor(["_Thing@4"])
                        obj, sections, symbols, _ = parse_coff_bytes(writer.build())
                        sec = sections[1]
                        self.assertEqual(obj[sec["raw_ptr"]:sec["raw_ptr"] + sec["raw_size"]], b"\xff\x25\0\0\0\0")
                        [(off, idx, kind)] = sec["relocs"]
                        self.assertEqual((off, symbols[idx]["value"], kind), (2, target, coffgen.REL_DIR32))
                        self.assertEqual(symbols[idx]["name"], "__imp__Thing@4")
                        self.assertEqual(symbols[sections[2]["relocs"][0][1]]["name"], "_Thing@4")

    @unittest.skipUnless(shutil.which("wine") and (paths.BIN / "LIB.EXE").is_file(), "VC6 librarian needs Wine")
    def test_vc6_converts_and_refreshes_short_imports(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(import_thunks.link_diag, "IMPORT_LIBS", []):
            root = Path(tmp)
            path = root / "example.lib"
            for name, ordinal in [("_Thing@4", None), ("_New@8", 19)]:
                path.write_bytes(implib.write_library("example.dll", [(name, ordinal)]))
                archives = import_thunks.long_libraries(root, path, root / "expanded")
                members = import_thunks.crt_ident.archive_members(archives["example"])
                found = [x for _, obj in members
                         if (x := import_thunks.member_thunk(obj, {"_Thing@4", "_New@8"}, "example")) is not None]
                self.assertEqual([(x[0], x[1]) for x in found], [(name, ordinal or name)])
                self.assertEqual(import_thunks.long_libraries(root, archives["example"], root / "other"), archives)


if __name__ == "__main__":
    unittest.main()
