// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "_surface.h"

Surface * TileSurface = NULL;
DSurface * SidebarSurface = NULL;
Surface * Unk1Surface = NULL;
Surface * VisibleSurface = NULL;
Surface * HiddenSurface = NULL;
Surface * AlternateSurface = NULL;
Surface * LogicalSurface = NULL;
Surface * Unk2Surface = NULL;
DSurface * CompositeSurface = NULL;
Surface * PreviewSurface = NULL;

class Tactical;
Tactical * TacticalMap = NULL;

bool HicolorFlag = true;
