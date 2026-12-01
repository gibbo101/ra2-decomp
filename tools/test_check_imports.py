"""An import binds to the exe's slot by its plain name, or by the decorated name a DLL exports."""
from types import SimpleNamespace
import unittest

import check
from coff import CODE, Section, Symbol

TEXT = Section(1, ".text", b"", CODE)
SLOTS = {"CreateFileA": 0x7E1100, "_BinkOpen@8": 0x7E159C}


def ref(name, got):
    orig = SimpleNamespace(decorated_addresses={}, imports=lambda: SLOTS)
    target = Symbol(0, name, 0, 0, 0, 2)
    obj = SimpleNamespace(symbols=[target], sections=[TEXT])
    return check.check_ref(orig, obj, b"", target, TEXT, 0, 0x401000, got, {}, {})


class ImportTests(unittest.TestCase):
    def test_plain_import_name(self):
        self.assertEqual(ref("__imp__CreateFileA@28", 0x7E1100), ("ok", 0x7E1100))

    def test_decorated_export_name(self):
        self.assertEqual(ref("__imp__BinkOpen@8", 0x7E159C), ("ok", 0x7E159C))

    def test_decorated_export_at_another_slot(self):
        self.assertEqual(ref("__imp__BinkOpen@8", 0x7E15A0), ("mismatch", 0x7E159C))

    def test_unknown_import_stays_unverified(self):
        self.assertEqual(ref("__imp__BinkWait@4", 0x7E15C0), ("unverified", None))


if __name__ == "__main__":
    unittest.main()
