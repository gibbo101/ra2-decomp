// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "veteran.h"
#include "_rules.h"
#include "globals.h"
#include "rules.h"
#include <string.h>

static const char *AbilityName[ABILITY_COUNT] = {
	"FASTER",
	"STRONGER",
	"FIREPOWER",
	"SCATTER",
	"ROF",
	"SIGHT",
	"CLOAK",
	"TIBERIUM_PROOF",
	"VEIN_PROOF",
	"SELF_HEAL",
	"EXPLODES",
	"RADAR_INVISIBLE",
	"SENSORS",
	"FEARLESS",
	"C4",
	"TIBERIUM_HEAL",
	"GUARD_AREA",
	"CRUSHER"
};

// FUNCTION: GAMEMD 0x0074FEF0
AbilityType Ability_From_Name(const char *name)
{
	for (int ability = ABILITY_FIRST; ability < ABILITY_COUNT; ability++) {
		if (stricmp(AbilityName[ability], name) == 0) {
			return((AbilityType)ability);
		}
	}
	return(ABILITY_NONE);
}

// FUNCTION: GAMEMD 0x0074FF30
VeterancyClass::VeterancyClass(void) :
	Experience(0)
{
}

// FUNCTION: GAMEMD 0x0074FF40
VeterancyClass::~VeterancyClass(void)
{
}

// FUNCTION: GAMEMD 0x0074FF50
void VeterancyClass::Made_A_Kill(int cost, int value)
{
	Experience += value / (cost * Rules->VeteranRatio);
	Experience = MIN(Experience, Rules->VeteranCap);
}

// FUNCTION: GAMEMD 0x0074FF90
bool VeterancyClass::Is_Veteran(void) const
{
	return Experience >= 1.0f && Experience < 2.0f;
}

// FUNCTION: GAMEMD 0x0074FFC0
bool VeterancyClass::Is_Rookie(void) const
{
	return Experience >= 0.0f && Experience < 1.0f;
}

// FUNCTION: GAMEMD 0x0074FFF0
bool VeterancyClass::Is_Dumbass(void) const
{
	return Experience < 0.0f;
}

// FUNCTION: GAMEMD 0x00750010
bool VeterancyClass::Is_Elite(void) const
{
	return Experience >= 2.0f;
}

// FUNCTION: GAMEMD 0x00750030
int VeterancyClass::Remaining_Levels(void) const
{
	if (Experience >= 2.0f) {
		return 0;
	}
	return Experience >= 1.0f ? 1 : 2;
}

// FUNCTION: GAMEMD 0x00750060
void VeterancyClass::Set_Dumbass(bool set)
{
	Experience = set ? -0.25f : 0.0f;
}

// FUNCTION: GAMEMD 0x00750080
void VeterancyClass::Set_Rookie(bool set)
{
	Experience = 0.0f;
}

// FUNCTION: GAMEMD 0x00750090
void VeterancyClass::Set_Veteran(bool set)
{
	Experience = set ? 1.0f : 0.0f;
}

// FUNCTION: GAMEMD 0x007500B0
void VeterancyClass::Set_Elite(bool set)
{
	Experience = set ? 2.0f : 0.0f;
}

// FUNCTION: GAMEMD 0x007500D0
int VeterancyClass::To_Integer(void) const
{
	return (int)(Experience * 100.0f);
}

// FUNCTION: GAMEMD 0x007500E0
void VeterancyClass::From_Integer(int value)
{
	Experience = value * 0.01;
}
