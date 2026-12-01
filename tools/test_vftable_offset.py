"""A vftable binds to the exe's one table whose locator names its class and subobject offset."""
import struct
from types import SimpleNamespace
import unittest

import check
from coff import REL_DIR32, Reloc, Section, Symbol
from rtti import Rtti

SECONDARY = "??_7Foo@@6BIBar@@@"


def obj(offset, with_locator=True):
    col_data = struct.pack("<5I", 0, offset, 0, 0, 0)
    vtable = Section(1, ".rdata", b"\0" * 12, 0x40000040)
    if with_locator:
        vtable.relocs.append(Reloc(0, 1, REL_DIR32))
    symbols = [Symbol(0, SECONDARY, 4, 1, 0, 2), Symbol(1, "??_R4Foo@@6BIBar@@@8", 0, 2, 0, 2)]
    return SimpleNamespace(sections=[vtable, Section(2, ".rdata", col_data, 0x40000040)],
                           by_index={s.index: s for s in symbols}, symbols=symbols)


def rtti(*tables):
    r = Rtti.__new__(Rtti)
    r.vtables = {address: (name, offset, []) for address, name, offset in tables}
    return r


class VftableOffsetTests(unittest.TestCase):
    def test_locator_offset(self):
        o = obj(8)
        self.assertEqual(check.vftable_offset(o, o.symbols[0]), 8)

    def test_no_locator(self):
        o = obj(8, with_locator=False)
        self.assertIsNone(check.vftable_offset(o, o.symbols[0]))

    def test_external_vftable(self):
        o = obj(8)
        self.assertIsNone(check.vftable_offset(o, Symbol(0, SECONDARY, 0, 0, 0, 2)))

    def test_unique_tables_by_class_and_offset(self):
        r = rtti((0x100, ".?AVFoo@@", 0), (0x200, ".?AVFoo@@", 8), (0x300, ".?AVBaz@@", 8),
                 (0x400, ".?AVBaz@@", 8))
        self.assertEqual(r.unique_tables, {("Foo@@", 0): 0x100, ("Foo@@", 8): 0x200})


if __name__ == "__main__":
    unittest.main()
