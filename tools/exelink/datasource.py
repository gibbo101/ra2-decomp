#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Source data swap-in (milestone M3): project data definitions at their retail addresses.

The M2 hybrid image takes all of .rdata and .data from the pinned image. Here every data symbol
that a compiled project object defines, whose retail address is known and whose compiled contents
equal retail's bytes at that address, is placed from the object instead. VC6 LINK cannot /ORDER
data, so the placement is explicit: each accepted definition becomes a section of the hybrid data
object (hybrid.data_object) that sits between sections filled from the pinned image, in address
order, with its relocations kept. Anything else stays retail fill and is reported.

A definition's retail address comes from, in order: the pin derived from matched code
(pindata.py), the symbol bindings, or the field of a placed piece of its own object that refers to
it (retail's dword there less the addend). Its compiled contents must equal the bytes at that address
outside relocation sites. Every relocation must resolve to `retail dword - compiled addend`.
When searching for literals, a relocation to a string defined in the same object can also
be verified by comparing that string's bytes at the address stored in the retail slot.

Kinds: string (??_C@), float (__real@), vtable (??_7), rtti (??_R), initialiser (.CRT$XCU
entries), global (everything else). Uninitialised definitions (.bss and commons) are zero by construction:
their extents are validated (inside retail's bss, not overlapping) and accounted, nothing is
emitted for them.
"""

import re
import struct

import coffgen
import pindata

SCN_COMDAT = coffgen.SCN_LNK_COMDAT
SCN_UNINIT = 0x00000080
DIR32 = coffgen.REL_DIR32
PIN = re.compile(r"@pin([0-9A-F]{8})$")
SKIP_SECTIONS = (".text", ".debug", ".drectve", ".pdata", ".xdata", ".CRT$XCU")
CRT_INIT = ".CRT$XCU"
PAD_MAX = 8   # alignment padding after a plain-section symbol is shorter than the most aligned type (a double)
TU_SCOPED = re.compile(r"_\$[ES]\d+$")
CLASS_LABEL = 6


def kind_of(name, section):
    if section == ".bss":
        return "bss"
    if name.startswith("??_C@"):
        return "string"
    if name.startswith("__real@"):
        return "float"
    if name.startswith("??_7"):
        return "vtable"
    if name.startswith("??_R"):
        return "rtti"
    if name.startswith(("_$S", "$S")):
        return "guard"
    return "global"


def pin_address(name):
    m = PIN.search(name)
    return int(m.group(1), 16) if m else None


def section_relocs(data, secno):
    """[(offset, symbol index, type)] of the 1-based section of a COFF object."""
    off = 20 + 40 * (secno - 1)
    relptr, = struct.unpack_from("<I", data, off + 24)
    nrel, = struct.unpack_from("<H", data, off + 32)
    flags, = struct.unpack_from("<I", data, off + 36)
    first = 0
    if flags & coffgen.SCN_LNK_NRELOC_OVFL:
        nrel, first = struct.unpack_from("<I", data, relptr)[0], 1
    out = []
    for r in range(first, nrel):
        out.append(struct.unpack_from("<IIH", data, relptr + 10 * r))
    return out


def relocs_in(final, secno, start, end):
    return [r for r in section_relocs(final, secno) if start <= r[0] < end]


class Resolver:
    """Where each name will be in the linked image: pin names carry it, the rest comes from the plan."""

    def __init__(self, *tables, aliases=None, slot_aliases=None, code_providers=()):
        self.code_providers = code_providers
        self.tables = tables
        self.aliases = aliases or {}   # (name, VA) -> the name that is defined at VA for a name with several addresses
        self.slot_aliases = slot_aliases or {}

    def alias(self, name, va):
        """A name the project defines at several retail addresses (a scalar deleting destructor that several
        instances share) is linked at one of them; the instance at `va` goes by another name."""
        return self.aliases.get((name, va))

    def address(self, name):
        va = pin_address(name)
        if va is not None:
            return va
        if TU_SCOPED.match(name):   # _$E1, _$S3: one name per translation unit, never one address
            return None
        for table in self.tables:
            if name in table:
                return table[name]
        return None


def matches_referenced_string(data, sections, symbols, final, idx, name, va, retail, regions):
    """Verify a local COFF string definition at the address read from a retail pointer slot."""
    symbol = symbols.get(idx)
    if not name.startswith("??_C@") or symbol is None or symbol["name"] != name:
        return False
    secno = symbol["section"]
    section = sections.get(secno)
    if section is None or section["uninitialized"] or symbol["value"] != 0:
        return False
    flags, = struct.unpack_from("<I", data, 20 + 40 * (secno - 1) + 36)
    size = section["raw_size"]
    if not flags & SCN_COMDAT or not size or regions.locate(va, size) != "file":
        return False
    if section_relocs(final, secno):
        return False
    start = section["raw_ptr"]
    return bytes(data[start:start + size]) == retail.fill(va, size)


INFER_PASSES = 8


def candidates(path, parsed, final, address_of, resolver, retail, regions, search=()):
    """Placement candidates of one project object.

    parsed: verify_vtable.parse_coff of the object as compiled; final: the link copy's bytes (relocations
    retargeted to pins, symbols renamed) before sections are made droppable; address_of(idx, symbol)
    gives a symbol's retail address or None. search: kinds (string, float) whose address may instead be the
    only place retail holds exactly their bytes.

    A definition of this object with no other address takes the one retail's field gives where a placed
    piece of this object refers to it (target = retail dword - addend). It is checked against retail at that
    address like any other, and a piece that refers to it this way is placed only if it is placed too.
    Uninitialised commons are placed like .bss. Returns (accepted, rejected) lists of dicts."""
    inferred, conflicts = {}, set()
    for _ in range(INFER_PASSES):
        accepted, rejected = _scan(path, parsed, final, address_of, resolver, retail, regions, search,
                                   inferred, conflicts)
        found = {}
        for piece in accepted:
            for idx, va in piece["_gives"].items():
                found.setdefault(idx, set()).add(va)
        clash = {idx for idx, vas in found.items() if len(vas) > 1} - conflicts
        new = {idx: next(iter(vas)) for idx, vas in found.items()
               if idx not in clash and idx not in conflicts and inferred.get(idx) != next(iter(vas))}
        if not new and not clash:
            break
        conflicts |= clash
        for idx in clash:
            inferred.pop(idx, None)
        inferred.update(new)
    accepted, dropped = _prune(accepted)
    for piece in accepted + dropped:
        for key in ("_gives", "_needs", "_members", "_inferred"):
            piece.pop(key, None)
    rejected += [{"name": p["names"][0], "kind": p["kind"], "section": p["_section"], "why": p["_why"],
                  "size": p["size"], "va": p["va"], "object": p["object"]} for p in dropped]
    for piece in accepted:
        del piece["_section"]
    return accepted, rejected


def zero_into_bss(regions, retail, va, size):
    """Whether va..va+size runs from zero file-backed bytes at the end of .data into its bss."""
    return regions.reaches_bss(va, size) and not any(retail.fill(va, size))


def _prune(accepted):
    """(kept, dropped): drop the pieces that refer to a definition of their object that no kept piece places,
    and the definitions placed only by such a reference that no kept piece makes any more, until none is left."""
    kept, dropped = list(accepted), []
    while True:
        placed = set().union(*(p["_members"] for p in kept))
        given = set().union(*(p["_gives"] for p in kept))
        drop = []
        for p in kept:
            missing = sorted(set(p["_needs"]) - placed)
            if missing:
                p["_why"] = f"relocation target {p['_needs'][missing[0]]} is not placed where retail's field says"
                drop.append(p)
            elif p["_inferred"] and not p["_members"] & given:
                p["_why"] = "no retail address"
                drop.append(p)
        if not drop:
            return kept, dropped
        kept = [p for p in kept if all(p is not d for d in drop)]
        dropped += drop


def record_input(piece, sec, number, raw, offset=0):
    """Keep the originating COFF extent, including when a plain section has several labels."""
    if sec["uninitialized"]:
        if sec["name"] != ".bss":
            return
    elif sec["name"].partition("$")[0] not in (".rdata", ".data") and sec["name"] != ".xdata$x":
        return
    align = coffgen.section_alignment(raw, number)
    if align not in coffgen.ALIGN:
        return
    if offset == 0 and piece["size"] == sec["raw_size"]:
        piece["input_section"] = sec["name"]
        piece["alignment"] = align
    else:
        piece["input_part"] = (number, sec["name"], offset, sec["raw_size"], align)


def section_boundaries(pieces):
    """Starts and ends of complete inputs in the final, address-sorted placement.

    A plain section can lose a label during pruning or overlap resolution. Require
    every byte, in COFF order and at a common base, before using either boundary.
    """
    starts, ends = {}, {}
    run = None
    for p in pieces:
        va, size = p["va"], p["size"]
        if "input_section" in p:
            starts[va] = (p["input_section"], p["alignment"])
            ends[va + size] = p["input_section"]
        if "input_part" not in p:
            run = None
            continue
        number, name, offset, total, align = p["input_part"]
        key = (p["object"], number, name, va - offset, total, align)
        if offset and run != (key, offset):
            run = None
            continue
        run = key, offset + size
        if offset + size == total:
            starts[va - offset] = (name, align)
            ends[va + size] = name
            run = None
    return starts, ends


def input_padding(pieces, retail):
    """Map the following VA to (output section, length, alignment) for proven LINK gaps."""
    starts, ends = section_boundaries(pieces)
    # LINK 6 places RTTI after plain read-only data, then exception tables.
    transitions = ((".rdata", ".rdata$r"), (".rdata$r", ".xdata$x"))
    padding = {}
    for left, right in zip(pieces, pieces[1:]):
        cursor, va = left["va"] + left["size"], right["va"]
        if va <= cursor or cursor not in ends or va not in starts:
            continue
        section, align = starts[va]
        if section == ".bss":
            continue  # The PE file can end partway through a BSS input. See bss_transition.
        if ends[cursor] != section and (ends[cursor], section) not in transitions:
            continue
        gap = va - cursor
        if gap == (-cursor) % align and retail.fill(cursor, gap) == bytes(gap):
            output = ".rdata" if section == ".xdata$x" else section.partition("$")[0]
            padding[va] = output, gap, align
    return padding


def bss_transition(pieces, retail):
    """Alignment before the BSS definition spanning the end of the raw .data bytes.

    Require a complete preceding .bss input and a verified first field that
    covers every remaining file byte. LINK can then zero-fill the whole tail.
    """
    base, size, _, raw = retail.by_name[".data"]
    for i, p in enumerate(pieces):
        align = p.get("bss_alignment")
        if not i or align not in coffgen.ALIGN:
            continue
        left, va = pieces[i - 1], p["va"]
        end = left["va"] + left["size"]
        if (base <= end < va < base + raw < va + p["size"] <= base + size
                and va - end == (-end) % align and not p.get("trimmed")
                and section_boundaries(pieces)[1].get(end) == ".bss"
                and retail.fill(end, base + raw - end) == bytes(base + raw - end)):
            return end, va, align
    return None


def _verified_prefix(sec, data, symbols, address_of, retail, regions):
    """MASM can omit an unreferenced label at the start of an initialized section.

    Two distinct symbol offsets must establish the same base. Check the entire
    relocation-free section there before extending the first piece backwards.
    """
    size = sec["raw_size"]
    if sec["uninitialized"] or sec["name"] not in (".data", ".rdata"):
        return False
    offsets, bases = set(), set()
    for offset, index, symbol in symbols:
        va = address_of(index, symbol)
        if va is None or offset >= size:
            return False
        offsets.add(offset)
        bases.add(va - offset)
    if len(offsets) < 2 or len(bases) != 1:
        return False
    base, = bases
    return (regions.locate(base, size) == "file"
            and data[sec["raw_ptr"]:sec["raw_ptr"] + size] == retail.fill(base, size))


def _scan(path, parsed, final, address_of, resolver, retail, regions, search, inferred, conflicts):
    """One pass of candidates(): inferred {symbol index: VA} are addresses taken from referring fields;
    conflicts are definitions whose referring fields disagree."""
    data, sections, symbols, _ = parsed
    names = {idx: (name, section, scl) for idx, name, _, section, scl, _ in coffgen.read_symbols(final)}
    symptr, = struct.unpack_from("<I", final, 8)
    # A linked definition of the weak name takes precedence over its COFF fallback.
    for first in list(names):
        idx, seen = first, {first}
        while names[idx][2] == coffgen.CLASS_WEAK_EXTERNAL and names[idx][0] not in resolver.code_providers:
            tag, = struct.unpack_from("<I", final, symptr + 18 * (idx + 1))
            if tag in seen or tag not in names:
                break
            seen.add(tag)
            idx = tag
        names[first] = names[idx]
    by_section = {}
    for idx, s in symbols.items():
        if s["section"] > 0 and s["storage_class"] in (coffgen.CLASS_EXTERNAL, coffgen.CLASS_STATIC) \
                and not s["name"].startswith((".", "$L")):
            by_section.setdefault(s["section"], []).append((s["value"], idx, s))
    local = {idx for lst in by_section.values() for _, idx, _ in lst
             if not sections[symbols[idx]["section"]]["name"].startswith(SKIP_SECTIONS)}
    entry = {}   # code section -> the function that starts it, as the link copy names it
    for idx, tname, value, section, scl, _ in coffgen.read_symbols(final):
        if section > 0 and not value and scl in (coffgen.CLASS_EXTERNAL, coffgen.CLASS_STATIC) \
                and not tname.startswith((".", "$")) and sections.get(section, {}).get("name", "").startswith(".text"):
            entry.setdefault(section, tname)
    accepted, rejected = [], []

    def reject(name, kind, section, why, size=0, va=None):
        rejected.append({"name": name, "kind": kind, "section": section, "why": why, "size": size,
                         "va": va, "object": path.name})

    def accept(piece, section, members, gives=None, needs=None, by_inference=False):
        piece.update({"_section": section, "_members": set(members), "_gives": gives or {}, "_needs": needs or {},
                      "_inferred": by_inference})
        accepted.append(piece)

    for idx, s in sorted(symbols.items()):
        if s["section"] == 0 and s["storage_class"] == coffgen.CLASS_EXTERNAL and s["value"]:
            # a common: LINK allocates it in .bss, one for every object that declares the name
            name, size = s["name"], s["value"]
            va = address_of(idx, s)
            if va is None:
                reject(name, "bss", "", "no retail address", size)
            elif regions.locate(va, size) != "bss" and not zero_into_bss(regions, retail, va, size):
                reject(name, "bss", "", "uninitialised data at an address retail initialises", size, va)
            else:
                accept({"names": [name], "offsets": [0], "kind": "bss", "va": va, "size": size, "data": None,
                        "relocs": [], "object": path.name, "region": "bss"}, "", [idx])

    for secno, lst in sorted(by_section.items()):
        sec = sections[secno]
        if sec["name"].startswith(SKIP_SECTIONS):
            continue
        flags, = struct.unpack_from("<I", data, 20 + 40 * (secno - 1) + 36)
        lst.sort(key=lambda t: t[0])
        if flags & SCN_COMDAT:
            groups = [(0, sec["raw_size"], lst)]
        else:
            groups = []
            for n, (value, idx, s) in enumerate(lst):
                if n and lst[n - 1][0] == value:
                    continue   # an alias of the previous symbol: same extent
                end = next((v for v, _, _ in lst[n + 1:] if v > value), sec["raw_size"])
                groups.append((value, end, [t for t in lst if t[0] == value]))
            if (lst[0][0] and not section_relocs(final, secno)
                    and _verified_prefix(sec, data, lst, address_of, retail, regions)):
                _, end, first = groups[0]
                groups[0] = (0, end, first)
        for start, end, members in groups:
            size = end - start
            name = members[0][2]["name"]
            kind = kind_of(name, sec["name"])
            if size <= 0:
                continue
            vas, by_inference = set(), False
            for value, idx, s in members:
                va = address_of(idx, s)
                if va is not None:
                    vas.add(va - (value - start))
            if not vas:
                for value, idx, s in members:
                    if idx in inferred:
                        vas.add(inferred[idx] - (value - start))
                        by_inference = True
            if not vas and kind in search and not sec["uninitialized"] and not relocs_in(final, secno, start, end):
                found = retail.search(bytes(data[sec["raw_ptr"] + start:sec["raw_ptr"] + end]))
                if len(found) == 1:
                    vas.add(found[0])
            if not vas:
                reject(name, kind, sec["name"], "no retail address", size)
                continue
            if len(vas) > 1:
                reject(name, kind, sec["name"], "symbols of one section disagree about its address", size)
                continue
            (va,) = vas
            where = regions.locate(va, size)
            if where is None and sec["uninitialized"] and zero_into_bss(regions, retail, va, size):
                where = "bss"
            if where is None:
                reject(name, kind, sec["name"], "outside retail's data sections", size, va)
                continue
            member_idx = [m[1] for m in members]
            if sec["uninitialized"]:
                if where == "bss":
                    piece = {"names": [m[2]["name"] for m in members], "offsets": [m[0] - start for m in members],
                             "kind": "bss", "va": va, "size": size,
                             "data": None, "relocs": [], "object": path.name, "region": where}
                    if not start and sec["name"] == ".bss" and regions.reaches_bss(va, size):
                        piece["bss_alignment"] = coffgen.section_alignment(data, secno)
                    accept(piece, sec["name"], member_idx, by_inference=by_inference)
                    continue
                body = bytes(size)
            else:
                body = bytes(data[sec["raw_ptr"] + start:sec["raw_ptr"] + end])
            if where == "bss":
                reject(name, kind, sec["name"], "initialised data at an address retail leaves uninitialised", size, va)
                continue
            want = bytearray(retail.fill(va, size))
            ours = bytearray(body)
            relocs, bad, gives, needs = [], None, {}, {}
            for off, symidx, rtype in section_relocs(final, secno):
                if not start <= off < end:
                    continue
                if rtype != DIR32 or off + 4 > end:
                    bad = "relocation other than a 32-bit address"
                    break
                tname, tsec, tscl = names[symidx]
                lo = off - start
                addend, = struct.unpack_from("<I", body, lo)
                got, = struct.unpack_from("<I", want, lo)
                target = (got - addend) & 0xFFFFFFFF
                # A relocation to a definition in this object can have a TU-specific
                # address even when another object defines the same COFF name.
                known = None
                if symidx in local and symbols[symidx]["name"] == tname:
                    known = address_of(symidx, symbols[symidx])
                if known is None:
                    known = resolver.address(tname)
                same = resolver.alias(tname, target)
                if same:   # the slot names the instance at its own retail address, not the one the name links to
                    tname, known = same, target
                if known is None and kind == "vtable":
                    slot = off - members[0][0]
                    tname = resolver.slot_aliases.get((name, slot, tname), tname)
                    known = resolver.address(tname)
                if known is None and "string" in search and matches_referenced_string(
                        data, sections, symbols, final, symidx, tname, target, retail, regions):
                    known = target
                    gives[symidx] = target
                label = symbols.get(symidx)
                if known is None and label is not None and label["storage_class"] == CLASS_LABEL \
                        and label["name"] == tname and label["section"] in entry:
                    # a code label: where the function that holds it is, plus its offset
                    start_va = resolver.address(entry[label["section"]])
                    if start_va is not None:
                        known = start_va + label["value"]
                if known is None and symidx in local and symidx not in conflicts \
                        and symbols[symidx]["name"] == tname and regions.locate(target, 1) is not None:
                    # a definition of this object that nothing else places: retail's field says where it is
                    known = inferred.get(symidx, target)
                    gives[symidx] = target
                    needs[symidx] = tname
                if known is None:
                    bad = f"relocation target {tname} has no known address"
                    break
                if (known + addend) & 0xFFFFFFFF != got:
                    bad = f"relocation target {tname} is at 0x{known:X}, retail's field says 0x{target:X}"
                    break
                ours[lo:lo + 4] = want[lo:lo + 4] = bytes(4)
                if pin_address(tname) is None and (regions.locate(known, 1) is not None
                                                   or pindata.IMAGE_LO <= known < regions.text_end):
                    # data the object does not define (library or unrecovered data) or another definition, or
                    # code (a function slot of a vtable whose body is not placed from its object): bound to its
                    # retail address like the references of matched code (pindata.py)
                    tname = pindata.pin_name(tname, known)
                relocs.append((lo, tname, rtype))
            if bad:
                reject(name, kind, sec["name"], bad, size, va)
                continue
            if ours != want:
                first = next(i for i in range(size) if ours[i] != want[i])
                if not flags & SCN_COMDAT and 0 < first and size - first < PAD_MAX and not any(ours[first:]) \
                        and all(r[0] + 4 <= first for r in relocs):
                    # In a plain section the symbol's extent runs to the next symbol, so the zero padding the
                    # compiler put before a more aligned neighbour (or section end) belongs to it. Retail has
                    # something else there: the symbol ends where the match ends.
                    size, body = first, body[:first]
                    ours, want = ours[:first], want[:first]
            if ours != want:
                first = next(i for i in range(size) if ours[i] != want[i])
                reject(name, kind, sec["name"], f"contents differ from retail (first at +0x{first:X})", size, va)
                continue
            piece = {"names": [m[2]["name"] for m in members], "offsets": [m[0] - start for m in members],
                     "kind": kind, "va": va, "size": size,
                     "data": body, "relocs": relocs, "object": path.name, "region": where}
            record_input(piece, sec, secno, data, start)
            accept(piece, sec["name"], member_idx, gives, needs, by_inference)
    return accepted, rejected


def scan_initialiser_slots(start, raw_size, dword):
    """{entry value: [slot VA]} between the file-backed __xc_a and __xc_z sentinels."""
    if raw_size < 8 or dword(start) != 0:
        return {}
    slots = {}
    for at in range(start + 4, start + raw_size - 3, 4):
        value = dword(at)
        if value is None:
            break
        if value == 0:
            return slots
        slots.setdefault(value, []).append(at)
    return {}


def initialiser_slots(retail):
    """Read the zero-delimited startup table at the start of the retail image's .data."""
    start, _, _, raw_size = retail.by_name[".data"]
    return scan_initialiser_slots(start, raw_size, lambda at: struct.unpack("<I", retail.fill(at, 4))[0])


def jump_thunk_target(data, sections, symbols, symidx, names):
    """The name a one-instruction `jmp target` function jumps to, if symbol `symidx` is such a function
    (VC6 registers `_$E2: jmp _$E1` in .CRT$XCU), else None."""
    sym = symbols.get(symidx)
    if sym is None or sym["section"] not in sections:
        return None
    sec = sections[sym["section"]]
    if not sec["name"].startswith(".text") or sym["value"] != 0 or sec["raw_size"] > 16 or len(sec["relocs"]) != 1:
        return None
    off, target, rtype = sec["relocs"][0]
    code = data[sec["raw_ptr"]:sec["raw_ptr"] + sec["raw_size"]]
    if rtype != coffgen.REL_REL32 or off != 1 or code[:1] != b"\xe9" or any(b not in (0, 0x90) for b in code[1:]) \
            or struct.unpack_from("<i", code, 1)[0] != 0:
        return None
    return names.get(target)


def initialisers(path, parsed, final, resolver, slots):
    """Candidates for the entries of a project object's .CRT$XCU sections, each placed at the retail
    slot holding the address of the initialiser it names. Returns (accepted, rejected, sections,
    consecutive, thunks): the last three count sections with a placed entry, those whose placed entries sit
    in consecutive slots (a translation unit's entries are contiguous in retail), and entries that name
    the initialiser through the compiler's jump thunk."""
    data, sections, symbols, _ = parsed
    names = {idx: n for idx, n, _, _, _, _ in coffgen.read_symbols(final)}
    accepted, rejected, nsec, consecutive, thunks = [], [], 0, 0, 0
    for secno, sec in sections.items():
        if sec["name"] != CRT_INIT:
            continue
        placed = []
        for off, symidx, rtype in section_relocs(final, secno):
            tname = names[symidx]
            addend, = struct.unpack_from("<I", data, sec["raw_ptr"] + off)
            via = jump_thunk_target(data, sections, symbols, symidx, names)
            own = resolver.address(tname)
            if via and (own is None or (own + addend) & 0xFFFFFFFF not in slots):
                tname = via   # a `jmp body` thunk that retail's table does not hold: the entry names the body
            else:
                via = None
            va = resolver.address(tname)
            where = slots.get((va + addend) & 0xFFFFFFFF, []) if va is not None else []
            why = None
            if rtype != DIR32 or addend:
                why = "entry is not a plain 32-bit address"
            elif va is None:
                why = f"initialiser {tname} has no known address"
            elif len(where) != 1:
                why = f"initialiser at 0x{va:X} is {'absent from' if not where else 'repeated in'} retail's table"
            if why:
                rejected.append({"name": tname, "kind": "initialiser", "section": sec["name"], "why": why, "size": 4,
                                 "va": None, "object": path.name})
                continue
            placed.append(where[0])
            thunks += bool(via)
            accepted.append({"names": [tname], "kind": "initialiser", "thunk": bool(via), "va": where[0], "size": 4, "data": bytes(4),
                             "relocs": [(0, tname, rtype)], "object": path.name, "region": "file"})
        if placed:
            nsec += 1
            consecutive += all(b - a == 4 for a, b in zip(placed, placed[1:]))
    return accepted, rejected, nsec, consecutive, thunks


class Regions:
    """Retail's data ranges: file-backed .rdata and .data, and the .data bss tail."""

    def __init__(self, retail):
        r_start, r_vsize, _, _ = retail.by_name[".rdata"]
        d_start, d_vsize, _, d_raw = retail.by_name[".data"]
        self.text_end = retail.text_end()
        self.ranges = [("file", r_start, r_start + r_vsize), ("file", d_start, d_start + d_raw),
                       ("bss", d_start + d_raw, d_start + d_vsize)]

    def locate(self, va, size):
        for name, lo, hi in self.ranges:
            if lo <= va and va + size <= hi:
                return name
        return None

    def reaches_bss(self, va, size):
        """Whether va..va+size starts in .data's file-backed bytes and ends in its bss."""
        return self.ranges[1][1] <= va < self.ranges[1][2] and self.locate(va + size - 1, 1) == "bss"


def assign(accepted, rejected):
    """Drop duplicates and overlaps: returns (pieces sorted by address, rejected).

    Several symbols may carry one definition (a COMDAT every object that uses it defines, an alias):
    a candidate inside an accepted piece whose relocations agree merges into it. Uninitialised
    definitions are trimmed at the next one (the compiler's alignment padding is not retail's)."""
    pieces, bss = [], []
    for cand in sorted(accepted, key=lambda c: (c["va"], -c["size"], c["names"][0], c["object"])):
        group = bss if cand["kind"] == "bss" else pieces
        prev = group[-1] if group else None
        if prev and cand["va"] < prev["va"] + prev["size"]:
            inside = cand["va"] + cand["size"] <= prev["va"] + prev["size"]
            lo = cand["va"] - prev["va"]
            if cand["kind"] == "bss":
                if cand["va"] == prev["va"]:
                    _merge_names(prev, cand, 0)
                    continue
                prev["size"] = cand["va"] - prev["va"]   # the earlier one ends where the next begins
                prev["trimmed"] = True
            elif inside and cand["data"] == prev["data"][lo:lo + cand["size"]] and \
                    sorted(r[0] for r in prev["relocs"] if lo <= r[0] < lo + cand["size"]) == \
                    sorted(r[0] + lo for r in cand["relocs"]):
                _merge_names(prev, cand, lo)
                continue
            else:
                rejected.append({"name": cand["names"][0], "kind": cand["kind"], "section": "", "size": cand["size"],
                                 "va": cand["va"], "object": cand["object"],
                                 "why": f"overlaps {prev['names'][0]} at 0x{prev['va']:X}"})
                continue
        cand["objects"] = [cand["object"]]
        cand["offsets"] = list(cand.get("offsets") or [0] * len(cand["names"]))
        cand["owners"] = [cand["object"]] * len(cand["names"])
        group.append(cand)
    return sorted(pieces + bss, key=lambda c: c["va"]), rejected


def _merge_names(piece, cand, lo):
    """Add the symbols of `cand`, which starts `lo` bytes into `piece`, to the piece: names, offsets and
    the object defining each stay aligned, and a name the piece already has keeps its first entry."""
    have = set(zip(piece["names"], piece["offsets"]))
    for name, off in zip(cand["names"], cand.get("offsets") or [0] * len(cand["names"])):
        if (name, lo + off) not in have and name not in piece["names"]:
            piece["names"].append(name)
            piece["offsets"].append(lo + off)
            piece["owners"].append(cand["object"])
    piece["objects"].append(cand["object"])


def summarise(pieces, rejected, top=8):
    """Counts and bytes by kind of placed pieces and rejected candidates, with the largest rejections."""
    placed, refused = {}, {}
    seen = set()
    unique = []
    for r in rejected:   # one definition is rejected once per object that carries it
        key = (r["kind"], r["name"], r["object"] if TU_SCOPED.match(r["name"]) else None)
        if key not in seen:
            seen.add(key)
            unique.append(r)
    rejected = unique
    for p in pieces:
        e = placed.setdefault(p["kind"], {"symbols": 0, "pieces": 0, "bytes": 0})
        e["symbols"] += len(p["names"])
        e["pieces"] += 1
        e["bytes"] += p["size"]
    reasons = {}
    for r in rejected:
        e = refused.setdefault(r["kind"], {"symbols": 0, "bytes": 0})
        e["symbols"] += 1
        e["bytes"] += r["size"]
        why = re.sub(r"0x[0-9A-F]+|\S*@pin\S*|\S+(?= has no known)", "N", r["why"])
        why = re.sub(r"relocation target .* (has no known address|is at|is not placed)", r"relocation target \1", why)
        reasons[why] = reasons.get(why, 0) + 1
    biggest = sorted(rejected, key=lambda r: -r["size"])[:top]
    return {"placed": placed, "rejected": refused, "reasons": dict(sorted(reasons.items(), key=lambda kv: -kv[1])),
            "largest_rejected": [{k: (f"0x{v:X}" if k == "va" and v is not None else v) for k, v in r.items()}
                                 for r in biggest]}


def verify_image(image, pieces, retail):
    """{(VA, size): [(offset, linked dword, retail dword)]} for the source-placed pieces whose bytes in
    the linked image differ from retail's (the first 16 differing dwords of each)."""
    import compare_image
    sections = compare_image.image_sections(image)
    bad = {}
    for p in pieces:
        if p["data"] is None:
            continue
        for _, va, vsize, data in sections:
            if va <= p["va"] < va + len(data):
                got = data[p["va"] - va:p["va"] - va + p["size"]]
                want = retail.fill(p["va"], p["size"])
                if got != want:
                    diffs = []
                    for off in range(0, p["size"] - 3, 4):
                        if got[off:off + 4] != want[off:off + 4]:
                            diffs.append((off, struct.unpack_from("<I", got, off)[0], struct.unpack_from("<I", want, off)[0]))
                    bad[(p["va"], p["size"])] = diffs[:16]
                break
        else:
            bad[(p["va"], p["size"])] = []
    return bad
