# SPDX-License-Identifier: MIT
"""Restore the relative section order of verified project code COMDATs."""
import json
import struct
from collections import defaultdict
from itertools import groupby

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import CLASS_STATIC, I386, REL_DIR32, REL_REL32, SCN_LNK_COMDAT, read_symbols, section_alignment
import paths
from verify_vtable import load_pe


def retail_slot(data, section, entries, text, base):
    """Identify one complete, aligned contribution, including its trailing bytes."""
    if not section.flags & SCN_LNK_COMDAT or len(entries) != 1:
        return None
    address, size = entries[0]
    alignment = section_alignment(data, section.number)
    width = len(section.data)
    if size <= 0 or size > width or address % alignment or width % alignment:
        return None
    offset = address - base
    if offset < 0 or offset + width > len(text):
        return None
    candidate = bytearray(section.data)
    expected = text[offset:offset + width]
    for relocation in section.relocs:
        start = relocation.offset
        if relocation.type not in (REL_DIR32, REL_REL32) or start + 4 > size:
            return None
        candidate[start:start + 4] = expected[start:start + 4]
    if candidate == expected:
        return address, width, alignment
    return None


def order_groups(data, obj, entries, text, base):
    """Find permutations of adjacent code slots in both the object and retail."""
    definitions = defaultdict(list)
    for symbol in obj.symbols:
        if symbol.storage == STORAGE_EXTERNAL and symbol.section > 0 and symbol.value == 0:
            definitions[symbol.section].extend(entries.get(symbol.name, ()))
    parts = [(s.number, retail_slot(data, s, definitions[s.number], text, base))
             for s in obj.sections if s.name == ".text" and s.is_code and s.data]

    for eligible, block in groupby(parts, key=lambda part: part[1] is not None):
        if not eligible:
            continue
        block = list(block)
        ranks = {section: index for index, (section, _) in enumerate(block)}
        groups = []
        end, previous_alignment = None, None
        for section, (start, width, alignment) in sorted(block, key=lambda part: part[1]):
            if start != end or alignment != previous_alignment:
                groups.append([])
            groups[-1].append(section)
            end, previous_alignment = start + width, alignment
        for group in groups:
            if group == sorted(group):
                continue
            slots = [ranks[section] for section in group]
            if max(slots) - min(slots) + 1 == len(group):
                yield group


def reorder(data, obj, groups):
    """Move section headers, preserving raw payloads and symbol indices."""
    order = list(range(1, len(obj.sections) + 1))
    for group in groups:
        for slot, section in zip(sorted(group), group):
            order[slot - 1] = section
    indices = {old: new for new, old in enumerate(order, 1)}
    out = bytearray(data)
    for new, old in enumerate(order, 1):
        dest, src = (20 + 40 * (section - 1) for section in (new, old))
        out[dest:dest + 40] = data[src:src + 40]
    table, = struct.unpack_from("<I", data, 8)
    for index, name, value, section, storage, auxiliary in read_symbols(data):
        if section <= 0:
            continue
        record = table + 18 * index
        struct.pack_into("<h", out, record + 12, indices[section])
        # In a section definition, selection 5 associates this COMDAT with
        # another section. Relocations still refer to the same symbol indices.
        if (storage == CLASS_STATIC and value == 0 and auxiliary == 1
                and name == obj.sections[section - 1].name and data[record + 32] == 5):
            associated, = struct.unpack_from("<h", data, record + 30)
            struct.pack_into("<h", out, record + 30, indices[associated])
    return bytes(out)


def stage(objects, objdir, out, rows):
    if not paths.RETAIL.is_file() or not paths.TOTALS.is_file():
        return objects
    expected = json.loads(paths.TOTALS.read_text())["_meta"]["sha256"]
    image, _, sections = load_pe(paths.RETAIL, expected)
    _, base, size, start, raw_size = next(section for section in sections if section[0] == ".text")
    text = image[start:start + min(size, raw_size)]
    by_source = defaultdict(lambda: defaultdict(list))
    for row in rows:
        if row["source"].endswith(".cpp"):
            key = row["source"][:-4] + ".obj"
            by_source[key][row["symbol"]].append((row["address"], row["size"]))

    staged = []
    for path in objects:
        relative = path.relative_to(objdir).as_posix() if path.is_relative_to(objdir) else None
        entries = by_source.get(relative)
        if entries:
            data = path.read_bytes()
            machine, _, _, _, _, optional, _ = struct.unpack_from("<HHIIIHH", data)
            if machine == I386 and not optional:
                obj = CoffObject(data)
                groups = list(order_groups(data, obj, entries, text, base))
                if groups:
                    path = out / "ordered-comdats" / relative
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.write_bytes(reorder(data, obj, groups))
        staged.append(path)
    return staged
