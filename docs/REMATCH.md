# Functions to re-match

These functions match only through a construct the rules do not allow: a dead local, a
statement with no effect, a constant test, an empty block, or a helper or forwarder with no
evidence that the original had it, that exists to steer the compiler. Each one needs a natural form that matches before the construct can go, and each
stays matched with the construct until then.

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
| 0x006D3470 | Tactical::Render_Fogged_Objects | src/tactical.cpp | forwarder `Fogged_Rect` (evidence: none) | FORCING 53.7% (462/483) |
| 0x0073CEC0 | UnitClass::Draw_It | src/unit.cpp | forwarder `Coord_Pixel` (evidence: moderate) | FORCING 93.3% (1417/1417) |
| 0x0079CBA0 | FUN_0079CBA0 | src/wonline.cpp | forwarder `Remove_Channel` (evidence: none) | FORCING 44.3% (691/707) |
| 0x007ABAF0 | FUN_007ABAF0 | src/wonline.cpp | forwarder `Uncache_Locale` (evidence: none) | FORCING 61.8% (604/586) |
| 0x007A3B30 | CNetUtilEventSink::OnHighscore | src/wonline.cpp | forwarder `Remove_Highscore` (evidence: none) | SIDE-EFFECT (0x007AED20 not emitted) |
| 0x0070E5A0, 0x0070E920 | TechnoClass::FUN_0070E5A0, FUN_0070E920 | src/techno.cpp | forwarder `Timer_Left` (evidence: none) | FORCING 57.7%, 59.4% |
| 0x0063BE60, 0x0063B550 | Draw_Filled_Unit_Waypoints, FUN_0063B550 | src/planmgr.cpp | forwarder `Planned_Waypoint_Frame` (evidence: none) | FORCING 57.2%, 60.6% |
| 0x00778710, 0x00778A20 | FUN_00778710, FUN_00778A20 | src/wolpersonainformation.cpp | forwarder `WOL_Int` (evidence: none) | FORCING 66.1%, 69.3% |
| 0x007A3100 | CNetUtilEventSink::OnLadderList | src/wonline.cpp | forwarder `Remove_Ladder` (evidence: none) | FORCING 35.5% (3081/2600) |
| 0x007A7EA0 | Start_Game_Now, Negotiate_Scenario_Transfer, Poke_The_Host, FUN_007A7EA0 | src/wonline.cpp | forwarder `Is_Local_Host` (evidence: none) | FORCING 56.3/50.8/47.5/45.2% |
| 0x007ABD40, 0x007ABFA0 | FUN_007ABD40, FUN_007ABFA0 | src/wonline.cpp | forwarder `Forget_Team` (evidence: none) | FORCING 35.8%, 40.2% |
| 0x005B4EE0 | ModemGuest::InitDialog | src/modemgst.cpp | forwarder `Send_Control_Message` (evidence: none) | FORCING 63.6% (2038/2058) |
| 0x00425670 | AnimClass::Flaming_Guy_AI | src/anim.cpp | single-use helper `_Flat_Distance` (evidence: moderate (site)) | FORCING 61.8% (1701/1688) |
| 0x00425670 | AnimClass::Flaming_Guy_AI | src/anim.cpp | single-use helper `_Flat_Diff` (evidence: none) | FORCING 75.3% (1671/1688) |
| 0x00441F60 | BuildingClass::AfterDestruction | src/building.cpp | single-use helper `Register_Dirty` (evidence: none) | FORCING 79.2% (683/718) |
| 0x00458E50 | BuildingClass::UpdateBunker | src/building.cpp | single-use helper `Direction_From` (evidence: none) | FORCING 65.1% (1380/1348) |
| 0x00459CA0 | BuildingClass::FUN_00459CA0 | src/building.cpp | single-use helper `_Exit_Free` (evidence: none) | FORCING 97.1% (211/211) |
| 0x00480630 | CellClass::Wall_Update | src/cell.cpp | single-use helper `Wall_Frame` (evidence: none) | FORCING 97.7% (1015/1015) |
| 0x004A9070 | DisplayClass::Passes_Shroud_Check | src/display.cpp | single-use helper `Foundation_Cell_Center` (evidence: none) | FORCING 73.0% (313/312) |
| 0x004DC340 | FootClass::FUN_004DC340 | src/foot.cpp | single-use helper `Action_Line_Rect` (evidence: none) | FORCING 43.7% (956/1043) |
| 0x004DC340 | FootClass::FUN_004DC340 | src/foot.cpp | single-use helper `Fill_Action_Rect` (evidence: none) | (holds the above) |
| 0x004D6AA0 | FootClass::Do_MISSION_GUARD_AREA | src/foot.cpp | single-use helper `Nav_Pop` (evidence: moderate) | FORCING 65.8% (1867/1732) |
| 0x004D5690 | FootClass::Approach_Target | src/foot.cpp | single-use helper `Flat_Distance` (evidence: none) | FORCING 94.8% (5125/5126) |
| 0x004FA350 | HouseClass::Begin_Production | src/house.cpp | single-use helper `Clear_Production_Flag` (evidence: none) | FORCING 61.7% (1576/1464) |
| 0x005098F0 | HouseClass::AI_Super_Weapons | src/house.cpp | single-use helper `Fire_At_Preferred_Target` (evidence: none) | FORCING 65.8% (552/552) |
| 0x005098F0 | HouseClass::AI_Super_Weapons | src/house.cpp | single-use helper `Fire_At_Defensive_Cell` (evidence: none) | FORCING 83.2% (552/552) |
| 0x0051D0D0 | InfantryClass::Scatter | src/infantry.cpp | single-use helper `Cell_Fraction` (evidence: none) | FORCING 82.8% (1562/1568) |
| 0x005200B0 | InfantryClass::Fear_AI | src/infantry.cpp | single-use helper `Reduce_Fear` (evidence: none) | FORCING 67.7% (429/428) |
| 0x005236A0 | InfantryTypeClass::InfantryTypeClass | src/infatype.cpp | single-use helper `Init_Controls` (evidence: none) | FORCING 72.0% (769/729) |
| 0x0054F790 | WWKeyboardClass::Message_Handler | src/keyboard.cpp | single-use helper `Is_Chat_Editing` (evidence: none) | FORCING 67.4% (1040/1012) |
| 0x0055DEE0 | Keyboard_Process | src/mainloop.cpp | single-use helper `Hotkey_Command` (evidence: none) | FORCING 66.2% (602/636) |
| 0x00586BF0 | MapClass::Set_WasUnderBridge_Flags | src/map.cpp | single-use helper `Bridge_Start_Cell` (evidence: none) | FORCING 74.6% (619/604) |
| 0x005A1C70 | MapGeneratorClass::Init_Regions (+ Generate_Random_Map) | src/mapgen.cpp | single-use helper `Is_Special_Map_Type` (evidence: moderate) | FORCING 55.4% (447/415) |
| 0x005958E0 | MapGeneratorClass::~MapGeneratorClass | src/mapgen.cpp | single-use helper `Reset_Cell_Data` (evidence: none) | FORCING 81.7% (763/725) |
| 0x005958E0 | MapGeneratorClass::~MapGeneratorClass | src/mapgen.cpp | single-use helper `Delete_Regions` (evidence: none) | FORCING 81.7% (763/725) |
| 0x00596300 | Map_Seed_Dialog_Proc | src/mapgen.cpp | single-use helper `Clear_Start_Bounds` (evidence: none) | FORCING 99.6% (2404/2404) |
| 0x00598960 | MapGeneratorClass::Generate_Random_Map | src/mapgen.cpp | single-use helper `Initialize_Map_Progress` (evidence: none) | FORCING 94.2% (3042/3018) |
| 0x005B82F0 | ModemHost::InitDialog | src/modemhst.cpp | single-use helper `Wide_SetText` (evidence: none) | FORCING 99.7% (2538/2538) |
| 0x005B82F0 | ModemHost::InitDialog | src/modemhst.cpp | single-use helper `Wide_AddString` (evidence: none) | FORCING 70.7% (2541/2538) |
| 0x005D5B60 | MultiplayerGameMode::MultiplayerGameMode | src/multiplayer.cpp | single-use helper `Must_Ally_Without_Allies` (evidence: none) | FORCING 59.6% (458/448) |
| 0x005D5B60 | MultiplayerGameMode::MultiplayerGameMode | src/multiplayer.cpp | single-use helper `Has_Section` (evidence: none) | FORCING 58.5% (453/448) |
| 0x005D7F20 | ??_GMultiplayerGameMode | src/multiplayer.cpp | single-use helper `Delete_Teams` (evidence: none) | FORCING 19.7% (30/170) |
| 0x005DF410 | Request_To_Join | src/netdlg2.cpp | single-use helper `Net2_Name_Is_Reserved` (evidence: none) | FORCING 84.9% (1191/1193) |
| 0x005EC3A0 | FUN_005EC3A0 | src/netshare.cpp | single-use helper `Format_Slot` (evidence: none) | FORCING 94.1% (1246/1247) |
| 0x005ED5A0 | FUN_005ED5A0 | src/netshare.cpp | single-use helper `Mode_Or_First` (evidence: none) | FORCING 62.8% (1884/1882) |
| 0x005E6230 | LBRestoreSelections | src/netshare.cpp | single-use helper `LBSelectText` (evidence: moderate) | FORCING 60.2% (672/516) |
| 0x005EA3E0 | FUN_005EA3E0 | src/netshare.cpp | single-use helper `Build_Country_String` (evidence: none) | FORCING 63.6% (1338/1277) |
| 0x005EDDE0 | FUN_005EDDE0 | src/netshare.cpp | single-use helper `Enable_Team` (evidence: none) | FORCING 73.2% (266/262) |
| 0x0061D950, 0x00602490 | OwnerDraw::TrackBarHandler (via FUN_00602490) | src/ownrdraw.cpp | single-use helper `Is_Flag_Control_E` (evidence: none) | SIDE-EFFECT 99.2% |
| 0x00636590 | PlanningTokenClass::Pop_Front | src/planmgr.cpp | single-use helper `Finish_Consumed_Step` (evidence: none) | FORCING 89.4% (577/539) |
| 0x00638CE0 | FUN_00638CE0 | src/planmgr.cpp | single-use helper `Last_Planning_Event` (evidence: none) | FORCING 63.7% (256/221) |
| 0x0063AD50 | FUN_0063AD50 | src/planmgr.cpp | single-use helper `Connect_Node_Target` (evidence: none) | FORCING 80.2% (741/756) |
| 0x0063BE60 | Draw_Filled_Unit_Waypoints | src/planmgr.cpp | single-use helper `RGB_Pixel` (evidence: none) | FORCING 43.9% (2108/2085) |
| 0x0063BE60 | Draw_Filled_Unit_Waypoints | src/planmgr.cpp | single-use helper `Waypoint_Fill_Color` (evidence: none) | FORCING 39.0% (2319/2085) |
| 0x0063BE60 | Draw_Filled_Unit_Waypoints | src/planmgr.cpp | single-use helper `Active_Waypoint_Frame` (evidence: none) | FORCING 47.9% (2220/2085) |
| 0x00639130, 0x00637270 | FUN_00639130 (+ FUN_00637270) | src/planmgr.cpp | single-use helper `Used_Count` (evidence: none) | FORCING 57.9% (205/215) |
| 0x00639130, 0x00637270 | FUN_00639130 (+ FUN_00637270) | src/planmgr.cpp | single-use helper `Slot_Valid` (evidence: none) | (inside Used_Count) |
| 0x006547C0 | RadarClass::Compute_Background | src/radar.cpp | single-use helper `Radar_Pixel_Bounds` (evidence: none) | FORCING 99.6% (1746/1746) |
| 0x006691E0, 0x0066D530 | RulesClass::Audio_Visual_Rules, RulesClass::General | src/rules.cpp | single-use helper `Sound_From_Name` (evidence: none) | FORCING 69.3%, 73.8% |
| 0x006ACEE0 | Skirmish_On_WM_COMMAND | src/skirmish.cpp | single-use helper `Skirmish_Slot_Type` (evidence: none) | FORCING 98.5% (3382/3382) |
| 0x006AE6E0 | Skirmish_On_WM_INITDIALOG | src/skirmish.cpp | single-use helper `Skirmish_Slot_Level` (evidence: none) | FORCING 78.1% (2072/2082) |
| 0x006BB9A0 | WinMain | src/startup.cpp | single-use helper `Read_Setup_Options` (evidence: none) | FORCING 67.7% (10307/10261) |
| 0x006CB560 | SuperClass::Grant | src/super.cpp | single-use helper `Begin_Charge` (evidence: none) | SIDE-EFFECT (0x006CE2C0 not emitted) |
| 0x006D6070 | Tactical::Set_Tactical_Position | src/tactical.cpp | single-use helper `World_To_View_Pixel` (evidence: none) | FORCING 50.0% (297/255) |
| 0x006D7560 | Tactical::Draw_Tiles | src/tactical.cpp | single-use helper `Project_Tile_Left` (evidence: none) | FORCING 54.9% (810/730) |
| 0x006D6D10 | Tactical::Draw_Overlays | src/tactical.cpp | single-use helper `Draw_Cell_Overlay_Shadow` (evidence: none) | FORCING 94.1% (1267/1232) |
| 0x006EFC70 | TeamClass::TMission_IRON_CURTAIN | src/team.cpp | single-use helper `_Leader_Of` (evidence: none) | FORCING 82.2% (511/482) |
| 0x006F9E50 | TechnoClass::AI | src/techno.cpp | single-use helper `Spark_Coord` (evidence: none) | FORCING 99.4% (4533/4533) |
| 0x00737430 | UnitClass::Receive_Message | src/unit.cpp | single-use helper `_Is_Loadable` (evidence: none) | FORCING 84.3% (1930/1898) |
| 0x0075CEC0 | WarheadTypeClass::WarheadTypeClass | src/warhead.cpp | single-use helper `Make_ID` (evidence: none) | FORCING 59.3% (774/752) |
| 0x0076B180 | WDTState::Create_Territories | src/wdtnet.cpp | single-use helper `Make_Territory0` (evidence: none) | FORCING 85.8% (1357/1338) |
| 0x0072F540 | FUN_0072F540 | src/txtlabel2.cpp | single-use helper `Init_Side_Shapes` (evidence: none) | FORCING 79.1% (1379/1222) |
| 0x00732280 | FUN_00732280 | src/uicmnds.cpp | single-use helper `Has_Unselected_Combatants` (evidence: none) | FORCING 44.8% (784/766) |
| 0x007586F0 | Precalculate_Normal_Lookup | src/voxlib.cpp | single-use helper `Specular_Term` (evidence: none) | FORCING 98.3% (391/391) |
| 0x00646480 | Axis_To_Quat (+ Trackball) | src/quat.cpp | single-use helper `Quat_Normalize` (evidence: moderate (site)) | FORCING 36.4% (252/266) |
| 0x0042ACF0 | AStarClass::Apply_Path_Collision_Avoidance | src/astar.cpp | single-use helper `Forward_Cell` (evidence: moderate (site)) | FORCING 78.1% (895/899) |
| 0x00434CD0 | BitText::DrawText | src/bittext.cpp | single-use helper `Char_Bitmap` (evidence: none) | FORCING 77.8% (1692/1644) |
| 0x004361D0 | BuildingLightClass::AI | src/blight.cpp | single-use helper `Light_Follow_Distance` (evidence: moderate (site)) | FORCING 66.6% (1801/1827) |
| 0x004690B0 | BulletClass::Detonate | src/bullet.cpp | single-use helper `Normalize_Dir` (evidence: none) | FORCING 86.6% (4702/4692) |
| 0x0053B780 | FUN_0053B780 | src/ion.cpp | single-use helper `Fade_556`, `Fade_565`, `Fade_555` (evidence: none) | FORCING 78.7% (838/838) |
| 0x00552D60 | LoadProgressManager::Draw | src/ldprgmgr.cpp | single-use helper `Upper_Case` (evidence: none) | FORCING 79.1% (5201/5010) |
| 0x00552D60 | LoadProgressManager::Draw | src/ldprgmgr.cpp | single-use helper `Coop_Brief_Rect` (evidence: moderate) | FORCING 57.2% (5153/5010), with Brief_Rect |
| 0x00552D60 | LoadProgressManager::Draw | src/ldprgmgr.cpp | single-use helper `Background_Name` (evidence: none) | SIDE-EFFECT (0x005541C0 not emitted) |
| 0x00552D60 | LoadProgressManager::Draw | src/ldprgmgr.cpp | single-use helper `Country_Name` (evidence: none) | SIDE-EFFECT |
| 0x00552D60 | LoadProgressManager::Draw | src/ldprgmgr.cpp | single-use helper `Country_Unit_Name` (evidence: none) | SIDE-EFFECT |
| 0x00552D60 | LoadProgressManager::Draw | src/ldprgmgr.cpp | single-use helper `Country_Brief` (evidence: none) | SIDE-EFFECT |
| 0x007A3D90 | CNetUtilEventSink::OnNewNick | src/wonline.cpp | single-use helper `Profile_For_Nick` (evidence: none) | FORCING 76.1% (732/732) |
| 0x007864C0 | FUN_007864C0 | src/wonline.cpp | single-use helper `Set_Locale_Entry` (evidence: none) | FORCING 89.5% (2395/2250) |
| 0x007864C0 | FUN_007864C0 (+ OnChannelJoin) | src/wonline.cpp | single-use helper `Apply_Locale` (evidence: none) | FORCING 89.5% |
| 0x00796960 | Poke_The_Host | src/wonline.cpp | single-use helper `Current_Channel_Type` (evidence: none) | FORCING 47.5% (451/441) |
| 0x0079DB50 | FUN_0079DB50 | src/wonline.cpp | single-use helper `Show_Name` (evidence: none) | FORCING 76.3% (1160/1162) |
| 0x007AB8E0 | FUN_007AB8E0 | src/wonline.cpp | single-use helper `Forget_Locale` (evidence: none) | FORCING 32.7% (765/527) |
| 0x00787010 | Login_WOL | src/wonline.cpp | single-use helper `Clear_Channel_Lists` (evidence: none) | FORCING 45.8% (1924/1882) |
| 0x005CB440 | UnholyAlliance::SpawnBaseUnits | src/mpunholyalliance.cpp | single-use helper `Base_Spot` (evidence: none) | FORCING 72.5% (242/242) |
| 0x004AB9B0 | DisplayClass::Mouse_Left_Release | src/display.cpp | wrapper used several times in one function `Foundation_Cell` (evidence: none) | FORCING 99.7% (2298/2298) |
| 0x00699980 | SessionClass::Read_Scenario_Descriptions | src/session.cpp | wrapper used several times in one function `Next_File` (evidence: none) | FORCING 69.5% (2186/2155) |
| 0x00533FD0 | Allocate_Surfaces | src/init.cpp | wrapper used several times in one function `System_Memory_Flag` (evidence: none) | FORCING 57.8% (1133/1137) |
| 0x005C1DC0 | MPCooperative::vt_entry_18 | src/mpcoop.cpp | wrapper used several times in one function `Set_Player_Country` (evidence: none) | FORCING 86.2% (486/475) |
| 0x0078F200 | FUN_0078F200 | src/wonline.cpp | wrapper used several times in one function `Wide_Squad_Name` (evidence: none) | FORCING 61.6% (968/959) |
| 0x0051B350 | InfantryClass::Tunnel_AI | src/infantry.cpp | wrapper used several times in one function `_Tube_Divisor` (evidence: none) | FORCING 83.9% (1923/1881) |
| 0x00656CB0, 0x00656DF0 | RadarClass::Radar_Activate, RadarClass::Toggle_Radar | src/radar.cpp | `RadarAnimFrame = RadarAnimFrame;` in Set_Radar_State | SIDE-EFFECT, 41.3% / 38.7% |
| 0x00793710 | Get_Port_Blitz_Port_Number | src/wonline.cpp | empty `if (port_spread == 1) { }` heading the chain | FORCING, 76.5% |

FORCING 96, SIDE-EFFECT 8.
