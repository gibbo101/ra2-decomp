"""VC6's generated ordinals are not global symbol identities."""

import struct
from types import SimpleNamespace
import unittest

import check
from coff import (CODE, REL_DIR32, REL_REL32, STORAGE_EXTERNAL, STORAGE_LABEL, STORAGE_STATIC,
                  CoffObject, Reloc, Section, Symbol)


def object_with(sections, symbols):
    obj = CoffObject.__new__(CoffObject)
    obj.sections = sections
    obj.symbols = symbols
    obj.by_index = {s.index: s for s in symbols}
    return obj


class GuardTests(unittest.TestCase):
    def test_guard_ordinal_changes_but_scope_and_type_must_agree(self):
        scope = "@?BA@??Use@@YAXXZ@4EA"
        rows = {"src/a.cpp::_?$S10" + scope: 0x810000,
                "src/b.cpp::_?$S10" + scope: 0x820000}
        guard = "_?$S12" + scope
        names = [guard, guard.replace("BA@", "BB@"), guard[:-1] + "B"]
        obj = object_with([Section(1, ".bss", bytes(4), 0)],
                          [Symbol(i, name, i, 1, 0, STORAGE_STATIC) for i, name in enumerate(names)])
        for src, expected in (("a", 0x810000), ("b", 0x820000), ("c", None)):
            local = check.scoped_bindings(rows, check.ROOT / f"src/{src}.cpp")
            check.bind_static_guards(obj, local)
            self.assertEqual(local.get(guard), expected)
            self.assertNotIn(names[1], local)
            self.assertNotIn(names[2], local)

    def test_ambiguous_address_or_object_is_not_inferred(self):
        scope = "@?1??Use@@YAXXZ@4EA"
        rows = {"src/a.cpp::_?$S10" + scope: 0x810000,
                "src/a.cpp::_?$S11" + scope: 0x820000}
        syms = [Symbol(i, f"_?$S{i}" + scope, i, 1, 0, STORAGE_STATIC) for i in range(2)]
        for evidence, symbols in ((rows, syms[:1]), ({"src/a.cpp::<guard>" + scope: 0x810000}, syms)):
            local = check.scoped_bindings(evidence, check.ROOT / "src/a.cpp")
            check.bind_static_guards(object_with([Section(1, ".bss", bytes(2), 0)], symbols), local)
            self.assertNotIn(syms[0].name, local)

    def test_bare_guard_requires_one_initializer_and_one_direct_target(self):
        refs = [Reloc(0, 1, REL_DIR32), Reloc(4, 1, REL_DIR32)]
        text = Section(1, ".text", bytes(8), CODE, refs)
        guard = Symbol(1, "_$S23", 0, 2, 0, STORAGE_STATIC)
        symbols = [Symbol(0, "_$E22", 0, 1, 0x20, STORAGE_STATIC), guard,
                   Symbol(2, "_$S24", 1, 2, 0, STORAGE_STATIC)]
        bss = Section(2, ".bss", bytes(2), 0)

        def resolve():
            local = {"_$E22": 0x401000, "<guard>@0x00401000": 0x810000}
            check.bind_static_guards(object_with([text, bss], symbols), local)
            return local.get(guard.name)

        self.assertEqual(resolve(), 0x810000)
        refs[1].symbol = 2
        self.assertIsNone(resolve())
        refs[1].symbol = 1
        refs[1].type = REL_REL32
        self.assertIsNone(resolve())
        refs[1].type = REL_DIR32
        guard.storage = STORAGE_EXTERNAL
        self.assertIsNone(resolve())
        guard.storage = STORAGE_STATIC
        symbols.append(Symbol(3, "_$E25", 4, 1, 0x20, STORAGE_STATIC))
        self.assertIsNone(resolve())


class ExceptionScopeTests(unittest.TestCase):
    def test_verify_both_labels_relative_to_the_bound_function_and_the_table_pointer(self):
        text = Section(1, ".text", bytes(32), CODE, [Reloc(10, 1, REL_DIR32)])
        table = Section(2, ".rdata", b"\xff" * 4 + bytes(8), 0,
                        [Reloc(8, 3, REL_DIR32), Reloc(4, 2, REL_DIR32)])
        fn = Symbol(0, "_f", 8, 1, 0x20, STORAGE_EXTERNAL)
        obj = object_with([text, table], [fn, Symbol(1, "$T123", 0, 2, 0, STORAGE_STATIC),
                                         Symbol(2, "$L1", 16, 1, 0, STORAGE_LABEL),
                                         Symbol(3, "$L2", 24, 1, 0, STORAGE_LABEL)])
        local = {"<seh>@_f": 0x810000}
        body = text.data[8:]

        def status(pointer=0x810000, handler=0x401010):
            orig = SimpleNamespace(decorated_addresses={}, u32=lambda va: pointer,
                                   read=lambda va, n: struct.pack("<iII", -1, 0x401008, handler))
            return check.ref_checks(orig, obj, b"", (fn, text, 8, 32), body, body, 0x401000, {}, local)[0].status

        self.assertEqual(status(), "ok")
        self.assertEqual(status(pointer=0x810004), "mismatch")
        self.assertEqual(status(handler=0x401014), "mismatch")
        # A grouped object may put an unrelated pointer before the same record.
        table.data = bytes(4) + table.data
        obj.by_index[1].value = 4
        table.relocs = [Reloc(0, 2, REL_DIR32), Reloc(8, 2, REL_DIR32), Reloc(12, 3, REL_DIR32)]
        self.assertEqual(status(), "ok")
        obj.by_index[3].value = 32
        self.assertEqual(status(), "unverified")
        obj.by_index[3].value = 24
        table.relocs[2].offset = 8
        self.assertEqual(status(), "unverified")
