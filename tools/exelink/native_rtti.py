# SPDX-License-Identifier: MIT
"""Keep audited native RTTI runs in their original order."""

from collections import defaultdict
from itertools import groupby
import struct

import paths
import prepare
import rttimap
from object_batch import read_object, stage_object
from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import REL_DIR32, section_alignment
from hybrid import Retail
from native_comdats import code_signature, reorder, selectable_sections


def descriptors(raw, obj):
    """Find ordinary type descriptors with one relocation to type_info."""
    any_sections = selectable_sections(raw, ".data")
    result = {}
    for symbol in obj.symbols:
        if (symbol.storage != STORAGE_EXTERNAL or symbol.value != 0 or symbol.section not in any_sections
                or not symbol.name.startswith("??_R0")):
            continue
        section = obj.sections[symbol.section - 1]
        if section.data[:4] != bytes(4) or len(section.relocs) != 1:
            continue
        fixup, = section.relocs
        if (fixup.offset, fixup.type, obj.by_index[fixup.symbol].name) != (0, REL_DIR32, "??_7type_info@@6B@"):
            continue
        result[symbol.name] = section
    return result


def verified_string_tail(raw, sections, compiled, retail, boundary, read_retail):
    """Verify an unchanged string run absorbs the difference in its final alignment."""
    for section in sections:
        if section.name != ".data" or not section.data:
            continue
        alignment = section_alignment(raw, section.number)
        next_retail = (retail + alignment - 1) & ~(alignment - 1)
        next_compiled = (compiled + alignment - 1) & ~(alignment - 1)
        if read_retail(retail, next_retail - retail) != bytes(next_retail - retail):
            return False
        if next_retail >= boundary:
            return next_retail == next_compiled == boundary
        size = len(section.data)
        if section.relocs or next_retail + size > boundary or section.data != read_retail(next_retail, size):
            return False
        compiled = next_compiled + size
        retail = next_retail + size
    return False


def verified_order(raw, obj, original, earlier, start, end, read_retail, *,
                   trailing_strings=None, compiled_ends=()):
    """Require the full retail extent and no intervening selected data contribution."""
    position = start
    order = []
    pointer = read_retail(start, 4)
    while position < end:
        body = read_retail(position, end - position)
        name_end = body.find(b"\0", 8)
        if name_end < 0 or body[:4] != pointer or body[4:8] != bytes(4) or body[8:10] != b".?":
            return []
        name = "??_R0" + body[9:name_end].decode("latin-1") + "@8"
        section = original.get(name)
        if section is None or name in earlier or section.data[4:] != body[4:name_end + 1]:
            return []
        alignment = section_alignment(raw, section.number)
        if position % alignment:
            return []
        order.append(section)
        position += name_end + 1
        if position < end:
            rounded = (position + 7) & ~7
            if rounded > end or read_retail(position, rounded - position) != bytes(rounded - position):
                return []
            position = rounded
    numbers = [section.number for section in order]
    if not numbers or len(set(numbers)) != len(numbers) or numbers == sorted(numbers):
        return []
    folded = {section.number for name, section in original.items()
              if earlier.get(name) == section.data}
    if any(section.name == ".data" and section.number not in numbers and section.number not in folded
           for section in obj.sections[min(numbers) - 1:max(numbers)]):
        return []
    cursor = start
    for section in sorted(order, key=lambda section: section.number):
        alignment = section_alignment(raw, section.number)
        cursor = ((cursor + alignment - 1) & ~(alignment - 1)) + len(section.data)
    if cursor == end or cursor in compiled_ends:
        return numbers
    if trailing_strings is not None and verified_string_tail(
            raw, obj.sections[max(numbers):], cursor, end, trailing_strings, read_retail):
        return numbers
    return []


def descriptor_extent(raw, obj, order, offsets):
    """Require an unbroken eight-byte packing and derive both unpadded ends."""
    end = offsets[order[0]]
    for number in order:
        if offsets[number] != ((end + 7) & ~7) or section_alignment(raw, number) != 8:
            return None
        end = offsets[number] + len(obj.sections[number - 1].data)
    # Only the final record lacks trailing padding. The aligned footprint
    # stays fixed, but COFF and the CD can have different last records.
    compiled_last = obj.sections[max(order) - 1]
    return end, ((end + 7) & ~7) - (-len(compiled_last.data) % 8)


def writable_orders(raw, obj, found, earlier, addresses, read):
    """Find complete runs of type descriptors in both COFF and the pinned image."""
    vtable = addresses.get(rttimap.TYPE_INFO_VTABLE)
    names = {s.number: name for name, s in found.items()}
    if not vtable or len(names) != len(found):
        return
    # A name with two definitions in this object has no unique COFF slot.
    if sum(s.section > 0 and s.name in found for s in obj.symbols) != len(found):
        return
    # Only identical earlier definitions can be skipped within a run.
    data = [s for s in obj.sections if s.name == ".data"
            and earlier.get(names.get(s.number)) != s.data]
    for eligible, block in groupby(data, lambda s: s.number in names):
        if not eligible:
            continue
        sections = list(block)
        if any(names[s.number] in earlier or names[s.number] not in addresses for s in sections):
            continue
        offsets = {s.number: addresses[names[s.number]] for s in sections}
        order = sorted(offsets, key=offsets.get)
        if order == list(offsets):
            continue
        start = offsets[order[0]]
        if start % 8 or read(start, 4) != struct.pack("<I", vtable):
            continue
        extent = descriptor_extent(raw, obj, order, offsets)
        if extent is None:
            continue
        end, compiled = extent
        following = data[data.index(sections[-1]) + 1:]
        ends, boundary = (), None
        if not following or following[0].number in names:
            ends = (compiled,)
        else:
            # If the next string cannot absorb the tail, check through
            # the strings to the next retained type descriptor.
            align = section_alignment(raw, following[0].number)
            first = (end + align - 1) & -align
            if first == ((compiled + align - 1) & -align):
                boundary = first
            else:
                boundary = next((addresses.get(names[s.number]) for s in following
                                 if s.number in names), None)
        if verified_order(raw, obj, found, earlier, start, end, read,
                          compiled_ends=ends, trailing_strings=boundary) == order:
            yield order


def readonly_symbols(obj):
    return {s.name: obj.sections[s.section - 1] for s in obj.symbols
            if s.section > 0 and s.value == 0 and s.storage == STORAGE_EXTERNAL
            and s.name.startswith(("??_R1", "??_R2", "??_R3", "??_R4"))
            and obj.sections[s.section - 1].name == ".rdata$r"}


def readonly_runs(placement):
    """Index consecutive RTTI records by contributing object and retain the next boundary."""
    anchors = defaultdict(set)
    records = []
    for section, va, size, name, kind, owner in (placement or {}).get("symbols", ()):
        anchors[name].add(va)
        if section == ".rdata" and size:
            records.append((va, size, name, owner if kind == "rtti" else None))
    runs = defaultdict(list)
    records.sort(key=lambda row: row[0])
    cursor = 0
    for owner, items in groupby(records, key=lambda row: row[3]):
        block = list(items)
        previous_end = sum(records[cursor - 1][:2]) if cursor else 0
        cursor += len(block)
        if owner and len(block) > 1 and cursor < len(records) and block[0][0] >= previous_end:
            runs[owner].append((block, records[cursor][0]))
    return anchors, runs


def readonly_order(raw, obj, original, earlier, read_retail, anchors, selected, following):
    """Verify a whole record run including its pointers, alignment and following boundary."""
    start = selected[0][0]
    end = selected[-1][0] + selected[-1][1]
    if following not in (end, (end + 3) & ~3, (end + 7) & ~7):
        return []
    if any(anchors[name] != {va} for va, _, name, _ in selected):
        return []
    order = [original[name].number for _, _, name, _ in selected if name in original]
    chosen = set(order)
    if len(chosen) != len(selected) or order == sorted(order):
        return []
    plain = selectable_sections(raw, ".rdata$r")
    cursor = start
    for va, size, name, _ in selected:
        section = original.get(name)
        if (section is None or section.number not in plain or name in earlier
                or len(section.data) != size):
            return []
        alignment = section_alignment(raw, section.number)
        if (va != ((cursor + alignment - 1) & -alignment)
                or read_retail(cursor, va - cursor) != bytes(va - cursor)):
            return []
        actual = bytearray(section.data)
        expected = read_retail(va, size)
        for rel in section.relocs:
            if rel.type != REL_DIR32 or rel.offset + 4 > size:
                return []
            target = obj.by_index[rel.symbol]
            value, = struct.unpack_from("<I", expected, rel.offset)
            addend, = struct.unpack_from("<I", actual, rel.offset)
            if anchors[target.name] != {value - addend}:
                return []
            struct.pack_into("<I", actual, rel.offset, value)
        if actual != expected:
            return []
        cursor = va + size

    copies = {section.number for name, section in original.items()
              if earlier.get(name) is not None and code_signature(obj, section) == earlier[name]}
    if any(section.name == ".rdata$r" and section.data and section.number not in chosen | copies
           for section in obj.sections[min(order) - 1:max(order)]):
        return []
    compiled = start
    for number in sorted(order):
        section = obj.sections[number - 1]
        alignment = section_alignment(raw, number)
        compiled = ((compiled + alignment - 1) & -alignment) + len(section.data)
    if compiled != end or read_retail(end, following - end) != bytes(following - end):
        return []
    return order


def stage(objects, out, placement=None, *, pending=None):
    """Order both kinds of RTTI together, keeping LINK's first definitions."""
    if not paths.RETAIL.is_file():
        return objects
    retail = Retail(paths.RETAIL)
    read = retail.fill
    graph = prepare.rtti_classes(retail.pe)
    addresses = rttimap.RttiNames(retail, graph["classes"],
                                  bare=graph["type_descriptors_without_locator"]).names
    anchors, runs = readonly_runs(placement)
    earlier, readonly_earlier = {}, {}
    staged = []
    for path in objects:
        raw = read_object(path, pending)
        if b"??_R0" in raw:
            obj = CoffObject(raw)
            found = descriptors(raw, obj)
            records = readonly_symbols(obj)
            groups = [readonly_order(raw, obj, records, readonly_earlier, read, anchors, block, following)
                      for block, following in runs.get(path.name, ())]
            groups.extend(writable_orders(raw, obj, found, earlier, addresses, read))
            for name, section in records.items():
                if name not in readonly_earlier:
                    readonly_earlier[name] = code_signature(obj, section)
            for name, section in found.items():
                earlier.setdefault(name, section.data)
            if any(groups):
                path = out / "ordered-rtti" / path.name
                stage_object(path, reorder(raw, obj, [g for g in groups if g]), pending)
        staged.append(path)
    return staged
