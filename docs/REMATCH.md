# Functions to re-match

No function still needs a construct solely to steer VC6's code generation. One group of
globals needs to stay together when relinking to preserve the retail program's behaviour.

Verdicts:
- **FORCING**: without the construct the function itself no longer matches. The score is
  the checker's result after removal (our bytes / original bytes).
- **SIDE-EFFECT**: without the construct the function still matches, but the functions
  listed stop matching.
- **RELINK LAYOUT**: every function matches without the construct; it keeps data in its
  retail layout when the exe is relinked from source.

| address | function | file | construct | verdict |
|---|---|---|---|---|
| 0x00793280 | WOL player readiness dialog | src/wonline.cpp | `ReadinessDialogState` groups the server, null cell and eight ready flags. Retail reads seven checkbox states from bytes preceding the first flag (see docs/BUGS.md). The grouping preserves that layout after relinking. The retail accesses establish the offsets but do not establish an original struct. | RELINK LAYOUT |

FORCING 0, SIDE-EFFECT 0, RELINK LAYOUT 1.

## Map generation

`MapGeneratorClass::Generate_Random_Map` (0x00598960) now sets up the progress dialog
in place, as in TibSun and the RA2 twin. It shares the loop that resets region and spread
IDs with `Seed_Land`. Both callers check the grid before calling `Reset_Cell_Data`.
Two decompilations of base RA2 (meastes and RobinDigitalPro) have the same helper.
RobinDigitalPro notes that the map generator destructor (0x005771B0) matches only with it.
The generator deletes regions by index. `Destroy_Cell_Regions` keeps TibSun's null check
on the region pointer.

Calling `Destroy_Cell_Regions` in place of the reset and deletion loops gives
74.6% at 0x00598960. With only the reset shared, VC6 expands
`VectorClass<Cell>::Clear` after `Create_Tiberium` and calls it at 0x0042F7C0
inside `Cleanup`. The generator destructor (0x005958E0) and the region deleting
destructor (0x005AC290) also retain their original bytes.
