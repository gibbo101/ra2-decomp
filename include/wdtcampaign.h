// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "wdtconflict.h"

namespace WorldDominationTour
{
	class CampaignProperties : public ReferenceCounted {
		public:
			CampaignProperties(rc_ptr<WDTState> const & state);
			virtual ~CampaignProperties(void);
			int Get_Cycle_ID(void);
			int Get_Current_Tick(void);
			int Get_Map_ID(void);
			int Get_Layout(void);
			Wstring Get_Web_URL(void);

		public:
			rc_ptr<WDTState> State;
			WideWstring ShortDesc;
			WideWstring LongDesc;
	};

	class Campaign : public ReferenceCounted {
		public:
			Campaign(Wstring const & name, rc_ptr<CampaignProperties> const & props);
			virtual ~Campaign(void);
			bool Is_Different_Cycle(void);
			bool Is_Different(int index);
			int Get_Previous_Tick(int index);
			void Write_INI(int index);
			void Reset_INI(void);
			CONFLICT_ITER Get_Conflicts(void) { return(CONFLICT_ITER(Conflicts)); }
			CONFLICT_ITER Get_Conflict_Iterator(int index);
			void Set_Faction(int faction);
			int Get_Faction(void) const { return(PlayerFaction); }

		public:
			rc_ptr<CampaignProperties> Properties;
			rc_ptr<History> CycleHistory;
			CONFLICT_LIST Conflicts;
			int CycleID;
			int PreviousTicks[4];
			int PlayerFaction;
			Wstring Name;
	};
};

rc_ptr<WorldDominationTour::History> __fastcall FUN_00767B00(rc_ptr<WDTState> const & state);
rc_ptr<WorldDominationTour::Conflict> __fastcall FUN_00765F60(rc_ptr<WDTTerritory> const & territory);
rc_ptr<WorldDominationTour::CampaignProperties> __fastcall FUN_0076BE90(rc_ptr<WDTState> const & state);
rc_ptr<WorldDominationTour::Campaign> __fastcall FUN_00764B30(Wstring const & name, rc_ptr<WorldDominationTour::CampaignProperties> const & props);
void WDT_Review_Campaign(WorldDominationTour::Campaign * campaign);
bool WDT_Select_Campaign(WorldDominationTour::Campaign * campaign, bool vq_anim);
void __fastcall FUN_0076ECD0(rc_ptr<WorldDominationTour::Campaign> * campaign, int theater);
bool __fastcall FUN_0076ED10(rc_ptr<WorldDominationTour::Campaign> * campaign, int theater);
