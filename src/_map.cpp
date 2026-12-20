// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "rect.h"
#include "scroll.h"
#include "geometry.h"
#include "mouse.h"
#include "imap.h"

// SYNTHETIC: GAMEMD 0x0040CF80 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x0040CFA0 SYMBOL
// _$E9
// SYNTHETIC: GAMEMD 0x0040CFD0 SYMBOL
// _$E12
// SYNTHETIC: GAMEMD 0x0040CFF0 SYMBOL
// _$E15
// SYNTHETIC: GAMEMD 0x0040D010 SYMBOL
// _$E18
// SYNTHETIC: GAMEMD 0x0040D030 SYMBOL
// _$E21
// SYNTHETIC: GAMEMD 0x0040D050 SYMBOL
// _$E24
// SYNTHETIC: GAMEMD 0x0040D070 SYMBOL
// _$E27
// SYNTHETIC: GAMEMD 0x0040D0B0 SYMBOL
// _$E30
// SYNTHETIC: GAMEMD 0x0040D0E0 SYMBOL
// _$E33
// SYNTHETIC: GAMEMD 0x0040D110 SYMBOL
// _$E36
// SYNTHETIC: GAMEMD 0x0040D140 SYMBOL
// _$E39
// SYNTHETIC: GAMEMD 0x0040D150 SYMBOL
// _$E42
// SYNTHETIC: GAMEMD 0x0040D170 SYMBOL
// _$E45
// SYNTHETIC: GAMEMD 0x0040D190 SYMBOL
// _$E85
// SYNTHETIC: GAMEMD 0x0040D1B0 SYMBOL
// _$E83
// SYNTHETIC: GAMEMD 0x0040D200 SYMBOL
// _$E90
// SYNTHETIC: GAMEMD 0x0040D220 SYMBOL
// _$E88
// FUNCTION: GAMEMD 0x0040D230
// GScreenClass::AddRef
// FUNCTION: GAMEMD 0x0040D240
// GScreenClass::Release
// FUNCTION: GAMEMD 0x0040D250
// DisplayClass::Put_Place_Back
// FUNCTION: GAMEMD 0x0040D260
// SidebarClass::StripClass::BuildType::~BuildType
// FUNCTION: GAMEMD 0x0040D270
// ScrollClass::Init_IO
// FUNCTION: GAMEMD 0x0040D280
// MouseClass::Get_Mouse_Shape
// FUNCTION: GAMEMD 0x0040D290
// MouseClass::~MouseClass
// TEMPLATE: GAMEMD 0x0040D300
// ??1?$BasicTimerClass@VFrameTimerClass@@@@QAE@XZ

MouseClass Map;

IGameMapPtr GameMapInterfacePtr;
