// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"

#include "_mission.h"

// Unit order names; system-initiated orders are listed for completeness.
char const * Missions[MISSION_COUNT] = {
	"Sleep", "Attack", "Move", "QMove", "Retreat", "Guard",
	"Sticky", "Enter", "Capture", "Eaten", "Harvest", "Area Guard",
	"Return", "Stop", "Ambush", "Hunt", "Unload", "Sabotage",
	"Construction", "Selling", "Repair", "Rescue", "Missile", "Harmless",
	"Open", "Patrol", "Paradrop Approach", "Paradrop Overfly", "Wait", "Attack Move",
	"Spyplane Approach", "Spyplane Overfly",
};
