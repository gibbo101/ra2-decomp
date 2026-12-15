# SPDX-License-Identifier: MIT
"""Bind the CPU model byte between CPUType and VendorID in the native link."""

import struct
from pathlib import Path

from coffgen import CLASS_EXTERNAL, SCN_CNT_INITIALIZED_DATA, SCN_LNK_COMDAT, SCN_MEM_WRITE
from native_readonly_literals import incoming, verified_operand
from native_rules_data import replace_section
from place_reconstructed import Object


MODEL = "_CPUModel"
ADDRESS = 0x0084E864
DATA_LABELS = {"_UseCMOV": 0, "_HasCMOV": 1, "_UseMMX": 2, "_CPUType": 3, "_VendorID": 4}
ARCHIVE = Path("src/detproc.obj")
DETECTOR = Path("ra2asm/detproc.obj")
CLASSIFIER = Path("src/getcpu.obj")
USES = ((DETECTOR, "_Detect_MMX_Availability", 0x007C5F3D, (0x007C5F48, 0x007C5FB6)),
        (CLASSIFIER, "?FUN_004E6190@@YIHXZ", 0x004E6190, (0x004E61CA, 0x004E6230)))


def stage(paths, out, read_retail, *, compact=False):
    members = {}
    for path in paths:
        suffix = Path(*path.parts[-2:])
        if suffix in (ARCHIVE, DETECTOR, CLASSIFIER):
            if suffix in members:
                return paths
            members[suffix] = path
    if len(members) != 3 or read_retail is None:
        return paths
    objects = {key: Object(path.read_bytes()) for key, path in members.items()}
    for key, function, start, sites in USES:
        obj = objects[key]
        expected = {verified_operand(obj, function, site, ADDRESS, MODEL, {function: start}, read_retail)
                    for site in sites}
        if None in expected or len(expected) != len(sites) or expected != incoming(obj, MODEL):
            return paths

    source = objects[CLASSIFIER]
    model = source.externals.get(MODEL)
    archive = objects[ARCHIVE]
    vendor = archive.externals.get("_VendorID")
    external = objects[DETECTOR].externals.get(MODEL)
    if (external is None or external.section != 0 or external.value or external.type):
        return paths
    if (model is None or model.section <= 0 or model.value or model.type or source.extents[model.index]
            or vendor is None or vendor.section <= 0 or MODEL in archive.externals):
        return paths
    bss = source.coff.sections[model.section - 1]
    data = archive.coff.sections[vendor.section - 1]
    if (bss.name != ".bss" or bss.data != b"\0" or bss.relocs or bss.flags & SCN_LNK_COMDAT
            or data.name != ".data" or len(data.data) != 23 or data.relocs
            or archive.lines[data.number - 1] or data.flags & SCN_LNK_COMDAT
            or not data.flags & SCN_CNT_INITIALIZED_DATA or not data.flags & SCN_MEM_WRITE):
        return paths
    if any(s.section == bss.number and s.name != ".bss" and s.index != model.index
           for s in source.coff.symbols):
        return paths
    labels = [s for s in archive.coff.symbols if s.section == data.number and s.name != data.name]
    if (len(labels) != len(DATA_LABELS) or {s.name: s.value for s in labels} != DATA_LABELS
            or any(s.type or s.storage != CLASS_EXTERNAL or archive.extents[s.index] for s in labels)):
        return paths
    try:
        definition = archive.section_definition(data)
    except ValueError:
        return paths
    if any(rel.symbol == definition.index for s in archive.coff.sections for rel in s.relocs):
        return paths
    insert = vendor.value
    payload = data.data[:insert] + bss.data + data.data[insert:]
    if payload != read_retail(ADDRESS - insert, len(payload)):
        return paths

    # The classifier and detector now reference the assembled model byte.
    # Only the complete layout can also release the old empty contribution.
    struct.pack_into("<Ih", source.records[model.index], 8, 0, 0)
    if compact:
        model_def = source.section_definition(bss)
        if any(r.symbol == model_def.index for sec in source.coff.sections for r in sec.relocs):
            raise ValueError("CPU model section is still in use")
        replace_section(source, bss, b"", [])
    struct.pack_into("<I", archive.records[vendor.index], 8, insert + len(bss.data))
    archive.add_symbol(MODEL, insert, data.number, 0, CLASS_EXTERNAL)
    replace_section(archive, data, payload, [])
    replacements = {}
    for key in (ARCHIVE, CLASSIFIER):
        path = out / "retail-cpu-data" / key
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(objects[key].build())
        replacements[members[key]] = path
    return [replacements.get(path, path) for path in paths]
