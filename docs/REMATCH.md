# Functions to re-match

These functions match only through a construct the rules do not allow, one that exists to
steer the compiler: a dead local, a statement with no effect, a constant test, an empty
block, a helper or forwarder with no evidence that the original had it, or a named local
that only splits an expression to spend the inline budget. Each one needs a
natural form that matches before the construct can go, and each stays matched with the
construct until then.

Verdicts:
- **FORCING**: without the construct the function itself no longer matches. The score is
  the checker's result after removal (our bytes / original bytes).
- **SIDE-EFFECT**: without the construct the function still matches, but the functions
  listed stop matching.
- **RELINK LAYOUT**: every function matches without the construct; it keeps data in its
  retail layout when the exe is relinked from source.

| address | function | file | construct | verdict |
|---|---|---|---|---|
| 0x00598960 | MapGeneratorClass::Generate_Random_Map | src/mapgen.cpp | single-use helper `Initialize_Map_Progress` (evidence: none; game.exe's twin 0x0057A0D0 has it inline, no out-of-line copy) | FORCING 94.2% (3042/3018); class (a): `VectorClass<Cell>::Clear` expands inside `Cleanup()` where the exe calls it, the same loss that blocks ~MapGeneratorClass's Destroy_Cell_Regions form. Making `ProgressScreenClass::Clear_Dialog`'s one-statement body visible in its header restores the vector call (99.0%, 3029/3018; the exe still joins the final update's two exits and calls Clear_Dialog 0x00643E70) but drops Generate_Urban_Buildings to 86.8%; Attempts (7 Dec): with Initialize_Map_Progress written out, the only lever found is spelling 24 or more of the 26 callback sites `RMGCallback && RMGCallback();` (MATCH), which steers the inline pool through the function's own size; every source writes `if` (meastes' matched 0x0057A0D0 and Init_Map, RobinDigitalPro's tree, TibSun, our Init_Map); `while ((cell = Map.Iterate()))`, bare `if (SeedData.MapType)`, unguarded deletes, `Destroy_Cell_Regions()` (74.6%) and TibSun's written-out Cleanup (93.2%) give no `if` form above 94.2%; Attempts (13 Dec): YR's GRM equals base RA2's twin 0x0057A0D0 instruction for instruction except Cleanup's expanded copy, where RA2 also expands Delete_Index and Clear; RA2's out-of-line Cleanup, Init_Regions, Make_Regions and Update_Progress equal YR's, so YR's change to the source left no code behind. No exe has the progress setup out of line, and PROGBAR2.SHP is used only here. RobinDigitalPro's level-2 RA2 form (mischa85's text) gives 93.6%. The written-out form needs one more inline site after `Cleanup()`, or about 120 nodes less own size (what the 24 `&&` callback sites supply) |
| 0x00793280 | WOL player readiness dialog | src/wonline.cpp | `ReadinessDialogState` groups the server, null cell and eight ready flags. Retail reads seven checkbox states from bytes preceding the first flag (see docs/BUGS.md). The grouping preserves that layout after relinking. The retail accesses establish the offsets but do not establish an original struct. | RELINK LAYOUT |

FORCING 1, SIDE-EFFECT 0, RELINK LAYOUT 1.
