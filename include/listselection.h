// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#include <windows.h>
#include <windowsx.h>

inline void Select_List_Row_If_Found(HWND window, int index)
{
	if (index != LB_ERR) {
		ListBox_SetCurSel(window, index);
	}
}
