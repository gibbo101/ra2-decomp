// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#include "voc.h"

static inline int Sound_Index_Or_Default(char const * name, int fallback)
{
	int index = VocClass::FindIndex(name);
	return index == -1 ? fallback : index;
}
