# SPDX-License-Identifier: MIT
"""Restore the Techno and Unit float pool and the shared IonBlast range."""

import struct

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, REL_DIR32, SCN_LNK_COMDAT, rename_symbols
from native_readonly_literals import incoming, read_scalar, resize_readonly, scalar, verified_operand
from place_reconstructed import Object


HUNDREDTH = "__real@4@3ff8a3d70a0000000000"
TWO_HUNDREDTHS = "__real@4@3ff9a3d70a0000000000"
RANGE = "__real@8@40088000000000000000"
SHARED_RANGE = "_Techno_IonBlast_Range"
WAVE_RANGE = 0x007EC050
# (object, literal, retail storage, all code operands referencing that copy)
COPIES = (
    ("techno.obj", HUNDREDTH, 0x007F4E34,
     ((0x006F47A0, 0x006F487C), (0x007087C0, 0x00708B00), (0x0070B280, 0x0070B3DF))),
    ("techno.obj", TWO_HUNDREDTHS, 0x007F4E38, ((0x006F7CA0, 0x006F7D46),)),
    ("unit.obj", TWO_HUNDREDTHS, 0x007F4E38, ((0x00739EC0, 0x0073B063),)),
    ("techno.obj", RANGE, WAVE_RANGE, ((0x00704E40, 0x0070510E),)),
)


def stage(paths, out, rows, read_retail):
    names = ("ionblast.obj", "techno.obj", "unit.obj")
    members = [path for path in paths if path.name in names]
    if [path.name for path in members] != list(names):
        return paths
    objects = {path.name: Object(path.read_bytes()) for path in members}
    entries = {row["address"]: row["symbol"] for row in rows}
    starts = {row["symbol"]: row["address"] for row in rows}
    for owner, literal, target, operands in COPIES:
        obj = objects[owner]
        width = 8 if literal == RANGE else 4
        value = read_scalar(obj, literal, width, target, read_retail)
        if value is None:
            return paths
        symbol, section, _ = value
        if (symbol.value or len(section.data) != width or not section.flags & SCN_LNK_COMDAT
                or any(s.name != section.name and s.index != symbol.index for s in obj.coff.symbols
                       if s.section == section.number)):
            return paths
        expected = {verified_operand(obj, entries.get(start), site, target, literal, starts, read_retail)
                    for start, site in operands}
        if None in expected or len(expected) != len(operands) or expected != incoming(obj, literal):
            return paths

    ion = objects["ionblast.obj"]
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

    # A private key connects Draw_A_Link_To to the compiled IonBlast value.
    # Other objects can still use their own ordinary 512.0 COMDAT.
    techno = objects["techno.obj"]
    first, second = (techno.externals[name].section for name in (HUNDREDTH, TWO_HUNDREDTHS))
    if first >= second:
        return paths
    payload = b"".join(techno.coff.sections[n - 1].data for n in (first, second))
    if payload != read_retail(0x007F4E34, 8):
        return paths
    pooled = techno.externals[RANGE]
    if not resize_readonly(techno, techno.coff.sections[pooled.section - 1], b"", True):
        return paths
    struct.pack_into("<Ih", techno.records[pooled.index], 8, 0, 0)
    ion.add_symbol(SHARED_RANGE, ranges[0].value, ranges[0].section, 0, CLASS_EXTERNAL)
    directory = out / "retail-techno-literals"
    directory.mkdir(parents=True, exist_ok=True)
    for path in members:
        raw = objects[path.name].build()
        aliases = {literal: "_Techno_" + literal for owner, literal, _, _ in COPIES
                   if owner == path.name and literal != RANGE}
        if path.name == "techno.obj":
            aliases[RANGE] = SHARED_RANGE
        if aliases:
            raw, count = rename_symbols(raw, aliases, retarget=False, undefined=True)
            if count != len(aliases):
                raise ValueError("unexpected Techno float definitions")
        (directory / path.name).write_bytes(raw)
    return [directory / p.name if p in members else p for p in paths]
