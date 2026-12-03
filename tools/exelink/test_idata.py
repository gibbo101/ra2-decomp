# SPDX-License-Identifier: MIT
"""Synthetic import-library records and the PE locations that identify them."""
import struct
import unittest
from pathlib import Path
from unittest.mock import patch

import hybrid
import idata
import implib
from test_hybrid import FakeRetail, RDATA
from verify_vtable import VerifyError, parse_coff_bytes


BASE = hybrid.IMAGE_BASE
DESC, ILT, DLL, HINT = (RDATA + n for n in (0x80, 0xa8, 0xb4, 0xbc))


def import_member(ordinal=None, hint=7, descriptor="toy", relocation_type=implib.DIR32NB):
    names = implib._Names()
    symbols = [implib._sym(names, "__imp__Foo", 0, 1, implib.CLASS_EXTERNAL),
               implib._sym(names, "__IMPORT_DESCRIPTOR_" + descriptor, 0, 0, implib.CLASS_EXTERNAL)]
    if ordinal is None:
        symbols.append(implib._sym(names, ".idata$6", 0, 3, implib.CLASS_STATIC))
        relocs = [(0, 2, relocation_type)]
        value = 0
    else:
        relocs = []
        value = 0x80000000 | ordinal
    sections = [(group, implib.DATA_RW4, struct.pack("<I", value), relocs) for group in (".idata$5", ".idata$4")]
    if ordinal is None:
        sections.append((".idata$6", implib.DATA_RW2, struct.pack("<H", hint) + b"Foo\0", []))
    return implib._coff(sections, symbols, bytes(names.table))


class ImportPlacementTests(unittest.TestCase):
    def test_existing_definitions_take_precedence_over_import_records(self):
        def piece(start, size):
            return {"va": start, "size": size}

        imports = [piece(n, 4) for n in range(0, 28, 4)]
        placed = [piece(17, 7), piece(5, 5)]
        self.assertEqual(idata.unclaimed(imports, placed), [imports[0], imports[3], imports[6]])

    def setUp(self):
        self.retail = FakeRetail()
        struct.pack_into("<I", self.retail.pe, 0x80 + 24 + 28, BASE)
        struct.pack_into("<II", self.retail.pe, 0x80 + 0x78 + 8, DESC - BASE, 40)
        struct.pack_into("<II", self.retail.pe, 0x80 + 0x78 + 8 * 12, RDATA - BASE, 12)
        self.retail.patch(DESC, struct.pack("<5I", ILT - BASE, 0, 0, DLL - BASE, RDATA - BASE) + bytes(20))
        slots = struct.pack("<3I", HINT - BASE, 0x8000007b, 0)
        self.retail.patch(ILT, slots)
        self.retail.patch(RDATA, slots)
        self.retail.patch(DLL, b"toy.dll\0")
        self.retail.patch(HINT, b"\x07\0Foo\0")

    def plan(self, *imports):
        members = [raw for raw, _ in implib.descriptor_members("toy.dll")] + list(imports)
        with patch.object(idata.crt_ident, "archive_members", return_value=[("toy.dll", b) for b in members]):
            pieces, targets = idata.plan(self.retail, {"toy": Path("toy.lib")})
        return {p["va"]: p for p in pieces}, targets

    def test_members_supply_named_and_ordinal_entries_and_both_terminators(self):
        pieces, targets = self.plan(import_member(), import_member(123))
        self.assertEqual(set(pieces), {RDATA, RDATA + 4, RDATA + 8, DESC, DESC + 20, ILT, ILT + 4, ILT + 8, DLL, HINT})
        self.assertTrue(all(p["origin"] == "library" and "toy.lib(toy.dll#" in p["object"] for p in pieces.values()))
        self.assertEqual(pieces[DESC]["data"], bytes(20))
        self.assertEqual({off: targets[sym] for off, sym, kind in pieces[DESC]["relocs"]
                          if kind == implib.DIR32NB}, {0: ILT, 12: DLL, 16: RDATA})
        for address in (RDATA, ILT):
            self.assertEqual(pieces[address]["data"], bytes(4))
            (off, name, kind), = pieces[address]["relocs"]
            self.assertEqual((off, targets[name], kind), (0, HINT, implib.DIR32NB))
            self.assertEqual(pieces[address + 4]["data"], b"\x7b\0\0\x80")
            self.assertEqual(pieces[address + 4]["relocs"], [])
        self.assertEqual(pieces[HINT]["data"], b"\x07\0Foo\0")

    def test_different_hint_uses_only_the_complete_name_field(self):
        pieces, targets = self.plan(import_member(hint=0))
        self.assertNotIn(HINT, pieces)
        self.assertEqual(pieces[HINT + 2]["data"], b"Foo\0")
        self.assertIn(HINT, targets.values())
        self.assertNotIn(RDATA + 4, pieces)  # an absent ordinal has no library attribution
        self.assertNotIn(ILT + 4, pieces)

    def test_rejects_wrong_descriptor_ordinal_relocation_and_ambiguous_member(self):
        for imports in ((import_member(descriptor="other"),), (import_member(456),),
                        (import_member(relocation_type=6),), (import_member(), import_member())):
            with self.subTest(imports=len(imports)):
                placed, _ = self.plan(*imports)
                self.assertNotIn(RDATA, placed)
                self.assertNotIn(RDATA + 4, placed)
                self.assertNotIn(HINT, placed)
                self.assertIn(DESC, placed)

    def test_nonmatching_iat_and_descriptor_give_back_only_their_records(self):
        self.retail.patch(RDATA, bytes(4))
        self.retail.patch(DESC + 4, b"\x03\0\0\0")
        pieces, _ = self.plan(import_member())
        self.assertNotIn(RDATA, pieces)
        self.assertNotIn(DESC, pieces)
        self.assertIn(ILT, pieces)
        self.assertIn(DLL, pieces)

    def test_packed_object_points_at_the_actual_hint_even_if_only_its_name_matches(self):
        pieces, targets = self.plan(import_member(hint=0), import_member(123))
        raw, layout = hybrid.data_object(self.retail, pieces.values(), import_targets=targets)
        _, sections, symbols, _ = parse_coff_bytes(raw)
        iat = next(s for s in sections.values() if s["name"] == ".idata$5")
        (off, idx, kind), = iat["relocs"]
        target = symbols[idx]
        self.assertEqual((off, kind, sections[target["section"]]["name"]), (0, implib.DIR32NB, ".idata$6"))
        self.assertEqual(target["value"], HINT - DLL)
        self.assertEqual(raw[iat["raw_ptr"]:iat["raw_ptr"] + 4], bytes(4))
        self.assertIn((".idata$2", DESC, 20), layout)

    def test_conflicting_import_placements_are_rejected(self):
        pieces, targets = self.plan(import_member())
        with self.assertRaisesRegex(VerifyError, "mutually exclusive"):
            hybrid.data_object(self.retail, pieces.values(), library_imports=True)
        with self.assertRaisesRegex(VerifyError, "overlapping data"):
            hybrid.data_object(self.retail, [pieces[RDATA], pieces[RDATA]], import_targets=targets)

    def test_optional_coff_header_only_allowed_by_explicit_import_reader(self):
        raw = implib.descriptor_members("toy.dll")[1][0]
        buf = bytearray(raw[:20] + bytes(224) + raw[20:])
        struct.pack_into("<H", buf, 16, 224)
        struct.pack_into("<I", buf, 8, struct.unpack_from("<I", raw, 8)[0] + 224)
        struct.pack_into("<I", buf, 20 + 224 + 20, struct.unpack_from("<I", raw, 40)[0] + 224)
        with self.assertRaises(VerifyError):
            parse_coff_bytes(bytes(buf))
        member = idata._member(bytes(buf))
        self.assertEqual(member[0][".idata$3"], (bytes(20), []))
