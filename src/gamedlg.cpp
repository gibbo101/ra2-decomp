// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "_map.h"
#include "geometry.h"
#include "rect.h"

#include "gamedlg.h"

#include "_tooltip.h"
#include "cctooltip.h"
#include "data.h"
#include "dbgprint.h"
#include "dsaudio.h"
#include "globals.h"
#include "init.h"
#include "language\language.h"
#include "ownrdraw.h"
#include "queue.h"
#include "session.h"
#include "techno.h"
#include "special.hh"
#undef LoadString
#include "stringtable.h"

#include <math.h>
#include "resources/resource_ids.h"

namespace fastmath { double __cdecl sqrt(double x); double __cdecl tan(double x); double __cdecl atan(double x); }
extern char const * Game_Speed_Labels[];
extern char const * Scroll_Speed_Labels[];
extern char const * Detail_Level_Labels[];
extern char const * Difficulty_Labels[];

namespace OwnerDraw {
	HWND __fastcall Begin_Dialog(int id, DLGPROC proc, int extra);
	void __fastcall End_Dialog(HWND window);
}

extern CCToolTip * ToolTips;
extern bool SpeedControlEnabled;
extern int AudioDeviceAvailable(void);
extern BOOL CALLBACK Game_Controls_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

// SYNTHETIC: GAMEMD 0x004E1AF0 SYMBOL
// _$E2

// SYNTHETIC: GAMEMD 0x004E1B10 SYMBOL
// _$E9

// SYNTHETIC: GAMEMD 0x004E1B40 SYMBOL
// _$E12

// SYNTHETIC: GAMEMD 0x004E1B60 SYMBOL
// _$E15

// SYNTHETIC: GAMEMD 0x004E1B80 SYMBOL
// _$E18

// SYNTHETIC: GAMEMD 0x004E1BA0 SYMBOL
// _$E21

// SYNTHETIC: GAMEMD 0x004E1BC0 SYMBOL
// _$E24

// SYNTHETIC: GAMEMD 0x004E1BE0 SYMBOL
// _$E27

// SYNTHETIC: GAMEMD 0x004E1C20 SYMBOL
// _$E30

// SYNTHETIC: GAMEMD 0x004E1C50 SYMBOL
// _$E33

// SYNTHETIC: GAMEMD 0x004E1C80 SYMBOL
// _$E36

// SYNTHETIC: GAMEMD 0x004E1CB0 SYMBOL
// _$E39

// SYNTHETIC: GAMEMD 0x004E1CC0 SYMBOL
// _$E42

// SYNTHETIC: GAMEMD 0x004E1CE0 SYMBOL
// _$E45

// FUNCTION: GAMEMD 0x004E1D00
void GameControlsClass::Dialog(void)
{
	int res = -1;

	DebugString("GameControls: GameSpeed = %d, ScrollRate = %d, Detail = %d\n", Options.GameSpeed, Options.ScrollRate, Options.DetailLevel);

	if (GameActive == true) {
		_Dialog = OwnerDraw::Begin_Dialog(IDD_OPT_CTRL_GAME_MP, (DLGPROC)Game_Controls_Dialog_Proc, 0);
	} else {
		_Dialog = OwnerDraw::Begin_Dialog(IDD_OPT_CTRL_GAME_SP, (DLGPROC)Game_Controls_Dialog_Proc, 0);
	}
	if (_Dialog) {
		SetWindowLong(_Dialog, DWL_USER, (LONG)&res);
		OwnerDraw::Display_Dialog(_Dialog);

		while (res == -1) {
			if (OwnerDraw::Dialog_Message_Handler() == true) {
				res = 2;
			}
			if (!GameActive) {
				Title_Screen_Restore();
			}
		}
		if (res == 1) {
			Set();
			Options.Save_Settings();
		}

		OwnerDraw::End_Dialog(_Dialog);
	}

	DebugString("GameControls: GameSpeed = %d, ScrollRate = %d, Detail = %d\n", Options.GameSpeed, Options.ScrollRate, Options.DetailLevel);
}

// FUNCTION: GAMEMD 0x004E1DE0
void GameControlsClass::Set(void)
{
	HWND handle;

	handle = GetDlgItem(_Dialog, IDC_GAME_SPEED_SLIDER);
	if (handle) {
		int gamespeed = (OptionsClass::MAX_SPEED_SETTING - 1) - SendMessage(handle, TBM_GETPOS, 0, 0);
		if (Options.GameSpeed != gamespeed) {
			if (GameActive == true && Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH) {
				OutList.Add(EventClass(PlayerPtr->HeapID, EventClass::GAMESPEED, gamespeed));
			} else {
				Options.GameSpeed = gamespeed;
			}
		}
	}

	handle = GetDlgItem(_Dialog, IDC_SCROLL_SPEED_SLIDER);
	if (handle) {
		Options.ScrollRate = (OptionsClass::MAX_SCROLL_SETTING - 1) - SendMessage(handle, TBM_GETPOS, 0, 0);
	}

	handle = GetDlgItem(_Dialog, IDC_DETAIL_LEVEL_SLIDER);
	if (handle) {
		int detail = SendMessage(handle, TBM_GETPOS, 0, 0);
		if (Options.DetailLevel != detail) {
			Options.DetailLevel = detail;
			Map.Reinit_Cell_Drawers();
		}
	}

	handle = GetDlgItem(_Dialog, IDC_TARGET_LINES);
	if (handle) {
		Options.ActionLines = SendMessage(handle, BM_GETCHECK, 0, 0) == BST_CHECKED;
		TechnoClass::Set_Action_Lines(Options.ActionLines);
	}

	handle = GetDlgItem(_Dialog, IDC_SHOW_HIDDEN);
	if (handle) {
		Options.ShowHidden = SendMessage(handle, BM_GETCHECK, 0, 0) == BST_CHECKED;
	}

	handle = GetDlgItem(_Dialog, IDC_TOOLTIPS);
	if (handle) {
		Options.ToolTips = SendMessage(handle, BM_GETCHECK, 0, 0) == BST_CHECKED;
		if (ToolTips != NULL && GameActive == true) {
			ToolTips->Activate(Options.ToolTips);
		}
	}

	if (GameActive == false) {
		handle = GetDlgItem(_Dialog, IDC_DIFFICULTY_SLIDER);
		if (handle) {
			Options.Difficulty = SendMessage(handle, TBM_GETPOS, 0, 0);
		}
	}
}

// FUNCTION: GAMEMD 0x004E1FE0
BOOL CALLBACK Game_Controls_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	HWND handle;
	HWND Tmp;

	BOOL rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}

	switch (message) {
		case OD_SUBCLASSED:
			handle = GetDlgItem(window, IDC_GAME_SPEED_SLIDER);
			if (Session.Type == GAME_NORMAL && !SpeedControlEnabled) {
				ShowWindow(handle, SW_HIDE);
				Tmp = GetDlgItem(window, IDC_GAME_SPEED_CAPTION);
				ShowWindow(Tmp, SW_HIDE);
				Tmp = GetDlgItem(window, IDC_GAME_SPEED_LABEL);
				ShowWindow(Tmp, SW_HIDE);
			} else if (handle) {
				SendMessage(handle, OD_TRACKNUMBERS, 0, 0);
				SendMessage(handle, TBM_SETRANGE, TRUE, MAKELONG(0, OptionsClass::MAX_SPEED_SETTING - 1));
				SendMessage(handle, TBM_SETPOS, TRUE, (OptionsClass::MAX_SPEED_SETTING - 1) - Options.GameSpeed);
			}

			if (Session.MultiplayerObserver) {
				Tmp = GetDlgItem(window, IDC_GAME_SPEED_SLIDER);
				ShowWindow(Tmp, SW_HIDE);
				Tmp = GetDlgItem(window, IDC_GAME_SPEED_CAPTION);
				ShowWindow(Tmp, SW_HIDE);
				Tmp = GetDlgItem(window, IDC_GAME_SPEED_LABEL);
				ShowWindow(Tmp, SW_HIDE);
			}
			if (Session.MultiplayerObserver) {
				Tmp = GetDlgItem(window, IDC_GAME_SPEED_SLIDER);
				ShowWindow(Tmp, SW_HIDE);
				Tmp = GetDlgItem(window, IDC_GAME_SPEED_CAPTION);
				ShowWindow(Tmp, SW_HIDE);
				Tmp = GetDlgItem(window, IDC_GAME_SPEED_LABEL);
				ShowWindow(Tmp, SW_HIDE);
			}

			handle = GetDlgItem(window, IDC_SCROLL_SPEED_SLIDER);
			if (handle) {
				SendMessage(handle, OD_TRACKNUMBERS, 0, 0);
				SendMessage(handle, TBM_SETRANGE, TRUE, MAKELONG(0, OptionsClass::MAX_SCROLL_SETTING - 1));
				SendMessage(handle, TBM_SETPOS, TRUE, (OptionsClass::MAX_SCROLL_SETTING - 1) - Options.ScrollRate);
			}

			handle = GetDlgItem(window, IDC_DETAIL_LEVEL_SLIDER);
			if (handle) {
				SendMessage(handle, OD_TRACKNUMBERS, 0, 0);
				SendMessage(handle, TBM_SETRANGE, TRUE, MAKELONG(0, OptionsClass::MAX_DETAIL_SETTING - 1));
				SendMessage(handle, TBM_SETPOS, TRUE, Options.DetailLevel);
			}

			handle = GetDlgItem(window, IDC_TARGET_LINES);
			if (handle) {
				SendMessage(handle, BM_SETCHECK, Options.ActionLines != false, 0);
			}

			handle = GetDlgItem(window, IDC_SHOW_HIDDEN);
			if (handle) {
				SendMessage(handle, BM_SETCHECK, Options.ShowHidden != false, 0);
			}

			handle = GetDlgItem(window, IDC_TOOLTIPS);
			if (handle) {
				SendMessage(handle, BM_SETCHECK, Options.ToolTips != false, 0);
			}

			if (GameActive == true) {
				handle = GetDlgItem(window, IDC_OPT_SOUND_BTN);
				if (handle) {
					EnableWindow(handle, AudioDeviceAvailable());
				}
			} else {
				handle = GetDlgItem(window, IDC_DIFFICULTY_SLIDER);
				if (handle) {
					SendMessage(handle, OD_TRACKNUMBERS, 0, 0);
					SendMessage(handle, TBM_SETRANGE, TRUE, MAKELONG(0, OptionsClass::MAX_DIFFICULTY_SETTING - 1));
					SendMessage(handle, TBM_SETPOS, TRUE, Options.Difficulty);
				}
			}
			break;

		case WM_COMMAND: {
			int code = HIWORD(wparam);
			int * retval = (int *)GetWindowLong(window, DWL_USER);
			switch (LOWORD(wparam)) {
				case IDC_OPT_KEYBOARD_BTN:
					if (code == BN_CLICKED && GameActive == true) {
						SpecialDialog = SDLG_KEYBOARD;
						*retval = IDOK;
					}
					break;

				case IDC_OPT_SOUND_BTN:
					if (code == BN_CLICKED && GameActive == true) {
						SpecialDialog = SDLG_SOUND;
						*retval = IDOK;
					}
					break;

				case IDC_BACK:
					*retval = IDOK;
					break;
			}
			break;
		}

		case WM_HSCROLL:
			if (LOWORD(wparam) == SB_THUMBTRACK) {
				int index = HIWORD(wparam);
				char const * name;

				if ((HWND)lparam == GetDlgItem(window, IDC_GAME_SPEED_SLIDER)) {
					name = Game_Speed_Labels[index];
					handle = GetDlgItem(window, IDC_GAME_SPEED_LABEL);
				} else if ((HWND)lparam == GetDlgItem(window, IDC_SCROLL_SPEED_SLIDER)) {
					name = Scroll_Speed_Labels[index];
					handle = GetDlgItem(window, IDC_SCROLL_SPEED_LABEL);
				} else if ((HWND)lparam == GetDlgItem(window, IDC_DETAIL_LEVEL_SLIDER)) {
					name = Detail_Level_Labels[index];
					handle = GetDlgItem(window, IDC_DETAIL_LEVEL_LABEL);
				} else if (GameActive == false && (HWND)lparam == GetDlgItem(window, IDC_DIFFICULTY_SLIDER)) {
					name = Difficulty_Labels[index];
					handle = GetDlgItem(window, IDC_DIFFICULTY_LABEL);
				} else {
					break;
				}

				if (handle) {
					SendMessage(handle, OD_SETTEXTW, 0, (LPARAM)StringTable::LoadString(name, NULL, "D:\\ra2mdpost\\GameDlg.CPP", 0x1B2));
				}
			}
			break;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x004E23C0
void __fastcall Game_Controls_Dialog_On_COMMAND(HWND window, int id, int unused, int code)
{
	int * retval = (int *)GetWindowLong(window, DWL_USER);
	switch (id) {
		case IDC_OPT_KEYBOARD_BTN:
			if (code == BN_CLICKED && GameActive == true) {
				SpecialDialog = SDLG_KEYBOARD;
				*retval = IDOK;
			}
			break;

		case IDC_OPT_SOUND_BTN:
			if (code == BN_CLICKED && GameActive == true) {
				SpecialDialog = SDLG_SOUND;
				*retval = IDOK;
			}
			break;

		case IDC_BACK:
			*retval = IDOK;
			break;
	}
}

char const * Game_Speed_Labels[OptionsClass::MAX_SPEED_SETTING] = {
	"TXT_SLOWEST", "TXT_SLOWER", "TXT_SLOW", "TXT_MEDIUM", "TXT_FAST", "TXT_FASTER", "TXT_FASTEST"
};

char const * Scroll_Speed_Labels[OptionsClass::MAX_SCROLL_SETTING] = {
	"TXT_SLOWEST", "TXT_SLOWER", "TXT_SLOW", "TXT_MEDIUM", "TXT_FAST", "TXT_FASTER", "TXT_FASTEST"
};

char const * Detail_Level_Labels[OptionsClass::MAX_DETAIL_SETTING] = {
	"TXT_LOW", "TXT_MEDIUM", "TXT_HIGH"
};

char const * Difficulty_Labels[OptionsClass::MAX_DIFFICULTY_SETTING] = {
	"TXT_EASY", "TXT_NORMAL", "TXT_HARD"
};
