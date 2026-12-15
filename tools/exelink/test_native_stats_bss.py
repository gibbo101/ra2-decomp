# SPDX-License-Identifier: MIT
from pathlib import Path
from tempfile import TemporaryDirectory
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from coff import CoffObject
from coffgen import ObjectWriter, REL_DIR32, read_symbols
from native_stats_bss import PACKET, stage


def fixture(path, size, slots):
    writer = ObjectWriter()
    writer.sections.extend((
        (".bss", 0xC0400080, bytes(size), list(slots), False),
        (".text", 0x60500020, bytes(4), ["_use"], False, [(0, next(iter(slots)), REL_DIR32)]),
    ))
    raw = bytearray(writer.build())
    table, = struct.unpack_from("<I", raw, 8)
    struct.pack_into("<I", raw, 40, 0)
    for index, name, *_ in read_symbols(raw):
        if name in slots:
            struct.pack_into("<I", raw, table + index * 18 + 8, slots[name])
            struct.pack_into("<H", raw, table + index * 18 + 14, 0)
    path.write_bytes(raw)


class StatsBSSTests(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.out = Path(temp.name)
        self.objects = [self.out / (name + ".obj") for name in ("conquer", "startup", "statbtn", "stats")]
        self.rows = []
        self.placement = {"symbols": self.rows}
        self.objects.insert(1, self.out / "facing.obj")
        positions = (0, 8, 24, 40, 48, 56, 64, 72, 80, 96, 104, 112, 120, 132, 136, 144, 152)
        widths = (8, 12, 16, 4, 8, 8, 8, 8, 16, 8, 8, 8, 12, 4, 8, 4, 8)
        offsets = (16, 48, 32, 60, 104, 64, 8, 136, 88, 24, 0, 72, 120, 144, 80, 148, 112)
        slots = {}
        for pos, width, offset in zip(positions, widths, offsets):
            va = 0x0089E918 + pos
            name = {40: "_CELL_NONE", 56: "_?$S126@?1??IPX_Call_Back@@YIXXZ@4EA",
                    152: "?DAT_0089E9B0@@3JA", 80: "_COORD_NONE"}.get(pos, f"_c{va:X}")
            self.rows.append((".bss", va, width, name, "bss", "conquer.obj"))
            slots[name] = offset
        fixture(self.objects[0], 152, slots)

        positions = (0, 8, 65544, 65560, 65568, 65576, 65584, 65592, 65608, 65616, 65624,
                     65632, 65644, 65648, 65656, *range(65660, 65708, 4))
        widths = (8, 65536, 16, 8, 8, 8, 8, 16, 8, 8, 8, 12, 4, 8, 4) + (4,) * 12
        offsets = (16, 24, 65568, 65584, 65632, 8, 65664, 65616, 65560, 0, 65592, 65648,
                   65672, 65608, 65676, 65588, 65640, 65600, *range(65680, 65716, 4))
        names = {65560: "_CELL_NONE", 65592: "_COORD_NONE", 65660: "?ExceptionReturnStack@@3IA",
                 65664: "?ExceptionReturnAddress@@3IA", 65668: "?ExceptionReturnFrame@@3IA"}
        slots = {}
        for pos, width, offset in zip(positions, widths, offsets):
            name = names.get(pos, f"_f{pos}")
            self.rows.append((".bss", 0x008A3A00 + pos, width, name, "bss", "facing.obj"))
            slots[name] = offset
        fixture(self.objects[1], 65716, slots)

        positions = (0, 8, 24, 32, 40, 48, 56, 80, 96, 104, 112, 120, 132, 136, 144, 148, 152, 156, 160, 164, 165)
        widths = (8, 16, 4, 8, 8, 8, 24, 16, 8, 8, 8, 12, 4, 8, 4, 4, 4, 4, 4, 1, 1)
        offsets = (16, 32, 48, 104, 8, 128, 136, 88, 24, 0, 72, 112, 160, 80, 164, 68, 64, 52, 56, 60, 168)
        slots = {}
        names = {24: "_CELL_NONE", 80: "_COORD_NONE", 160: "?DAT_00B0BCF0@@3PBVShapeSet@@B"}
        for va, width, offset in zip(positions, widths, offsets):
            name = names.get(va, f"_s{va}")
            self.rows.append((".bss", 0x00B0BC50 + va, width, name, "bss", "startup.obj"))
            slots[name] = offset
        fixture(self.objects[2], 169, slots)
        fixture(self.objects[3], 16, {"_RECT_NONE": 0})
        offsets = (16, 40, 56, 64, 120, 8, 152, 84, 72, 104, 32, 128, 0, 88, 160, 136, 164, 96, 168, 24, 172)
        positions = (0, 8, 24, 32, 40, 48, 56, 64, 72, 88, 104, 112, 120, 128, 136, 144, 156, 160, 168, 172, 176)
        widths = (8, 16, 8, 8, 8, 8, 8, 4, 12, 16, 8, 8, 8, 8, 4, 12, 4, 8, 4, 4, 4)
        slots = {}
        for va, width, offset in zip(positions, widths, offsets):
            name = {172: "?GameTimerInUse@@3_NA", 176: PACKET}.get(va, f"_t{va}")
            self.rows.append((".bss", 0x00B0BD08 + va, width, name, "bss", "stats.obj"))
            slots[name] = offset
        fixture(self.objects[4], 176, slots)
        self.rows.append((".bss", 0x00B0BCF8, 16, "_RECT_NONE", "bss", "statbtn.obj"))

    def test_orders_both_runs_and_retains_relocations(self):
        staged = stage(self.objects, self.out, self.placement)
        for src, dst, size, anchor, offset in ((self.objects[0], staged[0], 156, "_c89E920", 8),
                                               (self.objects[1], staged[1], 65708, "?ExceptionReturnStack@@3IA", 65660),
                                               (self.objects[2], staged[2], 166, "_s165", 165),
                                               (self.objects[4], staged[4], 180, PACKET, 176)):
            before, after = CoffObject(src.read_bytes()), CoffObject(dst.read_bytes())
            self.assertEqual(len(after.sections[0].data), size)
            self.assertEqual(after.sections[1:], before.sections[1:])
            self.assertEqual([s.value for s in after.symbols if s.name == anchor], [offset])
        positions = {s.name: s.value for s in CoffObject(staged[0].read_bytes()).symbols}
        for _, va, _, name, _, owner in self.rows:
            if owner == "conquer.obj" and 0x0089E918 <= va <= 0x0089E968:
                self.assertEqual(positions[name], va - 0x0089E918, name)
        self.assertEqual(positions["_c89E988"], 112)
        self.assertEqual(positions["_c89E990"], 120)
        self.assertEqual(positions["_c89E9A0"], 136)
        startup = {s.name: s.value for s in CoffObject(staged[2].read_bytes()).symbols}
        self.assertEqual(startup["?DAT_00B0BCF0@@3PBVShapeSet@@B"], 160)
        self.assertEqual(startup["_s164"], 164)
        self.assertEqual(staged[3], self.objects[3])
        self.assertEqual(stage(staged, self.out, self.placement), staged)

    def test_rejects_mouse_pointer_in_init_or_overlapping_the_flags(self):
        index = next(i for i, row in enumerate(self.rows) if row[1] == 0x00B0BCF0)
        section, va, _, name, kind, _ = self.rows[index]
        for width, owner in ((4, "init.obj"), (8, "startup.obj")):
            self.rows[index] = (section, va, width, name, kind, owner)
            self.assertEqual(stage(self.objects, self.out, self.placement), self.objects)

    def test_rejects_partial_or_ambiguous_inputs(self):
        for index in (0, 20, 32, 45, -2, -1):
            partial = {"symbols": [row for row in self.rows if row != self.rows[index]]}
            self.assertEqual(stage(self.objects, self.out, partial), self.objects)
        doubled = self.objects + self.objects
        self.assertEqual(stage(doubled, self.out, self.placement), doubled)
        fixture(self.objects[4], 180, {"?GameTimerInUse@@3_NA": 172, PACKET: 175})
        self.assertEqual(stage(self.objects, self.out, self.placement), self.objects)
