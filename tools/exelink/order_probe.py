"""Measure relative function placement in an unpinned VC6 link of selected objects.

Usage: uv run tools/exelink/order_probe.py START END OBJECT... [--group-text SRC]
The address interval is inclusive. Objects are linked in command-line order. Supply
earlier owners of shared COMDATs before the measured objects when known.
"""
import argparse
import csv
from pathlib import Path
import re
import shutil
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


def grouped_object(source, dest):
    # VC6's /O2 enables function packaging; VC6 SP3 ignores /Gy-.
    flags = [f for f in check.FLAGS if f != "/O2"]
    headers = check.prepare_headers(None)
    try:
        proc = subprocess.run([str(check.ROOT / "tools/wcl"), *flags, "/Og", "/Oi", "/Ot", "/Oy", "/Gs", "/GF",
                        "/I" + check.winpath(headers), "/I" + check.winpath(headers / "vqalib"),
                        "/Fo" + check.winpath(dest), check.winpath(source)], cwd=check.ROOT, capture_output=True, text=True)
        if proc.returncode:
            raise SystemExit(proc.stdout + proc.stderr)
    finally:
        shutil.rmtree(headers)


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
