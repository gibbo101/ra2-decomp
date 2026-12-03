# SPDX-License-Identifier: MIT
"""Build Win32 templates and place their payloads at the pinned image's resource entries."""
import json
import struct
import subprocess
import tempfile
from pathlib import Path

import compare_image
import hybrid
import link_diag
import paths
from verify_vtable import VerifyError

TEMPLATES = {4: "MENU", 5: "DIALOG", 16: "VERSIONINFO"}


def leaves(section, rva):
    """Return (type, ordinal, language) -> (offset, size) from an ordinal PE resource tree."""
    result = {}

    def read(fmt, pos):
        if pos < 0 or pos + struct.calcsize(fmt) > len(section):
            raise VerifyError("truncated resource directory")
        return struct.unpack_from(fmt, section, pos)

    def walk(pos, key):
        named, count = read("<HH", pos + 12)
        if named:
            raise VerifyError("expected ordinal resource entries")
        for i in range(count):
            ident, dest = read("<II", pos + 16 + i * 8)
            child = (*key, ident)
            directory = bool(dest & 0x80000000)
            if ident > 0xffff or directory != (len(child) < 3):
                raise VerifyError(f"invalid resource entry {child}")
            if directory:
                walk(dest & 0x7fffffff, child)
            else:
                addr, size, _, _ = read("<4I", dest)
                off = addr - rva
                if off < 0 or off + size > len(section) or child in result:
                    raise VerifyError(f"invalid resource payload {child}")
                result[child] = off, size

    walk(0, ())
    return result


def place(retail, base, compiled, compiled_base):
    slots = leaves(retail, base - hybrid.IMAGE_BASE)
    inputs = leaves(compiled, compiled_base - hybrid.IMAGE_BASE)
    wanted = {key for key in slots if key[0] in TEMPLATES}
    if inputs.keys() != wanted or not wanted:
        raise VerifyError(f"RC resource keys differ: missing {sorted(wanted - inputs.keys())}, "
                          f"unexpected {sorted(inputs.keys() - wanted)}")
    image = bytearray(retail)
    pieces = []
    end = 0
    for key, (dst, size) in sorted(slots.items(), key=lambda item: item[1]):
        if dst < end:
            raise VerifyError(f"overlapping resource payload {key}")
        end = dst + size
        if key not in wanted:
            continue
        src, length = inputs[key]
        payload = compiled[src:src + length]
        if length != size or payload != retail[dst:end]:
            raise VerifyError(f"RC payload differs for {key}")
        image[dst:end] = payload
        typ, ident, lang = key
        pieces.append([".rsrc", base + dst, size, "project", f"{TEMPLATES[typ]} {ident} lang {lang:#06x}"])
    return image, pieces


def build(retail, out):
    rc = paths.ROOT / "src/resources/gamemd.rc"
    wp = link_diag.wine_path
    _, env = link_diag.toolenv()
    with tempfile.TemporaryDirectory(dir=out) as temp:
        work = Path(temp).resolve()
        env.update(TMP=wp(work), TEMP=wp(work))

        def run(tool, *args):
            subprocess.run(["wine", str(paths.BIN / tool), *args], cwd=work, env=env, check=True)

        run("RC.EXE", "/i", wp(paths.VC6 / "INCLUDE"), "/foresources.res", wp(rc))
        run("CVTRES.EXE", "/NOLOGO", "/MACHINE:IX86", "/READONLY", "/OUT:resources.obj", "resources.res")
        # LINK resolves the CVTRES directory relocations against its payload section.
        run("LINK.EXE", "/NOLOGO", "/DLL", "/NOENTRY", "/FIXED", "/BASE:0x400000", "/MACHINE:IX86",
            "/OUT:resources.dll", "resources.obj")
        images = compare_image.image_sections((work / "resources.dll").read_bytes())
        _, compiled_va, _, compiled = next(s for s in images if s[0] == ".rsrc")
        base, size, _, _ = retail.by_name[".rsrc"]
        original = retail.fill(base, size)
        section, pieces = place(original, base, compiled, compiled_va)
        counts = {}
        for (typ, _, _), (_, length) in leaves(original, base - hybrid.IMAGE_BASE).items():
            row = counts.setdefault(typ, {"payloads": 0, "bytes": 0,
                                          "origin": "project" if typ in TEMPLATES else "retail"})
            row["payloads"] += 1
            row["bytes"] += length
        (out / "resource_payloads.json").write_text(json.dumps(counts, indent=2) + "\n")
        obj = out / "game_resources.obj"
        obj.write_bytes(hybrid.write_object([(".rsrc$01", hybrid.DATA_FLAGS, section, size)]))
        return obj, pieces


def check_image(image, retail):
    base, size, _, _ = retail.by_name[".rsrc"]
    expected = (".rsrc", base, size, retail.fill(base, size))
    if expected not in compare_image.image_sections(image.read_bytes()):
        raise VerifyError("linked .rsrc address, size or contents differ from retail")
