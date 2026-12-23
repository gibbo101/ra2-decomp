// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

// WinUser defines LoadString as LoadStringA or LoadStringW.
#undef LoadString

// The game's localised text, keyed by label; the source file and line of each lookup
// are passed for its error report.
class StringTable
{
	public:
		static wchar_t const * LoadString(char const * label, char ** extra, char const * file, int line);
		static int __fastcall LoadFile(char const * filename);
		static void Unload(void);
};

char * __fastcall Wide_To_Narrow(wchar_t const * text);
wchar_t * __fastcall Narrow_To_Wide(char const * text);
