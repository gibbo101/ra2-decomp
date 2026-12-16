# SPDX-License-Identifier: MIT
"""Keep the Base INI pointer, Building descriptor order and Cell strings together."""
import struct

from coffgen import CLASS_STATIC, REL_DIR32, section_alignment
from native_cell_layout import cell
from native_comdats import reorder
from native_rtti import descriptors, verified_order
from native_rules_data import section_by_name, section_symbols
from place_reconstructed import Object


INI_NAME = "?INI_NAME@BaseClass@@2QBDB"
LITERAL = "??_C@_04FCAC@Base?$AA@"
DIRECTION = "_?_dir_adjust@?GI@??Draw_Extras@BuildingClass@@UAEXAAVPoint2D@@AAV?$TRect@H@@@Z@4HA"
VISIBLE = "_?_make_visible@?GI@??Draw_Extras@BuildingClass@@UAEXAAVPoint2D@@AAV?$TRect@H@@@Z@4_NA"
BITS = "_?_facing_bits@?7??Update_Laser_Fence_Connections@BuildingClass@@QAEXH@Z@4PAHA"


def has_name(raw, read):
    obj = Object(raw)
    name = obj.externals[INI_NAME]
    text = obj.externals[LITERAL]
    if name.section <= 0 or text.section <= 0:
        return False
    data = obj.coff.sections[name.section - 1]
    literal = obj.coff.sections[text.section - 1]
    return (data.name == ".rdata" and name.value == 16 and text.value == 0
            and data.data == read(0x007E3868, 16) + bytes(4)
            and [(r.offset, r.symbol, r.type) for r in data.relocs] == [(16, text.index, REL_DIR32)]
            and literal.name == ".data" and literal.data == b"Base\0" and not literal.relocs
            and read(0x007E3878, 4) == struct.pack("<I", 0x008188B0)
            and read(0x008188B0, 8) == literal.data + bytes(3))


def controls(obj, read):
    """The laser-fence loop compares the address just past its four masks."""
    section = section_by_name(obj, ".data")
    data = section.data
    ordered = data[8:24] + data[:8] + data[24:]
    symbols = [s for s in section_symbols(obj, section).values() if s.value < 24]
    if (section.flags != 0xC0400040 or len(data) != 72 or section.relocs
            or len(symbols) != 3 or any(s.storage != CLASS_STATIC or s.type or obj.extents[s.index] for s in symbols)
            or {s.name: s.value for s in symbols} != {DIRECTION: 0, VISIBLE: 4, BITS: 8}
            or ordered[:24] != struct.pack("<6I", 1, 2, 4, 8, 28, 1)
            or ordered != read(0x00818CA0, 72)):
        raise ValueError("unexpected Building controls")
    refs = {s.index: [] for s in symbols}
    definition = obj.section_definition(section)
    for user in obj.coff.sections:
        for r in user.relocs:
            if r.symbol == definition.index:
                raise ValueError("reference to the whole Building block")
            if r.symbol not in refs or user.name.startswith(".debug$"):
                continue
            if not user.is_code or r.type != REL_DIR32 or r.offset + 4 > len(user.data):
                raise ValueError("unexpected Building data reference")
            refs[r.symbol].append(struct.unpack_from("<I", user.data, r.offset)[0])
    if {s.name: sorted(refs[s.index]) for s in symbols} != {DIRECTION: [0], VISIBLE: [0, 0], BITS: [0, 16]}:
        raise ValueError("unexpected Building control addend")
    obj.data[section.number - 1] = ordered
    for s in symbols:
        struct.pack_into("<I", obj.records[s.index], 8, 0 if s.name == BITS else s.value + 16)


def building(raw, read):
    obj = Object(raw)
    controls(obj, read)
    # The two vector descriptors precede BuildingClass in the CD. The
    # following underscore ends just before the next aligned descriptor.
    found = descriptors(raw, obj.coff)
    group = verified_order(raw, obj.coff, found, {}, 0x00818CF8, 0x00818D7C, read,
                           compiled_ends=(0x00818D7E,), accept_ordered=True)
    if len(group) != 3 or sorted(group) not in (group, group[-1:] + group[:2]):
        raise ValueError("unexpected Building descriptor order")
    following = next((s for s in obj.coff.sections[max(group):] if s.name == ".data" and s.data), None)
    if (following is None or following.data != b"_\0" or following.relocs
            or section_alignment(raw, following.number) != 4 or read(0x00818D7C, 4) != b"_\0\0\0"):
        raise ValueError("unexpected Building descriptor boundary")
    # Controls still need relocating when VC6 already emits the retail descriptor order.
    return obj.build() if group == sorted(group) else reorder(obj.build(), obj.coff, [group])


def stage(objects, out, rows, read):
    inputs = [p for p in objects if p.name in ("base.obj", "building.obj", "cell.obj")]
    if read is None or [p.name for p in inputs] != ["base.obj", "building.obj", "cell.obj"]:
        return objects
    base, structures, cells = inputs
    try:
        if not has_name(base.read_bytes(), read):
            return objects
        starts = {r["symbol"]: r["address"] for r in rows}
        changes = {structures: building(structures.read_bytes(), read),
                   cells: cell(cells.read_bytes(), starts, read)}
    except (KeyError, ValueError):
        return objects
    folder = out / "native-base"
    folder.mkdir(parents=True, exist_ok=True)
    for path, raw in changes.items():
        (folder / path.name).write_bytes(raw)
    return [folder / path.name if path in changes else path for path in objects]
