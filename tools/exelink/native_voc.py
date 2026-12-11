# SPDX-License-Identifier: MIT
"""Select the retail VocClass vector and RTTI bodies for the native image."""

from collections import defaultdict
import json
import struct

from coff import CoffObject
from coffgen import (CLASS_EXTERNAL, CLASS_STATIC, CLASS_WEAK_EXTERNAL, REL_DIR32, REL_REL32,
                     SCN_LNK_COMDAT, SCN_LNK_NRELOC_OVFL, SCN_LNK_REMOVE, read_symbols)
import paths
from verify_relocations import _retail_bytes
from verify_vtable import VerifyError, load_pe


VECTOR_SUFFIX = "VectorClass@PAVVocEntry@@"
VOC_ARRAY = "?VocArray@@3V?$DynamicVectorClass@PAVVocEntry@@@@A"
VTABLE_FIELDS = {
    "??_7?$DynamicVectorClass@PAVVocClass@@@@6B@": 0x00750323,
    "??_7?$VectorClass@PAVVocClass@@@@6B@": 0x0075034E,
}


def canonical(name):
    if VECTOR_SUFFIX in name:
        return name.replace("VocEntry", "VocClass")
    return name


def require(condition, message):
    if not condition:
        raise ValueError(message)


def duplicate_symbols(obj):
    by_name = defaultdict(list)
    for symbol in obj.symbols:
        if symbol.storage in (CLASS_EXTERNAL, CLASS_WEAK_EXTERNAL):
            by_name[symbol.name].append(symbol)
    mapped = {}
    for symbol in obj.symbols:
        name = canonical(symbol.name)
        if name == symbol.name or symbol.name == VOC_ARRAY:
            continue
        alternatives = [candidate for candidate in by_name.get(name, ())
                        if candidate.storage == symbol.storage
                        and (candidate.section > 0) == (symbol.section > 0)]
        require(len(alternatives) == 1, f"ambiguous vector counterpart for {symbol.name}")
        mapped[symbol.index] = alternatives[0]
    return mapped


def check_retail(obj, destinations, rows, read_retail, addresses):
    """Check the original table slots and each complete compiled code extent."""
    slots = {row["symbol"]: row["address"] for row in rows if row["source"] == "src/voc.cpp"}
    tables = {name: struct.unpack("<I", read_retail(field, 4))[0] for name, field in VTABLE_FIELDS.items()}
    for symbol in destinations:
        if symbol.section <= 0:
            continue
        section = obj.sections[symbol.section - 1]
        if not section.is_code:
            if symbol.name not in tables:
                continue
            relocations = {item.offset: item for item in section.relocs}
            require(len(section.data) == 32 and symbol.value == 4, "unexpected vector table extent")
            expected = struct.unpack("<7I", read_retail(tables[symbol.name], 28))
            actual = []
            for offset in range(4, 32, 4):
                fix = relocations[offset]
                target = obj.by_index[fix.symbol]
                name = target.name.replace("??_E", "??_G", 1) if target.storage == CLASS_WEAK_EXTERNAL else target.name
                require(fix.type == REL_DIR32 and section.data[offset:offset + 4] == bytes(4),
                        "unexpected relocation in vector table")
                actual.append(slots[name])
            require(tuple(actual) == expected, "compiled vector table differs from retail")
            continue
        start = slots[symbol.name]
        expected = read_retail(start, len(section.data))
        body = bytearray(section.data)
        for fix in section.relocs:
            name = obj.by_index[fix.symbol].name
            if name in tables:
                targets = {tables[name]}
            else:
                targets = addresses.get(name, set())
            require(len(targets) == 1 and fix.type in (REL_DIR32, REL_REL32), "unproved vector code relocation")
            target, = targets
            addend, = struct.unpack_from("<I", body, fix.offset)
            value = target + addend
            if fix.type == REL_REL32:
                value -= start + fix.offset + 4
            struct.pack_into("<I", body, fix.offset, value & 0xFFFFFFFF)
        require(body == expected, "compiled vector code differs from retail")


def coalesce(raw, obj, substitutions, rows, read_retail, addresses):
    sections = {obj.by_index[index].section: target.section for index, target in substitutions.items()
                if obj.by_index[index].section > 0}
    require(len(sections) == 24 and len(substitutions) == 28, "unexpected VocEntry template inventory")
    symtab, = struct.unpack_from("<I", raw, 8)
    symbols = read_symbols(raw)
    retired = set(sections)
    section_symbols = {}
    for index, name, value, section, storage, aux in symbols:
        if section <= 0 or value or storage != CLASS_STATIC or aux != 1:
            continue
        if name != obj.sections[section - 1].name:
            continue
        section_symbols[section] = index
        if raw[symtab + 18 * index + 32] != 5:
            continue
        parent, = struct.unpack_from("<h", raw, symtab + 18 * index + 30)
        if parent in sections:
            require(name.startswith(".debug$"), "non-debug dependant on a duplicate vector section")
            retired.add(section)

    for index, target in substitutions.items():
        old = obj.by_index[index]
        require(old.value == target.value, "vector symbols have different offsets")
        if old.section <= 0:
            require(old.section == target.section == 0, "unexpected undefined symbol")
            if old.storage == CLASS_WEAK_EXTERNAL:
                fallback, = struct.unpack_from("<I", raw, symtab + 18 * (index + 1))
                other, = struct.unpack_from("<I", raw, symtab + 18 * (target.index + 1))
                require(substitutions[fallback].index == other, "different weak vector fallback")
            continue
        first, second = (obj.sections[s.section - 1] for s in (old, target))
        require(first.flags == second.flags and first.flags & SCN_LNK_COMDAT
                and not first.flags & SCN_LNK_NRELOC_OVFL, "incompatible vector COMDATs")
        body = first.data
        if old.name.startswith("??_R0"):
            descriptor = old.name.removeprefix("??_R0?").removesuffix("@8").encode("ascii")
            require(first.name == ".data" and body.count(descriptor) == 1, "invalid vector RTTI descriptor")
            body = body.replace(descriptor, descriptor.replace(b"VocEntry", b"VocClass"))
        require(body == second.data, "different vector COMDAT body")
        old_refs = [(r.offset, r.type, canonical(obj.by_index[r.symbol].name)) for r in first.relocs]
        new_refs = [(r.offset, r.type, obj.by_index[r.symbol].name) for r in second.relocs]
        require(old_refs == new_refs, "different vector COMDAT relocations")
        require([s.index for s in obj.symbols if s.section == old.section and s.storage == CLASS_EXTERNAL] == [index],
                "duplicate vector section contains additional public symbols")

    check_retail(obj, substitutions.values(), rows, read_retail, addresses)
    redirected = {index: target.index for index, target in substitutions.items()}
    redirected.update((section_symbols[old], section_symbols[new]) for old, new in sections.items())
    data = bytearray(raw)
    for section in obj.sections:
        at = 20 + 40 * (section.number - 1)
        if section.number in retired:
            struct.pack_into("<I", data, at + 36, section.flags | SCN_LNK_REMOVE)
            continue
        if section.name == ".drectve":
            require(all(obj.by_index[index].name.encode("latin-1") not in section.data
                        for index in substitutions), "directive references a duplicate vector symbol")
        relocations, = struct.unpack_from("<I", raw, at + 24)
        for rank, fix in enumerate(section.relocs):
            require(obj.by_index[fix.symbol].section not in retired or fix.symbol in redirected,
                    "reference to an unmapped retired symbol")
            if fix.symbol in redirected:
                require(not section.flags & SCN_LNK_NRELOC_OVFL, "unsupported relocation table")
                struct.pack_into("<I", data, relocations + 10 * rank + 4, redirected[fix.symbol])
    for index, _, _, _, storage, aux in symbols:
        if storage == CLASS_WEAK_EXTERNAL and aux:
            at = symtab + 18 * (index + 1)
            target, = struct.unpack_from("<I", raw, at)
            require(obj.by_index[target].section not in retired or target in redirected,
                    "unmapped weak vector fallback")
            if target in redirected:
                struct.pack_into("<I", data, at, redirected[target])
    return bytes(data)


def stage(objects, out, rows):
    voc = [i for i, path in enumerate(objects) if path.name == "voc.obj"]
    if len(voc) != 1 or not paths.RETAIL.is_file() or not paths.TOTALS.is_file():
        return objects
    index, = voc
    from check import decorated_addresses

    raw = objects[index].read_bytes()
    try:
        obj = CoffObject(raw)
        substitutions = duplicate_symbols(obj)
        if not substitutions:
            return objects
        names = tuple(obj.by_index[key].name.encode("latin-1") + b"\0" for key in substitutions)
        for i, path in enumerate(objects):
            if i != index:
                data = path.read_bytes()
                if any(name in data for name in names):
                    return objects
        expected = json.loads(paths.TOTALS.read_text())["_meta"]["sha256"]
        image, _, sections = load_pe(paths.RETAIL, expected)
        data = coalesce(raw, obj, substitutions, rows,
                        lambda address, size: _retail_bytes(image, sections, address, size), decorated_addresses())
    except (KeyError, ValueError, IndexError, struct.error, VerifyError):
        return objects
    target = out / "retail-voc" / objects[index].name
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(data)
    return [*objects[:index], target, *objects[index + 1:]]
