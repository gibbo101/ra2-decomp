# SPDX-License-Identifier: MIT
"""Place the verified UUID and DirectX SDK archive contributions in retail order."""
from pathlib import PureWindowsPath

from coff import CoffObject, STORAGE_EXTERNAL
from coffgen import set_alignment, set_section_names
from crt_ident import archive_entries
from native_crt import write_archive


UUID_ADDRESS = 0x007F7C70
UUID_SYMBOLS = (
    "_IID_IPersist",
    "_IID_IPersistStream",
    "_IID_IUnknown",
    "_IID_IClassFactory",
    "_IID_IEnumConnections",
    "_IID_IConnectionPoint",
    "_IID_IConnectionPointContainer",
    "_IID_IEnumConnectionPoints",
    "_IID_IStream",
    "_IID_IPropertySetStorage",
    "_FMTID_SummaryInformation",
)
GUID_SIZE = 16
DXGUID_ADDRESS = UUID_ADDRESS + len(UUID_SYMBOLS) * GUID_SIZE
DXGUID_COUNT = 391
SUBSECTION = ".rdata$!"

# CD addresses of the four GUIDs referenced from the individual VC6 members.
VC6_IDS = {
    "_IID_IDirectDraw2": 0x007F7D50,
    "_IID_IDirect3D2": 0x007F8070,
    "_IID_IDirect3DHALDevice": 0x007F80B0,
    "_IID_IDirect3DTexture2": 0x007F8130,
}


# VC6 has only 15 linked slots before the CRT. Keep Direct3D2 at 0x7F7C70,
# the two intact UUID runs, and DirectDraw2 at its CD address 0x7F7D50.
VC6_ORDER = (
    "_IID_IDirect3D2",
    *UUID_SYMBOLS[1:8],
    "_IID_IPersist",
    *UUID_SYMBOLS[9:],
    "_IID_IDirect3DHALDevice",
    "_IID_IDirect3DTexture2",
    "_IID_IStream",
    "_IID_IDirectDraw2",
)

# Manifest roots pull UUID.LIB first. Keep its full run followed by
# the three Direct3D members and DirectDraw2 at its retail address.
VC6_MANIFEST_ORDER = (*UUID_SYMBOLS, "_IID_IDirect3D2", "_IID_IDirect3DHALDevice",
                      "_IID_IDirect3DTexture2", "_IID_IDirectDraw2")


def individual_sections(archive, read_retail):
    sections = {}
    seen = set()
    for index, (name, start, stop) in enumerate(archive_entries(archive)):
        member = PureWindowsPath(name).stem.lower()
        if not member.startswith("guid") or not member[4:].isdigit():
            continue
        obj = CoffObject(archive[start:stop])
        for symbol in obj.symbols:
            if symbol.name not in VC6_IDS or symbol.storage != STORAGE_EXTERNAL or symbol.section <= 0:
                continue
            entry = readonly_guid_section(obj, VC6_IDS[symbol.name], 1, read_retail)
            if not entry or entry[0] != symbol.section or symbol.name in seen or index in sections:
                return {}
            seen.add(symbol.name)
            sections[index] = entry[0], symbol.name
    return sections if seen == VC6_IDS.keys() else {}


def readonly_guid_section(obj, address, count, read_retail):
    """Identify a complete reloc-free GUID contribution and verify its symbol offsets."""
    sections = [section for section in obj.sections if section.name == ".rdata" and section.data]
    if len(sections) != 1:
        return None
    section, = sections
    size = count * GUID_SIZE
    if section.relocs or len(section.data) != size or section.data != read_retail(address, size):
        return None
    symbols = [symbol for symbol in obj.symbols
               if symbol.section == section.number and symbol.storage == STORAGE_EXTERNAL]
    if sorted(symbol.value for symbol in symbols) != list(range(0, size, GUID_SIZE)):
        return None
    return section.number, symbols


def stage(uuid, dxguid, directory, read_retail, *, keep_manifest=False):
    """Reorder supported archive members while preserving linker indexes and payloads."""
    directx = dxguid.read_bytes()
    dx_sections = {}
    for index, (name, start, stop) in enumerate(archive_entries(directx)):
        if PureWindowsPath(name).name.casefold() != "dxguid.obj":
            continue
        body = directx[start:stop]
        contribution = readonly_guid_section(CoffObject(body), DXGUID_ADDRESS, DXGUID_COUNT, read_retail)
        if contribution:
            section, _ = contribution
            dx_sections[index] = section, None

    compact = not dx_sections
    if compact:
        slots = VC6_MANIFEST_ORDER if keep_manifest else VC6_ORDER
        dx_sections = individual_sections(directx, read_retail)
        if not dx_sections:
            return (dxguid,)
    elif len(dx_sections) != 1:
        return (dxguid,)

    system = uuid.read_bytes()
    expected = {name: UUID_ADDRESS + index * GUID_SIZE for index, name in enumerate(UUID_SYMBOLS)}
    uuid_sections = {}
    for index, (_, start, stop) in enumerate(archive_entries(system)):
        body = system[start:stop]
        obj = CoffObject(body)
        symbols = [symbol for symbol in obj.symbols
                   if symbol.section > 0 and symbol.storage == STORAGE_EXTERNAL and symbol.name in UUID_SYMBOLS]
        if not symbols:
            continue
        if len(symbols) != 1 or symbols[0].name not in expected:
            return (dxguid,)
        symbol, = symbols
        address = expected.pop(symbol.name)
        contribution = readonly_guid_section(obj, address, 1, read_retail)
        if not contribution or contribution[0] != symbol.section:
            return (dxguid,)
        section, _ = contribution
        uuid_sections[index] = section, symbol.name
    if expected:
        return (dxguid,)

    def order(sections):
        def edit(index, _name, body):
            if index not in sections:
                return body
            section, symbol = sections[index]
            group = SUBSECTION
            first = symbol == UUID_SYMBOLS[0]
            if compact:
                # LINK sorts these subsections before the CRT's .rdata$0.
                slot = slots.index(symbol)
                group = ".rdata$" + chr(ord("!") + slot)
                first = slot == 0
            if first:
                body = set_alignment(body, section, 16)
            return set_section_names(body, {section: group})
        return edit

    directory.mkdir(parents=True, exist_ok=True)
    return (write_archive(uuid, directory / uuid.name, order(uuid_sections)),
            write_archive(dxguid, directory / dxguid.name, order(dx_sections)))
