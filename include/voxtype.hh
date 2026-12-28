// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

// How urgent an EVA line is.
enum VoxPriorityType {
	VOX_PRIORITY_LOW,
	VOX_PRIORITY_NORMAL,
	VOX_PRIORITY_IMPORTANT,
	VOX_PRIORITY_CRITICAL
};

// What an EVA line does when it is asked for while another one is playing.
enum VoxQueueType {
	VOX_TYPE_STANDARD,
	VOX_TYPE_QUEUE,
	VOX_TYPE_INTERRUPT,
	VOX_TYPE_QUEUED_INTERRUPT
};
