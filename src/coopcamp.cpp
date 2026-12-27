// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include <math.h>
#include "ccini.h"
#include "ccfile.h"
#include "geometry.h"
#include "house.h"
#include "session.h"
#include "coopcamp.h"
#include "houstype.h"
#include "mplayerscore.h"
#include <cstring>
#include <cctype>

char QPEncodedOutputBuffer[1024];
char QPDecodedOutputBuffer[1024];
char * __fastcall Wide_To_Narrow(wchar_t const * text);
#include "dbgprint.h"
#include "wolopt.h"
void __fastcall SendPublicGameopts(char const * text);
char CampaignIniBuffer[128];

char __fastcall Hex_Digit(int nibble);
void __fastcall Fill_Coop_Score(MPlayerScoreType * stats, bool second);

static inline int HexValue(char c)
{
	if (c <= '9' && c >= '0') {
		return c - '0';
	}
	if (c <= 'f' && c >= 'a') {
		return c - 'a' + 10;
	}
	if (c <= 'F' && c >= 'A') {
		return c - 'A' + 10;
	}
	return 0;
}
// SYNTHETIC: GAMEMD 0x0049B180 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x0049B1B0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x0049B1D0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x0049B1F0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x0049B210 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x0049B230 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x0049B250 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x0049B290 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x0049B2C0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x0049B2F0 SYMBOL
// _$E41
// SYNTHETIC: GAMEMD 0x0049B320 SYMBOL
// _$E44
// SYNTHETIC: GAMEMD 0x0049B330 SYMBOL
// _$E47
// SYNTHETIC: GAMEMD 0x0049B350 SYMBOL
// _$E50
// SYNTHETIC: GAMEMD 0x0049B370 SYMBOL
// _$E53

// SYNTHETIC: GAMEMD 0x0049B390 SYMBOL
// _$E71
// SYNTHETIC: GAMEMD 0x0049B420 SYMBOL
// _$E69
CoopCampListClass CoopCampaignList;

#include "stringtable.h"
#include "scenario.h"
#include "ccrand.h"
#include "coopmaps.hh"

// FUNCTION: GAMEMD 0x0049B430
char __fastcall Hex_Digit(int nibble)
{
	if (nibble < 0 || nibble > 0xf) {
		return 0;
	}
	if (nibble < 10) {
		return (char)('0' + nibble);
	}
	return (char)('7' + nibble);
}

// FUNCTION: GAMEMD 0x0049B450
int __fastcall Hex_Value(char c)
{
	return HexValue(c);
}

// FUNCTION: GAMEMD 0x0049B490
char * __fastcall Quoted_Printable_Encode(char const * text)
{
	char const * p = text;
	int i = 0;
	for (; *p && i < (int)sizeof(QPEncodedOutputBuffer) - 3; i++, p++) {
		if (!isalnum(*p)) {
			QPEncodedOutputBuffer[i++] = '=';
			int hi = *p >> 4;
			QPEncodedOutputBuffer[i++] = Hex_Digit(hi);
			QPEncodedOutputBuffer[i] = Hex_Digit(*p & 0xf);
		} else {
			QPEncodedOutputBuffer[i] = *p;
		}
	}
	QPEncodedOutputBuffer[i] = 0;
	return QPEncodedOutputBuffer;
}

// FUNCTION: GAMEMD 0x0049B540
char * __fastcall Quoted_Printable_Decode(char const * text)
{
	char * out = QPDecodedOutputBuffer;
	for (; *text; text++, out++) {
		if (*text == '=') {
			if (!text[1]) {
				break;
			}
			int v = HexValue(text[1]);
			text++;
			*out = (char)v;
			if (text[1]) {
				*out = (char)(*out << 4);
				*out |= HexValue(text[1]);
				text++;
			}
		} else {
			*out = *text;
		}
	}
	*out = 0;
	return QPDecodedOutputBuffer;
}

// FUNCTION: GAMEMD 0x0049B610
CoopCampaignClass * CoopCampaignClass::Init_Empty(void)
{
	Name[0] = 0;
	Map[0] = 0;
	House1 = LOBBY_RANDOM;
	House2 = LOBBY_RANDOM;
	Color1 = LOBBY_RANDOM;
	Color2 = LOBBY_RANDOM;
	Items = NULL;
	CampaignType = -1;
	IsActive = false;
	ItemCount = 0;
	CurrentMap = -1;
	Kills[0] = 0;
	Kills[1] = 0;
	Built[0] = 0;
	Built[1] = 0;
	Lost[0] = 0;
	Lost[1] = 0;
	Time = 0;
	Score[0] = 0;
	Score[1] = 0;
	return this;
}

// FUNCTION: GAMEMD 0x0049B660
CoopCampaignClass * CoopCampaignClass::Init_For_Players(wchar_t const * name, wchar_t const * map)
{
	Set_Players(name, map);
	House1 = LOBBY_RANDOM;
	House2 = LOBBY_RANDOM;
	Color1 = LOBBY_RANDOM;
	Color2 = LOBBY_RANDOM;
	Items = NULL;
	CampaignType = -1;
	CurrentMap = -1;
	IsActive = false;
	ItemCount = 0;
	Kills[0] = 0;
	Kills[1] = 0;
	Built[0] = 0;
	Built[1] = 0;
	Lost[0] = 0;
	Lost[1] = 0;
	Time = 0;
	Score[0] = 0;
	Score[1] = 0;
	return this;
}

// FUNCTION: GAMEMD 0x0049B720
void CoopCampaignClass::Free_Maps(void)
{
	if (Items) {
		for (int i = 0; i < ItemCount; i++) {
			if (Items[i]) {
				operator delete(Items[i]);
			}
		}
		operator delete(Items);
	}
}

// FUNCTION: GAMEMD 0x0049B760
void CoopCampaignClass::Set_Players(wchar_t const * name, wchar_t const * map)
{
	if (name) {
		strcpy(Name, Wide_To_Narrow(name));
	} else {
		Name[0] = 0;
	}
	if (map) {
		strcpy(Map, Wide_To_Narrow(map));
	} else {
		Map[0] = 0;
	}
}

// FUNCTION: GAMEMD 0x0049B7E0
void __fastcall Fill_Coop_Score(MPlayerScoreType * stats, bool second)
{
	int count = Houses.Count();
	for (int i = 0; i < count; i++) {
		HouseClass * house = Houses[i];
		if (house && house->Class->IsMultiplayPassive != true && house->IsHuman) {
			if (!second) {
				stats->Wins = 0;
				wcscpy(stats->Name, house->UIName);
				stats->Lost[0] = 0;
				stats->Kills[0] = 0;
				stats->Built[0] = 0;
				stats->Score[0] = 0;
				stats->Scheme = house->Scheme;
				if (!house->IsDefeated) {
					stats->Wins++;
				}
				int kills = 0;
				for (int k = 0; k < ARRAY_SIZE(house->UnitsKilled); k++) {
					kills += house->UnitsKilled[k];
				}
				for (int m = 0; m < count; m++) {
					kills += house->BuildingsKilled[m];
				}
				stats->Kills[0] = kills;
				stats->Lost[0] = house->UnitsLost + house->BuildingsLost;
				int built = house->ABQuantity.Total();
				built += house->AUQuantity.Total();
				built += house->AIQuantity.Total();
				built += house->AAQuantity.Total();
				stats->Built[0] = house->UnitsLost + house->BuildingsLost + built;
				if (house->PointTotal > 0) {
					stats->Score[0] += house->PointTotal;
				}
				char const * result = "Winner";
				if (stats->Wins <= 0) {
					result = "Loser";
				}
				char * name = Wide_To_Narrow(stats->Name);
				DebugString("@@@@ %s: %s\n Scheme: %d\n Lost = %d\n Kills = %d\n Built = %d\n Score = %d\n",
					name, result, stats->Scheme, stats->Lost[0], stats->Kills[0], stats->Built[0], stats->Score[0]);
				return;
			}
			second = false;
		}
	}
}

inline void Format_Time(char * buffer, int time)
{
	if (buffer != NULL) {
		if (time / 3600 > 99) time = 100 * 3600 - 1;
		int hours = time / 3600;
		time -= hours * 3600;
		int minutes = time / 60;
		time -= minutes * 60;
		sprintf(buffer, "%02d:%02d:%02d", hours, minutes, time);
	}
}

// FUNCTION: GAMEMD 0x0049B930
bool CoopCampaignClass::Next_Map(void)
{
	if (!IsActive) return false;
	MPlayerScoreType first;
	MPlayerScoreType second;
	char gameTime[256];
	char totalTime[256];
	DebugString("@@@@ NextMap\n");
	Fill_Coop_Score(&first, false);
	Fill_Coop_Score(&second, true);
	if (!strcmp(Name, Wide_To_Narrow(first.Name))) {
		DebugString("@@@@ %s is local\n", Wide_To_Narrow(first.Name));
		Kills[0] += first.Kills[0];
		Kills[1] += second.Kills[0];
		Built[0] += first.Built[0];
		Built[1] += second.Built[0];
		Lost[0] += first.Lost[0];
		Lost[1] += second.Lost[0];
		Score[0] += first.Score[0];
		Score[1] += second.Score[0];
	} else {
		DebugString("@@@@ Assuming %s is local\n", Wide_To_Narrow(second.Name));
		Kills[1] += first.Kills[0];
		Kills[0] += second.Kills[0];
		Built[1] += first.Built[0];
		Built[0] += second.Built[0];
		Lost[1] += first.Lost[0];
		Lost[0] += second.Lost[0];
		Score[1] += first.Score[0];
		Score[0] += second.Score[0];
	}
	Format_Time(gameTime, Scen->ElapsedTimer / TIMER_SECOND);
	Time += Scen->ElapsedTimer;
	Format_Time(totalTime, Time);
	DebugString("@@@@ Game Time: %s, Total Time: %s\n", gameTime, totalTime);
	CurrentMap++;
	return true;
}

// FUNCTION: GAMEMD 0x0049BC80
bool CoopCampaignClass::Get_Campaign_Type(int * out)
{
	if (!IsActive) {
		return false;
	}
	*out = CampaignType;
	return true;
}

// FUNCTION: GAMEMD 0x0049BCA0
bool CoopCampaignClass::Get_Map_Count(int * out)
{
	if (!IsActive) {
		return false;
	}
	*out = ItemCount;
	return true;
}

// FUNCTION: GAMEMD 0x0049BCC0
bool CoopCampaignClass::Get_Current_Map(int * out)
{
	if (!IsActive) {
		return false;
	}
	*out = CurrentMap;
	return true;
}

// FUNCTION: GAMEMD 0x0049BCE0
bool CoopCampaignClass::Get_Scores(DynamicVectorClass<MPlayerScoreType *> * list, int * out)
{
	if (!IsActive) {
		return false;
	}
	while (list->Count()) {
		operator delete((*list)[0]);
		list->Delete_Index(0);
	}
	MPlayerScoreType * a = (MPlayerScoreType *)operator new(sizeof(MPlayerScoreType));
	Fill_Coop_Score(a, false);
	MPlayerScoreType * b = (MPlayerScoreType *)operator new(sizeof(MPlayerScoreType));
	Fill_Coop_Score(b, true);
	if (strcmp(Name, Wide_To_Narrow(a->Name)) != 0) {
		MPlayerScoreType * t = a;
		a = b;
		b = t;
	}
	for (int i = 0; i < ARRAY_SIZE(Kills); i++) {
		MPlayerScoreType * s = (i == 0) ? a : b;
		s->Kills[0] = Kills[i];
		s->Built[0] = Built[i];
		s->Lost[0] = Lost[i];
		s->Wins = CurrentMap;
		s->Score[0] = Score[i];
		list->Add(s);
	}
	*out = Time;
	return true;
}

// FUNCTION: GAMEMD 0x0049BE40
bool CoopCampaignClass::Clear_Saved_Campaign(void)
{
	if (!Name[0] || !Map[0]) {
		return true;
	}
	char section[100];
	CCFileClass file("coopsave.ini");
	CCINIClass ini;
	ini.Load(file, false, false);
	file.Close();
	strcpy(section, Quoted_Printable_Encode(Name));
	strcat(section, Quoted_Printable_Encode(Map));

	CCFileClass out;
	out.Open("coopsave.ini", FileClass::WRITE);
	ini.Clear(section, NULL);
	ini.Save(out, false);
	out.Close();
	return true;
}

// FUNCTION: GAMEMD 0x0049C0D0
bool CoopCampaignClass::Load_Saved_Campaign(void)
{
	if (!Name[0] || !Map[0]) {
		return false;
	}
	char section[100];
	char key[32];
	int campaign;
	strcpy(section, Quoted_Printable_Encode(Name));
	strcat(section, Quoted_Printable_Encode(Map));

	CCFileClass file("coopsave.ini");
	CCINIClass ini;
	if (!ini.Load(file, false, false)) {
		return false;
	}
	CurrentMap = ini.Get_Int(section, "CurrentMap", 0);
	ini.Get_Int(section, "Score", 0);
	CampaignType = ini.Get_Int(section, "CampaignType", -1);
	House1 = ini.Get_HousesType(section, "House1", (HousesType)LOBBY_RANDOM);
	Color1 = ini.Get_Int(section, "Color1", LOBBY_RANDOM);
	House2 = ini.Get_HousesType(section, "House2", (HousesType)LOBBY_RANDOM);
	Color2 = ini.Get_Int(section, "Color2", LOBBY_RANDOM);
	Kills[0] = ini.Get_Int(section, "Kills1", 0);
	Kills[1] = ini.Get_Int(section, "Kills2", 0);
	Built[0] = ini.Get_Int(section, "Built1", 0);
	Built[1] = ini.Get_Int(section, "Built2", 0);
	Lost[0] = ini.Get_Int(section, "Lost1", 0);
	Lost[1] = ini.Get_Int(section, "Lost2", 0);
	Score[0] = ini.Get_Int(section, "Score1", 0);
	Score[1] = ini.Get_Int(section, "Score2", 0);
	Time = ini.Get_Int(section, "Time", 0);
	campaign = CampaignType;
	if (!CoopCampaignList.Loaded) {
		CoopCampaignList.Load_Campaign_List();
	}
	if (campaign < 0 || campaign >= CoopCampaignList.EntryCount) {
		ItemCount = 0;
		return false;
	}
	{
	CoopCampEntry * entry = &CoopCampaignList.Entries[campaign];
	ItemCount = entry->MapCount;
	Items = (void **)operator new(entry->MapCount << 2);
	for (int n = 0; n < ItemCount; n++) {
		sprintf(key, "Map%d", n + 1);
		Items[n] = operator new(_MAX_PATH);
		ini.Get_String(section, key, "undefined", (char *)Items[n], _MAX_PATH);
	}
	IsActive = true;
	return true;
	}
}

// FUNCTION: GAMEMD 0x0049C5A0
bool CoopCampaignClass::Save_Campaign(void)
{
	if (!IsActive || !Name[0] || !Map[0]) return false;
	CoopCampEntry * entry;
	if (!CoopCampaignList.Get_Campaign(CampaignType, &entry)) return false;
	if (ItemCount == CurrentMap) return true;
	{
		char section[100];
		char key[32];
		CCFileClass file("coopsave.ini");
		CCINIClass ini;
		ini.Load(file, false, false);
		file.Close();
		strcpy(section, Quoted_Printable_Encode(Name));
		strcat(section, Quoted_Printable_Encode(Map));

		CCFileClass out;
		out.Open("coopsave.ini", FileClass::WRITE);
		ini.Clear(section, NULL);

		ini.Put_Int(section, "CurrentMap", CurrentMap);
		ini.Put_Int(section, "CampaignType", CampaignType);
		for (int map = 0; map < entry->MapCount; map++) {
			sprintf(key, "Map%d", map + 1);
			ini.Put_String(section, key, (char const *)Items[map]);
		}
		if (Session.Players.Count()) {
			ini.Put_HousesType(section, "House1", (HousesType)Session.Players[0]->Get_Country());
			ini.Put_Int(section, "Color1", Session.Players[0]->Get_Color());
		}
		for (int player = 1; player < Session.Players.Count(); player++) {
			if (Session.Options.AISlots.Countries[player] == -1) {
				ini.Put_HousesType(section, "House2", (HousesType)Session.Players[player]->Get_Country());
				ini.Put_Int(section, "Color2", Session.Players[player]->Get_Color());
				break;
			}
		}
		ini.Put_Int(section, "Time", Time);
		ini.Put_Int(section, "Kills1", Kills[0]);
		ini.Put_Int(section, "Kills2", Kills[1]);
		ini.Put_Int(section, "Built1", Built[0]);
		ini.Put_Int(section, "Built2", Built[1]);
		ini.Put_Int(section, "Lost1", Lost[0]);
		ini.Put_Int(section, "Lost2", Lost[1]);
		ini.Put_Int(section, "Score1", Score[0]);
		ini.Put_Int(section, "Score2", Score[1]);
		ini.Save(out, false);
		out.Close();
	}
	IsActive = true;
	return true;
}

// FUNCTION: GAMEMD 0x0049CAF0
bool CoopCampaignClass::Load_Campaign(int index)
{
	if (!CoopCampaignList.Loaded) CoopCampaignList.Load_Campaign_List();
	if (index < 0 || index >= CoopCampaignList.EntryCount) return false;
	CoopCampEntry * entry = &CoopCampaignList.Entries[index];
	IsActive = true;
	CurrentMap = -1;
	Kills[0] = 0;
	Kills[1] = 0;
	Built[0] = 0;
	Built[1] = 0;
	Score[0] = 0;
	Score[1] = 0;
	Lost[0] = 0;
	Lost[1] = 0;
	Time = 0;

	if (CampaignType != index) {
		Free_Maps();
		Items = NULL;
		ItemCount = 0;
		Items = new void *[entry->MapCount];
		for (int i = 0; i < entry->MapCount; i++) {
			int choice = Random_Pick(0, COOP_MAPS_PER_STAGE - 1);
			Items[i] = new char[_MAX_PATH];
			strncpy((char *)Items[i], entry->Maps + (i * COOP_MAPS_PER_STAGE + choice) * _MAX_PATH, _MAX_PATH - 1);
		}
		ItemCount = entry->MapCount;
		CurrentMap = 0;
	}
	CampaignType = index;
	return true;
}

// FUNCTION: GAMEMD 0x0049CC50
bool CoopCampaignClass::Add_Score(int index, int time, MPlayerScoreType first, MPlayerScoreType second)
{
	if (index >= 0 && index < ItemCount) {
		Kills[0] += first.Kills[0];
		Kills[1] += second.Kills[0];
		Built[0] += first.Built[0];
		Built[1] += second.Built[0];
		Lost[0] += first.Lost[0];
		Lost[1] += second.Lost[0];
		Score[0] += first.Score[0];
		Score[1] += second.Score[0];
		Time = time;
		CurrentMap = index;
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x0049CCF0
bool CoopCampaignClass::Set_Campaign_Info(int index, DynamicVectorClass<int> picks, char const * map, char const * name)
{
	if (!CoopCampaignList.Loaded) CoopCampaignList.Load_Campaign_List();
	if (index >= 0 && index < CoopCampaignList.EntryCount) {
		CoopCampEntry * entry = &CoopCampaignList.Entries[index];
		CurrentMap = -1;
		Kills[0] = 0;
		Kills[1] = 0;
		Built[0] = 0;
		Built[1] = 0;
		Lost[0] = 0;
		Lost[1] = 0;
		Score[0] = 0;
		Score[1] = 0;
		Time = 0;
		if (entry->MapCount != picks.Count()) return false;
		CampaignType = index;
		IsActive = true;
		Free_Maps();
		Items = NULL;
		ItemCount = 0;
		Items = new void *[picks.Count()];
		for (int i = 0; i < picks.Count(); i++) {
			Items[i] = new char[_MAX_PATH];
			strncpy((char *)Items[i], entry->Maps + (i * COOP_MAPS_PER_STAGE + picks[i]) * _MAX_PATH, _MAX_PATH - 1);
		}
		ItemCount = picks.Count();
		CurrentMap = 0;
		if (name) {
			char const * text = name;
			char * out = QPDecodedOutputBuffer;
			for (; *text; text++, out++) {
				if (*text == '=') {
					if (!text[1]) break;
					int v = HexValue(text[1]);
					text++;
					*out = (char)v;
					if (text[1]) {
						*out = (char)(*out << 4);
						*out |= HexValue(text[1]);
						text++;
					}
				} else *out = *text;
			}
			*out = 0;
			strcpy(Name, QPDecodedOutputBuffer);
		}
		else Name[0] = 0;
		if (map) {
			char const * text = map;
			char * out = QPDecodedOutputBuffer;
			for (; *text; text++, out++) {
				if (*text == '=') {
					if (!text[1]) break;
					int v = HexValue(text[1]);
					text++;
					*out = (char)v;
					if (text[1]) {
						*out = (char)(*out << 4);
						*out |= HexValue(text[1]);
						text++;
					}
				} else *out = *text;
			}
			*out = 0;
			strcpy(Map, QPDecodedOutputBuffer);
		}
		else Map[0] = 0;
		DebugString("@@@@ SetCampaignInfo saw campaign_type %d\n", CampaignType);
	}
	return IsActive;
}

// FUNCTION: GAMEMD 0x0049D070
bool CoopCampaignClass::Get_Map(void ** out, int index)
{
	bool result = false;
	*out = NULL;
	if (index == -1) {
		index = CurrentMap;
	}
	if (index < 0 || index >= ItemCount) {
		index = -1;
	}
	if (IsActive) {
		if (index != -1) {
			*out = Items[index];
		}
		if (*out) {
			result = true;
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x0049D0C0
bool CoopCampaignClass::Get_Player1(int * house, int * color)
{
	if (IsActive) {
		*house = House1;
		*color = Color1;
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x0049D0F0
bool CoopCampaignClass::Get_Player2(int * house, int * color)
{
	if (IsActive) {
		*house = House2;
		*color = Color2;
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x0049D120
bool CoopCampaignClass::Has_Saved_Campaign(void)
{
	if (!Name[0] || !Map[0]) {
		return false;
	}
	char section[100];
	CCFileClass file("coopsave.ini");
	CCINIClass ini;
	if (!ini.Load(file, false, false)) {
		file.Close();
		return false;
	}
	file.Close();
	strcpy(section, Quoted_Printable_Encode(Name));
	strcat(section, Quoted_Printable_Encode(Map));
	return ini.Section_Present(section);
}

// FUNCTION: GAMEMD 0x0049D390
bool CoopCampaignClass::Saved_Map_Is_Undefined(char * out)
{
	if (Name[0] && Map[0]) {
		char section[100];
		char key[32];
		CCFileClass file("coopsave.ini");
		CCINIClass ini;
		if (!ini.Load(file, false, false)) {
			file.Close();
			return false;
		}
		file.Close();
		strcpy(section, Quoted_Printable_Encode(Name));
		strcat(section, Quoted_Printable_Encode(Map));
		int current = ini.Get_Int(section, "CurrentMap", 0);
		sprintf(key, "Map%d", current + 1);
		ini.Get_String(section, key, "undefined", out, _MAX_PATH);
		if (strcmp(out, "undefined") == 0) {
			return true;
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x0049D680
bool CoopCampaignClass::Send_Campaign_Options(void)
{
	if (!IsActive) {
		return false;
	}
	CoopCampEntry * entry;
	if (!CoopCampaignList.Get_Campaign(CampaignType, &entry)) {
		return false;
	}
	char line[0x190];
	char pick[16];
	sprintf(line, "C0,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", CampaignType, CurrentMap, Time, Kills[0], Built[0], Lost[0], Score[0], Kills[1], Built[1], Lost[1], Score[1]);
	for (int k = 0; k < ItemCount; k++) {
		int found = 0;
		for (int j = 0; j < COOP_MAPS_PER_STAGE; j++) {
			if (!strcmpi(&entry->Maps[k * COOP_STAGE_NAMES_SIZE + j * _MAX_PATH], (char const *)Items[k])) {
				found = j;
				break;
			}
		}
		sprintf(pick, ",%d", found);
		strcat(line, pick);
	}
	strcat(line, ",-1,");
	strcat(line, Quoted_Printable_Encode(Name));
	strcat(line, ",");
	strcat(line, Quoted_Printable_Encode(Map));
	DebugString("@@@@ Sending campaign game option string: %s\n", line);
	SendPublicGameopts(line);
	DebugString("@@@@ Sent\n");
	return true;
}

// FUNCTION: GAMEMD 0x0049D9F0
int __fastcall Coop_House_From_Name(char const * name)
{
	if (strcmpi(name, "<random>") == 0) {
		return LOBBY_RANDOM;
	}
	if (name) {
		for (int i = 0; i < HouseTypes.Count(); i++) {
			HouseTypeClass * type = HouseTypes[i];
			if (strcmpi(type->Full_Name(), name) == 0 || strcmpi(type->Name(), name) == 0) {
				return i;
			}
		}
	}
	return -1;
}

// FUNCTION: GAMEMD 0x0049DA60
CoopCampListClass::CoopCampListClass(void)
{
	Loaded = false;
}

// Room for a mission title and its terminator.
#define COOP_TITLE_SIZE	129

// FUNCTION: GAMEMD 0x0049DB00
void CoopCampListClass::Load_Campaign_List(void)
{
	char key[48];
	char section[0x80];
	CCFileClass file("CoopCampMD.ini");
	if (!Ini.Load(file, false, false)) {
		EntryCount = 0;
		Entries = NULL;
		Loaded = false;
		return;
	}
	EntryCount = Ini.Entry_Count("Campaigns");
	if (EntryCount <= 0) {
		EntryCount = 0;
		Entries = NULL;
	} else {
		Entries = new CoopCampEntry[EntryCount];
		if (Entries) {
			for (int i = 0; i < EntryCount; i++) {
				char const * name = Ini.Get_Entry("Campaigns", i);
				if (!name) {
					continue;
				}
				Ini.Get_String("Campaigns", name, NULL, section, sizeof(section));
				int maps = Ini.Get_Int(section, "NumberOfCampaignMaps", 0);
				if (Ini.Get_String(section, "CampaignName", NULL, CampaignIniBuffer, sizeof(CampaignIniBuffer))) {
#line 1048 "D:\\ra2mdpost\\coopcamp.cpp"
					wchar_t const * title = StringTable::LoadString(CampaignIniBuffer, NULL, __FILE__, __LINE__);
					Entries[i].Title = new wchar_t[COOP_TITLE_SIZE];
					if (Entries[i].Title) {
						wcscpy(Entries[i].Title, title);
					}
				}
				Ini.Get_String(section, "CampaignLoadScreen", NULL, CampaignIniBuffer, sizeof(CampaignIniBuffer));
				Entries[i].LoadScreenName = CampaignIniBuffer;
				Ini.Get_String(section, "CampaignLoadScreenPallet", NULL, CampaignIniBuffer, sizeof(CampaignIniBuffer));
				Entries[i].LoadScreenPalette = CampaignIniBuffer;
				Ini.Get_String(section, "CampaignAI", "Easy", CampaignIniBuffer, sizeof(CampaignIniBuffer));
				Entries[i].AIName = new char[strlen(CampaignIniBuffer) + 1];
				strcpy(Entries[i].AIName, CampaignIniBuffer);
				Entries[i].Index = i;
				Entries[i].MapCount = (char)maps;
				Entries[i].Maps = new char[maps * COOP_STAGE_NAMES_SIZE];
				for (int j = 1; j < maps + 1; j++) {
					sprintf(key, "Map%d", j);
					if (Ini.Get_String(section, key, NULL, CampaignIniBuffer, sizeof(CampaignIniBuffer))) {
						char * tok = strtok(CampaignIniBuffer, ",");
						if (tok) {
							strcpy(&Entries[i].Maps[(j - 1) * COOP_STAGE_NAMES_SIZE], tok);
						}
						tok = strtok(NULL, ",");
						if (tok) {
							strcpy(&Entries[i].Maps[(j - 1) * COOP_STAGE_NAMES_SIZE + _MAX_PATH], tok);
						}
						tok = strtok(NULL, ",");
						if (tok) {
							strcpy(&Entries[i].Maps[(j - 1) * COOP_STAGE_NAMES_SIZE + 2 * _MAX_PATH], tok);
						}
					}
					CoopCampNameList * list = new CoopCampNameList;
					if (!list) {
						continue;
					}
					Entries[i].Players.Add(list);
					sprintf(key, "%s%d", "CampaignPlayer", j);
					if (Ini.Get_String(section, key, NULL, CampaignIniBuffer, sizeof(CampaignIniBuffer))) {
						char * tok = strtok(CampaignIniBuffer, ",");
						if (tok) {
							char * s = new char[strlen(tok) + 1];
							strcpy(s, tok);
							Entries[i].Players[j - 1]->Add(s);
						}
						while ((tok = strtok(NULL, ",")) != NULL) {
							char * s = new char[strlen(tok) + 1];
							strcpy(s, tok);
							Entries[i].Players[j - 1]->Add(s);
						}
					}
					list = new CoopCampNameList;
					if (!list) {
						continue;
					}
					Entries[i].Enemies.Add(list);
					sprintf(key, "%s%d", "CampaignEnemy", j);
					if (Ini.Get_String(section, key, NULL, CampaignIniBuffer, sizeof(CampaignIniBuffer))) {
						char * tok = strtok(CampaignIniBuffer, ",");
						if (tok) {
							char * s = new char[strlen(tok) + 1];
							strcpy(s, tok);
							Entries[i].Enemies[j - 1]->Add(s);
						}
						while ((tok = strtok(NULL, ",")) != NULL) {
							char * s = new char[strlen(tok) + 1];
							strcpy(s, tok);
							Entries[i].Enemies[j - 1]->Add(s);
						}
					}
				}
			}
		}
	}
	Loaded = true;
}

// FUNCTION: GAMEMD 0x0049E3B0
bool CoopCampListClass::Get_Campaign(int index, CoopCampEntry ** out)
{
	if (!Loaded) {
		Load_Campaign_List();
	}
	if (index >= 0 && index < EntryCount) {
		*out = &Entries[index];
		return true;
	}
	*out = NULL;
	return false;
}

// FUNCTION: GAMEMD 0x0049E400
bool CoopCampListClass::Find_Campaign_By_Map(char const * name, CoopCampEntry ** out)
{
	if (!Loaded) {
		Load_Campaign_List();
	}
	for (int i = 0; i < EntryCount; i++) {
		for (int j = 0; j < COOP_MAPS_PER_STAGE; j++) {
			for (int k = 0; k < Entries[i].MapCount; k++) {
				if (strnicmp(name, &Entries[i].Maps[k * COOP_STAGE_NAMES_SIZE + j * _MAX_PATH], strlen(&Entries[i].Maps[k * COOP_STAGE_NAMES_SIZE + j * _MAX_PATH])) == 0) {
					*out = &Entries[i];
					return true;
				}
			}
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x0049E4F0
bool CoopCampListClass::Get_Count(int * count)
{
	if (!Loaded) {
		Load_Campaign_List();
	}
	*count = EntryCount;
	return Loaded;
}

// FUNCTION: GAMEMD 0x0049E510
CoopCampListClass::~CoopCampListClass(void)
{
	if (Entries) {
		for (int i = 0; i < EntryCount; i++) {
			if (Entries[i].Maps) {
				delete Entries[i].Title;
				delete Entries[i].AIName;
				delete Entries[i].Maps;
			}
			for (int a = 0; a < Entries[i].Enemies.Count(); a++) {
				for (int b = 0; b < Entries[i].Enemies[a]->Count(); b++) {
					delete (*Entries[i].Enemies[a])[b];
				}
				Entries[i].Enemies[a]->Clear();
				delete Entries[i].Enemies[a];
			}
			Entries[i].Enemies.Clear();
			for (int c = 0; c < Entries[i].Players.Count(); c++) {
				for (int d = 0; d < Entries[i].Players[c]->Count(); d++) {
					delete (*Entries[i].Players[c])[d];
				}
				Entries[i].Players[c]->Clear();
				delete Entries[i].Players[c];
			}
			Entries[i].Players.Clear();
		}
		delete[] Entries;
		Entries = NULL;
		Loaded = false;
	}
}

// FUNCTION: GAMEMD 0x0049E740
bool CoopCampListClass::Copy_Description_Names(DynamicVectorClass<wchar_t *> * list)
{
	if (!Loaded) {
		Load_Campaign_List();
	}
	if (Loaded) {
		list->Resize(EntryCount, NULL);
		for (int i = 0; i < EntryCount; i++) {
			(*list)[i] = new wchar_t[COOP_TITLE_SIZE];
			if ((*list)[i]) {
				wcscpy((*list)[i], Entries[i].Title);
			}
		}
		return true;
	}
	return false;
}

// SYNTHETIC: GAMEMD 0x0049E7C0
// ??_ECoopCampEntry@@QAEPAXI@Z

// TEMPLATE: GAMEMD 0x0049E8E0
// ??0?$List@PAUINISection@INIClass@@@@QAE@XZ

// TEMPLATE: GAMEMD 0x0049E950
// ?Clear@?$DynamicVectorClass@PAD@@UAEXXZ
// TEMPLATE: GAMEMD 0x0049E980
// ?ID@?$DynamicVectorClass@PAD@@UAEHPBQAD@Z
// TEMPLATE: GAMEMD 0x0049E9A0
// ?GetItem@?$VectorClass@PAD@@UBEPADH@Z
// TEMPLATE: GAMEMD 0x0049E9B0
// ?Clear@?$DynamicVectorClass@PAV?$DynamicVectorClass@PAD@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0049E9E0
// ?ID@?$DynamicVectorClass@PAV?$DynamicVectorClass@PAD@@@@UAEHPBQAV?$DynamicVectorClass@PAD@@@Z
// TEMPLATE: GAMEMD 0x0049EA00
// ?GetItem@?$VectorClass@PAV?$DynamicVectorClass@PAD@@@@UBEPAV?$DynamicVectorClass@PAD@@H@Z
// TEMPLATE: GAMEMD 0x0049EA10
// ??0?$IndexClass@HPAUINISection@INIClass@@@@QAE@XZ
// TEMPLATE: GAMEMD 0x0049EA30
// ??8?$VectorClass@PAD@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0049EA70
// ?Resize@?$DynamicVectorClass@PAD@@UAE_NHPBQAD@Z
// TEMPLATE: GAMEMD 0x0049EB20
// ?ID@?$DynamicVectorClass@PAD@@UAEHABQAD@Z
// TEMPLATE: GAMEMD 0x0049EB50
// ??8?$VectorClass@PAV?$DynamicVectorClass@PAD@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0049EB90
// ?Resize@?$VectorClass@PAV?$DynamicVectorClass@PAD@@@@UAE_NHPBQAV?$DynamicVectorClass@PAD@@@Z
// TEMPLATE: GAMEMD 0x0049EC40
// ?Clear@?$VectorClass@PAV?$DynamicVectorClass@PAD@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0049EC70
// ?ID@?$VectorClass@PAV?$DynamicVectorClass@PAD@@@@UAEHABQAV?$DynamicVectorClass@PAD@@@Z
// TEMPLATE: GAMEMD 0x0049ECB0
// ?ID@?$VectorClass@PAV?$DynamicVectorClass@PAD@@@@UAEHPBQAV?$DynamicVectorClass@PAD@@@Z
// TEMPLATE: GAMEMD 0x0049ECD0
// ??0?$DynamicVectorClass@PAV?$DynamicVectorClass@PAD@@@@QAE@IPBQAV?$DynamicVectorClass@PAD@@@Z
// TEMPLATE: GAMEMD 0x0049ED30
// ?Resize@?$DynamicVectorClass@PAV?$DynamicVectorClass@PAD@@@@UAE_NHPBQAV?$DynamicVectorClass@PAD@@@Z
// TEMPLATE: GAMEMD 0x0049EDE0
// ?ID@?$DynamicVectorClass@PAV?$DynamicVectorClass@PAD@@@@UAEHABQAV?$DynamicVectorClass@PAD@@@Z
// SYNTHETIC: GAMEMD 0x0049EE10
// ??_G?$DynamicVectorClass@PAD@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x0049EE60
// ?Resize@?$VectorClass@PAD@@UAE_NHPBQAD@Z
// TEMPLATE: GAMEMD 0x0049EF10
// ?Clear@?$VectorClass@PAD@@UAEXXZ
// TEMPLATE: GAMEMD 0x0049EF40
// ?ID@?$VectorClass@PAD@@UAEHABQAD@Z
// TEMPLATE: GAMEMD 0x0049EF80
// ?ID@?$VectorClass@PAD@@UAEHPBQAD@Z
// SYNTHETIC: GAMEMD 0x0049EFA0
// ??_G?$VectorClass@PAD@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x0049EFF0
// ??_G?$VectorClass@PAV?$DynamicVectorClass@PAD@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x0049F040
// ??_G?$DynamicVectorClass@PAV?$DynamicVectorClass@PAD@@@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x0049F090
// ??0?$VectorClass@PAV?$DynamicVectorClass@PAD@@@@QAE@HPBQAV?$DynamicVectorClass@PAD@@@Z
