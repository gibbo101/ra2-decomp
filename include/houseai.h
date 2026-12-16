// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "super.h"
#include "suprtype.h"
#include "vector.h"

class BuildingClass;

static inline bool Is_Disableable_From_Shell(DynamicVectorClass<SuperClass *> const & powers, int index)
{
	return powers[index]->Class->DisableableFromShell;
}

static inline bool Has_Construction_Yard(DynamicVectorClass<BuildingClass *> const & yards)
{
	return yards.Count() > 0;
}
