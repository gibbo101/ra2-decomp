# SPDX-License-Identifier: MIT
"""Give LINK retail import tables while preserving archive-driven thunk extraction."""

from collections import defaultdict
import csv
from dataclasses import dataclass
from itertools import takewhile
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


THUNK = b"\xff\x25\0\0\0\0"
# These CRT calls occupy one uninterrupted region, but osfinfo's SetStdHandle
# reference requests its member before the locale objects do in a native link.
CRT_LOCALE_RUN = ("_IsValidLocale@8", "_SetStdHandle@8")


def recorded_thunk_groups(catalog):
    """Return the initial program thunks and the contiguous CRT locale block."""
    with Path(catalog).open(newline="") as f:
        rows = sorted(csv.DictReader(f), key=lambda row: int(row["address"], 16))

    def is_thunk(row):
        return row["object"].lower().endswith(".dll") and int(row["size"]) == len(THUNK)

    def validate(group):
        if not group or not all(is_thunk(row) for row in group):
            raise ValueError("recorded import run contains non-thunk entries")
        start = int(group[0]["address"], 16)
        if any(int(row["address"], 16) != start + index * len(THUNK) for index, row in enumerate(group)):
            raise ValueError("recorded import run is not contiguous")
        names = tuple(row["symbol"] for row in group)
        if len(set(names)) != len(names):
            raise ValueError("recorded import run repeats a thunk")
        return group

    index = {row["symbol"]: i for i, row in enumerate(rows)}
    first, last = CRT_LOCALE_RUN
    if first not in index or last not in index:
        raise ValueError("the CRT locale import run is missing from the library catalog")
    program = list(takewhile(is_thunk, rows))
    return validate(program), validate(rows[index[first]:index[last] + 1])


def canonical_thunk_names(reference, layout, groups):
    """Use each recorded jump's IAT target to resolve its SDK-decorated name."""
    with pefile.PE(str(reference), fast_load=True) as image:
        base = image.OPTIONAL_HEADER.ImageBase
        targets = {base + lib.iat_rva + offset * 4: (entry.symbol, lib.name.casefold())
                   for lib in layout for offset, entry in enumerate(lib.entries)}
        result = []
        for group in groups:
            names = []
            for row in group:
                code = image.get_data(int(row["address"], 16) - base, len(THUNK))
                match = targets.get(struct.unpack_from("<I", code, 2)[0]) if len(code) == len(THUNK) else None
                if code[:2] != THUNK[:2] or match is None or match[1] != row["object"].casefold():
                    raise ValueError(f"expected an import jump for {row['symbol']} at {row['address']}")
                names.append(match[0])
            if len(names) != len(set(names)):
                raise ValueError("recorded jump targets repeat an import")
            result.append(tuple(names))
    return tuple(result)


def thunk_object(groups, *, section=".text"):
    """Build import COMDATs, one per group, with weak aliases to the staged IAT."""
    writer = ObjectWriter()
    for group in groups:
        fixups, labels = [], []
        for i, name in enumerate(group):
            offset = len(THUNK) * i
            labels.append((name, offset))
            target = slot_symbol(name)
            fixups.append((offset + 2, target, REL_DIR32))
            writer.add_alias("__imp_" + name, target)
        # LINK 6 starts a native import thunk on a two-byte boundary.
        writer.add_code_comdat([group[0]], len(THUNK) * len(group), align=2, fill=THUNK * len(group),
                              section=section, relocs=fixups, interior_labels=labels[1:])
    return writer.build()


def thunk_library(lib, program=frozenset(), crt_group=(), *, sections=None):
    """Archive the remaining thunks under both entry points LINK can request."""
    placed = program | set(crt_group)
    groups = [(entry.symbol,) for entry in lib.entries if entry.symbol not in placed]
    if crt_group:
        groups.append(crt_group)
    if not groups:
        return None
    members = []
    for group in groups:
        # The locale run is one COMDAT with interior labels. Its first
        # symbol selects the section for the whole archive member.
        if sections is not None and group[0] not in sections:
            raise ValueError(f"missing CRT import section for {group[0]}")
        section = sections[group[0]] if sections is not None else ".text"
        names = [name for symbol in group for name in (symbol, "__imp_" + symbol)]
        members.append((thunk_object([group], section=section), names))
    return implib.write_archive(lib.name, members)


def stage(reference, libdir, directory, libraries, catalog=None, *, program_section=".text",
          archive_sections=None):
    """Stage the IAT, optional ordered program thunks and remaining import archives."""
    layout = read_layout(reference, import_order.linker_symbols(libdir))
    by_name = {Path(lib.name).with_suffix(".lib").name.casefold(): lib for lib in layout}
    if len(by_name) != len(layout) or set(by_name) != {name.casefold() for name in libraries}:
        raise ValueError("the reference's DLL inventory differs from the link's import libraries")

    program, crt_group = (canonical_thunk_names(reference, layout, recorded_thunk_groups(catalog))
                          if catalog is not None else ((), ()))
    early = set(program)
    crt = set(crt_group)
    owners = {entry.symbol: name for name, lib in by_name.items() for entry in lib.entries}
    if not early | crt <= owners.keys() or early & crt:
        raise ValueError("recorded import thunks do not agree with the reference's imports")
    crt_libraries = {owners[name] for name in crt}
    if len(crt_libraries) > 1:
        raise ValueError("the CRT import group must belong to one library")

    directory.mkdir(parents=True, exist_ok=True)
    slots = directory / "native-import-slots.obj"
    slots.write_bytes(slot_object(layout))
    objects = [slots]
    if program:
        path = directory / "native-program-thunks.obj"
        path.write_bytes(thunk_object(((name,) for name in program), section=program_section))
        objects.append(path)
    outputs = []
    for name in libraries:
        key = name.casefold()
        archive = thunk_library(by_name[key], early, crt_group if key in crt_libraries else (),
                                sections=archive_sections)
        if archive is not None:
            path = directory / name
            path.write_bytes(archive)
            outputs.append(path)
    return objects, outputs
