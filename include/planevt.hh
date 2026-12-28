// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

// Where the order in a mission event came from.
#define PLANNING_EVENT_NONE		0	// Given directly.
#define PLANNING_EVENT_ADD		1	// To be added to the unit's planned path.
#define PLANNING_EVENT_REPLAY	2	// Carried out as a step of that path.
