// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "skirmish.h"
#include "_rules.h"
#include "globals.h"
#include "houstype.h"
#include "init.h"
#include "multiplayer.h"
#include "netshare.h"
#include "tiprequest.h"
#include "rules.h"
#include "session.h"
#include "windlg.h"

#include <math.h>
#include <windows.h>
#undef LoadString
#include <stddef.h>
#include "stringtable.h"
#include "geometry.h"

void __fastcall WideToCharString(char * dest, wchar_t const * src, int count);

// SYNTHETIC: GAMEMD 0x006AC950 SYMBOL
// _$E18

// SYNTHETIC: GAMEMD 0x006AC970 SYMBOL
// _$E22
// SYNTHETIC: GAMEMD 0x006AC9A0 SYMBOL
// _$E25
// SYNTHETIC: GAMEMD 0x006AC9C0 SYMBOL
// _$E28
// SYNTHETIC: GAMEMD 0x006AC9E0 SYMBOL
// _$E31
// SYNTHETIC: GAMEMD 0x006ACA00 SYMBOL
// _$E34
// SYNTHETIC: GAMEMD 0x006ACA20 SYMBOL
// _$E37
// SYNTHETIC: GAMEMD 0x006ACA40 SYMBOL
// _$E40
// SYNTHETIC: GAMEMD 0x006ACA80 SYMBOL
// _$E43
// SYNTHETIC: GAMEMD 0x006ACAB0 SYMBOL
// _$E46
// SYNTHETIC: GAMEMD 0x006ACAE0 SYMBOL
// _$E49
// SYNTHETIC: GAMEMD 0x006ACB10 SYMBOL
// _$E52
// SYNTHETIC: GAMEMD 0x006ACB20 SYMBOL
// _$E55

HWND SkirmishDialog;

int __fastcall FUN_004E3320(int index);
int __fastcall FUN_004E37D0(int index);
int __fastcall FUN_004E41D0(int index);
int __fastcall FUN_004E4E60(int index);
int __fastcall FUN_004E5940(int index);
void __fastcall FUN_004E3F70(HWND dialog, int id, int value);
void __fastcall FUN_004E49A0(HWND dialog, int id, int value);
void __fastcall Select_Start_Combo(HWND dialog, int id, int value);
void __fastcall FUN_004E5ED0(HWND dialog, int id, int value);
void __fastcall FUN_006ADF00(HWND dialog, int first, int count);
void __fastcall FUN_006AE080(HWND dialog, int first);

// SYNTHETIC: GAMEMD 0x006ACB40 SYMBOL
// _$E58

// FUNCTION: GAMEMD 0x006ACB60
int __fastcall AI_Combo_ID(int slot)
{
	if (slot == 0) return 0x50b;
	if (slot == 1) return 0x50e;
	if (slot == 2) return 0x516;
	if (slot == 3) return 0x51a;
	if (slot == 4) return 0x51b;
	if (slot == 5) return 0x51c;
	if (slot == 6) return 0x51d;
	return -1;
}

// FUNCTION: GAMEMD 0x006ACBC0
int __fastcall AI_Combo_Index(int id)
{
	if (id == 0x50b) return 0;
	if (id == 0x50e) return 1;
	if (id == 0x516) return 2;
	if (id == 0x51a) return 3;
	if (id == 0x51b) return 4;
	if (id == 0x51c) return 5;
	if (id == 0x51d) return 6;
	return -1;
}

// FUNCTION: GAMEMD 0x006ACC20
wchar_t const * __fastcall AI_Difficulty_Name(int level)
{
	if (level == -1) return StringTable::LoadString("STT:PlayerNone", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x87);
	if (level == 2) return StringTable::LoadString("STT:PlayerDumbAI", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x89);
	if (level == 1) return StringTable::LoadString("STT:PlayerSmartAI", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x8b);
	if (level == 0) return StringTable::LoadString("STT:PlayerGeniusAI", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x8d);
	return NULL;
}

// FUNCTION: GAMEMD 0x006ACCA0
bool __fastcall Skirmish_Has_Computer_After(int first)
{
	HWND dialog = SkirmishDialog;
	int i = first;
	if (i < 8) {
		do {
			int id = AI_Combo_ID(i - 1);
			int sel = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
			int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, sel, 0);
			if (data == 0 || data == 1 || data == 2) {
				return true;
			}
			i++;
		} while (i < 8);
	}
	return false;
}

// FUNCTION: GAMEMD 0x006ACD60
void __fastcall FUN_006ACD60(HWND dialog)
{
	if (dialog == NULL) {
		dialog = WS_Find_Dialog(0x102);
	}
	bool flag = false;
	if (Session.MPGameMode != NULL) {
		flag = Session.MPGameMode->AlliesAllowed;
	}
	HWND item = GetDlgItem(dialog, 0x76d);
	if (item != NULL) {
		if (flag) {
			EnableWindow(item, TRUE);
		} else {
			EnableWindow(item, FALSE);
		}
		for (int i = 1; i < 8; i++) {
			int id = AI_Combo_ID(i - 1);
			int sel = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
			int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, sel, 0);
			int team = FUN_004E5940(i);
			if (team >= 0) {
				HWND teamItem = GetDlgItem(dialog, team);
				if (teamItem != NULL) {
					if (data == -1) {
						EnableWindow(teamItem, FALSE);
					} else if (!flag) {
						EnableWindow(teamItem, FALSE);
					} else {
						EnableWindow(teamItem, TRUE);
					}
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006ACE80
void __fastcall FUN_006ACE80(HWND dialog, int first)
{
	if (dialog != NULL && Session.MPGameMode != NULL) {
		int begin = 1;
		int end = 8;
		if (first > 0 && first < end) {
			begin = first;
			end = first + 1;
		}
		for (int i = begin; i < end; i++) {
			int team = FUN_004E5940(i);
			if (Session.MPGameMode != NULL && Session.MPGameMode->AlliesAllowed) {
				FUN_004E5ED0(dialog, team, 3);
			} else {
				FUN_004E5ED0(dialog, team, -2);
			}
		}
	}
}

#include "goptions.h"
#include "msgbox.h"
#include "scenario.h"

#include <stdio.h>


MultiplayerGameMode * First_Game_Mode(void);
void __fastcall FUN_006ADC20(HWND dialog, int id);
void __fastcall FUN_006ADDF0(HWND dialog, int from, int to);
int __fastcall FUN_004E3830(int id);
void __fastcall FUN_004E3690(HWND dialog, int side);
void __fastcall FUN_004E4C20(HWND dialog, int id);
void __fastcall Start_Combo_Changed(HWND dialog, int id);
int __fastcall FUN_004E4170(HWND dialog, int id, int index);
int __fastcall FUN_004E4E20(HWND dialog, int id, int index);
int __fastcall FUN_004E5900(HWND dialog, int id, int index);
int __fastcall FUN_004E6030(HWND dialog, int id, int index);
void __fastcall FUN_004E4FC0(int count);
void __fastcall FUN_004E5310(HWND dialog);
void __fastcall FUN_004E5D60(HWND dialog);
void __fastcall FUN_005E2EF0(HWND dialog, MultiplayerGameMode * mode);
void __fastcall Set_Skirmish_Dialog_Text(HWND dialog);
bool FUN_00608070(HWND dialog);

inline int Skirmish_Spot_Limit(int count)
{
	if (Session.MPGameMode->vt_entry_04() && Scen->NumCoopHumanStartSpots <= count) {
		return(Scen->NumCoopHumanStartSpots);
	}
	return(count);
}

// FUNCTION: GAMEMD 0x006ACEE0
void __fastcall Skirmish_On_WM_COMMAND(HWND window, int id, LPARAM lparam, int code)
{
	int * rc = (int *)GetWindowLong(window, DWL_USER);
	wchar_t buffer[256];
	wchar_t name[20];
	HWND handle;
	int i;

	switch (id) {
		case 0x50b: case 0x50e: case 0x516: case 0x51a: case 0x51b: case 0x51c: case 0x51d:
			FUN_006ADC20(window, id);
			FUN_006ACD60(NULL);
			break;

		case 0x617:
		case 0x5c0: {
			if (code != 0) {
				break;
			}
			if (id == 0x617) {
				EnableWindow(GetDlgItem(window, 0x617), FALSE);
			}
			int waypoints = RandomMapWaypointCount(Session.Options.ScenarioIndex);
			int computers = 0;
			for (i = 0; i < 7; i++) {
				int combo = AI_Combo_ID(i);
				int sel = SendDlgItemMessage(window, combo, CB_GETCURSEL, 0, 0);
				int data = SendDlgItemMessage(window, combo, CB_GETITEMDATA, sel, 0);
				if (data == 0 || data == 1 || data == 2) {
					computers++;
				}
			}
			int players = computers + 1;
			Session.Options.AIPlayers = computers;

			if (id == 0x617) {
				if (waypoints < players) {
					swprintf(buffer, StringTable::LoadString("TXT_SCENARIO_TOO_SMALL", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x437), waypoints);
					WWMessageBox().Process(buffer, StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x438), NULL, NULL);
					EnableWindow(GetDlgItem(window, 0x617), TRUE);
					return;
				}
				if (players <= 1) {
					swprintf(buffer, StringTable::LoadString("TXT_NEED_AT_LEAST_TWO_PLAYERS", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x43f), waypoints);
					WWMessageBox().Process(buffer, StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x440), NULL, NULL);
					EnableWindow(GetDlgItem(window, 0x617), TRUE);
					return;
				}
				if (FUN_004E6030(window, 0x76d, -1) >= 0) {
					for (i = 0; i < 7; i++) {
						int combo = AI_Combo_ID(i);
						int sel = SendDlgItemMessage(window, combo, CB_GETCURSEL, 0, 0);
						int data = SendDlgItemMessage(window, combo, CB_GETITEMDATA, sel, 0);
						if (data == 0 || data == 1 || data == 2) {
							int team = FUN_004E6030(window, FUN_004E5940(i + 1), -1);
							if (FUN_004E6030(window, 0x76d, -1) != team) {
								goto allied;
							}
						}
					}
					swprintf(buffer, StringTable::LoadString("TXT_CANNOT_ALLY", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x457), waypoints);
					WWMessageBox().Process(buffer, StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x458), NULL, NULL);
					EnableWindow(GetDlgItem(window, 0x617), TRUE);
					return;
				}
			}
allied:
			MultiplayerGameMode * mode = Session.MPGameMode;
			WideWstring message;
			if (!mode->vt_entry_14(&message)) {
				if (id == 0x617) {
					WWMessageBox().Process(message.get(), StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x469), NULL, NULL);
					EnableWindow(GetDlgItem(window, 0x617), TRUE);
					return;
				}
				First_Game_Mode();
			}

			Session.Skirmish.MPGameMode = Session.Options.MPModeIndex;
			Session.Skirmish.ScenIndex = Session.Options.ScenarioIndex;
			if (Session.Skirmish.ScenIndex >= Session.Scenarios.Count()) {
				Session.Skirmish.ScenIndex = 0;
			}

			handle = GetDlgItem(window, 0x6a0);
			SendMessage(handle, 0x4b3, 20, (LPARAM)name);
			::WideToCharString(Session.Handle, name, -1);
			int side = FUN_004E4170(window, 0x6a1, -1);
			Session.Set_Side(side, true);

			for (i = 0; i < 7; i++) {
				int slot = i + 1;
				int combo = AI_Combo_ID(i);
				int country = FUN_004E37D0(slot);
				int color = FUN_004E41D0(slot);
				int start = FUN_004E4E60(slot);
				int team = FUN_004E5940(slot);
				int sel = SendDlgItemMessage(window, combo, CB_GETCURSEL, 0, 0);
				int data = SendDlgItemMessage(window, combo, CB_GETITEMDATA, sel, 0);
				if (data == 0 || data == 1 || data == 2) {
					sel = SendDlgItemMessage(window, combo, CB_GETCURSEL, 0, 0);
					Session.Options.AISlots.Difficulties[slot] = SendDlgItemMessage(window, combo, CB_GETITEMDATA, sel, 0);
					Session.Options.AISlots.Countries[slot] = FUN_004E4170(window, country, -1);
					Session.Options.AISlots.Colors[slot] = FUN_004E4E20(window, color, -1);
					Session.Options.AISlots.Starts[slot] = FUN_004E5900(window, start, -1);
					Session.Options.AISlots.Allies[slot] = FUN_004E6030(window, team, -1);
				}
			}

			for (i = 1; i < 8; i++) {
				int combo = AI_Combo_ID(i - 1);
				int country = FUN_004E37D0(i);
				int color = FUN_004E41D0(i);
				int sel = SendDlgItemMessage(window, combo, CB_GETCURSEL, 0, 0);
				int data = SendDlgItemMessage(window, combo, CB_GETITEMDATA, sel, 0);
				int side = FUN_004E4170(window, country, -1);
				int colour = FUN_004E4E20(window, color, -1);
				int type;
				if (data == -1) {
					type = 1;
				} else if (data == 0) {
					type = 4;
				} else if (data == 1) {
					type = 5;
				} else if (data == 2) {
					type = 6;
				} else {
					type = 0;
				}
				Session.Skirmish.SlotData[i][0] = type;
				Session.Skirmish.SlotData[i][1] = side;
				Session.Skirmish.SlotData[i][2] = colour;
			}

			int color = FUN_004E4E20(window, 0x6a2, -1);
			int start = FUN_004E5900(window, 0x6a3, -1);
			int team = FUN_004E6030(window, 0x76d, -1);
			Session.Set_Color(color, true);
			Session.Start = start;
			Session.Team = team;

			NodeNameType * who = new NodeNameType;
			if (who) {
				wcscpy(who->Name, Narrow_To_Wide(Session.Handle));
				who->Slot.Country = Session.House;
				who->Slot.ColorIdx = Session.PrefColor;
				who->Slot.Start = Session.Start;
				who->Slot.Team = Session.Team;
				who->Slot.Time = -1;
				Session.Players.Add(who);
			}
			Session.Assign_Random_Choices();

			handle = GetDlgItem(window, 0x529);
			if (handle) {
				Session.Options.GameSpeed = 6 - SendMessage(handle, 0x400, 0, 0);
				Options.GameSpeed = Session.Options.GameSpeed;
			}
			handle = GetDlgItem(window, 0x511);
			if (handle) Session.Options.Credits = SendMessage(handle, 0x400, 0, 0);
			handle = GetDlgItem(window, 0x50c);
			if (handle) Session.Options.UnitCount = SendMessage(handle, 0x400, 0, 0);
			Session.Skirmish.GameSpeed = Session.Options.GameSpeed;
			Session.Skirmish.Credits = Session.Options.Credits;
			Session.Skirmish.UnitCount = Session.Options.UnitCount;

			handle = GetDlgItem(window, 0x54e);
			if (handle) Session.Options.ShortGame = SendMessage(handle, BM_GETCHECK, 0, 0) == BST_CHECKED;
			handle = GetDlgItem(window, 0x69a);
			if (handle) Session.Options.SWAllowed = SendMessage(handle, BM_GETCHECK, 0, 0) == BST_CHECKED;
			handle = GetDlgItem(window, 0x69d);
			if (handle) Session.Options.BuildOffAlly = SendMessage(handle, BM_GETCHECK, 0, 0) == BST_CHECKED;
			handle = GetDlgItem(window, 0x693);
			if (handle) Session.Options.MCVRedeploy = SendMessage(handle, BM_GETCHECK, 0, 0) == BST_CHECKED;
			handle = GetDlgItem(window, 0x696);
			if (handle) Session.Options.Goodies = SendMessage(handle, BM_GETCHECK, 0, 0) == BST_CHECKED;
			Session.Skirmish.ShortGame = Session.Options.ShortGame;
			Session.Skirmish.SuperWeaponsAllowed = Session.Options.SWAllowed;
			Session.Skirmish.BuildOffAlly = Session.Options.BuildOffAlly;
			Session.Skirmish.MCVRepacks = Session.Options.MCVRedeploy;
			Session.Skirmish.CratesAppear = Session.Options.Goodies;
			Session.Options.FogOfWar = false;
			Session.Options.BridgeDestruction = true;
			Session.Options.HarvTruce = false;
			Session.Options.CrapEngineers = false;

			if (MultiplayerMapPreview) {
				delete MultiplayerMapPreview;
				MultiplayerMapPreview = NULL;
			}
			*rc = id;
			break;
		}

		case 0x5aa: {
			int old_scen = Session.Options.ScenarioIndex;
			int old_mode = Session.Options.MPModeIndex;
			strcpy((char *)buffer, Session.ScenarioFileName);
			wcscpy(buffer, Session.Options.ScenarioDescription);
			FUN_00608070(window);
			ShowWindow(window, SW_HIDE);
			if (Scenario_Dialog(MainWindow) == IDCANCEL) {
				Session.Options.MPModeIndex = old_mode;
				Session.Options.ScenarioIndex = old_scen;
				Set_Scenario_Info_From_Index(old_scen);
				Update_Network_Dialog_Preview(window);
				ShowWindow(window, SW_SHOW);
				if (Session.Scenarios[Session.Options.ScenarioIndex]->Is_Random_Map()) {
					delete MultiplayerMapPreview;
					MultiplayerMapPreview = new MapPreviewClass;
					MultiplayerMapPreview->Read_PCX_Preview("RandMap.img");
					if (MultiplayerMapPreview->Get_Preview_Surface() == NULL) {
						Update_Network_Dialog_Preview(window);
					}
					InvalidateRect(window, NULL, FALSE);
				} else {
					Update_Network_Dialog_Preview(window);
				}
				InvalidateRect(window, NULL, FALSE);
			} else {
				FUN_004E4FC0(Skirmish_Spot_Limit(RandomMapWaypointCount(Session.Options.ScenarioIndex)));
				FUN_004E5310(window);
				FUN_004E5D60(window);
				FUN_006ADDF0(window, old_scen, Session.Options.ScenarioIndex);
				ShowWindow(window, SW_SHOW);
				if (Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex)) {
					FUN_005E2EF0(window, MultiplayerGameMode::Get(Session.Options.MPModeIndex));
					Set_Skirmish_Dialog_Text(window);
					FUN_006ACD60(NULL);
					if (Session.Scenarios[Session.Options.ScenarioIndex]->Is_Random_Map()) {
						if (MultiplayerMapPreview != NULL) {
							delete MultiplayerMapPreview;
							MultiplayerMapPreview = new MapPreviewClass;
							MultiplayerMapPreview->Read_PCX_Preview("RandMap.img");
						}
						if (MultiplayerMapPreview->Get_Preview_Surface() == NULL) {
							Update_Network_Dialog_Preview(window);
						}
						InvalidateRect(window, NULL, FALSE);
					} else {
						Update_Network_Dialog_Preview(window);
					}
				} else {
					Session.Options.ScenarioIndex = old_scen;
					Session.Options.MPModeIndex = old_mode;
				}
			}
			break;
		}

		case 0x510: case 0x513: case 0x514:
		case 0x51e: case 0x51f: case 0x520: case 0x521:
		case 0x6a1:
			FUN_004E3690(window, FUN_004E3830(id));
			break;

		case 0x522: case 0x523: case 0x524: case 0x525: case 0x526: case 0x527: case 0x528:
		case 0x6a2:
			if (code == 1) {
				FUN_004E4C20(window, id);
			}
			break;

		case 0x6a3: case 0x6a4: case 0x6a5: case 0x6a6: case 0x6a7: case 0x6a8:
		case 0x6aa: case 0x6ab:
			if (code == 1) {
				Start_Combo_Changed(window, id);
			}
			break;
	}
}

// FUNCTION: GAMEMD 0x006ADC20
void __fastcall FUN_006ADC20(HWND dialog, int id)
{
	int slot = AI_Combo_Index(id) + 1;
	int color = FUN_004E41D0(slot);
	int country = FUN_004E37D0(slot);
	int start = FUN_004E4E60(slot);
	int team = FUN_004E5940(slot);

	FUN_006ACE80(dialog, slot);

	int sel = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
	int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, sel, 0);
	bool enable = (data == 0 || data == 1 || data == 2);
	if (!enable) {
		FUN_004E49A0(dialog, color, -2);
		FUN_004E3F70(dialog, country, -2);
		Select_Start_Combo(dialog, start, -2);
	}

	HWND colorItem = GetDlgItem(dialog, color);
	HWND countryItem = GetDlgItem(dialog, country);
	HWND startItem = GetDlgItem(dialog, start);
	HWND teamItem = GetDlgItem(dialog, team);
	EnableWindow(colorItem, enable);
	EnableWindow(countryItem, enable);
	EnableWindow(startItem, enable);
	EnableWindow(teamItem, enable);
}

// FUNCTION: GAMEMD 0x006ADDF0
void __fastcall FUN_006ADDF0(HWND dialog, int from, int to)
{
	int fromCount;
	if (from == -1) {
		fromCount = 8;
	} else {
		fromCount = RandomMapWaypointCount(from);
	}
	int toCount = RandomMapWaypointCount(to);
	int delta = toCount - fromCount;

	if (from >= 0 && to >= 0 && from < Session.Scenarios.Count() && to < Session.Scenarios.Count()) {
		bool fromRandom = Session.Scenarios[from]->Is_Random_Map();
		bool toRandom = Session.Scenarios[to]->Is_Random_Map();
		if (fromRandom && toRandom) {
			FUN_006AE080(dialog, 1);
			FUN_006ADF00(dialog, 1, toCount - 1);
		}
	}

	if (delta > 0) {
		FUN_006ADF00(dialog, fromCount, delta);
	} else if (delta < 0) {
		FUN_006AE080(dialog, toCount);
	}

	FUN_006ACE80(dialog, 0);
}

// FUNCTION: GAMEMD 0x006ADF00
void __fastcall FUN_006ADF00(HWND dialog, int first, int count)
{
	int end = first + count;
	for (int i = first; i < end; i++) {
		int id = AI_Combo_ID(i - 1);
		int country = FUN_004E3320(i);
		int color = FUN_004E41D0(i);
		int start = FUN_004E37D0(i);
		int team = FUN_004E4E60(i);
		int flag = FUN_004E5940(i);
		HWND hId = GetDlgItem(dialog, id);
		HWND hCountry = GetDlgItem(dialog, country);
		HWND hColor = GetDlgItem(dialog, color);
		HWND hStart = GetDlgItem(dialog, start);
		HWND hTeam = GetDlgItem(dialog, team);
		HWND hFlag = GetDlgItem(dialog, flag);
		ShowWindow(hId, SW_SHOW);
		ShowWindow(hCountry, SW_SHOW);
		ShowWindow(hColor, SW_SHOW);
		ShowWindow(hStart, SW_SHOW);
		ShowWindow(hTeam, SW_SHOW);
		ShowWindow(hFlag, SW_SHOW);
		FUN_006ADC20(dialog, id);
	}
}

// FUNCTION: GAMEMD 0x006AE080
void __fastcall FUN_006AE080(HWND dialog, int first)
{
	int i;
	for (i = first; i < 8; i++) {
		int id = AI_Combo_ID(i - 1);
		int count = SendDlgItemMessage(dialog, id, CB_GETCOUNT, 0, 0);
		for (int k = 0; k < count; k++) {
			if (SendDlgItemMessage(dialog, id, CB_GETITEMDATA, k, 0) == -1) {
				SendDlgItemMessage(dialog, id, CB_SETCURSEL, k, 0);
				break;
			}
		}
		FUN_006ADC20(dialog, id);
	}
	for (i = first; i < 8; i++) {
		int id = AI_Combo_ID(i - 1);
		int a = FUN_004E3320(i);
		int b = FUN_004E37D0(i);
		int c = FUN_004E41D0(i);
		int d = FUN_004E4E60(i);
		int e = FUN_004E5940(i);
		HWND hId = GetDlgItem(dialog, id);
		HWND hA = GetDlgItem(dialog, a);
		HWND hB = GetDlgItem(dialog, b);
		HWND hC = GetDlgItem(dialog, c);
		HWND hD = GetDlgItem(dialog, d);
		HWND hE = GetDlgItem(dialog, e);
		ShowWindow(hId, SW_HIDE);
		ShowWindow(hA, SW_HIDE);
		ShowWindow(hB, SW_HIDE);
		ShowWindow(hC, SW_HIDE);
		ShowWindow(hD, SW_HIDE);
		ShowWindow(hE, SW_HIDE);
	}
}

class Surface;

BOOL CALLBACK Skirmish_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
void Load_Coop_Game_Setup_Art(void);
void Free_Coop_Game_Setup_Art(void);
void __fastcall Darken_Surface(Surface * surface, bool flag);

namespace OwnerDraw { void Display_Dialog(HWND window); }
namespace UI {
	HWND __fastcall BeginDialog(int resource, DLGPROC proc, int param);
	void __fastcall EndDialog(HWND window);
	bool Updated(void);
}

// FUNCTION: GAMEMD 0x006AE2C0
bool Skirmish_Mode_Dialog(void)
{
	int result = -1;

	Rule->Do_HouseTypes(*RuleINI);
	Rule->Do_Sides(*RuleINI);
	for (int i = 0; i < HouseTypes.Count(); i++) {
		HouseTypes[i]->Read_INI(*RuleINI);
	}

	Load_Coop_Game_Setup_Art();

	HWND dialog = UI::BeginDialog(0x102, Skirmish_Dialog_Proc, 0);
	if (dialog) {
		SkirmishDialog = dialog;
		SetWindowLong(dialog, DWL_USER, (LONG)&result);
		OwnerDraw::Display_Dialog(dialog);
		while (result != 0x617 && result != 0x5c0) {
			if (UI::Updated() == 1) {
				break;
			}
			Title_Screen_Restore(false);
		}
		UI::EndDialog(dialog);
		SkirmishDialog = NULL;
	}

	if (MultiplayerMapPreview != NULL) {
		delete MultiplayerMapPreview;
		MultiplayerMapPreview = NULL;
	}

	Free_Coop_Game_Setup_Art();
	Session.Write_MultiPlayer_Settings();

	if (result == 0x5c0) {
		Darken_Surface(NULL, true);
	}

	if (result == 0x617) return true;
	return false;
}

namespace UI {
	int __fastcall StandardWndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
}

void __fastcall Skirmish_On_WM_COMMAND(HWND window, int id, LPARAM lparam, int code);
int __fastcall Skirmish_On_WM_INITDIALOG(HWND window, WPARAM wparam, LPARAM lparam);
char FUN_006067A0(HWND dialog);
int __fastcall FUN_004E3830(int id);
int __fastcall FUN_004E4230(int id);
int __fastcall FUN_004E4EC0(int id);
int __fastcall FUN_004E5900(HWND dialog, int id, int index);
int __fastcall FUN_004E4170(HWND dialog, int id, int index);
int __fastcall FUN_004E4E20(HWND dialog, int id, int index);
wchar_t const * __fastcall FUN_004E4F30(int slot);
wchar_t const * __fastcall Side_Name(int side);
wchar_t const * __fastcall FUN_004E42A0(int color);

// FUNCTION: GAMEMD 0x006AE3F0
BOOL CALLBACK Skirmish_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	BOOL result = UI::StandardWndProc(window, message, wparam, lparam);
	if (result) {
		return result;
	}

	switch (message) {
		case WM_COMMAND:
			Skirmish_On_WM_COMMAND(window, LOWORD(wparam), lparam, HIWORD(wparam));
			return TRUE;

		case WM_PAINT:
			if (MultiplayerMapPreview) {
				if (!FUN_006067A0(GetDlgItem(window, 0x468))) {
					MultiplayerMapPreview->Blit_Preview(window);
				}
			}
			ValidateRect(window, NULL);
			return FALSE;

		case 0x497:
			return Skirmish_On_WM_INITDIALOG(window, wparam, lparam);

		case 0x4e9: {
			TooltipRequest *request = (TooltipRequest *)lparam;
			request->Text = (wchar_t const *)NULL;
			if (request->Window && request->Index != -1) {
				int id = GetDlgCtrlID(request->Window);
				if (id == 0x50b || id == 0x50e || id == 0x516 || id == 0x51a || id == 0x51b || id == 0x51c || id == 0x51d) {
					int level = request->Index;
					if (level == -1) {
						level = SendDlgItemMessage(window, id, CB_GETCURSEL, 0, 0);
					}
					level = SendDlgItemMessage(window, id, CB_GETITEMDATA, level, 0);
					wchar_t const * text;
					if (level == -1) {
						text = StringTable::LoadString("STT:PlayerNone", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x87);
					} else if (level == 2) {
						text = StringTable::LoadString("STT:PlayerDumbAI", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x89);
					} else if (level == 1) {
						text = StringTable::LoadString("STT:PlayerSmartAI", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x8b);
					} else if (level == 0) {
						text = StringTable::LoadString("STT:PlayerGeniusAI", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x8d);
					} else {
						text = NULL;
					}
					request->Text = text;
				} else if (FUN_004E3830(id) == -1) {
					if (FUN_004E4230(id) == -1) {
						if (FUN_004E4EC0(id) != -1) {
							request->Text = FUN_004E4F30(FUN_004E5900(window, id, request->Index));
						}
					} else {
						request->Text = FUN_004E42A0(FUN_004E4E20(window, id, request->Index));
					}
				} else {
					int side = FUN_004E4170(window, id, request->Index);
					if (side != -1) {
						request->Text = Side_Name(side);
					}
				}
			}
			return TRUE;
		}
	}
	return FALSE;
}

MultiplayerGameMode * First_Game_Mode(void);
int Game_Mode_Total(void);
MultiplayerGameMode * Get_Current_Game_Mode(void);
void Clear_Vector(DynamicVectorClass<NodeNameType *> * vector);
void Fill_Side_Combos(HWND dialog);
void Init_Color_Entries(void);
void __fastcall FUN_004E4820(HWND dialog);
void FUN_004E4F50(void);
void __fastcall FUN_004E5310(HWND dialog);
void FUN_004E5AC0(void);
void __fastcall FUN_004E5D60(HWND dialog);
void __fastcall Select_Player_Side(HWND dialog, int side);
void __fastcall Select_Player_Color(HWND dialog, int side);
void __fastcall FUN_004E53D0(HWND dialog, int slot);
void __fastcall FUN_004E5E20(HWND dialog, int slot);
void __fastcall FUN_004E4FC0(int count);
void __fastcall FUN_005E2EF0(HWND dialog, MultiplayerGameMode * mode);
void __fastcall Set_Skirmish_Dialog_Text(HWND dialog);
void FUN_0058BB30(void);

// FUNCTION: GAMEMD 0x006AE6E0
int __fastcall Skirmish_On_WM_INITDIALOG(HWND window, WPARAM wparam, LPARAM lparam)
{
	Session.Options.FUN_0069B540();

	HWND handle = GetDlgItem(window, 0x6a0);
	if (handle) {
		SendMessage(handle, EM_LIMITTEXT, 0x13, 0);
		SendMessage(handle, 0x4b2, 0, (LPARAM)Narrow_To_Wide(Session.Handle));
		SendMessage(handle, 0x4d1, 1, 0);
	}

	for (int slot = 0; slot < 7; slot++) {
		HWND combo = GetDlgItem(window, AI_Combo_ID(slot));
		SendMessage(combo, CB_RESETCONTENT, 0, 0);
		int index;
		index = SendMessage(combo, 0x4c2, 0, (LPARAM)StringTable::LoadString("GUI:None", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0x9e));
		SendMessage(combo, CB_SETITEMDATA, index, -1);
		index = SendMessage(combo, 0x4c2, 0, (LPARAM)StringTable::LoadString("GUI:AIEasy", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0xa1));
		SendMessage(combo, CB_SETITEMDATA, index, 2);
		index = SendMessage(combo, 0x4c2, 0, (LPARAM)StringTable::LoadString("GUI:AINormal", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0xa4));
		SendMessage(combo, CB_SETITEMDATA, index, 1);
		index = SendMessage(combo, 0x4c2, 0, (LPARAM)StringTable::LoadString("GUI:AIHard", NULL, "D:\\ra2mdpost\\Skirmish.cpp", 0xa7));
		SendMessage(combo, CB_SETITEMDATA, index, 0);
		SendMessage(combo, CB_SETCURSEL, 0, 0);
	}

	Fill_Side_Combos(window);
	Init_Color_Entries();
	FUN_004E4820(window);
	FUN_004E4F50();
	FUN_004E5310(window);
	FUN_004E5AC0();
	FUN_004E5D60(window);
	Select_Player_Side(window, 0);
	Select_Player_Color(window, 0);
	FUN_004E53D0(window, 0);
	FUN_004E5E20(window, 0);

	for (int i = 1; i < 8; i++) {
		int id = AI_Combo_ID(i - 1);
		int type = Session.Skirmish.SlotData[i][0];
		int level;
		if (type == 1) {
			level = -1;
		} else if (type == 4) {
			level = 0;
		} else if (type == 5) {
			level = 1;
		} else if (type == 6) {
			level = 2;
		} else {
			level = -1;
		}
		int count = SendDlgItemMessage(window, id, CB_GETCOUNT, 0, 0);
		for (int k = 0; k < count; k++) {
			if (SendDlgItemMessage(window, id, CB_GETITEMDATA, k, 0) == level) {
				SendDlgItemMessage(window, id, CB_SETCURSEL, k, 0);
				break;
			}
		}
		int country = FUN_004E37D0(i);
		int color = FUN_004E41D0(i);
		int start = FUN_004E4E60(i);
		int team = FUN_004E5940(i);
		if (level == -1) {
			FUN_004E3F70(window, country, -2);
			FUN_004E49A0(window, color, -2);
			Select_Start_Combo(window, start, -2);
			FUN_004E5ED0(window, team, -2);
			HWND countryItem = GetDlgItem(window, country);
			HWND colorItem = GetDlgItem(window, color);
			HWND startItem = GetDlgItem(window, start);
			HWND teamItem = GetDlgItem(window, team);
			EnableWindow(countryItem, FALSE);
			EnableWindow(colorItem, FALSE);
			EnableWindow(startItem, FALSE);
			EnableWindow(teamItem, FALSE);
		} else {
			FUN_004E3F70(window, country, Session.Skirmish.SlotData[i][1]);
			FUN_004E49A0(window, color, Session.Skirmish.SlotData[i][2]);
		}
	}

	if (Session.Skirmish.MPGameMode <= 0 || Session.Skirmish.MPGameMode > Game_Mode_Total()) {
		Session.Skirmish.MPGameMode = First_Game_Mode()->MPModeIndex;
	}
	Session.Options.MPModeIndex = Session.Skirmish.MPGameMode;

	MultiplayerGameMode * mode = Get_Current_Game_Mode();
	Session.Skirmish.MPGameMode = mode->MPModeIndex;
	Session.Options.MPModeIndex = mode->MPModeIndex;
	FUN_004E5AC0();
	FUN_004E5D60(window);
	FUN_004E5E20(window, 0);

	if (Session.Skirmish.ScenIndex < 0 || Session.Skirmish.ScenIndex >= Session.Scenarios.Count()) {
		Session.Skirmish.ScenIndex = 0;
	}
	Session.Options.ScenarioIndex = Set_Scenario_Info_From_Index(Session.Skirmish.ScenIndex) ? Session.Skirmish.ScenIndex : 0;

	MultiMission * map = Session.Scenarios[Session.Options.ScenarioIndex];
	if (!mode->IsMapAllowed(map)) {
		int index = mode->FirstValidMapIndex();
		if (index == -1) {
			mode = First_Game_Mode();
			Session.Skirmish.MPGameMode = mode->MPModeIndex;
			Session.Options.MPModeIndex = mode->MPModeIndex;
			index = mode->FirstValidMapIndex();
		}
		map = Session.Scenarios[index];
		Session.Skirmish.ScenIndex = index;
		Session.Options.ScenarioIndex = index;
		strcpy(Session.ScenarioFileName, map->Get_Filename());
	}

	Session.MPGameMode = mode;
	FUN_004E4FC0(Skirmish_Spot_Limit(RandomMapWaypointCount(Session.Options.ScenarioIndex)));
	FUN_004E5310(window);
	FUN_004E5D60(window);
	FUN_006ACE80(window, 0);
	FUN_006ADDF0(window, -1, Session.Options.ScenarioIndex);

	Session.MPGameMode = mode;
	mode->vt_entry_20();
	FUN_006ACD60(window);
	FUN_005E2EF0(window, mode);
	Set_Skirmish_Dialog_Text(window);
	Clear_Vector(&Session.Players);

	Session.Options.GameSpeed = Session.Skirmish.GameSpeed;
	Session.Options.Credits = Session.Skirmish.Credits;
	Session.Options.UnitCount = Session.Skirmish.UnitCount;

	handle = GetDlgItem(window, 0x529);
	if (handle) {
		int speed = 6 - Session.Options.GameSpeed;
		SendMessage(handle, 0x406, 1, MAKELONG(0, 6));
		SendMessage(handle, 0x405, 1, speed);
	}

	handle = GetDlgItem(window, 0x511);
	if (handle) {
		SendMessage(handle, 0x406, 1, MAKELONG(Rule->MinMoney, Rule->MPMaxMoney));
		SendMessage(handle, 0x405, 1, Session.Options.Credits);
		SendMessage(handle, 0x4ab, 0, Rule->MoneyIncrement);
	}

	handle = GetDlgItem(window, 0x50c);
	if (handle) {
		SendMessage(handle, 0x406, 1, MAKELONG(Rule->MinUnitCount, Rule->MaxUnitCount));
		SendMessage(handle, 0x405, 1, Session.Options.UnitCount);
	}

	Session.Options.ShortGame = Session.Skirmish.ShortGame;
	Session.Options.SWAllowed = Session.Skirmish.SuperWeaponsAllowed;
	Session.Options.BuildOffAlly = Session.Skirmish.BuildOffAlly;
	Session.Options.MCVRedeploy = Session.Skirmish.MCVRepacks;
	Session.Options.Goodies = Session.Skirmish.CratesAppear;

	handle = GetDlgItem(window, 0x54e);
	if (handle) SendMessage(handle, BM_SETCHECK, Session.Options.ShortGame ? BST_CHECKED : BST_UNCHECKED, 0);

	handle = GetDlgItem(window, 0x69a);
	if (handle) SendMessage(handle, BM_SETCHECK, Session.Options.SWAllowed ? BST_CHECKED : BST_UNCHECKED, 0);

	handle = GetDlgItem(window, 0x69d);
	if (handle) SendMessage(handle, BM_SETCHECK, Session.Options.BuildOffAlly ? BST_CHECKED : BST_UNCHECKED, 0);

	handle = GetDlgItem(window, 0x693);
	if (handle) SendMessage(handle, BM_SETCHECK, Session.Options.MCVRedeploy ? BST_CHECKED : BST_UNCHECKED, 0);

	handle = GetDlgItem(window, 0x696);
	if (handle) SendMessage(handle, BM_SETCHECK, Session.Options.Goodies ? BST_CHECKED : BST_UNCHECKED, 0);

	if (map->Is_Random_Map()) {
		FUN_0058BB30();
		delete MultiplayerMapPreview;
		MultiplayerMapPreview = new MapPreviewClass;
		MultiplayerMapPreview->Read_PCX_Preview("RandMap.img");
		if (MultiplayerMapPreview->Get_Preview_Surface() != NULL) {
			return FALSE;
		}
	}
	Update_Network_Dialog_Preview(window);
	return FALSE;
}
