// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "multiplayer.h"

class MultiplayerObserverTeam : public MultiplayerTeam
{
	public:
		MultiplayerObserverTeam(void);
		virtual bool IsTeamIncluded(int index) override;
};

class MultiplayerSiegeDefenderTeam : public MultiplayerTeam
{
	public:
		MultiplayerSiegeDefenderTeam(void);
		virtual ~MultiplayerSiegeDefenderTeam(void);
		virtual bool IsTeamIncluded(int index) override;
};

class MultiplayerSiegeAttackerTeam : public MultiplayerTeam
{
	public:
		MultiplayerSiegeAttackerTeam(void);
		virtual ~MultiplayerSiegeAttackerTeam(void);
};

class MultiplayerSiege : public MultiplayerGameMode
{
	public:
		MultiplayerSiege(NoInitClass const & x) : MultiplayerGameMode(x) {}
		MultiplayerSiege(WideWstring const & title, WideWstring const & tooltip, Wstring const & inifile, Wstring const & mapfilter, bool randommapsallowed, int modeindex);
		virtual ~MultiplayerSiege(void);
		virtual bool ApplyModeDefaults(void) override;
		virtual bool CheckStartConditions(WideWstring * message) override;
		virtual bool ApplyMapSelection(void) override;
		virtual bool AreRandomMapsAllowed(void) override;
		virtual bool UnfixAlliances(void) override;
		virtual bool StartingPositionsToHouseBaseCells2(bool arg) override;
		virtual void CreateMPTeams(DynamicVectorClass<MultiplayerTeam *> * teams) override;
		virtual bool SpawnBaseUnits(HouseClass * house, unsigned unused) override;
};
