# How VC6 SP3's C2 ranks values for ESI/EDI/EBX/EBP

Study of 30 Nov, read from our own `toolchain/vc6sp3/BIN/C2.DLL` (1999-03-23, image base
0x10700000) with Ghidra, then confirmed by running an instrumented copy of the DLL (a
scratch copy of BIN/ with jumps to logging stubs patched in; the real toolchain was not
touched). The instrument printed, for every function, every reference the priority pass
counts, every block's weight, every node's priority, the order values are coloured in, and
the score table behind each register choice. Toy compiles used the project flags
(`/O2 /Ob2 /Gr /GR /MT`). Real functions were compiled the way `tools/check.py` compiles
them, and every score below is `uv run tools/check.py` in the pr313 worktree.

Addresses are C2.DLL virtual addresses. The DLL has no names, so each routine is given by
address and described by what it does.

## 1. The allocator's pipeline (for one register class)

| Step | Where | What it does |
|---|---|---|
| Web/node build | 0x1072cac2 (calls 0x1072cdf4, node allocator 0x107211c3) | One node per web. A node is 0x44 bytes: priority +0x0C, assigned register +0x10, id +0x1C, available-register set +0x20, reference count +0x24, benefit +0x3C, tie key +0x40. |
| Tie key | store at 0x1072cefe | +0x40 is a running tuple counter, written at each definition. The walk takes blocks in list order (program order) and each block's tuples from last to first. The last write wins. |
| Priority pass | 0x10722463 | Computes +0x0C (priority) and +0x3C (benefit). See section 2. |
| Pre-filter | 0x10723207 | Drops nodes with fewer than 2 references and no benefit. A node with exactly 2 references goes to copy elimination (0x1072330c), which merges a def-plus-copy web into the copy's destination. |
| Sort | 0x1072450d builds the list; 0x1072371a inserts | Priority descending. Equal priority: larger +0x40 first. |
| Colour driver | 0x1072d3ef | Pops nodes in list order. A node with benefit < 1 is spilled or split (0x10724bb0). Otherwise it is coloured through 0x107237a7, 0x107245c3 and 0x10724877. 0x107237a7 measures register pressure along the node's range and splits lower nodes when there are not enough registers. After any split, the priority pass runs again for the whole class on the rewritten IL and the new pieces are merged into the list (0x1073e8bc, 0x1073e8f6, 0x1073f9af). |
| Register choice | 0x107245c3 | See section 3. |

## 2. The priority formula (0x10722463)

For each block B, in program order:

- `w_B = 1 << loopdepth(B)`, where loopdepth is the byte at block+0x6E. This applies only
  when option bit 23 is set (global 0x107ac0b0), which /O2 sets. So a value inside one loop
  counts 2x, inside two loops 4x. The weight is not 8^d or 10^d.
- `n_B` is the number of distinct nodes of the class referenced in B, defs included. It
  counts every such node: the shared zero constant of `if (x)` tests, other constants,
  named locals, field webs, and nodes that are not candidates.
- `c_v(B)` is the sum of v's reference costs in B. With the speed flag the costs are fixed
  (0x10722dbc, 0x10723685, 0x10723031, 0x10722dd6):
  - Variable or field web: 2 per use and 2 per def. The def half of a two-address op on its
    own operand (`x += k`, `x >>= cl`) costs 0.
  - Constant (symbol kind 0x0D): its materialisation def costs 1. A use costs 1, or 0 when
    it folds into an immediate. The zero of a compare (op 0x2F) costs 0.

Then:

```
priority(v) = sum over blocks where v is referenced:           w_B * n_B * c_v(B)
            - sum over blocks v is live out of but not referenced in:  w_B * n_B
benefit(v)  = sum of w_B * c_v(B), minus the entry-load (op 0x163) and exit-store
              (op 0x164) costs
```

The adds are at 0x10722d4c and 0x10722d6b and the subtraction is at 0x10722d99. The block
count `n_B * w_B` is formed at 0x107225ab.

Consequences, each confirmed by a toy test (section 4):

- Priority is not a weighted reference count of v alone. A reference is worth more in a
  block where many other values are referenced, and a value loses `n_B` for every block it
  is merely carried through.
- So **any change to which values a block references** moves every value that is
  referenced in, or carried through, that block. That includes a value that refers to
  neither competitor. This is why a branch near the competing values can flip a close tie
  (the lab's R3).
- `if (x)` tests share one zero-constant node. Two or more such tests create it, and it then
  adds 1 to `n_B` of every test block.
- Calls, live-range length, interference degree and IL volume do not appear in the formula.
  This matches the lab's negative results.
- The count is taken on the IL as it is at register allocation. Anything removed earlier
  (dead code, copy propagation, a named local used only once right away) does not count.
  This matches F17.
- **An expression temporary that lives across a call inside one statement is not a node.**
  It is never ranked: the code generator places it after global allocation, in whatever
  register is left. A named local that lives across a call is a node. This is the
  mechanism behind the lab's R5.

## 3. Ties and the register choice (0x107245c3)

- **Ties.** When two nodes have equal priority, the one with the larger +0x40 is coloured
  first. Within one block, that is the value **defined earlier**. Across blocks it is the
  value whose last-written definition is in the **later** block. The lab's rule (the earlier
  definition wins) holds only within one block.
- **Register choice.** Registers are tried in the order of the class table at 0x107a09f0:
  EAX, ECX, EDX, ESI, EDI, EBX, EBP. A value live across a call has the scratch registers
  removed from its set +0x20, so for it the order is ESI, EDI, EBX, EBP. Each register is
  scored, and the lowest score wins; a tie goes to the earlier register in the table. For the
  node being coloured, N:
  - every not-yet-coloured interfering node M with benefit > 0 adds its copy preference for
    r (the counts recorded at 0x107230c9 when M is copied to or from register r), if r is
    still open to M;
  - such an M that has only r left adds `100 * benefit(M)`;
  - N's own copy preference for r is subtracted.

  The common big number is a byte value (a bool) whose only callee-saved byte register is
  EBX. It pushes every other value off EBX.

## 4. Toy confirmations

All of these use the instrumented copy, with the asm checked against the dump.

| Test | Formula prediction | Result |
|---|---|---|
| Lab x9: four values, use counts 4,3,2,1 | priorities 50/50/40/30/20 with the parameter; ESI, EDI, EBX, EBP in rank order | as predicted. Scores show each value's ECX preference (−1 to −4), which is ignored because ECX is not open across the call. |
| Lab wsolve: a in the entry block, b after one `if (c) get();` | `2(2+2au)` against `4+2m`, so thresholds 3,5,7 | 3,5,7, as the lab measured |
| Same after two ifs | the zero node makes the entry n = 3 and the first join n = 1, so b = 5+2m against a = 6+6au: thresholds 4,7,10 | 4,7,10, as the lab measured |
| Used register parameter | adds 1 to entry n | the lab's "+1 to every ratio" |
| Loop (`for` inside `for`) | w = 1, 2, 4 | dump shows w = 1, 2, 4 at depths 0, 1, 2 |
| tb1: a defined before `if (c1) get();`, b after it, both priority 8 | b wins (later block); the lab rule says a | b = ESI |
| pv0/pv1/pv2: a and b tie at 12/12. An unrelated `int x = q[2]; ext(); use(x);` (or two such values) inside an `if` that a is carried through | a drops to 11, then 10, and loses the tie; the lab's rules predict no change | a = ESI with an empty then-block; b = ESI with one or two unrelated values |

## 5. The six functions

The priorities below are first-pass values from the dump. "Score" is check.py raw /
normalised.

### 0x0056D100 Is_Same_Cell_Zone (bank _p2, 93.5 / 94.3)

- Tail: the named `tozone` is a node with 4 references in the 5-node tail block, so its
  priority is 20 (tie key 99).
- Popping `from` (priority 19) triggers a split of `this` and `mzone`. Their reload pieces
  are new tail nodes, also priority 20, with tie keys 4 and 3.
- `tozone` was popped before that split and takes ESI. The reloads then get EDI and EBP.
  This is ours.
- In the diagnostic in-place compare (98.4 / 99.2), the to-zone result is **not a node at
  all**. The reloads drop to priority 16 (tail n = 4), take ESI and EDI, and the temporary
  gets EBP afterwards. This is the exe.
- **Prediction:** no form with a named to-zone can match. Any named local has at least a
  def and a use (4 cost) in that block and the latest tie key, so it always ranks with or
  above the reloads, ahead of the split. The original must be an in-place compare whose
  to-call is evaluated first, which is R4's open problem. The formula offers no other lever.

### 0x0060A5B0 ResetControlDrawModeAndTimerProc (bank _p3, 95.6 / 99.7)

- The tie is not data against parent. It is **data (node 6) against `id`**, the
  GetDlgCtrlID value inside the inlined Is_Sidebar_Button/Is_Typed_Control chain (node 23,
  about 34 compares). Parent is a low-priority web (14 to 19); its split piece later takes
  whichever of ESI/EDI is left.
- Form A (bank, `bool animated = false;` at the top): data 92, id 91. data gets ESI and id
  gets EDI. Registers right, store misplaced.
- Form B (`animated = false;` at the else start, the exe's store position, 72.3 / 66.4):
  data 88, id 91. id gets ESI and data EDI.
- The difference is exactly the store's node (animated is node 34, priority −81, never
  enregistered, but still counted). Two blocks change:

  | Block | Form A | Form B | Effect on data |
  |---|---|---|---|
  | The `data != NULL` test block, where data is referenced | n = 3 | n = 2 | −2 |
  | The else-start block, where data is carried through | n = 3 | n = 5 | −2 |

- **Needed:** with the store at the else start, data must gain +4 over id, so that it is
  ≥ 92 (a tie goes to id, whose definition block is later). Equivalently, id must fall by 4.
  - Any extra *surviving* reference of data in a block with n ≥ 2 is worth 2n ≥ 4. This is
    why every probe store flipped it (98.0 to 98.6).
  - With identical code, the remaining routes are: one more node referenced in a block where
    data is referenced (the mode-1 block has n = 7 and data cost 12, so one more node there
    is worth +12; the test block is worth +2), or fewer nodes in blocks data is carried
    through (+1 each).
- **Tested:** `int delay = FUN_00600CA0(parent, window); data->StaticTextRevealDelay = delay;`
  in the mode-1 block of form B. If it were a node it would be worth +12; it is propagated,
  so it is not a node. Result 72.3, unchanged, as section 2 predicts.

### 0x006D3D10 Tactical::Render (PR #457 tree, 99.8)

| Form | Priorities, registers in parentheses | Score |
|---|---|---|
| With `ticks` (ours) | techno 254 (ESI), ticks web 192 (EAX: no call inside it, and it holds the in-place `shr`), this 162 (EBP), target 136 (EDI), phase 96 (EBX, the only callee-saved left) | 99.8 |
| No `ticks` | techno 242 (ESI), merged phase web 176 (EDI), this 164 (EBP), target 128 (EBX) | 61.5 / 94.6, frame 0xFC |

- Removing `ticks` removes one node from the airstrike block (n = 11, w = 2). That is what
  moves techno −12, target −8 and this +2.
- In the no-ticks form, EBX is avoided by phase because a byte value adds a score of 2800 on
  EBX.
- The exe has the merged web's code (shift in place in EBX) with target in EDI. So target
  must be coloured **before** the phase web, which needs target > phase.
  - In the merged IL the gap is 48 (176 against 128), far more than one reference.
  - Otherwise the shift must stay in phase's own web while ticks remains a separate node.
- **Tested:** `DWORD ticks = timeGetTime(); DWORD phase = ticks; phase >>= timeshift;` scores
  61.5. The dump has no separate ticks node: the plain copy is propagated before the priority
  pass, so it is the no-ticks regime again. In our 99.8 form, ticks survives as a node only
  because the `shr` is built on it, which gives it 4 references.

### 0x00481180 Closest_Free_Spot (bank _p4, 53.8 / 70.4)

- this 60 (EDI), spot_index 40 (EBP), constant 0x80 14 (ESI), xcoord 35.
- ESI is taken earlier by the two mask temporaries of the
  `Point2D(c.X & mask, c.Y & mask)` argument (priority 96, in a 12-node block). They
  interfere with `this`, which is why this gets EDI. EBX carries a score of 1000 to 1200
  from a byte value.
- The inline operator- passes the masked values through a Point2D temporary, so they become
  webs. In the hand-mask spelling they stay expression temporaries, which are not nodes
  (section 2). That is why only a hand mask gave the exe's registers in passes 2 and 3.
- **Prediction:** the exe's origin must keep the masked coordinates out of any temporary
  object or named value, and yet keep the inline-site count. This is the same two-way
  constraint pass 4 found. Not tested further.

### 0x00617250 ComboBoxHandler clamp (bank _p2, 99.0)

- Ours: the two-address subtraction is built in parent.bottom's web (node 42: entry load,
  compare, in-place `sub`, copy to height), priority 24 → EAX. display.bottom is 12 → ECX.
- If the subtraction were in height's web instead, parent.bottom would have 3 references
  and priority 12, tying display.bottom at 12. display.bottom's tie key is later (1095
  against 1093), so it would be coloured first and take EAX, leaving ECX for parent.bottom.
  Then `mov esi,ecx; sub esi,eax` follows: exactly the exe.
- So the residual is the IL shape (which web owns the `sub`), not the ranking. C2 builds the
  sub in place on its left operand when that operand dies there. This matches the toy
  result that the exe's form needs parent.bottom live past the sub.
- **Tested:** `height = parent_rect.bottom; height -= display_rect.bottom;` scores 99.0. The
  dump shows identical tuples: the front end folds it back.
- The OD_SUBCLASSED residual was not analysed.

### 0x00610CA0 DefaultHandler (bank _n80, 54.7 / 81.5)

- The constant-1 web (node 2: 53 references, first-pass priority −1217) is split about 50
  times. The piece in the contains/remove/add region ends in EBP, coloured late at
  priority 0 after ESI, EDI and EBX are taken.
- The run is dominated by splitting, and the formula has to be re-applied after every
  split, so it was not taken further.

## 6. Predictions tested

| Function | Change | Formula said | check.py |
|---|---|---|---|
| 0x0060A5B0 | named `delay` local for a call result in the mode-1 block (form B) | not a node, so no change | 72.3 / 66.4 (same as form B) |
| 0x006D3D10 | `DWORD phase = ticks; phase >>= timeshift;` | ticks is no longer a separate node, giving the no-ticks regime | 61.5 / 94.6 |
| 0x00617250 | `height = parent_rect.bottom; height -= display_rect.bottom;` | folded to the same tuples | 99.0 / 99.0 |

## 7. Rebuilding the instrument

Copy `toolchain/vc6sp3/BIN` to a scratch directory and patch only the copy's C2.DLL:

- Raise the .text VirtualSize (section header at file offset 0x1E8) to 0x98000.
- Put the stubs in the free space at VA 0x10798200. Each stub calls MSVCRT `vfprintf`
  (IAT 0x107a00c4) on a file named by an environment variable, using `getenv` and `fopen`
  (IAT 0x107a007c and 0x107a0058). Keep the FILE* at 0x107ab800.
- Then jump back past the overwritten bytes.

| Hook | What it logs |
|---|---|
| 0x107245a7 | node at insertion |
| 0x1072d681 | pop order |
| 0x107225ab | per block: esi = node count, [esp+0x24] = weight, edi/ecx = ended and live lists, depth byte at [ebp+0x6E] |
| 0x10722c19, 0x107229b0, 0x107226cc, 0x1072285b | each reference cost; the tuple is at [esp+0x14], its line delta at +0x10 under `/Zd` |
| 0x10724744 | register choice: edi = register, node at [esp+0x14], scores at 0x1079d868 indexed 1 EAX, 2 ECX, 3 EDX, 4 EBX, 6 EBP, 7 ESI, 8 EDI |
| 0x1072d3ef | function entry: the decorated name is the string at [[ecx]+0x18] |
| 0x1072d52b | end of the colour loop: walk the hash table at 0x1079d88c (1024 buckets, chain at +0x2C) |

`/Zd` leaves code identical and gives line numbers. The allocation is identical too: checked
on 0x0060A5B0 form B, where the pop order and every register choice match with and without
`/Zd`. Run the patched CL with the same Wine
prefix and environment as `tools/wcl`. A real function's dump takes about 2 seconds.
