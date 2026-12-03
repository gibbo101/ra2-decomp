// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#include "facing.hh"

inline bool Facing_Is_Diagonal(FacingType dir)
{
	return (dir % 2) != 0;
}
