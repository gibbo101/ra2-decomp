# SPDX-License-Identifier: MIT
from contextlib import redirect_stderr
from hashlib import sha256
import io
import json
import struct
import unittest
from unittest.mock import patch

import coffgen
from coff import CoffObject
from coffgen import CLASS_EXTERNAL, ObjectWriter, REL_REL32
import native_wonline as wol


class WonlineLayoutTests(unittest.TestCase):
    def fixture(self):
        writer = ObjectWriter()
        code = b"\xe8\0\0\0\0" + b"\x90" * 11 + b"\xc3" * 16
        donor = b"\xcc" * 16
        grow = b"\xc3" * 144
        writer.sections.append((".text", 0x60500020, code, ["_before", "_after"], False,
                                ((1, "_donor", REL_REL32),)))
        # Same-named debug sections for one donor plus an unrelated COMDAT.
        for _ in range(3):
            writer.sections.append((".debug$S", 0x42101040, b"debug", [], True, ()))
        donor_section = len(writer.sections) + 1
        writer.add_code_comdat(["_donor"], len(donor), fill=donor)
        writer.add_code_comdat(["?growVector@?$ArrayList@I@@AAEDXZ"], len(grow), fill=grow)
        raw = bytearray(writer.build())
        obj = CoffObject(raw)
        after = next(sym for sym in obj.symbols if sym.name == "_after")
        table, = struct.unpack_from("<I", raw, 8)
        debug = [sym for sym in obj.symbols if sym.name == ".debug$S"]
        for sym in debug[:2]:
            struct.pack_into("<HB", raw, table + 18 * sym.index + 30, donor_section, 5)
        struct.pack_into("<I", raw, table + 18 * after.index + 8, 16)
        obj = CoffObject(raw)
        bounds = [(sym.name, a, b) for sym, sec, a, b in obj.functions() if sec.number == 1]
        digest = sha256(json.dumps(bounds, separators=(",", ":")).encode()).hexdigest()
        rows = [{"address": va, "source": wol.SOURCE, "symbol": name}
                for va, name in [(0x1020, "_donor"), (0x1030, "_after"), (0x007AEEC0, "?growVector@?$ArrayList@I@@AAEDXZ")]]
        return bytes(raw), code, donor, grow, debug, digest, rows

    def test_insertion_preserves_the_relocation_and_external_specialization(self):
        raw, code, donor, grow, debug, digest, rows = self.fixture()
        with patch.multiple(wol, AUDITED={sha256(code).hexdigest(): digest}, RUNS=((0x1020, 0x1030),)):
            restored = wol.restore(raw, rows, lambda va, _: donor if va == 0x1020 else grow)
        result = CoffObject(restored)
        table, = struct.unpack_from("<I", restored, 8)
        for sym, selection in zip(debug, (0, 0, 2), strict=True):
            self.assertEqual(struct.unpack_from("<HB", restored, table + 18 * sym.index + 30), (0, selection))
            self.assertEqual(bool(result.sections[sym.section - 1].flags & coffgen.SCN_LNK_COMDAT), bool(selection))
        moved = result.sections[0]
        self.assertEqual(moved.data, code[:16] + donor + code[16:])
        self.assertFalse(any(s.flags & 0x800 for s in result.sections))
        fix, = moved.relocs
        self.assertEqual((fix.offset, result.by_index[fix.symbol].name, result.by_index[fix.symbol].value),
                         (1, "_donor", 16))
        self.assertEqual(next(s.storage for s in result.symbols if s.name == "?growVector@?$ArrayList@I@@AAEDXZ"), CLASS_EXTERNAL)

    def test_warns_when_audited_code_has_unaudited_names(self):
        raw, code, donor, grow, _, _, rows = self.fixture()
        stderr = io.StringIO()
        with (patch.multiple(wol, AUDITED={sha256(code).hexdigest(): "0" * 64}, RUNS=((0x1020, 0x1030),)),
              redirect_stderr(stderr)):
            self.assertEqual(wol.stage(raw, rows, lambda va, _: donor if va == 0x1020 else grow), raw)
        self.assertIn("COMDAT runs not restored", stderr.getvalue())
