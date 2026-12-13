# SPDX-License-Identifier: MIT
"""Stage Cell's facing tables and keep just the shared FOG.SHP payload."""

import struct

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, COMDAT_ANY, REL_DIR32, SCN_LNK_COMDAT
from native_rules_data import replace_section, section_symbols
from place_reconstructed import Object


FOG = "??_C@_07BIFH@FOG?4SHP?$AA@"
SHROUD = "??_C@_0L@HLOI@SHROUD?4SHP?$AA@"
RECALC = "?Recalc_Attributes@CellClass@@QAEXH@Z"
BOUNCE = "?Bounce_Direction@CellClass@@QBE?AW4FacingType@@ABVCoord@@@Z"
FACINGS = "_?_facings@?FK@?" + RECALC + "@4QBW4FacingType@@B"
LOOKUP = "_?facing_lookup@?1?" + BOUNCE + "@4QBW43@B"
LIMIT = "?DAT_007E4EB8@@3HB"
ARGS = "@CellClass@@QAEXABVPoint2D@@ABV?$TRect@H@@H@Z"
DRAW = "?Draw_Shroud_Or_Fog_Shape" + ARGS
DRAW_FOG = "?Draw_Fog_Shape" + ARGS


def _labels(obj, section, flags, expected):
    definition = obj.section_definition(section)
    aux = obj.records[definition.index + 1]
    labels = section_symbols(obj, section)
    if (section.flags != flags or section.relocs or obj.lines[section.number - 1]
            or struct.unpack_from("<IHH", aux) != (len(section.data), 0, 0)
            or aux[14] != (COMDAT_ANY if flags & SCN_LNK_COMDAT else 0)
            or any(r.symbol == definition.index for s in obj.coff.sections for r in s.relocs)
            or len(labels) != len(expected)
            or any(s.type or obj.extents[s.index] for s in labels.values())
            or {s.name: (s.value, s.storage) for s in labels.values()} != expected):
        raise ValueError("unexpected Cell contribution or labels")
    return {s.name: s for s in labels.values()}


def _references(obj, starts, read, symbols, private):
    # Bounce addresses the middle element of the 3x3 array. The A3 after
    # the first FOG reference has its own relocation, so check only its opcode.
    sites = (
        (RECALC, 0x0047D938, FACINGS, 0x0081CC20, 0, 2),
        (BOUNCE, 0x004848F1, LOOKUP, 0x0081CD4C, 16, 2),
        (DRAW, 0x0047F22D, LIMIT, 0x007E4EB8, 0, 2),
        (DRAW, 0x0047EFF2, SHROUD, 0x0081CE18, 0, 2),
        (DRAW, 0x0047F005, FOG, 0x0081CE10, 0, 1),
        (DRAW_FOG, 0x0047F25F, FOG, 0x0081CE10, 0, 2),
    )
    expected = set()
    for name, va, label, address, addend, suffix in sites:
        fn = obj.externals.get(name)
        if not fn or not 0 < fn.section <= len(obj.coff.sections) or name not in starts:
            raise ValueError("missing Cell reader")
        section = obj.coff.sections[fn.section - 1]
        off = fn.value + va - starts[name]
        if (not section.is_code or off < fn.value + 2 or off + 4 + suffix > len(section.data)
                or section.data[off:off + 4] != struct.pack("<I", addend)
                or read(va - 2, 6 + suffix) != section.data[off - 2:off]
                + struct.pack("<I", address + addend) + section.data[off + 4:off + 4 + suffix]):
            raise ValueError("unexpected Cell operand")
        expected.add((section.number, off, symbols[label].index))
    tracked = {s.index for s in symbols.values()}
    geometry = {symbols[k].index for k in ("_ISO_TILE_SIZE", "_ONE_RAD")}
    for section in obj.coff.sections:
        for r in section.relocs:
            if r.symbol == private.index:
                raise ValueError("private Cell fog literal still referenced")
            if r.symbol not in tracked:
                continue
            # The geometry pair and limit have CodeView section/offset records.
            if section.name.startswith(".debug$"):
                width = {10: 2, 11: 4}.get(r.type)
                if (not width or r.symbol not in geometry | {symbols[LIMIT].index}
                        or section.data[r.offset:r.offset + width] != bytes(width)):
                    raise ValueError("unexpected Cell debug reference")
                continue
            if r.type != REL_DIR32 or not section.is_code:
                raise ValueError("unexpected Cell relocation")
            if r.symbol in geometry:
                if section.data[r.offset:r.offset + 4] != bytes(4):
                    raise ValueError("unexpected Cell geometry addend")
                continue
            key = section.number, r.offset, r.symbol
            if key not in expected:
                raise ValueError("unexpected Cell reader")
            expected.remove(key)
    if expected:
        raise ValueError("missing Cell relocation")


def cell(raw, starts, read):
    """Require the staged C++ and MASM readers to share the writable FOG literal."""
    try:
        obj = Object(raw)
    except (IndexError, KeyError, struct.error) as exc:
        raise ValueError("invalid Cell object") from exc
    head, tail = [s for s in obj.coff.sections
                  if s.name == ".rdata" and s.data and not s.flags & SCN_LNK_COMDAT]
    host, = [s for s in obj.coff.sections if s.name == ".data" and s.data == b"FOG.SHP\0"]
    if (len(head.data) != 72 or tail.data != b"FOG.SHP\0SHROUD.SHP\0"
            or any(s.name == ".rdata" and s.data for s in obj.coff.sections[tail.number:])
            or head.data[:16] + head.data[68:] != read(0x007E4EA8, 20)
            or head.data[16:32] != read(0x0081CC20, 16)
            or head.data[32:68] != read(0x0081CD4C, 36)
            or tail.data != read(0x0081CE10, 19)):
        raise ValueError("unexpected Cell geometry, tables or filenames")
    labels = _labels(obj, head, 0x40400040, {
        "_ISO_TILE_SIZE": (0, CLASS_STATIC), "_ONE_RAD": (8, CLASS_STATIC),
        FACINGS: (16, CLASS_STATIC), LOOKUP: (32, CLASS_STATIC), LIMIT: (68, CLASS_EXTERNAL)})
    literals = _labels(obj, tail, 0x40300040, {FOG: (0, CLASS_STATIC), SHROUD: (8, CLASS_STATIC)})
    shared = _labels(obj, host, 0xC0301040, {FOG: (0, CLASS_EXTERNAL)})
    _references(obj, starts, read, {**labels, **literals, **shared}, literals[FOG])

    # Both tables precede SHROUD in writable retail storage. Keep the
    # three together at the read-only tail until that block can move.
    replace_section(obj, head, head.data[:16] + head.data[68:], [])
    replace_section(obj, tail, head.data[16:68] + tail.data[8:], [])
    for label, section, offset in ((labels[LIMIT], head, 16), (labels[FACINGS], tail, 0),
                                   (labels[LOOKUP], tail, 16), (literals[SHROUD], tail, 52),
                                   (literals[FOG], host, 0)):
        struct.pack_into("<Ih", obj.records[label.index], 8, offset, section.number)
    return obj.build()
