// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

// Where a turret or barrel is in its kick after a shot.
enum RecoilState {
	RECOIL_INACTIVE,
	RECOIL_COMPRESSING,
	RECOIL_HOLDING,
	RECOIL_RECOVERING
};
