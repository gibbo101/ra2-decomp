# SPDX-License-Identifier: MIT
"""Apply the verified retail order and alignment of assembly contributions."""

from collections import Counter
from pathlib import Path
import struct

from coff import CoffObject
from coffgen import (CLASS_EXTERNAL, CLASS_STATIC, REL_DIR32, SCN_CNT_INITIALIZED_DATA,
                     SCN_LNK_COMDAT, read_symbols, section_alignment,
                     set_alignment, set_section_names, truncate_section)
from hybrid import Retail
from implib import _Names, _coff, _sym
import paths


TAIL_ALIGNMENT = (
    ("_Clip_Rect", 16), ("_Detect_MMX_Availability", 1),
    ("_Iso_Blit_Asm1", 16), ("_General_sosCODECInitStream", 16),
    ("_Asm_Ripple_Deform_Points", 16), ("_sosCODECInitStream", 16),
    ("_ASM_UnVQ1_C1_TABLE", 16), ("_ASM_UnVQ_4x2", 16),
    ("_VQA_sosCODECInitStream", 16), ("_OLD_VQA_LCW_Uncompress", 16),
    ("_Adjust_Color_565", 512), ("_MMX_Brighten_Color_565", 128),
)
TRAILING_ASSEMBLER_FILL = {
    "_Adjust_Color_565": ("_Brighten_Color_555", bytes.fromhex("8da424000000008da424000000008d642400")),
    "_MMX_Brighten_Color_565": ("_MMX_Brighten_Color_655", bytes.fromhex("8da42400000000")),
}

# The archived buffers are adjacent. Retail code points four bytes farther
# into the contribution for LineBuffer, and those intervening bytes are zero.
BUFFER_START = 0x00877D20
LINE_BUFFER_OFFSETS = {"TopLine": (0, 0), "BottomLine": (2560, 2560), "LineBuffer": (5120, 5124)}
VQA_TABLE_START = 0x00879B30
SOS_TABLE_START = 0x008759B0
GENERAL_SOS_TABLE_START = 0x008758C4
DEFORMATION_STATE_START = 0x008759A0
DEFORMATION_STATE = {"_DeformPointHeight": 0, "_DeformPointWidth": 4,
                     "_DeformPointXAdd": 8, "_DeformPointYAdd": 12}


def configure(data, groups):
    """Set the ordering suffix and alignment of each named code contribution."""
    obj = CoffObject(data)
    definitions = read_symbols(data)
    symbol_offset = struct.unpack_from("<I", data, 8)[0]
    result = bytearray(data)
    seen = set()
    for entry, old_name, new_name, alignment in groups:
        entries = [s for s in obj.symbols if s.name == entry and s.section > 0 and s.storage == CLASS_EXTERNAL]
        if len(entries) != 1 or entries[0].value != 0:
            raise ValueError(f"{entry} must start a unique WinASM code section")
        section = obj.sections[entries[0].section - 1]
        if section.name != old_name or not section.is_code or not section.data or section.number in seen:
            raise ValueError(f"{entry} is not the expected WinASM section {old_name}")
        seen.add(section.number)
        if new_name is not None:
            indices = [index for index, name, value, number, storage, aux in definitions
                       if (name, value, number, storage, aux) == (old_name, 0, section.number, CLASS_STATIC, 1)]
            if len(indices) != 1:
                raise ValueError(f"missing section definition for {entry}")
            result = bytearray(set_section_names(result, {section.number: new_name}))
            struct.pack_into("<8s", result, symbol_offset + 18 * indices[0], new_name.encode("ascii"))
        if alignment is not None:
            result = bytearray(set_alignment(result, section.number, alignment))
    return bytes(result)


def align_code(data, entry, address, alignment, read_retail, code_size=None, assembler_fill=b""):
    """Check the full input contribution before changing its alignment."""
    obj = CoffObject(data)
    symbol, = [s for s in obj.symbols if s.name == entry and s.section > 0
               and s.value == 0 and s.storage == CLASS_EXTERNAL]
    section = obj.sections[symbol.section - 1]
    if not section.is_code or address % alignment:
        raise ValueError(f"invalid alignment for {entry}")
    if code_size is None:
        code_size = len(section.data)
    expected = read_retail(address, len(section.data))
    body = bytearray(section.data)
    for item in section.relocs:
        if item.offset + 4 > code_size:
            raise ValueError(f"relocation covers fill after {entry}")
        body[item.offset:item.offset + 4] = expected[item.offset:item.offset + 4]
    if body[:code_size] != expected[:code_size]:
        raise ValueError(f"code extent differs from retail for {entry}")
    if code_size < len(body):
        if (body[code_size:] != assembler_fill or expected[code_size:] != b"\xcc" * len(assembler_fill)
                or any(s.section == section.number and s.value >= code_size for s in obj.symbols)):
            raise ValueError(f"unproved assembler fill after {entry}")
        # LINK supplies the retail INT3 fill before the next aligned group.
        data = truncate_section(data, section.number, code_size)
    return set_alignment(data, section.number, alignment)


def codec_storage(raw, read_retail, address, size):
    """Check the complete ordinary writable table before using it as a neighbour."""
    sections = [s for s in CoffObject(raw).sections if s.name == ".data" and s.data]
    if len(sections) != 1:
        return None
    section, = sections
    if (not section.flags & SCN_CNT_INITIALIZED_DATA or section.flags & SCN_LNK_COMDAT
            or section.relocs or len(section.data) != size
            or section.data != read_retail(address, size)):
        return None
    return section


def align_deformation_state(objects, following, out, read_retail):
    """Restore the checked boundary between the two SOS table contributions."""
    index = objects.index(following)
    if index < 2:
        return objects
    previous, path = objects[index - 2:index]
    if (previous.name, path.name) != ("olsosdec.obj", "smartdeform_.obj"):
        return objects
    end = GENERAL_SOS_TABLE_START + 210
    padding = DEFORMATION_STATE_START - end
    if (read_retail(end, padding) != bytes(padding)
            or codec_storage(previous.read_bytes(), read_retail, GENERAL_SOS_TABLE_START, 210) is None):
        return objects
    raw = path.read_bytes()
    block = codec_storage(raw, read_retail, DEFORMATION_STATE_START, SOS_TABLE_START - DEFORMATION_STATE_START)
    if block is None or section_alignment(raw, block.number) != 4:
        return objects
    symbols = {name: value for _, name, value, sec, storage, aux in read_symbols(raw)
               if sec == block.number and storage == CLASS_EXTERNAL and not aux}
    if symbols != DEFORMATION_STATE:
        return objects
    # The complete General SOS tables end at 0x00875996. LINK supplies the
    # ten zero bytes to the 16-byte boundary before these assembled fields.
    target = out / path.name
    target.write_bytes(set_alignment(raw, block.number, 16))
    return [target if obj == path else obj for obj in objects]


def move_line_buffers(objects, source, out, read_retail):
    """Place WinASM's assembled line buffers between the two SOS decoder tables."""
    neighbours = {name: [path for path in objects if path.name == name]
                  for name in ("soscodec.obj", "vqa_sos.obj")}
    if any(len(paths_for_name) != 1 for paths_for_name in neighbours.values()):
        return objects
    previous, following = (paths_for_name[0] for paths_for_name in neighbours.values())
    position = objects.index(following)
    if not objects.index(previous) < position < objects.index(source):
        return objects

    raw = source.read_bytes()
    obj = CoffObject(raw)
    sections = [s for s in obj.sections if s.name == ".data" and s.data]
    if len(sections) != 1:
        return objects
    block, = sections
    if (not block.flags & SCN_CNT_INITIALIZED_DATA or block.flags & SCN_LNK_COMDAT
            or block.relocs or block.data != bytes(7680)
            or section_alignment(raw, block.number) != 16):
        return objects

    records = [r for r in read_symbols(raw) if r[3] == block.number]
    definitions = {index: name for index, name, value, _, storage, auxiliary in records
                   if name in LINE_BUFFER_OFFSETS and value == LINE_BUFFER_OFFSETS[name][0]
                   and storage == CLASS_STATIC and not auxiliary}
    if (len(records) != 4 or len(definitions) != 3 or set(definitions.values()) != set(LINE_BUFFER_OFFSETS)
            or any(obj.by_index[index].type for index in definitions)
            or sum(r[1] == ".data" and r[2] == 0 and r[4:] == (CLASS_STATIC, 1) for r in records) != 1):
        return objects

    entries = [s for s in obj.symbols if s.name == "_Asm_Interpolate"
               and s.value == 0 and s.section > 0 and s.storage == CLASS_EXTERNAL]
    if len(entries) != 1:
        return objects
    section = obj.sections[entries[0].section - 1]
    if not section.is_code or section.name != ".text$mycode":
        return objects
    retail_code = read_retail(0x007E0001, len(section.data))
    uses = Counter()
    for current in obj.sections:
        for reloc in current.relocs:
            if obj.by_index[reloc.symbol].section != block.number:
                continue
            name = definitions.get(reloc.symbol)
            if current is not section or reloc.type != REL_DIR32 or name is None:
                return objects
            if section.data[reloc.offset:reloc.offset + 4] != bytes(4):
                return objects
            if struct.unpack_from("<I", retail_code, reloc.offset)[0] != BUFFER_START + LINE_BUFFER_OFFSETS[name][1]:
                return objects
            uses[name] += 1
    if uses != {"TopLine": 1, "BottomLine": 1, "LineBuffer": 4}:
        return objects

    if codec_storage(previous.read_bytes(), read_retail, SOS_TABLE_START, 9060) is None:
        return objects
    audio = following.read_bytes()
    successor = codec_storage(audio, read_retail, VQA_TABLE_START, 9056)
    codec_end = SOS_TABLE_START + 9060
    if successor is None or read_retail(codec_end, VQA_TABLE_START - codec_end) != bytes(VQA_TABLE_START - codec_end):
        return objects

    directory = out / "winasm-storage"
    directory.mkdir(exist_ok=True)
    names = _Names()
    symbol_offset = struct.unpack_from("<I", raw, 8)[0]
    adjusted = bytearray(truncate_section(raw, block.number, 0))
    exports = []
    for index, name in definitions.items():
        # Leave all relocation records intact and resolve the three local labels
        # as externals supplied by the new data-only contribution.
        struct.pack_into("<IhHBB", adjusted, symbol_offset + 18 * index + 8, 0, 0, 0, CLASS_EXTERNAL, 0)
        exports.append(_sym(names, name, LINE_BUFFER_OFFSETS[name][1], 1, CLASS_EXTERNAL))
    winasm = directory / source.name
    winasm.write_bytes(adjusted)
    vqa = directory / following.name
    vqa.write_bytes(set_alignment(audio, successor.number, 16))
    buffers = directory / "winasm-data.obj"
    buffers.write_bytes(_coff([(".data", block.flags, block.data + bytes(4), [])], exports, bytes(names.table)))
    objects = align_deformation_state(objects, previous, directory, read_retail)
    result = [winasm if path == source else vqa if path == following else path for path in objects]
    result.insert(position, buffers)
    return result


def stage(objects, objdir, out, rows):
    """Keep assembly contributions at retail alignments and preserve their code."""
    staged = {}
    selected = {obj for obj in objects}
    catalogue = {row["symbol"]: row for row in rows if row["source"].endswith(".asm")}
    retail = Retail(paths.RETAIL) if paths.RETAIL.is_file() else None
    if retail is not None:
        for entry, alignment in TAIL_ALIGNMENT:
            row = catalogue.get(entry)
            if row is None:
                continue
            path = objdir / Path(row["source"]).with_suffix(".obj")
            if path not in selected:
                continue
            code_size, assembler_fill = None, b""
            if entry in TRAILING_ASSEMBLER_FILL:
                last_name, assembler_fill = TRAILING_ASSEMBLER_FILL[entry]
                last = catalogue[last_name]
                code_size = last["address"] + last["size"] - row["address"]
            data = staged[path] if path in staged else path.read_bytes()
            staged[path] = align_code(data, entry, row["address"], alignment, retail.fill, code_size, assembler_fill)

    archive = objdir / "src/winasm.obj"
    reconstruction = objdir / "src/ra2asm/winasm.obj"

    # LINK sorts .text$ contributions by suffix before joining them into .text.
    # Keep the MMX group and reconstructed voxel code in their existing family;
    # the unused voxel routines and Int3 are the last two groups before mycode.
    # The rebuilt voxel group starts on a 64-byte boundary. Int3 ends at the
    # very next byte, where the byte-aligned interpolation group begins.
    groups = {
        archive: (
            ("_Draw_Voxel_Regular_UNUSED_ASM", ".text$mmx", ".text$mn", None),
            ("__Int3", ".text$mmx", ".text$mo", 16),
            ("_Asm_Interpolate", ".text$mycode", None, 1),
        ),
        reconstruction: (("_Draw_Voxel_Regular_Normals_ASM", ".text$mmx", None, 64),),
    }
    if archive in selected and reconstruction in selected:
        for path, layout in groups.items():
            data = staged[path] if path in staged else path.read_bytes()
            staged[path] = configure(data, layout)
    outputs = {}
    for path, data in staged.items():
        target = out / "ordered-asm" / path.relative_to(objdir)
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        outputs[path] = target
    ordered = [outputs.get(path, path) for path in objects]
    if retail is not None and archive in outputs:
        ordered = move_line_buffers(ordered, outputs[archive], out, retail.fill)
    return ordered
