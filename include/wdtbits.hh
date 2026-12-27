// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

// Bits of a territory's UserModBooleans: the game options its players may change.
#define WDT_BITMASK_BASES			(1 << 4)
#define WDT_BITMASK_MCV_REDEPLOY	(1 << 5)
#define WDT_BITMASK_CRATES			(1 << 8)
#define WDT_BITMASK_SHORT_GAME		(1 << 10)
#define WDT_BITMASK_UNIT_COUNT		(1 << 15)
#define WDT_BITMASK_TECHLEVEL		(1 << 16)
#define WDT_BITMASK_CREDITS			(1 << 17)
#define WDT_BITMASK_MAP_WIDTH		(1 << 26)
#define WDT_BITMASK_MAP_HEIGHT		(1 << 27)
