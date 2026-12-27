// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "goptions.h"
#include "_keyboar.h"
#include "_map.h"
#include "data.h"
#include "dbgprint.h"
#include "gamedlg.h"
#include "language\language.h"
#include "loaddlg.h"
#include "geometry.h"
#include "ownrdraw.h"
#include "queue.h"
#include "restate.h"
#include "scenario.h"
#include "wonline.h"
#include "special.hh"
#undef LoadString
#include "stringtable.h"

#include <math.h>
#include "resources/resource_ids.h"
#include "abortdlg.hh"


extern BOOL CALLBACK Game_Options_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
extern BOOL CALLBACK Abort_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
extern void __fastcall Restate_Mission(ScenarioClass * scen);
namespace OwnerDraw { HWND __fastcall Begin_Dialog(int resource, DLGPROC proc, int param); }

extern int WestwoodOnline_Tournament;

// SYNTHETIC: GAMEMD 0x004F0ED0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x004F0EF0 SYMBOL
// _$E10
// SYNTHETIC: GAMEMD 0x004F0F20 SYMBOL
// _$E13
// SYNTHETIC: GAMEMD 0x004F0F40 SYMBOL
// _$E16
// SYNTHETIC: GAMEMD 0x004F0F60 SYMBOL
// _$E19
// SYNTHETIC: GAMEMD 0x004F0F80 SYMBOL
// _$E22
// SYNTHETIC: GAMEMD 0x004F0FA0 SYMBOL
// _$E25
// SYNTHETIC: GAMEMD 0x004F0FC0 SYMBOL
// _$E28
// SYNTHETIC: GAMEMD 0x004F1000 SYMBOL
// _$E31
// SYNTHETIC: GAMEMD 0x004F1030 SYMBOL
// _$E34
// SYNTHETIC: GAMEMD 0x004F1060 SYMBOL
// _$E37
// SYNTHETIC: GAMEMD 0x004F1090 SYMBOL
// _$E40
// SYNTHETIC: GAMEMD 0x004F10A0 SYMBOL
// _$E43
// SYNTHETIC: GAMEMD 0x004F10C0 SYMBOL
// _$E46

// FUNCTION: GAMEMD 0x004F10E0
void Game_Options_Dialog(void)
{
	int rc = 0;

	HWND dialog;
	if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
		dialog = OwnerDraw::Begin_Dialog(IDD_OPT_CTRL_SP, Game_Options_Dialog_Proc, 0);
	} else if (Session.Type == GAME_INTERNET) {
		if (Session.MultiplayerObserver) {
			dialog = OwnerDraw::Begin_Dialog(IDD_OPT_CTRL_MP, Game_Options_Dialog_Proc, 0);
		} else {
			dialog = OwnerDraw::Begin_Dialog(IDD_OPT_CTRL_INTERNET, Game_Options_Dialog_Proc, 0);
		}
	} else {
		dialog = OwnerDraw::Begin_Dialog(IDD_OPT_CTRL_MP, Game_Options_Dialog_Proc, 0);
	}

	if (dialog) {
		SetWindowLong(dialog, DWL_USER, (LONG)&rc);
		OwnerDraw::Display_Dialog(dialog);
		while (rc == 0) {
			if (OwnerDraw::Dialog_Message_Handler() == true) {
				rc = IDOK;
			}
		}
		OwnerDraw::End_Dialog(dialog);
	}

	if (rc == IDC_BRIEFING) {
		Restate_Mission(Scen);
	}

	Map.Flag_To_Redraw(GS_REDRAW_ALL);
}

void Game_Options_On_INITDIALOG(HWND window);

extern char const * Game_Speed_Labels[];
char const * Connection_Labels[4] = {
	"TXT_WORST_CONNECTION", "TXT_POOR_CONNECTION", "TXT_GOOD_CONNECTION", "TXT_BEST_CONNECTION"
};
namespace Game { namespace Network { extern int Tournament; } }

static BOOL Game_Options_On_COMMAND(HWND window, WPARAM wparam)
{
	HWND handle;

	int code = HIWORD(wparam);
	int * retval = (int *)GetWindowLong(window, DWL_USER);

	static CDTimerClass<SystemTimerClass> SpeedAdjustTimer;
	static CDTimerClass<SystemTimerClass> LatencyTimer;

	switch (LOWORD(wparam)) {

		case IDC_DELETE_GAME:
			if (!code) {
				ShowWindow(window, SW_HIDE);
				LoadOptionsClass().Delete();
				Game_Options_On_INITDIALOG(window);
				ShowWindow(window, SW_SHOW);
				UpdateWindow(window);
			}
			break;

		case IDC_SAVE_GAME:
			if (!code) {
				if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
					ShowWindow(window, SW_HIDE);
					wchar_t description[512];
					if (Session.Type == GAME_NORMAL) {
						swprintf(description, L"%s", Scen->UINameLoaded);
					} else {
						swprintf(description, L"%s", Scen->Description);
					}
					LoadOptionsClass().Save(description);
					Game_Options_On_INITDIALOG(window);
					ShowWindow(window, SW_SHOW);
					UpdateWindow(window);
				} else {
					OutList.Add(EventClass(PlayerPtr->HeapID, EventClass::SAVEGAME));
					*retval = IDC_SAVE_GAME;
				}
			}
			break;

		case IDC_LOAD_GAME:
			if (!code) {
				ShowWindow(window, SW_HIDE);
				if (LoadOptionsClass().Load()) {
					*retval = IDC_LOAD_GAME;
				} else {
					ShowWindow(window, SW_SHOW);
					UpdateWindow(window);
				}
			}
			break;

		case IDC_BRIEFING:
			if (!code) {
				*retval = IDC_BRIEFING;
			}
			break;

		case IDC_RESUME_MISSION:
		case IDC_GOPTIONS_RESUME:
			if (!code) {
				if (Session.Type == GAME_INTERNET && !Session.MultiplayerObserver) {
					handle = GetDlgItem(window, IDC_CTRLWOL_CONNECTION);
					if (handle) {
						int fudge = 3 - SendMessage(handle, TBM_GETPOS, 0, 0);
						if (fudge != Session.LatencyFudge) {
							if (!LatencyTimer) {
								CDTimerClass<SystemTimerClass> fresh(15 * TIMER_SECOND);
								LatencyTimer = fresh;
								OutList.Add(EventClass(PlayerPtr->HeapID, EventClass::LATENCYFUDGE, fudge));
								DebugString("LATENCYFUDGE event created - %d\n", fudge);
							} else {
								DebugString("Ignoring latency change to avoid cheating\n");
							}
						}
					}
					handle = GetDlgItem(window, IDC_GAME_SPEED_SLIDER);
					if (handle) {
						int speed = (OptionsClass::MAX_SPEED_SETTING - 1) - SendMessage(handle, TBM_GETPOS, 0, 0);
						if (Options.GameSpeed != speed) {
							if (!SpeedAdjustTimer) {
								CDTimerClass<SystemTimerClass> fresh(15 * TIMER_SECOND);
								SpeedAdjustTimer = fresh;
								OutList.Add(EventClass(PlayerPtr->HeapID, EventClass::GAMESPEED, speed));
							} else {
								DebugString("Ignoring speed change to avoid cheating\n");
							}
						}
					}
				}
				*retval = IDOK;
			}
			break;

		case IDC_ABORT_MISSION:
			if (!code) {
				if (Session.Type == GAME_INTERNET) {
					SpecialDialog = SDLG_SURRENDER;
					if (!WestwoodOnline_Tournament) {
						SpecialDialog = SDLG_ABORT;
					}
				} else {
					SpecialDialog = SDLG_ABORT;
				}
				*retval = IDCANCEL;
			}
			break;

		case IDC_GAME_CONTROLS:
			if (!code) {
				SpecialDialog = SDLG_SETTINGS;
				*retval = IDOK;
			}
			break;

		default:
			break;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x004F11B0
BOOL CALLBACK Game_Options_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	BOOL rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);

	HWND handle;

	if (rc) {
		return rc;
	}

	switch (message) {

		case OD_SUBCLASSED:
			Game_Options_On_INITDIALOG(window);
			break;

		case WM_COMMAND:
			return Game_Options_On_COMMAND(window, wparam);

		case WM_HSCROLL: {
			if (LOWORD(wparam) == SB_THUMBTRACK) {
				int pos = HIWORD(wparam);
				char const * textid;

				if ((HWND)lparam == GetDlgItem(window, IDC_GAME_SPEED_SLIDER)) {
					textid = Game_Speed_Labels[pos];
					handle = GetDlgItem(window, IDC_GAME_SPEED_LABEL);
				} else if ((HWND)lparam == GetDlgItem(window, IDC_CTRLWOL_CONNECTION)) {
					textid = Connection_Labels[pos];
					handle = GetDlgItem(window, IDC_SCROLL_SPEED_LABEL);
				} else {
					break;
				}

				if (handle) {
					SendMessage(handle, OD_SETTEXTW, 0, (LPARAM)StringTable::LoadString(textid, NULL, "D:\\ra2mdpost\\GOptions.CPP", 0xC4));
				}
			}
			break;
		}

		default:
			break;
	}

	return FALSE;
}

// SYNTHETIC: GAMEMD 0x004F1700 SYMBOL
// _$E110
// SYNTHETIC: GAMEMD 0x004F1710 SYMBOL
// _$E109
// FUNCTION: GAMEMD 0x004F1720
void Game_Options_On_INITDIALOG(HWND window)
{
	HWND handle;

	if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
		bool present = LoadOptionsClass().Files_Present();

		handle = GetDlgItem(window, IDC_LOAD_GAME);
		if (handle) {
			EnableWindow(handle, present);
		}

		handle = GetDlgItem(window, IDC_DELETE_GAME);
		if (handle) {
			EnableWindow(handle, present);
		}
	} else if (Session.Type == GAME_INTERNET && !Session.MultiplayerObserver) {
		handle = GetDlgItem(window, IDC_CTRLWOL_CONNECTION);
		if (handle) {
			int fudge = 3 - Session.LatencyFudge;
			Slider_SetRange(handle, 0, 3);
			Slider_SetPos(handle, fudge);
		}

		handle = GetDlgItem(window, IDC_GAME_SPEED_SLIDER);
		if (handle) {
			Slider_SetRange(handle, 0, OptionsClass::MAX_SPEED_SETTING - 1);
			Slider_SetPos(handle, (OptionsClass::MAX_SPEED_SETTING - 1) - Options.GameSpeed);
		}
	}
}

// FUNCTION: GAMEMD 0x004F1840
int Abort_Dialog(void)
{
	int rc = 0;

	HWND dialog = OwnerDraw::Begin_Dialog(IDD_MISSION_ABORT, Abort_Dialog_Proc, 0);

	if (dialog) {
		SetWindowLong(dialog, DWL_USER, (LONG)&rc);
		OwnerDraw::Display_Dialog(dialog);
		while (rc == 0) {
			if (OwnerDraw::Dialog_Message_Handler() == true) {
				rc = IDOK;
			}
		}
		OwnerDraw::End_Dialog(dialog);
	}
	return rc;
}

int AbortLeaveResult = 0;
int AbortRestartResult = 0;
extern void __fastcall Set_Tooltip_Variant(HWND dialog, int value);

// FUNCTION: GAMEMD 0x004F18B0
BOOL CALLBACK Abort_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	HWND leave;
	HWND restart;

	BOOL rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}

	switch (message) {
	case WM_COMMAND: {
		int * retval = (int *)GetWindowLong(window, DWL_USER);
		if (HIWORD(wparam) == BN_CLICKED) {
			switch (LOWORD(wparam)) {
				case IDOK:
				case IDC_GOPTIONS_RESUME:
					*retval = ABORT_RESUME;
					break;

				case IDC_GOPTIONS_LEAVE:
					*retval = AbortLeaveResult;
					break;

				case IDC_GOPTIONS_RESTART:
					*retval = AbortRestartResult;
					break;
			}
		}
		break;
	}
	case OD_SUBCLASSED:
		leave = GetDlgItem(window, IDC_GOPTIONS_LEAVE);
		SendMessage(leave, OD_SETTEXTW, 0, (LPARAM)StringTable::LoadString("GUI:Leave", NULL, "D:\\ra2mdpost\\GOptions.CPP", 0x223));
		AbortLeaveResult = ABORT_LEAVE;
		restart = GetDlgItem(window, IDC_GOPTIONS_RESTART);
		AbortRestartResult = 0;
		if (Session.Type == GAME_NORMAL) {
			SendMessage(restart, OD_SETTEXTW, 0, (LPARAM)StringTable::LoadString("GUI:Restart", NULL, "D:\\ra2mdpost\\GOptions.CPP", 0x22E));
			AbortRestartResult = ABORT_RESTART;
		} else if (Session.Type == GAME_SKIRMISH) {
			ShowWindow(restart, SW_HIDE);
		} else if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
			int humans = 0;
			for (int i = 0; i < Houses.Count(); i++) {
				if (Houses[i]->IsHuman && !Houses[i]->IsDefeated) {
					humans++;
				}
			}
			if (humans >= 2 && !PlayerPtr->IsDefeated) {
				AbortLeaveResult = ABORT_SURRENDER;
				SendMessage(restart, OD_SETTEXTW, 0, (LPARAM)StringTable::LoadString("GUI:Observe", NULL, "D:\\ra2mdpost\\GOptions.CPP", 0x24A));
				AbortRestartResult = ABORT_OBSERVE;
			} else {
				ShowWindow(restart, SW_HIDE);
			}
		}
		Set_Tooltip_Variant(leave, AbortLeaveResult);
		Set_Tooltip_Variant(restart, AbortRestartResult);
		break;
	}
	return FALSE;
}

// TEMPLATE: GAMEMD 0x004F1AA0
// ?Add@?$QueueClass@VEventClass@@$0IA@@@QAEHABVEventClass@@@Z

// TEMPLATE: GAMEMD 0x004F1B00
// ??0?$CDTimerClass@VSystemTimerClass@@@@QAE@H@Z
// TEMPLATE: GAMEMD 0x004F1B20
// ??B?$CDTimerClass@VSystemTimerClass@@@@QBEHXZ
