# SPDX-License-Identifier: MIT
import itertools
from types import SimpleNamespace
import unittest

from native_wol_bss import order_run, wide_positions


class WolBssTests(unittest.TestCase):
    def test_retail_order_with_mixed_slot_widths(self):
        # The first two four-byte slots occupy different halves of an aligned pair.
        widths = [4, 8, 4, 8, 4, 4]
        positions = [0, 4, 12, 16, 24, 28]
        symbols = [SimpleNamespace(value=pos) for pos in positions]
        slots = list(zip([60, 50, 30, 20, 10, 40], symbols, widths))
        ordered = order_run(slots, 8)
        candidates = []
        for permutation in itertools.permutations(slots):
            pos = 0
            for _, symbol, width in permutation:
                if (symbol.value - pos) % 8:
                    break
                pos += width
            else:
                candidates.append([va for va, _, _ in permutation])
        address = {symbol.value: va for va, symbol, _ in slots}
        self.assertEqual([address[s.value] for s, _ in ordered], min(candidates))
        cursor = 0
        for symbol, offset in ordered:
            self.assertEqual(offset, cursor)
            cursor += widths[positions.index(symbol.value)]
        self.assertEqual(cursor, sum(widths))

    def test_late_storage_requires_all_four_aligned_subsections(self):
        from coffgen import ObjectWriter
        from native_wol_bss import has_late_storage

        def build(parts):
            writer = ObjectWriter()
            writer.sections.append((".data", 0xC0300040, b".bss$y3\0", ["_marker"], False))
            for index, size, alignment in parts:
                flags = 0xC0000080 | (alignment.bit_length() << 20)
                writer.sections.append((f".bss$y{index}", flags, bytes(size), [f"_p{index}"], False))
            return writer.build()

        rows = [(0, 64, 32), (1, 1, 4), (2, 8, 8), (3, 512, 32)]
        self.assertTrue(has_late_storage(build(rows)))
        for bad in ([], rows[:-1], rows[1:], rows[::-1], rows[:-1] + [(3, 512, 4)],
                    rows[:-1] + [(3, 511, 32)]):
            self.assertFalse(has_late_storage(build(bad)))

    @staticmethod
    def wol_runs():
        # CD runs of adjacent definitions. Each width excludes inter-run alignment.
        return {
            0xB73680: (4, 72, 32, 4, 4, 4, 12, 4, 12, 256, 4),
            0xB7381C: (512, 4, 4), 0xB73AA8: (12, 4, 4), 0xB73AC0: (8,),
            0xB73ACC: (4, 4), 0xB73AE0: (4, 4, 12), 0xB73AF8: (56, 4, 128, 32),
            0xB73BD8: (12,), 0xB73BE8: (268,), 0xB73DF8: (16, 4),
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

    def test_wide_wol_restores_the_channel_and_player_runs(self):
        runs = self.wol_runs()
        for extent, timer, guard in ((18596, 1552, 13624), (18604, 1848, 13632)):
            with self.subTest(extent=extent):
                self.check_wol_layout(runs, extent, timer, guard)

    def test_complete_storage_accepts_both_compiler_extents_and_preserves_relocations(self):
        import struct
        from coff import CoffObject
        from coffgen import ObjectWriter, read_symbols, REL_DIR32
        from native_wol_bss import BEGIN, END, LATE, OLE, has_late_storage, order

        names = {va: name for va, _, name in LATE}
        names[0xB76678] = "?SnmpExtensionQueryPtr@@3P6GHEPAUSnmpVarBindList@@PAJ1@ZA"
        names[0xB76680] = "?g_WDTTeams@@3V?$Dictionary@VWstring@@H@@A"
        names.update({0xB73680: "?DAT_00B73680@@3HA", 0xB76520: "?g_ChanListQueue@@3V?$ArrayList@I@@A",
                      0xB77E18: "?DAT_00B77E18@@3HA", 0xB77E75: "?DAT_00B77E75@@3DA"})
        # The full inventory moves the word at 0xB77E18 out of Init and
        # includes the last alignment byte in the 0xB77E75 slot.
        runs = self.wol_runs()
        runs[0xB77E18] = (4,)
        entries = []
        for va, widths in sorted(runs.items()):
            for width in widths:
                size = 3 if va == 0xB77E75 else width
                entries.append((va, size, names.get(va, f"_field_{va:x}")))
                va += size
        offsets = {OLE: 0}
        cursor = 4
        for _, size, name in entries:
            offsets[name] = cursor
            cursor += size

        for extent in (18604, 18612):
            writer = ObjectWriter()
            writer.sections.append((".bss", 0xC0400080, bytes(extent), list(offsets), False))
            readers = [(4 * i, name, REL_DIR32) for i, (_, _, name) in enumerate(LATE)]
            writer.sections.append((".text", 0x60500020, bytes(16), ["_read"], False, readers))
            raw = bytearray(writer.build())
            table, = struct.unpack_from("<I", raw, 8)
            struct.pack_into("<I", raw, 40, 0)
            for index, name, *_ in read_symbols(raw):
                if name in offsets:
                    struct.pack_into("<IhH", raw, table + 18 * index + 8, offsets[name], 1, 0)
            raw = bytes(raw)
            ordered = order(raw, entries, combined=True)
            self.assertTrue(has_late_storage(ordered))
            obj = CoffObject(ordered)
            self.assertEqual(len(obj.sections[0].data), END - BEGIN)
            self.assertEqual(obj.sections[1].relocs, CoffObject(raw).sections[1].relocs)
            for index, rel in enumerate(obj.sections[1].relocs):
                sym = obj.by_index[rel.symbol]
                self.assertEqual((sym.name, sym.value), (LATE[index][2], 0))
                self.assertEqual(obj.sections[sym.section - 1].name, f".bss$y{index}")
            self.assertEqual(order(ordered, entries, combined=True), ordered)
            self.assertEqual(order(raw, entries[:-1], combined=True), raw)
            for width, expected in ((8, ordered), (12, raw)):
                padded = [(va, width if va == 0xB76678 else size, name) for va, size, name in entries]
                self.assertEqual(order(raw, padded, combined=True), expected)

    def check_wol_layout(self, runs, extent, timer, guard):
        fixed = {0xB78608: timer, 0xB78600: guard, 0xB76AF0: guard + 1,
                 0xB76AF4: guard + 4, 0xB76188: guard + 8, 0: guard + 20}
        slots = {0: (guard + 20, 4)}
        for va, widths in runs.items():
            for size in widths:
                slots[va] = fixed.get(va), size
                va += size
        offsets = wide_positions(slots, extent)
        self.assertEqual(offsets.keys(), slots.keys())
        self.assertEqual(offsets[0xB76520], 12800)
        # The guard and OLE slots used to split the selection and buddy runs.
        for va in slots:
            if 0xB73680 <= va < 0xB77AD0 and va != 0xB73BE8:
                self.assertEqual(offsets[va] - offsets[0xB76520], va - 0xB76520, hex(va))
        self.assertEqual(offsets[0xB77AD0], 0)
        self.assertEqual(offsets[0xB78620], 2248)
        self.assertEqual(offsets[0xB78608] % 8, 0)
        self.assertEqual(offsets[0] % 4, 0)
        cursor = 0
        for va in sorted(offsets, key=offsets.get):
            self.assertIn(offsets[va] - cursor, range(5))
            cursor = offsets[va] + slots[va][1]
        self.assertEqual(cursor, 18576)
        self.assertEqual(offsets[0xB77D80] + 56, offsets[0xB77D70])
        self.assertEqual(offsets[0xB77D74], offsets[0xB77D70] + 4)
        self.assertEqual(offsets[0xB77E04], offsets[0xB77E00] + 4)
        self.assertEqual(offsets[0xB77E08], offsets[0xB77E00] + 8)
        for va in slots:
            if 0xB77E0C <= va < 0xB77EB0:
                self.assertEqual(cursor - offsets[va], 0xB77EB0 - va, hex(va))
        self.assertEqual(wide_positions({**slots, 0xB77E04: (0, 3), 0xB77E08: (0, 5)}, extent), {})
        self.assertEqual(wide_positions({**slots, 0xB78608: (timer + 8, 8)}, extent), {})
        self.assertEqual(wide_positions({**slots, 0xB78600: (guard - 1, 1)}, extent), {})
        self.assertEqual(wide_positions({**slots, 0: (guard + 12, 4)}, extent), {})
        self.assertEqual(wide_positions({**slots, 0xB73684: (1932, 76)}, extent), {})
        self.assertEqual(wide_positions({**slots, 0xB77900: (17816, 8)}, extent), {})
