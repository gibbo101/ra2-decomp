#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reconstruct retail CD 1.001 link metadata on a linked image and verify its full SHA-256."""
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


MAPPED_END = 0x497000
DEBUG_ENTRY = struct.Struct("<IIHHIIII")
# The MAX_PATH buffer retains part of the old executable name after its NUL.
MISC_TRAILER = struct.pack("<III260s", 1, 272, 0, b"tsun.dbg\0SUN.exe")
# The stripped CD retains the FPO and CodeView descriptors outside the
# advertised directory. Their streams are absent from the shipped file.
CD_DEBUG_STREAMS = ((4, len(MISC_TRAILER)), (3, 310320), (2, 30221832))


def debug_descriptors(offset=MAPPED_END):
    entries = []
    for kind, width in CD_DEBUG_STREAMS:
        entries.append(DEBUG_ENTRY.pack(0, TIMESTAMP, 0, 0, kind, width, 0, offset))
        offset += width
    return b"".join(entries)


def native_debug_offset(pe, image, rdata, end_raw=MAPPED_END):
    """Validate the three consecutive external streams written by VC6 LINK."""
    if pe.get_overlay_data_start_offset() != end_raw:
        raise ValueError("expected the native CD 1.001 debug overlay")
    debug = pe.OPTIONAL_HEADER.DATA_DIRECTORY[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_DEBUG"]]
    offset = debug.VirtualAddress - rdata.VirtualAddress
    if (debug.Size != len(CD_DEBUG_STREAMS) * DEBUG_ENTRY.size or offset < 0
            or offset + debug.Size > rdata.SizeOfRawData):
        raise ValueError("expected three LINK debug records in .rdata")
    start = rdata.PointerToRawData + offset
    cursor = end_raw
    for index, (expected_kind, _) in enumerate(CD_DEBUG_STREAMS):
        entry = DEBUG_ENTRY.unpack_from(image, start + index * DEBUG_ENTRY.size)
        flags, stamp, major, minor, kind, width, rva, offset = entry
        if ((flags, major, minor, kind, rva, offset) != (0, 0, 0, expected_kind, 0, cursor)
                or stamp != pe.FILE_HEADER.TimeDateStamp or not width or cursor + width > len(image)):
            raise ValueError("unexpected LINK debug stream descriptor")
        if kind == 4 and (width != len(MISC_TRAILER)
                          or struct.unpack_from("<II", image, cursor) != (1, width)
                          or image[cursor + 8]):
            raise ValueError("unexpected LINK MISC debug stream")
        cursor += width
    if cursor != len(image):
        raise ValueError("unexpected bytes after the LINK debug streams")
    return start


def reconstruct_metadata(image, *, native=False, any_extent=False):
    """Finish the CD release envelope while keeping the linked program bytes.

    With any_extent, the envelope follows the image's own section extent instead of the CD's."""
    with pefile.PE(data=image, fast_load=True) as pe:
        first_raw = min(s.PointerToRawData for s in pe.sections if s.SizeOfRawData)
        end_raw = max(s.PointerToRawData + s.SizeOfRawData for s in pe.sections if s.SizeOfRawData)
        if first_raw != 0x1000 or (end_raw != MAPPED_END and not any_extent):
            mode = "native" if native else "pinned"
            raise ValueError(f"expected the {mode} CD 1.001 section layout")
        rdata = next((s for s in pe.sections if s.Name.rstrip(b"\0") == b".rdata"), None)
        if rdata is None:
            raise ValueError("missing .rdata")
        debug_index = pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_DEBUG"]
        if len(pe.OPTIONAL_HEADER.DATA_DIRECTORY) <= debug_index:
            raise ValueError("missing PE debug directory slot")
        debug = pe.OPTIONAL_HEADER.DATA_DIRECTORY[debug_index]

        payload = image[first_raw:end_raw]
        descriptors = debug_descriptors(end_raw)
        if native:
            start = native_debug_offset(pe, image, rdata, end_raw) - first_raw
            payload = payload[:start] + descriptors + payload[start + len(descriptors):]
            debug_rva = debug.VirtualAddress
        else:
            if len(image) != end_raw or pe.get_overlay_data_start_offset() is not None:
                raise ValueError("expected the pinned CD 1.001 section layout without a trailer")
            data = rdata.get_data()
            directory = descriptors[:DEBUG_ENTRY.size]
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
        struct.pack_into("<II", header, debug.get_file_offset() - old_start, debug_rva, DEBUG_ENTRY.size)
        checksum_at = pe.OPTIONAL_HEADER.get_field_absolute_offset("CheckSum") - old_start
        struct.pack_into("<I", header, checksum_at, SHIPPED_CHECKSUM)

    return (dos + rich + header).ljust(first_raw, b"\0") + payload + MISC_TRAILER


def count_differences(actual, expected):
    """Differing bytes over the common length plus the length difference, and the first one."""
    count = sum(a != b for a, b in zip(actual, expected)) + abs(len(actual) - len(expected))
    if not count:
        return 0, None
    first = next((i for i, (a, b) in enumerate(zip(actual, expected)) if a != b),
                 min(len(actual), len(expected)))
    return count, first


def address_bytes(actual, expected, low, high):
    """Count differing bytes inside a dword that holds an address in [low, high) in both images."""
    count = 0
    for i in range(min(len(actual), len(expected))):
        if actual[i] != expected[i] and any(
                low <= int.from_bytes(actual[s:s + 4], "little") < high
                and low <= int.from_bytes(expected[s:s + 4], "little") < high
                for s in range(max(i - 3, 0), i + 1)):
            count += 1
    return count


def structure_fields(structure, prefix):
    for keys in structure.__keys__:
        yield prefix + keys[0], getattr(structure, keys[0])


def header_fields(pe):
    """Every PE header value, with data directories and sections keyed by name."""
    fields = dict(structure_fields(pe.DOS_HEADER, ""))
    fields.update(structure_fields(pe.FILE_HEADER, ""))
    fields.update((k, v) for k, v in structure_fields(pe.OPTIONAL_HEADER, "") if k != "DATA_DIRECTORY")
    for entry in pe.OPTIONAL_HEADER.DATA_DIRECTORY:
        name = entry.name.replace("IMAGE_DIRECTORY_ENTRY_", "")
        fields.update(structure_fields(entry, f"directory {name}."))
    for section in pe.sections:
        name = section.Name.rstrip(b"\0").decode("ascii", "replace")
        fields.update((k, v) for k, v in structure_fields(section, f"{name}.") if not k.endswith(".Name"))
    return fields


def file_differences(result, reference):
    """Count file differences, comparing each section from its own start in either file."""
    lines = []
    total = 0

    def compare(label, actual, expected, base, data_range=None):
        nonlocal total
        count, first = count_differences(actual, expected)
        if count:
            line = f"{label}: differing bytes {count}, first file offset 0x{base + first:X}"
            if data_range:
                line += f", {address_bytes(actual, expected, *data_range)} in data addresses"
            lines.append(line)
            total += count

    with pefile.PE(data=reference, fast_load=True) as cd, pefile.PE(data=result, fast_load=True) as linked:
        ours = {s.Name: s for s in linked.sections}
        cd_end = linked_end = 0
        base = cd.OPTIONAL_HEADER.ImageBase
        for section in sorted(cd.sections, key=lambda s: s.PointerToRawData):
            name = section.Name.rstrip(b"\0").decode("ascii")
            start = section.PointerToRawData
            end = start + section.SizeOfRawData
            body = min(section.SizeOfRawData, section.Misc_VirtualSize)
            mine = ours.pop(section.Name, None)
            here = mine.PointerToRawData if mine else len(result)
            there = here + (mine.SizeOfRawData if mine else 0)
            if cd_end == 0:
                compare("headers", result[:here], reference[:start], 0)
            else:
                compare("section gap", result[linked_end:here], reference[cd_end:start], cd_end)
            code = section.Characteristics & pefile.SECTION_CHARACTERISTICS["IMAGE_SCN_CNT_CODE"]
            data_range = (base + section.VirtualAddress + section.Misc_VirtualSize,
                          base + cd.OPTIONAL_HEADER.SizeOfImage) if code else None
            compare(name, result[here:min(here + body, there)], reference[start:start + body], start, data_range)
            compare(name + " padding", result[here + body:there], reference[start + body:end], start + body)
            if mine and mine.Misc_VirtualSize != section.Misc_VirtualSize:
                lines.append(f"{name} virtual size: {mine.Misc_VirtualSize} (CD {section.Misc_VirtualSize})")
            cd_end, linked_end = end, max(linked_end, there)
        for name, extra in ours.items():
            compare(name.rstrip(b"\0").decode("ascii") + " (not in CD)",
                    result[extra.PointerToRawData:extra.PointerToRawData + extra.SizeOfRawData], b"", 0)
        compare("trailer", result[linked_end:], reference[cd_end:], cd_end)
        expected, actual = header_fields(cd), header_fields(linked)
        show = lambda value: f"0x{value:X}" if isinstance(value, int) else repr(value)
        fields = [f"{k} {show(actual[k])} (CD {show(v)})" if k in actual else f"{k} missing"
                  for k, v in expected.items() if actual.get(k) != v]
        fields += [f"{k} not in CD" for k in actual if k not in expected]
    if fields:
        lines.append("header fields that differ: " + ", ".join(fields))
    return "\n".join([f"{total} differing file bytes after CD metadata reconstruction", *lines])


def reconstruct(image, *, native=False, reference=None):
    if reference is not None and hashlib.sha256(reference).hexdigest() != RETAIL_SHA256:
        raise ValueError("comparison requires the original CD 1.001 executable")
    result = reconstruct_metadata(image, native=native, any_extent=reference is not None)
    digest = hashlib.sha256(result).hexdigest()
    if digest != RETAIL_SHA256:
        message = f"whole-file SHA-256 {digest}, expected {RETAIL_SHA256}"
        if reference is not None:
            message += "\n" + file_differences(result, reference)
        raise ValueError(message)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path, help="linker output under build/exelink/")
    parser.add_argument("--native", action="store_true", help="strip LINK's appended debug streams from a native link")
    parser.add_argument("--compare", type=Path, metavar="CD", help="on a SHA mismatch, compare with the CD executable")
    args = parser.parse_args()
    image = args.image.resolve()
    work = Path(__file__).resolve().parents[2] / "build/exelink"
    if work.resolve() not in image.parents:
        parser.error("the generated executable must stay under build/exelink/")
    output = image.with_name("gamemd-cd-1001.exe")
    if output == image:
        parser.error("supply the unmodified linker output")
    try:
        reference = args.compare.read_bytes() if args.compare else None
        result = reconstruct(image.read_bytes(), native=args.native, reference=reference)
    except (OSError, ValueError, pefile.PEFormatError) as exc:
        parser.exit(1, f"{exc}\n")
    with tempfile.NamedTemporaryFile(dir=image.parent, delete=False) as tmp:
        tmp.write(result)
    Path(tmp.name).replace(output)
    print(f"{RETAIL_SHA256}  {output}")


if __name__ == "__main__":
    main()
