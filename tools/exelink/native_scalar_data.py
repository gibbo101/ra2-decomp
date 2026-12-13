"""Restore the retail Anim constants and coalesce the map generator's scale."""
import struct

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, REL_DIR32, SCN_LNK_NRELOC_OVFL
from coffgen import read_symbols, rename_symbols, truncate_section
from hybrid import Retail
from native_rules_data import replace_section
from place_reconstructed import Object
import paths


MIN_STAGE = "_?_min_stage@?1??Flaming_Guy_AI@AnimClass@@QAEXXZ@4HB"
SCALE = "?RMGRandomScale@@3NB"
LITERAL = "__real@8@3fdf8000000080000000"
DEBUG_RELOCS = {10, 11}  # SECTION and SECREL in CodeView symbol records.


def references(obj, index):
    return [(section, slot, reloc) for section in obj.sections
            for slot, reloc in enumerate(section.relocs) if reloc.symbol == index]


def symbol_offset(raw, index):
    return struct.unpack_from("<I", raw, 8)[0] + 18 * index + 8


def trim_anim(raw, retail):
    obj = CoffObject(raw)
    symbol, = [symbol for symbol in obj.symbols if symbol.name == MIN_STAGE]
    if (symbol.section <= 0 or symbol.storage != CLASS_STATIC or symbol.value != 28
            or references(obj, symbol.index)):
        raise ValueError("unexpected reference or storage for Anim's minimum stage")
    section = obj.sections[symbol.section - 1]
    if (section.name != ".rdata" or section.relocs
            or section.data != retail.fill(0x007E3308, 28) + bytes(4)
            or any(other.index != symbol.index and other.section == symbol.section
                   and other.value >= symbol.value for other in obj.symbols)):
        raise ValueError("unexpected Anim read-only contribution")
    data = bytearray(raw)
    # CodeView also emits storage for this unused zero. Preserve the symbol as
    # an absolute constant, and retain the three scalars present in the CD.
    struct.pack_into("<Ih", data, symbol_offset(raw, symbol.index), 0, -1)
    return truncate_section(data, section.number, symbol.value)


def debug_reference(section, reloc):
    return section.name == ".debug$S" and reloc.type in DEBUG_RELOCS


DISTANCE = "_?_distance_scale@?CH@??Create_Tiberium@MapGeneratorClass@@QAEXXZ@4NB"
HEIGHT_MAX = "_?_height_max@?1??Init_Map@MapGeneratorClass@@QAEX_N@Z@4QBHB"
STEP_WEIGHT = "_?_step_weight@?1??Get_Spread_Score@MapGeneratorClass@@QBENABVCell@@0H@Z@4MB"


def pack_mapgen(raw, retail):
    """Keep both float runs together so the distance scale fits without growing .rdata."""
    obj = Object(raw)
    scales = [s for s in obj.coff.symbols if s.name == DISTANCE]
    if len(scales) != 1 or scales[0].section <= 0 or scales[0].value != 256:
        return raw
    section = obj.coff.sections[scales[0].section - 1]
    data = section.data
    if (section.name != ".rdata" or section.flags != 0x40400040 or len(data) != 360
            or section.relocs or obj.lines[section.number - 1]):
        return raw
    definition = obj.section_definition(section)
    if any(r.symbol == definition.index for sec in obj.coff.sections for r in sec.relocs):
        return raw
    # VC6 pads both the waterfall/map-size tables and the three spread
    # weights to eight bytes. Verify every run before dropping either gap.
    runs = ((72, 188, 0x007ED630), (192, 200, 0x007ED990), (200, 224, 0x007ED740),
            (224, 236, 0x007ED764), (240, 256, 0x007ED790), (256, 264, 0x007ED7B0))
    if (data[188:192] + data[236:240] != bytes(8)
            or any(data[i:j] != retail.fill(va, j - i) for i, j, va in runs)):
        return raw
    symbols = [s for s in obj.coff.symbols if s.section == section.number and s.value >= 72]
    expected = [72, 76, 104, 132, 160, 192, 200, 208, 216, 224, 228, 232, *range(240, 345, 8)]
    names = {s.value: s.name for s in symbols}
    if (sorted(names) != expected or len(names) != len(symbols)
            or names[160] != HEIGHT_MAX or names[232] != STEP_WEIGHT):
        return raw
    for symbol in symbols:
        pos = symbol.value
        if pos < 192:
            continue
        if pos < 224:
            pos += 8
        elif pos < 240:
            pos -= 36
        else:
            pos -= 8
        struct.pack_into("<I", obj.records[symbol.index], 8, pos)
    replace_section(obj, section, data[:188] + data[224:236] + data[192:224] + data[240:], [])
    return obj.build()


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
    return pack_mapgen(bytes(data), retail)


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
    transforms = {"anim.obj": trim_anim, "mapgen.obj": redirect_scale, "random.obj": retire_scale}
    members = {path.name: path for path in objects if path.name in transforms}
    if members.keys() != transforms.keys() or not paths.RETAIL.is_file():
        return objects
    originals = {path.name: path.read_bytes() for path in members.values()}
    if MIN_STAGE.encode("ascii") not in originals["anim.obj"]:
        # The regular build does not emit the three Anim constants.
        return objects
    for path in objects:
        if path not in members.values():
            raw = path.read_bytes()
            if SCALE.encode("ascii") in raw and any(row[1] == SCALE for row in read_symbols(raw)):
                raise ValueError(f"unexpected reference to the scale in {path.name}")

    retail = Retail(paths.RETAIL)
    replacements = {name: transform(originals[name], retail) for name, transform in transforms.items()}
    directory = out / "retail-scalars"
    directory.mkdir(parents=True, exist_ok=True)
    for name, data in replacements.items():
        (directory / name).write_bytes(data)
    return [directory / path.name if path in members.values() else path for path in objects]
