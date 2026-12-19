// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#pragma once

#include "straw.h"

template<class Char>
class LineReader
{
	public:
		static bool Read_Char(Straw & input, Char & c)
		{
			return(input.Get(&c, sizeof(c)) == sizeof(c));
		}

		// length counts characters before the terminator. Stop reading when full.
		static bool Read_Line(Straw & input, Char * buffer, int length);
};

template<class Char>
inline bool LineReader<Char>::Read_Line(Straw & input, Char * buffer, int length)
{
	buffer[0] = 0;
	bool eof = false;
	int count = 0;

	while (count < length) {
		Char c;
		if (!Read_Char(input, c)) {
			eof = true;
			break;
		}
		if (c == '\n') {
			break;
		}
		if (c != '\r') {
			buffer[count++] = c;
		}
	}
	buffer[count] = 0;
	return eof;
}
