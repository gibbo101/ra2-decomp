# SPDX-License-Identifier: MIT
"""Place the audited OwnerDraw callbacks next to their retail neighbours."""

from hashlib import sha256
import json
import struct

from coff import CoffObject
from coffgen import CLASS_STATIC, I386, REL_DIR32, REL_REL32, SCN_LNK_COMDAT, SCN_LNK_NRELOC_OVFL, read_symbols
from hybrid import Retail
import paths

SOURCE = "src/ownrdraw.cpp"
CALLBACKS = ((0x0060A5B0, 0x0060AA50), (0x0060D540, 0x0060F320),
             (0x006153E0, 0x006163A0), (0x00618D40, 0x0061C690))

# The grouped code bytes and function boundaries were checked for direct transfers
# across these cuts, including the code beside each insertion point. The
# audited forms cover the grouped WinData and ColumnData definitions.
AUDITED = {
    "d6d0d1074f08ecc4db69c27482ed61def7a9e5d8050452047154a6665d919636":
        "e9b0395e3ddc78577b6e5c46ce45b38d0afdee3547d332c5fa871b794550b906",
    "0a77ef86751b6fd8e5396b1ffe8dba8d5449f2f36d3063df06e2e29dd88e0a8c":
        "8085054cbc147e3809b4d27682fb3e151e08ff6700c31ae9f3f3fc48895d38e8",
    "d523da09dd85e841395128bde9a0950611ddc3c252008f7905a4f5948a88fba9":
        "e0c5322d13816211cfdbff16d7a78b162e2d6d66347a32f207a277aec336817a",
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


def reorder(raw, rows, read_retail):
    machine, _, _, _, _, optional = struct.unpack_from("<HHIIIH", raw)
    if machine != I386 or optional:
        return raw
    obj = CoffObject(raw)
    for section in obj.sections:
        if (section.name != ".text" or not section.is_code
                or section.flags & (SCN_LNK_COMDAT | SCN_LNK_NRELOC_OVFL)):
            continue
        fingerprint = AUDITED.get(sha256(section.data).hexdigest())
        if fingerprint is not None:
            break
    else:
        return raw
    functions = [(s, start, end) for s, sec, start, end in obj.functions() if sec is section]
    bounds = json.dumps([(s.name, a, b) for s, a, b in functions], separators=(",", ":")).encode()
    if sha256(bounds).hexdigest() != fingerprint:
        return raw
    starts = {s.name: (a, b) for s, a, b in functions}
    labels = {r["address"]: r["symbol"] for r in rows if r["source"] == SOURCE}
    moves = {}
    for address, neighbour in CALLBACKS:
        if labels.get(address) not in starts or labels.get(neighbour) not in starts:
            return raw
        start, end = starts[labels[address]]
        destination, _ = starts[labels[neighbour]]
        if end - start != neighbour - address:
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
    indices = [i for i, path in enumerate(objects) if path.name == "ownrdraw.obj"]
    if len(indices) != 1 or not paths.RETAIL.is_file() or not paths.TOTALS.is_file():
        return objects
    index, = indices
    original = objects[index].read_bytes()
    staged = reorder(original, rows, Retail(paths.RETAIL).fill)
    if staged == original:
        return objects
    target = out / "retail-callbacks" / objects[index].name
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(staged)
    return [*objects[:index], target, *objects[index + 1:]]
