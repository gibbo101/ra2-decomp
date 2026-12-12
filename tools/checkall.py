"""Re-check every annotated function under src/, C++ and assembly: the merge gate.

Usage: uv run tools/checkall.py [--record] [--baseline COMMIT]

Prints one line per function. Fails if a function data/progress.csv records as MATCH no
longer matches or disappears, since a header edit can change the code of functions it never touches,
or if one it records as RECONSTRUCTED (assembly rebuilt from the exe, src/ra2asm/) no longer is,
if annotations claim the same retail address without an explicit exception,
if two annotations in one file claim the same compiled function, or if a template
instance's label names a class whose vtables in the exe do not hold the function
(check.py's class check). The class check's warnings are counted.
An incomplete checker run fails; a completed run containing new partials is allowed.
--record rewrites data/progress.csv with the results, then re-checks every source whose object
names a symbol the new table adds, drops or moves, since the checker binds names through it;
a result that changes puts the old table back and fails. For proven relocation sites, see
tools/REFERENCE_BASELINE.md.
"""

import argparse
from collections import defaultdict
import csv
import io
import re
import subprocess
import sys
from pathlib import Path
from types import SimpleNamespace

from reference_baseline import ReferenceBaseline

ROOT = Path(__file__).resolve().parent.parent
PROGRESS = ROOT / "data/progress.csv"
LINE = re.compile(r"^(0x[0-9A-F]{8}) (.+?): (MATCH|RECONSTRUCTED|WRONG TARGETS|[\d.]+%) "
                  r"\((\d+)/(\d+) bytes[^)]*\) (\S+)")
DUPLICATE = re.compile(r"^(0x[0-9A-F]{8}) .+: same compiled function as ")
WRONG_CLASS = re.compile(r"^(0x[0-9A-F]{8}) .+: a slot of .+ in the exe, not of ")
WARNING = re.compile(r"^(0x[0-9A-F]{8}) .+: warning: ")
SUMMARY = re.compile(r"^CHECK-SUMMARY: checked=(\d+) failed=(\d+)( data-only)?$")
# Results a later run must reproduce. RECONSTRUCTED is counted apart from MATCH, never as one.
KEPT = ("MATCH", "RECONSTRUCTED")


# Addresses two objects may both claim, each with its exact owners: counted once, kept in
# both records. Any other address claimed twice fails the gate.
SHARED = {}


def retail_totals(rows):
    by_address = defaultdict(list)
    for row in rows:
        by_address[row[0]].append(row)
    matched = size = matched_size = reconstructed = 0
    problems = []
    for addr, group in by_address.items():
        if len(group) > 1:
            owners = [(r[4], r[5]) for r in group]
            if (set(owners) != SHARED.get(addr) or len(owners) != len(set(owners))
                    or len({r[3] for r in group}) != 1):
                problems.append(f"{addr}: duplicate retail address: " +
                                ", ".join(f"{path} {sym}" for path, sym in owners))
        if all(r[2] == "RECONSTRUCTED" for r in group):
            reconstructed += 1
            continue
        n = int(group[0][3])
        size += n
        if all(r[2] == "MATCH" for r in group):
            matched += 1
            matched_size += n
    return (f"{matched} of {len(by_address) - reconstructed} functions match ({matched_size} of {size} bytes)"
            + (f", {reconstructed} reconstructed" if reconstructed else ""), problems)


def run_checker(src):
    return subprocess.run([sys.executable, str(ROOT / "tools/check.py"), str(src), "--summary"],
                          capture_output=True, text=True, cwd=ROOT)


def check_sources(sources, before, refs, run_source):
    """Run the checker on each source: its result rows, what broke, and the class warnings."""
    rows, broken, warnings = [], [], 0
    for src in sources:
        proc = run_source(src)
        checked, partials, summaries = 0, 0, []
        reported, proofs = [], []
        for line in proc.stdout.splitlines():
            if refs.enabled and line.startswith("CHECK-REFERENCES "):
                _, address, *sites = line.split()
                proofs.append("0x" + address)
                refs.sites.update(f"{address} {site}" for site in sites)
                continue
            summary = SUMMARY.fullmatch(line)
            if summary:
                summaries.append((int(summary[1]), int(summary[2]), bool(summary[3])))
                continue
            if WARNING.match(line):
                print(line)
                warnings += 1
                continue
            if DUPLICATE.match(line) or WRONG_CLASS.match(line):
                print(line)
                broken.append(line)
                continue
            m = LINE.match(line)
            if not m:
                continue
            checked += 1
            print(line)
            addr, name, result, size, symbol = m.group(1), m.group(2), m.group(3), m.group(5), m.group(6)
            rows.append([addr, name, result, size, src.relative_to(ROOT).as_posix(), symbol])
            reported.append(addr)
            partials += result not in KEPT
            if addr in before and result != before[addr]:
                broken.append(f"{addr} {name}")
        if refs.enabled and reported != proofs:
            broken.append(f"{src.relative_to(ROOT)}: incomplete relocation report")
        if (summaries != [(checked, partials, checked == 0)]
                or proc.returncode != (1 if partials else 0)):
            problem = f"{src.relative_to(ROOT)}: incomplete or failed checker run (exit {proc.returncode})"
            print(problem)
            if proc.stderr.strip():
                print(proc.stderr.strip())
            broken.append(problem)
    return rows, broken, warnings


def changed_symbols(old_table: bytes | None, rows) -> set[str]:
    """Symbols whose recorded address the new rows add, drop or move."""
    old = set()
    if old_table:
        old = {(r["address"], r["symbol"]) for r in csv.DictReader(io.StringIO(old_table.decode()))}
    new = {(r[0], r[5]) for r in rows}
    return {symbol for _, symbol in old ^ new if symbol}


def affected_sources(sources, symbols, object_path=None):
    """Sources whose compiled object names any of `symbols`; one with no object counts."""
    names = [s.encode() for s in symbols]
    if not names:
        return []
    out = []
    for src in sources:
        obj = object_path(src) if object_path else ROOT / "build/obj" / src.relative_to(ROOT).with_suffix(".obj")
        data = obj.read_bytes() if obj.exists() else None
        if data is None or any(n in data for n in names):
            out.append(src)
    return out


def record_progress(rows, sources, refs, run_source, select_recheck):
    """Keep a newly written table only if its own bindings reproduce the affected results."""
    old_table = PROGRESS.read_bytes() if PROGRESS.exists() else None
    symbols = changed_symbols(old_table, rows)
    keep = False
    try:
        with PROGRESS.open("w", newline="") as f:
            w = csv.writer(f, lineterminator="\n")
            w.writerow(["address", "name", "result", "size", "source", "symbol"])
            w.writerows(rows)
        broken = []
        affected = select_recheck(sources, symbols) if symbols else []
        if affected:
            print(f"rechecking {len(affected)} sources against the recorded symbols")
            paths = {s.relative_to(ROOT).as_posix() for s in affected}
            expected = [r for r in rows if r[4] in paths]
            recorded = {r[0]: r[2] for r in expected if r[2] in KEPT}
            proofs = SimpleNamespace(enabled=refs.enabled, sites=set())
            checked, broken, _ = check_sources(affected, recorded, proofs, run_source)
            if checked != expected:
                broken.append("recorded results changed during recheck")
            if refs.enabled:
                addresses = {r[0][2:] for r in expected}
                for site in sorted(refs.expected - proofs.sites):
                    if site.split()[0] in addresses:
                        broken.append(f"lost proven reference {site}")
        keep = not broken
        return broken
    finally:
        if not keep:
            if old_table is None:
                PROGRESS.unlink(missing_ok=True)
            else:
                PROGRESS.write_bytes(old_table)


def main(run_source=run_checker, validate=None, select_recheck=affected_sources) -> None:
    record = "--record" in sys.argv[1:]
    before = {}
    if PROGRESS.exists():
        with PROGRESS.open() as f:
            before = {r["address"]: r["result"] for r in csv.DictReader(f) if r["result"] in KEPT}
    before.update(baseline_matches(sys.argv[1:]))
    # Data-only archive objects are checked by exelink's source-data comparison.
    asm_data = ROOT / "src/asmdata"
    sources = sorted(f for ext in ("*.cpp", "*.asm") for f in (ROOT / "src").rglob(ext)
                     if ext != "*.asm" or asm_data not in f.parents)
    refs = ReferenceBaseline(ROOT, record)
    rows, broken, warnings = check_sources(sources, before, refs, run_source)
    seen = {r[0] for r in rows}
    for addr in sorted(before.keys() - seen):
        problem = f"{addr}: previously {'reconstructed' if before[addr] == 'RECONSTRUCTED' else 'matched'} function missing from results"
        print(problem)
        broken.append(problem)
    for lost in sorted(refs.expected - refs.sites):
        broken.append(f"lost proven reference {lost}")
    summary, duplicates = retail_totals(rows)
    broken.extend(duplicates)
    if warnings:
        print(f"{warnings} class warnings: labels or stored vftables of a class the exe's RTTI does not name there")
    print(summary)
    if broken:
        print("no longer matching: " + ", ".join(broken))
    if validate is not None:
        validate()
    if record and not broken:
        broken = record_progress(rows, sources, refs, run_source, select_recheck)
        if broken:
            print("no longer matching once recorded: " + ", ".join(broken))
            print("data/progress.csv left as it was")
    if not broken:
        refs.save()
    sys.exit(1 if broken else 0)


def baseline_matches(argv):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--record", action="store_true")
    parser.add_argument("--baseline", metavar="COMMIT", help="protect matches from this revision's progress table")
    args = parser.parse_args(argv)
    if not args.baseline:
        return {}
    try:
        commit = subprocess.check_output(["git", "rev-parse", "--verify", "--end-of-options",
                                          args.baseline + "^{commit}"], cwd=ROOT, text=True).strip()
        table = subprocess.check_output(["git", "show", commit + ":data/progress.csv"], cwd=ROOT, text=True)
    except subprocess.CalledProcessError:
        parser.exit(1, "could not load the requested baseline progress table\n")
    return {r["address"]: r["result"] for r in csv.DictReader(io.StringIO(table)) if r["result"] in KEPT}


if __name__ == "__main__":
    main()
