# SPDX-License-Identifier: MIT
"""Order the WinASM code groups for a retail-order native link."""

import struct

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, read_symbols, set_alignment, set_section_names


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


def stage(objects, objdir, out):
    """Keep the voxel blocks after the MMX block and before the interpolation code."""
    archive = objdir / "src/winasm.obj"
    reconstruction = objdir / "src/ra2asm/winasm.obj"
    if archive not in objects or reconstruction not in objects:
        return objects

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
    staged = {}
    for path, layout in groups.items():
        data = configure(path.read_bytes(), layout)
        target = out / "ordered-asm" / path.relative_to(objdir)
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        staged[path] = target
    return [staged.get(path, path) for path in objects]
