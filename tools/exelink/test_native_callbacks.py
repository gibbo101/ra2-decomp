# SPDX-License-Identifier: MIT
from contextlib import redirect_stderr
from hashlib import sha256
import io
import json
from pathlib import Path
import struct
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32, read_symbols
import native_callbacks as callbacks


def fixture(addend=0):
    writer = ObjectWriter()
    writer.sections.extend((
        (".text", 0x60500020, b"LEFTNEXTCALL", ["_left", "_next", "_call"], False),
        (".data", 0xC0300040, struct.pack("<I", addend), ["_pointer"], False, [(0, "_call", REL_DIR32)]),
    ))
    raw = bytearray(writer.build())
    table, = struct.unpack_from("<I", raw, 8)
    indices = {name: index for index, name, *_ in read_symbols(raw)}
    for name, value in (("_next", 4), ("_call", 8)):
        struct.pack_into("<I", raw, table + 18 * indices[name] + 8, value)
    # The last line for the callback deliberately points at its exclusive end.
    lines = struct.pack("<IHIH", indices["_call"], 0, 12, 40)
    raw[table:table] = lines
    struct.pack_into("<I", raw, 8, table + len(lines))
    struct.pack_into("<I", raw, 20 + 28, table)
    struct.pack_into("<H", raw, 20 + 34, 2)
    return bytes(raw)


class NativeCallbackTests(unittest.TestCase):
    def reorder(self, raw, retail=b"CALL", placements=((0x1000, 0x1004, 0x1004),)):
        obj = CoffObject(raw)
        code = obj.sections[0]
        bounds = [(s.name, a, b) for s, sec, a, b in obj.functions() if sec is code]
        digest = sha256(json.dumps(bounds, separators=(",", ":")).encode()).hexdigest()
        rows = [{"address": address, "symbol": name, "source": callbacks.OWNERDRAW}
                for address, name in ((0x1000, "_call"), (0x1004, "_next"))]
        with patch.dict(callbacks.LAYOUTS, {callbacks.OWNERDRAW: (placements, {sha256(code.data).hexdigest(): digest})}):
            return callbacks.reorder(raw, rows, lambda *_: retail, callbacks.OWNERDRAW)

    def test_moves_the_line_at_the_callback_end_with_its_owner(self):
        raw = fixture()
        result = self.reorder(raw)
        obj = CoffObject(result)
        self.assertEqual(obj.sections[0].data, b"LEFTCALLNEXT")
        line_at, = struct.unpack_from("<I", result, 20 + 28)
        self.assertEqual(struct.unpack_from("<IH", result, line_at + 6), (8, 40))
        self.assertEqual(obj.sections[1], CoffObject(raw).sections[1])
        ref = obj.sections[1].relocs[0]
        self.assertEqual((obj.by_index[ref.symbol].name, obj.by_index[ref.symbol].value), ("_call", 4))

    def test_places_the_final_grouped_function_before_standalone_sections(self):
        raw = fixture()
        result = self.reorder(raw, retail=b"NEXT", placements=((0x1004, 0x1008, None),))
        self.assertEqual(CoffObject(result).sections[0].data, b"LEFTCALLNEXT")

    def test_rejects_an_addend_or_different_retail_body(self):
        raw = fixture(addend=4)
        self.assertEqual(self.reorder(raw), raw)
        raw = fixture()
        self.assertEqual(self.reorder(raw, retail=b"ABCD"), raw)

    def test_warns_when_audited_code_has_unaudited_names(self):
        raw = fixture()
        code = CoffObject(raw).sections[0]
        stderr = io.StringIO()
        audited = {sha256(code.data).hexdigest(): "0" * 64}
        with patch.dict(callbacks.LAYOUTS, {callbacks.OWNERDRAW: ((), audited)}), redirect_stderr(stderr):
            self.assertEqual(callbacks.reorder(raw, [], lambda *_: b"", callbacks.OWNERDRAW), raw)
        self.assertIn("callback reorder skipped", stderr.getvalue())

    def test_unaudited_code_is_skipped_without_a_warning(self):
        raw = fixture()
        stderr = io.StringIO()
        with patch.dict(callbacks.LAYOUTS, {callbacks.OWNERDRAW: ((), {})}), redirect_stderr(stderr):
            self.assertEqual(callbacks.reorder(raw, [], lambda *_: b"", callbacks.OWNERDRAW), raw)
        self.assertEqual(stderr.getvalue(), "")


if __name__ == "__main__":
    unittest.main()
