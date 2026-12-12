// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#pragma once

#include "coord.h"

inline LEPTON Coord_XLepton(Coord const & coord)
{
	return(coord.X & (CELL_LEPTON_W - 1));
}

inline LEPTON Coord_YLepton(Coord const & coord)
{
	return(coord.Y & (CELL_LEPTON_H - 1));
}
