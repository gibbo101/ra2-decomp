# SPDX-License-Identifier: MIT
"""Keep verified standalone WOL bodies in their original grouped code order."""

from collections import defaultdict
from hashlib import sha256
import json
import struct
import sys

import paths
from hybrid import Retail
from coff import CoffObject
from coffgen import (CLASS_EXTERNAL, CLASS_STATIC, DT_FUNCTION, REL_DIR32, REL_REL32,
                     SCN_LNK_COMDAT, SCN_LNK_NRELOC_OVFL, section_alignment)


SOURCE = "src/wonline.cpp"
RUNS = ((0x007A2E70, 0x007A2EA0, 0x007A2F30, 0x007A2FC0),)

# The SimpleWonlineDialogControl deleting destructor and two ATL functions
# precede the first network sink method, with or without CRT staging.
AUDITED = {
    "68f994cc0fde283eae6a959fe53d2f81adafd0741dbbd72e465633d4f4b39d95":
        "3eb1865cf9d36a407f1fe8cad5bfb22c664146a876182bcfda0fcb24de58e18e",
    "eb3e3114c3c5f3a8535158695e8367248b1a020453cdbd6e613385ab50608e79":
        "b5df93534f7d99a23da543ffc92ccb5dd3027add29d1c0de10224eb7caa737b0",
}
LINE = struct.Struct("<IH")
RELOCATION = struct.Struct("<IIH")


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def matches_slot(section, address, end, read_retail):
    if len(section.data) != end - address:
        return False
    expected = read_retail(address, end - address)
    body = bytearray(section.data)
    for rel in section.relocs:
        if rel.type not in (REL_DIR32, REL_REL32) or rel.offset + 4 > len(body):
            return False
        body[rel.offset:rel.offset + 4] = expected[rel.offset:rel.offset + 4]
    return body == expected


def restore(raw, rows, read_retail):
    obj = CoffObject(raw)
    funcs = list(obj.functions())
    catalog = {row["address"]: row["symbol"] for row in rows if row["source"] == SOURCE}
    by_name = defaultdict(list)
    for item in funcs:
        by_name[item[0].name].append(item)

    def entry(address):
        symbol, = by_name[catalog[address]]
        return symbol

    _, group, _, _ = entry(RUNS[0][-1])
    grouped = [(sym, start, end) for sym, sec, start, end in funcs if sec is group]
    fingerprint = json.dumps([(s.name, a, b) for s, a, b in grouped], separators=(",", ":")).encode()
    expected = AUDITED.get(sha256(group.data).hexdigest())
    if expected is not None and expected != sha256(fingerprint).hexdigest():
        print(f"warning: {SOURCE}: audited code but unaudited function names or bounds; "
              "COMDAT runs not restored", file=sys.stderr)
    require(expected == sha256(fingerprint).hexdigest(), "unknown WOL grouped code or function boundaries")

    table, = struct.unpack_from("<I", raw, 8)
    prefix = bytearray(raw[:table])
    symbols = bytearray(raw[table:])
    payload = bytearray()

    def header(sec):
        return 20 + (sec.number - 1) * 40

    # Each donor inspects every COMDAT for debug companions. Index the
    # original section definitions once, preserving the uniqueness check.
    definitions = defaultdict(list)
    for sym in obj.symbols:
        if sym.section > 0 and sym.storage == CLASS_STATIC and sym.value == 0 and symbols[18 * sym.index + 17] == 1:
            definitions[sym.section, sym.name].append(sym.index)

    def definition(sec):
        index, = definitions[sec.number, sec.name]
        return index

    def rebase(sym, section, value):
        struct.pack_into("<Ih", symbols, 18 * sym.index + 8, value, section)

    def unassociate(sec):
        struct.pack_into("<I", prefix, header(sec) + 36, sec.flags & ~SCN_LNK_COMDAT)
        struct.pack_into("<hB", symbols, 18 * definition(sec) + 30, 0, 0)

    def debug_children(owner, key):
        for child in obj.sections:
            if not child.flags & SCN_LNK_COMDAT:
                continue
            parent, mode = struct.unpack_from("<hB", symbols, 18 * definition(child) + 30)
            if parent != owner or mode != 5:
                continue
            require(child.name in (".debug$F", ".debug$S"), "unexpected code companion")
            for rel in child.relocs:
                target = obj.by_index[rel.symbol]
                require(target.section == owner or
                        (target.name == key.name and target.section == target.value == 0
                         and target.storage == CLASS_EXTERNAL), "companion addresses unrelated code")
            unassociate(child)

    def lines(sec):
        at, = struct.unpack_from("<I", raw, header(sec) + 28)
        count, = struct.unpack_from("<H", raw, header(sec) + 34)
        for i in range(count):
            offset = at + i * LINE.size
            value, line = LINE.unpack_from(raw, offset)
            yield value, line, offset

    base_refs = {fix.symbol for sec in obj.sections for fix in sec.relocs}
    require(definition(group) not in base_refs, "reference to the original grouped section base")
    require(not group.flags & (SCN_LNK_COMDAT | SCN_LNK_NRELOC_OVFL), "unsupported grouped section")
    blocks = {}
    donors = []
    for run in RUNS:
        _, anchor_section, cut, _ = entry(run[-1])
        require(anchor_section is group and cut % section_alignment(raw, group.number) == 0,
                "invalid WOL code insertion point")
        blocks[cut] = b""
        for address, end in zip(run, run[1:]):
            symbol, sec, start, finish = entry(address)
            require(start == 0 and finish == len(sec.data) and sec.flags & SCN_LNK_COMDAT
                    and not sec.flags & SCN_LNK_NRELOC_OVFL
                    and definition(sec) not in base_refs and matches_slot(sec, address, end, read_retail)
                    and section_alignment(raw, sec.number) <= section_alignment(raw, group.number),
                    "unsupported WOL code donor")
            donors.append((symbol, sec, cut, len(blocks[cut])))
            blocks[cut] += sec.data

    def shift(value):
        return sum(len(data) for cut, data in blocks.items() if cut <= value)

    bounds = {s.index: a for s, a, _ in grouped}
    groups = defaultdict(list)
    function = None
    for value, line, offset in lines(group):
        if line == 0:
            function = bounds[value]
        groups[function + shift(function)].append((value + shift(function) if line else value, line, offset))

    function = None
    for sym in obj.symbols:
        if sym.section != group.number:
            continue
        if sym.index in bounds:
            function = bounds[sym.index]
        if sym.storage == 101 and sym.name == ".lf":
            continue
        offset = function if sym.storage == 101 and sym.name in (".bf", ".ef") else sym.value
        rebase(sym, group.number, sym.value + shift(offset))

    relocs = [(rel.offset + shift(rel.offset), rel.symbol, rel.type) for rel in group.relocs]
    for key, sec, cut, inside in donors:
        offset = cut + shift(cut) - len(blocks[cut]) + inside
        section_definition = definition(sec)
        debug_children(sec.number, key)
        for sym in obj.symbols:
            if sym.section == sec.number and sym.index != section_definition:
                delta = 0 if sym.storage == 101 and sym.name == ".lf" else offset
                rebase(sym, group.number, sym.value + delta)
        groups[offset].extend((value + offset if line else value, line, old) for value, line, old in lines(sec))
        relocs.extend((offset + rel.offset, rel.symbol, rel.type) for rel in sec.relocs)
        struct.pack_into("<IIIIHHI", prefix, header(sec) + 16, 0, 0, 0, 0, 0, 0,
                         sec.flags & ~SCN_LNK_COMDAT)
        struct.pack_into("<IHH", symbols, 18 * section_definition + 18, 0, 0, 0)
        symbols[18 * section_definition + 32] = 0

    content = bytearray()
    end = 0
    for cut, data in sorted(blocks.items()):
        content.extend(group.data[end:cut])
        content.extend(data)
        end = cut
    content.extend(group.data[end:])

    require(len(relocs) <= 65535, "too many grouped relocations")
    payload.extend(content)
    at = table + len(payload)
    for rel in sorted(relocs):
        payload.extend(RELOCATION.pack(*rel))
    line_at = table + len(payload)
    moved_offsets = {}
    for offset in sorted(groups):
        for value, line, old in groups[offset]:
            moved_offsets[old] = table + len(payload)
            payload.extend(LINE.pack(value, line))
    for sym in obj.symbols:
        if sym.type == DT_FUNCTION and symbols[18 * sym.index + 17]:
            where = 18 * sym.index + 26
            old, = struct.unpack_from("<I", symbols, where)
            if old in moved_offsets:
                struct.pack_into("<I", symbols, where, moved_offsets[old])
    require(len(moved_offsets) <= 65535, "too many grouped line records")
    struct.pack_into("<IIIIHH", prefix, header(group) + 16, len(content), table, at,
                     line_at if moved_offsets else 0, len(relocs), len(moved_offsets))
    struct.pack_into("<IHH", symbols, 18 * definition(group) + 18,
                     len(content), len(relocs), len(moved_offsets))
    struct.pack_into("<I", prefix, 8, table + len(payload))
    return bytes(prefix + payload + symbols)


def stage(raw, rows, read_retail):
    try:
        return restore(raw, rows, read_retail)
    except (KeyError, TypeError, ValueError, IndexError, struct.error):
        return raw


def stage_objects(objects, out, rows):
    if not paths.RETAIL.is_file() or not paths.TOTALS.is_file():
        return objects
    candidates = [path for path in objects if path.name == "wonline.obj"]
    if len(candidates) != 1:
        return objects
    source, = candidates
    original = source.read_bytes()
    updated = stage(original, rows, Retail(paths.RETAIL).fill)
    if updated == original:
        return objects
    target = out / "retail-wonline" / source.name
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(updated)
    return [target if path == source else path for path in objects]
