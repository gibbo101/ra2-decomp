# Acknowledgements

This decompilation stands on decades of community research into Westwood's engine and on
the work of the people below. Thank you.

## Contributors

- [dk8827](https://github.com/dk8827)
  - matched functions in jumpjet, the capture manager, house, team, foot, planning,
    tactical, isotype, techno, the random map generator, netshare, the co-op campaign,
    text and subtitles, the sidebar and radar, custom dialogs and load progress, cells, the
    display, pathfinding, the INI readers, UI commands, the World Domination Tour, the
    dropship and score screens, bridge destruction, reinforcements, spawn managers and ion
    blasts;
  - brought Westwood's archived assembly into the build with MASM;
  - added the checker's completion checks and function-map callbacks;
  - wrote out natural forms that retired nine steered matches, among them the default
    owner-draw handler's dictionary removal;
  - named and bound globals across the audio, INI, trigger, terrain and exception code.
- [meastes](https://github.com/meastes), from their matching decompilation of Red Alert 2
  ([meastes/redalert2-decomp](https://github.com/meastes/redalert2-decomp),
  GPL-3.0-or-later):
  - matched functions in the map, VQA loading, static-sound saving, Techno line drawing,
    the conflict-territory lookup, unit destination assignment and the random map's region
    seeding (Create_Region_From_Cell's side cells);
  - ported the lobby join's narrow-text helper, Allocate_Surfaces' memory-flag helper, the
    opening of the isometric tile drawer (Draw_Tile's lock point and y-clip test), the
    owner-draw control position adjustment (0x0060B950), the random map's region lookup and
    water growth (which let dk8827's region splitter match), the tactical overlay pass's
    named steps, the surface ellipse drawer (Draw_Ellipse), the float-then-double strength
    conversion of both Read_INIs and the planning mode's written-out house count step;
  - ported the owner-draw combo drop-down and their exact list box handler, the base of
    ours, with its dictionary removal and colour helpers, with which the default and track
    bar handlers match unsteered;
  - their names named 328 functions and 58 globals here and confirmed 8 more, placed six
    contested audio and lobby names, and gave twin evidence for 149 data bindings.
- [r-melvin](https://github.com/r-melvin): wrote `tools/exelink/`, the whole-executable
  link, ported from their matching decompilation of Yuri's Revenge
  ([r-melvin/gagarin](https://github.com/r-melvin/gagarin)), and found the duplicate
  definitions and the padding row it exposed.
- [mischa85](https://github.com/mischa85): named 102 functions and globals in audio, Bink,
  the bit font, dialogs, the radar and the window stub from their byte-for-byte rebuild of
  Red Alert 2 1.006 ([mischa85/RedAlert2](https://github.com/mischa85/RedAlert2),
  GPL-3.0), and, through meastes' tree, 83 more.
- [RobinDigitalPro](https://github.com/RobinDigitalPro), from their byte-matching rebuild
  of Red Alert 2 1.001
  ([RobinDigitalPro/ra2-1001-decomp](https://github.com/RobinDigitalPro/ra2-1001-decomp)
  and [RobinDigitalPro/ra2-decomp-help](https://github.com/RobinDigitalPro/ra2-decomp-help),
  GPL-3.0-or-later):
  - shared matched source, from which these are adapted: both Tunnel_AI functions'
    coordinate forms, the lobby join's wait-event reset, Fire_At's turret facing,
    DSurface's unsigned char memory flag, the rocket locomotor's named turn rate,
    coordinate, spawner and exploded/step values, the load screen's briefing rectangle,
    nested briefing block, per-branch colours and named text area, Exit_Object's shipyard
    heading and named foot, the WDT territory reader's unbias helper, and the owner-draw
    combo box (their 1.001 port of meastes' body);
  - the rule that placed TechnoTypeClass's self-clearing member;
  - their function pairs named 48 functions here and confirmed 71 more, their sidebar
    Draw_It's shared row-count inline made ours natural, and their tree evidenced 16 data
    bindings.
- [Cbeck527](https://github.com/Cbeck527): rematched
  OwnerDraw::ResetControlDrawModeAndTimerProc without its dictionary-header steering and
  InfantryClass::Scatter through the shared sub-cell accessors, used Coord_Snap and
  Lepton_To_Cell in building and drive code, and named the four RadBeam pulse drawing
  methods and eight SessionClass selection and slot helpers.
- [MiaoGua](https://github.com/MiaoGua): wrote natural forms that project tiles directly in
  the tactical drawing loop and handle the display-option and serial-settings messages in
  their dialog callbacks, linked import thunk code and relocations from verified VC6
  archive members, and identified CRT archive bodies from independently placed callers.
- [TungLamC](https://github.com/TungLamC): matched InfantryClass::Tunnel_AI in natural
  source, retiring its steered match, and bound data definitions across the map generator,
  houses, techno, queues, owner-draw and more at their CD addresses for the unpinned link.

## Projects this builds on

- [OpenTS](https://github.com/OpenTS-Developers) and the
  [TibSun archive](https://github.com/OpenTS-Developers/TibSun): the reconstruction of
  *Tiberian Sun*, Yuri's Revenge's direct ancestor. Its source is the starting point for
  thousands of functions here, and the build falls back on its headers.
- Electronic Arts' GPL source releases of
  [Command & Conquer and Red Alert](https://github.com/electronicarts/CnC_Remastered_Collection),
  [Renegade](https://github.com/electronicarts/CnC_Renegade) and
  [Generals and Zero Hour](https://github.com/electronicarts/CnC_Generals_Zero_Hour), the
  Westwood lineage in the open.
- [Byte Tactics](https://github.com/HectorBailey/byte-tactics), the matching
  decompilation of *Total Annihilation*: the model for this project's method, and the
  source of `tools/permute.py` and `tools/permute_mutate.py` (MIT).
- [YRpp](https://github.com/Phobos-developers/YRpp) and the Phobos and Ares developers: years
  of reverse-engineered names and class layouts for `gamemd.exe`, used here as a guide.
- [reccmp](https://github.com/isledecomp/reccmp), from the LEGO Island decompilation: the
  address marker format the source uses.
- [homm1-decomp](https://github.com/sushi-shi/homm1-decomp): proof that a whole-executable
  VC6 match under Wine is reachable.
- The other Red Alert 2 decompilations, whose matched twins are evidence for source shapes
  and names here: [meastes/redalert2-decomp](https://github.com/meastes/redalert2-decomp),
  [mischa85/RedAlert2](https://github.com/mischa85/RedAlert2),
  [RobinDigitalPro/ra2-1001-decomp](https://github.com/RobinDigitalPro/ra2-1001-decomp) and
  [r-melvin/gagarin](https://github.com/r-melvin/gagarin).
