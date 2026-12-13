"""Only complete, understood linker fields can be excluded from byte comparison."""
import struct
from types import SimpleNamespace
import unittest

import check
from coff import CODE, REL_DIR32, CoffObject, Reloc, Section, Symbol


def compare(body, retail, reloc, target=0x401000, declared_size=None):
    orig = SimpleNamespace(base=0x400000, end=0x500000, sizes={0x402000: declared_size or len(retail)},
                           read=lambda va, n: retail[va - 0x402000:va - 0x402000 + n],
                           u32=lambda va: struct.unpack_from("<I", retail, va - 0x402000)[0])
    obj = CoffObject.__new__(CoffObject)
    obj.sections = [Section(1, ".text", body, CODE, [reloc])]
    obj.symbols = [Symbol(0, "_f", 0, 1, 0x20, 2), Symbol(1, "_data", 0, 0, 0, 2)]
    obj.by_index = {s.index: s for s in obj.symbols}
    return check.compare(orig, obj, b"", 0x402000, "f", {}, {"_data": target})


class RelocationTests(unittest.TestCase):
    def test_absolute_padding_entry_cannot_hide_different_code(self):
        self.assertFalse(compare(b"\x31\xc0\x40\xc3", b"\x31\xc0\x48\xc3", Reloc(0, 0, 0)).matched)

    def test_unsupported_field_cannot_hide_different_code(self):
        self.assertFalse(compare(b"\x31\xc0\x40\xc3", b"\x31\xc0\x48\xc3", Reloc(0, 1, 0xA)).matched)

    def test_relocation_crossing_function_end_cannot_hide_code(self):
        self.assertFalse(compare(b"\x40\xc3", b"\x48\xc3", Reloc(0, 1, REL_DIR32)).matched)

    def test_short_retail_read_does_not_prove_a_full_body(self):
        self.assertFalse(compare(b"\xc3", b"\xc3", Reloc(0, 0, 0), declared_size=2).matched)

    def test_dir32_removes_signed_addend_modulo_32_bits(self):
        compiled = b"\x68" + struct.pack("<i", -0x401008) + b"\xc3"
        retail = b"\x68" + struct.pack("<I", 0xFFFFFFF8) + b"\xc3"
        self.assertTrue(compare(compiled, retail, Reloc(1, 1, REL_DIR32)).matched)
        self.assertFalse(compare(compiled, retail, Reloc(1, 1, REL_DIR32), 0x401001).matched)
