#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check the data layout measurement on hand-made maps, objects and images."""

import struct
from unittest.mock import patch
import sys
import unittest
from pathlib import Path
from types import SimpleNamespace

sys.path.insert(0, str(Path(__file__).resolve().parent))
import data_layout

MAP = """ strict

 Start         Length     Name                   Class
 0001:00000000 00000100H .text                   CODE
 0002:00000000 00000010H .rdata                  DATA
 0003:00000000 00000008H .CRT$XCU                DATA
 0003:00000010 00000020H .data                   DATA
 0003:00000030 00000010H .bss                    DATA

  Address         Publics by Value              Rva+Base     Lib:Object

 0001:00000000       _f                         00401000 f   a.obj
 0001:00000040       _g                         00401040 f   b.obj
 0002:00000000       ??_7A@@6B@                 00402000     a.obj
 0002:00000008       __imp__Sleep@4             00402008     KERNEL32:KERNEL32.dll
 0003:00000010       ?x@?%Y:\\build\\hdr\\abc\\g.h123@@3NB 00403010     a.obj
 0003:00000020       _tz                        00403020     LIBCMT:tzset.obj
 0003:00000030       ?y@?4??f@@3HA              00403030     <common>
 0001:00000080       _Sleep@4                   00401080 f   kernel32:KERNEL32.dll

 Static symbols

 0001:00000060       _$E2                       00401060 f   b.obj
"""


def pe(sections, directories=(), base=0x400000, characteristics=0x10F):
    """A PE32 image: sections [(name, RVA, bytes)], directories {index: (RVA, size)}."""
    nsec, opt = len(sections), 0xE0
    header = bytearray(0x400)
    struct.pack_into("<I", header, 0x3C, 0x40)
    header[0x40:0x44] = b"PE\0\0"
    struct.pack_into("<HHIIIHH", header, 0x44, 0x14C, nsec, 0, 0, 0, opt, characteristics)
    struct.pack_into("<H", header, 0x58, 0x10B)
    struct.pack_into("<I", header, 0x58 + 28, base)
    struct.pack_into("<I", header, 0x58 + 92, 16)
    for index, (rva, size) in dict(directories).items():
        struct.pack_into("<II", header, 0x58 + 96 + 8 * index, rva, size)
    image, raw = bytes(header), 0x400
    for i, (name, rva, body) in enumerate(sections):
        table = bytearray(40)
        struct.pack_into("<8sIIII", table, 0, name.encode(), len(body), rva, len(body), raw + sum(
            len(b) for _, _, b in sections[:i]))
        image = image[:0x58 + opt + 40 * i] + bytes(table) + image[0x58 + opt + 40 * (i + 1):]
    return image + b"".join(body for _, _, body in sections)


def import_section(rva, dlls):
    """An .rdata body at `rva` holding an IAT, then an import directory, for {DLL: [names]}."""
    body = bytearray(0x200)
    names_at, iat_at, desc_at = 0x100, 0, 0x80
    for dll, funcs in dlls:
        first = iat_at
        for func in funcs:
            if isinstance(func, int):
                struct.pack_into("<I", body, iat_at, 0x80000000 | func)
            else:
                struct.pack_into("<I", body, iat_at, rva + names_at)
                body[names_at + 2:names_at + 3 + len(func)] = func.encode() + b"\0"
                names_at += len(func) + 4
            iat_at += 4
        iat_at += 4
        body[names_at:names_at + len(dll) + 1] = dll.encode() + b"\0"
        struct.pack_into("<IIIII", body, desc_at, 0, 0, 0, rva + names_at, rva + first)
        names_at += len(dll) + 2
        desc_at += 20
    return bytes(body), (rva + 0x80, 20 * (len(dlls) + 1)), (rva, iat_at)


def symbol(name, va, kind="global", obj="a.obj", project=True, size=4):
    return {"name": name, "va": va, "kind": kind, "object": obj, "project": project, "size": size}


class NamesAndMapTests(unittest.TestCase):
    def test_anonymous_namespaces_and_owners(self):
        self.assertEqual(data_layout.normal_name("?x@?%Y:\\build\\hdr\\abc\\g.h123@@3NB"), "?x@?%@@3NB")
        self.assertEqual(data_layout.owner_name("LIBCMT.LIB(build\\intel\\mt_obj\\tzset.obj)"), "tzset.obj")
        self.assertEqual(data_layout.owner_name("LIBCMT:tzset.obj"), "tzset.obj")
        self.assertEqual(data_layout.owner_name("Audio.obj"), "audio.obj")
        self.assertEqual(data_layout.archive_name("DXGUID.LIB(guid0.obj)"), "DXGUID.LIB")
        self.assertEqual(data_layout.archive_name("a.obj"), "project")

    def test_read_map_gives_contributions_and_rows(self):
        contributions, rows = data_layout.read_map(MAP)
        self.assertIn((".CRT$XCU", 0x403000, 8), contributions)
        self.assertIn((".bss", 0x403030, 0x10), contributions)
        self.assertIn(("a.obj", "?x@?%@@3NB", 0x403010), rows)
        self.assertIn(("<common>", "?y@?4??f@@3HA", 0x403030), rows)
        self.assertIn(("b.obj", "_$E2", 0x401060), rows)
        self.assertIn(("kernel32.dll", "_Sleep@4", 0x401080), rows)


class LocateTests(unittest.TestCase):
    def test_own_object_then_map_then_unique_name(self):
        _, rows = data_layout.read_map(MAP)
        placed = [symbol("_static", 0x7000), symbol("?x@?%Y:\\other\\g.h9@@3NB", 0x7008),
                  symbol("?y@?4??f@@3HA", 0x7010, obj="c.obj"), symbol("_tz", 0x7020, obj="LIBCMT.LIB(x\\tzset.obj)"),
                  symbol("_absent", 0x7030)]
        found = data_layout.locate(placed, rows, {("a.obj", "_static"): 0x403018})
        self.assertEqual(found, [(0x403018, "a.obj"), (0x403010, "a.obj"), (0x403030, "<common>"),
                                 (0x403020, "tzset.obj"), (None, None)])


class AliasTests(unittest.TestCase):
    def resolve(self, *, second=0x403000, body=b"abcd", prefix=b"\x8b\x15", providers=("x.obj",)):
        def build(data, target, other, opcode):
            text = b"\x8b\x15" + struct.pack("<I", target + 4) + opcode + struct.pack("<I", other - 4) + b"\x90\xc3"
            return data_layout.Image(pe([(".text", 0x1000, text), (".data", target - 0x400000, data)]))

        retail = build(b"abcd", 0x402000, 0x402000, b"\x8b\x15")
        image = build(body, 0x403000, second, prefix)
        entries = [symbol("_old", 0x402000), symbol("_existing", 0x402000)]
        locations = [(None, None), (0x404000, "b.obj")]
        refs = [(0x401002, "_new", 4), (0x401008, "_new", 0xfffffffc)]
        definitions = {(owner, "_new"): 0x403000 for owner in providers}
        data_layout.locate_aliases(entries, locations, refs, [], definitions, retail, image)
        self.assertEqual(locations[1], (0x404000, "b.obj"))
        return locations[0]

    def test_following_push_requires_a_known_target_and_operand_relocation(self):
        def build(dest, arg, opcode):
            code = b"\x8b\x15" + struct.pack("<I", dest) + opcode + struct.pack("<I", arg)
            return data_layout.Image(pe([(".text", 0x1000, code), (".data", dest - 0x400000, b"text")]))

        retail = build(0x402000, 0x402010, b"\x68")
        entries = [symbol("_old", 0x402000), symbol("_arg", 0x402010)]
        refs = [(0x401002, "_new", 0), (0x401007, "_arg", 0)]
        for arg, opcode, sites, accept in ((0x403020, b"\x68", refs, True), (0x403020, b"\x68", refs[:1], False),
                                           (0x403021, b"\x68", refs, False), (0x403020, b"\x6a", refs, False)):
            locations = [(None, None), (0x403020, "a.obj")]
            native = build(0x403000, arg, opcode)
            data_layout.locate_aliases(entries, locations, sites, [], {("a.obj", "_new"): 0x403000}, retail, native)
            self.assertEqual(locations[0], (0x403000, "a.obj") if accept else (None, None))

    def test_private_float_requires_a_unique_definition_in_the_expected_object(self):
        value = struct.pack("<d", 2.5)
        entries = [symbol("_real", 0x402000, "float", "a.obj", size=8),
                   symbol("_real", 0x402008, "float", "b.obj", size=8)]
        rows = [("a.obj", "_real", 0x402000)]
        code = b"\xdc\x05" + struct.pack("<I", 0x402008) + b"\x90\xc3"
        image = data_layout.Image(pe([(".text", 0x1000, code), (".rdata", 0x2000, value * 2)]))
        for providers in (("b.obj",), ("c.obj",), ("b.obj", "c.obj")):
            definitions = {(owner, "_local"): 0x402008 for owner in providers}
            found = data_layout.locate(entries, rows, definitions)
            confirmed = data_layout.locate_aliases(entries, found, [(0x401002, "_local", 0)],
                                                    rows, definitions, image, image)
            accept = providers == ("b.obj",)
            self.assertEqual(found[1], (0x402008, "b.obj") if accept else found[0])
            self.assertEqual(confirmed, {("b.obj", "_local")} if accept else set())

    def test_split_string_overrides_only_the_wrong_copy_from_another_object(self):
        def build(dest, text):
            code = b"\x8b\x15" + struct.pack("<I", dest) + b"\x90\xc3"
            return data_layout.Image(pe([(".text", 0x1000, code), (".data", 0x2000, b"0\0xx" + text)]))

        retail = build(0x402004, b"0\0")
        entries = [symbol("_zero", 0x402000, "string", "a.obj", size=2),
                   symbol("_zero", 0x402004, "string", "b.obj", size=2)]
        rows = [("a.obj", "_zero", 0x402000), ("b.obj", "_other", 0x402004)]
        definitions = {(owner, name): va for owner, name, va in rows}
        definitions["c.obj", "_other"] = 0x402004
        definitions["d.obj", "_other"] = 0x402008
        refs = [(0x401002, "_other", 0)]
        for text, sites, listed, accept in (
                (b"0\0", refs, rows, True), (b"1\0", refs, rows, False),
                (b"0\0", [], rows, False), (b"0\0", refs, rows[:1], False),
                (b"0\0", refs + [(0x401002, "_zero", 0)], rows, False)):
            with self.subTest(text=text, sites=sites, listed=listed):
                found = data_layout.locate(entries, listed, definitions)
                self.assertEqual(found, [(0x402000, "a.obj")] * 2)
                confirmed = data_layout.locate_aliases(entries, found, sites, listed, definitions,
                                                       retail, build(0x402004, text))
                self.assertEqual(found[0], (0x402000, "a.obj"))
                self.assertEqual(found[1], (0x402004, "b.obj") if accept else found[0])
                self.assertEqual(confirmed, {("b.obj", "_other"), ("c.obj", "_other")} if accept else set())

    def test_renamed_storage_uses_both_positive_and_negative_addends(self):
        self.assertEqual(self.resolve(), (0x403000, "x.obj"))

    def test_renamed_storage_requires_consistent_sites_owner_and_complete_bytes(self):
        for change in (dict(second=0x403004), dict(body=b"abcx"), dict(prefix=b"\x8b\x05"),
                       dict(providers=()), dict(providers=("x.obj", "y.obj"))):
            with self.subTest(change=change):
                self.assertEqual(self.resolve(**change), (None, None))


class SectionBaseTests(unittest.TestCase):
    def obj(self):
        sec = lambda n, name, flags, data=b"", relocs=(): SimpleNamespace(
            number=n, name=name, flags=flags, data=data, relocs=list(relocs))
        code = sec(1, ".text", 0x60000020, b"\xa1\x04\0\0\0" + bytes(11),
                   [SimpleNamespace(offset=1, symbol=3, type=data_layout.REL_DIR32)])
        sym = lambda i, name, section, value, storage: SimpleNamespace(
            index=i, name=name, section=section, value=value, storage=storage)
        symbols = [sym(0, "_f", 1, 0, 2), sym(1, "_local_fn", 1, 8, 3), sym(2, ".data", 2, 0, 3),
                   sym(3, "_counter", 2, 4, 3), sym(4, "_shown", 2, 8, 2)]
        return SimpleNamespace(sections=[code, sec(2, ".data", 0xC0000040, bytes(16))], symbols=symbols,
                               by_index={s.index: s for s in symbols})

    def test_report_reads_each_project_object_once_and_keeps_unknown_statics(self):
        image = pe([(".text", 0x1000, bytes(64)), (".rdata", 0x2000, bytes(32)),
                    (".data", 0x3000, bytes(64))])
        placement = {"symbols": [[".data", 0x403108, 4, "_shown", "global", "a.obj"]]}
        with (patch.object(Path, "read_bytes", return_value=b"object") as read,
              patch.object(data_layout, "CoffObject", return_value=self.obj()) as parse):
            report = data_layout.report(placement, image, image, MAP, [Path("a.obj")], {})
        read.assert_called_once()
        parse.assert_called_once_with(b"object")
        self.assertEqual(report["project_data_without_original_address"], {".data": 1})
        self.assertEqual(report["project_data_without_original_address_common"], [(".data _counter", 1)])

    def test_duplicate_basenames_cannot_borrow_each_others_anchors(self):
        paths = [Path("one/a.obj"), Path("other/A.obj")]
        image = SimpleNamespace(dword=lambda va: None)
        with (patch.object(Path, "read_bytes", return_value=b"object"),
              patch.object(data_layout, "CoffObject", side_effect=[self.obj(), self.obj()])):
            result = data_layout.object_symbols(paths, [("a.obj", "_shown", 0x403108)], image)
        self.assertEqual(result, {})

    def test_merged_bss_uses_the_placed_uninitialised_group_before_alignment(self):
        image = data_layout.Image(pe([(".data", 0x3000, bytes(0x80))]))
        obj = self.obj()
        sec = obj.sections[1]
        sec.name = ".abss"
        rows = [("a.obj", "_shown", 0x403018)]
        groups = [(".abss", 0x403010, 0x10), (".bss", 0x403030, 0x40)]
        for flags, expected in [(0xC0000040, 0x403030), (0xC0000080, 0x403010)]:
            sec.flags = flags
            bases = set()
            data_layout.object_symbols([], rows, image, members=[("a.obj", obj)], bss_bases=bases)
            self.assertEqual(data_layout.linked_bss_start(image, groups, bases), expected)

    def test_linked_table_spacing_requires_two_complete_images_and_no_relocations(self):
        start = 0x401000
        body = b"abcd" + bytes(4) + b"efgh" + bytes(4) + b"ijkl"
        retail = data_layout.Image(pe([(".data", 0x1000, body)]))
        changed = data_layout.Image(pe([(".data", 0x1000, b"x" + body[1:])]))
        pieces = [(".data", start + off, 4) for off in (0, 8, 16)]

        def gaps(original=retail, linked=retail, relocs=(), align=0xC0500040):
            storage = data_layout.InputStorage(original, linked)
            obj = self.obj()
            sec = obj.sections[1]
            sec.flags, sec.data, sec.relocs = 0xC0300040, body[:12], relocs
            storage.add(obj, {2: start})
            sec.flags, sec.data, sec.relocs = align, body[16:], ()
            storage.add(obj, {2: start + 16})
            return data_layout.file_backed_gaps(pieces, original, linked_tables=storage.tables)[".data"]

        result = gaps()
        self.assertEqual(result["linked_input_bytes"], 4)
        self.assertEqual(result["input_alignment_bytes"], 4)
        self.assertEqual(result["unexplained_bytes"], 0)
        self.assertEqual(gaps(align=0xC0300040)["unexplained_bytes"], 4)
        for invalid in (gaps(original=changed), gaps(linked=changed), gaps(relocs=(1,))):
            self.assertEqual(invalid["unexplained_bytes"], 8)

    def test_zero_fill_splits_a_gap_across_input_and_common_boundaries(self):
        storage = data_layout.InputStorage()
        obj = self.obj()
        sec = obj.sections[1]
        sec.name, sec.flags, sec.data = ".bss", 0xC0300080, bytes(5)
        obj.symbols.append(SimpleNamespace(name="_common", storage=2, section=0, value=12))
        storage.add(obj, {2: 0x1000})
        storage.add(obj, {2: 0x1000})  # same folded COMDAT
        sec.flags, sec.data = 0xC0400080, bytes(4)
        storage.add(obj, {2: 0x1008})
        rows = [("<common>", "_common", 0x1010)]
        gaps = [(0x1004, 0x1012)]
        self.assertEqual(storage.account_bss(rows, 0x1000, 0x101c, gaps),
                         {"input_bytes": 5, "input_alignment_bytes": 3,
                          "common_bytes": 2, "common_alignment_bytes": 4, "unexplained_bytes": 0})
        unknown = {"unexplained_bytes": 14}
        self.assertEqual(storage.account_bss(rows, 0x1000, 0x101c, gaps, delta=4), unknown)
        self.assertEqual(storage.account_bss([], 0x1000, 0x101c, gaps), unknown)
        self.assertEqual(storage.account_bss(rows, 0x1000, 0x1020, gaps), unknown)
        self.assertEqual(storage.account_bss(rows, 0x1001, 0x101c, gaps), unknown)
        obj.symbols[-1].value = 16
        storage.add(obj, {})
        self.assertEqual(storage.account_bss(rows, 0x1000, 0x101c, gaps), unknown)

    def test_whole_section_shift_preserves_virtual_storage_only_when_offsets_agree(self):
        def image(rva, raw=0x30):
            data = bytearray(pe([(".rdata", 0x1000, b"abcd"), (".data", rva, bytes(raw))]))
            struct.pack_into("<I", data, 0x58 + 0xE0 + 40 + 8, 0x40)
            return data

        name = "?y@?4??f@@3HA"
        common = SimpleNamespace(name=name, storage=2, section=0, value=16)
        obj = SimpleNamespace(symbols=[common], sections=[])
        placement = {"symbols": [[".data", 0x404030, 4, name, "bss", "a.obj"]],
                     "pieces": [(".data", 0x404000, 0x34)]}

        def account(linked, text=MAP):
            with patch.object(data_layout, "object_groups", return_value=[("a.obj", [obj])]):
                return data_layout.report(placement, image(0x4000), linked, text, [], {})["bss_storage"]

        self.assertEqual(account(image(0x3000)),
                         {"common_alignment_bytes": 0, "common_bytes": 12, "unexplained_bytes": 0})
        self.assertEqual(account(image(0x3000, 0x34)), {"unexplained_bytes": 12})
        self.assertEqual(account(image(0x3000), MAP.replace("00403030", "00403034")),
                         {"unexplained_bytes": 12})

    def test_unexplained_bss_spacing_cannot_be_called_alignment(self):
        storage = data_layout.InputStorage()
        for second in (0x1000, 0x1002, 0x100c):
            storage.sections = {(0x1000, 5, 4, "input"), (second, 4, 4, "input")}
            self.assertEqual(storage.account_bss([], 0x1000, second + 4, [(0x1001, 0x1004)]),
                             {"unexplained_bytes": 3})

    def test_bss_subgroups_ignore_empty_and_unrelated_contributions(self):
        image = data_layout.Image(pe([(".abss", 0x2000, bytes(16)), (".data", 0x3000, bytes(64))]))
        groups = [(".bss$02", 0x403020, 4), (".bss", 0x403000, 0), (".bss$01", 0x403010, 4)]
        bases = {(".abss", 0x402000), (".abss", 0x403004)}
        for prefix in [(".abss", 0x402000, 16), (".abss", 0x403000, 8), (".data", 0x403004, 8)]:
            self.assertEqual(data_layout.linked_bss_start(image, groups + [prefix], bases), 0x403010)
        self.assertEqual(data_layout.linked_bss_start(image, [(".bss", 0x403000, 0)], bases), 0)

    def test_static_data_takes_its_base_from_a_placed_relocation(self):
        image = SimpleNamespace(dword=lambda va: {0x401001: 0x403108}.get(va))
        listed = {("a.obj", "_f"): [0x401000]}
        self.assertEqual(data_layout.section_bases(self.obj(), "a.obj", listed, image), {1: 0x401000, 2: 0x403100})

    def test_archive_static_uses_its_own_member_and_an_anchored_relocation(self):
        _, rows = data_layout.read_map(MAP, qualify_libraries=True)
        self.assertIn(("libcmt:tzset.obj", "_tz", 0x403020), rows)

        rows = [("libcmt:a.obj", "_f", 0x401000), ("comsupp:a.obj", "_f", 0x402000)]
        image = SimpleNamespace(dword={0x401001: 0x403108, 0x402001: 0x403208}.get)
        archive = Path("LIBCMT.LIB")
        parsed = self.obj()
        with (patch.object(Path, "is_file", return_value=True),
              patch.object(data_layout.crt_ident, "archive_members",
                           return_value=[("build/a.obj", b"linked"), ("build/b.obj", b"unlinked")]),
              patch.object(data_layout, "CoffObject", return_value=parsed) as parse):
            members = list(data_layout.library_objects([archive], rows))
        parse.assert_called_once_with(b"linked")
        members.append(("comsupp:a.obj", parsed))
        symbols = data_layout.object_symbols([], rows, image, members=members)
        data = [symbol("_counter", 0x7000, obj="LIBCMT.LIB(a.obj)", project=False),
                symbol("_counter", 0x7004, obj="COMSUPP.LIB(a.obj)", project=False)]
        self.assertEqual(data_layout.locate(data, [], symbols), [(0x403104, "a.obj"), (0x403204, "a.obj")])

    def test_archive_prefix_uses_the_numbered_section_and_its_own_library(self):
        obj = self.obj()
        obj.sections[1].name = ".rdata$1"
        rows = [("libcmt:a.obj", "_shown", 0x403108)]
        symbols = data_layout.object_symbols([], rows, None, members=[("libcmt:a.obj", obj)])
        owner = "LIBCMT.LIB(a.obj)"
        data = [symbol(f"{owner}:.rdata[2]", 0x7000, obj=owner),
                symbol(f"{owner}:.rdata[3]", 0x7010, obj=owner),
                symbol(f"{owner}:.rdata[2]", 0x7020, obj="OTHER.LIB(a.obj)")]
        self.assertEqual(data_layout.locate(data, [], symbols),
                         [(0x403100, "a.obj"), (None, None), (None, None)])

    def test_archive_crt_slot_requires_one_pointer_in_its_subgroup(self):
        obj = self.obj()
        sec = obj.sections[1]
        sec.name = ".CRT$XIC"
        sec.data = bytes(4)
        sec.relocs = [SimpleNamespace(offset=0, symbol=1, type=data_layout.REL_DIR32)]
        image = SimpleNamespace(dword={0x403000: 0x401008, 0x403004: 0x401008}.get)
        bases = {1: 0x401000}
        data_layout.archive_slots(obj, bases, [(".CRT$XIC", 0x403000, 8)], image)
        self.assertNotIn(2, bases)
        data_layout.archive_slots(obj, bases, [(".CRT$XIC", 0x403000, 4), (".CRT$XIY", 0x403004, 4)], image)
        self.assertEqual(bases[2], 0x403000)

    def test_a_static_data_name_the_map_lists_elsewhere_is_no_anchor(self):
        image = SimpleNamespace(dword=lambda va: None)
        listed = {("a.obj", "_counter"): [0x409000], ("a.obj", "_local_fn"): [0x401008]}
        self.assertEqual(data_layout.section_bases(self.obj(), "a.obj", listed, image), {1: 0x401000})

    def test_a_name_another_same_named_object_defines_is_no_anchor(self):
        image = SimpleNamespace(dword=lambda va: None)
        listed = {("a.obj", "_f"): [0x401000], ("a.obj", "_shown"): [0x403108]}
        self.assertEqual(data_layout.section_bases(self.obj(), "a.obj", listed, image, {"_f"}), {2: 0x403100})


class MeasureTests(unittest.TestCase):
    def test_counts_order_spacing_and_drift(self):
        entries = [(0x100, 0x200, symbol("a", 0x100)), (0x104, 0x204, symbol("b", 0x104)),
                   (0x108, 0x210, symbol("c", 0x108, obj="b.obj")), (0x10C, 0x20C, symbol("d", 0x10C, obj="b.obj")),
                   (0x110, None, symbol("e", 0x110, obj="DXGUID.LIB(g.obj)", project=False))]
        m = data_layout.measure(entries, 0x100, 0x200)
        self.assertEqual((m["known"], m["placed"], m["exact"], m["addresses"]), (5, 4, 3, 4))
        self.assertEqual((m["in_order"], m["exact_spacings"]), (3, 1))
        self.assertEqual(m["first_drift"], [0x108, 0x210, "c", "b.obj"])
        self.assertEqual(m["spacing_breaks"]["between modules"], 1)
        self.assertEqual(m["spacing_breaks"]["inside a module"], 1)
        self.assertEqual(m["not_found_by_archive"], {"DXGUID.LIB": 1})
        self.assertEqual(m["by_kind"]["global (library)"], {"not found": 1})
        self.assertEqual(m["modules"], {"modules": 2, "internally_exact": 1, "in_order": 2, "at_original_offset": 1})
        self.assertEqual(m["displaced_sample"], [[0x108, 0x210, "c"]])

    def test_offsets_count_from_each_section_start(self):
        entries = [(0x100, 0x300, symbol("a", 0x100)), (0x108, 0x308, symbol("b", 0x108))]
        m = data_layout.measure(entries, 0x100, 0x300)
        self.assertEqual((m["exact"], m["first_drift"], m["modal_delta"]), (2, None, 0))


class ImageTests(unittest.TestCase):
    def test_debug_entries_counts_stored_entries_beyond_a_stripped_directory(self):
        entries = b"".join(struct.pack("<IIHHIIII", 0, 0, 0, 0, kind, 16, 0, 0) for kind in (4, 3, 2))
        body = bytes(16) + entries + bytes(16)
        stripped = data_layout.Image(pe([(".rdata", 0x1000, body)], {6: (0x1010, 28)}, characteristics=0x30F))
        linked = data_layout.Image(pe([(".rdata", 0x1000, body)], {6: (0x1010, 84)}))
        self.assertEqual(data_layout.debug_entries(stripped),
                         {"listed": ["MISC"], "stored": ["MISC", "FPO", "CodeView"]})
        self.assertEqual(data_layout.debug_entries(linked)["listed"], ["MISC", "FPO", "CodeView"])
        fields = data_layout.header_fields(stripped, linked)
        self.assertEqual(fields["characteristics"], [0x30F, 0x10F])
        self.assertEqual(fields["section_order"], [[".rdata"], [".rdata"]])
        self.assertEqual(fields["stack"], [[0, 0], [0, 0]])

    def test_scope_table_matches_renamed_symbol_and_rejects_shifted_handler(self):
        def build_image(rva, scope, handler_offset=0x30):
            code = bytes.fromhex("558bec6aff68") + struct.pack("<I", 0x400000 + scope)
            table = struct.pack("<III", 0xffffffff, 0x400000 + rva + 0x20, 0x400000 + rva + handler_offset)
            return data_layout.Image(pe([(".text", rva, code + bytes(64)), (".rdata", scope, table)]))

        retail = build_image(0x1000, 0x2000)
        native = build_image(0x3000, 0x5000)
        entry = dict(symbol("$T100", 0x402000, obj="a.obj", size=12), section=".rdata")
        linked = {0x401000: 0x403000}
        symbols = {("a.obj", "$T200"): 0x405000}
        self.assertEqual(data_layout.scope_table_aliases([entry], retail, native, linked, symbols),
                         {("a.obj", "$T100"): ("$T200", 0x405000)})
        wrong_handler = build_image(0x3000, 0x5000, handler_offset=0x31)
        self.assertEqual(data_layout.scope_table_aliases([entry], retail, wrong_handler, linked, symbols), {})
        self.assertEqual(data_layout.scope_table_aliases([entry], retail, native, linked,
                                                         {("b.obj", "$T200"): 0x405000}), {})

    def test_imports_compare_order_and_slots(self):
        dlls = [("KERNEL32.dll", ["Sleep", "ExitProcess"]), ("WSOCK32.dll", [7])]
        body, directory, iat = import_section(0x1000, dlls)
        retail = data_layout.Image(pe([(".rdata", 0x1000, body)], {1: directory, 12: iat}))
        self.assertEqual(data_layout.imports(retail), [("KERNEL32.DLL", [("Sleep", 0x401000), ("ExitProcess", 0x401004)]),
                                                     ("WSOCK32.DLL", [("#7", 0x40100C)])])
        body, directory, iat = import_section(0x2000, [("KERNEL32.dll", ["ExitProcess", "Sleep"]),
                                                       ("WSOCK32.dll", [7])])
        linked = data_layout.Image(pe([(".rdata", 0x2000, body)], {1: directory, 12: iat}))
        result = data_layout.compare_imports(retail, linked)
        self.assertTrue(result["dll_order_equal"])
        self.assertEqual((result["functions"], result["found"], result["slot_exact"]), (3, 3, 1))
        self.assertEqual(result["dlls_with_equal_function_order"], 1)
        self.assertEqual(result["iat"], [0x1000, 20, 0x2000, 20])

    def test_missing_imports_keep_the_dll_name_or_ordinal_and_original_iat_offset(self):
        def image(groups):
            body, directory, iat = import_section(0x1000, groups)
            return data_layout.Image(pe([(".rdata", 0x1000, body)], {1: directory, 12: iat}))

        retail = image([("A.dll", ["Shared", "OnlyA"]), ("B.dll", ["Shared", 7])])
        linked = image([("A.dll", ["OnlyA", "Shared"]), ("B.dll", [9])])
        self.assertEqual(data_layout.compare_imports(retail, linked)["missing"],
                         [["B.DLL", "Shared", 12], ["B.DLL", "#7", 16]])
        self.assertEqual(data_layout.compare_imports(retail, retail)["missing"], [])

    def test_initialiser_slots_follow_the_function_they_call(self):
        body = struct.pack("<IIII", 0, 0x401000, 0x401100, 0)
        retail = data_layout.Image(pe([(".data", 0x400000, body)]))
        table = {0x900000: 0x501000, 0x900004: 0x501800, 0x900008: 0x501100}
        image = SimpleNamespace(dword=table.get)
        result = data_layout.compare_initialisers(retail, image, [(".CRT$XCU", 0x900000, 12)],
                                                  {0x401000: 0x501000, 0x401100: 0x501100},
                                                  {0x501800: ["b.obj:_$E2"]})
        self.assertEqual((result["original_slots"], result["linked_slots"], result["found"]), (2, 3, 2))
        self.assertEqual((result["exact_slot"], result["in_order"]), (1, 2))
        self.assertEqual(result["first_drift"], (0x800008, 0x900008))
        self.assertEqual(result["linked_without_original_slot"], ["b.obj:_$E2"])

    def test_initialiser_slots_count_repeated_functions_and_missing_registrations(self):
        body = struct.pack("<IIIII", 0, 0x401000, 0x401000, 0x401100, 0)
        retail = data_layout.Image(pe([(".data", 0x400000, body)]))
        image = SimpleNamespace(dword={0x900000: 0x501000, 0x900004: 0x501000, 0x900008: 0x501000}.get)
        result = data_layout.compare_initialisers(retail, image, [(".CRT$XCU", 0x900000, 12)],
                                                  {0x401000: 0x501000, 0x401100: 0x501100}, {})
        self.assertEqual((result["original_slots"], result["linked_slots"], result["exact_slot"]), (3, 3, 2))
        self.assertEqual(result["missing_original_slots"], [(0x80000C, 0x401100)])
        self.assertEqual(result["linked_without_original_slot"], ["0x00501000"])

    def test_headers_and_uncovered_bytes(self):
        retail = data_layout.Image(pe([(".rdata", 0x1000, bytes(32)), (".data", 0x2000, bytes(16))],
                                      {6: (0x1010, 0x1C)}, characteristics=0x30F))
        linked = data_layout.Image(pe([(".rdata", 0x1000, bytes(16))]))
        h = data_layout.headers(retail, linked)
        self.assertEqual(h["sections"][".data"], {"original": [0x402000, 16, 16], "linked": None})
        self.assertEqual(h["directories"], {"debug": [[0x1010, 0x1C], [0, 0]]})
        self.assertEqual(h["characteristics"], [0x30F, 0x10F])
        pieces = [[".rdata", 0x401000, 8, "project", "x"], [".text", 0x400000, 99, "project", "f"]]
        self.assertEqual(data_layout.unknown_bytes(pieces, retail), {".rdata": 24, ".data": 16})

    def test_file_backed_gaps_clip_and_merge_coverage(self):
        data = b"\x00\x00\x00covered\x00\x7f\x22\x00"
        image = bytearray(pe([(".data", 0x3000, data)]))
        struct.pack_into("<I", image, 0x58 + 0xE0 + 8, 0x1000)
        retail = data_layout.Image(image)
        pieces = [[".data", 0x402FFC, 4, "project", "before"],
                  [".data", 0x403000, 1, "project", "first"],
                  [".data", 0x403003, 4, "project", "a"],
                  [".data", 0x403004, 6, "project", "b"],
                  [".data", 0x40300D, 500, "project", "c"]]
        self.assertEqual(data_layout.unknown_bytes(pieces, retail), {".data": 0x1000 - 508})
        gaps = data_layout.file_backed_gaps(pieces, retail)
        self.assertEqual(gaps, {".data": {"bytes": 5, "nonzero": 2, "unexplained_bytes": 5, "spans": [
            {"address": 0x40300A, "size": 3, "nonzero": 2},
            {"address": 0x403001, "size": 2, "nonzero": 0},
        ]}})

    def test_gaps_straddling_file_end_keep_the_virtual_tail_separate(self):
        image = bytearray(pe([(".rdata", 0x1000, b"abcd"), (".data", 0x2000, b"01234567")]))
        struct.pack_into("<I", image, 0x58 + 0xE0 + 40 + 8, 16)
        pieces = [(".data", 0x401FFF, 4), (".data", 0x402001, 1),
                  (".data", 0x402004, 0), (".data", 0x40200C, 8)]
        placement = {"symbols": [], "pieces": pieces}
        result = data_layout.report(placement, image, image, "", [], {})
        self.assertEqual(result["original_bytes_without_source"], {".rdata": 4, ".data": 9})
        self.assertEqual(result["zero_fill_without_source"], {".rdata": 0, ".data": 4})
        self.assertEqual(result["bss_storage"], {"unexplained_bytes": 4})
        self.assertEqual(result["file_backed_gaps"][".data"]["bytes"], 5)

    def test_only_an_exact_zero_gap_qualifies_for_input_alignment(self):
        retail = data_layout.Image(pe([(".rdata", 0x1000, b"x" + bytes(3) + b"yabcz")]))
        pieces = [(".rdata", 0x401000 + n, 1) for n in (0, 4, 8)]
        padding = [(".rdata", 0x401001, 3, 4), (".rdata", 0x401005, 3, 4)]
        result = data_layout.file_backed_gaps(pieces, retail, input_padding=padding)[".rdata"]
        self.assertEqual((result["bytes"], result["input_alignment_bytes"]), (6, 3))
        self.assertEqual(result["unexplained_bytes"], 3)
        self.assertEqual(result["spans"][1]["input_alignment"], 4)
        self.assertNotIn("input_alignment", result["spans"][0])
        for entry in ((".data", 0x401001, 3, 4), (".rdata", 0x401001, 3, 8), (".rdata", 0x401002, 2, 4)):
            gaps = data_layout.file_backed_gaps(pieces, retail, input_padding=[entry])
            self.assertNotIn("input_alignment_bytes", gaps[".rdata"])

    def test_unplaced_data_can_already_be_in_the_link(self):
        data = b"ABCD/aaa"
        retail = data_layout.Image(pe([(".rdata", 0x1000, data)]))
        linked = data_layout.Image(pe([(".rdata", 0x3000, b"xxxxABCDaaaa"), (".data", 0x4000, data)]))
        gaps = data_layout.file_backed_gaps([(".rdata", 0x401004, 1)], retail, linked)[".rdata"]
        self.assertEqual(gaps["bytes"], 7)
        self.assertEqual(gaps["spans"][0]["unique_linked_va"], 0x403004)
        # Overlapping occurrences in .rdata are ambiguous, even with one exact copy in .data.
        self.assertNotIn("unique_linked_va", gaps["spans"][1])

    def test_gap_includes_stripped_debug_records(self):
        record = struct.pack("<IIHHIIII", 0, 0, 0, 0, 2, 12, 0, 100)
        retail = data_layout.Image(pe([(".rdata", 0x1000, bytes(8) + record * 3)], {6: (0x1008, 28)}))
        gap, = data_layout.file_backed_gaps([], retail)[".rdata"]["spans"]
        self.assertEqual((gap["size"], gap["debug_directory_bytes"]), (92, 84))
        self.assertEqual(gap["table_bytes"], {"debug_directory": 84})
        self.assertEqual(gap["nonzero_outside_tables"], 0)

    def test_gap_counts_only_parsed_imports_and_skips_covered_bytes(self):
        body, directory, iat = import_section(0x1000, [("A.dll", ["Test", 7])])
        body = bytearray(body)
        # Put a separate lookup table in the gap between the IAT and the directory.
        struct.pack_into("<I", body, 0x80, 0x1020)
        body[0x20:0x2C] = body[:12]
        body[0x40] = 1
        body[-1] = 2
        retail = data_layout.Image(pe([(".rdata", 0x1000, body)], {1: directory, 12: iat}))
        pieces = [(".rdata", 0x401000, 4), (".rdata", 0x401140, 4)]
        gaps = data_layout.file_backed_gaps(pieces, retail)[".rdata"]
        # IAT remainder, ILT, descriptor and terminator, hint/name, DLL name.
        self.assertEqual(gaps["table_bytes"], {"imports": 8 + 12 + 40 + 7 + 6, "import_name_padding": 1})
        self.assertEqual(gaps["unexplained_bytes"], gaps["bytes"] - 74)
        self.assertEqual(gaps["nonzero_outside_tables"], 2)
        self.assertEqual(gaps["spans"][0]["nonzero_outside_tables"], 1)
        self.assertEqual(gaps["bytes"], len(body) - 8)
        # An absent ILT shares the IAT. No byte is counted twice.
        struct.pack_into("<I", body, 0x80, 0)
        retail = data_layout.Image(pe([(".rdata", 0x1000, body)], {1: directory, 12: iat}))
        self.assertEqual(data_layout.file_backed_gaps(pieces, retail)[".rdata"]["table_bytes"],
                         {"imports": 8 + 40 + 7 + 6, "import_name_padding": 1})

    def test_import_padding_needs_zero_bytes_and_a_confirmed_next_record(self):
        body, directory, iat = import_section(0x1000, [("A.dll", ["Test", 7])])
        body = bytearray(body)
        body[16:44] = struct.pack("<IIHHIIII", 0, 0, 0, 0, 2, 12, 0, 100)

        def coverage(dbg, width=12):
            retail = data_layout.Image(pe([(".rdata", 0x1000, body)],
                                         {1: directory, 6: (dbg, 28), 12: (iat[0], width)}))
            return data_layout.table_bytes(retail)

        self.assertEqual(coverage(0x1010)[0x40100C], "iat_padding")
        self.assertNotIn(0x40100C, coverage(0x1010, 16))
        self.assertNotIn(0x40100C, coverage(0))
        body[12] = body[0x107] = 1
        self.assertNotIn(0x40100C, coverage(0x1010))
        self.assertNotIn(0x401107, coverage(0x1010))

    def test_gap_counts_only_a_terminated_table_of_code_addresses(self):
        def gaps(*values):
            body = struct.pack("<" + "I" * len(values), *values)
            retail = data_layout.Image(pe([(".text", 0x1000, bytes(64)), (".data", 0x2000, body)]))
            return data_layout.file_backed_gaps([(".data", 0x402008, 4)], retail)[".data"]

        result = gaps(0, 0x401010, 0x401020, 0x401010, 0, 123)
        self.assertEqual(result["table_bytes"], {"initialisers": 8})
        self.assertEqual(result["nonzero_outside_tables"], 1)
        self.assertNotIn("table_bytes", gaps(0, 0x401010, 0x402000, 0))
        self.assertNotIn("table_bytes", gaps(0, 0x401010, 0x401020))

    def test_import_thunks_by_name(self):
        _, rows = data_layout.read_map(MAP)
        result = data_layout.compare_thunks([["_Sleep@4", 0x401080], ["_Missing@0", 0x401086]], rows)
        self.assertEqual((result["known"], result["placed"], result["exact"]), (2, 1, 1))

    def test_import_thunk_in_explicit_object_points_into_iat(self):
        code = b"".join(b"\xff\x25" + struct.pack("<I", target) for target in (0x402004, 0x402008))
        image = data_layout.Image(pe([(".text", 0x1000, code), (".rdata", 0x2000, bytes(8))],
                                     {12: (0x2000, 8)}))
        rows = [("thunks.obj", "_Call@4", 0x401000), ("thunks.obj", "_Other@4", 0x401006)]
        result = data_layout.compare_thunks([("_Call@4", 0x401000), ("_Other@4", 0x401006)], rows, image)
        self.assertEqual((result["known"], result["placed"], result["exact"]), (2, 1, 1))


if __name__ == "__main__":
    unittest.main()
