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


def stage(uuid, dxguid, directory, read_retail):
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
            dx_sections[index] = section

    # A different SDK can still use its original link order.
    if len(dx_sections) != 1:
        return (dxguid,)

    system = uuid.read_bytes()
    expected = {name: UUID_ADDRESS + index * GUID_SIZE for index, name in enumerate(UUID_SYMBOLS)}
    uuid_sections = {}
    for index, (_, start, stop) in enumerate(archive_entries(system)):
        body = system[start:stop]
        obj = CoffObject(body)
        symbols = [symbol for symbol in obj.symbols
                   if symbol.section > 0 and symbol.storage == STORAGE_EXTERNAL and symbol.name in expected]
        if not symbols:
            continue
        if len(symbols) != 1:
            return (dxguid,)
        symbol, = symbols
        address = expected.pop(symbol.name)
        contribution = readonly_guid_section(obj, address, 1, read_retail)
        if not contribution:
            return (dxguid,)
        section, _ = contribution
        uuid_sections[index] = section, address == UUID_ADDRESS
    if expected:
        return (dxguid,)

    def order_uuid(index, _name, body):
        if index not in uuid_sections:
            return body
        section, first = uuid_sections[index]
        if first:
            body = set_alignment(body, section, 16)
        return set_section_names(body, {section: SUBSECTION})

    def order_dxguid(index, _name, body):
        if index in dx_sections:
            return set_section_names(body, {dx_sections[index]: SUBSECTION})
        return body

    directory.mkdir(parents=True, exist_ok=True)
    return (write_archive(uuid, directory / uuid.name, order_uuid),
            write_archive(dxguid, directory / dxguid.name, order_dxguid))
