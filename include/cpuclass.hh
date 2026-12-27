// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

// Processor classes, in the order Get_CPU_Type_Name() lists them.
enum CPUClassType {
	CPU_CLASS_UNKNOWN = -1,
	CPU_CLASS_486,
	CPU_CLASS_PENTIUM,
	CPU_CLASS_PENTIUM_PRO,
	CPU_CLASS_PENTIUM_II,
	CPU_CLASS_PENTIUM_III,
	CPU_CLASS_CELERON,
	CPU_CLASS_PENTIUM_4,
	CPU_CLASS_AMD,
	CPU_CLASS_CYRIX
};
