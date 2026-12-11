# SPDX-License-Identifier: MIT
"""Order the native runtime tail without changing archive extraction or COMDAT selection."""
from itertools import product
from pathlib import Path, PureWindowsPath

from coffgen import set_alignment, set_section_names
from crt_ident import archive_entries, code_sections
from imports_native import THUNK


# LINK sorts these after the game's plain .text and before its .text$mmx.
GROUPS = tuple(f".text${major}{minor}" for major, minor in
               product("0123456789abcdefghijk", "0123456789abcdefghijklmnopqrstuvwxyz"))
PROGRAM_TAIL = ".text$0"
UNPLACED = ".text$lz"


def subsection_order(layout):
    """Assign a distinct subsection to each known contribution in the library tail."""
    if layout.get("schema") != 1 or layout["unnamed_thunks"]:
        raise ValueError("invalid CRT tail layout")
    base = int(layout["tail_start"], 16)
    sections = layout["sections"]
    thunks = [row for row in layout["thunks"] if int(row["addr"], 16) >= base]
    addresses = [int(row["addr"], 16) for row in [*sections, *thunks]]
    if (len(addresses) > len(GROUPS) or len(set(addresses)) != len(addresses)
            or any(addr < base for addr in addresses) or len({row["name"] for row in thunks}) != len(thunks)):
        raise ValueError("invalid CRT tail order")
    labels = dict(zip(sorted(addresses), GROUPS))
    return sections, {row["name"]: (int(row["addr"], 16), labels[int(row["addr"], 16)]) for row in thunks}, labels


def write_archive(source, destination, edit):
    """Rewrite equal-size payloads, keeping both archive indexes valid byte for byte."""
    original = source.read_bytes()
    data = bytearray(original)
    for index, (name, start, end) in enumerate(archive_entries(original)):
        body = edit(index, name, original[start:end])
        if len(body) != end - start:
            raise ValueError(f"{source.name}({name}): reordered archive member changed size")
        data[start:end] = body
    destination.write_bytes(data)
    return destination


def runtime_alignments(rows, read_retail):
    """Check the alignment fill at the boundary between LIBCMT and COMSUPP."""
    entry = "?_com_issue_error@@YGXJ@Z"
    by_symbol = {name: row for row in rows for name, offset in row["symbols"] if offset == 0}
    if entry not in by_symbol or read_retail is None:
        return {}
    row, previous = by_symbol[entry], by_symbol["_abort"]
    address = int(row["addr"], 16)
    end = int(previous["addr"], 16) + previous["len"]
    alignment = 16
    if (row["library"].casefold() != "comsupp.lib" or not 0 < address - end < alignment
            or address != ((end + alignment - 1) & ~(alignment - 1))
            or read_retail(end, address - end) != b"\xcc" * (address - end)):
        raise ValueError("unexpected alignment between LIBCMT and COMSUPP")
    return {address: alignment}


def stage_runtime(archive, directory, rows, labels, alignments):
    members = {}
    for row in rows:
        if row["library"].casefold() == archive.name.casefold():
            members.setdefault(row["member_index"], []).append(row)

    def order_member(index, name, body):
        code = {section["index"]: section for section in code_sections(body)}
        names = dict.fromkeys(code, UNPLACED)
        for row in members.pop(index, ()):
            section = code.get(row["section"])
            if (row["member"] != name or section is None or
                    (section["size"], section["align"], section["comdat"]) !=
                    (row["len"], row["align"], row["comdat"]) or
                    [(symbol, offset) for symbol, offset, external in section["symbols"] if external] !=
                    [tuple(symbol) for symbol in row["symbols"]]):
                raise ValueError(f"{archive.name}({name}): CRT layout does not match archive section {row['section']}")
            address = int(row["addr"], 16)
            names[section["index"]] = labels[address]
            if address in alignments:
                body = set_alignment(body, section["index"], alignments[address])
        return set_section_names(body, names)

    staged = write_archive(archive, directory / archive.name, order_member)
    if members:
        raise ValueError(f"{archive.name}: CRT layout names absent archive members")
    return staged


def stage_imports(archives, directory, thunks):
    seen = set()

    def order_member(_index, name, body):
        names = {}
        for section in code_sections(body):
            entries = sorted((offset, symbol) for symbol, offset, external in section["symbols"] if external)
            start = thunks.get(entries[0][1]) if entries else None
            if start is None or section["data"] != THUNK * len(entries):
                raise ValueError(f"{name}: unexpected CRT import thunk")
            for index, (offset, symbol) in enumerate(entries):
                target = thunks.get(symbol)
                if (target is None or symbol in seen or offset != index * len(THUNK)
                        or target[0] != start[0] + offset):
                    raise ValueError(f"{name}: CRT import thunk layout differs at {symbol}")
                seen.add(symbol)
            names[section["index"]] = start[1]
        return set_section_names(body, names)

    staged = [write_archive(path, directory / path.name, order_member) for path in archives]
    if missing := thunks.keys() - seen:
        raise ValueError("CRT import thunks absent from archives: " + ", ".join(sorted(missing)))
    return staged



def stage_program_tail(layout, objects, imports, directory, rows, reference):
    """Keep the last VQA body and the first import run in the same LINK group."""
    program = next((path for path in imports if path.name == "native-program-thunks.obj"), None)
    assembly = next((path for path in objects if path.name == "vqa_uncomp.obj"), None)
    if program is None or assembly is None:
        return objects, imports

    start = int(layout["tail_start"], 16)
    early = sorted((int(row["addr"], 16), row["name"])
                   for row in layout["thunks"] if int(row["addr"], 16) < start)
    program_data = program.read_bytes()
    thunks = list(code_sections(program_data))
    if (not early or len(early) != len(thunks)
            or any(address != early[0][0] + n * len(THUNK)
                   or section["data"] != THUNK or section["align"] != 2
                   or [(name, offset) for name, offset, external in section["symbols"] if external]
                   != [(name, 0)]
                   for n, ((address, name), section) in enumerate(zip(early, thunks)))):
        raise ValueError("program import run differs from the CRT layout")

    from hybrid import Retail

    entry = "_OLD_VQA_LCW_Uncompress"
    address, = [row["address"] for row in rows if row["symbol"] == entry
                and row["source"] == "src/vqa_uncomp.asm"]
    assembly_data = assembly.read_bytes()
    tail, = [section for section in code_sections(assembly_data) if (entry, 0, True) in section["symbols"]]
    if (address % 16 or address + tail["size"] != early[0][0]
            or tail["data"] != Retail(reference).fill(address, tail["size"])):
        raise ValueError("final VQA code contribution does not end at the retail import run")

    # LINK rounds the end of a subsection to its maximum alignment. Sharing a
    # subsection avoids padding between the VQA body and the two-byte thunks.
    staged_assembly, staged_program = directory / assembly.name, directory / program.name
    staged_assembly.write_bytes(set_section_names(set_alignment(assembly_data, tail["index"], 16),
                                                  {tail["index"]: PROGRAM_TAIL}))
    staged_program.write_bytes(set_section_names(program_data, {section["index"]: PROGRAM_TAIL
                                                                for section in thunks}))
    return ([staged_assembly if path == assembly else path for path in objects],
            [staged_program if path == program else path for path in imports])

def stage(layout, runtime, imports, directory, *, reference=None):
    """Stage archive copies with verified section order and alignment."""
    sections, thunks, labels = subsection_order(layout)
    known = {path.name.casefold() for path in runtime}
    if {row["library"].casefold() for row in sections} - known:
        raise ValueError("CRT layout names an archive outside the link")
    directory = Path(directory)
    directory.mkdir(parents=True, exist_ok=True)
    read_retail = None
    if reference is not None:
        from hybrid import Retail

        read_retail = Retail(reference).fill
    alignments = runtime_alignments(sections, read_retail)
    return ([stage_runtime(path, directory, sections, labels, alignments) for path in runtime],
            stage_imports(imports, directory, thunks))


def retained_symbols(layout, staged_imports):
    """Keep the retail program thunks and each identified CRT contribution."""
    sections, late_thunks, _ = subsection_order(layout)
    names = set(late_thunks)
    names.update(min(row["symbols"], key=lambda symbol: symbol[1])[0]
                 for row in sections if row["symbols"])
    for path in staged_imports:
        if path.name != "native-program-thunks.obj":
            continue
        for section in code_sections(path.read_bytes()):
            names.update(symbol for symbol, _, external in section["symbols"] if external)
    return sorted(names)


def noref_order_roots(layout):
    """Keep the CD extraction order for startup and locale data under LINK 6."""
    # The default compiler profile needs both roots to reproduce the retail
    # read-only and import extents. Use the same pair for CodeView.
    roots = (
        ("_WinMainCRTStartup", "wincrt0.obj", 0x007CD80F),
        ("___crtLCMapStringW", "w_map.obj", 0x007DA2B6),
    )
    entries = {
        (name, PureWindowsPath(row["member"]).name.lower(), int(row["addr"], 16))
        for row in layout["sections"] if row["library"].lower() == "libcmt.lib"
        for name, offset in row["symbols"] if offset == 0
    }
    if not all(root in entries for root in roots):
        return ()
    return tuple(name for name, _, _ in roots)
