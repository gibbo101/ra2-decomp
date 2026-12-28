// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "house.h"
#include "geometry.h"
#include "rect.h"
#include "scenario.h"
#include "theme.h"
#include "voc.h"
#include "audioctl.h"
#include "rules.h"
#include "_rules.h"

#include <math.h>
#include <wchar.h>
#include <windows.h>
#undef LoadString
#include <stddef.h>
#include "stringtable.h"
#include "ownrdraw.h"
#include "resources/resource_ids.h"
#include "audattr.h"

// SYNTHETIC: GAMEMD 0x006C8C60 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x006C8C80 SYMBOL
// _$E6
// SYNTHETIC: GAMEMD 0x006C8CB0 SYMBOL
// _$E9
// SYNTHETIC: GAMEMD 0x006C8CD0 SYMBOL
// _$E12
// SYNTHETIC: GAMEMD 0x006C8CF0 SYMBOL
// _$E15
// SYNTHETIC: GAMEMD 0x006C8D10 SYMBOL
// _$E18
// SYNTHETIC: GAMEMD 0x006C8D30 SYMBOL
// _$E21
// SYNTHETIC: GAMEMD 0x006C8D50 SYMBOL
// _$E24
// SYNTHETIC: GAMEMD 0x006C8D90 SYMBOL
// _$E27
// SYNTHETIC: GAMEMD 0x006C8DC0 SYMBOL
// _$E30
// SYNTHETIC: GAMEMD 0x006C8DF0 SYMBOL
// _$E33
// SYNTHETIC: GAMEMD 0x006C8E20 SYMBOL
// _$E36
// SYNTHETIC: GAMEMD 0x006C8E30 SYMBOL
// _$E39


class Surface;
extern int VideoModeWidth;
extern int VideoModeHeight;

extern Surface * HiddenSurface;
void __fastcall Update_Visible_Surface(bool flip_mouse, Surface *surface, Rect *rect);
void __fastcall Load_Side_Score_Screen_Art(int side);
void Free_Side_Score_Screen_Art(void);
void __fastcall Draw_Side_Score_Screen(Surface * surface, Rect const * rect);
int __fastcall Dialog_Box(int resource, DLGPROC proc, bool focus);
int CALLBACK Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
namespace OwnerDraw { int __fastcall Default_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam); }

// SYNTHETIC: GAMEMD 0x006C8E50 SYMBOL
// _$E42

class STLScoreScreen
{
	public:
		STLScoreScreen(void);
		void Present(void);
};

// FUNCTION: GAMEMD 0x006C8E70
STLScoreScreen::STLScoreScreen(void)
{
}

// FUNCTION: GAMEMD 0x006C8E80
void STLScoreScreen::Present(void)
{
	Load_Side_Score_Screen_Art(Scen->PlayerSideIndex);
	Rect rect(0, 0, VideoModeWidth, VideoModeHeight);
	Draw_Side_Score_Screen(HiddenSurface, &rect);
	Update_Visible_Surface(true, HiddenSurface, false);
	Dialog_Box(IDD_SINGLE_PLAYER_SCORE, Score_Dialog_Proc, false);
	Draw_Side_Score_Screen(HiddenSurface, &rect);
	Update_Visible_Surface(true, HiddenSurface, false);
	Free_Side_Score_Screen_Art();
}

// FUNCTION: GAMEMD 0x006C8F10
void __fastcall Set_Mission_Score_Time(HWND dialog, int id, int seconds)
{
	wchar_t text[32];
	int minutes = seconds / 60;
	int hours = minutes / 60;
	swprintf(text, L"%02d:%02d:%02d", hours, minutes - hours * 60, seconds - minutes * 60);
	HWND item = GetDlgItem(dialog, id);
	SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
}

// FUNCTION: GAMEMD 0x006C8FA0
void __fastcall Set_Mission_Score_Number(HWND dialog, int id, int value)
{
	wchar_t text[32];
	swprintf(text, L"%d", value);
	HWND item = GetDlgItem(dialog, id);
	SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
}

AudioController SinglePlayerScoreScreenSound;
int SinglePlayerScoreScreenSoundReady;

// FUNCTION: GAMEMD 0x006C8FF0
int CALLBACK Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int handled = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (handled) {
		return handled;
	}
	int * result = (int *)GetWindowLong(window, DWL_USER);
	switch (message) {
	case WM_COMMAND:
		if (LOWORD(wparam) == IDC_SCORE_CONTINUE) {
			*result = 1;
			SinglePlayerScoreScreenSound.End();
			return 0;
		}
		break;
	case WM_DESTROY:
		if (SinglePlayerScoreScreenSoundReady) {
			SinglePlayerScoreScreenSound.End();
			SinglePlayerScoreScreenSound.ReleaseSound();
			SinglePlayerScoreScreenSoundReady = 0;
			return 0;
		}
		break;
	case OD_SUBCLASSED:
	{
		SinglePlayerScoreScreenSound.Init();
		SinglePlayerScoreScreenSoundReady = true;
		int par = 0;
		if (Scen->Difficulty == DIFF_EASY) {
			par = Scen->ParTimeEasy;
		} else if (Scen->Difficulty == DIFF_NORMAL) {
			par = Scen->ParTimeMedium;
		} else if (Scen->Difficulty == DIFF_HARD) {
			par = Scen->ParTimeDifficult;
		}
		Set_Mission_Score_Time(window, IDC_SCORE_PAR_TIME, par / TIMER_SECOND);
		int elapsed = Scen->ElapsedTimer.Value();
		Set_Mission_Score_Time(window, IDC_SCORE_YOUR_TIME, elapsed / TIMER_SECOND);
		char * title;
		char * message_text;
		if (elapsed / TIMER_SECOND <= par / TIMER_SECOND) {
			title = Scen->UnderParTitle;
			message_text = Scen->UnderParMessage;
		} else {
			title = Scen->OverParTitle;
			message_text = Scen->OverParMessage;
		}
		wchar_t const * a = StringTable::LoadString(title, NULL, "D:\\ra2mdpost\\stlscore.cpp", 0x8a);
		wchar_t const * b = StringTable::LoadString(message_text, NULL, "D:\\ra2mdpost\\stlscore.cpp", 0x8b);
		HWND item = GetDlgItem(window, IDC_SCORE_TITLE);
		SendMessage(item, OD_SETTEXTW, 0, (LPARAM)a);
		item = GetDlgItem(window, IDC_SCORE_MESSAGE);
		SendMessage(item, OD_SETTEXTW, 0, (LPARAM)b);
		int total = 0;
		int count = Houses.Count();
		for (int i = 0; i < count; i++) {
			HouseClass * house = Houses[i];
			if (house->IsPlayerControl) {
				total += house->DestroyedAircraft.Get_Unit_Total();
				total += house->DestroyedInfantry.Get_Unit_Total();
				total += house->DestroyedUnits.Get_Unit_Total();
				total += house->DestroyedBuildings.Get_Unit_Total();
			}
		}
		item = GetDlgItem(window, IDC_SCORE_MOVIE);
		PostMessage(item, OD_SETFRAMENOTIFY, 0, (LPARAM)window);
		Set_Mission_Score_Number(window, IDC_SCORE_HEADS_TAKEN, total);
		Theme.Play_Song(Theme.From_Name("SCORE"));
		return 0;
	}
	case OD_FRAMENOTIFY:
		if (wparam == 0) {
			SendDlgItemMessage(window, IDC_SCORE_MOVIE, OD_SETFRAME, wparam, 0x1d);
		}
		break;
	case OD_MOVEINDONE:
		SinglePlayerScoreScreenSound.Stop();
		SinglePlayerScoreScreenSound.SetEvent((AudioEvent *)VocClass::PlayGlobal(Rule->ScoreAnimSound, 1.0f, AUDIO_PAN_CENTER), NULL);
		SendDlgItemMessage(window, IDC_SCORE_MOVIE, OD_STARTANIM, 0, 0);
		break;
	}
	return 0;
}
