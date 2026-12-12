# SPDX-License-Identifier: MIT
from hashlib import sha256
import json
import struct
import unittest
from unittest.mock import patch

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, ObjectWriter, REL_REL32
import native_wonline as wol


class WonlineLayoutTests(unittest.TestCase):
    def test_insertion_preserves_the_relocation_and_external_specialization(self):
        writer = ObjectWriter()
        code = b"\xe8\0\0\0\0" + b"\x90" * 11 + b"\xc3" * 16
        donor = b"\xcc" * 16
        grow = b"\xc3" * 144
        writer.sections.append((".text", 0x60500020, code, ["_before", "_after"], False,
                                ((1, "_donor", REL_REL32),)))
        writer.add_code_comdat(["_donor"], len(donor), fill=donor)
        writer.add_code_comdat(["?growVector@?$ArrayList@I@@AAEDXZ"], len(grow), fill=grow)
        raw = bytearray(writer.build())
        obj = CoffObject(raw)
        after = next(sym for sym in obj.symbols if sym.name == "_after")
        table, = struct.unpack_from("<I", raw, 8)
        struct.pack_into("<I", raw, table + 18 * after.index + 8, 16)
        obj = CoffObject(raw)
        bounds = [(sym.name, a, b) for sym, sec, a, b in obj.functions() if sec.number == 1]
        digest = sha256(json.dumps(bounds, separators=(",", ":")).encode()).hexdigest()
        rows = [{"address": va, "source": wol.SOURCE, "symbol": name}
                for va, name in [(0x1020, "_donor"), (0x1030, "_after"), (0x007AEEC0, "?growVector@?$ArrayList@I@@AAEDXZ")]]
        with patch.multiple(wol, AUDITED={sha256(code).hexdigest(): digest}, RUNS=((0x1020, 0x1030),)):
            result = CoffObject(wol.restore(bytes(raw), rows, lambda va, _: donor if va == 0x1020 else grow))
        moved = result.sections[0]
        self.assertEqual(moved.data, code[:16] + donor + code[16:])
        self.assertFalse(any(s.flags & 0x800 for s in result.sections))
        fix, = moved.relocs
        self.assertEqual((fix.offset, result.by_index[fix.symbol].name, result.by_index[fix.symbol].value),
                         (1, "_donor", 16))
        self.assertEqual(next(s.storage for s in result.symbols if s.name == "?growVector@?$ArrayList@I@@AAEDXZ"), CLASS_EXTERNAL)
