# Building and checking

Everything here runs on Linux with Wine; the compiler is the original Visual C++ 6.0. You
need your own copy of the game (see the README).

On Linux x86-64, you can also run the [toolchain and checker in Docker](../docker/README.md).

## Set up

1. Run `tools/setup_toolchain.sh` (needs `curl`, `7z`, `cabextract`, `wine` and
   `python3`). It fetches Visual C++ 6.0, Service Pack 3 and the Processor Pack from
   archive.org, checks them against pinned hashes and sets them up under Wine. Only MASM
   6.15 and its diagnostics come from the Processor Pack; the C++ compiler stays at SP3.
   It also clones the OpenTS TibSun archive (whose headers the build falls back on) into
   `reference/tibsun`, and clones [YRpp](https://github.com/Phobos-developers/YRpp) to
   build two local tables from it (`data/symbols.csv`, `data/layouts.csv`, needs `clang`).
   YRpp serves only as a guide to names and layouts; nothing derived from it is shipped
   here.
2. Copy your Yuri's Revenge 1.001 `gamemd.exe` to `orig/gamemd.exe`. Any of these builds
   will do; the checker puts back the few bytes the later ones changed after linking:

   | build | size | MD5 |
   |---|---:|---|
   | retail CD, updated with the official 1.001 patch | 4,813,072 | `937b14db32f07ee47e92a8114ebdbdde` |
   | The First Decade | 4,813,072 | `6604fd6f4ab71a11c708ea423dc0a29e` |
   | Steam | 5,286,208 | `2a1307f6f57c9c492f985b4e3afb88e6` |

   The whole-file CD reproduction below needs the retail CD build.

## Check functions

```sh
uv run tools/check.py src/house.cpp            # every annotated function in the file
uv run tools/check.py src/house.cpp 0x004F5190 # one function
uv run tools/checkall.py                       # the whole tree
```

Each function prints MATCH, or how close it came and why. A near miss prints a diff with
two lines of context; `CHECK_CTX=40` before the command widens it. C++ is compiled with
Visual C++ 6.0 SP3 (`C2.DLL` 12.00.8447) and `/O2 /Ob2 /Gr /GR /MT /DWIN32 /DNDEBUG`;
archived assembly with MASM and `/c /coff /Cx`.

## Link the whole executable

`tools/exelink/` links every object into one `gamemd.exe`. Its README has the commands for
each level: the pinned link with every function and data definition at its original
address, the whole-file reproduction of the retail CD release, the native VC6 link of that
release, and the unpinned link at addresses LINK chooses.

To play a build on Linux, run it under Proton. Ubuntu's Wine 10.0 freezes at the main menu,
with the original game as well.

## Source layout

- `src/`, `include/`: the reconstructed source. A marker in
  [reccmp](https://github.com/isledecomp/reccmp)'s format (`// FUNCTION: GAMEMD 0x...`)
  ties each function to its address in the original. `src/ra2asm/` holds the few routines
  the original wrote in assembly that no source release contains, rebuilt from the
  executable; the checker prints `RECONSTRUCTED` for them, never `MATCH`, and the counts
  list them apart.
- `data/`: the map of the executable (`functions.csv`, `modules.csv`), what matches
  (`progress.csv`), proven names for globals (`names.csv`), and every attempt that fell
  short (`attempts.csv`).
- `tools/`: the checker, the whole-executable link and their helpers.
- `docs/`: see the README's Documentation section.

## Verify a claim

`data/manifest.csv` lists every matched function: address, size, the decorated symbol our
object gives it, the source file, and the SHA-256 of the original's bytes at that address,
so you know exactly which bytes a claim covers. `tools/manifest.py` regenerates it.
`docs/MANIFEST.md` describes the crosscheck manifest two decompilations can exchange to
compare claims without exchanging source. Disagreements with another decompilation's
labels at the same address are welcome as issues.
