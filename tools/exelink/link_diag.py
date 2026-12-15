#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Diagnostic link (milestone M0): link every project object with the toolchain
libraries and report what is still missing.

Links the objects indexed by build.py with the VC6 LINK.EXE, the
toolchain LIBCMT/COMSUPP/LIBCPMT and import libraries, and a binkw32.lib built
from tools/exelink/binkw32.def by implib.py. /FORCE lets the link complete with unresolved
externals and duplicate definitions; the output image is a diagnostic
by-product and is NOT an engine build (no layout, no retail addresses).

The report groups unresolved externals by kind: engine functions, data and
globals, vtables and RTTI, CRT/toolchain-library names, and DLL imports. It
needs the toolchain and the object build, never the retail binary.

A strict link also compares every manifest function's linked address with the original's
(report key "layout"). --retail-order gives LINK the objects in the original's module order and
the import libraries before the runtime. It also interleaves reconstructed assembly
with its original neighbours when those functions share a grouped C++ section.
--opt replaces the /OPT switches. --keep-manifest adds
/INCLUDE for every manifest function an object defines externally, so /OPT:REF discards only
the COMDATs the original does not contain. With --retail-order it also compares the data
(report key "data_layout", data_layout.py) with the original's addresses that a source-data
link recorded in --placement (default build/exelink/hybrid/placement.json). With that file,
--retail-order also places data-only objects between their original neighbours when their
contributions can be verified. It binds verified project vtable slots to the original game's
pure virtual handler.

--retail-debug links /DEBUG /PDB:NONE, which stores the original's debug directory. --retail-imports
stages the descriptor and lookup tables in retail order. With --retail-order it
places the program thunks in their recorded order and keeps the CRT thunks in archives.
With a prepared CRT tail layout, --retail-link interleaves those thunks with the runtime
sections using ordered COFF subsections. --crt-layout can supply a prepared layout explicitly.
--retail-link combines --retail-order, --retail-debug, --retail-imports and artwork from the original.

Usage:
  tools/exelink/build.py
  tools/exelink/link_diag.py --objdir OBJDIR [--strict [--retail-order [--placement FILE]] [--opt ARG]...
                             [--keep-manifest] [--retail-debug] [--retail-imports] [--retail-link]]
                             [--out DIR] [--json FILE]
"""

import argparse
from collections import defaultdict
from functools import cache
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

import implib
import order_probe
import place_reconstructed
from verify_vtable import parse_coff, VerifyError
import paths  # noqa: E402


ROOT = Path(__file__).resolve().parents[2]
TOOL_LIBS = ["LIBCMT.LIB", "COMSUPP.LIB", "LIBCPMT.LIB"]
IMPORT_LIBS = ["KERNEL32.LIB", "USER32.LIB", "GDI32.LIB", "ADVAPI32.LIB", "SHELL32.LIB",
               "OLE32.LIB", "OLEAUT32.LIB", "WINMM.LIB", "WSOCK32.LIB", "DDRAW.LIB",
               "DSOUND.LIB", "VERSION.LIB", "COMCTL32.LIB", "IMM32.LIB"]
LINK_FLAGS = ["/NOLOGO", "/SUBSYSTEM:WINDOWS", "/FIXED", "/BASE:0x400000",
              "/INCREMENTAL:NO", "/MACHINE:IX86"]
# CodeView kept in the image rather than a PDB: LINK writes the MISC, FPO and CodeView debug
# directory after the IAT in .rdata, as in the original.
RETAIL_DEBUG = ["/DEBUG", "/PDB:NONE"]
# Retail code range of the statically linked CRT and COMSUPP block. A
# placeholder FUN_<addr> inside it names a toolchain-library function.
CRT_CODE = (0x7C8A8E, 0x7E1000)
ADDRESS = re.compile(r"(?:FUN_|DAT_|_)(00[0-9A-Fa-f]{6})(?![0-9A-Fa-f])")
KINDS = ["function", "data", "vtable", "crt", "import"]

UNRESOLVED = re.compile(r'^(?P<obj>.*?) : (?:error|warning) LNK20(?:01|19): unresolved external symbol '
                        r'(?:"(?P<text>.*)" \((?P<msym>[^()]+)\)|(?P<sym>\S+))\s*$')
DUPLICATE = re.compile(r'^(?P<obj>.*?) : (?:error|warning) LNK2005: (?:"(?P<text>.*)" \((?P<msym>[^()]+)\)|(?P<sym>\S+)) '
                       r'already defined in (?P<other>\S+)\s*$')
CALLCONV_FN = re.compile(r"__(?:thiscall|cdecl|stdcall|fastcall) [^(*]*\(")
REL32 = 0x14
SCN_COMDAT = 0x1000
SCN_UNINITIALISED = 0x80
STORAGE_STATIC = 3


def wine_path(path):
    return "Z:" + str(Path(path).resolve()).replace("/", "\\")


def toolenv():
    vc6 = paths.VC6
    env = dict(os.environ)
    env.setdefault("WINEPREFIX", str(paths.WINEPREFIX))
    env.setdefault("WINEDEBUG", "-all")
    env["WINEPATH"] = str(paths.BIN)
    env["LIB"] = str(paths.LIBDIR)
    return vc6, env


def archive_symbols(path):
    """Public symbol names from a COFF archive's first linker member."""
    data = Path(path).read_bytes()
    if not data.startswith(b"!<arch>\n"):
        raise ValueError(f"{path} is not a COFF archive")
    size = int(data[8 + 48:8 + 58])
    body = data[68:68 + size]
    count = struct.unpack_from(">I", body)[0]
    names = body[4 + 4 * count:].split(b"\0")[:count]
    return {n.decode("latin-1") for n in names}


def parse_link_log(text):
    """Unresolved symbols -> (undecorated text or None, referencing objects); duplicates."""
    unresolved = {}
    duplicates = {}
    for line in text.splitlines():
        m = UNRESOLVED.match(line.strip())
        if m:
            sym = m.group("msym") or m.group("sym")
            entry = unresolved.setdefault(sym, {"text": m.group("text"), "objects": set()})
            entry["objects"].add(m.group("obj"))
            continue
        m = DUPLICATE.match(line.strip())
        if m:
            sym = m.group("msym") or m.group("sym")
            duplicates.setdefault(sym, set()).update({m.group("obj"), m.group("other")})
    return unresolved, duplicates


def called_relatively(sym, objects):
    """True when any referencing object has a REL32 (call/jump) relocation to sym."""
    for obj in objects:
        try:
            _, sections, symbols, _ = parse_coff(obj)
        except (OSError, VerifyError):
            continue
        indices = {i for i, s in symbols.items() if s["name"] == sym}
        for section in sections.values():
            if any(kind == REL32 and idx in indices for _, idx, kind in section["relocs"]):
                return True
    return False


def classify(sym, text, library_names, objects=()):
    if sym.startswith("__imp_"):
        return "import"
    if sym in library_names:
        return "crt"
    if sym.startswith(("??_7", "??_8", "??_R")) or re.match(r"^[?_]?VT_[0-9A-Fa-f]{8}", sym):
        return "vtable"
    if sym.startswith("?"):
        if text is not None:
            return "function" if CALLCONV_FN.search(text) else "data"
        return "function" if re.search(r"@@[A-Z]", sym) and not re.search(r"@@[0-4]", sym) else "data"
    if re.match(r"^_?(?:\?)?DAT_[0-9A-Fa-f]{8}", sym):
        return "data"
    fun = re.match(r"^[_@]?FUN_([0-9A-Fa-f]{8})", sym)
    if fun and CRT_CODE[0] <= int(fun.group(1), 16) < CRT_CODE[1]:
        return "crt"
    if fun or re.match(r"^[_@][^@]+@\d+$", sym):
        return "function"
    return "function" if called_relatively(sym, objects) else "data"


def build_bink_lib(vc6, env, out):
    lib = out / "binkw32.lib"
    implib.build_from_def(paths.BINKDEF, lib)
    return lib


def object_paths(objdir):
    import build

    index = json.loads((objdir / "objects.json").read_text(encoding="utf-8"))
    if index.get("success") is False:
        raise ValueError("object index records an unsuccessful build; rebuild first")
    # Older build.py indices contain only entries, including after a partial build.
    expected = {src.relative_to(paths.ROOT).as_posix() for src in build.sources()}
    items = index["objects"]
    if len(items) != len(expected) or {item["source"] for item in items} != expected:
        raise ValueError("object index does not cover every project source; rebuild first")
    objects = []
    for item in items:
        obj = objdir / Path(item["source"]).with_suffix(".obj")
        if obj != objdir / item["object"] or not obj.is_file():
            raise ValueError(f"missing or incorrect object for {item['source']}")
        objects.append(obj)
    return objects


def project_rows():
    import prepare

    return [{"address": int(r["addr"], 16), "size": int(r["len"], 16), "symbol": r["sym"], "source": r["tu"]}
            for r in prepare.manifest_rows()]


def pooled_string(section, definitions):
    return (section.name == ".data" and section.flags & SCN_COMDAT and len(definitions) == 1
            and definitions[0].value == 0 and definitions[0].name.startswith("??_C@"))


def readonly_definition(path):
    """Name and size of a data-only object's single read-only definition, if proved by COFF."""
    from coff import CoffObject, STORAGE_EXTERNAL

    obj = CoffObject(path.read_bytes())
    sections = [sec for sec in obj.sections
                if sec.data and not sec.name.startswith((".debug$", ".drectve"))]
    definitions = defaultdict(list)
    for sym in obj.symbols:
        if sym.section > 0 and sym.storage == STORAGE_EXTERNAL:
            definitions[sym.section].append(sym)
    readonly = []
    for sec in sections:
        names = definitions[sec.number]
        if sec.name == ".rdata" and len(names) == 1 and names[0].value == 0:
            readonly.append((names[0].name, len(sec.data)))
        elif not pooled_string(sec, names):
            return None  # LINK pools the string COMDATs. Other contributions need their own evidence.
    return readonly[0] if len(readonly) == 1 else None


def order_readonly_objects(ordered, code_objects, placement):
    """Place verified read-only objects without changing the relative order of code objects."""
    owners = defaultdict(list)
    for path in ordered:
        owners[path.name.lower()].append(path)
    spans = defaultdict(list)
    for section, start, size, name, _, owner in placement["symbols"]:
        matches = owners[owner.lower()]
        if section == ".rdata" and size > 0 and len(matches) == 1:
            spans[matches[0]].append((start, start + size, name))

    regions = [(start, end, path) for path, symbols in spans.items()
               for start, end, _ in symbols]
    anchors = [(start, end, path) for start, end, path in regions if path in code_objects]
    ranks = {path: i for i, path in enumerate(ordered)}
    inserts = defaultdict(list)
    moved = set()
    for path in ordered:
        if path in code_objects or len(spans[path]) != 1:
            continue
        start, end, name = spans[path][0]
        if readonly_definition(path) != (name, end - start):
            continue
        if any(owner != path and a < end and b > start for a, b, owner in regions):
            continue
        # Use the nearest completed contribution on each side. Leave ambiguous
        # boundaries and data whose neighbours disagree with the code order alone.
        left = max((b for _, b, _ in anchors if b <= start), default=None)
        right = min((a for a, _, _ in anchors if a >= end), default=None)
        before = {p for _, b, p in anchors if b == left}
        after = {p for a, _, p in anchors if a == right}
        if len(before) == 1 and len(after) == 1:
            first, last = next(iter(before)), next(iter(after))
            if ranks[first] < ranks[last]:
                inserts[first].append((start, path))
                moved.add(path)
    return [item for path in ordered if path not in moved
            for item in (path, *(p for _, p in sorted(inserts[path])))]


def order_writable_objects(ordered, code_objects, placement):
    """Place objects with one .data block using their complete range and verified neighbours."""
    from coff import CoffObject, STORAGE_EXTERNAL

    owners = defaultdict(list)
    for path in ordered:
        owners[path.name.lower()].append(path)

    @cache
    def object_info(path):
        obj = CoffObject(path.read_bytes())
        external = defaultdict(list)
        for sym in obj.symbols:
            if sym.section > 0 and sym.storage == STORAGE_EXTERNAL:
                external[sym.section].append(sym)
        contributions = {sec.number: sec for sec in obj.sections if sec.data
                         and not sec.name.startswith((".debug$", ".drectve"))
                         and not pooled_string(sec, external[sec.number])}
        plain = {num: len(sec.data) for num, sec in contributions.items()
                 if sec.name == ".data" and not sec.is_code
                 and not sec.flags & (SCN_COMDAT | SCN_UNINITIALISED)}
        definitions = {sym.name: (sym.value, plain[sym.section]) for sym in obj.symbols
                       if sym.section in plain and sym.storage in (STORAGE_EXTERNAL, STORAGE_STATIC)
                       and sym.name != ".data"}
        # A recorded TypeDescriptor gives an additional boundary even though
        # LINK retains that definition as a .data COMDAT.
        for num, sec in contributions.items():
            if sec.name == ".data" and sec.flags & SCN_COMDAT and not sec.is_code:
                for sym in external[num]:
                    if sym.value == 0 and sym.name.startswith("??_R0"):
                        definitions[sym.name] = (0, len(sec.data))
        extent = next(iter(plain.values())) if len(contributions) == len(plain) == 1 else 0
        strings = {external[sec.number][0].name: len(sec.data) for sec in obj.sections
                   if pooled_string(sec, external[sec.number])}
        return definitions, extent, strings

    evidence = [(start, start + size, name, owners[owner.lower()])
                for section, start, size, name, kind, owner in placement["symbols"]
                if section == ".data" and kind in ("global", "rtti") and size > 0
                and owner.lower() in owners]
    candidates = {}
    for path in ordered:
        if path in code_objects or not any(path in paths for _, _, _, paths in evidence):
            continue
        definitions, extent, _ = object_info(path)
        if not extent:
            continue
        spans = sorted((start, end, name) for start, end, name, paths in evidence if paths == [path])
        if not spans:
            continue
        start = spans[0][0]
        cursor = start
        for lo, hi, name in spans:
            if lo != cursor or definitions.get(name) != (lo - start, extent):
                break
            cursor = hi
        else:
            if cursor == start + extent:
                candidates[path] = (start, cursor)
    if not candidates:
        return ordered

    anchors = []
    for lo, hi, name, paths in evidence:
        # The object name alone may name both an archived and a reconstructed
        # object. Require a matching current definition in the relevant section.
        providers = []
        for path in paths:
            if path in code_objects:
                field = object_info(path)[0].get(name)
                if field and hi - lo <= field[1] - field[0]:
                    providers.append(path)
        if len(providers) == 1:
            anchors.append((lo, hi, providers[0]))

    ranks = {path: index for index, path in enumerate(ordered)}
    inserts = defaultdict(list)
    moved = set()
    # Some tables follow a string pool without a gap. Inserting them just
    # before the next global lets intervening aligned objects split the pair.
    strings = defaultdict(list)
    for section, lo, size, name, kind, owner in placement["symbols"]:
        if section == ".data" and kind == "string" and size > 0:
            strings[lo + size].append((owner.lower(), name, size))
    for path, (start, end) in candidates.items():
        if any(lo < end and hi > start for lo, hi, _ in anchors):
            continue
        if any(other != path and lo < end and hi > start
               for other, (lo, hi) in candidates.items()):
            continue
        left = max((hi for _, hi, _ in anchors if hi <= start), default=None)
        right = min((lo for lo, _, _ in anchors if lo >= end), default=None)
        before = {owner for _, hi, owner in anchors if hi == left}
        after = {owner for lo, _, owner in anchors if lo == right}
        if len(before) == len(after) == 1:
            first, last = next(iter(before)), next(iter(after))
            if ranks[first] < ranks[last]:
                if len(strings[start]) == 1:
                    owner, name, size = strings[start][0]
                    matches = [p for p in owners[owner] if p in code_objects
                               and object_info(p)[2].get(name) == size]
                    if len(matches) == 1 and ranks[first] <= ranks[matches[0]] < ranks[last]:
                        last = ordered[ranks[matches[0]] + 1]
                inserts[last].append((start, path))
                moved.add(path)
    result = []
    for path in ordered:
        result.extend(item for _, item in sorted(inserts[path]))
        if path not in moved:
            result.append(path)
    return result


def retail_object_order(objdir, objects, rows, placement=None):
    sources = [o.relative_to(objdir).with_suffix("").as_posix() for o in objects]
    stems = {Path(r["source"]).with_suffix("").as_posix(): r["source"] for r in rows}
    ordered = order_probe.retail_order([stems.get(s, s) for s in sources], rows,
                                       order_probe.read_modules(paths.ROOT / "data/modules.csv"))
    paths_in_order = [objdir / Path(s).with_suffix(".obj") for s in ordered]
    if placement is None:
        return paths_in_order
    code_objects = {objdir / Path(s).with_suffix(".obj") for s in stems}
    paths_in_order = order_readonly_objects(paths_in_order, code_objects, placement)
    return order_writable_objects(paths_in_order, code_objects, placement)


def warn_vc6_dxguid(found):
    """Detect the individual VC6 archive members actually extracted by LINK."""
    members = {(owner, name) for owner, name in found
               if owner == "dxguid.obj" or owner.startswith("guid") and re.fullmatch(r"guid[0-9]+\.obj", owner)}
    if members == {("guid3.obj", "_IID_IDirectDraw2"), ("guid31.obj", "_IID_IDirect3D2"),
                   ("guid34.obj", "_IID_IDirect3DHALDevice"), ("guid39.obj", "_IID_IDirect3DTexture2")}:
        from native_sdk_guids import DXGUID_COUNT, GUID_SIZE

        gap = (DXGUID_COUNT - len(members)) * GUID_SIZE
        print(f"link_diag: warning: VC6 DXGUID.LIB contributed {len(members)} of {DXGUID_COUNT} retail GUIDs "
              f"({gap} fewer .rdata bytes). Set RA2_DXGUID_LIB to the DirectX Foundations 6.1 SDK's DXGUID.LIB.",
              file=sys.stderr)


def layout_report(map_path, rows, *, retail_order=False):
    """The function layout and each manifest function's linked address, by original address."""
    found = order_probe.map_symbols(map_path.read_text(encoding="latin-1"))
    if retail_order:
        warn_vc6_dxguid(found)
    linked, moved = order_probe.resolve(rows, found)
    result = order_probe.layout(rows, linked)
    result["supplied_by_other_object"] = len(moved)
    return result, linked


def data_layout_report(out, objects, linked, placement):
    """Data layout against a source-data link's placement, or None when it or the original is absent."""
    if not placement.is_file() or not paths.RETAIL.is_file():
        return None
    import data_layout

    report_file = placement.with_name("link_report.json")
    thunks = json.loads(report_file.read_text()).get("thunk_names", []) if report_file.is_file() else []
    return data_layout.report(json.loads(placement.read_text()), paths.RETAIL.read_bytes(),
                              (out / "strict.exe").read_bytes(), (out / "strict.map").read_text(encoding="latin-1"),
                              objects, linked, thunks,
                              archives=[paths.LIBDIR / name for name in TOOL_LIBS])


def print_data_layout(data):
    for name, s in data["sections"].items():
        drift = s["first_drift"]
        print(f"data {name}: {s['exact']}/{s['known']} at their original offset, {s['placed']} placed, "
              f"{s['in_order']}/{s['addresses']} addresses in original order, "
              f"{s['exact_spacings']}/{max(s['addresses'] - 1, 0)} spacings exact")
        print("  first drift: " + (f"0x{drift[0]:08X} {drift[2]} ({drift[3]}) linked at 0x{drift[1]:08X}"
                                   if drift else "none")
              + f"; modules {s['modules']['in_order']}/{s['modules']['modules']} in order, "
              f"{s['modules']['internally_exact']} keep their spacing")
        breaks = s["spacing_breaks"]
        print(f"  spacing breaks: {breaks.get('inside a module', 0)} inside a module, "
              f"{breaks.get('between modules', 0)} between modules; not found: "
              + (", ".join(f"{k} {v}" for k, v in s["not_found_by_archive"].items()) or "none"))
    vtables = data.get("vtable_targets")
    if vtables is not None:
        print(f"vtable targets: {vtables['matching']}/{vtables['slots']} match, "
              f"{vtables['unresolved']} unresolved, {vtables['mismatched']} mismatched")
        drift = vtables["first_mismatch"]
        if drift:
            print(f"  first mismatch: {drift['table']} +0x{drift['offset']:X} at "
                  f"0x{drift['linked_slot']:08X} points to 0x{drift['actual']:08X}, "
                  f"expected 0x{drift['expected']:08X}")
    ini, imp, thunks = data["initialisers"], data["imports"], data["import_thunks"]
    print(f"initialisers: {ini['exact_slot']}/{ini['original_slots']} in their original slot, {ini['in_order']} "
          f"in order; {ini['linked_slots']} linked slots, {len(ini['linked_without_original_slot'])} with no original")
    print(f"imports: {imp['found']}/{imp['functions']} found, {imp['slot_exact']} in their original IAT slot; "
          f"DLL order {'equal' if imp['dll_order_equal'] else 'differs'}, "
          f"{imp['dlls_with_equal_function_order']}/{imp['dlls']} DLLs keep their function order")
    print(f"import thunks: {thunks['exact']}/{thunks['known']} at their original address, {thunks['in_order']} in order")
    print("unmeasured: " + ", ".join(f"{k} {v}" for k, v in data["project_data_without_original_address"].items())
          + " project data symbols with no original address; original bytes no source places: "
          + ", ".join(f"{k} {v}" for k, v in data["original_bytes_without_source"].items()))
    for name, gaps in data["file_backed_gaps"].items():
        print(f"  {name} uncovered file-backed bytes: {gaps['bytes']} ({gaps['nonzero']} nonzero)")
    for name, s in data["headers"]["sections"].items():
        print(f"  {name:<7} original {s['original'][1] if s['original'] else '-':>8}  "
              f"linked {s['linked'][1] if s['linked'] else '-':>8}")
    differ = [name for name, (a, b) in data["headers"].get("fields", {}).items() if a != b]
    if "fields" in data["headers"]:
        print("header fields that differ: " + (", ".join(differ) or "none"))


def manifest_includes(objects, rows):
    from coff import CoffObject, STORAGE_EXTERNAL

    wanted = {r["symbol"] for r in rows}
    found = set()
    for path in objects:
        found.update(s.name for s in CoffObject(path.read_bytes()).symbols
                     if s.section > 0 and s.storage == STORAGE_EXTERNAL and s.name in wanted)
    return [f'"/INCLUDE:{name}"' for name in sorted(found)]


def stage_retail_inputs(objects, objdir, out, placement):
    """The objects in retail order, with each verified per-object code and data restoration staged."""
    import grouped_aliases
    import native_bss
    import native_wol_bss
    import native_callbacks
    import native_comdats
    import native_cpu_data
    import native_fastmath
    import native_mapgen_literal
    import native_purecall
    import native_readonly_data
    import native_alphashape
    import native_readonly_literals
    import native_startup
    import native_stats_bss
    import native_voc
    import retail_aliases
    import prepare
    from check import decorated_addresses
    from hybrid import Retail

    rows = project_rows()
    read_retail = Retail(paths.RETAIL).fill if paths.RETAIL.is_file() else None
    objects = retail_object_order(objdir, objects, rows, placement)
    # Stages that find their objects by source path also accept the copies earlier stages wrote.
    objects = place_reconstructed.place(objects, objdir, out, rows, read_retail=read_retail)
    objects = native_comdats.stage(objects, objdir, out, rows)
    prior = (out / "reconstructed", out / "ordered-comdats")
    objects = grouped_aliases.stage(objects, objdir, out, prepare.manifest_rows(),
                                    decorated_addresses(), prior)
    prior += (out / "folded-aliases",)
    objects = retail_aliases.stage(objects, objdir, out, paths.ROOT / "data/manifest.csv", prior)
    prior += (out / "retail-aliases",)
    objects = native_purecall.stage(objects, objdir, out, placement, prior)
    prior += (out / "retail-purecall",)
    objects = native_startup.stage(objects, objdir, out, rows, prior)
    objects = native_callbacks.stage(objects, out, rows)
    objects = native_voc.stage(objects, out, rows)
    objects = native_bss.stage(objects, objdir, out, placement)
    compact = any(p.parent.name == "retail-wol-bss" and p.name == "wonline.obj" and
                  native_wol_bss.has_late_storage(p.read_bytes()) for p in objects)
    objects = native_cpu_data.stage(objects, out, read_retail, compact=compact)
    objects = native_fastmath.stage(objects, out)
    objects = native_stats_bss.stage(objects, out, placement)
    objects = native_readonly_data.stage(objects, out)
    if read_retail is not None:
        import native_techno_literals
        objects = native_techno_literals.stage(objects, out, rows, read_retail)
        objects = native_readonly_literals.stage(objects, out, rows, read_retail)
        objects = native_alphashape.stage(objects, out, rows, read_retail)
        objects = native_mapgen_literal.stage(objects, out, rows, read_retail)
        objects = native_readonly_literals.stage_tile_patch_weight(objects, out, rows, read_retail)
    return objects


def stage_retail_data(objects, objdir, out, placement):
    """Staged copies that restore retail data contributions after the code order is fixed."""
    import native_astar_data
    import native_base_layout
    import native_control_layout
    import native_radar_layout
    import native_empty_strings
    from hybrid import Retail
    import native_filename_pools
    import native_guids
    import native_inheritance
    import native_network_ports
    import native_rtti
    import native_rules_data
    import native_scalar_data
    import native_wol_data
    import winasm_order

    objects = native_guids.stage(objects, out)
    objects = native_scalar_data.stage(objects, out)
    objects = native_rules_data.stage(objects, out)
    objects = native_inheritance.stage(objects, out)
    # Verify the Building and Foot RTTI records against the restored base classes.
    objects = native_rtti.stage(objects, out, placement)
    objects = native_astar_data.stage(objects, out)
    objects = native_network_ports.stage(objects, out)
    objects = native_filename_pools.stage(objects, out)
    rows = project_rows()
    read_retail = Retail(paths.RETAIL).fill if paths.RETAIL.is_file() else None
    objects = native_base_layout.stage(objects, out, rows, read_retail)
    objects = native_wol_data.stage(objects, out, placement, rows)
    if read_retail is not None:
        objects = native_network_ports.stage_ipx(objects, out, read_retail)
        objects = native_control_layout.stage(objects, out, rows, read_retail)
        objects = native_radar_layout.stage(objects, out, rows, read_retail)
    objects = native_empty_strings.stage(objects, out, placement, read_retail)
    if read_retail is not None:
        objects = native_guids.stage_browser(objects, out, read_retail)
    return winasm_order.stage(objects, objdir, out, rows)


def run_link(objdir, out, strict=False, artwork_from=None, retail_order=False, opt=None, keep=False,
             debug=False, retail_imports=False, crt_layout=None, placement=None):
    vc6, env = toolenv()
    out.mkdir(parents=True, exist_ok=True)
    objects = object_paths(objdir)
    if retail_order:
        objects = stage_retail_inputs(objects, objdir, out, placement)
    includes = manifest_includes(objects, project_rows()) if keep else []
    rsp = out / "link.rsp"
    image = out / ("strict.exe" if strict else "diag.exe")
    image.unlink(missing_ok=True)
    image.with_suffix(".map").unlink(missing_ok=True)
    flags = ["/OPT:REF", "/OPT:NOICF"] if strict else ["/FORCE", "/OPT:NOREF"]
    if opt:
        flags = [f for f in flags if not f.startswith("/OPT:")] + ["/OPT:" + o for o in opt]
    lines = LINK_FLAGS + flags + (RETAIL_DEBUG if debug else [])
    if retail_order and "/OPT:REF" in flags:
        import native_guids

        lines.extend(f'"/INCLUDE:{name}"' for name in native_guids.retained_atl_guids(objects))
    lines += [f'"/OUT:{wine_path(image)}"', f'"/MAP:{wine_path(image.with_suffix(".map"))}"']
    lines += includes
    if artwork_from is not None:
        import native_resources
        resources = native_resources.build(artwork_from, out)
        lines.append(f'"{wine_path(resources)}"')
    if retail_order:
        objects = stage_retail_data(objects, objdir, out, placement)
    runtime = TOOL_LIBS
    staged = []
    if retail_imports:
        import imports_native
        catalog = paths.ROOT / "data/library.csv" if retail_order else None
        staged, archives = imports_native.stage(paths.RETAIL, paths.LIBDIR, out / "native-imports",
                                                 IMPORT_LIBS + ["binkw32.lib"], catalog)
        if crt_layout is not None:
            import native_crt
            layout = json.loads(crt_layout.read_text())
            writable = paths.ROOT / "data/native_crt_writable.csv" if retail_order else None
            readonly = paths.ROOT / "data/native_crt_readonly.csv" if retail_order else None
            from native_crt_common import common_definitions

            commons = common_definitions(objects, paths.LIBDIR / "LIBCMT.LIB", placement) if retail_order else None
            staged_runtime, archives = native_crt.stage(layout, [paths.LIBDIR / name for name in TOOL_LIBS],
                                                       archives, out / "native-crt", reference=paths.RETAIL,
                                                       order_bss=commons is not None,
                                                       retained_bss=commons is not None and "/OPT:NOREF" in flags,
                                                       writable_layout=writable, readonly_layout=readonly)
            if retail_order:
                objects, staged = native_crt.stage_program_tail(
                    layout, objects, staged, out / "native-crt", project_rows(), paths.RETAIL)
            if commons is not None:
                common_obj = out / "native-crt" / "commons.obj"
                common_obj.write_bytes(commons)
                staged = [*staged, common_obj]
                # Under NOREF, setlocal.obj's staged COMMON counters do not pull in its code.
                if "/OPT:NOREF" in flags:
                    lines.insert(0, '"/INCLUDE:_setlocale"')
            if keep:
                roots = native_crt.retained_symbols(layout, staged, order_callbacks=retail_order and "/OPT:REF" in flags)
                lines.extend(f'"/INCLUDE:{name}"' for name in roots)
            elif retail_order and "/OPT:NOREF" in flags:
                lines.extend(f'"/INCLUDE:{name}"' for name in native_crt.noref_order_roots(layout))
            runtime = [f'"{wine_path(path)}"' for path in staged_runtime]
        imports = [f'"{wine_path(path)}"' for path in archives]
    else:
        bink = build_bink_lib(vc6, env, out)
        imports = IMPORT_LIBS + [f'"{wine_path(bink)}"']
    lines.extend(f'"{wine_path(path)}"' for path in [*objects, *staged])
    # The original's tail starts with the game's import thunks, then the runtime.
    dxguid = paths.dxguid_override()
    override = dxguid is not None
    if not override and retail_order and crt_layout is not None:
        dxguid = paths.LIBDIR / "DXGUID.LIB"
    if dxguid is not None and (override or dxguid.is_file()):
        archives = (dxguid,)
        if retail_order and crt_layout is not None:
            from hybrid import Retail
            import native_sdk_guids

            uuid = paths.LIBDIR / "UUID.LIB"
            if uuid.is_file():
                archives = native_sdk_guids.stage(uuid, dxguid, out / "native-sdk", Retail(paths.RETAIL).fill,
                                                  keep_manifest=keep)
        # Without an override, preserve the implicit library search unless
        # both the SDK and system archive passed the layout checks.
        if override or len(archives) == 2:
            runtime = [*(f'"{wine_path(path)}"' for path in archives), *runtime]
    lines += imports + runtime if retail_order else runtime + imports
    rsp.write_text("\r\n".join(lines) + "\r\n", encoding="latin-1")
    proc = subprocess.run(["wine", str(paths.BIN / "LINK.EXE"), "@" + wine_path(rsp)],
                          env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    log = proc.stdout.decode("latin-1")
    (out / "link.log").write_text(log, encoding="latin-1")
    libdir = paths.LIBDIR
    library_names = set()
    for name in TOOL_LIBS:
        library_names |= archive_symbols(libdir / name)
    return log, proc.returncode, image.is_file(), library_names, objects


def imports_match(reference, image):
    import import_order

    expected, actual = (import_order.import_slots(path) for path in (reference, image))
    return list(expected) == list(actual) and expected == actual


def unix_object(name, objdir):
    """Map a LINK-reported object (Z:\\...\\x.obj or relative) back to a POSIX path."""
    if name.startswith(("Z:", "z:")):
        return name[2:].replace("\\", "/")
    return str(objdir / name.replace("\\", "/"))


def report(log, library_names, objdir):
    unresolved, duplicates = parse_link_log(log)
    groups = defaultdict(list)
    addresses = defaultdict(set)
    for sym, entry in sorted(unresolved.items()):
        objs = [unix_object(o, objdir) for o in entry["objects"]]
        kind = classify(sym, entry["text"], library_names, objs)
        m = ADDRESS.search(sym)
        addr = "0x" + m.group(1).upper() if m else None
        if addr:
            addresses[kind].add(addr)
        groups[kind].append({"symbol": sym, "text": entry["text"], "address": addr,
                             "referenced_by": len(entry["objects"])})
    return {
        "unresolved_total": len(unresolved),
        "counts": {k: len(groups.get(k, [])) for k in KINDS},
        # Symbols that embed a retail address (FUN_/DAT_/Name_<addr>), and how
        # many distinct addresses they name: several project names can denote
        # one retail object (case variants, per-TU views).
        "with_address": {k: sum(1 for e in groups.get(k, []) if e["address"]) for k in KINDS},
        "distinct_addresses": {k: len(addresses.get(k, ())) for k in KINDS},
        "duplicate_definitions": len(duplicates),
        "groups": {k: groups.get(k, []) for k in KINDS},
        "duplicates": {s: sorted(o) for s, o in sorted(duplicates.items())},
    }


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--objdir", type=Path, default=paths.OBJDIR)
    ap.add_argument("--strict", action="store_true", help="link reachable code and require LINK to succeed")
    ap.add_argument("--retail-order", action="store_true",
                    help="with --strict: link the objects in the original's module order")
    ap.add_argument("--keep-manifest", action="store_true",
                    help="with --strict: /INCLUDE every manifest function an object defines externally")
    ap.add_argument("--opt", action="append", metavar="ARG",
                    help="replace the /OPT switches with /OPT:ARG (repeatable: REF, NOREF, ICF, NOICF)")
    ap.add_argument("--placement", type=Path, default=paths.WORK / "hybrid/placement.json",
                    help="with --retail-order: a source-data link's placement.json, the original's data addresses")
    ap.add_argument("--artwork-from", type=Path, help="with --strict: link native Win32 resources using artwork from this game executable")
    ap.add_argument("--retail-debug", action="store_true",
                    help="with --strict: link /DEBUG /PDB:NONE, giving the original's debug directory")
    ap.add_argument("--retail-imports", action="store_true",
                    help="with --strict: place import slots in retail order while retaining native thunk extraction")
    ap.add_argument("--retail-link", action="store_true",
                    help="with --strict: retail ordering, debug directory, imports, and resources")
    ap.add_argument("--crt-layout", type=Path,
                    help="prepared CRT tail layout, with --retail-order and --retail-imports")
    ap.add_argument("--out", type=Path, help="output directory (default link_diag or link_strict under build/exelink)")
    ap.add_argument("--json", type=Path, help="write the full report here (default OUT/report.json)")
    args = ap.parse_args(argv)
    if args.retail_link:
        args.retail_order = args.retail_debug = args.retail_imports = True
        args.artwork_from = args.artwork_from or paths.RETAIL
    if (args.artwork_from or args.retail_order or args.keep_manifest or args.retail_debug
            or args.retail_imports) and not args.strict:
        ap.error("--artwork-from, --retail-order, --keep-manifest and --retail-* require --strict")
    if args.crt_layout and not (args.retail_order and args.retail_imports):
        ap.error("--crt-layout requires --retail-order and --retail-imports")
    if args.retail_link and args.crt_layout is None and paths.TAIL_LAYOUT.is_file():
        args.crt_layout = paths.TAIL_LAYOUT
    objdir = args.objdir.resolve()
    out = (args.out or paths.WORK / ("link_strict" if args.strict else "link_diag")).resolve()
    if args.artwork_from and paths.WORK.resolve() not in out.parents:
        ap.error("artwork-derived outputs must stay under build/exelink/")
    imports = None
    try:
        placement = None
        if args.retail_order and args.placement.is_file():
            placement = json.loads(args.placement.read_text())
        log, code, linked, library_names, objects = run_link(
            objdir, out, args.strict, args.artwork_from, args.retail_order, args.opt, args.keep_manifest,
            args.retail_debug, args.retail_imports, args.crt_layout, placement)
        if args.retail_imports:
            imports = {"links": 1, "slots_match": linked and imports_match(paths.RETAIL, out / "strict.exe")}
    except (OSError, ValueError, VerifyError, subprocess.CalledProcessError) as exc:
        print(f"link_diag: {exc}", file=sys.stderr)
        return 2
    result = report(log, library_names, objdir)
    nobj = len(objects)
    result.update({"objects": nobj, "strict": args.strict, "link_exit_code": code, "image_written": linked})
    if imports is not None:
        result["retail_imports"] = imports
    if args.crt_layout is not None:
        result["retail_crt_order"] = str(args.crt_layout)
    if args.strict and linked and (out / "strict.map").is_file():
        result["layout"], addresses = layout_report(out / "strict.map", project_rows(), retail_order=args.retail_order)
        if args.retail_order:
            result["data_layout"] = data_layout_report(out, objects, addresses, args.placement)
    path = args.json or out / "report.json"
    path.write_text(json.dumps(result, indent=1) + "\n", encoding="utf-8")
    print(f"{nobj} objects linked; LINK exit {code}; image {'written' if linked else 'NOT written'}")
    print(f"unresolved externals: {result['unresolved_total']}")
    for kind in KINDS:
        print(f"  {kind:<9} {result['counts'][kind]:>6}   ({result['with_address'][kind]} name a retail "
              f"address; {result['distinct_addresses'][kind]} distinct)")
    print(f"duplicate definitions: {result['duplicate_definitions']}")
    if imports is not None:
        print(f"retail import order: {imports['links']} link(s), every IAT slot "
              + ("matches the original" if imports["slots_match"] else "does NOT match the original"))
    if "layout" in result:
        lay = result["layout"]
        drift = lay["first_drift"]
        print(f"layout: {lay['exact']}/{lay['functions']} at their retail address, {lay['placed']} placed, "
              f"{lay['in_order']} in retail order, {lay['exact_spacings']}/{lay['placed'] - 1} spacings exact")
        print(f"  {len(lay['shifts'])} offset shifts along that order, {len(lay['displaced'])} functions displaced, "
              f"{len(lay['missing'])} missing, {lay['supplied_by_other_object']} supplied by another object")
        print(f"  first drift: " + (f"0x{drift[0]:08X} linked at 0x{drift[1]:08X}" if drift else "none")
              + f"; absolute drift {lay['absolute_drift']} bytes; last function {lay['final_delta']:+d}")
    if result.get("data_layout"):
        print_data_layout(result["data_layout"])
    elif "data_layout" in result:
        print(f"data layout: not measured ({args.placement} or {paths.RETAIL} is missing)")
    print(f"report: {path}")
    if args.strict:
        return 0 if code == 0 and linked and (imports is None or imports["slots_match"]) else 1
    return 0 if linked else 1


if __name__ == "__main__":
    sys.exit(main())
