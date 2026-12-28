// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "coopcamp.h"
#include "ipxaddr.h"
#include "cell.h"
#include "multiplayer.h"

struct NodeNameType;

#include "campaignscore.h"

class CampaignEndScoreClass
{
	public:
		CampaignEndScoreClass(void);
		virtual ~CampaignEndScoreClass(void);
		virtual void Show(DynamicVectorClass<MPlayerScoreType *> stats, int total_time, int difficulty, int campaign_number, wchar_t const * title);
};

class MPCooperative : public MultiplayerGameMode
{
	public:
		MPCooperative(NoInitClass const & x) : MultiplayerGameMode(x) {}
		MPCooperative(WideWstring const & title, WideWstring const & tooltip, Wstring const & inifile, Wstring const & mapfilter, bool randommapsallowed, int modeindex);
		virtual ~MPCooperative(void);
		virtual bool IsCooperative(void) override;
		virtual bool IsCampaignMode(void) override;
		virtual bool ApplyModeDefaults(void) override;
		virtual bool CheckStartConditions(WideWstring * message) override;
		virtual bool ApplyMapSelection(void) override;
		virtual bool IsCountryAllowed(unsigned country) override;
		virtual void ActivateMode(void) override;
		virtual void RequestPlayerRefresh(void) override;
		virtual int DefaultCountry(void) override;
		virtual int FirstValidMapIndex(void) override;
		virtual bool SetCampaignInfo(int index, DynamicVectorClass<int> picks, char const * map, char const * name) override;
		virtual void InitCampaignScoreDialog(HWND dialog) override;
		virtual void DrawTeamDropdown(HWND hwnd, DynamicVectorClass<MultiMission const *> * maps, MultiMission const * map) override;
		virtual void PopulateTeamDropdownForPlayer(HWND hwnd, int index) override;
		virtual bool AddCampaignScore(unsigned map_index, unsigned time, unsigned scores) override;
		virtual bool SendCampaignOptions(void) override;
		virtual bool SendCampaignAISettings(void) override;
		virtual void DecodeCampaignOptions(unsigned version, unsigned text) override;
		virtual void RefreshDifficultySlider(HWND dialog) override;
		virtual bool UnfixAlliances(void) override;
		virtual bool AreRandomMapsAllowed(void) override;
		virtual bool AddAIPlayers(void) override;
		virtual bool Assign_Start_Positions(bool official) override;
		virtual bool AllyTeams(void) override;
		virtual bool OnGameStart(void) override;
		virtual void OnPlayerLeft(void) override;
		virtual void OnPlayerJoined(void) override;
		virtual int PlayerLimit(void) override;
		virtual void DeactivateMode(void) override;
		virtual void OnGameEnd(bool playerWon) override;
		virtual void ShowCampaignEndScore(unsigned won) override;
		virtual bool ShowCampaignScore(void) override;
		virtual void SetupRematch(void) override;
		virtual void RestorePlayers(void) override;
		virtual bool vt_entry_B4(DynamicVectorClass<int> list, int * out) override;
		virtual int AccomplishmentCode(void) override;
		virtual bool AreObserversAllowed(void) override;
		virtual Cell * AssignStartingPositionsToHouse(Cell * result, int house, DynamicVectorClass<Cell> * coords, unsigned char * satisfied) override;

		void Refresh_Player_Sides(HWND dialog);
		void Show_Campaign_Controls(HWND dialog, bool show);
		bool New_Campaign(void);
		int Pick_Start_Position(int house, DynamicVectorClass<Cell> * coords, unsigned char * satisfied);
		virtual int RandomHumanCountryIndex(void) override;
		virtual int RandomAICountryIndex(void) override;
		void Fill_Side_List(HWND dialog, int control);

		CoopCampaignClass * Current;
		int Field44;
		bool SavedCampaignChosen;
		bool SaveListed;
		int LoadedRecord;
		CampaignScoreClass * ScoreScreen;
		int HostIndex;
		DynamicVectorClass<NodeNameType *> Names;
		int House;
		char Pad74[0x9C - 0x74];
		int Seed;
		int TechLevel;
		int UnitCount;
		int Credits;
		bool FogOfWar;
		bool BridgeDestruction;
		bool Goodies;
		bool MCVRedeploy;
		bool AlliesAllowed;
		bool HarvTruce;
		bool Bases;
		bool CTF;
		int AIPlayers;
		int AIDifficulty;
		bool ShortGame;
		bool SWAllowed;
		bool BuildOffAlly;
		bool CrapEngineers;
		int GameSpeed;
		IPXAddressClass Addresses[MAX_PLAYERS];
		int PlayerFirewall[MAX_PLAYERS];
		int PlayerPortBase[MAX_PLAYERS];
		wchar_t MasterPlayerName[22];
		int MasterPlayerID;
		char PlayerPorts[16];
		DynamicVectorClass<int> HouseChoices[MAX_PLAYERS];
		DynamicVectorClass<int> ColorChoices[MAX_PLAYERS];
		DynamicVectorClass<CoopCampaignClass *> Campaigns;
		int CampaignIndex;
		bool PlayersChanged;
};
