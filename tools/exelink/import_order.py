#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Probe the native VC6 linker's import order using response-file options."""
import argparse
from pathlib import Path
import sys

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import implib
import paths
import tail_layout


def import_slots(path):
    """Read imports in descriptor order and retain each slot's offset within the IAT."""
    with pefile.PE(str(path), fast_load=True) as pe:
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        directories = pe.OPTIONAL_HEADER.DATA_DIRECTORY
        index = pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IAT"]
        if pe.OPTIONAL_HEADER.Magic != 0x10B or len(directories) <= index:
            raise ValueError(f"{path}: expected a PE32 import address table")
        iat = directories[index]
        if not iat.VirtualAddress or not iat.Size:
            raise ValueError(f"{path}: expected a PE32 import address table")
        base = pe.OPTIONAL_HEADER.ImageBase + iat.VirtualAddress
        result = {}
        occupied = set()
        for entry in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []):
            dll = entry.dll.decode("ascii").lower()
            if dll in result:
                raise ValueError(f"{path}: repeated DLL descriptor {dll}")
            group = {}
            for item in entry.imports:
                if not item.import_by_ordinal and not item.name:
                    raise ValueError(f"{path}: missing import name in {dll}")
                name = item.ordinal if item.import_by_ordinal else item.name.decode("ascii")
                offset = item.address - base
                if (name in group or offset in occupied or offset % 4
                        or not 0 <= offset <= iat.Size - 4):
                    raise ValueError(f"{path}: ambiguous or invalid IAT slot for {dll} {name}")
                group[name] = offset
                occupied.add(offset)
            result[dll] = group
        if not occupied:
            raise ValueError(f"{path}: empty import directory")
        return result


def options(reference, calibrated, symbols):
    if calibrated is not None and list(reference) != list(calibrated):
        raise ValueError("DLL descriptor order differs")
    flags = []
    for dll, slots in reference.items():
        desired = list(slots)
        order = desired.copy()
        if calibrated is not None:
            actual = calibrated[dll]
            if actual.keys() != slots.keys() or set(actual.values()) != set(slots.values()):
                raise ValueError(f"{dll}: import inventory or IAT extent differs")
            # At calibration the input sequence was 'desired'. Invert the observed
            # permutation so LINK places each requested import in its retail slot.
            index = {name: i for i, name in enumerate(desired)}
            for name, observed in zip(desired, actual):
                order[index[observed]] = name
        for name in order:
            symbol = symbols.get((dll.removesuffix(".dll"), name))
            if symbol is None:
                raise ValueError(f"{dll}: missing import library symbol for {name}")
            flags.append("/INCLUDE:__imp_" + symbol)
    if len(flags) != len(set(flags)):
        raise ValueError("different import slots resolve to the same linker symbol")
    return flags


def linker_symbols(libdir):
    """{(DLL stem, export name or ordinal): decorated symbol} for the import libraries and Bink."""
    symbols = tail_layout.decorated_names(libdir)
    dll, exports = implib.parse_def(paths.BINKDEF.read_text(encoding="latin-1"))
    for name, ordinal in exports:
        symbols[dll.lower(), ordinal if ordinal is not None else name] = name
    return symbols


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--calibrated", type=Path, help="image linked with the first-pass options")
    mode.add_argument("--verify", type=Path, help="check DLL order and every relative IAT slot")
    parser.add_argument("--libdir", type=Path, default=paths.LIBDIR)
    args = parser.parse_args(argv)
    try:
        ref = import_slots(args.reference)
        if args.verify:
            actual = import_slots(args.verify)
            if list(ref) != list(actual) or ref != actual:
                raise ValueError("DLL order or relative import address table slots differ")
            print(f"{sum(map(len, ref.values()))} import slots match")
            return 0
        symbols = linker_symbols(args.libdir)
        calibrated = import_slots(args.calibrated) if args.calibrated else None
        print("\n".join(options(ref, calibrated, symbols)))
    except (ValueError, OSError, pefile.PEFormatError) as exc:
        print(f"import_order: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
