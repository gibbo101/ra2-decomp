# SPDX-License-Identifier: MIT
"""Check manifest retention on small COFF objects without Wine or retail inputs."""

from pathlib import Path
import tempfile
import unittest

from coffgen import ObjectWriter, REL_REL32, SCN_CNT_INITIALIZED_DATA, SCN_LNK_REMOVE
from link_diag import manifest_includes
from manifest_roots import project_references


class ManifestRootTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)

    def write(self, name, writer):
        path = self.root / name
        path.write_bytes(writer.build())
        return path

    def test_data_reaches_calls_but_not_a_disconnected_cycle(self):
        data = ObjectWriter()
        data.set_anchor(["_entry"])
        code = ObjectWriter()
        for name, target in (("_entry", "_helper"), ("_helper", "_entry"), ("_a", "_b"), ("_b", "_a")):
            code.add_code_comdat([name], 4, relocs=[(0, target, REL_REL32)])
        objects = [self.write("data.obj", data), self.write("code.obj", code)]
        rows = [{"symbol": name} for name in ("_entry", "_helper", "_a", "_b", "_missing")]
        refs = project_references(objects, set())
        self.assertEqual(manifest_includes(objects, rows, references=refs), ['"/INCLUDE:_a"', '"/INCLUDE:_b"'])
        self.assertEqual(len(manifest_includes(objects, rows)), 4)

    def test_reference_must_survive_either_comdat_selection(self):
        one, two = ObjectWriter(), ObjectWriter()
        one.set_anchor(["_entry"])
        one.add_code_comdat(["_entry"], 8, relocs=[(0, "_both", REL_REL32), (4, "_one", REL_REL32)])
        two.add_code_comdat(["_entry"], 8, relocs=[(0, "_both", REL_REL32)])
        two.add_code_comdat(["_one"], 4)
        two.add_code_comdat(["_both"], 4)
        objects = [self.write("a.obj", one), self.write("b.obj", two)]
        for order in (objects, objects[::-1]):
            refs = project_references(order, set())
            self.assertEqual(refs.manifest_roots({"_entry", "_both", "_one"}), {"_one"})

    def test_weak_default_yields_to_project_and_library_definitions(self):
        obj = ObjectWriter()
        obj.set_anchor(["_weak"])
        obj.add_alias("_weak", "_default")
        obj.add_code_comdat(["_default"], 4)
        paths = [self.write("weak.obj", obj)]
        names = {"_default"}
        self.assertEqual(project_references(paths, set()).manifest_roots(names), set())
        self.assertEqual(project_references(paths, {"_weak"}).manifest_roots(names), names)
        strong = ObjectWriter()
        strong.add_code_comdat(["_weak"], 4)
        paths.append(self.write("strong.obj", strong))
        self.assertEqual(project_references(paths, set()).manifest_roots(names), names)

    def test_removed_section_cannot_retain_a_function(self):
        obj = ObjectWriter()
        obj.add_code_comdat(["_target"], 4)
        obj.sections.append((".ignored", SCN_LNK_REMOVE | SCN_CNT_INITIALIZED_DATA, bytes(4), [], False,
                             [(0, "_target", REL_REL32)]))
        refs = project_references([self.write("dead.obj", obj)], set())
        self.assertEqual(refs.manifest_roots({"_target"}), {"_target"})

    def test_direct_crt_keeps_one_remaining_root_per_archive_member(self):
        obj = ObjectWriter()
        obj.set_anchor(["_a", "_b", "_c", "_d", "_data"])
        refs = project_references([self.write("calls.obj", obj)], set())
        rows = [dict(library=lib, member_index=index, symbols=[[name, 0]])
                for lib, index, name in [("A.lib", 0, "_a"), ("A.LIB", 0, "_b"),
                                         ("B.lib", 0, "_c"), ("B.lib", 0, "_needed"),
                                         ("B.lib", 1, "_d")]]
        # A has two live functions. Follow response order even if the rows
        # are reversed. B's first member has a required root and its second
        # has just one function. Data-only roots are outside the code rows.
        roots = ["_b", "_a", "_data", "_c", "_needed", "_d"]
        self.assertEqual(refs.direct_crt(rows, roots), {"_a", "_c"})
        roots.remove("_needed")
        self.assertEqual(refs.direct_crt(rows, roots), {"_a"})

    def test_only_direct_program_thunks_can_lose_their_roots(self):
        obj = ObjectWriter()
        obj.set_anchor(["_call", "__imp__slot", "_late", "_runtime"])
        refs = project_references([self.write("imports.obj", obj)], set())
        sections = {"_call": ".text", "_slot": ".text", "_late": ".text$01", "_unused": ".text"}
        self.assertEqual(refs.direct_thunks(sections), {"_call"})
