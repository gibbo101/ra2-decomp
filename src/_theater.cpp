/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#include "always.h"

#include "_theater.h"


/***************************************************************************
**	These are the names of the theaters.
*/
TheaterDataType const Theaters[THEATER_COUNT] = {
    { "TEMPERATE", "Name:Temperate", "TEMPERAT", "ISOTEMP", "ISOTEM", "TEM", "MMT", "T", 1.0f, 1.6f, 0.0f, 1.875f, -1, 0 },
    { "SNOW", "Name:Snow", "SNOW", "ISOSNOW", "ISOSNO", "SNO", "MMS", "A", 0.8f, 1.1f, 0.0f, 1.8125f, -1, 0 },
    { "URBAN", "Name:Urban", "URBAN", "ISOURB", "ISOURB", "URB", "MMU", "U", 1.0f, 1.6f, 0.0f, 1.875f, 0, 0 },
    { "DESERT", "Name:Desert", "DESERT", "ISODES", "ISODES", "DES", "MMD", "D", 1.0f, 1.6f, 0.0f, 1.875f, -1, 0 },
    { "NEWURBAN", "Name:New Urban", "URBANN", "ISOUBN", "ISOUBN", "UBN", "MMT", "N", 1.0f, 1.6f, 0.0f, 1.875f, -1, 0 },
    { "LUNAR", "Name:Lunar", "LUNAR", "ISOLUN", "ISOLUN", "LUN", "MML", "L", 1.0f, 1.6f, 0.0f, 1.875f, -1, 0 },
};
