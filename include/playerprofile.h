// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include <windows.h>
#include "refcount.h"
#include "widewstring.h"
#include "wstring.h"


struct Ladder;

class PlayerProfile : public ReferenceCounted
{
	public:
		PlayerProfile(Wstring const & name, int locale, bool verified, int status, int country, int color, int rung, int points, int wins, int losses, int disconnects, bool matchbyres, WideWstring const & date, WideWstring const & time);
		virtual ~PlayerProfile(void);
		void SetName(Wstring const * name);
		void SetLocale(int locale, int state);
		void SetCountry(int country);
		void SetMatchByRes(bool value);
		void SetUpdateStamp(void);
		void SetColor(int value);
		void UpdateStats(Ladder const * record);
		bool StatsDiffer(Ladder const * record) const;
		void AddWins(int delta);
		void AddLosses(int delta);
		void AddDisconnects(int delta);
		void Save(Wstring const * name);
		void PopulateDialog(HWND window, Wstring const * name, bool update);

		char IsChanged;
		Wstring Name;
		int Locale;
		bool IsLocaleVerified;
		int LocaleStatus, Country, Color, Rung, Points, Wins, Losses, Disconnects;
		bool MatchByRes;
		WideWstring UpdateTime;
		WideWstring UpdateDate;
};
