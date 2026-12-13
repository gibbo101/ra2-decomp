# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32
from native_control_layout import session_order
from native_rules_data import section_by_name
from place_reconstructed import Object


def session(order=(2, 3, 4, 5, 0, 1), record=b"RECORD.BIN\0"):
    names = [f".?AV?${container}@{arg}@@@@"
             for arg in ("PAVPhoneEntryClass", "PAVMultiMission", "PAUGlobalPacketType")
             for container in ("VectorClass", "DynamicVectorClass")]
    image = bytearray(b"TXT_CWAIT_STAR70" + bytes(4) + b"P\0\0\0T\0\0\0")
    for name in names:
        image.extend(bytes(-(len(image) - 28) % 8))
        image.extend(struct.pack("<II", 0x007F9594, 0) + name.encode() + b"\0")
    image.extend(bytes(3) + b"RECORD.BIN\0")
    writer = ObjectWriter()
    for i, data in enumerate((b"TXT_CWAIT_STAR70\0", b"P\0", b"T\0")):
        writer.sections.append((".data", 0xC0301040, data, [f"_s{i}"], True))
    for i in order:
        name = names[i]
        writer.sections.append((".data", 0xC0401040, bytes(8) + name.encode() + b"\0",
                                ["??_R0" + name[1:] + "@8"], True, [(0, "??_7type_info@@6B@", REL_DIR32)]))
    writer.sections.append((".data", 0xC0301040, record, ["_end"], True))
    raw = writer.build()
    return raw, CoffObject(raw), {}, lambda va, n: image[va - 0x83ED44:va - 0x83ED44 + n]


class ControlLayoutTests(unittest.TestCase):
    def test_session_requires_full_run_and_neighbors(self):
        self.assertEqual(session_order(*session()), [8, 9, 4, 5, 6, 7])
        self.assertFalse(session_order(*session(record=b"OTHER\0")))
        self.assertEqual(session_order(*session(order=(0, 1, 4, 5, 2, 3))), [4, 5, 8, 9, 6, 7])
        self.assertFalse(session_order(*session(order=(1, 0, 4, 5, 2, 3))))
        self.assertFalse(session_order(*session(order=range(6))))
