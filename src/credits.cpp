// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "credits.h"
#include "_bench.h"
#include "_map.h"
#include "_rules.h"
#include "_surface.h"
#include "bench.h"
#include "bound.h"
#include "dialog.h"
#include "dsurface.h"
#include "globals.h"
#include "house.h"
#include "geometry.h"
#include "rules.h"
#include "scenario.h"
#include "scheme.h"
#include "tab.h"
#include "voc.h"
#include "vox.h"
#include "bench.hh"
#include "color.hh"
#include <math.h>
#include <stdio.h>
#include "stringtable.h"


extern RGBClass DAT_00B0FA1C;

// SYNTHETIC: GAMEMD 0x004A2140 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x004A2160 SYMBOL
// _$E9
// SYNTHETIC: GAMEMD 0x004A2190 SYMBOL
// _$E12
// SYNTHETIC: GAMEMD 0x004A21B0 SYMBOL
// _$E15
// SYNTHETIC: GAMEMD 0x004A21D0 SYMBOL
// _$E18
// SYNTHETIC: GAMEMD 0x004A21F0 SYMBOL
// _$E21
// SYNTHETIC: GAMEMD 0x004A2210 SYMBOL
// _$E24
// SYNTHETIC: GAMEMD 0x004A2230 SYMBOL
// _$E27
// SYNTHETIC: GAMEMD 0x004A2270 SYMBOL
// _$E30
// SYNTHETIC: GAMEMD 0x004A22A0 SYMBOL
// _$E33
// SYNTHETIC: GAMEMD 0x004A22D0 SYMBOL
// _$E36
// SYNTHETIC: GAMEMD 0x004A2300 SYMBOL
// _$E39
// SYNTHETIC: GAMEMD 0x004A2310 SYMBOL
// _$E42
// SYNTHETIC: GAMEMD 0x004A2330 SYMBOL
// _$E45

// FUNCTION: GAMEMD 0x004A2350
CreditClass::CreditClass(void) :
	Credits(0),
	Current(0),
	IsToRedraw(false),
	IsUp(false),
	IsAudible(false),
	Countdown(0)
{
}

extern HouseClass * ObserverHouse;
namespace Drawing { extern RGBClass TooltipColor; }

// Formats a duration as hours, minutes and seconds, capped at 99 hours.
static inline wchar_t const * Format_Time(int seconds)
{
	static wchar_t time_string[64];
	if (seconds / 3600 > 99) {
		seconds = 359999;
	}
	int hours = seconds / 3600;
	seconds -= hours * 3600;
	int minutes = seconds / 60;
	seconds -= minutes * 60;
	swprintf(time_string, StringTable::LoadString("TXT_TIME_FORMAT_HOURS", NULL, "D:\\ra2mdpost\\Credits.CPP", 107), hours, minutes, seconds);
	return(time_string);
}

// FUNCTION: GAMEMD 0x004A2370
void CreditClass::Graphic_Logic(bool forced)
{
	if (forced || IsToRedraw) {
		int xx = SidebarSurface->Get_Width() / 2;

		if (PlayerPtr == ObserverHouse) {
			Map.Draw_Credits_Tab();

			int side = Scen->PlayerSideIndex;
			int flags;
			if (side == 0) {
				flags = 0x4108;
			} else if (side == 1) {
				flags = 0x4108;
			} else {
				flags = 0x4108;
			}
			int color = DSurface::Build_Hicolor_Pixel(DAT_00B0FA1C);
			Fancy_Text_Print_Wide(Format_Time(Current), SidebarSurface, &SidebarSurface->Get_Rect(), &Point2D(xx, 2), color, TBLACK, TextPrintType(flags));
		} else {
			if (IsAudible && Rules->CreditTicks.Count() >= 2) {
				if (IsUp) {
					VocClass::PlayGlobal(Rules->CreditTicks[0], .5f, 0x2000);
				} else {
					VocClass::PlayGlobal(Rules->CreditTicks[1], .5f, 0x2000);
				}
			}

			Map.Draw_Credits_Tab();

			int side = Scen->PlayerSideIndex;
			int flags;
			if (side == 0) {
				flags = 0x4108;
			} else if (side == 1) {
				flags = 0x4108;
			} else {
				flags = 0x4108;
			}
			int color = DSurface::Build_Hicolor_Pixel(DAT_00B0FA1C);
			Fancy_Text_Print_Wide(L"%ld", SidebarSurface, &SidebarSurface->Get_Rect(), &Point2D(xx, 2), color, TBLACK, TextPrintType(flags), Current);
		}

		IsToRedraw = false;
		IsAudible = false;
	}
}

// FUNCTION: GAMEMD 0x004A2600
void CreditClass::AI(bool forced)
{
	static int _last = 0;

	_last = Frame;

	if (PlayerPtr == ObserverHouse) {
		int c = Scen->ElapsedTimer() / 60;
		Credits = c;
		if (c == Current && !forced) return;
		Current = c;
		IsToRedraw = true;
		Map.Flag_To_Redraw();
		Map.IsToRedrawCredits = true;
		return;
	}
	Credits = PlayerPtr->Available_Money();
	Credits = MAX(Credits, 0L);

	if (Scen->MissionTimer.Is_Active() || Scen->MissionTimer) {
		IsToRedraw = true;
		Map.Flag_To_Redraw();
	}

	if (Current == Credits) return;

	if (forced) {
		IsAudible = false;
		Current = Credits;
	} else {
		if (Countdown) Countdown--;

		int adder = Credits - Current;

		if (adder > 0) {
			Countdown = 1;
		} else {
			Countdown = 3;
		}

		adder = abs(adder);
		adder >>= 3;
		adder = Bound(adder, 1, 71+72);
		if (Current > Credits) adder = -adder;
		Current += adder;
		if (Current-adder != Current) {
			IsAudible = true;
			IsUp = (adder > 0);
		}
	}
	IsToRedraw = true;
	Map.Flag_To_Redraw();
	Map.IsToRedrawCredits = true;
}
