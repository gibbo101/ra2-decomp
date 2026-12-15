# SPDX-License-Identifier: MIT
"""Order the BSS groups affected by the ownership of PacketLater."""

from coff import CoffObject
from coffgen import section_alignment
from data_layout import normal_name
from native_bss import reorder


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
    needed = ("conquer.obj", "facing.obj", "startup.obj", "statbtn.obj", "stats.obj")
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
    # Verify the expanded Stats contribution, with the packet pointer after GameTimerInUse,
    # and its owner changes before staging any object.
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

    # Init keeps the mouse shape pointer at 0x00B0BCF0 and the two following bools. StatBtn's
    # alignment rounds 162 up to 168, absorbing the eight bytes Stats gains.
    copies = {"stats.obj": updated}
    # Conquer gives up the three return variables to the exception handler.
    # The eight-byte reduction and increase cancel after alignment.
    facing = rows["facing.obj"]
    for i, variable in enumerate(("Stack", "Address", "Frame")):
        if facing.get(0x008B3A7C + 4*i) != ("?ExceptionReturn" + variable + "@@3IA", 4):
            return objects
    for name, bounds in (("conquer.obj", (0x0089E918, 0x0089E9B4, 152)),
                         ("facing.obj", (0x008A3A00, 0x008B3AAC, 65716))):
        raw = owners[name].read_bytes()
        bindings = {label: (va, width) for va, (label, width) in rows[name].items()}
        for label, width in (("_COORD_NONE", 12), ("_CELL_NONE", 4)):
            if label not in bindings or bindings[label][1] not in (width, width + 4):
                return objects
            bindings[label] = bindings[label][0], width
        if name == "conquer.obj":
            # Placement includes the following alignment in the initializer guard
            # and the last time_t. Each uses one four-byte slot in the object.
            for va, label in ((0x0089E950, "_?$S126@?1??IPX_Call_Back@@YIXXZ@4EA"),
                              (0x0089E9B0, "?DAT_0089E9B0@@3JA")):
                if bindings.get(label) != (va, 8):
                    return objects
                bindings[label] = va, 4
        updated = reorder(raw, bindings, bounds)
        if updated == raw:
            return objects
        copies[name] = updated
    raw = owners["startup.obj"].read_bytes()
    updated = pack(raw, startup, sorted(startup), 169, 162)
    if updated == raw:
        return objects
    copies["startup.obj"] = updated

    directory = out / "stats-bss"
    directory.mkdir(parents=True, exist_ok=True)
    for name, raw in copies.items():
        (directory / name).write_bytes(raw)
    return [directory / path.name if path.name in copies else path for path in objects]
