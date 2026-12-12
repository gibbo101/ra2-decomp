# SPDX-License-Identifier: MIT
"""Place the audited application and locomotion GUID runs together in native links."""

import struct

import paths
from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, SCN_LNK_COMDAT, read_symbols, truncate_section
from hybrid import Retail
from implib import _Names, _coff, _sym
from native_readonly_data import BROWSER_IDS


GUID_START, GUID_END = 0x007E94F0, 0x007E9B50
ROCKET_ADDRESS = 0x007E9AD0
ROCKET_SYMBOL = "?Rocket@CLSIDs@LocomotionClass@@2U_GUID@@B"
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


def extract(raw, slots):
    """Remove verified GUID definitions and leave their linked references intact."""
    obj = CoffObject(raw)
    sections = [section for section in obj.sections if section.name == ".rdata" and section.data
                and not section.flags & SCN_LNK_COMDAT]
    if len(sections) != 1:
        raise ValueError("expected one plain read-only contribution")
    section, = sections
    records = [row for row in read_symbols(raw) if row[3] == section.number]
    definitions = [row for row in records if row[1] == ".rdata" and row[2] == 0
                   and row[4:] == (CLASS_STATIC, 1)]
    if (len(definitions) != 1 or section.relocs
            or any(reloc.symbol == definitions[0][0] for sec in obj.sections for reloc in sec.relocs)):
        raise ValueError("read-only GUID contribution has unsupported references")

    names = {}
    offsets = set()
    moved = set()
    for index, name, value, _, storage, aux in records:
        guid = section.data[value:value + GUID_SIZE]
        if storage != CLASS_EXTERNAL or guid not in slots:
            continue
        if aux or value % 8 or guid in names or value in offsets:
            raise ValueError(f"ambiguous GUID definition {name}")
        names[guid] = name
        offsets.add(value)
        moved.add(index)

    remaining = bytearray()
    pointer, = struct.unpack_from("<I", raw, 20 + (section.number - 1) * 40 + 20)
    table, = struct.unpack_from("<I", raw, 8)
    data = bytearray(raw)
    start = 0
    ordered = sorted(offsets)
    for offset in ordered:
        if offset < start:
            raise ValueError("overlapping GUID definitions")
        remaining.extend(section.data[start:offset])
        start = offset + GUID_SIZE
    remaining.extend(section.data[start:])
    for index, name, value, _, _, _ in records:
        if index == definitions[0][0]:
            continue
        if index in moved:
            struct.pack_into("<Ih", data, table + 18 * index + 8, 0, 0)
        else:
            if any(offset <= value < offset + GUID_SIZE for offset in offsets):
                raise ValueError(f"another definition overlaps a moved GUID: {name}")
            value -= GUID_SIZE * sum(offset < value for offset in offsets)
            struct.pack_into("<I", data, table + 18 * index + 8, value)
    data[pointer:pointer + len(remaining)] = remaining
    return truncate_section(data, section.number, len(remaining)), names


def stage(objects, out):
    """Stage the complete GUID run immediately after the dialog constants."""
    by_name = {name: [path for path in objects if path.name == name]
               for name in ("app.obj", "loco.obj", "gdlgsupp.obj", "globals.obj")}
    if not paths.RETAIL.is_file() or any(len(found) != 1 for found in by_name.values()):
        return objects
    app, loco, left, right = (paths_found[0] for paths_found in by_name.values())
    if objects.index(left) >= objects.index(right):
        return objects

    read_retail = Retail(paths.RETAIL).fill
    rocket_payload = read_retail(ROCKET_ADDRESS, GUID_SIZE)
    expected = {address: read_retail(address, GUID_SIZE)
                for address in range(GUID_START, GUID_END, GUID_SIZE)}
    if len(set(expected.values())) != len(expected):
        raise ValueError("retail GUID run contains repeated entries")
    rocket_inputs = [path for path in objects if path.name == "rocket.obj"]
    staged = {}
    rocket_names = {}
    if len(rocket_inputs) == 1:
        rocket, = rocket_inputs
        rocket_data, rocket_names = extract(rocket.read_bytes(), {rocket_payload})
        if rocket_names and rocket_names != {rocket_payload: ROCKET_SYMBOL}:
            raise ValueError("unexpected Rocket GUID definition")
        if rocket_names:
            staged[rocket] = rocket_data
    # A partial input list can stage the two original runs without Rocket.
    if not rocket_names:
        del expected[ROCKET_ADDRESS]
    slots = {guid: index for index, guid in enumerate(expected.values())}
    app_data, app_names = extract(app.read_bytes(), slots)
    loco_data, loco_names = extract(loco.read_bytes(), slots)
    names = app_names | loco_names | rocket_names
    if names.keys() != slots.keys():
        return objects
    if len(names) != len(app_names) + len(loco_names) + len(rocket_names):
        raise ValueError("several objects define the same GUID in the verified runs")
    if len(set(names.values())) != len(names):
        raise ValueError("compiled GUID run contains repeated symbols")

    staged.update({app: app_data, loco: loco_data})
    directory = out / "ordered-guids"
    directory.mkdir(parents=True, exist_ok=True)
    copies = {path: directory / path.name for path in staged}
    for path, blob in staged.items():
        copies[path].write_bytes(blob)
    strings = _Names()
    ordered = sorted(names, key=slots.__getitem__)
    exports = [_sym(strings, names[guid], index * GUID_SIZE, 1, CLASS_EXTERNAL)
               for index, guid in enumerate(ordered)]
    combined = _coff([(".rdata", 0x40400040, b"".join(ordered), [])], exports, bytes(strings.table))
    guid_object = directory / "native-guid-order.obj"
    guid_object.write_bytes(combined)
    result = [copies.get(path, path) for path in objects]
    boundary = objects.index(left) + 1 if rocket_names else objects.index(right)
    result.insert(boundary, guid_object)
    return result


# These browser GUIDs follow the last project vtables in the retail link.
BROWSER_GUIDS = {
    0x007F7C20: "_IID_IWOLBrowserEvent",
    0x007F7C30: "_IID_IWOLBrowser",
    0x007F7C60: "_CLSID_WOLBrowser",
}


def browser_interfaces(objects, extracted, read):
    """Complete the three browser IIDs from the MIDL record used by the source-data link."""
    # There is no incoming code reference to the Script IID. Verify the complete
    # MIDL sequence, including the following type library and class identifiers.
    if any(BROWSER_IDS[name] != guid for guid, name in extracted.items()):
        return extracted
    sequence = b"".join(BROWSER_IDS.values())
    if read(min(BROWSER_GUIDS), len(sequence)) != sequence:
        return extracted
    script = "_IID_IWOLBrowserScript"
    if any(script.encode() in path.read_bytes() for path in objects):
        return extracted
    return {**extracted, BROWSER_IDS[script]: script}


def stage_browser(objects, out, read):
    """Move the verified browser identifiers after XSurface in MIDL order."""
    browsers = [path for path in objects if path.name == "webbrowser.obj"]
    surfaces = [path for path in objects if path.name == "xsurface.obj"]
    if len(browsers) != 1 or len(surfaces) != 1:
        return objects
    browser, = browsers
    surface, = surfaces
    if objects.index(browser) >= objects.index(surface):
        return objects

    expected = {read(address, GUID_SIZE): name for address, name in BROWSER_GUIDS.items()}
    if len(expected) != len(BROWSER_GUIDS):
        return objects
    remaining, extracted = extract(browser.read_bytes(), expected)
    if extracted != expected:
        return objects
    extracted = browser_interfaces(objects, extracted, read)
    order = list(BROWSER_IDS)
    ordered = sorted(extracted, key=lambda guid: order.index(extracted[guid]))
    directory = out / "browser-guids"
    directory.mkdir(parents=True, exist_ok=True)
    copy = directory / browser.name
    copy.write_bytes(remaining)
    strings = _Names()
    names = [_sym(strings, extracted[guid], index * GUID_SIZE, 1, CLASS_EXTERNAL)
             for index, guid in enumerate(ordered)]
    tail = directory / "browser-guid-tail.obj"
    tail.write_bytes(_coff([(".rdata", 0x40400040, b"".join(ordered), [])], names, bytes(strings.table)))
    result = [copy if path == browser else path for path in objects]
    result.insert(result.index(surface) + 1, tail)
    return result
