"""Compile a source file and compare its annotated functions with gamemd.exe.

    uv run tools/check.py src/rawfile.cpp            # every annotated function in the file
    uv run tools/check.py src/rawfile.cpp 0x65CF00   # one of them
    uv run tools/check.py work.cpp --overlay hdrs/    # headers in hdrs/ override include/
    uv run tools/check.py work.cpp 0x65CF00 --score   # also print the normalised score

A function is tied to its address by a marker on the line before its definition, in
reccmp's annotation format (module GAMEMD):

    // FUNCTION: GAMEMD 0x0065CF00
    int RawFileClass::Seek(int pos, int dir)

A function with no definition in the file (a header inline the object emits out of line, a
template instance, a compiler-generated destructor or initialiser) is named on the comment
line after its marker: a qualified name, or an exact decorated symbol, which starts with `?`
or carries the SYMBOL modifier:

    // FUNCTION: GAMEMD 0x005FE020
    // XSurface::XSurface
    // TEMPLATE: GAMEMD 0x0063E540
    // ?Add@?$DynamicVectorClass@H@@QAE_NABH@Z
    // SYNTHETIC: GAMEMD 0x0048E050 SYMBOL
    // _$E12

An .asm file is assembled with MASM instead, and must be a file of Westwood's TibSun
archive copied unchanged but for its markers, `; FUNCTION: GAMEMD 0x007C5DB0` on the line before
a PROC (the PROC's name is the function's; a name starting with `?` is an exact symbol).

An .asm file under src/ra2asm/ is the exception: a routine the original wrote in assembly
that no source release contains, rebuilt from the exe. It is assembled as it is, carries
`; RECONSTRUCTED: GAMEMD 0x...` markers instead, and never prints MATCH: where a function
would match it prints RECONSTRUCTED. A PROC with no marker of its own (the original gives it
no separate start) is checked as part of the marked routine before it.

A function MATCHES when it is as long as the original (data/functions.csv), every byte
the compiler emits is identical, and every field the linker fills in points at the
right target:
  - a jump or table inside the function: the same place in the original;
  - a string literal or constant the file defines: the original's target holds the
    same bytes;
  - a function annotated in the same file: its annotated address;
  - any other function the file compiles: not an address the file ties to another one;
  - any other name: its address in data/symbols.csv, or in another annotated file.
A name with no known address is reported as unverified, not as a mismatch.
The target is retail 1.001: bytes a Steam or First Decade exe changed after linking are
first put back from data/exe_patches.csv.

Labels are also checked against the exe's RTTI. A member of a template instance that stores
a vftable the RTTI names for another class does not match. A function the exe's vtables
hold must be held there for a class whose vftable holds it in our object (or, with none
here, the class of a virtual symbol); a template instance's label naming another class
fails like a double claim. Either finding for any other function is printed as a warning.

For a partial function the normalized diff labels jumps by their aligned retail
destination and direct calls by address or known symbol. An unresolved external
call is identified by its COFF symbol. Data addresses are masked; stack displacements
remain visible. --score also compares instructions with stack displacements masked.
--summary adds a completion record after all targets have been checked.
"""

import contextlib
import csv
import difflib
from functools import cached_property, lru_cache
import hashlib
import io
import os
import re
import shutil
import struct
import subprocess
import sys
import traceback
from dataclasses import dataclass, field
from pathlib import Path

import capstone
import pefile

sys.path.insert(0, str(Path(__file__).resolve().parent))
from coff import REL_DIR32, REL_REL32, STORAGE_EXTERNAL, STORAGE_LABEL, STORAGE_STATIC, CoffObject  # noqa: E402
from exebuild import build_of, restore  # noqa: E402
from rtti import VIRTUAL_CODES, Rtti, vftable_type  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
FLAGS = ["/c", "/O2", "/Ob2", "/Gr", "/GR", "/MT", "/DWIN32", "/DNDEBUG"]
ANNOTATION = re.compile(r"^\s*//\s*(?:FUNCTION|TEMPLATE|SYNTHETIC|LIBRARY):\s*GAMEMD\s+(0x[0-9A-Fa-f]+)"
                        r"((?:\s+(?:FOLDED|SYMBOL))*)\s*$")
ASM_ANNOTATION = re.compile(r"^\s*;\s*FUNCTION:\s*GAMEMD\s+(0x[0-9A-Fa-f]+)\s*$")
RECONSTRUCTED_ANNOTATION = re.compile(r"^\s*;\s*RECONSTRUCTED:\s*GAMEMD\s+(0x[0-9A-Fa-f]+)\s*$")
# The name comment after a marker: one token, a qualified name or a decorated symbol.
NAME_COMMENT = re.compile(r"^\s*//\s*([^\s:][^\s]*(?:::[^\s]+)*|(?:[\w?$@]+::)*operator\s*\S+)\s*$")
PROC = re.compile(r"^\s*([\w?$@]+)\s+PROC\b", re.I | re.M)
ASM_FLAGS = ["/c", "/coff", "/Cx"]
FORBIDDEN = re.compile(r"\b(__asm|_asm|__emit|_emit)\b|#\s*pragma\s+(optimize|code_seg)")
PADDING = (0x90, 0xCC)
# MASM's ALIGN filler in code: 7-byte lea esp,[esp+0] while they fit, then one of these.
MASM_FILL = (b"", b"\x90", b"\x8b\xff", b"\x8d\x49\x00", b"\x8d\x64\x24\x00",
             b"\x05\x00\x00\x00\x00", b"\x8d\x9b\x00\x00\x00\x00")
TIBSUN = ROOT / "reference/tibsun/code"
RA2ASM = ROOT / "src/ra2asm"
APPROVED = ROOT / "data/reconstructed.csv"


class Original:
    def __init__(self, path: Path = ROOT / "orig/gamemd.exe"):
        data = path.read_bytes()
        build = build_of(data)
        self.pe = pefile.PE(data=data, fast_load=True)
        self._imports = None
        self._rtti = None
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.end = self.base + self.pe.OPTIONAL_HEADER.SizeOfImage
        self.image = self.pe.get_memory_mapped_image()
        self.sizes = {}
        with (ROOT / "data/functions.csv").open() as f:
            for r in csv.DictReader(f):
                self.sizes[int(r["address"], 16)] = int(r["size"])
        img = bytearray(self.image)
        restore(img, self.base, build)
        self.image = bytes(img)

    @cached_property
    def decorated_addresses(self):
        return decorated_addresses()

    def imports(self) -> dict[str, int]:
        """Import-table slot address of each imported function, by name."""
        if self._imports is not None:
            return self._imports
        self.pe.parse_data_directories(directories=[
            pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        self._imports = {imp.name.decode(): imp.address
                         for dll in self.pe.DIRECTORY_ENTRY_IMPORT for imp in dll.imports if imp.name}
        return self._imports

    def rtti(self) -> Rtti:
        """The exe's vtables, by the classes their RTTI names."""
        if self._rtti is None:
            self._rtti = Rtti(self, None)
        return self._rtti

    def read(self, va: int, size: int) -> bytes:
        return self.image[va - self.base:va - self.base + size]

    def u32(self, va: int) -> int:
        return struct.unpack_from("<I", self.image, va - self.base)[0]


ASM_START = re.compile(r"\b(__asm|_asm)\b")
_archive_text: str | None = None


def normalised(text: str) -> str:
    """Code with comments removed and every run of whitespace made one space."""
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r"//[^\n]*", " ", text)
    return re.sub(r"\s+", " ", text).strip()


def archive_text() -> str:
    global _archive_text
    if _archive_text is None:
        files = sorted(TIBSUN.glob("*.cpp")) + sorted(TIBSUN.glob("*.h")) if TIBSUN.exists() else []
        _archive_text = "\n".join(normalised(f.read_text(errors="replace")) for f in files)
    return _archive_text


def asm_blocks(text: str) -> list[tuple[int, int]]:
    """Spans of each `_asm { ... }` block, or of a one-line `_asm` statement."""
    spans, pos = [], 0
    while m := ASM_START.search(text, pos):
        i = m.end()
        while i < len(text) and text[i] in " \t":
            i += 1
        if i < len(text) and text[i] == "{":
            depth, j = 0, i
            while j < len(text):
                depth += {"{": 1, "}": -1}.get(text[j], 0)
                j += 1
                if depth == 0:
                    break
        else:
            j = text.find("\n", i)
            j = len(text) if j < 0 else j
        spans.append((m.start(), j))
        pos = j
    return spans


def without_archived_asm(text: str) -> str:
    """The source minus every asm block found unchanged in Westwood's TibSun archive, which
    is the original's own code; asm written or altered here stays and is refused."""
    archive, out, last = None, [], 0
    for start, end in asm_blocks(text):
        archive = archive or archive_text()
        block = normalised(text[start:end])
        if block and block in archive:
            out.append(text[last:start])
            last = end
    out.append(text[last:])
    return "".join(out)


def unmarked(text: str) -> str:
    """Assembly source with its marker lines removed, LF line endings and none at the end."""
    lines = text.replace("\r\n", "\n").splitlines(keepends=True)
    return "".join(line for line in lines if not ASM_ANNOTATION.match(line)).rstrip("\n")


def archived_asm(src: Path) -> Path | None:
    """The TibSun archive's .asm file that `src`, markers aside, copies byte for byte."""
    text = unmarked(src.read_text(encoding="latin-1"))
    for f in sorted(TIBSUN.rglob("*.asm")) if TIBSUN.exists() else []:
        if unmarked(f.read_text(encoding="latin-1")) == text:
            return f
    return None


def is_asm(src: Path) -> bool:
    return src.suffix.lower() == ".asm"


def approved_reconstructions() -> set[int]:
    """Addresses the maintainer approved for reconstruction (data/reconstructed.csv)."""
    if not APPROVED.exists():
        return set()
    return {int(r["address"], 16) for r in csv.DictReader(APPROVED.open())}


def is_reconstructed(src: Path) -> bool:
    """Whether `src` is assembly rebuilt from the exe (src/ra2asm/), not an archive copy."""
    return is_asm(src) and RA2ASM.resolve() in src.resolve().parents


def winpath(p: Path) -> str:
    """The path as the compiler sees it: the checkout is drive Y: (tools/wineenv.sh)."""
    p = p.resolve()
    if p == ROOT or ROOT in p.parents:
        return "Y:\\" + "\\".join(p.relative_to(ROOT).parts)
    return "Z:" + str(p).replace("/", "\\")


def annotations(src: Path) -> list[tuple[int, str]]:
    """(address, qualified name) for each annotated definition in a source file."""
    lines = src.read_text(errors="replace").splitlines()
    asm = is_asm(src)
    marker = RECONSTRUCTED_ANNOTATION if is_reconstructed(src) else ASM_ANNOTATION if asm else ANNOTATION
    out = []
    for i, line in enumerate(lines):
        m = marker.match(line)
        if not m:
            continue
        nxt = lines[i + 1] if i + 1 < len(lines) else ""
        named = None if asm or ANNOTATION.match(nxt) else NAME_COMMENT.match(nxt)
        if named:
            name = named.group(1).replace(" ", "")
            # An exact decorated symbol is marked with a leading "=".
            exact = (name.startswith("?") and "::" not in name) or "SYMBOL" in m.group(2)
            out.append((int(m.group(1), 16), "=" + name if exact else name))
            continue
        if asm:
            n = PROC.search("\n".join(lines[i + 1:i + 4]))
            name = n.group(1) if n else ""
            out.append((int(m.group(1), 16), "=" + name if name.startswith("?") else name))
            continue
        decl = " ".join(lines[i + 1:i + 4])
        n = re.search(r"((?:\w+::)*(?:operator\s*\S+?|~?\w+))\s*\(", decl)
        out.append((int(m.group(1), 16), n.group(1).replace(" ", "") if n else ""))
    return out


def decorated_addresses() -> dict[str, set[int]]:
    """Decorated symbol -> address, from data/progress.csv and data/names.csv."""
    out = {}
    for path in (ROOT / "data/progress.csv", ROOT / "data/names.csv"):
        if path.exists():
            with path.open() as f:
                for r in csv.DictReader(f):
                    # Initialiser and static-guard names are local to their own source file.
                    if r.get("symbol") and not re.match(r"^_?\$[ES]\d|^\?\$S\d", r["symbol"]):
                        out.setdefault(r["symbol"], set()).add(int(r["address"], 16))
    return out


def known_decorated(addresses=None) -> dict[str, int]:
    """Only symbols with one proven global address can bind an external reference."""
    if addresses is None:
        addresses = decorated_addresses()
    return {name: next(iter(values)) for name, values in addresses.items() if len(values) == 1}


# A names.csv symbol "src/<file>::<symbol>" binds an object only that source file defines.
SCOPED = re.compile(r"^(src/[^:]+)::(.+)$")


# VC6 includes a header path and a build-specific number in an unnamed namespace.
# Keep the variable's type and require an explicit names.csv row for this TU.
UNNAMED_DATA = re.compile(r"^(\?[\w$]+)@\?%[^@]+?\.[a-zA-Z]+[0-9]+(@@3.+)$")


# The ordinal changes with declaration order. Keep the complete lexical scope and type.
LOCAL_GUARD = re.compile(r"_\?\$S\d+(@\?(?:[0-9]|[A-P]+@)\?\?.+@4EA)")


def scoped_bindings(known: dict[str, int], src: Path, symbols=()) -> dict[str, int]:
    """The bindings `src` sees: every unscoped one, and its own scoped ones by bare symbol."""
    try:
        tu = src.resolve().relative_to(ROOT).as_posix()
    except ValueError:
        tu = None
    out, own = {}, {}
    for key, address in known.items():
        m = SCOPED.match(key)
        if not m:
            out[key] = address
        elif m.group(1) == tu:
            own[m.group(2)] = address
    out.update(own)
    guards = {}
    for name, address in own.items():
        match = LOCAL_GUARD.fullmatch(name)
        if match:
            guards.setdefault("<guard>" + match[1], set()).add(address)
    for key, addresses in guards.items():
        if key in own:
            addresses.add(own[key])
        if len(addresses) == 1:
            out[key] = next(iter(addresses))
        else:
            out.pop(key, None)
    aliases = {}
    for symbol in symbols:
        match = UNNAMED_DATA.fullmatch(symbol.name)
        if match and symbol.section > 0 and symbol.storage == STORAGE_EXTERNAL:
            key = match[1] + "@<unnamed>" + match[2]
            if key in own:
                aliases.setdefault(key, set()).add(symbol.name)
    for key, candidates in aliases.items():
        if len(candidates) == 1:
            out.setdefault(next(iter(candidates)), own[key])
    return out


def known_names() -> dict[str, int]:
    """Qualified name -> address, from Westwood's proven names, YRpp and the CRT."""
    names = {}
    # Westwood's names, proven by matches, before YRpp's.
    with (ROOT / "data/names.csv").open() as f:
        for r in csv.DictReader(f):
            if not SCOPED.match(r.get("symbol") or ""):
                names.setdefault(r["name"], int(r["address"], 16))
    with (ROOT / "data/symbols.csv").open() as f:
        for r in csv.DictReader(f):
            names.setdefault(r["name"], int(r["address"], 16))
    with (ROOT / "data/library.csv").open() as f:
        for r in csv.DictReader(f):
            names.setdefault(qualified(r["symbol"]), int(r["address"], 16))
    return names


@lru_cache(maxsize=32768)
def qualified(sym: str) -> str:
    """Enough undecoration to look a symbol up by name: '?Seek@RawFileClass@@...' -> 'RawFileClass::Seek'."""
    if sym.startswith(("??0", "??1")):
        scopes = sym[3:].split("@@", 1)[0].split("@")
        return "::".join(reversed(scopes)) + "::" + ("~" if sym[2] == "1" else "") + scopes[0]
    if sym.startswith("??"):
        return sym
    if sym.startswith("?"):
        parts = sym[1:].split("@@", 1)[0].split("@")
        return "::".join(reversed(parts[1:])) + ("::" if len(parts) > 1 else "") + parts[0]
    # A C symbol carries one prefix character: _toupper is toupper, __toupper is _toupper.
    return (sym[1:] if sym[:1] in ("_", "@") else sym).split("@", 1)[0]


def prepare_headers(overlay: Path | None) -> Path:
    """One directory of headers for this run: the TibSun archive's, include/ over them,
    then `overlay`'s. One directory, because a quoted #include searches the including
    file's own first; one per run, so parallel checks never share it. Its name has a
    fixed length, since the paths the compiler sees can move its output."""
    if not TIBSUN.is_dir():
        raise SystemExit(f"{TIBSUN} is missing: run tools/setup_toolchain.sh")
    tag = hashlib.sha256(f"{os.getpid()} {overlay}".encode()).hexdigest()[:8]
    headers = ROOT / "build/hdr" / tag
    if headers.exists():
        shutil.rmtree(headers)
    for base in (TIBSUN, ROOT / "include", *([overlay] if overlay else [])):
        for h in base.rglob("*"):
            if h.is_file() and h.suffix.lower() in (".h", ".hh", ".hpp", ".inl"):
                dest = headers / h.relative_to(base)
                dest.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(h, dest)
    return headers


def compile_source(src: Path, overlay: Path | None = None, headers: Path | None = None,
                   out: Path | None = None, extra: tuple[str, ...] = (), *, flags=None) -> tuple[Path | None, str]:
    """Compile src to an object. `headers` is a directory prepare_headers already filled,
    which the caller keeps; `out` is the object's path; `extra` adds compiler options.
    An .asm file is assembled, only if it is a copy of an archive file."""
    if out is None:
        rel = src.resolve().relative_to(ROOT) if ROOT in src.resolve().parents else Path(src.name)
        out = ROOT / "build/obj" / rel.with_suffix(".obj")
    if is_asm(src):
        return assemble_source(src, out)
    text = src.read_text(errors="replace")
    bad = FORBIDDEN.search(without_archived_asm(text))
    if bad:
        return None, f"{src}: '{bad.group(0)}' is not allowed"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.unlink(missing_ok=True)
    own = headers is None
    if own:
        headers = prepare_headers(overlay)
    try:
        proc = run_compiler(headers, *extra, f"/Fo{winpath(out)}", winpath(src), flags=flags)
    finally:
        if own:
            shutil.rmtree(headers, ignore_errors=True)
    log = proc.stdout + proc.stderr
    return (out if proc.returncode == 0 and out.exists() else None), log


def table_data(obj):
    """One initialized data section with no code, fixups or linker directives."""
    sections = [s for s in obj.sections if s.data and not s.name.startswith(".debug$")]
    if len(sections) != 1 or any(s.relocs for s in obj.sections):
        return None
    section, = sections
    # Permit only ordinary read/write initialized data, apart from its alignment.
    if section.name != ".data" or (section.flags & ~0x00F00000) != 0xC0000040:
        return None
    if any(s.data and (s.is_code or s.flags & 0x20000000) for s in obj.sections):
        return None
    labels = {}
    for sym in obj.symbols:
        if sym.storage == STORAGE_EXTERNAL:
            if (sym.section != section.number or sym.type or sym.value >= len(section.data)
                    or sym.name in labels):
                return None
            labels[sym.name] = sym.value
    return (section.data, labels) if labels else None


def preserves_tables(archive, candidate):
    """Allow storage around an intact archive contribution, never between its tables."""
    original, extended = table_data(archive), table_data(candidate)
    if not original or not extended:
        return False
    data, labels = original
    body, symbols = extended
    if not labels.keys() <= symbols.keys():
        return False
    shifts = {symbols[name] - offset for name, offset in labels.items()}
    if len(shifts) != 1:
        return False
    start, = shifts
    end = start + len(data)
    extra = {symbols[name] for name in symbols.keys() - labels.keys()}
    # Each added range must start at a public label for the source-data comparison.
    return (start >= 0 and body[start:end] == data
            and (start == 0 or 0 in extra) and (end == len(body) or end in extra)
            and not any(start <= offset < end for offset in extra))


def assemble_source(src: Path, out: Path) -> tuple[Path | None, str]:
    """Assemble archive copies, approved reconstructions and data-only table modules."""
    if src.resolve().parent == ROOT / "src/asmdata":
        archive = TIBSUN / src.name
        if not archive.is_file():
            return None, f"{src}: missing archive table module {archive}"
        obj, log = run_assembler(archive, out)
        if obj is None:
            return None, log
        original = CoffObject(obj.read_bytes())
        obj, log = run_assembler(src, out)
        if obj is not None and not preserves_tables(original, CoffObject(obj.read_bytes())):
            out.unlink()
            return None, f"{src}: expected only data preserving the archive tables and labels"
        return obj, log
    if is_reconstructed(src):
        text = src.read_text(encoding="latin-1")
        if any(ASM_ANNOTATION.match(line) for line in text.splitlines()):
            return None, f"{src}: a reconstruction is marked RECONSTRUCTED, never FUNCTION"
        source = src
    else:
        source = archived_asm(src)
        if source is None:
            return None, f"{src}: not a copy of an .asm file in {TIBSUN.relative_to(ROOT)}"
    return run_assembler(source, out)


def run_assembler(source: Path, out: Path) -> tuple[Path | None, str]:
    out.parent.mkdir(parents=True, exist_ok=True)
    out.unlink(missing_ok=True)
    # Assemble an archive copy beside the pinned archive's .inc files (the SOS codec tables).
    cmd = [str(ROOT / "tools/wml"), *ASM_FLAGS, f"/Fo{winpath(out)}", winpath(source)]
    proc = subprocess.run(cmd, capture_output=True, text=True, cwd=source.parent)
    log = proc.stdout + proc.stderr
    return (out if proc.returncode == 0 and out.exists() else None), log


def run_compiler(headers: Path, *args: str, flags=None) -> subprocess.CompletedProcess:
    """The original compiler with the fixed flags and `headers` (from prepare_headers)."""
    extra = [f"/I{winpath(headers / 'vqalib')}"] if (headers / "vqalib").is_dir() else []
    cmd = [str(ROOT / "tools/wcl"), *(FLAGS if flags is None else flags), f"/I{winpath(headers)}", *extra, *args]
    return subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT)


@dataclass
class Result:
    address: int
    name: str
    size: int
    ours: int
    bytes_match: bool
    symbol: str = ""
    refs: list[str] = field(default_factory=list)
    warnings: list[str] = field(default_factory=list)
    mismatched_refs: int = 0
    unverified: int = 0
    ratio: float = 0.0
    norm_ratio: float = 0.0
    diff: list[str] = field(default_factory=list)
    proven: list[str] = field(default_factory=list)

    @property
    def matched(self) -> bool:
        return self.bytes_match and self.mismatched_refs == 0


def disasm(code: bytes, va: int) -> list[str]:
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    return [f"{ins.mnemonic} {ins.op_str}".strip() for ins in md.disasm(code, va)]


def encoding_diff(theirs: bytes, ours: bytes, va: int, masked: set[int]) -> list[str]:
    """The instructions that read the same but are encoded differently, as hex."""
    def hex_bytes(data, offset):
        return "".join("??" if offset + i in masked else f"{b:02x}" for i, b in enumerate(data))

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    lines = []
    for x, y in zip(md.disasm(theirs, va), md.disasm(ours, va)):
        # Ignore linker fields within corresponding instructions, even if the instructions moved.
        offset = y.address - va
        old = hex_bytes(x.bytes, offset)
        new = hex_bytes(y.bytes, offset)
        if old != new:
            lines.append(f"0x{x.address:08X} {x.mnemonic} {x.op_str}: original {old}, ours {new}")
    return lines


HEX = re.compile(r"0x[0-9a-f]+")
ESP_SLOT = re.compile(r"\[esp(?: [+-] (?:0x[0-9a-f]+|\d+))?\]")
EBP_SLOT = re.compile(r"\[ebp(?: [+-] (?:0x[0-9a-f]+|\d+))?\]")
EBP_LOCAL = re.compile(r"\[ebp - (?:0x[0-9a-f]+|\d+)\]")


def mask_addresses(listing: list[str], lo: int, hi: int, image: tuple[int, int]) -> list[str]:
    """The listing with targets inside [lo, hi) as <local> and other image addresses as <addr>."""
    def sub(m):
        v = int(m.group(), 16)
        if lo <= v < hi:
            return "<local>"
        return "<addr>" if image[0] <= v < image[1] else m.group()
    return [HEX.sub(sub, line) for line in listing]


def mask_stack(listing: list[str]) -> list[str]:
    """The listing with stack-slot displacements masked; [ebp+N] only under a frame."""
    frame = listing[:2] == ["push ebp", "mov ebp, esp"]
    ebp = EBP_SLOT if frame else EBP_LOCAL
    return [ebp.sub("[ebp+N]", ESP_SLOT.sub("[esp+N]", line)) for line in listing]


def placeholder_linked(orig: Original, obj: CoffObject, sec, start: int, ours: bytes, address: int,
                       size: int) -> bytes:
    """Our bytes with each linker-filled field pointing where its own target would land:
    a label in this section at its place relative to `address`, anything else at an
    address in the image outside the function."""
    placeholder = orig.base + 0x1000
    if address <= placeholder < address + max(size, len(ours)):
        placeholder = orig.end - 0x10
    out = bytearray(ours)
    for r in sec.relocs:
        off = r.offset - start
        if r.type not in (REL_DIR32, REL_REL32) or not 0 <= off <= len(out) - 4:
            continue
        addend = struct.unpack_from("<i", out, off)[0]
        target = obj.by_index[r.symbol]
        dest = address - start + target.value if target.section == sec.number else placeholder
        if r.type == REL_DIR32:
            struct.pack_into("<I", out, off, (dest + addend) & 0xFFFFFFFF)
        elif r.type == REL_REL32:
            struct.pack_into("<I", out, off, (dest + addend - (address + off + 4)) & 0xFFFFFFFF)
    return bytes(out)


DIRECT = re.compile(r"(?P<op>call|j[a-z]+|loop[a-z]*) (?P<target>0x[0-9a-f]+)$")


def aligned_listings(orig: Original, obj: CoffObject, sec, start: int, ours: bytes, address: int,
                     theirs: bytes, local=None, names=None) -> tuple[list[str], list[str]]:
    """Align instructions first; label direct edges by their destinations in that alignment."""
    linked = placeholder_linked(orig, obj, sec, start, ours, address, len(theirs))
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    insns = [list(md.disasm(code, address)) for code in (theirs, linked)]
    text = [[f"{i.mnemonic} {i.op_str}".strip() for i in side] for side in insns]
    lists = [mask_addresses(lines, address, address + len(code), (orig.base, orig.end))
             for lines, code in zip(text, (theirs, ours))]
    # Use retail instruction addresses as shared labels, never candidate offsets.
    # An unaligned or mid-instruction destination has no proven counterpart.
    ids = [{i.address: f"retail:0x{i.address:08X}" for i in insns[0]}, {}]
    forward = difflib.SequenceMatcher(None, *lists, autojunk=False).get_matching_blocks()
    # Runs of identical instructions can match on either side of an insertion.
    # Only assign a shared destination when alignment in both directions agrees.
    reverse = {}
    shifted = lists[0] != lists[1]
    if shifted:
        backward = difflib.SequenceMatcher(None, lists[0][::-1], lists[1][::-1], autojunk=False)
        for a, b, n in backward.get_matching_blocks():
            for k in range(n):
                reverse[len(lists[1]) - 1 - b - k] = len(lists[0]) - 1 - a - k
    for a, b, n in forward:
        for k in range(n):
            here = insns[1][b + k].address
            if shifted and reverse.get(b + k) != a + k:
                ids[1][here] = f"ambiguous-ours:0x{here:08X}"
            else:
                ids[1][here] = ids[0][insns[0][a + k].address]

    # Use the same unambiguous name evidence as the checker. Cache per symbol:
    # one large function may call the same CRT or parser helper hundreds of times.
    relocs = {r.offset - start: r for r in sec.relocs if r.type == REL_REL32}
    show_callees = local is not None or names is not None
    local, names = local or {}, names or {}
    labels_by_dest, resolved = {}, {}
    for side, code in enumerate((theirs, ours)):
        for n, (line, ins) in enumerate(zip(text[side], insns[side])):
            m = DIRECT.fullmatch(line)
            if not m:
                continue
            op, dest = m[1], int(m[2], 16)
            off = ins.address - address + ins.size - 4
            ref = relocs.get(off) if side and ins.size >= 5 else None
            if ref is not None:
                target = obj.by_index[ref.symbol]
                if target.section != sec.number:
                    if not show_callees:
                        lists[side][n] = f"{op} <addr>"
                        continue
                    if target.name not in resolved:
                        known = local.get(target.name)
                        name = qualified(target.name)
                        if known is None and name in names and not overloaded(target.name, local, function_symbols(obj)):
                            known = names[name]
                        resolved[target.name] = known
                    known = resolved[target.name]
                    if not isinstance(known, int):
                        lists[side][n] = f"{op} <unresolved:{target.name}>"
                        continue
                    dest = (known + struct.unpack_from("<i", ours, off)[0]) & 0xFFFFFFFF
                    labels_by_dest.setdefault(dest, set()).add(target.name)
            if address <= dest < address + len(code):
                tag = ids[side].get(dest, f"unaligned-{'ours' if side else 'retail'}:0x{dest:08X}")
                lists[side][n] = f"{op} <{tag}>"
            else:
                lists[side][n] = f"{op} 0x{dest:08X}" if show_callees else f"{op} <addr>"
    for side in lists:
        for n, line in enumerate(side):
            m = DIRECT.fullmatch(line.lower())
            if m and (labels := labels_by_dest.get(int(m[2], 16))):
                side[n] += " (" + ", ".join(sorted(labels)) + ")"
    return lists[0], lists[1]


def normalised_listings(orig, obj, sec, start, ours, address, theirs, stack=True, local=None, names=None):
    a, b = aligned_listings(orig, obj, sec, start, ours, address, theirs, local, names)
    return (mask_stack(a), mask_stack(b)) if stack else (a, b)


def similarity(a: list[str], b: list[str]) -> float:
    return difflib.SequenceMatcher(None, a, b, autojunk=False).ratio()


def compare(orig: Original, obj: CoffObject, raw: bytes, address: int, name: str,
            names: dict[str, int], local: dict[str, int], score: bool = False,
            prefer: dict[str, int] | None = None, taken: set[str] = frozenset()) -> Result:
    """The best result among the compiled functions the name could be: overloads share one.
    `local` maps decorated symbols to addresses; `names` maps undecorated names. `score`
    fills in the normalised similarity too. Among equally good results, a symbol `prefer`
    ties to this address wins, then one not in `taken`: byte-identical overloads differ."""
    picks = candidates(obj, name)
    if not picks:
        cands = ", ".join(f[0].name for f in obj.functions())
        raise SystemExit(f"{name.lstrip('=')}: no compiled function has this name ({cands})")
    if len(picks) == 1:
        return compare_one(orig, obj, raw, address, name, names, local, picks[0], score)

    # Visit overloads in the original tie-break order. Every exact match has
    # the same byte score, so a later comparison cannot displace the first.
    prefer = prefer or {}
    picks.sort(key=lambda p: (prefer.get(p[0].name) == address, p[0].name not in taken), reverse=True)
    partials = []
    for pick in picks:
        result = compare_one(orig, obj, raw, address, name, names, local, pick, score)
        if result.matched:
            return result
        partials.append(result)
    return max(partials, key=lambda r: (r.bytes_match, r.ratio))


def symbol_matcher(name: str):
    """Match exact symbols and whole C names while allowing C++ overloads."""
    if name.startswith("="):
        exact = name[1:]
        return lambda symbol: symbol == exact
    prefixes = mangled(name)

    def matches(symbol):
        # The cdecl prefix "_Open" also starts "_OpenFile". Keep the historical
        # unnamed-marker fallback, which selects by bytes among C symbols.
        return symbol.startswith(prefixes) and (
            not name or symbol.startswith("?") or qualified(symbol) == name)

    return matches


def candidates(obj: CoffObject, name: str) -> list:
    """The compiled functions an annotation's name can identify."""
    matches = symbol_matcher(name)
    return [f for f in obj.functions() if matches(f[0].name)]


def masm_fill(n: int) -> bytes:
    return b"\x8d\xa4\x24\x00\x00\x00\x00" * (n // 7) + MASM_FILL[n % 7]


def asm_object_starts() -> dict[str, list[str]]:
    """{source: routines the original assembled as the first of a new object}, from
    data/asm_objects.csv: the archive keeps them in one file with the routines before."""
    with open(ROOT / "data/asm_objects.csv", newline="") as f:
        starts = {}
        for row in csv.DictReader(f):
            starts.setdefault(row["source"], []).append(row["symbol"])
        return starts


def function_bytes(pick):
    _, sec, start, end = pick
    masked = set()
    for r in sec.relocs:
        # IMAGE_REL_I386_ABSOLUTE is a no-op. Every masked field must be
        # checked by ref_checks, which only understands complete 32-bit fields.
        if r.type == 0 or not start <= r.offset < end:
            continue
        off = r.offset - start
        if r.type not in (REL_DIR32, REL_REL32):
            raise ValueError(f"Unchecked relocation: unsupported code relocation 0x{r.type:X} at +0x{off:X}")
        if r.offset + 4 > end:
            raise ValueError(f"relocation at +0x{off:X} extends past function end")
        masked.update(range(off, off + 4))
    ours = sec.data[start:end]
    if end in sec.object_starts:
        fill = max((n for n in range(1, 64) if ours.endswith(masm_fill(n))), default=0)
        if not masked & set(range(len(ours) - fill, len(ours))):
            ours = ours[:len(ours) - fill]
    while ours and ours[-1] in PADDING and len(ours) - 1 not in masked:
        ours = ours[:-1]
    return ours, masked


def compare_one(orig, obj, raw, address, name, names, local, pick, score=False) -> Result:
    sym, sec, start, end = pick
    size = orig.sizes.get(address)
    if size is None:
        raise SystemExit(f"0x{address:08X} is not a function start in data/functions.csv")
    try:
        ours, masked = function_bytes(pick)
    except ValueError as error:
        return Result(address, name, size, end - start, False, sym.name, diff=[str(error)])
    theirs = orig.read(address, size)
    same = len(ours) == len(theirs) == size and all(
        k in masked or a == b for k, (a, b) in enumerate(zip(ours, theirs)))
    res = Result(address, name, size, len(ours), same, sym.name)

    # Field offsets line up with the original's only when the bytes do.
    for ref in ref_checks(orig, obj, raw, pick, ours, theirs, address, names, local) if same else []:
        body = vftable_type(ref.target.name)
        exe_class = orig.rtti().type_of_vtable(ref.got) if body else None
        if exe_class and exe_class[4:] != body and (body.startswith("?$") or orig.rtti().type_of_body(body)):
            if body.startswith("?$") and template_member(sym.name):
                ref.status = "mismatch"
            elif f"warning: stores the vftable of {exe_class}, not of .?AV{body}" not in res.warnings:
                res.warnings.append(f"warning: stores the vftable of {exe_class}, not of .?AV{body}")
        if ref.status == "ok":
            res.proven.append(f"{ref.offset:X}/{ref.type:X}/{ref.addend}/{ref.got:X}")
        if ref.status == "mismatch":
            res.mismatched_refs += 1
        if ref.status == "unverified":
            res.unverified += 1
        if ref.status != "ok":
            res.refs.append(f"  +0x{ref.offset:X} {qualified(ref.target.name)}: original 0x{ref.got:08X}"
                            + (f", expected 0x{ref.want:08X}" if ref.want is not None else "")
                            + (f", the vftable of {exe_class}" if exe_class else "")
                            + f" [{ref.status}]")

    if not res.matched:
        # Keep the historical raw score used to rank overloads.
        shown = bytearray(ours)
        for k in masked:
            if k < len(shown) and k < len(theirs):
                shown[k] = theirs[k]
        a = disasm(theirs, address)
        b = disasm(bytes(shown), address)
        res.ratio = similarity(a, b)
        if masked or score:
            left, right = normalised_listings(orig, obj, sec, start, ours, address, theirs, stack=False, local=local, names=names)
            if score:
                res.norm_ratio = similarity(mask_stack(left), mask_stack(right))
            a, b = left, right
        for line in difflib.unified_diff(a, b, "original", "ours", n=int(os.environ.get("CHECK_CTX", "2")), lineterm=""):
            res.diff.append(line)
        if a == b:
            res.diff += encoding_diff(theirs, ours, address, masked)
    else:
        res.norm_ratio = 1.0
    return res


@dataclass
class RefCheck:
    offset: int
    type: int
    addend: int
    target: object
    got: int
    status: str
    want: int | None


def exception_scope(obj, target, pick, address):
    """Reconstruct one x86 SEH scope record from its two function-local labels."""
    if target.storage != STORAGE_STATIC or target.section <= 0 or target.type:
        return None
    table = obj.sections[target.section - 1]
    # Without /Gy other constants and their relocations can precede the record.
    base = target.value
    if table.name != ".rdata" or table.data[base:base + 12] != b"\xff" * 4 + bytes(8):
        return None
    fields = [r for r in table.relocs if base <= r.offset < base + 12]
    if len(fields) != 2:
        return None
    _, section, start, end = pick
    words = [0xFFFFFFFF]
    for offset, reloc in zip((4, 8), sorted(fields, key=lambda r: r.offset)):
        if reloc.offset != base + offset or reloc.type != REL_DIR32:
            return None
        label = obj.by_index[reloc.symbol]
        if (label.storage != STORAGE_LABEL or label.section != section.number
                or not start <= label.value < end):
            return None
        words.append(address + label.value - start)
    return struct.pack("<III", *words)


def ref_checks(orig, obj, raw, pick, ours: bytes, theirs: bytes, address: int, names, local) -> list[RefCheck]:
    """Each DIR32 or REL32 field of the compiled function `pick` that lies inside the
    original's bytes: the target the original's field holds, and whether it is ours."""
    sym, sec, start, end = pick
    out = []
    for r in sec.relocs:
        if not start <= r.offset < end:
            continue
        off = r.offset - start
        if off + 4 > len(theirs):
            continue
        if r.type == REL_DIR32:
            linked = orig.u32(address + off)
        elif r.type == REL_REL32:
            linked = address + off + 4 + struct.unpack_from("<i", theirs, off)[0]
        else:
            continue
        target_sym = obj.by_index[r.symbol]
        addend = struct.unpack_from("<i", ours, off)[0] if off + 4 <= len(ours) else 0
        got = (linked - addend) & 0xFFFFFFFF
        status, want = check_ref(orig, obj, raw, target_sym, sec, start, address, got, names, local)
        if (status == "unverified" and r.type == REL_DIR32 and addend == 0
                and sym is not None and re.fullmatch(r"\$T\d+", target_sym.name)):
            expected = local.get("<seh>@" + sym.name)
            if expected is not None:
                scope = exception_scope(obj, target_sym, pick, address)
                if scope is not None:
                    want = expected
                    status = "ok" if got == want and orig.read(want, len(scope)) == scope else "mismatch"
        # VC6 references the x86 exception chain through the TEB, not a data VA.
        # Only bind a direct FS load/store of the undefined external at offset zero.
        if (status == "unverified" and r.type == REL_DIR32 and addend == 0
                and target_sym.name == "__except_list" and target_sym.section == 0
                and target_sym.storage == STORAGE_EXTERNAL and target_sym.value == 0
                and (ours[:off].endswith((b"\x64\xa1", b"\x64\xa3"))
                     or (off >= 3 and ours[off - 3:off - 1] in (b"\x64\x89", b"\x64\x8b")
                         and ours[off - 1] & 0xC7 == 0x05))):
            want = 0
            status = "ok" if got == want else "mismatch"
        if status == "unverified" and names and r.type == REL_DIR32:
            body = vftable_type(target_sym.name)
            offset = vftable_offset(obj, target_sym) if body else None
            if offset is not None:
                want = orig.rtti().unique_tables.get((body, offset))
            elif body and target_sym.name.endswith("@@6B@"):
                want = orig.rtti().unique_primary_tables.get(body)
            if body and want is not None:
                status = "ok" if got == want else "mismatch"
        out.append(RefCheck(off, r.type, addend, target_sym, got, status, want))
    return out


def vftable_offset(obj, target) -> int | None:
    """The subobject offset that the complete object locator before a vftable this object
    defines gives it; None where the object holds no locator there."""
    if target.section <= 0:
        return None
    for r in obj.sections[target.section - 1].relocs:
        if r.offset == target.value - 4 and r.type == REL_DIR32:
            col = obj.by_index[r.symbol]
            if col.name.startswith("??_R4") and col.section > 0:
                data = obj.sections[col.section - 1].data
                if col.value + 8 <= len(data):
                    return struct.unpack_from("<I", data, col.value + 4)[0]
    return None


def bind_static_guards(obj, local):
    """Bind unique VC6 guard bytes within this translation unit only."""
    candidates = {}
    anonymous = set()
    for sym in obj.symbols:
        if not sym.name.startswith(("_?$S", "_$S")):
            continue
        if sym.storage != STORAGE_STATIC or sym.section <= 0 or sym.type:
            continue
        section = obj.sections[sym.section - 1]
        if section.name != ".bss" or sym.value >= len(section.data):
            continue
        match = LOCAL_GUARD.fullmatch(sym.name)
        if match:
            candidates.setdefault("<guard>" + match[1], []).append(sym.name)
        elif re.fullmatch(r"_\$S\d+", sym.name):
            anonymous.add(sym.index)

    # Bare _$S numbers have no lexical scope. Require one guard in one
    # independently annotated initializer, even if VC6 renumbers both.
    if anonymous and any(key.startswith("<guard>@0x") for key in local):
        owners = {}
        for sym, section, start, end in obj.functions():
            refs = [r for r in section.relocs if start <= r.offset < end and r.symbol in anonymous]
            indices = {r.symbol for r in refs}
            owner = None
            if (len(indices) == 1 and re.fullmatch(r"_\$E\d+", sym.name)
                    and all(r.type == REL_DIR32 and section.data[r.offset:r.offset + 4] == bytes(4)
                            for r in refs)):
                owner = local.get(sym.name)
            for index in indices:
                owners.setdefault(index, []).append(owner)
        for index, addresses in owners.items():
            if len(addresses) == 1 and addresses[0] is not None:
                key = f"<guard>@0x{addresses[0]:08X}"
                candidates.setdefault(key, []).append(obj.by_index[index].name)
    for key, names in candidates.items():
        if len(names) == 1 and key in local:
            local.setdefault(names[0], local[key])


def bind_annotations(orig, obj, raw, src: Path) -> tuple[dict[str, int], list[str]]:
    """Decorated symbol -> address for every known match, with each annotated function of
    `src` bound to the compiled function its bytes pick; and a line per double claim."""
    local = scoped_bindings(known_decorated(orig.decorated_addresses), src, obj.symbols)
    known = dict(local)
    claimed: dict[str, int] = {}
    duplicates = []
    for address, name in annotations(src):
        picks = candidates(obj, name)
        if len(picks) == 1 and address in orig.sizes:
            # This pass only chooses the symbol. report() verifies it below.
            symbol = picks[0][0].name
        else:
            symbol = compare(orig, obj, raw, address, name, {}, {}, prefer=known, taken=set(claimed)).symbol
        if symbol in claimed and claimed[symbol] != address:
            duplicates.append(f"0x{address:08X} {name.lstrip('=') or symbol}: same compiled function as "
                              f"0x{claimed[symbol]:08X} ({symbol})")
        claimed[symbol] = address
        local[symbol] = address
    bind_static_guards(obj, local)
    return local, duplicates


def function_symbols(obj: CoffObject) -> set[str]:
    """Every function symbol the object defines or references."""
    if not hasattr(obj, "function_names"):
        obj.function_names = {s.name for s in obj.symbols if s.type == 0x20}
    return obj.function_names


def overloaded(sym: str, decorated, declared=()) -> bool:
    """Whether the undecorated name of `sym` is ambiguous: another overload of it is known
    by its decorated symbol, or is in `declared` too."""
    name = qualified(sym)
    return any(d != sym and qualified(d) == name for d in (*decorated, *declared))


class ReferenceNames(dict):
    """Name addresses and overloads for one fully bound object comparison."""

    def __init__(self, names, local, declared):
        super().__init__(names)
        self.overloads = {}
        for symbol in (*local, *declared):
            name = qualified(symbol)
            if name in names:
                previous = self.overloads.setdefault(name, symbol)
                if previous != symbol:
                    self.overloads[name] = None

    def ambiguous(self, symbol, name):
        return self.overloads.get(name, symbol) != symbol


def check_ref(orig, obj, raw, target, sec, start, address, got, names, local):
    """Whether a linker-filled field points where the original's does."""
    if target.section == sec.number:
        want = address - start + target.value
        return ("ok" if got == want else "mismatch"), want
    name = qualified(target.name)
    if target.name in local:
        want = local[target.name]
        return ("ok" if got == want else "mismatch"), want
    if target.section > 0 and target.type == 0x20 and got in bound_functions(obj, local):
        # The original's target is bound to a different function this object compiles.
        return "mismatch", None
    if names or local:
        candidates = orig.decorated_addresses.get(target.name, ())
        if len(candidates) > 1:
            # A call to one of these copies needs independent local binding evidence.
            return ("unverified" if got in candidates else "mismatch"), None
    if target.section > 0:
        tsec = obj.sections[target.section - 1]
        if not tsec.is_code:
            content = tsec.data[target.value:] if target.name.startswith(("??_C@", "__real@")) else b""
            if content:
                return ("ok" if orig.read(got, len(content)) == content else "mismatch"), None
    if target.name.startswith("__imp_"):
        # A DLL may export the decorated stdcall name (_BinkOpen@8) rather than the plain one.
        exported = target.name[len("__imp_"):]
        imported = exported.lstrip("_").split("@", 1)[0]
        want = orig.imports().get(imported, orig.imports().get(exported))
        if want is not None:
            return ("ok" if got == want else "mismatch"), want
    # A placeholder name carries its own address.
    placeholder = re.search(r"(?:^|::)(?:FUN|DAT)_([0-9A-Fa-f]{8})$", name)
    if placeholder:
        want = int(placeholder.group(1), 16)
        return ("ok" if got == want else "mismatch"), want
    if name in names:
        ambiguous = (names.ambiguous(target.name, name) if isinstance(names, ReferenceNames)
                     else overloaded(target.name, local, function_symbols(obj)))
        if not ambiguous:
            want = names[name]
            return ("ok" if got == want else "mismatch"), want
    return "unverified", None


def bound_functions(obj: CoffObject, local: dict[str, int]) -> dict[int, str]:
    """Address -> symbol for each function `obj` defines that `local` binds to an address."""
    cached = getattr(obj, "_bound_functions", None)
    if cached is not None and cached[0] is local and cached[1] == len(local):
        return cached[2]
    defined = {s.name for s in obj.symbols if s.section > 0 and s.type == 0x20}
    out = {address: name for name, address in local.items() if name in defined}
    obj._bound_functions = (local, len(local), out)
    return out


def template_member(symbol: str) -> bool:
    """Whether a decorated symbol is a member of a template instance."""
    if symbol.startswith(("??_G", "??_E")):
        return symbol[4:].startswith("?$")
    if symbol.startswith("??"):
        return symbol[3:].startswith("?$")
    return symbol.startswith("?") and "@" in symbol[1:] and symbol[symbol.index("@", 1) + 1:].startswith("?$")


def vftable_holders(obj: CoffObject) -> dict[str, set[str]]:
    """Function symbol -> the class bodies of the vftables in `obj` that hold it."""
    out: dict[str, set[str]] = {}
    by_section: dict[int, list] = {}
    for s in obj.symbols:
        by_section.setdefault(s.section, []).append(s)
    for number, defs in by_section.items():
        if number <= 0 or not any(vftable_type(s.name) for s in defs):
            continue
        sec = obj.sections[number - 1]
        defs.sort(key=lambda s: s.value)
        for k, s in enumerate(defs):
            body = vftable_type(s.name)
            if body is None:
                continue
            end = defs[k + 1].value if k + 1 < len(defs) else len(sec.data)
            for r in sec.relocs:
                if s.value <= r.offset < end:
                    out.setdefault(obj.by_index[r.symbol].name, set()).add(body)
    return out


def class_problem(rtti: Rtti, held: dict[str, set[str]], symbol: str, address: int) -> tuple[str, bool] | None:
    """Where the exe's vtables hold `address` for none of the classes `symbol` belongs to:
    what to print, and whether that is a failure rather than a warning."""
    theirs = set(rtti.slot_of.get(address, ()))
    if not theirs or address == rtti.purecall:
        return None
    bodies = held.get(symbol)
    if not bodies:
        name, access = rtti.class_of(symbol)
        if name is None or access not in VIRTUAL_CODES:
            return None
        bodies = {name[4:]}
    if any(rtti.type_of_body(b) in theirs for b in bodies):
        return None
    listed = sorted(theirs)
    exe = ", ".join(listed[:3]) + (f" and {len(listed) - 3} more" if len(listed) > 3 else "")
    ours = ", ".join(sorted(".?AV" + b for b in bodies))
    if any(b.startswith("?$") for b in bodies):
        return f"a slot of {exe} in the exe, not of {ours}", True
    known = any(rtti.type_of_body(b) for b in bodies)
    return f"warning: a slot of {exe} in the exe, not of {ours}" + ("" if known else ", which has no RTTI there"), False


OPERATORS = {"==": "8", "!=": "9", "=": "4", "[]": "A", "()": "R", "<": "M", ">": "O",
             "<=": "N", ">=": "P", "+": "H", "-": "G", "*": "D", "/": "K", "new": "2",
             "delete": "3", "->": "C", "+=": "Y", "-=": "Z"}


def mangled(name: str) -> tuple[str, ...]:
    if name.startswith("="):
        return (name[1:],)
    parts = name.split("::")
    last, scopes = parts[-1], parts[:-1]
    if last.startswith("operator"):
        rest = last[len("operator"):].strip()
        # A name after "operator" that is no operator symbol is a conversion operator (??B).
        code = OPERATORS.get(rest) or ("B" if rest[:1].isalpha() else None)
        return (f"??{code}{''.join(s + '@' for s in reversed(scopes))}@",) if code else (last,)
    if scopes and last == scopes[-1]:
        return (f"??0{last}@{''.join(s + '@' for s in reversed(scopes[:-1]))}@",)
    if last.startswith("~"):
        # The compiler also generates the scalar and vector deleting destructors from it.
        scope = "".join(s + "@" for s in reversed(scopes[:-1]))
        return tuple(f"{kind}{last[1:]}@{scope}@" for kind in ("??1", "??_G", "??_E"))
    scope = "".join(s + "@" for s in reversed(scopes))
    return (f"?{last}@{scope}@", f"_{last}@", f"@{last}@", f"_{last}")


def main() -> None:
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    argv = sys.argv[1:]
    overlay = None
    summary = "--summary" in argv
    if summary:
        argv.remove("--summary")
    score = "--score" in argv
    if score:
        argv.remove("--score")
    if "--overlay" in argv:
        k = argv.index("--overlay")
        overlay = Path(argv[k + 1]).resolve()
        del argv[k:k + 2]
    raise SystemExit(run(Path(argv[0]), {int(a, 16) for a in argv[1:]}, overlay, score, summary))


def run(src: Path, only=(), overlay: Path | None = None, score=False, summary=False,
        orig: Original | None = None, names=None, out: Path | None = None) -> int:
    """Check `src` (only the `only` addresses, if any) as the command line does, printing the
    same; `orig` and `names` can be loaded once for many runs, `out` is the object's path."""
    targets = [(a, n) for a, n in annotations(src) if not only or a in only]
    if not targets and (only or not summary or src.suffix != ".cpp"):
        raise SystemExit(f"{src}: no annotated functions to check")
    objpath, log = compile_source(src, overlay, out=out)
    if objpath is None:
        print(log)
        return 1
    return report(src, objpath.read_bytes(), Original() if orig is None else orig,
                  known_names() if names is None else names, targets, score, summary)


def output(src: Path, only=(), overlay: Path | None = None, orig: Original | None = None, names=None,
           out: Path | None = None) -> str:
    """What `run` prints, captured; a run that stops early gives what it printed before."""
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        try:
            run(src, only, overlay, orig=orig, names=names, out=out)
        except SystemExit:
            pass
        except Exception:
            traceback.print_exc()
    return buf.getvalue()


def mark_asm_object_starts(src, obj):
    """Mark where an assembled file's routines began a new object in the original (data/asm_objects.csv)."""
    if is_asm(src):
        for symbol in asm_object_starts().get(src.resolve().relative_to(ROOT).as_posix(), ()):
            at = next(s for s in obj.symbols if s.name == symbol and s.section > 0)
            obj.sections[at.section - 1].object_starts.add(at.value)


def merge_unmarked(obj, targets):
    """A reconstruction's PROCs with no marker of their own, as part of the marked routine
    before them in the same section."""
    marked = {pick[0].name for _, name in targets for pick in candidates(obj, name)}
    merged = []
    for pick in obj.functions():
        sym, sec, start, end = pick
        if merged and sym.name not in marked and merged[-1][1] is sec and merged[-1][3] == start:
            merged[-1] = (merged[-1][0], sec, merged[-1][2], end)
        else:
            merged.append(pick)
    obj.__dict__["_functions"] = tuple(merged)


def report(src, raw, orig, names, targets, score=False, summary=False):
    """Verify one compiled source object and print the normal checker result."""
    obj = CoffObject(raw)
    if not targets and summary:
        sections = [section for section in obj.sections if section.data]
        if (src.suffix == ".cpp" and not any(section.is_code for section in sections)
                and any(section.name.partition("$")[0] in (".rdata", ".data", ".bss")
                        for section in sections)):
            print("CHECK-SUMMARY: checked=0 failed=0 data-only")
            return 0
        print(f"{src}: no annotated functions to check")
        return 1
    mark_asm_object_starts(src, obj)
    reconstructed = is_reconstructed(src)
    if reconstructed:
        merge_unmarked(obj, annotations(src))
    # Which compiled function each annotation is decides what its own symbol resolves to,
    # so pick them first, by bytes alone.
    local, duplicates = bind_annotations(orig, obj, raw, src)
    names = ReferenceNames(names, local, function_symbols(obj))
    for line in duplicates:
        print(line)
    failed = len(duplicates)
    held = vftable_holders(obj)
    for address, name in targets:
        res = compare(orig, obj, raw, address, name, names, local, score, prefer=local)
        unapproved = reconstructed and address not in approved_reconstructions()
        if res.matched and unapproved:
            verdict = "0.0%"
            print(f"0x{address:08X}: not in data/reconstructed.csv; a reconstruction needs the maintainer's approval")
        elif res.matched:
            verdict = "RECONSTRUCTED" if reconstructed else "MATCH"
        elif res.bytes_match:
            verdict = "WRONG TARGETS"
        else:
            verdict = f"{res.ratio * 100:.1f}%"
        extra = f", {res.unverified} unverified" if res.unverified else ""
        print(f"0x{address:08X} {name.lstrip('=') or res.symbol}: {verdict} ({res.ours}/{res.size} bytes{extra}) "
              f"{res.symbol}")
        if os.environ.get("RA2_SAVE_REFERENCES") or os.environ.get("RA2_REQUIRE_REFERENCES"):
            sites = res.proven if res.matched else ()
            print(f"CHECK-REFERENCES {address:08X} " + " ".join(sites))
        if score:
            raw_ratio = 1.0 if res.matched else res.ratio
            print(f"normalised score: {res.norm_ratio * 100:.1f}% (raw {raw_ratio * 100:.1f}%)")
        for line in res.refs:
            print(line)
        problem = class_problem(orig.rtti(), held, res.symbol, address) if res.bytes_match else None
        if problem:
            print(f"0x{address:08X} {name.lstrip('=') or res.symbol}: {problem[0]}")
            failed += problem[1]
        for line in res.warnings:
            print(f"0x{address:08X} {name.lstrip('=') or res.symbol}: {line}")
        if not res.matched or unapproved:
            failed += 1
            print("\n".join(res.diff[:400]))
    if summary:
        print(f"CHECK-SUMMARY: checked={len(targets)} failed={failed}")
    return 1 if failed else 0


if __name__ == "__main__":
    main()
