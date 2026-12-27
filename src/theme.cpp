// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "geometry.h"
#include "theme.h"
#include "ccfile.h"
#include "ccini.h"
#include "ccrand.h"
#include "dbgprint.h"
#include "dsaudio.h"
#include "globals.h"
#include "goptions.h"
#include "houstype.h"
#include "incdec.h"
#include "session.h"
#include "house.h"
#include "scenario.h"
#include "vector.h"
#include "audsrc.h"
#include "audplay.h"
#include <string.h>
#include <stdlib.h>

// SYNTHETIC: GAMEMD 0x00720230 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00720260 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00720280 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x007202A0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x007202C0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x007202E0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x00720300 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00720340 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00720370 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x007203A0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x007203D0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x007203E0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x00720400 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x00720420 SYMBOL
// _$E54


extern int AudioDeviceAvailable(void);
extern AudioDevice * AudioGetDevice(void);
#include "cd.h"
extern void __cdecl DebugString(char const * format, ...);
char ThemeAudioPath[_MAX_FNAME + _MAX_EXT];
extern bool Debug_Quiet;
extern AudioAttribs * AudioScoreAttribs;
extern AudioAttribs * AudioFadeAttribs;

// FUNCTION: GAMEMD 0x00720440
ThemeControl::ThemeControl(void) :
	Scenario(0),
	Duration(0),
	Normal(true),
	Repeat(false),
	Available(false),
	Owner(-1)
{
	Name[0] = '\0';
	Sound[0] = '\0';
	UIName[0] = L'\0';
}

// FUNCTION: GAMEMD 0x00720480
bool ThemeControl::Fill_In(CCINIClass & ini)
{
	ini.Reset();
	if (ini.Is_Present(Name)) {
		ini.Get_String(Name, "Sound", "", Sound, sizeof(Sound));
		char * ptr = Sound;
		while (*ptr == '$' || *ptr == '#') {
			ptr++;
		}
		strcpy(Sound, ptr);
		Scenario = ini.Get_Int(Name, "Scenario", Scenario);
		Normal = ini.Get_Bool(Name, "Normal", Normal);
		Repeat = ini.Get_Bool(Name, "Repeat", Repeat);
		Owner = ini.Get_Side(Name, "Side", (SideType)Owner);
		if (Normal) {
			ini.ReadStringtableEntry(Name, "Name", UIName, ARRAY_SIZE(UIName));
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00720590
void ThemeClass::Init_Themes(CCINIClass & ini)
{
	ThemeControl *ctrl;
	int count = ini.Entry_Count("Themes");
	for (int i = 0; i < count; i++) {
		char name[32];
		if (ini.Get_String("Themes", ini.Get_Entry("Themes", i), "", name, sizeof(name))) {

			ThemeType theme = From_Name(name);
			if (theme == THEME_NONE) {
				ctrl = new ThemeControl;
				strcpy(ctrl->Name, name);
				Themes.Add(ctrl);
			} else {
				ctrl = Themes[theme];
			}

			ctrl->Fill_In(ini);
		}
	}

	if (AudioGetDevice()) {
		Stream = AudioStreamerCreate(AudioGetDevice(), 20000);
		if (Stream) {
			AudioStreamerSetName(Stream, "Music Stream");
			AudioStreamerSetAttribs(Stream, AudioScoreAttribs);
			AudioStreamerSetFadeAttribs(Stream, AudioFadeAttribs);
		}
	}
}

// FUNCTION: GAMEMD 0x00720770
void ThemeClass::Free_Themes(void)
{
	while (Themes.Count() > 0) {
		delete Themes[0];
		Themes.Delete_Index(0);
	}
	if (Stream) {
		AudioStreamerFadeOut(Stream);
		AudioStreamerWaitForFade(Stream);
		AudioStreamerStop(Stream);
		AudioStreamerDestroy(Stream);
		Stream = NULL;
	}
}

// FUNCTION: GAMEMD 0x007207F0
void ThemeClass::Scan(void)
{
	char name[512];

	if (ScoresPresent && AudioDeviceAvailable() && !Debug_Quiet) {
		for (ThemeType theme = THEME_FIRST; theme < Themes.Count(); theme++) {
			_makepath(name, NULL, NULL, Themes[theme]->Sound, ".WAV");
			CCFileClass file(name);
			Themes[theme]->Available = file.Is_Available();
			if (Themes[theme]->Available) {
				AudioFormat format;
				int length;
				AudioFormatInit(&format);
				file.Open(FileClass::READ);
				if (AudioFormatReadWaveFile(&file, &format, &length)) {
					Themes[theme]->Duration = (int)(AudioFormatTime(&format, length) / 1000);
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00720940
char const * ThemeClass::Base_Name(ThemeType theme) const
{
	if ((unsigned)theme < (unsigned)Themes.Count()) {
		return(Themes[theme]->Name);
	}
	return("No theme");
}

// FUNCTION: GAMEMD 0x00720960
ThemeClass::ThemeClass(void) :
	Current(-1),
	Score(THEME_NONE),
	Pending(THEME_NONE),
	Volume(255),
	IsRepeat(false),
	IsFading(false),
	IsShuffle(false),
	Stream(NULL)
{
}

// FUNCTION: GAMEMD 0x007209B0
wchar_t const * ThemeClass::Full_Name(ThemeType theme) const
{
	if ((unsigned)theme < (unsigned)Themes.Count()) {
		return(Themes[theme]->UIName);
	}
	return(NULL);
}

// FUNCTION: GAMEMD 0x007209D0
void ThemeClass::AI(void)
{
	if (AudioDeviceAvailable() && !Debug_Quiet) {
		if (ScoresPresent && Volume > 0 && !Still_Playing()) {
			if (Pending != THEME_NONE && Pending != THEME_QUIET && !ScenarioInit) {
				if (Pending == THEME_PICK_ANOTHER) {
					Pending = Next_Song(Score);
					DebugString("Theme::AI(Next song = %d)\n", Pending);
				}
				Play_Song(Pending);
				Pending = THEME_PICK_ANOTHER;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00720A80
ThemeType ThemeClass::Next_Song(ThemeType theme) const
{
	int i;

	if (theme > THEME_NONE && (!Themes[theme]->Repeat && !IsRepeat) || theme < THEME_FIRST) {
		if (IsShuffle == true) {
			ThemeType newtheme;
			i = 0;
			do {
				newtheme = (ThemeType)NonCriticalRandomNumber(THEME_FIRST, Themes.Count() - 1);
				i++;
			} while (i < 1000 && (newtheme == theme || !Is_Allowed(newtheme)));
			if (i == 1000) {
				newtheme = THEME_FIRST;
			}
			return(newtheme);

		} else {
			i = Themes.Count();
			i++;
			do {
				theme = ThemeType(theme + 1);
				if (theme >= Themes.Count()) {
					theme = THEME_FIRST;
				}
				i--;
				if (i == 0) {
					return(THEME_FIRST);
				}
			} while (!Is_Allowed(theme));
		}
	}
	return(theme);
}

// FUNCTION: GAMEMD 0x00720B20
void ThemeClass::Queue_Song(ThemeType theme)
{
	if (!ScoresPresent) return;
	if (!AudioDeviceAvailable() || Debug_Quiet) return;

	Pending = theme;
	if (theme == THEME_NONE || theme == THEME_PICK_ANOTHER || theme == Score) return;

	DebugString("Theme::QueueSong(%d)\n", theme);
	if (Still_Playing() == true) {
		if (Stream) AudioStreamerFadeOut(Stream);
		IsFading = true;
	}
}

// FUNCTION: GAMEMD 0x00720BB0
int ThemeClass::Play_Song(ThemeType theme)
{
	if (ScoresPresent && AudioDeviceAvailable() && !Debug_Quiet) {
		if (Still_Playing() && Score == theme) return(Current);
		Stop(false);
		IsFading = false;
		if (theme != THEME_NONE && theme != THEME_QUIET) {
			if (theme > THEME_NONE && Volume > 0) {
				Score = theme;
				int cd = CD::Is_Override_Swap() ? 0 : CD::Get_Current_Disk(0);
				if (Stream && cd > DISK_ANY) {
					AudioStreamerPlayWAV(Stream, Theme_File_Name(theme), true);
					Current = theme;
				} else {
					Current = THEME_NONE;
					if (Stream && cd <= DISK_ANY && Pending == THEME_NONE) {
						Theme.Queue_Song(theme);
					}
				}
				DebugString("Theme::PlaySong(%d) - %s\n", Score, IsRepeat == true || Themes[theme]->Repeat == true ? "Repeating" : "Playing");
				if (IsRepeat == true || Themes[theme]->Repeat == true) {
					Pending = theme;
				}
			} else {
				Pending = theme;
			}
		}
	}
	return(Current);
}

// FUNCTION: GAMEMD 0x00720E10
char const * ThemeClass::Theme_File_Name(ThemeType theme)
{
	if ((unsigned)theme < (unsigned)Themes.Count()) {
		_makepath(ThemeAudioPath, NULL, NULL, Themes[theme]->Sound, ".WAV");
		return(ThemeAudioPath);
	}
	return("");
}

// FUNCTION: GAMEMD 0x00720E50
int ThemeClass::Track_Length(ThemeType theme) const
{
	if ((unsigned)theme < (unsigned)Themes.Count()) {
		return (int)Themes[theme]->Duration;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x00720E80
void ThemeClass::Fade_Stream(void)
{
	if (Stream) AudioStreamerFadeOut(Stream);
	IsFading = true;
}

// FUNCTION: GAMEMD 0x00720EA0
void ThemeClass::Stop(bool fade)
{
	if (ScoresPresent && AudioDeviceAvailable() && !Debug_Quiet && Current != THEME_NONE) {
		if (fade && Still_Playing() == true) {
			DebugString("Theme::Stop(%d) - Fading\n", Score);
			if (Stream) AudioStreamerFadeOut(Stream);
			IsFading = true;
		} else {
			DebugString("Theme::Stop(%d)\n", Score);
			if (Stream) AudioStreamerStop(Stream);
		}
		Current = -1;
		Score = THEME_NONE;
		Pending = THEME_NONE;
	}
}

// FUNCTION: GAMEMD 0x00720F70
void ThemeClass::Suspend(void)
{
	if (ScoresPresent && AudioDeviceAvailable() && !Debug_Quiet && Current != THEME_NONE) {
		DebugString("Theme::Suspend(%d)\n", Score);
		if (Stream) AudioStreamerStop(Stream);
		Current = -1;
		Pending = Score;
		Score = THEME_NONE;
	}
}

// FUNCTION: GAMEMD 0x00720FD0
bool ThemeClass::Still_Playing(void) const
{
	if (Stream) {
		if (IsFading && !AudioStreamerIsFading(Stream)) {
			AudioStreamerStop(Stream);
		}
		return(AudioStreamerIsPlaying(Stream) != 0);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00721010
long ThemeClass::Save(IStream * stream)
{
	long hr = stream->Write(&Score, sizeof(Score), NULL);
	if (SUCCEEDED(hr)) {
		hr = stream->Write(&Pending, sizeof(Pending), NULL);
	}
	return hr;
}

// FUNCTION: GAMEMD 0x00721040
long ThemeClass::Load(IStream * stream)
{
	int score;
	int pending;
	long hr = stream->Read(&score, sizeof(score), NULL);
	if (SUCCEEDED(hr)) {
		hr = stream->Read(&pending, sizeof(pending), NULL);
		if (SUCCEEDED(hr) && Options.InGameMusic) {
			Theme.Play_Song((ThemeType)score);
			Theme.Queue_Song((ThemeType)pending);
		}
	}
	return hr;
}

// FUNCTION: GAMEMD 0x00721140
bool ThemeClass::Is_Allowed(ThemeType index) const
{
	if (index == THEME_QUIET || index == THEME_PICK_ANOTHER) return true;
	if ((unsigned)index >= (unsigned)Themes.Count()) return false;
	if (!Themes[index]->Available) return false;
	if (!Themes[index]->Normal) return false;
	if (PlayerPtr != NULL && Themes[index]->Owner != SIDE_NONE && PlayerPtr->Class->Side != Themes[index]->Owner) return false;
	if (Session.Type == GAME_NORMAL && Scen->Scenario < Themes[index]->Scenario) return false;
	return true;
}

// FUNCTION: GAMEMD 0x007211E0
bool ThemeClass::IsNormal(ThemeType index) const
{
	if (index != THEME_QUIET && index != THEME_PICK_ANOTHER && (unsigned)index < (unsigned)Themes.Count()) {
		if (Themes[index]->Normal) return true;
		return false;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00721210
ThemeType ThemeClass::From_Name(char const * name) const
{
	if (name && strlen(name) > 0) {
		ThemeType theme;
		for (theme = THEME_FIRST; theme < Themes.Count(); theme = ThemeType(theme + 1)) {
			if (stricmp(Themes[theme]->Name, name) == 0) {
				return(theme);
			}
		}
	}
	return(THEME_NONE);
}

// FUNCTION: GAMEMD 0x00721270
char const * ThemeClass::INI_Name(ThemeType index) const
{
	if (index >= 0 && index < Themes.Count()) {
		return Themes[index]->Name;
	}
	return "none";
}

// FUNCTION: GAMEMD 0x00721290
void ThemeClass::Set_Volume(int volume)
{
	Volume = MIN(volume, 255);
}

// TEMPLATE: GAMEMD 0x007212B0
// ?Clear@?$DynamicVectorClass@PAUThemeControl@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x007212E0
// ?ID@?$DynamicVectorClass@PAUThemeControl@@@@UAEHPBQAUThemeControl@@@Z

// TEMPLATE: GAMEMD 0x00721300
// ?Resize@?$DynamicVectorClass@PAUThemeControl@@@@UAE_NHPBQAUThemeControl@@@Z

// TEMPLATE: GAMEMD 0x007213B0
// ?ID@?$DynamicVectorClass@PAUThemeControl@@@@UAEHABQAUThemeControl@@@Z

// SYNTHETIC: GAMEMD 0x007213E0
// ??_G?$DynamicVectorClass@PAUThemeControl@@@@UAEPAXI@Z

