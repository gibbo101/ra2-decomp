# SPDX-License-Identifier: MIT
"""Identify the ATL GUIDs retained in the native CD link."""

import paths
from coff import CoffObject
from coffgen import CLASS_EXTERNAL, SCN_LNK_COMDAT
from hybrid import Retail


GUID_SIZE = 16

# VC6 emits these ATL type-library identifiers as unreferenced COMDATs.
ATL_FIRST = 0x007EB788
ATL_GUIDS = (
    "_IID_IDocHostUIHandlerDispatch",
    "_IID_IInternalConnection",
    "_IID_IAxWinAmbientDispatch",
    "_IID_IAxWinHostWindow",
    "_IID_IRegistrar",
    "_CLSID_Registrar",
    "_LIBID_ATLLib",
)


def retained_atl_guids(objects):
    """Keep the ATL GUIDs present in the CD but discarded by LINK /OPT:REF."""
    browser = [path for path in objects if path.name == "webbrowser.obj"]
    if len(browser) != 1 or not paths.RETAIL.is_file():
        return ()
    obj = CoffObject(browser[0].read_bytes())
    definitions = {symbol.name: symbol for symbol in obj.symbols
                   if symbol.section > 0 and symbol.storage == CLASS_EXTERNAL}
    if not all(name in definitions for name in ATL_GUIDS):
        return ()
    read_retail = Retail(paths.RETAIL).fill
    for i, name in enumerate(ATL_GUIDS):
        definition = definitions[name]
        section = obj.sections[definition.section - 1]
        if (definition.value or definition.type or section.name != ".rdata"
                or not section.flags & SCN_LNK_COMDAT or section.relocs
                or len(section.data) != GUID_SIZE
                or section.data != read_retail(ATL_FIRST + i * GUID_SIZE, GUID_SIZE)):
            raise ValueError(f"unexpected compiled ATL GUID {name}")
    return ATL_GUIDS
