# How the match was made

The plan's working record from the first session to the start of the batches: the
toolchain spike, the first measurements and the agent line-up. It is kept as written
at the time; `docs/PLAN.md` holds the current method and state, and `docs/rounds/` the
record of every round after it.

## First session: the spike

1. **Toolchain. Done 11 October 2026.** No original disc is available, so the compiler is
   downloaded, the same way the other decomps get theirs. `tools/setup_toolchain.sh`
   fetches the base VC6 disc and the SP3 disc, checks both against pinned SHA-256s, lays
   SP3's compiler files over the base `VC98/` tree in the gitignored `toolchain/vc6sp3/`,
   checks the installed compiler and linker files against pinned SHA-256s, and runs the
   gate. `tools/wcl` runs `cl` under Wine (`tools/wlink` and `tools/wlib` the linker and
   librarian), with the repo mapped to drive `Y:` because the compiler's output depends on
   the paths it sees (Byte Tactics measured this). The compiler is never committed.
   - **Gate: an object's `@comp.id` reads product 11, build 8447,** the Rich header's entry
     for the game's 513 C++ modules (`tools/compid.py`). Not the `cl` banner: no service
     pack updates `CL.EXE`, so it prints 12.00.8168 whatever sits behind it.
   - **What SP3 changes**, read from `sp398ent.inf` and the files' version info:
     `C2.DLL` 12.00.8447 (the code generator, shipped disguised as `msvcep.dll` in
     `VS6SP3_1.EXE`, and the only file that sets the 8447 stamp), `C1.DLL` and `C1XX.DLL`
     12.00.8472, `LINK.EXE` 6.00.8447, `CVTRES.EXE` 5.00.1736, the CRT libraries (`LIBC`,
     `LIBCMT`, `MSVCRT` and debug variants), `ATL`, `OLEAUT32` and `UUID` libs and
     `OLEAUTO.H`. All but `C2.DLL` sit in `VS6sp3_4.cab` inside `VS6SP3_5.EXE`. `CL.EXE`,
     `LIB.EXE` and `MSPDB60.DLL` stay at the base disc's 8168. The setup script installs
     the whole SP3 set, as SP3's installer would have on Westwood's machines. On a probe
     the 8168 and 8472 front ends emit identical objects; if a function ever differs
     between them, that is the place to test. They also give identical objects and inline
     decisions for the five functions stuck on inline budget (Load_Settings,
     Generate_Random_Map, Closest_Free_Spot, DefaultHandler, ListBoxHandler), so the front
     end is ruled out there.
   - The same package holds two other `C2.DLL` builds for other editions (`msse.dll`
     11.99.8447, `intro.dll` 11.98.8447); not ours. Linker 6.00.8447 matches the Rich
     header's product-4 entry.
   - Sources (archive.org). SHA-256 pinned in the script for the two discs used; SP4 and
     SP5 are not kept (re-fetch them from the table if needed):

     | What | Item | File | SHA-256 |
     |---|---|---|---|
     | Base VS6 Enterprise CD1 | `en_vs6_ent` | `en_vs6_ent_cd1.iso` (643 MB) | `d38250b8…ae0347` |
     | SP3 (May 1999) | `ms-technet-tnsb9908` | `TNSB9908.iso` (594 MB), in `VSTUDIO/SP3/` | `f3eefbd0…a004a928` |
     | SP4 (reference) | `X05-86592` | `2000-08_X05-86592_X05-78367_vs6sp4.7z` (379 MB) | `09ea2026…82ba831` |
     | SP5 (reference) | `vs6sp5` | `vs6sp5.exe` (136 MB) | `10a83404…6a604` |

     Downloads retry with stall detection (`curl --speed-limit 10240 --speed-time 30 -C -`):
     archive.org transfers stall on network changes and resume cleanly.
   - MASM 6.13 (build 7299) is only needed for the 48 assembly objects; source it later.
   - Risk: Open-BFME reports Ubuntu 24.04's Wine 9.0 (the one here) hanging MSVC 7.1's
     `cl.exe` on some files. Not seen with VC6 yet. If it happens: WineHQ 11, or
     [Wibo](https://github.com/decompals/wibo), a small Win32 loader that is also faster
     per compile.
2. **Flags. Done 11 October 2026: `cl /c /O2 /Ob2 /Gr /GR /MT`.** The CRT is linked as
   prebuilt objects, so matching it only identifies the library. The flags came from
   compiling Westwood's own code and diffing it against the exe:
   - **/MT, SP3's LIBCMT.** No CRT DLL is imported; the entry point is LIBCMT's
     `WinMainCRTStartup`. Base and SP3 LIBCMT differ only in `strftime.obj` and
     `tzset.obj`, and the exe holds SP3's (`__Strftime` and `_cvtdate` match only SP3's).
   - **/O2 /Ob2.** `RawFileClass::Open(name, rights)`, `Size`, `Bias` and `Seek` (464
     bytes, with `Raw_Seek` auto-inlined twice) match byte for byte, from wwlib's source
     as OpenTS and Renegade carry it, on the first compile. /Ob1 does not inline
     `Raw_Seek`; /O1 and /G6 change the code; /G5 is the same as the default blend.
     /O2 also implies /Gf, which fits: game string literals are pooled into `.data`.
   - **/Gr.** Static members such as `CampaignClass::FindIndex` (0x46CC90) take their
     argument in ECX and return with a plain `ret`, and the game's qsort comparators are
     marked `__cdecl` explicitly. /Gr reproduces `FindIndex` except for one register
     choice (EAX against ECX for the element pointer): a source-shape question for step 6.
   - **/GR, no /GX.** 962 RTTI type descriptors, no `__CxxFrameHandler`; the only
     exception frames are `__try` blocks (`_except_handler3`, mostly CRT, one game
     function at 0x6BB9A3).
   - **No /Op, no /QIfist.** `ObjectClass::Is_Red`-style health check at 0x5F5CD0 (double
     compare against `Rule->ConditionRed`) matches without /Op. Float-to-int goes through
     2,029 calls to a helper at 0x7C5F00, which is not LIBCMT's `__ftol`: the linker took
     `__ftol` from another library first. Identify it before the whole-exe link.
   - Still to confirm when a function needs it: `/Zp` (default 8 assumed).
   - **Most MASM objects are the CRT's.** LIBCMT carries 73 MASM 6.13.7299 objects, and
     the code of 34 of them is in the exe (`memcpy`, `strlen`, `stricmp`, `llmul`,
     `chkstk`, the x87 helpers and so on), linked prebuilt. So at most about 14 of the Rich
     header's 48 MASM objects are Westwood's or third-party assembly, far less MASM work
     than "Scale" assumed.
3. **Symbols.** Pull YRpp's addresses and class layouts into a `symbols.csv`; cross-check
   function bounds with Ghidra. **Done 11 October 2026.**
   - `tools/yrpp_symbols.py` extracts YRpp's facts (address, kind, qualified name,
     convention, header) into `data/symbols.csv`: 1,808 functions, 511 globals, 22 vtable
     constants, 103 import slots. Two of its function addresses are wrong (they fall
     inside other instructions: `MPSiegeClass::SpawnBaseUnits` 0x5CAA50,
     `TeamTypeClass::CanRecruitUnit` 0x6F1320).
   - `tools/functions.py` maps every function into `data/functions.csv`: 19,826 starts,
     each with its evidence (alignment padding, call target, vtable or callback pointer,
     YRpp, Ghidra). VC6 pads game functions with `nop` to 16 bytes, which alone finds
     about 18,000; a start without padding must follow a return, jump, no-return call or
     switch table. It re-synchronises its sweep after the switch tables VC6 keeps in
     `.text`, and drops 158 data values that only look like code pointers.
   - `tools/yrpp_layouts.py` has clang lay out YRpp's classes with the Microsoft 32-bit
     ABI (MinGW's headers, MSVC record layout; an Itanium-ABI first version put members
     in a base's tail padding, which MSVC never does) and writes `data/layouts.csv`: 283 classes, 4,966 members and
     bases with offsets and types. YRpp's 50 `sizeof` assertions all hold, and the
     offsets used by the functions matched in step 2 agree (`RawFileClass::Handle` +0x14,
     `ObjectClass::Health` +0x6C, `RulesClass::ConditionRed` +0x1708). Names are YRpp's;
     Westwood's take precedence when known.
   - Ghidra 12.1.4's default analysis (`tools/ghidra.sh`, 93 s) finds only 8,584
     functions: it misses most code reached only through vtables. Where it does find a
     function, its extent equals the map's for 8,114 of 8,581.
4. **Checker. Done 11 October 2026.** `tools/check.py <file> [addr]` compiles a source
   file with the step-2 flags and checks every function annotated `// FUNCTION: 0x...`
   on the line before its definition. Written on Byte Tactics' design (their checker
   is tied to their project; the core is small): length from `data/functions.csv`,
   EA's patch sites restored from `data/exe_patches.csv` first, a diff of the
   disassembly when it fails. `tools/checkall.py` re-checks everything under `src/`: the
   merge gate. reccmp needs a linked exe and a PDB, objdiff a split original; both fit
   step 5 better. Verified on the step-2 functions: the four `RawFileClass` ones and
   0x5F5CD0 MATCH, `CampaignClass::FindIndex` shows its one register difference, and
   swapping `GetLastError` for `GetTickCount` (identical bytes) reports WRONG TARGETS.
   `tools/libmatch.py` places 558 LIBCMT functions from 216 objects and the 365 import
   thunks the linker takes from the import libraries (`data/library.csv`), so CRT and
   DLL calls are verified by name and the queue can skip prebuilt code; the thunk table
   starts at 0x7C8362 and the CRT block at 0x7C8A8E.
   - Linker-filled bytes are not compared, but what they point at is: a jump or table
     must land at the same place in the function, a string literal or constant must equal
     the original's target bytes, a call or global must reach its known address. A name
     with no known address yet is reported as unverified, not as a mismatch.
5. **Module layout and a data probe.** Rescoped 11 October 2026: the whole-exe build
   moves after the spike (see "After the spike"), since it prices nothing and has little
   to link yet.
   - **Layout, drafted:** `tools/modules.py` writes `data/modules.csv`. The exe keeps 74
     of Westwood's `__FILE__` paths (`D:\ra2mdpost\Techno.CPP`), and the functions using
     them show modules linked in case-insensitive alphabetical order, as OpenTS found for
     TS. Most modules also end with the same 23-byte initialiser: a common header defines
     a static 16-byte object, so every module including it gets its own copy and
     initialiser (312 of them; none falls inside any of the 73 anchored modules). Those
     cut the code into 313 segments of about one module each. Names come from the
     `__FILE__` paths, OpenTS's class-to-file map and RTTI (each virtual belongs to the
     most basic class whose vtable holds it), kept only in alphabetical order and never
     spanning a segment end: 14,348 of 19,283 game functions are named; 4,935 are not,
     mostly whole segments with no evidence yet (the twelve before `abstract`). Direct
     calls barely help (8% go to a function within 20 places).
     Corrected 27 October 2026: the 23-byte initialiser and the header's 13-initialiser
     run start a module rather than end one, since a compiled object emits its header
     initialisers first; `tools/modules.py` now cuts before them and, with four new kinds
     of evidence, names 18,044 functions, leaving 62 provisional `seg_` ranges.
   - **Data probe: AbsType.cpp (11 October 2026).** `src/abstype.cpp`, from the TibSun
     archive's version with YR's changes, matches 7 of the module's 8 written functions
     (691 of 990 bytes); `Read_INI` is a register-allocation near miss (42.6%, `this` in
     a different register). Headers: YR versions of `abstract.h` (two more interface
     bases, two fields, one virtual fewer), `abstype.h`, `ini.h`, `rect.h` in `include/`,
     laid over TibSun's by the checker. What the module's data shows:
     - **Falls out by itself:** the string literals come out in the original's order and
       contiguous, and the four vtables (each after its RTTI locator) land at exactly the
       original's addresses relative to one another.
     - **Include graph:** Westwood's file included `rect.h` (indirectly), whose
       header-defined `RECT_NONE` gives every including module its own copy and
       initialiser; TS's AbsType has it too. TibSun's slimmed headers lost it, so the
       initialisers fingerprint each module's include graph.
     - **Placement inside the module:** `Init_Theater` sits after `Compute_CRC` only when
       defined out of line at the end of the file. The compiler still emits the
       scalar deleting destructor and the `RECT_NONE` initialiser first, where the
       original has them last; LINK keeps each object's own order (tested with a map).
     - **`.bss` order:** ours puts `RECT_NONE` before the module's own 4-byte global;
       the original has them the other way round. If VC6 orders `.bss` by a hash of
       names (OpenTS's note), the global's real name decides it.
     Verdict so far: code and initialised data line up naturally; the MD5 goal hinges on
     the compiler's emission order (generated functions, initialisers, `.bss`), which
     is specific and testable but unsolved.
6. **Twenty functions. First run 11 October 2026: 20 of 20 matched.** A seeded draw of
   game functions from named modules, 19 to 1,238 bytes (5,983 in all), ten in modules TS
   has and ten RA2-only, none already matched by tier 0 and none with patch-like `nop`s.
   One workflow (`docs/AGENTS.md`, `tools/ctx.py`, a header overlay per agent): Sonnet 5.5
   at medium effort first, Opus 5.5 at high effort on its misses, starting from Sonnet's
   best source and notes. Every attempt is in `data/attempts.csv`; every MATCH was
   re-checked by the coordinator.
   - **Tier 1 matched 15, tier 2 four of the five it got.** The fifth was a scalar
     deleting destructor the checker could not select; both agents proved the bytes
     equal without gaming the checker, which now considers `??_G` and `??_E`.
   - **Opus's four were register-allocation and scheduling stalls** (460, 205, 474 and
     776 bytes), solved by source shape: writing a member access out at each use instead
     of caching a pointer, temporaries built with the TibSun constructor, sums kept
     inline. These go into `docs/AGENTS.md` as the guide grows.
   - **Caveats:** agents matched against self-contained class stubs (padding, dummy
     virtuals), not shared YR headers, so the sources are proof, not `src/` material;
     about 200 references stay unverified for want of names; the draw excluded functions
     over 1,500 bytes, EA's patch sites and the 26% of code with no module name.
   - **Consolidation pilot (11 October 2026): four of the twenty moved into `src/` on
     real headers, all MATCH.** Three (TeamClass's play-music mission, the options
     struct's `Save`, `MapClass::In_Local_Radar`) were TibSun's code unchanged once the
     headers carried YR's layout: minutes each by hand. The fourth,
     `BaseClass::Mark_Node_Placed` (name invented), needed YR's object and type
     hierarchies; on them it matched in three checks with no stubs (Sonnet).
   - **Headers are the real cost, once.** `tools/headercheck.py` proves a class's size,
     member offsets and every vtable slot against the exe through RTTI; Sonnet alone
     took ObjectClass, MissionClass, RadioClass, TechnoClass, BuildingClass,
     ObjectTypeClass, TechnoTypeClass and BuildingTypeClass to PASS (YR added about
     100 virtuals to the object chain and about 250 members to TechnoTypeClass). Names
     the agents mapped from TS to YR by position are marked as guesses for matches to
     settle.
   - **Per-function consolidation is cheap once a class's header exists;** a header is a
     one-off that every function on that class shares. YR has about 950 classes, most
     far smaller than these.
   - **Large-function sample (11 October 2026): 2 of 5 matched.** Seeded draw of 2-6 KB
     functions with the proven headers available. Sonnet matched `UnitTypeClass::
     Read_INI` (2,188 bytes) in 6 checks; Opus matched a map-generator dialog procedure
     (2,404). Two stalled close: a 5,648-byte dialog procedure at 85.5% (full length,
     about 98% of instructions) and `AnimClass`'s constructor at 87.9%, each on a couple
     of register choices after 60-90 Opus checks; an RA2-only PlanMgr function stayed
     at 39.9%. Large functions are reconstructed almost whole and stall on register
     allocation: the tier-3 residue, for Fable by hand or a permuter (Byte Tactics' at 90% and up),
     with near misses banked as `partial` in the meantime.

### After the spike

The whole-exe build, in Byte Tactics' order (their `docs/linking.md` is the map):

- **Placement:** compiled pieces put at the original's addresses over the original
  image, every reference resolved by name and checked. Cheap, and worth it once there is
  enough source that the placed build differs from the original only where intended.
- **An ordinary `LINK.EXE` link:** the unmatched code and data carved out of the
  original as relocatable objects. The exe has no relocation table, so every address in
  code and data is recovered by analysis; globals come from source, the import tables
  are rebuilt, and EA's patch sites are applied after linking.

Steps 1 to 5 are one interactive session with an Opus coordinator: tooling, no fan-out.
Step 6 is where parallel agents pay.

### Tier 0, measured (11 October 2026)

- **Use the TibSun archive, not OpenTS.**
  [OpenTS-Developers/TibSun](https://github.com/OpenTS-Developers/TibSun) is the frozen
  matching baseline (about 95% of TS 2.03's functions byte-exact); OpenTS has since moved
  to C++20 and VS2022 and no longer compiles under VC6. The archive does, unchanged: 378
  of its 394 files compile with our toolchain and flags in 11 seconds (the 16 failures
  need SDK headers: DirectX, WOLAPI, VQA). Cloned to `reference/tibsun`.
- **TS was built with the same toolchain.** TS 2.03's Rich header shows the same VC6 SP3
  (438 C++ objects at 8447), the same 8168 CRT and MASM 7299. Compiled TibSun
  `abstype.cpp` is found byte for byte in TS's exe; of 8,714 TibSun functions of 16 bytes
  or more, 7,949 are found in TS (4,655 at one address). The installed Steam TS exe is not
  retail 2.03 either (MD5 `d46f79b9…`, timestamp 2000-06-05 21:26:42 like retail): EA
  patched it too.
- **Yield in YR:** 1,321 TibSun functions (173 KB) are found unchanged at exactly one
  address, 1,266 of them exactly on a mapped function. Another 3,012 are found at several
  addresses: small functions YR repeats (trivial getters, destructors); the checker's
  reference checks tell those apart. Classes RA2 changed (new members shift every
  offset) do not match unchanged; `AbstractTypeClass` is one. Those are tier-1 work
  starting from near-identical source.

**Tier 0 landed, 11 October 2026:** `tools/tier0.py` (re-runnable in seconds) compiles
403 of 404 TibSun files, finds 1,531 functions at exactly one YR start and resolves 54 more
by their relocation targets, copies each into its YR module's `src/` file and proves it
there against YR's headers: **946 functions, 105 KB, match**, with the merge gate at 957
of 958. Feeding tier 0's landed functions back into the module map as evidence then split
small modules out of their neighbours' segments (wstring, vqalib, mpmath, palette, ...;
335 module names, 15,324 of 19,280 game functions placed), and a module filter settled
ambiguous candidates: **1,317 tier-0 functions, 144 KB**, merge gate 1,328 of 1,329.
Per-function outcomes are in `data/tier0.csv`. The first run's leftovers, since cut to
13 conflicts, 53 failures in `src/` and 2,998 ambiguous:
- 185 conflicts with `data/modules.csv`, nearly all modules with no `RECT_NONE`
  initialiser folded into a neighbour's segment (vqalib into `zbuffer`, wstring into
  `wspudp`, ...): splitting those segments lands about 178 more (32 KB).
- 45 that fail in `src/` (29 differ under YR's headers, 2 WRONG TARGETS, 11 the checker
  cannot name: namespaced classes, conversion operators, statics).
- 3,206 ambiguous, mostly header inlines and compiler-generated functions; module
  placement would resolve about 200 more.
- Review: `src/netdlg2.cpp` carries about 730 lines of an unannotated static helper one
  matched function calls; small relocation-free functions are identified by bytes alone,
  so a few names may be wrong (one false identity was caught).

### The permuter (12 October 2026)

`tools/permute.py` (Byte Tactics' MIT-licensed tree-sitter mutation catalogue and search,
ported onto check.py) and `check.py --score`, an instruction-level
score with addresses, local jump targets and stack slots masked. It recovers a
deliberately broken matched function in under a second, and runs about 2,400-4,500
variants a minute on 14 workers. On the near misses Opus left (the campaign-score
dialog at 97.8% normalised, `AnimClass`'s constructor at 93.4%, a dialog text function
at 97.8%) it found nothing in about 260,000 compiles: what remains is register and x87
scheduling ties no source rearrangement reaches, as Byte Tactics found for functions
agents had already worked over. Use: a sweep that needs no model after Opus stops at 95% or more
with only register or order differences left (`--stall 5`); never before Opus, where the
gaps are semantic. A lower penalty score with a falling raw percentage is noise.

### Decide before the first batch

- **Module layout.** Which function lives in which source file, and the link order, decide
  whether the MD5 can ever match. Start from OpenTS's module list for the TS side. Moving
  one function later is cheap; reshuffling data layout across 500 modules is not.
- **Shared headers.** A header edit can change the codegen of matched functions elsewhere
  (reccmp's 5%). The merge gate re-checks every matched function, not just the claimed
  one, and shared class headers need an owner or a claim, or parallel agents will break
  each other's matches.
- **Name precedence.** Westwood's own names (assert strings, OpenTS) over YRpp's, over
  invented ones. Fixed once in `symbols.csv` before agents start naming. A byte match
  proves nothing about a name: a function whose identity is unproven keeps an
  address-based name rather than a plausible guess.

## Agent line-up

The checker is the judge, so coordination is bookkeeping (queue, claim, check, record,
escalate) and needs no premium model. 
| Tier | Who | Takes |
|---|---|---|
| 0 | A script, no model | Every YR function with a TS counterpart: compile the TibSun archive's version unchanged and diff it. Exact matches are free. |
| 1 | Sonnet 5.5, medium effort | Fresh functions and tier-0 near misses. Expected to land most small and mid-sized ones. |
| 2 | Opus 5.5, high or xhigh | Tier-1 stalls (no gain in about 30 checks) and large functions. |
| 3 | Fable 5.1 | The residue: register allocation and instruction order. |

Alongside them:

- **Coordinator:** Opus 5.5. Builds the tools, triages, reviews PRs. Fable is not needed here.
- **Guide-keeper:** Opus 5.5, after each batch, folds new techniques into the shared
  matching guide, so later agents start from solved patterns.
- **Merge gate:** a script, not an agent: re-run the checker on every claimed MATCH before
  merge. Fetch each PR with a forced refspec (`git fetch origin +pull/N/head:refs/prs/N`):
  without the `+`, a PR updated by force-push keeps its old local ref with no error.
- **Haiku 4.5:** no role. Matching needs hard reasoning over assembly, and 200K context is
  tight beside a large function plus the guide.

The spike runs the 20 functions two ways: the tier ladder, and Opus 5.5 alone at medium
effort (one model, one prompt cache, often fewer retries).
