# SPDX-License-Identifier: MIT
"""Restore Techno's 0.01f contribution and use IonBlast's range for link distance."""

import struct

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, REL_DIR32, SCN_LNK_COMDAT, rename_symbols
from native_readonly_literals import incoming, read_scalar, resize_readonly, scalar, verified_operand
from place_reconstructed import Object


HUNDREDTH = "__real@4@3ff8a3d70a0000000000"
LOCAL_HUNDREDTH = "_Techno_" + HUNDREDTH
HUNDREDTH_ADDRESS = 0x007F4E34
HUNDREDTH_USERS = ((0x006F47A0, 0x006F487C), (0x007087C0, 0x00708B00), (0x0070B280, 0x0070B3DF))
RANGE = "__real@8@40088000000000000000"
SHARED_RANGE = "_Techno_IonBlast_Range"
WAVE_RANGE = 0x007EC050


def stage(paths, out, rows, read_retail):
    members = [path for path in paths if path.name in ("ionblast.obj", "techno.obj")]
    if [path.name for path in members] != ["ionblast.obj", "techno.obj"]:
        return paths
    ion, techno = (Object(path.read_bytes()) for path in members)
    if SHARED_RANGE in ion.externals or SHARED_RANGE in techno.externals:
        return paths
    entries = {row["address"]: row["symbol"] for row in rows}
    starts = {row["symbol"]: row["address"] for row in rows}
    value = read_scalar(techno, RANGE, 8, WAVE_RANGE, read_retail)
    if value is None:
        return paths
    symbol, section, data = value
    if (data != struct.pack("<d", 512.0) or symbol.value or len(section.data) != 8
            or not section.flags & SCN_LNK_COMDAT
            or any(s.name != section.name and s.index != symbol.index for s in techno.coff.symbols
                   if s.section == section.number)):
        return paths
    site = verified_operand(techno, entries.get(0x00704E40), 0x0070510E, WAVE_RANGE, RANGE, starts, read_retail)
    if site is None or incoming(techno, RANGE) != {site}:
        return paths

    # All three uses in Techno address a different contribution from House's 0.01f.
    hundredth = read_scalar(techno, HUNDREDTH, 4, HUNDREDTH_ADDRESS, read_retail)
    if hundredth is None or LOCAL_HUNDREDTH in techno.externals:
        return paths
    local, contribution, payload = hundredth
    if (payload != struct.pack("<f", 0.01) or local.value or len(contribution.data) != 4
            or not contribution.flags & SCN_LNK_COMDAT
            or any(s.name != contribution.name and s.index != local.index for s in techno.coff.symbols
                   if s.section == contribution.number)):
        return paths
    uses = {verified_operand(techno, entries.get(start), address, HUNDREDTH_ADDRESS,
                             HUNDREDTH, starts, read_retail)
            for start, address in HUNDREDTH_USERS}
    if None in uses or len(uses) != len(HUNDREDTH_USERS) or uses != incoming(techno, HUNDREDTH):
        return paths

    ranges = [s for s in ion.coff.symbols if s.name == "_WaveRange" and s.storage == CLASS_STATIC]
    initializers = [s for s in ion.coff.symbols if s.name == entries.get(0x0053CA30) and s.section > 0]
    if len(ranges) != 1 or len(initializers) != 1 or scalar(ion, ranges[0], 8, WAVE_RANGE, read_retail) is None:
        return paths
    init = initializers[0]
    code = ion.coff.sections[init.section - 1]
    sites = {(code.number, i) for i, r in enumerate(code.relocs)
             if r.offset == init.value + 2 and r.symbol == ranges[0].index and r.type == REL_DIR32}
    if (len(sites) != 1 or sites != incoming(ion, "_WaveRange") or not code.is_code
            or code.data[init.value:init.value + 6] != b"\xdd\x05" + bytes(4)
            or read_retail(0x0053CA30, 6) != b"\xdd\x05" + struct.pack("<I", WAVE_RANGE)):
        return paths

    # Other modules may still use a separate 512.0 COMDAT.
    if not resize_readonly(techno, section, b"", True):
        return paths
    struct.pack_into("<Ih", techno.records[symbol.index], 8, 0, 0)
    ion.add_symbol(SHARED_RANGE, ranges[0].value, ranges[0].section, 0, CLASS_EXTERNAL)
    aliases = {HUNDREDTH: LOCAL_HUNDREDTH, RANGE: SHARED_RANGE}
    raw, count = rename_symbols(techno.build(), aliases, retarget=False, undefined=True)
    if count != len(aliases):
        return paths
    directory = out / "retail-shared-range"
    directory.mkdir(parents=True, exist_ok=True)
    (directory / "ionblast.obj").write_bytes(ion.build())
    (directory / "techno.obj").write_bytes(raw)
    return [directory / p.name if p in members else p for p in paths]
