// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "multiplayer.h"

class Megawealth : public MultiplayerGameMode
{
	public:
		Megawealth(NoInitClass const & x) : MultiplayerGameMode(x) {}
		Megawealth(WideWstring const & title, WideWstring const & tooltip, Wstring const & inifile, Wstring const & mapfilter, bool randommapsallowed, int modeindex);
		virtual ~Megawealth(void);
		virtual bool OnGameStart(void) override;
};
