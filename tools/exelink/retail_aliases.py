# SPDX-License-Identifier: MIT
"""Let LINK select one COMDAT for verified retail function aliases."""

from collections import defaultdict
from functools import partial
from hashlib import sha256
from pathlib import Path
import csv
import json
import struct

from coff import CoffObject
from coffgen import (CLASS_EXTERNAL, CLASS_STATIC, COMDAT_ANY, I386, REL_DIR32, REL_REL32, SCN_LNK_COMDAT, read_symbols,
                     rename_symbols)
import paths
from verify_relocations import LITERAL, _literal_size, _retail_bytes
from verify_vtable import VerifyError, load_pe


COMDAT_ASSOCIATIVE = 5


def literal_bytes(obj, target):
    size = _literal_size(target.name)
    if not size or not 0 < target.section <= len(obj.sections):
        return None
    section = obj.sections[target.section - 1]
    end = target.value + size
    if (section.name not in (".bss", ".data", ".rdata") or end > len(section.data)
            or any(r.offset < end and r.offset + 4 > target.value for r in section.relocs)):
        return None
    return section.data[target.value:end]


def body_for(obj, symbol, selections):
    if symbol.storage != CLASS_EXTERNAL or symbol.section <= 0 or symbol.value:
        return None
    section = obj.sections[symbol.section - 1]
    if (section.name != ".text" or not section.is_code or not section.flags & SCN_LNK_COMDAT
            or section.number not in selections):
        return None
    local = [s for s in obj.symbols if s.section == section.number and s.index != symbol.index]
    if any(s.storage == CLASS_EXTERNAL for s in local):
        return None
    local_indices = {s.index for s in local}
    if any(r.symbol in local_indices for sec in obj.sections if not sec.name.startswith(".debug$")
           for r in sec.relocs):
        return None
    fixups = []
    for rel in section.relocs:
        target = obj.by_index.get(rel.symbol)
        if rel.type not in (REL_DIR32, REL_REL32) or target is None or target.storage != CLASS_EXTERNAL:
            return None
        literal = None
        if LITERAL.fullmatch(target.name):
            if rel.type != REL_DIR32:
                return None
            literal = literal_bytes(obj, target)
            if literal is None:
                return None
        fixups.append((rel.offset, rel.type, target.name, literal))
    return section.data, section.flags, tuple(fixups)


def matches_retail(body, manifest, addresses, read_retail=None):
    data, _, fixups = body
    size = int(manifest["size"])
    if size > len(data) or any(value not in (0x90, 0xCC) for value in data[size:]):
        return False
    resolved = bytearray(data[:size])
    address = int(manifest["address"], 16)
    end = 0
    for offset, kind, name, literal in sorted(fixups):
        if offset < end or offset + 4 > size:
            return False
        addend, = struct.unpack_from("<I", resolved, offset)
        if literal is None:
            values = addresses.get(name, ())
            if len(values) != 1:
                return False
            target, = values
        else:
            if read_retail is None:
                return False
            try:
                field, = struct.unpack("<I", read_retail(address + offset, 4))
                target = (field - addend) & 0xFFFFFFFF
                if read_retail(target, len(literal)) != literal:
                    return False
            except VerifyError:
                return False
        value = target + addend
        if kind == REL_REL32:
            value -= address + offset + 4
        struct.pack_into("<I", resolved, offset, value & 0xFFFFFFFF)
        end = offset + 4
    return sha256(resolved).hexdigest() == manifest["sha256"]


def proved_aliases(objects, sources, manifest, addresses, read_retail=None):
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
        if not matches_retail(body, entry, addresses, read_retail):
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
    """Rename only identical, independently verified ANY definitions on staged copies."""
    if not objects:
        return objects

    from check import decorated_addresses

    roots = (objdir, *prior_stages)
    sources = [next((path.relative_to(root) for root in roots if path.is_relative_to(root)), None)
               for path in objects]
    expected = json.loads(paths.TOTALS.read_text())["_meta"]["sha256"]
    image, _, sections = load_pe(paths.RETAIL, expected)
    read_retail = partial(_retail_bytes, image, sections)
    with catalog.open(newline="") as f:
        changes = proved_aliases(objects, sources, csv.DictReader(f), decorated_addresses(), read_retail)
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
