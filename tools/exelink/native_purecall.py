# SPDX-License-Identifier: MIT
"""Bind verified project vtable slots to the game's pure virtual handler."""

from collections import defaultdict
import csv
from hashlib import sha256
import json
from pathlib import Path

from coff import CoffObject, REL_DIR32, STORAGE_EXTERNAL
from coffgen import rename_symbols
import paths
from verify_vtable import load_pe, pe_dword


PURECALL = "__purecall"


def verified_references(obj, vtables, original_word, address):
    entries = [sym for sym in obj.symbols if sym.name == PURECALL]
    if not entries or any(sym.section or sym.value or sym.storage != STORAGE_EXTERNAL for sym in entries):
        return 0
    indices = {sym.index for sym in entries}
    count = 0
    for sec in obj.sections:
        refs = [r for r in sec.relocs if r.symbol in indices]
        if not refs:
            continue
        tables = [sym for sym in obj.symbols if sym.section == sec.number and sym.name.startswith("??_7")]
        if sec.name != ".rdata" or len(tables) != 1:
            return 0
        table, = tables
        extent = vtables.get(table.name, ())
        if len(extent) != 1:
            return 0
        start, size = next(iter(extent))
        for ref in refs:
            offset = ref.offset - table.value
            if (ref.type != REL_DIR32 or offset < 0 or offset % 4 or offset + 4 > size
                    or sec.data[ref.offset:ref.offset + 4] != bytes(4)
                    or original_word(start + offset) != address):
                return 0
        count += len(refs)
    return count


def has_provider(path, symbol, body):
    obj = CoffObject(path.read_bytes())
    matches = [(section, start, end) for sym, section, start, end in obj.functions()
               if sym.name == symbol and sym.storage == STORAGE_EXTERNAL]
    if len(matches) != 1:
        return False
    section, start, end = matches[0]
    return (end - start >= len(body) and section.data[start:start + len(body)] == body
            and not any(start <= r.offset < start + len(body) for r in section.relocs))


def stage(objects, objdir, out, placement, prior_stages=()):
    """Stage copies only when every pure-call use in an object is verified.

    A single undefined symbol serves all references in an object. Rename
    that record so LINK never searches the CRT for a superseded reference.
    """
    if not placement or not all(path.is_file() for path in
                                (paths.RETAIL, paths.TOTALS, paths.RTTI_CLASSES)):
        return objects
    rtti = json.loads(paths.RTTI_CLASSES.read_bytes())
    address = int(rtti.get("purecall_va", "0"), 16)
    with (paths.ROOT / "data/manifest.csv").open(newline="", encoding="utf-8") as stream:
        rows = [r for r in csv.DictReader(stream) if int(r["address"], 16) == address]
    if len(rows) != 1:
        return objects
    row, = rows
    symbol, length = row["symbol"], int(row["size"])
    digest = json.loads(paths.TOTALS.read_bytes())["_meta"]["sha256"]
    retail, _, sections = load_pe(paths.RETAIL, digest)
    by_name = {s[0]: s[1:] for s in sections}
    if ".text" not in by_name or ".rdata" not in by_name:
        return objects
    start, size, offset, raw_size = by_name[".text"]
    if length <= 0 or not start <= address <= start + min(size, raw_size) - length:
        return objects
    body = retail[offset + address - start:offset + address - start + length]
    if sha256(body).hexdigest() != row["sha256"]:
        return objects
    roots = (objdir, *prior_stages)
    sources = [next((path.relative_to(root) for root in roots if path.is_relative_to(root)), None)
               for path in objects]
    provider = Path(row["source"]).with_suffix(".obj")
    providers = [path for path, source in zip(objects, sources) if source == provider]
    if len(providers) != 1 or not has_provider(providers[0], symbol, body):
        return objects
    start, size, _, raw_size = by_name[".rdata"]
    stop = start + min(size, raw_size)
    vtables = defaultdict(set)
    for section, va, extent, name, kind, _ in placement["symbols"]:
        if kind == "vtable" and section == ".rdata" and start <= va < va + extent <= stop:
            vtables[name].add((va, extent))

    def original_word(va):
        return pe_dword(retail, sections, va)

    staged = list(objects)
    for index, (path, source) in enumerate(zip(objects, sources)):
        if source is None:
            continue
        data = path.read_bytes()
        if b"__purecall\0" not in data:
            continue
        if not verified_references(CoffObject(data), vtables, original_word, address):
            continue
        changed, _ = rename_symbols(data, {PURECALL: symbol}, retarget=False, undefined=True)
        dest = out / "retail-purecall" / source
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(changed)
        staged[index] = dest
    return staged
