# SPDX-License-Identifier: MIT
"""Restore retail code aliases inside one VC6 grouped text section."""

from collections import defaultdict
from pathlib import Path
import struct

from coffgen import DT_FUNCTION, REL_DIR32, REL_REL32, SCN_LNK_COMDAT, section_alignment
from place_reconstructed import Object, check_cut


def fold(raw, canonical_name, alias_name, size):
    obj = Object(raw)
    canonical = obj.externals.get(canonical_name)
    alias = obj.externals.get(alias_name)
    if not canonical or not alias or not (canonical.section == alias.section > 0):
        return None
    section = obj.coff.sections[canonical.section - 1]
    if not section.is_code or section.flags & SCN_LNK_COMDAT:
        return None
    entries = {s.index: (lo, hi) for s, sec, lo, hi in obj.coff.functions() if sec is section}
    start, split = entries[canonical.index]
    duplicate, end = entries[alias.index]
    alignment = section_alignment(raw, section.number)
    if not (canonical.type == alias.type == DT_FUNCTION and start < split == duplicate < end
            and start % alignment == split % alignment == end % alignment == 0
            and end - split == split - start and 0 < size <= split - start):
        return None
    extent = section.data[start:split]
    if extent != section.data[split:end] or any(v not in (0x90, 0xCC) for v in extent[size:]):
        return None

    def relocations(first, limit):
        return [(r.offset - first, r.symbol, r.type) for r in section.relocs if first <= r.offset < limit]

    signature = relocations(start, split)
    if (signature != relocations(split, end)
            or any(offset + 4 > size or kind not in (REL_DIR32, REL_REL32) for offset, _, kind in signature)):
        return None

    # Only the alias and legacy COFF function debug markers can designate the duplicate.
    inside = [s for s in obj.coff.symbols if s.section == section.number and split <= s.value < end]
    markers = {s.index for s in inside if s.storage == 101 and s.name in (".bf", ".ef")}
    if {s.index for s in inside} != markers | {alias.index}:
        return None
    if any(r.symbol in markers for sec in obj.coff.sections if not sec.name.startswith(".debug")
           for r in sec.relocs):
        return None

    try:
        check_cut(obj, section, split, switch_tables=True)
        check_cut(obj, section, end, switch_tables=True)
    except ValueError:
        # A span that cannot be moved safely is left to the ordinary link.
        return None

    def moved(value):
        if value >= end:
            return value - (end - split)
        if value >= split:
            return start + value - split
        return value

    for symbol in obj.coff.symbols:
        if symbol.section == section.number and symbol.value >= split:
            struct.pack_into("<I", obj.records[symbol.index], 8, moved(symbol.value))

    n = section.number - 1
    obj.data[n] = section.data[:split] + section.data[end:]
    obj.relocations[n] = [(moved(r.offset), r.symbol, r.type)
                          for r in section.relocs if not split <= r.offset < end]
    obj.lines[n] = [(moved(offset) if line else offset, line) for offset, line in obj.lines[n]]
    section_def = obj.section_definition(section)
    auxiliary = obj.records[section_def.index + 1]
    struct.pack_into("<IHH", auxiliary, 0, len(obj.data[n]), len(obj.relocations[n]), len(obj.lines[n]))
    return obj.build()


def stage(objects, objdir, out, manifest, addresses, prior_stages=()):
    """Fold adjacent identical bodies only when both names have the same proved retail VA."""
    canonicals = defaultdict(list)
    for entry in manifest:
        canonicals[int(entry["addr"], 16)].append(entry)
    candidates = defaultdict(list)
    for alias, values in addresses.items():
        if len(values) != 1:
            continue
        entries = canonicals.get(next(iter(values)), ())
        if len(entries) != 1:
            continue
        entry = entries[0]
        if alias != entry["sym"] and entry["tu"].endswith(".cpp"):
            candidates[Path(entry["tu"]).with_suffix(".obj")].append((entry["sym"], alias, int(entry["len"], 16)))

    staged = []
    for path in objects:
        relative = next((path.relative_to(root) for root in (objdir, *prior_stages)
                         if path.is_relative_to(root)), None)
        pairs = candidates.get(relative)
        if pairs:
            original = raw = path.read_bytes()
            for canonical, alias, size in pairs:
                raw = fold(raw, canonical, alias, size) or raw
            if raw != original:
                path = out / "folded-aliases" / relative
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(raw)
        staged.append(path)
    return staged
