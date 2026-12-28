// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "getcpu.h"
#include <cstdio>
#include <cstring>
#include <math.h>
#include "cpuclass.hh"

extern "C" {
	bool __cdecl Detect_MMX_Availability (void);
	bool __cdecl Detect_CMOV_Availability (void);

	extern char CPUType;
	extern char CPUModel;
	extern char VendorID;
}

// FUNCTION: GAMEMD 0x004E6150
void Get_CPU_Type(int & cpu_type, bool & mmx, char * vendor_id, int vendor_id_length)
{
	mmx = Detect_MMX_Availability();
	Detect_CMOV_Availability();

	cpu_type = (int)CPUType;

	if (vendor_id != NULL) {
		char * vendor_ptr = &VendorID;
		strncpy(vendor_id, vendor_ptr, vendor_id_length);
	}
}

// FUNCTION: GAMEMD 0x004E6190
int Get_CPU_Class(void)
{
	char vendor[64];

	Detect_MMX_Availability();
	Detect_CMOV_Availability();
	int cpu = (int)CPUType;
	if (vendor != NULL) {
		strncpy(vendor, &VendorID, sizeof(vendor));
	}
	if (cpu == 0 || CPUModel == 0) {
		return CPU_CLASS_UNKNOWN;
	}
	if (strcmpi(vendor, "AuthenticAMD") == 0) {
		return CPU_CLASS_AMD;
	}
	if (strcmpi(vendor, "CyrixInstead") == 0) {
		return CPU_CLASS_CYRIX;
	}
	switch (cpu) {
	case 4:
		return CPU_CLASS_486;
	case 5:
		return CPU_CLASS_PENTIUM;
	case 6:
		switch (CPUModel) {
		case 3:
		case 5:
			return CPU_CLASS_PENTIUM_II;
		case 4:
			return CPU_CLASS_PENTIUM_PRO;
		case 6:
			return CPU_CLASS_CELERON;
		case 7:
		case 8:
		case 10:
			return CPU_CLASS_PENTIUM_III;
		default:
			return CPU_CLASS_PENTIUM_PRO;
		}
	}
	return CPU_CLASS_PENTIUM_4;
}

// FUNCTION: GAMEMD 0x004E62B0
const char * Get_CPU_Type_Name(void)
{
	static const char * names[] = {
		"486", "Pentium", "Pentium Pro", "Pentium II", "Pentium III",
		"Celeron", "Pentium 4", "AMD", "Cyrix"
	};
	int type = Get_CPU_Class();
	if (type > CPU_CLASS_UNKNOWN && type < ARRAY_SIZE(names)) {
		return names[type];
	}
	return "Unknown";
}
