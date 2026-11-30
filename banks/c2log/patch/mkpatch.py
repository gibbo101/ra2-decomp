"""Build build/c2log/BIN/C2.DLL: the toolchain's C2.DLL with the logging stubs of cave.asm.

Reads the pristine DLL from the main checkout's toolchain (never written), checks every
hook site still holds the expected bytes, and writes only the copy. Needs nasm.
usage: python3 build/c2log/patch/mkpatch.py
"""
import hashlib
import re
import struct
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
C2LOG = HERE.parent
ROOT = C2LOG.parent.parent
SOURCE = ROOT / "toolchain/vc6sp3/BIN/C2.DLL"
TARGET = C2LOG / "BIN/C2.DLL"
SHA256 = "a0cc45f83fd0ed009aa4f43df5598105a1049ad9675de0b1089be7cce7d3c153"
CAVE = 0x10798200
CAVE_END = 0x10799000
TEXT_HEADER = 0x1E8

# site, stub label, original bytes replaced by the jump (the stub re-executes them)
HOOKS = [
    (0x1072D3EF, "hook_fn", "a1 54 d8 79 10"),
    (0x10722463, "hook_pass", "83 ec 2c 53 55"),
    (0x107225AB, "hook_blk", "0f af 74 24 24"),
    (0x10722C19, "hook_use", "8b c7 8b 5e 3c"),
    (0x107229B0, "hook_def", "8b d0 8b 5e 3c"),
    (0x107226CC, "hook_u164", "0f af 44 24 24"),
    (0x1072285B, "hook_d163", "0f af 44 24 24"),
    (0x107245A7, "hook_insert", "8b d5 8b ce e8 6a f1 ff ff"),
    (0x1072D681, "hook_pop", "8b 41 14 8b f1"),
    (0x1072D5C5, "hook_split", "e8 f2 12 01 00"),
    (0x10724748, "hook_choose", "8d 04 fd 00 00 00 00"),
    (0x1072D52B, "hook_end", "8b 4c 24 14 e8 4b 4f fd ff"),
]


def va2off(va: int) -> int:
    return va - 0x10701000 + 0x2000


def labels(listing: str) -> dict[str, int]:
    out, pending = {}, []
    for line in listing.splitlines():
        m = re.match(r"\s*\d+\s+([0-9A-F]{8})\s", line)
        lab = re.match(r"\s*\d+\s+(?:[0-9A-F]{8}\s+\S+\s+)?(hook_\w+|logf|flush):", line)
        if lab:
            pending.append(lab.group(1))
        if m and pending:
            for name in pending:
                out[name] = CAVE + int(m.group(1), 16)
            pending = []
    return out


def main() -> None:
    raw = SOURCE.read_bytes()
    if hashlib.sha256(raw).hexdigest() != SHA256:
        sys.exit(f"{SOURCE} is not the expected C2.DLL")
    d = bytearray(raw)
    bin_path, lst_path = HERE / "cave.bin", HERE / "cave.lst"
    subprocess.run(["nasm", "-f", "bin", "-l", str(lst_path), "-o", str(bin_path), str(HERE / "cave.asm")],
                   check=True)
    cave = bin_path.read_bytes()
    where = labels(lst_path.read_text())
    bin_path.unlink()
    lst_path.unlink()
    if CAVE + len(cave) > CAVE_END:
        sys.exit(f"stubs are {len(cave)} bytes, past the end of the free space")
    if any(d[va2off(CAVE):va2off(CAVE_END)]):
        sys.exit("the free space after .text is not empty")
    d[va2off(CAVE):va2off(CAVE) + len(cave)] = cave
    struct.pack_into("<I", d, TEXT_HEADER + 8, 0x98000)
    for site, label, orig in HOOKS:
        want = bytes.fromhex(orig)
        at = va2off(site)
        if bytes(d[at:at + len(want)]) != want:
            sys.exit(f"0x{site:08x}: unexpected bytes")
        rel = where[label] - (site + 5)
        d[at:at + len(want)] = b"\xe9" + struct.pack("<i", rel) + b"\x90" * (len(want) - 5)
    TARGET.write_bytes(d)
    print(f"{TARGET}: {len(cave)} bytes of stubs, {len(HOOKS)} hooks")


if __name__ == "__main__":
    main()
