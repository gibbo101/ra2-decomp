// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "globals.h"
#include "ccini.h"
#include "_rules.h"
#include <cstdio>
#include "rules.h"
#include "geometry.h"
#include "mpcoop.h"
#include "windlg.h"
#include "ccfile.h"
#include "session.h"
#include "scenario.h"
#include "house.h"
#include "houstype.h"
#include "gadget.h"
#include "display.h"
#include "ipxmgr.h"
#include "wsproto.h"
#include "tooltip.h"
#include "goptions.h"
#include "event.h"
#include "queue.h"
#include <cstring>
#undef LoadString
#include <windows.h>
#include <stddef.h>
#include <stdlib.h>
#include "stringtable.h"
#include "ownrdraw.h"
#include "resources/resource_ids.h"
#include "wolopt.h"

// SYNTHETIC: GAMEMD 0x005C10F0 SYMBOL
// _$E10
// SYNTHETIC: GAMEMD 0x005C1120 SYMBOL
// _$E13
// SYNTHETIC: GAMEMD 0x005C1140 SYMBOL
// _$E16
// SYNTHETIC: GAMEMD 0x005C1160 SYMBOL
// _$E19
// SYNTHETIC: GAMEMD 0x005C1180 SYMBOL
// _$E22
// SYNTHETIC: GAMEMD 0x005C11A0 SYMBOL
// _$E25
// SYNTHETIC: GAMEMD 0x005C11C0 SYMBOL
// _$E28
// SYNTHETIC: GAMEMD 0x005C1200 SYMBOL
// _$E31
// SYNTHETIC: GAMEMD 0x005C1230 SYMBOL
// _$E34
// SYNTHETIC: GAMEMD 0x005C1260 SYMBOL
// _$E37
// SYNTHETIC: GAMEMD 0x005C1290 SYMBOL
// _$E40
// SYNTHETIC: GAMEMD 0x005C12A0 SYMBOL
// _$E43
// SYNTHETIC: GAMEMD 0x005C12C0 SYMBOL
// _$E46
// SYNTHETIC: GAMEMD 0x005C12E0 SYMBOL
// _$E49

extern int LobbyObserverSlot;
void __fastcall Fill_Side_Combos(HWND dialog);
void Update_Network_Dialog_Preview(HWND dialog);
void PumpGameopts(bool force, bool now);
void __fastcall Set_Game_Mode_Item_Text(HWND dialog, MultiplayerGameMode * mode);
void __fastcall Set_Skirmish_Dialog_Text(HWND dialog);
void __fastcall Clear_Vector(DynamicVectorClass<NodeNameType *> * vec);
extern bool AdvanceToNextMission;
int __fastcall Get_Selected_Scenario_Row(void);
int __fastcall Coop_House_From_Name(char const * name);
#include "dbgprint.h"
#include "coopmaps.hh"
void __fastcall SendPublicGameopts(char const * text);
bool Set_Scenario_Info_From_Index(int slot);
int __fastcall RandomMapWaypointCount(int value);

void Init_Random(void);

HWND WS_Find_Dialog(int id);
HWND GameoptWindow(void);
void __cdecl PMessagePrintf(int color, const wchar_t * fmt, ...);

char * __fastcall Wide_To_Narrow(wchar_t const * text);
int UsedPlayerColors[MAX_PLAYERS];
void __fastcall Hide_Slot_Controls(HWND dialog, int count);
int __fastcall Player_Side_Combo_ID(int index);
void __fastcall Select_Side_Combo(HWND dialog, int slot, int value);
bool __fastcall Is_Host(void);





// FUNCTION: GAMEMD 0x005C1300
int __fastcall Map_Player_Count(char const * name)
{
	if (name == NULL) {
		return(0);
	}
	CCFileClass file(name);
	INIClass ini;
	if (!ini.Load(file, false)) {
		return(0);
	}
	int count = 0;
	for (int i = 0; i < MAX_PLAYERS; i++) {
		char buffer[32];
		sprintf(buffer, "%d", i);
		if (ini.Get_Int("Waypoints", buffer, -1) != -1) {
			count++;
		}
	}
	if (count == 0) {
		count = ini.Get_Int("RandomMap", "NumPlayers", 0);
	}
	return(count);
}

// FUNCTION: GAMEMD 0x005C1470
MPCooperative::MPCooperative(WideWstring const & title, WideWstring const & tooltip, Wstring const & inifile, Wstring const & mapfilter, bool randommapsallowed, int modeindex) :
	MultiplayerGameMode(title, tooltip, inifile, mapfilter, false, modeindex)
{
	Current = NULL;
	Field44 = 0;
	CampaignIndex = 0;
	ScoreScreen = NULL;
	LobbyOpen = false;
	SavedCampaignChosen = false;
	SaveListed = false;
	LoadedRecord = 0;
	PlayersChanged = true;

	for (int j = Campaigns.Count() - 1; j >= 0; --j) {
		CoopCampaignClass * camp = Campaigns[j];
		if (camp) {
			camp->Free_Maps();
			operator delete(camp);
		}
	}
	DynamicVectorClass<CoopCampaignClass *> * vec = &Campaigns;
	int max = vec->Length();
	vec->Clear();
	vec->Resize(max, NULL);
	int count;
	CoopCampaignList.Get_Count(&count);
	for (int i = 0; i < count; ++i) {
		CoopCampaignClass * raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
		CoopCampaignClass * camp = raw ? raw->Init_Empty() : NULL;
		camp->Load_Campaign(i);
		vec->Add(camp);
	}
}

// FUNCTION: GAMEMD 0x005C1640
MPCooperative::~MPCooperative(void)
{
	CoopCampaignClass * current = Current;
	if (current) {
		current->Free_Maps();
		operator delete(current);
		Current = NULL;
	}
	for (int j = Campaigns.Count() - 1; j >= 0; --j) {
		CoopCampaignClass * camp = Campaigns[j];
		if (camp) {
			camp->Free_Maps();
			operator delete(camp);
		}
	}
	Campaigns.Clear();
	for (int i = Names.Count() - 1; i >= 0; --i) {
		operator delete(Names[i]);
	}
	int max = Names.Length();
	Names.Clear();
	Names.Resize(max, NULL);
	if (ScoreScreen) {
		delete ScoreScreen;
		ScoreScreen = NULL;
	}
	LobbyOpen = false;
}

// FUNCTION: GAMEMD 0x005C17B0
bool MPCooperative::IsCountryAllowed(unsigned country)
{
	CoopCampEntry * entry;
	int index = 0;
	CoopCampaignList.Get_Campaign(CampaignIndex, &entry);
	if (entry == NULL) {
		return(true);
	}
	if (Current != NULL) {
		if (!Current->Get_Current_Map(&index)) {
			index = 0;
		}
	} else {
		index = 0;
	}
	if (index >= entry->Players.Count()) {
		return(true);
	}
	if (country == (unsigned)LOBBY_RANDOM) {
		if (entry->Players[index]->Count() > 1) {
			return(true);
		}
	} else if (country == (unsigned)LOBBY_OBSERVER) {
		return(true);
	}
	bool found = false;
	for (int i = 0; i < entry->Players[index]->Count(); i++) {
		if (Coop_House_From_Name((*entry->Players[index])[i]) == country) {
			found = true;
			break;
		}
	}
	return(found);
}

// FUNCTION: GAMEMD 0x005C18A0
bool MPCooperative::ApplyModeDefaults(void)
{
	for (int j = Campaigns.Count() - 1; j >= 0; --j) {
		CoopCampaignClass * camp = Campaigns[j];
		if (camp) {
			camp->Free_Maps();
			operator delete(camp);
		}
	}
	DynamicVectorClass<CoopCampaignClass *> * vec = &Campaigns;
	int max = vec->Length();
	vec->Clear();
	vec->Resize(max, NULL);
	int count;
	CoopCampaignList.Get_Count(&count);
	for (int i = 0; i < count; ++i) {
		CoopCampaignClass * raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
		CoopCampaignClass * camp = raw ? raw->Init_Empty() : NULL;
		camp->Load_Campaign(i);
		vec->Add(camp);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005C1980
int __fastcall Find_Selected_Campaign(MPCooperative * coop)
{
	int found = -1;
	for (int i = 0; i < CoopCampaignList.EntryCount; i++) {
		CoopCampEntry * entry;
		CoopCampaignList.Get_Campaign(i, &entry);
		for (int j = 0; j < COOP_MAPS_PER_STAGE; j++) {
			if (Session.Options.ScenarioIndex != 0) {
				if (strnicmp(Session.Scenarios[Session.Options.ScenarioIndex]->Get_Filename(), &entry->Maps[j * _MAX_PATH], strlen(&entry->Maps[j * _MAX_PATH])) == 0) {
					found = i;
				}
			}
		}
	}
	return(found);
}

// FUNCTION: GAMEMD 0x005C1A10
void MPCooperative::ActivateMode(void)
{
	LobbyObserverSlot = -1;
	DebugString("Sending observer slot of 8");
	SendPublicGameopts("O8");
	if (WS_Find_Dialog(IDD_WOL_GAMEOPT) != NULL || WS_Find_Dialog(IDD_MPLAYER_HOST) != NULL) {
		if (Current != NULL) {
			int index;
			Current->Get_Campaign_Type(&index);
			bool remove = false;
			if (Find_Selected_Campaign(this) != index) {
				if (WS_Top_Window_ID() == IDD_CHOOSE_MAP) {
					remove = true;
				}
			}
			if (!remove && WS_Top_Window_ID() != IDD_CHOOSE_MAP) {
				remove = true;
			}
			if (remove) {
				CoopCampaignClass * old = Current;
				if (old) {
					old->Free_Maps();
					operator delete(old);
				}
				Current = NULL;
			}
		}
		if (Current != NULL) {
			if (Session.Players.Count() == 2) {
				Current->Set_Players(Session.Players[0]->Name, Session.Players[1]->Name);
			} else {
				Current->Set_Players(L"", L"");
			}
		}
	}
	if (Current == NULL) {
		CoopCampaignClass * raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
		Current = raw ? raw->Init_Empty() : NULL;
		if (Current == NULL) {
			return;
		}
		Current->Load_Campaign(0);
		int map = Find_Selected_Campaign(this);
		if (map < 0) {
			CampaignIndex = 0;
			void * name = NULL;
			Current->Get_Map(&name, 0);
			int i;
			for (i = 0; i < Session.Scenarios.Count(); i++) {
				if (strnicmp(Session.Scenarios[i]->Get_Filename(), (char const *)name, strlen((char const *)name)) == 0) {
					Session.Options.ScenarioIndex = i;
					Set_Scenario_Info_From_Index(i);
					break;
				}
			}
			if (i == Session.Scenarios.Count()) {
				Session.Options.ScenarioIndex = 0;
				Set_Scenario_Info_From_Index(0);
			}
		} else {
			CampaignIndex = map;
			CoopCampEntry * entry;
			CoopCampaignList.Get_Campaign(map, &entry);
			void * name = NULL;
			Current->Get_Map(&name, 0);
			DebugString("@@@ Looking for %s", Session.Scenarios[Session.Options.ScenarioIndex]->Get_Filename());
			if (strnicmp(Session.Scenarios[Session.Options.ScenarioIndex]->Get_Filename(), (char const *)name, strlen((char const *)name)) != 0) {
				int first = (map == 0);
				do {
					Current->Load_Campaign(first);
					Current->Load_Campaign(map);
					Current->Get_Map(&name, 0);
				} while (strnicmp(Session.Scenarios[Session.Options.ScenarioIndex]->Get_Filename(), (char const *)name, strlen((char const *)name)) != 0);
			}
		}
	}
	PlayersChanged = true;
	HWND dialog = GameoptWindow();
	if (dialog != NULL) {
		Refresh_Player_Sides(dialog);
		Show_Campaign_Controls(dialog, true);
	}
}

// FUNCTION: GAMEMD 0x005C1CB0
void MPCooperative::RequestPlayerRefresh(void)
{
	PlayersChanged = true;
}

// FUNCTION: GAMEMD 0x005C1CC0
int MPCooperative::FirstValidMapIndex(void)
{
	int count = 0;
	void * name = NULL;
	CoopCampaignList.Get_Count(&count);
	if (count != 0) {
		if (Current == NULL) {
			CoopCampaignClass * raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
			Current = raw ? raw->Init_Empty() : NULL;
		}
		Current->Load_Campaign(0);
		Current->Get_Map(&name, 0);
		for (int i = 0; i < Session.Scenarios.Count(); i++) {
			if (strnicmp(Session.Scenarios[i]->Get_Filename(), (char const *)name, strlen((char const *)name)) == 0) {
				return(i);
			}
		}
		ApplyModeDefaults();
	}
	return(-1);
}

// FUNCTION: GAMEMD 0x005C1D80
bool MPCooperative::CheckStartConditions(WideWstring * message)
{
	if (Session.Players.Count() == 2 && Current != NULL) {
		Current->Set_Players(Session.Players[0]->Name, Session.Players[1]->Name);
	}
	return(MultiplayerGameMode::CheckStartConditions(message));
}

// FUNCTION: GAMEMD 0x005C1DC0
bool MPCooperative::ApplyMapSelection(void)
{
	if (Current == NULL) {
		return(false);
	}
	int count;
	CoopCampaignList.Get_Count(&count);
	int selected = Get_Selected_Scenario_Row();
	if (selected >= count) {
		if (Session.Players.Count() == 2) {
			Current->Set_Players(Session.Players[0]->Name, Session.Players[1]->Name);
		}
		if (!Current->Load_Saved_Campaign()) {
			return(false);
		}
		SavedCampaignChosen = true;
	} else if (WS_Top_Window_ID() == IDD_CHOOSE_MAP) {
		CoopCampaignClass * old = Current;
		if (old) {
			old->Free_Maps();
			operator delete(old);
		}
		Current = Campaigns[selected];
		CoopCampaignClass * raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
		Campaigns[selected] = raw ? raw->Init_Empty() : NULL;
		Campaigns[selected]->Load_Campaign(selected);
		LoadedRecord = selected;
		if (Session.Players.Count() == 2) {
			Current->Set_Players(Session.Players[0]->Name, Session.Players[1]->Name);
		}
	}
	CoopCampEntry * entry;
	int index = 0;
	CoopCampaignList.Get_Campaign(CampaignIndex, &entry);
	if (entry == NULL) {
		return(false);
	}
	if (Current != NULL) {
		if (!Current->Get_Current_Map(&index)) {
			index = 0;
		}
	} else {
		index = 0;
	}
	if (index >= entry->Players.Count()) {
		return(false);
	}
	if (entry->Players.Count() == 0) {
		return(false);
	}
	int group = entry->Players[index]->Count();
	Refresh_Player_Sides(GameoptWindow());
	for (int i = 0; i < Session.Players.Count(); i++) {
		if (!IsCountryAllowed(Session.Players[i]->Get_Country())) {
			if (group > 1) {
				Session.Players[i]->Set_Country(LOBBY_RANDOM);
			} else {
				int house = Coop_House_From_Name((*entry->Players[index])[0]);
				Session.Players[i]->Set_Country(house);
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005C1FA0
int MPCooperative::DefaultCountry(void)
{
	CoopCampEntry * entry;
	int index = 0;
	CoopCampaignList.Get_Campaign(CampaignIndex, &entry);
	if (entry == NULL) {
		return(LOBBY_RANDOM);
	}
	if (Current != NULL) {
		if (!Current->Get_Current_Map(&index)) {
			index = 0;
		}
	} else {
		index = 0;
	}
	if (index >= entry->Players.Count()) {
		return(LOBBY_RANDOM);
	}
	int group = entry->Players[index]->Count();
	if (group == 0) {
		return(LOBBY_RANDOM);
	}
	if (group > 1) {
		return(LOBBY_RANDOM);
	}
	return(Coop_House_From_Name((*entry->Players[index])[0]));
}

// FUNCTION: GAMEMD 0x005C2040
bool MPCooperative::SetCampaignInfo(int index, DynamicVectorClass<int> picks, char const * map, char const * name)
{
	if (Current == NULL) {
		New_Campaign();
		PlayersChanged = true;
	}
	if (Current == NULL) {
		return(false);
	}
	int selected;
	Current->Get_Campaign_Type(&selected);
	if (selected != index) {
		PlayersChanged = true;
	}
	Current->Set_Campaign_Info(index, picks, map, name);
	CampaignIndex = index;
	return(true);
}

// FUNCTION: GAMEMD 0x005C2100
bool MPCooperative::AddCampaignScore(unsigned map_index, unsigned time, unsigned scores)
{
	if (Current == NULL) {
		return(false);
	}
	int index;
	Current->Get_Current_Map(&index);
	MPlayerScoreType * stats = (MPlayerScoreType *)scores;
	bool result = Current->Add_Score(map_index, time, stats[0], stats[1]);
	if (index != (int)map_index || PlayersChanged) {
		HWND dialog = GameoptWindow();
		if (dialog) {
			Refresh_Player_Sides(dialog);
			PlayersChanged = false;
		}
	}
	return(result);
}

// FUNCTION: GAMEMD 0x005C21A0
void MPCooperative::RefreshDifficultySlider(HWND dialog)
{
	HWND button = GetDlgItem(dialog, IDC_CAMPAIGN_DIFFICULTY);
	if (button) {
		PostMessage(button, TBM_SETPOS, TRUE, Options.CampDifficulty);
	}
}

// FUNCTION: GAMEMD 0x005C21D0
void MPCooperative::Show_Campaign_Controls(HWND dialog, bool show)
{
	bool ok = true;
	if (show) {
		Hide_Slot_Controls(dialog, 2);
	}
	if (Current) {
		int campaign;
		int index;
		if (!Current->Get_Campaign_Type(&campaign)) {
			ok = false;
		}
		if (Current->Get_Current_Map(&index) && ok) {
			char name[64];
			sprintf(name, "NAME:COOPDESC%d%d", campaign + 1, index + 1);
			HWND text = GetDlgItem(dialog, IDC_CAMPAIGN_DESCRIPTION);
			if (text == NULL) {
				return;
			}
			SendMessage(text, OD_SETTEXTW, 0, (LPARAM)StringTable::LoadString(name, NULL, "D:\\ra2mdpost\\MPCoop.cpp", 0x281));
			if (show) {
				ShowWindow(text, SW_SHOW);
				InvalidateRect(text, NULL, FALSE);
			} else {
				ShowWindow(text, SW_HIDE);
				InvalidateRect(text, NULL, FALSE);
			}
		}
	}
	HWND button = GetDlgItem(dialog, IDC_CAMPAIGN_DIFFICULTY);
	if (button) {
		PostMessage(button, OD_TRACKNUMBERS, 0, 0);
		PostMessage(button, TBM_SETRANGE, TRUE, MAKELONG(0, OptionsClass::MAX_DIFFICULTY_SETTING - 1));
		PostMessage(button, TBM_SETPOS, TRUE, Options.CampDifficulty);
		if (show) {
			ShowWindow(button, SW_SHOW);
		} else {
			ShowWindow(button, SW_HIDE);
		}
		if (Is_Host()) {
			EnableWindow(button, TRUE);
		} else {
			EnableWindow(button, FALSE);
		}
		InvalidateRect(button, NULL, TRUE);
	}
	HWND item = GetDlgItem(dialog, IDC_DIFFICULTY_EASY);
	if (item) {
		if (show) {
			ShowWindow(item, SW_SHOW);
		} else {
			ShowWindow(item, SW_HIDE);
		}
	}
	item = GetDlgItem(dialog, IDC_DIFFICULTY_NORMAL);
	if (item) {
		if (show) {
			ShowWindow(item, SW_SHOW);
		} else {
			ShowWindow(item, SW_HIDE);
		}
	}
	item = GetDlgItem(dialog, IDC_DIFFICULTY_HARD);
	if (item) {
		if (show) {
			ShowWindow(item, SW_SHOW);
		} else {
			ShowWindow(item, SW_HIDE);
		}
	}
}

// FUNCTION: GAMEMD 0x005C23B0
void MPCooperative::Fill_Side_List(HWND dialog, int control)
{
	int total = HouseTypes.Count();
	if (total == 0) {
		return;
	}
	HWND list = GetDlgItem(dialog, control);
	ShowWindow(list, SW_HIDE);
	SendMessage(list, CB_RESETCONTENT, 0, 0);
	CoopCampEntry * entry;
	int index = 0;
	CoopCampaignList.Get_Campaign(CampaignIndex, &entry);
	if (entry == NULL || entry->Players.Count() == 0) {
		return;
	}
	if (Current != NULL) {
		if (!Current->Get_Current_Map(&index)) {
			index = 0;
		}
	} else {
		index = 0;
	}
	if (index >= entry->Players.Count()) {
		return;
	}
	int group = entry->Players[index]->Count();
	if (group > 1) {
		LRESULT item = SendMessage(list, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("GUI:Random", NULL, "D:\\ra2mdpost\\MPCoop.cpp", 0x2ed));
		SendMessage(list, CB_SETITEMDATA, item, LOBBY_RANDOM);
	}
	for (int i = 0; i < group; i++) {
		int value = Coop_House_From_Name((*entry->Players[index])[i]);
		if (value >= 0 && value < total) {
			LPARAM name = (LPARAM)HouseTypes[value]->UIName;
			LRESULT item = SendMessage(list, OD_COMBOADDSTRINGW, 0, name);
			SendMessage(list, CB_SETITEMDATA, item, value);
		}
	}
	SendMessage(list, CB_SETCURSEL, 0, 0);
	ShowWindow(list, SW_SHOW);
}

// FUNCTION: GAMEMD 0x005C2500
void MPCooperative::Refresh_Player_Sides(HWND dialog)
{
	if (dialog == NULL) {
		return;
	}
	int count = Session.ScenarioMaxPlayers;
	CoopCampEntry * entry;
	int index = 0;
	CoopCampaignList.Get_Campaign(CampaignIndex, &entry);
	if (entry == NULL || entry->Players.Count() == 0) {
		return;
	}
	if (Current != NULL) {
		if (!Current->Get_Current_Map(&index)) {
			index = 0;
		}
	} else {
		index = 0;
	}
	if (index >= entry->Players.Count()) {
		return;
	}
	int group = entry->Players[index]->Count();
	for (int i = 0; i < count; i++) {
		int slot = Player_Side_Combo_ID(i);
		Fill_Side_List(dialog, slot);
		if (group > 1) {
			Select_Side_Combo(dialog, slot, LOBBY_RANDOM);
			Session.Slots[i]->Set_Country(LOBBY_RANDOM);
		} else {
			int value = Coop_House_From_Name((*entry->Players[index])[0]);
			Select_Side_Combo(dialog, slot, value);
			Session.Slots[i]->Set_Country(value);
		}
	}
	Hide_Slot_Controls(dialog, count);
	HWND options = GameoptWindow();
	if (options) {
		Show_Campaign_Controls(options, true);
	}
}

// FUNCTION: GAMEMD 0x005C2640
void MPCooperative::InitCampaignScoreDialog(HWND dialog)
{
	if (dialog) {
		int count = Session.Players.Count();
		for (int i = 0; i < count; i++) {
			Fill_Side_List(dialog, Player_Side_Combo_ID(i));
		}
		Show_Campaign_Controls(dialog, true);
	}
}

// FUNCTION: GAMEMD 0x005C2680
bool MPCooperative::SendCampaignOptions(void)
{
	if (Current == NULL) {
		return(false);
	}
	Current->Get_Campaign_Type(&CampaignIndex);
	HWND dialog = GameoptWindow();
	if (dialog && PlayersChanged) {
		Refresh_Player_Sides(dialog);
		PlayersChanged = false;
	}
	return(Current->Send_Campaign_Options());
}

// FUNCTION: GAMEMD 0x005C26D0
void Init_Coop_Player_Colors(void)
{
	for (int k = 0; k < ARRAY_SIZE(UsedPlayerColors); k++) {
		UsedPlayerColors[k] = LOBBY_RANDOM;
	}
	int count = Session.Players.Count();
	for (int i = 0; i < count; i++) {
		UsedPlayerColors[i] = Session.Players[i]->Get_Color_Or_Random();
	}
}

// FUNCTION: GAMEMD 0x005C2710
bool MPCooperative::SendCampaignAISettings(void)
{
	CoopCampEntry * entry;
	char buffer[400];
	char piece[16];
	CoopCampaignList.Get_Campaign(CampaignIndex, &entry);
	sprintf(buffer, "C1,%d", entry->MapCount);
	for (int i = 0; i < ARRAY_SIZE(HouseChoices); i++) {
		int max = HouseChoices[i].Length();
		HouseChoices[i].Clear();
		HouseChoices[i].Resize(max, NULL);
		max = ColorChoices[i].Length();
		ColorChoices[i].Clear();
		ColorChoices[i].Resize(max, NULL);
	}
	int count = Session.Players.Count();
	for (int k = 0; k < entry->MapCount; k++) {
		Init_Coop_Player_Colors();
		for (int j = 0; j < ARRAY_SIZE(HouseChoices); j++) {
			if (j < count) {
				HouseChoices[j].Add(RandomHumanCountryIndex());
				ColorChoices[j].Add(UsedPlayerColors[j]);
			} else {
				HouseChoices[j].Add(RandomAICountryIndex());
				int pick;
				bool taken;
				do {
					pick = Scen->RandomNumber(0, 7);
					taken = false;
					if (pick != LOBBY_RANDOM) {
						for (int index = 0; index < ARRAY_SIZE(UsedPlayerColors); index++) {
							if (UsedPlayerColors[index] == pick) {
								taken = true;
								break;
							}
						}
					}
				} while (taken);
				UsedPlayerColors[j] = pick;
				ColorChoices[j].Add(pick);
			}
			sprintf(piece, ",%d,%d", HouseChoices[j][k], ColorChoices[j][k]);
			strcat(buffer, piece);
		}
	}
	DebugString("@@@@ Sending campaign game AI settings: %s\n", buffer);
	SendPublicGameopts(buffer);
	DebugString("@@@@ Sent\n");
	return(true);
}

// FUNCTION: GAMEMD 0x005C2A60
void MPCooperative::DecodeCampaignOptions(unsigned version, unsigned text)
{
	if (version != 1) {
		return;
	}
	char * token = strtok((char *)text, ",");
	if (token == NULL) {
		return;
	}
	int rounds = atol(token);
	if (rounds < 1) {
		return;
	}
	for (int i = 0; i < ARRAY_SIZE(HouseChoices); i++) {
		int max = HouseChoices[i].Length();
		HouseChoices[i].Clear();
		HouseChoices[i].Resize(max, NULL);
		max = ColorChoices[i].Length();
		ColorChoices[i].Clear();
		ColorChoices[i].Resize(max, NULL);
	}
	for (int round = 0; round < rounds; round++) {
		for (int j = 0; j < ARRAY_SIZE(HouseChoices); j++) {
			token = strtok(NULL, ",");
			if (token) {
				HouseChoices[j].Add(atol(token));
			} else {
				HouseChoices[j].Add(-1);
			}
			token = strtok(NULL, ",");
			if (token) {
				ColorChoices[j].Add(atol(token));
			} else {
				ColorChoices[j].Add(-1);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005C2CB0
bool MPCooperative::UnfixAlliances(void)
{
	HWND dialog = GameoptWindow();
	if (dialog == NULL) {
		dialog = WS_Find_Dialog(IDD_CAMPAIGN_SCORE);
	}
	if (dialog) {
		Show_Campaign_Controls(dialog, true);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005C2CE0
void MPCooperative::PopulateTeamDropdownForPlayer(HWND hwnd, int index)
{
	MultiplayerGameMode::PopulateTeamDropdownForPlayer(hwnd, index);
}


// FUNCTION: GAMEMD 0x005C2D00
int MPCooperative::Pick_Start_Position(int house, DynamicVectorClass<Cell> * coords, unsigned char * satisfied)
{
	int usedCount = 0;
	for (int i = 0; i < coords->Count(); i++) {
		if (satisfied[i]) {
			usedCount++;
		}
	}
	int humans = 0;
	for (int h = 0; h < Houses.Count(); h++) {
		if (Houses[h] != NULL && Houses[h]->Is_Human_Player()) {
			humans++;
		}
	}
	int index;
	if (usedCount < humans) {
		int last = Scen->NumCoopHumanStartSpots - 1;
		index = Scen->RandomNumber(0, last);
		while (satisfied[index]) {
			index = (index + 1) % Scen->NumCoopHumanStartSpots;
		}
	} else {
		index = Scen->NumCoopHumanStartSpots;
		while (satisfied[index] && index < coords->Count()) {
			index++;
		}
	}
	satisfied[index] = 1;
	Scen->HouseIndices[index] = house;
	return(index);
}

// FUNCTION: GAMEMD 0x005C2DE0
Cell * MPCooperative::AssignStartingPositionsToHouse(Cell * result, int house, DynamicVectorClass<Cell> * coords, unsigned char * satisfied)
{
	int usedCount = 0;
	for (int i = 0; i < coords->Count(); i++) {
		if (satisfied[i]) {
			usedCount++;
		}
	}
	int humans = 0;
	for (int h = 0; h < Houses.Count(); h++) {
		if (Houses[h] != NULL && Houses[h]->Is_Human_Player()) {
			humans++;
		}
	}
	if (usedCount < humans) {
		int last = Scen->NumCoopHumanStartSpots - 1;
		int index = Scen->RandomNumber(0, last);
		while (satisfied[index]) {
			index = (index + 1) % Scen->NumCoopHumanStartSpots;
		}
		satisfied[index] = 1;
		Scen->HouseIndices[index] = house;
		*result = (*coords)[index];
		return(result);
	}
	int index = Scen->NumCoopHumanStartSpots;
	while (satisfied[index] && index < coords->Count()) {
		index++;
	}
	satisfied[index] = 1;
	Scen->HouseIndices[index] = house;
	*result = (*coords)[index];
	return(result);
}

// FUNCTION: GAMEMD 0x005C2EF0
bool MPCooperative::Assign_Start_Positions(bool official)
{
	DynamicVectorClass<Cell> cells = Build_Start_Waypoint_List(official);
	unsigned char satisfied[16];
	for (int i = 0; i < ARRAY_SIZE(Scen->HouseIndices); i++) {
		if (Scen->HouseIndices[i] == -1) {
			satisfied[i] = 0;
		} else {
			satisfied[i] = 1;
		}
	}
	for (int h = 0; h < Houses.Count(); h++) {
		bool found = false;
		int slot = -1;
		HouseClass * house = Houses[h];
		if (!house->Class->IsMultiplayPassive) {
			for (int i = 0; i < ARRAY_SIZE(Scen->HouseIndices); i++) {
				if (Scen->HouseIndices[i] == h) {
					found = true;
					slot = i;
				}
			}
			if (!found) {
				DebugString("Assigning Starting Points for house %d (%s)\n", h, (char const *)house->Class->IniName);
				int start = Pick_Start_Position(h, &cells, satisfied);
				int node = -1;
				for (int k = 0; k < Session.Players.Count(); k++) {
					if (Session.Players[k]->Slot.HouseIndex == h) {
						node = k;
						break;
					}
				}
				if (node != -1) {
					Session.Players[node]->Set_Start(start);
					Session.Players[node]->Set_Team(0);
					DebugString("Playernum %d:Starting position is %d, team is %d\n", node, Session.Players[node]->Get_Start(), Session.Players[node]->Get_Team());
				} else {
					int c = 0;
					while ((Session.Options.AISlots.Countries[c] == -1 || Session.Options.AISlots.Starts[c] != LOBBY_RANDOM) && c < MAX_PLAYERS) {
						c++;
					}
					Session.Options.AISlots.Starts[c] = start;
					Session.Options.AISlots.Allies[c] = 1;
					DebugString("AI Playernum %d:Starting position is %d, team is %d\n", c, Session.Options.AISlots.Starts[c], 1);
				}
				house->Set_Base_Spawn_Cell(cells[start]);
			} else {
				house->Set_Base_Spawn_Cell(cells[slot]);
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005C30C0
bool MPCooperative::AddAIPlayers(void)
{
	int aiCount = RandomMapWaypointCount(Session.Options.ScenarioIndex) - Scen->NumCoopHumanStartSpots;
	DebugString("@@@@ Adding %d AI players\n", aiCount);
	if (aiCount <= 0) {
		return(false);
	}
	Session.Options.AIPlayers = aiCount;
	CoopCampEntry * entry;
	int added = 0;
	int group = 0;
	CoopCampaignList.Get_Campaign(CampaignIndex, &entry);
	if (entry == NULL) {
		return(false);
	}
	if (entry->Enemies.Count() == 0) {
		return(false);
	}
	if (Current == NULL || !Current->Get_Current_Map(&group)) {
		group = 0;
	}
	if (group >= entry->Enemies.Count()) {
		return(false);
	}
	for (int slot = Scen->NumCoopHumanStartSpots; slot < ARRAY_SIZE(Session.Options.AISlots.Difficulties); slot++) {
		if (added < aiCount) {
			DebugString("@@@@ Setting slot %d for AI\n", slot);
			if (Options.CampDifficulty == DIFF_EASY) {
				Session.Options.AISlots.Difficulties[slot] = DIFF_HARD;
			} else {
				Session.Options.AISlots.Difficulties[slot] = (Options.CampDifficulty == DIFF_NORMAL);
			}
			DebugString("@@@@     AI difficulty: %d\n", Session.Options.AISlots.Difficulties[slot]);
			Session.Options.AISlots.Countries[slot] = LOBBY_RANDOM;
			Session.Options.AISlots.Colors[slot] = LOBBY_RANDOM;
			Session.Options.AISlots.Starts[slot] = LOBBY_RANDOM;
			Session.Options.AISlots.Allies[slot] = LOBBY_RANDOM;
			added++;
		} else {
			Session.Options.AISlots.Difficulties[slot] = -1;
			Session.Options.AISlots.Countries[slot] = -1;
			Session.Options.AISlots.Colors[slot] = -1;
			Session.Options.AISlots.Starts[slot] = -1;
			Session.Options.AISlots.Allies[slot] = -1;
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005C3220
bool MPCooperative::AllyTeams(void)
{
	DebugString("@@@@ Making Alliances\n");
	for (int i = 0; i < Houses.Count(); i++) {
		HouseClass * first = Houses[i];
		char * houseName = Wide_To_Narrow(first->UIName);
		DebugString("@@@@     House1 = %s, team is %d\n", houseName, first->StartingAllies);
		if (!first->Class->IsMultiplayPassive && first->IsHuman ) {
			for (int j = i + 1; j < Houses.Count(); j++) {
				HouseClass * second = Houses[j];
				DebugString("@@@@         House2 = %s\n", Wide_To_Narrow(second->UIName));
				if (!second->Class->IsMultiplayPassive && second->IsHuman ) {
					char * secondName = Wide_To_Narrow(second->UIName);
					char * firstName = Wide_To_Narrow(first->UIName);
					DebugString("@@@@ Making Allies of %s(%d/%d/%d) and %s(%d/%d/%d)\n", firstName, first->Class->House, first->Class->Side, first->Class->Scheme, secondName, second->Class->House, second->Class->Side, second->Class->Scheme);
					first->Make_Ally(second, false);
					second->Make_Ally(first, false);
				}
			}
		}
	}
	for (int m = 0; m < Houses.Count(); m++) {
		HouseClass * first = Houses[m];
		char * houseName = Wide_To_Narrow(first->UIName);
		DebugString("@@@@     House1 = %s, team is %d\n", houseName, first->StartingAllies);
		if (!first->Class->IsMultiplayPassive && !first->IsHuman) {
			for (int n = m + 1; n < Houses.Count(); n++) {
				HouseClass * second = Houses[n];
				DebugString("@@@@         House2 = %s\n", Wide_To_Narrow(second->UIName));
				if (!second->Class->IsMultiplayPassive && !second->IsHuman) {
					char * secondName = Wide_To_Narrow(second->UIName);
					char * firstName = Wide_To_Narrow(first->UIName);
					DebugString("@@@@ Making Allies of %s(%d/%d/%d) and %s(%d/%d/%d)\n", firstName, first->Class->House, first->Class->Side, first->Class->Scheme, secondName, second->Class->House, second->Class->Side, second->Class->Scheme);
					first->Make_Ally(second, false);
					second->Make_Ally(first, false);
				}
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005C34F0
int MPCooperative::RandomHumanCountryIndex(void)
{
	int total = HouseTypes.Count();
	bool found = false;
	int campaign = 0;
	CoopCampEntry * entry;
	Current->Get_Campaign_Type(&campaign);
	int group = 0;
	CoopCampaignList.Get_Campaign(campaign, &entry);
	if (entry == NULL) {
		return(0);
	}
	if (Current == NULL || !Current->Get_Current_Map(&group)) {
		group = 0;
	}
	if (group >= entry->Players.Count()) {
		return(0);
	}
	int pick;
	do {
		pick = Scen->RandomNumber(0, total - 1);
		for (int i = 0; i < entry->Players[group]->Count(); i++) {
			if (pick == Coop_House_From_Name((*entry->Players[group])[i])) {
				found = true;
			}
		}
	} while (!found);
	DebugString("@@@@ Choosing a random player house: %d(%s)\n", pick, Wide_To_Narrow(HouseTypes[pick]->UIName));
	return(pick);
}

// FUNCTION: GAMEMD 0x005C35F0
int MPCooperative::RandomAICountryIndex(void)
{
	int total = HouseTypes.Count();
	bool found = false;
	int campaign = 0;
	CoopCampEntry * entry;
	Current->Get_Campaign_Type(&campaign);
	int group = 0;
	CoopCampaignList.Get_Campaign(campaign, &entry);
	if (entry == NULL) {
		return(0);
	}
	if (Current == NULL || !Current->Get_Current_Map(&group)) {
		group = 0;
	}
	if (group >= entry->Enemies.Count()) {
		return(0);
	}
	int pick;
	do {
		pick = Scen->RandomNumber(0, total - 1);
		for (int i = 0; i < entry->Enemies[group]->Count(); i++) {
			if (pick == Coop_House_From_Name((*entry->Enemies[group])[i])) {
				found = true;
			}
		}
	} while (!found);
	DebugString("@@@@ Choosing a random AI house: %d(%s)\n", pick, Wide_To_Narrow(HouseTypes[pick]->UIName));
	return(pick);
}

// FUNCTION: GAMEMD 0x005C36F0
bool MPCooperative::OnGameStart(void)
{
	return(MultiplayerGameMode::OnGameStart());
}

// FUNCTION: GAMEMD 0x005C3700
bool MPCooperative::AreRandomMapsAllowed(void)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005C3710
void MPCooperative::OnGameEnd(bool playerWon)
{
	bool playerWins = false;
	for (int i = 0; i < Houses.Count(); i++) {
		if (Houses[i] != NULL && Houses[i]->Is_Human_Player() && !Houses[i]->IsDefeated) {
			playerWins = true;
		}
	}
	DebugString("@@@@ End-of-Game: PlayerWins:%d, win:%d\n", playerWon, playerWins);
	if (playerWins) {
		int scheme = GadgetClass::Get_Color_Scheme();
		if (Current != NULL) {
			Current->Next_Map();
			if (Current->Save_Campaign()) {
				Session.Messages.Add_Message(NULL, 0, StringTable::LoadString("TXT_COOP_SAVE_SUCCESS", NULL, "D:\\ra2mdpost\\MPCoop.cpp", 0x5a8), scheme, TPF_TEXT, int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
			} else {
				Session.Messages.Add_Message(NULL, 0, StringTable::LoadString("TXT_COOP_SAVE_FAILED", NULL, "D:\\ra2mdpost\\MPCoop.cpp", 0x5aa), scheme, TPF_TEXT, int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
			}
		}
	}
	void * file;
	Current->Get_Map(&file, -1);
	char mapname[_MAX_PATH];
	sprintf(mapname, "%s.MAP", file);
	strcpy(Scen->NextScenarioName, mapname);
	Scen->Campaign = CAMPAIGN_NONE;
	Scen->IsSkipScore = true;
	int total = Session.Scenarios.Count();
	sprintf(mapname, "%s.MAP", file);
	int index = 0;
	for (; index < total; index++) {
		if (strncmp(mapname, Session.Scenarios[index]->Get_Filename(), _MAX_PATH) == 0) {
			Session.Options.ScenarioIndex = index;
			break;
		}
	}
	Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex);
	Scen->IsSkipScore = true;
	Scen->IsEndOfGame = false;
	Scen->IsNoMapSel = true;
	Scen->IsOneTimeOnly = false;
	HostIndex = 0;
	for (int k = 0; k < Session.Players.Count(); k++) {
		if (Session.HostAddress == Session.Players[k]->Address) {
			HostIndex = k;
		}
	}
	memcpy(Addresses, Session.PlayerLocalAddress, sizeof(Addresses));
	memcpy(PlayerFirewall, Session.PlayerFirewall, sizeof(PlayerFirewall));
	memcpy(PlayerPortBase, Session.PlayerPortBase, sizeof(PlayerPortBase));
	memcpy(PlayerPorts, Session.PlayerPorts, sizeof(PlayerPorts));
	wcscpy(MasterPlayerName, Session.MasterPlayerName);
	MasterPlayerID = Session.MasterPlayerID;
	House = Session.House;
	Seed = ::Seed;
	TechLevel = BuildLevel;
	UnitCount = Session.Options.UnitCount;
	Credits = Session.Options.Credits;
	FogOfWar = Session.Options.FogOfWar;
	BridgeDestruction = Session.Options.BridgeDestruction;
	Goodies = Session.Options.Goodies;
	MCVRedeploy = Session.Options.MCVRedeploy;
	AlliesAllowed = Session.Options.AlliesAllowed;
	HarvTruce = Session.Options.HarvTruce;
	Bases = Session.Options.Bases;
	CTF = Session.Options.CTF;
	AIPlayers = Session.Options.AIPlayers;
	AIDifficulty = Session.Options.AIDifficulty;
	ShortGame = Session.Options.ShortGame;
	SWAllowed = Session.Options.SWAllowed;
	BuildOffAlly = Session.Options.BuildOffAlly;
	CrapEngineers = Session.Options.CrapEngineers;
	GameSpeed = Session.Options.GameSpeed;
	Session.MultiplayerObserver = FALSE;
	Map.Set_Cursor_Shape(NULL);
	Map.PendingObjectPtr = NULL;
	Map.PendingObject = NULL;
	Map.PendingHouse = HOUSE_NONE;
	for (int n = 0; n < 4; n++) {
		Session.Score[n].Kills[Session.CurGame] = -1;
	}
}

// FUNCTION: GAMEMD 0x005C3B10
void MPCooperative::DrawTeamDropdown(HWND list, DynamicVectorClass<MultiMission const *> *maps, MultiMission const *selected)
{
	LobbyOpen = true;
	if (ScoreScreen == NULL) {
		ScoreScreen = new CampaignScoreClass();
	}
	SendMessageA(list, LB_RESETCONTENT, 0, 0);
	SaveListed = false;
	if (Current == NULL) {
		if (Session.Players.Count() == 2) {
			CoopCampaignClass *raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
			Current = raw ? raw->Init_For_Players(Session.Players[0]->Name, Session.Players[1]->Name) : NULL;
		}
	} else if (Session.Players.Count() != 2) {
		Current->Set_Players(L"", L"");
	}
	if (Campaigns.Count() == 0) {
		int records;
		CoopCampaignList.Get_Count(&records);
		for (int r = 0; r < records; r++) {
			CoopCampaignClass *raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
			CoopCampaignClass *campaign = raw ? raw->Init_Empty() : NULL;
			campaign->Load_Campaign(r);
			Campaigns.Add(campaign);
		}
	}
	DynamicVectorClass<wchar_t *> names;
	CoopCampaignList.Copy_Description_Names(&names);
	int count = names.Length();
	int i;
	for (i = 0; i < count; i++) {
		if (names[i] != NULL) {
			void *map;
			Campaigns[i]->Get_Map(&map, -1);
			int map_count = maps->Count();
			char name[_MAX_PATH];
			MultiMission const *found = NULL;
			sprintf(name, "%s.MAP", map);
			for (int k = 0; k < map_count; k++) {
				if (found != NULL) {
					break;
				}
				char const *scenario = (*maps)[k]->Get_Filename();
				if (_stricmp(scenario, name) == 0) {
					found = (*maps)[k];
				}
			}
			if (found != NULL) {
				wchar_t text[260];
				swprintf(text, L"%d. %s", i + 1, names[i]);
				SendMessageA(list, OD_ADDSTRINGW, 0, (LPARAM)text);
				SendMessageA(list, LB_SETITEMDATA, i, (LPARAM)found);
			} else {
				DebugString("@@@@ Could not find %s for %s\n", name, names[i]);
			}
			delete names[i];
		}
	}
	if (Current != NULL && Current->Has_Saved_Campaign() && !SaveListed) {
		char name[_MAX_PATH];
		Current->Saved_Map_Is_Undefined(name);
		strcat(name, ".MAP");
		int map_count = maps->Count();
		MultiMission const *found = NULL;
		for (int k = 0; k < map_count; k++) {
			if (found != NULL) {
				break;
			}
			char const *scenario = (*maps)[k]->Get_Filename();
			if (_stricmp(scenario, name) == 0) {
				found = (*maps)[k];
			}
		}
		if (found != NULL) {
			SendMessageA(list, OD_ADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_COOP_USE_SAVE", NULL, "D:\\ra2mdpost\\MPCoop.cpp", 0x6be));
			SendMessageA(list, LB_SETITEMDATA, i, (LPARAM)found);
			SaveListed = true;
		}
	}
	SendMessageA(list, LB_SETCURSEL, 0, 0);
}

// FUNCTION: GAMEMD 0x005C3EC0
bool MPCooperative::New_Campaign(void)
{
	CoopCampaignClass * old = Current;
	if (old) {
		old->Free_Maps();
		operator delete(old);
	}
	Current = NULL;
	CoopCampaignClass * raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
	Current = raw ? raw->Init_Empty() : NULL;
	Current->Load_Campaign(0);
	if (Session.Players.Count() == 2) {
		Current->Set_Players(Session.Players[0]->Name, Session.Players[1]->Name);
	}
	return(Current ? true : false);
}

// FUNCTION: GAMEMD 0x005C3F30
void MPCooperative::DeactivateMode(void)
{
	HWND dialog = GameoptWindow();
	if (dialog) {
		Show_Campaign_Controls(dialog, false);
		Fill_Side_Combos(dialog);
	}
	for (int i = 0; i < Session.Players.Count(); i++) {
		Session.Players[i]->Slot.ModeTeamIndex = i;
	}
}

// FUNCTION: GAMEMD 0x005C3F80
void MPCooperative::OnPlayerLeft(void)
{
	if (WS_Top_Window_ID() == IDD_CHOOSE_MAP) {
		if (SaveListed) {
			HWND list = GetDlgItem(WS_Top_Window(), IDC_SELECTMAP_LIST);
			int count = SendMessage(list, LB_GETCOUNT, 0, 0);
			if (count == LB_ERR) {
				if (Current) {
					Current->Set_Players(L"", L"");
				}
				return;
			}
			if (SendMessage(list, LB_GETCURSEL, 0, 0) == count - 1) {
				SendMessage(list, LB_SETCURSEL, count - 2, 0);
			}
			SendMessage(list, LB_DELETESTRING, count - 1, 0);
			SaveListed = false;
		}
	} else {
		if (Current && SavedCampaignChosen) {
			if (LoadedRecord) {
				Current->Load_Campaign(0);
				Current->Load_Campaign(LoadedRecord);
			} else {
				Current->Load_Campaign(1);
				Current->Load_Campaign(LoadedRecord);
			}
			void * name;
			char buffer[_MAX_PATH];
			Current->Get_Map(&name, -1);
			int n = Session.Scenarios.Count();
			sprintf(buffer, "%s.MAP", name);
			int i;
			for (i = 0; i < n; i++) {
				char const * file = Session.Scenarios[i]->Get_Filename();
				if (strcmpi(file, buffer) == 0) {
					break;
				}
			}
			Session.Options.ScenarioIndex = i;
			Scen->Scenario = i;
			Set_Scenario_Info_From_Index(i);
		}
		HWND options = GameoptWindow();
		if (options) {
			Set_Game_Mode_Item_Text(options, this);
			Set_Skirmish_Dialog_Text(options);
			Update_Network_Dialog_Preview(options);
		}
		PumpGameopts(true, true);
	}
	if (Current) {
		Current->Set_Players(L"", L"");
	}
}

// FUNCTION: GAMEMD 0x005C4110
void MPCooperative::OnPlayerJoined(void)
{
	if (Current == NULL) {
		CoopCampaignClass * raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
		Current = raw ? raw->Init_Empty() : NULL;
		Current->Load_Campaign(0);
	}
	if (Current == NULL) {
		return;
	}
	if (Session.Players.Count() == 2) {
		Current->Set_Players(Session.Players[0]->Name, Session.Players[1]->Name);
	}
	SendCampaignOptions();
	if (!Current->Has_Saved_Campaign()) {
		return;
	}
	if (WS_Top_Window_ID() == IDD_CHOOSE_MAP) {
		if (!SaveListed) {
			char buffer[_MAX_PATH];
			Current->Saved_Map_Is_Undefined(buffer);
			strcat(buffer, ".MAP");
			MultiMission * found = NULL;
			int n = Session.Scenarios.Count();
			for (int i = 0; i < n; i++) {
				if (found) {
					break;
				}
				char const * file = Session.Scenarios[i]->Get_Filename();
				if (strcmpi(file, buffer) == 0) {
					found = Session.Scenarios[i];
				}
			}
			if (!found) {
				return;
			}
			HWND list = GetDlgItem(WS_Top_Window(), IDC_SELECTMAP_LIST);
			int count = SendMessage(list, LB_GETCOUNT, 0, 0);
			if (count == LB_ERR) {
				return;
			}
			SendMessage(list, OD_ADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_COOP_USE_SAVE", NULL, "D:\\ra2mdpost\\MPCoop.cpp", 0x77a));
			SendMessage(list, LB_SETITEMDATA, count, (LPARAM)found);
			SaveListed = true;
		}
	} else {
		PMessagePrintf(-1, StringTable::LoadString("TXT_SAVE_CAMP_AVAILABLE", NULL, "D:\\ra2mdpost\\MPCoop.cpp", 0x780));
	}
}

// FUNCTION: GAMEMD 0x005C42C0
int MPCooperative::PlayerLimit(void)
{
	return(2);
}

// FUNCTION: GAMEMD 0x005C42D0
bool MPCooperative::ShowCampaignScore(void)
{
	if (ScoreScreen == NULL) {
		ScoreScreen = new CampaignScoreClass;
	}
	if (Current == NULL) {
		return(false);
	}
	DynamicVectorClass<MPlayerScoreType *> stats;
	int unused;
	Current->Get_Scores(&stats, &unused);
	CoopCampEntry * entry = NULL;
	int campaign;
	if (!Current->Get_Campaign_Type(&campaign)) {
		campaign = CAMPAIGN_NONE;
	} else {
		CoopCampaignList.Get_Campaign(campaign, &entry);
	}
	int side = SIDE_NONE;
	if (campaign == 0 || campaign == 1) {
		side = SIDE_GDI;
	} else if (campaign == 2 || campaign == 3) {
		side = SIDE_NOD;
	} else if (campaign == 4) {
		side = SIDE_CIVILIAN;
	}
	int total;
	int index;
	Current->Get_Map_Count(&total);
	Current->Get_Current_Map(&index);
	if (entry) {
		ScoreScreen->Show(stats, Scen->ElapsedTimer.Value(), index < total, side, entry->Title);
	} else {
		ScoreScreen->Show(stats, Scen->ElapsedTimer.Value(), index < total, side, L"");
	}
	while (stats.Count()) {
		if (stats[0]) {
			delete stats[0];
		}
		stats[0] = NULL;
		stats.Delete_Index(0);
	}
	bool result = AdvanceToNextMission;
	AdvanceToNextMission = false;
	return(result);
}

// FUNCTION: GAMEMD 0x005C44E0
void MPCooperative::ShowCampaignEndScore(unsigned won)
{
	if (Current == NULL) {
		return;
	}
	int total;
	int index;
	Current->Get_Map_Count(&total);
	Current->Get_Current_Map(&index);
	if ((char)won == 0) {
		return;
	}
	if (index < total) {
		return;
	}
	CampaignEndScoreClass * reporter = new CampaignEndScoreClass;
	if (reporter == NULL) {
		return;
	}
	DynamicVectorClass<MPlayerScoreType *> stats;
	int unused;
	Current->Get_Scores(&stats, &unused);
	CoopCampEntry * entry = NULL;
	int & campaign = (int &)won;
	if (!Current->Get_Campaign_Type(&campaign)) {
		campaign = CAMPAIGN_NONE;
	} else {
		CoopCampaignList.Get_Campaign(campaign, &entry);
	}
	reporter->Show(stats, unused, Options.CampDifficulty, campaign + 1, entry->Title);
	delete reporter;
	while (stats.Count()) {
		if (stats[0]) {
			delete stats[0];
		}
		stats[0] = NULL;
		stats.Delete_Index(0);
	}
}

// FUNCTION: GAMEMD 0x005C4670
int MPCooperative::AccomplishmentCode(void)
{
	int result = 0;
	if (Current == NULL) {
		return(0);
	}
	int total;
	int index;
	Current->Get_Map_Count(&total);
	Current->Get_Current_Map(&index);
	if (total == index) {
		int campaign;
		Current->Get_Campaign_Type(&campaign);
		result = 1 << campaign;
		DebugString("Woohoo!, I just finished cooperative campaign %d.  I get persistant accomplishment code 0x%032x\n", campaign, result);
	}
	return(result);
}

extern int g_GameSKU;
extern int WestwoodOnline_GameSKU_TS;
extern int WestwoodOnline_GameID;
extern int WestwoodOnline_Tournament;
extern bool GameStatisticsPacketSent;
extern Wstring g_NickName;
extern char WestwoodOnline_LoginName[];
extern int WestwoodOnline_PingTimes[];
extern char WestwoodOnline_Clan1_Players[];
extern char WestwoodOnline_Clan2_Players[];
#include "ownertalk.h"
void __fastcall PregameSetup(void);
#include "_tooltip.h"
#include "cctooltip.h"

// FUNCTION: GAMEMD 0x005C46E0
void MPCooperative::SetupRematch(void)
{
	WestwoodOnline_GameID = 0;
	WestwoodOnline_GameSKU_TS = g_GameSKU;
	WestwoodOnline_Tournament = 0;
	GameStatisticsPacketSent = false;
	strcpy(WestwoodOnline_LoginName, g_NickName.get());
	Session.HostAddress = Session.Players[HostIndex]->Address;
	wcscpy(Session.MasterPlayerName, Session.Players[HostIndex]->Name);
	Session.MasterPlayerID = -1;
	Session.House = House;
	PacketTransport->Clear_Broadcast_Addresses();
	char ip[32] = "xxx.xxx.xxx.xxx";
	for (int i = 1; i < Session.Players.Count(); i++) {
		NetNumType net;
		NetNodeType node;
		int port;
		Session.Players[i]->Address.Get_Address(net, node, (unsigned short *)&port);
		PacketTransport->Set_Broadcast_Address(ip, port);
	}
	memcpy(Session.PlayerLocalAddress, Addresses, sizeof(Addresses));
	memcpy(Session.PlayerFirewall, PlayerFirewall, sizeof(PlayerFirewall));
	memcpy(Session.PlayerPortBase, PlayerPortBase, sizeof(PlayerPortBase));
	memcpy(Session.PlayerPorts, PlayerPorts, sizeof(PlayerPorts));
	wcscpy(Session.MasterPlayerName, MasterPlayerName);
	Session.MasterPlayerID = MasterPlayerID;
	::Seed = Seed;
	Init_Random();
	DebugString("Setup Rematch: Random Seed = %d\n", ::Seed);
	BuildLevel = TechLevel;
	Session.Options.UnitCount = UnitCount;
	Session.Options.Credits = Credits;
	Session.Options.FogOfWar = FogOfWar;
	Session.Options.BridgeDestruction = BridgeDestruction;
	Session.Options.Goodies = Goodies;
	Session.Options.MCVRedeploy = MCVRedeploy;
	Session.Options.AlliesAllowed = AlliesAllowed;
	Session.Options.HarvTruce = HarvTruce;
	Session.Options.Bases = Bases;
	Session.Options.CTF = CTF;
	Session.Options.AIDifficulty = (DiffType)AIDifficulty;
	Session.Options.ShortGame = ShortGame;
	Session.Options.SWAllowed = SWAllowed;
	Session.Options.BuildOffAlly = BuildOffAlly;
	Session.Options.CrapEngineers = CrapEngineers;
	Session.Options.GameSpeed = GameSpeed;
	Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex);
	Options.GameSpeed = Session.Options.GameSpeed;
	Scen->Scenario = Session.Options.ScenarioIndex;
	switch (Session.Options.GameSpeed) {
		case 0:
			Session.MaxAhead = 40;
			Session.PrecalcDesiredFrameRate = 60;
			Session.FrameSendRate = 10;
			break;
		case 1:
			Session.MaxAhead = 40;
			Session.PrecalcDesiredFrameRate = 45;
			Session.FrameSendRate = 10;
			break;
		case 2:
			Session.MaxAhead = 30;
			Session.PrecalcDesiredFrameRate = 30;
			break;
		case 3:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 20;
			break;
		case 4:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 15;
			break;
		case 5:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 12;
			break;
		default:
			Session.MaxAhead = 10;
			Session.PrecalcDesiredFrameRate = 10;
			break;
	}
	Session.PrecalcMaxAhead = 0;
	if (!LobbyOpen) {
		Session.PrecalcDesiredFrameRate = 0;
	}
	int worst = 0;
	for (int p = 0; p < Session.Players.Count(); p++) {
		if (WestwoodOnline_PingTimes[p] > worst) {
			worst = WestwoodOnline_PingTimes[p];
		}
	}
	Session.LatencyFudge = 1;
	if (worst != 0 && worst != 1000) {
		DebugString("Max ping is %d ms\n", worst);
		if (worst > 1000) {
			Session.LatencyFudge = 2;
		} else if (worst < 600) {
			Session.LatencyFudge = 1;
		}
		int ticks = TIMER_SECOND * worst / 1000;
		ticks += 120 * ticks / 100;
		Ipx.Set_Timing(ticks, (unsigned int)-1, ticks * 8);
		if (LobbyOpen) {
			Ipx.Set_Lobby_Timing(5, (unsigned int)-1, 2 * TIMER_SECOND);
		}
		if (LobbyOpen) {
			unsigned ahead;
			switch (Session.LatencyFudge) {
				case 0:
				case 1:
					ahead = Session.MaxAhead;
					break;
				case 2:
					ahead = (Session.MaxAhead / 2) + Session.MaxAhead;
					break;
				case 3:
					ahead = Session.MaxAhead * 2;
					break;
				default:
					ahead = Session.PrecalcMaxAhead;
					break;
			}
			ahead = 10 * (ahead / 10);
			Session.PrecalcMaxAhead = ahead;
		}
	} else {
		Session.PrecalcDesiredFrameRate = 0;
		DebugString("Ping times not available\n");
	}
	Session.MaxMaxAhead = Session.MaxAhead;
	memset(Session.ConnectionStats, 0, sizeof(Session.ConnectionStats));
	WestwoodOnline_Clan1_Players[0] = 0;
	Options.GameSpeed = Session.Options.GameSpeed;
	WestwoodOnline_Clan2_Players[0] = 0;
	PregameSetup();
	DoList.Init();
	OutList.Init();
	ToolTips->Activate(false);
	DebugString("@@@@ Before destroying connections players.count() = %d\n", Session.Players.Count());
	while (Ipx.Num_Connections()) {
		Ipx.Delete_Connection(Ipx.Connection_ID(0));
	}
	if (Session.ViaPacketRouter) {
		if (Ipx.LobbyChannel) {
			OwnerTalk.Send_Shutdown();
		}
		Session.ViaPacketRouter = false;
	}
	DebugString("@@@@ After destroying connections players.count() = %d\n", Session.Players.Count());
}

// FUNCTION: GAMEMD 0x005C4CA0
void MPCooperative::RestorePlayers(void)
{
	Clear_Vector(&Session.Players);
	Session.NumPlayers = 0;
	for (int n = 0; n < Names.Count(); n++) {
		for (int i = 0; i < Houses.Count(); i++) {
			if (wcsicmp(Houses[i]->UIName, Names[n]->Name) == 0) {
				Names[n]->Slot.HouseIndex = i;
				NodeNameType * node = new NodeNameType;
				wcscpy(node->Name, Names[n]->Name);
				node->Slot.Clan = Names[n]->Slot.Clan;
				node->Slot.Country = Names[n]->Slot.Country;
				node->Slot.ColorIdx = Names[n]->Slot.ColorIdx;
				strcpy(node->Player.Serial, Names[n]->Player.Serial);
				node->Slot.InitialCountry = Names[n]->Slot.InitialCountry;
				node->Slot.InitialColor = Names[n]->Slot.InitialColor;
				node->Slot.ModeTeamIndex = Names[n]->Slot.ModeTeamIndex;
				node->Slot.Time = Names[n]->Slot.Time;
				node->Slot.Status = Names[n]->Slot.Status;
				node->Slot.Clan = Names[n]->Slot.Clan;
				NetNumType net;
				NetNodeType host;
				unsigned short port;
				Names[n]->Address.Get_Address(net, host, &port);
				node->Address.Set_Address(net, host, port);
				Session.Players.Add(node);
				Session.NumPlayers++;
				break;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005C4E90
bool MPCooperative::vt_entry_B4(DynamicVectorClass<int> list, int * out)
{
	*out = 0;
	if (Current) {
		return(true);
	} else {
		return(false);
	}
}

// FUNCTION: GAMEMD 0x005C4EE0
bool MPCooperative::IsCooperative(void)
{
	return(true);
}

// FUNCTION: GAMEMD 0x005C4EF0
bool MPCooperative::IsCampaignMode(void)
{
	return(true);
}

// FUNCTION: GAMEMD 0x005C4F00
bool MPCooperative::AreObserversAllowed(void)
{
	return(false);
}

// SYNTHETIC: GAMEMD 0x005C4F10
// ??_GMPCooperative@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x005C4F30
// ??0?$DynamicVectorClass@PAUMPlayerScoreType@@@@QAE@ABV0@@Z
// SYNTHETIC: GAMEMD 0x005C4FC0
// ??_G?$DynamicVectorClass@PAUMPlayerScoreType@@@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x005C5010
// ?Clear@?$DynamicVectorClass@PAUMPlayerScoreType@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005C5040
// ?ID@?$DynamicVectorClass@PAUMPlayerScoreType@@@@UAEHPBQAUMPlayerScoreType@@@Z
// TEMPLATE: GAMEMD 0x005C5060
// ?GetItem@?$VectorClass@PAUMPlayerScoreType@@@@UBEPAUMPlayerScoreType@@H@Z

// TEMPLATE: GAMEMD 0x005C5070
// ?Clear@?$DynamicVectorClass@PAUNodeNameType@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005C50A0
// ?ID@?$DynamicVectorClass@PAUNodeNameType@@@@UAEHPBQAUNodeNameType@@@Z
// TEMPLATE: GAMEMD 0x005C50C0
// ?GetItem@?$VectorClass@PAUNodeNameType@@@@UBEPAUNodeNameType@@H@Z

// TEMPLATE: GAMEMD 0x005C50D0
// ?Clear@?$DynamicVectorClass@PAVCoopCampaignClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005C5100
// ?ID@?$DynamicVectorClass@PAVCoopCampaignClass@@@@UAEHPBQAVCoopCampaignClass@@@Z
// TEMPLATE: GAMEMD 0x005C5120
// ?GetItem@?$VectorClass@PAVCoopCampaignClass@@@@UBEPAVCoopCampaignClass@@H@Z
// TEMPLATE: GAMEMD 0x005C5130
// ??8?$VectorClass@PAUMPlayerScoreType@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x005C5170
// ?Resize@?$VectorClass@PAUMPlayerScoreType@@@@UAE_NHPBQAUMPlayerScoreType@@@Z
// TEMPLATE: GAMEMD 0x005C5220
// ?Clear@?$VectorClass@PAUMPlayerScoreType@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005C5250
// ?ID@?$VectorClass@PAUMPlayerScoreType@@@@UAEHABQAUMPlayerScoreType@@@Z
// TEMPLATE: GAMEMD 0x005C5290
// ?ID@?$VectorClass@PAUMPlayerScoreType@@@@UAEHPBQAUMPlayerScoreType@@@Z
// TEMPLATE: GAMEMD 0x005C52B0
// ?Resize@?$DynamicVectorClass@PAUMPlayerScoreType@@@@UAE_NHPBQAUMPlayerScoreType@@@Z
// TEMPLATE: GAMEMD 0x005C5360
// ?ID@?$DynamicVectorClass@PAUMPlayerScoreType@@@@UAEHABQAUMPlayerScoreType@@@Z

// TEMPLATE: GAMEMD 0x005C5390
// ??8?$VectorClass@PAUNodeNameType@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x005C53D0
// ?Resize@?$VectorClass@PAUNodeNameType@@@@UAE_NHPBQAUNodeNameType@@@Z
// TEMPLATE: GAMEMD 0x005C5480
// ?Clear@?$VectorClass@PAUNodeNameType@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005C54B0
// ?ID@?$VectorClass@PAUNodeNameType@@@@UAEHABQAUNodeNameType@@@Z
// TEMPLATE: GAMEMD 0x005C54F0
// ?ID@?$VectorClass@PAUNodeNameType@@@@UAEHPBQAUNodeNameType@@@Z
// TEMPLATE: GAMEMD 0x005C5510
// ?Resize@?$DynamicVectorClass@PAUNodeNameType@@@@UAE_NHPBQAUNodeNameType@@@Z
// TEMPLATE: GAMEMD 0x005C55C0
// ?ID@?$DynamicVectorClass@PAUNodeNameType@@@@UAEHABQAUNodeNameType@@@Z
// TEMPLATE: GAMEMD 0x005C55F0
// ??8?$VectorClass@PAVCoopCampaignClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x005C5630
// ?Resize@?$VectorClass@PAVCoopCampaignClass@@@@UAE_NHPBQAVCoopCampaignClass@@@Z
// TEMPLATE: GAMEMD 0x005C56E0
// ?Clear@?$VectorClass@PAVCoopCampaignClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005C5710
// ?ID@?$VectorClass@PAVCoopCampaignClass@@@@UAEHABQAVCoopCampaignClass@@@Z
// TEMPLATE: GAMEMD 0x005C5750
// ?ID@?$VectorClass@PAVCoopCampaignClass@@@@UAEHPBQAVCoopCampaignClass@@@Z
// TEMPLATE: GAMEMD 0x005C5770
// ?Resize@?$DynamicVectorClass@PAVCoopCampaignClass@@@@UAE_NHPBQAVCoopCampaignClass@@@Z
// TEMPLATE: GAMEMD 0x005C5820
// ?ID@?$DynamicVectorClass@PAVCoopCampaignClass@@@@UAEHABQAVCoopCampaignClass@@@Z
// SYNTHETIC: GAMEMD 0x005C5850
// ??_G?$VectorClass@PAUMPlayerScoreType@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005C58A0
// ??_G?$VectorClass@PAUNodeNameType@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005C58F0
// ??_G?$DynamicVectorClass@PAUNodeNameType@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005C5940
// ??_G?$VectorClass@PAVCoopCampaignClass@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005C5990
// ??_G?$DynamicVectorClass@PAVCoopCampaignClass@@@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x005C59E0
// ??0?$VectorClass@PAUMPlayerScoreType@@@@QAE@HPBQAUMPlayerScoreType@@@Z
// TEMPLATE: GAMEMD 0x005C5A30
// ??0?$VectorClass@PAUNodeNameType@@@@QAE@HPBQAUNodeNameType@@@Z
// TEMPLATE: GAMEMD 0x005C5A80
// ??0?$VectorClass@PAVCoopCampaignClass@@@@QAE@HPBQAVCoopCampaignClass@@@Z
