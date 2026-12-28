// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "geometry.h"
#include "mpsiege.h"
#include "session.h"
#include "scenario.h"
#include "house.h"
#include "houstype.h"
#include "building.h"
#include "rules.h"
#include "_rules.h"
#include <windows.h>
#undef LoadString
#include <stddef.h>
#include <string.h>
#include "stringtable.h"

// SYNTHETIC: GAMEMD 0x005CA420 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x005CA450 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x005CA470 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x005CA490 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x005CA4B0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x005CA4D0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x005CA4F0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x005CA530 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x005CA560 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x005CA590 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x005CA5C0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x005CA5D0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x005CA5F0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x005CA610 SYMBOL
// _$E48

#include "dbgprint.h"
#include "modeteam.hh"

int __fastcall Scan_Place_Object(ObjectClass * object, Cell const & cell, int start);

// FUNCTION: GAMEMD 0x005CA630
MultiplayerSiege::MultiplayerSiege(WideWstring const & title, WideWstring const & tooltip, Wstring const & inifile, Wstring const & mapfilter, bool randommapsallowed, int modeindex) :
	MultiplayerGameMode(title, tooltip, inifile, mapfilter, randommapsallowed, modeindex)
{
}

// FUNCTION: GAMEMD 0x005CA670
MultiplayerSiege::~MultiplayerSiege(void)
{
}

// FUNCTION: GAMEMD 0x005CA680
bool MultiplayerSiege::ApplyModeDefaults(void)
{
	if (!MultiplayerGameMode::ApplyModeDefaults()) {
		return(false);
	}
	if (Session.Players.Count() > 0) {
		Session.Players[0]->Slot.ModeTeamIndex = MODE_TEAM_DEFENDER;
		for (int i = 1; i < Session.Players.Count(); i++) {
			Session.Players[1]->Slot.ModeTeamIndex = MODE_TEAM_ATTACKER;
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005CA6D0
bool MultiplayerSiege::CheckStartConditions(WideWstring * message)
{
	if (!MultiplayerGameMode::CheckStartConditions(message)) {
		return(false);
	}
	bool defender = false;
	int attackers = 0;
	for (int i = 0; i < Session.Players.Count(); i++) {
		switch (Session.Players[i]->Slot.ModeTeamIndex) {
			case 0:
				break;
			case MODE_TEAM_DEFENDER:
				if (defender) {
					*message = StringTable::LoadString("MP:OnlyOneBeseiged", NULL, "D:\\ra2mdpost\\MPSiege.cpp", 0x33);
					return(false);
				}
				defender = true;
				break;
			case MODE_TEAM_ATTACKER:
				attackers++;
				break;
			default:
				*message = StringTable::LoadString("MP:IllegalTeam", NULL, "D:\\ra2mdpost\\MPSiege.cpp", 0x3c);
				return(false);
		}
	}
	if (!defender) {
		*message = StringTable::LoadString("MP:NoDefender", NULL, "D:\\ra2mdpost\\MPSiege.cpp", 0x41);
		return(false);
	}
	if (attackers < 1) {
		*message = StringTable::LoadString("MP:NoAttackers", NULL, "D:\\ra2mdpost\\MPSiege.cpp", 0x46);
		return(false);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005CA7D0
bool MultiplayerSiege::ApplyMapSelection(void)
{
	return(MultiplayerGameMode::ApplyMapSelection());
}

// FUNCTION: GAMEMD 0x005CA7E0
bool MultiplayerSiege::AreRandomMapsAllowed(void)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005CA7F0
bool MultiplayerSiege::UnfixAlliances(void)
{
	return(MultiplayerGameMode::UnfixAlliances());
}

// FUNCTION: GAMEMD 0x005CA800
bool MultiplayerSiege::Assign_Start_Positions(bool official)
{
	DynamicVectorClass<Cell> cells = Build_Start_Waypoint_List(official);
	unsigned char used[16];
	memset(used, 0, sizeof(used));
	int defender = 0;
	while (defender < Session.Players.Count()) {
		if (Session.Players[defender]->Slot.ModeTeamIndex == MODE_TEAM_DEFENDER) {
			break;
		}
		defender++;
	}
	if (defender >= Session.Players.Count()) {
		return(false);
	}
	int index = Session.Players[defender]->Slot.HouseIndex;
	if (index < 0 || index >= Houses.Count()) {
		return(false);
	}
	HouseClass * base = Houses[index];
	if (base->Class->IsMultiplayPassive) {
		return(false);
	}
	DebugString("Assigning Starting Points for Defending house %d (%s)\n", index, base->Class->Name());
	Cell first = cells[0];
	used[0] = 1;
	base->Set_Base_Spawn_Cell(first);
	for (int i = 0; i < Houses.Count(); i++) {
		HouseClass * house = Houses[i];
		if (!house->Class->IsMultiplayPassive && house != base) {
			DebugString("Assigning Starting Points for Attacking house %d (%s)\n", i, house->Class->Name());
			Cell cell;
			Cell chosen = *AssignStartingPositionsToHouse(&cell, i, &cells, used);
			house->Set_Base_Spawn_Cell(chosen);
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005CA9B0
void MultiplayerSiege::CreateMPTeams(DynamicVectorClass<MultiplayerTeam *> * teams)
{
	teams->Add(new MultiplayerObserverTeam);
	teams->Add(new MultiplayerSiegeDefenderTeam);
	teams->Add(new MultiplayerSiegeAttackerTeam);
}

// FUNCTION: GAMEMD 0x005CAAC0
bool MultiplayerSiege::SpawnBaseUnits(HouseClass * house, unsigned unused)
{
	int i = 0;
	while (i < Session.Players.Count()) {
		if (Session.Players[i]->Slot.HouseIndex == house->HeapID) {
			break;
		}
		i++;
	}
	if (i >= Session.Players.Count()) {
		MultiplayerGameMode::SpawnBaseUnits(house, unused);
		return(false);
	}
	if (Session.Players[i]->Slot.ModeTeamIndex != MODE_TEAM_DEFENDER) {
		return(MultiplayerGameMode::SpawnBaseUnits(house, unused));
	}
	BuildingTypeClass const * type = (BuildingTypeClass const *)house->FirstBuildableFromArray(Rule->BuildConst);
	if (type != NULL) {
		BuildingClass * building = new BuildingClass(type, house);
		if (building != NULL) {
			if (building->Unlimbo(house->Center_Of_Base()) || Scan_Place_Object(building, house->Get_Base_Center(), 1)) {
				return(true);
			}
			delete building;
		}
	}
	return(false);
}

// SYNTHETIC: GAMEMD 0x005CABD0
// ??_GMultiplayerSiege@@UAEPAXI@Z
