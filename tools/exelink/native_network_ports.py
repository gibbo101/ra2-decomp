# SPDX-License-Identifier: MIT
"""Place the four verified network port definitions before statistics data."""

import struct

import paths
from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, ObjectWriter, read_symbols, truncate_section
from hybrid import Retail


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
