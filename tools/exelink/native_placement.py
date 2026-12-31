#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Build a native ordering map from the retail-text objects and prepare.py inputs.

Read-only with respect to the objects. The map records verified data ranges and
unambiguous code anchors for the native passes. It has no pinned image, stub
objects, import table or resource contributions. Expected alignment is
reported separately from the verified symbol ranges.
"""
import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path

import coffgen
import datasource
import hybrid
import libdata
import link
import link_diag
import paths
import pindata
import rttimap
import stubgen
import taillink
from verify_vtable import parse_coff


def code_anchors(rows):
    """A name used at several addresses cannot anchor WOnline's DIR32 checks."""
    counts = Counter(row["sym"] for row in rows)
    return [[".text", int(r["addr"], 16), int(r["len"], 16), "project", r["sym"]]
            for r in rows if counts[r["sym"]] == 1]


def code_labels(symbols, rows):
    """Resolve local jump-table targets inside matched functions in a shared .text."""
    spans = defaultdict(list)
    starts = defaultdict(list)
    for symbol in symbols.values():
        if symbol["section"] > 0:
            starts[symbol["name"]].append(symbol)
    for row in rows:
        definitions = starts.get(row["sym"], ())
        if len(definitions) == 1:
            entry, = definitions
            start = entry["value"]
            spans[entry["section"]].append((start, start + int(row["len"], 16), int(row["addr"], 16)))
    labels = {}
    for symbol in symbols.values():
        name = symbol["name"]
        if symbol["storage_class"] != datasource.CLASS_LABEL or len(starts[name]) != 1:
            continue
        offset = symbol["value"]
        targets = {va + offset - start for start, end, va in spans[symbol["section"]] if start <= offset < end}
        if len(targets) == 1:
            labels[name] = targets.pop()
    return labels


def object_candidates(path, scoped, rows, pins, addresses, rtti, retail, regions):
    parsed = parse_coff(path)
    for row in rows:
        if hybrid.function_matches(parsed, row["sym"], int(row["addr"], 16), int(row["len"], 16), retail) is not True:
            raise ValueError(f"{path.name}: missing, ambiguous or mismatched function {row['sym']}")
    raw, _, symbols, _ = parsed
    local = stubgen.object_data_bindings(symbols, scoped)
    own = pins["object"].get(path, {})

    def address_of(index, symbol):
        if index in own:
            return own[index][1]
        if index in local:
            return local[index]
        if symbol["storage_class"] == coffgen.CLASS_EXTERNAL:
            name = symbol["name"]
            for table in (pins["global"], pins["comdat"], addresses):
                if name in table:
                    return table[name]
            return rtti.address(name)
        return None

    resolver = datasource.Resolver(code_labels(symbols, rows), pins["global"], pins["calls"], addresses, rtti)
    return datasource.candidates(path, parsed, raw, address_of, resolver, retail, regions,
                                 ("string", "float"))[0]


def derive(objdir):
    link_diag.object_paths(objdir)
    index = json.loads((objdir / "objects.json").read_text())
    pe, _, sections = pindata.load_retail(paths.RETAIL)
    retail = hybrid.Retail(paths.RETAIL)
    rows = link.load_manifest()
    sources = {item["source"] for item in index["objects"]}
    if not rows or any(r["status"] != "matched" or r["tu"] not in sources for r in rows):
        raise ValueError("native placement requires a complete matched manifest")
    pins = pindata.derive(objdir, index, rows, pe, sections)
    bindings, _, scoped = stubgen.load_bindings(rows)
    addresses = {name: va for name, (va, _) in bindings.items()}
    tables = (addresses, pins["comdat"], pins["global"])
    vtables = {n: va for table in tables for n, va in table.items() if n.startswith("??_7")}
    info = json.loads(paths.RTTI_CLASSES.read_text())
    rtti = rttimap.RttiNames(retail, info["classes"], vtables, info["type_descriptors_without_locator"])
    regions = datasource.Regions(retail)
    by_source = defaultdict(list)
    for row in rows:
        by_source[row["tu"]].append(row)
    candidates = []
    for item in index["objects"]:
        path = objdir / item["object"]
        source = item["source"]
        candidates.extend(object_candidates(path, scoped.get(source, {}), by_source[source],
                                            pins, addresses, rtti, retail, regions))
    pieces, _ = datasource.assign(candidates, [])
    layout = taillink.load_layout()
    resolver = datasource.Resolver(pins["global"], pins["calls"], addresses, rtti)
    pieces.extend(libdata.placements(paths.LIBDIR, layout, {}, resolver, retail, regions, pieces,
                                     search_guids=True, tail_image=(pe, sections)))
    pieces.sort(key=lambda piece: piece["va"])
    placement = code_anchors(rows)
    symbols = link.add_data_pieces(placement, pieces, retail)
    padding = [[section, va - size, size, align] for va, (section, size, align)
               in datasource.input_padding(pieces, retail).items()]
    if tail := datasource.bss_transition(pieces, retail):
        end, va, align = tail
        padding.append([".data", end, va - end, align])
    thunks = [[t["name"], int(t["addr"], 16)] for t in layout["thunks"] if t["name"]]
    return {"pieces": placement, "symbols": symbols, "thunk_names": thunks, "input_padding": padding}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--objdir", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    out = args.out.resolve()
    if paths.WORK.resolve() not in out.parents or out.name != "placement.json":
        parser.error("--out must name a placement.json under build/exelink/")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.unlink(missing_ok=True)
    inventory = derive(args.objdir.resolve())
    out.write_text(json.dumps(inventory) + "\n")
    print(f"{len(inventory['symbols'])} native data symbol rows written to {out}")


if __name__ == "__main__":
    main()
