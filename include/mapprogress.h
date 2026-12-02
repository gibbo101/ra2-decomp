// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#include "progress.h"
#include "stringtable.h"

void __fastcall Darken_Surface(Surface * surface, bool flag);

enum MapProgressMode {
	MAP_PROGRESS_GENERATE,
	MAP_PROGRESS_TRANSFER
};

inline void Display_Map_Progress(MapProgressMode mode, HWND dialog, char const * source = NULL, int line = 0)
{
	Progress.Initialize(100, 1, dialog);
	Progress.Set_Graphic_Data(mode == MAP_PROGRESS_TRANSFER ? "PROGBARM.SHP" : "PROGBAR2.SHP", NULL, 0);
	if (mode == MAP_PROGRESS_TRANSFER) {
		Progress.Set_Layout(Point2D(-1, -1), StringTable::LoadString("GUI:MapTransfer", NULL, source, line), false, true);
		Darken_Surface(NULL, true);
	} else {
		Progress.Set_Layout(Point2D(-1, -1), NULL, false, true);
	}
	Progress.Display_Progress();
}
