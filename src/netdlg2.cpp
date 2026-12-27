// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"

int Channel_Version(void);
#include "netdlg2.h"
#include "_map.h"
#include "_rand.h"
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
#include "ipxmgr.h"
#include "language\language.h"
#include "mapgen.h"
#include "mplayer.h"
#include "msgbox.h"
#include "multiplayer.h"
#include "netdlg.h"
#include "netshare.h"
#include "newmenu.h"
#include "ownrdraw.h"
#include "tiprequest.h"
#include "progress.h"
#include "rules.h"
#include "scenario.h"
#include "sendfile.h"
#include "srfcache.h"
#include "stringtable.h"
#include "stimer.h"
#include "timer.h"
#include "windlg.h"
#include "winstub.h"
#include "wonline.h"
#include "wsproto.h"
#include "wstring.h"
#include "geometry.h"
#include "resources/resource_ids.h"
#include "ra2enums.h"
#include "wolopt.h"
#include "country.hh"
#include "audattr.h"
#include "lobcolor.hh"
#include "mapstate.hh"
#include "modeteam.hh"
#include "slotmode.hh"

// SYNTHETIC: GAMEMD 0x005DACD0 SYMBOL
// _$E2
void Send_Join_Queries(int gamenow, int playernow, int chatnow, int init = 0);

static void Get_Join_Responses(void);

BOOL CALLBACK MPlayer_Guest_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

bool Net2ReadyToGo(int load_game);

int _netresponse = 0;
int CurGame = 0;
JoinStateType JoinState = JOIN_NOTHING;
bool Net2GameStarted = false;
bool JoinAsObserver = false;

int RulesID = 0;
int ArtID = 0;
int AIID = 0;

char * Net2HostPCX = "wolhost.pcx";
char * Net2AcceptPCX = "wolacpt.pcx";
bool Net2IsGameListActive = true;

// SYNTHETIC: GAMEMD 0x005DACF0 SYMBOL
// _$E9
// SYNTHETIC: GAMEMD 0x005DAD20 SYMBOL
// _$E12
// SYNTHETIC: GAMEMD 0x005DAD40 SYMBOL
// _$E15
// SYNTHETIC: GAMEMD 0x005DAD60 SYMBOL
// _$E18
// SYNTHETIC: GAMEMD 0x005DAD80 SYMBOL
// _$E21
// SYNTHETIC: GAMEMD 0x005DADA0 SYMBOL
// _$E24
// SYNTHETIC: GAMEMD 0x005DADC0 SYMBOL
// _$E27
// SYNTHETIC: GAMEMD 0x005DAE00 SYMBOL
// _$E30
// SYNTHETIC: GAMEMD 0x005DAE30 SYMBOL
// _$E33
// SYNTHETIC: GAMEMD 0x005DAE60 SYMBOL
// _$E36
// SYNTHETIC: GAMEMD 0x005DAE90 SYMBOL
// _$E39
// SYNTHETIC: GAMEMD 0x005DAEA0 SYMBOL
// _$E42
// SYNTHETIC: GAMEMD 0x005DAEC0 SYMBOL
// _$E45

void __fastcall Get_Slot_Names(wchar_t * buffer);
void __fastcall _Net2DisplayUsers(bool x);
bool __fastcall Slots_Need_Confirm(HWND dialog, int count, bool allow_ai, bool allow_observers);
void Init_Lobby_Entries(void);
void Fill_Slots(void);

void __fastcall DisplayGameopts(HWND window, int init);

unsigned int __fastcall Compute_Name_CRC_W(wchar_t * name);
bool __fastcall Find_Local_Scenario(char * name, unsigned int length, char * digest, bool official, bool checkcd);
bool __fastcall Get_File_From_Host(char * name, int type, bool show_progress);
void Clear_Starting_Points(void);

int __fastcall Player_Side_Combo_ID(int index);
int __fastcall Player_Color_Combo_ID(int index);
int __fastcall Player_Start_Combo_ID(int index);
int __fastcall Player_Team_Combo_ID(int index);
int __fastcall Slot_Control_Id(int index);
int __fastcall Side_Combo_Data(HWND dialog, int id, int selection);
void __fastcall Fill_Observer_Combo(HWND dialog, int id);
void __fastcall Fill_Side_Combo(HWND dialog, int id);
void __fastcall Fill_Random_Color_Combo(HWND dialog, int id);
void __fastcall Fill_Color_Combo(HWND dialog, int id);
void __fastcall Select_Color_Combo(HWND dialog, int id, int wanted);
void __fastcall Fill_Random_Start_Combo(HWND dialog, int id);
void __fastcall Fill_Observer_Team_Combo(HWND dialog, int id);
void __fastcall Fill_Start_Combo(HWND dialog, int id);
void __fastcall Fill_Team_Combo(HWND dialog, int id);

void __fastcall Enable_Player_Combos(HWND window, bool enable);
wchar_t * __fastcall Narrow_To_Wide(char const * text);
char * __fastcall Wide_To_Narrow(wchar_t const * text);
bool __fastcall Is_Slot_Tag(Wstring const & name);
char SerialNumber[SERIAL_MAX];
extern wchar_t const * OpenText;
extern wchar_t const * ClosedText;
extern wchar_t const * EasyAIText;
extern wchar_t const * MediumAIText;
extern wchar_t const * HardAIText;
extern wchar_t const * WaitingText;
extern wchar_t const * ObserverText;

void Clear_Slot_Lists(void);
void Reset_Slots(void);
void Free_Slot_Nodes(void);

// SYNTHETIC: GAMEMD 0x005DAEE0 SYMBOL
// _$E126
CDTimerClass<SystemTimerClass> JoinTimeout;

// SYNTHETIC: GAMEMD 0x005DAF10 SYMBOL
// _$E124
// FUNCTION: GAMEMD 0x005DAF20
bool Net2Callback(void)
{
	Call_Back();
	Get_Join_Responses();
	return(false);
}

// FUNCTION: GAMEMD 0x005DAF30
void Send_Slot_Names(void)
{
	GlobalPacketType packet;
	memset(&packet, 0, sizeof(GlobalPacketType));
	packet.Command = NET_SLOT_NAMES;
	strcpy(packet.Name, Session.Handle);
	Get_Slot_Names((wchar_t *)packet.Options.Buf);
	int count = Session.Players.Count();
	for (int i = 1; i < count; i++) {
		Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 1, &Session.Players[i]->Address);
		Call_Back();
	}
}


// FUNCTION: GAMEMD 0x005DAFD0
void Net2DisplayUsers(void)
{
	_Net2DisplayUsers(false);
}

void __fastcall Refresh_Slot_Settings(HWND dialog, bool full);
int Net2_g_Col_Name;
int Net2_g_Col_House;
int Net2_g_Col_Accept;
Surface * __fastcall Country_Flag(int index);
bool __fastcall Is_Host_Player(int index);
namespace OwnerDraw { int __fastcall GetDialogID(HWND dialog); }

// FUNCTION: GAMEMD 0x005DAFE0
void __fastcall _Net2DisplayUsers(bool x)
{
	int i;
	HWND win = WS_Top_Window();

	HWND lower = win;
	bool found = false;
	int topid = WS_Top_Window_ID();
	if (topid == IDD_MPLAYER_HOST || topid == IDD_MPLAYER_GUEST) {
		found = true;
	} else {
		lower = WS_Next_Lower_Dialog(lower);
		while (lower) {
			int id = OwnerDraw::GetDialogID(lower);
			if (id == IDD_MPLAYER_HOST || id == IDD_MPLAYER_GUEST) {
				found = true;
				break;
			}
			lower = WS_Next_Lower_Dialog(lower);
		}
	}
	if (found) {
		Refresh_Slot_Settings(lower, x);
		return;
	}

	win = WS_Top_Window();
	HWND userwin = GetDlgItem(win, IDC_USERS);
	if (win == NULL || userwin == NULL) {
		return;
	}

	HWND list = GetDlgItem(win, IDC_USERS);
	OwnerDraw::CellData thecell;
	int topindex = SendDlgItemMessage(win, IDC_USERS, LB_GETTOPINDEX, 0, 0);
	SendDlgItemMessage(win, IDC_USERS, OD_DISABLEPAINT, 0, TRUE);

	Dictionary<WideWstring,bool> lbdict(Wstring_Hash);
	LBSaveSelections(userwin, lbdict);

	SendDlgItemMessage(win, IDC_USERS, LB_RESETCONTENT, 0, 0);

	if (CurGame == 0) {
		SendMessage(list, OD_INSERTSTRINGW, 0, (LPARAM)Narrow_To_Wide(Session.Handle));
		for (i = 1; i < Session.Chat.Count(); i++) {
			SendMessage(list, OD_INSERTSTRINGW, i, (LPARAM)Session.Chat[i]->Name);
		}
	} else {
		for (i = 0; i < Session.Players.Count(); i++) {
			int type = 0;
			if (Is_Host_Player(i)) {
				type = 2;
				Session.Players[i]->Slot.Status = 1;
			} else if (Session.Players[i]->Slot.Status) {
				type = 1;
			}

			wchar_t info[128];
			wchar_t hname[128];
			swprintf(info, L"%s", Session.Players[i]->Name);
			int country = Session.Players[i]->Get_Country();
			Surface * surf = Country_Flag(country);
			switch (country) {
			case COUNTRY_AMERICA:
				swprintf(hname, L"%s", StringTable::LoadString("TXT_GDI", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 398));
				break;
			case COUNTRY_KOREA:
				swprintf(hname, L"%s", StringTable::LoadString("TXT_GDI", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 401));
				break;
			case COUNTRY_FRANCE:
				swprintf(hname, L"%s", StringTable::LoadString("TXT_GDI", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 404));
				break;
			case COUNTRY_GERMANY:
				swprintf(hname, L"%s", StringTable::LoadString("TXT_GDI", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 407));
				break;
			case COUNTRY_BRITAIN:
				swprintf(hname, L"%s", StringTable::LoadString("TXT_GDI", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 410));
				break;
			case COUNTRY_LIBYA:
				swprintf(hname, L"%s", StringTable::LoadString("TXT_NOD", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 413));
				break;
			case COUNTRY_IRAQ:
				swprintf(hname, L"%s", StringTable::LoadString("TXT_NOD", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 416));
				break;
			case COUNTRY_CUBA:
				swprintf(hname, L"%s", StringTable::LoadString("TXT_NOD", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 419));
				break;
			case COUNTRY_RUSSIA:
				swprintf(hname, L"%s", StringTable::LoadString("TXT_NOD", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 422));
				break;
			}

			SendMessage(list, OD_INSERTSTRINGW, -1, (LPARAM)info);

			int color = PlayerColorTable[Session.Players[i]->Player.Color];
			thecell.type = OwnerDraw::CellData::PRIMARY;
			thecell.color = color;
			thecell.hint.set(L"");
			SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(Net2_g_Col_Name, i), (LPARAM)&thecell);

			thecell.type = OwnerDraw::CellData::SURFACE;
			thecell.hint.set(hname);
			thecell.surf = surf;
			SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(Net2_g_Col_House, i), (LPARAM)&thecell);

			thecell.hint.set(L"");
			thecell.type = OwnerDraw::CellData::SURFACE;
			if (type == 2) {
				thecell.surf = SurfaceCache.GetSurface("wolhost.pcx", NULL);
			} else if (type != 0) {
				thecell.surf = SurfaceCache.GetSurface("wolacpt.pcx", NULL);
			} else {
				thecell.type = OwnerDraw::CellData::INVALID;
			}
			SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(Net2_g_Col_Accept, i), (LPARAM)&thecell);
		}
		if (Session.MPGameMode) {
			Session.MPGameMode->RefreshDifficultySlider(win);
		}
	}

	LBRestoreSelections(userwin, lbdict);
	SendDlgItemMessage(win, IDC_USERS, LB_SETTOPINDEX, topindex, 0);
	SendDlgItemMessage(win, IDC_USERS, OD_DISABLEPAINT, 0, 0);
	InvalidateRect(userwin, NULL, FALSE);
	UpdateWindow(userwin);
}

// FUNCTION: GAMEMD 0x005DB600
void __fastcall Reject_Join(NodeNameType * node)
{
	memset(&Session.GPacket, 0, sizeof(GlobalPacketType));
	Session.GPacket.Command = NET_REJECT_JOIN;
	Session.GPacket.Reject.Why = REJECT_BY_OWNER;
	Ipx.Send_Global_Message(&Session.GPacket, sizeof(GlobalPacketType), 1, &node->Address);
}

// FUNCTION: GAMEMD 0x005DB650
bool __fastcall Net2_Slots_Need_Confirm(int count, bool allow_ai, bool allow_observers)
{
	HWND dialog = WS_Find_Dialog(IDD_MPLAYER_HOST);
	return(Slots_Need_Confirm(dialog, count, allow_ai, allow_observers));
}

// FUNCTION: GAMEMD 0x005DB680
bool Net2Init_Network(void)
{
	NetNumType net;
	NetNodeType node;

	if (!Ipx.Init()) {
		return(false);
	}

	if (Session.Type != GAME_INTERNET) {
		if (Session.IsBridge) {
			Session.BridgeNet.Get_Address(net, node);
			Ipx.Set_Bridge(net);
		}
	}

	Init_Lobby_Entries();
	Clear_Slot_Lists();
	Reset_Slots();
	return(true);
}

// FUNCTION: GAMEMD 0x005DB6F0
void Net2Shutdown_Network(void)
{
	Free_Slot_Nodes();
	Session.GameName[0] = 0;

	if (PacketTransport) {
		delete PacketTransport;
	}
	PacketTransport = NULL;
}

// FUNCTION: GAMEMD 0x005DB720
void Net2ServiceGameList(void)
{
	int i;

	for (i = 1; i < Session.Games.Count(); i++) {
		if (wcscmp(Session.Games[i]->Name, Session.GameName) != 0) {
			if (TickCount - Session.Games[i]->Game.LastTime > 5 * TIMER_SECOND) {
				DebugString("Game '%ls' has timed out\n", Session.Games[i]->Name);
				delete Session.Games[i];
				Session.Games.Delete(Session.Games[i]);

				Net2DisplayGameList();
				if (i <= CurGame) {
					Net2DisplayUsers();
					Send_Join_Queries(0, 1, 0, 0);
				}
			}
		}
	}

	for (i = 1; i < Session.Chat.Count(); i++) {
		if (Session.Chat[i]->Chat.LastTime == 0) {
			Session.Chat[i]->Chat.LastTime = TickCount;
		}
		if (TickCount - Session.Chat[i]->Chat.LastTime > 6 * TIMER_SECOND) {
			delete Session.Chat[i];
			Session.Chat.Delete(Session.Chat[i]);
			Net2DisplayUsers();
		} else if (TickCount - Session.Chat[i]->Chat.LastTime > 5 * TIMER_SECOND &&
			Session.Chat[i]->Chat.LastChance == 0) {
			GlobalPacketType packet;
			memset(&packet, 0, sizeof(GlobalPacketType));
			strcpy(packet.Name, Session.Handle);
			packet.Command = NET_CHAT_REQUEST;
			Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 0, &(Session.Chat[i]->Address));
			Call_Back();
			Session.Chat[i]->Chat.LastChance = 1;
		}
	}
}

// FUNCTION: GAMEMD 0x005DB9B0
void Net2DisplayGameList(void)
{
	wchar_t buffer[80];

	if (WS_Top_Window_ID() == IDD_MPLAYER_GAME_LIST) {
		HWND window = WS_Top_Window();
		HWND list = GetDlgItem(window, IDC_GAMELIST);

		int count = Session.Games.Count();
		if (CurGame >= count) {
			CurGame = count - 1;
			Send_Join_Queries(0, 1, 0, 0);
		}

		if (CurGame < 0) {
			CurGame = 0;
		}

		int top = SendDlgItemMessage(window, IDC_GAMELIST, LB_GETTOPINDEX, 0, 0);

		SendDlgItemMessage(window, IDC_GAMELIST, OD_DISABLEPAINT, 0, 1);
		SendMessage(list, LB_RESETCONTENT, 0, 0);
		SendMessage(list, OD_ADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_LOBBY", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 508));

		for (int i = 1; i < Session.Games.Count(); i++) {
			NodeNameType *node = Session.Games[i];
			if (node->Game.IsOpen) {
				swprintf(buffer, StringTable::LoadString("TXT_THATGUYS_GAME", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 514), node);
			} else {
				swprintf(buffer, StringTable::LoadString("TXT_THATGUYS_GAME_BRACKET", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 516), node);
			}
			SendMessage(list, OD_ADDSTRINGW, 0, (LPARAM)buffer);
		}

		SendDlgItemMessage(window, IDC_GAMELIST, LB_SETCURSEL, CurGame, 0);
		SendDlgItemMessage(window, IDC_GAMELIST, LB_SETTOPINDEX, top, 0);
		SendDlgItemMessage(window, IDC_GAMELIST, OD_DISABLEPAINT, 0, 0);

		HWND handle = GetDlgItem(window, IDC_GAMELIST);
		InvalidateRect(handle, NULL, FALSE);
		UpdateWindow(handle);
	}
}

Wstring __fastcall Wide_To_7_Bit(WideWstring const &text);

// FUNCTION: GAMEMD 0x005DBB60
void __fastcall Net2EncodeGameopt(char *out)
{
	static char useroptions[512];
	Wstring name = Session.Options.ScenarioDescription ? Wide_To_7_Bit(Session.Options.ScenarioDescription) : "";
	int value = Session.ScenarioMaxPlayers;
	sprintf(out, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%d,%d,%d,%s,%s:", Seed, Options.GameSpeed,
	        Session.Options.GameSpeed, Session.Options.Credits, Session.Options.UnitCount, Session.Options.ShortGame,
	        Session.Options.SWAllowed, Session.Options.BuildOffAlly, Session.Options.MCVRedeploy, Session.Options.Goodies,
	        Session.Options.MPModeIndex, Options.CampDifficulty, name.get(), value, Session.ScenarioIsOfficial,
	        Session.ScenarioFileLength, Session.ScenarioFileName, Session.ScenarioDigest);
	memset(useroptions, 0, sizeof(useroptions));
	for (int i = 0, count = Session.Players.Count(); i < count; i++) {
		NodeNameType *entry = Session.Players[i];
		int country = entry->Get_Country();
		int color = entry->Get_Color();
		int start = entry->Get_Start();
		int team = entry->Get_Team();
		wchar_t const *player_name = Session.Players[i]->Name;
		sprintf(useroptions + strlen(useroptions), "%s,%d,%d,%d,%d,%x,%x,%x,", Wide_To_Narrow(player_name), country, color,
		        start, team, 0, 0, 0);
	}
	useroptions[strlen(useroptions) - 1] = ':';
	strcat(useroptions, "@:");
	for (int k = 0; k < ARRAY_SIZE(Session.Options.AISlots.Difficulties); k++) {
		sprintf(useroptions + strlen(useroptions), "%d,%d,%d,%d,%d,", Session.Options.AISlots.Difficulties[k],
		        Session.Options.AISlots.Countries[k] == LOBBY_OBSERVER ? -1 : Session.Options.AISlots.Countries[k],
		        Session.Options.AISlots.Colors[k], Session.Options.AISlots.Starts[k], Session.Options.AISlots.Allies[k]);
	}
	DebugString("Size of options string is %d bytes\n", strlen(useroptions));
	DebugString("Options: %s\n", useroptions);
	strcat(out, useroptions);
}

// FUNCTION: GAMEMD 0x005DBE20
void __fastcall Net2SetAccept(char * who, int status)
{
	if (who == NULL) {
		who = Session.Handle;
		if (status == 0) {
			HWND dialog = WS_Find_Dialog(IDD_MPLAYER_GUEST);
			Enable_Player_Combos(dialog, true);
		}
	}

	if (wcscmp(Narrow_To_Wide(who), Session.GameName) == 0) {
		status = 1;
	}

	int offset = -1;
	for (int i = 0; i < Session.Players.Count(); i++) {
		if (strcmpi(Wide_To_Narrow(Session.Players[i]->Name), who) == 0) {
			offset = i;
			break;
		}
	}

	if (offset != -1) {
		Session.Players[offset]->Player.Status = status;
	}
	_Net2DisplayUsers(false);
}

// FUNCTION: GAMEMD 0x005DBEC0
int __fastcall Net2GetAccept(char * who)
{
	if (who == NULL) {
		who = Session.Handle;
	}

	if (wcscmp(Narrow_To_Wide(who), Session.GameName) == 0) {
		return(1);
	}

	int offset = -1;
	for (int i = 0; i < Session.Players.Count(); i++) {
		if (strcmpi(Wide_To_Narrow(Session.Players[i]->Name), who) == 0) {
			offset = i;
		}
	}

	if (offset != -1) {
		return(Session.Players[offset]->Player.Status);
	}
	return(-1);
}

// FUNCTION: GAMEMD 0x005DBF50
int __fastcall Net2SetHouseAndColor(char * who, int house, int color, int start, int team)
{
	int offset = -1;
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		char * name = Wide_To_Narrow(Session.Slots[i]->Name);
		if (strcmpi(name, who) == 0) {
			offset = i;
			break;
		}
	}

	int retval = 0;
	if (offset == -1) {
		return(0);
	}

	HWND dialog = WS_Find_Dialog(IDD_MPLAYER_HOST);
	if (dialog == NULL) {
		dialog = WS_Find_Dialog(IDD_MPLAYER_GUEST);
	}

	NodeNameType * node = Session.Slots[offset];
	if (node->Get_Country() != house) {
		retval = 1;
		node->Set_Country(house);
	}
	if (Session.Slots[offset]->Get_Start() != start) {
		retval = 1;
		node->Set_Start(start);
	}
	if (Session.Slots[offset]->Get_Team() != team) {
		retval = 1;
		node->Set_Team(team);
	}

	int id = Player_Side_Combo_ID(offset);
	bool random = Side_Combo_Data(dialog, id, -1) == LOBBY_OBSERVER;
	if (house == LOBBY_OBSERVER) {
		if (!random) {
			Fill_Observer_Combo(dialog, id);
			Fill_Random_Start_Combo(dialog, Player_Start_Combo_ID(offset));
			Fill_Observer_Team_Combo(dialog, Player_Team_Combo_ID(offset));
			int box = Slot_Control_Id(offset);
			SendMessage(GetDlgItem(dialog, box), OD_DRAWDISABLED, 0, TRUE);
			id = Player_Color_Combo_ID(offset);
			Fill_Random_Color_Combo(dialog, id);
			Select_Color_Combo(dialog, id, LOBBY_COLOR_OBSERVER);
		}
	} else if (random) {
		Fill_Side_Combo(dialog, id);
		Fill_Start_Combo(dialog, Player_Start_Combo_ID(offset));
		Fill_Team_Combo(dialog, Player_Team_Combo_ID(offset));
		int box = Slot_Control_Id(offset);
		SendMessage(GetDlgItem(dialog, box), OD_DRAWDISABLED, 0, FALSE);
		id = Player_Color_Combo_ID(offset);
		Fill_Color_Combo(dialog, id);
		Select_Color_Combo(dialog, id, LOBBY_RANDOM);
	}

	if (Session.Slots[offset]->Get_Color() != color) {
		node->Set_Color(color);
	}
	if (Session.Slots[offset] == Session.Players[0]) {
		Session.PrefColor = color;
	}
	_Net2DisplayUsers(false);
	return(retval);
}

static void Get_Serial_From_Registry(char * serial, char const * reg_key)
{
	if (reg_key && strlen(reg_key) != 0) {
		HKEY rKey;
		char keyname[256];
		strcpy(keyname, reg_key);
		if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, keyname, 0, KEY_READ, &rKey) == ERROR_SUCCESS) {
			DWORD type;
			DWORD sizeOfBuffer = ENCRYPTION_STRING_LENGTH;
			RegQueryValueEx(rKey, "Serial", NULL, &type, (BYTE *)serial, &sizeOfBuffer);
			RegCloseKey(rKey);
		}
	}
	serial[SERIAL_MAX-1] = 0;
}

// FUNCTION: GAMEMD 0x005DC170
bool Decrypt_Serial(char * buffer)
{
	char serial[ENCRYPTION_STRING_LENGTH];

	bool encrypt = false;

	memset(serial, '0', SERIAL_MAX-1);
	serial[SERIAL_MAX-1] = 0;
	strcpy(buffer, serial);
	memset(serial, 0, sizeof(serial));

	Get_Serial_From_Registry(serial, "SOFTWARE\\Westwood\\Yuri's Revenge");

	strcpy(buffer, serial);

	int sign = encrypt ? 1 : -1;

	int number;
	int temp;
	int pos = 0;

	FILE *in = fopen("woldata.key", "r");

	if (in == NULL) {
		return(false);
	}

	while ((number = fgetc(in)) != EOF) {
		temp = serial[pos] - '0';
		temp %= 10;
		number *= sign;
		temp += number;
		temp += 1000;
		temp %= 10;
		temp += '0';
		serial[pos] = temp;

		pos++;
		if (pos == (int)strlen(serial)) {
			pos = 0;
		}
	}

	fclose(in);

	strcpy(buffer, serial);

	return(true);
}

namespace OwnerDraw {
	void Register_Control_Classes(void);
	void Show_Dialog(HWND window, int id);
}
namespace Game { extern int ObserverMode; }
BOOL CALLBACK MPlayer_Game_List_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
bool __fastcall Set_Scenario_Info_From_Index(int slot);
extern int LobbyObserverSlot;
extern int MessageLoopCount;
int __fastcall Peek_Windows_Message(MSG * msg, HWND window, unsigned int filter_min, unsigned int filter_max, unsigned int remove);
void __cdecl DebugString(char const * format, ...);
int __fastcall Request_To_Join(int index, char observer);
void __fastcall Unjoin_Game(int game_index);
BOOL CALLBACK MPlayer_Host_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
void Load_Coop_Game_Setup_Art(void);
void Free_Coop_Game_Setup_Art(void);
void Broadcast_Start_Reminder(void);
void __fastcall Seat_First_Player(int slot);
void __fastcall Set_Slot_Teams(HWND dialog);
void __fastcall Darken_Surface(Surface * surface, bool update);
bool __fastcall Is_Real_Player(NodeNameType * slot);
bool __fastcall Is_AI_Entry(NodeNameType * slot);
bool __fastcall Is_Seated_Entry(NodeNameType * slot);
void Send_Slot_Names(void);
void PregameSetup(void);

// True unless every player shares one team and the game mode forbids that.
// FUNCTION: GAMEMD 0x005DC350
bool Net2Remote_Connect(void)
{
	int i;

	RulesID = RulesClass::Get_Rule_Unique_ID();
	RulesClass::Load_Art_INI();
	ArtID = RulesClass::Get_Art_Unique_ID();
	AIID = RulesClass::Get_AI_Unique_ID();
	Decrypt_Serial(SerialNumber);

	Ipx.Set_Timing(TIMER_SECOND / 2, (unsigned int)-1, 10 * TIMER_SECOND);

	Session.NetStealth = false;
	Session.GameName[0] = 0;
	Session.NetOpen = true;
	Net2GameStarted = false;

	OwnerDraw::Register_Control_Classes();

	HWND game_list_dialog = WS_Create_Dialog(ProgramInstance, IDD_MPLAYER_GAME_LIST, MainWindow, MPlayer_Game_List_Dialog_Proc, FALSE);
	OwnerDraw::Show_Dialog(game_list_dialog, IDD_MPLAYER_GAME_LIST);
	ShowWindow(game_list_dialog, SW_SHOWNORMAL);
	Net2DisplayUsers();

	CurGame = 0;
	_netresponse = 0;
	JoinState = JOIN_NOTHING;
	Net2IsGameListActive = true;

	for (;;) {
		while (_netresponse == 0) {
			Ipx.Service();
			Sleep(0);
			Call_Back();
			Ipx.Service();
			Title_Screen_Restore(false);

			MessageLoopCount++;
			MSG msg;
			while (Peek_Windows_Message(&msg, NULL, 0, 0, PM_REMOVE)) {
				TranslateMessage(&msg);
				DispatchMessage(&msg);
			}

			Call_Back();
			if (_netresponse != 0) {
				break;
			}

			if (WS_Top_Window()) {
				Send_Join_Queries(false, false, false, false);
				Get_Join_Responses();
				if (WS_Top_Window_ID() == IDD_MPLAYER_HOST) {
					PumpGameopts(false, false);
				}
				Net2ServiceGameList();

				if (!JoinTimeout && JoinState == JOIN_WAIT_CONFIRM) {
					DebugString("Timing out LAN join request!\n");
					Unjoin_Game(CurGame);
					JoinState = JOIN_NOTHING;
					Send_Join_Queries(false, false, true, false);
					PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_REQUEST_DENIED", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x57e));
					VocClass::PlayGlobal(Rule->SystemError, 1.0f, AUDIO_PAN_CENTER);
					HWND top = WS_Top_Window();
					if (top) {
						EnableWindow(top, TRUE);
						HWND name = GetDlgItem(top, IDC_YOURNAME);
						if (name) {
							EnableWindow(name, TRUE);
						}
					}
				}
			}
		}

		if (_netresponse == IDC_CANCEL || _netresponse == IDCANCEL) {
			Session.Write_MultiPlayer_Settings();
			if (WS_Top_Window_ID() == IDD_MPLAYER_GAME_LIST) {
				if (JoinState > JOIN_NOTHING) {
					Unjoin_Game(CurGame);
					Ipx.Service();
				}
				WS_Destroy_Dialog(NULL, 0);
				Clear_Slot_Lists();
				Fill_Slots();
				Clear_Vector(&Session.Players);
				Clear_Vector(&Session.Games);
				Clear_Vector(&Session.Chat);
				Session.NetOpen = false;
				Ipx.Service();
				return(false);
			}

			if (WS_Top_Window_ID() == IDD_MPLAYER_HOST) {
				Unjoin_Game(CurGame);
				JoinState = JOIN_NOTHING;
				WS_Destroy_Dialog(WS_Top_Window(), 0);
				Free_Coop_Game_Setup_Art();
				Reset_Slots();
				game_list_dialog = WS_Create_Dialog(ProgramInstance, IDD_MPLAYER_GAME_LIST, MainWindow, MPlayer_Game_List_Dialog_Proc, 0);
				OwnerDraw::Show_Dialog(game_list_dialog, IDD_MPLAYER_GAME_LIST);
				ShowWindow(game_list_dialog, SW_SHOWNORMAL);
				Send_Join_Queries(false, false, true, false);
			} else if (WS_Top_Window_ID() == IDD_MPLAYER_GUEST) {
				if (JoinState == JOIN_CONFIRMED) {
					Unjoin_Game(CurGame);
					JoinState = JOIN_NOTHING;
				} else {
					GlobalPacketType gpacket;
					memset(&gpacket, 0, sizeof(gpacket));
					gpacket.Command = NET_SIGN_OFF;
					strcpy(gpacket.Name, Session.Handle);
					for (i = 1; i < Session.Chat.Count(); i++) {
						Ipx.Send_Global_Message(&gpacket, sizeof(gpacket), 1, &Session.Chat[i]->Address);
						Call_Back();
					}

					Ipx.Send_Global_Message(&gpacket, sizeof(gpacket), 0, NULL);
					if (Session.IsBridge) {
						Ipx.Send_Global_Message(&gpacket, sizeof(gpacket), 0, &Session.BridgeNet);
					}
				}

				CDTimerClass<SystemTimerClass> timeout = TIMER_SECOND * 10;
				while (Ipx.Global_Num_Send() > 0) {
					if (Ipx.Service() == 0) {
						break;
					}
					if (timeout == 0) {
						break;
					}
					Call_Back();
				}

				Session.GameName[0] = 0;
				JoinState = JOIN_NOTHING;
				WS_Destroy_Dialog(NULL, 0);
				_netresponse = 0;
				Free_Coop_Game_Setup_Art();
				CurGame = 0;
				Clear_Vector(&Session.Players);
				Clear_Slot_Lists();
				Reset_Slots();
				game_list_dialog = WS_Create_Dialog(ProgramInstance, IDD_MPLAYER_GAME_LIST, MainWindow, MPlayer_Game_List_Dialog_Proc, 0);
				OwnerDraw::Show_Dialog(game_list_dialog, IDD_MPLAYER_GAME_LIST);
				ShowWindow(game_list_dialog, SW_SHOWNORMAL);
			} else {
				if (JoinState == JOIN_CONFIRMED) {
					Unjoin_Game(CurGame);
					JoinState = JOIN_NOTHING;
				} else {
					GlobalPacketType gpacket;
					memset(&gpacket, 0, sizeof(gpacket));
					gpacket.Command = NET_SIGN_OFF;
					strcpy(gpacket.Name, Session.Handle);
					for (i = 1; i < Session.Chat.Count(); i++) {
						Ipx.Send_Global_Message(&gpacket, sizeof(gpacket), 1, &Session.Chat[i]->Address);
						Call_Back();
					}

					Ipx.Send_Global_Message(&gpacket, sizeof(gpacket), 0, NULL);
					if (Session.IsBridge) {
						Ipx.Send_Global_Message(&gpacket, sizeof(gpacket), 0, &Session.BridgeNet);
					}
				}

				CDTimerClass<SystemTimerClass> timeout = TIMER_SECOND * 10;
				while (Ipx.Global_Num_Send() > 0) {
					if (Ipx.Service() == 0) {
						break;
					}
					if (timeout == 0) {
						break;
					}
					Call_Back();
				}

				Session.GameName[0] = 0;
				JoinState = JOIN_NOTHING;
				_netresponse = 0;
				CurGame = 0;
				Clear_Vector(&Session.Players);
				Clear_Slot_Lists();
				Reset_Slots();
				game_list_dialog = WS_Create_Dialog(ProgramInstance, IDD_MPLAYER_GAME_LIST, MainWindow, MPlayer_Game_List_Dialog_Proc, 0);
				OwnerDraw::Show_Dialog(game_list_dialog, IDD_MPLAYER_GAME_LIST);
				ShowWindow(game_list_dialog, SW_SHOWNORMAL);
			}
		}

		if (_netresponse == IDC_MPLAYER_JOIN) {
			Session.NetStealth = false;
			Session.Write_MultiPlayer_Settings();
			if (Request_To_Join(CurGame, Game::ObserverMode != 0)) {
				JoinState = JOIN_WAIT_CONFIRM;
			} else {
				HWND top = WS_Top_Window();
				if (top) {
					EnableWindow(top, TRUE);
					HWND name = GetDlgItem(top, IDC_YOURNAME);
					if (name) {
						EnableWindow(name, TRUE);
					}
				}
			}
			if (Session.MPGameMode) {
				Session.MPGameMode->RequestPlayerRefresh();
			}
		}

		if (_netresponse == IDC_MPLAYER_OBSERVE) {
			Session.NetStealth = false;
			Session.Write_MultiPlayer_Settings();
			if (Request_To_Join(CurGame, true)) {
				JoinState = JOIN_WAIT_CONFIRM;
			} else {
				HWND top = WS_Top_Window();
				if (top) {
					EnableWindow(top, TRUE);
					HWND name = GetDlgItem(top, IDC_YOURNAME);
					if (name) {
						EnableWindow(name, TRUE);
					}
				}
			}
			if (Session.MPGameMode) {
				Session.MPGameMode->RequestPlayerRefresh();
			}
		}

		if (_netresponse == IDC_MPLAYER_NEW) {
			bool ok = true;

			if (strlen(Session.Handle) < 1) {
				ODMessageBox(StringTable::LoadString("TXT_NAME_BLANK", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x683), MB_OK, Net2Callback);
				ok = false;
			}

			for (i = 0; i < Session.Games.Count(); i++) {
				if (ok && !stricmp(Wide_To_Narrow(Session.Games[i]->Name), Session.Handle)) {
					ODMessageBox(StringTable::LoadString("TXT_GAMENAME_MUSTBE_UNIQUE", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x68d), MB_OK, Net2Callback);
					ok = false;
					break;
				}
			}

			if (ok) {
				wcscpy(Session.GameName, Narrow_To_Wide(Session.Handle));

				Session.NetOpen = true;
				Session.NetStealth = false;
				Session.Options.ScenarioIndex = 0;
				Session.PlayingAgainstVersion = VerNum.Version_Number();
				Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex);

				WS_Destroy_Dialog(NULL, 0);
				_netresponse = 0;

				Clear_Vector(&Session.Players);

				NodeNameType * who = new NodeNameType;
				memset(who, 0, sizeof(*who));
				wcscpy(who->Name, Narrow_To_Wide(Session.Handle));
				strcpy(who->Player.Serial, SerialNumber);
				who->Set_Country(Session.Chosen_House());
				who->Set_Color(Session.Chosen_Color());
				who->Set_Start(LOBBY_RANDOM);
				who->Set_Team(LOBBY_RANDOM);
				who->Slot.Status = 1;
				who->Slot.ModeTeamIndex = 0;
				LobbyObserverSlot = MAX_PLAYERS - 1;
				if (JoinAsObserver) {
					LobbyObserverSlot = 0;
					who->Slot.ModeTeamIndex = MODE_TEAM_OBSERVER;
				} else if (who->Get_Country() == LOBBY_OBSERVER) {
					who->Set_Country(LOBBY_RANDOM);
				}
				Session.Players.Add(who);

				if (Session.MPGameMode) {
					Session.MPGameMode->RequestPlayerRefresh();
				}
				Clear_Slot_Lists();
				Reset_Slots();
				Seat_First_Player(0);
				if (LobbyObserverSlot == 0) {
					Session.Slots[0]->Set_Country(LOBBY_OBSERVER);
					Session.Slots[0]->Slot.ModeTeamIndex = MODE_TEAM_OBSERVER;
				}

				JoinState = JOIN_CONFIRMED;

				NodeNameType * game = new NodeNameType;
				wcscpy(game->Name, Narrow_To_Wide(Session.Handle));
				game->Address = Session.GAddress;
				game->Game.IsOpen = true;
				game->Game.LastTime = TickCount;
				Session.Games.Add(game);

				CurGame = Session.Games.Count() - 1;

				Load_Coop_Game_Setup_Art();
				HWND host_dialog = WS_Create_Dialog(ProgramInstance, IDD_MPLAYER_HOST, MainWindow, MPlayer_Host_Dialog_Proc, 0);
				OwnerDraw::Show_Dialog(host_dialog, IDD_MPLAYER_HOST);
				SendMessage(host_dialog, OD_SETTOP, 0, 1);
				ShowWindow(host_dialog, SW_SHOWNORMAL);
			} else {
				HWND top = WS_Top_Window();
				if (top) {
					EnableWindow(top, TRUE);
					HWND name = GetDlgItem(top, IDC_YOURNAME);
					if (name) {
						EnableWindow(name, TRUE);
					}
				}
			}
		}

		if (_netresponse == IDOK && WS_Top_Window_ID() == IDD_MPLAYER_GUEST) {
			while (WS_Destroy_Dialog(NULL, 0) == true) {}
			Free_Coop_Game_Setup_Art();

			if (JoinState == JOIN_GAME_START) {
				if (!Net2ReadyToGo(0)) {
					_netresponse = IDCANCEL;
					Net2GameStarted = false;
					continue;
				}
				Net2GameStarted = true;
			} else if (JoinState == JOIN_GAME_START_LOAD) {
				Net2ReadyToGo(1);
			}
			_netresponse = 0;

			PregameSetup();

			Session.FrameSendRate = 5;
			Session.LatencyFudge = 0;
			Session.PrecalcMaxAhead = 0;
			Session.PrecalcDesiredFrameRate = 0;
			if (Session.CommProtocol == COMM_PROTOCOL_MULTI_E_COMP) {
				Session.MaxAhead = MAX(((((Ipx.Global_Response_Time() / 8) + (Session.FrameSendRate - 1)) / Session.FrameSendRate) * Session.FrameSendRate), NETWORK_MIN_MAX_AHEAD * Session.FrameSendRate);
			} else {
				Session.MaxAhead = MAX(((int)Ipx.Global_Response_Time() / 8), NETWORK_MIN_MAX_AHEAD);
			}
			Session.NetOpen = false;
			Session.Write_MultiPlayer_Settings();
			return(true);
		}

		if (_netresponse == IDC_GO) {
			Net2GameStarted = false;
			Session.Write_MultiPlayer_Settings();
		}

		int count = Session.Players.Count();
		int observers = 0;
		for (i = 0; i < count; i++) {
			if (Session.Players[i]->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER) {
				observers++;
			}
		}

		if (_netresponse == IDC_GO) {
			if (count - observers <= 1) {
				PMessagePrintf(-1, StringTable::LoadString("TXT_ONLY_ONE", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x748));
				_netresponse = 0;
				EnableWindow(GetDlgItem(WS_Top_Window(), IDC_GO), TRUE);
			}

			if (_netresponse == IDC_GO) {
				bool nomap = false;
				for (i = 1; i < count; i++) {
					if (Session.Players[i]->Slot.MapState == MAP_STATE_MISSING) {
						PMessagePrintf(-1, StringTable::LoadString("GUI:HostNoMap", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x754), Session.Players[i], Session.Options.ScenarioDescription);
						nomap = true;
					}
				}
				if (nomap) {
					_netresponse = 0;
					EnableWindow(GetDlgItem(WS_Top_Window(), IDC_GO), TRUE);
				}
			}
		}

		MultiplayerGameMode * mode = Session.MPGameMode;
		if (_netresponse == IDC_GO) {
			int waypoints = RandomMapWaypointCount(Session.Options.ScenarioIndex);
			if (waypoints < Session.Options.AIPlayers - observers + count) {
				PMessagePrintf(-1, StringTable::LoadString("TXT_SCENARIO_TOO_SMALL", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x767), waypoints);
				EnableWindow(GetDlgItem(WS_Top_Window(), IDC_GO), TRUE);
				_netresponse = 0;
			}

			WideWstring message;
			if (!mode->CheckStartConditions(&message)) {
				PMessagePrintf(-1, message.get());
				EnableWindow(GetDlgItem(WS_Top_Window(), IDC_GO), TRUE);
				_netresponse = 0;
			}
		}

		Set_Slot_Teams(WS_Top_Window());

		if (_netresponse == IDC_GO) {
			int team = -1;
			bool all_allied = true;
			for (i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
				NodeNameType * slot = Session.Slots[i];
				if (Is_Seated_Entry(slot)) {
					if (Is_Real_Player(slot) && slot->Slot.ModeTeamIndex != MODE_TEAM_OBSERVER) {
						if (i == 0) {
							team = slot->Slot.Team;
						} else if (team != slot->Slot.Team) {
							all_allied = false;
							break;
						}
					} else if (Is_AI_Entry(slot) && slot->Slot.ModeTeamIndex != MODE_TEAM_OBSERVER) {
						if (team != Session.Options.AISlots.Allies[i]) {
							all_allied = false;
							break;
						}
					}
				}
			}
			if (all_allied && team >= 0 && !mode->IsCooperative()) {
				PMessagePrintf(-1, StringTable::LoadString("TXT_CANNOT_ALLY", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x79a));
				EnableWindow(GetDlgItem(WS_Top_Window(), IDC_GO), TRUE);
				_netresponse = 0;
			}
			if (_netresponse == IDC_GO) {
				for (i = 0; i < count; i++) {
					if (Session.Players[i]->Slot.Status == 0) {
						Broadcast_Start_Reminder();
						PMessagePrintf(-1, StringTable::LoadString("GUI:HostGameStartHost", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x7ac));
						_netresponse = 0;
						EnableWindow(GetDlgItem(WS_Top_Window(), IDC_GO), TRUE);
						break;
					}
				}
			}
		}

		if (_netresponse != IDC_GO) {
			_netresponse = 0;
		} else {
			Net2GameStarted = true;

			for (i = 0; i < Session.Players.Count(); i++) {
				if (Session.Players[i]->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER) {
					Session.Players[i]->Set_Color(LOBBY_RANDOM);
				}
			}

			mode->AddAIPlayers();
			Session.Assign_Random_Choices();
			PumpGameopts(true, true);
			Send_Slot_Names();
			mode->SendCampaignAISettings();

			if (MultiplayerMapPreview != NULL) {
				delete MultiplayerMapPreview;
				MultiplayerMapPreview = NULL;
			}

			PregameSetup();

			Session.FrameSendRate = 5;
			Session.LatencyFudge = 0;
			Session.PrecalcMaxAhead = 0;
			Session.PrecalcDesiredFrameRate = 0;
			if (Session.CommProtocol == COMM_PROTOCOL_MULTI_E_COMP) {
				Session.MaxAhead = MAX(((((Ipx.Global_Response_Time() / 8) + (Session.FrameSendRate - 1)) / Session.FrameSendRate) * Session.FrameSendRate), NETWORK_MIN_MAX_AHEAD * Session.FrameSendRate);
			} else {
				Session.MaxAhead = MAX(((int)Ipx.Global_Response_Time() / 8), NETWORK_MIN_MAX_AHEAD);
			}

			Ipx.Set_Timing(MAX(TIMER_SECOND / 2, (unsigned int)Ipx.Global_Response_Time() + 2), (unsigned int)-1, 10 * TIMER_SECOND);

			GlobalPacketType gpacket;
			memset(&gpacket, 0, sizeof(gpacket));
			gpacket.Command = NET_GO;
			gpacket.ResponseTime.OneWay = Session.MaxAhead;
			for (i = 1; i < Session.Players.Count(); i++) {
				Ipx.Send_Global_Message(&gpacket, sizeof(gpacket), 1, &(Session.Players[i]->Address));
			}

			CDTimerClass<SystemTimerClass> timeout = TIMER_SECOND * 20;
			while (Ipx.Global_Num_Send() > 0 && !timeout) {
				Call_Back();
			}

			int responses[MAX_PLAYERS];
			memset(responses, 0, sizeof(responses));
			int num_responses = 0;
			bool send_scenario = false;
			DebugString("About to wait for 'GO' response.\n");
			CDTimerClass<SystemTimerClass> response_timer;
			response_timer = TIMER_SECOND * 10;

			do {
				Call_Back();
				int retcode = Ipx.Get_Global_Message(&Session.GPacket, &Session.GPacketlen, &Session.GAddress, &Session.GProductID);
				if (retcode && Session.GProductID == IPXGlobalConnClass::COMMAND_AND_CONQUER4) {
					for (i = 1; i < Session.Players.Count(); i++) {
						if (Session.Players[i]->Address == Session.GAddress) {
							if (!responses[i]) {
								if (Session.GPacket.Command == NET_REQ_SCENARIO) {
									DebugString("Received REQ_SCENARIO packet.\n");
									responses[i] = Session.GPacket.Command;
									send_scenario = true;
									num_responses++;
								}
								if (Session.GPacket.Command == NET_READY_TO_GO) {
									DebugString("Received READY_TO_GO packet.\n");
									responses[i] = Session.GPacket.Command;
									num_responses++;
								}
							}
						}
					}
				}
			} while (num_responses < Session.Players.Count() - 1 && response_timer);

			WS_Destroy_Dialog(NULL, 0);
			Free_Coop_Game_Setup_Art();
			Darken_Surface(NULL, true);

			if (send_scenario) {
				memset(Session.ScenarioRequests, 0, sizeof(Session.ScenarioRequests));
				Session.RequestCount = 0;
				for (i = 1; i < Session.Players.Count(); i++) {
					if (responses[i] == NET_REQ_SCENARIO) {
						Session.ScenarioRequests[Session.RequestCount++] = i;
					}
				}
				Send_Remote_File(Scen->ScenarioName, GAME_IPX, false, true);
				if (Session.Is_Random_Map()) {
					Send_Remote_File("RandMap.img", GAME_IPX, false, true);
				}
			}

			Ipx.Set_Timing(MAX(Ipx.Global_Response_Time() + 2, TIMER_SECOND / 2), (unsigned int)-1, MAX(2 * TIMER_SECOND, Ipx.Global_Response_Time() * 8));
			break;
		}
	}

	Session.NetOpen = false;
	Session.Write_MultiPlayer_Settings();
	return(true);
}

// FUNCTION: GAMEMD 0x005DD8A0
bool Net2ReadyToGo(int load_game)
{
	GlobalPacketType packet;
	int i;

	Ipx.Set_Timing(Ipx.Global_Response_Time() + 2 > 30 ? Ipx.Global_Response_Time() + 2 : 30, (unsigned int)-1, 1000);

	if (Find_Local_Scenario(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest, Session.ScenarioIsOfficial, true) == true) {
		DebugString("Found local scenario, file name is %d\n", Session.ScenarioFileName);

		memset(&packet, 0, sizeof(packet));
		packet.Command = NET_READY_TO_GO;
		Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &Session.HostAddress);
		while (Ipx.Global_Num_Send() > 0 && Ipx.Service() != 0) {
			Call_Back();
		}
	} else {
		DebugString("Failed to find local scenario, file name is %d\n", Session.ScenarioFileName);

		char preview_name[16];
		bool failed = false;
		if (Session.ScenarioIsOfficial && !Session.Is_Random_Map()) {
			failed = true;
		} else {
			Clear_Starting_Points();
			if (!Get_File_From_Host(Session.ScenarioFileName, GAME_IPX, true)) {
				failed = true;
			} else if (Session.Is_Random_Map() && !Get_File_From_Host(preview_name, GAME_IPX, true)) {
				failed = true;
			}
		}
		if (failed) {
			Session.Options.ScenarioIndex = -1;
			WWMessageBox().Process(StringTable::LoadString("TXT_UNABLE_PLAY_WAAUGH", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 710), StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 710), NULL, NULL);
			memset(&packet, 0, sizeof(packet));

			packet.Command = NET_SIGN_OFF;
			strcpy(packet.Name, Session.Handle);

			for (i = 1; i < Session.Chat.Count(); i++) {
				Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &(Session.Chat[i]->Address));
				Call_Back();
			}

			Ipx.Send_Global_Message(&packet, sizeof(packet), 0, NULL);
			if (Session.IsBridge) {
				Ipx.Send_Global_Message(&packet, sizeof(packet), 0, &Session.BridgeNet);
			}
			while (Ipx.Global_Num_Send() > 0 && Ipx.Service() != 0) {
				Call_Back();
			}
			return(false);
		}
	}

	strcpy(Scen->ScenarioName, Session.ScenarioFileName);
	int retrydelta = Ipx.Global_Response_Time();
	if (retrydelta < 20) {
		DebugString("IPX.Global_Response_Time() == %d. Adjusting to 20\n", retrydelta);
		retrydelta = 20;
	}

	Ipx.Set_Timing(retrydelta, (unsigned int)-1, max(2 * TIMER_SECOND, (int)retrydelta * 8));
	Ipx.Set_External_Timing(TIMER_SECOND, -1, 10 * TIMER_SECOND);

	return(true);
}

namespace OwnerDraw {
	void __fastcall Draw_Dialog_Back(HWND window);
	char const * __fastcall GetTooltipStringLabel(HWND dialog, HWND control);
}
namespace Game { extern int ObserverMode; }
void __fastcall Slide_Pending_Dialog(HWND window);
void __fastcall Start_Text_Reveals(HWND window);
void __fastcall Update_Observer_Buttons(HWND window);
void Write_Observer_Mode(void);
void __fastcall Send_Chat_Message(HWND window, int printcolor, int color);
bool __fastcall Focus_Next_Tab_Item(HWND window, bool previous);
WideWstring __fastcall Limit_Name_Text(HWND edit);
void __fastcall Clear_Vector(DynamicVectorClass<NodeNameType *> * vec);
char * __fastcall Wide_To_Narrow(wchar_t const * text);

// FUNCTION: GAMEMD 0x005DDBD0
BOOL CALLBACK MPlayer_Game_List_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message) {
	case OD_SUBCLASSED: {
		CurGame = 0;
		Net2IsGameListActive = true;
		Update_Observer_Buttons(window);

		SendDlgItemMessage(window, IDC_YOURNAME, EM_SETLIMITTEXT, 16, 0);
		SendDlgItemMessage(window, IDC_YOURNAME, OD_SETREJECTCHARS, 0, (LPARAM)L",");
		SendDlgItemMessage(window, IDC_YOURNAME, OD_SETASCIIONLY, TRUE, 0);
		wchar_t * handle = Narrow_To_Wide(Session.Handle);
		HWND edit = GetDlgItem(window, IDC_YOURNAME);
		SendMessage(edit, OD_SETTEXTW, 0, (LPARAM)handle);

		Session.Options.ScenarioDescription[0] = 0;
		int color = Session.Color;
		int color2 = Session.Color2;
		Session.PrefColor = color;
		Session.ColorIdx = color2;

		Clear_Vector(&Session.Games);
		Clear_Vector(&Session.Players);
		DynamicVectorClass<NodeNameType *> & chat = Session.Chat;
		Clear_Vector(&chat);

		NodeNameType * who = new NodeNameType;
		wcscpy(who->Name, Narrow_To_Wide(Session.Handle));
		who->Chat.LastTime = 0;
		who->Chat.LastChance = 0;
		who->Chat.Color = Session.GPacket.PlayerInfo.Color;
		chat.Add(who);

		NodeNameType * game = new NodeNameType;
		wcscpy(game->Name, L"");
		game->Game.IsOpen = 0;
		game->Game.LastTime = 0;
		Session.Games.Add(game);

		Send_Join_Queries(true, false, true, true);
		Net2DisplayGameList();
		_Net2DisplayUsers(false);
		OwnerDraw::Draw_Dialog_Back(window);
		SetFocus(GetDlgItem(window, IDC_INPUT));
		return(0);
	}

	case WM_COMMAND:
		switch (LOWORD(wparam)) {
		case IDC_YOURNAME: {
			if (!IsWindowEnabled(window)) {
				return(0);
			}
			if (_netresponse != 0) {
				return(0);
			}
			wchar_t name[MPLAYER_NAME_MAX];
			name[0] = 0;
			HWND edit = GetDlgItem(window, IDC_YOURNAME);
			SendMessage(edit, OD_GETTEXTW, ARRAY_SIZE(name), (LPARAM)name);
			wchar_t first = name[0];
			wchar_t * p = name;
			while (first != 0 && *p == L' ') {
				p++;
				if (*p == 0) {
					break;
				}
			}
			if (*p == 0 && first != 0) {
				name[0] = 0;
				edit = GetDlgItem(window, IDC_YOURNAME);
				SendMessage(edit, OD_SETTEXTW, 0, (LPARAM)name);
			}
			if (strcmp(Wide_To_Narrow(name), Session.Handle) != 0) {
				strcpy(Session.Handle, Wide_To_Narrow(name));
				Send_Join_Queries(0, 0, 1, 0);
				_Net2DisplayUsers(false);
			}
			return(0);
		}

		case IDC_GAMELIST: {
			if (JoinState > JOIN_NOTHING) {
				return(0);
			}
			int old_game = CurGame;
			int sel = SendDlgItemMessage(window, IDC_GAMELIST, LB_GETCURSEL, 0, 0);
			if (sel >= 0 && Net2IsGameListActive) {
				CurGame = sel;
				wcscpy(Session.GameName, Session.Games[sel]->Name);
			}
			if (HIWORD(wparam) == LBN_SELCHANGE) {
				Clear_Vector(&Session.Players);
				if (old_game != CurGame) {
					Send_Join_Queries(1, 1, 1, 0);
				}
				_Net2DisplayUsers(false);
				return(0);
			}
			if (HIWORD(wparam) == LBN_DBLCLK) {
				EnableWindow(window, FALSE);
				HWND name = GetDlgItem(window, IDC_YOURNAME);
				if (name) {
					EnableWindow(name, FALSE);
				}
				_netresponse = (Game::ObserverMode == 1) ? IDC_MPLAYER_OBSERVE : IDC_MPLAYER_JOIN;
				return(0);
			}
			return(0);
		}

		case IDC_INPUT: {
			Limit_Name_Text((HWND)lparam);
			if (HIWORD(wparam) == EN_MAXTEXT) {
				Send_Chat_Message(window, ColorMe, ColorUser);
			}
			return(0);
		}

		case IDC_CANCEL:
			_netresponse = IDC_CANCEL;
			Write_Observer_Mode();
			return(0);

		case IDC_MPLAYER_NEW:
			_netresponse = LOWORD(wparam);
			JoinAsObserver = (Game::ObserverMode == 1);
			return(0);

		case IDC_MPLAYER_JOIN:
		case IDC_MPLAYER_OBSERVE: {
			EnableWindow(window, FALSE);
			HWND name = GetDlgItem(window, IDC_YOURNAME);
			if (name) {
				EnableWindow(name, FALSE);
			}
			_netresponse = LOWORD(wparam);
			return(0);
		}

		case IDC_OBSERVER_ICON:
		case IDC_OBSERVER_CHECK: {
			int state = 0;
			HWND item = GetDlgItem(window, IDC_OBSERVER_CHECK);
			if (item) {
				state = SendMessage(item, BM_GETCHECK, 0, 0);
			}
			if (LOWORD(wparam) == IDC_OBSERVER_ICON) {
				state = (state == BST_UNCHECKED);
			}
			Game::ObserverMode = state;
			Update_Observer_Buttons(NULL);
			return(0);
		}
		}
		return(0);

	case WM_MOUSEMOVE: {
		HWND tip = GetDlgItem(window, IDC_TOOLTIP_TEXT);
		if (tip == NULL) {
			return(0);
		}
		POINT pt;
		pt.x = LOWORD(lparam);
		pt.y = HIWORD(lparam);
		RECT rect;
		GetWindowRect(window, &rect);
		pt.x -= rect.left;
		pt.y -= rect.top;
		wchar_t const * text = L"";
		HWND child = ChildWindowFromPointEx(window, pt, CWP_SKIPINVISIBLE);
		if (child) {
			char const * label = OwnerDraw::GetTooltipStringLabel(window, child);
			if (label) {
				text = StringTable::LoadString(label, NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x987);
			}
		}
		SendMessage(tip, OD_SETTEXTW, 0, (LPARAM)text);
		return(0);
	}

	case OD_TABPRESSED:
		Focus_Next_Tab_Item((HWND)lparam, wparam != 0);
		return(0);

	case OD_MOVEINDONE:
		Start_Text_Reveals(window);
		return(0);

	case WM_DRAWITEM:
		OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
		return(1);

	case WM_PAINT:
		OwnerDraw::Draw_Dialog_Back(window);
		Slide_Pending_Dialog(window);
		ValidateRect(window, NULL);
		return(0);

	case WM_ERASEBKGND:
		return(1);
	}

	return(0);
}

// FUNCTION: GAMEMD 0x005DE360
void __fastcall Send_Chat_Message(HWND window, int printcolor, int color)
{
	wchar_t text[112];

	HWND input = GetDlgItem(window, IDC_INPUT);
	SendMessage(input, OD_GETTEXTW, ARRAY_SIZE(text) - 1, (LPARAM)text);
	text[ARRAY_SIZE(text) - 1] = 0;
	int len = wcslen(text);
	input = GetDlgItem(window, IDC_INPUT);
	SendMessage(input, OD_SETTEXTW, 0, (LPARAM)L"");
	InvalidateRect(window, NULL, TRUE);

	if (len > 2) {
		PMessagePrintf(printcolor, L"[%s] %s", Narrow_To_Wide(Session.Handle), text);

		GlobalPacketType gpacket;
		memset(&gpacket, 0, sizeof(gpacket));

		gpacket.Command = NET_MESSAGE;
		strcpy(gpacket.Name, Session.Handle);
		wcscpy((wchar_t *)gpacket.Message.Buf, text);
		gpacket.Message.Color = color;
		gpacket.Message.NameCRC = Compute_Name_CRC_W(Session.GameName);

		if (JoinState == JOIN_CONFIRMED) {
			int count = Session.Players.Count();
			for (int i = 1; i < count; ++i) {
				Ipx.Send_Global_Message(&gpacket, sizeof(gpacket), 1, &Session.Players[i]->Address);
				Call_Back();
			}
		} else {
			int count = Session.Chat.Count();
			for (int i = 1; i < count; ++i) {
				Ipx.Send_Global_Message(&gpacket, sizeof(gpacket), 1, &Session.Chat[i]->Address);
				Call_Back();
			}
		}
	}
}

void __fastcall Fill_Side_Combos(HWND dialog);
void Init_Color_Entries(void);
void __fastcall Fill_Color_Combos(HWND dialog);
void Init_Start_Entries(void);
void __fastcall Fill_Start_Combos(HWND dialog);
void Init_Team_Entries(void);
void __fastcall Fill_Team_Combos(HWND dialog);
void __fastcall Reset_Slot_Teams(int only_slot);
void __fastcall Lock_Slots(HWND dialog, int slot);
void __fastcall Select_Player_Side(HWND dialog, int side);
void __fastcall Select_Player_Color(HWND dialog, int side);
bool __fastcall Set_Scenario_Info_From_Index(int slot);
int __fastcall Side_Combo_Player(int id);
int __fastcall Color_Combo_Player(int id);
int __fastcall Start_Combo_Player(int id);
int __fastcall Team_Combo_Player(int id);
void __fastcall Set_Slot_Country(HWND dialog, int combo);
void __fastcall Set_Slot_Color(HWND dialog, int combo);
void __fastcall Set_Slot_Start(HWND dialog, int combo);
void __fastcall Set_Slot_Team(HWND dialog, int combo);
int __fastcall Color_Combo_Data(HWND dialog, int id, int index);
int __fastcall Start_Combo_Data(HWND dialog, int id, int index);
int __fastcall Team_Combo_Data(HWND dialog, int id, int index);
void __fastcall SendPrivateGameopts(char const * name, char const * options);
void __fastcall SendPublicGameopts(char const * options);
int __fastcall Control_Slot(int id);
wchar_t const * __fastcall Color_Name(int color);
wchar_t const * __fastcall Side_Name(int side);
NodeNameType * __fastcall Combo_Selected_Data(HWND dialog, int id, int index);
wchar_t const * __fastcall Entry_Type_Name(NodeNameType * slot);
extern bool LocalPlayerHasMap;
extern bool Net2GameStarted;

wchar_t * __fastcall Narrow_To_Wide(char const * text);
void __fastcall Load_Lobby_Options(HWND dialog, SessionOptionsClass * options);
void __fastcall Set_Slot_Starts(HWND dialog);
void Update_Team_Controls(void);
void __fastcall Update_Slot_Controls(HWND dialog, int slot, bool enable);
void __fastcall Change_Scenario_Slots(HWND dialog, int sel, int scenario);
void __fastcall Refresh_Slot_Images(HWND dialog);
void __fastcall Set_Game_Mode_Item_Text(HWND dialog, MultiplayerGameMode * mode);
void __fastcall Set_Skirmish_Dialog_Text(HWND dialog);
void __fastcall Load_Random_Map_Preview(HWND dialog);
int __fastcall RandomMapWaypointCount(int value);
void __fastcall Set_Start_Entry_Count(int count);
void __fastcall Clear_Observer_Slots(HWND dialog);
bool __fastcall Reset_AI_Slots(HWND dialog);
int __fastcall Scenario_Dialog(HWND window);
bool Play_Dialog_Move_Out(HWND dialog);
void __fastcall Save_Lobby_Options(HWND dialog, SessionOptionsClass * out);
void __fastcall Set_Slot_Node(HWND dialog, int id, NodeNameType * node, int mode);
bool Is_Host(void);
void Send_Slot_Names(void);
void Center_Window_Within_Window(HWND window);
extern Random2Class NonCriticalRandomNumber;
BOOL CALLBACK Options_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
extern int LobbyObserverSlot;
extern bool IsRandomMap;

static inline int Net2_Spot_Limit(int count)
{
	if (Session.MPGameMode && Session.MPGameMode->IsCooperative() && Scen->NumCoopHumanStartSpots <= count) {
		return(Scen->NumCoopHumanStartSpots);
	}
	return(count);
}

// FUNCTION: GAMEMD 0x005DE520
BOOL CALLBACK MPlayer_Host_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message != OD_SUBCLASSED) {
		Options_Dialog_Proc(window, message, wparam, lparam);
	}

	switch (message) {
	case WM_NCHITTEST: {
		HWND tip = GetDlgItem(window, IDC_TOOLTIP_TEXT);
		if (tip == NULL) {
			break;
		}
		POINT pt;
		pt.x = LOWORD(lparam);
		pt.y = HIWORD(lparam);
		RECT rect;
		GetWindowRect(window, &rect);
		pt.x -= rect.left;
		pt.y -= rect.top;
		wchar_t const * text = L"";
		HWND child = ChildWindowFromPointEx(window, pt, CWP_SKIPINVISIBLE);
		if (child) {
			char const * label = OwnerDraw::GetTooltipStringLabel(window, child);
			if (label) {
				text = StringTable::LoadString(label, NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0xb29);
			}
		}
		SendMessage(tip, OD_SETTEXTW, 0, (LPARAM)text);
		break;
	}

	case WM_DRAWITEM:
		OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
		return(TRUE);

	case WM_PAINT:
		OwnerDraw::Draw_Dialog_Back(window);
		Draw_Preview_Start_Points(window);
		if (Progress.Has_Dialog()) {
			Progress.Display_Progress();
		}
		Slide_Pending_Dialog(window);
		ValidateRect(window, NULL);
		break;

	case WM_DESTROY:
		if (Progress.Has_Dialog()) {
			Progress.Clear_Dialog();
		}
		break;

	case WM_COMMAND:
		switch (LOWORD(wparam)) {
		case IDCANCEL:
			if (Net2GameStarted) {
				break;
			}
			if (MultiplayerMapPreview) {
				delete MultiplayerMapPreview;
				MultiplayerMapPreview = NULL;
			}
			Save_Lobby_Options(window, &Session.LAN);
			_netresponse = IDCANCEL;
			break;

		case IDC_PLAYER1: case IDC_PLAYER2: case IDC_PLAYER3: case IDC_PLAYER4: case IDC_PLAYER5: case IDC_PLAYER6: case IDC_PLAYER7: case IDC_PLAYER8:
			if (HIWORD(wparam) != CBN_SELCHANGE) {
				break;
			}
			if (Net2GameStarted) {
				break;
			}
			if (Is_Host()) {
				NodeNameType * node = Combo_Selected_Data(window, LOWORD(wparam), -1);
				Set_Slot_Node(window, LOWORD(wparam), node, SLOT_NOTIFY_ALL);
			}
			break;

		case IDC_INPUT:
			Limit_Name_Text((HWND)lparam);
			if (HIWORD(wparam) == EN_MAXTEXT) {
				Send_Chat_Message(window, ColorMe, ColorUser);
			}
			break;

		case IDC_GO:
			EnableWindow(GetDlgItem(window, IDC_GO), FALSE);
			Net2GameStarted = true;
			Save_Lobby_Options(window, &Session.LAN);
			_netresponse = IDC_GO;
			break;

		case IDC_SIDE2: case IDC_SIDE3: case IDC_SIDE5:
		case IDC_SIDE4: case IDC_SIDE6: case IDC_SIDE7: case IDC_SIDE8:
		case IDC_SIDE1:
			if (HIWORD(wparam) == CBN_SELCHANGE && !Net2GameStarted) {
				Set_Slot_Country(window, LOWORD(wparam));
				PumpGameopts(true, false);
				_Net2DisplayUsers(false);
			}
			break;

		case IDC_COLOR2: case IDC_COLOR3: case IDC_COLOR4: case IDC_COLOR5: case IDC_COLOR6: case IDC_COLOR7: case IDC_COLOR8:
		case IDC_COLOR1:
			if (HIWORD(wparam) == CBN_SELCHANGE && !Net2GameStarted) {
				Set_Slot_Color(window, LOWORD(wparam));
				PumpGameopts(true, false);
				_Net2DisplayUsers(false);
			}
			break;

		case IDC_MULTIMAP: {
			if (Net2GameStarted) {
				break;
			}
			int scenario = Session.Options.ScenarioIndex;
			bool wasfirst = (Session.MPGameMode == NULL) || Session.MPGameMode->AreAIPlayersAllowed();
			bool wassecond = (Session.MPGameMode == NULL) || Session.MPGameMode->AreObserversAllowed();
			Play_Dialog_Move_Out(window);
			ShowWindow(window, SW_HIDE);
			IsRandomMap = false;
			if (Scenario_Dialog(MainWindow) == 2) {
				Session.Options.ScenarioIndex = scenario;
				Set_Scenario_Info_From_Index(scenario);
				Update_Network_Dialog_Preview(window);
				IsRandomMap = true;
				ShowWindow(window, SW_SHOW);
				Load_Random_Map_Preview(window);
				PumpGameopts(true, false);
				InvalidateRect(window, NULL, FALSE);
				break;
			}
			if (!Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex)) {
				Session.Options.ScenarioIndex = scenario;
			} else {
				Change_Scenario_Slots(window, scenario, Session.Options.ScenarioIndex);
			}
			IsRandomMap = true;
			ShowWindow(window, SW_SHOW);
			Set_Skirmish_Dialog_Text(window);
			Load_Random_Map_Preview(window);
			Set_Start_Entry_Count(Net2_Spot_Limit(RandomMapWaypointCount(Session.Options.ScenarioIndex)));
			Fill_Start_Combos(window);
			Fill_Team_Combos(window);
			Set_Slot_Starts(window);
			Update_Team_Controls();
			Reset_Slot_Teams(-1);
			bool isfirst = (Session.MPGameMode == NULL) || Session.MPGameMode->AreAIPlayersAllowed();
			bool issecond = (Session.MPGameMode == NULL) || Session.MPGameMode->AreObserversAllowed();
			if (wassecond && !issecond) {
				Clear_Observer_Slots(window);
			}
			if (wasfirst && !isfirst && Reset_AI_Slots(window)) {
				Session.Options.AIPlayers = 0;
				Send_Slot_Names();
				_Net2DisplayUsers(false);
				PumpGameopts(true, false);
				break;
			}
			_Net2DisplayUsers(true);
			break;
		}

		case IDC_START1: case IDC_START2: case IDC_START3: case IDC_START4: case IDC_START5: case IDC_START6:
		case IDC_START7: case IDC_START8:
			if (HIWORD(wparam) == CBN_SELCHANGE && !Net2GameStarted) {
				Set_Slot_Start(window, LOWORD(wparam));
				PumpGameopts(true, false);
				_Net2DisplayUsers(false);
			}
			break;

		case IDC_TEAM1: case IDC_TEAM2: case IDC_TEAM3: case IDC_TEAM4: case IDC_TEAM5: case IDC_TEAM6: case IDC_TEAM7: case IDC_TEAM8:
			if (HIWORD(wparam) == CBN_SELCHANGE && !Net2GameStarted) {
				Set_Slot_Team(window, LOWORD(wparam));
				PumpGameopts(true, false);
				_Net2DisplayUsers(false);
			}
			break;
		}
		break;

	case OD_SUBCLASSED: {
		VerNum.Init_Clipping();
		srand(NonCriticalRandomNumber(1, 0x7fff));
		Seed = rand();
		Center_Window_Within_Window(window);
		Fill_Side_Combos(window);
		Init_Color_Entries();
		Fill_Color_Combos(window);
		Select_Player_Side(window, Session.LocalSlot);
		Select_Player_Color(window, Session.LocalSlot);
		Init_Start_Entries();
		for (int i = 0; i < ARRAY_SIZE(Session.Options.AISlots.Starts); i++) {
			Session.Options.AISlots.Starts[i] = LOBBY_RANDOM;
		}
		Init_Team_Entries();
		for (int j = 0; j < ARRAY_SIZE(Session.Options.AISlots.Allies); j++) {
			Session.Options.AISlots.Allies[j] = LOBBY_RANDOM;
		}
		Load_Lobby_Options(window, &Session.LAN);
		Fill_Team_Combos(window);
		Reset_Slot_Teams(-1);
		_Net2DisplayUsers(false);
		if (Session.MPGameMode && !Session.MPGameMode->AreObserversAllowed()) {
			LobbyObserverSlot = -1;
			Game::ObserverMode = 0;
			Update_Observer_Buttons(NULL);
			Session.Slots[0]->Slot.ModeTeamIndex = 0;
			Session.Slots[0]->Set_Country(Session.MPGameMode->DefaultCountry());
			Session.Slots[0]->Set_Color(LOBBY_RANDOM);
			Session.Slots[0]->Set_Start(LOBBY_RANDOM);
			Session.Slots[0]->Set_Team(LOBBY_RANDOM);
			Fill_Color_Combos(window);
		}
		Update_Slot_Controls(window, 0, true);
		Change_Scenario_Slots(window, -1, Session.Options.ScenarioIndex);
		if (LobbyObserverSlot == 0 && Session.MPGameMode && Session.MPGameMode->AreObserversAllowed()) {
			Session.Slots[0]->Set_Country(LOBBY_OBSERVER);
			Session.Slots[0]->Slot.ModeTeamIndex = MODE_TEAM_OBSERVER;
		}
		Refresh_Slot_Images(window);
		Set_Game_Mode_Item_Text(window, Session.MPGameMode);
		Set_Skirmish_Dialog_Text(window);
		Load_Random_Map_Preview(window);
		Set_Start_Entry_Count(Net2_Spot_Limit(RandomMapWaypointCount(Session.Options.ScenarioIndex)));
		Fill_Start_Combos(window);
		Options_Dialog_Proc(window, OD_SUBCLASSED, wparam, lparam);
		Net2DisplayGameList();
		break;
	}

	case WM_HSCROLL:
	case WM_VSCROLL:
		if (lparam == (LPARAM)GetDlgItem(window, IDC_CAMPAIGN_DIFFICULTY)) {
			if (Net2GameStarted) {
				break;
			}
			Options.CampDifficulty = SendDlgItemMessage(window, IDC_CAMPAIGN_DIFFICULTY, TBM_GETPOS, 0, 0);
		}
		if (Net2GameStarted) {
			break;
		}
		Session.Options.GameSpeed = 6 - SendDlgItemMessage(window, IDC_GAME_SPEED_SLIDER, TBM_GETPOS, 0, 0);
		Session.Options.Credits = SendDlgItemMessage(window, IDC_CREDITS, TBM_GETPOS, 0, 0);
		Session.Options.UnitCount = SendDlgItemMessage(window, IDC_UNITCOUNT, TBM_GETPOS, 0, 0);
		break;

	case OD_GETTIPTEXT: {
		HWND item = GetDlgItem(window, wparam);
		SendMessage(item, OD_GETTEXTW, 0x7f, lparam);
		return(0);
	}

	default:
		return(0);

	case OD_MOVEINDONE:
		Start_Text_Reveals(window);
		break;

	case OD_GETITEMTIPTEXT: {
		TooltipRequest * request = (TooltipRequest *)lparam;
		request->Text = (wchar_t const *)NULL;
		if (request->Window && request->Index != -1) {
			int id = GetDlgCtrlID(request->Window);
			if (Control_Slot(id) == -1) {
				if (Side_Combo_Player(id) == -1) {
					if (Color_Combo_Player(id) != -1) {
						request->Text = Color_Name(Color_Combo_Data(window, id, request->Index));
					}
				} else {
					int side = Side_Combo_Data(window, id, request->Index);
					if (side != -1) {
						request->Text = Side_Name(side);
					}
				}
			} else {
				request->Text = Entry_Type_Name(Combo_Selected_Data(window, id, request->Index));
			}
		}
	}

	case WM_ERASEBKGND:
		return(TRUE);
	}

	return(0);
}

// FUNCTION: GAMEMD 0x005DF180
BOOL CALLBACK Options_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (!Net2GameStarted) {
		switch (message) {
		case WM_COMMAND:
			switch (LOWORD(wparam)) {
			case IDC_SHORT_GAME:
				Session.Options.ShortGame = false;
				if (SendDlgItemMessage(window, IDC_SHORT_GAME, BM_GETCHECK, 0, 0) == BST_CHECKED) {
					Session.Options.ShortGame = true;
					if (!Session.Options.Bases) {
						Session.Options.Bases = true;
						SendDlgItemMessage(window, IDC_BASES, BM_SETCHECK, 1, 0);
					}
				}
				break;

			case IDC_CRATES:
				Session.Options.Goodies = false;
				if (SendDlgItemMessage(window, IDC_CRATES, BM_GETCHECK, 0, 0) == BST_CHECKED) {
					Session.Options.Goodies = true;
				}
				break;

			case IDC_REDEPLOY_MCV:
				Session.Options.MCVRedeploy = false;
				if (SendDlgItemMessage(window, IDC_REDEPLOY_MCV, BM_GETCHECK, 0, 0) == BST_CHECKED) {
					Session.Options.MCVRedeploy = true;
				}
				break;

			case IDC_BRIDGE_DESTROY:
				Session.Options.BridgeDestruction = false;
				if (SendDlgItemMessage(window, IDC_BRIDGE_DESTROY, BM_GETCHECK, 0, 0) == BST_CHECKED) {
					Session.Options.BridgeDestruction = true;
				}
				break;

			case IDC_BUILD_OFF_ALLY:
				Session.Options.BuildOffAlly = false;
				if (SendDlgItemMessage(window, IDC_BUILD_OFF_ALLY, BM_GETCHECK, 0, 0) == BST_CHECKED) {
					Session.Options.BuildOffAlly = true;
				}
				break;

			case IDC_SUPER_WEAPONS:
				Session.Options.SWAllowed = false;
				if (SendDlgItemMessage(window, IDC_SUPER_WEAPONS, BM_GETCHECK, 0, 0) == BST_CHECKED) {
					Session.Options.SWAllowed = true;
				}
				break;
			}
			break;

		case WM_HSCROLL:
			if (GetDlgItem(window, IDC_GAME_SPEED_SLIDER) == (HWND)lparam) {
				Session.Options.GameSpeed = 6 - SendDlgItemMessage(window, IDC_GAME_SPEED_SLIDER, TBM_GETPOS, 0, 0);
			}
			if (GetDlgItem(window, IDC_CREDITS) == (HWND)lparam) {
				Session.Options.Credits = SendDlgItemMessage(window, IDC_CREDITS, TBM_GETPOS, 0, 0);
			}
			if (GetDlgItem(window, IDC_UNITCOUNT) == (HWND)lparam) {
				Session.Options.UnitCount = SendDlgItemMessage(window, IDC_UNITCOUNT, TBM_GETPOS, 0, 0);
			}
			break;

		case OD_SUBCLASSED:
			DisplayGameopts(window, 1);
			break;
		}
	}

	return(FALSE);
}

// FUNCTION: GAMEMD 0x005DF410
int __fastcall Request_To_Join(int index, char observer)
{
	if (index < 1) {
		PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_MUST_SELECT_GAME", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0xe80));
		VocClass::PlayGlobal(Rule->SystemError, 1.0f, AUDIO_PAN_CENTER);
		return(false);
	}
	if (Session.Games.Count() <= 1 || index > Session.Games.Count()) {
		PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_NOTHING_TO_JOIN", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0xe87));
		VocClass::PlayGlobal(Rule->SystemError, 1.0f, AUDIO_PAN_CENTER);
		return(false);
	}

	if (strlen(Session.Handle) == 0) {
		PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_NAME_ERROR", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0xe8f));
		VocClass::PlayGlobal(Rule->SystemError, 1.0f, AUDIO_PAN_CENTER);
		return(false);
	}

	if (strcmp(Session.Handle, Wide_To_Narrow(OpenText)) == 0 ||
		strcmp(Session.Handle, Wide_To_Narrow(ClosedText)) == 0 ||
		strcmp(Session.Handle, Wide_To_Narrow(EasyAIText)) == 0 ||
		strcmp(Session.Handle, Wide_To_Narrow(MediumAIText)) == 0 ||
		strcmp(Session.Handle, Wide_To_Narrow(HardAIText)) == 0 ||
		strcmp(Session.Handle, Wide_To_Narrow(WaitingText)) == 0 ||
		strcmp(Session.Handle, Wide_To_Narrow(ObserverText)) == 0 ||
		Is_Slot_Tag(Session.Handle)) {
		PMessagePrintf(ColorSystem, StringTable::LoadString("ERROR:NameIsReservedWord", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0xe9e));
		VocClass::PlayGlobal(Rule->SystemError, 1.0f, AUDIO_PAN_CENTER);
		return(false);
	}

	if (!Session.Games[index]->Game.IsOpen) {
		PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_GAME_IS_CLOSED", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0xea6));
		VocClass::PlayGlobal(Rule->SystemError, 1.0f, AUDIO_PAN_CENTER);
		return(false);
	}

	GlobalPacketType packet;
	memset(&packet, 0, sizeof(GlobalPacketType));
	packet.Command = NET_QUERY_JOIN;
	strcpy(packet.Name, Session.Handle);
	strcpy(packet.Serial, SerialNumber);
	packet.PlayerInfo.House = Session.Chosen_House();
	packet.PlayerInfo.Color = Session.Chosen_Color();
	packet.PlayerInfo.MinVersion = VerNum.Min_Version();
	packet.PlayerInfo.MaxVersion = VerNum.Max_Version();
	packet.PlayerInfo.CheatCheck = RulesID;
	packet.PlayerInfo.ArtCheatCheck = ArtID;
	packet.PlayerInfo.AICheatCheck = AIID;
	packet.PlayerInfo.BuildNumber = Channel_Version();
	packet.PlayerInfo.Flag = (unsigned char)observer;

	Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 1, &(Session.Games[index]->Address));

	JoinTimeout = 10 * TIMER_SECOND;
	return(true);
}

// FUNCTION: GAMEMD 0x005DF8C0
void __fastcall Unjoin_Game(int game_index)
{
	int i;
	GlobalPacketType packet;

	memset(&packet, 0, sizeof(GlobalPacketType));
	packet.Command = NET_SIGN_OFF;
	strcpy(packet.Name, Session.Handle);

	for (i = 1; i < Session.Players.Count(); i++) {
		Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &(Session.Players[i]->Address));
		Call_Back();
	}

	if (JoinState == JOIN_WAIT_CONFIRM || JoinState == JOIN_CONFIRMED) {
		if (!Session.Games[game_index]->Address.Is_Broadcast()) {
			Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &(Session.Games[game_index]->Address));
		}
	}

	Ipx.Send_Global_Message(&packet, sizeof(packet), 0, NULL);

	Clear_Slot_Lists();
	Fill_Slots();
	Clear_Vector(&Session.Players);

	Session.GameName[0] = 0;
}

// FUNCTION: GAMEMD 0x005DF9E0
void Send_Join_Queries(int gamenow, int playernow, int chatnow, int init)
{
	GlobalPacketType packet;

	enum {
		GAME_QUERY_TIME = 2 * TIMER_SECOND,
		PLAYER_QUERY_TIME = 35,
		CHAT_ANNOUNCE_TIME = 83,
	};
	static CDTimerClass<SystemTimerClass> game_timer;
	static CDTimerClass<SystemTimerClass> player_timer;
	static CDTimerClass<SystemTimerClass> chat_timer;

	if (init) {
		game_timer = GAME_QUERY_TIME;
		player_timer = PLAYER_QUERY_TIME;
		chat_timer = CHAT_ANNOUNCE_TIME;
	}

	if (!game_timer || gamenow) {
		game_timer = GAME_QUERY_TIME;
		if ((WS_Top_Window_ID() != IDD_MPLAYER_HOST) || gamenow) {
			memset (&packet, 0, sizeof(GlobalPacketType));

			packet.Command = NET_QUERY_GAME;

			strcpy (packet.Name, Session.Handle);

			Ipx.Send_Global_Message (&packet,
				sizeof(GlobalPacketType), 0, NULL);

			if (Session.IsBridge) {
				Ipx.Send_Global_Message (&packet,
					sizeof(GlobalPacketType), 0, &Session.BridgeNet);
			}
		}
	}

	if ( ((CurGame > 0) && (CurGame < Session.Games.Count()) &&
		!player_timer) || playernow) {
		player_timer = PLAYER_QUERY_TIME;

		memset (&packet, 0, sizeof(GlobalPacketType));

		packet.Command = NET_QUERY_PLAYER;
		strcpy (packet.Name, Wide_To_Narrow(Session.Games[CurGame]->Name));

		Ipx.Send_Global_Message (&packet,
			sizeof(GlobalPacketType), 0, NULL);

		if (Session.IsBridge) {
			Ipx.Send_Global_Message (&packet,
				sizeof(GlobalPacketType), 0, &Session.BridgeNet);
		}
	}

	if ((!chat_timer && JoinState<JOIN_CONFIRMED) || chatnow) {
		chat_timer = CHAT_ANNOUNCE_TIME;

		memset (&packet, 0, sizeof(GlobalPacketType));

		packet.Command = NET_CHAT_ANNOUNCE;
		strcpy (packet.Name, Session.Handle);
		packet.Chat.ID = Session.UniqueID;
		packet.Chat.Color = Session.PrefColor;

		Ipx.Send_Global_Message (&packet,
			sizeof(GlobalPacketType), 0, NULL);

		if (Session.IsBridge) {
			Ipx.Send_Global_Message (&packet,
				sizeof(GlobalPacketType), 0, &Session.BridgeNet);
		}
	}
}

// SYNTHETIC: GAMEMD 0x005DFDD0 SYMBOL
// _$E131
// SYNTHETIC: GAMEMD 0x005DFDE0 SYMBOL
// _$E130
// SYNTHETIC: GAMEMD 0x005DFDF0 SYMBOL
// _$E129
extern int LobbyObserverSlot;

// FUNCTION: GAMEMD 0x005DFE00
bool Process_Global_Packet(GlobalPacketType * packet, IPXAddressClass * address)
{
	GlobalPacketType mypacket;

	if (packet->Command == NET_QUERY_GAME && Session.NetStealth == 0) {
		if (wcslen(Session.GameName) > 0 &&
			(!Session.NetOpen || !stricmp(Session.Handle, Wide_To_Narrow(Session.GameName)))) {
			if (stricmp(Session.Handle, Wide_To_Narrow(Session.GameName)) == 0 || ScenarioActive) {
				memset(&mypacket, 0, sizeof(GlobalPacketType));

				mypacket.Command = NET_ANSWER_GAME;
				strcpy(mypacket.Name, Wide_To_Narrow(Session.GameName));
				mypacket.GameInfo.IsOpen = Session.NetOpen;

				Ipx.Send_Global_Message(&mypacket, sizeof(GlobalPacketType), 1, address, 0, 0);
			} else {
				return true;
			}
		}
		return true;
	} else if (packet->Command == NET_QUERY_PLAYER &&
		!stricmp(packet->Name, Wide_To_Narrow(Session.GameName)) &&
		wcslen(Session.GameName) > 0 && Session.NetStealth == false && JoinState >= JOIN_CONFIRMED) {
		memset(&mypacket, 0, sizeof(GlobalPacketType));

		mypacket.Command = NET_ANSWER_PLAYER;
		strcpy(mypacket.Name, Session.Handle);
		strcpy(mypacket.Serial, SerialNumber);
		mypacket.PlayerInfo.House = Session.Chosen_House();
		mypacket.PlayerInfo.Color = Session.Chosen_Color();
		mypacket.PlayerInfo.NameCRC = Compute_Name_CRC_W(Session.GameName);
		mypacket.PlayerInfo.Slot = Session.LocalSlot;
		mypacket.PlayerInfo.Flag = Session.LocalSlot == LobbyObserverSlot;

		if (Session.Players.Count() == 0) {
			return true;
		}
		if (Session.Players[0]->Slot.ModeTeamIndex != MODE_TEAM_OBSERVER) {
			mypacket.PlayerInfo.Flag = 0;
		}

		Ipx.Send_Global_Message(&mypacket, sizeof(GlobalPacketType), 1, address, 0, 0);

		if (!stricmp(packet->Name, Wide_To_Narrow(Session.Players[0]->Name))) {
			PumpGameopts(true, true);
			if (Session.MPGameMode) {
				Session.MPGameMode->SendCampaignOptions();
			}
		}
		return true;
	}
	return false;
}

void Clear_Accept_States(void);
void __fastcall Set_Slot_Names(wchar_t * list);
void Handle_Start_Reminder(void);
void __fastcall Release_Slot_By_Address(IPXAddressClass * address);
bool Slots_Filled(void);
bool No_Observer_Slot(void);
bool __fastcall Is_Color_Taken(int id);
int __fastcall Assign_Slot(NodeNameType * node);
void Refresh_Selected_Mode(void);
bool __fastcall Is_Start_Taken(int id);
void __fastcall Set_Slot(int slot, NodeNameType * name);
void __fastcall Send_Preview_To_Guests(MapPreviewClass * preview);

// FUNCTION: GAMEMD 0x005E00B0
static void Get_Join_Responses(void)
{
	int i;
	NodeNameType * who;
	int found;
	int why;
	wchar_t txt[80];
	bool display_users = false;
	bool display_games = false;
	HWND dialog;
	int resend;
	unsigned int version;

	while (_netresponse == 0) {
		Call_Back();
		if (!Ipx.Get_Global_Message(&Session.GPacket, &Session.GPacketlen, &Session.GAddress, &Session.GProductID)) {
			break;
		}

		if (Session.GProductID != IPXGlobalConnClass::COMMAND_AND_CONQUER4) {
			continue;
		}

		if (Process_Global_Packet(&Session.GPacket, &Session.GAddress)) {
			continue;
		}

		if (Session.GPacket.Command == NET_PREVIEW_MODE) {
			if (WS_Top_Window_ID() == IDD_MPLAYER_GUEST) {
				Receive_Random_Map_Preview();
			}
			continue;
		}

		if (Session.GPacket.Command == NET_REQ_PREVIEW) {
			if (WS_Top_Window_ID() == IDD_MPLAYER_HOST) {
				Clear_Accept_States();
				display_users = true;
				Send_Preview_To_Guests(MultiplayerMapPreview);
			}
			continue;
		}

		if (Session.GPacket.Command == NET_ANSWER_GAME) {
			found = 0;
			for (i = 1; i < Session.Games.Count(); i++) {
				if (!stricmp(Wide_To_Narrow(Session.Games[i]->Name), Session.GPacket.Name)) {
					found = 1;

					Session.Games[i]->Game.LastTime = TickCount;
					if (Session.Games[i]->Game.IsOpen != Session.GPacket.GameInfo.IsOpen) {
						display_games = true;
						Session.Games[i]->Game.IsOpen = Session.GPacket.GameInfo.IsOpen;

						if (Session.Games[i]->Game.IsOpen) {
							Session.Games[i]->Address = Session.GAddress;
						}

						if (JoinState < JOIN_CONFIRMED) {
							if (Session.Games[i]->Game.IsOpen) {
								swprintf(txt, StringTable::LoadString("TXT_S_FORMED_NEW_GAME", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x108a), Narrow_To_Wide(Session.GPacket.Name));
								VocClass::PlayGlobal(Rule->GameForming, 1.0f, AUDIO_PAN_CENTER);
							} else {
								swprintf(txt, StringTable::LoadString("TXT_GAME_NOW_IN_PROGRESS", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x108f), Narrow_To_Wide(Session.GPacket.Name));
								VocClass::PlayGlobal(Rule->GameClosed, 1.0f, AUDIO_PAN_CENTER);
							}
							PMessagePrintf(ColorSystem, txt);
						}
					}
					break;
				}
			}

			if (found == 0) {
				who = new NodeNameType;
				wcscpy(who->Name, Narrow_To_Wide(Session.GPacket.Name));
				who->Address = Session.GAddress;
				who->Game.IsOpen = Session.GPacket.GameInfo.IsOpen;
				who->Game.LastTime = TickCount;
				Session.Games.Add(who);

				for (i = 1; i < Session.Chat.Count(); i++) {
					if (Session.Chat[i]->Address == Session.GAddress) {
						delete Session.Chat[i];
						Session.Chat.Delete(Session.Chat[i]);
						break;
					}
				}

				if (Session.GPacket.GameInfo.IsOpen && JoinState < JOIN_CONFIRMED) {
					swprintf(txt, StringTable::LoadString("TXT_S_FORMED_NEW_GAME", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x10b8), Narrow_To_Wide(Session.GPacket.Name));
					PMessagePrintf(ColorSystem, txt);
					VocClass::PlayGlobal(Rule->GameForming, 1.0f, AUDIO_PAN_CENTER);
				}

				display_users = true;
				display_games = true;
			}
			continue;
		}

		if (Session.GPacket.Command == NET_ANSWER_PLAYER) {
			found = 0;
			for (i = 0; i < Session.Players.Count(); i++) {
				if (Session.Players[i]->Address == Session.GAddress) {
					found = 1;
					break;
				}
			}

			if (Session.Games.Count() && Session.GPacket.PlayerInfo.NameCRC != Compute_Name_CRC_W(Session.GameName)) {
				found = 1;
			}

			if (!stricmp(Session.Handle, Session.GPacket.Name)) {
				found = 1;
			}

			if (found == 0) {
				who = new NodeNameType;
				memset(who, 0, sizeof(*who));
				wcscpy(who->Name, Narrow_To_Wide(Session.GPacket.Name));
				strcpy(who->Player.Serial, Session.GPacket.Serial);
				who->Address = Session.GAddress;
				who->Set_Country(Session.GPacket.PlayerInfo.House);
				who->Set_Color(Session.GPacket.PlayerInfo.Color);
				who->Set_Start(LOBBY_RANDOM);
				who->Set_Team(LOBBY_RANDOM);
				if (Session.GPacket.PlayerInfo.Flag) {
					who->Slot.ModeTeamIndex = MODE_TEAM_OBSERVER;
				}
				Session.Players.Add(who);
				Set_Slot(Session.GPacket.PlayerInfo.Slot, who);

				for (i = 1; i < Session.Chat.Count(); i++) {
					if (Session.Chat[i]->Address == Session.GAddress) {
						delete Session.Chat[i];
						Session.Chat.Delete(Session.Chat[i]);
						break;
					}
				}

				Clear_Accept_States();
				dialog = WS_Find_Dialog(IDD_MPLAYER_GUEST);
				Enable_Player_Combos(dialog, true);
				DebugString("New Player");
				display_users = true;

				if (JoinState >= JOIN_CONFIRMED) {
					VocClass::PlayGlobal(Rule->PlayerJoined, 1.0f, AUDIO_PAN_CENTER);
				}
			}
			continue;
		}

		if (Session.GPacket.Command == NET_SLOT_NAMES) {
			if (!Is_Host()) {
				Set_Slot_Names((wchar_t *)Session.GPacket.Options.Buf);
				display_users = true;
			}
			continue;
		}

		if (Session.GPacket.Command == NET_START_REMINDER) {
			if (!Is_Host()) {
				Handle_Start_Reminder();
			}
			continue;
		}

		if (Session.GPacket.Command == NET_CONFIRM_JOIN) {
			if (JoinState != JOIN_CONFIRMED) {
				wcscpy(Session.GameName, Narrow_To_Wide(Session.GPacket.Name));
				Session.Set_Side(Session.GPacket.PlayerInfo.House, false);
				Session.Set_Color(Session.GPacket.PlayerInfo.Color, false);
				JoinState = JOIN_CONFIRMED;
				Session.HostAddress = Session.GAddress;

				Clear_Vector(&Session.Players);

				who = new NodeNameType;
				memset(who, 0, sizeof(*who));
				wcscpy(who->Name, Narrow_To_Wide(Session.Handle));
				who->Set_Country(Session.Chosen_House());
				who->Set_Color(Session.Chosen_Color());
				who->Set_Start(LOBBY_RANDOM);
				who->Set_Team(LOBBY_RANDOM);
				LobbyObserverSlot = Session.GPacket.PlayerInfo.Flag;
				if (Session.GPacket.PlayerInfo.Slot == LobbyObserverSlot && Session.GPacket.PlayerInfo.House == LOBBY_OBSERVER) {
					who->Slot.ModeTeamIndex = MODE_TEAM_OBSERVER;
				}
				Session.Players.Add(who);

				Net2IsGameListActive = false;
				WS_Destroy_Dialog(NULL, 0);
				_netresponse = 0;
				Clear_Slot_Lists();
				Reset_Slots();
				Seat_First_Player(Session.GPacket.PlayerInfo.Slot);
				Load_Coop_Game_Setup_Art();
				dialog = WS_Create_Dialog(ProgramInstance, IDD_MPLAYER_GUEST, MainWindow, MPlayer_Guest_Dialog_Proc, FALSE);
				OwnerDraw::Show_Dialog(dialog, IDD_MPLAYER_GUEST);
				ShowWindow(dialog, SW_SHOWNORMAL);
				display_users = true;

				Send_Join_Queries(1, 1, 1, 0);
			}
			continue;
		}

		if (Session.GPacket.Command == NET_REJECT_JOIN) {
			why = REJECT_DUPLICATE_NAME;
			if (JoinState == JOIN_CONFIRMED) {
				GlobalPacketType packet;

				memset(&packet, 0, sizeof(GlobalPacketType));
				packet.Command = NET_SIGN_OFF;
				strcpy(packet.Name, Session.Handle);

				for (i = 1; i < Session.Players.Count(); i++) {
					Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 1, &(Session.Players[i]->Address));
					Call_Back();
				}

				Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 0, NULL);
				if (Session.IsBridge) {
					Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 0, &Session.BridgeNet);
				}

				while (Ipx.Global_Num_Send() > 0 && Ipx.Service() != 0) {
					Call_Back();
				}

				Session.GameName[0] = 0;

				Clear_Slot_Lists();
				Fill_Slots();
				Clear_Vector(&Session.Players);
				Clear_Vector(&Session.Chat);
				CurGame = 0;
				Net2IsGameListActive = true;
				JoinState = JOIN_REJECTED;
				why = REJECT_BY_OWNER;
				display_users = true;
			} else if (JoinState == JOIN_WAIT_CONFIRM) {
				why = Session.GPacket.Reject.Why;
				JoinState = JOIN_REJECTED;
			}
			if (JoinState == JOIN_REJECTED) {
				PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_REQUEST_DENIED", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x11bc));
				VocClass::PlayGlobal(Rule->SystemError, 1.0f, AUDIO_PAN_CENTER);

				wchar_t const * item = NULL;
				if (why == REJECT_DUPLICATE_NAME) {
					item = StringTable::LoadString("TXT_NAME_MUSTBE_UNIQUE", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x11c2);
				} else if (why == REJECT_GAME_FULL) {
					if (!Game::ObserverMode) {
						item = StringTable::LoadString("TXT_GAME_FULL", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x11c4);
					} else {
						item = StringTable::LoadString("TXT_OBSERVER_FULL", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x11c6);
					}
				} else if (why == REJECT_VERSION_TOO_OLD) {
					item = StringTable::LoadString("TXT_YOURGAME_OUTDATED", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x11c8);
				} else if (why == REJECT_VERSION_TOO_NEW) {
					item = StringTable::LoadString("TXT_DESTGAME_OUTDATED", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x11ca);
				} else if (why == REJECT_MISMATCH) {
					item = StringTable::LoadString("TXT_MISMATCH", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x11cc);
				} else if (why == REJECT_DISBANDED) {
					item = StringTable::LoadString("TXT_GAME_CANCELLED", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x11ce);
				} else if (why == REJECT_DUPLICATE_SERIAL) {
					item = StringTable::LoadString("TXT_SERIAL_DUP", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x11d0);
				}
				if (item) {
					ODMessageBox(item, 0, Net2Callback, 0);
				}
				if (WS_Top_Window_ID() == IDD_MPLAYER_GAME_LIST) {
					HWND top = WS_Top_Window();
					if (top) {
						EnableWindow(top, TRUE);
						HWND name = GetDlgItem(top, IDC_YOURNAME);
						if (name) {
							EnableWindow(name, TRUE);
						}
					}
				} else {
					_netresponse = IDCANCEL;
				}
				Send_Join_Queries(0, 0, 1, 0);
			}
			continue;
		}

		if (Session.GPacket.Command == NET_PUB_GAMEOPT) {
			for (i = 0; i < Session.Players.Count(); i++) {
				if (!stricmp(Wide_To_Narrow(Session.Players[i]->Name), Session.GPacket.Name)) {
					if (i != -1 && !Net2GameStarted) {
						DecodePubGameopt(Session.GPacket.Options.Buf, Session.GPacket.Name);
					}
					break;
				}
			}
			continue;
		}

		if (Session.GPacket.Command == NET_PRIV_GAMEOPT) {
			char * opts = strdup(Session.GPacket.Message.Buf);
			for (i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
				char * name = Wide_To_Narrow(Session.Slots[i]->Name);
				if (!stricmp(name, Session.GPacket.Name)) {
					if (i != -1 && !Net2GameStarted) {
						char * tok;

						tok = strtok(opts, ",");
						int country = 0;
						if (tok) {
							country = atol(tok);
						}
						tok = strtok(NULL, ",");
						int color = 0;
						if (tok) {
							color = atol(tok);
						}
						tok = strtok(NULL, ",");
						int start = 0;
						if (tok) {
							start = atol(tok);
						}
						tok = strtok(NULL, ",");
						int team = 0;
						if (tok) {
							team = atol(tok);
						}

						dialog = WS_Find_Dialog(IDD_MPLAYER_HOST);
						if (!dialog) {
							dialog = WS_Find_Dialog(IDD_MPLAYER_GUEST);
						}

						bool country_changed = Session.Slots[i]->Get_Country() != country;
						if (country_changed) {
							Session.Slots[i]->Set_Country(country);
						}
						bool color_changed = Session.Slots[i]->Get_Color() != color;
						if (color_changed) {
							if (Session.Is_Color_Used(color)) {
								color = LOBBY_RANDOM;
							}
							Session.Slots[i]->Set_Color(color);
						}
						bool start_changed = Session.Slots[i]->Get_Start() != start;
						if (start_changed) {
							if (Is_Start_Taken(start)) {
								start = LOBBY_RANDOM;
							}
							Session.Slots[i]->Set_Start(start);
						}
						bool team_changed = Session.Slots[i]->Get_Team() != team;
						if (team_changed) {
							Session.Slots[i]->Set_Team(team);
						}
						if (country_changed || color_changed || start_changed || team_changed) {
							display_users = true;
							PumpGameopts(true, false);
						}
					}
					break;
				}
			}
			free(opts);
			continue;
		}

		if (Session.GPacket.Command == NET_SIGN_OFF) {
			for (i = 1; i < Session.Games.Count(); i++) {
				if (!stricmp(Wide_To_Narrow(Session.Games[i]->Name), Session.GPacket.Name) &&
					Session.Games[i]->Address == Session.GAddress) {
					if (i == CurGame) {
						Clear_Slot_Lists();
						Fill_Slots();
						Clear_Vector(&Session.Players);
						if (WS_Top_Window_ID() != IDD_MPLAYER_GAME_LIST && WS_Top_Window_ID() == IDD_MPLAYER_GUEST) {
							_netresponse = IDCANCEL;
						}
					}

					if (JoinState > JOIN_NOTHING && i == CurGame) {
						JoinState = JOIN_REJECTED;
					}

					delete Session.Games[i];
					Session.Games.Delete(Session.Games[i]);

					CurGame = i - 1;
					display_games = true;
					Send_Join_Queries(0, 1, 1, 0);
				}
			}

			bool player_removed = false;
			Release_Slot_By_Address(&Session.GAddress);

			for (i = 0; i < Session.Players.Count(); i++) {
				if (Session.Players[i]->Address == Session.GAddress) {
					delete Session.Players[i];
					Session.Players.Delete(Session.Players[i]);

					player_removed = true;

					if (JoinState >= JOIN_CONFIRMED) {
						VocClass::PlayGlobal(Rule->PlayerLeft, 1.0f, AUDIO_PAN_CENTER);
					}
				}
			}

			for (i = 1; i < Session.Chat.Count(); i++) {
				if (Session.Chat[i]->Address == Session.GAddress) {
					delete Session.Chat[i];
					Session.Chat.Delete(Session.Chat[i]);
				}
			}

			if (player_removed) {
				Clear_Accept_States();
				dialog = WS_Find_Dialog(IDD_MPLAYER_GUEST);
				Enable_Player_Combos(dialog, true);
				if (WS_Top_Window_ID() == IDD_CHOOSE_MAP) {
					HWND top = WS_Top_Window();
					int sel = SendDlgItemMessage(top, IDC_GAME_MODE_LIST, LB_GETCURSEL, 0, 0);
					if (sel != LB_ERR) {
						((MultiplayerGameMode *)SendDlgItemMessage(top, IDC_GAME_MODE_LIST, LB_GETITEMDATA, sel, 0))->OnPlayerLeft();
					}
				} else {
					Session.MPGameMode->OnPlayerLeft();
				}
			}

			display_users = true;
			continue;
		}

		else if (Session.GPacket.Command == NET_GO || Session.GPacket.Command == NET_LOADGAME) {
			if (JoinState == JOIN_CONFIRMED) {
				Session.MaxAhead = Session.GPacket.ResponseTime.OneWay;
				Session.HostAddress = Session.GAddress;
				Session.NumPlayers = Session.Players.Count();
				_netresponse = IDOK;
				if (Session.GPacket.Command == NET_GO) {
					JoinState = JOIN_GAME_START;
				} else if (Session.GPacket.Command == NET_LOADGAME) {
					JoinState = JOIN_GAME_START_LOAD;
				}
			}
			continue;
		}

		if (Session.GPacket.Command == NET_CHAT_ANNOUNCE) {
			found = 0;
			if (Session.GPacket.Chat.ID == Session.UniqueID) {
				continue;
			}
			for (i = 0; i < Session.Chat.Count(); i++) {
				if (Session.Chat[i]->Address == Session.GAddress) {
					wcscpy(Session.Chat[i]->Name, Narrow_To_Wide(Session.GPacket.Name));
					Session.Chat[i]->Chat.LastTime = TickCount;
					Session.Chat[i]->Chat.LastChance = 0;
					Session.Chat[i]->Chat.Color = Session.GPacket.Chat.Color;
					if (CurGame == 0) {
						display_users = true;
					}
					found = 1;
					break;
				}
			}
			if (!found) {
				who = new NodeNameType;
				wcscpy(who->Name, Narrow_To_Wide(Session.GPacket.Name));
				who->Address = Session.GAddress;
				who->Chat.LastTime = TickCount;
				who->Chat.LastChance = 0;
				who->Chat.Color = Session.GPacket.Chat.Color;
				Session.Chat.Add(who);
				if (CurGame == 0) {
					display_users = true;
				}
			}
			continue;
		}

		if (Session.GPacket.Command == NET_CHAT_REQUEST) {
			if (JoinState != JOIN_WAIT_CONFIRM && JoinState != JOIN_CONFIRMED) {
				GlobalPacketType packet;

				memset(&packet, 0, sizeof(GlobalPacketType));

				packet.Command = NET_CHAT_ANNOUNCE;
				strcpy(packet.Name, Session.Handle);
				packet.Chat.ID = Session.UniqueID;
				packet.Chat.Color = Session.PrefColor;

				Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 1, &Session.GAddress);

				Call_Back();
			}
			continue;
		}

		if (Session.GPacket.Command == NET_MESSAGE) {
			int color = Session.GPacket.Message.Color;
			if (JoinState == JOIN_CONFIRMED) {
				if (Session.GPacket.Message.NameCRC == Compute_Name_CRC_W(Session.GameName)) {
					PMessagePrintf(color, L"[%s] %s", Narrow_To_Wide(Session.GPacket.Name), Session.GPacket.Message.Buf);
					VocClass::PlayGlobal(Rule->IncomingMessage, 1.0f, AUDIO_PAN_CENTER);
				}
			} else {
				PMessagePrintf(color, L"[%s] %s", Narrow_To_Wide(Session.GPacket.Name), Session.GPacket.Message.Buf);
				VocClass::PlayGlobal(Rule->IncomingMessage, 1.0f, AUDIO_PAN_CENTER);
			}
			continue;
		}

		if (Session.GPacket.Command == NET_QUERY_JOIN) {
			GlobalPacketType packet;

			if (!Session.Players.Count()) {
				memset(&packet, 0, sizeof(GlobalPacketType));
				packet.Command = NET_REJECT_JOIN;
				packet.Reject.Why = REJECT_DISBANDED;
				Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 1, &Session.GAddress);
			} else {
				found = 0;
				resend = 0;
				for (i = 1; i < Session.Players.Count(); i++) {
					if (!stricmp(Wide_To_Narrow(Session.Players[i]->Name), Session.GPacket.Name)) {
						if (Session.Players[i]->Address != Session.GAddress) {
							found = 1;
						} else {
							resend = 1;
						}
						break;
					}
				}
				if (!stricmp(Wide_To_Narrow(Session.Players[0]->Name), Session.GPacket.Name)) {
					found = 1;
				}

				if (found) {
					memset(&packet, 0, sizeof(GlobalPacketType));
					packet.Command = NET_REJECT_JOIN;
					packet.Reject.Why = REJECT_DUPLICATE_NAME;
					Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 1, &Session.GAddress);
					continue;
				}

				if (!resend) {
					if (Session.GPacket.PlayerInfo.Flag != 1 && Slots_Filled()) {
						memset(&packet, 0, sizeof(GlobalPacketType));
						packet.Command = NET_REJECT_JOIN;
						packet.Reject.Why = REJECT_GAME_FULL;
						Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 1, &Session.GAddress);
						continue;
					}
					if (Session.GPacket.PlayerInfo.Flag == 1 && No_Observer_Slot()) {
						memset(&packet, 0, sizeof(GlobalPacketType));
						packet.Command = NET_REJECT_JOIN;
						packet.Reject.Why = REJECT_GAME_FULL;
						Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 1, &Session.GAddress);
						continue;
					}
				}

				bool match = true;
				if (!resend) {
					if (Session.GPacket.PlayerInfo.CheatCheck != RulesID) { match = false; }
					if (Session.GPacket.PlayerInfo.AICheatCheck != RulesClass::Get_AI_Unique_ID()) { match = false; }
					if (Session.GPacket.PlayerInfo.ArtCheatCheck != ArtID) { match = false; }
					if (Session.GPacket.PlayerInfo.BuildNumber != Channel_Version()) { match = false; }
				}
				int dups = 0;
				for (i = 0; i < Session.Players.Count(); i++) {
					if (!strcmp(Session.Players[i]->Player.Serial, Session.GPacket.Serial)) {
						dups++;
					}
				}

				if (dups >= 1 && !resend) {
					memset(&packet, 0, sizeof(GlobalPacketType));
					packet.Command = NET_REJECT_JOIN;
					packet.Reject.Why = REJECT_DUPLICATE_SERIAL;
					Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 1, &Session.GAddress);
					continue;
				}

				if (!match) {
					memset(&packet, 0, sizeof(GlobalPacketType));
					packet.Command = NET_REJECT_JOIN;
					packet.Reject.Why = REJECT_MISMATCH;
					Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 1, &Session.GAddress);
					continue;
				}

				if (!resend) {
					version = VerNum.Clip_Version(Session.GPacket.PlayerInfo.MinVersion, Session.GPacket.PlayerInfo.MaxVersion);
					Session.PlayingAgainstVersion = version;

					if (version == 0) {
						memset(&packet, 0, sizeof(GlobalPacketType));
						packet.Command = NET_REJECT_JOIN;
						packet.Reject.Why = REJECT_VERSION_TOO_OLD;
						Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 1, &Session.GAddress);
						continue;
					}

					if (version == 0xffffffff) {
						memset(&packet, 0, sizeof(GlobalPacketType));
						packet.Command = NET_REJECT_JOIN;
						packet.Reject.Why = REJECT_VERSION_TOO_NEW;
						Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 1, &Session.GAddress);
						continue;
					}

					Session.CommProtocol = VerNum.Version_Protocol(version);

					who = new NodeNameType;
					memset(who, 0, sizeof(*who));
					wcscpy(who->Name, Narrow_To_Wide(Session.GPacket.Name));
					who->Address = Session.GAddress;
					if (Session.MPGameMode) {
						who->Set_Country(!Session.MPGameMode->IsCountryAllowed(Session.GPacket.PlayerInfo.House) ? Session.MPGameMode->DefaultCountry() : Session.GPacket.PlayerInfo.House);
					}
					strcpy(who->Player.Serial, Session.GPacket.Serial);

					int color = Session.GPacket.PlayerInfo.Color;
					if (Is_Color_Taken(color)) {
						color = LOBBY_RANDOM;
					}
					if (Session.GPacket.PlayerInfo.Flag == 1) {
						color = LOBBY_RANDOM;
						who->Set_Country(LOBBY_OBSERVER);
						who->Slot.ModeTeamIndex = MODE_TEAM_OBSERVER;
					} else {
						who->Slot.ModeTeamIndex = 0;
						if (Session.GPacket.PlayerInfo.House == LOBBY_OBSERVER) {
							if (Session.MPGameMode) {
								who->Set_Country(Session.MPGameMode->DefaultCountry());
							} else {
								who->Set_Country(LOBBY_RANDOM);
							}
						}
					}
					who->Set_Color(color);
					who->Set_Start(LOBBY_RANDOM);
					if (Session.MPGameMode) {
						who->Set_Team(Session.MPGameMode->DefaultTeam());
					} else {
						who->Set_Team(LOBBY_RANDOM);
					}
					Session.Players.Add(who);

					int slot = Assign_Slot(who);
					Clear_Accept_States();

					memset(&packet, 0, sizeof(GlobalPacketType));
					packet.Command = NET_CONFIRM_JOIN;
					strcpy(packet.Name, Session.Handle);
					display_users = true;
					packet.PlayerInfo.House = who->Get_Country();
					packet.PlayerInfo.Color = who->Get_Color();
					packet.PlayerInfo.Flag = LobbyObserverSlot;
					packet.PlayerInfo.Slot = slot;

					Ipx.Send_Global_Message(&packet, sizeof(GlobalPacketType), 1, &Session.GAddress);

					VocClass::PlayGlobal(Rule->PlayerJoined, 1.0f, AUDIO_PAN_CENTER);

					if (Session.MPGameMode) {
						int value = Session.MPGameMode->PlayerLimit();
						if (value != -1) {
							Session.ScenarioMaxPlayers = value;
						}
					}

					PumpGameopts(true, false);
					Send_Slot_Names();
					Refresh_Selected_Mode();
				}
			}
			continue;
		}
	}

	if (display_users) {
		_Net2DisplayUsers(true);
	}
	if (display_games) {
		Net2DisplayGameList();
	}
}


// FUNCTION: GAMEMD 0x005E1CA0
BOOL CALLBACK MPlayer_Guest_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message) {
	case WM_DESTROY:
		if (Progress.Has_Dialog()) {
			Progress.Clear_Dialog();
		}
		if (MultiplayerMapPreview) {
			delete MultiplayerMapPreview;
			MultiplayerMapPreview = NULL;
		}
		return(0);

	case WM_DRAWITEM:
		OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
	case WM_ERASEBKGND:
		return(1);

	case WM_PAINT:
		OwnerDraw::Draw_Dialog_Back(window);
		Draw_Preview_Start_Points(window);
		if (Progress.Has_Dialog()) {
			Progress.Display_Progress();
		}
		Slide_Pending_Dialog(window);
		ValidateRect(window, NULL);
		return(0);

	case WM_NCHITTEST: {
		HWND tip = GetDlgItem(window, IDC_TOOLTIP_TEXT);
		if (tip == NULL) {
			return(0);
		}
		POINT pt;
		pt.x = LOWORD(lparam);
		pt.y = HIWORD(lparam);
		RECT rect;
		GetWindowRect(window, &rect);
		pt.x -= rect.left;
		pt.y -= rect.top;
		wchar_t const * text = L"";
		HWND child = ChildWindowFromPointEx(window, pt, CWP_SKIPINVISIBLE);
		if (child) {
			char const * label = OwnerDraw::GetTooltipStringLabel(window, child);
			if (label) {
				text = StringTable::LoadString(label, NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0xd3c);
			}
		}
		SendMessage(tip, OD_SETTEXTW, 0, (LPARAM)text);
		return(0);
	}

	case OD_GETITEMTIPTEXT: {
		TooltipRequest * request = (TooltipRequest *)lparam;
		request->Text = (wchar_t const *)NULL;
		if (request->Window && request->Index != -1) {
			int id = GetDlgCtrlID(request->Window);
			if (Control_Slot(id) == -1) {
				if (Side_Combo_Player(id) == -1) {
					if (Color_Combo_Player(id) != -1) {
						request->Text = Color_Name(Color_Combo_Data(window, id, request->Index));
						return(1);
					}
				} else {
					int side = Side_Combo_Data(window, id, request->Index);
					if (side != -1) {
						request->Text = Side_Name(side);
						return(1);
					}
				}
			} else {
				request->Text = Entry_Type_Name(Combo_Selected_Data(window, id, request->Index));
			}
		}
		return(1);
	}

	case OD_MOVEINDONE:
		Start_Text_Reveals(window);
		return(0);

	case OD_SUBCLASSED: {
		Fill_Side_Combos(window);
		Init_Color_Entries();
		Fill_Color_Combos(window);
		Init_Start_Entries();
		Fill_Start_Combos(window);
		Init_Team_Entries();
		for (int i = 0; i < ARRAY_SIZE(Session.Options.AISlots.Allies); i++) {
			Session.Options.AISlots.Allies[i] = LOBBY_RANDOM;
		}
		Fill_Team_Combos(window);
		Reset_Slot_Teams(-1);
		Lock_Slots(window, Session.LocalSlot);
		Select_Player_Side(window, Session.LocalSlot);
		Select_Player_Color(window, Session.LocalSlot);
		EnableWindow(GetDlgItem(window, IDC_ACCEPT), FALSE);
		LocalPlayerHasMap = false;
		Net2SetAccept(NULL, 0);
		_Net2DisplayUsers(false);
		Net2DisplayGameList();
		DisplayGameopts(window, 1);
		Set_Scenario_Info_From_Index(-1);
		Session.ScenarioMaxPlayers = MAX_PLAYERS;
		return(0);
	}

	case WM_COMMAND:
		switch (LOWORD(wparam)) {
		case IDCANCEL:
			if (!Net2GameStarted) {
				_netresponse = IDCANCEL;
			}
			return(0);

		case IDC_INPUT:
			Limit_Name_Text((HWND)lparam);
			if (HIWORD(wparam) == EN_MAXTEXT) {
				Send_Chat_Message(window, ColorMe, ColorUser);
			}
			return(0);

		case IDC_ACCEPT: {
			if (Session.Players.Count() == 0) {
				return(0);
			}
			char buffer[64];
			Session.Players[0]->Slot.Status = 1;
			sprintf(buffer, "A1");
			SendPublicGameopts(buffer);
			Enable_Player_Combos(window, false);
			HWND accept = GetDlgItem(window, IDC_ACCEPT);
			EnableWindow(accept, FALSE);
			InvalidateRect(accept, NULL, FALSE);
			SendMessage(accept, OD_FLASHBUTTON, 0, FALSE);
			_Net2DisplayUsers(false);
			return(0);
		}

		case IDC_SIDE2:
		case IDC_SIDE3:
		case IDC_SIDE5:
		case IDC_SIDE4: case IDC_SIDE6: case IDC_SIDE7: case IDC_SIDE8: case IDC_COLOR2: case IDC_COLOR3: case IDC_COLOR4: case IDC_COLOR5: case IDC_COLOR6: case IDC_COLOR7: case IDC_COLOR8:
		case IDC_SIDE1: case IDC_COLOR1: case IDC_START1: case IDC_START2: case IDC_START3: case IDC_START4: case IDC_START5: case IDC_START6:
		case IDC_START7:
		case IDC_START8:
		case IDC_TEAM1: case IDC_TEAM2: case IDC_TEAM3: case IDC_TEAM4: case IDC_TEAM5: case IDC_TEAM6: case IDC_TEAM7: case IDC_TEAM8: {
			if (HIWORD(wparam) != CBN_SELCHANGE) {
				return(0);
			}
			int id = LOWORD(wparam);
			int a = Side_Combo_Player(id);
			int b = Color_Combo_Player(id);
			int c = Start_Combo_Player(id);
			int d = Team_Combo_Player(id);
			int m = (a > b) ? a : b;
			m = (m > c) ? m : c;
			m = (m > d) ? m : d;
			int sa = Player_Side_Combo_ID(m);
			int sb = Player_Color_Combo_ID(m);
			int sc = Player_Start_Combo_ID(m);
			int sd = Player_Team_Combo_ID(m);
			if (m == a) {
				Set_Slot_Country(window, sa);
			} else if (m == b) {
				Set_Slot_Color(window, sb);
			} else if (m == c) {
				Set_Slot_Start(window, sc);
			} else {
				Set_Slot_Team(window, sd);
			}
			int x = Side_Combo_Data(window, sa, -1);
			int y = Color_Combo_Data(window, sb, -1);
			int z = Start_Combo_Data(window, sc, -1);
			int w = Team_Combo_Data(window, sd, -1);
			char buffer[64];
			sprintf(buffer, "R%d,%d,%d,%d", x, y, z, w);
			SendPrivateGameopts(Wide_To_Narrow(Session.GameName), buffer);
			return(0);
		}
		}
		return(0);
	}

	return(0);
}

// FUNCTION: GAMEMD 0x005E2340
void Net2_Show_Joiner_Status(void)
{
	HWND top = WS_Top_Window();
	HWND item = GetDlgItem(top, IDC_ACCEPT);
	if (Net2GetAccept(NULL) != 1) {
		SendMessage(item, OD_FLASHBUTTON, 0, TRUE);
		PMessagePrintf(-1, StringTable::LoadString("GUI:HostGameStartJoiner", NULL, "D:\\ra2mdpost\\netdlg2.cpp", 0x14b4));
	}
}

// FUNCTION: GAMEMD 0x005E23A0
void Net2_Reset_Ready(void)
{
	HWND top = WS_Top_Window();
	HWND item = GetDlgItem(top, IDC_ACCEPT);
	SendMessage(item, OD_FLASHBUTTON, 0, FALSE);
}

// TEMPLATE: GAMEMD 0x005E23D0
// ?Delete_Index@?$DynamicVectorClass@PAUNodeNameType@@@@QAE_NH@Z
