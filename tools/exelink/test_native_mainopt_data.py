# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, ObjectWriter, REL_DIR32
from native_mainopt_data import LOCAL_BASE, LOCALS, TABLE_BASE, order_mainopt
from native_rules_data import section_by_name, section_symbols
from place_reconstructed import Object


DIALOG_STATE = b"\xff" * 16 + struct.pack("<I", 1)
LABEL = b"TXT_MEDIUM\0"


def fixture(missing=False):
    writer = ObjectWriter()
    literal = "??_C@_0L@BLEB@TXT_MEDIUM?$AA@"
    refs = [(i, literal, REL_DIR32) for i in range(20, 68 if missing else 72, 4)]
    writer.sections.append((".data", 0xC0300040, DIALOG_STATE + bytes(52), [], False, refs))
    writer.sections.append((".data", 0xC0301040, LABEL, [literal], True))
    obj = Object(writer.build())
    for index, prefix in enumerate(LOCALS):
        obj.add_symbol(prefix, index * 4, 1, 0, CLASS_STATIC)
    for offset in (0, 12, 24):
        obj.add_symbol(f"?DAT_{TABLE_BASE + offset:08X}@@3PAPBDA", offset + 20, 1, 0, CLASS_EXTERNAL)
    return obj.build()


def read(address, size):
    if (address, size) == (LOCAL_BASE, 20):
        return DIALOG_STATE
    if TABLE_BASE <= address < LOCAL_BASE and size == 4:
        return struct.pack("<I", 0x812340)
    return {(0x812340, len(LABEL)): LABEL}[address, size]


class MainOptDataTests(unittest.TestCase):
    def test_moves_label_relocations_and_all_eight_definitions(self):
        raw = fixture()
        moved = order_mainopt(raw, read)
        obj = Object(moved)
        section = section_by_name(obj, ".data")
        self.assertEqual(section.data, bytes(52) + DIALOG_STATE)
        before = Object(raw)
        original = section_by_name(before, ".data")
        self.assertEqual([(r.offset, r.symbol, r.type) for r in section.relocs],
                         [(r.offset - 20, r.symbol, r.type) for r in original.relocs])
        slots = section_symbols(obj, section)
        for index, s in section_symbols(before, original).items():
            self.assertEqual(slots[index].value, s.value + 52 if s.value < 20 else s.value - 20)
        self.assertEqual(order_mainopt(moved, read), moved)

    def test_rejects_missing_relocation_or_changed_label(self):
        raw = fixture(missing=True)
        self.assertEqual(order_mainopt(raw, read), raw)
        raw = fixture()
        self.assertEqual(order_mainopt(raw, lambda a, n: bytes(n) if a == 0x812340 else read(a, n)), raw)
