// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

class ChronoScreenEffect
{
	public:
		static bool Active(void);
		static bool Is_Running(void);
		static void Start(int duration);
		static void Update(void);
};
