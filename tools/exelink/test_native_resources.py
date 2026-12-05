# SPDX-License-Identifier: MIT
import shutil
import struct
import subprocess
import tempfile
from pathlib import Path
import unittest

import link_diag
import native_resources as native
import paths
import rsrc_pack
from verify_vtable import VerifyError


class NativeResourceTests(unittest.TestCase):
    def test_cd_record_order_keeps_compiled_headers_and_resource_languages(self):
        header = struct.pack("<IIHHHH16x", 0, 32, 65535, 0, 65535, 0)
        keys = [(16, 1, 1033), (3, 1, 1033), (14, 20, 1033),
                (5, 24, 1033), (5, 24, 1031), (4, 1, 1033), (1, 1, 1033), (12, 99, 1033)]
        records = {k: native.artwork_record(k, bytes([i]) * (i + 1)) for i, k in enumerate(keys)}
        changed = bytearray(records[keys[3]])
        struct.pack_into("<H", changed, 20, 0x30)
        records[keys[3]] = bytes(changed)
        templates = header + b"".join(records[k] for k in keys if k[0] in (16, 5, 4))
        art = {k: bytes([i]) * (i + 1) for i, k in enumerate(keys) if k[0] in (1, 3, 12, 14)}
        self.assertEqual(native.merge_resources(templates, art), header + b"".join(records.values()))
        for invalid in (templates[:-1], templates + records[keys[3]], templates[32:]):
            with self.assertRaises(VerifyError):
                native.merge_resources(invalid, art)

    @unittest.skipUnless(shutil.which("wine") and (paths.BIN / "RC.EXE").is_file()
                         and (paths.ROOT / "orig/gamemd.exe").is_file(), "requires VC6, Wine and game artwork")
    def test_linker_relocates_every_resource(self):
        reference = paths.ROOT / "orig/gamemd.exe"
        raw, base = native.resource_section(reference)
        expected = rsrc_pack.leaves(raw, base)
        _, env = link_diag.toolenv()
        bases = set()
        with tempfile.TemporaryDirectory() as temp:
            work = Path(temp)
            obj = native.build(reference, work)
            for alignment in (4096, 65536):
                image = work / f"resources-{alignment}.dll"
                subprocess.run(["wine", str(paths.BIN / "LINK.EXE"), "/DLL", "/NOENTRY", "/FIXED",
                                "/NOLOGO", "/MACHINE:IX86", f"/ALIGN:{alignment}",
                                "/OUT:" + link_diag.wine_path(image), link_diag.wine_path(obj)],
                               cwd=work, env=env, check=True, capture_output=True)
                section, rva = native.resource_section(image)
                bases.add(rva)
                actual = rsrc_pack.leaves(section, rva)
                self.assertEqual(actual.keys(), expected.keys())
                for key, (start, length) in actual.items():
                    off, size = expected[key]
                    self.assertEqual(section[start:start+length], raw[off:off+size], key)
        self.assertEqual(len(bases), 2)
