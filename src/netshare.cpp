// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "rect.h"
#include "fastmath.h"
#include "firewall.h"
#include "geometry.h"
#include "netshare.h"
#include "bitfont.h"
#include "_rules.h"
#include "cd.h"
#include "conquer.h"
#include "data.h"
#include "dbgprint.h"
#include "globals.h"
#include "goptions.h"
#include "ipxmgr.h"
#include "language\language.h"
#include "lzopipe.h"
#include "lzostraw.h"
#include "mapgen.h"
#include "modemhst.h"
#include "msgbox.h"
#include "netdlg.h"
#include "netdlg2.h"
#include "newmenu.h"
#include "nulldlg.h"
#include "ownrdraw.h"
#include "nullmgr.h"
#include "rules.h"
#include "scenario.h"
#include "sendfile.h"
#include "session.h"
#include "stimer.h"
#include "wdtnet.h"
#include "windlg.h"
#include "wolapi\wolapi.h"
#include "wonline.h"
#include "worlddom.h"
#include "wstring.h"
#include "xpipe.h"
#include "xstraw.h"
#include "wolopt.h"
#include "houstype.h"
#include "multiplayer.h"
#include "mplayer.h"
#include <ctime>
#include <stddef.h>
#include "stringtable.h"
#include <stdarg.h>
#include <wchar.h>
#include "widewstring.h"
#include "tiprequest.h"
#include "swap.h"
#include "resources/resource_ids.h"
#include "ra2enums.h"
#include "fwtype.hh"
#include "wdtbits.hh"
#include "gamestrt.hh"
#include "lobcolor.hh"
#include "mapstate.hh"
#include "modeteam.hh"

IChat * g_pChat = NULL;
INetUtil * g_pNetUtil = NULL;
IDownload * g_pDownload = NULL;

int IsColorChangePending = 0;

wchar_t const * OpenText = NULL;
wchar_t const * ClosedText = NULL;
wchar_t const * EasyAIText = NULL;
wchar_t const * MediumAIText = NULL;
wchar_t const * HardAIText = NULL;
wchar_t const * WaitingText = NULL;
wchar_t const * ObserverText = NULL;

HouseClass * ObserverHouse = NULL;
NodeNameType * LobbyOpenEntry = NULL;
NodeNameType * LobbyClosedEntry = NULL;
NodeNameType * LobbyEasyAIEntry = NULL;
NodeNameType * LobbyNormalAIEntry = NULL;
NodeNameType * LobbyHardAIEntry = NULL;
NodeNameType * LobbyWaitingEntry = NULL;
NodeNameType * LobbyObserverEntry = NULL;

int LobbyObserverSlot = -1;

COLORREF PlayerColorTable[LOBBY_COLOR_COUNT] = {
    RGB(221, 226, 13),
    RGB(255, 25, 25),
    RGB(42, 116, 226),
    RGB(62, 209, 46),
    RGB(255, 160, 25),
    RGB(50, 215, 230),
    RGB(149, 40, 189),
    RGB(255, 154, 235),
    RGB(96, 96, 96),
};

char * NetShareHostPCX = "wolhost.pcx";
char * NetShareAcceptPCX = "wolacpt.pcx";
bool IsRandomMap = true;

const COLORREF ColorSystem = RGB(255, 255, 255) | 0xFF000000;

// SYNTHETIC: GAMEMD 0x005E2410 SYMBOL
// _$E2

int __fastcall Get_List_Item_Wide_Text(HWND listbox, int index, WideWstring * text);
void Move_Bottom_Button(HWND button);
void Slide_Pending_Dialog(HWND dialog);
namespace OwnerDraw { void Show_Dialog(HWND window, int id); }


MapPreviewClass * MultiplayerMapPreview;
MultiplayerGameMode * First_Game_Mode(void);

void __fastcall Encode_Game_Options(char * buffer);
void __fastcall Net2EncodeGameopt(char * buffer);
unsigned int __fastcall Compute_Name_CRC_W(wchar_t * name);
void Wol_Send_Start_Reminder(void);
void Show_Joiner_Status(void);
void Wol_Reset_Ready(void);
void Net2_Show_Joiner_Status(void);
void Net2_Reset_Ready(void);
void __cdecl DebugString(char const * format, ...);


// SYNTHETIC: GAMEMD 0x005E2430 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x005E2460 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x005E2480 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x005E24A0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x005E24C0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x005E24E0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x005E2500 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x005E2540 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x005E2570 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x005E25A0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x005E25D0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x005E25E0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x005E2600 SYMBOL
// _$E41

// FUNCTION: GAMEMD 0x005E2620
unsigned int Wstring_Hash(Wstring & string)
{
	unsigned int hash = 0;

	hash = string.length();

	for (unsigned int i = 0; i < string.length(); i++) {
		hash += *(string.get() + i);
		hash += i;
		hash = (hash << 8) ^ (hash >> 24);
	}
	return(hash);
}

// FUNCTION: GAMEMD 0x005E2670
unsigned int Wstring_Hash(WideWstring & string)
{
	unsigned int hash = 0;

	hash = string.length();

	for (unsigned int i = 0; i < string.length(); i++) {
		hash += *(string.get() + i);
		hash += i;
		hash = (hash << 8) ^ (hash >> 24);
	}
	return(hash);
}

// FUNCTION: GAMEMD 0x005E26C0
HWND GameoptWindow(void)
{
	HWND dialog;

	dialog = WS_Find_Dialog(IDD_WOL_GAMEOPT);
	if (dialog == NULL) {
		dialog = WS_Find_Dialog(IDD_WOL_GUEST);
	}
	if (dialog == NULL) {
		dialog = WS_Find_Dialog(IDD_MPLAYER_HOST);
	}
	if (dialog == NULL) {
		dialog = WS_Find_Dialog(IDD_MPLAYER_GUEST);
	}
	return(dialog);
}

// FUNCTION: GAMEMD 0x005E2700
void __cdecl PMessagePrintf(int color, const wchar_t * fmt, ...)
{
	va_list va;
	wchar_t buffer[1024];
	memset(buffer, 0, sizeof(buffer));

	va_start(va, fmt);
	vswprintf(buffer, fmt, va);
	va_end(va);

	if (WS_Top_Window() != 0) {
		HWND top = WS_Top_Window();
		HWND msg = GetDlgItem(top, IDC_PMESSAGES);
		while (msg == 0) {
			top = WS_Next_Lower_Dialog(top);
			if (top == 0) {
				msg = 0;
				break;
			}
			msg = GetDlgItem(top, IDC_PMESSAGES);
		}

		if (msg != 0) {
			_DrawMessage(color, buffer, msg);
		}
	}
}

// FUNCTION: GAMEMD 0x005E2790
void __cdecl SMessagePrintf(int color, const wchar_t * fmt, ...)
{
	va_list va;
	wchar_t buffer[1024];
	memset(buffer, 0, sizeof(buffer));

	va_start(va, fmt);
	vswprintf(buffer, fmt, va);
	va_end(va);

	if (WS_Top_Window() != 0) {
		HWND top = WS_Top_Window();
		HWND msg = GetDlgItem(top, IDC_SMESSAGES);
		while (msg == 0) {
			top = WS_Next_Lower_Dialog(top);
			if (top == 0) {
				msg = 0;
				break;
			}
			msg = GetDlgItem(top, IDC_SMESSAGES);
		}

		if (msg != 0) {
			_DrawMessage(color, buffer, msg);
		}
	}
}

// FUNCTION: GAMEMD 0x005E2820
void _DrawMessage(int color, const wchar_t * message, HWND window)
{
	RECT rect;
	struct { HDC hdc; SIZE size; } l;

	int length = wcslen(message);

	int offset = 18;
	Get_Display_Rect(window, &rect);
	if (SendMessage(window, OD_HASATTACHED, 0, 0)) {
		offset = 1;
	}

	l.hdc = GetDC(window);
	SendMessage(window, OD_RESTOREDC, 0, (LPARAM)l.hdc);

	while (length) {
		if (message != NULL) {
			wchar_t const * newline = wcschr(message, L'\n');
			if (newline != NULL) {
				int linelen = newline - message + 1;
				if (length >= linelen) {
					length = linelen;
				}
			}
		}

		wchar_t * copy = wcsdup(message);
		copy[length] = 0;
		BitFont::Instance->GetTextDimension(copy, (int *)&l.size.cx, (int *)&l.size.cy, 0);
		free(copy);
		int maxWidth = rect.right - rect.left - offset;

		if (l.size.cx >= maxWidth - 4) {
			int reduceBy;
			if (l.size.cx / 2 > maxWidth) {
				reduceBy = 10;
				length -= reduceBy;
			} else {
				reduceBy = 1;
			}

			int found = -1;
			int idx = length - 1;

			while (idx > 0) {
				if (!iswgraph(message[idx])) {
					found = idx;
					break;
				}
				idx--;
			}

			if (found == -1) {
				length -= reduceBy;
				found = length;
			}
			length = found;
		} else {
			_SetMessageString(window, message, length, color);
			message += length;
			while (*message == L' ') {
				message++;
			}
			length = wcslen(message);
		}
	}

	ReleaseDC(window, l.hdc);
}

// FUNCTION: GAMEMD 0x005E29A0
void _SetMessageString(HWND window, const wchar_t * message, int length, int color)
{
	static wchar_t buffer[1024];
	// Clears 1024 bytes, half the wide buffer.
	memset(buffer, 0, ARRAY_SIZE(buffer));
	wcsncpy(buffer, message, length);
	wchar_t * line_end = wcschr(buffer, L'\r');
	if (line_end != NULL) {
		line_end[0] = L'\0';
	} else {
		line_end = wcschr(buffer, L'\n');
		if (line_end != NULL) {
			line_end[0] = L'\0';
		}
	}

	int old = SendMessage(window, OD_DISABLEPAINT, 0, 1);
	int topindex = SendMessage(window, LB_GETTOPINDEX, 0, 0);
	int count = SendMessage(window, LB_GETCOUNT, 0, 0);
	int itemheight = SendMessage(window, LB_GETITEMHEIGHT, topindex, 0);
	RECT rect;
	GetWindowRect(window, &rect);
	bool atbottom = (count - topindex) <= (rect.bottom - rect.top) / itemheight;
	if (count > 500) {
		SendMessage(window, LB_DELETESTRING, 0, 0);
		count--;
	}

	int index = SendMessage(window, OD_ADDSTRINGW, 0, (LPARAM)buffer);
	if (color != -1) {
		SendMessage(window, OD_SETCOLOR, index, color);
	}

	if (atbottom) {
		SendMessage(window, LB_SETTOPINDEX, count, 0);
	}
	SendMessage(window, OD_DISABLEPAINT, 0, old);
}

// FUNCTION: GAMEMD 0x005E2AC0
void Add_Chat_Dot(void)
{
	if (WS_Top_Window() != NULL) {
		HWND top = WS_Top_Window();
		HWND msg = GetDlgItem(top, IDC_PMESSAGES);
		while (msg == NULL) {
			top = WS_Next_Lower_Dialog(top);
			if (top == NULL) {
				return;
			}
			msg = GetDlgItem(top, IDC_PMESSAGES);
		}

		int count = SendMessage(msg, LB_GETCOUNT, 0, 0);
		WideWstring text;
		if (count > 0) {
			Get_List_Item_Wide_Text(msg, count - 1, &text);
		}
		if (text.length() < 0x24) {
			SendMessage(msg, LB_DELETESTRING, count - 1, 0);
			text += L".";
		} else {
			text = L".";
		}
		_DrawMessage(-1, text.get(), msg);
		InvalidateRect(msg, NULL, FALSE);
	}
}

// FUNCTION: GAMEMD 0x005E2BA0
int CountOtherUndefeatedHumanHouses(HouseClass * house)
{
	int count = 0;
	for (int i = 0; i < Houses.Count(); i++) {
		HouseClass * other = Houses[i];
		if (other != NULL && other->IsHuman && !other->IsDefeated && other != house) {
			count++;
		}
	}
	return(count);
}

// FUNCTION: GAMEMD 0x005E2BE0
int CountAliveTeams(HouseClass * house)
{
	int count = 0;
	for (int i = 0; i < Houses.Count(); i++) {
		HouseClass * house1 = Houses[i];
		if (house1 != NULL && !house1->IsDefeated && !house1->Class->IsMultiplayPassive && house1 != house) {
			bool has_ally = false;
			for (int j = 0; j < Houses.Count(); j++) {
				if (j != i) {
					HouseClass * house2 = Houses[j];
					if (house2 != NULL && !house2->IsDefeated && !house2->Class->IsMultiplayPassive) {
						if (house2 != house && house1->Is_Ally(Houses[j]) && house2->Is_Ally(house1)) {
							if (j > i && !has_ally) {
								count++;
							}
							has_ally = true;
						}
					}
				}
			}
			if (!has_ally) {
				count++;
			}
		}
	}
	return(count);
}

// FUNCTION: GAMEMD 0x005E2CD0
int ODMessageBox(const wchar_t * text, int type, bool (*callback)(void), bool large)
{
	if (text != NULL && wcslen(text) != 0) {
		int id;
		if (large) {
			id = IDD_MSGBOX_LARGE;
		} else if (type == MB_OK) {
			id = IDD_MSGBOX_3_SMALL;
		} else if (type == MB_OKCANCEL) {
			id = IDD_MSGBOX_OK_CANCEL;
		} else {
			id = (type != MB_YESNO) ? IDD_MSGBOX_LARGE : IDD_MSGBOX_YES_NO;
		}
		HWND dialog = WS_Create_Dialog(ProgramInstance, id, MainWindow, ODMessageBox_Proc, FALSE);
		OwnerDraw::Show_Dialog(dialog, id);
		if (type == MB_OK) {
			HWND ok = GetDlgItem(dialog, IDOK);
			SetWindowLong(ok, GWL_STYLE, GetWindowLong(ok, GWL_STYLE) | WS_VISIBLE);
			if (large) {
				Move_Bottom_Button(ok);
			}
		} else if (type == MB_OKCANCEL) {
			HWND ok = GetDlgItem(dialog, IDOK);
			SetWindowLong(ok, GWL_STYLE, GetWindowLong(ok, GWL_STYLE) | WS_VISIBLE);
			HWND cancel = GetDlgItem(dialog, IDCANCEL);
			SetWindowLong(cancel, GWL_STYLE, GetWindowLong(cancel, GWL_STYLE) | WS_VISIBLE);
		} else if (type == MB_YESNO) {
			HWND yes = GetDlgItem(dialog, IDYES);
			SetWindowLong(yes, GWL_STYLE, GetWindowLong(yes, GWL_STYLE) | WS_VISIBLE);
			HWND no = GetDlgItem(dialog, IDNO);
			SetWindowLong(no, GWL_STYLE, GetWindowLong(no, GWL_STYLE) | WS_VISIBLE);
		}
		HWND label = GetDlgItem(dialog, IDC_MSGBOX_TEXT);
		SendMessage(label, OD_SETTEXTW, 0, (LPARAM)text);
		ShowWindow(dialog, SW_NORMAL);
		return(WS_Wait_Dialog(dialog, callback, false, true, true));
	}
	return(0);
}

// FUNCTION: GAMEMD 0x005E2E40
int CALLBACK ODMessageBox_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message) {
		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return(TRUE);

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return(TRUE);

		case WM_ERASEBKGND:
			return(TRUE);

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDOK:
				case IDCANCEL:
				case IDYES:
				case IDNO:
					WS_Destroy_Dialog(window, LOWORD(wparam));
					return(TRUE);
			}
			break;
	}
	return(FALSE);
}

// FUNCTION: GAMEMD 0x005E2EF0
void Set_Game_Mode_Item_Text(HWND dialog, MultiplayerGameMode * mode)
{
	if (mode != NULL) {
		HWND item = GetDlgItem(dialog, IDC_GAME_MODE_NAME);
		SendMessage(item, OD_SETTEXTW, 0, (LPARAM)mode->UIName.text());
	}
}

// FUNCTION: GAMEMD 0x005E2F20
void __fastcall Set_Scenario_Item_Text(HWND dialog, int index)
{
	if (index >= 0 && index < Session.Scenarios.Count()) {
		MultiMission * map = Session.Scenarios[index];
		if (map != NULL) {
			HWND item = GetDlgItem(dialog, IDC_SCENARIONAME);
			SendMessage(item, OD_SETTEXTW, 0, (LPARAM)map);
		}
	}
}

// FUNCTION: GAMEMD 0x005E2F60
void __fastcall Set_Skirmish_Dialog_Text(HWND dialog)
{
	HWND item = GetDlgItem(dialog, IDC_SCENARIONAME);
	SendMessage(item, OD_SETTEXTW, 0, (LPARAM)Session.Options.ScenarioDescription);
}

// FUNCTION: GAMEMD 0x005E2F80
MultiplayerGameMode * Get_Current_Game_Mode(void)
{
	MultiplayerGameMode * mode = MultiplayerGameMode::Get(Session.Options.MPModeIndex);
	if (mode == NULL) {
		mode = First_Game_Mode();
	}
	return(mode);
}

static inline MultiplayerGameMode *Get_Selected_Game_Mode(HWND window)
{
	int selected = SendDlgItemMessage(window, IDC_GAME_MODE_LIST, LB_GETCURSEL, 0, 0);
	if (selected == LB_ERR) return NULL;
	return (MultiplayerGameMode *)SendDlgItemMessage(window, IDC_GAME_MODE_LIST, LB_GETITEMDATA, selected, 0);
}

// FUNCTION: GAMEMD 0x005E2FA0
void Refresh_Selected_Mode(void)
{
	if (WS_Top_Window_ID() == IDD_CHOOSE_MAP) {
		HWND dialog = WS_Top_Window();
		MultiplayerGameMode *mode = Get_Selected_Game_Mode(dialog);
		if (mode != NULL) {
			mode->OnPlayerJoined();
		}
	} else if (Session.MPGameMode != NULL) {
		Session.MPGameMode->OnPlayerJoined();
	}
}

// FUNCTION: GAMEMD 0x005E3010
void __fastcall DisplayGameopts(HWND window, BOOL initialize)
{
	int unit_count = Session.Options.UnitCount;
	int credits = Session.Options.Credits;
	int game_speed = Session.Options.GameSpeed;

	if (initialize) {
		rc_ptr<WDTTerritory> handle;
		if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
			handle = WDT_Get_Territory(Session.WDTTerritory);
		}
		if (handle.Get() != NULL) {
			EnableWindow(GetDlgItem(window, IDC_YOURSIDE), FALSE);
			EnableWindow(GetDlgItem(window, IDC_READY3), FALSE);
			if (!(handle->UserModBooleans & WDT_BITMASK_CREDITS)) {
				EnableWindow(GetDlgItem(window, IDC_CREDITS), FALSE);
			}
			if (!(handle->UserModBooleans & WDT_BITMASK_UNIT_COUNT)) {
				EnableWindow(GetDlgItem(window, IDC_UNITCOUNT), FALSE);
			}
			if (!(handle->UserModBooleans & WDT_BITMASK_SHORT_GAME)) {
				EnableWindow(GetDlgItem(window, IDC_SHORT_GAME), FALSE);
			}
			if (!(handle->UserModBooleans & WDT_BITMASK_MCV_REDEPLOY)) {
				EnableWindow(GetDlgItem(window, IDC_REDEPLOY_MCV), FALSE);
			}
			if (!(handle->UserModBooleans & WDT_BITMASK_CRATES)) {
				EnableWindow(GetDlgItem(window, IDC_CRATES), FALSE);
			}
		}
		SendDlgItemMessage(window, IDC_GAME_SPEED_SLIDER, TBM_SETRANGE, TRUE, MAKELONG(0, 6));
		SendDlgItemMessage(window, IDC_CREDITS, TBM_SETRANGE, TRUE, MAKELONG(Rule->MinMoney, Rule->MPMaxMoney));
		SendDlgItemMessage(window, IDC_CREDITS, OD_SETTRACKSTEP, 0, Rule->MoneyIncrement);
		SendDlgItemMessage(window, IDC_UNITCOUNT, TBM_SETRANGE, TRUE, MAKELONG(Rule->MinUnitCount, Rule->MaxUnitCount));
	}

	SendDlgItemMessage(window, IDC_GAME_SPEED_SLIDER, TBM_SETPOS, TRUE, 6 - game_speed);
	SendDlgItemMessage(window, IDC_CREDITS, TBM_SETPOS, TRUE, credits);
	SendDlgItemMessage(window, IDC_UNITCOUNT, TBM_SETPOS, TRUE, unit_count);

	int button_state[] = { BST_UNCHECKED, BST_CHECKED };
	SendDlgItemMessage(window, IDC_SHORT_GAME, BM_SETCHECK, button_state[Session.Options.ShortGame], 0);
	SendDlgItemMessage(window, IDC_SUPER_WEAPONS, BM_SETCHECK, button_state[Session.Options.SWAllowed], 0);
	SendDlgItemMessage(window, IDC_BUILD_OFF_ALLY, BM_SETCHECK, button_state[Session.Options.BuildOffAlly], 0);
	SendDlgItemMessage(window, IDC_REDEPLOY_MCV, BM_SETCHECK, button_state[Session.Options.MCVRedeploy], 0);
	SendDlgItemMessage(window, IDC_CRATES, BM_SETCHECK, button_state[Session.Options.Goodies], 0);
}

// FUNCTION: GAMEMD 0x005E32D0
void PumpGameopts(bool force, bool now)
{
	static int _last_pump_time = 0;
	static bool _need_to_pump = false;
	static bool _last_short_game = false;
	static bool _last_sw_allowed = false;
	static bool _last_build_off_ally = false;
	static bool _last_mcv_redeploy = false;
	static bool _last_crates = false;
	static int _last_game_speed = -1;
	static int _last_credits = -1;
	static int _last_unit_count = -1;
	static bool _last_scenario_is_official = true;
	static unsigned int _last_scenario_file_length = -1;
	static wchar_t _last_scenario_description[DESCRIP_MAX];
	static char _last_scenario_file_name[14];
	static char _last_scenario_digest[33];

	bool do_pump = false;
	bool it_is_time = false;

	if (time(NULL) - _last_pump_time != 0) {
		it_is_time = true;
	}

	if (!it_is_time) {
		if (force) {
			_need_to_pump = true;
		}
	}

	if (it_is_time || now) {
		if (_need_to_pump) {
			force = true;
		}
		_need_to_pump = false;

		if (g_pChat != NULL) {
			if (time(NULL) - _last_pump_time >= 5) {
				do_pump = true;
			}
		} else {
			if (time(NULL) - _last_pump_time >= 2) {
				do_pump = true;
			}
		}

		if (force) {
			do_pump = true;
		}

		if (_last_game_speed != Session.Options.GameSpeed) do_pump = true;
		if (_last_credits != Session.Options.Credits) do_pump = true;
		if (_last_unit_count != Session.Options.UnitCount) do_pump = true;
		if (_last_short_game != Session.Options.ShortGame) do_pump = true;
		if (_last_sw_allowed != Session.Options.SWAllowed) do_pump = true;
		if (_last_build_off_ally != Session.Options.BuildOffAlly) do_pump = true;
		if (_last_mcv_redeploy != Session.Options.MCVRedeploy) do_pump = true;
		if (_last_crates != Session.Options.Goodies) do_pump = true;

		_last_scenario_description[43] = 0;
		if (wcsicmp(_last_scenario_description, Session.Options.ScenarioDescription)) do_pump = true;

		_last_scenario_file_name[13] = 0;
		if (stricmp(_last_scenario_file_name, Session.ScenarioFileName)) do_pump = true;

		_last_scenario_digest[32] = 0;
		if (stricmp(_last_scenario_digest, Session.ScenarioDigest)) do_pump = true;

		if (_last_scenario_file_length != Session.ScenarioFileLength) do_pump = true;
		if (_last_scenario_is_official != Session.ScenarioIsOfficial) do_pump = true;

		if (do_pump) {
			_last_pump_time = time(0);
			_last_game_speed = Session.Options.GameSpeed;
			_last_credits = Session.Options.Credits;
			_last_unit_count = Session.Options.UnitCount;
			_last_short_game = Session.Options.ShortGame;
			_last_sw_allowed = Session.Options.SWAllowed;
			_last_build_off_ally = Session.Options.BuildOffAlly;
			_last_mcv_redeploy = Session.Options.MCVRedeploy;
			_last_crates = Session.Options.Goodies;
			wcscpy(_last_scenario_description, Session.Options.ScenarioDescription);
			strcpy(_last_scenario_digest, Session.ScenarioDigest);
			strcpy(_last_scenario_file_name, Session.ScenarioFileName);
			_last_scenario_file_length = Session.ScenarioFileLength;
			_last_scenario_is_official = Session.ScenarioIsOfficial;

			char buffer[520];
			memset(buffer, '\0', sizeof(buffer));

			if (g_pChat != NULL) {
				Encode_Game_Options(buffer);
				SendPublicGameopts(buffer);
			} else {
				Net2EncodeGameopt(buffer);
				SendPublicGameopts(buffer);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005E35A0
void Send_Start_Reminder(void)
{
	GlobalPacketType packet;
	memset(&packet, 0, sizeof(packet));
	packet.Command = NET_START_REMINDER;
	strcpy(packet.Name, Session.Handle);
	int count = Session.Players.Count();
	for (int i = 1; i < count; i++) {
		Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &Session.Players[i]->Address);
		Call_Back();
	}
}

// FUNCTION: GAMEMD 0x005E3630
void Broadcast_Start_Reminder(void)
{
	switch (Session.Type) {
		case GAME_IPX:
			Send_Start_Reminder();
			break;

		case GAME_INTERNET:
			Wol_Send_Start_Reminder();
			break;
	}
}

// FUNCTION: GAMEMD 0x005E36E0
void Handle_Start_Reminder(void)
{
	Session.IsStartReminded = true;
	if (g_pChat != NULL) {
		Show_Joiner_Status();
	} else {
		Net2_Show_Joiner_Status();
	}
}

// FUNCTION: GAMEMD 0x005E3700
void Handle_Reset_Ready(void)
{
	Session.IsStartReminded = false;
	if (g_pChat != NULL) {
		Wol_Reset_Ready();
	} else {
		Net2_Reset_Ready();
	}
}

// FUNCTION: GAMEMD 0x005E3720
void SendPublicGameopts(char const * options)
{
	if (g_pChat != NULL) {
		char buffer[0x400];
		strncpy(buffer, options, sizeof(buffer) - 1);
		g_pChat->RequestPublicGameOptions((LPCSTR)buffer);
	} else {
		GlobalPacketType packet;
		memset(&packet, 0, sizeof(packet));
		packet.Command = NET_PUB_GAMEOPT;
		strcpy(packet.Name, Session.Handle);
		strcpy(packet.Options.Buf, options);
		packet.Options.Color = Session.PrefColor;
		packet.Options.NameCRC = Compute_Name_CRC_W(Session.GameName);
		for (int i = 1; i < Session.Players.Count(); i++) {
			NodeNameType * node = Session.Players[i];
			DebugString("Sending public game options to %s\n", Wide_To_Narrow(node->Name));
			Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &node->Address, 0, 0);
			Call_Back();
		}
	}
}

// FUNCTION: GAMEMD 0x005E3850
void SendPrivateGameopts(char const * player, char const * options)
{
	if (g_pChat != NULL) {
		User user;
		memset(&user, '\0', sizeof(user));
		strcpy((char *)user.name, player);
		g_pChat->RequestPrivateGameOptions(&user, (LPCSTR)options);
	} else {
		GlobalPacketType packet;
		memset(&packet, 0, sizeof(packet));
		packet.Command = NET_PRIV_GAMEOPT;
		strcpy(packet.Name, Session.Handle);
		strcpy(packet.Options.Buf, options);
		Session.GPacket.Options.Color = Session.Chosen_Color();
		Session.GPacket.Options.NameCRC = Compute_Name_CRC_W(Session.GameName);
		for (int i = 1; i < Session.Players.Count(); i++) {
			if (stricmp(Wide_To_Narrow(Session.Players[i]->Name), player) == 0) {
				DebugString("Sending private game options to %ls\n", Session.Players[i]);
				Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &Session.Players[i]->Address, 0, 0);
				Call_Back();
			}
		}
	}
}

bool LocalPlayerHasMap = false;
int __fastcall Net2GetAccept(char * who);
void __fastcall Net2SetAccept(char * who, int status);


// FUNCTION: GAMEMD 0x005E39C0
void Set_Player_Map_State(char * name, int status)
{
	if (name == NULL) {
		name = Session.Handle;
	}
	if (wcscmp(Narrow_To_Wide(name), Session.GameName) == 0) {
		status = MAP_STATE_READY;
	}
	for (int i = 0; i < Session.Players.Count(); i++) {
		if (stricmp(Wide_To_Narrow(Session.Players[i]->Name), name) == 0) {
			if (i != -1) {
				Session.Players[i]->Slot.MapState = status;
				if (status == MAP_STATE_MISSING) {
#line 1169 "D:\\ra2mdpost\\netshare.cpp"
					PMessagePrintf(-1, StringTable::LoadString("GUI:HostNoMap", NULL, __FILE__, __LINE__), Session.Players[i], Session.Options.ScenarioDescription);
				} else if (status == MAP_STATE_TRANSFERRING) {
#line 1173 "D:\\ra2mdpost\\netshare.cpp"
					PMessagePrintf(-1, StringTable::LoadString("GUI:HostMapTransfer", NULL, __FILE__, __LINE__), Session.Players[i], Session.Options.ScenarioDescription);
				}
			}
			return;
		}
	}
}

// FUNCTION: GAMEMD 0x005E3AB0
void Cancel_Local_Accept(void)
{
	int accept;
	if (g_pChat != NULL) {
		accept = GetPlayerAccepted(NULL);
	} else {
		accept = Net2GetAccept(NULL);
	}
	Handle_Reset_Ready();
	if (accept == 1) {
		char buffer[64];
		if (g_pChat != NULL) {
			SetPlayerAccepted(NULL, 0);
		} else {
			Net2SetAccept(NULL, 0);
		}
		sprintf(buffer, "A0");
		SendPublicGameopts(buffer);
		if (LocalPlayerHasMap) {
			EnableWindow(GetDlgItem(GameoptWindow(), IDC_ACCEPT), TRUE);
		} else {
			EnableWindow(GetDlgItem(GameoptWindow(), IDC_ACCEPT), FALSE);
		}
		InvalidateRect(GetDlgItem(GameoptWindow(), IDC_ACCEPT), NULL, FALSE);
	} else {
		if (!IsWindowEnabled(GetDlgItem(GameoptWindow(), IDC_ACCEPT)) && LocalPlayerHasMap) {
			EnableWindow(GetDlgItem(GameoptWindow(), IDC_ACCEPT), TRUE);
			InvalidateRect(GetDlgItem(GameoptWindow(), IDC_ACCEPT), NULL, FALSE);
		}
	}
}

extern bool g_PlayingNetGame;
extern int g_GameStarted;
extern NodeNameType * LobbyOpenEntry;
extern NodeNameType * LobbyClosedEntry;
extern NodeNameType * LobbyEasyAIEntry;
extern NodeNameType * LobbyNormalAIEntry;
extern NodeNameType * LobbyHardAIEntry;
extern NodeNameType * LobbyWaitingEntry;
extern NodeNameType * LobbyObserverEntry;
bool Is_Channel_Owner(void);
void __fastcall Store_Player_Port(char const * name, unsigned short port);
void __fastcall Register_Connection_State(char const * from, char const * to, int state);
void __fastcall Store_User_Ping(char const * name, int ping);
bool Is_Matchmaking_Session(void);
int __fastcall Assign_House_And_Color(Wstring const & who, int country, int color, int start, int team);
void __fastcall Leave_Channel_With_Message(HWND window);
int __fastcall Net2SetHouseAndColor(char * who, int house, int color, int start, int team);
int Game_Mode_Total(void);
void __fastcall Set_Start_Entry_Count(int count);
void __fastcall Fill_Start_Combos(HWND dialog);
void __fastcall Fill_Team_Combos(HWND dialog);
void __fastcall Select_Player_Side(HWND dialog, int side);
void __fastcall Select_Player_Color(HWND dialog, int side);
void __fastcall Select_Player_Start(HWND dialog, int slot);
void __fastcall Select_Player_Team(HWND dialog, int slot);
void __fastcall Fill_Observer_Team_Combo(HWND dialog, int id);
void __fastcall Fill_Random_Start_Combo(HWND dialog, int id);
void __fastcall Fill_Start_Combo(HWND dialog, int id);
void __fastcall Fill_Team_Combo(HWND dialog, int id);
int __fastcall Player_Side_Combo_ID(int slot);
int __fastcall Player_Color_Combo_ID(int slot);
int __fastcall Player_Team_Combo_ID(int id);
int __fastcall Player_Start_Combo_ID(int id);
void __fastcall Fill_Side_Combo(HWND dialog, int id);
void __fastcall Fill_Observer_Combo(HWND dialog, int id);
void __fastcall Fill_Color_Combo(HWND dialog, int id);
void __fastcall Fill_Random_Color_Combo(HWND dialog, int id);
void __fastcall Select_Color_Combo(HWND dialog, int id, int wanted);
NodeNameType * __fastcall Slot_Tag_Node(WideWstring * name);
NodeNameType * __fastcall Find_Node(wchar_t const * name);
void __fastcall Set_Slot_Names(wchar_t * list);
void __fastcall Show_Observer_Slot_Controls(HWND dialog);
void __fastcall Change_Slot_Count(HWND dialog, int start, int end, MultiplayerGameMode * mode);
void __fastcall Update_Slot_Controls(HWND dialog, int slot, bool enable);
void Update_Team_Controls(void);
void __fastcall Reset_Slot_Teams(int only_slot);
void Display_Users(void);
void Net2DisplayUsers(void);
WideWstring __fastcall Wstring_To_Wide(Wstring const & text);
WideWstring __fastcall Wide_From_7_Bit(Wstring const & text);
int Find_First_Player_Slot(void);
int __fastcall Slot_Control_Id(int slot);
bool __fastcall Is_Real_Player(NodeNameType * slot);

static inline void AI_Slot_String(char * buffer)
{
	buffer[0] = 0;
	for (int s = 0; s < ARRAY_SIZE(Session.Options.AISlots.Countries); s++) {
		char text[12];
		sprintf(text, "%d,%d,%d,", Session.Options.AISlots.Countries[s], Session.Options.AISlots.Starts[s], Session.Options.AISlots.Allies[s]);
		strcat(buffer, text);
	}
}

// FUNCTION: GAMEMD 0x005E3D10
bool DecodePubGameopt(char * options, char * name)
{
	static int _last_game_speed = -1;
	static int _last_credits = -1;
	static int _last_unit_count = -1;
	static int _last_difficulty = 1;
	static bool _last_short_game = false;
	static bool _last_sw_allowed = false;
	static bool _last_build_off_ally = false;
	static bool _last_mcv_redeploy = false;
	static bool _last_crates = false;

	bool do_decode = false;
	char old_ai[84];
	char new_ai[84];

	char * string = strdup(options);
	char * token = string;

	if (*token == 'Z') {
		DebugString("Decoding public OPTION_NAT\n");
		switch (token[1]) {
			case '1': {
				for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
					if (stricmp(name, Wide_To_Narrow(Session.Slots[i]->Name)) == 0) {
						char buffer[128];
						strcpy(buffer, &token[3]);
						int state = token[2] - '0';
						Register_Connection_State(name, buffer, state);
					}
				}
				break;
			}

			case '2': {
				int port = atol(&token[2]);
				Store_Player_Port(name, port);
				break;
			}

			case '3':
				if (!Is_Channel_Owner()) {
					HWND dialog = WS_Find_Dialog(IDD_WOL_GUEST);
					HWND item = GetDlgItem(dialog, IDC_NO_PREVIEW_TEXT);
					if (item) {
						ShowWindow(item, SW_SHOWNORMAL);
						ShowWindow(GetDlgItem(dialog, IDC_PREVIEW_FRAME), SW_HIDE);
#line 1326 "D:\\ra2mdpost\\netshare.cpp"
						SendMessage(item, OD_SETTEXTW, 0, (LPARAM)StringTable::LoadString("TXT_NAT_NO_PREVIEW", NULL, __FILE__, __LINE__));
					}
				}
				break;
		}
		free(string);
		return(false);
	}

	bool locked = Session.Type == GAME_INTERNET && (g_PlayingNetGame || g_GameStarted != GAME_START_NONE);
	if (!locked) {
		if (*token == 'W') {
			DebugString("Saw Waypoint info [%s]\n", token);
			token++;
			int width = 0;
			int height = 0;
			int startx = 0;
			int starty = 0;
			int count = 0;
			int x[MAX_PLAYERS];
			int y[MAX_PLAYERS];
			int cellx[MAX_PLAYERS];
			int celly[MAX_PLAYERS];

			token = strtok(token, ",");
			if (token) width = atol(token);
			token = strtok(NULL, ",");
			if (token) height = atol(token);
			token = strtok(NULL, ",");
			if (token) startx = atol(token);
			token = strtok(NULL, ",");
			if (token) starty = atol(token);
			token = strtok(NULL, ",");
			if (token) count = atol(token);

			for (int i = 0; i < ARRAY_SIZE(x); i++) {
				token = strtok(NULL, ",");
				if (token) x[i] = atol(token);
				token = strtok(NULL, ",");
				if (token) y[i] = atol(token);
				token = strtok(NULL, ",");
				if (token) cellx[i] = atol(token);
				token = strtok(NULL, ",");
				if (token) celly[i] = atol(token);
			}

			if (token && Scen) {
				Scen->Width = width;
				Scen->Height = height;
				Scen->StartX = startx;
				Scen->StartY = starty;
				Scen->NumberStartingPoints = count;
				for (int j = 0; j < ARRAY_SIZE(Scen->StartingPoints); j++) {
					Scen->StartingPoints[j] = Point2D(x[j], y[j]);
					Scen->HouseHomeCells[j] = Cell(cellx[j], celly[j]);
				}
				HWND dialog = WS_Find_Dialog(IDD_WOL_GUEST);
				if (dialog || (dialog = WS_Find_Dialog(IDD_MPLAYER_GUEST)) != NULL) {
					InvalidateRect(dialog, NULL, FALSE);
				}
			}
			free(string);
			return(false);
		} else if (*token == 'O') {
			HWND dialog = WS_Find_Dialog(IDD_WOL_GUEST);
			if (dialog == NULL) {
				dialog = WS_Find_Dialog(IDD_MPLAYER_GUEST);
				if (dialog == NULL) {
					free(string);
					return(false);
				}
			}
			int old = LobbyObserverSlot;
			LobbyObserverSlot = (token[1] == '8') ? -1 : token[1] - '0';
			if (LobbyObserverSlot != old) {
				Show_Observer_Slot_Controls(dialog);
				wchar_t wide[256];
				wcscpy(wide, Narrow_To_Wide(&token[2]));
				if (wide[0] != 0) {
					NodeNameType * node;
					{
						WideWstring text(wide);
						node = Slot_Tag_Node(&text);
					}
					if (node == NULL) {
						node = Find_Node(wide);
						if (node == NULL) {
							free(string);
							return(false);
						}
					}
					if (node == LobbyObserverEntry || (Is_Real_Player(node) && node->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER)) {
						Session.Slots[LobbyObserverSlot] = node;
						int id = Player_Side_Combo_ID(LobbyObserverSlot);
						Fill_Observer_Combo(dialog, id);
						SendMessage(GetDlgItem(dialog, Slot_Control_Id(LobbyObserverSlot)), OD_DRAWDISABLED, 0, TRUE);
						int combo = Player_Color_Combo_ID(LobbyObserverSlot);
						Fill_Random_Color_Combo(dialog, combo);
						Select_Color_Combo(dialog, combo, LOBBY_COLOR_OBSERVER);
					} else {
						int id = Player_Side_Combo_ID(LobbyObserverSlot);
						Fill_Side_Combo(dialog, id);
						SendMessage(GetDlgItem(dialog, Slot_Control_Id(LobbyObserverSlot)), OD_DRAWDISABLED, 0, FALSE);
						int combo = Player_Color_Combo_ID(LobbyObserverSlot);
						Fill_Color_Combo(dialog, combo);
						Select_Color_Combo(dialog, combo, LOBBY_RANDOM);
					}
					Session.Slots[LobbyObserverSlot] = node;
				}
			}
			if (LobbyObserverSlot >= 0 && LobbyObserverSlot != Session.LocalSlot) {
				Update_Slot_Controls(dialog, LobbyObserverSlot, false);
			}
			free(string);
			return(false);
		} else if (*token == 'A') {
			int status = atol(&token[1]);
			if (g_pChat != NULL) {
				SetPlayerAccepted(name, status);
			} else {
				Net2SetAccept(name, status);
			}
			free(string);
			return(false);
		} else if (*token == 'C') {
			int length = strlen(options);
			if (length < 2) {
				free(string);
				return(false);
			}
			if (string[1] == '0') {
				DebugString("@@@@ Decoding cooperative campaign game options %s\n", options);
				int index = -1;
				DynamicVectorClass<int> picks;
				int b = 0;
				int a = 0;
				MPlayerScoreType stats[2];

				token = strtok(string + 2, ",");
				if (token) index = atol(token);
				token = strtok(NULL, ",");
				if (token) a = atol(token);
				token = strtok(NULL, ",");
				if (token) b = atol(token);
				token = strtok(NULL, ",");
				if (token) stats[1].Kills[0] = atol(token);
				token = strtok(NULL, ",");
				if (token) stats[1].Built[0] = atol(token);
				token = strtok(NULL, ",");
				if (token) stats[1].Lost[0] = atol(token);
				token = strtok(NULL, ",");
				if (token) stats[1].Score[0] = atol(token);
				token = strtok(NULL, ",");
				if (token) stats[0].Kills[0] = atol(token);
				token = strtok(NULL, ",");
				if (token) stats[0].Built[0] = atol(token);
				token = strtok(NULL, ",");
				if (token) stats[0].Lost[0] = atol(token);
				token = strtok(NULL, ",");
				if (token) stats[0].Score[0] = atol(token);

				for (int i = 0; i < 10; i++) {
					token = strtok(NULL, ",");
					if (token == NULL) break;
					int pick = atol(token);
					if (pick < 0) break;
					picks.Add(pick);
				}

				char * map = strtok(NULL, ",");
				char * mapname = strtok(NULL, ",");
				if (map == NULL || mapname == NULL) {
					free(string);
					return(false);
				}
				for (int m = 0; m <= Game_Mode_Total(); m++) {
					if (MultiplayerGameMode::Get(m) != NULL) {
						DebugString("Setting Campaign info for Mode %d: %s\n", m, Wide_To_Narrow(MultiplayerGameMode::Get(m)->UIName.text()));
						if (MultiplayerGameMode::Get(m)->SetCampaignInfo(index, picks, map, mapname)) {
							MultiplayerGameMode::Get(m)->AddCampaignScore(a, b, (unsigned)stats);
						}
					}
				}
			} else {
				DebugString("@@@@ Decoding cooperative campaign game options %s\n", options);
				for (int m = 0; m <= Game_Mode_Total(); m++) {
					if (MultiplayerGameMode::Get(m) != NULL) {
						DebugString("Handling Campaign info for Mode %d: %s\n", m, Wide_To_Narrow(MultiplayerGameMode::Get(m)->UIName.text()));
						if (length < 3) {
							free(string);
							return(false);
						}
						MultiplayerGameMode::Get(m)->DecodeCampaignOptions(string[1] - '0', (unsigned)&string[2]);
					}
				}
			}
			free(string);
			return(false);
		} else if (*token == 'L') {
			WideWstring list = Wstring_To_Wide(options + 1);
			Set_Slot_Names(list.get());
			HWND dialog = WS_Find_Dialog(IDD_WOL_GUEST);
			if (dialog) {
				int slot = Find_First_Player_Slot();
				if (slot == -1) {
					Leave_Channel_With_Message(dialog);
				} else if (slot != Session.LocalSlot) {
					int id = Player_Side_Combo_ID(slot);
					if (Session.Slots[slot]->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER) {
						Fill_Observer_Combo(dialog, id);
						SendMessage(GetDlgItem(dialog, Slot_Control_Id(slot)), OD_DRAWDISABLED, 0, TRUE);
						int combo = Player_Color_Combo_ID(slot);
						Fill_Random_Color_Combo(dialog, combo);
						Select_Color_Combo(dialog, combo, LOBBY_COLOR_OBSERVER);
						Fill_Random_Start_Combo(dialog, Player_Start_Combo_ID(slot));
						Fill_Observer_Team_Combo(dialog, Player_Team_Combo_ID(slot));
					} else {
						id = Player_Side_Combo_ID(slot);
						if (Session.MPGameMode != NULL && !Session.MPGameMode->IsCooperative()) {
							Fill_Side_Combo(dialog, id);
						}
						SendMessage(GetDlgItem(dialog, Slot_Control_Id(slot)), OD_DRAWDISABLED, 0, FALSE);
						int combo = Player_Color_Combo_ID(slot);
						Fill_Color_Combo(dialog, combo);
						Select_Color_Combo(dialog, combo, LOBBY_RANDOM);
						Fill_Start_Combo(dialog, Player_Start_Combo_ID(slot));
						Fill_Team_Combo(dialog, Player_Team_Combo_ID(slot));
					}
					int me = Find_First_Player_Slot();
					Session.LocalSlot = me;
					for (int i = 0; i < MAX_PLAYERS; i++) {
						HWND item = GetDlgItem(dialog, Slot_Control_Id(i));
						EnableWindow(item, FALSE);
						Update_Slot_Controls(dialog, i, false);
					}
					HWND item = GetDlgItem(dialog, Slot_Control_Id(me));
					EnableWindow(item, TRUE);
					Update_Slot_Controls(dialog, me, true);
					Select_Player_Side(dialog, Session.LocalSlot);
					Select_Player_Color(dialog, Session.LocalSlot);
					Select_Player_Start(dialog, Session.LocalSlot);
					Select_Player_Team(dialog, Session.LocalSlot);
				}
			}
			free(string);
			return(false);
		} else if (*token == 'G') {
			HWND dialog = WS_Find_Dialog(IDD_WOL_GUEST);
			if (dialog) {
				Handle_Start_Reminder();
			}
			free(string);
			return(false);
		} else if (*token == 'K') {
			if (WS_Find_Dialog(IDD_WOL_GAMEOPT) || WS_Find_Dialog(IDD_MPLAYER_HOST)) {
				switch (token[1]) {
					case '1':
						Set_Player_Map_State(name, MAP_STATE_READY);
						break;
					case '2':
						Set_Player_Map_State(name, MAP_STATE_TRANSFERRING);
						break;
					default:
						Set_Player_Map_State(name, MAP_STATE_MISSING);
						break;
				}
			}
			free(string);
			return(false);
		} else if (*token == 'P') {
			DebugString("Got Ping game options string. %s\n", token);
			char * p = &token[3];
			if (Session.Type == GAME_INTERNET) {
				while (*p) {
					char player[32];
					char number[32];
					int i = 0;
					while (*p && *p != ',') {
						char c = *p++;
						player[i++] = c;
					}
					player[i] = 0;
					i = 0;
					if (*p) p++;
					while (*p && *p != ',') {
						char c = *p++;
						number[i++] = c;
					}
					number[i] = 0;
					int ping = atol(number);
					if (*p) p++;
					Store_User_Ping(player, ping);
				}
			}
			free(string);
			return(false);
		}

		int topid = WS_Top_Window_ID();
		if (topid != IDD_MPLAYER_HOST && topid != IDD_MPLAYER_GUEST) {
			SendDlgItemMessage(GameoptWindow(), IDC_USERS, OD_DISABLEPAINT, 0, 1);
		}
		DebugString("Decoding game options %s\n", options);

		token = strtok(token, ",");
		if (token) Seed = atol(token);
		token = strtok(NULL, ",");
		if (token) Options.GameSpeed = atol(token);
		token = strtok(NULL, ",");
		if (token) Session.Options.GameSpeed = atol(token);
		token = strtok(NULL, ",");
		if (token) Session.Options.Credits = atol(token);
		token = strtok(NULL, ",");
		if (token) Session.Options.UnitCount = atol(token);
		token = strtok(NULL, ",");
		if (token) Session.Options.ShortGame = atol(token) != 0;
		token = strtok(NULL, ",");
		if (token) Session.Options.SWAllowed = atol(token) != 0;
		token = strtok(NULL, ",");
		if (token) Session.Options.BuildOffAlly = atol(token) != 0;
		token = strtok(NULL, ",");
		if (token) Session.Options.MCVRedeploy = atoi(token) != 0;
		token = strtok(NULL, ",");
		if (token) Session.Options.Goodies = atoi(token) != 0;
		token = strtok(NULL, ",");
		if (token) Session.Options.MPModeIndex = atol(token);
		token = strtok(NULL, ",");
		if (token == NULL) {
			free(string);
			return(false);
		}
		Options.CampDifficulty = atol(token);

		bool same_scenario = true;
		char * scenario_description = strtok(NULL, ",");
		WideWstring description = (Session.Type == GAME_INTERNET && Is_Matchmaking_Session()) ? WideWstring(L"") : Wide_From_7_Bit(scenario_description);

		token = strtok(NULL, ",");
		int old_max = Session.ScenarioMaxPlayers;
		if (token) {
			Session.ScenarioMaxPlayers = atoi(token);
			if (Session.ScenarioMaxPlayers != old_max) same_scenario = false;
		}

		token = strtok(NULL, ",");
		bool old_official = Session.ScenarioIsOfficial;
		if (token) {
			Session.ScenarioIsOfficial = atoi(token) != 0;
			if (Session.ScenarioIsOfficial != old_official) same_scenario = false;
		}

		token = strtok(NULL, ",");
		unsigned int old_length = Session.ScenarioFileLength;
		if (token) {
			Session.ScenarioFileLength = atoi(token);
			if (Session.ScenarioFileLength != old_length) same_scenario = false;
		}

		token = strtok(NULL, ",");
		if (token) {
			if (stricmp(Session.ScenarioFileName, token) != 0) {
				same_scenario = false;
			}
			strncpy(Session.ScenarioFileName, token, sizeof(Session.ScenarioFileName));
			strcpy(Scen->ScenarioName, Session.ScenarioFileName);
		}

		char * digest = strtok(NULL, ":");
		if (digest) {
			if (strcmp(Session.ScenarioDigest, digest) != 0) {
				same_scenario = false;
			}
			strncpy(Session.ScenarioDigest, digest, sizeof(Session.ScenarioDigest) - 1);
		}

		MultiplayerGameMode * mode = MultiplayerGameMode::Get(Session.Options.MPModeIndex);
		if (mode != Session.MPGameMode) {
			same_scenario = false;
		}
		if (topid == IDD_MPLAYER_GUEST || topid == IDD_WOL_GUEST) {
			Change_Slot_Count(GameoptWindow(), old_max, Session.ScenarioMaxPlayers, mode);
		}

		bool found = true;
		if (!same_scenario || wcslen(Session.Options.ScenarioDescription) == 0) {
			found = false;
			same_scenario = false;
			for (int i = 0; i < Session.Scenarios.Count(); i++) {
				MultiMission * scenario = Session.Scenarios[i];
				if (stricmp(Session.ScenarioFileName, scenario->Get_Filename()) == 0) {
					CCFileClass file(scenario->Get_Filename());
					if (file.Is_Available() && file.Size() == Session.ScenarioFileLength) {
						INIClass ini;
						ini.Load(file);
						char scenario_digest[32];
						ini.Get_String("Digest", "1", "No digest here mate. Nope.", scenario_digest, sizeof(scenario_digest));
						if (Session.ScenarioDigest[0] == 0 || strcmp(Session.ScenarioDigest, scenario_digest) == 0) {
							wcscpy(Session.Options.ScenarioDescription, scenario->Description());
							found = true;
						}
					}
				}
			}
			if (!found && description.length() > 0) {
				wcscpy(Session.Options.ScenarioDescription, description.get());
			}
			if (Session.MPGameMode != NULL) {
				Session.MPGameMode->RequestPlayerRefresh();
			}
		}

		mode = MultiplayerGameMode::Get(Session.Options.MPModeIndex);
		if (mode != Session.MPGameMode) {
			if (Session.MPGameMode != NULL) {
				Session.MPGameMode->DeactivateMode();
			}
			if (mode != NULL) {
				mode->ActivateMode();
			}
		}
		Session.MPGameMode = mode;
		if (mode != NULL && !same_scenario) {
			mode->UnfixAlliances();
			Update_Team_Controls();
		}

		HWND dialog = GameoptWindow();
		Set_Game_Mode_Item_Text(dialog, mode);
		Set_Skirmish_Dialog_Text(dialog);

		Scen->Scenario = -1;
		Frame = 0;
		Session.CommProtocol = COMM_PROTOCOL_MULTI_E_COMP;

		if (old_official != Session.ScenarioIsOfficial || old_length != Session.ScenarioFileLength) {
			same_scenario = false;
		}

		if (!same_scenario) {
			DebugString("Not same scenario...\n");
			if (Session.ScenarioIsOfficial && !found && stricmp(Session.ScenarioFileName, RANDOM_MAP_FILE_NAME) != 0) {
				if (GameoptWindow()) {
#line 2068 "D:\\ra2mdpost\\netshare.cpp"
					PMessagePrintf(-1, StringTable::LoadString("GUI:JoinerNoMap", NULL, __FILE__, __LINE__), Session.Options.ScenarioDescription);
				}
				LocalPlayerHasMap = false;
				EnableWindow(GetDlgItem(GameoptWindow(), IDC_ACCEPT), FALSE);
				InvalidateRect(GetDlgItem(GameoptWindow(), IDC_ACCEPT), NULL, FALSE);
				SendPublicGameopts("K0");
			} else {
				LocalPlayerHasMap = true;
				EnableWindow(GetDlgItem(GameoptWindow(), IDC_ACCEPT), TRUE);
				InvalidateRect(GetDlgItem(GameoptWindow(), IDC_ACCEPT), NULL, FALSE);
				if (!Session.ScenarioIsOfficial && !found && stricmp(Session.ScenarioFileName, RANDOM_MAP_FILE_NAME) != 0) {
					if (GameoptWindow()) {
#line 2084 "D:\\ra2mdpost\\netshare.cpp"
						PMessagePrintf(-1, StringTable::LoadString("GUI:JoinerMapTransfer", NULL, __FILE__, __LINE__), Session.Options.ScenarioDescription);
					}
					SendPublicGameopts("K2");
				} else {
					SendPublicGameopts("K1");
				}
			}
			Update_Network_Dialog_Preview(GameoptWindow());
			int count = (Session.MPGameMode != NULL && Session.MPGameMode->IsCooperative() && Scen->NumCoopHumanStartSpots <= Session.ScenarioMaxPlayers) ? Scen->NumCoopHumanStartSpots : Session.ScenarioMaxPlayers;
			Set_Start_Entry_Count(count);
			if (topid == IDD_MPLAYER_GUEST || topid == IDD_WOL_GUEST) {
				Fill_Start_Combos(WS_Top_Window());
				Fill_Team_Combos(WS_Top_Window());
				Reset_Slot_Teams(-1);
			}
		}

		if (digest == NULL) {
			PMessagePrintf(-1, L"Gameopt parse failed");
		}

		unsigned int address = 0;
		token = strtok(NULL, ",:");
		while (token != NULL) {
			char * handle = token;
			if (strcmp(handle, "@") == 0) break;

			token = strtok(NULL, ",:");
			if (token == NULL) break;
			int house = atol(token);

			token = strtok(NULL, ",:");
			if (token == NULL) break;
			int color = atol(token);

			token = strtok(NULL, ",:");
			if (token == NULL) break;
			int start = atol(token);

			token = strtok(NULL, ",:");
			if (token == NULL) break;
			int team = atol(token);

			token = strtok(NULL, ",:");
			if (token == NULL) break;
			sscanf(token, "%X", &address);

			if (address != 0 && Session.Type == GAME_INTERNET) {
				int i;
				for (i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
					if (stricmp(handle, Wide_To_Narrow(Session.Slots[i]->Name)) == 0) {
						unsigned long net = 0;
						NetNodeType node;
						memset(node, 0, sizeof(node));
						*(unsigned long *)node = address;
						Session.PlayerLocalAddress[i].Set_Address((unsigned char *)&net, node, 0);
						token = strtok(NULL, ",:");
						if (token) {
							unsigned int value;
							sscanf(token, "%X", &value);
							Session.PlayerFirewall[i] = value;
							token = strtok(NULL, ",:");
							if (token) {
								unsigned int port;
								sscanf(token, "%X", &port);
								Session.PlayerPortBase[i] = port;
							}
						}
						break;
					}
				}
				if (i == MAX_PLAYERS) {
					strtok(NULL, ",:");
					strtok(NULL, ",:");
				}
			} else {
				strtok(NULL, ",:");
				strtok(NULL, ",:");
			}

			IsColorChangePending = true;
			if (stricmp(handle, Session.Handle) == 0 && color != Session.Color) {
				if (!IsColorChangePending) {
#line 2230 "D:\\ra2mdpost\\netshare.cpp"
					PMessagePrintf(-1, StringTable::LoadString("TXT_COLOR_IN_USE", NULL, __FILE__, __LINE__));
				}
				Session.Color = color;
			}
			if (stricmp(handle, Session.Handle) == 0) {
				IsColorChangePending = false;
			}

			if (g_pChat != NULL && Assign_House_And_Color(handle, house, color, start, team) ||
				g_pChat == NULL && Net2SetHouseAndColor(handle, house, color, start, team)) {
				do_decode = true;
			}
			token = strtok(NULL, ",:");
		}

		AI_Slot_String(old_ai);
		int ai_players = 0;
		for (int k = 0; k < ARRAY_SIZE(Session.Options.AISlots.Difficulties); k++) {
			token = strtok(NULL, ",:");
			if (token == NULL) break;
			Session.Options.AISlots.Difficulties[k] = atol(token);
			token = strtok(NULL, ",:");
			if (token == NULL) break;
			Session.Options.AISlots.Countries[k] = atol(token);
			token = strtok(NULL, ",:");
			if (token == NULL) break;
			Session.Options.AISlots.Colors[k] = atol(token);
			if (Session.Options.AISlots.Countries[k] != -1) ai_players++;
			token = strtok(NULL, ",:");
			if (token == NULL) break;
			Session.Options.AISlots.Starts[k] = atol(token);
			token = strtok(NULL, ",:");
			if (token == NULL) break;
			Session.Options.AISlots.Allies[k] = atol(token);
		}
		Session.Options.AIPlayers = ai_players;
		AI_Slot_String(new_ai);
		if (strcmp(old_ai, new_ai) != 0) {
			do_decode = true;
		}

		free(string);

		if (!(Session.Type == GAME_INTERNET && Is_Matchmaking_Session())) {
			DisplayGameopts(GameoptWindow(), FALSE);
		}

		if (_last_game_speed != Session.Options.GameSpeed) do_decode = true;
		if (_last_credits != Session.Options.Credits) do_decode = true;
		if (_last_unit_count != Session.Options.UnitCount) do_decode = true;
		if (_last_short_game != Session.Options.ShortGame) do_decode = true;
		if (_last_sw_allowed != Session.Options.SWAllowed) do_decode = true;
		if (_last_build_off_ally != Session.Options.BuildOffAlly) do_decode = true;
		if (_last_mcv_redeploy != Session.Options.MCVRedeploy) do_decode = true;
		if (_last_crates != Session.Options.Goodies) do_decode = true;
		if (_last_difficulty != Options.CampDifficulty) do_decode = true;

		if (!same_scenario || do_decode) {
			Cancel_Local_Accept();
		}

		if (topid != IDD_MPLAYER_HOST && topid != IDD_MPLAYER_GUEST) {
			SendDlgItemMessage(GameoptWindow(), IDC_USERS, OD_DISABLEPAINT, 0, 0);
		}

		if (g_pChat != NULL) {
			Display_Users();
		} else {
			Net2DisplayUsers();
		}

		_last_game_speed = Session.Options.GameSpeed;
		_last_credits = Session.Options.Credits;
		_last_unit_count = Session.Options.UnitCount;
		_last_short_game = Session.Options.ShortGame;
		_last_sw_allowed = Session.Options.SWAllowed;
		_last_build_off_ally = Session.Options.BuildOffAlly;
		_last_mcv_redeploy = Session.Options.MCVRedeploy;
		_last_crates = Session.Options.Goodies;
		_last_difficulty = Options.CampDifficulty;

		return(!same_scenario);
	}

	free(string);
	return(false);
}


void __fastcall Char_To_Wide(wchar_t * dest, char const * source, int limit);

static inline void LBGetText(HWND win, int index, wchar_t * wide, char * narrow)
{
	if (SendMessage(win, OD_ISITEMTEXTW, index, 0) != 0) {
		SendMessage(win, OD_GETITEMTEXTW, index, (LPARAM)wide);
	} else {
		SendMessage(win, OD_GETITEMTEXT, index, (LPARAM)narrow);
		Char_To_Wide(wide, narrow, -1);
	}
}

static inline void LBSelectText(HWND win, wchar_t const * text)
{
	int index = SendMessage(win, OD_FINDSTRINGEXACTW, -1, (LPARAM)text);
	if (index != LB_ERR) {
		ListBox_SetCurSel(win, index);
	}
}



// FUNCTION: GAMEMD 0x005E5F10
void LBSaveSelections(HWND win, Dictionary<WideWstring,bool> & lbdict)
{
	int count = ListBox_GetCount(win);
	WideWstring key;
	wchar_t wide[0x400];
	char narrow[0x400];

	if (count == 0) {
		return;
	}
	int style = GetWindowLong(win, GWL_STYLE);
	if (style & LBS_MULTIPLESEL) {
		for (int i = 0; i < count; i++) {
			if (ListBox_GetSel(win, i) != 0) {
				if (SendMessage(win, OD_ISITEMTEXTW, i, 0) != 0) {
					SendMessage(win, OD_GETITEMTEXTW, i, (LPARAM)wide);
				} else {
					SendMessage(win, OD_GETITEMTEXT, i, (LPARAM)narrow);
					Char_To_Wide(wide, narrow, -1);
				}
				key = wide;
				bool value = true;
				lbdict.add(key, value);
			}
		}
	} else if (!(style & LBS_NOSEL)) {
		int index = ListBox_GetCurSel(win);
		if (index >= 0) {
			wide[0] = 0;
			LBGetText(win, index, wide, narrow);
			key = wide;
			bool value = true;
			lbdict.add(key, value);
		}
	}
}

// FUNCTION: GAMEMD 0x005E6230
void LBRestoreSelections(HWND win, Dictionary<WideWstring,bool> & lbdict)
{
	int count = ListBox_GetCount(win);
	WideWstring key;
	wchar_t wide[0x400];
	char narrow[0x400];
	bool value;

	if (count) {
		int style = GetWindowLong(win, GWL_STYLE);
		if (style & LBS_MULTIPLESEL) {
			for (int i = 0; i < count; i++) {
				LBGetText(win, i, wide, narrow);
				key = wide;
				if (lbdict.contains(key)) {
					ListBox_SetSel(win, TRUE, i);
				}
			}
		} else if (!(style & LBS_NOSEL)) {
			if (lbdict.removeAny(key, value)) {
				wcscpy(wide, key.get());
				LBSelectText(win, wide);
			}
		}
	}
}

// A lobby on the internet holds fewer players than one on the local network.
#define WOL_MAX_PLAYERS	6

bool __fastcall Is_Current_Channel_Tournament(void);
bool __fastcall Is_Current_Channel_Flag_8(void);
// FUNCTION: GAMEMD 0x005E6440
int Get_Lobby_Slot_Limit(void)
{
	if (Session.Type == GAME_INTERNET) {
		if (Is_Current_Channel_Tournament() && !Is_Current_Channel_Flag_8()) {
			return(2);
		}
		return(WOL_MAX_PLAYERS);
	}
	return(MAX_PLAYERS);
}

// FUNCTION: GAMEMD 0x005E6470
int Get_Lobby_Slot_Limit_Plus_One(void)
{
	int count = Get_Lobby_Slot_Limit();
	if (Session.Type == GAME_INTERNET) {
		if (count >= WOL_MAX_PLAYERS) {
			return(count);
		}
	} else if (count >= MAX_PLAYERS) {
		return(count);
	}
	return(count + 1);
}

// FUNCTION: GAMEMD 0x005E64C0
int Scenario_Slot_Limit(int index)
{
	if (index == -1) {
		return(MAX_PLAYERS);
	}
	int count = RandomMapWaypointCount(index);
	if (Session.MPGameMode != NULL) {
		int limit = Session.MPGameMode->PlayerLimit();
		if (limit != -1 && limit < count) {
			count = limit;
		}
	}
	if (Session.Type == GAME_INTERNET) {
		if (Is_Current_Channel_Flag_8()) {
			count &= ~1;
		} else if (Is_Current_Channel_Tournament()) {
			count = 2;
		}
	}
	return(count);
}

// FUNCTION: GAMEMD 0x005E6520
int RandomMapWaypointCount(int index)
{
	char wp[32];
	char buf[132];
	if (index >= 0 && index < Session.Scenarios.Count()) {
		strcpy(buf, Session.Scenarios[index]->Get_Filename());
		CCFileClass file(buf);

		INIClass ini;
		if (!ini.Load(file)) {
			return(0);
		}

		int count = 0;

		for (int i = 0; i < MAX_PLAYERS; i++) {
			sprintf(wp, "%d", i);
			if (ini.Get_Int("Waypoints", wp, -1) != -1) {
				count++;
			}
		}

		if (count == 0) {
			count = ini.Get_Int("RandomMap", "NumPlayers", 0);
			if (count == 0) {
				count = MAX_PLAYERS;
			}
		}

		return(count);
	}
	return(0);
}

HWND ScenarioPick;
int LastPreviewedScenario;
int OriginalScenario;
wchar_t SavedScenarioDescription[256];
void Set_Scenario_Preview_Info(void);
bool WOL_Wait_Callback(void);
int CALLBACK Scenario_DlgProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
void __fastcall Darken_Surface(Surface * surface, bool update);
void Load_Customize_Battle_Art(void);
void Free_Customize_Battle_Art(void);

// FUNCTION: GAMEMD 0x005E66D0
int Get_Selected_Scenario_Row(void)
{
	return(SendDlgItemMessage(ScenarioPick, IDC_SELECTMAP_LIST, LB_GETCURSEL, 0, 0));
}

bool Net2Callback(void);
bool ModemHostCallback(void);

static inline void Save_Scenario_Name(void)
{
	HWND list = ScenarioPick;
	int sel = SendDlgItemMessage(ScenarioPick, IDC_SELECTMAP_LIST, LB_GETCURSEL, 0, 0);
	if (sel != LB_ERR) {
		MultiMission * title = (MultiMission *)SendDlgItemMessage(list, IDC_SELECTMAP_LIST, LB_GETITEMDATA, sel, 0);
		if (title != NULL) {
			wcscpy(SavedScenarioDescription, title->Description());
			return;
		}
	}
	SavedScenarioDescription[0] = 0;
}

// FUNCTION: GAMEMD 0x005E66F0
bool Scenario_Select_Callback(void)
{
	int index = SendDlgItemMessage(ScenarioPick, IDC_SELECTMAP_LIST, LB_GETCURSEL, 0, 0);
	if (index != LB_ERR) {
		MultiMission * data = (MultiMission *)SendDlgItemMessage(ScenarioPick, IDC_SELECTMAP_LIST, LB_GETITEMDATA, index, 0);
		int found = -1;
		for (int i = 0; i < Session.Scenarios.Count(); i++) {
			if (data == Session.Scenarios[i]) {
				found = i;
				break;
			}
		}
		if (found != -1 && found != LastPreviewedScenario) {
			Set_Scenario_Info_From_Index(found);
			if (Session.Scenarios[found]->Is_Random_Map()) {
				delete MultiplayerMapPreview;
				MultiplayerMapPreview = new MapPreviewClass;
				MultiplayerMapPreview->Read_PCX_Preview("RandMap.img");
				if (MultiplayerMapPreview->Get_Preview_Surface() == NULL) {
					Update_Network_Dialog_Preview(ScenarioPick);
				}
				InvalidateRect(ScenarioPick, NULL, FALSE);
				Set_Scenario_Preview_Info();
			} else {
				Update_Network_Dialog_Preview(ScenarioPick);
			}
			LastPreviewedScenario = found;
			Session.Options.ScenarioIndex = OriginalScenario;
			Set_Scenario_Info_From_Index(OriginalScenario);
		}
	}
	Save_Scenario_Name();
	if (Session.Type == GAME_IPX) {
		return(Net2Callback());
	}
	if (Session.Type == GAME_INTERNET) {
		return(WOL_Wait_Callback());
	}
	if (Session.Type == GAME_MODEM || Session.Type == GAME_NULL_MODEM) {
		return(ModemHostCallback());
	}
	Call_Back();
	return(false);
}

// FUNCTION: GAMEMD 0x005E68A0
int Scenario_Dialog(HWND top)
{
	Darken_Surface(NULL, true);
	Load_Customize_Battle_Art();
	ScenarioPick = WS_Create_Dialog(ProgramInstance, IDD_CHOOSE_MAP, top, Scenario_DlgProc, FALSE);
	OwnerDraw::Show_Dialog(ScenarioPick, IDD_CHOOSE_MAP);
	SendMessage(ScenarioPick, OD_SETTOP, 0, TRUE);
	ShowWindow(ScenarioPick, SW_NORMAL);
	int result = WS_Wait_Dialog(ScenarioPick, Scenario_Select_Callback, false, true, true);
	Free_Customize_Battle_Art();
	return(result);
}

bool MapListBusy = false;
bool ModeWarningShown = false;
int LastGameModeRow = -1;
bool Play_Dialog_Move_Out(HWND dialog);
namespace OwnerDraw { void __fastcall Draw_Dialog_Back(HWND window); }
bool RunOpenAnimationIfNeeded(HWND dialog);
void __fastcall Start_Text_Reveals(HWND dialog);
void __fastcall Fill_Game_Mode_List(HWND list, int mode);

bool Accept_Map_Selection(HWND dialog);
int CreateRandomMap(void);

int Select_List_Item_By_Data(HWND dialog, MultiMission * map);

static inline int Select_Scenario_By_Name(HWND window, wchar_t const *name)
{
	if (name == NULL) {
		return(-1);
	}
	int found = 0;
	int count = SendDlgItemMessage(window, IDC_SELECTMAP_LIST, LB_GETCOUNT, 0, 0);
	for (int i = 0; i < count; i++) {
		MultiMission *candidate = (MultiMission *)SendDlgItemMessage(window, IDC_SELECTMAP_LIST, LB_GETITEMDATA, i, 0);
		if (wcscmp(candidate->Description(), name) == 0) {
			found = i;
		}
	}
	SendDlgItemMessage(window, IDC_SELECTMAP_LIST, LB_SETCURSEL, found, 0);
	SendDlgItemMessage(window, IDC_SELECTMAP_LIST, LB_SETTOPINDEX, found, 0);
	return(found);
}

static inline void Select_Scenario_Index(HWND window, int index)
{
	if (index < Session.Scenarios.Count()) {
		Select_List_Item_By_Data(window, Session.Scenarios[index]);
	}
}

static inline void Enable_Random_Scenario(HWND window, MultiplayerGameMode *mode)
{
	bool allowed = mode->AreRandomMapsAllowed();
	HWND button = GetDlgItem(window, IDC_CREATE_RANDOM_MAP);
	EnableWindow(button, allowed);
}

static inline void Populate_Scenario_List(HWND window, MultiplayerGameMode * mode)
{
	DynamicVectorClass<MultiMission const *> maps;
	int count = Session.Scenarios.Count();
	for (int i = 0; i < count; i++) {
		MultiMission const * map = Session.Scenarios[i];
		if (mode->IsMapAllowed(map)) {
			maps.Add(map);
		}
	}
	HWND list = GetDlgItem(window, IDC_SELECTMAP_LIST);
	mode->DrawTeamDropdown(list, &maps, NULL);
}

// FUNCTION: GAMEMD 0x005E6920
int CALLBACK Scenario_DlgProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message) {
	case WM_DRAWITEM:
		OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
		// Fall through: both messages have been handled.
	case WM_ERASEBKGND:
		return(TRUE);

	case WM_PAINT:
		OwnerDraw::Draw_Dialog_Back(window);
		Draw_Preview_Start_Points(window);
		Slide_Pending_Dialog(window);
		ValidateRect(window, NULL);
		break;

	case WM_NCDESTROY:
		On_WM_NCDESTROY(window);
		break;

	case WM_COMMAND:
		switch (LOWORD(wparam)) {
		case IDC_CANCEL:
			WS_Destroy_Dialog(window, IDCANCEL);
			break;
		case IDC_CREATE_RANDOM_MAP: {
			Play_Dialog_Move_Out(window);
			ShowWindow(window, SW_HIDE);
			int scenario = CreateRandomMap();
			if (scenario != -1) {
				MultiplayerGameMode *mode = Get_Selected_Game_Mode(window);
				if (mode) {
					Populate_Scenario_List(window, mode);
				}
				Select_Scenario_Index(window, scenario);
				Set_Scenario_Info_From_Index(scenario);
				if (!MultiplayerMapPreview->Get_Preview_Surface()) Update_Network_Dialog_Preview(window);
				Session.Options.ScenarioIndex = OriginalScenario;
				Set_Scenario_Info_From_Index(OriginalScenario);
				bool accepted = Accept_Map_Selection(window);
				Darken_Surface(NULL, true);
				if (accepted) break;
			}
			RunOpenAnimationIfNeeded(window);
			ShowWindow(window, SW_SHOW);
			break;
		}
		case IDC_USE_MAP:
			Accept_Map_Selection(window);
			break;
		case IDC_GAME_MODE_LIST:
			if (!MapListBusy && HIWORD(wparam) == LBN_SELCHANGE) {
				int selected = SendDlgItemMessage(window, IDC_GAME_MODE_LIST, LB_GETCURSEL, 0, 0);
				if (selected != LastGameModeRow && selected != LB_ERR) {
					LastGameModeRow = selected;
					MultiplayerGameMode *mode = Get_Selected_Game_Mode(window);
					if (mode) {
						WideWstring error;
						if (mode->IsSelectionAllowed(&error)) {
							mode->ApplyModeDefaults();
							Populate_Scenario_List(window, mode);
							Enable_Random_Scenario(window, mode);
							Select_Scenario_By_Name(window, SavedScenarioDescription);
							Save_Scenario_Name();
							ModeWarningShown = false;
						} else {
							if (!ModeWarningShown) {
								ODMessageBox(error.get(), MB_OK, NULL, false);
								ModeWarningShown = true;
							}
							SendDlgItemMessage(window, IDC_GAME_MODE_LIST, LB_SETCURSEL, 0, 0);
						}
					}
				}
			}
			break;
		}
		break;

	case OD_MOVEINDONE:
		Darken_Surface(NULL, true);
		Start_Text_Reveals(window);
		break;

	case OD_GETITEMTIPTEXT: {
		TooltipRequest * request = (TooltipRequest *)lparam;
		int id = GetDlgCtrlID(request->Window);
		request->Text = (wchar_t const *)NULL;
		if (id == IDC_GAME_MODE_LIST && request->Index != -1) {
			MultiplayerGameMode * mode = (MultiplayerGameMode *)SendDlgItemMessage(window, id, LB_GETITEMDATA, request->Index, 0);
			if (mode) request->Text = mode->CSFTooltip.text();
		}
		return(TRUE);
	}

	case OD_SUBCLASSED: {
		MapListBusy = true;
		MultiplayerGameMode * mode = Get_Current_Game_Mode();
		HWND list = GetDlgItem(window, IDC_GAME_MODE_LIST);
		Fill_Game_Mode_List(list, mode->MPModeIndex);
		if (mode) {
			Populate_Scenario_List(window, mode);
		}
		Enable_Random_Scenario(window, mode);
		if (Session.Options.ScenarioIndex != -1) {
			Select_Scenario_Index(window, Session.Options.ScenarioIndex);
		}
		OriginalScenario = Session.Options.ScenarioIndex;
		LastPreviewedScenario = -1;
		MapListBusy = false;
		break;
	}
	}
	return(FALSE);
}

// FUNCTION: GAMEMD 0x005E70D0
int Select_List_Item_By_Data(HWND dialog, MultiMission * map)
{
	if (map == NULL) {
		return(-1);
	}
	int found = 0;
	int count = SendDlgItemMessage(dialog, IDC_SELECTMAP_LIST, LB_GETCOUNT, 0, 0);
	for (int i = 0; i < count; i++) {
		if (SendDlgItemMessage(dialog, IDC_SELECTMAP_LIST, LB_GETITEMDATA, i, 0) == (LRESULT)map) {
			found = i;
		}
	}
	SendDlgItemMessage(dialog, IDC_SELECTMAP_LIST, LB_SETCURSEL, found, 0);
	SendDlgItemMessage(dialog, IDC_SELECTMAP_LIST, LB_SETTOPINDEX, found, 0);
	return(found);
}

bool MapGen_Call_Back(void);
wchar_t * __fastcall Narrow_To_Wide(char const * narrow);

bool __fastcall Net2_Slots_Need_Confirm(int count, bool allow_ai, bool allow_observers);
bool __fastcall Lobby_Slots_Need_Confirm(int count, bool allow_ai, bool allow_observers);
bool __fastcall Skirmish_Has_Computer_After(int count);

static inline int Find_Map_Index(MultiMission * data)
{
	for (int i = 0; i < Session.Scenarios.Count(); i++) {
		if (data == Session.Scenarios[i]) {
			return(i);
		}
	}
	return(-1);
}

// FUNCTION: GAMEMD 0x005E7160
bool Accept_Map_Selection(HWND dialog)
{
	int index = -1;
	int selected = SendDlgItemMessage(ScenarioPick, IDC_SELECTMAP_LIST, LB_GETCURSEL, 0, 0);
	if (selected != LB_ERR) {
		MultiMission * data = (MultiMission *)SendDlgItemMessage(ScenarioPick, IDC_SELECTMAP_LIST, LB_GETITEMDATA, selected, 0);
		index = Find_Map_Index(data);
	}
	if (index == -1) {
		return(false);
	}

	HWND list = ScenarioPick;
	MultiplayerGameMode * previous = Session.MPGameMode;
	MultiplayerGameMode * mode = NULL;
	int modeindex = SendDlgItemMessage(ScenarioPick, IDC_GAME_MODE_LIST, LB_GETCURSEL, 0, 0);
	if (modeindex != LB_ERR) {
		mode = (MultiplayerGameMode *)SendDlgItemMessage(list, IDC_GAME_MODE_LIST, LB_GETITEMDATA, modeindex, 0);
	}
	Session.MPGameMode = mode;
	bool first = mode->AreAIPlayersAllowed();
	bool second = mode->AreObserversAllowed();
	int count = RandomMapWaypointCount(index);
	if (Session.MPGameMode != NULL) {
		int limit = Session.MPGameMode->PlayerLimit();
		if (limit != -1 && limit < count) {
			count = limit;
		}
	}
	if (Session.Type == GAME_INTERNET) {
		if (Is_Current_Channel_Flag_8()) {
			count &= ~1;
		} else if (Is_Current_Channel_Tournament()) {
			count = 2;
		}
	}

	Session.MPGameMode = previous;
	bool ai = false;
	bool eject;
	switch (Session.Type) {
		case GAME_IPX:
			eject = Net2_Slots_Need_Confirm(count, first, second);
			break;
		case GAME_INTERNET:
			eject = Lobby_Slots_Need_Confirm(count, first, second);
			break;
		case GAME_SKIRMISH:
			eject = Skirmish_Has_Computer_After(count);
			ai = true;
			break;
		default:
			eject = false;
			break;
	}
	if (eject) {
#line 2963 "D:\\ra2mdpost\\netshare.cpp"
		wchar_t const * message = StringTable::LoadString(!ai ? "GUI:EjectPlayers" : "GUI:EjectAIPlayers", NULL, __FILE__, __LINE__);
		wchar_t const * ok = StringTable::LoadString("GUI:Ok", NULL, __FILE__, __LINE__);
		wchar_t const * cancel = StringTable::LoadString("GUI:Cancel", NULL, __FILE__, __LINE__);
		if (WWMessageBox().Process(message, ok, cancel, NULL) != 0) {
			return(false);
		}
	}
	if (mode != Session.MPGameMode) {
		if (Session.MPGameMode != NULL) {
			Session.MPGameMode->DeactivateMode();
		}
		if (mode != NULL) {
			Session.MPGameMode = mode;
			Session.Options.MPModeIndex = mode->MPModeIndex;
			Session.Options.ScenarioIndex = index;
			mode->ActivateMode();
		}
	}
	Session.Options.ScenarioIndex = index;
	if (mode != NULL) {
		mode->RequestPlayerRefresh();
	}
	mode->ApplyMapSelection();
	mode->UnfixAlliances();

	WS_Destroy_Dialog(dialog, IDOK);
	HWND window = WS_Find_Dialog(IDD_WOL_GAMEOPT);
	if (window == NULL) {
		window = WS_Find_Dialog(IDD_WOL_GUEST);
		if (window == NULL) {
			window = WS_Find_Dialog(IDD_MPLAYER_HOST);
			if (window == NULL) {
				window = WS_Find_Dialog(IDD_MPLAYER_GUEST);
			}
		}
	}

	if (mode != NULL) {
		HWND item = GetDlgItem(window, IDC_GAME_MODE_NAME);
		SendMessage(item, OD_SETTEXTW, 0, (LPARAM)mode->UIName.text());
	}
	if (Session.Options.ScenarioIndex >= 0 && Session.Options.ScenarioIndex < Session.Scenarios.Count()) {
		MultiMission * map = Session.Scenarios[Session.Options.ScenarioIndex];
		if (map != NULL) {
			HWND item = GetDlgItem(window, IDC_SCENARIONAME);
			SendMessage(item, OD_SETTEXTW, 0, (LPARAM)map);
		}
	}
	mode->SendCampaignOptions();
	return(true);
}

// FUNCTION: GAMEMD 0x005E7460
void PregameSetup(void)
{
	Scen->Scenario = Session.Options.ScenarioIndex;
	Frame = 0;
	Session.NumPlayers = Session.Players.Count();
	DebugString("Pregame setup for %d players.\n", Session.NumPlayers);
	Options.GameSpeed = Session.Options.GameSpeed;
	Session.CommProtocol = COMM_PROTOCOL_MULTI_E_COMP;
	Special.IsHarvesterImmune = Session.Options.HarvTruce;
	Special.IsDestroyBridges = Session.Options.BridgeDestruction;
	Special.IsTGrowth = true;
	Special.IsTSpread = true;
	Special.Apply_To_Game();
}

bool __fastcall Find_Local_Scenario(char * name, unsigned int length, char * digest, bool official, bool checkcd);
void Set_Scenario_Preview_Info(void);

static inline int Send_To_Host(void * packet, int size, int sent)
{
	if (Session.Type == GAME_IPX) {
		sent = Ipx.Send_Global_Message(packet, size, 1, &Session.HostAddress);
	} else {
		User * owner = Get_Channel_Host();
		if (owner != NULL) {
			sent = Ipx.Send_Global_Message_To_Name(packet, size, 1, Narrow_To_Wide((char *)owner->name));
		}
	}
	return(sent);
}

// FUNCTION: GAMEMD 0x005E74E0
void Update_Network_Dialog_Preview(HWND win)
{
	delete MultiplayerMapPreview;
	MultiplayerMapPreview = NULL;
	switch (Session.Type) {
	case GAME_IPX:
		if (WS_Top_Window_ID() == IDD_MPLAYER_GUEST &&
			!Find_Local_Scenario(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest,
						  Session.ScenarioIsOfficial, false)) {
			InvalidateRect(win, NULL, FALSE);
			GlobalPacketType packet;
			memset(&packet, 0, sizeof(packet));
			packet.Command = NET_REQ_PREVIEW;
			while (true) {
				if (Send_To_Host(&packet, offsetof(GlobalPacketType, GameInfo), 0))
					break;
				Call_Back();
			}
			while (Ipx.Global_Num_Send() != 0)
				Call_Back();
			return;
		}
		break;
	case GAME_INTERNET:
		if (WS_Find_Dialog(IDD_WOL_GUEST) != NULL) {
			bool present = false;
			if (Find_Local_Scenario(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest,
							 Session.ScenarioIsOfficial, false)) {
				char name[128];
				strcpy(name, Session.ScenarioFileName);
				strupr(name);
				DebugString("Checking for file %s in local directory\n", name);
				if (!Session.ScenarioIsOfficial && strstr(name, ".MPR") != NULL &&
					strstr(name, ".YRM") != NULL) {
					break;
				}
				{
					RawFileClass file(Session.ScenarioFileName);
					if (file.Is_Available())
						present = true;
				}
				if (!present)
					break;
			}
			if (!Session.Is_Random_Map() && MultiplayerMapPreview != NULL) {
				delete MultiplayerMapPreview;
				MultiplayerMapPreview = NULL;
				InvalidateRect(win, NULL, FALSE);
				return;
			}
			InvalidateRect(win, NULL, FALSE);
			return;
		}
		break;
	case GAME_MODEM:
	case GAME_NULL_MODEM:
		if (!Find_Local_Scenario(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest,
						  Session.ScenarioIsOfficial, false)) {
			SerialPacketType packet;
			memset(&packet, 0, sizeof(packet));
			packet.Command = SERIAL_REQ_PREVIEW;
			CDTimerClass<SystemTimerClass> response_timer = PACKET_SENDING_TIMEOUT;
			while (response_timer) {
				int sent = NullModem.Send_Message(&packet, sizeof(packet), 1);
				while (NullModem.Num_Send() > 0 && response_timer)
					Call_Back();
				if (sent)
					break;
			}
			return;
		}
		break;
	}
	if (MultiplayerMapPreview != NULL) {
		delete MultiplayerMapPreview;
		MultiplayerMapPreview = NULL;
	}
	bool unavailable = !CCFileClass(Session.ScenarioFileName).Is_Available();
	if (!unavailable)
		MultiplayerMapPreview = new MapPreviewClass;
	if (MultiplayerMapPreview != NULL) {
		if (!Session.Is_Random_Map()) {
			MultiplayerMapPreview->Read_INI_Preview(Session.ScenarioFileName);
		} else {
			Set_Scenario_Preview_Info();
		}
		InvalidateRect(win, NULL, FALSE);
	}
}

bool __fastcall Get_File_From_Host(char * name, int type, bool show_progress);

// FUNCTION: GAMEMD 0x005E7920
void Receive_Random_Map_Preview(void)
{
	Ipx.Set_Timing(50, -1, 5000);
	DebugString("Starting map preview download\n");

	GlobalPacketType packet;
	memset(&packet, 0, sizeof(packet));
	packet.Command = NET_PREVIEW_ACK;
	DebugString("Sending preview mode acks\n");
	while (true) {
		if (Send_To_Host(&packet, sizeof(packet), 1)) {
			break;
		}
		Call_Back();
	}
	while (Ipx.Global_Num_Send() != 0) {
		Call_Back();
	}
	DebugString("Preview mode acks sent\n");

	Session.GAddress = Session.HostAddress;
	DebugString("Calling Get_File_From_Host to receive the file download\n");
	char preview_name[256];
	bool got_file = Get_File_From_Host(preview_name, GAME_IPX, false);
	if (!got_file) {
		DebugString("got_file is false. Download failed\n");
		Ipx.Set_Timing(TIMER_SECOND / 2, -1, 10 * TIMER_SECOND);
		return;
	}

	DebugString("Loading the compressed preview image\n");
	RawFileClass file(preview_name);
	int size = file.Size();
	char * buffer = new char[size];
	file.Read(buffer, size);
	int preview_size = ((int *)buffer)[0];

	DebugString("Decompressing the preview image\n");

	BufferStraw bstraw(&((int *)buffer)[1], size);
	LZOStraw lzostraw(LZOStraw::DECOMPRESS);
	lzostraw.Get_From(&bstraw);
	char * preview = new char[2 * preview_size];
	lzostraw.Get(preview, preview_size);

	DebugString("Creating the new preview surface\n");
	if (MultiplayerMapPreview) {
		delete MultiplayerMapPreview;
	}
	MultiplayerMapPreview = new MapPreviewClass;
	MultiplayerMapPreview->Create_Preview_Surface(preview);
	InvalidateRect(WS_Top_Window(), NULL, FALSE);

	DebugString("Cleaning up the temporary decompression buffers\n");
	delete [] preview;
	delete [] buffer;

	Ipx.Set_Timing(TIMER_SECOND / 2, -1, 10 * TIMER_SECOND);
}


// FUNCTION: GAMEMD 0x005E7BF0
bool Set_Scenario_Info_From_Index(int index)
{
	if (index == -1) {
		Session.ScenarioFileName[0] = '\0';
		Session.ScenarioDigest[0] = '\0';
		Session.ScenarioFileLength = 0;
		Session.ScenarioIsOfficial = 0;
		Session.ScenarioMaxPlayers = 0;
		Session.Options.ScenarioDescription[0] = L'\0';
		return(false);
	}

	bool unavailable = CCFileClass(Session.Scenarios[index]->Get_Filename()).Is_Available() == false;

	if (unavailable) {
		if (CD::Get_Required_Disk() != DISK_LOCAL) {
			if (!Session.Scenarios[index]->Is_On_CD((DiskID)CD::Get_Current_Disk(TIMER_SECOND)) && !CD().Force_Available(Session.Scenarios[index]->On_Which_CD())) {
				return(false);
			}
		} else {
#line 3627 "D:\\ra2mdpost\\netshare.cpp"
			WWMessageBox().Process(StringTable::LoadString("TXT_UNABLE_READ_SCENARIO", NULL, __FILE__, __LINE__), StringTable::LoadString("TXT_OK", NULL, __FILE__, __LINE__), NULL, NULL);
			return(false);
		}
	}

	wcscpy(Session.Options.ScenarioDescription, Session.Scenarios[index]->Description());
	strcpy(Session.ScenarioDigest, Session.Scenarios[index]->Get_Digest());
	strcpy(Session.ScenarioFileName, Session.Scenarios[index]->Get_Filename());
	strcpy(Scen->ScenarioName, Session.ScenarioFileName);
	Session.ScenarioIsOfficial = Session.Scenarios[index]->Get_Official();
	Session.ScenarioMaxPlayers = Scenario_Slot_Limit(index);
	Session.ScenarioFileLength = CCFileClass(Session.ScenarioFileName).Size();
	Session.ScenarioFileLength = CCFileClass(Session.ScenarioFileName).Size();
	return(true);
}

Point2D Get_Starting_Point_Position(int index);

// FUNCTION: GAMEMD 0x005E7EB0
void __fastcall Send_Preview_To_Guests(MapPreviewClass * preview)
{
	CDTimerClass<SystemTimerClass> response_timer;
	char suffix[64];
	char options[256];
	Cell cell;
	GlobalPacketType packet;
	GlobalPacketType response;
	bool responses[MAX_PLAYERS];
	int length;
	unsigned short product_id;
	int size;

	if (preview != NULL && Session.Players.Count() > 1) {
		if (Scen != NULL) {
			sprintf(options, "%c%d,%d,%d,%d,%d", 'W',
				Scen->Width, Scen->Height,
				Scen->StartX, Scen->StartY,
				Scen->NumberStartingPoints);

			for (int i = 0; i < MAX_PLAYERS; i++) {
				Point2D point = Get_Starting_Point_Position(i);
				if (Scen->Is_Valid_Waypoint((WAYPOINT)i)) {
					cell = Scen->Get_Waypoint_Cell((WAYPOINT)i);
				} else {
					cell = CELL_NONE;
				}
				sprintf(suffix, ",%d,%d,%d,%d",
					point.X, point.Y, cell.X, cell.Y);
				strcat(options, suffix);
			}
			SendPublicGameopts(options);
		}

		if (Session.Type == GAME_INTERNET) {
			bool no_preview = false;
			if (FirewallHelper.Detected != FIREWALL_TYPE_UNKNOWN
				&& !(FirewallHelper.Detected & FIREWALL_TYPE_SIMPLE)) {
				no_preview = true;
			}

			if (!no_preview) {
				for (int peer = 1; peer < Session.Players.Count(); peer++) {
					int slot = Session.Player_To_Slot(peer);
					if (slot >= 0 && slot < MAX_PLAYERS) {
						int flags = Session.PlayerFirewall[slot];
						if (flags == FIREWALL_TYPE_UNKNOWN || (flags & FIREWALL_TYPE_SIMPLE)) {
							if (!Session.PlayerLocalAddress[slot].
								Is_Same_Node(
									Session.Players[peer]->Address)) {
								DebugString(
									"Player %s has different local and external IPs - no preview download possible\n",
									Wide_To_Narrow(
										Session.Players[peer]->Name));
								no_preview = true;
							}
						} else {
							DebugString(
								"Player %s has a NAT - no preview download possible\n",
								Wide_To_Narrow(
									Session.Players[peer]->Name));
							no_preview = true;
						}
					}
					if (no_preview) {
						break;
					}
				}
			}

			if (no_preview) {
				options[0] = 'Z';
				options[1] = '3';
				options[2] = 0;
				DebugString(
					"Sending public options string %s\n",
					options);
				g_pChat->RequestPublicGameOptions(options);
				return;
			}
		}

		DebugString("Starting map preview upload\n");
		memset(&packet, 0, sizeof(packet));
		packet.Command = NET_PREVIEW_MODE;
		strcpy(packet.Name, Session.Handle);
		Ipx.Set_Timing(50, -1, 5000);
		response_timer = TIMER_SECOND * 20;

		for (int i = 1; i < Session.Players.Count(); i++) {
			Ipx.Send_Global_Message_To_Name(
				&packet, sizeof(packet), 1,
				Session.Players[i]->Name);
			Call_Back();
		}

		while (Ipx.Global_Num_Send() != 0 && response_timer) {
			Call_Back();
		}
		if (!response_timer) return;

		IPXAddressClass sender_address;
		memset(responses, 0, sizeof(responses));
		int num_responses = 0;
		response_timer = TIMER_SECOND * 30;
		DebugString(
			"Waiting for %d players to signal ready to receive\n",
			Session.Players.Count() - 1);

		while (num_responses < Session.Players.Count() - 1
			&& response_timer) {
			Call_Back();
			length = 455;
			if (Ipx.Get_Global_Message(
				&response, &length,
				&sender_address, &product_id)) {
				if (response.Command == NET_PREVIEW_ACK) {
					for (int j = 1;
						j < Session.Players.Count(); j++) {
						if (sender_address.Is_Same_Node(
							Session.Players[j]->Address)) {
							if (!responses[j]) {
								responses[j] = true;
								num_responses++;
							}
							break;
						}
					}
				}
			}
		}

		if (num_responses == Session.Players.Count() - 1) {
			DebugString("Creating low-res preview image\n");
			size = 0;
			unsigned * palette =
				preview->Create_Paletted_Preview(64, size);
			DebugString("Preview size is %d bytes\n", size);

			unsigned * buffer = new unsigned[size];
			BufferPipe bpipe(buffer, size * sizeof(unsigned));
			LZOPipe lzopipe(LZOPipe::COMPRESS);
			lzopipe.Put_To(&bpipe);
			int comp_size = lzopipe.Put(palette, size);
			comp_size += lzopipe.End();
			delete [] palette;

			DebugString(
				"Compressed preview image is %d bytes\n",
				comp_size);
			RawFileClass file("Preview.bin");
			if (file.Is_Available()) {
				file.Delete();
			}
			file.Open(RawFileClass::WRITE);
			file.Write(&size, sizeof(size));
			file.Write(buffer, comp_size);
			file.Close();
			delete [] buffer;

			DebugString(
				"Calling Send_Remote_File to send the preview\n");
			Send_Remote_File(
				"Preview.bin", GAME_IPX, true, false);
			Ipx.Set_Timing(
				TIMER_SECOND / 2, -1, 10 * TIMER_SECOND);
		}
	}
}

// FUNCTION: GAMEMD 0x005E84D0
char * CalcRandomMapDigest(void)
{
	unsigned char * data = (unsigned char *)&RandomMapGen.SeedData.Biome;
	char description[sizeof(RandomMapGen.SeedData.MapDescription)];
	char * digest;
	int size;
	unsigned char *bytes;
	unsigned int val;
	unsigned int hibit;
	unsigned int checksum = 0;

	memcpy(description, RandomMapGen.SeedData.MapDescription, sizeof(description));

	// Exclude the localized description from the settings digest.
	size = (sizeof(RandomMapGen.SeedData) - offsetof(MapSeedClass, Biome));
	memset(RandomMapGen.SeedData.MapDescription, '\0', sizeof(description));

	while (size > 0) {
		hibit = checksum >> 31;
		if (size >= 4) {
			val = (*(unsigned int *)data);
			checksum <<= 1;
			checksum += val;
			checksum += hibit;
			data += sizeof(unsigned int);
			size -= sizeof(unsigned int);
		} else {
			val = 0;
			bytes = data;
			while (size) {
				val <<= 8;
				val |= (*bytes++);
				size--;
			}
			checksum <<= 1;
			checksum += val;
			checksum += hibit;
		}
	}

	digest = new char[12];
	sprintf(digest, "%08X", checksum);
	memcpy(RandomMapGen.SeedData.MapDescription, description, sizeof(description));
	return(digest);
}

// FUNCTION: GAMEMD 0x005E8590
int CreateRandomMap(void)
{
	int result;
	if (Session.Type == GAME_IPX) {
		result = Do_Random_Map_Dialog(Net2Callback);
	} else if (Session.Type == GAME_INTERNET) {
		result = Do_Random_Map_Dialog(WOL_Wait_Callback);
	} else if (Session.Type == GAME_MODEM || Session.Type == GAME_NULL_MODEM) {
		result = Do_Random_Map_Dialog(ModemHostCallback);
	} else {
		result = Do_Random_Map_Dialog(MapGen_Call_Back);
	}

	if (result != IDOK) {
		return(-1);
	}

	IsRandomMap = true;
	RandomMapGen.SeedData.Save(RANDOM_MAP_FILE_NAME);

	delete MultiplayerMapPreview;
	MultiplayerMapPreview = new MapPreviewClass;
	MultiplayerMapPreview->Read_PCX_Preview("RandMap.img");

	int index;
	bool found = false;
	for (index = 0; index < Session.Scenarios.Count(); index++) {
		if (Session.Scenarios[index]->Is_Random_Map()) {
			found = true;
			break;
		}
	}

	if (!found) {
		char * digest = CalcRandomMapDigest();
		MultiMission * map = new MultiMission(RANDOM_MAP_FILE_NAME, RandomMapGen.SeedData.MapDescription, digest, true, NULL, 2, 4);
		Session.Scenarios.Add(map);
		delete digest;
	} else {
		Session.Scenarios[index]->Set_Description(RandomMapGen.SeedData.MapDescription);
		MultiMission ** entry = &Session.Scenarios[index];
		(*entry)->Set_Digest(CalcRandomMapDigest());
	}

	return(index);
}

// FUNCTION: GAMEMD 0x005E8720
int __fastcall Is_Host_Name(wchar_t const * name)
{
	return(wcscmp(name, Session.GameName) == 0);
}

// FUNCTION: GAMEMD 0x005E8740
bool __fastcall Is_Host_Player(int index)
{
	return(wcscmp(Session.Players[index]->Name, Session.GameName) == 0);
}

// FUNCTION: GAMEMD 0x005E8760
bool Is_Host(void)
{
	wchar_t * name = Narrow_To_Wide(Session.Handle);
	return(wcscmp(name, Session.GameName) == 0);
}

// FUNCTION: GAMEMD 0x005E8780
int __fastcall Is_Local_Name(wchar_t const * name)
{
	return(wcscmp(name, Narrow_To_Wide(Session.Handle)) == 0);
}

// FUNCTION: GAMEMD 0x005E87A0
void Init_Lobby_Entries(void)
{
	if (OpenText == NULL) {
#line 4078 "D:\\ra2mdpost\\netshare.cpp"
		OpenText = StringTable::LoadString("GUI:Open", NULL, __FILE__, __LINE__);
#line 4079 "D:\\ra2mdpost\\netshare.cpp"
		ClosedText = StringTable::LoadString("GUI:Closed", NULL, __FILE__, __LINE__);
#line 4080 "D:\\ra2mdpost\\netshare.cpp"
		EasyAIText = StringTable::LoadString("GUI:AIEasy", NULL, __FILE__, __LINE__);
#line 4081 "D:\\ra2mdpost\\netshare.cpp"
		MediumAIText = StringTable::LoadString("GUI:AINormal", NULL, __FILE__, __LINE__);
#line 4082 "D:\\ra2mdpost\\netshare.cpp"
		HardAIText = StringTable::LoadString("GUI:AIHard", NULL, __FILE__, __LINE__);
#line 4083 "D:\\ra2mdpost\\netshare.cpp"
		WaitingText = StringTable::LoadString("GUI:Waiting", NULL, __FILE__, __LINE__);
#line 4084 "D:\\ra2mdpost\\netshare.cpp"
		ObserverText = StringTable::LoadString("GUI:OpenObserver", NULL, __FILE__, __LINE__);
	}
	if (LobbyOpenEntry == NULL) {
		LobbyOpenEntry = new NodeNameType;
		wcscpy(LobbyOpenEntry->Name, OpenText);
	}
	if (LobbyClosedEntry == NULL) {
		LobbyClosedEntry = new NodeNameType;
		wcscpy(LobbyClosedEntry->Name, ClosedText);
	}
	if (LobbyEasyAIEntry == NULL) {
		LobbyEasyAIEntry = new NodeNameType;
		wcscpy(LobbyEasyAIEntry->Name, EasyAIText);
	}
	if (LobbyNormalAIEntry == NULL) {
		LobbyNormalAIEntry = new NodeNameType;
		wcscpy(LobbyNormalAIEntry->Name, MediumAIText);
	}
	if (LobbyHardAIEntry == NULL) {
		LobbyHardAIEntry = new NodeNameType;
		wcscpy(LobbyHardAIEntry->Name, HardAIText);
	}
	if (LobbyWaitingEntry == NULL) {
		LobbyWaitingEntry = new NodeNameType;
		wcscpy(LobbyWaitingEntry->Name, WaitingText);
	}
	if (LobbyObserverEntry == NULL) {
		LobbyObserverEntry = new NodeNameType;
		wcscpy(LobbyObserverEntry->Name, ObserverText);
	}
}



wchar_t PreviousLobbyNameList[170];
wchar_t LobbyNameList[170];
char PreviousLobbyColorList[4 * MAX_PLAYERS + 1];
char LobbyColorList[4 * MAX_PLAYERS + 1];
char PreviousLobbyCountryList[4 * MAX_PLAYERS + 1];
char LobbyCountryList[4 * MAX_PLAYERS + 1];

// FUNCTION: GAMEMD 0x005E8A20
void Free_Slot_Nodes(void)
{
	if (LobbyOpenEntry != NULL) {
		delete LobbyOpenEntry;
		LobbyOpenEntry = NULL;
	}
	if (LobbyClosedEntry != NULL) {
		delete LobbyClosedEntry;
		LobbyClosedEntry = NULL;
	}
	if (LobbyEasyAIEntry != NULL) {
		delete LobbyEasyAIEntry;
		LobbyEasyAIEntry = NULL;
	}
	if (LobbyNormalAIEntry != NULL) {
		delete LobbyNormalAIEntry;
		LobbyNormalAIEntry = NULL;
	}
	if (LobbyHardAIEntry != NULL) {
		delete LobbyHardAIEntry;
		LobbyHardAIEntry = NULL;
	}
	if (LobbyWaitingEntry != NULL) {
		delete LobbyWaitingEntry;
		LobbyWaitingEntry = NULL;
	}
	if (LobbyObserverEntry != NULL) {
		delete LobbyObserverEntry;
		LobbyObserverEntry = NULL;
	}
	Clear_Vector(&Session.Players);
}

// FUNCTION: GAMEMD 0x005E8AE0
void Fill_Slots(void)
{
	int count = Get_Lobby_Slot_Limit();
	int i;
	for (i = 0; i < count; i++) {
		Session.Slots[i] = LobbyOpenEntry;
	}
	for (i = count; i < ARRAY_SIZE(Session.Slots); i++) {
		Session.Slots[i] = LobbyClosedEntry;
	}
}

// FUNCTION: GAMEMD 0x005E8B40
void Clear_Slot_Lists(void)
{
	PreviousLobbyColorList[0] = 0;
	LobbyColorList[0] = 0;
	PreviousLobbyCountryList[0] = 0;
	LobbyCountryList[0] = 0;
}

// FUNCTION: GAMEMD 0x005E8B60
void Reset_Slots(void)
{
	Fill_Slots();
	Session.LocalSlot = -1;
	Session.Options.Reset_AI();
	PreviousLobbyNameList[0] = L'\0';
	LobbyNameList[0] = L'\0';
}

// FUNCTION: GAMEMD 0x005E8BF0
NodeNameType * __fastcall Find_Node(wchar_t const * name)
{
	if (wcscmp(LobbyOpenEntry->Name, name) == 0) {
		return(LobbyOpenEntry);
	}
	if (wcscmp(LobbyClosedEntry->Name, name) == 0) {
		return(LobbyClosedEntry);
	}
	if (wcscmp(LobbyEasyAIEntry->Name, name) == 0) {
		return(LobbyEasyAIEntry);
	}
	if (wcscmp(LobbyNormalAIEntry->Name, name) == 0) {
		return(LobbyNormalAIEntry);
	}
	if (wcscmp(LobbyHardAIEntry->Name, name) == 0) {
		return(LobbyHardAIEntry);
	}
	if (wcscmp(LobbyWaitingEntry->Name, name) == 0) {
		return(LobbyWaitingEntry);
	}
	if (wcscmp(LobbyObserverEntry->Name, name) == 0) {
		return(LobbyObserverEntry);
	}
	int count = Session.Players.Count();
	for (int i = 0; i < count; i++) {
		NodeNameType * node = Session.Players[i];
		if (wcscmp(node->Name, name) == 0) {
			return(node);
		}
	}
	return(NULL);
}

// FUNCTION: GAMEMD 0x005E8D00
int __fastcall Find_Slot_By_Name(wchar_t const * name)
{
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		if (Session.Slots[i] != NULL && wcsicmp(name, Session.Slots[i]->Name) == 0) {
			return(i);
		}
	}
	return(-1);
}

// FUNCTION: GAMEMD 0x005E8D40
int Find_First_Player_Slot(void)
{
	if (!Session.Players.Count()) {
		return(-1);
	}
	return(Find_Slot_By_Name(Session.Players[0]->Name));
}

// FUNCTION: GAMEMD 0x005E8D90
void __fastcall Set_Slot(int slot, NodeNameType * name)
{
	Session.Slots[slot] = name;
}

// FUNCTION: GAMEMD 0x005E8DA0
void __fastcall Seat_First_Player(int slot)
{
	Session.LocalSlot = slot;
	Session.Slots[slot] = Session.Players[0];
}

Wstring __fastcall Slot_Tag(NodeNameType * slot);
WideWstring __fastcall Wstring_To_Wide(Wstring const & text);

// FUNCTION: GAMEMD 0x005E8DC0
void __fastcall Get_Slot_Names(wchar_t * buffer)
{
	buffer[0] = L'\0';
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		NodeNameType * slot = Session.Slots[i];
		WideWstring name;
		if (slot == NULL || slot == LobbyOpenEntry || slot == LobbyClosedEntry || slot == LobbyWaitingEntry || slot == LobbyObserverEntry || slot == LobbyEasyAIEntry || slot == LobbyNormalAIEntry || slot == LobbyHardAIEntry) {
			Wstring raw = Slot_Tag(slot);
			name = Wstring_To_Wide(raw);
		} else {
			name = slot->Name;
		}
		wcscat(buffer, name.get());
		wcscat(buffer, L",");
	}
}

int __fastcall Player_Side_Combo_ID(int slot);
int __fastcall Player_Color_Combo_ID(int slot);
int __fastcall Side_Combo_Data(HWND dialog, int id, int selection);
void __fastcall Fill_Side_Combo(HWND dialog, int id);
void __fastcall Fill_Observer_Combo(HWND dialog, int id);
void __fastcall Fill_Color_Combo(HWND dialog, int id);
void __fastcall Fill_Random_Color_Combo(HWND dialog, int id);
void __fastcall Select_Color_Combo(HWND dialog, int id, int wanted);
NodeNameType * __fastcall Slot_Tag_Node(WideWstring * name);

// FUNCTION: GAMEMD 0x005E8EA0
void __fastcall Set_Slot_Names(wchar_t * list)
{
	wchar_t text[170];
	bool observer[MAX_PLAYERS];
	int i;

	if (list[0] == L'\0') {
		return;
	}
	wcscpy(text, list);
	NodeNameType * obs = LobbyObserverEntry;
	NodeNameType * wait = LobbyWaitingEntry;
	NodeNameType * open = LobbyOpenEntry;
	NodeNameType * closed = LobbyClosedEntry;
	for (i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		NodeNameType * slot = Session.Slots[i];
		observer[i] = (slot == obs || (slot != NULL && slot != open && slot != closed && slot != wait && slot->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER));
	}
	Fill_Slots();

	i = 0;
	wchar_t * token = wcstok(text, L",");
	while (token != NULL) {
		NodeNameType * node;
		{
			WideWstring wide(token);
			node = Slot_Tag_Node(&wide);
		}
		if (node == NULL) {
			node = Find_Node(token);
			if (node == NULL) {
				node = LobbyWaitingEntry;
			}
		}
		if (node == LobbyObserverEntry || (node != NULL && node != LobbyOpenEntry && node != LobbyClosedEntry && node != LobbyWaitingEntry && node != LobbyEasyAIEntry && node != LobbyNormalAIEntry && node != LobbyHardAIEntry && node->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER)) {
			HWND dialog = WS_Find_Dialog(IDD_WOL_GAMEOPT);
			if (dialog == NULL) {
				dialog = WS_Find_Dialog(IDD_WOL_GUEST);
				if (dialog == NULL) {
					dialog = WS_Find_Dialog(IDD_MPLAYER_HOST);
					if (dialog == NULL) {
						dialog = WS_Find_Dialog(IDD_MPLAYER_GUEST);
					}
				}
			}
			if (!observer[i]) {
				Session.Slots[i] = node;
				Fill_Observer_Combo(dialog, Player_Side_Combo_ID(i));
				int id;
				if (i == 0) {
					id = IDC_PLAYER1;
				} else if (i == 1) {
					id = IDC_PLAYER2;
				} else if (i == 2) {
					id = IDC_PLAYER3;
				} else if (i == 3) {
					id = IDC_PLAYER4;
				} else if (i == 4) {
					id = IDC_PLAYER5;
				} else if (i == 5) {
					id = IDC_PLAYER6;
				} else if (i == 6) {
					id = IDC_PLAYER7;
				} else if (i == 7) {
					id = IDC_PLAYER8;
				} else {
					id = -1;
				}
				SendMessage(GetDlgItem(dialog, id), OD_DRAWDISABLED, 0, TRUE);
				int combo = Player_Color_Combo_ID(i);
				Fill_Random_Color_Combo(dialog, combo);
				Select_Color_Combo(dialog, combo, LOBBY_COLOR_OBSERVER);
			}
		} else {
			HWND dialog = WS_Find_Dialog(IDD_WOL_GAMEOPT);
			if (dialog == NULL) {
				dialog = WS_Find_Dialog(IDD_WOL_GUEST);
				if (dialog == NULL) {
					dialog = WS_Find_Dialog(IDD_MPLAYER_HOST);
					if (dialog == NULL) {
						dialog = WS_Find_Dialog(IDD_MPLAYER_GUEST);
					}
				}
			}
			if (observer[i]) {
				int combo = Player_Side_Combo_ID(i);
				if (Side_Combo_Data(dialog, combo, -1) == LOBBY_OBSERVER) {
					Fill_Side_Combo(dialog, combo);
					int id;
					if (i == 0) {
						id = IDC_PLAYER1;
					} else if (i == 1) {
						id = IDC_PLAYER2;
					} else if (i == 2) {
						id = IDC_PLAYER3;
					} else if (i == 3) {
						id = IDC_PLAYER4;
					} else if (i == 4) {
						id = IDC_PLAYER5;
					} else if (i == 5) {
						id = IDC_PLAYER6;
					} else if (i == 6) {
						id = IDC_PLAYER7;
					} else if (i == 7) {
						id = IDC_PLAYER8;
					} else {
						id = -1;
					}
					SendMessage(GetDlgItem(dialog, id), OD_DRAWDISABLED, 0, FALSE);
					combo = Player_Color_Combo_ID(i);
					Fill_Color_Combo(dialog, combo);
					Select_Color_Combo(dialog, combo, LOBBY_RANDOM);
				}
			}
		}
		Session.Slots[i] = node;
		i++;
		token = wcstok(NULL, L",");
	}
}

// FUNCTION: GAMEMD 0x005E9240
int __fastcall Assign_Slot(NodeNameType * node)
{
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		NodeNameType * slot = Session.Slots[i];
		if ((slot == LobbyOpenEntry && node->Slot.ModeTeamIndex != MODE_TEAM_OBSERVER) || (slot == LobbyObserverEntry && node->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER)) {
			Session.Slots[i] = node;
			return(i);
		}
	}
	return(-1);
}

// FUNCTION: GAMEMD 0x005E9290
void __fastcall Release_Slot_By_Address(IPXAddressClass * address)
{
	int limit;

	if (Session.Type == GAME_INTERNET) {
		if (Is_Current_Channel_Tournament() && !Is_Current_Channel_Flag_8()) {
			limit = 2;
		} else {
			limit = WOL_MAX_PLAYERS;
		}
	} else {
		limit = MAX_PLAYERS;
	}
	if (!LobbyObserverSlot && limit < MAX_PLAYERS - 1) {
		limit++;
	}
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		NodeNameType * slot = Session.Slots[i];
		if (slot->Address == *address) {
			if (Session.Slots[i]->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER) {
				Session.Slots[i] = LobbyObserverEntry;
			} else {
				NodeNameType * open = LobbyOpenEntry;
				if (i >= limit) {
					open = LobbyClosedEntry;
				}
				Session.Slots[i] = open;
			}
			return;
		}
	}
}

// FUNCTION: GAMEMD 0x005E9340
void __fastcall Release_Slot_By_Name(char const * name)
{
	int limit;

	if (Session.Type == GAME_INTERNET) {
		if (Is_Current_Channel_Tournament() && !Is_Current_Channel_Flag_8()) {
			limit = 2;
		} else {
			limit = WOL_MAX_PLAYERS;
		}
	} else {
		limit = MAX_PLAYERS;
	}
	if (!LobbyObserverSlot && limit < MAX_PLAYERS - 1) {
		limit++;
	}
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		if (Session.Slots[i] && stricmp(name, Wide_To_Narrow(Session.Slots[i]->Name)) == 0) {
			if (Session.Slots[i]->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER) {
				Session.Slots[i] = LobbyObserverEntry;
			} else {
				NodeNameType * open = LobbyOpenEntry;
				if (i >= limit) {
					open = LobbyClosedEntry;
				}
				Session.Slots[i] = open;
			}
			return;
		}
	}
}

// FUNCTION: GAMEMD 0x005E93F0
bool __fastcall Is_Real_Player(NodeNameType * slot)
{
	return(slot != NULL && slot != LobbyOpenEntry && slot != LobbyClosedEntry && slot != LobbyWaitingEntry && slot != LobbyObserverEntry && slot != LobbyEasyAIEntry && slot != LobbyNormalAIEntry && slot != LobbyHardAIEntry);
}

// FUNCTION: GAMEMD 0x005E9440
bool __fastcall Is_AI_Entry(NodeNameType * slot)
{
	return(slot != NULL && (slot == LobbyEasyAIEntry || slot == LobbyNormalAIEntry || slot == LobbyHardAIEntry));
}

// FUNCTION: GAMEMD 0x005E9470
bool __fastcall Is_Seated_Entry(NodeNameType * slot)
{
	return(slot != NULL && slot != LobbyOpenEntry && slot != LobbyClosedEntry && slot != LobbyObserverEntry && slot != LobbyWaitingEntry);
}

// FUNCTION: GAMEMD 0x005E94A0
int __fastcall Get_AI_Difficulty(NodeNameType * slot)
{
	int result = -1;

	if (slot == LobbyEasyAIEntry) {
		return(DIFF_HARD);
	}
	if (slot == LobbyNormalAIEntry) {
		return(DIFF_NORMAL);
	}
	if (slot == LobbyHardAIEntry) {
		result = DIFF_EASY;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x005E94D0
int Count_AI_Slots(void)
{
	int count = 0;

	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		if (Is_AI_Entry(Session.Slots[i])) {
			count++;
		}
	}
	return(count);
}

// FUNCTION: GAMEMD 0x005E9510
bool Slots_Filled(void)
{
	int count = (Session.MaxPlayers < Session.ScenarioMaxPlayers) ? Session.MaxPlayers : Session.ScenarioMaxPlayers;
	int i;

	for (i = 0; i < count; i++) {
		if (Session.Slots[i] == LobbyOpenEntry) {
			return(false);
		}
	}
	if (!LobbyObserverSlot && count < MAX_PLAYERS && Session.Slots[count] == LobbyOpenEntry) {
		return(false);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005E9560
bool No_Observer_Slot(void)
{
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		if (Session.Slots[i] == LobbyObserverEntry) {
			return(false);
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005E9580
bool Seated_Observer(void)
{
	int index = LobbyObserverSlot;
	NodeNameType * open = LobbyOpenEntry;
	NodeNameType * closed = LobbyClosedEntry;

	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		NodeNameType * slot = Session.Slots[i];
		if (slot && slot != open && slot != closed && slot != LobbyObserverEntry && slot != LobbyWaitingEntry && i == index && slot->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER) {
			return(true);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005E95E0
bool Channel_Full(void)
{
	int count = (Session.MaxPlayers < Session.ScenarioMaxPlayers) ? Session.MaxPlayers : Session.ScenarioMaxPlayers;

	int players = Session.Players.Count();

	if (players - Seated_Observer() > count) {
		DebugString("Channel full - Session.ScenarioMaxPlayers = %d\n", Session.ScenarioMaxPlayers);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005E96A0
bool __fastcall Is_Color_Taken(int id)
{
	if (id != LOBBY_RANDOM) {
		for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
			NodeNameType * slot = Session.Slots[i];
			if (Is_Real_Player(slot) && slot->Get_Color() == id) {
				return(true);
			}
		}
		for (int j = 0; j < ARRAY_SIZE(Session.Options.AISlots.Colors); j++) {
			if (Session.Options.AISlots.Colors[j] == id) {
				return(true);
			}
		}
	}
	return(false);
}


// FUNCTION: GAMEMD 0x005E9720
bool __fastcall Is_Start_Taken(int id)
{
	if (id != LOBBY_RANDOM) {
		for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
			NodeNameType * slot = Session.Slots[i];
			if (Is_Real_Player(slot) && slot->Get_Start() == id) {
				return(true);
			}
		}
		for (int j = 0; j < ARRAY_SIZE(Session.Options.AISlots.Starts); j++) {
			if (Session.Options.AISlots.Starts[j] == id) {
				return(true);
			}
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005E97A0
int __fastcall Get_Entry_Kind(NodeNameType * slot)
{
	if (slot == LobbyOpenEntry) return(SLOT_KIND_OPEN);
	if (slot == LobbyClosedEntry) return(SLOT_KIND_CLOSED);
	if (slot == LobbyEasyAIEntry) return(SLOT_KIND_EASY_AI);
	if (slot == LobbyNormalAIEntry) return(SLOT_KIND_NORMAL_AI);
	if (slot == LobbyHardAIEntry) return(SLOT_KIND_HARD_AI);
	if (slot == LobbyObserverEntry) return(SLOT_KIND_OBSERVER);
	return(SLOT_KIND_OPEN);
}

// FUNCTION: GAMEMD 0x005E9800
NodeNameType * __fastcall Get_Kind_Entry(int kind)
{
	if (kind == SLOT_KIND_OPEN) return(LobbyOpenEntry);
	if (kind == SLOT_KIND_CLOSED) return(LobbyClosedEntry);
	if (kind == SLOT_KIND_EASY_AI) return(LobbyEasyAIEntry);
	if (kind == SLOT_KIND_NORMAL_AI) return(LobbyNormalAIEntry);
	if (kind == SLOT_KIND_HARD_AI) return(LobbyHardAIEntry);
	if (kind == SLOT_KIND_OBSERVER) return(LobbyObserverEntry);
	return(NULL);
}

// FUNCTION: GAMEMD 0x005E9850
void Clear_Accept_States(void)
{
	if (WS_Top_Window_ID() != IDD_MPLAYER_HOST) {
		HWND window = WS_Find_Dialog(IDD_WOL_GAMEOPT);
		if (!window) {
			window = WS_Find_Dialog(IDD_WOL_GUEST);
			if (!window) {
				window = WS_Find_Dialog(IDD_MPLAYER_HOST);
				if (!window) {
					window = WS_Find_Dialog(IDD_MPLAYER_GUEST);
				}
			}
		}
		EnableWindow(GetDlgItem(window, IDC_ACCEPT), TRUE);
	}
	int count = Session.Players.Count();
	for (int i = 0; i < count; i++) {
		if (wcscmp(Session.Players[i]->Name, Session.GameName) != 0 && Session.Players[i]->Slot.Status) {
			Session.Players[i]->Slot.Status = 0;
		}
	}
}

// FUNCTION: GAMEMD 0x005E98F0
int __fastcall Slot_Control_Id(int slot)
{
	if (slot == 0) return(IDC_PLAYER1);
	if (slot == 1) return(IDC_PLAYER2);
	if (slot == 2) return(IDC_PLAYER3);
	if (slot == 3) return(IDC_PLAYER4);
	if (slot == 4) return(IDC_PLAYER5);
	if (slot == 5) return(IDC_PLAYER6);
	if (slot == 6) return(IDC_PLAYER7);
	if (slot == 7) return(IDC_PLAYER8);
	return(-1);
}

// FUNCTION: GAMEMD 0x005E9950
int __fastcall Control_Slot(int id)
{
	if (id == IDC_PLAYER1) return(0);
	if (id == IDC_PLAYER2) return(1);
	if (id == IDC_PLAYER3) return(2);
	if (id == IDC_PLAYER4) return(3);
	if (id == IDC_PLAYER5) return(4);
	if (id == IDC_PLAYER6) return(5);
	if (id == IDC_PLAYER7) return(WOL_MAX_PLAYERS);
	if (id == IDC_PLAYER8) return(7);
	return(-1);
}

// FUNCTION: GAMEMD 0x005E99C0
wchar_t const * __fastcall Entry_Type_Name(NodeNameType * slot)
{
	if (slot == LobbyOpenEntry) {
#line 4948 "D:\\ra2mdpost\\netshare.cpp"
		return(StringTable::LoadString("STT:PlayerOpen", NULL, __FILE__, __LINE__));
	}
	if (slot == LobbyClosedEntry) {
#line 4950 "D:\\ra2mdpost\\netshare.cpp"
		return(StringTable::LoadString("STT:PlayerClosed", NULL, __FILE__, __LINE__));
	}
	if (slot == LobbyEasyAIEntry) {
#line 4952 "D:\\ra2mdpost\\netshare.cpp"
		return(StringTable::LoadString("STT:PlayerDumbAI", NULL, __FILE__, __LINE__));
	}
	if (slot == LobbyNormalAIEntry) {
#line 4954 "D:\\ra2mdpost\\netshare.cpp"
		return(StringTable::LoadString("STT:PlayerSmartAI", NULL, __FILE__, __LINE__));
	}
	if (slot == LobbyHardAIEntry) {
#line 4956 "D:\\ra2mdpost\\netshare.cpp"
		return(StringTable::LoadString("STT:PlayerGeniusAI", NULL, __FILE__, __LINE__));
	}
	if (slot == LobbyObserverEntry) {
#line 4958 "D:\\ra2mdpost\\netshare.cpp"
		return(StringTable::LoadString("STT:PlayerOpenObserver", NULL, __FILE__, __LINE__));
	}
#line 4960 "D:\\ra2mdpost\\netshare.cpp"
	return(StringTable::LoadString("STT:PlayerHuman", NULL, __FILE__, __LINE__));
}

// FUNCTION: GAMEMD 0x005E9AA0
void __fastcall Select_Combo_By_Data(HWND dialog, int id, int data)
{
	HWND item = GetDlgItem(dialog, id);
	ShowWindow(item, SW_HIDE);
	int count = SendDlgItemMessage(dialog, id, CB_GETCOUNT, 0, 0);
	for (int i = 0; i < count; i++) {
		if (SendDlgItemMessage(dialog, id, CB_GETITEMDATA, i, 0) == data) {
			SendDlgItemMessage(dialog, id, CB_SETCURSEL, i, 0);
			break;
		}
	}
	ShowWindow(item, SW_SHOW);
}

// FUNCTION: GAMEMD 0x005E9B20
NodeNameType * __fastcall Combo_Selected_Data(HWND dialog, int id, int index)
{
	if (index == -1) {
		index = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
	}
	int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, index, 0);
	return((data == CB_ERR) ? NULL : (NodeNameType *)data);
}

int __fastcall Side_Combo_Player(int id);
int __fastcall Color_Combo_Data(HWND dialog, int id, int index);
int __fastcall Color_Combo_Player(int id);
void __fastcall Color_Combo_Changed(HWND dialog, int id);
int __fastcall Start_Combo_Data(HWND dialog, int id, int index);
int __fastcall Start_Combo_Player(int id);
void __fastcall Start_Combo_Changed(HWND dialog, int id);

// FUNCTION: GAMEMD 0x005E9B60
void __fastcall Set_Slot_Country(HWND dialog, int combo)
{
	int country = Side_Combo_Data(dialog, combo, -1);
	int slot = Side_Combo_Player(combo);
	if (slot == Session.LocalSlot) {
		Session.Set_Side(country, false);
		if (Session.Players.Count()) {
			Session.Players[0]->Set_Country(country);
		}
		return;
	}
	NodeNameType * node = Session.Slots[slot];
	if (node && (node == LobbyEasyAIEntry || node == LobbyNormalAIEntry || node == LobbyHardAIEntry)) {
		Session.Options.AISlots.Countries[slot] = country;
		return;
	}
	Session.Options.AISlots.Countries[slot] = -1;
	Session.Options.AISlots.Difficulties[slot] = -1;
	Session.Options.AISlots.Colors[slot] = -1;
}

// FUNCTION: GAMEMD 0x005E9C00
void __fastcall Set_Slot_Color(HWND dialog, int combo)
{
	int color = Color_Combo_Data(dialog, combo, -1);
	int slot = Color_Combo_Player(combo);
	if (slot == Session.LocalSlot) {
		Color_Combo_Changed(dialog, combo);
		if (Is_Color_Taken(color)) {
			color = LOBBY_RANDOM;
		}
		Session.Set_Color(color, false);
		if (Session.Players.Count()) {
			Session.Players[0]->Set_Color(color);
		}
		return;
	}
	Session.Options.AISlots.Colors[slot] = color;
}

// FUNCTION: GAMEMD 0x005E9CE0
void __fastcall Set_Slot_Start(HWND dialog, int combo)
{
	int start = Start_Combo_Data(dialog, combo, -1);
	int slot = Start_Combo_Player(combo);
	if (slot == Session.LocalSlot) {
		Start_Combo_Changed(dialog, combo);
		if (Is_Start_Taken(start)) {
			start = LOBBY_RANDOM;
		}
		if (Session.Players.Count()) {
			Session.Players[0]->Set_Start(start);
		}
		return;
	}
	Session.Options.AISlots.Starts[slot] = start;
}

void __fastcall Refill_Slot_Combos(HWND dialog);
void Store_Slot_Pings(void);
void __fastcall Get_Slot_Colors(char * buffer);
void __fastcall Get_Slot_Starts(char * buffer);
void __fastcall Get_Slot_Teams(char * buffer);
void __fastcall Refresh_Slot_Colors(HWND dialog);
void __fastcall Refresh_Slot_Starts(HWND dialog);
void __fastcall Refresh_Slot_Teams(HWND dialog);
char LobbyStartPositionList[4 * MAX_PLAYERS + 1];
char PreviousLobbyStartPositionList[4 * MAX_PLAYERS + 1];
char LobbyAllianceList[4 * MAX_PLAYERS + 1];
char PreviousLobbyAllianceList[4 * MAX_PLAYERS + 1];
int __fastcall Player_Control_ID(int index);
Surface * __fastcall Country_Flag(int index);
int __fastcall Slot_Country(int index);
int __fastcall Slot_Color(int index);
int __fastcall Slot_Start(int index);
int __fastcall Slot_Team(int index);
int __fastcall Team_Combo_Data(HWND dialog, int id, int index);
int __fastcall Team_Combo_Player(int id);
void __fastcall Select_Team_Combo(HWND dialog, int id, int value);
int __fastcall Player_Team_Combo_ID(int id);
int __fastcall Player_Start_Combo_ID(int id);
void __fastcall Select_Side_Combo(HWND dialog, int id, int value);
void __fastcall Select_Start_Combo(HWND dialog, int id, int value);

// FUNCTION: GAMEMD 0x005E9DB0
void __fastcall Set_Slot_Team(HWND dialog, int combo)
{
	int value = Team_Combo_Data(dialog, combo, -1);
	int slot = Team_Combo_Player(combo);
	if (slot == Session.LocalSlot) {
		Select_Team_Combo(dialog, combo, value);
		if (Session.Players.Count()) {
			Session.Players[0]->Set_Team(value);
		}
		return;
	}
	Session.Options.AISlots.Allies[slot] = value;
}

// FUNCTION: GAMEMD 0x005E9E00
void __fastcall Set_Slot_Teams(HWND dialog)
{
	for (int i = 0; i < MAX_PLAYERS; i++) {
		int combo = Player_Team_Combo_ID(i);
		int value = Team_Combo_Data(dialog, combo, -1);
		int slot = Team_Combo_Player(combo);
		if (slot == Session.LocalSlot) {
			Select_Team_Combo(dialog, combo, value);
			if (Session.Players.Count()) {
				Session.Players[0]->Set_Team(value);
			}
		} else {
			Session.Options.AISlots.Allies[slot] = value;
		}
	}
}

// FUNCTION: GAMEMD 0x005E9E70
void __fastcall Update_Slot_Controls(HWND dialog, int slot, bool enable)
{
	int country = Player_Side_Combo_ID(slot);
	int color = Player_Color_Combo_ID(slot);
	int start = Player_Start_Combo_ID(slot);
	int team = Player_Team_Combo_ID(slot);

	if (LobbyObserverSlot >= 0 && slot == LobbyObserverSlot && (Session.Slots[slot] == LobbyObserverEntry || slot == 0 || Session.Slots[slot]->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER)) {
		Select_Side_Combo(dialog, country, LOBBY_OBSERVER);
		Select_Color_Combo(dialog, color, LOBBY_RANDOM);
		Select_Start_Combo(dialog, start, LOBBY_RANDOM);
		Select_Team_Combo(dialog, team, LOBBY_RANDOM);
		HWND item = GetDlgItem(dialog, country);
		EnableWindow(item, FALSE);
		item = GetDlgItem(dialog, color);
		EnableWindow(item, FALSE);
		ShowWindow(item, SW_HIDE);
		item = GetDlgItem(dialog, start);
		EnableWindow(item, FALSE);
		ShowWindow(item, SW_HIDE);
		item = GetDlgItem(dialog, team);
		EnableWindow(item, FALSE);
		ShowWindow(item, SW_HIDE);
		return;
	}
	if (!enable) {
		Select_Side_Combo(dialog, country, LOBBY_RANDOM);
		Select_Color_Combo(dialog, color, LOBBY_RANDOM);
		Select_Start_Combo(dialog, start, LOBBY_RANDOM);
		Select_Team_Combo(dialog, team, LOBBY_RANDOM);
	}
	HWND countryItem = GetDlgItem(dialog, country);
	EnableWindow(countryItem, enable);
	HWND colorItem = GetDlgItem(dialog, color);
	EnableWindow(colorItem, enable);
	HWND startItem = GetDlgItem(dialog, start);
	EnableWindow(startItem, enable);
	HWND teamItem = GetDlgItem(dialog, team);
	if (enable && Session.MPGameMode && !Session.MPGameMode->AlliesAllowed) {
		EnableWindow(teamItem, FALSE);
	} else {
		EnableWindow(teamItem, enable);
	}

	int limit = Scenario_Slot_Limit(Session.Options.ScenarioIndex);
	if (!LobbyObserverSlot && limit < MAX_PLAYERS - 1) {
		limit++;
	}
	if (slot < limit || slot == LobbyObserverSlot) {
		ShowWindow(colorItem, SW_SHOW);
		ShowWindow(startItem, SW_SHOW);
		if (Session.Type != GAME_INTERNET || !Is_Current_Channel_Flag_8()) {
			ShowWindow(teamItem, SW_SHOW);
		}
	}
}

static inline int Slot_Ctrl(int i)
{
	return(Slot_Control_Id(i));
}

// FUNCTION: GAMEMD 0x005EA0D0
void __fastcall Unlock_Slots(HWND dialog, int slot)
{
	for (int i = 0; i < MAX_PLAYERS; i++) {
		HWND item = GetDlgItem(dialog, Slot_Control_Id(i));
		EnableWindow(item, TRUE);
		Update_Slot_Controls(dialog, i, false);
	}
	Update_Slot_Controls(dialog, slot, true);
}

// FUNCTION: GAMEMD 0x005EA180
void __fastcall Lock_Slots(HWND dialog, int slot)
{
	for (int i = 0; i < MAX_PLAYERS; i++) {
		HWND item = GetDlgItem(dialog, Slot_Control_Id(i));
		EnableWindow(item, FALSE);
		Update_Slot_Controls(dialog, i, false);
	}
	HWND last = GetDlgItem(dialog, Slot_Control_Id(slot));
	EnableWindow(last, TRUE);
	Update_Slot_Controls(dialog, slot, true);
}

#include "srfcache.h"
#include "slotmode.hh"
void __fastcall Set_Control_Image(HWND item, Surface * surface);
int __fastcall Slot_Color_Control_Id(int index);
int __fastcall Is_Slot_Ready(int index);

// FUNCTION: GAMEMD 0x005EA2A0
void __fastcall Refresh_Slot_Images(HWND dialog)
{
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		int item_id = Slot_Color_Control_Id(i);
		HWND item = GetDlgItem(dialog, item_id);
		Surface * surface = NULL;
		NodeNameType * node = Session.Slots[i];
		if (Is_Real_Player(node) && !wcscmp(node->Name, Session.GameName)) {
			surface = SurfaceCache.GetSurface(NetShareHostPCX, NULL);
		} else if (Is_Slot_Ready(i) == 1) {
			surface = SurfaceCache.GetSurface(NetShareAcceptPCX, NULL);
		}
		Set_Control_Image(item, surface);
	}
}

int __fastcall Player_Side_Combo_ID(int index);

static inline void Update_Country_Flags(HWND dialog)
{
	for (int i = 0; i < MAX_PLAYERS; i++) {
		int item_id = Player_Control_ID(i);
		HWND item = GetDlgItem(dialog, item_id);
		Surface * flag = Country_Flag(Slot_Country(i));
		Set_Control_Image(item, flag);
	}
}

static inline void Update_Country_Combos(HWND dialog)
{
	for (int i = 0; i < MAX_PLAYERS; i++) {
		int const id = Player_Side_Combo_ID(i);
		Select_Side_Combo(dialog, id, Slot_Country(i));
	}
}

static inline bool Country_List_Changed(void)
{
	strcpy(PreviousLobbyCountryList, LobbyCountryList);
	LobbyCountryList[0] = '\0';
	for (int i = 0; i < MAX_PLAYERS; i++) {
		char text[4];
		sprintf(text, "%d,", Slot_Country(i));
		strcat(LobbyCountryList, text);
	}
	return(strcmp(PreviousLobbyCountryList, LobbyCountryList) != 0);
}

// FUNCTION: GAMEMD 0x005EA3E0
void __fastcall Refresh_Slot_Settings(HWND dialog, bool full)
{
	if (full) {
		Refill_Slot_Combos(dialog);
		Update_Country_Flags(dialog);
		Update_Country_Combos(dialog);
		Refresh_Slot_Colors(dialog);
		Refresh_Slot_Starts(dialog);
		Refresh_Slot_Teams(dialog);
		Refresh_Slot_Images(dialog);
		if (Session.Type == GAME_INTERNET) {
			Store_Slot_Pings();
		}
		if (Session.MPGameMode) {
			Session.MPGameMode->RefreshDifficultySlider(dialog);
		}
		return;
	}
	if (Session.MPGameMode) {
		Session.MPGameMode->RefreshDifficultySlider(dialog);
	}
	Refresh_Slot_Images(dialog);
	wcscpy(PreviousLobbyNameList, LobbyNameList);
	Get_Slot_Names(LobbyNameList);
	if (wcscmp(PreviousLobbyNameList, LobbyNameList) != 0) {
		Refill_Slot_Combos(dialog);
		if (Session.Type == GAME_INTERNET) {
			Store_Slot_Pings();
		}
	}
	Update_Country_Flags(dialog);
	if (Country_List_Changed()) {
		Update_Country_Combos(dialog);
	}
	strcpy(PreviousLobbyColorList, LobbyColorList);
	Get_Slot_Colors(LobbyColorList);
	if (strcmp(PreviousLobbyColorList, LobbyColorList) != 0) {
		Refresh_Slot_Colors(dialog);
	}
	strcpy(PreviousLobbyStartPositionList, LobbyStartPositionList);
	Get_Slot_Starts(LobbyStartPositionList);
	if (strcmp(PreviousLobbyStartPositionList, LobbyStartPositionList) != 0) {
		Refresh_Slot_Starts(dialog);
	}
	strcpy(PreviousLobbyAllianceList, LobbyAllianceList);
	Get_Slot_Teams(LobbyAllianceList);
	if (strcmp(PreviousLobbyAllianceList, LobbyAllianceList) != 0) {
		Refresh_Slot_Teams(dialog);
	}
}

// FUNCTION: GAMEMD 0x005EA8E0
int __fastcall Is_Slot_Ready(int index)
{
	int result = 0;
	NodeNameType * node = Session.Slots[index];
	if ((node && (node == LobbyEasyAIEntry || node == LobbyNormalAIEntry || node == LobbyHardAIEntry)) || node->Slot.Status == 1) {
		result = 1;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x005EA920
int __fastcall Slot_Country(int index)
{
	int result = LOBBY_RANDOM;
	NodeNameType * node = Session.Slots[index];
	if (Session.MPGameMode && (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET)) {
		result = Session.MPGameMode->DefaultCountry();
	}
	if (node && (node == LobbyEasyAIEntry || node == LobbyNormalAIEntry || node == LobbyHardAIEntry)) {
		return(Session.Options.AISlots.Countries[index]);
	}
	if (node == LobbyOpenEntry || node == LobbyClosedEntry || node == LobbyWaitingEntry) {
		return(result);
	}
	if (node == LobbyObserverEntry) {
		return(LOBBY_OBSERVER);
	}
	return(node->Get_Country());
}

// FUNCTION: GAMEMD 0x005EA9B0
int __fastcall Slot_Color(int index)
{
	NodeNameType * node = Session.Slots[index];
	if (node && (node == LobbyEasyAIEntry || node == LobbyNormalAIEntry || node == LobbyHardAIEntry)) {
		return(Session.Options.AISlots.Colors[index]);
	}
	if (node == LobbyOpenEntry) {
		return(LOBBY_RANDOM);
	}
	if (node == LobbyClosedEntry) {
		return(LOBBY_RANDOM);
	}
	if (node == LobbyWaitingEntry) {
		return(LOBBY_RANDOM);
	}
	if (node == LobbyObserverEntry) {
		return(LOBBY_RANDOM);
	}
	return(node->Get_Color());
}

// FUNCTION: GAMEMD 0x005EAA10
int __fastcall Slot_Start(int index)
{
	NodeNameType * node = Session.Slots[index];
	if (node && (node == LobbyEasyAIEntry || node == LobbyNormalAIEntry || node == LobbyHardAIEntry)) {
		return(Session.Options.AISlots.Starts[index]);
	}
	if (node == LobbyOpenEntry) {
		return(LOBBY_RANDOM);
	}
	if (node == LobbyClosedEntry) {
		return(LOBBY_RANDOM);
	}
	if (node == LobbyWaitingEntry) {
		return(LOBBY_RANDOM);
	}
	if (node == LobbyObserverEntry) {
		return(LOBBY_RANDOM);
	}
	return(node->Get_Start());
}

// FUNCTION: GAMEMD 0x005EAA70
int __fastcall Slot_Team(int index)
{
	NodeNameType * node = Session.Slots[index];
	if (node && (node == LobbyEasyAIEntry || node == LobbyNormalAIEntry || node == LobbyHardAIEntry)) {
		return(Session.Options.AISlots.Allies[index]);
	}
	if (node == LobbyOpenEntry) {
		return(LOBBY_RANDOM);
	}
	if (node == LobbyClosedEntry) {
		return(LOBBY_RANDOM);
	}
	if (node == LobbyWaitingEntry) {
		return(LOBBY_RANDOM);
	}
	if (node == LobbyObserverEntry) {
		return(LOBBY_RANDOM);
	}
	return(node->Get_Team());
}



// FUNCTION: GAMEMD 0x005EAAD0
int __fastcall Slot_Color_Control_Id(int index)
{
	if (index == 0) return(IDC_READY1);
	if (index == 1) return(IDC_READY2);
	if (index == 2) return(IDC_READY3);
	if (index == 3) return(IDC_READY4);
	if (index == 4) return(IDC_READY5);
	if (index == 5) return(IDC_READY6);
	if (index == 6) return(IDC_READY7);
	if (index == 7) return(IDC_READY8);
	return(-1);
}

// FUNCTION: GAMEMD 0x005EAB30
void __fastcall Get_Slot_Colors(char * buffer)
{
	buffer[0] = '\0';
	for (int i = 0; i < MAX_PLAYERS; i++) {
		char text[4];
		sprintf(text, "%d,", Slot_Color(i));
		strcat(buffer, text);
	}
}

// FUNCTION: GAMEMD 0x005EAC00
void __fastcall Get_Slot_Starts(char * buffer)
{
	buffer[0] = '\0';
	for (int i = 0; i < MAX_PLAYERS; i++) {
		char text[4];
		sprintf(text, "%d,", Slot_Start(i));
		strcat(buffer, text);
	}
}

// FUNCTION: GAMEMD 0x005EACD0
void __fastcall Get_Slot_Teams(char * buffer)
{
	buffer[0] = '\0';
	for (int i = 0; i < MAX_PLAYERS; i++) {
		char text[4];
		sprintf(text, "%d,", Slot_Team(i));
		strcat(buffer, text);
	}
}

// FUNCTION: GAMEMD 0x005EADA0
void __fastcall Refresh_Slot_Starts(HWND dialog)
{
	for (int i = 0; i < MAX_PLAYERS; i++) {
		int id = Player_Start_Combo_ID(i);
		Select_Start_Combo(dialog, id, Slot_Start(i));
	}
}

// FUNCTION: GAMEMD 0x005EAE40
void __fastcall Refresh_Slot_Teams(HWND dialog)
{
	for (int i = 0; i < MAX_PLAYERS; i++) {
		int id = Player_Team_Combo_ID(i);
		Select_Team_Combo(dialog, id, Slot_Team(i));
	}
}

// FUNCTION: GAMEMD 0x005EAEE0
void __fastcall Refresh_Slot_Colors(HWND dialog)
{
	int const self = Find_First_Player_Slot();
	if (self != -1) {
		int const id = Player_Color_Combo_ID(self);
		Select_Color_Combo(dialog, id, Slot_Color(self));
	}
	for (int i = 0; i < MAX_PLAYERS; i++) {
		if (i != self) {
			int const id = Player_Color_Combo_ID(i);
			Select_Color_Combo(dialog, id, Slot_Color(i));
		}
	}
}


static inline void AddEntry(HWND combo, wchar_t const * text, NodeNameType * const & data)
{
	int index = SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)text);
	SendMessage(combo, CB_SETITEMDATA, index, (LPARAM)data);
}

// FUNCTION: GAMEMD 0x005EB060
void __fastcall Refill_Slot_Combos(HWND dialog)
{
	bool aiAllowed = (Session.MPGameMode == NULL || Session.MPGameMode->AreAIPlayersAllowed()) && !Is_Current_Channel_Tournament();
	int limit = Get_Lobby_Slot_Limit();
	if (!LobbyObserverSlot) {
		if (aiAllowed || limit < Get_Lobby_Slot_Limit_Plus_One()) {
			limit++;
		}
	}
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		bool capped = false;
		if (i == LobbyObserverSlot) {
			int count = Scenario_Slot_Limit(Session.Options.ScenarioIndex);
			if (i > count) {
				NodeNameType * node = Session.Slots[i];
				if (node != LobbyOpenEntry) {
					if (node == NULL || (node != LobbyEasyAIEntry && node != LobbyNormalAIEntry && node != LobbyHardAIEntry)) {
						capped = true;
					}
				}
			}
			if (i == LobbyObserverSlot) {
				if (Session.MPGameMode != NULL) {
					Session.MPGameMode->AreObserversAllowed();
				}
			}
		}
		int id = Slot_Control_Id(i);
		HWND combo = GetDlgItem(dialog, id);
		bool wasHidden = ShowWindow(combo, SW_HIDE) == 0;
		SendDlgItemMessage(dialog, id, CB_RESETCONTENT, 0, 0);
		NodeNameType * node = Session.Slots[i];
		wchar_t const * text = node->Name;
		if (node == LobbyOpenEntry) {
#line 5436 "D:\\ra2mdpost\\netshare.cpp"
			text = StringTable::LoadString("GUI:Open", NULL, __FILE__, __LINE__);
		} else if (node == LobbyClosedEntry) {
#line 5438 "D:\\ra2mdpost\\netshare.cpp"
			text = StringTable::LoadString("GUI:Closed", NULL, __FILE__, __LINE__);
		} else if (node == LobbyEasyAIEntry) {
#line 5440 "D:\\ra2mdpost\\netshare.cpp"
			text = StringTable::LoadString("GUI:AIEasy", NULL, __FILE__, __LINE__);
		} else if (node == LobbyNormalAIEntry) {
#line 5442 "D:\\ra2mdpost\\netshare.cpp"
			text = StringTable::LoadString("GUI:AINormal", NULL, __FILE__, __LINE__);
		} else if (node == LobbyHardAIEntry) {
#line 5444 "D:\\ra2mdpost\\netshare.cpp"
			text = StringTable::LoadString("GUI:AIHard", NULL, __FILE__, __LINE__);
		} else if (node == LobbyWaitingEntry) {
#line 5446 "D:\\ra2mdpost\\netshare.cpp"
			text = StringTable::LoadString("GUI:Waiting", NULL, __FILE__, __LINE__);
		} else if (node == LobbyObserverEntry) {
#line 5448 "D:\\ra2mdpost\\netshare.cpp"
			text = StringTable::LoadString("GUI:OpenObserver", NULL, __FILE__, __LINE__);
		}
		if (node && (node == LobbyEasyAIEntry || node == LobbyNormalAIEntry || node == LobbyHardAIEntry) && !aiAllowed) {
#line 5455 "D:\\ra2mdpost\\netshare.cpp"
			text = StringTable::LoadString("GUI:Open", NULL, __FILE__, __LINE__);
		}
		WideWstring shown(text);
		wchar_t * localName = Narrow_To_Wide(Session.Handle);
		if (wcscmp(localName, Session.GameName) == 0) {
			if (node && node != LobbyOpenEntry && node != LobbyClosedEntry && node != LobbyWaitingEntry && node != LobbyObserverEntry && node != LobbyEasyAIEntry && node != LobbyNormalAIEntry && node != LobbyHardAIEntry) {
				AddEntry(combo, text, node);
			}
			if (wcscmp(text, Narrow_To_Wide(Session.Handle)) != 0) {
				if (i < limit && (!capped || i != LobbyObserverSlot || i < Scenario_Slot_Limit(Session.Options.ScenarioIndex))) {
#line 5479 "D:\\ra2mdpost\\netshare.cpp"
					AddEntry(combo, StringTable::LoadString("GUI:Open", NULL, __FILE__, __LINE__), LobbyOpenEntry);
				}
				if (i == LobbyObserverSlot) {
#line 5489 "D:\\ra2mdpost\\netshare.cpp"
					AddEntry(combo, StringTable::LoadString("GUI:OpenObserver", NULL, __FILE__, __LINE__), LobbyObserverEntry);
				}
#line 5496 "D:\\ra2mdpost\\netshare.cpp"
				AddEntry(combo, StringTable::LoadString("GUI:Closed", NULL, __FILE__, __LINE__), LobbyClosedEntry);
				if (aiAllowed && !capped) {
#line 5504 "D:\\ra2mdpost\\netshare.cpp"
					AddEntry(combo, StringTable::LoadString("GUI:AIEasy", NULL, __FILE__, __LINE__), LobbyEasyAIEntry);
#line 5510 "D:\\ra2mdpost\\netshare.cpp"
					AddEntry(combo, StringTable::LoadString("GUI:AINormal", NULL, __FILE__, __LINE__), LobbyNormalAIEntry);
#line 5516 "D:\\ra2mdpost\\netshare.cpp"
					AddEntry(combo, StringTable::LoadString("GUI:AIHard", NULL, __FILE__, __LINE__), LobbyHardAIEntry);
				}
			}
		} else {
			AddEntry(combo, text, node);
		}
		SendMessage(combo, OD_COMBOSELECTSTRINGW, -1, (LPARAM)shown.text());
		if (!wasHidden) {
			ShowWindow(combo, SW_SHOW);
		}
	}
}

// FUNCTION: GAMEMD 0x005EB660
bool __fastcall Reset_AI_Slots(HWND dialog)
{
	bool changed = false;
	int limit = Get_Lobby_Slot_Limit();
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		int id = Slot_Control_Id(i);
		int selected = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
		NodeNameType * node = (NodeNameType *)SendDlgItemMessage(dialog, id, CB_GETITEMDATA, selected, 0);
		if (node && (node == LobbyEasyAIEntry || node == LobbyNormalAIEntry || node == LobbyHardAIEntry)) {
			if (i < limit) {
				Session.Slots[i] = LobbyOpenEntry;
			} else {
				Session.Slots[i] = LobbyClosedEntry;
			}
			Update_Slot_Controls(dialog, i, false);
			Session.Options.AISlots.Difficulties[i] = -1;
			Session.Options.AISlots.Countries[i] = -1;
			Session.Options.AISlots.Colors[i] = -1;
			changed = true;
		}
	}
	return(changed);
}

int __fastcall Player_Side_Combo_ID(int id);

// FUNCTION: GAMEMD 0x005EB7B0
void __fastcall Show_Slot_Controls(HWND dialog, int start, int count)
{
	if (start < 0) {
		start = 0;
	}
	int end = start + count;
	if (end > MAX_PLAYERS) {
		end = MAX_PLAYERS;
	}
	for (int i = start; i < end; i++) {
		int labelId = Slot_Color_Control_Id(i);
		int comboId = Slot_Control_Id(i);
		int flag_id = Player_Control_ID(i);
		int color_id = Player_Color_Combo_ID(i);
		int side_id = Player_Side_Combo_ID(i);
		int start_id = Player_Start_Combo_ID(i);
		int team_id = Player_Team_Combo_ID(i);
		HWND label = GetDlgItem(dialog, labelId);
		HWND combo = GetDlgItem(dialog, comboId);
		HWND flag_item = GetDlgItem(dialog, flag_id);
		HWND color_item = GetDlgItem(dialog, color_id);
		HWND side_item = GetDlgItem(dialog, side_id);
		HWND start_item = GetDlgItem(dialog, start_id);
		HWND team_item = GetDlgItem(dialog, team_id);
		NodeNameType * node = Session.Slots[i];
		bool observer;
		if (node == LobbyObserverEntry || (node && node != LobbyOpenEntry && node != LobbyClosedEntry && node != LobbyWaitingEntry && node->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER)) {
			observer = true;
		} else {
			observer = false;
		}
		ShowWindow(label, SW_SHOW);
		ShowWindow(combo, SW_SHOW);
		ShowWindow(flag_item, SW_SHOW);
		if (observer) {
			ShowWindow(color_item, SW_HIDE);
			ShowWindow(start_item, SW_HIDE);
			ShowWindow(team_item, SW_HIDE);
		} else {
			ShowWindow(color_item, SW_SHOW);
			ShowWindow(start_item, SW_SHOW);
			if (!(Session.Type == GAME_INTERNET && Is_Current_Channel_Flag_8())) {
				ShowWindow(team_item, SW_SHOW);
			}
		}
		ShowWindow(side_item, SW_SHOW);
	}
}

// FUNCTION: GAMEMD 0x005EBA00
void __fastcall Show_Observer_Slot_Controls(HWND dialog)
{
	int i = LobbyObserverSlot;
	if (i >= 0) {
		if (i == 0) {
			i = Session.ScenarioMaxPlayers;
		}
		if (i < MAX_PLAYERS) {
			int labelId;
			int comboId;
			if (i == 0) {
				labelId = IDC_READY1;
				comboId = IDC_PLAYER1;
			} else if (i == 1) {
				labelId = IDC_READY2;
				comboId = IDC_PLAYER2;
			} else if (i == 2) {
				labelId = IDC_READY3;
				comboId = IDC_PLAYER3;
			} else if (i == 3) {
				labelId = IDC_READY4;
				comboId = IDC_PLAYER4;
			} else if (i == 4) {
				labelId = IDC_READY5;
				comboId = IDC_PLAYER5;
			} else if (i == 5) {
				labelId = IDC_READY6;
				comboId = IDC_PLAYER6;
			} else if (i == 6) {
				labelId = IDC_READY7;
				comboId = IDC_PLAYER7;
			} else if (i == 7) {
				labelId = IDC_READY8;
				comboId = IDC_PLAYER8;
			} else {
				labelId = -1;
				comboId = -1;
			}
			int flag_id = Player_Control_ID(i);
			int color_id = Player_Color_Combo_ID(i);
			int side_id = Player_Side_Combo_ID(i);
			int start_id = Player_Start_Combo_ID(i);
			int team_id = Player_Team_Combo_ID(i);
			NodeNameType * node = Session.Slots[i];
			bool observer;
			if (node == LobbyObserverEntry || (node && node != LobbyOpenEntry && node != LobbyClosedEntry && node != LobbyWaitingEntry && node->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER)) {
				observer = true;
			} else {
				observer = false;
			}
			HWND label = GetDlgItem(dialog, labelId);
			HWND combo = GetDlgItem(dialog, comboId);
			HWND flag_item = GetDlgItem(dialog, flag_id);
			HWND color_item = GetDlgItem(dialog, color_id);
			HWND side_item = GetDlgItem(dialog, side_id);
			HWND start_item = GetDlgItem(dialog, start_id);
			HWND team_item = GetDlgItem(dialog, team_id);
			ShowWindow(label, SW_SHOW);
			ShowWindow(combo, SW_SHOW);
			ShowWindow(flag_item, SW_SHOW);
			if (!observer) {
				ShowWindow(color_item, SW_SHOW);
				ShowWindow(start_item, SW_SHOW);
				if (!(Session.Type == GAME_INTERNET && Is_Current_Channel_Flag_8())) {
					ShowWindow(team_item, SW_SHOW);
				}
			} else {
				ShowWindow(color_item, SW_HIDE);
				ShowWindow(start_item, SW_HIDE);
				ShowWindow(team_item, SW_HIDE);
			}
			ShowWindow(side_item, SW_SHOW);
		}
	}
}

// FUNCTION: GAMEMD 0x005EBC00
void __fastcall Hide_Slot_Controls(HWND dialog, int start)
{
	for (int i = start; i < MAX_PLAYERS; i++) {
		if (i != LobbyObserverSlot) {
			int labelId;
			int comboId;
			if (i == 0) {
				labelId = IDC_READY1;
				comboId = IDC_PLAYER1;
			} else if (i == 1) {
				labelId = IDC_READY2;
				comboId = IDC_PLAYER2;
			} else if (i == 2) {
				labelId = IDC_READY3;
				comboId = IDC_PLAYER3;
			} else if (i == 3) {
				labelId = IDC_READY4;
				comboId = IDC_PLAYER4;
			} else if (i == 4) {
				labelId = IDC_READY5;
				comboId = IDC_PLAYER5;
			} else if (i == 5) {
				labelId = IDC_READY6;
				comboId = IDC_PLAYER6;
			} else if (i == 6) {
				labelId = IDC_READY7;
				comboId = IDC_PLAYER7;
			} else if (i == 7) {
				labelId = IDC_READY8;
				comboId = IDC_PLAYER8;
			} else {
				labelId = -1;
				comboId = -1;
			}
			int flag_id = Player_Control_ID(i);
			int side_id = Player_Side_Combo_ID(i);
			int color_id = Player_Color_Combo_ID(i);
			int start_id = Player_Start_Combo_ID(i);
			int team_id = Player_Team_Combo_ID(i);
			HWND label = GetDlgItem(dialog, labelId);
			HWND combo = GetDlgItem(dialog, comboId);
			HWND flag_item = GetDlgItem(dialog, flag_id);
			HWND side_item = GetDlgItem(dialog, side_id);
			HWND color_item = GetDlgItem(dialog, color_id);
			HWND start_item = GetDlgItem(dialog, start_id);
			HWND team_item = GetDlgItem(dialog, team_id);
			ShowWindow(label, SW_HIDE);
			ShowWindow(combo, SW_HIDE);
			ShowWindow(flag_item, SW_HIDE);
			ShowWindow(side_item, SW_HIDE);
			ShowWindow(color_item, SW_HIDE);
			ShowWindow(start_item, SW_HIDE);
			ShowWindow(team_item, SW_HIDE);
		}
	}
}

// FUNCTION: GAMEMD 0x005EBDD0
void __fastcall Change_Slot_Count(HWND dialog, int start, int end, MultiplayerGameMode * mode)
{
	if (Session.MPGameMode != NULL && !Session.MPGameMode->AreAIPlayersAllowed() && !Is_Current_Channel_Tournament()) {
		int limit = Get_Lobby_Slot_Limit();
		if (start > limit) {
			start = limit;
		}
	}
	if ((mode != NULL && !mode->AreAIPlayersAllowed()) || Is_Current_Channel_Tournament()) {
		int limit = Get_Lobby_Slot_Limit();
		if (end > limit) {
			end = limit;
		}
	}
	int count = end - start;
	if (count > 0) {
		Show_Slot_Controls(dialog, start, count);
	} else if (count < 0) {
		Hide_Slot_Controls(dialog, end);
	}
	Show_Observer_Slot_Controls(dialog);
}

void __fastcall Set_Slot_Node(HWND dialog, int id, NodeNameType * node, int mode);
void Net2DisplayUsers(void);

// FUNCTION: GAMEMD 0x005EBEC0
void __fastcall Open_Slots(HWND dialog, int start, int count)
{
	int end = start + count;
	int limit = Get_Lobby_Slot_Limit();
	for (int i = start; i < end; i++) {
		int id = Slot_Control_Id(i);
		int selected = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
		NodeNameType * node = (NodeNameType *)SendDlgItemMessage(dialog, id, CB_GETITEMDATA, selected, 0);
		if ((int)node != -1 && node && node != LobbyOpenEntry && node != LobbyClosedEntry && node != LobbyObserverEntry && node != LobbyWaitingEntry) {
			Set_Slot_Node(dialog, id, node, SLOT_NOTIFY_NONE);
		} else if (i != LobbyObserverSlot) {
			if (i < limit) {
				Set_Slot_Node(dialog, id, LobbyOpenEntry, SLOT_NOTIFY_NONE);
			} else {
				Set_Slot_Node(dialog, id, LobbyClosedEntry, SLOT_NOTIFY_NONE);
			}
		}
	}
	Show_Slot_Controls(dialog, start, count);
	Net2DisplayUsers();
	PumpGameopts(true, false);
}

// FUNCTION: GAMEMD 0x005EC030
void __fastcall Clear_Observer_Slots(HWND dialog)
{
	bool changed = false;
	if (LobbyObserverSlot < 1) {
		int limit = Get_Lobby_Slot_Limit();
		for (int i = 1; i < ARRAY_SIZE(Session.Slots); i++) {
			int id = Slot_Control_Id(i);
			NodeNameType * node = Session.Slots[i];
			if (i < limit) {
				if (node == LobbyObserverEntry || node->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER) {
					Set_Slot_Node(dialog, id, LobbyOpenEntry, SLOT_NOTIFY_PLAYERS);
					changed = true;
				}
			} else {
				if (node == LobbyObserverEntry || node->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER) {
					Set_Slot_Node(dialog, id, LobbyClosedEntry, SLOT_NOTIFY_PLAYERS);
					changed = true;
				}
			}
		}
	} else {
		NodeNameType * node = Session.Slots[LobbyObserverSlot];
		int limit = Scenario_Slot_Limit(Session.Options.ScenarioIndex);
		if (LobbyObserverSlot > limit) {
			bool replace = false;
			if (node) {
				if (node != LobbyOpenEntry && node != LobbyClosedEntry && node != LobbyObserverEntry && node != LobbyWaitingEntry && node->Slot.ModeTeamIndex != MODE_TEAM_OBSERVER) {
					replace = true;
				} else if (node == LobbyEasyAIEntry || node == LobbyNormalAIEntry || node == LobbyHardAIEntry) {
					replace = true;
				}
			}
			if (replace || node == LobbyOpenEntry) {
				node = LobbyClosedEntry;
				changed = true;
			}
		}
		Show_Observer_Slot_Controls(dialog);
		Set_Slot_Node(dialog, Slot_Control_Id(LobbyObserverSlot), node, SLOT_NOTIFY_PLAYERS);
	}
	if (changed) {
		Set_Slot_Country(dialog, Player_Side_Combo_ID(LobbyObserverSlot));
	}
	Net2DisplayUsers();
	PumpGameopts(true, false);
}

void Display_Users(void);

// FUNCTION: GAMEMD 0x005EC290
void __fastcall Close_Slots(HWND dialog, int start)
{
	int limit = Get_Lobby_Slot_Limit();
	for (int i = start; i < MAX_PLAYERS; i++) {
		int id = Slot_Control_Id(i);
		if (i < limit) {
			if (i != LobbyObserverSlot) {
				Set_Slot_Node(dialog, id, LobbyOpenEntry, SLOT_NOTIFY_PLAYERS);
			}
		} else if (i != LobbyObserverSlot) {
			Set_Slot_Node(dialog, id, LobbyClosedEntry, SLOT_NOTIFY_PLAYERS);
		}
	}
	Hide_Slot_Controls(dialog, start);
	if (g_pChat) {
		Display_Users();
	} else {
		Net2DisplayUsers();
	}
	PumpGameopts(true, false);
}

int LobbySlotCount = MAX_PLAYERS;
int LobbyExtraSlot = 0;

// FUNCTION: GAMEMD 0x005EC3A0
void __fastcall Change_Scenario_Slots(HWND dialog, int sel, int scenario)
{
	int maxslots = Scenario_Slot_Limit(scenario);
	bool unlimited;
	if ((Session.MPGameMode == NULL || Session.MPGameMode->AreAIPlayersAllowed()) && !Is_Current_Channel_Tournament()) {
		unlimited = true;
	} else {
		unlimited = false;
		int limit = Get_Lobby_Slot_Limit();
		if (maxslots > limit) {
			maxslots = limit;
		}
	}
	if (sel == -1) {
		LobbySlotCount = MAX_PLAYERS;
		LobbyExtraSlot = 0;
	}
	int delta = maxslots - LobbySlotCount;
	int flag = 0;
	if (LobbyObserverSlot == 0) {
		if (unlimited || maxslots < Get_Lobby_Slot_Limit_Plus_One()) {
			flag = 1;
			if (LobbyExtraSlot == 0 && delta + maxslots < MAX_PLAYERS - 1) {
				delta++;
			}
		}
	}
	if (sel == -1 && LobbyObserverSlot == 0) {
		int id = Player_Side_Combo_ID(0);
		Fill_Observer_Combo(dialog, id);
		Select_Side_Combo(dialog, id, LOBBY_OBSERVER);
		SendMessage(GetDlgItem(dialog, IDC_PLAYER1), OD_DRAWDISABLED, 0, TRUE);
		id = Player_Color_Combo_ID(0);
		Fill_Random_Color_Combo(dialog, id);
		Select_Color_Combo(dialog, id, LOBBY_COLOR_OBSERVER);
	}
	if (delta > 0) {
		Open_Slots(dialog, LobbyExtraSlot + LobbySlotCount, delta);
	} else if (delta < 0) {
		Close_Slots(dialog, flag + maxslots);
	} else if (flag + maxslots >= MAX_PLAYERS - 1) {
		Open_Slots(dialog, MAX_PLAYERS - 1, 1);
	}
	Clear_Observer_Slots(dialog);
	if (LobbyObserverSlot == -1 && Session.MPGameMode != NULL && Session.MPGameMode->AreObserversAllowed()) {
		LobbyObserverSlot = MAX_PLAYERS - 1;
		Clear_Observer_Slots(dialog);
		DebugString("Sending observer slot of 7\n");
		NodeNameType * node = Session.Slots[LobbyObserverSlot];
		WideWstring name;
		if (Is_Real_Player(node)) {
			name = node->Name;
		} else {
			Wstring raw = Slot_Tag(node);
			name = Wstring_To_Wide(raw);
		}
		char buffer[0x100];
		sprintf(buffer, "O%d%s", LobbyObserverSlot, Wstring_Narrow(name.get()));
		SendPublicGameopts(buffer);
	}
	LobbySlotCount = maxslots;
	LobbyExtraSlot = flag;
}

// FUNCTION: GAMEMD 0x005EC880
bool __fastcall Slots_Need_Confirm(HWND dialog, int limit, bool allow_ai, bool allow_observers)
{
	if (LobbyObserverSlot == 0) {
		limit++;
	}
	for (int i = 0; i < MAX_PLAYERS; i++) {
		int id = Slot_Control_Id(i);
		int selected = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
		int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, selected, 0);
		NodeNameType * node;
		if (data == CB_ERR) {
			node = NULL;
		} else {
			node = (NodeNameType *)data;
		}
		if (node && (node == LobbyEasyAIEntry || node == LobbyNormalAIEntry || node == LobbyHardAIEntry)) {
			if (Session.MPGameMode && !allow_ai) {
				return(true);
			}
		}
		if (i >= limit) {
			bool real = node != NULL && node != LobbyOpenEntry && node != LobbyClosedEntry && node != LobbyObserverEntry && node != LobbyWaitingEntry;
			if (real && node->Get_Country() != LOBBY_OBSERVER) {
				return(true);
			}
			if (Session.MPGameMode && !allow_observers && real && node->Get_Country() == LOBBY_OBSERVER) {
				return(true);
			}
		}
	}
	return(false);
}

namespace Game { int ObserverMode; }
void __fastcall Fill_Random_Start_Combo(HWND dialog, int id);
void __fastcall Fill_Start_Combo(HWND dialog, int id);
void __fastcall Fill_Team_Combo(HWND dialog, int id);
void __fastcall Reset_Slot_Teams(int only_slot);
void Update_Channel_Player_Limit(void);
void __fastcall Kick_Channel_User_Wide(wchar_t const * wide);
void __fastcall Reject_Join(NodeNameType * node);
void Send_Player_List(void);
void Send_Slot_Names(void);
void __fastcall Select_Slot_Type(HWND dialog, int id, int kind);

static inline void Select_Node_Item(HWND dialog, int id, NodeNameType * node)
{
	HWND item = GetDlgItem(dialog, id);
	ShowWindow(item, SW_HIDE);
	int count = SendDlgItemMessage(dialog, id, CB_GETCOUNT, 0, 0);
	for (int i = 0; i < count; i++) {
		if ((NodeNameType *)SendDlgItemMessage(dialog, id, CB_GETITEMDATA, i, 0) == node) {
			SendDlgItemMessage(dialog, id, CB_SETCURSEL, i, 0);
			break;
		}
	}
	ShowWindow(item, SW_SHOW);
}

// FUNCTION: GAMEMD 0x005EC9F0
void __fastcall Set_Slot_Node(HWND dialog, int id, NodeNameType * node, int mode)
{
	NodeNameType * wanted = node;
	int slot = Control_Slot(id);
	NodeNameType * old = Session.Slots[slot];

	if (Is_AI_Entry(wanted) && slot != LobbyObserverSlot) {
		if (Game::ObserverMode || (LobbyObserverSlot > 0 && (Session.Slots[LobbyObserverSlot]->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER || Session.Slots[LobbyObserverSlot] == LobbyObserverEntry))) {
#line 6150 "D:\\ra2mdpost\\netshare.cpp"
			PMessagePrintf(-1, StringTable::LoadString("TXT_NO_AI_WITH_OBSERVER", NULL, __FILE__, __LINE__));
			swap(node, old);
			if (Is_AI_Entry(node)) {
				node = LobbyClosedEntry;
			}
			Select_Combo_By_Data(dialog, id, (int)node);
		}
	} else if (wanted == LobbyObserverEntry) {
		bool booted = false;
		for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
			if (i != slot && Is_AI_Entry(Session.Slots[i])) {
				int other = Slot_Control_Id(i);
				Select_Combo_By_Data(dialog, other, (int)LobbyClosedEntry);
				Set_Slot_Node(dialog, other, LobbyClosedEntry, SLOT_NOTIFY_NONE);
				booted = true;
			}
		}
		if (booted) {
#line 6179 "D:\\ra2mdpost\\netshare.cpp"
			PMessagePrintf(-1, StringTable::LoadString("TXT_OBSERVER_BOOTED_AI", NULL, __FILE__, __LINE__));
		}
	}

	if (wanted == old) {
		return;
	}
	Session.Slots[slot] = wanted;

	if (mode == SLOT_NOTIFY_PLAYERS || mode == SLOT_NOTIFY_ALL) {
		if (!Is_Real_Player(wanted) && Is_Real_Player(old)) {
			if (g_pChat) {
				Kick_Channel_User_Wide(old->Name);
			} else {
				Reject_Join(old);
			}
		}
		if (g_pChat) {
			Send_Player_List();
		} else {
			Send_Slot_Names();
		}
	}

	bool is_ai = Is_AI_Entry(wanted);
	bool was_ai = Is_AI_Entry(old);
	bool is_observer = (wanted == LobbyObserverEntry || (Is_Real_Player(wanted) && wanted->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER));
	bool was_observer = (old == LobbyObserverEntry || (Is_Real_Player(old) && old->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER));

	if (is_observer) {
		int country = Player_Side_Combo_ID(slot);
		Fill_Observer_Combo(dialog, country);
		SendMessage(GetDlgItem(dialog, Slot_Control_Id(slot)), OD_DRAWDISABLED, 0, TRUE);
		int color = Player_Color_Combo_ID(slot);
		Fill_Random_Color_Combo(dialog, color);
		Select_Color_Combo(dialog, color, LOBBY_COLOR_OBSERVER);
		int start = Player_Start_Combo_ID(slot);
		Fill_Random_Start_Combo(dialog, start);
		int team = Player_Team_Combo_ID(slot);
		Fill_Random_Start_Combo(dialog, team);
		Update_Slot_Controls(dialog, slot, false);
		Session.Options.AISlots.Difficulties[slot] = -1;
		Session.Options.AISlots.Countries[slot] = -1;
		Session.Options.AISlots.Colors[slot] = -1;
	} else if (was_observer) {
		int country = Player_Side_Combo_ID(slot);
		Fill_Side_Combo(dialog, country);
		SendMessage(GetDlgItem(dialog, Slot_Control_Id(slot)), OD_DRAWDISABLED, 0, FALSE);
		int color = Player_Color_Combo_ID(slot);
		Fill_Random_Color_Combo(dialog, color);
		Select_Color_Combo(dialog, color, LOBBY_RANDOM);
		int start = Player_Start_Combo_ID(slot);
		Fill_Start_Combo(dialog, start);
		int team = Player_Team_Combo_ID(slot);
		Fill_Team_Combo(dialog, team);
		Update_Slot_Controls(dialog, slot, false);
		Session.Options.AISlots.Difficulties[slot] = -1;
		Session.Options.AISlots.Countries[slot] = -1;
		Session.Options.AISlots.Colors[slot] = -1;
		Session.Options.AISlots.Starts[slot] = -1;
		Session.Options.AISlots.Allies[slot] = -1;
	}

	if (is_ai) {
		Update_Slot_Controls(dialog, slot, true);
		Session.Options.AISlots.Difficulties[slot] = Get_AI_Difficulty(wanted);
		Session.Options.AISlots.Countries[slot] = LOBBY_RANDOM;
		Session.Options.AISlots.Colors[slot] = LOBBY_RANDOM;
		Session.Options.AISlots.Starts[slot] = LOBBY_RANDOM;
		Session.Options.AISlots.Allies[slot] = Session.MPGameMode->DefaultAITeam();
	} else if (was_ai) {
		Update_Slot_Controls(dialog, slot, false);
		Session.Options.AISlots.Difficulties[slot] = -1;
		Session.Options.AISlots.Countries[slot] = -1;
		Session.Options.AISlots.Colors[slot] = -1;
		Session.Options.AISlots.Starts[slot] = -1;
		Session.Options.AISlots.Allies[slot] = -1;
	}

	if (g_pChat) {
		Update_Channel_Player_Limit();
	}
	Reset_Slot_Teams(slot);

	bool ai_changed = (is_ai || was_ai);
	bool observer_changed = (is_observer || was_observer);
	if (ai_changed || observer_changed) {
		Session.Options.AIPlayers = Count_AI_Slots();
		if (mode == SLOT_NOTIFY_ALL) {
			if (g_pChat) {
				Display_Users();
			} else {
				Net2DisplayUsers();
			}
			PumpGameopts(true, false);
		}
	}
}

static inline void Select_Slot_Node(HWND dialog, int id, int kind)
{
	NodeNameType * node;
	if (kind == SLOT_KIND_OPEN) {
		node = LobbyOpenEntry;
	} else if (kind == SLOT_KIND_CLOSED) {
		node = LobbyClosedEntry;
	} else if (kind == SLOT_KIND_EASY_AI) {
		node = LobbyEasyAIEntry;
	} else if (kind == SLOT_KIND_NORMAL_AI) {
		node = LobbyNormalAIEntry;
	} else if (kind == SLOT_KIND_HARD_AI) {
		node = LobbyHardAIEntry;
	} else if (kind == SLOT_KIND_OBSERVER) {
		node = LobbyObserverEntry;
	} else {
		node = NULL;
	}
	Select_Node_Item(dialog, id, node);
	Set_Slot_Node(dialog, id, node, SLOT_NOTIFY_NONE);
}

// FUNCTION: GAMEMD 0x005ED270
void __fastcall Select_Slot_Type(HWND dialog, int id, int kind)
{
	Select_Slot_Node(dialog, id, kind);
}

// FUNCTION: GAMEMD 0x005ED370
void __fastcall Load_Random_Map_Preview(HWND dialog)
{
	if (Session.Scenarios[Session.Options.ScenarioIndex]->Is_Random_Map()) {
		delete MultiplayerMapPreview;
		MultiplayerMapPreview = new MapPreviewClass;
		MultiplayerMapPreview->Read_PCX_Preview("RandMap.img");
		if (MultiplayerMapPreview->Get_Preview_Surface() == NULL) {
			Update_Network_Dialog_Preview(dialog);
		}
		InvalidateRect(dialog, NULL, FALSE);
	} else {
		Update_Network_Dialog_Preview(dialog);
	}
}

// FUNCTION: GAMEMD 0x005ED400
void __fastcall Save_Lobby_Options(HWND dialog, SessionOptionsClass * out)
{
	out->MPGameMode = Session.Options.MPModeIndex;
	out->ScenIndex = Session.Options.ScenarioIndex;
	for (int i = 1; i < ARRAY_SIZE(out->SlotData); i++) {
		int id = Slot_Control_Id(i);
		int selected = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
		int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, selected, 0);
		NodeNameType * node;
		if (data == CB_ERR) {
			node = NULL;
		} else {
			node = (NodeNameType *)data;
		}
		int kind;
		if (node == LobbyOpenEntry) {
			kind = SLOT_KIND_OPEN;
		} else if (node == LobbyClosedEntry) {
			kind = SLOT_KIND_CLOSED;
		} else if (node == LobbyEasyAIEntry) {
			kind = SLOT_KIND_EASY_AI;
		} else if (node == LobbyNormalAIEntry) {
			kind = SLOT_KIND_NORMAL_AI;
		} else if (node == LobbyHardAIEntry) {
			kind = SLOT_KIND_HARD_AI;
		} else if (node == LobbyObserverEntry) {
			kind = SLOT_KIND_OBSERVER;
		} else {
			kind = SLOT_KIND_OPEN;
		}
		out->SlotData[i][0] = kind;
		int countryId = Player_Side_Combo_ID(i);
		out->SlotData[i][1] = Side_Combo_Data(dialog, countryId, -1);
		int colorId = Player_Color_Combo_ID(i);
		out->SlotData[i][2] = Color_Combo_Data(dialog, colorId, -1);
	}
	out->GameSpeed = Session.Options.GameSpeed;
	out->Credits = Session.Options.Credits;
	out->UnitCount = Session.Options.UnitCount;
	out->ShortGame = Session.Options.ShortGame;
	out->SuperWeaponsAllowed = Session.Options.SWAllowed;
	out->BuildOffAlly = Session.Options.BuildOffAlly;
	out->MCVRepacks = Session.Options.MCVRedeploy;
	out->CratesAppear = Session.Options.Goodies;
}

int Game_Mode_Total(void);
int Get_Starting_Point_Count(void);

// FUNCTION: GAMEMD 0x005ED5A0
void __fastcall Load_Lobby_Options(HWND dialog, SessionOptionsClass * opts)
{
	if (opts->MPGameMode < 1 || opts->MPGameMode > Game_Mode_Total()) {
		opts->MPGameMode = First_Game_Mode()->MPModeIndex;
	}
	MultiplayerGameMode * mode = MultiplayerGameMode::Get(Session.Options.MPModeIndex = opts->MPGameMode);
	if (mode == NULL) {
		mode = First_Game_Mode();
	}
	if ((Is_Current_Channel_Tournament() || Is_Current_Channel_Flag_8()) && mode && mode->IsCooperative()) {
		Session.Options.MPModeIndex = opts->MPGameMode = First_Game_Mode()->MPModeIndex;
		mode = Get_Current_Game_Mode();
	}
	opts->MPGameMode = mode->MPModeIndex;
	Session.Options.MPModeIndex = mode->MPModeIndex;

	if (opts->ScenIndex < 0 || opts->ScenIndex >= Session.Scenarios.Count()) {
		opts->ScenIndex = 0;
	}
	Session.Options.ScenarioIndex = Set_Scenario_Info_From_Index(opts->ScenIndex) ? opts->ScenIndex : 0;

	bool regenerate = false;
	MultiMission * map = Session.Scenarios[Session.Options.ScenarioIndex];
	if (map != NULL && map->Is_Random_Map()) {
		if (Get_Starting_Point_Count() == 0) {
			regenerate = true;
		} else {
			Set_Scenario_Preview_Info();
		}
	}
	if (!mode->IsMapAllowed(map) || regenerate) {
		int index = mode->FirstValidMapIndex();
		if (index == -1) {
			mode = First_Game_Mode();
			opts->MPGameMode = mode->MPModeIndex;
			Session.Options.MPModeIndex = mode->MPModeIndex;
			index = mode->FirstValidMapIndex();
		}
		opts->ScenIndex = index;
		Session.Options.ScenarioIndex = index;
		Set_Scenario_Info_From_Index(index);
	}

	Session.MPGameMode = mode;
	Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex);
	Session.MPGameMode->ActivateMode();
	Session.MPGameMode->RequestPlayerRefresh();
	mode->ApplyMapSelection();
	mode->UnfixAlliances();

	int limit = MAX_PLAYERS;
	if (Session.Type == GAME_INTERNET) {
		limit = (Is_Current_Channel_Tournament() && !Is_Current_Channel_Flag_8()) ? 2 : 6;
	}
	if (LobbyObserverSlot == 0 && limit < MAX_PLAYERS) {
		limit++;
	}
	for (int i = 1; i < ARRAY_SIZE(opts->SlotData); i++) {
		int id = Slot_Control_Id(i);
		int kind = opts->SlotData[i][0];
		if (Is_Current_Channel_Tournament() || LobbyObserverSlot == 0 || Game::ObserverMode) {
			if (kind == SLOT_KIND_EASY_AI || kind == SLOT_KIND_NORMAL_AI || kind == SLOT_KIND_HARD_AI) {
				kind = SLOT_KIND_OPEN;
			}
		}
		NodeNameType * node;
		if (i >= limit) {
			node = LobbyClosedEntry;
			kind = SLOT_KIND_CLOSED;
		} else if (kind == SLOT_KIND_OBSERVER) {
			node = LobbyOpenEntry;
			kind = SLOT_KIND_OPEN;
		} else if (kind == SLOT_KIND_OPEN) {
			node = LobbyOpenEntry;
		} else if (kind == SLOT_KIND_CLOSED) {
			node = LobbyClosedEntry;
		} else if (kind == SLOT_KIND_EASY_AI) {
			node = LobbyEasyAIEntry;
		} else if (kind == SLOT_KIND_NORMAL_AI) {
			node = LobbyNormalAIEntry;
		} else if (kind == SLOT_KIND_HARD_AI) {
			node = LobbyHardAIEntry;
		} else {
			node = NULL;
		}
		Select_Node_Item(dialog, id, node);
		Set_Slot_Node(dialog, id, node, SLOT_NOTIFY_NONE);

		int country_id = Player_Side_Combo_ID(i);
		int color_id = Player_Color_Combo_ID(i);
		int start_id = Player_Start_Combo_ID(i);
		int team_id = Player_Team_Combo_ID(i);
		if (kind == SLOT_KIND_OPEN || kind == SLOT_KIND_CLOSED) {
			Select_Side_Combo(dialog, country_id, Session.MPGameMode->DefaultCountry());
			Select_Color_Combo(dialog, color_id, LOBBY_RANDOM);
			Select_Start_Combo(dialog, start_id, LOBBY_RANDOM);
			Select_Team_Combo(dialog, team_id, Session.MPGameMode->DefaultTeam());
			HWND country_box = GetDlgItem(dialog, country_id);
			HWND color_box = GetDlgItem(dialog, color_id);
			HWND start_box = GetDlgItem(dialog, start_id);
			HWND team_box = GetDlgItem(dialog, team_id);
			EnableWindow(country_box, FALSE);
			EnableWindow(color_box, FALSE);
			EnableWindow(start_box, FALSE);
			EnableWindow(team_box, FALSE);
		} else if (kind == SLOT_KIND_OBSERVER) {
			Select_Side_Combo(dialog, country_id, LOBBY_OBSERVER);
			Select_Color_Combo(dialog, color_id, LOBBY_RANDOM);
			Select_Start_Combo(dialog, start_id, LOBBY_RANDOM);
			Select_Team_Combo(dialog, team_id, Session.MPGameMode->DefaultTeam());
			HWND country_box = GetDlgItem(dialog, country_id);
			HWND color_box = GetDlgItem(dialog, color_id);
			HWND start_box = GetDlgItem(dialog, start_id);
			HWND team_box = GetDlgItem(dialog, team_id);
			EnableWindow(country_box, FALSE);
			EnableWindow(color_box, FALSE);
			EnableWindow(start_box, FALSE);
			EnableWindow(team_box, FALSE);
		} else {
			Select_Side_Combo(dialog, country_id, opts->SlotData[i][1]);
			Set_Slot_Country(dialog, country_id);
			Select_Color_Combo(dialog, color_id, opts->SlotData[i][2]);
			Set_Slot_Color(dialog, color_id);
			Select_Start_Combo(dialog, start_id, LOBBY_RANDOM);
			Set_Slot_Start(dialog, start_id);
			Select_Team_Combo(dialog, team_id, Session.MPGameMode->DefaultAITeam());
			Set_Slot_Team(dialog, team_id);
		}
	}
	Session.Options.GameSpeed = opts->GameSpeed;
	Session.Options.Credits = opts->Credits;
	Session.Options.UnitCount = opts->UnitCount;
	Session.Options.ShortGame = opts->ShortGame;
	Session.Options.SWAllowed = opts->SuperWeaponsAllowed;
	Session.Options.BuildOffAlly = opts->BuildOffAlly;
	Session.Options.MCVRedeploy = opts->MCVRepacks;
	Session.Options.Goodies = opts->CratesAppear;
}

int __fastcall Get_Control_Wide_Text(HWND window, WideWstring * text);
unsigned char __fastcall Wide_Is_Narrow(WideWstring * text);

// FUNCTION: GAMEMD 0x005EDD00
WideWstring __fastcall Limit_Name_Text(HWND edit)
{
	WideWstring text;
	Get_Control_Wide_Text(edit, &text);
	unsigned int limit = 0x78;
	if (!Wide_Is_Narrow(&text)) {
		for (limit = 0; limit < text.length(); limit++) {
			if (text.getChar(limit) > 0x100) {
				break;
			}
		}
		limit--;
		if (limit <= 0x28) {
			limit = 0x28;
		}
	}
	if (text.length() > limit) {
		text.truncate(limit);
		SendMessage(edit, OD_SETTEXTW, 0, (LPARAM)text.text());
	}
	{
		WideWstring delim(L"\n\r");
		text.trimTrailing(delim);
	}
	return(text);
}

// FUNCTION: GAMEMD 0x005EDDE0
void __fastcall Enable_Player_Combos(HWND dialog, bool enable)
{
	if (dialog) {
		int self = Find_First_Player_Slot();
		if (self != LobbyObserverSlot) {
			int id = Player_Side_Combo_ID(self);
			HWND control = GetDlgItem(dialog, id);
			if (control) {
				EnableWindow(control, enable);
			}
			id = Player_Color_Combo_ID(self);
			control = GetDlgItem(dialog, id);
			if (control) {
				EnableWindow(control, enable);
			}
			id = Player_Start_Combo_ID(self);
			control = GetDlgItem(dialog, id);
			if (control) {
				EnableWindow(control, enable);
			}
			id = Player_Team_Combo_ID(self);
			control = GetDlgItem(dialog, id);
			if (control) {
				if (enable == true && Session.MPGameMode && !Session.MPGameMode->AlliesAllowed) {
					EnableWindow(control, FALSE);
				} else {
					EnableWindow(control, enable);
				}
			}
		}
	}
}

char const * OpenSlotTag = "@Open@";
char const * ClosedSlotTag = "@Closed@";
char const * WaitingSlotTag = "@Waiting@";
char const * EasyAISlotTag = "@EasyAI@";
char const * MediumAISlotTag = "@MediumAI@";
char const * HardAISlotTag = "@HardAI@";
char const * ObserverSlotTag = "@OpenObserver@";

// FUNCTION: GAMEMD 0x005EDEF0
Wstring __fastcall Slot_Tag(NodeNameType * slot)
{
	if (slot == LobbyOpenEntry) {
		return(Wstring(OpenSlotTag));
	}
	if (slot == LobbyClosedEntry) {
		return(Wstring(ClosedSlotTag));
	}
	if (slot == LobbyWaitingEntry) {
		return(Wstring(WaitingSlotTag));
	}
	if (slot == LobbyEasyAIEntry) {
		return(Wstring(EasyAISlotTag));
	}
	if (slot == LobbyNormalAIEntry) {
		return(Wstring(MediumAISlotTag));
	}
	if (slot == LobbyHardAIEntry) {
		return(Wstring(HardAISlotTag));
	}
	if (slot == LobbyObserverEntry) {
		return(Wstring(ObserverSlotTag));
	}
	return(Wstring(WaitingSlotTag));
}

// FUNCTION: GAMEMD 0x005EDFC0
NodeNameType * __fastcall Slot_Tag_Node(WideWstring * name)
{
	if (Wide_Is_Narrow(name)) {
		Wstring text = Wstring_Narrow(*name);
		if (text == OpenSlotTag) {
			return(LobbyOpenEntry);
		}
		if (text == ClosedSlotTag) {
			return(LobbyClosedEntry);
		}
		if (text == WaitingSlotTag) {
			return(LobbyWaitingEntry);
		}
		if (text == EasyAISlotTag) {
			return(LobbyEasyAIEntry);
		}
		if (text == MediumAISlotTag) {
			return(LobbyNormalAIEntry);
		}
		if (text == HardAISlotTag) {
			return(LobbyHardAIEntry);
		}
		if (text == ObserverSlotTag) {
			return(LobbyObserverEntry);
		}
	}
	return(NULL);
}

// FUNCTION: GAMEMD 0x005EE100
bool __fastcall Is_Slot_Tag(Wstring const & name)
{
	return name == OpenSlotTag || name == ClosedSlotTag || name == WaitingSlotTag || name == EasyAISlotTag || name == MediumAISlotTag || name == HardAISlotTag || name == ObserverSlotTag;
}

extern CCINIClass ConfigINI;
namespace Game { extern int ObserverMode; }

// FUNCTION: GAMEMD 0x005EE190
void Load_Observer_Mode(void)
{
	Game::ObserverMode = ConfigINI.Get_Int("MultiPlayer", "ObserverMode", 0);
}

// FUNCTION: GAMEMD 0x005EE1B0
void Write_Observer_Mode(void)
{
	RawFileClass file("RA2MD.INI");
	ConfigINI.Put_Int("MultiPlayer", "ObserverMode", Game::ObserverMode, 0);
	ConfigINI.Save(file, false);
}

void __fastcall Set_Control_Image(HWND item, Surface * surface);

// FUNCTION: GAMEMD 0x005EE200
void __fastcall Update_Observer_Controls(HWND dialog)
{
	if (dialog) {
		HWND item = GetDlgItem(dialog, IDC_OBSERVER_CHECK);
		if (item) {
			SendMessage(item, BM_SETCHECK, Game::ObserverMode != 0, 0);
		}
		Surface * surface;
		if (Game::ObserverMode) {
			surface = SurfaceCache.GetSurface("wolob.pcx", NULL);
		} else {
			surface = SurfaceCache.GetSurface("wolnob.pcx", NULL);
		}
		item = GetDlgItem(dialog, IDC_OBSERVER_ICON);
		Set_Control_Image(item, surface);
		item = GetDlgItem(dialog, IDC_MPLAYER_JOIN);
		if (item) {
			wchar_t const * text;
			if (Game::ObserverMode) {
#line 6751 "D:\\ra2mdpost\\netshare.cpp"
				text = StringTable::LoadString("GUI:Observe", NULL, __FILE__, __LINE__);
			} else {
#line 6753 "D:\\ra2mdpost\\netshare.cpp"
				text = StringTable::LoadString("GUI:Join", NULL, __FILE__, __LINE__);
			}
			SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
			InvalidateRect(item, NULL, FALSE);
		}
		item = GetDlgItem(dialog, IDC_JOINLEAVE);
		if (item) {
			wchar_t const * text;
			if (Game::ObserverMode) {
#line 6762 "D:\\ra2mdpost\\netshare.cpp"
				text = StringTable::LoadString("GUI:Observe", NULL, __FILE__, __LINE__);
			} else if (WS_Find_Dialog(IDD_WOL_CUSTOM_MATCH) == dialog) {
#line 6766 "D:\\ra2mdpost\\netshare.cpp"
				text = StringTable::LoadString("GUI:JoinGame", NULL, __FILE__, __LINE__);
			} else {
#line 6768 "D:\\ra2mdpost\\netshare.cpp"
				text = StringTable::LoadString("GUI:Join", NULL, __FILE__, __LINE__);
			}
			SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
			InvalidateRect(item, NULL, FALSE);
		}
	}
}

// FUNCTION: GAMEMD 0x005EE350
void __fastcall Update_Observer_Buttons(HWND dialog)
{
	if (dialog) {
		Update_Observer_Controls(dialog);
	}
	HWND window = WS_Find_Dialog(IDD_WOL_BUDDY_LIST);
	if (window) {
		Update_Observer_Controls(window);
	}
	window = WS_Find_Dialog(IDD_WOL_CUSTOM_MATCH);
	if (window) {
		Update_Observer_Controls(window);
	}
	window = WS_Find_Dialog(IDD_MPLAYER_GAME_LIST);
	if (window) {
		Update_Observer_Controls(window);
	}
}

int __fastcall Player_Team_Combo_ID(int id);
int __fastcall Player_Start_Combo_ID(int index);
void __fastcall Start_Combo_Changed(HWND dialog, int id);
int __fastcall Start_Combo_Data(HWND dialog, int id, int index);
void __fastcall Select_Team_Combo(HWND dialog, int id, int value);

// FUNCTION: GAMEMD 0x005EE3A0
void Update_Team_Controls(void)
{
	bool enabled = true;
	HWND dialog = WS_Find_Dialog(IDD_WOL_GAMEOPT);
	if (!dialog) {
		dialog = WS_Find_Dialog(IDD_WOL_GUEST);
		if (!dialog) {
			dialog = WS_Find_Dialog(IDD_MPLAYER_HOST);
			if (!dialog) {
				dialog = WS_Find_Dialog(IDD_MPLAYER_GUEST);
				if (!dialog) {
					return;
				}
			}
		}
	}
	if (Session.MPGameMode) {
		enabled = Session.MPGameMode->AlliesAllowed;
	}
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		NodeNameType * slot = Session.Slots[i];
		int id = Player_Team_Combo_ID(i);
		if (id >= 0) {
			HWND item = GetDlgItem(dialog, id);
			if (item) {
				if (slot && (slot == LobbyEasyAIEntry || slot == LobbyNormalAIEntry || slot == LobbyHardAIEntry) && Is_Host()) {
					if (enabled) {
						EnableWindow(item, TRUE);
					} else {
						Session.Options.AISlots.Allies[i] = LOBBY_RANDOM;
						EnableWindow(item, FALSE);
					}
				} else if (slot == LobbyOpenEntry || slot == LobbyClosedEntry) {
					EnableWindow(item, FALSE);
				} else {
					if (i == Session.LocalSlot) {
						if (enabled) {
							EnableWindow(item, TRUE);
						} else {
							EnableWindow(item, FALSE);
						}
					}
					if (!enabled) {
						if (Is_Host()) {
							slot->Set_Team(LOBBY_RANDOM);
						}
					}
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005EE510
void __fastcall Reset_Slot_Teams(int only_slot)
{
	HWND dialog = WS_Find_Dialog(IDD_WOL_GAMEOPT);
	if (!dialog) {
		dialog = WS_Find_Dialog(IDD_WOL_GUEST);
		if (!dialog) {
			dialog = WS_Find_Dialog(IDD_MPLAYER_HOST);
			if (!dialog) {
				dialog = WS_Find_Dialog(IDD_MPLAYER_GUEST);
			}
		}
	}
	if (dialog && Session.MPGameMode) {
		int first = 0;
		int end = MAX_PLAYERS;
		if (only_slot < MAX_PLAYERS && only_slot >= 0) {
			first = only_slot;
			end = only_slot + 1;
		}
		for (int i = first; i < end; i++) {
			NodeNameType * slot = Session.Slots[i];
			int id = Player_Team_Combo_ID(i);
			if (id >= 0) {
				HWND item = GetDlgItem(dialog, id);
				if (item) {
					if (slot && (slot == LobbyEasyAIEntry || slot == LobbyNormalAIEntry || slot == LobbyHardAIEntry)) {
						Session.Options.AISlots.Allies[i] = Session.MPGameMode->DefaultAITeam();
						Select_Team_Combo(dialog, id, Session.MPGameMode->DefaultAITeam());
					} else if (slot == LobbyOpenEntry || slot == LobbyObserverEntry) {
						Session.Options.AISlots.Allies[i] = Session.MPGameMode->DefaultTeam();
						Select_Team_Combo(dialog, id, Session.MPGameMode->DefaultTeam());
					} else if (slot == LobbyClosedEntry) {
						Session.Options.AISlots.Allies[i] = Session.MPGameMode->DefaultTeam();
						Select_Team_Combo(dialog, id, Session.MPGameMode->DefaultTeam());
					} else {
						Session.Options.AISlots.Allies[i] = Session.MPGameMode->DefaultTeam();
						Select_Team_Combo(dialog, id, Session.MPGameMode->DefaultTeam());
						slot->Set_Team(Session.MPGameMode->DefaultTeam());
					}
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005EE6A0
void __fastcall Set_Slot_Starts(HWND dialog)
{
	if (dialog) {
		for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
			int id = Player_Start_Combo_ID(i);
			Start_Combo_Changed(dialog, id);
			int value = Start_Combo_Data(dialog, id, -1);
			if (Session.Slots[i]) {
				Session.Slots[i]->Set_Start(value);
			}
		}
	}
}


// FUNCTION: GAMEMD 0x005EE6F0
Cell * __fastcall Pick_Starting_Point(Cell * result, int house, DynamicVectorClass<Cell> * coords, unsigned char * satisfied, bool random)
{
	int taken = 0;
	for (int k = 0; k < coords->Count(); k++) {
		if (satisfied[k]) {
			taken++;
		}
	}
	if (taken == 0) {
		if (random) {
			int index = Scen->RandomNumber(0, coords->Count() - 1);
			satisfied[index] = 1;
			Scen->HouseIndices[index] = house;
			*result = (*coords)[index];
			return(result);
		}
	} else if (taken == 2 && !random) {
		int pick = Scen->RandomNumber(0, coords->Count() - 3);
		int free = 0;
		for (int p = 0; p < coords->Count(); p++) {
			if (!satisfied[p]) {
				free++;
				if (free == pick + 1) {
					satisfied[p] = 1;
					Scen->HouseIndices[p] = house;
					*result = (*coords)[p];
					return(result);
				}
			}
		}
	}
	int best = -1;
	int chosen = -1;
	if (taken == 1) {
		for (int q = 0; q < coords->Count(); q++) {
			if (!satisfied[q]) {
				int sum = 0;
				for (int jq = 0; jq < coords->Count(); jq++) {
					if (satisfied[jq]) {
						short dx = (*coords)[q].X - (*coords)[jq].X;
						short dy = (*coords)[q].Y - (*coords)[jq].Y;
						sum += (short)fastmath::sqrt((double)dx * dx + (double)dy * dy);
					}
				}
				if (sum < best || best < 0) {
					best = sum;
					chosen = q;
				}
			}
		}
		satisfied[chosen] = 1;
		Scen->HouseIndices[chosen] = house;
		*result = (*coords)[chosen];
		return(result);
	}
	int furthest = -1;
	int farIndex = -1;
	for (int r = 0; r < coords->Count(); r++) {
		if (!satisfied[r]) {
			int sum = 0;
			for (int jr = 0; jr < coords->Count(); jr++) {
				if (satisfied[jr]) {
					short dx = (*coords)[r].X - (*coords)[jr].X;
					short dy = (*coords)[r].Y - (*coords)[jr].Y;
					sum += (short)fastmath::sqrt((double)dx * dx + (double)dy * dy);
				}
			}
			if (sum > furthest) {
				furthest = sum;
				farIndex = r;
			}
		}
	}
	satisfied[farIndex] = 1;
	Scen->HouseIndices[farIndex] = house;
	*result = (*coords)[farIndex];
	return(result);
}


void __cdecl DebugString(char const * format, ...);

// FUNCTION: GAMEMD 0x005EE9D0
void __fastcall Assign_Starting_Points(bool official)
{
	DynamicVectorClass<Cell> cells = Build_Start_Waypoint_List(official);
	unsigned char used[16];
	for (int slot = 0; slot < ARRAY_SIZE(Scen->HouseIndices); slot++) {
		if (Scen->HouseIndices[slot] == -1) {
			used[slot] = 0;
		} else {
			used[slot] = 1;
		}
	}
	for (int i = 0; i < Houses.Count(); i++) {
		HouseClass * house = Houses[i];
		HouseTypeClass * type = house->Class;
		if (!type->IsMultiplayPassive && house->IsHuman) {
			bool found = false;
			int point = -1;
			for (int j = 0; j < ARRAY_SIZE(Scen->HouseIndices); j++) {
				if (Scen->HouseIndices[j] == i) {
					found = true;
					point = j;
				}
			}
			if (!found) {
				DebugString("Assigning Starting Points for house %d (%s)\n", i, type->Name());
				Cell cell;
				Cell chosen = *Pick_Starting_Point(&cell, i, &cells, used, true);
				house->Set_Base_Spawn_Cell(chosen);
				DebugString("Starting point for house %d is x=%d y=%d\n", house->Get_Base_Center().X, house->Get_Base_Center().Y);
			} else {
				house->Set_Base_Spawn_Cell(cells[point]);
			}
		}
	}
	for (int n = 0; n < Houses.Count(); n++) {
		HouseClass * house = Houses[n];
		HouseTypeClass * type = house->Class;
		if (!type->IsMultiplayPassive && !house->IsHuman) {
			DebugString("Assigning Starting Points for house %d (%s)\n", n, type->Name());
			Cell cell;
			Cell chosen = *Pick_Starting_Point(&cell, n, &cells, used, false);
			house->Set_Base_Spawn_Cell(chosen);
			DebugString("Starting point for house %d is x=%d y=%d\n", house->Get_Base_Center().X, house->Get_Base_Center().Y);
		}
	}
}

// TEMPLATE: GAMEMD 0x005EEBB0
// ?Clear@?$DynamicVectorClass@PBVMultiMission@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x005EEBE0
// ?ID@?$DynamicVectorClass@PBVMultiMission@@@@UAEHPBQBVMultiMission@@@Z

// TEMPLATE: GAMEMD 0x005EEC00
// ?GetItem@?$VectorClass@PBVMultiMission@@@@UBEPBVMultiMission@@H@Z

// TEMPLATE: GAMEMD 0x005EEC10
// ??8?$VectorClass@PBVMultiMission@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x005EEC50
// ?Resize@?$VectorClass@PBVMultiMission@@@@UAE_NHPBQBVMultiMission@@@Z

// TEMPLATE: GAMEMD 0x005EED00
// ?Clear@?$VectorClass@PBVMultiMission@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x005EED30
// ?ID@?$VectorClass@PBVMultiMission@@@@UAEHABQBVMultiMission@@@Z

// TEMPLATE: GAMEMD 0x005EED70
// ?ID@?$VectorClass@PBVMultiMission@@@@UAEHPBQBVMultiMission@@@Z

// TEMPLATE: GAMEMD 0x005EED90
// ?Resize@?$DynamicVectorClass@PBVMultiMission@@@@UAE_NHPBQBVMultiMission@@@Z

// TEMPLATE: GAMEMD 0x005EEE40
// ?Add@?$DynamicVectorClass@PBVMultiMission@@@@QAE_NABQBVMultiMission@@@Z

// TEMPLATE: GAMEMD 0x005EEE90
// ?ID@?$DynamicVectorClass@PBVMultiMission@@@@UAEHABQBVMultiMission@@@Z

// TEMPLATE: GAMEMD 0x005EEEC0
// ??_G?$VectorClass@PBVMultiMission@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x005EEF10
// ??_G?$DynamicVectorClass@PBVMultiMission@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x005EEF60
// ?shrink@?$Dictionary@VWideWstring@@_N@@AAEXXZ

// TEMPLATE: GAMEMD 0x005EF010
// ?expand@?$Dictionary@VWideWstring@@_N@@AAEXXZ

// TEMPLATE: GAMEMD 0x005EF0B0
// ??0?$VectorClass@PBVMultiMission@@@@QAE@HPBQBVMultiMission@@@Z

const COLORREF ColorUser       = RGB(240, 240, 0);
const COLORREF ColorPriv       = RGB(128, 128, 255);
const COLORREF ColorPrivAction = RGB(255, 0, 255);
const COLORREF ColorAction     = RGB(255, 80, 48);
const COLORREF ColorOp         = RGB(0, 255, 255);
const COLORREF ColorPaged      = RGB(255, 255, 255);
const COLORREF ColorMe = RGB(255, 255, 64);
const COLORREF ColorNoJoin     = RGB(128, 128, 128);
