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
| 0x00598960 | MapGeneratorClass::Generate_Random_Map | src/mapgen.cpp | single-use helper `Initialize_Map_Progress` (evidence: none; game.exe's twin 0x0057A0D0 has it inline, no out-of-line copy) | FORCING 94.2% (3042/3018); class (a): `VectorClass<Cell>::Clear` expands inside `Cleanup()` where the exe calls it, the same loss that blocks ~MapGeneratorClass's Destroy_Cell_Regions form. Making `ProgressScreenClass::Clear_Dialog`'s one-statement body visible in its header restores the vector call (99.0%, 3029/3018; the exe still joins the final update's two exits and calls Clear_Dialog 0x00643E70) but drops Generate_Urban_Buildings to 86.8%; Attempts (7 Dec): with Initialize_Map_Progress written out, the only lever found is spelling 24 or more of the 26 callback sites `RMGCallback && RMGCallback();` (MATCH), which steers the inline pool through the function's own size; every source writes `if` (meastes' matched 0x0057A0D0 and Init_Map, RobinDigitalPro's tree, TibSun, our Init_Map); `while ((cell = Map.Iterate()))`, bare `if (SeedData.MapType)`, unguarded deletes, `Destroy_Cell_Regions()` (74.6%) and TibSun's written-out Cleanup (93.2%) give no `if` form above 94.2% |
| 0x00796960 | Poke_The_Host | src/wonline.cpp | single-use helper `Current_Channel_Type` (evidence: none; game.exe's twin 0x00750F60 has it inline, no out-of-line copy) | FORCING 47.5% (451/441); Attempts (7 Dec): RobinDigitalPro's form (Get_Channel_Host plus stricmp) and meastes' (owner loop written out) both 47.5%; any one trivial inline site after `Is_Channel_Owner()` gives MATCH (keeps `ArrayList<User>::get` 0x7ACB90 a call), but the only candidate, a `Wide_Text` wrapper over Narrow_To_Wide, has no evidence in any tree or exe and costs OnChannelJoin 0x007A5890 (99.9%) by declaration weight |
| 0x0078F200 | FUN_0078F200 | src/wonline.cpp | wrapper used several times in one function `Wide_Squad_Name` (evidence: none; game.exe's twin 0x0074A120 has it inline, no out-of-line copy) | FORCING 61.6% (968/959); Attempts (7 Dec): best natural 61.6% with a named `squad_name`; it needs exactly 4 or 5 trivial inline sites after the first getValue to keep `keyHash` 0x7AE0C0 a call; the same unbacked `Wide_Text` wrapper at the 4 sites MATCHes, with the same OnChannelJoin cost; Narrow_To_Wide as an inline argument 58.9% |
| 0x0051B350 | InfantryClass::Tunnel_AI | src/infantry.cpp | wrapper used several times in one function `_Tube_Divisor` (evidence: none; the game.exe and ts-game.exe twins have it inline, no out-of-line copy) | FORCING 83.4% (1918/1881) with TibSun's `if (tube_dir % 2)` divisor; `Facing_Is_Diagonal(tube_dir) ? ... : ...` also gives 83.4%; Attempts (7 Dec): best natural 83.9% (1923/1881) adding TS's discarded `Get_Coord();` after `TubeClass * tube = Tubes[CurrentTube];` (ts-game 0x004D4830 calls it at 0x004D48D4, as TibSun's unit.cpp and our UnitClass::Tunnel_AI have it) and the unit twin's `LastTubeCoord + TPoint2D<int>(delta.X, delta.Y)`; the gap is then 2 inline sites after `Distance(LastTubeCoord)`, where TPoint3D::Length 0x0041C380 still expands; RobinDigitalPro's if/else divisor form matches only through his own stand-in forwarders |
| 0x00789B60 | FUN_00789B60 (WOL create-game dialog) | src/wonline.cpp | one `bool test` reused in seven split comparisons (`test = cond; if (test)`): `ScreenWidth >= 1024`, `== IDCANCEL`, `g_MaxPlayers < 2`, `result == 0x800401F8`, `result != 0`, `index < 0`, `window != NULL` (evidence: none) | FORCING 99.8% (2312/2312) without any one of the seven; Attempts (7 Dec): plain ifs at all seven sites stay at 99.8% (one `lea` operand order in the inlined Player_Name_To_Index loop); meastes' Host_Game and TibSun's IDC_NEWGAME write plain ifs, RobinDigitalPro needed dead count anchors for the same lea; `switch (result)` 57.5%, else-if chain 99.8%, `if (FAILED(result))` nesting 75.1% |
| 0x00793280 | WOL player readiness dialog | src/wonline.cpp | `ReadinessDialogState` groups the server, null cell and eight ready flags. Retail reads seven checkbox states from bytes preceding the first flag (see docs/BUGS.md). The grouping preserves that layout after relinking. The retail accesses establish the offsets but do not establish an original struct. | RELINK LAYOUT |

FORCING 5, SIDE-EFFECT 0, RELINK LAYOUT 1.
