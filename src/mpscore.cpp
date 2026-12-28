// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "rect.h"
#include "geometry.h"
#include "house.h"
#include "houstype.h"
#include "random.h"
#include "scenario.h"
#include "session.h"

#include <math.h>
#include <wchar.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#undef LoadString
#include <stddef.h>
#include "stringtable.h"
#include "ownrdraw.h"
#include "resources/resource_ids.h"

// SYNTHETIC: GAMEMD 0x005C94F0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x005C9510 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x005C9540 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x005C9560 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x005C9580 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x005C95A0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x005C95C0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x005C95E0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x005C9620 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x005C9650 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x005C9680 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x005C96B0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x005C96C0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x005C96E0 SYMBOL
// _$E41

class Surface;
extern int VideoModeWidth;
extern int VideoModeHeight;

extern Surface * HiddenSurface;
void __fastcall Load_Multiplayer_Score_Screen_Art(int side);
void Free_Multiplayer_Score_Screen_Art(void);
void __fastcall Draw_Multiplayer_Score_Screen(Surface * surface, Rect const * rect);
void __fastcall Update_Visible_Surface(bool flip_mouse, Surface *surface, Rect *rect);
int __fastcall Dialog_Box(int resource, DLGPROC proc, bool focus);
int CALLBACK MPScore_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

MPlayerScoreType * SortedScores[MAX_PLAYERS];
int DAT_00ABF9F4;
int DAT_00ABF9F8 = 0;

class MPScoreScreen
{
	public:
		MPScoreScreen(void);
		void Present(void);
};

// FUNCTION: GAMEMD 0x005C9700
MPScoreScreen::MPScoreScreen(void)
{
	DAT_00ABF9F8 = DAT_00ABF9F4 = 0;
	for (int i = 0; i < ARRAY_SIZE(SortedScores); i++) {
		SortedScores[i] = NULL;
	}
}

// FUNCTION: GAMEMD 0x005C9720
void MPScoreScreen::Present(void)
{
	Load_Multiplayer_Score_Screen_Art(Scen->PlayerSideIndex);
	Rect rect(0, 0, VideoModeWidth, VideoModeHeight);
	Draw_Multiplayer_Score_Screen(HiddenSurface, &rect);
	Update_Visible_Surface(true, HiddenSurface, false);
	Dialog_Box(IDD_MPSCORE, MPScore_Dialog_Proc, false);
	Draw_Multiplayer_Score_Screen(HiddenSurface, &rect);
	Update_Visible_Surface(true, HiddenSurface, false);
	Free_Multiplayer_Score_Screen_Art();
}

// FUNCTION: GAMEMD 0x005C97B0
void __fastcall Format_Time(wchar_t * buffer, int seconds)
{
	if (buffer != NULL) {
		if (seconds / 3600 > 99) {
			seconds = 359999;
		}
		int hours = seconds / 3600;
		seconds -= hours * 3600;
		int minutes = seconds / 60;
		seconds -= minutes * 60;
		swprintf(buffer, StringTable::LoadString("TXT_TIME_FORMAT_HOURS", NULL, "D:\\ra2mdpost\\MPScore.cpp", 0xd9), hours, minutes, seconds);
	}
}

// FUNCTION: GAMEMD 0x005C9850
void __fastcall Set_Dialog_Number(HWND dialog, int id, int value)
{
	wchar_t text[32];
	swprintf(text, L"%d", value);
	HWND item = GetDlgItem(dialog, id);
	SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
}

extern HouseClass * ObserverHouse;
#include "dbgprint.h"

// FUNCTION: GAMEMD 0x005C98A0
void MP_Tally_Scores(void)
{
	Session.NumScores = 0;
	int count = Houses.Count();
	for (int house = 0; house < count; house++) {
		HouseClass * hptr = Houses[house];
		if (!hptr || hptr->Class->IsMultiplayPassive == true || hptr == ObserverHouse) {
			continue;
		}
		int score_index = Session.NumScores++;
		Session.Score[score_index].Wins = 0;
		wcscpy(Session.Score[score_index].Name, hptr->UIName);
		Session.Score[score_index].Lost[0] = 0;
		Session.Score[score_index].Kills[0] = 0;
		Session.Score[score_index].Built[0] = 0;
		Session.Score[score_index].Score[0] = 0;
		Session.Score[score_index].Scheme = hptr->Scheme;
		if (!hptr->IsDefeated) {
			Session.Score[score_index].Wins++;
			Session.Winner = score_index;
		}
		int kills = 0;
		int i;
		for (i = 0; i < ARRAY_SIZE(hptr->UnitsKilled); i++) {
			kills += hptr->UnitsKilled[i];
		}
		for (i = 0; i < ARRAY_SIZE(hptr->BuildingsKilled); i++) {
			kills += hptr->BuildingsKilled[i];
		}
		Session.Score[score_index].Kills[0] = kills;
		Session.Score[score_index].Lost[0] = hptr->UnitsLost + hptr->BuildingsLost;
		int built = hptr->PBQuantity.Total();
		built += hptr->PUQuantity.Total();
		built += hptr->PIQuantity.Total();
		built += hptr->PAQuantity.Total();
		Session.Score[score_index].Built[0] = built;
		if (hptr->PointTotal > 0) {
			Session.Score[score_index].Score[0] += hptr->PointTotal;
		}
		if (!hptr->IsDefeated) {
			int score = Session.Score[score_index].Score[0];
			Session.Score[score_index].Score[0] = score + score / 2 + Scen->RandomNumber(score / 2, score);
		}
		DebugString("%hs: %s\n Scheme: %d\n Lost = %d\n Kills = %d\n Built = %d\n Score = %d\n",
			Session.Score[score_index].Name,
			Session.Score[score_index].Wins > 0 ? "Winner" : "Loser",
			Session.Score[score_index].Scheme,
			Session.Score[score_index].Lost[0],
			Session.Score[score_index].Kills[0],
			Session.Score[score_index].Built[0],
			Session.Score[score_index].Score[0]);
	}
}

int __cdecl Sort_Scores(void const * a, void const * b);

// FUNCTION: GAMEMD 0x005C9AA0
void MP_Score_Sort(void)
{
	int count = Session.NumScores;
	for (int i = 0; i < count; i++) {
		SortedScores[i] = &Session.Score[i];
	}
	if (count > 1) {
		qsort(SortedScores, count, sizeof(SortedScores[0]), Sort_Scores);
	}
}

// FUNCTION: GAMEMD 0x005C9AE0
int __cdecl Sort_Scores(void const * a, void const * b)
{
	MPlayerScoreType * first = *(MPlayerScoreType * const *)a;
	MPlayerScoreType * second = *(MPlayerScoreType * const *)b;
	if (first->Score[0] == second->Score[0]) {
		return 0;
	}
	return first->Score[0] > second->Score[0] ? -1 : 1;
}

#include "theme.h"
#include "scheme.h"

namespace OwnerDraw {
	int __fastcall Default_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
}
#include "windlg.h"
extern int WestwoodOnline_GameID;
extern Surface * AlternateSurface;
void __fastcall Set_Control_Image(HWND item, Surface * surface);
void __fastcall Inset_Rect(Rect * rect, int dx, int dy);
void __fastcall ODFillRectTrans(Rect * rect, Surface * surface, unsigned short color, int alpha);
Surface * __fastcall Get_MP_Score_Bar(int index);

static int MPScoreControls[MAX_MULTI_NAMES][5] = {
	{ IDC_PLAYER1, IDC_MPSCORE_KILLS1, IDC_MPSCORE_LOST1, IDC_MPSCORE_BUILT1, IDC_MPSCORE_SCORE1 },
	{ IDC_PLAYER2, IDC_MPSCORE_KILLS2, IDC_MPSCORE_LOST2, IDC_MPSCORE_BUILT2, IDC_MPSCORE_SCORE2 },
	{ IDC_PLAYER3, IDC_MPSCORE_KILLS3, IDC_MPSCORE_LOST3, IDC_MPSCORE_BUILT3, IDC_MPSCORE_SCORE3 },
	{ IDC_PLAYER4, IDC_MPSCORE_KILLS4, IDC_MPSCORE_LOST4, IDC_MPSCORE_BUILT4, IDC_MPSCORE_SCORE4 },
	{ IDC_PLAYER5, IDC_MPSCORE_KILLS5, IDC_MPSCORE_LOST5, IDC_MPSCORE_BUILT5, IDC_MPSCORE_SCORE5 },
	{ IDC_PLAYER6, IDC_MPSCORE_KILLS6, IDC_MPSCORE_LOST6, IDC_MPSCORE_BUILT6, IDC_MPSCORE_SCORE6 },
	{ IDC_PLAYER7, IDC_MPSCORE_KILLS7, IDC_MPSCORE_LOST7, IDC_MPSCORE_BUILT7, IDC_MPSCORE_SCORE7 },
	{ IDC_PLAYER8, IDC_MPSCORE_KILLS8, IDC_MPSCORE_LOST8, IDC_MPSCORE_BUILT8, IDC_MPSCORE_SCORE8 },
};
static int MPScoreHeaderIDs[2] = { IDC_MPSCORE_GAME_BAR, IDC_MPSCORE_LABEL_BAR };
static int MPScorePlayerBarIDs[MAX_PLAYERS] = { IDC_MPSCORE_BAR1, IDC_MPSCORE_BAR2, IDC_MPSCORE_BAR3, IDC_MPSCORE_BAR4, IDC_MPSCORE_BAR5, IDC_MPSCORE_BAR6, IDC_MPSCORE_BAR7, IDC_MPSCORE_BAR8 };

// FUNCTION: GAMEMD 0x005C9B10
int CALLBACK MPScore_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	wchar_t text[32];
	RECT first;
	RECT last;
	HWND item;
	int i;
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc != 0) {
		return rc;
	}
	int * result = (int *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case OD_SUBCLASSED:
			Theme.Play_Song(Theme.From_Name("SCORE"));
			if (Session.Type == GAME_INTERNET) {
				swprintf(text, StringTable::LoadString("TXT_GAME", NULL, "D:\\ra2mdpost\\MPScore.cpp", 0x174), WestwoodOnline_GameID);
			} else {
				swprintf(text, StringTable::LoadString("TXT_GAME", NULL, "D:\\ra2mdpost\\MPScore.cpp", 0x176), Session.GamesPlayed);
			}
			{
				wchar_t const * title;
				if (Session.Type == GAME_SKIRMISH) {
					title = StringTable::LoadString("GUI:SkirmishScore", NULL, "D:\\ra2mdpost\\MPScore.cpp", 0x17a);
				} else {
					title = StringTable::LoadString("GUI:MultiplayerScore", NULL, "D:\\ra2mdpost\\MPScore.cpp", 0x17c);
				}
				item = GetDlgItem(window, IDC_DIALOG_TITLE);
				SendMessage(item, OD_SETTEXTW, 0, (LPARAM)title);
			}
			item = GetDlgItem(window, IDC_MPSCORE_GAME);
			SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
			Format_Time(text, Scen->ElapsedTimer.Value() / TIMER_SECOND);
			item = GetDlgItem(window, IDC_MPSCORE_TIME);
			SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
			MP_Tally_Scores();
			for (i = 0; i < Session.NumScores; i++) {
				SortedScores[i] = &Session.Score[i];
			}
			if (Session.NumScores > 1) {
				qsort(SortedScores, Session.NumScores, sizeof(SortedScores[0]), Sort_Scores);
			}
			for (i = 0; i < ARRAY_SIZE(MPScoreHeaderIDs); i++) {
				int header = MPScoreHeaderIDs[i];
				item = GetDlgItem(window, header);
				Surface * surface = Get_MP_Score_Bar(i);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
			}
			for (i = 0; i < Session.NumScores; i++) {
				ColorScheme * scheme = ColorSchemes[SortedScores[i]->Scheme];
				RGBClass rgb = scheme->HSV;
				COLORREF color = RGB(rgb.Get_Red(), rgb.Get_Green(), rgb.Get_Blue());
				int flag = MPScorePlayerBarIDs[i];
				item = GetDlgItem(window, flag);
				Surface * surface = Get_MP_Score_Bar(i + 2);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				int id = MPScoreControls[i][0];
				wchar_t * name = SortedScores[i]->Name;
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETTEXTW, 0, (LPARAM)name);
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
				id = MPScoreControls[i][1];
				Set_Dialog_Number(window, id, SortedScores[i]->Kills[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
				id = MPScoreControls[i][2];
				Set_Dialog_Number(window, id, SortedScores[i]->Lost[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
				id = MPScoreControls[i][3];
				Set_Dialog_Number(window, id, SortedScores[i]->Built[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
				id = MPScoreControls[i][4];
				Set_Dialog_Number(window, id, SortedScores[i]->Score[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, OD_SETCOLOR, 0, color);
			}
			break;

		case WM_COMMAND:
			if (LOWORD(wparam) == IDC_MPSCORE_OK) {
				*result = 1;
			}
			break;

		case WM_PAINT:
			item = GetDlgItem(window, IDC_MPSCORE_GAME);
			Get_Display_Rect(item, &first);
			int last_id = MPScoreControls[Session.NumScores - 1][4];
			item = GetDlgItem(window, last_id);
			Get_Display_Rect(item, &last);
			Rect rect(first.left, first.top, last.right - first.left, last.bottom - first.top);
			Inset_Rect(&rect, -4, -8);
			ODFillRectTrans(&rect, AlternateSurface, 0, 0x9f);
			break;
	}
	return 0;
}

#include "srfcache.h"
extern char * AlliedScoreBar01PCX;
extern char * AlliedScoreBar02PCX;
extern char * AlliedScoreBar03PCX;
extern char * AlliedScoreBar04PCX;
extern char * AlliedScoreBar05PCX;
extern char * AlliedScoreBar06PCX;
extern char * AlliedScoreBar07PCX;
extern char * AlliedScoreBar08PCX;
extern char * AlliedScoreBar09PCX;
extern char * AlliedScoreBar10PCX;
extern char * SovietScoreBar01PCX;
extern char * SovietScoreBar02PCX;
extern char * SovietScoreBar03PCX;
extern char * SovietScoreBar04PCX;
extern char * SovietScoreBar05PCX;
extern char * SovietScoreBar06PCX;
extern char * SovietScoreBar07PCX;
extern char * SovietScoreBar08PCX;
extern char * SovietScoreBar09PCX;
extern char * SovietScoreBar10PCX;
extern char * YuriScoreBar01PCX;
extern char * YuriScoreBar02PCX;
extern char * YuriScoreBar03PCX;
extern char * YuriScoreBar04PCX;
extern char * YuriScoreBar05PCX;
extern char * YuriScoreBar06PCX;
extern char * YuriScoreBar07PCX;
extern char * YuriScoreBar08PCX;
extern char * YuriScoreBar09PCX;
extern char * YuriScoreBar10PCX;

// FUNCTION: GAMEMD 0x005CA110
Surface * __fastcall Get_MP_Score_Bar(int index)
{
	if (Scen->PlayerSideIndex == SIDE_GDI) {
		if (index == 0) {
			return SurfaceCache.GetSurface(AlliedScoreBar01PCX, NULL);
		}
		if (index == 1) {
			return SurfaceCache.GetSurface(AlliedScoreBar02PCX, NULL);
		}
		if (index == 2) {
			return SurfaceCache.GetSurface(AlliedScoreBar03PCX, NULL);
		}
		if (index == 3) {
			return SurfaceCache.GetSurface(AlliedScoreBar04PCX, NULL);
		}
		if (index == 4) {
			return SurfaceCache.GetSurface(AlliedScoreBar05PCX, NULL);
		}
		if (index == 5) {
			return SurfaceCache.GetSurface(AlliedScoreBar06PCX, NULL);
		}
		if (index == 6) {
			return SurfaceCache.GetSurface(AlliedScoreBar07PCX, NULL);
		}
		if (index == 7) {
			return SurfaceCache.GetSurface(AlliedScoreBar08PCX, NULL);
		}
		if (index == 8) {
			return SurfaceCache.GetSurface(AlliedScoreBar09PCX, NULL);
		}
		if (index == 9) {
			return SurfaceCache.GetSurface(AlliedScoreBar10PCX, NULL);
		}
	} else if (Scen->PlayerSideIndex == SIDE_NOD) {
		if (index == 0) {
			return SurfaceCache.GetSurface(SovietScoreBar01PCX, NULL);
		}
		if (index == 1) {
			return SurfaceCache.GetSurface(SovietScoreBar02PCX, NULL);
		}
		if (index == 2) {
			return SurfaceCache.GetSurface(SovietScoreBar03PCX, NULL);
		}
		if (index == 3) {
			return SurfaceCache.GetSurface(SovietScoreBar04PCX, NULL);
		}
		if (index == 4) {
			return SurfaceCache.GetSurface(SovietScoreBar05PCX, NULL);
		}
		if (index == 5) {
			return SurfaceCache.GetSurface(SovietScoreBar06PCX, NULL);
		}
		if (index == 6) {
			return SurfaceCache.GetSurface(SovietScoreBar07PCX, NULL);
		}
		if (index == 7) {
			return SurfaceCache.GetSurface(SovietScoreBar08PCX, NULL);
		}
		if (index == 8) {
			return SurfaceCache.GetSurface(SovietScoreBar09PCX, NULL);
		}
		if (index == 9) {
			return SurfaceCache.GetSurface(SovietScoreBar10PCX, NULL);
		}
	} else if (Scen->PlayerSideIndex == SIDE_CIVILIAN) {
		if (index == 0) {
			return SurfaceCache.GetSurface(YuriScoreBar01PCX, NULL);
		}
		if (index == 1) {
			return SurfaceCache.GetSurface(YuriScoreBar02PCX, NULL);
		}
		if (index == 2) {
			return SurfaceCache.GetSurface(YuriScoreBar03PCX, NULL);
		}
		if (index == 3) {
			return SurfaceCache.GetSurface(YuriScoreBar04PCX, NULL);
		}
		if (index == 4) {
			return SurfaceCache.GetSurface(YuriScoreBar05PCX, NULL);
		}
		if (index == 5) {
			return SurfaceCache.GetSurface(YuriScoreBar06PCX, NULL);
		}
		if (index == 6) {
			return SurfaceCache.GetSurface(YuriScoreBar07PCX, NULL);
		}
		if (index == 7) {
			return SurfaceCache.GetSurface(YuriScoreBar08PCX, NULL);
		}
		if (index == 8) {
			return SurfaceCache.GetSurface(YuriScoreBar09PCX, NULL);
		}
		if (index == 9) {
			return SurfaceCache.GetSurface(YuriScoreBar10PCX, NULL);
		}
	}
	return NULL;
}
