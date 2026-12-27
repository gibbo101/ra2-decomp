// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "rect.h"
#include "geometry.h"
#include "mpfreeforall.h"
#include "session.h"
#include <windows.h>
#undef LoadString
#include <math.h>
#include "modeteam.hh"

// SYNTHETIC: GAMEMD 0x005C5AD0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x005C5AF0 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x005C5B20 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x005C5B40 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x005C5B60 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x005C5B80 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x005C5BA0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x005C5BC0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x005C5C00 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x005C5C30 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x005C5C60 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x005C5C90 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x005C5CA0 SYMBOL
// _$E38

int __fastcall Clear_ComboBox(HWND list);

// SYNTHETIC: GAMEMD 0x005C5CC0 SYMBOL
// _$E41

// FUNCTION: GAMEMD 0x005C5CE0
FreeForAll::FreeForAll(WideWstring const & title, WideWstring const & tooltip, Wstring const & inifile, Wstring const & mapfilter, bool randommapsallowed, int modeindex) :
	MultiplayerGameMode(title, tooltip, inifile, mapfilter, randommapsallowed, modeindex)
{
}

// FUNCTION: GAMEMD 0x005C5D20
FreeForAll::~FreeForAll(void)
{
}

// FUNCTION: GAMEMD 0x005C5D30
bool FreeForAll::ApplyModeDefaults(void)
{
	return(MultiplayerGameMode::ApplyModeDefaults());
}

// FUNCTION: GAMEMD 0x005C5D40
bool FreeForAll::CheckStartConditions(WideWstring * message)
{
	if (!MultiplayerGameMode::CheckStartConditions(message)) {
		return(false);
	}
	NodeNameType * node;
	for (int i = 0; i < Session.Players.Count(); i++) {
		node = Session.Players[i];
		if (node->Slot.ModeTeamIndex != MODE_TEAM_OBSERVER) {
			Session.Players[i]->Slot.ModeTeamIndex = i;
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005C5D90
bool FreeForAll::ApplyMapSelection(void)
{
	if (!MultiplayerGameMode::ApplyMapSelection()) {
		return(false);
	}
	for (int i = 0; i < Session.Players.Count(); i++) {
		if (Session.Players[i]->Slot.ModeTeamIndex != MODE_TEAM_OBSERVER) {
			Session.Players[i]->Slot.ModeTeamIndex = i;
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005C5DD0
void FreeForAll::PopulateTeamDropdownForPlayer(HWND hwnd, int index)
{
	Clear_ComboBox(hwnd);
	MultiplayerTeam * team = GetTeam(index);
	if (team) {
		team->AddToList(hwnd);
	}
	team = GetTeam(-1);
	if (team) {
		team->AddToList(hwnd);
	}
	SendMessage(hwnd, CB_SETCURSEL, 0, 0);
}

// FUNCTION: GAMEMD 0x005C5E30
bool FreeForAll::AreAIPlayersAllowed(void)
{
	return(true);
}

// SYNTHETIC: GAMEMD 0x005C5E40
// ??_GFreeForAll@@UAEPAXI@Z
