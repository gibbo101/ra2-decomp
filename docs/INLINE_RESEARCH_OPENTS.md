<!-- Written by the OpenTS team (ZivDero, tomsons26) for the shared inline work across their TS/RA2 trees and this YR tree; added here with their permission. -->

# Inline forms: what we know, where it hurts, what to look for

This brief is for splitting the inline work between your YR tree and our TS/RA2 trees. It covers the goal, the VC6 inline rules we have measured,
how we probe, how we judge a change, the helpers that cause trouble, what we already tried, and the questions we haven't answered.

## Goal

We want the true source forms of the shared inline helpers. That means Westwood's form, or one that is equivalent to it: the same inline decision
at every call site and the same operations in the expanded code. Instruction order may differ. Then every use site can be written plainly, with no
switches, no hand-inlined copies and no pragmas.

In scope:

- everything in `inline.h` (Adjacent_Cell, Distance, Coord_Whole, Facing_Dir and the rest);
- the inline members of Coord, Cell, DirType, Vector3 and TVelocity2D/3D, and the conversions between them (As_Cell, As_Coord, As_Dir8,
  As_Facing, the Point2D/Point3D arithmetic underneath);
- modules with many in-module inlines: map.cpp, mapgen.cpp, cell.cpp, and to a lesser degree tactical, particle, bounce, bullet and unit.

YR, RA2 and TS share most of these headers. A form that is right in one game is very likely right in the others, so results transfer in both
directions. The same problem shows up in a different place in each tree. In ours it's in the header: `inline.h` has per-file selectors that pick
an alternative body. In yours it's at the use sites, as steered matches. Both are signs that the canonical body isn't the real one yet.

## Compiler and flags

VC6: CL 12.00.8168, C1XX 12.00.8472, C2 12.00.8447. Game flags `/Gr /MT /GR /Zi /Ot /Og /Oi /Oy /Ob2 /Gf`. All the measurements below use the
game's full flag set. Run probes with the flags of the module you care about.

## Measured inline rules

All of these come from synthetic probes compiled with the game flags. The listing of the **caller** shows which helper calls survive.

### Size and spelling

| Leaf body | Plain (/Ob2) | Explicit `inline` (/Ob2) |
|---|---:|---:|
| Repeated `x = (x * 33u) ^ p[i]` | 12 expand, 13 stays a call | 75 expand, 76 stays a call |
| Repeated `if (p[i]) tick(x);` | 8 expand, 9 call | all of 1–40 expand |
| Repeated `p[i] && tick(x);` | 12 expand, 13 call | all of 1–40 expand |
| Repeated `x ^= p[i];` as separate statements | 19 expand, 20 call | at least 112 expand |
| The same updates in one comma expression | 19 expand, 20 call | same |
| One XOR expression over all the reads | at least 25 expand | at least 160 expand |

- Under `/Ob1`, every plain leaf we sampled stayed a call. Explicit `inline` leaves still expanded.
- For a plain helper, caller size doesn't move the cutoff: 240 updates in the caller didn't rescue the 13-update leaf. For explicit `inline` it
  does: a caller with 80 updates of its own expanded leaves of 160+ updates.
- **Expression shape matters more than machine-code size.** The `if` and `&&` forms of the 9-update leaf compile to the same out-of-line body,
  byte for byte (133 bytes, 51 instructions). The `&&` form expands and the `if` form doesn't. The same happens at 12 updates (175 bytes,
  66 instructions). Counts of bytes, instructions or statements can't predict the decision.
- The caller's own spelling also matters. With 16 five-update leaves, 24 guarded `if` statements in the caller left room for 15 expansions; the
  same guards written with `&&` left room for 12.

### Budget per caller (explicit inline, arithmetic leaves)

S = the number of candidate call sites, P = arithmetic updates in the caller before them, N = updates per leaf (N ≥ 2):

```text
available = max(1000, 50 + 24*S + 26*P)
cost      = 13*N + 17
expanded  = min(S, floor(available / cost))
```

- It fits 1,296 calibration cases and 300 held-out cases.
- The units are our own normalization, not the compiler's internal ones. The constant 1000 is one value from a range (992–1004).
- It is fitted to this one probe family. Operators such as calls, `->`, `?:` and casts have different weights, and we haven't measured them.
- **Tiny leaves are an exception.** A one-update leaf expanded at all 79 sites, where the formula predicts 64. Ninety one-update calls next to
  sixty 8-update leaves all expanded, and *raised* the number of large leaves that expanded from 12 to 30, whichever came first. We don't know
  the tiny-leaf criterion.

### Order, nesting and depth

- Sites of equal cost use up the budget in source order. Reverse the statements and the other end expands instead. A site that stays a call
  doesn't stop the scan: a costly call that survives can leave room for cheaper ones after it.
- In `f(a(), b())`, the **right** argument expands first. Nested calls `l19(l18(...l0(x)...))` expand from the inside out.
- A chain of light wrappers expanded 8 levels deep; a ninth level stayed a call. Heavier wrappers (12 updates each) stopped at 6.

### Placement

- A forward declaration is enough. A same-unit helper defined *after* its caller still expands, whether it is plain, `inline`, `static` or
  `static inline`. In 72 paired callers, moving the definition below the caller didn't change a single decision. Placement can't force an outline.
- An out-of-line copy of a helper can exist alongside calls of it that expanded.

## How we probe

1. Write a scratch .cpp file. Give each site its own helper, make the inputs observable (a volatile read) and make sure the result is used.
2. Compile it with the module's real flags plus `/c /FA`.
3. Change one thing at a time: an expression's shape, the position of a site, the nesting depth or the size of a body.
4. In the caller's listing, count the surviving calls and tail jumps and check the expanded operations.
5. Before keeping a change, rebuild and compare the **whole** affected objects. Declarations in a header change code in other modules too; we
   have seen this: adding a single inline declaration changed code in functions that never call it.

## How we judge a change

The point is to recover a correct shape of the code. Scheduling doesn't prove a shape right or wrong, because it depends on a lot outside the
site itself. For each function that regresses, decide which of these it is:

- **(a) a wrong inline decision.** At some site it's a call where the original expanded, or the other way round. Or the expanded body is a
  different helper or does different operations (loads, stores, offsets, calls, cleanup, stack adjustment, order of side effects). These count.
- **(b) scheduling only.** The calls, operations and offsets are the same; only the instruction order, the registers or the stack slots differ.

Keep a change whose losses are all (b) if it's the better source form. An exact match that a variant only reaches through scheduling luck is no
evidence for that variant.

## Where the problems are

### Our side: per-file variants in `inline.h`

There are six per-file selectors: 15 calls in 8 .cpp files, inside 12 functions. Each one picks an alternative body for a few callers that
lost matches with the canonical one.

| Variant | Calls | What differs from the canonical form | Callers to check first |
|---|---:|---|---|
| Adjacent_Cell, table first | 4 | `AdjacentCell[dir & 7] + cell` instead of `cell + AdjacentCell[dir & 7]` | BuildingClass::Connect_Laser_Fence, MapRegionClass::Reassign_Border_Cells, TechnoClass::Take_Damage, UnitClass::Desired_Load_Dir |
| Adjacent_Cell, converted | 1 | `Cell(cell + AdjacentCell[...])`: an extra explicit conversion | MapGeneratorClass::Build_Region_Border_Cell_List |
| Adjacent_Cell, signed facing | 3 | the facing goes through Facing_Add(dir, FACING_0) instead of `& 7` | FlyLocomotionClass::Process_Landing |
| Distance, converted | 3 | `Coord(c1 - c2).Length()` instead of `(c1 - c2).Length()` | BuildingClass::Captured, Do_MISSION_DECONSTRUCTION, MechLocomotionClass::Movement_AI |
| Coord_Whole, centered | 3 | adds half a cell after the integer divide and multiply | Do_MISSION_DECONSTRUCTION, LevitateLocomotionClass::Move_AI, Process_Recentering |
| Facing_Dir, rounded | 1 | a rounding conversion instead of the plain shift | AircraftClass::Exit_Object |

Other Adjacent_Cell forms that aren't behind a selector:

- **By value** (15 sites): takes a copy of the cell, puts the table on the left, converts explicitly twice and returns a const value. Used by the
  A* Cut_Corners, Optimize_Moves and Plot_Straight_Line; by map bridge repair (Repair_High_Bridge_Span, Repair_Train_Bridge_Span); by
  Register_Zone_Connection_Entries; by mech Movement_AI and by techno Take_Damage.
- **Unsigned facing** (1 site): AStarClass::Apply_Path_Collision_Avoidance passes `As_Dir8()`, which is already 0–7.
- **CellClass::Adjacent_Cell, mutable**: a map lookup that returns the current cell for an invalid facing.

Native out-of-line copies whose signatures we keep: `Adjacent_Cell(Cell const &, FacingType)`, `Follow_Path` and `TVelocity3D<double>::Get_Pitch`.
Changing Adjacent_Cell to take the cell by value would also change its decorated name.

### Members and conversions

- **DirType**: Coord-to-direction code goes through an outlined compare. In the original, a call to `TPoint2D<int>::operator==` comes before the
  atan2. Fly has its own local free wrapper for the same thing. Callers: Anim Flaming_Guy_AI, hover Motion_AI, infantry Tunnel_AI and
  Start_Driver, unit Tunnel_AI, fly Nearing_Target (two calls).
- **TVelocity**: Set_Yaw and Get_Pitch are outlined at some sites and inlined at others. Yaw needs X and Y for both the zero test and the speed.
  Pitch is `atan2(Z, Horizontal_Speed())` converted to DirType. AircraftClass::Fire_At has two yaw sites and one pitch site.
- **TVelocity3D constructor**: initializing the Cartesian base directly kept every exact function, but lowered three scores and moved their stack
  frames *further* from the original. Original / before / after: Fire_At 0x5c / 0x64 / 0x54, BulletClass::AI 0x188 / 0x138 / 0x128,
  Projectile_Motion 0x84 / 0x7c / 0x74. The frame size is a hint about how many temporaries the real constructor and its conversions create.
- **As_Dir8 / As_Facing**: As_Dir8 rounds the raw word and wraps. As_Facing starts from the signed 16-bit value. We don't know yet which one is
  the primitive and which is derived.
- **Cell/Coord**: `Cell::As_Coord(z)` and `Coord(Cell, z)` both compute the centered X/Y, and `Cell(Coord)` delegates to `Coord::As_Cell()`.
  We don't know which way the real delegation goes, or how wide the intermediate values are.
- Smaller forms: an index search and lookup that we force inline (`Search_For_Node`, `operator[]`); an explicit copy of a DynamicVector; implicit
  assignment of Matrix3D and Vector4; object center-to-center distance; Follow_Path2 (Follow_Path with an outlined Next_Cell);
  Coord_Move → Move_Coord; Has_Completed2 (≥ 1) next to the progress timer's == 1; Bound2 (exclusive) next to Bound (inclusive); and a random
  double with the multiplications grouped the other way.

### Pragmas

There are 208 `#pragma inline_depth` lines in 36 files: map.cpp 32, mapgen.cpp 30, cell.cpp 14, tactical 10, particle 10, bounce 10, bullet 8,
unit 6, and fewer elsewhere. As far as we can tell, most of them work around Map[] / MapClass::operator[], the cell and coord helpers, and the bridge code. They tell us
which call sites go wrong, not what the fix is. If the helper forms were right, most of them should disappear.

### Other steering we know of, outside the helper families

- **Pragmas away from coord code.** Some regions surround other code: the Vector3/Point3D ↔ Coord conversions in bounce, particle and bullet
  (`Coord c(pos.X, pos.Y, pos.Z)` followed by Map.Get_Height_GL); MapRegionClass::CellData::Get_Region in mapgen's region loops; vein frames,
  Cell_Find_Object and tunnel checks in cell.cpp; point Length() in dsurface; DynamicVector Delete_Index in building; dialog handlers in
  modemhst; container code in ownrdraw; Load_Vector in saveload; class factory registration in startup.
- **`__forceinline`.** Besides the index search/lookup, it's used on whole functions to make them expand: NewMenuClass::Game_Select_Loop,
  ScoreClass::Wait_For_Print, SerialEdit::Handle_Message, the options dialog body, Load_Vector/Save_Vector in saveload, and a WOL
  game-options handler. Either the original had small inline helpers there that we haven't recovered, or the code really was written in the
  caller.
- **Not surveyed yet:** helper bodies that were inlined by hand at the use site with no switch or pragma. We have no count; they only show up
  as repeated expressions. We also haven't surveyed the RA2/YR-only code; your steered matches are probably the best list of those.

## What we tried and what happened

- **Changing one site to the canonical form.** This usually lost exactly one function in the module, and we reverted it. Losing one function at
  a time suggests that the canonical bodies themselves are off, not the callers.
- **Using the canonical Distance in 11 modules.** This lost 2 of 1,228 exact functions: MapClass::Close_Object (71.4%) and FootClass::Basic_Path
  (96.5%). We haven't classified these yet. The difference may be scheduling only.
- **Giving Coord_Whole a centering parameter that defaults to false.** The centered callers stayed exact, but tactical's Render_Overlays fell from
  100% to 53.6%, even though it never passes the argument. A defaulted parameter changes the inline cost of every call. Our current stopgap is
  an overload taking `bool center`.
- **Kept:** unit Desired_Load_Dir and mech Movement_AI now use the canonical forms. The signed, unsigned and converted variants are now
  file-local static inlines in fly, astar and mapgen. That removes the switch from the header, but it isn't the real answer.

## Open questions

1. **The weights of other operators.** The weights for a call, `->`, `?:` and a cast inside a leaf, and the tiny-leaf criterion. With these, the
   model would cover real helpers, not just probe families.
2. **Adjacent_Cell.** Which operand order and which conversions make the table-first, converted and by-value sites all match with one body? Is
   there a Cell `operator+` with a different return type that would explain them?
3. **Distance.** Is the real body `(a - b).Length()`, a temporary Coord, or something on Point3D? Close_Object and Basic_Path are the test cases.
4. **Coord_Whole.** Is centering a separate function (Coord_Centered?) or another helper composed on top? A real separate function would explain
   why a defaulted parameter breaks tactical.
5. **DirType and Facing.** The real Coord → DirType path, including the `operator==` before atan2, and which of As_Dir8 / As_Facing is primary.
6. **TVelocity.** Inline or out-of-line Set_Yaw and Get_Pitch, and constructors whose temporaries give the original stack frames.
7. **map.cpp and mapgen.cpp.** Forms of MapClass::operator[] and the cell and coord helpers it uses that make the pragmas unnecessary.
8. **Your side.** Which of your steered matches involve these same helpers? A list (function, helper, what you had to change at the use site)
   would show which canonical bodies are wrong across all three games, and help us pick a fix that works in each.
9. **Tooling.** A checker that reports, per call site, "expanded / called / tail-jumped, and which helper" for two builds would replace most of
   the per-function judging. Whoever writes it first should share it.

## Exchanging results

For each helper, send:

- the candidate body;
- the sites you tested;
- the inline decision at each site, before and after;
- each regressed function with its class, (a) or (b) and a short reason.

We'll send ours the same way. Scores alone aren't enough, because a (b) loss can hide a correct form and an exact match can hide a wrong one.
