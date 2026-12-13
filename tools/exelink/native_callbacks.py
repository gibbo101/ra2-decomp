# SPDX-License-Identifier: MIT
"""Place audited grouped functions next to their retail neighbours."""

from hashlib import sha256
import json
from pathlib import Path
import struct
import sys

from coff import CoffObject
from coffgen import CLASS_STATIC, I386, REL_DIR32, REL_REL32, SCN_LNK_COMDAT, SCN_LNK_NRELOC_OVFL, read_symbols
from hybrid import Retail
import paths

OWNERDRAW = "src/ownrdraw.cpp"
WONLINE = "src/wonline.cpp"

OWNERDRAW_MOVES = ((0x0060A5B0, 0x0060AA50, 0x0060AA50),
                   (0x0060D540, 0x0060F320, 0x0060F320),
                   (0x006153E0, 0x006163A0, 0x006163A0),
                   (0x00618D40, 0x0061C690, 0x0061C690))
WONLINE_MOVES = ((0x0077E430, 0x0077E780, 0x0077E780),
                 (0x00789B60, 0x0078A470, 0x0078A470),
                 (0x0078F7F0, 0x00791AA0, 0x00791AA0),
                 (0x00791B10, 0x00792BE0, 0x00792BE0),
                 (0x00797C20, 0x00798140, 0x00798140),
                 (0x007A2330, 0x007A2600, 0x007A2600),
                 (0x007A5890, 0x007A70E0, 0x007A70E0),
                 (0x007AC4F0, 0x007AC500, None))

# The grouped code bytes and function boundaries were checked for direct transfers
# across these cuts, including the code beside each insertion point. The
# audited forms cover the grouped WinData and ColumnData definitions.
OWNERDRAW_AUDITED = {
    "d6d0d1074f08ecc4db69c27482ed61def7a9e5d8050452047154a6665d919636":
        "e9b0395e3ddc78577b6e5c46ce45b38d0afdee3547d332c5fa871b794550b906",
    "0a77ef86751b6fd8e5396b1ffe8dba8d5449f2f36d3063df06e2e29dd88e0a8c":
        "8085054cbc147e3809b4d27682fb3e151e08ff6700c31ae9f3f3fc48895d38e8",
    "d523da09dd85e841395128bde9a0950611ddc3c252008f7905a4f5948a88fba9":
        "e0c5322d13816211cfdbff16d7a78b162e2d6d66347a32f207a277aec336817a",
}


# Both compiler profiles agree on the original and CRT-staged grouped layouts.
# Init_WDT_Sounds moves with its following initializer as one contiguous span.
# The final callback precedes the first standalone COMDAT.
WONLINE_AUDITED = {
    "eef4d3f411bd20681a581263ce170426b080d6d963a86189fe4f2d28e6046096":
        "619663ae66e92341a963fb8a27fac9abdcdd9d0ee1117fc26c0093a7f5f348ea",
    "55b91226169826de7bc009e5605c02d499289d6ce554bf821832872ba26f0c57":
        "9687e449f7a7636b51afaf7d6bdf94841d5edc17bf9eb80f6cec12e78f91892b",
}

LAYOUTS = {
    OWNERDRAW: (OWNERDRAW_MOVES, OWNERDRAW_AUDITED),
    WONLINE: (WONLINE_MOVES, WONLINE_AUDITED),
}


def order_spans(size, moves):
    """List intact source spans in their new order, each with its new offset."""
    boundaries = {0, size}
    for start, (end, destination) in moves.items():
        boundaries.update((start, end, destination))
    bounds = sorted(boundaries)
    spans = []
    for start, end in zip(bounds, bounds[1:]):
        if start in moves and end != moves[start][0]:
            raise ValueError("a cut splits a callback")
        destination = moves[start][1] if start in moves else start
        spans.append((destination, start not in moves, start, end))
    offset = 0
    ordered = []
    for _, _, start, end in sorted(spans):
        ordered.append((start, end, offset))
        offset += end - start
    return ordered


def relocate_records(raw, obj, sec, spans, functions):
    """Rebase section coordinates without changing symbol indices or line-table order."""
    size, data_at, reloc_at, line_at, _, nline, _ = struct.unpack_from(
        "<IIIIHHI", raw, 20 + 40 * (sec.number - 1) + 16)
    table, = struct.unpack_from("<I", raw, 8)
    symbol, = [idx for idx, name, value, section, storage, aux in read_symbols(raw)
               if section == sec.number and name == ".text" and value == 0 and storage == CLASS_STATIC and aux == 1]

    def translated(value):
        if value == size:
            return value
        for start, end, new in spans:
            if start <= value < end:
                return new + value - start
        raise ValueError("offset outside grouped code")

    for section in obj.sections:
        for rel in section.relocs:
            target = obj.by_index[rel.symbol]
            if target.section != sec.number:
                continue
            if target.index == symbol:
                raise ValueError("section-relative reference without a label")
            # SECTION relocations only name the section, which keeps its number.
            if rel.type != 0xA and section.data[rel.offset:rel.offset + 4] != bytes(4):
                raise ValueError("offset added to a moved code label")

    out = bytearray(raw)
    out[data_at:data_at + size] = b"".join(sec.data[a:b] for a, b, _ in spans)
    relocs = []
    for rel in sec.relocs:
        offset = translated(rel.offset)
        if rel.type not in (REL_DIR32, REL_REL32) or translated(rel.offset + 3) != offset + 3:
            raise ValueError("unsupported or split code relocation")
        relocs.append((offset, rel.symbol, rel.type))
    for i, rel in enumerate(sorted(relocs)):
        struct.pack_into("<IIH", out, reloc_at + 10 * i, *rel)

    by_index = {s.index: (a, b) for s, a, b in functions}
    scope = None
    for i in range(nline):
        at = line_at + 6 * i
        offset, line = struct.unpack_from("<IH", raw, at)
        if line == 0:
            scope = by_index[offset]
        else:
            if scope is None or not scope[0] <= offset <= scope[1]:
                raise ValueError("line belongs to another function")
            struct.pack_into("<I", out, at, offset + translated(scope[0]) - scope[0])

    scope = None
    for s in obj.symbols:
        if s.section != sec.number or s.index == symbol or (s.storage == 101 and s.name == ".lf"):
            continue
        if s.index in by_index:
            scope = by_index[s.index]
        if s.storage == 101 and s.name in (".bf", ".ef"):
            if scope is None or not scope[0] <= s.value <= scope[1]:
                raise ValueError("debug symbol belongs to another function")
            value = s.value + translated(scope[0]) - scope[0]
        else:
            value = translated(s.value)
        struct.pack_into("<I", out, table + 18 * s.index + 8, value)
    return bytes(out)


def reorder(raw, rows, read_retail, source):
    placements, audited = LAYOUTS[source]
    machine, _, _, _, _, optional = struct.unpack_from("<HHIIIH", raw)
    if machine != I386 or optional:
        return raw
    obj = CoffObject(raw)
    for section in obj.sections:
        if (section.name != ".text" or not section.is_code
                or section.flags & (SCN_LNK_COMDAT | SCN_LNK_NRELOC_OVFL)):
            continue
        fingerprint = audited.get(sha256(section.data).hexdigest())
        if fingerprint is not None:
            break
    else:
        return raw
    functions = [(s, start, end) for s, sec, start, end in obj.functions() if sec is section]
    bounds = json.dumps([(s.name, a, b) for s, a, b in functions], separators=(",", ":")).encode()
    if sha256(bounds).hexdigest() != fingerprint:
        print(f"warning: {source}: audited code but unaudited function names or bounds; "
              "callback reorder skipped", file=sys.stderr)
        return raw
    starts = {s.name: (a, b) for s, a, b in functions}
    ends = {b for _, _, b in functions}
    labels = {r["address"]: r["symbol"] for r in rows if r["source"] == source}
    moves = {}
    for address, retail_end, neighbour in placements:
        if labels.get(address) not in starts or (neighbour is not None and labels.get(neighbour) not in starts):
            return raw
        start, first_end = starts[labels[address]]
        end = start + retail_end - address
        destination = len(section.data) if neighbour is None else starts[labels[neighbour]][0]
        if end < first_end or end not in ends:
            return raw
        retail = read_retail(address, end - start)
        actual = bytearray(section.data[start:end])
        for r in section.relocs:
            if start <= r.offset < end:
                offset = r.offset - start
                actual[offset:offset + 4] = retail[offset:offset + 4]
        if actual != retail:
            return raw
        moves[start] = (end, destination)
    try:
        return relocate_records(raw, obj, section, order_spans(len(section.data), moves), functions)
    except (KeyError, ValueError, struct.error):
        return raw


def stage(objects, out, rows):
    if not paths.RETAIL.is_file() or not paths.TOTALS.is_file():
        return objects
    staged = list(objects)
    retail = Retail(paths.RETAIL)
    for source in LAYOUTS:
        name = Path(source).with_suffix(".obj").name
        indices = [i for i, path in enumerate(objects) if path.name == name]
        if len(indices) != 1:
            continue
        index, = indices
        original = objects[index].read_bytes()
        data = reorder(original, rows, retail.fill, source)
        if data == original:
            continue
        if source == WONLINE:
            import native_wonline

            data = native_wonline.stage(data, rows, retail.fill)
        target = out / "retail-callbacks" / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        staged[index] = target
    return staged
