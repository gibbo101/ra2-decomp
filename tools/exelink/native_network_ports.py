# SPDX-License-Identifier: MIT
"""Restore IPX mode string order and place the network ports before statistics data."""

import struct

import paths
from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, ObjectWriter, read_symbols, truncate_section
from hybrid import Retail
from native_comdats import reorder
from native_filename_pools import literals


DATA_FLAGS = 0xC0300040  # Ordinary writable data, aligned to four bytes.
PORTS = (
    ("wspudp.obj", "?UDPListenPort@UDPInterfaceClass@@2HA", 0),
    ("wonline.obj", "?DAT_00841F34@@3HA", 8),
    ("wonline.obj", "?DAT_00841F38@@3HA", 12),
    ("ipxconn.obj", "?DAT_00841F3C@@3HA", 0),
)
PORT_START = 0x00841F30
STATS_SIZE = 229
FIRST_STAT = "_?field_player_handle@?1??Send_Statistics_Packet@@YIX_N@Z@4PADA"


def extract(raw, size, definitions):
    """Make an audited scalar run undefined while preserving its relocation indices."""
    obj = CoffObject(raw)
    section_ids = {s.section for s in obj.symbols if s.name in definitions}
    if len(section_ids) != 1:
        return None
    number, = section_ids
    if not 0 < number <= len(obj.sections):
        return None
    sec = obj.sections[number - 1]
    header = 20 + 40 * (number - 1)
    if (sec.name != ".data" or sec.flags != DATA_FLAGS or len(sec.data) != size
            or sec.relocs or struct.unpack_from("<H", raw, header + 34)[0]):
        return None

    symbols = read_symbols(raw)
    section_defs = [idx for idx, name, value, owner, storage, aux in symbols
                    if (name, value, owner, storage, aux) == (".data", 0, number, CLASS_STATIC, 1)]
    if len(section_defs) != 1:
        return None
    section_symbol, = section_defs
    if any(r.symbol == section_symbol for member in obj.sections for r in member.relocs):
        return None

    start = min(definitions.values())
    size_to_move = 4 * len(definitions)
    end = start + size_to_move
    if end > size or sorted(definitions.values()) != list(range(start, end, 4)):
        return None
    live = [s for s in obj.symbols if s.section == number and s.index != section_symbol]
    owned = [s for s in live if start <= s.value < end]
    aux = {row[0]: row[-1] for row in symbols}
    if ({s.name: s.value for s in owned} != definitions or len(owned) != len(definitions)
            or any(s.type or s.storage != CLASS_EXTERNAL or aux[s.index] for s in owned)
            or any(s.value >= end and (s.type or aux[s.index]) for s in live)):
        return None

    data = bytearray(raw)
    table, = struct.unpack_from("<I", raw, 8)
    pointer, = struct.unpack_from("<I", raw, header + 20)
    data[pointer + start:pointer + size - size_to_move] = sec.data[end:]
    for symbol in live:
        entry = table + 18 * symbol.index + 8
        if start <= symbol.value < end:
            struct.pack_into("<Ih", data, entry, 0, 0)
        elif symbol.value >= end:
            struct.pack_into("<I", data, entry, symbol.value - size_to_move)
    payloads = {name: sec.data[offset:offset + 4] for name, offset in definitions.items()}
    return truncate_section(data, number, size - size_to_move), payloads


def port_object(payload):
    names = [name for _, name, _ in PORTS]
    obj = ObjectWriter()
    obj.sections.append((".data", DATA_FLAGS, payload, names, False))
    data = bytearray(obj.build())
    table, = struct.unpack_from("<I", data, 8)
    offsets = {name: 4*i for i, name in enumerate(names)}
    for idx, name, _, _, _, _ in read_symbols(data):
        if name in offsets:
            struct.pack_into("<IhH", data, table + 18*idx + 8, offsets[name], 1, 0)
    return data


def order_ipx_modes(raw, read):
    """Keep the stream modes ahead of IPXProtocol in ipxaddr.obj."""
    obj = CoffObject(raw)
    protocol = [s for s in obj.symbols if s.name == "?IPXProtocol@@3HA"]
    if len(protocol) != 1 or protocol[0].section <= 0 or protocol[0].value:
        return raw
    first = protocol[0].section
    sec = obj.sections[first - 1]
    if (sec.name != ".data" or sec.flags != DATA_FLAGS or sec.relocs
            or sec.data != struct.pack("<I", 1)):
        return raw

    strings = literals(raw)
    modes = [number for number, (_, _, _, text) in strings.items() if text in (b"wb\0", b"rb\0")]
    if len(modes) != 2 or modes[0] <= first or modes[1] != modes[0] + 1:
        return raw
    # Audio_File_Record and Audio_File_Open_Stream reference the two modes.
    # The first IPX constructor that tests the protocol reads the next word.
    block = b"".join(strings[i][3] + b"\0" for i in modes) + sec.data
    if (read(0x00828138, 12) != block or any(
            read(site, 4) != struct.pack("<I", target) for site, target in
            ((0x0053E511, 0x00828138), (0x0053E575, 0x0082813C), (0x0053ECFA, 0x00828140)))):
        return raw
    # Preserve the relative order of any intervening pooled strings.
    run = [s.number for s in obj.sections[first:modes[1]] if s.name == ".data" and s.data]
    if any(i not in strings for i in run):
        return raw
    return reorder(raw, obj, [run + [first]])


def stage_ipx(objects, out, read):
    sources = [path for path in objects if path.name == "ipxaddr.obj"]
    if len(sources) != 1:
        return objects
    source, = sources
    raw = source.read_bytes()
    ordered = order_ipx_modes(raw, read)
    if ordered == raw:
        return objects
    target = out / "network-ports" / source.name
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(ordered)
    return [target if path == source else path for path in objects]


def stage(objects, out):
    donors = tuple(dict.fromkeys(owner for owner, _, _ in PORTS))
    neighbors = ("statbtn.obj", "stats.obj")
    wanted = {*donors, *neighbors}
    inputs = {}
    for index, path in enumerate(objects):
        if path.name in wanted:
            if path.name in inputs:
                return objects
            inputs[path.name] = index, path
    if inputs.keys() != wanted or not paths.RETAIL.is_file():
        return objects
    before, after = (inputs[name][0] for name in neighbors)
    if before + 1 != after:
        return objects

    retail = Retail(paths.RETAIL)
    stats = CoffObject(inputs["stats.obj"][1].read_bytes())
    sections = [s for s in stats.sections if s.name == ".data" and s.data and s.flags == DATA_FLAGS]
    if len(sections) != 1:
        return objects
    section, = sections
    if (section.relocs or len(section.data) != STATS_SIZE
            or not any(s.name == FIRST_STAT and s.section == section.number and s.value == 0
                       for s in stats.symbols)
            or section.data != retail.fill(PORT_START + 16, STATS_SIZE)):
        return objects

    copies, payloads = {}, {}
    for owner in donors:
        bindings = {name: offset for source, name, offset in PORTS if source == owner}
        _, path = inputs[owner]
        moved = extract(path.read_bytes(), 528 if owner == "wonline.obj" else 4, bindings)
        if moved is None:
            return objects
        copies[path], definitions = moved
        payloads.update(definitions)
    payload = b"".join(payloads[name] for _, name, _ in PORTS)
    if payload != retail.fill(PORT_START, 16):
        return objects

    directory = out / "network-ports"
    directory.mkdir(parents=True, exist_ok=True)
    staged = directory / "network-ports.obj"
    staged.write_bytes(port_object(payload))
    replacements = {}
    for source, data in copies.items():
        target = directory / source.name
        target.write_bytes(data)
        replacements[source] = target
    return ([replacements.get(path, path) for path in objects[:after]] + [staged]
            + [replacements.get(path, path) for path in objects[after:]])
