# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))


class WolBssTests(unittest.TestCase):
    @staticmethod
    def wol_runs():
        # CD runs of adjacent definitions. Each width excludes inter-run alignment.
        return {
            0xB73680: (4, 72, 32, 4, 4, 4, 12, 4, 12, 256, 4),
            0xB7381C: (512, 4, 4, 4, 128), 0xB73AA8: (12, 4, 4), 0xB73AC0: (8,),
            0xB73ACC: (4, 4), 0xB73AE0: (4, 4, 12), 0xB73AF8: (56, 4, 128, 32),
            0xB73BD8: (12,), 0xB73BE8: (268, 260), 0xB73DF8: (16, 4),
            0xB73E10: (12, 32, 4, 4, 8192), 0xB75E48: (8, 4), 0xB75E58: (260, 4, 8, 4, 512),
            0xB7617C: (4, 4, 4, 12, 4, 4, 4, 8, 128, 4, 4, 4, 4, 256, 256, 4, 4, 32, 8, 4, 4, 4, 4, 12),
            0xB76488: (136, 12), 0xB76520: (12,), 0xB76530: (56, 132, 4, 4),
            0xB765F8: (12, 4, 56, 56, 4), 0xB76680: (56, 4, 4, 512, 56) + (4,) * 7 + (64, 4, 4),
            0xB76960: (16, 12), 0xB76980: (16, 56, 248, 4, 4, 4), 0xB76AD0: (16, 12, 4, 3),
            0xB76AF4: (4, 8, 12, 4, 268, 4, 4, 512, 4, 12, 4, 4),
            0xB76E40: (2368,) + (4,) * 7, 0xB777A0: (12,), 0xB777B0: (108,),
            0xB77820: (12, 4, 16, 128, 8, 4, 4, 4),
            0xB778D8: (16, 8, 4, 4, 4, 4, 12, 32, 4, 128, 12) + (4,) * 9 + (16, 4, 4, 12, 132, 4, 4, 4, 44, 4),
            0xB77AD0: (512, 4), 0xB77CD8: (8, 4, 4, 128, 4, 4, 4, 4),
            0xB77D80: (56, 4, 4, 1, 1, 2) + (4,) * 14, 0xB77E00: (4,) * 6, 0xB77E1C: (4, 4),
            0xB77E26: (1, 1, 4, 4, 16) + (4,) * 10 + (1,), 0xB77E6C: (4, 4, 1, 2),
            0xB77E78: (20, 4, 4), 0xB77E98: (4,), 0xB77EA0: (4, 4, 4),
            0xB785C0: (64, 1), 0xB78608: (8,), 0xB78620: (512,),
        }

    def test_complete_storage_keeps_event_statics_common(self):
        import struct
        from coff import CoffObject
        from coffgen import ObjectWriter, read_symbols, REL_DIR32
        from native_wol_bss import BEGIN, END, OLE, order

        names = {0xB73680: "?DAT_00B73680@@3HA", 0xB76520: "?g_ChanListQueue@@3V?$ArrayList@I@@A",
                 0xB73A24: OLE, 0xB73A28: "?DAT_00B73A28@@3PADA", 0xB73CF4: "?DAT_00B73CF4@@3PADA",
                 0xB77E18: "?DAT_00B77E18@@3HA", 0xB77E75: "?DAT_00B77E75@@3DA"}
        storage = {0xB73818: 4, 0xB73AC8: 4, 0xB73AD4: 12, 0xB7616C: 16,
                   0xB77AC4: 12, 0xB77D78: 8, 0xB77E24: 2}
        runs = self.wol_runs()
        for va, width in storage.items():
            names[va] = f"?DAT_{va:08X}@@3PAEA"
            runs[va] = (width,)
        runs[0xB77E18] = (4,)
        entries = []
        for va, widths in sorted(runs.items()):
            for width in widths:
                size = {0xB76AF0: 4, 0xB77E75: 3}.get(va, width)
                entries.append((va, size, names.get(va, f"_field_{va:x}")))
                va += size
        regular, commons = entries[:-4], entries[-4:]
        offsets = {}
        cursor = 0
        # Distribute the compiled block's padding at aligned boundaries.
        padding = 18468 - cursor - sum(size for _, size, _ in regular)
        for _, size, name in regular:
            gap = -cursor % 8
            if size >= 8 and gap <= padding:
                cursor += gap
                padding -= gap
            offsets[name] = cursor
            cursor += size

        self.assertEqual(cursor, 18468)
        writer = ObjectWriter()
        writer.sections.append((".bss", 0xC0400080, bytes(18468), list(offsets), False))
        for _, size, name in commons:
            writer.add_common(name, size)
        readers = [(4 * i, name, REL_DIR32) for i, (_, _, name) in enumerate(commons)]
        writer.sections.append((".text", 0x60500020, bytes(16), ["_read"], False, readers))
        raw = bytearray(writer.build())
        table, = struct.unpack_from("<I", raw, 8)
        struct.pack_into("<I", raw, 40, 0)
        for index, name, *_ in read_symbols(raw):
            if name in offsets:
                struct.pack_into("<IhH", raw, table + 18 * index + 8, offsets[name], 1, 0)
        raw = bytes(raw)
        ordered = order(raw, entries)
        obj = CoffObject(ordered)
        self.assertEqual(len(obj.sections), 2)
        self.assertEqual(len(obj.sections[0].data), END - BEGIN)
        self.assertEqual(obj.sections[1].relocs, CoffObject(raw).sections[1].relocs)
        for rel, (_, size, name) in zip(obj.sections[1].relocs, commons, strict=True):
            sym = obj.by_index[rel.symbol]
            self.assertEqual((sym.name, sym.section, sym.value), (name, 0, size))
        self.assertEqual(order(ordered, entries), ordered)
        self.assertEqual(order(raw, entries[:-1]), raw)
        va, size, name = entries[-1]
        for bad in [(va + 4, size, name), (va, size - 1, name), (va, size, "_other")]:
            self.assertEqual(order(raw, entries[:-1] + [bad]), raw)

        # A real reference would invalidate the inferred allocation.
        indices = {name: i for i, name, *_ in read_symbols(raw)}
        relocations, = struct.unpack_from("<I", raw, 20 + 40 + 24)
        for va in (0xB73A24, 0xB73A28, 0xB73CF4, *storage):
            altered = bytearray(raw)
            struct.pack_into("<I", altered, relocations + 4, indices[names[va]])
            self.assertEqual(order(bytes(altered), entries), bytes(altered))

        # Keep the symbol inventory and count, but overlap an inferred definition.
        moved = [(0xB73818 if va == 0xB73A20 else va, w, n) for va, w, n in entries]
        self.assertNotEqual(moved, entries)
        self.assertEqual(order(raw, moved), raw)
