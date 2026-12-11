# SPDX-License-Identifier: MIT
"""Apply the verified retail order and alignment of assembly contributions."""

from pathlib import Path
import struct

from coff import CoffObject
from coffgen import (CLASS_EXTERNAL, CLASS_STATIC, read_symbols, set_alignment, set_section_names,
                     truncate_section)
from hybrid import Retail
import paths


TAIL_ALIGNMENT = (
    ("_Clip_Rect", 16), ("_Detect_MMX_Availability", 1),
    ("_Iso_Blit_Asm1", 16), ("_General_sosCODECInitStream", 16),
    ("_Asm_Ripple_Deform_Points", 16), ("_sosCODECInitStream", 16),
    ("_ASM_UnVQ1_C1_TABLE", 16), ("_ASM_UnVQ_4x2", 16),
    ("_VQA_sosCODECInitStream", 16), ("_OLD_VQA_LCW_Uncompress", 16),
    ("_Adjust_Color_565", 512),
)
WINASM_NOP_FILL = bytes.fromhex("8da424000000008da424000000008d642400")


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


def align_code(data, entry, address, alignment, read_retail, code_size=None):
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
        if (body[code_size:] != WINASM_NOP_FILL or expected[code_size:] != b"\xcc" * len(WINASM_NOP_FILL)
                or any(s.section == section.number and s.value >= code_size for s in obj.symbols)):
            raise ValueError(f"unproved assembler fill after {entry}")
        # LINK supplies the retail INT3 fill before the next aligned group.
        data = truncate_section(data, section.number, code_size)
    return set_alignment(data, section.number, alignment)


def stage(objects, objdir, out, rows):
    """Keep assembly contributions at retail alignments and preserve their code."""
    staged = {}
    selected = {obj for obj in objects}
    catalogue = {row["symbol"]: row for row in rows if row["source"].endswith(".asm")}
    if paths.RETAIL.is_file():
        retail = Retail(paths.RETAIL)
        for entry, alignment in TAIL_ALIGNMENT:
            row = catalogue.get(entry)
            if row is None:
                continue
            path = objdir / Path(row["source"]).with_suffix(".obj")
            if path not in selected:
                continue
            code_size = None
            if entry == "_Adjust_Color_565":
                last = catalogue["_Brighten_Color_555"]
                code_size = last["address"] + last["size"] - row["address"]
            data = staged[path] if path in staged else path.read_bytes()
            staged[path] = align_code(data, entry, row["address"], alignment, retail.fill, code_size)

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
    return [outputs.get(path, path) for path in objects]
