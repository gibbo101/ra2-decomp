# SPDX-License-Identifier: MIT
from pathlib import Path
from types import SimpleNamespace
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import REL_DIR32, REL_REL32
from native_readonly_literals import verified_operand


class NativeReadonlyLiteralTests(unittest.TestCase):
    def check_operand(self, kind=REL_DIR32, addend=0, old="pooled", target=0x007ED778):
        # Grouped code has an offset inside the section as well as the offset
        # from the retail function start. Check that both are used.
        prefix = bytes(9)
        instruction = b"\xdc\x1d" + struct.pack("<I", addend) + b"\x8b\xc8"
        relocation = SimpleNamespace(offset=len(prefix) + 2, type=kind, symbol=2)
        section = SimpleNamespace(is_code=True, number=1, data=prefix + instruction, relocs=[relocation])
        obj = SimpleNamespace(
            externals={"draw": SimpleNamespace(section=1, value=3)},
            coff=SimpleNamespace(sections=[section], by_index={2: SimpleNamespace(name=old)}),
        )
        return verified_operand(obj, "draw", 0x401008, target, "pooled", {"draw": 0x401000},
                                lambda a, n: b"\xdc\x1d\x78\xd7\x7e\x00\x8b\xc8")

    def test_only_rebinds_verified_dir32_operand(self):
        self.assertEqual(self.check_operand(), (1, 0))
        self.assertIsNone(self.check_operand(kind=REL_REL32))
        self.assertIsNone(self.check_operand(addend=4))
        self.assertIsNone(self.check_operand(old="other"))
        self.assertIsNone(self.check_operand(target=0x007ED779))


if __name__ == "__main__":
    unittest.main()
