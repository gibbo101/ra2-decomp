# SPDX-License-Identifier: MIT
"""Shared section operations for native COFF objects."""

import struct

from coffgen import SCN_LNK_COMDAT


def section_symbols(obj, section):
    definition = obj.section_definition(section)
    return {s.index: s for s in obj.coff.symbols
            if s.section == section.number and s.index != definition.index}


def section_by_name(obj, name):
    section, = [s for s in obj.coff.sections if s.name == name and s.data and not s.flags & SCN_LNK_COMDAT]
    return section


def replace_section(obj, section, payload, relocations):
    slot = section.number - 1
    obj.data[slot] = bytes(payload)
    obj.relocations[slot] = relocations
    record = obj.section_definition(section).index + 1
    struct.pack_into("<IH", obj.records[record], 0, len(payload), len(relocations))
