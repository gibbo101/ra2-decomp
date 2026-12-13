"""inlinecost estimates measured statement weights from tokens and replays the per-caller inline budget."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import inlinecost
from inlinecost import Site, call_sites, decide

# Statement weights measured with the game flags, in a leaf `unsigned L(unsigned x, unsigned *p)`.
MEASURED = [
    ("x ^= 7;", 4), ("x ^= x;", 5), ("x ^= p[7];", 8), ("x ^= g[7];", 7), ("x ^= gi;", 5),
    ("x ^= *p;", 6), ("x ^= p[x];", 11), ("x ^= p[x + 7];", 13), ("x = (x * 33u) ^ p[7];", 13),
    ("x ^= p[7] & 5u;", 10), ("x ^= p[7] & g[7];", 13), ("x += 7;", 4), ("x++;", 4), ("++x;", 4),
    ("x = -x;", 6), ("x = ~x;", 6), ("x ^= sizeof(S);", 4),
    ("ext0();", 4), ("ext1(7);", 6), ("ext2(7, 1);", 8), ("ext3(7, 1, 2);", 10), ("x ^= ext1(7);", 8),
    ("x ^= I1(p[7]);", 12), ("exts(\"abc\");", 8),
    ("gp->f();", 8), ("gp->f1(7);", 10), ("gs.f();", 11), ("gs.f1(7);", 13), ("x ^= gp->gi();", 10),
    ("x ^= gs.gi();", 13),
    ("x ^= gp->a;", 8), ("x ^= gs.a;", 7), ("x ^= gp->n->a;", 11), ("x ^= gp->n->n->a;", 14),
    ("x ^= gsa[7].b;", 9), ("gp->a = 7;", 7), ("gs.a = 7;", 6), ("gp->a += 7;", 7), ("gp = gp->n;", 8),
    ("x ^= gp->a + gp->b;", 14),
    ("x ^= p[7] ? 3u : 5u;", 12), ("x ^= x ? p[7] : 5u;", 13),
    ("x ^= (uchar)p[7];", 10), ("x ^= uchar(p[7]);", 10), ("x ^= (unsigned)q[7];", 8), ("x ^= (int)p[7];", 9),
    ("x ^= (short)p[7];", 10),
    ("x ^= p[7] == 5u;", 11), ("x ^= p[7] < x;", 12), ("x ^= p[7] && g[7];", 14), ("x ^= !p[7];", 10),
    ("if (p[7]) x ^= 7;", 15), ("if (p[7]) x ^= 7; else x ^= 1;", 23), ("if (p[7]) ext0();", 15),
    ("p[7] && ext1(0);", 12), ("if (p[7]) return 7;", 14), ("if (p[7]) { x ^= 7; }", 17),
    ("if (p[7]) x ^= 1; else if (g[7]) x ^= 2;", 33), ("if (gp != 0) x ^= 7;", 14), ("if (gp) x ^= 7;", 12),
    ("if (p[7] && g[7]) x ^= 7;", 20), ("if (p[7] == 5u) x ^= 7;", 17), ("if (x == p[7]) x ^= 7;", 18),
    ("while (p[7]) x ^= 7;", 15), ("do x ^= 7; while (p[7]);", 15),
    ("while (p[7]) { if (x) break; x ^= 7; }", 26), ("{ for (int k = 0; k < 5; k++) x ^= p[k]; }", 36),
    ("switch (p[7]) { case 1: x ^= 1; break; }", 23),
    ("switch (p[7]) { case 1: x ^= 1; break; case 2: x ^= 2; break; }", 31),
    ("{ x ^= p[7]; }", 10), ("{ unsigned t = p[7]; x ^= t; }", 15), ("{ unsigned t; t = p[7]; x ^= t; }", 15),
    ("{ D d; d.a = 7; x ^= d.a; }", 15), ("{ C c(7); x ^= c.a; }", 22), ("{ E e(7); x ^= e.a; }", 35),
    ("x ^= C(7).a;", 14), ("x ^= E(7).a;", 28),
    ("gd = new D;", 13), ("delete gd;", 13), ("gdbl[0] = gdbl[7] * gdbl[1];", 14), ("x ^= (unsigned)gdbl[7];", 8),
    ("gflt[0] = gflt[7] * 2.0f;", 11),
]
NAMES = dict(types={"S", "D"}, ctors={"C"}, dtors={"E"}, arrays={"g", "q", "gsa", "gdbl", "gflt"})


class WeightTests(unittest.TestCase):
    def test_measured_statements(self):
        for stmt, weight in MEASURED:
            with self.subTest(stmt=stmt):
                self.assertEqual(inlinecost.body_cost(stmt, **NAMES), weight)

    def test_statements_add(self):
        body = "x ^= p[1]; if (p[2]) x ^= 2; gp->f();"
        self.assertEqual(inlinecost.body_cost(body, **NAMES), 8 + 15 + 8)

    def test_opents_leaf_costs_13n_plus_17(self):
        for n in (1, 5, 75):
            body = " ".join(f"x = (x * 33u) ^ p[{i}];" for i in range(n)) + " return x;"
            self.assertEqual(inlinecost.own_size(body, params_used=2), 13 * n + 17)

    def test_scaffold(self):
        self.assertEqual(inlinecost.own_size("", params_used=0, void=True), 12)
        self.assertEqual(inlinecost.own_size("return x;", params_used=2, member=True), 22)

    def test_class_return_and_reference_field(self):
        names = dict(types={"V"}, refs={"v"}, class_vars={"v"}, returns_class=True)
        self.assertEqual(inlinecost.body_cost("if (p[7]) return v;", **names), 22)
        self.assertEqual(inlinecost.body_cost("x ^= (unsigned)v.X;", **names), 9)

    def test_find_body_and_parameters(self):
        text = "int f(int a, int *b, int c) { return a + b[0]; }"
        params, body = inlinecost.find_body(text, "f")
        self.assertEqual(body.strip(), "return a + b[0];")
        self.assertEqual(inlinecost.used_parameters(params, body), 2)


class BudgetTests(unittest.TestCase):
    def test_pool_is_twice_own_size_with_a_floor(self):
        self.assertEqual(inlinecost.pool(300), 1000)
        self.assertEqual(inlinecost.pool(700), 1400)

    def test_argument_expressions_spend_the_callers_budget(self):
        left, right, receiver, method = (Site(name, 400) for name in ("left", "right", "recv", "method"))
        sites = call_sites(method, [left], [right], receiver=[receiver])
        self.assertEqual(decide(20, sites), {"right": True, "left": True, "recv": False, "method": False})

    def test_nested_argument_stays_in_its_expression(self):
        a, b, c = (Site(name, 600) for name in "abc")
        sites = call_sites(None, [a], call_sites(None, [b], [c]))
        self.assertEqual(decide(20, sites), {"c": True, "b": False, "a": False})

    def test_equal_sites_expand_in_source_order(self):
        out = decide(17 + 12 * 30, [Site(f"s{i}", 100) for i in range(30)])
        self.assertEqual([out[f"s{i}"] for i in range(30)], [True] * 10 + [False] * 20)

    def test_tiny_sites_are_free(self):
        sites = [Site(f"t{i}", 40) for i in range(90)] + [Site("big", 980)]
        out = decide(17, sites)
        self.assertEqual(out, {site.name: True for site in sites})

    def test_plain_cap(self):
        out = decide(17, [Site("plain", 175, inline=False), Site("plain2", 174, inline=False)])
        self.assertEqual(out, {"plain": False, "plain2": True})

    def test_nested_budget_divides_by_sites_left(self):
        def run(later):
            leaf = Site("L", 17 + 12 * 8, children=[Site(f"H{i}", 177) for i in range(8)])
            sites = [leaf] + [Site(f"T{i}", 21) for i in range(later)]
            out = decide(17 + 12 * (1 + later), sites)
            return sum(out[f"H{i}"] for i in range(8))
        self.assertEqual([run(t) for t in (0, 1, 3, 7)], [5, 2, 1, 0])

    def test_over_cap_plain_sites_do_not_divide(self):
        leaf = Site("L", 257, children=[Site(f"H{i}", 41) for i in range(20)])
        out = decide(17 + 24, [leaf, Site("P", 300, inline=False)])
        self.assertEqual(sum(out[f"H{i}"] for i in range(20)), 18)

    def test_trackball_natural_normalize(self):
        def sites(spend):
            v3 = lambda n: Site(n, 47)
            normalize = Site("Normalize", 72, children=[Site("Length", 60),
                                                        Site("operator/", 67, children=[v3("v3c")])])
            atq = Site("Axis_To_Quat", 129, inline=False, children=[Site("Quaternion", 56, inline=False),
                                                                   normalize, Site("Scale", 82, inline=False)])
            out = [Site(f"v{i}", 22) for i in range(4)] + [
                Site("Quaternion0", 56, inline=False), Site("pts1", 106, inline=False),
                Site("pts2", 106, inline=False), Site("Cross", 106, children=[v3("v3a")]),
                Site("minus", 67, children=[v3("v3b")]), Site("Vector3_Length", 64)]
            return out + ([Site("spend", spend)] if spend else []) + [atq]
        base = decide(281, sites(0))
        self.assertEqual((base["Length"], base["operator/"], base["Scale"]), (True, False, True))
        self.assertEqual((decide(281, sites(42))["Length"], decide(281, sites(42))["Scale"]), (False, True))
        self.assertFalse(decide(281, sites(66))["Scale"])


if __name__ == "__main__":
    unittest.main()
