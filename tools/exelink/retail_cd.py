#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reconstruct retail CD 1.001 link metadata on a pinned image and verify its full SHA-256."""
import argparse
import hashlib
import struct
import tempfile
from pathlib import Path

import pefile

RETAIL_SHA256 = "b29c47a94d6d414fad3b53ab0f9ebcd0ce22f0a98ca2be6f0c6920c4dd7e2fe2"
# Historical object inventory in link order, decoded from the CD Rich header.
# These triples describe the original build, not the objects in the hybrid link.
PRODUCTS = (
    (12, 7291, 18), (11, 8168, 12), (10, 8168, 189), (4, 8447, 15),
    (0, 0, 21), (19, 8022, 13), (19, 8034, 27), (1, 0, 338),
    (11, 8447, 513), (10, 8447, 1), (6, 1735, 1), (14, 7299, 48),
)
TIMESTAMP = 0x3BDF544E
# The shipped checksum is stale. Computing it over the final file gives 0x4a45d7.
SHIPPED_CHECKSUM = 0x4A6EAB


def rotate_left(value, count):
    shift = count % 32
    return ((value << shift) | (value >> (32 - shift))) & 0xffffffff


def rich_header(dos_stub):
    key = len(dos_stub)
    for pos, byte in enumerate(dos_stub):
        if not 0x3c <= pos < 0x40:  # e_lfanew is filled in after the Rich block
            key += rotate_left(byte, pos)
    words = [int.from_bytes(b"DanS", "little"), 0, 0, 0]
    for product, build, count in PRODUCTS:
        comp_id = product << 16 | build
        key += rotate_left(comp_id, count)
        words.extend((comp_id, count))
    key &= 0xffffffff
    encoded = b"".join(struct.pack("<I", word ^ key) for word in words)
    return encoded + struct.pack("<4sI", b"Rich", key) + bytes(16)


def reconstruct(image):
    with pefile.PE(data=image, fast_load=True) as pe:
        first_raw = min(s.PointerToRawData for s in pe.sections if s.SizeOfRawData)
        if (first_raw != 0x1000 or len(image) != 0x497000
                or pe.get_overlay_data_start_offset() is not None):
            raise ValueError("expected the pinned CD 1.001 section layout without a trailer")
        rdata = next((s for s in pe.sections if s.Name.rstrip(b"\0") == b".rdata"), None)
        if rdata is None:
            raise ValueError("missing .rdata")
        # IMAGE_DEBUG_MISC has a MAX_PATH buffer. The CD record retains the old
        # executable name after the terminating NUL of its separate-debug filename.
        trailer = struct.pack("<III260s", 1, 272, 0, b"tsun.dbg\0SUN.exe")
        directory = struct.pack("<IIHHIIII", 0, TIMESTAMP, 0, 0, 4, len(trailer), 0, len(image))
        data = rdata.get_data()
        if data.count(directory) != 1:
            raise ValueError("expected one retail MISC debug directory in linked .rdata")
        debug_rva = rdata.VirtualAddress + data.index(directory)

        dos = bytearray(image[:0x80])  # LINK's standard DOS stub
        rich = rich_header(dos)
        pe_start = len(dos) + len(rich)
        struct.pack_into("<I", dos, 0x3c, pe_start)
        old_start = pe.DOS_HEADER.e_lfanew
        end = pe.sections[-1].get_file_offset() + pe.sections[-1].sizeof()
        if end > first_raw or any(image[end:first_raw]):
            raise ValueError("unexpected data after linked PE section headers")
        header = bytearray(image[old_start:end])
        coff = pe.FILE_HEADER.get_file_offset() - old_start
        struct.pack_into("<I", header, coff + 4, TIMESTAMP)
        struct.pack_into("<H", header, coff + 18, pe.FILE_HEADER.Characteristics | 0x0200)
        debug_index = pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_DEBUG"]
        if len(pe.OPTIONAL_HEADER.DATA_DIRECTORY) <= debug_index:
            raise ValueError("missing PE debug directory slot")
        debug = pe.OPTIONAL_HEADER.DATA_DIRECTORY[debug_index]
        struct.pack_into("<II", header, debug.get_file_offset() - old_start, debug_rva, len(directory))
        checksum_at = pe.OPTIONAL_HEADER.get_field_absolute_offset("CheckSum") - old_start
        struct.pack_into("<I", header, checksum_at, SHIPPED_CHECKSUM)

    result = (dos + rich + header).ljust(first_raw, b"\0") + image[first_raw:] + trailer
    digest = hashlib.sha256(result).hexdigest()
    if digest != RETAIL_SHA256:
        raise ValueError(f"whole-file SHA-256 {digest}, expected {RETAIL_SHA256}")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path, help="pinned image.exe under build/exelink/")
    args = parser.parse_args()
    image = args.image.resolve()
    work = Path(__file__).resolve().parents[2] / "build/exelink"
    if work.resolve() not in image.parents:
        parser.error("the generated executable must stay under build/exelink/")
    output = image.with_name("gamemd-cd-1001.exe")
    if output == image:
        parser.error("supply the unmodified linker output")
    try:
        result = reconstruct(image.read_bytes())
    except (OSError, ValueError, pefile.PEFormatError) as exc:
        parser.exit(1, f"{exc}\n")
    with tempfile.NamedTemporaryFile(dir=image.parent, delete=False) as tmp:
        tmp.write(result)
    Path(tmp.name).replace(output)
    print(f"{RETAIL_SHA256}  {output}")


if __name__ == "__main__":
    main()
