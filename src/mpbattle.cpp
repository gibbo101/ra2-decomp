// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "mpbattle.h"

// FUNCTION: GAMEMD 0x005C0DD0
MultiplayerBattle::MultiplayerBattle(WideWstring const & title, WideWstring const & tooltip, Wstring const & inifile, Wstring const & mapfilter, bool randommapsallowed, int modeindex) :
	MultiplayerGameMode(title, tooltip, inifile, mapfilter, randommapsallowed, modeindex)
{
}

// FUNCTION: GAMEMD 0x005C0E10
MultiplayerBattle::~MultiplayerBattle(void)
{
}

// FUNCTION: GAMEMD 0x005C0E20
bool MultiplayerBattle::AreAIPlayersAllowed(void)
{
	return(true);
}

// FUNCTION: GAMEMD 0x005C0E30
bool MultiplayerGameMode::IsCooperative(void)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005C0E40
bool MultiplayerGameMode::IsCampaignMode(void)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005C0E50
bool MultiplayerGameMode::IsSelectionAllowed(WideWstring * error)
{
	return(true);
}

// FUNCTION: GAMEMD 0x005C0E60
void MultiplayerGameMode::ActivateMode(void)
{
}

// FUNCTION: GAMEMD 0x005C0E70
void MultiplayerGameMode::RequestPlayerRefresh(void)
{
}

// FUNCTION: GAMEMD 0x005C0E80
void MultiplayerGameMode::InitCampaignScoreDialog(HWND dialog)
{
}

// FUNCTION: GAMEMD 0x005C0E90
bool MultiplayerGameMode::SetCampaignInfo(int index, DynamicVectorClass<int> picks, char const * map, char const * name)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005C0EB0
bool MultiplayerGameMode::vt_entry_54(int index, DynamicVectorClass<int> picks)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005C0ED0
bool MultiplayerGameMode::AddCampaignScore(unsigned map_index, unsigned time, unsigned scores)
{
	return(true);
}

// FUNCTION: GAMEMD 0x005C0EE0
bool MultiplayerGameMode::AddAIPlayers(void)
{
	return(true);
}

// FUNCTION: GAMEMD 0x005C0EF0
void MultiplayerGameMode::DecodeCampaignOptions(unsigned version, unsigned text)
{
}

// FUNCTION: GAMEMD 0x005C0F00
void MultiplayerGameMode::RefreshDifficultySlider(HWND dialog)
{
}

// FUNCTION: GAMEMD 0x005C0F10
void MultiplayerGameMode::OnPlayerLeft(void)
{
}

// FUNCTION: GAMEMD 0x005C0F20
void MultiplayerGameMode::OnPlayerJoined(void)
{
}

// FUNCTION: GAMEMD 0x005C0F30
int MultiplayerGameMode::PlayerLimit(void)
{
	return(-1);
}

// FUNCTION: GAMEMD 0x005C0F40
void MultiplayerGameMode::DeactivateMode(void)
{
}

// FUNCTION: GAMEMD 0x005C0F50
void MultiplayerGameMode::OnGameEnd(bool playerWon)
{
}

// FUNCTION: GAMEMD 0x005C0F60
void MultiplayerGameMode::ShowCampaignEndScore(unsigned won)
{
}

// FUNCTION: GAMEMD 0x005C0F70
bool MultiplayerGameMode::ShowCampaignScore(void)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005C0F80
void MultiplayerGameMode::SetupRematch(void)
{
}

// FUNCTION: GAMEMD 0x005C0F90
void MultiplayerGameMode::RestorePlayers(void)
{
}

// FUNCTION: GAMEMD 0x005C0FA0
bool MultiplayerGameMode::vt_entry_B4(DynamicVectorClass<int> list, int * out)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005C0FC0
int MultiplayerGameMode::AccomplishmentCode(void)
{
	return(0);
}

// FUNCTION: GAMEMD 0x005C0FD0
bool MultiplayerGameMode::AreObserversAllowed(void)
{
	return(true);
}

// SYNTHETIC: GAMEMD 0x005C0FE0
// ??_GMultiplayerBattle@@UAEPAXI@Z
