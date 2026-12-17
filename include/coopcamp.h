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
		CoopCampaignClass * FUN_0049B610(void);
		CoopCampaignClass * FUN_0049B660(wchar_t const * name, wchar_t const * map);
		void FUN_0049B720(void);
		void Set_Players(wchar_t const * name, wchar_t const * map);
		bool Next_Map(void);
		bool Get_Campaign_Type(int * out);
		bool Get_Map_Count(int * out);
		bool Get_Current_Map(int * out);
		bool Get_Scores(DynamicVectorClass<MPlayerScoreType *> * list, int * out);
		bool Clear_Saved_Campaign(void);
		bool FUN_0049C0D0(void);
		bool FUN_0049C5A0(void);
		bool Add_Score(int index, int time, MPlayerScoreType first, MPlayerScoreType second);
		bool Set_Campaign_Info(int index, DynamicVectorClass<int> picks, char const * map, char const * name);
		bool Get_Map(void ** out, int index);
		bool Get_Player1(int * house, int * color);
		bool Get_Player2(int * house, int * color);
		bool FUN_0049CAF0(int index);
		bool FUN_0049D120(void);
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
		bool Field6C;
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
		bool FUN_0049E3B0(int index, CoopCampEntry ** out);
		bool FUN_0049E400(char const * name, CoopCampEntry ** out);
		bool FUN_0049E4F0(int * count);
		bool Copy_Description_Names(DynamicVectorClass<wchar_t *> * list);
		void FUN_0049DB00(void);

		CoopCampEntry * Entries;
		int EntryCount;
		bool Loaded;
};

extern CoopCampSource_0049E4F0 CoopCampaigns;
