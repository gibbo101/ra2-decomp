// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

// What became of a line of chat tried as a page or reply command.
#define PAGE_COMMAND_NONE		0	// It is not one.
#define PAGE_COMMAND_DONE		1	// The caller shows it in the chat.
#define PAGE_COMMAND_REFUSED	2	// The player was told why it was not sent.
