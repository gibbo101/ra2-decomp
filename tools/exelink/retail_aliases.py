# SPDX-License-Identifier: MIT
"""Let LINK select one COMDAT for verified retail function aliases."""

from collections import defaultdict
from hashlib import sha256
from pathlib import Path
import csv
import struct

from coff import CoffObject
from coffgen import (CLASS_EXTERNAL, CLASS_STATIC, COMDAT_ANY, I386, SCN_LNK_COMDAT, read_symbols,
                     rename_symbols)


COMDAT_ASSOCIATIVE = 5


def body_for(obj, symbol, selections):
    if symbol.storage != CLASS_EXTERNAL or symbol.section <= 0 or symbol.value:
        return None
    section = obj.sections[symbol.section - 1]
    if (section.name != ".text" or not section.is_code or not section.flags & SCN_LNK_COMDAT
            or section.relocs or section.number not in selections):
        return None
    local = [s for s in obj.symbols if s.section == section.number and s.index != symbol.index]
    if any(s.storage == CLASS_EXTERNAL for s in local):
        return None
    local_indices = {s.index for s in local}
    if any(r.symbol in local_indices for sec in obj.sections if not sec.name.startswith(".debug$")
           for r in sec.relocs):
        return None
    return section.data, section.flags


def proved_aliases(objects, sources, manifest, addresses):
    rows = defaultdict(list)
    for row in manifest:
        rows[int(row["address"], 16)].append(row)
    pairs = {}
    for name, values in addresses.items():
        if len(values) != 1:
            continue
        entries = rows.get(next(iter(values)), ())
        if len(entries) == 1 and name != entries[0]["symbol"] and entries[0]["source"].endswith(".cpp"):
            pairs[name] = entries[0]
    names = set(pairs) | {entry["symbol"] for entry in pairs.values()}
    wanted = tuple(name.encode("latin-1") for name in names)
    if not wanted:
        return {}

    definitions = defaultdict(list)
    for index, path in enumerate(objects):
        data = path.read_bytes()
        if not any(name in data for name in wanted):
            continue
        machine, _, _, symtab, _, optional = struct.unpack_from("<HHIIIH", data)
        if machine != I386 or optional:
            continue
        obj = CoffObject(data)
        selections, unsafe = set(), set()
        for n, name, value, sec, storage, auxiliary in read_symbols(data):
            if sec <= 0 or value or storage != CLASS_STATIC or auxiliary != 1:
                continue
            auxiliary_at = symtab + 18 * (n + 1)
            selection = data[auxiliary_at + 14]
            if selection == COMDAT_ANY and name == ".text":
                selections.add(sec)
            elif selection == COMDAT_ASSOCIATIVE and not name.startswith(".debug$"):
                parent, = struct.unpack_from("<H", data, auxiliary_at + 12)
                unsafe.add(parent)
        selections -= unsafe
        for s in obj.symbols:
            if s.name in names:
                definitions[s.name].append((index, body_for(obj, s, selections)))

    changes = defaultdict(dict)
    for alias, entry in pairs.items():
        canonicals = definitions.get(entry["symbol"], ())
        copies = definitions.get(alias, ())
        if not canonicals or not copies:
            continue
        first, body = canonicals[0]
        if body is None or sources[first] != Path(entry["source"]).with_suffix(".obj"):
            continue
        size = int(entry["size"])
        if (size > len(body[0]) or sha256(body[0][:size]).hexdigest() != entry["sha256"]
                or any(value not in (0x90, 0xCC) for value in body[0][size:])):
            continue
        # First definition selection must still select the manifest owner.
        # A separate declared-only reference cannot be changed by renaming an object definition.
        if any(index <= first or sources[index] is None or other != body for index, other in copies):
            continue
        if any(other != body for _, other in canonicals):
            continue
        canonical_objects = {index for index, _ in canonicals}
        if any(index in canonical_objects for index, _ in copies):
            continue
        for index, _ in copies:
            changes[index][alias] = entry["symbol"]
    return changes


def stage(objects, objdir, out, catalog, prior_stages=()):
    """Rename only identical, relocation-free ANY definitions on staged copies."""
    from check import decorated_addresses

    roots = (objdir, *prior_stages)
    sources = [next((path.relative_to(root) for root in roots if path.is_relative_to(root)), None)
               for path in objects]
    with catalog.open(newline="") as f:
        changes = proved_aliases(objects, sources, csv.DictReader(f), decorated_addresses())
    staged = list(objects)
    for index, mapping in changes.items():
        original = objects[index]
        data, count = rename_symbols(original.read_bytes(), mapping, retarget=False)
        if count != len(mapping):
            raise ValueError(f"missing staged retail alias in {original.name}")
        target = out / "retail-aliases" / sources[index]
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        staged[index] = target
    return staged
