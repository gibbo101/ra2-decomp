// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "vector.h"
struct MPlayerScoreType;

class CampaignScoreClass
{
	public:
		CampaignScoreClass(void);
		virtual ~CampaignScoreClass(void);
		virtual void Show(DynamicVectorClass<MPlayerScoreType *> list, int time, bool has_next, int side, wchar_t const * name);
		void Compute_Scores(void);

		int Field4;
};
