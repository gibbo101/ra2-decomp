# SPDX-License-Identifier: MIT
"""Use the archived CPU vendor buffer at the original diagnostic operands."""

from coffgen import CLASS_EXTERNAL, rename_symbols
from native_filename_pools import retire_copies
from native_readonly_literals import incoming, verified_operand
from place_reconstructed import Object


LITERAL = "??_C@_0O@FNHG@Not?5available?$AA@"
VENDOR = "_VendorID"
ADDRESS = 0x0084E865
USERS = {
    "facing.obj": (("?Dump_Exception_Info@@YIXPAU_EXCEPTION_POINTERS@@@Z", 0x004C8B01),),
    "init.obj": (("?Version_Dialog_Proc@@YGHPAUHWND__@@IIJ@Z", 0x00531BC0),),
    "queue.obj": (("?Print_CRCs@@YIXPAVEventClass@@@Z", 0x0064DFFD),
                  ("?Write_Sync_File@@YIXHPAVEventClass@@@Z", 0x00651838)),
}


def bind(raw, sites, starts, read, payload):
    obj = Object(raw)
    relocated = {verified_operand(obj, function, address, ADDRESS, LITERAL, starts, read)
                 for function, address in sites}
    if None in relocated or len(relocated) != len(sites) or relocated != incoming(obj, LITERAL):
        raise ValueError("unexpected operands of the CPU vendor string")
    defined, = (s for s in obj.coff.symbols if s.name == LITERAL and s.section > 0)
    vendor = obj.externals.get(VENDOR)
    index = vendor.index if vendor else obj.add_symbol(VENDOR, 0, 0, 0, CLASS_EXTERNAL)
    for sec, relocs in zip(obj.coff.sections, obj.relocations):
        if sec.name.startswith(".debug$"):
            obj.relocations[sec.number - 1] = [
                (off, index if target == defined.index else target, kind) for off, target, kind in relocs
            ]
    for section, i in relocated:
        offset, _, kind = obj.relocations[section - 1][i]
        obj.relocations[section - 1][i] = offset, index, kind
    retired = retire_copies(obj.build(), [(LITERAL, payload)])
    if retired is None:
        raise ValueError("unexpected CPU vendor string COMDAT")
    # The retired COFF symbol still needs a resolvable external name.
    changed, count = rename_symbols(retired, {LITERAL: VENDOR}, retarget=False, undefined=True)
    if count != 1:
        raise ValueError("unexpected retired CPU vendor string symbol")
    return changed


def stage(objects, out, rows, read):
    if not any(p.name in USERS for p in objects):
        return objects
    owners = []
    for path in objects:
        if path.name == "detproc.obj":
            obj = Object(path.read_bytes())
            symbol = obj.externals.get(VENDOR)
            if symbol is not None and symbol.section > 0:
                owners.append((obj, symbol))
    (owner, symbol), = owners
    section = owner.coff.sections[symbol.section - 1]
    payload = b"Not available\0"
    if (section.name != ".data" or section.data[symbol.value:symbol.value + len(payload)] != payload
            or read(ADDRESS, len(payload)) != payload):
        raise ValueError("unverified original CPU vendor buffer")
    starts = {row["symbol"]: row["address"] for row in rows}
    directory = out / "retail-vendor-buffer"
    directory.mkdir(parents=True, exist_ok=True)
    changed = {}
    for name, sites in USERS.items():
        source, = (p for p in objects if p.name == name)
        destination = directory / name
        destination.write_bytes(bind(source.read_bytes(), sites, starts, read, payload))
        changed[source] = destination
    return [changed.get(p, p) for p in objects]
