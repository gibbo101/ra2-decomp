// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"

int Channel_Version(void);
#include "modemgst.h"
#include "_rules.h"
#include "_timer.h"
#include "addon.h"
#include "conquer.h"
#include "data.h"
#include "dbgprint.h"
#include "globals.h"
#include "goptions.h"
#include "houstype.h"
#include "init.h"
#include "language\language.h"
#include "lzostraw.h"
#include "mapgen.h"
#include "mplayer.h"
#include "msgbox.h"
#include "msgloop.h"
#include "netshare.h"
#include "nulldlg.h"
#include "nullmgr.h"
#include "odcombo.h"
#include "ownrdraw.h"
#include "rules.h"
#include "scenario.h"
#include "sendfile.h"
#include "stimer.h"
#include "timer.h"
#include "trim.h"
#include "winstub.h"
#include "xstraw.h"

#undef LoadString
#include "stringtable.h"

#include <math.h>
#include "geometry.h"
#include "resources/resource_ids.h"
#include "audattr.h"

void __fastcall WideToCharString(char * dest, wchar_t const * src, int count);

namespace OwnerDraw { HWND __fastcall Begin_Dialog(int resource, DLGPROC proc, int param); }

// SYNTHETIC: GAMEMD 0x005B47A0 SYMBOL
// _$E9
// SYNTHETIC: GAMEMD 0x005B47C0 SYMBOL
// _$E13
// SYNTHETIC: GAMEMD 0x005B47F0 SYMBOL
// _$E16
// SYNTHETIC: GAMEMD 0x005B4810 SYMBOL
// _$E19
// SYNTHETIC: GAMEMD 0x005B4830 SYMBOL
// _$E22
// SYNTHETIC: GAMEMD 0x005B4850 SYMBOL
// _$E25
// SYNTHETIC: GAMEMD 0x005B4870 SYMBOL
// _$E28
// SYNTHETIC: GAMEMD 0x005B4890 SYMBOL
// _$E31
// SYNTHETIC: GAMEMD 0x005B48D0 SYMBOL
// _$E34
// SYNTHETIC: GAMEMD 0x005B4900 SYMBOL
// _$E37
// SYNTHETIC: GAMEMD 0x005B4930 SYMBOL
// _$E40
// SYNTHETIC: GAMEMD 0x005B4960 SYMBOL
// _$E43
// SYNTHETIC: GAMEMD 0x005B4970 SYMBOL
// _$E46

void __fastcall Char_To_Wide(wchar_t * dest, char const * source, int limit);
wchar_t * __fastcall Narrow_To_Wide(char const * narrow);
wchar_t * __fastcall wcstrim(wchar_t * buffer);

// SYNTHETIC: GAMEMD 0x005B4990 SYMBOL
// _$E49

BOOL CALLBACK Modem_Guest_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

// FUNCTION: GAMEMD 0x005B49B0
bool ModemGuest::Dialog(void)
{
	bool started = false;

	DebugString("ModemGuest.Dialog(enter)\n");

	RC = -1;
	_Dialog = OwnerDraw::Begin_Dialog(IDD_MODEM_GUEST, Modem_Guest_Dialog_Proc, 0);

	if (_Dialog != NULL) {
		SetWindowLong(_Dialog, DWL_USER, (LONG)this);

		InitDialog();
		OwnerDraw::Display_Dialog(_Dialog);

		Changed = false;
		Transmit = true;
		TransmitTime = TickCount;
		TheirResponseTime = 10000;
		LastMsgTime = TickCount;
		MsgTimeout = 20 * TIMER_SECOND;
		TimingTime = 0;
		TheirName[0] = '\0';
		TheirColor = -1;
		TheirHouse = HOUSE_NONE;

		CheatCheck = RulesClass::Get_Rule_Unique_ID();
		RulesClass::Load_Art_INI();
		ArtCheatCheck = RulesClass::Get_Art_Unique_ID();
		AICheatCheck = RulesClass::Get_AI_Unique_ID();

		while (RC < 0) {
			if (OwnerDraw::Dialog_Message_Handler() == true) {
				break;
			}
			Send(false);
			if (Receive() == true) {
				break;
			}
			Title_Screen_Restore();
		}

		OwnerDraw::End_Dialog(_Dialog);
		if (Changed == true) {
			Session.Write_MultiPlayer_Settings();
		}

		if (RC == 1) {
			started = true;
		} else if (RC == IDCANCEL) {
			started = false;
			SignOff();
		}
	}

	DebugString("ModemGuest.Dialog(exit %s)\n", started == true ? "true" : "false");
	return(started);
}

// FUNCTION: GAMEMD 0x005B4B10
BOOL CALLBACK Modem_Guest_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);

	if (rc == 0) {
		ModemGuest * _this = (ModemGuest *)GetWindowLong(window, DWL_USER);

		switch (message) {
			case WM_COMMAND: {
				switch (LOWORD(wparam)) {
					case IDC_MODEM_YOURSIDE:
						if (HIWORD(wparam) == CBN_SELCHANGE) {
							_this->SetHouse();
						}
						break;

					case IDC_NAME:
						if (HIWORD(wparam) == EN_MAXTEXT || HIWORD(wparam) == EN_CHANGE) {
							_this->SetName(HIWORD(wparam) == EN_CHANGE);
						}
						break;

					case IDC_INPUT:
						if (HIWORD(wparam) == EN_MAXTEXT) {
							_this->SendCurrentMessage();
						}
						break;

					case IDC_MODEM_YOURCOLOR:
						if (HIWORD(wparam) == CBN_SELCHANGE) {
							_this->SetColor();
						}
						break;

					case IDOK:
						if (HIWORD(wparam) == BN_CLICKED) {
							_this->AcceptOptions();
						}
						break;

					case IDCANCEL:
						if (HIWORD(wparam) == BN_CLICKED) {
							_this->ReadDialog();
							_this->RC = IDCANCEL;
						}
						break;
				}
			}
			break;

			case WM_DESTROY:
				if (MultiplayerMapPreview != NULL) {
					delete MultiplayerMapPreview;
					MultiplayerMapPreview = NULL;
				}
				break;

			case WM_PAINT:
				if (MultiplayerMapPreview != NULL) {
					MultiplayerMapPreview->Blit_Preview(window);
				}
				ValidateRect(window, NULL);
				break;
		}
		rc = 0;
	}

	return(rc);
}

extern char ModemRXString[];
void __cdecl DebugString(char const *format, ...);

// FUNCTION: GAMEMD 0x005B4EE0
void ModemGuest::InitDialog(void)
{
	wchar_t text[1024];
	DebugString("ModemGuest.InitDialog(enter)\n");
	HWND control = GetDlgItem(_Dialog, IDC_DROPSHIP_OK);
	if (control) {
		Edit_LimitText(control, MPLAYER_NAME_MAX-1);
		SendMessage(control, OD_SETTEXTW, 0, (LPARAM)Narrow_To_Wide(Session.Handle));
	}
	DebugString("Name: %ls\n", Session.Handle);
	control = GetDlgItem(_Dialog, IDC_MODEM_YOURCOLOR);
	if (control) {
		ComboBox_ResetContent(control);
		OwnerDraw::Append_Wide_Combo_Item(control, StringTable::LoadString("TXT_GOLD", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x118));
		OwnerDraw::Append_Wide_Combo_Item(control, StringTable::LoadString("TXT_RED", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x119));
		OwnerDraw::Append_Wide_Combo_Item(control, StringTable::LoadString("TXT_BLUE", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x11A));
		OwnerDraw::Append_Wide_Combo_Item(control, StringTable::LoadString("TXT_GREEN", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x11B));
		OwnerDraw::Append_Wide_Combo_Item(control, StringTable::LoadString("TXT_ORANGE", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x11C));
		OwnerDraw::Append_Wide_Combo_Item(control, StringTable::LoadString("TXT_SKY_BLUE", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x11D));
		OwnerDraw::Append_Wide_Combo_Item(control, StringTable::LoadString("TXT_PURPLE", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x11E));
		OwnerDraw::Append_Wide_Combo_Item(control, StringTable::LoadString("TXT_PINK", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x11F));
		for (int index = 0; index < MAX_PLAYERS; index++) {
			SendMessage(control, OD_SETCOLOR, index, PlayerColorTable[index]);
		}
		Session.PrefColor = Session.Color;
		ComboBox_SetCurSel(control, Session.PrefColor);
	}
	DebugString("Color: %d\n", Session.PrefColor);
	control = GetDlgItem(_Dialog, IDC_MODEM_YOURSIDE);
	if (control) {
		ComboBox_ResetContent(control);
		for (int house = 0; house < HouseTypes.Count(); house++) {
			if (HouseTypes[house]->IsMultiplay) {
				LPARAM name = (LPARAM)HouseTypes[house]->UIName;
				int row = SendMessage(control, OD_COMBOADDSTRINGW, 0, name);
				ComboBox_SetItemData(control, row, house);
			}
		}
		int row = ComboBox_Find_Item_Data(control, -1, Session.House);
		ComboBox_SetCurSel(control, row);
	}
	control = GetDlgItem(_Dialog, IDC_MODEM_UNITCOUNT);
	if (control) {
		Slider_SetRange(control, Rule->MinUnitCount, Rule->MaxUnitCount);
		Slider_SetPos(control, Session.Options.UnitCount);
	}
	DebugString("UnitCount: %d\n", Session.Options.UnitCount);
	control = GetDlgItem(_Dialog, IDC_TECHLEVEL);
	if (control) {
		Slider_SetRange(control, 1, MPLAYER_BUILD_LEVEL_MAX);
		Slider_SetPos(control, BuildLevel);
	}
	DebugString("TechLevel: %d\n", BuildLevel);
	control = GetDlgItem(_Dialog, IDC_CREDITS);
	if (control) {
		Slider_SetRange(control, Rule->MinMoney, Rule->MPMaxMoney);
		Slider_SetPos(control, Session.Options.Credits);
	}
	DebugString("Credits: %d\n", Session.Options.Credits);
	control = GetDlgItem(_Dialog, IDC_AIPLAYERS);
	if (control) {
		Slider_SetRange(control, 0, 6);
		Slider_SetPos(control, Session.Options.AIPlayers);
	}
	DebugString("AIPlayers: %d\n", Session.Options.AIPlayers);
	control = GetDlgItem(_Dialog, IDC_GAME_SPEED_SLIDER);
	if (control) {
		Slider_SetRange(control, 0, 6);
		Slider_SetPos(control, 6 - Session.Options.GameSpeed);
	}
	DebugString("Game Speed: %d\n", Session.Options.GameSpeed);
	control = GetDlgItem(_Dialog, IDC_AILEVEL_SLIDER);
	if (control) {
		Slider_SetRange(control, 0, 2);
		Slider_SetPos(control, Session.Options.AIDifficulty);
	}
	DebugString("AIDifficulty: %d\n", Session.Options.AIDifficulty);
	control = GetDlgItem(_Dialog, IDC_MODEM_REDEPLOY_MCV);
	if (control) {
		Button_SetCheck(control, Session.Options.MCVRedeploy == true);
	}
	DebugString("MCVRedeploy: %s\n", Session.Options.MCVRedeploy == true ? "ON" : "OFF");
	control = GetDlgItem(_Dialog, IDC_MODEM_BASES);
	if (control) {
		Button_SetCheck(control, Session.Options.Bases == true);
	}
	DebugString("Bases: %s\n", Session.Options.Bases == true ? "ON" : "OFF");
	control = GetDlgItem(_Dialog, IDC_SHORT_GAME);
	if (control) {
		Button_SetCheck(control, Session.Options.ShortGame == true);
	}
	DebugString("Short Game: %s\n", Session.Options.ShortGame == true ? "ON" : "OFF");
	control = GetDlgItem(_Dialog, IDC_SUPER_WEAPONS);
	if (control) {
		Button_SetCheck(control, Session.Options.SWAllowed == true);
	}
	DebugString("SuperWeapons: %s\n", Session.Options.SWAllowed == true ? "ON" : "OFF");
	control = GetDlgItem(_Dialog, IDC_BUILD_OFF_ALLY);
	if (control) {
		Button_SetCheck(control, Session.Options.BuildOffAlly == true);
	}
	DebugString("BuildOffAlly: %s\n", Session.Options.BuildOffAlly == true ? "ON" : "OFF");
	control = GetDlgItem(_Dialog, IDC_MULTI_ENGINEER);
	if (control) {
		Button_SetCheck(control, Session.Options.CrapEngineers == true);
	}
	DebugString("Crap Engineers: %s\n", Session.Options.CrapEngineers == true ? "ON" : "OFF");
	control = GetDlgItem(_Dialog, IDC_GOODIES);
	if (control) {
		Button_SetCheck(control, Session.Options.Goodies == true);
	}
	DebugString("Crates: %s\n", Session.Options.Goodies == true ? "ON" : "OFF");
	control = GetDlgItem(_Dialog, IDC_MODEM_FOG);
	if (control) {
		Button_SetCheck(control, Session.Options.FogOfWar == true);
	}
	DebugString("FogOfWar: %s\n", Session.Options.FogOfWar == true ? "ON" : "OFF");
	control = GetDlgItem(_Dialog, IDC_BRIDGE_DESTROY);
	if (control) {
		Button_SetCheck(control, Session.Options.BridgeDestruction == true);
	}
	DebugString("BridgeDestroy: %s\n", Session.Options.BridgeDestruction == true ? "ON" : "OFF");
	control = GetDlgItem(_Dialog, IDC_HARVTRUCE);
	if (control) {
		Button_SetCheck(control, Session.Options.HarvTruce == true);
	}
	DebugString("Harvester Truce: %s\n", Session.Options.HarvTruce == true ? "ON" : "OFF");
	VerNum.Init_Clipping();
	if (MultiplayerMapPreview) {
		delete MultiplayerMapPreview;
		MultiplayerMapPreview = NULL;
	}
	if (strlen(ModemRXString) > 78) {
		ModemRXString[79] = 0;
	}
	if (strlen(ModemRXString)) {
		Char_To_Wide(text, ModemRXString, -1);
		DrawMessage(text, -1, L"");
	}
	ModemRXString[0] = 0;
	NullModem.Reset_Response_Time(true);
	Session.NetOpen = 1;
	Clear_Vector(&Session.Players);
	Session.Options.ScenarioDescription[0] = 0;
	DebugString("ModemGuest.InitDialog(exit)\n");
}

// FUNCTION: GAMEMD 0x005B56F0
void ModemGuest::ReadDialog(void)
{
	DebugString("ModemGuest.ReadDialog(enter)\n");

	wchar_t name[MPLAYER_NAME_MAX];
	HWND handle = GetDlgItem(_Dialog, IDC_NAME);
	if (handle) {
		SendMessage(handle, OD_GETTEXTW, ARRAY_SIZE(name), (LPARAM)name);
		::WideToCharString(Session.Handle, name, -1);
	}
	DebugString("Name: %s\n", Session.Handle);

	handle = GetDlgItem(_Dialog, IDC_MODEM_YOURCOLOR);
	if (handle) {
		Session.PrefColor = ComboBox_GetCurSel(handle);
	}
	DebugString("Color: %d\n", Session.PrefColor);

	handle = GetDlgItem(_Dialog, IDC_MODEM_YOURSIDE);
	if (handle) {
		int row = ComboBox_GetCurSel(handle);
		Session.House = ComboBox_GetItemData(handle, row);
	}

	DebugString("ModemGuest.ReadDialog(exit)\n");
}

// FUNCTION: GAMEMD 0x005B57D0
void ModemGuest::SendCurrentMessage(void)
{
	wchar_t buf[256];

	HWND handle = GetDlgItem(_Dialog, IDC_INPUT);
	if (handle) {
		SendMessage(handle, OD_GETTEXTW, ARRAY_SIZE(buf), (LPARAM)buf);
		SendMessage(handle, OD_SETTEXTW, 0, (LPARAM)L"");
		if (wcslen(buf) && buf[0] != '\r') {
			wcstrim(buf);
			SendAMessage(buf);
		}
	}
}

// FUNCTION: GAMEMD 0x005B5960
void ModemGuest::SetHouse(void)
{
	HWND handle = GetDlgItem(_Dialog, IDC_MODEM_YOURSIDE);
	if (handle) {
		int i = ComboBox_GetCurSel(handle);
		if (i != CB_ERR) {
			Session.House = ComboBox_GetItemData(handle,i);
			Transmit = true;
			Changed = true;
		}
	}
}

// FUNCTION: GAMEMD 0x005B59B0
void ModemGuest::SetColor(void)
{
	HWND handle = GetDlgItem(_Dialog, IDC_MODEM_YOURCOLOR);
	if (handle) {
		int color = ComboBox_GetCurSel(handle);
		if (color != CB_ERR) {
			if (color == TheirColor) {
				color = TheirColor + 1;
				if (color > MAX_PLAYERS - 1) {
					color = 0;
				}
				ComboBox_SetCurSel(handle, color);
			}
			Session.PrefColor = color;
			Transmit = true;
			Changed = true;
			SendMessage(handle, OD_SETCOLOR, 0, (color >= 0 && color < MAX_PLAYERS ? PlayerColorTable[color] : ColorMe));
		}
	}
}

// FUNCTION: GAMEMD 0x005B5A50
void ModemGuest::SetName(bool update)
{
	wchar_t namebuf[MPLAYER_NAME_MAX + 1];
	HWND handle = GetDlgItem(_Dialog, IDC_NAME);
	if (handle) {
		SendMessage(handle, OD_GETTEXTW, ARRAY_SIZE(namebuf), (LPARAM)namebuf);
		wcstrim(namebuf);
		if (!update) {
			SendMessage(handle, OD_SETTEXTW, 0, (LPARAM)namebuf);
		}
		::WideToCharString(Session.Handle, namebuf, -1);
		Transmit = true;
		Changed = true;
	}
}

// FUNCTION: GAMEMD 0x005B5AD0
void ModemGuest::SetOther(const wchar_t * name, int color, int house)
{
	wchar_t buf[80];

	wcscpy(TheirName, name);
	TheirColor = color;

	HWND handle = GetDlgItem(_Dialog, IDC_MODEM_YOURCOLOR);
	if (handle) {
		int i = ComboBox_GetCurSel(handle);
		if (i != CB_ERR) {
			if (i == TheirColor) {
				SetColor();
			}
		}
	}

	TheirHouse = house;

	handle = GetDlgItem(_Dialog, IDC_MODEM_OPPONENT);
	if (handle) {
		swprintf(buf, L"%s [%s]", name, HouseTypes[house]->UIName);
		SendMessage(handle, OD_SETTEXTW, 0, (LPARAM)buf);
		SendMessage(handle, OD_SETCOLOR, 0, (color >= 0 && color < MAX_PLAYERS ? PlayerColorTable[color] : ColorMe));
	}
}

// FUNCTION: GAMEMD 0x005B5BC0
void ModemGuest::SetSettings(void)
{
	DebugString("Settings change\n");

	HWND handle = GetDlgItem(_Dialog, IDC_MODEM_UNITCOUNT);
	if (handle) {
		Slider_SetPos(handle, Session.Options.UnitCount);
	}

	handle = GetDlgItem(_Dialog, IDC_TECHLEVEL);
	if (handle) {
		Slider_SetPos(handle, BuildLevel);
	}

	handle = GetDlgItem(_Dialog, IDC_CREDITS);
	if (handle) {
		Slider_SetPos(handle, Session.Options.Credits);
	}

	handle = GetDlgItem(_Dialog, IDC_AIPLAYERS);
	if (handle) {
		Slider_SetPos(handle, Session.Options.AIPlayers);
	}

	handle = GetDlgItem(_Dialog, IDC_GAME_SPEED_SLIDER);
	if (handle) {
		Slider_SetPos(handle, (6 - Session.Options.GameSpeed));
	}

	handle = GetDlgItem(_Dialog, IDC_AILEVEL_SLIDER);
	if (handle) {
		Slider_SetPos(handle, Session.Options.AIDifficulty);
	}

	handle = GetDlgItem(_Dialog, IDC_MODEM_REDEPLOY_MCV);
	if (handle) {
		Button_SetCheck(handle, Session.Options.MCVRedeploy == true);
	}

	handle = GetDlgItem(_Dialog, IDC_MODEM_BASES);
	if (handle) {
		Button_SetCheck(handle, Session.Options.Bases == true);
	}

	handle = GetDlgItem(_Dialog, IDC_MULTI_ENGINEER);
	if (handle) {
		Button_SetCheck(handle, Session.Options.CrapEngineers == true);
	}

	handle = GetDlgItem(_Dialog, IDC_SHORT_GAME);
	if (handle) {
		Button_SetCheck(handle, Session.Options.ShortGame == true);
	}

	handle = GetDlgItem(_Dialog, IDC_SUPER_WEAPONS);
	if (handle) {
		Button_SetCheck(handle, Session.Options.SWAllowed == true);
	}

	handle = GetDlgItem(_Dialog, IDC_BUILD_OFF_ALLY);
	if (handle) {
		Button_SetCheck(handle, Session.Options.BuildOffAlly == true);
	}

	handle = GetDlgItem(_Dialog, IDC_GOODIES);
	if (handle) {
		Button_SetCheck(handle, Session.Options.Goodies == true);
	}

	handle = GetDlgItem(_Dialog, IDC_MODEM_FOG);
	if (handle) {
		Button_SetCheck(handle, Session.Options.FogOfWar == true);
	}

	handle = GetDlgItem(_Dialog, IDC_BRIDGE_DESTROY);
	if (handle) {
		Button_SetCheck(handle, Session.Options.BridgeDestruction == true);
	}

	handle = GetDlgItem(_Dialog, IDC_HARVTRUCE);
	if (handle) {
		Button_SetCheck(handle, Session.Options.HarvTruce == true);
	}

	handle = GetDlgItem(_Dialog, IDC_SCENARIONAME);
	if (handle) {
		SendMessage(handle, OD_SETTEXTW, 0, (LPARAM)Session.Options.ScenarioDescription);
	}

	if (MultiplayerMapPreview == NULL || MultiplayerMapPreview->Get_Preview_Surface() == NULL) {
		Update_Network_Dialog_Preview(_Dialog);
	}

	handle = GetDlgItem(_Dialog, IDOK);
	if (handle) {
		Button_Enable(handle, TRUE);
	}

	VocClass::PlayGlobal(Rule->OptionsChanged, 1.0f, AUDIO_PAN_CENTER);
}

// FUNCTION: GAMEMD 0x005B5E90
void ModemGuest::AcceptOptions(void)
{
	HWND handle = GetDlgItem(_Dialog, IDOK);
	if (handle) {
		Button_Enable(handle, FALSE);
	}

	SerialPacketType packet;
	memset((void *)&packet, 0, sizeof(packet));
	packet.Command = SERIAL_ACCEPT_OPTIONS;
	NullModem.Send_Message(&packet, sizeof(packet), 1);
}

// FUNCTION: GAMEMD 0x005B5EF0
void ModemGuest::Send(bool force)
{
	NullModem.Service();

	if ((Transmit == 1 && (TickCount - TransmitTime) > PACKET_RETRANS_TIME) || force == true) {
		SendGameOptions();
		TransmitTime = TickCount;
		Transmit = false;
	}

	if ((TickCount - TimingTime) > PACKET_TIMING_TIMEOUT) {
		SerialPacketType packet;
		memset(&packet, 0, sizeof(packet));
		packet.Command = SERIAL_TIMING;
		packet.ScenarioInfo.ResponseTime = NullModem.Response_Time();
		packet.ID = Session.ModemType;

		NullModem.Send_Message(&packet, sizeof(packet), 0);
		TimingTime = TickCount;
	}
}

// FUNCTION: GAMEMD 0x005B6020
bool ModemGuest::Receive(void)
{
	SerialPacketType receivepacket;
	SerialPacketType sendpacket;
	unsigned int version;
	unsigned int starttime;
	int packetlen;
	wchar_t * name;

	NullModem.Service();
	if (NullModem.Get_Message(&receivepacket, &packetlen) > 0) {

		LastMsgTime = TickCount;
		MsgTimeout = 20 * TIMER_SECOND;

		if (receivepacket.Command >= SERIAL_CONNECT &&
			receivepacket.Command < SERIAL_LAST_COMMAND &&
			receivepacket.Command != SERIAL_MESSAGE &&
			receivepacket.ID == Session.ModemType) {

			DebugString("Received own packet back\n");

			WWMessageBox().Process(StringTable::LoadString("TXT_SYSTEM_NOT_RESPONDING", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x499), StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x499), NULL, NULL);

			return(true);
		}

		switch (receivepacket.Command) {
			case (SERIAL_SIGN_OFF):
				DebugString("Received SignOff\n");
				starttime = TickCount;
				while (TickCount - starttime < TIMER_SECOND) {
					Call_Back();
					NullModem.Service();
				}

				WWMessageBox().Process(StringTable::LoadString("TXT_USER_SIGNED_OFF", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x4a9), StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x4a9), NULL, NULL);

				LastMsgTime = TickCount;

				Shutdown_Modem();
				return(true);

			case (SERIAL_GAME_OPTIONS):
				DebugString("Received game options\n");

				version = VerNum.Clip_Version(receivepacket.ScenarioInfo.MinVersion,
					receivepacket.ScenarioInfo.MaxVersion);
				if (version == 0) {
					WWMessageBox().Process(StringTable::LoadString("TXT_DESTGAME_OUTDATED", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x4b9), StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x4b9), NULL, NULL);

					LastMsgTime = TickCount;

					return(true);
				} else if (version == 0xffffffff) {
					WWMessageBox().Process(StringTable::LoadString("TXT_YOURGAME_OUTDATED", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x4bf), StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x4bf), NULL, NULL);

					LastMsgTime = TickCount;

					return(true);
				} else {

					bool ok = true;

					if (receivepacket.ScenarioInfo.CheatCheck != CheatCheck) {
						ok = false;
					}
					if (receivepacket.ScenarioInfo.AICheatCheck != AICheatCheck) {
						ok = false;
					}
					if (receivepacket.ScenarioInfo.ArtCheatCheck != ArtCheatCheck) {
						ok = false;
					}

					if (!ok) {

						WWMessageBox().Process(StringTable::LoadString("TXT_MISMATCH", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x4ee), StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x4ee), NULL, NULL);

						LastMsgTime = TickCount;

						return(true);
					}

					Session.CommProtocol = VerNum.Version_Protocol(version);

					name = Narrow_To_Wide(receivepacket.Name);
					SetOther(name, receivepacket.ScenarioInfo.Color, receivepacket.ScenarioInfo.House);
					if (SetGameOptions(&receivepacket) == true) {
						SetSettings();
					}
				}
				break;

			case (SERIAL_LOADGAME):
			case (SERIAL_GO):
				DebugString("Received go\n");

				if (Find_Local_Scenario(Session.ScenarioFileName,
										Session.ScenarioFileLength,
										Session.ScenarioDigest,
										Session.ScenarioIsOfficial,
										true) == true) {

					memset((void *)&sendpacket, 0, sizeof(sendpacket));
					sendpacket.Command = SERIAL_READY_TO_GO;
					NullModem.Send_Message(&sendpacket, sizeof(sendpacket), 1);
				} else {
					if (Session.ScenarioIsOfficial && stricmp(Session.ScenarioFileName, RANDOM_MAP_FILE_NAME) != 0) {
						memset((void *)&sendpacket, 0, sizeof(sendpacket));
						sendpacket.Command = SERIAL_NO_SCENARIO;
						NullModem.Send_Message(&sendpacket, sizeof(sendpacket), 1);
						Call_Back();
						NullModem.Service();
						WWMessageBox().Process(StringTable::LoadString("TXT_UNABLE_PLAY_WAAUGH", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x51c), StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x51c), NULL, NULL);
						LastMsgTime = TickCount;
						return(true);
					} else {
						if (!Get_File_From_Host(Session.ScenarioFileName, GAME_MODEM, false)) {
							return(true);
						} else {
							LastMsgTime = TickCount;
						}
					}
				}

				strcpy(Scen->ScenarioName, Session.ScenarioFileName);

				Session.FrameSendRate = 5;
				Session.LatencyFudge = 0;
				Session.PrecalcMaxAhead = 0;
				Session.PrecalcDesiredFrameRate = 0;

				if (Session.CommProtocol == COMM_PROTOCOL_MULTI_E_COMP) {
					Session.MaxAhead = MAX(((receivepacket.ScenarioInfo.ResponseTime / 8 + 4) / 5) * 5, 10);
				} else {
					Session.MaxAhead = receivepacket.ScenarioInfo.ResponseTime / 8;
					Session.MaxAhead = MAX((int)(Session.MaxAhead), MODEM_MIN_MAX_AHEAD);
				}

				if (StartGame(receivepacket.Command == SERIAL_LOADGAME) == true) {
					RC = IDOK;
				} else {
					RC = IDCANCEL;
				}
				break;

			case (SERIAL_MESSAGE):
				DebugString("Received serial message\n");
				name = Narrow_To_Wide(receivepacket.Name);
				DrawMessage(name, receivepacket.ID, receivepacket.Message.Message);
				VocClass::PlayGlobal(Rule->IncomingMessage, 1.0f, AUDIO_PAN_CENTER);
				break;

			case (SERIAL_TIMING):
				DebugString("Received timing packet\n");
				break;

			case (SERIAL_SCORE_SCREEN):
				DebugString("Received score screen packet\n");
				Transmit = true;
				TransmitTime = TickCount;
				break;

			case SERIAL_PREVIEW_MODE:
				DebugString("Received SERIAL_PREVIEW_MODE packet\n");
				ReceivePreview();
				LastMsgTime = TickCount;
				break;

			default:
				DebugString("Received packet\n");
				break;
		}
	}

	unsigned int time = TickCount - LastMsgTime;
	if (time > MsgTimeout) {
		DebugString("Timeout! %d ticks since last incoming message\n", time);

		WWMessageBox().Process(StringTable::LoadString("TXT_SYSTEM_NOT_RESPONDING", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x56f), StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x56f), NULL, NULL);

		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005B67F0
bool ModemGuest::SetGameOptions(SerialPacketType * packet)
{
	if (Session.Options.Bases == (bool)packet->ScenarioInfo.IsBases &&
		Session.Options.MCVRedeploy == (bool)packet->ScenarioInfo.IsMCVRedeploy &&
		Session.Options.HarvTruce == (bool)packet->ScenarioInfo.IsHarvTruce &&
		Session.Options.BridgeDestruction == (bool)packet->ScenarioInfo.IsBridgeDestruction &&
		Session.Options.Goodies == (bool)packet->ScenarioInfo.IsGoodies &&
		Session.Options.FogOfWar == (bool)packet->ScenarioInfo.IsFogOfWar &&
		Session.Options.AIPlayers == packet->ScenarioInfo.AIPlayers &&
		Session.Options.AIDifficulty == packet->ScenarioInfo.AIDifficulty &&
		BuildLevel == packet->ScenarioInfo.BuildLevel &&
		Session.Options.Credits == (int)packet->ScenarioInfo.Credits &&
		Session.Options.UnitCount == packet->ScenarioInfo.UnitCount &&
		Seed == packet->ScenarioInfo.Seed &&
		Special == packet->ScenarioInfo.Special &&
		Session.Options.GameSpeed == packet->ScenarioInfo.GameSpeed &&
		Session.Options.ShortGame == (bool)packet->ScenarioInfo.IsShortGame &&
		Session.Options.SWAllowed == (bool)packet->ScenarioInfo.IsSWAllowed &&
		Session.Options.BuildOffAlly == (bool)packet->ScenarioInfo.IsBuildOffAlly &&
		Session.Options.CrapEngineers == (bool)packet->ScenarioInfo.IsCrapEngineers &&
		stricmp(Session.ScenarioFileName, packet->ScenarioInfo.ShortFileName) == 0 &&
		strcmp(Session.ScenarioDigest, (char const *)packet->ScenarioInfo.FileDigest) == 0 &&
		Session.ScenarioFileLength == packet->ScenarioInfo.FileLength) {

		return(false);
	}

	DebugString("Decoding game options\n");

	Session.Options.Bases = packet->ScenarioInfo.IsBases;
	Session.Options.MCVRedeploy = packet->ScenarioInfo.IsMCVRedeploy;
	Session.Options.BridgeDestruction = packet->ScenarioInfo.IsBridgeDestruction;
	Special.IsDestroyBridges = packet->ScenarioInfo.IsBridgeDestruction;
	Session.Options.Goodies = packet->ScenarioInfo.IsGoodies;
	Session.Options.FogOfWar = packet->ScenarioInfo.IsFogOfWar;
	Session.Options.HarvTruce = packet->ScenarioInfo.IsHarvTruce;
	Session.Options.AIPlayers = packet->ScenarioInfo.AIPlayers;
	Session.Options.AIDifficulty = (DiffType)packet->ScenarioInfo.AIDifficulty;
	BuildLevel = packet->ScenarioInfo.BuildLevel;
	Session.Options.Credits = packet->ScenarioInfo.Credits;
	Session.Options.UnitCount = packet->ScenarioInfo.UnitCount;
	Seed = packet->ScenarioInfo.Seed;
	Special = packet->ScenarioInfo.Special;
	Options.GameSpeed = Session.Options.GameSpeed = packet->ScenarioInfo.GameSpeed;
	Session.Options.ShortGame = packet->ScenarioInfo.IsShortGame;
	Session.Options.SWAllowed = packet->ScenarioInfo.IsSWAllowed;
	Session.Options.BuildOffAlly = packet->ScenarioInfo.IsBuildOffAlly;
	Session.Options.CrapEngineers = packet->ScenarioInfo.IsCrapEngineers;
	Special.IsTGrowth = true;
	Special.IsTSpread = true;
	Scen->Special.IsAllianceFixed = false;
	Session.Options.AlliesAllowed = true;
	Special.Apply_To_Game();

	if (stricmp(Session.ScenarioFileName, packet->ScenarioInfo.ShortFileName) != 0 ||
		stricmp(Session.ScenarioDigest, (char const *)(packet->ScenarioInfo.FileDigest)) != 0 ||
		Session.ScenarioIsOfficial != (bool)packet->ScenarioInfo.OfficialScenario ||
		Session.ScenarioFileLength != packet->ScenarioInfo.FileLength ||
		Session.Options.ScenarioDescription[0] == '\0') {

		DebugString("Scenario has changed\n");

		strcpy(Session.ScenarioFileName, packet->ScenarioInfo.ShortFileName);
		strcpy(Session.ScenarioDigest, (char const *)packet->ScenarioInfo.FileDigest);
		Session.ScenarioIsOfficial = packet->ScenarioInfo.OfficialScenario;
		Session.ScenarioFileLength = packet->ScenarioInfo.FileLength;

		bool found = false;
		if (strcmp(Session.ScenarioFileName, RANDOM_MAP_FILE_NAME) != 0 || !Session.ScenarioIsOfficial) {
			for (int i = 0; i < Session.Scenarios.Count(); i++) {
				MultiMission * mm = Session.Scenarios[i];
				if (stricmp(Session.ScenarioFileName, mm->Get_Filename()) == 0) {
					wcscpy(Session.Options.ScenarioDescription, mm->Description());
					found = true;
					break;
				}
			}
		}

		if (!found) {
			wcscpy(Session.Options.ScenarioDescription, packet->ScenarioInfo.Scenario);
		}

		if (MultiplayerMapPreview != NULL) {
			delete MultiplayerMapPreview;
			MultiplayerMapPreview = NULL;
		}
	}

	return(true);
}

// FUNCTION: GAMEMD 0x005B6CD0
void ModemGuest::SendGameOptions(void)
{
	SerialPacketType packet;
	memset(&packet, 0, sizeof(SerialPacketType));
	packet.Command = SERIAL_GAME_OPTIONS;
	packet.ScenarioInfo.CheatCheck = CheatCheck;
	packet.ScenarioInfo.ArtCheatCheck = ArtCheatCheck;
	packet.ScenarioInfo.AICheatCheck = AICheatCheck;
	packet.ScenarioInfo.BuildNumber = Channel_Version();
	packet.ScenarioInfo.MinVersion = VerNum.Min_Version();
	packet.ScenarioInfo.MaxVersion = VerNum.Max_Version();
	packet.ID = Session.ModemType;
	strcpy(packet.Name, Session.Handle);
	packet.ScenarioInfo.House = (HousesType)Session.House;
	packet.ScenarioInfo.Color = Session.PrefColor;

	NullModem.Send_Message(&packet, sizeof(packet), 1);
}

// FUNCTION: GAMEMD 0x005B6DA0
void ModemGuest::SendAMessage(const wchar_t * message)
{
	if (message != NULL) {
		SerialPacketType packet;
		memset(&packet, 0, sizeof(packet));
		packet.Command = SERIAL_MESSAGE;
		strcpy(packet.Name, Session.Handle);
		packet.ID = Session.PrefColor;
		wcscpy(packet.Message.Message, message);

		NullModem.Send_Message(&packet, sizeof(packet), 1);
		NullModem.Service();

		wchar_t * name = Narrow_To_Wide(Session.Handle);
		DrawMessage(name, Session.PrefColor, message);
	}
}

// FUNCTION: GAMEMD 0x005B6EB0
void ModemGuest::DrawMessage(const wchar_t * name, int color, const wchar_t * message)
{
	wchar_t buf[256];

	if (message != NULL) {
		HWND handle = GetDlgItem(_Dialog, IDC_PMESSAGES);
		if (handle) {
			COLORREF c = (color >= 0 && color < MAX_PLAYERS ? PlayerColorTable[color] : ColorMe);
			swprintf(buf, L"[%s] %s", name, message);
			_DrawMessage(c, buf, handle);
		}
	}
}

// FUNCTION: GAMEMD 0x005B6F30
void ModemGuest::SignOff(void)
{
	unsigned int starttime;
	int packetlen;
	SerialPacketType sendpacket;
	SerialPacketType receivepacket;

	memset(&sendpacket, 0, sizeof(SerialPacketType));
	sendpacket.Command = SERIAL_SIGN_OFF;
	sendpacket.ScenarioInfo.Color = Session.PrefColor;
	sendpacket.ID = Session.ModemType;
	NullModem.Send_Message(&sendpacket, sizeof(sendpacket), 1);

	HWND dialog = OwnerDraw::Custom_Message_Box(StringTable::LoadString("TXT_SIGNING_OFF", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x693), NULL, NULL);

	if (dialog) {
		OwnerDraw::Display_Dialog(dialog);
	}

	starttime = TickCount;
	while (NullModem.Num_Send() && ((TickCount - starttime) < SIGNOFF_PACKET_CANCEL_TIMEOUT)) {
		if (NullModem.Get_Message(&receivepacket, &packetlen) > 0) {
			if (receivepacket.Command == SERIAL_SIGN_OFF && receivepacket.ID == Session.ModemType) {
				break;
			}
		}

		Call_Back();
		Windows_Message_Handler();
		NullModem.Service();
	}
	Shutdown_Modem();
	if (dialog) {
		OwnerDraw::End_Dialog(dialog);
	}
}

// FUNCTION: GAMEMD 0x005B7090
bool ModemGuest::StartGame(bool load_game)
{
	unsigned int starttime;
	NodeNameType * who;

	if (load_game == true) {
		return(false);
	}

	ReadDialog();

	Session.NumPlayers = 0;

	who = new NodeNameType;
	if (who != NULL) {
		Char_To_Wide(who->Name, Session.Handle, -1);
		who->Player.House = Session.House;
		who->Player.Color = Session.PrefColor;
		who->Player.ProcessTime = -1;
		Session.Players.Add(who);
		Session.NumPlayers++;
	}

	who = new NodeNameType;
	if (who != NULL) {
		wcscpy(who->Name, TheirName);
		who->Player.House = TheirHouse;
		who->Player.Color = TheirColor;
		who->Player.ProcessTime = -1;
		Session.Players.Add(who);
		Session.NumPlayers++;
	}

	if (Session.NumPlayers != 2) {
		return(false);
	}

	HWND msgbox = OwnerDraw::Custom_Message_Box(StringTable::LoadString("TXT_SENDING_GO_ACK", NULL, "D:\\ra2mdpost\\ModemGst.cpp", 0x6f3));
	if (msgbox) {
		OwnerDraw::Display_Dialog(msgbox);
	}
	starttime = TickCount;
	while ((NullModem.Num_Send() && ((TickCount - starttime) < PACKET_SENDING_TIMEOUT)) || ((TickCount - starttime) < TIMER_SECOND)) {
		Call_Back();
		Windows_Message_Handler();
		NullModem.Service();
	}
	if (msgbox) {
		OwnerDraw::End_Dialog(msgbox);
	}

	NullModem.Init_Send_Queue();

	Session.NetOpen = false;
	Scen->Scenario = Session.Options.ScenarioIndex;
	Session.NumPlayers = Session.Players.Count();
	Frame = 0;
	Session.CommProtocol = COMM_PROTOCOL_MULTI_E_COMP;
	Special.IsHarvesterImmune = Session.Options.HarvTruce;
	Special.IsDestroyBridges = Session.Options.BridgeDestruction;
	Special.IsTGrowth = true;
	Special.IsTSpread = true;
	Special.Apply_To_Game();
	return(true);
}

bool __fastcall Get_File_From_Host(char * name, int type, bool show_progress);

// FUNCTION: GAMEMD 0x005B7360
void ModemGuest::ReceivePreview(void)
{
	CDTimerClass<SystemTimerClass> response_timer;

	DebugString("Starting map preview download\n");

	SerialPacketType packet;
	memset(&packet, 0, sizeof(packet));
	packet.Command = SERIAL_PREVIEW_ACK;

	DebugString("Sending preview mode ack\n");
	NullModem.Send_Message(&packet, sizeof(packet), 1);
	response_timer = 10 * TIMER_SECOND;
	while (NullModem.Num_Send() > 0 && response_timer) {
		Call_Back();
	}
	DebugString("Preview mode ack sent\n");

	DebugString("Calling Get_File_From_Host to receive the file download\n");
	char preview_name[256];
	bool got_file = Get_File_From_Host(preview_name, GAME_MODEM, false);
	if (!got_file) {
		DebugString("got_file is false. Download failed\n");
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
	InvalidateRect(_Dialog, NULL, FALSE);

	DebugString("Cleaning up the temporary decompression buffers\n");
	delete [] preview;
	delete [] buffer;
}
