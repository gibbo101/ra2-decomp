# SPDX-License-Identifier: MIT
"""Keep audited native RTTI runs in their original order."""

from collections import defaultdict
import struct

import paths
from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import CLASS_STATIC, COMDAT_ANY, REL_DIR32, read_symbols, section_alignment
from hybrid import Retail
from native_comdats import code_signature, reorder


# Complete spans of type descriptors in the CD link. Some runs are already
# ordered in one compiler profile and need no staging there.
# Contribution start, payload end, next contribution, and its alignment.
READONLY_RUNS = {
    "display.obj": (0x007FFCCC, 0x007FFD4C, 0x007FFD4C, 4),
    "house.obj": (0x00802B74, 0x00802C04, 0x00802C04, 4),
    "init.obj": (0x00803858, 0x00804764, 0x00804768, 8),
}

RUNS = {
    "astar.obj": (0x00818868, 0x008188AD),
    "base.obj": (0x008188B8, 0x0081898B),
    "brain.obj": (0x00818C30, 0x00818C9D),
    "building.obj": (0x00818CF8, 0x00818D7C),
    "_astar2.obj": (0x00816880, 0x0081694A),
    "audbag.obj": (0x00815DE0, 0x00815E72),
    "abuffer.obj": (0x00817860, 0x008178A7),
    "convert.obj": (0x0081DC30, 0x0081F039),
    "cpoint.obj": (0x0081F5F8, 0x0081F7B1),
    "house.obj": (0x00824418, 0x00824714),
    "houstype.obj": (0x00825080, 0x00825285),
    "infatype.obj": (0x008257F8, 0x008258AC),
    "init.obj": (0x00826978, 0x00826F83),
    "loaddlg.obj": (0x00829E18, 0x00829E9F),
    "mschoice.obj": (0x00830380, 0x008304A4),
    "multiplayer.obj": (0x00830A28, 0x00830BC9),
    "netshare.obj": (0x008319C8, 0x00831A2E),
    "rules.obj": (0x00839EC8, 0x0083A0B9),
    "session.obj": (0x0083F530, 0x0083F606),
    "swizzle.obj": (0x00842718, 0x008427CA),
    "wdtmap.obj": (0x008487C0, 0x008489C0),
    "wdtnet.obj": (0x00848BF8, 0x00848CA7),
    "xsurface.obj": (0x0084E6B8, 0x0084E734),
}

# These complete descriptor runs end at different offsets before ordering
# because the two profiles can emit a different last descriptor.
COMPILED_ENDS = {
    "astar.obj": (0x008188AE,),
    "base.obj": (0x00818990,),
    "brain.obj": (0x00818C99,),
    "building.obj": (0x00818D7E,),
    "convert.obj": (0x0081F040,),
    "infatype.obj": (0x008258B0,),
    "multiplayer.obj": (0x00830BCC, 0x00830BD0),
    "netshare.obj": (0x00831A2D,),
}


def descriptors(raw, obj):
    """Find ordinary type descriptors with one relocation to type_info."""
    table, = struct.unpack_from("<I", raw, 8)
    any_sections = {
        number for index, name, value, number, storage, auxiliary in read_symbols(raw)
        if number > 0 and name == ".data" and value == 0 and storage == CLASS_STATIC
        and auxiliary == 1 and raw[table + 18 * index + 32] == COMDAT_ANY
    }
    result = {}
    for symbol in obj.symbols:
        if (symbol.storage != STORAGE_EXTERNAL or symbol.value != 0 or symbol.section not in any_sections
                or not symbol.name.startswith("??_R0")):
            continue
        section = obj.sections[symbol.section - 1]
        if section.data[:4] != bytes(4) or len(section.relocs) != 1:
            continue
        fixup, = section.relocs
        if (fixup.offset, fixup.type, obj.by_index[fixup.symbol].name) != (0, REL_DIR32, "??_7type_info@@6B@"):
            continue
        result[symbol.name] = section
    return result



def verified_string_tail(raw, sections, compiled, retail, boundary, read_retail):
    """Verify an unchanged string run absorbs the difference in its final alignment."""
    for section in sections:
        if section.name != ".data" or not section.data:
            continue
        alignment = section_alignment(raw, section.number)
        next_retail = (retail + alignment - 1) & ~(alignment - 1)
        next_compiled = (compiled + alignment - 1) & ~(alignment - 1)
        if read_retail(retail, next_retail - retail) != bytes(next_retail - retail):
            return False
        if next_retail >= boundary:
            return next_retail == next_compiled == boundary
        size = len(section.data)
        if section.relocs or next_retail + size > boundary or section.data != read_retail(next_retail, size):
            return False
        compiled = next_compiled + size
        retail = next_retail + size
    return False

def verified_order(raw, obj, original, earlier, start, end, read_retail, *,
                   following_alignment=1, trailing_strings=None, compiled_ends=()):
    """Require the full retail extent and no intervening selected data contribution."""
    position = start
    order = []
    pointer = read_retail(start, 4)
    while position < end:
        body = read_retail(position, end - position)
        name_end = body.find(b"\0", 8)
        if name_end < 0 or body[:4] != pointer or body[4:8] != bytes(4) or body[8:10] != b".?":
            return []
        name = "??_R0" + body[9:name_end].decode("latin-1") + "@8"
        section = original.get(name)
        if section is None or name in earlier or section.data[4:] != body[4:name_end + 1]:
            return []
        alignment = section_alignment(raw, section.number)
        if position % alignment:
            return []
        order.append(section)
        position += name_end + 1
        if position < end:
            rounded = (position + 7) & ~7
            if rounded > end or read_retail(position, rounded - position) != bytes(rounded - position):
                return []
            position = rounded
    numbers = [section.number for section in order]
    if len(set(numbers)) != len(numbers) or numbers == sorted(numbers):
        return []
    folded = {section.number for name, section in original.items()
              if earlier.get(name) == section.data}
    if any(section.name == ".data" and section.number not in numbers and section.number not in folded
           for section in obj.sections[min(numbers) - 1:max(numbers)]):
        return []
    # Require either an audited input extent or the same aligned boundary in
    # both orders.
    cursor = start
    for section in sorted(order, key=lambda section: section.number):
        alignment = section_alignment(raw, section.number)
        cursor = ((cursor + alignment - 1) & ~(alignment - 1)) + len(section.data)
    if cursor in compiled_ends:
        return numbers
    if cursor != end and trailing_strings is not None:
        if not verified_string_tail(raw, obj.sections[max(numbers):], cursor, end, trailing_strings, read_retail):
            return []
    elif cursor != end:
        boundary = (end + following_alignment - 1) & ~(following_alignment - 1)
        linked_boundary = (cursor + following_alignment - 1) & ~(following_alignment - 1)
        if linked_boundary != boundary or read_retail(end, boundary - end) != bytes(boundary - end):
            return []
        if any(section.name == ".data" and section.data and section.number not in folded
               for section in obj.sections[max(numbers):]):
            return []
    return numbers



def next_descriptor_alignment(path, earlier):
    """Read the first writable contribution of the object following AStar."""
    if path.name != "_command.obj":
        return 1
    symbol = "??_R0?AV?$VectorClass@PBVCommandClass@@@@@8"
    if symbol in earlier:
        return 1
    raw = path.read_bytes()
    obj = CoffObject(raw)
    first = next((section for section in obj.sections if section.name == ".data" and section.data), None)
    if first is None or descriptors(raw, obj).get(symbol) != first:
        return 1
    return section_alignment(raw, first.number)


def readonly_symbols(obj):
    return {s.name: obj.sections[s.section - 1] for s in obj.symbols
            if s.section > 0 and s.value == 0 and s.storage == STORAGE_EXTERNAL
            and s.name.startswith(("??_R1", "??_R2", "??_R3", "??_R4"))
            and obj.sections[s.section - 1].name == ".rdata$r"}


def readonly_order(raw, obj, placement, earlier, read_retail, owner):
    """Verify one complete RTTI run and the identity of every pointer."""
    start, end, following, following_alignment = READONLY_RUNS[owner]
    selected = []
    anchors = defaultdict(set)
    for section, va, size, name, kind, compiled_in in placement["symbols"]:
        anchors[name].add(va)
        if section == ".rdata" and start <= va < end:
            if kind != "rtti" or compiled_in != owner:
                return []
            selected.append((va, size, name))
    if not selected:
        return []

    symbol_table, = struct.unpack_from("<I", raw, 8)
    plain = {n for i, name, value, n, storage, auxiliary in read_symbols(raw)
             if n > 0 and name == ".rdata$r" and value == 0 and storage == CLASS_STATIC
             and auxiliary == 1 and raw[symbol_table + 18 * i + 32] == COMDAT_ANY}
    original = readonly_symbols(obj)
    order = []
    cursor = start
    for va, size, name in sorted(selected):
        section = original.get(name)
        if (section is None or section.number not in plain or name in earlier
                or len(section.data) != size):
            return []
        alignment = section_alignment(raw, section.number)
        if (va != ((cursor + alignment - 1) & -alignment)
                or read_retail(cursor, va - cursor) != bytes(va - cursor)):
            return []
        actual = bytearray(section.data)
        expected = read_retail(va, size)
        for rel in section.relocs:
            if rel.type != REL_DIR32 or rel.offset + 4 > size:
                return []
            target = obj.by_index[rel.symbol]
            value, = struct.unpack_from("<I", expected, rel.offset)
            addend, = struct.unpack_from("<I", actual, rel.offset)
            if value - addend not in anchors[target.name]:
                return []
            struct.pack_into("<I", actual, rel.offset, value)
        if actual != expected:
            return []
        order.append(section.number)
        cursor = va + size

    chosen = set(order)
    if cursor != end or len(chosen) != len(order) or order == sorted(order):
        return []
    copies = {section.number for name, section in original.items()
              if earlier.get(name) is not None and code_signature(obj, section) == earlier[name]}
    if any(section.name == ".rdata$r" and section.data and section.number not in chosen | copies
           for section in obj.sections[min(order) - 1:max(order)]):
        return []
    compiled = start
    for number in sorted(order):
        section = obj.sections[number - 1]
        alignment = section_alignment(raw, number)
        compiled = ((compiled + alignment - 1) & -alignment) + len(section.data)
    aligned_end = (compiled + following_alignment - 1) & -following_alignment
    if aligned_end != following or read_retail(cursor, following - cursor) != bytes(following - cursor):
        return []
    return order


def stage(objects, out, placement=None):
    """Write staged object copies and preserve the link's first COMDAT definitions."""
    if not paths.RETAIL.is_file():
        return objects
    retail = Retail(paths.RETAIL)
    earlier = {}
    readonly_earlier = {} if placement else None
    staged = []
    for i, path in enumerate(objects):
        raw = path.read_bytes()
        if b"??_R0" in raw:
            obj = CoffObject(raw)
            found = descriptors(raw, obj)
            if readonly_earlier is not None and path.name in READONLY_RUNS:
                group = readonly_order(raw, obj, placement, readonly_earlier, retail.fill, path.name)
                if path.name == "init.obj":
                    readonly_earlier = None
                if group:
                    changed = reorder(raw, obj, [group])
                    if changed != raw:
                        path = out / "ordered-rtti" / path.name
                        path.parent.mkdir(parents=True, exist_ok=True)
                        path.write_bytes(changed)
                        raw, obj = changed, CoffObject(changed)
                        found = descriptors(raw, obj)
            if readonly_earlier is not None:
                for name, section in readonly_symbols(obj).items():
                    readonly_earlier.setdefault(name, code_signature(obj, section))
            if path.name in RUNS:
                alignment = 1
                if path.name == "_astar2.obj" and i + 1 < len(objects):
                    alignment = next_descriptor_alignment(objects[i + 1], earlier)
                tail = 0x008270B0 if path.name == "init.obj" else None
                group = verified_order(raw, obj, found, earlier, *RUNS[path.name], retail.fill,
                                       following_alignment=alignment, trailing_strings=tail,
                                       compiled_ends=COMPILED_ENDS.get(path.name, ()))
                if group:
                    changed = reorder(raw, obj, [group])
                    if changed != raw:
                        path = out / "ordered-rtti" / path.name
                        path.parent.mkdir(parents=True, exist_ok=True)
                        path.write_bytes(changed)
            for name, section in found.items():
                earlier.setdefault(name, section.data)
        staged.append(path)
    return staged
