# SPDX-License-Identifier: MIT
"""Stage the Init to Startup data interval when Session's six descriptors match: the two flags
move to Startup and the MPScore header pair precedes Session, all validated before any output."""
import struct

from coff import CoffObject
from coffgen import CLASS_EXTERNAL, CLASS_STATIC, REL_DIR32, section_alignment
from native_comdats import reorder
from native_readonly_literals import (MAPGEN_LITERALS, incoming, read_scalar, resize_readonly,
                                      verified_operand)
from native_rtti import descriptors, verified_order
from native_rules_data import replace_section, section_by_name, section_symbols
from place_reconstructed import Object


MEMBERS = ("init.obj", "mapgen.obj", "mpscore.obj", "session.obj", "startup.obj")
VIDEO = "?bVideoBackBuffer@Game@@3_NA"
AUDIO = "?AudioAllowed@@3HA"
REGISTER = "?dwRegisterMap@@3KA"


def long_house_tail(raw, obj, found, earlier, read):
    # Ending on Vector instead of TypeList puts TXT_LOW_POWER four bytes late.
    # The next eight-byte boundary doubles that displacement before Init.
    group = verified_order(raw, obj, found, earlier, 0x00824680, 0x00824714,
                           read, compiled_ends=(0x00824717,))
    if len(group) != 3 or sorted(group) != group[1:] + group[:1]:
        return False
    first = next((s for s in obj.sections[max(group):] if s.name == ".data" and s.data), None)
    return (first is not None and not first.relocs and section_alignment(raw, first.number) == 4
            and first.data == read(0x00824714, 14) == b"TXT_LOW_POWER\0")


def session_order(raw, obj, earlier, read, *, long_tail=False):
    # The two compiled orders end with MultiMission or PhoneEntryClass.
    # Both align RECORD.BIN at 0x0083EEB0 before the rotation.
    found = descriptors(raw, obj)
    group = verified_order(raw, obj, found, earlier, 0x0083ED60, 0x0083EEA9,
                           read, compiled_ends=(0x0083EEAD, 0x0083EEB0))
    phone_last = group[2:] + group[:2]
    mission_last = group[:2] + group[4:] + group[2:4]
    # The MultiMission layout can already have an aligned MapGen interval.
    # Only the longer House tail leaves room to remove the two Init flags.
    allowed = (phone_last, mission_last) if long_tail else (phone_last,)
    if (len(group) != 6 or sorted(group) not in allowed
            or read(0x0083EEA9, 14) != bytes(3) + b"RECORD.BIN\0"):
        return []
    if read(0x0083ED44, 28) != b"TXT_CWAIT_STAR70" + bytes(4) + b"P\0\0\0T\0\0\0":
        return []
    folded = {s.number for name, s in found.items() if earlier.get(name) == s.data}
    live = [s for s in obj.sections if s.name == ".data" and s.data and s.number not in folded]
    before = [s.data for s in live if s.number < min(group)]
    after = next((s for s in live if s.number > max(group)), None)
    if (before[-3:] != [b"TXT_CWAIT_STAR70\0", b"P\0", b"T\0"] or after is None
            or after.relocs or after.data != b"RECORD.BIN\0" or section_alignment(raw, after.number) != 4):
        return []
    return group


def ordinary(obj, section, size):
    definition = obj.section_definition(section)
    if (len(section.data) != size or obj.lines[section.number - 1]
            or any(r.symbol == definition.index for s in obj.coff.sections for r in s.relocs)):
        raise ValueError("unexpected control contribution")
    return section_symbols(obj, section).values()


def flags(init, startup, starts, read):
    source = section_by_name(init, ".data")
    target = section_by_name(startup, ".data")
    symbols = ordinary(init, source, 120)
    register, = ordinary(startup, target, 4)
    if (register.name != REGISTER or register.value or target.relocs
            or source.flags != 0xC0400040 or target.flags != 0xC0300040
            or {(s.name, s.value) for s in symbols if s.value < 8} != {(AUDIO, 0), (VIDEO, 4)}
            or any(s.storage != CLASS_EXTERNAL or s.type or init.extents[s.index]
                   for s in symbols if s.value < 8)
            or any(r.offset < 8 or r.type != REL_DIR32 for r in source.relocs)
            or startup.externals[VIDEO].section != 0 or AUDIO in startup.externals):
        raise ValueError("unexpected Init or Startup symbols")
    values = source.data[4:8] + source.data[:4] + target.data
    if (values != read(0x00840A6C, 12)
            or not verified_operand(init, "?Allocate_Surfaces@@YI_NABV?$TRect@H@@000_N@Z",
                                    0x005340C1, 0x00840A6C, VIDEO, starts, read)
            or not verified_operand(init, "?Parse_Command_Line@@YI_NHQAPAD@Z", 0x0052F6DC,
                                    0x00840A70, AUDIO, starts, read)):
        raise ValueError("unexpected startup flags")
    for s in symbols:
        if s.name in (VIDEO, AUDIO):
            struct.pack_into("<Ih", init.records[s.index], 8, 0, 0)
        else:
            struct.pack_into("<I", init.records[s.index], 8, s.value - 8)
    replace_section(init, source, source.data[8:],
                    [(r.offset - 8, r.symbol, r.type) for r in source.relocs])
    struct.pack_into("<I", startup.records[register.index], 8, 8)
    struct.pack_into("<Ih", startup.records[startup.externals[VIDEO].index], 8, 0, target.number)
    startup.add_symbol(AUDIO, 4, target.number, 0, CLASS_EXTERNAL)
    replace_section(startup, target, values, [])


def startup_order(raw, read):
    obj = CoffObject(raw)
    dll, register, vector = [s for s in obj.sections if s.name == ".data" and s.data][:3]
    if (dll.data != b"blowfish.dll\0" or dll.flags != 0xC0301040 or dll.relocs
            or register.data + dll.data != read(0x00840A74, 17)
            or vector.data[8:] != b".?AV?$VectorClass@K@@\0" or vector.flags != 0xC0401040):
        raise ValueError("unexpected Startup section order")
    return reorder(raw, obj, [[register.number, dll.number]])


def headers(score, starts, read):
    rd = section_by_name(score, ".rdata")
    wr = section_by_name(score, ".data")
    names = {s.name: s for s in ordinary(score, rd, 216)}
    pointers = list(ordinary(score, wr, 120))
    first, flags = names["_DAT_0082FDFC"], names["_DAT_0082FE04"]
    if (rd.relocs or rd.data[176:] != read(0x0082FDFC, 40)
            or sorted(s.value for s in names.values()) != [0, 8, 16, 176, 184]
            or (first.value, flags.value) != (176, 184)
            or sorted((s.value, s.name) for s in pointers) != [
                (i, f"?DAT_{0x00844B24 + i:08X}@@3PADA") for i in range(0, 120, 4)]
            or any(wr.data) or [r.offset for r in wr.relocs] != list(range(0, 120, 4))
            or any(r.type != REL_DIR32 for r in wr.relocs)):
        raise ValueError("unexpected MPScore table")
    # The second relocation is the one-past pointer in the loop comparison.
    # The subsequent loop references the flag array through its own symbol.
    reader = "?FUN_005C9B10@@YGHPAUHWND__@@IIJ@Z"
    function = score.externals[reader]
    section = score.coff.sections[function.section - 1]
    refs = set()
    for va, addend in ((0x005C9D8E, 0), (0x005C9DC5, 8)):
        off = function.value + va - starts[reader]
        if (section.data[off:off + 4] != struct.pack("<I", addend)
                or read(va, 4) != struct.pack("<I", 0x0082FDFC + addend)):
            raise ValueError("unexpected score header operand")
        refs.update((section.number, i) for i, r in enumerate(section.relocs)
                    if r.offset == off and r.symbol == first.index and r.type == REL_DIR32)
    if (len(refs) != 2 or refs != incoming(score, first.name)
            or not verified_operand(score, reader, 0x005C9E4F, 0x0082FE04, flags.name, starts, read)):
        raise ValueError("unexpected score header references")
    for s in pointers:
        struct.pack_into("<I", score.records[s.index], 8, s.value + 8)
    struct.pack_into("<Ih", score.records[first.index], 8, 0, wr.number)
    struct.pack_into("<I", score.records[flags.index], 8, 176)
    replace_section(score, rd, rd.data[:176] + rd.data[184:], [])
    replace_section(score, wr, rd.data[176:184] + wr.data,
                    [(r.offset + 8, r.symbol, r.type) for r in wr.relocs])


def region_weight(obj, starts, read):
    section = section_by_name(obj, ".rdata")
    fn, va, address, old, _ = MAPGEN_LITERALS[0]
    name = "_mapgen_region_angle_literal"
    existing = read_scalar(obj, old, 8, address, read)
    site = verified_operand(obj, fn, va, address, old, starts, read)
    if (not existing or not site or len(section.data) != 352
            or any(s.name == name for s in obj.coff.symbols)):
        raise ValueError("unexpected region angle constant")
    number, rank = site
    index = obj.add_symbol(name, len(section.data), section.number, 0, CLASS_STATIC)
    offset, _, kind = obj.relocations[number - 1][rank]
    obj.relocations[number - 1][rank] = (offset, index, kind)
    if not resize_readonly(obj, section, section.data + existing[2], False):
        raise ValueError("cannot resize MapGen contribution")


def stage(objects, out, rows, read):
    members = [p for p in objects if p.name in MEMBERS]
    if [p.name for p in members] != list(MEMBERS):
        return objects
    init, gen, score, session, startup = members
    raw = session.read_bytes()
    obj = CoffObject(raw)
    earlier = {}
    long_tail = False
    for path in objects[:objects.index(session)]:
        data = path.read_bytes()
        if b"??_R0?AV?$VectorClass@" in data or b"??_R0?AV?$DynamicVectorClass@" in data:
            unit = CoffObject(data)
            found = descriptors(data, unit)
            if path.name == "house.obj":
                long_tail = long_house_tail(data, unit, found, earlier, read)
            for name, section in found.items():
                earlier.setdefault(name, section.data)
    group = session_order(raw, obj, earlier, read, long_tail=long_tail)
    if not group:
        return objects
    starts = {r["symbol"]: r["address"] for r in rows}
    try:
        settings = Object(init.read_bytes())
        main = Object(startup_order(startup.read_bytes(), read))
        generator, scores = Object(gen.read_bytes()), Object(score.read_bytes())
        flags(settings, main, starts, read)
        headers(scores, starts, read)
        region_weight(generator, starts, read)
        result = (settings.build(), generator.build(), scores.build(), reorder(raw, obj, [group]), main.build())
    except (KeyError, ValueError):
        return objects
    folder = out / "native-controls"
    folder.mkdir(parents=True, exist_ok=True)
    for path, data in zip(members, result):
        (folder / path.name).write_bytes(data)
    return [folder / p.name if p in members else p for p in objects]
