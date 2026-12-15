# SPDX-License-Identifier: MIT
"""Restore the native Sidebar and WOL read-only contributions."""

import re
import struct
from uuid import UUID

from coffgen import ALIGN, SCN_CNT_INITIALIZED_DATA, SCN_LNK_COMDAT, SCN_MEM_READ
from implib import _Names, _coff, _sym

from coff import STORAGE_EXTERNAL
from hybrid import Retail
from native_rules_data import replace_section, section_by_name, section_symbols
from place_reconstructed import Object
import paths


WOL_GUIDS = 0x007F7520
BROWSER_GUIDS = 0x007F7C20
# MIDL order in electronicarts/CnC_Renegade at 3e00c3a1, Code/WOLBrowser/WOLBrowser_i.c.
BROWSER_IDS = {
    "_IID_IWOLBrowserEvent": UUID("28cc9f2d-1f5f-4d3f-a8c6-0c8c2172d68d").bytes_le,
    "_IID_IWOLBrowser": UUID("0315484a-dc04-47a5-8f50-cdb7402425c5").bytes_le,
    "_IID_IWOLBrowserScript": UUID("4a992e36-766a-4ff9-af04-8541dc43b2dd").bytes_le,
    "_LIBID_WOLBrowserLib": UUID("3f326056-5b6d-4ecb-8603-b36116d3f857").bytes_le,
    "_CLSID_WOLBrowser": UUID("e6f33e57-c630-4eaf-aa4a-43f3a59ea608").bytes_le,
}
SIDEBAR_CONSTANTS = 0x007F5BE0
DECLARATION = re.compile(r"^const (?:IID|CLSID) (\w+) = \{([0-9a-fA-Fx{},\s]+)\};", re.M)


def archive_guids(source):
    """Read the numeric initializers in the archived MIDL output."""
    entries = {}
    for name, literals in DECLARATION.findall(source):
        values = [int(literal.strip(), 0) for literal in literals.replace("{", "").replace("}", "").split(",")]
        if len(values) != 11 or name in entries:
            raise ValueError("invalid WOL GUID initializer")
        entries["_" + name] = struct.pack("<IHH8B", *values)
    return entries


def verified_wol_guids(retail):
    archive = paths.ROOT / "reference/tibsun/code/wolapi/wolapi_i.c"
    if not archive.is_file():
        return {}
    entries = archive_guids(archive.read_text(encoding="ascii"))
    payload = b"".join(entries.values())
    if len(entries) != 16 or retail.fill(WOL_GUIDS, len(payload)) != payload:
        return {}
    return entries


def missing_wol_guid_pieces(retail, bindings, defined):
    """Fill bound GUIDs absent from the compiled objects using the original MIDL declarations."""
    groups = [(WOL_GUIDS, "wolapi_i.c", verified_wol_guids(retail))]
    browser = b"".join(BROWSER_IDS.values())
    if retail.fill(BROWSER_GUIDS, len(browser)) == browser:
        groups.append((BROWSER_GUIDS, "WOLBrowser_i.c", BROWSER_IDS))

    pieces = []
    for start, source, entries in groups:
        for index, (name, data) in enumerate(entries.items()):
            va = start + 16 * index
            if name in defined or bindings.get(name, (None,))[0] != va:
                continue
            pieces.append({"names": [name], "offsets": [0], "kind": "global", "va": va, "size": len(data),
                           "data": data, "relocs": [], "object": source, "region": "file"})
    return pieces


def restore_wol_guids(objects, out, retail):
    owners = [p for p in objects if p.name == "wonline.obj"]
    if len(owners) != 1:
        return objects
    entries = verified_wol_guids(retail)
    if not entries:
        return objects
    payload = b"".join(entries.values())
    path, = owners
    obj = Object(path.read_bytes())
    try:
        section = section_by_name(obj, ".rdata")
    except ValueError:
        return objects
    if (len(section.data) != 160 or section.relocs or obj.lines[section.number - 1]
            or section.data[:16] != retail.fill(WOL_GUIDS - 16, 16)):
        return objects
    definition = obj.section_definition(section)
    if any(r.symbol == definition.index for s in obj.coff.sections for r in s.relocs):
        return objects
    existing = [s for s in section_symbols(obj, section).values() if s.value >= 16]
    positions = {name:16 + 16 * i for i, name in enumerate(entries)}
    if (len(existing) != 9 or {s.value for s in existing} != set(range(16, 160, 16))
            or any(s.name not in positions or s.type or s.storage != STORAGE_EXTERNAL
                   or obj.extents[s.index] or section.data[s.value:s.value + 16] != entries[s.name]
                   for s in existing)):
        return objects
    existing_names = {s.name for s in existing}
    if len(existing_names) != len(existing) or any(name in obj.externals for name in entries.keys()-existing_names):
        return objects
    for symbol in existing:
        struct.pack_into("<I", obj.records[symbol.index], 8, positions[symbol.name])
    for name, value in positions.items():
        if name not in existing_names:
            obj.add_symbol(name, value, section.number, 0, STORAGE_EXTERNAL)
    replace_section(obj, section, section.data[:16] + payload, [])
    destination = out / "retail-wol-guids" / path.name
    destination.parent.mkdir(exist_ok=True)
    destination.write_bytes(obj.build())
    return [destination if p == path else p for p in objects]



SIDEBAR_NAMES = (
    "?DAT_007F5BE0@@3HA",
    "?DAT_007F5BE4@@3HA",
    "?WideScreenThreshold@@3HA",
    "?DAT_007F5BEC@@3HA",
    "?DAT_007F5BF0@@3HA",
    "?DAT_007F5BF4@@3HA",
    "?SidebarWidth@@3HA",
    "?DAT_007F5BFC@@3HA",
)


def move_sidebar_constants(objects, out, retail):
    owners = {name: [path for path in objects if path.name == name]
              for name in ("sidebar.obj", "txtlabel2.obj", "uicmnds.obj")}
    if any(len(paths_for_name) != 1 for paths_for_name in owners.values()):
        return objects
    sidebar, left, right = (paths_for_name[0] for paths_for_name in owners.values())
    index = objects.index(left) + 1
    if index == len(objects) or objects[index] != right:
        return objects

    obj = Object(sidebar.read_bytes())
    word = obj.externals.get("?DAT_0083F8C0@@3HA")
    names = SIDEBAR_NAMES + ("?DAT_007F5C00@@3HA",) if word else SIDEBAR_NAMES
    if not all(name in obj.externals for name in names):
        return objects
    selected = [obj.externals[name] for name in names]
    numbers = {s.section for s in selected}
    if len(numbers) != 1 or min(numbers) <= 0:
        return objects
    section = obj.coff.sections[next(iter(numbers)) - 1]
    if (section.name != ".data" or section.flags & SCN_LNK_COMDAT or section.relocs
            or obj.lines[section.number - 1]):
        return objects
    # Leave the writable word before the screen dimensions in Sidebar.
    prefix = section.data[:4] if word else b""
    content = section.data[len(prefix):]
    if word and (word.section != section.number or word.value or word.type or obj.extents[word.index]
                 or prefix != struct.pack("<i", 2) or prefix != retail.fill(0x0083F8C0, 4)):
        return objects
    if len(content) != len(names) * 4 or content != retail.fill(SIDEBAR_CONSTANTS, len(content)):
        return objects
    definitions = section_symbols(obj, section)
    expected = [(i*4, name) for i,name in enumerate(names)]
    section_index = obj.section_definition(section).index
    layout = [(0, word.name)] if word else []
    layout.extend((len(prefix) + offset, name) for offset, name in expected)
    if (sorted((s.value, s.name) for s in definitions.values()) != layout
            or any(s.type or s.storage != STORAGE_EXTERNAL or obj.extents[s.index] for s in selected)
            or any(r.symbol == section_index
                   for other in obj.coff.sections for r in other.relocs)):
        return objects

    names = _Names()
    exports = [_sym(names, name, offset, 1, STORAGE_EXTERNAL) for offset, name in expected]
    flags = ALIGN[4] | SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ
    readonly = _coff([(".rdata", flags, content, [])], exports, bytes(names.table))
    for symbol in selected:
        struct.pack_into("<Ih", obj.records[symbol.index], 8, 0, 0)
    replace_section(obj, section, prefix, [])
    directory = out / "retail-sidebar"
    directory.mkdir(exist_ok=True)
    adjusted = directory / sidebar.name
    adjusted.write_bytes(obj.build())
    constants = directory / "sidebar-constants.obj"
    constants.write_bytes(readonly)
    staged = [adjusted if item == sidebar else item for item in objects]
    staged.insert(index, constants)
    return staged


def stage(objects, out):
    if not paths.RETAIL.is_file():
        return objects
    retail = Retail(paths.RETAIL)
    return restore_wol_guids(move_sidebar_constants(objects, out, retail), out, retail)
