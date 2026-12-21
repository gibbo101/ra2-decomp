# exelink: link the whole executable at the original's addresses

These tools link every object built from `src/` into one `gamemd.exe`, with each matched
function at its original address, and compare the result with the original section by section.
They answer two questions the per-function checker cannot: does the matched code still sit
where the original has it once everything is linked together, and how much of the executable
already comes from source?

Three levels, each a superset of the last:

| level | command | what you get |
|---|---|---|
| stub link | `link.py` | Every object linked with LINK 6, with `/ORDER` laying `.text` out in the original's order. Each function no matched row provides is an int3 stub of its original size. `mapcheck.json` reports, for every matched function, its linked address against its manifest address, and the first place the layout drifts. The image does not run. |
| hybrid | `link.py --hybrid` | A fixed-address executable. Unmatched code, gaps, `.rdata`, `.data`, the import tables and `.rsrc` take the original's bytes. Every reference in matched code is pinned to the address the original uses, and the CRT, COMSUPP and LIBCPMT tail is laid out as the original's. `compare.json` compares every section with the original. |
| source data | `link.py --hybrid --source-data --search-literals` | Data the objects define (globals, vtables, RTTI, literals, initialiser tables) comes from the objects wherever its bytes and relocation targets equal the original's. |

## Running it

Run the toolchain setup first (`tools/setup_toolchain.sh`), and put your exe at `orig/gamemd.exe`
as for the checker.

```sh
uv run tools/exelink/build.py                 # src/ -> build/exelink/obj
uv run tools/exelink/prepare.py --objdir build/exelink/obj
uv run tools/exelink/link.py --hybrid --source-data --search-literals
```

- `prepare.py` writes everything the link reads to `build/exelink/inputs/`, derived from `data/`
  and your exe: the manifest, the function map's slots, the exe's RTTI graph, and the library
  tail (from the toolchain's own `LIB/`). It also writes `build/exelink/gamemd_1001.exe`, your
  exe with the post-link changes in `data/exe_patches.csv` put back. Every comparison is
  against that file, so the target is retail 1.001 whichever build you own.
- `build.py` compiles exactly as `tools/check.py` does, plus `/Gy`. `/Gy` puts every function
  in its own COMDAT so `/ORDER` can place it; it changes how code is packaged, not the code.
  The default build also gives MASM code a COMDAT key for `/ORDER`.
  With `--retail-text`, all MASM code stays in ordinary sections. The native
  link uses no `/ORDER` file. The archive splits, retirement of replaced code
  and assembly alignment checks still apply. A partial retail rebuild refreshes
  older assembly objects once.
  Plain assembly survives `/OPT:REF` and identical code folding, so diagnostic
  links can retain routines that the previous COMDAT conversion discarded.
- `src/asmdata/` contains archived data-only assembly objects. The function checker skips them.
  The source-data link checks their compiled data against the original at the addresses
  recorded in `data/names.csv`.
- Everything written goes under `build/exelink/` and contains bytes of the original: never
  commit it. `link.py` refuses an `--out` outside it.
- `export_map.py OUT.csv` writes a symbol map after a source-data link: address, decorated
  name, size and kind for every matched or reconstructed function and every data piece placed
  at its original address. It holds no bytes of the original, so it can be shared.

## Unpinned link

After `build.py`, run `uv run tools/exelink/link_diag.py --strict` to try linking the
complete object set at linker-assigned addresses. It uses VC6's normal entry point,
runtime and import libraries, with `/OPT:REF /OPT:NOICF`. The command succeeds when
LINK exits successfully and writes a fresh `build/exelink/link_strict/strict.exe`.
The report and LINK log in the same directory list any unresolved and duplicate symbols.
All 466 objects link with none of either. This step can run without a retail executable.

To include the Win32 resources in a strict link, add
`--artwork-from orig/gamemd.exe`. RC builds the dialog, menu and version templates
from source. The supplied executable provides the icon and cursor groups and their
images. CVTRES emits a COFF object whose payload addresses LINK resolves at the
new section RVA. The stream uses CD resource order. A strict link without the option
continues to work without a retail executable.

The default diagnostic uses `/FORCE /OPT:NOREF` to inventory references across all code.
Its output image is for inspection only.

### Unpinned layout

A strict link also reads its map and compares the linked address of every manifest function
(matched and reconstructed) with the original's. Both images start `.text` at the same RVA,
so equal addresses mean equal offsets. The report's `layout` key lists missing functions,
the first drift, the longest run in retail order, the functions outside that run
(`displaced`) and each change of offset along the run (`shifts`).

```sh
uv run tools/exelink/build.py --group-text
uv run tools/exelink/link_diag.py --strict --retail-order --opt NOREF \
  --objdir build/exelink/obj_grouped_<profile> --out build/exelink/layout
```

- `--retail-order` passes the objects in the original's module order. Each source sorts by
  its first function inside the module of `data/modules.csv` holding most of its functions.
  With a placement map, an individual data-only input can go between two
  consecutive code inputs if they are its immediate storage neighbors in at
  least one section and all other sections agree. Five runs still need
  explicit neighbors in `link_diag.DATA_RUNS` because they contain multiple
  data inputs or lack adjacent anchors. Every run needs complete, non-overlapping
  definitions for every storage block. Ambiguous gaps keep the default order.
  The import libraries then precede the runtime libraries, so the game's import thunks
  start the library tail as in the original.
  When the prepared retail image is available, the linker also orders adjacent
  project COMDATs that occupy complete, equally aligned retail code slots. It
  stages copies of their objects with the same code, relocations, and COMDAT
  associations.
- `--opt ARG` replaces the `/OPT` switches. The original kept unreferenced COMDATs:
  compiler-generated deleting destructors no code or data refers to, and runtime functions
  such as `___sbh_heap_check`. It also kept identical, relocation-free template bodies at
  separate addresses. Both indicate `/OPT:NOREF` with no folding, which is LINK's default
  for a `/DEBUG` link like the original's.
- `--keep-manifest` retains externally defined manifest functions. On the complete retail
  `/OPT:REF /OPT:NOICF` path with the original SDK, LINK already retains most of them
  through references from ordinary code and data. Follow those COFF relocations and
  add `/INCLUDE` only for functions still unreachable. For duplicate COMDATs, count only
  references shared by every copy. A weak default counts only if the copies agree and
  no project or library definition overrides it. Direct references to program import
  jumps also retain them. A reference to the import slot alone does not. Keep the
  later CRT jumps explicit to preserve archive extraction order. Project references
  can also retain CRT functions. Keep at least one explicit code root per archive
  member so LINK still extracts the members in the same order.
  Complete `/OPT:NOREF` links with the original SDK need no project directives,
  even with `--keep-manifest`. The compact SDK still uses the full list for GUID order.

The DirectX Foundations 6.1 SDK ships a single `LIB/DXGUID.LIB` member
containing all 391 GUIDs in the 6,256-byte retail sequence at `0x007F7D20`.
To use a local copy, set `RA2_DXGUID_LIB` to its path when running
`link_diag.py` or a source-data link with `--search-literals`. The archive
SHA-256 is `92944ec5d1d68779f907d9c95557a2e70d01bb32220c79aefb8b780174ebd492`.
The native linker extracts the member through the game's ordinary references.
The source-data linker checks its complete contents and symbol offsets before
placing individual records. Leaving the variable unset uses the standard toolchain.

With `--retail-order` the report's `data_layout` key (`data_layout.py`) also measures the data.
The original's data addresses are the ones a source-data link (`link.py --hybrid --source-data
--search-literals`) recorded in its `placement.json` (`--placement`). The unpinned link's addresses
come from its map. The map leaves out static data, so a static takes its address from its
object's section: either a symbol of that section that the map lists, or a relocation in placed
code that points into the section. The report also reads the COFF sections of linked members
of `LIBCMT.LIB`, `COMSUPP.LIB` and `LIBCPMT.LIB`. It qualifies member names with their archive
when locating statics, so two archives can contain an object with the same basename.
Offsets count from each section's start, and `.bss` offsets
from its first symbol. The key also compares the `.CRT$XCU` slots by the function each one calls,
the import directory, IAT and thunks, and the section table.
The JSON field `data_layout.imports.missing` lists absent retail imports in
their original order as triples of DLL name, export name or `#ordinal`, and
byte offset from the beginning of the retail IAT.


The JSON field `data_layout.file_backed_gaps` lists uncovered retail spans in
`.rdata` and `.data`, sorted by nonzero byte count. It measures only bytes
inside both the section's virtual extent and its raw file extent. The
`original_bytes_without_source` totals still cover the full virtual extent.

A gap describes coverage by the source-data placement. The native link can
already contain those bytes. If a span contains nonzero data and occurs
exactly once in the corresponding linked section, `unique_linked_va` gives
that address. This byte match cannot establish which symbol supplied it.
`debug_directory_bytes` counts any overlap with stored debug records,
including records the stripped header no longer counts. Both fields are
optional and leave coverage totals unchanged.

At `c689851d` (grouped objects, `/OPT:NOREF`), no data symbol is at its original offset yet:

| section | known | placed | in order | spacings exact | modules in order | modules with exact spacing |
|---------|------:|-------:|---------:|---------------:|-----------------:|---------------------------:|
| .rdata  | 6,791 | 6,590  | 5,685    | 5,953          | 335 of 363       | 77                         |
| .data   | 9,079 | 9,041  | 8,174    | 8,333          | 341 of 367       | 283                        |
| .bss    | 5,626 | 5,575  | 2,124    | 473            | 349 of 373       | 82                         |

- In `.rdata`, symbols start 84 bytes early. After its IAT, the original has three debug
  directory entries (MISC, FPO, CodeView), which a link without `/DEBUG` lacks
  (`--retail-debug` adds them). Then 115
  sources each add 8 bytes: their copies of `ISO_TILE_PIXEL_W` and `ISO_TILE_PIXEL_H`. In the
  original, `ISO_TILE_SIZE` and `ONE_RAD` are adjacent, so it has no room for these copies. RTTI records account for 328 of the
  636 spacing breaks. The original also holds 183 GUIDs from DXGUID.LIB; the objects reference
  only 4 of them.
- In `.data`, symbols start 0x70 bytes late, after a `.CRT$XCU` table of 3,963 slots where
  the original's spans 3,944. 21 of the slots call `_$E` initialisers that have none in the
  original. Two of the original's slots call functions that the source defines as ordinary
  functions: 0x006339A0 in planmgr and 0x006CAE00 in super. The CRT tables that follow are 56
  bytes in both images. The 3,942 initialisers the original's table identifies are all found, and 3,933 of
  them are in order. Type descriptors (`??_R0`, 271 breaks) and string literals (223) account for most of the
  remaining drift.
- `.bss`: 4,706 of the 5,101 spacing breaks are inside a module, and 3,605 of those are next to
  one of the 14 header constants (`RAD_90`, `RECT_NONE`, `CELL_NONE`, ...). The original puts
  these constants in one fixed order in 227 modules. The link uses a different fixed order.
- Imports: both images have the same 15 DLLs in the same order, the same 371 functions, the
  same hints and the same IAT size. Only 3 of the DLLs list their functions in the same order, and
  70 functions sit at their original IAT offset. 367 of the 371 thunks are in order.
- Sizes: `.rdata` is 5,904 bytes short and `.data` is 38,304 bytes short (5,616 of them in
  initialised data). The unpinned link has no `.rsrc`, because it links resources only with
  `--artwork-from`. Neither image has a relocation section (`/FIXED`).
- Unmeasured: 290 of the original's data symbols have no counterpart in the link: 179 DXGUID
  GUIDs, 110 statics and compiler temporaries in the LIBCMT members the link takes (the map does
  not list them, and the tool does not read library members) and one compiler temporary. In the
  other direction, 389 of the project's data definitions have no original address, 230 of them
  the `ISO_TILE_PIXEL` copies. 75,626 bytes of the original's `.rdata` and `.data` (17,548 and
  58,078) are in no placed piece.

#### CodeView object profile

`build.py --codeview` adds VC6's `/Z7` to C++ objects without defining
`_DEBUG`. It writes to `build/exelink/obj_codeview`. With `--group-text`,
the compiler flag is included in the grouped object's directory key.
Pass the printed object directory to `prepare.py`, `link.py` or
`link_diag.py` with `--objdir`.

This reproduces file-backed constants that VC6 drops from its ordinary
release objects. For example, the 35 block-local Dropship UI constants
at `0x007E8380` through `0x007E840B` are present with `/Z7`.
The default object and checker profiles keep their existing flags.

#### The original's link settings

`--retail-link` (with `--strict`) links with the settings the original's image records:
`--retail-order`, `--retail-debug`, `--retail-imports` and the resources
(`--artwork-from`, by default the original).

- `--retail-debug` passes `/DEBUG /PDB:NONE`. LINK then stores MISC, FPO and CodeView debug
  directory entries after the IAT, at the same offset as in the original, and appends the debug
  data after the sections. With a PDB, LINK writes only a CodeView entry. `/DEBUGTYPE:BOTH`
  adds a COFF entry, which the original lacks. Every entry in the original has a file offset and
  no address, and its CodeView entry is about 30 MB long, which means the CodeView data was in
  the image rather than in a PDB. The `.rdata` drift then starts at the `ISO_TILE_PIXEL` copies.
- To let LINK build the import tables, run `tools/setup_link_runtime.sh` once
  after toolchain setup. It takes the 1998 `MSVCRT.DLL` from the cached VS6
  disc and creates a separate `toolchain/wineprefix-link` for LINK. Only
  complete `--opt NOREF` retail links with the original SDK use that prefix.
  They pass the 14 VC6 import libraries and the library built from
  `binkw32.def` directly to LINK. There is no generated slot object or
  replacement jump archive. The strict link checks every resulting IAT slot.
  With Wine's built-in runtime the same inputs placed 298 of 371 slots
  differently. The compiler continues to use its usual prefix.
- Without that prefix or in other profiles, `--retail-imports` stages the
  IAT and lookup tables in retail order.
  If `prepare.py` has written `build/exelink/inputs/crt_tail_layout.json`, `--retail-link`
  checks the CRT contributions against that layout. Complete NOREF and manifest
  REF/NOICF links put each import jump in its own archive member.
- With the original SDK, complete NOREF links use the unmodified VC6 runtime
  archives. LINK searches LIBCMT, OLDNAMES, COMSUPP and LIBCPMT in that order.
  Leaving OLDNAMES implicit moves an alignment gap past COMSUPP. All 585 CRT
  code sections and 371 import jumps share plain `.text` with the program.
  NOREF needs no CRT `/INCLUDE` directives or prepared CRT order. When
  supplied, the CRT layout verifies the stock archives. To test without it,
  replace `--retail-link` with `--retail-order --retail-imports --retail-debug
  --artwork-from orig/gamemd.exe` and omit `--crt-layout`. Keep the complete
  placement map, `--opt NOREF` and the DirectX 6.1 SDK override.
- Rebuild `src/ra2asm/winasm.asm` in cached object directories. Its explicit
  MMX segment avoids the empty, 16-byte-aligned `.text` MASM creates with
  `.model`. For adjacent archived `.text` contributions, the staging pass
  raises alignment to 16 only when the assembled alignment falls short,
  the next paragraph matches the mapped start and the entire gap is INT3
  padding. This also covers splits within a single object, including VQA.
  LINK can take VQA followed by WinASM without padding the first import jump.
- The archived WinASM MMX segment contains six routines that YR replaces.
  Assembly retirement already splits the segment on both sides of that run.
  Python stages the surviving sections as two inputs around the rebuilt voxel
  object. The first keeps the colour routines, interpolation and line buffers.
  The second carries the two unused voxel routines and Int3. LINK joins the
  ordinary `.text$mmx` contributions in input order. The split rejects any
  relocation between the two pieces and leaves the cached objects untouched.
- VC6 can resolve two
  spellings to the same address on different library scans. AudioIDX uses
  `_strcmpi` from stricmp.obj directly. BuildingType uses `itoa`, and the wide
  string calls use the OLDNAMES spellings such as `wcsdup`. In WOnline the
  first direct `_strnicmp` reference follows `ctime`. These spellings reproduce
  the extraction order. The original source spellings are unknown.
- Manifest REF/NOICF retains jumps and code in address order. The 306 program
  jumps and first LIBCMT run share plain `.text`. The 65 later jumps use two
  groups, COMSUPP uses one and the late LIBCMT members use two. Diagnostic links
  retain finer ordering, including the catalog-based program object and locale
  group with `--retail-order`.
  The staged archives keep their original index, symbols and COMDAT selection. Use
  `--crt-layout PATH` to select a layout from a separate prepared build.
- `.rsrc`: LINK writes the CD's resource layout. The digital release's `.rsrc` was rewritten after
  the link: its debug directory still gives the CD's file offsets.
- These fields are not set by link options. The timestamp is the link time, and VC6 LINK has no
  option for it. The `DEBUG_STRIPPED` flag (0x200), a debug directory that lists only the MISC
  entry, and the MISC record naming `tsun.dbg` come from the tool that split the symbols into a
  `.dbg` file. LINK writes a checksum only with `/RELEASE`. The checksum in each release is a
  post-link value that matches neither release's final file.
- The 10,288-byte security directory is an Authenticode signature (SHA-256, DigiCert
  timestamp, certificate issued in 2023) that the digital release appended after the MISC
  record. The CD image does not have it.
- The linker version (6.0), subsystem and its version, OS version, stack and heap sizes, image
  base, section and file alignment, and the section order already match. `report.json`'s
  `data_layout.headers.fields` compares each field.

## How it keeps the image honest

- **Only bodies that equal the original are placed.** A matched row whose compiled bytes differ
  from the original outside relocation sites gives its slot back to the original's bytes, and
  is listed in `link_report.json` (`hybrid_rows_demoted_to_retail_bytes`). In an assembly
  object, every routine must also sit at the offset the original has it at.
- **Reconstructed assembly is placed like a match.** `prepare.py` adds the rows
  `data/progress.csv` records as `RECONSTRUCTED` (`src/ra2asm/`, rebuilt from the exe) to the
  manifest's, and `build.py` retires an archive object's own copy of each routine `src/ra2asm/`
  rebuilds (a static in a section of its own, which `/OPT:REF` drops), so the routines after it
  in the archive's object start a placeable section of their own.
- **References are pinned from the original, not from names.** `pindata.py` reads each
  relocation site of each placed matched function in the original: the dword there, less the
  object's addend, is where the original's reference goes. A name with one address everywhere
  is pinned once. A name the original keeps per module (a COMDAT, a file-local, an inline body
  each module kept its own copy of, a const that a header defines with external linkage) is
  pinned per object. A name whose sites disagree is pinned site by site. No external symbol
  table is needed or read.
- A row in `data/vtable_slot_aliases.csv` can resolve an otherwise unknown
  vtable target to an existing matched body. Its offset is in bytes from the
  first virtual slot. The alias applies only to the named vtable, offset and
  symbol, and the source-data link still checks the target address against the
  original before placing the table.
- **A definition nothing else places takes its address from the field that points at it.** When a
  placed data piece points at a definition in its own object that has no other known address, the
  original's dword there, less the addend, gives that address. The definition is then checked
  against the original like any other, and the piece pointing at it is placed only if it is.
- With pinned import tables, the hybrid link takes a six-byte import thunk from its VC6
  import library when the archive member identifies the DLL and export, its relocation names
  the import slot, and linking that instruction to the independently identified slot reproduces
  the retail bytes. Short import members are expanded by VC6 LIB. The link report records the
  archive and member index for each verified thunk. Other thunks remain retail fill.
- **The linker resolves everything.** There is no `/FORCE`. A name no placed code explains
  gets a stub, and `link_report.json` lists every one.

## Result at `8c294db`

This was measured with the Steam exe and the toolchain `tools/setup_toolchain.sh` fetches:

- The stub link places every one of the manifest's 19,353 addresses at its address, with no drift:
  19,313 as entries of their own, and 40 assembly routines inside their object's entry.
- The hybrid image has `.text`, `.rdata`, `.data` and `.rsrc` byte-identical to retail 1.001.
  97.77% of `.text` comes from compiled source and 2.15% from the toolchain's libraries.
- With source data the four sections are still identical, and 90.95% of all their bytes
  (8,391,297) come from source. Adding `--source-resources` raises that to 92.06%.
- No rows are demoted to the original's bytes.

The section comparison leaves LINK's PE headers and on-disk padding outside its scope.

## Verify a whole-file reconstruction of the retail CD release

With the original CD 1.001 executable in `orig/gamemd.exe`, run the following after
`build.py`. The CD and digital releases carry different resource sections.

```sh
uv run tools/exelink/prepare.py --objdir build/exelink/obj
uv run tools/exelink/link.py --hybrid --source-data --search-literals --source-resources --out build/exelink/pin-cd
uv run tools/exelink/retail_cd.py build/exelink/pin-cd/image.exe
```

The last command writes a separate `gamemd-cd-1001.exe` beside the linker output only
when the SHA-256 of the complete file equals
`b29c47a94d6d414fad3b53ab0f9ebcd0ce22f0a98ca2be6f0c6920c4dd7e2fe2`.
It preserves every on-disk section byte, including padding. It reconstructs the
historical Rich product counts, timestamp, debug-stripped flag, debug directory pointer,
and external-debug filename record. The shipped PE checksum is stale and is preserved.
The Rich counts describe Westwood's build. The pinned sections still include the artwork
and retail fill reported by `compare.json`.

### Verify the native CD link

Start in a fresh checkout after the repository's toolchain setup. Supply the patched
CD 1.001 executable in `orig/gamemd.exe` and the DirectX Foundations 6.1 SDK library
described above. Only this CD build works. Steam, EA App and other executables
fail the input hash check even if renamed to `gamemd.exe`. The script checks both
input hashes before compiling and leaves existing builds alone.

```sh
RA2_DXGUID_LIB=/absolute/path/to/LIB/DXGUID.LIB bash tools/exelink/verify_cd.sh
```

The ordinary objects supply the hybrid placement map. The native link uses the
retail-text objects with that map, the retail ordering passes and VC6 LINK with
`/OPT:NOREF`. These passes still adjust compiler output, including COMDAT, RTTI and
zero-initialised storage order. The CD comparison also requires the original resources.
A plain `--strict` link checks symbol resolution separately.

Partial placement maps can still order independently verified BSS blocks.
When a block cannot be verified, the linker skips it. It no longer tries to
pack fragments of earlier layouts into the available space. The dialog and
keyboard spans require the complete set of neighbouring objects.

The script reconstructs the CD metadata on `build/exelink/cd/strict.exe`, checks
the SHA-256 above and compares all 4,813,072 bytes of
`build/exelink/cd/gamemd-cd-1001.exe` with the input. With the bundled VC6 GUID
library the same comparison leaves 167,724 differing bytes.

The native option removes the FPO and CodeView streams and writes the historical CD
debug records. It keeps the linked code, game data, resources, and section extents. The SHA
gate rejects the result while any native code, data, section layout, or resource
bytes differ. Add `--compare CD` (the CD 1.001 executable) to report the differing file
bytes and first mismatch in each CD section after metadata reconstruction. The comparison
checks the reference SHA-256 and counts header, section padding and trailer differences
separately. A change in virtual size is reported even if the on-disk section bytes agree.
With `--compare`, a link whose sections end elsewhere than the CD's is still measured: the
metadata follows the link's own extent, and each section is compared from its own start in
either file, with the length difference counted as differing bytes. The first line is the
whole-file distance in bytes. The code section's line also counts the differing bytes that
lie in an address of data in both files, and the last line names every PE header field that
still differs.

```sh
uv run tools/exelink/retail_cd.py --native --compare orig/gamemd-retail.exe build/exelink/<name>/strict.exe
```

## What the link found in the source

The tools list these so they can be fixed in the source, and the link works around them
meanwhile. The current source has neither:

- A function defined out of line in more than one object. `link_report.json` lists each one
  (`duplicate_definitions`).
- An entry in `data/functions.csv` that is only padding. As a function it would shrink its
  neighbour's slot. `prepare.py` leaves padding-only entries out of the layout and prints them.

The geometry constants in `geometry.h` have translation-unit scope. For example, the
initializers in `_astar.cpp` and `abstract.cpp` store `CELL_NONE` at 0x0087F548 and
0x00887660 respectively. The declarations in `globals.h` use the same unnamed namespace.
A source-scoped binding such as `src/abstract.cpp::?CELL_NONE@<unnamed>@@3VCell@@B`
identifies the variable across builds, where VC6 varies the path and number in its COFF name.

## Files

| file | role |
|---|---|
| `build.py`, `prepare.py`, `link.py`, `paths.py` | the driver and the inputs |
| `stubgen.py` | plans the layout: providers, stubs, fillers, renames, the `/ORDER` file |
| `pindata.py` | derives every pinned address from the original's relocation sites |
| `hybrid.py` | the original's data as an object; checks and trims compiled bodies |
| `datasource.py`, `rttimap.py` | source data: which data pieces equal the original's, and RTTI names |
| `taillink.py`, `tail_layout.py`, `crt_ident.py` | find and order the library tail |
| `mapcheck.py`, `compare_image.py` | the address check and the section comparison |
| `export_map.py` | the shareable symbol map (address, name, size, kind) |
| `coffgen.py`, `comdatize.py`, `implib.py`, `binkw32.def`, `link_diag.py`, `coff_equivalence.py`, `verify_vtable.py`, `verify_relocations.py` | COFF reading and writing, the Bink import library, LINK plumbing |

The `test_*.py` files run with the rest of `tools/` (`python -m unittest discover -s tools`).
The LINK probes run when Wine and the toolchain are installed.

## Origin and licence

Ported from the link pipeline of [gagarin](https://github.com/r-melvin/gagarin), another
matching decompilation of the same executable. Its author contributes it here under the MIT
licence, as for the rest of `tools/`. The `M1`/`M2`/`M3` that some comments mention are
gagarin's names for the stub link, the hybrid image and source data.

## Unpinned object-order probe

`order_probe.py` links the supplied objects in command-line order with VC6 LINK, keeps the
external functions in the specified manifest range, and reads the map. It compares each start
with its immediate neighbour in retail. An absolute base address is unnecessary. A negative
linked distance indicates a reversal. The probe reports missing functions by object and symbol.
It uses a temporary no-entry DLL with unresolved external references allowed for layout only.

To see which direction layout moved across a batch of native links, run
`uv run tools/exelink/compare_layout.py baseline.map candidate.map [candidate2.map ...]`
with maps for the current manifest. The JSON reports address movement and counts
function pairs that gained or lost strict retail order. It compares pairs placed in
both maps and lists missing or newly placed retail addresses separately.

To distinguish displaced RTTI from a changed class hierarchy, run
`uv run tools/exelink/compare_rtti.py baseline.exe candidate.exe [candidate2.exe ...]`.
It finds classes through their vtable locators in each image and compares the
hierarchy signature, flags, locator offsets and ordered base subobjects by type
name. It ignores relocated addresses and reports missing or added classes.
An exit status of 1 indicates differences and 2 indicates an unreadable input.

To test grouping in a complete unpinned build, put one repository-relative C++
source path per line in a file and run `build.py --group-text FILE`. Pass the
printed object directory to `link_diag.py --strict --objdir DIR`. Selected
modules have their ordinary functions in a shared text section. The remaining
modules keep their usual packaging. Each distinct selection has a separate object
directory so that partial rebuilds can reuse only compatible objects.
`build.py --group-text` groups all C++ modules for comparison. Grouping changes
which functions LINK can discard and can change relative call distances. Check
each candidate module before adopting a profile.

### Crate through DIB, including the startup registrations

The following partial link spans 13 consecutive modules. AHandle supplies an
earlier copy of the shared debug-print routine. Its presence removes 16 bytes
from DDraw in this fixture.

```sh
obj=build/obj/src
uv run tools/exelink/order_probe.py 0x004A1540 0x004A6A59 \
  "$obj/ahandle.obj" "$obj/ccfile.obj" "$obj/cheklist.obj" "$obj/control.obj" \
  "$obj/crate.obj" "$obj/crc.obj" "$obj/crcpipe.obj" "$obj/crcstraw.obj" \
  "$obj/credits.obj" "$obj/cstraw.obj" "$obj/cstream.obj" "$obj/data.obj" \
  "$obj/ddraw.obj" "$obj/delay.obj" "$obj/dial8.obj" "$obj/dialog.obj" \
  "$obj/dib.obj" "$obj/pipe.obj" "$obj/straw.obj" \
  --group-text src/cstream.cpp --group-text src/ddraw.cpp \
  --group-text src/delay.cpp --group-text src/dial8.cpp --group-text src/dib.cpp
```

All 181 starts are present and all 180 adjacent distances agree with retail.
Enabling identical COMDAT folding loses one measured start.

The one-byte return at 0x004A5090 is an empty function defined before Delay
(`FUN_004A5090`), not an initializer: retail's `.CRT$XCU` has no entry for it.
`globals.h` declares `CELL_NONE` and `COORD_NONE` only where geometry.h has not
already defined them, so no module registers the empty initializers a
redeclaration would add.

### Individual intervals

After building the checker objects, this shell command measures the eight modules from Crate
through Data. CCFile supplies earlier definitions of shared functions, and Pipe and Straw
satisfy base-class references.

```sh
obj=build/obj/src
uv run tools/exelink/order_probe.py 0x004A1540 0x004A3C03 \
  "$obj/ccfile.obj" "$obj/crate.obj" "$obj/crc.obj" "$obj/crcpipe.obj" \
  "$obj/crcstraw.obj" "$obj/credits.obj" "$obj/cstraw.obj" "$obj/cstream.obj" \
  "$obj/data.obj" "$obj/pipe.obj" "$obj/straw.obj" --group-text src/cstream.cpp
```

| Configuration | Starts found | Exact adjacent spacings |
|---|---:|---:|
| Stock objects, omit CCFile | 96/96 | 91/95 |
| Stock objects, CCFile first | 96/96 | 92/95 |
| CCFile first, group CStream's ordinary functions | 96/96 | 95/95 |

CCFile supplies four shared functions that otherwise occupy 160 bytes before
`Load_Cached_Or_Allocated_File_Wstring` at 0x004A3970. The CStream object from the usual
build puts the scalar deleting destructor (0x004A3110) immediately after the constructor.
Compiling with `/Og /Oi /Ot /Oy /Ob2 /Gs /Gf` groups the ordinary functions in one text
section and leaves the compiler-generated destructor in a separate COMDAT. All 25 CStream
functions still match. Adding `/Gy` to those same options reproduces the earlier placement.
Lowercase `/Gf` preserves the writable pooled string literals produced by VC6 SP3 with `/O2`.
VC6 SP3 ignores `/Gy-`, so appending that switch to `/O2` does not perform this test.

With both changes, every measured start is in retail order and all 95 spacings match.
This measures code layout in this range only.

The same probe finds all 25 starts from Dial8 through DIB. With stock Dial8, Dialog and DIB
objects alone, 20 of the 24 adjacent distances match. Grouping ordinary functions in Dial8
and DIB brings that to 23. The remaining 48 bytes appear between
`Dial8Class::Set_Direction` (0x004A5960) and its class's scalar deleting destructor
(0x004A59A0).

```sh
obj=build/obj/src
uv run tools/exelink/order_probe.py 0x004A5390 0x004A6A59 \
  "$obj/cheklist.obj" "$obj/control.obj" "$obj/dial8.obj" "$obj/dialog.obj" "$obj/dib.obj" \
  --group-text src/dial8.cpp --group-text src/dib.cpp
```

With the earlier retail owners first, all 24 distances match. The link map places
`GadgetClass::Flag_List_To_Redraw` and `Is_To_Redraw` in Cheklist, and `Peer_To_Peer` in
Control, in agreement with the manifest at 0x00488690, 0x004886A0 and 0x0048E650.
Each takes 16 bytes of aligned space in the Dial8-only ordering. Adding Cheklist alone
removes 32 bytes of the gap. Adding Control as well removes the final 16.

With `--hybrid --source-resources`, RC compiles the dialog, menu and version
templates in `src/resources/gamemd.rc`. CVTRES and LINK resolve their resource
directory. The hybrid link builds the complete ordinal directory, data records
and DWORD-aligned payload layout. The player's image supplies the artwork groups
listed in `src/resources/artwork_groups.csv` and the icon and cursor images
they reference. Only the templates, directory and padding count toward project
coverage. Both the assembled section and its final linked image must match retail.

The Steam resource section stores payloads in ordinal order on four-byte boundaries.
The retail 1.001 CD keeps the compiled template order and groups its icon and cursor
images with their group records. Its payload area starts on a 16-byte boundary and
each payload occupies a multiple of eight bytes. The packer reconstructs both layouts
and requires the resulting section to equal the input edition byte for byte.

In a Wine 11.0 startup test, the official 1.001 CD executable and its pinned rebuild
both created the primary surface and reached the launcher notification in WinMain.
The Steam executable reached the main menu in the same Wine environment.
[Runtime comparison and breakpoint addresses](https://github.com/gibbo101/ra2-decomp/issues/19#issuecomment-7405368128).

The source-data link also places whole VC6 archive data sections and sized
common symbols from CRT and SDK members at verified addresses. It resolves
file-local symbols within their member, checks relocation addends, and keeps
ambiguous or overlapping ranges as fill. The placement report credits those
bytes to the library. Uninitialized storage counts toward virtual size only.

### Native import ordering probe

For a strict native link, `import_order.py` measures how VC6 LINK orders imports within each DLL. The first pass prints response-file options in the reference image's import order. Insert them as a block before the object list and link. The second pass reads that calibration image and prints a replacement block. Keep the other linker inputs and options identical across both links, then verify the resulting image.

```sh
uv run tools/exelink/import_order.py orig/gamemd.exe > first.rsp
# Insert first.rsp's lines before the first object in the native link response file and link.
uv run tools/exelink/import_order.py orig/gamemd.exe --calibrated first.exe > second.rsp
# Replace the first block with second.rsp's lines and link again.
uv run tools/exelink/import_order.py orig/gamemd.exe --verify second.exe
```

This optional experiment uses the reference import order as an explicit target. LINK produces its own import descriptors, thunks and addresses. Verification compares DLL order and the offset of every named or ordinal import from the beginning of the IAT. An identical IAT RVA or byte-identical import directory requires a separate image comparison.

### Scoring native address changes

For a storage-only layout experiment, link the baseline response file again with
`/FIXED:NO` in place of `/FIXED` and distinct output paths. Supply each proposed
layout as a CSV with columns `site,before,after`. These are the operand VA and
the old and proposed linked values (including the symbol addend), in decimal or
`0x` notation. Derive the rows from the affected COFF references. Include every
affected absolute code operand for a whole-section prediction.

```sh
uv run tools/exelink/score_address_moves.py baseline.exe relocatable.exe orig/gamemd.exe plan.csv
```

The score counts recovered and lost retail bytes independently. The relocation
witness must have identical code and supplies the actual HIGHLOW operand sites.
Validate the selected plan with a native link to check its predicted placements
and the other sections.

Add `--manifest data/manifest.csv` to count functions that become byte-exact
and list the addresses of any that lose an exact match. The comparison uses
the supplied function ranges at fixed addresses. Alignment bytes outside those
ranges still contribute to the overall byte count.
