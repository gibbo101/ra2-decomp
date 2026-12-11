# SPDX-License-Identifier: MIT
"""Omit verified extra startup registrations and their unused storage in native links."""

from collections import defaultdict
from hashlib import sha256
from pathlib import Path
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32, CS_GRP_CALL, CS_GRP_JUMP
from capstone.x86_const import X86_OP_IMM

from coff import CoffObject

from coffgen import (CLASS_EXTERNAL, CLASS_STATIC, REL_DIR32, REL_REL32, SCN_LNK_COMDAT, SCN_LNK_NRELOC_OVFL,
                     I386, read_symbols, section_alignment)
from datasource import initialiser_slots
from hybrid import Retail
import paths


# Each entry is a grouped-object artifact absent from the corresponding CD 1.001 module.
INITIALIZERS = {
    "src/emember": "_$E41",
    "src/psystype": "_$E2",
    "src/ptype": "_$E41",
    "src/unvqtblc": "_$E2",
    "src/warhead": "_$E4",
    "src/wonline": "_$E9",
}

# VC6 emits XOR EAX,EAX followed by four relocated dword stores and a RET.
ZERO_RECTANGLE = bytes.fromhex("33c0 a300000000 a304000000 a308000000 a30c000000 c3") + b"\x90" * 9

VOC_SOURCE = "src/voc"
VOCS = "?Vocs@@3V?$DynamicVectorClass@PAVVocClass@@@@A"
VOC_INIT = "_$E68"
VOC_EXIT = "_$E66"
VOC_INIT_HASH = "e8da6dd8676694f5885826c26e45c0f051546bfb08a86b1f5d7a80237becb63a"
VOC_EXIT_HASH = "2ddc5f64e0a2358dc26be1684fc96d7b2d7d7142ca8cd56bc156104569838c8f"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def references(obj, index):
    return [(sec, r) for sec in obj.sections for r in sec.relocs if r.symbol == index]


def proof_for_anchors(obj, code, start, end, rows):
    entries = {row["symbol"]: row["address"] for row in rows}
    ordered = [(s, a, b) for s, sec, a, b in obj.functions() if sec is code and b > a]
    left = next(((s, a) for s, a, b in ordered if b == start), None)
    right = next(((s, a) for s, a, b in ordered if a == end), None)
    if not right:
        return False
    if not left and start == 0:
        # With no preceding function, compare the first two surviving source anchors.
        left, right = right, next(((s, a) for s, a, b in ordered if a > end), None)
        width = 0
    else:
        width = end - start
    if not left or not right:
        return False
    before, after = entries.get(left[0].name), entries.get(right[0].name)
    return before is not None and after is not None and after - before == right[1] - left[1] - width


def proof_for_slots(obj, xcu, slot, rows, retail_slots):
    entries = {row["symbol"]: row["address"] for row in rows}
    other = []
    require(len(xcu.data) == 4 * len(xcu.relocs) and not any(xcu.data), "unexpected CRT data")
    require([r.offset for r in xcu.relocs] == list(range(0, len(xcu.data), 4)), "unexpected CRT slot offsets")
    for r in xcu.relocs:
        require(r.type == REL_DIR32, "unexpected CRT relocation")
        if r.offset != slot.offset:
            where = retail_slots.get(entries.get(obj.by_index[r.symbol].name), ())
            require(len(where) == 1, "missing retail initializer")
            other.append(where[0])
    if not other:
        lo, hi = min(entries.values()), max(entries.values())
        return not any(lo <= target <= hi for target in retail_slots)
    if other != list(range(other[0], other[0] + len(other) * 4, 4)):
        return False
    boundaries = {slot for addr, slots in retail_slots.items() if addr in entries.values() for slot in slots}
    if slot.offset == 0:
        return other[0] - 4 not in boundaries
    if slot.offset == len(xcu.data) - 4:
        return other[-1] + 4 not in boundaries
    return True


def shifted(value, spans):
    """Translate a section offset while rejecting offsets that were removed."""
    delta = 0
    for begin, end in spans:
        if begin <= value < end:
            return None
        if end <= value:
            delta += end - begin
    return value - delta


def rewrite(raw, obj, cuts, discard):
    """Compact section contents in their existing file ranges and fix COFF offsets."""
    result = bytearray(raw)
    table, = struct.unpack_from("<I", raw, 8)
    symbols = read_symbols(raw)
    for number, spans in cuts.items():
        sec = obj.sections[number - 1]
        spans = sorted(spans)
        header = 20 + 40 * (number - 1)
        size, data_at, reloc_at, line_at, _, line_count, flags = struct.unpack_from("<IIIIHHI", raw, header + 16)
        require(not flags & SCN_LNK_NRELOC_OVFL, "extended relocation table")
        payload = bytearray()
        pos = 0
        for begin, end in spans:
            require(pos <= begin < end <= size, "invalid section cut")
            payload.extend(sec.data[pos:begin])
            pos = end
        payload.extend(sec.data[pos:])
        if data_at:
            result[data_at:data_at + len(payload)] = payload
        struct.pack_into("<I", result, header + 16, len(payload))

        relocs = []
        for r in sec.relocs:
            offset = shifted(r.offset, spans)
            if offset is not None:
                width = 2 if r.type == 0xA else 4  # IMAGE_REL_I386_SECTION
                require(shifted(r.offset + width - 1, spans) == offset + width - 1,
                        "relocation straddles a section cut")
                relocs.append((offset, r.symbol, r.type))
        for index, (offset, target, kind) in enumerate(relocs):
            struct.pack_into("<IIH", result, reloc_at + 10 * index, offset, target, kind)
        struct.pack_into("<H", result, header + 32, len(relocs))
        for index in range(line_count):
            at = line_at + 6 * index
            offset, line = struct.unpack_from("<IH", raw, at)
            if line:
                offset = shifted(offset, spans)
                require(offset is not None, "line table addresses the removed span")
                struct.pack_into("<I", result, at, offset)

        definitions = [index for index, name, value, sect, storage, aux in symbols
                       if sect == number and value == 0 and name == sec.name and storage == CLASS_STATIC and aux == 1]
        require(len(definitions) == 1 and not references(obj, definitions[0]), "section is referenced directly")
        definition, = definitions
        struct.pack_into("<IHH", result, table + 18 * (definition + 1), len(payload), len(relocs), line_count)
        for sym in obj.symbols:
            if sym.section != number or sym.index == definition or (sym.storage == 101 and sym.name == ".lf"):
                continue
            value = shifted(sym.value, spans)
            at = table + 18 * sym.index + 8
            if sym.index in discard:
                require(value is None, "discarded symbol outside removed span")
                struct.pack_into("<Ih", result, at, 0, -2)
                result[at + 8] = CLASS_STATIC  # Retain the index as a private debug symbol.
            else:
                require(value is not None, f"{sym.name} identifies the removed span")
                struct.pack_into("<I", result, at, value)

    for sec in CoffObject(result).sections:
        require(not any(r.symbol in discard for r in sec.relocs), "retained relocation uses a removed symbol")
    return bytes(result)


def codeview_cuts(sec, procs, data):
    require(sec.data[:4] == struct.pack("<I", 2), "unexpected CodeView signature")
    cuts = []
    offset = 4
    while offset < len(sec.data):
        length, kind = struct.unpack_from("<HH", sec.data, offset)
        end = offset + length + 2
        require(length >= 2 and end <= len(sec.data), "invalid CodeView record")
        if kind in (0x100A, 0x100B):
            require(sec.data[offset + 4:offset + 16] == bytes(12), "CodeView procedure links by record offset")
        refs = {r.symbol for r in sec.relocs if offset <= r.offset < end}
        if refs & procs:
            require(kind == 0x100A and len(refs) == 1 and refs <= procs, "unexpected CodeView procedure record")
            require(sec.data[end:end + 4] == bytes.fromhex("02000600"), "CodeView scope is not empty")
            cuts.append((offset, end + 4))
        if refs & data:
            require(kind in (0x1007, 0x1008) and len(refs) == 1 and refs <= data, "unexpected CodeView data record")
            cuts.append((offset, end))
        offset = end
    return cuts


def switch_table_end_of_code(obj, section, start, end):
    """Recognize one or more VC6 switch pointer and byte-index tables at a function tail."""
    labels = {s.index: s.value for s in obj.symbols
              if s.section == section.number and s.storage == 6 and start <= s.value < end}
    relocs = {r.offset: r for r in section.relocs if start <= r.offset < end}
    references = {labels[r.symbol]: r.offset for r in relocs.values()
                  if r.type == REL_DIR32 and r.symbol in labels and r.offset < labels[r.symbol]}
    for table in sorted(references):
        if table not in relocs:
            continue
        first = table
        while table < end:
            if references.get(table, first) >= first:
                break
            cursor = table
            while cursor in relocs:
                r = relocs[cursor]
                if r.type != REL_DIR32 or not start <= labels.get(r.symbol, -1) < first:
                    break
                if section.data[cursor:cursor + 4] != bytes(4):
                    break
                cursor += 4
            targets = (cursor - table) // 4
            if not targets:
                break
            following = min((p for p in relocs if p >= cursor), default=end)
            tail = section.data[cursor:following].rstrip(b"\x90\xcc")
            for nop in (bytes.fromhex("8d4900"), bytes.fromhex("8bff")):
                if tail.endswith(nop):
                    tail = tail[:-len(nop)]
            if tail and (references.get(cursor, first) >= first or max(tail) >= targets):
                break
            table = following
        if table == end:
            return first
    return end


def check_cut(obj, section, cut):
    """Reject any unrelocated control transfer across a proposed code cut."""
    require(not any(r.offset < cut < r.offset + 4 for r in section.relocs),
            "relocation straddles a code cut")
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    decoder.detail = True
    sites = {r.offset for r in section.relocs}
    padding = {offset + byte for offset in sites for byte in range(4)}
    for sym, sec, start, end in obj.functions():
        if sec is not section or start == end:
            continue
        end = switch_table_end_of_code(obj, sec, start, end)
        stop = start
        for ins in decoder.disasm(sec.data[start:end], start):
            stop = ins.address + ins.size
            if not (ins.group(CS_GRP_JUMP) or ins.group(CS_GRP_CALL)):
                continue
            if not ins.operands or ins.operands[0].type != X86_OP_IMM or ins.address + ins.imm_offset in sites:
                continue
            require((ins.operands[0].imm < cut) == (ins.address < cut),
                    f"unrelocated branch across the cut in {sym.name}")
        require(all(sec.data[i] in (0x90, 0xCC) or i in padding for i in range(stop, end)),
                f"cannot inspect the complete code of {sym.name}")


def omit(raw, name, rows, retail_slots):
    machine, _, _, _, _, optional = struct.unpack_from("<HHIIIH", raw)
    require(machine == I386 and not optional, "not an i386 COFF object")
    obj = CoffObject(raw)
    auxiliary_counts = {row[0]: row[-1] for row in read_symbols(raw)}
    candidates = {sym.name: sym for sym in obj.symbols if sym.name in (name, "_RECT_NONE")}
    require(len(candidates) == 2, "no extra rectangle initializer")
    init, rect = candidates[name], candidates["_RECT_NONE"]
    for sym in (init, rect):
        require(sym.section > 0 and sym.storage == CLASS_STATIC and not auxiliary_counts[sym.index],
                "initializer and its storage must be private")
    code = obj.sections[init.section - 1]
    bss = obj.sections[rect.section - 1]
    start, end = init.value, init.value + len(ZERO_RECTANGLE)
    require(code.name == ".text" and not code.flags & SCN_LNK_COMDAT and start % 16 == 0
            and code.data[start:end] == ZERO_RECTANGLE, "initializer body is not an empty rectangle")
    require(bss.name == ".bss" and rect.value % 4 == 0 and section_alignment(raw, bss.number) <= 16
            and bss.data[rect.value:rect.value + 16] == bytes(16), "unexpected rectangle storage")
    require(name not in {row["symbol"] for row in rows} and proof_for_anchors(obj, code, start, end, rows),
            "retail code anchors do not prove the initializer is extra")
    own_stores = [(r.offset - start, r.symbol, r.type) for r in code.relocs if start <= r.offset < end]
    require(own_stores == [(n, rect.index, REL_DIR32) for n in (3, 8, 13, 18)], "initializer is not isolated")
    return retire(raw, obj, code, start, end, init, rect, bss, 16, rows, retail_slots, auxiliary_counts)


def retire(raw, obj, code, start, end, init, storage, bss, extent, rows, retail_slots,
           auxiliary_counts, exit_symbol=None):
    usages = references(obj, init.index)
    registrations = [(s, r) for s, r in usages if s.name == ".CRT$XCU"]
    require(len(registrations) == 1 and all(s.name in (".CRT$XCU", ".debug$S", ".debug$F") for s, _ in usages),
            "unexpected initializer reference")
    require(all(s.name == ".debug$S" or (s is code and start <= r.offset < end)
                for s, r in references(obj, storage.index)), "unused storage has other uses")
    xcu, registration = registrations[0]
    require(proof_for_slots(obj, xcu, registration, rows, retail_slots), "retail CRT slots do not prove the extra entry")
    symbols = [s for s in obj.symbols if s.section == xcu.number and s.value == registration.offset
               and s.name.startswith("_$S")]
    require(len(symbols) == 1, "missing private CRT registration symbol")
    slot, = symbols
    require(slot.storage == CLASS_STATIC and not auxiliary_counts[slot.index]
            and all(s.name == ".debug$S" for s, _ in references(obj, slot.index)), "CRT slot has other uses")
    procs = {init.index}
    if exit_symbol:
        require(exit_symbol.storage == CLASS_STATIC and not auxiliary_counts[exit_symbol.index]
                and all(sec.name in (".debug$S", ".debug$F") or
                        (sec is code and start <= ref.offset < exit_symbol.value)
                        for sec, ref in references(obj, exit_symbol.index)), "exit handler has other uses")
        procs.add(exit_symbol.index)
    check_cut(obj, code, start)
    check_cut(obj, code, end)
    removed = procs | {storage.index, slot.index}
    cuts = {
        code.number: [(start, end)],
        xcu.number: [(registration.offset, registration.offset + 4)],
        bss.number: [(storage.value, storage.value + extent)],
    }
    for sec in obj.sections:
        if not any(r.symbol in removed for r in sec.relocs):
            continue
        if sec.name == ".debug$F":
            hits = [r for r in sec.relocs if r.symbol in procs]
            require(len(hits) == len(procs) and all(r.type == 7 and r.offset % 16 == 0 for r in hits),
                    "unexpected FPO entry")
            cuts[sec.number] = [(r.offset, r.offset + 16) for r in hits]
        elif sec.name == ".debug$S":
            cuts[sec.number] = codeview_cuts(sec, procs, {storage.index, slot.index})
    return rewrite(raw, obj, cuts, removed)



def omit_vocs(raw, rows, retail_slots):
    """Retire the empty duplicate Vocs vector, retaining its template bodies."""
    obj = CoffObject(raw)
    symbols = {s.name: s for s in obj.symbols}
    require(all(name in symbols for name in (VOC_INIT, VOC_EXIT, VOCS)), "no extra Vocs registration")
    init, exit_symbol, storage = (symbols[name] for name in (VOC_INIT, VOC_EXIT, VOCS))
    auxiliary_counts = {row[0]: row[-1] for row in read_symbols(raw)}
    require(init.section == exit_symbol.section > 0 and init.storage == CLASS_STATIC
            and storage.section > 0 and storage.storage == CLASS_EXTERNAL
            and not auxiliary_counts[init.index] and not auxiliary_counts[storage.index],
            "unexpected Vocs symbols")
    code = obj.sections[init.section - 1]
    bss = obj.sections[storage.section - 1]
    start, middle, end = init.value, exit_symbol.value, exit_symbol.value + 64
    require(code.name == ".text" and not code.flags & SCN_LNK_COMDAT and start % 16 == 0
            and middle - start == 64 and sha256(code.data[start:middle]).hexdigest() == VOC_INIT_HASH
            and sha256(code.data[middle:end]).hexdigest() == VOC_EXIT_HASH, "unknown Vocs initialization code")
    require(bss.name == ".bss" and storage.value % 4 == 0 and section_alignment(raw, bss.number) <= 8
            and bss.data[storage.value:storage.value + 24] == bytes(24), "unexpected Vocs storage")
    require(not any(VOCS.encode() in sec.data for sec in obj.sections if sec.name == ".drectve"),
            "Vocs is referenced by a linker directive")
    expected = [(position, VOCS, REL_DIR32) for position in (8, 13, 19, 25, 31, 41, 50, 65, 74, 88, 105, 111, 117)]
    expected += [(3, VOC_EXIT, REL_DIR32), (35, "??_7?$DynamicVectorClass@PAVVocClass@@@@6B@", REL_DIR32),
                 (55, "_atexit", REL_REL32), (78, "??_7?$VectorClass@PAVVocClass@@@@6B@", REL_DIR32),
                 (96, "??3@YAXPAX@Z", REL_REL32)]
    relocs = [(r.offset - start, obj.by_index[r.symbol].name, r.type) for r in code.relocs if start <= r.offset < end]
    require(relocs == sorted(expected), "unknown Vocs initialization dependencies")
    require(not {VOC_INIT, VOC_EXIT} & {row["symbol"] for row in rows}
            and proof_for_anchors(obj, code, start, end, rows), "retail code anchors do not prove Vocs is extra")
    return retire(raw, obj, code, start, end, init, storage, bss, 24, rows, retail_slots,
                  auxiliary_counts, exit_symbol)


def stage(objects, objdir, out, rows, prior_stages=()):
    if not paths.RETAIL.is_file() or not paths.TOTALS.is_file():
        return objects
    init_slots = initialiser_slots(Retail(paths.RETAIL))
    sources = defaultdict(list)
    for row in rows:
        source = Path(row["source"]).with_suffix("").as_posix()
        if source in INITIALIZERS or source == VOC_SOURCE:
            sources[source].append(row)
    staged = list(objects)
    roots = (objdir, *prior_stages)
    for index, path in enumerate(objects):
        source = next((path.relative_to(root) for root in roots if path.is_relative_to(root)), None)
        if source is None:
            continue
        rel = source.with_suffix("").as_posix()
        if rel not in sources:
            continue
        try:
            if rel == VOC_SOURCE:
                if any(VOCS.encode() + b"\0" in other.read_bytes() for other in objects if other != path):
                    continue
                raw = omit_vocs(path.read_bytes(), sources[rel], init_slots)
            else:
                raw = omit(path.read_bytes(), INITIALIZERS[rel], sources[rel], init_slots)
        except ValueError:
            continue
        dest = out / "retail-startup" / source
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(raw)
        staged[index] = dest
    return staged
