# SPDX-License-Identifier: MIT
"""Move GDlgSupp's compiled string pointers to their original link contribution."""

from collections import defaultdict
import struct

from coffgen import CLASS_EXTERNAL, REL_DIR32
from implib import _Names, _coff, _sym
from native_rules_data import replace_section, section_symbols
from native_table_order import verify_section
from place_reconstructed import Object


START = 0x00844AE8
END = 0x00844B24
FLAGS = 0xC0300040  # Four-byte-aligned writable initialized data.
POINTERS = {f"?DAT_{address:08X}@@3PADA": address for address in range(START, END, 4)}


def move(raw, strings, read):
    obj = Object(raw)
    members = [obj.externals[name] for name in POINTERS]
    number, = {symbol.section for symbol in members}
    if number <= 0:
        raise ValueError("GDlgSupp pointer definitions have no initialized storage")
    section = obj.coff.sections[number - 1]
    verify_section(obj, section)
    if ((section.name, section.flags, section.data) != (".data", FLAGS, bytes(END - START))
            or set(section_symbols(obj, section)) != {symbol.index for symbol in members}
            or any(symbol.value != POINTERS[symbol.name] - START or symbol.type or obj.extents[symbol.index]
                   for symbol in members)
            or len(section.relocs) != len(members)
            or {r.offset for r in section.relocs} != set(range(0, END - START, 4))):
        raise ValueError("unexpected GDlgSupp pointer contribution")

    names = _Names()
    records = [_sym(names, symbol.name, symbol.value, 1, CLASS_EXTERNAL) for symbol in members]
    indices = {}
    relocations = []
    for relocation in section.relocs:
        target = obj.coff.by_index[relocation.symbol]
        address, = struct.unpack("<I", read(START + relocation.offset, 4))
        if (relocation.type != REL_DIR32 or target.storage != CLASS_EXTERNAL or target.value
                or strings.get(target.name) != {address}):
            raise ValueError(f"unverified GDlgSupp string operand at 0x{START + relocation.offset:08X}")
        if target.name not in indices:
            indices[target.name] = len(records)
            records.append(_sym(names, target.name, 0, 0, CLASS_EXTERNAL))
        relocations.append((relocation.offset, indices[target.name], REL_DIR32))

    for symbol in members:
        struct.pack_into("<Ih", obj.records[symbol.index], 8, 0, 0)
    replace_section(obj, section, b"", [])
    return obj.build(), _coff([(".data", FLAGS, section.data, relocations)], records, bytes(names.table))


def stage(objects, out, placement, read):
    if placement is None:
        return objects
    donor, = [p for p in objects if p.name == "gdlgsupp.obj"]
    before, = [i for i, p in enumerate(objects) if p.name == "txtlabel2.obj"]
    strings = defaultdict(set)
    for _, address, _, name, kind, _ in placement["symbols"]:
        if kind == "string":
            strings[name].add(address)
    changed, contribution = move(donor.read_bytes(), strings, read)
    directory = out / "retail-dialog-pointers"
    directory.mkdir(parents=True, exist_ok=True)
    staged, pool = directory / donor.name, directory / "dialog-pointer-pool.obj"
    staged.write_bytes(changed)
    pool.write_bytes(contribution)
    result = [staged if p == donor else p for p in objects]
    result.insert(before, pool)
    return result
