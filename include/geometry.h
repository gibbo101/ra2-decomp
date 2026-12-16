// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "coord.h"

#include <cmath>

// Defined here, so every module including this header holds its own copy.
const double ISO_TILE_SIZE = 60.0;
const int ISO_TILE_PIXEL_W = 60;
const int ISO_TILE_PIXEL_H = 30;
const double ONE_RAD = M_PI / 180.0;

const double DIAG_TILE_LEPTONS = fastmath::sqrt(pow((double)CELL_LEPTON_H, 2) * 2);
const double MAP_PIXEL_SIZE = DIAG_TILE_LEPTONS / ISO_TILE_SIZE;
const double MAP_LEPTON_SIZE = 1.0 / MAP_PIXEL_SIZE;

const double ISO_ANGLE_Z = ONE_RAD * 45;
const double RADIANS_60 = ONE_RAD * 60;
const double ANGLE_90 = ONE_RAD * 90;

const int LEVEL_LEPTON_H = (int)(fastmath::tan(ANGLE_90 - RADIANS_60) * DIAG_TILE_LEPTONS * 0.5);
const double AXIS_RAMP_RAD = fastmath::atan(LEVEL_LEPTON_H * (1 / (double)CELL_LEPTON_H));
const double TILE_DIAGONAL_RAMP_RAD = fastmath::atan((LEVEL_LEPTON_H * 2) / DIAG_TILE_LEPTONS);
const int BRIDGE_LEPTON_HEIGHT = (int)((LEVEL_LEPTON_H * BRIDGE_CELL_HEIGHT) + 0.5);

// WOL keeps its null cell inside address-sensitive readiness storage.
#ifndef RA2_OWN_GEOMETRY_SENTINELS
const Cell CELL_NONE(0, 0);
const Coord COORD_NONE(0, 0, 0);
const Coord ISO_TILE_CENTER_PT(CELL_LEPTON_W / 2, CELL_LEPTON_H / 2, 0);
#else
namespace WOL {
extern const Cell CELL_NONE;
extern const Coord COORD_NONE;
}
using WOL::COORD_NONE;
using WOL::CELL_NONE;
#endif
