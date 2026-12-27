// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "always.h"
#include "vector.h"
#include "widewstring.h"
#include "wstring.h"
#include "coord.h"

#include <windows.h>

class CCINIClass;
class NoInitClass;
class HouseClass;
class MultiMission;

class MultiplayerTeam
{
	public:
		MultiplayerTeam(WideWstring const & title, int index);
		virtual ~MultiplayerTeam(void);
		virtual bool IsTeamIncluded(int index);
		virtual bool SetPlayerTeam(int player);
		int CountMembers(void);
		int AddToList(HWND list);

		WideWstring Title;
		int Index;
};

class MultiplayerGameMode
{
	public:
		class InitializerBase
		{
			public:
				InitializerBase(void);
				virtual ~InitializerBase(void);
				virtual MultiplayerGameMode * Allocate(WideWstring const & title, WideWstring const & tooltip, Wstring const & inifile, Wstring const & mapfilter, bool randommapsallowed, int modeindex) = 0;
		};

		template<class Mode> class Initializer;

		static MultiplayerGameMode * __fastcall Get(int index);
		CCINIClass * GetINI(void);
		bool IsMapAllowed(MultiMission const * map);
		MultiplayerTeam * GetTeam(int index);
		void Clear_Teams(void);
		bool Create_Starting_Objects(void);

		MultiplayerGameMode(NoInitClass const &) {}
		MultiplayerGameMode(WideWstring const & title, WideWstring const & tooltip, Wstring const & inifile, Wstring const & mapfilter, bool randommapsallowed, int modeindex);
		virtual ~MultiplayerGameMode(void);
		virtual bool IsCooperative(void);
		virtual bool IsCampaignMode(void);
		virtual bool IsSelectionAllowed(WideWstring * error);
		virtual bool ApplyModeDefaults(void);
		virtual bool CheckStartConditions(WideWstring * message);
		virtual bool ApplyMapSelection(void);
		virtual bool IsCountryAllowed(unsigned country);
		virtual void ActivateMode(void);
		virtual void RequestPlayerRefresh(void);
		virtual int DefaultCountry(void);
		virtual int DefaultTeam(void);
		virtual int DefaultAITeam(void);
		virtual bool CanAllyWith(int index);
		virtual void InitCampaignScoreDialog(HWND dialog);
		virtual bool AreRandomMapsAllowed(void);
		virtual bool AreAIPlayersAllowed(void);
		virtual int FirstValidMapIndex(void);
		virtual void PopulateTeamDropdown(HWND hwnd, DynamicVectorClass<MultiplayerTeam *> * teams, MultiplayerTeam * team);
		virtual void DrawTeamDropdown(HWND hwnd, DynamicVectorClass<MultiMission const *> * maps, MultiMission const * map);
		virtual void PopulateTeamDropdownForPlayer(HWND hwnd, int index);
		virtual bool vt_entry_54(int index, DynamicVectorClass<int> picks);
		virtual bool SetCampaignInfo(int index, DynamicVectorClass<int> picks, char const * map, char const * name);
		virtual bool AddCampaignScore(unsigned map_index, unsigned time, unsigned scores);
		virtual bool SendCampaignOptions(void);
		virtual bool SendCampaignAISettings(void);
		virtual bool AddAIPlayers(void);
		virtual int RandomHumanCountryIndex(void);
		virtual int RandomAICountryIndex(void);
		virtual void DecodeCampaignOptions(unsigned version, unsigned text);
		virtual void RefreshDifficultySlider(HWND dialog);
		virtual bool UnfixAlliances(void);
		virtual bool StartingPositionsToHouseBaseCells(char unused);
		virtual bool Assign_Start_Positions(bool official);
		virtual bool AllyTeams(void);
		virtual bool OnGameStart(void);
		virtual void OnPlayerLeft(void);
		virtual void OnPlayerJoined(void);
		virtual int PlayerLimit(void);
		virtual void DeactivateMode(void);
		virtual void OnGameEnd(bool playerWon);
		virtual void ShowCampaignEndScore(unsigned won);
		virtual bool ShowCampaignScore(void);
		virtual void SetupRematch(void);
		virtual void RestorePlayers(void);
		virtual bool vt_entry_B4(DynamicVectorClass<int> list, int * out);
		virtual int AccomplishmentCode(void);
		virtual bool AreObserversAllowed(void);
		virtual void CreateMPTeams(DynamicVectorClass<MultiplayerTeam *> * teams);
		virtual Cell * AssignStartingPositionsToHouse(Cell * result, int house, DynamicVectorClass<Cell> * coords, unsigned char * satisfied);
		virtual bool SpawnBaseUnits(HouseClass * house, unsigned unused);
		virtual bool GenerateStartingUnits(HouseClass * house, int & amount);

		bool LobbyOpen;
		DynamicVectorClass<MultiplayerTeam *> MPTeams;
		WideWstring UIName;
		WideWstring CSFTooltip;
		int MPModeIndex;
		Wstring INIFilename;
		Wstring MapFilter;
		bool RandomMapsAllowed;
		CCINIClass * INI;
		bool AlliesAllowed;
		bool wolTourney;
		bool wolClanTourney;
		bool MustAlly;
};
