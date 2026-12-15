# SPDX-License-Identifier: MIT
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32
from native_control_layout import check_startup, headers, long_house_tail, session_order
from native_rtti import descriptors
from native_rules_data import section_by_name
from place_reconstructed import Object


def house_tail(order, following=b"TXT_LOW_POWER\0"):
    names = [f".?AV?${container}@PBVTeamTypeClass@@@@" for container in
             ("VectorClass", "DynamicVectorClass", "TypeList")]
    image = bytearray()
    writer = ObjectWriter()
    for name in names:
        image.extend(bytes(-len(image) % 8))
        image.extend(bytes.fromhex("94957f00") + bytes(4) + name.encode() + b"\0")
    image.extend(b"TXT_LOW_POWER\0")
    for i in order:
        name = names[i]
        writer.sections.append((".data", 0xC0401040, bytes(8) + name.encode() + b"\0",
                                ["??_R0" + name[1:] + "@8"], True, [(0, "??_7type_info@@6B@", REL_DIR32)]))
    writer.sections.append((".data", 0xC0301040, following, ["_end"], True))
    raw = writer.build()
    obj = CoffObject(raw)
    return long_house_tail(raw, obj, descriptors(raw, obj), {},
                           lambda va, n: image[va - 0x824680:va - 0x824680 + n])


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


def score(addend=8):
    reader = "?FUN_005C9B10@@YGHPAUHWND__@@IIJ@Z"
    first, second = "_DAT_0082FDFC", "_DAT_0082FE04"
    writer = ObjectWriter()
    pointers = [f"?DAT_{0x00844B24 + i:08X}@@3PADA" for i in range(0, 120, 4)]
    writer.sections.append((".data", 0xC0300040, bytes(120), pointers, False,
                            [(i, "_filename", REL_DIR32) for i in range(0, 120, 4)]))
    symbols = ["_iso", "_rad", "_controls", first, second]
    table = bytes(range(216))
    writer.sections.append((".rdata", 0x40400040, table, symbols, False))
    relocs = [(0x27E, first, REL_DIR32), (0x2B5, first, REL_DIR32), (0x33F, second, REL_DIR32)]
    code = bytearray(900)
    struct.pack_into("<I", code, 0x2B5, addend)
    writer.add_code_comdat([reader], len(code), fill=code, relocs=relocs)
    obj = Object(writer.build())
    for s, off in zip(pointers + symbols, [*range(0, 120, 4), 0, 8, 16, 176, 184]):
        struct.pack_into("<I", obj.records[obj.externals[s].index], 8, off)
    for offset, addr in ((0x27E, 0x82FDFC), (0x2B5, 0x82FE04), (0x33F, 0x82FE04)):
        struct.pack_into("<I", code, offset, addr)

    def read(address, size):
        if address == 0x82FDFC:
            return table[176:]
        start = address - 0x5C9B10
        return code[start:start + size]

    return Object(obj.build()), {reader: 0x5C9B10}, read


class ControlLayoutTests(unittest.TestCase):
    def test_session_requires_full_run_and_neighbors(self):
        self.assertEqual(session_order(*session()), [8, 9, 4, 5, 6, 7])
        self.assertFalse(session_order(*session(record=b"OTHER\0")))
        self.assertFalse(session_order(*session(order=(1, 0, 4, 5, 2, 3)), long_tail=True))
        self.assertFalse(session_order(*session(order=range(6))))

    def test_mission_last_requires_the_long_house_tail(self):
        mission = session(order=(0, 1, 4, 5, 2, 3))
        self.assertFalse(session_order(*mission))
        self.assertFalse(house_tail((0, 1, 2)))
        self.assertFalse(house_tail((1, 2, 0), b"OTHER\0"))
        self.assertFalse(house_tail((2, 1, 0)))
        self.assertEqual(session_order(*mission, long_tail=house_tail((1, 2, 0))), [4, 5, 8, 9, 6, 7])

    def test_score_preserves_pointer_and_loop_relocations(self):
        obj, starts, read = score()
        old = section_by_name(obj, ".data")
        headers(obj, starts, read)
        changed = Object(obj.build())
        new = section_by_name(changed, ".data")
        self.assertEqual(new.data, bytes(range(176, 184)) + old.data)
        self.assertEqual([(r.offset, r.symbol, r.type) for r in new.relocs],
                         [(r.offset + 8, r.symbol, r.type) for r in old.relocs])
        self.assertEqual(changed.externals["_DAT_0082FDFC"].section, new.number)
        self.assertEqual(changed.externals["_DAT_0082FE04"].value, 176)
        self.assertEqual(changed.coff.sections[2].relocs, obj.coff.sections[2].relocs)

    def test_startup_register_precedes_dll_without_reordering(self):
        register = (".data", 0xC0300040, b"\xff" * 4, ["_register"], False)
        dll = (".data", 0xC0301040, b"blowfish.dll\0", ["_dll"], True)
        vector = (".data", 0xC0401040, bytes(8) + b".?AV?$VectorClass@K@@\0", ["_vector"], True)

        def read(va, size):
            self.assertEqual((va, size), (0x840A74, 17))
            return register[2] + dll[2]

        writer = ObjectWriter()
        writer.sections.extend([register, dll, vector])
        check_startup(CoffObject(writer.build()), read)
        writer.sections[:] = [dll, register, vector]
        with self.assertRaises(ValueError):
            check_startup(CoffObject(writer.build()), read)

    def test_header_loop_requires_two_entries(self):
        with self.assertRaises(ValueError):
            headers(*score(addend=4))
