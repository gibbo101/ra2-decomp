# SPDX-License-Identifier: MIT
"""Restore the retail offsets within completely verified native BSS blocks."""

from collections import Counter, defaultdict
import csv
import struct

import native_bss_groups

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import (CLASS_STATIC, COMDAT_ANY, I386, SCN_LNK_COMDAT, SCN_LNK_NRELOC_OVFL,
                     read_symbols, section_alignment)
from data_layout import normal_name
from hybrid import Retail
import native_wol_bss
import paths

UNINITIALIZED_DATA = 0x80
WIDE_EMPTY = "??_C@_11A@?$AA?$AA@"
EMPTY_STRINGS = {"??_C@_00A@?$AA@": b"\0", WIDE_EMPTY: b"\0\0"}

# These four definitions occupy a closed window before ParticleSystemTypes.
# The offsets describe VC6's original object, before the retail permutation.
PLAYER_STORAGE = {
    "?PlayerAborts@@3_NA": (0x00A83D48, 1, 24),
    "?PlayerWins@@3_NA": (0x00A83D49, 3, 25),
    "?PlayerPtr@@3PAVHouseClass@@A": (0x00A83D4C, 4, 28),
    "?ShowTimers@@3V?$DynamicVectorClass@PAVSuperClass@@@@A": (0x00A83D50, 24, 0),
}
PLAYER_WINDOW = (0x00A83D48, 0x00A83D68)
PLAYER_NEXT = "?ParticleSystemTypes@@3V?$DynamicVectorClass@PAVParticleSystemTypeClass@@@@A"


def dense(ranges, size, alignment, exact_padding=False):
    """Require a complete block, with room only for ordinary alignment between variables."""
    cursor = 0
    for start, width in sorted(ranges):
        if width <= 0 or not 0 <= start - cursor < alignment:
            return False
        if exact_padding and not alignment_gap(cursor, start, alignment):
            return False
        cursor = start + width
    return (0 <= size - cursor < alignment
            and (not exact_padding or alignment_gap(cursor, size, alignment)))


def order_globals_storage(raw, entries, *, combined=False):
    """Restore the queue and scenario runs in the existing Globals contribution."""
    size = 0x1DAC4A
    obj = CoffObject(raw)
    blocks = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(blocks) != 1 or len(blocks[0].data) != size or section_alignment(raw, blocks[0].number) != 8:
        return raw
    offsets = {normal_name(s.name): s.value for s in obj.symbols
               if s.section == blocks[0].number and s.name != ".bss"}
    slots = {va: (offsets.get(name), width) for va, width, name in entries}
    anchors = {
        0x00887734: (0x1DAC28, 4), 0x00889F64: (0x1DAC2C, 1),  # empty strings
        0x008B41F8: (0x140, 1884176), 0x00A802C8: (0x1CC188, 14736),
        0x00A83C58: (0x1CFB18, 16), 0x00A83C68: (0x1CFB28, 24),
        0x00A83C80: (0x1CFB40, 24), 0x00A83C98: (0x1CFB58, 24),
        0x00A83CB8: (0x1CFB70, 24), 0x00A83CD0: (0x1CFB88, 4),
        0x00A83ED0: (0x1CFB90, 29452), 0x00A8B238: (0x1D70F8, 12508),
        0x00A8E7B0: (0x1DA690, 276), 0x00A8E9A8: (0x1DA880, 24),
        0x00A8E9C0: (0x1DA898, 176), 0x00A8EA70: (0x1DA948, 116),
        0x00A8EB60: (0x1DAA38, 184), 0x00A8ECE0: (0x1DABA0, 72),
        0x00A8ED40: (0x1DAC00, 24), 0x00A8ED84: (0x1DAC1C, 4),
        0x00A8E958: (0x1CC180, 8), 0x00A8EDD8: (0x1DAC44, 4),
    }
    if (offsets.get("?DAT_00887734@@3PAGA") != 0x1DAC28
            or offsets.get("?DAT_00889F64@@3PADA") != 0x1DAC2C):
        return raw
    if (len(entries) != len(slots) or len(slots) != 137 or any(k is None for k, _ in slots.values())
            or any(slots.get(va) != pair for va, pair in anchors.items())
            or not dense(slots.values(), size, 8, exact_padding=True)):
        return raw

    if not combined:
        # The two empty strings precede LogicTags in the CD and are bound to their
        # earlier owners by native_empty_strings. Keep DoList and OutList in place.
        runs = (
            (0x008B40C8, 0x008B4100, 8), (0x008B4108, 0x008B4170, 64),
            (0x008B4190, 0x008B41C0, 168), (0x008B4178, 0x008B4190, 240),
            (0x008B41C0, 0x008B41F8, 264),
            # Keep the displaced type vectors between OutList and RECT_NONE.
            (0x00A8EB28, 0x00A8EB58, 0x1CFB18),
            # Keep CD spacing through Anims and the two network managers.
            (0x00A83C58, 0x00A8EB18, 0x1CFB60),
            (0x00A8EB60, 0x00A8EC18, 0x1DAA20),
            (0x00A8ED78, 0x00A8ED80, 0x1DAAE0),
            (0x00A8ECE0, 0x00A8ED40, 0x1DAAE8),
            (0x00A8EC30, 0x00A8ECD1, 0x1DAB48),
        )
        singles = {
            0x00887734: 0, 0x00889F64: 4, 0x00A83CD9: 216, 0x00A8EB20: 224, 0x00A8ECD8: 232,
            0x00A8EC18: 0x1CFB48, 0x00A80220: 0x1DA860, 0x00A8EB58: 0x1DAAD8,
            0x00A8ED58: 0x1DABEC, 0x00A8ED40: 0x1DAC20, 0x00A8EDDC: 0x1DAC48,
        }
        bindings = {}
        cursor = 0x1DABF0
        previous = 0
        for va, width, name in sorted(entries):
            if va < previous or width <= 0:
                return raw
            previous = va + width
            if name.endswith("@@3_NA"):
                width = 1
            alignment = min(8, width & -width)
            offset = offsets[name]
            if va in singles:
                offset = singles[va]
            elif 0x00A8ED8C <= va < 0x00A8EDA4:
                # The dialog count follows Frame by eight bytes in the CD.
                offset = 0x1DAC04 + va - 0x00A8ED8C
            elif (0x00A8ED5C <= va < 0x00A8ED78 or 0x00A8ED80 <= va < 0x00A8ED88):
                offset = (cursor + alignment - 1) & -alignment
                cursor = offset + width
            elif va not in (0x00A8E958, 0x00A8EDD8) and not 0x008B41F8 <= va < 0x00A83C58:
                for start, end, base in runs:
                    if start <= va < va + width <= end:
                        offset = base + va - start
                        break
                else:
                    return raw
            if offset % alignment:
                return raw
            bindings[name] = (offset, width)
        if (cursor != 0x1DAC00 or bindings.get("?Frame@@3HA") != (0x1DABFC, 4)
                or bindings.get("?_dialog_count@@3HA") != (0x1DAC04, 4)):
            return raw
        # The CD leaves eight bytes after both HouseTypes and CreditDisplay.
        # Bullets uses part of the gap between SpecialDialog and ReadyToQuit.
        return reorder(raw, bindings, (0, size, size),
                       ((0x1CFBB8, 0x1CFBC0), (0x1CFD30, 0x1CFD38), (0x1DAC38, 0x1DAC44)))

    # The empty strings transfer to Airctype and Abstype after native BSS
    # ordering. Keep them in the interval after Teams until then.
    bindings = {}
    for va, width, name in entries:
        address = {0x00887734: 0x008B4100, 0x00889F64: 0x008B4104}.get(va, va)
        bindings[name] = address, 1 if name.endswith("@@3_NA") else width
    spans = ((0x8B4170, 0x8B4178), (0xA80240, 0xA802C8), (0xA83CB0, 0xA83CB8),
             (0xA83CD7, 0xA83CD9), (0xA83E28, 0xA83E30), (0xA8EB18, 0xA8EB20),
             (0xA8ED5E, 0xA8ED61), (0xA8ED62, 0xA8ED63), (0xA8ED65, 0xA8ED6B),
             (0xA8ED6C, 0xA8ED72), (0xA8ED88, 0xA8ED8C), (0xA8EDA4, 0xA8EDD8))
    return reorder(raw, bindings, (0x008B40C8, 0x00A8EDDD, size), spans)


def order_house_window(raw, rows):
    """Recover the House run from RAD_90 through the AI guard in a fixed-size block."""
    start, end = 0x00A8EF58, 0x00A8F040
    entries = [(va, size, name) for va, size, name, owner in rows if owner == "house.obj"]
    if (len(entries) != 23 or any(owner != "house.obj" and va < end and va + size > start
                                 for va, size, _, owner in rows)):
        return raw
    # DAT_0089C374 belongs much earlier in the CD. DAT_00A8F040 follows
    # the guard but lies past the compiled end when the two offset tables
    # and BuildChoice retain their existing spacing. Keep the two separate
    # globals in the leading slots, outside the contiguous retail run.
    prefix = {0x0089C374: ("?DAT_0089C374@@3PAVHouseClass@@A", 0),
              0x00A8F040: ("?DAT_00A8F040@@3HA", 8)}
    bindings = {}
    for va, width, name in entries:
        if va in prefix:
            expected, offset = prefix[va]
            if name != expected or width != 4:
                return raw
        elif start <= va < va + width <= end:
            offset = va - start + 16
        else:
            return raw
        if width <= 0 or offset % min(width & -width, 8):
            return raw
        bindings[name] = (offset, width)
    if (len(bindings) != len(entries) or bindings.get("_RAD_90") != (16, 8)
            or bindings.get("_LEVEL_LEPTON_H") != (240, 4)):
        return raw
    return reorder(raw, bindings, (0, 248, 248))


def order_cost_storage(raw, rows):
    """Keep both full-width Draw_Cost buffers and their geometry initializers separate."""
    start, end = 0x008A0868, 0x008A0924
    entries = [(va, width, name) for va, width, name, owner in rows if owner == "dropship.obj"]
    if (len(entries) != 16 or any(va < end and va + width > start and owner != "dropship.obj"
                                  for va, width, _, owner in rows)):
        return raw
    bindings = {name: (va - start, width) for va, width, name in entries}
    # The placement map ends both buffers at the first geometry store, but
    # Draw_Cost formats into two wchar_t[40] arrays. Keep all 80 bytes of each.
    suffix = "@?1??Draw_Cost@@YIXHHAAVSurface@@ABVPoint2D@@PBG_NAAVConvertClass@@PBVBlitter@@@Z@4PAGA"
    cost = "_?cost_text" + suffix
    maximum = "_?max_text" + suffix
    if (len(bindings) != len(entries) or bindings.get("_RAD_90") != (0, 8)
            or bindings.get(cost) != (8, 32) or bindings.get(maximum) != (88, 32)
            or bindings.get("_RECT_NONE") != (40, 16) or bindings.get("_CELL_SLOPE_ANGLE") != (80, 8)
            or bindings.get("_COORD_NONE") != (120, 16) or bindings.get("_PIXELS_PER_LEPTON") != (152, 8)
            or bindings.get("_CELL_CENTER_COORD") != (160, 12) or bindings.get("_LEVEL_LEPTON_H") != (184, 4)):
        return raw
    # After max_text, retain its adjacent COORD_NONE through PIXELS_PER_LEPTON
    # group, then the earlier displaced RECT_NONE group and the original tail.
    runs = ((0, 8, 0), (40, 88, 208), (120, 160, 168), (160, 188, 256))
    for name, (offset, width) in bindings.items():
        if name in (cost, maximum):
            bindings[name] = (offset, 80)
            continue
        for begin, limit, dest in runs:
            if begin <= offset < offset + width <= limit:
                if offset % min(width & -width, 8):
                    return raw
                bindings[name] = (dest + offset - begin, width)
                break
        else:
            return raw
    return reorder(raw, bindings, (0, 288, 288), ((284, 288),))


def order_dialog_tables(raw, rows):
    """Give both ninth dialog entries and the startup geometry independent storage."""
    start, end = 0x008B3F28, 0x008B40C8
    entries = [(va, width, name) for va, width, name, owner in rows if owner == "gdlgsupp.obj"]
    if (len(entries) != 17 or any(va < end and va + width > start and owner != "gdlgsupp.obj"
                                  for va, width, _, owner in rows)):
        return raw
    bindings = {name: (va - start, width) for va, width, name in entries}
    # The CD placements stop at 96 bytes, but the stores at 0x004E4FA0
    # and 0x004E44AE start a ninth 12-byte entry in each of these tables.
    names = "?DAT_008B3F30@@3PAUGDNameEntry@@A"
    colors = "?DAT_008B4038@@3PAUGDColorEntry@@A"
    if (len(bindings) != len(entries) or bindings.get("_RAD_90") != (0, 8)
            or bindings.get(names) != (8, 96) or bindings.get(colors) != (272, 96)
            or bindings.get("?DAT_008B3FC0@@3PAUGDLetterEntry@@A") != (152, 64)
            or bindings.get("_COORD_NONE") != (248, 16)
            or bindings.get("_RECT_NONE") != (104, 16) or bindings.get("_RAD_45") != (368, 8)
            or bindings.get("_PIXELS_PER_LEPTON") != (376, 8)
            or bindings.get("_LEVEL_LEPTON_H") != (408, 4)):
        return raw
    bindings[names] = (8, 108)
    bindings[colors] = (272, 108)
    # The three overlapping initializers fit together in CD order in the
    # aligned interval between the five-letter table and COORD_NONE.
    bindings["_RECT_NONE"] = (216, 16)
    bindings["_RAD_45"] = (232, 8)
    bindings["_PIXELS_PER_LEPTON"] = (240, 8)
    if any(not 0 <= offset < offset + width <= 412 or offset % min(width & -width, 8)
           for offset, width in bindings.values()):
        return raw
    # Retain the original section size, including final alignment.
    return reorder(raw, bindings, (0, 416, 416), ((412, 416),))


def alignment_gap(cursor, offset, maximum):
    # The largest allowed alignment that divides offset supplies the widest possible gap.
    alignment = min(maximum, (offset & -offset) or maximum)
    return (cursor + alignment - 1) & -alignment == offset


def worlddom_bindings(bindings):
    """Restore the complete WorldDom run through the last flag before WritePCX."""
    begin = 0x00B77EB0
    slots = sorted((address, size, name) for name, (address, size) in bindings.items())
    if (len(slots) != 32 or slots[0][0] != begin or slots[20][:2] != (0x00B77F48, 12)
            or slots[4] != (0x00B77EC8, 4, "_?eu@?1??WDT_Country_Name@@YIAAVWstring@@H@Z@4V2@A")
            or slots[5] != (0x00B77ED0, 16, "_RECT_NONE") or slots[9] != (0x00B77EF8, 8, "_RAD_60")
            or slots[8][:2] != (0x00B77EF0, 4) or slots[28][:2] != (0x00B77F88, 8)
            or slots[19] != (0x00B77F40, 8, "_PIXELS_PER_LEPTON")
            or slots[20][2] != "_CELL_CENTER_COORD" or slots[22][:2] != (0x00B77F58, 8)
            or slots[27] != (0x00B77F80, 4, "_BRIDGE_LEPTON_HEIGHT")
            or slots[-1][:2] != (0x00B77F98, 4)
            or bindings.get("?g_WDTUnusedPointer1@@3V?$WDTPointer@D@@A") != (0x00B77F54, 4)
            or bindings.get("?g_WDTUnusedPointer2@@3V?$WDTPointer@D@@A") != (0x00B77F60, 4)
            or [s[:2] for s in slots[24:27]] != [(0x00B77F68, 8), (0x00B77F70, 8), (0x00B77F78, 8)]
            or not dense([(a - begin, w) for a, w, _ in slots], 236, 8, exact_padding=True)):
        return bindings, None
    return bindings, (begin, 0x00B77F9C, 220)


def wsproto_bindings(bindings):
    """Restore the WSProto geometry run and retain its detached pointer."""
    name = "?PacketTransport@@3PAVWinsockInterfaceClass@@A"
    begin = 0x00B78020
    if (len(bindings) != 17 or bindings.get(name) != (0x00887628, 8)
            or bindings.get("_RAD_90") != (begin, 8)
            or bindings.get("_RECT_NONE") != (begin + 8, 16)
            or bindings.get("?DAT_00B780A0@@3HA") != (begin + 128, 4)):
        return bindings, None
    offsets = {n: (va - begin, size) for n, (va, size) in bindings.items() if n != name}
    if not dense(offsets.values(), 132, 8, exact_padding=True):
        return bindings, None
    # The eight-byte placement span includes alignment after a single
    # WinsockInterfaceClass pointer. Keep the four-byte x86 definition
    # in the alignment gap before WSPUDP until its early owner is restored.
    offsets[name] = 132, 4
    return offsets, (0, 136, 144)


# ATL emits these as independent selectany definitions. They share the
# .bss name with the ordinary globals but not the section or its extent.
ATL_BSS = {
    "?ATL_CREATE_OBJECT@CComApartment@ATL@@2IA": 4,
    "?m_libid@CComModule@ATL@@2U_GUID@@A": 16,
    "?_pModule@ATL@@3PAVCComModule@1@A": 4,
}


def folded_bss_label(raw, obj, section):
    """Accept one external definition at the start of a zero-fill COMDAT."""
    flags = SCN_LNK_COMDAT | UNINITIALIZED_DATA
    if section.flags & flags != flags or section.relocs:
        return None
    header = 20 + 40 * (section.number - 1)
    if struct.unpack_from("<I", raw, header + 20)[0]:
        return None
    labels = [sym for sym in obj.symbols if sym.section == section.number and sym.name != ".bss"]
    if len(labels) != 1 or (labels[0].value, labels[0].type, labels[0].storage) != (0, 0, STORAGE_EXTERNAL):
        return None
    table, = struct.unpack_from("<I", raw, 8)
    definitions = [i for i, name, value, sec, storage, aux in read_symbols(raw)
                   if name == ".bss" and value == 0 and sec == section.number
                   and storage == CLASS_STATIC and aux == 1]
    if len(definitions) != 1 or raw[table + 18 * (definitions[0] + 1) + 14] != COMDAT_ANY:
        return None
    return labels[0].name


def empty_string_comdat(raw, obj, section):
    """Identify a folded empty string outside the ordinary BSS block."""
    return EMPTY_STRINGS.get(folded_bss_label(raw, obj, section)) == section.data


def independent_bss(raw, obj, sections):
    """Accept folded empty strings, the ATL triplet, or both complete sets."""
    labels = {folded_bss_label(raw, obj, s): len(s.data) for s in sections}
    if len(labels) != len(sections):
        return {}
    literals = {name: len(data) for name, data in EMPTY_STRINGS.items()}
    if labels == ATL_BSS or labels == {**ATL_BSS, **literals} or labels.items() <= literals.items():
        return labels
    return {}


# Restore the relative positions without shifting later objects. A complete
# extent can replace an in-place layout once the next boundary is verified.
IN_PLACE = {
    "coord.obj": (0x0089F680, 0x0089F75C, 224),
    "modemhst.obj": (0x00ABF090, 0x00ABF110, 136),
    "msglist.obj": (0x00ABFC10, 0x00ABFC8C, 128),
    "phoneed.obj": (0x00AC4AB0, 0x00AC4B2C, 128),
    "radar.obj": (0x00B048A0, 0x00B04A3C, 420),
    "vein.obj": (0x00B1D250, 0x00B1D2F4, 172),
    "vqa.obj": (0x00B45B10, 0x00B45BA5, 153),
}


# The seven CD contributions have identical geometry constants, including
# twelve bytes for CELL_CENTER_COORD directly before BRIDGE_LEPTON_HEIGHT.
GEOMETRY_BLOCKS = {
    "cargo.obj": 0x0089E180, "carry.obj": 0x0089E200, "ccini.obj": 0x0089E290,
    "cctooltip.obj": 0x0089E310,
    "delay.obj": 0x008A00B8, "drive.obj": 0x008A0758, "droppod.obj": 0x008A07E8,
}


def order_geometry_block(raw, entries, begin):
    """Join the verified CD runs without changing the 128-byte contribution."""
    obj = CoffObject(raw)
    blocks = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(blocks) != 1 or len(blocks[0].data) != 128 or section_alignment(raw, blocks[0].number) != 8:
        return raw
    positions = {normal_name(s.name): s.value for s in obj.symbols
                 if s.section == blocks[0].number and s.name != ".bss"}
    slots = sorted(entries)
    widths = [8, 16, 8, 8, 8, 8, 16, 8, 8, 8, 12, 4, 8, 4]
    if [w for _, w, _ in slots] != widths or len(positions) != len(slots):
        return raw
    cursor = begin
    for address, width, _ in slots:
        if address != cursor:
            return raw
        cursor += width

    offsets = [positions.get(name) for _, _, name in slots]
    grouped = [16, 24, 40, 88, 8, 112, 48, 64, 0, 72, 96, 120, 80, 124]
    original = [16, 32, 48, 88, 8, 112, 72, 24, 0, 56, 96, 120, 64, 124]
    if begin in (GEOMETRY_BLOCKS["cargo.obj"], GEOMETRY_BLOCKS["carry.obj"],
                 GEOMETRY_BLOCKS["ccini.obj"], GEOMETRY_BLOCKS["cctooltip.obj"]):
        if offsets not in (grouped, original):
            return raw
        # Keep RAD_45 at zero and restore the CD order around it. The
        # four bytes after LEVEL_LEPTON_H align the wrapped RAD_90.
        runs = [(8, 14, 0), (0, 8, 48)]
    elif offsets == grouped:
        # Retain CELL_LEPTON_DIAG at +88. Put the COORD_NONE through
        # LEVEL_LEPTON_H run first and keep RAD_90, RECT_NONE and CELL_NONE together.
        runs = [(6, 14, 0), (4, 6, 72), (3, 4, 88), (0, 3, 96)]
    elif offsets == original:
        # RAD_90 and COORD_NONE agree on the same displacement. Wrap
        # LEPTONS_PER_PIXEL and LEVEL_LEPTON_H into the first aligned slots.
        runs = [(12, 14, 0), (0, 12, 16)]
    else:
        return raw
    bindings = {}
    for first, end, start in runs:
        for address, width, name in slots[first:end]:
            bindings[name] = start + address - slots[first][0], width
    return reorder(raw, bindings, (0, 128, 128))


def order_slope_block(raw, entries, begin):
    """Keep EnlistedMember and Environment's slope and height at their compiled offsets."""
    size = 144 if begin == 0x008A3788 else 200
    bindings = {name: (va, width) for va, width, name in entries}
    if (len(bindings) != len(entries) or bindings.get("_RAD_90") != (begin, 8)
            or bindings.get("_CELL_SLOPE_ANGLE") != (begin + size - 80, 8)
            or bindings.get("_COORD_NONE") != (begin + size - 72, 16)
            or bindings.get("_LEVEL_LEPTON_H") != (begin + size - 8, 4)):
        return raw
    obj = CoffObject(raw)
    blocks = [s for s in obj.sections if s.name == ".bss" and s.data]
    if len(blocks) != 1 or len(blocks[0].data) != size or blocks[0].flags != 0xC0400080:
        return raw
    offsets = {normal_name(s.name): s.value for s in obj.symbols if s.section == blocks[0].number}
    if offsets.get("_CELL_SLOPE_ANGLE") != size - 16 or offsets.get("_LEVEL_LEPTON_H") != size - 4:
        return raw
    # The 64-byte COORD_NONE through LEPTONS_PER_PIXEL interval fits
    # immediately before the RAD_90 through CELL_SLOPE_ANGLE interval.
    targets = {}
    for name, (address, width) in bindings.items():
        offset = address - begin + 64
        if name == "_LEVEL_LEPTON_H":
            offset = size - 4
        elif offset >= size - 8:
            offset -= size - 8
        if width <= 0 or offset % min(width & -width, 8):
            return raw
        targets[name] = offset, width
    return reorder(raw, targets, (0, size, size))


def order_surface_colors(raw, entries):
    """Restore the adjacent clipper, channel shifts, brightness masks and two flags."""
    obj = CoffObject(raw)
    blocks = [s for s in obj.sections if s.name == ".bss" and s.data]
    if len(blocks) != 1 or len(blocks[0].data) != 1267 or section_alignment(raw, blocks[0].number) != 8:
        return raw
    positions = {normal_name(s.name): s.value for s in obj.symbols
                 if s.section == blocks[0].number and s.name != ".bss"}
    slots = {va: (positions.get(name), size) for va, size, name in entries}
    if len(slots) != 36 or len(entries) != 36 or len(positions) != 36:
        return raw

    # The two layouts share the gradient table, center coordinate and tail.
    # Check the original split of the color run before moving any definition.
    start = 0x008A0DC8
    expected = [(1232, 4), (1224, 4)] + [(i, 4) for i in range(1236, 1260, 4)]
    expected += [(1260, 2), (1262, 2), (1264, 2), (1116, 1), (1172, 1)]
    end = start + 40
    if ([slots[a] for a in sorted(slots) if start <= a < end] != expected
            or slots.get(0x008A0980) != (88, 1028) or slots.get(0x008A0DB0) != (1184, 12)
            or slots.get(0x008A0DBC) != (1228, 4) or slots.get(0x008A0DC0) != (1136, 8)
            or slots.get(0x008A0DF1) != (1266, 1)):
        return raw
    targets = {0x008A0DBC: 1196}  # BRIDGE_LEPTON_HEIGHT follows CELL_CENTER_COORD.
    if slots.get(0x008A009C) == (16, 4):
        # Exchange the four opening groups for the complete 40-byte run.
        # Keep the palette, RAD_90, RECT_NONE and RAD_60 in CD order at the tail.
        if (slots.get(0x008A0970) != (8, 8) or slots.get(0x008A0928) != (24, 8)
                or slots.get(0x008A0930) != (32, 16)):
            return raw
        targets.update({0x008A009C: 1224, 0x008A0928: 1232, 0x008A0930: 1240, 0x008A0970: 1256})
        # Keep CELL_LEPTON_DIAG at 1160 and CELL_NONE..CELL_SLOPE_ANGLE as one 64-byte run, with
        # PixelFormat at its CD offset; the four displaced geometry constants fill the old pair.
        if (slots.get(0x008A0940) == (48, 8) and slots.get(0x008A0948) == (56, 32)
                and slots.get(0x008A0968) == (1160, 8) and slots.get(0x008A0978) == (1200, 8)
                and slots.get(0x008A0D88) == (1144, 16) and slots.get(0x008A0D98) == (1120, 8)
                and slots.get(0x008A0DA8) == (1128, 8) and slots.get(0x00B1D13C) == (1168, 4)
                and slots.get(0x008A0DF4) == (1208, 4) and slots.get(0x008A0DFC) == (1176, 4)):
            targets.update({0x008A0940: 1120, 0x008A0948: 1128, 0x008A0970: 1168, 0x008A0978: 1176,
                            0x008A0D88: 48, 0x008A0D98: 64, 0x008A0DA8: 72, 0x008A0DC0: 80,
                            0x008A0DF4: 1200, 0x008A0DFC: 1208, 0x00B1D13C: 1256})
        first, cursor = start, 8
    elif slots.get(0x008A009C) == (1128, 4):
        # Keep LEVEL_LEPTON_H at +1232. The last eight bytes of masks and
        # flags fit immediately before it, leaving room for all six shifts.
        first, cursor = 0x008A0DE8, 1224
    else:
        return raw
    address = start
    for _, width in expected:
        if slots.get(address, (None, 0))[1] != width:
            return raw
        targets[address] = cursor + (address - first) % 40
        address += width
    bindings = {name: (targets.get(va, positions.get(name)), width) for va, width, name in entries}
    if set(bindings) != set(positions):
        return raw
    return reorder(raw, bindings, (0, 1267, 1267))


def block_start(bindings, reserved):
    """Include any audited unnamed prefix in both the CD and COFF range checks."""
    first = min(address for address, _ in bindings.values())
    if reserved:
        first = min(first, min(start for start, _ in reserved))
    return first


def reorder(raw, bindings, extent=None, reserved=(), *, keep_size=False, initializers=None):
    """Move verified BSS definitions, resizing only when all extent evidence agrees."""
    machine, _, _, _, _, optional = struct.unpack_from("<HHIIIH", raw)
    if machine != I386 or optional:
        return raw
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data
                and (not reserved or not s.flags & SCN_LNK_COMDAT)]
    separate = len(sections) > 1 and extent is not None and not reserved
    if separate:
        folded = [s for s in sections if s.flags & SCN_LNK_COMDAT]
        if not independent_bss(raw, obj, folded):
            return raw
        sections = [s for s in sections if not s.flags & SCN_LNK_COMDAT]
    if len(sections) != 1 or any(s.flags & SCN_LNK_NRELOC_OVFL for s in obj.sections):
        return raw
    section, = sections
    header = 20 + 40 * (section.number - 1)
    size, raw_ptr = struct.unpack_from("<II", raw, header + 16)
    if (not section.flags & UNINITIALIZED_DATA or section.flags & SCN_LNK_COMDAT
            or raw_ptr or section.relocs):
        return raw
    definitions = [s for s in obj.symbols if s.section == section.number and s.name != ".bss"]
    names = {normal_name(s.name): s for s in definitions}
    if (len(names) != len(definitions) or names.keys() != bindings.keys()
            or any(s.storage not in (CLASS_STATIC, STORAGE_EXTERNAL) or s.type != 0 for s in definitions)):
        return raw
    section_symbols = [i for i, name, value, sec, storage, aux in read_symbols(raw)
                       if sec == section.number and name == ".bss" and value == 0
                       and storage == CLASS_STATIC and aux == 1]
    if len(section_symbols) != 1:
        return raw
    section_symbol, = section_symbols
    if any(r.symbol == section_symbol for s in obj.sections for r in s.relocs):
        return raw

    origin = block_start(bindings, reserved)
    alignment = section_alignment(raw, section.number)
    end = extent[1] if extent is not None and reserved else max(
        address + width for address, width in bindings.values())
    target_size = end - origin
    resizing = target_size != size
    check_padding = resizing or keep_size
    needs_extent = check_padding or reserved or separate or end % alignment
    if origin % alignment or (needs_extent and extent != (origin, end, size)):
        return raw
    widths = {}
    if initializers is not None:
        key, retail = initializers
        widths = startup_widths(raw, key, bindings, retail)
    before = [(names[name].value, widths.get(name, width)) for name, (_, width) in bindings.items()]
    after = [(address - origin, width) for address, width in bindings.values()]
    # Audited unnamed spans occupy space in the retail block but supply no
    # symbol. Leave the compiled variable widths and all relocation indices intact.
    after.extend((start - origin, end - start) for start, end in reserved)
    if (not dense(before, size, alignment, exact_padding=check_padding)
            or not dense(after, target_size, alignment, exact_padding=check_padding)):
        return raw
    if before == after and not resizing:
        return raw

    table, = struct.unpack_from("<I", raw, 8)
    result = bytearray(raw)
    if resizing:
        auxiliary = table + 18 * (section_symbol + 1)
        if struct.unpack_from("<IHH", raw, auxiliary) != (size, 0, 0):
            return raw
        if keep_size:
            if not 0 < size - target_size <= alignment:
                return raw
        else:
            struct.pack_into("<I", result, header + 16, target_size)
            struct.pack_into("<I", result, auxiliary, target_size)
    for name, (address, _) in bindings.items():
        struct.pack_into("<I", result, table + 18 * names[name].index + 8, address - origin)
    return bytes(result)


def order_globals_tail(raw, entries):
    """Order Globals from the last colour through the frame and dialog flags."""
    obj = CoffObject(raw)
    blocks = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(blocks) != 1 or len(blocks[0].data) != 0x1DAC4A:
        return raw
    offsets = {normal_name(s.name): s.value for s in obj.symbols
               if s.section == blocks[0].number and s.name != ".bss"}
    locations = {name: (va, width) for va, width, name in entries}
    # The empty arrays occupy four bytes (including alignment) and one
    # byte here. native_empty_strings binds them to the earlier CD storage.
    anchors = {
        "?DAT_00A83EC8@@3VRGBClass@@A": (0x1D71B0, 0x00A83EC8, 4),
        "?DAT_00887734@@3PAGA": (0x1DAC28, 0x00887734, 4),
        "?DAT_00889F64@@3PADA": (0x1DAC2C, 0x00889F64, 1),
        "?ReadyToQuit@@3HA": (0x1DAC44, 0x00A8EDD8, 4),
    }
    if (len(locations) != len(entries) or offsets.keys() != locations.keys()
            or any(offsets.get(name) != start or locations.get(name) != (va, width)
                   for name, (start, va, width) in anchors.items())
            or not dense([(offsets[n], w) for _, w, n in entries], 0x1DAC4A, 8, exact_padding=True)):
        return raw
    # DAT_00A8ED64 is a bool in a four-byte slot. Pack it with the seven
    # other flags between LEVEL_LEPTON_H and NewINIFormat.
    bindings = {}
    cursor = 0x1D71B0
    previous = 0
    for va, width, name in sorted(entries):
        if va < previous:
            return raw
        previous = va + width
        offset = offsets[name]
        if offset >= 0x1D71B0 and offset not in (0x1DAC28, 0x1DAC2C):
            if not (va == 0x00A83EC8 or 0x00A8B1DC <= va < 0x00A8EDE0):
                return raw
            if name.endswith("@@3_NA"):
                width = 1
            alignment = min(8, width & -width)
            if va % alignment:
                return raw
            if va == 0x00A8EDD8:
                if cursor != 0x1DAC18:
                    return raw
                cursor = offsets[name]
            offset = (cursor + alignment - 1) & -alignment
            cursor = offset + width
        bindings[name] = (offset, width)
    if (bindings.get("?Session@@3VSessionClass@@A") != (0x1D7210, 12508)
            or bindings.get("?Frame@@3HA") != (0x1DABFC, 4)
            or bindings.get("?DAT_00A8EDDC@@3_NA") != (0x1DAC48, 1)):
        return raw
    # Only part of the CD's 52-byte gap after SpecialDialog fits. Keep
    # ReadyToQuit and the two arrays at their compiled offsets.
    return reorder(raw, bindings, (0, 0x1DAC4A, 0x1DAC4A),
                   ((0x1DAC18, 0x1DAC28), (0x1DAC2D, 0x1DAC44)))


def order_window_storage(raw, bindings):
    """Recover the WinStub runs around the two fixed IME buffers."""
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data]
    if len(sections) != 1 or len(sections[0].data) != 1220 or section_alignment(raw, sections[0].number) != 8:
        return raw
    positions = {normal_name(s.name): s.value for s in obj.symbols if s.section == sections[0].number}
    # Each wchar_t[257] occupies a 516-byte slot including alignment.
    result = "?IMEResultString@@3PAGA"
    composing = "?IMECompositionString@OwnerDraw@@3PAGA"
    if (len(bindings) != 30 or positions.get(result) != 164 or positions.get(composing) != 688
            or bindings.get(result) != (0x00B730EC, 516) or bindings.get(composing) != (0x00B73318, 516)
            or bindings.get("_CELL_SLOPE_ANGLE") != (0x00B730E0, 8)
            or bindings.get("?IMECompositionStringLength@OwnerDraw@@3HA") != (0x00B73564, 4)
            or bindings.get("?IMEResult@@3HA") != (0x00B73570, 4)):
        return raw

    # The geometry and window globals stay in the open prefix. MainThread precedes the result
    # buffer, and the length, cursor, flag and result follow the composition buffer.
    runs = ((0x00B732F8, 0x00B73318, 0),
            (0x00B73520, 0x00B73564, 32),
            (0x00B730B0, 0x00B732F4, 104),
            (0x00B73318, 0x00B7351C, 688),
            (0x00B73564, 0x00B73574, 1204))
    targets = {}
    for name, (address, width) in bindings.items():
        for start, end, offset in runs:
            if start <= address < address + width <= end:
                targets[name] = offset + address - start, width
                break
        else:
            return raw
    return reorder(raw, targets, (0, 1220, 1220))


def reorder_player_storage(raw, rows):
    """Restore the player state and timer list within their verified BSS window."""
    begin, end = PLAYER_WINDOW
    expected = {(address, size, name, "globals.obj") for name, (address, size, _) in PLAYER_STORAGE.items()}
    if ({row for row in rows if row[0] < end and begin < row[0] + row[1]} != expected
            or (end, 24, PLAYER_NEXT, "globals.obj") not in rows):
        return raw

    machine, _, _, table, _, optional = struct.unpack_from("<HHIIIH", raw)
    if machine != I386 or optional:
        return raw
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(sections) != 1 or any(s.flags & SCN_LNK_NRELOC_OVFL for s in obj.sections):
        return raw
    section, = sections
    raw_pointer, = struct.unpack_from("<I", raw, 20 + 40 * (section.number - 1) + 20)
    if raw_pointer or section.relocs or not section.flags & UNINITIALIZED_DATA:
        return raw
    symbols = list(read_symbols(raw))
    section_definitions = [i for i, name, offset, sec, storage, aux in symbols
                           if (name, offset, sec, storage, aux) == (".bss", 0, section.number, CLASS_STATIC, 1)]
    if len(section_definitions) != 1:
        return raw
    definition, = section_definitions
    if any(rel.symbol == definition for sec in obj.sections for rel in sec.relocs):
        return raw

    following = [s for s in obj.symbols if s.name == PLAYER_NEXT and s.section == section.number]
    if len(following) != 1:
        return raw
    boundary, = following
    start = boundary.value - (end - begin)
    alignment = section_alignment(raw, section.number)
    if start < 0 or start % alignment or begin % alignment or boundary.value + 24 > len(section.data):
        return raw
    window = [s for s in obj.symbols if s.section == section.number and s.name != ".bss"
              and (start <= s.value < boundary.value or s.name in PLAYER_STORAGE)]
    if (len(window) != len(PLAYER_STORAGE)
            or {(s.name, s.value - start) for s in window}
            != {(name, offset) for name, (_, _, offset) in PLAYER_STORAGE.items()}
            or any(s.storage != STORAGE_EXTERNAL or s.type for s in (*window, boundary))):
        return raw
    indices = {s.index for s in (*window, boundary)}
    if any(aux for i, _, _, _, _, aux in symbols if i in indices):
        return raw
    result = bytearray(raw)
    for symbol in window:
        address, _, _ = PLAYER_STORAGE[symbol.name]
        struct.pack_into("<I", result, table + 18 * symbol.index + 8, start + address - begin)
    return bytes(result)



def compact_abstract(raw, rows):
    """Keep the leading RAD_90 and the CD runs inside the shared aligned footprint."""
    anchors = {name: (va, width) for _, va, width, name, kind, owner in rows
               if owner == "abstract.obj" and kind == "bss"}
    if (len(anchors) != 15 or anchors.get("_RAD_90") != (0x00887648, 8)
            or anchors.get("_RECT_NONE") != (0x00887630, 16)
            or anchors.get("_RECT_NONE_2") != (0x00887650, 16)
            or anchors.get("_CELL_NONE") != (0x00887660, 8)
            or anchors.get("_COORD_NONE") != (0x00887680, 16)
            or anchors.get("_CELL_DIAG_SLOPE_ANGLE") != (0x00887690, 8)
            or anchors.get("_LEVEL_LEPTON_H") != (0x008876C0, 4)):
        return raw
    # Cell and Coord each occupy four bytes less than their CD slots.
    # Keep the rectangle and CELL_LEPTON_DIAG at their section offsets.
    targets = {"_RAD_90": (0, 8), "_CELL_NONE": (76, 4), "_RECT_NONE": (24, 16),
               "_RECT_NONE_2": (104, 16), "_COORD_NONE": (120, 12)}
    for name, (va, width) in anchors.items():
        if name in targets:
            continue
        if 0x00887690 <= va < va + width <= 0x008876A0:
            pos = 8 + va - 0x00887690
        elif 0x008876A0 <= va < va + width <= 0x008876C4:
            pos = 40 + va - 0x008876A0
        elif 0x00887668 <= va < va + width <= 0x00887680:
            pos = 80 + va - 0x00887668
        else:
            return raw
        if pos % min(width & -width, 8):
            return raw
        targets[name] = pos, width
    if sum(size for _, size in targets.values()) != 132:
        return raw
    return reorder(raw, targets, (0, 132, 144))


def order_depth_storage(objects, out, placement, retail):
    """Both ZGradients and DepthBuffer end at the first Abstract contribution."""
    paths = {name: [p for p in objects if p.name == name] for name in ("_zbuffer.obj", "abstract.obj")}
    if not all(len(group) == 1 for group in paths.values()):
        return objects
    depth, = paths["_zbuffer.obj"]
    abstract, = paths["abstract.obj"]
    symbols = placement["symbols"]
    initialized = "?ZGradients@@3PAUZGradStruct@@A"
    pointer = "?DepthBuffer@@3PAVZBuffer@@A"
    rows = {(va, size, name, kind, owner) for _, va, size, name, kind, owner in symbols
            if 0x00817710 <= va < 0x00817771 or 0x00887644 <= va < 0x00887649}
    if rows != {(0x00817710, 96, initialized, "global", depth.name),
                (0x00817770, 28, "??_R0?AUIRTTITypeInfo@@@8", "rtti", abstract.name),
                (0x00887644, 4, pointer, "bss", depth.name),
                (0x00887648, 8, "_RAD_90", "bss", abstract.name)}:
        return objects

    raw = depth.read_bytes()
    obj = CoffObject(raw)
    live = [s for s in obj.sections if s.data and not s.name.startswith((".debug$", ".drectve"))]
    if (sorted(s.name for s in live) != [".bss", ".data"]
            or any(s.is_code or s.relocs or s.flags & SCN_LNK_COMDAT for s in live)):
        return objects
    bss, data = sorted(live, key=lambda sec: sec.name)
    labels = [(s.name, s.value, s.section, s.storage) for s in obj.symbols
              if s.section in (bss.number, data.number) and s.name not in (".bss", ".data")]
    if (not bss.flags & UNINITIALIZED_DATA or data.flags & UNINITIALIZED_DATA
            or len(bss.data) != 4 or section_alignment(raw, bss.number) != 4
            or data.data != retail.fill(0x00817710, 96)
            or sorted(labels) != [(pointer, 0, bss.number, STORAGE_EXTERNAL),
                                  (initialized, 0, data.number, STORAGE_EXTERNAL)]):
        return objects
    original = abstract.read_bytes()
    # The separate _xmouse contribution carries its own RECT_NONE.
    # The depth pointer follows the cursor and immediately precedes Abstract.
    if {(va, size, name, owner) for _, va, size, name, kind, owner in symbols
            if kind == "bss" and va < 0x00887648 and va + size > 0x00887630} == {
            (0x00887630, 16, "_RECT_NONE", "_xmouse.obj"),
            (0x00887640, 4, "?MouseCursor@@3PAVMouse@@A", "_xmouse.obj"),
            (0x00887644, 4, pointer, depth.name)}:
        result = [p for p in objects if p != depth]
        result.insert(result.index(abstract), depth)
        return result
    ordered = compact_abstract(original, symbols)
    if ordered == original:
        return objects
    target = out / "depth-bss" / abstract.name
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(ordered)
    result = [p for p in objects if p != depth]
    index = result.index(abstract)
    result[index:index + 1] = [depth, target]
    return result


def order_data_only(objects, rows):
    """Place a standalone BSS definition immediately before its verified neighbour."""
    by_owner = defaultdict(list)
    for row in rows:
        by_owner[row[3]].append(row)
    owners = defaultdict(list)
    for path in objects:
        owners[path.name].append(path)

    proposed = defaultdict(list)
    for path in objects:
        entries = by_owner[path.name]
        if len(entries) != 1 or len(owners[path.name]) != 1:
            continue
        start, size, name, _ = entries[0]
        raw = path.read_bytes()
        obj = CoffObject(raw)
        live = [sec for sec in obj.sections
                if sec.data and not sec.name.startswith((".debug$", ".drectve"))]
        if len(live) != 1:
            continue
        block, = live
        if (block.name != ".bss" or len(block.data) != size or block.relocs
                or not block.flags & UNINITIALIZED_DATA or block.flags & SCN_LNK_COMDAT
                or start % section_alignment(raw, block.number)):
            continue
        symbols = [sym for sym in obj.symbols if sym.section == block.number and sym.name != ".bss"]
        if (len(symbols) != 1 or normal_name(symbols[0].name) != name
                or symbols[0].value != 0 or symbols[0].storage != STORAGE_EXTERNAL):
            continue
        end = start + size
        others = [row for row in rows if row[3] != path.name]
        if any(va < end and va + width > start for va, width, _, _ in others):
            continue
        next_start = min((va for va, _, _, _ in others if va >= end), default=None)
        next_rows = [(symbol, owner) for va, _, symbol, owner in others if va == next_start]
        if len(next_rows) != 1:
            continue
        symbol, owner = next_rows[0]
        if len(owners[owner]) != 1:
            continue
        neighbour, = owners[owner]
        neighbour_raw = neighbour.read_bytes()
        target = CoffObject(neighbour_raw)
        bss = [sec for sec in target.sections if sec.name == ".bss" and sec.data
               and sec.flags & UNINITIALIZED_DATA and not sec.flags & SCN_LNK_COMDAT]
        if len(bss) != 1:
            continue
        section, = bss
        alignment = section_alignment(neighbour_raw, section.number)
        if (next_start == ((end + alignment - 1) & -alignment)
                and any(sym.section == section.number and sym.value == 0 and normal_name(sym.name) == symbol
                        for sym in target.symbols)):
            proposed[neighbour].append(path)

    moved = {neighbour: paths[0] for neighbour, paths in proposed.items() if len(paths) == 1}
    if moved.keys() & set(moved.values()):
        return objects  # Do not reorder ambiguous chains of standalone contributions.
    result = []
    moved_paths = set(moved.values())
    for path in objects:
        if path in moved:
            result.append(moved[path])
        if path not in moved_paths:
            result.append(path)
    return result

# In VC6's _rules.obj these two runs are densely packed in ordinary BSS.
# Each tuple gives the compiled order and the width of each verified slot.
RULES_WINDOWS = (
    (144, (("_LEPTONS_PER_PIXEL", 8), ("_COORD_NONE", 16), ("_CELL_LEPTON_DIAG", 8),
           ("?AIINI@@3VCCINIClass@@A", 88))),
    (440, (("?RA2MDINI@@3VCCINIClass@@A", 88), ("_CELL_CENTER_COORD", 12),
           ("?Rule@@3PAVRulesClass@@A", 4), ("_CELL_SLOPE_ANGLE", 8),
           ("_BRIDGE_LEPTON_HEIGHT", 4), ("_LEVEL_LEPTON_H", 4))),
)


def order_rules_windows(raw, bindings):
    """Apply retail order within two closed runs while retaining the compiled BSS extent."""
    obj = CoffObject(raw)
    sections = [sec for sec in obj.sections if sec.name == ".bss" and sec.data]
    if len(sections) != 1 or len(sections[0].data) != 560:
        return raw
    offsets = {normal_name(sym.name): sym.value for sym in obj.symbols
               if sym.section == sections[0].number and sym.name != ".bss"}
    if offsets.keys() != bindings.keys():
        return raw
    targets = {name: (offset, bindings[name][1]) for name, offset in offsets.items()}
    for start, members in RULES_WINDOWS:
        end = start
        for name, width in members:
            if offsets.get(name) != end or bindings[name][1] != width:
                return raw
            end += width
        cursor = start
        for name, width in sorted(members, key=lambda member: bindings[member[0]][0]):
            if cursor % min(width & -width, 8):
                return raw
            targets[name] = cursor, width
            cursor += width
    # Pack the three CCINIClass objects in CD order between the diagonal
    # and the slope angle. Keep AIINI and ArtINI adjacent as at 887128/887180.
    ai = "?AIINI@@3VCCINIClass@@A"
    art = "?ArtINI@@3VCCINIClass@@A"
    ini = "?DAT_00887058@@3VCCINIClass@@A"
    if (bindings.get(ini) == (0x00887058, 88)
            and bindings.get(ai) == (0x00887128, 88)
            and bindings.get(art) == (0x00887180, 88)
            and bindings.get("_COORD_NONE") == (0x00887118, 16)
            and bindings.get("_LEPTONS_PER_PIXEL") == (0x00887268, 8)
            and targets.get("_COORD_NONE") == (152, 16)
            and targets.get(ai) == (168, 88)
            and targets.get("_LEPTONS_PER_PIXEL") == (256, 8)
            and targets.get(ini) == (264, 88)
            and targets.get(art) == (352, 88)):
        targets[ini] = (152, 88)
        targets[ai] = (240, 88)
        targets[art] = (328, 88)
        targets["_COORD_NONE"] = (416, 16)
        targets["_LEPTONS_PER_PIXEL"] = (432, 8)
    # reorder validates the complete symbol inventory, section relocations,
    # alignment and non-overlap before changing any COFF symbol value.
    return reorder(raw, targets)


# The level height, Keyboard and Logic start eight bytes apart in both games
# (YR 87F768/70/78 and RA2 832460/68/70). The latter excludes 16 alignment.
KEYBOARD = "?Keyboard@@3PAUKeyboardClass@@A"
KEYBOARD_SPAN = ("_keyboar.obj", "_rtti.obj", "_rules.obj", "_warhead.obj", "_weapon.obj")


def order_keyboard_block(raw, owner, entries):
    """Reorder only the verified shapes between Keyboard and WinFix."""
    from coffgen import set_alignment

    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data]
    if len(sections) != 1:
        return raw
    section, = sections
    size = len(section.data)
    offsets = {normal_name(s.name): s.value for s in obj.symbols
               if s.section == section.number and s.name != ".bss"}
    bindings = {name: (va, width) for va, width, name in entries}
    if offsets.keys() != bindings.keys() or len(entries) != len(bindings):
        return raw
    if owner == "_keyboar.obj":
        if (offsets == {KEYBOARD: 0} and bindings == {KEYBOARD: (0x0087F770, 4)}
                and size == 4 and section.flags == 0xC0300080 and not section.relocs
                and not struct.unpack_from("<I", raw, 40 + 40 * (section.number - 1))[0]):
            return set_alignment(raw, section.number, 8)
        return raw
    if section.flags != 0xC0400080:
        return raw
    if owner in ("_warhead.obj", "_weapon.obj"):
        if owner == "_warhead.obj":
            if size != 136 or len(entries) != 14:
                return raw
            return reorder(raw, bindings, (0x00887480, 0x00887504, size))
        # Interim packing. As in Warhead, place the height immediately after
        # the 12-byte center Coord. Weapons retains its existing aligned slot.
        start = 0x00887508
        if (size != 140 or len(entries) != 14
                or any(offsets[n] != va - start for n, (va, _) in bindings.items())
                or bindings.get("_CELL_CENTER_COORD") != (start + 80, 16)
                or bindings.get("_BRIDGE_LEPTON_HEIGHT") != (start + 120, 4)
                or bindings.get("_LEPTONS_PER_PIXEL") != (start + 128, 8)
                or bindings.get("_LEVEL_LEPTON_H") != (start + 136, 4)):
            return raw
        bindings.update(_CELL_CENTER_COORD=(start + 80, 12), _BRIDGE_LEPTON_HEIGHT=(start + 92, 4),
                        _LEPTONS_PER_PIXEL=(start + 120, 8), _LEVEL_LEPTON_H=(start + 128, 4))
        return reorder(raw, bindings, (start, start + 132, size))

    if offsets.get("_RAD_60") != 8 or offsets.get("_RAD_90") != 16:
        return raw
    if owner == "_rtti.obj":
        # Preserve the four aligned slots from the two smaller runs. The level
        # height fits before RAD_90 through LEPTONS_PER_PIXEL at offset 8.
        if (size != 128 or len(entries) != 14 or offsets.get("_COORD_NONE") != 72
                or bindings.get("_RAD_90") != (0x00886FC0, 8)
                or bindings.get("_CELL_CENTER_COORD") != (0x00887020, 12)
                or bindings.get("_BRIDGE_LEPTON_HEIGHT") != (0x0088702C, 4)
                or bindings.get("_LEPTONS_PER_PIXEL") != (0x00887030, 8)
                or bindings.get("_LEVEL_LEPTON_H") != (0x00887038, 4)):
            return raw
        targets = {name: (address - 0x00886FC0 + 8, width)
                   for name, (address, width) in bindings.items()}
        targets["_LEVEL_LEPTON_H"] = (0, 4)
        return reorder(raw, targets)
    if owner == "_rules.obj" and size == 560 and offsets.get("_CELL_LEPTON_DIAG") == 144:
        # Rule and the diagonal sit 400 bytes apart in both layouts: keep offsets 536 and 136 and
        # restore the whole RAD_90..PIXELS_PER_LEPTON run, all four INI objects included.
        start, split = 0x00887040, 0x008871F8
        if (len(entries) != 20 or offsets.get("?Rule@@3PAVRulesClass@@A") != 536
                or bindings.get("_RAD_90") != (start, 8)
                or bindings.get("_CELL_LEPTON_DIAG") != (start + 16, 8)
                or bindings.get("?Rule@@3PAVRulesClass@@A") != (0x008871E0, 4)
                or bindings.get("_CELL_CENTER_COORD") != (split, 12)
                or bindings.get("_LEVEL_LEPTON_H") != (0x00887270, 4)):
            return raw
        # The remaining five definitions occupy the first 120 bytes. Pair
        # the two heights before the aligned LEPTONS_PER_PIXEL.
        targets = {}
        for name, (address, width) in bindings.items():
            offset = address - start + 120 if address < split else address - split
            if name == "_LEVEL_LEPTON_H":
                offset = 108
            if width <= 0 or offset % min(width & -width, 8):
                return raw
            targets[name] = offset, width
        return reorder(raw, targets)
    return raw


# (Incoming offset, CD address, placement width) in recovered order.
# The shorter NullMgr and ObjectType runs make room for the dialog records.
DIALOG_BLOCKS = {
    "nullmgr.obj": (
        (8, 0xAC1270, 8), (16, 0xAC1278, 16), (32, 0xAC1288, 80), (112, 0xAC12D8, 8),
        (128, 0xAC1300, 16), (168, 0xAC12E0, 8), (120, 0xAC12F0, 8), (200, 0xAC12F8, 8),
        (144, 0xAC1310, 8), (0, 0xAC1318, 8), (152, 0xAC1320, 8), (184, 0xAC1328, 12),
        (208, 0xAC1334, 4), (160, 0xAC1338, 8), (212, 0xAC1340, 4), (176, 0xAC1344, 4),
    ),
    "objtype.obj": (
        (0, 0xAC13D0, 8), (8, 0xAC13D8, 16), (128, 0xAC13F0, 8), (24, 0xAC13F8, 8),
        (32, 0xAC1418, 24), (56, 0xAC1430, 8), (140, 0xAC1438, 8), (64, 0xAC1440, 8),
        (96, 0xAC1448, 8), (152, 0xAC1450, 12), (84, 0xAC145C, 4), (180, 0xAC1460, 4),
        (80, 0xAC13E8, 4), (104, 0xAC1468, 8), (184, 0xAC1470, 4), (188, 0xAC1474, 4),
        (92, 0xAC1478, 4), (88, 0xAC147C, 4), (176, 0xAC1480, 4), (136, 0xAC1484, 4),
        (72, 0xAC1488, 1), (73, 0xAC1489, 1), (74, 0xAC148A, 1), (75, 0xAC148B, 5),
        (168, 0xAC1400, 8), (112, 0xAC1408, 16),
    ),
    "ovrlight.obj": (
        (0, 0xAC1678, 24), (24, 0xAC1690, 8), (32, 0xAC1698, 296), (328, 0xAC17C0, 16),
        (344, 0xAC17D0, 8), (376, 0xAC17F0, 16), (352, 0xAC17D8, 8), (360, 0xAC17E0, 8),
        (368, 0xAC17E8, 8), (392, 0xAC1800, 8), (400, 0xAC1808, 8), (408, 0xAC1810, 8),
        (416, 0xAC1818, 12), (428, 0xAC1824, 4), (432, 0xAC1828, 8), (440, 0xAC1830, 4),
        (444, 0xAC1834, 1), (448, 0xAC1838, 8),
    ),
    "ownrdraw.obj": (
        (584, 0xAC1CB8, 288), (0, 0xAC1890, 4), (8, 0xAC1898, 8), (16, 0xAC18A0, 4),
        (20, 0xAC18A4, 4), (928, 0xAC18F8, 512), (12208, 0xAC1AF8, 4), (1440, 0xAC1B00, 56),
        (576, 0xAC1B38, 4), (1552, 0xAC1B40, 8), (1496, 0xAC1B48, 56), (1672, 0xAC4880, 4),
        (1560, 0xAC1B88, 8), (1568, 0xAC1B90, 4), (1572, 0xAC1B94, 4), (1576, 0xAC1B98, 4),
        (1580, 0xAC1B9C, 4), (1584, 0xAC1BA0, 64), (872, 0xAC1858, 56), (560, 0xAC18B0, 16),
        (1680, 0xAC1CA0, 8), (1648, 0xAC1CA8, 4), (1688, 0xAC1CAC, 4), (1692, 0xAC1CB0, 4),
        (1652, 0xAC1CB4, 4), (1696, 0xAC1DD8, 4), (1704, 0xAC1DE0, 16), (1720, 0xAC1DF0, 4),
        (1656, 0xAC4608, 4), (552, 0xAC4610, 8), (32, 0xAC461C, 4), (36, 0xAC462C, 516),
        (1664, 0xAC4830, 8), (24, 0xAC48E0, 8), (580, 0xAC48EC, 4),
    ),
}


def order_dialog_block(raw, owner, entries):
    """Keep the three dialog buffers whole and preserve the surface cache boundary."""
    if owner not in DIALOG_BLOCKS:
        return raw
    old, new = {"nullmgr.obj": (216, 200), "objtype.obj": (192, 184),
                "ovrlight.obj": (456, 448), "ownrdraw.obj": (12226, 12258)}[owner]
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(sections) != 1 or len(sections[0].data) != old or section_alignment(raw, sections[0].number) != 8:
        return raw
    symbols = sorted((s.value, normal_name(s.name)) for s in obj.symbols
                     if s.section == sections[0].number and s.name != ".bss")
    slots = {offset: name for offset, name in symbols}
    bindings = {name: (va, width) for va, width, name in entries}
    if (len(slots) != len(symbols) or len(bindings) != len(entries)
            or len(symbols) != len(bindings) or set(slots.values()) != bindings.keys()):
        return raw

    ranges = sorted((va, va + width) for va, width in bindings.values())
    if any(end > start for (_, end), (start, _) in zip(ranges, ranges[1:])):
        return raw

    # A placement slot may include alignment, but must never extend into its neighbour.
    spans = [(offset, name, end) for (offset, name), end in zip(symbols, sorted(slots)[1:] + [old])]
    if any(not 0 < bindings[name][1] <= end - offset for offset, name, end in spans):
        return raw

    targets = {}
    cursor = 0
    for offset, va, width in DIALOG_BLOCKS[owner]:
        name = slots.get(offset)
        if bindings.get(name) != (va, width):
            return raw
        if va in (0xAC12D8, 0xAC1300, 0xAC17D0, 0xAC17F0):
            if name != ("_CELL_NONE" if va in (0xAC12D8, 0xAC17D0) else "_COORD_NONE"):
                return raw
            width -= 4  # Drop only the alignment tail of Cell and Coord.
        targets[name] = cursor, width
        cursor += width
        # Start the next aligned group after these partial slots.
        if va in (0xAC1834, 0xAC1890, 0xAC1AF8, 0xAC1B38, 0xAC4880, 0xAC1CB0,
                  0xAC1CB4, 0xAC1DD8, 0xAC1DF0, 0xAC4608, 0xAC461C, 0xAC462C, 0xAC48EC):
            cursor = (cursor + 7) & ~7

    if owner == "ownrdraw.obj":
        if (cursor != 1760 or bindings.get(slots.get(1728)) != (0xAC1DF8, 12)
                or bindings.get(slots.get(1676)) != (0xAC4898, 4)
                or bindings.get(slots.get(12068)) != (0xAC4894, 4)
                or bindings.get(slots.get(12072)) != (0xAC4628, 4)
                or bindings.get(slots.get(12076)) != (0xAC489C, 4) or 12212 not in slots):
            return raw
        # AltDisabledTextColor follows the ComboBox buffer. Keep DisabledOverlayAlpha
        # between its CD neighbours and move UnusedMidGrayColor to the vacated slot.
        for offset, name, end in spans:
            if offset < 1728:
                continue
            if offset == 12072:
                name = slots[1676]
            elif offset == 12208:
                name = slots[12072]
            targets[name] = offset + 32, end - offset
    return reorder(raw, targets, (0, new, old))


def stage_dialog_span(objects, out, by_owner, *, extended=False):
    """Apply the complete dialog layout only when all four contributions agree."""
    paths = [p for p in objects if p.name in DIALOG_BLOCKS]
    if [p.name for p in paths] != list(DIALOG_BLOCKS):
        return objects
    # An intervening alignment change could absorb the shift before OwnerDraw.
    span = objects[objects.index(paths[0]):objects.index(paths[-1]) + 1]
    expected = ("nullmgr.obj", "object.obj", "objtype.obj", "obscure.obj", "options.obj",
                "overlay.obj", "overtype.obj", "ovrlight.obj", "ownrdraw.obj")
    if tuple(p.name for p in span) != expected:
        return objects
    for path, size in zip(span, (None, 132, None, 0, 124, 212, 140, None, None)):
        if size is None:
            continue
        raw = path.read_bytes()
        blocks = [(len(s.data), section_alignment(raw, s.number)) for s in CoffObject(raw).sections
                  if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
        if blocks != ([(size, 8)] if size else []):
            return objects
    pending = {}
    for path in paths:
        raw = path.read_bytes()
        if extended and path.name in ("nullmgr.obj", "objtype.obj", "ovrlight.obj", "ownrdraw.obj"):
            # The two complete extents have already been validated by stage_blocks.
            if not path.is_relative_to(out / "retail-bss"):
                return objects
            continue
        ordered = order_dialog_block(raw, path.name, by_owner.get(path.name, ()))
        if ordered == raw:
            return objects
        pending[path] = ordered
    directory = out / "retail-dialogs"
    directory.mkdir(parents=True, exist_ok=True)
    for path, raw in pending.items():
        (directory / path.name).write_bytes(raw)
    return [directory / path.name if path in pending else path for path in objects]


def stage_keyboard_span(objects, out, by_owner, *, complete=False):
    """The keyboard alignment and shorter geometry tail keep WinFix fixed together."""
    if ([f.name for f in objects if f.name in KEYBOARD_SPAN] != list(KEYBOARD_SPAN)
            or (0x0087F768, 4, "_LEVEL_LEPTON_H") not in by_owner.get("_isotile.obj", ())
            or (0x0087F778, 24, "?Logic@@3VLogicClass@@A") not in by_owner.get("_logic.obj", ())):
        return objects
    pending = {}
    for path in objects:
        if path.name in KEYBOARD_SPAN:
            if complete and path.name in ("_rtti.obj", "_rules.obj", "_weapon.obj"):
                # These three objects already have audited whole-block extents.
                continue
            raw = path.read_bytes()
            updated = order_keyboard_block(raw, path.name, by_owner.get(path.name, ()))
            if updated == raw:
                return objects
            pending[path] = updated
    directory = out / "retail-keyboard"
    directory.mkdir(parents=True, exist_ok=True)
    for path, raw in pending.items():
        (directory / path.name).write_bytes(raw)
    return [directory / path.name if path in pending else path for path in objects]


def block_entries(raw, entries, extent):
    """Separate verified Commons and folded definitions outside the audited block."""
    if extent is None:
        return entries
    begin, end, _ = extent
    inside = []
    outside = []
    for address, size, name in entries:
        if begin <= address < address + size <= end:
            inside.append((address, size, name))
        elif address + size <= begin or address >= end:
            outside.append((size, name))
        else:
            return []
    if not outside:
        return inside
    obj = CoffObject(raw)
    separate = Counter((normal_name(s.name), s.value) for s in obj.symbols
                       if s.section == 0 and s.storage == STORAGE_EXTERNAL and s.type == 0 and s.value > 0)
    # WebBrowser supplies the folded ATL module pointer in a different
    # section from its own geometry constants.
    folded = [s for s in obj.sections if s.name == ".bss" and s.data and s.flags & SCN_LNK_COMDAT]
    independent = independent_bss(raw, obj, folded)
    # AbstractType's two-byte empty literal occupies a four-byte CD slot.
    if (extent == (0x008876C8, 0x00887734, 112) and independent.get(WIDE_EMPTY) == 2
            and (0x00887734, 4, WIDE_EMPTY) in entries):
        independent[WIDE_EMPTY] = 4
    separate.update(independent.items())
    if any(separate[name, size] != 1 for size, name in outside):
        return []
    return inside


def order_storm_storage(raw, bindings, rows):
    """Restore the Ion definitions in CD order within the compiled footprint."""
    start = 0x00A9F9A8
    end = 0x00A9FAD5
    # The render flag occupies the slot between the geometry height and the
    # first countdown. All three definitions must now belong to Ion.
    if (any(va < end and va + width > start and owner != "ion.obj" for va, width, _, owner in rows)
            or bindings.get("?DAT_00A9FA94@@3_NA") != (0x00A9FA94, 4)
            or bindings.get("_LEVEL_LEPTON_H") != (0x00A9FA90, 4)
            or bindings.get("?DAT_00A9FA98@@3HA") != (0x00A9FA98, 4)):
        return raw
    tail = (
        ("?Owner@PsyDom@@2PAVHouseClass@@A", 0x00A9FAC8, 4, 8),
        ("?Owner@LightningStorm@@2PAVHouseClass@@A", 0x00A9FACC, 4, 8),
        ("?TimeToEnd@LightningStorm@@2_NA", 0x00A9FAD0, 1, 4),
        ("?DAT_00A9FAD1@@3_NA", 0x00A9FAD1, 4, 4),
    )
    if (min(bindings.values(), default=None) != (start, 1)
            or any(bindings.get(name) != (va, width) for name, va, width, _ in tail)):
        return raw
    # Keep the compiled eight-byte slots of both owners and the four-byte
    # slots of both flags. The next object's alignment boundary stays fixed.
    targets = {name: (va - start, size) for name, (va, size) in bindings.items()
               if va + size <= tail[0][1]}
    cursor = tail[0][1] - start
    for name, _, width, slot in tail:
        targets[name] = (cursor, width)
        cursor += slot
    if len(targets) != len(bindings):
        return raw
    return reorder(raw, targets, (0, cursor, cursor))


def paired_extents(objects, staged, directory):
    """Tab grows by eight bytes and Tactical shrinks by eight at their shared boundary."""
    pair = {"tab.obj", "tactical.obj"}
    indices = [i for i, path in enumerate(objects) if path.name in pair]
    changed = [i for i in indices if staged[i] != objects[i] and staged[i].is_relative_to(directory)]
    if len(indices) == len(changed) == 2 and {objects[i].name for i in changed} == pair:
        return staged
    # An unrecognized input on either side must leave subsequent objects in place.
    for i in changed:
        staged[i] = objects[i]
    return staged


def order_surface_storage(objects, rows, initialized_rows, retail):
    """Place the data-only Surface contribution after the verified Script block."""
    surface = [path for path in objects if path.name == "_surface.obj"]
    script = [path for path in objects if path.name == "_script.obj"]
    source = [path for path in objects if path.name == "_source.obj"]
    if len(surface) != 1 or len(script) != 1 or len(source) != 1:
        return objects
    surface, = surface
    script, = script
    source, = source

    raw = surface.read_bytes()
    obj = CoffObject(raw)
    live = [sec for sec in obj.sections
            if sec.data and not sec.name.startswith((".debug$", ".drectve"))]
    if sorted(sec.name for sec in live) != [".bss", ".data"]:
        return objects
    bss, data = sorted(live, key=lambda sec: sec.name)
    if (not bss.flags & UNINITIALIZED_DATA or data.flags & UNINITIALIZED_DATA
            or any(sec.is_code or sec.relocs or sec.flags & SCN_LNK_COMDAT for sec in live)):
        return objects

    start, end = 0x008872FC, 0x00887328
    definitions = {(normal_name(sym.name), sym.value) for sym in obj.symbols
                   if sym.section == bss.number and sym.name != ".bss"}
    expected = {(name, va - start) for va, width, name, owner in rows
                if owner == surface.name and width == 4}
    if (len(bss.data) != end - start or start % section_alignment(raw, bss.number)
            or expected != definitions or {value for _, value in expected} != set(range(0, end - start, 4))
            or any(va < end and va + width > start and owner != surface.name
                   for va, width, _, owner in rows)):
        return objects

    flag = "?HicolorFlag@@3_NA"
    initialized = [(sym.name, sym.value) for sym in obj.symbols
                   if sym.section == data.number and sym.name != ".data"]
    if (initialized != [(flag, 0)] or (0x008175B0, len(data.data), flag, surface.name) not in initialized_rows
            or len(data.data) != 1 or data.data != retail.fill(0x008175B0, 1)):
        return objects

    previous = CoffObject(script.read_bytes())
    blocks = [sec for sec in previous.sections if sec.name == ".bss" and sec.data]
    if len(blocks) != 1:
        return objects
    block, = blocks
    tail = [(sym.value, sym.section) for sym in previous.symbols if sym.name == "_LEVEL_LEPTON_H"]
    if (len(block.data) != 132 or tail != [(128, block.number)]
            or (start - 4, 4, "_LEVEL_LEPTON_H", script.name) not in rows):
        return objects

    # The reinforcement names precede HicolorFlag in initialized storage.
    # Their object has no BSS between the Script and Surface contributions.
    if any(sec.data and (sec.is_code or sec.flags & UNINITIALIZED_DATA)
           for sec in CoffObject(source.read_bytes()).sections):
        return objects
    ordered = [path for path in objects if path != surface]
    after_script = ordered.index(script) + 1
    if after_script == len(ordered) or ordered[after_script] != source:
        return objects
    ordered.insert(after_script + 1, surface)
    return ordered


def stage(objects, objdir, out, placement):
    if not placement or not paths.RETAIL.is_file() or not paths.TOTALS.is_file():
        return objects
    extents = {}
    for filename in ("native_bss_extents.csv", "native_bss_unnamed.csv"):
        with (paths.ROOT / "data" / filename).open(newline="") as file:
            for row in csv.DictReader(file):
                range_text = row.get("unnamed_spans") or ""
                reserved = tuple(tuple(int(va, 16) for va in interval.split(":"))
                                 for interval in range_text.split("|") if interval)
                extent = (int(row["retail_begin"], 16), int(row["retail_end"], 16), int(row["compiled_size"]))
                extents[row["object"]] = extent, reserved
    rows = [(va, size, normal_name(name), owner) for _, va, size, name, kind, owner
            in placement["symbols"] if kind == "bss"]
    by_owner = defaultdict(list)
    for address, size, name, owner in rows:
        by_owner[owner].append((address, size, name))
    retail = Retail(paths.RETAIL)
    object_names = Counter(obj.name for obj in objects)
    complete = complete_layout(object_names, by_owner)
    staged = stage_blocks(objects, objdir, out, placement, extents, rows, by_owner, retail, object_names,
                          complete=complete)
    for index, path in enumerate(staged):
        if object_names[path.name] != 1:
            continue
        if path.name == "dsurface.obj":
            raw = path.read_bytes()
            ordered = order_surface_colors(raw, by_owner[path.name])
        elif path.name == "emember.obj" and complete:
            raw = path.read_bytes()
            bindings = {name: (va, size) for va, size, name in by_owner[path.name]}
            ordered = reorder(raw, bindings, (0x8A3788, 0x8A3814, 144))
        elif path.name in ("emember.obj", "enviro.obj"):
            raw = path.read_bytes()
            begin = 0x008A3788 if path.name == "emember.obj" else 0x008A38B8
            ordered = order_slope_block(raw, by_owner[path.name], begin)
        elif path.name in GEOMETRY_BLOCKS:
            raw = path.read_bytes()
            ordered = order_geometry_block(raw, by_owner[path.name], GEOMETRY_BLOCKS[path.name])
        else:
            continue
        if ordered != raw:
            target = out / "retail-bss-runs" / path.name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(ordered)
            staged[index] = target
    if complete:
        return recover_windows(staged, by_owner, out)
    return pair_cursor_depth(staged, out, rows)


# The early pointer owners, dialog split and WOL definitions distinguish
# the complete inventory from the shorter, in-place layouts.
COMPANIONS = tuple(name + ".obj" for name in (
    "globals gscreen house init ion logic mainloop reinf scenario sidebar techno txtlabel2 "
    "unvqtblc wonline ownrdraw webbrowser ovrlight int abstract _zbuffer mouse wsproto "
    "conquer facing gdlgsupp dropship ddraw dsurface unittype nullmgr objtype getcpu options "
    "_wsproto _xmouse emember").split())

OWNER_ANCHORS = {
    "_wsproto.obj": ((0x887628, 4, "?PacketTransport@@3PAVWinsockInterfaceClass@@A"),),
    "_xmouse.obj": ((0x887640, 4, "?MouseCursor@@3PAVMouse@@A"),),
    "_zbuffer.obj": ((0x887644, 4, "?DepthBuffer@@3PAVZBuffer@@A"),),
    "ownrdraw.obj": ((0xAC1BA0, 64, "_?string1@?1??SysTabHandler@OwnerDraw@@YGJPAUHWND__@@IIJ@Z@4PADA"),),
    "txtlabel2.obj": ((0xB0F9EC, 4, "?SideButtonShape@OwnerDraw@@3PAVSHPStruct@@A"),
                      (0xB0FACC, 4, "?CloseButtonShape@OwnerDraw@@3PAVSHPStruct@@A"),
                      (0xB0FC58, 4, "?DAT_00B0FC58@@3PAV?$TRect@H@@A")),
    "wonline.obj": ((0xB77E18, 4, "?DAT_00B77E18@@3HA"),),
}


def complete_layout(count, by_owner):
    """Require a unique owner and width for each relocated definition."""
    if any(count.get(name) != 1 for name in COMPANIONS):
        return False
    anchors = {va for entries in OWNER_ANCHORS.values() for va, _, _ in entries}
    actual = [(owner, row) for owner, entries in by_owner.items() for row in entries if row[0] in anchors]
    expected = [(owner, row) for owner, entries in OWNER_ANCHORS.items() for row in entries]
    return sorted(actual) == sorted(expected)


FULL_BLOCKS = {
    "abstract.obj": (0x887648, 0x8876C4, 128),
    "wsproto.obj": (0xB78020, 0xB780A4, 136),
    "mouse.obj": (0xABF248, 0xABF2DE, 161),
    "ddraw.obj": (0x89F978, 0x8A00B4, 1848),
    "dsurface.obj": (0x8A0928, 0x8A0E14, 1263),
    "gscreen.obj": (0xA8EED8, 0xA8EF58, 132),
    "house.obj": (0xA8EF58, 0xA8F044, 248),
    "init.obj": (0xA8F2E0, 0xA8F7D9, 1277),
    "ion.obj": (0xA9F9A8, 0xA9FAD2, 312),
    "nullmgr.obj": (0xAC1270, 0xAC1348, 216),
    "objtype.obj": (0xAC13D0, 0xAC148C, 192),
    "unittype.obj": (0xB1D0C0, 0xB1D14C, 152),
}


def complete_block(raw, entries, owner):
    """Use placement widths except for typed objects followed by alignment."""
    bindings = {}
    for va, width, name in entries:
        if owner == "abstract.obj" and name in ("_CELL_NONE", "_COORD_NONE"):
            width = 4 if name == "_CELL_NONE" else 12
        # These two four-byte pointers still have owners outside their CD
        # blocks. Retain them in free slots rather than dropping their storage.
        if owner == "house.obj" and (va, width, name) == (0x89C374, 4, "?DAT_0089C374@@3PAVHouseClass@@A"):
            va = 0xA8EF9C
        if owner == "init.obj":
            if va == 0xA8F2F8:
                width = 4
            if (va, width, name) == (0xB0BCF0, 4, "?DAT_00B0BCF0@@3PBVShapeSet@@B"):
                va = 0xA8F5B0
            if name in (WIDE_EMPTY, "?_pModule@ATL@@3PAVCComModule@1@A"):
                continue
        if name.endswith("@@3_NA") or va in (0xA8F7D8, 0xA8F7AD):
            width = 1
        bindings[name] = va, width
    gaps = {"nullmgr.obj": ((0xAC12E8, 0xAC12F0),), "init.obj": ((0xA8F650, 0xA8F654),)}
    result = reorder(raw, bindings, FULL_BLOCKS[owner], gaps.get(owner, ()))
    if result == raw:
        raise ValueError("unrecognized BSS block in %s (%d)" % (owner, len(bindings)))
    return result


def recover_windows(objects, by_owner, out):
    """Finish the four blocks whose live definitions exclude folded sections."""
    from coffgen import set_alignment

    extents = {
        "txtlabel2.obj": (0xB0F9D8, 920, 924),
        "techno.obj": (0xB0EA30, 272, 272),
        "unvqtblc.obj": (0, 4, 8),
        "sidebar.obj": (0xB078B0, 15466, 15508),
    }
    result = []
    for path in objects:
        if path.name not in extents:
            result.append(path)
            continue
        origin, width, old = extents[path.name]
        raw = path.read_bytes()
        block = CoffObject(raw)
        sections = [s for s in block.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
        if len(sections) != 1:
            raise ValueError(f"ambiguous BSS in {path.name}")
        section, = sections
        entries = {name: (va, size) for va, size, name in by_owner[path.name]}
        bindings = {}
        for sym in block.symbols:
            if sym.section != section.number or sym.name == ".bss":
                continue
            name = normal_name(sym.name)
            if name not in entries or name in bindings:
                raise ValueError(f"unverified BSS symbol in {path.name}: {name}")
            va, size = entries[name]
            if path.name == "unvqtblc.obj":
                if (name, va, size, sym.value) != ("_HicolorTable", 0xB1D14C, 4, 0):
                    raise ValueError("unexpected high-color table pointer")
                va = 0
            if name.endswith("@@3_NA") or va in (0xB0B519, 0xB07BB1):
                size = 1
            bindings[name] = va, size
        spans = ((0xB0FB18, 0xB0FB19),) if path.name == "txtlabel2.obj" else ()
        changed = reorder(raw, bindings, (origin, origin + width, old), spans)
        if changed == raw:
            raise ValueError(f"incomplete BSS layout in {path.name}")
        if path.name == "unvqtblc.obj":
            changed = set_alignment(changed, section.number, 4)
        target = out / "retail-bss-runs" / path.name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(changed)
        result.append(target)
    return result


def pair_cursor_depth(objects, out, rows):
    """Place MouseCursor just before DepthBuffer in the gap up to Abstract."""
    from native_empty_strings import storage
    from native_rules_data import replace_section
    from place_reconstructed import Object

    cursor = "?MouseCursor@@3PAVMouse@@A"
    depth = "?DepthBuffer@@3PAVZBuffer@@A"
    span = sorted(row for row in rows if row[0] < 0x00887650 and row[0] + row[1] > 0x00887640)
    if span != [(0x00887640, 4, cursor, "mouse.obj"), (0x00887644, 4, depth, "_zbuffer.obj"),
                (0x00887648, 8, "_RAD_90", "abstract.obj")]:
        return objects

    names = ("_winfix.obj", "_zbuffer.obj", "abstract.obj", "mouse.obj")
    paths = [p for p in objects if p.name in names]
    if tuple(p.name for p in paths) != names:
        return objects
    winfix, zbuf, abstract, mouse = paths
    start = objects.index(winfix)
    if objects[start:start + 3] != paths[:3]:
        return objects

    # WinVersion ends on an eight-byte boundary. Abstract starts on one,
    # leaving room for two four-byte pointers without shifting either neighbour.
    prefix = CoffObject(winfix.read_bytes())
    dest = Object(zbuf.read_bytes())
    suffix = Object(abstract.read_bytes())
    for obj, size, flags in ((prefix, 144, 0xC0400080), (dest.coff, 4, 0xC0300080),
                             (suffix.coff, 132, 0xC0400080)):
        blocks = [(len(s.data), s.flags) for s in obj.sections if s.name == ".bss" and s.data]
        if blocks != [(size, flags)]:
            return objects
    anchor = storage(suffix, "_RAD_90", CLASS_STATIC, 8)
    if not anchor or anchor[0].value:
        return objects
    source = Object(mouse.read_bytes())
    original = storage(source, cursor, STORAGE_EXTERNAL, 4)
    target = storage(dest, depth, STORAGE_EXTERNAL, 4)
    if not original or not target or cursor in dest.externals:
        return objects
    first, old = original
    second, block = target
    if first.value or second.value or old.flags != 0xC0400080 or len(old.data) != 169:
        return objects
    for obj, section in ((source, old), (dest, block)):
        try:
            definition = obj.section_definition(section)
        except ValueError:
            return objects
        if any(r.symbol == definition.index for s in obj.coff.sections for r in s.relocs):
            return objects

    # Keep Mouse's extent and its relocations intact. LINK resolves its
    # original symbol index to the new external definition.
    struct.pack_into("<Ih", source.records[first.index], 8, 0, 0)
    struct.pack_into("<I", dest.records[second.index], 8, 4)
    dest.add_symbol(cursor, 0, block.number, 0, STORAGE_EXTERNAL)
    replace_section(dest, block, old.data[:4] + block.data, [])
    directory = out / "cursor-depth"
    directory.mkdir(parents=True, exist_ok=True)
    for path, obj in ((mouse, source), (zbuf, dest)):
        (directory / path.name).write_bytes(obj.build())
    return [directory / p.name if p in (mouse, zbuf) else p for p in objects]


def stage_blocks(objects, objdir, out, placement, extents, rows, by_owner, retail, object_names, *, complete=False):
    data_start, virtual_size, _, raw_size = retail.by_name[".data"]
    qualified_names = Counter(obj.parent.name + "/" + obj.name for obj in objects)

    if not complete:
        extents = {k: v for k, v in extents.items() if k != "ownrdraw.obj"}
    objects = order_depth_storage(objects, out, placement, retail)
    staged = []
    for path in objects:
        entries = by_owner[path.name]
        owner = path.parent.name + "/" + path.name
        specific = owner in extents and qualified_names[owner] == 1
        if len(entries) < 2 or (object_names[path.name] != 1 and not specific):
            staged.append(path)
            continue
        original = path.read_bytes()
        if path.name == "wonline.obj" and object_names[path.name] == 1:
            ordered = native_wol_bss.order(original, entries, combined=complete)
            if complete and ordered == original:
                raise ValueError("incomplete WOL storage or detached records")
            if ordered != original:
                target = out / "retail-wol-bss" / path.name
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(ordered)
                path, original = target, ordered
        if complete and path.name in ("gdlgsupp.obj", "dropship.obj"):
            name = path.stem
            if name == "dropship":
                span, gaps = (0x8A0868, 0x8A0924, 288), ()
            else:
                span, gaps = (0x8B3F28, 0x8B40C8, 416), ((0x8B4000, 0x8B4020),)
            binding = {n:(v, w) for v, w, n in entries}
            raw = reorder(original, binding, span, gaps, initializers=(name, retail.fill))
            if raw == original:
                raise ValueError("incomplete startup layout in " + name)
            path = out / "retail-bss" / path.name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(raw)
            staged.append(path)
            continue
        if complete and path.name in FULL_BLOCKS:
            original = complete_block(original, entries, path.name)
            target = out / "retail-bss" / path.name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(original)
            staged.append(target)
            continue
        reordered = original
        extent, reserved = extents.get(owner if specific else path.name, (None, ()))
        if (path.name == "house.obj" and extent is None
                and data_start + raw_size <= 0x00A8EF58 < 0x00A8F040 <= data_start + virtual_size):
            ordered = order_house_window(original, rows)
            if ordered != original:
                target = out / "retail-bss" / path.name
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(ordered)
                staged.append(target)
                continue
        # Placement widths include trailing alignment. The two local static
        # guards and the boolean flags in these blocks each occupy one byte.
        if extent and path.name in ("logic.obj", "mainloop.obj", "scenario.obj"):
            entries = [(va, 1 if name.endswith(("@@3_NA", "@@2_NA", "@4EA")) else width, name)
                       for va, width, name in entries]
        entries = block_entries(original, entries, extent)
        raw_end = data_start + raw_size
        if len(entries) >= 2:
            bindings = {name: (address, size) for address, size, name in entries}
            begin = block_start(bindings, reserved)
            end = extent[1] if reserved else max(address + size for address, size, _ in entries)
            if path.name == "worlddom.obj" and extent is None:
                bindings, extent = worlddom_bindings(bindings)
            if path.name == "wsproto.obj" and extent is None:
                bindings, extent = wsproto_bindings(bindings)
                if extent:
                    begin, end = 0x00B78020, 0x00B780A8
            overlap = any(va < end and va + size > begin and owner != path.name
                          for va, size, _, owner in rows)
            in_tail = False
            # The CD's file-backed alignment tail includes early zero-filled
            # globals. Require an audited extent and no initialized owner.
            if extent and extent[:2] == (begin, end) and data_start <= begin < min(end, raw_end):
                tail_end = min(end, raw_end)
                in_tail = (not any(retail.fill(begin, tail_end - begin))
                           and not any(kind != "bss" and va < tail_end and va + width > begin
                                       for _, va, width, _, kind, _ in placement["symbols"]))
            if (len(bindings) == len(entries) and not overlap and (raw_end <= begin or in_tail)
                    and begin < end <= data_start + virtual_size):
                if reserved and any(start < va + width and va < end
                                    for start, end in reserved
                                    for _, va, width, _, _, _ in placement["symbols"]):
                    staged.append(path)
                    continue
                if extent is None and path.name in IN_PLACE:
                    reordered = reorder(original, bindings, IN_PLACE[path.name], keep_size=True)
                else:
                    reordered = reorder(original, bindings, extent, reserved)
                if (reordered == original and path.name == "dropship.obj" and extent is None
                        and 0x008A0924 <= data_start + virtual_size):
                    reordered = order_cost_storage(original, rows)
                if (reordered == original and path.name == "gdlgsupp.obj" and extent is None
                        and 0x008B40C8 <= data_start + virtual_size):
                    reordered = order_dialog_tables(original, rows)
                if reordered == original and path.name == "winstub.obj" and extent is None:
                    reordered = order_window_storage(original, bindings)
                if reordered == original and path.name == "_rules.obj" and extent is None:
                    reordered = order_rules_windows(original, bindings)
            if (path.name == "ion.obj" and reordered == original and extent is None
                    and len(bindings) == len(entries) and raw_end <= begin == 0x00A9F9A8
                    and end == 0x00A9FAD5 <= data_start + virtual_size):
                reordered = order_storm_storage(original, bindings, rows)
        if (path.name == "globals.obj" and reordered == original and extent is None
                and raw_end <= 0x008B40C8 and 0x00A8EDE0 <= data_start + virtual_size):
            reordered = order_globals_storage(original, entries, combined=complete)
        if path.name == "globals.obj" and reordered == original:
            player_begin, player_end = PLAYER_WINDOW
            if raw_end <= player_begin < player_end <= data_start + virtual_size:
                reordered = reorder_player_storage(original, rows)
                if reordered != original:
                    # The RGB slot follows LogicTags; RAD_45 stays between Teams and Units, BuildingLights
                    # joins MapTags, and TriggerTypes, PlayerRestarts and later slots stay put.
                    vectors = (24, 288, 0x008B40E8, 0x008B41A8)
                    fixed = {56: ((0x00A8EB20, 8),), 240: ((0x008B4178, 24),)}
                    reordered = native_bss_groups.order_groups(reordered, entries, vectors, fixed)
                    # Order the UnitTypes through Options interval around the
                    # existing TibSunFactory and MoveFlashes slots.
                    run = (0x1D6EA0, 0x1DAAF0, 0x00A83CE0, 0x00A8EB60)
                    retained = {0x1D6F40: ((0x00A8E8C8, 8),), 0x1D6F78: ((0x00A83E00, 24),)}
                    reordered = native_bss_groups.order_groups(reordered, entries, run, retained)
                    reordered = order_globals_tail(reordered, entries)
        if reordered != original:
            name = path.relative_to(objdir) if path.is_relative_to(objdir) else path.name
            target = out / "retail-bss" / name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(reordered)
            path = target
        staged.append(path)
    # Reject unmatched extent changes before trying the in-place group order.
    staged = paired_extents(objects, staged, out / "retail-bss")
    staged = native_bss_groups.stage(staged, out, by_owner)
    initialized = [(va, size, name, owner) for section, va, size, name, kind, owner in placement["symbols"]
                   if section == ".data" and kind == "global"]
    staged = order_surface_storage(order_data_only(staged, rows), rows, initialized, retail)
    previous = staged
    staged = stage_dialog_span(previous, out, by_owner, extended=complete)
    if complete and staged is previous:
        raise ValueError("Incomplete retail dialog storage group")
    # Keyboard is a data-only object. Verify its order only after that pass.
    return stage_keyboard_span(staged, out, by_owner, complete=complete)


def startup_widths(raw, key, entries, retail):
    """Check the live arrays separately from offsets shared only during startup.

    The width in the placement records stops at the first geometry store.
    No geometry definition in either module may escape its initializers.
    The actual two text buffers and both nine-entry tables must fit intact.
    """
    from place_reconstructed import Object
    obj = Object(raw)
    block, = [s for s in obj.coff.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if key == "dropship":
        suffix = "@?1??Draw_Cost@@YIXHHAAVSurface@@ABVPoint2D@@PBG_NAAVConvertClass@@PBVBlitter@@@Z@4PAGA"
        spans = {"_?cost_text" + suffix: (0x8A0870, 32, 80),
                 "_?max_text" + suffix: (0x8A08C0, 32, 80)}
        start, expected, size = 0x4B67A0, 10, 288
    elif key == "gdlgsupp":
        spans = {"?DAT_008B3F30@@3PAUGDNameEntry@@A": (0x8B3F30, 96, 108),
                 "?DAT_008B3FC0@@3PAUGDLetterEntry@@A": (0x8B3FC0, 64, 64),
                 "?DAT_008B4038@@3PAUGDColorEntry@@A": (0x8B4038, 96, 108)}
        start, expected, size = 0x4E3110, 3, 416
    else:
        raise ValueError("unsupported startup contribution")
    if len(block.data) != size or any(entries.get(n) != (v, w) for n, (v, w, _) in spans.items()):
        raise ValueError(f"unexpected {key} buffer inventory")
    by_id = {s.index: s for s in obj.coff.symbols}
    geometry = {i: normal_name(t.name) for i, t in by_id.items()
                if t.section == block.number and t.name != ".bss" and normal_name(t.name) not in spans}
    aliases = {n for n, (v, _) in entries.items() if any(a < v < a + width for a, _, width in spans.values())}
    if (len(aliases) != expected or not aliases.issubset(geometry.values()) or len(geometry) != 14
            or any(by_id[i].storage != CLASS_STATIC for i in geometry)):
        raise ValueError(f"unexpected {key} startup definitions")
    crt, = [sec for sec in obj.coff.sections if sec.name == ".CRT$XCU"]
    ctors = [by_id[r.symbol] for r in crt.relocs]
    if len(ctors) != 14 or any(not x.name.startswith("_$E") for x in ctors):
        raise ValueError(f"unexpected {key} constructor list")
    text, = {x.section for x in ctors}
    # Verify every operand against the actual startup code, including the
    # instruction addressing mode. A later reference would make sharing unsafe.
    direct = {bytes.fromhex(k) for k in ("dd1d", "dd05", "dc25", "dc0d", "dc35", "c705", "51a1", "db05")}
    seen = []
    for sec in obj.coff.sections:
        if sec.name.startswith(".debug"):
            continue
        for r in sec.relocs:
            if r.symbol not in geometry:
                continue
            a = r.offset
            if sec.name != ".text" or sec.number != text or r.type != 6 or not 2 <= a <= 0x205:
                raise ValueError(f"escaping {key} initializer")
            target, width = entries[geometry[r.symbol]]
            addend, = struct.unpack_from("<I", sec.data, a)
            op = sec.data[a - 2:a]
            if (addend >= width or (op[-1] != 0xA3 and op not in direct)
                    or retail(start + a - 2, 6) != op + struct.pack("<I", target + addend)):
                raise ValueError(f"unverified {key} initializer operand")
            seen.append(r.symbol)
    if len(seen) != 31 or set(seen) != geometry.keys():
        raise ValueError(f"incomplete {key} startup references")
    return {n: width for n, (_, _, width) in spans.items()}
