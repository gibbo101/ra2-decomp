# SPDX-License-Identifier: MIT
"""Shared COFF section helpers for RTTI and read-only data."""
import struct
from collections import defaultdict

from coff import STORAGE_EXTERNAL
from coffgen import CLASS_STATIC, read_symbols


def code_signature(obj, section):
    targets = [obj.by_index.get(rel.symbol) for rel in section.relocs]
    if any(symbol is None or symbol.storage != STORAGE_EXTERNAL for symbol in targets):
        return None
    relocs = tuple((rel.offset, rel.type, symbol.name) for rel, symbol in zip(section.relocs, targets))
    return section.data, section.flags, relocs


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
