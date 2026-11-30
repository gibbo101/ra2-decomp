# Why VC6 reloads the w/old_w pair left first in 0x0060B950

Study of 30 Nov, read from our own `toolchain/vc6sp3/BIN/C2.DLL` (image base 0x10700000):
Ghidra decompiles of a scratch copy, then `winedbg --gdb` on a scratch copy of BIN with
gdb Python breakpoints and hardware watchpoints (the toolchain untouched). The function was
compiled from preprocessed copies of the worktree's ownrdraw.cpp with the project flags
plus `/Zd`, which gives code identical to check.py's compile. Every score is
`uv run tools/check.py src/ownrdraw.cpp 0x0060B950 --score` in the verify-190-191 worktree,
on meastes' PR #454 ownrdraw.cpp (bank `0x0060B950_ready.cpp`) with the no-op removed.

Addresses are C2.DLL virtual addresses.

## 1. Where the order is decided

The order is not chosen when the compare is emitted. It falls out of the global register
allocator's live-range splitting (inside the colour driver 0x1072d3ef), and the input that
flips it is the predecessor order of the y test, which jump threading sets long before.

| Step | Where | What it does here |
|---|---|---|
| Pressure split | 0x10724877, called from the colour driver at 0x1072d70f after a register is chosen | When y takes EBP, the values that interfere with y and are live across calls (x, w, h, old_y, old_w, old_h, window, 32 constants) have no register left. They go to 0x1073fa53 as one batch. |
| Block grouping | 0x1073fa53 (39 nodes, so the per-block path from 0x1073fab1) | Walks the blocks in list order. A block's free set is the class minus the registers used in it (block+0x4C). The block joins the group of its **first predecessor in predecessor-list order** whose group still shares a free register (0x1073fbe3 to 0x1073fb92). Otherwise it tries its successors, otherwise it starts a new group. A group accumulates its blocks' used registers. |
| Split markers | second loop of 0x1073fa53, inserting through 0x1073ffc4 | Where a block's group differs from a predecessor's or successor's, a split marker (tuple kind 0x1B) goes at that edge: the split values are in memory there. |
| Availability | 0x1073e8f6 → 0x1073eb6e, 0x1073ee2d | Per split value: in a register at block entry = (union over the predecessors of in-register at exit) ∩ anticipated. A marker kills it. |
| Rewrite | 0x1073e8f6 → 0x1073f5d8 → 0x1073fe88 | Walks each block's tuples and each tuple's source operands **left to right**. An operand with no register piece available is turned into a memory operand (0x10702737). If the tuple cannot take a second memory operand (0x10722dd6 returns 0), a load (op 1) into a new temporary is inserted in front of it instead (the second 0x10702737 site, return address 0x1073fec0). |
| Second load | phase 0x107319ef (after colouring) | The other memory operand of the compare gets its load inserted right before the compare, after the first one. |

So in `cmp a, b` with both values spilled, **the operand converted to memory second gets the
early reload and is loaded first.** When both are converted in one batch, the walk is left
to right, so the right operand is loaded first: our default `mov eax,[old_w]; mov ecx,[w]`
for `w != old_w`. The left operand is loaded first only when it is still in a register piece
at that compare during the first batch and is spilled by a later batch.

## 2. The rule for this function

Measured on two compiles: ours without the no-op (`w != old_w`, 99.3) and meastes' with it
(MATCH).

1. Jump threading clones the final `if` per path and sends each arm straight to the first
   test whose variable it changed. The y test therefore has 8 jumpers plus the x test's
   fall-through.
2. The y test's predecessor list is in the order the threaded edges were made: by threading
   round, then block order within a round. The threading passes are the
   0x1070ac32 (CFG rebuild) / 0x1070b20b pairs inside the statement passes, with 0x1070a561
   between them.
   - Without the no-op, all arms are threaded in round 1:
     `Session y+=1, Session y+=7, subset y+=2, 0x102 y-=1, 0x103, 0x108, 0xbc y-=1, 0xbc 0x402, x test`.
   - With `if (type == 0x102) x += 0;` after the chain, an arm whose type is a known constant
     (0x102, 0x103, 0x108) decides that test and is threaded in round 1. The others (title
     block, 0xbc||0xbd) wait until `x += 0` is gone and the test with it, so they come in
     round 2: `0x102 y-=1, 0x103, 0x108, Session y+=1, Session y+=7, subset, 0xbc, 0xbc, x test`.
3. The Session y++ block follows a call block that clobbers EAX/ECX/EDX while ESI/EDI/EBX/EBP
   hold type, id, old_x and y, so the call block can share no register with the main group
   and starts group 3; the y++ block inherits it. With the Session arm first in its list,
   the y test joins group 3 while the x, w and h tests stay in group 2 (this is the earlier
   note's "the y test's label adopts the post-call state of its first jumper"). With the
   0x102 arm first, all four tests are in group 2.
4. A group change puts split markers between the y test and the w test. The marker at the
   w test's start kills w, so w and old_w are both memory at the w test in the first batch
   and are converted left to right: old_w gets the reload. Without the markers, w arrives in
   a register piece from the 0x6a0 arm (`x += 1; w += 1` jumps to the x test), carried
   through the x and y tests, so the first batch converts only old_w. The next batch
   spills w's piece, and w gets the reload: `mov eax,[w]; mov ecx,[old_w]`, the exe.
5. The h pair is right first in both forms: in the first batch h has no register piece at
   the h test (its only arm, `y += 7; h += 1`, is in group 4), so h and old_h are
   converted together, left to right.

In short: the exe's order needs the y test's **first predecessor in list order** to be a
block of the main group (not the Session y++ arm), which happens only if some call-free y
arm is threaded into the y test in an earlier threading round than the Session arms.

### Evidence

- Watchpoints on the w test's operands: without the no-op, w becomes memory at the first
  0x10702737 site and old_w at the second (reload). With it, the order is reversed, through
  the same call path (0x1072d5d9 → 0x1073ea30 → 0x1073f864 → 0x1073fe88).
- Batch trace: the first rewrite batch converts `cmp2 L (w)` and `cmp2 R (old_w)` without
  the no-op, but only `cmp2 R (old_w)` with it. With it, w's operand points at a split piece
  (a later node), which is spilled two batches later.
- Grouping dump at the end of 0x1073fa53: without the no-op the y test is in group 3 and its
  first predecessor is the Session y++ block (group 3). With it, the first predecessor is the
  0x102 `y -= 1` block (group 2), and so are all four tests.
- Predecessor lists of the y test traced over every phase from 0x1070ac32 to 0x1072d3ef:
  they never change after threading, and differ between the forms only in order.

## 3. Candidates

| Candidate | What the rule predicts | check.py |
|---|---|---|
| Bank, `old_w != w` | right-first reload, operands swapped | 99.8 / 99.6 |
| Natural `w != old_w` | right first (old_w loaded first) | 99.3 / 98.9 |
| meastes' `if (type == 0x102) x += 0;` after the chain | type-constant arms in round 1, Session arm later | MATCH |
| 0x6a0 adjustment moved after the chain: `if (type == 0x102 && id == 0x6a0) { x += 1; w += 1; }` (also nested, and `id ==` first) | a real statement stops the cloning of the final test | 41.3 / 79.6, 41.3, 66.0 / 83.1 |
| 0x10e arm as its own `if` after the chain (and `&&`, and with `old_w != w`) | the same: no threading past real code | 41.1 / 79.8, 41.1, 40.4 |
| 0x113 and 0x10e as a second chain after the first | the same | 41.1 / 78.7, 41.1 / 78.5 |

Diagnostics (not candidates: each has a no-op or dead statement), run to test the rule:

| Probe | Prediction | check.py |
|---|---|---|
| `if (type == 0x103) x += 0;` after the chain | the 0x102 `y -= 1` arm decides it, the title arms cannot: exe order | MATCH |
| `if (type == 0x10e) x += 0;` | the same | MATCH |
| `if (type == 0x102) h += 0;` | the same; any identity on x/y/w/h works | MATCH |
| `if (type == 0x102) x = old_x + (x - old_x);` | the same | MATCH |
| `if (id == 0x694) x += 0;` | the title arms know id == 0x694 and decide the test, so they come in round 1, while the 0x103 and 0x108 arms wait: our order | 99.3 (traced: round 1 starts with the Session arm) |
| `x += 0;` at the end of the title block, or unkeyed after the chain | no test block, so no second round | 99.3, 99.3 |
| `if (type == 0x103) id = 0;` (dead store) | removed before the first threading round | 99.3 |

## 4. What this leaves

The exe's order needs a test after the type chain that the call-free y arms can decide
(their type is a known constant) and the Session arms cannot. Its body must also be gone
before the second threading pass and leave no code. A real assignment there blocks
threading entirely (the 41% rows), and an empty body or dead store is removed before the
first pass. Only an identity on x/y/w/h fits, which C2 removes by algebraic simplification
between the two passes. No natural form of that kind was found. The only plausibly natural
spelling would be an adjustment by a named compile-time zero (`x += SOME_OFFSET` with the
constant 0), and nothing in the exe or the reference trees shows such a constant. The rule
also explains Robin's F27 (a y-first term order reverses the base twin's height pair): term
order changes which tests each arm can thread to, and so the predecessor order.

0x0060B950 stays at 99.8 with the bank. Nothing was committed or banked, and the
worktree's ownrdraw.cpp is back to main's.

## Method notes

- Breaking at a phase entry and walking the IL is enough to bisect a codegen difference:
  function at `[0x107ac380]`, decorated name at `[[fn]+0x18]`, blocks from `[[fn+8]]`
  (next at +0, first tuple +0x1C, end tuple +0x20, predecessor list +8 with entries
  {+4 next, +8 block}, successor list +0xC with entries {+0 next, +0xC block}), tuples
  (next +0, opcode +4, line +0x10 under `/Zd`, sources +0x18, destinations +0x1C), operands
  (kind byte +8: 1 = register candidate with node at +0x18, 2 = memory; symbol at +0x14).
- winedbg's gdb stub supports hardware watchpoints. A stack scan for return addresses in
  0x10701000-0x10798000 stands in for a backtrace, which gdb cannot unwind.
- Compiling a preprocessed copy (`/E` through check.py's compile) under the gdb stub takes
  about 2 seconds plus gdb overhead.
