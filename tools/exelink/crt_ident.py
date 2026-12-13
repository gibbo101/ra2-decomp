#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Locate statically linked CRT/COMSUPP/LIBCPMT code in retail's library tail.

Every code section of every archive member is compared with the retail bytes
(read at run time from $GAMEMD_BINARY, which must be the pinned image) with the
section's relocated fields wildcarded. Sections with one possible position are
placed; sections that match in several places are resolved by contiguity with
already placed sections and by preferring members that already have a placement.
Writes a JSON list of placed sections (not tracked) and, with --symbols, a
names-and-addresses census file (no bytes).
"""
import argparse
import csv
import json
import os
import re
import struct
import sys
from collections import defaultdict
from itertools import combinations
from pathlib import Path, PureWindowsPath

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import coffgen  # noqa: E402
from verify_vtable import DEFAULT_TOTALS, load_pe  # noqa: E402
import paths  # noqa: E402

LIBS = ["LIBCMT.LIB", "COMSUPP.LIB", "LIBCPMT.LIB"]
TAIL_START = 0x7C43A0
SCN_CODE = 0x20
SCN_COMDAT = 0x1000
RELOC_SIZES = {0x06: 4, 0x07: 4, 0x14: 4, 0x0A: 2, 0x0B: 4, 0x09: 2}  # DIR32 DIR32NB REL32 SECTION SECREL ...


def archive_members(path):
    """[(member name, object bytes)] of a COFF archive, in archive order."""
    data = Path(path).read_bytes()
    return [(name, data[start:end]) for name, start, end in archive_entries(data)]


def archive_entries(data):
    """Yield member names and payload ranges, excluding the archive indexes."""
    if not data.startswith(b"!<arch>\n"):
        raise ValueError("not a COFF archive")
    pos, longnames = 8, b""
    while pos < len(data):
        if data[pos + 58:pos + 60] != b"`\n":
            raise ValueError("invalid COFF archive member header")
        name = data[pos:pos + 16].decode("latin-1").rstrip()
        size = int(data[pos + 48:pos + 58])
        start = pos + 60
        end = start + size
        pos = end + (size & 1)
        if size < 0 or end > len(data):
            raise ValueError("truncated COFF archive member")
        if name == "//":
            longnames = data[start:end]
        elif name not in ("/", ""):
            if name.startswith("/") and name[1:].isdigit():
                at = int(name[1:])
                end_name = longnames.find(b"\0", at)
                if end_name < 0:
                    end_name = longnames.index(b"/\n", at)
                name = longnames[at:end_name].decode("latin-1")
            yield name.rstrip("/"), start, end


def code_sections(obj):
    """[{index, size, align, data, mask, symbols}] of an object's code sections.

    mask[i] is True where byte i is a relocated field (wildcard).
    """
    if len(obj) < 20 or struct.unpack_from("<H", obj, 0)[0] != 0x14C:
        return []
    nsec = struct.unpack_from("<H", obj, 2)[0]
    optsize = struct.unpack_from("<H", obj, 16)[0]
    syms, externals, statics = {}, {}, {}
    for index, name, value, sec, scl, _ in coffgen.read_symbols(obj):
        if scl == coffgen.CLASS_EXTERNAL:
            externals[index] = (name, sec)
        if scl == coffgen.CLASS_STATIC and sec > 0 and not name.startswith("."):
            statics[index] = (sec, value)
        if sec > 0 and scl in (2, 3) and not name.startswith("."):
            syms.setdefault(sec, []).append((name, value, scl == 2))
    out = []
    for i in range(nsec):
        off = 20 + optsize + 40 * i
        _, _, _, rawsize, rawptr, relptr, _, nreloc, _, flags = struct.unpack_from("<8sIIIIIIHHI", obj, off)
        if not flags & SCN_CODE or rawsize == 0 or rawptr == 0:
            continue
        data = obj[rawptr:rawptr + rawsize]
        mask = bytearray(rawsize)
        calls, pointers, local_calls = [], [], []
        for r in range(nreloc):
            roff, target, rtype = struct.unpack_from("<IIH", obj, relptr + 10 * r)
            if roff + 4 <= rawsize and target in externals and externals[target][1] != i + 1:
                if rtype == coffgen.REL_REL32:
                    calls.append((roff, externals[target][0]))
                elif rtype == coffgen.REL_DIR32:
                    pointers.append((roff, externals[target][0]))
            if (rtype == coffgen.REL_REL32 and roff + 4 <= rawsize and target in statics
                    and statics[target][0] != i + 1):
                local_calls.append((roff, *statics[target]))
            for k in range(RELOC_SIZES.get(rtype, 0)):
                if roff + k < rawsize:
                    mask[roff + k] = 1
        align = 1 << (((flags >> 20) & 0xF) - 1) if (flags >> 20) & 0xF else 16
        out.append({"index": i + 1, "size": rawsize, "align": align, "data": data, "mask": bytes(mask),
                    "comdat": bool(flags & SCN_COMDAT), "symbols": syms.get(i + 1, []),
                    "calls": calls, "pointers": pointers, "local_calls": local_calls})
    return out


def runs(sec):
    """Unmasked (offset, bytes) runs of a section."""
    data, mask, out, i = sec["data"], sec["mask"], [], 0
    while i < len(data):
        if mask[i]:
            i += 1
            continue
        j = i
        while j < len(data) and not mask[j]:
            j += 1
        out.append((i, data[i:j]))
        i = j
    return out


def matches_at(sec, tail, pos):
    if pos < 0 or pos + sec["size"] > len(tail):
        return False
    return all(tail[pos + o:pos + o + len(b)] == b for o, b in sec["runs"])


def candidates(sec, tail):
    if not sec["runs"]:
        return []
    off, run = max(sec["runs"], key=lambda r: len(r[1]))
    probe = run[:16]
    found, at = [], tail.find(probe)
    while at >= 0:
        pos = at - off
        if matches_at(sec, tail, pos):
            found.append(pos)
        at = tail.find(probe, at + 1)
    return found


def align_up(value, align):
    return (value + align - 1) // align * align


def named_extents(rows, base):
    """Unambiguous names in the tail's function census, expressed as (offset, size)."""
    functions = {}
    for row in rows:
        name, pos = row["name"], int(row["address"], 16) - base
        if name and pos >= 0:
            extent = (pos, int(row["size"]))
            if name in functions and functions[name] != extent:
                functions[name] = None
            else:
                functions[name] = extent
    return functions


def rel32_target(section, tail, pos, offset):
    delta = struct.unpack_from("<i", tail, pos + offset)[0]
    addend = struct.unpack_from("<i", section["data"], offset)[0]
    return pos + offset + 4 + delta - addend


def local_call_claims(sections, tail, placed):
    """Bind an ambiguous static helper by a unique caller in the same archive member."""
    by_section = {(sec["member_key"], sec["index"]): sec
                  for sec in sections if "index" in sec}
    claims = set()
    for caller in sections:
        if not caller.get("local_calls") or len(caller["cands"]) != 1:
            continue
        (position,) = caller["cands"]
        if placed.get(caller["id"]) != position:
            continue
        for offset, target_index, value in caller["local_calls"]:
            target = by_section.get((caller["member_key"], target_index))
            if target is None or not 0 <= value < target["size"]:
                continue
            start = rel32_target(caller, tail, position, offset) - value
            if start in target["cands"]:
                claims.add((target["id"], start, start + target["size"]))
    return claims


def referenced_sections(sections, tail, functions, placed):
    """Anchor ambiguous bodies with COFF REL32 references from confirmed callers.

    External targets require a named census extent. Static targets are identified
    by their section and offset within the caller's archive member.
    Addresses throughout are offsets in tail.
    """
    matches = {}
    for sec in sections:
        for name, value, _ in sec["symbols"]:
            extent = functions.get(name)
            if value == 0 and extent and extent[1] == sec["size"] and extent[0] in sec["cands"]:
                matches.setdefault((name, extent[0]), []).append(sec)

    targets = {}
    for (_, pos), defs in matches.items():
        if len(defs) != 1:
            continue
        caller = defs[0]
        if placed.get(caller["id"]) != pos:
            continue
        for off, target in caller["calls"]:
            targets.setdefault(target, set()).add(rel32_target(caller, tail, pos, off))

    claims = local_call_claims(sections, tail, placed)
    for (name, pos), defs in matches.items():
        if len(defs) == 1 and targets.get(name) == {pos} and (name, 0, True) in defs[0]["symbols"]:
            claims.add((defs[0]["id"], pos, pos + defs[0]["size"]))
    return disjoint_placements(claims)


def catalogue_sections(sections, tail, rows, base, data_rows=(), imports=()):
    """Confirm whole archive sections against the library census and retail relocations."""
    extents, targets, pointers = {}, {}, {}
    for row in rows:
        name, pos = row["symbol"], int(row["address"], 16) - base
        key = (row["library"].casefold(), row["object"].casefold(), name)
        extents.setdefault(key, set()).add((pos, int(row["size"])))
        targets.setdefault(name, set()).add(pos)
    for row in data_rows:
        if row["symbol"]:
            pointers.setdefault(row["symbol"], set()).add(int(row["address"], 16))

    # Identical wrappers such as _ValidateRead and _ValidateWrite differ only
    # at the DIR32 operand naming the imported function's IAT slot.
    for slot, name in imports:
        pointers.setdefault("__imp_" + name, set()).add(slot)

    claims, entries, proved_calls = set(), [], {}
    for section in sections:
        library = section["library"].casefold()
        member = PureWindowsPath(section["member"]).name.casefold()
        size = section["size"]
        pieces = defaultdict(set)
        for name, offset, external in section["symbols"]:
            if not external:
                continue
            for pos, length in extents.get((library, member, name), ()):
                if 0 <= offset < offset + length <= size and pos - offset in section["cands"]:
                    pieces[pos - offset].add((offset, offset + length))
        positions = [pos for pos, ranges in pieces.items() if covers_section(ranges, size)]
        if len(positions) != 1:
            continue
        (pos,) = positions
        calls = [(name, rel32_target(section, tail, pos, off)) for off, name in section["calls"]]
        confirmed = [
            targets[name] == {target}
            for name, target in calls if len(targets.get(name, ())) == 1
        ]
        for off, name in section["pointers"]:
            if len(pointers.get(name, ())) == 1:
                linked = struct.unpack_from("<I", tail, pos + off)[0]
                addend = struct.unpack_from("<I", section["data"], off)[0]
                confirmed.append(pointers[name] == {(linked - addend) & 0xFFFFFFFF})
        if confirmed and all(confirmed):
            claims.add((section["id"], pos, pos + size))
            proved_calls[section["id"]] = calls
        elif not confirmed:
            entries.append((section, pos))

    # Relocation-free sections can use a corroborated caller or a verified code
    # pointer in names.csv. Their extent may span several public entries.
    incoming = defaultdict(set)
    for section_id in disjoint_placements(claims):
        for name, target in proved_calls[section_id]:
            incoming[name].add(target)
    for section, pos in entries:
        refs = []
        for name, offset, external in section["symbols"]:
            if not external:
                continue
            if name in incoming:
                refs.append(incoming[name] == {pos + offset})
            if name in pointers:
                refs.append(pointers[name] == {base + pos + offset})
        if refs and all(refs):
            claims.add((section["id"], pos, pos + section["size"]))
    return disjoint_placements(claims)


def covers_section(ranges, size):
    end = 0
    for first, last in sorted(ranges):
        if first > end:
            return False
        end = max(end, last)
    return end == size


def disjoint_placements(claims):
    # Aliases can name one section. A section needs one position, and its
    # complete body must be disjoint from every other directly evidenced body.
    conflicts = set()
    for (sid, a, b), (other, c, d) in combinations(claims, 2):
        if sid == other or (a < d and c < b):
            conflicts.update((sid, other))
    return {sid: pos for sid, pos, _ in sorted(claims) if sid not in conflicts}


def identify(sections, tail, placements=None):
    """Place sections; returns {section id: tail offset}. Sections are dicts with
    'id', 'member_key', 'cands' (offsets), 'size', 'align'. When placements are
    supplied, replay only those candidates in descending order of evidence."""
    placed, taken = {}, []   # taken: sorted list of (start, end)
    alive = {s["id"]: set(s["cands"]) for s in sections if s["cands"]}
    by_id = {s["id"]: s for s in sections}
    member_placed = set()
    inferred = set()

    def overlaps(a, b):
        return any(a < e and s < b for s, e in taken)

    def place(sid, pos):
        s = by_id[sid]
        placed[sid] = pos
        taken.append((pos, pos + s["size"]))
        taken.sort()
        member_placed.add(s["member_key"])
        del alive[sid]
        for other, cs in list(alive.items()):
            o = by_id[other]
            cs.difference_update([c for c in cs if c < pos + s["size"] and pos < c + o["size"]])
            if not cs:
                del alive[other]

    if placements is not None:
        for sid, pos in placements.items():
            if pos in alive.get(sid, ()):
                place(sid, pos)
        return placed, alive, inferred

    progress = True
    while progress:
        progress = False
        claims = {}
        for sid, cs in alive.items():
            for c in cs:
                claims.setdefault((c, by_id[sid]["size"]), []).append(sid)
        for sid in sorted(alive, key=lambda i: len(alive[i])):
            if sid not in alive or len(alive[sid]) != 1:
                continue
            (c,) = alive[sid]
            rivals = [r for r in claims.get((c, by_id[sid]["size"]), []) if r != sid and r in alive]
            if not rivals:
                place(sid, c)
                progress = True
        if progress:
            continue
        ends = {}    # end offset -> member keys of sections ending there
        starts = {}  # start offset -> member keys of sections starting there
        for pid, ppos in placed.items():
            ends.setdefault(ppos + by_id[pid]["size"], set()).add(by_id[pid]["member_key"])
            starts.setdefault(ppos, set()).add(by_id[pid]["member_key"])

        def adjacent(sid, c):
            """Member keys of placed sections touching candidate c (after, or before within padding)."""
            s = by_id[sid]
            keys = set()
            for e, ks in ends.items():
                if align_up(e, s["align"]) == c:
                    keys |= ks
            for st, ks in starts.items():
                if c + s["size"] <= st <= align_up(c + s["size"], 16):
                    keys |= ks
            return keys

        for sid in sorted(alive):
            if sid not in alive:
                continue
            s = by_id[sid]
            adj = {c: adjacent(sid, c) for c in alive[sid]}
            same = [c for c, ks in adj.items() if s["member_key"] in ks]
            near = same if len(same) == 1 else [c for c, ks in adj.items() if ks] if not same else []
            if len(near) == 1:
                rivals = [r for r in claims.get((near[0], s["size"]), []) if r != sid and r in alive
                          and by_id[r]["member_key"] in member_placed]
                if s["member_key"] in member_placed or not rivals:
                    place(sid, near[0])
                    progress = True
        if progress:
            continue
        # identical sections competing for the same spot: prefer a member that already has a placement
        for (c, size), sids in sorted(claims.items()):
            live = [x for x in sids if x in alive and c in alive[x]]
            known = [x for x in live if by_id[x]["member_key"] in member_placed]
            if len(live) > 1 and len(known) == 1 and not overlaps(c, c + size):
                place(known[0], c)
                progress = True
                break
        if progress:
            continue
        # last resort: sibling sections of one member with identical size and candidate set
        # are laid out in object order, so assign them in section order (only for members
        # that already have a placement, to avoid inventing objects)
        groups = {}
        for sid, cs in alive.items():
            groups.setdefault((by_id[sid]["member_key"], by_id[sid]["size"], tuple(sorted(cs))), []).append(sid)
        for (_, _, cs), sids in sorted(groups.items()):
            if len(sids) == len(cs) > 1 and by_id[sids[0]]["member_key"] in member_placed:
                for sid, c in zip(sorted(sids, key=lambda i: by_id[i]["order"]), cs):
                    if sid in alive and c in alive[sid]:
                        place(sid, c)
                        inferred.add(sid)
                progress = True
                break
    return placed, alive, inferred


def split_gap(tail, a, b):
    """Split [a, b) into (kind, start, end): padding (0xCC), import_thunks (jmp [imm32]) or unmatched."""
    out, i = [], a
    while i < b:
        j = i
        if tail[i] == 0xCC:
            while j < b and tail[j] == 0xCC:
                j += 1
            kind = "padding"
        else:
            m = re.compile(rb"(?:\xff\x25[\x00-\xff]{4}){2,}").match(tail, i, b)
            if m:
                j, kind = m.end(), "import_thunks"
            else:
                j = i + 1
                while j < b and tail[j] != 0xCC and not re.compile(rb"\xff\x25[\x00-\xff]{4}\xff\x25").match(tail, j, b):
                    j += 1
                kind = "unmatched"
        if out and out[-1][0] == kind and out[-1][2] == i:
            out[-1] = (kind, out[-1][1], j)
        else:
            out.append((kind, i, j))
        i = j
    return out


def load_retail(start):
    binary = os.environ.get("GAMEMD_BINARY")
    if not binary:
        sys.exit("GAMEMD_BINARY is not set")
    expected = json.loads(Path(DEFAULT_TOTALS).read_text())["_meta"]["sha256"]
    data, _, secs = load_pe(binary, expected)
    for name, va, vsize, rawptr, rawsize in secs:
        if name == ".text":
            end = va + min(vsize, rawsize)
            if start is None:
                start = crt_start(va, data[rawptr:rawptr + end - va])
            return start, data[rawptr + start - va:rawptr + end - va]
    sys.exit("no .text section")


def crt_start(base, tail):
    """First address after the first long import-thunk block (retail's CRT follows it)."""
    for m in re.finditer(rb"(?:\xff\x25[\x00-\xff]{4}){100,}", tail):
        return base + m.end()
    return TAIL_START


def gather(libdir):
    sections = []
    for lib in LIBS:
        for mi, (member, obj) in enumerate(archive_members(libdir / lib)):
            for sec in code_sections(obj):
                sec["runs"] = runs(sec)
                sec["library"], sec["member"] = lib, member
                sec["member_key"] = (lib, mi)
                sec["id"] = len(sections)
                sec["order"] = (LIBS.index(lib), mi, sec["index"])
                sections.append(sec)
    return sections


def run(libdir, start, hints=None, *, imports=()):
    base, tail = load_retail(start)
    sections = gather(libdir)
    for s in sections:
        s["cands"] = candidates(s, tail)
    placed, alive, inferred = identify(sections, tail)
    # hints {symbol: retail VA} (e.g. REL32 targets of matched code) settle sections that the
    # first pass could not place; the first archive section defining the name is the one LINK
    # would pull. Placed sections are never moved (matched code may call a body under another
    # library name: memmove calls land on memcpy's identical body).
    if hints:
        seen = set()
        for s in sections:
            for name, value, external in s["symbols"]:
                if external and name in hints and name not in seen:
                    seen.add(name)
                    if s["id"] not in placed and hints[name] - base - value in s["cands"]:
                        s["cands"] = [hints[name] - base - value]
        placed, alive, inferred = identify(sections, tail)
    with (ROOT / "data/functions.csv").open() as f:
        functions = named_extents(csv.DictReader(f), base)
    anchors = referenced_sections(sections, tail, functions, placed)
    with (ROOT / "data/library.csv").open() as library, (ROOT / "data/names.csv").open() as data:
        catalogue = catalogue_sections(sections, tail, csv.DictReader(library), base, csv.DictReader(data), imports)
    # Combine independent evidence without allowing either census to override a contradiction.
    anchors = disjoint_placements({
        (sid, pos, pos + sections[sid]["size"])
        for evidence in (anchors, catalogue)
        for sid, pos in evidence.items()
    })
    # Retain every independent placement that can coexist with the named REL32 targets.
    if any(placed.get(sid) != pos for sid, pos in anchors.items()):
        previous = placed
        seeds = anchors.copy()
        for sid, pos in previous.items():
            seeds.setdefault(sid, pos)
        placed, alive, _ = identify(sections, tail, seeds)
        inferred = {sid for sid in inferred if placed.get(sid) == previous[sid]}
    inferred.difference_update(anchors)
    records, covered = [], []
    for sid, pos in placed.items():
        s = sections[sid]
        ext = [(n, v) for n, v, e in s["symbols"] if e]
        records.append({"addr": f"0x{base + pos:08X}", "len": s["size"], "library": s["library"],
                        "member": s["member"], "member_index": s["member_key"][1], "section": s["index"],
                        "align": s["align"], "symbol": (ext or [(f"{s['member']}#{s['index']}", 0)])[0][0],
                        "symbols": [{"name": n, "addr": f"0x{base + pos + v:08X}"} for n, v in ext],
                        "comdat": s["comdat"], "inferred_by_order": sid in inferred})
        covered.append((pos, pos + s["size"]))
    records.sort(key=lambda r: int(r["addr"], 16))
    covered.sort()
    gaps, cursor = [], 0
    for a, b in covered:
        if a > cursor:
            gaps.append((cursor, a))
        cursor = max(cursor, b)
    if cursor < len(tail):
        gaps.append((cursor, len(tail)))
    gap_records = []
    for a, b in gaps:
        for kind, x, y in split_gap(tail, a, b):
            if gap_records and gap_records[-1]["kind"] == kind and gap_records[-1]["_end"] == x:
                gap_records[-1]["len"] += y - x
                gap_records[-1]["_end"] = y
            else:
                gap_records.append({"addr": f"0x{base + x:08X}", "len": y - x, "kind": kind, "_end": y})
    for g in gap_records:
        del g["_end"]
    groups = {}
    for sid, cs in alive.items():
        s = sections[sid]
        groups.setdefault((tuple(sorted(cs)), s["size"]), []).append(f"{s['library']}:{s['member']}:{s['symbols'][0][0] if s['symbols'] else s['index']}")
    ambiguous = [{"addrs": [f"0x{base + c:08X}" for c in cs], "len": n, "sections": sorted(m)}
                 for (cs, n), m in sorted(groups.items())]
    unplaced = [s for s in sections if s["id"] not in placed]
    stats = {
        "tail_start": f"0x{base:08X}", "tail_len": len(tail),
        "sections_total": len(sections), "sections_placed": len(placed), "sections_inferred_by_order": len(inferred),
        "sections_ambiguous": sum(len(m) for m in groups.values()),
        "bytes_covered": sum(b - a for a, b in covered),
        "gap_bytes_padding": sum(g["len"] for g in gap_records if g["kind"] == "padding"),
        "gap_bytes_import_thunks": sum(g["len"] for g in gap_records if g["kind"] == "import_thunks"),
        "gap_bytes_unmatched": sum(g["len"] for g in gap_records if g["kind"] == "unmatched"),
    }
    order = []
    for r in records:
        if not order or order[-1] != (r["library"], r["member"]):
            order.append((r["library"], r["member"]))
    return {"stats": stats, "sections": records, "gaps": gap_records, "ambiguous": ambiguous,
            "member_order": [{"library": l, "member": m} for l, m in order]}


def census(result):
    """{symbol: address} for symbols that resolve to one address."""
    seen, bad = {}, set()
    for r in result["sections"]:
        if r["inferred_by_order"]:
            continue
        for s in r["symbols"]:
            if s["name"] in seen and seen[s["name"]] != s["addr"]:
                bad.add(s["name"])
            seen[s["name"]] = s["addr"]
    return {k: v for k, v in sorted(seen.items(), key=lambda kv: kv[1]) if k not in bad}


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--libdir", type=Path, default=paths.LIBDIR)
    ap.add_argument("--start", type=lambda x: int(x, 0), default=None, help="tail start (default: end of the first import-thunk block)")
    ap.add_argument("--out", type=Path, default=paths.WORK / "crt_ident.json")
    ap.add_argument("--symbols", type=Path, help="write the symbol-to-address census here")
    args = ap.parse_args(argv)
    result = run(args.libdir, args.start)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(result, indent=1) + "\n")
    if args.symbols:
        args.symbols.write_text(json.dumps(census(result), indent=1) + "\n")
    print(json.dumps(result["stats"], indent=1))


if __name__ == "__main__":
    main()
