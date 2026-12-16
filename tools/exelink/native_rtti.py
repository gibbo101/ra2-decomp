# SPDX-License-Identifier: MIT
"""Keep audited native RTTI runs in their original order."""

from collections import defaultdict
import struct

import paths
from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import CLASS_STATIC, COMDAT_ANY, REL_DIR32, SCN_LNK_COMDAT, read_symbols, section_alignment
from hybrid import Retail
from native_comdats import code_signature, reorder


# Complete spans of type descriptors in the CD link. Some runs are already
# ordered in one compiler profile and need no staging there.
READONLY_RUNS = {
    "abstract.obj": (0x007FAF90, 0x007FB174, 0x007FB178, 8),
    "astar.obj": (0x007FBC30, 0x007FBD5C, 0x007FBD60, 8),
    "building.obj": (0x007FC248, 0x007FC56C, 0x007FC570, 8),
    "ccini.obj": (0x007FCC78, 0x007FCFDC, 0x007FCFE0, 8),
    "convert.obj": (0x007FD320, 0x007FF50C, 0x007FF510, 8),
    "coopcamp.obj": (0x007FF510, 0x007FF5DC, 0x007FF5DC, 4),
    "display.obj": (0x007FFC08, 0x007FFDCC, 0x007FFDD0, 8),
    "dropship.obj": (0x008000C0, 0x00800224, 0x00800228, 8),
    "fog.obj": (0x008006D0, 0x00800814, 0x00800818, 8),
    "house.obj": (0x00802808, 0x00802EB4, 0x00802EB8, 8),
    "houstype.obj": (0x00802EB8, 0x00803224, 0x00803228, 8),
    "init.obj": (0x00803858, 0x00804764, 0x00804768, 8),
    "isotype.obj": (0x00804A88, 0x00804C6C, 0x00804C70, 8),
    "loaddlg.obj": (0x00805320, 0x008053FC, 0x00805400, 8),
    "map.obj": (0x008054A0, 0x0080586C, 0x00805870, 8),
    "mpcoop.obj": (0x00806108, 0x0080631C, 0x00806320, 8),
    "mschoice.obj": (0x00806870, 0x00806BCC, 0x00806BCC, 4),
    "multiplayer.obj": (0x00806ED8, 0x0080725C, 0x0080725C, 4),
    "planmgr.obj": (0x00807DF0, 0x008080E4, 0x008080E8, 8),
    "rules.obj": (0x00808A18, 0x00808CCC, 0x00808CD0, 8),
    "waypoint.obj": (0x0080D430, 0x0080D60C, 0x0080D610, 8),
    "wdtcampaign.obj": (0x0080D660, 0x0080D884, 0x0080D888, 8),
    "wdtconflict.obj": (0x0080D8D0, 0x0080DBDC, 0x0080DBE0, 8),
    "wdtmap.obj": (0x0080DDC0, 0x0080DF3C, 0x0080DF40, 8),
    "wdtsel.obj": (0x0080E1A8, 0x0080E2CC, 0x0080E2D0, 8),
    "wonline.obj": (0x0080E768, 0x0080E92C, 0x0080E930, 8),
}

RUNS = {
    "astar.obj": (0x00818868, 0x008188AD),
    "base.obj": (0x008188B8, 0x0081898B),
    "building.obj": (0x00818CF8, 0x00818D7C),
    "ccini.obj": (0x0081C140, 0x0081C1C0),
    "convert.obj": (0x0081DC30, 0x0081F039),
    "coopcamp.obj": (0x0081F240, 0x0081F309),
    "dropship.obj": (0x008203A8, 0x00820491),
    "fog.obj": (0x00822438, 0x008224DB),
    "house.obj": (0x00824418, 0x00824714),
    "houstype.obj": (0x00825080, 0x00825285),
    "infatype.obj": (0x008257F8, 0x008258AC),
    "ini.obj": (0x00825A90, 0x00825B62),
    "init.obj": (0x00826978, 0x00826F83),
    "isotype.obj": (0x00829030, 0x00829137),
    "loaddlg.obj": (0x00829E18, 0x00829E9F),
    "map.obj": (0x0082AA88, 0x0082ACA7),
    "mpcoop.obj": (0x0082DF68, 0x0082DFD9),
    "mschoice.obj": (0x00830380, 0x008304A4),
    "multiplayer.obj": (0x00830A28, 0x00830BC9),
    "rules.obj": (0x00839EC8, 0x0083A0B9),
    "waypoint.obj": (0x00847F48, 0x00847FD0),
    "wdtcampaign.obj": (0x00847FE8, 0x0084819C),
    "wdtconflict.obj": (0x008484D0, 0x00848606),
    "wdtmap.obj": (0x008487C0, 0x008489C0),
    "wdtsel.obj": (0x00848F78, 0x00849056),
}

# These runs have the same extent after aligning the following contribution.
FOLLOWING_ALIGNMENTS = {
    "map.obj": 8,
    "mpcoop.obj": 4,
    "wdtcampaign.obj": 4,
    "wdtconflict.obj": 8,
}
STRING_BOUNDARIES = {
    "ccini.obj": 0x0081C1C0,
    "init.obj": 0x008270B0,
    "map.obj": 0x0082ACA8,
    "mpcoop.obj": 0x0082DFDC,
    "multiplayer.obj": 0x00830BCC,
    "wdtcampaign.obj": 0x0084819C,
    "wdtconflict.obj": 0x00848608,
}

# These complete descriptor runs end at different offsets before ordering
# because the two profiles can emit a different last descriptor.
COMPILED_ENDS = {
    # The reversed cursor descriptors put TargetZoom four bytes early.
    "wdtsel.obj": (0x00849054,),
    "astar.obj": (0x008188AE,),
    "base.obj": (0x00818990,),
    "building.obj": (0x00818D7E,),
    "coopcamp.obj": (0x0081F30F,),
    "convert.obj": (0x0081F040,),
    # DropShip aligns the next string at 0x00820494 in either order. INI's bracket strings move
    # back four bytes and the next aligned descriptor still starts at 0x00825B70.
    "dropship.obj": (0x00820494,),
    "fog.obj": (0x008224E0,),
    "house.obj": (0x00824717,),
    "ini.obj": (0x00825B68,),
    "isotype.obj": (0x00829135,),
    "infatype.obj": (0x008258B0,),
    "multiplayer.obj": (0x00830BCC, 0x00830BD0),
    # The DiskID list ends at F604 when VC6 emits it after the Wstring vector.
    "waypoint.obj": (0x00847FCC,),
}


def coopcamp_prefix(objects, read_retail):
    """Require the Cell, Conquer and Const data sizes that precede the vector pairs,
    with the facing tables in Cell and the layer names and crate tables in Const."""
    expected = {
        "cell.obj": (0x0081C900, 1136, 0),
        "conquer.obj": (0x0081D4E0, 8, 0),
        "const.obj": (0x0081DA28, 252, 100),
    }
    sources = [path for path in objects if path.name in expected]
    if [path.name for path in sources] != list(expected):
        return False
    for path in sources:
        start, size, pointers = expected[path.name]
        sections = [s for s in CoffObject(path.read_bytes()).sections
                    if s.name == ".data" and s.data and not s.flags & SCN_LNK_COMDAT]
        if len(sections) != 1 or len(sections[0].data) != size:
            return False
        section = sections[0]
        if sorted((r.offset, r.type) for r in section.relocs) != [(i, REL_DIR32) for i in range(0, pointers, 4)]:
            return False
        if section.data[pointers:] != read_retail(start + pointers, size - pointers):
            return False
    return True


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

def mpcoop_tail(raw, obj, found, earlier, prefix, staged, read_retail):
    """Require the campaign strings to absorb the shifted descriptor boundary."""
    folded = {sec.number for name, sec in found.items() if earlier.get(name) == sec.data}

    def shared_strings(unit):
        # CoopCamp has earlier COMDAT copies of both literals.
        for sym in unit.symbols:
            if (sym.section <= 0 or sym.value or sym.storage != STORAGE_EXTERNAL
                    or not sym.name.startswith("??_C@")):
                continue
            section = unit.sections[sym.section - 1]
            if (section.name == ".data" and section.flags & SCN_LNK_COMDAT and not section.relocs
                    and section.data in (b",\0", b"@@@@ Sent\n\0")):
                yield (sym.name, section.data), section.number

    shared = {key for path in staged if path.name == "coopcamp.obj"
              for key, _ in shared_strings(CoffObject(path.read_bytes()))}
    folded.update(number for key, number in shared_strings(obj) if key in shared)
    tail = (s for s in obj.sections[max(prefix):] if s.number not in folded)
    return verified_string_tail(raw, tail, 0x0082DC14, 0x0082DC15, 0x0082DF68, read_retail)


def verified_order(raw, obj, original, earlier, start, end, read_retail, *,
                   following_alignment=1, trailing_strings=None, compiled_ends=(), accept_ordered=False):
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
    if len(set(numbers)) != len(numbers) or (not accept_ordered and numbers == sorted(numbers)):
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


def building_boundary(raw, obj, group, read_retail):
    """Only the two infantry vectors can move ahead of BuildingClass."""
    if len(group) != 3 or sorted(group) != group[-1:] + group[:2]:
        return False
    following = next((s for s in obj.sections[max(group):] if s.name == ".data" and s.data), None)
    return (following is not None and following.data == b"_\0" and not following.relocs
            and section_alignment(raw, following.number) == 4 and read_retail(0x00818D7C, 4) == b"_\0\0\0")


def house_prefix(raw, obj, candidates, earlier, read_retail):
    """Verify all 15 House descriptors but leave the three TeamType descriptors in place."""
    start, end = RUNS["house.obj"]
    # CodeView ends with Vector, not TypeList, putting TXT_LOW_POWER four bytes later.
    # Order the prefix separately to keep the following strings' addresses.
    order = verified_order(raw, obj, candidates, earlier, start, end, read_retail,
                           compiled_ends=(0x00824717,))
    if len(order) != 15 or max(order[:12]) > min(order[12:]):
        return []
    # The next aligned descriptor must absorb the difference between
    # HouseClass and the StartingTechno vector at the end of the prefix.
    boundary = 0x00824680
    return verified_order(raw, obj, candidates, earlier, start, boundary, read_retail,
                          trailing_strings=boundary)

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
    readonly_earlier = {}
    last_readonly = max((i for i, path in enumerate(objects) if path.name in READONLY_RUNS),
                        default=-1) if placement else -1
    staged = []
    for i, path in enumerate(objects):
        raw = path.read_bytes()
        if b"??_R0" in raw:
            obj = CoffObject(raw)
            found = descriptors(raw, obj)
            if i <= last_readonly and path.name in READONLY_RUNS:
                group = readonly_order(raw, obj, placement, readonly_earlier, retail.fill, path.name)
                if group:
                    changed = reorder(raw, obj, [group])
                    if changed != raw:
                        path = out / "ordered-rtti" / path.name
                        path.parent.mkdir(parents=True, exist_ok=True)
                        path.write_bytes(changed)
                        raw, obj = changed, CoffObject(changed)
                        found = descriptors(raw, obj)
            if i < last_readonly:
                for name, section in readonly_symbols(obj).items():
                    if name not in readonly_earlier:
                        readonly_earlier[name] = code_signature(obj, section)
            if path.name in RUNS:
                alignment = FOLLOWING_ALIGNMENTS.get(path.name, 1)
                tail = STRING_BOUNDARIES.get(path.name)
                candidates = found
                if path.name == "coopcamp.obj" and not coopcamp_prefix(staged, retail.fill):
                    candidates = {}
                groups = []
                if path.name == "ccini.obj":
                    # Pipe and SHAPipe precede Straw and FileStraw. Either order
                    # reaches the Digest literal at the same aligned boundary.
                    streams = verified_order(raw, obj, found, earlier, 0x0081BF80, 0x0081BFE0,
                                             retail.fill, trailing_strings=0x0081BFE0)
                    if streams:
                        groups.append(streams)
                if path.name == "wdtconflict.obj":
                    # Flag, base and value options precede the WDT strings.
                    # Both orders reach the vector cursor at the same address.
                    options = verified_order(raw, obj, found, earlier, 0x00848368, 0x0084842A,
                                             retail.fill, trailing_strings=0x008484D0)
                    if options:
                        groups.append(options)
                if path.name == "mschoice.obj":
                    # The animation vectors precede the stage and sound vectors.
                    # Both orders reach the aligned Sounds literal at 0x008302CC.
                    vectors = verified_order(raw, obj, found, earlier, 0x00830198, 0x008302CB,
                                             retail.fill, compiled_ends=(0x008302CC,))
                    if vectors:
                        groups.append(vectors)
                if path.name == "mpcoop.obj":
                    # With MPCooperative last the campaign strings start four bytes
                    # early. Both orders reach the score vectors at 0x0082DF68.
                    prefix = verified_order(raw, obj, found, earlier, 0x0082DB18, 0x0082DC15,
                                            retail.fill, compiled_ends=(0x0082DC14,))
                    if prefix and mpcoop_tail(raw, obj, found, earlier, prefix, staged, retail.fill):
                        groups.append(prefix)
                group = verified_order(raw, obj, candidates, earlier, *RUNS[path.name], retail.fill,
                                       following_alignment=alignment, trailing_strings=tail,
                                       compiled_ends=COMPILED_ENDS.get(path.name, ()))
                if group and path.name == "building.obj" and not building_boundary(raw, obj, group, retail.fill):
                    group = []
                if not group and path.name == "house.obj":
                    group = house_prefix(raw, obj, candidates, earlier, retail.fill)
                if group:
                    groups.append(group)
                if groups:
                    changed = reorder(raw, obj, groups)
                    if changed != raw:
                        path = out / "ordered-rtti" / path.name
                        path.parent.mkdir(parents=True, exist_ok=True)
                        path.write_bytes(changed)
            for name, section in found.items():
                earlier.setdefault(name, section.data)
        staged.append(path)
    return staged
