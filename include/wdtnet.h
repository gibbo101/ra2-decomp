// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "data.h"
#include "wstring.h"
#include "widewstring.h"
#include "point.h"
#include "vector.h"
#include "rcptr.h"
#include "refcount.h"

class MSFont;
class ConvertClass;
class MSAnimEntry;
class MSSfxEntry;
class INIClass;
struct GameOptionsType;
template<class T> class DynamicVectorClass;

#define MAX_WDT_TERRITORIES 100

void WDT_Game_Option_Append_Comma(char *str, int len);

class WDTTerritory : public ReferenceCounted {
	public:
		WDTTerritory(void);
		virtual ~WDTTerritory(void);

		bool operator==(const WDTTerritory &that) const { return(Index == that.Index); }
		bool operator!=(const WDTTerritory &that) const { return(Index != that.Index); }

		GameOptionsType *Get_Game_Options(void);

		char *To_String(void);

		int WDT_Get_Unit_Count(void) { return(UnitCount); }
		int WDT_Get_Tech_Level(void) { return(TechLevel); }

	public:
		int Index;
		unsigned short Seed;
		unsigned char UnitCount;
		unsigned char TechLevel;
		unsigned short StartingCredits;
		unsigned char Width;
		unsigned char Height;
		unsigned char NumPlayers;
		int Resources;
		unsigned char MapType;
		unsigned char Biome;
		unsigned char Time;

		unsigned char CliffsMin;
		unsigned char CliffsMax;
		unsigned char CliffsDefault;

		unsigned char AccessibilityMin;
		unsigned char AccessibilityMax;
		unsigned char AccessibilityDefault;

		unsigned char HillsMin;
		unsigned char HillsMax;
		unsigned char HillsDefault;

		unsigned char WaterMin;
		unsigned char WaterMax;
		unsigned char WaterDefault;

		unsigned char TiberiumAmountMin;
		unsigned char TiberiumAmountMax;
		unsigned char TiberiumAmountDefault;

		unsigned char TiberiumFieldsMin;
		unsigned char TiberiumFieldsMax;
		unsigned char TiberiumFieldsDefault;

		unsigned char VegetationMin;
		unsigned char VegetationMax;
		unsigned char VegetationDefault;

		unsigned char CitiesMin;
		unsigned char CitiesMax;
		unsigned char CitiesDefault;
		union {
			struct {

				unsigned int TimeTransitions : 1;

				unsigned int TiberiumCreatures : 1;

				unsigned int AlliesAllowed : 1;

				unsigned int HarvTruce : 1;

				unsigned int Bases : 1;

				unsigned int MCVRedeploy : 1;

				unsigned int FogOfWar : 1;

				unsigned int BridgeDestruction : 1;

				unsigned int Goodies : 1;

				unsigned int BlueTiberium : 1;

				unsigned int ShortGame : 1;

				unsigned int CrapEngineer : 1;
			};

			unsigned int Booleans;
		};
		union {
			struct {

				unsigned int UserModTimeTransitions : 1;
				unsigned int UserModTiberiumCreatures : 1;
				unsigned int UserModAlliances : 1;
				unsigned int UserModHarvesterTruce : 1;
				unsigned int UserModBases : 1;
				unsigned int UserModMCVRedeploy : 1;
				unsigned int UserModFogOfWar : 1;
				unsigned int UserModBridgeDestruction : 1;
				unsigned int UserModCrates : 1;
				unsigned int UserModBlueTiberium : 1;
				unsigned int UserModShortGame : 1;
				unsigned int UserModCrapEngineer : 1;
				unsigned int UserModBiome : 1;
				unsigned int UserModTime : 1;
				unsigned int UserModNumPlayers : 1;
				unsigned int UserModUnitCount : 1;
				unsigned int UserModTechLevel : 1;
				unsigned int UserModCredits : 1;
				unsigned int UserModCliffs : 1;
				unsigned int UserModAccessability : 1;
				unsigned int UserModHills : 1;
				unsigned int UserModTiberiumAmount : 1;
				unsigned int UserModTiberiumFields : 1;
				unsigned int UserModWater : 1;
				unsigned int UserModVegetation : 1;
				unsigned int UserModCities : 1;
				unsigned int UserModWidth : 1;
				unsigned int UserModHeight : 1;
				unsigned int UserModSeed : 1;
				unsigned int UserModVeinholeMonsters : 1;
			};

			unsigned int UserModBooleans;
		};
};

enum {

	MIN_TERRITORY_DATA_SIZE = size_of(WDTTerritory, Seed)
							+ size_of(WDTTerritory, UnitCount)
							+ size_of(WDTTerritory, TechLevel)
							+ size_of(WDTTerritory, StartingCredits)
							+ size_of(WDTTerritory, MapType)
							+ size_of(WDTTerritory, Time)
							+ size_of(WDTTerritory, Width)
							+ size_of(WDTTerritory, Height)
							+ size_of(WDTTerritory, NumPlayers)
							+ sizeof(unsigned char)
							+ size_of(WDTTerritory, CliffsDefault)
							+ size_of(WDTTerritory, AccessibilityDefault)
							+ size_of(WDTTerritory, HillsDefault)
							+ size_of(WDTTerritory, TiberiumAmountDefault)
							+ size_of(WDTTerritory, TiberiumFieldsDefault)
							+ size_of(WDTTerritory, WaterDefault)
							+ size_of(WDTTerritory, VegetationDefault)
							+ size_of(WDTTerritory, CitiesDefault)
							+ size_of(WDTTerritory, Booleans)
							+ size_of(WDTTerritory, UserModBooleans),
};

class WDTState : public ReferenceCounted {
	public:
		WDTState(void);
		WDTState(void *data);
		virtual ~WDTState(void);

		bool Has_Owner_History(void);
		bool Is_Previous_Cycle(void);

		bool Create_History(void *data, int size);
		bool Create_Territories(void *data, int size);

		char *To_String(void);

		enum State {
			UNASSIGNED = -1,
			CONTESTED,
			GDI,
			NOD,
		};

	public:
		char *ShortDesc;
		char *LongDesc;
		char *WebURL;
		unsigned char MapID;
		unsigned int CycleID;
		unsigned int CycleLength;
		unsigned int NumTerritories;
		unsigned int NumTicks;
		unsigned int TickTime;
		DynamicVectorClass<rc_ptr<WDTTerritory> > Territories;
		unsigned char **OwnerHistory;
		bool IsPreviousCycle;
};

rc_ptr<WDTTerritory> WDT_New_Territory(void);
rc_ptr<WDTState> WDT_New_State(void *data);
