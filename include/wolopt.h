// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

class WOLOptionsClass
{
	public:
		WOLOptionsClass(void) : Options(0), IsValid(false) { Load(); }
		bool Load(void);
		bool IsAutoLoginAllowed(void);
		bool IsStoreLoginAllowed(void);
		bool IsRunRegAppAllowed(void);
		bool Save(unsigned long value);

		unsigned long Options;
		bool IsValid;
};

// What fills a lobby slot that no player holds.
#define SLOT_KIND_OPEN			2
#define SLOT_KIND_CLOSED		3
#define SLOT_KIND_EASY_AI		4
#define SLOT_KIND_NORMAL_AI		5
#define SLOT_KIND_HARD_AI		6
#define SLOT_KIND_OBSERVER		7

// Buttons of the Westwood Online welcome dialog, as kept in Session.WOLWelcomeChoice.
#define WOL_CHOICE_NONE					0
#define WOL_CHOICE_QUICK_MATCH			1
#define WOL_CHOICE_QUICK_COOP			2
#define WOL_CHOICE_WORLD_DOMINATION		3
#define WOL_CHOICE_CUSTOM_MATCH			4
#define WOL_CHOICE_PLAY_BUDDY			5
#define WOL_CHOICE_MY_INFORMATION		6

// Choices the lobby offers besides the listed ones.
#define LOBBY_RANDOM		(-2)		// The game picks the side, color, start position or team.
#define LOBBY_OBSERVER		(-3)		// Watch the match without a side.
