# SPDX-License-Identifier: MIT
"""Verify and align the archived fast-math tables in their compiled data run."""

from coff import CoffObject, STORAGE_EXTERNAL, STORAGE_STATIC
from coffgen import SCN_CNT_INITIALIZED_DATA, SCN_LNK_COMDAT, section_alignment, set_alignment
from place_reconstructed import Object


SCN_CNT_UNINITIALIZED_DATA = 0x80
PREFIX = "fastmathdata.obj"
TABLES = "fastmathtab.obj"
TAIL = "fastmathtail.obj"
CODEC = "olsosdec.obj"


def mapped_run(placement):
    """Require one contiguous run with the expected owners and no competing slots."""
    slots = {PREFIX: [], TABLES: [], TAIL: [], CODEC: []}
    for section, va, size, name, kind, owner in placement["symbols"]:
        if owner in slots:
            if section != ".data" or size <= 0 or kind != ("bss" if owner == TAIL else "global"):
                return None
            slots[owner].append((va, va + size, name))
    for rows in slots.values():
        rows.sort()
    if [len(rows) for rows in slots.values()] != [1, 5, 1, 2]:
        return None
    run = [row for rows in slots.values() for row in rows]
    if any(a[1] != b[0] for a, b in zip(run, run[1:])):
        return None
    start, end = run[0][0], run[-1][1]
    if any(owner not in slots and size > 0 and va < end and va + size > start
           for _, va, size, _, _, owner in placement["symbols"]):
        return None
    for owner in (PREFIX, TAIL):
        va, _, label = slots[owner][0]
        if label != f"_DAT_{va:08X}":
            return None
    if ([r[2] for r in slots[TABLES]] != ["_sin_tab", "_asin_tab", "_tan_tab", "_atan_tab", "_sqrt_tab"]
            or [r[2] for r in slots[CODEC]] != ["wCODECIndexTab", "wCODECStepTab"]):
        return None
    return slots


def contribution(path, read_retail, rows, alignment, *, bss=False, codec=False):
    """Match the mapped range against the compiled section, labels and CD bytes."""
    start, end = rows[0][0], rows[-1][1]
    if start % 4:
        return None
    raw = path.read_bytes()
    obj = CoffObject(raw)
    live = [s for s in obj.sections if s.data and s.name != ".drectve" and not s.name.startswith(".debug$")]
    if codec:  # The decoder also contributes code. Only its data anchors this run.
        live = [s for s in live if s.name == ".data"]
    if len(live) != 1:
        return None
    section, = live
    if bss:
        if section.name != ".bss" or not section.flags & SCN_CNT_UNINITIALIZED_DATA or any(section.data):
            return None
    elif section.name != ".data" or not section.flags & SCN_CNT_INITIALIZED_DATA:
        return None
    if (section.flags & SCN_LNK_COMDAT or section.relocs
            or section_alignment(raw, section.number) != alignment
            or len(section.data) != end - start or section.data != read_retail(start, end - start)):
        return None
    symbols = [s for s in obj.symbols if s.section == section.number and s.name != section.name]
    storage = STORAGE_STATIC if codec else STORAGE_EXTERNAL
    if (sorted((s.value, s.name) for s in symbols) != [(va - start, name) for va, _, name in rows]
            or any(s.storage != storage or s.type for s in symbols)):
        return None
    return raw, section


def file_backed_zeros(raw, section):
    """Keep the compiler's definition, symbol indices and directives when backing BSS."""
    obj = Object(raw)
    definition = obj.section_definition(section)
    header = obj.headers[section.number - 1]
    header[0] = b".data"
    header[9] = (header[9] & ~SCN_CNT_UNINITIALIZED_DATA) | SCN_CNT_INITIALIZED_DATA
    obj.records[definition.index][:8] = b".data".ljust(8, b"\0")
    return obj.build()


def stage(objects, out, placement, read_retail):
    """Keep the compiled prefix and supply the file-backed zeros after the tables."""
    names = [p.name for p in objects]
    run = [PREFIX, TABLES, CODEC]
    if any(names.count(name) != 1 for name in (*run, TAIL)) or not read_retail or not placement:
        return objects
    after = objects[names.index(TAIL)]
    result = [p for p in objects if p != after]
    index = next(i for i, p in enumerate(result) if p.name == run[0])
    if [p.name for p in result[index:index + 3]] != run:
        return objects
    before, table, codec = result[index:index + 3]
    slots = mapped_run(placement)
    if not slots or slots[TABLES][0][0] % 16 != 4:
        return objects
    zeros = contribution(after, read_retail, slots[TAIL], 4, bss=True)
    if (not zeros or not contribution(before, read_retail, slots[PREFIX], 4)
            or not contribution(codec, read_retail, slots[CODEC], 4, codec=True)):
        return objects
    verified = contribution(table, read_retail, slots[TABLES], 16)
    if not verified:
        return objects
    raw, tables = verified
    # MASM emits paragraph alignment. The five CD tables start at 4 mod 16.
    aligned = out / "fastmath-storage" / table.name
    aligned.parent.mkdir(exist_ok=True)
    aligned.write_bytes(set_alignment(raw, tables.number, 4))
    result[index + 1] = aligned
    # VC6 emits the zero array as BSS. The CD stores it in the file before wCODECIndexTab.
    tail = aligned.parent / after.name
    tail.write_bytes(file_backed_zeros(*zeros))
    result.insert(index + 2, tail)
    return result
