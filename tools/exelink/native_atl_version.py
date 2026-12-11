# SPDX-License-Identifier: MIT
"""Move the compiler-emitted ATL version GUID to its native Init contribution."""

import struct

from coffgen import ALIGN, CLASS_EXTERNAL, REL_DIR32, SCN_CNT_INITIALIZED_DATA, SCN_MEM_READ
from implib import _Names, _coff, _sym
from native_comdats import reorder
from native_guids import ATL_FIRST, ATL_GUIDS, GUID_SIZE
from native_readonly_literals import incoming, read_scalar, resize_readonly
from native_rules_data import section_symbols
from place_reconstructed import Object


NAME = "?GUID_ATLVer30@ATL@@3U_GUID@@A"
ADDRESS = 0x00825CD0
OWNERS = ("webbrowser.obj", "wolpersonainformation2.obj", "wonline.obj")
STARTUP = "?Startup_Chat@@YIHPAUHINSTANCE__@@@Z"
PREVIOUS = "??_C@_05HJJL@PENGO?$AA@"
BOUNDARY = "??_C@_07CNEI@Ra2ts_l?$AA@"


def stage(paths, out, read_retail):
    if not any(p.name in OWNERS for p in paths):
        return paths
    names = {"init.obj", *OWNERS}
    objects = {p.name: Object(p.read_bytes()) for p in paths if p.name in names}
    if objects.keys() != names or sum(p.name in names for p in paths) != len(names):
        raise ValueError("missing native ATL version GUID contributors")

    init = objects["init.obj"]
    boundary = init.externals[BOUNDARY].section
    expected = read_retail(ADDRESS, GUID_SIZE)
    previous, following = (init.coff.sections[init.externals[n].section - 1] for n in (PREVIOUS, BOUNDARY))
    if (previous.data != read_retail(ADDRESS - 8, 6) or following.data != read_retail(ADDRESS + GUID_SIZE, 8)
            or not 0 < previous.number < boundary):
        raise ValueError("unexpected ATL version GUID neighbours")
    for owner in OWNERS:
        obj = objects[owner]
        symbol = obj.externals[NAME]
        if symbol.section <= 0 or symbol.value or symbol.type or obj.extents[symbol.index]:
            raise ValueError("unexpected ATL version GUID definition")
        section = obj.coff.sections[symbol.section - 1]
        refs = set()
        if owner == "wonline.obj":
            entry = obj.externals[STARTUP]
            code = obj.coff.sections[entry.section - 1]
            offset = entry.value + 12
            retail_instruction = bytes.fromhex("C705F864B700") + struct.pack("<I", ADDRESS)
            compiler_instruction = bytes.fromhex("C7057000000000000000")
            if (not code.is_code or read_retail(0x00785376, 10) != retail_instruction
                    or code.data[offset-6:offset+4] != compiler_instruction):
                raise ValueError("unexpected ATL version GUID instruction")
            below = {r.offset: (i, r) for i, r in enumerate(code.relocs)
                     if offset - 4 <= r.offset <= offset}
            if ({at: (r.type, obj.coff.by_index[r.symbol].name) for at, (_, r) in below.items()}
                    != {offset - 4: (REL_DIR32, "?_Module@@3VCComModule@ATL@@A"),
                        offset: (REL_DIR32, NAME)}):
                raise ValueError("unexpected ATL version GUID operand")
            refs.add((code.number, below[offset][0]))
        if (section.name != ".data" or section.data != expected or section.flags != 0xC0401040
                or set(section_symbols(obj, section)) != {symbol.index} or incoming(obj, NAME) != refs):
            raise ValueError(f"unexpected ATL version GUID contribution in {owner}")
        if owner == OWNERS[0]:
            number = init.add_data_section(obj, section)
            init.add_symbol(NAME, 0, number, 0, CLASS_EXTERNAL)
            # add_data_section copies from its donor. Give the new section
            # independent mutable records before retiring the donor below.
            init.headers[-1] = init.headers[-1].copy()
            init.records[-2] = init.records[-2].copy()
        if not resize_readonly(obj, section, b"", True):
            raise ValueError("unable to retire verified ATL version GUID")
        struct.pack_into("<Ih", obj.records[symbol.index], 8, 0, 0)

    # Keep all regular Init contributions in their existing order, and insert
    # the compiled GUID immediately before the first loading-screen string.
    packed = init.build()
    compiled = Object(packed).coff
    targets = [s.number for s in compiled.sections
               if s.name == ".data" and boundary <= s.number < number]
    if not targets or targets[0] != boundary:
        raise ValueError("unexpected Init contribution order")
    init_raw = reorder(packed, compiled, [[number, *targets]])
    if Object(init_raw).externals[NAME].section != boundary:
        raise ValueError("ATL version GUID ordering did not apply")
    directory = out / "retail-atl-version"
    directory.mkdir(parents=True, exist_ok=True)
    for name, obj in objects.items():
        (directory / name).write_bytes(init_raw if name == "init.obj" else obj.build())
    return [directory / p.name if p.name in names else p for p in paths]


def place_dispatch_guid(objects, out, read):
    """Place the first ATL type-library IID before Init's contribution."""
    if not any(path.name in OWNERS for path in objects):
        return objects
    files = {path.name: path for path in objects if path.name in OWNERS}
    if files.keys() != set(OWNERS) or sum(path.name in OWNERS for path in objects) != len(OWNERS):
        raise ValueError("missing or repeated ATL type-library contributors")

    name = ATL_GUIDS[0]
    compiled_value = None
    changed = {}
    for owner, path in files.items():
        obj = Object(path.read_bytes())
        scalar = read_scalar(obj, name, GUID_SIZE, ATL_FIRST, read)
        if scalar is None:
            raise ValueError(f"unverified ATL dispatch GUID in {owner}")
        symbol, section, compiled_value = scalar
        if (symbol.value or len(section.data) != GUID_SIZE
                or set(section_symbols(obj, section)) != {symbol.index}
                or not resize_readonly(obj, section, b"", True)):
            raise ValueError(f"unexpected ATL dispatch GUID contribution in {owner}")
        struct.pack_into("<Ih", obj.records[symbol.index], 8, 0, 0)
        changed[owner] = obj.build()

    before, = (i for i, path in enumerate(objects) if path.name == "init.obj")
    directory = out / "retail-atl-dispatch-guid"
    directory.mkdir(parents=True, exist_ok=True)
    for owner, raw in changed.items():
        (directory / owner).write_bytes(raw)
    names = _Names()
    flags = SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ | ALIGN[8]
    contribution = directory / "atl-dispatch-guid.obj"
    contribution.write_bytes(_coff([(".rdata", flags, compiled_value, [])],
                                   [_sym(names, name, 0, 1, CLASS_EXTERNAL)], bytes(names.table)))
    result = [directory / path.name if path.name in changed else path for path in objects]
    result.insert(before, contribution)
    return result
