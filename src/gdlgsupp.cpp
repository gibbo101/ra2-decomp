// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include <math.h>
#include <windows.h>
#undef LoadString
#include <stddef.h>
#include "stringtable.h"
#include "houstype.h"
#include "multiplayer.h"
#include "session.h"
#include "geometry.h"
#include "wolopt.h"

// SYNTHETIC: GAMEMD 0x004E3110 SYMBOL
// _$E12

// SYNTHETIC: GAMEMD 0x004E3130 SYMBOL
// _$E16
// SYNTHETIC: GAMEMD 0x004E3160 SYMBOL
// _$E19
// SYNTHETIC: GAMEMD 0x004E3180 SYMBOL
// _$E22
// SYNTHETIC: GAMEMD 0x004E31A0 SYMBOL
// _$E25
// SYNTHETIC: GAMEMD 0x004E31C0 SYMBOL
// _$E28
// SYNTHETIC: GAMEMD 0x004E31E0 SYMBOL
// _$E31
// SYNTHETIC: GAMEMD 0x004E3200 SYMBOL
// _$E34
// SYNTHETIC: GAMEMD 0x004E3240 SYMBOL
// _$E37
// SYNTHETIC: GAMEMD 0x004E3270 SYMBOL
// _$E40
// SYNTHETIC: GAMEMD 0x004E32A0 SYMBOL
// _$E43
// SYNTHETIC: GAMEMD 0x004E32D0 SYMBOL
// _$E46
// SYNTHETIC: GAMEMD 0x004E32E0 SYMBOL
// _$E49
// SYNTHETIC: GAMEMD 0x004E3300 SYMBOL
// _$E52

#include "srfcache.h"
#include "ownrdraw.h"
#include "resources/resource_ids.h"
#include "country.hh"
#include "lobcolor.hh"
#include "modeteam.hh"

extern char *RandomFlagPCX;
extern char *ObserverFlagPCX;
extern char *AmericaFlagPCX;
extern char *KoreaFlagPCX;
extern char *FranceFlagPCX;
extern char *GermanyFlagPCX;
extern char *BritainFlagPCX;
extern char *LibyaFlagPCX;
extern char *IraqFlagPCX;
extern char *CubaFlagPCX;
extern char *RussiaFlagPCX;
extern char *YuriFlagPCX;
extern char *GreenPingPCX;
extern char *YellowPingPCX;
extern char *RedPingPCX;

void __fastcall Set_Control_Image(HWND dialog, Surface * surface);
int __fastcall Player_Side_Combo_ID(int slot);
void __fastcall Select_Side_Combo(HWND dialog, int combo, int wanted);

// FUNCTION: GAMEMD 0x004E3320
int __fastcall Player_Control_ID(int slot)
{
	if (slot == 0) return IDC_FLAG1;
	if (slot == 1) return IDC_FLAG2;
	if (slot == 2) return IDC_FLAG3;
	if (slot == 3) return IDC_FLAG4;
	if (slot == 4) return IDC_FLAG5;
	if (slot == 5) return IDC_FLAG6;
	if (slot == 6) return IDC_FLAG7;
	if (slot == 7) return IDC_FLAG8;
	return -1;
}

// FUNCTION: GAMEMD 0x004E3380
int __fastcall Player_Flag_Slot(int id)
{
	if (id == IDC_FLAG1) return 0;
	if (id == IDC_FLAG2) return 1;
	if (id == IDC_FLAG3) return 2;
	if (id == IDC_FLAG4) return 3;
	if (id == IDC_FLAG5) return 4;
	if (id == IDC_FLAG6) return 5;
	if (id == IDC_FLAG7) return 6;
	if (id == IDC_FLAG8) return 7;
	return -1;
}

// FUNCTION: GAMEMD 0x004E33F0
Surface * __fastcall Ping_Image(int index)
{
	Surface * result = NULL;
	if (index == 0) {
		result = SurfaceCache.GetSurface(GreenPingPCX, NULL);
	} else if (index == 1) {
		result = SurfaceCache.GetSurface(YellowPingPCX, NULL);
	} else if (index == 2) {
		result = SurfaceCache.GetSurface(RedPingPCX, NULL);
	}
	return result;
}

// FUNCTION: GAMEMD 0x004E3440
int __fastcall Player_Ping_Control_ID(int slot)
{
	if (slot == 0) return IDC_PING1;
	if (slot == 1) return IDC_PING2;
	if (slot == 2) return IDC_PING3;
	if (slot == 3) return IDC_PING4;
	if (slot == 4) return IDC_PING5;
	if (slot == 5) return IDC_PING6;
	if (slot == 6) return IDC_PING7;
	if (slot == 7) return IDC_PING8;
	return -1;
}

// FUNCTION: GAMEMD 0x004E34A0
void __fastcall Set_Player_Ping(HWND dialog, int slot, int ping)
{
	HWND item = GetDlgItem(dialog, Player_Ping_Control_ID(slot));
	Surface * surface = Ping_Image(ping);
	if (item != (HWND)-1) {
		Set_Control_Image(item, surface);
	}
}

// FUNCTION: GAMEMD 0x004E3560
Surface * __fastcall Country_Flag(int index)
{
	Surface * result = NULL;
	if (index == LOBBY_RANDOM) {
		result = SurfaceCache.GetSurface(RandomFlagPCX, NULL);
	} else if (index == COUNTRY_AMERICA) {
		result = SurfaceCache.GetSurface(AmericaFlagPCX, NULL);
	} else if (index == COUNTRY_KOREA) {
		result = SurfaceCache.GetSurface(KoreaFlagPCX, NULL);
	} else if (index == COUNTRY_FRANCE) {
		result = SurfaceCache.GetSurface(FranceFlagPCX, NULL);
	} else if (index == COUNTRY_GERMANY) {
		result = SurfaceCache.GetSurface(GermanyFlagPCX, NULL);
	} else if (index == COUNTRY_BRITAIN) {
		result = SurfaceCache.GetSurface(BritainFlagPCX, NULL);
	} else if (index == COUNTRY_LIBYA) {
		result = SurfaceCache.GetSurface(LibyaFlagPCX, NULL);
	} else if (index == COUNTRY_IRAQ) {
		result = SurfaceCache.GetSurface(IraqFlagPCX, NULL);
	} else if (index == COUNTRY_CUBA) {
		result = SurfaceCache.GetSurface(CubaFlagPCX, NULL);
	} else if (index == COUNTRY_RUSSIA) {
		result = SurfaceCache.GetSurface(RussiaFlagPCX, NULL);
	} else if (index == LOBBY_OBSERVER) {
		result = SurfaceCache.GetSurface(ObserverFlagPCX, NULL);
	} else if (index == COUNTRY_YURI) {
		result = SurfaceCache.GetSurface(YuriFlagPCX, NULL);
	}
	return result;
}

// FUNCTION: GAMEMD 0x004E3690
void __fastcall Show_Player_Flag(HWND dialog, int slot)
{
	HWND item = GetDlgItem(dialog, Player_Control_ID(slot));
	int combo = Player_Side_Combo_ID(slot);
	int selection = SendDlgItemMessage(dialog, combo, CB_GETCURSEL, 0, 0);
	selection = SendDlgItemMessage(dialog, combo, CB_GETITEMDATA, selection, 0);
	if (selection < LOBBY_OBSERVER || selection > COUNTRY_YURI) {
		if (Session.MPGameMode) {
			selection = Session.MPGameMode->DefaultCountry();
		} else {
			selection = LOBBY_RANDOM;
		}
	}
	Set_Control_Image(item, Country_Flag(selection));
}

// FUNCTION: GAMEMD 0x004E37D0
int __fastcall Player_Side_Combo_ID(int slot)
{
	if (slot == 0) return IDC_SIDE1;
	if (slot == 1) return IDC_SIDE2;
	if (slot == 2) return IDC_SIDE3;
	if (slot == 3) return IDC_SIDE4;
	if (slot == 4) return IDC_SIDE5;
	if (slot == 5) return IDC_SIDE6;
	if (slot == 6) return IDC_SIDE7;
	if (slot == 7) return IDC_SIDE8;
	return -1;
}

// FUNCTION: GAMEMD 0x004E3830
int __fastcall Side_Combo_Player(int id)
{
	if (id == IDC_SIDE1) return 0;
	if (id == IDC_SIDE2) return 1;
	if (id == IDC_SIDE3) return 2;
	if (id == IDC_SIDE4) return 3;
	if (id == IDC_SIDE5) return 4;
	if (id == IDC_SIDE6) return 5;
	if (id == IDC_SIDE7) return 6;
	if (id == IDC_SIDE8) return 7;
	return -1;
}

// FUNCTION: GAMEMD 0x004E38A0
wchar_t const * __fastcall Side_Name(int side)
{
	if (side == LOBBY_RANDOM) return StringTable::LoadString("STT:PlayerSideRandom", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xed);
	if (side == LOBBY_OBSERVER) return StringTable::LoadString("STT:PlayerSideObserver", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xef);
	if (side == COUNTRY_AMERICA) return StringTable::LoadString("STT:PlayerSideAmerica", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xf1);
	if (side == COUNTRY_KOREA) return StringTable::LoadString("STT:PlayerSideKorea", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xf3);
	if (side == COUNTRY_FRANCE) return StringTable::LoadString("STT:PlayerSideFrance", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xf5);
	if (side == COUNTRY_GERMANY) return StringTable::LoadString("STT:PlayerSideGermany", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xf7);
	if (side == COUNTRY_BRITAIN) return StringTable::LoadString("STT:PlayerSideBritain", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xf9);
	if (side == COUNTRY_LIBYA) return StringTable::LoadString("STT:PlayerSideLibya", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xfb);
	if (side == COUNTRY_IRAQ) return StringTable::LoadString("STT:PlayerSideIraq", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xfd);
	if (side == COUNTRY_CUBA) return StringTable::LoadString("STT:PlayerSideCuba", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xff);
	if (side == COUNTRY_RUSSIA) return StringTable::LoadString("STT:PlayerSideRussia", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x101);
	if (side == COUNTRY_YURI) return StringTable::LoadString("STT:PlayerSideYuriCountry", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x103);
	return NULL;
}

// FUNCTION: GAMEMD 0x004E3A00
void __fastcall Fill_Side_Combo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, OD_SETMAXDROPITEMS, 0, 7);
	int index = SendMessage(item, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("GUI:RandomEx", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x114));
	SendMessage(item, CB_SETITEMDATA, index, LOBBY_RANDOM);
	int count = HouseTypes.Count();
	for (int i = 0; i < count; i++) {
		HouseTypeClass *type = HouseTypes[i];
		if (type && type->IsMultiplay && type->House > LOBBY_OBSERVER && type->House <= COUNTRY_YURI && *type->UIName) {
			index = SendMessage(item, OD_COMBOADDSTRINGW, 0, (LPARAM)type->UIName);
			SendMessage(item, CB_SETITEMDATA, index, type->House);
		}
	}
	SendMessage(item, OD_DRAWDISABLED, 0, FALSE);
	SendMessage(item, CB_SETCURSEL, 0, 0);
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

// FUNCTION: GAMEMD 0x004E3B00
void __fastcall Fill_Observer_Combo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, OD_SETMAXDROPITEMS, 0, 7);
	int index = SendMessage(item, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("GUI:Observer", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x135));
	SendMessage(item, CB_SETITEMDATA, index, LOBBY_OBSERVER);
	SendMessage(item, CB_SETCURSEL, 0, 0);
	SendMessage(item, OD_DRAWDISABLED, 0, TRUE);
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

extern NodeNameType * LobbyObserverEntry;
NodeNameType * __fastcall Combo_Selected_Data(HWND dialog, int slot, int index);

// FUNCTION: GAMEMD 0x004E3B90
void __fastcall Fill_Side_Combos(HWND dialog)
{
	for (int i = 0; i < MAX_PLAYERS; i++) {
		NodeNameType * owner = Combo_Selected_Data(dialog, i, -1);
		bool mine = false;
		if (LobbyObserverEntry && owner == LobbyObserverEntry) {
			mine = true;
		}
		int id = Player_Side_Combo_ID(i);
		if (mine) {
			Fill_Observer_Combo(dialog, id);
		} else {
			Fill_Side_Combo(dialog, id);
		}
	}
}


// FUNCTION: GAMEMD 0x004E3CE0
void __fastcall Select_Player_Side(HWND dialog, int side)
{
	int wanted = Session.Side;
	if (Session.Side2 == LOBBY_RANDOM) {
		wanted = Session.Side2;
	} else if (Session.Side2 == LOBBY_OBSERVER) {
		wanted = Session.Side2;
	}
	Select_Side_Combo(dialog, Player_Side_Combo_ID(side), wanted);
}

// FUNCTION: GAMEMD 0x004E3F70
void __fastcall Select_Side_Combo(HWND dialog, int combo, int wanted)
{
	HWND item = GetDlgItem(dialog, combo);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	int count = SendDlgItemMessage(dialog, combo, CB_GETCOUNT, 0, 0);
	for (int i = 0; i < count; i++) {
		if (SendDlgItemMessage(dialog, combo, CB_GETITEMDATA, i, 0) == wanted) {
			SendDlgItemMessage(dialog, combo, CB_SETCURSEL, i, 0);
			break;
		}
	}
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
	Show_Player_Flag(dialog, Side_Combo_Player(combo));
}

// FUNCTION: GAMEMD 0x004E4170
int __fastcall Side_Combo_Data(HWND dialog, int combo, int selection)
{
	if (selection == -1) {
		selection = SendDlgItemMessage(dialog, combo, CB_GETCURSEL, 0, 0);
	}
	selection = SendDlgItemMessage(dialog, combo, CB_GETITEMDATA, selection, 0);
	if (selection < LOBBY_OBSERVER || selection > COUNTRY_YURI) {
		if (Session.MPGameMode) {
			selection = Session.MPGameMode->DefaultCountry();
		} else {
			selection = LOBBY_RANDOM;
		}
	}
	return selection;
}

// FUNCTION: GAMEMD 0x004E41D0
int __fastcall Player_Color_Combo_ID(int slot)
{
	if (slot == 0) return IDC_COLOR1;
	if (slot == 1) return IDC_COLOR2;
	if (slot == 2) return IDC_COLOR3;
	if (slot == 3) return IDC_COLOR4;
	if (slot == 4) return IDC_COLOR5;
	if (slot == 5) return IDC_COLOR6;
	if (slot == 6) return IDC_COLOR7;
	if (slot == 7) return IDC_COLOR8;
	return -1;
}

// FUNCTION: GAMEMD 0x004E4230
int __fastcall Color_Combo_Player(int id)
{
	if (id == IDC_COLOR1) return 0;
	if (id == IDC_COLOR2) return 1;
	if (id == IDC_COLOR3) return 2;
	if (id == IDC_COLOR4) return 3;
	if (id == IDC_COLOR5) return 4;
	if (id == IDC_COLOR6) return 5;
	if (id == IDC_COLOR7) return 6;
	if (id == IDC_COLOR8) return 7;
	return -1;
}

// FUNCTION: GAMEMD 0x004E42A0
wchar_t const * __fastcall Color_Name(int color)
{
	if (color == LOBBY_RANDOM) return StringTable::LoadString("STT:PlayerColorRandom", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1c1);
	if (color == LOBBY_COLOR_GOLD) return StringTable::LoadString("STT:PlayerColorGold", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1c3);
	if (color == LOBBY_COLOR_RED) return StringTable::LoadString("STT:PlayerColorRed", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1c5);
	if (color == LOBBY_COLOR_BLUE) return StringTable::LoadString("STT:PlayerColorBlue", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1c7);
	if (color == LOBBY_COLOR_GREEN) return StringTable::LoadString("STT:PlayerColorGreen", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1c9);
	if (color == LOBBY_COLOR_ORANGE) return StringTable::LoadString("STT:PlayerColorOrange", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1cb);
	if (color == LOBBY_COLOR_SKY_BLUE) return StringTable::LoadString("STT:PlayerColorSkyBlue", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1cd);
	if (color == LOBBY_COLOR_PURPLE) return StringTable::LoadString("STT:PlayerColorPurple", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1cf);
	if (color == LOBBY_COLOR_PINK) return StringTable::LoadString("STT:PlayerColorPink", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1d1);
	if (color == LOBBY_COLOR_OBSERVER) return StringTable::LoadString("STT:PlayerColorObserver", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1d3);
	return NULL;
}

struct GDColorEntry { wchar_t const *Abbrev; int Value; int Owner; };
GDColorEntry GameDialogColors[LOBBY_COLOR_COUNT];
extern COLORREF PlayerColorTable[LOBBY_COLOR_COUNT];

// FUNCTION: GAMEMD 0x004E43C0
void Init_Color_Entries(void)
{
	GameDialogColors[LOBBY_COLOR_GOLD].Abbrev = StringTable::LoadString("GUI:GoldAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1db);
	GameDialogColors[LOBBY_COLOR_RED].Abbrev = StringTable::LoadString("GUI:RedAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1dc);
	GameDialogColors[LOBBY_COLOR_BLUE].Abbrev = StringTable::LoadString("GUI:BlueAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1dd);
	GameDialogColors[LOBBY_COLOR_GREEN].Abbrev = StringTable::LoadString("GUI:GreenAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1de);
	GameDialogColors[LOBBY_COLOR_ORANGE].Abbrev = StringTable::LoadString("GUI:OrangeAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1df);
	GameDialogColors[LOBBY_COLOR_SKY_BLUE].Abbrev = StringTable::LoadString("GUI:SkyBlueAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1e0);
	GameDialogColors[LOBBY_COLOR_PURPLE].Abbrev = StringTable::LoadString("GUI:PurpleAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1e1);
	GameDialogColors[LOBBY_COLOR_PINK].Abbrev = StringTable::LoadString("GUI:PinkAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1e2);
	GameDialogColors[LOBBY_COLOR_OBSERVER].Abbrev = StringTable::LoadString("GUI:GrayAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1e3);
	for (int i = 0; i < ARRAY_SIZE(GameDialogColors); i++) {
		GameDialogColors[i].Value = PlayerColorTable[i];
		GameDialogColors[i].Owner = -1;
	}
}

// FUNCTION: GAMEMD 0x004E44E0
int __fastcall Combo_Color(int id)
{
	int color = Color_Combo_Player(id);
	for (int i = 0; i < ARRAY_SIZE(GameDialogColors); i++) {
		if (GameDialogColors[i].Owner == color) return i;
	}
	return -1;
}

// FUNCTION: GAMEMD 0x004E4580
bool __fastcall Color_Entry_Taken(int index)
{
	return GameDialogColors[index].Owner != -1;
}

// FUNCTION: GAMEMD 0x004E45A0
void __fastcall Fill_Color_Combo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, OD_FILLITEMCOLORS, 0, TRUE);
	SendMessage(item, OD_SETMAXDROPITEMS, 0, 9);
	int index = SendMessage(item, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("GUI:RandomAsSymbols", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x20a));
	SendMessage(item, CB_SETITEMDATA, index, LOBBY_RANDOM);
	SendMessage(item, OD_SETCOLOR, index, -1);
	int owner = Color_Combo_Player(id);
	int selected = 0;
	for (int i = 0; i < LOBBY_COLOR_OBSERVER; i++) {
		bool mine = GameDialogColors[i].Owner == owner;
		if (mine || GameDialogColors[i].Owner == -1) {
			index = SendMessage(item, OD_COMBOADDSTRINGW, 0, (LPARAM)"ab");
			SendMessage(item, OD_SETCOLOR, index, GameDialogColors[i].Value);
			SendMessage(item, CB_SETITEMDATA, index, i);
			if (mine) {
				selected = index;
			}
		}
	}
	SendMessage(item, CB_SETCURSEL, selected, 0);
	SendMessage(item, OD_DRAWDISABLED, 0, FALSE);
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}


// FUNCTION: GAMEMD 0x004E4770
void __fastcall Fill_Random_Color_Combo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, OD_FILLITEMCOLORS, 0, TRUE);
	SendMessage(item, OD_SETMAXDROPITEMS, 0, 9);
	int index = SendMessage(item, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("GUI:RandomAsSymbols", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x237));
	SendMessage(item, CB_SETITEMDATA, index, LOBBY_RANDOM);
	SendMessage(item, OD_SETCOLOR, index, -1);
	SendMessage(item, CB_SETCURSEL, 0, 0);
	SendMessage(item, OD_DRAWDISABLED, 0, TRUE);
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

// FUNCTION: GAMEMD 0x004E4820
void __fastcall Fill_Color_Combos(HWND dialog)
{
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		int id = Player_Color_Combo_ID(i);
		if ((Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) && (Session.Slots[i] == LobbyObserverEntry || Session.Slots[i]->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER)) {
			Fill_Random_Color_Combo(dialog, id);
		} else {
			Fill_Color_Combo(dialog, id);
		}
	}
}

void __fastcall Select_Color_Combo(HWND dialog, int id, int wanted);

// FUNCTION: GAMEMD 0x004E48E0
void __fastcall Select_Player_Color(HWND dialog, int side)
{
	int wanted = Session.Color;
	if (Session.Color2 == LOBBY_RANDOM) {
		wanted = LOBBY_RANDOM;
	}
	int id = Player_Color_Combo_ID(side);
	if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
		if (Session.Slots[side] == LobbyObserverEntry && Session.Slots[side]->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER) {
			wanted = LOBBY_COLOR_OBSERVER;
		}
	}
	Select_Color_Combo(dialog, id, wanted);
}

// FUNCTION: GAMEMD 0x004E49A0
void __fastcall Select_Color_Combo(HWND dialog, int id, int wanted)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	int owned = Combo_Color(id);
	if (owned != -1) {
		GameDialogColors[owned].Owner = -1;
	}
	int count = SendDlgItemMessage(dialog, id, CB_GETCOUNT, 0, 0);
	for (int i = 0; i < count; i++) {
		int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, i, 0);
		if (data == wanted) {
			SendDlgItemMessage(dialog, id, CB_SETCURSEL, i, 0);
			if (data != LOBBY_RANDOM) {
				GameDialogColors[data].Owner = Color_Combo_Player(id);
			}
			break;
		}
	}
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
	Fill_Color_Combos(dialog);
}

// FUNCTION: GAMEMD 0x004E4C20
void __fastcall Color_Combo_Changed(HWND dialog, int id)
{
	int owned = Combo_Color(id);
	if (owned != -1) {
		GameDialogColors[owned].Owner = -1;
	}
	int index = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
	int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, index, 0);
	int color = Color_Combo_Player(id);
	if (data != LOBBY_RANDOM) {
		GameDialogColors[data].Owner = color;
	}
	Fill_Color_Combos(dialog);
}

// FUNCTION: GAMEMD 0x004E4E20
int __fastcall Color_Combo_Data(HWND dialog, int id, int index)
{
	if (index == -1) {
		index = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
	}
	return SendDlgItemMessage(dialog, id, CB_GETITEMDATA, index, 0);
}

// FUNCTION: GAMEMD 0x004E4E60
int __fastcall Player_Start_Combo_ID(int slot)
{
	if (slot == 0) return IDC_START1;
	if (slot == 1) return IDC_START2;
	if (slot == 2) return IDC_START3;
	if (slot == 3) return IDC_START4;
	if (slot == 4) return IDC_START5;
	if (slot == 5) return IDC_START6;
	if (slot == 6) return IDC_START7;
	if (slot == 7) return IDC_START8;
	return -1;
}

// FUNCTION: GAMEMD 0x004E4EC0
int __fastcall Start_Combo_Player(int id)
{
	if (id == IDC_START1) return 0;
	if (id == IDC_START2) return 1;
	if (id == IDC_START3) return 2;
	if (id == IDC_START4) return 3;
	if (id == IDC_START5) return 4;
	if (id == IDC_START6) return 5;
	if (id == IDC_START7) return 6;
	if (id == IDC_START8) return 7;
	return -1;
}

extern char HostComboStartLabel[];
extern char ZeroLabel[];
extern char StartLabel8[];
extern char StartLabel7[];
extern char StartLabel6[];
extern char StartLabel5[];
extern char StartLabel4[];
extern char StartLabel3[];
extern char StartLabel2[];
extern char StartLabel1[];
extern char LetterDLabel[];
extern char LetterCLabel[];
extern char LetterBLabel[];
extern char LetterALabel[];
extern char NoneAsSymbolsLabel[];

// FUNCTION: GAMEMD 0x004E4F30
wchar_t const * __fastcall Start_Combo_Text(int)
{
	return StringTable::LoadString(HostComboStartLabel, NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x2eb);
}

struct GDNameEntry { char const *Name; int Value; int Owner; };
GDNameEntry GameDialogStartEntries[MAX_PLAYERS + 1];

// The blank entry shown for an observer, after the eight starting positions.
#define START_ENTRY_OBSERVER	8

// FUNCTION: GAMEMD 0x004E4F50
void Init_Start_Entries(void)
{
	GameDialogStartEntries[0].Name = StartLabel1;
	GameDialogStartEntries[1].Name = StartLabel2;
	GameDialogStartEntries[2].Name = StartLabel3;
	GameDialogStartEntries[3].Name = StartLabel4;
	GameDialogStartEntries[4].Name = StartLabel5;
	GameDialogStartEntries[5].Name = StartLabel6;
	GameDialogStartEntries[6].Name = StartLabel7;
	GameDialogStartEntries[7].Name = StartLabel8;
	GameDialogStartEntries[START_ENTRY_OBSERVER].Name = ZeroLabel;
	for (int i = 0; i < ARRAY_SIZE(GameDialogStartEntries); i++) {
		GameDialogStartEntries[i].Owner = -1;
	}
}

// FUNCTION: GAMEMD 0x004E4FC0
void __fastcall Set_Start_Entry_Count(int count)
{
	for (int i = 0; i < count; i++) {
		GameDialogStartEntries[i].Owner = -1;
	}
	for (int j = count; j < ARRAY_SIZE(GameDialogStartEntries); j++) {
		GameDialogStartEntries[j].Owner = LOBBY_RANDOM;
	}
}

// FUNCTION: GAMEMD 0x004E5000
int __fastcall Combo_Start(int id)
{
	int slot = Start_Combo_Player(id);
	for (int i = 0; i < ARRAY_SIZE(GameDialogStartEntries); i++) {
		if (GameDialogStartEntries[i].Owner == slot) return i;
	}
	return -1;
}

// FUNCTION: GAMEMD 0x004E50A0
bool __fastcall Start_Entry_Taken(int slot)
{
	return GameDialogStartEntries[slot].Owner != -1;
}

static inline int Add_Item(HWND item, char const *name, int data)
{
	int index = SendMessage(item, OD_COMBOADDSTRINGW, 0, (LPARAM)name);
	SendMessage(item, CB_SETITEMDATA, index, data);
	return index;
}

// FUNCTION: GAMEMD 0x004E50C0
void __fastcall Fill_Start_Combo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, OD_FILLITEMCOLORS, 0, TRUE);
	SendMessage(item, OD_SETMAXDROPITEMS, 0, 9);
	int index = SendMessage(item, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("GUI:RandomAsSymbols", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x341));
	SendMessage(item, CB_SETITEMDATA, index, LOBBY_RANDOM);
	int owner = Start_Combo_Player(id);
	int selected = 0;
	for (int i = 0; i < MAX_PLAYERS; i++) {
		bool mine = GameDialogStartEntries[i].Owner == owner;
		if (mine || GameDialogStartEntries[i].Owner == -1) {
			int pos = Add_Item(item, GameDialogStartEntries[i].Name, i);
			if (mine) {
				selected = pos;
			}
		}
	}
	SendMessage(item, CB_SETCURSEL, selected, 0);
	SendMessage(item, OD_DRAWDISABLED, 0, FALSE);
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

// FUNCTION: GAMEMD 0x004E5260
void __fastcall Fill_Random_Start_Combo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, OD_FILLITEMCOLORS, 0, TRUE);
	SendMessage(item, OD_SETMAXDROPITEMS, 0, 9);
	int index = SendMessage(item, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("GUI:RandomAsSymbols", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x36c));
	SendMessage(item, CB_SETITEMDATA, index, LOBBY_RANDOM);
	SendMessage(item, OD_SETCOLOR, index, -1);
	SendMessage(item, CB_SETCURSEL, 0, 0);
	SendMessage(item, OD_DRAWDISABLED, 0, TRUE);
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

// FUNCTION: GAMEMD 0x004E5310
void __fastcall Fill_Start_Combos(HWND dialog)
{
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		int id = Player_Start_Combo_ID(i);
		if ((Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) && (Session.Slots[i] == LobbyObserverEntry || Session.Slots[i]->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER)) {
			Fill_Random_Start_Combo(dialog, id);
		} else {
			Fill_Start_Combo(dialog, id);
		}
	}
}

void __fastcall Select_Start_Combo(HWND dialog, int id, int wanted);

// FUNCTION: GAMEMD 0x004E53D0
void __fastcall Select_Player_Start(HWND dialog, int slot)
{
	int wanted = LOBBY_RANDOM;
	int id = Player_Start_Combo_ID(slot);
	if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
		if (Session.Slots[slot] == LobbyObserverEntry && Session.Slots[slot]->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER) {
			wanted = START_ENTRY_OBSERVER;
		}
	}
	Select_Start_Combo(dialog, id, wanted);
}

// FUNCTION: GAMEMD 0x004E5480
void __fastcall Select_Start_Combo(HWND dialog, int id, int wanted)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	int owned = Combo_Start(id);
	if (owned != -1) {
		GameDialogStartEntries[owned].Owner = -1;
	}
	int count = SendDlgItemMessage(dialog, id, CB_GETCOUNT, 0, 0);
	for (int i = 0; i < count; i++) {
		int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, i, 0);
		if (data == wanted) {
			SendDlgItemMessage(dialog, id, CB_SETCURSEL, i, 0);
			if (data != LOBBY_RANDOM) {
				GameDialogStartEntries[data].Owner = Start_Combo_Player(id);
			}
			break;
		}
	}
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
	Fill_Start_Combos(dialog);
}

// FUNCTION: GAMEMD 0x004E5700
void __fastcall Start_Combo_Changed(HWND dialog, int id)
{
	int owned = Combo_Start(id);
	if (owned != -1) {
		GameDialogStartEntries[owned].Owner = -1;
	}
	int index = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
	int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, index, 0);
	int slot = Start_Combo_Player(id);
	if (data != LOBBY_RANDOM) {
		GameDialogStartEntries[data].Owner = slot;
	}
	Fill_Start_Combos(dialog);
}

// FUNCTION: GAMEMD 0x004E5900
int __fastcall Start_Combo_Data(HWND dialog, int id, int index)
{
	if (index == -1) {
		index = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
	}
	return SendDlgItemMessage(dialog, id, CB_GETITEMDATA, index, 0);
}

// FUNCTION: GAMEMD 0x004E5940
int __fastcall Player_Team_Combo_ID(int slot)
{
	if (slot == 0) return IDC_TEAM1;
	if (slot == 1) return IDC_TEAM2;
	if (slot == 2) return IDC_TEAM3;
	if (slot == 3) return IDC_TEAM4;
	if (slot == 4) return IDC_TEAM5;
	if (slot == 5) return IDC_TEAM6;
	if (slot == 6) return IDC_TEAM7;
	if (slot == 7) return IDC_TEAM8;
	return -1;
}

// FUNCTION: GAMEMD 0x004E59A0
int __fastcall Team_Combo_Player(int id)
{
	if (id == IDC_TEAM1) return 0;
	if (id == IDC_TEAM2) return 1;
	if (id == IDC_TEAM3) return 2;
	if (id == IDC_TEAM4) return 3;
	if (id == IDC_TEAM5) return 4;
	if (id == IDC_TEAM6) return 5;
	if (id == IDC_TEAM7) return 6;
	if (id == IDC_TEAM8) return 7;
	return -1;
}

// FUNCTION: GAMEMD 0x004E5A10
wchar_t const * __fastcall Team_Name(int color)
{
	if (color == LOBBY_RANDOM) return StringTable::LoadString("STT:PlayerColorRandom", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x422);
	if (color == 0) return StringTable::LoadString("STT:PlayerColorGold", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x424);
	if (color == 1) return StringTable::LoadString("STT:PlayerColorRed", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x426);
	if (color == 2) return StringTable::LoadString("STT:PlayerColorBlue", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x428);
	if (color == 3) return StringTable::LoadString("STT:PlayerColorGreen", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x42a);
	if (color == 4) return StringTable::LoadString("STT:PlayerColorObserver", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x42c);
	return NULL;
}

struct GDLetterEntry { void const *Text; int Value; int Owner; };
GDLetterEntry GameDialogTeamEntries[5];

// The blank entry shown for an observer, after the four teams.
#define TEAM_ENTRY_OBSERVER	4

// FUNCTION: GAMEMD 0x004E5AC0
void Init_Team_Entries(void)
{
	GameDialogTeamEntries[0].Text = StringTable::LoadString(LetterALabel, NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x437);
	GameDialogTeamEntries[1].Text = StringTable::LoadString(LetterBLabel, NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x438);
	GameDialogTeamEntries[2].Text = StringTable::LoadString(LetterCLabel, NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x439);
	GameDialogTeamEntries[3].Text = StringTable::LoadString(LetterDLabel, NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x43a);
	GameDialogTeamEntries[TEAM_ENTRY_OBSERVER].Text = ZeroLabel;
}

// FUNCTION: GAMEMD 0x004E5B40
bool __fastcall Team_Entry_Taken(int slot)
{
	return GameDialogTeamEntries[slot].Owner != -1;
}

MultiplayerGameMode * Get_Current_Game_Mode(void);
bool __fastcall Is_Current_Channel_Flag_8(void);

// FUNCTION: GAMEMD 0x004E5B60
void __fastcall Fill_Team_Combo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, OD_FILLITEMCOLORS, 0, TRUE);
	SendMessage(item, OD_SETMAXDROPITEMS, 0, 9);
	if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
		if (Session.MPGameMode && Session.MPGameMode->DefaultTeam() < 0) {
			Add_Item(item, (char const *)StringTable::LoadString(NoneAsSymbolsLabel, NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x456), LOBBY_RANDOM);
		}
	} else {
		MultiplayerGameMode * mode = Get_Current_Game_Mode();
		if (mode && mode->DefaultTeam() < 0) {
			Add_Item(item, (char const *)StringTable::LoadString(NoneAsSymbolsLabel, NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x45f), LOBBY_RANDOM);
		}
	}
	for (int i = 0; i < 4; i++) {
		Add_Item(item, (char const *)GameDialogTeamEntries[i].Text, i);
	}
	SendMessage(item, CB_SETCURSEL, 0, 0);
	SendMessage(item, OD_DRAWDISABLED, 0, FALSE);
	if (Session.Type == GAME_INTERNET && Is_Current_Channel_Flag_8()) {
		ShowWindow(item, SW_HIDE);
		HWND other = GetDlgItem(dialog, IDC_TEAM_LABEL);
		ShowWindow(other, SW_HIDE);
		return;
	}
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

// FUNCTION: GAMEMD 0x004E5CB0
void __fastcall Fill_Observer_Team_Combo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, OD_FILLITEMCOLORS, 0, TRUE);
	SendMessage(item, OD_SETMAXDROPITEMS, 0, 9);
	int index = SendMessage(item, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString(NoneAsSymbolsLabel, NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x48d));
	SendMessage(item, CB_SETITEMDATA, index, LOBBY_RANDOM);
	SendMessage(item, OD_SETCOLOR, index, -1);
	SendMessage(item, CB_SETCURSEL, 0, 0);
	SendMessage(item, OD_DRAWDISABLED, 0, TRUE);
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

// FUNCTION: GAMEMD 0x004E5D60
void __fastcall Fill_Team_Combos(HWND dialog)
{
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		int id = Player_Team_Combo_ID(i);
		if ((Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) && (Session.Slots[i] == LobbyObserverEntry || Session.Slots[i]->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER)) {
			Fill_Observer_Team_Combo(dialog, id);
		} else {
			Fill_Team_Combo(dialog, id);
		}
	}
}

void __fastcall Select_Team_Combo(HWND dialog, int id, int wanted);

// FUNCTION: GAMEMD 0x004E5E20
void __fastcall Select_Player_Team(HWND dialog, int slot)
{
	int wanted = -1;
	int id = Player_Team_Combo_ID(slot);
	if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
		if (Session.Slots[slot] == LobbyObserverEntry && Session.Slots[slot]->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER) {
			wanted = TEAM_ENTRY_OBSERVER;
		}
	}
	Select_Team_Combo(dialog, id, wanted);
}

// FUNCTION: GAMEMD 0x004E5ED0
void __fastcall Select_Team_Combo(HWND dialog, int id, int wanted)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	int count = SendDlgItemMessage(dialog, id, CB_GETCOUNT, 0, 0);
	for (int i = 0; i < count; i++) {
		int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, i, 0);
		if (data == wanted) {
			SendDlgItemMessage(dialog, id, CB_SETCURSEL, i, 0);
			if (data != LOBBY_RANDOM) {
				GameDialogTeamEntries[data].Owner = Team_Combo_Player(id);
			}
			break;
		}
	}
	if (Session.Type == GAME_INTERNET && Is_Current_Channel_Flag_8()) {
		ShowWindow(item, SW_HIDE);
		HWND other = GetDlgItem(dialog, IDC_TEAM_LABEL);
		ShowWindow(other, SW_HIDE);
		return;
	}
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

// FUNCTION: GAMEMD 0x004E6030
int __fastcall Team_Combo_Data(HWND dialog, int id, int index)
{
	if (index == -1) {
		index = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
	}
	return SendDlgItemMessage(dialog, id, CB_GETITEMDATA, index, 0);
}
