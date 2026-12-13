#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Score proposed absolute address changes against retail without relinking.

Supply the fixed native image, a /FIXED:NO link of the same inputs, the retail
image and one or more CSV plans. Each plan lists site,before,after as PE32 VAs.
Site is the address of the four-byte operand; before and after include its
addend. Plans are independent. The score assumes code layout stays fixed.
"""
import argparse
from bisect import bisect_right
from collections import Counter
import csv
from pathlib import Path
import struct

from verify_vtable import VerifyError, pe_header_layout, pe_sections


def code(image):
    base, sections = pe_sections(image)
    coff, _, _, _ = pe_header_layout(image)
    if struct.unpack_from("<H", image, coff)[0] != 0x14C:
        raise VerifyError("expected an x86 image")
    text = [s for s in sections if s[0] == ".text"]
    if len(text) != 1:
        raise VerifyError("expected one .text section")
    _, address, size, offset, raw_size = text[0]
    if not 0 < size <= raw_size:
        raise VerifyError("expected file-backed .text")
    return base, address, image[offset:offset + size]


def operand_sites(witness, start, size):
    base, sections = pe_sections(witness)
    _, opt, table, _ = pe_header_layout(witness)
    if table - opt < 144 or struct.unpack_from("<I", witness, opt + 92)[0] < 6:
        raise VerifyError("missing base relocation directory")
    rva, length = struct.unpack_from("<II", witness, opt + 136)
    offsets = [raw + base + rva - addr for _, addr, width, raw, disk in sections
               if addr <= base + rva and base + rva + length <= addr + min(width, disk)]
    if not rva or not length or len(offsets) != 1:
        raise VerifyError("base relocation directory must be file-backed")
    cursor, = offsets
    limit = cursor + length
    sites = set()
    while cursor < limit:
        if limit - cursor < 8:
            raise VerifyError("truncated relocation block header")
        page, block = struct.unpack_from("<II", witness, cursor)
        if page % 4096 or block < 8 or block % 2 or block > limit - cursor:
            raise VerifyError("invalid relocation block")
        for (entry,) in struct.iter_unpack("<H", witness[cursor + 8:cursor + block]):
            kind, offset = divmod(entry, 4096)
            if kind == 0:  # IMAGE_REL_BASED_ABSOLUTE padding
                continue
            if kind != 3:
                raise VerifyError(f"unsupported x86 base relocation type {kind}")
            address = base + page + offset
            if start - 3 <= address < start + size:
                if not start <= address <= start + size - 4:
                    raise VerifyError("relocation crosses the .text boundary")
                if any(address + i in sites for i in range(-3, 4)):
                    raise VerifyError("overlapping .text relocations")
                sites.add(address)
        cursor += block
    return sites


def read_plan(path):
    with path.open(newline="") as handle:
        rows = csv.DictReader(handle)
        if rows.fieldnames != ["site", "before", "after"]:
            raise ValueError("expected CSV header site,before,after")
        for row in rows:
            try:
                if None in row:
                    raise ValueError("unexpected field")
                yield tuple(int(row[key], 0) for key in rows.fieldnames)
            except (TypeError, ValueError) as exc:
                raise ValueError(f"{path}:{rows.line_num}: invalid address row") from exc


def function_index(path, start, native, retail):
    """Count differing bytes per manifest function once, independently of the plans."""
    with path.open(newline="") as handle:
        rows = csv.DictReader(handle)
        if not rows.fieldnames or not {"address", "size"}.issubset(rows.fieldnames):
            raise ValueError("manifest requires address and size columns")
        try:
            ranges = sorted((int(row["address"], 0), int(row["size"])) for row in rows)
        except (ValueError, TypeError) as exc:
            raise ValueError("invalid manifest address or size") from exc
    if not ranges:
        raise ValueError("empty function manifest")
    functions = {}
    previous = start
    for address, size in ranges:
        offset = address - start
        if size <= 0 or address < previous or offset + size > len(native):
            raise ValueError(f"{address:#x}: invalid or overlapping function range")
        before = native[offset:offset + size]
        target = retail[offset:offset + size]
        previous = address + size
        functions[address] = previous, sum(a != b for a, b in zip(before, target))
    return list(functions), functions


def function_changes(index, changes):
    """Aggregate byte deltas before deciding whether a whole function changed status."""
    starts, functions = index
    delta = Counter()
    for address, difference in changes.items():
        i = bisect_right(starts, address) - 1
        if i >= 0 and address < functions[starts[i]][0]:
            delta[starts[i]] += difference
    gained, lost = [], []
    for address in sorted(delta):
        _, before = functions[address]
        after = before + delta[address]
        if before and not after:
            gained.append(address)
        elif after and not before:
            lost.append(address)
    return gained, lost


def score(plan, sites, start, native, retail, changes=None):
    recovered = lost = 0
    visited = set()
    for site, before, after in plan:
        if site not in sites or site in visited:
            raise ValueError(f"{site:#x}: missing or repeated HIGHLOW operand")
        visited.add(site)
        at = site - start
        if before != struct.unpack_from("<I", native, at)[0]:
            raise ValueError(f"{site:#x}: current operand differs from plan")
        if not 0 <= after <= 0xFFFFFFFF:
            raise ValueError(f"{site:#x}: proposed operand outside PE32")
        proposed = struct.pack("<I", after)
        for i, (old, new, target) in enumerate(zip(native[at:at+4], proposed, retail[at:at+4])):
            if changes is not None and (old == target) != (new == target):
                changes[site + i] = 1 if old == target else -1
            recovered += old != target and new == target
            lost += old == target and new != target
    return recovered, lost


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for name in ("native", "witness", "retail"):
        parser.add_argument(name, type=Path)
    parser.add_argument("plans", nargs="+", type=Path)
    parser.add_argument("--manifest", type=Path, help="report changes to byte-exact manifest functions")
    args = parser.parse_args(argv)
    try:
        base, start, native = code(args.native.read_bytes())
        witness = args.witness.read_bytes()
        if code(witness) != (base, start, native):
            raise VerifyError("relocation witness differs in base, .text address, size or bytes")
        retail_base, retail_start, retail = code(args.retail.read_bytes())
        if (base, start, len(native)) != (retail_base, retail_start, len(retail)):
            raise VerifyError("retail .text layout differs")
        sites = operand_sites(witness, start, len(native))
        baseline = sum(a != b for a, b in zip(native, retail))
        index = function_index(args.manifest, start, native, retail) if args.manifest else None
        for path in args.plans:
            changes = {} if index else None
            gained, lost = score(read_plan(path), sites, start, native, retail, changes)
            print(f"{path}: recovered {gained}, lost {lost}, "
                  f"predicted differing .text bytes {baseline - gained + lost} (baseline {baseline})")
            if index:
                wins, losses = function_changes(index, changes)
                print(f"  exact functions gained {len(wins)}, lost {len(losses)}")
                for address in losses:
                    print(f"  lost {address:#010x}")
    except (OSError, VerifyError, ValueError, csv.Error) as exc:
        parser.exit(1, f"score_address_moves: {exc}\n")


if __name__ == "__main__":
    main()
