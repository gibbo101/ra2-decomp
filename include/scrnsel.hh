// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

// Choices in Select_Game() and the menu dialogs under it.
enum {
	SEL_TIMEOUT = -1,					// main menu timeout--go into attract mode
	SEL_SINGLE_PLAYER = 1,
	SEL_EXTRAS = 4,
	SEL_OPTIONS,
	SEL_EXIT = 7,						// exit to DOS
	SEL_CAMPAIGN_GAME,					// start a new game
	SEL_LOAD_GAME,						// load a saved game
	SEL_SKIRMISH_GAME = 11,
	SEL_PLAY_MOVIES = 14,
	SEL_VIEW_CREDITS,
	SEL_MULTIPLAYER_GAME,				// play modem/null-modem/network game
	SEL_INTERNET_RETURN,
	SEL_NONE,							// placeholder default value
};

// Choices that lead on to another choice.
#define SEL_INTERNET		2
#define SEL_NETWORK			3
#define SEL_CONFIRM_EXIT	6			// ask before exiting
#define SEL_SINGLE_PLAYER_AGAIN	10	// show the single player menu again
#define SEL_SNEAK_PEEKS		13
