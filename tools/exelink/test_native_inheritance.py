# SPDX-License-Identifier: MIT
from pathlib import Path
from types import SimpleNamespace
import struct
import unittest

from coffgen import ALIGN, ObjectWriter, REL_DIR32, SCN_CNT_INITIALIZED_DATA, SCN_LNK_COMDAT, SCN_MEM_READ
from native_inheritance import ANIM_BASE, HIERARCHIES, pinned_candidates, restore, type_symbol
from place_reconstructed import Object


ANIM = "??_R1A@?0A@A@AnimClass@@8"
BASE = "??_R1A@?0A@A@ObjectClass@@8"
ARRAY = "??_R2AnimClass@@8"
HIERARCHY = "??_R3AnimClass@@8"


def anim_object():
    writer = ObjectWriter()
    flags = ALIGN[8] | SCN_CNT_INITIALIZED_DATA | SCN_LNK_COMDAT | SCN_MEM_READ
    writer.sections.extend((
        (".rdata$r", flags, struct.pack("<IIIiII", 0, 1, 0, -1, 0, 0),
         [ANIM], True, [(0, type_symbol("AnimClass"), REL_DIR32)]),
        (".rdata$r", flags, struct.pack("<IIIiII", 0, 0, 0, -1, 0, 0),
         [BASE], True, [(0, type_symbol("ObjectClass"), REL_DIR32)]),
        (".rdata$r", flags, bytes(9), [ARRAY], True, [(0, ANIM, REL_DIR32), (4, BASE, REL_DIR32)]),
        (".rdata$r", flags, struct.pack("<4I", 0, 1, 2, 0),
         [HIERARCHY], True, [(12, ARRAY, REL_DIR32)]),
    ))
    obj = Object(writer.build())
    for name in (ANIM, BASE, ARRAY, HIERARCHY):
        struct.pack_into("<H", obj.records[obj.externals[name].index], 14, 0)
    return obj.build()


def retail_anim(stage_offset=0xAC):
    records = {
        HIERARCHIES["anim.obj"][1]: struct.pack("<4I", 0, 1, 3, 0x2000),
        0x2000: struct.pack("<3I", 0x3000, 0x3018, 0x3030),
        0x3000: struct.pack("<IIIiII", 0x4000, 2, 0, -1, 0, 0),
        0x3018: struct.pack("<IIIiII", 0x4100, 0, 0, -1, 0, 0),
        0x3030: struct.pack("<IIIiII", 0x4200, 0, stage_offset, -1, 0, 0),
        0x4008: b".?AVAnimClass@@\0",
        0x4108: b".?AVObjectClass@@\0",
        0x4208: b".?AVStageClass@@\0",
    }
    def read(address, size):
        for start, data in records.items():
            if start <= address < start + len(data):
                offset = address - start
                return data[offset:offset + size].ljust(size, b"\0")
        return bytes(size)
    return read


class NativeInheritanceTests(unittest.TestCase):
    def test_pinned_hierarchy_uses_compiled_relocations(self):
        class Names(dict):
            address = dict.get

        va = HIERARCHIES["anim.obj"][1]
        names = Names({HIERARCHY: va, ARRAY: 0x2000, ANIM: 0x3000, BASE: 0x3018,
                       ANIM_BASE[0]: 0x3030, type_symbol("AnimClass"): 0x4000,
                       type_symbol("ObjectClass"): 0x4100, type_symbol("StageClass"): 0x4200})
        regions = SimpleNamespace(locate=lambda va, size: "file", text_end=0x401000)
        def placed(read):
            return {p["va"]: p for p in pinned_candidates(Path("anim.obj"), anim_object(),
                                                           SimpleNamespace(fill=read), regions, names)}

        hierarchy = placed(retail_anim())[va]
        self.assertEqual(hierarchy["data"], struct.pack("<4I", 0, 1, 3, 0))
        self.assertEqual([(offset, kind) for offset, _, kind in hierarchy["relocs"]], [(12, REL_DIR32)])
        names[ARRAY] += 4
        self.assertNotIn(va, placed(retail_anim()))
        self.assertEqual(placed(retail_anim(stage_offset=0xB0)), {})

    def test_anim_restores_base_and_preserves_the_compiled_array_tail(self):
        result = Object(restore(anim_object(), "anim.obj", retail_anim()))
        root, stage, array = (result.externals[name] for name in (ANIM, ANIM_BASE[0], ARRAY))
        self.assertEqual((stage.section, stage.value, root.value), (root.section, 0, 24))
        block = result.coff.sections[root.section - 1]
        self.assertEqual(struct.unpack_from("<IIIiII", block.data), (0, 0, 0xAC, -1, 0, 0))
        self.assertEqual(struct.unpack_from("<I", block.data, root.value + 4), (2,))
        slots = result.coff.sections[array.section - 1]
        self.assertEqual(len(slots.data), 13)
        self.assertEqual([result.coff.by_index[rel.symbol].name for rel in slots.relocs],
                         [ANIM, BASE, ANIM_BASE[0]])

    def test_a_different_retail_displacement_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "compiled and retail RTTI disagree"):
            restore(anim_object(), "anim.obj", retail_anim(0xB0))


if __name__ == "__main__":
    unittest.main()
