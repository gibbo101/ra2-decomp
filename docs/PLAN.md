# Red Alert 2: a matching decompilation of Yuri's Revenge

Status, 21 December 2026: every function is matched or reconstructed: 99.9% of game code by size
matches (19,347 of 19,353 functions; the other 6 are reconstructed assembly), landed in batches module by module.
The pinned link in `tools/exelink/`, with the CD release's link metadata put back, rebuilds the
whole retail CD 1.001 file byte for byte (MD5 `937b14db…`). A native VC6 link
(`tools/exelink/verify_cd.sh`) reproduces it too, still with tool passes over the compiler's
objects; the work left there is removing those passes. A plain unpinned VC6 link of all 489
objects resolves every symbol, with none duplicated. `docs/rounds/` records each round.
`docs/REMATCH.md` records the last natural match and the remaining layout constraint.

## The goal

Rebuild the source of `gamemd.exe` (Yuri's Revenge 1.001) as C++ that the original
compiler turns back into the shipped bytes, function by function. Matched source is
readable and provably faithful.

## Scope: the game as shipped

Decided 11 October 2026.

- **Required: every function matches.** Every function's compiled bytes equal the
  original's, apart from bytes the linker fills in. The checker decides; nothing is called
  matched on judgement. This includes the 48 MASM objects (reassembled to match) and the
  third-party library code (linked as the original objects, not rewritten).
- **Goal, not a gate: a matching MD5.** The rebuilt `gamemd.exe` hashes to retail 1.001's
  `937b14db32f07ee47e92a8114ebdbdde`. That also needs data sections, BSS order,
  vtable/RTTI placement, link order, imports and resources to line up. Track it as a
  separate score next to the function count; the project ships without it if it proves
  out of reach.
- **No changes to the game.** No enhancements, features or bug fixes. Every bug, desync and
  bit of undefined behaviour stays as shipped. Matching enforces most of this by itself,
  because a fixed function no longer matches.

## The model: Byte Tactics (Total Annihilation)

<https://github.com/HectorBailey/byte-tactics>, announced on r/TotalAnnihilation in
October 2026. 100% matched: all 3,267 functions of `TotalA.exe` v3.1 (about 850 KB),
whole exe rebuilds to the shipped MD5, 5,630 commits.

How they did it:

1. **Compiler.** Read from the binary: Visual C++ 5.0 SP3, flags `/O2 /Ob2 /MT /Gz`,
   confirmed by matching the C runtime byte for byte.
2. **Function map.** Debug records left in the exe gave start, size and argument count
   for 3,782 functions.
3. **Agents.** Ghidra pseudo-C for every function; work split into GitHub issues of a few
   functions each. Claude Code, OpenCode and Codex agents claimed an issue, wrote C++,
   compiled with the real compiler under Wine, diffed against the original, retried until
   MATCH or no progress.
4. **Hand-on.** Cheap models for easy functions; stalled ones left with notes for a bigger
   model. Every working trick went into a shared guide. A human orchestrator re-checked each
   function before merge.

Their agent guide (`AGENTS.md`) in short:

- Claim: `gh issue list --label decomp --state open --search "no:assignee"`, self-assign,
  comment with timestamp and host.
- Per function: `tools/ctx.py <addr>` (disassembly, callees, calling convention, Ghidra
  pseudo-C); search `src/` for a matched look-alike to adapt; `tools/sources.py` /
  `tools/modules.py` pick the file (`src/<folder>/<module>_<address>.cpp`); loop
  `tools/check.py <addr>` until MATCH; `tools/checkall.py` for batches.
- Stuck = no score gain in 30 runs or 60 minutes. At 90% or better, `tools/permute.py`
  tries 15 minutes of meaning-preserving rewrites.
- Rules: touch only your issue's files; exact names from `data/symbols.csv`; no inline asm,
  `#pragma optimize`, hard-coded addresses or `volatile` tricks (Westwood's own asm, copied
  unchanged from the TibSun archive, excepted); MATCH only when the checker
  says so.
- One PR per issue with a table: address, model, result, best %, check runs, notes.
- Layout: `toolchain/msvc5-sp3/BIN/CL.EXE`, `orig/TotalA.exe`, `build/scratch/<addr>/`.
  The setup script fetches the compiler; the player brings the game.
- Licence: tooling MIT, reconstructed `src/` under no licence.

## What we have that they didn't

### OpenTS is most of the way there already

[OpenTS](https://github.com/OpenTS-Developers) is a per-function matching
reconstruction of Tiberian Sun 2.03. Its
`docs/RATIONALE.md` says the goal was "to binary-match every function, the data they
reference"; about 500 functions don't match and most data sections don't. It also says
a future RA2 decompilation may reveal how to match some of those.

Yuri's Revenge is the Tiberian Sun engine carried forward: `gamemd.exe`'s debug record
still names the image `SUN.exe` with `tsun.dbg`. So a large share of YR's functions
will be OpenTS functions with RA2 edits, and OpenTS also gives us:

- module file names and order (recovered from debug strings and the alphabetical link
  order; RATIONALE.md explains the method);
- class layouts, enums and the `.hh` definition-header scheme;
- string and dialog names, many of which it recovered *from* RA2's string table;
- a working toolchain recipe: Rich-header compiler identification, Ghidra-style pseudo-C,
  objects split from the binary, and [objdiff](https://github.com/encounter/objdiff) for
  comparison.

Read `RATIONALE.md`'s "Why the binary does not match exactly" before scoping: MSVC-era
inlining, `static const` values, BSS ordering by name hash, include order and vtable/RTTI
placement are the known traps, and a whole-exe match may be out of reach without the
original `.dbg`. That is why this project requires per-function matching, as OpenTS chose, and
treats the whole-exe MD5 as a goal (see "Scope").

### The YR modding community's maps

- **YRpp** (Phobos-developers on GitHub): reverse-engineered headers for `gamemd.exe`
  1.001, class layouts and function addresses, built up over about 20 years. The starting
  `symbols.csv`.
- **Phobos** and **Ares**: engine extensions hooked into `gamemd.exe` via Syringe. Their
  hook sites document what many functions do.
- **Vinifera** (Tiberian Sun's equivalent of Phobos) and its TSpp headers: the TS-side
  cross-check.

### The Westwood lineage in the open

[EA's GPL source](https://github.com/electronicarts) for TD and RA (CnC_Red_Alert,
CnC_Tiberian_Dawn), Renegade (CnC_Renegade, sharing `wwlib`) and Generals
(CnC_Generals_Zero_Hour, same compiler era). Many RA2 classes are the RA classes grown up: same names, same patterns.

### Other matching decomps to learn from

- [homm1-decomp](https://github.com/sushi-shi/homm1-decomp) (Heroes of Might and Magic 1):
  the closest prior art. Built with **VC6 SP5 under Wine**, agent-driven (`AGENTS.md`,
  `CLAUDE.md`, `.claude/`, `.agents/skills/`), complete: 1,057/1,057 functions in
  `HEROES.EXE` and 489/489 in `EDITOR.EXE`, and both exes rebuild byte-identical to retail.
  `homm1 build verify` checks every gate including the linked-exe byte compare, in a
  "strict data references" mode. Proof that a whole-exe VC6 match is reachable; about a
  fifth of YR's size. Its author reports Opus 5.5 reaching byte-exact output with clean
  names and little hand-holding.
- [reccmp](https://pypi.org/project/reccmp/) (from the LEGO Island decomp, MSVC 4.20):
  the most mature open toolset for MSVC matching. Functions are tied to addresses by
  source comments (`// FUNCTION: <module> 0x...`); it compares original against rebuilt
  using the rebuilt PDB and reports per-function accuracy. Its maintainers note that an
  unused inline or enum added to a header shifts the codegen of about 5% of functions:
  OpenTS's include-order trap again.
- [Open-BFME-1](https://github.com/Open-BFME/Open-BFME-1) (Battle for Middle-earth 1,
  MSVC 7.1, GPL-3): an AI agent fleet pushing one verified function per commit, 59k
  commits by October 2026; progress self-reported, anywhere from 8% to over 50%. Different
  compiler and engine (SAGE, ported from Generals source), so no code carries over; its
  `AGENTS.md` and `docs/matching.md` are the reference for agent logistics. Taken from it:
  relocation targets are checked, not just skipped, and attempts are logged and near misses
  banked (spike steps 4 and 6 in `history/campaign.md`); unproven functions keep
  address-based names ("Name precedence", same file); a vague agent prompt "produced zero
  progress" in six measured sessions.
  Not taken: it commits its compiler and the retail exes, and its 218 tools and 40-60
  minute full gate are a warning about tooling sprawl.

### Further references

- **ModEnc** (RA2/TS INI wiki): every `rules.ini` tag is a string the INI readers look up,
  so tags map almost directly to member names.
- **XCC Utilities source**: open parsers for MIX, SHP, VXL, HVA, CSF and maps; confirms
  what the file-format functions do.
- **CnCNet's YR spawner and patches**: more reversed addresses, mostly networking and
  startup.
- **DirectX 7/8 SDK and WOLAPI headers**: needed to compile at all, since struct layouts
  must match the era. WOLAPI may already be in EA's Renegade release.
- **VC6 CRT/STL Function ID (FLIRT) signatures** for Ghidra: tag the ~200 prebuilt library
  objects so no agent spends effort on them.
- **`game.exe`** (RA2 without YR), already installed: a second build of nearly the same
  code five months earlier. Diffing a function across both separates compiler quirks
  from source differences.
- **The Phobos / C&C Mod Haven Discord**: twenty years of IDA and Ghidra databases for
  `gamemd.exe` may be shareable, and it's the place to test the community's feeling about
  a matching decomp early.

## The binary (measured 6 October 2026)

Steam install: `steamapps/common/Command & Conquer Red Alert II/` in the Steam library
(app 2229850).

| | `gamemd.exe` (YR) | `game.exe` (RA2) |
|---|---|---|
| Size | 5,286,208 | 5,077,312 |
| MD5 | `2a1307f6f57c9c492f985b4e3afb88e6` | `799c80c40f28a350b64e52f44f02ea9a` |
| Link date (UTC) | 2001-10-31 01:30:54 | 2001-06-06 23:25:33 |
| Linker | 6.0 | 6.0 |
| `.text` | 4,060,045 bytes | 3,769,805 bytes |
| Debug record | MISC: `tsun.dbg`, `SUN.exe` | same |

The Steam copy is the 1.001 build YRpp and the recomp target; confirm the MD5 against
YRpp's before starting. No FPO records, so unlike TA the exe does not hand over function
bounds: take them from YRpp, the recomp's catalogue, and Ghidra.

Rich header of `gamemd.exe`, decoded with the VC6-era product IDs (verify the names
against a current Rich-header table):

| Product ID | Build | Objects | Likely meaning |
|---|---|---|---|
| 11 (C++ compiler, VC6) | 8447 | 513 | the game's own C++ modules |
| 10 (C compiler, VC6) | 8447 | 1 | one C module |
| 10 / 11 | 8168 | 189 / 12 | prebuilt libraries (CRT and the like), VC6 RTM |
| 14 (MASM 6.13) | 7299 | 48 | Westwood's assembly: blitters, LCW, etc. |
| 19 | 8022, 8034 | 13, 27 | third-party library objects, to identify |
| 4 (linker 6.0) | 8447 | 15 | |
| 1 (imports) | 0 | 338 | |
| 12 / 6 | 7291 / 1735 | 18 / 1 | alias objects, resource converter |

So the compiler is VC6, `cl` 12.00.8447 (a VC6 service pack; pin down which). Flags still
to find, by matching CRT functions as Byte Tactics did. About 513 C++ modules is a fair
first count of source files. The 48 MASM objects are reassembled, not decompiled.

The MD5 goal needs the whole toolchain the header records, not just `cl`: the prebuilt
libraries at build 8168 (VC6 RTM CRT), MASM 6.13.7299, the product-19 third-party objects,
and linker 6.00.8447. The PE timestamp and checksum must also come out identical. The
565 KB `.rsrc` (EA's dialogs, icons and strings) cannot go in the repo, so the build
extracts it from the player's own exe.

No DRM wrapper (checked 11 October 2026): the exe has only `.text`, `.rdata`, `.data` and
`.rsrc`, none of SafeDisc's extra sections or helper files. Westwood's own CD lookup is
still compiled in (`Calling Force_CD_Available`, `Init CDROM`, `TXT_INSERT_CD_DIALOG`), the
same logic as `Force_CD_Available` in EA's GPL Red Alert source. The rebuild matches it like any
other code. It is plain game logic, not protection, but tag those functions in the queue
so a refusal goes to a by-hand batch instead of stalling a bulk run.

**The Steam exe is not pristine 1.001** (found 11 October 2026). Ares identifies YR builds
by whole-file size and CRC-32: 1.001 retail CD is 4,813,072 bytes, CRC `0x098465B3`;
First Decade `0xEB903080`; Ultimate Collection (Origin) 4,816,864 bytes, `0x1B499086`;
all share link timestamp `0x3BDF544E`. The Steam exe has that timestamp but is 5,286,208
bytes with CRC `0xA3F19485`, and its PE checksum is stale, so it was changed after
linking:
- **Code patched in place.** The CD-drive scan at 0x4E60E1 (a loop over drive letters
  'a' to 'z') has its loop branch overwritten with `nop`s; 0x751C8E has six bytes
  blanked; the function at 0x55CFD0 starts with `nop`s and jumps over its own body. These
  are the sites found so far, from stray `nop` runs; others may not leave `nop`s.
- **Resources replaced.** `.text`, `.rdata` and `.data` sit at the same file offsets as a
  4.8 MB exe would have them; the growth is all in `.rsrc` (565 KB against about 100 KB).

So patched functions cannot match compiled source, and the MD5 goal as written (the Steam
exe's) needs EA's post-link patch reproduced. A pristine 1.001 would be the clean target,
but Westwood's 1.001 patch (`YR1001EN.EXE`, 2.38 MB) is an RTPatch 5.20 binary diff that
only updates an installed retail 1.000 `gamemd.exe`; it does not carry the exe.

**Decided 11 October 2026: the target is the Steam exe** (replaced on 8 November by
retail 1.001, below).
- The source is Westwood's 1.001, CD check included; the source is still the game as shipped.
- Each EA patch site is recorded in the repo: address, the bytes Westwood's code would
  have, the bytes EA wrote, and the evidence. EA likely changed more than the CD check
  (compatibility for newer systems), so sites also surface during matching: a function
  that differs from the Steam bytes only in a small patch-shaped spot.
- The checker counts a function as matched when its only differences lie at recorded
  sites. The whole-exe build applies EA's patches after linking, as EA did, so the MD5
  goal stays the Steam exe's.
- A clean 1.001 copy can still replace the guesswork later: Ares' size and CRC verify
  one if the community has it.

**The First Decade's exe, 11 October 2026.** TFD's `gamemd.exe` (from archive.org's TFD
disc image, kept only in `orig/gamemd-tfd.exe`) is Ares's "1.001 (TFD)": 4,813,072 bytes,
CRC `0xEB903080`, the CD build's size and timestamp, retail-sized resources. Its code
differs from Steam's in only 118 bytes across 12 functions, nearly all the CD check:
five `counter` functions and one at 0x4A80D0 stubbed to `mov al,1; ret` and the like,
`GetDriveType == DRIVE_CDROM` tests blanked in GDlgSupp, MainLoop and voc, branches forced
in netdlg2 and voc. Where TFD holds compiler-shaped code, its bytes are the original:
those 21 code sites, plus Steam's "TUC" (Ultimate Collection) version suffix and a 2-byte
`.rdata` size field, are now `data/exe_patches.csv`, and the function map is built on the
restored code (three stubs had faked function boundaries). TFD carries its own no-CD
patch at 0x4A81D7/0x4A820D, where Steam has the compiler's code; any edit TFD and Steam
share stays invisible to this comparison. TFD's TS and RA2 exes are kept too
(`orig/ts-game-tfd.exe`, `orig/game-tfd.exe`); TFD's TS exe carries two extra
`stxt` sections, a SafeDisc wrapper.

**Retail 1.001 is the target (8 November 2026).** A retail Yuri's Revenge disc carries
`gamemd.exe` 1.000 (4,808,976 bytes, CRC `0xB701D792`, linked 2001-08-23), loose in its
`Install` folder. Westwood's official 1.001 patch (`YR1001EN.EXE`, RTPatch 5.20), applied
under Wine to an install laid out from that disc, gives 4,813,072 bytes, CRC `0x098465B3`,
MD5 `937b14db32f07ee47e92a8114ebdbdde`: Ares' pristine retail 1.001, with the same link
timestamp as Steam's and TFD's. Compared with it outside `.rsrc`:
- Steam's exe differs only at the sites already recorded, so EA made no edits that the
  `nop` hunt missed.
- TFD's differs at three: its no-CD patch in `GetCDNumber`, and a stub over
  `CopyProtection::CheckProtectedData` at 0x0049F7A0, where the recorded original had been
  TFD's stub rather than Westwood's code.

So retail 1.001 replaces the Steam exe as the target, and any of the three builds serves
as the player's copy. `data/exe_patches.csv` lists each build's sites (`build` column:
`steam` or `tfd`) with the retail bytes, and `tools/exebuild.py` identifies the player's
exe by SHA-256 and puts those bytes back before the map is built or a function is
compared. The three give identical function maps and checker results. A Steam or TFD
copy of the rebuilt exe follows from retail's by writing that build's bytes and
resources back after linking.

Scale against Byte Tactics: `.text` is about 4.8 times TA's whole exe. The recomp project
counted about 24,900 functions and 954 classes in `gamemd.exe`, including library code.

## Other RA2 projects

- [meastes/redalert2-decomp](https://github.com/meastes/redalert2-decomp): a matching
  decompilation of base Red Alert 2 (`game.exe` 1.006, a disc build), VC6 under Wine and
  agent-driven, linking the whole exe with original bytes for what is still unmatched;
  GPL-3.0-or-later. Many YR functions are byte-identical to RA2's apart from addresses,
  so matched source carries over in both directions.
- [mischa85/RedAlert2](https://github.com/mischa85/RedAlert2): a byte-for-byte rebuild of
  base Red Alert 2 1.006; GPL-3.0. Its matches name YR functions that compile from the
  same source, with the RA2 address and instruction similarity recorded in data/names.csv.
- [RobinDigitalPro/ra2-1001-decomp](https://github.com/RobinDigitalPro/ra2-1001-decomp): a
  matching reconstruction of base Red Alert 2 1.001 under VC6, with 17,779 functions
  byte-identical (list in `metadata/level2_functions.json`); GPL-3.0-or-later. Its
  matches are twins of many YR functions, so their source shape is evidence for ours.
- [redalert2-recomp](https://github.com/sp00nznet/redalert2-recomp): static
  recompilation of `gamemd.exe` to 5.8M lines of machine-lifted C. Playable (menus,
  skirmish, both campaigns), D3D11 presenter, 2× voxel units. Windows only. The lifted C
  is generated locally, never distributed. Useful for its function and class catalogue.
- [VERA20k](https://github.com/ckbk456/vera20k): a Rust rewrite of the YR engine, one
  mechanic at a time, aiming at 30 players and 20,000 units.
- A Codex (GPT-5.6) behavioural rebuild of YR, 624k lines of C++ in 26 days, about
  $400, September 2026
  ([Incrypted](https://incrypted.com/en/codex-recreated-the-video-game-red-alert-2-in-26-days-without-the-original-source-code/)).
  Matched by watching, not by bytes; no public repo found.
- OpenRA's RA2 mod: a separate engine reading the assets.

## Legal footing

EA released TD, RA, Renegade and Generals as GPL and has not released TS or RA2.
Reverse-engineered reconstructions of this engine family are published openly and stay
up: OpenTS ships builds from a public GitHub org with a Patreon; Ares, Phobos and
Vinifera have published reverse-engineered YR and TS code for years. Follow the same
footing:

- no game files, no compiler binaries in the repo; the player brings the game, a setup
  script fetches the compiler;
- source code only: the README says plainly that you must own the game to build or run
  anything, and that the project is not affiliated with EA;
- private through the spike. The OpenTS Discord already favours byte matching (October
  2026: "verify identical ASM with the same compiler and options" is how to do it) and is
  cool on non-matching AI ports and the recomp, so open with the checker, not with the
  agents.

**Licence, decided 11 October 2026: `src/` and `include/` GPL-3.0-or-later, tooling and
data MIT** (`COPYING.md`, `LICENSE`, header convention in the README). Tier 0 compiles
OpenTS's functions unchanged, and Westwood's GPL'd wwlib code is the source of many
matches, so the game source must be GPL-3 anyway; a no-licence stance like Byte
Tactics' would mean keeping agents away from OpenTS, its biggest head start. GPL-3 also
matches OpenTS, Vinifera and Phobos. No
licence choice changes EA's position; the footing above does that work.

YRpp and Ares carry no licence file: use them for facts (addresses, layouts, behaviour),
never paste their headers verbatim.

## Rounds

The record of every round of batches and every set of merged pull requests, newest
first:

- [December 2026](rounds/2026-12.md)
- [November 2026](rounds/2026-11.md)
- [October 2026](rounds/2026-10.md)

Before the first round: the toolchain spike, the first measurements and the agent line-up,
in [How the match was made](history/campaign.md).

## Playtest install

Matching never runs the game: the checker diffs against a copy of the original in `orig/`.
A second install is only for playing the rebuilt exe, and is needed once the build links a
whole `gamemd.exe`, not before.

- **Never touch the Steam install.** Steam's file verification or an update restores the
  original exe without warning, and the Steam install is the untouched reference.
- **Copy the whole folder** (1.9 GB) to a gitignored location. Keep Steam's extras:
  `ddraw.dll` (DDrawCompat, the renderer fix), `wsock32.dll` (IPXEmu, for LAN play) and
  the INIs, so the copy behaves exactly like the Steam version.
- **Launch `gamemd.exe` directly** as a non-Steam game under Proton, or from a script.
  Steam's own entry goes through the `RA2MD.exe` launcher; confirm `gamemd.exe` starts on
  its own.
- **Baseline first.** Run the original `gamemd.exe` from the copy before swapping ours in,
  so any difference is down to the build. After that the copy is an A/B rig: the same
  folder, swapping between the two exes.

## Open questions

- A naming pass after the match: give the 1,029 matched functions with address names
  (`FUN_`) and the 892 `DAT_` globals in the source real names from TibSun, the other RA2
  trees, RTTI and their use.
- Does `game.exe` (RA2 without YR) share enough to be worth matching too, or is YR the
  only target?
- Is there any surviving `tsun.dbg` or `gamemd` debug build?
- Can the native link reproduce the CD file without tool passes over the objects (COMDAT
  and RTTI section order, `.bss` offsets, assembly alignment, staged imports)?
