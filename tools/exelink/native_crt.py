# SPDX-License-Identifier: MIT
"""Order the native runtime tail without changing archive extraction or COMDAT selection."""
from itertools import product
from pathlib import Path

from coffgen import set_section_names
from crt_ident import archive_entries, code_sections
from imports_native import THUNK


# LINK sorts these after the game's plain .text and before its .text$mmx.
GROUPS = tuple(f".text${major}{minor}" for major, minor in
               product("0123456789abcdefghijk", "0123456789abcdefghijklmnopqrstuvwxyz"))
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


def stage_runtime(archive, directory, rows, labels):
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
            names[section["index"]] = labels[int(row["addr"], 16)]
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


def stage(layout, runtime, imports, directory):
    """Stage archive copies without changing symbols, relocations or section flags."""
    sections, thunks, labels = subsection_order(layout)
    known = {path.name.casefold() for path in runtime}
    if {row["library"].casefold() for row in sections} - known:
        raise ValueError("CRT layout names an archive outside the link")
    directory = Path(directory)
    directory.mkdir(parents=True, exist_ok=True)
    return ([stage_runtime(path, directory, sections, labels) for path in runtime],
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
