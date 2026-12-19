# SPDX-License-Identifier: MIT
"""Check that verified SDK archive members keep the same size and contents."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, set_alignment, set_section_names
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

        self.assertEqual(check(entries), {i: (1, name) for i, (name, _) in enumerate(entries)})
        self.assertEqual(check(entries[:-1]), {})
        self.assertEqual(check(entries + entries[:1]), {})
        blocks[sdk.VC6_IDS[entries[0][0]]] = bytes(sdk.GUID_SIZE)
        self.assertEqual(check(entries), {})

    def test_compact_archive_keeps_direct3d2_and_restores_directdraw2(self):
        addresses = {name: sdk.UUID_ADDRESS + i * 16 for i, name in enumerate(sdk.UUID_SYMBOLS)}
        addresses.update(sdk.VC6_IDS)
        blocks = {va: bytes([i]) * 16 for i, va in enumerate(addresses.values(), 1)}

        def archive(member, names):
            return write_archive(member, [(fixture_object([name], blocks[addresses[name]]), [name])
                                          for name in names])

        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            uuid, dx = root / "UUID.LIB", root / "DXGUID.LIB"
            uuid.write_bytes(archive("uuid.obj", reversed(sdk.UUID_SYMBOLS)))
            dx.write_bytes(archive("guid3.obj", reversed(sdk.VC6_IDS)))

            def placement(keep):
                directory = root / ("manifest" if keep else "ordered")
                staged = sdk.stage(uuid, dx, directory, lambda va, size: blocks[va][:size], keep_manifest=keep)
                members = []
                for source, result in zip((uuid, dx), staged, strict=True):
                    before, after = source.read_bytes(), result.read_bytes()
                    expected = bytearray(before)
                    for _, start, stop in archive_entries(before):
                        section, = CoffObject(after[start:stop]).sections
                        self.assertLess(section.name, ".rdata$0")
                        members.append((section.name, section.data))
                        body = before[start:stop]
                        if section.data == blocks[0x007F7C70 if keep else 0x007F8070]:
                            body = set_alignment(body, 1, 16)
                        expected[start:stop] = set_section_names(body, {1: section.name})
                    self.assertEqual(after, expected)
                self.assertEqual(len({group for group, _ in members}), 15)
                return {sdk.UUID_ADDRESS + i * 16: data for i, (_, data) in enumerate(sorted(members))}

            placed = placement(False)
            self.assertEqual(placed[0x007F7C70], blocks[0x007F8070])
            for va in (*range(0x007F7C80, 0x007F7CF0, 16), 0x007F7D00, 0x007F7D10, 0x007F7D50):
                self.assertEqual(placed[va], blocks[va])

            placed = placement(True)
            for va in (*range(0x007F7C70, 0x007F7D20, 16), 0x007F7D50):
                self.assertEqual(placed[va], blocks[va])

            uuid.write_bytes(archive("uuid.obj", (*sdk.UUID_SYMBOLS, sdk.UUID_SYMBOLS[0])))
            self.assertEqual(sdk.stage(uuid, dx, root / "bad", lambda va, _: blocks[va]), (dx,))
            self.assertFalse((root / "bad").exists())

    def test_verified_full_sdk_links_original_archives_in_both_modes(self):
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
            originals = uuid.read_bytes(), dx.read_bytes()
            out = root / "ordered"
            for keep in (False, True):
                with self.subTest(keep_manifest=keep):
                    staged = sdk.stage(uuid, dx, out, lambda address, _: blocks[address], keep_manifest=keep)
                    self.assertEqual(staged, (uuid, dx))
                    self.assertFalse(out.exists())
                    self.assertEqual((uuid.read_bytes(), dx.read_bytes()), originals)

            # A matching DXGUID member alone must not bypass UUID verification.
            blocks[sdk.UUID_ADDRESS] = bytes([255]) * sdk.GUID_SIZE
            self.assertEqual(sdk.stage(uuid, dx, out, lambda address, _: blocks[address]), (dx,))
            self.assertFalse(out.exists())
            blocks[sdk.UUID_ADDRESS] = uuid_payload[0]
            blocks[sdk.DXGUID_ADDRESS] = bytes(len(dx_payload))
            other = root/"unsupported"
            self.assertEqual(sdk.stage(uuid, dx, other, lambda address, _: blocks[address]), (dx,))
            self.assertFalse(other.exists())


if __name__ == "__main__":
    unittest.main()
