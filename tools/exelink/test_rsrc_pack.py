# SPDX-License-Identifier: MIT
import struct
import unittest

import hybrid
import rsrc_pack
from verify_vtable import VerifyError


def tree(typ=5, lang=1033, offset=96, payload=b"compiled", rva=4096):
    section = bytearray(offset + len(payload))
    for pos, ident, dest in [(0, typ, 24), (24, 101, 48), (48, lang, 72)]:
        struct.pack_into("<HII", section, pos + 14, 1, ident, dest | (0x80000000 if pos < 48 else 0))
    struct.pack_into("<4I", section, 72, rva + offset, len(payload), 0, 0)
    section[offset:] = payload
    return bytes(section)


class TemplateTests(unittest.TestCase):
    base = hybrid.IMAGE_BASE + 4096

    def test_compiler_and_retail_offsets_can_differ(self):
        section, pieces = rsrc_pack.place(tree(), self.base, tree(offset=112, rva=8192), self.base + 4096)
        self.assertEqual(section, tree())
        self.assertEqual(pieces, [[".rsrc", self.base + 96, 8, "project", "DIALOG 101 lang 0x0409"]])

    def test_changed_missing_and_wrong_language_fail(self):
        for other in [tree(payload=b"changed!"), tree(typ=4), tree(lang=1031)]:
            with self.subTest(other=other), self.assertRaises(VerifyError):
                rsrc_pack.place(tree(), self.base, other, self.base)

    def test_truncated_or_out_of_range_entry(self):
        for section in (tree()[:20], tree()[:-1], tree()[:70]):
            with self.assertRaises(VerifyError):
                rsrc_pack.leaves(section, 4096)
