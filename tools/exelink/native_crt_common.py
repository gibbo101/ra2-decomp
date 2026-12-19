# SPDX-License-Identifier: MIT
"""Preserve the CD's COMMON order after the library BSS contributions."""

from collections import defaultdict
import struct

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, I386, read_symbols
from crt_ident import archive_entries
from implib import _Names, _sym


def common_alignment(width):
    return 32 if width > 16 else 16 if width > 8 else 8 if width > 4 else 4


def verify_spacing(rows):
    cursor = rows[0][0]
    for address, width, symbol in rows:
        alignment = common_alignment(width)
        if width <= 0 or (cursor + alignment - 1) & -alignment != address:
            raise ValueError(f"unexpected CRT COMMON spacing for {symbol}")
        cursor = address + width


def zero_fill(rows):
    """Back COMMONs explicitly for diagnostic links with unordered archive extraction."""
    verify_spacing(rows)
    names = _Names()
    headers, symbols = bytearray(), bytearray()
    for i, (_, width, symbol) in enumerate(rows):
        alignment = common_alignment(width)
        section = f".bss$z{i:02x}"
        flags = 0xC0000080 | alignment.bit_length() << 20
        headers += struct.pack("<8s8xI16xI", section.encode(), width, flags)
        symbols += _sym(names, section, 0, i + 1, CLASS_STATIC, 1)
        symbols += struct.pack("<I14x", width)
        symbols += _sym(names, symbol, 0, i + 1, CLASS_EXTERNAL)
    header = struct.pack("<HHIIIHH", I386, len(rows), 0, 20 + len(headers), 3 * len(rows), 0, 0)
    return header + headers + symbols + struct.pack("<I", len(names.table) + 4) + names.table


def common_definitions(objects, library, placement):
    """Verify the closed run of 12 game and 27 CRT COMMONs."""
    if not placement:
        return None
    rows = sorted((va, size, name, owner) for _, va, size, name, kind, owner in placement["symbols"]
                  if kind == "bss" and 0x00B785C0 <= va < 0x00B79BE4)
    if not rows:
        return None
    if (len(rows) != 39 or len({r[2] for r in rows}) != len(rows) or rows[0][0] != 0x00B785C0
            or rows[4][0] != 0x00B78820 or rows[12][0] != 0x00B78840
            or rows[-1][:3] != (0x00B79BE0, 4, "__nstream")):
        raise ValueError("incomplete CRT COMMON layout")
    owners = defaultdict(set)
    for i, (_, width, name, owner) in enumerate(rows):
        if owner.startswith("LIBCMT.LIB(") != (i >= 12):
            raise ValueError(f"unexpected CRT COMMON owner for {name}")
        owners[owner].add((name, width))

    widths = {name: width for _, width, name, _ in rows}

    def verify(owner, body):
        declarations = {(name, value) for _, name, value, section, storage, _ in read_symbols(body)
                        if storage == CLASS_EXTERNAL and section == 0 and value}
        if (owners.pop(owner, set()) - declarations
                or any(name in widths and widths[name] != width for name, width in declarations)):
            raise ValueError(f"{owner}: CRT COMMON declaration or width changed")

    for path in objects:
        verify(path.name, path.read_bytes())
    raw = library.read_bytes()
    for member, begin, end in archive_entries(raw):
        owner = f"LIBCMT.LIB({member})"
        verify(owner, raw[begin:end])
    if owners:
        raise ValueError("missing CRT COMMON owners")
    definitions = [r[:3] for r in rows]
    verify_spacing(definitions)
    return definitions
