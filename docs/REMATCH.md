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

| address | function | file | construct | verdict |
|---|---|---|---|---|
| 0x00659E30, 0x00659CA0 | FUN_00659E30 (via FUN_00659CA0) | src/radbeam.cpp | FUN_006599C0's body written out instead of called (evidence: base RA2's twin writes Compute_Delta out in Setup_Swing too; game.exe's Compute_Delta 0x00635B30 has no callers) | FORCING FUN_00659CA0 32.6% (538/388) with the call: FUN_00659E30 falls under the inline cap; class (a): with the call, Setup_Swing expands into Draw_Swing where the exe calls 0x00659E30; Attempts (7 Dec): with the call, no Setup_Swing spelling (Delta copies, the twin's x/y/z form, per-field division) gets over the 27-unit inline cap; a gauge needs about eight statements more (best call form 37.7%). Draw_Swing itself is now the twin's Draw_Line loop |
| 0x0051D0D0 | InfantryClass::Scatter | src/infantry.cpp | single-use helper `Cell_Fraction` (evidence: none; the game.exe and ts-game.exe twins have it inline, no out-of-line copy) | FORCING 82.8% (1562/1568) |
| 0x00598960 | MapGeneratorClass::Generate_Random_Map | src/mapgen.cpp | single-use helper `Initialize_Map_Progress` (evidence: none; game.exe's twin 0x0057A0D0 has it inline, no out-of-line copy) | FORCING 94.2% (3042/3018); class (a): `VectorClass<Cell>::Clear` expands inside `Cleanup()` where the exe calls it, the same loss that blocks ~MapGeneratorClass's Destroy_Cell_Regions form. Making `ProgressScreenClass::Clear_Dialog`'s one-statement body visible in its header restores the vector call (99.0%, 3029/3018; the exe still joins the final update's two exits and calls Clear_Dialog 0x00643E70) but drops Generate_Urban_Buildings to 86.8% |
| 0x005A45E0 | MapGeneratorClass::Place_Forest | src/mapgen.cpp | single-use helper `Delete_Forest_Search` (evidence: moderate, RobinDigitalPro's tree keeps it in Place_Forest; meastes' matched Place_Forest_00585dc0.cpp writes it out; game.exe's twin 0x00585DC0 has it inline, no out-of-line copy) | FORCING 98.8% (1276/1267); class (a): `delete queue` expands ??_G 0x005AC340 where the exe calls it; 8..16 units of slack, no flip from sites after it |
| 0x006691E0, 0x0066D530 | RulesClass::Audio_Visual_Rules, RulesClass::General | src/rules.cpp | single-use helper `Sound_From_Name` (evidence: none; both twin trees read each sound through TibSun's one-level `CCINIClass::Get_VocType` instead; game.exe's twin 0x00643E10 has it inline at 79 sites, no out-of-line copy) | FORCING 69.3%, 73.8%; class (a) in Audio_Visual_Rules (TypeList/VectorClass constructors and operator= flip), (b) in General; ccini.h's Get_VocType at all 103 sites gives 77.6% (9836/10016), (a): 2..8 units short at CreditTicks, LightningSounds, TreeFire, OnFire and IceCrackSounds; none of 18 Get_VocType bodies or 6 single-level Read_Sound bodies fits |
| 0x00796960 | Poke_The_Host | src/wonline.cpp | single-use helper `Current_Channel_Type` (evidence: none; game.exe's twin 0x00750F60 has it inline, no out-of-line copy) | FORCING 47.5% (451/441) |
| 0x0078F200 | FUN_0078F200 | src/wonline.cpp | wrapper used several times in one function `Wide_Squad_Name` (evidence: none; game.exe's twin 0x0074A120 has it inline, no out-of-line copy) | FORCING 61.6% (968/959) |
| 0x0051B350 | InfantryClass::Tunnel_AI | src/infantry.cpp | wrapper used several times in one function `_Tube_Divisor` (evidence: none; the game.exe and ts-game.exe twins have it inline, no out-of-line copy) | FORCING 83.4% (1918/1881) with TibSun's `if (tube_dir % 2)` divisor; `Facing_Is_Diagonal(tube_dir) ? ... : ...` also gives 83.4% |
| 0x007BB350 | XSurface::Draw_Ellipse | src/xsurface.cpp | each arc's loop entered at its step by `goto flat_step;` / `goto steep_step;`: the exe's loops are plain step, test, plot loops, and the goto only stops VC6 sharing `2 * rady_squared` and `pitch * 2` between the two arcs (meastes' base-RA2 text) | FORCING 26.6% (1523/1478) as `for (;;) { step; if (!test) break; plot; }`; class (a): the exe computes `2 *` with `lea` three times and a `neg`, where the plain loops share them (add/sub); Attempts (7 Dec): every structured loop shape (for/while/do with break, step duplicated, `* 2`, `x + x`, separate arc locals) gives 26.6% or less; the loops need a second back edge that survives to VC6's hoisting, which only the goto or a `continue` past the last plot's store gives |
| 0x00789B60 | FUN_00789B60 (WOL create-game dialog) | src/wonline.cpp | one `bool test` reused in seven split comparisons (`test = cond; if (test)`): `ScreenWidth >= 1024`, `== IDCANCEL`, `g_MaxPlayers < 2`, `result == 0x800401F8`, `result != 0`, `index < 0`, `window != NULL` (evidence: none) | FORCING 99.8% (2312/2312) without any one of the seven |

FORCING 10, SIDE-EFFECT 0.
