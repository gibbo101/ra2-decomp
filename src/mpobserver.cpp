// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "mpsiege.h"
#include "stringtable.h"
#include "modeteam.hh"

// FUNCTION: GAMEMD 0x005C9470
MultiplayerObserverTeam::MultiplayerObserverTeam(void) :
	MultiplayerTeam(StringTable::LoadString("MP:ObserverTeam", NULL, "D:\\ra2mdpost\\MPObserver.cpp", 5), MODE_TEAM_OBSERVER)
{
}

// FUNCTION: GAMEMD 0x005C94C0
bool MultiplayerObserverTeam::IsTeamIncluded(int index)
{
	return(MultiplayerTeam::IsTeamIncluded(index));
}

// SYNTHETIC: GAMEMD 0x005C94D0
// ??_GMultiplayerObserverTeam@@UAEPAXI@Z
