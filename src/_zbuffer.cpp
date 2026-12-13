// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"

#include "_zbuffer.h"

ZGradStruct ZGradients[ZGRAD_COUNT] = {
	{+1, +1, +1, +1, -1, true},	 /// ZGRAD_GROUND
	{+2, +3, +2, +3, -1, true},	 /// ZGRAD_45DEG
	{+1, +3, +1, +3, +1, false}, /// ZGRAD_90DEG
	{+1, +1, -1, -1, -1, true}	 /// ZGRAD_135DEG
};

ZBuffer * DepthBuffer;
