// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

enum WaveType {
	WAVE_SONIC,
	WAVE_BIG_LASER,
	WAVE_LASER,

	// ra2enums.h has the value after these.
	WAVE_COUNT = 4,

	WAVE_NONE = -1,
	WAVE_FIRST = 0,
};
