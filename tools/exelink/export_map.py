#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Export a symbol map of what src/ rebuilds: address,name,size,kind,object as CSV.

Usage: uv run tools/exelink/export_map.py OUT.csv [--placement FILE] [--progress FILE]

One row per function data/progress.csv records as MATCH (kind `function`) or RECONSTRUCTED
(kind `reconstructed`), with its exact size and decorated symbol, and one row per symbol in
each data piece the source-data link placed at its original address with the original's
bytes, with the piece's kind (vtable, rtti, string, float, global, initialiser, bss). Addresses are virtual
addresses in retail 1.001, each symbol's own (a vtable's, not its RTTI locator slot's), and
`object` names the object that defines it, which tells apart the many file-local statics and
initialisers sharing one name. The data rows need a source-data link first:

  uv run tools/exelink/link.py --hybrid --source-data --search-literals

The file holds names, addresses and sizes only, none of the original's bytes.
"""

import argparse
import csv
import json
from pathlib import Path, PureWindowsPath
import sys

import paths

KINDS = {"MATCH": "function", "RECONSTRUCTED": "reconstructed"}


def function_rows(progress):
    with open(progress, newline="") as f:
        return [(int(r["address"], 16), r["symbol"], int(r["size"]), KINDS[r["result"]],
                 PureWindowsPath(r["source"]).stem + ".obj")
                for r in csv.DictReader(f) if r["result"] in KINDS]


def data_rows(placement):
    symbols = json.loads(Path(placement).read_text())["symbols"]
    return [(va, name, size, kind, obj) for section, va, size, name, kind, obj in symbols]


def export(out, progress, placement):
    rows = {}
    for va, name, size, kind, obj in function_rows(progress) + data_rows(placement):
        rows.setdefault((va, name), (size, kind, obj))
    with open(out, "w", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["address", "name", "size", "kind", "object"])
        for (va, name), (size, kind, obj) in sorted(rows.items()):
            w.writerow([f"0x{va:08X}", name, f"0x{size:X}", kind, obj])
    return len(rows)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("--placement", type=Path, default=paths.WORK / "hybrid/placement.json")
    ap.add_argument("--progress", type=Path, default=paths.ROOT / "data/progress.csv")
    args = ap.parse_args(argv)
    if not args.placement.is_file():
        ap.error(f"{args.placement} is missing: run link.py --hybrid --source-data first")
    print(f"{export(args.out, args.progress, args.placement)} rows -> {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
