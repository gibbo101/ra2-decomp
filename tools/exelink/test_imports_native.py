# SPDX-License-Identifier: MIT
"""Check independent descriptor, slot, name-pool and archive ordering."""

from pathlib import Path
from tempfile import TemporaryDirectory
import struct
import unittest

from coff import CoffObject
from coffgen import CLASS_WEAK_EXTERNAL, REL_DIR32, WEAK_EXTERN_SEARCH_ALIAS
from crt_ident import archive_members
from imports_native import Import, Library, slot_object, thunk_library
from link_diag import archive_symbols


NAMED = Import("_Named@4", None, b"Named", 27, 100)
ORDINAL = Import("_Ordinal@0", 41, None, 0, None)
OTHER = Import("_Other@8", None, b"Other", 3, 150)
LAYOUT = [
    Library(b"kernel32.dll", 120, 900, 800, 0, 0, (NAMED, ORDINAL)),
    Library(b"user32.dll", 140, 880, 788, 0, 0, (OTHER,)),
]


class NativeImportTests(unittest.TestCase):
    def test_descriptor_order_is_independent_of_lookup_and_iat_order(self):
        obj = CoffObject(slot_object(LAYOUT))
        desc, null, lookup, iat, pool = obj.sections
        self.assertEqual(desc.name, ".idata$2")
        self.assertEqual(null.data, bytes(20))
        self.assertEqual(pool.name, ".idata$6")
        self.assertTrue(pool.data.startswith(b"\x1b\x00Named\0"))
        self.assertLess(pool.data.index(b"kernel32.dll"), pool.data.index(b"user32.dll"))
        self.assertEqual(list(struct.unpack("<5I", lookup.data)), [0, 0, 0, 0x80000029, 0])
        self.assertEqual(iat.data, lookup.data)
        self.assertEqual([(r.offset, obj.by_index[r.symbol].section, obj.by_index[r.symbol].value) for r in desc.relocs],
                         [(0, 3, 8), (12, 5, 8), (16, 4, 8), (20, 3, 0), (32, 5, 22), (36, 4, 0)])
        self.assertEqual([(s.name, s.value) for s in obj.symbols if s.name.startswith("__native_iat_")],
                         [("__native_iat__Other@8", 0), ("__native_iat__Named@4", 8),
                          ("__native_iat__Ordinal@0", 12)])
        self.assertEqual([r.offset for r in iat.relocs], [0, 8])

    def test_archive_indexes_both_entry_points_but_relocates_to_the_slot_object(self):
        with TemporaryDirectory() as folder:
            path = Path(folder) / "kernel32.lib"
            path.write_bytes(thunk_library(LAYOUT[0]))
            self.assertEqual(archive_symbols(path), {"_Named@4", "__imp__Named@4", "_Ordinal@0", "__imp__Ordinal@0"})
            for (name, member), entry in zip(archive_members(path), LAYOUT[0].entries):
                self.assertEqual(name, "kernel32.dll")
                obj = CoffObject(member)
                thunk = obj.sections[0]
                self.assertEqual(thunk.data, b"\xff\x25\0\0\0\0")
                reloc, = thunk.relocs
                alias = next(s for s in obj.symbols if s.name == "__imp_" + entry.symbol)
                symbol_table = struct.unpack_from("<I", member, 8)[0]
                target, kind = struct.unpack_from("<II", member, symbol_table + 18 * (alias.index + 1))
                self.assertEqual(alias.storage, CLASS_WEAK_EXTERNAL)
                self.assertEqual((reloc.offset, reloc.symbol, reloc.type, kind), (2, target, REL_DIR32, WEAK_EXTERN_SEARCH_ALIAS))
                self.assertEqual(obj.by_index[target].name, "__native_iat_" + entry.symbol)
