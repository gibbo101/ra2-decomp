"""Report each call site of chosen inline helpers as expanded, called or tail-jumped, in two
builds and in the exe, and class every function whose match status differs between the builds.

Usage: uv run tools/inlinesites.py MODULE... --helper FILE:REGEX [--helper FILE:REGEX ...]
           [--patch DIFF | --candidate DIR] [--baseline DIR] [--function ADDR ...] [--all]
           [--keep]

MODULE is a source under src/ (`--grep REGEX` adds every src/*.cpp whose text matches). A
helper is named by the file that defines it (include/inline.h, point.h, src/bullet.cpp) and a
regex matching its declarator (`int Distance\\(Coord const`); its definition is the match
followed by a body, and declarations matching it are rewritten with it.

Builds. The baseline is the tree as it is (or DIR over it); the candidate is the tree with a
unified diff applied (patch -p1, on copies) or with DIR's include/ and src/ files over it.
Each is compiled twice more per helper as a site enumeration: the helper's body removed and
`inline`/file-level `static` dropped, so every site of it is a visible call. All copies live
in build/inlinesites/ and go when the run ends.

Sites. A site is one call of the helper in the enumeration build, keyed by the source line
the listing (/FAcs) puts it under. The real build's direct calls and tail jumps are lined up
with the enumeration's, matching helper calls by line first: a site whose call survives is
`called` (or `tail`), one with no call left is `expanded`, and the real build's extra calls
in the same unmatched stretch are what the expansion still calls out of line (`+`). The
enumeration build only supplies sites: removing the body changes the caller's own inline
budget, so its other calls are anchors, never decisions. A helper site the enumeration hides
inside an out-of-line wrapper is not counted. The exe's decisions are those of a build that
matches the function exactly; otherwise its calls are lined up with the enumeration's by
address alone (marked `~`).

Classes, for a function that matches in one build and not the other (exe against the losing
build), on instructions reduced to operations (`ops()`): (a) the multiset of direct call and
jump targets differs, or the operations differ (loads, stores, displacements, immediates,
calls, pushes) once registers, stack slots, frame size and order are ignored; (b) neither:
scheduling and allocation only. Each class lists the items that differ.
"""
import argparse
import bisect
import difflib
import os
import re
import shutil
import subprocess
import sys
from collections import Counter
from dataclasses import dataclass, field, replace
from functools import cached_property
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import check  # noqa: E402
from coff import REL_REL32, CoffObject  # noqa: E402
from exeindex import ExeIndex  # noqa: E402

ROOT = check.ROOT
OUT = ROOT / "build/inlinesites"
HEADERS = (ROOT / "include", check.TIBSUN)
LINE_DIRECTIVE = re.compile(r"^[ \t]*#[ \t]*line\b.*$", re.M)
LISTING_LINE = re.compile(r"^; (\d+)\s*:(.*)$")
LISTING_CODE = re.compile(r"^\s{2}([0-9a-fA-F]{5,8})\s")
PROC = re.compile(r"^(\S+)\s+PROC\b")
ENDP = re.compile(r"^(\S+)\s+ENDP\b")
DROPPED = re.compile(r"\b(?:inline|__inline|__forceinline)\b")
DIRECTIVE = re.compile(r"^[ \t]*#.*$", re.M)


def code_mask(text: str) -> str:
    """text with comments, string and character literals blanked, newlines and length kept."""
    out = list(text)
    i, n = 0, len(text)
    while i < n:
        two = text[i:i + 2]
        if two == "//":
            j = text.find("\n", i)
            j = n if j < 0 else j
        elif two == "/*":
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
        elif text[i] in "\"'":
            q, j = text[i], i + 1
            while j < n and text[j] != q and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            j = min(j + 1, n)
        else:
            i += 1
            continue
        for k in range(i, j):
            if out[k] != "\n":
                out[k] = " "
        i = j
    return "".join(out)


def closing(masked: str, at: int, pair: str) -> int:
    """Index of the bracket closing the one at `at`."""
    depth = 0
    for k in range(at, len(masked)):
        if masked[k] == pair[0]:
            depth += 1
        elif masked[k] == pair[1]:
            depth -= 1
            if depth == 0:
                return k
    raise ValueError(f"unbalanced {pair} from offset {at}")


class NoDefinition(ValueError):
    pass


def strip_body(text: str, pattern: str) -> str:
    """text with the definition matching `pattern` made a declaration: its body and member
    initialisers become `;` (a member defined outside its class goes), keeping every line
    number; `inline` and file-level `static` go."""
    masked = code_mask(text)
    found, edits = False, []
    for m in re.finditer(pattern, masked, re.M):
        paren = masked.find("(", m.start())
        if paren < 0:
            continue
        try:
            close = closing(masked, paren, "()")
        except ValueError:
            continue
        after = re.compile(r"\s*(?:const\b\s*)?(?:throw\s*\([^)]*\)\s*)?([:{;])").match(masked, close + 1)
        if not after:
            continue
        start = max([masked.rfind(c, 0, m.start()) + 1 for c in ";{}"]
                    + [d.end() for d in DIRECTIVE.finditer(masked, 0, m.start())])
        depth = masked[:start].count("{") - masked[:start].count("}")
        words = DROPPED if depth else re.compile(DROPPED.pattern + r"|\bstatic\b")
        for w in words.finditer(masked, start, paren):
            edits.append((w.start(), w.end(), " " * (w.end() - w.start())))
        if after.group(1) == ";":
            continue
        brace = masked.find("{", after.start(1))
        end = closing(masked, brace, "{}")
        if depth == 0 and "::" in masked[start:paren]:
            # A member defined outside its class is declared there already: the definition goes.
            edits = [e for e in edits if not start <= e[0] < paren]
            edits.append((start, end + 1, "\n" * text[start:end + 1].count("\n")))
        else:
            removed = text[after.start(1):end + 1]
            edits.append((after.start(1), end + 1, ";" + "\n" * removed.count("\n")))
        found = True
    if not found:
        raise NoDefinition(f"no definition matches {pattern!r}")
    for lo, hi, new in sorted(edits, reverse=True):
        text = text[:lo] + new + text[hi:]
    return text


def declared_name(text: str, pattern: str) -> str:
    """The identifier the first declarator matching `pattern` declares."""
    masked = code_mask(text)
    m = re.search(pattern, masked, re.M)
    paren = masked.find("(", m.start()) if m else -1
    name = re.search(r"(operator\s*\S+?|~?\w+)\s*$", masked[:paren]) if paren >= 0 else None
    return name.group(1) if name else ""


OPERATORS = {"?0": None, "?1": "~", "?4": "operator=", "?8": "operator==", "?9": "operator!=",
             "?A": "operator[]", "?D": "operator*", "?G": "operator-", "?H": "operator+",
             "?K": "operator/", "?M": "operator<", "?O": "operator>", "?Y": "operator+=",
             "?Z": "operator-=", "?X": "operator*=", "?_0": "operator/="}
TYPES = {"C": "char", "D": "char", "E": "unsigned char", "F": "short", "G": "unsigned short",
         "H": "int", "I": "unsigned", "J": "long", "K": "unsigned long", "M": "float", "N": "double",
         "_N": "bool"}


def short(symbol: str) -> str:
    """A decorated function symbol as Scope<T>::Name, or unchanged when its form is not covered."""
    if not symbol.startswith("?"):
        return symbol
    rest = symbol[1:]
    m = re.match(r"\?(_?[0-9A-Z])|(\w+)@", rest)
    if not m:
        return symbol
    code, name, rest = m.group(1), m.group(2), rest[m.end():]
    scopes, base = [], ""
    while rest and not rest.startswith("@"):
        t = re.match(r"\?\$(\w+)@(_?[A-Z])@", rest) or re.match(r"(\w+)@", rest)
        if not t:
            return symbol
        base = t.group(1)
        scopes.append(f"{base}<{TYPES.get(t.group(2), t.group(2))}>" if t.lastindex == 2 else base)
        rest = rest[t.end():]
    if code is not None:
        name = OPERATORS.get("?" + code, "?" + code)
        name = base if name is None else "~" + base if name == "~" else name
    return "::".join([*reversed(scopes), name])


class Tree:
    """The repository with some files replaced: those under `root`, mirroring its paths."""

    def __init__(self, name: str, root: Path | None):
        self.name, self.root = name, root

    def file(self, rel: str) -> Path:
        if self.root and (self.root / rel).is_file():
            return self.root / rel
        return ROOT / rel

    def headers(self) -> dict[str, Path]:
        """Header path inside the include namespace -> the file that replaces it."""
        base = self.root / "include" if self.root else None
        if not base or not base.is_dir():
            return {}
        return {h.relative_to(base).as_posix(): h for h in base.rglob("*") if h.is_file()}

    def header(self, rel: str) -> Path:
        own = self.headers().get(rel)
        if own:
            return own
        for base in HEADERS:
            if (base / rel).is_file():
                return base / rel
        raise SystemExit(f"{rel}: not in include/ or the archive")


def patched(diff: Path, into: Path) -> Path:
    """A tree under `into` holding copies of the files `diff` changes, with it applied."""
    text = diff.read_text(errors="replace")
    for m in re.finditer(r"^\+\+\+ (\S+)", text, re.M):
        rel = m.group(1).split("/", 1)[1] if "/" in m.group(1) else m.group(1)
        if m.group(1) != "/dev/null" and (ROOT / rel).is_file():
            (into / rel).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(ROOT / rel, into / rel)
    proc = subprocess.run(["patch", "-p1", "-s", "-d", str(into), "-i", str(diff.resolve())],
                          capture_output=True, text=True)
    if proc.returncode:
        raise SystemExit(f"{diff}: does not apply\n{proc.stdout}{proc.stderr}")
    return into


@dataclass(frozen=True)
class Helper:
    file: str
    pattern: str

    @classmethod
    def parse(cls, spec: str) -> "Helper":
        name, _, pattern = spec.partition(":")
        if not pattern:
            raise SystemExit(f"--helper {spec!r}: expected FILE:REGEX")
        if name.startswith("include/"):
            name = name[len("include/"):]
        elif name.startswith("reference/tibsun/code/"):
            name = name[len("reference/tibsun/code/"):]
        return cls(name, pattern)

    @property
    def is_source(self) -> bool:
        return self.file.startswith("src/")

    @property
    def label(self) -> str:
        return f"{self.file}:{self.pattern}"


@dataclass(frozen=True)
class Call:
    offset: int
    kind: str
    symbol: object
    line: int | None = None
    shared: bool = False


@dataclass
class Build:
    tree: Tree
    src: Path
    obj: CoffObject
    raw: bytes
    lines: dict           # function symbol -> {offset: line}
    texts: dict           # line -> source text, from the listing
    local: dict = field(default_factory=dict)
    names: dict = field(default_factory=dict)
    helper_name: str = ""
    annotated: Path | None = None
    listed: tuple | None = None    # (object, lines) of a listing compile whose code may differ

    @cached_property
    def source(self) -> list[str]:
        return self.src.read_text(errors="replace").splitlines()

    @cached_property
    def picks(self) -> dict:
        return {f[0].name: f for f in self.obj.functions()}

    def site_text(self, line: int | None) -> tuple[int | None, str]:
        """The source line that names the helper for a site the listing puts under `line`: a
        multi-line statement is listed under a later line than the call."""
        text = self.texts.get(line, "")
        source = self.source
        if not line or not self.helper_name or line > len(source) or source[line - 1].strip() != text:
            return line, text
        word = re.compile(r"(?<!\w)" + re.escape(self.helper_name) + r"(?!\w)")
        for k in range(line, max(line - 16, 0), -1):
            if k < line and source[k - 1].rstrip().endswith((";", "{", "}")):
                break
            if word.search(source[k - 1]):
                return k, source[k - 1].strip()
        return line, text

    def calls(self, symbol: str) -> list[Call]:
        """Direct calls and tail jumps out of one function, in address order."""
        pick = self.picks.get(symbol)
        if not pick:
            return []
        if not self.listed:
            return calls_of(self.obj, pick, self.lines.get(symbol, {}))
        obj, lines = self.listed
        own = calls_of(self.obj, pick, {})
        other = next((f for f in obj.functions() if f[0].name == symbol), None)
        timed = calls_of(obj, other, lines.get(symbol, {})) if other else []
        if [c.symbol for c in timed] != [c.symbol for c in own]:
            return own
        return [replace(c, line=t.line) for c, t in zip(own, timed)]

    def undefined(self) -> set[str]:
        """Symbols the object's code calls without defining them."""
        out = set()
        for _, sec, start, end in self.obj.functions():
            for r in sec.relocs:
                if r.type == REL_REL32 and start <= r.offset < end:
                    s = self.obj.by_index[r.symbol]
                    if s.section == 0:
                        out.add(s.name)
        return out

    def resolve(self, symbol: str):
        """The exe address a symbol stands for, as check.py binds it, or the symbol."""
        if symbol in self.local:
            return self.local[symbol]
        name = check.qualified(symbol)
        if name in self.names and not check.overloaded(symbol, self.local, check.function_symbols(self.obj)):
            return self.names[name]
        return symbol


def calls_of(obj: CoffObject, pick, lines: dict[int, int]) -> list[Call]:
    _, sec, start, end = pick
    out, offsets = [], sorted(lines)
    for r in sorted(sec.relocs, key=lambda r: r.offset):
        if r.type != REL_REL32 or not start < r.offset < end:
            continue
        op = sec.data[r.offset - 1]
        kind = "call" if op == 0xE8 else "jmp" if op == 0xE9 or 0x80 <= op <= 0x8F else None
        target = obj.by_index[r.symbol]
        if kind is None or (target.section == sec.number):
            continue
        at = r.offset - 1 - start
        k = bisect.bisect_right(offsets, at) - 1
        out.append(Call(at, kind, target.name, lines[offsets[k]] if k >= 0 else None))
    return out


def parse_listing(text: str) -> tuple[dict, dict]:
    """({function symbol: {offset: source line}}, {source line: its text}) from a /FAcs listing."""
    lines, texts, current, line = {}, {}, None, None
    for row in text.splitlines():
        if current is None:
            m = PROC.match(row)
            if m:
                current, line = m.group(1), None
                lines.setdefault(current, {})
            continue
        if ENDP.match(row):
            current = None
            continue
        m = LISTING_LINE.match(row)
        if m:
            line = int(m.group(1))
            texts.setdefault(line, m.group(2).strip())
            continue
        m = LISTING_CODE.match(row)
        if m and line is not None:
            lines[current].setdefault(int(m.group(1), 16), line)
    return lines, texts


class Compiler:
    """Compiles one tree's module, optionally with one helper's body removed."""

    def __init__(self, work: Path, orig: check.Original, known: dict):
        self.work, self.orig, self.known = work, orig, known

    def build(self, tree: Tree, module: str, tag: str, helper: Helper | None = None,
              bind: bool = True) -> Build | None:
        """The module compiled from `tree`, with `helper`'s body removed if one is given, its
        listing read; `bind` ties its annotated functions to their addresses as check.py does."""
        here = self.work / tag
        src = tree.file(module)
        headers = dict(tree.headers())
        defining = (tree.file(helper.file) if helper.is_source else tree.header(helper.file)) if helper else None
        try:
            if helper and not helper.is_source:
                text = strip_body(defining.read_text(errors="replace"), helper.pattern)
                headers[helper.file] = self.copy(here / "strip" / helper.file, text)
            if helper and helper.file == module:
                src = self.copy(here / "src" / Path(module).name, strip_body(src.read_text(errors="replace"), helper.pattern))
        except NoDefinition as gone:
            print(f"  {helper.label}: {gone} in the {tree.name}, so it has no site there")
        overlay = here / "overlay" if headers else None
        for rel, path in headers.items():
            (overlay / rel).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(path, overlay / rel)
        obj_path = here / Path(module).with_suffix(".obj").name
        asm = obj_path.with_suffix(".asm")
        text = src.read_text(errors="replace")
        # The listing opens the file a #line directive names, so it is made from a copy without them.
        listed = src
        if LINE_DIRECTIVE.search(text):
            listed = self.copy(here / "listed" / src.name, LINE_DIRECTIVE.sub("", text))
        made, log = check.compile_source(listed, overlay, out=obj_path, extra=("/FAcs", "/Fa" + check.winpath(asm)))
        if made is None:
            print(f"{module} ({tag}): does not compile\n{log[-1500:]}", file=sys.stderr)
            return None
        raw = made.read_bytes()
        lines, texts = parse_listing(asm.read_text(encoding="latin-1"))
        if listed != src and bind:
            made, log = check.compile_source(src, overlay, out=obj_path.with_suffix(".real.obj"))
            if made is None:
                print(f"{module} ({tag}): does not compile\n{log[-1500:]}", file=sys.stderr)
                return None
            raw, ref = made.read_bytes(), raw
        b = Build(tree, listed, CoffObject(raw), raw, lines, texts)
        if listed != src and bind:
            b.listed = (CoffObject(ref), lines)
        if helper:
            b.helper_name = declared_name(defining.read_text(errors="replace"), helper.pattern)
        if bind:
            try:
                b.local, _ = check.bind_annotations(self.orig, b.obj, raw, src)
            except SystemExit:
                b.local = check.known_decorated(self.orig.decorated_addresses)
            b.names = check.ReferenceNames(self.known, b.local, check.function_symbols(b.obj))
            b.annotated = src
        return b

    @staticmethod
    def copy(path: Path, text: str) -> Path:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
        return path


@dataclass
class Decision:
    site: Call
    state: str                       # expanded, called, tail
    extra: list = field(default_factory=list)
    approx: bool = False

    def __str__(self) -> str:
        out = ("~" if self.approx else "") + self.state
        if self.extra:
            out += " " + " ".join(("+?" if c.shared else "+") + describe(c.symbol)
                                  + ("(jmp)" if c.kind == "jmp" else "") for c in self.extra)
        return out


INDEX: list = []


def describe(key) -> str:
    """A call target as `0xADDR name`, or a symbol the exe has no copy of by its name."""
    if isinstance(key, str) and key.startswith("0x"):
        key = int(key, 16)
    if isinstance(key, int):
        return f"0x{key:08X} {short(INDEX[0].name(key)) if INDEX else ''}".rstrip()
    name = check.qualified(key)
    return short(key) if "?" in name or "$" in name else name


def owners_of(call: Call, sites: list[Call], ids: list[int]) -> list[int]:
    """The expanded sites a leftover call belongs to: those the listing puts on its line (an
    expansion's code takes its site's line), or all of them when no line is known."""
    if call.line is None:
        return ids
    return [i for i, s in zip(ids, sites) if s.line == call.line]


def decide(enum: list[Call], real: list[Call], helpers: set, lines: bool = True,
           inline=None) -> tuple[list[Decision], list[Call]]:
    """Each helper site of `enum` decided against `real`'s calls, and `real`'s helper calls
    left with no site. Helper calls pair by line first, then by order alone. Only calls of
    targets in `inline` (all, if None) count as what an expansion still calls."""
    def keys(seq, with_lines):
        return [(c.symbol, c.line if with_lines and c.symbol in helpers else None) for c in seq]

    for with_lines in ((True, False) if lines else (False,)):
        sm = difflib.SequenceMatcher(None, keys(enum, with_lines), keys(real, with_lines), autojunk=False)
        pairs = {a + k: b + k for a, b, n in sm.get_matching_blocks() for k in range(n)}
        taken = set(pairs.values())
        strays = [c for j, c in enumerate(real) if c.symbol in helpers and j not in taken]
        if not strays:
            break
    out = {}
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            for k in range(i2 - i1):
                e = enum[i1 + k]
                if e.symbol in helpers:
                    r = real[j1 + k]
                    out[i1 + k] = Decision(e, "tail" if r.kind == "jmp" else "called")
            continue
        sites = [i for i in range(i1, i2) if enum[i].symbol in helpers]
        for i in sites:
            out[i] = Decision(enum[i], "expanded")
        for r in real[j1:j2]:
            if r.symbol in helpers or not sites or (inline is not None and r.symbol not in inline):
                continue
            owners = owners_of(r, [enum[i] for i in sites], sites)
            for i in owners:
                out[i].extra.append(r if len(owners) == 1 else Call(r.offset, r.kind, r.symbol, r.line, True))
    return [out[i] for i in sorted(out)], strays


REG32 = {"eax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp"}
REG16 = {"ax", "bx", "cx", "dx", "si", "di", "bp", "sp"}
REG8 = {"al", "ah", "bl", "bh", "cl", "ch", "dl", "dh"}
SAVED = {"ebx", "esi", "edi", "ebp"}
SIZES = {"byte": 8, "word": 16, "dword": 32, "qword": 64, "tbyte": 80, "xword": 80}
MEM = re.compile(r"^(?:(\w+) ptr )?(?:(\w+):)?\[(.*)\]$")
CALL_KEY = re.compile(r"^(?:0x([0-9a-fA-F]+)|<unresolved:([^>]+)>)(?: \(.*\))?$")
NOT_WRITTEN = {"cmp", "test", "push", "call", "jmp", "bt", "ret"}
X87_BASE = {"faddp": "fadd", "fmulp": "fmul", "fsubp": "fsub", "fsubr": "fsub", "fsubrp": "fsub",
            "fdivp": "fdiv", "fdivr": "fdiv", "fdivrp": "fdiv", "fisubr": "fisub", "fidivr": "fidiv",
            "fcomp": "fcom", "fcompp": "fcom", "fucomp": "fucom", "fucompp": "fucom", "fistp": "fist"}


def split_ops(op_str: str) -> list[str]:
    out, depth, cur = [], 0, ""
    for ch in op_str:
        depth += ch == "["
        depth -= ch == "]"
        if ch == "," and depth == 0:
            out.append(cur.strip())
            cur = ""
        else:
            cur += ch
    return [o for o in [*out, cur.strip()] if o]


def immediate(text: str) -> int | None:
    try:
        return int(text, 0) & 0xFFFFFFFF
    except ValueError:
        return None


@dataclass
class Operand:
    kind: str          # v (register or stack slot), m (other memory), i (immediate), st, label
    size: int = 32
    shape: str = ""
    value: int = 0
    reg: str = ""


def operand(text: str, frame: bool) -> Operand:
    m = MEM.match(text)
    if m:
        size = SIZES.get(m.group(1) or "dword", 32)
        # fs:[0] is the absolute symbol __except_list in our object, so the listing masks it.
        inner = "0" if m.group(2) == "fs" and m.group(3) == "<addr>" else m.group(3)
        regs = re.findall(r"\b[a-z]{2,3}\b", inner)
        if not m.group(2) and ("esp" in regs or (frame and "ebp" in regs)):
            return Operand("v", size)
        shape = re.sub(r"\b(?:e?[abcd]x|e?[sd]i|e?bp|e?sp)\b", "R", fold(inner))
        if "<addr>" in shape:
            shape = " + ".join(t for t in shape.split(" + ") if immediate(t) is None)
        return Operand("m", size, ("%s:" % m.group(2) if m.group(2) else "") + shape)
    if text in REG32 or text in REG16 or text in REG8:
        return Operand("v", 32 if text in REG32 else 16 if text in REG16 else 8, reg=text)
    if text.startswith("st"):
        return Operand("st")
    value = immediate(text)
    if value is not None:
        return Operand("i", value=value)
    return Operand("label", shape=text)


def full_register(name: str) -> str:
    if name in REG32:
        return name
    if name in REG16:
        return "e" + name
    return "e" + name[0] + "x" if name in REG8 else name


def fold(inner: str) -> str:
    """An address expression with its numeric terms summed into one displacement."""
    parts = re.split(r"\s*([+-])\s*", inner.strip())
    terms = [(1, parts[0])] + [(1 if parts[k] == "+" else -1, parts[k + 1]) for k in range(1, len(parts) - 1, 2)]
    kept, total = [], 0
    for sign, term in terms:
        value = immediate(term)
        if value is None:
            kept.append(term)
        else:
            total += sign * (value - (1 << 32) if value & 0x80000000 else value)
    out = " + ".join(kept)
    if not out:
        return f"{total & 0xFFFFFFFF:#x}"
    if total:
        out += (" + " if total > 0 else " - ") + f"{abs(total):#x}"
    return out


def stack_slot(text: str, frame: bool) -> str | None:
    """A stack slot operand's address text, else None."""
    m = MEM.match(text)
    if not m or m.group(2):
        return None
    regs = re.findall(r"\b[a-z]{2,3}\b", m.group(3))
    return m.group(3) if "esp" in regs or (frame and "ebp" in regs) else None


def through(text: str, held: dict) -> tuple[str, str | None]:
    """A memory operand [reg + d] with reg holding an address `lea` computed, as that address + d,
    and the register it went through."""
    m = MEM.match(text)
    if not m or m.group(2):
        return text, None
    r = re.fullmatch(r"(e[a-z]{2})(?: ([+-]) (\w+))?", m.group(3))
    if not r or r.group(1) not in held:
        return text, None
    inner = fold(held[r.group(1)] + (f" {r.group(2)} {r.group(3)}" if r.group(2) else ""))
    return (f"{m.group(1)} ptr " if m.group(1) else "") + f"[{inner}]", r.group(1)


def call_key(text: str):
    m = CALL_KEY.match(text)
    if not m:
        return None
    return int(m.group(1), 16) if m.group(1) else m.group(2)


def ops(listing: list[str], keys: dict | None = None) -> Counter:
    """The listing's operations with registers, stack slots, frame and order left out: loads and
    stores of other memory with their displacements, constants, ALU and x87 operations, pushes,
    calls by target, conditional branches. `keys` renames unresolved call targets."""
    keys = keys or {}
    frame = listing[:2] == ["push ebp", "mov ebp, esp"]
    # held: register -> the address an lea put in it, followed through spills to stack slots;
    # an lea only dereferenced is address arithmetic, so its items are taken back (pending).
    written, items, held, spilled, pending = set(), Counter(), {}, {}, {}
    for line in listing:
        mn, _, rest = line.partition(" ")
        args = []
        for a in split_ops(rest):
            a, used = through(a, held)
            if used in pending and mn != "lea":
                items.subtract(pending.pop(used))
            args.append(a)
        first = full_register(args[0]) if args else ""
        if mn == "mov" and len(args) == 2 and stack_slot(args[0], frame):
            spilled.pop(stack_slot(args[0], frame), None)
            if full_register(args[1]) in held:
                spilled[stack_slot(args[0], frame)] = held[full_register(args[1])]
        if first in REG32 and mn not in NOT_WRITTEN:
            pending.pop(first, None)
            src = MEM.match(args[1]) if mn == "lea" and len(args) == 2 else None
            slot = stack_slot(args[1], frame) if mn == "mov" and len(args) == 2 else None
            if src and operand(args[1], frame).kind == "m" and first not in src.group(3):
                held[first] = fold(src.group(3))
                if re.fullmatch(r"e[a-z]{2}(?: [+-] \w+)?", held[first]):
                    pending[first] = Counter(lea_items(operand(args[1], frame).shape))
            elif slot in spilled:
                held[first] = spilled[slot]
            else:
                held.pop(first, None)
        if mn in ("nop", "int3", "leave"):
            continue
        if mn in ("call", "jmp") and args:
            key = call_key(args[0])
            if key is not None:
                key = keys.get(key, key)
                items[("tail " if mn == "jmp" else "call ") + (f"0x{key:08X}" if isinstance(key, int) else key)] += 1
            elif args[0].startswith("<"):
                pass
            else:
                o = operand(args[0], frame)
                items[f"{mn} [{o.shape}]" if o.kind == "m" else f"{mn} v"] += 1
            continue
        if mn.startswith("j"):
            items[mn] += 1
            continue
        if mn == "ret":
            items[line] += 1
            continue
        o = [operand(a, frame) for a in args]
        dest = o[0] if o else None
        if dest is not None and dest.reg == "esp" or mn == "mov" and len(o) == 2 and o[1].reg == "esp":
            continue
        if mn == "pop":
            if dest and dest.reg:
                written.add(dest.reg)
            continue
        if mn == "push":
            if dest.kind == "v" and dest.reg in SAVED and dest.reg not in written:
                continue
            if dest.kind == "i":
                items[f"const {dest.value:#x}"] += 1
            elif dest.kind == "m":
                items[f"load {dest.size} [{dest.shape}]"] += 1
            items["push"] += 1
            continue
        if dest is not None and dest.reg and mn not in NOT_WRITTEN:
            written.add(dest.reg)
        if mn in ("mov", "xchg") and len(o) == 2:
            dst, src = o
            if src.kind == "i":
                items[f"const {src.value:#x}"] += 1
            elif src.kind == "m":
                items[f"load {src.size} [{src.shape}]"] += 1
            elif src.kind == "label":
                items[f"const {src.shape}"] += 1
            if dst.kind == "m":
                items[f"store {dst.size} [{dst.shape}]"] += 1
            continue
        if mn in ("xor", "sub") and len(args) == 2 and args[0] == args[1] and o[0].reg:
            items["const 0x0"] += 1
            continue
        if mn == "or" and len(o) == 2 and o[1].kind == "i" and o[1].value == 0xFFFFFFFF and o[0].kind == "v":
            items["const 0xffffffff"] += 1
            continue
        if mn == "test" and len(args) == 2 and args[0] == args[1]:
            items["test0"] += 1
            continue
        if mn == "cmp" and len(o) == 2 and o[1].kind == "i" and o[1].value == 0 and o[0].kind == "v":
            items["test0"] += 1
            continue
        if mn == "lea" and len(o) == 2:
            src = o[1]
            if src.kind == "v":
                items["addr local"] += 1
            else:
                items.update(lea_items(src.shape))
            continue
        if mn in ("inc", "dec") or (mn in ("add", "sub") and len(o) == 2 and o[1].kind == "i"):
            step = 1 if mn == "inc" else -1 if mn == "dec" else o[1].value if mn == "add" else -o[1].value
            if dest.kind == "m":
                items[f"load {dest.size} [{dest.shape}]"] += 1
                items[f"store {dest.size} [{dest.shape}]"] += 1
            items[f"add {step & 0xFFFFFFFF:#x}"] += 1
            continue
        if mn.startswith("f"):
            items.update(x87_items(mn, o))
            continue
        shapes = []
        for k, a in enumerate(o):
            if a.kind == "m":
                items[f"load {a.size} [{a.shape}]"] += 1
                if k == 0 and mn not in NOT_WRITTEN:
                    items[f"store {a.size} [{a.shape}]"] += 1
            shapes.append(f"{a.value:#x}" if a.kind == "i" else a.shape if a.kind == "label" else f"v{a.size}")
        if mn == "add" and all(a.kind in "vm" for a in o):
            shapes = ["v"]
        items[" ".join([mn, ",".join(shapes)]).strip()] += 1
    return +items


def lea_items(shape: str) -> list[str]:
    terms = [t.strip() for t in re.split(r"\s\+\s", shape.replace(" - ", " + -"))]
    regs = [t for t in terms if t == "R"]
    scaled = [t for t in terms if t.startswith("R*")]
    disps = [t for t in terms if t not in regs and t not in scaled]
    out = []
    if any("<addr>" in d for d in disps):
        out.append("addr global")
        disps = [d for d in disps if "<addr>" not in d]
    if scaled:
        out.append("lea " + scaled[0])
    out += ["add v"] * max(len(regs) + len(scaled) - 1, 0)
    for d in disps:
        value = immediate(d)
        out.append(f"add {value:#x}" if value is not None else f"add {d}")
    return out


def x87_items(mn: str, o: list[Operand]) -> list[str]:
    mem = [a for a in o if a.kind == "m"]
    slot = [a for a in o if a.kind == "v"]
    if mn in ("fxch", "ffree", "fwait", "wait") or (mn in ("fld", "fst", "fstp") and not mem):
        return []
    if mn == "fld":
        return [f"load {mem[0].size} [{mem[0].shape}]"]
    if mn in ("fst", "fstp"):
        return [f"store {mem[0].size} [{mem[0].shape}]"]
    base = X87_BASE.get(mn, mn)
    out = []
    for a in mem:
        out.append(f"{'store' if base in ('fist', 'fnstsw', 'fstsw', 'fnstcw') else 'load'} {a.size} [{a.shape}]")
    size = (mem or slot)[0].size if (mem or slot) else 0
    out.append(f"{base}{size}" if base.startswith("fi") else base)
    return out


@dataclass
class Verdict:
    cls: str                         # a, b, same
    why: str = ""
    exe_only: Counter = field(default_factory=Counter)
    ours_only: Counter = field(default_factory=Counter)

    def __str__(self) -> str:
        return self.render()

    def render(self, name=lambda key: key) -> str:
        """One line; `name` labels each call target."""
        if self.cls == "same":
            return "same operations"
        text = f"({self.cls}) {self.why}"

        def side(items):
            return ", ".join(f"{name(k)} x{n}" for k, n in sorted(items.items())[:8]) or "-"
        if self.exe_only or self.ours_only:
            text += f"; exe only: {side(self.exe_only)}; ours only: {side(self.ours_only)}"
        return text


def targets(items: Counter) -> Counter:
    return Counter({k.split(" ", 1)[1]: n for k, n in items.items() if k.startswith(("call ", "tail "))
                    and not k.startswith(("call [", "call v", "jmp ["))})


def classify(exe: list[str], ours: list[str], keys: dict | None = None) -> Verdict:
    """(a) when the direct call/jump targets or the operations differ, else (b)."""
    if exe == ours:
        return Verdict("same")
    a, b = ops(exe), ops(ours, keys)
    ta, tb = targets(a), targets(b)
    if ta != tb:
        return Verdict("a", "call targets differ", ta - tb, tb - ta)
    if a != b:
        return Verdict("a", "operations differ", a - b, b - a)
    return Verdict("b", "scheduling only")


def call_pairs(exe: list[str], ours: list[str]) -> dict:
    """Our unresolved call targets keyed by the exe target each lines up with one to one."""
    def seq(listing):
        out = []
        for line in listing:
            mn, _, rest = line.partition(" ")
            if mn in ("call", "jmp"):
                key = call_key(rest)
                if key is not None:
                    out.append(key)
        return out
    e, o = seq(exe), seq(ours)
    mapping = {}
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, e, o, autojunk=False).get_opcodes():
        if tag == "replace" and i2 - i1 == j2 - j1:
            for x, y in zip(e[i1:i2], o[j1:j2]):
                if isinstance(y, str) and isinstance(x, int):
                    mapping.setdefault(y, x)
    return mapping


@dataclass
class Status:
    address: int
    name: str
    symbol: str
    verdict: str
    matched: bool


def statuses(orig, b: Build) -> dict[str, Status]:
    """Function symbol -> its checker result, for every annotated function."""
    out = {}
    for address, name in check.annotations(b.annotated or b.src):
        try:
            res = check.compare(orig, b.obj, b.raw, address, name, b.names, b.local, prefer=b.local)
        except SystemExit:
            continue
        verdict = "MATCH" if res.matched else "WRONG TARGETS" if res.bytes_match else f"{res.ratio * 100:.1f}%"
        out[res.symbol] = Status(address, name.lstrip("="), res.symbol, verdict, res.matched)
    return out


def exe_calls(index: ExeIndex, address: int) -> list[Call]:
    out, end = [], address + index.functions[address]
    for ins in index.instructions(address):
        if ins.mnemonic in ("call", "jmp") and ins.op_str.startswith("0x"):
            target = int(ins.op_str, 16)
            if target in index.functions and not address <= target < end:
                out.append(Call(ins.address - address, ins.mnemonic, target))
    return out


def listings(orig, b: Build, symbol: str, address: int) -> tuple[list[str], list[str]]:
    pick = b.picks[symbol]
    _, sec, start, _ = pick
    ours, _ = check.function_bytes(pick)
    theirs = orig.read(address, orig.sizes[address])
    return check.aligned_listings(orig, b.obj, sec, start, ours, address, theirs, b.local, b.names)


def line_map(old: Path, new: Path) -> dict[int, int]:
    """Baseline line -> candidate line, for the lines the two sources share."""
    a = old.read_text(errors="replace").splitlines()
    c = new.read_text(errors="replace").splitlines()
    if a == c:
        return {k: k for k in range(1, len(a) + 1)}
    out = {}
    for x, y, n in difflib.SequenceMatcher(None, a, c, autojunk=False).get_matching_blocks():
        out.update({x + k + 1: y + k + 1 for k in range(n)})
    return out


@dataclass
class Row:
    """One helper's sites in one function of one tree, decided for that tree and the exe."""
    helper: Helper
    tree: int
    ours: list
    exe: list | None
    strays: list
    enum: Build


def resolved(b: Build, decisions: list[Decision]) -> list[Decision]:
    """The decisions with each call they keep named by its exe address where known."""
    for d in decisions:
        d.extra = [Call(c.offset, c.kind, b.resolve(c.symbol), c.line, c.shared) for c in d.extra]
    return decisions


class Module:
    def __init__(self, run: "Run", module: str):
        self.run, self.module = run, module
        self.names = [t.name for t in run.trees]

    def report(self) -> int:
        r = self.run
        real = [r.compiler.build(t, self.module, f"{t.name}/real") for t in r.trees]
        if any(b is None for b in real):
            return 1
        status = [statuses(r.orig, b) for b in real]
        print(f"== {self.module}")
        sites = {}
        for n, h in enumerate(r.helpers):
            sites[h] = []
            for k, t in enumerate(r.trees):
                enum = r.compiler.build(t, self.module, f"{t.name}/enum{n}", h, bind=False)
                if enum is None:
                    return 1
                sites[h].append((enum, enum.undefined() - real[k].undefined()))
            syms = set().union(*(s for _, s in sites[h]))
            if not syms:
                print(f"  {h.label}: no site in this module")
            for s in sorted(syms):
                where = real[0].resolve(s)
                copy = (f"the exe's copy is {describe(where)}, called from "
                        f"{len(r.index.callers.get(where, ()))} functions"
                        if isinstance(where, int) else "the exe has no out-of-line copy")
                print(f"  {h.label}: {describe(s)} [{s}]; {copy}")
        with_sites = {sym for h in sites for enum, syms in sites[h] for sym in enum.picks
                      if any(c.symbol in syms for c in enum.calls(sym))}
        changed = {sym for st in status for sym in st if self.changed(sym, status)}
        lmap = line_map(real[0].src, real[-1].src) if len(real) > 1 else {}
        results = []
        for sym in sorted(with_sites | changed, key=lambda s: self.order(s, status)):
            results += self.function(sym, status, real, sites, lmap)
        if len(real) > 1:
            totals = [sum(s.matched for s in st.values()) for st in status]
            lost = [x for x in results if x[1] != "gained"]
            print(f"  matches: {' -> '.join(f'{n} {k}' for n, k in zip(self.names, totals))}; "
                  f"{len(lost)} lost, {len(results) - len(lost)} gained")
            for st, verdict in results:
                print(f"    {'gained' if verdict == 'gained' else 'lost'} 0x{st.address:08X} {st.name}"
                      + ("" if verdict == "gained" else f": {verdict}"))
        return 0

    @staticmethod
    def changed(sym, status) -> bool:
        if len(status) < 2:
            return False
        a, b = status[0].get(sym), status[1].get(sym)
        return bool(a and b and a.matched != b.matched)

    @staticmethod
    def order(sym, status):
        for st in status:
            if sym in st:
                return (0, st[sym].address, sym)
        return (1, 0, sym)

    def function(self, sym, status, real, sites, lmap) -> list:
        """Print one function's sites and class; return (status, class) if its match changed."""
        r = self.run
        st = [s.get(sym) for s in status]
        known = next((s for s in st if s), None)
        if r.only and (known is None or known.address not in r.only):
            return []
        verdict = None
        if self.changed(sym, status):
            loser = 0 if st[1].matched else 1
            exe, ours = listings(r.orig, real[loser], sym, known.address)
            verdict = classify(exe, ours, call_pairs(exe, ours))
        rows = []
        for h, per_tree in sites.items():
            for k, (enum, syms) in enumerate(per_tree):
                e = enum.calls(sym)
                if not any(c.symbol in syms for c in e):
                    continue
                defined = {f[0].name for f in real[k].obj.functions()}
                ours, strays = decide(e, real[k].calls(sym), syms, inline=defined)
                rows.append(Row(h, k, resolved(real[k], ours), self.exe_side(st[k], real[k], e, syms, defined),
                                strays, enum))
        table = self.table(rows, lmap)
        differs = any(len({c.split(" ", 1)[1].lstrip("~") for c in cells if " " in c}) > 1
                      for _, _, cells, _ in table)
        if verdict or differs or r.show_all:
            head = f"0x{known.address:08X} {known.name}" if known else f"{describe(sym)} (not annotated)"
            states = ", ".join(f"{n} {s.verdict if s else '-'}" for n, s in zip(self.names, st))
            print(f"  {head}: {states}" + (f"; {verdict.render(describe)}" if verdict else ""))
            self.print_table(table, rows)
        if not verdict:
            return []
        winner = st[1] if st[1].matched else st[0]
        return [(winner, "gained" if st[1].matched else verdict.render(describe))]

    def exe_side(self, status: Status | None, b: Build, e: list[Call], syms: set, defined: set):
        """The exe's decision at each site: the build's own when it matches, else lined up by address."""
        if status is None:
            return None
        if status.matched:
            return resolved(b, decide(e, b.calls(status.symbol), syms, inline=defined)[0])
        keyed = [Call(c.offset, c.kind, b.resolve(c.symbol), c.line) for c in e]
        out, _ = decide(keyed, exe_calls(self.run.index, status.address), {b.resolve(s) for s in syms},
                        lines=False, inline={b.resolve(s) for s in defined})
        for d, c in zip(out, [c for c in e if c.symbol in syms]):
            d.site, d.approx = c, True
        return out

    def table(self, rows: list[Row], lmap) -> list:
        """(helper, site, [exe cell, baseline cell, candidate cell], source text) per site."""
        out = []
        for h in dict.fromkeys(row.helper for row in rows):
            per = {row.tree: row for row in rows if row.helper == h}
            a = per[0].ours if 0 in per else []
            b = per[1].ours if 1 in per else []
            for i, j in self.pair_sites(a, b, lmap):
                picks = [(per.get(0), i), (per.get(1), j)][:len(self.names)]
                d = [row.ours[x] if row and x is not None else None for row, x in picks]
                exes = [row.exe[x] for row, x in picks if row and x is not None and row.exe]
                exe = min(exes, key=lambda x: x.approx) if exes else None
                first = next(x for x in d if x)
                owner = next(row for (row, x), y in zip(picks, d) if y)
                cells = [f"exe {exe}" if exe else "exe -"]
                cells += [f"{n} {x}" if x else f"{n} (no site)" for n, x in zip(self.names, d)]
                out.append((h, first.site, cells, owner.enum.site_text(first.site.line)))
        return out

    def print_table(self, table, rows):
        current = None
        for h, site, cells, (line, text) in table:
            if h is not current:
                print(f"    {h.label}")
                current = h
            print(f"      L{line or '?'} {describe(site.symbol)}: {' | '.join(cells)}")
            if text:
                print(f"         {text[:110]}")
        for row in rows:
            for c in row.strays:
                print(f"      note: {self.names[row.tree]} calls {describe(c.symbol)} at +0x{c.offset:X} "
                      f"(L{c.line}) with no enumerated site")

    @staticmethod
    def pair_sites(a: list[Decision], b: list[Decision], lmap) -> list:
        """Baseline and candidate sites of one helper paired by line (its symbol may differ
        between the trees); an unpaired site gets None."""
        ka = [(lmap.get(d.site.line),) for d in a]
        kb = [(d.site.line,) for d in b]
        out = []
        for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, ka, kb, autojunk=False).get_opcodes():
            if tag == "equal" or (tag == "replace" and i2 - i1 == j2 - j1
                                  and all(k[0] is None for k in ka[i1:i2])):
                out += list(zip(range(i1, i2), range(j1, j2)))
            else:
                out += [(i, None) for i in range(i1, i2)] + [(None, j) for j in range(j1, j2)]
        return out


class Run:
    def __init__(self, args):
        self.helpers = [Helper.parse(h) for h in args.helper]
        self.work = OUT / str(os.getpid())
        self.work.mkdir(parents=True, exist_ok=True)
        base = Tree("baseline", Path(args.baseline).resolve() if args.baseline else None)
        self.trees = [base]
        if args.patch:
            self.trees.append(Tree("candidate", patched(Path(args.patch), self.work / "candidate-tree")))
        elif args.candidate:
            self.trees.append(Tree("candidate", Path(args.candidate).resolve()))
        self.orig = check.Original()
        self.index = ExeIndex()
        INDEX[:] = [self.index]
        self.compiler = Compiler(self.work, self.orig, check.known_names())
        self.only = {int(a, 16) for a in args.function or ()}
        self.show_all = args.all

    def close(self, keep: bool) -> None:
        if keep:
            print(f"kept {self.work.relative_to(ROOT)}")
            return
        for path in sorted(self.work.rglob("*"), key=lambda p: len(p.parts), reverse=True):
            if path.is_dir():
                path.rmdir()
            else:
                path.unlink()
        self.work.rmdir()


def modules(args) -> list[str]:
    out = []
    for m in args.modules:
        p = Path(m).resolve()
        out.append(p.relative_to(ROOT).as_posix() if ROOT in p.parents else m)
    if args.grep:
        pattern = re.compile(args.grep)
        for p in sorted((ROOT / "src").glob("*.cpp")):
            rel = p.relative_to(ROOT).as_posix()
            if rel not in out and pattern.search(p.read_text(errors="replace")):
                out.append(rel)
    if not out:
        raise SystemExit("no module: name one or pass --grep")
    return out


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("modules", nargs="*", help="sources under src/")
    ap.add_argument("--helper", action="append", required=True, help="FILE:REGEX of a helper's declarator")
    group = ap.add_mutually_exclusive_group()
    group.add_argument("--patch", help="unified diff (-p1) giving the candidate")
    group.add_argument("--candidate", help="directory whose include/ and src/ files replace the tree's")
    ap.add_argument("--baseline", help="directory whose files replace the tree's for the baseline")
    ap.add_argument("--grep", help="also every src/*.cpp whose text matches this regex")
    ap.add_argument("--function", action="append", help="only this function (hex address)")
    ap.add_argument("--all", action="store_true", help="every function with a site, not only those that differ")
    ap.add_argument("--keep", action="store_true", help="keep the build copies")
    args = ap.parse_args(argv)
    mods = modules(args)
    run = Run(args)
    failed = 0
    try:
        for m in mods:
            failed |= Module(run, m).report()
    finally:
        run.close(args.keep)
    return failed


if __name__ == "__main__":
    sys.exit(main())
