# How VC6 SP3's C2 orders the operands of one binary expression

Study of 30 Nov, read from our own `toolchain/vc6sp3/BIN/C2.DLL` (image base 0x10700000)
with Ghidra, then confirmed on the live compiler under `winedbg --gdb` (hardware and
software breakpoints in C2.DLL, the toolchain untouched). Toys used the project flags
(`/O2 /Ob2 /Gr /GR /MT`); real functions were compiled the way `tools/check.py` compiles
them, and every score is `uv run tools/check.py` in the fable2 worktree.

Addresses are C2.DLL virtual addresses.

## 1. Where the decision is made

- **Not in the front end.** C1XX writes the two calls into the `.ex` IL in source order:
  `G(&f,..)==G(&t,..)` and `G(&t,..)==G(&f,..)` give different `.ex` files (only the call
  order differs) and identical code. The `.sy` files are identical.
- **In C2's statement re-treeing pass.** The function driver at 0x1076819b calls phases in
  order; the call order in the tuple list flips inside `0x1070f349(func, 1)` (its second
  run, `(func, 2)`, uses the same code). For every statement it calls 0x1070b27c, which
  1. rebuilds the statement as a tree (0x1070b33d),
  2. labels every node with a 32-bit weight at node+0x0C (0x1070d010, leaves through
     0x1070d19e/0x1070d25d), and sorts the operand lists of commutative operators by it,
  3. re-linearises the tree into tuples (0x1070d818). For a binary node whose opcode is in
     the list at 0x1070dc64 (0x16d-0x16f, 0x171-0x178, 0x17d-0x183: arithmetic and
     compares; `==` is 0x17d) it calls the comparator 0x1070e12f(left, right); a result of
     1 (right weight larger) emits the right operand first.
- The pass runs after the front end's folding and after C2's early copy propagation, so
  same-size casts, aliases, local copies and constant-by-flow parameters are already gone
  or already constants when the weights are taken.

## 2. The key

The comparator compares the two weights as unsigned 32-bit numbers. **The larger weight is
evaluated first; equal weights keep source order.**

```
weight = SU << 24 | count << 16 | hash          (each field truncated: 8, 8, 16 bits)
```

| Field | Leaf | Interior node (kinds 0x0C-0x15; a call is kind 0x0E) |
|---|---|---|
| SU (bits 24-31) | 0 | Sethi-Ullman label over the operands: start with the first operand's SU; each later operand with a larger SU sets it to that SU + 1, one with an equal SU adds 1. A call (kind 0x0E) adds 7, kind 0x12 adds 5. |
| count (bits 16-23) | 1, except constants and other kinds 7-9, which count 0 | 1 + the sum of the operands' counts |
| hash (bits 0-15) | see below | `(opcode - 0x145) + sum over operands i = 0,1,2,... of (hash_i << (i & 7))`, kept to 16 bits |

Leaf hashes (0x1070d25d, a switch on the node kind at +8):

| Node | Hash |
|---|---|
| Parameter, local or global symbol (kinds 1-2) with id `u` (symbol +0x1C) | `u' = (u >> 16) ^ (u & 0xFFFF)`, then `((u' << 5) >> 16) ^ ((u' & 0x7FF) << 5)`, which is `32 * u` for small ids |
| A compiler temporary (symbol kind 3) | `id << 6` |
| A temporary defined by an expression | the hash of that expression's tree |
| Kind 3 leaf | `u'` |
| Call target (kind 4) | `(n >> 16) ^ (n & 0xFFFF)`, where `n` (symbol +0x28) is the callee's **front-end symbol number** |
| Constant (kind 7) | a fold of its 64-bit value: larger values hash larger |
| Indirection (kinds 5-6, e.g. a member through `this`) | `(opcode - 0x145) + fold(+0x24) + (child hash << 8)` |

C2's symbol ids for the parameters are given in reverse slot order, after `this`: in a
`thiscall` with k parameters, `this` is 1 and slot s is `k + 2 - s`. In
Is_Same_Cell_Zone: this 1, leavemap 2, to_bridge 3, from_bridge 4, mzone 5, to 6, from 7.

A call node's operands are, in order: the call target, the pushes of `this` and of the
arguments from left to right (each push is node 0x15A over its value, hash = value hash +
0x15), and a kind-0x0B node of hash 0. So for `G(a1, a2, a3)` on `this`:

```
hash = (n(G) + 2*h(this) + 4*h(a1) + 8*h(a2) + 16*h(a3) + 0x3F) mod 2^16
```

The sum **wraps at 16 bits**. That wrap is the only way two calls of one function with
plain parameter leaves can swap.

### What the key explains

- R4's order (computed argument, then global, then parameters by slot, then members, then
  constants) is this key: a computed argument raises SU or count; constants count 0;
  among leaves of equal shape the hash decides, and parameter hashes fall as the slot
  rises. The lab's linear fit (3\*first + 5\*last) approximates the shifted sum above.
- Source order only matters on an exact tie.
- Commutative operators (opcodes 0x16d, 0x16f, 0x172-0x174, 0x17e, 0x17f; list at
  0x10703bb5) have their operand lists sorted by the same weight (0x1070e725), so the
  operand order of a `+`, `&`, `|` etc. also follows these hashes.
- Every call's hash carries its callee's front-end symbol number, and every global leaf's
  hash carries its symbol id. Those numbers count declarations in the whole translation
  unit: one `extern int x;` adds 1 to every later symbol. So a declaration anywhere before
  the callee's declaration can swap two calls, or two commutative operands, by moving a
  sum across the 16-bit wrap.

## 3. Is_Same_Cell_Zone (0x0056D100)

TibSun's body, `return(Get_Cell_Zone(&from, mzone, from_bridge) == Get_Cell_Zone(&to,
mzone, to_bridge));`, compiled in today's map.cpp, logged at the comparator:

| | weight | n(Get_Cell_Zone) | arguments (ids) |
|---|---|---|---|
| from-call | 0x080BE29E | 0xCF29 | this 1, from 7, mzone 5, from_bridge 4 |
| to-call | 0x080BE01E | 0xCF29 | this 1, to 6, mzone 5, to_bridge 3 |

SU and count are equal, and the from hash is larger by `4*32 + 16*32 = 640`, so the
from-call goes first (89.4%). The to-call goes first exactly when the from sum wraps and
the to sum does not:

```
0x10000 - 0x1375 <= H < 0x10000 - 0x10F5,   H = (n >> 16) ^ (n & 0xFFFF)
i.e. H in [0xEC8B, 0xEF0A]  (today H = 0xCF29: needs +7522 to +8161 symbols before it)
```

Test: N `extern int` declarations inserted before `#include "map.h"` (a probe, never a
candidate) shift n(Get_Cell_Zone) by N:

| N | n | Result for 0x0056D100 |
|---|---|---|
| 0 | 0xCF29 | 89.4 (from first) |
| 7521 | 0xEC8A | 89.4 |
| 7522 | 0xEC8B | **MATCH** |
| 7842 | 0xEDCB | **MATCH** |
| 8161 | 0xEF0A | **MATCH** |
| 8162 | 0xEF0B | 89.4 |

The window edges are exactly the predicted ones. So the original's body is TibSun's
single in-place compare, with no cast, wrapper or named temporary: the exe's to-first
order, unranked temporary and every register follow from the callee's symbol number
alone. Nothing inside the function can produce it: SU and count changes emit code (the
`(short)` and `!= false` diagnostics), and the argument ids are fixed by the parameter
slots.

The same probe in a toy (`G(&f,mz,fb)==G(&t,mz,tb)`, G's number 0xD9 plus one per
extern) flips at the predicted window too: 61000 and 62000 externs from-first, 61500
to-first.

### Candidates and what the key predicts

| Candidate | Key's prediction | check.py |
|---|---|---|
| TibSun's in-place compare, today's map.cpp | from hash larger by 640, no wrap: from first | 89.4 |
| Any body change: casts, `!= false`, `?:`, named or `const &` temporaries, wrappers, swapped operands | SU or count changes (and code), or the to-zone becomes a ranked named value, or nothing changes; none moves H | all measured before (89.4 to 98.4), none MATCH |
| Moving Get_Cell_Zone within MapClass | shifts n by the members in between, a few hundred at most; needs at least 7522 | not tried |
| One header moved up before `#include "map.h"` (all 49 of map.cpp's tried) | shifts n by that header's new symbols | rules.h (n 0xEE19) and multiplayer.h (0xEE0C) put it in the window and MATCH 0x0056D100, but break two others (below); every other header leaves it outside (89.4) |
| Two headers moved up: astar.h, then houstype.h | n 0xED67 | **MATCH; map.cpp 338/338** |
| astar.h, then overlay.h / partsys.h / tiberium.h | n 0xEE20 / 0xED2F / 0xECA5 | MATCH; map.cpp 338/338 each |
| astar.h, then _map.h, cell.h, vein.h or tactical.h | n 0xEDF7 to 0xEE43 | 0x0056D100 MATCH; Zone_Reset 99.3 |

The include order is the one lever, because n counts every declaration before the callee.
It also moves other functions in the file, so these constraints come with it:

- **Compute_Zone_Connections (0x0056D6E0)** compares two Map_Cell_Index calls (astar.h,
  n 0xF1BF). The second call's sum, 0xF22E, must not wrap, so Map_Cell_Index's number may
  rise by at most 3537 (or by at least 10968). A uniform shift into Get_Cell_Zone's
  window (+7522 to +8161) breaks it (98.8). That is why astar.h has to move up as well:
  ahead of map.h, Map_Cell_Index's number falls instead of rising.
- **Zone_Reset (0x0056C510)** swaps two stack slots (99.3) for about half of all shifts.
  In the uniform probe its result alternates every 32 symbols. Not read further; it is
  probably a commutative operand sort through the same hashes.

Landing test (fable2): with astar.h and houstype.h moved up, `check.py src/map.cpp` gives
338/338 MATCH, and the full `checkall.py` gives 19335 of 19335 matched, exit 0 (main
9892237 has 19,334). Not committed. The body and the include change are banked at
`build/batch/single/0x0056D100_c3.cpp`, and the worktree's map.cpp is restored to main's.

### Is it natural?

The body is TibSun's own, unchanged. The only other change is the order of two
`#include` lines, which leaves the code as written; any original file had some include
order. The window is 640 symbols wide (1% of the 16-bit range), so the original's
translation unit had about 7.5k to 8.2k more declarations ahead of Get_Cell_Zone than
ours. Several include orders land there; which one Westwood used cannot be read from the
exe.

## 4. For other functions

- Two calls in one binary expression, or two operands of a commutative operator: take
  the trees' weights (SU, count, hash). If SU and count are equal, the order is a 16-bit
  hash compare in which each callee's front-end symbol number and each leaf's id enter
  with shifts by operand position.
- A flip that no body change explains, but that a declaration count before the function's
  callees moves, is this hash. It is a fact about the whole translation unit (headers and
  include order), not about the function. Shifts before the callee's declaration move it;
  declarations after it do not (the earlier declprobe/localprobe results, which inserted
  after the headers, are explained by this).
- Measuring it: the comparator 0x1070e12f receives the two operand nodes in ECX/EDX, and
  the weight is node+0x0C. A gdb Python breakpoint there (gated on the function name at
  `[[[0x107ac380]]+0x18]`, set when the driver reaches 0x107682d3) logs every decision
  with its trees in about 8 seconds for map.cpp.

## Symbol ids are allocation serials (30 Nov, hash-trio pass)
C2's per-function ids come from one counter (0x1079bc4c) handed out in 32-id blocks to several pools: IL temporaries (0x10701e0b), locals (0x10701e76, LIFO free list at 0x1079bc84, freed at 0x10703b53), constants (0x10701ea8), optimiser temporaries (0x10701eda, no free list). Block refill 0x107053f4; reset per function 0x1071bcec. So an id depends on how many blocks other pools took first, free-list reuse (last freed first), and optimiser temporaries created before it, not only first-reference order. Declarations outside the function do not move them. Product hash = 0x2A + 3*h. Approach_Target's Y-first square needs +32 (one more locals block, ~23 locals); Spark_Coord's order comes from the offset buffer reusing a freed local id.
