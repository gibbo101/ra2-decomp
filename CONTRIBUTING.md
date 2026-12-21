# Contributing

This project has one goal: C++ source that Visual C++ 6.0 builds into the same bytes as
the shipped `gamemd.exe` 1.001, function by function and as a whole executable. Every
function matches now, so the work left is making the source more natural and more
readable without losing a byte.

## What we take

- natural forms that retire a steered match (`docs/REMATCH.md`);
- include-order moves;
- explicit `= 0` / `= NULL` initialisers;
- new names, inferred from use, where no archive or twin name exists (names from YRpp are
  placeholders and can be replaced the same way);
- named constants and `const` locals backed by evidence;
- module splits that follow the archive's own files;
- VC6's old CRT spellings where they bind the symbol the retail code calls;
- data definitions bound at their retail addresses;
- tool changes that keep the gate green.

## What we don't take

- renaming identifiers that come from the TibSun archive or a proven twin in another
  decompilation, even when another spelling gives VC6 the CD layout;
- helpers, classes, typedefs, specializations or declarations added only to steer
  emission order;
- rewriting archive code, such as moving method bodies or restructuring a file;
- non-Westwood constructs such as `#pragma data_seg`;
- fixes to the game's behaviour, enhancements, new features, refactors or ports.

Where the only route to a layout is one of those, the layout stays with the tool: the CD
reproduction doesn't need every object to come straight from VC6.

## Before you start

1. Read `docs/AGENTS.md`: what counts as a match, and what does not (no inline asm,
   hard-coded addresses, stand-in structs or casts over real objects to force one).
2. Turn on the commit guard (`docs/COMMIT_GUARD.md`).
3. To avoid duplicate work, say what you are taking in a comment on
   [#488](https://github.com/gibbo101/ra2-decomp/issues/488) (or
   [#834](https://github.com/gibbo101/ra2-decomp/issues/834) for data the unpinned link
   cannot place yet), or open a draft pull request early.

## The gate

Maintainers rebuild and check every pull request on their own copy before merging. A pull
request's own "N of N match" counts only once our checker agrees. Before you open one,
run:

```sh
uv run tools/checkall.py                     # every function still MATCH, exit code 0
python3 -m unittest discover -s tools        # when tools/ changed
```

The maintainers also run the native CD link (`tools/exelink/verify_cd.sh`, which needs the
retail CD executable and the DirectX 6.1 GUID library). It must still reproduce the retail
CD file's SHA-256, and no function or data definition proven at its retail address may lose
it.

## Pull requests

- One module or one closely related set of changes per pull request, each function in the
  `src/` file of the module it belongs to (`data/modules.csv`), in address order.
- Every file in `src/` and `include/` opens with the licence header in the README.
- Pull requests that stack on unmerged pull requests are hard to review: keep each one
  independent where you can.
- Don't rebase or force-push once a pull request is open; we resolve `data/names.csv`
  conflicts ourselves.
- Tabs, and comments of two `//` lines at most that state behaviour.
- Code ported from another project names its source and licence in the pull request.

## Never commit game data

No executables, game assets (MIX, SHP, VXL, HVA, PAL, AUD, BIK, CSF, maps), extracted
strings or tables, disassembly, or decompiler output and databases. Names, addresses,
sizes, hashes and evidence only. Data the code needs is written as source, as the
original declares it.

## Matches must be honest

Source matches because it is equivalent code, not because the compiler was steered:

- No no-op constructs: empty statements, casts that change nothing, `&& true`.
- No casts that only make a guessed type compile; fix the declaration instead.
- No local copies of types the headers already define.
- Changing a function that already matches is fine when it stays ordinary C++ and a copy
  inlined elsewhere needs it; say which functions and why in the pull request.
- Bugs stay as shipped; record them in `docs/BUGS.md`.
