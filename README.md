# ra2-decomp

A matching decompilation of *Command & Conquer: Red Alert 2 – Yuri's Revenge*
(`gamemd.exe` 1.001): C++ source that the original compiler builds back into the shipped
executable, function by function.

**Made with AI assistance.** Functions are matched by AI agents (Claude) working in batches
under human direction. That does not loosen what counts as a match: a function counts only
when the checker shows its compiled bytes equal the original's, and stand-ins such as casts
over real objects or hard-coded addresses are rejected however well they score.
`docs/AGENTS.md` holds the rules the agents follow and every lesson learned. Pull requests
from people are just as welcome and go through the same checker and rules (`CONTRIBUTING.md`).

**Status (21 December 2026):** every function in the game is matched or reconstructed. 3.81 MB
of the game's 3.82 MB of code matches byte for byte (99.9%), in 19,347 of its 19,353 functions,
and the other 6 are hand-written assembly routines reconstructed from the executable. Each function is checked on
its own, and `tools/exelink/` links the whole executable from our objects, every function and
data definition pinned at its original address. The image is identical to retail 1.001 in every
section, and with the CD release's link metadata put back (Rich header, timestamp, the stale
checksum) the whole file has the retail CD's SHA-256. This is where its bytes come from:

| Section | From source | VC6 runtime library | The original's bytes |
|---|---:|---:|---:|
| Code | 97.8% | 2.2% | under 0.01% |
| Initialised data (vtables, RTTI, strings, floats, globals, initialiser tables) | 90.2% | 3.7% | 6.1% |
| Zero-initialised data | 98.6% declared | 0.2% | 1.2% undeclared |
| Resources (dialog, menu and version templates; artwork from your copy) | 16.5% | | 83.5% |

The pinned build above fixes addresses, so adding a class member can break its layout.
A plain VC6 link also resolves every symbol. To reproduce the retail CD file with the
native linker, the retail profile additionally uses a placement map, object and section
ordering passes, the DirectX 6.1 GUID library, and CD metadata reconstruction. This
build places all 19,353 functions at their retail addresses and reproduces all 4,813,072
bytes. See [the native CD verification command](tools/exelink/README.md#verify-the-native-cd-link)
for the inputs, remaining layout dependencies and comparison.

`docs/PLAN.md` has the method, and `docs/rounds/` records every batch. Live progress,
updated on every push:
https://bytematch.dev/gibbo101/ra2-decomp

## Getting started

On Linux x86-64, you can also run the [toolchain and checker in Docker](docker/README.md).

1. Run `tools/setup_toolchain.sh`. It fetches Visual C++ 6.0 with Service Pack 3, sets it
   up under Wine, and clones the OpenTS TibSun archive (whose headers the build falls back
   on) into `reference/tibsun`. It also clones [YRpp](https://github.com/Phobos-developers/YRpp)
   and builds two local tables from it (`data/symbols.csv`, `data/layouts.csv`, needs
   `clang`). YRpp serves only as a guide to names and layouts; nothing derived from it is
   shipped here.
2. Copy your Yuri's Revenge 1.001 `gamemd.exe` to `orig/gamemd.exe`. Any of these builds
   will do; the checker puts back the few bytes the later ones changed after linking:

   | build | size | MD5 |
   |---|---:|---|
   | retail CD, updated with the official 1.001 patch | 4,813,072 | `937b14db32f07ee47e92a8114ebdbdde` |
   | The First Decade | 4,813,072 | `6604fd6f4ab71a11c708ea423dc0a29e` |
   | Steam | 5,286,208 | `2a1307f6f57c9c492f985b4e3afb88e6` |
3. Check one file, or everything:

   ```sh
   uv run tools/check.py src/house.cpp            # every annotated function in the file
   uv run tools/check.py src/house.cpp 0x004F5190 # one function
   uv run tools/checkall.py                       # the whole tree
   ```

   Each function prints MATCH, or how close it came and why. A near miss prints a diff
   with two lines of context; `CHECK_CTX=40` before the command widens it.

## Layout

- `src/`, `include/`: the reconstructed source. A marker in reccmp's format
  (`// FUNCTION: GAMEMD 0x...`) ties each function to its address in the original.
  `src/ra2asm/` holds the few routines the original wrote in assembly that no source
  release contains, rebuilt from the executable; the checker prints `RECONSTRUCTED` for
  them, never `MATCH`, and the counts list them apart.
- `data/`: the map of the executable (`functions.csv`, `modules.csv`), what matches
  (`progress.csv`), proven names for globals (`names.csv`), and every attempt that fell
  short (`attempts.csv`).
- `tools/`: the checker and its helpers.
- `docs/`: `PLAN.md` (method, facts about the binary, status), `rounds/` (a record of
  each round of batches and each set of merged pull requests, one file per month, newest
  first), `AGENTS.md` (how a function is matched, and the lessons learned), `BUGS.md`
  (bugs in the original game, kept for the match and listed for fixing later),
  `MANIFEST.md` (the crosscheck manifest's format) and `COMMIT_GUARD.md`.

## Verifying a claim

`data/manifest.csv` lists every matched function: address, size, the decorated symbol our
object gives it, the source file, and the SHA-256 of the original's bytes at that address
(so you know exactly which bytes a claim covers). C++ uses Visual C++ 6.0 SP3
(`C2.DLL` 12.00.8447) with `/O2 /Ob2 /Gr /GR /MT /DWIN32 /DNDEBUG`. Archived assembly uses
MASM with `/c /coff /Cx`. `tools/manifest.py` regenerates the list. Disagreements with another decompilation's labels at the same
address are welcome as issues.

## Contributing

Only matching work is accepted; see `CONTRIBUTING.md` before you start.

Read `docs/AGENTS.md` first: it says what counts as a match and what does not (no inline
asm, hard-coded addresses or stand-in structs to force one). Turn on the commit guard
before your first commit (`docs/COMMIT_GUARD.md`); it keeps game files and personal data
out of history.

## Credits

- [dk8827](https://github.com/dk8827): matched functions in jumpjet, the capture manager,
  house, team, foot, planning, tactical, isotype, techno, the random map generator,
  netshare, the co-op campaign, text and subtitles, the sidebar and radar, custom dialogs
  and load progress, cells, the display, pathfinding, the INI readers, UI commands, the
  World Domination Tour, the dropship and score screens, bridge destruction,
  reinforcements, spawn managers and ion blasts; brought Westwood's archived
  assembly into the build with MASM; added the checker's completion checks and
  function-map callbacks; wrote out natural forms that retired nine steered matches,
  among them the default owner-draw handler's dictionary removal; and named and bound
  globals across the audio, INI, trigger, terrain and exception code.
- [meastes](https://github.com/meastes): matched functions in the map, VQA loading,
  static-sound saving, Techno line drawing, the conflict-territory lookup, unit destination assignment and the random map's
  region seeding (Create_Region_From_Cell's side cells), the lobby join's narrow-text
  helper, Allocate_Surfaces' memory-flag helper, the opening of the isometric tile
  drawer (Draw_Tile's lock point and y-clip test), the owner-draw control position
  adjustment (0x0060B950), the random map's region lookup and water growth, which let
  dk8827's region splitter match, the tactical overlay pass's named steps, and the surface
  ellipse drawer (Draw_Ellipse), the float-then-double strength conversion of both Read_INIs and the planning
  mode's written-out house count step, the owner-draw combo drop-down, and their exact
  list box handler, the base of ours, with its dictionary removal and colour helpers (with them the default and track bar
  handlers match unsteered), ported from
  their matching decompilation
  of Red Alert 2 ([meastes/redalert2-decomp](https://github.com/meastes/redalert2-decomp),
  GPL-3.0-or-later), whose names also named 328 functions and 58 globals here and confirmed 8 more, placed six
  contested audio and lobby names, and gave twin evidence for 149 data bindings.
- [r-melvin](https://github.com/r-melvin): wrote `tools/exelink/`, the whole-executable
  link, ported from their matching decompilation of Yuri's Revenge
  ([r-melvin/gagarin](https://github.com/r-melvin/gagarin)), and found the duplicate
  definitions and the padding row it exposed.
- [mischa85](https://github.com/mischa85): named 102 functions and globals in audio, Bink,
  the bit font, dialogs, the radar and the window stub from their byte-for-byte rebuild of
  Red Alert 2 1.006 ([mischa85/RedAlert2](https://github.com/mischa85/RedAlert2), GPL-3.0), and, through
  meastes' tree, 83 more.
- [RobinDigitalPro](https://github.com/RobinDigitalPro): shared matched source and names from
  their byte-matching rebuild of Red Alert 2 1.001
  ([RobinDigitalPro/ra2-1001-decomp](https://github.com/RobinDigitalPro/ra2-1001-decomp) and
  [RobinDigitalPro/ra2-decomp-help](https://github.com/RobinDigitalPro/ra2-decomp-help),
  GPL-3.0-or-later), from which both Tunnel_AI functions' coordinate forms, the lobby join's wait-event
  reset, Fire_At's turret facing, DSurface's unsigned char memory flag and the rocket
  locomotor's named turn rate, coordinate, spawner and exploded/step values and the load
  screen's briefing rectangle, nested briefing block, per-branch colours and named text area
  Exit_Object's shipyard heading and named foot, the WDT territory reader's unbias
  helper and the owner-draw combo box (their 1.001 port of meastes' body) are adapted and the rule that placed TechnoTypeClass's self-clearing member comes;
  their function pairs named 48 functions here and confirmed 71 more, their sidebar Draw_It's shared row-count inline
  made ours natural, and their tree evidenced 16 data bindings.
- [TungLamC](https://github.com/TungLamC): matched InfantryClass::Tunnel_AI in natural source,
  retiring its steered match, and bound data definitions across the map generator, houses,
  techno, queues, owner-draw and more at their CD addresses for the unpinned link.

## You need your own copy of the game

This repository is **source code only**. It contains no game files: no executables, art,
audio, maps, strings or other assets, and it never will. You must own a legal copy of
*Red Alert 2* and *Yuri's Revenge* (for example from Steam) to build or run anything here.

- **Building** reads your own `gamemd.exe`: the checker compares against it, and the build
  takes the executable's resources from it.
- **Running** the result needs your installed game for all of its data.

`tools/setup_toolchain.sh` fetches Visual C++ 6.0, Service Pack 3 and the Processor Pack
from archive.org, checks them against pinned hashes and sets them up under Wine (needs
`curl`, `7z`, `cabextract`, `wine` and `python3`). Only MASM 6.15 and its diagnostics
come from the Processor Pack. The C++ compiler stays at SP3.

## Not affiliated with EA

This is an independent, unofficial project. It is not made, endorsed or supported by
Electronic Arts. *Command & Conquer*, *Red Alert* and *Yuri's Revenge* are trademarks of
Electronic Arts Inc.

## Licence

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
