// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "globals.h"
#include "geometry.h"
#include "rect.h"
#include "house.h"
#include "scenario.h"
#include <string.h>
#include <windows.h>

enum PlayerAtType {
	PLAYER_AT_A = 4475,
	PLAYER_AT_B,
	PLAYER_AT_C,
	PLAYER_AT_D,
	PLAYER_AT_E,
	PLAYER_AT_F,
	PLAYER_AT_G,
	PLAYER_AT_H
};
#undef LoadString

// SYNTHETIC: GAMEMD 0x00510B00 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00510B30 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00510B50 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x00510B70 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x00510B90 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x00510BB0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x00510BD0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00510C10 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00510C40 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00510C70 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x00510CA0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x00510CB0 SYMBOL
// _$E35


// SYNTHETIC: GAMEMD 0x00510CD0 SYMBOL
// _$E38

// SYNTHETIC: GAMEMD 0x00510CF0 SYMBOL
// _$E41


// FUNCTION: GAMEMD 0x00510D10
void __fastcall Add_Player_At_Names(HWND hwnd)
{
	{
		int item = SendMessage(hwnd, CB_ADDSTRING, 0, (LPARAM)"<Player @ A>");
		SendMessage(hwnd, CB_SETITEMDATA, item, PLAYER_AT_A);
	}
	{
		int item = SendMessage(hwnd, CB_ADDSTRING, 0, (LPARAM)"<Player @ B>");
		SendMessage(hwnd, CB_SETITEMDATA, item, PLAYER_AT_B);
	}
	{
		int item = SendMessage(hwnd, CB_ADDSTRING, 0, (LPARAM)"<Player @ C>");
		SendMessage(hwnd, CB_SETITEMDATA, item, PLAYER_AT_C);
	}
	{
		int item = SendMessage(hwnd, CB_ADDSTRING, 0, (LPARAM)"<Player @ D>");
		SendMessage(hwnd, CB_SETITEMDATA, item, PLAYER_AT_D);
	}
	{
		int item = SendMessage(hwnd, CB_ADDSTRING, 0, (LPARAM)"<Player @ E>");
		SendMessage(hwnd, CB_SETITEMDATA, item, PLAYER_AT_E);
	}
	{
		int item = SendMessage(hwnd, CB_ADDSTRING, 0, (LPARAM)"<Player @ F>");
		SendMessage(hwnd, CB_SETITEMDATA, item, PLAYER_AT_F);
	}
	{
		int item = SendMessage(hwnd, CB_ADDSTRING, 0, (LPARAM)"<Player @ G>");
		SendMessage(hwnd, CB_SETITEMDATA, item, PLAYER_AT_G);
	}
	{
		int item = SendMessage(hwnd, CB_ADDSTRING, 0, (LPARAM)"<Player @ H>");
		SendMessage(hwnd, CB_SETITEMDATA, item, PLAYER_AT_H);
	}
}

// FUNCTION: GAMEMD 0x00510E10
void __fastcall Name_From_Player_At(int index, char * buffer, int size)
{
	if (size < 16) {
		if (size < 1) return;
		buffer[0] = '\0';
	}
	if (index == PLAYER_AT_A) {
		strcpy(buffer, "<Player @ A>");
	} else if (index == PLAYER_AT_B) {
		strcpy(buffer, "<Player @ B>");
	} else if (index == PLAYER_AT_C) {
		strcpy(buffer, "<Player @ C>");
	} else if (index == PLAYER_AT_D) {
		strcpy(buffer, "<Player @ D>");
	} else if (index == PLAYER_AT_E) {
		strcpy(buffer, "<Player @ E>");
	} else if (index == PLAYER_AT_F) {
		strcpy(buffer, "<Player @ F>");
	} else if (index == PLAYER_AT_G) {
		strcpy(buffer, "<Player @ G>");
	} else if (index == PLAYER_AT_H) {
		strcpy(buffer, "<Player @ H>");
	} else {
		strcpy(buffer, "");
	}
}

// FUNCTION: GAMEMD 0x00510ED0
// FindByPlayerAt
HouseClass * __fastcall FindByPlayerAt(int index)
{
	int house;
	if (index == PLAYER_AT_A) {
		house = Scen->Get_House_Index(0);
	} else if (index == PLAYER_AT_B) {
		house = Scen->Get_House_Index(1);
	} else if (index == PLAYER_AT_C) {
		house = Scen->Get_House_Index(2);
	} else if (index == PLAYER_AT_D) {
		house = Scen->Get_House_Index(3);
	} else if (index == PLAYER_AT_E) {
		house = Scen->Get_House_Index(4);
	} else if (index == PLAYER_AT_F) {
		house = Scen->Get_House_Index(5);
	} else if (index == PLAYER_AT_G) {
		house = Scen->Get_House_Index(6);
	} else if (index == PLAYER_AT_H) {
		house = Scen->Get_House_Index(7);
	} else {
		return NULL;
	}
	if (house >= 0 && house < Houses.Count()) {
		return Houses[house];
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x00510F60
bool __fastcall Index_IsMP(int index)
{
	if (index == PLAYER_AT_A || index == PLAYER_AT_B || index == PLAYER_AT_C || index == PLAYER_AT_D
		|| index == PLAYER_AT_E || index == PLAYER_AT_F || index == PLAYER_AT_G || index == PLAYER_AT_H) {
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00510FB0
int __fastcall GetPlayerAtFromString(char const * name)
{
	if (strcmp(name, "<Player @ A>") == 0) return PLAYER_AT_A;
	if (strcmp(name, "<Player @ B>") == 0) return PLAYER_AT_B;
	if (strcmp(name, "<Player @ C>") == 0) return PLAYER_AT_C;
	if (strcmp(name, "<Player @ D>") == 0) return PLAYER_AT_D;
	if (strcmp(name, "<Player @ E>") == 0) return PLAYER_AT_E;
	if (strcmp(name, "<Player @ F>") == 0) return PLAYER_AT_F;
	if (strcmp(name, "<Player @ G>") == 0) return PLAYER_AT_G;
	return strcmp(name, "<Player @ H>") == 0 ? PLAYER_AT_H : -1;
}
