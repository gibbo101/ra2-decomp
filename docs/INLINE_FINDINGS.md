# Inline forms: findings from the YR tree

Results of testing candidate header forms against every call site in this tree (YR 1.001, C2 8447), in the exchange format of `docs/INLINE_RESEARCH_OPENTS.md`: candidate body, sites tested, the inline decision per site, and each regressed function classed (a) wrong inline decision or different operations, or (b) scheduling only. Nothing here has landed in `src/` yet unless a section says so.

## Distance and direction (2 December 2026)

### Exe facts (matched out-of-line copies)
- 0x0041C380 TPoint3D<int>::Length; 0x0041C230 TPoint3D<int>::TPoint3D(int,int,int) (built by `a - b`); 0x004C1B50 TPoint2D<int>::Length.
- 0x004265B0 DirType::Direction(Coord const&, Coord const&), emitted from anim's module; callers Flaming_Guy_AI 0x00425670, Fly Nearing_Target 0x004CEFB0, InfantryClass::Tunnel_AI 0x0051B350, UnitClass::Tunnel_AI 0x007359F0, UnitClass::Desired_Load_Dir 0x00740B60.
- 0x00517310 TPoint2D<int>::operator==, emitted from hover's module; callers Hover Process 0x00514310, Hover Motion_AI 0x00515ED0, Infantry Start_Driver 0x0051DBD0.
- 0x0050E3A0 Move_Coord (the header body out of line).
- No out-of-line Distance(Coord,Coord) or free Direction(Coord,Coord) in the exe.

### Distance(Coord, Coord)
Candidate bodies over the 18 files that call a two-argument Distance, local copies replaced by `::Distance`:

| Body | Functions lost |
|---|---|
| F1 `(c1 - c2).Length()` (TibSun, current) | 5, all at former local-copy sites |
| F2 `Coord(c1 - c2).Length()` ("converted") | 10 (incl. Close_Object 0x0056C210, Basic_Path 0x004D3920, mech Movement_AI 0x005B01C0, Goodie_Check, Which_Zone, Where_To_Place_Building, SuperClass::Launch, Can_Demolish) |
| F3 named `Coord diff` | 14 (incl. BulletClass::AI, Explosion_Damage, Constrained_Look, Vector_Closest_Object, Close_Object, Basic_Path) |

F1 is the true body: Close_Object and Basic_Path (OpenTS open question 3) match only with it; about 40 sites in 16 files match with F1 as written.

Sites still needing a local form under F1:

| Site | Function | Loss under F1 | Notes |
|---|---|---|---|
| bullet.cpp `Coord_Dist` (`Coord(a-b).Length()`) | BulletClass::AI, 2 sites | none | matches with F1 too |
| same helper, 3rd site | Bullet_Explodes 0x00468D80 | (a): exe calls 0x0041C230, F1 inlines it; flips with 2 more inline sites after, or 32..40 units less pool | `offset != Point3D(0, 0, 0)` (two later inline sites) fixes the decision; left (b): Length's x87 loads Z,Y,X vs Y,Z,X |
| building.cpp written-out `Coord(a-b).Length()` | Is_In_Psychic_Range 0x004528A0, Is_Cell_In_Psychic_Range 0x00452940 | both match with `::Distance`; caller Building_Player_Detector_Covers_Target 0x0043B150 (inlines them 4x) loses (a): 0x0041C230 called in one inlined copy in the exe | `Distance_To` loses the same way |
| foot.cpp `Coord_Distance`, team.cpp `_Coord_Distance` | Can_Demolish 0x004D9E70, Lagging_Units 0x006EBF50 | (b) only: x87 loads Y,Z,X vs Z,Y,X | TibSun's spellings lose the same way |
| beacon.cpp `Coord_Dist3` (by value) | SelectBeacon 0x00430F70, FindBeaconAt 0x00431090 | n/a | module doesn't include inline.h (adding it adds static initialisers the exe lacks); bare `::Distance` binds to point.h's 2D template; all other spellings lose (b): loop counter in a register vs a stack slot, frame 0x14 vs 0x1c |

Pattern: every (a) loss is 0x0041C230 kept out of line in the exe; every (b) loss is the order of Length's three `fild` loads.

### Free Direction(Coord, Coord)
V1 current (`int x1,x2; double angle; return DirType(angle)`): 0 lost. V2 TibSun's: 6 lost (Scatter, LaserDraw Draw_It, Exit_Object, Docking_Coord, Do_MISSION_MISSILE, Rocket Process). V3 infantry's local copy: 17 lost. V1 stays. Infantry `Coord_Direction` (Scatter 0x0051D0D0) loses (b) under V1 at 86.1%.

### ObjectClass::Direction(Coord) const
object.h declares it without a body; walk, building and rocket each define it inline as `::Direction(Center_Coord(), coord)`, and all three need that level (calling `::Direction` directly loses walk Movement_AI 0x0075AEC0, UpdateBunker 0x00458E50, Rocket Process 0x006622C0). Good evidence of a real object.h inline with the free-form body. Moving it into object.h keeps those three exact but flips 9 heap-sensitive non-callers, all (b): Generate_Urban_Buildings 0x005A6510, DefaultHandler 0x00610CA0, TrackBarHandler 0x0061D950, DrawMap 0x00640A40, Print_CRCs 0x0064DEA0, RulesClass::General 0x0066D530, WinMain 0x006BB9A0, OnLadderList 0x007A3100, OnChannelJoin 0x007A5890. Not a plain weight shift (declprobe 0..10 on Print_CRCs finds no count). Better source, (b)-only losses, not landable yet.

### DirType::Direction member
The body as written (dead `if (equal) Facing = 0;` before the atan2) gives four outcomes, all in YR:
1. fully inlined, compare removed: Approach_Target 0x004D5690;
2. inlined, compare inlined but kept: Aircraft Do_MISSION_ATTACK 0x00417FE0 (compare at 0x0041823D);
3. inlined, operator== a call to 0x00517310: hover Process, Motion_AI, Infantry Start_Driver;
4. the member itself called (0x004265B0) from the five callers above.
So the comparison is in the source and its presence follows the per-site inline decision.
Parameter types: `TPoint2D<int> const &` with the qualified `TPoint2D<int>::operator==` spelling: every caller matches. `TPoint2D<int>` with a plain `==`: Motion_AI 0x00515ED0 loses (a) (operator== inlines where the exe calls it: the plain operator is a smaller expression than the qualified call). `Point2D const &`: does not compile (a Coord converts to Point2D and to Cell equally: ambiguous). The qualified spelling fits.
Local one-level wrappers all lose (a) when replaced by TibSun's site spelling: anim `_Direction` (Flaming_Guy_AI: 0x004265B0 no longer emitted), fly `_Direction` (Nearing_Target 51.1%), infantry `_Direction` (Tunnel_AI 62.2%), unit `_Direction` (Tunnel_AI 64.7%; Desired_Load_Dir 67.0%), hover `Facing_To` (Process 70.3%, Motion_AI 60.2%). Infantry Tunnel_AI: no flip with 12 extra sites after or 12x8 units spent before, so nesting depth, not pool. No natural form found; the wrappers stay.

### Move_Coord
Header body pinned by 0x0050E3A0. coord.cpp `_Move_Coord` is a pure forwarder: a direct call in Coord_Scatter 0x0049F420 loses (a) at 69.3% (exe calls 0x0041C230; flips with 4 more sites after, or 32..40 units less pool). anim's `_Move_Coord` (Y before X, members stored one by one): header form gives Flaming_Guy_AI 79.7%.

### Open question 8 (steered matches and local copies in this family)
| Function(s) | Helper | What the use site carries |
|---|---|---|
| Scatter 0x0051D0D0 | Direction | `Coord_Direction` + REMATCH `Cell_Fraction` |
| Bullet_Explodes 0x00468D80 | Distance | `Coord_Dist` (converted form) |
| Building_Player_Detector_Covers_Target 0x0043B150 | Distance | converted form written out in its two inlined callees |
| Can_Demolish, Lagging_Units | Distance | single-use named-local helpers |
| SelectBeacon, FindBeaconAt | Distance | by-value `Coord_Dist3` |
| walk, building, rocket callers | ObjectClass::Direction | defined in each .cpp |
| Flaming_Guy_AI, Nearing_Target, both Tunnel_AI, Desired_Load_Dir, hover Process/Motion_AI | DirType::Direction | one-level wrappers |
| Coord_Scatter, Flaming_Guy_AI | Move_Coord | `_Move_Coord` |
| Tunnel_AI 0x0051B350 | (none) | REMATCH `_Tube_Divisor` next to the Direction wrappers |

### Summary for OpenTS
TibSun's `Distance` body `(a - b).Length()` is right: Close_Object and Basic_Path match only with it, and the converted variant breaks them. Every YR site that still needs a variant is either the TPoint3D<int>(int,int,int) constructor (0x41C230) kept out of line by the budget, or a scheduling-only swap of Length's three x87 loads. DirType::Direction is right as written, including the qualified TPoint2D<int>::operator== (a plain == or Point2D parameters break hover Motion_AI); whether the compare survives follows each site's inline decision, but the sites where the member or its operator== stays a call need one more inline level than TibSun's spelling gives, and the natural source for that level is still open.

## DirType and Facing conversions (2 December 2026)

### Exe facts
- No out-of-line copy of As_Dir8, As_Facing, Round_To_*, Dir_Facing, Facing_Dir, Facing_Add or Facing_Sub (scan of every function under 64 bytes): every site expands them, before and after each candidate below. Evidence comes from the expanded code only.
- As_Dir8 loads the whole dword (`mov eax, dword ptr [eax]`, AircraftClass::Landing_Direction 0x0041B760, AStarClass::Get_Movement_Cost 0x00429830) and never folds. Dir_Facing of a constant folds to a constant index (`Adjacent_Cell(cell, DIR_N)` in TechnoClass::Get_Z_Fudge_Tunnel 0x00704000; Do_MISSION_DECONSTRUCTION 0x00449C30), which only the signed 16-bit read of As_Facing allows.
- FacingType to direction, rounded to 256 (`shl 0xd`, word store, dword reload, `shr 7; inc; shr 1; and 0xff`): Exit_Object 0x00415B10, Random_Animate 0x0051CDB0 (3 sites, then From_Dir256 into Set), Connect_Laser_Fence 0x00452DC0.
- Not rounded (`shl 0xd` only): New_LZ 0x00418E20 (`movsx; and 0xffffe000`), FlyLocomotionClass::Nearing_Target 0x004CEFB0 (stored into `land`), UnitClass::Draw_It 0x0073CEC0 (Move_Coord), InfantryClass::Doing_AI 0x00520AE0 (DoControls facing into Set). Nearing_Target keeps DirType::operator>= 0x004D03D0 a call.

### As_Dir8 / As_Facing
| Body | Functions lost (232 modules including face.h) |
|---|---|
| A0 both as written: As_Dir8 `Round_To_8() % 8` on Raw, As_Facing on `(unsigned)Facing` (TibSun, current) | 0 |
| A1 `As_Facing() { return As_Dir8(); }` | 8: (a) Get_Z_Fudge_Tunnel 0x00704000 18.6%, Do_MISSION_DECONSTRUCTION 0x00449C30 73.0% (constant direction no longer folds: store, reload, round); (b) LaserDrawClass::Draw_It 0x00550260 (load order); the heap-sensitive set Init_Secondary_Mixfiles, DefaultHandler, DrawMap, Print_CRCs, RulesClass::General |
| A2 `As_Dir8() { return As_Facing(); }` | 30, (a) in each one sampled: word load where the exe loads the dword (Landing_Direction 0x0041B760, Get_Movement_Cost 0x00429830; also astar, drive, ship, techno, unit, parasite, kamikaze) |

Neither is derived from the other: As_Dir8 (and Round_To_8, As_Axis) reads Raw, As_Facing reads the signed Facing, and Dir_Facing goes through As_Facing. Both bodies stay as written.

### Facing_Dir
| Body | Site spellings | Functions lost (50 modules including inline.h) |
|---|---|---|
| C0 `(Dir256)((int)facing << 5)` (TibSun, current) | rounded sites `DirType(facing).As_Dir256()` | 0 |
| C2 rounded: `return DirType(facing).As_Dir256();` | TibSun's exactly (`Unlimbo(PositionCoord, Facing_Dir(...))`, `PrimaryFacing.Set(Facing_Dir(...))`) | 2, both (a): New_LZ 0x00418E20 74.2%, Nearing_Target 0x004CEFB0 87.2% (rounding emitted where the exe has none) |
| C1 `DirType Facing_Dir(FacingType)` returning `DirType(facing)` | `Facing_Dir(x).As_Dir256()` at rounded sites | 2: Nearing_Target 68.3% (a) (operator>= 0x004D03D0 inlined; same with `DirType(Facing_Dir(x))`), Random_Animate 0x0051CDB0 95.3% (b) |

C0 is the true body. The rounded sites are not a Facing_Dir variant: they are the `DirType(facing).As_Dir256()` idiom that TibSun's Connect_Laser_Fence already uses, needed wherever a FacingType goes to a Dir256 parameter (Unlimbo). Exit_Object and the three Random_Animate sites match written that way, without Facing_Dir. For OpenTS: TS's Exit_Object should match with `DirType(_toface[face]).As_Dir256()` and no selector.

### Facing_Add and the signed-facing Adjacent_Cell
Facing_Add `(FacingType)((first + second) & 7)` with int parameters (TibSun facing.h, unchanged here). The YR tree has no signed-facing Adjacent_Cell: FlyLocomotionClass::Process_Landing 0x004CE840 matches with `::Adjacent_Cell(cell, FacingType(fa))` and the header's `& 7` body, so one canonical form covers it. Three written-out `(FacingType)((a + b) & 7)` (UnitClass::Do_MISSION_UNLOAD 0x0073D630, BuildingClass::Do_MISSION_UNLOAD 0x0044D880, BulletClass::Detonate 0x004690B0) match as Facing_Add.

### Sites
| Site | Function | Before | After | Notes |
|---|---|---|---|---|
| aircraft.cpp | Exit_Object 0x00415B10 | `DirType(Facing_Dir(f)).As_Dir256()` | `DirType(f).As_Dir256()` | match; conversion expanded both ways |
| infantry.cpp x3 | Random_Animate 0x0051CDB0 | `DirType(DirType(Facing_Dir(f)).As_Dir256())` | `DirType(DirType(f).As_Dir256())` | match |
| infantry.cpp | Doing_AI 0x00520AE0 | `Facing != -1`, `(DirType)(Facing << 13)` | TibSun's `Facing != FACING_NONE`, `Set(Facing)` | match |
| unit.cpp, building.cpp, bullet.cpp | 0x0073D630, 0x0044D880, 0x004690B0 | `(FacingType)((a + b) & 7)` | `Facing_Add(a, b)` | match |
| fly.cpp | Nearing_Target 0x004CEFB0 | `DirType(Facing_Dir(FacingType(x)))` | unchanged | TibSun's `DirType(FacingType(x))` loses (a) at 68.3%: operator>= 0x004D03D0 inlines where the exe calls it, so the exe spent one more expansion here; same nesting problem as fly's `_Direction` wrappers |
| aircraft.cpp | New_LZ 0x00418E20 | TibSun's `DirType(Facing_Dir(...)).As_Int() & -(DIR_STEP_8 << 8)` | unchanged | matches under C0 only |

### Kept
Headers unchanged (A0, C0 and TibSun's Facing_Add are the true forms). Source: the eight site changes above (aircraft, infantry x4, unit, building, bullet); fly keeps its Facing_Dir level. Gate: full `tools/checkall.py` exits 0, 19,347 of 19,347 MATCH and 6 RECONSTRUCTED.
