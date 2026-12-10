# SPDX-License-Identifier: MIT
"""WinASM ordering only changes selected section names and alignment."""

import unittest

from coff import CoffObject
from coffgen import section_alignment
from test_comdatize import grouped_object
from winasm_order import configure


class WinasmOrderTests(unittest.TestCase):
    def test_suffix_follows_its_section_symbol(self):
        obj = grouped_object()
        staged = configure(obj, [("_routine", ".text$mmx", ".text$mn", 64)])
        before, after = CoffObject(obj), CoffObject(staged)
        self.assertEqual(after.sections[0], before.sections[0])
        self.assertEqual(after.sections[1].name, ".text$mn")
        self.assertEqual(after.sections[1].data, before.sections[1].data)
        self.assertEqual(after.sections[1].relocs, before.sections[1].relocs)
        self.assertEqual(section_alignment(staged, 2), 64)
        self.assertEqual([(s.name, s.section, s.value) for s in after.symbols],
                         [(".text", 1, 0), (".text$mn", 2, 0), ("_routine", 2, 0)])

    def test_retains_the_named_contribution_when_only_changing_alignment(self):
        staged = configure(grouped_object(), [("_routine", ".text$mmx", None, 1)])
        self.assertEqual(CoffObject(staged).sections[1].name, ".text$mmx")
        self.assertEqual(section_alignment(staged, 2), 1)

    def test_rejects_a_mismatched_contribution(self):
        with self.assertRaisesRegex(ValueError, "not the expected WinASM section"):
            configure(grouped_object(), [("_routine", ".text$mycode", ".text$mo", 16)])
