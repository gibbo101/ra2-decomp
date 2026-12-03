# SPDX-License-Identifier: MIT
"""Place the code COMDATs of VC6 import libraries, independently of the PE import tables."""
import struct
import subprocess
import tempfile
from pathlib import Path

import coffgen
import crt_ident
import implib
import link_diag
import paths
import tail_layout
from verify_vtable import parse_coff_bytes


def long_libraries(libdir, bink, out):
    """{DLL stem: archive} with short imports expanded to real COFF by the VC6 librarian.

    Rebuild in the link directory on every invocation. Long-only archives already contain
    their original COFF sections and need no conversion.
    """
    out.mkdir(parents=True, exist_ok=True)
    archives = {}
    _, env = link_diag.toolenv()
    for path in [libdir / n for n in link_diag.IMPORT_LIBS] + [bink]:
        archive = path
        if any(obj.startswith(b"\0\0\xff\xff") for _, obj in crt_ident.archive_members(path)):
            archive = out / path.name
            # LIB may update an existing archive. Start empty and publish only a complete conversion.
            with tempfile.TemporaryDirectory(dir=out) as tmp:
                converted = Path(tmp) / path.name
                args = ["wine", str(paths.BIN / "LIB.EXE"), "/NOLOGO", "/CONVERT", "/LINK50COMPAT",
                        "/OUT:" + link_diag.wine_path(converted), link_diag.wine_path(path)]
                proc = subprocess.run(args, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
                if proc.returncode:
                    raise RuntimeError(f"VC6 LIB failed to expand {path.name}: {proc.stdout.decode('latin-1')}")
                converted.replace(archive)
        archives[path.stem.lower()] = archive
    return archives


def import_identity(obj, sections, symbols, iat):
    """Export name or ordinal proved by a long import member's own .idata$5 contents."""
    if iat["raw_size"] != 4:
        return None
    value, = struct.unpack_from("<I", obj, iat["raw_ptr"])
    if not iat["relocs"]:
        return value & 0xffff if value & 0xffff0000 == 0x80000000 else None
    if value or len(iat["relocs"]) != 1:
        return None
    off, idx, kind = iat["relocs"][0]
    symbol = symbols.get(idx, {})
    hint_name = sections.get(symbol.get("section"), {})
    if off or kind != implib.DIR32NB or symbol.get("value") != 0 or hint_name.get("name") != ".idata$6":
        return None
    start = hint_name["raw_ptr"]
    name = obj[start + 2:start + hint_name["raw_size"]].partition(b"\0")
    return name[0].decode("latin-1") if name[0] and name[1] else None


def member_thunk(obj, wanted, dll):
    """(decorated name, export, raw code, alignment, relocation) for a supported .text COMDAT."""
    if obj[:2] != b"L\x01" or obj[16:18] != b"\0\0":
        return None  # descriptor or other non-code member
    _, sections, symbols, _ = parse_coff_bytes(obj)
    for sym in symbols.values():
        name, secno = sym["name"], sym["section"]
        if name not in wanted or sym["value"] or sym["storage_class"] != coffgen.CLASS_EXTERNAL:
            continue
        code = sections.get(secno, {})
        if code.get("name") != ".text" or code["raw_size"] != 6 or len(code["relocs"]) != 1:
            continue
        flags, = struct.unpack_from("<I", obj, 20 + 40 * (secno - 1) + 36)
        if not flags & coffgen.SCN_LNK_COMDAT or not flags & coffgen.SCN_CNT_CODE:
            continue
        body = obj[code["raw_ptr"]:code["raw_ptr"] + code["raw_size"]]
        off, idx, kind = code["relocs"][0]
        target = symbols.get(idx, {})
        iat = sections.get(target.get("section"), {})
        if off != 2 or kind != coffgen.REL_DIR32 or body != b"\xff\x25\0\0\0\0" or iat.get("name") != ".idata$5":
            continue
        if target["name"] != "__imp_" + name or target["value"] or target["storage_class"] != coffgen.CLASS_EXTERNAL:
            continue
        export = import_identity(obj, sections, symbols, iat)
        descriptors = [s["name"].lower() for s in symbols.values() if s["section"] == 0
                       and s["storage_class"] == coffgen.CLASS_EXTERNAL and s["name"].startswith("__IMPORT_DESCRIPTOR_")]
        if export is not None and descriptors == ["__import_descriptor_" + dll]:
            return name, export, body, coffgen.section_alignment(obj, secno), (off, target["name"], kind)
    return None


def verified_thunks(archives, thunks, retail):
    """Import COMDATs whose instruction and actual relocation resolve to the expected image bytes.

    The slot comes independently from the retail PE import directory and the archive's DLL/export
    identity. The retail instruction is only the final equality check; it supplies no emitted bytes.
    """
    if not archives:
        return {}
    pe = struct.unpack_from("<I", retail.pe, 0x3c)[0]
    base = struct.unpack_from("<I", retail.pe, pe + 24 + 28)[0]
    slots = {}
    for slot, identity in tail_layout.import_slots(retail.pe, base, retail.sections).items():
        slots[identity] = None if identity in slots else slot
    wanted = dict(thunks)
    verified = {}
    for dll, path in archives.items():
        for index, (_, obj) in enumerate(crt_ident.archive_members(path)):
            found = member_thunk(obj, wanted, dll)
            if found is None:
                continue
            name, export, body, align, reloc = found
            slot = slots.get((dll, export))
            addr = wanted[name]
            if slot is None or not align or addr % align or body[:2] + struct.pack("<I", slot) != retail.fill(addr, 6):
                continue
            verified[name] = (body, align, reloc, slot, f"{path.name}[{index}]")
    return verified
