# SPDX-License-Identifier: MIT

from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import unittest

from coff import CoffObject
from coffgen import ObjectWriter, REL_REL32, SCN_LNK_COMDAT, read_symbols
from grouped_aliases import fold, stage


def compiled(second=b"\xe8\0\0\0\0\xc3", target="_callee", cross_cut=False):
    first = b"\xe8\0\0\0\0\xc3"
    caller = b"\xe8\0\0\0\0\xc3"
    relocs = [(1, "_callee", REL_REL32), (17, target, REL_REL32)]
    if cross_cut:
        caller = b"\xeb\xde"  # Unrelocated jump from the third body to the first.
    else:
        relocs.append((33, "_alias", REL_REL32))
    body = first.ljust(16, b"\x90") + second.ljust(16, b"\x90") + caller
    writer = ObjectWriter()
    writer.add_code_comdat(["_canonical", "_alias", "_caller"], len(body), fill=body, align=16,
                          relocs=relocs)
    raw = bytearray(writer.build())
    symoff, = struct.unpack_from("<I", raw, 8)
    flags, = struct.unpack_from("<I", raw, 56)
    struct.pack_into("<I", raw, 56, flags & ~SCN_LNK_COMDAT)
    raw[symoff + 32] = 0
    values = {"_alias": 16, "_caller": 32}
    for index, name, *_ in read_symbols(raw):
        if name in values:
            struct.pack_into("<I", raw, symoff + 18 * index + 8, values[name])
    return bytes(raw)


class GroupedAliasesTests(unittest.TestCase):
    def test_preserves_both_function_symbols_and_alias_call(self):
        raw = compiled()
        result = CoffObject(fold(raw, "_canonical", "_alias", 6))
        original = CoffObject(raw)
        code = result.sections[0]
        self.assertEqual(code.data, original.sections[0].data[:16] + original.sections[0].data[32:])
        self.assertEqual([(s.name, s.value) for s in result.symbols if s.storage == 2 and s.section > 0],
                         [("_canonical", 0), ("_alias", 0), ("_caller", 16)])
        self.assertEqual([(r.offset, result.by_index[r.symbol].name, r.type) for r in code.relocs],
                         [(1, "_callee", REL_REL32), (17, "_alias", REL_REL32)])

    def test_refuses_equal_bytes_with_different_relocation_targets(self):
        raw = compiled(target="_other_callee")
        self.assertIsNone(fold(raw, "_canonical", "_alias", 6))

    def test_refuses_non_identical_code_and_incorrect_retail_extent(self):
        raw = compiled(second=b"\xe8\0\0\0\0\xcc")
        self.assertIsNone(fold(raw, "_canonical", "_alias", 6))
        self.assertIsNone(fold(compiled(), "_canonical", "_alias", 5))

    def test_refuses_a_span_crossed_by_an_unrelocated_jump(self):
        self.assertIsNone(fold(compiled(cross_cut=True), "_canonical", "_alias", 6))

    def test_stages_only_unambiguous_retail_alias_without_editing_original(self):
        manifest = [{"addr": "0x401000", "sym": "_canonical", "tu": "src/example.cpp", "len": "0x6"}]
        with TemporaryDirectory() as folder:
            root = Path(folder)
            objdir = root / "obj"
            path = objdir / "src/example.obj"
            path.parent.mkdir(parents=True)
            raw = compiled()
            path.write_bytes(raw)
            ambiguous = {"_alias": {0x401000, 0x401040}}
            self.assertEqual(stage([path], objdir, root, manifest, ambiguous), [path])
            result, = stage([path], objdir, root, manifest, {"_alias": {0x401000}})
            self.assertEqual(result, root / "folded-aliases/src/example.obj")
            self.assertEqual(path.read_bytes(), raw)
            self.assertEqual(result.read_bytes(), fold(raw, "_canonical", "_alias", 6))
            previous = root / "prior-stage"
            staged_input = previous / "src/example.obj"
            staged_input.parent.mkdir(parents=True)
            staged_input.write_bytes(raw)
            composed = stage([staged_input], objdir, root, manifest, {"_alias": {0x401000}},
                             prior_stages=(previous,))
            self.assertEqual(composed, [result])
