# Link measurements superseded

Measurements from `tools/exelink/` taken while the native link was being brought into the
original's order, kept as recorded. The tools' README holds the current results.

## Native data layout at `c689851d`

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


## Unpinned object-order probe fixtures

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
