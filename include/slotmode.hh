// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

// What Set_Slot_Node() sends to the other players in the lobby about the slot it changes.
#define SLOT_NOTIFY_NONE	0
#define SLOT_NOTIFY_PLAYERS	1	// The list of players.
#define SLOT_NOTIFY_ALL		2	// The list of players, and the game options when an AI or observer slot changes.
