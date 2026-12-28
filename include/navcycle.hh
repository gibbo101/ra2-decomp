// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

// Which units the select-next and select-previous keys step through.
enum NavCycleModeType {
	NAV_CYCLE_NONE,
	NAV_CYCLE_COMBATANTS,
	NAV_CYCLE_TYPE,
	NAV_CYCLE_HEALTH,
	NAV_CYCLE_VETERANCY,
	NAV_CYCLE_COST
};
