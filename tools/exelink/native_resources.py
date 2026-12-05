# SPDX-License-Identifier: MIT
"""Compile the resource templates and the player's artwork into a relocatable VC6 object."""
import csv
import struct
import subprocess
import tempfile
from pathlib import Path

import pefile

import paths
from verify_vtable import VerifyError


def resource_section(image):
    try:
        executable = pefile.PE(str(image), fast_load=True)
    except pefile.PEFormatError as exc:
        raise VerifyError(f"{image.name} is not a PE executable") from exc
    with executable as pe:
        for section in pe.sections:
            if section.Name.rstrip(b"\0") == b".rsrc":
                return section.get_data(), section.VirtualAddress
    raise VerifyError(f"{image.name} has no resource section")


def template_records(compiled):
    # RC.EXE starts a .res stream with an empty ordinal record. Preserve the
    # flags, language and record alignment of every compiled template.
    header = struct.pack("<IIHHHH16x", 0, 32, 0xffff, 0, 0xffff, 0)
    if not compiled.startswith(header):
        raise VerifyError("expected a Win32 .res header")
    pos = len(header)
    while pos < len(compiled):
        if len(compiled) - pos < 32:
            raise VerifyError("truncated resource record")
        size, head, ordinal_type, kind, ordinal_name, name = struct.unpack_from("<II4H", compiled, pos)
        end = (pos + head + size + 3) & ~3
        if head != 32 or ordinal_type != 0xffff or ordinal_name != 0xffff or end > len(compiled):
            raise VerifyError("invalid ordinal resource record")
        language = struct.unpack_from("<H", compiled, pos + 22)[0]
        yield (kind, name, language), compiled[pos:end]
        pos = end


def artwork_record(key, data):
    kind, name, language = key
    # Ordinal resource header, followed by its DWORD-aligned payload.
    return (struct.pack("<II4HIHHII", len(data), 32, 0xffff, kind, 0xffff, name,
                        0, 0x1030, language, 0, 0) + data + bytes(-len(data) % 4))


def merge_resources(compiled, artwork):
    import rsrc_pack

    version, templates = [], []
    seen = set(artwork)
    for key, record in template_records(compiled):
        if key[0] not in rsrc_pack.TEMPLATES or key in seen:
            raise VerifyError(f"unexpected or duplicate template {key}")
        seen.add(key)
        (version if key[0] == 16 else templates).append(record)
    icons = [artwork_record(k, v) for k, v in artwork.items() if k[0] in (3, 14)]
    cursors = [artwork_record(k, v) for k, v in artwork.items() if k[0] in (1, 12)]
    return compiled[:32] + b"".join(version + icons + templates + cursors)


def build(image, out):
    import link_diag
    import rsrc_pack

    raw, rva = resource_section(image)
    slots = rsrc_pack.leaves(raw, rva)
    rc = paths.ROOT / "src/resources/gamemd.rc"
    with rc.with_name("artwork_groups.csv").open(newline="") as manifest:
        groups = [(r["kind"], int(r["ordinal"]), int(r["language"])) for r in csv.DictReader(manifest)]
    assets = rsrc_pack.artwork(raw, slots, groups)
    if set(assets) != {k for k in slots if k[0] in (1, 3, 12, 14)}:
        raise VerifyError("unaccounted icon or cursor in artwork source")
    _, env = link_diag.toolenv()
    wp = link_diag.wine_path
    obj = out / "game_resources.obj"
    with tempfile.TemporaryDirectory(dir=out) as temp:
        work = Path(temp)
        env.update(TMP=wp(work), TEMP=wp(work))
        subprocess.run(["wine", str(paths.BIN / "RC.EXE"), "/i", wp(paths.VC6 / "INCLUDE"),
                        "/fotemplates.res", wp(rc)], cwd=work, env=env, check=True)
        compiled = (work / "templates.res").read_bytes()
        (work / "game.res").write_bytes(merge_resources(compiled, assets))
        subprocess.run(["wine", str(paths.BIN / "CVTRES.EXE"), "/NOLOGO", "/MACHINE:IX86",
                        "/READONLY", "/OUT:game.obj", "game.res"], cwd=work, env=env, check=True)
        (work / "game.obj").replace(obj)
    return obj
