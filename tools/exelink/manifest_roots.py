# SPDX-License-Identifier: MIT
"""Find manifest functions the VC6 REF link already keeps through relocations."""

import struct
from collections import defaultdict
from typing import NamedTuple

from coff import CoffObject, REL_DIR32, REL_REL32, STORAGE_EXTERNAL
from coffgen import (CLASS_WEAK_EXTERNAL, SCN_CNT_CODE, SCN_CNT_INITIALIZED_DATA,
                     SCN_LNK_COMDAT, SCN_LNK_INFO, SCN_LNK_REMOVE)
from verify_vtable import IMAGE_WEAK_EXTERN_SEARCH_ALIAS, IMAGE_WEAK_EXTERN_SEARCH_LIBRARY


SCN_MEM_DISCARDABLE = 0x02000000


class ProjectReferences(NamedTuple):
    defined: set[str]
    live: set[str]

    def manifest_roots(self, wanted):
        return (wanted & self.defined) - self.live

    def direct_thunks(self, sections):
        # An __imp_ reference keeps the slot, not the jump. Later CRT runs
        # also depend on extraction order, even if a call retains the jump.
        return {name for name, section in sections.items() if section == ".text" and name in self.live}

    def direct_crt(self, sections, roots):
        """Omit live CRT functions while preserving the order of archive extraction."""
        owners = {}
        for row in sections:
            if row["symbols"]:
                name = min(row["symbols"], key=lambda item: item[1])[0]
                owners[name] = row["library"].casefold(), row["member_index"]

        # Work from the remaining roots in link order. A required function
        # already extracts its member. Otherwise keep the first one explicit.
        members = defaultdict(list)
        for name in roots:
            if name in owners:
                members[owners[name]].append(name)
        remove = set()
        for names in members.values():
            direct = self.live.intersection(names) - self.defined
            if len(direct) == len(names):
                direct.remove(names[0])
            remove.update(direct)
        return remove


def project_references(objects, library_symbols):
    """Find project definitions and symbols reached from ordinary input sections."""
    defined = set()
    live = set()
    edges = {}
    defaults = defaultdict(set)
    for path in objects:
        raw = path.read_bytes()
        obj = CoffObject(raw)
        symtab, = struct.unpack_from("<I", raw, 8)
        definitions = defaultdict(set)
        for s in obj.symbols:
            if s.storage == STORAGE_EXTERNAL and s.section > 0:
                defined.add(s.name)
                definitions[s.section].add(s.name)
            elif s.storage == CLASS_WEAK_EXTERNAL:
                # The first auxiliary record names the default symbol by index.
                record = symtab + 18 * s.index
                fallback = None
                if raw[record + 17] == 1:
                    index, kind = struct.unpack_from("<II", raw, record + 18)
                    target = obj.by_index.get(index)
                    if (kind in (IMAGE_WEAK_EXTERN_SEARCH_LIBRARY, IMAGE_WEAK_EXTERN_SEARCH_ALIAS)
                            and target and target.storage == STORAGE_EXTERNAL):
                        fallback = target.name
                defaults[s.name].add(fallback)

        for section in obj.sections:
            if (not section.data or not section.flags & (SCN_CNT_CODE | SCN_CNT_INITIALIZED_DATA)
                    or section.flags & (SCN_LNK_INFO | SCN_LNK_REMOVE | SCN_MEM_DISCARDABLE)
                    or section.name.startswith(".debug")):
                continue
            refs = {obj.by_index[r.symbol].name for r in section.relocs
                    if r.type in (REL_DIR32, REL_REL32)
                    and obj.by_index[r.symbol].storage in (STORAGE_EXTERNAL, CLASS_WEAK_EXTERNAL)}
            if section.flags & SCN_LNK_COMDAT:
                # Only follow references common to every copy LINK can select.
                for name in definitions[section.number]:
                    edges[name] = edges[name] & refs if name in edges else refs
            else:
                live.update(definitions[section.number])
                live.update(refs)

    # A real definition wins over a weak default, including in the libraries.
    for name, targets in defaults.items():
        if name not in defined and name not in library_symbols and len(targets) == 1 and None not in targets:
            edges[name] = targets

    pending = list(live)
    while pending:
        for ref in edges.get(pending.pop(), ()):
            if ref not in live:
                live.add(ref)
                pending.append(ref)
    return ProjectReferences(defined, live)
