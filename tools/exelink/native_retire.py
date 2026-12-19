# SPDX-License-Identifier: MIT
"""Retire superseded COFF sections and remap the remaining symbols."""

import struct

from coffgen import CLASS_EXTERNAL, CLASS_STATIC, CLASS_WEAK_EXTERNAL, DT_FUNCTION, SCN_LNK_COMDAT
from place_reconstructed import Object


def discard(raw, retired):
    """Prune whole families after their callers have redirected every live reference."""
    obj = Object(raw)
    if not retired or not retired <= {s.number for s in obj.coff.sections if s.flags & SCN_LNK_COMDAT}:
        raise ValueError("expected retired COMDATs")
    return _discard(obj, retired)


def discard_assembly(raw, retired):
    """Remove the isolated MASM runs that retire() has made file-local."""
    obj = Object(raw)
    code = {s.number for s in obj.coff.sections if s.is_code}
    if not retired <= code or any(s.section in retired and s.storage == CLASS_EXTERNAL
                                  for s in obj.coff.symbols):
        raise ValueError("expected private retired assembly code")
    return _discard(obj, retired)


def split_assembly(raw, separate):
    """Separate whole MASM code sections. Both halves must be self-contained."""
    obj = Object(raw)
    all_sections = {s.number for s in obj.coff.sections}
    code = {s.number for s in obj.coff.sections if s.is_code and s.data}
    if not separate or not separate < code:
        raise ValueError("expected a proper subset of assembly code")
    # _discard remaps symbol indices and refuses cross-part relocations.
    return _discard(obj, separate), _discard(Object(raw), all_sections - separate)


def retire_data(raw, names):
    """Leave the archive's callers referring to the reconstructed public definitions."""
    obj = Object(raw)
    retired = set()
    for sec in obj.coff.sections:
        if sec.name != ".data" or not sec.data:
            continue
        labels = [s for s in obj.coff.symbols if s.section == sec.number and s.name != sec.name]
        if not any(s.storage == CLASS_EXTERNAL and s.name in names for s in labels):
            continue
        if (sec.relocs or sec.flags & SCN_LNK_COMDAT or min(s.value for s in labels) != 0
                or any(s.storage != CLASS_EXTERNAL or s.name not in names or obj.extents[s.index]
                       for s in labels)):
            raise ValueError("incomplete replacement of assembly data")
        for s in labels:
            struct.pack_into("<Ih", obj.records[s.index], 8, 0, 0)
        retired.add(sec.number)
    return _discard(Object(obj.build()), retired) if retired else raw


def _discard(obj, retired):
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
