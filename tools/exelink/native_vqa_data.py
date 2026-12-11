# SPDX-License-Identifier: MIT
"""Place VQA Task's verified writable literals before its version tags."""

import paths
from hybrid import Retail
from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import SCN_CNT_INITIALIZED_DATA, SCN_LNK_COMDAT, SCN_MEM_WRITE, section_alignment
from native_comdats import reorder


PAYLOADS = (
    ({"??_C@_03JFJK@5?40?$AA@": 0}, 4, True),
    ({"??_C@_0CI@ICLD@VQA?5playback?55?40?5?$CIOct?530?52001?517@": 0}, 40, True),
    ({"?VerTag@@3PADA": 0, "?ReqTag@@3PADA": 76}, 112, False),
)


def order_task(raw, read_retail):
    obj = CoffObject(raw)
    sections = [sec for sec in obj.sections if sec.data and sec.name.startswith(".data")]
    if len(sections) != len(PAYLOADS):
        return raw
    required = SCN_MEM_WRITE | SCN_CNT_INITIALIZED_DATA
    if any(sec.name != ".data" or sec.relocs or sec.flags & required != required
           or section_alignment(raw, sec.number) != 4 for sec in sections):
        return raw
    definitions = {sec.number: {sym.name: sym.value for sym in obj.symbols
                              if sym.section == sec.number and sym.storage == STORAGE_EXTERNAL}
                   for sec in sections}
    selected = []
    for names, size, comdat in PAYLOADS:
        matches = [sec for sec in sections if definitions[sec.number] == names
                   and len(sec.data) == size and bool(sec.flags & SCN_LNK_COMDAT) == comdat]
        if len(matches) != 1:
            return raw
        selected.extend(matches)
    if b"".join(sec.data for sec in selected) != read_retail(0x0084E7C0, 156):
        return raw
    return reorder(raw, obj, [[sec.number for sec in selected]])


def stage(objects, out):
    if not paths.RETAIL.is_file():
        return objects
    matches = [path for path in objects if path.parts[-2:] == ("vqalib", "task.obj")]
    if len(matches) != 1:
        return objects
    source, = matches
    original = source.read_bytes()
    ordered = order_task(original, Retail(paths.RETAIL).fill)
    if ordered == original:
        return objects
    target = out / "vqa-version" / "vqalib" / source.name
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(ordered)
    return [target if path == source else path for path in objects]
