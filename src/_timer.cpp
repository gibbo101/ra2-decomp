// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"

#include "_timer.h"

// SYNTHETIC: GAMEMD 0x0040EB50 SYMBOL
// _$E4
// SYNTHETIC: GAMEMD 0x0040EB80 SYMBOL
// _$E2
CDTimerClass<SystemTimerClass> FrameTimer;

// SYNTHETIC: GAMEMD 0x0040EB90 SYMBOL
// _$E9
// SYNTHETIC: GAMEMD 0x0040EBC0 SYMBOL
// _$E7
CDTimerClass<MillisecondSystemTimerClass> NetFrameTimer;

// SYNTHETIC: GAMEMD 0x0040EBD0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x0040EC00 SYMBOL
// _$E12
TTimerClass<SystemTimerClass> TickCount = 0;
