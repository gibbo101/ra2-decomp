# Inline forms: findings from the YR tree

Results of testing candidate header forms against YR call sites (YR 1.001, C2 8447), in the exchange format of `docs/INLINE_RESEARCH_OPENTS.md`: candidate body, sites tested, the inline decision per site, and each regressed function classed (a) wrong inline decision or different operations, or (b) scheduling only. Each section describes the source at the time of the experiment. Different source forms can produce identical bytes, so a match alone cannot identify the original spelling.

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

Only F1 matched both Close_Object and Basic_Path among the three candidates (OpenTS open question 3). About 40 sites in 16 files match with F1 as written.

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
V1 current (`int x1,x2; double angle; return DirType(angle)`): 0 lost. V2 TibSun's: 6 lost (Scatter, LaserDraw Draw_It, Exit_Object, Docking_Coord, Do_MISSION_MISSILE, Rocket Process). V3 infantry's local copy: 17 lost. V1 stays. Scatter (0x0051D0D0) scores 86.1%, (b), with the free V1 function and `Dir_Facing`. The member form `DirType().Direction(threat, PositionCoord).As_Dir8()` matches 1,568/1,568.

### ObjectClass::Direction(Coord) const
object.h declares it without a body; walk, building and rocket each define it inline as `::Direction(Center_Coord(), coord)`, and all three need that level (calling `::Direction` directly loses walk Movement_AI 0x0075AEC0, UpdateBunker 0x00458E50, Rocket Process 0x006622C0). Good evidence of a real object.h inline with the free-form body. Moving it into object.h keeps those three exact but flips 9 heap-sensitive non-callers, all (b): Generate_Urban_Buildings 0x005A6510, DefaultHandler 0x00610CA0, TrackBarHandler 0x0061D950, DrawMap 0x00640A40, Print_CRCs 0x0064DEA0, RulesClass::General 0x0066D530, WinMain 0x006BB9A0, OnLadderList 0x007A3100, OnChannelJoin 0x007A5890. Not a plain weight shift (declprobe 0..10 on Print_CRCs finds no count). Better source, (b)-only losses, not landable yet.

### DirType::Direction member
The body as written (dead `if (equal) Facing = 0;` before the atan2) gives four outcomes, all in YR:
1. fully inlined, compare removed: Approach_Target 0x004D5690;
2. inlined, compare inlined but kept: Aircraft Do_MISSION_ATTACK 0x00417FE0 (compare at 0x0041823D);
3. inlined, operator== a call to 0x00517310: hover Process, Motion_AI, Infantry Start_Driver;
4. the member itself called (0x004265B0) from the five callers above.
The comparison in this candidate accounts for all four outcomes. Whether it survives depends on which calls expand.
Parameter types: `TPoint2D<int> const &` with the qualified `TPoint2D<int>::operator==` spelling: every caller matches. `TPoint2D<int>` with a plain `==`: Motion_AI 0x00515ED0 loses (a) (operator== inlines where the exe calls it: the plain operator is a smaller expression than the qualified call). `Point2D const &`: does not compile (a Coord converts to Point2D and to Cell equally: ambiguous). The qualified spelling fits.
Local one-level wrappers all lose (a) when replaced by TibSun's site spelling: anim `_Direction` (Flaming_Guy_AI: 0x004265B0 no longer emitted), fly `_Direction` (Nearing_Target 51.1%), infantry `_Direction` (Tunnel_AI 62.2%), unit `_Direction` (Tunnel_AI 64.7%; Desired_Load_Dir 67.0%), hover `Facing_To` (Process 70.3%, Motion_AI 60.2%). Infantry Tunnel_AI: no flip with 12 extra sites after or 12x8 units spent before, so nesting depth, not pool. No natural form found; the wrappers stay.

### Move_Coord
Header body pinned by 0x0050E3A0. coord.cpp `_Move_Coord` is a pure forwarder: a direct call in Coord_Scatter 0x0049F420 loses (a) at 69.3% (exe calls 0x0041C230; flips with 4 more sites after, or 32..40 units less pool). anim's `_Move_Coord` (Y before X, members stored one by one): header form gives Flaming_Guy_AI 79.7%.

### Open question 8 (steered matches and local copies in this family)
| Function(s) | Helper | What the use site carries |
|---|---|---|
| Scatter 0x0051D0D0 | Direction | `DirType::Direction` + REMATCH `Cell_Fraction` |
| Bullet_Explodes 0x00468D80 | Distance | `Coord_Dist` (converted form) |
| Building_Player_Detector_Covers_Target 0x0043B150 | Distance | converted form written out in its two inlined callees |
| Can_Demolish, Lagging_Units | Distance | single-use named-local helpers |
| SelectBeacon, FindBeaconAt | Distance | by-value `Coord_Dist3` |
| walk, building, rocket callers | ObjectClass::Direction | defined in each .cpp |
| Flaming_Guy_AI, Nearing_Target, both Tunnel_AI, Desired_Load_Dir, hover Process/Motion_AI | DirType::Direction | one-level wrappers |
| Coord_Scatter, Flaming_Guy_AI | Move_Coord | `_Move_Coord` |
| Tunnel_AI 0x0051B350 | (none) | REMATCH `_Tube_Divisor` next to the Direction wrappers |

### Summary for OpenTS
Among the tested `Distance` bodies, only TibSun's `(a - b).Length()` matches both Close_Object and Basic_Path. Every YR site that still needs a variant is either the TPoint3D<int>(int,int,int) constructor (0x41C230) kept out of line by the budget, or a scheduling-only swap of Length's three x87 loads. The tested `DirType::Direction` body uses the qualified `TPoint2D<int>::operator==`. A plain `==` or Point2D parameters break hover Motion_AI. Sites where the member or its `operator==` stays a call needed one more inline level than TibSun's spelling gave. The source of that level was still open in this pass.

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

Only C0 preserved all matches across the 50 modules. Exit_Object and the three Random_Animate sites match with `DirType(facing).As_Dir256()` in place of Facing_Dir for the rounded conversion. TibSun's Connect_Laser_Fence uses the same idiom. For TS's Exit_Object, try `DirType(_toface[face]).As_Dir256()` without a selector.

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

## Vector3 and Coord conversions (3 December 2026)

### Exe facts
- Neither our headers nor TibSun's (vector3.h, point.h, coord.h) have a conversion between Vector3 / TPoint3D<float> and Coord / Point3D: every conversion is written out per component at the site. The exe has none out of line either (no `Coord(Vector3)`, `Vector3(Coord)` or conversion operator among the named or matched functions).
- Out-of-line copies the conversions reach: 0x00437090 Coord::Coord(int,int,int) (13 callers), 0x0041C230 TPoint3D<int>::TPoint3D(int,int,int) (72), 0x0043A0B0 Vector3::Vector3(float,float,float) (7: BounceClass::AI, BulletClass::AI, Gas_Behavior_AI, Spark_Behavior_AI, Quaternion::Trackball, Draw_Shroud, Draw_Tile_Shadows), 0x0075F540 Lerp(Coord,Coord,float).
- The ballistic step (`Coord a(pos.X, pos.Y, pos.Z); pos += vel; Coord b(...)`, then Map.Get_Height_GL: OpenTS's pragma region in bounce, particle and bullet):
  - BounceClass::AI 0x00439B00, Gas_Behavior_AI 0x0062BD50, Spark_Behavior_AI 0x0062C6E0: both conversions are `_ftol` x3 then `call 0x00437090` (Coord's constructor a call), and the slope vector `Vector3 v(velocity.X, -velocity.Y, velocity.Z)` calls 0x0043A0B0.
  - BulletClass::AI 0x004666E0 (bullet.cpp's local Ballistic_Move, TVelocity3D<double>): `old_coord` expands Coord's constructor and calls 0x0041C230 (0x00467457); `new_coord` calls 0x00437090 (0x0046748F).
  - The same functions' own conversions outside the step go one level deeper: BounceClass::AI's `impact_coord` / `previous_impact_coord` and Spark's `Set_Coord(Coord(position.X, position.Y, position.Z))` expand Coord's constructor and call 0x0041C230.
  - Short callers expand everything: Get_Bounce_Coord 0x004399A0, Get_Remaining_Motion 0x00439A10 (`Coord coord(MyCoord.X, ...)` then Get_Height_GL, and `Point3D(Velocity.X, ...).Length()`), Railgun_Behavior_AI 0x0062C3A0 call only `_ftol`.
- This tree has no pragma on any of these. BounceClass::AI, Gas and Spark expand ballistic.h's shared inline `Ballistic_Move` (one more nesting level than TibSun's written-out step), and Bullet AI expands bullet.cpp's local one.

### The ballistic step's conversions (ballistic.h)
Current: `Coord previous_coord(position[0], position[1], position[2])` and the same for `current_coord` (Vector3::operator[] spelling; the RA2 1.001 twin in reference/ra2-1001-decomp has the same header).

| Candidate | Functions lost (bounce, particle, the two modules including ballistic.h) | Class |
|---|---|---|
| C1 both conversions as TibSun's `Coord c(position.X, position.Y, position.Z)` | 1: BounceClass::AI (WRONG TARGETS) | (a): at `previous_coord` Coord's constructor expands and 0x0041C230 is called where the exe calls 0x00437090. inlinebudget: flips back with 1 more inline site after the Ballistic_Move call, or 0..8 units less pool |
| C1a `previous_coord` only | BounceClass::AI | (a), same site |
| C1b `current_coord` only | BounceClass::AI | (a), and still at `previous_coord`: the cheaper later site leaves it room |
| C1c every `position[i]` in the helper as `.X/.Y/.Z` | 2: BounceClass::AI 93.7%, Spark_Behavior_AI (WRONG TARGETS) | (a) the same flip in both; Bounce also moves three stack slots |
| C1e `(int)position.X` etc. | BounceClass::AI | (a) as C1: the casts weigh nothing |
| C1g `(int)position[0]` etc. | 0 | the casts weigh nothing |

Gas and Spark match with C1; only BounceClass::AI needs the `[]` spelling, by one site of pool. The exe's Coord constructor is a Coord (0x00437090), not a Point3D, so TibSun bounce's `Point3D previous_coord` with `(Coord const &)` casts is ruled out by the call target.

### Other sites departing from TibSun
| Candidate (TibSun's spelling) | Function | Result | Class |
|---|---|---|---|
| V1 vanim `Coord(MyCoord.X, MyCoord.Y, MyCoord.Z)` without `(int)` | VoxelAnimClass::AI 0x00749F30 | match | kept |
| V2 vanim trailer `Coord(MyCoord.X, MyCoord.Y, (MyCoord.Z * ... + 0.5))` without `(int)` | VoxelAnimClass::AI 0x00749F30 | match | kept |
| K1 combat `tcoord += Coord(dir.X, dir.Y, dir.Z)` without `(int)` | Explosion_Damage 0x00489280 | match | kept |
| K2 bullet DirectRocker, the same | BulletClass::Detonate 0x004690B0 | match | kept |
| U1 vanim `int x = ...; Coord ucoord(x, y, z); Unlimbo(ucoord);` | VoxelAnimClass::VoxelAnimClass 0x007493B0 99.5% | lost | (b): one `add` with its registers swapped |
| S1 particle `Point3D new_position(position.X, ...); Set_Coord((Coord const &)new_position);` | Spark_Behavior_AI 0x0062C6E0 80.7% | lost | (a): 0x0041C230 expands where the exe calls it; frame 0x124 vs 0x130. The exe's two-level shape is a Coord temporary, so YR writes `Set_Coord(Coord(position.X, ...))` |
| P1 partsys `Coord ic((int)scaled.X, ...); Coord particle_pos = ic + Lerp(...)` | Railgun_AI 0x0062F230 73.4% | lost | (a): the later `Normalize(particle->MovementDirection)` calls 0x0043A0B0 where the exe expands it |
| SP1 partsys `MovementDirection = spark + MovementDirection` | Spark_AI 0x0062E840 83.8% | lost | (a): Normalize's Vector3 constructor called, as P1 |
| SP2 partsys `Vector3 & spawndir = (Vector3 &)Class->SpawnDirection; ... = spawndir + ...` | Spark_AI 82.7% | lost | (a), as SP1 |
| B1 blight Draw_It reuses `vec` for the second arc | BuildingLightClass::Draw_It 0x00435BE0 94.3% | lost | (b): stack slots only |
| B2 blight AI `Vector3 vec = mtx * v` in sweep and circle | BuildingLightClass::AI 0x004361D0 78.6% | lost | (b): stack slots only; frame 0xc0 vs 0xc8 (the exe keeps one vector, as ours) |
| I1 ionblast `Vector3 to_blast((float)(...), ...)` for the member-wise stores | IonBlastClass::AI 0x0053CBE0 98.6% | lost | (b): x87 register order (`fld st(n)` / `fmul st(n)`) |
| W1, W2 wave `start_coord = Lerp(target_coord, start_coord, f)` for the local `Lerp_From` | Draw_NonMagnetic 0x00761640 97.9%, Draw_Magnetic 0x00762070 96.6% | lost | (b): stack slots only, Lerp expanded both ways |
| Q1 queue line walk as display.cpp's `Vector3` with `Length()` and a divide, for `TPoint3D<float>` and Normalize | Spread_Units_Around_Cell 0x0064CDA0 75.5%; Print_CRCs (heap) | lost | (a): ours copies a 12-byte value through a pointer the exe does not |

Pattern: every (a) is an inline-level shift. TibSun's spelling adds or removes one level (an `operator+`, a named Point3D, a cheaper `.X` argument), and the next constructor in the caller (Coord 0x00437090, TPoint3D 0x0041C230, Vector3 0x0043A0B0) flips between call and expansion. The written-out conversions themselves are TibSun's form everywhere.

### Sites already in TibSun's form (no pragma)
Bounce Get_Bounce_Coord, Get_Remaining_Motion and AI's impact coords; anim's ExpireAnim `Coord(bouncecoord.X, ...)`; particle Railgun_Behavior_AI's `Coord pos(PrecisePosition.X, ...)`, Gas/Spark `Vector3 position(coord.X, ...)`, FireMoveDelta; bullet's helper (`old_coord`/`new_coord`, member-wise `(int)` result as TibSun); missile's `Point3D(frame_velocity.X, ...)`; techno Fire_Coord's `Coord(firevec.X, -firevec.Y, firevec.Z)`, Rock's member-wise vec1 and the railgun line's Vector3s; building's barrel; bounce Init's member-wise MyCoord; Lerp's body. Their inline decisions are in the exe facts above.

### For OpenTS
Gas and Spark match with `Coord c(v.X, v.Y, v.Z)`. BounceClass::AI needs the indexed `position[i]` form in these tests. The caller's budget affects whether Coord's constructor and its base expand. In YR the step that OpenTS wraps in pragmas leaves Coord::Coord(int,int,int) a call in all four functions, and this tree gets that with no pragma from a shared inline step (ballistic.h, one more nesting level) plus a one-site margin in BounceClass::AI. If TS's exe also calls an out-of-line Coord(int,int,int) at those sites, a shared step inline is the likely source form behind the pragma regions.

### Kept
Headers unchanged. Source: V1, V2 (vanim.cpp), K1 (combat.cpp), K2 (bullet.cpp): TibSun's implicit conversions in place of `(int)` casts. Gate: `nice -n 19 uv run tools/checkall.py` exited 0: "19347 of 19347 functions match (3813223 of 3813223 bytes), 6 reconstructed", 10 class warnings, no lost MATCH.

## map.cpp and mapgen.cpp (3 December 2026)

### Exe facts
- MapClass::operator[](Cell) 0x005657A0 (535 callers), operator[](Coord) 0x00565730 (213), Is_Valid 0x005657E0, In_Radar(Cell) 0x00568300 (43), In_Radar(Coord) 0x00568350, Get_Cell_Zone_Index 0x0056D3F0 (clamps, then calls Get_Cell_Subzone_Index 0x0056D430), Zone_Reset 0x0056C510. mapgen: My_In_Radar 0x005AC230, CellData::Get_Region 0x0058D0A0, Destroy_Cell_Regions 0x0058CE90, Sample_Truncated_Normal 0x00598180 (no caller: every site expands it).
- None of these is inline in a header, here or in TibSun: all are out-of-line members defined in map.cpp or mapgen.cpp, so /Ob2 auto-inlines them in their own module only. Every other module calls them.
- Decisions in map.cpp (exe, all matched in this tree with no pragma):

| Helper | Expanded | Called | Where the calls are |
|---|---:|---:|---|
| operator[](Cell) | 424 | 74 | bridge code only: 2 of 8 in each Internal_Destroy_{Train,High}_Bridge_{EW,NS}_*; 1 in Repair_All_High_Bridges, Repair_Train_Bridge, Repair_Bridge, DestroyConcreteBridgeAt, DestroyWoodBridgeAt, Spring_Bridge_Destruction_Triggers, the Damage/Repair_Low_Bridge pieces; 4 of 5 in Destroy_Low_Bridge_Span/2_Span, Damage_Low_Bridge, Damage_Low_Bridge2, Repair_Low_Bridge_Span/2; 2 of 5 in Destroy_Low_Bridge_EW/540/870/BA0; 10 of 22 in Can_Repair_Bridge; 2 of 2 in Find_Water_Cells_Around |
| operator[](Coord) | 3 | 3 | Find_Nearby_Shroud (3 of 4) |
| In_Radar(Cell) | 26 | 8 | Get_High_Ground_Mask (7 of 9), Mark_Fill_Area (1 of 3) |
| Is_Valid | 7 | 0 | |
| Get_Cell_Zone_Index | 25 | 14 | Collapse_Cliff 2, Update_Cell_Subzones 2, Unregister_Subzone_Connection 4 (the first four; the last two expand), Register_Subzone_Connection 6 |
| Get_Cell_Subzone_Index | 12 | 14 | inside expanded Get_Cell_Zone_Index, and all 6 in Register_Zone_Connection_Entries |
| Is_Low_Bridge, Is_Low_Bridge2 | 31 each | 2 each | Repair_Low_Bridge_EW/NS, Repair_Low_Bridge2_EW/NS |
| Set_Bridge_Middle_State, Set_Bridge_End_State, Unregister_Subzone_Connections | 0 | 58, 32, 6 | always calls |

- `mapgen.cpp` has 74 expansions and 37 calls to `My_In_Radar`. The eight ramp builders account for 36 calls. The other is at `0x00594BE9` in `Generate_Starting_Points`. `Get_Region` has 44 expansions and 2 calls (Split_Region), `Destroy_Cell_Regions` has 6 and 1 (Generate_Starting_Points), and `Sample_Truncated_Normal` and its local copy have 18 and 0.

### MapClass::operator[](Cell)
TibSun's body (`cellnum = cell.X + cell.Y * MAP_CELL_H`; `cellnum >= 0 && cellnum < MAP_CELL_TOTAL && Array[cellnum] != NULL`; else the invalid cell) is the true form. Variants that compile to the same out-of-line bytes, judged on all 498 sites in map.cpp:

| Body | Functions lost (map.cpp) | Class |
|---|---|---|
| O0 TibSun (current) | 0 | |
| O5 `cell.Y * MAP_CELL_H + cell.X` | 0 | no evidence either way |
| O1 `&& Array[cellnum])` without `!= NULL` | 7 | (a): lighter; operator[] (Can_Repair_Bridge) and TPoint2D<short>::operator+ expand where the exe calls them |
| O3 inverted test, invalid cell returned first | 4 | (a): heavier; Cell::Cell called where the exe expands it (Get_High_Ground_Mask, Damage_Low_Bridge_EW/NS, Damage_Low_Bridge2_EW) |
| O6 `else` branch / O7 nested `if`s | 12 each | (a), as O3 |
| O2 `CellClass * ptr = Array[cellnum]` | 25 | (a) and (b) |
The Coord overload, In_Radar and Is_Valid are TibSun's as written and every site matches; no variant was needed.

### Local helpers and written-out bodies
Each tested by writing TibSun's spelling (or, for YR-only code, the helper's body) at every site and removing the helper.

| Helper (sites) | Candidate | Lost | Class |
|---|---|---|---|
| map `Destroy_Bridge_At` (4, the third Destroy_Bridge of the `else` branch in the four Internal_Destroy_*_NS_*) | D1 TibSun `Map[adjacent + Cell(1, 0)].Destroy_Bridge()` | 4: all four NS functions 86.0% | (a): operator[] at the (1,-1) site and one Set_Bridge_Middle_State expand where the exe calls them. Also lost with `(*this)[...]`, `Cell(1, 0) + adjacent`, `Cell(adjacent.X + 1, adjacent.Y)`, `Adjacent_Cell(adjacent, FACING_E)`. Under the heavier O3/O6 bodies D1 matches but the four functions in the O3 row lose, so no one operator[] body fits both |
| map `Is_Severely_Damaged_Bridge_Middle` (2) and `Is_Valid(cell)` in Repair_All_High_Bridges | R1 TibSun (`Array[(short)x + (short)y * MAP_CELL_W] == NULL`, `BridgeMiddle1 + 3 || ... + 4` written out) | Repair_All_High_Bridges | (a): TPoint2D<short>::operator+ expanded where the exe calls it (also each half alone) |
| map `Zone_Of` (4) | `&CellZones[Get_Cell_Zone_Index(cell)]` | Update_Cell_Subzones | (a): Get_Cell_Zone_Index expanded where the exe calls it |
| map `Subzone_Of` (21), `Cell_Subzone` (2) | `CellSubzones[Get_Cell_Zone_Index(c)].SubzoneID[...]` | Collapse_Cliff, Build_Reachable_Subzones, Update_Cell_Subzones, Unregister_Subzone_Connection, Register_Subzone_Connection | (a): Get_Cell_Zone_Index / Get_Cell_Subzone_Index expanded where the exe calls them; the wrapper is one nesting level |
| map `Set_Zone_Record` (3) | TibSun's member-wise record (either spelling) | Register_Zone_Connection_Entries | (a): Get_Cell_Subzone_Index x4 and HashTableClass::Add_Object expand |
| map Register_Zone_Connection_Entries, other TibSun spellings | `Follow_Path(enter1, tube1->Count, ...)` without the count locals | same | (a): operand loads differ |
| same | `bridge_set` ternary | same | (b) |
| map `Update_Bridge_Zones` (8, Damage_High_Bridge) | TibSun's `if (Unregister_Subzone_Connections(c)) {...}` at all 8 | Damage_High_Bridge | (a): VectorClass<Cell>::Clear expands where the exe calls it |
| same | at the two `zone_cell` sites only | 0 | kept |
| same | TibSun's switch (`break` per case, one tail after it) | Damage_High_Bridge | (a): Set_Bridge_Middle_State and Internal_Destroy_High_Bridge_EW_TopLeft expand |
| map `Init_Fill_Cells` (2) | TibSun `Clear(); Set_Growth_Step(n);` | Mark_Fill_Area | (a): Cell::Cell called where the exe expands it, Add expanded where called |
| map `Update_Pathfinding_1()` (14; an undefined second name for Zone_Reset) | `Zone_Reset()` | 0 | kept (scenario.cpp's call too) |
| map `Reveal_Radius` (1, RevealArea3, YR-only) | body written in the function | 0 | kept |
| map `Cell_In_Range` macro (3, RemoveContentAt, YR-only) | AddContentAt's `cellnum` test with Is_Valid | 0 | kept |
| map.h `Spring_Low_Bridge_*_Call` (4 unused inline members) | removed | Split_Region | (b): declaration weight |
| map.h `Update_Pathfinding_1` declaration | removed | Init_Secondary_Mixfiles, DrawMap, Print_CRCs, RulesClass::General | (b): the heap-sensitive set |
| mapgen `Sample_Truncated_Normal_Inline` (17, explicit `inline`, single `do {} while (v < lo || v > hi)`) | calls of TibSun's Sample_Truncated_Normal (nested do/while) | 6: Seed_Lake, Seed_River, Create_Tiberium, Generate_Vegetation (a); Seed_Hill_Heights, Generate_Arctic_Vegetation (b) | (a): the loop shape |
| same | Sample_Truncated_Normal itself given the single loop, no `inline` | 0; 0x00598180 still matches | kept |
| mapgen `In_Zone_Map_Bounds` (2, My_In_Radar re-reading cell.X) | My_In_Radar | Create_Region_From_Cell, Create_Zone_Region | (b) |
| mapgen `Offset_Cell` (2) | TibSun's `seed` local and `Cell(seed.X - 1, seed.Y)`, or written out | Create_Region_From_Cell | (a): Clear and TPoint2D<short>::operator!= expand |
| mapgen Get_Cell_Data `(int)MapCellStride` | TibSun's unsigned multiply | Split_Region, Create_Urban_Area | (b) |
| mapgen Get_Region written out | TibSun's `Get_Cell_Data(cell).RegionID` | Split_Region, Grow_Water_Region | (a): Get_Region expands at the two sites the exe calls it |
| mapgen `Reset_Cell_Data` + `Delete_Regions` (destructor) | TibSun's `Destroy_Cell_Regions()` | ~MapGeneratorClass | (a) |
| mapgen `Fixup_Vegetation_LAT`, `Delete_Forest_Search`, `Road_Tile_Set`, `Initialize_Map_Progress`/`Show_Progress_Control` | written out | 1 each | (a): a later constructor or Clear flips |
| mapgen `Map_Cell_Distance` (3) | written out | 3 | 2 (b), Create_Tiberium (a) |

No `__forceinline`, pragma or index-search helper is in either file; the twin in reference/ra2-1001-decomp carries the same map.cpp helpers copied from this tree, so it is no independent evidence for them.

### For OpenTS
- operator[], In_Radar, Is_Valid and My_In_Radar are right as TibSun writes them, defined out of line in map.cpp/mapgen.cpp. YR's map.cpp has every decision above with no pragma, so the pragma regions in TS's map.cpp are where TS's own spelling differs, not where the helpers are wrong.
- Every (a) above is one nesting level: a wrapper (Destroy_Bridge_At, Subzone_Of, Zone_Of, Update_Bridge_Zones, Offset_Cell) makes the exe's call survive where TibSun's flat spelling lets it expand. The bridge pragma regions (Internal_Destroy_*_NS_*, the subzone registration, Damage_High_Bridge) are the same sites; a source form with one more level there is the likely answer, and it is not found yet.
- Sample_Truncated_Normal: TibSun's nested do/while and a single `while (v < lo || v > hi)` loop compile to the same out-of-line copy, but only the single loop matches the 18 expanded sites. TS should test the single loop.

### Kept
Source: map.cpp `Update_Pathfinding_1()` to `Zone_Reset()` (and scenario.cpp), the two `zone_cell` Update_Bridge_Zones sites written out, Reveal_Radius written into RevealArea3, Cell_In_Range replaced by AddContentAt's test; mapgen.cpp Sample_Truncated_Normal given the single loop and its `_Inline` copy removed. Headers unchanged. Gate: `nice -n 19 uv run tools/checkall.py` exited 0: "19347 of 19347 functions match (3813223 of 3813223 bytes), 6 reconstructed", 10 class warnings, no lost MATCH.
## The missing inline level: _Direction wrappers and Nearing_Target (3 December 2026)

### Exe facts
- 0x004265B0 DirType::Direction is called from the same sites in all three games: YR (Flaming_Guy_AI, Nearing_Target x2, both Tunnel_AI x2, Desired_Load_Dir), RA2 1.006 0x00423EF0 (the same functions; Nearing_Target once) and TS 2.03 0x004D9EB0 (Desired_Load_Dir twin 0x006568E0, infantry Tunnel_AI twin 0x004D4830 at its first site; its second site expands the member and calls TPoint2D<int>::operator== 0x00417570). The level is older than YR.
- The member expanded at every direct site tested. Desired_Load_Dir with TibSun's `direction.Direction(Center_Coord(), passenger->Center_Coord())` keeps it inline with 40 trivial inline sites after it, and with spend probes until they stop expanding (7 x 32 units). Only a call nested one level down is cut, as the budget model in docs/AGENTS.md predicts (a nested expansion gets a share of the pool divided by the sites left).
- The level returns the DirType by value: after each call the exe copies `*result` into the variable's slot (`mov ecx, [eax]; mov [esp+0x3c], ecx`, 0x0051B3DF).
- TPoint2D<T>::operator== has no body in point.h here; foot, unit, aircraft, hover, house and anim define it, so in every other module the member's compare is a call wherever the member expands. TibSun's point.h, and the RA2 1.001 decomp's, define it in the class.

### Candidates for the level
Sites: anim Flaming_Guy_AI, fly Nearing_Target (2), infantry and unit Tunnel_AI (2 each), Desired_Load_Dir, hover Process and Motion_AI (`Facing_To`, where the exe expands the member and calls its operator==), with the sites that expand it (Start_Driver, Scatter, Approach_Target, Do_MISSION_ATTACK) and ObjectClass::Direction's callers (walk Movement_AI, UpdateBunker, Rocket Process).

| Candidate | Result | Class |
|---|---|---|
| D1 member body `*this = ::Direction(coord1, coord2);` (face.h declares the free Direction ahead of the class) | 8 lost (Flaming_Guy_AI, Nearing_Target, hover x2, Start_Driver, Approach_Target, Desired_Load_Dir, unit Scatter) | (a): the free Direction stays a call, and the member expands where the exe calls it |
| K1 constructor `DirType(Coord const &, Coord const &) { Direction(coord1, coord2); }`, sites `DirType d(Center_Coord(), to)` | every Direction decision right; 6 lost: Flaming_Guy_AI, both Tunnel_AI, Desired_Load_Dir (the result copy is missing), Nearing_Target (operator>= inlined), Motion_AI (a compare kept) | (a) |
| W free `Direction(Coord, Coord)` as `return(DirType().Direction(coord1, coord2));`, every site through it | 24 lost over the 31 modules calling Direction, 22 (a): operator== called where the exe has no compare (walk, building x7, laser x2, mech, GetTargetDirection, techno Fire_At, voxel _Direction256, ...) | (a) |
| C2 ObjectClass::Direction(Coord) const as `return(DirType().Direction(Center_Coord(), coord));` in walk, building, rocket, each with operator== defined | walk Movement_AI and UpdateBunker match, Rocket Process (b) | without operator== in the file all three lose (a): operator== called |
| P = C2 in object.h, operator== in point.h's class (TibSun), every wrapper replaced by `Direction(coord)` / `LinkedTo->Direction(coord)`, Start_Driver `Direction(headto) + ((DIR_S << 8) - 1)` | every site's decision matches the exe; anim, fly, hover x2, unit Tunnel_AI, Start_Driver, walk, building match. Lost: infantry Tunnel_AI 86.3%, Desired_Load_Dir 98.1%, Rocket Process | (b) in kind: all three are the operand order of Adjacent_Cell's add (table first in the exe), a temporary-id tie; Tunnel_AI flips back with exactly 2 dead named locals, Desired_Load_Dir with 5 or more |
| A (part of P) operator== in point.h's class alone | 6 mapgen functions (Connect_Regions_With_Bridge, Generate_Vegetation, Generate_Arctic_Vegetation, Generate_Urban_Areas, Generate_Rural_Areas, Generate_Neutral_Buildings) bind their compare to Cell::operator== instead of 0x0050E470; Start_Driver (a) until it takes the member | WRONG TARGETS |

P is the best-supported form: the RA2 1.001 decomp matched Nearing_Target, hover Process and Start_Driver with the same object.h member, and in YR it gives every call/expand decision. It is not landable yet: it needs operator== in point.h (the mapgen bindings above), object.h's member body (the earlier ObjectClass::Direction move flipped nine heap-sensitive functions, (b)), and the two Adjacent_Cell ties.

### Per-site decisions
| Site | Function | Decision |
|---|---|---|
| anim `_Direction` | Flaming_Guy_AI 0x00425670 | keep; P matches |
| fly `_Direction` x2 | Nearing_Target 0x004CEFB0 | keep; P matches |
| infantry `_Direction` x2 | Tunnel_AI 0x0051B350 | keep; P loses the Adjacent_Cell tie (2 named locals) |
| unit `_Direction` x2 | Tunnel_AI 0x007359F0 | keep; P matches |
| unit `_Direction(DirType &, ...)` | Desired_Load_Dir 0x00740B60 | keep; P loses the Adjacent_Cell tie (5+ named locals) |
| hover `Facing_To` x2 | Process 0x00514310, Motion_AI 0x00515ED0 | keep; P matches |
| infantry `Coord_Direction` | Scatter 0x0051D0D0 | removed: the member followed by `As_Dir8()` matches |

### Nearing_Target's Facing_Dir
The extra site is not a nesting level: inlinebudget on TibSun's `land = DirType(FacingType(x))` flips DirType::operator>= 0x004D03D0 back to a call with 1 more inline site anywhere after it, or 0..8 units less pool. `land = Facing_Dir(FacingType(x))` (TibSun's implicit Dir256 conversion, as in `PrimaryFacing.Set(Facing_Dir(...))`) matches too, but only because Facing_Dir is that site.

The operator's own body can give it instead: a body with statements is cut where the one-expression body never is (the RA2 1.001 decomp found the same for its Nearing_Target). With either body below, TibSun's `land = DirType(FacingType(flyctrl->Landing_Direction()))` matches under the wrappers and under P.

| operator>= body | 0x004D03D0 itself | Full gate |
|---|---|---|
| `{if (abs(As_Int()) >= abs(rvalue.As_Int())) {return(true);} return(false);}` (Is_Complete_Turn's style) | 87.5%: `setge al` where the exe has `xor ecx, ecx; setge cl; mov al, cl` | exit 1: "19341 of 19347 functions match (3759410 of 3813223 bytes), 6 reconstructed"; lost 0x004D03D0 and the heap-sensitive set DefaultHandler 0x00610CA0, Print_CRCs 0x0064DEA0, RulesClass::General 0x0066D530, WinMain 0x006BB9A0, OnChannelJoin 0x007A5890 |
| `bool result = ...; return(result);`, or the inverted `if` | 87.5%, as above | not run |
| `{int a = abs(As_Int()); int b = abs(rvalue.As_Int()); return a >= b;}` | MATCH | not run; check.py on the heap-sensitive set: WinMain matches again, the other four still lose |

So the two-local body is the best-supported form of operator>=: it alone gives the out-of-line copy's exact bytes, and it gives Nearing_Target TibSun's `land` spelling. It is not landable until the heap-sensitive set is rematched by declaration weight (docs/AGENTS.md, "Declarations"). Until then fly keeps `DirType(Facing_Dir(FacingType(x)))`.

### Kept (first pass)
Nothing in `src/` or `include/`: every candidate above loses matched functions, and the tree is restored byte for byte (all eleven touched sources and four headers compared with `cmp`). Gate on the restored tree: `nice -n 19 uv run tools/checkall.py` exited 0: "19347 of 19347 functions match (3813223 of 3813223 bytes), 6 reconstructed", 10 class warnings.

### Landed
P, with three blockers solved:
- Mapgen's six compares: the calls are Cell::operator==, which the linker folded with TPoint2D<short>::operator== into 0x0050E470. They read WRONG TARGETS only because mapgen's `template class TPoint2D<short>;` now emitted the base operator too. The instantiation is dropped: mapgen's own calls still emit operator!= 0x005AC370. Removing Cell's own `==` (TibSun's Cell) binds them too, but loses AI_Super_Weapons, Zone_Reset, Can_Repair_Bridge, two slave-manager functions and Generate_Arctic_Vegetation, and mech.cpp stops compiling.
- Heap-sensitive set: the object.h body weighs +5, not +1 (declprobe fingerprints of queue and rules match the old tree's at +5). Three unused declarations went, 5 in all: object.h `Not_Underground`, globals.h `PathCount` and `Memory_Error_Handler`. Removing map.h's `Update_Pathfinding_1` instead fixed the files that include map.h early, but not wonline (OnChannelJoin), which includes it after the point that counts.
- Ties (first form; the second pass below replaces Tunnel_AI's): infantry Tunnel_AI takes `DirType(Direction(LastTubeCoord))` at both sites, and Rocket Process `Set_Desired(DirType(LinkedTo->Direction(MovingDestination)))`. That is fly Nearing_Target's spelling, `Set_Desired(DirType(Direction(...)))`. Each explicit copy counts as one class temporary; Tunnel_AI needs exactly +2 and Rocket +1 or more (localprobe).

Wrappers removed: anim, fly x2, infantry, unit Tunnel_AI, hover `Facing_To`; the operator== copies in foot, unit, aircraft, hover, house and anim; the ObjectClass::Direction copies in walk, rocket and building. Start_Driver calls `Direction(headto)`. Gate: `nice -n 19 uv run tools/checkall.py` exited 0: "19347 of 19347 functions match (3813223 of 3813223 bytes), 6 reconstructed", 10 class warnings.

### Landed (second pass)
The ties above follow the function's counted symbols (localprobe), so each fix is a count the natural source already has; declprobe moves none of them (no symbol-number hash in these adds).
- Infantry Tunnel_AI: no explicit copies. The height step divides by `tube->Get_Count()` written inline, as unit Tunnel_AI does, and the cell step adds `(TPoint2D<int> const &)delta`, TibSun's cast idiom, instead of the `TPoint2D<int>(delta.X, delta.Y)` temporary. It matches at +0 only; either change alone does not (count local with the cast: 83.4% at +0..+4; inline count alone: +1, +2 or +5).
- Desired_Load_Dir: the `_Direction` wrapper is gone. `faceto = (FacingType)Direction(passenger->Center_Coord()).As_Dir256();` and the loop subtracting `(int)(signed char)faceto` directly: two one-use locals written inline, the "8 minus" side of the +5/+6 count (it matches at +0, +7, +8).
- operator>=: the two-local body, with fly's `land = DirType(FacingType(x))` (Facing_Dir stays for aircraft.cpp). Its weight is +2 (declprobe fingerprints of queue and rules match the old tree's at +2); globals.h's unused `IsOldSaveGame` and `UnkBuffer` went.

### Open
- Rocket Process keeps `DirType(LinkedTo->Direction(MovingDestination))`: it needs +1 or more (any count up to +17 matches), and no natural form gave it. A named `DirType dir` is 93.8%, TibSun's jumpjet spelling `DirType().Direction(LinkedTo->Center_Coord(), MovingDestination)` 67.7%, the free Direction 78.4%. meastes' base twin reaches it through a by-value `Direction_To(ObjectClass *, CoordStruct const &)` helper.
- TS 2.03 Tunnel_AI calls the member at its first site only. If OpenTS's ObjectClass::Direction(Coord) carries this body, that split should follow from the TS budget.

## AbstractClass flag tests (3 December 2026)

### Exe facts
- AbstractFlags (+0x14) bit 1 is techno, bit 2 object, bit 4 foot (TechnoClass, ObjectClass and FootClass constructors set them; YRpp's AbstractFlags enum names them Techno, Object, Foot). TibSun has `AbstractClass::Is_Techno` and `ObjectClass::Is_Foot` as out-of-line dynamic casts and no Is_Object; YR has no out-of-line copy of any of the three.
- The shift-and-mask object test (`mov r8, [p+0x14]; shr r8, 1; and r8, 1`) occurs exactly three times in gamemd.exe: Smoke_AI 0x0062ED40, Base_Is_Attacked 0x00708080 and Detach_This_From_All 0x007258D0, all on an AbstractClass pointer and all in this tree's three identical file-local `Is_Object` copies (partsys, techno, tracker) with Is_Techno's shape. The foot form (`shr r8, 2; and r8, 1`) occurs 46 times.
- FootClass::Do_MISSION_GUARD_AREA 0x004D6AA0 tests ArchiveTarget, an AbstractClass pointer, with ObjectClass::Is_Foot's exact body, including the byte local that holds a frame slot.
- The other object tests are a different form: `and r8, 2` (then `neg; sbb; and` for a pointer result) in Do_MISSION_PATROL 0x004D4280 (foot `To_Object`, 4 sites), UnitClass::Approach_Target 0x007414E0 (unit `Is_Object`/`Object_Of`), and the written-out tests in bullet, techno and elsewhere.

### Candidates
| Candidate | Result | Class |
|---|---|---|
| M1 `Is_Object` beside Is_Techno in abstract.h (`unsigned char flag = (AbstractFlags >> 1) & 1;`), `Is_Foot` moved there from object.h, the three copies and foot's `Is_Foot_Object` replaced by member calls | every site matches, Do_MISSION_GUARD_AREA included; unit.cpp stops compiling (its own `Is_Object(TarCom)` inside a UnitClass member finds the member); 9 heap-sensitive non-callers lost: Generate_Urban_Buildings 0x005A6510, DefaultHandler 0x00610CA0, TrackBarHandler 0x0061D950, DrawMap 0x00640A40, Print_CRCs 0x0064DEA0, RulesClass::General 0x0066D530, WinMain 0x006BB9A0, OnLadderList 0x007A3100, OnChannelJoin 0x007A5890 | declaration weight (the set ObjectClass::Direction's move flipped) |
| T1 foot `To_Object(x)` as `x->Is_Object() ? (ObjectClass *)x : NULL` | Do_MISSION_PATROL 74.1% (2204/2196) | (a): `shr; and` where the exe has `and 2` |
| U1 unit's single-use `Is_Object` written out (`(TarCom->AbstractFlags & 2)`, with or without `TarCom != NULL`) | Approach_Target 89.8% (431/435) | not classed; `Object_Of(TarCom) != NULL` gives 48.4% |

Weight of M1 (declprobe var sweeps into globals.h after 8 removals): Print_CRCs matches at +2 and +3, RulesClass::General only at +3, ownrdraw and wonline at both, so the net is 5 declarations over. WinMain matches at +1, +5 and +7 only, so startup.cpp needs 2 fewer before it on top.

### Landed
M1, with:
- globals.h: five unreferenced externs removed (Debug_Create_Maps, Debug_SpeedBuild, Debug_Inert, Debug_Quiet, Debug_Cheat; no reference in src/, include/ or data/).
- In startup.cpp, the definitions of `DAT_00B0BCF0` and `DAT_00B0BCF4` moved just above `Emergency_Exit` (0x006BEC60). Now named `StartupMouseShapes` and `HasAllocatedMouseCursorShapes`, they are also used by `Init_Mouse` in init.cpp when `Init_Game` sets the cursor.
- unit.cpp keeps its `& 2` helper, called as `::Is_Object(TarCom)`.

REMATCH's `Is_Foot_Object` row (0x004D6AA0) is resolved. Gate: `nice -n 19 uv run tools/checkall.py` exited 0: "19347 of 19347 functions match (3813223 of 3813223 bytes), 6 reconstructed", 10 class warnings.

### Open (first pass)
- The `& 2` family (foot `To_Object`, unit `Is_Object`/`Object_Of`, the bullet and techno ternaries) is a second form, YRpp's abstract_cast shape; object.h's `As_Object` gives Do_MISSION_PATROL 84.3% (a). Its natural source is still open.
- Written-out `this != NULL && (AbstractFlags & 1)` in object.cpp and radio.cpp has Is_Techno's operations and was not tried as `Is_Techno()`. The `& 4` forms in techno.cpp compile to `test 4`, not Is_Foot's shift, so they are not Is_Foot.

### Exe facts (second pass)
A scan of every `byte ptr [r+0x14]` flag test in gamemd.exe sorts them by form:
- Is_Techno's byte local always spills: `mov r8, [p+0x14]; and r8, 1; mov [esp+N], r8` occurs 52 times (0x005F4520 in object.cpp among them). The 55 `test byte ptr [p+0x14], 1` sites are not Is_Techno.
- A branch-free pointer result (`and r8, N; neg; sbb; and`) occurs 20 times for 1, 7 for 2 and 12 for 4: cast.h's As_Techno and As_Foot, and the object form at Do_MISSION_PATROL (4), Fire_At, Detonate and UnitClass::Approach_Target.
- The other branching tests are `test 1/2/4` (55, 28, 59); the shifts are Is_Object (3) and Is_Foot (46).
- uicmnds.cpp's free `Is_Techno(ObjectClass *)` 0x007342C0 is the member's body out of line (`and 1; ret`).
- YRpp's `abstract_cast`/`generic_cast` (Helpers/Cast.h) are Ares-era templates: a null test, then the flag test, then the cast. They give the same operations as cast.h, but they are not the original's code.

### Candidates (second pass)
| Candidate | Result | Class |
|---|---|---|
| `Is_Techno()` at object.cpp Delete_Me, IsCrushable (two sites) and radio.cpp Receive_Message (TibSun radio.cpp:189 has `Is_Techno()` there) | Delete_Me 46.9%, IsCrushable 73.0%, Receive_Message 88.6% | (a): the flag byte spills to a frame slot the exe lacks |
| C1: TibSun's `As_Object(AbstractClass *)` in object.h with cast.h's body (`if (target == NULL) return(NULL); if (target->AbstractFlags & 2) return((ObjectClass *)target); return(NULL);`); foot's `To_Object` and unit's `Is_Object`/`Object_Of` removed; bullet's and Fire_At's ternaries and unit's test as `As_Object(TarCom) != NULL && As_Object(TarCom)->IsCrushable(this)` | every site matches, including the existing As_Object callers (InfantryClass::Can_Fire, Railgun_Beam_Damage, techno.cpp:3885); 7 heap-sensitive non-callers lost: Generate_Urban_Buildings, DefaultHandler, Print_CRCs, RulesClass::General, WinMain, Draw_Player_List 0x00783C80, OnChannelJoin | declaration weight: declprobe in object.h puts C1 at the old body's +2 (Print_CRCs, General and Generate_Urban_Buildings agree) |
| C2: the body as one `return(target == NULL ? NULL : (... ? ... : NULL))` | the seven hold; Approach_Target 55.0%, InfantryClass::Can_Fire 91.7%, Fire_At 97.6%, Railgun_Beam_Damage 65.8% | (a) |
| C3: the body as Object_Of's two statements | Approach_Target 48.4%, the other three as C2 | (a) |
| As_Techno/As_Foot for the null-tested ternaries at Target_Something_Nearby, BecomeUntargetable, MarkPassengersAsExited and BuildingClass::Receive_Message | all match | none |

### Landed (second pass)
- C1, with object.h's `Vector_Rect` declaration removed (2 units). Nothing calls Vector_Rect; object.cpp defines it, and TibSun's object.h lacks it.
- techno.cpp: `As_Techno(found)`, `As_Techno(this)`, `As_Foot(next)`; building.cpp: `As_Foot(from)`.

Gate: `nice -n 19 uv run tools/checkall.py` exited 0: "19347 of 19347 functions match (3813223 of 3813223 bytes), 6 reconstructed", 10 class warnings. No REMATCH row changed.

### Kept (second pass)
- `this != NULL && (AbstractFlags & 1)` in object.cpp and radio.cpp: not Is_Techno (no spill in the exe). `As_Techno(this) != NULL` gives the same operations; nothing tells the two apart.
- Ternaries with no null test (airstrike.cpp:105, display.cpp's Next_Object/Prev_Object, capturemanager.cpp's CaptureUnit and DecideUnitFate, techno.cpp's What_Weapon_Should_I_Use, Can_Fire (three), CanOpportunityFire, ReleaseLocomotor, reinf.cpp's Create_Airstrike_Planes): a cast.h form would add a null test the exe does not have.
- Branching `x != NULL && (x->AbstractFlags & N)` tests compile the same as `As_X(x) != NULL`. Only inline-budget effects can tell them apart, as at UnitClass::Approach_Target, where the written-out test gave 89.8%.

## CCINIClass::Get_VocType (3 December 2026)

The original experiments in this section used the 3 December source. By `4d3d9f8`, [`RulesClass::Audio_Visual_Rules`](https://github.com/gibbo101/ra2-decomp/blob/4d3d9f8d9db62ed62f7cbe4182fc02fd6484459a/src/rules.cpp#L1049-L1300) used `ini.Get_VocType` for all 103 scalar sound reads. [`TechnoTypeClass::Read_INI`](https://github.com/gibbo101/ra2-decomp/blob/4d3d9f8d9db62ed62f7cbe4182fc02fd6484459a/src/techtype.cpp#L711-L761) still used `Read_Sound` at 34 sites.

### Exe facts
- No out-of-line Get_VocType in gamemd.exe. Every site expands to `ReadString; test; je; lea ecx, buf; call 0x007514D0; cmp eax, -1; jne/je; mov eax, fallback`, with a 0x80-byte buffer. The TS-era VocType fields (DigSound, CloakSound, AuxSound1) and the RA2-era int fields (GUIMainButtonSound, CreateSound) expand identically.
- 0x007514D0 (YRpp's VocClass::FindIndex) has TibSun's `VocClass::From_Name` body: a null test, then a stricmp loop returning the index or -1.
- Callers of 0x007514D0: animtype, builtype, infatype (2), Init, motlib, objtype, Audio_Visual_Rules, Crate_Rules, suprtype, TAction LoadFromINI, TechnoTypeClass::Read_INI, vanimtype.

### Candidates
Every Read_Sound site in techtype (34) and rules (77) replaced by `ini.Get_VocType(section, key, X)`, with `(VocType)X` for int fields; Read_Sound and Sound_From_Name removed. Tested over techtype and rules, and over animtype, builtype, infatype, objtype, suprtype, vanimtype and weapon (no body changes anything there).

| Body | Read_INI 0x00712170 | Audio_Visual_Rules 0x006691E0 | General 0x0066D530 |
|---|---|---|---|
| B0 current: `if (!GS) return; int id = FindIndex; return id == -1 ? fallback : (VocType)id;` | 81.8%: DVC<int> ctor expands where the exe calls it, 10 TStringID conversions called | 77.6%: 2..8 units short (CreditTicks, LightningSounds, TreeFire, OnFire, IceCrackSounds) | match |
| B1 TibSun (`== 0`, `VocType voc`, `voc == VOC_NONE`, casts) | 80.3% | 68.9% | 73.9% (a) |
| B2 TibSun with `!` | 80.5% | 72.9% | 73.9% |
| B3 meastes' nested `if (GS) { voc; if (voc != VOC_NONE) return voc; }` | 86.7%: 13 conversions called | 70.7% | 73.9% |
| B4 techtype's Read_Sound shape as the member (`!= 0`) | 88.0%: 11 conversions called | 73.8% | 73.9% |
| B5 B4 with an implicit test | 82.2% | 73.7% | 73.9% |
| B6 `if (GS) { int; return ternary; }` | 83.9% | 76.9% | match |
| B7 B0 with `== 0` | 81.8% | 75.2% | match |
| B8 B0 with `if (id == -1) return fallback;` | 85.9% | 72.7% | 73.9% |
| B9 B0 with a VocType local | 81.3% | 75.2% | match |
| T1..T7, T10: B1..B6 shapes with no casts (lookup typed VocType, as TibSun's From_Name) | 79.1..88.0% | 55.8..77.6% | T4, T10 lose (a); T7 also loses Crate_Rules 0x0066B900 97.8% (a); the rest match |
| R*: the same bodies with the 109 int sound fields retyped VocType (no casts) | 80.5..88.7% (T10: 2 conversions called; T3: 1, plus DVC) | 59.5..73.5% | 73.9% (b) |

Every Read_INI and Audio_Visual_Rules loss is (a) in kind: inline decisions only (TStringID conversions and DynamicVectorClass<int> at the end of Read_INI; DVC/TypeList constructors, operator= and Clear inside Get_VocType_List and TGet_TypeList in Audio_Visual_Rules).

### Which way each function needs to move
- Audio_Visual_Rules: Get_VocType at all 103 sites is 2..8 units short; the tree's two-level Read_Sound (with Sound_From_Name) at all 103 overshoots (87.2%: DVC ctor expands where the exe calls it). The following single-level rules helpers fall short: R2 (B0's shape, free, int) 78.1%, ternary-in-if 75.9%, `== 0` 74.2%, `if (index != -1) return` 69.2%, techtype's body 69.9%. A single extra external call before DigSound leaves the other direct calls unchanged. Four extra calls already change some vector/list calls, so caller size also affects these decisions.
- TechnoTypeClass::Read_INI: two-level Read_Sound is far over (82.1%: 33 conversions called). The single-level helper matches only with the `sound_section` copy (REMATCH): with `IniName` at its six sites it is 83.2%, (a), 14 conversions called and the DVC ctor expanded.
- RulesClass::General (heap-sensitive, calls no sound reader) flips with the body's form, not its cost: B1..B5, B8, T4, T10 and every R* lose it; B0, B6, B7, B9, T1..T3, T5..T7 keep it. Every single-level rules Read_Sound (Sound_From_Name gone) loses it too.
- Explicit same-type casts (`(VocType)DigSound`), TibSun's `ConditionGreen = 1;` and a function-local `static char const * AUDIOVISUAL` (TibSun's place) change nothing.

### AudioVisual sound-site replay
- The matched body contains 103 direct calls to 0x007514D0. In the tested source, 77 integer fields used `Read_Sound` and 26 VocType fields used `Get_VocType`. Replacing all 77 integer reads with Get_VocType still emits all 103 lookups. The changed constructor, assignment and Clear calls belong to the list reads that follow or interrupt the scalar reads.
- A replay restricted to the scalar sound reads estimates 62 nodes for Read_Sound, 36 for Sound_From_Name and 73 for Get_VocType. Counting the 162 unqualified assignment targets as members gives a caller estimate of 4,500 nodes. With those inputs, inlinecost predicts expansion of all 103 scalar readers in both forms, as VC6 does. The list helpers need their own call trees to predict their decisions.
- A source-order diagnostic keeps the first N integer reads as `Read_Sound` calls and uses Get_VocType for the rest. The 68/77 form produces 10,004 bytes, the 69/77 form 9,997 bytes, and the 70/77 form matches all 10,016 bytes. This crossover measures the budget for that specific field order.
- On the all-Get_VocType form, injecting 1, 4, 16 and 64 calls to one external void function before DigSound leaves all 103 scalar lookups expanded. Excluding the probe itself, the one-call run retains the original direct-call sequence of this form. The four-call run changes two call targets in the aggregate; at 64 calls the vector/list sequence still differs from retail.

### The list calls in Audio_Visual_Rules

In the all-`Get_VocType` experiment, the three `Get_VocType_List`
calls still take their defaults by value. At CreditTicks and LightningSounds,
VC6 calls the same list reader and base-vector assignment as retail. When the
returned temporary goes out of scope, VC6 calls `VectorClass<int>::Clear`;
retail expands that clear and calls `operator delete`. IceCrackSounds also
calls the derived-vector assignment where retail calls the base assignment.
The animation reader takes its default by const reference. TreeFire has the
same final clear difference, while OnFire also calls a different constructor.

A single-level `Read_Sound(INIClass const &, ..., VocType)` for the 77 integer
fields, together with `Facing_Dir` applied to the parsed DeployDir facing,
matches Audio_Visual_Rules (10,016 bytes). Keeping General's existing const
reference for PrerequisiteBarracks gives 163 of 164 module matches. General
emits 18,791 bytes against retail's 18,793. Writing all six assignments directly,
as in TibSun, gives 18,790 bytes. The ordered relocation targets in General
are identical. After aligning branches and relocations, the first different instruction is
at 0x0066E756. Retail saves the address of PrerequisitePower on the stack
before copying the default. Writing the 77 reader bodies in place with the field as the fallback
gives 11,044 bytes in Audio_Visual_Rules and an exact General. This experiment
left the rematch open. [Single-level reader and facing conversion](https://github.com/MiaoGua/ra2-decomp/blob/cb5e11068afb3a78f17b3d2837b46b91cb1f83ef/src/rules.cpp#L1040)

TechnoTypeClass::Read_INI (0x00712170) makes two direct assignments from
`Get_BuildingType_List`. Its matching 16,337-byte body keeps the first
destination in EDI across the dynamic-vector copy and the reader call. General
instead calls the base-vector copy constructor and spills the destination.
Giving the parsed result a local by value or const reference loses the TechnoType
match (16,335 or 16,403 bytes) and General still differs (18,785 or 18,787
bytes with the single-level sound reader). Restoring TibSun's explicit
`TypeList::operator=` also loses the direct TechnoType control (16,323 bytes).


### Kept
None of the single-body candidates tested in this pass matched both callers. We kept the source unchanged and added the techtype `sound_section` row to REMATCH. The check at the time (`nice -n 19 uv run tools/checkall.py`) exited 0 with "19347 of 19347 functions match (3813223 of 3813223 bytes), 6 reconstructed" and 10 class warnings.

### Open at the time of the experiment
- A natural two-level form for the RA2-era sound reads: one inline level that every int-field read adds and no TS-era read does.
- Retyping RA2's int sound fields as VocType (TibSun's type, no casts) brings Read_INI to within 1..2 conversions (T3, T10) but costs Audio_Visual_Rules; worth retrying with any new rules form.
- 0x007514D0 is TibSun's VocClass::From_Name; the YRpp name FindIndex could be retired for it (returns VocType, removes the casts).

## Inline cost weights (3 December 2026)

OpenTS open question 1 (and the tiny-leaf criterion, and how `available` depends on the caller), measured with synthetic probes under the game flags (`/O2 /Ob2 /Gr /GR /MT`, C2 8447). To infer each weight, we put m copies of a statement plus j fillers of known weight in one explicit-inline leaf. We measured the expansion threshold for j = 0..15 and kept the integer weight that fit all tested cases. `tools/inlinecost.py` holds the weights, the token estimator and the budget replay (`decide`).

### Units
- The model counts integer expression-tree nodes inferred from expansion thresholds. The probes do not establish how VC6 represents costs internally. OpenTS's normalization uses the same scale. Their update `x = (x * 33u) ^ p[i]` (p a parameter) weighs 13, their leaf costs 13N + 17, and the single-site capacity is exactly 983 + 17 = 1000.
- The unit of inlinebudget and docs/AGENTS.md ("166-unit floor", spend probes of S units) is one `f(1);` statement, 6 nodes. A spend probe of S = 8 has own size 60 and its statement adds 6 own (12 pool above the floor): 48 nodes net per probe. The trivial probe is tiny: it costs nothing and adds one site.

### Weights (nodes; a statement's cost is the sum of its parts)
| Construct | Weight | Measured statements |
|---|---|---|
| Statement; block `{ }`; `break` | 1; 2; 1 | `x ^= 7;` 4, `{ x ^= p[7]; }` 10 |
| Constant (int, float, `sizeof`); string literal | 1; 3 | `exts("abc");` 8 |
| Read of a local, parameter, global scalar or `this`; its address as a target or `&x` | 2; 1 | `x ^= x;` 5, `x ^= gi;` 5 |
| Binary arithmetic/bitwise operator; unary `-` `~`; `++`/`--` | 1; 1; 2 | `x ^= p[7] & 5u;` 10, `x++;` 4 |
| Compare, `&&`, `\|\|`, `!` | 1, +1 when the result is a value, 0 extra as a condition | `x ^= p[7] == 5u;` 11, `if (p[7] == 5u) x ^= 7;` 17, `x ^= !p[7];` 10 |
| `?:` | 2 | `x ^= p[7] ? 3u : 5u;` 12 |
| Explicit cast, C or functional; to char/short | 1; 2 | `x ^= (int)p[7];` 9, `x ^= uchar(p[7]);` 10 |
| Implicit conversion: an argument to a parameter of another signedness; float to double | 1; 1 | `ext1(p[7]);` 11 (`int` parameter), one more than with `unsigned` |
| `a[i]`: base + index + 2 (load); variable index | +2 (scale) | `x ^= p[7];` 8, `x ^= g[7];` 7 (array base 1), `x ^= p[x];` 11 |
| `p->f` read (pointer or reference + offset, add, load); as a target | +3; +2 | `x ^= gp->n->a;` 11, `gp->a = 7;` 7 |
| `s.f` on an object (address 1) | +3 | `x ^= gs.a;` 7 |
| Call: 3 + per argument (1 + the argument) | 3 | `ext0();` 4, `ext3(7, 1, 2);` 10, `x ^= ext1(7);` 8 |
| Member call, beyond the call: through `p->` or implicit `this` (plus the pointer); through an object (plus its address); virtual | +2; +6; +1 | `gp->f();` 8, `f();` 8, `gs.f();` 11, `gp->v();` 9 |
| Call through a global function pointer, `hook()` or `(*hook)()` (measured on #488) | +1 | `hook();` 5, `if (hook) hook();` 13, `if (hook != 0) hook();` 15, `hook && hook();` 8 |
| Nested inline call | as a call; its body is charged only when it expands, as its own site | `x ^= I1(p[7]);` 12 = `extu`, at any depth (I1, I2, I3) |
| `if`; `else`; `while`/`do`; `for`; `switch` | 6; 4; 6; 12; 8 (+3 per `case`, 1 per `default`) | `if (p[7]) x ^= 7;` 15, `p[7] && ext1(0);` 12, `{ for (int k = 0; k < 5; k++) x ^= p[k]; }` 36 |
| `return;`; `return e;`; returning a class by value | 1; 2 + e; 9 + e | `if (p[7]) return 7;` 14 |
| Local with initializer; without | as the assignment; 0 | `{ unsigned t = p[7]; x ^= t; }` 15 |
| Class local: inline constructor; extern constructor and destructor | 11 + 2 per argument; +13 | `{ C c(7); x ^= c.a; }` 22, `{ E e(7); x ^= e.a; }` 35 |
| Temporary `C(7)`: a member call on its address; with a destructor | 8 for one argument; +14 | `x ^= C(7).a;` 14, `x ^= E(7).a;` 28 |
| By-value class result of a call (4-byte class with ctor; 8-byte POD; with dtor); class operator `v / 2.0` | +3; +4; +17; 8 + operands | `x ^= mkd(7).a;` 15 |
| `new D`; `new E(7)`; `delete` POD / with a destructor | 10; 24; 12 / 23 | `gd = new D;` 13, `delete ge;` 24 |
| Function scaffold (own size = body + scaffold) | 11, +1 per used parameter, +1 void, +5 member | `unsigned f(unsigned x, unsigned *p) { ... return x; }` 17 |

Floats and doubles weigh as ints. 96 statements were pinned; the token estimator reproduces 89 exactly, and the other 7 need types (virtual calls, an argument conversion, by-value class results, deleting a class with a destructor).

### The budget, with these weights

These rules describe how `inlinecost.decide` models eligible call sites under the tested flags.

- **Own size** of a function: its scaffold plus every statement, with its inline calls counted as calls.
- **Pool** of a caller = max(1000, 2 × own size). This answers question 3: P counts in the same nodes, twice. OpenTS's `50 + 24S + 26P` is `2 × (17 + 12S + 13P) + 16`; with 34 in place of 50 their family fits 600 of 600 fresh cases (50: 578).
- **Expansion cost** equals the callee's own size except for tiny candidates. A top-level candidate expands if its cost fits the remaining pool. The model visits statements in source order and handles [sites in call arguments](#sites-in-call-arguments) from right to left. A callee that stays out of line spends no budget itself.
- **Tiny candidates** with own size ≤ 40 expand for free in the model. The one-update leaf has own size 30. After counting the scaffold and return statement, the probes left room for 24 more nodes with one parameter, 23 with two, 18 in a member and 26 in a void function. A tiny site still counts as a site, and its call statement still adds to the caller's own size, which is why ninety one-update calls raised the large leaves that fit.
- **Plain helpers** with own size ≤ 174 are budgeted like explicit inlines under `/Ob2`. The model excludes larger plain helpers.
- **Nested sites**: when a site expands, its own candidate sites share floor(left / N), N being the candidate sites from it to the end of its level, itself included. Tiny sites and inline sites over the pool count in N; extern calls and over-cap plain calls do not. Inside a level each site is checked against that share's running remainder, so a site after a child never changes the child's own decision, only the budget of the child's children.

**Depth limit.** A zero budget charge does not guarantee expansion. In a probe with the same flags, `outer(x)` called a chain of tiny `inline unsigned` helpers, each adding `1u`. VC6 expanded all eight helpers in an eight-helper chain. With nine, it expanded the outer eight and left a call to the innermost helper. `decide` predicts full expansion in both cases because it does not track depth. [OpenTS's depth probes](INLINE_RESEARCH_OPENTS.md#order-nesting-and-depth) also found a lower limit for heavier wrappers.

### Coverage
- Calibration: about 130 statement lattices; the single-site capacity (202 cases); pool and per-site cost (87 multi-site cases, 17 caller mixes pinned to within 5 nodes); tiny rule (4 scaffolds x 20 sizes, 79 sites each); plain cap (60 cases); nesting (678 cases). Every calibration case fits.
- Held out: 1,350 random callers mixing 38 measured statement kinds, explicit and plain helpers, up to three nesting levels and hidden inline constructor sites: 27,791 site decisions, 0 errors. The last 900 callers (18,282 decisions) were generated after the final rule change.
- How to reproduce: `nice -n 19 uv run tools/inlinecost_verify.py --n 100 --seed 1` compiles that family of random callers and compares every visible site with `decide` (100 callers, 2,017 decisions, 0 mismatches; exit 1 on any).
- Token estimator on real helpers (12 in quat.cpp's TU, own sizes measured with the compiler): mean error 8 nodes, always under, worst -22 (Quaternion::operator=, whose `q[i]` reads are member operator calls). When a margin is under about 25 nodes, measure the helper with the compiler.

### Real-tree validation
| Row | inlinebudget on the natural form | Model |
|---|---|---|
| Axis_To_Quat 0x00646480 via Trackball 0x00646160, TibSun's `Normalize(tmp)` | Scale 0x00645CD0 expanded where the exe calls it; flips with 1 site after `return Axis_To_Quat`, or 2 spend probes; no flip from sites at the end of Axis_To_Quat | Replayed with compiler-measured own sizes (Trackball 281, pool 1000; Axis_To_Quat 129, Normalize 72, Length 60, operator/ 67, Scale 82, ...): Length expands, operator/ stays a call, Scale expands with 2 nodes to spare. It predicts every probe count above, and that a calibrated spend before the call turns Length into a call at own 42 and Scale at 66: measured 42 and 66 exactly. The exe's pattern (operator/ expanded, its Vector3 ctor and Scale called) needs Normalize's share (r / N, r being what Axis_To_Quat's level has left after Normalize) to hold Length and operator/ (127) while r - 127 stays under Scale's 82. Scale follows Normalize and is a candidate, so N = 2: r >= 254 and r < 209 cannot both hold, and with these helper bodies no budget gives the exe's code: REMATCH's 0 of 96 spellings. |
| Place_Forest 0x005A45E0, `delete queue;` written out | ??_G 0x005AC340 expanded where the exe calls it; no flip from sites after; 2 spend probes (8..16 units) | A top-level site: sites after cannot flip it. ??_G's own size is 50; calibrated spends put the slack at 88..95 nodes, inside the tool's 48..96. The original spent 89..96 more nodes before the delete, or was 45..48 nodes smaller. |
| Goodie_Check 0x00481A00, `Cell_Coord()` at the money-crate sound | 0x0041C230 expanded where the exe calls it; flips with 4 sites after, 4 spend probes, or 1 site at the end of Cell_Coord | A decision two levels down: a site added inside Cell_Coord, after its child, changes only the grandchild's share, which is what flips; four sites after the statement or four probes before it are the same margin seen through N and through the pool. Not replayed (123 calls). |

### Sites in call arguments

With the game flags, VC6 considers argument expressions from right to left, recursively.
It then considers the member receiver expression, then the callee. These sites spend the
caller's budget even when the callee stays out of line. This describes inline selection;
a listing's instruction schedule can differ. In `pair(a(), b())`, when either helper
fits on its own but both exceed the budget, `b` expands. Swapping the arguments flips the
winner. In `get_receiver()->f(a(), x)`, the competition order is `a`, `get_receiver`, `f`.

`inlinecost.call_sites` takes argument site lists in source order and produces the list
for `decide`. It can be nested for expressions such as `pair(a(), pair(b(), c()))`.
The argument verifier covers nested pairs, three free calling conventions, member calls,
and a computed receiver. Independent helper sizes exercise cases where one or two sites fit.
`uv run tools/inlinecost_verify.py --arguments --n 108 --seed 7351` compared 288 visible
decisions with VC6 with zero differences.

### Open
- Not measured: `goto` and labels, bit-fields, `__int64`, and arrays of classes with `new[]`/`delete[]`.
- The weights are for `/Ob2` with the game flags; `/Ob1` modules were not probed.
- The full call trees for `Audio_Visual_Rules` and `BounceClass::AI` were not replayed. The [AudioVisual replay](#audiovisual-sound-site-replay) covers only the 103 scalar sound reads. Extra external calls left those lookups expanded, but four extra calls changed some vector/list calls. In the model, external calls contribute to caller size and can increase the pool even though they are excluded from N.

## TVelocity2D and TVelocity3D (7 December 2026)

### Exe facts
| Member | Out-of-line copy | Sites (expanded / called) |
|---|---|---|
| TVelocity2D::Set_Yaw | none | 8 / 0 |
| TVelocity3D::Get_Pitch | 0x0041C2E0 (Horizontal_Speed inlined into it) | 9 / 4: AircraftClass::Fire_At x2, Projectile_Motion inside an expanded Set_Pitch and once more |
| Set_Pitch | 0x005B2A30 | 7 / 1 (Projectile_Motion) |
| Set_Speed | none | 9 / 0 |
| Horizontal_Speed | 0x0041C350 | 4 / 6 |
| Magnitude, Get_Yaw | none | all expanded |
| Speed / Nonzero_Check | 3D 0x0041C3C0 / 0x0041C3F0, 2D 0x0041C430 / 0x0041C460 | called from Fire_At, Shrapnel, Projectile_Motion |

No constructor has an out-of-line copy. Frames: Fire_At 0x6c, BulletClass::AI 0x198, Projectile_Motion 0x8c.

### Against TibSun's velocity.h
- `TVelocity3D(x, y, z)`: YR's `: BASECLASS(x, y), Z(z)` matches both tested frames. TibSun's TVelocity2D temporary shrinks Fire_At's frame to 0x64 (86.3%) and adds 49 bytes to BulletClass::AI (80.9%).
- Set_Speed: YR's two-local form preserved all tested matches. TibSun's single `speed_ratio` loses Shrapnel (99.7%) and Do_MISSION_MISSILE (99.8%), (b); `*this *= speed / Speed()` keeps operator*= a call where the exe expands it, (a) in four functions.
- A separate Magnitude member fits the YR sites. Its parenthesised `(X*X)+(Y*Y)+(Z*Z)` and Speed's `X*X+Y*Y+Z*Z` both appear in BulletClass::AI; Speed() at the Magnitude sites loses AI and Projectile_Motion, (b).
- YR's `TVelocity3D(BASECLASS const & planar, T z)` replaces TibSun's `(double angle, T magnitude)`. Projectile_Motion and BulletClass::AI need it: TibSun's spellings give 93.3% (a) and 86.6%. Declaring TibSun's angle constructor unused flips Print_CRCs and WinMain by declaration weight; the exe has no evidence either way.
- Set_Yaw, Get_Pitch, Set_Pitch, Horizontal_Speed, Nonzero_Check, Yaw, Pitch, Get_Yaw, operator+= and operator*= are TibSun's bodies unchanged.

### Placement
Get_Pitch or Set_Yaw moved out of the class, or the planar constructor moved in, changes no inline decision; only declaration weight flips Print_CRCs and WinMain. The exe cannot tell in-class from out-of-class bodies, so the TibSun-style in-class inlines stay.

### For OpenTS (question 6)
The reconstruction defines Set_Yaw, Get_Pitch, Set_Pitch, Set_Speed and Horizontal_Speed as inline members. VC6 can still emit out-of-line COMDAT copies. The surviving calls are consistent with the budget model. In these tests, Get_Pitch stays a call inside an expanded Set_Pitch or as a late argument in a large function. Set_Yaw expands at all eight sites. YR's base-initialising TVelocity3D constructor reproduces the observed frames.

### Kept
velocity.h unchanged.
