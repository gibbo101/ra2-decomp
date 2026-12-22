"""Measure relative function placement in an unpinned VC6 link of selected objects.

Usage: uv run tools/exelink/order_probe.py START END OBJECT... [--group-text SRC]
The address interval is inclusive. Objects are linked in command-line order. Supply
earlier owners of shared COMDATs before the measured objects when known.
link_diag.py uses the map and layout functions here to measure a complete unpinned link.
"""
import argparse
from bisect import bisect_left
from collections import defaultdict
from itertools import groupby
import csv
from functools import lru_cache
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import check
from coff import CoffObject, STORAGE_EXTERNAL

# Read both the public and static symbol tables. Names like _$E2 are object-local.
MAP_ROW = re.compile(r"^\s*[0-9a-f]+:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8})\s+"
                     r"(?:[fi]\s+)*(\S+\.obj)\s*$", re.I)


def placements(map_text):
    entries = {}
    for line in map_text.splitlines():
        m = MAP_ROW.match(line)
        if m:
            owner = re.split(r"[:/\\]", m[3])[-1].lower()
            entries[owner, m[1]] = int(m[2], 16)
    return entries


def map_symbols(map_text):
    """(object file name, symbol) -> every address the map gives that pair, publics and statics."""
    found = defaultdict(list)
    for line in map_text.splitlines():
        m = MAP_ROW.match(line)
        if m:
            found[re.split(r"[:/\\]", m[3])[-1].lower(), m[1]].append(int(m[2], 16))
    return found


@lru_cache(maxsize=1024)
def object_name(source):
    return Path(source).with_suffix(".obj").name.lower()


def resolve(rows, found):
    """Linked address of each row (None when absent) and the rows another object supplied.
    Same-named objects split a name by nearness to the source's other placements, else by rank."""
    by_symbol = defaultdict(list)
    for (owner, symbol), addresses in found.items():
        by_symbol[symbol] += [(owner, a) for a in addresses]
    linked, moved, pending = {}, {}, []
    for row in rows:
        key = row["address"]
        candidates = found.get((object_name(row["source"]), row["symbol"]), [])
        if len(candidates) == 1:
            linked[key] = candidates[0]
        elif candidates:
            pending.append((row, candidates))
        elif len(by_symbol.get(row["symbol"], ())) == 1:
            owner, linked[key] = by_symbol[row["symbol"]][0]
            moved[key] = owner
        else:
            linked[key] = None
    placed = defaultdict(list)
    for row in rows:
        if linked.get(row["address"]) is not None:
            placed[row["source"]].append(linked[row["address"]])
    rank = defaultdict(list)
    for row, candidates in pending:
        rank[object_name(row["source"]), row["symbol"]].append(row["address"])
    for row, candidates in pending:
        own = sorted(placed[row["source"]])
        if own:
            centre = own[len(own) // 2]
            linked[row["address"]] = min(candidates, key=lambda a: abs(a - centre))
        else:
            peers = sorted(rank[object_name(row["source"]), row["symbol"]])
            linked[row["address"]] = sorted(candidates)[min(peers.index(row["address"]), len(candidates) - 1)]
    return linked, moved


def longest_increasing(values):
    """Indices of one longest strictly increasing subsequence of `values`."""
    tails, ends, links = [], [], []
    for i, v in enumerate(values):
        k = bisect_left(tails, v)
        links.append(ends[k - 1] if k else None)
        tails[k:k + 1], ends[k:k + 1] = [v], [i]
    out, i = [], ends[-1] if ends else None
    while i is not None:
        out.append(i)
        i = links[i]
    return out[::-1]


def layout(rows, linked):
    """Compare linked with retail addresses, which share .text's RVA. Rows outside one longest
    run in retail order are displaced; a shift is an offset change between neighbours in that run."""
    pairs = sorted((r["address"], linked.get(r["address"])) for r in rows)
    placed = [(r, l) for r, l in pairs if l is not None]
    steps = sum(l2 - l1 != r2 - r1 for (r1, l1), (r2, l2) in zip(placed, placed[1:]))
    run = longest_increasing([l for _, l in placed])
    kept = [placed[i] for i in run]
    shifts = [(r1, r2, (l2 - r2) - (l1 - r1)) for (r1, l1), (r2, l2) in zip(kept, kept[1:])
              if l2 - r2 != l1 - r1]
    if kept and kept[0][0] != kept[0][1]:
        shifts.insert(0, (None, kept[0][0], kept[0][1] - kept[0][0]))
    in_run = set(run)
    drift = next(((r, l) for r, l in placed if r != l), None)
    return {"functions": len(pairs), "placed": len(placed),
            "missing": [r for r, l in pairs if l is None],
            "exact": sum(r == l for r, l in placed),
            "first_drift": drift,
            "in_order": len(run),
            "exact_spacings": len(placed) - 1 - steps,
            "displaced": [placed[i] for i in range(len(placed)) if i not in in_run],
            "shifts": shifts,
            "absolute_drift": sum(abs(l - r) for r, l in placed),
            "final_delta": placed[-1][1] - placed[-1][0] if placed else 0}


def retail_order(sources, rows):
    """Use the first function in each source's longest run, ignoring embedded assembly.

    A lone inline definition can be attributed to a later source (Coord in
    TAction). Single-function reconstructions inside Cell and Convert belong
    between their neighbours and must not break their owner's run.
    """
    runs = {}
    ordered = sorted(rows, key=lambda row: row["address"])
    for assembly in (False, True):
        group = (r for r in ordered if r["source"].endswith(".asm") == assembly)
        for source, entries in groupby(group, key=lambda row: row["source"]):
            first = next(entries)["address"]
            length = 1 + sum(1 for _ in entries)
            if source not in runs or length > runs[source][0]:
                runs[source] = length, first
    known = sorted((s for s in sources if s in runs), key=lambda s: runs[s][1])
    return known + [s for s in sources if s not in runs]


def compare(rows, entries):
    """Report missing functions separately; measure only complete adjacent pairs."""
    placed = []
    missing = []
    for row in rows:
        retail = int(row["address"], 16)
        owner = Path(row["source"]).with_suffix(".obj").name.lower()
        linked = entries.get((owner, row["symbol"]))
        placed.append((retail, linked))
        if linked is None:
            missing.append((retail, row["symbol"]))
    gaps = []
    pairs = 0
    for (first, left), (second, right) in zip(placed, placed[1:]):
        if left is not None and right is not None:
            pairs += 1
            if right - left != second - first:
                gaps.append((first, second, second - first, right - left))
    return missing, pairs, gaps


def grouped_flags():
    # VC6 SP3 ignores /Gy-. Spell out /O2's optimizations without function packaging.
    return [f for f in check.FLAGS if f != "/O2"] + ["/Og", "/Oi", "/Ot", "/Oy", "/Gs", "/Gf"]


def grouped_object(source, dest):
    obj, log = check.compile_source(source, out=dest, flags=grouped_flags())
    if obj is None:
        raise SystemExit(log)


def run(objects, rows, work):
    measured = {r["symbol"] for r in rows}
    retain = set()
    for path in objects:
        obj = CoffObject(path.read_bytes())
        retain.update(s.name for s in obj.symbols if s.section > 0 and s.storage == STORAGE_EXTERNAL
                      and s.name in measured)
    mp = work / "fixture.map"
    # The partial link imports only enough libraries to lay out its input sections.
    # Unresolved references are expected. The no-entry DLL is discarded without execution.
    args = ["/dll", "/noentry", "/force:unresolved", "/incremental:no", "/opt:ref", "/opt:noicf",
            "/machine:ix86", "/map:" + check.winpath(mp), "/out:" + check.winpath(work / "fixture.dll"),
            *map(check.winpath, objects), "kernel32.lib", "user32.lib", "gdi32.lib", "winmm.lib",
            *("/include:" + name for name in sorted(retain))]
    response = work / "link.rsp"
    response.write_text("".join(f'"{a}"\n' for a in args), encoding="ascii")
    result = subprocess.run([str(check.ROOT / "tools/wlink"), "@" + check.winpath(response)],
                            cwd=check.ROOT, capture_output=True, text=True)
    if result.returncode or not mp.exists():
        raise SystemExit(result.stdout + result.stderr)
    return placements(mp.read_text(encoding="latin-1"))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("start", type=lambda x: int(x, 0))
    ap.add_argument("end", type=lambda x: int(x, 0))
    ap.add_argument("objects", nargs="+", type=Path)
    ap.add_argument("--group-text", type=Path, action="append", default=[],
                    help="recompile this input's .cpp with ordinary functions in a shared text section")
    args = ap.parse_args()
    with (check.ROOT / "data/manifest.csv").open() as f:
        rows = sorted((r for r in csv.DictReader(f) if args.start <= int(r["address"], 16) <= args.end),
                      key=lambda r: int(r["address"], 16))
    if not rows:
        ap.error("no manifest entries in the requested range")
    objects = [p.resolve() for p in args.objects]
    with TemporaryDirectory() as tmp:
        work = Path(tmp)
        for source in args.group_text:
            matches = [i for i, p in enumerate(objects) if p.stem == source.stem]
            if len(matches) != 1:
                ap.error(f"expected one input object for {source}")
            dest = work / source.with_suffix(".obj").name
            grouped_object(source.resolve(), dest)
            objects[matches[0]] = dest
        missing, pairs, gaps = compare(rows, run(objects, rows, work))
    print(f"{len(rows)-len(missing)}/{len(rows)} starts found, {pairs-len(gaps)}/{pairs} adjacent spacings exact")
    for addr, symbol in missing:
        print(f"missing 0x{addr:08X} {symbol}")
    for first, second, retail, linked in gaps:
        print(f"0x{first:08X} -> 0x{second:08X}: retail {retail}, linked {linked}, delta {linked-retail:+d}")
    return int(bool(missing))


if __name__ == "__main__":
    sys.exit(main())
