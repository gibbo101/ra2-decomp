# SPDX-License-Identifier: MIT
"""Restore relative order within aligned runs of native BSS definitions."""

from collections import Counter
import struct

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import CLASS_STATIC, I386, SCN_LNK_COMDAT, section_alignment
from data_layout import normal_name


# Compiled boundaries of independently verified runs. The CD addresses
# identify the first and last definitions in the input before ordering. Two modules
# have different last definitions in the two verified input layouts.
RUNS = {
    "_astar2.obj": (0, 24, 0x0087F628, 0x0087F5B0),
    "_rtti.obj": (56, 120, 0x00887018, 0x00886FF0),
    "_vanim.obj": (80, 168, 0x008873E0, 0x00887400),
    "abstract.obj": (0, 32, 0x00887698, 0x00887690),
    "airctype.obj": (0, 24, 0x00889F28, 0x00889ED0),
    "bullet.obj": (16, 64, 0x0089DE00, 0x0089DDF4),
    "bullettype.obj": (24, 120, 0x0089DEC0, 0x0089DEA8),
    "campaign.obj": (24, 104, 0x0089DF30, 0x0089DF18),
    "campscor.obj": (128, 264, 0x0089E018, 0x0089E034),
    "capturemanager.obj": (64, 88, 0x0089E170, 0x0089E138),
    "cargo.obj": (24, 88, 0x0089E1C8, 0x0089E1B8),
    "carry.obj": (24, 88, 0x0089E248, 0x0089E238),
    "ccini.obj": (24, 88, 0x0089E2D8, 0x0089E2C8),
    "cctooltip.obj": (0, 32, 0x0089E360, 0x0089E358),
    "conquer.obj": (32, 152, 0x0089E930, 0x0089E990),
    "const.obj": (56, 624, 0x0089E9F0, 0x0089EC20),
    "cpoint.obj": (24, 120, 0x0089F7A8, 0x0089F790),
    "crate.obj": (24, 120, 0x0089F828, 0x0089F810),
    "delay.obj": (24, 88, 0x008A0100, 0x008A00F0),
    "disklaser.obj": (176, 240, 0x008A0260, 0x008A0250),
    "drive.obj": (24, 88, 0x008A07A0, 0x008A0790),
    "droppod.obj": (24, 88, 0x008A0830, 0x008A0820),
    "dsurface.obj": (16, 1136, 0x008A0928, 0x008A009C),
    "empulse.obj": (64, 160, 0x008A3890, 0x008A38B0),
    "enviro.obj": (0, 128, 0x008A3950, 0x008A38E0),
    "gdlgsupp.obj": (344, 400, 0x008B40A0, 0x008B40A8),
    "gscreen.obj": (64, 136, 0x00A8EF48, 0x008A0E10),
    "house.obj": (40, 248, 0x00A8EFE0, 0x00A8F038),
    "infatype.obj": (24, 128, 0x00A8F298, 0x00A8F278),
    "init.obj": (8, 464, 0x00A8F5A0, 0x00B77E18),
    "ion.obj": (64, 272, 0x00A9FAA0, 0x00A9FA78),
    "ipxaddr.obj": (16, 928, 0x00AA0368, 0x00AA047C),
    "ipxgconn.obj": (56, 96, 0x00AA0608, 0x00AA05D0),
    "logic.obj": (64, 136, 0x00ABCD18, 0x00ABCCF0),
    "mainloop.obj": (48, 144, 0x00ABCDC0, 0x00ABCD80),
    "map2.obj": (24, 120, 0x00ABDED8, 0x00ABDEC0),
    "map3.obj": (24, 120, 0x00ABDF58, 0x00ABDF40),
    "mapgen.obj": (40, 3504, 0x00ABE328, 0x00ABED40),
    "mapsel.obj": (24, 120, 0x00ABEDA0, 0x00ABED88),
    "mech.obj": (24, 120, 0x00ABEE20, 0x00ABEE08),
    "milsectmr.obj": (24, 120, 0x00ABEEA0, 0x00ABEE88),
    "missile.obj": (24, 120, 0x00ABEF20, 0x00ABEF08),
    "mission.obj": (24, 120, 0x00ABEFA0, 0x00ABEF88),
    "modemgst.obj": (24, 120, 0x00ABF058, 0x00ABF040),
    "modemhst.obj": (72, 120, 0x00ABF100, 0x00ABF0F0),
    "mouse.obj": (24, 120, 0x00ABF248, 0x00ABF294),
    "mpcoop.obj": (0, 88, 0x00ABF450, 0x00ABF418),
    "mpfreeforall.obj": (24, 120, 0x00ABF4E8, 0x00ABF4D0),
    "mpobserver.obj": (24, 120, 0x00ABF920, 0x00ABF908),
    "mpsiege.obj": (24, 120, 0x00ABFA48, 0x00ABFA30),
    "mpsiegeteam.obj": (24, 120, 0x00ABFAC8, 0x00ABFAB0),
    "mpunholyalliance.obj": (24, 120, 0x00ABFB50, 0x00ABFB38),
    "msglist.obj": (24, 120, 0x00ABFC58, 0x00ABFC40),
    "multiplayerteam.obj": (24, 96, 0x00ABFE20, 0x00ABFDF8),
    "multiplayerteam2.obj": (8, 88, 0x00ABFE80, 0x00ABFE90),
    "netdlg.obj": (24, 96, 0x00ABFF38, 0x00ABFF10),
    "nullmgr.obj": (8, 168, 0x00AC12F0, 0x00AC1300),
    "objtype.obj": (0, 64, 0x00AC1440, 0x00AC1430),
    "options.obj": (24, 88, 0x00AC14D8, 0x00AC14C8),
    "overlay.obj": (32, 80, 0x00AC1580, 0x00AC1588),
    "ownrdraw.obj": (872, 12136, 0x00AC48D4, 0x00AC4898, 0x00AC48C0),
    "parasite.obj": (0, 120, 0x00AC4960, 0x00AC4930),
    "particle.obj": (24, 128, 0x00AC49E8, 0x00AC49C8),
    "partsys.obj": (24, 120, 0x00AC4A68, 0x00AC4A50),
    "phoneed.obj": (24, 120, 0x00AC4AF8, 0x00AC4AE0),
    "progress.obj": (24, 264, 0x00AC4FE0, 0x00AC5010),
    "psystype.obj": (24, 72, 0x00AC5050, 0x00AC5040),
    "ptype.obj": (24, 72, 0x00AC50C0, 0x00AC50B0),
    "radar.obj": (0, 64, 0x00B048A8, 0x00B04970),
    "reinf.obj": (24, 120, 0x00B04C68, 0x00B04C50),
    "restate.obj": (8, 136, 0x00B04CD0, 0x00B04D20),
    "rocket.obj": (24, 120, 0x00B04E48, 0x00B04E30),
    "rules.obj": (8, 32, 0x00B05360, 0x00B05380),
    "scenario.obj": (8, 56, 0x00B05468, 0x00B05458),
    "startup.obj": (0, 160, 0x00B0BCB8, 0x00B0BC88),
    "tab.obj": (0, 3048, 0x00B0C1AC, 0x00B0C1B8, 0x00B0CB70),
    "tactical.obj": (6032, 6112, 0x00B0CD58, 0x00B0CE20),
    "txtlabel2.obj": (800, 920, 0x00B0FC44, 0x00B0FAC4),
    "uicmnds.obj": (0, 256, 0x00B0FE28, 0x00B0FE08),
    "unit.obj": (48, 280, 0x00B1CFF8, 0x00B1D0A0),
    "unittype.obj": (0, 120, 0x00B1D110, 0x00B1D120),
    "vanim.obj": (24, 120, 0x00B1D198, 0x00B1D180),
    "vanimtype.obj": (24, 120, 0x00B1D218, 0x00B1D200),
    "vein.obj": (0, 128, 0x00B1D2C0, 0x00B1D288),
    "voc.obj": (8, 136, 0x00B1D358, 0x00B1D318),
    "walk.obj": (24, 88, 0x00B45BF8, 0x00B45BE8),
    "warhead.obj": (24, 72, 0x00B45C68, 0x00B45C58),
    "waypoint.obj": (88, 120, 0x00B72654, 0x00B72620),
    "wdtcampaign.obj": (24, 88, 0x00B726B8, 0x00B726A8),
    "wdtgameoptions.obj": (24, 88, 0x00B727D8, 0x00B727C8),
    "wdthistory.obj": (24, 88, 0x00B72858, 0x00B72848),
    "wdtmap.obj": (24, 88, 0x00B728D8, 0x00B728C8),
    "wdtnet.obj": (24, 88, 0x00B72958, 0x00B72948),
    "wdtprops.obj": (24, 88, 0x00B729D8, 0x00B729C8),
    "wdtsel.obj": (24, 88, 0x00B72A58, 0x00B72A48),
    "wdtstate.obj": (24, 88, 0x00B72AD8, 0x00B72AC8),
    "wdtterr.obj": (24, 88, 0x00B72B58, 0x00B72B48),
    "wdtvoice.obj": (24, 88, 0x00B72BD8, 0x00B72BC8),
    "webbrowser.obj": (64, 88, 0x00B72D00, 0x00B72CC8),
    "windlg.obj": (528, 568, 0x00B72F54, 0x00B72F48),
    "winstub.obj": (24, 120, 0x00B73570, 0x00B732F8),
    "wolpersonainformation.obj": (24, 136, 0x00B73590, 0x00B735F0),
    "wolpersonainformation2.obj": (0, 96, 0x00B73648, 0x00B73630),
    "wonline.obj": (1160, 17688, 0x00B73680, 0x00B778F8),
    "worlddom.obj": (16, 56, 0x00B77EF8, 0x00B77ED0),
    "wsproto.obj": (0, 104, 0x00B78070, 0x00B78040),
}


# A second verified interval can begin or end inside the first. Its
# boundary labels refer to the layout after the first pass.
ADDITIONAL_RUNS = {
    "airctype.obj": (56, 128, 0x00889F30, 0x00889F00),
    "capturemanager.obj": (0, 56, 0x0089E150, 0x0089E118),
    "conquer.obj": (0, 32, 0x0089E980, 0x0089E978),
    "const.obj": (24, 64, 0x0089EBF0, 0x0089E9D8),
    "empulse.obj": (8, 32, 0x008A3888, 0x008A3820),
    "gdlgsupp.obj": (0, 344, 0x008B4098, 0x008B3F30),
    "gscreen.obj": (0, 48, 0x00A8EF28, 0x00A8EEE0),
    "house.obj": (0, 80, 0x00A8EF78, 0x00A8EF68),
    "infatype.obj": (8, 56, 0x00A8F270, 0x00A8F268),
    "logic.obj": (32, 144, 0x00ABCD08, 0x00ABCD38),
    "mainloop.obj": (24, 136, 0x00ABCE14, 0x00ABCDF0),
    "mapgen.obj": (24, 3344, 0x00ABDFA8, 0x00ABED00),
    "modemhst.obj": (64, 128, 0x00ABF10C, 0x00ABF0C0),
    "mpfreeforall.obj": (0, 88, 0x00ABF4F0, 0x00ABF4E8),
    "mpobserver.obj": (0, 88, 0x00ABF928, 0x00ABF920),
    "mpsiege.obj": (0, 88, 0x00ABFA50, 0x00ABFA48),
    "mpsiegeteam.obj": (0, 88, 0x00ABFAD0, 0x00ABFAC8),
    "mpunholyalliance.obj": (0, 88, 0x00ABFB58, 0x00ABFB50),
    "options.obj": (0, 72, 0x00AC14E0, 0x00AC14D8),
    "ownrdraw.obj": (1352, 12168, 0x00AC4608, 0x00AC48DC),
    "particle.obj": (96, 136, 0x00AC49F8, 0x00AC4A0C),
    "radar.obj": (184, 368, 0x00B04A00, 0x00B048F0),
    "reinf.obj": (8, 128, 0x00B04C48, 0x00B04C98),
    "rocket.obj": (8, 128, 0x00B04E28, 0x00B04E78),
    "scenario.obj": (56, 144, 0x00B05478, 0x00B05470),
    "txtlabel2.obj": (496, 664, 0x00B0FD58, 0x00B0FA78),
    "waypoint.obj": (0, 80, 0x00B72638, 0x00B72608),
    "webbrowser.obj": (0, 32, 0x00B72CE0, 0x00B72CD8),
}


# Once the two button shapes are owned by TxtLabel2, the OwnerDraw
# SubclassProcs dictionary is the last complete group before the component
# masks. Keep the SysTab buffer with its preceding guard, and the two colors
# from opposite ends of the CD block, in their existing compiled slots.
OWNER_RUN = (0, 12208, 0x00AC4830, 0x00AC18C0)
OWNER_FIXED = {
    32: ((0x00AC461C, 4), (0x00AC462C, 516)),
    12144: ((0x00AC48B0, 4), (0x00AC184C, 4)),
}


# In the two compiled WOL layouts the timer and its guard occupy independent
# groups. Keep both, the detached kick message and the group ending with the
# unbound OLE initializer at their compiled offsets. Only regular WOL globals
# can fill the intervals between these groups.
WOL_OLE = "?g_OLEInitializer@@3VOLEInitializer@@A"


def wol_groups(size):
    timer, guard = {18604: (1848, 13632), 18596: (1552, 13624)}[size]
    return {
        timer: ((0x00B78608, 8),),
        timer + 16: ((0x00B778F4, 4), (0x00B785C0, 64), (0x00B73684, 76)),
        guard: ((0x00B78600, 1), (0x00B76AF0, 3), (0x00B76AF4, 4)),
        guard + 8: ((0x00B76188, 12), (0, 4)),
    }


def fit_groups(groups, fixed, start, end):
    """Fill each open interval with the earliest CD groups that fit in it."""
    pending = []
    retained = {}
    for group in groups:
        offset = group[0][1].value
        if offset in fixed:
            if tuple((va, size) for va, _, size in group) != fixed[offset]:
                return []
            retained[offset] = group
        else:
            pending.append(group)
    if retained.keys() != fixed.keys():
        return []
    pending.sort(key=lambda group: min(va for va, _, _ in group))
    result = []
    cursor = start
    for limit in [*sorted(retained), end]:
        while cursor < limit:
            for index, group in enumerate(pending):
                width = sum(size for _, _, size in group)
                if cursor + width <= limit:
                    result.append(pending.pop(index))
                    cursor += width
                    break
            else:
                return []
        if limit in retained:
            result.append(retained[limit])
            cursor += sum(size for _, _, size in retained[limit])
    return result if not pending and cursor == end else []


# Adjacent CD globals separated by the aligned group order. The first
# address is the definition to move, the second its fixed neighbour and
# the third the current occupant of the four-byte slot beside it.
TXTLABEL_PAIRS = (
    (0x00B0FA4C, 0x00B0FA50, 0x00B0FB00),
    (0x00B0FA54, 0x00B0FA58, 0x00B0FB90),
    (0x00B0FA60, 0x00B0FA58, 0x00B0FC40),
    (0x00B0FA90, 0x00B0FA8C, 0x00B0FACC),
    (0x00B0FB88, 0x00B0FB8C, 0x00B0FD0C),
    (0x00B0FD04, 0x00B0FD08, 0x00B0FB5C),
)
WOL_PAIRS = (
    (0x00B76234, 0x00B76238, 0x00B77E5C),
    (0x00B779C0, 0x00B779BC, 0x00B779D8),
    (0x00B77E4C, 0x00B77E50, 0x00B77E28),
)


def pair_slots(offsets, widths, pairs, length):
    """Recover neighbouring definitions by exchanging equal, equally aligned slots."""
    order = sorted(offsets, key=offsets.get)
    ends = dict(zip(order, [offsets[a] for a in order[1:]] + [length]))
    result = offsets.copy()
    for move, anchor, peer in pairs:
        if any(a not in offsets for a in (move, anchor, peer)):
            return offsets
        step = move - anchor
        if (step != (-4 if step < 0 else widths[anchor])
                or ends[anchor] - offsets[anchor] < widths[anchor]
                or offsets[anchor] + step != offsets[peer]
                or (offsets[move] - offsets[peer]) % 8
                or any(widths[a] != 4 or ends[a] - offsets[a] != 4 for a in (move, peer))):
            return offsets
        result[move], result[peer] = offsets[peer], offsets[move]
    return result


# Boundaries after the preceding groups have been restored.
FINAL_RUNS = {
    "scenario.obj": (0, 72, 0x00B054A0, 0x00B05460),
    "txtlabel2.obj": (672, 760, 0x00B0FC10, 0x00B0F9DC),
}


# The two leading slots are restored by order_neighbors.
GEOMETRY_RUNS = {
    "progress.obj": (0, 264, 0x00AC4F30, 0x00AC5008),
    "wolpersonainformation.obj": (0, 136, 0x00B73598, 0x00B735E8),
}


# The expanded TxtLabel2 block keeps both button shapes, the intervening
# slope constant and two early globals in their existing linked slots.
TXT_RETAINED = {
    0x00B0F9E4: (780, 4),
    0x00B0F9EC: (788, 4),
    0x00B0FA54: (892, 4),
    0x00B0FA58: (896, 8),
    0x00B0FA60: (904, 4),
    0x00B0FB58: (920, 4),  # trailing LEVEL_LEPTON_H
}


def compact_txtlabel_slots(offsets, widths):
    """Order the shorter TxtLabel2 block without the three external definitions."""
    base = 0x00B0F9D8
    anchors = {344: 624, 384: 912, 456: 592, 616: 752}
    if (len(offsets) != 249 or offsets.keys() != widths.keys()
            or any(base + i in offsets for i in (20, 244, 640))
            or any(offsets.get(base + i) != slot or widths[base + i] != 4
                   for i, slot in anchors.items())):
        return offsets

    # The converter and rectangle at +456 and +616 agree on the central
    # run's displacement. Wrap the palette run to the front. RAD_90
    # starts an aligned group after the missing button at +20.
    runs = ((0, 12, 904), (12, 20, 880), (24, 40, 888),
            (40, 744, 176), (744, 920, 0))
    result = {}
    for address, width in widths.items():
        position = address - base
        for start, end, slot in runs:
            if start <= position < position + width <= end:
                result[address] = slot + position - start
                break
        else:
            return offsets

    # Retain the shape's section-relative address by exchanging its
    # complete pointer slot with the corresponding converter.
    shape, converter = base + 344, base + 488
    if widths.get(converter) != 4:
        return offsets
    result[shape], result[converter] = result[converter], result[shape]
    for layout in (offsets, result):
        cursor = 0
        for address in sorted(layout, key=layout.get):
            if not 0 <= layout[address] - cursor < 8:
                return offsets
            cursor = layout[address] + widths[address]
        if cursor != 916:
            return offsets
    return result


def txtlabel_slots(offsets, widths):
    """Keep the opening shape and geometry run together with the retained slots."""
    base = 0x00B0F9D8
    if (len(offsets) != 252 or min(offsets) != base or offsets.keys() != widths.keys()
            or any((offsets.get(a), widths.get(a)) != slot for a, slot in TXT_RETAINED.items())):
        return offsets

    # All five retained fields have the same displacement from their CD
    # positions. Exchange the corresponding complete runs, including the
    # palette and converter entries, up to the trailing LEVEL_LEPTON_H.
    tail = offsets[base + 12] - 12
    length = offsets[base + 384] - tail
    result = offsets.copy()
    for address, width in widths.items():
        position = address - base
        if width <= 0 or position + width > 920:
            return offsets
        if address == base + 384:
            continue
        if position < length:
            if position + width > length:
                return offsets
            position += tail
        elif position >= tail:
            position -= tail
        elif position + width > tail:
            return offsets
        result[address] = position
    for layout in (offsets, result):
        cursor = 0
        for address in sorted(layout, key=layout.get):
            if not 0 <= layout[address] - cursor < 8:
                return offsets
            cursor = layout[address] + widths[address]
        if cursor != 924:
            return offsets
    return result


def wol_run_matches(offsets, widths, run):
    """Check every slot in a WOL interval, including any unexpected labels."""
    start = offsets.get(run[0][0])
    if start is None:
        return False
    cursor = start
    for address, size in run:
        if offsets.get(address) != cursor or widths.get(address) != size:
            return False
        cursor += size
    return sum(start <= pos < cursor for pos in offsets.values()) == len(run)


def wol_clan_slots(offsets, widths):
    """Place Clan2_Players after the channel queue and user locales."""
    # The 132-byte buffer precedes the poll time in the compiled group order.
    # In the CD the timer, ATL module, sound list, queue and locale dictionary
    # share the spacing from CELL_SLOPE_ANGLE through the locale lookup queue.
    # Moving the poll run back 128 bytes restores those relative offsets.
    # Exchange the trailing word with the buffer to retain every slot's
    # existing alignment and keep both ends of the interval fixed.
    run = (
        (0x00B76460, 8), (0x00B76468, 4), (0x00B76568, 132), (0x00B7646C, 4),
        (0x00B76604, 4), (0x00B76478, 12), (0x00B766B8, 4), (0x00B76488, 136),
        (0x00B76510, 12), (0x00B778D0, 4), (0x00B76520, 12), (0x00B768F8, 4),
        (0x00B76530, 56), (0x00B765EC, 4), (0x00B768FC, 4), (0x00B765F0, 4),
        (0x00B76904, 4), (0x00B765F8, 12),
    )
    if not wol_run_matches(offsets, widths, run) or offsets[run[0][0]] % 8:
        return offsets
    result = offsets.copy()
    result[0x00B768FC] = offsets[0x00B76568]
    result[0x00B76568] = offsets[0x00B765F0] - 132
    for address, _ in run[3:14]:
        result[address] -= 128
    return result


def wol_opponent_slots(offsets, widths):
    """Reunite the two words surrounding g_MatchOpponent before g_PingQueue."""
    run = (
        (0x00B76AC0, 4), (0x00B76954, 4), (0x00B76AC8, 4), (0x00B76960, 16),
        (0x00B76970, 12), (0x00B77A8C, 4), (0x00B76980, 16), (0x00B76990, 56),
        (0x00B769C8, 248), (0x00B76AC4, 4), (0x00B76AEC, 4), (0x00B76AD0, 16),
    )
    if not wol_run_matches(offsets, widths, run) or offsets[0x00B76AC4] % 8:
        return offsets
    # Retain the spacing from COORD_NONE through the WDT server. Moving
    # this entire run back one aligned slot leaves room for the guard and
    # the first word. The disconnects column frees the slot for the second.
    result = offsets.copy()
    for address, _ in run[3:9]:
        result[address] -= 8
    opponent = offsets[0x00B76AC4]
    result[0x00B76954] = opponent - 8
    result[0x00B76AC0] = opponent - 4
    result[0x00B76AC8] = opponent + 4
    result[0x00B76AEC] = offsets[0x00B76AC0]
    # Restore the neighbours of the WDT timer, channel text and filter mode.
    pairs = (
        (0x00B76474, 0x00B76478, 0x00B76604),
        (0x00B76E34, 0x00B76E28, 0x00B7778C),
        (0x00B77E44, 0x00B77E48, 0x00B77DF4),
    )
    return pair_slots(result, widths, pairs, 18604)


def wol_channel_slots(offsets, widths):
    """Restore the word immediately preceding IsChannelCreator and LanguageCode."""
    if (offsets.get(0x00B77E48) != 17632 or offsets.get(0x00B77E08) != 18592
            or offsets.get(0x00B77E4C) != 18596 or offsets.get(0x00B77E50) != 18600
            or widths.get(0x00B77E50) != 4):
        return offsets
    return pair_slots(offsets, widths, ((0x00B77E48, 0x00B77E4C, 0x00B77E08),), 18604)


def order_groups(raw, entries, run):
    """Move whole alignment groups, including their existing internal padding."""
    start, end, first, *last = run
    machine, _, _, table, _, optional = struct.unpack_from("<HHIIIH", raw)
    if machine != I386 or optional:
        return raw
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(sections) != 1:
        return raw
    section, = sections
    compact = run == RUNS["txtlabel2.obj"] and len(section.data) == 916
    if compact:
        start, end, first, *last = (0, 912, 0x00B0FAE0, 0x00B0FAC4)
    fixed = {}
    wol = run == RUNS["wonline.obj"]
    if wol:
        size = len(section.data)
        if size not in (18604, 18596):
            return raw
        end = size - 916
        fixed = wol_groups(size)
    if run == RUNS["ownrdraw.obj"] and len(section.data) == 12218:
        start, end, first, *last = OWNER_RUN
        fixed = OWNER_FIXED
    elif run == RUNS["txtlabel2.obj"] and len(section.data) == 924:
        # With the two button shapes present, include the adjacent palette
        # groups but keep CELL_SLOPE_ANGLE in its original aligned slot.
        start, first = 744, 0x00B0FD00
        fixed = {896: ((0x00B0FA58, 8),)}
    alignment = section_alignment(raw, section.number)
    header = 20 + 40 * (section.number - 1)
    if (not section.flags & 0x80 or section.relocs or struct.unpack_from("<I", raw, header + 20)[0]
            or not 0 <= start < end <= len(section.data) or start % alignment or end % alignment):
        return raw
    symbols = [s for s in obj.symbols if s.section == section.number]
    definitions = [s.index for s in symbols if s.name == ".bss"]
    if len(definitions) != 1 or any(r.symbol == definitions[0] for s in obj.sections for r in s.relocs):
        return raw
    slots = sorted((s for s in symbols if s.name != ".bss"), key=lambda s: s.value)
    boundaries = {s.value for s in slots} | {len(section.data)}
    if start not in boundaries or end not in boundaries or len(boundaries) != len(slots) + 1:
        return raw

    bindings = {name: (va, width) for va, width, name in entries}
    if len(bindings) != len(entries):
        return raw
    groups = []
    ranges = []
    for symbol, limit in zip(slots, [s.value for s in slots[1:]] + [len(section.data)]):
        if not start <= symbol.value < end:
            continue
        address, width = bindings.get(normal_name(symbol.name), (0, 0))
        if symbol.storage not in (CLASS_STATIC, STORAGE_EXTERNAL) or symbol.type:
            return raw
        if not address:
            if not (wol and symbol.name == WOL_OLE and symbol.value == max(fixed) + 12):
                return raw
        elif not 0 < width <= limit - symbol.value:
            return raw
        elif wol and not 0x00B73680 <= address < 0x00B77EB0 and address not in (
                0x00B78608, 0x00B785C0, 0x00B78600):
            return raw
        else:
            ranges.append((address, address + width))
        if symbol.value % alignment == 0:
            groups.append([])
        groups[-1].append((address, symbol, limit - symbol.value))
    if not groups or groups[0][0][0] != first or groups[-1][-1][0] not in last:
        return raw
    ranges.sort()
    if any(stop > following for (_, stop), (following, _) in zip(ranges, ranges[1:])):
        return raw

    if fixed:
        groups = fit_groups(groups, fixed, start, end)
    elif not compact:
        groups.sort(key=lambda items: min(va for va, _, _ in items))
    if run in GEOMETRY_RUNS.values():
        # Both blocks already start with the adjacent CELL_LEPTON_DIAG and
        # RAD_60 slots. Continue in CD order from this pair and put the
        # earlier RAD_90 and rectangle groups at the end of the block.
        prefix = [(s.name, s.value, bindings.get(s.name)) for s in slots if s.value < 16]
        if (alignment != 8 or end != len(section.data)
                or prefix != [("_CELL_LEPTON_DIAG", 0, (first, 8)), ("_RAD_60", 8, (first + 8, 8))]
                or groups[0][0][1].name != "_RAD_90" or groups[0][0][0] != first - 32):
            return raw
        split = next(i for i, group in enumerate(groups) if group[0][0] == first)
        groups = groups[split:] + groups[:split]
    result = bytearray(raw)
    cursor = start
    for group in groups:
        for _, symbol, size in group:
            struct.pack_into("<I", result, table + 18 * symbol.index + 8, cursor)
            cursor += size
    # In Walk and WDT the CD places CELL_LEPTON_DIAG directly before
    # RAD_60. Their eight-byte slots are outside the central geometry run.
    if (len(section.data) == 128 and alignment == 8 and (start, end) == (24, 88)
            and any(run == spec for name, spec in RUNS.items()
                    if name == "walk.obj" or name.startswith("wdt"))):
        outer = [s for s in slots if s.value < 16 or 88 <= s.value < 96]
        if ([(s.value, s.name) for s in outer] == [(0, "_RAD_45"), (8, "_RAD_60"),
                                                   (88, "_CELL_LEPTON_DIAG")]
                and {16, 96} <= boundaries
                and all(s.storage in (CLASS_STATIC, STORAGE_EXTERNAL) and not s.type for s in outer)
                and [bindings.get(s.name) for s in outer] == [(first + 8, 8), (first - 32, 8),
                                                              (first - 40, 8)]):
            struct.pack_into("<I", result, table + 18 * outer[0].index + 8, 88)
            struct.pack_into("<I", result, table + 18 * outer[2].index + 8, 0)
    pairs = ()
    if groups and wol and len(section.data) == 18604:
        pairs = WOL_PAIRS
    elif groups and run == RUNS["txtlabel2.obj"] and len(section.data) == 924:
        pairs = TXTLABEL_PAIRS
    expanded = groups and run == FINAL_RUNS["txtlabel2.obj"] and len(section.data) == 924
    if pairs or expanded or compact:
        fields = {}
        widths = {}
        for symbol in slots:
            address, width = bindings.get(normal_name(symbol.name), (0, 0))
            if address in fields or symbol.storage not in (CLASS_STATIC, STORAGE_EXTERNAL) or symbol.type:
                return bytes(result)
            fields[address] = table + 18 * symbol.index + 8
            widths[address] = width
        offsets = {a: struct.unpack_from("<I", result, pos)[0] for a, pos in fields.items()}
        if compact:
            offsets = compact_txtlabel_slots(offsets, widths)
        elif expanded:
            offsets = txtlabel_slots(offsets, widths)
        else:
            offsets = pair_slots(offsets, widths, pairs, len(section.data))
            if wol:
                offsets = wol_channel_slots(offsets, widths)
                offsets = wol_clan_slots(offsets, widths)
                offsets = wol_opponent_slots(offsets, widths)
        for address, value in offsets.items():
            struct.pack_into("<I", result, fields[address], value)
    return bytes(result)


# In the WOL layout with the two-byte flag at 1160, the timer
# starts at 1552 or 1848. Neither set of intervals moves the timer,
# its guard or the unbound OLE initializer.
WOL_EARLY_TIMER_RUNS = (
    (1160, 1464, 0x00B77E26, 0x00B76530),
    (10000, 10840, 0x00B73E3C, 0x00B76470),
    (11128, 12000, 0x00B77DBC, 0x00B77CE8),
    (12072, 13608, 0x00B77E70, 0x00B73B34),
)
WOL_LATE_TIMER_RUNS = (
    (1168, 1768, 0x00B73AE8, 0x00B77A8C),
    (1936, 10280, 0x00B73BD8, 0x00B73E44),
    (10352, 11424, 0x00B766BC, 0x00B76904),
    (12072, 13608, 0x00B77E70, 0x00B73B34),
)


def order_wol_flag_runs(raw, entries, runs):
    """Require all four intervals of the alternate WOL layout."""
    ordered = raw
    for run in runs:
        updated = order_groups(ordered, entries, run)
        if updated == ordered:
            return raw
        ordered = updated
    return ordered


def stage(objects, out, by_owner):
    """Leave already restored blocks and ambiguous owners alone."""
    counts = Counter(path.name for path in objects)
    directory = out / "retail-bss"
    result = []
    for path in objects:
        run = RUNS.get(path.name)
        if run and counts[path.name] == 1 and not path.is_relative_to(directory):
            raw = path.read_bytes()
            ordered = order_groups(raw, by_owner[path.name], run)
            if ordered == raw and path.name == "wonline.obj":
                for runs in (WOL_EARLY_TIMER_RUNS, WOL_LATE_TIMER_RUNS):
                    ordered = order_wol_flag_runs(raw, by_owner[path.name], runs)
                    if ordered != raw:
                        break
            if ordered != raw and path.name in ADDITIONAL_RUNS:
                ordered = order_groups(ordered, by_owner[path.name], ADDITIONAL_RUNS[path.name])
            if ordered != raw and path.name in FINAL_RUNS:
                ordered = order_groups(ordered, by_owner[path.name], FINAL_RUNS[path.name])
            if ordered != raw:
                path = out / "retail-bss-groups" / path.name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(ordered)
        result.append(path)
    return result
