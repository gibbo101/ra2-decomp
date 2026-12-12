# SPDX-License-Identifier: MIT
"""Check paired retail scalar aliases and remove the two redundant globals."""

import struct

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, rename_symbols
from native_readonly_literals import incoming, read_scalar, verified_operand
from native_rules_data import replace_section, section_symbols
from native_table_order import verify_section
from place_reconstructed import Object

FLOAT = "?DAT_007E2AC8@@3MA"
GRAY = "?DAT_007EEF48@@3HA"
PLANS = (
    ("house.obj", FLOAT, "aitrig.obj", "__real@4@3fff8000000000000000", 0x007E2AC8, {
        "?GetArmorMultiplier@HouseClass@@QBENPBVTechnoTypeClass@@@Z": (0x0050BDA7,),
        "?FUN_0050BDF0@HouseClass@@QBEMPBVTechnoTypeClass@@@Z": (0x0050BE67,),
        "?FUN_0050BEB0@HouseClass@@QBEMPBVTechnoTypeClass@@@Z": (0x0050BF18,),
        "?Speed_Multiplier@HouseClass@@QBENPBVTechnoTypeClass@@@Z": (0x0050C06D,),
        "?FUN_0050C0A0@HouseClass@@QBENPBVTechnoTypeClass@@@Z": (0x0050C117,),
    }),
    ("wonline.obj", GRAY, "netshare.obj", "?ColorNoJoin@@3KB", 0x007EEF48,
     {"?FUN_00781480@@YIXXZ": (0x007818D3, 0x007818E2)}),
)


def stage(objects, out, rows, read):
    needed = {"globals.obj", *(n for caller, _, owner, *_ in PLANS for n in (caller, owner))}
    found = {path.name: path for path in objects if path.name in needed}
    if found.keys() != needed or sum(path.name in needed for path in objects) != len(needed):
        raise ValueError("missing or repeated shared scalar contributors")
    starts = {row["symbol"]: row["address"] for row in rows}
    source = Object(found["globals.obj"].read_bytes())
    storage = []
    debug_targets = {}
    changed = {}
    for caller, old, owner, new, address, targets in PLANS:
        if read_scalar(Object(found[owner].read_bytes()), new, 4, address, read) is None:
            raise ValueError(f"unverified scalar owner for {new}")
        raw = found[caller].read_bytes()
        obj = Object(raw)
        sites = {verified_operand(obj, name, site, address, old, starts, read)
                 for name, operands in targets.items() for site in operands}
        if None in sites or sites != incoming(obj, old):
            raise ValueError(f"unverified incoming references to {old} in {caller}")
        revised, count = rename_symbols(raw, {old: new}, retarget=True, undefined=True)
        if count != 1 or sum(s.section == 0 and s.name == new for s in CoffObject(revised).symbols) != 1:
            raise ValueError(f"unexpected scalar alias in {caller}")
        changed[caller] = revised

        symbol = source.externals[old]
        storage.append((symbol, read(address, 4)))
        debug_targets[symbol.index] = source.add_symbol(new, 0, 0, 0, CLASS_EXTERNAL)

    number, = {symbol.section for symbol, _ in storage}
    if number <= 0:
        raise ValueError("missing initialized scalar storage")
    section = source.coff.sections[number - 1]
    verify_section(source, section)
    storage.sort(key=lambda pair: pair[0].value)
    begin, end = storage[0][0].value, storage[-1][0].value + 4
    width = end - begin
    if (width != 8 or section.name != ".data"
            or section.data[begin:end] != b"".join(value for _, value in storage)):
        raise ValueError("unexpected writable scalar storage")

    for sec, relocs in zip(source.coff.sections, source.relocations):
        debug = [kind for _, index, kind in relocs if index in debug_targets]
        if debug:
            # CodeView records the source declarations as SECREL/SECTION pairs.
            if sec.name != ".debug$S" or any(kind not in (10, 11) for kind in debug):
                raise ValueError("unexpected live relocation to writable scalar storage")
            source.relocations[sec.number - 1] = [
                (offset, debug_targets.get(index, index), kind) for offset, index, kind in relocs
            ]
    if any(begin - 3 <= r.offset < end for r in section.relocs):
        raise ValueError("relocation overlaps shared scalar storage")
    for symbol in section_symbols(source, section).values():
        if symbol.index in debug_targets:
            if source.extents[symbol.index]:
                raise ValueError("expected an ordinary scalar definition")
            struct.pack_into("<IhHBB", source.records[symbol.index], 8, 0, 0, 0, CLASS_STATIC, 0)
        elif symbol.value >= end:
            struct.pack_into("<I", source.records[symbol.index], 8, symbol.value - width)
        elif symbol.value >= begin:
            raise ValueError("another symbol overlaps shared scalar storage")
    replace_section(source, section, section.data[:begin] + section.data[end:],
                    [(r.offset - width if r.offset >= end else r.offset, r.symbol, r.type)
                     for r in section.relocs])
    changed["globals.obj"] = source.build()
    directory = out / "retail-shared-globals"
    directory.mkdir(parents=True, exist_ok=True)
    for name, data in changed.items():
        (directory / name).write_bytes(data)
    return [directory / path.name if path.name in changed else path for path in objects]
