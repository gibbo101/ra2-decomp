# SPDX-License-Identifier: MIT
"""Bind the two Globals empty-string names to their verified native storage."""

import struct

from coffgen import CLASS_EXTERNAL, SCN_LNK_COMDAT
from native_bss import WIDE_EMPTY, empty_string_comdat
from place_reconstructed import Object


NARROW = "??_C@_00A@?$AA@"
NARROW_GLOBAL = "?DAT_00889F64@@3PADA"
WIDE_GLOBAL = "?DAT_00887734@@3PAGA"
# The placement records for these names come from the pinned link's references.
BINDINGS = ((NARROW_GLOBAL, NARROW, "airctype.obj", 0x00889F64, 1),
            (WIDE_GLOBAL, WIDE_EMPTY, "abstype.obj", 0x00887734, 2))


def storage(obj, name, storage_class, width):
    matches = [s for s in obj.coff.symbols if s.name == name]
    if len(matches) != 1:
        return None
    symbol = matches[0]
    if (symbol.section <= 0 or symbol.storage != storage_class or symbol.type
            or obj.extents[symbol.index]):
        return None
    section = obj.coff.sections[symbol.section - 1]
    end = symbol.value + width
    if (section.name != ".bss" or end > len(section.data) or any(section.data[symbol.value:end])
            or section.relocs or any(other.section == symbol.section and other.index != symbol.index
                                     and other.name != ".bss" and symbol.value <= other.value < end
                                     for other in obj.coff.symbols)):
        return None
    return symbol, section


def stage(paths, out, placement, read_retail):
    if not placement or read_retail is None:
        return paths
    names = {"globals.obj", "airctype.obj", "abstype.obj"}
    members = [p for p in paths if p.name in names]
    if len(members) != len(names) or {p.name for p in members} != names:
        return paths
    # LINK selects the first definition of each select-any COMDAT.
    for _, target, owner, _, _ in BINDINGS:
        for path in paths:
            if path.name == owner:
                break
            raw = path.read_bytes()
            if target.encode() in raw:
                prior = Object(raw).externals.get(target)
                if prior is not None and prior.section > 0:
                    return paths

    raw_objects = {p.name: p.read_bytes() for p in members}
    objects = {name: Object(raw) for name, raw in raw_objects.items()}
    globals_obj = objects["globals.obj"]
    for alias, target, owner, address, width in BINDINGS:
        for name, file in ((alias, "globals.obj"), (target, owner)):
            evidence = {(sec, va, kind, obj) for sec, va, _, label, kind, obj in placement["symbols"]
                        if label == name}
            if evidence != {(".data", address, "bss", file)}:
                return paths
        if read_retail(address, width) != bytes(width):
            return paths
        obj = objects[owner]
        source = storage(globals_obj, alias, CLASS_EXTERNAL, width)
        dest = storage(obj, target, CLASS_EXTERNAL, width)
        if source is None or dest is None or alias in obj.externals:
            return paths
        symbol, original = source
        label, section = dest
        if original.flags & SCN_LNK_COMDAT:
            return paths
        if not empty_string_comdat(raw_objects[owner], obj.coff, section):
            return paths
        # Leave both sections intact when transferring the Globals alias.
        struct.pack_into("<Ih", globals_obj.records[symbol.index], 8, 0, 0)
        obj.add_symbol(alias, label.value, label.section, 0, CLASS_EXTERNAL)

    directory = out / "retail-empty-strings"
    directory.mkdir(parents=True, exist_ok=True)
    for path in members:
        (directory / path.name).write_bytes(objects[path.name].build())
    return [directory / p.name if p in members else p for p in paths]
