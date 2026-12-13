#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check crt_ident's archive parsing, relocation masking and placement on synthetic data."""

import struct
import unittest

import crt_ident


def obj_with_text(code, reloc_offsets=(), target=None, reloc_type=0x14):
    """Minimal COFF object with one .text section and one external symbol."""
    hdr_size, sec_hdr = 20, 40
    rawptr = hdr_size + sec_hdr
    relptr = rawptr + len(code)
    relocs = b"".join(struct.pack("<IIH", o, int(target is not None), reloc_type) for o in reloc_offsets)
    symptr = relptr + len(relocs)
    sec = struct.pack("<8sIIIIIIHHI", b".text", 0, 0, len(code), rawptr, relptr, 0, len(reloc_offsets), 0,
                      0x60500020)
    sym = struct.pack("<8sIhHBB", b"_f", 0, 1, 0x20, 2, 0)
    if target is not None:
        sym += struct.pack("<8sIhHBB", target.encode(), 0, 0, 0, 2, 0)
    return struct.pack("<HHIIIHH", 0x14C, 1, 0, symptr, len(sym) // 18, 0, 0) + sec + code + relocs + sym + struct.pack("<I", 4)


def archive(members):
    out = b"!<arch>\n" + b"/".ljust(16) + b"0".ljust(12 + 6 + 6 + 8) + b"4".ljust(10) + b"`\n" + b"\0\0\0\0"
    for name, body in members:
        out += (name + "/").ljust(16).encode() + b"0".ljust(12 + 6 + 6 + 8) + str(len(body)).ljust(10).encode() + b"`\n" + body
        if len(body) & 1:
            out += b"\n"
    return out


class CrtIdentTests(unittest.TestCase):
    def test_archive_and_masking(self):
        code = b"\x55\x8b\xec\xe8\0\0\0\0\x5d\xc3"
        import tempfile, pathlib
        with tempfile.TemporaryDirectory() as d:
            p = pathlib.Path(d) / "x.lib"
            p.write_bytes(archive([("a.obj", obj_with_text(code, [4]))]))
            (name, obj), = crt_ident.archive_members(p)
        self.assertEqual(name, "a.obj")
        (sec,) = crt_ident.code_sections(obj)
        self.assertEqual(sec["mask"], bytes([0, 0, 0, 0, 1, 1, 1, 1, 0, 0]))
        self.assertEqual(sec["symbols"], [("_f", 0, True)])
        sec["runs"] = crt_ident.runs(sec)
        tail = b"\xcc" * 3 + b"\x55\x8b\xec\xe8\x12\x34\x56\x78\x5d\xc3" + b"\xcc" * 3
        self.assertEqual(crt_ident.candidates(sec, tail), [3])

    def test_identical_local_helpers_follow_their_own_member(self):
        # Each caller has a COFF reference to section 2 in its own member.
        # The identical helper bytes cannot establish these identities by themselves.
        coff = crt_ident.coffgen
        builder = coff.ObjectWriter()
        builder.add_code_comdat(["_caller"], 5, fill=b"\xe8\x02\0\0\0",
                                relocs=[(1, "_helper", coff.REL_REL32)])
        builder.add_code_comdat(["_helper"], 4)
        raw = bytearray(builder.build())
        table, = struct.unpack_from("<I", raw, 8)
        index, = [row[0] for row in coff.read_symbols(raw) if row[1] == "_helper"]
        struct.pack_into("<I", raw, table + 18 * index + 8, 1)
        raw[table + 18 * index + 16] = coff.CLASS_STATIC
        first, helper = crt_ident.code_sections(raw)
        self.assertEqual(first["local_calls"], [(1, 2, 1)])
        self.assertFalse(first["calls"])
        first.update(id=0, member_key=0, cands=[0])
        second = dict(first, id=1, member_key=1, cands=[5])
        helper.update(id=2, member_key=0, cands=[12, 20])
        other = dict(helper, id=3, member_key=1)
        tail = b"\xe8" + struct.pack("<i", 20 + 3 - 5) + b"\xe8" + struct.pack("<i", 12 + 3 - 10)
        placed = {0: 0, 1: 5, 2: 12, 3: 20}
        self.assertEqual(crt_ident.referenced_sections([first, second, helper, other], tail, {}, placed),
                         {2: 20, 3: 12})
        first["cands"] = [0, 3]
        self.assertEqual(crt_ident.referenced_sections([first, second, helper, other], tail, {}, placed),
                         {3: 12})

    def test_census_rejects_a_name_at_multiple_addresses(self):
        def row(pos):
            return {"name": "_callee", "address": hex(pos), "size": "3"}
        self.assertEqual(crt_ident.named_extents([row(32), row(32)], 16), {"_callee": (16, 3)})
        self.assertIsNone(crt_ident.named_extents([row(32), row(64), row(32)], 16)["_callee"])

    def test_named_rel32_places_complete_body_before_a_one_byte_suffix(self):
        # Object addend +2: the linked operand refers to callee+2.
        (caller,) = crt_ident.code_sections(obj_with_text(b"\xe8\x02\0\0\0", [1], "_callee"))
        self.assertEqual(caller["calls"], [(1, "_callee")])
        caller.update(id=0, member_key=0, cands=[0])
        callee = {"id": 1, "member_key": 1, "cands": [10, 20], "size": 3, "align": 1,
                  "symbols": [("_callee", 0, True)], "calls": []}
        suffix = {"id": 2, "member_key": 2, "cands": [12], "size": 1, "align": 1,
                  "symbols": [("_other", 0, True)], "calls": []}
        secs = [caller, callee, suffix]
        fn = {"_f": (0, 5), "_callee": (10, 3)}
        tail = b"\xe8\x07\0\0\0" + bytes(5) + b"\x33\xc0\xc3"
        anchors = crt_ident.referenced_sections(secs, tail, fn, {0: 0})
        self.assertEqual(anchors, {1: 10})
        for hypothetical in ({}, {0: 1}):
            self.assertFalse(crt_ident.referenced_sections(secs, tail, fn, hypothetical))
        placed, _, _ = crt_ident.identify(secs, tail, {**anchors, 0: 0, 2: 12})
        self.assertEqual(placed, {1: 10, 0: 0})
        for extent in ((20, 3), (10, 1), (11, 3)):
            with self.subTest(extent=extent):
                self.assertFalse(crt_ident.referenced_sections(secs, tail, {**fn, "_callee": extent}, {0: 0}))
        self.assertFalse(crt_ident.referenced_sections(secs + [dict(callee, id=3)], tail, fn, {0: 0}))
        second = dict(caller, id=3, cands=[15], symbols=[("_second", 0, True)])
        conflict = tail.ljust(15, b"\0") + b"\xe8\x02\0\0\0"
        self.assertFalse(crt_ident.referenced_sections(secs + [second], conflict, {**fn, "_second": (15, 5)}, {0: 0, 3: 15}))

    def test_conflicting_alias_positions_and_overlapping_bodies_have_no_anchor(self):
        caller = {"id": 0, "size": 10, "symbols": [("_caller", 0, True)], "cands": [0],
                  "calls": [(1, "_first"), (6, "_second")], "data": bytes(10)}
        first = {"id": 1, "size": 3, "symbols": [("_first", 0, True)], "cands": [20], "calls": []}
        for second_va, alias, expected in [(20, True, {1: 20}), (24, True, {}),
                                           (22, False, {}), (23, False, {1: 20, 2: 23})]:
            with self.subTest(addr=second_va, alias=alias):
                tail = b"\xe8" + struct.pack("<i", 20 - 5) + b"\xe8" + struct.pack("<i", second_va - 10)
                fn = {"_caller": (0, 10), "_first": (20, 3), "_second": (second_va, 3)}
                if alias:
                    callees = [dict(first, symbols=first["symbols"] + [("_second", 0, True)],
                                    cands=[20, second_va])]
                else:
                    callees = [first, dict(first, id=2, symbols=[("_second", 0, True)], cands=[second_va])]
                self.assertEqual(crt_ident.referenced_sections([caller, *callees], tail, fn, {0: 0}), expected)

    def test_identify_uses_member_contiguity(self):
        def sec(i, member, size, cands):
            return {"id": i, "member_key": member, "cands": cands, "size": size, "align": 1, "order": (0, member, i)}
        # section 1 is unique; section 2 (same member) matches at 20 and 50, only 20 touches section 1
        secs = [sec(0, 0, 10, [10]), sec(1, 0, 10, [20, 50])]
        placed, alive, inferred = crt_ident.identify(secs, bytes(100))
        self.assertEqual(placed, {0: 10, 1: 20})
        self.assertFalse(alive)

    def test_archive_census_anchors_complete_body_with_corroborating_rel32(self):
        # Relocation fields alone cannot distinguish these two five-byte bodies.
        (section,) = crt_ident.code_sections(obj_with_text(b"\xe8\x02\0\0\0", [1], "_callee"))
        section.update(id=0, cands=[0, 5], library="LIBCMT.LIB", member=r"build\test\func.obj")
        tail = b"\xe8" + struct.pack("<i", 22 - 5) + b"\xe8" + struct.pack("<i", 32 - 10)
        base = 0x400000
        source = {"address": hex(base), "size": "5", "symbol": "_f",
                  "library": "libcmt.lib", "object": "FUNC.OBJ"}
        target = dict(source, address=hex(base + 20), symbol="_callee")
        self.assertEqual(crt_ident.catalogue_sections([section], tail, [source, target], base), {0: 0})
        for rows in (
            [source],
            [dict(source, size="4"), target],
            [dict(source, library="libcpmt.lib"), target],
            [dict(source, object="other.obj"), target],
            [dict(source, symbol="_other"), target],
            [source, dict(target, address=hex(base + 30))],
            [source, target, dict(target, address=hex(base + 30))],
            [source, dict(source, address=hex(base + 5)), target],
        ):
            with self.subTest(rows=rows):
                self.assertFalse(crt_ident.catalogue_sections([section], tail, rows, base))

    def test_archive_census_distinguishes_wrappers_by_import_slot(self):
        base = 0x400000
        tail = b"\xff\x15" + struct.pack("<I", 0x5000) + b"\xff\x15" + struct.pack("<I", 0x5004)
        sections, rows = [], []
        for i, symbol in enumerate(("_R", "_W")):
            (sec,) = crt_ident.code_sections(obj_with_text(b"\xff\x15\0\0\0\0", [2], "__imp_" + symbol, 6))
            sec.update(id=i, cands=[0, 6], library="lib.lib", member="check.obj", symbols=[(symbol, 0, True)])
            sections.append(sec)
            rows.append({"address": hex(base + i * 6), "size": "6", "symbol": symbol,
                         "library": "lib.lib", "object": "check.obj"})
        slots = [(0x5000, "_R"), (0x5004, "_W")]
        for imports, expected in (
            (slots, {0: 0, 1: 6}),
            ([], {}),
            ([(0x5004, "_R"), (0x5000, "_W")], {}),
            (slots + [(0x5008, "_R")], {1: 6}),
        ):
            with self.subTest(imports=imports):
                actual = crt_ident.catalogue_sections(sections, tail, rows, base, imports=imports)
                self.assertEqual(actual, expected)

    def test_archive_census_validates_data_pointer_and_addend(self):
        (section,) = crt_ident.code_sections(obj_with_text(b"\xa1\xfc\xff\xff\xff\xc3", [1], "_locale", 6))
        self.assertEqual(section["pointers"], [(1, "_locale")])
        self.assertFalse(section["calls"])
        section.update(id=0, cands=[0], library="LIBCMT.LIB", member="lconv.obj")
        base = 0x400000
        tail = b"\xa1" + struct.pack("<I", base + 0xFC) + b"\xc3"
        library = [{"address": hex(base), "size": "6", "symbol": "_f",
                    "library": "LIBCMT.LIB", "object": "lconv.obj"}]
        data = {"address": hex(base + 0x100), "symbol": "_locale"}
        self.assertEqual(crt_ident.catalogue_sections([section], tail, library, base, [data]), {0: 0})
        wrong = dict(data, address=hex(base + 0x10C))
        for rows in ([], [wrong], [data, wrong]):
            with self.subTest(rows=rows):
                self.assertFalse(crt_ident.catalogue_sections([section], tail, library, base, rows))

    def test_catalogue_anchors_adjacent_public_entries_from_a_corroborated_caller(self):
        caller = {"id": 0, "cands": [0], "size": 10, "library": "LIBCMT.LIB", "member": "caller.obj",
                  "symbols": [("_caller", 0, True)], "data": bytes(10),
                  "calls": [(1, "_src"), (6, "_copy")], "pointers": []}
        copy = {"id": 1, "cands": [16], "size": 7, "library": "LIBCMT.LIB", "member": "copy.obj",
                "symbols": [("_copy", 0, True), ("_append", 3, True)], "calls": [], "pointers": []}
        clone = dict(copy, id=2, member="alias.obj")
        sections = [caller, copy, clone]
        base = 0x400000
        tail = b"\xe8" + struct.pack("<i", 30 - 5) + b"\xe8" + struct.pack("<i", 16 - 10) + bytes(22)

        def row(addr, size, name, obj):
            return {"address": hex(base + addr), "size": str(size), "symbol": name, "library": "LIBCMT.LIB",
                    "object": obj}

        rows = [row(0, 10, "_caller", "caller.obj"), row(30, 2, "_src", "src.obj"),
                row(16, 3, "_copy", "copy.obj"), row(19, 4, "_append", "copy.obj")]
        self.assertEqual(crt_ident.catalogue_sections(sections, tail, rows, base), {0: 0, 1: 16})
        self.assertEqual(crt_ident.catalogue_sections(sections, tail, rows[:-1], base), {0: 0})
        self.assertFalse(crt_ident.catalogue_sections(sections, tail, rows[2:], base))
        code_pointer = {"address": hex(base + 19), "symbol": "_append"}
        self.assertEqual(crt_ident.catalogue_sections(sections, tail, rows[2:], base, [code_pointer]), {1: 16})
        wrong = dict(code_pointer, address=hex(base + 20))
        self.assertFalse(crt_ident.catalogue_sections(sections, tail, rows[2:], base, [code_pointer, wrong]))

    def test_identical_siblings_are_order_inferred(self):
        def sec(i, size, cands):
            return {"id": i, "member_key": 0, "cands": cands, "size": size, "align": 1, "order": (0, 0, i)}
        placed, alive, inferred = crt_ident.identify([sec(0, 8, [0, 100]), sec(1, 8, [0, 100]), sec(2, 4, [150])], bytes(200))
        self.assertEqual(placed, {0: 0, 1: 100, 2: 150})
        self.assertEqual(inferred, {0, 1})
        # without a placed sibling nothing is invented
        placed, alive, inferred = crt_ident.identify([sec(0, 8, [0, 100]), sec(1, 8, [0, 100])], bytes(200))
        self.assertFalse(placed)


if __name__ == "__main__":
    unittest.main()
