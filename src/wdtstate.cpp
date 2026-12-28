// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "wdtcampaign.h"
#include "geometry.h"
#include <math.h>
#include "wdtowner.hh"

// SYNTHETIC: GAMEMD 0x0076F260 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x0076F280 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x0076F2B0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x0076F2D0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x0076F2F0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x0076F310 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x0076F330 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x0076F350 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x0076F390 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x0076F3C0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x0076F3F0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x0076F420 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x0076F430 SYMBOL
// _$E38

// SYNTHETIC: GAMEMD 0x0076F450 SYMBOL
// _$E41

// FUNCTION: GAMEMD 0x0076F470
rc_ptr<WorldDominationTour::State> __fastcall WorldDominationTour::WDT_New_Map_State(rc_ptr<WDTState> const & state, unsigned int tick)
{
	return rc_ptr<State>(new State(state, tick));
}

// FUNCTION: GAMEMD 0x0076F500
rc_ptr<WorldDominationTour::State> __fastcall WorldDominationTour::WDT_New_Empty_Map_State(void)
{
	return rc_ptr<State>(new State());
}

// FUNCTION: GAMEMD 0x0076F560
WorldDominationTour::State::State(void) :
	Owners(NULL)
{
}

// FUNCTION: GAMEMD 0x0076F5A0
WorldDominationTour::State::State(rc_ptr<WDTState> const & state, unsigned int tick) :
	TourState(state),
	Owners(NULL)
{
	if (TourState.Get() != NULL && tick < TourState.Get()->NumTicks) {
		Owners = TourState.Get()->OwnerHistory[tick];
	}
}

// FUNCTION: GAMEMD 0x0076F600
int WorldDominationTour::State::Get_Territory_State(int territory)
{
	if (TourState.operator->() != NULL && Owners != NULL && (unsigned int)territory < TourState.Get()->NumTerritories) {
		switch (Owners[territory]) {
			case WDTState::CONTESTED:
				return(WDT_FACTION_DISPUTED);
			case WDTState::GDI:
				return(WDT_FACTION_ALLIED);
			case WDTState::NOD:
				return(WDT_FACTION_SOVIET);
		}
	}
	return(WDT_FACTION_NONE);
}

// FUNCTION: GAMEMD 0x0076F650
WorldDominationTour::State::~State(void)
{
}

// FUNCTION: GAMEMD 0x0076F670
int WorldDominationTour::State::Count_Owned_Territories(int faction)
{
	if (TourState.Get() != NULL && Owners != NULL) {
		int count = 0;
		unsigned char * owners = Owners;
		unsigned int i = TourState->NumTerritories;
		while (i--) {
			unsigned int owner = *owners;
			owners++;
			switch (owner) {
				case WDTState::GDI:
					if (faction == WDT_FACTION_ALLIED) {
						count++;
					}
					break;
				case WDTState::NOD:
					if (faction == WDT_FACTION_SOVIET) {
						count++;
					}
					break;
			}
		}
		return count;
	}
	return 0;
}

// SYNTHETIC: GAMEMD 0x0076F6C0
// ??_GState@WorldDominationTour@@UAEPAXI@Z
