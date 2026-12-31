# SPDX-License-Identifier: MIT
"""Place pinned data sections from VC6 archives in the source-data link."""

import bisect
from collections import defaultdict
import struct
from pathlib import Path, PureWindowsPath

import coffgen
import crt_ident
import datasource
import native_crt
import paths
import pindata
from verify_vtable import IMAGE_SYM_CLASS_WEAK_EXTERNAL, VerifyError, parse_coff_bytes, resolve_symbol

DATA_SECTIONS = (".data", ".rdata", ".bss", ".xdata")


def unique(values):
    return next(iter(values)) if len(values) == 1 else None


def section_piece(owner, number, parsed, base, address, retail, regions, *, linked_targets=None):
    """Use the complete archive section, including addends. Verify each resolved DIR32 and all
    other bytes against the pinned image. An uninitialised section owns its stated extent."""
    raw, sections, symbols, _ = parsed
    sec = sections[number]
    size = sec["raw_size"]
    where = regions.locate(base, size)
    if not where or (where == "bss" and not sec["uninitialized"]):
        return None
    labels = sorted((s["value"], s["name"]) for s in symbols.values()
                    if s["section"] == number and s["storage_class"] in (coffgen.CLASS_EXTERNAL, coffgen.CLASS_STATIC)
                    and not s["name"].startswith(".") and s["value"] < size)
    if not labels or labels[0][0] != 0:
        labels.insert(0, (0, f"{owner}:{sec['name']}[{number}]"))
    relocs = []
    body = None
    if where == "file":
        body = bytes(size) if sec["uninitialized"] else bytes(raw[sec["raw_ptr"]:sec["raw_ptr"] + size])
        reference = retail.fill(base, size)
        linked = bytearray(body)
        end = 0
        for off, index, kind in sorted(sec["relocs"]):
            if kind != coffgen.REL_DIR32 or off < end or off + 4 > size:
                return None
            addend, = struct.unpack_from("<I", body, off)
            expected = (struct.unpack_from("<I", reference, off)[0] - addend) & 0xFFFFFFFF
            target = address(index, expected)
            if target is None:
                return None
            struct.pack_into("<I", linked, off, (target + addend) & 0xFFFFFFFF)
            linked_name = (linked_targets or {}).get(index)
            relocs.append((off, linked_name or pindata.pin_name(symbols[index]["name"], target), kind))
            end = off + 4
        if linked != reference:
            return None
    result = {"object": owner, "origin": "library", "va": base, "size": size, "data": body, "relocs": relocs,
            "names": [name for _, name in labels], "offsets": [off for off, _ in labels],
            "region": where, "kind": "bss" if where == "bss" else "global"}
    if where == "file":
        datasource.record_input(result, sec, number, raw)
        if result.get("input_section") == ".data":
            result["input_number"] = number
    if where == "file" and archive_rtti_comdat(parsed, number, labels):
        result["_archive_rtti"] = sec["name"]
    return result


def coalesce_pooled_strings(candidates, first_code=None):
    """Keep one verified ANY COMDAT. Break ties only with the linked members' code order."""
    groups = defaultdict(list)
    for index, piece in enumerate(candidates):
        if "_pooled_string" in piece:
            key = (piece["va"], piece["names"][0], piece["data"], piece.get("alignment"))
            groups[key].append(index)
    discard = set()
    for indices in groups.values():
        referenced = [index for index in indices if candidates[index]["_pooled_string"]]
        if len(referenced) > 1 and first_code:
            order = [first_code.get(candidates[i]["object"]) for i in referenced]
            if None not in order and len(set(order)) == len(order):
                referenced = [referenced[order.index(min(order))]]
        if len(referenced) == 1:
            discard.update(set(indices) - set(referenced))
    return [piece for index, piece in enumerate(candidates) if index not in discard]


def available(candidates, placed, *, rejected_extents=(), first_code=None):
    """Keep only previously unclaimed extents. Two competing archive definitions are ambiguous."""
    intervals = sorted((p["va"], p["va"] + p["size"]) for p in placed)
    starts = [lo for lo, _ in intervals]
    high = []
    for _, end in intervals:
        high.append(max(end, high[-1] if high else end))
    candidates = coalesce_pooled_strings(candidates, first_code)
    ordered = sorted(candidates, key=lambda p: p["va"])
    out = []
    previous_end = 0
    for i, p in enumerate(ordered):
        start, end = p["va"], p["va"] + p["size"]
        j = bisect.bisect_left(starts, end)
        if (not j or high[j - 1] <= start) and previous_end <= start and (
                i + 1 == len(ordered) or ordered[i + 1]["va"] >= end):
            out.append(p)
        previous_end = max(previous_end, end)
    # An inferred target must survive placement. A pooled literal already placed by the
    # project's object also suffices if its name, extent, bytes and relocations agree.
    # A previous link can reveal a misplaced table or leaf. Remove failures before testing
    # dependencies, including a project literal the previous link rejected.
    rejected_extents = set(rejected_extents)
    out = [p for p in out if (p["va"], p["size"]) not in rejected_extents]
    ids = {(p["object"], p["va"], p["size"]) for p in out}
    by_extent = {(p["va"], p["size"]): p for p in placed if (p["va"], p["size"]) not in rejected_extents}
    for leaf in candidates:
        other = by_extent.get((leaf["va"], leaf["size"]))
        if "_tables" not in leaf or not other or "data" not in other or other.get("origin", "project") != "project":
            continue
        if (leaf["region"] == other["region"] and leaf["data"] == other["data"]
                and leaf["relocs"] == other["relocs"]
                and set(zip(leaf["names"], leaf["offsets"])).intersection(zip(other["names"], other["offsets"]))):
            ids.add((leaf["object"], leaf["va"], leaf["size"]))
    out = [p for p in out if p.get("_needs", set()) <= ids]
    # A leaf with no independent pin loses its address if every referring table was rejected.
    roots = {(p["object"], p["va"]) for p in out if "_tables" not in p}
    return [{k: v for k, v in p.items() if k not in ("_tables", "_needs", "_pooled_string")} for p in out
            if "_tables" not in p or not roots.isdisjoint(p["_tables"])]


def prefer_referenced_member(candidates, code_members, direct_data):
    """Use a direct data reference from the only linked member claiming that symbol."""
    by_symbol = defaultdict(list)
    for piece in candidates:
        if piece["offsets"][0] == 0:
            by_symbol[piece["va"], piece["names"][0]].append(piece)
    rejected = set()
    for (va, name), pieces in by_symbol.items():
        if len(pieces) < 2:
            continue
        linked = [p for p in pieces if p["object"] in code_members]
        if len(linked) != 1 or (linked[0]["object"], va, name) not in direct_data:
            continue
        rejected.update(id(p) for p in pieces if p is not linked[0])
    return [p for p in candidates if id(p) not in rejected]


def common_piece(owner, symbol, va, regions):
    size = symbol["value"]
    if (symbol["section"] == 0 and symbol["storage_class"] == coffgen.CLASS_EXTERNAL and size
            and regions.locate(va, size) == "bss"):
        return {"object": owner, "origin": "library", "va": va, "size": size, "data": None, "relocs": [],
                "names": [symbol["name"]], "offsets": [0], "region": "bss", "kind": "bss"}
    return None


def inferred_leaf(owner, parsed, symbol, expected, base, retail, regions):
    """Prove a relocation target from a definition in this member. With no other address,
    it must be a sized common or a whole data section that needs no further relocations."""
    sn = symbol["section"]
    if sn == 0:
        return common_piece(owner, symbol, expected, regions)
    sec = parsed[1].get(sn)
    if sn in base or not sec or sec["name"].partition("$")[0] not in DATA_SECTIONS or not sec["raw_size"] or sec["relocs"]:
        return None
    return section_piece(owner, sn, parsed, expected - symbol["value"], None, retail, regions)


def mark_pooled_string(piece, parsed, number, local):
    """Eligibility is limited to a relocation-free compiler string in an ANY COMDAT."""
    raw, sections, symbols, auxiliary = parsed
    if (sections[number]["name"] != ".rdata" or piece["relocs"] or piece["offsets"] != [0]
            or not piece["names"][0].startswith("??_C@")):
        return
    flags, = struct.unpack_from("<I", raw, 20 + 40 * (number - 1) + 36)
    if not flags & coffgen.SCN_LNK_COMDAT:
        return
    selections = [auxiliary[i + 1][14] for i, s in symbols.items()
                  if s["section"] == number and s["name"] == ".rdata"
                  and s["storage_class"] == coffgen.CLASS_STATIC and s["value"] == 0
                  and s["aux_count"] and i + 1 in auxiliary]
    if selections != [2]:  # IMAGE_COMDAT_SELECT_ANY
        return
    definitions = [i for i, s in symbols.items() if s["section"] == number
                   and s["storage_class"] == coffgen.CLASS_EXTERNAL]
    if len(definitions) == 1 and symbols[definitions[0]]["name"] == piece["names"][0]:
        piece["_pooled_string"] = local.get(definitions[0]) == {piece["va"]}


def member_pieces(owner, parsed, local, code_bases, external, retail, regions):
    _, sections, symbols, _ = parsed
    bases = defaultdict(set)
    known, conflicting = {}, set()
    for idx, symbol in symbols.items():
        values = set(external(symbol["name"])) if symbol["storage_class"] == coffgen.CLASS_EXTERNAL else set()
        values.update(local.get(idx, ()))
        if len(values) > 1:
            conflicting.add(idx)
        elif values:
            known[idx] = unique(values)
        if symbol["section"] > 0 and values:
            bases[symbol["section"]].update(va - symbol["value"] for va in values)
    for n, va in code_bases.items():
        bases[n].add(va)
    base = {n: unique(values) for n, values in bases.items()}
    candidates = []
    leaves = {}
    inferred = defaultdict(set)
    parents = []
    for n, sec in sections.items():
        if base.get(n) is None or sec["name"].partition("$")[0] not in DATA_SECTIONS or not sec["raw_size"]:
            continue
        children = {}
        linked_targets = {}

        def target(idx, expected):
            if idx not in symbols or idx in conflicting:
                return None
            symbol = symbols[idx]
            sn = symbol["section"]
            if sn in base:
                return base[sn] + symbol["value"] if base[sn] is not None else None
            if idx in known:
                return known[idx]
            if not code_bases:
                return None
            if symbol["storage_class"] == IMAGE_SYM_CLASS_WEAK_EXTERNAL and sec["name"] == ".rdata":
                linked_name = linked_weak_default(parsed, idx, expected, code_bases, external)
                if linked_name is not None:
                    # Keep a real relocation. The linked-image check still verifies the pointer.
                    linked_targets[idx] = linked_name
                    return expected
                return None
            leaf = inferred_leaf(owner, parsed, symbol, expected, base, retail, regions)
            if leaf is None:
                return None
            key = ("section", sn) if sn else ("common", idx)
            children[key, leaf["va"]] = leaf
            return expected

        piece = section_piece(owner, n, parsed, base[n], target, retail, regions, linked_targets=linked_targets)
        if piece:
            mark_pooled_string(piece, parsed, n, local)
            parents.append((piece, children))
            for key, va in children:
                inferred[key].add(va)
    for piece, children in parents:
        if all(len(inferred[key]) == 1 for key, va in children):
            if children:
                piece["_needs"] = {(c["object"], c["va"], c["size"]) for c in children.values()}
            candidates.append(piece)
            for key, child in children.items():
                leaves.setdefault(key, child).setdefault("_tables", set()).add((owner, piece["va"]))
    if code_bases:
        for idx, va in known.items():
            common = common_piece(owner, symbols[idx], va, regions)
            if common:
                leaves[("common", idx), va] = common
    return candidates + list(leaves.values())


def linked_weak_default(parsed, index, expected, code_bases, external):
    """Resolve a weak default only to a pinned code definition from the same archive member."""
    _, _, symbols, auxiliary = parsed
    weak = symbols[index]
    if external(weak["name"]) - {expected}:
        return None
    try:
        target, _ = resolve_symbol(symbols, auxiliary, index, allow_library_defaults=True)
    except VerifyError:
        return None
    name = target["name"]
    if target["storage_class"] != coffgen.CLASS_EXTERNAL or external(name) != {expected}:
        return None
    definitions = [s for s in symbols.values() if s["name"] == name and s["section"] in code_bases
                   and s["storage_class"] == coffgen.CLASS_EXTERNAL]
    if len(definitions) == 1:
        definition = definitions[0]
        if code_bases[definition["section"]] + definition["value"] == expected:
            return name
    return None


def member_pins(parsed, pins, sites):
    """Keep all observed addresses for the original symbol index, including site-specific conflicts."""
    _, sections, symbols, _ = parsed
    result = defaultdict(set)

    def observe(index, pin):
        if index in symbols and pin[0] == symbols[index]["name"]:
            result[index].add(pin[1])

    for index, pin in pins.items():
        observe(index, pin)
    if sites:
        for n, sec in sections.items():
            for off, idx, _ in sec["relocs"]:
                if (n, off) in sites:
                    observe(idx, sites[n, off])
    return result


def archive_rtti_comdat(parsed, number, labels):
    """Identify sole-symbol VC6 type and exception metadata in an ANY COMDAT."""
    if len(labels) != 1 or labels[0][0] != 0:
        return False
    raw, sections, symbols, auxiliary = parsed
    sec_name = sections[number]["name"]
    prefix = {".data": "??_R0", ".rdata$r": "??_R1", ".xdata$x": "__CT??_R0"}.get(sec_name)
    if not prefix or not labels[0][1].startswith(prefix):
        return False
    flags, = struct.unpack_from("<I", raw, 20 + 40 * (number - 1) + 36)
    if not flags & coffgen.SCN_LNK_COMDAT:
        return False
    definitions = [s for s in symbols.values() if s["section"] == number
                   and s["storage_class"] == coffgen.CLASS_EXTERNAL]
    if len(definitions) != 1 or definitions[0]["name"] != labels[0][1]:
        return False
    selections = [auxiliary[i + 1][14] for i, s in symbols.items()
                  if s["section"] == number and s["name"] == sec_name
                  and s["storage_class"] == coffgen.CLASS_STATIC and s["value"] == 0
                  and s["aux_count"] and i + 1 in auxiliary]
    return selections == [2]


def fold_archive_rtti(candidates, first_code):
    """Use one equivalent verified definition from an archive member present in the retail code."""
    groups = defaultdict(list)
    for index, piece in enumerate(candidates):
        if "_archive_rtti" in piece and "_needs" not in piece and "_tables" not in piece:
            key = (piece["_archive_rtti"], piece["va"], piece["names"][0], piece["data"], tuple(piece["relocs"]))
            groups[key].append(index)
    removed = set()
    for indices in groups.values():
        present = [i for i in indices if candidates[i]["object"] in first_code]
        if present:
            selected = min(present, key=lambda i: (first_code[candidates[i]["object"]], candidates[i]["object"]))
            removed.update(i for i in indices if i != selected)
    return [{k: v for k, v in p.items() if k != "_archive_rtti"} for i, p in enumerate(candidates) if i not in removed]


def sdk_guid_sections(path, external, retail, regions):
    """Locate a whole SDK contribution before placing its individual 16-byte records."""
    if not path.is_file():
        return
    start, virtual_size, _, raw_size = retail.by_name[".rdata"]
    end = start + min(virtual_size, raw_size)
    for member, raw in crt_ident.archive_members(path):
        if raw[:2] != b"L\x01":
            continue
        parsed = parse_coff_bytes(raw)
        _, sections, symbols, _ = parsed
        for n, sec in sections.items():
            if sec["name"] != ".rdata" or not sec["raw_size"] or sec["raw_size"] % 16 or sec["relocs"]:
                continue
            labels = [s for s in symbols.values() if s["section"] == n
                      and s["storage_class"] == coffgen.CLASS_EXTERNAL]
            labels.sort(key=lambda label: label["value"])
            size = sec["raw_size"]
            if [label["value"] for label in labels] != list(range(0, size, 16)):
                continue
            body = raw[sec["raw_ptr"]:sec["raw_ptr"] + size]
            if not any(body):
                continue
            hits = retail.search(body)
            if len(hits) != 1:
                continue
            va = hits[0]
            if va % 4 or not start <= va <= end - size or regions.locate(va, size) != "file":
                continue
            if any(external(label["name"]) - {va + label["value"]} for label in labels):
                continue
            # Other verified definitions can already cover some records in a grouped member.
            for label in labels:
                offset = label["value"]
                yield {"object": f"{path.name}({member})", "origin": "library", "va": va + offset,
                       "size": 16, "data": body[offset:offset + 16], "relocs": [],
                       "names": [label["name"]], "offsets": [0], "region": "file", "kind": "global"}


CRT_BOUNDS = {
    ".CRT$XI": ("___xi_a", "___xi_z"),
    ".CRT$XP": ("___xp_a", "___xp_z"),
    ".CRT$XT": ("___xt_a", "___xt_z"),
}


def crt_pieces(owner, parsed, code_bases, external, retail, regions):
    """Use a pinned CRT sentinel or prove a single entry inside its table."""
    raw, sections, symbols, _ = parsed
    for number, sec in sections.items():
        if not sec["name"].startswith(".CRT$") or sec["uninitialized"] or sec["raw_size"] != 4:
            continue
        if not sec["relocs"]:
            # The CRT's zero sentinels are addressed directly by its startup and exit code.
            anchors = {value - sym["value"] for sym in symbols.values()
                       if sym["section"] == number and sym["storage_class"] == coffgen.CLASS_EXTERNAL
                       for value in external(sym["name"])}
            va = unique(anchors)
            address = None
        else:
            bounds = CRT_BOUNDS.get(sec["name"][:7])
            if bounds is None or len(sec["relocs"]) != 1:
                continue
            off, index, kind = sec["relocs"][0]
            target = symbols.get(index)
            if off != 0 or kind != coffgen.REL_DIR32 or target is None:
                continue
            if target["section"] in code_bases:
                target_va = code_bases[target["section"]] + target["value"]
            else:
                target_va = unique(external(target["name"])) if target["storage_class"] == coffgen.CLASS_EXTERNAL else None
            first, last = (unique(external(bound)) for bound in bounds)
            if target_va is None or first is None or last is None or first % 4 or last % 4 or first + 4 >= last:
                continue
            first += 4
            if regions.locate(first, last - first) != "file":
                continue
            addend, = struct.unpack_from("<I", raw, sec["raw_ptr"])
            want = struct.pack("<I", (target_va + addend) & 0xFFFFFFFF)
            va = unique({at for at in range(first, last, 4) if retail.fill(at, 4) == want})

            def address(i, _):
                return target_va if i == index else None

        if va is not None:
            piece = section_piece(owner, number, parsed, va, address, retail, regions)
            if piece:
                yield piece


def member_references(parsed, bases, lengths, image):
    """Read relocation targets directly from the identified CRT code spans."""
    data, sections, symbols, _ = parsed
    observed = defaultdict(set)
    for number, address in bases.items():
        if number not in sections or lengths[number] > sections[number]["raw_size"]:
            raise ValueError("invalid CRT code span")
        for idx, target, _ in pindata.span_targets(data, sections, symbols, number, 0, lengths[number],
                                                    address, *image):
            if pindata.IMAGE_LO <= target < pindata.IMAGE_HI:
                observed[idx].add(target)
    return observed


def align_runtime(pieces, members, blocks):
    """Use the native CRT alignment only for an independently placed, complete writable run."""
    by_address = {p["va"]: p for p in pieces}
    verified = []
    for library, entries in blocks.items():
        for (index, number), block in entries.items():
            name = members.get((library, index))
            piece = by_address.get(block.address)
            if (not name or PureWindowsPath(name).name.casefold() != block.member
                    or not piece or piece.get("input_section") != ".data"
                    or piece["object"].casefold() != f"{library}({name})".casefold()
                    or piece.get("input_number") != number or piece["size"] != block.size):
                return
            alignment = max(block.alignment, piece["alignment"])
            if (block.previous_end + alignment - 1) & -alignment != block.address:
                return
            verified.append((piece, alignment))
    for piece, alignment in verified:
        piece["alignment"] = alignment


def placements(libdir, layout, tail_pins, resolver, retail, regions, placed, *, tail_sites=None,
               rejected_extents=(), search_guids=False, tail_image=None):
    """Archive data with addresses established by code references or symbol bindings.

    The native map reads targets from tail_image (PE bytes and sections). The pinned link
    supplies the corresponding pins and sites from its prepared member copies.
    Only external names cross object boundaries. For a section all anchored symbols must agree
    on its base. A local relocation can then resolve by its offset in another pinned section.
    This also finds data-only archive members, such as UUID.LIB's individual interface IDs.
    """
    pins = {path.name: table for path, table in tail_pins.items()}
    sites = {path.name: table for path, table in (tail_sites or {}).items()}
    code = defaultdict(dict)
    lengths = defaultdict(dict)
    for s in layout["sections"]:
        key = s["library"], s["member_index"], s["member"]
        code[key][s["section"]] = int(s["addr"], 16)
        if tail_image is not None:
            lengths[key][s["section"]] = s["len"]
    external = defaultdict(set)
    members = []
    member_names = {}
    crt_members = []
    for lib in [*crt_ident.LIBS, "UUID.LIB"]:
        for index, (name, raw) in enumerate(crt_ident.archive_members(libdir / lib)):
            if raw[:2] != b"L\x01":    # linker directives and short-import pseudo-objects have no data
                continue
            parsed = parse_coff_bytes(raw)
            _, sections, symbols, _ = parsed
            code_bases = code.get((lib, index, name), {})
            local = {}
            if code_bases and tail_image is not None:
                local = member_references(parsed, code_bases, lengths[lib, index, name], tail_image)
            elif code_bases:
                copy = f"{Path(lib).stem.lower()}_{index:04d}.obj"
                local = member_pins(parsed, pins.get(copy, {}), sites.get(copy, {}))
            for idx, addresses in local.items():
                s = symbols[idx]
                if s["storage_class"] == coffgen.CLASS_EXTERNAL:
                    external[s["name"]].update(addresses)
            for s in symbols.values():
                if s["storage_class"] == coffgen.CLASS_EXTERNAL and s["section"] in code_bases:
                    external[s["name"]].add(code_bases[s["section"]] + s["value"])
            if code_bases or any(sec["name"].partition("$")[0] in DATA_SECTIONS and sec["raw_size"] for sec in sections.values()):
                members.append((f"{lib}({name})", parsed, local, code_bases))
                member_names[lib.casefold(), index] = name

            if lib == "LIBCMT.LIB" and any(sec["name"].startswith(".CRT$") for sec in sections.values()):
                crt_members.append((f"{lib}({name})", parsed, code_bases))

    def external_addresses(name):
        observed = external.get(name, set())
        bound = resolver.address(name)
        return observed if bound is None else observed | {bound}

    first_code = {owner: min(bases.values()) for owner, _, _, bases in members if bases}
    candidates = []
    for owner, parsed, local, code_bases in members:
        candidates.extend(member_pieces(owner, parsed, local, code_bases, external_addresses, retail, regions))
    for owner, parsed, code_bases in crt_members:
        candidates.extend(crt_pieces(owner, parsed, code_bases, external_addresses, retail, regions))
    if search_guids:
        candidates.extend(sdk_guid_sections(paths.dxguid_override() or libdir / "DXGUID.LIB", external_addresses, retail, regions))
    direct_data = set()
    for owner, (raw, sections, symbols, _), local, bases in members:
        if not bases:
            continue
        for index, addresses in local.items():
            symbol = symbols[index]
            number = symbol["section"]
            section = sections.get(number)
            if (not section or section["name"] not in (".data", ".bss")
                    or symbol["storage_class"] != coffgen.CLASS_EXTERNAL or symbol["value"]
                    or len(addresses) != 1):
                continue
            flags, = struct.unpack_from("<I", raw, 20 + 40 * (number - 1) + 36)
            if not flags & coffgen.SCN_LNK_COMDAT:
                direct_data.add((owner, next(iter(addresses)), symbol["name"]))
    candidates = prefer_referenced_member(candidates, first_code, direct_data)
    pieces = available(fold_archive_rtti(candidates, first_code), placed, rejected_extents=rejected_extents,
                       first_code=first_code)
    if any(p["va"] == native_crt.WRITABLE_START for p in pieces):
        blocks = native_crt.writable_blocks(paths.ROOT / "data/native_crt_writable.csv", retail.fill)
        align_runtime(pieces, member_names, blocks)
    return pieces
