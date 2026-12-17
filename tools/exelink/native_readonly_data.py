# SPDX-License-Identifier: MIT
"""Verify WOL identifiers for incomplete hybrid inputs."""

import re
import struct
from uuid import UUID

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
