// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#include "win.h"
#include "ownrdraw.h"

namespace OwnerDraw {

inline void Append_Wide_Combo_Item(HWND control, wchar_t const * text)
{
	SendMessage(control, OD_COMBOINSERTSTRINGW, -1, (LPARAM)text);
}

}
