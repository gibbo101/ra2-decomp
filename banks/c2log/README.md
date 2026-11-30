# c2log: VC6 C2's register ranking for one function

A local tool, never committed (build/ is gitignored). `BIN/` is a copy of
`toolchain/vc6sp3/BIN` whose C2.DLL alone is patched with logging stubs. The rule it
exposes is in `build/coord/c2_alloc_model.md`; the column names below use that file's terms.

## Run

From the main checkout, pointing at a worktree:

    uv run banks/c2log/c2prio.py FILE.cpp TARGET --worktree /path/to/another/checkout

Or from inside a worktree, which is then the default checkout:

    uv run <checkout>/banks/c2log/c2prio.py FILE.cpp TARGET

- TARGET: an annotated address (`0x0056D100`), a decorated name, or a substring of one (toys).
- The file is compiled by the checkout's own `tools/check.py` (`compile_source`, so the same
  FLAGS, header staging and include paths) with `/Zd` added for line numbers. CL.EXE comes
  from `BIN/` and runs through `wcl`, which sources the checkout's `tools/wineenv.sh`, so it
  uses that checkout's Wine prefix. The log goes to a fresh temporary directory per run
  (`C2LOG_FILE`), so parallel runs do not collide.
- The file is also compiled the plain way. The tool prints check.py's score and says whether
  the instrumented code is identical to the plain compile's.
- Options: `--blocks` prints each block's references and every node's priority terms.
  `--passes` prints the re-run passes after splits. `--asm` prints our code and `--diff` the
  check.py diff. `--nozd` drops /Zd. `--fast` skips the plain compile (needs a name target).
  `--raw F` saves the raw log.
- A real function takes about 2 to 3 seconds.

## Output

**Blocks** (first priority pass, program order): `depth` is the loop depth (block+0x6E),
`w` = 1 << depth, `n` = n_B (distinct class nodes referenced in the block, defs and
non-candidates included), `n*w` is the block count. `referenced` lists the nodes with a
reference here and `carried` the nodes live through it without one (each loses n*w).

**Ranked values**: the nodes inserted in the sorted list, in colouring order.
- `id` is node +0x1C.
- `value` is a constant's value, a local's or parameter's name, or for anything else
  `temp kN @line source`, where kN is the symbol kind and the line is its first definition.
  For a constant, the line is where its node is first defined.
- `refs` is the reference count (+0x24), `priority` +0x0C, `benefit` +0x3C and `tie` the
  tie key +0x40 (equal priority: larger first).
- `allowed` is the node's register set (+0x20). A value live across a call loses EAX, ECX and EDX.
- A note appears if the sum of the logged block terms differs from the logged priority.
  In every test the sum matched.

**Never ranked**: nodes that were referenced but never inserted. They were dropped by
the pre-filter or merged by copy elimination. A temporary that lives across a call inside one
statement is not a node at all and appears nowhere.

**Colouring order**: each pop in order. `new` marks a split piece, and a split line marks
where the priority pass re-ran. `register` is the chooser's pick. `spill/split` means
benefit < 1. `scores` is the chooser's table in try order (lowest wins, ties go to the
earlier register), and `*` marks the registers the node may take.

**Registers at the end of colouring**: the hash-table walk at the end of colouring.

## Validation (fable2, 30 Nov)

| Case | Model | Tool |
|---|---|---|
| x9: a,b,c,d used 4,3,2,1 times across a call | 50/50/40/30/20 with the parameter; ESI, EDI, EBX, EBP | p 50, a 50, b 40, c 30, d 20; a ESI, b EDI, c EBX, d EBP |
| tb1 | a and b both 8; b (later block) wins | 8/8; b ESI, a EDI |
| pv0/pv1/pv2 | a 12, 11, 10 against b 12 | a 12, 11, 10; ESI goes a, b, b |
| nested loops | w = 1, 2, 4 | w 1, 2, 4 at depths 0, 1, 2 |
| 0x0056D100, bank _p2 spliced into map.cpp | tozone 20, tie 99, takes ESI; from (19) splits this and mzone into pieces of 20 with ties 4 and 3, which take EDI and EBP | the same: node 12 tozone 20/99 ESI; node 7 from 19; pieces 24 (this, tie 4) EDI and 23 (mzone, tie 3) EBP; check.py 93.5 / 94.3 |
| 0x0060A5B0, bank _p3 (form A) | data (node 6) 92, id (node 23) 91; data ESI, id EDI | node 6 data 92 ESI, node 23 91 EDI; 95.6 / 99.7 |
| the same with `bool animated = false;` at the else start (form B) | data 88, id 91; id ESI, data EDI; animated node 34 at −81; data loses 2 in the test block (n 3 to 2) and 2 in the else-start block (n 3 to 5) | the same, block by block; 72.3 / 66.4 |

The instrumented code was identical to the plain compile's in every case. Two runs in fable2
and one in fable4 (its own prefix), started together, gave the same output as runs made one at a time.

## Rebuilding the DLL

`python3 banks/c2log/patch/mkpatch.py` needs nasm. It reads the main checkout's
`toolchain/vc6sp3/BIN/C2.DLL` (checked by SHA-256, never written), assembles
`patch/cave.asm` into the free space at VA 0x10798200, raises the .text VirtualSize to
0x98000, and checks the original bytes at every hook site before it writes `BIN/C2.DLL`.
Its FILE* and flags are at 0x107ab800 to 0x107ab80c.

The hook table is the model's, plus one change and two additions:
- The model's register-choice hook at 0x10724744 replaced 11 bytes. But the empty-class
  path jumps to 0x10724748, which is inside the patched jump. The hook is now at 0x10724748
  (7 bytes, `lea eax,[edi*8]`): both paths reach it, with ebx = node and edi = register.
- An extra hook at 0x10722463 marks each priority pass and its class.
- The descriptions come from the node's symbol (node +0): its kind is byte +4, a constant's
  value is at [[sym+0x28]+0xC], and a local's (kind 4) or parameter's (kind 5) name is
  at [[sym]+0x18].

## Limits

- Kinds other than constants, locals and parameters (3, 7, 0xA and others; field or
  memory webs and compiler temporaries) have no name, only their first line. A line
  inside inlined code is the call site's line.
- The line base is the function's declarator line, found from the annotation (address
  targets) or by name (others). It is a guess for multi-line declarators and overloads.
  The raw deltas are relative to it.
- Only the first pass is broken into terms by default. After a split, only the new
  pieces' priorities are shown (in the pops); `--passes --blocks` gives their terms.
- The stubs assume C2.DLL loads at its preferred base (0x10700000), as it does under Wine.
  If it were relocated, the patched sites would break.
- The chooser's score is logged as totals per register. Which interfering node contributed
  what (copy preferences, the 100 * benefit term) is not broken down.
- A pre-filtered node that is gone by the end of colouring shows no refs or benefit.
