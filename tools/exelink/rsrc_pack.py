# SPDX-License-Identifier: MIT
"""Build the ordinal PE resource section from Win32 templates and player-supplied artwork."""
import csv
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


def artwork(section, slots, groups):
    """Read group records and the icon or cursor images they reference from the player's image."""
    result = {}

    def payload(key):
        if key not in slots:
            raise VerifyError(f"missing artwork resource {key}")
        off, size = slots[key]
        return section[off:off + size]

    for kind, ordinal, language in groups:
        group_type, image_type, tag = {"cursor": (12, 1, 2), "icon": (14, 3, 1)}[kind]
        key = group_type, ordinal, language
        group = payload(key)
        if len(group) < 6:
            raise VerifyError(f"truncated artwork group {key}")
        reserved, group_tag, count = struct.unpack_from("<HHH", group)
        if reserved or group_tag != tag or not count or len(group) != 6 + 14 * count:
            raise VerifyError(f"invalid artwork group {key}")
        for i in range(count):
            size, child = struct.unpack_from("<IH", group, 6 + 14 * i + 8)
            image_key = image_type, child, language
            result[image_key] = payload(image_key)
            if len(result[image_key]) != size:
                raise VerifyError(f"artwork size differs for {key} image {child}")
        result[key] = group
    return result


def pack(payloads, base, *, cd_order=None):
    """Lay out the ordinal directories, data records and the payloads in the selected layout."""
    children = {}
    for key in payloads:
        for depth, ident in enumerate(key):
            children.setdefault(key[:depth], set()).add(ident)
    offsets = {}
    image = bytearray()
    for prefix in sorted(children, key=lambda p: (len(p), p)):
        offsets[prefix] = len(image)
        image.extend(bytes(16 + 8 * len(children[prefix])))
    for key in sorted(payloads):
        offsets[key] = len(image)
        image.extend(bytes(16))

    for prefix, ids in children.items():
        pos = offsets[prefix]
        struct.pack_into("<H", image, pos + 14, len(ids))
        for i, ident in enumerate(sorted(ids)):
            dest = offsets[(*prefix, ident)]
            if len(prefix) < 2:
                dest |= 0x80000000
            struct.pack_into("<II", image, pos + 16 + i * 8, ident, dest)

    pieces = [[".rsrc", base, len(image), "project", "ordinal resource directory"]]
    def align(boundary):
        pad = -len(image) % boundary
        if pad:
            pieces.append([".rsrc", base + len(image), pad, "project", "resource alignment"])
            image.extend(bytes(pad))

    if cd_order is not None:
        align(16)
    for typ, ident, lang in (sorted(payloads) if cd_order is None else cd_order):
        align(4 if cd_order is None else 8)
        data = payloads[typ, ident, lang]
        addr = base + len(image)
        struct.pack_into("<II", image, offsets[typ, ident, lang], addr - hybrid.IMAGE_BASE, len(data))
        image.extend(data)
        if typ in TEMPLATES:
            pieces.append([".rsrc", addr, len(data), "project", f"{TEMPLATES[typ]} {ident} lang {lang:#06x}"])
    if cd_order is not None:
        align(8)
    return image, pieces


def place(retail, base, compiled, compiled_base, groups):
    slots = leaves(retail, base - hybrid.IMAGE_BASE)
    payloads = artwork(retail, slots, groups)
    inputs = leaves(compiled, compiled_base - hybrid.IMAGE_BASE)
    if not inputs or any(key[0] not in TEMPLATES for key in inputs):
        raise VerifyError("expected compiled Win32 templates")
    for key, (src, size) in inputs.items():
        payloads[key] = compiled[src:src + size]
    if payloads.keys() != slots.keys():
        raise VerifyError("resource IDs or languages differ from retail")
    section, pieces = pack(payloads, base)
    if section != retail:
        # The CD layout keeps the compiled template order, with icon groups after
        # VERSIONINFO and cursor groups after the menu. Each image precedes its group.
        templates = sorted(inputs, key=lambda key: inputs[key][0])
        cd_order = ([key for key in templates if key[0] == 16]
                    + [key for key in payloads if key[0] in (3, 14)]
                    + [key for key in templates if key[0] != 16]
                    + [key for key in payloads if key[0] in (1, 12)])
        section, pieces = pack(payloads, base, cd_order=cd_order)
        if section != retail:
            raise VerifyError("resource directory, alignment or payload differs from retail")
    return section, pieces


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
        with rc.with_name("artwork_groups.csv").open(newline="") as manifest:
            groups = [(r["kind"], int(r["ordinal"]), int(r["language"])) for r in csv.DictReader(manifest)]
        section, pieces = place(original, base, compiled, compiled_va, groups)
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
