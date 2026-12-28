// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#include "vector.h"

class AnimClass;
class HouseClass;

class LightningStorm
{
	public:
		static bool HasDeferment(void);
		static void PrintMessage(void);
		static void Stop(void);
		static void Lightning_Strike(Coord coord);

		static Cell Coords;
		static DynamicVectorClass<AnimClass const *> CloudsManifesting;
		static DynamicVectorClass<AnimClass const *> CloudsPresent;
		static DynamicVectorClass<AnimClass const *> BoltsPresent;
		static bool Active;
		static int StartTime;
		static int Duration;
		static int Deferment;
		static bool TimeToEnd;
		static HouseClass * Owner;
};

enum PsyDomStatus {
	PSYDOM_INACTIVE,
	PSYDOM_FIRST_ANIM,
	PSYDOM_FIRE,
	PSYDOM_SECOND_ANIM,
	PSYDOM_RESET,
	PSYDOM_OVER
};

class PsyDom
{
	public:
		static bool Active(void);
		static void PrintMessage(void);
		static void Start(HouseClass * owner, Cell cell);
		static void Update(void);
		static void Fire(void);

		static Cell Coords;
		static int Status;
		static AnimClass * Anim;
		static HouseClass * Owner;
};

enum NukeFlashStatus {
	NUKEFLASH_INACTIVE,
	NUKEFLASH_FADE_IN,
	NUKEFLASH_FADE_OUT
};

class NukeFlash
{
	public:
		static bool IsFadingIn(void);
		static bool IsFadingOut(void);
		static void FadeIn(void);
		static void FadeOut(void);

		static int StartTime;
		static int Duration;
		static int Status;
};
