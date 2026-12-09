#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare relative function order across native VC6 link maps using the current manifest."""
import argparse
import json
from pathlib import Path

import link_diag
import order_probe


def inversions(ranks):
    """Count pairs in reverse order in a permutation of range(len(ranks))."""
    counts = [0] * (len(ranks) + 1)
    total = 0
    for seen, rank in enumerate(ranks):
        # The Fenwick tree counts previously seen ranks at or below this one.
        i = rank + 1
        total += seen
        while i:
            total -= counts[i]
            i &= i - 1
        i = rank + 1
        while i < len(counts):
            counts[i] += 1
            i += i & -i
    return total


def order_changes(before, after, common):
    """Count formerly correct pairs lost and formerly incorrect pairs gained."""
    # Equal linked addresses fail strict retail order. Break ties in reverse retail order.
    old = sorted(common, key=lambda a: (before[a], -a))
    new = sorted(common, key=lambda a: (after[a], -a))
    positions = {a: i for i, a in enumerate(old)}
    start = 0
    furthest = -1
    lost = gained = 0
    for i, address in enumerate(new):
        furthest = max(furthest, positions[address])
        if furthest != i:
            continue
        # Both prefixes now contain the same addresses. No changed pair crosses this boundary.
        if i > start:
            left = old[start:i + 1]
            right = new[start:i + 1]
            retail_rank = {a: j for j, a in enumerate(sorted(left))}
            flips = inversions([positions[a] - start for a in right])
            delta = inversions([retail_rank[a] for a in right]) - inversions([retail_rank[a] for a in left])
            # flips = lost + gained; delta = lost - gained.
            losses = (flips + delta) // 2
            lost += losses
            gained += flips - losses
        start = i + 1
    return lost, gained


def compare(addresses, before, after):
    old = {a for a in addresses if before[a] is not None}
    new = {a for a in addresses if after[a] is not None}
    common = old & new
    lost, gained = order_changes(before, after, common)
    return {
        "placements_lost": sorted(old - new),
        "placements_gained": sorted(new - old),
        "jointly_placed": len(common),
        "addresses_moved": sum(before[a] != after[a] for a in common),
        "correct_pairs_lost": lost,
        "correct_pairs_gained": gained,
    }


def read_map(path, rows):
    symbols = order_probe.map_symbols(path.read_text(encoding="latin-1"))
    linked, _ = order_probe.resolve(rows, symbols)
    if not any(a is not None for a in linked.values()):
        raise ValueError(f"{path}: no manifest functions found")
    return linked


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("candidates", nargs="+", type=Path)
    args = parser.parse_args(argv)
    rows = link_diag.project_rows()
    addresses = [row["address"] for row in rows]
    try:
        before = read_map(args.baseline, rows)
        comparisons = [
            {"map": str(path), **compare(addresses, before, read_map(path, rows))}
            for path in args.candidates
        ]
    except (OSError, ValueError) as err:
        parser.exit(1, f"{err}\n")
    print(json.dumps({"baseline": str(args.baseline), "comparisons": comparisons}, indent=2))


if __name__ == "__main__":
    main()
