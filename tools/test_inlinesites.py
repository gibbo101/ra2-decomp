"""inlinesites strips helper bodies, decides each site, and classes regressions (a) or (b)."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

try:
    import inlinesites
    from inlinesites import Call, classify, decide, ops, strip_body
except ImportError:  # capstone or pefile missing
    inlinesites = None


@unittest.skipIf(inlinesites is None, "capstone and pefile are needed")
class ClassifyTests(unittest.TestCase):
    def test_identical_listings_are_the_same(self):
        code = ["mov eax, dword ptr [ecx + 8]", "ret"]
        self.assertEqual(classify(code, code).cls, "same")

    def test_register_choice_and_order_are_scheduling(self):
        exe = ["mov eax, dword ptr [ecx + 8]", "mov edx, dword ptr [ecx + 0xc]", "add eax, edx", "ret"]
        ours = ["mov esi, dword ptr [ecx + 0xc]", "mov edi, dword ptr [ecx + 8]", "add edi, esi",
                "mov eax, edi", "ret"]
        self.assertEqual(classify(exe, ours).cls, "b")

    def test_spill_frame_and_saved_registers_are_scheduling(self):
        exe = ["sub esp, 0x14", "push esi", "mov esi, dword ptr [ecx + 4]", "inc esi",
               "mov dword ptr [ecx + 4], esi", "pop esi", "add esp, 0x14", "ret"]
        ours = ["sub esp, 0x1c", "push ebx", "push esi", "mov eax, dword ptr [ecx + 4]",
                "mov dword ptr [esp + 0x10], eax", "inc dword ptr [esp + 0x10]",
                "mov edx, dword ptr [esp + 0x10]", "mov dword ptr [ecx + 4], edx", "pop esi", "pop ebx",
                "add esp, 0x1c", "ret"]
        self.assertEqual(classify(exe, ours).cls, "b")

    def test_x87_load_order_and_reversed_forms_are_scheduling(self):
        exe = ["fild dword ptr [esp + 8]", "fild dword ptr [esp + 4]", "fild dword ptr [esp]",
               "fmul st(0), st(0)", "fxch st(1)", "fmul st(0), st(0)", "faddp st(1)", "fsubr st(0), st(1)"]
        ours = ["fild dword ptr [esp + 4]", "fild dword ptr [esp + 8]", "fild dword ptr [esp]",
                "fmul st(0), st(0)", "fxch st(2)", "fmul st(0), st(0)", "fadd st(0), st(1)", "fsub st(0), st(1)"]
        self.assertEqual(classify(exe, ours).cls, "b")

    def test_lea_and_add_are_one_operation(self):
        exe = ["lea eax, [ecx + edx]", "lea esi, [edi + 4]"]
        ours = ["mov eax, ecx", "add eax, edx", "mov esi, edi", "add esi, 4"]
        self.assertEqual(classify(exe, ours).cls, "b")

    def test_zero_and_minus_one_idioms_are_constants(self):
        exe = ["push 0", "push -1", "call 0x00401000"]
        ours = ["xor eax, eax", "or ecx, 0xffffffff", "push eax", "push ecx", "call 0x00401000"]
        self.assertEqual(classify(exe, ours).cls, "b")

    def test_rematerialised_address_is_scheduling(self):
        exe = ["lea eax, [esi + 0x3ac]", "push eax", "call 0x00477B60", "mov edx, dword ptr [esi + 0x3bc]",
               "lea eax, [esi + 0x3ac]", "mov eax, dword ptr [eax + 0x14]"]
        ours = ["lea eax, [esi + 0x3ac]", "mov dword ptr [esp + 0x48], eax", "push eax", "call 0x00477B60",
                "mov eax, dword ptr [esp + 0x48]", "mov edx, dword ptr [eax + 0x10]",
                "mov eax, dword ptr [eax + 0x14]"]
        self.assertEqual(classify(exe, ours).cls, "b")

    def test_a_call_the_other_side_expands_is_a(self):
        exe = ["push eax", "call 0x0041C230 (??0?$TPoint3D@H@@QAE@HHH@Z)", "fild dword ptr [eax]"]
        ours = ["push eax", "fild dword ptr [eax]"]
        verdict = classify(exe, ours)
        self.assertEqual((verdict.cls, verdict.why), ("a", "call targets differ"))
        self.assertEqual(dict(verdict.exe_only), {"0x0041C230": 1})

    def test_unresolved_targets_pair_with_the_exe(self):
        exe = ["call 0x0041C230", "ret"]
        ours = ["call <unresolved:??0?$TPoint3D@H@@QAE@HHH@Z>", "ret"]
        self.assertEqual(classify(exe, ours, inlinesites.call_pairs(exe, ours)).cls, "b")
        self.assertEqual(classify(exe, ours).cls, "a")

    def test_a_tail_jump_is_not_a_call(self):
        self.assertEqual(classify(["call 0x00401000", "ret"], ["jmp 0x00401000"]).cls, "a")

    def test_different_displacement_or_immediate_is_a(self):
        base = ["mov eax, dword ptr [ecx + 8]", "cmp eax, 0x20", "jl <retail:0x00401000>"]
        moved = ["mov eax, dword ptr [ecx + 0xc]", "cmp eax, 0x20", "jl <retail:0x00401000>"]
        other = ["mov eax, dword ptr [ecx + 8]", "cmp eax, 0x2a", "jl <retail:0x00401000>"]
        self.assertEqual(classify(base, moved).why, "operations differ")
        self.assertEqual(classify(base, other).cls, "a")

    def test_an_extra_copy_through_memory_is_a(self):
        exe = ["mov eax, dword ptr [ecx]", "mov dword ptr [esp + 4], eax"]
        ours = ["lea edx, [esp + 0x10]", "mov eax, dword ptr [ecx]", "mov dword ptr [edx], eax",
                "mov eax, dword ptr [edx]", "mov dword ptr [esp + 4], eax"]
        self.assertEqual(classify(exe, ours).cls, "a")

    def test_masked_except_list_is_fs_zero(self):
        exe = ["mov eax, dword ptr fs:[0]", "mov dword ptr fs:[0], esp"]
        ours = ["mov eax, dword ptr fs:[<addr>]", "mov dword ptr fs:[<addr>], esp"]
        self.assertEqual(classify(exe, ours).cls, "b")

    def test_fold_sums_displacements(self):
        self.assertEqual(inlinesites.fold("esi + 0x3ac + 0x10"), "esi + 0x3bc")
        self.assertEqual(inlinesites.fold("ebp - 8"), "ebp - 0x8")
        self.assertEqual(inlinesites.fold("0"), "0x0")

    def test_ops_name_loads_stores_and_constants(self):
        items = ops(["mov dword ptr [ecx + 0x10], 5", "add eax, dword ptr [edx + 4]", "push dword ptr [esi]"])
        self.assertEqual(items, {"const 0x5": 1, "store 32 [R + 0x10]": 1, "load 32 [R + 0x4]": 1,
                                 "add v": 1, "load 32 [R]": 1, "push": 1})


@unittest.skipIf(inlinesites is None, "capstone and pefile are needed")
class StripTests(unittest.TestCase):
    def test_free_inline_becomes_a_declaration_with_its_lines_kept(self):
        text = '#include "inline.h"\ninline int Distance(Coord const & a, Coord const & b)\n{\n\treturn((a - b).Length());\n}\nint x;\n'
        out = strip_body(text, r"int Distance\(Coord const")
        self.assertIn('#include "inline.h"', out)
        self.assertIn("int Distance(Coord const & a, Coord const & b)\n;", out)
        self.assertNotIn("inline int", out)
        self.assertEqual(out.count("\n"), text.count("\n"))

    def test_member_with_initialisers_keeps_static_inside_a_class(self):
        text = "class P {\n\tP(int x) : X(x) {}\n\tstatic int Get(void) {return(1);}\n\tint X;\n};\n"
        out = strip_body(strip_body(text, r"P\(int x\)"), r"int Get\(")
        self.assertIn("\tP(int x) ;\n", out)
        self.assertIn("static int Get(void) ;", out)

    def test_file_local_helper_loses_static_on_every_declaration(self):
        text = ("static inline int Coord_Dist(Coord const & a, Coord const & b);\nint f(void);\n"
                "static inline int Coord_Dist(Coord const & a, Coord const & b)\n{\n\treturn(0);\n}\n")
        out = strip_body(text, r"int Coord_Dist\(")
        self.assertNotIn("static", out)
        self.assertNotIn("inline", out)
        self.assertNotIn("return", out)

    def test_member_defined_outside_its_class_goes(self):
        text = ("int g;\ntemplate<class T>\nbool TPoint2D<T>::operator == (TPoint2D<T> const & r) const\n"
                "{\n\treturn(X == r.X);\n}\nint h;\n")
        out = strip_body(text, r"bool TPoint2D<T>::operator == \(")
        self.assertNotIn("template", out)
        self.assertNotIn("operator", out)
        self.assertEqual(out.count("\n"), text.count("\n"))

    def test_a_pattern_with_no_definition_fails(self):
        with self.assertRaises(inlinesites.NoDefinition):
            strip_body("int Distance(int a);\n", r"int Distance\(")

    def test_short_names_decorated_members(self):
        self.assertEqual(inlinesites.short("??0?$TPoint3D@H@@QAE@HHH@Z"), "TPoint3D<int>::TPoint3D")
        self.assertEqual(inlinesites.short("??8?$TPoint2D@F@@QBE_NABV0@@Z"), "TPoint2D<short>::operator==")
        self.assertEqual(inlinesites.short("?Direction@DirType@@QAEXABVCoord@@0@Z"), "DirType::Direction")


def calls(*specs):
    """Call per (symbol, line) or (symbol, line, kind)."""
    return [Call(0x10 * n, s[2] if len(s) > 2 else "call", s[0], s[1]) for n, s in enumerate(specs)]


@unittest.skipIf(inlinesites is None, "capstone and pefile are needed")
class DecideTests(unittest.TestCase):
    def test_listing_gives_each_offset_its_line(self):
        listing = ("?f@@YIHXZ PROC NEAR\n; 5    : \tint a = Dist(g1, g2);\n\n"
                   "  00003\te8 00 00 00 00\t call\t ?Dist@@YIHABUP@@0@Z\n"
                   "; 6    : \treturn a;\n  00008\tc3\t ret\t 0\n?f@@YIHXZ ENDP\n")
        lines, texts = inlinesites.parse_listing(listing)
        self.assertEqual(lines, {"?f@@YIHXZ": {3: 5, 8: 6}})
        self.assertEqual(texts[5], "int a = Dist(g1, g2);")

    def test_surviving_calls_are_called_and_missing_ones_expanded(self):
        enum = calls(("A", 1), ("H", 2), ("B", 3), ("H", 4), ("H", 5, "jmp"))
        real = calls(("A", 1), ("C", 2), ("B", 3), ("H", 4), ("H", 5, "jmp"))
        out, strays = decide(enum, real, {"H"}, inline={"C"})
        self.assertEqual([str(d) for d in out], ["expanded +C", "called", "tail"])
        self.assertEqual(strays, [])

    def test_lines_pick_which_adjacent_site_survived(self):
        enum = calls(("H", 10), ("H", 11))
        real = calls(("H", 11))
        out, _ = decide(enum, real, {"H"})
        self.assertEqual([d.state for d in out], ["expanded", "called"])

    def test_leftover_calls_go_to_the_site_on_their_line_or_are_shared(self):
        enum = calls(("H", 10), ("H", 10), ("H", 12))
        real = calls(("C", 10), ("D", 12), ("E", 14))
        out, _ = decide(enum, real, {"H"})
        self.assertEqual([str(d) for d in out], ["expanded +?C", "expanded +?C", "expanded +D"])

    def test_a_helper_call_with_no_site_is_a_stray(self):
        out, strays = decide(calls(("A", 1)), calls(("A", 1), ("H", 2)), {"H"})
        self.assertEqual((out, [c.symbol for c in strays]), ([], ["H"]))


if __name__ == "__main__":
    unittest.main()
