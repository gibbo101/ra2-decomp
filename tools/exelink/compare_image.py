#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare a linked image with the pinned retail image, section by section.

IMAGE must contain the same sections at the same addresses. Each section is compared
through its virtual extent, including any zero-initialized tail. Prints the sections' sizes against retail's and the differing byte ranges (ranges closer
than --merge bytes are joined). The entry point, loader directories, subsystem and section permissions must also agree with retail.

With a placement.json (link.py --hybrid writes one next to image.exe) it also reports, per section, how
many bytes of the image come from compiled project objects, from toolchain libraries and from retail fill.

Usage:  GAMEMD_BINARY=gamemd.exe tools/exelink/compare_image.py IMAGE [--merge 16] [--limit 20] [--placement P] [--json OUT]
"""
import argparse
import json
import os
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import hybrid  # noqa: E402
from verify_vtable import VerifyError, pe_header_layout, pe_sections  # noqa: E402


def image_sections(data):
    """[(name, VA, virtual size, file bytes)] of a PE image."""
    _, sections = pe_sections(data)
    return [(name, va, size, data[ptr:ptr + min(size, rawsize)])
            for name, va, size, ptr, rawsize in sections]


def loader_fields(data):
    """PE32 fields which describe how the executable is mapped and entered."""
    coff, opt, table, count = pe_header_layout(data)
    if table - opt < 96:
        raise VerifyError("truncated PE32 loader fields")
    directories = struct.unpack_from("<I", data, opt + 92)[0]
    if directories > (table - opt - 96) // 8:
        raise VerifyError("PE data directory count exceeds optional header")
    fields = {
        "machine": struct.unpack_from("<H", data, coff)[0],
        "entry point RVA": struct.unpack_from("<I", data, opt + 16)[0],
        "image base": struct.unpack_from("<I", data, opt + 28)[0],
        "image size": struct.unpack_from("<I", data, opt + 56)[0],
        "subsystem": struct.unpack_from("<H", data, opt + 68)[0],
    }
    # The debug record and certificate table may differ between links.
    for index, name in ((0, "export"), (1, "import"), (2, "resource"), (3, "exception"),
                        (5, "base relocation"), (9, "TLS"), (10, "load configuration"),
                        (11, "bound import"), (12, "import address table"), (13, "delay import"),
                        (14, "CLR runtime")):
        fields[name + " directory"] = (struct.unpack_from("<II", data, opt + 96 + 8 * index)
                                       if index < directories else (0, 0))
    for i in range(count):
        section = table + 40 * i
        name = data[section:section + 8].rstrip(b"\0").decode("ascii", errors="replace")
        flags = struct.unpack_from("<I", data, section + 36)[0]
        fields[name + " permissions"] = flags & 0xE0000000  # execute, read, write
    return fields


def differing_ranges(ours, want, merge=16):
    """[(start, end)] where the byte strings differ (equal length), nearby ranges joined."""
    ranges, start = [], None
    for k, (a, b) in enumerate(zip(ours, want)):
        if a != b and start is None:
            start = k
        elif a == b and start is not None:
            ranges.append([start, k])
            start = None
    if start is not None:
        ranges.append([start, len(ours)])
    joined = []
    for lo, hi in ranges:
        if joined and lo - joined[-1][1] < merge:
            joined[-1][1] = hi
        else:
            joined.append([lo, hi])
    return [tuple(r) for r in joined]


def compare(image, retail, merge=16):
    """{section: {"va", "vsize", "retail_vsize", "diff_bytes", "ranges": [(VA, length)]}}"""
    sections = image_sections(image)
    names = [name for name, *_ in sections]
    if len(set(names)) != len(names):
        raise VerifyError("duplicate linked section name")
    missing = retail.by_name.keys() - set(names)
    extra = set(names) - retail.by_name.keys()
    if missing or extra:
        raise VerifyError(f"section inventory differs: missing {sorted(missing)}, unexpected {sorted(extra)}")
    actual = loader_fields(image)
    for field, expected in loader_fields(retail.pe).items():
        if actual[field] != expected:
            raise VerifyError(f"{field}: linked {actual[field]}, expected {expected}")
    out = {}
    for name, va, vsize, data in sections:
        expected_va, expected_size, _, rawsize = retail.by_name[name]
        if va != expected_va:
            raise VerifyError(f"{name} starts at {va:#x}, expected {expected_va:#x}")
        # Compare the common virtual extent, skipping the tail where both sides read as zeros.
        # A virtual-size mismatch is reported separately, even when the common bytes match.
        length = min(vsize, expected_size, max(len(data), rawsize))
        data = data[:length].ljust(length, b"\0")
        want = retail.fill(va, length) if length else b""
        ranges = differing_ranges(data, want, merge)
        out[name] = {"va": va, "vsize": vsize, "retail_vsize": expected_size,
                     "diff_bytes": sum(a != b for a, b in zip(data, want)),
                     "ranges": [(va + lo, hi - lo) for lo, hi in ranges]}
    return out


def origin_counts(sections, pieces):
    """{section: {"vsize", "file", "project", "library", "retail"}} from placement pieces.

    sections: [(name, VA, virtual size, file bytes)]; pieces: [[section, VA, size, origin, name]] for every
    byte that does not come from the pinned image (origin "project": compiled project objects, "library":
    toolchain library members, "linker": native section alignment). Every other byte of the section is retail fill. Counts are bytes of the
    virtual size, so an uninitialised symbol past the file-backed part counts too."""
    out = {}
    for name, va, vsize, data in sections:
        counts = {"project": 0, "library": 0}
        for pname, pva, size, origin, _ in pieces:
            if pname != name:
                continue
            lo, hi = max(pva, va), min(pva + size, va + vsize)
            if hi > lo:
                counts[origin] = counts.get(origin, 0) + hi - lo
        out[name] = {"vsize": vsize, "file": len(data), **counts, "retail": vsize - sum(counts.values())}
    return out


def print_origins(counts):
    print("bytes by origin (of virtual size)")
    totals = {}
    for name, c in list(counts.items()) + [("total", None)]:
        if not (totals if c is None else c).get("vsize"):
            print(f"{name:7} {0:9} bytes")
            continue
        if c is None:
            c = totals
        else:
            for k, v in c.items():
                totals[k] = totals.get(k, 0) + v
        size = c['vsize'] or 1
        padding = f"linker {c['linker']:7} ({100 * c['linker'] / size:5.2f}%)  " if c.get("linker") else ""
        print(f"{name:7} {c['vsize']:9} project {c['project']:9} ({100 * c['project'] / size:5.2f}%)  "
              f"library {c['library']:8} ({100 * c['library'] / size:5.2f}%)  {padding}"
              f"retail fill {c['retail']:9} ({100 * c['retail'] / size:5.2f}%)")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("image", type=Path)
    ap.add_argument("--merge", type=int, default=16)
    ap.add_argument("--limit", type=int, default=20, help="ranges to print per section")
    ap.add_argument("--json", type=Path, help="also write the per-section result and the bytes by origin here")
    ap.add_argument("--placement", type=Path, help="placement.json written by link.py --hybrid "
                    "(default: next to IMAGE when present): reports the bytes by origin")
    args = ap.parse_args(argv)
    binary = os.environ.get("GAMEMD_BINARY")
    if not binary:
        raise SystemExit("compare_image: GAMEMD_BINARY is not set")
    image = args.image.read_bytes()
    try:
        result = compare(image, hybrid.Retail(binary), args.merge)
    except VerifyError as exc:
        print(f"image comparison failed: {exc}", file=sys.stderr)
        if args.json:
            args.json.write_text(json.dumps({"identical": False, "sections": {}, "origins": None,
                                             "error": str(exc)}, indent=1) + "\n")
        return 1
    clean = True
    for name, r in result.items():
        same_size = r["vsize"] == r["retail_vsize"]
        clean &= same_size and not r["diff_bytes"]
        print(f"{name:7} VA 0x{r['va']:X} virtual size 0x{r['vsize']:X} (retail "
              f"{'0x%X' % r['retail_vsize'] if r['retail_vsize'] is not None else 'absent'}) "
              f"differing bytes {r['diff_bytes']} in {len(r['ranges'])} ranges")
        for va, length in r["ranges"][:args.limit]:
            print(f"    0x{va:X} +0x{length:X}")
    placement = args.placement or args.image.with_name("placement.json")
    origins = None
    if placement.is_file():
        origins = origin_counts(image_sections(image), json.loads(placement.read_text())["pieces"])
        print_origins(origins)
    if args.json:
        args.json.write_text(json.dumps({
            "identical": clean, "origins": origins,
            "sections": {n: {"va": r["va"], "vsize": r["vsize"], "retail_vsize": r["retail_vsize"],
                             "diff_bytes": r["diff_bytes"], "ranges": len(r["ranges"])} for n, r in result.items()}},
            indent=1, sort_keys=True) + "\n")
    return 0 if clean else 1


if __name__ == "__main__":
    sys.exit(main())
