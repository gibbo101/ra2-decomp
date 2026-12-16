# SPDX-License-Identifier: MIT
"""Test interleaving a single MASM contribution with native grouped code."""

import struct
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from coff import CoffObject
from coffgen import (ALIGN, CLASS_STATIC, ObjectWriter, REL_DIR32, REL_REL32, SCN_LNK_COMDAT,
                     SCN_CNT_INITIALIZED_DATA, SCN_MEM_READ, SCN_MEM_WRITE, read_symbols)
from place_reconstructed import Object, insert_routine, place, select_assembly


def grouped_code(first=b"\xc3", *, comdat=False, lines=False, shared=None):
    writer = ObjectWriter()
    code = first.ljust(16, b"\xcc") + (b"\xb9" if shared else b"\xe8") + b"\0\0\0\0\xc3"
    ref = (17, shared, REL_DIR32) if shared else (17, "_asm", REL_REL32)
    writer.add_code_comdat(["_first", "_after"], len(code), fill=code, relocs=[ref])
    if shared:
        flags = SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ | SCN_MEM_WRITE | SCN_LNK_COMDAT | ALIGN[4]
        writer.sections.append((".data", flags, b"shared\0", [shared], True, ()))
        writer.sections.append((".data", flags, b"later\0", ["??_C@later"], True, ()))
    obj = bytearray(writer.build())
    symbol_offset = struct.unpack_from("<I", obj, 8)[0]
    after = next(r[0] for r in read_symbols(obj) if r[1] == "_after")
    struct.pack_into("<I", obj, symbol_offset + 18 * after + 8, 16)
    if not comdat:
        flags = struct.unpack_from("<I", obj, 56)[0]
        struct.pack_into("<I", obj, 56, flags & ~SCN_LNK_COMDAT)
        obj[symbol_offset + 32] = 0
    if lines:
        # A line symbol record, then one source line at _after's code offset.
        line_table = struct.pack("<IHIH", after, 0, 16, 9)
        auxiliary = struct.pack("<IIIIH", 0, 6, symbol_offset, 0, 0)
        obj[symbol_offset + after * 18 + 17] = 1
        at = symbol_offset + (after + 1) * 18
        obj[at:at] = auxiliary
        obj[symbol_offset:symbol_offset] = line_table
        struct.pack_into("<I", obj, 8, symbol_offset + len(line_table))
        struct.pack_into("<I", obj, 12, 6)
        struct.pack_into("<I", obj, 48, symbol_offset)
        struct.pack_into("<H", obj, 54, 2)
        # The trailing reference's symbol index moves when the auxiliary is added.
        reloc_pointer = struct.unpack_from("<I", obj, 44)[0]
        index = struct.unpack_from("<I", obj, reloc_pointer + 4)[0]
        struct.pack_into("<I", obj, reloc_pointer + 4, index + 1)
        struct.pack_into("<H", obj, symbol_offset + len(line_table) + 18 + 6, 2)
    return bytes(obj)


def assembly(*, writable=False, pointer=False):
    writer = ObjectWriter()
    code = b"\xa1\0\0\0\0\xe8\0\0\0\0\xc3"
    writer.add_code_comdat(["_asm"], len(code), align=4, fill=code,
                          relocs=[(1, "_private_data", REL_DIR32), (6, "_long_external_name", REL_REL32)])
    section = ".data" if writable else ".rdata"
    flags = SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ | ALIGN[4]
    if writable:
        flags |= SCN_MEM_WRITE
    payload = bytes(4) if pointer else b"DATA"
    fixups = [(0, "_long_external_name", REL_DIR32)] if pointer else ()
    writer.sections.append((section, flags, payload, ["_private_data"], False, fixups))
    output = bytearray(writer.build())
    symbol_offset = struct.unpack_from("<I", output, 8)[0]
    data = next(x for x in read_symbols(output) if x[1] == "_private_data")
    struct.pack_into("<HB", output, symbol_offset + 18 * data[0] + 14, 0, CLASS_STATIC)
    return bytes(output)


class PlaceReconstructedTests(unittest.TestCase):
    def test_selects_an_exact_assembler_body_and_retires_its_cpp_debug_records(self):
        cpp_writer = ObjectWriter()
        cpp_writer.add_code_comdat(["_asm"], 16, fill=b"\xcc" * 16)
        cpp_writer.sections.append((".debug$S", SCN_LNK_COMDAT | SCN_CNT_INITIALIZED_DATA | ALIGN[4],
                                    b"C++ debug", [], True, ()))
        cpp_writer.sections.append((".rdata", SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ | ALIGN[4],
                                    b"unrelated", ["_unrelated"], False, ()))
        cpp = Object(cpp_writer.build())
        debug_symbol = cpp.section_definition(cpp.coff.sections[1])
        struct.pack_into("<HB", cpp.records[debug_symbol.index + 1], 12, 1, 5)
        cpp_raw = cpp.build()
        asm_writer = ObjectWriter()
        code = b"\x33\xc0\xc3"
        asm_writer.add_code_comdat(["_asm"], len(code), fill=code)
        asm_raw = asm_writer.build()

        def read_retail(address, extent):
            self.assertEqual((address, extent), (0x1000, 16))
            return code.ljust(extent, b"\xcc")

        result = Object(select_assembly(Object(cpp_raw), Object(asm_raw), "_asm", 0x1000, read_retail))
        self.assertEqual(result.coff.sections[0].data, code.ljust(16, b"\xcc"))
        self.assertEqual(result.coff.sections[1].data, b"")
        self.assertEqual(result.coff.sections[2].data, b"unrelated")
        self.assertEqual(result.externals["_asm"].index, cpp.externals["_asm"].index)
        self.assertEqual(result.externals["_asm"].section, 1)
        self.assertIsNone(select_assembly(Object(cpp_raw), Object(asm_raw), "_asm", 0x1000,
                                          lambda address, extent: bytes(extent)))

    def test_code_symbols_and_both_kinds_of_relocations_follow_the_move(self):
        source, donor = grouped_code(), assembly()
        result = CoffObject(insert_routine(source, donor, "_first", "_asm", "_after"))
        original_code = CoffObject(source).sections[0].data
        donor_code = CoffObject(donor).sections[0].data
        sections = result.sections
        self.assertEqual(sections[0].data, original_code[:16] + donor_code.ljust(16, b"\xcc") + original_code[16:])
        self.assertEqual(sections[1].data, b"DATA")
        symbols = {s.name: (s.section, s.value) for s in result.symbols}
        self.assertEqual(symbols["_first"], (1, 0))
        self.assertEqual(symbols["_asm"], (1, 16))
        self.assertEqual(symbols["_after"], (1, 32))
        self.assertEqual(symbols["_private_data"], (2, 0))
        self.assertEqual([(r.offset, result.by_index[r.symbol].name, r.type) for r in sections[0].relocs],
                         [(17, "_private_data", REL_DIR32), (22, "_long_external_name", REL_REL32),
                          (33, "_asm", REL_REL32)])

    def test_private_string_follows_shared_string_only_for_reverse_use_order(self):
        shared, private = "??_C@shared", "??_C@private"
        cpp = grouped_code(shared=shared)

        def combine(first, second, label):
            writer = ObjectWriter()
            code = b"\xb9\0\0\0\0\xba\0\0\0\0\xc3"
            writer.add_code_comdat(["_asm"], len(code), align=4, fill=code,
                                   relocs=[(1, first, REL_DIR32), (6, second, REL_DIR32)])
            flags = SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ | SCN_MEM_WRITE | ALIGN[4]
            writer.sections.append((".data", flags, b"private\0", [label], False, ()))
            asm = Object(writer.build())
            asm.records[asm.externals[label].index][16] = CLASS_STATIC
            obj = CoffObject(insert_routine(cpp, asm.build(), "_first", "_asm", "_after"))
            text = obj.sections[0]
            refs = sorted(text.relocs, key=lambda r: r.offset)
            self.assertEqual([obj.by_index[r.symbol].name for r in refs], [first, second, shared])
            for ref in refs:
                self.assertEqual(text.data[ref.offset:ref.offset + 4], bytes(4))
                sym = obj.by_index[ref.symbol]
                expected = b"shared\0" if sym.name == shared else b"private\0"
                self.assertEqual(obj.sections[sym.section - 1].data, expected)
            return [s.data for s in obj.sections if s.name == ".data"]

        self.assertEqual(combine(private, shared, private), [b"shared\0", b"private\0", b"later\0"])
        appended = [b"shared\0", b"later\0", b"private\0"]
        self.assertEqual(combine(shared, private, private), appended)
        self.assertEqual(combine("_other", shared, "_other"), appended)

    def test_carries_private_masm_writable_data(self):
        result = CoffObject(insert_routine(grouped_code(), assembly(writable=True), "_first", "_asm", "_after"))
        data = result.sections[1]
        self.assertEqual((data.name, data.data), (".data", b"DATA"))
        self.assertTrue(data.flags & SCN_MEM_WRITE)
        private = result.by_index[result.sections[0].relocs[0].symbol]
        self.assertEqual((private.name, private.section, private.value), ("_private_data", 2, 0))

    def test_rejects_private_writable_data_with_an_internal_fixup(self):
        with self.assertRaisesRegex(ValueError, "unsupported reconstruction relocation target _private_data"):
            insert_routine(grouped_code(), assembly(writable=True, pointer=True), "_first", "_asm", "_after")

    def test_updates_line_addresses_and_function_auxiliary_file_pointer(self):
        combined = insert_routine(grouped_code(lines=True), assembly(), "_first", "_asm", "_after")
        line_location = struct.unpack_from("<I", combined, 48)[0]
        after = next(r[0] for r in read_symbols(combined) if r[1] == "_after")
        symbol_offset = struct.unpack_from("<I", combined, 8)[0]
        self.assertEqual(struct.unpack_from("<IHIH", combined, line_location), (after, 0, 32, 9))
        self.assertEqual(struct.unpack_from("<I", combined, symbol_offset + 18 * (after + 1) + 8)[0],
                         line_location)

    def test_leaves_comdat_code_to_the_linker(self):
        self.assertIsNone(insert_routine(grouped_code(comdat=True), assembly(), "_first", "_asm", "_after"))

    def test_rejects_an_unrelocated_branch_over_the_inserted_range(self):
        with self.assertRaisesRegex(ValueError, "unrelocated branch crosses"):
            insert_routine(grouped_code(first=b"\xeb\x0e"), assembly(), "_first", "_asm", "_after")

    def test_selects_neighbours_from_manifest_and_stages_without_modifying_inputs(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            objdir = root / "obj"
            cpp = objdir / "src/shape.obj"
            donor = objdir / "src/ra2asm/shape.obj"
            donor.parent.mkdir(parents=True)
            original, assembled = grouped_code(), assembly()
            cpp.write_bytes(original)
            donor.write_bytes(assembled)
            rows = [{"address": 0x1000, "source": "src/shape.cpp", "symbol": "_first"},
                    {"address": 0x1010, "source": "src/ra2asm/shape.asm", "symbol": "_asm"},
                    {"address": 0x1020, "source": "src/shape.cpp", "symbol": "_after"}]
            out = root / "link"
            staged = place([cpp, donor], objdir, out, list(reversed(rows)))
            self.assertEqual(staged, [out / "reconstructed/src/shape.obj"])
            self.assertEqual(cpp.read_bytes(), original)
            self.assertEqual(donor.read_bytes(), assembled)
            rows.append({"address": 0x1030, "source": rows[1]["source"], "symbol": "_other"})
            self.assertEqual(place([cpp, donor], objdir, out, rows), [cpp, donor])
