#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Score proposed absolute address changes against retail without relinking.

Supply the fixed native image, a /FIXED:NO link of the same inputs, the retail
image and one or more CSV plans. Each plan lists site,before,after as PE32 VAs.
Site is the address of the four-byte operand; before and after include its
addend. Plans are independent. The score assumes code layout stays fixed.
"""
import argparse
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


def score(plan, sites, start, native, retail):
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
        for old, new, target in zip(native[at:at+4], struct.pack("<I", after), retail[at:at+4]):
            recovered += old != target and new == target
            lost += old == target and new != target
    return recovered, lost


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for name in ("native", "witness", "retail"):
        parser.add_argument(name, type=Path)
    parser.add_argument("plans", nargs="+", type=Path)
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
        for path in args.plans:
            gained, lost = score(read_plan(path), sites, start, native, retail)
            print(f"{path}: recovered {gained}, lost {lost}, "
                  f"predicted differing .text bytes {baseline - gained + lost} (baseline {baseline})")
    except (OSError, VerifyError, ValueError, csv.Error) as exc:
        parser.exit(1, f"score_address_moves: {exc}\n")


if __name__ == "__main__":
    main()
