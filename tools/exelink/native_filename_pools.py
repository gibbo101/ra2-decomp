# SPDX-License-Identifier: MIT
"""Retain OwnerDraw's copies of two verified writable filename pools."""

from collections import defaultdict
import struct

import paths
from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, COMDAT_ANY, REL_DIR32, SCN_LNK_COMDAT, read_symbols
from hybrid import Retail
from native_comdats import reorder


# Donor, first OwnerDraw symbol, start, end (including final alignment), count.
POOLS = (
    ("mpscore.obj", "??_C@_0BC@CAIM@mpyscrnlbar10?4pcx?$AA@", 0x00835A38, 0x00835C90, 30),
    ("gdlgsupp.obj", "??_C@_08PJPP@yrii?4pcx?$AA@", 0x00836328, 0x008363AC, 11),
)
WRITABLE_STRING = 0xC0301040  # Four-byte-aligned writable COMDAT.
ASSOCIATIVE = 5


def literals(raw):
    obj = CoffObject(raw)
    table, = struct.unpack_from("<I", raw, 8)
    sections = defaultdict(list)
    dependents = set()
    for record in read_symbols(raw):
        index, name, value, number, storage, auxiliary = record
        if number <= 0:
            continue
        sections[number].append(record)
        if (value == 0 and storage == CLASS_STATIC and auxiliary == 1
                and name == obj.sections[number - 1].name):
            aux_at = table + 18 * (index + 1)
            if raw[aux_at + 14] == ASSOCIATIVE:
                dependents.add(struct.unpack_from("<h", raw, aux_at + 12)[0])

    refs = {r.symbol for sec in obj.sections for r in sec.relocs}
    found = {}
    for sec in obj.sections:
        if (sec.name != ".data" or sec.flags != WRITABLE_STRING or not sec.data
                or sec.relocs or sec.number in dependents or len(sections[sec.number]) != 2):
            continue
        definition, symbol = sorted(sections[sec.number], key=lambda r: r[4] == CLASS_EXTERNAL)
        def_idx, def_name, def_value, _, storage, aux = definition
        sym_idx, name, value, _, cls, sym_aux = symbol
        def_aux = table + 18 * (def_idx + 1)
        header = 20 + 40 * (sec.number - 1)
        if ((def_name, def_value, storage, aux) != (".data", 0, CLASS_STATIC, 1)
                or cls != CLASS_EXTERNAL or value or sym_aux or not name.startswith("??_C@")
                or raw[def_aux + 14] != COMDAT_ANY or def_idx in refs
                or struct.unpack_from("<H", raw, header + 34)[0]
                or obj.by_index[sym_idx].type):
            continue
        found[sec.number] = (name, sym_idx, def_aux, sec.data)
    return found


def match_pool(available, first, begin, end, count, read_retail):
    starts = [number for number, (name, *_) in available.items() if name == first]
    if len(starts) != 1:
        return []
    start, = starts
    run = [available.get(i) for i in range(start, start + count)]
    if any(row is None for row in run):
        return []
    payload = b"".join(data + bytes(-len(data) % 4) for _, _, _, data in run)
    if len(payload) != end - begin or payload != read_retail(begin, end - begin):
        return []
    return [(name, data) for name, _, _, data in run]


def retire_copies(raw, wanted):
    matches = defaultdict(list)
    for number, (name, index, aux, data) in literals(raw).items():
        matches[name].append((number, index, aux, data))
    copies = []
    for name, expected in wanted:
        found = matches[name]
        if len(found) != 1 or found[0][3] != expected:
            return None
        copies.append(found[0])
    if len({row[0] for row in copies}) != len(copies):
        return None

    table, = struct.unpack_from("<I", raw, 8)
    result = bytearray(raw)
    for number, index, aux, _ in copies:
        header = 20 + 40 * (number - 1)
        struct.pack_into("<I", result, header + 16, 0)
        struct.pack_into("<I", result, header + 36, WRITABLE_STRING & ~SCN_LNK_COMDAT)
        struct.pack_into("<I", result, aux, 0)
        result[aux + 14] = 0
        struct.pack_into("<Ih", result, table + 18 * index + 8, 0, 0)
    return bytes(result)


def order_game_dialog(raw, read):
    """Keep the country and ping pointer block after the game dialog strings."""
    obj = CoffObject(raw)
    data = [s for s in obj.sections if s.name == ".data" and s.data]
    if len(data) != 1 + 15 + 51:
        return raw
    pointers, filenames, labels = data[0], data[1:16], data[16:]
    if (pointers.flags != 0xC0300040 or pointers.data != bytes(60)
            or len(pointers.relocs) != 15):
        return raw

    # VC6 emits the filename literals in reverse pointer order. Check them
    # before retiring the copies also emitted by OwnerDraw.
    strings = literals(raw)
    for i, (reloc, literal) in enumerate(zip(pointers.relocs, reversed(filenames))):
        if (literal.number not in strings or reloc.offset != 4 * i
                or reloc.type != REL_DIR32 or reloc.symbol != strings[literal.number][1]):
            return raw
        address, = struct.unpack("<I", read(0x00844AE8 + reloc.offset, 4))
        if not 0x00835C90 <= address < 0x008363B8 or read(address, len(literal.data)) != literal.data:
            return raw

    # STT:PlayerSideYuriCountry through GUI:NoneAsSymbols, including alignment.
    if any(s.number not in strings for s in labels):
        return raw
    block = b"".join(s.data + bytes(-len(s.data) % 4) for s in labels)
    if len(block) != 0x00822C0C - 0x008228AC or block != read(0x008228AC, len(block)):
        return raw
    return reorder(raw, obj, [[s.number for s in data[1:]] + [pointers.number]])


def order_dialog_literals(raw, read, *, expanded=False):
    """Group the OwnerDraw dialog diagnostics ahead of the filename pools."""
    # The first four strings form a single 64-byte CD sequence. The movie
    # diagnostic immediately precedes the first control filename.
    addresses = (0x008357A0, 0x008357B0, 0x008357BC, 0x008357D8, 0x00835804, 0x00835958, 0x00835968)
    payloads = (b"ComboDropWin\0", b"Scrollbar\0", b"Dropd=%p  Master=%p  Dlg=%p\0",
                "...\0".encode("utf-16le"), b"msctls_hotkey32\0", b"Looping movie\n\0", b"c%ce_i.pcx\0")
    if expanded:
        addresses += (0x008357E0,)
        payloads += (b"ComboBox dropdown windata = NULL\n\0",)
    found = defaultdict(list)
    for number, (_, _, _, payload) in literals(raw).items():
        if payload in payloads:
            found[bytes(payload)].append(number)
    for address, payload in zip(addresses, payloads):
        aligned = payload + bytes(-len(payload) % 4)
        if len(found[payload]) != 1 or read(address, len(aligned)) != aligned:
            return raw

    combo, scroll, drop, dots, hotkey, movie, control, *extra = (found[s][0] for s in payloads)
    if not (combo + 1 == hotkey < control < dots < scroll < drop < movie):
        return raw
    if extra and not drop < extra[0] < movie:
        return raw
    diagnostics = (scroll, drop, dots, *extra)
    # Preserve all intervening .data contributions, including type descriptors.
    obj = CoffObject(raw)
    order = []
    for section in obj.sections:
        number = section.number
        if section.name != ".data" or not hotkey <= number <= movie:
            continue
        if number == hotkey:
            order.extend(diagnostics)
        if number == control:
            order.append(movie)
        if number != movie and number not in diagnostics:
            order.append(number)
    return reorder(raw, obj, [order])


def expanded_dialog(raw, read):
    """Restore the complete filename header and its accompanying dialog strings together."""
    from native_rules_data import replace_section
    from place_reconstructed import Object

    obj = Object(raw)
    data = [s for s in obj.coff.sections if s.name == ".data" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(data) != 1:
        return raw
    section, = data
    # In the expanded source the nine file pointers precede the focus flag,
    # min_update_rect and the previous button state. VC6 aligns the POINT
    # to eight bytes. Both 32-bit coordinates are four-byte aligned on CD.
    if (len(section.data) != 57 or section.flags != 0xC0400040
            or section.data[4:40] != bytes(36) or section.data[44:48] != bytes(4)
            or section.data[:4] != read(0x00833650, 4)
            or section.data[40:44] + section.data[48:] != read(0x00833678, 13)):
        return raw
    symbols = [x for x in obj.coff.symbols if x.section == section.number and x.name != ".data"]
    slots = {x.value: x for x in symbols}
    if (len(symbols) != 9 or set(slots) != {0, 4, 8, 12, 24, 36, 40, 48, 56}
            or not slots[40].name.startswith("_?was_in_focus@")
            or not slots[48].name.startswith("_?min_update_rect@")
            or not slots[48].name.endswith("UtagPOINT@@A")
            or not slots[56].name.startswith("_?_prev_state@")):
        return raw
    definition = obj.section_definition(section)
    if any(r.symbol == definition.index for s in obj.coff.sections for r in s.relocs):
        return raw
    # Every target must already be a VC6 string contribution. Verify the
    # pointer order and walk the complete aligned filename run in reverse.
    strings = literals(raw)
    if len(section.relocs) != 9:
        return raw
    cursor = 0x00833688
    for offset, r in zip(range(36, 0, -4), reversed(section.relocs)):
        target = obj.coff.by_index[r.symbol]
        item = strings.get(target.section)
        if (r.type != REL_DIR32 or r.offset != offset or not item or item[1] != r.symbol
                or read(0x00833650 + offset, 4) != struct.pack("<I", cursor)):
            return raw
        padded = item[3] + bytes(-len(item[3]) % 4)
        if read(cursor, len(padded)) != padded:
            return raw
        cursor += len(padded)
    if cursor != 0x0083370C:
        return raw

    for offset in (48, 56):
        struct.pack_into("<I", obj.records[slots[offset].index], 8, offset - 4)
    replace_section(obj, section, section.data[:44] + section.data[48:], obj.relocations[section.number - 1])
    compact = obj.build()
    ordered = order_dialog_literals(compact, read, expanded=True)
    return ordered if ordered != compact else raw


def stage(objects, out):
    if not paths.RETAIL.is_file():
        return objects
    wanted = {"ownrdraw.obj", *(row[0] for row in POOLS)}
    found = {}
    for i, path in enumerate(objects):
        if path.name in wanted:
            if path.name in found:
                return objects
            found[path.name] = (i, path)
    if found.keys() != wanted:
        return objects
    owner_index, owner = found["ownrdraw.obj"]
    retail = Retail(paths.RETAIL)
    owner_raw = owner.read_bytes()
    available = literals(owner_raw)
    changes = {}
    for donor, *pool in POOLS:
        index, path = found[donor]
        if index >= owner_index:
            return objects
        run = match_pool(available, *pool, retail.fill)
        if not run:
            return objects
        raw = path.read_bytes()
        # Some source layouts already centralize both filename runs. Never
        # retire a partial pool or combine the two different layouts.
        names = {n for n, _ in run}
        if not any(x.name in names and x.section > 0 for x in CoffObject(raw).symbols):
            continue
        if donor == "gdlgsupp.obj":
            raw = order_game_dialog(raw, retail.fill)
        changed = retire_copies(raw, run)
        if changed is None:
            return objects
        changes[path] = changed

    if len(changes) == len(POOLS):
        ordered = order_dialog_literals(owner_raw, retail.fill)
    elif not changes:
        ordered = expanded_dialog(owner_raw, retail.fill)
        if ordered == owner_raw:
            return objects
    else:
        return objects
    if ordered != owner_raw:
        changes[owner] = ordered

    directory = out / "retail-filename-pools"
    directory.mkdir(parents=True, exist_ok=True)
    replacements = {}
    for path, data in changes.items():
        staged = directory / path.name
        staged.write_bytes(data)
        replacements[path] = staged
    return [replacements.get(path, path) for path in objects]
