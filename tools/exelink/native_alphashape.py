# SPDX-License-Identifier: MIT
"""Restore the two unnamed words following the tile mask and pool Bounce's scale with Anim."""

import struct

from coffgen import ALIGN, SCN_CNT_INITIALIZED_DATA, SCN_LNK_COMDAT, SCN_MEM_READ, ObjectWriter
from native_comdats import reorder
from native_readonly_literals import SHARED, compatible_owners, share
from place_reconstructed import Object


# The complete 1,828-byte run is identical in base RA2 at 0x0079B840.
# Neither word has a known direct reference or an established source name.
TILE_MASK = "_?tile_mask@?1??Draw_In_Area@AlphaShapeClass@@SIXABVPoint2D@@ABV?$TRect@H@@@Z@4QBEB"
VECTOR = "??_7?$DynamicVectorClass@PAVAlphaShapeClass@@@@6B@"
WORDS = struct.pack("<II", 254, 254)


def after_mask(raw, read_retail):
    obj = Object(raw)
    sections = [s for s in obj.coff.sections if s.name == ".rdata" and s.data]
    mask = [s for s in obj.coff.symbols if s.name == TILE_MASK and s.section > 0]
    vector = obj.externals.get(VECTOR)
    if len(mask) != 1 or not sections or not vector or vector.section <= mask[0].section:
        return None
    block = sections[0]
    if (block.number != mask[0].section or mask[0].value != 16 or block.relocs
            or len(block.data) != 16 + 1801 or block.flags & SCN_LNK_COMDAT
            or any(not s.flags & SCN_LNK_COMDAT for s in sections[1:])
            or block.data != read_retail(0x007E2B10, len(block.data))
            or WORDS != read_retail(0x007E322C, len(WORDS))):
        return None

    # An ordinary DWORD-aligned contribution. LINK supplies the alignment
    # between the end of the byte array and the first word.
    writer = ObjectWriter()
    flags = SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ | ALIGN[4]
    writer.sections.append((".rdata", flags, WORDS, [], False))
    donor = Object(writer.build())
    number = obj.add_data_section(donor, donor.coff.sections[0])
    group = [number, *(s.number for s in sections[1:])]
    added = obj.build()
    staged = reorder(added, Object(added).coff, [group])
    return staged if staged != added else None


def stage(paths, out, rows, read_retail):
    names = ("alphashp.obj", "anim.obj", "bounce.obj")
    selected = [p for p in paths if p.name in names]
    if tuple(p.name for p in selected) != names:
        return paths
    found = {p.name: p for p in selected}
    alpha = after_mask(found["alphashp.obj"].read_bytes(), read_retail)
    if alpha is None or not compatible_owners(paths, found, SHARED[:1]):
        return paths
    objects = {name: Object(found[name].read_bytes()) for name in names[1:]}
    starts = {row["symbol"]: row["address"] for row in rows}
    if not share(objects, SHARED[0], starts, read_retail):
        return paths

    directory = out / "alphashape-words"
    directory.mkdir(exist_ok=True)
    (directory / "alphashp.obj").write_bytes(alpha)
    for name, obj in objects.items():
        (directory / name).write_bytes(obj.build())
    return [directory / p.name if p.name in found else p for p in paths]
