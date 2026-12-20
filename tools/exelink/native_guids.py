# SPDX-License-Identifier: MIT
"""Identify the ATL GUIDs retained in the native CD link."""

import paths
import prepare
from coff import CoffObject
from coffgen import CLASS_EXTERNAL, SCN_LNK_COMDAT
from hybrid import Retail


GUID_SIZE = 16
GUID_PREFIXES = ("_IID_", "_CLSID_", "_LIBID_")


def retained_atl_guids(objects):
    """Verify the ATL header's GUID run in COFF section order against names.csv and the CD."""
    browser = [path for path in objects if path.name == "webbrowser.obj"]
    if len(browser) != 1 or not paths.RETAIL.is_file():
        return ()
    obj = CoffObject(browser[0].read_bytes())
    definitions = sorted((s for s in obj.symbols if s.section > 0 and s.storage == CLASS_EXTERNAL
                          and s.name.startswith(GUID_PREFIXES)), key=lambda s: s.section)
    # WebBrowser defines only the seven ATL GUIDs. Reject partial groups.
    if len(definitions) != 7 or len({s.name for s in definitions}) != len(definitions):
        return ()
    bindings = prepare.bindings()
    if any(s.name not in bindings for s in definitions):
        return ()
    read_retail = Retail(paths.RETAIL).fill
    start = int(bindings[definitions[0].name], 16)
    for i, definition in enumerate(definitions):
        section = obj.sections[definition.section - 1]
        address = start + i * GUID_SIZE
        if (int(bindings[definition.name], 16) != address
                or definition.section != definitions[0].section + i
                or definition.value or definition.type or section.name != ".rdata"
                or not section.flags & SCN_LNK_COMDAT or section.relocs
                or len(section.data) != GUID_SIZE or section.data != read_retail(address, GUID_SIZE)):
            raise ValueError(f"unexpected compiled ATL GUID {definition.name}")
    return tuple(s.name for s in definitions)
