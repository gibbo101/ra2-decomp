// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "globals.h"
#include "geometry.h"
#include "coopcamp.h"
#include "goptions.h"
#include "house.h"
#include "scenario.h"
#include "houstype.h"
#include "ipxmgr.h"
#include "multiplayer.h"
#include "session.h"
#include <windows.h>
#undef LoadString
#include <stddef.h>
#include <wchar.h>
#include <string.h>
#include "stringtable.h"
#include "ownrdraw.h"
#include "resources/resource_ids.h"
#include "ra2enums.h"
#include "wolopt.h"

// SYNTHETIC: GAMEMD 0x0046D120 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x0046D150 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x0046D170 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x0046D190 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x0046D1B0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x0046D1D0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x0046D1F0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x0046D230 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x0046D260 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x0046D290 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x0046D2C0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x0046D2D0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x0046D2F0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x0046D310 SYMBOL
// _$E49

int CampaignScoreTime;
char * CampScoreHostPCX = "wolhost.pcx";
char * CampScoreAcceptPCX = "wolacpt.pcx";
int CampaignScoreDifficulty = -1;

#include "campaignscore.h"

// FUNCTION: GAMEMD 0x0046D330
CampaignScoreClass::CampaignScoreClass(void)
{
	Field4 = 0;
	CampaignScoreTime = 0;
	CampaignScoreDifficulty = -1;
}

// FUNCTION: GAMEMD 0x0046D350
CampaignScoreClass::~CampaignScoreClass(void)
{
}

// FUNCTION: GAMEMD 0x0046D360
void __fastcall Campaign_Score_Format_Time(wchar_t * buffer, int seconds)
{
	if (buffer != NULL) {
		if (seconds / 3600 > 99) {
			seconds = 359999;
		}
		int hours = seconds / 3600;
		seconds -= hours * 3600;
		int minutes = seconds / 60;
		seconds -= minutes * 60;
		swprintf(buffer, StringTable::LoadString("TXT_TIME_FORMAT_HOURS", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0xa9), hours, minutes, seconds);
	}
}

bool __fastcall Is_Real_Player(NodeNameType * slot);
bool __fastcall Is_AI_Entry(NodeNameType * slot);
bool PlayerReadyFlags[MAX_PLAYERS];

// FUNCTION: GAMEMD 0x0046D400
void __fastcall Campaign_Score_Reset_Ready(int count)
{
	memset(PlayerReadyFlags, true, sizeof(PlayerReadyFlags));
	if (count > 0) {
		memset(PlayerReadyFlags, 0, count);
	}
}

// FUNCTION: GAMEMD 0x0046D430
void Campaign_Score_Unready_Players(void)
{
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		if (Is_Real_Player(Session.Slots[i])) {
			PlayerReadyFlags[i] = false;
		}
	}
}

// FUNCTION: GAMEMD 0x0046D460
bool Campaign_Score_All_Ready(void)
{
	int i;
	for (i = 0; i < ARRAY_SIZE(PlayerReadyFlags); i++) {
		if (!PlayerReadyFlags[i]) {
			break;
		}
	}
	return i == ARRAY_SIZE(PlayerReadyFlags);
}

// FUNCTION: GAMEMD 0x0046D480
void __fastcall Set_Flag(int index, bool value)
{
	PlayerReadyFlags[index] = value;
}

// FUNCTION: GAMEMD 0x0046D490
bool __fastcall Get_Flag(int index)
{
	return PlayerReadyFlags[index];
}

extern NodeNameType * LobbyOpenEntry;
extern NodeNameType * LobbyClosedEntry;
extern NodeNameType * LobbyWaitingEntry;
extern NodeNameType * LobbyObserverEntry;

bool Is_Host(void);
#include "dbgprint.h"
char * __fastcall Wide_To_Narrow(wchar_t const * text);
HWND WS_Find_Dialog(int id);

// FUNCTION: GAMEMD 0x0046D4A0
void Campaign_Score_Send_Options(void)
{
	GlobalPacketType packet;
	packet.Command = NET_COOP_OPTIONS;
	strcpy(packet.Name, Session.Handle);
	if (Is_Host()) {
		DebugString("Sending Campaign Options...\n");
		packet.CampaignOptions.Difficulty = (char)Options.CampDifficulty;
		for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
			if (Session.Slots[i] != NULL && Session.Slots[i] != LobbyOpenEntry && Session.Slots[i] != LobbyClosedEntry) {
				packet.CampaignOptions.Start[i] = Session.Slots[i]->Get_Start();
				packet.CampaignOptions.Country[i] = Session.Slots[i]->Get_Country();
				packet.CampaignOptions.Color[i] = Session.Slots[i]->Get_Color();
			} else {
				packet.CampaignOptions.Color[i] = packet.CampaignOptions.Country[i] = packet.CampaignOptions.Start[i] = -1;
			}
			char * name = Wide_To_Narrow(Session.Slots[i]->Name);
			DebugString("Player %i %s: Start %i, Country %i, Color %i\n", i, name, packet.CampaignOptions.Start[i], packet.CampaignOptions.Country[i], packet.CampaignOptions.Color[i]);
			packet.CampaignOptions.AICountry[i] = Session.Options.AISlots.Countries[i];
			packet.CampaignOptions.AIColor[i] = Session.Options.AISlots.Colors[i];
			packet.CampaignOptions.AIDifficulty[i] = Session.Options.AISlots.Difficulties[i];
			packet.CampaignOptions.AIStart[i] = Session.Options.AISlots.Starts[i];
			packet.CampaignOptions.AIAlly[i] = Session.Options.AISlots.Allies[i];
			DebugString("AI %i: Difficulty %i, Country %i, Color %i, Start %i, Ally %i\n", i, packet.CampaignOptions.AIDifficulty[i], packet.CampaignOptions.AICountry[i], packet.CampaignOptions.AIColor[i], packet.CampaignOptions.AIStart[i], packet.CampaignOptions.AIAlly[i]);
		}
		for (int j = 1; j < ARRAY_SIZE(Session.Slots); j++) {
			if (Session.Slots[j] != NULL && Is_Real_Player(Session.Slots[j])) {
				Ipx.Send_Global_Message_To_Name(&packet, sizeof(GlobalPacketType), 1, Session.Slots[j]->Name);
				Ipx.Service();
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0046D650
bool Campaign_Score_Decode_Options(void)
{
	bool changed = false;
	if (Session.GPacket.Command == NET_COOP_OPTIONS) {
		DebugString("Decoding Campaign Options...\n");
		int difficulty = Session.GPacket.CampaignOptions.Difficulty;
		if (Options.CampDifficulty != difficulty) {
			changed = true;
		}
		Options.CampDifficulty = difficulty;
		HWND dialog = WS_Find_Dialog(IDD_CAMPAIGN_SCORE);
		if (dialog != NULL) {
			HWND item = GetDlgItem(dialog, IDC_CAMPAIGN_DIFFICULTY);
			if (item != NULL) {
				PostMessage(item, TBM_SETPOS, TRUE, Options.CampDifficulty);
			}
		}
		for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
			if (Session.Slots[i] != NULL && Session.Slots[i] != LobbyOpenEntry && Session.Slots[i] != LobbyClosedEntry) {
				int start = Session.GPacket.CampaignOptions.Start[i];
				if (Session.Slots[i]->Get_Start() != start) {
					changed = true;
				}
				Session.Slots[i]->Set_Start(start);
				int country = Session.GPacket.CampaignOptions.Country[i];
				if (Session.Slots[i]->Get_Country() != country) {
					changed = true;
				}
				Session.Slots[i]->Set_Country(country);
				int color = Session.GPacket.CampaignOptions.Color[i];
				if (Session.Slots[i]->Get_Color() != color) {
					changed = true;
				}
				Session.Slots[i]->Set_Color(color);
			}
			char * name = Wide_To_Narrow(Session.Slots[i]->Name);
			DebugString("Player %i %s: Start %i, Country %i, Color %i\n", i, name, Session.Slots[i]->Get_Start(), Session.Slots[i]->Get_Country(), Session.Slots[i]->Get_Color());
			if (Session.Options.AISlots.Countries[i] != Session.GPacket.CampaignOptions.AICountry[i]) {
				changed = true;
			}
			Session.Options.AISlots.Countries[i] = Session.GPacket.CampaignOptions.AICountry[i];
			if (Session.Options.AISlots.Colors[i] != Session.GPacket.CampaignOptions.AIColor[i]) {
				changed = true;
			}
			Session.Options.AISlots.Colors[i] = Session.GPacket.CampaignOptions.AIColor[i];
			if (Session.Options.AISlots.Difficulties[i] != Session.GPacket.CampaignOptions.AIDifficulty[i]) {
				changed = true;
			}
			Session.Options.AISlots.Difficulties[i] = Session.GPacket.CampaignOptions.AIDifficulty[i];
			if (Session.Options.AISlots.Starts[i] != Session.GPacket.CampaignOptions.AIStart[i]) {
				changed = true;
			}
			Session.Options.AISlots.Starts[i] = Session.GPacket.CampaignOptions.AIStart[i];
			if (Session.Options.AISlots.Allies[i] != Session.GPacket.CampaignOptions.AIAlly[i]) {
				changed = true;
			}
			Session.Options.AISlots.Allies[i] = Session.GPacket.CampaignOptions.AIAlly[i];
			DebugString("AI %i: Difficulty %i, Country %i, Color %i, Start %i, Ally %i\n", i, Session.Options.AISlots.Difficulties[i], Session.Options.AISlots.Countries[i], Session.Options.AISlots.Colors[i], Session.Options.AISlots.Starts[i], Session.Options.AISlots.Allies[i]);
		}
	}
	return changed;
}

// FUNCTION: GAMEMD 0x0046D810
void Campaign_Score_Send_Slot(void)
{
	GlobalPacketType packet;
	packet.Command = NET_COOP_SLOT;
	strcpy(packet.Name, Session.Handle);
	packet.CampaignSlot.Start = Session.Players[0]->Get_Start();
	packet.CampaignSlot.Country = Session.Players[0]->Get_Country();
	packet.CampaignSlot.Color = Session.Players[0]->Get_Color();
	if (Session.Slots[0] != NULL) {
		Ipx.Send_Global_Message_To_Name(&packet, sizeof(GlobalPacketType), 1, Session.Slots[0]->Name);
		Ipx.Service();
	}
}

wchar_t * __fastcall Narrow_To_Wide(char const * text);
bool __fastcall Color_Entry_Taken(int index);
bool __fastcall Start_Entry_Taken(int slot);

inline wchar_t * _Sender_Name(void)
{
	return Narrow_To_Wide(Session.GPacket.Name);
}

// FUNCTION: GAMEMD 0x0046D8B0
bool Campaign_Score_Decode_Slot(void)
{
	bool changed = false;
	int index = -1;
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		wchar_t const * name = _Sender_Name();
		if (wcscmp(name, Session.Slots[i]->Name) == 0) {
			index = i;
			break;
		}
	}
	if (index == -1) return false;
	if (Session.Slots[index]->Get_Country() != Session.GPacket.CampaignSlot.Country) changed = true;
	if (Session.MPGameMode != NULL) {
		if (Session.MPGameMode->IsCountryAllowed(Session.GPacket.CampaignSlot.Country)) {
			Session.Slots[index]->Set_Country(Session.GPacket.CampaignSlot.Country);
		} else if (Session.MPGameMode != NULL && !Session.MPGameMode->IsCountryAllowed(Session.Slots[index]->Get_Country())) {
			Session.Slots[index]->Set_Country(Session.MPGameMode->DefaultCountry());
		}
	}
	if (Session.Slots[index]->Get_Color() != Session.GPacket.CampaignSlot.Color) changed = true;
	if (Color_Entry_Taken(Session.GPacket.CampaignSlot.Color)) {
		if (Session.Slots[index]->Get_Color() != Session.GPacket.CampaignSlot.Color) {
			Session.Slots[index]->Set_Color(LOBBY_RANDOM);
			changed = true;
		}
	} else {
		Session.Slots[index]->Set_Color(Session.GPacket.CampaignSlot.Color);
	}
	if (Session.Slots[index]->Get_Color() != Session.GPacket.CampaignSlot.Start) changed = true;
	if (Start_Entry_Taken(Session.GPacket.CampaignSlot.Start)) {
		if (Session.Slots[index]->Get_Start() != Session.GPacket.CampaignSlot.Start) {
			Session.Slots[index]->Set_Start(LOBBY_RANDOM);
		}
	} else {
		Session.Slots[index]->Set_Start(Session.GPacket.CampaignSlot.Start);
	}
	return changed;
}

int __fastcall Campaign_Score_Name_Control_Id(int index);
int __fastcall Player_Side_Combo_ID(int index);
int __fastcall Player_Color_Combo_ID(int index);
int __fastcall Player_Start_Combo_ID(int index);
void __fastcall Select_Side_Combo(HWND dialog, int combo, int wanted);

// FUNCTION: GAMEMD 0x0046DA20
void __fastcall Campaign_Score_Set_Number(HWND dialog, int id, int value)
{
	wchar_t text[32];
	swprintf(text, L"%d", value);
	HWND item = GetDlgItem(dialog, id);
	SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
}

// FUNCTION: GAMEMD 0x0046DA70
void CampaignScoreClass::Compute_Scores(void)
{
	Session.NumScores = 0;
	int count = Houses.Count();
	for (int i = 0; i < count; i++) {
		HouseClass * house = Houses[i];
		if (house && house->Class->IsMultiplayPassive != true && house->Is_Human_Player()) {
			int index = Session.NumScores++;
			Session.Score[index].Wins = 0;
			wcscpy(Session.Score[index].Name, house->UIName);
			Session.Score[index].Lost[0] = 0;
			Session.Score[index].Kills[0] = 0;
			Session.Score[index].Built[0] = 0;
			Session.Score[index].Score[0] = 0;
			Session.Score[index].Scheme = house->Scheme;
			if (!house->IsDefeated) {
				Session.Score[index].Wins = Session.Score[index].Wins + 1;
				Session.Winner = index;
			}
			int kills = 0;
			int k;
			for (k = 0; k < ARRAY_SIZE(house->UnitsKilled); k++) {
				kills += house->UnitsKilled[k];
			}
			for (k = 0; k < ARRAY_SIZE(house->BuildingsKilled); k++) {
				kills += house->BuildingsKilled[k];
			}
			Session.Score[index].Kills[0] = kills;
			Session.Score[index].Lost[0] = house->UnitsLost + house->BuildingsLost;
			int built = house->ABQuantity.Total();
			built += house->AUQuantity.Total();
			built += house->AIQuantity.Total();
			built += house->AAQuantity.Total();
			Session.Score[index].Built[0] = house->UnitsLost + built + house->BuildingsLost;
			if (house->PointTotal > 0) {
				Session.Score[index].Score[0] += house->PointTotal;
			}
			char const * result = Session.Score[index].Wins > 0 ? "Winner" : "Loser";
			DebugString("%s: %s\n Scheme: %d\n Lost = %d\n Kills = %d\n Built = %d\n Score = %d\n",
				Session.Score[index].Name, result, Session.Score[index].Scheme, Session.Score[index].Lost[0], Session.Score[index].Kills[0], Session.Score[index].Built[0], Session.Score[index].Score[0]);
		}
	}
}

extern MPlayerScoreType * CampaignScoreRows[];

int __cdecl Score_Compare(void const * a, void const * b);

// FUNCTION: GAMEMD 0x0046DC50
void Campaign_Score_Sort(void)
{
	int count = Session.NumScores;
	for (int i = 0; i < count; i++) {
		CampaignScoreRows[i] = &Session.Score[i];
	}
	if (count > 1) {
		qsort(CampaignScoreRows, count, sizeof(CampaignScoreRows[0]), Score_Compare);
	}
}

// FUNCTION: GAMEMD 0x0046DC90
int __cdecl Score_Compare(void const * a, void const * b)
{
	MPlayerScoreType * first = *(MPlayerScoreType * const *)a;
	MPlayerScoreType * second = *(MPlayerScoreType * const *)b;
	if (first->Score[0] == second->Score[0]) {
		return 0;
	}
	return first->Score[0] > second->Score[0] ? -1 : 1;
}

// FUNCTION: GAMEMD 0x0046DCC0
void __fastcall Campaign_Score_Enable_Other_Players(HWND dialog, bool enable)
{
	HWND item;
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		if (Is_Real_Player(Session.Slots[i]) && i != Session.LocalSlot) {
			item = GetDlgItem(dialog, Campaign_Score_Name_Control_Id(i));
			EnableWindow(item, enable);
			item = GetDlgItem(dialog, Player_Side_Combo_ID(i));
			EnableWindow(item, enable);
			item = GetDlgItem(dialog, Player_Color_Combo_ID(i));
			EnableWindow(item, enable);
			item = GetDlgItem(dialog, Player_Start_Combo_ID(i));
			EnableWindow(item, enable);
		}
	}
}

// FUNCTION: GAMEMD 0x0046DD70
void __fastcall Campaign_Score_Enable_Local_Player(HWND dialog, bool enable)
{
	HWND item;
	item = GetDlgItem(dialog, Campaign_Score_Name_Control_Id(Session.LocalSlot));
	EnableWindow(item, enable);
	item = GetDlgItem(dialog, Player_Side_Combo_ID(Session.LocalSlot));
	EnableWindow(item, enable);
	item = GetDlgItem(dialog, Player_Color_Combo_ID(Session.LocalSlot));
	EnableWindow(item, enable);
	item = GetDlgItem(dialog, Player_Start_Combo_ID(Session.LocalSlot));
	EnableWindow(item, enable);
	if (Is_Host()) {
		item = GetDlgItem(dialog, IDC_CAMPAIGN_DIFFICULTY);
		if (item != NULL) {
			EnableWindow(item, enable);
			InvalidateRect(item, NULL, FALSE);
		}
	}
}

// FUNCTION: GAMEMD 0x0046DE20
void __fastcall Campaign_Score_Show_Setup(HWND dialog, int show)
{
	HWND item = GetDlgItem(dialog, IDC_CAMPAIGN_DIFFICULTY);
	if (item != NULL) {
		ShowWindow(item, show);
		InvalidateRect(item, NULL, FALSE);
	}
	item = GetDlgItem(dialog, IDC_CAMPAIGN_DESCRIPTION);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_CAMPAIGN_EASY);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_CAMPAIGN_NORMAL);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_CAMPAIGN_HARD);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_CAMPAIGN_NEXT_LABEL);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_CAMPAIGN_NEXT_MISSION);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_READY1);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_READY2);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_PLAYER1);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_PLAYER2);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_FLAG1);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_FLAG2);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_SIDE1);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_SIDE2);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_COLOR1);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_COLOR2);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_START1);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_START2);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_CAMPAIGN_OK);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_SCENARIONAME);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, IDC_TOP_PANEL_ANIMATION);
	if (item != NULL) {
		if (show == 0) {
			ShowWindow(item, SW_SHOWNORMAL);
		} else {
			ShowWindow(item, SW_HIDE);
		}
	}
	item = GetDlgItem(dialog, IDC_PREVIEW_FRAME);
	if (item != NULL) {
		ShowWindow(item, show);
	}
}

#include "netshare.h"
#include "scheme.h"

static int CampaignControls[MAX_PLAYERS][6] = {
	{ IDC_CAMPAIGN_PLAYER1, IDC_CAMPAIGN_KILLS1, IDC_CAMPAIGN_LOST1, IDC_CAMPAIGN_BUILT1, IDC_CAMPAIGN_SCORE1, IDC_CAMPAIGN_STATUS1 },
	{ IDC_CAMPAIGN_PLAYER2, IDC_CAMPAIGN_KILLS2, IDC_CAMPAIGN_LOST2, IDC_CAMPAIGN_BUILT2, IDC_CAMPAIGN_SCORE2, IDC_CAMPAIGN_STATUS2 },
};

bool LocalPlayerReady;
bool HasNextMission;
bool AdvanceToNextMission;
bool DifficultyTimerPending;
bool DifficultyUpdatePending;
bool DifficultyControlInitialized;
namespace OwnerDraw { void Display_Dialog(HWND window); }
namespace OwnerDraw {
	int __fastcall Default_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
}
namespace OwnerDraw {
	BOOL CALLBACK SetUserData2(HWND window, LPARAM lparam);
}
void Slide_Pending_Dialog(HWND dialog);
WideWstring __fastcall Limit_Name_Text(HWND edit);
void __cdecl PMessagePrintf(int color, wchar_t const * text, ...);
unsigned int __fastcall Compute_Name_CRC_W(wchar_t * name);
void __fastcall Set_Slot_Country(HWND dialog, int combo);
void __fastcall Set_Slot_Color(HWND dialog, int combo);
void __fastcall Set_Slot_Start(HWND dialog, int combo);
static void __fastcall Campaign_Score_Update_Names(HWND dialog);
void __fastcall Campaign_Score_Update_Countries(HWND dialog);
void __fastcall Campaign_Score_Update_Colors(HWND dialog);
void __fastcall Campaign_Score_Update_Starts(HWND dialog);
void __fastcall Campaign_Score_Update_Ready_Icons(HWND dialog);
void __fastcall Campaign_Score_Update_Buttons(HWND dialog);
void Init_Color_Entries(void);
void __fastcall Fill_Color_Combos(HWND dialog);
void Init_Start_Entries(void);
void __fastcall Select_Player_Color(HWND dialog, int side);
void __fastcall Set_Start_Entry_Count(int count);
void Set_Game_Mode_Item_Text(HWND dialog, MultiplayerGameMode * mode);
void __fastcall Set_Top_Panel_Animation_Flag(HWND dialog);
void __fastcall Set_Skirmish_Dialog_Text(HWND dialog);
void __fastcall Load_Random_Map_Preview(HWND dialog);
void __fastcall Clear_Top_Panel_Animation_Flag(HWND dialog);
void __fastcall Darken_Surface(Surface * surface, bool update);

inline void _Set_Text(HWND dialog, int id, wchar_t const * text)
{
	HWND item = GetDlgItem(dialog, id);
	SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
}

inline void _Enable_Item(HWND dialog, int id, BOOL enable)
{
	EnableWindow(GetDlgItem(dialog, id), enable);
}

inline void _Send_To_Players(NetCommandType command)
{
	GlobalPacketType packet;
	memset(&packet, 0, sizeof(packet));
	packet.Command = command;
	strcpy(packet.Name, Wide_To_Narrow(Session.Players[0]->Name));
	for (int i = 1; i < Session.Players.Count(); i++) {
		Ipx.Send_Global_Message_To_Name(&packet, offsetof(GlobalPacketType, GameInfo), 1, Session.Players[i]->Name);
		Ipx.Service();
	}
}

inline void _Refresh_Dialog(HWND window = NULL)
{
	if (window == NULL) {
		window = WS_Find_Dialog(IDD_CAMPAIGN_SCORE);
	}
	if (window != NULL) {
		Campaign_Score_Update_Names(window);
		Campaign_Score_Update_Countries(window);
		Campaign_Score_Update_Colors(window);
		Campaign_Score_Update_Starts(window);
		Campaign_Score_Update_Ready_Icons(window);
		Campaign_Score_Update_Buttons(window);
	}
}

inline void _Send_Message(HWND window, int printcolor, int color)
{
	wchar_t message[112];

	HWND item = GetDlgItem(window, IDC_INPUT);
	SendMessage(item, OD_GETTEXTW, ARRAY_SIZE(message) - 1, (LPARAM)message);
	message[ARRAY_SIZE(message) - 1] = 0;
	int len = wcslen(message);
	item = GetDlgItem(window, IDC_INPUT);
	SendMessage(item, OD_SETTEXTW, 0, (LPARAM)L"");
	InvalidateRect(window, NULL, TRUE);

	if (len > 2) {
		PMessagePrintf(printcolor, L"[%s] %s", Narrow_To_Wide(Session.Handle), message);
		GlobalPacketType gpacket;
		memset(&gpacket, 0, sizeof(gpacket));
		gpacket.Command = NET_MESSAGE;
		strcpy(gpacket.Name, Session.Handle);
		wcscpy((wchar_t *)gpacket.Message.Buf, message);
		gpacket.Message.Color = color;
		gpacket.Message.NameCRC = Compute_Name_CRC_W(Session.GameName);
		int count = Session.Players.Count();
		for (int i = 1; i < count; i++) {
			if (Session.Players[i] != NULL) {
				Ipx.Send_Global_Message_To_Name(&gpacket, sizeof(GlobalPacketType), 1, Session.Players[i]->Name);
				Ipx.Service();
			}
		}
	}
}

// Timers of the co-op campaign score dialog.
#define OPTIONS_TIMER	0
#define PING_TIMER		1

// FUNCTION: GAMEMD 0x0046DFD0
BOOL CALLBACK Campaign_Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	wchar_t text[32];
	HWND item;
	int i;
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc != 0) {
		return rc;
	}
	int * result = (int *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case OD_SUBCLASSED:
			DifficultyControlInitialized = false;
			if (HasNextMission) {
				for (i = 0; i < ARRAY_SIZE(Session.Options.AISlots.Countries); i++) {
					Session.Options.AISlots.Countries[i] = Session.Options.AISlots.Colors[i] = -1;
				}
				Init_Color_Entries();
				Fill_Color_Combos(window);
				for (i = 0; i < ARRAY_SIZE(Session.Options.AISlots.Starts); i++) {
					Session.Options.AISlots.Starts[i] = LOBBY_RANDOM;
					if (Is_Real_Player(Session.Slots[i])) {
						Session.Slots[i]->Set_Start(LOBBY_RANDOM);
					}
				}
				Init_Start_Entries();
				for (i = 0; i < Session.Players.Count(); i++) {
					if (Session.Slots[i] != NULL && wcscmp(Narrow_To_Wide(Session.Handle), Session.Slots[i]->Name) == 0) {
						Session.LocalSlot = i;
					}
				}
				Select_Player_Color(window, Session.LocalSlot);
				if (Session.MPGameMode != NULL) {
					Session.MPGameMode->InitCampaignScoreDialog(window);
				}
				item = GetDlgItem(window, IDC_CAMPAIGN_DIFFICULTY);
				if (item != NULL) {
					PostMessage(item, OD_TRACKNUMBERS, 0, 0);
					PostMessage(item, TBM_SETRANGE, TRUE, MAKELONG(0, OptionsClass::MAX_DIFFICULTY_SETTING - 1));
					PostMessage(item, TBM_SETPOS, TRUE, Options.CampDifficulty);
				}
				Campaign_Score_Enable_Other_Players(window, false);
				if (!Is_Host()) {
					Campaign_Score_Send_Slot();
				}
				_Refresh_Dialog(window);
				Campaign_Score_Show_Setup(window, SW_SHOW);
			} else {
				for (i = 0; i < ARRAY_SIZE(Session.Options.AISlots.Countries); i++) {
					Session.Options.AISlots.Countries[i] = Session.Options.AISlots.Colors[i] = -1;
				}
				Init_Color_Entries();
				for (i = 0; i < ARRAY_SIZE(Session.Options.AISlots.Starts); i++) {
					Session.Options.AISlots.Starts[i] = LOBBY_RANDOM;
					if (Is_Real_Player(Session.Slots[i])) {
						Session.Slots[i]->Set_Start(LOBBY_RANDOM);
					}
				}
				Init_Start_Entries();
				Campaign_Score_Show_Setup(window, SW_HIDE);
			}
			SetTimer(window, PING_TIMER, 20000, NULL);
		case WM_INITDIALOG:
			_Set_Text(window, IDC_CAMPAIGN_NEXT_MISSION, Session.Options.ScenarioDescription);
			Campaign_Score_Format_Time(text, CampaignScoreTime / TIMER_SECOND);
			_Set_Text(window, IDC_CAMPAIGN_TIME, text);
			Campaign_Score_Reset_Ready(0);
			Campaign_Score_Unready_Players();
			for (i = 0; i < Session.NumScores; i++) {
				ColorScheme * scheme = ColorSchemes[CampaignScoreRows[i]->Scheme];
				RGBClass rgb = scheme->HSV;
				COLORREF color = RGB(rgb.Get_Red(), rgb.Get_Green(), rgb.Get_Blue());
				int id = CampaignControls[i][0];
				wchar_t * name = CampaignScoreRows[i]->Name;
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETTEXTW, 0, (LPARAM)name);
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
				id = CampaignControls[i][1];
				Campaign_Score_Set_Number(window, id, CampaignScoreRows[i]->Kills[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
				id = CampaignControls[i][2];
				Campaign_Score_Set_Number(window, id, CampaignScoreRows[i]->Lost[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
				id = CampaignControls[i][3];
				Campaign_Score_Set_Number(window, id, CampaignScoreRows[i]->Built[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
				id = CampaignControls[i][4];
				Campaign_Score_Set_Number(window, id, CampaignScoreRows[i]->Score[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
				bool found = false;
				int j;
				for (j = 0; j < ARRAY_SIZE(Session.Slots); j++) {
					if (wcscmp(Session.Slots[j]->Name, CampaignScoreRows[i]->Name) == 0) {
						found = true;
						break;
					}
				}
				id = CampaignControls[i][5];
				if (found) {
					wchar_t const * waiting = StringTable::LoadString("TXT_WAITING", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x4bd);
					_Set_Text(window, id, waiting);
				} else if (!Get_Flag(j)) {
					wchar_t const * aborted = StringTable::LoadString("TXT_ABORTED", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x4c0);
					_Set_Text(window, id, aborted);
					_Enable_Item(window, IDC_CAMPAIGN_OK, FALSE);
				}
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
			}
			if (Is_Host()) {
				item = GetDlgItem(window, IDC_CAMPAIGN_DIFFICULTY);
				if (item != NULL) {
					EnableWindow(item, TRUE);
				}
			}
			Set_Game_Mode_Item_Text(window, Session.MPGameMode);
			if (HasNextMission) {
				Set_Top_Panel_Animation_Flag(window);
				Set_Skirmish_Dialog_Text(window);
				Load_Random_Map_Preview(window);
			} else {
				Clear_Top_Panel_Animation_Flag(window);
			}
			LocalPlayerReady = false;
			Set_Start_Entry_Count(Scen->NumCoopHumanStartSpots);
			return(FALSE);

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_INPUT:
					Limit_Name_Text((HWND)lparam);
					if (HIWORD(wparam) == EN_MAXTEXT) {
						_Send_Message(window, ColorMe, ColorUser);
					}
					break;

				case IDC_CANCEL:
					*result = IDCANCEL;
					AdvanceToNextMission = false;
					if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
						_Send_To_Players(NET_COOP_LEAVE);
					}
					return(TRUE);

				case IDC_SIDE2:
				case IDC_SIDE1:
					Set_Slot_Country(window, LOWORD(wparam));
					if (Is_Host()) {
						Campaign_Score_Send_Options();
					} else {
						Campaign_Score_Send_Slot();
					}
					Campaign_Score_Unready_Players();
					_Refresh_Dialog(window);
					return(FALSE);

				case IDC_COLOR2:
				case IDC_COLOR1:
					Set_Slot_Color(window, LOWORD(wparam));
					if (Is_Host()) {
						Campaign_Score_Send_Options();
					} else {
						Campaign_Score_Send_Slot();
					}
					Campaign_Score_Unready_Players();
					_Refresh_Dialog(window);
					return(FALSE);

				case IDC_START1:
				case IDC_START2:
					Set_Slot_Start(window, LOWORD(wparam));
					if (Is_Host()) {
						Campaign_Score_Send_Options();
					} else {
						Campaign_Score_Send_Slot();
					}
					Campaign_Score_Unready_Players();
					_Refresh_Dialog(window);
					return(FALSE);

				case IDC_CAMPAIGN_OK:
					Campaign_Score_Enable_Local_Player(window, false);
					if (DifficultyUpdatePending && Is_Host()) {
						Campaign_Score_Send_Options();
					}
					if (!LocalPlayerReady) {
						for (i = 0; i < Session.NumScores; i++) {
							int id = CampaignControls[i][5];
							if (wcscmp(Session.Players[0]->Name, CampaignScoreRows[i]->Name) == 0) {
								wchar_t const * ready = StringTable::LoadString("TXT_READY", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x542);
								_Set_Text(window, id, ready);
								break;
							}
						}
						_Enable_Item(window, IDC_CAMPAIGN_OK, FALSE);
						*result = IDOK;
						LocalPlayerReady = true;
						InvalidateRect(window, NULL, FALSE);
						return(FALSE);
					}
					for (i = 0; i < Session.NumScores; i++) {
						int id = CampaignControls[i][5];
						if (wcscmp(Session.Players[0]->Name, CampaignScoreRows[i]->Name) == 0) {
							wchar_t const * waiting = StringTable::LoadString("TXT_WAITING", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x553);
							_Set_Text(window, id, waiting);
							break;
						}
					}
					_Set_Text(window, IDC_CAMPAIGN_OK, StringTable::LoadString("GUI:Continue", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x558));
					_Enable_Item(window, IDC_CANCEL, TRUE);
					*result = IDOK;
					LocalPlayerReady = false;
					InvalidateRect(window, NULL, FALSE);
					return(FALSE);
			}
			break;

		case WM_HSCROLL:
			if (lparam == (LPARAM)GetDlgItem(window, IDC_CAMPAIGN_DIFFICULTY)) {
				if (DifficultyControlInitialized) {
					Options.CampDifficulty = SendDlgItemMessage(window, IDC_CAMPAIGN_DIFFICULTY, TBM_GETPOS, 0, 0);
				} else {
					DifficultyControlInitialized = true;
				}
				if (!DifficultyTimerPending) {
					Campaign_Score_Send_Options();
					Campaign_Score_Unready_Players();
					_Refresh_Dialog(window);
					SetTimer(window, OPTIONS_TIMER, 500, NULL);
					DifficultyTimerPending = true;
					return(FALSE);
				}
				DifficultyUpdatePending = true;
			}
			break;

		case WM_TIMER:
			if (wparam == OPTIONS_TIMER) {
				KillTimer(window, OPTIONS_TIMER);
				DifficultyTimerPending = false;
				if (DifficultyUpdatePending) {
					Campaign_Score_Send_Options();
					Campaign_Score_Unready_Players();
					_Refresh_Dialog(window);
					return(FALSE);
				}
			} else if (wparam == PING_TIMER) {
				_Send_To_Players(NET_PING);
				return(FALSE);
			}
			break;

		case WM_PAINT:
			Draw_Preview_Start_Points(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return(FALSE);

		case WM_DESTROY:
			if (MultiplayerMapPreview) {
				delete MultiplayerMapPreview;
				MultiplayerMapPreview = NULL;
			}
			KillTimer(window, PING_TIMER);
			return(FALSE);

		case OD_MOVEOUTDONE:
			Darken_Surface(NULL, true);
			OwnerDraw::SetUserData2(window, TRUE);
			ShowWindow(window, SW_HIDE);
			return(FALSE);

	}
	return(FALSE);
}

// FUNCTION: GAMEMD 0x0046F5E0
int __fastcall Campaign_Score_Name_Control_Id(int index)
{
	if (index == 0) {
		return IDC_PLAYER1;
	}
	if (index == 1) {
		return IDC_PLAYER2;
	}
	return -1;
}

// FUNCTION: GAMEMD 0x0046F600
static void __fastcall Campaign_Score_Update_Names(HWND dialog)
{
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		int id = Campaign_Score_Name_Control_Id(i);
		if (id == -1) {
			continue;
		}
		HWND item = GetDlgItem(dialog, id);
		if (ShowWindow(item, SW_HIDE)) {
			if (id != -1) {
				HWND combo = GetDlgItem(dialog, id);
				NodeNameType * player = Session.Slots[i];
				if (player == NULL) {
					continue;
				}
				SendDlgItemMessage(dialog, id, CB_RESETCONTENT, 0, 0);
				int index = SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)player);
				SendMessage(combo, CB_SETITEMDATA, index, (LPARAM)player);
				SendMessage(combo, CB_SETCURSEL, index, 0);
			}
			ShowWindow(item, SW_SHOW);
		}
	}
}

// FUNCTION: GAMEMD 0x0046F6D0
void __fastcall Campaign_Score_Update_Countries(HWND dialog)
{
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		int combo = Player_Side_Combo_ID(i);
		HWND item = GetDlgItem(dialog, combo);
		if (ShowWindow(item, SW_HIDE)) {
			NodeNameType * player = Session.Slots[i];
			int fallback = LOBBY_RANDOM;
			if (Session.MPGameMode != NULL) {
				if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
					fallback = Session.MPGameMode->DefaultCountry();
				}
			}
			int country;
			if (Is_AI_Entry(player)) {
				country = Session.Options.AISlots.Countries[i];
			} else if (player == LobbyOpenEntry) {
				country = fallback;
			} else if (player == LobbyClosedEntry) {
				country = fallback;
			} else if (player == LobbyWaitingEntry) {
				country = fallback;
			} else if (player == LobbyObserverEntry) {
				country = LOBBY_OBSERVER;
			} else {
				country = player->Get_Country();
			}
			if (Session.MPGameMode != NULL) {
				if (!Session.MPGameMode->IsCountryAllowed(country)) {
					country = fallback;
					if (Is_AI_Entry(player)) {
						Session.Options.AISlots.Countries[i] = fallback;
					} else if (Is_Real_Player(player)) {
						Session.Slots[i]->Set_Country(fallback);
					}
				}
			}
			Select_Side_Combo(dialog, combo, country);
			ShowWindow(item, SW_SHOW);
		}
	}
}

// FUNCTION: GAMEMD 0x0046F810
int __fastcall Campaign_Score_Slot_Color(int index)
{
	NodeNameType * player = Session.Slots[index];
	if (Is_AI_Entry(player)) {
		return Session.Options.AISlots.Colors[index];
	}
	if (player == LobbyOpenEntry) {
		return LOBBY_RANDOM;
	}
	if (player == LobbyClosedEntry) {
		return LOBBY_RANDOM;
	}
	if (player == LobbyWaitingEntry) {
		return LOBBY_RANDOM;
	}
	if (player == LobbyObserverEntry) {
		return LOBBY_RANDOM;
	}
	return player->Get_Color();
}

// FUNCTION: GAMEMD 0x0046F880
int __fastcall Campaign_Score_Slot_Start(int index)
{
	NodeNameType * player = Session.Slots[index];
	if (Is_AI_Entry(player)) {
		return Session.Options.AISlots.Starts[index];
	}
	if (player == LobbyOpenEntry) {
		return LOBBY_RANDOM;
	}
	if (player == LobbyClosedEntry) {
		return LOBBY_RANDOM;
	}
	if (player == LobbyWaitingEntry) {
		return LOBBY_RANDOM;
	}
	if (player == LobbyObserverEntry) {
		return LOBBY_RANDOM;
	}
	return player->Get_Start();
}

#include "srfcache.h"
void __fastcall Select_Color_Combo(HWND dialog, int combo, int wanted);
void __fastcall Select_Start_Combo(HWND dialog, int combo, int value);
void __fastcall Set_Control_Image(HWND item, Surface * surface);
void __fastcall Darken_Surface(Surface * surface, bool update);
int __fastcall Dialog_Box(int resource, DLGPROC proc, bool focus);
void Call_Back(void);

// FUNCTION: GAMEMD 0x0046F8F0
void __fastcall Campaign_Score_Update_Colors(HWND dialog)
{
	int own = Session.LocalSlot;
	if (own != -1) {
		int combo = Player_Color_Combo_ID(own);
		int color = Campaign_Score_Slot_Color(own);
		Select_Color_Combo(dialog, combo, color);
	}
	for (int i = 0; i < MAX_PLAYERS; i++) {
		if (i != own) {
			int combo = Player_Color_Combo_ID(i);
			int color = Campaign_Score_Slot_Color(i);
			Select_Color_Combo(dialog, combo, color);
		}
	}
}

// FUNCTION: GAMEMD 0x0046FA20
void __fastcall Campaign_Score_Update_Ready_Icons(HWND dialog)
{
	Surface * first = SurfaceCache.GetSurface(CampScoreHostPCX, NULL);
	Surface * second = SurfaceCache.GetSurface(CampScoreAcceptPCX, NULL);
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		if (Session.Slots[i] != NULL && Is_Real_Player(Session.Slots[i])) {
			int id;
			if (i == 0) {
				id = IDC_READY1;
			} else if (i == 1) {
				id = IDC_READY2;
			} else {
				continue;
			}
			HWND item = GetDlgItem(dialog, id);
			if (item != NULL) {
				if (PlayerReadyFlags[i]) {
					if (i == 0) {
						Set_Control_Image(item, first);
					} else {
						Set_Control_Image(item, second);
					}
				} else {
					Set_Control_Image(item, NULL);
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0046FAC0
void __fastcall Campaign_Score_Update_Starts(HWND dialog)
{
	for (int i = 0; i < MAX_PLAYERS; i++) {
		int combo = Player_Start_Combo_ID(i);
		Select_Start_Combo(dialog, combo, Campaign_Score_Slot_Start(i));
	}
}

// FUNCTION: GAMEMD 0x0046FB50
void __fastcall Campaign_Score_Update_Buttons(HWND dialog)
{
	HWND item = GetDlgItem(dialog, IDC_CAMPAIGN_OK);
	HWND other = GetDlgItem(dialog, IDC_CANCEL);
	if (item != NULL) {
		if (Session.Players.Count() < Session.NumScores) {
			EnableWindow(item, FALSE);
			if (other != NULL) {
				EnableWindow(other, TRUE);
			}
		} else if (PlayerReadyFlags[Session.LocalSlot]) {
			EnableWindow(item, FALSE);
		} else {
			EnableWindow(item, TRUE);
		}
	}
}

bool Net2Callback(void);
bool WOL_Wait_Callback(void);

// FUNCTION: GAMEMD 0x0046FBD0
bool Campaign_Score_Service(void)
{
	if (Session.Type == GAME_IPX) {
		return Net2Callback();
	}
	if (Session.Type == GAME_INTERNET) {
		return WOL_Wait_Callback();
	}
	Call_Back();
	return false;
}

int CampaignScoreCount;
int CampaignReadyCount;
wchar_t CampaignTitle[32];
BOOL CALLBACK Campaign_Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
void __fastcall Load_Side_Score_Screen_Art(int side);
void Free_Side_Score_Screen_Art(void);
void Windows_Message_Handler(void);
bool __fastcall Process_Global_Packet(GlobalPacketType * packet, IPXAddressClass * address);
unsigned int __fastcall Compute_Name_CRC_W(wchar_t * name);
void __cdecl PMessagePrintf(int color, wchar_t const * text, ...);

namespace OwnerDraw {
	HWND __fastcall Begin_Dialog(int resource, DLGPROC proc, int param);
	void __fastcall End_Dialog(HWND window);
}

// FUNCTION: GAMEMD 0x0046FC00
void CampaignScoreClass::Show(DynamicVectorClass<MPlayerScoreType *> list, int time, bool has_next, int side, wchar_t const * name)
{
	CampaignScoreCount = list.Count();
	HasNextMission = has_next;
	CampaignReadyCount = 0;
	CampaignScoreTime = time;
	CampaignScoreDifficulty = side;
	bool requested = false;
	wcscpy(CampaignTitle, name);
	Campaign_Score_Reset_Ready(MAX_PLAYERS);
	for (int i = 0; i < CampaignScoreCount; i++) {
		CampaignScoreRows[i] = list[i];
	}
	Compute_Scores();
	Campaign_Score_Sort();
	Load_Side_Score_Screen_Art(Scen->PlayerSideIndex);
	Darken_Surface(NULL, true);
	if (Session.Type == GAME_INTERNET) {
		Ipx.Clear_Global_Routed();
	}

	HWND dialog = OwnerDraw::Begin_Dialog(IDD_CAMPAIGN_SCORE, Campaign_Score_Dialog_Proc, 0);
	int result = 0;
	if (dialog != NULL) {
		SetWindowLong(dialog, DWL_USER, (LONG)&result);
		OwnerDraw::Display_Dialog(dialog);
		while (result == 0 || result == IDOK) {
			Windows_Message_Handler();
			if (result == IDOK) {
				if (LocalPlayerReady) {
					Set_Flag(Session.LocalSlot, true);
					if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
						if (Is_Host() && has_next) {
							Campaign_Score_Send_Options();
						}
						_Send_To_Players(NET_COOP_READY);
					}
					_Refresh_Dialog();
				} else {
					Set_Flag(Session.LocalSlot, false);
					if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
						_Send_To_Players(NET_COOP_NOT_READY);
					}
				}
				if (Is_Host() && Campaign_Score_All_Ready()) {
					if (!has_next) {
						AdvanceToNextMission = false;
						break;
					}
					_Send_To_Players(NET_COOP_REQUEST_CONFIRM);
					Session.MPGameMode->AddAIPlayers();
					Session.Assign_Random_Choices();
					CampaignReadyCount++;
					Campaign_Score_Send_Options();
				}
				if (!has_next) {
					AdvanceToNextMission = false;
					break;
				}
				result = 0;
			}

			Ipx.Service();
			if (!Ipx.Get_Global_Message(&Session.GPacket, &Session.GPacketlen, &Session.GAddress, &Session.GProductID)) {
				continue;
			}
			if (Session.GProductID != IPXGlobalConnClass::COMMAND_AND_CONQUER4) {
				continue;
			}
			if (Process_Global_Packet(&Session.GPacket, &Session.GAddress)) {
				continue;
			}

			if (Session.GPacket.Command == NET_COOP_READY) {
				int i;
				for (i = 0; i < Session.NumScores; i++) {
					if (strcmp(Session.GPacket.Name, Wide_To_Narrow(CampaignScoreRows[i]->Name)) == 0) {
						int id = CampaignControls[i][5];
						_Set_Text(dialog, id, StringTable::LoadString("TXT_READY", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x628));
						break;
					}
				}
				for (i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
					if (strcmp(Session.GPacket.Name, Wide_To_Narrow(Session.Slots[i]->Name)) == 0) {
						Set_Flag(i, true);
						break;
					}
				}
				_Refresh_Dialog();
				if (Is_Host() && Campaign_Score_All_Ready() && has_next) {
					_Send_To_Players(NET_COOP_REQUEST_CONFIRM);
					Session.MPGameMode->AddAIPlayers();
					Session.Assign_Random_Choices();
					CampaignReadyCount++;
					Campaign_Score_Send_Options();
				}
				continue;
			} else if (Session.GPacket.Command == NET_COOP_CONFIRM) {
				CampaignReadyCount++;
				if (CampaignReadyCount == Session.NumScores) {
					AdvanceToNextMission = true;
					_Send_To_Players(NET_COOP_NEXT_MISSION);
					break;
				}
			} else if (Session.GPacket.Command == NET_COOP_REQUEST_CONFIRM) {
				requested = true;
			} else if (Session.GPacket.Command == NET_COOP_LEAVE) {
				int i;
				for (i = 0; i < Session.NumScores; i++) {
					if (strcmp(Session.GPacket.Name, Wide_To_Narrow(CampaignScoreRows[i]->Name)) == 0) {
						int id = CampaignControls[i][5];
						_Set_Text(dialog, id, StringTable::LoadString("TXT_ABORTED", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x653));
						break;
					}
				}
				for (i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
					if (strcmp(Session.GPacket.Name, Wide_To_Narrow(Session.Slots[i]->Name)) == 0) {
						Set_Flag(i, false);
						Campaign_Score_Update_Ready_Icons(dialog);
						Session.Slots[i] = LobbyOpenEntry;
						break;
					}
				}
				for (i = 0; i < Session.Players.Count(); i++) {
					if (strcmp(Session.GPacket.Name, Wide_To_Narrow(Session.Players[i]->Name)) == 0) {
						delete Session.Players[i];
						Session.Players.Delete(Session.Players[i]);
						break;
					}
				}
				_Refresh_Dialog();
				_Enable_Item(dialog, IDC_CAMPAIGN_OK, FALSE);
				_Enable_Item(dialog, IDC_CANCEL, TRUE);
				PMessagePrintf(-1, StringTable::LoadString("GUI:PlayerLeftCoop", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x66f), _Sender_Name());
				continue;
			} else if (Session.GPacket.Command == NET_COOP_NOT_READY) {
				int i;
				for (i = 0; i < Session.NumScores; i++) {
					if (strcmp(Session.GPacket.Name, Wide_To_Narrow(CampaignScoreRows[i]->Name)) == 0) {
						int id = CampaignControls[i][5];
						_Set_Text(dialog, id, StringTable::LoadString("TXT_WAITING", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x677));
						break;
					}
				}
				for (i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
					if (strcmp(Session.GPacket.Name, Wide_To_Narrow(Session.Slots[i]->Name)) == 0) {
						Set_Flag(i, false);
						break;
					}
				}
				continue;
			} else if (Session.GPacket.Command == NET_COOP_NEXT_MISSION) {
				AdvanceToNextMission = true;
				break;
			} else if (Session.GPacket.Command == NET_MESSAGE) {
				if (Session.GPacket.Message.NameCRC == Compute_Name_CRC_W(Session.GameName)) {
					PMessagePrintf(Session.GPacket.Message.Color, L"[%s] %s", _Sender_Name(), Session.GPacket.Message.Buf);
				}
				continue;
			} else if (Session.GPacket.Command == NET_COOP_OPTIONS) {
				if (Campaign_Score_Decode_Options()) {
					Campaign_Score_Enable_Local_Player(dialog, true);
					LocalPlayerReady = false;
					Campaign_Score_Unready_Players();
					_Refresh_Dialog();
				}
				if (requested) {
					_Enable_Item(dialog, IDC_CANCEL, FALSE);
					_Send_To_Players(NET_COOP_CONFIRM);
				}
				continue;
			} else if (Session.GPacket.Command == NET_COOP_SLOT) {
				if (Campaign_Score_Decode_Slot()) {
					Campaign_Score_Send_Options();
					Campaign_Score_Enable_Local_Player(dialog, true);
					LocalPlayerReady = false;
					Campaign_Score_Unready_Players();
					_Refresh_Dialog();
				}
				continue;
			}

			if (Is_Host() && Campaign_Score_All_Ready() && has_next) {
				AdvanceToNextMission = true;
				_Send_To_Players(NET_COOP_NEXT_MISSION);
				break;
			}
		}
		Darken_Surface(NULL, true);
		OwnerDraw::End_Dialog(dialog);
		Darken_Surface(NULL, true);
	}
	if (Session.Type == GAME_INTERNET) {
		Ipx.Set_Global_Routed();
	}
	Free_Side_Score_Screen_Art();
}

extern MPlayerScoreType * CampaignFinalScores[];
int CampaignDifficulty;
int CampaignFinalScoreCount;
int CampaignTotalTime;

class CampaignEndScoreClass
{
	public:
		CampaignEndScoreClass(void);
		virtual ~CampaignEndScoreClass(void);
		virtual void Show(DynamicVectorClass<MPlayerScoreType *> list, int total_time, int difficulty, int campaign_number, wchar_t const * name);
};

// FUNCTION: GAMEMD 0x00470C00
CampaignEndScoreClass::CampaignEndScoreClass(void)
{
	CampaignDifficulty = -1;
	CampaignFinalScoreCount = 0;
	CampaignTotalTime = 0;
}

// FUNCTION: GAMEMD 0x00470C30
CampaignEndScoreClass::~CampaignEndScoreClass(void)
{
}

// FUNCTION: GAMEMD 0x00470C40
void __fastcall Campaign_End_Score_Set_Number(HWND dialog, int id, int value)
{
	wchar_t text[32];
	swprintf(text, L"%d", value);
	HWND item = GetDlgItem(dialog, id);
	SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
}

// FUNCTION: GAMEMD 0x00470C90
void __fastcall Campaign_End_Score_Format_Time(wchar_t * buffer, int seconds)
{
	if (buffer != NULL) {
		if (seconds / 3600 > 99) {
			seconds = 359999;
		}
		int hours = seconds / 3600;
		seconds -= hours * 3600;
		int minutes = seconds / 60;
		seconds -= minutes * 60;
		swprintf(buffer, StringTable::LoadString("TXT_TIME_FORMAT_HOURS", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x6ea), hours, minutes, seconds);
	}
}

#include "scheme.h"

namespace OwnerDraw {
	int __fastcall Default_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
}
namespace OwnerDraw {
	void __fastcall Draw_Dialog_Back(HWND window);
	BOOL CALLBACK SetUserData2(HWND window, LPARAM lparam);
}
void __fastcall Slide_Pending_Dialog(HWND window);
wchar_t CampaignFinalTitle[32];
int CampaignScoreNumber;

// FUNCTION: GAMEMD 0x00470D30
int CALLBACK Campaign_End_Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	wchar_t text[32];
	HWND item;
	int i;
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc != 0) {
		return rc;
	}
	int * result = (int *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case WM_INITDIALOG:
			text[0] = 0;
			item = GetDlgItem(window, IDC_CAMPAIGN_NAME);
			SendMessage(item, OD_SETTEXTW, 0, (LPARAM)CampaignFinalTitle);
			swprintf(text, StringTable::LoadString("GUI:CampaignLabel", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x700), CampaignScoreNumber);
			item = GetDlgItem(window, IDC_CAMPAIGN_LABEL);
			SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
			if (CampaignDifficulty == DIFF_EASY) {
				swprintf(text, StringTable::LoadString("GUI:DifficultyString", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x704), StringTable::LoadString("TXT_DIFFICULTY_EASY", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x704));
			} else if (CampaignDifficulty == DIFF_NORMAL) {
				swprintf(text, StringTable::LoadString("GUI:DifficultyString", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x706), StringTable::LoadString("TXT_DIFFICULTY_MEDIUM", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x706));
			} else if (CampaignDifficulty == DIFF_HARD) {
				swprintf(text, StringTable::LoadString("GUI:DifficultyString", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x708), StringTable::LoadString("TXT_DIFFICULTY_BRUTAL", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x708));
			} else {
				swprintf(text, StringTable::LoadString("GUI:Blank", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x70a));
			}
			item = GetDlgItem(window, IDC_CAMPAIGN_DIFFICULTY);
			SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
			Campaign_End_Score_Format_Time(text, CampaignTotalTime / TIMER_SECOND);
			item = GetDlgItem(window, IDC_CAMPAIGN_TIME);
			SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
			for (i = 0; i < CampaignFinalScoreCount; i++) {
				ColorScheme * scheme = ColorSchemes[CampaignFinalScores[i]->Scheme];
				RGBClass rgb = scheme->HSV;
				COLORREF color = RGB(rgb.Get_Red(), rgb.Get_Green(), rgb.Get_Blue());
				int id = CampaignControls[i][0];
				wchar_t * name = CampaignFinalScores[i]->Name;
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETTEXTW, 0, (LPARAM)name);
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
				id = CampaignControls[i][1];
				Campaign_End_Score_Set_Number(window, id, CampaignFinalScores[i]->Kills[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
				id = CampaignControls[i][2];
				Campaign_End_Score_Set_Number(window, id, CampaignFinalScores[i]->Lost[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
				id = CampaignControls[i][3];
				Campaign_End_Score_Set_Number(window, id, CampaignFinalScores[i]->Built[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
				id = CampaignControls[i][4];
				Campaign_End_Score_Set_Number(window, id, CampaignFinalScores[i]->Score[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
				if (i == 0) {
					name = CampaignFinalScores[0]->Name;
					item = GetDlgItem(window, IDC_END_FIRST_NAME);
					SendMessage(item, OD_SETTEXTW, 0, (LPARAM)name);
					item = GetDlgItem(window, IDC_END_FIRST_NAME);
					SendMessage(item, OD_SETCOLOR, 0, color);
					swprintf(text, L"%d", CampaignFinalScores[0]->Score[0]);
					item = GetDlgItem(window, IDC_END_FIRST_SCORE);
					SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
					item = GetDlgItem(window, IDC_END_FIRST_SCORE);
					SendMessage(item, OD_SETCOLOR, 0, color);
				} else if (i == 1) {
					name = CampaignFinalScores[1]->Name;
					item = GetDlgItem(window, IDC_END_SECOND_NAME);
					SendMessage(item, OD_SETTEXTW, 0, (LPARAM)name);
					item = GetDlgItem(window, IDC_END_SECOND_NAME);
					SendMessage(item, OD_SETCOLOR, 0, color);
					swprintf(text, L"%d", CampaignFinalScores[1]->Score[0]);
					item = GetDlgItem(window, IDC_END_SECOND_SCORE);
					SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
					item = GetDlgItem(window, IDC_END_SECOND_SCORE);
					SendMessage(item, OD_SETCOLOR, 0, color);
				}
			}
			break;

		case WM_COMMAND:
			if (LOWORD(wparam) == IDC_CAMPAIGN_OK) {
				*result = IDOK;
			}
			break;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			break;

		case OD_SUBCLASSED:
			item = GetDlgItem(window, IDC_END_MOVIE);
			PostMessage(item, OD_SETFRAMENOTIFY, 0, (LPARAM)window);
			break;

		case OD_FRAMENOTIFY:
			if (wparam == 0) {
				SendDlgItemMessage(window, IDC_END_MOVIE, OD_SETFRAME, 0, 0x1d);
			}
			break;

		case OD_MOVEINDONE:
			SendDlgItemMessage(window, IDC_END_MOVIE, OD_STARTANIM, 0, 0);
			break;

		case OD_MOVEOUTDONE:
			Darken_Surface(NULL, true);
			ShowWindow(window, SW_HIDE);
			OwnerDraw::SetUserData2(window, TRUE);
			break;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x00471400
void Campaign_End_Score_Sort(void)
{
	int count = CampaignFinalScoreCount;
	if (count > 1) {
		qsort(CampaignFinalScores, count, sizeof(CampaignFinalScores[0]), Score_Compare);
	}
}

void __fastcall Load_Side_Score_Screen_Art(int side);
void __fastcall Load_Multiplayer_Score_Screen_Art(int side);
void Free_Multiplayer_Score_Screen_Art(void);
void Free_Side_Score_Screen_Art(void);
extern wchar_t CampaignFinalTitle[];
extern int CampaignScoreNumber;
int CALLBACK Campaign_End_Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

// FUNCTION: GAMEMD 0x00471420
void CampaignEndScoreClass::Show(DynamicVectorClass<MPlayerScoreType *> list, int total_time, int difficulty, int campaign_number, wchar_t const * name)
{
	CampaignFinalScoreCount = list.Count();
	wcscpy(CampaignFinalTitle, name);
	for (int i = 0; i < CampaignFinalScoreCount; i++) {
		CampaignFinalScores[i] = list[i];
	}
	if (CampaignFinalScoreCount > 1) {
		qsort(CampaignFinalScores, CampaignFinalScoreCount, sizeof(CampaignFinalScores[0]), Score_Compare);
	}
	CampaignScoreNumber = campaign_number;
	CampaignDifficulty = difficulty;
	CampaignTotalTime = total_time;
	int side = Scen->PlayerSideIndex;
	Load_Side_Score_Screen_Art(side);
	Load_Multiplayer_Score_Screen_Art(side);
	Darken_Surface(NULL, true);
	Dialog_Box(IDD_CAMPAIGN_END_SCORE, Campaign_End_Score_Dialog_Proc, false);
	Free_Multiplayer_Score_Screen_Art();
	Free_Side_Score_Screen_Art();
}

// SYNTHETIC: GAMEMD 0x00471500
// ??_GCampaignScoreClass@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00471520
// ??_GCampaignEndScoreClass@@UAEPAXI@Z

MPlayerScoreType * CampaignScoreRows[MAX_MULTI_NAMES];

MPlayerScoreType * CampaignFinalScores[MAX_MULTI_NAMES];
