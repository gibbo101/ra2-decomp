# SPDX-License-Identifier: MIT
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32, REL_REL32, rename_symbols
import native_purecall as purecall


HANDLER = 0x401000
TABLE = 0x402004
VTABLE = "??_7Abstract@@6B@"
BODY = b"\x33\xc0\xc3"


def vtable_object(*, kind=REL_DIR32, addend=0):
    writer = ObjectWriter()
    writer.sections.append((".rdata", 0x40300040, bytes(4) + addend.to_bytes(4, "little"),
                            [VTABLE], True, [(4, purecall.PURECALL, kind)]))
    return writer.build()


class NativePurecallTests(unittest.TestCase):
    def test_references_require_unique_retail_slot_and_dir32_without_addend(self):
        slots = {VTABLE: {(TABLE, 8)}}

        def read_word(va):
            return {TABLE + 4: HANDLER}.get(va, 0)

        verified = purecall.verified_references
        raw = CoffObject(vtable_object())
        self.assertEqual(verified(raw, slots, read_word, HANDLER), 1)
        self.assertFalse(verified(raw, {}, read_word, HANDLER))
        self.assertFalse(verified(raw, {VTABLE: {(TABLE, 4)}}, read_word, HANDLER))
        self.assertFalse(verified(raw, {VTABLE: {(TABLE, 8), (TABLE + 12, 8)}}, read_word, HANDLER))
        self.assertFalse(verified(raw, slots, read_word, HANDLER + 16))
        self.assertFalse(verified(CoffObject(vtable_object(kind=REL_REL32)), slots, read_word, HANDLER))
        self.assertFalse(verified(CoffObject(vtable_object(addend=4)), slots, read_word, HANDLER))

    def test_rename_undefined_preserves_relocations_and_commons(self):
        raw = vtable_object()
        changed, count = rename_symbols(raw, {purecall.PURECALL: "_GamePureVirtual"}, undefined=True)
        self.assertEqual(count, 1)
        old, new = CoffObject(raw), CoffObject(changed)
        self.assertEqual(old.sections, new.sections)
        ref, = new.sections[0].relocs
        self.assertEqual(new.by_index[ref.symbol].name, "_GamePureVirtual")
        writer = ObjectWriter()
        writer.add_common(purecall.PURECALL, 16)
        unchanged, count = rename_symbols(writer.build(), {purecall.PURECALL: "_GamePureVirtual"}, undefined=True)
        self.assertEqual(count, 0)
        self.assertEqual(unchanged, writer.build())

    def test_stages_only_with_original_body_and_provider(self):
        with TemporaryDirectory() as folder:
            root = Path(folder)
            objdir = root / "obj"
            src = objdir / "src"
            data = root / "data"
            src.mkdir(parents=True)
            data.mkdir()
            owner, user = src / "handler.obj", src / "client.obj"
            raw = vtable_object()
            user.write_bytes(raw)
            writer = ObjectWriter()
            writer.add_code_comdat(["_GamePureVirtual"], len(BODY), fill=BODY)
            owner.write_bytes(writer.build())
            retail, totals, rtti = [root / name for name in ("retail", "totals", "rtti")]
            retail.touch()
            totals.write_text(json.dumps({"_meta": {"sha256": "prepared"}}))
            rtti.write_text(json.dumps({"purecall_va": hex(HANDLER)}))
            placement = {"symbols": [[".rdata", TABLE, 8, VTABLE, "vtable", "client.obj"]]}
            (data / "manifest.csv").write_text("address,size,symbol,source,sha256\n"
                                               f"{hex(HANDLER)},3,_GamePureVirtual,src/handler.cpp,{sha256(BODY).hexdigest()}\n")
            image = BODY + bytes(8) + HANDLER.to_bytes(4, "little")
            sections = [(".text", HANDLER, 3, 0, 3), (".rdata", TABLE, 8, 7, 8)]
            with (patch.multiple(purecall.paths, ROOT=root, RETAIL=retail, TOTALS=totals, RTTI_CLASSES=rtti),
                  patch.object(purecall, "load_pe", return_value=(image, 0x400000, sections))):
                objects = [owner, user]
                out = root / "out"
                staged = purecall.stage(objects, objdir, out, placement)
                self.assertEqual(staged, [owner, out / "retail-purecall/src/client.obj"])
                self.assertEqual(user.read_bytes(), raw)
                self.assertEqual(purecall.stage(objects, objdir, out, None), objects)
                owner.write_bytes(raw)
                self.assertEqual(purecall.stage(objects, objdir, out, placement), objects)


if __name__ == "__main__":
    unittest.main()
