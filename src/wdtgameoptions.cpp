// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"

#include <math.h>

#include "wdtgameoptions.h"
#include "rect.h"
#include "geometry.h"
#undef LoadString
#include "stringtable.h"

using namespace WorldDominationTour;


WideWstring __fastcall Wide_Concat(const WideWstring & a, const WideWstring & b);
Wstring __fastcall operator+(Wstring const & a, Wstring const & b);
// SYNTHETIC: GAMEMD 0x007670F0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00767110 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00767140 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x00767160 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x00767180 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x007671A0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x007671C0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x007671E0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00767220 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00767250 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x00767280 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x007672B0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x007672C0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x007672E0 SYMBOL
// _$E41

// FUNCTION: GAMEMD 0x00767300
// WorldDominationTour::GameOption::~GameOption
GameOption::~GameOption(void)
{
}

// TEMPLATE: GAMEMD 0x00767310
// ?Is_User_Modifiable@GameOption@WorldDominationTour@@QAE_NABV?$rc_ptr@VWDTTerritory@@@@@Z
bool GameOption::Is_User_Modifiable(const rc_ptr<WDTTerritory> & territory)
{
	return(false);
}

// TEMPLATE: GAMEMD 0x00767320
// ?Get_String@RangedGameOption@WorldDominationTour@@UAE?AVWideWstring@@ABV?$rc_ptr@VWDTTerritory@@@@ABV3@@Z
WideWstring RangedGameOption::Get_String(const rc_ptr<WDTTerritory> & territory, const WideWstring & prefix)
{
	int range = Get_In_Range_Of(territory);
	Wstring key = operator+(StringID, Wstring_FromInt(range));
	if (prefix.length() != 0) {
		WideWstring comma(L", ");
		return(Wide_Concat(prefix, comma) + StringTable::LoadString(key.get(), NULL, "D:\\ra2mdpost\\WDTGameOptions.cpp", 22));
	}
	return(WideWstring(StringTable::LoadString(key.get(), NULL, "D:\\ra2mdpost\\WDTGameOptions.cpp", 25)));
}

// FUNCTION: GAMEMD 0x00767400
// WorldDominationTour::RangedGameOption::In_Range_Of
int RangedGameOption::In_Range_Of(unsigned int value)
{
	if (value <= Range0) {
		return(WDT_GAME_OPT_RANGE_VERY_LOW);
	}
	if (value <= Range1) {
		return(WDT_GAME_OPT_RANGE_LOW);
	}
	if (value >= Range3) {
		return(WDT_GAME_OPT_RANGE_VERY_HIGH);
	}
	if (value >= Range2) {
		return(WDT_GAME_OPT_RANGE_HIGH);
	}
	return(WDT_GAME_OPT_RANGE_MIDDLE);
}

// TEMPLATE: GAMEMD 0x00767440
// ?Get_Display_Priority@RangedGameOption@WorldDominationTour@@UAEHABV?$rc_ptr@VWDTTerritory@@@@@Z
int RangedGameOption::Get_Display_Priority(const rc_ptr<WDTTerritory> & territory)
{
	if (Get_In_Range_Of(territory) == WDT_GAME_OPT_RANGE_MIDDLE) {
		return(WDT_GAME_OPT_USER_MOD);
	}
	return(WDT_GAME_OPT_PRIORITY);
}

// FUNCTION: GAMEMD 0x00767460
rc_ptr<FlagGameOption> __fastcall WDT_New_Flag_Option(unsigned int bitmask, Wstring off_string, int off_value, Wstring on_string, int on_value)
{
	return(rc_ptr<FlagGameOption>(new FlagGameOption(bitmask, off_string, off_value, on_string, on_value)));
}

// TEMPLATE: GAMEMD 0x007674E0
// ?Get_Display_Priority@FlagGameOption@WorldDominationTour@@UAEHABV?$rc_ptr@VWDTTerritory@@@@@Z
int FlagGameOption::Get_Display_Priority(const rc_ptr<WDTTerritory> & territory)
{
	if (territory.Get()->Booleans & Bitmask) {
		return(OnValue);
	}
	return(OffValue);
}

// TEMPLATE: GAMEMD 0x00767500
// ?Get_String@FlagGameOption@WorldDominationTour@@UAE?AVWideWstring@@ABV?$rc_ptr@VWDTTerritory@@@@ABV3@@Z
WideWstring FlagGameOption::Get_String(const rc_ptr<WDTTerritory> & territory, const WideWstring & prefix)
{
	Wstring key = (territory.Get()->Booleans & Bitmask) ? OnString : OffString;
	if (key.length() == 0) {
		return(prefix);
	}
	if (prefix.length() > 0) {
		WideWstring comma(L", ");
		return(Wide_Concat(prefix, comma) + StringTable::LoadString(key.get(), NULL, "D:\\ra2mdpost\\WDTGameOptions.cpp", 78));
	}
	return(WideWstring(StringTable::LoadString(key.get(), NULL, "D:\\ra2mdpost\\WDTGameOptions.cpp", 81)));
}

// TEMPLATE: GAMEMD 0x00767600
// ?Get_Display_Priority@NumberOfPlayersGameOption@WorldDominationTour@@UAEHABV?$rc_ptr@VWDTTerritory@@@@@Z
int NumberOfPlayersGameOption::Get_Display_Priority(const rc_ptr<WDTTerritory> & territory)
{
	return(WDT_GAME_OPT_PRIORITY);
}

// TEMPLATE: GAMEMD 0x00767610
// ?Get_String@NumberOfPlayersGameOption@WorldDominationTour@@UAE?AVWideWstring@@ABV?$rc_ptr@VWDTTerritory@@@@ABV3@@Z
WideWstring NumberOfPlayersGameOption::Get_String(const rc_ptr<WDTTerritory> & territory, const WideWstring & prefix)
{
	Wstring key = (territory.Get()->NumPlayers == 4) ? "WDT:FourPlayerOnly" : "WDT:TwoPlayerOnly";
	if (prefix.length() > 0) {
		WideWstring comma(L", ");
		return(Wide_Concat(prefix, comma) + StringTable::LoadString(key.get(), NULL, "D:\\ra2mdpost\\WDTGameOptions.cpp", 104));
	}
	return(WideWstring(StringTable::LoadString(key.get(), NULL, "D:\\ra2mdpost\\WDTGameOptions.cpp", 107)));
}

// FUNCTION: GAMEMD 0x007676F0
rc_ptr<MapSizeGameOption> __fastcall WDT_New_Map_Size_Option(unsigned int bitmask)
{
	return(rc_ptr<MapSizeGameOption>(new MapSizeGameOption(bitmask)));
}

extern char const * const WDTMapSizeNames[4] = {
	"WDT:SmallMap", "WDT:MediumMap", "WDT:LargeMap", "WDT:VeryLargeMap"
};

// TEMPLATE: GAMEMD 0x00767740
// ?Get_String@MapSizeGameOption@WorldDominationTour@@UAE?AVWideWstring@@ABV?$rc_ptr@VWDTTerritory@@@@ABV3@@Z
WideWstring MapSizeGameOption::Get_String(const rc_ptr<WDTTerritory> &territory, const WideWstring &prefix)
{
	if (prefix.length() > 0) {
		return Wide_Concat(prefix, L", ") +
		       StringTable::LoadString(WDTMapSizeNames[territory.Get()->Width], NULL, "D:\\ra2mdpost\\WDTGameOptions.cpp", 129);
	}
	return WideWstring(
	    StringTable::LoadString(WDTMapSizeNames[territory.Get()->Height], NULL, "D:\\ra2mdpost\\WDTGameOptions.cpp", 131));
}

// TEMPLATE: GAMEMD 0x00767800
// ?Get_Display_Priority@MapSizeGameOption@WorldDominationTour@@UAEHABV?$rc_ptr@VWDTTerritory@@@@@Z
int MapSizeGameOption::Get_Display_Priority(const rc_ptr<WDTTerritory> & territory)
{
	static int _table[4][4] = {
		{ WDT_GAME_OPT_PRIORITY, WDT_GAME_OPT_PRIORITY, WDT_GAME_OPT_PRIORITY, WDT_GAME_OPT_PRIORITY },
		{ WDT_GAME_OPT_PRIORITY, WDT_GAME_OPT_NORMAL, WDT_GAME_OPT_USER_MOD, WDT_GAME_OPT_PRIORITY },
		{ WDT_GAME_OPT_PRIORITY, WDT_GAME_OPT_USER_MOD, WDT_GAME_OPT_NORMAL, WDT_GAME_OPT_PRIORITY },
		{ WDT_GAME_OPT_PRIORITY, WDT_GAME_OPT_PRIORITY, WDT_GAME_OPT_PRIORITY, WDT_GAME_OPT_PRIORITY }
	};

	return(_table[territory->Width][territory->Height]);
}

// FUNCTION: GAMEMD 0x00767820
// WorldDominationTour::FlagGameOption::FlagGameOption

// SYNTHETIC: GAMEMD 0x00767880
// ??_GFlagGameOption@WorldDominationTour@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x007678C0
// ??_GMapSizeGameOption@WorldDominationTour@@UAEPAXI@Z
