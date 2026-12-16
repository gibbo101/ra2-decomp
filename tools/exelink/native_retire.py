# SPDX-License-Identifier: MIT
"""Drop retired VC6 COMDATs and superseded MASM data sections."""

import struct

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, CLASS_WEAK_EXTERNAL, DT_FUNCTION, SCN_LNK_COMDAT
from native_sections import section_symbols
from place_reconstructed import Object


def replaced_blocks(obj, exports):
    """The surviving archive code imports each label from the replacement MASM module."""
    for section in obj.coff.sections:
        if section.name != ".data" or not section.data:
            continue
        labels = section_symbols(obj, section).values()
        if not any(s.name in exports and s.storage == CLASS_EXTERNAL for s in labels):
            continue
        if (section.flags & SCN_LNK_COMDAT or section.relocs or obj.lines[section.number - 1]
                or any(s.storage != CLASS_EXTERNAL or s.name not in exports or obj.extents[s.index]
                       for s in labels)):
            raise ValueError("incomplete replacement of archive data")
        for s in labels:
            s.value = s.section = 0
            struct.pack_into("<Ih", obj.records[s.index], 8, 0, 0)
        yield section.number


def discard(raw, retired, *, data_exports=()):
    """Prune whole families after their callers have redirected every live reference."""
    obj = Object(raw)
    if not retired or not retired <= {s.number for s in obj.coff.sections if s.flags & SCN_LNK_COMDAT}:
        raise ValueError("expected retired COMDATs")
    if data_exports:
        retired = retired.union(replaced_blocks(obj, data_exports))
    live = {s.number for s in obj.coff.sections} - retired
    sections = {old: new for new, old in enumerate(sorted(live), 1)}
    # VC6 may emit an undefined declaration as well as the COMDAT key.
    # Dropping only the definition would make LINK look for that name again.
    keys = {s.name for s in obj.coff.symbols if s.section in retired and s.storage == CLASS_EXTERNAL}
    indices, keep = {}, []
    for sym in obj.coff.symbols:
        if sym.section == 0 and sym.storage == CLASS_EXTERNAL and sym.value == 0 and sym.name in keys:
            continue
        if sym.section not in retired:
            indices[sym.index] = len(keep)
            keep.extend(range(sym.index, sym.index + obj.extents[sym.index] + 1))
        elif sym.type == DT_FUNCTION and obj.extents[sym.index]:
            struct.pack_into("<I", obj.records[sym.index + 1], 8, 0)

    def remap(index):
        if index not in indices:
            raise ValueError("reference to retired symbol")
        return indices[index]

    for s in obj.coff.symbols:
        if s.index not in indices:
            continue
        if s.section > 0:
            struct.pack_into("<h", obj.records[s.index], 12, sections[s.section])
        if s.storage == 103 and s.value:  # .file chain
            struct.pack_into("<I", obj.records[s.index], 8, remap(s.value))
        if not obj.extents[s.index] or s.storage == 103:
            continue
        aux = obj.records[s.index + 1]
        if s.storage == CLASS_STATIC and s.section > 0 and s.name == obj.coff.sections[s.section - 1].name:
            if aux[14] == 5:
                parent, = struct.unpack_from("<h", aux, 12)
                if parent not in sections:
                    raise ValueError("retained child of retired COMDAT")
                struct.pack_into("<h", aux, 12, sections[parent])
        elif s.storage == CLASS_WEAK_EXTERNAL or s.type == DT_FUNCTION or s.name in (".bf", ".ef"):
            target, = struct.unpack_from("<I", aux)
            if s.storage == CLASS_WEAK_EXTERNAL or s.type == DT_FUNCTION and target:
                struct.pack_into("<I", aux, 0, remap(target))
            if s.type == DT_FUNCTION or s.name == ".bf":
                # Function and .bf links skip removed records.
                nxt, = struct.unpack_from("<I", aux, 12)
                while nxt and nxt not in indices:
                    following, = struct.unpack_from("<I", obj.records[nxt + 1], 12)
                    if following and following <= nxt:
                        raise ValueError("cyclic function chain")
                    nxt = following
                struct.pack_into("<I", aux, 12, remap(nxt) if nxt else 0)
        else:
            raise ValueError("unexpected auxiliary symbol")

    for values in (obj.headers, obj.data, obj.relocations, obj.lines):
        values[:] = [values[k - 1] for k in sorted(live)]
    obj.relocations = [[(offset, remap(index), kind) for offset, index, kind in group]
                       for group in obj.relocations]
    obj.lines = [[(value if line else remap(value), line) for value, line in group] for group in obj.lines]
    # Object.build adjusts legacy line pointers using the original symbol indices.
    result = bytearray(obj.build())
    table, count = struct.unpack_from("<II", result, 8)
    result[table:table + count * 18] = b"".join(obj.records[i] for i in keep)
    struct.pack_into("<I", result, 12, len(keep))
    return bytes(result)
