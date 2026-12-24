// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

/**********************************************************************
**	This enumerates the various known fear states for infantry units.
**	At these stages, certain events or recovery actions are performed.
*/
enum FearType {
	FEAR_NONE=0,        // No fear at all (default state).
	FEAR_ANXIOUS=10,    // Something makes them scared.
	FEAR_SCARED=100,    // Scared enough to take cover.
	FEAR_PANIC=200,     // Run away! Run away!
	FEAR_MAXIMUM=300    // Scared to death.
};
