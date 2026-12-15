// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"

#include "int.h"
#include "mpmath.h"

// SYNTHETIC: GAMEMD 0x00538C10 SYMBOL
// _$E6
bignum bignum::Remainder;
template<> int Int<64>::Error = 0;
template<> bool Int<64>::Carry = false;
template<> bool Int<64>::Borrow = false;
