// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include <math.h>
#include "cdfile.h"
#include "ini.h"
#include "rect.h"
#include "geometry.h"
#include "playerprofile.h"
#include "wolapi/wolapi.h"
#include "rcptr.h"
#undef LoadString
#include "wolopt.h"
#include "stringtable.h"
#include <time.h>
#include <stdlib.h>
#include "ownrdraw.h"
#include "resources/resource_ids.h"
#include "locstat.hh"

// SYNTHETIC: GAMEMD 0x007784D0 SYMBOL
// _$E7

namespace fastmath { double __cdecl sqrt(double x); double __cdecl tan(double x); double __cdecl atan(double x); }
wchar_t * __fastcall Narrow_To_Wide(char const * text);
char * __fastcall Wide_To_Narrow(wchar_t const * text);
extern "C" wchar_t * __cdecl wcsstr(wchar_t const *, wchar_t const *);
void __fastcall Localize_Month(Wstring * from, WideWstring * to);
char __fastcall Update_Date_To_Wide(Wstring const * from, WideWstring * to);

// SYNTHETIC: GAMEMD 0x007784F0 SYMBOL
// _$E10
// SYNTHETIC: GAMEMD 0x00778520 SYMBOL
// _$E13
// SYNTHETIC: GAMEMD 0x00778540 SYMBOL
// _$E16
// SYNTHETIC: GAMEMD 0x00778560 SYMBOL
// _$E19
// SYNTHETIC: GAMEMD 0x00778580 SYMBOL
// _$E22
// SYNTHETIC: GAMEMD 0x007785A0 SYMBOL
// _$E25
// SYNTHETIC: GAMEMD 0x007785C0 SYMBOL
// _$E28
// SYNTHETIC: GAMEMD 0x00778600 SYMBOL
// _$E31
// SYNTHETIC: GAMEMD 0x00778630 SYMBOL
// _$E34
// SYNTHETIC: GAMEMD 0x00778660 SYMBOL
// _$E37
// SYNTHETIC: GAMEMD 0x00778690 SYMBOL
// _$E40
// SYNTHETIC: GAMEMD 0x007786A0 SYMBOL
// _$E43
// SYNTHETIC: GAMEMD 0x007786C0 SYMBOL
// _$E46

// SYNTHETIC: GAMEMD 0x007786E0 SYMBOL
// _$E51
// SYNTHETIC: GAMEMD 0x00778700 SYMBOL
// _$E49
Wstring DefaultSection("_Default_");

// FUNCTION: GAMEMD 0x00778710
rc_ptr<PlayerProfile> __fastcall Load_Default_Profile(void)
{
	Wstring server;
	int locale = LOC_UNKNOWN;
	int country = LOBBY_RANDOM;
	int color = LOBBY_RANDOM;
	Wstring text;
	WideWstring timeText;
	WideWstring dateText;
	CDFileClass file("wolinfoMD.ini");
	if (!file.Is_Available()) {
		file.Create();
		file.Close();
		file.Open("wolinfoMD.ini", FileClass::READ);
	}
	if (file.Is_Available()) {
		INIClass ini;
		ini.Load(file, false);
		file.Close();
		if (ini.Find_Section(DefaultSection.text())) {
			ini.Get_String(DefaultSection, "Server", server, server);
			locale = ini.Get_Int(DefaultSection, "Locale", LOC_UNKNOWN);
			country = ini.Get_Int(DefaultSection, "Country", LOBBY_RANDOM);
			color = ini.Get_Int(DefaultSection, "Color", LOBBY_RANDOM);
			ini.Get_String(DefaultSection, "UpdateTime", text, text);
			Localize_Month(&text, &timeText);
			text.clear();
			ini.Get_String(DefaultSection, "UpdateDate", text, text);
			Update_Date_To_Wide(&text, &dateText);
		}
	}
	PlayerProfile * profile = new PlayerProfile(server, locale, false, 0, country, color, -1, -1, -1, -1, -1, true, dateText, timeText);
	return rc_ptr<PlayerProfile>(profile);
}

// FUNCTION: GAMEMD 0x00778A20
rc_ptr<PlayerProfile> __fastcall Load_Profile(Wstring const & name)
{
	CDFileClass file("wolinfoMD.ini");
	if (!file.Is_Available()) {
		file.Create();
		file.Close();
		file.Open("wolinfoMD.ini", FileClass::READ);
	}
	if (!file.Is_Available()) {
		return Load_Default_Profile();
	}
	INIClass ini;
	ini.Load(file, false);
	file.Close();
	Wstring section(name);
	section.toLower();
	if (!ini.Find_Section(section.text())) {
		return Load_Default_Profile();
	}
	Wstring server;
	ini.Get_String(section, "Server", server, server);
	int locale = ini.Get_Int(section, "Locale", LOC_UNKNOWN);
	bool localeVerified = ini.Get_Bool(section.get(), "LocaleVerified", false);
	int country = ini.Get_Int(section, "Country", LOBBY_RANDOM);
	int color = ini.Get_Int(section, "Color", LOBBY_RANDOM);
	int rank = ini.Get_Int(section, "Rank", -1);
	int points = ini.Get_Int(section, "Points", -1);
	int wins = ini.Get_Int(section, "Wins", -1);
	int losses = ini.Get_Int(section, "Losses", -1);
	int disconnects = ini.Get_Int(section, "Disconnects", -1);
	bool matchByRes = ini.Get_Bool(section.get(), "MatchByRes", true);
	Wstring text;
	WideWstring timeText;
	ini.Get_String(section, "UpdateTime", text, text);
	Localize_Month(&text, &timeText);
	text.clear();
	WideWstring dateText;
	ini.Get_String(section, "UpdateDate", text, text);
	Update_Date_To_Wide(&text, &dateText);
	PlayerProfile * profile = new PlayerProfile(server, locale, localeVerified, localeVerified ? LOCALE_FROM_FILE : LOCALE_FROM_PLAYER, country, color, rank, points, wins, losses, disconnects, matchByRes, dateText, timeText);
	return rc_ptr<PlayerProfile>(profile);
}

// FUNCTION: GAMEMD 0x00778F30
void __fastcall Localize_Month(Wstring * from, WideWstring * to)
{
	to->set(Narrow_To_Wide(from->text()));
	if (wcsstr(to->get(), L"Jan")) {
		to->replace(L"Jan", StringTable::LoadString("TXT_JANUARY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 127));
		return;
	}
	if (wcsstr(to->get(), L"Feb")) {
		to->replace(L"Feb", StringTable::LoadString("TXT_FEBRUARY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 132));
		return;
	}
	if (wcsstr(to->get(), L"Mar")) {
		to->replace(L"Mar", StringTable::LoadString("TXT_MARCH", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 137));
		return;
	}
	if (wcsstr(to->get(), L"Apr")) {
		to->replace(L"Apr", StringTable::LoadString("TXT_APRIL", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 142));
		return;
	}
	if (wcsstr(to->get(), L"May")) {
		to->replace(L"May", StringTable::LoadString("TXT_MAY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 147));
		return;
	}
	if (wcsstr(to->get(), L"Jun")) {
		to->replace(L"Jun", StringTable::LoadString("TXT_JUNE", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 152));
		return;
	}
	if (wcsstr(to->get(), L"Jul")) {
		to->replace(L"Jul", StringTable::LoadString("TXT_JULY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 157));
		return;
	}
	if (wcsstr(to->get(), L"Aug")) {
		to->replace(L"Aug", StringTable::LoadString("TXT_AUGUST", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 162));
		return;
	}
	if (wcsstr(to->get(), L"Sep")) {
		to->replace(L"Sep", StringTable::LoadString("TXT_SEPTEMBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 167));
		return;
	}
	if (wcsstr(to->get(), L"Oct")) {
		to->replace(L"Oct", StringTable::LoadString("TXT_OCTOBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 172));
		return;
	}
	if (wcsstr(to->get(), L"Nov")) {
		to->replace(L"Nov", StringTable::LoadString("TXT_NOVEMBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 177));
		return;
	}
	if (wcsstr(to->get(), L"Dec")) {
		to->replace(L"Dec", StringTable::LoadString("TXT_DECEMBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 182));
		return;
	}
}

// FUNCTION: GAMEMD 0x00779230
void __fastcall Delocalize_Month(WideWstring const * from, Wstring * to)
{
	WideWstring text;
	text.set(from->text());
	if (wcsstr(text.get(), StringTable::LoadString("TXT_JANUARY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 191))) {
		text.replace(StringTable::LoadString("TXT_JANUARY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 192), L"Jan");
	}
	if (wcsstr(text.get(), StringTable::LoadString("TXT_FEBRUARY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 194))) {
		text.replace(StringTable::LoadString("TXT_FEBRUARY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 195), L"Feb");
	}
	if (wcsstr(text.get(), StringTable::LoadString("TXT_MARCH", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 197))) {
		text.replace(StringTable::LoadString("TXT_MARCH", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 198), L"Mar");
	}
	if (wcsstr(text.get(), StringTable::LoadString("TXT_APRIL", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 200))) {
		text.replace(StringTable::LoadString("TXT_APRIL", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 201), L"Apr");
	}
	if (wcsstr(text.get(), StringTable::LoadString("TXT_MAY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 203))) {
		text.replace(StringTable::LoadString("TXT_MAY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 204), L"May");
	}
	if (wcsstr(text.get(), StringTable::LoadString("TXT_JUNE", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 206))) {
		text.replace(StringTable::LoadString("TXT_JUNE", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 207), L"Jun");
	}
	if (wcsstr(text.get(), StringTable::LoadString("TXT_JULY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 209))) {
		text.replace(StringTable::LoadString("TXT_JULY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 210), L"Jul");
	}
	if (wcsstr(text.get(), StringTable::LoadString("TXT_AUGUST", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 212))) {
		text.replace(StringTable::LoadString("TXT_AUGUST", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 213), L"Aug");
	}
	if (wcsstr(text.get(), StringTable::LoadString("TXT_SEPTEMBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 215))) {
		text.replace(StringTable::LoadString("TXT_SEPTEMBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 216), L"Sep");
	}
	if (wcsstr(text.get(), StringTable::LoadString("TXT_OCTOBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 218))) {
		text.replace(StringTable::LoadString("TXT_OCTOBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 219), L"Oct");
	}
	if (wcsstr(text.get(), StringTable::LoadString("TXT_NOVEMBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 221))) {
		text.replace(StringTable::LoadString("TXT_NOVEMBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 222), L"Nov");
	}
	if (wcsstr(text.get(), StringTable::LoadString("TXT_DECEMBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 224))) {
		text.replace(StringTable::LoadString("TXT_DECEMBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 225), L"Dec");
	}
	to->set(Wide_To_Narrow(text.get()));
}

// FUNCTION: GAMEMD 0x00779650
char __fastcall Update_Date_To_Wide(Wstring const * from, WideWstring * to)
{
	return to->set(Narrow_To_Wide(from->text()));
}

// FUNCTION: GAMEMD 0x00779670
char __fastcall Update_Date_To_Narrow(WideWstring const * from, Wstring * to)
{
	return to->set(Wide_To_Narrow(from->text()));
}

// FUNCTION: GAMEMD 0x00779690
PlayerProfile::PlayerProfile(Wstring const & name, int locale, bool verified, int status, int country, int color, int rung, int points, int wins, int losses, int disconnects, bool matchbyres, WideWstring const & date, WideWstring const & time) :
	IsChanged(false),
	Name(name),
	Locale(locale),
	IsLocaleVerified(verified),
	LocaleStatus(status),
	Country(country),
	Color(color),
	Rung(rung),
	Points(points),
	Wins(wins),
	Losses(losses),
	Disconnects(disconnects),
	MatchByRes(matchbyres),
	UpdateTime(time),
	UpdateDate(date)
{
}

// FUNCTION: GAMEMD 0x00779730
bool WOL_Get_Auto_Login(void)
{
	CDFileClass file("wolinfoMD.ini");
	if (!file.Is_Available()) {
		return false;
	}
	INIClass ini;
	ini.Load(file, false);
	file.Close();
	return ini.Get_Bool("Ask", "AutoLogin", true);
}

// FUNCTION: GAMEMD 0x00779830
void __fastcall WOL_Set_Auto_Login(bool value)
{
	CDFileClass file("wolinfoMD.ini");
	if (!file.Is_Available()) {
		file.Create();
		file.Close();
		file.Open("wolinfoMD.ini", FileClass::READ);
	}
	INIClass ini;
	if (file.Is_Available()) {
		ini.Load(file, false);
		ini.Put_Bool("Ask", "AutoLogin", value);
		ini.Save(file);
	}
}

// FUNCTION: GAMEMD 0x00779940
bool WOL_Get_Add_Match_Buddies(void)
{
	CDFileClass file("wolinfoMD.ini");
	if (!file.Is_Available()) {
		return false;
	}
	INIClass ini;
	ini.Load(file, false);
	file.Close();
	return ini.Get_Bool("Ask", "AddMatchBuddies", true);
}

// FUNCTION: GAMEMD 0x00779A40
void __fastcall WOL_Set_Add_Match_Buddies(bool value)
{
	CDFileClass file("wolinfoMD.ini");
	if (!file.Is_Available()) {
		file.Create();
		file.Close();
		file.Open("wolinfoMD.ini", FileClass::READ);
	}
	INIClass ini;
	if (file.Is_Available()) {
		ini.Load(file, false);
		ini.Put_Bool("Ask", "AddMatchBuddies", value);
		ini.Save(file);
	}
}

// FUNCTION: GAMEMD 0x00779B50
Wstring __fastcall WOL_Auto_Login_Persona(void)
{
	CDFileClass file("wolinfoMD.ini");
	if (!file.Is_Available()) {
		return Wstring((char const *)NULL);
	}
	INIClass ini;
	ini.Load(file, false);
	file.Close();
	Wstring result;
	{
		Wstring key("AutoLogin");
		Wstring section("DefaultPersona");
		ini.Get_String(section, key, result, result);
	}
	return result;
}

// FUNCTION: GAMEMD 0x00779C90
void __fastcall WOL_Set_Auto_Login_Persona(Wstring const & value)
{
	CDFileClass file("wolinfoMD.ini");
	if (!file.Is_Available()) {
		file.Create();
		file.Close();
		file.Open("wolinfoMD.ini", FileClass::READ);
	}
	INIClass ini;
	if (file.Is_Available()) {
		ini.Load(file, false);
		{
			Wstring key("AutoLogin");
			Wstring section("DefaultPersona");
			ini.Put_String(section, key, value);
		}
		ini.Save(file);
	}
}

// FUNCTION: GAMEMD 0x00779DD0
Wstring __fastcall WOL_Last_Valid_Persona(void)
{
	CDFileClass file("wolinfoMD.ini");
	if (!file.Is_Available()) {
		return Wstring((char const *)NULL);
	}
	INIClass ini;
	ini.Load(file, false);
	file.Close();
	Wstring result;
	{
		Wstring key("LastValid");
		Wstring section("DefaultPersona");
		ini.Get_String(section, key, result, result);
	}
	return result;
}

// FUNCTION: GAMEMD 0x00779F10
void __fastcall WOL_Set_Last_Valid_Persona(Wstring const & value)
{
	CDFileClass file("wolinfoMD.ini");
	if (!file.Is_Available()) {
		file.Create();
		file.Close();
		file.Open("wolinfoMD.ini", FileClass::READ);
	}
	INIClass ini;
	if (file.Is_Available()) {
		ini.Load(file, false);
		{
			Wstring key("LastValid");
			Wstring section("DefaultPersona");
			ini.Put_String(section, key, value);
		}
		ini.Save(file);
	}
}

// FUNCTION: GAMEMD 0x0077A050
PlayerProfile::~PlayerProfile(void)
{
}

// FUNCTION: GAMEMD 0x0077A080
void PlayerProfile::Save(Wstring const * name)
{
	WOLOptionsClass options;
	if (IsChanged) {
		Wstring section(*name);
		if (!name->length()) {
			section = DefaultSection;
		} else {
			section.toLower();
			if (!options.IsStoreLoginAllowed()) {
				return;
			}
		}
		CDFileClass file("wolinfoMD.ini");
		if (!file.Is_Available()) {
			file.Create();
			file.Close();
			file.Open("wolinfoMD.ini", FileClass::READ);
		}
		if (file.Is_Available()) {
			INIClass ini;
			ini.Load(file, false);
			{ Wstring k("Server"); ini.Put_String(section, k, Name); }
			{ Wstring k("Locale"); ini.Put_Int(section, k, Locale, 0); }
			{ Wstring k("LocaleVerified"); ini.Put_Bool(section, k, IsLocaleVerified); }
			{ Wstring k("Country"); ini.Put_Int(section, k, Country, 0); }
			{ Wstring k("Color"); ini.Put_Int(section, k, Color, 0); }
			{ Wstring k("Rank"); ini.Put_Int(section, k, Rung, 0); }
			{ Wstring k("Points"); ini.Put_Int(section, k, Points, 0); }
			{ Wstring k("Wins"); ini.Put_Int(section, k, Wins, 0); }
			{ Wstring k("Losses"); ini.Put_Int(section, k, Losses, 0); }
			{ Wstring k("Disconnects"); ini.Put_Int(section, k, Disconnects, 0); }
			{ Wstring k("MatchByRes"); ini.Put_Bool(section, k, MatchByRes); }
			Wstring text;
			Delocalize_Month(&UpdateTime, &text);
			{ Wstring k("UpdateTime"); ini.Put_String(section, k, text); }
			text.clear();
			text.set(Wide_To_Narrow(UpdateDate.text()));
			{ Wstring k("UpdateDate"); ini.Put_String(section, k, text); }
			ini.Save(file);
			file.Close();
			IsChanged = 0;
			char const * unused0 = Name.c_str();
			char const * unused1 = Name.c_str();
			char const * unused2 = Name.c_str();
		}
	}
}

// FUNCTION: GAMEMD 0x0077A4A0
void PlayerProfile::SetName(Wstring const * name)
{
	if (!(*name == Name)) {
		Name = *name;
		IsChanged = true;
	}
}

// FUNCTION: GAMEMD 0x0077A4D0
void PlayerProfile::SetUpdateStamp(void)
{
	time_t now = time(NULL);
	struct tm * local = localtime(&now);
	UpdateDate.clear();
	char buf[16];
	strftime(buf, sizeof(buf), "%m", local);
	int month = atoi(buf);
	strftime(buf, sizeof(buf), "%d", local);
	if (month == 1) {
		UpdateDate.set(StringTable::LoadString("TXT_JANUARY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x261));
	} else if (month == 2) {
		UpdateDate.set(StringTable::LoadString("TXT_FEBRUARY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x263));
	} else if (month == 3) {
		UpdateDate.set(StringTable::LoadString("TXT_MARCH", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x265));
	} else if (month == 4) {
		UpdateDate.set(StringTable::LoadString("TXT_APRIL", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x267));
	} else if (month == 5) {
		UpdateDate.set(StringTable::LoadString("TXT_MAY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x269));
	} else if (month == 6) {
		UpdateDate.set(StringTable::LoadString("TXT_JUNE", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x26B));
	} else if (month == 7) {
		UpdateDate.set(StringTable::LoadString("TXT_JULY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x26D));
	} else if (month == 8) {
		UpdateDate.set(StringTable::LoadString("TXT_AUGUST", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x26F));
	} else if (month == 9) {
		UpdateDate.set(StringTable::LoadString("TXT_SEPTEMBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x271));
	} else if (month == 10) {
		UpdateDate.set(StringTable::LoadString("TXT_OCTOBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x273));
	} else if (month == 11) {
		UpdateDate.set(StringTable::LoadString("TXT_NOVEMBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x275));
	} else if (month == 12) {
		UpdateDate.set(StringTable::LoadString("TXT_DECEMBER", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x277));
	} else {
		UpdateDate.set(StringTable::LoadString("TXT_JANUARY", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x279));
	}
	UpdateDate.cat(L" ");
	UpdateDate.cat(Narrow_To_Wide(buf));
	UpdateDate.cat(L" ");
	strftime(buf, sizeof(buf), "%Y", local);
	UpdateDate.cat(Narrow_To_Wide(buf));
	char timeBuf[64];
	timeBuf[0] = 0;
	strftime(timeBuf, sizeof(timeBuf), "%H:%M:%S", local);
	UpdateTime.set(Narrow_To_Wide(timeBuf));
	IsChanged = 1;
}

// FUNCTION: GAMEMD 0x0077A700
void PlayerProfile::SetLocale(int locale, int state)
{
	if (locale == Locale) {
		if (state == LOCALE_FROM_SERVER && !IsLocaleVerified) {
			IsLocaleVerified = true;
			IsChanged = true;
		}
		return;
	}
	bool newer = state >= LocaleStatus;
	if (Locale == LOC_UNKNOWN) {
		newer = true;
	} else if (!newer) {
		return;
	}
	if (locale == LOC_UNKNOWN || !newer) {
		return;
	}
	if (state == LOCALE_FROM_PLAYER) {
		IsLocaleVerified = false;
	}
	Locale = locale;
	LocaleStatus = state;
	IsChanged = true;
}

// FUNCTION: GAMEMD 0x0077A760
void PlayerProfile::SetMatchByRes(bool value)
{
	if (value != MatchByRes) {
		MatchByRes = value;
		IsChanged = 1;
	}
}

// FUNCTION: GAMEMD 0x0077A780
void PlayerProfile::SetCountry(int country)
{
	if (country != Country) {
		Country = country;
		IsChanged = true;
	}
}

// FUNCTION: GAMEMD 0x0077A7A0
void PlayerProfile::SetColor(int value)
{
	if (value != Color) {
		Color = value;
		IsChanged = true;
	}
}

// FUNCTION: GAMEMD 0x0077A7C0
void PlayerProfile::UpdateStats(Ladder const * record)
{
	char changed = 0;
	if (record->rung != Rung) {
		Rung = record->rung;
		IsChanged = 1;
		changed = 1;
	}
	if (record->points != Points) {
		Points = record->points;
		IsChanged = 1;
		changed = 1;
	}
	if (record->wins != Wins) {
		Wins = record->wins;
		IsChanged = 1;
		changed = 1;
	}
	if (record->losses != Losses) {
		Losses = record->losses;
		IsChanged = 1;
		changed = 1;
	}
	if (record->disconnects != Disconnects) {
		Disconnects = record->disconnects;
		IsChanged = 1;
		SetUpdateStamp();
		return;
	}
	if (changed) {
		SetUpdateStamp();
	}
}

// FUNCTION: GAMEMD 0x0077A840
bool PlayerProfile::StatsDiffer(Ladder const * record) const
{
	if (record->rung != Rung) {
		return true;
	} else {
		if (record->points != Points) {
			return true;
		} else {
			return false;
		}
	}
}

// FUNCTION: GAMEMD 0x0077A870
void PlayerProfile::AddWins(int delta)
{
	if (Wins != -1) {
		IsChanged = 1;
		Wins += delta;
	}
}

// FUNCTION: GAMEMD 0x0077A890
void PlayerProfile::AddLosses(int delta)
{
	if (Losses != -1) {
		IsChanged = 1;
		Losses += delta;
	}
}

// FUNCTION: GAMEMD 0x0077A8B0
void PlayerProfile::AddDisconnects(int delta)
{
	if (Disconnects != -1) {
		IsChanged = 1;
		Disconnects += delta;
	}
}

// FUNCTION: GAMEMD 0x0077A8D0
void __fastcall Clear_Profile_Dialog(HWND dialog, bool clearBadge)
{
	HWND item;
	if (clearBadge) {
		HWND badge = GetDlgItem(dialog, IDC_NICKNAME);
		SendMessageA(badge, OD_SETTEXT, 0, (LPARAM)"");
		InvalidateRect(badge, NULL, FALSE);
	}
	item = GetDlgItem(dialog, IDC_PERSONA_LABEL);
	SendMessageA(item, OD_SETTEXTW, 0, (LPARAM)L"");
	WideWstring unknown(StringTable::LoadString("GUI:UnknownStats", NULL, "D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x37c));
	item = GetDlgItem(dialog, IDC_PERSONA_WINS);
	SendMessageA(item, OD_SETTEXTW, 0, (LPARAM)unknown.text());
	item = GetDlgItem(dialog, IDC_PERSONA_LOSSES);
	SendMessageA(item, OD_SETTEXTW, 0, (LPARAM)unknown.text());
	item = GetDlgItem(dialog, IDC_PERSONA_DISCONNECTS);
	SendMessageA(item, OD_SETTEXTW, 0, (LPARAM)unknown.text());
	item = GetDlgItem(dialog, IDC_PERSONA_RANK);
	SendMessageA(item, OD_SETTEXTW, 0, (LPARAM)unknown.text());
	item = GetDlgItem(dialog, IDC_PERSONA_POINTS);
	SendMessageA(item, OD_SETTEXTW, 0, (LPARAM)unknown.text());
}

WideWstring __fastcall Wstring_To_Wide(Wstring const & text);
WideWstring __fastcall WideWstring_FromInt(int value);

static inline void Profile_Text(HWND dialog, int id, WideWstring const & text)
{
	HWND item = GetDlgItem(dialog, id);
	SendMessageA(item, OD_SETTEXTW, 0, (LPARAM)text.text());
}

static inline void Profile_Text(HWND dialog, int id, wchar_t const * text)
{
	HWND item = GetDlgItem(dialog, id);
	SendMessageA(item, OD_SETTEXTW, 0, (LPARAM)text);
}
// FUNCTION: GAMEMD 0x0077A9F0
void PlayerProfile::PopulateDialog(HWND dialog, Wstring const * name, bool update)
{
	if (update) {
		HWND item = GetDlgItem(dialog, IDC_NICKNAME);
		bool wide = SendMessageA(item, OD_ISTEXTW, 0, 0) != 0;
		if (name->length() != 0 && !wide) {
			int selected = SendMessageA(item, OD_COMBOFINDSTRINGEXACT, -1, (LPARAM)name->text());
			SendMessageA(item, CB_SETCURSEL, selected, 0);
			if (selected == -1) {
				SendMessageA(item, OD_SETTEXT, 0, (LPARAM)name->text());
			}
		} else {
			WideWstring nickname = Wstring_To_Wide(*name);
			int selected = -1;
			if (name->length() > 0) {
				selected = SendMessageA(item, OD_COMBOFINDSTRINGEXACTW, -1, (LPARAM)nickname.text());
			}
			if (selected == -1) {
				nickname = StringTable::LoadString(
					"GUI:Default", NULL,
					"D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x399);
				selected = SendMessageA(item, OD_COMBOFINDSTRINGEXACTW, -1, (LPARAM)nickname.text());
			}
			SendMessageA(item, CB_SETCURSEL, selected, 0);
			if (selected == -1) {
				SendMessageA(item, OD_SETTEXTW, 0, (LPARAM)nickname.text());
			}
		}
	}

	HWND item = GetDlgItem(dialog, IDC_PERSONA_SERVER);
	int selected = SendMessageA(item, OD_COMBOFINDSTRINGEXACT, -1, (LPARAM)Name.text());
	SendMessageA(item, CB_SETCURSEL, selected, 0);

	item = GetDlgItem(dialog, IDC_PERSONA_LOCALE);
	if (item) {
		int count = SendMessageA(item, CB_GETCOUNT, 0, 0);
		for (int i = 0; i < count; i++) {
			LRESULT data = SendMessageA(item, CB_GETITEMDATA, i, 0);
			if (data == Locale) {
				SendMessageA(item, CB_SETCURSEL, i, 0);
				break;
			}
		}
	}

	item = GetDlgItem(dialog, IDC_PERSONA_COUNTRY);
	if (item) {
		int count = SendMessageA(item, CB_GETCOUNT, 0, 0);
		for (int i = 0; i < count; i++) {
			LRESULT data = SendMessageA(item, CB_GETITEMDATA, i, 0);
			if (data == Country) {
				SendMessageA(item, CB_SETCURSEL, i, 0);
				break;
			}
		}
	}

	item = GetDlgItem(dialog, IDC_PERSONA_COLOR);
	if (item) {
		int count = SendMessageA(item, CB_GETCOUNT, 0, 0);
		for (int i = 0; i < count; i++) {
			LRESULT data = SendMessageA(item, CB_GETITEMDATA, i, 0);
			if (data == Color) {
				SendMessageA(item, CB_SETCURSEL, i, 0);
				break;
			}
		}
	}

	item = GetDlgItem(dialog, IDC_PERSONA_MATCHRES);
	if (item) {
		SendMessageA(item, BM_SETCHECK, MatchByRes, 0);
	}

	WideWstring unknown(StringTable::LoadString(
		"GUI:UnknownStats", NULL,
		"D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x3DB));

	Profile_Text(dialog, IDC_PERSONA_RANK,
		Rung == -1 ? unknown : WideWstring_FromInt(Rung));
	Profile_Text(dialog, IDC_PERSONA_POINTS,
		Points == -1 ? unknown : WideWstring_FromInt(Points));
	Profile_Text(dialog, IDC_PERSONA_WINS,
		Wins == -1 ? unknown : WideWstring_FromInt(Wins));
	Profile_Text(dialog, IDC_PERSONA_LOSSES,
		Losses == -1 ? unknown : WideWstring_FromInt(Losses));
	Profile_Text(dialog, IDC_PERSONA_DISCONNECTS,
		Disconnects == -1 ? unknown : WideWstring_FromInt(Disconnects));

	if (name->length() > 0) {
		WideWstring label(StringTable::LoadString(
			"GUI:UserProfileLabel", NULL,
			"D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x3E3));
		wchar_t * title = new wchar_t[label.length() + name->length() + 1];
		swprintf(title, label.get(), name->text());
		Profile_Text(dialog, IDC_PERSONA_LABEL, title);
		delete [] title;
	} else {
		Profile_Text(dialog, IDC_PERSONA_LABEL, L"");
	}

	wchar_t * text = new wchar_t[
		UpdateDate.length() + UpdateTime.length() +
		wcslen(StringTable::LoadString(
			"GUI:WelcomeUpdate", NULL,
			"D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x3ED))];

	if (text && UpdateDate.length() > 0 && UpdateTime.length() > 0) {
		swprintf(text, StringTable::LoadString(
			"GUI:WelcomeUpdate", NULL,
			"D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x3EF),
			UpdateDate.str, UpdateTime.str);
		item = GetDlgItem(dialog, IDC_PERSONA_UPDATED);
		SendMessageA(item, OD_SETTEXTW, 0, (LPARAM)text);
		goto update_done;
	}

	{
		wchar_t const * blank = StringTable::LoadString(
			"GUI:Blank", NULL,
			"D:\\ra2mdpost\\WOLPersonaInformation.cpp", 0x3F2);
		item = GetDlgItem(dialog, IDC_PERSONA_UPDATED);
		SendMessageA(item, OD_SETTEXTW, 0, (LPARAM)blank);
	}

update_done:
	if (text) {
		delete [] text;
	}
}

// SYNTHETIC: GAMEMD 0x0077B030
// ??_GPlayerProfile@@UAEPAXI@Z


