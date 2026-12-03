#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Place genuine import-library records in a hybrid PE.

VC6's import libraries have the right records, but LINK's discovery order
depends on the objects in its input. Use the retail import directory to name
and locate the records. Emit the COFF member payload and its DIR32NB
relocations, resolved by LINK against real section-relative definitions.
"""

import struct

import crt_ident
import implib
from import_thunks import import_identity
import tail_layout
from verify_vtable import parse_coff_bytes


def _member(data):
    """Import sections and their relocations to section starts, or None for unsupported records."""
    # Some VC6 import descriptors have an optional header before the section table.
    _, sections, symbols, _ = parse_coff_bytes(data, allow_optional_header=True)
    parts = {}
    identity = None
    for sec in sections.values():
        name = sec["name"]
        if not name.startswith(".idata$"):
            continue
        if sec["uninitialized"] or name in parts:
            return None
        raw = data[sec["raw_ptr"]:sec["raw_ptr"] + sec["raw_size"]]
        relocs = []
        for off, idx, kind in sec["relocs"]:
            sym = symbols.get(idx)
            if not sym or kind != implib.DIR32NB or off + 4 > len(raw):
                return None
            target = sym["name"]
            if sym["section"] == 0 and sym["storage_class"] == implib.CLASS_SECTION:
                # The descriptor's .idata$4/$5 symbols denote this DLL's merged tables.
                if target not in (".idata$4", ".idata$5"):
                    return None
            elif (sym["section"] not in sections or sections[sym["section"]]["name"] != target
                  or sym["value"] != 0 or sym["storage_class"] != implib.CLASS_STATIC):
                return None
            relocs.append((off, target, kind))
        parts[name] = raw, relocs
        if name == ".idata$5":
            identity = import_identity(data, sections, symbols, sec)
    exports = {sym["name"] for sym in symbols.values()
               if sym["storage_class"] == implib.CLASS_EXTERNAL and sym["section"] in sections}
    requires = [sym["name"] for sym in symbols.values() if sym["section"] == 0 and
                sym["storage_class"] == implib.CLASS_EXTERNAL and sym["name"].startswith("__IMPORT_DESCRIPTOR_")]
    return parts, exports, requires, identity


def _catalog(path):
    records, descriptor_name = {}, None
    for index, (name, data) in enumerate(crt_ident.archive_members(path)):
        if data[:2] != b"L\x01":
            continue
        member = _member(data)
        if member is None:
            continue
        parts, exports, requires, identity = member
        if ".idata$2" in parts:
            defined = [n for n in exports if n.startswith("__IMPORT_DESCRIPTOR_")]
            if len(defined) != 1:
                continue
            key = "descriptor", None
            descriptor_name = defined[0]
        elif "__NULL_IMPORT_DESCRIPTOR" in exports:
            key = "null descriptor", None
        elif any(n.startswith("\x7f") and n.endswith("_NULL_THUNK_DATA") for n in exports):
            key = "null thunk", None
        elif identity is not None and len(requires) == 1 and any(n.startswith("__imp_") for n in exports):
            key = requires[0], identity
        else:
            continue
        # Two members naming the same import cannot establish a unique provider.
        records[key] = None if key in records else (f"{path.name}({name}#{index})", parts)
    return records, descriptor_name


def plan(retail, archives):
    """(non-overlapping verified data pieces, {relocation target name: VA}).

    archives maps DLL stems to their long-format import library. Retail selects
    members by DLL and name/ordinal; bytes, relocation types and addends always
    come from those members. Each field is checked before the link and its piece
    is subject to the ordinary final-image verification as well.
    """
    iat, desc, null, ilt, names = retail.import_layout()
    pe_off = struct.unpack_from("<I", retail.pe, 0x3c)[0]
    base = struct.unpack_from("<I", retail.pe, pe_off + 24 + 28)[0]
    # Section extents bound each contribution, including the trailing hint/name table.
    start, vsize, _, _ = retail.by_name[".rdata"]
    regions = dict(zip((".idata$5", ".idata$2", ".idata$3", ".idata$4", ".idata$6"),
                       (iat, desc, null, ilt, (names[0], start + vsize - names[0]))))
    slots = tail_layout.import_slots(retail.pe, base, retail.sections)
    candidates, targets = [], {}

    def add(member, group, va, label, expected, addresses, size=None, *, name_field=False):
        if member is None or group not in member[1]:
            return
        owner, parts = member
        raw, relocs = parts[group]
        lo, span = regions[group]
        if (size is not None and len(raw) != size) or not raw or not (lo <= va and va + len(raw) <= lo + span):
            return
        if sorted((off, target) for off, target, _ in relocs) != sorted(expected):
            return
        checked, output_relocs, part_targets = bytearray(raw), [], {}
        for off, target, kind in relocs:
            target_va = addresses[target]
            symbol = f"__exelink_idata_{target_va:08X}"
            addend = struct.unpack_from("<I", raw, off)[0]
            struct.pack_into("<I", checked, off, (target_va - base + addend) & 0xFFFFFFFF)
            output_relocs.append((off, symbol, kind))
            part_targets[symbol] = target_va
        want = retail.fill(va, len(raw))
        if checked != want:
            # Hint and NUL-terminated name are distinct PE fields. A library with a
            # different hint can still supply its complete, matching name and padding.
            if not name_field or relocs or checked[2:] != want[2:]:
                return
            va, raw = va + 2, raw[2:]
        targets.update(part_targets)
        candidates.append(dict(va=va, size=len(raw), data=raw, relocs=output_relocs,
                               names=[f"{label} {group}"], kind="import", region="file",
                               object=owner, origin="library"))

    for d in range(desc[0], desc[0] + desc[1], 20):
        oft, _, _, dll_rva, ft = struct.unpack("<5I", retail.fill(d, 20))
        dll_va, lookup, first = base + dll_rva, base + oft, base + ft
        dll = retail.fill(dll_va, 260).split(b"\0", 1)[0].decode("latin-1")
        stem = dll.lower().rsplit(".", 1)[0]
        if stem not in archives:
            continue
        catalog, descriptor_name = _catalog(archives[stem])
        descriptor = catalog.get(("descriptor", None))
        if descriptor is None or descriptor[1].get(".idata$6", (b"",))[0].split(b"\0", 1)[0] != dll.encode("latin-1"):
            continue
        add(descriptor, ".idata$6", dll_va, dll, [], {})
        add(descriptor, ".idata$2", d, dll, [(0, ".idata$4"), (12, ".idata$6"), (16, ".idata$5")],
            {".idata$4": lookup, ".idata$5": first, ".idata$6": dll_va}, 20)
        if d == desc[0]:
            add(catalog.get(("null descriptor", None)), ".idata$3", null[0], dll, [], {}, 20)
        offset = 0
        while (entry := slots.get(first + offset)) is not None:
            imported_dll, key = entry
            if imported_dll != stem:
                break
            member = catalog.get((descriptor_name, key))
            label = f"{dll}!{key}"
            expected, addresses = [], {}
            if isinstance(key, str):
                target_va = base + struct.unpack("<I", retail.fill(lookup + offset, 4))[0]
                add(member, ".idata$6", target_va, label, [], {}, name_field=True)
                expected, addresses = [(0, ".idata$6")], {".idata$6": target_va}
            add(member, ".idata$5", first + offset, label, expected, addresses, 4)
            add(member, ".idata$4", lookup + offset, label, expected, addresses, 4)
            offset += 4
        for group, va in ((".idata$5", first), (".idata$4", lookup)):
            add(catalog.get(("null thunk", None)), group, va + offset, dll, [], {}, 4)
    candidates.sort(key=lambda p: p["va"])
    for before, after in zip(candidates, candidates[1:]):
        if before["va"] + before["size"] > after["va"]:
            raise ValueError("overlapping import-library placement")
    return candidates, targets


def unclaimed(candidates, placed):
    """Return import records in address order that fit between existing source definitions."""
    extents = sorted((p["va"], p["va"] + p["size"]) for p in placed)
    i = 0
    available = []
    for p in candidates:
        start = p["va"]
        while i < len(extents) and extents[i][1] <= start:
            i += 1
        if i == len(extents) or start + p["size"] <= extents[i][0]:
            available.append(p)
    return available
