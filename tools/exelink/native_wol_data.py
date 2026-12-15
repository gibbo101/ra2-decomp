# SPDX-License-Identifier: MIT
"""Restore the closed WOL writable and read-only COMDAT runs."""

from collections import defaultdict
import struct
from uuid import UUID

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import CLASS_STATIC, COMDAT_ANY, REL_DIR32, read_symbols, section_alignment
from hybrid import Retail
from native_comdats import reorder
from native_rtti import descriptors
from rttimap import TYPE_INFO_VTABLE
import paths


# Lob_41_ precedes the closed run from Read_WOL_Settings through
# Refresh_Lobby_List. The other three prefixes follow in a separate run.
FIRST_PREFIX = range(0x0084A214, 0x0084A21C, 8)
FIRST_RUN = (0x0084A4C4, 0x0084A684)
WRITABLE = (0x0084A960, 0x0084D6A8)
PREFIXES = range(0x0084A21C, 0x0084A234, 8)
READONLY = (0x007F76B0, 0x007F7904)
COMDAT_LARGEST = 6
WEAK_EXTERNAL = 105
WEAK_SEARCH_LIBRARY = 2


# VC6 emits separate writable __uuidof COMDATs for IChatEvent, IDownloadEvent
# and INetUtilEvent. Their const IID definitions live in a different section.
EVENT_GUIDS = 0x0084A900
EVENT_IDS = (
    UUID("4dd3baf6-7579-11d1-b1c6-006097176556"),
    UUID("6869e99d-9fb4-11d1-9dc8-006097c54321"),
    UUID("b832b0ac-a7d3-11d1-97c3-00609706fa0c"),
)


def event_guid_group(obj, read_retail, earlier):
    names = ["__GUID_" + str(guid).replace("-", "_") for guid in EVENT_IDS]
    symbols = [s for s in obj.symbols if s.name in names and s.section > 0]
    if len(symbols) != len(names):
        return []
    by_name = {s.name: s for s in symbols}
    order = []
    for i, (name, guid) in enumerate(zip(names, EVENT_IDS)):
        symbol = by_name.get(name)
        if symbol is None or name in earlier or symbol.storage != STORAGE_EXTERNAL or symbol.value:
            return []
        section = obj.sections[symbol.section - 1]
        if (section.name != ".data" or section.flags != 0xC0401040 or section.relocs
                or section.data != guid.bytes_le or section.data != read_retail(EVENT_GUIDS + i * 16, 16)):
            return []
        order.append(section)
    numbers = sorted(s.number for s in order)
    for section in obj.sections[numbers[0] - 1:numbers[-1]]:
        if section.number not in numbers and not section.name.startswith(".debug$"):
            return []
    return order


def align(up_to, boundary):
    return (up_to + boundary - 1) & -boundary


def closed_span(raw, items, start, end, read_retail):
    """Check that the retail slots cover a complete aligned contribution."""
    cursor = start
    for address, section in items:
        if address != align(cursor, section_alignment(raw, section.number)):
            return False
        if read_retail(cursor, address - cursor) != bytes(address - cursor):
            return False
        cursor = address + len(section.data)
    return cursor <= end and read_retail(cursor, end - cursor) == bytes(end - cursor)


def signature(obj, section):
    return (section.data, section.flags,
            tuple((rel.offset, rel.type, obj.by_index[rel.symbol].name) for rel in section.relocs))


def closes_neutral(obj, raw, sections, start, next_alignment, earlier, section_name):
    numbers = {section.number for section in sections}
    if len(numbers) != len(sections) or not numbers:
        return False
    for section in obj.sections[min(numbers) - 1:max(numbers)]:
        if section.name != section_name or not section.data or section.number in numbers:
            continue
        label = [s for s in obj.symbols if s.section == section.number and s.storage == STORAGE_EXTERNAL]
        if len(label) != 1 or earlier.get(label[0].name) != (label[0].value, signature(obj, section)):
            return False

    def extent(order):
        position = start
        for section in order:
            position = align(position, section_alignment(raw, section.number)) + len(section.data)
        return align(position, next_alignment)

    return extent(sections) == extent(sorted(sections, key=lambda s: s.number))


WRITABLE_STRING = 0xC0301040  # Four-byte-aligned writable COMDAT.
ASSOCIATIVE = 5


def writable_literals(raw, obj):
    """Collect independent, writable string COMDATs with no section references."""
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
        definition, symbol = sorted(sections[sec.number], key=lambda r: r[4] == STORAGE_EXTERNAL)
        def_idx, def_name, def_value, _, storage, aux = definition
        sym_idx, name, value, _, cls, sym_aux = symbol
        def_aux = table + 18 * (def_idx + 1)
        header = 20 + 40 * (sec.number - 1)
        if ((def_name, def_value, storage, aux) != (".data", 0, CLASS_STATIC, 1)
                or cls != STORAGE_EXTERNAL or value or sym_aux or not name.startswith("??_C@")
                or raw[def_aux + 14] != COMDAT_ANY or def_idx in refs
                or struct.unpack_from("<H", raw, header + 34)[0]
                or obj.by_index[sym_idx].type):
            continue
        found[name] = sec
    return found


def writable_group(raw, obj, records, read_retail, earlier,
                   prefixes=PREFIXES, span=WRITABLE, count=429, next_alignment=8):
    available = writable_literals(raw, obj)
    available.update(descriptors(raw, obj))
    expected = sorted((va, size, name, kind) for lane, va, size, name, kind, owner in records
                      if lane == ".data" and owner == "wonline.obj"
                      and (span[0] <= va < span[1] or va in prefixes))
    type_info = {va for _, va, _, name, _, _ in records if name == TYPE_INFO_VTABLE}
    prefix, body = [], []
    for address, size, name, kind in expected:
        section = available.get(name)
        if section is None or name in earlier or len(section.data) != size or kind not in ("rtti", "string"):
            return []
        skip = 4 if kind == "rtti" else 0
        if skip and type_info != {int.from_bytes(read_retail(address, skip), "little")}:
            return []
        if section.data[skip:] != read_retail(address + skip, size - skip):
            return []
        (prefix if address in prefixes else body).append((address, section))
    if (len(expected) != count or [address for address, _ in prefix] != list(prefixes)
            or (prefixes and not closed_span(raw, prefix, prefixes.start, prefixes.stop, read_retail))
            or not closed_span(raw, body, *span, read_retail)):
        return []
    order = [section for _, section in prefix + body]
    return order if closes_neutral(obj, raw, order, span[0], next_alignment, earlier, ".data") else []


def readonly_group(raw, obj, records, starts, read_retail, earlier):
    positions = defaultdict(set)
    for _, address, _, name, _, _ in records:
        positions[name].add(address)
    for row in starts:
        positions[row["symbol"]].add(row["address"])
    table, = struct.unpack_from("<I", raw, 8)
    comdats, aliases = set(), {}
    for index, name, value, section, storage, auxiliary in read_symbols(raw):
        if section > 0 and name == ".rdata" and value == 0 and storage == CLASS_STATIC and auxiliary == 1:
            if raw[table + 18 * index + 32] in (COMDAT_ANY, COMDAT_LARGEST):
                comdats.add(section)
        if section == 0 and storage == WEAK_EXTERNAL and auxiliary == 1 and name.startswith("??_E"):
            target, search = struct.unpack_from("<II", raw, table + 18 * (index + 1))
            if (search == WEAK_SEARCH_LIBRARY and target in obj.by_index
                    and obj.by_index[target].name == "??_G" + name[4:]):
                aliases[name] = obj.by_index[target].name

    pieces = {}
    for symbol in obj.symbols:
        if symbol.section not in comdats or symbol.storage != STORAGE_EXTERNAL or symbol.name in earlier:
            continue
        if not symbol.name.startswith(("??_7", "__real@")) or len(positions[symbol.name]) != 1:
            continue
        address = next(iter(positions[symbol.name])) - symbol.value
        if READONLY[0] <= address < READONLY[1]:
            if address in pieces:
                return []
            pieces[address] = obj.sections[symbol.section - 1]
    if len(pieces) != 9:
        return []

    ordered = sorted(pieces.items())
    for address, section in ordered:
        expected = read_retail(address, len(section.data))
        body = bytearray(section.data)
        for rel in section.relocs:
            if rel.type != REL_DIR32 or rel.offset + 4 > len(body):
                return []
            name = obj.by_index[rel.symbol].name
            value, = struct.unpack_from("<I", expected, rel.offset)
            addend, = struct.unpack_from("<I", body, rel.offset)
            if value - addend not in positions[aliases.get(name, name)]:
                return []
            struct.pack_into("<I", body, rel.offset, value)
        if body != expected:
            return []
    if not closed_span(raw, ordered, *READONLY, read_retail):
        return []
    order = [section for _, section in ordered]
    return order if closes_neutral(obj, raw, order, READONLY[0], 8, earlier, ".rdata") else []


# Retail reverses the runs left after the network ports (selections/timer, PlayerDialogValues,
# buddy globals). The unowned words at 0x0084A1DC and 0x0084A244 stay outside them.
DIALOG_SETTINGS = ("?DAT_0084A23C@@3HA", "?DAT_0084A240@@3HA", "?DAT_0084A248@@3HA")
BUDDY_GLOBALS = (
    "?g_ShowMOTD@@3DA", "?DAT_0084A1BC@@3HA", "?g_ListIconHeight@@3HA",
    "?g_BuddyColumns@@3HA", "?DAT_0084A1C8@@3HA", "?DAT_0084A1CC@@3HA",
    "?DAT_0084A1D0@@3HA", "?DAT_0084A1D4@@3HA", "?DAT_0084A1D8@@3HA",
)


def order_dialog_data(raw, read_retail):
    """Place the complete player table between the buddy globals and dialog settings."""
    obj = CoffObject(raw)
    blocks = [s for s in obj.sections if s.name == ".data" and s.flags == 0xC0300040 and s.data]
    if len(blocks) != 1:
        return raw
    block, = blocks
    if (len(block.data) != 520 or block.relocs
            or block.data[8:16] != read_retail(0x0084A23C, 8)
            or block.data[16:20] != read_retail(0x0084A248, 4)
            or block.data[20:68] != read_retail(0x0084A1E0, 48)
            or block.data[68:104] != read_retail(0x0084A1B8, 36)):
        return raw
    labels = [s for s in obj.symbols if s.section == block.number]
    definitions = [s for s in labels if s.name == ".data" and s.storage == CLASS_STATIC]
    if len(definitions) != 1 or any(r.symbol == definitions[0].index for s in obj.sections for r in s.relocs):
        return raw
    positions = {"_PlayerDialogValues": (20, CLASS_STATIC)}
    positions.update({name: (8 + 4 * i, STORAGE_EXTERNAL) for i, name in enumerate(DIALOG_SETTINGS)})
    positions.update({name: (68 + 4 * i, STORAGE_EXTERNAL) for i, name in enumerate(BUDDY_GLOBALS)})
    moved = [s for s in labels if 8 <= s.value < 104]
    if len(moved) != len(positions) or {s.name: (s.value, s.storage) for s in moved} != positions:
        return raw
    table, = struct.unpack_from("<I", raw, 8)
    pointer, = struct.unpack_from("<I", raw, 20 + 40 * (block.number - 1) + 20)
    result = bytearray(raw)
    result[pointer + 8:pointer + 104] = block.data[68:104] + block.data[20:68] + block.data[8:20]
    for symbol in moved:
        offset = table + 18 * symbol.index
        if symbol.type or raw[offset + 17]:
            return raw
        if symbol.name == "_PlayerDialogValues":
            value = 44
        elif symbol.name in DIALOG_SETTINGS:
            value = symbol.value + 84
        else:
            value = symbol.value - 60
        struct.pack_into("<I", result, offset + 8, value)
    return bytes(result)


def stage(objects, out, placement, starts):
    if not placement or not paths.RETAIL.is_file():
        return objects
    candidates = [path for path in objects if path.name == "wonline.obj"]
    if len(candidates) != 1:
        return objects
    path, = candidates
    raw = path.read_bytes()
    obj = CoffObject(raw)
    records = placement["symbols"]
    names = {s.name for s in obj.symbols if s.section > 0 and s.storage == STORAGE_EXTERNAL
             and obj.sections[s.section - 1].name in (".data", ".rdata")}
    earlier = {}
    for previous in objects[:objects.index(path)]:
        payload = previous.read_bytes()
        matches = [row for row in read_symbols(payload)
                   if row[3] > 0 and row[4] == STORAGE_EXTERNAL and row[1] in names]
        if not matches:
            continue
        old = CoffObject(payload)
        for index, *_ in matches:
            symbol = old.by_index[index]
            section = old.sections[symbol.section - 1]
            proof = (symbol.value, signature(old, section))
            if earlier.setdefault(symbol.name, proof) != proof:
                earlier[symbol.name] = None
    read = Retail(paths.RETAIL).fill
    # Explicit lobby arrays already precede the ordinary WOL data.
    arrays = any(s.name.startswith("?LobbyPrefix41@@") and s.section > 0 for s in obj.symbols)
    if arrays:
        writable = writable_group(raw, obj, records, read, earlier, range(0), WRITABLE, 426)
    else:
        writable = writable_group(raw, obj, records, read, earlier)
    readonly = readonly_group(raw, obj, records, starts, read, earlier)
    if not writable or not readonly:
        return objects
    if arrays:
        first = writable_group(raw, obj, records, read, earlier, range(0), FIRST_RUN, 26, 4)
    else:
        first = writable_group(raw, obj, records, read, earlier, FIRST_PREFIX, FIRST_RUN, 27, 4)
    guids = event_guid_group(obj, read, earlier)
    groups = [[section.number for section in order] for order in (writable, readonly, first, guids) if order]
    ordered = raw if arrays else order_dialog_data(raw, read)
    if ordered == raw and all(group == sorted(group) for group in groups):
        return objects
    staged = out / "retail-wol-data" / path.name
    staged.parent.mkdir(parents=True, exist_ok=True)
    staged.write_bytes(reorder(ordered, CoffObject(ordered), groups))
    return [staged if other == path else other for other in objects]
