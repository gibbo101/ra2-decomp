// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "audattr.h"
#include "geometry.h"
#include "options.h"
#include "_command.h"
#include "_map.h"
#include "_rules.h"
#include "ccfile.h"
#include "ccrand.h"
#include "command.h"
#include "dbgprint.h"
#include "dsurface.h"
#include "globals.h"
#include "init.h"
#include "ipxmgr.h"
#include "keyboard.h"
#include "language\language.h"
#include "mouse.h"
#include "msgbox.h"
#include "ownrdraw.h"
#include "rules.h"
#include "session.h"
#include "techno.h"
#include "theme.h"
#include "vector.h"
#include "vox.h"
#include "diff.hh"
#undef LoadString
#include <stddef.h>
#include "stringtable.h"

namespace OwnerDraw { HWND __fastcall Begin_Dialog(int resource, DLGPROC proc, int param); }

// SYNTHETIC: GAMEMD 0x005FA0D0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x005FA100 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x005FA120 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x005FA140 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x005FA160 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x005FA180 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x005FA1A0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x005FA1E0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x005FA210 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x005FA240 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x005FA270 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x005FA280 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x005FA2A0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x005FA2C0 SYMBOL
// _$E41

#include "movieunlock.h"
#include "resources/resource_ids.h"

MovieUnlockableInfo MovieUnlockableInfo::Common[] = {
	{"A00_F00E", "Name:IntroMovie", -1},
};

MovieUnlockableInfo MovieUnlockableInfo::Allied[] = {
	{"A01_F00e", "Name:All01MD", 2},
	{"A02_F00e", "Name:All02MD", 2},
	{"A03_F00e", "Name:All03MD", 2},
	{"A04_F00e", "Name:All04MD", 2},
	{"A05_F00e", "Name:All05MD", 2},
	{"A06_F00e", "Name:All06MD", 2},
	{"A07_F00e", "Name:All07MD", 2},
	{"A08_F00e", "Name:AllFinalMovie", 2},
	{NULL, NULL, 0},
};

MovieUnlockableInfo MovieUnlockableInfo::Soviet[] = {
	{"S01_F00e", "Name:Sov01MD", 2},
	{"S02_F00e", "Name:Sov02MD", 2},
	{"S03_F00e", "Name:Sov03MD", 2},
	{"S04_F00e", "Name:Sov04MD", 2},
	{"S05_F00e", "Name:Sov05MD", 2},
	{"S06_F00e", "Name:Sov06MD", 2},
	{"S07_F00e", "Name:Sov07MD", 2},
	{"S08_F00e", "Name:SovFinalMovie", 2},
	{NULL, NULL, 0},
};

char const * const OptionsClass::HotkeyName = "WinHotkeys";

extern CCINIClass ConfigINI;
extern AudioAttribs * AudioVoiceAttribs;
extern AudioAttribs * AudioScoreAttribs;
extern AudioAttribs * AudioSoundAttribs;
void __fastcall Set_Speech_Volume(int volume);

// FUNCTION: GAMEMD 0x005FA2E0
int __fastcall Hotkey_To_Key(int hotkey)
{
	int key = hotkey & 0xFF;
	unsigned int mods = (hotkey >> 8) & 0xFF;
	if (mods & HOTKEYF_ALT) {
		key |= KN_ALT_BIT;
	}
	if (mods & HOTKEYF_CONTROL) {
		key |= KN_CTRL_BIT;
	}
	if (mods & HOTKEYF_SHIFT) {
		key |= KN_SHIFT_BIT;
	}
	if (mods & HOTKEYF_EXT) {
		key = 0;
	}
	return key;
}

// FUNCTION: GAMEMD 0x005FA310
int __fastcall Key_To_Hotkey(unsigned short key)
{
	int mods = 0;
	if (key & KN_ALT_BIT) {
		mods = HOTKEYF_ALT;
	}
	if (key & KN_CTRL_BIT) {
		mods |= HOTKEYF_CONTROL;
	}
	if (key & KN_SHIFT_BIT) {
		mods |= HOTKEYF_SHIFT;
	}
	if (key & WWKEY_VK_BIT) {
		mods |= HOTKEYF_EXT;
	}
	return (key & 0xFF) | (mods << 8);
}

// FUNCTION: GAMEMD 0x005FA350
OptionsClass::OptionsClass(void) :
	Difficulty(DIFF_NORMAL),
	GameSpeed(3),
	ScrollRate(3),
	SoundVolume(.7f),
	VoiceVolume(.7f),
	ScoreVolume(.4f),
	AutoScroll(true),
	IsScoreRepeat(false),
	IsScoreShuffle(false),
	IsSidebarOnRight(true),
	SidebarCameoText(true),
	ActionLines(true),
	ShowHidden(false),
	ToolTips(true),
	ScreenWidth(-1),
	ScreenHeight(-1),
	ShellWidth(800),
	ShellHeight(600),
	InGameMusic(true),
	LastUnlockedSovMovie(-1),
	LastUnlockedAllMovie(-1),
	AllowVRAMSidebar(false),
	ScrollMethod(0),
	DetailLevel(2),
	StretchMovies(0),
	AllowHiResModes(0),
	SoundLatency(9),
	Socket(-1),
	NetCard(0),
	KeyForceMove1(KN_LALT),
	KeyForceMove2(KN_LALT),
	KeyForceAttack1(KN_LCTRL),
	KeyForceAttack2(KN_LCTRL),
	KeySelect1(KN_LSHIFT),
	KeySelect2(KN_LSHIFT),
	KeyQueueMove1(KN_Q),
	KeyQueueMove2(KN_Q)
{
	DestNet[0] = '\0';
}

// FUNCTION: GAMEMD 0x005FA430
void OptionsClass::One_Time(void)
{
}

// FUNCTION: GAMEMD 0x005FA440
void OptionsClass::Set_Shuffle(bool on)
{
	IsScoreShuffle = on;
	Theme.Set_Shuffle(on);
	DebugString("ScoreShuffle is %s\n", IsScoreShuffle == true ? "ON" : "OFF");
}

// FUNCTION: GAMEMD 0x005FA470
void OptionsClass::Set_Repeat(bool on)
{
	IsScoreRepeat = on;
	Theme.Set_Repeat(on);
	DebugString("ScoreRepeat is %s\n", IsScoreRepeat == true ? "ON" : "OFF");
}

// FUNCTION: GAMEMD 0x005FA4A0
void OptionsClass::Set_Score_Volume(float volume, bool feedback)
{
	ScoreVolume = MIN(volume, 1.0);
	AudioLevelSet(&AudioScoreAttribs->VolumeLevel, ScoreVolume * AUDIO_VOLUME_MAX);
	Theme.Set_Volume(ScoreVolume * 255.0);
	DebugString("ScoreVolume = %f\n", ScoreVolume);
}

// FUNCTION: GAMEMD 0x005FA510
void OptionsClass::Set_Sound_Volume(float volume, bool feedback)
{
	SoundVolume = MIN(volume, 1.0);
	AudioLevelSet(&AudioSoundAttribs->VolumeLevel, SoundVolume * AUDIO_VOLUME_MAX);
	if (feedback) {
		VocClass::PlayGlobal(Rule->GenericBeep, 1.0f, AUDIO_PAN_CENTER, NULL);
	}
	DebugString("SoundVolume = %f\n", SoundVolume);
}

// FUNCTION: GAMEMD 0x005FA590
void OptionsClass::Set_Voice_Volume(float volume, bool feedback)
{
	VoiceVolume = MIN(volume, 1.0);
	Set_Speech_Volume(VoiceVolume * 255.0);
	AudioLevelSet(&AudioVoiceAttribs->VolumeLevel, VoiceVolume * AUDIO_VOLUME_MAX);
	if (feedback) {
		VocClass::PlayGlobal(Rule->GenericBeep, VoiceVolume, AUDIO_PAN_CENTER, NULL);
	}
	DebugString("VoiceVolume = %f\n", VoiceVolume);
}

// FUNCTION: GAMEMD 0x005FA620
void OptionsClass::Load_Settings(void)
{
	DebugString("--------- Loading SUN.INI settings ---------------\n");

	GameSpeed = ConfigINI.Get_Int("Options", "GameSpeed", GameSpeed);
	DebugString("GameSpeed = %d\n", GameSpeed);

	Difficulty = ConfigINI.Get_Int("Options", "Difficulty", Difficulty);
	Difficulty = MIN(Difficulty, 4);
	Difficulty = MAX(Difficulty, 0);
	DebugString("Difficulty = %d\n", Difficulty);

	CampDifficulty = ConfigINI.Get_Int("Options", "CampDifficulty", CampDifficulty);
	CampDifficulty = MIN(CampDifficulty, DIFF_HARD);
	CampDifficulty = MAX(CampDifficulty, DIFF_EASY);
	DebugString("CampDifficulty = %d\n", CampDifficulty);

	ScrollMethod = ConfigINI.Get_Int("Options", "ScrollMethod", ScrollMethod);
	DebugString("ScrollMethod = %d\n", ScrollMethod);

	ScrollRate = ConfigINI.Get_Int("Options", "ScrollRate", ScrollRate);
	DebugString("ScrollRate = %d\n", ScrollRate);

	AutoScroll = ConfigINI.Get_Bool("Options", "AutoScroll", AutoScroll);
	DebugString("AutoScroll is %s\n", AutoScroll == true ? "ON" : "OFF");

	DetailLevel = ConfigINI.Get_Int("Options", "DetailLevel", DetailLevel);
	DetailLevel = MIN(DetailLevel, 2);
	DetailLevel = MAX(DetailLevel, 0);
	DebugString("DetailLevel = %d\n", DetailLevel);

	IsSidebarOnRight = true;
	DebugString("SideBar on %s\n", IsSidebarOnRight == true ? "RIGHT" : "LEFT");

	SidebarCameoText = ConfigINI.Get_Bool("Options", "SidebarCameoText", SidebarCameoText);
	DebugString("Sidebar Text is %s\n", SidebarCameoText == true ? "ON" : "OFF");

	ActionLines = ConfigINI.Get_Bool("Options", "UnitActionLines", ActionLines);
	DebugString("ActionLines are %s\n", ActionLines == true ? "ON" : "OFF");

	ShowHidden = ConfigINI.Get_Bool("Options", "ShowHidden", ShowHidden);
	DebugString("ShowHidden is %s\n", ShowHidden == true ? "ON" : "OFF");

	ToolTips = ConfigINI.Get_Bool("Options", "ToolTips", ToolTips);
	DebugString("ToolTips are %s\n", ToolTips == true ? "ON" : "OFF");

	ScreenWidth = ConfigINI.Get_Int("Video", "ScreenWidth", ScreenWidth);
	ScreenHeight = ConfigINI.Get_Int("Video", "ScreenHeight", ScreenHeight);
	DebugString("Resolution = %d X %d\n", ScreenWidth, ScreenHeight);

	StretchMovies = ConfigINI.Get_Bool("Video", "StretchMovies", StretchMovies);
	StretchMovies = StretchMovies == true && DSurface::AllowStretchBlits == true;
	DebugString("StretchMovies is %s\n", StretchMovies == true ? "ON" : "OFF");

	AllowHiResModes = ConfigINI.Get_Bool("Video", "AllowHiResModes", AllowHiResModes);
	DebugString("AllowHiRes is %s\n", AllowHiResModes == true ? "ON" : "OFF");

	Debug_IngameModeChange = ConfigINI.Get_Bool("Video", "AllowModeToggle", Debug_IngameModeChange);

	AllowVRAMSidebar = ConfigINI.Get_Bool("Video", "AllowVRAMSidebar", AllowVRAMSidebar);

	Set_Sound_Volume(ConfigINI.Get_Float("Audio", "SoundVolume", SoundVolume), false);
	Set_Voice_Volume(ConfigINI.Get_Float("Audio", "VoiceVolume", VoiceVolume), false);
	Set_Score_Volume(ConfigINI.Get_Float("Audio", "ScoreVolume", ScoreVolume), false);

	Set_Repeat(ConfigINI.Get_Bool("Audio", "IsScoreRepeat", IsScoreRepeat));
	Set_Shuffle(ConfigINI.Get_Bool("Audio", "IsScoreShuffle", IsScoreShuffle));

	InGameMusic = ConfigINI.Get_Bool("Audio", "InGameMusic", InGameMusic);

	LastUnlockedSovMovie = -1;
	LastUnlockedAllMovie = -1;
	wchar_t netid[200];
	ConfigINI.Get_UnicodeString("Network", "NetID", L"", netid, ARRAY_SIZE(netid));
	if (netid[0] != 0) {
		for (wchar_t * c = netid; *c; c++) {
			*c = ~*c;
			if (*c == 0) {
				*c = 0xFFFF;
			}
		}
		wchar_t * token = wcstok(netid, L" ");
		if (token != NULL) {
			LastUnlockedSovMovie = wcstol(token, NULL, 10) - 1;
			token = wcstok(NULL, L" ");
			if (token != NULL) {
				LastUnlockedAllMovie = wcstol(token, NULL, 10) - 1;
			}
		}
	}
	if (LastUnlockedSovMovie < -1 || LastUnlockedSovMovie >= 8) {
		LastUnlockedSovMovie = -1;
	}
	if (LastUnlockedAllMovie < -1 || LastUnlockedAllMovie >= 8) {
		LastUnlockedAllMovie = -1;
	}

	SoundLatency = ConfigINI.Get_Int("Audio", "SoundLatency", SoundLatency);
	DebugString("Emulated sound card latency default = %d\n", SoundLatency);

	Socket = ConfigINI.Get_Int("Network", "Socket", Socket);
	NetCard = ConfigINI.Get_Int("Network", "NetCard", NetCard);
	ConfigINI.Get_String("Network", "DestNet", "", DestNet, sizeof(DestNet));

	DebugString("--------- Complete -------------------------------\n");

	Map.Toggle_Cameo_Text(SidebarCameoText);
	TechnoClass::Set_Action_Lines(ActionLines);
	Setup_Dest_Net();
}

// FUNCTION: GAMEMD 0x005FAD10
void OptionsClass::Save_Settings(void)
{
	CCFileClass file("RA2MD.INI");

	DebugString("Saving game settings\n");

	ConfigINI.Put_Int("Options", "GameSpeed", GameSpeed);
	ConfigINI.Put_Int("Options", "Difficulty", Difficulty);
	ConfigINI.Put_Int("Options", "CampDifficulty", CampDifficulty);
	ConfigINI.Put_Int("Options", "ScrollMethod", ScrollMethod);
	ConfigINI.Put_Int("Options", "ScrollRate", ScrollRate);
	ConfigINI.Put_Bool("Options", "AutoScroll", AutoScroll);
	ConfigINI.Put_Int("Options", "DetailLevel", DetailLevel);
	ConfigINI.Put_Bool("Options", "SidebarCameoText", SidebarCameoText);
	ConfigINI.Put_Bool("Options", "UnitActionLines", ActionLines);
	ConfigINI.Put_Bool("Options", "ShowHidden", ShowHidden);
	ConfigINI.Put_Bool("Options", "ToolTips", ToolTips);
	ConfigINI.Put_Int("Video", "ScreenWidth", ScreenWidth);
	ConfigINI.Put_Int("Video", "ScreenHeight", ScreenHeight);
	ConfigINI.Put_Bool("Video", "StretchMovies", StretchMovies);
	ConfigINI.Put_Float("Audio", "SoundVolume", SoundVolume);
	ConfigINI.Put_Float("Audio", "VoiceVolume", VoiceVolume);
	ConfigINI.Put_Float("Audio", "ScoreVolume", ScoreVolume);
	ConfigINI.Put_Bool("Audio", "IsScoreRepeat", IsScoreRepeat);
	ConfigINI.Put_Bool("Audio", "IsScoreShuffle", IsScoreShuffle);
	ConfigINI.Put_Int("Audio", "SoundLatency", SoundLatency);
	ConfigINI.Put_Bool("Audio", "InGameMusic", InGameMusic);
	ConfigINI.Put_Int("Network", "Socket", Socket);
	ConfigINI.Put_Int("Network", "NetCard", NetCard);
	ConfigINI.Put_String("Network", "DestNet", DestNet);

	wchar_t netid[200];
	swprintf(netid, L"%d %d", LastUnlockedSovMovie + 1, LastUnlockedAllMovie + 1);
	for (wchar_t * c = netid; *c; c++) {
		*c = ~*c;
		if (*c == 0) {
			*c = 0xFFFF;
		}
	}
	ConfigINI.Put_UnicodeString("Network", "NetID", netid);

	ConfigINI.Save(file, false);

	Setup_Dest_Net();
}

// FUNCTION: GAMEMD 0x005FB050
void OptionsClass::Setup_Dest_Net(void)
{
	if (Socket == 0xFFFF) {
		Ipx.Set_Socket(VIRGIN_SOCKET);
	} else if (Socket < 0x4000) {
		Ipx.Set_Socket(Socket + 0x4000);
	}

	int len = strlen(DestNet);
	if (len != 0) {
		char *string = new char[len + 1];
		strcpy(string, DestNet);

		NetNumType net;
		NetNodeType node;

		int i = 0;
		char * p = strtok(string, ".");
		if (p != NULL) {
			while (p) {
				int x;

				sscanf(p, "%x", &x);
				if (i < 4) {
					net[i] = (char)x;
				} else {
					node[i-4] = (char)x;
				}
				i++;
				p = strtok(NULL, ".");
			}

			if (i >= 4) {
				Session.IsBridge = true;
				memset(node, 0xff, sizeof(node));
				Session.BridgeNet = IPXAddressClass(net, node, 0);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005FB160
void OptionsClass::Set(void)
{
	Set_Sound_Volume(SoundVolume, false);
	Set_Voice_Volume(VoiceVolume, false);
	Set_Score_Volume(ScoreVolume, false);
	Set_Repeat(IsScoreRepeat);
	Set_Shuffle(IsScoreShuffle);
	Map.Toggle_Cameo_Text(SidebarCameoText);
	TechnoClass::Set_Action_Lines(ActionLines);
}

// FUNCTION: GAMEMD 0x005FB2E0
int OptionsClass::Normalize_Delay(int delay) const
{
	static int _adjust[][MAX_SPEED_SETTING + 1] = {
		{2,2,1,1,1,1,1,1},
		{3,3,3,2,2,2,1,1},
		{5,4,4,3,3,2,2,1},
		{7,6,5,4,4,4,3,2}
	};
	if (delay) {
		if (delay < 5) {
			delay = _adjust[delay-1][GameSpeed];
		} else {
			delay = ((delay * (MAX_SPEED_SETTING + 1)) / (GameSpeed+1));
		}
	}
	return(delay);
}


// FUNCTION: GAMEMD 0x005FB310
int OptionsClass::Normalize_Volume(int volume) const
{
	return(volume * SoundVolume);
}

namespace OwnerDraw {
	int __fastcall Default_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
	void __fastcall Build_Hotkey_String(unsigned short key, wchar_t * buffer);
}

bool __fastcall Command_Allows_Modified_Key(CommandClass const * command, int key);
bool __fastcall Command_Allows_Key(int key);

#define HKD_FILL_COMMANDS	(WM_USER + 100)
#define HKD_SHOW_COMMAND	(WM_USER + 101)
#define HKD_APPLY_HOTKEY	(WM_USER + 102)
#define HKD_REINIT			(WM_USER + 103)

// FUNCTION: GAMEMD 0x005FB320
BOOL CALLBACK Hotkey_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	wchar_t buffer[64];
	int * retval;
	static int current_selection = -1;

	int result = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (result) {
		return(result);
	}

	retval = (int *)GetWindowLong(window, DWL_USER);

	switch (message) {
		case HKD_APPLY_HOTKEY: {
			HWND list_commands = GetDlgItem(window, IDC_KEY_COMMANDS);
			int selection = SendMessage(list_commands, LB_GETCURSEL, 0, 0);
			if (selection != LB_ERR) {
				CommandClass const * cmd = (CommandClass const *)SendMessage(list_commands, LB_GETITEMDATA, selection, 0);
				HWND hotkey = GetDlgItem(window, IDC_KEY_HOTKEY);
				int key = Hotkey_To_Key(SendMessage(hotkey, HKM_GETHOTKEY, 0, 0));

				if (!Command_Allows_Modified_Key(cmd, key)) {
					HWND error = GetDlgItem(window, IDC_KEY_ERROR);
					SendMessage(error, OD_SETTEXTW, 0, (LPARAM)StringTable::LoadString("Error:CannotMap", NULL, "D:\\ra2mdpost\\Options.CPP", 0x3EC));
				} else if (!Command_Allows_Key(key)) {
					HWND error = GetDlgItem(window, IDC_KEY_ERROR);
					SendMessage(error, OD_SETTEXTW, 0, (LPARAM)StringTable::LoadString("Error:CannotRemap", NULL, "D:\\ra2mdpost\\Options.CPP", 0x3F4));
					return(TRUE);
				} else {
					for (int i = 0; i < HotkeyCommands.Count(); i++) {
						if (HotkeyCommands.Fetch_By_Position(i) == cmd) {
							HotkeyCommands.Remove_Index(HotkeyCommands.Fetch_ID_By_Position(i));
							break;
						}
					}
					if (key != 0) {
						HotkeyCommands.Remove_Index(key);
						HotkeyCommands.Add_Index(key, cmd);
						return(TRUE);
					}
				}
			}
			return(TRUE);
		}

		case HKD_REINIT: {
			HWND cmb_category = GetDlgItem(window, IDC_KEY_CATEGORY);
			SendMessage(cmb_category, CB_RESETCONTENT, 0, 0);
			for (int i = 0; i < AllCommands.Count(); i++) {
				CommandClass const * cmd = AllCommands[i];
				if (SendMessage(cmb_category, OD_COMBOFINDSTRINGW, 0, (LPARAM)cmd->Get_Category()) == -1) {
					SendMessage(cmb_category, OD_COMBOADDSTRINGW, 0, (LPARAM)cmd->Get_Category());
				}
			}
			SendMessage(cmb_category, CB_SETCURSEL, 0, 0);
			current_selection = -1;
			SendMessage(window, HKD_FILL_COMMANDS, 0, 0);
			return(TRUE);
		}

		case HKD_SHOW_COMMAND: {
			HWND list_commands = GetDlgItem(window, IDC_KEY_COMMANDS);
			int selection = SendMessage(list_commands, LB_GETCURSEL, 0, 0);
			if (selection != LB_ERR) {
				CommandClass const * cmd = (CommandClass const *)SendMessage(list_commands, LB_GETITEMDATA, selection, 0);
				HWND description = GetDlgItem(window, IDC_KEY_DESCRIPTION);
				SendMessage(description, OD_SETTEXTW, 0, (LPARAM)cmd->Get_Description());

				int key = 0;
				for (int i = 0; i < HotkeyCommands.Count(); i++) {
					if (HotkeyCommands.Fetch_By_Position(i) == cmd) {
						key = HotkeyCommands.Fetch_ID_By_Position(i);
						break;
					}
				}

				HWND key_label = GetDlgItem(window, IDC_KEY_CURRENT_SHORTCUT);
				OwnerDraw::Build_Hotkey_String(Key_To_Hotkey(key), buffer);
				SendMessage(key_label, OD_SETTEXTW, 0, (LPARAM)buffer);

				HWND hotkey = GetDlgItem(window, IDC_KEY_HOTKEY);
				SendMessage(hotkey, HKM_SETHOTKEY, 0, 0);

				HWND hotkey_name = GetDlgItem(window, IDC_KEY_ASSIGNED_TO);
				SendMessage(hotkey_name, OD_SETTEXTW, 0, (LPARAM)L"");
				return(TRUE);
			}
			return(TRUE);
		}

		case HKD_FILL_COMMANDS: {
			HWND cmb_category = GetDlgItem(window, IDC_KEY_CATEGORY);
			if (SendMessage(cmb_category, CB_GETCURSEL, 0, 0) != current_selection) {
				current_selection = SendMessage(cmb_category, CB_GETCURSEL, 0, 0);
				SendMessage(cmb_category, OD_GETTEXTW, ARRAY_SIZE(buffer), (LPARAM)buffer);
				HWND list_commands = GetDlgItem(window, IDC_KEY_COMMANDS);
				SendMessage(list_commands, LB_RESETCONTENT, 0, 0);
				for (int i = 0; i < AllCommands.Count(); i++) {
					CommandClass const * cmd = AllCommands[i];
					if (wcsicmp(cmd->Get_Category(), buffer) == 0) {
						int index = SendMessage(list_commands, OD_ADDSTRINGW, 0, (LPARAM)cmd->Get_Display_Name());
						if (index != LB_ERR) {
							SendMessage(list_commands, LB_SETITEMDATA, index, (LPARAM)cmd);
						}
					}
				}
				HWND description = GetDlgItem(window, IDC_KEY_DESCRIPTION);
				SendMessage(description, OD_SETTEXTW, 0, (LPARAM)L"");
				HWND key_label = GetDlgItem(window, IDC_KEY_CURRENT_SHORTCUT);
				SendMessage(key_label, OD_SETTEXTW, 0, (LPARAM)L"");
				HWND hotkey_name = GetDlgItem(window, IDC_KEY_ASSIGNED_TO);
				SendMessage(hotkey_name, OD_SETTEXTW, 0, (LPARAM)L"");
				SendMessage(hotkey_name, LB_SETCURSEL, 0, 0);
				SendMessage(window, HKD_SHOW_COMMAND, 0, 0);
				return(TRUE);
			}
			return(TRUE);
		}

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_BACK:
					if (HIWORD(wparam) == BN_CLICKED) {
						CCINIClass ini;
						ini.Clear();

						for (int i = 0; i < HotkeyCommands.Count(); i++) {
							CommandClass const * cmd = HotkeyCommands.Fetch_By_Position(i);
							int key = HotkeyCommands.Fetch_ID_By_Position(i);
							ini.Put_Int("Hotkey", cmd->Get_Unique_Name(), key);
						}

						RawFileClass file("KeyboardMD.ini");
						ini.Save(file, false);
						*retval = IDOK;
						return(TRUE);
					}
					break;

				case IDCANCEL:
					if (HIWORD(wparam) == BN_CLICKED) {
						Init_Hotkeys();
						*retval = 2;
						return(TRUE);
					}
					break;

				case IDC_KEY_COMMANDS:
					if (HIWORD(wparam) == LBN_SELCHANGE) {
						SendMessage(window, HKD_SHOW_COMMAND, 0, 0);
						HWND hotkey = GetDlgItem(window, IDC_KEY_HOTKEY);
						if (hotkey != NULL) {
							SetFocus(hotkey);
							return(TRUE);
						}
					}
					break;

				case IDC_KEY_ASSIGN:
					SendMessage(window, HKD_APPLY_HOTKEY, 0, 0);
					SendMessage(window, HKD_SHOW_COMMAND, 0, 0);
					return(TRUE);

				case IDC_KEY_RESET_ALL:
					if (HIWORD(wparam) == BN_CLICKED) {
						DebugString("Deleting users KEYBOARDMD.INI\n");
						CCFileClass file("KEYBOARDMD.INI");
						file.Delete();
						Init_Hotkeys();
						SendMessage(window, HKD_REINIT, 0, 0);
						return(TRUE);
					}
					break;

				case IDC_KEY_CATEGORY:
					if (HIWORD(wparam) == CBN_SELCHANGE) {
						SendMessage(window, HKD_FILL_COMMANDS, 0, 0);
						return(TRUE);
					}
					break;

				case IDC_KEY_HOTKEY:
					if (HIWORD(wparam) == EN_CHANGE) {
						HWND error = GetDlgItem(window, IDC_KEY_ERROR);
						SendMessage(error, OD_SETTEXTW, 0, (LPARAM)L"");
						int key = Hotkey_To_Key(SendMessage((HWND)lparam, HKM_GETHOTKEY, 0, 0));
						wchar_t const * key_name;
						if (HotkeyCommands.Is_Present(key)) {
							key_name = HotkeyCommands[key]->Get_Display_Name();
							if (key_name == NULL) {
								key_name = L"";
							}
						} else {
							key_name = L"";
						}
						HWND hotkey_name = GetDlgItem(window, IDC_KEY_ASSIGNED_TO);
						SendMessage(hotkey_name, OD_SETTEXTW, 0, (LPARAM)key_name);
						return(TRUE);
					}
					break;
			}
			return(TRUE);

		case OD_SUBCLASSED:
			SendMessage(window, HKD_REINIT, 0, 0);
			return(FALSE);
	}

	return(FALSE);
}

// FUNCTION: GAMEMD 0x005FBEF0
bool OptionsClass::Hotkey_Dialog(void)
{
	int res = -1;

	HWND handle = OwnerDraw::Begin_Dialog(IDD_OPT_KEYBOARD, Hotkey_Dialog_Proc, 0);
	if (handle != NULL) {
		SetWindowLong(handle, DWL_USER, (LONG)&res);
		OwnerDraw::Display_Dialog(handle);
		while (res < 0) {
			if (OwnerDraw::Dialog_Message_Handler() == true) {
				res = 2;
			}
			if (!GameActive) {
				Title_Screen_Restore();
			}
		}
		OwnerDraw::End_Dialog(handle);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005FBF70
int OptionsClass::Get_Scroll_Method(void) const
{
	return(ScrollMethod);
}

// FUNCTION: GAMEMD 0x005FBF80
void OptionsClass::Unlock_Movie(char const * name)
{
	int index = 0;
	bool found = false;
	for (MovieUnlockableInfo * info = MovieUnlockableInfo::Soviet; info->Filename; info++, index++) {
		if (stricmp(name, info->Filename) == 0) {
			found = true;
			break;
		}
	}
	if (!found) {
		index = -1;
	}
	if (index > LastUnlockedSovMovie) {
		LastUnlockedSovMovie = index;
	}

	index = 0;
	found = false;
	for (MovieUnlockableInfo * ainfo = MovieUnlockableInfo::Allied; ainfo->Filename; ainfo++, index++) {
		if (stricmp(name, ainfo->Filename) == 0) {
			found = true;
			break;
		}
	}
	if (!found) {
		index = -1;
	}
	if (index > LastUnlockedAllMovie) {
		LastUnlockedAllMovie = index;
	}
}

// FUNCTION: GAMEMD 0x005FC000
void OptionsClass::Fill_Movie_List(HWND list)
{
	if (MovieUnlockableInfo::Common[0].Filename && MovieUnlockableInfo::Common[0].Description) {
		int item = SendMessage(list, OD_ADDSTRINGW, 0, (LPARAM)StringTable::LoadString(MovieUnlockableInfo::Common[0].Description, NULL, "D:\\ra2mdpost\\Options.CPP", 0x4f1));
		if (item != LB_ERR) {
			SendMessage(list, LB_SETITEMDATA, item, (LPARAM)MovieUnlockableInfo::Common);
		}
	}

	if (LastUnlockedSovMovie >= 0) {
		int count = LastUnlockedSovMovie + 1;
		for (MovieUnlockableInfo * info = MovieUnlockableInfo::Soviet; info->Filename && count > 0; info++, count--) {
			if (info->Filename && info->Description) {
				int item = SendMessage(list, OD_ADDSTRINGW, 0, (LPARAM)StringTable::LoadString(info->Description, NULL, "D:\\ra2mdpost\\Options.CPP", 0x4f1));
				if (item != LB_ERR) {
					SendMessage(list, LB_SETITEMDATA, item, (LPARAM)info);
				}
			}
		}
	}

	if (LastUnlockedAllMovie >= 0) {
		int count = LastUnlockedAllMovie + 1;
		for (MovieUnlockableInfo * info = MovieUnlockableInfo::Allied; info->Filename && count > 0; info++, count--) {
			if (info->Filename && info->Description) {
				int item = SendMessage(list, OD_ADDSTRINGW, 0, (LPARAM)StringTable::LoadString(info->Description, NULL, "D:\\ra2mdpost\\Options.CPP", 0x4f1));
				if (item != LB_ERR) {
					SendMessage(list, LB_SETITEMDATA, item, (LPARAM)info);
				}
			}
		}
	}
}

// TEMPLATE: GAMEMD 0x005FC120
// ?Binary_Search@@YIPAUNodeElement@?$IndexClass@HPBVCommandClass@@@@PAU12@HABU12@@Z
