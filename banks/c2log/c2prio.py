"""VC6 C2's register-allocation ranking for one function, from an instrumented C2.DLL.

usage: uv run build/c2log/c2prio.py FILE.cpp TARGET [--worktree DIR] [options]

TARGET is an annotated address (0x0056D100), a decorated name, or a substring of one.
FILE is compiled with tools/check.py's flags, include paths and defines, by the checkout's
own tools/check.py, under that checkout's Wine prefix, but with CL.EXE from build/c2log/BIN.
The checkout is --worktree, else the one holding the current directory, else the main one.

options:
  --worktree DIR  checkout whose tools, headers and Wine prefix to use
  --nozd          compile without /Zd (no source lines; code is identical either way)
  --blocks        also print each block's references and every node's priority terms
  --passes        also print the blocks of the priority passes re-run after splits
  --asm           also print our disassembly of the function
  --diff          also print check.py's diff against the original
  --fast          skip the plain compile (no check.py score, no identical-code check)
  --raw FILE      also save the function's raw log lines to FILE
"""
import argparse
import contextlib
import io
import os
import re
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field
from pathlib import Path

HERE = Path(__file__).resolve().parent
MAIN = HERE.parent.parent
REG = {1: "EAX", 2: "ECX", 3: "EDX", 4: "EBX", 5: "ESP", 6: "EBP", 7: "ESI", 8: "EDI", 0: "-", -1: "-"}
SCORE_ORDER = (1, 2, 3, 7, 8, 4, 6)   # the class table's try order: EAX ECX EDX ESI EDI EBX EBP


def checkout(arg: str | None) -> Path:
    if arg:
        root = Path(arg).resolve()
    else:
        root = next((p for p in (Path.cwd(), *Path.cwd().parents) if (p / "tools/check.py").is_file()), MAIN)
    if not (root / "tools/check.py").is_file():
        sys.exit(f"{root}: not a checkout (no tools/check.py)")
    return root


# ---------------------------------------------------------------------------- the log

@dataclass
class Node:
    id: int
    pri: int
    refs: int
    benefit: int
    tie: int
    flags: int
    avail: int
    sym: int


@dataclass
class Block:
    index: int
    addr: str
    depth: int
    n: int
    w: int
    ended: list          # (id, cost, precoloured)
    live: list           # (id, referenced, cost)
    refs: list           # (tag, id, op, cost, line)


@dataclass
class ClassRun:
    cls: int
    passes: list = field(default_factory=list)     # list of [Block]
    inserted: list = field(default_factory=list)   # Node, in insertion order
    events: list = field(default_factory=list)     # ("pop", Node) / ("choose", Node, reg, scores) / ("split",)
    final: list = field(default_factory=list)      # (Node, reg, defline)
    ended: bool = False


@dataclass
class FuncRun:
    name: str
    classes: list = field(default_factory=list)
    desc: dict = field(default_factory=dict)       # id -> ("const", v) / ("var", kind, name) / ("kind", k)
    lines: list = field(default_factory=list)


def signed(x: int) -> int:
    return x - (1 << 32) if x >= 1 << 31 else x


def node_of(f: list[str]) -> Node:
    return Node(int(f[0]), int(f[1]), int(f[2]), int(f[3]), int(f[4]), int(f[5], 16), int(f[6], 16), int(f[7], 16))


def parse(path: Path) -> list[FuncRun]:
    runs: list[FuncRun] = []
    fn = cr = None
    blocks, refs = [], []
    for raw in path.read_text(encoding="latin-1").splitlines():
        line = raw.rstrip("\r")
        if not line:
            continue
        tag, _, rest = line.partition(" ")
        f = rest.split()
        if tag == "FN":
            fn = FuncRun(rest)
            runs.append(fn)
            cr = None
            continue
        if fn is None:
            continue
        fn.lines.append(line)
        if tag == "PASS":
            cls = int(f[0])
            if cr is None or cr.ended or cr.cls != cls:
                cr = ClassRun(cls)
                fn.classes.append(cr)
            blocks, refs = [], []
            cr.passes.append(blocks)
        elif tag == "R":
            refs.append((f[0], int(f[1]), int(f[2], 16), signed(int(f[3])), int(f[4])))
        elif tag == "B":
            ended, live = [], []
            for item in f[4:]:
                a, b, c = item[1:].split(":")
                (ended if item[0] == "e" else live).append((int(a), int(b), int(c)))
            blocks.append(Block(len(blocks), f[0], int(f[1]), int(f[2]), int(f[3]), ended, live, refs))
            refs = []
        elif tag == "N":
            cr.inserted.append(node_of(f))
        elif tag == "P":
            cr.events.append(("pop", node_of(f)))
        elif tag == "C":
            cr.events.append(("choose", node_of(f), int(f[8]), [int(x) for x in f[9:17]]))
        elif tag == "SPLIT":
            cr.events.append(("split",))
        elif tag == "END":
            if cr is not None:
                cr.ended = True
        elif tag == "F":
            cr.final.append((node_of(f), int(f[8]), int(f[9])))
        elif tag == "VC":
            fn.desc[int(f[0])] = ("const", signed(int(f[1])))
        elif tag == "VN":
            fn.desc[int(f[0])] = ("var", int(f[1], 16), rest.split(" ", 2)[2])
        elif tag == "VK":
            fn.desc.setdefault(int(f[0]), ("kind", signed(int(f[1], 16))))
    return runs


def terms(blocks: list[Block]) -> dict[int, list[tuple[int, int]]]:
    """Each node's priority terms, (block index, amount), as the priority pass adds them."""
    out: dict[int, list] = {}
    for b in blocks:
        nw = b.n * b.w
        for i, cost, pre in b.ended:
            if not pre:
                out.setdefault(i, []).append((b.index, nw * cost))
        for i, referenced, cost in b.live:
            out.setdefault(i, []).append((b.index, nw * cost if referenced else -nw))
    return out


# ---------------------------------------------------------------------------- source lines

def function_line(text: list[str], name: str, address: int | None) -> int | None:
    """1-based line of the function's declarator, the base of /Zd's line deltas."""
    if address is not None:
        marker = re.compile(rf"^\s*//\s*(FUNCTION|TEMPLATE|SYNTHETIC|LIBRARY):\s*GAMEMD\s+0x0*{address:X}\b", re.I)
        for i, line in enumerate(text):
            if marker.match(line):
                j = i + 1
                while j < len(text) and text[j].lstrip().startswith("//"):
                    j += 1
                return j + 1
    m = re.match(r"\?\?[01]([^@]+)@|\?([^@?]+)@|[_@]?([A-Za-z_]\w*)", name)
    if not m:
        return None
    simple = next(g for g in m.groups() if g)
    pat = re.compile(rf"(^|[\s:*&~]){re.escape(simple)}\s*\(")
    for i, line in enumerate(text):
        if pat.search(line) and not line.rstrip().endswith(";") and not line.lstrip().startswith(("//", "#")):
            tail = " ".join(text[i:i + 12])
            brace, semi = tail.find("{"), tail.find(";")
            if brace >= 0 and (semi < 0 or brace < semi):
                return i + 1
    return None


class Source:
    def __init__(self, path: Path, name: str, address: int | None, zd: bool):
        self.text = path.read_text(encoding="latin-1").splitlines()
        self.base = function_line(self.text, name, address) if zd else None

    def at(self, delta: int) -> str:
        if self.base is None:
            return f"+{delta}"
        n = self.base + delta
        if 1 <= n <= len(self.text):
            return f"{n} {' '.join(self.text[n - 1].split())[:40]}"
        return f"{n}"

    def line(self, delta: int) -> str:
        return f"+{delta}" if self.base is None else str(self.base + delta)


def describe(fn: FuncRun, refs: dict[int, list], src: Source, i: int) -> str:
    """A constant's value, a local's or parameter's name, else the line of its first def."""
    d = fn.desc.get(i)
    if d and d[0] == "var":
        name = d[2][1:] if d[2].startswith("_") else d[2]
        return name + (" (param)" if d[1] == 5 else "")
    where = refs.get(i, [])
    defs = [r for r in where if r[0] in "DL"]
    first = (defs or where or [None])[0]
    if d and d[0] == "const":
        value = f"const {d[1]}" + (f" (0x{d[1] & 0xffffffff:X})" if abs(d[1]) > 9 else "")
        return value + (f" @{src.at(first[4])}" if defs and src.base is not None else "")
    kind = f"k{d[1]:x}" if d and d[1] >= 0 else "nosym"
    if first is None:
        return f"temp {kind}"
    return f"temp {kind} @{src.at(first[4])}"


# ---------------------------------------------------------------------------- printing

def table(rows: list[list], heads: list[str], right: set[int] = frozenset()) -> list[str]:
    cols = [heads] + [[str(c) for c in r] for r in rows]
    width = [max(len(r[k]) for r in cols) for k in range(len(heads))]
    out = []
    for r in cols:
        out.append("  ".join(c.rjust(width[k]) if k in right else c.ljust(width[k]) for k, c in enumerate(r)).rstrip())
    return out


def regs_of(bits: int) -> str:
    return ",".join(REG[r] for r in SCORE_ORDER if bits >> r & 1) or "-"


def report(fn: FuncRun, src: Source, opts) -> None:
    for cr in fn.classes:
        if not cr.passes:
            continue
        print(f"\n-- register class {cr.cls}")
        allrefs: dict[int, list] = {}
        for b in cr.passes[0]:
            for r in b.refs:
                allrefs.setdefault(r[1], []).append(r)
        for blocks in cr.passes[1:]:
            for b in blocks:
                for r in b.refs:
                    allrefs.setdefault(r[1], []).append(r)
        desc = {i: describe(fn, allrefs, src, i) for i in
                {*allrefs, *(n.id for n in cr.inserted), *(e[1].id for e in cr.events if len(e) > 1),
                 *(f[0].id for f in cr.final)}}

        for k, blocks in enumerate(cr.passes if opts.passes else cr.passes[:1]):
            title = "first priority pass" if k == 0 else f"priority pass {k + 1} (after split {k})"
            print(f"\nBlocks, {title}: n = nodes referenced in the block, w = 1 << depth")
            rows = []
            for b in blocks:
                lines = sorted({r[4] for r in b.refs})
                span = (src.line(lines[0]) + ("" if len(lines) == 1 else "-" + src.line(lines[-1]))) if lines else ""
                referenced = sorted({i for i, c, p in b.ended} | {i for i, r, c in b.live if r})
                carried = sorted(i for i, r, c in b.live if not r)
                rows.append([b.index, b.addr, b.depth, b.w, b.n, b.n * b.w, span,
                             " ".join(map(str, referenced)), " ".join(map(str, carried))])
            print("\n".join(table(rows, ["#", "block", "depth", "w", "n", "n*w", "lines", "referenced", "carried"],
                                  {0, 2, 3, 4, 5})))
            if opts.blocks:
                print("\nReferences by block (tag id op cost line; U use, D def, L entry load, X exit store):")
                for b in blocks:
                    print(f"  #{b.index}: " + "  ".join(f"{t}{i}/{op:x}/{c}@{src.line(ln)}" for t, i, op, c, ln in b.refs))
                print("\nPriority terms by node (block:amount; a negative term is a block the value is carried through):")
                for i, ts in sorted(terms(blocks).items()):
                    print(f"  {i:>4} = {sum(a for _, a in ts):>5}: " + " ".join(f"#{bi}:{a:+d}" for bi, a in ts))

        computed = {i: sum(a for _, a in ts) for i, ts in terms(cr.passes[0]).items()}
        print("\nRanked values (colouring order before any split: priority, then larger tie key):")
        ranked = sorted(cr.inserted, key=lambda n: (-n.pri, -n.tie))
        rows = []
        for n in ranked:
            note = "" if computed.get(n.id, 0) == n.pri else f"terms sum {computed.get(n.id, 0)}"
            rows.append([n.id, desc.get(n.id, ""), n.refs, n.pri, n.benefit, n.tie, regs_of(n.avail), note])
        print("\n".join(table(rows, ["id", "value", "refs", "priority", "benefit", "tie", "allowed", ""], {0, 2, 3, 4, 5})))

        seen = {n.id for n in cr.inserted}
        popped = [e[1] for e in cr.events if e[0] == "pop"]
        later = {n.id for n in popped} - seen
        others = sorted(({*allrefs} | {f[0].id for f in cr.final}) - seen - later)
        if others:
            print("\nNever ranked (the pre-filter drops fewer than 2 references with no benefit; a node of "
                  "exactly 2 goes to copy elimination):")
            final = {f[0].id: f[0] for f in cr.final}
            rows = []
            for i in others:
                n = final.get(i)
                if n is None:
                    rows.append([i, desc.get(i, ""), "", "", computed.get(i, ""), "no longer a node at the end"])
                    continue
                why = "pre-filtered" if n.refs < 2 and n.benefit <= 0 else "copy elimination" if n.refs == 2 else ""
                rows.append([i, desc.get(i, ""), n.refs, n.benefit, n.pri, why])
            print("\n".join(table(rows, ["id", "value", "refs", "benefit", "priority", ""], {0, 2, 3, 4})))

        print("\nColouring order (pops; scores: lowest wins, ties go to the earlier register; * = allowed):")
        rows, splits, k = [], [], 0
        events = cr.events
        for j, e in enumerate(events):
            if e[0] == "split":
                splits.append(len(rows))
                continue
            if e[0] != "pop":
                continue
            n = e[1]
            k += 1
            nxt = events[j + 1] if j + 1 < len(events) else None
            if nxt and nxt[0] == "choose" and nxt[1].id == n.id:
                c = nxt[1]
                reg = REG.get(nxt[2], str(nxt[2]))
                scores = " ".join(f"{REG[r]}{'*' if c.avail >> r & 1 else ''}={nxt[3][r - 1]}" for r in SCORE_ORDER)
            else:
                reg = "spill/split" if n.benefit < 1 else "none"
                scores = ""
            mark = "" if n.id in seen else " new"
            rows.append([k, f"{n.id}{mark}", desc.get(n.id, ""), n.pri, n.benefit, n.tie, reg, scores])
        lines = table(rows, ["#", "id", "value", "priority", "benefit", "tie", "register", "scores"], {0, 3, 4, 5})
        for at in reversed(splits):
            lines.insert(at + 1, "  -- split: the priority pass re-runs and the new pieces are merged in")
        print("\n".join(lines))

        if cr.final:
            print("\nRegisters at the end of colouring:")
            rows = [[n.id, desc.get(n.id, ""), REG.get(reg, str(reg)), n.pri] for n, reg, _ in
                    sorted(cr.final, key=lambda t: t[0].id) if reg > 0]
            print("\n".join(table(rows, ["id", "value", "register", "last priority"], {0, 3})))


# ---------------------------------------------------------------------------- compiling

def main() -> None:
    ap = argparse.ArgumentParser(usage=__doc__.split("\n\n")[1].strip())
    ap.add_argument("file")
    ap.add_argument("target")
    ap.add_argument("--worktree")
    ap.add_argument("--nozd", action="store_true")
    ap.add_argument("--blocks", action="store_true")
    ap.add_argument("--passes", action="store_true")
    ap.add_argument("--asm", action="store_true")
    ap.add_argument("--diff", action="store_true")
    ap.add_argument("--fast", action="store_true")
    ap.add_argument("--raw")
    opts = ap.parse_args()

    src = Path(opts.file).resolve()
    root = checkout(opts.worktree)
    sys.path.insert(0, str(root / "tools"))
    os.chdir(root)
    import check  # the checkout's own: its ROOT, flags and headers

    address = int(opts.target, 16) if re.fullmatch(r"0x[0-9A-Fa-f]+", opts.target) else None
    qualified = None
    if address is not None:
        qualified = dict(check.annotations(src)).get(address)
        if qualified is None:
            sys.exit(f"{src}: no annotation for 0x{address:08X}")
        prefixes = check.mangled(qualified)
        only = prefixes[0] if len(prefixes) == 1 else ""
    else:
        only = opts.target

    with tempfile.TemporaryDirectory(prefix="c2prio-") as tmp:
        tmp = Path(tmp)
        log = tmp / "c2.log"
        env = dict(os.environ, C2LOG_ROOT=str(root), C2LOG_FILE=check.winpath(log), C2LOG_ONLY=only)

        def instrumented(headers, *args):
            extra = [f"/I{check.winpath(headers / 'vqalib')}"] if (headers / "vqalib").is_dir() else []
            cmd = [str(HERE / "wcl"), *check.FLAGS, f"/I{check.winpath(headers)}", *extra, *args]
            return subprocess.run(cmd, capture_output=True, text=True, cwd=check.ROOT, env=env)

        plain_compiler = check.run_compiler
        check.run_compiler = instrumented
        try:
            obj, out = check.compile_source(src, out=tmp / "c2log.obj", extra=() if opts.nozd else ("/Zd",))
        finally:
            check.run_compiler = plain_compiler
        if obj is None:
            sys.exit(out)
        runs = parse(log) if log.exists() else []

        symbol = None
        plain = None
        if not opts.fast:
            plain, out = check.compile_source(src, out=tmp / "plain.obj")
            if plain is None:
                sys.exit(out)
        if address is not None:
            if plain is None:
                sys.exit("an address needs the plain compile: drop --fast or give the decorated name")
            orig = check.Original()
            buf = io.StringIO()
            with contextlib.redirect_stdout(buf):
                check.report(src, plain.read_bytes(), orig, check.known_names(), [(address, qualified)], score=True)
            result = buf.getvalue().splitlines()
            m = re.match(rf"0x{address:08X} .*\) (\S+)$", result[0]) if result else None
            if not m:
                sys.exit("\n".join(result))
            symbol = m.group(1)
            picked = [r for r in runs if r.name == symbol]
        else:
            result = []
            exact = [r for r in runs if r.name == opts.target]
            picked = exact or [r for r in runs if opts.target in r.name]
            names = sorted({r.name for r in picked})
            if len(names) > 1:
                sys.exit("several functions match; give one of:\n  " + "\n  ".join(names))
            symbol = names[0] if names else None
        if not picked:
            have = sorted({r.name for r in runs})
            sys.exit(f"no allocator log for {symbol or opts.target}; logged: {', '.join(have) or 'nothing'}")

        from coff import CoffObject
        ours = CoffObject(obj.read_bytes())
        pick = next((f for f in ours.functions() if f[0].name == symbol), None)
        code = check.function_bytes(pick)[0] if pick else b""
        if plain is not None and pick:
            pp = next((f for f in CoffObject(plain.read_bytes()).functions() if f[0].name == symbol), None)
            same = pp is not None and check.function_bytes(pp)[0] == code
        else:
            same = None

    print(f"== {symbol}  ({src.name}{', line ' + str(Source(src, symbol, address, True).base) if not opts.nozd else ''})")
    if result:
        print("check.py: " + result[0].split(") ")[0] + ")")
        print("check.py: " + next((l for l in result if l.startswith("normalised")), ""))
    if same is False:
        print("WARNING: the instrumented compile's code differs from the plain compile's; the log may not apply")
    elif same:
        print("instrumented code is identical to the plain compile's")
    srcinfo = Source(src, symbol, address, not opts.nozd)
    for k, fn in enumerate(picked):
        if len(picked) > 1:
            print(f"\n==== allocator run {k + 1} of {len(picked)}")
        report(fn, srcinfo, opts)
    if opts.raw:
        Path(opts.raw).write_text("\n".join(l for fn in picked for l in [f"FN {fn.name}", *fn.lines]) + "\n")
    if opts.asm and code:
        print("\nOur code:")
        for ins in check.disasm(code, 0):
            print("  " + ins)
    if opts.diff and len(result) > 2:
        print("\ncheck.py diff:")
        print("\n".join(result[2:]))


if __name__ == "__main__":
    main()
