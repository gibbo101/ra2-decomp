# SPDX-License-Identifier: MIT
"""Bind the two Globals empty-string names to their verified native storage."""

import struct

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, SCN_LNK_COMDAT
from native_bss import empty_string_comdat, reorder
from place_reconstructed import Object


NARROW = "??_C@_00A@?$AA@"
NARROW_GLOBAL = "?DAT_00889F64@@3PADA"
WIDE_UI = "_NoUIName_00887734"
WIDE_GLOBAL = "?DAT_00887734@@3PAGA"
# The placement records for these names come from the pinned link's references.
BINDINGS = ((NARROW_GLOBAL, NARROW, "airctype.obj", 0x00889F64, 1),
            (WIDE_GLOBAL, WIDE_UI, "abstype.obj", 0x00887734, 2))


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


def order_ui_storage(raw, symbols):
    """The four bytes of NoUIName follow the last geometry constant."""
    members = {}
    for sec, va, width, label, kind, owner in symbols:
        if sec != ".data" or va >= 0x00887738 or va + width <= 0x008876C8:
            continue
        # These aliases have the same pinned address and own no additional bytes here.
        if (va, width, label, kind, owner) in (
                (0x00887734, 4, WIDE_GLOBAL, "bss", "globals.obj"),
                (0x00887734, 4, "??_C@_11A@?$AA?$AA@", "bss", "init.obj")):
            continue
        if kind != "bss" or owner != "abstype.obj" or label in members:
            return raw
        members[label] = va, width
    if members.get(WIDE_UI) != (0x00887734, 4) or members.get("_RAD_90") != (0x008876C8, 8):
        return raw
    return reorder(raw, members, (0x008876C8, 0x00887738, 112))


def stage(paths, out, placement, read_retail):
    if not placement or read_retail is None:
        return paths
    names = {"globals.obj", "airctype.obj", "abstype.obj"}
    members = [p for p in paths if p.name in names]
    if len(members) != len(names) or {p.name for p in members} != names:
        return paths
    # LINK chooses the first definition of the narrow string's select-any COMDAT.
    for path in paths:
        if path.name == "airctype.obj":
            break
        raw = path.read_bytes()
        if NARROW.encode() in raw:
            prior = Object(raw).externals.get(NARROW)
            if prior is not None and prior.section > 0:
                return paths

    raw_objects = {p.name: p.read_bytes() for p in members}
    # Bind the wide alias after reordering so both names retain the same offset.
    raw_objects["abstype.obj"] = order_ui_storage(raw_objects["abstype.obj"], placement["symbols"])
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
        pooled = target == NARROW
        dest = storage(obj, target, CLASS_EXTERNAL if pooled else CLASS_STATIC, width)
        if source is None or dest is None or alias in obj.externals:
            return paths
        symbol, original = source
        label, section = dest
        if original.flags & SCN_LNK_COMDAT or bool(section.flags & SCN_LNK_COMDAT) != pooled:
            return paths
        if pooled and not empty_string_comdat(raw_objects[owner], obj.coff, section):
            return paths
        # Leave both sections intact when transferring the Globals alias.
        struct.pack_into("<Ih", globals_obj.records[symbol.index], 8, 0, 0)
        obj.add_symbol(alias, label.value, label.section, 0, CLASS_EXTERNAL)

    directory = out / "retail-empty-strings"
    directory.mkdir(parents=True, exist_ok=True)
    for path in members:
        (directory / path.name).write_bytes(objects[path.name].build())
    return [directory / p.name if p in members else p for p in paths]
