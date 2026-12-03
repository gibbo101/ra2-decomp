"""Estimate VC6's inline cost of a function body from its source, and replay the per-caller budget.

Usage: uv run tools/inlinecost.py SRC NAME [--with HEADER]... [--member] [--void] [--fields A,B]

Prints the estimated own size of the first definition of NAME in SRC, in the compiler's own
units (expression-tree nodes; OpenTS's arithmetic update `x = (x * 33u) ^ p[i]` is 13), and
what that size means for the budget: tiny (always expands, costs nothing), within the plain
/Ob2 cap, or explicit-inline only.

The weights and rules were measured with synthetic probes under the game flags. The estimate
reads tokens, not types: without --with and --fields it cannot tell an array from a pointer, a
member read without `this->` from a local, or a class with a constructor or destructor; it does
not see virtual calls, implicit conversions or by-value class results. Measure a real helper
with the compiler when the margin is a few nodes.
"""
import argparse
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

FLOOR = 1000
TINY = 40
PLAIN_CAP = 174
SCAFFOLD = 11
MEMBER_THIS = 5

TOKEN = re.compile(r"""
    (?P<str>L?"(?:\\.|[^"\\])*")|(?P<chr>L?'(?:\\.|[^'\\])*')
  | (?P<num>(?:0[xX][0-9a-fA-F]+|\d+\.?\d*(?:[eE][+-]?\d+)?|\.\d+(?:[eE][+-]?\d+)?)[uUlLfF]*)
  | (?P<id>[A-Za-z_]\w*)
  | (?P<op>->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|::|[-+*/%&|^~!<>=?:;,.(){}\[\]])
""", re.X)
SCALARS = {"int", "unsigned", "signed", "char", "short", "long", "float", "double", "bool", "void",
           "BYTE", "WORD", "DWORD", "uchar", "UINT"}
NARROW = {"char", "short", "bool", "BYTE", "WORD", "uchar"}
QUALIFIERS = {"const", "volatile", "static", "register", "struct", "class", "enum", "union"}
ASSIGN = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="}
COMPARE = {"==", "!=", "<", ">", "<=", ">="}
BINARY = [{"||"}, {"&&"}, {"|"}, {"^"}, {"&"}, {"==", "!="}, {"<", ">", "<=", ">="}, {"<<", ">>"},
          {"+", "-"}, {"*", "/", "%"}]

# Node weights, measured: statement and operator increments over their operands.
W = {
    "stmt": 1, "block": 2, "const": 1, "string": 3, "read": 2, "addr": 1,
    "binary": 1, "logical": 1, "value": 1, "unary": 1, "incdec": 2, "assign": 1, "ternary": 2,
    "cast": 1, "narrow": 1, "deref": 1, "index": 2, "scale": 2, "field": 3, "field_lvalue": 2,
    "call": 3, "arg": 1, "member_call": 1, "object_call": 4,
    "if": 6, "else": 4, "loop": 6, "for": 12, "switch": 8, "case": 3, "default": 1,
    "return": 1, "return_value": 1, "break": 1, "new": 10, "new_args": 14, "delete": 12,
    "local_ctor": 13, "dtor": 13, "temporary_dtor": 14, "return_class": 8, "class_operator": 8,
}


def tokens(text: str) -> list[str]:
    """The source's tokens, comments and preprocessor lines removed."""
    text = re.sub(r"//[^\n]*|/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r"(?m)^\s*#.*$", " ", text)
    return [m.group(0) for m in TOKEN.finditer(text)]


@dataclass
class Parser:
    toks: list[str]
    pos: int = 0
    types: set = field(default_factory=set)
    arrays: set = field(default_factory=set)
    dtors: set = field(default_factory=set)
    fields: set = field(default_factory=set)
    refs: set = field(default_factory=set)
    ctors: set = field(default_factory=set)
    class_vars: set = field(default_factory=set)
    returns_class: bool = False
    bare_class: bool = False

    def peek(self, k: int = 0) -> str:
        return self.toks[self.pos + k] if self.pos + k < len(self.toks) else ""

    def take(self, want: str | None = None) -> str:
        tok = self.peek()
        if want is not None and tok != want:
            raise ValueError(f"expected {want!r}, got {tok!r} at token {self.pos}")
        self.pos += 1
        return tok

    def is_type(self, tok: str) -> bool:
        return tok in SCALARS or tok in QUALIFIERS or tok in self.types

    # Statements.
    def statements(self, end: str = "}") -> int:
        total = 0
        while self.peek() and self.peek() != end:
            total += self.statement()
        return total

    def statement(self) -> int:
        tok = self.peek()
        if tok == "{":
            self.take()
            cost = W["block"] + self.statements()
            self.take("}")
            return cost
        if tok == ";":
            self.take()
            return 0
        if tok == "if":
            self.take()
            cost = W["if"] + self.paren_condition() + self.statement()
            if self.peek() == "else":
                self.take()
                cost += W["else"] + self.statement()
            return cost
        if tok == "while":
            self.take()
            return W["loop"] + self.paren_condition() + self.statement()
        if tok == "do":
            self.take()
            body = self.statement()
            self.take("while")
            cost = W["loop"] + body + self.paren_condition()
            self.take(";")
            return cost
        if tok == "for":
            self.take()
            self.take("(")
            init = 0 if self.peek() == ";" else self.declaration_or_expression(";")
            self.take(";")
            cond = 0 if self.peek() == ";" else self.expression(condition=True)
            self.take(";")
            step = 0 if self.peek() == ")" else self.expression(void=True)
            self.take(")")
            return W["for"] + init + cond + step + self.statement()
        if tok == "switch":
            self.take()
            return W["switch"] + self.paren_condition() + self.statement()
        if tok == "case":
            self.take()
            while self.take() != ":":
                pass
            return W["case"]
        if tok == "default":
            self.take()
            self.take(":")
            return W["default"]
        if tok in ("break", "continue"):
            self.take()
            self.take(";")
            return W["break"]
        if tok == "return":
            self.take()
            if self.peek() == ";":
                self.take()
                return W["return"]
            cost = W["return"] + W["return_class" if self.returns_class else "return_value"] + self.expression()
            self.take(";")
            return cost
        if tok == "delete":
            cost = self.expression(void=True)
            self.take(";")
            return W["stmt"] + cost
        cost = self.declaration_or_expression(";")
        self.take(";")
        return cost

    def paren_condition(self) -> int:
        self.take("(")
        cost = self.expression(condition=True)
        self.take(")")
        return cost

    def declaration_or_expression(self, end: str) -> int:
        """A declaration costs what its initialisers' assignments would; a plain one costs nothing."""
        start = self.pos
        while self.peek() in QUALIFIERS or self.peek() == "::":
            self.take()
        first = self.peek()
        second = self.peek(1)
        declaring = self.is_type(first) or (re.match(r"[A-Za-z_]", first or " ") and
                                             (re.match(r"[A-Za-z_]", second or " ") or
                                              (second in ("*", "&") and re.match(r"[A-Za-z_]", self.peek(2) or " ")
                                               and self.peek(3) in ("=", ";", ",", "(", "["))))
        if re.match(r"[A-Za-z_]", first or " ") and second == "<":
            self.take()
            self.skip_angles()
            declaring = re.match(r"[A-Za-z_*&]", self.peek() or " ") is not None
            self.pos = start
        k = 0
        while self.peek(k + 1) == "::":
            k += 2
        if self.peek(k + 1) in ("(", ".", "->", "[", "++", "--") or self.peek(k + 1) in ASSIGN:
            declaring = False
        if first in ("delete", "new", "this", "sizeof", "return") or not declaring:
            self.pos = start
            return W["stmt"] + self.expression(void=True)
        type_name = self.peek()
        while self.is_type(self.peek()) or self.peek() in ("::", "<") or (
                re.match(r"[A-Za-z_]", self.peek() or " ") and re.match(r"[A-Za-z_*&<]", self.peek(1) or " ")
                and self.peek(1) not in ASSIGN):
            if self.peek() == "<":
                self.skip_angles()
            else:
                self.take()
            if self.peek() in ("*", "&"):
                break
        cost = 0
        while True:
            pointer = False
            while self.peek() in ("*", "&", "const"):
                pointer |= self.take() in ("*", "&")
            if type_name in self.types and not pointer:
                self.class_vars.add(self.peek())
            self.take()
            while self.peek() == "[":
                self.skip_group("[", "]")
            if self.peek() == "=":
                self.take()
                cost += W["stmt"] + W["addr"] + W["assign"] + self.assignment()
            elif self.peek() == "(":
                start = self.pos
                self.skip_group("(", ")")
                args = 0 if self.pos - start == 2 else 2 * (1 + sum(1 for t in self.toks[start:self.pos] if t == ","))
                cost += W["local_ctor"] - 2 + args + (W["dtor"] if type_name in self.dtors else 0)
            elif type_name in self.ctors and not pointer:
                cost += W["local_ctor"] - 2 + (W["dtor"] if type_name in self.dtors else 0)
            if self.peek() != ",":
                return cost
            self.take()

    def skip_group(self, open_: str, close: str) -> None:
        depth = 0
        while True:
            tok = self.take()
            depth += (tok == open_) - (tok == close)
            if depth == 0:
                return

    def skip_angles(self) -> None:
        depth = 0
        while True:
            tok = self.take()
            depth += (tok == "<") - (tok == ">") - 2 * (tok == ">>")
            if depth <= 0:
                return

    # Expressions.
    def expression(self, condition: bool = False, void: bool = False) -> int:
        cost = self.assignment(condition=condition, void=void)
        while self.peek() == ",":
            self.take()
            cost += self.assignment(void=void)
        return cost

    def assignment(self, condition: bool = False, void: bool = False) -> int:
        start = self.pos
        lhs = self.ternary(condition, void)
        if self.peek() in ASSIGN:
            self.take()
            end = self.pos
            self.pos = start
            target = self.lvalue()
            self.pos = end
            return W["assign"] + target + self.assignment()
        return lhs

    def lvalue(self) -> int:
        """The cost of an assignment target: its address, no load."""
        return self.unary(lvalue=True)

    def ternary(self, condition: bool, void: bool) -> int:
        cost = self.binary(0, condition, void)
        if self.peek() == "?":
            self.take()
            a = self.assignment()
            self.take(":")
            b = self.assignment()
            cost += W["ternary"] + a + b
        return cost

    def binary(self, level: int, condition: bool, void: bool) -> int:
        if level == len(BINARY):
            return self.unary()
        ops = BINARY[level]
        logical = ops <= {"||", "&&"} or ops <= COMPARE
        start = self.pos
        cost = self.binary(level + 1, condition, void)
        if self.peek() not in ops:
            return cost
        inner = condition and ops <= {"||", "&&"}
        self.pos = start
        cost = self.binary(level + 1, inner, False)
        while self.peek() in ops:
            left_class = self.bare_class
            self.take()
            cost += self.binary(level + 1, inner, False)
            if left_class or self.bare_class:
                cost += W["class_operator"]
            else:
                cost += W["logical"] + (W["value"] if not (condition or void) else 0) if logical else W["binary"]
            self.bare_class = False
        return cost

    def unary(self, lvalue: bool = False) -> int:
        self.bare_class = False
        tok = self.peek()
        if tok in ("-", "~", "+"):
            self.take()
            return (W["unary"] if tok != "+" else 0) + self.unary()
        if tok == "!":
            self.take()
            return W["logical"] + W["value"] + self.unary()
        if tok in ("++", "--"):
            self.take()
            return W["incdec"] + self.unary(lvalue=True)
        if tok == "*":
            self.take()
            return self.unary() + (0 if lvalue else W["deref"])
        if tok == "&":
            self.take()
            return self.unary(lvalue=True)
        if tok == "sizeof":
            self.take()
            if self.peek() == "(":
                self.skip_group("(", ")")
            else:
                self.unary()
            return W["const"]
        if tok == "new":
            self.take()
            while re.match(r"[A-Za-z_:]", self.peek() or " ") or self.peek() == "<":
                if self.peek() == "<":
                    self.skip_angles()
                else:
                    self.take()
            cost = W["new"]
            if self.peek() == "[":
                self.take()
                cost += self.expression()
                self.take("]")
            if self.peek() == "(":
                self.skip_group("(", ")")
                cost += W["new_args"]
            return cost
        if tok == "delete":
            self.take()
            if self.peek() == "[":
                self.take()
                self.take("]")
            self.unary()
            return W["delete"]
        if tok == "(" and self.is_cast():
            self.take()
            names = []
            while self.peek() != ")":
                names.append(self.take())
            self.take(")")
            narrow = any(n in NARROW for n in names)
            return W["cast"] + (W["narrow"] if narrow else 0) + self.unary()
        return self.postfix(lvalue)

    def is_cast(self) -> bool:
        k, names = 1, []
        while self.peek(k) and self.peek(k) != ")":
            names.append(self.peek(k))
            k += 1
        if not names or not all(re.match(r"[A-Za-z_]", n) or n in ("*", "&", "::") for n in names):
            return False
        nxt = self.peek(k + 1)
        known = any(self.is_type(n) for n in names) or names[-1] in ("*", "&")
        return known and nxt not in ("", ")", ";", ",") and nxt not in ASSIGN and nxt not in COMPARE

    def postfix(self, lvalue: bool = False) -> int:
        tok = self.peek()
        cost, kind = 0, "value"
        if tok == "(":
            self.take()
            cost = self.expression()
            self.take(")")
        elif TOKEN.fullmatch(tok) and (tok[0].isdigit() or tok[0] == "." or tok[0] == "'"):
            self.take()
            cost = W["const"]
        elif tok.startswith('"') or tok.startswith('L"'):
            self.take()
            cost = W["string"]
        elif tok in SCALARS and self.peek(1) == "(":
            self.take()
            self.take("(")
            cost = W["cast"] + (W["narrow"] if tok in NARROW else 0) + self.expression()
            self.take(")")
        elif re.match(r"[A-Za-z_]", tok or " "):
            name = self.take()
            while self.peek() == "::":
                self.take()
                name = self.take()
            if self.peek() == "<" and name in self.types:
                self.skip_angles()
            if self.peek() == "(":
                args = self.arguments()
                if name in self.types:
                    cost = W["call"] + W["member_call"] + W["arg"] + W["addr"] + args
                    cost += W["temporary_dtor"] if name in self.dtors else 0
                else:
                    cost = W["call"] + args
                kind = "call"
            else:
                direct = self.ends_lvalue(lvalue) or (self.peek() == "." and name not in self.refs) or (
                    name in self.arrays and self.peek() == "[")
                cost = W["addr"] if direct else W["read"]
                if name in self.class_vars and self.peek() not in (".", "->", "[", "("):
                    cost, self.bare_class = W["read"] if name in self.refs else W["addr"], True
                if name in self.fields:
                    cost = W["read"] + (W["field_lvalue"] if direct else W["field"])
                kind = "object" if self.peek() == "." else "value"
        else:
            raise ValueError(f"unexpected token {tok!r} at token {self.pos}")
        while True:
            tok = self.peek()
            if tok == "(":
                cost = W["call"] + W["read"] + self.arguments() if kind != "call" else cost + W["call"] + self.arguments()
                kind = "call"
            elif tok == "[":
                self.take()
                index = self.expression()
                constant = self.toks[self.pos - 1].isdigit() and index == W["const"]
                self.take("]")
                no_load = self.ends_lvalue(lvalue) or self.peek() == "."
                cost += index + W["index"] - (1 if no_load else 0) + (0 if constant else W["scale"])
                kind = "value"
            elif tok in (".", "->"):
                self.take()
                self.take()
                if self.peek() == "(":
                    extra = W["object_call"] if tok == "." else 0
                    cost += W["call"] + W["member_call"] + W["arg"] + extra + self.arguments()
                    kind = "call"
                else:
                    cost += W["field_lvalue"] if self.ends_lvalue(lvalue) else W["field"]
                    kind = "value"
            elif tok in ("++", "--"):
                self.take()
                return W["incdec"] + cost - (W["read"] - W["addr"] if kind == "value" else 0)
            else:
                return cost

    def ends_lvalue(self, lvalue: bool) -> bool:
        """Whether the access just read is the final one of an assignment target."""
        return lvalue and self.peek() not in (".", "->", "[", "(")

    def arguments(self) -> int:
        self.take("(")
        cost = 0
        while self.peek() != ")":
            cost += W["arg"] + self.assignment()
            if self.peek() == ",":
                self.take()
        self.take(")")
        return cost


def body_cost(body: str, types=(), arrays=(), dtors=(), fields=(), refs=(), class_vars=(), ctors=(),
              returns_class=False) -> int:
    """Estimated cost of a sequence of statements (a function body without its braces). `types`
    names classes, `ctors`/`dtors` those with constructors/destructors, `arrays` arrays."""
    parser = Parser(tokens(body), types=set(types) | set(dtors) | set(ctors), arrays=set(arrays),
                    dtors=set(dtors), fields=set(fields), refs=set(refs), ctors=set(ctors) | set(dtors),
                    class_vars=set(class_vars), returns_class=returns_class)
    cost = parser.statements(end="")
    return cost


def own_size(body: str, params_used: int, void: bool = False, member: bool = False, **names) -> int:
    """A function's own size: its body plus the scaffold (11, one per parameter it uses, one
    for a void return, five for `this`). An expansion costs the callee's own size."""
    return SCAFFOLD + params_used + (1 if void else 0) + (MEMBER_THIS if member else 0) + body_cost(body, **names)


def pool(caller_own: int) -> int:
    """The explicit-inline budget of one caller: twice its own size, at least 1000."""
    return max(FLOOR, 2 * caller_own)


@dataclass
class Site:
    """One call site of an inline candidate, with the candidate sites of its body in source order."""
    name: str
    own: int
    inline: bool = True
    children: list = field(default_factory=list)

    @property
    def candidate(self) -> bool:
        return self.inline or self.own <= PLAIN_CAP


def call_sites(callee: Site | None, *arguments: list[Site], receiver=()) -> list[Site]:
    """Sites in a call expression, given argument expressions in C++ source order.

    Argument and receiver sites spend the caller's budget even if the callee stays out
    of line. Site.children describes only calls made inside the callee's body.
    """
    sites = [site for argument in reversed(arguments) for site in argument]
    sites.extend(receiver)
    if callee is not None:
        sites.append(callee)
    return sites


def decide(caller_own: int, sites: list[Site]) -> dict[str, bool]:
    """Each site's expand (True) or call decision under the measured budget rules."""
    out = {}

    def level(items: list[Site], budget: int) -> int:
        spent = 0
        candidates = [i for i, s in enumerate(items) if s.candidate]
        for i, s in enumerate(items):
            if not s.candidate:
                out[s.name] = False
                continue
            later = sum(1 for j in candidates if j >= i)
            if s.own > TINY:
                if s.own > budget:
                    out[s.name] = False
                    continue
                budget -= s.own
                spent += s.own
            out[s.name] = True
            if s.children:
                used = level(s.children, budget // later)
                budget -= used
                spent += used
        return spent

    level(sites, pool(caller_own))
    return out


def parameter_names(params: str, types=()) -> tuple[set, set]:
    """(reference parameters, class-typed parameters passed by value or by reference)."""
    refs, classes = set(), set()
    for p in params.split(","):
        words = re.findall(r"[A-Za-z_]\w*|[*&]", p.split("=")[0])
        if len(words) < 2 or not re.match(r"[A-Za-z_]", words[-1]):
            continue
        if "&" in words:
            refs.add(words[-1])
        if "*" not in words and any(w in types for w in words[:-1]):
            classes.add(words[-1])
    return refs, classes


def find_body(text: str, name: str) -> tuple[str, str]:
    """(parameter list, body) of the first definition of `name` in the text."""
    for m in re.finditer(r"\b" + re.escape(name) + r"\s*\(", text):
        depth, i = 1, m.end()
        while depth and i < len(text):
            depth += (text[i] == "(") - (text[i] == ")")
            i += 1
        params = text[m.end():i - 1]
        rest = text[i:]
        head = re.match(r"\s*(const\s*)?(:[^{;]*)?\{", rest)
        if not head:
            continue
        start = i + head.end()
        depth, j = 1, start
        while depth and j < len(text):
            depth += (text[j] == "{") - (text[j] == "}")
            j += 1
        return params, text[start:j - 1]
    raise SystemExit(f"no definition of {name}")


def used_parameters(params: str, body: str) -> int:
    names = [re.findall(r"[A-Za-z_]\w*", p.split("=")[0])[-1:] for p in params.split(",") if p.strip() not in ("", "void")]
    words = set(re.findall(r"[A-Za-z_]\w*", re.sub(r"//[^\n]*|/\*.*?\*/", " ", body, flags=re.S)))
    return sum(1 for n in names if n and n[0] in words)


def describe(own: int) -> str:
    if own <= TINY:
        return "tiny: always expands and costs nothing"
    if own <= PLAIN_CAP:
        return f"within the plain /Ob2 cap ({PLAIN_CAP}); costs {own} of the caller's pool when it expands"
    return f"over the plain cap ({PLAIN_CAP}): expands only if declared inline; costs {own}"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("src", type=Path)
    ap.add_argument("name")
    ap.add_argument("--member", action="store_true")
    ap.add_argument("--void", action="store_true")
    ap.add_argument("--fields", default="", help="comma-separated data members the body reads without this->")
    ap.add_argument("--with", dest="headers", action="append", default=[], type=Path,
                    help="a header whose classes, constructors and arrays the body uses (repeatable)")
    a = ap.parse_args()
    own_text = a.src.read_text(errors="replace")
    params, body = find_body(own_text, a.name)
    text = "\n".join([own_text] + [h.read_text(errors="replace") for h in a.headers])
    types = set(re.findall(r"\b(?:class|struct)\s+([A-Za-z_]\w*)", text))
    arrays = set(re.findall(r"\b([A-Za-z_]\w*)\s*\[[^\]]*\]\s*[;=]", text))
    dtors = set(re.findall(r"~\s*([A-Za-z_]\w*)\s*\(", text))
    ctors = {t for t in types if re.search(r"(?:\b" + t + r"\s*::\s*|[;{}]\s*(?:inline\s+)?)" + t + r"\s*\(", text)}
    fields = {f for f in a.fields.split(",") if f}
    refs, classes = parameter_names(params, types)
    head = re.search(r"([A-Za-z_]\w*)\s*([*&]?)\s*(?:[A-Za-z_]\w*::)*" + re.escape(a.name.split("::")[-1]) + r"\s*\(", own_text)
    returns_class = bool(head and head[1] in types and not head[2])
    try:
        own = own_size(body, used_parameters(params, body), a.void, a.member or bool(fields), types=types,
                       arrays=arrays, dtors=dtors, fields=fields, refs=refs, class_vars=classes, ctors=ctors,
                       returns_class=returns_class)
    except (ValueError, IndexError) as err:
        raise SystemExit(f"{a.name}: cannot read the body: {err}")
    print(f"{a.name}: own size about {own} nodes; {describe(own)}")


if __name__ == "__main__":
    sys.exit(main())
