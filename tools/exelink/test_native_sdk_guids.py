# SPDX-License-Identifier: MIT
"""Check that verified SDK archive members keep the same size and contents."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from coffgen import CLASS_EXTERNAL, section_alignment, set_alignment, set_section_names
from crt_ident import archive_entries
from implib import _Names, _coff, _sym, write_archive
import native_sdk_guids as sdk


def fixture_object(names, payload):
    strings = _Names()
    symbols = [_sym(strings, name, i * sdk.GUID_SIZE, 1, CLASS_EXTERNAL)
               for i, name in enumerate(names)]
    return _coff([(".rdata", 0x40400040, payload, [])], symbols, bytes(strings.table))


class NativeSdkGuidsTests(unittest.TestCase):
    def test_separate_guid_members_require_the_complete_verified_set(self):
        entries = [(name, bytes([i]) * sdk.GUID_SIZE) for i, name in enumerate(sdk.VC6_IDS, 1)]
        blocks = {sdk.VC6_IDS[name]: data for name, data in entries}

        def check(items):
            raw = write_archive("guid3.obj", [(fixture_object([name], data), [name])
                                              for name, data in items])
            return sdk.individual_sections(raw, lambda address, size: blocks[address][:size])

        self.assertEqual(check(entries), {i: 1 for i in range(len(entries))})
        self.assertEqual(check(entries[:-1]), {})
        self.assertEqual(check(entries + entries[:1]), {})
        blocks[sdk.VC6_IDS[entries[0][0]]] = bytes(sdk.GUID_SIZE)
        self.assertEqual(check(entries), {})

    def test_stage_changes_only_section_headers_for_the_matching_sdk(self):
        dx_names = ("_DX_A", "_DX_B")
        uuid_names = sdk.UUID_SYMBOLS
        uuid_payload = [bytes([i]) * sdk.GUID_SIZE for i in range(len(uuid_names))]
        dx_payload = bytes(range(len(dx_names) * sdk.GUID_SIZE))
        blocks = {sdk.UUID_ADDRESS + i * sdk.GUID_SIZE: data for i, data in enumerate(uuid_payload)}
        blocks[sdk.DXGUID_ADDRESS] = dx_payload
        with tempfile.TemporaryDirectory() as folder, patch.object(sdk, "DXGUID_COUNT", len(dx_names)):
            root = Path(folder)
            uuid = root/"UUID.LIB"
            dx = root/"DXGUID.LIB"
            uuid.write_bytes(write_archive("uuid.obj", [
                (fixture_object([name], data), [name]) for name, data in zip(uuid_names, uuid_payload, strict=True)
            ]))
            dx.write_bytes(write_archive("dxguid.obj", [(fixture_object(dx_names, dx_payload), dx_names)]))
            out = root/"ordered"
            staged = sdk.stage(uuid, dx, out, lambda address, _: blocks[address])
            self.assertEqual(staged, (out/uuid.name, out/dx.name))
            for original, result in zip((uuid, dx), staged, strict=True):
                before = original.read_bytes()
                expected = bytearray(before)
                for index, (_, start, stop) in enumerate(archive_entries(before)):
                    body = set_section_names(before[start:stop], {1: sdk.SUBSECTION})
                    if original == uuid and index == 0:
                        body = set_alignment(body, 1, 16)
                        self.assertEqual(section_alignment(body, 1), 16)
                    expected[start:stop] = body
                self.assertEqual(result.read_bytes(), expected)

            blocks[sdk.DXGUID_ADDRESS] = bytes(len(dx_payload))
            other = root/"unsupported"
            self.assertEqual(sdk.stage(uuid, dx, other, lambda address, _: blocks[address]), (dx,))
            self.assertFalse(other.exists())


if __name__ == "__main__":
    unittest.main()
