# SPDX-License-Identifier: MIT
"""Restore the retail offsets within completely verified native BSS blocks."""

from collections import Counter, defaultdict
import csv
import struct

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import CLASS_STATIC, I386, SCN_LNK_COMDAT, SCN_LNK_NRELOC_OVFL, read_symbols, section_alignment
from data_layout import normal_name
from hybrid import Retail
import paths

UNINITIALIZED_DATA = 0x80


def dense(ranges, size, alignment, exact_padding=False):
    """Require a complete block, with room only for ordinary alignment between variables."""
    cursor = 0
    for start, width in sorted(ranges):
        if width <= 0 or not 0 <= start - cursor < alignment:
            return False
        if exact_padding and not alignment_gap(cursor, start, alignment):
            return False
        cursor = start + width
    return (0 <= size - cursor < alignment
            and (not exact_padding or alignment_gap(cursor, size, alignment)))


def alignment_gap(cursor, offset, maximum):
    # The largest allowed alignment that divides offset supplies the widest possible gap.
    alignment = min(maximum, (offset & -offset) or maximum)
    return (cursor + alignment - 1) & -alignment == offset


def reorder(raw, bindings, extent=None):
    """Move verified BSS definitions, resizing only when all extent evidence agrees."""
    machine, _, _, _, _, optional = struct.unpack_from("<HHIIIH", raw)
    if machine != I386 or optional:
        return raw
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data]
    if len(sections) != 1 or any(s.flags & SCN_LNK_NRELOC_OVFL for s in obj.sections):
        return raw
    section, = sections
    header = 20 + 40 * (section.number - 1)
    size, raw_ptr = struct.unpack_from("<II", raw, header + 16)
    if (not section.flags & UNINITIALIZED_DATA or section.flags & SCN_LNK_COMDAT
            or raw_ptr or section.relocs):
        return raw
    definitions = [s for s in obj.symbols if s.section == section.number and s.name != ".bss"]
    names = {normal_name(s.name): s for s in definitions}
    if (len(names) != len(definitions) or names.keys() != bindings.keys()
            or any(s.storage not in (CLASS_STATIC, STORAGE_EXTERNAL) or s.type != 0 for s in definitions)):
        return raw
    section_symbols = [i for i, name, value, sec, storage, aux in read_symbols(raw)
                       if sec == section.number and name == ".bss" and value == 0
                       and storage == CLASS_STATIC and aux == 1]
    if len(section_symbols) != 1:
        return raw
    section_symbol, = section_symbols
    if any(r.symbol == section_symbol for s in obj.sections for r in s.relocs):
        return raw

    origin = min(address for address, _ in bindings.values())
    alignment = section_alignment(raw, section.number)
    end = max(address + width for address, width in bindings.values())
    target_size = end - origin
    resizing = target_size != size
    if origin % alignment or end % alignment or (resizing and extent != (origin, end, size)):
        return raw
    before = [(names[name].value, width) for name, (_, width) in bindings.items()]
    after = [(address - origin, width) for address, width in bindings.values()]
    if (not dense(before, size, alignment, exact_padding=resizing)
            or not dense(after, target_size, alignment, exact_padding=resizing)):
        return raw
    if before == after and not resizing:
        return raw

    table, = struct.unpack_from("<I", raw, 8)
    result = bytearray(raw)
    if resizing:
        auxiliary = table + 18 * (section_symbol + 1)
        if struct.unpack_from("<IHH", raw, auxiliary) != (size, 0, 0):
            return raw
        struct.pack_into("<I", result, header + 16, target_size)
        struct.pack_into("<I", result, auxiliary, target_size)
    for name, (address, _) in bindings.items():
        struct.pack_into("<I", result, table + 18 * names[name].index + 8, address - origin)
    return bytes(result)


def stage(objects, objdir, out, placement):
    if not placement or not paths.RETAIL.is_file() or not paths.TOTALS.is_file():
        return objects
    with (paths.ROOT / "data" / "native_bss_extents.csv").open(newline="") as file:
        extents = {
            row["object"]: (int(row["retail_begin"], 16), int(row["retail_end"], 16), int(row["compiled_size"]))
            for row in csv.DictReader(file)
        }
    rows = [(va, size, normal_name(name), owner) for _, va, size, name, kind, owner
            in placement["symbols"] if kind == "bss"]
    by_owner = defaultdict(list)
    for address, size, name, owner in rows:
        by_owner[owner].append((address, size, name))
    retail = Retail(paths.RETAIL)
    data_start, virtual_size, _, raw_size = retail.by_name[".data"]
    object_names = Counter(obj.name for obj in objects)

    staged = []
    for path in objects:
        entries = by_owner[path.name]
        if len(entries) >= 2 and object_names[path.name] == 1:
            begin = min(address for address, _, _ in entries)
            end = max(address + size for address, size, _ in entries)
            bindings = {name: (address, size) for address, size, name in entries}
            overlap = any(va < end and va + size > begin and owner != path.name
                          for va, size, _, owner in rows)
            if (len(bindings) == len(entries) and not overlap
                    and data_start + raw_size <= begin < end <= data_start + virtual_size):
                original = path.read_bytes()
                reordered = reorder(original, bindings, extents.get(path.name))
                if reordered != original:
                    name = path.relative_to(objdir) if path.is_relative_to(objdir) else path.name
                    target = out / "retail-bss" / name
                    target.parent.mkdir(parents=True, exist_ok=True)
                    target.write_bytes(reordered)
                    path = target
        staged.append(path)
    return staged
