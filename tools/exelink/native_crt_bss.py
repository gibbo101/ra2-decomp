# SPDX-License-Identifier: MIT
"""Recover the ordered run of retained VC6 BSS sections from their CD pointers."""
from collections import defaultdict
from pathlib import PureWindowsPath

from coff import CoffObject, REL_DIR32, STORAGE_EXTERNAL
from coffgen import section_alignment
from crt_ident import archive_entries


START, END = 0x00B7819C, 0x00B785B0


def order_blocks(blocks, bases, unreferenced, start, end):
    """Insert rmtmp's unreferenced definition only if a single order fits all anchors."""
    if set(blocks) != set(bases) | {unreferenced} or unreferenced in bases:
        raise ValueError("incomplete CRT BSS anchors")
    anchored = sorted(bases, key=bases.get)
    orders = []
    for index in range(len(anchored) + 1):
        order = anchored[:index] + [unreferenced] + anchored[index:]
        cursor = start
        for key in order:
            size, alignment = blocks[key]
            cursor = (cursor + alignment - 1) & -alignment
            if cursor != bases.get(key, cursor):
                break
            cursor += size
        else:
            if cursor == end:
                orders.append(order)
    if len(orders) != 1:
        raise ValueError("no unique CRT BSS order")
    return orders[0]


def section_bases(blocks, exports, pointers, read_retail):
    """Subtract the COFF symbol offset and the raw DIR32 addend at each retail site."""
    bases, sites = {}, set()
    for lib, index, source, address, rel, symbol in pointers:
        if symbol.section:
            key, value = (lib, index, symbol.section), symbol.value
        elif symbol.name in exports:
            key, value = exports[symbol.name]
        else:
            continue
        site = address + rel.offset
        if rel.type != REL_DIR32 or rel.offset + 4 > len(source.data) or site in sites:
            raise ValueError(f"invalid CRT BSS relocation at {site:#x}")
        offset = value + int.from_bytes(source.data[rel.offset:rel.offset + 4], "little")
        base = int.from_bytes(read_retail(site, 4), "little") - offset
        # __getlocaleinfo references both the start and the one-past-end address of wcbuffer.
        if value >= blocks[key][0] or offset > blocks[key][0] or bases.setdefault(key, base) != base:
            raise ValueError(f"conflicting CRT BSS pointer at {site:#x}")
        sites.add(site)
    return bases, sites


def data_only_roots(order, anchors, exports):
    """Request each data-only member just before its next code-bearing neighbour."""
    before = defaultdict(list)
    pending = []
    seen = set()
    for key in order:
        member = key[:2]
        if member in seen:
            continue
        seen.add(member)
        if member in anchors:
            if pending:
                before[anchors[member]].extend(pending)
                pending = []
        elif key in exports:
            pending.append(exports[key])
        else:
            raise ValueError("missing CRT data-only export")
    if pending:
        raise ValueError("missing following CRT code member")
    return before


def member_anchors(rows, preferred=()):
    """Prefer an already required function, otherwise use the first named contribution."""
    anchors = {}
    for row in sorted(rows, key=lambda r: int(r["addr"], 16)):
        if row["symbols"]:
            key = row["library"].casefold(), row["member_index"]
            name = min(row["symbols"], key=lambda item: item[1])[0]
            if key not in anchors or (name in preferred and anchors[key] not in preferred):
                anchors[key] = name
    return anchors


def referenced_data_tail(records, library, exports, pointers, read_retail):
    """LINK can extract the final plain data member from an earlier code reference."""
    plain = [(block.address, key) for key, block in records.items() if block.subsection == ".data"]
    if not plain:
        return None
    address, key = max(plain)
    target = library, *key
    if target not in exports:
        return None
    for lib, _, source, start, rel, symbol in pointers:
        if (lib == library and source.is_code and symbol.name == exports[target]
                and symbol.storage == STORAGE_EXTERNAL and symbol.section == 0
                and rel.type == REL_DIR32 and source.data[rel.offset:rel.offset + 4] == bytes(4)
                and int.from_bytes(read_retail(start + rel.offset, 4), "little") == address):
            return target
    return None


def retained_sections(runtime, rows, writable, read_retail, *, root_order=None, direct_sdk=False):
    """Resolve local and cross-member pointers without changing any archive payload."""
    address_order = root_order == "address"
    anchors = member_anchors(rows) if address_order else {}
    data_exports = {}
    sources = defaultdict(dict)
    for row in rows:
        sources[row["library"].casefold(), row["member_index"]][row["section"]] = int(row["addr"], 16)
    for library, records in writable.items():
        for (index, number), block in records.items():
            sources[library, index][number] = block.address

    blocks, exports, pointers = {}, {}, []
    unreferenced = locale = None
    for path in runtime:
        lib = path.name.casefold()
        if lib not in ("libcmt.lib", "comsupp.lib"):
            continue
        archive = path.read_bytes()
        for index, (member, begin, end) in enumerate(archive_entries(archive)):
            # Five data-only members have no mapped code or initialized storage.
            stem = PureWindowsPath(member).name.lower()
            if (lib, index) not in sources and stem not in (
                    "nlsdata2.obj", "_newmode.obj", "ncommode.obj", "nlsdata3.obj", "txtmode.obj"):
                continue
            body = archive[begin:end]
            obj = CoffObject(body)
            if address_order and (lib, index) not in anchors:
                # The first exported symbol suffices to extract the entire member.
                for symbol in sorted(obj.symbols, key=lambda s: (s.value, s.name)):
                    if symbol.storage == STORAGE_EXTERNAL and symbol.section > 0:
                        data_exports.setdefault((lib, index, symbol.section), symbol.name)
            for sec in obj.sections:
                if sec.name != ".bss" or not sec.data:
                    continue
                if sec.relocs or any(sec.data) or sec.flags not in (0xC0300080, 0xC0400080, 0xC0401080):
                    raise ValueError(f"{member}: unexpected CRT BSS section")
                key = lib, index, sec.number
                blocks[key] = len(sec.data), section_alignment(body, sec.number)
                definitions = [s for s in obj.symbols if s.section == sec.number and s.name != ".bss"]
                if lib == "libcmt.lib" and stem == "setlocal.obj":
                    locale = key
                if stem == "rmtmp.obj":
                    if (blocks[key] != (4, 4)
                            or [(s.name, s.value) for s in definitions] != [("__old_pfxlen", 0)]):
                        raise ValueError("unexpected rmtmp CRT BSS definition")
                    unreferenced = key
                for symbol in definitions:
                    if symbol.storage == STORAGE_EXTERNAL:
                        if symbol.name in exports:
                            raise ValueError(f"duplicate CRT BSS export: {symbol.name}")
                        exports[symbol.name] = key, symbol.value
            for number, address in sources[lib, index].items():
                source = obj.sections[number - 1]
                for rel in source.relocs:
                    symbol = obj.by_index[rel.symbol]
                    if symbol.section and (lib, index, symbol.section) not in blocks:
                        continue
                    pointers.append((lib, index, source, address, rel, symbol))

    bases, sites = section_bases(blocks, exports, pointers, read_retail)
    if len(sites) != 409 or len(blocks) != 41 or unreferenced is None:
        raise ValueError("incomplete retained CRT BSS")
    order = order_blocks(blocks, bases, unreferenced, START, END)
    if root_order == "natural":
        return {}, {}
    if address_order:
        initialized = sorted(((lib, index, section) for lib, records in writable.items()
                              for index, section in records), key=lambda k: sources[k[:2]][k[2]])
        if direct_sdk:
            # Dependencies follow the explicitly requested members of the
            # same library. Only the last plain contribution can use that order.
            for lib, records in writable.items():
                tail = referenced_data_tail(records, lib, data_exports, pointers, read_retail)
                if tail is not None:
                    initialized.remove(tail)
        before = data_only_roots(order, anchors, data_exports)
        for anchor, names in data_only_roots(initialized, anchors, data_exports).items():
            before[anchor].extend(names)
        return {}, before
    return ordered_suffix(order, locale, keep_manifest=root_order in ("name", "callbacks")), {}


def ordered_suffix(order, locale, *, keep_manifest):
    """Keep plain .bss up to the first member pulled out of CD order."""
    # /INCLUDE:_setlocale pulls setlocal.obj ahead of fpinit.obj; earlier blocks link in order.
    # --keep-manifest roots change archive extraction, so the whole run is ordered then.
    first = 0 if keep_manifest or locale is None else order.index(locale)
    result = defaultdict(lambda: defaultdict(dict))
    for rank, (library, member, number) in enumerate(order[first:], first):
        result[library][member][number] = f".bss${rank:02x}"
    return result
