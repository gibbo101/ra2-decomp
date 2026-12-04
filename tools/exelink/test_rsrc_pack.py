# SPDX-License-Identifier: MIT
import itertools
import struct
import unittest

import hybrid
import rsrc_pack
from verify_vtable import VerifyError


def tree(typ=5, lang=1033, offset=88, payload=b"compiled", rva=4096):
    section = bytearray(offset + len(payload))
    for pos, ident, dest in [(0, typ, 24), (24, 101, 48), (48, lang, 72)]:
        struct.pack_into("<HII", section, pos + 14, 1, ident, dest | (0x80000000 if pos < 48 else 0))
    struct.pack_into("<4I", section, 72, rva + offset, len(payload), 0, 0)
    section[offset:] = payload
    return bytes(section)


class TemplateTests(unittest.TestCase):
    base = hybrid.IMAGE_BASE + 4096

    def test_compiler_and_retail_offsets_can_differ(self):
        section, pieces = rsrc_pack.place(tree(), self.base, tree(offset=112, rva=8192), self.base + 4096, [])
        self.assertEqual(section, tree())
        self.assertEqual(pieces, [[".rsrc", self.base, 88, "project", "ordinal resource directory"],
                                  [".rsrc", self.base + 88, 8, "project", "DIALOG 101 lang 0x0409"]])

    def test_changed_missing_and_wrong_language_fail(self):
        for other in [tree(payload=b"changed!"), tree(typ=4), tree(lang=1031)]:
            with self.subTest(other=other), self.assertRaises(VerifyError):
                rsrc_pack.place(tree(), self.base, other, self.base, [])

    def test_truncated_or_out_of_range_entry(self):
        for section in (tree()[:20], tree()[:-1], tree()[:70]):
            with self.assertRaises(VerifyError):
                rsrc_pack.leaves(section, 4096)

    def test_cd_order_and_alignment(self):
        lang = 1033
        version, dialog, menu = (16, 1, lang), (5, 200, lang), (4, 10, lang)
        icon, icon_group = (3, 7, lang), (14, 10, lang)
        cursor, cursor_group = (1, 8, lang), (12, 99, lang)
        templates = {version: b"Ver", dialog: b"Dialog", menu: b"M"}
        payloads = {**templates, icon: b"ico", cursor: b"cursor",
                    icon_group: struct.pack("<HHH8xIH", 0, 1, 1, 3, 7),
                    cursor_group: struct.pack("<HHH8xIH", 0, 2, 1, 6, 8)}
        order = [version, icon, icon_group, dialog, menu, cursor, cursor_group]
        section, _ = rsrc_pack.pack(payloads, self.base, cd_order=order)
        slots = rsrc_pack.leaves(section, 4096)
        self.assertEqual([slots[key][0] for key in order], [528, 536, 544, 568, 576, 584, 592])
        self.assertEqual(len(section), 616)

        compiled, _ = rsrc_pack.pack(templates, self.base, cd_order=[version, dialog, menu])
        groups = [("cursor", 99, lang), ("icon", 10, lang)]
        result, pieces = rsrc_pack.place(section, self.base, compiled, self.base, groups)
        self.assertEqual(result, section)
        art_size = sum(len(payloads[k]) for k in [icon, icon_group, cursor, cursor_group])
        self.assertEqual(sum(p[2] for p in pieces), len(section) - art_size)
        damaged = bytearray(section)
        damaged[-1] = 1
        with self.assertRaises(VerifyError):
            rsrc_pack.place(damaged, self.base, compiled, self.base, groups)

    def test_repack_mixed_languages_and_shared_art(self):
        lang = 1033
        group = struct.pack("<HHH8xIH", 0, 1, 1, 3, 7)
        assets = {(3, 7, lang): b"ico", (14, 10, lang): group, (14, 11, lang): group}
        templates = {(5, 1, lang): b"abcde", (5, 1, 1031): b"de"}
        payloads = {**assets, **templates}
        section, _ = rsrc_pack.pack(payloads, self.base)
        slots = rsrc_pack.leaves(section, self.base - hybrid.IMAGE_BASE)
        self.assertEqual(set(slots), set(payloads))
        for key, (off, size) in slots.items():
            self.assertEqual(off % 4, 0)
            self.assertEqual(section[off:off + size], payloads[key])
        compiled, _ = rsrc_pack.pack(templates, self.base + 4096)
        groups = [("icon", 11, lang), ("icon", 10, lang)]
        result, pieces = rsrc_pack.place(section, self.base, compiled, self.base + 4096, groups)
        self.assertEqual(result, section)
        covered = set(itertools.chain.from_iterable(range(va - self.base, va - self.base + size)
                      for _, va, size, _, _ in pieces))
        self.assertEqual(sum(p[2] for p in pieces), len(covered))
        self.assertEqual(set(range(len(section))) - covered, {
            i for key in assets for i in range(slots[key][0], sum(slots[key]))})
        with self.assertRaises(VerifyError):
            rsrc_pack.place(section, self.base, compiled, self.base + 4096, groups[:1])
        damaged = bytearray(section)
        damaged[slots[(3, 7, lang)][0] + 3] = 1
        with self.assertRaises(VerifyError):
            rsrc_pack.place(damaged, self.base, compiled, self.base + 4096, groups)
        damaged = bytearray(section)
        damaged[slots[(14, 10, lang)][0] + 14] += 1
        with self.assertRaises(VerifyError):
            rsrc_pack.place(damaged, self.base, compiled, self.base + 4096, groups)
