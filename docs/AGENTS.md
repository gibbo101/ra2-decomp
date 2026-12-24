# Matching one function

You are given one address in `gamemd.exe` (Yuri's Revenge 1.001). Write C++ that the
original compiler turns into that function's exact bytes. MATCH means
`tools/check.py` printed MATCH; nothing else counts.

## Workspace

- Work only in `build/spike/<ADDR>/` (ADDR as `0x00410A60`). Put your source there,
  named after the module `tools/ctx.py` reports (`abstype.cpp`).
- A header you need to change: copy it from `include/` if it is there, else from
  `reference/tibsun/code/`, into `build/spike/<ADDR>/include/` and edit the copy.
- Never edit `src/`, `include/`, `reference/`, `data/`, `tools/` or `docs/`. Other
  agents work at the same time; the coordinator merges results.
- Keep helper scripts and variant files in `build/spike/<ADDR>/` too: the scratchpad is
  shared. No two files may differ only in case: under Wine they write one `.obj`, and
  the compile fails with only the file name in the log.
- To splice a banked attempt into today's source, insert it after the highest annotated
  address below it, not before the first higher marker: src files are not always sorted
  (sidebar.cpp), and a function in the wrong spot fails on undeclared names, which reads
  as API drift.
- The session scratchpad is shared with the coordinator and other agents: delete only
  files you created, one by name.
- A scratch root copies the files it changes; never symlink `orig/`, `toolchain/`, `src/`,
  `include/` or `data/` into it: a write or delete through a link reaches the real repo.
- A worktree that links `toolchain/` from the main checkout shares its wine prefix, and every
  check points drive Y: at its own checkout. Never check in a worktree while anything checks
  in the main checkout: each compiles the other's sources.
- A new worktree has no copy of the gitignored `data/symbols.csv` and `data/layouts.csv`:
  copy them from the main checkout, or `landing_gate.py` fails with FileNotFoundError.
- No recursive delete of any kind, anywhere. The project hook
  (`.claude/hooks/no-recursive-delete.py`) blocks `rm -r`, `find -delete` (except
  `-type d -empty`), `find -exec rm`, `xargs rm`, `rmtree`, `git clean` and
  `rsync --delete`. A blocked delete is a stop sign: never route around it.
- No git commands at all, not even read-only ones; `.claude/hooks/no-git-for-agents.py`
  blocks them. The tree is shared: one agent's stash takes every agent's uncommitted work.
- Before you finish, delete the scratch you made that nobody needs (probes, logs, variant
  copies): `rm` on the files by name or by a glob in one directory, then `rmdir` the
  empty directory. Keep your best source and its header overlay.

- check.py prints at most 400 diff lines; read longer diffs through a wrapper before
  calling a hunk count final.
- data/attempts.csv is append-only: add rows with the csv module in append mode. Rewriting
  the file, even through the csv module, re-quotes every row.
- Set WINEPREFIX to the worktree's own prefix before any wine or winedbg command, `--help`
  included: a bare call rewrites the default ~/.wine.
- `check.compile_source` names its header directory after the process ID: run parallel
  compiles as separate processes, never as threads in one process, or they delete each
  other's headers.
- tools/inlinebudget.py cannot rebuild a file that has a `#line` directive (queue.cpp); run
  it with `--src` on a copy without the directive. It cannot place probes among a
  constructor's member initialisers, so init-list call sites need hand-placed probes.

## Loop

1. `uv run tools/ctx.py <ADDR>`: extent, module, names, annotated disassembly,
   callers, and the TibSun file to start from.
2. If a TibSun file is listed, find the function there that does what the disassembly
   does (same calls, strings, shape) and start from it, with its `#include` lines. YR
   changed many classes: member offsets are in `data/layouts.csv` (YRpp's names), and
   `include/abstract.h` and `include/abstype.h` show how YR headers differ from TS.
   No TibSun file listed: grep `reference/tibsun/code/` for the callees and strings
   anyway (ctx.py has missed one), then write the function from the disassembly.
   Headers in `include/` for these classes are proven against the exe (size, member
   offsets, every vtable slot): AbstractClass, AbstractTypeClass, ObjectClass,
   MissionClass, RadioClass, TechnoClass, BuildingClass, ObjectTypeClass,
   TechnoTypeClass, BuildingTypeClass, BaseClass, TeamClass, AnimClass, AnimTypeClass,
   UnitTypeClass, UnitClass, InfantryTypeClass, AircraftTypeClass, TeamTypeClass,
   HouseTypeClass, WarheadTypeClass, BombClass, ParasiteClass, LineTrail, ScenarioClass,
   Random2Class, ColorScheme, AircraftClass, BulletClass, WeaponTypeClass,
   BulletTypeClass, EventClass, the spawn, slave, capture and temporal managers,
   AirstrikeClass, EBolt, and the shared
   ones batch 1 gave YR's layout (RulesClass, HouseClass, CellClass, FootClass, the file
   classes, the gadgets, the surfaces). Include them
   rather than writing stand-ins; `uv run tools/headercheck.py <Class>` proves any header you fix in
   your overlay.
3. Mark the definition with `// FUNCTION: GAMEMD <ADDR>` on the line before it (reccmp's
   annotation format). The function must not be `static`: an unused static is discarded
   and the checker finds nothing. A function with no definition in the file takes its name
   on the comment line after the marker, with nothing after it:
   - a header inline the object emits out of line: `// FUNCTION: GAMEMD <ADDR>` then
     `// Class::Name`;
   - a template instance: `// TEMPLATE: GAMEMD <ADDR>` then its decorated symbol
     (`// ?Add@?$DynamicVectorClass@H@@QAE_NABH@Z`, as check.py prints it) or the short
     form `// ?$DynamicVectorClass@H::Add`, plus `template class X<T>;` to force
     emission; VC6 ignores `template bool X<int>::f(...)`;
   - a compiler-generated destructor: `// SYNTHETIC: GAMEMD <ADDR>` then
     `// ??_GClass@@UAEPAXI@Z`; a static initialiser: `// SYNTHETIC: GAMEMD <ADDR> SYMBOL`
     then `// _$E12`.
4. `uv run tools/check.py build/spike/<ADDR>/<module>.cpp <ADDR> --overlay build/spike/<ADDR>/include`
   check.py merges the archive's headers, include/ and the overlay into one directory,
   so an overlay header replaces its include/ copy for nested includes too.
5. Read the diff, change the source, repeat.

Stop at MATCH, or after 30 checks without the score rising, or after 45 minutes (for a
function over 2,000 bytes: 60 checks or 90 minutes).
Every compile counts as a check, including those your own scripts run.

## Rules

- The flags are fixed (`/O2 /Ob2 /Gr /GR /MT /DWIN32 /DNDEBUG`). No inline assembly, `__emit`,
  `#pragma optimize` or `auto_inline`, hard-coded addresses or `volatile` tricks, except
  Westwood's own inline asm, copied unchanged from the TibSun archive (header or .cpp),
  or from another EA Westwood source release when VC6 cannot emit those instructions from
  C and the TibSun archive has no equivalent.
- Name callees and globals as `tools/ctx.py` names them (YRpp or TibSun names); an
  unnamed one is `FUN_<ADDR>` / `DAT_<ADDR>`. `data/symbols.csv` labels several one-line
  UI functions `UI::GetResource`; 0x00622B50 is `UI::StandardWndProc`.
- Declare each callee with the calling convention the disassembly shows. A member
  function is thiscall already; writing `__thiscall` is error C4234. A free or static
  function is `__fastcall` by default under /Gr (first two arguments in ECX and EDX), so
  a CRT function or a `qsort` comparator must be declared `__cdecl`. ECX alone does not
  prove a member: a free `__fastcall` function also takes its first argument there.
- `WRONG TARGETS` means the bytes match but a call or global is declared as the wrong
  thing: fix the declaration, not the code.
- A bug in the original is matched as it is; add it to `docs/BUGS.md` with its address
  and effect.

## Reconstructed assembly

A few routines the original wrote in assembly are in no source release: hand-written inline
asm in a C function, or an archive routine RA2 revised. They cannot MATCH. With the
maintainer's approval, one is rebuilt from the exe as MASM in `src/ra2asm/`:

- It qualifies only with evidence that it is assembly (an `attempts.csv` row), a search
  of the TibSun, Renegade and Generals releases that found no copy, and a row in
  `data/reconstructed.csv`, which records the approval; check.py refuses any other. Never for code a
  compiler could have emitted from C: keep matching that.
- Its marker is `; RECONSTRUCTED: GAMEMD 0x...` before the PROC, never `; FUNCTION:`. A
  decorated C++ name is the PROC's name as it is (`?BlitForward@?$...`). A PROC the exe gives
  no start of its own in `data/functions.csv` is checked as part of the marked one before it.
- A file starting from an archive routine names that archive file in its first comment
  after the licence header and keeps its labels, structure and register use; only RA2's
  changes differ. One from the exe alone writes its instructions as the exe has them.
- Externals carry their real decorated names, as in C++, so references verify the same
  way; data a C function kept file-local (string literals, static locals) is defined in the
  file under the compiler's names.
- The checker prints `RECONSTRUCTED` where it would print `MATCH`; `checkall.py` counts it
  apart (`, N reconstructed`) and guards it like a match. It links from source in
  `tools/exelink/`, which retires the archive's own copy of the routine.
- MASM picks some encodings differently from the original's compiler: `[ecx+edx]` makes
  `edx` the base, so the C part of a routine writes `[edx+ecx]` where the exe has base `ecx`.

## Inline forms across call sites

`tools/inlinesites.py` judges a candidate form of a shared inline helper (inline.h, coord.h,
face.h, point.h, velocity.h, or a file-local copy) against every call site in the modules
named, as `docs/INLINE_RESEARCH_OPENTS.md` asks:

    uv run tools/inlinesites.py src/foot.cpp src/map.cpp \
        --helper 'inline.h:int Distance\(Coord const' --patch candidate.diff

- `--helper FILE:REGEX` names the helper by its defining file and a regex for its declarator;
  repeat it for nested helpers (`point.h:TPoint3D\(T x`) or a local copy (`src/bullet.cpp:int
  Coord_Dist\(`). The candidate is a `-p1` diff (`--patch`) or a directory whose `include/` and
  `src/` files replace the tree's (`--candidate`); without one, only the tree is reported.
- Per site, under the line the listing gives it: `expanded`, `called` or `tail`, for the exe, the
  tree and the candidate, with `+0xADDR` for each call the expansion still makes (`+?` when two
  sites on one line cannot be told apart, `~` when the exe side is lined up by call order only).
- Each function that matches in one build and not the other gets (a) or (b): (a) the call
  targets or the operations differ, with the items listed; (b) scheduling only. A (b) loss can
  still be the better form; an (a) loss names what the form gets wrong.
- Sites come from a second compile with the helper's body removed. Removing it changes the
  caller's inline budget, so a site hidden inside a wrapper that compile no longer inlines is
  missed. The (a)/(b) test counts operations, not operand order: `a - b` and `b - a` both read (b).
- A header change can flip functions in any module that includes it: name them all (`--grep
  REGEX` adds every `src/*.cpp` whose text matches). Each module compiles twice, plus twice per
  helper, in `build/inlinesites/` (`--keep` keeps the copies); run a long list alone, like a gate.

## What has worked

Each entry: what the diff showed, then the source change that fixed it.

### Reading the diff
- The percentage compares disassembled instructions. A frame-size change alters every
  `[esp+N]`, and a length change disassembles jump tables as code, so better source can
  score lower. In a large function judge by byte length and by the instruction shapes.
- Write the whole body, every repeated block included, before tuning registers.
- `FUN_`/`DAT_` names are not checked against their address, so a MATCH can still have
  two globals swapped. Read the reference lines (`+0x.. NAME: original 0x..`).
- A partial score masks relocated addresses, so a near miss can hide wrong globals behind
  identical bytes: compare relocation targets before trusting a high score (0x006A9540 had
  eleven country-flag globals in the wrong cases at 97.6%).
- Inlined code often has an out-of-line copy or a twin elsewhere; match that first.
- check.py prints at most 400 diff lines: a variant whose later hunks vanish may only have
  hit the cap. Confirm a gain with the score, not the shorter diff.
  VoxelAnimClass::VoxelAnimClass (0x007493B0) has AnimClass's bounce code.
- When a near miss's score stays flat, measure before rewriting: `tools/flipsweep.py SRC
  ADDR --kind local|store|call|expr|stmt --at PLACE` adds 0..K copies of one diagnostic
  statement and prints the count at which the differing lines change (`--kind2` sweeps two
  counts as a grid); `tools/inlinebudget.py ADDR` lists each call the exe and ours inline
  differently and how many inline sites or budget units flip it.
- Run check.py and inlinebudget.py one at a time in a worktree: both write to
  `build/inlinebudget/`, and two at once fail with FileNotFoundError.

### Declarations
- A callee returning a class by value takes a hidden buffer: a virtual pushes only the
  buffer (`virtual Coord F(void)`); a free `__fastcall` one gets it in ECX.
- A varargs function is always `__cdecl`. Caller-popped pushes around an ECX call may
  be the arguments of a following varargs call, not of the ECX one.
- A callee returning a double in st0 is `double __cdecl F(double)`. A pushed double
  ending `...60000000` (`0x3FF6666660000000`) is a widened float literal: write `1.4f`.
- `setne` on a callee's result means the callee returns `unsigned char`, not `bool`.
  `cmp; sbb; inc` is an unsigned compare: the value is unsigned.
- An 8-byte Point2D argument is passed on the stack. `or ecx,-1 / or eax,-1 / push`
  comes from a by-value default argument, `F(Point2D p = Point2D(-1, -1))`.
- `obj.F()` on an object, not a pointer or reference, calls a virtual directly; so does a
  virtual on `this` inside a constructor. Call through a pointer to keep it virtual.
- `DAT_` globals packed together are often one object's fields (SessionClass::Instance
  near 0xA8B238): declare the object, with real offsets, as a static member.
- `#undef LoadString` after `<windows.h>`. Include `<stddef.h>` and `"always.h"` before
  `stringtable.h` so `wchar_t` is defined.
- A header change with exe evidence that flips matched functions by declaration weight:
  keep it and rematch each victim by moving existing declarations or includes beside their
  users or into their group (TechnoTypeClass's rules constructor, eight victims; the WOL
  dialog control, five). A victim that breaks under several good changes is the fragile one.

### Evaluation order
- The two calls of one binary expression, and the operands of a commutative operator, are
  ordered by a tree weight: Sethi-Ullman label, then node count, then a 16-bit hash that
  wraps. A call target's hash comes from the callee's front-end symbol number, which rises
  with every earlier declaration in the file, so include order can swap two calls
  (0x0056D100 needed astar.h and houstype.h before map.h). Locals and temporaries hash from
  C2's own ids, which declarations and includes outside the function cannot move. The ids
  come from one per-function counter in 32-id blocks shared by several pools (IL temporaries,
  locals, constants, optimiser temporaries), and a freed local's id is reused last-freed
  first, so an id moves with how many blocks other pools took first (TechnoClass::AI's spark
  sum orders by a reused id; the build/c2log/ method logs them).
- Of the exe's two-dimensional distance sums only four square Y before X: Approach_Target
  0x004D5690, Projectile_Motion (missile.cpp) and WaveClass's Draw_NonMagnetic and
  Draw_Magnetic. The order follows the squares' optimiser-temporary ids (a product hashes
  0x2A + 3 x the operand hash), so a Y-first site needs those ids shifted, not a respelling.
- Arguments are evaluated right to left. To call a nested callee first (GetDlgItem, an
  INI read), put its result in a temporary.
- For `a * b` on doubles the right operand loads first: write the operands in the
  reverse of the disassembly's load order.
- The `sub esp,8` for a double argument is emitted before the argument's expression, then
  moved to the first stall; it never crosses a preceding spill store (0x0070C690).
- A compare of two spilled locals reloads the right operand first, except for address-taken
  locals or when the left register is reused next (0x0060B950 is one exception, unsolved).
- Within one expression VC6 makes a call before plain loads. If the original loads values
  into callee-saved registers before a call, load them in earlier statements:
  `int key = p->Key; int old = t[i]; t[i] = old + p->F(key);`. One such statement can
  fix the whole function's register allocation.
- A random range's arguments that load in the wrong order may want the original's own
  wrapper: WPAudio's AudioRandomPick(lo, hi) fixed three audevent.cpp functions.
- A load order no rewording moves: look at the inline constructor's parameter types.
  `CellStruct(int x, int y)` keeps adds 32-bit (`lea`); short parameters narrow them.
- `(*this)[Count++] = x` through an inline `operator[]`, or
  `int n = Count; Count = n + 1; V[n] = x;`, stores the count first; `V[Count++]` does not.
- `c = Coord(pt, 0); c += r;` gives a zeroed-register Z store and load/add/store order;
  direct initialisation or `c = c + r` does not. A named `Coord pt` added with `+=`
  fixed a double X store that `predicted - (Coord(pp, 0) + coord)` gave.
- x87 loads of a Coord difference in Z, Y, X order: the difference in a named local
  inside a file-local helper. `Distance_To` and `(a - b).Length()` load Y, Z, X.
- An `fild`/`fidiv` pair split by unrelated `lea`s comes back together when the int
  operand goes through a named double local (`double phase = unknown_7C;`, 0x00659A30).
- VC6 folds `44 - (used + 1)` into `0x2B - used`; the exe's `inc` survives when the
  counter is a named reference (`int & used = length;`, 0x00699980).
- `Map[Adjacent_Cell(Get_Cell(), face)]` with no named Cell local keeps the original's
  add order; a named local loads the adjacent offset first.
- A sum used once stays inline in its expression; a local for it reschedules the code.
- A field stored twice, or stored through a register: VC6's aliasing of writes through
  casts, e.g. `(Point2D &)rect = ...; ((Point2D *)&rect)[1] = ...;` (0x006D2DE0).
- VC6 will not move a store to an address-taken named local above an earlier pointer load,
  but stores to a temporary built in a call's arguments move freely. A point stored earlier
  than any named form allows is an argument temporary (`&Point2D(x, 2)`), and code between
  those stores and the call's pushes is an inline call among its arguments (0x004A2370).
- The line argument of a `LoadString` or other `__LINE__`-carrying call places its code: a
  line before the function's start means a helper defined above it, which is evidence for
  that helper (0x004A2370's Format_Time).

### Branches and returns
- `return strcmp(a, b) == 0;` gives `sete`; the branching form is
  `if (strcmp(a, b) != 0) return false; else return true;`.
- Early returns that merged into `setne`: write nested `if` blocks. Conversely
  `return (A && B && C) ? 1 : 0;` keeps every temporary alive, each in its own slot.
- A `goto` to the shared tail and a `return` compile differently. A tail emitted twice
  where the original has one: TibSun's early returns turned into `goto done`.
- An instruction one place out of order around a ternary: move the shared operation into
  each arm (`c ? a - h : b - h`, not `(c ? a : b) - h`; 0x004D9C60).
- Part of a computation tail-merged across branches: compute it inside each branch,
  so the common half merges and the rest stays (0x0051FB00).
- `if (a || b) X; else Y;` has one fixed block order however it is written. For the
  other order, make both tests reach one block: `if (a) goto none; if (b) { none: X }`.
- `!p ? 0 : p->Count` and `p ? p->Count : 0` give opposite branch polarity.
- `setcc; test; jne` on one register is an inlined function returning bool.
- A sparse switch that the original compiles to a byte-index jump table: list every
  in-range case and send the no-op ones to a label after the switch with `goto`;
  `break` lets VC6 drop them and emit a compare chain.
- `bool b = unit->F() != 0;` for a bool virtual that compiles to `setne; test`.
- Write identical tails out in full in each branch, null tests included: VC6 merges them
  itself and then allocates registers as the original does (0x006F6AC0).
- A clamp that merges two stores or lands in the wrong register: `MAX(v, 0)` where the
  ternary `(v <= 0) ? 0 : v` failed (0x0047F250).
- A block order no inverted test or early return fixes: write the inner test with the same
  inline helper the outer condition uses (0x0060B950 rose from 62% to 99.8%).
- A search loop the original leaves unrotated: `while (!found) { if (out of range) break;
  step; if (ok) found = true; }` (0x00457DE0).
- A `break` into code shared by several switch cases puts that code after the last case that
  breaks into it; the earlier cases jump to it. Giving a case its own `return` changes which
  case is last (0x0078AC10, case 0x688).
- When a jump goes forward into shared code that ends in a `return`, VC6 copies that code
  instead of jumping; a backward jump stays a jump.
- VC6 writes `mov a; jcc; mov b` instead of the branch-free `neg`/`sbb` form only when
  something blocks the conversion, such as a second path into the branch target or code
  shared with another case.
- Naming a call's result in its own statement (`HWND item = GetDlgItem(...);
  EnableWindow(item, flag);`) moves that call ahead of the other argument's load, which can
  fix argument order and register swaps.
- Nested `if`s and `&&` chains compile the same in VC6. Only an inlined fixed-register call
  such as `strlen` inside the chain can flip a register tie (0x00799080). Don't reshape
  conditions without one.
- Of identical return tails, VC6 keeps one reached by a taken jump (an else arm, the body of
  `if (a || b)`, a case) over ones reached by falling through; among fall-through tails it
  keeps the last in the source, among jump targets the first. The other returns then
  cross-jump into the kept copy in source order (0x007A1BB0).
  To give early head returns the exe's shared block, make a case with the same return the
  first jump target: `case X: return(false);` at the top of the switch (0x004D74E0).

### Registers
- VC6 colours values in priority order, each taking the first free of ESI, EDI, EBX, EBP.
  A value's priority is a sum over blocks of loop weight (1, 2, 4 by depth) times the number
  of distinct values the block references times the reference cost (2 per variable; a
  constant 1 to set up; a compare with zero or an in-place result 0), less loop weight times
  values for each block the value is only carried through. Ties go to the value defined
  first within a block and to the later block across blocks. A named local outranks the same
  value as a temporary, and a temporary live across a call inside one statement is never
  ranked. `build/c2log/` (a local tool with a patched copy of C2.DLL; never committed) prints
  these numbers for one function: read its README, and treat its value labels after a
  split as unreliable.
- ESI and EDI swapped with every other byte identical: add one real use of a variable
  and see whether the allocation flips; if it does, look for the use the original had.
- Before blaming register allocation, compare the tail and the length: one missing
  statement (an `else` branch) moves every register after it.
- VC6 ranks variables by use count, weighted by branch; one use more or fewer moves a
  variable into or out of EBX/EBP. Re-read a member instead of a local, or the reverse.
- An induction variable that starts at a member offset (`mov ebp,0x15d8 ... cmp
  ebp,0x1618`) comes from writing `Type->Arr[i]` in full at each use. A cached pointer
  gives a zero-based index plus a displacement. Global tables likewise: `T[k].X` each time.
- A search loop matched with `Node *n = &Nodes[i];` and the loop-invariant hoisted into
  a local, where repeated `Nodes[i]` did not.
- Use parameters directly instead of copying them to locals: VC6 then packs a later
  local into the dead argument slot, as the original does.
- Block structure moves registers far from the change: one loop filling two arrays
  instead of two loops, or unrolled `EnableWindow(GetDlgItem(...))` calls instead of a loop.
- Moving a few statements into a small function that /Ob2 inlines changes allocation
  around them; try it when the original treats a block as separate.
- Declare variables used across `case`s once at function scope, TibSun style.
- A global the original loads before a branch: copy it to a local with two uses. One use,
  or the global read directly, leaves the load after the branch (0x005FF850).
- A temporary of a global taking EDX where the original has ESI, pushing out a fastcall
  parameter's live copy: write TibSun's named temporaries for the later calls before the
  test (`int buildnum = Build_Number(); int crc = GetINIHash();`). Rewording the expression
  that differed did not help (0x0079BA60).
- Loading a stack parameter is not a reference for the ranking, only its uses are; in a tie
  a compiler temporary loses to a named local (Is_Same_Cell_Zone). RTM's C2 8168 compiles
  the register-tie near misses byte for byte as SP3 does, so the code generator is not the cause.
- VC6 has no cap on register candidates (200 locals or inline temps leave a weak local in its
  register). A candidate that loses its register gets its stack home after every pre-existing
  stack local, so a home in the first slot means the original kept that local in memory from
  the start. Taking its address in a call, even in a dead branch, does that, but makes every
  use reload after each call.

### Stack frame
- Locals are laid out by size, not declaration order. To fix two objects' order, make
  them members of one local struct.
- In a frame over 128 bytes, VC6 orders slots by reference count per size, counting each
  exit's own cleanup before merging, never by declaration order. An early return or
  per-branch cleanup changes those counts (0x0077E900).
- In a frame over 128 bytes, a named local held in a register still takes a slot, which the
  `/FAcs` listing does not name. To see every local's offset, compile with `/Z7` added and
  read the S_BPREL32 records (type 0x1006) in the function's `.debug$S` (WinMain: 33 there,
  25 in the listing).
- A permuter match through a no-op round-trip (`int same0 = x; x = same0;`) can work only
  by adding a local that changes the large-frame interleave (Init_Game). Look for the real
  local the original had before reworking the loop or expression it sits on.
- A buffer declared inside the loop body gives `push ecx`; one at function level does not.
- An inline helper's x87 shape can follow how its arguments are evaluated: naming the
  bounds as locals, upper first, gave Seed_River's `fst; fadd` (0x0059D510).
- Swapped slot pairs can come from two short-lived temporaries sharing a slot: move the
  test into a file-local inline helper to give each its own (0x0073B470).
- A spill reload one place off at a loop exit can come from a same-named local declared
  again in later blocks: reuse the outer variable (`Cell cell` in 0x00440580).
- A reload placed just before a store through a pointer means the reloaded local sits in
  an inner block the pointer was assigned outside: try an early return (0x00621E90).
- One variable shared by two branches shares a slot; one per branch gets its own.
- A frame too big by a fixed amount with every `[esp+N]` matching: a local buffer has the
  wrong size (name[200], not [256], in 0x00542620).
- A call's return temporary gets a function-level slot; one inside an inlined body is
  scoped to it and can share a slot (0x004361D0's 8-byte excess).
- A class returned by value: a temporary and a named local give different frames
  (Wstring in 0x0046DFD0 needed the temporary).
- `Coord c = p->F();` copies from the return pointer; a `const &` argument does not.
- A local can share a dead argument slot depending on which statement it is declared
  before (0x006CB560: `bool charged` before `UIName = ...`).
- VC6 never schedules a store above the end of an inlined constructor's stores: wrap
  fields whose store order is off in a small struct with one (Tactical's two bools).
- A frame 8 bytes too big is often a Coord temporary the original overlaps with a dead
  slot: pass it by value into a file-local inline helper (`Coord_Pixel` in 0x0073CEC0).

### Inlining
- A TibSun out-of-line function may be inline in YR, or the reverse (a function placed
  after its neighbours). If ours calls what the original inlines, define it `inline` first.
- What the original calls (constructors, `Add`) stays a call when declared without a body.
- A file-local helper is source only when it is genuine factoring, shared by more than one
  function, or mirrors a TibSun or YRpp helper. Single-use helpers, forwarders and dummy
  locals that exist to shift inlining or allocation are forcing: their match is banked, not
  landed.
- A helper YR inlines is source when game.exe or ts-game.exe holds its body out of line
  with callers (tools/crossexe.py, `--extern` for static helpers); that is its evidence.
- A helper is also source when a matched twin in another tree (meastes' recovered/,
  RobinDigitalPro's m85) has it with the same body. Robin ports from our tree, so his copy
  alone counts only when it differs from ours or meastes has it too.
- Source forms, as ruled: a goto to an exit several paths share, a scoped block that sets
  when a temporary's destructor runs, a helper that factors code repeated inside one
  function, and a named bool where the plain `if` does not match.
- Before casting operands to steer a hand-written expression, try the header's own inline
  for it: RadBeam's tint matched as
  `DSurface::Build_Hicolor_Pixel(Tint.Get_Red(), Tint.Get_Green(), Tint.Get_Blue())` with no casts.
- Inline sites spend the budget in source order, so moving a switch case or an independent
  statement can change which later sites expand, and can break register ties, while the
  block layout stays the same (Goodie_Check 0x00481A00, Try_Diagonal_Shortcut 0x0042B420).
- A reference local bound to a member (`int & house = (int &)House;`) changes where VC6
  schedules stores to the members around it. If a store sits too late, try the member at
  each use instead (HouseTypeClass::Read_INI 0x00511850).
- An if/else spends more inline budget than the same choice written as a ternary. When a
  function is a few units short of the exe's inlining, check whether the original chose
  with if/else (LoadProgressMgr::Draw 0x00552D60, the suffix and background choices).
- VC6 computes a `2 * x` term once and shares it between consecutive loops when each loop
  has one back edge. Where the exe recomputes it with `lea` in each loop, the source loops
  had a second back edge: in `for (;;)` a `continue` jumps to the increment, `while (true)`'s
  to the top (XSurface::Draw_Ellipse 0x007BB350 skips its last plot with `continue`).
- A very small auto-inline (a null test plus an accessor) never fails the inline budget, at
  any depth. If the exe calls one out of line, look for a cause other than budget
  (0x0058D620's `Get_Region`).
- A nested call left out of line under an inlined wrapper (`Cell_Terrain()` around
  `Cell_Find_Object`) is the inline budget: call the wrapper, as TibSun does.
- A callee the original inlines that lives in the same module is defined in that file
  (`Do_AnimTypes`, `Read_X`); define it there and VC6 inlines it.
- VC6's inline budget, measured (0x00598960): size counts expression-tree nodes, so spelling
  matters (`if (p) p();` costs more than `p && p();`). The pool is max(166, 2 x own size + 5)
  units; an expansion costs its body plus 2, a one-statement body nothing. A plain function
  auto-inlines only up to 27 units, wherever it is defined; one declared `inline` has no cap.
  A callee just over the cap may fit in a cheaper natural spelling: a class's own `==` costs
  less than an inherited `!=` (AI_Multi_Missile 0x00509B20 with guard returns). Calls
  expand in source order, depth first, and a call's nested expansions may spend at most
  (pool left - its cost) / N, N being the inline-candidate sites from it to the end of its
  body. Inline getter reads count as sites; extern, virtual and over-cap calls do not.
- So code written out in the caller raises the budget, and code moved into an inline
  helper lowers it and spends it. A nested call the exe keeps out of line while every
  outer call inlines means the original spent more at that depth, later in the source
  (`Clear_Occupy_Bit(Coord(Position))`, not `PositionCoord`, in 0x0051DBD0). Find where
  with unused trivial inline calls (diagnostic only, never landed;
  `tools/inlineprobe.py`), then look for the natural source that spends the same.
- Register and slot ties can follow the count of named, initialised locals, measured:
  VC6 numbers them ahead of its temporaries, so names, places and scopes do not matter and
  uninitialised ones do not count. Some functions follow the count mod 8 (one extra local
  matches, so do nine and seventeen); others follow which run of eight it falls in.
- `tools/localprobe.py` sweeps the count. A matching count is a target, not a fix: the
  original had that many more named locals, or 8 minus that many fewer (a one-use local it
  wrote inline). Padding is forcing; real named values are not. Find the N the code
  already computes: a local per call argument, a named element pointer in each loop body,
  a fresh local where one is reused, an expression split into named steps, a local copy
  of a global (`Rect bounds = TacticalRect;`). 11 of the outside contributor's 47 matches
  that closed our near misses were this (0x00585F40, 0x006ABD30, 0x00659FF0). Only locals
  that could live in a register count: a named reference, or a local whose address is
  taken (passed by `const &`), changes nothing (0x00506EF0).
- A tie can follow the function's total count of counted symbols: named initialised locals,
  class temporaries (`DirType()` counts like a named `DirType dir`), inline by-value
  parameters (a wrapper taking a `DirType` counts 2), and an explicit conversion copied into
  a named local (`Cell ncell = Cell(cell + *list);`, where an implicit conversion or one
  inside an argument adds nothing). An explicit copy of a class a call returns counts even
  as an argument (`Set_Desired(DirType(LinkedTo->Direction(c)))`, 0x006622C0). Probe both ways: a dead `int probe = 0;` is +1, and
  writing a single-use local inline or a by-value wrapper as the sibling's member form is
  -1 or -2. Exit_Object (0x00443C60) matched at net -1. If +1 and +2 leave the code
  byte-identical, the tie is not count-driven (0x0060B950, 0x00617250, 0x0064BDD0,
  0x00610CA0, 0x004BC750). Confirm with a plain check.py: a gauge's own extern
  declarations shift its count by about 2.
- A tie can also count inline getter reads: in 0x0073E5E0 the x87 load order followed named
  locals plus `__declspec` property reads together, so `localprobe` read flat until four
  property reads became direct field reads. Sweep both before calling a tie final.
- A scheduling tie inside one block can follow how many instructions the block holds before
  scheduling: k one-instruction stores at its start (diagnostic only) show the k the original
  had. An explicit `(float)` cast of a double expression, or a float built in two named steps,
  adds one that is gone after scheduling (0x007493B0).
- Before writing a helper, grep src/ for its body already inlined in a matched sibling,
  and factor it into a `static inline` both call (the sibling must still match): a helper
  needs two real callers. A function "waiting on its caller" is not blocked: put the
  caller in src without a marker so the helper is emitted.
- In a very large function VC6 can stop scheduling the last switch cases fully: a tail
  that resists every rewrite may be fixed by a leaner form of an earlier case (0x004C6CB0).
- A plain function defined above its callers is inlined and also emitted; at /Ob2 VC6
  can also inline a member defined later in the same file, so a newly landed neighbour
  can break a matched caller (0x006CB560). One too big
  to inline: a file-local `static inline` helper holds the body, and the member is a
  one-line plain wrapper (`_Conscript` in team.cpp).
- An out-of-line copy of a header inline that calls a template member with no body in
  the file stays a near miss: define that body in the file (`TPoint2D<T>::operator==`).
- An odd channel or load order can be a same-file overload being inlined: return through
  the overload the file defines (Plain_Text_Print_Wide via its ColorScheme form).
- An inline helper written as a template can crash VC6 (internal compiler error); write
  one overload per type.
- The shape of repeated inlines matters, not only their count: a nested ternary left
  room for a later timer constructor that a multi-statement body pushed out of line.
- Calls in an unused local spend the inline budget too: three `Count()` calls kept the
  `Cell(int, int)` constructor a call in 0x004684E0.
- `member.Type::Type();` in a constructor body builds a member with no null test and
  after the statements before it; placement new adds the test.
- A file-local helper whose body is a real function in the exe (a callback): define that
  function under its own marker and call it; VC6 inlines it where the original does (0x00610570).
- A function matched with a callee's body written out cannot be inlined into its own
  callers: call the callee (Update_Column_Availability calls SetTab, which StripClass::Recalc inlines).
- A callee inlined or called the opposite way to the exe, next to code that duplicates a
  real function's body: the source holds a hand-expanded copy; call the function
  (Discharged's StopPreclickAnim, Logout_WOnline's FUN_00792EC0, the scheme table's Release).
- A few inline sites short inside one function: a file-local helper holding TibSun's own
  expression for code the function repeats at two sites supplies them, and an equal-code
  spelling from YR's matched siblings supplies the last (Nearing_Target's `_Distance` and
  `DirType(Facing_Dir(FacingType(x)))`).
- inlinebudget counts calls, not where they sit: a probe that evens the count can move a
  call into another inlined copy of the same callee (Generate_Random_Map's Clear); check
  the bytes, not the count.

### Constructs
- `(x & 2) >> 1` that the exe computes as `and eax,2; shr eax,1`: write
  `(char)(x & 2) >> 1`; without the cast VC6 folds it differently.
- A double expression compared with a float member: cast it to `(float)` for the
  exe's `fcomp dword ptr [mem]`; without the cast VC6 emits fld/fcompp.
- A non-void function the original lets fall off its end (ObjectClass::IronCurtain is a
  bare `ret`): an empty body, with warning 4716 disabled in a push/pop around the class.
- An inline constructor the original calls out of line in one function only: route the
  call through a file-local inline helper (foot.cpp's Action_Line_Rect).
- Load-all-then-store-all of a struct copy (an RGB colour): copy through a named
  temporary (`RGBClass c = ...; x->Color = c;`); a direct assignment interleaves.
- A loop whose inline helpers keep their own null tests: put the test in the `while`
  condition; a `break` inside the loop lets VC6 fold them.
- A clamp the original writes as compare-and-store (`if (x < 0) x = 0; return x;`);
  an early `return 0` gives setl/dec/and.
- Deleting destructor (`test flags,1`, then `operator delete`; callers `push 1` to a
  vtable slot): declare the destructor virtual and annotate `~Class`; check.py tries
  `??1`, `??_G` and `??_E`. `??_G` is emitted only if something `delete`s the class.
  A class with no vptr gets one too, beside a caller that keeps its `delete` out of line
  (0x005AC290 waits on Generate_Random_Map).
- A destructor that stores no vptr before calling the base destructor means the class
  declares none: remove the declaration. Even an empty declared one adds the store.
- Dialog procedures: `LOWORD(wparam)`/`HIWORD(wparam)` keep compares unmasked and put
  msg and wparam in the original's registers. Jump tables land in the function's tail.
- A for-loop variable outlives its loop (old scope rules): give each loop its own name.
- A constructor storing two vptrs (base, then derived) does its work in the base
  constructor; the derived one is empty. Init list versus body moves the vptr store.
- A function-local static whose guard is re-tested at each use sits in an inline accessor.
- The vptr a constructor or destructor stores last names its class: read the RTTI at
  vtable minus 4 (`Exe.vtables()` in headercheck.py) before naming one.
- Static initialisers and atexit stubs are named `$E<n>`, numbered across the whole
  file: after any header or file change, re-read the number from the checker's listing.
  Name each one exactly (`// _$E2` with SYMBOL); two claims on one function fail checkall.
- A template instance's element type comes from its vtable's RTTI, not from look-alike
  code: palette's vectors are `HSVClass`, which compiles the same as `RGBClass`.
- A free fastcall `operator==` whose body jumps to itself comes from a member operator==
  that is non-const: a const operand falls through to the free one (HashString).
- A file-static helper the compiler emits only for its callers (team's `_Is_It_Breathing`)
  lands with its first caller, not before.
- A large function that many small ones wait on is worth a dedicated attempt: Init_Commands
  matched first time and brought 298 emitted command-class functions with it.
- A class's constructor, destructors and virtuals are emitted where the class is built:
  never write a function that `new`s it to emit them (the command classes wait on Init_Commands).
- A local struct cast over a real object (`((ScenMapOps *)&Map)->...`) is a stand-in too:
  declare the member in its own class's header, with TibSun's name where TibSun has it.
- So is a `DAT_` alias or byte offset into a known object (`DAT_00A8DA90` for Session.Slots):
  reach it through the object's members.
- Label every template instance from the RTTI of the vtable that holds it: two addresses
  under one symbol (`VectorClass<int>::Clear`) mean one label has the wrong element type.
  For a virtual, that is the vtable whose slot points at it: a derived template's deleting
  destructor stores only the base vptr (TypeList's is byte-identical to VectorClass's).
- check.py fails a template label whose address sits in a vtable of another instance, by
  RTTI; a non-template class mismatch is a warning, and checkall counts them.
- A module's header initialisers (geometry.h's run, the 23-byte initialiser) start its
  range: the run after a module's last function belongs to the next file.
- Byte-identical template instances with no vtable (`_com_ptr_t::_Release`) can be folded:
  label one only from a caller whose type proves it, or leave it unlabelled. The IID the
  caller passes to QueryInterface names the interface (each GUID is in the exe twice).
- Two byte-identical template instances from one file (TVelocity2D::Speed and
  TVelocity3D::Horizontal_Speed) follow VC6's emission order: compile their caller with no
  explicit instantiation and read the COMDAT order with tools/coff.py.
- A null test then `push 1; call` on a class with no virtual destructor is `delete p`:
  annotate the callee as SYNTHETIC `??_GClass@@QAEPAXI@Z`, never a new member.
- Check the argument types in the retail callers before inferring folded overloads.
  All five calls to HouseClass::Get_First_Ownable (0x00505310) pass unit lists.
  The building lists go to FirstBuildableFromArray (0x005051E0) in YR.
- A class's RTTI also names its real base: LoadProgressMgr derives from INoticeSink, which
  retired a stand-in callback class that only matched through a cast.
- A call kept out of line only by a declared, never-defined overload (a `User const *`
  copy of wonline's Is_User_Shown) is a stand-in: bank the function.
- `return (a && b);` in a bool function gives `mov eax,1` / `xor eax,eax`; `if` with
  `return 1;` and `return 0;` gives `mov al,1` (MPUnholyAllianceClass::vt_entry_14).
- YRpp's enum values can be wrong for 1.001 (ACTION_REPAIR is 10, EATEN 11): prove an enum
  value from a switch or compare in the exe before trusting it.
- An early `return` that the original tail-merges with a real branch: assign the result in
  each branch and keep one `return(action);` after the if/else, as TibSun writes it.
- Never chain inline wrappers to run out VC6's inline depth (Find_Data0..7): only helpers
  the original plausibly had are source, so such a match is banked, not landed.
- A member reached through a named nested struct, or by cast and offset, costs the inliner
  one node more than a direct member; members of an anonymous union or a nameless struct
  cost the same as direct ones. When the exe inlines a callee that ours keeps out of line by
  a few nodes, check the struct against YRpp's flat layout before respelling code (WinData,
  0x0060F4B0). An `assert`, compiled out, still costs one node; `!= NULL` costs one.
- The reverse, when inlined tails merge into the wrong arm's copy: end each arm with its
  own `return;`, which moves the shared copy to the last arm (ZBuffer::Pan).
- Every later inline site divides an earlier call's nested budget equally, whatever its size:
  write the accessor calls the original made (planmgr's Get_Count, Set_Event).
- VC6 gives its inline budget to the latest call in the source first. Code placed after a
  call reduces that call's budget; code before it doesn't, and plain statements cost
  nothing. Case bodies in a switch are laid out group by group (each run of case values VC6
  dispatches together, in ascending value order) and in source order within a group. Moving
  whole groups is a free way to change which call sites get inlined (WOL_Main_Dialog_Proc's
  growVector, inlined only at the last request site, 0x0078AC10; ListBoxHandler 0x00618D40);
  moving a case within its group moves its code.
- An unnamed `seg_` range that opens with a header run is a module of its own: it lands in
  `src/<previous module>2.cpp` (3 for a second such range), a provisional name that keeps the
  linker's alphabetical order. One with no header run is the end of the module before it and
  lands in that module's file.
- A function start missing from data/functions.csv is fixed in tools/functions.py, then the
  CSV regenerated; never edit the CSV by hand.
  A score where every byte matches up to a `ret` and only a short tail after it differs is
  that case: the next function hides in this one's extent (saveload's Get_Player_Name).
- `tools/functions.py` reads Ghidra's starts from build/ghidra/functions.csv, which is
  gitignored; in a checkout without it, every row silently loses its G evidence. Copy it in
  before regenerating.
- A source file listed in data/assembly_anchors.csv is pinned by its sha256; when it changes,
  refresh that row's source_sha256 or functions.py stops with "Assembly-anchor source or hash
  differs".
- A run of about 13 small initialisers per file (CELL_LEPTON_DIAG through COORD_NONE)
  is `include/geometry.h`'s per-file constants: include it where the exe's `_$E` numbers
  put it (usually right after `always.h`; after `wdtnet.h` in wdtconflict and wdtstate),
  before any `extern` of the same names, and mark them; never write `Init_` or
  `ShortPair`/`IntTriple` stand-ins. Include it only where the exe's module has the run:
  elsewhere it compiles 13 initialisers the exe lacks.
- globals.h's later `extern` redeclarations of geometry.h's constants make VC6 emit two
  empty `$E` initialisers per file that the exe lacks. They are accepted residue: putting
  globals.h first makes the constants public in every object, which the link rejects, and
  dropping its externs breaks every header that uses them as default arguments.
- TibSun's `dynamic_cast<ObjectClass *>` is `AbstractFlags & 2` in YR.
- An atexit stub with no `$S` guard byte destroys a plain global, not a static member
  (`Kamikaze KamikazeInstance;`, not `Kamikaze::Instance`).
- Consecutive static members with destructors share one `$S` guard byte; a function
  definition between two of them starts a new byte. Order definitions to match the
  original's guard bits (0x006A4C80).
- A range named for one class can hold another's code (the side range is ship
  locomotion, the ramfile range RadSiteClass): read the vtable and RTTI first.
- A pushed `__FILE__` and line: `#line 215 "D:\\ra2mdpost\\AbsType.cpp"` before the
  statement. A string's first-character test: `if (*name)`, not `if (name[0])`.

### Headers
- headercheck matches members by offset, not name: leave padding gaps undeclared. A
  member named `pad`/`align`, or inside YRpp's `align_*` bytes, is flagged; to fill a
  gap use unnamed bitfields (`unsigned char : 8`, `unsigned int : 32`).
- MSVC never reuses a base's tail padding. Where the CSV and the exe disagree, the
  offsets the constructor and Read_INI store to are the authority.
- A bool YR keeps in a 4-byte field becomes `BOOL`. `__declspec(align)` and anonymous
  unions do not compile; use a plain struct for a union-shaped member.
- Constness differing from the base (`Read_INI(CCINIClass const &)` against
  `CCINIClass &`) adds a slot instead of overriding: count one high, address mismatch.
- "inherited in the exe, overridden in ours": delete our override; "overridden in the
  exe, inherited in ours": add one. A TS virtual with no YR slot becomes non-virtual.
- The linker folded every `return 0` function into `_purecall`, so an exe slot holding
  it may be a `return 0` body, not a pure virtual.
- TS sizes YR changed: StageClass 24 to 28 bytes (`stage.h`), BANIM_COUNT 13 to 21
  (`banim.hh`), attached particle systems 5 to 8, weapon slots 3 to 18.
- Keep TS member names at YR's offsets; use YRpp names only for members TS lacks.
- YR signatures that differ from TS: Take_Damage has 7 arguments, Is_Moving_Onto_Bridge
  and Destination_Coord take a `TechnoClass *`; MissionClass slot 0x1E8 is
  `void QueueMission(MissionType, bool)` and 0x1EC is `bool Commence(void)`.
- MSVC lays out overloaded virtuals of one name in reverse declaration order: declare
  them in the reverse of the exe's slots (RadioClass's three Transmit_Message).
- An unknown virtual: `headercheck.py <Class>` prints every slot with its name; look the
  offset up there before adding a declaration.
- YRpp's parameter order can be wrong: trust the original's push order
  (VocClass::PlayGlobal takes volume before panning).
- A callee overloaded in the exe but only one overload referenced in a file: give both
  overloads a names.csv row with their decorated symbol, or check.py resolves by name.
- A function that matches YRpp's address may be TS's under another name (FindInfantry-
  Subposition is Closest_Free_Spot): compare with TibSun before adding a member.
- A call into a function landed in the same round stays unverified until --record: the
  plain re-run after it caught audevent calling AudioCacheGetItem for AudioCacheLoadItem.
- Renaming a matched function that other files call makes `checkall --record` fail its
  first pass with WRONG TARGETS: the callers still bind through the old name in
  data/progress.csv. Update that row's name and symbol by hand first; --record then writes
  the same table.
- An unverified reference proves nothing: a wrong offset into a global object whose
  address check.py does not know passes. Give each object you reach into a names.csv
  row; `uv run tools/refaudit.py` lists symbols whose references imply different bases.
- In a `__try` function the listing masks the address in `fs:[<addr>]`. check.py
  verifies that direct FS loads and stores of `__except_list` reference offset zero.
- Code ported from TibSun brings Westwood's `/* ** */` comments and commented-out code:
  cut them to the comment rules (two `//` lines of behaviour) before landing.
- Every file builds with NDEBUG, as the original did: the exe holds no assert, and a header
  inline's assert compiles to nothing. A source file never defines NDEBUG itself (C4005).
- VC6's RTTI descriptor order and some `??_R3` attribute bits follow the length of the Wine
  prefix's TEMP path, where CL writes its temporary files; only lengths 27-30 give the CD's
  order. `tools/wineenv.sh` pins TEMP to a 30-character path, so compare descriptor order
  only between builds that use it.
- A heap-sensitive match flips with the weighted count of declarations before the
  function, not their names: 1 per variable, typedef, forward declaration or data member
  (named or unnamed), 2 per `enum`, 1 plus its parameter count per function declaration
  (2 with one parameter, 8 with seven; a member function weighs at least 2, so a
  `void X(void)` member is 2), 3 per inline definition, 8 plus its members per
  class definition; redeclarations and `#define`s weigh nothing.
  Keep a change's net weight zero before the function, or sweep it with
  `tools/declprobe.py`.
- An inline body can weigh more than 3: ObjectClass::Direction's one-line body weighed +5
  over its declaration. Read the real weight off declprobe's fingerprints: the old tree at
  +N matches the new one at +0. A header included late in a file may not count for its
  victim (map.h in wonline), so balance in the headers every victim includes early.
- `template class X<T>;` emits every member with a body. Once TPoint2D's `==` had one,
  mapgen's instantiation emitted TPoint2D<short>::operator==, which progress.csv binds to
  0x0050E470, and six Cell compares the linker folded into it read WRONG TARGETS. Drop an
  instantiation when the file's own calls already emit its marked member.
- When no body form helps, moving real declarations the file already uses to before or
  after the function shifts its heap offsets too (wonline 0x00788180). Never invent
  declarations; one TibSun's header has at that place may be restored to keep the count.
  One move may not be enough: move several together (six held it against a new inline).
  Removing declarations nothing uses works too (nine held it); results jump with set size.
  An unused `#include` is one too: dropping overtype.h restored DrawMap 0x00640A40.
  A user-declared destructor on a widely included struct (AbilityFlagsType) flipped three.
  Header fixes that each pass alone can clash: gate a round's header changes together.
- Renaming an extern in its declaration line can change codegen elsewhere in the file:
  `INI_AI` → `AIINI` in startup.cpp swapped two instructions in WinMain, where `AIINI` was
  already declared through a header. Check the whole file after such a rename; if it
  flips, keep the old name.
- A rename that overloads a name already declared is not weight-neutral either: renaming
  AudioController::FUN_00406310 to GetEventType in audioctl.h flipped five functions
  (RulesClass::General, WinMain, DefaultHandler, Print_CRCs, OnChannelJoin). Renaming a
  `.bss` global can move `.bss` order (CustomSeed flipped Init_Secondary_Mixfiles). Check
  every function in each including file after either, or skip the rename.
- A rename can leave every function matching and still change the rebuilt file. The
  sources in `RETAIL_CODEVIEW_SOURCES` (`tools/exelink/build.py`) are built with debug
  data that stores field names, so one new field name can flip a `??_R3` attribute bit.
  check.py builds without that data and does not show it. After renaming anything in a
  header, relink and compare the CD hash; if it differs, try another clear name or keep
  the old one.
- A macro added to a widely included header can leave every function matching and still
  flip `??_R3` attribute bits, and one more enumerator can flip register ties in unrelated
  files. Keep an archive enum's number of entries, put further values in
  `include/ra2enums.h`, include that only where they are used, then relink and compare the
  CD hash.
- Print_CRCs 0x0064DEA0 and RulesClass::General 0x0066D530 follow the number of
  declarations in the file, not their names or positions. A new member in house.h goes in
  one-for-one for an unused declaration of the same kind (a `void X(void)` for a
  `void Y(void)`); seven unused TibSun members are left there as free slots.
- A function that flips with code added above it, not with declarations, may be defined in
  the wrong place. The line in its `LoadString`/assert file argument dates it: wonline's COM
  sink methods carry lines 4785-8912 while their address neighbours carry ~29000, because
  the original defined them early and VC6 emitted them at the object's end. Defined
  `inline` right after its class, OnLadderList 0x007A3100 matched with or without new code
  above it; at its address position it flipped with every function landed before it.
  To hold one, drop each unused include in turn, then move declarations to the file's top.
- A short global is read as a dword only at offset 0 of an extern aggregate, or where its
  definition lands 4-aligned in .bss, which VC6 orders by a hash of the name.
- A shared-header layout change can flip it as well: an equally true form with fewer new
  names (`int X[64][2]` rather than a new pair struct) held wonline 0x00788180.
  A member whose type has a constructor (`Point2D`) flipped it where two `int` members did
  not: bisect a header change one field at a time before moving declarations.
- Two checks of one source file at the same time overwrite each other's output: give each
  parallel check its own copy of the file, outside any overlay directory. checkall and
  refaudit at the same time can deadlock Wine's CL.EXE (idle, blocked on a pipe): run
  them one after the other; `WINEPREFIX=toolchain/wineprefix wineserver -k` clears a hang.
- A named reference to an object indexed more than once (`CellClass & center = Map[cell]`)
  can pin the order: it took Generate_Rural_Buildings from 24 of 64 failing offsets to 0.
- Never remove a function data/progress.csv records from src/: report the stand-in instead.
- An unverified global can be the wrong object: give each vector a function reads a
  names.csv row (Good_LZ read `Technos` where the exe walks `Objects`, 0x00A8E360).
- One class, one definition: include the header that defines it (SHPStruct is msanim.h's).
- A TS layout can agree with YR's for a prefix only: run headercheck before porting a
  function that reaches past a class's proven part.
- Where YRpp groups members into a struct and TS has flat fields, use a nested struct
  with TS's field names (ScenarioClass's lighting).
- A YRpp row can merge two classes (MapSeedClass with the generator): trust the
  constructor and the size passed to `new` over data/layouts.csv.
- Porting a stub-based match: drop the overlay and map stub members onto the real
  header by offset, keeping TS names. Most then match in one or two checks.
- Byte-identical twins exist (Wstring and WideWstring's constructors, 0x7B4620 and
  0x7B66C0): the neighbouring functions (char vs wchar_t) decide which class owns which.
  Byte-identical overloads in one file (Get_Field's char& and unsigned char&) each take
  the next unclaimed symbol in file order, so mark them in their source order.
- YR made some TS text members wide: OwnerDraw's CellData holds `WideWstring`, so
  `include/ownrdraw.h` overrides the TibSun copy.
- A function that lands makes its callers' references to it checkable: re-run checkall
  after `--record` (Seed_Land called 0x0057A0C0 under Build_All_Cliffs' name; Input_Name
  calls 0x0054F530, not To_ASCII).
- A new header with a static object renumbers another file's `$E` markers (empulse.h
  moved startup.cpp's by one): renumber the markers rather than undo the header.
- Wide string literals are pooled across files (0x0082083C is `L" "`): a constant
  stored into a temporary is not necessarily a vtable.
- `volatile` is allowed on a field or global the exe re-reads or stores the way only `volatile`
  makes VC6 do (the mouse thread's flags, `SoundNode::Retired`), when every function that
  touches it still matches; never on a local (CLAUDE.md lists the exceptions).
- With a `volatile` counter, `return ++X;` re-reads X. Where the exe doesn't, write
  `int count = X + 1; X = count; return count;` (the speech-hold counters).
- Westwood's inline asm from the archive stays where Westwood put it, unchanged (blitblit.h,
  xsurface.cpp's surface_quick_fill); check.py refuses any asm block not found verbatim there.
- The message list is `Session.Messages`, not a global; Add_Message takes YR's 7 arguments.
- A static member with a constructor added to a widely included header (`dsurface.h`)
  renumbers the `$E` markers of every file that includes it: declare it extern in the user.
- YR's PassabilityType has PASSABLE_BEACH at 3 (8 values); Draw_Voxel takes 10 arguments;
  Record_The_Kill takes `HouseClass *`.
- Inside a member function, a global the class shadows needs `::` (`::Buildings` in a
  HouseClass member); otherwise the member is read and only the offsets differ.
- YR signatures: Exit_Coord takes an int index; Shroud_The_Map and Reveal_The_Map take a
  `HouseClass *`; EventClass's MegaMission constructor has 6 arguments.
- LightSourceClass has a DetailLevel at +0x34, compared with `Options.DetailLevel`.
- Every static data member a header declares, even a `static int`, uses up one `$E` number
  in each file including it; static member functions do not. Statics only the class's
  own .cpp uses stay out of the shared header: that file declares the full class itself.
  When one must land, shift each includer's markers by one from the first number the
  checker reports as 'no compiled function has this name'.
- An `#include` can add static initialisers that the exe's module does not have (inline.h
  pulls in sun.h's), and the checker never flags extra compiled code. Compare the file's
  compiled `$E` count before and after adding a header.
- An inline constructor or destructor in a shared header on a class with vector members
  shifts `$E` and `$S` numbers in every includer: declare it, define it inline in its file.
- Two heap-sensitive functions in different files that want opposite states of a header's
  unused declarations: move those declarations into the one .cpp that needs them.
- A header that needs a type only by reference forward-declares it (`class Wstring;`):
  a new `#include` there flipped wonline 0x00788180; the .cpp includes the full header.
- An `#include` a new function needs goes after the file's last global definition: in
  the include block its headers' static members renumber every `$E` marker after it.
- A class only one module uses (MSFrameAnim in wdtmap) is declared in that .cpp, which
  keeps it out of shared headers whose changes flip heap-sensitive matches.
- A helper many files share goes in its own header that includes only what its bodies
  need (`cast.h` includes only `abstract.h`, with forward declarations), and only its
  users include it. As new inlines in the class headers, the same casts flipped nine
  heap-sensitive functions in files that never call them.
- Read a matched caller's reference lines before declaring a destructor: wdtmap's
  0x0040D300 is BasicTimerClass<FrameTimerClass>'s, not StageClass's.
- One new constructor in velocity.h (`TVelocity3D(Coord const &)`) flips Print_CRCs
  (0x0064DEA0) in queue.cpp through bullet.h: run a full checkall after any velocity.h change.
- One initialiser too many in a long constructor with identical stores: that member is a
  class whose own inline constructor clears it, and the exe's NoInit constructor zeroing it
  outright is the marker (TechnoTypeClass at 0x3C0).
- Placeholder classes split along one vtable: the exe's vtable shows which slots a class
  overrides, and one class with those overrides replaces them (SimpleWonlineDialogControl,
  vtable 0x7F7624 = SimpleDialogControl's with F4 overridden).

## Known dead ends

- Reordering local declarations, or `const` on parameters: never moved anything.
- Loop forms (unsigned, short, `do`/`while`, a slot pointer) to rebase an induction
  variable.
- Parameter types (int, unsigned, short, `__int64`, struct) to push registers instead of
  immediates.
- Rewording an expression to change its load order.
- A varargs member to explain an ECX argument plus caller-popped pushes.
- `delete this` in a deleting destructor: it adds a virtual call and a null test.
- For 0x00421EA0's x87 order: removing uses of 0, Vector3 constructor or member forms.
- An EBP frame pointer in a function with no floating point (0x0047EFE0): nothing tried
  made VC6 emit one.
- Keeping a small same-file callee out of line where other callers inline it (txtlabel2
  0x0072D730, 0x0072F540): helpers, budget fillers and call forms all failed. 0x0072E450
  matched once FUN_0072DDB0 called FUN_0072EB50 and FUN_0072EC30 instead of writing their
  bodies out: check whether the callee's own body should be calls to smaller functions.
- `DynamicVectorClass<T>`'s constructor and Add are called for some T and inlined for
  others in the original; no instantiation order tried reproduces it.

## Report

Return: the result (`MATCH`, `partial` or `failed`), the best percentage the checker
printed, how many checks you ran, the path of your best source, the kind of blocker if
not matched (for example "register allocation", "unknown callee", "header layout"),
and what you learned that would help the next function, in a sentence or two.
