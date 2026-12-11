# SPDX-License-Identifier: MIT
"""Restore shared and distinct scalar storage selected by the retail link."""

import struct

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, COMDAT_ANY, REL_DIR32, SCN_LNK_COMDAT
from place_reconstructed import Object


BOUNCE_SCALE = "__real@4@3fef8000800000000000"
ANIM_SCALE = "__real@4@3fef8000800080008000"
VOLUME_SCALE = "?DAT_007EAAE0@@3MB"
HOUSE_SCALE = "__real@4@3ff8a3d70a0000000000"
MAPGEN_LITERALS = (
    ("?Get_Angle_Score@MapRegionClass@@QAENABVCell@@0N@Z", 0x0058C7D2, 0x007ED6A8,
     "__real@8@4000a000000000000000", "_?_random_weight@?1??Get_Angle_Score@MapRegionClass@@QAENABVCell@@0N@Z@4NB"),
    ("?Seed_River@MapGeneratorClass@@QAE_NABVCell@@N_N@Z", 0x0059E375, 0x007ED778,
     "__real@8@3ffeb333333333333000", "_?_raise_chance@?1??Seed_River@MapGeneratorClass@@QAE_NABVCell@@N_N@Z@4NB"),
)
# The two array entries describe every non-debug incoming relocation to the
# retired symbols. The original uses the surviving copy at each site.
SHARED = (
    ("bounce.obj", BOUNCE_SCALE, "anim.obj", ANIM_SCALE, 0x007E3560,
     "bounce.obj", "?Init@BounceClass@@QAEXABVCoord@@NNNABVVector3@@N@Z",
     (0x004398A9, 0x004398BA, 0x004398C8), True),
    ("globals.obj", VOLUME_SCALE, "house.obj", HOUSE_SCALE, 0x007EAAE0,
     "voc.obj", "?Read_INI@VocEntry@@QAE_NAAVINIClass@@@Z", (0x00750509, 0x007505A4), False),
)


def read_scalar(obj, name, width, address, read_retail):
    symbol = obj.externals.get(name)
    if symbol is None or symbol.section <= 0 or symbol.type or obj.extents[symbol.index]:
        return None
    section = obj.coff.sections[symbol.section - 1]
    payload = section.data[symbol.value:symbol.value + width]
    if section.name != ".rdata" or section.relocs or payload != read_retail(address, width):
        return None
    return symbol, section, payload


def verified_operand(obj, function, address, target, literal, starts, read_retail):
    begin = starts.get(function)
    symbol = obj.externals.get(function)
    if begin is None or symbol is None or symbol.section <= 0 or address < begin + 2:
        return None
    section = obj.coff.sections[symbol.section - 1]
    offset = symbol.value + address - begin
    if not section.is_code or offset + 6 > len(section.data):
        return None
    around = read_retail(address - 2, 8)
    if (around[2:6] != struct.pack("<I", target) or section.data[offset - 2:offset] != around[:2]
            or section.data[offset:offset + 4] != bytes(4) or section.data[offset + 4:offset + 6] != around[6:]):
        return None
    matches = [i for i, r in enumerate(section.relocs) if r.offset == offset and r.type == REL_DIR32
               and obj.coff.by_index[r.symbol].name == literal]
    return (section.number, matches[0]) if len(matches) == 1 else None


def incoming(obj, name):
    return {(sec.number, i) for sec in obj.coff.sections if not sec.name.startswith(".debug$")
            for i, r in enumerate(sec.relocs) if obj.coff.by_index[r.symbol].name == name}


def resize_readonly(obj, section, payload, comdat):
    if (obj.lines[section.number - 1] or bool(section.flags & SCN_LNK_COMDAT) != comdat
            or section.relocs):
        return False
    try:
        definition = obj.section_definition(section)
    except ValueError:
        return False
    if any(r.symbol == definition.index for sec in obj.coff.sections for r in sec.relocs):
        return False
    auxiliary = obj.records[definition.index + 1]
    if (struct.unpack_from("<IHH", auxiliary) != (len(section.data), 0, 0)
            or auxiliary[14] != (COMDAT_ANY if comdat else 0)):
        return False
    if comdat:
        obj.headers[section.number - 1][9] &= ~SCN_LNK_COMDAT
        auxiliary[14] = 0
    struct.pack_into("<I", auxiliary, 0, len(payload))
    obj.data[section.number - 1] = payload
    return True


def share(objects, entry, starts, read_retail):
    source, alias, dest, existing, va, consumer, function, addresses, comdat = entry
    donor, owner, caller = (objects[name] for name in (source, dest, consumer))
    old = read_scalar(donor, alias, 4, va, read_retail)
    keep = read_scalar(owner, existing, 4, va, read_retail)
    if old is None or keep is None or alias in owner.externals:
        return False
    removed, section, _ = old
    retained, _, _ = keep
    sites = {verified_operand(caller, function, a, va, alias, starts, read_retail) for a in addresses}
    if None in sites or len(sites) != len(addresses) or incoming(caller, alias) != sites:
        return False
    if (len(section.data) != removed.value + 4 or comdat and removed.value != 0
            or any(s.value >= removed.value and s.index != removed.index and s.name != section.name
                   for s in donor.coff.symbols if s.section == section.number)):
        return False
    if not resize_readonly(donor, section, section.data[:removed.value], comdat):
        return False
    struct.pack_into("<Ih", donor.records[removed.index], 8, 0, 0)
    owner.add_symbol(alias, retained.value, retained.section, 0, CLASS_EXTERNAL)
    return True


def separate(mapgen, starts, read_retail):
    sections = [s for s in mapgen.coff.sections if s.name == ".rdata" and s.data and not s.flags & SCN_LNK_COMDAT]
    if len(sections) != 1:
        return False
    section, = sections
    if len(section.data) != 368:
        return False
    payload = bytearray(section.data)
    for function, address, va, old, new in MAPGEN_LITERALS:
        existing = read_scalar(mapgen, old, 8, va, read_retail)
        site = verified_operand(mapgen, function, address, va, old, starts, read_retail)
        if existing is None or site is None or any(s.name == new for s in mapgen.coff.symbols):
            return False
        _, _, data = existing
        number, rank = site
        index = mapgen.add_symbol(new, len(payload), section.number, 0, CLASS_STATIC)
        offset, _, kind = mapgen.relocations[number - 1][rank]
        mapgen.relocations[number - 1][rank] = (offset, index, kind)
        payload.extend(data)
    return resize_readonly(mapgen, section, payload, False)


def compatible_owners(paths, selected):
    """Check that later objects cannot supply or silently reuse a retired copy."""
    positions = {path: i for i, path in enumerate(paths)}
    for path in paths:
        raw = path.read_bytes()
        for source, alias, dest, existing, _, consumer, *_ in SHARED:
            check_alias = path not in (selected[source], selected[consumer]) and alias.encode() + b"\0" in raw
            check_owner = positions[path] < positions[selected[dest]] and existing.encode() + b"\0" in raw
            if not (check_alias or check_owner):
                continue
            obj = CoffObject(raw)
            if check_alias:
                if any(s.name == alias and s.section > 0 for s in obj.symbols):
                    return False
                if any(obj.by_index[r.symbol].name == alias for sec in obj.sections
                       if not sec.name.startswith(".debug$") for r in sec.relocs):
                    return False
            if check_owner and any(s.name == existing and s.section > 0 for s in obj.symbols):
                return False
    return True


def stage(paths, out, rows, read_retail):
    if read_retail is None:
        return paths
    required = {name for entry in SHARED for name in (entry[0], entry[2], entry[5])} | {"mapgen.obj"}
    found = {p.name: p for p in paths if p.name in required}
    if found.keys() != required or sum(p.name in required for p in paths) != len(required):
        return paths
    if not compatible_owners(paths, found):
        return paths
    starts = {row["symbol"]: row["address"] for row in rows}
    objects = {name: Object(p.read_bytes()) for name, p in found.items()}
    if not all(share(objects, entry, starts, read_retail) for entry in SHARED):
        return paths
    if not separate(objects["mapgen.obj"], starts, read_retail):
        return paths
    directory = out / "retail-readonly-literals"
    directory.mkdir(exist_ok=True)
    changed = {name for entry in SHARED for name in (entry[0], entry[2])} | {"mapgen.obj"}
    for name in changed:
        (directory / name).write_bytes(objects[name].build())
    return [directory / p.name if p.name in changed else p for p in paths]
