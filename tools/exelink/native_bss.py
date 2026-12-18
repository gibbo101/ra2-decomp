# SPDX-License-Identifier: MIT
"""Restore the retail offsets within completely verified native BSS blocks."""

from bisect import bisect_left
from collections import Counter, defaultdict
import csv
import struct

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import (CLASS_STATIC, COMDAT_ANY, I386, SCN_LNK_COMDAT, SCN_LNK_NRELOC_OVFL,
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


def order_globals_storage(raw, entries):
    """Restore the queue and scenario runs in the existing Globals contribution."""
    size = 0x1DAC46
    obj = CoffObject(raw)
    blocks = [s for s in obj.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(blocks) != 1 or len(blocks[0].data) != size or section_alignment(raw, blocks[0].number) != 8:
        return raw
    offsets = {normal_name(s.name): s.value for s in obj.symbols
               if s.section == blocks[0].number and s.name != ".bss"}
    slots = {va: (offsets.get(name), width) for va, width, name in entries}
    anchors = {
        0x008B41F8: (0x140, 1884176), 0x00A802C8: (0x1CC188, 14736),
        0x00A83C58: (0x1CFB18, 16), 0x00A83C68: (0x1CFB28, 24),
        0x00A83C80: (0x1CFB40, 24), 0x00A83C98: (0x1CFB58, 24),
        0x00A83CB8: (0x1CFB70, 24), 0x00A83CD0: (0x1CFB88, 4),
        0x00A83ED0: (0x1CFB90, 29452), 0x00A8B238: (0x1D70F8, 12508),
        0x00A8E7B0: (0x1DA690, 276), 0x00A8E9A8: (0x1DA880, 24),
        0x00A8E9C0: (0x1DA898, 176), 0x00A8EA70: (0x1DA948, 116),
        0x00A8EB60: (0x1DAA38, 184), 0x00A8ECE0: (0x1DABA0, 72),
        0x00A8ED40: (0x1DAC00, 24), 0x00A8ED84: (0x1DAC1C, 4),
        0x00A8E958: (0x1CC180, 8), 0x00A8EDD8: (0x1DAC40, 4),
    }
    if (len(entries) != len(slots) or len(slots) != 135 or any(k is None for k, _ in slots.values())
            or any(slots.get(va) != pair for va, pair in anchors.items())
            or not dense(slots.values(), size, 8, exact_padding=True)):
        return raw

    # The retail image uses pooled literals in Abstype and Airctype. No
    # symbols in Globals occupy the eight bytes between Teams and Units.
    bindings = {name: (va, 1 if name.endswith("@@3_NA") else width)
                for va, width, name in entries}
    spans = ((0x8B4100, 0x8B4108), (0x8B4170, 0x8B4178), (0xA80240, 0xA802C8), (0xA83CB0, 0xA83CB8),
             (0xA83CD7, 0xA83CD9), (0xA83E28, 0xA83E30), (0xA8EB18, 0xA8EB20),
             (0xA8ED5E, 0xA8ED61), (0xA8ED62, 0xA8ED63), (0xA8ED65, 0xA8ED6B),
             (0xA8ED6C, 0xA8ED72), (0xA8ED88, 0xA8ED8C), (0xA8EDA4, 0xA8EDD8))
    return reorder(raw, bindings, (0x008B40C8, 0x00A8EDDD, size), spans)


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


def independent_bss(raw, obj, sections):
    """Accept folded empty strings, the ATL triplet, or both complete sets."""
    labels = {folded_bss_label(raw, obj, s): len(s.data) for s in sections}
    if len(labels) != len(sections):
        return {}
    literals = {name: len(data) for name, data in EMPTY_STRINGS.items()}
    if labels == ATL_BSS or labels == {**ATL_BSS, **literals} or labels.items() <= literals.items():
        return labels
    return {}


# Restore the relative positions without shifting later objects. A complete
# extent can replace an in-place layout once the next boundary is verified.
IN_PLACE = {
    "coord.obj": (0x0089F680, 0x0089F75C, 224),
    "modemhst.obj": (0x00ABF090, 0x00ABF110, 136),
    "msglist.obj": (0x00ABFC10, 0x00ABFC8C, 128),
    "phoneed.obj": (0x00AC4AB0, 0x00AC4B2C, 128),
    "radar.obj": (0x00B048A0, 0x00B04A3C, 420),
    "vein.obj": (0x00B1D250, 0x00B1D2F4, 172),
    "vqa.obj": (0x00B45B10, 0x00B45BA5, 153),
}


# Geometry-only modules share one sequence of CD slots. Widths include
# alignment after Cell and Coord. The last height ends at +124, while
# the same definitions in VC6 hash order occupy 128 bytes.
GEOMETRY_SLOTS = (
    ("_RAD_90", 8), ("_RECT_NONE", 16), ("_CELL_NONE", 8), ("_CELL_LEPTON_DIAG", 8),
    ("_RAD_60", 8), ("_CELL_SLOPE_ANGLE", 8), ("_COORD_NONE", 16),
    ("_CELL_DIAG_SLOPE_ANGLE", 8), ("_RAD_45", 8), ("_PIXELS_PER_LEPTON", 8),
    ("_CELL_CENTER_COORD", 12), ("_BRIDGE_LEPTON_HEIGHT", 4),
    ("_LEPTONS_PER_PIXEL", 8), ("_LEVEL_LEPTON_H", 4),
)


def geometry_extent(entries, starts):
    """Recognize the complete geometry block at its verified placement."""
    if len(entries) != len(GEOMETRY_SLOTS):
        return None
    slots = sorted(entries)
    begin = cursor = slots[0][0]
    if begin % 8:
        return None
    for entry, (name, width) in zip(slots, GEOMETRY_SLOTS):
        if entry != (cursor, width, name):
            return None
        cursor += width
    # The four tight neighbours leave no room for VC6's trailing word.
    # Keep both COFF size fields when the next block starts at +128.
    i = bisect_left(starts, cursor)
    if (i == len(starts) or starts[i] not in (cursor, begin + 128)
            or (i + 1 < len(starts) and starts[i + 1] == starts[i])):
        return None
    return (begin, cursor, 128), starts[i] == begin + 128


def block_start(bindings, reserved):
    """Include any audited unnamed prefix in both the CD and COFF range checks."""
    first = min(address for address, _ in bindings.values())
    if reserved:
        first = min(first, min(start for start, _ in reserved))
    return first


def reorder(raw, bindings, extent=None, reserved=(), *, keep_size=False, dialog_image=None):
    """Move verified BSS definitions, resizing only when all extent evidence agrees."""
    machine, _, _, _, _, optional = struct.unpack_from("<HHIIIH", raw)
    if machine != I386 or optional:
        return raw
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data
                and (not reserved or not s.flags & SCN_LNK_COMDAT)]
    separate = len(sections) > 1 and extent is not None and not reserved
    if separate:
        folded = [s for s in sections if s.flags & SCN_LNK_COMDAT]
        if not independent_bss(raw, obj, folded):
            return raw
        sections = [s for s in sections if not s.flags & SCN_LNK_COMDAT]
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

    origin = block_start(bindings, reserved)
    alignment = section_alignment(raw, section.number)
    end = extent[1] if extent is not None and reserved else max(
        address + width for address, width in bindings.values())
    target_size = end - origin
    resizing = target_size != size
    check_padding = resizing or keep_size
    needs_extent = check_padding or reserved or separate or end % alignment
    if origin % alignment or (needs_extent and extent != (origin, end, size)):
        return raw
    widths = {}
    if dialog_image is not None:
        widths = dialog_widths(raw, bindings, dialog_image)
    before = [(names[name].value, widths.get(name, width)) for name, (_, width) in bindings.items()]
    after = [(address - origin, width) for address, width in bindings.values()]
    # Audited unnamed spans occupy space in the retail block but supply no
    # symbol. Leave the compiled variable widths and all relocation indices intact.
    after.extend((start - origin, end - start) for start, end in reserved)
    if (not dense(before, size, alignment, exact_padding=check_padding)
            or not dense(after, target_size, alignment, exact_padding=check_padding)):
        return raw
    if before == after and not resizing:
        return raw

    table, = struct.unpack_from("<I", raw, 8)
    result = bytearray(raw)
    if resizing:
        auxiliary = table + 18 * (section_symbol + 1)
        if struct.unpack_from("<IHH", raw, auxiliary) != (size, 0, 0):
            return raw
        if keep_size:
            if not 0 < size - target_size <= alignment:
                return raw
        else:
            struct.pack_into("<I", result, header + 16, target_size)
            struct.pack_into("<I", result, auxiliary, target_size)
    for name, (address, _) in bindings.items():
        struct.pack_into("<I", result, table + 18 * names[name].index + 8, address - origin)
    return bytes(result)


def compact_abstract(raw, rows):
    """Keep the leading RAD_90 and the CD runs inside the shared aligned footprint."""
    anchors = {name: (va, width) for _, va, width, name, kind, owner in rows
               if owner == "abstract.obj" and kind == "bss"}
    if (len(anchors) != 15 or anchors.get("_RAD_90") != (0x00887648, 8)
            or anchors.get("_RECT_NONE") != (0x00887630, 16)
            or anchors.get("_RECT_NONE_2") != (0x00887650, 16)
            or anchors.get("_CELL_NONE") != (0x00887660, 8)
            or anchors.get("_COORD_NONE") != (0x00887680, 16)
            or anchors.get("_CELL_DIAG_SLOPE_ANGLE") != (0x00887690, 8)
            or anchors.get("_LEVEL_LEPTON_H") != (0x008876C0, 4)):
        return raw
    # Cell and Coord each occupy four bytes less than their CD slots.
    # Keep the rectangle and CELL_LEPTON_DIAG at their section offsets.
    targets = {"_RAD_90": (0, 8), "_CELL_NONE": (76, 4), "_RECT_NONE": (24, 16),
               "_RECT_NONE_2": (104, 16), "_COORD_NONE": (120, 12)}
    for name, (va, width) in anchors.items():
        if name in targets:
            continue
        if 0x00887690 <= va < va + width <= 0x008876A0:
            pos = 8 + va - 0x00887690
        elif 0x008876A0 <= va < va + width <= 0x008876C4:
            pos = 40 + va - 0x008876A0
        elif 0x00887668 <= va < va + width <= 0x00887680:
            pos = 80 + va - 0x00887668
        else:
            return raw
        if pos % min(width & -width, 8):
            return raw
        targets[name] = pos, width
    if sum(size for _, size in targets.values()) != 132:
        return raw
    return reorder(raw, targets, (0, 132, 144))


def order_depth_storage(objects, out, placement, retail):
    """Both ZGradients and DepthBuffer end at the first Abstract contribution."""
    paths = {name: [p for p in objects if p.name == name] for name in ("_zbuffer.obj", "abstract.obj")}
    if not all(len(group) == 1 for group in paths.values()):
        return objects
    depth, = paths["_zbuffer.obj"]
    abstract, = paths["abstract.obj"]
    symbols = placement["symbols"]
    initialized = "?ZGradients@@3PAUZGradStruct@@A"
    pointer = "?DepthBuffer@@3PAVZBuffer@@A"
    rows = {(va, size, name, kind, owner) for _, va, size, name, kind, owner in symbols
            if 0x00817710 <= va < 0x00817771 or 0x00887644 <= va < 0x00887649}
    if rows != {(0x00817710, 96, initialized, "global", depth.name),
                (0x00817770, 28, "??_R0?AUIRTTITypeInfo@@@8", "rtti", abstract.name),
                (0x00887644, 4, pointer, "bss", depth.name),
                (0x00887648, 8, "_RAD_90", "bss", abstract.name)}:
        return objects

    raw = depth.read_bytes()
    obj = CoffObject(raw)
    live = [s for s in obj.sections if s.data and not s.name.startswith((".debug$", ".drectve"))]
    if (sorted(s.name for s in live) != [".bss", ".data"]
            or any(s.is_code or s.relocs or s.flags & SCN_LNK_COMDAT for s in live)):
        return objects
    bss, data = sorted(live, key=lambda sec: sec.name)
    labels = [(s.name, s.value, s.section, s.storage) for s in obj.symbols
              if s.section in (bss.number, data.number) and s.name not in (".bss", ".data")]
    if (not bss.flags & UNINITIALIZED_DATA or data.flags & UNINITIALIZED_DATA
            or len(bss.data) != 4 or section_alignment(raw, bss.number) != 4
            or data.data != retail.fill(0x00817710, 96)
            or sorted(labels) != [(pointer, 0, bss.number, STORAGE_EXTERNAL),
                                  (initialized, 0, data.number, STORAGE_EXTERNAL)]):
        return objects
    original = abstract.read_bytes()
    # The separate _xmouse contribution carries its own RECT_NONE.
    # The depth pointer follows the cursor and immediately precedes Abstract.
    if {(va, size, name, owner) for _, va, size, name, kind, owner in symbols
            if kind == "bss" and va < 0x00887648 and va + size > 0x00887630} == {
            (0x00887630, 16, "_RECT_NONE", "_xmouse.obj"),
            (0x00887640, 4, "?MouseCursor@@3PAVMouse@@A", "_xmouse.obj"),
            (0x00887644, 4, pointer, depth.name)}:
        result = [p for p in objects if p != depth]
        result.insert(result.index(abstract), depth)
        return result
    ordered = compact_abstract(original, symbols)
    if ordered == original:
        return objects
    target = out / "depth-bss" / abstract.name
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(ordered)
    result = [p for p in objects if p != depth]
    index = result.index(abstract)
    result[index:index + 1] = [depth, target]
    return result


def order_data_only(objects, rows):
    """Place a standalone BSS definition immediately before its verified neighbour."""
    by_owner = defaultdict(list)
    for row in rows:
        by_owner[row[3]].append(row)
    owners = defaultdict(list)
    for path in objects:
        owners[path.name].append(path)

    proposed = defaultdict(list)
    for path in objects:
        entries = by_owner[path.name]
        if len(entries) != 1 or len(owners[path.name]) != 1:
            continue
        start, size, name, _ = entries[0]
        raw = path.read_bytes()
        obj = CoffObject(raw)
        live = [sec for sec in obj.sections
                if sec.data and not sec.name.startswith((".debug$", ".drectve"))]
        if len(live) != 1:
            continue
        block, = live
        if (block.name != ".bss" or len(block.data) != size or block.relocs
                or not block.flags & UNINITIALIZED_DATA or block.flags & SCN_LNK_COMDAT
                or start % section_alignment(raw, block.number)):
            continue
        symbols = [sym for sym in obj.symbols if sym.section == block.number and sym.name != ".bss"]
        if (len(symbols) != 1 or normal_name(symbols[0].name) != name
                or symbols[0].value != 0 or symbols[0].storage != STORAGE_EXTERNAL):
            continue
        end = start + size
        others = [row for row in rows if row[3] != path.name]
        if any(va < end and va + width > start for va, width, _, _ in others):
            continue
        next_start = min((va for va, _, _, _ in others if va >= end), default=None)
        next_rows = [(symbol, owner) for va, _, symbol, owner in others if va == next_start]
        if len(next_rows) != 1:
            continue
        symbol, owner = next_rows[0]
        if len(owners[owner]) != 1:
            continue
        neighbour, = owners[owner]
        neighbour_raw = neighbour.read_bytes()
        target = CoffObject(neighbour_raw)
        bss = [sec for sec in target.sections if sec.name == ".bss" and sec.data
               and sec.flags & UNINITIALIZED_DATA and not sec.flags & SCN_LNK_COMDAT]
        if len(bss) != 1:
            continue
        section, = bss
        alignment = section_alignment(neighbour_raw, section.number)
        if (next_start == ((end + alignment - 1) & -alignment)
                and any(sym.section == section.number and sym.value == 0 and normal_name(sym.name) == symbol
                        for sym in target.symbols)):
            proposed[neighbour].append(path)

    moved = {neighbour: paths[0] for neighbour, paths in proposed.items() if len(paths) == 1}
    if moved.keys() & set(moved.values()):
        return objects  # Do not reorder ambiguous chains of standalone contributions.
    result = []
    moved_paths = set(moved.values())
    for path in objects:
        if path in moved:
            result.append(moved[path])
        if path not in moved_paths:
            result.append(path)
    return result

# The level height, Keyboard and Logic start eight bytes apart in both games
# (YR 87F768/70/78 and RA2 832460/68/70). The latter excludes 16 alignment.
KEYBOARD = "?Keyboard@@3PAUKeyboardClass@@A"
KEYBOARD_SPAN = ("_keyboar.obj", "_rtti.obj", "_rules.obj", "_warhead.obj", "_weapon.obj")


def order_keyboard_block(raw, owner, entries):
    """Reorder only the verified shapes between Keyboard and WinFix."""
    from coffgen import set_alignment

    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".bss" and s.data]
    if len(sections) != 1:
        return raw
    section, = sections
    size = len(section.data)
    offsets = {normal_name(s.name): s.value for s in obj.symbols
               if s.section == section.number and s.name != ".bss"}
    bindings = {name: (va, width) for va, width, name in entries}
    if offsets.keys() != bindings.keys() or len(entries) != len(bindings):
        return raw
    if owner == "_keyboar.obj":
        if (offsets == {KEYBOARD: 0} and bindings == {KEYBOARD: (0x0087F770, 4)}
                and size == 4 and section.flags == 0xC0300080 and not section.relocs
                and not struct.unpack_from("<I", raw, 40 + 40 * (section.number - 1))[0]):
            return set_alignment(raw, section.number, 8)
        return raw
    if section.flags != 0xC0400080:
        return raw
    if owner == "_warhead.obj" and size == 136 and len(entries) == 14:
        return reorder(raw, bindings, (0x00887480, 0x00887504, size))
    return raw


def verify_dialog_span(objects, out):
    """The four ordered dialog blocks rely on the intervening alignments."""
    owners = ("nullmgr.obj", "object.obj", "objtype.obj", "obscure.obj", "options.obj",
              "overlay.obj", "overtype.obj", "ovrlight.obj", "ownrdraw.obj")
    span = [p for p in objects if p.name in owners]
    if (tuple(p.name for p in span) != owners
            or objects.index(span[-1]) - objects.index(span[0]) != len(owners) - 1):
        raise ValueError("incomplete retail dialog storage group")
    for path, size in zip(span, (None, 132, None, 0, 128, 212, 140, None, None)):
        if (size is None or path.name == "options.obj") and not path.is_relative_to(out / "retail-bss"):
            raise ValueError(f"unstaged dialog block in {path.name}")
        if size is None:
            continue
        raw = path.read_bytes()
        blocks = [(len(s.data), section_alignment(raw, s.number)) for s in CoffObject(raw).sections
                  if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
        if blocks != ([(size, 8)] if size else []):
            raise ValueError(f"unexpected dialog storage in {path.name}")


def stage_keyboard_span(objects, out, by_owner):
    """The keyboard alignment and shorter geometry tail keep WinFix fixed together."""
    if ([f.name for f in objects if f.name in KEYBOARD_SPAN] != list(KEYBOARD_SPAN)
            or (0x0087F768, 4, "_LEVEL_LEPTON_H") not in by_owner.get("_isotile.obj", ())
            or (0x0087F778, 24, "?Logic@@3VLogicClass@@A") not in by_owner.get("_logic.obj", ())):
        return objects
    pending = {}
    for path in objects:
        if path.name in ("_keyboar.obj", "_warhead.obj"):
            raw = path.read_bytes()
            updated = order_keyboard_block(raw, path.name, by_owner.get(path.name, ()))
            if updated == raw:
                return objects
            pending[path] = updated
    directory = out / "retail-keyboard"
    directory.mkdir(parents=True, exist_ok=True)
    for path, raw in pending.items():
        (directory / path.name).write_bytes(raw)
    return [directory / path.name if path in pending else path for path in objects]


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
    separate = Counter((normal_name(s.name), s.value) for s in obj.symbols
                       if s.section == 0 and s.storage == STORAGE_EXTERNAL and s.type == 0 and s.value > 0)
    # WebBrowser supplies the folded ATL module pointer in a different
    # section from its own geometry constants.
    folded = [s for s in obj.sections if s.name == ".bss" and s.data and s.flags & SCN_LNK_COMDAT]
    independent = independent_bss(raw, obj, folded)
    # AbstractType's two-byte empty literal occupies a four-byte CD slot.
    if (extent == (0x008876C8, 0x00887734, 112) and independent.get(WIDE_EMPTY) == 2
            and (0x00887734, 4, WIDE_EMPTY) in entries):
        independent[WIDE_EMPTY] = 4
    separate.update(independent.items())
    if any(separate[name, size] != 1 for size, name in outside):
        return []
    return inside


def paired_extents(objects, staged, directory):
    """Tab grows by eight bytes and Tactical shrinks by eight at their shared boundary."""
    pair = {"tab.obj", "tactical.obj"}
    indices = [i for i, path in enumerate(objects) if path.name in pair]
    changed = [i for i in indices if staged[i] != objects[i] and staged[i].is_relative_to(directory)]
    if len(indices) == len(changed) == 2 and {objects[i].name for i in changed} == pair:
        return staged
    # An unrecognized input on either side must leave subsequent objects in place.
    for i in changed:
        staged[i] = objects[i]
    return staged


def order_surface_storage(objects, rows, initialized_rows, retail):
    """Place the data-only Surface contribution after the verified Script block."""
    surface = [path for path in objects if path.name == "_surface.obj"]
    script = [path for path in objects if path.name == "_script.obj"]
    source = [path for path in objects if path.name == "_source.obj"]
    if len(surface) != 1 or len(script) != 1 or len(source) != 1:
        return objects
    surface, = surface
    script, = script
    source, = source

    raw = surface.read_bytes()
    obj = CoffObject(raw)
    live = [sec for sec in obj.sections
            if sec.data and not sec.name.startswith((".debug$", ".drectve"))]
    if sorted(sec.name for sec in live) != [".bss", ".data"]:
        return objects
    bss, data = sorted(live, key=lambda sec: sec.name)
    if (not bss.flags & UNINITIALIZED_DATA or data.flags & UNINITIALIZED_DATA
            or any(sec.is_code or sec.relocs or sec.flags & SCN_LNK_COMDAT for sec in live)):
        return objects

    start, end = 0x008872FC, 0x00887328
    definitions = {(normal_name(sym.name), sym.value) for sym in obj.symbols
                   if sym.section == bss.number and sym.name != ".bss"}
    expected = {(name, va - start) for va, width, name, owner in rows
                if owner == surface.name and width == 4}
    if (len(bss.data) != end - start or start % section_alignment(raw, bss.number)
            or expected != definitions or {value for _, value in expected} != set(range(0, end - start, 4))
            or any(va < end and va + width > start and owner != surface.name
                   for va, width, _, owner in rows)):
        return objects

    flag = "?HicolorFlag@@3_NA"
    initialized = [(sym.name, sym.value) for sym in obj.symbols
                   if sym.section == data.number and sym.name != ".data"]
    if (initialized != [(flag, 0)] or (0x008175B0, len(data.data), flag, surface.name) not in initialized_rows
            or len(data.data) != 1 or data.data != retail.fill(0x008175B0, 1)):
        return objects

    previous = CoffObject(script.read_bytes())
    blocks = [sec for sec in previous.sections if sec.name == ".bss" and sec.data]
    if len(blocks) != 1:
        return objects
    block, = blocks
    tail = [(sym.value, sym.section) for sym in previous.symbols if sym.name == "_LEVEL_LEPTON_H"]
    if (len(block.data) != 132 or tail != [(128, block.number)]
            or (start - 4, 4, "_LEVEL_LEPTON_H", script.name) not in rows):
        return objects

    # The reinforcement names precede HicolorFlag in initialized storage.
    # Their object has no BSS between the Script and Surface contributions.
    if any(sec.data and (sec.is_code or sec.flags & UNINITIALIZED_DATA)
           for sec in CoffObject(source.read_bytes()).sections):
        return objects
    ordered = [path for path in objects if path != surface]
    after_script = ordered.index(script) + 1
    if after_script == len(ordered) or ordered[after_script] != source:
        return objects
    ordered.insert(after_script + 1, surface)
    return ordered


def stage(objects, objdir, out, placement):
    if not placement or not paths.RETAIL.is_file() or not paths.TOTALS.is_file():
        return objects
    extents = {}
    for filename in ("native_bss_extents.csv", "native_bss_unnamed.csv"):
        with (paths.ROOT / "data" / filename).open(newline="") as file:
            for row in csv.DictReader(file):
                range_text = row.get("unnamed_spans") or ""
                reserved = tuple(tuple(int(va, 16) for va in interval.split(":"))
                                 for interval in range_text.split("|") if interval)
                extent = (int(row["retail_begin"], 16), int(row["retail_end"], 16), int(row["compiled_size"]))
                extents[row["object"]] = extent, reserved
    rows = [(va, size, normal_name(name), owner) for _, va, size, name, kind, owner
            in placement["symbols"] if kind == "bss"]
    by_owner = defaultdict(list)
    for address, size, name, owner in rows:
        by_owner[owner].append((address, size, name))
    retail = Retail(paths.RETAIL)
    object_names = Counter(obj.name for obj in objects)
    complete = complete_layout(object_names, by_owner)
    return stage_blocks(objects, objdir, out, placement, extents, rows, by_owner, retail, object_names,
                        complete=complete)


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
    "ownrdraw.obj": ((0xAC1BA0, 64, "_?string1@?1??SysTabHandler@OwnerDraw@@YGJPAUHWND__@@IIJ@Z@4PADA"),),
    "txtlabel2.obj": ((0xB0F9EC, 4, "?SideButtonShape@OwnerDraw@@3PAVSHPStruct@@A"),
                      (0xB0FACC, 4, "?CloseButtonShape@OwnerDraw@@3PAVSHPStruct@@A"),
                      (0xB0FC58, 4, "?DAT_00B0FC58@@3PAV?$TRect@H@@A")),
    "wonline.obj": ((0xB77E18, 4, "?DAT_00B77E18@@3HA"),),
}


def complete_layout(count, by_owner):
    """Require a unique owner and width for each relocated definition."""
    if any(count.get(name) != 1 for name in COMPANIONS):
        return False
    anchors = {va for entries in OWNER_ANCHORS.values() for va, _, _ in entries}
    actual = [(owner, row) for owner, entries in by_owner.items() for row in entries if row[0] in anchors]
    expected = [(owner, row) for owner, entries in OWNER_ANCHORS.items() for row in entries]
    return sorted(actual) == sorted(expected)


FULL_BLOCKS = {
    "wsproto.obj": (0xB78020, 0xB780A4, 136),
    "mouse.obj": (0xABF248, 0xABF2DE, 161),
    "dropship.obj": (0x8A0868, 0x8A0924, 192),
    "dsurface.obj": (0x8A0928, 0x8A0E14, 1263),
    "emember.obj": (0x8A3788, 0x8A3814, 144),
    "gscreen.obj": (0xA8EED8, 0xA8EF58, 132),
    "init.obj": (0xA8F2E0, 0xA8F7D9, 1269),
    "ion.obj": (0xA9F9A8, 0xA9FAD2, 312),
    "nullmgr.obj": (0xAC1270, 0xAC1348, 216),
    "objtype.obj": (0xAC13D0, 0xAC148C, 188),
    "sidebar.obj": (0xB078B0, 0xB0B51A, 15508),
    "techno.obj": (0xB0EA30, 0xB0EB40, 272),
    "txtlabel2.obj": (0xB0F9D8, 0xB0FD70, 924),
    "unittype.obj": (0xB1D0C0, 0xB1D14C, 144),
}


def complete_block(raw, entries, owner):
    """Use placement widths except for typed objects followed by alignment."""
    if owner == "techno.obj":
        # Its separate IndexClass static belongs to COMMON, outside this block.
        entries = block_entries(raw, entries, FULL_BLOCKS[owner])
    bindings = {}
    for va, width, name in entries:
        if owner == "init.obj":
            if va == 0xA8F2F8:
                width = 4
            if name in (WIDE_EMPTY, "?_pModule@ATL@@3PAVCComModule@1@A"):
                continue
        if name.endswith("@@3_NA") or va in (0xA8F7D8, 0xA8F7AD, 0xB07BB1, 0xB0B519):
            width = 1
        bindings[name] = va, width
    gaps = {
        "nullmgr.obj": ((0xAC12E8, 0xAC12F0),),
        "txtlabel2.obj": ((0xB0FB18, 0xB0FB19),),
        "init.obj": ((0xA8F5B0, 0xA8F5B4), (0xA8F650, 0xA8F654)),
    }
    result = reorder(raw, bindings, FULL_BLOCKS[owner], gaps.get(owner, ()))
    if result == raw:
        raise ValueError("unrecognized BSS block in %s (%d)" % (owner, len(bindings)))
    return result


def stage_blocks(objects, objdir, out, placement, extents, rows, by_owner, retail, object_names, *, complete=False):
    data_start, virtual_size, _, raw_size = retail.by_name[".data"]
    qualified_names = Counter(obj.parent.name + "/" + obj.name for obj in objects)

    if not complete:
        extents = {k: v for k, v in extents.items() if k != "ownrdraw.obj"}
    objects = order_depth_storage(objects, out, placement, retail)
    starts = sorted(va for va, size, _, _ in rows if size > 0)
    staged = []
    for path in objects:
        entries = by_owner[path.name]
        owner = path.parent.name + "/" + path.name
        specific = owner in extents and qualified_names[owner] == 1
        if complete and len(entries) < 2 and (path.name in FULL_BLOCKS or
                                               path.name in ("globals.obj", "gdlgsupp.obj", "wonline.obj")):
            raise ValueError(f"incomplete BSS layout in {path.name}")
        if len(entries) < 2 or (object_names[path.name] != 1 and not specific):
            staged.append(path)
            continue
        original = path.read_bytes()
        if complete and path.name == "wonline.obj":
            ordered = native_wol_bss.order(original, entries)
            if ordered == original:
                raise ValueError("incomplete WOL storage or detached records")
            target = out / "retail-wol-bss" / path.name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(ordered)
            staged.append(target)
            continue
        if complete and path.name == "gdlgsupp.obj":
            span, gaps = (0x8B3F28, 0x8B40C8, 416), ((0x8B4000, 0x8B4020),)
            binding = {n:(v, w) for v, w, n in entries}
            raw = reorder(original, binding, span, gaps, dialog_image=retail.fill)
            if raw == original:
                raise ValueError("incomplete startup layout in gdlgsupp")
            path = out / "retail-bss" / path.name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(raw)
            staged.append(path)
            continue
        if complete and path.name in FULL_BLOCKS:
            original = complete_block(original, entries, path.name)
            target = out / "retail-bss" / path.name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(original)
            staged.append(target)
            continue
        reordered = original
        extent, reserved = extents.get(owner if specific else path.name, (None, ()))
        if path.name == "dropship.obj":
            extent = FULL_BLOCKS[path.name]
        keep_size = False
        if extent is None and (complete or path.name != "abstract.obj"):
            layout = geometry_extent(entries, starts)
            if layout:
                extent, keep_size = layout
        if complete and path.name == "abstract.obj" and extent != (0x887648, 0x8876C4, 128):
            raise ValueError("unrecognized Abstract geometry block")
        # Placement widths include trailing alignment. The two local static
        # guards and the boolean flags in these blocks each occupy one byte.
        if extent and path.name in ("logic.obj", "mainloop.obj", "scenario.obj"):
            entries = [(va, 1 if name.endswith(("@@3_NA", "@@2_NA", "@4EA")) else width, name)
                       for va, width, name in entries]
        entries = block_entries(original, entries, extent)
        raw_end = data_start + raw_size
        if len(entries) >= 2:
            bindings = {name: (address, size) for address, size, name in entries}
            begin = block_start(bindings, reserved)
            end = extent[1] if reserved else max(address + size for address, size, _ in entries)
            overlap = any(va < end and va + size > begin and owner != path.name
                          for va, size, _, owner in rows)
            in_tail = False
            # The CD's file-backed alignment tail includes early zero-filled
            # globals. Require an audited extent and no initialized owner.
            if extent and extent[:2] == (begin, end) and data_start <= begin < min(end, raw_end):
                tail_end = min(end, raw_end)
                in_tail = (not any(retail.fill(begin, tail_end - begin))
                           and not any(kind != "bss" and va < tail_end and va + width > begin
                                       for _, va, width, _, kind, _ in placement["symbols"]))
            if (len(bindings) == len(entries) and not overlap and (raw_end <= begin or in_tail)
                    and begin < end <= data_start + virtual_size):
                if reserved and any(start < va + width and va < end
                                    for start, end in reserved
                                    for _, va, width, _, _, _ in placement["symbols"]):
                    staged.append(path)
                    continue
                if extent is None and path.name in IN_PLACE:
                    reordered = reorder(original, bindings, IN_PLACE[path.name], keep_size=True)
                else:
                    reordered = reorder(original, bindings, extent, reserved, keep_size=complete and keep_size)
        if complete and path.name == "abstract.obj" and reordered == original:
            raise ValueError("incomplete Abstract BSS layout")
        if (complete and path.name == "globals.obj" and reordered == original and extent is None
                and raw_end <= 0x008B40C8 and 0x00A8EDE0 <= data_start + virtual_size):
            reordered = order_globals_storage(original, entries)
            if reordered == original:
                raise ValueError("incomplete Globals storage")
        if reordered != original:
            name = path.relative_to(objdir) if path.is_relative_to(objdir) else path.name
            target = out / "retail-bss" / name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(reordered)
            path = target
        staged.append(path)
    staged = paired_extents(objects, staged, out / "retail-bss")
    initialized = [(va, size, name, owner) for section, va, size, name, kind, owner in placement["symbols"]
                   if section == ".data" and kind == "global"]
    staged = order_surface_storage(order_data_only(staged, rows), rows, initialized, retail)
    # The keyboard and dialog spans require the complete set of neighbours.
    if complete:
        verify_dialog_span(staged, out)
        return stage_keyboard_span(staged, out, by_owner)
    return staged


def dialog_widths(raw, entries, retail):
    """Check that the two nine-entry dialog tables only overlap startup geometry."""
    from place_reconstructed import Object
    obj = Object(raw)
    block, = [s for s in obj.coff.sections if s.name == ".bss" and s.data and not s.flags & SCN_LNK_COMDAT]
    spans = {"?DAT_008B3F30@@3PAUGDNameEntry@@A": (0x8B3F30, 96, 108),
             "?DAT_008B3FC0@@3PAUGDLetterEntry@@A": (0x8B3FC0, 64, 64),
             "?DAT_008B4038@@3PAUGDColorEntry@@A": (0x8B4038, 96, 108)}
    start, size = 0x4E3110, 416
    if len(block.data) != size or any(entries.get(n) != (v, w) for n, (v, w, _) in spans.items()):
        raise ValueError("unexpected gdlgsupp buffer inventory")
    by_id = {s.index: s for s in obj.coff.symbols}
    geometry = {i: normal_name(t.name) for i, t in by_id.items()
                if t.section == block.number and t.name != ".bss" and normal_name(t.name) not in spans}
    aliases = {n: (v, w) for n, (v, w) in entries.items()
               if any(a < v < a + width for a, _, width in spans.values())}
    if (aliases != {"_RECT_NONE": (0x8B3F90, 16), "_RAD_45": (0x8B4098, 8),
                    "_PIXELS_PER_LEPTON": (0x8B40A0, 8)}
            or not aliases.keys() <= set(geometry.values()) or len(geometry) != 14
            or any(by_id[i].storage != CLASS_STATIC for i in geometry)):
        raise ValueError("unexpected gdlgsupp startup definitions")
    crt, = [sec for sec in obj.coff.sections if sec.name == ".CRT$XCU"]
    ctors = [by_id[r.symbol] for r in crt.relocs]
    if len(ctors) != 14 or any(not x.name.startswith("_$E") for x in ctors):
        raise ValueError("unexpected gdlgsupp constructor list")
    text, = {x.section for x in ctors}
    # The CD writes the ninth start label and Gray abbreviation over the
    # geometry after startup. Check both stores before permitting that reuse.
    # An ordinary relink keeps the full arrays and independent constants.
    verify_dialog_stores(obj.coff.sections[text - 1], by_id, retail, start)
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
            if sec.name != ".text" or sec.number != text or r.type != 6 or not 2 <= a <= 0x205:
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
    return {n: width for n, (_, _, width) in spans.items()}


def verify_dialog_stores(section, symbols, retail, start):
    stores = {
        0x4E4FA2: ("?DAT_008B3F30@@3PAUGDNameEntry@@A", b"\xC7\x05", 0x8B3F90),
        0x4E44AF: ("?DAT_008B4038@@3PAUGDColorEntry@@A", b"\xA3", 0x8B4098),
    }
    for r in section.relocs:
        va = start + r.offset
        if va not in stores:
            continue
        table, op, address = stores.pop(va)
        if (r.type != 6 or normal_name(symbols[r.symbol].name) != table
                or section.data[r.offset - len(op):r.offset + 4] != op + struct.pack("<I", 8 * 12)
                or retail(va - len(op), len(op) + 4) != op + struct.pack("<I", address)):
            raise ValueError("unverified ninth dialog entry")
    if stores:
        raise ValueError("missing ninth dialog entry")
