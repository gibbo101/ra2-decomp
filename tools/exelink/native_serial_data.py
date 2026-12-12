# SPDX-License-Identifier: MIT
"""Place SerialEdit's port and baud tables and their two literal groups."""

import struct

from coff import STORAGE_EXTERNAL
from coffgen import REL_DIR32, read_symbols
from native_comdats import reorder
from native_rules_data import section_symbols
from place_reconstructed import Object

TABLE = 0x0083EB44
PORTS = [b"TXT_CUSTOM\0", b"TXT_COM4\0", b"TXT_COM3\0", b"TXT_COM2\0", b"TXT_COM1\0"]
RATES = [(rate + "\0").encode("utf-16le") for rate in ("115200", "57600", "38400", "28800", "19200", "14400")]
PORT_NAME = "_?portname@?1??Build_Port_Listbox@SerialEdit@@AAEXXZ@4PAPBDA"


def ordered(raw, read, previous):
    obj = Object(raw)
    sections = [s for s in obj.coff.sections if s.name == ".data"][:12]
    if [s.data for s in sections] != [bytes(44)] + PORTS + RATES:
        return raw
    table = sections[0]
    labels = section_symbols(obj, table).values()
    if (table.flags != 0xC0300040 or len(labels) != 2
            or {s.name: s.value for s in labels} != {"_baudname": 0, PORT_NAME: 24}
            or sorted(r.offset for r in table.relocs) != list(range(0, 44, 4))):
        return raw
    definition = obj.section_definition(table).index
    if any(r.symbol == definition for s in obj.coff.sections for r in s.relocs):
        return raw

    # The CD orders the tables port first, but the strings baud first.
    literals = sections[6:] + sections[1:6]
    expected = bytearray(44)
    addresses = {}
    for literal in literals:
        if literal.flags != 0xC0301040 or literal.relocs:
            return raw
        addresses[literal.number] = TABLE + len(expected)
        expected.extend(literal.data)
        expected.extend(bytes(-len(expected) % 4))
    moved = []
    names = set()
    for r in table.relocs:
        symbol = obj.coff.by_index[r.symbol]
        if (r.type != REL_DIR32 or symbol.section not in addresses
                or symbol.storage != STORAGE_EXTERNAL or symbol.value):
            return raw
        names.add(symbol.name)
        offset = r.offset + 20 if r.offset < 24 else r.offset - 24
        struct.pack_into("<I", expected, offset, addresses[symbol.section])
        moved.append((offset, r.symbol, r.type))
    if len(names) != len(literals) or expected != read(TABLE, len(expected)):
        return raw
    # A duplicate COMDAT selected earlier would shorten the restored run.
    keys = [name.encode("latin1") + b"\0" for name in names]
    for path in previous:
        with path.open("rb") as stream:
            _, _, _, offset, count = struct.unpack("<HHIII", stream.read(16))
            stream.seek(offset + 18 * count)
            strings = stream.read()
        if any(key in strings for key in keys) and any(
                sec > 0 and storage == STORAGE_EXTERNAL and name in names
                for _, name, _, sec, storage, _ in read_symbols(path.read_bytes())):
            return raw

    obj = Object(reorder(raw, obj.coff, [[s.number for s in literals]]))
    for symbol in labels:
        struct.pack_into("<I", obj.records[symbol.index], 8, 20 if symbol.name == "_baudname" else 0)
    obj.relocations[table.number - 1] = sorted(moved)
    return obj.build()


def stage(objects, out, read):
    candidates = [p for p in objects if p.name == "serialed.obj"]
    if len(candidates) != 1:
        return objects
    path, = candidates
    raw = path.read_bytes()
    updated = ordered(raw, read, objects[:objects.index(path)])
    if updated == raw:
        return objects
    target = out / "retail-serial" / path.name
    target.parent.mkdir(exist_ok=True)
    target.write_bytes(updated)
    return [target if p == path else p for p in objects]
