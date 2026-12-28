// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "keyboard.h"
#include "_keyboar.h"
#include "rect.h"
#include <math.h>
#include <stddef.h>
#include <string.h>
#include <windows.h>
#undef LoadString
#include "ccfile.h"
#include "ccini.h"
#include "scenario.h"
#include "stringtable.h"
#include "geometry.h"

extern bool ScenarioActive;

// SYNTHETIC: GAMEMD 0x0065F310 SYMBOL
// _$E2

// SYNTHETIC: GAMEMD 0x0065F330 SYMBOL
// _$E18
// SYNTHETIC: GAMEMD 0x0065F360 SYMBOL
// _$E21
// SYNTHETIC: GAMEMD 0x0065F380 SYMBOL
// _$E24
// SYNTHETIC: GAMEMD 0x0065F3A0 SYMBOL
// _$E27
// SYNTHETIC: GAMEMD 0x0065F3C0 SYMBOL
// _$E30
// SYNTHETIC: GAMEMD 0x0065F3E0 SYMBOL
// _$E33
// SYNTHETIC: GAMEMD 0x0065F400 SYMBOL
// _$E36
// SYNTHETIC: GAMEMD 0x0065F440 SYMBOL
// _$E39
// SYNTHETIC: GAMEMD 0x0065F470 SYMBOL
// _$E42
// SYNTHETIC: GAMEMD 0x0065F4A0 SYMBOL
// _$E45
// SYNTHETIC: GAMEMD 0x0065F4D0 SYMBOL
// _$E48
// SYNTHETIC: GAMEMD 0x0065F4E0 SYMBOL
// _$E51
// SYNTHETIC: GAMEMD 0x0065F500 SYMBOL
// _$E54

extern bool IgnoreInput;
char * MissionININame = "MISSIONMD.INI";
char * BriefingKey = "Briefing";
wchar_t const * RestateText;

namespace OwnerDraw { void Display_Dialog(HWND window); }
namespace OwnerDraw {
	int __fastcall Default_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
	HWND __fastcall Begin_Dialog(int resource, DLGPROC proc, int param);
	void __fastcall End_Dialog(HWND window);
	bool __fastcall Dialog_Message_Handler(void);
}
#include "mouse.h"
#include "_map.h"
#include "ownrdraw.h"
#include "resources/resource_ids.h"
extern int CALLBACK Restate_Mission_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

// FUNCTION: GAMEMD 0x0065F520
void __fastcall Restate_Mission(ScenarioClass * scen)
{
	bool started = ScenarioActive;
	ScenarioActive = false;

	CCFileClass file;
	CCINIClass ini;
	file.Close();
	file.Set_Name(MissionININame);
	if (file.Is_Available()) {
		ini.Load(file, false, false);
		char const * section = scen->ScenarioName;
		bool found;
		if (BriefingKey == NULL) {
			found = ini.Is_Present(section);
		} else {
			found = ini.Is_Present(section, BriefingKey);
		}
		wchar_t const * text;
		if (found) {
			char buffer[256];
			ini.Get_String(section, BriefingKey, "", buffer, sizeof(buffer));
			text = StringTable::LoadString(buffer, NULL, "D:\\ra2mdpost\\Restate.cpp", 0x87);
		} else {
			text = StringTable::LoadString("Brief:Error", NULL, "D:\\ra2mdpost\\Restate.cpp", 0x8a);
		}
		RestateText = text;

		int result;
		HWND dialog = OwnerDraw::Begin_Dialog(IDD_BRIEFING, Restate_Mission_Dialog_Proc, 0);
		IgnoreInput = true;
		Keyboard->WWKeyboardClass::Clear();
		if (dialog != NULL) {
			SetWindowLongA(dialog, DWL_USER, (LONG)&result);
			OwnerDraw::Display_Dialog(dialog);
			result = 0;
			while (true) {
				if (OwnerDraw::Dialog_Message_Handler()) {
					result = IDC_RETURN;
					break;
				}
				if (result != 0) {
					break;
				}
			}
			OwnerDraw::End_Dialog(dialog);
		}
		Keyboard->WWKeyboardClass::Clear();
		IgnoreInput = Scen->IsInputLocked;
		Map.GScreenClass::Flag_To_Redraw(GS_REDRAW_ALL);
	}
	ScenarioActive = started;
}

// FUNCTION: GAMEMD 0x0065F710
int CALLBACK Restate_Mission_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc != 0) {
		return rc;
	}
	switch (message) {
		case WM_COMMAND:
			if (GetDlgCtrlID((HWND)lparam) == IDC_RETURN && HIWORD(wparam) == BN_CLICKED) {
				*(int *)GetWindowLong(window, DWL_USER) = IDC_RETURN;
			}
			break;
		case OD_SUBCLASSED:
			{
				HWND item = GetDlgItem(window, IDC_BRIEFING_TEXT);
				SendMessage(item, OD_SETTEXTW, 0, (LPARAM)RestateText);
			}
			break;
	}
	return 0;
}
