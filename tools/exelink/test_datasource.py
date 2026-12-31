#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""datasource: which project data definitions may replace retail fill, and how they are placed."""

import struct
import tempfile
import unittest
from pathlib import Path

import coffgen
import datasource
import hybrid
import pindata
from test_hybrid import DATA, RDATA, FakeRetail
from verify_vtable import parse_coff

COMDAT = coffgen.SCN_LNK_COMDAT
RDATA_FLAGS = 0x40300040


def build(sections, symbols):
    """sections: [(name, flags, data, [(offset, symbol index, type)])]; symbols: [(name, value, section, class,
    aux bytes or None)] -> object bytes (symbol indices count aux records)."""
    offset = 20 + 40 * len(sections)
    headers, body = b"", b""
    for name, flags, data, relocs in sections:
        size = data if isinstance(data, int) else len(data)   # an int is an uninitialised section of that size
        data = b"" if isinstance(data, int) else data
        rel = b"".join(struct.pack("<IIH", *r) for r in relocs)
        headers += name.encode().ljust(8, b"\0") + struct.pack(
            "<IIIIIIHHI", 0, 0, size, offset if data else 0, offset + len(data) if rel else 0, 0, len(relocs), 0, flags)
        body += data + rel
        offset += len(data) + len(rel)
    syms, count, strtab = b"", 0, bytearray(4)
    for name, value, section, scl, aux in symbols:
        raw = name.encode()
        if len(raw) > 8:
            field = struct.pack("<II", 0, len(strtab))
            strtab += raw + b"\0"
        else:
            field = raw.ljust(8, b"\0")
        syms += field + struct.pack("<IhHBB", value, section, 0, scl, 1 if aux else 0)
        count += 1
        if aux:
            syms += aux.ljust(18, b"\0")
            count += 1
    struct.pack_into("<I", strtab, 0, len(strtab))
    return struct.pack("<HHIIIHH", coffgen.I386, len(sections), 0, offset, count, 0, 0) + headers + body + syms + bytes(strtab)


class Fixture(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.dir = Path(self.tmp.name)
        self.retail = FakeRetail()
        self.regions = datasource.Regions(self.retail)

    def tearDown(self):
        self.tmp.cleanup()

    def run_candidates(self, obj, addresses, names=None, aliases=None, search=(), slot_aliases=None, code_providers=()):
        path = self.dir / "a.obj"
        path.write_bytes(obj)

        def address_of(idx, symbol):
            return addresses.get(symbol["name"])

        return datasource.candidates(path, parse_coff(path), obj, address_of,
                                     datasource.Resolver(names or {}, aliases=aliases, slot_aliases=slot_aliases,
                                                         code_providers=code_providers),
                                     self.retail, self.regions, search)


class CandidateTests(Fixture):
    def test_unlabelled_prefix_preserves_the_first_table_address(self):
        # soscodec.asm starts with InitFlags. MASM's first COFF label is four bytes later.
        va = DATA + 0x100
        self.retail.patch(va, bytes(4))
        data = self.retail.fill(va, 16)
        symbols = [("table", 4, 1, 3, None), ("alias", 4, 1, 3, None), ("index", 12, 1, 3, None)]
        obj = build([(".data", 0xC0300040, data, [])], symbols)
        pieces, rejected = self.run_candidates(obj, {"table": va + 4, "alias": va + 4, "index": va + 12})
        self.assertEqual(rejected, [])
        self.assertEqual([(p["va"], p["size"], p["offsets"]) for p in pieces],
                         [(va, 12, [4, 4]), (va + 12, 4, [0])])
        self.assertEqual(b"".join(p["data"] for p in pieces), data)

    def test_unlabelled_prefix_needs_consistent_anchors_and_all_the_bytes(self):
        va = DATA + 0x100
        data = self.retail.fill(va, 16)
        symbols = [("table", 4, 1, 3, None), ("index", 12, 1, 3, None)]
        addresses = {"table": va + 4, "index": va + 12}
        for case, body, relocs, labels, bindings in [
            ("different prefix", b"fail" + data[4:], [], symbols, addresses),
            ("different suffix", data[:12] + b"fail", [], symbols, addresses),
            ("one anchor", data, [], symbols, {"table": va + 4}),
            ("different bases", data, [], symbols, dict(addresses, index=va + 16)),
            ("aliases", data, [], symbols[:1] + [("index", 4, 1, 3, None)], dict(addresses, index=va + 4)),
            ("relocation", data, [(0, 0, 6)], symbols, addresses),
        ]:
            with self.subTest(case=case):
                obj = build([(".data", 0xC0300040, body, relocs)], labels)
                pieces, _ = self.run_candidates(obj, bindings)
                self.assertEqual(pieces[0]["va"], va + 4)
                self.assertEqual(pieces[0]["offsets"][0], 0)

    def test_only_complete_input_sections_supply_alignment(self):
        start = RDATA + 0x140
        data = self.retail.fill(start, 8)
        for section in (".rdata", ".rdata$r"):
            with self.subTest(section=section):
                obj = build([(section, 0x40400040, data, [])], [("_left", 0, 1, 2, None)])
                placed, _ = self.run_candidates(obj, {"_left": start})
                self.assertEqual((placed[0]["input_section"], placed[0]["alignment"]), (section, 8))

        obj = build([(".rdata", 0x40400040, data, [])],
                    [("_left", 0, 1, 2, None), ("_right", 4, 1, 2, None)])
        placed, _ = self.run_candidates(obj, {"_left": start, "_right": start + 4})
        self.assertEqual(len(placed), 2)
        self.assertTrue(all("alignment" not in piece for piece in placed))
        self.assertEqual(datasource.section_boundaries(placed), ({start: (".rdata", 8)}, {start + 8: ".rdata"}))
        for fragment in (placed[:1], placed[1:], [placed[0], dict(placed[1], object="other.obj")],
                         [placed[0], dict(placed[1], va=start + 8)], [dict(placed[0], size=3), placed[1]]):
            with self.subTest(fragment=fragment):
                self.assertEqual(datasource.section_boundaries(fragment), ({}, {}))

    def test_padding_between_two_multi_symbol_inputs_requires_every_piece(self):
        va = DATA + 0x100
        self.retail.patch(va, b"abc" + bytes(5) + b"defg")
        obj = build([(".data", 0x40400040, b"abc", []), (".data", 0x40400040, b"defg", [])],
                    [("a", 0, 1, 2, None), ("b", 2, 1, 2, None),
                     ("c", 0, 2, 2, None), ("d", 2, 2, 2, None)])
        pieces, rejected = self.run_candidates(obj, {"a": va, "b": va + 2, "c": va + 8, "d": va + 10})
        self.assertEqual(rejected, [])
        self.assertEqual(datasource.input_padding(pieces, self.retail), {va + 8: (".data", 5, 8)})
        for i in range(len(pieces)):
            self.assertEqual(datasource.input_padding(pieces[:i] + pieces[i + 1:], self.retail), {})
        self.retail.patch(va + 4, b"x")
        self.assertEqual(datasource.input_padding(pieces, self.retail), {})

    def test_read_only_subsections_align_at_known_link_boundaries_only(self):
        va = RDATA + 0x100
        self.retail.patch(va, b"abcd" + bytes(4) + b"next")
        for left, right, allowed in [
            (".rdata", ".rdata$r", True), (".rdata$r", ".xdata$x", True),
            (".xdata$x", ".xdata$x", True), (".xdata$x", ".rdata$r", False),
            (".data", ".xdata$x", False), (".rdata", ".rdata$t", False),
        ]:
            with self.subTest(left=left, right=right):
                pieces = [{"va": va, "size": 4, "input_section": left, "alignment": 4},
                          {"va": va + 8, "size": 4, "input_section": right, "alignment": 8}]
                self.assertEqual(datasource.input_padding(pieces, self.retail),
                                 {va + 8: (".rdata", 4, 8)} if allowed else {})

    def literal(self, at, size=4):
        return bytes(self.retail.fill(at, size))

    def test_a_literal_equal_to_retail_is_accepted_and_one_that_differs_is_rejected(self):
        want = self.literal(RDATA + 0x140, 4)
        good = build([(".rdata", COMDAT | RDATA_FLAGS, want, [])], [("??_C@_a", 0, 1, 2, None)])
        accepted, rejected = self.run_candidates(good, {"??_C@_a": RDATA + 0x140})
        self.assertEqual([(c["kind"], c["va"], c["size"]) for c in accepted], [("string", RDATA + 0x140, 4)])
        self.assertEqual(rejected, [])
        bad = build([(".rdata", COMDAT | RDATA_FLAGS, b"\xff" * 4, [])], [("??_C@_a", 0, 1, 2, None)])
        accepted, rejected = self.run_candidates(bad, {"??_C@_a": RDATA + 0x140})
        self.assertEqual(accepted, [])
        self.assertIn("contents differ", rejected[0]["why"])

    def test_table_reference_uses_its_own_definition_address(self):
        table, leaf = DATA + 0x40, DATA + 0x80
        self.retail.patch(table, struct.pack("<I", leaf))
        self.retail.patch(leaf, b"leaf")
        obj = build([(".data", RDATA_FLAGS, bytes(4), [(0, 1, coffgen.REL_DIR32)]),
                     (".data", RDATA_FLAGS, b"leaf", [])],
                    [("_table", 0, 1, 2, None), ("_local", 0, 2, 3, None)])
        bindings = {"_table": table, "_local": leaf}
        accepted, rejected = self.run_candidates(obj, bindings, names={"_local": leaf + 4})
        self.assertEqual(rejected, [])
        self.assertEqual({p["va"] for p in accepted}, {table, leaf})

        self.retail.patch(table, struct.pack("<I", leaf + 4))
        accepted, rejected = self.run_candidates(obj, bindings, names={"_local": leaf + 4})
        self.assertEqual([p["va"] for p in accepted], [leaf])
        self.assertIn("retail's field", rejected[0]["why"])

    def test_no_address_is_reported(self):
        obj = build([(".rdata", COMDAT | RDATA_FLAGS, bytes(4), [])], [("__real@4", 0, 1, 2, None)])
        accepted, rejected = self.run_candidates(obj, {})
        self.assertEqual((accepted, rejected[0]["why"], rejected[0]["kind"]), ([], "no retail address", "float"))

    def test_string_pointer_uses_its_retail_slot_to_disambiguate_equal_literals(self):
        table = DATA + 0x100
        target = RDATA + 0x140
        string = "??_C@_label"
        literal = b"Ready\0"
        self.retail.patch(target, literal)
        self.retail.patch(target + 0x10, literal)
        obj = build([
            (".data", 0xC0300040, struct.pack("<I", 1), [(0, 1, coffgen.REL_DIR32)]),
            (".rdata", COMDAT | RDATA_FLAGS, literal, []),
        ], [("_labels", 0, 1, 2, None), (string, 0, 2, 2, None)])
        self.retail.patch(table, struct.pack("<I", target + 1))
        for search in ((), ("string",)):
            accepted, _ = self.run_candidates(obj, {"_labels": table}, search=search)
            self.assertEqual([(p["names"], p["va"], p["relocs"]) for p in accepted],
                             [(["_labels"], table, [(0, pindata.pin_name(string, target), coffgen.REL_DIR32)]),
                              ([string], target, [])])

        # Byte evidence at the slot must agree and cannot override a known target.
        accepted, _ = self.run_candidates(obj, {"_labels": table}, {string: target + 0x10}, search=("string",))
        self.assertEqual(accepted, [])
        self.retail.patch(target, b"Other\0")
        accepted, rejected = self.run_candidates(obj, {"_labels": table}, search=("string",))
        self.assertFalse(any(p["names"] == ["_labels"] for p in accepted))
        self.assertTrue(any(r["name"] == "_labels" and "is not placed" in r["why"] for r in rejected))
        self.assertTrue(any(r["name"] == string and "contents differ" in r["why"] for r in rejected))

    def test_a_definition_with_no_address_takes_the_one_a_placed_field_of_its_object_gives(self):
        pointer, table, buffer = DATA + 0x100, DATA + 0x200, DATA + 0x1000 + 0x40   # buffer: in the bss tail
        self.retail.patch(pointer, struct.pack("<I", table + 4))
        self.retail.patch(table, struct.pack("<II", buffer, 7))
        obj = build([
            (".data", 0xC0300040, struct.pack("<I", 4), [(0, 1, coffgen.REL_DIR32)]),
            (".data", 0xC0300040, struct.pack("<II", 0, 7), [(0, 2, coffgen.REL_DIR32)]),
            (".bss", 0xC0300080, 16, []),
        ], [("_pointer", 0, 1, 2, None), ("_table", 0, 2, 3, None), ("_buffer", 0, 3, 3, None)])
        accepted, rejected = self.run_candidates(obj, {"_pointer": pointer})
        self.assertEqual(sorted((p["names"][0], p["va"]) for p in accepted),
                         [("_buffer", buffer), ("_pointer", pointer), ("_table", table)])
        self.assertEqual(rejected, [])
        self.assertEqual(next(p for p in accepted if p["names"] == ["_table"])["relocs"],
                         [(0, pindata.pin_name("_buffer", buffer), coffgen.REL_DIR32)])

        # a chain breaks where a definition differs from retail at the address its referrer gives
        self.retail.patch(table + 4, struct.pack("<I", 8))
        accepted, rejected = self.run_candidates(obj, {"_pointer": pointer})
        self.assertEqual(accepted, [])
        self.assertEqual(sorted((r["name"], r["why"].split(" (")[0]) for r in rejected),
                         [("_buffer", "no retail address"), ("_pointer", "relocation target _table is not placed "
                                                             "where retail's field says"),
                          ("_table", "contents differ from retail")])

    def test_referring_fields_that_disagree_give_no_address(self):
        first, second = DATA + 0x100, DATA + 0x104
        self.retail.patch(first, struct.pack("<II", DATA + 0x200, DATA + 0x300))
        obj = build([
            (".data", 0xC0300040, bytes(8), [(0, 2, coffgen.REL_DIR32), (4, 2, coffgen.REL_DIR32)]),
            (".data", 0xC0300040, bytes(4), []),
        ], [("_first", 0, 1, 2, None), ("_second", 4, 1, 2, None), ("_target", 0, 2, 3, None)])
        accepted, rejected = self.run_candidates(obj, {"_first": first, "_second": second})
        self.assertEqual(accepted, [])
        self.assertEqual(sorted(r["name"] for r in rejected), ["_first", "_second", "_target"])
        self.assertTrue(all("no known address" in r["why"] or r["why"] == "no retail address" for r in rejected))

    def test_a_code_label_is_where_its_function_is_plus_its_offset(self):
        # a scope table in .rdata names a label 0x10 bytes into the function _f placed at 0x401200
        self.retail.patch(RDATA + 0x140, struct.pack("<I", 0x401210))
        obj = build([(".rdata", RDATA_FLAGS, bytes(4), [(0, 2, coffgen.REL_DIR32)]),
                     (".text", 0x60500020, bytes(0x20), [])],
                    [("$T1", 0, 1, 3, None), ("_f", 0, 2, 2, None), ("$L2", 0x10, 2, datasource.CLASS_LABEL, None)])
        acc, rej = self.run_candidates(obj, {"$T1": RDATA + 0x140}, {"_f": 0x401200})
        self.assertEqual([c["relocs"] for c in acc], [[(0, "$L2@pin00401210", coffgen.REL_DIR32)]])
        acc, rej = self.run_candidates(obj, {"$T1": RDATA + 0x140}, {"_f": 0x401204})
        self.assertIn("is at 0x401214", rej[0]["why"])
        acc, rej = self.run_candidates(obj, {"$T1": RDATA + 0x140}, {})
        self.assertIn("has no known address", rej[0]["why"])

    def test_a_common_is_placed_in_the_bss_tail_at_its_known_address(self):
        bss_va = DATA + 0x1000 + 0x40
        obj = build([], [("?x@?1??f@@YAXXZ@4HA", 12, 0, 2, None)])
        acc, rej = self.run_candidates(obj, {"?x@?1??f@@YAXXZ@4HA": bss_va})
        self.assertEqual([(c["kind"], c["va"], c["size"], c["data"]) for c in acc], [("bss", bss_va, 12, None)])
        acc, rej = self.run_candidates(obj, {"?x@?1??f@@YAXXZ@4HA": DATA + 0x100})
        self.assertIn("retail initialises", rej[0]["why"])
        acc, rej = self.run_candidates(obj, {})
        self.assertEqual((acc, rej[0]["why"]), ([], "no retail address"))

    def test_plain_section_symbols_end_where_the_next_begins(self):
        body = self.literal(DATA + 0x100, 8)
        obj = build([(".data", 0xC0300040, body, [])], [("_a", 0, 1, 2, None), ("_b", 4, 1, 2, None)])
        accepted, rejected = self.run_candidates(obj, {"_a": DATA + 0x100, "_b": DATA + 0x104})
        self.assertEqual(sorted((c["names"][0], c["size"]) for c in accepted), [("_a", 4), ("_b", 4)])

    def test_alignment_padding_after_the_last_plain_symbol_is_not_part_of_it(self):
        # a float at +0 then a double at +8: the 4 bytes between are zero padding, retail has data there
        want = self.literal(DATA + 0x100, 4)
        self.retail.patch(DATA + 0x104, b"\x01\x02\x03\x04")
        body = want + bytes(4) + self.literal(DATA + 0x108, 8)
        obj = build([(".data", 0xC0400040, body, [])], [("_f", 0, 1, 2, None), ("_d", 8, 1, 2, None)])
        accepted, rejected = self.run_candidates(obj, {"_f": DATA + 0x100, "_d": DATA + 0x108})
        self.assertEqual(sorted((c["names"][0], c["size"], len(c["data"])) for c in accepted), [("_d", 8, 8), ("_f", 4, 4)])
        self.assertEqual(rejected, [])
        # a mismatch before the padding, or non-zero bytes after it, is still a difference
        body = bytes(4) + bytes(4) + self.literal(DATA + 0x108, 8)
        self.retail.patch(DATA + 0x100, b"\x09\x09\x09\x09")
        obj = build([(".data", 0xC0400040, body, [])], [("_f", 0, 1, 2, None), ("_d", 8, 1, 2, None)])
        accepted, rejected = self.run_candidates(obj, {"_f": DATA + 0x100, "_d": DATA + 0x108})
        self.assertEqual([c["names"][0] for c in accepted], ["_d"])
        self.assertIn("contents differ", rejected[0]["why"])
        body = want + b"\x00\x00\x00\x07" + self.literal(DATA + 0x108, 8)
        obj = build([(".data", 0xC0400040, body, [])], [("_f", 0, 1, 2, None), ("_d", 8, 1, 2, None)])
        self.retail.patch(DATA + 0x100, want)
        accepted, rejected = self.run_candidates(obj, {"_f": DATA + 0x100, "_d": DATA + 0x108})
        self.assertEqual([c["names"][0] for c in accepted], ["_d"])

    def test_a_name_defined_at_several_addresses_resolves_to_the_instance_at_the_slots_address(self):
        # scalar deleting destructor ??_G: one name, instances at 0x401230 (the name) and 0x401300 (?dup_...)
        self.retail.patch(RDATA + 0x140, struct.pack("<I", 0x401300))
        obj = build([(".rdata", COMDAT | RDATA_FLAGS, bytes(4), [(0, 1, coffgen.REL_DIR32)])],
                    [("??_7A@@6B@", 0, 1, 2, None), ("??_GA@@UAEPAXI@Z", 0, 0, 2, None)])
        names = {"??_GA@@UAEPAXI@Z": 0x401230}
        acc, rej = self.run_candidates(obj, {"??_7A@@6B@": RDATA + 0x140}, names)
        self.assertIn("is at 0x401230", rej[0]["why"])
        aliases = {("??_GA@@UAEPAXI@Z", 0x401300): "?dup_00401300@@YAXXZ"}
        acc, rej = self.run_candidates(obj, {"??_7A@@6B@": RDATA + 0x140}, names, aliases)
        self.assertEqual([c["relocs"] for c in acc], [[(0, "?dup_00401300@@YAXXZ", coffgen.REL_DIR32)]])
        # a slot holding the address the name itself links to keeps the name, bound to that
        # retail address like every code target of an adopted vtable
        self.retail.patch(RDATA + 0x140, struct.pack("<I", 0x401230))
        acc, rej = self.run_candidates(obj, {"??_7A@@6B@": RDATA + 0x140}, names, aliases)
        self.assertEqual([c["relocs"] for c in acc], [[(0, "??_GA@@UAEPAXI@Z@pin00401230", coffgen.REL_DIR32)]])

    def test_relocation_targets_must_be_known_and_agree_with_retail(self):
        # a one-slot vtable: retail's dword is the address of function _f
        self.retail.patch(RDATA + 0x140, struct.pack("<I", 0x401230))
        obj = build([(".rdata", COMDAT | RDATA_FLAGS, bytes(4), [(0, 1, coffgen.REL_DIR32)])],
                    [("??_7A@@6B@", 0, 1, 2, None), ("?f@@YAXXZ", 0, 0, 2, None)])
        acc, rej = self.run_candidates(obj, {"??_7A@@6B@": RDATA + 0x140}, {"?f@@YAXXZ": 0x401230})
        self.assertEqual([c["relocs"] for c in acc], [[(0, "?f@@YAXXZ@pin00401230", coffgen.REL_DIR32)]])   # code targets are bound to their address too
        acc, rej = self.run_candidates(obj, {"??_7A@@6B@": RDATA + 0x140}, {"?f@@YAXXZ": 0x401240})
        self.assertIn("is at 0x401240", rej[0]["why"])
        acc, rej = self.run_candidates(obj, {"??_7A@@6B@": RDATA + 0x140}, {})
        self.assertIn("has no known address", rej[0]["why"])

    def test_vtable_slot_alias_requires_exact_slot_and_retail_target(self):
        table, unresolved, provider = "??_7A@@6B@", "?f@A@@UAEXXZ", "_zero"
        address = RDATA + 0x140
        self.retail.patch(address, bytes(4) + struct.pack("<I", 0x401230))
        obj = build([(".rdata", COMDAT | RDATA_FLAGS, bytes(8), [(4, 1, coffgen.REL_DIR32)])],
                    [(table, 4, 1, 2, None), (unresolved, 0, 0, 2, None)])
        addresses = {table: address + 4}
        names = {provider: 0x401230}
        aliases = {(table, 0, unresolved): provider}
        acc, rej = self.run_candidates(obj, addresses, names, slot_aliases=aliases)
        self.assertEqual([c["relocs"] for c in acc], [[(4, "_zero@pin00401230", coffgen.REL_DIR32)]])
        self.assertEqual(rej, [])

        acc, rej = self.run_candidates(obj, addresses, names, slot_aliases={(table, 4, unresolved): provider})
        self.assertEqual(acc, [])
        self.assertIn("has no known address", rej[0]["why"])

        self.retail.patch(address + 4, struct.pack("<I", 0x401240))
        acc, rej = self.run_candidates(obj, addresses, names, slot_aliases=aliases)
        self.assertEqual(acc, [])
        self.assertIn("is at 0x401230", rej[0]["why"])

    def test_a_data_target_becomes_a_pin(self):
        self.retail.patch(RDATA + 0x140, struct.pack("<I", RDATA + 0x200))
        obj = build([(".rdata", COMDAT | RDATA_FLAGS, struct.pack("<I", 0), [(0, 1, coffgen.REL_DIR32)])],
                    [("??_7A@@6B@", 0, 1, 2, None), ("_other", 0, 0, 2, None)])
        acc, _ = self.run_candidates(obj, {"??_7A@@6B@": RDATA + 0x140}, {"_other": RDATA + 0x200})
        self.assertEqual(acc[0]["relocs"][0][1], pindata.pin_name("_other", RDATA + 0x200))

    def test_a_weak_external_is_referenced_through_its_default(self):
        self.retail.patch(RDATA + 0x140, struct.pack("<I", 0x401230))
        weak_aux = struct.pack("<II", 3, 3)   # default: symbol 3
        obj = build([(".rdata", COMDAT | RDATA_FLAGS, bytes(4), [(0, 1, coffgen.REL_DIR32)])],
                    [("??_7A@@6B@", 0, 1, 2, None), ("??_EA@@UAEPAXI@Z", 0, 0, coffgen.CLASS_WEAK_EXTERNAL, weak_aux),
                     ("??_GA@@UAEPAXI@Z", 0, 0, 2, None)])
        acc, _ = self.run_candidates(obj, {"??_7A@@6B@": RDATA + 0x140}, {"??_GA@@UAEPAXI@Z": 0x401230})
        self.assertEqual(acc[0]["relocs"][0][1], "??_GA@@UAEPAXI@Z@pin00401230")

    def test_linked_definition_overrides_a_weak_fallback(self):
        weak, fallback = "??_EA@@UAEPAXI@Z", "??_GA@@UAEPAXI@Z"
        va = RDATA + 0x140
        self.retail.patch(va, struct.pack("<I", 0x401230))
        obj = build([(".rdata", COMDAT | RDATA_FLAGS, bytes(4), [(0, 1, coffgen.REL_DIR32)])],
                    [("??_7A@@6B@", 0, 1, 2, None),
                     (weak, 0, 0, coffgen.CLASS_WEAK_EXTERNAL, struct.pack("<II", 3, 3)),
                     (fallback, 0, 0, 2, None)])
        addresses = {weak: 0x401230, fallback: 0x401260}
        acc, _ = self.run_candidates(obj, {"??_7A@@6B@": va}, addresses, code_providers={weak})
        self.assertEqual(acc[0]["relocs"][0][1], pindata.pin_name(weak, 0x401230))
        acc, _ = self.run_candidates(obj, {"??_7A@@6B@": va}, addresses)
        self.assertEqual(acc, [])

    def test_bss_definitions_are_accounted_in_the_bss_tail(self):
        bss_va = DATA + 0x1000 + 0x40   # inside the bss tail of the fake image
        obj = build([(".bss", 0xC0300080, 8, [])], [("?v@@3HA", 0, 1, 2, None)])
        acc, rej = self.run_candidates(obj, {"?v@@3HA": bss_va})
        self.assertEqual([(c["kind"], c["va"], c["size"], c["data"]) for c in acc], [("bss", bss_va, 8, None)])
        acc, rej = self.run_candidates(obj, {"?v@@3HA": RDATA + 0x1C0})   # initialised address: a zero-filled piece is fine only if retail is zero
        self.assertIn("contents differ", rej[0]["why"])


    def test_bss_from_the_zero_tail_of_the_file_backed_data_into_the_bss_is_accepted(self):
        va = DATA + 0x1000 - 8   # the last 8 file-backed bytes of .data, then 8 of its bss
        obj = build([(".bss", 0xC0300080, 16, [])], [("_bucket", 0, 1, 2, None)])
        acc, rej = self.run_candidates(obj, {"_bucket": va})
        self.assertIn("outside retail's data sections", rej[0]["why"])   # the file-backed bytes are not zero
        self.retail.patch(va, bytes(8))
        acc, rej = self.run_candidates(obj, {"_bucket": va})
        self.assertEqual([(c["kind"], c["va"], c["size"], c["data"]) for c in acc], [("bss", va, 16, None)])

    def test_gap_before_a_bss_input_spanning_the_last_raw_page(self):
        start = DATA + 0x1000 - 16
        self.retail.patch(start, bytes(16))
        obj = build([(".bss", 0xC0400080, 4, []), (".bss", 0xC0400080, 16, [])],
                    [("_last", 0, 1, 2, None), ("_bucket", 0, 2, 2, None)])
        pieces, rejected = self.run_candidates(obj, {"_last": start, "_bucket": start + 8})
        self.assertEqual(rejected, [])
        self.assertEqual(datasource.bss_transition(pieces, self.retail), (start + 4, start + 8, 8))

        left, right = pieces
        for incomplete in ([right], [left, dict(right, trimmed=True)], [left, dict(right, size=8)],
                           [left, dict(right, bss_alignment=4)], [dict(left, input_section=".data"), right]):
            self.assertIsNone(datasource.bss_transition(incomplete, self.retail))
        self.retail.patch(start + 4, b"x")
        self.assertIsNone(datasource.bss_transition(pieces, self.retail))


class InitialiserTests(Fixture):
    def object(self, thunk):
        text = b"\xe9\0\0\0\0" + b"\x90" * 11
        return build([(".CRT$XCU", 0xC0300040, bytes(4), [(0, 0, coffgen.REL_DIR32)]),
                      (".text", 0x60500020, text, [(1, 1, coffgen.REL_REL32)])],
                     [("_$E2" if thunk else "?static_00401230@@YAXXZ", 0, 2 if thunk else 0, 3 if thunk else 2, None),
                      ("?static_00401230@@YAXXZ", 0, 0, 2, None)])

    def run_init(self, obj, names):
        path = self.dir / "a.obj"
        path.write_bytes(obj)
        self.retail.patch(DATA, bytes(4) + struct.pack("<I", 0x401230) + bytes(8))
        slots = datasource.initialiser_slots(self.retail)
        return slots, datasource.initialisers(path, parse_coff(path), obj, datasource.Resolver(names), slots)

    def test_the_table_is_the_run_after_the_opening_zero(self):
        slots, _ = self.run_init(self.object(False), {})
        self.assertEqual(slots, {0x401230: [DATA + 4]})

    def test_an_entry_is_placed_in_the_slot_that_holds_the_initialiser(self):
        _, (acc, rej, nsec, consecutive, thunks) = self.run_init(self.object(False), {"?static_00401230@@YAXXZ": 0x401230})
        self.assertEqual([(c["va"], c["relocs"]) for c in acc], [(DATA + 4, [(0, "?static_00401230@@YAXXZ", coffgen.REL_DIR32)])])
        self.assertEqual((rej, nsec, consecutive, thunks), ([], 1, 1, 0))

    def test_a_jump_thunk_entry_names_the_body_it_jumps_to(self):
        _, (acc, rej, nsec, consecutive, thunks) = self.run_init(self.object(True), {"?static_00401230@@YAXXZ": 0x401230})
        self.assertEqual((acc[0]["names"], acc[0]["thunk"], thunks), (["?static_00401230@@YAXXZ"], True, 1))

    def test_a_jump_thunk_that_retails_table_holds_is_its_own_entry(self):
        # a matched thunk at 0x401220 that jumps to the body at 0x401230: retail registers the thunk
        thunk, body = "?static_00401220@@YAXXZ", "?static_00401230@@YAXXZ"
        obj = build([(".CRT$XCU", 0xC0300040, bytes(4), [(0, 0, coffgen.REL_DIR32)]),
                     (".text", 0x60500020, b"\xe9\0\0\0\0" + b"\x90" * 11, [(1, 1, coffgen.REL_REL32)])],
                    [(thunk, 0, 2, 2, None), (body, 0, 0, 2, None)])
        path = self.dir / "a.obj"
        path.write_bytes(obj)
        names = {thunk: 0x401220, body: 0x401230}
        for registered, want, via in ((0x401220, thunk, False), (0x401230, body, True)):
            self.retail.patch(DATA, bytes(4) + struct.pack("<I", registered) + bytes(8))
            slots = datasource.initialiser_slots(self.retail)
            acc, rej, _, _, thunks = datasource.initialisers(path, parse_coff(path), obj, datasource.Resolver(names), slots)
            self.assertEqual((acc[0]["names"], acc[0]["thunk"], acc[0]["va"], thunks, rej), ([want], via, DATA + 4, int(via), []))

    def test_an_initialiser_with_no_address_or_no_slot_is_rejected(self):
        _, (acc, rej, *_) = self.run_init(self.object(False), {})
        self.assertIn("no known address", rej[0]["why"])
        _, (acc, rej, *_) = self.run_init(self.object(False), {"?static_00401230@@YAXXZ": 0x401240})
        self.assertIn("absent from retail's table", rej[0]["why"])


class AssignTests(unittest.TestCase):
    def piece(self, va, size, kind="global", name="n", data=None, relocs=()):
        return {"names": [name], "kind": kind, "va": va, "size": size, "data": data if data is not None else bytes(size),
                "relocs": list(relocs), "object": "o.obj"}

    def test_identical_definitions_merge_and_a_contained_alias_merges(self):
        pieces, rejected = datasource.assign([self.piece(0x100, 4, name="a"), self.piece(0x100, 4, name="b"),
                                              self.piece(0x100, 2, name="c")], [])
        self.assertEqual([(p["va"], p["size"], p["names"]) for p in pieces], [(0x100, 4, ["a", "b", "c"])])
        self.assertEqual(rejected, [])

    def test_merged_symbols_keep_their_own_offset_and_object(self):
        whole = dict(self.piece(0x100, 8, name="_table", data=bytes(8)), offsets=[0], object="a.obj")
        tail = dict(self.piece(0x104, 4, name="__real@4@0", data=bytes(4)), offsets=[0], object="b.obj")
        same = dict(self.piece(0x100, 8, name="_alias", data=bytes(8)), offsets=[0], object="c.obj")
        pieces, _ = datasource.assign([tail, whole, same], [])
        self.assertEqual([(p["names"], p["offsets"], p["owners"]) for p in pieces],
                         [(["_alias", "_table", "__real@4@0"], [0, 0, 4], ["c.obj", "a.obj", "b.obj"])])
        bss = [dict(self.piece(0x200, 4, "bss", n, data=None), object=o) for n, o in (("_x", "a.obj"), ("_y", "b.obj"))]
        pieces, _ = datasource.assign(bss, [])
        self.assertEqual([(p["names"], p["offsets"], p["owners"]) for p in pieces], [(["_x", "_y"], [0, 0], ["a.obj", "b.obj"])])

    def test_a_partial_overlap_is_rejected(self):
        pieces, rejected = datasource.assign([self.piece(0x100, 4), self.piece(0x102, 4, name="m")], [])
        self.assertEqual(len(pieces), 1)
        self.assertIn("overlaps", rejected[0]["why"])

    def test_uninitialised_definitions_end_where_the_next_begins(self):
        pieces, _ = datasource.assign([self.piece(0x100, 16, "bss", "a", data=None), self.piece(0x10C, 8, "bss", "b", data=None)], [])
        self.assertEqual([(p["va"], p["size"]) for p in pieces], [(0x100, 12), (0x10C, 8)])


class DataObjectTests(unittest.TestCase):
    def test_complete_data_sections_leave_exact_padding_to_link(self):
        retail = FakeRetail()
        start = DATA + 0x100
        left = dict(va=start, size=3, data=b"abc", relocs=[], names=["first"], input_section=".data", alignment=1)
        right = dict(va=start + 8, size=4, data=b"next", relocs=[], names=["next"], input_section=".data", alignment=8)
        for expected, before, after, gap in (
                (True, left, right, bytes(5)),
                (True, dict(left, input_section=".data$x"), dict(right, input_section=".data$x"), bytes(5)),
                (False, dict(left, input_section=".data$x"), dict(right, input_section=".data$y"), bytes(5)),
                (False, left, right, b"other"),
                (False, left, dict(right, alignment=4), bytes(5)),
                (False, dict(left, input_section=".rdata"), right, bytes(5)),
                (False, left, dict(right, input_section=".rdata"), bytes(5))):
            with self.subTest(expected=expected, after=after, gap=gap):
                retail.patch(start + 3, gap)
                padding = []
                parts = hybrid.region_sections(".data", hybrid.DATA_FLAGS, start, 12, retail,
                                               [before, after], padding)
                if expected:
                    self.assertEqual([part[2] for part in parts], [b"abc", b"next"])
                    self.assertEqual(parts[1][1] & 0x00F00000, coffgen.ALIGN[8])
                    self.assertEqual(padding, [[".data", start + 3, 5, "linker", "alignment before next"]])
                else:
                    self.assertEqual([part[2] for part in parts], [b"abc", gap, b"next"])
                    self.assertEqual(parts[-1][1] & 0x00F00000, coffgen.ALIGN[1])
                    self.assertEqual(padding, [])

    def test_pieces_replace_retail_fill_in_address_order_with_their_relocations(self):
        retail = FakeRetail()
        piece = {"va": RDATA + 0x40, "size": 8, "data": bytes(8), "relocs": [(4, "?f@@YAXXZ", coffgen.REL_DIR32)],
                 "names": ["x"], "kind": "vtable"}
        data_piece = {"va": DATA + 0x20, "size": 4, "data": b"\1\2\3\4", "relocs": [], "names": ["y"], "kind": "global"}
        bss_piece = {"va": DATA + 0x1100, "size": 4, "data": None, "relocs": [], "names": ["z"], "kind": "bss"}
        plain, layout = hybrid.data_object(retail)
        obj, layout2 = hybrid.data_object(retail, [data_piece, piece, bss_piece])
        self.assertEqual(layout, layout2)
        nsec = struct.unpack_from("<H", obj, 2)[0]
        self.assertEqual(nsec, struct.unpack_from("<H", plain, 2)[0] + 2 + 2)   # two pieces split their regions' fill
        secs = []
        for i in range(nsec):
            off = 20 + 40 * i
            name = obj[off:off + 8].rstrip(b"\0").decode()
            size, ptr, relptr, _, nrel, _, flags = struct.unpack_from("<IIIIHHI", obj, off + 16)
            secs.append((name, size, ptr, nrel, flags))
        names = [s[0] for s in secs]
        self.assertEqual(names.count(".rdata"), 3)   # fill, piece, fill
        rd = [s for s in secs if s[0] == ".rdata"]
        self.assertEqual([s[3] for s in rd], [0, 1, 0])
        self.assertEqual(rd[1][1], 8)
        self.assertEqual(rd[0][4] & 0x00F00000, 0x00300000)   # the region keeps its alignment
        self.assertEqual(rd[1][4] & 0x00F00000, 0x00100000)   # pieces are byte-aligned
        # total bytes per region unchanged
        for region in (".rdata", ".data"):
            a = sum(s[1] for s in secs if s[0] == region)
            b = 0
            nsec0 = struct.unpack_from("<H", plain, 2)[0]
            for i in range(nsec0):
                off = 20 + 40 * i
                if plain[off:off + 8].rstrip(b"\0").decode() == region:
                    b += struct.unpack_from("<I", plain, off + 16)[0]
            self.assertEqual(a, b)

    def test_a_piece_outside_the_regions_is_refused(self):
        with self.assertRaisesRegex(hybrid.VerifyError, "outside the data regions: 0x900000"):
            hybrid.data_object(FakeRetail(), [{"va": 0x900000, "size": 4, "data": bytes(4), "relocs": []}])


if __name__ == "__main__":
    unittest.main()
