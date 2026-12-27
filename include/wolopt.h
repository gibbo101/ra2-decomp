// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

class WOLOptionsClass
{
	public:
		WOLOptionsClass(void) : Options(0), IsValid(false) { Load(); }
		bool Load(void);
		bool IsAutoLoginAllowed(void);
		bool IsStoreLoginAllowed(void);
		bool IsRunRegAppAllowed(void);
		bool Save(unsigned long value);

		unsigned long Options;
		bool IsValid;
};
