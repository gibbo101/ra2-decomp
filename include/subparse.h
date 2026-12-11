// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "dynvector_fwd.h"

#include <stddef.h>

class Straw;
class SubTitle;

class SubTitleParserClass
{
	public:
		SubTitleParserClass(Straw & input);
		~SubTitleParserClass(void);
		DynamicVectorClass<SubTitle *> * Get_Sub_Titles(char const * moviename);

	private:
		bool Find_Movie_Entry(char const * moviename);
		bool Parse_Sub_Title(wchar_t * string, SubTitle * subtitle);
		wchar_t * Get_Next_Line(void);

		Straw & mInput;
		wchar_t mBuffer[1024];
		unsigned int mLineNumber;
};
