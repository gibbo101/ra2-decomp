# SPDX-License-Identifier: MIT
"""Keep the two verified retail copies of the decimal zero string."""

import struct
from pathlib import Path

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, REL_DIR32, SCN_LNK_COMDAT, rename_symbols, section_alignment


LITERAL = "??_C@_01PLJA@0?$AA@"
MAPGEN_COPY = "_MapGen_Zero_Text"
SITES = {
    "gdlgsupp.obj": ((0x004E4F50, 0x56), (0x004E5AC0, 0x72)),
    "mapgen.obj": ((0x00599650, 0x1DC),),
    "session.obj": ((0x006980C0, 0xAB2),),
    "wincomm.obj": ((0x00775110, 0x1DA),),
    "wonline.obj": ((0x0078AC10, 0x1272), (0x0078D120, 0x5A0), (0x007A0690, 0x3EA)),
}


def has_copy(raw, sites, entries, target, read_retail):
    """Check the emitted literal and the full set of its non-debug relocations."""
    obj = CoffObject(raw)
    copies = [s for s in obj.symbols if s.name == LITERAL
              and s.section > 0 and s.value == 0 and s.storage == CLASS_EXTERNAL]
    if len(copies) != 1:
        return False
    (symbol,) = copies
    literal = obj.sections[symbol.section - 1]
    if (literal.name != ".data" or not literal.flags & SCN_LNK_COMDAT or literal.relocs
            or section_alignment(raw, literal.number) != 4
            or literal.data != b"0\0" or literal.data != read_retail(target, 2)):
        return False

    defined = {s.name: s for s in obj.symbols if s.section > 0}
    expected = set()
    for address, offset in sites:
        caller = defined.get(entries.get(address))
        if caller is None or read_retail(address + offset, 4) != struct.pack("<I", target):
            return False
        expected.add((caller.section, caller.value + offset))
    actual = set()
    for section in obj.sections:
        if section.name.startswith(".debug$"):
            continue
        for reloc in section.relocs:
            if reloc.symbol != symbol.index:
                continue
            if (not section.is_code or reloc.type != REL_DIR32
                    or section.data[reloc.offset:reloc.offset + 4] != bytes(4)):
                return False
            actual.add((section.number, reloc.offset))
    return actual == expected


def stage(objects, out, rows, read_retail):
    """Separate the MapGen-owned copy while preserving the earlier dialog copy."""
    owners = {}
    for index, path in enumerate(objects):
        if path.name in SITES:
            if path.name in owners:
                return objects
            owners[path.name] = (index, path)
    if owners.keys() != SITES.keys():
        return objects
    if list(owners) != list(SITES):
        return objects

    entries = {row["address"]: row["symbol"] for row in rows}
    changed = {}
    for name, (index, path) in owners.items():
        raw = path.read_bytes()
        target = 0x00822BA4 if name == "gdlgsupp.obj" else 0x0082BFAC
        if not has_copy(raw, SITES[name], entries, target, read_retail):
            return objects
        if name != "gdlgsupp.obj":
            replacement, count = rename_symbols(raw, {LITERAL: MAPGEN_COPY}, retarget=False)
            if count != 1:
                return objects
            changed[index] = replacement

    directory = Path(out) / "retail-mapgen-literal"
    directory.mkdir(parents=True, exist_ok=True)
    result = list(objects)
    for index, data in changed.items():
        path = directory / objects[index].name
        path.write_bytes(data)
        result[index] = path
    return result
