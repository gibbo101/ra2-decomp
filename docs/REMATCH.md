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
| 0x0041B110 | AircraftClass::Read_INI | src/aircraft.cpp | dead `double fs` used as a conversion vehicle | FORCING, 99.2% as `(double)strength * ...`, 57.4% as `strength * ...` |
| 0x00511850 | HouseTypeClass::Read_INI | src/houstype.cpp | `char & p = Prefix; p = prefix[0];` alias for one store | FORCING, 99.7% (2325/2325) |
| 0x00743270 | UnitClass::Read_INI | src/unit.cpp | dead `double fs` used as a conversion vehicle | FORCING, 99.4% as `(double)strength * ...`, 77.3% as `strength * ...` |
| 0x005F7090 | ObjectTypeClass::ObjectTypeClass | src/objtype.cpp | forwarder `_Add_Type` (evidence: none) | FORCING 98.7% (647/647) |
| 0x0073CEC0 | UnitClass::Draw_It | src/unit.cpp | forwarder `Coord_Pixel` (evidence: moderate) | FORCING 93.3% (1417/1417) |
| 0x0063A230, 0x00638120 | FUN_0063A230 (via FUN_00638120) | src/planmgr.cpp | FUN_0063A210's body written out instead of called (evidence: the base-RA2 twin calls it: Planning_Refuse calls Planning_Message) | FORCING FUN_00638120 77.0% (1189/1181) with the call: Last_Node inlines, 1..8 units short; FUN_00637270 99.5% by declaration weight |
| 0x006A6C30 | SidebarClass::Draw_It | src/sidebar.cpp | single-use helper `Max_Visible_Cameos`, a copy of Max_Visible 0x006AC3E0 (evidence: moderate, the m85 RA2 tree keeps a free inline for this term in one Draw_It) | FORCING 99.4% (1185/1185) calling Max_Visible: the two subtractions swap |
| 0x007712C0, 0x007714B0 | YRVoices::Queue (both) | src/wdtvoice.cpp | `extern FUN_00770CE0` / `FUN_00770C10`, undefined second names for WDT_Make_Sound_Filename and WDT_Random_Pick_Sound_Filename, and helper `Pick_Extern`, keeping the calls out of line (evidence: none) | FORCING 65.8%, 69.5% with the real calls |
| (several) | Generate_Urban_Buildings, Print_CRCs, RulesClass::General, WinMain, FUN_00781480, Pick_Lobby, CChatEventSink::OnChannelJoin | include/tab.h | declarations of Open_Thumb, Close_Thumb and Hide_Buttons, which no longer have definitions | SIDE-EFFECT: removing them flips these 7 functions by declaration weight |
| 0x00659E30, 0x00659CA0 | FUN_00659E30 (via FUN_00659CA0) | src/radbeam.cpp | FUN_006599C0's body written out instead of called (evidence: base RA2's twin writes Compute_Delta out in Setup_Swing too) | FORCING FUN_00659CA0 32.6% (538/388) with the call: FUN_00659E30 falls under the inline cap |
| 0x00610CA0 | OwnerDraw::DefaultHandler | src/ownrdraw.cpp | forwarder `Remove_Entry` for the control-message dictionary, a copy of `Dictionary::remove(key)`, 3 calls (evidence: none) | FORCING 65.6% as `ctrlmessages.remove(key)`, TrackBarHandler 99.2% |
| 0x00610570, 0x0060D540 | ODRemoveFromDict (via ComboDropWindowHandler) | src/ownrdraw.cpp | forwarders `Remove_Entry` for the window dictionaries, copies of `Dictionary::remove(key)` (evidence: none; TibSun's ODRemoveFromDict calls `.remove(window)`) | FORCING ComboDropWindowHandler 94.3% (7628/7636) as `.remove(window)`; DefaultHandler 99.9%, TrackBarHandler 99.2% by declaration weight |
| 0x0063BE60, 0x0063B550 | Draw_Filled_Unit_Waypoints, FUN_0063B550 | src/planmgr.cpp | forwarder `Planned_Waypoint_Frame` (evidence: none) | FORCING 57.2%, 60.6% |
| 0x00778710, 0x00778A20 | FUN_00778710, FUN_00778A20 | src/wolpersonainformation.cpp | forwarder `WOL_Int` (evidence: none) | FORCING 66.1%, 69.3% |
| 0x005B4EE0 | ModemGuest::InitDialog | src/modemgst.cpp | forwarder `Send_Control_Message` (evidence: none) | FORCING 63.6% (2038/2058) |
| 0x00480630 | CellClass::Wall_Update | src/cell.cpp | single-use helper `Wall_Frame` (evidence: none) | FORCING 97.7% (1015/1015) |
| 0x004A9070 | DisplayClass::Passes_Shroud_Check | src/display.cpp | single-use helper `Foundation_Cell_Center` (evidence: none) | FORCING 73.0% (313/312) |
| 0x004D5690 | FootClass::Approach_Target | src/foot.cpp | single-use helper `Flat_Distance` (evidence: none) | FORCING 94.8% (5125/5126) |
| 0x0051D0D0 | InfantryClass::Scatter | src/infantry.cpp | single-use helper `Cell_Fraction` (evidence: none) | FORCING 82.8% (1562/1568) |
| 0x005236A0 | InfantryTypeClass::InfantryTypeClass | src/infatype.cpp | single-use helper `Init_Controls` (evidence: none) | FORCING 72.0% (769/729) |
| 0x0055DEE0 | Keyboard_Process | src/mainloop.cpp | single-use helper `Hotkey_Command` (evidence: none) | FORCING 66.2% (602/636) |
| 0x005958E0 | MapGeneratorClass::~MapGeneratorClass | src/mapgen.cpp | single-use helper `Reset_Cell_Data` (evidence: none) | FORCING 81.7% (763/725) |
| 0x005958E0 | MapGeneratorClass::~MapGeneratorClass | src/mapgen.cpp | single-use helper `Delete_Regions` (evidence: none) | FORCING 81.7% (763/725) |
| 0x00596300 | Map_Seed_Dialog_Proc | src/mapgen.cpp | single-use helper `Clear_Start_Bounds` (evidence: none) | FORCING 99.6% (2404/2404) |
| 0x00598960 | MapGeneratorClass::Generate_Random_Map | src/mapgen.cpp | single-use helper `Initialize_Map_Progress` (evidence: none) | FORCING 94.2% (3042/3018) |
| 0x005D5B60 | MultiplayerGameMode::MultiplayerGameMode | src/multiplayer.cpp | single-use helper `Has_Section` (evidence: none) | FORCING 58.5% (453/448) |
| 0x005EC3A0 | FUN_005EC3A0 | src/netshare.cpp | single-use helper `Format_Slot` (evidence: none) | FORCING 94.1% (1246/1247) |
| 0x005E6230 | LBRestoreSelections | src/netshare.cpp | single-use helper `LBSelectText` (evidence: moderate) | FORCING 60.2% (672/516) |
| 0x005EA3E0 | FUN_005EA3E0 | src/netshare.cpp | single-use helper `Build_Country_String` (evidence: none) | FORCING 63.6% (1338/1277) |
| 0x00636590 | PlanningTokenClass::Pop_Front | src/planmgr.cpp | single-use helper `Finish_Consumed_Step` (evidence: none) | FORCING 89.4% (577/539) |
| 0x00638CE0 | FUN_00638CE0 | src/planmgr.cpp | single-use helper `Last_Planning_Event` (evidence: none) | FORCING 63.7% (256/221) |
| 0x0063AD50 | FUN_0063AD50 | src/planmgr.cpp | single-use helper `Connect_Node_Target` (evidence: none) | FORCING 80.2% (741/756) |
| 0x0063BE60 | Draw_Filled_Unit_Waypoints | src/planmgr.cpp | single-use helper `Waypoint_Fill_Color` (evidence: none) | FORCING 39.0% (2319/2085) |
| 0x0063BE60 | Draw_Filled_Unit_Waypoints | src/planmgr.cpp | single-use helper `Active_Waypoint_Frame` (evidence: none) | FORCING 47.9% (2220/2085) |
| 0x00639F60, 0x00639FB0 | FUN_00639F60, FUN_00639FB0 | src/planmgr.cpp | helper `Slot_Valid` used by two functions (evidence: moderate, the m85 RA2 tree's Planning_Valid_House in the same two) | FORCING (FUN_00637270 by declaration weight) |
| 0x006547C0 | RadarClass::Compute_Background | src/radar.cpp | single-use helper `Radar_Pixel_Bounds` (evidence: none) | FORCING 99.6% (1746/1746) |
| 0x006691E0, 0x0066D530 | RulesClass::Audio_Visual_Rules, RulesClass::General | src/rules.cpp | single-use helper `Sound_From_Name` (evidence: none) | FORCING 69.3%, 73.8% |
| 0x006BB9A0 | WinMain | src/startup.cpp | single-use helper `Read_Setup_Options` (evidence: none) | FORCING 67.7% (10307/10261) |
| 0x006D7560 | Tactical::Draw_Tiles | src/tactical.cpp | single-use helper `Project_Tile_Left` (evidence: none) | FORCING 54.9% (810/730) |
| 0x006D6D10 | Tactical::Draw_Overlays | src/tactical.cpp | single-use helper `Draw_Cell_Overlay_Shadow` (evidence: none) | FORCING 94.1% (1267/1232) |
| 0x006F9E50 | TechnoClass::AI | src/techno.cpp | single-use helper `Spark_Coord` (evidence: none) | FORCING 99.4% (4533/4533) |
| 0x0075CEC0 | WarheadTypeClass::WarheadTypeClass | src/warhead.cpp | single-use helper `Make_ID` (evidence: none) | FORCING 59.3% (774/752) |
| 0x0076B180 | WDTState::Create_Territories | src/wdtnet.cpp | single-use helper `Make_Territory0` (evidence: none) | FORCING 85.8% (1357/1338) |
| 0x00732280 | FUN_00732280 | src/uicmnds.cpp | single-use helper `Has_Unselected_Combatants` (evidence: none) | FORCING 44.8% (784/766) |
| 0x00646480 | Axis_To_Quat (+ Trackball) | src/quat.cpp | single-use helper `Quat_Normalize` (evidence: moderate (site)) | FORCING 36.4% (252/266) |
| 0x0042ACF0 | AStarClass::Apply_Path_Collision_Avoidance | src/astar.cpp | single-use helper `Forward_Cell` (evidence: moderate (site)) | FORCING 78.1% (895/899) |
| 0x00434CD0 | BitText::DrawText | src/bittext.cpp | single-use helper `Char_Bitmap` (evidence: none) | FORCING 77.8% (1692/1644) |
| 0x004361D0 | BuildingLightClass::AI | src/blight.cpp | single-use helper `Light_Follow_Distance` (evidence: moderate (site)) | FORCING 66.6% (1801/1827) |
| 0x00552D60 | LoadProgressManager::Draw | src/ldprgmgr.cpp | single-use helper `Upper_Case` (evidence: none) | FORCING 79.1% (5201/5010) |
| 0x00552D60 | LoadProgressManager::Draw | src/ldprgmgr.cpp | single-use helper `Coop_Brief_Rect` (evidence: moderate) | FORCING 57.2% (5153/5010), with Brief_Rect |
| 0x00552D60 | LoadProgressManager::Draw | src/ldprgmgr.cpp | single-use helper `Background_Name` (evidence: none) | SIDE-EFFECT (0x005541C0 not emitted) |
| 0x00796960 | Poke_The_Host | src/wonline.cpp | single-use helper `Current_Channel_Type` (evidence: none) | FORCING 47.5% (451/441) |
| 0x00533FD0 | Allocate_Surfaces | src/init.cpp | wrapper used several times in one function `System_Memory_Flag` (evidence: none) | FORCING 57.8% (1133/1137) |
| 0x0078F200 | FUN_0078F200 | src/wonline.cpp | wrapper used several times in one function `Wide_Squad_Name` (evidence: none) | FORCING 61.6% (968/959) |
| 0x0051B350 | InfantryClass::Tunnel_AI | src/infantry.cpp | wrapper used several times in one function `_Tube_Divisor` (evidence: none) | FORCING 83.9% (1923/1881) |
| 0x00656CB0, 0x00656DF0 | RadarClass::Radar_Activate, RadarClass::Toggle_Radar | src/radar.cpp | `RadarAnimFrame = RadarAnimFrame;` in Set_Radar_State | SIDE-EFFECT, 41.3% / 38.7% |

FORCING 52, SIDE-EFFECT 3.
