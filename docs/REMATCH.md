# Functions to re-match

These functions match only through a construct the rules do not allow, one that exists to
steer the compiler: a dead local, a statement with no effect, a constant test, an empty
block, or a helper or forwarder with no evidence that the original had it. Each one needs a
natural form that matches before the construct can go, and each stays matched with the
construct until then.

Verdicts:
- **FORCING**: without the construct the function itself no longer matches. The score is
  the checker's result after removal (our bytes / original bytes).
- **SIDE-EFFECT**: without the construct the function still matches, but the functions
  listed stop matching.

| address | function | file | construct | verdict |
|---|---|---|---|---|
| 0x00511850 | HouseTypeClass::Read_INI | src/houstype.cpp | `char & p = Prefix; p = prefix[0];` alias for one store | FORCING, 99.7% (2325/2325); class (b): the Prefix store sinks below the next Get_Float's argument loads; `*prefix`, `this->Prefix` and a named char do the same |
| 0x0073CEC0 | UnitClass::Draw_It | src/unit.cpp | forwarder `Coord_Pixel` (evidence: moderate) | FORCING 93.3% (1417/1417); class (b): frame and slots only, Move_Coord expanded both ways; a named, scoped or explicit `Coord` local is (b) too |
| 0x00659E30, 0x00659CA0 | FUN_00659E30 (via FUN_00659CA0) | src/radbeam.cpp | FUN_006599C0's body written out instead of called (evidence: base RA2's twin writes Compute_Delta out in Setup_Swing too) | FORCING FUN_00659CA0 32.6% (538/388) with the call: FUN_00659E30 falls under the inline cap; class (a): with the call, Setup_Swing expands into Draw_Swing where the exe calls 0x00659E30 |
| 0x0051D0D0 | InfantryClass::Scatter | src/infantry.cpp | single-use helper `Cell_Fraction` (evidence: none) | FORCING 82.8% (1562/1568) |
| 0x005958E0 | MapGeneratorClass::~MapGeneratorClass | src/mapgen.cpp | single-use helper `Reset_Cell_Data` (evidence: none) | FORCING 81.7% (763/725); class (a): TibSun's `Destroy_Cell_Regions()` expands VectorClass<int>::Clear where the exe calls it; with `delete MapRegions[i]` (no null test) in Destroy_Cell_Regions the destructor matches, but Generate_Random_Map then expands VectorClass<Cell>::Clear (one site short after `Cleanup()`) |
| 0x005958E0 | MapGeneratorClass::~MapGeneratorClass | src/mapgen.cpp | single-use helper `Delete_Regions` (evidence: none) | FORCING 81.7% (763/725); class (a), as Reset_Cell_Data |
| 0x00598960 | MapGeneratorClass::Generate_Random_Map | src/mapgen.cpp | single-use helper `Initialize_Map_Progress` (evidence: none) | FORCING 94.2% (3042/3018) |
| 0x005A45E0 | MapGeneratorClass::Place_Forest | src/mapgen.cpp | single-use helper `Delete_Forest_Search` (evidence: moderate, RobinDigitalPro's and meastes' trees keep it in Place_Forest) | FORCING 98.8% (1276/1267); class (a): `delete queue` expands ??_G 0x005AC340 where the exe calls it; 8..16 units of slack, no flip from sites after it |
| 0x005EC3A0 | FUN_005EC3A0 | src/netshare.cpp | single-use helper `Format_Slot` (evidence: none) | FORCING 94.1% (1246/1247) |
| 0x005E6230 | LBRestoreSelections | src/netshare.cpp | single-use helper `LBSelectText` (evidence: moderate) | FORCING 60.2% (672/516) |
| 0x005EA3E0 | FUN_005EA3E0 | src/netshare.cpp | single-use helper `Build_Country_String` (evidence: none) | FORCING 63.6% (1338/1277) |
| 0x006691E0, 0x0066D530 | RulesClass::Audio_Visual_Rules, RulesClass::General | src/rules.cpp | single-use helper `Sound_From_Name` (evidence: none) | FORCING 69.3%, 73.8%; class (a) in Audio_Visual_Rules (TypeList/VectorClass constructors and operator= flip), (b) in General; ccini.h's Get_VocType at all 77 sites loses the same |
| 0x006BB9A0 | WinMain | src/startup.cpp | single-use helper `Read_Setup_Options` (evidence: none) | FORCING 67.7% (10307/10261); class (a): the CCINIClass and TClassFactory<CStreamClass> constructors expand where the exe calls them; RA1's STARTUP.CPP has this helper with the same socket and DestNet body |
| 0x006D7560 | Tactical::Draw_Tiles | src/tactical.cpp | single-use helper `Project_Tile_Left` (evidence: none) | FORCING 54.9% (810/730); class (a): TibSun's site spelling expands Coord_To_Pixel 0x006D2140 where the exe calls it |
| 0x0076B180 | WDTState::Create_Territories | src/wdtnet.cpp | wrapper used several times in one function `WDT_Unbias` (evidence: moderate, RobinDigitalPro's RA2 1.001 tree has it at the same 24 reads) | FORCING 85.8% (1357/1338); class (a): rc_ptr<WDTTerritory>'s constructor 0x0076B790 expands where the exe calls it |
| 0x00732280 | FUN_00732280 | src/uicmnds.cpp | single-use helper `Has_Unselected_Combatants` (evidence: none) | FORCING 44.8% (784/766); class (a): Is_Owned_Active x3 and DynamicVectorClass<TechnoClass *>'s constructor expand where the exe calls them |
| 0x00646480 | Axis_To_Quat (+ Trackball) | src/quat.cpp | single-use helper `Quat_Normalize` (evidence: moderate (site)) | FORCING 36.4% (252/266); class (a) in Trackball only: TibSun's `tmp = Normalize(tmp)` matches Axis_To_Quat, but Trackball expands Quaternion::Scale 0x00645CD0 where the exe calls it; spellings that keep Scale a call also call Vector3::Length |
| 0x00434CD0 | BitText::DrawText | src/bittext.cpp | single-use helper `Char_Bitmap` (evidence: none) | FORCING 77.8% (1692/1644) |
| 0x00552D60 | LoadProgressManager::Draw | src/ldprgmgr.cpp | single-use helper `Upper_Case` (evidence: none) | FORCING 79.1% (5201/5010); class (a): FUN_00554100 x2, FUN_00554150, FUN_00554280 and two file destructors expand where the exe calls them |
| 0x00552D60 | LoadProgressManager::Draw | src/ldprgmgr.cpp | single-use helper `Coop_Brief_Rect` (evidence: moderate) | FORCING 57.2% (5153/5010), with Brief_Rect; class (a): the same items as Upper_Case |
| 0x00552D60 | LoadProgressManager::Draw | src/ldprgmgr.cpp | single-use helper `Background_Name` (evidence: none) | SIDE-EFFECT (0x005541C0 not emitted); class (a) when written out in a block: Draw loses too, and FUN_005541C0 expands at its last site where the exe calls it |
| 0x00796960 | Poke_The_Host | src/wonline.cpp | single-use helper `Current_Channel_Type` (evidence: none) | FORCING 47.5% (451/441) |
| 0x00533FD0 | Allocate_Surfaces | src/init.cpp | wrapper used several times in one function `System_Memory_Flag` (evidence: none) | FORCING 57.8% (1133/1137); class (a): the exe has `xor; test; setne` at each site, a byte widened to a bool argument; `x ? 1 : 0` lacks the xor, and DSurface's constructor tests the byte with `cmp al,1` |
| 0x0078F200 | FUN_0078F200 | src/wonline.cpp | wrapper used several times in one function `Wide_Squad_Name` (evidence: none) | FORCING 61.6% (968/959) |
| 0x0051B350 | InfantryClass::Tunnel_AI | src/infantry.cpp | wrapper used several times in one function `_Tube_Divisor` (evidence: none) | FORCING 83.9% (1923/1881) |
| 0x007BB350 | XSurface::Draw_Ellipse | src/xsurface.cpp | each arc's loop entered at its step by `goto flat_step;` / `goto steep_step;`: the exe's loops are plain step, test, plot loops, and the goto only stops VC6 sharing `2 * rady_squared` and `pitch * 2` between the two arcs (meastes' base-RA2 text) | FORCING 26.6% (1523/1478) as `for (;;) { step; if (!test) break; plot; }`; class (a): the exe computes `2 *` with `lea` three times and a `neg`, where the plain loops share them (add/sub) |
| 0x00789B60 | FUN_00789B60 (WOL create-game dialog) | src/wonline.cpp | one `bool test` reused in seven split comparisons (`test = cond; if (test)`): `ScreenWidth >= 1024`, `== IDCANCEL`, `g_MaxPlayers < 2`, `result == 0x800401F8`, `result != 0`, `index < 0`, `window != NULL` (evidence: none) | FORCING 99.8% (2312/2312) without any one of the seven |
| 0x00618D40 | OwnerDraw::ListBoxHandler | src/ownrdraw.cpp | WM_PAINT's row index declared with a dead initialiser between the count and style reads (`int index = 0;`, then assigned from LB_GETTOPINDEX after the style read); it only puts the index ahead of the style in symbol order (evidence: none; the plain declaration matches at none of 64 declaration weights) | FORCING 81.4% (14670/14666) with `int index = SendMessage(...)` after the style read; class: 4 bytes longer from slot order; the tool's (a) items are jump-table bytes decoded after the shift |

FORCING 27, SIDE-EFFECT 1.
