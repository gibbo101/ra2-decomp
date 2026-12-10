# SPDX-License-Identifier: MIT
"""Give LINK retail import tables while preserving archive-driven thunk extraction."""

from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path
import struct

import pefile

import implib
import import_order
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, ObjectWriter, REL_DIR32


@dataclass(frozen=True)
class Import:
    symbol: str
    ordinal: int | None
    export: bytes | None
    hint: int
    name_rva: int | None


@dataclass(frozen=True)
class Library:
    dll: bytes
    name_rva: int
    iat_rva: int
    lookup_rva: int
    timestamp: int
    forwarder: int
    entries: tuple[Import, ...]

    @property
    def name(self):
        return self.dll.decode("ascii")


def read_layout(reference, decorated):
    """Read the names, hint values and relative ordering required to build the tables."""
    with pefile.PE(str(reference), fast_load=True) as pe:
        if pe.OPTIONAL_HEADER.Magic != 0x10B:
            raise ValueError("native import layout requires a PE32 reference")
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        result = []
        seen = set()
        for descriptor in getattr(pe, "DIRECTORY_ENTRY_IMPORT", ()):
            dll = descriptor.dll.decode("ascii")
            stem = dll.lower().removesuffix(".dll")
            if not stem or not dll.lower().endswith(".dll") or any(c in dll for c in "/\\:"):
                raise ValueError(f"invalid import library name {dll}")
            entries = []
            for item in descriptor.imports:
                export = item.ordinal if item.import_by_ordinal else item.name.decode("ascii")
                symbol = decorated.get((stem, export))
                if symbol is None or symbol in seen:
                    raise ValueError(f"missing or ambiguous linker symbol for {dll} {export}")
                seen.add(symbol)
                entries.append(Import(symbol, item.ordinal, item.name, item.hint, item.hint_name_table_rva))
            d = descriptor.struct
            result.append(Library(descriptor.dll, d.Name, d.FirstThunk, d.OriginalFirstThunk,
                                  d.TimeDateStamp, d.ForwarderChain, tuple(entries)))
    if not result:
        raise ValueError("reference has no import descriptors")
    return result


def slot_symbol(symbol):
    return "__native_iat_" + symbol


def slot_object(layout):
    """Serialize descriptors, lookup tables, IAT slots and hint/name records as COFF."""
    names = implib._Names()
    symbols = []
    bodies = {tag: bytearray() for tag in (2, 3, 4, 5, 6)}
    fixups = defaultdict(list)

    def symbol(name, value, tag, storage=CLASS_STATIC):
        index = len(symbols)
        symbols.append(implib._sym(names, name, value, tag - 1, storage))
        return index

    def rva(tag, offset, target):
        fixups[tag].append((offset, target, implib.DIR32NB))

    # The reference's DLL strings and hint/name records occupy a single pool.
    # Build it from decoded metadata. LINK assigns all the relocated addresses.
    strings = {}
    for lib in layout:
        strings[lib.name_rva] = lib.dll + b"\0"
        for entry in lib.entries:
            if entry.ordinal is None:
                record = struct.pack("<H", entry.hint) + entry.export + b"\0"
                if strings.setdefault(entry.name_rva, record) != record:
                    raise ValueError(f"{lib.name} has conflicting import name records")
    pool = {}
    for index, (old_rva, record) in enumerate(sorted(strings.items())):
        pool[old_rva] = symbol(f"$name{index}", len(bodies[6]), 6)
        bodies[6].extend(record)
        bodies[6].extend(b"\0" * (len(record) % 2))

    bases = {4: {}, 5: {}}
    for tag, field in ((4, "lookup_rva"), (5, "iat_rva")):
        for lib in sorted(layout, key=lambda lib: getattr(lib, field)):
            where = len(bodies[tag])
            bases[tag][lib.dll] = symbol(f"$table{tag}:{lib.name}", where, tag)
            for entry in lib.entries:
                offset = len(bodies[tag])
                if tag == 5:
                    symbol(slot_symbol(entry.symbol), offset, tag, CLASS_EXTERNAL)
                if entry.ordinal is None:
                    rva(tag, offset, pool[entry.name_rva])
                bodies[tag].extend(struct.pack("<I", 0 if entry.ordinal is None else 0x80000000 | entry.ordinal))
            bodies[tag].extend(bytes(4))

    for lib in layout:
        offset = len(bodies[2])
        bodies[2].extend(struct.pack("<IIIII", 0, lib.timestamp, lib.forwarder, 0, 0))
        rva(2, offset, bases[4][lib.dll])
        rva(2, offset + 12, pool[lib.name_rva])
        rva(2, offset + 16, bases[5][lib.dll])
    bodies[3].extend(bytes(20))
    groups = [(f".idata${tag}", implib.DATA_RW2 if tag == 6 else implib.DATA_RW4, body, fixups[tag])
              for tag, body in bodies.items()]
    return implib._coff(groups, symbols, bytes(names.table))


def thunk_library(lib):
    """Archive each callable thunk with the weak alias which triggers its extraction."""
    members = []
    for entry in lib.entries:
        name = entry.symbol
        target, alias = slot_symbol(name), "__imp_" + name
        thunk = ObjectWriter()
        thunk.add_code_comdat([name], 6, align=1, fill=b"\xff\x25\0\0\0\0", relocs=[(2, target, REL_DIR32)])
        # Keep both ordinary linker entry points searchable in the archive. LINK
        # resolves the slot alias to the native .idata object after extraction.
        thunk.add_alias(alias, target)
        members.append((thunk.build(), [name, alias]))
    return implib.write_archive(lib.name, members)


def stage(reference, libdir, directory, libraries):
    """Return a slot object and staged thunk archives in the original linker's library order."""
    layout = read_layout(reference, import_order.linker_symbols(libdir))
    by_name = {Path(lib.name).with_suffix(".lib").name.casefold(): lib for lib in layout}
    if len(by_name) != len(layout) or set(by_name) != {name.casefold() for name in libraries}:
        raise ValueError("the reference's DLL inventory differs from the link's import libraries")
    directory.mkdir(parents=True, exist_ok=True)
    slots = directory / "native-import-slots.obj"
    slots.write_bytes(slot_object(layout))
    outputs = []
    for name in libraries:
        path = directory / name
        path.write_bytes(thunk_library(by_name[name.casefold()]))
        outputs.append(path)
    return slots, outputs
