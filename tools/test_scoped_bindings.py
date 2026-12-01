"""A names.csv row scoped to one source file binds that file's own object only."""
import unittest

import check

KNOWN = {
    "?Global@@3HA": 0x800000,
    "src/a.cpp::_RAD_90": 0x810000,
    "src/b.cpp::_RAD_90": 0x820000,
    "src/a.cpp::?Global@@3HA": 0x830000,
}


class ScopedBindingTests(unittest.TestCase):
    def test_own_scope_by_bare_symbol(self):
        local = check.scoped_bindings(KNOWN, check.ROOT / "src/a.cpp")
        self.assertEqual(local["_RAD_90"], 0x810000)
        self.assertNotIn("src/b.cpp::_RAD_90", local)

    def test_other_file_sees_its_own(self):
        self.assertEqual(check.scoped_bindings(KNOWN, check.ROOT / "src/b.cpp")["_RAD_90"], 0x820000)

    def test_scoped_row_shadows_global(self):
        self.assertEqual(check.scoped_bindings(KNOWN, check.ROOT / "src/a.cpp")["?Global@@3HA"], 0x830000)
        self.assertEqual(check.scoped_bindings(KNOWN, check.ROOT / "src/b.cpp")["?Global@@3HA"], 0x800000)

    def test_file_outside_the_checkout_sees_no_scoped_rows(self):
        local = check.scoped_bindings(KNOWN, check.ROOT.parent / "work.cpp")
        self.assertEqual(local, {"?Global@@3HA": 0x800000})


if __name__ == "__main__":
    unittest.main()
