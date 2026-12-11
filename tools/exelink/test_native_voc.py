# SPDX-License-Identifier: MIT
from types import SimpleNamespace
import unittest

from coff import Symbol
from coffgen import CLASS_EXTERNAL, CLASS_WEAK_EXTERNAL
from native_voc import VOC_ARRAY, canonical, duplicate_symbols


class NativeVocTests(unittest.TestCase):
    def test_maps_the_specialisation_and_parameter_type_but_preserves_voc_array(self):
        old = "?ID@?$VectorClass@PAVVocEntry@@@@UAEHPBQAVVocEntry@@@Z"
        new = "?ID@?$VectorClass@PAVVocClass@@@@UAEHPBQAVVocClass@@@Z"
        owner = Symbol(1, new, 0, 2, 32, CLASS_EXTERNAL)
        copy = Symbol(2, old, 0, 1, 32, CLASS_EXTERNAL)
        storage = Symbol(3, VOC_ARRAY, 48, 3, 0, CLASS_EXTERNAL)
        self.assertEqual(canonical(old), new)
        self.assertEqual(duplicate_symbols(SimpleNamespace(symbols=[owner, copy, storage])), {2: owner})

    def test_rejects_a_weak_alias_without_a_matching_owner(self):
        name = "??_E?$VectorClass@PAVVocEntry@@@@UAEPAXI@Z"
        weak = Symbol(0, name, 0, 0, 32, CLASS_WEAK_EXTERNAL)
        unrelated = Symbol(1, canonical(name), 0, 2, 32, CLASS_EXTERNAL)
        with self.assertRaisesRegex(ValueError, "ambiguous vector counterpart"):
            duplicate_symbols(SimpleNamespace(symbols=[weak, unrelated]))
