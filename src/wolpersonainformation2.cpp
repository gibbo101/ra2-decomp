// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "session.h"
#include "geometry.h"
#include "rect.h"
#include "theme.h"
#include "wolopt.h"

// SYNTHETIC: GAMEMD 0x0077B070 SYMBOL
// _$E9
// SYNTHETIC: GAMEMD 0x0077B090 SYMBOL
// _$E13

// SYNTHETIC: GAMEMD 0x0077B0C0 SYMBOL
// _$E16

// SYNTHETIC: GAMEMD 0x0077B0E0 SYMBOL
// _$E19

// SYNTHETIC: GAMEMD 0x0077B100 SYMBOL
// _$E22

// SYNTHETIC: GAMEMD 0x0077B120 SYMBOL
// _$E25

// SYNTHETIC: GAMEMD 0x0077B140 SYMBOL
// _$E28

// SYNTHETIC: GAMEMD 0x0077B160 SYMBOL
// _$E31

// SYNTHETIC: GAMEMD 0x0077B1A0 SYMBOL
// _$E34

// SYNTHETIC: GAMEMD 0x0077B1D0 SYMBOL
// _$E37

// SYNTHETIC: GAMEMD 0x0077B200 SYMBOL
// _$E40

// SYNTHETIC: GAMEMD 0x0077B230 SYMBOL
// _$E43

// SYNTHETIC: GAMEMD 0x0077B240 SYMBOL
// _$E46

// SYNTHETIC: GAMEMD 0x0077B260 SYMBOL
// _$E49

// FUNCTION: GAMEMD 0x0077B280
int __fastcall Get_WOL_Login_Kind(void)
{
	int state = Session.WOLWelcomeChoice;
	if (state == WOL_CHOICE_NONE || state == WOL_CHOICE_MY_INFORMATION) {
		return 0;
	}
	return (state == WOL_CHOICE_WORLD_DOMINATION) + 1;
}

#include "wstring.h"
extern Wstring g_NickName;
int WOLLoginKind = 0;
Wstring WOL_Auto_Login_Persona(void);
Wstring WOL_Last_Valid_Persona(void);
void Clear_Channel_State(void);
void Close_All_Dialogs(void);
int Run_My_Information(void);
void Read_WOL_Settings(void);
void Apply_WOL_Settings(void);
int Login_WOL(void);
void Logout_WOnline(void);
void Shutdown_Chat(void);
int Run_Wonline_Selection_Dialog(void);
int Start_Quick_Match(void);
int Buddy_List_Main(bool first_time);
int WDT_Setup_Game(bool first_time);
void Open_Buddy_Dialog(void);
int Join_WOL_Lobby(HWND window, bool first_time);

#include "wonlres.hh"

// FUNCTION: GAMEMD 0x0077B2A0
int __fastcall Wonline_Main(bool first_time)
{
	while (MouseCursor->Get_Mouse_State() < 0) {
		MouseCursor->Show_Mouse();
	}
	Clear_Channel_State();
	ThemeType theme = Theme.What_Is_Playing();
	if (theme == Theme.From_Name("INTRO")) {
		Theme.Queue_Song(THEME_QUIET);
	}
	Read_WOL_Settings();
	bool shuffle = Theme.Is_Shuffle();
	Theme.Set_Shuffle(true);
	Apply_WOL_Settings();
	if (g_NickName.length() == 0) {
		g_NickName = WOL_Auto_Login_Persona();
		if (g_NickName.length() == 0) {
			WOLOptionsClass options;
			if (options.IsStoreLoginAllowed()) {
				g_NickName = WOL_Last_Valid_Persona();
			}
		}
	}
	int result = WONLINE_BACK;
	bool done = false;
	for (;;) {
		int kind = Get_WOL_Login_Kind();
		if (WOLLoginKind == 0 && kind != 0) {
			result = Login_WOL();
			switch (result) {
			case WONLINE_BACK:
				if (Session.WOLWelcomeChoice == WOL_CHOICE_NONE) {
					Session.Type = GAME_NORMAL;
					Shutdown_Chat();
					Theme.Set_Shuffle(shuffle);
					Close_All_Dialogs();
					return result;
				}
				Session.WOLWelcomeChoice = WOL_CHOICE_NONE;
				Session.WOLReturnChoice = WOL_CHOICE_NONE;
				break;
			case WONLINE_OK:
				WOLLoginKind = kind;
				break;
			default:
				Session.Type = GAME_NORMAL;
				Session.WOLWelcomeChoice = WOL_CHOICE_NONE;
				Session.WOLReturnChoice = WOL_CHOICE_NONE;
				Shutdown_Chat();
				Theme.Set_Shuffle(shuffle);
				Close_All_Dialogs();
				return result;
			}
		}
		Apply_WOL_Settings();
		switch (Session.WOLWelcomeChoice) {
		case WOL_CHOICE_NONE:
			first_time = false;
			result = Run_Wonline_Selection_Dialog();
			done = result != WONLINE_OK;
			break;
		case WOL_CHOICE_QUICK_MATCH:
			if (first_time) {
				Open_Buddy_Dialog();
				Session.WOLWelcomeChoice = WOL_CHOICE_NONE;
			} else {
				result = Start_Quick_Match();
				first_time = false;
				if (result == WONLINE_BACK) {
					Session.WOLWelcomeChoice = WOL_CHOICE_NONE;
				} else {
					done = true;
				}
			}
			break;
		case WOL_CHOICE_QUICK_COOP:
			if (first_time) {
				Open_Buddy_Dialog();
				Session.WOLWelcomeChoice = WOL_CHOICE_NONE;
			} else {
				result = Start_Quick_Match();
				first_time = false;
				if (result == WONLINE_BACK) {
					Session.WOLWelcomeChoice = WOL_CHOICE_NONE;
				} else {
					done = true;
				}
			}
			break;
		case WOL_CHOICE_CUSTOM_MATCH:
			result = Join_WOL_Lobby(NULL, first_time);
			first_time = false;
			if (result == WONLINE_BACK) {
				if (Session.WOLWelcomeChoice == WOL_CHOICE_CUSTOM_MATCH) {
					Session.WOLWelcomeChoice = WOL_CHOICE_NONE;
				}
			} else {
				done = true;
			}
			break;
		case WOL_CHOICE_WORLD_DOMINATION:
			if (first_time) {
				Open_Buddy_Dialog();
			}
			result = WDT_Setup_Game(first_time);
			first_time = false;
			if (result == WONLINE_BACK) {
				Session.WOLWelcomeChoice = WOL_CHOICE_NONE;
			} else {
				done = true;
			}
			break;
		case WOL_CHOICE_PLAY_BUDDY:
			result = Buddy_List_Main(first_time);
			first_time = false;
			if (result == WONLINE_BACK) {
				if (Session.WOLWelcomeChoice == WOL_CHOICE_PLAY_BUDDY) {
					Session.WOLWelcomeChoice = Session.WOLReturnChoice;
					Session.WOLReturnChoice = WOL_CHOICE_NONE;
				}
			} else {
				done = true;
			}
			break;
		case WOL_CHOICE_MY_INFORMATION:
			result = Run_My_Information();
			first_time = false;
			if (result == WONLINE_UNAVAILABLE || result == WONLINE_DOWNLOAD_PATCH) {
				Session.Type = GAME_NORMAL;
				Session.WOLWelcomeChoice = WOL_CHOICE_NONE;
				Session.WOLReturnChoice = WOL_CHOICE_NONE;
				Shutdown_Chat();
				Theme.Set_Shuffle(shuffle);
				Close_All_Dialogs();
				return result;
			}
			if (result == WONLINE_BACK) {
				Session.WOLWelcomeChoice = WOL_CHOICE_NONE;
			}
			break;
		}
		if (result != WONLINE_OK && WOLLoginKind != 0) {
			bool force = false;
			if (done) {
				force = true;
			}
			int kind = Get_WOL_Login_Kind();
			if (WOLLoginKind != kind || force) {
				Logout_WOnline();
				WOLLoginKind = 0;
			}
		}
		if (done) {
			if (result == WONLINE_OK) {
				Close_All_Dialogs();
				return result;
			}
			Shutdown_Chat();
			Session.Type = GAME_NORMAL;
			Theme.Set_Shuffle(shuffle);
			Session.WOLWelcomeChoice = WOL_CHOICE_NONE;
			Session.WOLReturnChoice = WOL_CHOICE_NONE;
			Close_All_Dialogs();
			return WONLINE_BACK;
		}
	}
}

#include <atlbase.h>
extern ATL::CComModule _Module;
#include <atlcom.h>

// SYNTHETIC: GAMEMD 0x0077B620
// ??_Estringdispid@CComTypeInfoHolder@ATL@@QAEPAXI@Z
