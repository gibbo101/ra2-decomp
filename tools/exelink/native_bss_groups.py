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
    "conquer.obj": (32, 152, 0x0089E930, 0x0089E990),
    "const.obj": (0, 608, 0x0089EBF8, 0x0089EC08),
    "cpoint.obj": (24, 120, 0x0089F7A8, 0x0089F790),
    "crate.obj": (24, 120, 0x0089F828, 0x0089F810),
    "delay.obj": (24, 88, 0x008A0100, 0x008A00F0),
    "disklaser.obj": (176, 240, 0x008A0260, 0x008A0250),
    "drive.obj": (24, 88, 0x008A07A0, 0x008A0790),
    "droppod.obj": (24, 88, 0x008A0830, 0x008A0820),
    "dsurface.obj": (16, 1136, 0x008A0928, 0x008A009C),
    "empulse.obj": (64, 160, 0x008A3890, 0x008A38B0),
    "enviro.obj": (0, 128, 0x008A3950, 0x008A38E0),
    "facing.obj": (0, 65648, 0x008B3A50, 0x008B3A60),
    "gdlgsupp.obj": (344, 400, 0x008B40A0, 0x008B40A8),
    "gscreen.obj": (0, 48, 0x00A8EF28, 0x00A8EEE0),
    "house.obj": (40, 248, 0x00A8EFE0, 0x00A8F038),
    "infatype.obj": (24, 128, 0x00A8F298, 0x00A8F278),
    "init.obj": (8, 464, 0x00A8F5A0, 0x00B77E18),
    "ion.obj": (64, 272, 0x00A9FAA0, 0x00A9FA78),
    "ipxaddr.obj": (16, 928, 0x00AA0368, 0x00AA047C),
    "ipxgconn.obj": (0, 112, 0x00AA0600, 0x00AA0610),
    "logic.obj": (0, 128, 0x00ABCD10, 0x00ABCD20),
    "mainloop.obj": (0, 152, 0x00ABCDC8, 0x00ABCD48),
    "map2.obj": (24, 120, 0x00ABDED8, 0x00ABDEC0),
    "map3.obj": (24, 120, 0x00ABDF58, 0x00ABDF40),
    "mapgen.obj": (40, 3504, 0x00ABE328, 0x00ABED40),
    "mapsel.obj": (8, 120, 0x00ABED80, 0x00ABED88),
    "mech.obj": (8, 120, 0x00ABEE00, 0x00ABEE08),
    "milsectmr.obj": (8, 120, 0x00ABEE80, 0x00ABEE88),
    "missile.obj": (24, 120, 0x00ABEF20, 0x00ABEF08),
    "mission.obj": (24, 120, 0x00ABEFA0, 0x00ABEF88),
    "modemgst.obj": (24, 120, 0x00ABF058, 0x00ABF040),
    "modemhst.obj": (0, 128, 0x00ABF0E0, 0x00ABF0C0),
    "mouse.obj": (0, 120, 0x00ABF2B0, 0x00ABF294),
    "mpcoop.obj": (24, 104, 0x00ABF460, 0x00ABF490),
    "mpfreeforall.obj": (24, 120, 0x00ABF4E8, 0x00ABF4D0),
    "mpmegawealth.obj": (24, 120, 0x00ABF920, 0x00ABF908),
    "mpsiege.obj": (24, 120, 0x00ABFA48, 0x00ABFA30),
    "mpsiegeteam.obj": (24, 120, 0x00ABFAC8, 0x00ABFAB0),
    "mpunholyalliance.obj": (24, 120, 0x00ABFB50, 0x00ABFB38),
    "msglist.obj": (24, 120, 0x00ABFC58, 0x00ABFC40),
    "multiplayerteam.obj": (24, 96, 0x00ABFE20, 0x00ABFDF8),
    "multiplayerteam2.obj": (8, 88, 0x00ABFE80, 0x00ABFE90),
    "netdlg.obj": (24, 96, 0x00ABFF38, 0x00ABFF10),
    "nullmgr.obj": (8, 168, 0x00AC12F0, 0x00AC1300),
    "objtype.obj": (0, 80, 0x00AC1440, 0x00AC13D8),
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
    "rocket2.obj": (1136, 1160, 0x00B05328, 0x00B052F0),
    "rules.obj": (0, 64, 0x00B05388, 0x00B05390),
    "saveload.obj": (64, 88, 0x00B05430, 0x00B053F8),
    "scenario.obj": (16, 144, 0x00B05440, 0x00B05470),
    "sidebar.obj": (32, 328, 0x00B0B4E8, 0x00B0B310),
    "startup.obj": (0, 160, 0x00B0BCB8, 0x00B0BC88),
    "tab.obj": (0, 3048, 0x00B0C1AC, 0x00B0C1B8, 0x00B0CB70),
    "tactical.obj": (6032, 6112, 0x00B0CD58, 0x00B0CE20),
    "techno.obj": (208, 264, 0x00B0EA90, 0x00B0EB34),
    "tracker.obj": (0, 416, 0x00B0F6F0, 0x00B0F670),
    "txtlabel2.obj": (800, 920, 0x00B0FC44, 0x00B0FAC4),
    "uicmnds.obj": (0, 256, 0x00B0FE28, 0x00B0FE08),
    "unit.obj": (0, 304, 0x00B1D000, 0x00B1D0B8),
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
    "empulse.obj": (8, 32, 0x008A3888, 0x008A3820),
    "gdlgsupp.obj": (0, 344, 0x008B4098, 0x008B3F30),
    "gscreen.obj": (32, 152, 0x00A8EF20, 0x00A8EF54),
    "house.obj": (0, 80, 0x00A8EF78, 0x00A8EF68),
    "infatype.obj": (8, 56, 0x00A8F270, 0x00A8F268),
    "init.obj": (424, 728, 0x00A8F7AD, 0x00A8F654),
    "ion.obj": (24, 176, 0x00A9FA08, 0x00A9FA40),
    "logic.obj": (112, 144, 0x00ABCD3C, 0x00ABCD38),
    "mapgen.obj": (0, 3448, 0x00ABECD8, 0x00ABECF4),
    "mpfreeforall.obj": (0, 88, 0x00ABF4F0, 0x00ABF4E8),
    "mpmegawealth.obj": (0, 88, 0x00ABF928, 0x00ABF920),
    "mpsiege.obj": (0, 88, 0x00ABFA50, 0x00ABFA48),
    "mpsiegeteam.obj": (0, 88, 0x00ABFAD0, 0x00ABFAC8),
    "mpunholyalliance.obj": (0, 88, 0x00ABFB58, 0x00ABFB50),
    "options.obj": (0, 72, 0x00AC14E0, 0x00AC14D8),
    # Two mixed color pairs precede the SubclassProcs dictionary when
    # the side and close button pointers still belong to OwnerDraw.
    "ownrdraw.obj": (12144, 12216, 0x00AC1AF8, 0x00AC18C0),
    "radar.obj": (184, 368, 0x00B04A00, 0x00B048F0),
    "reinf.obj": (8, 128, 0x00B04C48, 0x00B04C98),
    "rocket.obj": (8, 128, 0x00B04E28, 0x00B04E78),
    "rules.obj": (64, 88, 0x00B053A8, 0x00B05370),
    "sidebar.obj": (456, 1056, 0x00B0B518, 0x00B07DE0),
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


# The two locale dictionaries can precede the channel globals or already
# sit beside them. The first Wstring in the lookup run identifies each form.
LOCALE_RUNS = {
    11496: (1336, 13488, 0x00B76530, 0x00B77A94),
    11528: (1632, 13496, 0x00B76530, 0x00B77A94),
    12816: (1632, 13496, 0x00B76530, 0x00B77A94),
    12936: (12512, 13216, 0x00B7617C, 0x00B76AEC),
    12928: (12536, 13216, 0x00B76460, 0x00B76AC0),
}
LOCALE_GROUPS = (
    (0x00B765EC, 8), (0x00B765F0, 8), (0x00B765F8, 16), (0x00B76608, 56),
    (0x00B76640, 56), (0x00B76678, 8), (0x00B76680, 56), (0x00B766BC, 8),
)


OWNER_CACHE_RUN = (1680, 12226, 0xAC1CA0, 0xAC48BC)


def owner_cache_groups(groups, bindings):
    """Restore the edit buffer and surface cache runs within their existing footprint."""
    incoming = (
        (0xAC1CA0, 8), (0xAC1CAC, 4), (0xAC48D0, 4), (0xAC1CB0, 4), (0xAC4620, 4),
        (0xAC1DD8, 4), (0xAC1DF0, 4), (0xAC1DE0, 16), (0xAC1DF8, 12),
        (0xAC48E8, 4), (0xAC1E04, 10240), (0xAC4604, 4), (0xB0FACC, 4),
        (0xAC4618, 4), (0xAC48A8, 4), (0xAC48C4, 4), (0xAC4628, 4), (0xAC4838, 8),
        (0xAC4848, 56), (0xAC4888, 12), (0xAC48DC, 4), (0xAC48CC, 4), (0xAC4894, 4),
        (0xAC489C, 4), (0xB0F9EC, 4), (0xAC48A0, 8), (0xAC48C8, 4), (0xAC48D8, 4),
        (0xAC48D4, 4), (0xAC48B4, 4), (0xAC48C0, 4), (0xAC48B0, 4), (0xAC184C, 4),
        (0xAC18C0, 56), (0xAC1AF8, 4), (0xAC4624, 4), (0xAC48AC, 4),
        (0xAC48B8, 2), (0xAC48BA, 2), (0xAC48BC, 2),
    )
    items = [item for group in groups for item in group]
    if tuple(bindings[normal_name(sym.name)] for _, sym, _ in items) != incoming:
        return []
    symbols = {}
    for (va, sym, slot), (_, width) in zip(items, incoming):
        if slot != width + (4 if va in (0xAC1DF8, 0xAC1E04, 0xAC48D4) else 0):
            return []
        symbols[va] = sym, width

    # Keep the three 16-bit masks between the surface count and the ComboDrop
    # handles; the two button shapes stay just before the SubclassProcs dictionary.
    order = (
        0xAC1CA0, 0xAC1CAC, 0xAC1CB0, 0xAC1DD8, 0xAC1DE0, 0xAC1DF0, 0xAC1DF8,
        0xAC1E04, 0xAC4604, 0xAC4838, 0xAC4848, 0xAC4618, 0xAC4620, 0xAC4888,
        0xAC4894, 0xAC4628, 0xAC489C, 0xAC48A0, 0xAC48A8, 0xAC48AC, 0xAC48B0,
        0xAC48B4, 0xAC48B8, 0xAC48BA, 0xAC48BC, 0xAC48C0, 0xAC48C4, 0xAC48C8,
        0xAC48CC, 0xAC48D0, 0xAC48D4, 0xAC48D8, 0xAC48DC, 0xB0F9EC, 0xB0FACC,
        0xAC18C0, 0xAC1AF8, 0xAC4624, 0xAC184C, 0xAC48E8,
    )
    # Align the window array, COORD_NONE and the first handle. The last
    # flag ends two bytes before the unchanged end of the section.
    gaps = {0xAC1DD8: 4, 0xAC1DF0: 4, 0xAC48BC: 2}
    result = []
    for va in order:
        sym, width = symbols[va]
        result.append((va, sym, width + gaps.get(va, 0)))
    return [result] if sum(size for _, _, size in result) + 2 == OWNER_CACHE_RUN[1] - OWNER_CACHE_RUN[0] else []


def channel_groups(groups):
    """Join the channel list to its locale dictionary and the following clan array."""
    # The full WOL pass groups the server index with the 132-byte clan name array. On the CD
    # the array follows the locale dictionary and ends at the first Wstring.
    prefix = (
        ((0x00B76460, 8),),
        ((0x00B76468, 4), (0x00B76568, 132)),
        ((0x00B7646C, 4), (0x00B76604, 4)),
        ((0x00B76478, 12), (0x00B766B8, 4)),
        ((0x00B76488, 136),),
        ((0x00B76510, 12), (0x00B778D0, 4)),
        ((0x00B76520, 12), (0x00B768F8, 4)),
        ((0x00B76530, 56),),
        ((0x00B765EC, 4), (0x00B768FC, 4)),
    )
    if tuple(tuple((va, width) for va, _, width in group)
             for group in groups[:len(prefix)]) != prefix:
        return []
    server, clan = groups[1]
    poll, request = groups[2]
    name, column = groups[8]
    # The three new groups all begin on an eight-byte boundary. The
    # Wstring follows the array at its four-byte-aligned CD offset.
    return [groups[0], [server, poll], [request, column], *groups[3:8], [clan, name]]


def complete_channel(groups, start, end):
    """Reunite the two channel groups left just beyond the fallback run."""
    # Bring the slope and sound list back into the channel run. Preserve the
    # columns, detached guard, OLE initializer and final counter pair.
    by_offset = {group[0][1].value: group for group in groups}
    if not {12872, 13000, 13008, 15216, 15224, 15232, 15248, 17688} <= by_offset.keys():
        return []
    channel = [group for pos, group in by_offset.items()
               if pos < 12872 or pos == 13000 or 15224 <= pos < 15248]
    prefix = channel_groups(sorted(channel, key=lambda group: group[0][0]))
    if not prefix or len(prefix) != len(channel):
        return []
    retained = {pos: group for pos, group in by_offset.items() if 13008 <= pos < 15216 or 15248 <= pos < 17688}
    cursor = 13008
    for group in reversed(prefix):
        cursor -= sum(size for _, _, size in group)
        retained[cursor] = group
    # Use the queue origin to place the server vector beside the refresh
    # timer. Fit the clan and owner records before the small groups.
    remaining = {pos: group for pos, group in by_offset.items()
                 if 12872 <= pos < 13000 or pos == 15216 or pos >= 17688}
    for pos, va, size in ((12984, 0x00B778D8, 16), (17800, 0x00B778C8, 8)):
        group = remaining.pop(pos, [])
        if len(group) != 1 or group[0][0] != va or group[0][2] != size:
            return []
        retained[12800 + va - 0x00B76520] = group
    displaced = list(remaining.values())
    displaced.sort(key=lambda group: -sum(size for _, _, size in group))
    return pack_groups(displaced, retained, start, end)


def locale_groups(groups, start, end, source):
    """Keep the locale queue and its dictionaries together in the channel interval."""
    # Use the channel fallback's queue slot as the origin for CD spacing.
    offsets = {va: (12800 + ((va - 0x00B76520) & -8), size) for va, size in LOCALE_GROUPS}
    if source == 12936:
        return compact_channel_groups(groups)
    if source == 12928:
        prefix = channel_groups(groups)
        if not prefix:
            return []
        groups = prefix + groups[len(prefix):]
        # The clan array carries the Wstring that heads the lookup run in the
        # other forms. Its replacement groups span 400 bytes.
        del offsets[0x00B765EC]
        cursor = offsets[0x00B765F0][0]
        for group in reversed(prefix):
            size = sum(width for _, _, width in group)
            cursor -= size
            offsets[group[0][0]] = cursor, size
    else:
        offsets[0x00B76520] = 12800, 16
        offsets[0x00B76530] = 12816, 56
    first = min(offset for offset, _ in offsets.values())

    retained = {}
    pending = []
    for group in groups:
        address, symbol, _ = group[0]
        offset = symbol.value
        width = sum(size for _, _, size in group)
        if address in offsets:
            offset, expected = offsets.pop(address)
            if width != expected:
                return []
        elif offset + width > first:
            pending.append(group)
            continue
        if offset in retained:
            return []
        retained[offset] = group
    if offsets:
        return []
    # Fit the largest displaced groups first. Only the last interval
    # can accommodate the server or the current channel.
    pending.sort(key=lambda group: (-sum(size for _, _, size in group),
                                    min(va for va, _, _ in group)))
    return pack_groups(pending, retained, start, end)


WOL_USERS = (14192, 18592, 0x00B76B10, 0x00B77E28)
WOL_DETAILS = (15104, 18384, 0xB77E2C, 0xB7790C)


def user_groups(groups, start, end):
    """Use the channel queue as the origin for the compact WOL user records."""
    widths = {
        0xB76B10: 272, 0xB76E40: 2368, 0xB777B0: 112, 0xB77820: 16,
        0xB77830: 16, 0xB778C8: 8, 0xB778D8: 16, 0xB778E8: 8,
        0xB778F0: 8, 0xB77900: 16, 0xB779B0: 16, 0xB779C8: 8,
        0xB779E0: 16, 0xB77AC0: 8,
    }
    retained = {}
    pending = []
    for group in groups:
        va = group[0][0]
        if va not in widths:
            pending.append(group)
            continue
        if sum(size for _, _, size in group) != widths.pop(va):
            return []
        retained[12800 + va - 0xB76520] = group
    if widths:
        return []
    # Fit the two large buffers before the smaller residual groups.
    pending.sort(key=lambda group: (-sum(size for _, _, size in group), group[0][0]))
    return pack_groups(pending, retained, start, end)


def user_details(groups, bindings):
    """Restore the buddy and player-list records within the compact user run."""
    # The queue at offset 12800 establishes the same origin as user_groups.
    origin = 0xB76520 - 12800
    records = {
        0xB76E24: 4, 0xB76E28: 12, 0xB77790: 4, 0xB777A0: 12,
        0xB7782C: 4, 0xB77840: 128, 0xB778CC: 4, 0xB778F8: 4,
        0xB7790C: 32, 0xB7792C: 4, 0xB77930: 128,
        0xB779BC: 4, 0xB779C4: 4, 0xB779CC: 4, 0xB779DC: 4,
        0xB779F0: 4, 0xB779F4: 4,
    }
    # The squad name and clan array take the two open runs around the ladder dictionary;
    # the remaining counters fit between the selected buddy, lookup queue and server.
    pending = {
        0xB77DC8: (15128, 4), 0xB77E58: (15132, 4), 0xB77E30: (17504, 16),
        0xB77DCC: (17528, 4), 0xB77CD0: (17548, 4), 0xB77DC0: (17824, 1),
        0xB779D4: (18080, 4), 0xB779F8: (18096, 12),
        0xB77A04: (18136, 132), 0xB77A94: (18340, 44),
    }
    placed = {}
    for group in groups:
        for va, symbol, _ in group:
            width = bindings[normal_name(symbol.name)][1]
            if va in records:
                offset, expected = va - origin, records.pop(va)
            elif va in pending:
                offset, expected = pending.pop(va)
            else:
                offset, expected = symbol.value, width
            if width != expected or offset in placed:
                return []
            placed[offset] = va, symbol, width
    if records or pending:
        return []
    order = sorted(placed)
    result = []
    for start, end in zip(order, order[1:] + [WOL_DETAILS[1]]):
        va, symbol, width = placed[start]
        alignment = min(8, end & -end)
        if (start + width + alignment - 1) & -alignment != end:
            return []
        result.append((va, symbol, end - start))
    return [result]


def compact_channel_groups(groups):
    """Restore the channel and clan sequence in the 18,596-byte WOL block."""
    expected = (
        ((0xB7617C, 4), (0xB76568, 132)),
        ((0xB76184, 4), (0xB779D0, 4)),
        ((0xB76438, 4), (0xB76604, 4)),
        ((0xB76460, 8),),
        ((0xB76468, 4), (0xB766B8, 4)),
        ((0xB7646C, 4), (0xB768F8, 4)),
        ((0xB76470, 4), (0xB768FC, 4)),
        ((0xB76478, 12), (0xB76904, 4)),
        ((0xB76488, 136),),
        ((0xB76510, 12), (0xB778D0, 4)),
        ((0xB76520, 12), (0xB7690C, 4)),
        ((0xB76530, 56),),
        ((0xB765EC, 4), (0xB76910, 4)),
    )
    if (len(groups) != 22 or tuple(tuple((va, size) for va, _, size in group)
                                  for group in groups[:13]) != expected
            or tuple((group[0][0], sum(size for _, _, size in group))
                     for group in groups[13:]) != LOCALE_GROUPS[1:] + ((0xB768C0, 56), (0xB76900, 8))):
        return []
    # The clan array is paired with a request time in the object. On CD it
    # follows UserLocales and ends at the Wstring preceding the lookup queue.
    request, clan = groups[0]
    server, team = groups[4]
    poll, column = groups[5]
    name, flag = groups[12]
    return [groups[20], groups[2], [request, flag], groups[1], [team, column], groups[21],
            groups[3], [server, poll], *groups[6:12], [clan, name], *groups[13:20]]


WOL_PREFIX = (0, 12512, 0x00B736EC, 0x00B779C0)


def wol_prefix(groups, bindings):
    """Place the wait handles, buddy list and channel arrays through the readiness dialog."""
    # The compact channel queue places 0xB76520 at offset 12800. Use the same
    # origin here and leave the timer and detached kick message where VC6 put them.
    origin = 0xB76520 - 12800
    fixed = {0xB78608: (1552, 8), 0xB778F4: (1568, 4), 0xB785C0: (1572, 64)}
    runs = {
        0xB73680: 4, 0xB73684: 72, 0xB736CC: 32, 0xB736EC: 4, 0xB736F0: 4,
        0xB736F4: 4, 0xB736F8: 12, 0xB73704: 4, 0xB73708: 12,
        0xB73AA8: 12, 0xB73AB4: 4, 0xB73AB8: 4, 0xB73AC0: 8, 0xB73ACC: 4,
        0xB73AD0: 4, 0xB73AE0: 4, 0xB73AE4: 4, 0xB73AE8: 12, 0xB73AF8: 56,
        0xB73B30: 4, 0xB73B34: 128, 0xB73BB4: 32, 0xB73BD8: 12,
        0xB73DF8: 16, 0xB73E08: 4, 0xB73E10: 12, 0xB73E1C: 32, 0xB73E3C: 4, 0xB73E40: 4,
        0xB73E44: 8192, 0xB75E48: 8, 0xB75E50: 4, 0xB75E58: 260,
        0xB75F5C: 4, 0xB75F60: 8, 0xB75F68: 4,
    }
    retained = {}
    pending = []
    for group in groups:
        for va, symbol, slot in group:
            width = bindings[normal_name(symbol.name)][1]
            if va in fixed:
                if (symbol.value, width) != fixed.pop(va):
                    return []
                retained[symbol.value] = (va, symbol, width)
            elif va in runs:
                if width != runs.pop(va):
                    return []
                retained[va - origin] = (va, symbol, width)
            else:
                if not 0xB73680 <= va <= 0xB78620 or width not in (4, 8, 32, 64, 128, 256, 268, 512):
                    return []
                pending.append((va, symbol, width))
    if fixed or runs or sum(width for _, _, width in [*pending, *retained.values()]) != WOL_PREFIX[1] - 24:
        return []

    # Pack 512-byte arrays into the few intervals that can hold them before the
    # smaller records, preserving double alignment and the 24 bytes of slack.
    pending.sort(key=lambda item: (-item[2], item[0]))
    result = []
    cursor = 0
    for limit in [*sorted(retained), WOL_PREFIX[1]]:
        if cursor > limit:
            return []
        while cursor < limit:
            for i, (_, _, width) in enumerate(pending):
                if cursor + width <= limit and (width != 8 or cursor % 8 == 0):
                    result.append(pending.pop(i))
                    cursor += width
                    break
            else:
                if not result:
                    return []
                va, symbol, size = result[-1]
                result[-1] = (va, symbol, size + limit - cursor)
                cursor = limit
        if limit in retained:
            result.append(retained[limit])
            cursor += retained[limit][2]
    return [result] if not pending else []


def wol_groups(size):
    timer, guard = {18604: (1848, 13632), 18596: (1552, 13624)}[size]
    return {
        timer: ((0x00B78608, 8),),
        timer + 16: ((0x00B778F4, 4), (0x00B785C0, 64), (0x00B73684, 76)),
        guard: ((0x00B78600, 1), (0x00B76AF0, 3), (0x00B76AF4, 4)),
        guard + 8: ((0x00B76188, 12), (0, 4)),
    }


# In the 18604-byte layout, two different keys/timer positions can prevent
# the full WOL pass. The channel-list interval has the same boundaries in both.
WOL_CHANNEL_RUN = (11216, 15216, 0x00B76468, 0x00B73DF8)
WOL_CHANNEL_TAIL = (12504, 17976, 0x00B76468, 0x00B77A04)
WOL_CHANNEL_FIXED = {
    13448: ((0x00B77DE8, 4), (0x00B77A94, 44)),
    13632: ((0x00B78600, 1), (0x00B76AF0, 3), (0x00B76AF4, 4)),
    13640: ((0x00B76188, 12), (0, 4)),
    14928: ((0x00B73BE8, 268), (0x00B76E38, 4)),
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
    return pack_groups(pending, retained, start, end)


def pack_groups(pending, retained, start, end):
    result = []
    cursor = start
    for limit in [*sorted(retained), end]:
        if cursor > limit:
            return []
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


OWNER_DIALOG_RUN = (0, 1680, 0x00AC4830, 0x00AC1BA0)


def owner_dialog_groups(groups, bindings):
    """Recover the dialog procedure dictionary and the following SysTab caption run."""
    # Keep the wide SysTab buffer, tooltip and control messages in their own groups.
    retained = [group for group in groups if 24 <= group[0][1].value < 928]
    if not retained or retained[0][0][1].value != 24 or sum(w for g in retained for _, _, w in g) != 904:
        return []
    moving = [item for group in groups if group not in retained for item in group]
    expected = (
        (0xAC4830, 8), (0xAC1B88, 8), (0xAC1898, 8),
        (0xAC1CA8, 4), (0xAC1890, 4), (0xAC18A0, 4), (0xAC18A4, 4), (0xAC4880, 4),
        (0xAC18F8, 512), (0xAC1B00, 56), (0xAC1B40, 8), (0xAC1B48, 56),
        (0xAC1B90, 4), (0xAC4898, 4), (0xAC1CB4, 4), (0xAC1B94, 4),
        (0xAC4608, 4), (0xAC1B98, 4), (0xAC1B9C, 4), (0xAC1BA0, 64),
    )
    if tuple(bindings[normal_name(sym.name)] for _, sym, _ in moving) != expected:
        return []
    # The brush and the ComboDrop guard shed their alignment tails before the
    # adjacent colors. RAD_90 and RAD_45 still need eight-byte alignment.
    ordered = []
    for va, symbol, slot in moving:
        width = bindings[normal_name(symbol.name)][1]
        if slot != (8 if va in (0xAC18A0, 0xAC1B9C) else width):
            return []
        ordered.append((va, symbol, 8 if va in (0xAC1890, 0xAC4608) else width))

    # The compiled Dialogs reaches into CELL_LEPTON_DIAG's space. Keep that
    # double in the aligned gap between DialogProcs and RAD_60.
    ordered.sort(key=lambda item: item[0])
    ordered[6], ordered[7] = ordered[7], ordered[6]
    return [ordered[:4], *retained, ordered[4:]]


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


def tracker_groups(groups):
    """Keep ObjectsToDelete and ObjectPtrTracker in place and restore the run between them."""
    if len(groups) != 25 or any(len(group) != 1 for group in groups):
        return []
    ordered = sorted(groups, key=lambda group: group[0][0])
    # The first 22 compiled slots have the CD spacing. CELL_CENTER_COORD
    # and BRIDGE_LEPTON_HEIGHT each have four extra bytes of alignment.
    cursor = 0x00B0F5B8
    for group in ordered[:22]:
        address, _, size = group[0]
        if address != cursor:
            return []
        cursor += size
    if (cursor != 0x00B0F738 or ordered[6][0][0] != 0x00B0F630
            or ordered[11][0][0] != 0x00B0F688 or ordered[13][0][0] != 0x00B0F698
            or ordered[21][0][0] != 0x00B0F720
            or [(g[0][0], g[0][2]) for g in ordered[22:]] != [
                (0x00B0F738, 16), (0x00B0F744, 8), (0x00B0F748, 8)]):
        return []
    # Keep the RAD_60 through ObjectPtrTracker span together at +120.
    # The CELL_NONE through AbstractTypePtrTracker span follows it.
    return ordered[:6] + ordered[11:22] + ordered[6:11] + ordered[22:]


def order_groups(raw, entries, run, retained=None):
    """Move whole alignment groups, including their existing internal padding."""
    if run is not LOCALE_RUNS:
        start, end, first, *last = run
    machine, _, _, table, _, optional = struct.unpack_from("<HHIIIH", raw)
    if machine != I386 or optional:
        return raw
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(sections) != 1:
        return raw
    section, = sections
    fixed = retained or {}
    wol = run == RUNS["wonline.obj"]
    tail = run == WOL_CHANNEL_TAIL
    channel = run == WOL_CHANNEL_RUN or tail
    if channel:
        if len(section.data) != 18604:
            return raw
        fixed = WOL_CHANNEL_FIXED
    elif wol:
        size = len(section.data)
        if size not in (18604, 18596):
            return raw
        end = size - 916
        fixed = wol_groups(size)
    if run == RUNS["tactical.obj"] and len(section.data) == 6416:
        # Keep DirtyAreas in its compiled slot when Tab cannot absorb the alignment change.
        start, end, first, *last = 6064, 6400, 0x00B0CD59, 0x00B0E63C
    elif run == RUNS["ownrdraw.obj"] and len(section.data) == 12218:
        start, end, first, *last = OWNER_RUN
        fixed = OWNER_FIXED
    elif run == RUNS["txtlabel2.obj"] and len(section.data) == 916:
        # The shorter layout keeps the two button shapes in OwnerDraw.
        # Order the mixed flag and palette groups before the radar shapes.
        start, end, first, *last = 232, 824, 0x00B0FCA7, 0x00B0FA20
    elif run == RUNS["txtlabel2.obj"] and len(section.data) == 924:
        # With the two button shapes present, include the adjacent palette
        # groups but keep CELL_SLOPE_ANGLE in its original aligned slot.
        start, first = 744, 0x00B0FD00
        fixed = {896: ((0x00B0FA58, 8),)}
    source = None
    if run in (WOL_USERS, WOL_DETAILS) and len(section.data) != 18596:
        return raw
    if run is LOCALE_RUNS:
        if len(section.data) not in (18596, 18604):
            return raw
        names = {name for va, width, name in entries if va == 0x00B765EC and width == 4}
        offsets = [s.value for s in obj.symbols if s.section == section.number
                   and normal_name(s.name) in names]
        if len(names) != 1 or len(offsets) != 1 or offsets[0] not in LOCALE_RUNS:
            return raw
        source, = offsets
        if (source == 12936) != (len(section.data) == 18596):
            return raw
        run = LOCALE_RUNS[source]
        start, end, first, *last = run
    alignment = section_alignment(raw, section.number)
    if (source is not None or tail) and alignment != 8:
        return raw
    header = 20 + 40 * (section.number - 1)
    if (not section.flags & 0x80 or section.relocs or struct.unpack_from("<I", raw, header + 20)[0]
            or not 0 <= start < end <= len(section.data) or start % alignment
            or (end % alignment and run != OWNER_CACHE_RUN)):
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
            if not (wol or channel) or symbol.name != WOL_OLE:
                return raw
            if symbol.value != (13652 if channel else max(fixed) + 12):
                return raw
        elif not 0 < width <= limit - symbol.value:
            return raw
        elif (wol or channel) and not 0x00B73680 <= address < 0x00B77EB0 and address not in (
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

    if run == OWNER_DIALOG_RUN:
        if alignment != 8 or len(section.data) != 12226:
            return raw
        groups = owner_dialog_groups(groups, bindings)
    elif source is not None:
        if any(va < 0x00B73680 or limit > 0x00B77EB0 for va, limit in ranges
               if va not in (0x00B78608, 0x00B785C0)):
            return raw
        prefix = {12928: 9, 12936: 13}.get(source, 0)
        if any(bindings[normal_name(symbol.name)][1] != size
               for group in groups[:prefix] for _, symbol, size in group):
            return raw
        groups = locale_groups(groups, start, end, source)
    elif tail:
        if any(bindings[normal_name(symbol.name)][1] != size
               for group in groups for _, symbol, size in group
               if symbol.value < 12872 or 15224 <= symbol.value < 15248
               or 13000 <= symbol.value < 13008):
            return raw
        groups = complete_channel(groups, start, end)
    elif not fixed and run in (WOL_USERS, WOL_DETAILS):
        if alignment != 8 or any(va < 0xB73680 or limit > 0xB77EB0 for va, limit in ranges):
            return raw
        groups = user_groups(groups, start, end) if run == WOL_USERS else user_details(groups, bindings)
    elif run == WOL_PREFIX:
        if alignment != 8 or len(section.data) != 18596:
            return raw
        groups = wol_prefix(groups, bindings)
    elif run == RUNS["tracker.obj"]:
        if alignment != 8 or len(section.data) != 420:
            return raw
        groups = tracker_groups(groups)
    elif fixed:
        groups = fit_groups(groups, fixed, start, end)
    elif run == OWNER_CACHE_RUN:
        if alignment != 8 or len(section.data) != 12226:
            return raw
        groups = owner_cache_groups(groups, bindings)
    else:
        groups.sort(key=lambda items: min(va for va, _, _ in items))
    result = bytearray(raw)
    cursor = start
    for group in groups:
        for _, symbol, size in group:
            struct.pack_into("<I", result, table + 18 * symbol.index + 8, cursor)
            cursor += size
    pairs = ()
    if groups and wol and len(section.data) == 18604:
        pairs = WOL_PAIRS
    elif groups and run == RUNS["txtlabel2.obj"] and len(section.data) == 924:
        pairs = TXTLABEL_PAIRS
    if pairs:
        fields = {}
        widths = {}
        for symbol in slots:
            address, width = bindings.get(normal_name(symbol.name), (0, 0))
            if address in fields or symbol.storage not in (CLASS_STATIC, STORAGE_EXTERNAL) or symbol.type:
                return bytes(result)
            fields[address] = table + 18 * symbol.index + 8
            widths[address] = width
        offsets = {a: struct.unpack_from("<I", result, pos)[0] for a, pos in fields.items()}
        for address, value in pair_slots(offsets, widths, pairs, len(section.data)).items():
            struct.pack_into("<I", result, fields[address], value)
    return bytes(result)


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
                ordered = order_groups(raw, by_owner[path.name], WOL_CHANNEL_RUN)
            if ordered != raw and path.name in ADDITIONAL_RUNS:
                ordered = order_groups(ordered, by_owner[path.name], ADDITIONAL_RUNS[path.name])
                if path.name == "ownrdraw.obj":
                    ordered = order_groups(ordered, by_owner[path.name], OWNER_DIALOG_RUN)
                if path.name == "sidebar.obj":
                    # The first pass ends inside the flag and counter groups; join their tail with the
                    # geometry and Waypoint groups just before the Background control.
                    ordered = order_groups(ordered, by_owner[path.name],
                                           (280, 456, 0x00B0B4F8, 0x00B0B408))
            if path.name == "ownrdraw.obj" and ordered != raw:
                ordered = order_groups(ordered, by_owner[path.name], OWNER_CACHE_RUN)
            if path.name == "wonline.obj":
                ordered = order_groups(ordered, by_owner[path.name], WOL_USERS)
                ordered = order_groups(ordered, by_owner[path.name], WOL_DETAILS)
                ordered = order_groups(ordered, by_owner[path.name], LOCALE_RUNS)
                ordered = order_groups(ordered, by_owner[path.name], WOL_PREFIX)
                ordered = order_groups(ordered, by_owner[path.name], WOL_CHANNEL_TAIL)
            if ordered != raw:
                path = out / "retail-bss-groups" / path.name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(ordered)
        result.append(path)
    return result
