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
--opt replaces the /OPT switches. --keep-manifest retains externally defined manifest
functions. Complete retail links with the original SDK need no project /INCLUDE
under NOREF. Under REF/NOICF they omit project functions and program import jumps
already reached from ordinary code and data. With --retail-order it also compares the data
(report key "data_layout", data_layout.py) with the original's addresses that a source-data
link recorded in --placement (default build/exelink/hybrid/placement.json). With that file,
--retail-order also places data-only objects between their original neighbours when their
contributions can be verified. It binds verified project vtable slots to the original game's
pure virtual handler.

--retail-debug links /DEBUG /PDB:NONE, which stores the original's debug directory. --retail-imports
requires retail import slots. With the optional VC6 LINK runtime and original SDK,
complete NOREF links use the stock import libraries. Otherwise the tool stages the tables.
A prepared CRT layout checks the runtime and supplies ordering for other profiles.
--crt-layout selects it explicitly.
--retail-link combines --retail-order, --retail-debug, --retail-imports and artwork from the original.

Usage:
  tools/exelink/build.py
  tools/exelink/link_diag.py --objdir OBJDIR [--strict [--retail-order [--placement FILE]] [--opt ARG]...
                             [--keep-manifest] [--retail-debug] [--retail-imports] [--retail-link]]
                             [--out DIR] [--json FILE]
"""

import argparse
from bisect import bisect_left
from collections import Counter, defaultdict
import hashlib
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


# Only runs with multiple data inputs or missing immediate storage neighbours.
# Paths are relative to src/, with the subdirectory where basenames repeat.
DATA_RUNS = (
    ("_milsectmr", "_mission", "_mixfile"),
    ("_script", "_source", "_surface", "_theater", "_timer"),
    ("gdlgsupp", "gdlglabels", "ra2_i", "getcd"),
    ("vqalib/task", "vqalib/vertag", "vqalib/timer"),
    ("isoasm", "fastmathdata", "asmdata/fastmathtab", "olsosdec"),
)


def verified_data_object(path, slots, read_retail):
    """Check each storage block against its full inventory of mapped definitions."""
    from coff import CoffObject, STORAGE_EXTERNAL
    from coffgen import SCN_LNK_COMDAT

    obj = CoffObject(path.read_bytes())
    labels = defaultdict(list)
    for s in obj.symbols:
        if s.section > 0 and s.name != obj.sections[s.section - 1].name:
            labels[s.section].append(s)
    seen = set()
    for section in obj.sections:
        if not section.data or section.name.startswith((".debug$", ".drectve")):
            continue
        names = labels[section.number]
        if section.flags & SCN_LNK_COMDAT:
            if (section.name == ".data" and len(names) == 1 and not names[0].value
                    and names[0].storage == STORAGE_EXTERNAL and names[0].name.startswith("??_C@")):
                continue  # LINK chooses the pooled copy independently.
            return False
        if (section.is_code or section.name in seen or section.name not in slots
                or any(s.storage != STORAGE_EXTERNAL for s in names)):
            return False
        seen.add(section.name)
        rows = sorted(slots[section.name])
        start = rows[0][0]
        end = rows[-1][1]
        if any(a[1] != b[0] for a, b in zip(rows, rows[1:])) or end - start != len(section.data):
            return False
        if section.name == ".bss":
            # The BSS pass checks widths and assigns the final offsets later.
            if (section.relocs or sorted(s.name for s in names) != sorted(n for _, _, n in rows)
                    or sorted(s.value for s in names) != [va - start for va, _, _ in rows]):
                return False
        elif sorted((s.value, s.name) for s in names) != [(va - start, n) for va, _, n in rows]:
            return False
        elif read_retail and not section.relocs and read_retail(start, end - start) != section.data:
            return False
    return bool(seen) and seen == slots.keys()


def data_gap(sections, ranges, positions):
    """Require consecutive code neighbours in one section and agreement in all others."""
    bounds = []
    for section, rows in sections.items():
        first = bisect_left(ranges, (min(rows)[0],))
        last = first + len(rows)  # verified_data_object checks contiguity before insertion
        if not first or last >= len(ranges):
            return None
        left, right = ranges[first - 1], ranges[last]
        if (left[3] != section or right[3] != section
                or left[2] not in positions or right[2] not in positions):
            return None
        bounds.append((positions[left[2]] + 1, positions[right[2]]))
    for start, stop in bounds:
        if start == stop and all(lo <= start <= hi for lo, hi in bounds):
            return start
    return None


def insert_data_objects(objdir, ordered, code, placement, read_retail=None):
    """Insert complete runs only. Never change the order of code-bearing inputs."""
    owners = Counter(p.name for p in ordered)
    slots = defaultdict(lambda: defaultdict(list))
    for section, va, size, name, kind, owner in placement["symbols"]:
        if size > 0 and kind not in ("string", "initialiser"):
            slots[owner][".bss" if kind == "bss" else section].append((va, va + size, name))
    ranges = sorted((lo, hi, owner, section) for owner, sections in slots.items()
                    for section, rows in sections.items() for lo, hi, _ in rows)
    overlap = set()
    end, previous = 0, None
    for lo, hi, owner, _ in ranges:
        if lo < end:
            overlap.update((previous, owner))
        if hi > end:
            end, previous = hi, owner

    runs = [[objdir / "src" / (name + ".obj") for name in run] for run in DATA_RUNS]
    reserved = {p for run in runs for p in run[1:-1]}
    positions = {p.name: i for i, p in enumerate(ordered)
                 if p in code and owners[p.name] == 1 and p.name not in overlap}
    candidates = defaultdict(list)
    for path in ordered:
        if (path in code or path in reserved or owners[path.name] != 1
                or path.name in overlap or path.name not in slots):
            continue
        gap = data_gap(slots[path.name], ranges, positions)
        if gap is not None:
            candidates[ordered[gap]].append([path])

    for before, *middle, after in runs:
        if (before in code and after in code and before in ordered and after in ordered
                and ordered.index(before) + 1 == ordered.index(after)):
            candidates[after].append(middle)

    inserts = {}
    moved = set()
    for after, choices in candidates.items():
        if len(choices) != 1:
            continue
        middle, = choices
        if all(p not in code and p in ordered and owners[p.name] == 1 and p.name not in overlap
               and verified_data_object(p, slots[p.name], read_retail) for p in middle):
            inserts[after] = middle
            moved.update(middle)
    return [p for path in ordered if path not in moved for p in (*inserts.get(path, ()), path)]


def retail_object_order(objdir, objects, rows, placement=None, read_retail=None):
    sources = [o.relative_to(objdir).with_suffix("").as_posix() for o in objects]
    stems = {Path(r["source"]).with_suffix("").as_posix(): r["source"] for r in rows}
    ordered = order_probe.retail_order([stems.get(s, s) for s in sources], rows,
                                       order_probe.read_modules(paths.ROOT / "data/modules.csv"))
    paths_in_order = [objdir / Path(s).with_suffix(".obj") for s in ordered]
    if placement is None:
        return paths_in_order
    code_objects = {objdir / Path(s).with_suffix(".obj") for s in stems}
    return insert_data_objects(objdir, paths_in_order, code_objects, placement, read_retail)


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


def manifest_includes(objects, rows, *, references=None):
    from coff import CoffObject, STORAGE_EXTERNAL

    wanted = {r["symbol"] for r in rows}
    if references is not None:
        found = references.manifest_roots(wanted)
    else:
        found = set()
        for path in objects:
            found.update(s.name for s in CoffObject(path.read_bytes()).symbols
                         if s.section > 0 and s.storage == STORAGE_EXTERNAL and s.name in wanted)
    return [f'"/INCLUDE:{name}"' for name in sorted(found)]


def stage_retail_inputs(objects, objdir, out, placement):
    """The objects in retail order, with each verified per-object code and data restoration staged."""
    import native_bss
    import native_comdats
    import native_fastmath
    import native_rtti
    from hybrid import Retail
    from object_batch import materialize

    rows = project_rows()
    read_retail = Retail(paths.RETAIL).fill if paths.RETAIL.is_file() else None
    objects = retail_object_order(objdir, objects, rows, placement, read_retail)
    # Only the last version of a multiply transformed object goes to LINK.
    pending = {}
    objects = place_reconstructed.place(objects, objdir, out, rows, read_retail=read_retail,
                                        placement=placement, pending=pending)
    objects = native_comdats.stage(objects, objdir, out, rows, pending=pending)
    objects = native_bss.stage(objects, objdir, out, placement, pending=pending)
    objects = native_rtti.stage(objects, out, placement, pending=pending)
    materialize(objects, pending)
    return native_fastmath.stage(objects, out, placement, read_retail)


def stage_retail_data(objects, objdir, out, placement):
    """Place the remaining assembly after the compiler objects are final."""
    import winasm_order

    rows = project_rows()
    return winasm_order.stage(objects, objdir, out, rows)


def sdk_libraries(out, retail_crt, keep):
    """Return the explicit SDK inputs and whether the GUIDs stay in plain .rdata."""
    override = paths.dxguid_override()
    dxguid = override or paths.LIBDIR / "DXGUID.LIB"
    uuid = paths.LIBDIR / "UUID.LIB"
    if retail_crt and uuid.is_file() and dxguid.is_file():
        from hybrid import Retail
        import native_sdk_guids

        archives = native_sdk_guids.stage(uuid, dxguid, out / "native-sdk", Retail(paths.RETAIL).fill,
                                          keep_manifest=keep)
        if len(archives) == 2:
            return archives, archives == (uuid, dxguid)
    # Keep implicit SDK search unless an override was explicitly requested.
    return ((override,) if override else ()), False


LINK_PREFIX = ROOT / "toolchain/wineprefix-link"
LINK_CRT_SHA256 = "fb6260b07c05bdbcb6928156da514be5b6b69f095b335692ba46c561d85bd5f8"


def link_runtime(env):
    """Select the VS6 host runtime only for the LINK subprocess."""
    windows = LINK_PREFIX / "drive_c/windows"
    system = windows / "syswow64"
    if not system.is_dir():
        system = windows / "system32"
    dll = system / "msvcrt.dll"
    if hashlib.sha256(dll.read_bytes()).hexdigest() != LINK_CRT_SHA256:
        raise ValueError(f"unexpected VC6 LINK runtime in {dll}")
    overrides = env.get("WINEDLLOVERRIDES", "")
    return dict(env, WINEPREFIX=str(LINK_PREFIX),
                WINEDLLOVERRIDES=(overrides + ";" if overrides else "") + "msvcrt=n,b")


def run_link(objdir, out, strict=False, artwork_from=None, retail_order=False, opt=None, keep=False,
             debug=False, retail_imports=False, crt_layout=None, placement=None):
    vc6, env = toolenv()
    out.mkdir(parents=True, exist_ok=True)
    objects = object_paths(objdir)
    if retail_order:
        objects = stage_retail_inputs(objects, objdir, out, placement)
    rsp = out / "link.rsp"
    image = out / ("strict.exe" if strict else "diag.exe")
    image.unlink(missing_ok=True)
    image.with_suffix(".map").unlink(missing_ok=True)
    flags = ["/OPT:REF", "/OPT:NOICF"] if strict else ["/FORCE", "/OPT:NOREF"]
    if opt:
        flags = [f for f in flags if not f.startswith("/OPT:")] + ["/OPT:" + o for o in opt]
    lines = LINK_FLAGS + flags + (RETAIL_DEBUG if debug else [])
    if retail_order and "/OPT:REF" in flags:
        import native_bss
        import native_guids

        lines.extend(f'"/INCLUDE:{name}"' for name in native_guids.retained_atl_guids(objects))
        lines.extend(f'"/INCLUDE:{name}"' for name in native_bss.retained_atl_bss(objects, placement))
    lines += [f'"/OUT:{wine_path(image)}"', f'"/MAP:{wine_path(image.with_suffix(".map"))}"']
    manifest_position = len(lines)
    references = None
    if artwork_from is not None:
        import native_resources
        resources = native_resources.build(artwork_from, out)
        lines.append(f'"{wine_path(resources)}"')
    if retail_order:
        objects = stage_retail_data(objects, objdir, out, placement)
    options = {flag for flag in flags if flag.startswith("/OPT:")}
    have_tail = retail_order and retail_imports and any(p.name == "vqa_uncomp.obj" for p in objects)
    commons = None
    if retail_order and (crt_layout is not None or (have_tail and options == {"/OPT:NOREF"})):
        from native_crt_common import common_definitions

        commons = common_definitions(objects, paths.LIBDIR / "LIBCMT.LIB", placement)
    natural = commons is not None and options == {"/OPT:NOREF"}
    sdk, direct_sdk = sdk_libraries(out, retail_order and (crt_layout is not None or natural), keep)
    runtime = TOOL_LIBS
    natural_tail = have_tail and natural
    staged = []
    if retail_imports:
        import imports_native
        import native_crt
        from native_crt_common import zero_fill

        layout = json.loads(crt_layout.read_text()) if crt_layout is not None else None
        root_order = "natural" if natural else None
        if crt_layout is not None:
            writable = paths.ROOT / "data/native_crt_writable.csv" if retail_order else None
            readonly = paths.ROOT / "data/native_crt_readonly.csv" if retail_order else None
            noref = "/OPT:NOREF" in options and "/OPT:REF" not in options
            if keep and (commons is None or not noref):
                # Ordering roots changes the representative chosen by identical
                # COMDAT folding. Use CD order only with a complete, non-folding link.
                root_order = "callbacks" if retail_order else "name"
                if commons is not None and options == {"/OPT:REF", "/OPT:NOICF"}:
                    root_order = "address"
        group_tail = have_tail and crt_layout is not None
        plain_tail = have_tail and root_order in ("address", "natural")
        catalog = paths.ROOT / "data/library.csv" if retail_order and not plain_tail else None
        archive_sections = None
        if crt_layout is not None and not natural_tail:
            _, thunks, _ = native_crt.subsection_order(layout, plain_tail=plain_tail)
            archive_sections = {symbol: section for symbol, (_, section) in thunks.items()}
        program_section = native_crt.PROGRAM_TAIL if group_tail and not plain_tail else ".text"
        # The 1998 CRT used by LINK gives the retail slot order from stock
        # import libraries. The same link under Wine's CRT permutes the slots.
        stock_imports = natural_tail and direct_sdk and LINK_PREFIX.is_dir()
        if stock_imports:
            env = link_runtime(env)
            archives = [paths.LIBDIR / name for name in IMPORT_LIBS]
            archives.append(build_bink_lib(vc6, env, out))
        else:
            staged, archives = imports_native.stage(
                paths.RETAIL, paths.LIBDIR, out / "native-imports", IMPORT_LIBS + ["binkw32.lib"], catalog,
                program_section=program_section, archive_sections=archive_sections)
        code_groups = {}
        staged_runtime = [paths.LIBDIR / name for name in TOOL_LIBS]
        if crt_layout is not None:
            data_roots = {}
            no_icf = options in ({"/OPT:REF", "/OPT:NOICF"}, {"/OPT:NOREF", "/OPT:NOICF"})
            track_refs = plain_tail and root_order == "address" and direct_sdk
            code_refs = native_crt.RuntimeReferences() if track_refs else None
            staged_runtime, archives = native_crt.stage(layout, staged_runtime,
                                                       archives, out / "native-crt", reference=paths.RETAIL,
                                                       code_groups=code_groups, order_bss=commons is not None,
                                                       root_order=root_order, data_roots=data_roots,
                                                       no_icf=no_icf,
                                                       direct_sdk=direct_sdk, plain_tail=plain_tail,
                                                       stock_imports=stock_imports, code_refs=code_refs,
                                                       writable_layout=writable, readonly_layout=readonly)
            if code_refs is not None and code_refs.defaults:
                inputs = [*archives, *sdk, *staged_runtime, paths.LIBDIR / "OLDNAMES.LIB"]
                code_refs.resolve_defaults([*objects, *staged], set().union(*(archive_symbols(p) for p in inputs)))
            if group_tail:
                objects = native_crt.stage_program_tail(
                    layout, objects, staged, out / "native-crt", project_rows(), paths.RETAIL, plain=plain_tail)
            if commons is not None and root_order not in ("address", "natural"):
                common_obj = out / "native-crt" / "commons.obj"
                common_obj.write_bytes(zero_fill(commons))
                staged = [*staged, common_obj]
                # COMMON counters alone do not extract setlocal.obj.
                if root_order is None and "/OPT:NOREF" in flags:
                    lines.insert(0, '"/INCLUDE:_setlocale"')
            if root_order not in (None, "natural"):
                roots = native_crt.retained_symbols(layout, staged, order=root_order, before=data_roots,
                                                    code_refs=code_refs,
                                                    plain_tail=plain_tail)
                if plain_tail and root_order == "address" and direct_sdk and archives:
                    from manifest_roots import oldname_targets, project_references

                    libraries = [*archives, *sdk, *staged_runtime]
                    exports = set().union(*(archive_symbols(path) for path in libraries))
                    oldnames = paths.LIBDIR / "OLDNAMES.LIB"
                    aliases = oldname_targets(oldnames, archive_symbols(oldnames))
                    references = project_references(objects, exports, aliases)
                    direct = references.direct_thunks(archive_sections)
                    direct.update(references.direct_crt(layout["sections"], roots, code_groups))
                    roots = [name for name in roots if name not in direct]
                lines.extend(f'"/INCLUDE:{name}"' for name in roots)
            elif retail_order and "/OPT:NOREF" in flags and commons is None:
                lines.extend(f'"/INCLUDE:{name}"' for name in native_crt.noref_order_roots(layout))
        if plain_tail:
            # Leaving OLDNAMES implicit moves the alignment gap past COMSUPP.
            staged_runtime.insert(TOOL_LIBS.index("COMSUPP.LIB"), paths.LIBDIR / "OLDNAMES.LIB")
        if natural_tail or crt_layout is not None:
            runtime = [f'"{wine_path(path)}"' for path in staged_runtime]
        imports = [f'"{wine_path(path)}"' for path in archives]
    else:
        bink = build_bink_lib(vc6, env, out)
        imports = IMPORT_LIBS + [f'"{wine_path(bink)}"']
    # NOREF already keeps project definitions. The compact SDK fallback
    # still uses the explicit list to control GUID archive extraction.
    if keep and not (natural_tail and direct_sdk):
        includes = manifest_includes(objects, project_rows(), references=references)
        lines[manifest_position:manifest_position] = includes
    lines.extend(f'"{wine_path(path)}"' for path in [*objects, *staged])
    # The original's tail starts with the game's import thunks, then the runtime.
    runtime = [*(f'"{wine_path(path)}"' for path in sdk), *runtime]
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
                    help="with --strict: retain every manifest function an object defines externally")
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
