// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

// What the player's router does to the ports of outgoing packets.
#define FIREWALL_TYPE_UNKNOWN					0
#define FIREWALL_TYPE_SIMPLE					1
#define FIREWALL_TYPE_DUMB_MANGLING				2
#define FIREWALL_TYPE_SMART_MANGLING			4
#define FIREWALL_TYPE_NETGEAR_BUG				8
#define FIREWALL_TYPE_SIMPLE_PORT_ALLOCATION	16
#define FIREWALL_TYPE_RELATIVE_PORT_ALLOCATION	32
#define FIREWALL_TYPE_DESTINATION_PORT_DELTA	64
