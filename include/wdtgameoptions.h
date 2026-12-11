// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "wdtnet.h"
#include "stringtable.h"
#include <stdio.h>

WideWstring __fastcall FUN_007B8170(const WideWstring & a, const WideWstring & b);

namespace WorldDominationTour
{
	enum GameOptionEnum {
		WDT_GAME_OPT_PRIORITY,
		WDT_GAME_OPT_NORMAL,
		WDT_GAME_OPT_USER_MOD,
	};

	enum GameOptionRangeEnum {
		WDT_GAME_OPT_RANGE_VERY_LOW,
		WDT_GAME_OPT_RANGE_LOW,
		WDT_GAME_OPT_RANGE_HIGH,
		WDT_GAME_OPT_RANGE_VERY_HIGH,
		WDT_GAME_OPT_RANGE_MIDDLE,
	};

	class GameOption : public ReferenceCounted {
		public:
			GameOption(unsigned int bitmask) :
				Bitmask(bitmask)
			{
			}

			virtual ~GameOption(void);
			virtual int Get_Display_Priority(const rc_ptr<WDTTerritory> & territory) = 0;
			virtual WideWstring Get_String(const rc_ptr<WDTTerritory> & territory, const WideWstring & prefix) = 0;
			bool Is_User_Modifiable(const rc_ptr<WDTTerritory> & territory);

		public:

			unsigned int Bitmask;
	};

	class RangedGameOption : public GameOption {
		public:
			RangedGameOption(unsigned int bitmask, unsigned int offset, Wstring string, unsigned int range0, unsigned int range1, unsigned int range2, unsigned int range3) :
				GameOption(bitmask),
				Offset(offset),
				StringID(string),
				Range0(range0),
				Range1(range1),
				Range2(range2),
				Range3(range3)
			{
			}
			virtual int Get_Display_Priority(const rc_ptr<WDTTerritory> & territory);
			virtual WideWstring Get_String(const rc_ptr<WDTTerritory> & territory, const WideWstring & prefix);
			virtual int Get_In_Range_Of(const rc_ptr<WDTTerritory> & territory) = 0;
			int In_Range_Of(unsigned int number);

		public:

			unsigned int Offset;

			Wstring StringID;

			unsigned int Range0;
			unsigned int Range1;
			unsigned int Range2;
			unsigned int Range3;
	};

	template<typename T>
	class RangedGameOptionT : public RangedGameOption {
		public:
			RangedGameOptionT(unsigned int bitmask, unsigned int offset, Wstring string, unsigned int range0, unsigned int range1, unsigned int range2, unsigned int range3) :
				RangedGameOption(bitmask, offset, string, range0, range1, range2, range3)
			{
			}
			virtual int Get_In_Range_Of(const rc_ptr<WDTTerritory> & territory)
			{
				T *ptr = (T *)((unsigned char *)territory.Get() + Offset);
				return(RangedGameOption::In_Range_Of(*ptr));
			}

	};

	class FlagGameOption : public GameOption {
		public:
			FlagGameOption(unsigned int bitmask, Wstring off_string, unsigned int off_value, Wstring on_string, unsigned int on_value) :
				GameOption(bitmask),
				OffValue(off_value),
				OnValue(on_value),
				OnString(on_string),
				OffString(off_string)
			{
			}
			virtual int Get_Display_Priority(const rc_ptr<WDTTerritory> & territory);
			virtual WideWstring Get_String(const rc_ptr<WDTTerritory> & territory, const WideWstring & prefix);

		public:

			unsigned int OffValue;
			unsigned int OnValue;

			Wstring OnString;
			Wstring OffString;
	};

	template<class T>
	class ValueGameOption : public GameOption {
		public:
			ValueGameOption(unsigned int bitmask, int (WDTTerritory::*getter)(void), Wstring string, int priority) :
				GameOption(bitmask),
				Priority(priority),
				Getter(getter),
				StringID(string)
			{
			}
			virtual int Get_Display_Priority(const rc_ptr<WDTTerritory> & territory)
			{
				if (Is_User_Modifiable(territory)) {
					return(WDT_GAME_OPT_USER_MOD);
				}
				return(Priority);
			}
			virtual WideWstring Get_String(const rc_ptr<WDTTerritory> & territory, const WideWstring & prefix)
			{
				wchar_t buffer[64];

				Wstring value = Wstring_FromInt((territory.Get()->*Getter)());
				WideWstring format(StringTable::LoadString(StringID.text(), 0, "D:\\ra2mdpost\\wdtgameoptions.h", 161));
				swprintf(buffer, format.get(), value.c_str());
				if (prefix.length() != 0) {
					WideWstring comma(L", ");
					FUN_007B8170(prefix, comma) + buffer;
				}
				return(WideWstring(buffer));
			}

		public:
			int Priority;
			int (WDTTerritory::*Getter)(void);
			Wstring StringID;
	};

	template<class T>
	rc_ptr<ValueGameOption<T> > __fastcall Create(unsigned int bitmask, int (WDTTerritory::*getter)(void), Wstring string, int priority)
	{
		return(rc_ptr<ValueGameOption<T> >(new ValueGameOption<T>(bitmask, getter, string, priority)));
	}

	class NumberOfPlayersGameOption : public GameOption {
		public:
			NumberOfPlayersGameOption(unsigned int bitmask) :
				GameOption(bitmask)
			{
			}
			virtual int Get_Display_Priority(const rc_ptr<WDTTerritory> & territory);
			virtual WideWstring Get_String(const rc_ptr<WDTTerritory> & territory, const WideWstring & prefix);

	};

	class MapSizeGameOption : public GameOption {
		public:
			MapSizeGameOption(unsigned int bitmask) :
				GameOption(bitmask)
			{
			}
			virtual int Get_Display_Priority(const rc_ptr<WDTTerritory> & territory);
			virtual WideWstring Get_String(const rc_ptr<WDTTerritory> & territory, const WideWstring & prefix);
	};

	typedef DynamicVectorClass<rc_ptr<GameOption> > WDT_GAME_OPTION_LIST;
	extern WDT_GAME_OPTION_LIST WDTGameOptionList;
};
