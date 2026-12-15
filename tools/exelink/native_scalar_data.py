"""Coalesce the map generator's scale in the retail profile."""
import struct

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, REL_DIR32, SCN_LNK_NRELOC_OVFL
from coffgen import read_symbols, rename_symbols, truncate_section
from hybrid import Retail
import paths


FRAME_DIVISOR = "_?_frame_divisor@?1??Flaming_Guy_AI@AnimClass@@QAEXXZ@4HB"
SCALE = "?RMGRandomScale@@3NB"
LITERAL = "__real@8@3fdf8000000080000000"
DEBUG_RELOCS = {10, 11}  # SECTION and SECREL in CodeView symbol records.


def references(obj, index):
    return [(section, slot, reloc) for section in obj.sections
            for slot, reloc in enumerate(section.relocs) if reloc.symbol == index]


def symbol_offset(raw, index):
    return struct.unpack_from("<I", raw, 8)[0] + 18 * index + 8


def debug_reference(section, reloc):
    return section.name == ".debug$S" and reloc.type in DEBUG_RELOCS


def redirect_scale(raw, retail):
    obj = CoffObject(raw)
    scale, = [symbol for symbol in obj.symbols if symbol.name == SCALE]
    literal, = [symbol for symbol in obj.symbols if symbol.name == LITERAL]
    if (scale.section != 0 or scale.storage != CLASS_EXTERNAL
            or literal.section <= 0 or literal.value != 0 or literal.storage != CLASS_EXTERNAL):
        raise ValueError("unexpected MapGen scale or literal symbol")
    owned = obj.sections[literal.section - 1]
    if owned.name != ".rdata" or owned.relocs or owned.data != retail.fill(0x007ED898, 8):
        raise ValueError("MapGen scale literal differs from the CD")

    refs = references(obj, scale.index)
    code, = [(section, reloc) for section, _, reloc in refs if section.is_code]
    section, reloc = code
    operand = section.data[reloc.offset - 2:reloc.offset + 4]
    if (reloc.type != REL_DIR32 or operand != b"\xdc\x0d" + bytes(4)
            or any(not section.is_code and not debug_reference(section, reloc)
                   for section, _, reloc in refs)):
        raise ValueError("unexpected reference to the MapGen scale")

    data = bytearray(raw)
    for section, slot, reloc in refs:
        if section.flags & SCN_LNK_NRELOC_OVFL:
            raise ValueError("large COFF relocation table in MapGen")
        header = 20 + (section.number - 1) * 40
        table, = struct.unpack_from("<I", raw, header + 24)
        struct.pack_into("<I", data, table + slot * 10 + 4, literal.index)
    struct.pack_into("<IhHBB", data, symbol_offset(raw, scale.index), 0, 0, 0, CLASS_STATIC, 0)
    return bytes(data)


def retire_scale(raw, retail):
    obj = CoffObject(raw)
    scale, = [symbol for symbol in obj.symbols if symbol.name == SCALE]
    if scale.section <= 0 or scale.value != 0 or scale.storage != CLASS_EXTERNAL:
        raise ValueError("unexpected Random scale definition")
    section = obj.sections[scale.section - 1]
    definitions = [symbol for symbol in obj.symbols
                   if symbol.section == section.number and symbol.index != scale.index]
    if (section.name != ".rdata" or section.relocs or section.data != retail.fill(0x007ED898, 8)
            or len(definitions) != 1 or definitions[0].name != section.name
            or references(obj, definitions[0].index)):
        raise ValueError("Random scale does not own its contribution")
    refs = references(obj, scale.index)
    if any(not debug_reference(section, reloc) for section, _, reloc in refs):
        raise ValueError("unexpected reference to the Random scale")
    data = bytearray(raw)
    at = symbol_offset(raw, scale.index)
    if refs:
        # Keep the original debug record, with its SECTION/SECREL fixups
        # referring to the live definition used by MapGen.
        struct.pack_into("<Ih", data, at, 0, 0)
        data, count = rename_symbols(data, {SCALE: LITERAL}, retarget=False, undefined=True)
        if count != 1:
            raise ValueError("cannot redirect the Random scale debug symbol")
    else:
        struct.pack_into("<IhHBB", data, at, 0, 0, 0, CLASS_STATIC, 0)
    return truncate_section(data, section.number, 0)


def stage(objects, out):
    transforms = {"mapgen.obj": redirect_scale, "random.obj": retire_scale}
    members = {path.name: path for path in objects if path.name in transforms}
    if members.keys() != transforms.keys() or not paths.RETAIL.is_file():
        return objects
    anim = next((path for path in objects if path.name == "anim.obj"), None)
    if anim is None or FRAME_DIVISOR.encode("ascii") not in anim.read_bytes():
        # The regular build does not emit the three Anim constants.
        return objects
    for path in objects:
        if path not in members.values():
            raw = path.read_bytes()
            if SCALE.encode("ascii") in raw and any(row[1] == SCALE for row in read_symbols(raw)):
                raise ValueError(f"unexpected reference to the scale in {path.name}")

    retail = Retail(paths.RETAIL)
    replacements = {name: transform(members[name].read_bytes(), retail) for name, transform in transforms.items()}
    directory = out / "retail-scalars"
    directory.mkdir(parents=True, exist_ok=True)
    for name, data in replacements.items():
        (directory / name).write_bytes(data)
    return [directory / path.name if path in members.values() else path for path in objects]
