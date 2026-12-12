"""Verify the segment-relative exception chain even when the listing masks its address."""
from types import SimpleNamespace
import unittest

import check
from coff import CODE, REL_DIR32, REL_REL32, Reloc, Section, Symbol, STORAGE_EXTERNAL


def reference(prefix, value=0, *, kind=REL_DIR32, addend=0, name="__except_list", section=0):
    target = Symbol(1, name, 0, section, 0, STORAGE_EXTERNAL)
    code = bytes.fromhex(prefix)
    ours = code + addend.to_bytes(4, "little")
    theirs = code + value.to_bytes(4, "little")
    text = Section(1, ".text", ours, CODE, [Reloc(len(code), 1, kind)])
    data = Section(2, ".data", bytes(4), 0)
    obj = SimpleNamespace(by_index={1: target}, symbols=[target], sections=[text, data])
    orig = SimpleNamespace(u32=lambda va: value, decorated_addresses={})
    pick = (None, text, 0, len(ours))
    return check.ref_checks(orig, obj, b"", pick, ours, theirs, 0x401000, {}, {})[0]


class ExceptionListTests(unittest.TestCase):
    def test_direct_chain_access(self):
        for op in ("64 A1", "64 A3", "64 89 25", "64 89 0D", "64 8B 35"):
            with self.subTest(op=op):
                self.assertEqual(reference(op).status, "ok")
                bad = reference(op, 4)
                self.assertEqual((bad.status, bad.want), ("mismatch", 0))

    def test_other_addressing_stays_unverified(self):
        for op in ("A1", "65 A1", "64 89 85", "64 89 04 25", "64 FF 35"):
            self.assertEqual(reference(op).status, "unverified")
        for kwargs in (dict(kind=REL_REL32), dict(addend=4), dict(name="_other"), dict(section=2)):
            self.assertEqual(reference("64 A1", **kwargs).status, "unverified")
