<p align="center">
  <a href="https://github.com/gibbo101/ra2-decomp/actions/workflows/tool-tests.yml"><img src="https://github.com/gibbo101/ra2-decomp/actions/workflows/tool-tests.yml/badge.svg" alt="Tool tests"></a>
  <a href="https://bytematch.dev/gibbo101/ra2-decomp"><img src="https://img.shields.io/badge/progress-bytematch.dev-2ea44f" alt="Progress"></a>
  <a href="COPYING.md"><img src="https://img.shields.io/badge/source-GPL--3.0--or--later-blue" alt="Source licence: GPL-3.0-or-later"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/tooling-MIT-blue" alt="Tooling licence: MIT"></a>
</p>

# ra2-decomp

ra2-decomp is a matching decompilation of *Command & Conquer: Red Alert 2 – Yuri's
Revenge* (`gamemd.exe` 1.001): C++ source that the original compiler, Visual C++ 6.0,
builds back into the shipped executable byte for byte. Every function is matched, and the
whole executable links back to the retail CD release.

**Made with AI assistance.** Most functions were matched by AI agents (Claude) under human
direction. That does not loosen what counts as a match: a function counts only when the
checker shows its compiled bytes equal the original's, and stand-ins such as casts over
real objects or hard-coded addresses are rejected however well they score.

ra2-decomp is:

- the game as shipped, rebuilt from readable source, every bug and quirk included;
- a base for engine developers and modders to study, and for future projects to build on;
- independently checkable: anyone with the game and the toolchain can rebuild it and
  compare.

ra2-decomp is not:

- a playable release, a remake or a port;
- a place for fixes or new features: the source stays as the game shipped;
- an official Electronic Arts source release, or a distribution of any game files.

ra2-decomp is an independent community project and is not affiliated with or endorsed by
Electronic Arts. *Command & Conquer*, *Red Alert* and *Yuri's Revenge* are trademarks of
Electronic Arts Inc.

## Community

- Bug reports, questions and proposals: [GitHub issues](https://github.com/gibbo101/ra2-decomp/issues)
- Pull requests: see [Contributing](#contributing)

## Installing

There is nothing to install: this repository is **source code only** and contains no game
files (no executables, art, audio, maps, strings or other assets), and it never will. To
build or run anything here you need your own legal copy of *Red Alert 2* and *Yuri's
Revenge* (for example from Steam): building reads your `gamemd.exe`, and running the result
needs your installed game for all of its data. The rebuilt executable is the original
1.001 game, unchanged.

## Documentation

- [Building and checking](docs/BUILDING.md): toolchain setup, checking functions, the
  source layout and how to verify a claim.
- [tools/exelink](tools/exelink/README.md): linking the whole executable, pinned, native
  and unpinned.
- [Plan](docs/PLAN.md): the method, the binary's measured facts, prior art and the legal
  footing.
- [Matching one function](docs/AGENTS.md): what counts as a match and every lesson learned
  about VC6's code generation.
- [Rounds](docs/rounds/): a record of each round of work and each set of merged pull
  requests, one file per month.
- [Changing a class or an array](docs/LAYOUT.md): what a fork must change by hand when it
  changes a data layout.
- [Bugs](docs/BUGS.md): bugs in the original game, kept for the match.
- [Re-match list](docs/REMATCH.md): matched functions that still need a natural form.
- [Commit guard](docs/COMMIT_GUARD.md) and [crosscheck manifest](docs/MANIFEST.md).

## State and plans

**Status (23 December 2026):** every function in the game is matched or reconstructed.
3.81 MB of the game's 3.82 MB of code matches byte for byte (99.9%), in 19,347 of its
19,353 functions, and the other 6 are hand-written assembly routines reconstructed from the
executable. Live progress: <https://bytematch.dev/gibbo101/ra2-decomp>.

Each function is checked on its own, and `tools/exelink/` links the whole executable from
the objects:

- **Pinned link.** Every function and data definition sits at its original address. The
  image is identical to retail 1.001 in every section, and with the CD release's link
  metadata put back (Rich header, timestamp, the stale checksum) the whole file has the
  retail CD's SHA-256.
- **Native CD link.** VC6's own LINK, with no `/ORDER` file and the stock runtime
  libraries, places all 19,353 functions and every known data symbol at its retail address
  and reproduces all 4,813,072 bytes of the CD file. The CD check compiles one set of
  objects and runs LINK once. It derives data addresses from those objects and the original
  executable. Tools still arrange objects in module order, edit COMDAT and RTTI section order,
  `.bss` offsets and assembly alignment, merge reconstructed routines into their C++ objects,
  and restore the CD's link metadata. The check also needs the DirectX 6.1 GUID library
  and the original resource and import order.
- **Unpinned link.** A plain VC6 link of all 489 objects, at addresses LINK chooses,
  resolves every symbol with none duplicated. Under Proton Experimental it has played two
  full four-player skirmishes against the AI to the score screen, as the original game does.
  Saved games load both ways between it and the original game, and a campaign save from the
  original loads and runs. A full campaign mission and multiplayer have not been tested.

Next:

1. **The last steered match.** `MapGeneratorClass::Generate_Random_Map` still matches only
   through a helper with no evidence behind it. No natural form has matched yet, so it waits
   on new evidence, such as a twin's source; [REMATCH.md](docs/REMATCH.md) records what has
   been tried.
2. **A plainer native link.** The remaining layout steps only put code and data back in the
   CD's order. An ordinary link doesn't use them, and a modified build links with or without
   them. Each one can go once the source gives VC6 that order by itself.
3. **An ordinary build that runs.** Prove the unpinned build plays as the original does, so
   engine developers can change the source and link it without fixed addresses.
4. **Names.** 43 matched functions and about 310 globals still have address-based names
   (`FUN_`, `DAT_`). Most are empty, unused or unclear in purpose, so new names need fresh
   evidence. Names inferred from use are welcome where no archive or twin name exists.

Fixes and new features belong in a fork built on this source, never here.

## Building

The build runs on Linux with Wine and the original Visual C++ 6.0, which a setup script
fetches. [Building and checking](docs/BUILDING.md) has the steps:

```sh
tools/setup_toolchain.sh
cp /path/to/your/gamemd.exe orig/gamemd.exe
uv run tools/checkall.py
```

## Contributing

Matched functions, natural forms for steered matches, evidence-backed names and the
tooling that supports them are welcome; fixes to the game, features, refactors and ports
are not. Read [CONTRIBUTING.md](CONTRIBUTING.md) and
[Matching one function](docs/AGENTS.md) before you start, and turn on the
[commit guard](docs/COMMIT_GUARD.md) before your first commit: it keeps game files and
personal data out of history. Pull requests from people are as welcome as from agents,
and go through the same checker and rules.

## Origins

ra2-decomp follows the method of [Byte Tactics](https://github.com/HectorBailey/byte-tactics),
the matching decompilation of *Total Annihilation*: a checker that compiles each function
with the original compiler and compares its bytes, and agents working through the
executable module by module. Yuri's Revenge descends from *Tiberian Sun*, so thousands of
functions started from [OpenTS](https://github.com/OpenTS-Developers)'s
[TibSun archive](https://github.com/OpenTS-Developers/TibSun) and Electronic Arts'
GPL-released Westwood source. The other Red Alert 2 decompilations supplied matched twins,
names and the whole-executable link. [Plan](docs/PLAN.md) and the [rounds](docs/rounds/)
record how it was done.

## License and acknowledgements

- **Game source** (`src/`, `include/`): GNU GPL version 3 or later, in `COPYING.md`. Part
  of it derives from source Electronic Arts released under the GPL (Command & Conquer,
  Red Alert, Renegade, Generals) and from [OpenTS](https://github.com/OpenTS-Developers), so
  Electronic Arts' additional terms at the end of `COPYING.md` apply to that material.
- **Tooling and data** (everything else): MIT, in `LICENSE`.
  `tools/permute.py` and `tools/permute_mutate.py` are adapted from the MIT-licensed
  tools of [Byte Tactics](https://github.com/HectorBailey/byte-tactics) and keep their
  notice.

Neither licence grants any right to Electronic Arts' trademarks or to the game itself.

The standalone assembly files retain the pinned archive's licence headers. C++ files in
`src/` and `include/` start with this header; the second copyright line and the last line
appear only when the file carries Electronic Arts or OpenTS material:

```cpp
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
```

[ACKNOWLEDGEMENTS.md](ACKNOWLEDGEMENTS.md) thanks the contributors and the projects whose
work made ra2-decomp possible.
