"""A names.csv row scoped to one source file binds that file's own object only."""
import unittest
from types import SimpleNamespace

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

    def test_unnamed_data_is_bound_per_file_and_type(self):
        raw = r"?Level@?%Y:\build\hdr\abcd1234\geometry.h123456@@3HB"
        key = "?Level@<unnamed>@@3HB"
        bindings = {"src/a.cpp::" + key: 0x810000, "src/b.cpp::" + key: 0x820000}
        other_type = raw.replace("@@3HB", "@@3NB")
        symbols = [SimpleNamespace(name=name, section=2, storage=2) for name in (raw, other_type)]
        for source, expected in (("a", 0x810000), ("b", 0x820000)):
            local = check.scoped_bindings(bindings, check.ROOT / f"src/{source}.cpp", symbols)
            self.assertEqual(local[raw], expected)
            self.assertNotIn(other_type, local)
        self.assertNotIn(raw, check.scoped_bindings(bindings, check.ROOT / "src/c.cpp", symbols))

    def test_unnamed_binding_requires_one_defined_candidate(self):
        raw = r"?Level@?%Y:\include\geometry.h1234@@3HB"
        other = raw.replace("1234", "5678")
        known = {"src/a.cpp::?Level@<unnamed>@@3HB": 0x810000}
        src = check.ROOT / "src/a.cpp"
        pair = [SimpleNamespace(name=name, section=2, storage=2) for name in (raw, other)]
        local = check.scoped_bindings(known, src, pair)
        self.assertNotIn(raw, local)
        self.assertNotIn(other, local)
        self.assertNotIn(raw, check.scoped_bindings(known, src, [SimpleNamespace(name=raw, section=0, storage=2)]))

    def test_file_outside_the_checkout_sees_no_scoped_rows(self):
        local = check.scoped_bindings(KNOWN, check.ROOT.parent / "work.cpp")
        self.assertEqual(local, {"?Global@@3HA": 0x800000})


if __name__ == "__main__":
    unittest.main()
