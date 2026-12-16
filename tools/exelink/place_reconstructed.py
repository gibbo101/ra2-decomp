# SPDX-License-Identifier: MIT
"""Put a reconstructed MASM routine back between its grouped C++ neighbours.

The order comes from the manifest, and the insertion point comes from the
compiler's symbols. LINK still chooses addresses and resolves every relocation.
"""

from collections import defaultdict
from pathlib import Path
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32, CS_GRP_CALL, CS_GRP_JUMP
from capstone.x86_const import X86_OP_IMM

from coff import CoffObject
from coffgen import (CLASS_EXTERNAL, CLASS_STATIC, COMDAT_ANY, DT_FUNCTION, I386, REL_DIR32, REL_REL32,
                     SCN_LNK_COMDAT, SCN_LNK_NRELOC_OVFL, read_symbols, section_alignment)


HEADER = struct.Struct("<8sIIIIIIHHI")
RELOCATION = struct.Struct("<IIH")
LINE = struct.Struct("<IH")
SYMBOL_SIZE = 18
UNINITIALIZED_DATA = 0x80
COMDAT_ASSOCIATIVE = 5
CLASS_FUNCTION = 101
DEBUG_SECTION = -2


class Object:
    """An i386 object whose original section and symbol indices remain stable."""

    def __init__(self, raw):
        machine, count, _, symoff, symbol_count, optional_size = struct.unpack_from("<HHIIIH", raw)
        if machine != I386 or optional_size:
            raise ValueError("expected a VC6 i386 object without an optional header")
        self.file_header = bytearray(raw[:20])
        self.headers = [list(HEADER.unpack_from(raw, 20 + HEADER.size * n)) for n in range(count)]
        if any(h[9] & SCN_LNK_NRELOC_OVFL for h in self.headers):
            raise ValueError("extended relocation tables are unsupported")
        self.coff = CoffObject(raw)
        self.extents = {row[0]: row[-1] for row in read_symbols(raw)}
        self.data = [s.data for s in self.coff.sections]
        self.relocations = [[(r.offset, r.symbol, r.type) for r in s.relocs] for s in self.coff.sections]
        self.lines = [[LINE.unpack_from(raw, h[6] + LINE.size * n) for n in range(h[8])]
                      for h in self.headers]
        self.records = [bytearray(raw[symoff + SYMBOL_SIZE * n:symoff + SYMBOL_SIZE * (n + 1)])
                        for n in range(symbol_count)]
        self.strings = bytearray(raw[symoff + SYMBOL_SIZE * symbol_count:])
        self.externals = {s.name: s for s in self.coff.symbols if s.storage == CLASS_EXTERNAL}

    def add_symbol(self, name, value, section, typ, storage, auxiliary=()):
        name = name.encode("latin-1")
        if len(name) > 8:
            field = struct.pack("<II", 0, len(self.strings))
            self.strings.extend(name + b"\0")
        else:
            field = name.ljust(8, b"\0")
        index = len(self.records)
        self.records.append(bytearray(field + struct.pack("<IhHBB", value, section, typ, storage, len(auxiliary))))
        self.records.extend(auxiliary)
        return index

    def section_definition(self, section):
        found = [s for s in self.coff.symbols if s.section == section.number and s.value == 0
                 and s.name == section.name and s.storage == CLASS_STATIC and self.extents[s.index] == 1]
        if len(found) != 1:
            raise ValueError(f"missing unique section definition for {section.name} #{section.number}")
        return found[0]

    def add_data_section(self, donor, section):
        self.headers.append(donor.headers[section.number - 1])
        self.data.append(section.data)
        self.relocations.append([])
        self.lines.append([])
        definition = donor.section_definition(section)
        self.add_symbol(section.name, 0, len(self.headers), definition.type, CLASS_STATIC,
                        (donor.records[definition.index + 1],))
        return len(self.headers)

    def build(self):
        position = 20 + HEADER.size * len(self.headers)
        data, headers, line_offsets = bytearray(), [], {}
        for original, payload, relocations, lines in zip(self.headers, self.data, self.relocations, self.lines):
            if len(relocations) > 65535:
                raise ValueError("too many relocations after inserting reconstructed code")
            h = original.copy()
            h[3] = len(payload)
            h[4] = position + len(data) if payload and not h[9] & UNINITIALIZED_DATA else 0
            if h[4]:
                data.extend(payload)
            h[5] = position + len(data) if relocations else 0
            h[7] = len(relocations)
            for relocation in relocations:
                data.extend(RELOCATION.pack(*relocation))
            h[6] = position + len(data) if lines else 0
            h[8] = len(lines)
            if lines:
                for n, line in enumerate(lines):
                    line_offsets[original[6] + LINE.size * n] = position + len(data)
                    data.extend(LINE.pack(*line))
            headers.append(HEADER.pack(*h))

        # VC6 writes a file pointer to each function's legacy COFF line table in
        # its auxiliary symbol. Symbol-table indices in these records stay valid.
        for symbol in self.coff.symbols:
            if symbol.section > 0 and symbol.type == DT_FUNCTION and self.extents[symbol.index]:
                auxiliary = self.records[symbol.index + 1]
                offset, = struct.unpack_from("<I", auxiliary, 8)
                if offset:
                    if offset not in line_offsets:
                        raise ValueError(f"invalid line table pointer in {symbol.name}")
                    struct.pack_into("<I", auxiliary, 8, line_offsets[offset])

        struct.pack_into("<H", self.file_header, 2, len(headers))
        struct.pack_into("<II", self.file_header, 8, position + len(data), len(self.records))
        struct.pack_into("<I", self.strings, 0, len(self.strings))
        return bytes(self.file_header) + b"".join(headers) + data + b"".join(self.records) + self.strings


def switch_table_end_of_code(cpp, section, start, end):
    """Recognize a VC6 switch pointer table and optional byte-index table at a function tail."""
    labels = {s.index: s.value for s in cpp.coff.symbols
              if s.section == section.number and s.storage == 6 and start <= s.value < end}
    relocs = {r.offset: r for r in section.relocs if start <= r.offset < end}
    references = {labels[r.symbol]: r.offset for r in relocs.values()
                  if r.type == REL_DIR32 and r.symbol in labels and r.offset < labels[r.symbol]}
    for table in sorted(references):
        cursor = table
        while cursor in relocs:
            r = relocs[cursor]
            if r.type != REL_DIR32 or not start <= labels.get(r.symbol, -1) < table:
                break
            if section.data[cursor:cursor + 4] != b"\0" * 4:
                break
            cursor += 4
        targets = (cursor - table) // 4
        if not targets or any(offset >= cursor for offset in relocs):
            continue
        tail = section.data[cursor:end].rstrip(b"\x90\xcc")
        if not tail or (references.get(cursor, table) < table and max(tail) < targets):
            return table
    return end


def check_cut(cpp, section, cut, *, switch_tables=False):
    """Reject relative instructions and implicit section addends that would cross the cut."""
    section_symbol = cpp.section_definition(section)
    if any(index == section_symbol.index for relocs in cpp.relocations for _, index, _ in relocs):
        raise ValueError("a relocation uses the grouped section as its base")
    if any(r.offset < cut < r.offset + 4 for r in section.relocs):
        raise ValueError("a relocation straddles the insertion point")
    disassembler = Cs(CS_ARCH_X86, CS_MODE_32)
    disassembler.detail = True
    relocation_sites = {r.offset for r in section.relocs}
    relocated_bytes = {offset + byte for offset in relocation_sites for byte in range(4)}
    for symbol, code, start, end in cpp.coff.functions():
        if code.number != section.number or end == start:
            continue
        if switch_tables:
            end = switch_table_end_of_code(cpp, section, start, end)
        stop = start
        for instruction in disassembler.disasm(code.data[start:end], start):
            stop = instruction.address + instruction.size
            if not (instruction.group(CS_GRP_JUMP) or instruction.group(CS_GRP_CALL)):
                continue
            if not instruction.operands or instruction.operands[0].type != X86_OP_IMM:
                continue
            if instruction.address + instruction.imm_offset in relocation_sites:
                continue
            target = instruction.operands[0].imm
            if (target < cut) != (instruction.address < cut):
                raise ValueError(f"unrelocated branch crosses the insertion point in {symbol.name}")
        if any(code.data[i] not in (0x90, 0xcc) and i not in relocated_bytes for i in range(stop, end)):
            raise ValueError(f"cannot check the remainder of {symbol.name} for relative branches")


def import_relocations(cpp, asm, routine):
    """Resolve the donor's external and private-data symbols in the combined object."""
    index_by_name = {name: s.index for name, s in cpp.externals.items()}
    translated, sections = {}, {}
    # Private writable payloads can accompany MASM code if copying the
    # section keeps all of its initialized bytes and needs no relocation pass.
    definitions = {s.number: asm.section_definition(s).index for s in asm.coff.sections
                   if s.data and (s.name in {".rdata", ".bss"} or (s.name == ".data" and not s.relocs))}
    for r in routine.relocs:
        if r.type not in {REL_REL32, REL_DIR32} or r.offset + 4 > len(routine.data):
            raise ValueError("unsupported reconstruction relocation")
        if r.symbol in translated:
            continue
        target = asm.coff.by_index[r.symbol]
        if target.storage == CLASS_EXTERNAL and target.section == 0 and target.value == 0:
            if target.name not in index_by_name:
                index_by_name[target.name] = cpp.add_symbol(target.name, 0, 0, target.type, CLASS_EXTERNAL)
            translated[r.symbol] = index_by_name[target.name]
            continue
        if (target.storage != CLASS_STATIC or target.section not in definitions
                or target.index == definitions[target.section] or asm.extents[target.index]):
            raise ValueError(f"unsupported reconstruction relocation target {target.name}")
        if target.section not in sections:
            sections[target.section] = cpp.add_data_section(asm, asm.coff.sections[target.section - 1])
        translated[r.symbol] = cpp.add_symbol(target.name, target.value, sections[target.section],
                                              target.type, CLASS_STATIC)
    return translated, set(sections)


def place_private_string(raw, cpp, asm, routine, imported, following):
    """Place an earlier private literal after the next routine's shared one.

    Recognize the reverse-use order of a single pair of VC6 string literals.
    Keep the usual append order for mixed data or ambiguous references.
    """
    if len(imported) != 1:
        return raw
    private, = imported
    pool = asm.coff.sections[private - 1]
    labels = [s for s in asm.coff.symbols if s.section == private and s.name != pool.name]
    if (pool.name != ".data" or len(labels) != 1 or labels[0].value
            or not labels[0].name.startswith("??_C@") or not pool.data.endswith(b"\0")):
        return raw
    uses = [r for r in sorted(routine.relocs, key=lambda r: r.offset)
            if asm.coff.by_index[r.symbol].name.startswith("??_C@")]
    if (len(uses) != 2 or uses[0].symbol != labels[0].index
            or any(r.type != REL_DIR32 for r in uses)):
        return raw
    shared = cpp.externals.get(asm.coff.by_index[uses[1].symbol].name)
    if not shared or shared.section <= 0 or shared.value:
        return raw
    host = cpp.coff.sections[shared.section - 1]
    if host.name != ".data" or not host.flags & SCN_LNK_COMDAT:
        return raw
    code = cpp.coff.sections[following.section - 1]
    end = min((s.value for s in cpp.externals.values()
               if s.section == following.section and s.value > following.value), default=len(code.data))
    if not any(r.symbol == shared.index and r.type == REL_DIR32 and following.value <= r.offset < end
               for r in code.relocs):
        return raw

    from native_comdats import reorder

    obj = CoffObject(raw)
    tail = [s.number for s in obj.sections if s.name == ".data" and s.number > shared.section]
    return reorder(raw, obj, [[tail[-1], *tail[:-1]]]) if len(tail) > 1 else raw


def insert_routine(cpp_raw, asm_raw, previous, routine_name, following):
    """Combine a single MASM routine with adjacent functions in a grouped object.

    A separate COMDAT or a different physical order is left for the ordinary
    linker path. Once the contiguous group is identified, unsupported object
    contents raise an error rather than silently dropping or rewriting them.
    """
    cpp = Object(cpp_raw)
    left, right, reference = (cpp.externals.get(name) for name in (previous, following, routine_name))
    if not left or not right or not (left.section == right.section > 0):
        return None
    section = cpp.coff.sections[right.section - 1]
    if (not section.is_code or section.flags & SCN_LNK_COMDAT or not left.value < right.value
            or any(s.value > left.value and s.value < right.value for s, code, _, _ in cpp.coff.functions()
                   if code.number == section.number)):
        return None
    asm = Object(asm_raw)
    routine = asm.externals.get(routine_name)
    if not routine or routine.section <= 0 or routine.value != 0:
        raise ValueError(f"missing reconstructed entry symbol {routine_name}")
    donor = asm.coff.sections[routine.section - 1]
    if (not donor.is_code or not donor.data
            or any(s.name != routine_name and s.section > 0 for s in asm.externals.values())
            or (reference and (reference.section != 0 or reference.value != 0 or cpp.extents[reference.index]))):
        raise ValueError(f"unsupported symbol definitions for {routine_name}")
    cut = right.value
    alignment = section_alignment(cpp_raw, section.number)
    if cut % alignment or alignment < section_alignment(asm_raw, donor.number):
        raise ValueError(f"unaligned insertion point for {routine_name}")
    check_cut(cpp, section, cut)
    translated, imported_sections = import_relocations(cpp, asm, donor)
    for s in asm.coff.sections:
        if s.number in imported_sections:
            if s.flags & SCN_LNK_COMDAT or s.relocs or asm.lines[s.number - 1]:
                raise ValueError(f"unsupported private data section {s.name}")
        elif s.number != donor.number and s.data and (not s.name.startswith(".debug") or s.relocs):
            raise ValueError(f"unplaced reconstruction section {s.name}")

    payload = donor.data + b"\xcc" * (-len(donor.data) % alignment)
    n = section.number - 1
    for symbol in cpp.coff.symbols:
        if symbol.section == section.number and symbol.value >= cut:
            struct.pack_into("<I", cpp.records[symbol.index], 8, symbol.value + len(payload))
    if reference:
        struct.pack_into("<IhH", cpp.records[reference.index], 8, cut, section.number, DT_FUNCTION)
    else:
        cpp.add_symbol(routine_name, cut, section.number, DT_FUNCTION, CLASS_EXTERNAL)
    cpp.data[n] = section.data[:cut] + payload + section.data[cut:]
    cpp.relocations[n] = sorted([(r.offset + (len(payload) if r.offset >= cut else 0), r.symbol, r.type)
                                 for r in section.relocs]
                                + [(r.offset + cut, translated[r.symbol], r.type) for r in donor.relocs])
    cpp.lines[n] = [(offset + (len(payload) if line and offset >= cut else 0), line)
                    for offset, line in cpp.lines[n]]
    section_symbol = cpp.section_definition(section)
    aux = cpp.records[section_symbol.index + 1]
    struct.pack_into("<IHH", aux, 0, len(cpp.data[n]), len(cpp.relocations[n]), len(cpp.lines[n]))
    return place_private_string(cpp.build(), cpp, asm, donor, imported_sections, right)



def select_assembly(cpp, asm, routine_name, address, read_retail):
    """Use an exact MASM definition in the conflicting C++ COMDAT's existing slot."""
    first = cpp.externals.get(routine_name)
    second = asm.externals.get(routine_name)
    if not first or not second or min(first.section, second.section) <= 0 or first.value or second.value:
        return None
    host = cpp.coff.sections[first.section - 1]
    donor = asm.coff.sections[second.section - 1]
    if (first.type != DT_FUNCTION or not host.is_code or not donor.is_code
            or not host.flags & SCN_LNK_COMDAT or host.relocs or donor.relocs
            or not donor.data or len(donor.data) > len(host.data)
            or any(s.section > 0 and s.index != second.index for s in asm.externals.values())
            or any(s.number != donor.number and s.data and (not s.name.startswith(".debug$") or s.relocs)
                   for s in asm.coff.sections)):
        return None

    definition = cpp.section_definition(host)
    auxiliary = cpp.records[definition.index + 1]
    if auxiliary[14] != COMDAT_ANY:
        return None
    markers = [s for s in cpp.coff.symbols
               if s.section == host.number and s.index not in (definition.index, first.index)]
    if any(s.storage != CLASS_FUNCTION or s.name not in (".bf", ".lf", ".ef") for s in markers):
        return None

    tail = host.data[len(donor.data):]
    payload = donor.data + tail
    if any(byte not in (0x90, 0xcc) for byte in tail) or payload != read_retail(address, len(host.data)):
        return None

    debug_sections = {}
    for section in cpp.coff.sections:
        if not section.flags & SCN_LNK_COMDAT:
            continue
        symbol = cpp.section_definition(section)
        record = cpp.records[symbol.index + 1]
        if record[14] != COMDAT_ASSOCIATIVE or struct.unpack_from("<H", record, 12)[0] != host.number:
            continue
        if (not section.name.startswith(".debug$")
                or any(s.section == section.number and s.index != symbol.index for s in cpp.coff.symbols)):
            return None
        debug_sections[section.number] = symbol
    removed = {s.index for s in markers} | {s.index for s in debug_sections.values()}
    if any(r.symbol in removed for section in cpp.coff.sections if section.number not in debug_sections
           for r in section.relocs):
        return None

    # Keep symbol indices and COMDAT selection, but discard the C++ source and
    # frame records that describe the body being replaced.
    cpp.data[host.number - 1] = payload
    cpp.lines[host.number - 1] = []
    struct.pack_into("<HI", auxiliary, 6, 0, 0)
    if cpp.extents[first.index]:
        struct.pack_into("<III", cpp.records[first.index + 1], 0, 0, len(donor.data), 0)
    for marker in markers:
        struct.pack_into("<Ih", cpp.records[marker.index], 8, 0, DEBUG_SECTION)
    for number, symbol in debug_sections.items():
        n = number - 1
        cpp.data[n] = b""
        cpp.relocations[n] = []
        cpp.lines[n] = []
        struct.pack_into("<IHHI", cpp.records[symbol.index + 1], 0, 0, 0, 0, 0)
    return cpp.build()


def place(objects, objdir, out, rows, *, read_retail=None):
    """Stage merged link inputs for single-routine reconstructions within one C++ object."""
    by_source = {p.relative_to(objdir).with_suffix("").as_posix(): p for p in objects}
    ordered = sorted(rows, key=lambda r: r["address"])
    donor_counts = defaultdict(int)
    for r in ordered:
        donor_counts[r["source"]] += 1
    used, replacements = set(), {}
    for left, entry, right in zip(ordered, ordered[1:], ordered[2:]):
        src = Path(entry["source"])
        if (src.parent != Path("src/ra2asm") or donor_counts[entry["source"]] != 1
                or left["source"] != right["source"] or Path(left["source"]).suffix != ".cpp"
                or Path(left["source"]).stem != src.stem):
            continue
        cpp = by_source.get(Path(left["source"]).with_suffix("").as_posix())
        donor = by_source.get(src.with_suffix("").as_posix())
        if cpp is None or donor is None:
            continue
        data = replacements[cpp].read_bytes() if cpp in replacements else cpp.read_bytes()
        assembly = donor.read_bytes()
        merged = None
        if read_retail:
            merged = select_assembly(Object(data), Object(assembly), entry["symbol"], entry["address"], read_retail)
        if merged is None:
            merged = insert_routine(data, assembly, left["symbol"], entry["symbol"], right["symbol"])
        if merged is not None:
            target = out / "reconstructed" / cpp.relative_to(objdir)
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(merged)
            replacements[cpp] = target
            used.add(donor)
    return [replacements.get(p, p) for p in objects if p not in used]
