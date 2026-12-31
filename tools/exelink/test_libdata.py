# SPDX-License-Identifier: MIT
"""Archive sections need a real object, an address and verified relocation targets."""

from pathlib import Path
import tempfile
import struct
import unittest
from unittest.mock import patch

import coffgen
import datasource
import libdata
from test_datasource import build
from test_hybrid import DATA, FakeRetail, RDATA
from verify_vtable import parse_coff_bytes

TABLE = DATA + 0x40
LEAF = RDATA + 0x40
BSS = DATA + 0x1010
DIR32 = coffgen.REL_DIR32
FLAGS = 0xC0300040


def symbol(name, section, value=0, storage=coffgen.CLASS_EXTERNAL):
    return name, value, section, storage, None


class LibraryDataTests(unittest.TestCase):
    def test_native_writable_alignment_needs_every_member_and_section(self):
        block = libdata.native_crt.WritableBlock
        entries = {(4, 1): block("one.obj", 1, 0x500010, 4, 0x500008, 16, ".data"),
                   (5, 3): block("two.obj", 3, 0x500018, 4, 0x500014, 8, ".data")}
        owners = {("a.lib", 4): "one.obj", ("a.lib", 5): "two.obj"}
        first, second = [dict(object=f"A.LIB({b.member})", va=b.address, size=4, alignment=4,
                              input_section=".data", input_number=b.section) for b in entries.values()]
        for other in ([], [dict(second, size=8)], [dict(second, input_number=1)], [dict(second, alignment=16)],
                      [dict(second, object="b.lib(two.obj)")], [dict(second, input_section=".rdata")]):
            libdata.align_runtime([first] + other, owners, {"a.lib": entries})
            self.assertEqual(first["alignment"], 4)
        libdata.align_runtime([first, second], owners, {"a.lib": entries})
        self.assertEqual((first["alignment"], second["alignment"]), (16, 8))

    def setUp(self):
        self.retail = FakeRetail()
        self.regions = datasource.Regions(self.retail)

    def test_sdk_guid_needs_unique_aligned_readonly_contents_and_consistent_binding(self):
        guid = bytes.fromhex("d25ab5c14368274f88baff198a220182")
        with tempfile.TemporaryDirectory() as tmp:
            archive = Path(tmp) / "DXGUID.LIB"
            archive.touch()

            def placements(labels=None, relocs=(), pins=()):
                raw = build([(".rdata", FLAGS, guid, list(relocs))], labels or [symbol("_IID_example", 1)])
                with patch.object(libdata.crt_ident, "archive_members", return_value=[("guid.obj", raw)]):
                    return list(libdata.sdk_guid_sections(archive, lambda name: set(pins), self.retail, self.regions))

            address = RDATA + 0x1c0
            for va in (DATA + 0x100, address + 1, RDATA + 0x240):
                self.retail.patch(va, guid)
                self.assertEqual(placements(), [])
                self.retail.patch(va, bytes(16))
            self.retail.patch(address, guid)
            piece, = placements(pins=[address])
            self.assertEqual((piece["va"], piece["data"], piece["object"]), (address, guid, "DXGUID.LIB(guid.obj)"))
            self.assertEqual(placements(pins=[address + 16]), [])
            self.assertEqual(placements(relocs=[(0, 0, DIR32)]), [])
            self.assertEqual(placements(labels=[symbol("_a", 1), symbol("_b", 1)]), [])
            self.assertEqual(placements(labels=[symbol("_a", 1, 4)]), [])
            self.retail.patch(DATA + 0x100, guid)
            self.assertEqual(placements(), [])

    def test_grouped_sdk_guids_use_member_order_and_keep_available_records(self):
        guid = bytes(range(16))
        body = guid + guid
        address = RDATA + 0x1c0
        self.retail.patch(address, body)
        raw = build([(".rdata", FLAGS, body, [])], [symbol("_a", 1), symbol("_b", 1, 16)])
        with tempfile.TemporaryDirectory() as tmp:
            archive = Path(tmp) / "DXGUID.LIB"
            archive.touch()
            with patch.object(libdata.crt_ident, "archive_members", return_value=[("dxguid.obj", raw)]):
                pieces = list(libdata.sdk_guid_sections(archive, lambda _: set(), self.retail, self.regions))
                self.assertEqual([(p["va"], p["names"], p["data"]) for p in pieces],
                                 [(address, ["_a"], guid), (address + 16, ["_b"], guid)])
                self.assertEqual(libdata.available(pieces, [pieces[0]]), [pieces[1]])
                wrong = lambda name: {address} if name == "_b" else set()
                self.assertEqual(list(libdata.sdk_guid_sections(archive, wrong, self.retail, self.regions)), [])
                self.retail.patch(address + 64, body)
                self.assertEqual(list(libdata.sdk_guid_sections(archive, lambda _: set(), self.retail, self.regions)), [])

    def member(self, sections, symbols, locs=None, local=None, code=None):
        parsed = parse_coff_bytes(build(sections, symbols))
        locs = {"_table": {TABLE}} if locs is None else locs
        code = {9: 0x401010} if code is None else code
        return libdata.member_pieces("a.lib(b.obj)", parsed, local or {}, code,
                                     lambda name: locs.get(name, set()), self.retail, self.regions)

    def table(self, offsets=(0,), addend=3, leaf=b"archive string"):
        raw = struct.pack("<I", addend) * len(offsets) + b"suffix"
        sections = [(".data", FLAGS, raw, [(off, 1, DIR32) for off in offsets]), (".rdata", FLAGS, leaf, [])]
        return sections, [symbol("_table", 1), symbol("_str", 2)]

    def test_runtime_subsections_preserve_descriptor_relocation(self):
        array = LEAF + 0x20
        sections = [(".xdata$x", FLAGS, bytes(4), [(0, 1, DIR32)]),
                    (".rdata$r", FLAGS, b"base descriptor", [])]
        symbols = [symbol("??_R2Class@@8", 1), symbol("??_R1Class@@8", 2)]
        self.retail.patch(array, struct.pack("<I", LEAF))
        self.retail.patch(LEAF, sections[1][2])
        locations = {"??_R2Class@@8": {array}, "??_R1Class@@8": {LEAF}}
        base, table = sorted(self.member(sections, symbols, locs=locations), key=lambda p: p["va"])
        self.assertEqual(base["data"], b"base descriptor")
        self.assertEqual((table["va"], table["relocs"]), (array, [(0, f"??_R1Class@@8@pin{LEAF:08X}", DIR32)]))
        self.retail.patch(array, struct.pack("<I", LEAF + 4))
        self.assertEqual([base], self.member(sections, symbols, locs=locations))

    def test_referring_table_proves_local_literal_and_preserves_archive_addend(self):
        sections, symbols = self.table()
        self.retail.patch(TABLE, struct.pack("<I", LEAF + 3) + b"suffix")
        self.retail.patch(LEAF, b"archive string")
        pieces = libdata.available(self.member(sections, symbols), [])
        table, leaf = sorted(pieces, key=lambda p: -p["va"])
        self.assertEqual(datasource.section_boundaries(pieces),
                         ({TABLE: (".data", 4), LEAF: (".rdata", 4)},
                          {TABLE + 10: ".data", LEAF + 14: ".rdata"}))
        self.assertEqual((table["data"], table["relocs"]),
                         (sections[0][2], [(0, f"_str@pin{LEAF:08X}", DIR32)]))
        self.assertEqual((leaf["va"], leaf["data"], leaf["origin"]), (LEAF, b"archive string", "library"))

    def test_missing_table_pin_or_unverified_leaf_cannot_place_either(self):
        sections, symbols = self.table()
        self.retail.patch(TABLE, struct.pack("<I", LEAF + 3) + b"suffix")
        self.assertEqual(self.member(sections, symbols), [])
        self.retail.patch(LEAF, b"archive string")
        self.assertEqual(self.member(sections, symbols, locs={}), [])
        self.retail.patch(TABLE + 4, b"X")
        self.assertEqual(self.member(sections, symbols), [])

    def test_equivalent_archive_type_descriptors_use_a_verified_member(self):
        class_type = "??_R0?AVException@@@8"
        body = bytes(8) + b".?AVException@@\0"
        self.retail.patch(TABLE, body)

        def member(owner, selection=2, actual_name=class_type):
            labels = [(".data", 0, 1, coffgen.CLASS_STATIC, bytes(14) + bytes([selection])),
                      symbol(actual_name, 1)]
            parsed = parse_coff_bytes(build([(".data", FLAGS | coffgen.SCN_LNK_COMDAT, body, [])], labels))
            section, = libdata.member_pieces(owner, parsed, {}, {}, lambda _: {TABLE}, self.retail, self.regions)
            return section

        one, two = member("rtti.obj"), member("exception.obj")
        fold = libdata.fold_archive_rtti
        selected, = fold([two, one], {"rtti.obj": 0x401100, "exception.obj": 0x401200})
        self.assertEqual(selected["object"], "rtti.obj")
        self.assertNotIn("_archive_rtti", selected)
        self.assertEqual(fold([one, two], {"exception.obj": 0x401200})[0]["object"], "exception.obj")
        self.assertEqual(len(fold([one, two], {})), 2)
        for different in (member("other.obj", selection=1), member("other.obj", actual_name="_unrelated"),
                          dict(two, relocs=[(0, "_other", DIR32)]), dict(two, data=bytes(len(body))),
                          dict(two, _needs={("other.obj", TABLE, 4)})):
            self.assertEqual(len(fold([one, different], {"rtti.obj": 0x401100})), 2)

    def test_same_reference_must_resolve_consistently_across_slots(self):
        sections, symbols = self.table(offsets=(0, 4))
        self.retail.patch(TABLE, struct.pack("<II", LEAF + 3, LEAF + 35) + b"suffix")
        for address in (LEAF, LEAF + 32):
            self.retail.patch(address, b"archive string")
        self.assertEqual(self.member(sections, symbols), [])

    def test_file_local_symbol_uses_its_index_and_all_section_anchors_must_agree(self):
        raw = b"abcdefgh"
        sections = [(".data", FLAGS, raw, [])]
        symbols = [symbol("x", 1, 4, coffgen.CLASS_STATIC), symbol("_global", 1)]
        self.retail.patch(TABLE, raw)
        local = {0: {TABLE + 4}}
        self.assertEqual(self.member(sections, symbols, locs={"x": {TABLE + 4}}), [])
        pieces = self.member(sections, symbols, locs={}, local=local)
        self.assertEqual((pieces[0]["va"], pieces[0]["data"]), (TABLE, raw))
        self.assertEqual(self.member(sections, symbols, locs={"_global": {TABLE + 8}}, local=local), [])

    def test_conflicting_external_evidence_and_pointer_disagreement_are_rejected(self):
        sections, syms = self.table()
        self.retail.patch(TABLE, struct.pack("<I", LEAF + 3) + b"suffix")
        self.retail.patch(LEAF, b"archive string")
        for locs in ({"_table": {TABLE, TABLE + 16}}, {"_table": {TABLE}, "_str": {LEAF + 32}}):
            self.assertEqual(self.member(sections, syms, locs=locs), [])

    def test_unknown_external_and_unsupported_or_overlapping_relocations_are_rejected(self):
        syms = [symbol("_table", 1), symbol("_unbound", 0)]
        for relocs in ([(0, 1, DIR32)], [(0, 1, coffgen.REL_REL32)], [(0, 1, DIR32), (2, 1, DIR32)]):
            self.retail.patch(TABLE, bytes(8))
            locs = {"_table": {TABLE}}
            if len(relocs) == 2 or relocs[0][2] != DIR32:
                locs["_unbound"] = {0}
            self.assertEqual(self.member([(".data", FLAGS, bytes(8), relocs)], syms, locs=locs), [])

    def test_sized_common_must_fit_virtual_bss_and_belong_to_a_used_member(self):
        sections = [(".data", FLAGS, bytes(4), [(0, 1, DIR32)])]
        syms = [symbol("_table", 1), symbol("_buffer", 0, 100)]
        self.retail.patch(TABLE, struct.pack("<I", BSS))
        pieces = self.member(sections, syms)
        self.assertEqual([(p["va"], p["size"], p["data"]) for p in pieces], [(TABLE, 4, bytes(4)), (BSS, 100, None)])
        self.retail.patch(TABLE, struct.pack("<I", DATA + 0xfff))
        self.assertEqual(self.member(sections, syms), [])
        self.retail.patch(TABLE, struct.pack("<I", BSS))
        self.assertEqual(self.member(sections, syms, code={}), [])

    def test_weak_archive_pointer_links_against_a_proven_member_default(self):
        address = 0x401234
        self.retail.patch(LEAF, struct.pack("<I", address))
        sections = [(".rdata", 0x40300040, bytes(4), [(0, 1, DIR32)]),
                    (".text", 0x60300020, b"\xC3", [])]
        weak = ("_weak", 0, 0, 105, struct.pack("<II", 3, 2))
        labels = [symbol("_table", 1), weak, symbol("_default", 0), symbol("_default", 2)]
        pins = {"_table": {LEAF}, "_default": {address}}
        piece, = self.member(sections, labels, locs=pins, code={2: address})
        self.assertEqual(piece["relocs"], [(0, "_default", DIR32)])
        for wrong_pins, code in ((dict(pins, _weak={address + 1}), {2: address}),
                                 (dict(pins, _default={address, address + 1}), {2: address}),
                                 (pins, {2: address + 1}), (pins, {3: address})):
            self.assertEqual(self.member(sections, labels, locs=wrong_pins, code=code), [])
        invalid = (*weak[:4], struct.pack("<II", 1, 2))
        self.assertEqual(self.member(sections, [labels[0], invalid, *labels[2:]], locs=pins, code={2: address}), [])

    def test_bss_requires_zeros_in_file_and_has_no_raw_body_past_file(self):
        sec = [(".bss", 0xC0300080, 8, [])]
        syms = [symbol("_table", 1)]
        self.assertEqual(self.member(sec, syms), [])
        self.retail.patch(TABLE, bytes(8))
        self.assertEqual(self.member(sec, syms)[0]["data"], bytes(8))
        self.assertIsNone(self.member(sec, syms, locs={"_table": {BSS}})[0]["data"])

    def test_identical_pooled_strings_prefer_the_only_locally_referenced_member(self):
        data = b"library message\0"
        name = "??_C@_0P@STRING@"
        self.retail.patch(LEAF, data)

        def member(owner, observed, selection=2, flag=coffgen.SCN_LNK_COMDAT, symbol_name=name):
            section = (".rdata", 0x40300040 | flag, data, [])
            aux = bytes(14) + bytes([selection])
            labels = [(".rdata", 0, 1, coffgen.CLASS_STATIC, aux), symbol(symbol_name, 1)]
            parsed = parse_coff_bytes(build([section], labels))
            local = {2: {LEAF}} if observed else {}
            return libdata.member_pieces(owner, parsed, local, {5: 0x401010} if observed else {},
                                         lambda _: {LEAF}, self.retail, self.regions)[0]

        anchored = member("crt.obj", True)
        duplicate = member("unlinked.obj", False)
        selected, = libdata.available([duplicate, anchored], [])
        self.assertEqual((selected["object"], selected["data"]), ("crt.obj", data))
        self.assertNotIn("_pooled_string", selected)
        self.assertEqual(libdata.available([duplicate, anchored], [], rejected_extents=[(LEAF, len(data))]), [])
        for other in (member("also-linked.obj", True), member("not-comdat.obj", False, flag=0),
                      member("no-duplicates.obj", False, selection=1),
                      member("other-name.obj", False, symbol_name="??_C@_0P@OTHER@")):
            self.assertEqual(libdata.available([other, anchored], []), [])
        self.assertEqual(libdata.available([duplicate, member("no-proof.obj", False)], []), [])
        other = member("earlier.obj", True)
        order = {"earlier.obj": 0x403000, anchored["object"]: 0x405000}
        for copies in ([other, anchored, duplicate], [duplicate, anchored, other]):
            selected, = libdata.available(copies, [], first_code=order)
            self.assertEqual(selected["object"], "earlier.obj")
        for missing in ({"earlier.obj": 1}, {key: 1 for key in order}):
            self.assertEqual(libdata.available([other, anchored], [], first_code=missing), [])
        self.assertEqual(libdata.available([dict(other, alignment=8), anchored], [], first_code=order), [])

    def test_overlap_rejects_competing_claims_and_leaves_orphans_unclaimed(self):
        sections, syms = self.table()
        self.retail.patch(TABLE, struct.pack("<I", LEAF + 3) + b"suffix")
        self.retail.patch(LEAF, b"archive string")
        pieces = self.member(sections, syms)
        self.assertEqual(libdata.available(pieces, [{"va": TABLE + 1, "size": 1}]), [])
        competing = dict(pieces[0], object="another.lib(competing.obj)")
        self.assertEqual(libdata.available(self.member(sections, syms) + [competing], []), [])

    def test_direct_archive_reference_prefers_only_member_with_pinned_code(self):
        complete = {"va": TABLE, "size": 8, "names": ["_exit", "_type"], "offsets": [0, 4],
                    "object": "wincrt0.obj"}
        partial = {"va": TABLE, "size": 4, "names": ["_exit"], "offsets": [0],
                   "object": "dllcrt0.obj"}
        candidates = [partial, complete]
        direct = {("wincrt0.obj", TABLE, "_exit")}
        choose = libdata.prefer_referenced_member
        self.assertEqual(choose(candidates, {"wincrt0.obj"}, direct), [complete])
        self.assertEqual(choose(candidates, {"wincrt0.obj"}, set()), candidates)
        self.assertEqual(choose(candidates, {"dllcrt0.obj", "wincrt0.obj"}, direct), candidates)
        self.assertEqual(choose(candidates, set(), direct), candidates)
        other = dict(partial, names=["_other"])
        self.assertEqual(choose([other, complete], {"wincrt0.obj"}, direct), [other, complete])
        self.assertEqual(libdata.available([other, complete], []), [])

    def test_inferred_project_literal_requires_a_matching_definition(self):
        sections, syms = self.table()
        self.retail.patch(TABLE, struct.pack("<I", LEAF + 3) + b"suffix")
        self.retail.patch(LEAF, b"archive string")
        pieces = self.member(sections, syms)
        leaf = next(p for p in pieces if p["va"] == LEAF)
        project = dict(leaf, object="p.obj", origin="project")
        self.assertEqual([p["va"] for p in libdata.available(pieces, [project])], [TABLE])
        for mismatch in ({"names": ["wrong"]}, {"data": b"X" * leaf["size"]}, {"size": 1}):
            self.assertEqual(libdata.available(pieces, [dict(project, **mismatch)]), [])

    def test_link_rejection_drops_dependent_table_and_orphan_leaf_on_retry(self):
        sections, syms = self.table()
        self.retail.patch(TABLE, struct.pack("<I", LEAF + 3) + b"suffix")
        self.retail.patch(LEAF, b"archive string")
        pieces = self.member(sections, syms)
        table, leaf = sorted(pieces, key=lambda p: -p["va"])
        for failed in (table, leaf):
            rejected = {(failed["va"], failed["size"])}
            self.assertEqual(libdata.available(pieces, [], rejected_extents=rejected), [])
        project = dict(leaf, object="p.obj", origin="project")
        self.assertEqual(libdata.available(pieces, [project], rejected_extents={(LEAF, leaf["size"])}), [])

    def test_per_site_conflicts_follow_the_original_symbol_index_and_member_identity(self):
        raw = self.retail.fill(TABLE, 4)
        object_bytes = build([(".text", 0x60000020, bytes(8), [(0, 0, DIR32), (4, 0, DIR32)]),
                              (".data", FLAGS, raw, [])], [symbol("_global", 2)])
        layout = {"sections": [{"library": "LIBCMT.LIB", "member_index": 0, "member": "a.obj",
                                "section": 1, "addr": "0x401010"}]}
        copy = Path("tail/libcmt_0000.obj")
        resolver = datasource.Resolver({"_global": TABLE})
        sites = {copy: {(1, 0): ("_global", TABLE + 4), (1, 4): ("_global", TABLE)}}

        def archive(path):
            return [("a.obj", object_bytes)] if path.name == "LIBCMT.LIB" else []

        args = (Path("."), layout, {}, resolver, self.retail, self.regions, [])
        with patch.object(libdata.crt_ident, "archive_members", side_effect=archive):
            self.assertEqual(libdata.placements(*args, tail_sites=sites), [])
            # Metadata from another archive version must not attach to the object at this index.
            layout["sections"][0]["member"] = "other.obj"
            piece, = libdata.placements(*args, tail_sites=sites)
            self.assertEqual(piece["data"], raw)

    def test_data_only_member_comes_from_actual_archive_and_keeps_project_priority(self):
        raw = b"0123456789abcdef"
        uuid = build([(".rdata", FLAGS, raw, [])], [symbol("_IID_A", 1)])
        self.retail.patch(LEAF, raw)
        resolver = datasource.Resolver({"_IID_A": LEAF})

        def archive(path):
            return [("guid.obj", uuid)] if path.name == "UUID.LIB" else []
        with patch.object(libdata.crt_ident, "archive_members", side_effect=archive):
            args = (Path("."), {"sections": []}, {}, resolver, self.retail, self.regions)
            piece, = libdata.placements(*args, [])
            self.assertEqual((piece["object"], piece["data"]), ("UUID.LIB(guid.obj)", raw))
            self.assertEqual(libdata.placements(*args, [{"va": LEAF, "size": 16}]), [])
            self.assertEqual(libdata.placements(*args, [], rejected_extents={(LEAF, 16)}), [])

    def test_crt_entry_requires_known_target_and_a_unique_slot_within_its_sentinels(self):
        initializer = 0x401020
        sections = [(".CRT$XIC", FLAGS, bytes(4), [(0, 1, DIR32)])]
        symbols = [symbol("_pinit", 1, storage=coffgen.CLASS_STATIC), symbol("_init", 0)]
        parsed = parse_coff_bytes(build(sections, symbols))
        locations = {"___xi_a": {TABLE}, "___xi_z": {TABLE + 12}, "_init": {initializer}}
        self.retail.patch(TABLE + 4, struct.pack("<I", initializer))
        self.retail.patch(TABLE + 16, struct.pack("<I", initializer))

        def pieces():
            return list(libdata.crt_pieces("LIBCMT.LIB(init.obj)", parsed, {}, lambda name: locations.get(name, set()),
                                          self.retail, self.regions))

        piece, = pieces()
        self.assertEqual((piece["va"], piece["relocs"]),
                         (TABLE + 4, [(0, f"_init@pin{initializer:08X}", DIR32)]))
        locations["_init"].clear()
        self.assertEqual(pieces(), [])
        locations["_init"].add(initializer)
        self.retail.patch(TABLE + 8, struct.pack("<I", initializer))
        self.assertEqual(pieces(), [])
