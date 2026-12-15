# SPDX-License-Identifier: MIT
"""Keep the two verified retail copies of each decimal digit string."""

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


ONE_SITES = {
    "gdlgsupp.obj": ((0x004E4F50, 0x6),),
    "netshare.obj": ((0x005E3D10, 0x1620),),
    "sendfile.obj": ((0x006951F0, 0x16E),),
    "session.obj": ((0x006994F0, 0x38F), (0x00699980, 0x708), (0x0069A3B0, 0x4FF)),
    "wonline.obj": ((0x007A0690, 0x3E3),),
}


def has_copy(raw, sites, entries, target, read_retail, literal_name=LITERAL, text=b"0\0"):
    """Check the emitted literal and the full set of its non-debug relocations."""
    obj = CoffObject(raw)
    copies = [s for s in obj.symbols if s.name == literal_name
              and s.section > 0 and s.value == 0 and s.storage == CLASS_EXTERNAL]
    if len(copies) != 1:
        return False
    (symbol,) = copies
    literal = obj.sections[symbol.section - 1]
    if (literal.name != ".data" or not literal.flags & SCN_LNK_COMDAT or literal.relocs
            or section_alignment(raw, literal.number) != 4
            or literal.data != text or literal.data != read_retail(target, 2)):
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


def separate(objects, out, rows, read_retail, sites, literal, text, first, second, alias, folder):
    owners = {}
    for index, path in enumerate(objects):
        if path.name in sites:
            if path.name in owners:
                return objects
            owners[path.name] = (index, path)
    if owners.keys() != sites.keys():
        return objects
    if list(owners) != list(sites):
        return objects

    entries = {row["address"]: row["symbol"] for row in rows}
    changed = {}
    for name, (index, path) in owners.items():
        raw = path.read_bytes()
        target = first if name == "gdlgsupp.obj" else second
        if not has_copy(raw, sites[name], entries, target, read_retail, literal, text):
            return objects
        if name != "gdlgsupp.obj":
            replacement, count = rename_symbols(raw, {literal: alias}, retarget=False)
            if count != 1:
                return objects
            changed[index] = replacement

    directory = Path(out) / folder
    directory.mkdir(parents=True, exist_ok=True)
    result = list(objects)
    for index, data in changed.items():
        path = directory / objects[index].name
        path.write_bytes(data)
        result[index] = path
    return result


def stage(objects, out, rows, read_retail):
    """Keep separate zero and one strings in the dialog and the later consumers."""
    objects = separate(objects, out, rows, read_retail, SITES, LITERAL, b"0\0",
                       0x00822BA4, 0x0082BFAC, MAPGEN_COPY, "retail-mapgen-literal")
    return separate(objects, out, rows, read_retail, ONE_SITES, "??_C@_01FBAH@1?$AA@", b"1\0",
                    0x00822BC4, 0x00831898, "_NetShare_One_Text", "retail-netshare-literal")
