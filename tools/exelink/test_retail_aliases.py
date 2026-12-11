# SPDX-License-Identifier: MIT

from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
import struct
import unittest

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32, REL_REL32, rename_symbols
from retail_aliases import proved_aliases


OWNER = "_canonical_comparison"
ALIAS = "_alias_comparison"
VA = 0x401000
MANIFEST = [{"address": hex(VA), "source": "src/owner.cpp", "symbol": OWNER, "size": "1",
             "sha256": sha256(b"\xc3").hexdigest()}]


def obj(name, payload=b"\xc3"):
    writer = ObjectWriter()
    writer.add_code_comdat([name], 16, fill=payload.ljust(16, b"\x90"), align=16)
    writer.add_code_comdat(["_caller"], 6, fill=b"\xe8\0\0\0\0\xc3", relocs=[(1, name, REL_REL32)])
    return writer.build()


class RetailAliasTests(unittest.TestCase):
    def test_redirects_call_to_the_earlier_manifest_owner(self):
        with TemporaryDirectory() as folder:
            root = Path(folder)
            relative = [Path("src/owner.obj"), Path("src/caller.obj")]
            files = [root / p for p in relative]
            (root / "src").mkdir()
            files[0].write_bytes(obj(OWNER))
            raw = obj(ALIAS)
            files[1].write_bytes(raw)
            changes = proved_aliases(files, relative, MANIFEST, {ALIAS: {VA}})
            self.assertEqual(dict(changes), {1: {ALIAS: OWNER}})
            data, count = rename_symbols(raw, changes[1], retarget=False)
            self.assertEqual(count, 1)
            linked = CoffObject(data)
            call, = linked.sections[1].relocs
            self.assertEqual(linked.by_index[call.symbol].name, OWNER)
            self.assertEqual(linked.sections[0].data, CoffObject(raw).sections[0].data)

    def test_coalesces_only_identical_named_fixups_that_resolve_to_retail(self):
        def compiled(symbol, target):
            writer = ObjectWriter()
            code = b"\xa1" + struct.pack("<I", 4) + b"\xc3"
            writer.add_code_comdat([symbol], 16, fill=code.ljust(16, b"\x90"),
                                   align=16, relocs=[(1, target, REL_DIR32)])
            return writer.build()

        addresses = {ALIAS: {VA}, "_colour": {0x700000}}
        retail = b"\xa1" + struct.pack("<I", 0x700004) + b"\xc3"
        manifest = [dict(MANIFEST[0], size="6", sha256=sha256(retail).hexdigest())]
        with TemporaryDirectory() as folder:
            root = Path(folder)
            relative = [Path("src/owner.obj"), Path("src/caller.obj")]
            files = [root / p for p in relative]
            (root / "src").mkdir()
            files[0].write_bytes(compiled(OWNER, "_colour"))
            files[1].write_bytes(compiled(ALIAS, "_colour"))
            self.assertEqual(dict(proved_aliases(files, relative, manifest, addresses)), {1: {ALIAS: OWNER}})
            self.assertFalse(proved_aliases(files, relative, manifest, {**addresses, "_colour": {0x700004}}))
            self.assertFalse(proved_aliases(files, relative, manifest, {ALIAS: {VA}}))
            files[1].write_bytes(compiled(ALIAS, "_other"))
            self.assertFalse(proved_aliases(files, relative, manifest, {**addresses, "_other": {0x700000}}))

    def test_rel32_and_pooled_literal_require_independent_retail_proof(self):
        literal = "??_C@_00A@?$AA@"
        literal_va = 0x900000
        callee_va = VA - 0x100
        code = b"\x68\0\0\0\0\xe8\0\0\0\0\xc3"
        retail = b"\x68" + struct.pack("<I", literal_va) + b"\xe8" + struct.pack("<i", callee_va - VA - 10) + b"\xc3"
        manifest = [dict(MANIFEST[0], size=str(len(code)), sha256=sha256(retail).hexdigest())]
        addresses = {ALIAS: {VA}, "_callee": {callee_va}}

        def compiled(symbol, content=b"\0"):
            writer = ObjectWriter()
            writer.add_code_comdat([symbol], 16, fill=code.ljust(16, b"\x90"),
                                   relocs=[(1, literal, REL_DIR32), (6, "_callee", REL_REL32)])
            writer.sections.append((".bss", 0xC0101080, content, [literal], True, ()))
            return writer.build()

        def memory(address, size, original=b"\0"):
            if address == literal_va:
                return original[:size]
            return retail[address - VA:address - VA + size]

        with TemporaryDirectory() as folder:
            root = Path(folder)
            relative = [Path("src/owner.obj"), Path("src/caller.obj")]
            files = [root / p for p in relative]
            (root / "src").mkdir()
            files[0].write_bytes(compiled(OWNER))
            files[1].write_bytes(compiled(ALIAS))
            self.assertEqual(dict(proved_aliases(files, relative, manifest, addresses, memory)),
                             {1: {ALIAS: OWNER}})
            self.assertFalse(proved_aliases(files, relative, manifest, addresses))
            self.assertFalse(proved_aliases(files, relative, manifest, {**addresses, "_callee": {callee_va + 1}},
                                            memory))
            self.assertFalse(proved_aliases(files, relative, manifest, addresses,
                                            lambda va, size: memory(va, size, b"x")))
            files[1].write_bytes(compiled(ALIAS, b"x"))
            self.assertFalse(proved_aliases(files, relative, manifest, addresses, memory))

    def test_rejects_changed_code_ambiguous_address_and_wrong_owner_order(self):
        with TemporaryDirectory() as folder:
            root = Path(folder)
            relative = [Path("src/owner.obj"), Path("src/caller.obj")]
            files = [root / p for p in relative]
            (root / "src").mkdir()
            files[0].write_bytes(obj(OWNER))
            files[1].write_bytes(obj(ALIAS, b"\xcc"))
            self.assertFalse(proved_aliases(files, relative, MANIFEST, {ALIAS: {VA}}))
            files[1].write_bytes(obj(ALIAS))
            self.assertFalse(proved_aliases(files, relative, MANIFEST, {ALIAS: {VA, VA + 32}}))
            self.assertFalse(proved_aliases(files[::-1], relative[::-1], MANIFEST, {ALIAS: {VA}}))
