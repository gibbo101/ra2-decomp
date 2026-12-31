# SPDX-License-Identifier: MIT
"""Restore the retail offsets within completely verified native BSS blocks."""

from bisect import bisect_left
from collections import Counter, defaultdict
from functools import cache
import json
import struct

from object_batch import read_object, stage_object
from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import (CLASS_STATIC, COMDAT_ANY, I386, REL_DIR32, REL_REL32, SCN_LNK_COMDAT, SCN_LNK_NRELOC_OVFL,
                     read_symbols, section_alignment)
from data_layout import normal_name
from hybrid import Retail
import native_wol_bss
import paths

UNINITIALIZED_DATA = 0x80
WIDE_EMPTY = "??_C@_11A@?$AA?$AA@"
EMPTY_STRINGS = {"??_C@_00A@?$AA@": b"\0", WIDE_EMPTY: b"\0\0"}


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


def globals_references(obj, bindings, code):
    """Locate Globals' local initializers by their non-relocated instructions."""
    from crt_ident import candidates, runs

    seen = set()
    for section in obj.sections:
        local = []
        for rel in section.relocs:
            symbol = obj.by_index.get(rel.symbol)
            if symbol is None:
                return None
            name = normal_name(symbol.name)
            if name in bindings:
                local.append((rel, name))
        if not local:
            continue
        if not section.is_code:
            return None
        mask = bytearray(len(section.data))
        for rel in section.relocs:
            i = rel.offset
            if (rel.type not in (REL_DIR32, REL_REL32) or i + 4 > len(mask)
                    or any(mask[i:i + 4])):
                return None
            mask[i:i + 4] = b"\x01" * 4
        part = {"size": len(mask), "data": section.data, "mask": mask}
        part["runs"] = runs(part)
        matches = candidates(part, code)
        if len(matches) != 1:
            return None
        for rel, name in local:
            if rel.type != REL_DIR32:
                return None
            addend, = struct.unpack_from("<I", section.data, rel.offset)
            operand, = struct.unpack_from("<I", code, matches[0] + rel.offset)
            if ((operand - addend) & 0xffffffff) != bindings[name][0]:
                return None
            seen.add(name)
    return seen


def order_globals_storage(raw, entries, retail, starts):
    """Verify Globals against its initializers, the flag run and adjacent BSS."""
    obj = CoffObject(raw)
    blocks = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(blocks) != 1 or section_alignment(raw, blocks[0].number) != 8 or len(entries) != 165:
        return None
    block, = blocks
    size = len(block.data)
    offsets = {normal_name(s.name): s.value for s in obj.symbols
               if s.section == block.number and s.name != ".bss"}
    slots = {name: (va, width) for va, width, name in entries}
    if (len(slots) != len(entries) or slots.keys() != offsets.keys()
            or any(n.startswith("?DAT_") and not n.startswith(f"?DAT_{va:08X}@@")
                   for n, (va, _) in slots.items())):
        return None

    ordered = sorted(entries)
    begin = ordered[0][0]
    end = ordered[-1][0] + ordered[-1][1]
    start, length, _, backed = retail.by_name[".data"]
    if (end - begin != size or begin < start + backed or end > start + length
            or starts[bisect_left(starts, begin):bisect_left(starts, end)] != [v for v, _, _ in ordered]
            or not next_aligned_block(end, starts)):
        return None

    # Accept only the recorded widths whose alignment gaps follow the two RGB
    # slots, SidebarRedraws, GameActive and ScoresPresent.
    gaps = [v - va - w for (va, w, _), (v, _, _) in zip(ordered, ordered[1:]) if v != va + w]
    if (sorted(gaps) != [3, 4, 4, 4, 7]
            or not dense([(offsets[n], w) for _, w, n in ordered], size, 8, exact_padding=True)):
        return None
    tail = ordered[-47:]
    if (tail[0][2] != "_LEVEL_LEPTON_H" or sum(w for _, w, _ in tail) != end - tail[0][0]
            or any(va - offsets[n] != begin for va, _, n in tail)):
        return None

    text, length, _, _ = retail.by_name[".text"]
    seen = globals_references(obj, slots, retail.fill(text, length))
    if seen is None or len(seen) != 89 or "_LEVEL_LEPTON_H" not in seen:
        return None
    # The two profiling counters and VQA config have no initializer of
    # their own. Each lies between two independently verified operands.
    neighbors = {
        "?PathCount@@3HA": ("?Teams@", 8, "?Units@"),
        "?AnimControl@@3U_VQAConfig@@A": ("?Houses@", 136, "?OutList@"),
        "?SidebarRedraws@@3HA": ("?TechnoTypes@", 4, "_RAD_45"),
    }
    for (_, _, left), (_, width, name), (_, _, right) in zip(ordered, ordered[1:], ordered[2:]):
        if name in neighbors:
            before, expected, after = neighbors.pop(name)
            if (width != expected or left not in seen or right not in seen
                    or not left.startswith(before) or not right.startswith(after)):
                return None
    if neighbors:
        return None
    buffers = {n for n in slots if n.startswith("?DAT_") and n.endswith("@@3PAEA")}
    if sorted(slots[n][1] for n in buffers) != [2, 8, 8, 8] or seen & buffers:
        return None
    bindings = {n: (va, 1 if n.endswith("@@3_NA") else w) for va, w, n in ordered}
    return checked_reorder(raw, bindings, (begin, end, size), (), keep_size=True)


def alignment_gap(cursor, offset, maximum):
    # The largest allowed alignment that divides offset supplies the widest possible gap.
    alignment = min(maximum, (offset & -offset) or maximum)
    return (cursor + alignment - 1) & -alignment == offset


# ATL emits these as independent selectany definitions. They share the
# .bss name with the ordinary globals but not the section or its extent.
ATL_BSS = {
    "?ATL_CREATE_OBJECT@CComApartment@ATL@@2IA": 4,
    "?m_libid@CComModule@ATL@@2U_GUID@@A": 16,
    "?_pModule@ATL@@3PAVCComModule@1@A": 4,
}


def folded_bss_label(raw, obj, section):
    """Accept one external definition at the start of a zero-fill COMDAT."""
    flags = SCN_LNK_COMDAT | UNINITIALIZED_DATA
    if section.flags & flags != flags or section.relocs:
        return None
    header = 20 + 40 * (section.number - 1)
    if struct.unpack_from("<I", raw, header + 20)[0]:
        return None
    labels = [sym for sym in obj.symbols if sym.section == section.number and sym.name != ".bss"]
    if len(labels) != 1 or (labels[0].value, labels[0].type, labels[0].storage) != (0, 0, STORAGE_EXTERNAL):
        return None
    table, = struct.unpack_from("<I", raw, 8)
    definitions = [i for i, name, value, sec, storage, aux in read_symbols(raw)
                   if name == ".bss" and value == 0 and sec == section.number
                   and storage == CLASS_STATIC and aux == 1]
    if len(definitions) != 1 or raw[table + 18 * (definitions[0] + 1) + 14] != COMDAT_ANY:
        return None
    return labels[0].name


def retained_atl_bss(objects, placement):
    """Retain the mapped ATL definitions under /OPT:REF, including the unreferenced ones."""
    inputs = [path for path in objects if path.name == "init.obj"]
    if len(inputs) != 1 or not placement:
        return ()
    entries = sorted((va, width, name) for _, va, width, name, kind, owner in placement["symbols"]
                     if kind == "bss" and owner == "init.obj")
    # Older maps only name _pModule. A newer map must account for both
    # preceding selectany contributions, at their exact sizes and offsets.
    create, libid, module = ATL_BSS
    ordinary = [row for row in entries if row[2] not in ATL_BSS]
    if not ordinary or entries[-1][1:] != (ATL_BSS[module], module):
        return ()
    start, width, _ = ordinary[-1]
    end = start + width
    guid = entries[-1][0] - ATL_BSS[libid]
    expected = [(end, ATL_BSS[create], create), (guid, ATL_BSS[libid], libid), entries[-1]]
    complete = entries == ordinary + expected
    if guid - end != ATL_BSS[create] or (not complete and entries != ordinary + expected[-1:]):
        return ()
    raw = inputs[0].read_bytes()
    obj = CoffObject(raw)
    folded = [s for s in obj.sections if s.name == ".bss" and s.data and s.flags & SCN_LNK_COMDAT]
    labels = independent_bss(raw, obj, folded)
    if [name for name in labels if name in ATL_BSS] != list(ATL_BSS):
        return ()
    # With an older map LINK can supply the first DWORD as padding if
    # the GUID is eight-byte aligned. Padding cannot supply a mapped symbol.
    align = {name: section_alignment(raw, s.number) for name, s in zip(labels, folded)}
    if end % align[create] or guid % align[libid] or entries[-1][0] % align[module]:
        return ()
    if not complete and alignment_gap(end, guid, align[libid]):
        return (libid,)
    return create, libid


def independent_bss(raw, obj, sections):
    """Accept folded empty strings, the ATL triplet, or both complete sets."""
    labels = {folded_bss_label(raw, obj, s): len(s.data) for s in sections}
    if len(labels) != len(sections):
        return {}
    literals = {name: len(data) for name, data in EMPTY_STRINGS.items()}
    if labels == ATL_BSS or labels == {**ATL_BSS, **literals} or labels.items() <= literals.items():
        return labels
    return {}


# Storage widths, excluding padding. Other globals can occupy the spaces
# between these fields in mixed blocks.
GEOMETRY_WIDTHS = {
    "_CELL_DIAG_SLOPE_ANGLE": 8, "_CELL_LEPTON_DIAG": 8, "_CELL_SLOPE_ANGLE": 8,
    "_LEPTONS_PER_PIXEL": 8, "_PIXELS_PER_LEPTON": 8, "_RAD_45": 8, "_RAD_60": 8, "_RAD_90": 8,
    "_BRIDGE_LEPTON_HEIGHT": 4, "_LEVEL_LEPTON_H": 4,
    "_CELL_CENTER_COORD": 12, "_CELL_NONE": 4, "_COORD_NONE": 12, "_RECT_NONE": 16,
}
GEOMETRY_PADDED = {"_CELL_NONE", "_COORD_NONE", "_CELL_CENTER_COORD"}


def shared_geometry(bindings):
    """Require the same relative order in every source-scoped copy, including partial runs."""
    groups = defaultdict(dict)
    seen = set()
    for symbol, address in bindings.items():
        source, sep, name = symbol.partition("::")
        if sep and source.startswith("src/") and name in GEOMETRY_WIDTHS:
            va = int(address, 16)
            alignment = 8 if GEOMETRY_WIDTHS[name] == 8 else 4
            if va % alignment or va in seen:
                raise ValueError(f"misaligned or duplicate geometry address for {symbol}")
            seen.add(va)
            groups[source][name] = va

    full = [group for group in groups.values() if len(group) == len(GEOMETRY_WIDTHS)]
    if len(full) < 2:
        raise ValueError("insufficient independent geometry blocks")
    order = sorted(full[0], key=full[0].get)
    for source, group in groups.items():
        # Some modules omit rect.h. Others have only the rectangle, or
        # keep their sentinels in separate storage (WOnline).
        names = [name for name in order if name in group]
        for left, right in zip(names, names[1:]):
            if group[left] + GEOMETRY_WIDTHS[left] > group[right]:
                raise ValueError(f"inconsistent geometry order in {source}: {left}, {right}")

    # In unmixed blocks a Cell or Coord can include the alignment gap
    # before the following double. Keep that separate from its C++ width.
    slots = []
    for i, name in enumerate(order):
        width = GEOMETRY_WIDTHS[name]
        if name in GEOMETRY_PADDED and i + 1 < len(order) and GEOMETRY_WIDTHS[order[i + 1]] == 8:
            width = (width + 7) & -8
        slots.append((name, width))
    return tuple(slots)


@cache
def geometry_slots():
    # Reuse prepare.py's unambiguous source bindings from data/names.csv.
    from prepare import bindings
    return shared_geometry(bindings())


@cache
def geometry_without_rect():
    return tuple(slot for slot in geometry_slots() if slot[0] != "_RECT_NONE")


def geometry_extent(entries, starts):
    """Recognize the complete geometry block at its verified placement."""
    if len(entries) < len(GEOMETRY_WIDTHS) - 1:
        return None
    slots = sorted(entries)
    begin = slots[0][0]
    end = slots[-1][0] + slots[-1][1]
    if begin % 8 or end % 8 != 4:
        return None
    i = bisect_left(starts, end)
    if i == len(starts) or (i + 1 < len(starts) and starts[i + 1] == starts[i]):
        return None

    if len(slots) <= len(GEOMETRY_WIDTHS):
        expected = geometry_slots()
        if len(slots) == len(GEOMETRY_WIDTHS) - 1:
            # The 13 constants occupy 108 bytes. Accept only a full 112-byte
            # contribution, never a resize into a following literal.
            if starts[i] != end + 4:
                return None
            expected = geometry_without_rect()
        cursor = begin
        for entry, (name, width) in zip(slots, expected):
            if entry != (cursor, width, name):
                return None
            cursor += width
        if starts[i] not in (end, end + 4):
            return None
    else:
        # Mixed blocks qualify only in place. reorder checks both dense
        # layouts and requires the COFF length to reach this exact boundary.
        widths = dict(geometry_slots())
        geometry = [(va, w, n) for va, w, n in slots if n in widths]
        if starts[i] != end + 4 or [n for _, _, n in geometry] != list(widths):
            return None
        # Placement may count the alignment word following a Cell or Coord.
        variable = {"_CELL_NONE": (4, 8), "_COORD_NONE": (12, 16), "_CELL_CENTER_COORD": (12, 16)}
        for va, width, name in geometry:
            alignment = 8 if widths[name] == 8 and name != "_CELL_NONE" else 4
            if va % alignment or width not in variable.get(name, (widths[name],)):
                return None
    return (begin, end, end + 4 - begin), starts[i] == end + 4


def block_start(bindings, reserved):
    """Include any audited unnamed prefix in both the CD and COFF range checks."""
    first = min(address for address, _ in bindings.values())
    if reserved:
        first = min(first, min(start for start, _ in reserved))
    return first


def reorder(raw, bindings, extent=None, reserved=(), *, keep_size=False, compiled_widths=None):
    """Move verified BSS definitions, resizing only when all extent evidence agrees."""
    return checked_reorder(raw, bindings, extent, reserved, keep_size=keep_size, compiled_widths=compiled_widths) or raw


def checked_reorder(raw, bindings, extent, reserved, *, keep_size=False, compiled_widths=None):
    """Return None for an invalid input and the original bytes for a verified layout already in order."""
    machine, _, _, _, _, optional = struct.unpack_from("<HHIIIH", raw)
    if machine != I386 or optional:
        return None
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data
                and (not reserved or not s.flags & SCN_LNK_COMDAT)]
    separate = len(sections) > 1 and extent is not None and not reserved
    if separate:
        folded = [s for s in sections if s.flags & SCN_LNK_COMDAT]
        if not independent_bss(raw, obj, folded):
            return None
        sections = [s for s in sections if not s.flags & SCN_LNK_COMDAT]
    if len(sections) != 1 or any(s.flags & SCN_LNK_NRELOC_OVFL for s in obj.sections):
        return None
    section, = sections
    header = 20 + 40 * (section.number - 1)
    size, raw_ptr = struct.unpack_from("<II", raw, header + 16)
    if (not section.flags & UNINITIALIZED_DATA or section.flags & SCN_LNK_COMDAT
            or raw_ptr or section.relocs):
        return None
    definitions = [s for s in obj.symbols if s.section == section.number and s.name != ".bss"]
    names = {normal_name(s.name): s for s in definitions}
    if (len(names) != len(definitions) or names.keys() != bindings.keys()
            or any(s.storage not in (CLASS_STATIC, STORAGE_EXTERNAL) or s.type != 0 for s in definitions)):
        return None
    section_symbols = [i for i, name, value, sec, storage, aux in read_symbols(raw)
                       if sec == section.number and name == ".bss" and value == 0
                       and storage == CLASS_STATIC and aux == 1]
    if len(section_symbols) != 1:
        return None
    section_symbol, = section_symbols
    if any(r.symbol == section_symbol for s in obj.sections for r in s.relocs):
        return None

    origin = block_start(bindings, reserved)
    alignment = section_alignment(raw, section.number)
    end = extent[1] if extent is not None and reserved else max(
        address + width for address, width in bindings.values())
    target_size = end - origin
    resizing = target_size != size
    check_padding = resizing or keep_size
    needs_extent = check_padding or reserved or separate or end % alignment
    if origin % alignment:
        return None
    widths = compiled_widths or {}
    before = [(names[name].value, widths.get(name, width)) for name, (_, width) in bindings.items()]
    after = [(address - origin, width) for address, width in bindings.values()]
    # Audited unnamed spans occupy space in the retail block but supply no
    # symbol. Leave the compiled variable widths and all relocation indices intact.
    after.extend((start - origin, end - start) for start, end in reserved)
    if (not dense(before, size, alignment, exact_padding=check_padding)
            or not dense(after, target_size, alignment, exact_padding=check_padding)):
        return None

    table, = struct.unpack_from("<I", raw, 8)
    in_place = before == after and (not resizing or keep_size)
    if in_place and keep_size and alignment != 8:
        return None
    if needs_extent and extent != (origin, end, size):
        # A native block may end at the last definition, before the
        # alignment that the compiled extent normally includes.
        if not (in_place and keep_size and size == target_size
                and extent == (origin, end, (size + alignment - 1) & -alignment)):
            return None
    if resizing or in_place or keep_size:
        auxiliary = table + 18 * (section_symbol + 1)
        if struct.unpack_from("<IHH", raw, auxiliary) != (size, 0, 0):
            return None
    if resizing and keep_size and not 0 < size - target_size <= alignment:
        return None
    if in_place:
        return raw
    result = bytearray(raw)
    if resizing and not keep_size:
        struct.pack_into("<I", result, header + 16, target_size)
        struct.pack_into("<I", result, auxiliary, target_size)
    for name, (address, _) in bindings.items():
        struct.pack_into("<I", result, table + 18 * names[name].index + 8, address - origin)
    return bytes(result)


# The level height, Keyboard and Logic start eight bytes apart in both games
# (YR 87F768/70/78 and RA2 832460/68/70). The latter excludes 16 alignment.
KEYBOARD = "?Keyboard@@3PAUKeyboardClass@@A"
KEYBOARD_SPAN = ("_isotile.obj", "_keyboar.obj", "_logic.obj", "_rtti.obj",
                 "_rules.obj", "_warhead.obj", "_weapon.obj")


def valid_keyboard(raw):
    """Accept only the single uninitialised Keyboard pointer, possibly already aligned."""
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data]
    if len(sections) != 1:
        return False
    section, = sections
    labels = [(normal_name(s.name), s.value, s.storage, s.type) for s in obj.symbols
              if s.section == section.number and s.name != ".bss"]
    return (labels == [(KEYBOARD, 0, STORAGE_EXTERNAL, 0)] and len(section.data) == 4
            and section.flags in (0xC0300080, 0xC0400080) and not section.relocs
            and not struct.unpack_from("<I", raw, 40 + 40 * (section.number - 1))[0])


def verify_dialog_span(objects, out, *, pending=None):
    """The four ordered dialog blocks rely on the intervening alignments."""
    owners = ("nullmgr.obj", "object.obj", "objtype.obj", "obscure.obj", "options.obj",
              "overlay.obj", "overtype.obj", "ovrlight.obj", "ownrdraw.obj")
    span = [p for p in objects if p.name in owners]
    if (tuple(p.name for p in span) != owners
            or objects.index(span[-1]) - objects.index(span[0]) != len(owners) - 1):
        raise ValueError("incomplete retail dialog storage group")
    for path, size in zip(span, (None, 136, None, 0, 128, 216, 140, None, None)):
        if ((size is None or path.name in ("object.obj", "overlay.obj"))
                and not path.is_relative_to(out / "retail-bss")):
            raise ValueError(f"unstaged dialog block in {path.name}")
        if size is None:
            continue
        raw = read_object(path, pending)
        blocks = [(len(s.data), section_alignment(raw, s.number)) for s in CoffObject(raw).sections
                  if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
        if path.name == "options.obj" and blocks == [(124, 8)]:
            continue
        if blocks != ([(size, 8)] if size else []):
            raise ValueError(f"unexpected dialog storage in {path.name}")


def keyboard_layouts(objects, by_owner, starts, retail, *, pending=None):
    """Bound both mixed blocks before staging either one. Leave Keyboard as compiled."""
    span = [p for p in objects if p.name in KEYBOARD_SPAN]
    keyboard = by_owner.get("_keyboar.obj", ())
    if tuple(p.name for p in span) != KEYBOARD_SPAN or len(keyboard) != 1:
        return {}
    tile, key, logic, _, _, warhead, _ = span
    i = objects.index(tile)
    if tuple(objects[i:i + 3]) != (tile, key, logic) or not valid_keyboard(read_object(key, pending)):
        return {}
    address, width, name = keyboard[0]
    start, size, _, backed = retail.by_name[".data"]
    if (width, name) != (4, KEYBOARD) or address % 8 or address - 8 < start + backed:
        return {}
    neighbours = sorted((va, w, n, owner) for owner, slots in by_owner.items() for va, w, n in slots
                        if w > 0 and va < address + 8 + 24 and va + w > address - 8)
    if neighbours != [(address - 8, 4, "_LEVEL_LEPTON_H", "_isotile.obj"),
                      (address, width, name, key.name),
                      (address + 8, 24, "?Logic@@3VLogicClass@@A", "_logic.obj")]:
        return {}

    # The mixed geometry packer verifies both orders. Keep VC6's tail
    # only when it fills the gap up to Weapon's first definition.
    entries = by_owner.get(warhead.name, ())
    geometry = tuple((n, w) for _, w, n in sorted(entries) if n in GEOMETRY_WIDTHS)
    other = [(w, n) for _, w, n in entries if n not in GEOMETRY_WIDTHS]
    if (geometry != geometry_without_rect()
            or other != [(24, "?Warheads@@3V?$DynamicVectorClass@PAVWarheadTypeClass@@@@A")]):
        return {}
    raw = read_object(warhead, pending)
    extent = compiled_extent(raw, entries, starts, start + backed)
    if not extent:
        return {}
    begin, end, length = extent
    boundary = (end + 7) & -8
    if (not address + 8 + 24 <= begin < boundary <= start + size
            or not next_aligned_block(end, starts) or begin + length not in (end, boundary)):
        return {}
    if not any(va == boundary and w > 0 for va, w, _ in by_owner.get("_weapon.obj", ())):
        return {}
    if any(va < boundary and va + w > begin for owner, slots in by_owner.items()
           if owner != warhead.name for va, w, _ in slots if w > 0):
        return {}

    # IsoTile already needs a shorter section. Retain its existing tail
    # up to the next definition instead of raising Keyboard's alignment.
    tile_extent = compiled_extent(read_object(tile, pending), by_owner[tile.name], starts, start + backed)
    if not tile_extent:
        return {}
    first, last, length = tile_extent
    if last != address - 4 or first + length < address or not next_aligned_block(last, starts):
        return {}
    return {tile: ((first, address, length), ((last, address),)), warhead: (extent, ())}


def common_symbols(obj):
    return Counter((normal_name(s.name), s.value) for s in obj.symbols
                   if s.section == 0 and s.storage == STORAGE_EXTERNAL and s.type == 0 and s.value > 0)


def block_entries(raw, entries, extent):
    """Separate verified Commons and folded definitions outside the audited block."""
    if extent is None:
        return entries
    begin, end, _ = extent
    inside = []
    outside = []
    for address, size, name in entries:
        if begin <= address < address + size <= end:
            inside.append((address, size, name))
        elif address + size <= begin or address >= end:
            outside.append((size, name))
        else:
            return []
    if not outside:
        return inside
    obj = CoffObject(raw)
    separate = common_symbols(obj)
    # WebBrowser supplies the folded ATL module pointer in a different
    # section from its own geometry constants.
    folded = [s for s in obj.sections if s.name == ".bss" and s.data and s.flags & SCN_LNK_COMDAT]
    independent = independent_bss(raw, obj, folded)
    # Placement can include the alignment after an adjacent wide empty literal.
    if (end % 8 == 4 and begin + extent[2] == end + 4 and independent.get(WIDE_EMPTY) == 2
            and (end, 4, WIDE_EMPTY) in entries):
        independent[WIDE_EMPTY] = 4
    separate.update(independent.items())
    if any(separate[name, size] != 1 for size, name in outside):
        return []
    return inside


# The early pointer owners, dialog split and WOL definitions distinguish
# the complete inventory from the shorter, in-place layouts.
COMPANIONS = tuple(name + ".obj" for name in (
    "globals gscreen house init ion logic mainloop reinf scenario sidebar techno txtlabel2 "
    "unvqtblc wonline ownrdraw webbrowser ovrlight int abstract _zbuffer mouse wsproto "
    "conquer facing gdlgsupp dropship ddraw dsurface unittype nullmgr objtype getcpu options "
    "_wsproto _xmouse emember").split())

OWNER_ANCHORS = {
    "_wsproto.obj": ((0x887628, 4, "?PacketTransport@@3PAVWinsockInterfaceClass@@A"),),
    "_xmouse.obj": ((0x887640, 4, "?MouseCursor@@3PAVMouse@@A"),),
    "_zbuffer.obj": ((0x887644, 4, "?DepthBuffer@@3PAVZBuffer@@A"),),
    "ownrdraw.obj": ((0xAC1BA0, 64, "_?string1@?1??TextBoxCtrlProc@OwnerDraw@@YGJPAUHWND__@@IIJ@Z@4PADA"),),
    "txtlabel2.obj": ((0xB0F9EC, 4, "?SideButtonShape@OwnerDraw@@3PAVSHPStruct@@A"),
                      (0xB0FACC, 4, "?CloseButtonShape@OwnerDraw@@3PAVSHPStruct@@A"),
                      (0xB0FC58, 4, "?CommandBarRect@@3PAV?$TRect@H@@A")),
    "wonline.obj": ((0xB77E18, 4, native_wol_bss.ROUTER_MODE),),
}


def complete_layout(count, by_owner):
    """Require a unique owner and width for each relocated definition."""
    if any(count.get(name) != 1 for name in COMPANIONS):
        return False
    anchors = {va for entries in OWNER_ANCHORS.values() for va, _, _ in entries}
    actual = [(owner, row) for owner, entries in by_owner.items() for row in entries if row[0] in anchors]
    expected = [(owner, row) for owner, entries in OWNER_ANCHORS.items() for row in entries]
    return sorted(actual) == sorted(expected)


def next_aligned_block(end, starts, alignment=8):
    """Require a unique next definition at the given boundary."""
    boundary = (end + alignment - 1) & -alignment
    i = bisect_left(starts, end)
    return (i < len(starts) and starts[i] == boundary
            and (i + 1 == len(starts) or starts[i + 1] != boundary))


def fits_before_next_block(extent, gaps, starts):
    """Keep an audited COFF tail only within the next eight-byte boundary."""
    if not extent or gaps:
        return False
    begin, end, size = extent
    boundary = (end + 7) & ~7
    return (begin % 8 == 0 and begin < end < begin + size <= boundary
            and next_aligned_block(end, starts))


def packed_geometry_size(entries, aligned=()):
    """Check the offsets by packing the same fields in the supplied order."""
    cursor = 0
    for offset, width, name in sorted(entries):
        if width <= 0:
            return None
        if name in GEOMETRY_WIDTHS:
            # VC6 starts the 12-byte coordinates and 16-byte rectangle on
            # eight-byte boundaries too. Cell and the two ints take four.
            actual = GEOMETRY_WIDTHS[name]
            if width != actual and not (name in GEOMETRY_PADDED and width == actual + 4):
                return None
            width = actual
            alignment = 8 if width >= 8 else 4
        elif width == 4 and name.endswith("@4VRGBClass@@A"):
            # The fourth byte after a local RGB triple is alignment.
            width, alignment = 3, 1
        elif 1 <= width <= 4 and name.endswith(("@@3_NA", "@@2_NA", "@4EA")):
            # A byte flag can carry up to three trailing padding bytes in placement.
            alignment = 1
        elif width >= 8 and width % 4 == 0:
            # An array of ints can start at +4, while a 12-byte object
            # can require eight. Use one alignment for both orders.
            alignment = 8 if name in aligned else 4
        else:
            alignment = min(8, width & -width)
        if offset != ((cursor + alignment - 1) & -alignment):
            return None
        cursor = offset + width
    return cursor


def interior_spans(entries):
    """Find candidate holes in mixed geometry, subject to both packing checks."""
    if len(entries) <= len(GEOMETRY_WIDTHS):
        return ()
    slots = sorted(entries)
    spans = []
    for (va, w, left), (after, width, right) in zip(slots, slots[1:]):
        lo = va + w
        size = after - lo
        if size <= 0:
            continue
        # Word-sized globals can leave a hole even at an eight-byte boundary.
        if size == w == width == 4 and va % 4 == 0 and "@@3" in left and "@@3" in right:
            spans.append((lo, after))
        elif not alignment_gap(lo, after, 8):
            # A four-byte hole starting on an eight-byte boundary is
            # not alignment between a larger field and the next word.
            if size == 4 and lo % 8 == 0 and w >= 8 and width >= 4:
                spans.append((lo, after))
            elif left.endswith("@@3PAUGDLetterEntry@@A") and size * 2 == w and right == "_COORD_NONE":
                spans.append((lo, after))
            elif size == 1 or size == GEOMETRY_WIDTHS.get(right):
                spans.append((lo, after))
    return tuple(spans)


def spans_occupied(spans, symbols):
    return any(lo < va + w and va < hi for lo, hi in spans for _, va, w, _, _, _ in symbols)


def array_end_compare(obj, code, name, width, address):
    """Recognize the relocated end test in Tactical::Detach's array walk."""
    # add eax, sizeof(Selectable); cmp eax, end; jl ...
    prefix = bytes.fromhex("83c00c3d")
    operand = struct.pack("<I", address)
    if code.count(operand) != 1 or prefix + operand + b"\x7c" not in code:
        return False
    for section in obj.sections:
        if section.name != ".text":
            continue
        for r in section.relocs:
            if r.type != REL_DIR32 or normal_name(obj.by_index[r.symbol].name) != name:
                continue
            i = r.offset
            if i >= 4 and section.data[i - 4:i + 5] == prefix + struct.pack("<I", width) + b"\x7c":
                return True
    return False


def text_supports_slots(retail, slots, reserved, obj):
    """Cross-check absolute addresses in the pinned image, in addition to checking packing."""
    if retail is None or ".text" not in retail.by_name:
        return False
    start, length, _, _ = retail.by_name[".text"]
    code = retail.fill(start, length)
    if not all(struct.pack("<I", va) in code for va, _, _ in slots):
        return False
    limits = {a + w: (n, w) for a, w, n in slots if n.startswith("?SelectableObjects@Tactical@@2PAU")}
    for lo, hi in reserved:
        if lo in limits:
            name, width = limits[lo]
            if not array_end_compare(obj, code, name, width, lo):
                return False
            lo += 1
        if any(struct.pack("<I", va) in code for va in range(lo, hi)):
            return False
    return True


def atl_boundary(raw, obj, end, starts, entries):
    """Verify Init's selectany sections against the mapped group or its final pointer."""
    cursor = end
    expected = []
    for section in obj.sections:
        if section.name != ".bss" or not section.flags & SCN_LNK_COMDAT:
            continue
        name = folded_bss_label(raw, obj, section)
        if name not in ATL_BSS:
            continue
        alignment = section_alignment(raw, section.number)
        cursor = (cursor + alignment - 1) & -alignment
        expected.append((cursor, len(section.data), name))
        cursor += len(section.data)
    if [(name, width) for _, width, name in expected] != list(ATL_BSS.items()):
        return False
    mapped = sorted(row for row in entries if row[2] in ATL_BSS)
    # No other definition may start inside a contribution or in the alignment gaps.
    return (mapped in (expected, expected[-1:])
            and starts[bisect_left(starts, end):bisect_left(starts, cursor)] == [va for va, _, _ in mapped])


def compiled_extent(raw, entries, starts, zero_fill, *, retail=None, reserved=(), compiled_widths=None):
    """Check the section against its neighbours and the two symbol orders."""
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data]
    blocks = [s for s in sections if not s.flags & SCN_LNK_COMDAT]
    if len(blocks) != 1 or section_alignment(raw, blocks[0].number) != 8:
        return None
    block = blocks[0]
    size = len(block.data)
    # LINK allocates COMMONs and folded empty literals separately. Verify
    # their sizes and positions with block_entries before accepting the span.
    commons = common_symbols(obj)
    folded = independent_bss(raw, obj, [s for s in sections if s.flags & SCN_LNK_COMDAT])
    literals = folded.keys() & EMPTY_STRINGS.keys()
    slots = sorted((va, w, n) for va, w, n in entries if (n, w) not in commons and n not in literals)
    atl = ATL_BSS.keys() <= folded.keys() and any(n in ATL_BSS for _, _, n in slots)
    if atl:
        slots = [(va, w, n) for va, w, n in slots if n not in ATL_BSS]
    if not slots:
        return None
    begin = slots[0][0]
    end = max(va + width for va, width, _ in slots)
    if begin % 8:
        return None
    # Some audio globals straddle the last file-backed page. The caller
    # also checks the complete span for competing data and BSS owners.
    if begin < zero_fill:
        if retail is None or begin < retail.by_name[".data"][0] or end <= zero_fill:
            return None
        if any(retail.fill(begin, zero_fill - begin)):
            return None
    # Accept an exact-length mixed block, even with symbols out of order, once
    # both packings and the immediate neighbour are proven.
    if (starts is not None and not reserved and not compiled_widths and begin >= zero_fill
            and len(sections) == 1 and len(slots) == len(entries) > len(GEOMETRY_WIDTHS)
            and size == end - begin and end % 4 == 0 and next_aligned_block(end, starts, 4)):
        geometry = [n for _, _, n in slots if n in GEOMETRY_WIDTHS]
        if (geometry == [n for n, _ in geometry_slots()]
                and starts[bisect_left(starts, begin):bisect_left(starts, end)] == [va for va, _, _ in slots]
                and matches_packing(obj, block, slots, begin, end, ())):
            return begin, end, size
    # A four-byte-aligned neighbour can follow a shorter mixed block.
    # An adjacent folded literal also supplies a verified boundary.
    literal_tail = any(va == end and n in literals for va, _, n in entries)
    if starts is None:
        # Dropship without DSurface can shrink within the same aligned footprint.
        # Blocks with gaps must justify them independently below.
        if not reserved and (len(sections) != 1 or end % 8 != 4 or begin + size != end + 4):
            return None
    elif atl:
        if not atl_boundary(raw, obj, end, starts, entries):
            return None
    elif not next_aligned_block(end, starts):
        if end % 8 != 4 or not next_aligned_block(end, starts, 4):
            return None
        if size <= end - begin and not literal_tail:
            return None
    if len(slots) != len(entries) and sorted(block_entries(raw, entries, (begin, end, size))) != slots:
        return None
    if reserved or starts is None:
        # Require the full geometry sequence and validate the mapped
        # addresses independently of the packing checks below.
        atl_count = sum(n in ATL_BSS for _, _, n in entries) if atl else 0
        if (reserved != interior_spans(slots) or len(entries) != len(slots) + atl_count
                or len(folded) != len(sections) - 1
                or len(slots) < len(GEOMETRY_WIDTHS) or begin < zero_fill
                or not text_supports_slots(retail, slots, reserved, obj)):
            return None
    if size == end - begin and not reserved:
        # A block crossing into zero fill still needs its verified extent
        # in ordinary_block, even when VC6 already emitted the right size.
        if begin >= zero_fill and len(sections) == 1 and end % 8 == 0 and len(slots) == len(entries):
            return None
        return begin, end, size

    # Resizing requires a known set of fields in both orders.
    geometry = [n for _, _, n in slots if n in GEOMETRY_WIDTHS]
    expected = [n for n, _ in (geometry_slots() if "_RECT_NONE" in geometry else geometry_without_rect())]
    if (reserved or starts is None) and geometry != expected:
        return None
    if len(geometry) == len(slots) and (not literal_tail or len(geometry) == 1):
        return None
    if not geometry:
        # A vector of pointers and individual pointers have fixed VC6 widths.
        if not any("@@3V?$DynamicVectorClass@PA" in n for _, _, n in slots):
            return None
        if any(not ((w == 24 and "@@3V?$DynamicVectorClass@PA" in n) or (w == 4 and "@@3PA" in n))
               for _, w, n in slots):
            return None
    elif geometry not in (["_RECT_NONE"], expected):
        return None
    if not matches_packing(obj, block, slots, begin, end, reserved, compiled_widths):
        return None
    if compiled_widths:
        # The dialog tables share startup storage. Preserve the original
        # section including its final alignment up to Globals.
        if size != ((end - begin + 7) & -8) or not next_aligned_block(end, starts):
            return None
        end = begin + size
    return begin, end, size


def matches_packing(obj, block, slots, begin, end, reserved, compiled_widths=None):
    """Require the same named fields to account for both independent layouts."""
    size = len(block.data)
    definitions = [s for s in obj.symbols if s.section == block.number and s.name != ".bss"]
    offsets = {normal_name(s.name): s.value for s in definitions}
    if (len(definitions) != len(offsets) or len(offsets) != len(slots)
            or offsets.keys() != {n for _, _, n in slots}):
        return False
    aligned = {n for va, _, n in slots if va % 8 == offsets[n] % 8 == 0}
    target = [(va - begin, w, n) for va, w, n in slots]
    target.extend((lo - begin, hi - lo, "") for lo, hi in reserved)
    widths = compiled_widths or {}
    compiled = [(offsets[n], widths.get(n, w), n) for _, w, n in slots]
    return (packed_geometry_size(target, aligned) == end - begin
            and packed_geometry_size(compiled, aligned) == size)


def owner_draw_references(obj, slots):
    """Check the single unreferenced buffer documented in names.csv."""
    if [n for _, _, n in slots if n in GEOMETRY_WIDTHS] != [n for n, _ in geometry_slots()]:
        return None
    # The inferred byte array between TextBoxCtrlProc's buffer and the slope
    # has no code reference. Require both neighbours and its COFF footprint.
    anchor, = OWNER_ANCHORS["ownrdraw.obj"]
    if anchor not in slots:
        return None
    index = slots.index(anchor) + 1
    if index + 1 >= len(slots):
        return None
    va, width, name = slots[index]
    if (va != anchor[0] + anchor[1] or name != f"?DAT_{va:08X}@@3PAEA"
            or slots[index + 1] != (va + width, GEOMETRY_WIDTHS["_CELL_SLOPE_ANGLE"], "_CELL_SLOPE_ANGLE")
            or any(normal_name(obj.by_index[r.symbol].name) == name for s in obj.sections for r in s.relocs)):
        return None
    return slots[:index] + slots[index + 1:]


def leading_layouts(objects, by_owner, starts, retail, complete, *, pending=None):
    """OwnerDraw has an unnamed span before its first label."""
    paths = [p for p in objects if p.name == "ownrdraw.obj"]
    slots = sorted(by_owner.get("ownrdraw.obj", ()))
    if not complete or len(paths) != 1 or not slots:
        return {}
    path, = paths
    raw = read_object(path, pending)
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data]
    blocks = [s for s in sections if not s.flags & SCN_LNK_COMDAT]
    folded = [s for s in sections if s.flags & SCN_LNK_COMDAT]
    if (len(blocks) != 1 or section_alignment(raw, blocks[0].number) != 8
            or len(independent_bss(raw, obj, folded)) != len(folded)):
        return {}
    block, = blocks
    end = slots[-1][0] + slots[-1][1]
    begin = max((v + w for v, w, _ in by_owner.get("ovrlight.obj", ())), default=None)
    after = min((v for v, _, _ in by_owner.get("palette.obj", ())), default=None)
    start, length, _, backed = retail.by_name[".data"]
    if (begin is None or after != ((end + 7) & -8) or not next_aligned_block(end, starts)
            or begin % 8 or not start + backed <= begin < slots[0][0] < end <= start + length):
        return {}
    gaps = [(begin, slots[0][0])]
    gaps.extend((v + w, a) for (v, w, _), (a, _, _) in zip(slots, slots[1:])
                if a > v + w and not alignment_gap(v + w, a, 8))
    refs = owner_draw_references(obj, slots)
    if (refs is None or any(not 8 <= hi - lo < 16 for lo, hi in gaps)
            or not matches_packing(obj, block, slots, begin, end, gaps)
            or not text_supports_slots(retail, refs, gaps, obj)):
        return {}
    return {path: ((begin, end, len(block.data)), tuple(gaps))}


def audio_layouts(audio, player, by_owner, starts, retail, *, pending=None):
    """Keep both compiled lengths. Only Audio's symbols still need ordering."""
    fields = sorted(by_owner.get("audio.obj", ()))
    slots = sorted(by_owner.get("audplay.obj", ()))
    if (len(fields) < 2 or len(slots) != 7 or slots[0][2] != "_thread"
            or slots[-1][1:] != (4, "_threadCreated")):
        return {}
    first = fields[0][0]
    last = fields[-1][0] + fields[-1][1]
    thread = slots[0][0]
    end = slots[-1][0] + slots[-1][1]
    after = min((v for v, _, _ in by_owner.get("audtimer.obj", ())), default=None)
    start, length, _, backed = retail.by_name[".data"]
    if (not start + backed <= last < thread < end <= start + length
            or thread - last != 8 or not next_aligned_block(last, starts, 16)
            or after != ((end + 7) & -8) or not next_aligned_block(end, starts)):
        return {}

    # VC6's packing of Audio ends at the thread, eight bytes past the
    # last named CD field. Require the space to be unused before retaining it.
    gap = ((last, thread),)
    layouts = {}
    for path, entries, begin, limit, gaps in ((audio, fields, first, thread, gap),
                                              (player, slots, thread, end, ())):
        raw = read_object(path, pending)
        obj = CoffObject(raw)
        blocks = [s for s in obj.sections if s.name == ".bss" and s.data]
        if (len(blocks) != 1 or len(blocks[0].data) != limit - begin
                or section_alignment(raw, blocks[0].number) != 8
                or not matches_packing(obj, blocks[0], entries, begin, limit, gaps)):
            return {}
        layouts[path] = (begin, limit, limit - begin), gaps
        if path == player and not text_supports_slots(retail, slots, gap, obj):
            return {}
    return layouts


# These contributions require the full set of surrounding owners. Dropship
# also has a verified standalone extent for partial links.
REQUIRED = {name + ".obj" for name in (
    "wsproto mouse dropship dsurface emember gscreen init ion nullmgr objtype sidebar "
    "techno txtlabel2 unittype gdlgsupp").split()}


def byte_guard(obj, name):
    """Require direct byte loads and stores of a VC6 local-static guard."""
    definitions = [s for s in obj.symbols if s.name == name and s.section > 0]
    if len(definitions) != 1:
        return False
    symbol, = definitions
    if symbol.storage != CLASS_STATIC or symbol.type or obj.sections[symbol.section - 1].name != ".bss":
        return False
    operations = set()
    for section in obj.sections:
        if section.name.startswith(".debug$"):
            continue
        for r in section.relocs:
            if r.symbol != symbol.index:
                continue
            i = r.offset
            # mov r8, [disp32] or mov [disp32], r8, with no addend.
            if (not section.is_code or r.type != REL_DIR32 or i < 2
                    or section.data[i - 1] & 0xC7 != 5 or section.data[i:i + 4] != bytes(4)):
                return False
            operations.add(section.data[i - 2])
    return operations == {0x8A, 0x88}


def field_widths(raw, entries):
    """Separate byte fields from padding counted in their placement slots."""
    fields = []
    obj = None
    for va, width, name in entries:
        if 1 < width <= 8:
            if name.endswith(("@@3_NA", "@@2_NA", "@@3EA", "@4EA")):
                width = 1
            elif name.startswith("_$S") and name[3:].isdigit():
                if obj is None:
                    obj = CoffObject(raw)
                if byte_guard(obj, name):
                    width = 1
        fields.append((va, width, name))
    return fields


def complete_block(raw, entries, owner, retail, *, starts=(), symbols=None):
    """Use placement widths except for typed objects followed by alignment."""
    fields = field_widths(raw, entries)
    bindings = {}
    for va, width, name in fields:
        if name in bindings:
            raise ValueError(f"duplicate BSS symbol in {owner}")
        bindings[name] = va, width
    if not bindings or retail is None:
        raise ValueError(f"missing BSS layout in {owner}")
    start, _, _, backed = retail.by_name[".data"]
    widths = dialog_widths(raw, bindings, retail.fill) if owner == "gdlgsupp.obj" else None
    gaps = interior_spans(entries)
    if gaps and (symbols is None or spans_occupied(gaps, symbols)):
        raise ValueError(f"unverified BSS gap in {owner}")
    # Preserve padding in placement except where Init's final byte
    # determines the alignment of the following ATL contributions.
    mapped = entries if gaps and ATL_BSS.keys().isdisjoint(bindings) else fields
    extent = compiled_extent(raw, mapped, starts, start + backed, retail=retail,
                             reserved=gaps, compiled_widths=widths)
    if extent is None:
        raise ValueError(f"unrecognized BSS extent in {owner}")
    bindings = {n: (va, w) for va, w, n in block_entries(raw, fields, extent)}
    keep = fits_before_next_block(extent, gaps, starts)
    result = reorder(raw, bindings, extent, gaps, keep_size=keep, compiled_widths=widths)
    if result == raw:
        raise ValueError(f"unrecognized BSS block in {owner}")
    return result


def ordinary_block(raw, entries, owner, extent, reserved, keep_size, retail, rows, symbols):
    """Check the whole interval, including unnamed spans and file-backed zero fill."""
    entries = block_entries(raw, entries, extent)
    bindings = {name: (va, width) for va, width, name in entries}
    if len(bindings) != len(entries) or len(entries) < 2:
        return None
    begin = block_start(bindings, reserved)
    end = extent[1] if reserved else max(va + width for va, width, _ in entries)
    # Tab and Tactical now fit independently. Reject stale objects instead
    # of moving their shared boundary to compensate for either size.
    if owner in ("tab.obj", "tactical.obj") and extent and extent[2] != end - begin:
        return None
    start, size, _, backed = retail.by_name[".data"]
    if (not start <= begin < end <= start + size
            or any(va < end and va + w > begin and src != owner for va, w, _, src in rows)
            or spans_occupied(reserved, symbols)):
        return None
    tail = min(end, start + backed)
    if begin < tail:
        if (not extent or extent[:2] != (begin, end) or any(retail.fill(begin, tail - begin))
                or any(k != "bss" and va < tail and va + w > begin for _, va, w, _, k, _ in symbols)):
            return None
    return checked_reorder(raw, bindings, extent, reserved, keep_size=keep_size)


def stage(objects, objdir, out, placement, *, pending=None):
    if not placement or not paths.RETAIL.is_file() or not paths.TOTALS.is_file():
        return objects
    rows = [(va, size, normal_name(name), owner) for _, va, size, name, kind, owner
            in placement["symbols"] if kind == "bss"]
    by_owner = defaultdict(list)
    for address, size, name, owner in rows:
        by_owner[owner].append((address, size, name))
    retail = Retail(paths.RETAIL)
    counts = Counter(p.name for p in objects)
    complete = complete_layout(counts, by_owner)
    geometry = {"abstract.obj", "options.obj"}
    required = REQUIRED | {"globals.obj", "wonline.obj", "audplay.obj", "ownrdraw.obj"} | geometry if complete else set()
    starts = sorted(va for va, size, _, _ in rows if size > 0)
    extents = leading_layouts(objects, by_owner, starts, retail, complete, pending=pending)
    if complete:
        # The previous object needs the verified boundary before the first label.
        starts = sorted(starts + [extent[0] for extent, _ in extents.values()])
    # A library object can share a basename with a game object but
    # contribute no BSS. Never choose between two contributing objects.
    candidates = defaultdict(list)
    if complete:
        for path in objects:
            if counts[path.name] > 1 and path.name in by_owner and path not in extents:
                if any(s.name == ".bss" and s.data for s in CoffObject(read_object(path, pending)).sections):
                    candidates[path.name].append(path)
    audio = {}
    if complete and ("audplay.obj" in by_owner or counts["audplay.obj"]):
        sources = candidates["audio.obj"] if counts["audio.obj"] > 1 else [
            p for p in objects if p.name == "audio.obj"]
        players = [p for p in objects if p.name == "audplay.obj"]
        if len(sources) == len(players) == 1 and objects.index(sources[0]) < objects.index(players[0]):
            audio = audio_layouts(sources[0], players[0], by_owner, starts, retail, pending=pending)
        if not audio:
            raise ValueError("unverified Audio / AudPlay layout")
        extents.update(audio)
    keyboard = {}
    if complete and any(counts[owner] for owner in KEYBOARD_SPAN):
        keyboard = keyboard_layouts(objects, by_owner, starts, retail, pending=pending)
        if not keyboard:
            raise ValueError("unverified IsoTile / Keyboard / Warhead layout")
        extents.update(keyboard)
    staged = list(objects)
    for i, path in enumerate(objects):
        owner = path.name
        entries = by_owner[owner]
        if len(entries) < 2 or (counts[owner] != 1 and path not in extents and candidates[owner] != [path]):
            if owner in required:
                raise ValueError(f"incomplete BSS layout in {owner}")
            continue
        if owner in ("audplay.obj", "ownrdraw.obj") and path not in extents:
            if complete:
                raise ValueError(f"unverified leading BSS span in {owner}")
            continue
        raw = read_object(path, pending)
        if complete and owner == "wonline.obj":
            callers = {p.name: CoffObject(read_object(p, pending)) for p in objects
                       if p.name in native_wol_bss.ROUTER_CALLERS and counts[p.name] == 1}
            ordered = native_wol_bss.order(raw, entries, placement.get("pieces", ()), retail, callers)
            if ordered == raw:
                continue
        elif complete and owner == "globals.obj":
            ordered = order_globals_storage(raw, entries, retail, starts)
            if ordered == raw:
                continue
        elif complete and owner in REQUIRED:
            ordered = complete_block(raw, entries, owner, retail, starts=starts,
                                     symbols=placement["symbols"])
        else:
            extent, gaps = extents.get(path, (None, ()))
            if complete or extent:
                entries = field_widths(raw, entries)
            keep = fits_before_next_block(extent, gaps, starts)
            if not extent and owner not in geometry and owner != "_warhead.obj":
                gaps = interior_spans(entries) if owner not in REQUIRED else ()
                if gaps and counts[owner] != 1:
                    continue
                if complete or gaps or owner == "dropship.obj":
                    start, _, _, backed = retail.by_name[".data"]
                    extent = compiled_extent(raw, entries, starts if complete else None,
                                             start + backed, retail=retail, reserved=gaps)
                    if not extent and (gaps or not complete):
                        continue
                    if extent:
                        begin, end, size = extent
                        keep = size == end - begin or fits_before_next_block(extent, gaps, starts)
            if not extent and (complete or owner != "abstract.obj"):
                extent, keep = geometry_extent(entries, starts) or (None, False)
            if complete and owner == "abstract.obj":
                # The first complete geometry block follows the verified DepthBuffer pointer.
                (address, width, _), = OWNER_ANCHORS["_zbuffer.obj"]
                if not extent or extent[0] != address + width:
                    raise ValueError("unrecognized Abstract geometry block")
            ordered = ordinary_block(raw, entries, owner, extent, gaps, complete and keep,
                                     retail, rows, placement["symbols"])
            if path in keyboard and ordered is None:
                raise ValueError(f"unexpected mixed BSS layout in {owner}")
            if path in audio:
                if ordered is None or (owner == "audplay.obj" and ordered != raw):
                    raise ValueError(f"unexpected audio layout in {owner}")
                if ordered == raw:
                    continue
            if complete and owner in geometry:
                if not keep or len(entries) != len(GEOMETRY_WIDTHS):
                    raise ValueError(f"unexpected geometry layout in {owner}")
                if ordered == raw:
                    continue
        if ordered is None or ordered == raw:
            if owner in required:
                raise ValueError(f"unrecognized BSS layout in {owner}")
            continue
        if owner == "wonline.obj" and complete:
            target = out / "retail-wol-bss" / owner
        else:
            target = out / "retail-bss" / (path.relative_to(objdir) if path.is_relative_to(objdir) else owner)
        stage_object(target, ordered, pending)
        staged[i] = target
    if complete:
        verify_dialog_span(staged, out, pending=pending)
    return staged


DIALOG_STARTS = "?GameDialogStartEntries@@3PAUGDNameEntry@@A"
DIALOG_TEAMS = "?GameDialogTeamEntries@@3PAUGDLetterEntry@@A"
DIALOG_COLORS = "?GameDialogColors@@3PAUGDColorEntry@@A"
DIALOG_STRIDE = 12
STORE_EAX = b"\xA3"
STORE_IMMEDIATE = b"\xC7\x05"
DIALOG_STORES = {
    DIALOG_STARTS: (STORE_IMMEDIATE,) * 9,
    DIALOG_COLORS: (STORE_EAX,) * 9,
    DIALOG_TEAMS: (STORE_EAX,) * 4 + (STORE_IMMEDIATE,),
}


def dialog_tables(entries):
    """The ninth start and color records reuse geometry after startup."""
    # The five team records have four bytes of trailing alignment.
    widths = {name: len(ops) * DIALOG_STRIDE for name, ops in DIALOG_STORES.items()}
    widths[DIALOG_TEAMS] += 4
    shared = 8 * DIALOG_STRIDE
    expected = GEOMETRY_WIDTHS.keys() | widths.keys()
    if (entries.keys() != expected
            or entries[DIALOG_STARTS][1] != shared or entries[DIALOG_COLORS][1] != shared
            or entries[DIALOG_TEAMS][1] != widths[DIALOG_TEAMS]):
        raise ValueError("unexpected gdlgsupp buffer inventory")
    aliases = {name: (va, size) for name, (va, size) in entries.items()
               if any(entries[key][0] < va < entries[key][0] + width for key, width in widths.items())}
    rect = entries[DIALOG_STARTS][0] + shared
    angle = entries[DIALOG_COLORS][0] + shared
    if aliases != {"_RECT_NONE": (rect, 16), "_RAD_45": (angle, 8), "_PIXELS_PER_LEPTON": (angle + 8, 8)}:
        raise ValueError("unexpected gdlgsupp startup aliases")
    return widths


def dialog_initializers(ctors, manifest):
    """Locate the grouped text contribution and the bounds of each startup function."""
    names = {s.name for s in ctors}
    rows = [(r["sym"], int(r["addr"], 16), int(r["len"], 16)) for r in manifest
            if r["tu"] == "src/gdlgsupp.cpp" and r["sym"] in names]
    if not names or len(rows) != len(ctors) or {n for n, _, _ in rows} != names or len(names) != len(ctors):
        raise ValueError("unexpected gdlgsupp initializer inventory")
    offsets = {s.name: s.value for s in ctors}
    bases = {address - offsets[name] for name, address, _ in rows}
    if len(bases) != 1:
        raise ValueError("inconsistent gdlgsupp initializer addresses")
    start, = bases
    ranges = sorted((offsets[name], offsets[name] + size) for name, _, size in rows)
    if any(lo >= hi or (i and ranges[i - 1][1] > lo) for i, (lo, hi) in enumerate(ranges)):
        raise ValueError("invalid gdlgsupp initializer boundaries")
    return start, ranges


def dialog_widths(raw, entries, retail):
    """Prove the table extents and the lifetime of the overlapping startup data."""
    from place_reconstructed import Object
    obj = Object(raw)
    block, = [s for s in obj.coff.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    widths = dialog_tables(entries)
    by_id = obj.coff.by_index
    geometry = {t.index: normal_name(t.name) for t in obj.coff.symbols
                if t.section == block.number and t.name != ".bss" and normal_name(t.name) not in widths}
    if (len(geometry) != len(GEOMETRY_WIDTHS) or set(geometry.values()) != entries.keys() - widths.keys()
            or any(by_id[i].storage != CLASS_STATIC for i in geometry)):
        raise ValueError("unexpected gdlgsupp startup definitions")
    crt, = [sec for sec in obj.coff.sections if sec.name == ".CRT$XCU"]
    ctors = [by_id[r.symbol] for r in crt.relocs]
    if len(ctors) != len(GEOMETRY_WIDTHS) or any(not x.name.startswith("_$E") for x in ctors):
        raise ValueError("unexpected gdlgsupp constructor list")
    text, = {x.section for x in ctors}
    start, ranges = dialog_initializers(ctors, json.loads(paths.MANIFEST.read_text()))
    if text <= 0 or ranges[-1][1] > len(obj.coff.sections[text - 1].data):
        raise ValueError("invalid gdlgsupp initializer section")
    verify_dialog_stores(obj.coff.sections[text - 1], by_id, retail, start, ranges[-1][1], entries)
    # Verify every operand against the actual startup code, including the
    # instruction addressing mode. A later reference would make sharing unsafe.
    direct = {bytes.fromhex(k) for k in ("dd1d", "dd05", "dc25", "dc0d", "dc35", "c705", "51a1", "db05")}
    seen = []
    for sec in obj.coff.sections:
        if sec.name.startswith(".debug"):
            continue
        for r in sec.relocs:
            if r.symbol not in geometry:
                continue
            a = r.offset
            if (sec.name != ".text" or sec.number != text or r.type != REL_DIR32
                    or not any(lo + 2 <= a and a + 4 <= hi for lo, hi in ranges)):
                raise ValueError("escaping gdlgsupp initializer")
            target, width = entries[geometry[r.symbol]]
            addend, = struct.unpack_from("<I", sec.data, a)
            op = sec.data[a - 2:a]
            if (addend >= width or (op[-1] != 0xA3 and op not in direct)
                    or retail(start + a - 2, 6) != op + struct.pack("<I", target + addend)):
                raise ValueError("unverified gdlgsupp initializer operand")
            seen.append(r.symbol)
    if len(seen) != 31 or set(seen) != geometry.keys():
        raise ValueError("incomplete gdlgsupp startup references")
    return widths


def verify_dialog_stores(section, symbols, retail, start, startup_end, entries):
    """Match every label pointer store, including the two that reuse geometry."""
    seen = Counter()
    for r in section.relocs:
        table = normal_name(symbols[r.symbol].name)
        if table not in DIALOG_STORES:
            continue
        a = r.offset
        op = section.data[a - 2:a]
        if op.endswith(STORE_EAX):
            op = STORE_EAX
        elif op != STORE_IMMEDIATE:
            continue
        i = seen[table]
        target = entries[table][0] + i * DIALOG_STRIDE
        if (r.type != REL_DIR32 or a - len(op) < startup_end or i >= len(DIALOG_STORES[table])
                or op != DIALOG_STORES[table][i]
                or section.data[a:a + 4] != struct.pack("<I", i * DIALOG_STRIDE)
                or retail(start + a - len(op), len(op) + 4) != op + struct.pack("<I", target)):
            raise ValueError("unverified dialog entry store")
        seen[table] += 1
    if any(seen[name] != len(ops) for name, ops in DIALOG_STORES.items()):
        raise ValueError("missing dialog entry store")
