// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#pragma once

#include "coord.h"
#include "facing.h"
#include "sun.h"

extern Cell const							AdjacentCell[FACING_COUNT];
extern Point2D const						AdjacentPoint[FACING_COUNT];

inline Coord Move_Coord(Coord const & start, DirType const & dir, int distance)
{
	double radians = dir.As_Radian();
	return(Coord((start.X + fastmath::cos(radians) * distance), (start.Y - fastmath::sin(radians) * distance), start.Z));
}

inline Cell Move_Cell(Cell const & start, DirType const & dir, short distance)
{
	double radians = dir.As_Radian();
	return(Cell((start.X + fastmath::cos(radians) * distance), (start.Y - fastmath::sin(radians) * distance)));
}

inline FacingType Dir_Facing(DirType facing)
{
	return(facing.As_Facing());
}

inline FacingType Dir_Facing(Dir256 facing)
{
	return(Dir_Facing(DirType(facing)));
}

inline Dir256 Facing_Dir(FacingType facing)
{
	return((Dir256)((int)facing << 5));
}
