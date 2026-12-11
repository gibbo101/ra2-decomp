# SPDX-License-Identifier: MIT
"""Restore the relative section order of verified project code COMDATs."""
import json
import struct
from collections import defaultdict
from itertools import groupby

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import (CLASS_STATIC, CLASS_WEAK_EXTERNAL, COMDAT_ANY, I386, REL_DIR32, REL_REL32, SCN_LNK_COMDAT,
                     read_symbols, section_alignment)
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


def code_signature(obj, section):
    targets = [obj.by_index.get(rel.symbol) for rel in section.relocs]
    if any(symbol is None or symbol.storage != STORAGE_EXTERNAL for symbol in targets):
        return None
    relocs = tuple((rel.offset, rel.type, symbol.name) for rel, symbol in zip(section.relocs, targets))
    return section.data, section.flags, relocs


def code_slots(data, obj, entries, text, base, earlier):
    definitions = defaultdict(list)
    for symbol in obj.symbols:
        if symbol.storage == STORAGE_EXTERNAL and symbol.section > 0 and symbol.value == 0:
            definitions[symbol.section].append(symbol.name)
    table, = struct.unpack_from("<I", data, 8)
    any_sections = {section for index, name, value, section, storage, auxiliary in read_symbols(data)
                    if section > 0 and name == ".text" and value == 0 and storage == CLASS_STATIC
                    and auxiliary == 1 and data[table + 18 * index + 32] == COMDAT_ANY}

    parts, first_definitions = [], {}
    for section in obj.sections:
        if not section.is_code or not section.data:
            continue
        names = definitions[section.number]
        plain = section.name == ".text"
        known = [entry for name in names for entry in entries.get(name, ())]
        slot = retail_slot(data, section, known, text, base) if plain else None
        signature = None
        if plain and section.number in any_sections and len(names) == 1:
            name, = names
            signature = code_signature(obj, section)
            # A later identical ANY copy contributes no slot. The earlier
            # copy need not have a manifest entry to establish LINK selection.
            if not known and signature is not None and earlier.get(name) == signature:
                continue
        for name in names:
            first_definitions.setdefault(name, signature)
        if plain:
            parts.append((section.number, slot))

    for name, signature in first_definitions.items():
        earlier.setdefault(name, signature)
    return parts


def order_groups(data, obj, entries, text, base, earlier=None):
    """Find permutations of adjacent code slots in both the object and retail."""
    parts = code_slots(data, obj, entries, text, base, earlier if earlier is not None else {})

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
            first = min(slots)
            if max(slots) - first + 1 != len(group):
                continue
            # Only move disconnected parts of the permutation that need it.
            # An already ordered neighbour may have a different COMDAT family.
            start, furthest = 0, -1
            for end, slot in enumerate(slots):
                furthest = max(furthest, slot - first)
                if furthest == end:
                    if start < end:
                        yield group[start:end + 1]
                    start = end + 1


def reorder(data, obj, groups):
    """Move sections together with their debug COMDATs, keeping symbol indices."""
    table, = struct.unpack_from("<I", data, 8)
    symbols = read_symbols(data)
    children, associations = defaultdict(list), {}
    for index, name, value, section, storage, auxiliary in symbols:
        record = table + 18 * index
        if (section > 0 and storage == CLASS_STATIC and value == 0 and auxiliary == 1
                and name == obj.sections[section - 1].name and data[record + 32] == 5):
            parent, = struct.unpack_from("<h", data, record + 30)
            children[parent].append(section)
            associations[index] = parent

    dependents = {child for sections in children.values() for child in sections}
    replacements, companions = {}, set()
    for group in groups:
        families = [[section, *sorted(children.get(section, ()))] for section in group]
        # LINK 6's REF pass expects associative contributions after their
        # parent. Move complete compiler-emitted debug families together.
        if any(family[0] in dependents or
               any(child in children or not obj.sections[child - 1].name.startswith(".debug$")
                   for child in family[1:]) for family in families):
            continue
        replacements.update(zip(sorted(group), families))
        companions.update(child for family in families for child in family[1:])
    if not replacements:
        return data

    order = [entry for section in range(1, len(obj.sections) + 1) if section not in companions
             for entry in replacements.get(section, (section,))]
    indices = {old: new for new, old in enumerate(order, 1)}
    out = bytearray(data)
    for new, old in enumerate(order, 1):
        dest, src = (20 + 40 * (section - 1) for section in (new, old))
        out[dest:dest + 40] = data[src:src + 40]
    for index, _, _, section, _, _ in symbols:
        if section <= 0:
            continue
        record = table + 18 * index
        struct.pack_into("<h", out, record + 12, indices[section])
        if index in associations:
            struct.pack_into("<h", out, record + 30, indices[associations[index]])
    return bytes(out)


OWNERDRAW_TAIL = (0x00624460, 0x00625AB0)
UNUSED_WIN_NODES = frozenset({
    "??0?$DNode@PAUHWND__@@UWinData@OwnerDraw@@@@QAE@XZ",
    "??1?$DNode@PAUHWND__@@UWinData@OwnerDraw@@@@QAE@XZ",
})


def retire_unused_nodes(data, obj):
    """Omit the unused WinData node helpers together with their debug COMDATs."""
    nodes = [s for s in obj.symbols if s.name in UNUSED_WIN_NODES]
    if {s.name for s in nodes} != UNUSED_WIN_NODES or len(nodes) != len(UNUSED_WIN_NODES):
        return None
    if any(s.section <= 0 or s.value != 0 or s.storage != STORAGE_EXTERNAL for s in nodes):
        return None
    roots = {s.section for s in nodes}
    external = {s.index for s in obj.symbols if s.section in roots and s.storage == STORAGE_EXTERNAL}
    if (len(roots) != len(nodes) or external != {s.index for s in nodes}
            or any(not obj.sections[n - 1].flags & SCN_LNK_COMDAT for n in roots)):
        return None
    if any(name.encode("latin-1") in sec.data for name in UNUSED_WIN_NODES
           for sec in obj.sections if sec.name == ".drectve"):
        return None

    table, = struct.unpack_from("<I", data, 8)
    symbols = read_symbols(data)
    retired = set(roots)
    for index, name, value, section, storage, aux in symbols:
        at = table + 18 * index
        if (section > 0 and not value and storage == CLASS_STATIC and aux == 1
                and name == obj.sections[section - 1].name and data[at + 32] == 5):
            parent, = struct.unpack_from("<h", data, at + 30)
            if parent in roots:
                if not name.startswith(".debug$"):
                    return None
                retired.add(section)
    if any(obj.by_index[r.symbol].section in retired for sec in obj.sections
           if sec.number not in retired for r in sec.relocs):
        return None
    for index, _, _, _, storage, aux in symbols:
        if storage == CLASS_WEAK_EXTERNAL and aux:
            target, = struct.unpack_from("<I", data, table + 18 * (index + 1))
            fallback = obj.by_index.get(target)
            if fallback is None or fallback.section in retired:
                return None

    result = bytearray(data)
    for section in retired:
        at = 20 + 40 * (section - 1) + 36
        struct.pack_into("<I", result, at, obj.sections[section - 1].flags | 0x800)  # IMAGE_SCN_LNK_REMOVE
    return bytes(result)


def order_ownerdraw_tail(data, obj, entries, text, base):
    """Require a complete adjacent run before moving the specialised OwnerDraw COMDATs."""
    start, end = OWNERDRAW_TAIL
    targets = {name: [(a, width) for a, width in rows if start <= a < end]
               for name, rows in entries.items() if any(start <= a < end for a, _ in rows)}
    confirmed = {}
    for sym, section, first, last in obj.functions():
        if sym.name not in targets or first or last != len(section.data):
            continue
        slot = retail_slot(data, section, targets[sym.name], text, base)
        if slot:
            if sym.name in confirmed:
                return data
            confirmed[sym.name] = section.number, slot
    if not confirmed or confirmed.keys() != targets.keys():
        return data
    ordered = sorted(confirmed.values(), key=lambda item: item[1][0])
    cursor = start
    for _, (address, width, _) in ordered:
        if address != cursor:
            return data
        cursor += width
    if cursor != end:
        return data
    retired = retire_unused_nodes(data, obj)
    if retired is None:
        return data
    return reorder(retired, CoffObject(retired), [[section for section, _ in ordered]])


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

    staged, earlier = [], {}
    unused_names = tuple(name.encode("latin-1") for name in UNUSED_WIN_NODES)
    for path in objects:
        relative = path.relative_to(objdir).as_posix() if path.is_relative_to(objdir) else None
        data = path.read_bytes()
        machine, _, _, _, _, optional, _ = struct.unpack_from("<HHIIIHH", data)
        if machine == I386 and not optional:
            obj = CoffObject(data)
            entries = by_source.get(relative, {})
            groups = list(order_groups(data, obj, entries, text, base, earlier))
            reordered = reorder(data, obj, groups) if groups else data
            if relative == "src/ownrdraw.obj":
                tail_ordered = order_ownerdraw_tail(reordered, CoffObject(reordered), entries, text, base)
                if tail_ordered != reordered and not any(
                    any(name in contents for name in unused_names)
                    for contents in (other.read_bytes() for other in objects if other != path)
                ):
                    reordered = tail_ordered
            if reordered != data:
                path = out / "ordered-comdats" / relative
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(reordered)
        staged.append(path)
    return staged
