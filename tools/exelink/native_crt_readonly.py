# SPDX-License-Identifier: MIT
"""Verified read-only contributions from the VC6 runtime archives."""

from collections import defaultdict
import csv
from typing import NamedTuple

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import REL_DIR32, SCN_CNT_INITIALIZED_DATA, SCN_LNK_COMDAT, SCN_MEM_WRITE
from coffgen import section_alignment, set_alignment


START = 0x007F9590
END = 0x007FA4B0
RTTI_START = 0x0080EE00
RTTI_END = 0x0080EFC8
GROUPS = tuple(f".rdata${suffix}" for suffix in "0123456789:ABCDEFGHIJKLMNOPQRstuvw")
COMPARE_LITERALS = {
    0x007F98E4: "??_C@_01A@?$AA?$AA@",
    0x007F98E8: "??_C@_13A@?$AA?$AA?$AA?$AA@",
}


class ReadonlyBlock(NamedTuple):
    member: str
    section: int
    address: int
    size: int
    compiled_alignment: int
    alignment: int
    subsection: str
    relocations: tuple


def check_end(cursor, end):
    if (cursor + 7) & -8 != end:
        raise ValueError("incomplete CRT read-only layout")


def readonly_blocks(path, read_retail, *, root_order=None, common_layout=False, direct_sdk=False):
    """Read the complete retail run, verifying member order and alignment gaps."""
    with path.open(newline="", encoding="ascii") as source:
        rows = list(csv.DictReader(source))
    blocks = defaultdict(lambda: defaultdict(list))
    groups = []
    identities = set()
    # With NOREF data roots, even initcon follows COMSUPP naturally.
    # Keep the separate RTTI run starting at .rdata$s.
    keep_manifest = root_order in ("name", "callbacks")
    plain = ()
    if direct_sdk and common_layout:
        first_grouped = ".rdata$1" if keep_manifest else ".rdata$4"
        if root_order == "address":
            first_grouped = ".rdata$R"
        elif root_order == "members":
            first_grouped = ".rdata$s"
        plain = GROUPS[:GROUPS.index(first_grouped)]
    cursor, end = START, END
    for row in rows:
        address, size = int(row["address"], 16), int(row["size"])
        if end == END and address == RTTI_START:
            check_end(cursor, END)
            if read_retail(cursor, END-cursor) != bytes(END-cursor):
                raise ValueError("invalid CRT read-only run ending")
            cursor, end = RTTI_START, RTTI_END
        library, index = row["library"].casefold(), int(row["member_index"])
        number = int(row["section"])
        subsection = row["subsection"]
        alignment, compiled = int(row["alignment"]), int(row["compiled_alignment"])
        relocations = tuple((int(offset), name) for entry in row["dir32"].split("|") if entry
                            for offset, name in (entry.split(":", 1),))
        identity = library, index, number
        if (size <= 0 or number <= 0 or index < 0 or identity in identities
                or not cursor <= address < address + size <= end
                or compiled not in (1, 2, 4, 8, 16)
                or alignment != (16 if address == START else compiled)
                or alignment < compiled or (cursor + alignment - 1) & -alignment != address
                or read_retail(cursor, address - cursor) != bytes(address - cursor)
                or any(not 0 <= offset <= size - 4 or not name for offset, name in relocations)
                or len({offset for offset, _ in relocations}) != len(relocations)):
            raise ValueError("invalid CRT read-only block or alignment gap")
        key = library, index, subsection
        prior = blocks[library][index]
        same_group = bool(groups) and key == groups[-1]
        if not same_group:
            if len(groups) >= len(GROUPS) or subsection != GROUPS[len(groups)]:
                raise ValueError("invalid CRT read-only member order")
            groups.append(key)
        if prior and (row["member"].casefold() != prior[-1].member
                      or same_group and number <= prior[-1].section):
            raise ValueError("invalid CRT read-only section order")
        if subsection in plain:
            subsection = ".rdata"
            alignment = compiled
        # Only the callback-priority fallback needs to reorder RTTI after typinfo.
        if address >= RTTI_START and (not keep_manifest or subsection == ".rdata$s"):
            subsection = ".rdata$r"
        prior.append(ReadonlyBlock(row["member"].casefold(), number, address, size, compiled,
                                   alignment, subsection, relocations))
        identities.add(identity)
        cursor = address + size
    check_end(cursor, RTTI_END)
    if (len(rows) != 290 or len(groups) != len(GROUPS)
            or read_retail(cursor, RTTI_END - cursor) != bytes(RTTI_END - cursor)):
        raise ValueError("incomplete CRT read-only layout")

    # Callback priority selects the catalogued a_cmp literals. Otherwise
    # a_map wins, except when the NOREF fallback explicitly roots w_map.
    runtime = blocks["libcmt.lib"]
    literals = [b for b in runtime[259] if b.address in COMPARE_LITERALS]
    group = ".rdata" if ".rdata$9" in plain else ".rdata$9"
    if [(b.section, b.address, b.size, b.subsection) for b in literals] != [
            (3, 0x007F98E4, 2, group), (4, 0x007F98E8, 4, group)]:
        raise ValueError("unexpected CRT compare literals")
    if not keep_manifest:
        runtime[259] = [b for b in runtime[259] if b.address not in COMPARE_LITERALS]
        owners = (262,) if common_layout else (262, 319)
        for index in owners:
            if not runtime[index]:
                raise ValueError("missing CRT map member")
            member = runtime[index][0].member
            runtime[index].extend(b._replace(member=member) for b in literals)
    return blocks


def stage_readonly(body, member, blocks, names, read_retail):
    """Validate each original contribution before assigning its verified LINK subgroup."""
    obj = CoffObject(body)
    for block in blocks:
        if member.casefold() != block.member or not 1 <= block.section <= len(obj.sections):
            raise ValueError(f"{member}: unexpected CRT read-only member")
        section = obj.sections[block.section - 1]
        section_name = ".rdata$r" if block.address >= RTTI_START else ".rdata"
        if (section.name != section_name or not section.flags & SCN_CNT_INITIALIZED_DATA
                or section.flags & SCN_MEM_WRITE or len(section.data) != block.size
                or section_alignment(body, block.section) != block.compiled_alignment):
            raise ValueError(f"{member}: unexpected CRT read-only section")
        if block.address in COMPARE_LITERALS:
            keys = [(symbol.name, symbol.value) for symbol in obj.symbols
                    if symbol.section == block.section and symbol.storage == STORAGE_EXTERNAL]
            if not section.flags & SCN_LNK_COMDAT or keys != [(COMPARE_LITERALS[block.address], 0)]:
                raise ValueError(f"{member}: unexpected CRT compare literal key")
        relocs = tuple((rel.offset, obj.by_index[rel.symbol].name)
                       for rel in section.relocs if rel.type == REL_DIR32)
        if len(relocs) != len(section.relocs) or relocs != block.relocations:
            raise ValueError(f"{member}: unexpected CRT read-only relocations")
        expected = bytearray(read_retail(block.address, block.size))
        for offset, _ in relocs:
            expected[offset:offset + 4] = section.data[offset:offset + 4]
        if expected != section.data:
            raise ValueError(f"{member}: CRT read-only payload differs from retail")
        if block.subsection != section.name:
            names[block.section] = block.subsection
        if block.alignment != block.compiled_alignment:
            body = set_alignment(body, block.section, block.alignment)
    return body
