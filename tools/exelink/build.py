#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile every source file under src/ into build/exelink/obj with the checker's compiler path.

Each .cpp is compiled as tools/check.py compiles it (the fixed flags, the header
directory it prepares) plus /Gy, which puts every function in its own COMDAT so /ORDER can place it at its
address; it changes how the code is packaged, not the code. Each archived .asm is assembled the
same way as the checker does, split where data/asm_objects.csv says the original began a new object
at one of its routines, and then comdatize.py marks its .text a COMDAT for the same reason. An archive
routine that src/ra2asm/ rebuilds as the original has it is retired from the archive's object, so the
rebuilt one is the only definition. Writes
build/exelink/obj/objects.json, the object index the link reads:
{"objects": [{"source": "src/x.cpp", "object": "src/x.obj"}, ...], "success": true}.

Usage: uv run tools/exelink/build.py [--jobs N] [--only src/a.cpp ...]
"""
import argparse
import hashlib
import json
import shutil
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE.parent))
import paths  # noqa: E402
import check  # noqa: E402
import coffgen  # noqa: E402
from coff import CoffObject  # noqa: E402
import comdatize  # noqa: E402
from order_probe import grouped_flags


def sources():
    return sorted(p for ext in ("*.cpp", "*.asm") for p in (paths.ROOT / "src").rglob(ext))


def reconstructed_exports(objdir):
    """Collect code replacements and the data each reconstructed module provides."""
    routines, blocks = set(), {}
    for src in sources():
        obj = objdir / src.relative_to(paths.ROOT).with_suffix(".obj")
        if not check.is_reconstructed(src) or not obj.is_file():
            continue
        coff = CoffObject(obj.read_bytes())
        for symbol in coff.symbols:
            if symbol.section <= 0 or symbol.storage != coffgen.CLASS_EXTERNAL:
                continue
            section = coff.sections[symbol.section - 1]
            if section.is_code:
                routines.add(symbol.name)
            elif section.name == ".data" and section.data:
                key = src.relative_to(check.RA2ASM).as_posix()
                blocks.setdefault(key, []).append(symbol.name)
    return routines, blocks


# This module's scalar deleting destructors are interleaved with ordinary
# functions in retail. /Gy keeps both kinds individually orderable by LINK.
RETAIL_FUNCTION_COMDATS = {"src/mpobserver.cpp"}
# /Z7 retains function-local scalar constants in the retail read-only data.
RETAIL_CODEVIEW_SOURCES = {"src/anim.cpp", "src/bullet.cpp", "src/dropship.cpp",
                           "src/taction.cpp", "src/terrain.cpp"}


def grouped_profile(list_file, all_sources, *, codeview=False, retail_text=False):
    if list_file is None and not retail_text:
        return (paths.WORK / "obj_codeview" if codeview else paths.OBJDIR), set()
    available = {p.relative_to(paths.ROOT).as_posix() for p in all_sources if p.suffix == ".cpp"}
    if retail_text:
        selected = available - RETAIL_FUNCTION_COMDATS
    else:
        selected = available if list_file == "*" else set(Path(list_file).read_text(encoding="utf-8").split())
    unknown = selected - available
    if unknown:
        raise ValueError("unknown C++ sources: " + ", ".join(sorted(unknown)))
    # A partial rebuild must not reuse objects compiled with a different profile.
    flags = grouped_flags() + (["/Z7"] if codeview else [])
    codeview_sources = sorted(available & RETAIL_CODEVIEW_SOURCES) if retail_text else []
    profile_flags = [flags, sorted(selected)]
    if codeview_sources:
        profile_flags.append(codeview_sources)
    profile = json.dumps(profile_flags)
    digest = hashlib.sha256(profile.encode()).hexdigest()[:16]
    return paths.WORK / f"obj_grouped_{digest}", selected


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    grouping = ap.add_mutually_exclusive_group()
    grouping.add_argument("--group-text", nargs="?", const="*", metavar="FILE",
                    help="group ordinary functions in the listed C++ sources (omit FILE for all)")
    grouping.add_argument("--retail-text", action="store_true",
                          help="group C++ code except modules with verified interleaved function COMDATs")
    ap.add_argument("--codeview", action="store_true",
                    help="retain VC6 /Z7 debug information in an isolated C++ object profile")
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--only", nargs="*", type=Path, help="rebuild just these sources (the index keeps the rest)")
    args = ap.parse_args(argv)
    all_sources = sources()
    try:
        objdir, grouped = grouped_profile(args.group_text, all_sources, codeview=args.codeview,
                                         retail_text=args.retail_text)
    except (OSError, ValueError) as exc:
        ap.error(str(exc))
    objdir.mkdir(parents=True, exist_ok=True)
    todo = list(dict.fromkeys(p.resolve() for p in args.only)) if args.only else all_sources
    index_path = objdir / "objects.json"
    previous = json.loads(index_path.read_text()) if args.only and index_path.is_file() else {}
    # A missing or legacy index cannot tell us which exports were retired.
    # Refresh cached assembly once, including any interrupted MASM output.
    cached_asm = [src for src in all_sources if args.only and src.suffix == ".asm" and src not in todo
                  and (objdir / src.relative_to(paths.ROOT).with_suffix(".obj")).is_file()]
    if "reconstructed_routines" not in previous:
        todo.extend(cached_asm)
        cached_asm = []
    headers = check.prepare_headers(None)
    starts = check.asm_object_starts()
    failed, assembled = [], []

    def one(src):
        rel = src.relative_to(paths.ROOT)
        use_group = rel.as_posix() in grouped
        extra = ()
        if src.suffix == ".cpp":
            extra = () if use_group else ("/Gy",)
            if args.codeview or (args.retail_text and rel.as_posix() in RETAIL_CODEVIEW_SOURCES):
                extra += ("/Z7",)
        obj, log = check.compile_source(src, headers=headers, out=objdir / rel.with_suffix(".obj"),
                                        extra=extra, flags=grouped_flags() if use_group else None)
        if obj is None:
            (objdir / rel.with_suffix(".obj")).unlink(missing_ok=True)
            failed.append((rel.as_posix(), log.strip().splitlines()[-3:]))
        elif src.suffix == ".asm":
            assembled.append((src, obj))
        return rel

    try:
        # Once any object is replaced the old index no longer describes the directory.
        index_path.unlink(missing_ok=True)
        with ThreadPoolExecutor(args.jobs) as pool:
            list(pool.map(one, todo))
            rebuilt, blocks = reconstructed_exports(objdir)
            if (sorted(rebuilt) != previous.get("reconstructed_routines")
                    or blocks != previous.get("reconstructed_data", {})):
                # Retirement changes symbols and section flags irreversibly. Reassemble
                # the archived objects when a reconstruction gains or loses an export.
                list(pool.map(one, (src for src in cached_asm if not check.is_reconstructed(src))))
    finally:
        shutil.rmtree(headers, ignore_errors=True)
    for src, obj in assembled:   # MASM writes one plain .text; make it a COMDAT /ORDER can place
        data = obj.read_bytes()
        for symbol in starts.get(src.relative_to(paths.ROOT).as_posix(), ()):
            data = comdatize.split(data, symbol)
        exports = ()
        if not check.is_reconstructed(src):
            data = comdatize.retire(data, rebuilt)
            exports = blocks.get(src.relative_to(paths.ROOT / "src").as_posix(), ())
        obj.write_bytes(comdatize.ungroup_retired(comdatize.comdatize(data)[0], exports))
    objects = []
    for src in all_sources:
        rel = src.relative_to(paths.ROOT)
        if (objdir / rel.with_suffix(".obj")).is_file():
            objects.append({"source": rel.as_posix(), "object": rel.with_suffix(".obj").as_posix()})
    index = {"objects": objects, "success": not failed and len(objects) == len(all_sources)}
    index["reconstructed_routines"] = sorted(rebuilt)
    index["reconstructed_data"] = blocks
    index_path.write_text(json.dumps(index, indent=1) + "\n")
    print(f"{len(objects)} objects in {objdir}; {len(failed)} sources failed")
    for rel, tail in failed:
        print(f"  {rel}: {' | '.join(tail)}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
