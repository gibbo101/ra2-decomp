// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "ccini.h"
#include "vector.h"
#include "wstring.h"

struct MPlayerScoreType;

class CoopCampaignClass
{
	public:
		CoopCampaignClass * Init_Empty(void);
		CoopCampaignClass * Init_For_Players(wchar_t const * name, wchar_t const * map);
		void Free_Maps(void);
		void Set_Players(wchar_t const * name, wchar_t const * map);
		bool Next_Map(void);
		bool Get_Campaign_Type(int * out);
		bool Get_Map_Count(int * out);
		bool Get_Current_Map(int * out);
		bool Get_Scores(DynamicVectorClass<MPlayerScoreType *> * list, int * out);
		bool Clear_Saved_Campaign(void);
		bool Load_Saved_Campaign(void);
		bool Save_Campaign(void);
		bool Add_Score(int index, int time, MPlayerScoreType first, MPlayerScoreType second);
		bool Set_Campaign_Info(int index, DynamicVectorClass<int> picks, char const * map, char const * name);
		bool Get_Map(void ** out, int index);
		bool Get_Player1(int * house, int * color);
		bool Get_Player2(int * house, int * color);
		bool Load_Campaign(int index);
		bool Has_Saved_Campaign(void);
		bool Saved_Map_Is_Undefined(char * out);
		bool Send_Campaign_Options(void);

		char Name[0x14];
		int House1;
		int Color1;
		char Map[0x14];
		int House2;
		int Color2;
		int CurrentMap;
		void ** Items;
		int ItemCount;
		int CampaignType;
		int Kills1;
		int Kills2;
		int Built1;
		int Built2;
		int Lost1;
		int Lost2;
		int Score1;
		int Score2;
		int Time;
		bool IsActive;
};

typedef DynamicVectorClass<char *> CoopCampNameList;

struct CoopCampEntry
{
	int Index;
	wchar_t * Title;
	char MapCount;
	char Pad9[3];
	char * Names;
	DynamicVectorClass<CoopCampNameList *> ListA;
	DynamicVectorClass<CoopCampNameList *> ListB;
	char * Extra;
	Wstring Text44;
	Wstring Text48;
};

class CoopCampSource_0049E4F0
{
	public:
		CCINIClass Ini;
		CoopCampSource_0049E4F0(void);
		~CoopCampSource_0049E4F0(void);
		bool Get_Campaign(int index, CoopCampEntry ** out);
		bool Find_Campaign_By_Map(char const * name, CoopCampEntry ** out);
		bool Get_Count(int * count);
		bool Copy_Description_Names(DynamicVectorClass<wchar_t *> * list);
		void Load_Campaign_List(void);

		CoopCampEntry * Entries;
		int EntryCount;
		bool Loaded;
};

extern CoopCampSource_0049E4F0 CoopCampaignList;
