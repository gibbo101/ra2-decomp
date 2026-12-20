# SPDX-License-Identifier: MIT
"""Apply the verified retail order and alignment of assembly contributions."""

from pathlib import Path
import struct

from check import masm_fill
from coff import CoffObject
from coffgen import (CLASS_EXTERNAL, SCN_CNT_INITIALIZED_DATA,
                     SCN_LNK_COMDAT, read_symbols, section_alignment,
                     set_alignment, truncate_section)
from hybrid import Retail
from native_retire import split_assembly
from native_tables import space_tables
import paths


# Last routines and the ALIGN directives that follow them in src/winasm.asm.
COLOUR_ENDS = {
    "_Adjust_Color_565": ("_Brighten_Color_555", 128),
    "_MMX_Brighten_Color_565": ("_MMX_Brighten_Color_655", 8),
}

# The archived buffers are adjacent. Retail code points four bytes farther
# into the contribution for LineBuffer, and those intervening bytes are zero.
BUFFER_START = 0x00877D20
VQA_TABLE_START = 0x00879B30
SOS_TABLE_START = 0x008759B0
GENERAL_SOS_TABLE_START = 0x008758C4
DEFORMATION_STATE_START = 0x008759A0
DEFORMATION_STATE = {"_DeformPointHeight": 0, "_DeformPointWidth": 4,
                     "_DeformPointXAdd": 8, "_DeformPointYAdd": 12}


# retire() already cuts the archive where the rebuilt run starts and ends.
# The two unused voxel routines and Int3 resume the same MMX segment.
MMX_COLOUR = tuple(COLOUR_ENDS)
MMX_VOXEL = "_Draw_Voxel_Regular_Normals_ASM"
MMX_RESUME = "_Draw_Voxel_Regular_UNUSED_ASM"
MMX_ENTRIES = (*MMX_COLOUR, MMX_VOXEL, MMX_RESUME, "__Int3")


def split_voxel_tail(raw):
    """Preserve the archive's two runs without sorting or renaming sections."""
    obj = CoffObject(raw)
    runs = [s.number for s in obj.sections if s.name == ".text$mmx" and s.is_code and s.data]
    entries = [s for s in obj.symbols if s.section in runs and s.value == 0 and s.storage == CLASS_EXTERNAL]
    starts = {s.name: s.section for s in entries}
    expected = (*MMX_COLOUR, MMX_RESUME, "__Int3")
    if len(entries) != len(expected) or runs != [starts.get(name) for name in expected]:
        raise ValueError("unexpected MMX archive boundaries, rebuild src/winasm.asm")
    return split_assembly(raw, {n for n in runs if n >= starts[MMX_RESUME]})


def plain_code_alignments(objects, objdir, catalogue, read_retail):
    """Find paragraph gaps between consecutive archived .text contributions."""
    sources = {objdir / Path(row["source"]).with_suffix(".obj"): row["source"]
               for row in catalogue.values() if Path(row["source"]).parent == Path("src")}
    end = None
    for path in objects:
        if path not in sources:
            end = None
            continue
        raw = path.read_bytes()
        obj = CoffObject(raw)
        starts = {}
        for symbol in obj.symbols:
            row = catalogue.get(symbol.name)
            if (symbol.storage == CLASS_EXTERNAL and symbol.value == 0 and symbol.section > 0
                    and row and row["source"] == sources[path]):
                starts.setdefault(symbol.section, []).append(symbol.name)
        for section in obj.sections:
            if not section.is_code:
                continue
            names = starts.get(section.number, ())
            if not section.data or section.name != ".text" or len(names) != 1:
                end = None
                continue
            name, = names
            address = catalogue[name]["address"]
            alignment = section_alignment(raw, section.number)
            if (end is not None and address == ((end + 15) & ~15)
                    and ((end + alignment - 1) & -alignment) < address):
                if read_retail(end, address - end) != b"\xcc" * (address - end):
                    raise ValueError(f"unexpected code padding before {name}")
                yield name, 16
            end = address + len(section.data)


def align_code(data, entry, address, alignment, read_retail, code_size=None, fill_alignment=1):
    """Check the full input contribution before changing its alignment."""
    obj = CoffObject(data)
    symbol, = [s for s in obj.symbols if s.name == entry and s.section > 0
               and s.value == 0 and s.storage == CLASS_EXTERNAL]
    section = obj.sections[symbol.section - 1]
    assembled = section_alignment(data, section.number)
    if entry == "_OLD_VQA_LCW_Uncompress" and (section.name != ".text" or assembled != 2):
        raise ValueError("expected the split VQA code contribution")
    if entry == MMX_VOXEL and any(s.name == ".text" for s in obj.sections):
        raise ValueError("unexpected plain WinASM section, rebuild src/ra2asm/winasm.asm")
    if entry in MMX_ENTRIES and section.name != ".text$mmx":
        raise ValueError(f"expected a WinASM MMX contribution for {entry}")
    if entry == "_Asm_Interpolate" and section.name != ".text$mycode":
        raise ValueError("expected the WinASM interpolation group")
    if alignment is None:
        # Keep the alignment of split contributions. For page-aligned MASM
        # groups, retain the strongest alignment the retail address allows.
        alignment = assembled
        if assembled == 4096 and address % assembled:
            alignment = address & -address
    if not section.is_code or address % alignment:
        raise ValueError(f"invalid alignment for {entry}")
    if code_size is None:
        code_size = len(section.data)
    if not 0 < code_size <= len(section.data):
        raise ValueError(f"invalid code extent for {entry}")
    expected = read_retail(address, len(section.data))
    body = bytearray(section.data)
    for item in section.relocs:
        if item.offset + 4 > code_size:
            raise ValueError(f"relocation covers fill after {entry}")
        body[item.offset:item.offset + 4] = expected[item.offset:item.offset + 4]
    if body[:code_size] != expected[:code_size]:
        raise ValueError(f"code extent differs from retail for {entry}")
    if code_size < len(body):
        padding = len(body) - code_size
        if (padding != -code_size % fill_alignment or body[code_size:] != masm_fill(padding)
                or expected[code_size:] != b"\xcc" * padding
                or any(s.section == section.number and s.value >= code_size for s in obj.symbols)):
            raise ValueError(f"unproved assembler fill after {entry}")
        # LINK supplies the retail INT3 fill before the next aligned group.
        data = truncate_section(data, section.number, code_size)
    if alignment == assembled:
        return data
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


def object_bytes(path, staged):
    """Use any code edits already made to this object when checking its data."""
    return staged[path] if path in staged else path.read_bytes()


def align_deformation_state(objects, following, staged, read_retail):
    """Restore the checked boundary between the two SOS table contributions."""
    index = objects.index(following)
    if index < 2:
        return
    previous, path = objects[index - 2:index]
    if (previous.name, path.name) != ("olsosdec.obj", "smartdeform_.obj"):
        return
    end = GENERAL_SOS_TABLE_START + 210
    padding = DEFORMATION_STATE_START - end
    if (read_retail(end, padding) != bytes(padding)
            or codec_storage(object_bytes(previous, staged), read_retail, GENERAL_SOS_TABLE_START, 210) is None):
        return
    raw = object_bytes(path, staged)
    block = codec_storage(raw, read_retail, DEFORMATION_STATE_START, SOS_TABLE_START - DEFORMATION_STATE_START)
    if block is None or section_alignment(raw, block.number) != 4:
        return
    symbols = {name: value for _, name, value, sec, storage, aux in read_symbols(raw)
               if sec == block.number and storage == CLASS_EXTERNAL and not aux}
    if symbols != DEFORMATION_STATE:
        return
    # The complete General SOS tables end at 0x00875996. LINK supplies the
    # ten zero bytes to the 16-byte boundary before these assembled fields.
    staged[path] = set_alignment(raw, block.number, 16)


def move_line_buffers(objects, source, staged, read_retail, rows):
    """Place WinASM's assembled line buffers between the two SOS decoder tables."""
    neighbours = {name: [path for path in objects if path.name == name]
                  for name in ("soscodec.obj", "vqa_sos.obj")}
    if any(len(paths_for_name) != 1 for paths_for_name in neighbours.values()):
        return objects
    previous, following = (paths_for_name[0] for paths_for_name in neighbours.values())
    position = objects.index(following)
    if objects.count(source) != 1 or not objects.index(previous) < position < objects.index(source):
        return objects

    raw = staged[source]
    if any(s.data and s.is_code and not s.name.startswith(".text$") for s in CoffObject(raw).sections):
        return objects
    buffers = space_tables(raw, rows, read_retail, base=BUFFER_START, sizes=(2560,) * 3,
                           names=("TopLine", "BottomLine", "LineBuffer"), alignment=16,
                           uses={(0, 0): 1, (2560, 0): 1, (5120, 0): 4})
    if buffers is None:
        return objects

    if codec_storage(object_bytes(previous, staged), read_retail, SOS_TABLE_START, 9060) is None:
        return objects
    audio = object_bytes(following, staged)
    successor = codec_storage(audio, read_retail, VQA_TABLE_START, 9056)
    codec_end = SOS_TABLE_START + 9060
    if successor is None or read_retail(codec_end, VQA_TABLE_START - codec_end) != bytes(VQA_TABLE_START - codec_end):
        return objects

    # LINK orders WinASM's code by section suffix. Move its writable data
    # with the object so all three labels and all six references stay local.
    staged[source] = buffers
    staged[following] = set_alignment(audio, successor.number, 16)
    align_deformation_state(objects, previous, staged, read_retail)
    result = list(objects)
    result.remove(source)
    result.insert(position, source)
    return result


def stage(objects, objdir, out, rows):
    """Keep assembly contributions at retail alignments and preserve their code."""
    staged = {}
    selected = {obj for obj in objects}
    catalogue = {row["symbol"]: row for row in rows if row["source"].endswith(".asm")}
    retail = Retail(paths.RETAIL) if paths.RETAIL.is_file() else None
    alignments = tuple((entry, None) for entry in MMX_COLOUR)
    archive = objdir / "src/winasm.obj"
    voxel = objdir / "src/ra2asm/winasm.obj"
    have_mmx = retail is not None and archive in selected and voxel in selected
    if have_mmx:
        alignments += ((MMX_VOXEL, None), (MMX_RESUME, None), ("__Int3", 16), ("_Asm_Interpolate", None))
    if retail is not None:
        alignments += tuple(plain_code_alignments(objects, objdir, catalogue, retail.fill))
        for entry, alignment in alignments:
            row = catalogue.get(entry)
            if have_mmx and entry in MMX_ENTRIES:
                owner = voxel if entry == MMX_VOXEL else archive
                if row is None or objdir / Path(row["source"]).with_suffix(".obj") != owner:
                    raise ValueError(f"missing or misplaced MMX contribution for {entry}")
            if row is None:
                continue
            path = objdir / Path(row["source"]).with_suffix(".obj")
            if path not in selected:
                continue
            code_size, fill_alignment = None, 1
            if entry in COLOUR_ENDS:
                last_name, fill_alignment = COLOUR_ENDS[entry]
                last = catalogue[last_name]
                code_size = last["address"] + last["size"] - row["address"]
            data = object_bytes(path, staged)
            staged[path] = align_code(data, entry, row["address"], alignment, retail.fill,
                                      code_size, fill_alignment)

        if archive in staged:
            objects = move_line_buffers(objects, archive, staged, retail.fill, rows)

    if have_mmx:
        # Preserve the archive basename for the MAP file. Only the remaining
        # MMX code follows the reconstruction. The line buffers stay in place.
        tail = objdir / "src/voxel-tail/winasm.obj"
        staged[archive], staged[tail] = split_voxel_tail(staged[archive])
        objects = list(objects)
        objects.insert(objects.index(voxel) + 1, tail)

    outputs = {}
    for path, data in staged.items():
        target = out / "ordered-asm" / (path.relative_to(objdir) if path.is_relative_to(objdir) else path.name)
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        outputs[path] = target
    return [outputs.get(path, path) for path in objects]
