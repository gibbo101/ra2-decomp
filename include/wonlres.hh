// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

// How a visit to Westwood Online ended.
#define WONLINE_UNAVAILABLE		(-2)
#define WONLINE_DOWNLOAD_PATCH	(-1)	// A patch must be installed first.
#define WONLINE_BACK			0
#define WONLINE_OK				1		// A network game was set up.
#define WONLINE_SKIRMISH		2		// The player chose a skirmish game instead.
