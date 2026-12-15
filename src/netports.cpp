// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors

#include "always.h"
#include "wspudp.h"

// The four network port defaults form a single run at 0x00841F30.
int UDPInterfaceClass::UDPListenPort = 1234;
int DAT_00841F34 = 1235;
int DAT_00841F38 = 1236;
int DAT_00841F3C = 1237;
