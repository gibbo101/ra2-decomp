// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "windlg.h"

#include "mainopt.h"

#include "_map.h"
#include "_mixfile.h"
#include "_rect.h"
#include "_surface.h"
#include "convert.h"
#include "data.h"
#include "dbgprint.h"
#include "dsaudio.h"
#include "dsurface.h"
#include "gamedlg.h"
#include "globals.h"
#include "init.h"
#include "language\language.h"
#include "misc.h"
#include "mixfile.h"
#include "msgbox.h"
#include "newmenu.h"
#include "ownrdraw.h"
#include "session.h"
#include "sidebar.h"
#include "sounddlg.h"
#include "techno.h"
#include "geometry.h"
#include "theme.h"
#include "stimer.h"
#include "surface.h"
#include "winfix.h"
#include "wspipx.h"
#include "wwmous.h"

#include "color.hh"

#undef LoadString
#include "stringtable.h"

#include <math.h>
#include "resources/resource_ids.h"

// Asks the network options page to show the chosen card.
#define OD_REFRESH_IPX	(WM_USER + 100)

// SYNTHETIC: GAMEMD 0x0055F760 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x0055F780 SYMBOL
// _$E9
// SYNTHETIC: GAMEMD 0x0055F7B0 SYMBOL
// _$E12
// SYNTHETIC: GAMEMD 0x0055F7D0 SYMBOL
// _$E15
// SYNTHETIC: GAMEMD 0x0055F7F0 SYMBOL
// _$E18
// SYNTHETIC: GAMEMD 0x0055F810 SYMBOL
// _$E21
// SYNTHETIC: GAMEMD 0x0055F830 SYMBOL
// _$E24
// SYNTHETIC: GAMEMD 0x0055F850 SYMBOL
// _$E27
// SYNTHETIC: GAMEMD 0x0055F890 SYMBOL
// _$E30
// SYNTHETIC: GAMEMD 0x0055F8C0 SYMBOL
// _$E33
// SYNTHETIC: GAMEMD 0x0055F8F0 SYMBOL
// _$E36
// SYNTHETIC: GAMEMD 0x0055F920 SYMBOL
// _$E39
// SYNTHETIC: GAMEMD 0x0055F930 SYMBOL
// _$E42
// SYNTHETIC: GAMEMD 0x0055F950 SYMBOL
// _$E45
// SYNTHETIC: GAMEMD 0x0055F970 SYMBOL
// _$E142
GameOptionsClass TempOptions;

// FUNCTION: GAMEMD 0x0055F980
BOOL CALLBACK Mode_Prompt_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc == 0) {
		int * result = (int *)GetWindowLong(window, DWL_USER);
		switch (message) {
			case WM_COMMAND:
				switch (LOWORD(wparam)) {
					case IDC_TRY_MODE_OK:
						*result = IDOK;
						break;

					case IDC_TRY_MODE_CANCEL:
						*result = IDCANCEL;
						return(FALSE);
				}
				break;

			case OD_SUBCLASSED: {
				wchar_t const * text = StringTable::LoadString("TXT_ABOUT_TO_TRY_MODE", NULL, "D:\\ra2mdpost\\MainOpt.cpp", 0xA2);
				HWND item = GetDlgItem(window, IDC_CONFIRM_MODE_TEXT);
				SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
				return(FALSE);
			}
		}
		return(FALSE);
	}
	return(rc);
}

namespace OwnerDraw {
	HWND __fastcall Begin_Dialog(int id, DLGPROC proc, int extra);
	void __fastcall End_Dialog(HWND window);
}

// FUNCTION: GAMEMD 0x0055FA30
bool Mode_Prompt_Dialog(void)
{
	int res = -1;

	HWND dialog = OwnerDraw::Begin_Dialog(IDD_OPT_CONFIRM_MODE, (DLGPROC)Mode_Prompt_Dialog_Proc, 0);
	if (dialog != NULL) {
		SetWindowLong(dialog, DWL_USER, (LONG)&res);
		OwnerDraw::Display_Dialog(dialog);

		while (res < 0) {
			if (OwnerDraw::Dialog_Message_Handler()) {
				break;
			}
			Title_Screen_Restore();
		}
		OwnerDraw::End_Dialog(dialog);
	}
	return(res == IDOK);
}

// FUNCTION: GAMEMD 0x0055FAA0
void Apply_Game_Settings(HWND window)
{
	HWND item = GetDlgItem(window, IDC_DETAIL_LEVEL_SLIDER);
	if (item) {
		int v = SendMessage(item, TBM_GETPOS, 0, 0) ? 2 : 0;
		if (Options.DetailLevel != v) {
			Options.DetailLevel = v;
			Map.Reinit_Cell_Drawers();
		}
	}

	item = GetDlgItem(window, IDC_DIFFICULTY_SLIDER);
	if (item) {
		Options.Difficulty = SendMessage(item, TBM_GETPOS, 0, 0);
	}

	item = GetDlgItem(window, IDC_TARGET_LINES);
	if (item) {
		Options.ActionLines = SendMessage(item, BM_GETCHECK, 0, 0) == BST_CHECKED;
		TechnoClass::Set_Action_Lines(Options.ActionLines);
	}

	item = GetDlgItem(window, IDC_SHOW_HIDDEN);
	if (item) {
		Options.ShowHidden = SendMessage(item, BM_GETCHECK, 0, 0) == BST_CHECKED;
	}

	item = GetDlgItem(window, IDC_TOOLTIPS);
	if (item) {
		Options.ToolTips = SendMessage(item, BM_GETCHECK, 0, 0) == BST_CHECKED;
	}

	item = GetDlgItem(window, IDC_SCROLL_SPEED_SLIDER);
	if (item) {
		Options.ScrollRate = (OptionsClass::MAX_SCROLL_SETTING - 1) - SendMessage(item, TBM_GETPOS, 0, 0);
	}

	item = GetDlgItem(window, IDC_MUSIC_VOLUME);
	if (item) {
		Options.Set_Score_Volume(SendMessage(item, TBM_GETPOS, 0, 0) * 0.1, false);
		if (Options.ScoreVolume == 0.0f) {
			Theme.Queue_Song(Theme.What_Is_Playing());
			Theme.Stop(false);
		}
	}

	item = GetDlgItem(window, IDC_SOUND_VOLUME);
	if (item) {
		Options.Set_Sound_Volume(SendMessage(item, TBM_GETPOS, 0, 0) * 0.1, false);
	}

	item = GetDlgItem(window, IDC_VOICE_VOLUME);
	if (item) {
		Options.Set_Voice_Volume(SendMessage(item, TBM_GETPOS, 0, 0) * 0.1, false);
	}
}

BOOL CALLBACK Main_Options_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
BOOL CALLBACK IPX_Options_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

// FUNCTION: GAMEMD 0x0055FC80
void Main_Options_Dialog(void)
{
	bool old_game_active = GameActive;
	GameActive = false;

	HWND handle;
	int rc;
	int in_rc;

	while (true) {
		do {
			TempOptions = Options;
			rc = -1;
			handle = OwnerDraw::Begin_Dialog(IDD_OPT_MAIN, (DLGPROC)Main_Options_Dialog_Proc, 0);
		} while (handle == NULL);
		SetWindowLong(handle, DWL_USER, (LONG)&rc);
		OwnerDraw::Display_Dialog(handle);

		while (rc < 0) {
			if (OwnerDraw::Dialog_Message_Handler() == true) {
				break;
			}
			Title_Screen_Restore();
		}

		Apply_Game_Settings(handle);
		OwnerDraw::End_Dialog(handle);

		switch (rc) {
			case IDC_OPTMAIN_NETWORK:
				in_rc = -1;
				Session.Read_MultiPlayer_Settings();
				handle = OwnerDraw::Begin_Dialog(IDD_OPT_IPX, (DLGPROC)IPX_Options_Proc, 0);
				if (handle) {
					SetWindowLong(handle, DWL_USER, (LONG)&in_rc);
					OwnerDraw::Display_Dialog(handle);

					while (in_rc < 0) {
						if (OwnerDraw::Dialog_Message_Handler() == true) {
							break;
						}
						Title_Screen_Restore();
					}

					OwnerDraw::End_Dialog(handle);
				}
				break;

			case IDC_OPTMAIN_KEYBOARD:
				Options.Hotkey_Dialog();
				break;

			default:
				Options.Save_Settings();
				GameActive = old_game_active;
				return;
		}
	}
}

namespace OwnerDraw {
	int __fastcall Default_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
}
char const * Main_Options_Detail_Level_Labels[OptionsClass::MAX_DETAIL_SETTING] = {
	"TXT_LOW", "TXT_MEDIUM", "TXT_HIGH"
};

char const * Main_Options_Difficulty_Labels[OptionsClass::MAX_DIFFICULTY_SETTING] = {
	"TXT_EASY", "TXT_NORMAL", "TXT_HARD"
};

char const * Main_Options_Scroll_Speed_Labels[OptionsClass::MAX_SCROLL_SETTING] = {
	"TXT_SLOWEST", "TXT_SLOWER", "TXT_SLOW", "TXT_MEDIUM", "TXT_FAST", "TXT_FASTER", "TXT_FASTEST"
};

extern int AudioDeviceAvailable(void);

// FUNCTION: GAMEMD 0x0055FDB0
BOOL CALLBACK Main_Options_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	enum {
		MIN_WIDTH = 640,
		MIN_HEIGHT = 480,
		MAX_WIDTH = 1024,
		MAX_HEIGHT = 768,
		MAX_HI_WIDTH = 4096,
		MAX_HI_HEIGHT = 4096,
	};

	static int * _video_modes;
	static int _current_mode = -1;
	static bool _initialized = false;
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc == 0) {
		int * result = (int *)GetWindowLong(window, DWL_USER);
		switch (message) {
			case WM_COMMAND:
				switch (LOWORD(wparam)) {
					case IDC_OPTMAIN_NETWORK:
					case IDC_OPTMAIN_KEYBOARD:
						delete [] _video_modes;
						_video_modes = NULL;
						*result = LOWORD(wparam);
						break;
					case IDC_BACK:
						if (HIWORD(wparam) == BN_CLICKED) {
							delete [] _video_modes;
							_video_modes = NULL;
							*(int *)GetWindowLong(window, DWL_USER) = IDC_OPTMAIN_MAINMENU;
						}
						break;
					case IDC_OPTMAIN_RESOLUTION:
						if (HIWORD(wparam) == CBN_SELCHANGE) {
							Center_Window_Within_Window(window, MainWindow);
							HWND list = GetDlgItem(window, IDC_OPTMAIN_RESOLUTION);
							if (list) {
								int selected = ComboBox_GetCurSel(list);
								int index = ComboBox_GetItemData(list, selected);
								TempOptions.ScreenWidth = _video_modes[2 * index];
								TempOptions.ScreenHeight = _video_modes[2 * index + 1];
								if (TempOptions.ScreenWidth != Options.ScreenWidth || TempOptions.ScreenHeight != Options.ScreenHeight) {
									Options.ScreenWidth = TempOptions.ScreenWidth;
									Options.ScreenHeight = TempOptions.ScreenHeight;
								}
							}
						}
						break;
				}
				break;
			case WM_DESTROY:
				if (_video_modes != NULL) {
					delete [] _video_modes;
					_video_modes = NULL;
				}
				break;
			case WM_HSCROLL:
				if (LOWORD(wparam) == SB_THUMBTRACK) {
					int index = HIWORD(wparam);
					char const * name;
					HWND handle = NULL;
					if ((HWND)lparam == GetDlgItem(window, IDC_DETAIL_LEVEL_SLIDER)) {
						int detail = index;
						if (index) detail = 2;
						name = Main_Options_Detail_Level_Labels[detail];
						handle = GetDlgItem(window, IDC_DETAIL_LEVEL_LABEL);
					} else if ((HWND)lparam == GetDlgItem(window, IDC_DIFFICULTY_SLIDER)) {
						name = Main_Options_Difficulty_Labels[index];
						handle = GetDlgItem(window, IDC_DIFFICULTY_LABEL);
					} else if ((HWND)lparam == GetDlgItem(window, IDC_SCROLL_SPEED_SLIDER)) {
						name = Main_Options_Scroll_Speed_Labels[index];
						handle = GetDlgItem(window, IDC_SCROLL_SPEED_LABEL);
					} else if ((HWND)lparam == GetDlgItem(window, IDC_MUSIC_VOLUME)) {
						if (_initialized) Options.Set_Score_Volume(SendMessage((HWND)lparam, TBM_GETPOS, 0, 0) * 0.1, true);
					} else if ((HWND)lparam == GetDlgItem(window, IDC_SOUND_VOLUME)) {
						if (_initialized) Options.Set_Sound_Volume(SendMessage((HWND)lparam, TBM_GETPOS, 0, 0) * 0.1, true);
					} else if ((HWND)lparam == GetDlgItem(window, IDC_VOICE_VOLUME)) {
						if (_initialized) Options.Set_Voice_Volume(SendMessage((HWND)lparam, TBM_GETPOS, 0, 0) * 0.1, true);
					}
					if (handle) {
						wchar_t const * text = StringTable::LoadString(name, NULL, "D:\\ra2mdpost\\MainOpt.cpp", 0x229);
						SendMessage(handle, OD_SETTEXTW, 0, (LPARAM)text);
					}
				}
				break;
			case OD_SUBCLASSED: {
				_initialized = false;
				HWND handle = GetDlgItem(window, IDC_DETAIL_LEVEL_SLIDER);
				if (handle) {
					SendMessage(handle, OD_TRACKNUMBERS, 0, 0);
					Slider_SetRange(handle, 0, 1);
					Slider_SetPos(handle, Options.DetailLevel != 0);
				}
				HWND list = GetDlgItem(window, IDC_OPTMAIN_RESOLUTION);
				if (Options.AllowHiResModes) {
					_video_modes = EnumDisplayModes(MIN_WIDTH, MIN_HEIGHT, MAX_HI_WIDTH, MAX_HI_HEIGHT, 16);
				} else {
					_video_modes = EnumDisplayModes(MIN_WIDTH, MIN_HEIGHT, MAX_WIDTH, MAX_HEIGHT, 16);
				}
				int * modes = _video_modes;
				int initial_mode = -1;
				int mode_index = 0;
				int item_index = 0;
				if (modes != NULL) {
					while (*modes != 0) {
						int width = *modes++;
						int height = *modes++;
						if (Options.AllowHiResModes || width == 640 || width == 800 || width == 1024) {
							if (width == TempOptions.ScreenWidth && height == TempOptions.ScreenHeight) initial_mode = mode_index;
							char buffer[64];
							sprintf(buffer, "%d x %d x 16", width, height);
							int index = SendMessage(list, OD_COMBOADDSTRING, 0, (LPARAM)buffer);
							ComboBox_SetItemData(list, index, item_index);
							mode_index++;
							item_index++;
						} else {
							item_index++;
						}
					}
				}
				ComboBox_SetCurSel(list, initial_mode);
				_current_mode = initial_mode;
				handle = GetDlgItem(window, IDC_DIFFICULTY_SLIDER);
				if (handle) {
					SendMessage(handle, OD_TRACKNUMBERS, 0, 0);
					Slider_SetRange(handle, 0, OptionsClass::MAX_DIFFICULTY_SETTING - 1);
					Slider_SetPos(handle, Options.Difficulty);
				}
				handle = GetDlgItem(window, IDC_TARGET_LINES);
				if (handle) Button_SetCheck(handle, Options.ActionLines != false);
				handle = GetDlgItem(window, IDC_SHOW_HIDDEN);
				if (handle) Button_SetCheck(handle, Options.ShowHidden != false);
				handle = GetDlgItem(window, IDC_TOOLTIPS);
				if (handle) Button_SetCheck(handle, Options.ToolTips != false);
				handle = GetDlgItem(window, IDC_SCROLL_SPEED_SLIDER);
				if (handle) {
					SendMessage(handle, OD_TRACKNUMBERS, 0, 0);
					Slider_SetRange(handle, 0, OptionsClass::MAX_SCROLL_SETTING - 1);
					Slider_SetPos(handle, (OptionsClass::MAX_SCROLL_SETTING - 1) - Options.ScrollRate);
				}
				int available = AudioDeviceAvailable();
				handle = GetDlgItem(window, IDC_MUSIC_VOLUME);
				if (handle) {
					SendMessage(handle, OD_TRACKSILENT, 0, 0);
					Slider_SetRange(handle, 0, 10);
					Slider_SetPos(handle, (int)(Options.ScoreVolume * 10.0 + 0.5));
					EnableWindow(handle, available);
				}
				handle = GetDlgItem(window, IDC_SOUND_VOLUME);
				if (handle) {
					SendMessage(handle, OD_TRACKSILENT, 0, 0);
					Slider_SetRange(handle, 0, 10);
					Slider_SetPos(handle, (int)(Options.SoundVolume * 10.0 + 0.5));
					EnableWindow(handle, available);
				}
				handle = GetDlgItem(window, IDC_VOICE_VOLUME);
				if (handle) {
					SendMessage(handle, OD_TRACKSILENT, 0, 0);
					Slider_SetRange(handle, 0, 10);
					Slider_SetPos(handle, (int)(Options.VoiceVolume * 10.0 + 0.5));
					EnableWindow(handle, available);
				}
				_initialized = true;
				break;
			}
		}
		return FALSE;
	}
	return rc;
}


#include "ccini.h"
#include "rawfile.h"
#include "firewall.h"

extern WinsockInterfaceClass * PacketTransport;
extern CCINIClass ConfigINI;

bool __fastcall Focus_Next_Tab_Item(HWND window, bool previous);

// FUNCTION: GAMEMD 0x00560480
BOOL CALLBACK IPX_Options_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	static int _current_ipx = -1;

	HWND handle;
	int i;
	bool inited;
	int *result;
	char socket_string[16];
	char addr_string[32];

	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);

	if (rc == 0) {
		result = (int *)GetWindowLong(window, DWL_USER);

		switch (message) {
			case OD_SUBCLASSED: {
				char addr_str[64];
				HWND combobox = GetDlgItem(window, IDC_IPX_NETCARD);

				inited = false;
				if (PacketTransport == NULL) {
					PacketTransport = new IPXInterfaceClass;
					PacketTransport->Init();
					inited = true;
				}

				if (PacketTransport != NULL) {
					DebugString("Creating IPX Interface\n");
					IPXInterfaceClass *ipxi = (IPXInterfaceClass *)PacketTransport;
					for (i = 0; i < 20; i++) {
						if (ipxi->Get_Network_Card_Address_As_String(i, addr_str, sizeof(addr_str))) {
							DebugString("Got address for network card %d\n", i);
							DebugString("Address is %s\n", addr_str);
							if (SendMessage(combobox, OD_COMBOFINDSTRING, 0, (LPARAM)addr_str) == -1) {
								SendMessage(combobox, OD_COMBOADDSTRING, 0, (LPARAM)addr_str);
							}
						}
					}
				}

				if (inited) {
					delete PacketTransport;
					PacketTransport = NULL;
				}

				if (SendMessage(combobox, CB_GETCOUNT, 0, 0) == 0) {
					SendMessage(combobox, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_NO_BOUND_NET_CARD", NULL, "D:\\ra2mdpost\\MainOpt.cpp", 0x37E));
				}
				int netcard = Options.NetCard;
				if (netcard < 0 || netcard >= SendMessage(combobox, CB_GETCOUNT, 0, 0)) {
					netcard = 0;
				}
				SendMessage(combobox, CB_SETCURSEL, netcard, 0);
				SendMessage(window, OD_REFRESH_IPX, 0, 0);

				_current_ipx = -1;
				handle = GetDlgItem(window, IDC_IPX_SOCKET);
				if (Options.Socket != 0xFFFF) {
					sprintf(socket_string, "%d", Options.Socket);
					SendMessage(handle, OD_SETTEXT, 0, (LPARAM)socket_string);
				}
				SendMessage(handle, EM_LIMITTEXT, 5, 0);
				handle = GetDlgItem(window, IDC_IPX_DESTNET);
				if (strlen(Options.DestNet)) {
					SendMessage(handle, OD_SETTEXT, 0, (LPARAM)Options.DestNet);
				}
				SendMessage(handle, EM_LIMITTEXT, 11, 0);
				if (Session.SendDelay) {
					SendDlgItemMessage(window, IDC_IPX_FIREWALL, BM_SETCHECK, BST_CHECKED, 0);
				} else {
					SendDlgItemMessage(window, IDC_IPX_FIREWALL, BM_SETCHECK, BST_UNCHECKED, 0);
				}
				handle = GetDlgItem(window, IDC_IPX_PORT);
				if (handle != (HWND)-1 && Session.PortNumberOverride) {
					sprintf(socket_string, "%d", Session.PortNumberOverride);
					SendMessage(handle, OD_SETTEXT, 0, (LPARAM)socket_string);
				}
				return(0);
			}

			case OD_TABPRESSED:
				Focus_Next_Tab_Item((HWND)lparam, wparam != 0);
				return(0);

			case WM_COMMAND: {
				switch (LOWORD(wparam)) {
					case IDOK: {
						handle = GetDlgItem(window, IDC_IPX_SOCKET);
						SendMessage(handle, OD_GETTEXT, sizeof(socket_string), (LPARAM)socket_string);
						unsigned short socket;
						if (strlen(socket_string)) {
							socket = atoi(socket_string);
							if (strlen(socket_string) > 5 || socket > 16383) {
								WWMessageBox().Process(StringTable::LoadString("TXT_INVALID_SOCKET", NULL, "D:\\ra2mdpost\\MainOpt.cpp", 0x3D7), StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\MainOpt.cpp", 0x3D7), NULL, NULL);
								return(0);
							}
						} else {
							socket = -1;
						}
						handle = GetDlgItem(window, IDC_IPX_DESTNET);
						SendMessage(handle, OD_GETTEXT, sizeof(addr_string), (LPARAM)addr_string);
						char dest_net[32];
						strncpy(dest_net, addr_string, sizeof(addr_string));

						if (strlen(addr_string)) {
							int i = 0;
							char *octet = strtok(addr_string, ".");
							int net[4];
							net[0] = -1;
							net[1] = -1;
							net[2] = -1;
							net[3] = -1;
							if (octet != NULL) {
								while (octet) {
									sscanf(octet, "%x", &net[i]);
									i++;
									octet = strtok(NULL, ".");
								}
							}
							if ((unsigned char)net[0] != net[0] || (unsigned char)net[1] != net[1] || (unsigned char)net[2] != net[2] || (unsigned char)net[3] != net[3]) {
								WWMessageBox().Process(StringTable::LoadString("TXT_DESTNET_ADDR_ERROR", NULL, "D:\\ra2mdpost\\MainOpt.cpp", 0x3F9), StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\MainOpt.cpp", 0x3F9), NULL, NULL);
								return(0);
							}
						}

						handle = GetDlgItem(window, IDC_IPX_NETCARD);
						Options.NetCard = SendMessage(handle, CB_GETCURSEL, 0, 0);
						Options.Socket = socket;
						strcpy(Options.DestNet, dest_net);

						handle = GetDlgItem(window, IDC_IPX_PORT);
						char port_string[32];
						memset(port_string, 0, sizeof(port_string));
						SendMessage(handle, OD_GETTEXT, 8, (LPARAM)port_string);
						char port_copy[32];
						strncpy(port_copy, port_string, sizeof(port_string));
						int port = atoi(port_copy);
						if (port > 0xFFFF) {
							WWMessageBox().Process(StringTable::LoadString("TXT_PORT_NUMBER_ERROR", NULL, "D:\\ra2mdpost\\MainOpt.cpp", 0x422), StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\MainOpt.cpp", 0x422), NULL, NULL);
							return(0);
						}

						if (SendDlgItemMessage(window, IDC_IPX_FIREWALL, BM_GETCHECK, 0, 0) == BST_CHECKED) {
							if (!Session.SendDelay) {
								WWMessageBox().Process(StringTable::LoadString("TXT_FIREWALL_SETTINGS_WARNING1", NULL, "D:\\ra2mdpost\\MainOpt.cpp", 0x42B), StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\MainOpt.cpp", 0x42B), NULL, NULL);
							}
							Session.SendDelay = true;
						} else {
							Session.SendDelay = false;
						}

						if (port > 0 && Session.PortNumberOverride == 0) {
							WWMessageBox().Process(StringTable::LoadString("TXT_FIREWALL_SETTINGS_WARNING2", NULL, "D:\\ra2mdpost\\MainOpt.cpp", 0x436), StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\MainOpt.cpp", 0x436), NULL, NULL);
						}
						Session.PortNumberOverride = port;
						FirewallHelper.Clear();

						RawFileClass file("RA2MD.INI");
						ConfigINI.Put_Bool("MultiPlayer", "SendDelay", Session.SendDelay);
						ConfigINI.Put_Int("MultiPlayer", "PortNumberOverride", Session.PortNumberOverride, 0);
						ConfigINI.Save(file, false);
						break;
					}

					case IDCANCEL:
						break;

					case IDC_IPX_NETCARD:
						handle = GetDlgItem(window, IDC_IPX_NETCARD);
						_current_ipx = SendMessage(handle, CB_GETCURSEL, 0, 0);
						return(0);

					default:
						return(0);
				}
				*result = 2;
			}
		}
		rc = 0;
	}

	return(rc);
}

#include "filesystem.h"

extern const int SidebarWidth;
Rect Get_Title_Screen_Area(void);
void Relayout_Interface_Art(int width, int height);
HWND WS_Next_Lower_Dialog(HWND window);

namespace OwnerDraw {
	void __fastcall UpdateControlPosition(HWND dialog, LPARAM lparam);
}

// FUNCTION: GAMEMD 0x00560BF0
bool Change_Display_Mode(int width, int height)
{
	DebugString("About to set video mode\n");

	Point2D oldsize(VideoModeWidth, VideoModeHeight);

	int redleft = DSurface::Get_Red_Left();
	int redright = DSurface::Get_Red_Right();
	int greenleft = DSurface::Get_Green_Left();
	int greenright = DSurface::Get_Green_Right();
	int blueleft = DSurface::Get_Blue_Left();
	int blueright = DSurface::Get_Blue_Right();

	Hide_Mouse();

	Wait_Blit();

	if (WindowedMode == true) {
		VisibleRect = Rect(0, 0, width, height);
		VideoModeWidth = width;
		VideoModeHeight = height;
		DebugString("VisibleRect: %dx%d\n", width, height);
	} else {
		if (MouseCursor != NULL) {
			DebugString("Removing mouse handler\n");
			delete MouseCursor;
			MouseCursor = NULL;
		}

		if (VisibleSurface != NULL) {
			DebugString("Deleting primary surface\n");
			delete VisibleSurface;
			VisibleSurface = NULL;
		}

		if (!Set_Video_Mode(MainWindow, width, height, 16)) {
			DebugString("Set_Video_Mode failed.\n");

			DebugString("Restoring primary surface\n");
			VisibleSurface = DSurface::Create_Primary();

			DebugString("Restoring mouse handler\n");
			MouseCursor = new WWMouseClass((DSurface *)VisibleSurface, MainWindow);

			void const * mouseshp = FileSystem::LoadFile("MOUSE.SHA", false);
			if (mouseshp != NULL) {
				Point2D hotspot = Point2D(0, 0);
				Set_Mouse_Cursor(hotspot, (ShapeSet const *)mouseshp, 0);
			}

			Map.Set_Default_Mouse(MOUSE_NORMAL);
			Map.Override_Mouse_Shape(MOUSE_NORMAL);

			Show_Mouse();

			return(false);
		}

		DebugString("Mode apparently set OK\n");
		VisibleRect = Rect(0, 0, width, height);
		DebugString("VisibleRect: %dx%d\n", width, height);
	}

	if (AlternateSurface != NULL) {
		DebugString("Deleting AlternateSurface\n");
		delete AlternateSurface;
		AlternateSurface = NULL;
	}

	if (HiddenSurface != NULL) {
		DebugString("Deleting HiddenSurface\n");
		delete HiddenSurface;
		HiddenSurface = NULL;
	}

	if (TileSurface != NULL) {
		DebugString("Deleting TileSurface\n");
		delete TileSurface;
		TileSurface = NULL;
	}

	if (SidebarSurface != NULL) {
		DebugString("Deleting SidebarSurface\n");
		delete SidebarSurface;
		SidebarSurface = NULL;
	}

	if (CompositeSurface != NULL) {
		DebugString("Deleting CompositeSurface\n");
		delete CompositeSurface;
		CompositeSurface = NULL;
	}

	if (WindowedMode == false) {
		DebugString("Setting new window size to %dx%d\n", width, height);
		SetWindowPos(MainWindow, HWND_TOP, 0, 0, width, height, SWP_NOMOVE);
		DebugString("Creating primary surface\n");
		VisibleSurface = DSurface::Create_Primary();
	} else {
		DebugString("Setting new window size to %dx%d\n", width, height);
		RECT windowrect;
		SetRect(&windowrect, 0, 0, width, height);
		AdjustWindowRectEx(&windowrect, GetWindowLong(MainWindow, GWL_STYLE), GetMenu(MainWindow) != 0, GetWindowLong(MainWindow, GWL_EXSTYLE));
		MoveWindow(MainWindow, 0, 0, windowrect.right - windowrect.left, windowrect.bottom - windowrect.top, TRUE);
	}

	Rect temp = Get_Title_Screen_Area();

	Allocate_Surfaces(VisibleRect, Rect(0, 0, temp.Width, VisibleRect.Height), Rect(0, 0, temp.Width, VisibleRect.Height), Rect(0, 0, SidebarWidth, VisibleRect.Height), false);
	LogicalSurface = HiddenSurface;

	DebugString("Recalc color remap tables\n");
	ConvertClass::Reinitialize_Hicolor_Tables(redleft, redright, greenleft, greenright, blueleft, blueright);

	if (MouseCursor == NULL) {
		MouseCursor = new WWMouseClass((DSurface *)VisibleSurface, MainWindow);

		void const * mouseshp = FileSystem::LoadFile("MOUSE.SHA", false);
		if (mouseshp != NULL) {
			Point2D hotspot = Point2D(0, 0);
			Set_Mouse_Cursor(hotspot, (ShapeSet const *)mouseshp, 0);
		}

		Map.Set_Default_Mouse(MOUSE_NORMAL);
		Map.Override_Mouse_Shape(MOUSE_NORMAL);

		Show_Mouse();
	} else {
		((WWMouseClass *)MouseCursor)->Calc_Confining_Rect();
	}

	Map.Set_View_Dimensions(temp);
	Relayout_Interface_Art(VideoModeWidth, VideoModeHeight);
	Map.Init_IO();
	Map.Activate(1);
	Map.Reposition_Sidebar();
	Map.Flag_To_Redraw(GS_REDRAW_ALL);

	HWND dialog = WS_Top_Window();
	while (dialog != NULL) {
		On_WM_NCDESTROY(dialog);
		OwnerDraw::UpdateControlPosition(dialog, (LPARAM)&oldsize);
		dialog = WS_Next_Lower_Dialog(dialog);
	}

	Show_Mouse();

	DebugString("Mode change complete.\n");

	return(true);
}

BOOL CALLBACK Confirm_Mode_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
void __fastcall Darken_Surface(Surface * surface, bool update);

// FUNCTION: GAMEMD 0x00561180
bool Test_Display_Mode_Dialog(int width, int height)
{
	int rc = -1;

	DebugString("Testing display mode @ %dx%d\n", width, height);
	Hide_Mouse();
	HiddenSurface->Fill(TBLACK);
	Update_Visible_Surface();

	if (!Change_Display_Mode(width, height)) {
		return(false);
	}

	HiddenSurface->Fill(TBLACK);
	Update_Visible_Surface();
	Show_Mouse();
	Darken_Surface(NULL, true);

	HWND dialog = OwnerDraw::Begin_Dialog(IDD_OPT_CONFIRM_MODE, (DLGPROC)Confirm_Mode_Dialog_Proc, 0);
	if (dialog) {
		SetWindowLong(dialog, DWL_USER, (LONG)&rc);
		OwnerDraw::Display_Dialog(dialog);

		CDTimerClass<SystemTimerClass> timer = 10 * TIMER_SECOND;
		while (rc < 0) {
			if (OwnerDraw::Dialog_Message_Handler() == true) {
				break;
			}
			Title_Screen_Restore();
			if (timer <= 0) {
				PostMessage(dialog, WM_COMMAND, IDC_TRY_MODE_CANCEL, 0);
				timer = 5 * TIMER_SECOND;
			}
		}

		OwnerDraw::End_Dialog(dialog);
		if (rc != IDOK) {
			DebugString("Resetting display mode @ %dx%d\n", Options.ScreenWidth, Options.ScreenHeight);
			Change_Display_Mode(Options.ScreenWidth, Options.ScreenHeight);
			LogicalSurface = HiddenSurface;
			return(false);
		}
	}

	DebugString("Keeping display mode @ %dx%d\n", width, height);
	LogicalSurface = HiddenSurface;
	return(true);
}

// FUNCTION: GAMEMD 0x00561350
BOOL CALLBACK Confirm_Mode_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc == 0) {
		int * result = (int *)GetWindowLong(window, DWL_USER);
		switch (message) {
			case WM_COMMAND:
				switch (LOWORD(wparam)) {
					case IDC_TRY_MODE_OK:
						*result = IDOK;
						break;

					case IDC_TRY_MODE_CANCEL:
						*result = IDCANCEL;
						return(FALSE);
				}
				break;

			case OD_SUBCLASSED: {
				wchar_t const * text = StringTable::LoadString("GUI:ConfirmModeChange", NULL, "D:\\ra2mdpost\\MainOpt.cpp", 0x5DD);
				HWND item = GetDlgItem(window, IDC_CONFIRM_MODE_TEXT);
				SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
				return(FALSE);
			}
		}
		return(FALSE);
	}
	return(rc);
}


// FUNCTION: GAMEMD 0x00561400
BOOL CALLBACK Display_Options_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	enum {
		MIN_WIDTH = 640,
		MIN_HEIGHT = 480,
		MAX_WIDTH = 1024,
		MAX_HEIGHT = 768,
		MAX_HI_WIDTH = 4096,
		MAX_HI_HEIGHT = 4096,
	};

	static int * _modes = NULL;
	static int _current_mode = -1;
	static int _previous_mode = -1;
	static bool _initialized = true;

	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc != 0) {
		return(rc);
	}

	int * result = (int *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_DISPLAY_RESLIST: {
					HWND list = GetDlgItem(window, IDC_DISPLAY_RESLIST);
					_current_mode = ListBox_GetCurSel(list);
				}
				break;

				case IDOK:
				case IDC_DISPLAY_OK: {
					if (_previous_mode != _current_mode) {
						Center_Window_Within_Window(window, MainWindow);
						HWND list = GetDlgItem(window, IDC_DISPLAY_RESLIST);
						if (list) {
							int index = ListBox_GetItemData(list, _current_mode);
							int * modes = &_modes[2 * index];
							TempOptions.ScreenWidth = modes[0];
							TempOptions.ScreenHeight = modes[1];
						}
					}
					HWND button = GetDlgItem(window, IDC_STRETCH_MOVIES);
					if (button) {
						Options.StretchMovies = Button_GetCheck(button) == BST_CHECKED;
					}
					delete [] _modes;
					_modes = NULL;
					*result = IDOK;
				}
				break;

				case IDC_BACK:
					delete [] _modes;
					_modes = NULL;
					*result = IDCANCEL;
					break;
			}
			break;

		case OD_SUBCLASSED: {
			HWND list = GetDlgItem(window, IDC_DISPLAY_RESLIST);
			if (Options.AllowHiResModes) {
				_modes = EnumDisplayModes(MIN_WIDTH, MIN_HEIGHT, MAX_HI_WIDTH, MAX_HI_HEIGHT, 16);
			} else {
				_modes = EnumDisplayModes(MIN_WIDTH, MIN_HEIGHT, MAX_WIDTH, MAX_HEIGHT, 16);
			}
			int * modes = _modes;
			int item_index = 0;
			int initial_mode = -1;
			int mode_index = 0;
			if (modes != NULL) {
				while (*modes != 0) {
					int width = *modes++;
					int height = *modes++;
					if (Options.AllowHiResModes || width == MIN_WIDTH || width == 800 || width == MAX_WIDTH) {
						if (width == TempOptions.ScreenWidth && height == TempOptions.ScreenHeight) {
							initial_mode = mode_index;
						}
						char buffer[64];
						sprintf(buffer, "%d x %d x 16", width, height);
						int index = (int)SendMessage(list, OD_ADDSTRING, 0, (LPARAM)buffer);
						ListBox_SetItemData(list, index, item_index);
						mode_index++;
						item_index++;
					} else {
						item_index++;
					}
				}
			}
			ListBox_SetCurSel(list, initial_mode);
			_initialized = true;
			_current_mode = initial_mode;
			_previous_mode = initial_mode;

			HWND button = GetDlgItem(window, IDC_STRETCH_MOVIES);
			if (button) {
				bool stretch = Options.StretchMovies == true && DSurface::AllowStretchBlits == true;
				Button_SetCheck(button, stretch != false);
				EnableWindow(button, (BOOL)DSurface::AllowStretchBlits);
			}
		}
		break;

	}
	return(0);
}
