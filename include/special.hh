// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

/****************************************************************************
**	These are the types of dialogs that can pop up outside of the main loop,
**	an call the game in the background.
*/
enum SpecialDialogType {
	SDLG_NONE,
	SDLG_OPTIONS,
	SDLG_SURRENDER,
	SDLG_ABORT,
	SDLG_KEYBOARD,
	SDLG_SETTINGS,
	SDLG_SOUND,
	SDLG_WOL_OPTIONS,
	SDLG_SPECIAL
	// ra2enums.h has the value after these.
};
