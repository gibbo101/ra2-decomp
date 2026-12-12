# SPDX-License-Identifier: MIT
"""Order the BSS groups affected by the ownership of PacketLater."""

from coff import CoffObject
from coffgen import section_alignment
from data_layout import normal_name
from native_bss import reorder


# Conquer still owns three exception globals from outside the geometry
# interval. Keep the four leading aligned constants together and retain
# the exception return address/time pair before the final coordinate group.
CONQUER_GROUPS = (
    (0x0089E918, 0x0089E958, 0x0089E978, 0x0089E980),
    (0x0089E920, 0x0089E930, 0x0089E940, 0x0089E948, 0x0089E950,
     0x0089E960, 0x0089E968, 0x0089E988, 0x0089E9A0),
    (0x008B3A80, 0x0089E9B0, 0x008B3A7C, 0x008B3A84),
    (0x0089E990, 0x0089E99C, 0x0089E9A8),
)
PACKET = "?PacketLater@@3PAXA"


def pack(raw, rows, order, size, target):
    """Pack complete definitions with their observed alignment, preserving relocations."""
    if len(rows) != len(order) or rows.keys() != set(order):
        return raw
    obj = CoffObject(raw)
    blocks = [s for s in obj.sections if s.name == ".bss" and s.data]
    if (len(blocks) != 1 or len(blocks[0].data) != size
            or section_alignment(raw, blocks[0].number) != 8):
        return raw
    cursor = 0
    bindings = {}
    for va in order:
        name, width = rows[va]
        # COORD_NONE uses three ints. Its following four bytes can be alignment.
        if name == "_COORD_NONE" and width == 16:
            width = 12
        if width <= 0 or name in bindings:
            return raw
        alignment = min(8, va & -va, width & -width)
        cursor = (cursor + alignment - 1) & -alignment
        bindings[name] = cursor, width
        cursor += width
    if cursor != target:
        return raw
    return reorder(raw, bindings, (0, target, size))


def stage(objects, out, placement):
    """Keep the Conquer span and the combined Startup through Stats span stable."""
    if not placement:
        return objects
    needed = ("conquer.obj", "startup.obj", "statbtn.obj", "stats.obj")
    owners = {}
    for path in objects:
        if path.name in needed:
            if path.name in owners:
                return objects
            owners[path.name] = path
    if tuple(owners) != needed:
        return objects
    rows = {owner: {} for owner in needed}
    for _, va, width, name, kind, owner in placement["symbols"]:
        if kind == "bss" and owner in rows:
            if va in rows[owner]:
                return objects
            rows[owner][va] = (normal_name(name), width)
    startup = rows["startup.obj"]
    if (rows["stats.obj"].get(0x00B0BDB8) != (PACKET, 4)
            or rows["statbtn.obj"] != {0x00B0BCF8: ("_RECT_NONE", 16)}
            or len(startup) != 20 or min(startup) != 0x00B0BC50
            or sorted(startup)[-3:] != [0x00B0BCEC, 0x00B0BCF4, 0x00B0BCF5]
            or any(startup[va][1] != 1 for va in (0x00B0BCF4, 0x00B0BCF5))):
        return objects
    # Check the expanded Stats contribution together with the corresponding
    # owner changes before staging any object. This profile includes the
    # four-byte packet pointer immediately after GameTimerInUse.
    stats = rows["stats.obj"]
    if (len(stats) != 21 or min(stats) != 0x00B0BD08 or max(stats) != 0x00B0BDB8
            or stats.get(0x00B0BDB4) != ("?GameTimerInUse@@3_NA", 4)
            or any(va < 0x00B0BDBC and va + width > 0x00B0BD08 and owner != "stats.obj"
                   for _, va, width, _, kind, owner in placement["symbols"] if kind == "bss")):
        return objects
    bindings = {name: (va, width) for va, (name, width) in stats.items()}
    raw = owners["stats.obj"].read_bytes()
    updated = reorder(raw, bindings, (0x00B0BD08, 0x00B0BDBC, 176))
    if updated == raw:
        return objects

    # Init still owns the mouse shape pointer at 0x00B0BCF0. Keep the
    # two following bools together. StatBtn's alignment rounds 162 up
    # to 168, recovering the eight aligned bytes gained by Stats.
    copies = {"stats.obj": updated}
    order = tuple(va for group in CONQUER_GROUPS for va in group)
    for name, sequence, size, target in (("conquer.obj", order, 160, 164),
                                         ("startup.obj", sorted(startup), 169, 162)):
        raw = owners[name].read_bytes()
        changed = pack(raw, rows[name], sequence, size, target)
        if changed == raw:
            return objects
        copies[name] = changed

    directory = out / "stats-bss"
    directory.mkdir(parents=True, exist_ok=True)
    for name, raw in copies.items():
        (directory / name).write_bytes(raw)
    return [directory / path.name if path.name in copies else path for path in objects]
