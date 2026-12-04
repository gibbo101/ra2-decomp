// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "stimer.h"
#include "win.h"

// FUNCTION: GAMEMD 0x006C8C40
// SystemTimerClass::operator()
int SystemTimerClass::operator () (void) const
{
	return(timeGetTime() / 16);
}

// FUNCTION: GAMEMD 0x006C8C50
// ??BSystemTimerClass@@QBEHXZ
SystemTimerClass::operator int (void) const
{
	return(timeGetTime() / 16);
}
