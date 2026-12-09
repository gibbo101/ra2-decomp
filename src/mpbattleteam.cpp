// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "multiplayer.h"

WideWstring __fastcall WideWstring_FromInt(int value);

class MultiplayerBattleTeam : public MultiplayerTeam
{
	public:
		MultiplayerBattleTeam(WideWstring const & title, int index);
		virtual bool IsTeamIncluded(int index);
		virtual bool SetPlayerTeam(int player);
};

// FUNCTION: GAMEMD 0x005C1010
MultiplayerBattleTeam::MultiplayerBattleTeam(WideWstring const & title, int index) :
	MultiplayerTeam(title, index)
{
}

// FUNCTION: GAMEMD 0x005C1030
MultiplayerTeam * __fastcall Create_Battle_Team(int index)
{
	return(new MultiplayerBattleTeam(WideWstring_FromInt(index), index));
}

// FUNCTION: GAMEMD 0x005C1090
bool MultiplayerBattleTeam::IsTeamIncluded(int index)
{
	return(MultiplayerTeam::IsTeamIncluded(index) ? true : false);
}

// FUNCTION: GAMEMD 0x005C10B0
bool MultiplayerBattleTeam::SetPlayerTeam(int player)
{
	return(MultiplayerTeam::SetPlayerTeam(player) ? true : false);
}

// SYNTHETIC: GAMEMD 0x005C10D0
// ??_GMultiplayerBattleTeam@@UAEPAXI@Z
