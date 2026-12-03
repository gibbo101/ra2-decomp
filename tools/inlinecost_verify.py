"""Check inlinecost's budget replay against the compiler on random synthetic callers.

Usage: uv run tools/inlinecost_verify.py [--n 20] [--seed 1] [--jobs 8]

Generates N callers from a seeded family: each calls 1..25 helpers (explicit inline or plain)
whose bodies mix measured statements (calls, member calls, ->, ., ?:, casts, compares, &&, !,
if/else, locals, class locals and temporaries, by-value class results, nested inline calls),
with fillers in the caller and up to three nesting levels; some statements hold a tiny inline
site of their own. Compiles them with the game flags under build/inlinecost_verify/ (deleted
afterwards), reads which helper calls survive in each caller's listing, and compares every
visible site with inlinecost.decide(). --arguments selects call expressions with competing
argument, receiver and callee sites instead. Exits 1 on any mismatch.
"""
import argparse
import random
import re
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import check  # noqa: E402
from inlinecost import Site, call_sites, decide, own_size  # noqa: E402

ROOT = check.ROOT
OUT = ROOT / "build/inlinecost_verify"
DECLS = """extern unsigned g[];
extern int q[];
void ext0();
int ext1(int);
int ext2(int,int);
int ext3(int,int,int);
typedef unsigned char uchar;
struct S { int a; int b; S *n; void f(); int f1(int); virtual void v(); virtual int v1(int); int gi() const { return a; } };
extern S gs; extern S *gp; extern S gsa[];
struct E { E(int); E(const E&); ~E(); int a; };
struct C { int a; C(int v) : a(v) {} };
struct D { int a; int b; };
C mkc(int); D mkd(int); E mke(int); int mki(int);
inline unsigned I1(unsigned v) { return v ^ 1u; }
"""
# (statement, measured weight, holds a tiny inline site)
STATEMENTS = [
    ("x ^= {i};", 4, False), ("x ^= p[{i}];", 8, False), ("x ^= g[{i}];", 7, False),
    ("x ^= p[{i}] & 5u;", 10, False), ("ext1({i});", 6, False), ("ext2({i}, 1);", 8, False),
    ("ext3({i}, 1, 2);", 10, False), ("x ^= ext1({i});", 8, False), ("gp->f();", 8, False),
    ("gp->v();", 9, False), ("gp->v1({i});", 11, False), ("gs.f();", 11, False), ("x ^= gp->a;", 8, False),
    ("x ^= gs.a;", 7, False), ("x ^= gp->n->a;", 11, False), ("x ^= gsa[{i}].b;", 9, False),
    ("gp->a = {i};", 7, False), ("x ^= p[{i}] ? 3u : 5u;", 12, False), ("x ^= (uchar)p[{i}];", 10, False),
    ("x ^= uchar(p[{i}]);", 10, False), ("x ^= (int)p[{i}];", 9, False), ("x ^= (short)p[{i}];", 10, False),
    ("x ^= p[{i}] == 5u;", 11, False), ("x ^= p[{i}] && g[{i}];", 14, False), ("x ^= !p[{i}];", 10, False),
    ("if (p[{i}]) x ^= {i};", 15, False), ("if (p[{i}]) x ^= {i}; else x ^= 1;", 23, False),
    ("p[{i}] && ext1(0);", 12, False), ("{{ unsigned t = p[{i}]; x ^= t; }}", 15, False),
    ("{{ x ^= p[{i}]; }}", 10, False), ("{{ C c({i}); x ^= c.a; }}", 22, True),
    ("{{ E e({i}); x ^= e.a; }}", 35, False), ("x ^= C({i}).a;", 14, True), ("x ^= E({i}).a;", 28, False),
    ("x ^= mkc({i}).a;", 14, False), ("x ^= mkd({i}).a;", 15, False), ("x ^= mke({i}).a;", 28, False),
    ("x ^= I1(p[{i}]);", 12, True),
]
SITE = 12
SCAFFOLD = 17
TINY_OWN = 20


def body(rng: random.Random, target: int) -> tuple[list[tuple[str, bool]], int]:
    """Statements of at least `target` nodes: (line, holds a tiny site), and their weight."""
    lines, weight = [], 0
    while weight < target:
        text, w, tiny = rng.choice(STATEMENTS)
        lines.append(("  " + text.format(i=rng.randint(0, 999)), tiny))
        weight += w
    return lines, weight


class Generator:
    """Deterministic source and site trees for one seed."""

    def __init__(self, seed: int):
        self.rng = random.Random(seed)
        self.seed = seed
        self.count = 0

    def name(self, case: int) -> str:
        self.count += 1
        return f"F{self.seed}_{case}_{self.count}"

    def ordered(self, lines, kids) -> list[Site]:
        by_name = {k.name: k for k in kids}
        out = []
        for text, tiny in lines:
            if tiny:
                out.append(Site(self.name(-1) + "_tiny", TINY_OWN))
            m = re.match(r"\s*x = (F\w+)\(x, p\);", text)
            if m:
                out.append(by_name[m[1]])
        return out

    def helper(self, case: int, depth: int) -> tuple[str, Site]:
        rng = self.rng
        name = self.name(case)
        target = rng.choice([0, 8, 16, 24, 40, 60, 90, 130, 170, 250, 400]) + rng.randint(0, 20)
        lines, weight = body(rng, target)
        defs, kids = "", []
        if depth < 2 and rng.random() < 0.45:
            for _ in range(rng.randint(1, 4)):
                d, kid = self.helper(case, depth + 1)
                defs += d
                kids.append(kid)
        for kid in kids:
            lines.insert(rng.randint(0, len(lines)), (f"  x = {kid.name}(x, p);", False))
        inline = rng.random() < 0.85
        text = "\n".join(t for t, _ in lines)
        defs += f"{'inline ' if inline else ''}unsigned {name}(unsigned x, unsigned *p) {{\n{text}\n  return x;\n}}\n"
        return defs, Site(name, SCAFFOLD + weight + SITE * len(kids), inline, self.ordered(lines, kids))

    def case(self, case: int) -> tuple[str, str, int, list[Site]]:
        """(caller name, source, caller own size, top-level sites)."""
        rng = self.rng
        defs, sites = "", []
        for _ in range(rng.randint(1, 25)):
            d, site = self.helper(case, 0)
            defs += d
            sites.append(site)
        fill, weight = body(rng, rng.choice([0, 0, 50, 150, 300, 500]))
        lines = [(f"  x = {s.name}(x, p);", False) for s in sites]
        for f in fill:
            lines.insert(rng.randint(0, len(lines)), f)
        caller = f"K{self.seed}_{case}"
        text = "\n".join(t for t, _ in lines)
        src = defs + f"unsigned {caller}(unsigned x, unsigned *p) {{\n{text}\n  return x;\n}}\n"
        return caller, src, SCAFFOLD + weight + SITE * len(sites), self.ordered(lines, sites)


def generate(seed: int, n: int) -> list[tuple[str, str, int, list[Site]]]:
    gen = Generator(seed)
    return [gen.case(c) for c in range(n)]


def argument_cases(seed: int, n: int):
    """Budget competition inside a call, using independent helper sizes and argument positions."""
    rng = random.Random(seed)
    cases = []
    for i in range(n):
        prefix = f"Arg{i}"
        decls = []
        leaves = []
        for suffix in "ABC":
            name = prefix + suffix
            reps = rng.choice((20, 31, 40, 46, 62))
            body = "".join(f"x = (x * 33u) ^ p[{j}];\n" for j in range(reps))
            decls.append(f"inline unsigned {name}(unsigned x, unsigned *p) {{ {body} return x; }}")
            leaves.append((f"{name}(x,p)", [Site(name, SCAFFOLD + 13 * reps)]))
        rng.shuffle(leaves)
        (a, sa), (b, sb), (c, sc) = leaves
        # Each caller fits the 1000-node floor. Its argument sites compete at that level.
        style = i % 6
        convention = ("__cdecl", "__stdcall", "__fastcall")[(i // 6) % 3]
        pair = prefix + "Pair"
        decls.append(f"unsigned {convention} {pair}(unsigned,unsigned);")
        if style == 0:
            expr, sites = f"{pair}({a},{b})", call_sites(None, sa, sb)
        elif style == 1:
            expr = f"{pair}({pair}({a},{b}),{c})"
            sites = call_sites(None, call_sites(None, sa, sb), sc)
        elif style == 2:
            expr = f"{pair}({a},{pair}({b},{c}))"
            sites = call_sites(None, sa, call_sites(None, sb, sc))
        else:
            cls, recv, obj = prefix + "Box", prefix + "Recv", prefix + "Obj"
            repeats = rng.choice((31, 46, 62))
            mix = "".join(f"x = (x * 33u) ^ p[{j}];\n" for j in range(repeats))
            method = mix + "return x ^ y;"
            decls.append(f"struct {cls} {{ unsigned f(unsigned x,unsigned y,unsigned *p)"
                         f" {{ {method} }} }}; extern {cls} {obj}[2];")
            target = Site(cls + "::f", own_size(method, 3, member=True))
            if style == 3:
                expr, sites = f"{obj}[0].f({a},{b},p)", call_sites(target, sa, sb, [])
            else:
                # Use the receiver's result so both the computation and call remain observable.
                receiver_body = mix + f"return &{obj}[x & 1u];"
                decls.append(f"inline {cls} *{recv}(unsigned x,unsigned *p) {{ {receiver_body} }}")
                receiver = [Site(recv, own_size(receiver_body, 2))]
                arg, arg_sites = (a, sa) if style == 4 else ("x", [])
                expr = f"{recv}(x,p)->f({arg},x,p)"
                sites = call_sites(target, arg_sites, [], [], receiver=receiver)
        name = f"ArgCaller{i}"
        decls.append(f"unsigned {name}(unsigned x,unsigned *p) {{ return {expr}; }}")
        cases.append((name, "\n".join(decls) + "\n", SCAFFOLD + SITE * len(sites), sites))
    return cases


def surviving_calls(listing: str) -> dict[str, list[str]]:
    """Function name -> the names its calls and tail jumps target, from a /FAs listing."""
    out, current = {}, None
    for line in listing.splitlines():
        m = re.match(r"^(\S+)\s+PROC NEAR", line)
        if m:
            name = line.split(";")[-1].split(",")[0].strip() if ";" in line else m[1]
            current = out.setdefault(name, [])
        elif current is not None and re.match(r"^\S+\s+ENDP", line):
            current = None
        elif current is not None:
            m = re.match(r"^\s+(call|jmp)\s+(\S+)", line)
            if m and not m[2].startswith(("SHORT", "$")):
                current.append(line.split(";")[-1].strip() if ";" in line else m[2])
    return out


def visible(sites: list[Site], expanded: set):
    """Sites the caller's listing shows a decision for: every enclosing site expanded."""
    for s in sites:
        yield s
        if s.name in expanded:
            yield from visible(s.children, expanded)


def compare(caller_own: int, sites: list[Site], calls: list[str]) -> tuple[int, list[str]]:
    """(visible site decisions, names where decide() and the listing disagree); tiny sites are not observable."""
    def every(items):
        for s in items:
            yield s
            yield from every(s.children)
    called = set(calls)
    expanded = {s.name for s in every(sites)} - called
    predicted = decide(caller_own, sites)
    seen = [s for s in visible(sites, expanded) if not s.name.endswith("_tiny")]
    return len(seen), [s.name for s in seen if predicted.get(s.name, False) != (s.name in expanded)]


def compile_chunk(job: tuple[int, str]) -> dict[str, list[str]]:
    index, src = job
    stem = OUT / f"chunk{index}"
    cpp, asm, obj = (stem.with_suffix(s) for s in (".cpp", ".asm", ".obj"))
    cpp.write_text(DECLS + src)
    try:
        proc = subprocess.run([str(ROOT / "tools/wcl"), *check.FLAGS, "/FAs", "/Fa" + check.winpath(asm),
                               "/Fo" + check.winpath(obj), check.winpath(cpp)], capture_output=True, text=True,
                              cwd=ROOT)
        if not asm.exists():
            raise RuntimeError(f"chunk {index} did not compile:\n{(proc.stdout + proc.stderr)[-2000:]}")
        return surviving_calls(asm.read_text(encoding="latin-1"))
    finally:
        for f in (cpp, asm, obj):
            f.unlink(missing_ok=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--n", type=int, default=20)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--arguments", action="store_true", help="verify inline sites inside call expressions")
    a = ap.parse_args()
    cases = argument_cases(a.seed, a.n) if a.arguments else generate(a.seed, a.n)
    chunks = [cases[i:i + 4] for i in range(0, len(cases), 4)]
    OUT.mkdir(parents=True, exist_ok=True)
    try:
        with ProcessPoolExecutor(a.jobs) as pool:
            listings = list(pool.map(compile_chunk, [(i, "".join(c[1] for c in chunk))
                                                     for i, chunk in enumerate(chunks)]))
    finally:
        if OUT.is_dir() and not any(OUT.iterdir()):
            OUT.rmdir()
    decisions, bad_cases, mismatches = 0, 0, 0
    for chunk, listing in zip(chunks, listings):
        for caller, _, own, sites in chunk:
            seen, wrong = compare(own, sites, listing[caller])
            decisions += seen
            if wrong:
                bad_cases += 1
                mismatches += len(wrong)
                print(f"{caller} (own {own}): {len(wrong)} mismatched: {' '.join(wrong[:6])}")
    print(f"seed {a.seed}: {len(cases)} callers, {decisions} site decisions, {mismatches} mismatches "
          f"in {bad_cases} callers")
    return 1 if mismatches else 0


if __name__ == "__main__":
    sys.exit(main())
