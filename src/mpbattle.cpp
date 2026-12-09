// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "mpbattle.h"

// FUNCTION: GAMEMD 0x005C0DD0
MultiplayerBattle::MultiplayerBattle(WideWstring const & title, WideWstring const & tooltip, Wstring const & inifile, Wstring const & mapfilter, bool aiallowed, int modeindex) :
	MultiplayerGameMode(title, tooltip, inifile, mapfilter, aiallowed, modeindex)
{
}

// FUNCTION: GAMEMD 0x005C0E10
MultiplayerBattle::~MultiplayerBattle(void)
{
}

// FUNCTION: GAMEMD 0x005C0E20
bool MultiplayerBattle::vt_entry_40(void)
{
	return(true);
}

// FUNCTION: GAMEMD 0x005C0E30
bool MultiplayerGameMode::vt_entry_04(void)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005C0E40
bool MultiplayerGameMode::vt_entry_08(void)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005C0E50
bool MultiplayerGameMode::vt_entry_0C(WideWstring * error)
{
	return(true);
}

// FUNCTION: GAMEMD 0x005C0E60
void MultiplayerGameMode::vt_entry_20(void)
{
}

// FUNCTION: GAMEMD 0x005C0E70
void MultiplayerGameMode::vt_entry_24(void)
{
}

// FUNCTION: GAMEMD 0x005C0E80
void MultiplayerGameMode::vt_entry_38(HWND dialog)
{
}

// FUNCTION: GAMEMD 0x005C0E90
bool MultiplayerGameMode::vt_entry_58(int index, DynamicVectorClass<int> picks, char const * map, char const * name)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005C0EB0
bool MultiplayerGameMode::vt_entry_54(int index, DynamicVectorClass<int> picks)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005C0ED0
bool MultiplayerGameMode::vt_entry_5C(unsigned a, unsigned b, unsigned c)
{
	return(true);
}

// FUNCTION: GAMEMD 0x005C0EE0
bool MultiplayerGameMode::vt_entry_68(void)
{
	return(true);
}

// FUNCTION: GAMEMD 0x005C0EF0
void MultiplayerGameMode::vt_entry_74(unsigned a, unsigned b)
{
}

// FUNCTION: GAMEMD 0x005C0F00
void MultiplayerGameMode::vt_entry_78(HWND dialog)
{
}

// FUNCTION: GAMEMD 0x005C0F10
void MultiplayerGameMode::vt_entry_90(void)
{
}

// FUNCTION: GAMEMD 0x005C0F20
void MultiplayerGameMode::vt_entry_94(void)
{
}

// FUNCTION: GAMEMD 0x005C0F30
int MultiplayerGameMode::vt_entry_98(void)
{
	return(-1);
}

// FUNCTION: GAMEMD 0x005C0F40
void MultiplayerGameMode::vt_entry_9C(void)
{
}

// FUNCTION: GAMEMD 0x005C0F50
void MultiplayerGameMode::vt_entry_A0(bool playerWon)
{
}

// FUNCTION: GAMEMD 0x005C0F60
void MultiplayerGameMode::vt_entry_A4(unsigned a)
{
}

// FUNCTION: GAMEMD 0x005C0F70
bool MultiplayerGameMode::vt_entry_A8(void)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005C0F80
void MultiplayerGameMode::vt_entry_AC(void)
{
}

// FUNCTION: GAMEMD 0x005C0F90
void MultiplayerGameMode::vt_entry_B0(void)
{
}

// FUNCTION: GAMEMD 0x005C0FA0
bool MultiplayerGameMode::vt_entry_B4(DynamicVectorClass<int> list, int * out)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005C0FC0
int MultiplayerGameMode::vt_entry_B8(void)
{
	return(0);
}

// FUNCTION: GAMEMD 0x005C0FD0
bool MultiplayerGameMode::vt_entry_BC(void)
{
	return(true);
}

// SYNTHETIC: GAMEMD 0x005C0FE0
// ??_GMultiplayerBattle@@UAEPAXI@Z
