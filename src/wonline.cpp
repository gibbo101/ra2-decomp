// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#define RA2_OWN_GEOMETRY_SENTINELS
#include "always.h"
#include "firewall.h"
#include "ipxaddr.h"
#include <windows.h>
#include <stddef.h>
#pragma push_macro("LoadString")
#undef LoadString
#include <ole2.h>
#include <ocidl.h>
#include "wolapi/chatdefs.h"
#include "wolapi/netutildefs.h"
#include "wolapi/wolapi.h"
#include "geometry.h"
#include "netshare.h"

namespace WOL {
// The other seven control IDs precede Player0Check and read bytes before Checked.
// Keep the server, null cell and check flags together when the linker moves them.
struct ReadinessDialogState {
	Server GameServer;
	Cell NoCell;
	char Checked[8];

	ReadinessDialogState() : NoCell(0, 0) {}

	bool Is_Checked(int offset) const
	{
		const unsigned char * bytes = reinterpret_cast<const unsigned char *>(this);
		return bytes[offsetof(ReadinessDialogState, Checked) + offset] != 0;
	}
};

ReadinessDialogState PlayerState;

const Coord COORD_NONE(0, 0, 0);
const Coord CELL_CENTER_COORD(CELL_LEPTON_W / 2, CELL_LEPTON_H / 2, 0);
}
using WOL::PlayerState;

extern int WestwoodOnline_Tournament;

// SYNTHETIC: GAMEMD 0x0077B690 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x0077B6C0 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x0077B6E0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x0077B700 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x0077B720 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x0077B740 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x0077B760 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x0077B7A0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x0077B7D0 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x0077B800 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x0077B830 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x0077B840 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x0077B860 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x0077B880 SYMBOL
// _$E41
#include "rect.h"
#include "arraylist.h"
#include "session.h"
#include "timer.h"
#include "wstring.h"
#include "widewstring.h"
#include "ccini.h"
#include "rawfile.h"
#include "playerprofile.h"
#include "ownrdraw.h"
#include "rcptr.h"
#include "rules.h"
#include "ipxmgr.h"
#include "_rules.h"
#include "gadget.h"
#include "_xmouse.h"
#include "windlg.h"
#include "tiprequest.h"
#include "wolopt.h"

#include <shellapi.h>
#include <winsock.h>
#include <string.h>
#include <time.h>
#include "srfcache.h"
#include "stringtable.h"

// Connection results the players report to each other.
#define TALK_REPORTED_PROBLEM		0
#define TALK_LOCAL_PROBLEM			1
#define TALK_FORWARDER_PROBLEM		2
#define TALK_HOST_ABORTED			3

// Reasons a match search fails.
#define MATCH_FAILURE_NONE		0
#define MATCH_FAILURE_NO_AGENT	1
#define MATCH_FAILURE_TIMEOUT	2

#define CHANNELTYPE_CHAT                 0
#define CHANNELTYPE_GAME                 41

#define RED_ALERT_2_SKU                  0x2100
#define WORLDDOM_SKU                     0x2300
#define YURIS_REVENGE_SKU                0x2900
#define BATTLECLANS                      0x800000
#define WOL_GAME_VERSION                 0x00010001

#define WOL_REFRESH_LISTS                (WM_USER + 403)
#define WOL_DOWNLOAD_COMPLETE            (WM_USER + 500)
#define WOL_DOWNLOAD_FAILED              (WM_USER + 501)

#define MAX_USERNAME_LEN				10
#define MAX_PASSWORD_LEN				9
#define MAX_USER_COUNT					16
#define WOL_LOBBY_NUM					8
#define WOL_LOBBY_PASSWORD				"zotclot9"
#define LOB_PREFIX						"Lob_41_"
#define LADDER_CODE(x)					(x & 0xFFFF00)

#define EV_ABORT                         0
#define EV_GOT_SERVERS                   1
#define EV_CONNECTED                     2
#define EV_CHAN_LIST                     3
#define EV_CHAN_JOINED                   4
#define EV_ERROR                         5
#define EV_EXIT                          6
#define EV_STARTGAME                     7
#define EV_QUITGAME                      8
#define EV_NETIGNORE                     9
#define EV_CHAN_JOIN_FAIL                10
#define EV_11                            11
#define EV_LOCALE                        14
#define EV_SKIRMISH                      15
#define EV_MATCH_START                   16
#define EV_MATCH_FAILED                  17
#define EV_COUNT                         18

#define MATCH_STATE_FAILED               0
#define MATCH_STATE_IDLE                 1
#define MATCH_STATE_JOIN_CHANNEL         2
#define MATCH_STATE_IN_CHANNEL           3
#define MATCH_STATE_REQUESTED            4
#define MATCH_STATE_SEARCHING            5
#define MATCH_STATE_HOSTING              6
#define MATCH_STATE_JOINING_GAME         7
#define MATCH_STATE_STARTING             9
#define MATCH_STATE_WDT_FOUND            10
#define MATCH_STATE_FINISHED             11

#define WOL_WAIT_CHANNEL_LIST            0x0001
#define WOL_WAIT_CHANNEL_JOIN            0x0002
#define WOL_WAIT_CHANNEL_CREATE          0x0004
#define WOL_WAIT_LOGIN_DONE              0x0010
#define WOL_WAIT_LOGOUT_DONE             0x0020
#define WOL_WAIT_CHANNEL_LEAVE           0x0040
#define WOL_WAIT_IDLE                    0x0080
#define WOL_WAIT_NEW_NICK                0x0100
#define WOL_WAIT_BUDDY_LIST              0x0200
#define WOL_WAIT_ALL                     0xFFFFFFFF

rc_ptr<PlayerProfile> __fastcall Load_Default_Profile(void);

unsigned int __fastcall Wstring_Hash(Wstring & string);
#define HASH_ARG (Wstring_Hash)

extern char g_LobbyPrefix[];
class OLEInitializer
{
public:
	OLEInitializer(void) { OleInitialize(NULL); }
	~OLEInitializer(void) { OleUninitialize(); }
};

#include <io.h>
#include <math.h>

// Orders of the game list.
#define GAMESORT_ALPHA					0
#define GAMESORT_ALPHA_REVERSED			1
#define GAMESORT_PASSWORD				2
#define GAMESORT_PASSWORD_REVERSED		3
#define GAMESORT_OBSERVER				4
#define GAMESORT_OBSERVER_REVERSED		5
#define GAMESORT_RESOLUTION				6
#define GAMESORT_RESOLUTION_REVERSED	7
#define GAMESORT_TOURNAMENT				8
#define GAMESORT_TOURNAMENT_REVERSED	9
#define GAMESORT_BATTLECLAN				10
#define GAMESORT_BATTLECLAN_REVERSED	11
#define GAMESORT_NORMAL					12
#define GAMESORT_NORMAL_REVERSED		13
#define GAMESORT_PING					14
#define GAMESORT_PING_REVERSED			15

// Orders of the player list.
#define USERSORT_NAME					0
#define USERSORT_NAME_REVERSED			1
#define USERSORT_RANK					2
#define USERSORT_RANK_REVERSED			3
#define USERSORT_SQUAD					4
#define USERSORT_SQUAD_REVERSED			5

#include "theme.h"
#include "audpan.hh"
#include "routmode.hh"
#include "gamestrt.hh"
#include "lobcolor.hh"
#include "modeteam.hh"

// FUNCTION: GAMEMD 0x0077B8A0
// FUNCTION: GAMEMD 0x0077B8C0
OLEInitializer g_OLEInitializer;

// FUNCTION: GAMEMD 0x0077B8D0
// FUNCTION: GAMEMD 0x0077B8F0
Wstring g_MessageOfTheDay;

// FUNCTION: GAMEMD 0x0077B900
// FUNCTION: GAMEMD 0x0077B920
ArrayList<Server> g_Servers;

// FUNCTION: GAMEMD 0x0077B940
// FUNCTION: GAMEMD 0x0077B960
ArrayList<Channel> g_UserChannels;

// FUNCTION: GAMEMD 0x0077B980
// FUNCTION: GAMEMD 0x0077B9A0
ArrayList<Channel> g_GameChannelList;

// FUNCTION: GAMEMD 0x0077B9C0
// FUNCTION: GAMEMD 0x0077B9E0
ArrayList<User> g_UserList;

// FUNCTION: GAMEMD 0x0077BA00
// FUNCTION: GAMEMD 0x0077BA20
ArrayList<unsigned int> g_ChanListQueue;

#include "resources/resource_ids.h"

enum WolEntryState {
	WOL_ENTRY_STATE_NONE
};

#define WOL_ENTRY_STATE_FIND_OFF         ((WolEntryState)1)
#define WOL_ENTRY_STATE_OFFLINE          ((WolEntryState)2)
#define WOL_ENTRY_STATE_ONLINE           ((WolEntryState)3)
#define WOL_ENTRY_STATE_LOBBY            ((WolEntryState)4)
#define WOL_ENTRY_STATE_GAME             ((WolEntryState)5)
#define WOL_ENTRY_STATE_PLAYING          ((WolEntryState)6)
#define WOL_ENTRY_STATE_QUICKMATCH       ((WolEntryState)7)
#define WOL_ENTRY_STATE_WDT              ((WolEntryState)8)

// FUNCTION: GAMEMD 0x0077BA40
// FUNCTION: GAMEMD 0x0077BAE0
Dictionary<Wstring, Ladder> g_BattleClansLadderDict HASH_ARG;

// FUNCTION: GAMEMD 0x0077BC10
// FUNCTION: GAMEMD 0x0077BCB0
Dictionary<Wstring, Ladder> g_WDTLadderDict HASH_ARG;

// FUNCTION: GAMEMD 0x0077BDE0
// FUNCTION: GAMEMD 0x0077BE80
Dictionary<Wstring, Ladder> g_GeneralLadderDict HASH_ARG;

// FUNCTION: GAMEMD 0x0077BFB0
// FUNCTION: GAMEMD 0x0077C050
Dictionary<Wstring, Highscore> g_Highscores HASH_ARG;

// FUNCTION: GAMEMD 0x0077C180
// FUNCTION: GAMEMD 0x0077C220
Dictionary<Wstring, int> g_WDTTeams HASH_ARG;

// FUNCTION: GAMEMD 0x0077C350
// FUNCTION: GAMEMD 0x0077C370
ArrayList<Wstring> g_WDTTeamLookupQueue;

// FUNCTION: GAMEMD 0x0077C3B0
// FUNCTION: GAMEMD 0x0077C450
Dictionary<Wstring, int> g_UserLocales HASH_ARG;

// FUNCTION: GAMEMD 0x0077C580
// FUNCTION: GAMEMD 0x0077C5A0
ArrayList<Wstring> g_UserLocaleLookupQueue;

// FUNCTION: GAMEMD 0x0077C5E0
// FUNCTION: GAMEMD 0x0077C600
ArrayList<Wstring> g_WDT_NodWinEmphasisSounds;

// FUNCTION: GAMEMD 0x0077C640
// FUNCTION: GAMEMD 0x0077C660
ArrayList<Wstring> g_WDT_GDIWinEmphasisSounds;

// FUNCTION: GAMEMD 0x0077C6A0
// FUNCTION: GAMEMD 0x0077C6C0
ArrayList<Wstring> g_WDT_NodLoseEmphasisSounds;

// FUNCTION: GAMEMD 0x0077C700
// FUNCTION: GAMEMD 0x0077C720
ArrayList<Wstring> g_WDT_GDILoseEmphasisSounds;

// FUNCTION: GAMEMD 0x0077C760
// FUNCTION: GAMEMD 0x0077C780
ArrayList<Wstring> g_WDT_NodTerritoryWinSounds;

// FUNCTION: GAMEMD 0x0077C7C0
// FUNCTION: GAMEMD 0x0077C7E0
ArrayList<Wstring> g_WDT_GDITerritoryWinSounds;

// FUNCTION: GAMEMD 0x0077C820
// FUNCTION: GAMEMD 0x0077C840
ArrayList<Wstring> g_WDT_NodTerritoryLoseSounds;

// FUNCTION: GAMEMD 0x0077C880
// FUNCTION: GAMEMD 0x0077C8A0
ArrayList<Wstring> g_WDT_GDITerritoryLoseSounds;

// FUNCTION: GAMEMD 0x0077C8E0
// FUNCTION: GAMEMD 0x0077C900
ArrayList<Wstring> g_BuddyList;

// FUNCTION: GAMEMD 0x0077C940
// FUNCTION: GAMEMD 0x0077C960
ArrayList<Wstring> g_BuddyRequests;

// FUNCTION: GAMEMD 0x0077C9A0
// FUNCTION: GAMEMD 0x0077C9C0
ArrayList<Wstring> g_BuddyAddQueue;

// FUNCTION: GAMEMD 0x0077CA00
// FUNCTION: GAMEMD 0x0077CA20
Wstring g_BuddyFindName;

// FUNCTION: GAMEMD 0x0077CA30
// FUNCTION: GAMEMD 0x0077CA50
Wstring g_SelectedBuddy;

// FUNCTION: GAMEMD 0x0077CA60
// FUNCTION: GAMEMD 0x0077CB00
Dictionary<Wstring, WolEntryState> g_BuddyStatus HASH_ARG;

typedef Channel LadderC;

// FUNCTION: GAMEMD 0x0077CC30
// FUNCTION: GAMEMD 0x0077CCD0
Dictionary<Wstring, LadderC> g_BuddyChannels HASH_ARG;

extern int g_BuddyColumns;
extern int g_Col_BuddyMode;
extern int g_Col_BuddyStatus;
extern int g_Col_BuddyPing;

// FUNCTION: GAMEMD 0x0077CE10
int g_BuddyNameWidth = g_Col_BuddyMode - g_BuddyColumns - 4;

// FUNCTION: GAMEMD 0x0077CE30
int g_BuddyStatusWidth = g_Col_BuddyPing - g_Col_BuddyStatus - 4;

// FUNCTION: GAMEMD 0x0077CE50
// FUNCTION: GAMEMD 0x0077CE70
ArrayList<Wstring> g_PingQueue;

// FUNCTION: GAMEMD 0x0077CEB0
// FUNCTION: GAMEMD 0x0077CED0
ArrayList<Wstring> g_PingsPending;

// FUNCTION: GAMEMD 0x0077CF10
// FUNCTION: GAMEMD 0x0077CF30
Wstring g_MatchOpponent;

// FUNCTION: GAMEMD 0x0077CF40
bool Is_Matchmaking_Session(void)
{
	int t = Session.WOLWelcomeChoice;
	return(t == WOL_CHOICE_WORLD_DOMINATION || t == WOL_CHOICE_QUICK_MATCH || t == WOL_CHOICE_QUICK_COOP);
}

// FUNCTION: GAMEMD 0x0077CF60
bool Is_Quick_Coop(void)
{
	return Session.WOLWelcomeChoice == WOL_CHOICE_QUICK_COOP;
}

// FUNCTION: GAMEMD 0x0077CF70
// FUNCTION: GAMEMD 0x0077CF90
Wstring g_WOLUserAccountEmail;

// FUNCTION: GAMEMD 0x0077CFA0
// FUNCTION: GAMEMD 0x0077CFC0
Wstring g_BirthDateMonthText;

// FUNCTION: GAMEMD 0x0077CFD0
// FUNCTION: GAMEMD 0x0077CFF0
Wstring g_BirthDateDayText;

// FUNCTION: GAMEMD 0x0077D000
// FUNCTION: GAMEMD 0x0077D020
Wstring g_BirthDateYearText;

// FUNCTION: GAMEMD 0x0077D030
// FUNCTION: GAMEMD 0x0077D050
Wstring g_WOLRegistrationNick;

// FUNCTION: GAMEMD 0x0077D060
// FUNCTION: GAMEMD 0x0077D080
Wstring g_WOLRegistrationPassword;

// FUNCTION: GAMEMD 0x0077D090
// FUNCTION: GAMEMD 0x0077D0B0
Wstring g_WOLRegistrationVerify;

// FUNCTION: GAMEMD 0x0077D0C0
// FUNCTION: GAMEMD 0x0077D0E0
Wstring g_WOLRegistrationParentEmail;

// FUNCTION: GAMEMD 0x0077D0F0
// FUNCTION: GAMEMD 0x0077D110
Wstring DAT_00B76900;

// FUNCTION: GAMEMD 0x0077D120
// FUNCTION: GAMEMD 0x0077D140
rc_ptr<PlayerProfile> g_PlayerProfile;

// FUNCTION: GAMEMD 0x0077D160
// FUNCTION: GAMEMD 0x0077D190
CDTimerClass<SystemTimerClass> g_PageReplyTimer;

// FUNCTION: GAMEMD 0x0077D1A0
// FUNCTION: GAMEMD 0x0077D1C0
WideWstring g_ChatReplyMsg;

class SimpleWonlineDialogControl : public OwnerDraw::SimpleDialogControl
{
	public:
		SimpleWonlineDialogControl(void);
		virtual ~SimpleWonlineDialogControl(void);
		virtual bool F4(void);
};

// FUNCTION: GAMEMD 0x0077D1D0
SimpleWonlineDialogControl::SimpleWonlineDialogControl(void)
{
}

// FUNCTION: GAMEMD 0x0077D1F0
SimpleWonlineDialogControl::~SimpleWonlineDialogControl(void)
{
}

bool WOL_Wait_Callback(void);

// FUNCTION: GAMEMD 0x0077D200
bool SimpleWonlineDialogControl::F4(void)
{
	return WOL_Wait_Callback();
}

// FUNCTION: GAMEMD 0x0077D210
void __fastcall Spaces_To_Underscores(char * text)
{
	char * p = strchr(text, ' ');
	while (p) {
		*p = '_';
		p = strchr(p, ' ');
	}
}

// FUNCTION: GAMEMD 0x0077D240
int __fastcall Player_Name_To_Index(Wstring const & name)
{
	User * user = NULL;
	for (int i = 0; i < g_UserList.length(); i++) {
		g_UserList.getPointer(&user, i);
		if (strcmpi(name.text(), (char *)user->name) == 0)
			return i;
	}
	return -1;
}

int g_DisplayLatin;
int g_DisplayAsian;

// FUNCTION: GAMEMD 0x0077D2A0
bool __fastcall Is_User_Message_Shown(User * user)
{
	if (!user)
		return false;
	if (user->flags & CHAT_USER_CHANNELOWNER)
		return true;
	if (WS_Find_Dialog(IDD_WOL_GAMEOPT))
		return true;
	if (WS_Find_Dialog(IDD_WOL_GUEST))
		return true;
	return g_DisplayLatin != 0;
}

unsigned char __fastcall Wide_Is_Narrow(WideWstring * text);

// FUNCTION: GAMEMD 0x0077D2E0
bool __fastcall Is_Text_Shown(User * user, WideWstring * text)
{
	if (!user)
		return false;
	if (user->flags & CHAT_USER_CHANNELOWNER)
		return true;
	if (WS_Find_Dialog(IDD_WOL_GAMEOPT))
		return true;
	if (WS_Find_Dialog(IDD_WOL_GUEST))
		return true;
	if (Wide_Is_Narrow(text))
		return g_DisplayLatin != 0;
	return g_DisplayAsian != 0;
}

// FUNCTION: GAMEMD 0x0077D350
int __fastcall Is_Buddy_Filter(wchar_t const * text)
{
	wchar_t buffer[256];
	swprintf(buffer, StringTable::LoadString("TXT_BUDDY_FILTER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x369));
	return wcsnicmp(text, buffer, wcslen(buffer)) == 0;
}

// FUNCTION: GAMEMD 0x0077D3A0
int __fastcall Is_Clan_Filter(wchar_t const * text)
{
	wchar_t buffer[256];
	swprintf(buffer, StringTable::LoadString("TXT_CLAN_FILTER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x36F));
	return wcsnicmp(text, buffer, wcslen(buffer)) == 0;
}

// FUNCTION: GAMEMD 0x0077D3F0
bool __fastcall Is_Buddy(User * user)
{
	if (!user)
		return false;
	int count = g_BuddyList.length();
	Wstring name;
	for (int i = 0; i < count; i++) {
		g_BuddyList.get(name, i);
		if (strcmp(name.get(), (char *)user->name) == 0)
			return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x0077D490
bool __fastcall Is_Same_Squad(User * a, User * b)
{
	if (!a)
		return false;
	if (!b)
		return false;
	if (strcmpi((char *)a->squadname, (char *)b->squadname) != 0)
		return false;
	else
		return true;
}

bool g_WOLDisplayBuddies;
bool g_WOLDisplaySquad;
extern Wstring g_NickName;

// FUNCTION: GAMEMD 0x0077D4C0
bool __fastcall Is_User_Shown(User * user)
{
	if (g_WOLDisplayBuddies || g_WOLDisplaySquad) {
		HWND dialog = WS_Find_Dialog(IDD_WOL_CUSTOM_MATCH);
		if (dialog) {
			int index = Player_Name_To_Index(g_NickName);
			User * host = NULL;
			if (index >= 0) {
				g_UserList.getPointer(&host, index);
				if (g_WOLDisplayBuddies) {
					if (g_WOLDisplaySquad) {
						if (Is_Same_Squad(host, user))
							return true;
						return Is_Buddy(user);
					}
					return Is_Buddy(user);
				} else if (g_WOLDisplaySquad) {
					if (Is_Same_Squad(host, user))
						return true;
				}
				return false;
			}
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x0077D710
bool Wait_Callback_Thunk(void)
{
	return WOL_Wait_Callback();
}

// FUNCTION: GAMEMD 0x0077D720
IPXAddressClass __fastcall User_To_IPX_Address(User * user)
{
	NetNumType netnum;
	NetNodeType net;
	memset(&netnum, 0, sizeof(netnum));
	memset(&net, 0, sizeof(net));
	unsigned int ip_addr = ntohl(user->ipaddr);
	net[3] = ip_addr & 0xff;
	net[2] = (ip_addr >> 8) & 0xff;
	net[1] = (ip_addr >> 16) & 0xff;
	net[0] = (ip_addr >> 24) & 0xff;
	IPXAddressClass address(netnum, net, 0);
	return address;
}

#include "scenario.h"
#include "_map.h"
#include "_keyboar.h"

extern bool IgnoreInput;
int __fastcall WS_Wait_Dialog(HWND window, bool (*callback)(void), bool, bool place_on_top, bool show);
BOOL CALLBACK WOL_Find_Page_Dialog_Proc(HWND win, UINT msg, WPARAM wparam, LPARAM lparam);
bool Redraw_Game_Options(void);

namespace OwnerDraw {
	HWND __fastcall Begin_Dialog(int id, DLGPROC proc, int extra);
	bool Dialog_Message_Handler(void);
}

// FUNCTION: GAMEMD 0x0077D7A0
void Set_Lobby_Music(bool play)
{
	if (play && Theme.Still_Playing() == false) {
		Theme.Stop();
		Theme.Queue_Song(THEME_PICK_ANOTHER);
	} else if (play) {
		if (Theme.What_Is_Playing() == Theme.From_Name("INTRO")) {
			Theme.Stop();
			Theme.Queue_Song(THEME_PICK_ANOTHER);
		}
	} else if (!play) {
		Theme.Fade_Out();
	}
}

// FUNCTION: GAMEMD 0x0077D820
bool Redraw_Game_Options(void)
{
	OwnerDraw::Dialog_Message_Handler();
	HWND top = GameoptWindow();
	if (top) {
		InvalidateRect(top, NULL, TRUE);
	}
	return false;
}

// FUNCTION: GAMEMD 0x0077D840
void DoFindPage(void)
{
	HWND dialog = OwnerDraw::Begin_Dialog(IDD_WOL_FINDPAGE, (DLGPROC)WOL_Find_Page_Dialog_Proc, 0);
	IgnoreInput = true;
	Keyboard->Clear();
	ShowWindow(dialog, SW_SHOWNORMAL);
	if (GameoptWindow()) {
		WS_Wait_Dialog(dialog, Redraw_Game_Options, false, true, true);
	} else {
		WS_Wait_Dialog(dialog, OwnerDraw::Dialog_Message_Handler, false, true, true);
	}
	Keyboard->Clear();
	IgnoreInput = Scen->IsInputLocked;
	Map.Flag_To_Redraw(GS_REDRAW_ALL);
}

void __fastcall Do_Web_Page_Dialog(const char * name);

// FUNCTION: GAMEMD 0x0077D8C0
void Open_Battleclans_Page(void)
{
	Do_Web_Page_Dialog("Battleclans");
}

// FUNCTION: GAMEMD 0x0077D8D0
void Open_Battleclans_Page2(void)
{
	Do_Web_Page_Dialog("Battleclans");
}

// FUNCTION: GAMEMD 0x0077D8E0
void Open_Ladder_Page(void)
{
	Do_Web_Page_Dialog("Ladder");
}

// FUNCTION: GAMEMD 0x0077D8F0
void Open_News_Page(void)
{
	Do_Web_Page_Dialog("News");
}

// FUNCTION: GAMEMD 0x0077D900
void Open_Manage_Page(void)
{
	Do_Web_Page_Dialog("Manage");
}

Channel g_CurrentChannel;

// FUNCTION: GAMEMD 0x0077D910
bool __fastcall Is_Channel_Tournament(Channel * chan)
{
	if (Session.Type != GAME_INTERNET) {
		return false;
	}
	bool r = false;
	return chan->tournament || (r = (chan->reserved >> 8) & 1) || r;
}

// FUNCTION: GAMEMD 0x0077D940
bool Is_Current_Channel_Tournament(void)
{
	if (Session.Type != GAME_INTERNET) {
		return false;
	}
	bool r = false;
	if (g_CurrentChannel.tournament || (r = (g_CurrentChannel.reserved >> 8) & 1)) {
		return true;
	}
	return r;
}

// FUNCTION: GAMEMD 0x0077D970
bool Is_Current_Channel_Flag_8(void)
{
	if (Session.Type != GAME_INTERNET) {
		return false;
	}
	bool r = (g_CurrentChannel.reserved >> 8) & 1;
	return r;
}

// FUNCTION: GAMEMD 0x0077D990
bool __fastcall Is_Channel_Flag_8(Channel * chan)
{
	if (Session.Type != GAME_INTERNET) {
		return false;
	}
	return (chan->reserved >> 8) & 1;
}

// FUNCTION: GAMEMD 0x0077D9B0
bool __fastcall Is_Channel_Flag_11(Channel * chan)
{
	if (Session.Type != GAME_INTERNET) {
		return false;
	}
	return (chan->reserved >> 11) & 1;
}

// FUNCTION: GAMEMD 0x0077D9D0
bool __fastcall Is_Channel_Flag_12(Channel * chan)
{
	if (Session.Type != GAME_INTERNET) {
		return false;
	}
	return (chan->reserved >> 12) & 1;
}

// FUNCTION: GAMEMD 0x0077D9F0
// FUNCTION: GAMEMD 0x0077DA10
Wstring g_NickName;

// FUNCTION: GAMEMD 0x0077DA20
// FUNCTION: GAMEMD 0x0077DA40
Wstring g_LoginPassword;

int WestwoodOnline_Tournament;

// FUNCTION: GAMEMD 0x0077DA50
Ladder * __fastcall Get_Player_Ladder(wchar_t const * name)
{
	Wstring key(Wide_To_Narrow(name));
	key.toLower();
	Ladder * result = new Ladder;
	if (!result) {
		return NULL;
	}
	memset(result, 0, sizeof(Ladder));
	if (WestwoodOnline_Tournament != 2) {
		g_GeneralLadderDict.getValue(key, *result);
	} else {
		g_BattleClansLadderDict.getValue(key, *result);
	}
	return result;
}

bool __fastcall Is_Real_Player(NodeNameType * slot);
Wstring __fastcall Slot_Tag(NodeNameType * slot);

// FUNCTION: GAMEMD 0x0077DB90
void Send_Player_List(void)
{
	char list[256];
	strcpy(list, "L");
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		NodeNameType * slot = Session.Slots[i];
		Wstring name;
		if (Is_Real_Player(slot)) {
			WideWstring wide((wchar_t *)slot);
			name = Wstring_Narrow(wide);
		} else {
			name = Slot_Tag(slot);
		}
		strncat(list, name.get(), sizeof(list));
		strncat(list, ",", sizeof(list));
	}
	g_pChat->RequestPublicGameOptions(list);
}

int ODMessageBox(const wchar_t * text, int type, bool (*callback)(void), bool large);

// FUNCTION: GAMEMD 0x0077DC90
void __fastcall ViewHTML(const char * name, int no_ask)
{
	char filename[160];
	tmpnam(filename);
	strcat(filename, ".html");

	FILE * file = fopen(filename, "w");
	fprintf(file, "<title>Hi there.</title>");
	fclose(file);

	char exeName[MAX_PATH + 1];
	int result = (int)FindExecutable(filename, NULL, exeName);

	_unlink(filename);

	if ((result > 32) && (no_ask || (ODMessageBox(StringTable::LoadString("TXT_LAUNCHBROWSER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x576), MB_YESNO, Wait_Callback_Thunk, false) == IDYES))) {
		char commandLine[MAX_PATH + 10];
		sprintf(commandLine, "[open] %s", name);

		STARTUPINFO startupInfo;
		memset(&startupInfo, 0, sizeof(startupInfo));
		startupInfo.cb = sizeof(startupInfo);

		PROCESS_INFORMATION processInfo;

		BOOL createSuccess = CreateProcess(exeName, commandLine, NULL, NULL, FALSE, 0, NULL, NULL, &startupInfo, &processInfo);

		if (createSuccess) {
			HANDLE process = processInfo.hProcess;
			if (process) {
				int done_waiting = FALSE;

				WOL_Wait_Callback();

				WaitForInputIdle(process, 5000);

				while (!done_waiting) {
					WOL_Wait_Callback();
					Sleep(500);

					DWORD exitCode;
					GetExitCodeProcess(process, &exitCode);
					if (exitCode != STILL_ACTIVE) {
						done_waiting = TRUE;
					}

					if (GameInFocus || GetTopWindow(NULL) == MainWindow || GetForegroundWindow() == MainWindow) {
						done_waiting = TRUE;
					}
					WOL_Wait_Callback();
				}

				WOL_Wait_Callback();

				if (GetTopWindow(NULL) != MainWindow) {
					WOL_Wait_Callback();
					SetForegroundWindow(MainWindow);
					ShowWindow(MainWindow, SW_RESTORE);
					WOL_Wait_Callback();
				}

				int waits = 10;
				while (waits) {
					Sleep(100);
					WOL_Wait_Callback();
					waits--;
				};
			}
			return;
		}
	} else if (result <= 32) {
		ODMessageBox(StringTable::LoadString("TXT_NOBROWSER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5BA), MB_OK, Wait_Callback_Thunk, false);
	}
}

extern CCINIClass ConfigINI;
int g_AllowPage;
int g_AllowFind;
int g_LangFilter;
int g_LobbyMusic;
extern int g_ShowAllChannels;
void Load_Observer_Mode(void);
void Write_Observer_Mode(void);
void __fastcall Update_Observer_Buttons(HWND dialog);

// FUNCTION: GAMEMD 0x0077DED0
void Read_WOL_Settings(void)
{
	g_AllowPage = ConfigINI.Get_Int("WOnline", "AllowPage", TRUE);
	g_AllowFind = ConfigINI.Get_Int("WOnline", "AllowFind", TRUE);
	g_LangFilter = ConfigINI.Get_Int("WOnline", "LangFilter", TRUE);
	g_LobbyMusic = ConfigINI.Get_Int("WOnline", "LobMusic", TRUE);
	g_ShowAllChannels = ConfigINI.Get_Int("WOnline", "ShowAll", TRUE);
	g_DisplayAsian = ConfigINI.Get_Int("WOnline", "DisplayAsian", TRUE);
	g_DisplayLatin = ConfigINI.Get_Int("WOnline", "DisplayLatin", 1);
	g_WOLDisplayBuddies = ConfigINI.Get_Bool("WOnline", "DisplayBuddies", false);
	g_WOLDisplaySquad = ConfigINI.Get_Bool("WOnline", "DisplayClan", false);
	Load_Observer_Mode();
}

// FUNCTION: GAMEMD 0x0077DFD0
void Write_WOL_Settings(void)
{
	RawFileClass file("RA2MD.INI");
	ConfigINI.Put_Int("WOnline", "AllowPage", g_AllowPage);
	ConfigINI.Put_Int("WOnline", "AllowFind", g_AllowFind);
	ConfigINI.Put_Int("WOnline", "LangFilter", g_LangFilter);
	ConfigINI.Put_Int("WOnline", "LobMusic", g_LobbyMusic);
	ConfigINI.Put_Int("WOnline", "ShowAll", g_ShowAllChannels);
	ConfigINI.Put_Int("WOnline", "DisplayAsian", g_DisplayAsian);
	ConfigINI.Put_Int("WOnline", "DisplayLatin", g_DisplayLatin);
	ConfigINI.Put_Bool("WOnline", "DisplayBuddies", g_WOLDisplayBuddies);
	ConfigINI.Put_Bool("WOnline", "DisplayClan", g_WOLDisplaySquad);
	ConfigINI.Save(file, false);
	Write_Observer_Mode();
}

// FUNCTION: GAMEMD 0x0077E110
void Apply_WOL_Settings(void)
{
	if (g_pChat) {
		g_pChat->SetLangFilter(g_LangFilter);
		g_pChat->SetFindPage(g_AllowFind, g_AllowPage);
	}
	Update_Observer_Buttons(NULL);
	bool music = g_LobbyMusic != 0;
	Set_Lobby_Music(music);
}

// FUNCTION: GAMEMD 0x0077E1D0
int __fastcall Send_Chat_Message(WideWstring const & msg)
{
	static int sel_user_indexes[128];
	HWND users = GetDlgItem(WS_Top_Window(), IDC_USERS);
	int count = SendMessage(users, LB_GETSELITEMS, 32, (LPARAM)sel_user_indexes);

	if (count == 0) {
		g_pChat->RequestPublicUnicodeMessage(msg.text());
		return 0;
	}
	User * last = NULL;
	User * head = NULL;
	User * item = NULL;
	User source;
	memset(&source, 0, sizeof(source));
	for (int i = 0; i < count; i++) {
		g_UserList.get(source, sel_user_indexes[i]);
		item = new User;
		*item = source;
		item->next = NULL;
		if (i == 0) head = item;
		if (last) last->next = item;
		last = item;
	}
	if (head) g_pChat->RequestPrivateUnicodeMessage(head, msg.text());
	while (head) {
		item = head;
		head = head->next;
		delete item;
	}
	return 1;
}

// FUNCTION: GAMEMD 0x0077E300
int __fastcall Send_Chat_Action(WideWstring const & msg)
{
	static int sel_user_indexes[128];
	HWND users = GetDlgItem(WS_Top_Window(), IDC_USERS);
	int count = SendMessage(users, LB_GETSELITEMS, 32, (LPARAM)sel_user_indexes);

	if (count == 0) {
		g_pChat->RequestPublicUnicodeAction(msg.text());
		return 0;
	}
	User * last = NULL;
	User * head = NULL;
	User * item = NULL;
	User source;
	memset(&source, 0, sizeof(source));
	for (int i = 0; i < count; i++) {
		g_UserList.get(source, sel_user_indexes[i]);
		item = new User;
		*item = source;
		item->next = NULL;
		if (i == 0) head = item;
		if (last) last->next = item;
		last = item;
	}
	if (head) g_pChat->RequestPrivateUnicodeAction(head, msg.text());
	while (head) {
		item = head;
		head = head->next;
		delete item;
	}
	return 1;
}

#include "goptions.h"
extern int Seed;

extern int g_RuleCRC;
extern int g_ArtCRC;
extern int g_AICRC;

Wstring __fastcall Wide_To_7_Bit(WideWstring const & text);

// FUNCTION: GAMEMD 0x0077E430
void Encode_Game_Options(char * out)
{
	static char player_options[512];
	wchar_t const * description = Session.Options.ScenarioDescription;
	Wstring name = description ? Wide_To_7_Bit(description) : "";
	int value = Session.ScenarioMaxPlayers;
	sprintf(out, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%d,%d,%d,%s,%s:",
		Seed, Options.GameSpeed, Session.Options.GameSpeed, Session.Options.Credits,
		Session.Options.UnitCount, Session.Options.ShortGame, Session.Options.SWAllowed,
		Session.Options.BuildOffAlly, Session.Options.MCVRedeploy, Session.Options.Goodies,
		Session.Options.MPModeIndex, Options.CampDifficulty, name.get(), value,
		Session.ScenarioIsOfficial, Session.ScenarioFileLength, Session.ScenarioFileName, Session.ScenarioDigest);
	memset(player_options, 0, sizeof(player_options));
	for (int i = 0, count = Session.Players.Count(); i < count; i++) {
		NodeNameType * entry = Session.Players[i];
		int country = entry->Get_Country();
		int color = entry->Get_Color();
		int start = entry->Get_Start();
		int team = entry->Get_Team();
		int address = 0;
		int firewall = 0;
		int port_base = 0;
		for (int j = 0; j < ARRAY_SIZE(Session.Slots); j++) {
			const wchar_t * slot_name = Session.Slots[j]->Name;
			char * player_name = Wide_To_Narrow(Session.Players[i]->Name);
			if (stricmp(player_name, Wide_To_Narrow(slot_name)) == 0) {
				NetNumType net;
				NetNodeType node;
				unsigned short socket;
				Session.PlayerLocalAddress[j].Get_Address(net, node, &socket);
				memcpy(&address, node, sizeof(address));
				firewall = Session.PlayerFirewall[j];
				port_base = Session.PlayerPortBase[j];
				break;
			}
		}
		Wstring text(Wstring_Narrow(Session.Players[i]->Name));
		sprintf(player_options + strlen(player_options), "%s,%d,%d,%d,%d,%x,%x,%x,",
			text.get(), country, color, start, team, address, firewall, port_base);
	}
	player_options[strlen(player_options) - 1] = ':';
	strcat(player_options, "@:");
	for (int k = 0; k < ARRAY_SIZE(Session.Options.AISlots.Difficulties); k++) {
		sprintf(player_options + strlen(player_options), "%d,%d,%d,%d,%d,",
			Session.Options.AISlots.Difficulties[k], Session.Options.AISlots.Countries[k],
			Session.Options.AISlots.Colors[k], Session.Options.AISlots.Starts[k], Session.Options.AISlots.Allies[k]);
	}
	strcat(out, player_options);
}

// FUNCTION: GAMEMD 0x0077E780
int GetINIHash(void)
{
	return g_RuleCRC ^ g_AICRC ^ g_ArtCRC;
}

struct ChannelUserInfo {
	char Name[20];
	int Color;
	int House;
	int Unknown;
	int Accepted;
	char Rest[0x70];
};
ChannelUserInfo g_UserInfo[MAX_USER_COUNT];
int Channel_Version(void);
int Count_AI_Slots(void);
bool No_Observer_Slot(void);
bool Seated_Observer(void);

// FUNCTION: GAMEMD 0x0077E7A0
void __fastcall Encode_Channel_ExInfo(char * out)
{
	int i = 0;
	int house1_count = 0;
	int house0_count = 0;
	for (int j = 0; j < (int)g_CurrentChannel.currentUsers; j++) {
		int house = g_UserInfo[j].House;
		if (house == HOUSE_GOOD) {
			house0_count++;
		} else if (house == HOUSE_BAD) {
			house1_count++;
		}
	}
	if (house1_count < g_CurrentChannel.maxUsers / 2) {
		i = 2;
	}
	if (house0_count < g_CurrentChannel.maxUsers / 2) {
		i++;
	}
	sprintf(out, "%d,%d,%d,%d,%d,%s", Channel_Version(), GetINIHash(), Count_AI_Slots(), Seated_Observer(), !No_Observer_Slot(), Session.ScenarioFileName);
}

// FUNCTION: GAMEMD 0x0077E820
void __fastcall Parse_Channel_Info(char * text, int * buildnumber, int * rules_crc, int * ai_count, int * observer_count, int * observer_allowed, Wstring * rest)
{
	char * token = strtok(text, ",");
	*buildnumber = token ? atol(token) : 0;
	token = strtok(NULL, ",");
	*rules_crc = token ? atol(token) : 0;
	token = strtok(NULL, ",");
	*ai_count = token ? atol(token) : 0;
	token = strtok(NULL, ",");
	*observer_count = token ? atol(token) : 0;
	token = strtok(NULL, ",");
	*observer_allowed = token ? atol(token) : 0;
	*rest = strtok(NULL, ",");
}

extern bool g_GameStartRequested;
extern int g_IsChannelCreator;
extern int g_MatchFailureReason;
int g_CurrentMatchmakingState;
extern int g_MatchStateTimeout;
int g_MatchStateTimestamp;

void __fastcall Draw_Player_List(int keep_selection, bool refresh_all);

WideWstring __fastcall Wstring_To_Wide(Wstring const & text);

int g_PlayerPings[MAX_PLAYERS];
void __fastcall Enable_Player_Combos(HWND dialog, bool enable);

static inline Wstring Narrow_Text(wchar_t const * text)
{
	WideWstring wide(text);
	return Wstring_Narrow(wide);
}

// FUNCTION: GAMEMD 0x0077E900
void __fastcall SetPlayerAccepted(Wstring const & who, int status)
{
	Wstring name(who.length() > 0 ? who : g_NickName);
	if (name == g_NickName && status == 0) {
		HWND w = WS_Find_Dialog(IDD_WOL_GUEST);
		Enable_Player_Combos(w, true);
	}
	int index = Player_Name_To_Index(name);
	if (index != -1) {
		g_UserInfo[index].Accepted = status;
		Draw_Player_List(0, false);
	}
	bool pair = g_IsChannelCreator == 1;
	Wstring lower = ((Wstring const &)name).toLower();
	int i;
	for (i = 0; i < Session.Players.Count(); i++) {
		Wstring slot_name = Narrow_Text(Session.Players[i]->Name);
		if (((Wstring const &)slot_name).toLower() == lower) {
			break;
		}
	}
	if (i >= Session.Players.Count()) {
		return;
	}
	Session.Players[i]->Slot.Status = status;
	if (pair && (Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION || Session.WOLWelcomeChoice == WOL_CHOICE_QUICK_MATCH || Session.WOLWelcomeChoice == WOL_CHOICE_QUICK_COOP) && !g_GameStartRequested && i == 1 && g_UserList.length() == 2) {
		User *temp, *head = NULL;
		User source;
		memset(&source, 0, sizeof(source));
		for (int k = 0; k < g_UserList.length(); k++) {
			g_UserList.get(source, k);
			temp = new User;
			*temp = source;
			temp->next = head;
			head = temp;
		}
		g_MatchFailureReason = MATCH_FAILURE_NONE;
		g_CurrentMatchmakingState = MATCH_STATE_STARTING;
		g_MatchStateTimeout = 90;
		g_MatchStateTimestamp = time(NULL);
		g_pChat->RequestGameStart(head);
		g_GameStartRequested = true;
		temp = head;
		while (temp) {
			head = temp->next;
			delete temp;
			temp = head;
		}
	}
	Draw_Player_List(0, false);
}

// FUNCTION: GAMEMD 0x0077EBA0
int __fastcall GetPlayerAccepted(Wstring const & who)
{
	Wstring name(who.length() > 0 ? who : g_NickName);
	Wstring lower = ((Wstring const &)name).toLower();
	if (Wstring_To_Wide(lower) == ((WideWstring const &)WideWstring(Session.GameName)).toLower()) {
		return 1;
	}
	int found = -1;
	for (int i = 0; i < Session.Players.Count(); i++) {
		Wstring slot_name = Narrow_Text(Session.Players[i]->Name);
		if (((Wstring const &)slot_name).toLower() == lower) {
			found = i;
		}
	}
	if (found != -1) {
		return Session.Players[found]->Slot.Status;
	}
	return -1;
}

int __fastcall Player_Side_Combo_ID(int slot);
int __fastcall Player_Color_Combo_ID(int slot);
int __fastcall Side_Combo_Data(HWND dialog, int id, int selection);
void __fastcall Fill_Side_Combo(HWND dialog, int id);
void __fastcall Fill_Observer_Combo(HWND dialog, int id);
void __fastcall Fill_Color_Combo(HWND dialog, int id);
void __fastcall Fill_Random_Color_Combo(HWND dialog, int id);
void __fastcall Select_Color_Combo(HWND dialog, int id, int wanted);
int __fastcall Player_Start_Combo_ID(int slot);
int __fastcall Player_Team_Combo_ID(int id);
void __fastcall Fill_Random_Start_Combo(HWND dialog, int id);
void __fastcall Fill_Observer_Team_Combo(HWND dialog, int id);
void __fastcall Fill_Start_Combo(HWND dialog, int id);
void __fastcall Fill_Team_Combo(HWND dialog, int id);
int __fastcall Slot_Control_Id(int kind);

// How long a ping may take before it counts as lost, in milliseconds.
#define PING_TIMEOUT	1000

// FUNCTION: GAMEMD 0x0077ED00
int __fastcall Assign_House_And_Color(Wstring const & who, int country, int color, int start, int team)
{
	int index = -1;
	Wstring lower = who.toLower();
	for (int j = 0; j < ARRAY_SIZE(Session.Slots); j++) {
		Wstring slot_name = Narrow_Text(Session.Slots[j]->Name);
		if (lower == ((Wstring const &)slot_name).toLower()) {
			index = j;
			break;
		}
	}
	int result = 0;
	if (index == -1) {
		return 0;
	}
	HWND dialog = WS_Find_Dialog(IDD_WOL_GAMEOPT);
	if (dialog == NULL) {
		dialog = WS_Find_Dialog(IDD_WOL_GUEST);
	}
	NodeNameType * slot = Session.Slots[index];
	if (slot->Get_Start() != start) {
		result = 1;
		slot->Set_Start(start);
	}
	if (Session.Slots[index]->Get_Team() != team) {
		result = 1;
		slot->Set_Team(team);
	}
	if (Session.Slots[index]->Get_Country() != country) {
		result = 1;
		slot->Set_Country(country);
		int combo = Player_Side_Combo_ID(index);
		int selection = Side_Combo_Data(dialog, combo, -1);
		if (country == LOBBY_OBSERVER) {
			if (selection != LOBBY_OBSERVER) {
				Fill_Observer_Combo(dialog, combo);
				Fill_Random_Start_Combo(dialog, Player_Start_Combo_ID(index));
				Fill_Observer_Team_Combo(dialog, Player_Team_Combo_ID(index));
				int item = Slot_Control_Id(index);
				SendMessage(GetDlgItem(dialog, item), OD_DRAWDISABLED, 0, TRUE);
				combo = Player_Color_Combo_ID(index);
				Fill_Random_Color_Combo(dialog, combo);
				Select_Color_Combo(dialog, combo, LOBBY_COLOR_OBSERVER);
			}
		} else if (selection == LOBBY_OBSERVER) {
			Fill_Side_Combo(dialog, combo);
			Fill_Start_Combo(dialog, Player_Start_Combo_ID(index));
			Fill_Team_Combo(dialog, Player_Team_Combo_ID(index));
			int item = Slot_Control_Id(index);
			SendMessage(GetDlgItem(dialog, item), OD_DRAWDISABLED, 0, FALSE);
			combo = Player_Color_Combo_ID(index);
			Fill_Color_Combo(dialog, combo);
			Select_Color_Combo(dialog, combo, LOBBY_RANDOM);
		}
		if (slot->Get_Country() == LOBBY_OBSERVER) {
			slot->Slot.ModeTeamIndex = MODE_TEAM_OBSERVER;
		}
	}
	if (Session.Slots[index]->Get_Color() != color) {
		slot->Set_Color(color);
	}
	if (Session.Slots[index] == Session.Players[0]) {
		Session.PrefColor = color;
	}
	Draw_Player_List(0, false);
	return result;
}

void __cdecl DebugString(char const * format, ...);

// FUNCTION: GAMEMD 0x0077EF90
bool __fastcall Request_Channel_List(unsigned int type, unsigned char ping)
{
	DebugString("Requesting channel list type = %d, ping = %d\n", type, ping);
	if (g_pChat->RequestChannelList(type, ping) != S_OK) {
		return false;
	}
	g_ChanListQueue.addTail(type);
	return true;
}

HANDLE g_WaitEventHandles[EV_COUNT];
extern unsigned int g_ActiveWaitFlags;
wchar_t g_LastErrorMessage[256];
void __fastcall Show_Wait_Window(int id, WideWstring const & text, char wait);

static inline void Focus_Chat_Input(void)
{
	HWND dialog = WS_Find_Dialog(IDD_WOL_WAITING);
	if (dialog) {
		g_ActiveWaitFlags &= ~WOL_WAIT_CHANNEL_LIST;
		if (g_ActiveWaitFlags == 0) {
			WS_Destroy_Dialog(dialog, 0);
		}
	}
	HWND top = WS_Top_Window();
	HWND input = GetDlgItem(top, IDC_INPUT);
	if (input) {
		SetFocus(input);
	}
}

// FUNCTION: GAMEMD 0x0077F120
bool Wait_For_Channel_List(void)
{
	Show_Wait_Window(WOL_WAIT_CHANNEL_LIST, StringTable::LoadString("TXT_REQ_CHANLIST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x8FA), false);
	int timeout = 0;
	DWORD index;
	bool ok;
	do {
		while ((index = WaitForMultipleObjects(EV_COUNT, g_WaitEventHandles, FALSE, 100)) == WAIT_TIMEOUT) {
			timeout += 100;
			if (timeout > 30000) {
				swprintf(g_LastErrorMessage, StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x903));
				SetEvent(g_WaitEventHandles[EV_ABORT]);
				return false;
			}
			WOL_Wait_Callback();
		}
		if (index == WAIT_FAILED) {
			Focus_Chat_Input();
			DebugString("WaitForMultipleObjects() failed in Get_Channel_List\n");
			return false;
		}
		if (index & 0x80) {
			index -= 0x80;
		}
		if (index >= EV_COUNT) {
			return false;
		}
		ResetEvent(g_WaitEventHandles[index]);
		if (index == EV_ERROR || index == EV_ABORT) {
			ok = false;
			break;
		}
		if (index == EV_CHAN_LIST) {
			ok = true;
			break;
		}
	} while (true);
	if (!ok) {
		Focus_Chat_Input();
		return false;
	}
	Focus_Chat_Input();
	return true;
}

void Reset_Wait_Events(void);

// FUNCTION: GAMEMD 0x0077F320
bool __fastcall Queue_Channel_List_Request(int type, unsigned char ping, bool wait)
{
	if (g_ChanListQueue.length() != 0) {
		if (!Wait_For_Channel_List()) {
			return false;
		}
	}
	Reset_Wait_Events();
	if (!Request_Channel_List(type, ping)) {
		SetEvent(g_WaitEventHandles[EV_ABORT]);
		return false;
	}
	if (wait) {
		return Wait_For_Channel_List();
	}
	return true;
}

// FUNCTION: GAMEMD 0x0077F520
bool __fastcall Request_Chat_Channel_List(bool wait)
{
	return Queue_Channel_List_Request(CHANNELTYPE_CHAT, 0, wait);
}

// FUNCTION: GAMEMD 0x0077F710
bool __fastcall Request_Game_Channel_List(unsigned char ping, bool wait)
{
	return Queue_Channel_List_Request(CHANNELTYPE_GAME, ping, wait);
}

int g_NextWDTStatePollTime;
unsigned int g_LastChannelLocaleRequestTime;
unsigned int g_LastWDTUserTeamRequestTime;

extern Dictionary<Wstring, Ladder> * g_ActiveLadder;
int g_InstalledLadderSKU;
int g_SelectedLadderSKU;
extern int g_GameSKU;
Channel s_TempChannel;
Server g_WDTServer;
extern int WDT_TERRITORY_LOBBY_INDEXES[WOL_LOBBY_NUM];
extern char g_OwnSquadName[0x29];
int g_CurrentServerIndex;
int g_TargetServerIndex;
extern char g_IgnoreNetStatus;
extern bool g_PlayingNetGame;
extern bool g_ConnectionLost;
extern char g_ShowMOTD;
extern int g_ServerType;
extern int g_SuspendChatPump;
extern int g_LastChatListTime;
int g_LastGameListTime;
wchar_t const * g_Lobbies[WOL_LOBBY_NUM];
extern DWORD g_dwChatAdvise;
extern DWORD g_dwNetUtilAdvise;
extern DWORD g_dwDownloadAdvise;
extern int g_SquadInfoRequests;
extern int g_RequestingOwnSquadInfo;
extern int g_OwnSquadID;
extern int g_ChannelCount;
extern int g_LadderPos;
extern int g_JoinLobbyNow;
extern int g_GameStarted;
extern int g_UserAge;
extern int g_UserConsent;
extern int CurrentManglerServer;

void __fastcall PumpGameopts(bool force, bool now);
void Call_Back(void);
bool Handle_Preview_Download(void);
bool Get_WDT_State_Silent(void);

int WS_Top_Window_ID(void);
void Title_Screen_Restore(bool force);
BOOL __fastcall Peek_Windows_Message(MSG * message, HWND window, UINT first, UINT last, UINT flags);
extern int MessageLoopCount;
extern int prev_exinfo;
extern int prev_ping;
extern bool g_StartGameRunning;
extern bool g_StartGameReceived;
void __fastcall Set_Match_State(int state, int timeout, int result);
void Start_Game_Now(void);

// FUNCTION: GAMEMD 0x0077F900
bool WOL_Wait_Callback(void)
{
	Title_Screen_Restore(false);
	MSG msg;
	int counter = 0;
	MessageLoopCount++;
	while (Peek_Windows_Message(&msg, NULL, 0, 0, PM_REMOVE)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
		counter++;
		if (counter == 100) break;
	}
	if (Is_Matchmaking_Session() && g_MatchStateTimeout != -1 && g_CurrentMatchmakingState != MATCH_STATE_IDLE && g_CurrentMatchmakingState != MATCH_STATE_FAILED && g_CurrentMatchmakingState != MATCH_STATE_FINISHED) {
		if ((unsigned)(time(NULL) - g_MatchStateTimestamp) > (unsigned)g_MatchStateTimeout) {
			if (g_CurrentMatchmakingState != MATCH_STATE_SEARCHING) {
				if (g_CurrentMatchmakingState >= MATCH_STATE_JOIN_CHANNEL && g_CurrentMatchmakingState <= MATCH_STATE_REQUESTED) {
					Set_Match_State(MATCH_STATE_FAILED, -1, MATCH_FAILURE_TIMEOUT);
				} else {
					PMessagePrintf(0x20C0FF, StringTable::LoadString("WOL:MatchTimeout", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x97A));
					Set_Match_State(MATCH_STATE_JOIN_CHANNEL, 30, MATCH_FAILURE_NONE);
				}
				SetEvent(g_WaitEventHandles[EV_ERROR]);
			} else {
				Set_Match_State(MATCH_STATE_SEARCHING, 180, MATCH_FAILURE_NONE);
			}
		}
	}
	WS_Top_Window_ID();
	if (g_WDTTeamLookupQueue.length() > 200) {
		g_WDTTeamLookupQueue.clear();
	}
	if (g_LastWDTUserTeamRequestTime < (unsigned)time(0) - 2 && g_WDTTeamLookupQueue.length() > 65 ||
		g_LastWDTUserTeamRequestTime < (unsigned)time(0) - 3 && g_WDTTeamLookupQueue.length() > 10 ||
		g_LastWDTUserTeamRequestTime < (unsigned)time(0) - 15 && g_WDTTeamLookupQueue.length() > 0) {
		User * list = NULL;
		User * last_user = NULL;
		for (int i = 0; i < 10; i++) {
			if (g_WDTTeamLookupQueue.length() > 0) {
				User * new_user = new User;
				memset(new_user, 0, sizeof(User));
				Wstring name;
				g_WDTTeamLookupQueue.removeTail(name);
				char * rawName = name.get();
				if (strlen(rawName) > MAX_USERNAME_LEN - 1) rawName[MAX_USERNAME_LEN - 1] = '\0';
				strcpy((char *)new_user->name, rawName);
				if (last_user == NULL) list = new_user;
				else last_user->next = new_user;
				last_user = new_user;
			} else break;
		}
		if (g_pChat != NULL) g_pChat->RequestUserTeam(list);
		User * d = list;
		while (d != NULL) {
			User * next = d->next;
			delete d;
			d = next;
		}
		g_LastWDTUserTeamRequestTime = time(0);
	}
	if (g_UserLocaleLookupQueue.length() > 200) {
		g_UserLocaleLookupQueue.clear();
	}
	if (g_LastChannelLocaleRequestTime < (unsigned)time(0) - 2 && g_UserLocaleLookupQueue.length() > 65 ||
		g_LastChannelLocaleRequestTime < (unsigned)time(0) - 3 && g_UserLocaleLookupQueue.length() > 10 ||
		g_LastChannelLocaleRequestTime < (unsigned)time(0) - 15 && g_UserLocaleLookupQueue.length() > 0) {
		User * list = NULL;
		User * last_user = NULL;
		for (int i = 0; i < 10; i++) {
			if (g_UserLocaleLookupQueue.length() > 0) {
				User * new_user = new User;
				memset(new_user, 0, sizeof(User));
				Wstring name;
				g_UserLocaleLookupQueue.removeTail(name);
				char * rawName = name.get();
				if (strlen(rawName) > MAX_USERNAME_LEN - 1) rawName[MAX_USERNAME_LEN - 1] = '\0';
				strcpy((char *)new_user->name, rawName);
				if (last_user == NULL) {
					list = new_user;
					last_user = new_user;
				} else {
					last_user->next = new_user;
					last_user = new_user;
				}
			} else break;
		}
		if (g_pChat != NULL) g_pChat->RequestUserLocale(list);
		User * d = list;
		while (d != NULL) {
			User * next = d->next;
			delete d;
			d = next;
		}
		g_LastChannelLocaleRequestTime = time(0);
	}
	if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION && time(NULL) > g_NextWDTStatePollTime) {
		g_NextWDTStatePollTime = time(0) + 30;
		Get_WDT_State_Silent();
	}
	if (g_pChat && g_SuspendChatPump == 0) g_pChat->PumpMessages();
	if (g_pNetUtil) g_pNetUtil->PumpMessages();
	if (g_pDownload) g_pDownload->PumpMessages();
	Call_Back();
	if (g_CurrentChannel.name[0] && g_CurrentChannel.type == CHANNELTYPE_GAME && g_IsChannelCreator) PumpGameopts(false, false);
	if (g_pChat != NULL && g_CurrentChannel.type != CHANNELTYPE_CHAT && g_IsChannelCreator) {
		if (time(NULL) - prev_exinfo > 10) {
			char info[80];
			memset(info, 0, sizeof(info));
			Encode_Channel_ExInfo(info);
			info[40] = 0;
			g_pChat->SetChannelExInfo(info);
			prev_exinfo = time(NULL);
		}
	}
	if (g_GameStarted != GAME_START_DONE) {
		if (g_pChat && g_CurrentChannel.type != CHANNELTYPE_CHAT && time(NULL) - prev_ping > 10) {
			Wstring self = ((Wstring const &)g_NickName).toLower();
			if (!Is_Matchmaking_Session()) {
				User user;
				int handle;
				for (int i = 0; i < g_UserList.length(); i++) {
					g_UserList.get(user, i);
					Wstring name((char *)user.name);
					bool is_self = self == ((Wstring const &)name).toLower();
					if (is_self) continue;
					in_addr address;
					address.s_addr = user.ipaddr;
					if (user.ipaddr != 0) {
						g_pNetUtil->RequestPing(inet_ntoa(address), PING_TIMEOUT, &handle);
					}
				}
			}
			prev_ping = time(NULL);
		}
	}
	if (g_GameStarted == GAME_START_DONE && g_StartGameReceived && !g_StartGameRunning) Start_Game_Now();
	Handle_Preview_Download();
	return false;
}

// FUNCTION: GAMEMD 0x00780110
void Reset_WOL_Globals(void)
{
	g_PlayerProfile = Load_Default_Profile();
	g_UserChannels.clear();
	g_GameChannelList.clear();
	g_UserList.clear();
	g_WDTTeamLookupQueue.clear();
	g_WDTTeams.clear();
	g_UserLocaleLookupQueue.clear();
	g_UserLocales.clear();
	g_NextWDTStatePollTime = time(NULL) + 86400;
	g_LastChannelLocaleRequestTime = 0;
	g_LastWDTUserTeamRequestTime = 0;
	g_BattleClansLadderDict.clear();
	g_WDTLadderDict.clear();
	g_BuddyChannels.clear();
	g_BuddyList.clear();
	g_BuddyRequests.clear();
	g_BuddyStatus.clear();
	if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
		int sku = WORLDDOM_SKU;
		g_InstalledLadderSKU = sku;
		g_SelectedLadderSKU = sku;
		g_ActiveLadder = &g_WDTLadderDict;
	} else {
		int sku = g_GameSKU;
		g_InstalledLadderSKU = sku;
		g_SelectedLadderSKU = sku;
		g_ActiveLadder = &g_GeneralLadderDict;
	}
	memset(&g_CurrentChannel, 0, sizeof(g_CurrentChannel));
	memset(&s_TempChannel, 0, sizeof(s_TempChannel));
	memset(&PlayerState.GameServer, 0, sizeof(PlayerState.GameServer));
	memset(&g_WDTServer, 0, sizeof(g_WDTServer));
	g_LastErrorMessage[0] = 0;
	g_MatchFailureReason = MATCH_FAILURE_NONE;
	g_CurrentMatchmakingState = MATCH_STATE_IDLE;
	g_MatchStateTimeout = -1;
	g_MatchStateTimestamp = time(NULL);
	g_CurrentServerIndex = 0;
	g_TargetServerIndex = 0;
	g_IsChannelCreator = 0;
	g_ActiveWaitFlags = 0;
	g_GameStartRequested = false;
	g_IgnoreNetStatus = false;
	g_ShowMOTD = true;
	g_MessageOfTheDay.clear();
	memset(g_WaitEventHandles, 0, sizeof(g_WaitEventHandles));
	g_PlayingNetGame = false;
	g_ConnectionLost = false;
	g_ServerType = -1;
	g_SuspendChatPump = 0;
	g_LastChatListTime = -1;
	g_LastGameListTime = -1;
	g_Lobbies[0] = StringTable::LoadString("TXT_LOB_1", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC0);
	g_Lobbies[1] = StringTable::LoadString("TXT_LOB_2", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC1);
	g_Lobbies[2] = StringTable::LoadString("TXT_LOB_3", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC2);
	g_Lobbies[3] = StringTable::LoadString("TXT_LOB_4", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC3);
	g_Lobbies[4] = StringTable::LoadString("TXT_LOB_5", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC4);
	g_Lobbies[5] = StringTable::LoadString("TXT_LOB_6", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC5);
	g_Lobbies[6] = StringTable::LoadString("TXT_LOB_7", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC6);
	g_Lobbies[7] = StringTable::LoadString("TXT_LOB_8", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC7);
	memset(WDT_TERRITORY_LOBBY_INDEXES, -1, sizeof(WDT_TERRITORY_LOBBY_INDEXES));
	g_pChat = NULL;
	g_pNetUtil = NULL;
	g_pDownload = NULL;
	g_dwChatAdvise = 0;
	g_dwNetUtilAdvise = 0;
	g_dwDownloadAdvise = 0;
	g_SquadInfoRequests = 0;
	g_RequestingOwnSquadInfo = 0;
	memset(g_OwnSquadName, 0, sizeof(g_OwnSquadName));
	g_OwnSquadID = 0;
	g_ChannelCount = 0;
	g_LadderPos = 1;
	g_JoinLobbyNow = 0;
	g_ChanListQueue.clear();
	g_GameStarted = GAME_START_NONE;
	g_UserAge = 0;
	g_UserConsent = 0;
	g_RuleCRC = RulesClass::Get_Rule_Unique_ID();
	RulesClass::Load_Art_INI();
	g_ArtCRC = RulesClass::Get_Art_Unique_ID();
	g_AICRC = RulesClass::Get_AI_Unique_ID();
	CurrentManglerServer = 0;
}

int __fastcall Get_List_Item_Text(HWND list, int index, Wstring * text);
int __fastcall Clear_List_Box(HWND list);
int g_Col_LobbyName;
// FUNCTION: GAMEMD 0x007806C0
void Refresh_Lobby_List(void)
{
	HWND dialog = WS_Find_Dialog(IDD_WOL_CUSTOM_MATCH);
	if (!dialog) {
		return;
	}
	HWND list = GetDlgItem(dialog, IDC_CHANNELS);
	if (!list) {
		return;
	}
	Wstring top;
	int topIndex = SendMessage(list, LB_GETTOPINDEX, 0, 0);
	if (topIndex != LB_ERR) {
		Get_List_Item_Text(list, topIndex, &top);
	}
	SendMessage(list, OD_DISABLEPAINT, 0, TRUE);
	Clear_List_Box(list);
	int count = g_UserChannels.length();
	for (int i = 0; i < count; i++) {
		Channel chan;
		g_UserChannels.get(chan, i);
		if (strncmp((char *)chan.name, g_LobbyPrefix, strlen(g_LobbyPrefix)) == 0) {
			int number = atol((char *)chan.name + strlen(g_LobbyPrefix));
			bool current = strcmp((char *)chan.name, (char *)g_CurrentChannel.name) == 0;
			int copy = number / WOL_LOBBY_NUM;
			int slot = number % WOL_LOBBY_NUM;
			wchar_t info[80];
			if (copy == 0) {
				swprintf(info, L"%s  (%d)", g_Lobbies[slot], chan.currentUsers);
			} else {
				swprintf(info, L"%s_%d  (%d)", g_Lobbies[slot], copy + 1, chan.currentUsers);
			}
			int entries = SendMessage(list, LB_GETCOUNT, 0, 0);
			int pos;
			for (pos = 0; pos < entries; pos++) {
				int item = SendMessage(list, LB_GETITEMDATA, pos, 0);
				Channel other;
				g_UserChannels.get(other, item);
				if (atol((char *)other.name + strlen(g_LobbyPrefix)) > number) {
					break;
				}
			}
			int row = SendMessage(list, OD_INSERTSTRING, pos, (LPARAM)chan.name);
			SendMessage(list, LB_SETITEMDATA, row, i);
			OwnerDraw::CellData cell;
			cell.type = OwnerDraw::CellData::TEXT;
			cell.string.set(info);
			cell.hint.set(L"");
			SendMessage(list, OD_SETCELL, MAKEWPARAM(g_Col_LobbyName, row), (LPARAM)&cell);
			if (current) {
				SendMessage(list, LB_SETCURSEL, row, 0);
			}
		}
	}
	int found = SendMessage(list, OD_FINDSTRINGEXACT, 0, (LPARAM)top.text());
	if (found != LB_ERR) {
		SendMessage(list, LB_SETTOPINDEX, found, 0);
	}
	SendMessage(list, OD_DISABLEPAINT, 0, FALSE);
	InvalidateRect(list, NULL, FALSE);
}

// FUNCTION: GAMEMD 0x00780A00
WideWstring __fastcall Locale_Name(int locale)
{
	Wstring key = "WOL:Locale" + Wstring_FromInt(locale, 2);
	WideWstring name(StringTable::LoadString(key.get(), NULL, "D:\\ra2mdpost\\wonline.cpp", 0xB5D));
	if (locale < 0x25) {
		return name;
	}
	return name;
}

WideWstring __fastcall Wide_Prepend(wchar_t const * prefix, WideWstring const & text);
WideWstring __fastcall WideWstring_FromInt(int value);

// FUNCTION: GAMEMD 0x00780A90
WideWstring __fastcall User_Tooltip(User * user)
{
	Wstring name((char *)user->name);
	WideWstring text = Wstring_To_Wide(name) + L" : ";
	name.toLower();
	Ladder ladder;
	memset(&ladder, 0, sizeof(ladder));
	if (g_ActiveLadder && g_ActiveLadder->getValue(name, ladder)) {
		text += WideWstring(StringTable::LoadString("TXT_RANK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xB79)) + WideWstring(L" ") + WideWstring_FromInt(ladder.rung);
	} else {
		text += StringTable::LoadString("TXT_UNRANKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xB7B);
	}
	Wstring login((char *)user->squadname);
	if (login.length() == 0) {
		login = (char *)user->squadabbrev;
	}
	if (login.length() > 0) {
		text += Wide_Prepend(L": ", Wstring_To_Wide(login));
	}
	if (g_UserLocales.contains(name)) {
		if (g_pChat) {
			int locale = LOC_UNKNOWN;
			g_UserLocales.getValue(name, locale);
			if (locale) {
				text += Wide_Prepend(L" : ", Locale_Name(locale));
			}
		}
	}
	return text;
}

// FUNCTION: GAMEMD 0x00780D90
WideWstring __fastcall Get_Mission_Description(Wstring * file)
{
	if (strcmpi(file->text(), "RandMap.Sed") == 0) {
		return WideWstring(StringTable::LoadString("TXT_RANDOM_MAP_DESCRIPTION", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xB9A));
	}
	for (int i = 0; i < Session.Scenarios.Count(); i++) {
		MultiMission * map = Session.Scenarios[i];
		if (strcmpi(file->text(), map->Get_Filename()) == 0) {
			return WideWstring(map->Description());
		}
	}
	return WideWstring(L"");
}

// FUNCTION: GAMEMD 0x00780E30
WideWstring __fastcall Game_List_Row_Text(HWND list, int index)
{
	if (index == -1) {
		return WideWstring(StringTable::LoadString("STT:LobbyListGames", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xBAB));
	}
	Channel chan;
	memset(&chan, 0, sizeof(chan));
	int item = SendMessage(list, LB_GETITEMDATA, index, 0);
	if (item >= 0 && item < g_GameChannelList.length()) {
		g_GameChannelList.get(chan, item);
		Wstring name((char *)chan.name);
		name.truncate('\'');
		User user;
		memset(&user, 0, sizeof(user));
		strncpy((char *)user.name, name.get(), sizeof(user.name));
		WideWstring text = User_Tooltip(&user);
		text += WideWstring(L", ");
		if (chan.latency != -1) {
			wchar_t ping[64];
			swprintf(ping, StringTable::LoadString("MSG:PingInfo", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xBCD), chan.latency);
			text += ping;
		} else {
			text += StringTable::LoadString("TXT_UNKNOWN_PING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xBD0);
		}
		char details[0x84];
		strncpy(details, (char *)chan.exInfo, 0x80);
		int version = 0;
		int rules_hash = 0;
		int ai_players = 0;
		int seated_observer = 0;
		int observer_allowed = 0;
		Wstring file;
		Parse_Channel_Info(details, &version, &rules_hash, &ai_players, &seated_observer, &observer_allowed, &file);
		if (file.length() > 0) {
			WideWstring description = Get_Mission_Description(&file);
			if (description.length() > 0) {
				text += L", ";
				text += description;
			}
		}
		return text;
	}
	return WideWstring(StringTable::LoadString("STT:LobbyListGames", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xBB2));
}

// FUNCTION: GAMEMD 0x00781090
WideWstring __fastcall User_List_Row_Text(HWND list, int index)
{
	if (index == -1) {
		return WideWstring(StringTable::LoadString("STT:LobbyListUsers", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xBEA));
	}
	int item = SendMessage(list, LB_GETITEMDATA, index, 0);
	if (item >= 0 && item < g_UserList.length()) {
		User user;
		memset(&user, 0, sizeof(user));
		g_UserList.get(user, item);
		return User_Tooltip(&user);
	}
	return WideWstring(StringTable::LoadString("STT:LobbyListUsers", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xBEF));
}

extern int g_GameChannelListSortMode;

// FUNCTION: GAMEMD 0x00781130
bool __fastcall Is_Game_In_Sort_Pass(Channel * chan, int mode, int observer_allowed, int has_observer)
{
	int filter = g_GameChannelListSortMode;
	if ((filter == GAMESORT_PASSWORD && mode == 1) || (filter == GAMESORT_PASSWORD_REVERSED && mode == 0)) {
		if (chan->flags & CHAN_MODE_KEY) {
			return true;
		}
	}
	if ((filter == GAMESORT_PASSWORD && mode == 0) || (filter == GAMESORT_PASSWORD_REVERSED && mode == 1)) {
		if (!(chan->flags & CHAN_MODE_KEY)) {
			return true;
		}
	}
	if ((filter == GAMESORT_OBSERVER && mode == 1) || (filter == GAMESORT_OBSERVER_REVERSED && mode == 0)) {
		if (observer_allowed || has_observer) {
			return true;
		}
	}
	if ((filter == GAMESORT_OBSERVER && mode == 0) || (filter == GAMESORT_OBSERVER_REVERSED && mode == 1)) {
		if (!observer_allowed && !has_observer) {
			return true;
		}
	}
	if ((filter == GAMESORT_RESOLUTION && mode == 1) || (filter == GAMESORT_RESOLUTION_REVERSED && mode == 0)) {
		if ((chan->reserved >> 9) & 3) {
			return true;
		}
	}
	if ((filter == GAMESORT_RESOLUTION && mode == 0) || (filter == GAMESORT_RESOLUTION_REVERSED && mode == 1)) {
		if (!((chan->reserved >> 9) & 3)) {
			return true;
		}
	}
	if ((filter == GAMESORT_TOURNAMENT && mode == 1) || (filter == GAMESORT_TOURNAMENT_REVERSED && mode == 0)) {
		if (chan->tournament) {
			return true;
		}
	}
	if ((filter == GAMESORT_TOURNAMENT && mode == 0) || (filter == GAMESORT_TOURNAMENT_REVERSED && mode == 1)) {
		if (!chan->tournament) {
			return true;
		}
	}
	if ((filter == GAMESORT_BATTLECLAN && mode == 1) || (filter == GAMESORT_BATTLECLAN_REVERSED && mode == 0)) {
		if (Is_Channel_Flag_8(chan)) {
			return true;
		}
	}
	if ((filter == GAMESORT_BATTLECLAN && mode == 0) || (filter == GAMESORT_BATTLECLAN_REVERSED && mode == 1)) {
		if (!Is_Channel_Flag_8(chan)) {
			return true;
		}
	}
	if ((filter == GAMESORT_NORMAL && mode == 1) || (filter == GAMESORT_NORMAL_REVERSED && mode == 0)) {
		if (!Is_Channel_Tournament(chan)) {
			return true;
		}
	}
	if ((filter == GAMESORT_NORMAL && mode == 0) || (filter == GAMESORT_NORMAL_REVERSED && mode == 1)) {
		if (Is_Channel_Tournament(chan)) {
			return true;
		}
	}
	return false;
}

struct SortEntry {
	int Pad;
	int Key;
};

// FUNCTION: GAMEMD 0x00781380
int __cdecl Compare_Pings(SortEntry const * a, SortEntry const * b)
{
	int x = a->Key;
	int y = b->Key;
	if (x < y) {
		return x == -1 ? 1 : -1;
	}
	if (x > y) {
		return y == -1 ? -1 : 1;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007813B0
int __cdecl Compare_Pings_Reversed(SortEntry const * a, SortEntry const * b)
{
	int x = a->Key;
	int y = b->Key;
	if (x < y) {
		return 1;
	}
	if (x > y) {
		return -1;
	}
	return 0;
}

typedef int (__cdecl * CompareFn)(const void *, const void *);

// FUNCTION: GAMEMD 0x007813E0
void __fastcall Sort_Games_By_Ping(SortEntry * entries, bool descending)
{
	Channel chan;
	memset(&chan, 0, sizeof(chan));
	int count = g_GameChannelList.length();
	for (int i = 0; i < count; i++) {
		g_GameChannelList.get(chan, i);
		entries[i].Pad = i;
		entries[i].Key = chan.latency;
	}
	if (descending) {
		qsort(entries, count, sizeof(SortEntry), (CompareFn)Compare_Pings);
	} else {
		qsort(entries, count, sizeof(SortEntry), (CompareFn)Compare_Pings_Reversed);
	}
}

struct UserSort {
	int Index;
	char * Name;
	int Flag;
};

namespace Game { extern int ObserverMode; }

void __fastcall Refresh_Buddy_List(HWND dialog);

int g_Col_ChanName;
extern char g_GameListResetPending;
int g_Col_ChanIcon;
int g_Col_ChanPrivate;
int g_Col_GameObserver;
int g_Col_PingTime;

// FUNCTION: GAMEMD 0x00781480
void Refresh_Game_List(void)
{
	HWND dialog = WS_Find_Dialog(IDD_WOL_CUSTOM_MATCH);
	if (dialog == NULL) {
		return;
	}
	HWND list = GetDlgItem(dialog, IDC_GAMES);
	if (list == NULL) {
		return;
	}
	Wstring selected;
	int cur = SendMessage(list, LB_GETCURSEL, 0, 0);
	if (cur != LB_ERR) {
		Get_List_Item_Text(list, cur, &selected);
	}
	Wstring top;
	int topIndex = SendMessage(list, LB_GETTOPINDEX, 0, 0);
	if (topIndex != LB_ERR) {
		Get_List_Item_Text(list, topIndex, &top);
	}
	SendMessage(list, OD_DISABLEPAINT, 0, TRUE);
	g_GameListResetPending = true;
	SendMessage(list, LB_RESETCONTENT, 0, 0);
	int filter = g_GameChannelListSortMode;
	int count = g_GameChannelList.length();
	int passes = 1;
	if (filter == GAMESORT_PASSWORD || filter == GAMESORT_PASSWORD_REVERSED || filter == GAMESORT_TOURNAMENT || filter == GAMESORT_TOURNAMENT_REVERSED || filter == GAMESORT_BATTLECLAN || filter == GAMESORT_BATTLECLAN_REVERSED || filter == GAMESORT_RESOLUTION || filter == GAMESORT_RESOLUTION_REVERSED || filter == GAMESORT_OBSERVER || filter == GAMESORT_OBSERVER_REVERSED || filter == GAMESORT_NORMAL || filter == GAMESORT_NORMAL_REVERSED) {
		passes = 2;
	}
	SortEntry * entries = new SortEntry[count];
	Channel chan;
	if (entries == NULL) {
		g_GameChannelListSortMode = GAMESORT_ALPHA;
	}
	if (g_GameChannelListSortMode == GAMESORT_PING_REVERSED) {
		int n = g_GameChannelList.length();
		memset(&chan, 0, sizeof(chan));
		for (int i = 0; i < n; i++) {
			g_GameChannelList.get(chan, i);
			int ping = chan.latency;
			entries[i].Pad = i;
			entries[i].Key = ping;
		}
		qsort(entries, n, sizeof(entries[0]), (CompareFn)Compare_Pings_Reversed);
	} else {
		int n = g_GameChannelList.length();
		memset(&chan, 0, sizeof(chan));
		for (int i = 0; i < n; i++) {
			g_GameChannelList.get(chan, i);
			int ping = chan.latency;
			entries[i].Pad = i;
			entries[i].Key = ping;
		}
		qsort(entries, n, sizeof(entries[0]), (CompareFn)Compare_Pings);
	}

	for (int pass = 0; pass < 2; pass++) {
		for (int k = 0; k < passes; k++) {
			for (int j = 0; j < count; j++) {
				memset(&chan, 0, sizeof(chan));
				int idx = j;
				if (g_GameChannelListSortMode != GAMESORT_ALPHA_REVERSED) {
					if (g_GameChannelListSortMode != GAMESORT_ALPHA) {
						int s = entries[j].Pad;
						if (s >= 0 && s < count) {
							idx = s;
						}
					}
				} else {
					idx = count - 1 - j;
				}
				g_GameChannelList.get(chan, idx);
				if (Is_Channel_Flag_11(&chan) || Is_Channel_Flag_12(&chan)) {
					continue;
				}
				char details[132];
				strncpy(details, (char *)chan.exInfo, 0x80);
				int version = 0;
				int rules_hash = 0;
				int ai_players = 0;
				int seated_observer = 0;
				int observer_allowed = 0;
				Wstring file;
				Parse_Channel_Info(details, &version, &rules_hash, &ai_players, &seated_observer, &observer_allowed, &file);
				int players = chan.currentUsers - seated_observer + ai_players;
				int maxplayers = chan.maxUsers - ((seated_observer != 0 || observer_allowed != 0) ? 1 : 0);
				if (Game::ObserverMode) {
					if (observer_allowed != 0 && seated_observer == 0) {
						if (pass != 0) continue;
					} else {
						if (pass != 1) continue;
					}
				} else {
					if (players == maxplayers) {
						if (pass != 1) continue;
					} else {
						if (pass != 0) continue;
					}
				}
				if (Is_Game_In_Sort_Pass(&chan, k, observer_allowed, seated_observer)) {
					continue;
				}
				wchar_t text[80];
				swprintf(text, L"%hs %d/%d", chan.name, players, maxplayers);
				int row = SendMessage(list, OD_INSERTSTRING, -1, (LPARAM)chan.name);
				SendMessage(list, LB_SETITEMDATA, row, idx);
				OwnerDraw::CellData cell;
				cell.type = OwnerDraw::CellData::TEXT;
				cell.string.set(text);
				cell.hint.set(L"");
				cell.color = ColorSystem;
				if (Game::ObserverMode) {
					if (observer_allowed == 0 || seated_observer != 0) {
						cell.color = ColorNoJoin;
					}
				} else if (players == maxplayers) {
					cell.color = ColorNoJoin;
				}
				SendMessage(list, OD_SETCELL, MAKEWPARAM(g_Col_ChanName, row), (LPARAM)&cell);

				cell.type = OwnerDraw::CellData::INVALID;
				cell.hint.set(L"");
				cell.type = OwnerDraw::CellData::SURFACE;
				cell.hint.set(L"");
				if (Is_Channel_Flag_8(&chan)) {
					cell.surf = SurfaceCache.GetSurface("wolclan.pcx", NULL);
					cell.hint.set(StringTable::LoadString("TXT_BATTLECLAN_GAME", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xD17));
				} else if (Is_Channel_Tournament(&chan)) {
					cell.surf = SurfaceCache.GetSurface("woltrny.pcx", NULL);
					cell.hint.set(StringTable::LoadString("TXT_TOURNAMENT_GAME", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xD1C));
				} else {
					cell.surf = SurfaceCache.GetSurface("gt18.pcx", NULL);
					cell.hint.set(L"");
				}
				SendMessage(list, OD_SETCELL, MAKEWPARAM(g_Col_ChanIcon, row), (LPARAM)&cell);

				cell.type = OwnerDraw::CellData::SURFACE;
				cell.hint.set(L"");
				if (chan.flags & CHAN_MODE_KEY) {
					cell.surf = SurfaceCache.GetSurface("wolpriv.pcx", NULL);
					cell.hint.set(StringTable::LoadString("TXT_GAME_PASSWORD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xD2A));
				} else {
					cell.type = OwnerDraw::CellData::INVALID;
					cell.hint.set(L"");
				}
				SendMessage(list, OD_SETCELL, MAKEWPARAM(g_Col_ChanPrivate, row), (LPARAM)&cell);

				cell.type = OwnerDraw::CellData::INVALID;
				cell.string.set(L"");
				cell.hint.set(L"");
				if ((chan.reserved >> 9) & 3) {
					if (seated_observer == 0 && observer_allowed != 0) {
						cell.type = OwnerDraw::CellData::SURFACE;
						cell.surf = SurfaceCache.GetSurface("wolrslkob.pcx", NULL);
					} else {
						cell.type = OwnerDraw::CellData::SURFACE;
						cell.surf = SurfaceCache.GetSurface("wolreslk.pcx", NULL);
					}
				} else if (seated_observer == 0 && observer_allowed != 0) {
					cell.type = OwnerDraw::CellData::SURFACE;
					cell.surf = SurfaceCache.GetSurface("wolob.pcx", NULL);
				}
				SendMessage(list, OD_SETCELL, MAKEWPARAM(g_Col_GameObserver, row), (LPARAM)&cell);

				if (chan.latency == -1) {
					cell.type = OwnerDraw::CellData::TEXT;
					cell.string.set(L"???");
				} else {
					cell.pingtime = chan.latency;
					cell.type = OwnerDraw::CellData::PING;
				}
				swprintf(text, StringTable::LoadString("WOL:GamePing", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xD52), chan.latency);
				cell.hint.set(text);
				SendMessage(list, OD_SETCELL, MAKEWPARAM(g_Col_PingTime, row), (LPARAM)&cell);
			}
		}
	}
	if (entries != NULL) {
		delete entries;
	}
	int found = SendMessage(list, OD_FINDSTRINGEXACT, 0, (LPARAM)selected.text());
	SendMessage(list, LB_SETCURSEL, found, 0);
	found = SendMessage(list, OD_FINDSTRINGEXACT, 0, (LPARAM)top.text());
	if (found != LB_ERR) {
		SendMessage(list, LB_SETTOPINDEX, found, 0);
	}
	SendMessage(list, OD_DISABLEPAINT, 0, FALSE);
	InvalidateRect(list, NULL, FALSE);
	if (dialog == WS_Top_Window()) {
		SetFocus(GetDlgItem(dialog, IDC_INPUT));
	}
}

// FUNCTION: GAMEMD 0x00781CC0
int __cdecl Compare_Users_By_Name(UserSort const * a, UserSort const * b)
{
	if (a->Flag != b->Flag) {
		return a->Flag ? -1 : 1;
	}
	return strcmpi(a->Name, b->Name);
}

// FUNCTION: GAMEMD 0x00781CF0
int __cdecl Compare_Users_By_Name_Reversed(UserSort const * a, UserSort const * b)
{
	if (a->Flag != b->Flag) {
		return a->Flag ? -1 : 1;
	}
	return strcmpi(b->Name, a->Name);
}

// FUNCTION: GAMEMD 0x00781D20
void __fastcall Sort_Users_By_Name(bool ascending)
{
	ArrayList<User> copy;
	int count = g_UserList.length();
	UserSort * sorted = new UserSort[count];
	if (!sorted) {
		return;
	}
	User temp;
	memset(&temp, 0, sizeof(temp));
	for (int i = 0; i < count; i++) {
		g_UserList.get(temp, i);
		sorted[i].Index = i;
		sorted[i].Name = new char[10];
		if (!sorted[i].Name) {
			return;
		}
		strcpy(sorted[i].Name, (char *)temp.name);
		sorted[i].Flag = temp.flags & CHAT_USER_CHANNELOWNER;
		copy.addTail(temp);
	}
	g_UserList.clear();
	if (ascending) {
		qsort(sorted, count, sizeof(UserSort), (CompareFn)Compare_Users_By_Name);
	} else {
		qsort(sorted, count, sizeof(UserSort), (CompareFn)Compare_Users_By_Name_Reversed);
	}
	int k;
	for (k = 0; k < count; k++) {
		copy.get(temp, sorted[k].Index);
		g_UserList.addTail(temp);
	}
	copy.clear();
	for (k = 0; k < count; k++) {
		if (sorted[k].Name) {
			delete sorted[k].Name;
		}
	}
	delete sorted;
}

// FUNCTION: GAMEMD 0x00781FB0
void __fastcall Insert_User_By_Name(User * user, bool ascending)
{
	User temp;
	memset(&temp, 0, sizeof(temp));
	int count = g_UserList.length();
	if (count == 0) {
		g_UserList.addTail(*user);
		return;
	}
	int owners = 0;
	g_UserList.get(temp, 0);
	while (temp.flags & CHAT_USER_CHANNELOWNER) {
		if (owners >= count) {
			break;
		}
		owners++;
		g_UserList.get(temp, owners);
	}
	int pos;
	if (user->flags & CHAT_USER_CHANNELOWNER) {
		pos = 0;
		g_UserList.get(temp, 0);
		if (ascending) {
			while (pos < owners) {
				if (strcmpi((char *)temp.name, (char *)user->name) >= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		} else {
			while (pos < owners) {
				if (strcmpi((char *)temp.name, (char *)user->name) <= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		}
		g_UserList.add(*user, pos);
	} else {
		pos = owners;
		g_UserList.get(temp, owners);
		if (ascending) {
			while (pos < count) {
				if (strcmpi((char *)temp.name, (char *)user->name) >= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		} else {
			while (pos < count) {
				if (strcmpi((char *)temp.name, (char *)user->name) <= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		}
		g_UserList.add(*user, pos);
	}
}

int __cdecl Compare_Squads(const char * a, const char * b);
int __cdecl Compare_Squads_Reversed(const char * a, const char * b);

// FUNCTION: GAMEMD 0x00782320
void __fastcall Insert_User_By_Rank(User * user, bool ascending)
{
	Wstring name;
	Ladder ladder;
	memset(&ladder, 0, sizeof(ladder));
	int rank = -1;
	name.set((char const *)user->name);
	name.toLower();
	if (g_ActiveLadder && g_ActiveLadder->getValue(name, ladder)) {
		rank = ladder.rung;
	}

	User temp;
	memset(&temp, 0, sizeof(temp));
	int count = g_UserList.length();
	if (count == 0) {
		g_UserList.addTail(*user);
		return;
	}

	int owners = 0;
	g_UserList.get(temp, 0);
	while ((temp.flags & CHAT_USER_CHANNELOWNER) && owners < count) {
		owners++;
		g_UserList.get(temp, owners);
	}

	int pos;
	int other_rank;
	if (user->flags & CHAT_USER_CHANNELOWNER) {
		pos = 0;
		g_UserList.get(temp, 0);
		name.set((char const *)temp.name);
		name.toLower();
		other_rank = -1;
		if (g_ActiveLadder && g_ActiveLadder->getValue(name, ladder)) {
			other_rank = ladder.rung;
		}

		if (ascending) {
			while (pos < owners) {
				if (!((other_rank < rank && other_rank > 0)
					  || (rank == -1 && other_rank > 0))) break;
				pos++;
				g_UserList.get(temp, pos);
				name.set((char const *)temp.name);
				name.toLower();
				other_rank = -1;
				if (g_ActiveLadder
					&& g_ActiveLadder->getValue(name, ladder)) {
					other_rank = ladder.rung;
				}
			}
		} else {
			while (pos < owners) {
				if (!((other_rank > rank && other_rank > 0)
					  || (rank == -1 && other_rank > 0))) break;
				pos++;
				g_UserList.get(temp, pos);
				name.set((char const *)temp.name);
				name.toLower();
				other_rank = -1;
				if (g_ActiveLadder
					&& g_ActiveLadder->getValue(name, ladder)) {
					other_rank = ladder.rung;
				}
			}
		}

		while (pos < owners) {
			if (rank != other_rank) break;
			if (strcmpi((char const *)temp.name,
						(char const *)user->name) >= 0) break;
			pos++;
			g_UserList.get(temp, pos);
			name.set((char const *)temp.name);
			name.toLower();
			other_rank = -1;
			if (g_ActiveLadder
				&& g_ActiveLadder->getValue(name, ladder)) {
				other_rank = ladder.rung;
			}
		}
	} else {
		pos = owners;
		g_UserList.get(temp, owners);
		name.set((char const *)temp.name);
		name.toLower();
		other_rank = -1;
		if (g_ActiveLadder && g_ActiveLadder->getValue(name, ladder)) {
			other_rank = ladder.rung;
		}

		if (ascending) {
			while (pos < count) {
				if (!((other_rank < rank && other_rank > 0)
					  || (rank == -1 && other_rank > 0))) break;
				pos++;
				g_UserList.get(temp, pos);
				name.set((char const *)temp.name);
				name.toLower();
				other_rank = -1;
				if (g_ActiveLadder
					&& g_ActiveLadder->getValue(name, ladder)) {
					other_rank = ladder.rung;
				}
			}
		} else {
			while (pos < count) {
				if (!((other_rank > rank && other_rank > 0)
					  || (rank == -1 && other_rank > 0))) break;
				pos++;
				g_UserList.get(temp, pos);
				name.set((char const *)temp.name);
				name.toLower();
				other_rank = -1;
				if (g_ActiveLadder
					&& g_ActiveLadder->getValue(name, ladder)) {
					other_rank = ladder.rung;
				}
			}
		}

		while (pos < count) {
			if (rank != other_rank) break;
			if (strcmpi((char const *)temp.name,
						(char const *)user->name) >= 0) break;
			pos++;
			g_UserList.get(temp, pos);
			name.set((char const *)temp.name);
			name.toLower();
			other_rank = -1;
			if (g_ActiveLadder
				&& g_ActiveLadder->getValue(name, ladder)) {
				other_rank = ladder.rung;
			}
		}
	}

	g_UserList.add(*user, pos);
}

// FUNCTION: GAMEMD 0x00782BB0
void __fastcall Insert_User_By_Squad(User * user, bool ascending)
{
	int count = g_UserList.length();
	User temp;
	memset(&temp, 0, sizeof(temp));
	if (count == 0) {
		g_UserList.addTail(*user);
		return;
	}
	int owners = 0;
	g_UserList.get(temp, 0);
	while (temp.flags & CHAT_USER_CHANNELOWNER) {
		if (owners >= count) {
			break;
		}
		owners++;
		g_UserList.get(temp, owners);
	}
	int pos;
	if (user->flags & CHAT_USER_CHANNELOWNER) {
		pos = 0;
		g_UserList.get(temp, 0);
		if (ascending) {
			while (pos < owners) {
				if (Compare_Squads((char const *)temp.squadabbrev, (char const *)user->squadabbrev) >= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		} else {
			while (pos < owners) {
				if (Compare_Squads_Reversed((char const *)temp.squadabbrev, (char const *)user->squadabbrev) >= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		}
		while (pos < owners) {
			if (Compare_Squads_Reversed((char const *)temp.squadabbrev, (char const *)user->squadabbrev) != 0) {
				break;
			}
			if (strcmpi((char const *)temp.name, (char const *)user->name) >= 0) {
				break;
			}
			pos++;
			g_UserList.get(temp, pos);
		}
	} else {
		pos = owners;
		g_UserList.get(temp, owners);
		if (ascending) {
			while (pos < count) {
				if (Compare_Squads((char const *)temp.squadabbrev, (char const *)user->squadabbrev) >= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		} else {
			while (pos < count) {
				if (Compare_Squads_Reversed((char const *)temp.squadabbrev, (char const *)user->squadabbrev) >= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		}
		while (pos < count) {
			if (Compare_Squads_Reversed((char const *)temp.squadabbrev, (char const *)user->squadabbrev) != 0) {
				break;
			}
			if (strcmpi((char const *)temp.name, (char const *)user->name) >= 0) {
				break;
			}
			pos++;
			g_UserList.get(temp, pos);
		}
	}
	g_UserList.add(*user, pos);
}

extern int g_UserListSortMode;

// FUNCTION: GAMEMD 0x00783070
void __fastcall Insert_User(User * user)
{
	int mode = g_UserListSortMode;
	if (mode == USERSORT_NAME_REVERSED) {
		Insert_User_By_Name(user, false);
	} else if (mode == USERSORT_RANK) {
		Insert_User_By_Rank(user, true);
	} else if (mode == USERSORT_RANK_REVERSED) {
		Insert_User_By_Rank(user, false);
	} else if (mode == USERSORT_SQUAD) {
		Insert_User_By_Squad(user, true);
	} else if (mode == USERSORT_SQUAD_REVERSED) {
		Insert_User_By_Squad(user, false);
	} else {
		Insert_User_By_Name(user, true);
	}
}

struct UserRank {
	int Index;
	int Key;
	int Flag;
};

// FUNCTION: GAMEMD 0x007830C0
int __cdecl Compare_Users_By_Rank(UserRank const * a, UserRank const * b)
{
	if (a->Flag != b->Flag) {
		return a->Flag ? -1 : 1;
	}
	if (a->Key < b->Key) {
		return a->Key == -1 ? 1 : -1;
	}
	if (a->Key > b->Key) {
		return b->Key == -1 ? -1 : 1;
	}
	User first;
	User second;
	memset(&first, 0, sizeof(first));
	memset(&second, 0, sizeof(second));
	g_UserList.get(first, a->Index);
	g_UserList.get(second, b->Index);
	return strcmpi((char *)first.name, (char *)second.name);
}

// FUNCTION: GAMEMD 0x007831A0
int __cdecl Compare_Users_By_Rank_Reversed(UserRank const * a, UserRank const * b)
{
	if (a->Flag != b->Flag) {
		return a->Flag ? -1 : 1;
	}
	if (a->Key > b->Key) {
		return -1;
	}
	if (a->Key < b->Key) {
		return 1;
	}
	User first;
	User second;
	memset(&first, 0, sizeof(first));
	memset(&second, 0, sizeof(second));
	g_UserList.get(first, a->Index);
	g_UserList.get(second, b->Index);
	return strcmpi((char *)first.name, (char *)second.name);
}

// FUNCTION: GAMEMD 0x00783270
void __fastcall Sort_Users_By_Rank(bool ascending)
{
	ArrayList<User> copy;
	int count = g_UserList.length();
	UserRank * sorted = new UserRank[count];
	if (!sorted) {
		return;
	}
	User temp;
	memset(&temp, 0, sizeof(temp));
	for (int i = 0; i < count; i++) {
		g_UserList.get(temp, i);
		sorted[i].Index = i;
		sorted[i].Key = -1;
		Wstring name;
		Ladder info;
		memset(&info, 0, sizeof(info));
		name.set((char *)temp.name);
		name.toLower();
		if (g_ActiveLadder && g_ActiveLadder->getValue(name, info)) {
			sorted[i].Key = info.rung;
		}
		sorted[i].Flag = temp.flags & CHAT_USER_CHANNELOWNER;
		copy.addTail(temp);
	}
	if (ascending) {
		qsort(sorted, count, sizeof(UserRank), (CompareFn)Compare_Users_By_Rank);
	} else {
		qsort(sorted, count, sizeof(UserRank), (CompareFn)Compare_Users_By_Rank_Reversed);
	}
	g_UserList.clear();
	for (int k = 0; k < count; k++) {
		copy.get(temp, sorted[k].Index);
		g_UserList.addTail(temp);
	}
	copy.clear();
	delete sorted;
}

// FUNCTION: GAMEMD 0x00783520
int __cdecl Compare_Squads(const char * a, const char * b)
{
	int la = strlen(a);
	int lb = strlen(b);
	if (la && lb) {
		return strcmpi(a, b);
	}
	if (la > 0) {
		return -1;
	}
	if (lb > 0) {
		return 1;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x00783570
int __cdecl Compare_Squads_Reversed(const char * a, const char * b)
{
	int la = strlen(a);
	int lb = strlen(b);
	if (la && lb) {
		return strcmpi(b, a);
	}
	if (la > 0) {
		return -1;
	}
	if (lb > 0) {
		return 1;
	}
	return 0;
}

static inline int Compare_User_Names(UserSort const * a, UserSort const * b)
{
	char * bn = b->Name;
	char * an = a->Name;
	int la = strlen(an);
	int lb = strlen(bn);
	int r = 0;
	if (la && lb) {
		r = strcmpi(an, bn);
	} else {
		if (la > 0) {
			return -1;
		}
		if (lb > 0) {
			return 1;
		}
	}
	if (r == 0) {
		User first;
		User second;
		memset(&first, 0, sizeof(first));
		memset(&second, 0, sizeof(second));
		g_UserList.get(first, a->Index);
		g_UserList.get(second, b->Index);
		r = strcmpi((char *)first.name, (char *)second.name);
	}
	return r;
}

// FUNCTION: GAMEMD 0x007835C0
int __cdecl Compare_Users_By_Squad(UserSort const * a, UserSort const * b)
{
	if (a->Flag != b->Flag) {
		return a->Flag ? -1 : 1;
	}
	return Compare_User_Names(a, b);
}

static inline int Compare_User_Names_Reversed(UserSort const * a, UserSort const * b)
{
	char * bn = b->Name;
	char * an = a->Name;
	int la = strlen(an);
	int lb = strlen(bn);
	int r = 0;
	if (la && lb) {
		r = strcmpi(bn, an);
	} else {
		if (la > 0) {
			return -1;
		}
		if (lb > 0) {
			return 1;
		}
	}
	if (r == 0) {
		User first;
		User second;
		memset(&first, 0, sizeof(first));
		memset(&second, 0, sizeof(second));
		g_UserList.get(first, a->Index);
		g_UserList.get(second, b->Index);
		r = strcmpi((char *)first.name, (char *)second.name);
	}
	return r;
}

// FUNCTION: GAMEMD 0x007836E0
int __cdecl Compare_Users_By_Squad_Reversed(UserSort const * a, UserSort const * b)
{
	if (a->Flag != b->Flag) {
		return a->Flag ? -1 : 1;
	}
	return Compare_User_Names_Reversed(a, b);
}

// FUNCTION: GAMEMD 0x00783800
void __fastcall Sort_Users_By_Squad(bool ascending)
{
	ArrayList<User> copy;
	int count = g_UserList.length();
	UserSort * sorted = new UserSort[count];
	if (!sorted) {
		return;
	}
	User temp;
	memset(&temp, 0, sizeof(temp));
	for (int i = 0; i < count; i++) {
		g_UserList.get(temp, i);
		sorted[i].Index = i;
		sorted[i].Name = new char[10];
		if (!sorted[i].Name) {
			return;
		}
		strcpy(sorted[i].Name, (char *)temp.squadabbrev);
		sorted[i].Flag = temp.flags & CHAT_USER_CHANNELOWNER;
		copy.addTail(temp);
	}
	if (ascending) {
		qsort(sorted, count, sizeof(UserSort), (CompareFn)Compare_Users_By_Squad);
	} else {
		qsort(sorted, count, sizeof(UserSort), (CompareFn)Compare_Users_By_Squad_Reversed);
	}
	g_UserList.clear();
	int k;
	for (k = 0; k < count; k++) {
		copy.get(temp, sorted[k].Index);
		g_UserList.addTail(temp);
	}
	copy.clear();
	for (k = 0; k < count; k++) {
		if (sorted[k].Name) {
			delete sorted[k].Name;
		}
	}
	delete sorted;
}

// FUNCTION: GAMEMD 0x00783A90
Surface * __fastcall Rank_Digit_Image(int digit)
{
	switch (digit) {
		case 0:
			return SurfaceCache.GetSurface("number0.pcx", NULL);
		case 1:
			return SurfaceCache.GetSurface("number1.pcx", NULL);
		case 2:
			return SurfaceCache.GetSurface("number2.pcx", NULL);
		case 3:
			return SurfaceCache.GetSurface("number3.pcx", NULL);
		case 4:
			return SurfaceCache.GetSurface("number4.pcx", NULL);
		case 5:
			return SurfaceCache.GetSurface("number5.pcx", NULL);
		case 6:
			return SurfaceCache.GetSurface("number6.pcx", NULL);
		case 7:
			return SurfaceCache.GetSurface("number7.pcx", NULL);
		case 8:
			return SurfaceCache.GetSurface("number8.pcx", NULL);
		case 9:
			return SurfaceCache.GetSurface("number9.pcx", NULL);
	}
	return NULL;
}

struct RankedUser {
	char Pad[0xC];
	unsigned int Points;
};

// FUNCTION: GAMEMD 0x00783B80
Surface * __fastcall Rank_Image(RankedUser * user)
{
	if (!user) {
		return NULL;
	}
	unsigned int points = user->Points;
	if (points > 2000) {
		return SurfaceCache.GetSurface("comchief.pcx", NULL);
	}
	if (points > 1500) {
		return SurfaceCache.GetSurface("stargen.pcx", NULL);
	}
	if (points > 1000) {
		return SurfaceCache.GetSurface("general.pcx", NULL);
	}
	if (points > 500) {
		return SurfaceCache.GetSurface("briggenr.pcx", NULL);
	}
	if (points > 250) {
		return SurfaceCache.GetSurface("colonel.pcx", NULL);
	}
	if (points > 150) {
		return SurfaceCache.GetSurface("major.pcx", NULL);
	}
	if (points > 80) {
		return SurfaceCache.GetSurface("lieutena.pcx", NULL);
	}
	if (points > 60) {
		return SurfaceCache.GetSurface("sergeant.pcx", NULL);
	}
	if (points > 31) {
		return SurfaceCache.GetSurface("corporal.pcx", NULL);
	}
	return SurfaceCache.GetSurface("private.pcx", NULL);
}

#include "multiplayer.h"
#include "coopcamp.h"

void __fastcall Refresh_Slot_Settings(HWND dialog, bool full);
void __fastcall Char_To_Wide(wchar_t * dest, char const * source, int limit);
int g_Col_Username;
int g_Col_Squad;
int g_Col_Rank;
int g_Col_Chanop;
int g_Col_RankHundreds;
int g_Col_RankTens;
int g_Col_RankUnits;
int g_Col_RankImage;
int g_Col_Coop;
int g_Col_Gameinfo;
int g_Col_House;
int g_Col_Accept;
int g_Col_GamePing;
int g_DialogAllowPage;
int g_DialogAllowFind;
int g_DialogLangFilter;
int g_DialogMusic;
int g_DialogShowAllChannels;
int g_DialogDisplayAsian;
int g_DialogDisplayLatin;
int g_DialogBuddyDisplayState;
int g_DialogDisplaySquad;

#include "country.hh"
#include "slotmode.hh"

// FUNCTION: GAMEMD 0x00783C80
void __fastcall Draw_Player_List(int keep_selection, bool refresh_all)
{
	int i;
	int slot_index;
	wchar_t info[80];
	User user;
	int house;
	int star;

	HWND win = NULL;
	HWND game_options = GameoptWindow();
	if (game_options) {
		Refresh_Slot_Settings(game_options, refresh_all);
		return;
	}
	if (WS_Find_Dialog(IDD_MAPGEN_FS)) return;
	win = WS_Find_Dialog(IDD_WOL_BUDDY_LIST);
	if (win) {
		Refresh_Buddy_List(win);
	} else {
		win = WS_Find_Dialog(IDD_WOL_CUSTOM_MATCH);
	}

	HWND userwin = GetDlgItem(win, IDC_USERS);

	if ((win == NULL) || (userwin == NULL)) return;

	Dictionary<WideWstring, bool> lbdict(Wstring_Hash);

	LBSaveSelections(userwin, lbdict);

	int topindex = SendDlgItemMessage(win, IDC_USERS, LB_GETTOPINDEX, 0, 0);

	SendDlgItemMessage(win, IDC_USERS, OD_DISABLEPAINT, 0, 1);

	SendDlgItemMessage(win, IDC_USERS, LB_RESETCONTENT, 0, 0);

	Wstring ladder_name;
	Ladder ladder;
	wchar_t rank_string[80];
	static wchar_t localestring[64];
	int average_ping;

	memset(&ladder, 0, sizeof(ladder));
	OwnerDraw::CellData thecell;
	Wstring nick = ((Wstring const &)g_NickName).toLower();

	int count = g_UserList.length();
	for (i = 0; i < count; i++) {
		g_UserList.get(user, i);
		Wstring name((char *)user.name);

		if (g_CurrentChannel.type == CHANNELTYPE_CHAT) {

			swprintf(info, L"%hs", user.name);
			int row = SendDlgItemMessage(win, IDC_USERS, OD_INSERTSTRINGW, (WPARAM)-1, (LPARAM)info);

			thecell.type = OwnerDraw::CellData::TEXT;
			thecell.hint.set(StringTable::LoadString("TXT_UNRANKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x104A));
			Char_To_Wide(info, (char *)user.name, -1);
			thecell.string.set(info);

			if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
				if ((user.flags & CHAT_USER_CHANNELOWNER) == 0) {
					int color;
					Wstring team = Wstring_Narrow(thecell.string.get());
					if (g_WDTTeams.contains(team)) {
						g_WDTTeams.getValue(team, color);
						WideWstring wide_team(Narrow_To_Wide(team.get()));
						thecell.string = wide_team;
						thecell.color = PlayerColorTable[color];
					} else {
						thecell.color = ColorSystem;
					}
				} else {
					thecell.color = ColorSystem;
				}
			} else {
				thecell.color = ColorSystem;
			}

			ladder_name.set((char *)user.name);
			ladder_name.toLower();
			int locale = 0;
			memset(localestring, 0, sizeof(localestring));
			if (g_UserLocales.contains(ladder_name) && (g_pChat)) {
				g_UserLocales.getValue(ladder_name, locale);
				if (locale) {
					WideWstring locale_name = Locale_Name(locale);
					swprintf(localestring, L"(%hs)", locale_name.get());
				}
			}
			if (g_ActiveLadder->getValue(ladder_name, ladder)) {
				swprintf(rank_string, L"%s %d", StringTable::LoadString("TXT_RANK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1083), ladder.rung);
				thecell.hint.set(rank_string);
			}
			if (g_UserLocales.contains(ladder_name)) {
				if (locale) {
					thecell.hint.insert(L" ", 0);
				}
				thecell.hint.insert(localestring, 0);
			}
			SendMessage(GetDlgItem(win, IDC_USERS), LB_SETITEMDATA, row, i);
			SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(g_Col_Username, i), (LPARAM)&thecell);

			thecell.type = OwnerDraw::CellData::TEXT;
			ladder_name.set((char *)user.name);
			ladder_name.toLower();
			rank_string[0] = 0;

			if (strlen((char *)user.squadabbrev)) {
				wchar_t squadname[200];
				swprintf(rank_string, L"[%hs]", user.squadabbrev);
				Char_To_Wide(squadname, (char *)user.squadname, -1);
				thecell.hint.set(squadname);
			}
			thecell.string.set(rank_string);
			SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(g_Col_Squad, i), (LPARAM)&thecell);

			rank_string[0] = 0;
			if (g_ActiveLadder->getValue(ladder_name, ladder)) {
				swprintf(rank_string, L"%d", ladder.rung);
				thecell.hint.set(L"");
			}
			thecell.string.set(rank_string);
			SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(g_Col_Rank, i), (LPARAM)&thecell);

			thecell.type = OwnerDraw::CellData::TEXT;
			if (user.flags & CHAT_USER_CHANNELOWNER) {
				thecell.type = OwnerDraw::CellData::SURFACE;
				thecell.surf = SurfaceCache.GetSurface("woloper.pcx", NULL);
				thecell.hint.set(StringTable::LoadString("TXT_OPER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x10B7));
			} else if (user.flags & CHAT_USER_VOICE) {
				thecell.type = OwnerDraw::CellData::SURFACE;
				thecell.surf = SurfaceCache.GetSurface("wolvoice.pcx", NULL);
				thecell.hint.set(StringTable::LoadString("TXT_VOICE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x10BD));
			} else {
				thecell.string.set(L"");
				thecell.hint.set(L"");
			}
			SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(g_Col_Chanop, i), (LPARAM)&thecell);

			Highscore score;
			memset(&score, 0, sizeof(score));
			if (g_Highscores.getValue(ladder_name, score)) {
				thecell.type = OwnerDraw::CellData::TEXT;
				if (score.rank <= 999 && score.rank >= 100) {
					thecell.type = OwnerDraw::CellData::SURFACE;
					thecell.surf = Rank_Digit_Image((score.rank % 1000) / 100);
				} else {
					thecell.string.set(L"");
				}
				thecell.hint.set(StringTable::LoadString("TXT_OPER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x10D4));
				SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(g_Col_RankHundreds, i), (LPARAM)&thecell);

				thecell.type = OwnerDraw::CellData::TEXT;
				if (score.rank <= 999 && score.rank >= 10) {
					thecell.type = OwnerDraw::CellData::SURFACE;
					thecell.surf = Rank_Digit_Image((score.rank % 100) / 10);
				} else {
					thecell.string.set(L"");
				}
				thecell.hint.set(StringTable::LoadString("TXT_OPER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x10DF));
				SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(g_Col_RankTens, i), (LPARAM)&thecell);

				thecell.type = OwnerDraw::CellData::TEXT;
				if (score.rank <= 999 && score.rank >= 1) {
					thecell.type = OwnerDraw::CellData::SURFACE;
					thecell.surf = Rank_Digit_Image(score.rank % 10);
				} else {
					thecell.string.set(L"");
				}
				thecell.hint.set(StringTable::LoadString("TXT_OPER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x10EA));
				SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(g_Col_RankUnits, i), (LPARAM)&thecell);

				thecell.surf = Rank_Image((RankedUser *)&score);
				if (thecell.surf) {
					thecell.type = OwnerDraw::CellData::SURFACE;
				} else {
					thecell.type = OwnerDraw::CellData::TEXT;
					thecell.string.set(L"");
				}
				thecell.hint.set(StringTable::LoadString("TXT_OPER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x10F5));
				SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(g_Col_RankImage, i), (LPARAM)&thecell);

				int campaigns = 0;
				CoopCampaignList.Get_Count(&campaigns);
				int mask = (1 << campaigns) - 1;
				if ((score.accomplishments & mask) == mask && campaigns > 0) {
					thecell.type = OwnerDraw::CellData::SURFACE;
					thecell.surf = SurfaceCache.GetSurface("cooperat.pcx", NULL);
				} else {
					thecell.type = OwnerDraw::CellData::TEXT;
					thecell.string.set(L"");
				}
				thecell.hint.set(StringTable::LoadString("TXT_OPER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1105));
				SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(g_Col_Coop, i), (LPARAM)&thecell);
			}
		} else {
			if (HouseTypes.Count() <= 1) return;

			slot_index = Player_Name_To_Index((char *)user.name);

			house = HOUSE_GOOD;
			star = 0;
			if (slot_index != -1) {
				house = g_UserInfo[slot_index].House;
				if (g_UserInfo[slot_index].Accepted) star = 1;

				if (slot_index == 0) {
					g_UserInfo[slot_index].Accepted = 1;
					star = 2;
				}
			}

			house = MAX(house, 0);

			ladder_name.set((char *)user.name);
			ladder_name.toLower();

			swprintf(info, L"%hs", user.name);
			for (int j = 0; j < (int)wcslen(info); j++) {
				info[j] = tolower(info[j]);
			}

			SendDlgItemMessage(win, IDC_USERS, OD_INSERTSTRINGW, (WPARAM)-1, (LPARAM)info);

			thecell.type = OwnerDraw::CellData::PRIMARY;
			thecell.color = PlayerColorTable[g_UserInfo[slot_index].Color];
			thecell.hint.set(StringTable::LoadString("TXT_UNRANKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x114C));
			if (g_ActiveLadder->getValue(ladder_name, ladder)) {
				swprintf(rank_string, L"%s %d", StringTable::LoadString("TXT_RANK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x114F), ladder.rung);
				thecell.hint.set(rank_string);
			}
			SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(g_Col_Username, i), (LPARAM)&thecell);

			thecell.type = OwnerDraw::CellData::TEXT;
			if (strlen((char *)user.squadabbrev) != 0) {
				Char_To_Wide(info, (char *)user.squadname, -1);
				thecell.hint.set(info);
				Char_To_Wide(info, (char *)user.squadabbrev, -1);
			} else {
				if (g_ActiveLadder->getValue(ladder_name, ladder)) {
					swprintf(info, L"(%s %d)", StringTable::LoadString("TXT_RANK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1162), ladder.rung);
					thecell.hint.set(L"");
				} else {
					swprintf(info, L"");
					thecell.hint.set(L"");
				}
			}
			thecell.string.set(info);
			SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(g_Col_Gameinfo, i), (LPARAM)&thecell);

			thecell.type = OwnerDraw::CellData::SURFACE;
			switch (house) {
				case COUNTRY_AMERICA:
					thecell.surf = SurfaceCache.GetSurface("usai.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_GDI", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1186));
					break;
				case COUNTRY_KOREA:
					thecell.surf = SurfaceCache.GetSurface("japi.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_GDI", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x118A));
					break;
				case COUNTRY_FRANCE:
					thecell.surf = SurfaceCache.GetSurface("frai.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_GDI", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x118E));
					break;
				case COUNTRY_GERMANY:
					thecell.surf = SurfaceCache.GetSurface("geri.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_GDI", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1192));
					break;
				case COUNTRY_BRITAIN:
					thecell.surf = SurfaceCache.GetSurface("gbri.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_GDI", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1196));
					break;
				case COUNTRY_LIBYA:
					thecell.surf = SurfaceCache.GetSurface("djbi.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_NOD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x119A));
					break;
				case COUNTRY_IRAQ:
					thecell.surf = SurfaceCache.GetSurface("arbi.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_NOD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x119E));
					break;
				case COUNTRY_CUBA:
					thecell.surf = SurfaceCache.GetSurface("lati.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_NOD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x11A2));
					break;
				case COUNTRY_RUSSIA:
					thecell.surf = SurfaceCache.GetSurface("rusi.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_NOD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x11A6));
					break;
			}
			thecell.hint.set(info);
			SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(g_Col_House, i), (LPARAM)&thecell);

			thecell.type = OwnerDraw::CellData::SURFACE;
			if (star) {
				if (star == 2) {
					thecell.surf = SurfaceCache.GetSurface("wolhost.pcx", NULL);
				} else {
					thecell.surf = SurfaceCache.GetSurface("wolacpt.pcx", NULL);
				}
				thecell.hint.set(StringTable::LoadString("TXT_ACCEPTED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x11B4));
			} else {
				thecell.type = OwnerDraw::CellData::INVALID;
				thecell.hint.set(L"");
			}
			SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(g_Col_Accept, i), (LPARAM)&thecell);

			if (Session.MPGameMode) {
				Session.MPGameMode->RefreshDifficultySlider(win);
			}

			average_ping = 0;
			g_pNetUtil->GetAvgPing(user.ipaddr, &average_ping);
			if (average_ping < 0) average_ping = 0;
			thecell.type = OwnerDraw::CellData::PING;
			thecell.pingtime = average_ping;
			wchar_t ping[200];
			swprintf(ping, StringTable::LoadString("MSG:PingInfo", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x11C8), average_ping);
			if (average_ping == 0) {
				swprintf(ping, StringTable::LoadString("TXT_UNKNOWN_PING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x11CA));
			}
			thecell.hint.set(ping);
			Wstring lower((char *)user.name);
			if (nick == ((Wstring const &)lower).toLower()) {
				thecell.type = OwnerDraw::CellData::INVALID;
			}
			SendDlgItemMessage(win, IDC_USERS, OD_SETCELL, MAKEWPARAM(g_Col_GamePing, i), (LPARAM)&thecell);
		}
	}

	if (keep_selection == 0) LBRestoreSelections(userwin, lbdict);

	int sel_count = SendDlgItemMessage(win, IDC_USERS, LB_GETSELCOUNT, 0, 0);
	int user_count = g_UserList.length();
	char str[20];
	if (sel_count > 0) {
		sprintf(str, "%d  (%d)", user_count, sel_count);
	} else {
		sprintf(str, "%d", user_count);
	}

	SendDlgItemMessage(win, IDC_USERCOUNT, OD_SETTEXT, 0, (LPARAM)str);

	SendDlgItemMessage(win, IDC_USERS, LB_SETTOPINDEX, (WPARAM)topindex, 0);

	SendDlgItemMessage(win, IDC_USERS, OD_DISABLEPAINT, 0, 0);

	InvalidateRect(GetDlgItem(win, IDC_USERS), NULL, 0);
}

// FUNCTION: GAMEMD 0x00785360
void Display_Users(void)
{
	Draw_Player_List(0, false);
}

#pragma pop_macro("LoadString")
#include <atlbase.h>
extern CComModule _Module;
#include <atlcom.h>
#undef LoadString

CComModule _Module;

// The retail chat sink has 45 callbacks and ends at OnSetLocalIP.
namespace WOL {

MIDL_INTERFACE("4DD3BAF6-7579-11D1-B1C6-006097176556")
IChatEvent : public IUnknown
{
	STDMETHOD(OnServerList)(HRESULT res, Server * servers) = 0;
	STDMETHOD(OnUpdateList)(HRESULT res, Update * updates) = 0;
	STDMETHOD(OnServerError)(HRESULT res, LPCSTR ircmsg) = 0;
	STDMETHOD(OnConnection)(HRESULT res, LPCSTR motd) = 0;
	STDMETHOD(OnMessageOfTheDay)(HRESULT res, LPCSTR motd) = 0;
	STDMETHOD(OnChannelList)(HRESULT res, Channel * channels) = 0;
	STDMETHOD(OnChannelCreate)(HRESULT res, Channel * channel) = 0;
	STDMETHOD(OnChannelJoin)(HRESULT res, Channel * channel, User * user) = 0;
	STDMETHOD(OnChannelLeave)(HRESULT res, Channel * channel, User * user) = 0;
	STDMETHOD(OnChannelTopic)(HRESULT res, Channel * channel, LPCSTR topic) = 0;
	STDMETHOD(OnPrivateAction)(HRESULT res, User * user, LPCSTR action) = 0;
	STDMETHOD(OnPublicAction)(HRESULT res, Channel * channel, User * user, LPCSTR action) = 0;
	STDMETHOD(OnUserList)(HRESULT res, Channel * channel, User * users) = 0;
	STDMETHOD(OnPublicMessage)(HRESULT res, Channel * channel, User * user, LPCSTR message) = 0;
	STDMETHOD(OnPrivateMessage)(HRESULT res, User * user, LPCSTR message) = 0;
	STDMETHOD(OnSystemMessage)(HRESULT res, LPCSTR message) = 0;
	STDMETHOD(OnNetStatus)(HRESULT res) = 0;
	STDMETHOD(OnLogout)(HRESULT status, User * user) = 0;
	STDMETHOD(OnPrivateGameOptions)(HRESULT res, User * user, LPCSTR options) = 0;
	STDMETHOD(OnPublicGameOptions)(HRESULT res, Channel * channel, User * user, LPCSTR options) = 0;
	STDMETHOD(OnGameStart)(HRESULT res, Channel * channel, User * users, int gameid) = 0;
	STDMETHOD(OnUserKick)(HRESULT res, Channel * channel, User * kicked, User * kicker) = 0;
	STDMETHOD(OnUserIP)(HRESULT res, User * user) = 0;
	STDMETHOD(OnFind)(HRESULT res, Channel * chan) = 0;
	STDMETHOD(OnPageSend)(HRESULT res) = 0;
	STDMETHOD(OnPaged)(HRESULT res, User * user, LPCSTR message) = 0;
	STDMETHOD(OnServerBannedYou)(HRESULT res, time_t bannedTill) = 0;
	STDMETHOD(OnUserFlags)(HRESULT res, LPCSTR name, unsigned int flags, unsigned int mask) = 0;
	STDMETHOD(OnChannelBan)(HRESULT res, LPCSTR name, int banned) = 0;
	STDMETHOD(OnSquadInfo)(HRESULT res, unsigned long id, Squad * squad) = 0;
	STDMETHOD(OnUserLocale)(HRESULT res, User * users) = 0;
	STDMETHOD(OnUserTeam)(HRESULT res, User * users) = 0;
	STDMETHOD(OnSetLocale)(HRESULT res, Locale newlocale) = 0;
	STDMETHOD(OnSetTeam)(HRESULT res, int newteam) = 0;
	STDMETHOD(OnBuddyList)(HRESULT res, User * buddy_list) = 0;
	STDMETHOD(OnBuddyAdd)(HRESULT res, User * buddy_added) = 0;
	STDMETHOD(OnBuddyDelete)(HRESULT res, User * buddy_deleted) = 0;
	STDMETHOD(OnPublicUnicodeMessage)(HRESULT res, Channel * channel, User * user, const unsigned short * message) = 0;
	STDMETHOD(OnPrivateUnicodeMessage)(HRESULT res, User * user, const unsigned short * message) = 0;
	STDMETHOD(OnPrivateUnicodeAction)(HRESULT res, User * user, const unsigned short * action) = 0;
	STDMETHOD(OnPublicUnicodeAction)(HRESULT res, Channel * channel, User * user, const unsigned short * action) = 0;
	STDMETHOD(OnPagedUnicode)(HRESULT res, User * user, const unsigned short * message) = 0;
	STDMETHOD(OnServerTime)(HRESULT res, time_t stime) = 0;
	STDMETHOD(OnInsiderStatus)(HRESULT res, User * users) = 0;
	STDMETHOD(OnSetLocalIP)(HRESULT res, LPCSTR message) = 0;
};

MIDL_INTERFACE("B832B0AC-A7D3-11D1-97C3-00609706FA0C")
INetUtilEvent : public IUnknown
{
	STDMETHOD(OnPing)(HRESULT res, int time, unsigned long ip, int handle) = 0;
	STDMETHOD(OnLadderList)(HRESULT res, Ladder * list, int totalCount, long timeStamp, int keyRung) = 0;
	STDMETHOD(OnGameresSent)(HRESULT res) = 0;
	STDMETHOD(OnNewNick)(HRESULT res, LPCSTR message, LPCSTR nick, LPCSTR pass) = 0;
	STDMETHOD(OnAgeCheck)(HRESULT res, int years, int consent) = 0;
	STDMETHOD(OnWDTState)(HRESULT res, unsigned char * state, int length) = 0;
	STDMETHOD(OnHighscore)(HRESULT res, Highscore * list, int totalCount, long timeStamp, int keyRung) = 0;
};

MIDL_INTERFACE("6869E99D-9FB4-11D1-9DC8-006097C54321")
IDownloadEvent : public IUnknown
{
	STDMETHOD(OnEnd)(void) = 0;
	STDMETHOD(OnError)(int error) = 0;
	STDMETHOD(OnProgressUpdate)(int bytesread, int totalsize, int timetaken, int timeleft) = 0;
	STDMETHOD(OnQueryResume)(void) = 0;
	STDMETHOD(OnStatusUpdate)(int status) = 0;
};

} // namespace WOL

rc_ptr<PlayerProfile> __fastcall Load_Profile(Wstring const & name);
void __fastcall Update_Buddy_Profile(HWND dialog);
void Request_Buddy_Ladders(void);
int g_Col_Rung;
int g_Col_Name;
int g_Col_Points;
int g_Col_Wins;
int g_Col_Losses;
int g_Col_Disconnects;

#include "../reference/tibsun/code/wolapi/wolapi_i.c"

#define APP_REG_KEY "SOFTWARE\\Westwood\\Yuri's Revenge"

namespace OwnerDraw {
	BOOL CALLBACK SetUserData2(HWND window, LPARAM lparam);
}
int __fastcall Join_Lobby(bool check_capacity);
bool Is_Matchmaking_Session(void);
void __fastcall Store_User_Ping(char const * name, int ping);

void __fastcall Set_Player_Ping(HWND dialog, int slot, int ping);
void Clear_Accept_States(void);
void Free_Coop_Game_Setup_Art(void);
void __fastcall Release_Slot_By_Name(char const * name);
void __fastcall Close_Wonline_Wait(unsigned int mask);

#include "wdtcampaign.h"

void Init_Lobby_Entries(void);
extern int LobbyObserverSlot;
extern char g_FindUserName[11];
extern char g_LastPagerName[16];
extern bool g_ChatAutoReplyEnabled;
extern int g_BuddyFindTime;
extern int g_CurrentLobby;
extern char g_LadderServerHost[128];
extern int g_LadderServerPort;
extern int g_LastIgnoredStatus;
extern int g_ListIconHeight;
extern char g_MatchStartText[256];
extern long g_OnConnectionResult;
extern bool g_PlaintextPassword;
extern bool g_RecievingPreview;
extern char g_WDTHost[128];
extern int g_WDTPort;
extern NodeNameType * LobbyObserverEntry;
extern NodeNameType * LobbyOpenEntry;
extern char g_WDTPrefix[];
extern char g_QuickMatchPrefix[];
extern int WestwoodOnline_GameID;
extern int WestwoodOnline_GameSKU_TS;
extern char WestwoodOnline_LoginName[16];

void __fastcall Add_Buddy_Name(Wstring * name);
void Broadcast_User_Pings(void);
Wstring __fastcall Buddy_Name_From_List(HWND list);
int __fastcall Build_Player_Pairs(int (*pairs)[2]);
void Clear_Slot_Lists(void);
void __fastcall Clear_Vector(DynamicVectorClass<NodeNameType *> * vec);
void __fastcall Darken_Surface(Surface * surface, bool update);
bool __fastcall Find_Channel(Wstring * name, ArrayList<Channel> * channels, Channel * result);
bool __fastcall Find_Local_Address(IPXAddressClass * address);
bool __fastcall Find_Local_Scenario(char * name, unsigned int length, char * digest, bool official, bool checkcd);
MultiplayerGameMode * First_Game_Mode(void);
NodeNameType * __fastcall Find_Node(wchar_t const * name);
void Load_Coop_Game_Setup_Art(void);
bool __fastcall Can_Join_Channel(Channel * chan, bool verbose, bool observer);
BOOL CALLBACK WOL_Page_Reply_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
bool Request_Match(void);
void Request_All_User_Pings(void);
User * Get_Channel_Host(void);
void __fastcall Handle_Matchmaking_Command(char const * message, bool strict);
void __fastcall Handle_User_Leave(User *user);
bool Is_Channel_Owner(void);
bool Is_Host(void);
static inline bool Is_Internal_Session(void);
void Poke_The_Host(void);
namespace OwnerDraw { void __fastcall Show_Dialog(HWND window, int id); }
void Reset_Slots(void);
void Service_Pending_Player_Pings(void);
static inline void Set_Item_Text(HWND item, Wstring const & text);
void __fastcall Set_Wait_Dialog_Text(wchar_t const * text);
int __fastcall StoreLogin(char const * login, char const * password, bool plain, int locale);
void Update_Channel_Player_Limit(void);
void __fastcall User_List_To_Session_Players(User * unused);
BOOL CALLBACK WOL_Download_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
BOOL CALLBACK WOL_Guest_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
void __fastcall WOL_Kick_User(Wstring * name);

// SYNTHETIC: GAMEMD 0x007A2E70
// ??_GSimpleWonlineDialogControl@@UAEPAXI@Z

extern int g_AgeCheckResult;
extern long g_OnNewNickResult;
int g_PingsSent;
int g_PingsReceived;
extern int g_MatchPingsReceived;
void Send_Pending_Ping_Report(void);
void Queue_Pop(void);
void Queue_Send(void);
rc_ptr<WDTState> __fastcall WDT_New_State(void * data);
void __fastcall WDT_Resume_Campaign(rc_ptr<WDTState> const & state);
void __fastcall WDT_Start_New_Campaign(rc_ptr<WDTState> const & state);

// FUNCTION: GAMEMD 0x007A2EA0
// ATL::AtlAdvise

// FUNCTION: GAMEMD 0x007A2F30
// ATL::AtlModuleInit

class CNetUtilEventSink;
ATL::CComObject<CNetUtilEventSink> * g_pNetUtilSink;

// VC6 lays out the polymorphic interface at offset 0 and the ATL root at 4.
class CNetUtilEventSink : public ATL::CComObjectRoot, public WOL::INetUtilEvent
{
public:
	// FUNCTION: GAMEMD 0x007A2FC0
	// CNetUtilEventSink::CNetUtilEventSink
	CNetUtilEventSink(void) {}

	BEGIN_COM_MAP(CNetUtilEventSink)
		COM_INTERFACE_ENTRY(WOL::INetUtilEvent)
	END_COM_MAP()

	// FUNCTION: GAMEMD 0x007A2FE0
	// CNetUtilEventSink::OnWDTState
	STDMETHOD(OnWDTState)(HRESULT result, unsigned char * data, int length)
	{
		if (FAILED(result) || length <= 0) {
			SetEvent(g_WaitEventHandles[EV_ERROR]);
			return 0;
		}
		rc_ptr<WDTState> state = WDT_New_State(data);
		if (state.Get() != NULL && state->Has_Owner_History()) {
			if (state->Is_Previous_Cycle()) {
				DebugString("OnWDTState: Previous cycle data received\n");
				WDT_Resume_Campaign(state);
				SetEvent(g_WaitEventHandles[EV_11]);
			} else {
				DebugString("OnWDTState: Current cycle data received\n");
				g_NextWDTStatePollTime = time(NULL) + state->TickTime;
				WDT_Start_New_Campaign(state);
				SetEvent(g_WaitEventHandles[EV_11]);
			}
		} else {
			DebugString("OnWDTState: NACK received from server\n");
			SetEvent(g_WaitEventHandles[EV_11]);
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A30D0
	// CNetUtilEventSink::OnGameresSent
	STDMETHOD(OnGameresSent)(HRESULT result)
	{
		DebugString("OnGameresSent  %d\n", result);
		if (result == 0) {
			Queue_Pop();
		}
		Queue_Send();
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A3100
	// CNetUtilEventSink::OnLadderList
	STDMETHOD(OnLadderList)(HRESULT result, Ladder * list, int, long, int key_rung)
	{
		if (result != 0) {
			list = NULL;
		}
		if (g_PlayingNetGame) {
			Map.IsLadderUpdated = 1;
			return 0;
		}
		HWND rung_list = GetDlgItem(WS_Find_Dialog(IDD_WOL_LADDER), IDC_LADRUNGS);
		if (rung_list && key_rung == -1 && result == 0) {
			rung_list = NULL;
		}
		if (rung_list) {
			SendMessage(rung_list, LB_RESETCONTENT, 0, 0);
			if (list == NULL) {
				SendMessage(rung_list, OD_INSERTSTRINGW, (WPARAM)-1, (LPARAM)StringTable::LoadString("TXT_NOT_IN_LADDER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x12B1));
				InvalidateRect(rung_list, NULL, FALSE);
				return 0;
			}
		} else if (list == NULL) {
			return 0;
		}

		Ladder * temp = list;
		wchar_t list_string[128];
		int top_rung = list->rung;
		OwnerDraw::CellData thecell;

		if (list->sku == (BATTLECLANS | RED_ALERT_2_SKU)) {
			if (g_BattleClansLadderDict.getEntries() > 2000) {
				g_BattleClansLadderDict.clear();
			}
		} else if (list->sku == WORLDDOM_SKU) {
			if (g_WDTLadderDict.getEntries() > 2000) {
				g_WDTLadderDict.clear();
			}
		} else {
			if (g_GeneralLadderDict.getEntries() > 2000) {
				g_GeneralLadderDict.clear();
			}
		}

		if (list && rung_list) {
			g_LadderPos = list->rung;
		}

		Wstring my_name = ((Wstring const &)g_NickName).toLower();
		int row = 0;
		while (temp) {
			if (temp->points == -1) {
				temp = temp->next;
				continue;
			}

			if (rung_list) {
				thecell.type = OwnerDraw::CellData::PRIMARY;
				swprintf(list_string, L"%d", temp->rung);
				SendMessage(rung_list, OD_INSERTSTRINGW, (WPARAM)-1, (LPARAM)list_string);
				SendMessage(rung_list, OD_SETCELL, MAKEWPARAM(g_Col_Rung, row), (LPARAM)&thecell);

				thecell.type = OwnerDraw::CellData::TEXT;
				wchar_t wide_name[0x1400];
				Char_To_Wide(wide_name, (char *)temp->login_name, -1);
				thecell.string.set(wide_name);
				SendMessage(rung_list, OD_SETCELL, MAKEWPARAM(g_Col_Name, row), (LPARAM)&thecell);

				swprintf(list_string, L"%d", temp->points);
				thecell.string.set(list_string);
				SendMessage(rung_list, OD_SETCELL, MAKEWPARAM(g_Col_Points, row), (LPARAM)&thecell);

				swprintf(list_string, L"%d", temp->wins);
				thecell.string.set(list_string);
				SendMessage(rung_list, OD_SETCELL, MAKEWPARAM(g_Col_Wins, row), (LPARAM)&thecell);

				swprintf(list_string, L"%d", temp->losses);
				thecell.string.set(list_string);
				SendMessage(rung_list, OD_SETCELL, MAKEWPARAM(g_Col_Losses, row), (LPARAM)&thecell);

				swprintf(list_string, L"%d", temp->disconnects);
				thecell.string.set(list_string);
				SendMessage(rung_list, OD_SETCELL, MAKEWPARAM(g_Col_Disconnects, row), (LPARAM)&thecell);

				row++;
			}

			Wstring ladder_name((char *)temp->login_name);
			ladder_name.toLower();

			if (list->sku == (BATTLECLANS | RED_ALERT_2_SKU)) {
				g_BattleClansLadderDict.remove(ladder_name);
				g_BattleClansLadderDict.add(ladder_name, *temp);
			} else if (list->sku == WORLDDOM_SKU) {
				g_WDTLadderDict.remove(ladder_name);
				g_WDTLadderDict.add(ladder_name, *temp);
			} else {
				g_GeneralLadderDict.remove(ladder_name);
				g_GeneralLadderDict.add(ladder_name, *temp);
			}

			if (g_CurrentChannel.type == CHANNELTYPE_CHAT && (g_UserListSortMode == USERSORT_RANK || g_UserListSortMode == USERSORT_RANK_REVERSED)) {
				int count = g_UserList.length();
				User user;
				for (int i = 0; i < count; i++) {
					g_UserList.get(user, i);
					if (stricmp((char *)temp->login_name, (char *)user.name) == 0) {
						break;
					}
				}
				if (i < count) {
					g_UserList.remove(i);
					Insert_User(&user);
				}
			}

			if (my_name == ladder_name) {
				rc_ptr<PlayerProfile> profile = Load_Profile(g_NickName);
				if (profile.Get() && profile.Get()->StatsDiffer(temp)) {
					profile.Get()->UpdateStats(temp);
					profile.Get()->Save(&ladder_name);
					HWND dialog = WS_Find_Dialog(IDD_WOL_WELCOME);
					if (dialog == NULL) {
						dialog = WS_Find_Dialog(IDD_WOL_MYINFO);
					}
					if (dialog) {
						profile.Get()->PopulateDialog(dialog, &g_NickName, false);
					}
				}
			}

			temp = temp->next;
		}

		if (rung_list) {
			SendMessage(rung_list, LB_SETCURSEL, (WPARAM)key_rung - top_rung, 0);
			InvalidateRect(rung_list, NULL, FALSE);
		} else {
			Draw_Player_List(0, false);
		}
		Request_Buddy_Ladders();
		HWND dialog = WS_Find_Dialog(IDD_WOL_BUDDY_LIST);
		if (dialog) {
			Update_Buddy_Profile(dialog);
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A3B30
	// CNetUtilEventSink::OnHighscore
	STDMETHOD(OnHighscore)(HRESULT result, Highscore * list, int, long, int)
	{
		if (result == 0) {
			Highscore * temp = list;
			Wstring ladder_name("");
			while (temp != NULL) {
				ladder_name.set((char const *)temp->login_name);
				ladder_name.toLower();
				DebugString("Hey, I just got %s's high score, which happens to be %d. Guess what, his all-time highest rank is %d\n", ladder_name.get(), temp->points, temp->rank);
				g_Highscores.remove(ladder_name);
				g_Highscores.add(ladder_name, *temp);
				temp = temp->next;
			}
		} else {
			DebugString("There was a problem with getting a high score.\n");
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A3D90
	// CNetUtilEventSink::OnNewNick
	STDMETHOD(OnNewNick)(HRESULT result, LPCSTR message, LPCSTR nick, LPCSTR pass)
	{
		DebugString("OnNewNick\n");
		g_OnNewNickResult = result;
		if (result == 0) {
			rc_ptr<PlayerProfile> profile = Load_Profile(nick);
			int nicknum = 0;
			WOLOptionsClass options;
			if (options.IsStoreLoginAllowed()) {
				int locale = profile->Locale;
				nicknum = StoreLogin(nick, pass, true, locale);
				Session.Write_MultiPlayer_Settings();
			}
			char login_mode = 1;
			char combo_mode = 0;
			HWND dialog = WS_Find_Dialog(IDD_WOL_LOGIN_FULL);
			if (dialog == NULL) {
				dialog = WS_Find_Dialog(IDD_WOL_LOGIN_LIMITED);
				combo_mode = dialog != NULL;
				if (dialog == NULL) {
					login_mode = 0;
					dialog = WS_Find_Dialog(IDD_WOL_MYINFO);
				}
			}
			if (dialog != NULL) {
				HWND item = GetDlgItem(dialog, IDC_NICKNAME);
				if (combo_mode) {
					SendMessage(item, OD_SETTEXT, 0, (LPARAM)nick);
				} else {
					int index = SendMessage(item, OD_COMBOADDSTRING, 0, (LPARAM)nick);
					SendMessage(item, CB_SETITEMDATA, index, nicknum);
					SendMessage(item, CB_SETCURSEL, index, 0);
				}
				if (login_mode) {
					g_NickName = nick;
					g_LoginPassword = pass;
					HWND password = GetDlgItem(dialog, IDC_WOL_PASSWORD);
					SendMessage(password, OD_SETTEXT, 0, (LPARAM)g_LoginPassword.text());
					g_PlaintextPassword = true;
					EnableWindow(GetDlgItem(dialog, IDC_LOGIN), TRUE);
					if (!combo_mode) {
						EnableWindow(GetDlgItem(dialog, IDC_REMEMBERACCOUNT), FALSE);
						SendMessage(GetDlgItem(dialog, IDC_REMEMBERACCOUNT), BM_SETCHECK, BST_CHECKED, 0);
					}
				} else {
					SendMessage(GetDlgItem(dialog, IDC_AUTOLOGIN), BM_SETCHECK, BST_UNCHECKED, 0);
					EnableWindow(GetDlgItem(dialog, IDC_AUTOLOGIN), TRUE);
				}
				if (!combo_mode) {
					EnableWindow(GetDlgItem(dialog, IDC_FORGETACCOUNT), TRUE);
					Wstring name(nick);
					profile->PopulateDialog(dialog, &name, true);
				}
			}
		}
		if (message) {
			wchar_t text[0x1400];
			Char_To_Wide(text, message, -1);
			ODMessageBox(text, MB_OK, Wait_Callback_Thunk, false);
		} else {
			ODMessageBox(L"Unknown Status", MB_OK, Wait_Callback_Thunk, false);
		}
		HWND chat = WS_Find_Dialog(IDD_WOL_WAITING);
		if (chat) {
			g_ActiveWaitFlags &= ~WOL_WAIT_NEW_NICK;
			if (g_ActiveWaitFlags == 0) {
				WS_Destroy_Dialog(chat, 0);
			}
		}
		HWND top = WS_Top_Window();
		HWND input = GetDlgItem(top, IDC_INPUT);
		if (input) {
			SetFocus(input);
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A4070
	// CNetUtilEventSink::OnAgeCheck
	STDMETHOD(OnAgeCheck)(HRESULT result, int age, int consent)
	{
		DebugString("OnAgeCheck\n");
		g_AgeCheckResult = result;
		if (result == 0) {
			g_UserAge = age;
			g_UserConsent = consent;
		}
		HWND dialog = WS_Find_Dialog(IDD_WOL_WAITING);
		if (dialog) {
			g_ActiveWaitFlags &= ~WOL_WAIT_NEW_NICK;
			if (g_ActiveWaitFlags == 0) {
				WS_Destroy_Dialog(dialog, 0);
			}
		}
		HWND top = WS_Top_Window();
		HWND input = GetDlgItem(top, IDC_INPUT);
		if (input) {
			SetFocus(input);
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A40F0
	// CNetUtilEventSink::OnPing
	STDMETHOD(OnPing)(HRESULT result, int time, unsigned long address, int extra)
	{
		if (g_PlayingNetGame && g_PingsSent) {
			if (result == 0 && time >= 0 && time < 1000) {
				g_PingsReceived++;
			}
			return 0;
		}
		bool counted = false;
		if (Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
			counted = true;
		} else if (Session.WOLWelcomeChoice == WOL_CHOICE_QUICK_MATCH) {
			counted = true;
		} else if (Session.WOLWelcomeChoice == WOL_CHOICE_QUICK_COOP) {
			counted = true;
		}
		if (counted) {
			DebugString("Received Ping\n");
			g_MatchPingsReceived++;
			if (g_MatchPingsReceived >= g_PingsPending.length()) {
				if (g_CurrentMatchmakingState == MATCH_STATE_REQUESTED || g_CurrentMatchmakingState == MATCH_STATE_SEARCHING) {
					Send_Pending_Ping_Report();
				}
				Service_Pending_Player_Pings();
			}
			return 0;
		}
		if (g_CurrentChannel.type) {
			Draw_Player_List(0, false);
		}
		return 0;
	}
};

class CDownloadEventSink;
ATL::CComObject<CDownloadEventSink> * g_pDownloadSink;

class CDownloadEventSink : public ATL::CComObjectRoot, public WOL::IDownloadEvent
{
public:
	CDownloadEventSink(void) {}

	BEGIN_COM_MAP(CDownloadEventSink)
		COM_INTERFACE_ENTRY(WOL::IDownloadEvent)
	END_COM_MAP()

	STDMETHOD(OnEnd)(void);
	STDMETHOD(OnError)(int error);
	STDMETHOD(OnProgressUpdate)(int bytesread, int totalsize, int timetaken, int timeleft);
	STDMETHOD(OnQueryResume)(void);
	STDMETHOD(OnStatusUpdate)(int status);
};

extern char g_GameServerHost[];
int g_GameServerPort;
char g_OnlineAltScoresHostName[128];
int g_OnlineAltScoresPortNumber;
char ManglerServerNames[64][128];
extern int g_CommandLineRouterMode;
extern int ManglerServerCount;
int ManglerServerPorts[64];
#include "ccrand.h"
#include "locstat.hh"

extern int icons_loaded;

int __fastcall Assign_Slot(NodeNameType *node);
void Refresh_Selected_Mode(void);
void __fastcall Apply_Endpoint_Map(char *options);

static inline void Set_Initial_Player_Options(NodeNameType *node)
{
	node->Set_Country(LOBBY_RANDOM);
	node->Set_Color(LOBBY_RANDOM);
	node->Set_Start(LOBBY_RANDOM);
	node->Set_Team(LOBBY_RANDOM);
}

bool Slots_Filled(void);
static int Compare_Users(User *u1, User *u2);

HWND WS_Next_Lower_Dialog(HWND window);

static inline WideWstring Widen(char const * text)
{
	Wstring narrow(text);
	return Wstring_To_Wide(narrow);
}

extern int IsColorChangePending;

namespace Game
{
namespace Network
{
int GameStockKeepingUnit;
}
}
extern int WestwoodOnline_StartTime;
char WestwoodOnline_UserName[16];

bool __fastcall DecodePubGameopt(char * options, char * name);

extern bool IsRandomMap;
void __fastcall Set_Slot_Node(HWND dialog, int id, NodeNameType * node, int mode);
bool __fastcall Is_Start_Taken(int id);
void __fastcall Send_Preview_To_Guests(MapPreviewClass * preview);

static inline void Clear_Channel(Channel & channel)
{
	memset(&channel, 0, sizeof(channel));
}

bool Channel_Full(void);
void _DrawMessage(int color, const wchar_t * message, HWND window);

void Request_Next_Buddy_Find(void);

class CChatEventSink;
ATL::CComObject<CChatEventSink> * g_pChatSink;

class CChatEventSink : public ATL::CComObjectRoot, public WOL::IChatEvent
{
public:
	// FUNCTION: GAMEMD 0x007A41A0
	// CChatEventSink::CChatEventSink
	CChatEventSink(void)
	{
	}

	BEGIN_COM_MAP(CChatEventSink)
		COM_INTERFACE_ENTRY(WOL::IChatEvent)
	END_COM_MAP()

	// FUNCTION: GAMEMD 0x007A41C0
	// CChatEventSink::OnServerList
	HRESULT __stdcall OnServerList(HRESULT result, Server * servers)
	{
		Server * tmp = servers;
		Server * server = NULL;
		int chat_server_index = 0;
		int skumatchcount = 0;
		int game_srv_found = 0;
		char namebuf[128];
		char conndata[128];
		char conndata2[128];
		char conndata3[128];
		char token[128];
		char manglerdata[128];

		srand(time(NULL));

		if (FAILED(result)) {
			SetEvent(g_WaitEventHandles[EV_ABORT]);
			swprintf(g_LastErrorMessage, StringTable::LoadString("TXT_NO_SERV_LIST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x149B));
			return 0;
		}

		bool mangler_found = false;
		while (tmp != NULL) {
			if (strcmp((char *)tmp->connlabel, "IRC") == 0) {
				if (chat_server_index == 0) {
					g_Servers.addTail(*tmp);
					g_CurrentServerIndex = 0;
					chat_server_index = 1;
				} else {
					g_Servers.addTail(*tmp);
					char * nameToken;
					strcpy(namebuf, (char *)tmp->name);
					int sku = -1;
					nameToken = strtok(namebuf, ",");
					while (nameToken != NULL) {
						sku = atol(nameToken);
						if (sku == (unsigned char)g_GameSKU) {
							break;
						}
						if (strchr(nameToken, ':') != NULL) {
							break;
						}
						nameToken = strtok(NULL, ",");
					}
					if (sku == (unsigned char)g_GameSKU) {
						double pick_roll = rand();
						pick_roll /= 32767.0;
						double pick_chance = 1.0 / (double)++skumatchcount;
						if (pick_roll <= pick_chance) g_CurrentServerIndex = chat_server_index;
					}
					g_TargetServerIndex = g_CurrentServerIndex;
					chat_server_index++;
				}
			} else if (strcmp((char *)tmp->connlabel, "LAD") == 0) {
				char * host;
				char * port;
				strcpy(token, (char *)tmp->conndata);
				strtok(token, ";");
				host = strtok(NULL, ";");
				if (host != NULL) {
					strcpy(g_LadderServerHost, host);
				}
				port = strtok(NULL, ";");
				if (port != NULL) {
					g_LadderServerPort = atol(port);
				}
			} else if (strcmp((char *)tmp->connlabel, "GAM") == 0 && game_srv_found == 0) {
				char * host;
				char * port;
				memcpy(&PlayerState.GameServer, tmp, sizeof(PlayerState.GameServer));
				strcpy(conndata, (char *)PlayerState.GameServer.conndata);
				strtok(conndata, ";");
				host = strtok(NULL, ";");
				if (host != NULL) {
					strcpy(g_GameServerHost, host);
				}
				port = strtok(NULL, ";");
				if (port != NULL) {
					g_GameServerPort = atol(port);
				}
				g_OnlineAltScoresHostName[0] = 0;
				g_OnlineAltScoresPortNumber = 0;
				game_srv_found = 1;
			} else if (strcmp((char *)tmp->connlabel, "GAM") == 0 && game_srv_found == 1) {
				char * host;
				char * port;
				memcpy(&PlayerState.GameServer, tmp, sizeof(PlayerState.GameServer));
				strcpy(conndata3, (char *)PlayerState.GameServer.conndata);
				strtok(conndata3, ";");
				host = strtok(NULL, ";");
				if (host != NULL) {
					strcpy(g_OnlineAltScoresHostName, host);
				}
				port = strtok(NULL, ";");
				if (port != NULL) {
					g_OnlineAltScoresPortNumber = atol(port);
				}
				game_srv_found = 2;
			} else if (strcmp((char *)tmp->connlabel, "WDT") == 0) {
				char * host;
				char * port;
				memcpy(&g_WDTServer, tmp, sizeof(g_WDTServer));
				strcpy(conndata2, (char *)g_WDTServer.conndata);
				strtok(conndata2, ";");
				host = strtok(NULL, ";");
				if (host != NULL) {
					strcpy(g_WDTHost, host);
				}
				port = strtok(NULL, ";");
				if (port != NULL) {
					g_WDTPort = atol(port);
				}
			} else if (stricmp((char *)tmp->connlabel, "MGL") == 0) {
				DebugString("MGL entry in server list\n");
				if (!mangler_found) {
					memset(ManglerServerNames, 0, sizeof(ManglerServerNames));
					memset(ManglerServerPorts, 0, sizeof(ManglerServerPorts));
					ManglerServerCount = 0;
					mangler_found = true;
				}
				Server * mangler = new Server;
				memcpy(mangler, tmp, sizeof(Server));
				strcpy(manglerdata, (char *)mangler->conndata);
				strtok(manglerdata, ";");
				char * host = strtok(NULL, ";");
				if (host != NULL) {
					strcpy(ManglerServerNames[ManglerServerCount], host);
					char * port = strtok(NULL, ";");
					if (port != NULL) {
						ManglerServerPorts[ManglerServerCount] = atol(port);
					}
					DebugString("Got mangler server from servserv - address is %s ; %d\n", ManglerServerNames[ManglerServerCount], ManglerServerPorts[ManglerServerCount]);
					ManglerServerCount++;
				}
				delete mangler;
			}
			tmp = tmp->next;
		}

		server = NULL;
		for (int i = 0; i < g_Servers.length(); i++) {
			g_Servers.getPointer(&server, i);
			strcpy((char *)server->login, g_NickName.get());
			strcpy((char *)server->password, g_LoginPassword.get());
		}

		DebugString("Got %d mangler servers\n", ManglerServerCount);
		CurrentManglerServer = (ManglerServerCount > 1) ? Sim_Random_Pick(0, ManglerServerCount - 1) : 0;
		DebugString("CurrentManglerServer = %d\n", CurrentManglerServer);

		Set_Wait_Dialog_Text(StringTable::LoadString("TXT_DETECTING_FIREWALL_SETTINGS", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1552));
		FirewallHelper.Save_Detected();
		SetEvent(g_WaitEventHandles[EV_GOT_SERVERS]);
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A4C10
	// CChatEventSink::OnUpdateList
	HRESULT __stdcall OnUpdateList(HRESULT result, Update * updates)
	{
		int count = 0;
		char working_dir[257];
		char fullpath[257];
		char localfile[257];
		wchar_t status[200];
		if (FAILED(result) || updates == NULL) {
			SetEvent(g_WaitEventHandles[EV_ABORT]);
			return 0;
		}
		g_SuspendChatPump = TRUE;
		Update * tmp = updates;
		while (tmp != NULL) {
			tmp = tmp->next;
			count++;
		}
		HWND chat = WS_Find_Dialog(IDD_WOL_WAITING);
		if (chat) {
			g_ActiveWaitFlags &= ~WOL_WAIT_LOGIN_DONE;
			if (g_ActiveWaitFlags == 0) {
				WS_Destroy_Dialog(chat, 0);
			}
		}
		HWND top = WS_Top_Window();
		HWND input = GetDlgItem(top, IDC_INPUT);
		if (input) {
			SetFocus(input);
		}
		if (ODMessageBox(StringTable::LoadString("TXT_UPGRADEREQUIRED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1580), MB_YESNO, Wait_Callback_Thunk, false) == IDNO) {
			SetEvent(g_WaitEventHandles[EV_ABORT]);
			return 0;
		}
		GetCurrentDirectory(sizeof(working_dir) - 1, working_dir);
		int i = 0;
		while (updates != NULL) {
			sprintf(fullpath, "%s/%s", updates->patchpath, updates->patchfile);
			sprintf(localfile, "%s\\%s", updates->localpath, updates->patchfile);
			CreateDirectory((char *)updates->localpath, NULL);
			g_pDownload->DownloadFile((char *)updates->server, (char *)updates->login, (char *)updates->password, fullpath, localfile, APP_REG_KEY);
			i++;
			swprintf(status, StringTable::LoadString("TXT_DOWNLOADING_X_OF_Y", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1596), i, count);
			WideWstring text(status);
			SimpleWonlineDialogControl control;
			HWND dialog = OwnerDraw::Begin_Dialog(IDD_WOL_DOWNLOAD, WOL_Download_Dialog_Proc, 0);
			HWND title = GetDlgItem(dialog, IDC_DOWNLOADTITLE);
			SendMessage(title, OD_SETTEXTW, 0, (LPARAM)text.text());
			if (WS_Wait_Dialog(dialog, (bool (*)(void))Wait_Callback_Thunk, false, true, true) == IDCANCEL) {
				SetEvent(g_WaitEventHandles[EV_ABORT]);
				SetCurrentDirectory(working_dir);
				return 0;
			}
			updates = updates->next;
		}
		ODMessageBox(StringTable::LoadString("TXT_GAME_RESTART", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x15B6), MB_OK, Wait_Callback_Thunk, false);
		SetEvent(g_WaitEventHandles[EV_QUITGAME]);
		SetCurrentDirectory(working_dir);
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A4EC0
	// CChatEventSink::OnSquadInfo
	HRESULT __stdcall OnSquadInfo(HRESULT result, unsigned long id, Squad * squad)
	{
		g_SquadInfoRequests--;
		if (g_RequestingOwnSquadInfo) {
			g_RequestingOwnSquadInfo = 0;
			g_OwnSquadID = id;
			if (result != 0) {
				return 0;
			}
			strcpy(g_OwnSquadName, (char *)squad->abbreviation);
		} else if (result != 0) {
			return 0;
		}
		for (int i = 0; i < g_UserList.length(); i++) {
			User * user = NULL;
			g_UserList.getPointer(&user, i);
			if (user->squadID == id) {
				strcpy((char *)user->squadabbrev, (char *)squad->abbreviation);
				strcpy((char *)user->squadname, (char *)squad->name);
				User temp;
				memset(&temp, 0, sizeof(temp));
				g_UserList.get(temp, i);
				User copy = temp;
				copy.next = NULL;
				g_UserList.remove(i);
				Insert_User(&copy);
			}
		}
		Wstring key((char *)squad->abbreviation);
		key.toLower();
		if (!g_BattleClansLadderDict.contains(key)) {
			g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, (char *)squad->abbreviation, BATTLECLANS | RED_ALERT_2_SKU, -1, 0, 0);
		}
		if (g_SquadInfoRequests == 0) {
			Draw_Player_List(0, false);
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A5220
	// CChatEventSink::OnLogout
	HRESULT __stdcall OnLogout(HRESULT result, User * user)
	{
		if (SUCCEEDED(result)) {
			Handle_User_Leave(user);
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A5240
	// CChatEventSink::OnServerError
	HRESULT __stdcall OnServerError(HRESULT result, LPCSTR ircmsg)
	{
		wchar_t text[512];
		if (!g_PlayingNetGame) {
			swprintf(text, L"%s", StringTable::LoadString("TXT_SERVER_ERROR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1617));
			PMessagePrintf(-1, text);
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A5290
	// CChatEventSink::OnConnection
	HRESULT __stdcall OnConnection(HRESULT result, LPCSTR motd)
	{
		g_OnConnectionResult = result;
		if (FAILED(result)) {
			g_IgnoreNetStatus = true;
		}
		switch (result) {
		case (long)CHAT_E_NICKINUSE:
			wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_LOGIN_USED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1669));
			SetEvent(g_WaitEventHandles[EV_ABORT]);
			break;
		case (long)CHAT_E_BADPASS:
			wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_BADPASS", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x166E));
			SetEvent(g_WaitEventHandles[EV_ABORT]);
			break;
		case (long)CHAT_E_BANNED:
			wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_BANNED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1673));
			SetEvent(g_WaitEventHandles[EV_ABORT]);
			break;
		case (long)CHAT_E_DISABLED:
			wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_DISABLED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1679));
			SetEvent(g_WaitEventHandles[EV_ABORT]);
			break;
		case (long)CHAT_E_SERIALBANNED:
			wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_BANNED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x167E));
			SetEvent(g_WaitEventHandles[EV_ABORT]);
			break;
		case (long)CHAT_E_SERIALDUP:
			wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_SERIALDUP", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1683));
			SetEvent(g_WaitEventHandles[EV_ABORT]);
			break;
		case (long)CHAT_E_SERIALUNKNOWN:
			wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_SERIALUNKNOWN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1688));
			SetEvent(g_WaitEventHandles[EV_ABORT]);
			break;
		case (long)CHAT_E_SKUSERIALMISMATCH:
			wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_SKUSERIALMISMATCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x168D));
			SetEvent(g_WaitEventHandles[EV_ABORT]);
			break;
		default:
			wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1693));
			SetEvent(g_WaitEventHandles[EV_ABORT]);
			break;
		case S_OK:
			if (icons_loaded == 0) {
				char const * gametypes;
				g_pChat->GetGametypeList(&gametypes);
				char * buffer = new char[strlen(gametypes) + 32];
				strcpy(buffer, gametypes);
				strcat(buffer, ",-1,0,18");
				char * token = strtok(buffer, ",");
				while (token) {
					long type = atol(token);
					unsigned char * bitmap;
					int bytes;
					char const * name;
					char const * url;
					g_pChat->GetGametypeInfo(type, g_ListIconHeight, &bitmap, &bytes, &name, &url);
					char bitmap_name[64];
					sprintf(bitmap_name, "gt%d.bmp", type);
					SurfaceCache.CacheBMP(bitmap_name, bitmap, bytes, 2);
					token = strtok(NULL, ",");
				}
				delete[] buffer;
				icons_loaded = TRUE;
			}
			if (g_ShowMOTD) {
				g_MessageOfTheDay = motd;
			} else {
				g_MessageOfTheDay.clear();
			}
			g_ConnectionLost = false;
			g_ChannelCount = 0;
			memset(&g_CurrentChannel, 0, sizeof(g_CurrentChannel));
			memset(&s_TempChannel, 0, sizeof(s_TempChannel));
			SetEvent(g_WaitEventHandles[EV_CONNECTED]);
			Find_Local_Address(&Session.LocalAddress);
			break;
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A55F0
	// CChatEventSink::OnMessageOfTheDay
	HRESULT __stdcall OnMessageOfTheDay(HRESULT result, LPCSTR motd)
	{
		if (FAILED(result)) {
			return 0;
		}
		char * buffer = strdup(motd);
		char * line = strtok(buffer, "\n");
		while (line) {
			wchar_t wide[1024];
			Char_To_Wide(wide, line, -1);
			PMessagePrintf(ColorSystem, wide);
			line = strtok(NULL, "\n");
		}
		free(buffer);
		PMessagePrintf(ColorSystem, L"\n");
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A5690
	// CChatEventSink::OnChannelCreate
	HRESULT __stdcall OnChannelCreate(HRESULT result, Channel * channel)
	{
		if (FAILED(result)) {
			PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_CHANCREATE_FAILED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x16C1));
			g_IsChannelCreator = 0;
			g_CurrentChannel.name[0] = 0;
			Close_Wonline_Wait(WOL_WAIT_CHANNEL_CREATE);
			return 0;
		}
		if (channel->type == CHANNELTYPE_CHAT) {
			PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_CREATED_CHAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x16CB), Narrow_To_Wide((char *)channel->name));
			memcpy(&g_CurrentChannel, channel, sizeof(g_CurrentChannel));
		} else {
			memset(g_UserInfo, 0, sizeof(g_UserInfo));
			strcpy(g_UserInfo[0].Name, g_NickName.get());
			g_UserInfo[0].House = Session.House;
			g_UserInfo[0].Unknown = 0;
			g_UserInfo[0].Color = Session.PrefColor;
			g_UserInfo[0].Accepted = 1;
			memcpy(&g_CurrentChannel, channel, sizeof(g_CurrentChannel));
		}
		g_IsChannelCreator = 1;
		g_ChannelCount++;
		DebugString("Created channel\n");
		if (g_pChat && channel->type != CHANNELTYPE_CHAT) {
			char info[80];
			memset(info, 0, sizeof(info));
			Encode_Channel_ExInfo(info);
			info[40] = 0;
			g_pChat->SetChannelExInfo(info);
		}
		Close_Wonline_Wait(WOL_WAIT_CHANNEL_CREATE);
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A5890
	// CChatEventSink::OnChannelJoin
	HRESULT __stdcall OnChannelJoin(HRESULT result, Channel *channel, User *user)
	{
		if (result == CHAT_E_STATUSERROR) {
			return 0;
		}
		int i;
		wchar_t joinname[64];
		joinname[0] = 0;
		if (channel) {
			Char_To_Wide(joinname, (char *)channel->name, -1);
			if (strncmp((char *)channel->name, g_LobbyPrefix, sizeof(LOB_PREFIX) - 1) == 0) {
				int lobby = atol((char *)channel->name + strlen(g_LobbyPrefix));
				int d = lobby / WOL_LOBBY_NUM;
				int m = lobby % WOL_LOBBY_NUM;
				if (d == 0) {
					swprintf(joinname, L"%s", g_Lobbies[m]);
				} else {
					swprintf(joinname, L"%s %d", g_Lobbies[m], d + 1);
				}
			}
		}
		if (FAILED(result)) {
			if (result == CHAT_E_CHANNELDOESNOTEXIST) {
				Channel *chan = NULL;
				for (i = 0; i < g_UserChannels.length(); i++) {
					g_UserChannels.getPointer(&chan, i);
					if (strcmp((char *)s_TempChannel.name, (char *)chan->name) == 0) {
						g_UserChannels.remove(i);
						break;
					}
				}
				for (i = 0; i < g_GameChannelList.length(); i++) {
					g_GameChannelList.getPointer(&chan, i);
					if (strcmp((char *)s_TempChannel.name, (char *)chan->name) == 0) {
						g_GameChannelList.remove(i);
						break;
					}
				}
				if (Is_Internal_Session()) {
					PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_GAME_CLOSED", NULL,
																		 "D:\\ra2mdpost\\wonline.cpp", 0x1739));
					SetEvent(g_WaitEventHandles[EV_ERROR]);
				} else {
					ODMessageBox(
						StringTable::LoadString("TXT_GAME_CLOSED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x173C), MB_OK,
						Wait_Callback_Thunk, false);
				}
			} else if (result == CHAT_E_BADCHANNELPASSWORD) {
				if (Is_Internal_Session()) {
					PMessagePrintf(ColorSystem,
								   StringTable::LoadString("TXT_BADPASS", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1743));
					SetEvent(g_WaitEventHandles[EV_ERROR]);
				} else {
					ODMessageBox(StringTable::LoadString("TXT_BADPASS", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1746), MB_OK,
								 Wait_Callback_Thunk, false);
				}
			} else if (result == CHAT_E_CHANNELFULL) {
				if (Is_Internal_Session()) {
					PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_CHANNEL_FULL", NULL,
																		 "D:\\ra2mdpost\\wonline.cpp", 0x174D));
					SetEvent(g_WaitEventHandles[EV_ERROR]);
				} else {
					ODMessageBox(
						StringTable::LoadString("TXT_CHANNEL_FULL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1750), MB_OK,
						Wait_Callback_Thunk, false);
					if (s_TempChannel.type == CHANNELTYPE_CHAT) {
						SetEvent(g_WaitEventHandles[EV_ERROR]);
					}
				}
			} else if (result == CHAT_E_BANNED) {
				ODMessageBox(StringTable::LoadString("TXT_JOINBAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1759), MB_OK,
							 Wait_Callback_Thunk, false);
				SetEvent(g_WaitEventHandles[EV_ERROR]);
				g_CurrentLobby++;
			} else {
				PMessagePrintf(
					ColorSystem,
					StringTable::LoadString("TXT_CANT_JOINCHAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1760), result);
				SetEvent(g_WaitEventHandles[EV_ERROR]);
			}
			g_JoinLobbyNow = (s_TempChannel.type != CHANNELTYPE_CHAT);
			g_IsChannelCreator = 0;
			g_CurrentChannel.name[0] = 0;
			memset(&s_TempChannel, 0, sizeof(Channel));
			Close_Wonline_Wait(WOL_WAIT_CHANNEL_JOIN);
			s_TempChannel.name[0] = 0;
			Refresh_Game_List();
			Draw_Player_List(0, false);
			SetEvent(g_WaitEventHandles[EV_CHAN_JOIN_FAIL]);
			HWND main = WS_Find_Dialog(IDD_WOL_CUSTOM_MATCH);
			if (main) {
				ShowWindow(main, SW_SHOW);
				OwnerDraw::SetUserData2(main, FALSE);
			}
			return 0;
		}

		s_TempChannel.name[0] = 0;
		if (user->flags & CHAT_USER_MYSELF) {
			memcpy(&g_CurrentChannel, channel, sizeof(Channel));
			memset(&s_TempChannel, 0, sizeof(Channel));
			Close_Wonline_Wait(WOL_WAIT_CHANNEL_JOIN);
			g_ChannelCount++;
			DebugString("Joined Channel\n");
			if (!Is_Internal_Session()) {
				PMessagePrintf(ColorSystem,
							   StringTable::LoadString("TXT_JOINED_S", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1790),
							   joinname);
			}
			if (channel->type == CHANNELTYPE_CHAT) {
				g_CurrentLobby = atol((char *)channel->name + strlen(g_LobbyPrefix));
				HWND main = WS_Find_Dialog(IDD_WOL_CUSTOM_MATCH);
				if (main) {
					EnableWindow(GetDlgItem(main, IDC_CHANNELS), TRUE);
					bool join = false;
					bool observe = false;
					HWND list = GetDlgItem(main, IDC_GAMES);
					int index = SendMessage(list, LB_GETCURSEL, 0, 0);
					if (index != LB_ERR) {
						index = SendMessage(list, LB_GETITEMDATA, index, 0);
						if (index >= 0 && index < g_GameChannelList.length()) {
							Channel choice;
							memset(&choice, 0, sizeof(choice));
							g_GameChannelList.get(choice, index);
							join = Can_Join_Channel(&choice, false, false);
							observe = Can_Join_Channel(&choice, false, true);
						}
					}
					EnableWindow(GetDlgItem(main, IDC_GAMES), TRUE);
					EnableWindow(GetDlgItem(main, IDC_JOINLEAVE), join || observe);
					EnableWindow(GetDlgItem(main, IDC_NEWCHAN), TRUE);
					EnableWindow(GetDlgItem(main, IDC_LOBBY_PLAYBUDDY), TRUE);
					EnableWindow(GetDlgItem(main, IDC_CLAN), TRUE);
					EnableWindow(GetDlgItem(main, IDC_TOURNAMENT), TRUE);
					EnableWindow(GetDlgItem(main, IDC_NEWS), TRUE);
					EnableWindow(GetDlgItem(main, IDC_OPTIONBTN), TRUE);
					EnableWindow(GetDlgItem(main, IDC_PAGE), TRUE);
					EnableWindow(GetDlgItem(main, IDC_BACK), TRUE);
					SetFocus(GetDlgItem(main, IDC_INPUT));
				}
			}
			if (channel->type == CHANNELTYPE_GAME) {
				Session.MPGameMode = First_Game_Mode();
				Session.ScenarioMaxPlayers = MAX_PLAYERS;
				LobbyObserverSlot = MAX_PLAYERS - 1;
				if (Session.MPGameMode) {
					Session.MPGameMode->RequestPlayerRefresh();
				}
				Clear_Vector(&Session.Players);
				Clear_Slot_Lists();
				Reset_Slots();
				NodeNameType *node = new NodeNameType;
				memset(node, 0, sizeof(NodeNameType));
				wcscpy(node->Name, Narrow_To_Wide((char *)user->name));
				node->Address = User_To_IPX_Address(user);
				Set_Initial_Player_Options(node);
				if (!Is_Internal_Session() && Game::ObserverMode) {
					node->Set_Country(LOBBY_OBSERVER);
					node->Slot.ModeTeamIndex = MODE_TEAM_OBSERVER;
				}
				Session.Players.Add(node);
				Session.GameName[0] = 0;
				if (!Is_Internal_Session()) {
					Darken_Surface(NULL, true);
					Load_Coop_Game_Setup_Art();
					HWND dlg = WS_Create_Dialog(ProgramInstance, IDD_WOL_GUEST, MainWindow, WOL_Guest_Dialog_Proc, FALSE);
					OwnerDraw::Show_Dialog(dlg, IDD_WOL_GUEST);
					HWND main = WS_Find_Dialog(IDD_WOL_CUSTOM_MATCH);
					if (main) {
						ShowWindow(main, SW_HIDE);
						OwnerDraw::SetUserData2(main, FALSE);
					}
					SendMessage(dlg, OD_SETTOP, 0, 1);
					ShowWindow(dlg, SW_NORMAL);
					memset(g_PlayerPings, -1, sizeof(g_PlayerPings));
					if (user->squadID != 0 && strlen((char *)user->squadabbrev) == 0) {
						g_SquadInfoRequests++;
						g_pChat->RequestSquadInfo(user->squadID);
					}
				}
			}
		} else {
			if (g_CurrentChannel.type == CHANNELTYPE_GAME) {
				VocClass::PlayGlobal(Rule->PlayerJoined, 1.0f, AUDIO_PAN_CENTER, NULL);
			}
			if (channel->type != CHANNELTYPE_CHAT && (g_GameStartRequested || g_GameStarted != GAME_START_NONE || g_StartGameReceived)) {
				g_pChat->RequestUserKick(user);
				return 0;
			}
			if (user->squadID != 0 && strlen((char *)user->squadabbrev) == 0) {
				g_SquadInfoRequests++;
				g_pChat->RequestSquadInfo(user->squadID);
			}
			{
				Wstring ladder_name;
				ladder_name.set((char *)user->name);
				ladder_name.toLower();
				if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
					Wstring name;
					bool found = false;
					for (i = 0; i < g_WDTTeamLookupQueue.length(); i++) {
						g_WDTTeamLookupQueue.get(name, i);
						if (name == ladder_name) {
							found = true;
							break;
						}
					}
					if (!found) {
						g_WDTTeamLookupQueue.addHead(ladder_name);
					}
				}
				if (!g_UserLocales.contains(ladder_name)) {
					Wstring name;
					bool found = false;
					for (i = 0; i < g_UserLocaleLookupQueue.length(); i++) {
						g_UserLocaleLookupQueue.get(name, i);
						if (name == ladder_name) {
							found = true;
							break;
						}
					}
					if (!found) {
						g_UserLocaleLookupQueue.addHead(ladder_name);
					}
				}
				if (!g_ActiveLadder->contains(ladder_name)) {
					g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, ladder_name.get(),
												  LADDER_CODE(g_GameSKU), -1, 0, 0);
				}
				if (!g_Highscores.contains(ladder_name)) {
					g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, ladder_name.get(),
												 LADDER_CODE(g_GameSKU));
				}
			}
			if (channel->type != CHANNELTYPE_CHAT) {
				for (i = 1; i < sizeof(g_UserInfo) / sizeof(ChannelUserInfo); i++) {
					g_UserInfo[i].Accepted = 0;
					EnableWindow(GetDlgItem(GameoptWindow(), IDC_ACCEPT), TRUE);
				}
				if (!g_IsChannelCreator) {
					HWND dialog = WS_Find_Dialog(IDD_WOL_GUEST);
					Enable_Player_Combos(dialog, true);
				}
				Clear_Accept_States();
			}
		}

		User newuser = *user;
		newuser.next = NULL;
		if (channel->type == CHANNELTYPE_CHAT) {
			Insert_User(&newuser);
		} else {
			int index = g_UserList.length();
			User temp_user;
			for (i = 0; i < g_UserList.length(); i++) {
				g_UserList.get(temp_user, i);
				if (Compare_Users(user, &temp_user) < 0) {
					index = i;
					break;
				}
			}
			g_UserList.add(newuser, index);
		}
		if (!(user->flags & CHAT_USER_MYSELF) && channel->type == CHANNELTYPE_CHAT && Is_Internal_Session()) {
			Wstring name((char *)user->name);
			g_PingQueue.addTail(name);
			if (g_PingsPending.length() == 0) {
				Service_Pending_Player_Pings();
			}
		}
		int players = g_UserList.length();
		int userinfoindex = 0;
		if (channel->type != CHANNELTYPE_CHAT) {
			{
				Wstring name((char *)user->name);
				userinfoindex = Player_Name_To_Index(name);
			}
			memmove(&g_UserInfo[userinfoindex + 1], g_UserInfo + userinfoindex,
					sizeof(ChannelUserInfo) * (MAX_USER_COUNT - 1 - userinfoindex));
			memset(&g_UserInfo[userinfoindex], 0, sizeof(ChannelUserInfo));
			strcpy(g_UserInfo[userinfoindex].Name, (char *)user->name);
			if (g_IsChannelCreator == 1) {
				if (!Is_Internal_Session()) {
					Update_Channel_Player_Limit();
				}
				if (Slots_Filled() && No_Observer_Slot()) {
					Wstring name((char *)user->name);
					WOL_Kick_User(&name);
				} else {
					int color = 0;
					int taken = 0;
					while (true) {
						g_UserInfo[userinfoindex].Color = color;
						taken = 0;
						for (i = 0; i < players; i++) {
							if (i != userinfoindex && g_UserInfo[i].Color == color) {
								color++;
								taken = 1;
							}
						}
						if (taken == 0) {
							break;
						}
					}
					NodeNameType *node = new NodeNameType;
					memset(node, 0, sizeof(NodeNameType));
					wcscpy(node->Name, Narrow_To_Wide((char *)user->name));
					node->Address = User_To_IPX_Address(user);
					if (Session.MPGameMode) {
						node->Set_Country(Session.MPGameMode->DefaultCountry());
					} else {
						node->Set_Country(LOBBY_RANDOM);
					}
					node->Set_Color(LOBBY_RANDOM);
					node->Set_Start(LOBBY_RANDOM);
					node->Set_Team(LOBBY_RANDOM);
					if (!Is_Internal_Session() && Slots_Filled()) {
						node->Set_Country(LOBBY_OBSERVER);
						node->Set_Color(LOBBY_RANDOM);
						node->Slot.ModeTeamIndex = MODE_TEAM_OBSERVER;
					}
					if ((user->flags & CHAT_USER_MYSELF) && !Is_Internal_Session() && Game::ObserverMode) {
						node->Set_Country(LOBBY_OBSERVER);
						node->Set_Color(LOBBY_RANDOM);
						node->Slot.ModeTeamIndex = MODE_TEAM_OBSERVER;
					}
					Session.Players.Add(node);
					Assign_Slot(node);
					if (Is_Internal_Session() && channel->type != CHANNELTYPE_CHAT) {
						if (Session.WOLWelcomeChoice != WOL_CHOICE_WORLD_DOMINATION) {
							DecodePubGameopt(g_MatchStartText, NULL);
						} else {
							Apply_Endpoint_Map(strchr(g_MatchStartText, ':'));
						}
						for (i = 0; i < Session.Scenarios.Count(); i++) {
							char const *filename = Session.Scenarios[i]->Get_Filename();
							if (stricmp(Session.ScenarioFileName, filename) == 0) {
								Set_Scenario_Info_From_Index(i);
								break;
							}
						}
						if (i >= Session.Scenarios.Count()) {
							Set_Scenario_Info_From_Index(0);
						}
					}
					Clear_Accept_States();
					Refresh_Selected_Mode();
					char options[3];
					options[0] = 'O';
					options[1] = (LobbyObserverSlot < 0 ? 8 : LobbyObserverSlot) + '0';
					options[2] = 0;
					DebugString("Sending observer slot of %c\n", options[1]);
					g_pChat->RequestPublicGameOptions(options);
					Send_Player_List();
					PumpGameopts(true, false);
					if (Is_Host()) {
						Broadcast_User_Pings();
						Request_All_User_Pings();
					}
				}
			} else if (!(user->flags & CHAT_USER_MYSELF)) {
				NodeNameType *node = new NodeNameType;
				memset(node, 0, sizeof(NodeNameType));
				wcscpy(node->Name, Narrow_To_Wide((char *)user->name));
				node->Address = User_To_IPX_Address(user);
				Set_Initial_Player_Options(node);
				Session.Players.Add(node);
				HWND dialog = WS_Find_Dialog(IDD_WOL_GUEST);
				Enable_Player_Combos(dialog, true);
				Clear_Accept_States();
			}
		}
		SetEvent(g_WaitEventHandles[EV_CHAN_JOINED]);
		Draw_Player_List(0, false);
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A70E0
	// CChatEventSink::OnChannelLeave
	HRESULT __stdcall OnChannelLeave(HRESULT result, Channel * channel, User * user)
	{
		if (FAILED(result)) {
			DebugString("OnChannelLeave with error!\n");
			return 0;
		}
		Handle_User_Leave(user);
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A7110
	// CChatEventSink::OnUserList
	HRESULT __stdcall OnUserList(HRESULT result, Channel * channel, User * users)
	{
		if (g_PlayingNetGame) {
			return 0;
		}

		static char keys[512];
		memset(keys, 0, sizeof(keys));
		Wstring ladder_name;

		if (FAILED(result)) {
			return 0;
		}

		SendDlgItemMessage(WS_Top_Window(), IDC_USERS, LB_RESETCONTENT, 0, 0);
		g_UserList.clear();

		unsigned int flags;
		int batch_count = 0;
		int user_count = 0;
		bool saw_owner = false;

		while (users != NULL) {
			user_count++;

			if (users->squadID != 0 && strlen((char *)users->squadabbrev) == 0) {
				g_SquadInfoRequests++;
				g_pChat->RequestSquadInfo(users->squadID);
			} else if (g_pNetUtil && users->squadID != 0 && strlen((char *)users->squadabbrev) != 0) {
				Wstring abbrev((char *)users->squadabbrev);
				abbrev.toLower();
				if (!g_BattleClansLadderDict.contains(abbrev)) {
					g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, (char *)users->squadabbrev, BATTLECLANS | RED_ALERT_2_SKU, -1, 0, 0);
				}
			}

			char name[128];
			flags = users->flags;
			strcpy(name, (char *)users->name);
			User copy = *users;
			copy.next = NULL;
			if (g_CurrentChannel.type == CHANNELTYPE_CHAT) {
				Insert_User(&copy);
			} else {
				g_UserList.addTail(copy);
			}

			if (flags & CHAT_USER_CHANNELOWNER) {
				saw_owner = true;
			}

			ladder_name.set((char *)users->name);
			ladder_name.toLower();

			if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
				if (!g_WDTTeams.contains(ladder_name)) {
					g_WDTTeamLookupQueue.addHead(ladder_name);
				}
			}

			if (!g_UserLocales.contains(ladder_name)) {
				g_UserLocaleLookupQueue.addHead(ladder_name);
			}

			if (!g_ActiveLadder->contains(ladder_name) && user_count < 100) {
				ladder_name.set((char *)users->name);
				ladder_name.toLower();
				strcat(keys, ladder_name.get());
				strcat(keys, ":");
				batch_count++;
			}

			if (batch_count > 20) {
				g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, keys, LADDER_CODE(g_GameSKU), -1, 0, 0);
				g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, keys, LADDER_CODE(g_GameSKU));
				batch_count = 0;
				memset(keys, 0, sizeof(keys));
			}

			if (g_CurrentChannel.type != CHANNELTYPE_CHAT && !g_IsChannelCreator) {
				Wstring nick((char *)users->name);
				int index = Player_Name_To_Index(nick);
				memset(&g_UserInfo[index], 0, sizeof(g_UserInfo[index]));
				strcpy(g_UserInfo[index].Name, (char *)users->name);
				if (stricmp((char *)users->name, g_NickName.get()) != 0) {
					if (Session.Players.Count() == 1) {
						wcscpy(Session.GameName, Narrow_To_Wide((char *)users->name));
					}
					NodeNameType * node = new NodeNameType;
					memset(node, 0, sizeof(NodeNameType));
					WideWstring wide = Widen((char *)users->name);
					wcscpy(node->Name, wide.get());
					node->Address = User_To_IPX_Address(users);
					Set_Initial_Player_Options(node);
					Session.Players.Add(node);
				}
			}

			users = users->next;
		}

		if (strlen(keys)) {
			g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, keys, LADDER_CODE(g_GameSKU), -1, 0, 0);
			g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, keys, LADDER_CODE(g_GameSKU));
		}

		if (g_CurrentChannel.type != CHANNELTYPE_CHAT) {
			if (!saw_owner) {
				User user;
				for (int i = 0; i < g_UserList.length(); i++) {
					if (g_UserList.get(user, i) && stricmp((char *)user.name, g_NickName.get()) == 0) {
						Handle_User_Leave(&user);
						break;
					}
				}
			}

			if (g_CurrentChannel.type != CHANNELTYPE_CHAT) {
				if (!g_IsChannelCreator && g_UserList.length() == 1 && stricmp((char *)users->name, g_NickName.get()) == 0) {
					Handle_User_Leave(users);
				}

				if (g_CurrentChannel.type != CHANNELTYPE_CHAT) {
					IsColorChangePending = 1;
					if (!g_IsChannelCreator) {
						HWND dialog = WS_Find_Dialog(IDD_WOL_GUEST);
						Enable_Player_Combos(dialog, true);
					}
					Clear_Accept_States();

					WOLOptionsClass options;
					rc_ptr<PlayerProfile> profile;
					if (options.IsStoreLoginAllowed()) {
						profile = Load_Profile(g_NickName);
					} else {
						profile = g_PlayerProfile;
					}
					Session.Set_Side(profile.Get()->Country, false);
					Session.Set_Color(profile.Get()->Color, false);

					if (Game::ObserverMode && !Is_Internal_Session()) {
						Session.Set_Side(LOBBY_OBSERVER, false);
						Session.Set_Color(LOBBY_RANDOM, false);
					}
					if (!Game::ObserverMode && !Is_Internal_Session() && Session.Chosen_House() == LOBBY_OBSERVER) {
						if (Session.Players.Count()) {
							Session.Set_Side(Session.Players[0]->Get_Country(), false);
							Session.Set_Color(Session.Players[0]->Get_Color(), false);
						} else {
							Session.Set_Side(LOBBY_RANDOM, false);
							Session.Set_Color(LOBBY_RANDOM, false);
						}
					}

					char buffer[128];
					{
						NetNumType net;
						NetNodeType node;
						unsigned short port;
						Session.LocalAddress.Get_Address(net, node, &port);
						sprintf(buffer, "R%d,%d,%d,%d,%x,%x,%x", Session.Chosen_House(), Session.Chosen_Color(), LOBBY_RANDOM, LOBBY_RANDOM, *(int *)node, (unsigned short)FirewallHelper.Detected, Session.PortBase);
					}
					DebugString("Sending private game options (%s)\n", buffer);
					User host;
					if (g_UserList.getHead(host)) {
						g_pChat->RequestPrivateGameOptions(&host, buffer);
					}
				}
			}
		}

		if (Is_Internal_Session() && g_CurrentChannel.type == CHANNELTYPE_CHAT && !Request_Match()) {
			SetEvent(g_WaitEventHandles[EV_ERROR]);
		}
		Draw_Player_List(0, false);
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A7B60
	// CChatEventSink::OnGameStart
	HRESULT __stdcall OnGameStart(HRESULT result, Channel * channel, User * users, int game_id)
	{
		bool all_found = true;
		int count = g_UserList.length();
		int listed = 0;
		g_PageReplyTimer = CDTimerClass<SystemTimerClass>(0);
		if (g_StartGameReceived)
			return S_OK;
		g_SuspendChatPump = TRUE;
		User *user = users;
		while (user) {
			++listed;
			Wstring name((char *)user->name);
			name.toLower();
			int i;
			for (i = 0; i < count; ++i) {
				User entry;
				g_UserList.get(entry, i);
				Wstring other((char *)entry.name);
				other.toLower();
				if (name == other)
					break;
			}
			if (i >= count) {
				all_found = false;
				break;
			}
			user = user->next;
		}
		bool ok = listed == count && all_found;
		if (!ok) {
			g_GameStartRequested = false;
			g_GameStarted = GAME_START_NONE;
		} else {
			if (Is_Matchmaking_Session()) {
				HWND dialog = WS_Find_Dialog(IDD_WOL_MATCHING);
				WS_Destroy_Dialog(dialog, 0);
			}
			HWND dialog = WS_Find_Dialog(IDD_WOL_FINDPAGE);
			WS_Destroy_Dialog(dialog, 0);
			WestwoodOnline_GameID = game_id;
			WestwoodOnline_GameSKU_TS = g_GameSKU;
			Game::Network::GameStockKeepingUnit = WORLDDOM_SKU;
			WestwoodOnline_Tournament = g_CurrentChannel.tournament;
			if (Is_Current_Channel_Flag_8())
				WestwoodOnline_Tournament = 2;
			strcpy(WestwoodOnline_LoginName, g_NickName.get());
			User *first = NULL;
			g_UserList.getPointer(&first, 0);
			if (first)
				strcpy(WestwoodOnline_UserName, (char *)first->name);
			WestwoodOnline_StartTime = time(NULL);
			DebugString("OnGameStart\n");
			if (channel)
				g_CurrentLobby = channel->reserved & 0xFF;
			g_StartGameRunning = false;
			g_StartGameReceived = true;
			User_List_To_Session_Players(users);
			g_GameStarted = GAME_START_DONE;
			DebugString("Starting a %d player game.\n", Session.NumPlayers);
			User *host = Get_Channel_Host();
			if (host)
				Char_To_Wide(Session.MasterPlayerName, (char *)host->name, -1);
			Session.MasterPlayerID = -1;
			Session.NumConnectionPairs = Build_Player_Pairs(Session.ConnectionPairs);
		}
		return S_OK;
	}

	// FUNCTION: GAMEMD 0x007A7EA0
	// CChatEventSink::OnPublicGameOptions
	HRESULT __stdcall OnPublicGameOptions(HRESULT result, Channel * channel, User * user, LPCSTR options)
	{
		static BasicTimerClass<SystemTimerClass> timer;
		if (FAILED(result)) return S_OK;
		char * buffer = strdup(options);
		bool scenario_changed = DecodePubGameopt(buffer, (char *)user->name);
		free(buffer);
		if (g_PlayingNetGame || g_GameStarted || options[0] == 'Z' || options[0] == 'W') return S_OK;
		bool isnew = false;
		if (Is_Channel_Owner()) return S_OK;
		if (Is_Internal_Session()) {
			WideWstring nickname = Wstring_To_Wide(g_NickName);
			NodeNameType * local = Find_Node(nickname.get());
			if (!local) return S_OK;
			if (local->Get_Country() < 0 || local->Get_Color() < 0) return S_OK;
			if (options[0] < '0' || options[0] > '9') return S_OK;
			if (g_UserList.length() == 2) g_pChat->RequestPublicGameOptions("A1");
			return S_OK;
		}
		HWND dialog = WS_Top_Window();
		if (!MultiplayerMapPreview) {
			if (scenario_changed) {
				isnew = true;
				timer = 0;
				DebugString("New scenario - requesting a map preview\n");
			}
			if (timer > 15 * TIMER_SECOND && (!MultiplayerMapPreview || !MultiplayerMapPreview->Get_Preview_Surface()) && !g_RecievingPreview) {
				if (Session.ScenarioFileName[0] && !Find_Local_Scenario(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest, Session.ScenarioIsOfficial, false)) {
					isnew = true;
					DebugString("Never recieved preview; re-requesting\n");
				} else {
					timer = 0;
				}
			}
			if (!Session.Is_Random_Map()) {
				bool exists = false;
				bool found = Find_Local_Scenario(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest, Session.ScenarioIsOfficial, false);
				if (found) {
					RawFileClass file(Session.ScenarioFileName);
					if (file.Is_Available()) exists = true;
				}
				if (found && !exists) {
					isnew = false;
				} else if (Is_Current_Channel_Tournament() && Session.Players[0]->Slot.Status) {
					Session.Players[0]->Slot.Status = 0;
					SendPublicGameopts("A0");
					EnableWindow(GetDlgItem(dialog, IDC_ACCEPT), false);
				}
				if (WS_Top_Window_ID() == IDD_WOL_GUEST) InvalidateRect(WS_Top_Window(), NULL, false);
			}
		} else {
			HWND item = GetDlgItem(dialog, IDC_WOLGUEST_BADMAP);
			if (item) ShowWindow(item, SW_HIDE);
			ShowWindow(GetDlgItem(dialog, IDC_PREVIEW_FRAME), SW_SHOWNORMAL);
		}
		if (isnew) {
			char options_str[64];
			sprintf(options_str, "P%s", Session.ScenarioFileName);
			User host;
			g_UserList.getHead(host);
			g_pChat->RequestPrivateGameOptions(&host, options_str);
			DebugString("Sent private game option packet requesting a preview download\n");
			Poke_The_Host();
			return S_OK;
		}
		return S_OK;
	}

	// FUNCTION: GAMEMD 0x007A8260
	// CChatEventSink::OnPrivateGameOptions
	HRESULT __stdcall OnPrivateGameOptions(HRESULT result, User * user, LPCSTR options)
	{
		if (g_PlayingNetGame) return S_OK;
		if (g_GameStarted && options[0] != 'Z') return S_OK;
		if (Is_Internal_Session() && options[0] != 'Z') return S_OK;
		int existing_user;
		{
			Wstring name((char *)user->name);
			existing_user = Player_Name_To_Index(name);
		}
		if (existing_user == -1) return S_OK;
		switch (options[0]) {
		case 'Z':
			if (options[1] == '4') {
				DebugString("Got PRIVATE_OPTION_PORT_NOTIFICATION from %s\n", (char *)user->name);
				unsigned int port = atol(options + 2);
				DebugString("Player %s is telling us we should send to port %d\n", (char *)user->name, port & 0xFFFF);
				for (int i = 0; i < ARRAY_SIZE(Session.Slots); ++i) {
					if (!stricmp(Wide_To_Narrow(Session.Slots[i]->Name), (char *)user->name)) {
						Session.OtherPlayersMangledPorts[i] = (unsigned short)port;
						break;
					}
				}
			}
			break;
		case 'R': {
			char * buffer = strdup(options + 1);
			int index = -1;
			int row = 0;
			for (; row < ARRAY_SIZE(Session.Slots); ++row) {
				Wstring name = Wstring_Narrow(Session.Slots[row]->Name);
				if (!stricmp(name.get(), (char *)user->name)) { index = row; break; }
			}
			if (index != -1) {
				char * token = strtok(buffer, ",");
				int country = 0;
				if (token) country = atol(token);
				token = strtok(NULL, ",");
				int color = 0;
				if (token) color = atol(token);
				token = strtok(NULL, ",");
				int start = 0;
				if (token) start = atol(token);
				token = strtok(NULL, ",");
				int team = 0;
				if (token) team = atol(token);
				token = strtok(NULL, ",");
				unsigned int ip = 0;
				sscanf(token, "%X", &ip);
				IPXAddressClass address;
				if (ip) {
					NetNumType net;
					NetNodeType node;
					memset(net, 0, sizeof(net));
					memset(node, 0, sizeof(node));
					memcpy(node, &ip, sizeof(ip));
					address.Set_Address(net, node, 0);
					Session.PlayerLocalAddress[row] = address;
				}
				token = strtok(NULL, ",");
				unsigned int port = 0;
				if (token) sscanf(token, "%X", &port);
				Session.PlayerFirewall[row] = port;
				token = strtok(NULL, ",");
				unsigned int value = 0;
				if (token) sscanf(token, "%X", &value);
				Session.PlayerPortBase[row] = value;
				DebugString("Got private options from %s: House=%d, Color=%d, Start=%d, Ally=%d, LocalAddress=%s, firewall=%08X, port_base=%d\n", (char *)user->name, country, color, start, team, address.As_String(NULL), Session.PlayerFirewall[row], value);
				HWND window = WS_Find_Dialog(IDD_WOL_GAMEOPT);
				if (!window) window = WS_Find_Dialog(IDD_WOL_GUEST);
				int old_country = Session.Slots[row]->Get_Country();
				NodeNameType * player = Session.Slots[row];
				bool become_observer = false, become_player = false, changed = false;
				if (old_country == LOBBY_OBSERVER) {
					if (country != old_country) become_player = true;
				} else if (country == LOBBY_OBSERVER) become_observer = true;
				User * host = Get_Channel_Host();
				if (host && !stricmp((char *)host->name, g_NickName.text()) && row == 0 && become_observer && Session.MPGameMode && !Session.MPGameMode->AreObserversAllowed()) {
					become_observer = false;
					changed = true;
				}
				if (become_player) {
					host = Get_Channel_Host();
					if (host && !stricmp((char *)host->name, g_NickName.text())) {
						if (Slots_Filled()) {
							Set_Slot_Node(window, Slot_Control_Id(row), LobbyObserverEntry, SLOT_NOTIFY_NONE);
							changed = true;
							Send_Player_List();
							PumpGameopts(true, false);
							Draw_Player_List(0, false);
						} else {
							player->Set_Country(LOBBY_RANDOM);
							player->Slot.ModeTeamIndex = 0;
							Set_Slot_Node(window, Slot_Control_Id(LobbyObserverSlot), LobbyObserverEntry, SLOT_NOTIFY_NONE);
							index = Assign_Slot(player);
							Set_Slot_Node(window, Slot_Control_Id(index), player, SLOT_NOTIFY_NONE);
							Send_Player_List();
							Session.PlayerFirewall[index] = Session.PlayerFirewall[row];
							Session.PlayerLocalAddress[index] = Session.PlayerLocalAddress[row];
							Session.PlayerPortBase[index] = Session.PlayerPortBase[row];
						}
					}
				}
				if (become_observer) {
					host = Get_Channel_Host();
					if (host && !stricmp((char *)host->name, g_NickName.text())) {
						if (No_Observer_Slot()) {
							Set_Slot_Node(window, Slot_Control_Id(index), LobbyOpenEntry, SLOT_NOTIFY_NONE);
							Send_Player_List();
						} else {
							player->Set_Country(LOBBY_OBSERVER);
							player->Slot.ModeTeamIndex = MODE_TEAM_OBSERVER;
							Set_Slot_Node(window, Slot_Control_Id(index), LobbyOpenEntry, SLOT_NOTIFY_NONE);
							Set_Slot_Node(window, Slot_Control_Id(LobbyObserverSlot), player, SLOT_NOTIFY_NONE);
							Send_Player_List();
							Fill_Observer_Combo(window, Player_Side_Combo_ID(LobbyObserverSlot));
							int observer_control = Slot_Control_Id(LobbyObserverSlot);
							SendMessage(GetDlgItem(window, observer_control), OD_DRAWDISABLED, 0, TRUE);
							int control = Player_Color_Combo_ID(LobbyObserverSlot);
							Fill_Random_Color_Combo(window, control);
							Select_Color_Combo(window, control, LOBBY_COLOR_OBSERVER);
							index = LobbyObserverSlot;
							PumpGameopts(true, false);
							Draw_Player_List(0, false);
							Session.PlayerFirewall[index] = Session.PlayerFirewall[row];
							Session.PlayerLocalAddress[index] = Session.PlayerLocalAddress[row];
							Session.PlayerPortBase[index] = Session.PlayerPortBase[row];
							goto request_done;
						}
						goto refresh_options;
					}
				}
				if (changed) goto request_done;
				bool country_changed = old_country != country;
				if (Session.MPGameMode && !Session.MPGameMode->IsCountryAllowed(country)) {
					country = Session.MPGameMode->IsCountryAllowed(old_country) ? old_country : Session.MPGameMode->DefaultCountry();
					country_changed = true;
				}
				if (country_changed) Session.Slots[index]->Set_Country(country);
				bool color_changed = Session.Slots[index]->Get_Color() != color;
				if (color_changed) {
					if (Session.Is_Color_Used(color)) color = LOBBY_RANDOM;
					Session.Slots[index]->Set_Color(color);
				}
				bool start_changed = Session.Slots[index]->Get_Start() != start;
				if (start_changed) {
					if (Is_Start_Taken(start)) start = LOBBY_RANDOM;
					Session.Slots[index]->Set_Start(start);
				}
				bool team_changed = Session.Slots[index]->Get_Team() != team;
				if (team_changed) {
					if (Session.MPGameMode && !Session.MPGameMode->CanAllyWith(team)) {
						if (Session.MPGameMode) {
							Session.Slots[index]->Set_Team(Session.MPGameMode->DefaultTeam());
						} else {
							Session.Slots[index]->Set_Team(LOBBY_RANDOM);
						}
					} else {
						Session.Slots[index]->Set_Team(team);
					}
				}
				if (!country_changed && !color_changed && !start_changed && !team_changed) goto request_done;
			} else goto request_done;
	refresh_options:
			PumpGameopts(true, false);
			Draw_Player_List(0, false);
	request_done:
			free(buffer);
			break;
		}
		case 'P': {
			if (g_IsChannelCreator != 1) break;
			DebugString("Received private preview request from channel guest\n");
			if (g_UserList.length() >= 2) {
				User temp;
				User * host = Get_Channel_Host();
				if (host && !stricmp((char *)host->name, g_NickName.text()) && !g_GameStarted && g_CurrentChannel.type && MultiplayerMapPreview && MultiplayerMapPreview->Get_Preview_Surface() && IsRandomMap) {
					int found = Player_Name_To_Index((char *)user->name);
					if (found != -1) {
						g_UserList.get(temp, found);
						temp.next = NULL;
						User_List_To_Session_Players(&temp);
						int old = g_SuspendChatPump;
						g_SuspendChatPump = true;
						Send_Preview_To_Guests(MultiplayerMapPreview);
						g_SuspendChatPump = old;
					}
				}
			}
			break;
		}
		}
		return S_OK;
	}

	// FUNCTION: GAMEMD 0x007A8DA0
	// CChatEventSink::OnPublicMessage
	HRESULT __stdcall OnPublicMessage(HRESULT result, Channel * channel, User * user, LPCSTR text)
	{
		if (g_PlayingNetGame)
			return 0;
		if (FAILED(result))
			return 0;
		if (Is_Internal_Session()) {
			if (user->flags & CHAT_USER_CHANNELOWNER) {
				Handle_Matchmaking_Command(text, false);
				return 0;
			}
			return 0;
		}
		bool allowed;
		{
			Wstring narrow(text);
			allowed = Is_User_Message_Shown(user);
		}
		if (!allowed)
			return 0;
		if (!Is_User_Shown(user))
			return 0;
		WideWstring wide = Widen(text);
		int color = ColorUser;
		if (user->flags & CHAT_USER_CHANNELOWNER) {
			color = ColorOp;
		}
		if (stricmp(Session.Handle, (char *)user->name) != 0) {
			PMessagePrintf(color, L"[%hs] : %s", user->name, wide.get());
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A8ED0
	// CChatEventSink::OnPublicUnicodeMessage
	HRESULT __stdcall OnPublicUnicodeMessage(HRESULT result, Channel * channel, User * user, const unsigned short * text)
	{
		if (g_PlayingNetGame) {
			return 0;
		}
		if (FAILED(result)) {
			return 0;
		}
		WideWstring wide(text);
		if (!Is_Text_Shown(user, &wide)) {
			return 0;
		}
		if (!Is_User_Shown(user)) {
			return 0;
		}
		int color = ColorUser;
		if (user->flags & CHAT_USER_CHANNELOWNER) {
			color = ColorOp;
		}
		if (stricmp(Session.Handle, (char *)user->name) != 0) {
			PMessagePrintf(color, L"[%hs] : %s", user->name, wide.get());
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A8FC0
	// CChatEventSink::OnPrivateMessage
	HRESULT __stdcall OnPrivateMessage(HRESULT result, User * user, LPCSTR text)
	{
		if (g_PlayingNetGame)
			return 0;
		if (FAILED(result))
			return 0;
		if (Is_Internal_Session()) {
			if (user->flags & CHAT_USER_CHANNELOWNER) {
				Handle_Matchmaking_Command(text, true);
				return 0;
			}
			DebugString("Received message from non-channel owner %s: %s\n", user->name, text);
			return 0;
		}
		bool allowed;
		{
			Wstring narrow(text);
			allowed = Is_User_Message_Shown(user);
		}
		if (!allowed)
			return 0;
		if (!Is_User_Shown(user))
			return 0;
		WideWstring wide = Widen(text);
		int color = ColorPriv;
		if (user->flags & CHAT_USER_CHANNELOWNER) {
			color = ColorOp;
		}
		if (stricmp(Session.Handle, (char *)user->name) != 0) {
			PMessagePrintf(color, L"%hs : %s", user->name, wide.get());
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A9110
	// CChatEventSink::OnPrivateUnicodeMessage
	HRESULT __stdcall OnPrivateUnicodeMessage(HRESULT result, User * user, const unsigned short * text)
	{
		if (g_PlayingNetGame) {
			return 0;
		}
		if (FAILED(result)) {
			return 0;
		}
		WideWstring wide(text);
		if (!Is_Text_Shown(user, &wide)) {
			return 0;
		}
		if (!Is_User_Shown(user)) {
			return 0;
		}
		int color = ColorPriv;
		if (user->flags & CHAT_USER_CHANNELOWNER) {
			color = ColorOp;
		}
		if (stricmp(Session.Handle, (char *)user->name) != 0) {
			PMessagePrintf(color, L"%hs : %s", user->name, wide.get());
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A9200
	// CChatEventSink::OnPaged
	HRESULT __stdcall OnPaged(HRESULT result, User * user, LPCSTR text)
	{
		if (FAILED(result)) {
			return 0;
		}
		WideWstring wide = Widen(text);
		if (!Is_Text_Shown(user, &wide)) {
			return 0;
		}
		if (!Is_User_Shown(user)) {
			return 0;
		}
		strcpy(g_LastPagerName, (char *)user->name);
		if (g_PlayingNetGame) {
			wchar_t message[256];
			swprintf(message, L"(%hs) %s", user->name, wide.get());
			int scheme = GadgetClass::Get_Color_Scheme();
			Session.Messages.Add_Message(NULL, 0, message, scheme, TPF_TEXT, int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
			Session.Messages.Add_Message(NULL, 0, StringTable::LoadString("TXT_HOW_TO_REPLY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1F82), scheme, TPF_TEXT, int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
			Map.Flag_To_Redraw(GS_REDRAW_DIRTY);
			SMessagePrintf(ColorPaged, L"(%hs) %s", user->name, wide.get());
			g_PageReplyTimer = 5 * TIMER_SECOND;
		} else {
			HWND top = WS_Top_Window();
			while (top) {
				if (GetDlgItem(top, IDC_PMESSAGES)) {
					PMessagePrintf(ColorPaged, L"(%hs) %s", user->name, wide.get());
					break;
				}
				if (GetDlgItem(top, IDC_SMESSAGES)) {
					SMessagePrintf(ColorPaged, L"(%hs) %s", user->name, wide.get());
				}
				top = WS_Next_Lower_Dialog(top);
			}
			if (!top) {
				ReleaseCapture();
				Darken_Surface(NULL, true);
				top = OwnerDraw::Begin_Dialog(IDD_WOL_PAGE_REPLY, (DLGPROC)WOL_Page_Reply_Dialog_Proc, 0);
				if (top) {
					SetFocus(top);
					PMessagePrintf(ColorPaged, L"(%hs) %s", user->name, wide.get());
					ShowWindow(top, SW_SHOWNORMAL);
				}
			}
			Set_Item_Text(GetDlgItem(top, IDC_PAGE_REPLYTO), Buddy_Name_From_List(GetDlgItem(top, IDC_PMESSAGES)));
		}
		if (g_ChatAutoReplyEnabled) {
			g_pChat->RequestPrivateUnicodeMessage(user, g_ChatReplyMsg.get());
		}
		VocClass::PlayGlobal(Rule->IncomingMessage, 1.0f, AUDIO_PAN_CENTER);
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A9550
	// CChatEventSink::OnPagedUnicode
	HRESULT __stdcall OnPagedUnicode(HRESULT result, User * user, const unsigned short * text)
	{
		if (FAILED(result)) {
			return 0;
		}
		bool allowed;
		{
			WideWstring wide(text);
			allowed = Is_Text_Shown(user, &wide);
		}
		if (!allowed) {
			return 0;
		}
		if (!Is_User_Shown(user)) {
			return 0;
		}
		if (g_PlayingNetGame) {
			wchar_t message[256];
			swprintf(message, L"(%hs) %s", user->name, text);
			int scheme = GadgetClass::Get_Color_Scheme();
			Session.Messages.Add_Message(NULL, 0, message, scheme, TPF_TEXT, int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
			Map.Flag_To_Redraw(GS_REDRAW_DIRTY);
			SMessagePrintf(ColorPaged, L"(%hs) %s", user->name, text);
		} else {
			HWND top = WS_Top_Window();
			while (top) {
				if (GetDlgItem(top, IDC_PMESSAGES)) {
					PMessagePrintf(ColorPaged, L"(%hs) %s", user->name, text);
					break;
				}
				if (GetDlgItem(top, IDC_SMESSAGES)) {
					SMessagePrintf(ColorPaged, L"(%hs) %s", user->name, text);
				}
				top = WS_Next_Lower_Dialog(top);
			}
			if (!top) {
				ReleaseCapture();
				Darken_Surface(NULL, true);
				top = OwnerDraw::Begin_Dialog(IDD_WOL_PAGE_REPLY, (DLGPROC)WOL_Page_Reply_Dialog_Proc, 0);
				SetFocus(top);
				PMessagePrintf(ColorPaged, L"(%hs) %s", user->name, text);
				ShowWindow(top, SW_SHOWNORMAL);
			}
			Set_Item_Text(GetDlgItem(top, IDC_PAGE_REPLYTO), Buddy_Name_From_List(GetDlgItem(top, IDC_PMESSAGES)));
		}
		if (g_ChatAutoReplyEnabled) {
			g_pChat->RequestPrivateUnicodeMessage(user, g_ChatReplyMsg.get());
		}
		VocClass::PlayGlobal(Rule->IncomingMessage, 1.0f, AUDIO_PAN_CENTER);
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A9800
	// CChatEventSink::OnPageSend
	HRESULT __stdcall OnPageSend(HRESULT result)
	{
		wchar_t message[128];
		if (result == S_OK) {
			SMessagePrintf(ColorSystem, StringTable::LoadString("TXT_PAGESENT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1FFD));
			return 0;
		}
		if (result == CHAT_S_PAGE_OFF) {
			swprintf(message, StringTable::LoadString("TXT_PAGEDISABLED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2001));
		} else if (result == CHAT_S_PAGE_NOTHERE) {
			swprintf(message, StringTable::LoadString("TXT_PAGEUSERGONE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2003));
		} else {
			swprintf(message, StringTable::LoadString("TXT_PAGEFAILED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2005));
		}
		HWND top = WS_Top_Window();
		if (top) {
			if (GetDlgItem(top, IDC_PMESSAGES)) {
				PMessagePrintf(ColorSystem, message);
				return 0;
			}
			if (GetDlgItem(top, IDC_SMESSAGES)) {
				SMessagePrintf(ColorSystem, message);
				return 0;
			}
		}
		if (Session.Is_In_Game()) {
			int scheme = GadgetClass::Get_Color_Scheme();
			Session.Messages.Add_Message(NULL, 0, message, scheme, TPF_TEXT, int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007A9970
	// CChatEventSink::OnFind
	HRESULT __stdcall OnFind(HRESULT result, Channel *channel)
	{
		HWND find_dialog = WS_Find_Dialog(IDD_WOL_FINDPAGE);
		WolEntryState status = WOL_ENTRY_STATE_NONE;

		if (g_BuddyFindName.length() != 0) {
			g_BuddyStatus.getValue(g_BuddyFindName, status);

			char name[64];
			name[0] = 0;

			if (channel) {
				if (channel->type == CHANNELTYPE_CHAT) {
					if (!strnicmp((char *)channel->name, g_QuickMatchPrefix, strlen(g_QuickMatchPrefix)))
						status = WOL_ENTRY_STATE_QUICKMATCH;
					else if (!strnicmp((char *)channel->name, g_WDTPrefix, strlen(g_WDTPrefix)))
						status = WOL_ENTRY_STATE_WDT;
					else
						status = WOL_ENTRY_STATE_LOBBY;
				} else {
					status = WOL_ENTRY_STATE_GAME;
					Wstring lookup_name((char *)channel->name);
					Channel game;
					if (Find_Channel(&lookup_name, &g_GameChannelList, &game)) {
						if (Is_Channel_Flag_12(&game)) status = WOL_ENTRY_STATE_WDT;
						else if (Is_Channel_Flag_11(&game)) status = WOL_ENTRY_STATE_QUICKMATCH;
					}
				}

				if (g_BuddyFindName.length() > 0)
					g_BuddyChannels.add(g_BuddyFindName, *channel);

				strcpy(name, (char *)channel->name);
				if (!strncmp(name, g_LobbyPrefix, sizeof(LOB_PREFIX) - 1)) {
					int value = atol(name + strlen(g_LobbyPrefix));
					int division = value / WOL_LOBBY_NUM;
					int remainder = value % WOL_LOBBY_NUM;
					if (division == 0)
						sprintf(name, "%s", g_Lobbies[remainder]);
					else
						sprintf(name, "%s %d", g_Lobbies[remainder], division + 1);
				}
			} else {
				if (g_BuddyFindName.length() > 0) {
					g_BuddyChannels.remove(g_BuddyFindName);
				}

				if (result == CHAT_S_FIND_NOCHAN) {
					status = WOL_ENTRY_STATE_ONLINE;
				} else if (result == CHAT_S_FIND_NOTHERE) {
					status = WOL_ENTRY_STATE_OFFLINE;
				} else if (result == CHAT_S_FIND_OFF) {
					status = WOL_ENTRY_STATE_FIND_OFF;
				}
			}

			if (g_BuddyFindName.length() > 0) {
				g_BuddyStatus.add(g_BuddyFindName, status);
				g_BuddyFindName.clear();
				HWND dialog = WS_Find_Dialog(IDD_WOL_BUDDY_LIST);
				if (dialog) Refresh_Buddy_List(dialog);
			}
			Request_Next_Buddy_Find();
			return 0;
		} else {
			if (find_dialog) {
				if (WS_Top_Window() != find_dialog) return 0;

				WideWstring location;
				HWND label = GetDlgItem(find_dialog, IDC_STATUS);

				if (channel && label) {
					if (channel->type == CHANNELTYPE_CHAT &&
						!strncmp((char *)channel->name, g_LobbyPrefix, strlen(g_LobbyPrefix))) {
						int value = atol((char *)channel->name + strlen(g_LobbyPrefix));
						int division = value / WOL_LOBBY_NUM;
						location.set(g_Lobbies[value % WOL_LOBBY_NUM]);
						if (division != 0) {
							location += L" ";
							location += WideWstring_FromInt(division + 1);
						}
					} else {
						location.set(Narrow_To_Wide((char *)channel->name));
					}
				} else if (result == CHAT_S_FIND_NOTHERE) {
					location.set(StringTable::LoadString(
						"TXT_FINDPAGE_NOT_ONLINE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2045));
				} else if (result == CHAT_S_FIND_NOCHAN) {
					location.set(StringTable::LoadString(
						"TXT_FINDPAGE_NOT_IN_CHANNEL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2047));
				} else if (result == CHAT_S_FIND_OFF) {
					location.set(StringTable::LoadString(
						"TXT_FINDPAGE_FIND_DISABLED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2049));
				} else {
					location.set(StringTable::LoadString(
						"TXT_FINDPAGE_NOT_ONLINE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x204B));
				}
				SendMessageA(label, OD_SETTEXTW, 0, (LPARAM)location.text());
				return 0;
			}

			wchar_t text[128];

			if (channel) {
				if (channel->type == CHANNELTYPE_CHAT &&
					!strncmp((char *)channel->name, g_LobbyPrefix, strlen(g_LobbyPrefix))) {
					int value = atol((char *)channel->name + strlen(g_LobbyPrefix));
					int division = value / WOL_LOBBY_NUM;
					int remainder = value % WOL_LOBBY_NUM;
					WideWstring lobby(g_Lobbies[remainder]);
					if (division != 0) {
						lobby += L" ";
						lobby += WideWstring_FromInt(division + 1);
					}
					wchar_t const *user_name = Narrow_To_Wide(g_FindUserName);
					wchar_t const *lobby_name = lobby.get();
					swprintf(text, StringTable::LoadString(
						"TXT_USER_FOUND", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x205E),
						user_name, lobby_name);
				} else {
					wchar_t const *user_name = Narrow_To_Wide(g_FindUserName);
					wchar_t const *channel_name = Narrow_To_Wide((char *)channel->name);
					swprintf(text, StringTable::LoadString(
						"TXT_USER_FOUND", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2060),
						user_name, channel_name);
				}
			} else if (result == CHAT_S_FIND_NOTHERE) {
				swprintf(text, StringTable::LoadString(
					"TXT_USER_NOT_ONLINE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2067),
					Narrow_To_Wide(g_FindUserName));
			} else if (result == CHAT_S_FIND_NOCHAN) {
				swprintf(text, StringTable::LoadString(
					"TXT_USER_NOT_IN_CHANNEL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2069),
					Narrow_To_Wide(g_FindUserName));
			} else if (result == CHAT_S_FIND_OFF) {
				swprintf(text, StringTable::LoadString(
					"TXT_USER_FIND_DISABLED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x206B),
					Narrow_To_Wide(g_FindUserName));
			} else {
				swprintf(text, StringTable::LoadString(
					"TXT_USER_NOT_ONLINE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x206D),
					Narrow_To_Wide(g_FindUserName));
			}

			HWND dialog = WS_Top_Window();
			if (dialog) {
				if (GetDlgItem(dialog, IDC_PMESSAGES)) {
					PMessagePrintf(ColorSystem, text);
					return 0;
				}
				if (GetDlgItem(dialog, IDC_SMESSAGES)) {
					SMessagePrintf(ColorSystem, text);
					return 0;
				}
			}
			if (Session.Is_In_Game()) {
				int color = GadgetClass::Get_Color_Scheme();
				Session.Messages.Add_Message(
					NULL, 0, text, color, TPF_TEXT,
					(int)(Rule->MessageDelay * (double)TICKS_PER_MINUTE), false);
			}
			g_FindUserName[0] = 0;
			return 0;
		}
	}

	// FUNCTION: GAMEMD 0x007AA6A0
	// CChatEventSink::OnSystemMessage
	HRESULT __stdcall OnSystemMessage(HRESULT result, LPCSTR message)
	{
		if (!g_PlayingNetGame && SUCCEEDED(result)) {
			PMessagePrintf(ColorSystem, L">>> %hs", message);
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AA6D0
	// CChatEventSink::OnNetStatus
	HRESULT __stdcall OnNetStatus(HRESULT result)
	{
		wchar_t message[256];
		if (g_IgnoreNetStatus) {
			SetEvent(g_WaitEventHandles[EV_NETIGNORE]);
			g_LastIgnoredStatus = result;
			return 0;
		}
		if (result == CHAT_S_CON_DISCONNECTED) {
			if (g_PlayingNetGame && g_ConnectionLost) {
			} else if (g_PlayingNetGame) {
				message[0] = 0;
				swprintf(message, StringTable::LoadString("TXT_WOL_CONNLOST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x210C));
				int scheme = GadgetClass::Get_Color_Scheme();
				Session.Messages.Add_Message(NULL, 0, message, scheme, TPF_TEXT, int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
				Map.Flag_To_Redraw(GS_REDRAW_DIRTY);
				g_ConnectionLost = true;
				g_ChannelCount = 0;
				Clear_Channel(g_CurrentChannel);
				Clear_Channel(s_TempChannel);
				DebugString("NetStatus disconnect ingame\n");
			} else {
				if (WS_Find_Dialog(IDD_WOL_CUSTOM_MATCH)) {
					ODMessageBox(StringTable::LoadString("TXT_YOURE_DISCON", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x211E), MB_OK, Wait_Callback_Thunk, false);
				}
				g_IgnoreNetStatus = true;
				g_ConnectionLost = true;
				SetEvent(g_WaitEventHandles[EV_ABORT]);
				g_ChannelCount = 0;
				Clear_Channel(g_CurrentChannel);
				Clear_Channel(s_TempChannel);
				DebugString("NetStatus disconnect not in game \n");
			}
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AA870
	// CChatEventSink::OnChannelList
	HRESULT __stdcall OnChannelList(HRESULT result, Channel * channels)
	{
		Wstring name;
		char keys[512 + 1];
		memset(keys, 0, sizeof(keys));
		int counter = 0;
		ArrayList<Channel> pinged;

		if (g_PlayingNetGame) {
			return 0;
		}

		unsigned int type = CHANNELTYPE_CHAT;
		if (result == CHAT_S_PINGLIST) {
			type = CHANNELTYPE_GAME;
		} else {
			g_ChanListQueue.removeHead(type);
			if (FAILED(result)) {
				return 0;
			}
			if (type == CHANNELTYPE_CHAT) {
				g_UserChannels.clear();
			} else {
				DebugString("clearing game list\n");
				Channel chan;
				memset(&chan, 0, sizeof(chan));
				for (int i = 0; i < g_GameChannelList.length(); i++) {
					g_GameChannelList.get(chan, i);
					if (chan.latency != -1) {
						pinged.addTail(chan);
					}
				}
				g_GameChannelList.clear();
			}
		}

		while (channels != NULL) {
			if (channels->type == CHANNELTYPE_CHAT) {
				g_UserChannels.addTail(*channels);
			} else if (result == CHAT_S_PINGLIST) {
				if (channels->latency != -1) {
					Channel * game = NULL;
					for (int j = 0; j < g_GameChannelList.length(); j++) {
						g_GameChannelList.getPointer(&game, j);
						if (game && strcmp((char *)game->name, (char *)channels->name) == 0) {
							DebugString("Setting ping %d for %s\n", channels->latency, channels->name);
							game->latency = channels->latency;
							break;
						}
					}
				}
			} else {
				g_GameChannelList.addTail(*channels);
				for (int k = 0; k < pinged.length(); k++) {
					Channel old;
					pinged.get(old, k);
					if (strcmp((char *)old.name, (char *)channels->name) == 0) {
						DebugString("restoring ping %d for channel %s\n", old.latency, channels->name);
						channels->latency = old.latency;
						break;
					}
				}

				name.set((char *)channels->name);
				name.truncate('\'');
				name.toLower();
				if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
					Wstring temp;
					bool found = false;
					for (int m = 0; m < g_WDTTeamLookupQueue.length(); m++) {
						g_WDTTeamLookupQueue.get(temp, m);
						if (temp == name) {
							found = true;
							break;
						}
					}
					if (!found) {
						g_WDTTeamLookupQueue.addHead(name);
					}
				}

				if (!g_UserLocales.contains(name)) {
					Wstring temp;
					bool found = false;
					for (int n = 0; n < g_UserLocaleLookupQueue.length(); n++) {
						g_UserLocaleLookupQueue.get(temp, n);
						if (temp == name) {
							found = true;
							break;
						}
					}
					if (!found) {
						g_UserLocaleLookupQueue.addHead(name);
					}
				}

				if (!g_ActiveLadder->contains(name)) {
					strcat(keys, name.get());
					strcat(keys, ":");
					counter++;
				}
			}

			if (counter > 20) {
				g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, keys, LADDER_CODE(g_GameSKU), -1, 0, 0);
				g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, keys, LADDER_CODE(g_GameSKU));
				counter = 0;
				memset(keys, 0, sizeof(keys) - 1);
			}
			channels = channels->next;
		}

		if (counter != 0) {
			g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, keys, LADDER_CODE(g_GameSKU), -1, 0, 0);
			g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, keys, LADDER_CODE(g_GameSKU));
			memset(keys, 0, sizeof(keys) - 1);
		}

		SetEvent(g_WaitEventHandles[EV_CHAN_LIST]);

		if (Is_Matchmaking_Session()) {
			DebugString("Received channel list, user list is %d long\n", g_UserList.length());
		} else {
			HWND games = WS_Find_Dialog(IDD_WOL_BUDDY_LIST);
			if (games) {
				Refresh_Buddy_List(games);
			}
			if (type == CHANNELTYPE_CHAT) {
				Refresh_Lobby_List();
				HWND lobby = WS_Find_Dialog(IDD_WOL_CUSTOM_MATCH);
				if (lobby) {
					KillTimer(lobby, IDC_REFCHAN);
					EnableWindow(GetDlgItem(lobby, IDC_REFCHAN), TRUE);
				}
			} else {
				Refresh_Game_List();
			}
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AAFB0
	// CChatEventSink::OnPrivateAction
	HRESULT __stdcall OnPrivateAction(HRESULT result, User * user, LPCSTR text)
	{
		if (!g_PlayingNetGame && SUCCEEDED(result)) {
			bool allowed;
			{
				Wstring narrow(text);
				allowed = Is_User_Message_Shown(user);
			}
			if (allowed && Is_User_Shown(user)) {
				WideWstring wide = Widen(text);
				if (stricmp(Session.Handle, (char *)user->name) != 0) {
					PMessagePrintf(ColorPrivAction, L"%hs %s", user->name, wide.get());
				}
			}
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AB0A0
	// CChatEventSink::OnPrivateUnicodeAction
	HRESULT __stdcall OnPrivateUnicodeAction(HRESULT result, User * user, const unsigned short * text)
	{
		if (!g_PlayingNetGame && SUCCEEDED(result)) {
			bool allowed;
			{
				WideWstring wide(text);
				allowed = Is_Text_Shown(user, &wide);
			}
			if (allowed && Is_User_Shown(user)) {
				if (stricmp(Session.Handle, (char *)user->name) != 0) {
					PMessagePrintf(ColorPrivAction, L"%hs %s", user->name, text);
				}
			}
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AB170
	// CChatEventSink::OnPublicAction
	HRESULT __stdcall OnPublicAction(HRESULT result, Channel * channel, User * user, LPCSTR text)
	{
		if (!g_PlayingNetGame && SUCCEEDED(result)) {
			bool allowed;
			{
				Wstring narrow(text);
				allowed = Is_User_Message_Shown(user);
			}
			if (allowed && Is_User_Shown(user)) {
				WideWstring wide = Widen(text);
				if (stricmp(Session.Handle, (char *)user->name) != 0) {
					PMessagePrintf(ColorAction, L"%hs %s", user->name, wide.get());
				}
			}
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AB260
	// CChatEventSink::OnPublicUnicodeAction
	HRESULT __stdcall OnPublicUnicodeAction(HRESULT result, Channel * channel, User * user, const unsigned short * text)
	{
		if (!g_PlayingNetGame && SUCCEEDED(result)) {
			bool allowed;
			{
				WideWstring wide(text);
				allowed = Is_Text_Shown(user, &wide);
			}
			if (allowed && Is_User_Shown(user)) {
				if (stricmp(Session.Handle, (char *)user->name) != 0) {
					PMessagePrintf(ColorAction, L"%hs %s", user->name, text);
				}
			}
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AB330
	// CChatEventSink::OnChannelTopic
	HRESULT __stdcall OnChannelTopic(HRESULT result, Channel * channel, LPCSTR topic)
	{
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AB340
	// CChatEventSink::OnUserIP
	HRESULT __stdcall OnUserIP(HRESULT result, User * user)
	{
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AB350
	// CChatEventSink::OnServerBannedYou
	HRESULT __stdcall OnServerBannedYou(HRESULT result, time_t bannedTill)
	{
		if (!g_PlayingNetGame && result == S_OK) {
			wchar_t text[200];
			swprintf(text, StringTable::LoadString("TXT_BANNEDTILL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2269), ctime(&bannedTill));
			ODMessageBox(text, MB_OK, Wait_Callback_Thunk, false);
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AB3C0
	// CChatEventSink::OnChannelBan
	HRESULT __stdcall OnChannelBan(HRESULT result, LPCSTR name, int banned)
	{
		if (!g_PlayingNetGame) {
			if (banned) {
				PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_CHAN_BAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2276), Narrow_To_Wide(name));
			} else {
				PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_CHAN_UNBAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2279), Narrow_To_Wide(name));
			}
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AB440
	// CChatEventSink::OnUserFlags
	HRESULT __stdcall OnUserFlags(HRESULT result, LPCSTR name, unsigned int flags, unsigned int mask)
	{
		if (result == S_OK) {
			for (int i = 0; i < g_UserList.length(); i++) {
				User user;
				if (g_UserList.get(user, i) && stricmp((char *)user.name, name) == 0) {
					user.flags = (user.flags & mask) | flags;
					g_UserList.remove(i);
					User copy = user;
					copy.next = NULL;
					Insert_User(&copy);
				}
			}
			Draw_Player_List(0, false);
			return 0;
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AB670
	// CChatEventSink::OnUserKick
	HRESULT __stdcall OnUserKick(HRESULT result, Channel * channel, User * kicked, User * kicker)
	{
		if (g_PlayingNetGame) {
			return 0;
		}
		if (FAILED(result)) {
			return 0;
		}
		static char _kickmessage[64];
		memset(_kickmessage, 0, sizeof(_kickmessage));
		if (_strnicmp((char *)channel->name, g_LobbyPrefix, strlen(g_LobbyPrefix)) == 0) {
			int lobby = atol((char *)channel->name + strlen(g_LobbyPrefix));
			int copy = lobby / WOL_LOBBY_NUM;
			int slot = lobby % WOL_LOBBY_NUM;
			if (copy == 0) {
				sprintf(_kickmessage, "%s", g_Lobbies[slot]);
			} else {
				sprintf(_kickmessage, "%s %d", g_Lobbies[slot], copy + 1);
			}
		} else {
			sprintf(_kickmessage, "%s", channel->name);
		}
		if (kicked->flags & CHAT_USER_MYSELF) {
			WideWstring wide;
			if (g_CurrentChannel.type && Channel_Full()) {
				wide = StringTable::LoadString("TXT_CHANNEL_FULL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x22D0);
			} else {
				wchar_t message[1024];
				memset(message, 0, sizeof(message));
				swprintf(message, StringTable::LoadString("TXT_YOURE_KICKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x22D4), Narrow_To_Wide((char *)channel->name), Narrow_To_Wide((char *)kicker->name));
				wide = message;
			}
			if (!g_CurrentChannel.type) {
				ODMessageBox(wide.get(), MB_OK, Wait_Callback_Thunk, false);
				g_CurrentLobby++;
			} else {
				HWND dialog = WS_Find_Dialog(IDD_WOL_CUSTOM_MATCH);
				if (dialog) {
					_DrawMessage(ColorSystem, wide.get(), GetDlgItem(dialog, IDC_PMESSAGES));
				}
			}
		} else if (!Slots_Filled()) {
			PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_USER_KICKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x22EC), Narrow_To_Wide((char *)kicked->name), Narrow_To_Wide((char *)channel->name), Narrow_To_Wide((char *)kicker->name));
		}
		Handle_User_Leave(kicked);
		Draw_Player_List(0, false);
		Refresh_Game_List();
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AB8E0
	// CChatEventSink::OnUserLocale
	HRESULT __stdcall OnUserLocale(HRESULT result, User * users)
	{
		bool found = false;
		if (FAILED(result)) {
			DebugString("OnUserLocale callback failed!\n");
			return 0;
		}
		User * user = users;
		while (user != NULL) {
			Wstring name;
			name.set((char *)user->name);
			name.toLower();
			g_UserLocales.remove(name);
			int locale = user->locale;
			g_UserLocales.add(name, locale);
			if (stricmp((char *)users->name, g_NickName.get()) == 0) {
				WOLOptionsClass options;
				rc_ptr<PlayerProfile> profile;
				if (options.IsStoreLoginAllowed()) {
					profile = Load_Profile(g_NickName);
				} else {
					profile = g_PlayerProfile;
				}
				profile->SetLocale(users->locale, LOCALE_FROM_SERVER);
				if (options.IsStoreLoginAllowed()) {
					profile->Save(&g_NickName);
				}
				DebugString("OnUserLocale callback - Locale is %d\n", users->locale);
				found = true;
			}
			user = user->next;
		}
		if (found) {
			SetEvent(g_WaitEventHandles[EV_LOCALE]);
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007ABAF0
	// CChatEventSink::OnSetLocale
	HRESULT __stdcall OnSetLocale(HRESULT result, Locale newlocale)
	{
		Wstring name;
		char handle[64];
		strcpy(handle, Session.Handle);
		name.set(handle);
		name.toLower();
		if (g_UserLocales.contains(name)) {
			g_UserLocales.remove(name);
		}
		int locale = newlocale;
		g_UserLocales.add(name, locale);
		return 0;
	}

	// FUNCTION: GAMEMD 0x007ABD40
	// CChatEventSink::OnUserTeam
	HRESULT __stdcall OnUserTeam(HRESULT result, User * users)
	{
		if (SUCCEEDED(result)) {
			User * user = users;
			Wstring name;
			while (user != NULL) {
				name.set((char *)user->name);
				if (g_WDTTeams.contains(name)) {
					g_WDTTeams.remove(name);
				}
				int team = user->team;
				g_WDTTeams.add(name, team);
				user = user->next;
			}
			Draw_Player_List(0, false);
			return 0;
		}
		DebugString("OnUserTeam FAILED!\n");
		return 0;
	}

	// FUNCTION: GAMEMD 0x007ABFA0
	// CChatEventSink::OnSetTeam
	HRESULT __stdcall OnSetTeam(HRESULT result, int newteam)
	{
		if (result == S_OK) {
			Session.House = newteam;
			Wstring name;
			char handle[64];
			strcpy(handle, Session.Handle);
			name.set(handle);
			name.toLower();
			if (g_WDTTeams.contains(name)) {
				g_WDTTeams.remove(name);
			}
			g_WDTTeams.add(name, newteam);
			return 0;
		}
		DebugString("OnSetTeam FAILED: %d\n", newteam);
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AC220
	// CChatEventSink::OnBuddyList
	HRESULT __stdcall OnBuddyList(HRESULT result, User * users)
	{
		if (SUCCEEDED(result)) {
			for (User * user = users; user != NULL; user = user->next) {
				Wstring name((char *)user->name);
				Add_Buddy_Name(&name);
			}
			Request_Buddy_Ladders();
			Close_Wonline_Wait(WOL_WAIT_BUDDY_LIST);
			HWND list = WS_Find_Dialog(IDD_WOL_BUDDY_LIST);
			if (list) {
				Refresh_Buddy_List(list);
				KillTimer(list, IDC_BUDDY_REFRESH);
				EnableWindow(GetDlgItem(list, IDC_BUDDY_REFRESH), TRUE);
			}
		}
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AC4A0
	// CChatEventSink::OnBuddyAdd
	HRESULT __stdcall OnBuddyAdd(HRESULT result, User * buddy_added)
	{
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AC4B0
	// CChatEventSink::OnBuddyDelete
	HRESULT __stdcall OnBuddyDelete(HRESULT result, User * buddy_deleted)
	{
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AC4C0
	// CChatEventSink::OnServerTime
	HRESULT __stdcall OnServerTime(HRESULT result, time_t stime)
	{
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AC4D0
	// CChatEventSink::OnInsiderStatus
	HRESULT __stdcall OnInsiderStatus(HRESULT result, User * users)
	{
		return 0;
	}

	// FUNCTION: GAMEMD 0x007AC4E0
	// CChatEventSink::OnSetLocalIP
	HRESULT __stdcall OnSetLocalIP(HRESULT result, LPCSTR message)
	{
		return 0;
	}
};

// SYNTHETIC: GAMEMD 0x007AC4F0 SYMBOL
// ?timer@?1??OnPublicGameOptions@CChatEventSink@@UAGJJPAUChannel@@PAUUser@@PBD@Z@$AV?$BasicTimerClass@VSystemTimerClass@@@@A

// SYNTHETIC: GAMEMD 0x007AC5D0
// ??_GWonlineStringDialogControl@@UAEPAXI@Z

#include "pagecmd.hh"
#include "wonlres.hh"

// The Westwood Online API the game is built for.
#define WOLAPI_VERSION	0x10010

// FUNCTION: GAMEMD 0x00785370
int __fastcall Startup_Chat(HINSTANCE instance)
{
	HRESULT result = S_OK;
	_Module.Init(NULL, instance);
	g_pChat = NULL;
	g_pNetUtil = NULL;
	g_pDownload = NULL;
	g_dwChatAdvise = 0;
	g_dwNetUtilAdvise = 0;
	g_dwDownloadAdvise = 0;
	CoCreateInstance(CLSID_Chat, NULL, CLSCTX_INPROC_SERVER, IID_IChat, (void **)&g_pChat);
	if (g_pChat != NULL) {
		ATL::CComObject<CChatEventSink>::CreateInstance(&g_pChatSink);
		result = AtlAdvise(g_pChat, g_pChatSink->GetUnknown(), IID_IChatEvent, &g_dwChatAdvise);
	}
	if (g_pChat == NULL || result != S_OK) {
		ODMessageBox(StringTable::LoadString("TXT_APIMISSING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x23DC), MB_OK, (bool (*)(void))NULL, false);
		return WONLINE_UNAVAILABLE;
	}
	CoCreateInstance(CLSID_NetUtil, NULL, CLSCTX_INPROC_SERVER, IID_INetUtil, (void **)&g_pNetUtil);
	if (g_pNetUtil != NULL) {
		ATL::CComObject<CNetUtilEventSink>::CreateInstance(&g_pNetUtilSink);
		result = AtlAdvise(g_pNetUtil, g_pNetUtilSink->GetUnknown(), IID_INetUtilEvent, &g_dwNetUtilAdvise);
	}
	if (g_pNetUtil == NULL || result != S_OK) {
		ODMessageBox(StringTable::LoadString("TXT_APIMISSING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x23EC), MB_OK, (bool (*)(void))NULL, false);
		return WONLINE_UNAVAILABLE;
	}
	CoCreateInstance(CLSID_Download, NULL, CLSCTX_INPROC_SERVER, IID_IDownload, (void **)&g_pDownload);
	if (g_pDownload != NULL) {
		ATL::CComObject<CDownloadEventSink>::CreateInstance(&g_pDownloadSink);
		result = AtlAdvise(g_pDownload, g_pDownloadSink->GetUnknown(), IID_IDownloadEvent, &g_dwDownloadAdvise);
	}
	if (g_pDownload == NULL || result != S_OK) {
		ODMessageBox(StringTable::LoadString("TXT_APIMISSING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x23FC), MB_OK, (bool (*)(void))NULL, false);
		return WONLINE_UNAVAILABLE;
	}
	unsigned long version;
	g_pChat->GetVersion(&version);
	if (version < WOLAPI_VERSION) {
		ODMessageBox(StringTable::LoadString("TXT_APIWRONGVERSION", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2408), MB_OK, (bool (*)(void))NULL, false);
		return WONLINE_UNAVAILABLE;
	}
	g_pChat->SetAttributeValue("RegPath", APP_REG_KEY);
	HKEY key;
	char path[256];
	if (APP_REG_KEY != NULL && strlen(APP_REG_KEY) != 0) {
		strcpy(path, APP_REG_KEY);
		if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, path, 0, KEY_READ, &key) == ERROR_SUCCESS) {
			DWORD type;
			DWORD value;
			DWORD size = sizeof(value);
			if (RegQueryValueEx(key, "SKU", NULL, &type, (LPBYTE)&value, &size) == ERROR_SUCCESS) {
				g_pChat->SetProductSKU(value);
			}
			RegCloseKey(key);
		}
	}
	return WONLINE_OK;
}

static int Compare_Users(User *u1, User *u2)
{
	User *users[2];
	int value[2];
	users[0] = u1;
	users[1] = u2;
	value[0] = 0;
	value[1] = 0;
	for (int i = 0; i < ARRAY_SIZE(users); i++) {
		if (users[i]->flags & CHAT_USER_CHANNELOWNER)
			value[i] += 4;
		if (users[i]->flags & CHAT_USER_VOICE)
			value[i] += 2;
	}
	if (value[0] < value[1]) {
		return 1;
	} else if (value[0] > value[1]) {
		return -1;
	}
	return stricmp((char *)u1->name, (char *)u2->name);
}

// FUNCTION: GAMEMD 0x00785740
void __fastcall Handle_User_Leave(User *user)
{
	stricmp(g_NickName.get(), (char *)user->name);
	if (g_CurrentChannel.type != CHANNELTYPE_CHAT) {
		VocClass::PlayGlobal(Rule->PlayerLeft, 1.0f, AUDIO_PAN_CENTER, NULL);
	}
	if (user->flags & CHAT_USER_MYSELF) {
		DebugString("Local user leaving channel\n");
		if (g_GameStarted != GAME_START_NONE) {
			DebugString("Local user leaving channel after game start\n");
		}
		wchar_t name[64];
		Char_To_Wide(name, (char *)g_CurrentChannel.name, -1);
		if (strncmp((char *)g_CurrentChannel.name, g_LobbyPrefix, sizeof(LOB_PREFIX) - 1) == 0) {
			int number = atol((char *)g_CurrentChannel.name + strlen(g_LobbyPrefix));
			int page = number / WOL_LOBBY_NUM;
			int lobby = number % WOL_LOBBY_NUM;
			if (page == 0) {
				swprintf(name, L"%s", g_Lobbies[lobby]);
			} else {
				swprintf(name, L"%s %d", g_Lobbies[lobby], page + 1);
			}
		}
		if (!Is_Matchmaking_Session()) {
			PMessagePrintf(ColorSystem,
						 StringTable::LoadString("TXT_YOULEFT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x244c),
						 name);
		}
		g_ChannelCount = 0;
		DebugString("Channel Leave \n");
		memset(&g_CurrentChannel, 0, sizeof(g_CurrentChannel));
		memset(g_UserInfo, 0, sizeof(g_UserInfo));
		g_UserList.clear();
		g_IsChannelCreator = 0;
		Close_Wonline_Wait(WOL_WAIT_CHANNEL_LEAVE);
		Session.Options.ScenarioDescription[0] = 0;
		++Session.Suspended;
		Session.ScenarioFileLength = 0;
		Session.ScenarioDigest[0] = 0;
		HWND main = WS_Find_Dialog(IDD_WOL_CUSTOM_MATCH);
		if (main && g_PlayingNetGame) {
			ShowWindow(main, SW_HIDE);
			OwnerDraw::SetUserData2(main, TRUE);
		}
		HWND guest = WS_Find_Dialog(IDD_WOL_GUEST);
		if (guest) {
			WS_Destroy_Dialog(guest, IDCANCEL);
			Free_Coop_Game_Setup_Art();
			ShowWindow(guest, SW_HIDE);
			OwnerDraw::SetUserData2(guest, TRUE);
			if (Session.WOLWelcomeChoice == WOL_CHOICE_CUSTOM_MATCH) {
				if (g_PlayingNetGame) {
					if (main) {
						ShowWindow(main, SW_HIDE);
						OwnerDraw::SetUserData2(main, TRUE);
					}
				} else {
					Join_Lobby(false);
					if (main) {
						PostMessageA(main, WOL_REFRESH_LISTS, 0, 0);
					}
				}
			} else if (Session.WOLWelcomeChoice == WOL_CHOICE_PLAY_BUDDY) {
				DebugString("Setting g_JoinLobbyNow, Guest\n");
				g_JoinLobbyNow = 1;
			}
		}
		HWND game = WS_Find_Dialog(IDD_WOL_GAMEOPT);
		if (game) {
			WS_Destroy_Dialog(game, IDCANCEL);
			Free_Coop_Game_Setup_Art();
			ShowWindow(game, SW_HIDE);
			OwnerDraw::SetUserData2(game, TRUE);
			if (Session.WOLWelcomeChoice == WOL_CHOICE_CUSTOM_MATCH) {
				if (g_PlayingNetGame) {
					if (main) {
						ShowWindow(main, SW_HIDE);
						OwnerDraw::SetUserData2(main, TRUE);
					}
				} else {
					Join_Lobby(false);
					if (main) {
						PostMessageA(main, WOL_REFRESH_LISTS, 0, 0);
					}
				}
			} else if (Session.WOLWelcomeChoice == WOL_CHOICE_PLAY_BUDDY) {
				DebugString("Setting g_JoinLobbyNow, Host\n");
			}
		}
		if (main) {
			if (!g_PlayingNetGame) {
				ShowWindow(main, SW_SHOW);
				OwnerDraw::SetUserData2(main, FALSE);
			}
			Refresh_Game_List();
		}
		--Session.Suspended;
		return;
	}
	if (g_GameStarted == GAME_START_DONE) {
		DebugString("other player leaving channel after Game Started\n");
		return;
	}
	if (user) {
		for (int slot = 0; slot < ARRAY_SIZE(Session.Slots); ++slot) {
			if (Session.Slots[slot] && !strcmp(Wide_To_Narrow(Session.Slots[slot]->Name), (char *)user->name)) {
				HWND lobby = GameoptWindow();
				if (lobby) {
					Set_Player_Ping(lobby, slot, -1);
				}
				break;
			}
		}
	}
	User other;
	for (int index = 0; index < g_UserList.length(); ++index) {
		g_UserList.get(other, index);
		if (!stricmp((char *)other.name, (char *)user->name)) {
			g_UserList.remove(index);
			if (g_CurrentChannel.type != CHANNELTYPE_CHAT) {
				memmove(&g_UserInfo[index],
						&g_UserInfo[index + 1],
						sizeof(ChannelUserInfo) * (MAX_USER_COUNT - 1 - index));
				if (g_GameStarted != GAME_START_DONE) {
					for (unsigned j = 1; j < ARRAY_SIZE(g_UserInfo); ++j) {
						g_UserInfo[j].Accepted = 0;
						EnableWindow(GetDlgItem(GameoptWindow(), IDC_ACCEPT), TRUE);
					}
					if (!g_IsChannelCreator) {
						HWND dialog = WS_Find_Dialog(IDD_WOL_GUEST);
						Enable_Player_Combos(dialog, true);
					}
					Clear_Accept_States();
				}
			}
			if (index == 0 && g_CurrentChannel.type != CHANNELTYPE_CHAT && !g_IsChannelCreator) {
				g_pChat->RequestChannelLeave();
			}
			break;
		}
	}
	if (g_CurrentChannel.type != CHANNELTYPE_CHAT) {
		Release_Slot_By_Name((char *)user->name);
		for (int player = 0; player < Session.Players.Count(); ++player) {
			if (!stricmp(Wide_To_Narrow(Session.Players[player]->Name), (char *)user->name)) {
				NodeNameType *entry = Session.Players[player];
				Session.Players.Delete_Index(player);
				Session.Remove_Player_Port(player);
				delete entry;
				break;
			}
		}
		for (int slot = 0; slot < ARRAY_SIZE(Session.Slots); ++slot) {
			if (!Session.Slots[slot] || !Is_Real_Player(Session.Slots[slot])) {
				g_PlayerPings[slot] = -1;
			}
			char *name = Wide_To_Narrow(Session.Slots[slot]->Name);
			Store_User_Ping(name, g_PlayerPings[slot]);
		}
		if (g_IsChannelCreator) {
			Clear_Accept_States();
			Send_Player_List();
			PumpGameopts(true, true);
			if (WS_Top_Window_ID() == IDD_MAPGEN_FS) {
				HWND window = WS_Top_Window();
				int index = SendDlgItemMessageA(window, IDC_MAPGEN_GAMETYPE, LB_GETCURSEL, 0, 0);
				if (index != LB_ERR) {
					MultiplayerGameMode *mode =
						(MultiplayerGameMode *)SendDlgItemMessageA(window, IDC_MAPGEN_GAMETYPE, LB_GETITEMDATA, index, 0);
					if (mode) {
						mode->OnPlayerLeft();
						Draw_Player_List(0, false);
						return;
					}
				}
			} else if (Session.MPGameMode) {
				Session.MPGameMode->OnPlayerLeft();
			}
		}
	}
	Draw_Player_List(0, false);
}

static inline void Reset_Wait_Event_At(int index)
{
	ResetEvent(g_WaitEventHandles[index]);
}

// FUNCTION: GAMEMD 0x00785EA0
void Logout_WOnline(void)
{
	g_IgnoreNetStatus = TRUE;
	if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
		g_WDTTeams.clear();
	}
	if (g_pChat) {
		for (int i = 0; i < EV_COUNT; i++) {
			Reset_Wait_Event_At(i);
		}
		WOL_Wait_Callback();
		if (g_pChat->RequestLogout() == S_OK) {
			Show_Wait_Window(WOL_WAIT_LOGOUT_DONE, StringTable::LoadString("TXT_WOL_LOGGING_OUT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2537), false);
			for (int tries = 0; tries < 5; tries++) {
				DWORD index;
				while ((index = WaitForMultipleObjects(EV_COUNT, g_WaitEventHandles, FALSE, 100)) == WAIT_TIMEOUT) {
					WOL_Wait_Callback();
				}
				Reset_Wait_Event_At(index);
				if (index == EV_ABORT || index == EV_NETIGNORE) {
					break;
				}
			}
		}
		HWND window = WS_Find_Dialog(IDD_WOL_PAGE_REPLY);
		if (window) {
			WS_Destroy_Dialog(window, 0);
		}
		Close_Wonline_Wait(WOL_WAIT_LOGOUT_DONE);
	}
}

extern char g_WOnlineInitialized;
void Free_Slot_Nodes(void);

// FUNCTION: GAMEMD 0x00786080
void Shutdown_Chat(void)
{
	if (MultiplayerMapPreview) {
		delete MultiplayerMapPreview;
		MultiplayerMapPreview = NULL;
	}
	HWND window = WS_Find_Dialog(IDD_WOL_PAGE_REPLY);
	if (window) {
		WS_Destroy_Dialog(window, 0);
	}
	if (g_WOnlineInitialized) {
		Free_Slot_Nodes();
		if (g_pChat) {
			AtlUnadvise(g_pChat, IID_IChatEvent, g_dwChatAdvise);
			g_pChat->Release();
		}
		if (g_pNetUtil) {
			AtlUnadvise(g_pNetUtil, IID_INetUtilEvent, g_dwNetUtilAdvise);
			g_pNetUtil->Release();
		}
		if (g_pDownload) {
			AtlUnadvise(g_pDownload, IID_IDownloadEvent, g_dwDownloadAdvise);
			g_pDownload->Release();
		}
		g_pChat = NULL;
		g_pNetUtil = NULL;
		g_pDownload = NULL;
		for (int i = 0; i < ARRAY_SIZE(g_WaitEventHandles); i++) {
			CloseHandle(g_WaitEventHandles[i]);
		}
		_Module.Term();
		g_WOnlineInitialized = false;
	}
}

char g_WDTHost[128];
int g_WDTPort;
extern int g_LanguageCode;

#define WDT_REQ_STATE_EVERYTHING 3
#define WDT_REQ_STATE_LAST_CYCLE 5

// FUNCTION: GAMEMD 0x00786270
bool Get_WDT_State_Silent(void)
{
	DWORD value = 0;
	HKEY key;
	char path[256];
	if (APP_REG_KEY != NULL && strlen(APP_REG_KEY)) {
		strcpy(path, APP_REG_KEY);
		if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, path, 0, KEY_READ, &key) == ERROR_SUCCESS) {
			DWORD type;
			DWORD size = sizeof(value);
			RegQueryValueEx(key, "SKU", NULL, &type, (LPBYTE)&value, &size);
			RegCloseKey(key);
		}
	}
	g_LanguageCode = value & 0xFF;
	if (g_pChat != NULL) {
		g_pChat->SetProductSKU(value);
	}
	if (g_pNetUtil != NULL) {
		DebugString("Get_WDT_State_Silent: WDTHost is %s, port is %d\n", g_WDTHost, g_WDTPort);
		g_pNetUtil->RequestWDTState(g_WDTHost, g_WDTPort, WDT_REQ_STATE_EVERYTHING);
		return true;
	}
	return false;
}

int __fastcall Startup_Chat(HINSTANCE instance);

// FUNCTION: GAMEMD 0x00786390
int Initialize_Wonline(void)
{
	if (g_WOnlineInitialized) {
		return WONLINE_OK;
	}
	g_WOnlineInitialized = 1;
	Init_Lobby_Entries();
	Clear_Slot_Lists();
	Reset_Slots();
	DWORD value = 0;
	HKEY key;
	char path[256];
	if (APP_REG_KEY != NULL && strlen(APP_REG_KEY)) {
		strcpy(path, APP_REG_KEY);
		if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, path, 0, KEY_READ, &key) == ERROR_SUCCESS) {
			DWORD type;
			DWORD size = sizeof(value);
			RegQueryValueEx(key, "SKU", NULL, &type, (LPBYTE)&value, &size);
			RegCloseKey(key);
		}
	}
	value &= 0xFF;
	g_LanguageCode = value;
	g_GameSKU = value + YURIS_REVENGE_SKU;
	Reset_WOL_Globals();
	g_IgnoreNetStatus = true;
	for (int i = 0; i < ARRAY_SIZE(g_WaitEventHandles); i++) {
		g_WaitEventHandles[i] = CreateEvent(NULL, FALSE, FALSE, NULL);
	}
	return Startup_Chat(ProgramInstance);
}

int __fastcall Run_Dialog_Control(int id, DLGPROC proc, OwnerDraw::DialogControl * control);
BOOL CALLBACK Select_WDT_Location_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
int Select_WDT_Location(void);
int g_LadderServerPort;
char g_LadderServerHost[128];
void __fastcall WOL_Set_Last_Valid_Persona(Wstring const & value);

static inline Wstring Strip_Server_Prefix(Server * server)
{
	Wstring text((char *)server->name);
	Wstring prefix;
	int pos = text.getToken(0, ":", prefix);
	if (pos >= 0) {
		text.remove(0, pos + 1);
	}
	return text;
}

static inline void Check_Locale(Wstring & key, int & locale, rc_ptr<PlayerProfile> & profile, User & user)
{
	if (profile.Get() != NULL && profile.Get()->Locale != locale) {
		if (profile.Get()->Locale == LOC_UNKNOWN) {
			profile.Get()->SetLocale(locale, LOCALE_FROM_SERVER);
			profile.Get()->Save(&g_NickName);
		}
		int value = profile.Get()->Locale;
		g_pChat->RequestSetLocale((Locale)value);
		g_pChat->RequestUserLocale(&user);
		locale = value;
		g_UserLocales.updateValue(key, locale);
	}
}

bool __fastcall Connect_To_Server(Server * server);

int __fastcall Wait_For_Wait_Event(int seconds, int count);

// FUNCTION: GAMEMD 0x007864C0
bool __fastcall Connect_To_Server(Server * server)
{
	strcpy((char *)server->login, g_NickName.get());
	strcpy((char *)server->password, g_LoginPassword.get());
	for (int i = 0; i < ARRAY_SIZE(g_WaitEventHandles); i++) {
		ResetEvent(g_WaitEventHandles[i]);
	}
	{
		WideWstring text(StringTable::LoadString("TXT_CONNECTING_SERVER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x25E6));
		Show_Wait_Window(WOL_WAIT_LOGIN_DONE, text, false);
	}
	g_pChat->RequestConnection(server, 0x14, g_PlaintextPassword);
	int tries = 0x14;
	for (;;) {
		int wait = Wait_For_Wait_Event(30, EV_COUNT);
		if (wait == EV_ABORT) {
			Close_Wonline_Wait(WOL_WAIT_ALL);
			return false;
		}
		if (wait == EV_ERROR) {
			ODMessageBox(StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x25F3), MB_OK, Wait_Callback_Thunk, false);
			Close_Wonline_Wait(WOL_WAIT_ALL);
			return false;
		}
		if (wait == EV_COUNT) {
			Close_Wonline_Wait(WOL_WAIT_ALL);
			return false;
		}
		if (tries-- < 0) {
			ODMessageBox(StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x25FA), MB_OK, Wait_Callback_Thunk, false);
			Close_Wonline_Wait(WOL_WAIT_ALL);
			return false;
		}
		if (wait == EV_CONNECTED) {
			break;
		}
	}
	Close_Wonline_Wait(WOL_WAIT_ALL);
	g_pChat->SetClientVersion(WOLAPI_VERSION);
	g_IgnoreNetStatus = false;
	Session.Read_MultiPlayer_Settings();
	WOLOptionsClass options;
	rc_ptr<PlayerProfile> profile;
	if (options.IsStoreLoginAllowed()) {
		profile = Load_Profile(g_NickName);
	} else {
		profile = g_PlayerProfile;
	}
	if (Session.WOLWelcomeChoice == WOL_CHOICE_CUSTOM_MATCH || Session.WOLWelcomeChoice == WOL_CHOICE_PLAY_BUDDY) {
		{
			Wstring name = Strip_Server_Prefix(server);
			profile.Get()->SetName(&name);
		}
		if (options.IsStoreLoginAllowed()) {
			profile.Get()->Save(&g_NickName);
		}
	}
	strcpy(Session.Handle, g_NickName.get());
	Session.Set_Side(profile.Get()->Country, false);
	Session.Set_Color(profile.Get()->Color, false);
	Session.Write_MultiPlayer_Settings();
	WOL_Set_Last_Valid_Persona(g_NickName);
	if (g_pNetUtil != NULL && strlen(g_LadderServerHost) != 0) {
		g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, g_NickName.get(), LADDER_CODE(g_GameSKU), -1, 0, 0);
		g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, g_NickName.get(), LADDER_CODE(g_GameSKU));
	}
	for (int j = 0; j < ARRAY_SIZE(g_WaitEventHandles); j++) {
		ResetEvent(g_WaitEventHandles[j]);
	}
	User user;
	memset(&user, 0, sizeof(user));
	strcpy((char *)user.name, g_NickName.get());
	g_pChat->RequestUserLocale(&user);
	for (;;) {
		int wait = Wait_For_Wait_Event(30, EV_COUNT);
		if (wait == EV_ABORT) {
			Close_Wonline_Wait(WOL_WAIT_ALL);
			break;
		}
		if (wait == EV_ERROR) {
			ODMessageBox(StringTable::LoadString("TXT_WDT_NET_ERR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x264F), MB_OK, Wait_Callback_Thunk, false);
			Close_Wonline_Wait(WOL_WAIT_ALL);
			break;
		}
		if (wait == EV_COUNT) {
			Close_Wonline_Wait(WOL_WAIT_ALL);
			break;
		}
		if (wait == EV_LOCALE) {
			break;
		}
	}
	Wstring key = ((Wstring const &)g_NickName).toLower();
	if (g_UserLocales.contains(key)) {
		int locale = LOC_UNKNOWN;
		g_UserLocales.getValue(key, locale);
		if (locale != LOC_UNKNOWN) {
			Check_Locale(key, locale, profile, user);
			return true;
		}
	}
	int pick = LOC_UNKNOWN;
	if (profile.Get() != NULL) {
		pick = profile->Locale;
	}
	if (pick == LOC_UNKNOWN) {
		pick = Select_WDT_Location();
		if (profile.Get() != NULL) {
			profile->SetLocale(pick, LOCALE_FROM_PLAYER);
			profile->Save(&g_NickName);
		}
	}
	if (pick != LOC_UNKNOWN) {
		g_pChat->RequestSetLocale((Locale)pick);
		g_pChat->RequestUserLocale(&user);
		int locale = pick;
		g_UserLocales.updateValue(key, locale);
	}
	return true;
}

// FUNCTION: GAMEMD 0x00786D90
bool Connect_To_Selected_Server(void)
{
	if (g_CurrentServerIndex >= 1 && g_CurrentServerIndex < g_Servers.length()) {
		Server * server = NULL;
		g_Servers.getPointer(&server, g_CurrentServerIndex);
		return Connect_To_Server(server);
	}
	return false;
}

// FUNCTION: GAMEMD 0x00786DC0
bool __fastcall Recall_Stored_Login(Wstring & name)
{
	g_LoginPassword.clear();
	for (int i = 1; i <= 32; i++) {
		char const * nick;
		char const * pass;
		if (g_pChat->GetNick(i, &nick, &pass) == 0 && nick != NULL && strlen(nick) != 0 && strcmpi(name.text(), nick) == 0) {
			g_NickName = nick;
			g_LoginPassword = pass;
			g_PlaintextPassword = false;
			return true;
		}
	}
	g_NickName.clear();
	return false;
}

// FUNCTION: GAMEMD 0x00786E70
int __fastcall Find_Server_Suffix(Wstring & name)
{
	if (name.length()) {
		for (int i = 1; i < g_Servers.length(); i++) {
			Server * server = NULL;
			g_Servers.getPointer(&server, i);
			char * colon = strchr((char *)server->name, ':');
			if (colon != NULL && *colon != 0 && name == colon + 1) {
				return i;
			}
		}
	}
	return -1;
}

int __cdecl sprintf(char * buffer, const char * format, ...);

// FUNCTION: GAMEMD 0x00786EF0
bool Handle_Connection_Error(void)
{
	bool result = false;
	long error = g_OnConnectionResult;
	if (error == CHAT_E_SERIALUNKNOWN || error == CHAT_E_SKUSERIALMISMATCH || error == CHAT_E_BANNED || error == CHAT_E_DISABLED || error == CHAT_E_SERIALBANNED || error == CHAT_E_SERIALDUP) {
		result = true;
		if (ODMessageBox(g_LastErrorMessage, MB_YESNO, Wait_Callback_Thunk, false) == IDYES) {
			char url[260];
			int sku = g_LanguageCode;
			switch (g_OnConnectionResult) {
				case CHAT_E_SERIALUNKNOWN:
					sprintf(url, "http://apiregister.westwood.com/support/serialunknown_%d.html", sku);
					break;
				case CHAT_E_SKUSERIALMISMATCH:
					sprintf(url, "http://apiregister.westwood.com/support/skuserialmismatch_%d.html", sku);
					break;
				case CHAT_E_BANNED:
					sprintf(url, "http://apiregister.westwood.com/support/banned_%d.html", sku);
					break;
				case CHAT_E_DISABLED:
					sprintf(url, "http://apiregister.westwood.com/support/disabled_%d.html", sku);
					break;
				case CHAT_E_SERIALBANNED:
					sprintf(url, "http://apiregister.westwood.com/support/serialbanned_%d.html", sku);
					break;
				case CHAT_E_SERIALDUP:
					sprintf(url, "http://apiregister.westwood.com/support/serialdup_%d.html", sku);
					break;
			}
			ViewHTML(url, 1);
		}
	} else {
		ODMessageBox(g_LastErrorMessage, MB_OK, Wait_Callback_Thunk, false);
	}
	return result;
}

Wstring __fastcall WOL_Auto_Login_Persona(void);
Wstring __fastcall WOL_Last_Valid_Persona(void);
void __fastcall WOL_Set_Auto_Login_Persona(Wstring const & value);
bool WOL_Get_Auto_Login(void);
int __fastcall Request_And_Wait_Server_List(int sku);
void Title_Screen_Restore(bool force);
void Load_Login_Screen_Art(void);
void Free_Login_Screen_Art(void);
void Load_Auto_Login_Query_Art(void);
void Free_Auto_Login_Query_Art(void);
BOOL CALLBACK Wonline_Account_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
BOOL CALLBACK Wonline_Autologin_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
extern bool g_RememberAccount;
namespace OwnerDraw { void __fastcall End_Dialog(HWND window); }

static inline bool Is_Internal_Session(void)
{
	return Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION || Session.WOLWelcomeChoice == WOL_CHOICE_QUICK_MATCH || Session.WOLWelcomeChoice == WOL_CHOICE_QUICK_COOP;
}

static void Focus_Dialog_Item(HWND window, int id)
{
	SetFocus(GetDlgItem(window, id));
}

int Request_Server_List_With_Wait(void);

#define SERVER_LIST_OK 0
#define SERVER_LIST_FAILED 1
#define SERVER_LIST_QUIT 2

// FUNCTION: GAMEMD 0x00787010
int Login_WOL(void)
{
	bool failed = false;
	g_OnConnectionResult = 0;
	int result = Initialize_Wonline();
	if (result != WONLINE_OK) {
		return result;
	}
	memset(&g_CurrentChannel, 0, sizeof(g_CurrentChannel));
	memset(&s_TempChannel, 0, sizeof(s_TempChannel));
	g_UserChannels.clear();
	g_GameChannelList.clear();
	g_UserList.clear();
	g_ChannelCount = 0;
	result = WONLINE_BACK;
	int error = Request_Server_List_With_Wait();
	switch (error) {
		case SERVER_LIST_OK:
			break;
		case SERVER_LIST_QUIT:
			failed = true;
			result = WONLINE_DOWNLOAD_PATCH;
			break;
		default:
			failed = true;
			result = WONLINE_UNAVAILABLE;
			break;
	}
	WOLOptionsClass options;
	if (!failed) {
		if (options.IsAutoLoginAllowed()) {
			Wstring persona = WOL_Auto_Login_Persona();
			if (persona.length() > 0 && Recall_Stored_Login(persona)) {
				int index = -1;
				if (Is_Internal_Session()) {
					rc_ptr<PlayerProfile> profile = Load_Profile(persona);
					if (profile.Get()) {
						index = Find_Server_Suffix(profile->Name);
					}
					if (index == -1) {
						index = g_CurrentServerIndex;
					}
				} else {
					rc_ptr<PlayerProfile> profile = Load_Profile(persona);
					if (profile.Get()) {
						if (profile->Name.length() == 0) {
							index = g_CurrentServerIndex;
						} else {
							index = Find_Server_Suffix(profile->Name);
						}
					}
				}
				if (index != -1) {
					g_CurrentServerIndex = index;
					if (Connect_To_Selected_Server()) {
						return WONLINE_OK;
					}
					failed = Handle_Connection_Error();
				}
			}
		}
		if (g_NickName.length() == 0 && options.IsStoreLoginAllowed()) {
			g_NickName = WOL_Last_Valid_Persona();
		}
		{
			Wstring empty("");
			WOL_Set_Auto_Login_Persona(empty);
		}
		if (failed) {
			return WONLINE_BACK;
		}
		DebugString("Creating login dlg\n");
		SimpleWonlineDialogControl control;
		int dialog_id = options.IsStoreLoginAllowed() ? IDD_WOL_LOGIN_FULL : IDD_WOL_LOGIN_LIMITED;
		Load_Login_Screen_Art();
		Darken_Surface(NULL, true);
		HWND window = OwnerDraw::Begin_Dialog(dialog_id, Wonline_Account_Dialog_Proc, (int)&control);
		OwnerDraw::Display_Dialog(window);
		if (g_NickName.length() > 0 && g_LoginPassword.length() == 0) {
			Focus_Dialog_Item(window, IDC_WOL_PASSWORD);
		} else {
			Focus_Dialog_Item(window, IDC_NICKNAME);
		}
		while (!control.F2() && !WOL_Wait_Callback() && !OwnerDraw::Dialog_Message_Handler()) {
			Title_Screen_Restore(false);
		}
		OwnerDraw::End_Dialog(window);
		Free_Login_Screen_Art();
		if (control.F3() == IDCANCEL) {
			failed = true;
		} else {
			WOL_Wait_Callback();
			g_IgnoreNetStatus = false;
			WOLOptionsClass saved;
			rc_ptr<PlayerProfile> profile;
			if (saved.IsStoreLoginAllowed()) {
				profile = Load_Profile(g_NickName);
			} else {
				profile = g_PlayerProfile;
			}
			int found = Find_Server_Suffix(profile->Name);
			if (found != -1) {
				g_CurrentServerIndex = found;
			}
			if (g_CurrentServerIndex >= g_Servers.length()) {
				g_CurrentServerIndex = -1;
			}
			if (g_CurrentServerIndex == -1 && g_Servers.length() > 1) {
				g_CurrentServerIndex = 1;
			}
			if (Connect_To_Selected_Server()) {
				if (g_RememberAccount && saved.IsStoreLoginAllowed()) {
					int locale = profile->Locale;
					StoreLogin(g_NickName.get(), g_LoginPassword.get(), g_PlaintextPassword, locale);
					Session.Write_MultiPlayer_Settings();
				}
				if (!saved.IsAutoLoginAllowed() || !WOL_Get_Auto_Login()) {
					return WONLINE_OK;
				}
				Darken_Surface(NULL, true);
				SimpleWonlineDialogControl next;
				Load_Auto_Login_Query_Art();
				Run_Dialog_Control(IDD_WOL_AUTOLOGIN, Wonline_Autologin_Dialog_Proc, &next);
				Free_Auto_Login_Query_Art();
				return WONLINE_OK;
			}
		}
	}
	Close_Wonline_Wait(WOL_WAIT_ALL);
	if (!failed) {
		Handle_Connection_Error();
	}
	g_IgnoreNetStatus = true;
	return result;
}

#include "mixfile.h"

extern char g_WDTSoundsInited;

void Init_WDT_Sounds(void);
extern char g_HasJoinedLobby;
void Play_WDT_Sound(ArrayList<Wstring> list);
void Reset_Buddy_Lists(void);
bool Start_Network_Session(void);
void Load_Custom_Match_Lobby_Art(void);
void Free_Custom_Match_Lobby_Art(void);
BOOL CALLBACK WOL_Main_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

static inline bool Is_WDT_Session(void)
{
	return Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION;
}

// FUNCTION: GAMEMD 0x00787770
int __fastcall Join_WOL_Lobby(HWND win, bool first_time)
{
	int retval = 0;

	if (g_PlayingNetGame && Is_WDT_Session() && Session.Winner != -1 && Session.Winner < MAX_PLAYERS) {
		Wstring name = Narrow_Text(Session.Score[Session.Winner].Name);
		if (strnicmp(name.get(), Session.Handle, sizeof(Session.Handle)) == 0) {
			if (Session.House == HOUSE_GOOD) {
				Play_WDT_Sound(g_WDT_GDIWinEmphasisSounds);
			} else if (Session.House == HOUSE_BAD) {
				Play_WDT_Sound(g_WDT_NodWinEmphasisSounds);
			}
		} else if (Session.House == HOUSE_GOOD) {
			Play_WDT_Sound(g_WDT_GDILoseEmphasisSounds);
		}
	}

	g_PlayingNetGame = false;
	g_GameStarted = GAME_START_NONE;
	if (Is_WDT_Session()) {
		g_pChat->RequestSetTeam(Session.House);
		if (!g_WDTSoundsInited) {
			Init_WDT_Sounds();
		}
	}
	Start_Network_Session();

	if (g_ConnectionLost) {
		int result = Login_WOL();
		if (result != WONLINE_OK) {
			return result;
		}
	}

	Reset_Wait_Events();

	if (win == 0) {
		Darken_Surface(NULL, true);
		Load_Custom_Match_Lobby_Art();
		win = OwnerDraw::Begin_Dialog(IDD_WOL_CUSTOM_MATCH, WOL_Main_Dialog_Proc, 0);
		if (g_MessageOfTheDay.length() > 0) {
			char * motd = new char[g_MessageOfTheDay.length() + 1];
			if (motd) {
				strcpy(motd, g_MessageOfTheDay.get());
				char * token = strtok(motd, "\n");
				while (token) {
					WideWstring line = Wstring_To_Wide(token);
					PMessagePrintf(ColorSystem, line.get());
					token = strtok(NULL, "\n");
				}
				PMessagePrintf(ColorSystem, L"\n");
				g_MessageOfTheDay.clear();
				delete [] motd;
			}
		}
		Show_Wait_Window(WOL_WAIT_LOGIN_DONE, StringTable::LoadString("GUI:LoginComplete", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2894), false);
	}

	g_SquadInfoRequests++;
	g_RequestingOwnSquadInfo = 1;
	g_pChat->RequestSquadInfo(0);

	Reset_Buddy_Lists();

	g_ServerType = CHANNELTYPE_GAME;
	Set_Wait_Dialog_Text(StringTable::LoadString("TXT_REQ_CHANLIST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x28A8));
	if (!Request_Chat_Channel_List(true)) {
		goto cleanup;
	}
	Set_Wait_Dialog_Text(StringTable::LoadString("TXT_JOINLOB", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x28AF));
	{
		int lobby = Join_Lobby(g_HasJoinedLobby && !first_time);
		g_HasJoinedLobby = 1;
		if (lobby == -1) {
			goto cleanup;
		}
	}

	DWORD idx;
	while ((idx = WaitForMultipleObjects(EV_COUNT, g_WaitEventHandles, FALSE, 100)) == WAIT_TIMEOUT) {
		WOL_Wait_Callback();
	}
	Reset_Wait_Event_At(idx);
	if (idx == EV_ABORT || idx == EV_ERROR) {
		goto logout;
	}

	g_JoinLobbyNow = 0;
	PostMessageA(win, WOL_REFRESH_LISTS, 0, 0);
	Close_Wonline_Wait(WOL_WAIT_ALL);
	SetFocus(MainWindow);
	ShowWindow(win, SW_SHOWNORMAL);
	SetFocus(win);
	SetFocus(GetDlgItem(win, IDC_INPUT));
	g_LastGameListTime = 0;
	g_LastChatListTime = time(0);

	while (true) {
		while ((idx = WaitForMultipleObjects(EV_COUNT, g_WaitEventHandles, FALSE, 20)) == WAIT_TIMEOUT) {
			WOL_Wait_Callback();
			if (g_JoinLobbyNow) {
				EnableWindow(GetDlgItem(win, IDC_CHANNELS), FALSE);
				EnableWindow(GetDlgItem(win, IDC_GAMES), FALSE);
				EnableWindow(GetDlgItem(win, IDC_JOINLEAVE), FALSE);
				EnableWindow(GetDlgItem(win, IDC_NEWCHAN), FALSE);
				EnableWindow(GetDlgItem(win, IDC_LOBBY_PLAYBUDDY), FALSE);
				EnableWindow(GetDlgItem(win, IDC_CLAN), FALSE);
				EnableWindow(GetDlgItem(win, IDC_TOURNAMENT), FALSE);
				EnableWindow(GetDlgItem(win, IDC_NEWS), FALSE);
				EnableWindow(GetDlgItem(win, IDC_OPTIONBTN), FALSE);
				EnableWindow(GetDlgItem(win, IDC_PAGE), FALSE);
				EnableWindow(GetDlgItem(win, IDC_BACK), FALSE);
				if (Join_Lobby(false) == -1) {
					EnableWindow(GetDlgItem(win, IDC_BACK), TRUE);
					SetEvent(g_WaitEventHandles[EV_ERROR]);
				} else {
					PostMessageA(win, WOL_REFRESH_LISTS, 0, 0);
				}
				g_JoinLobbyNow = 0;
			}
		}
		Reset_Wait_Event_At(idx);
		if (idx == EV_ABORT) {
			goto cleanup;
		}
		if (idx != EV_EXIT) {
			if (idx == EV_SKIRMISH) {
				retval = WONLINE_SKIRMISH;
				break;
			}
			if (idx == EV_ERROR) {
				goto cleanup;
			}
			if (idx == EV_STARTGAME) {
				goto started;
			}
		} else {
			break;
		}
	}
	g_LastErrorMessage[0] = 0;

logout:
	WS_Destroy_Dialog(win, 0);
	WOL_Wait_Callback();
	win = NULL;
	if (g_pChat) {
		g_pChat->RequestChannelLeave();
	}

cleanup:
	Close_Wonline_Wait(WOL_WAIT_ALL);
	ODMessageBox(g_LastErrorMessage, MB_OK, Wait_Callback_Thunk, false);
	if (win) {
		WS_Destroy_Dialog(win, 0);
	}
	while (WS_Destroy_Dialog(NULL, 0)) {
	}
	Free_Custom_Match_Lobby_Art();
	if (retval == 1) {
		g_PlayingNetGame = true;
	}
	if (Is_WDT_Session()) {
		g_WDTTeams.clear();
	}
	return retval;

started:
	retval = 1;
	g_pChat->RequestChannelLeave();
	g_GameStartRequested = false;
	g_LastErrorMessage[0] = 0;
	goto cleanup;
}

#include "_pk.h"
#include "ccfile.h"

wchar_t * _tername;
rc_ptr<WDTState> * __cdecl WDT_Get_New_State(void);
void __fastcall Set_Match_State(int state, int timeout, int result);
void __fastcall PregameSetup(void);
char WestwoodOnline_Clan1_Players[132];
char WestwoodOnline_Clan2_Players[132];
extern int AlternateSendPort;
extern int AlternateListenPort;
extern int PacketRouterLocalPort;

extern long prev_stat;
void __fastcall SendPublicGameopts(char const * text);

static inline void Set_Lobby_Number(Channel & chan)
{
	g_CurrentLobby = atol((char *)chan.name + strlen(g_LobbyPrefix));
}

// FUNCTION: GAMEMD 0x00788180
int __fastcall Pick_Lobby(bool check_capacity)
{
	int count = g_UserChannels.length();
	int user_cap = 25;
	Channel chan;
	memset(&chan, 0, sizeof(chan));
	char name[32];
	char buf[32];
	wchar_t wide_name[32];
	char def[32];
	char entry[32];
	int i;

	if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
		memset(buf, 0, sizeof(buf));
		memset(wide_name, 0, sizeof(buf));
		memset(entry, 0, sizeof(entry));
		memset(def, 0, sizeof(def));

		MixFileClass * mix = new MixFileClass("WDT.MIX", &FastKey);

		INIClass ini;
		CCFileClass file("WDTMAPMD.INI");
		ini.Load(file, false);
		sprintf(entry, "Territory%02d", Session.WDTTerritory);
		strcpy(def, entry);
		if (((WDTState *)WDT_Get_New_State()->Ptr)->MapID == 0) {
			ini.Get_String("NorthAmerica", entry, def, buf, sizeof(def));
		} else {
			ini.Get_String("Europe", entry, def, buf, sizeof(def));
		}
		ini.Get_String(buf, "Name", "A territory", name, sizeof(buf));
		Char_To_Wide(wide_name, name, -1);
		_tername = wcsdup(wide_name);
		delete mix;
	}

	Wstring lobby = Wstring(g_LobbyPrefix) + Wstring_FromInt(g_CurrentLobby, 1);

	for (i = 0; i < count; i++) {
		g_UserChannels.get(chan, i);
		if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
			if (wcscmp(g_Lobbies[i], wide_name) == 0) {
				if (!check_capacity || (int)chan.currentUsers <= user_cap) {
					return i;
				}
			} else {
				continue;
			}
		}
		Wstring other((char *)chan.name);
		if (other == lobby) {
			if (!check_capacity || (int)chan.currentUsers <= user_cap) {
				return i;
			}
		}
	}

	int best = -1;
	unsigned int fewest = 10000;
	for (i = 0; i < count; i++) {
		g_UserChannels.get(chan, i);
		if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
			size_t territory_prefix_length = wcslen(wide_name);
			if (wcsncmp(g_Lobbies[i], wide_name, territory_prefix_length) == 0) {
				if (!check_capacity || (int)chan.currentUsers <= user_cap) {
					Set_Lobby_Number(chan);
					return i;
				}
				if (chan.currentUsers < fewest) {
					best = i;
					fewest = chan.currentUsers;
				}
			} else {
				continue;
			}
		}
		if (strncmp((char *)chan.name, g_LobbyPrefix, strlen(g_LobbyPrefix)) == 0) {
			if (!check_capacity || (int)chan.currentUsers <= user_cap) {
				Set_Lobby_Number(chan);
				return i;
			}
			if (chan.currentUsers < fewest) {
				best = i;
				fewest = chan.currentUsers;
			}
		}
	}

	if (best != -1) {
		g_UserChannels.get(chan, best);
		g_CurrentLobby = atol((char *)chan.name + strlen(g_LobbyPrefix));
	}
	return best;
}

BOOL CALLBACK WOL_Password_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
static inline bool Is_Multiplayer_Observer(void)
{
	return Session.MultiplayerObserver != 0;
}

int g_WOLRegistrationShareInfo;
extern int g_NewNickTabCount;

// FUNCTION: GAMEMD 0x00788710
bool __fastcall Leave_Channel(int id, int wait)
{
	if (g_ChannelCount) {
		DebugString("Leave_Channel, channel %s type %d\n", g_CurrentChannel.name, g_CurrentChannel.type);
		g_pChat->RequestChannelLeave();
		Show_Wait_Window(id, StringTable::LoadString("WOL:LeavingChannel", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x29D0), wait);
		int tries = 0;
		while (g_ChannelCount && tries < 150) {
			Sleep(100);
			WOL_Wait_Callback();
			tries++;
		}
		Close_Wonline_Wait(WOL_WAIT_CHANNEL_LEAVE);
	}
	return g_ChannelCount == 0;
}

// FUNCTION: GAMEMD 0x00788800
long __fastcall Request_Channel_Join(Channel * chan, Wstring & key, WideWstring text)
{
	if (strcmp((char *)chan->name, (char *)g_CurrentChannel.name) == 0 || strcmp((char *)chan->name, (char *)s_TempChannel.name) == 0) {
		return S_OK;
	}
	if (!Leave_Channel(WOL_WAIT_CHANNEL_LEAVE, true)) {
		return S_FALSE;
	}
	strcpy((char *)chan->key, key.text());
	s_TempChannel = *chan;
	Show_Wait_Window(WOL_WAIT_CHANNEL_JOIN, text.text(), false);
	DebugString("Requesting channel join %s\n", chan->name);
	return g_pChat->RequestChannelJoin(chan);
}

// FUNCTION: GAMEMD 0x00788A30
int __fastcall Join_Lobby(bool check_capacity)
{
	int lobby = Pick_Lobby(check_capacity);
	if (lobby != -1) {
		Channel chan;
		g_UserChannels.get(chan, lobby);
		long result;
		{
			Wstring key(WOL_LOBBY_PASSWORD);
			result = Request_Channel_Join(&chan, key, WideWstring(StringTable::LoadString("TXT_JOINLOB", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2A01)));
		}
		if (result == S_OK) {
			HWND dialog = WS_Find_Dialog(IDD_WOL_CUSTOM_MATCH);
			if (dialog) {
				SetFocus(GetDlgItem(dialog, IDC_INPUT));
			}
			Refresh_Game_List();
			return lobby;
		}
	}
	Refresh_Game_List();
	return -1;
}

HWND WS_Create_Dialog(HINSTANCE instance, int id, HWND parent, DLGPROC proc, BOOL force_show);
namespace OwnerDraw {
	void __fastcall DrawCampaignMenuTransition(HWND window, bool reverse);
}
void Load_New_Nick_Art(void);
void Free_New_Nick_Art(void);
void Load_Registration_Screen_Art(void);
void Free_Registration_Screen_Art(void);
BOOL CALLBACK WOL_Begin_Nick_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
BOOL CALLBACK WOL_New_Nick_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
int g_PlayerBirthMonthIndex;
int g_PlayerBirthDay;
int g_PlayerBirthYear;
int g_WOLNewAccountNewsletterOptIn;

static inline void Set_Item_Text(HWND dialog, int id, char const * text)
{
	HWND item = GetDlgItem(dialog, id);
	SendMessage(item, OD_SETTEXT, 0, (LPARAM)text);
}

// FUNCTION: GAMEMD 0x00788B00
void __fastcall NewLogin(HWND win)
{
	char nick[32];
	char pass[32];
	char verify[32];
	char email[128];
	char parent_email[128];
	int newsletter;
	int shareinfo;
	int month;
	int day;
	int year;
	int dialog_id;
	HWND dlg;
	int wait;

	OwnerDraw::DrawCampaignMenuTransition(win, false);
	Darken_Surface(NULL, true);
	newsletter = 1;
	month = 1;
	day = 0;
	year = 0;
	for (int i = 0; i < EV_COUNT; i++) {
		Reset_Wait_Event_At(i);
	}
	memset(nick, 0, sizeof(nick));
	memset(pass, 0, sizeof(pass));
	memset(verify, 0, sizeof(verify));
	memset(email, 0, sizeof(email));
	memset(parent_email, 0, sizeof(parent_email));
	Show_Wait_Window(WOL_WAIT_IDLE, StringTable::LoadString("WOL:NewAccountFetch", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2A4A), false);
	DebugString("Newnick update check\n");
	g_pChat->RequestServerList(g_GameSKU, WOL_GAME_VERSION, "TibSun", "TibPass99", 0x23);
	do {
		wait = WaitForMultipleObjects(EV_COUNT, g_WaitEventHandles, FALSE, 100);
		while (wait == WAIT_TIMEOUT) {
			WOL_Wait_Callback();
			wait = WaitForMultipleObjects(EV_COUNT, g_WaitEventHandles, FALSE, 100);
		}
		Reset_Wait_Event_At(wait);
	} while (wait != EV_ABORT && wait != EV_GOT_SERVERS);
	Close_Wonline_Wait(WOL_WAIT_ALL);
	if (wait == EV_ABORT) {
		ShowWindow(win, SW_SHOW);
		OwnerDraw::SetUserData2(win, FALSE);
		return;
	}
	if (wait == EV_QUITGAME) {
		SetEvent(g_WaitEventHandles[EV_QUITGAME]);
		ShowWindow(win, SW_SHOW);
		OwnerDraw::SetUserData2(win, FALSE);
		return;
	}

first_nick_retry:
	Load_New_Nick_Art();
	Darken_Surface(NULL, true);
	dlg = WS_Create_Dialog(ProgramInstance, IDD_WOL_BEGINNICK, MainWindow, WOL_Begin_Nick_Dialog_Proc, FALSE);
	OwnerDraw::Show_Dialog(dlg, IDD_WOL_BEGINNICK);
	SendDlgItemMessage(dlg, IDC_BMONTH, CB_SETCURSEL, month - 1, 0);
	if (day > 0) {
		Wstring text = Wstring_FromInt(day);
		Set_Item_Text(dlg, IDC_BDAY, text.get());
	} else {
		Set_Item_Text(dlg, IDC_BDAY, "");
	}
	if (year > 0) {
		Wstring text = Wstring_FromInt(year);
		Set_Item_Text(dlg, IDC_BYEAR, text.get());
	} else {
		Set_Item_Text(dlg, IDC_BYEAR, "");
	}
	SendDlgItemMessage(dlg, IDC_EMAIL, OD_SETTEXT, 0, (LPARAM)email);
	SendDlgItemMessage(dlg, IDC_NEWSLETTER, BM_SETCHECK, newsletter, 0);
	ShowWindow(win, SW_HIDE);
	ShowWindow(dlg, SW_SHOWNORMAL);
	if (WS_Wait_Dialog(dlg, (bool (*)(void))Wait_Callback_Thunk, false, true, true) == IDOK) {
	email[0] = 0;
	strcpy(email, g_WOLUserAccountEmail.get());
	month = g_PlayerBirthMonthIndex + 1;
	day = g_PlayerBirthDay;
	year = g_PlayerBirthYear;
	newsletter = g_WOLNewAccountNewsletterOptIn;
	if (month <= 0) {
		goto invalid_month;
	}
	if (day <= 0 || year <= 0 || strlen(email) < 6) {
		goto date_chain;
	}
	g_UserConsent = 0;
	g_UserAge = -1;
	if (g_pNetUtil->RequestAgeCheck(month, day, year, email) != S_OK) {
		ODMessageBox(StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2ABB), MB_OK, Wait_Callback_Thunk, false);
		goto pick_dialog;
	}
	Show_Wait_Window(WOL_WAIT_NEW_NICK, StringTable::LoadString("WOL:RequestingNickname", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2ABE), true);
	if (g_UserAge < 0) {
		if (g_AgeCheckResult == NETUTIL_E_INVALIDFIELD) {
			ODMessageBox(StringTable::LoadString("TXT_REQUIRED_FIELD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2AC2), MB_OK, Wait_Callback_Thunk, false);
		} else {
			ODMessageBox(StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2AC4), MB_OK, Wait_Callback_Thunk, false);
		}
		goto first_nick_retry;
	}
	if (g_UserAge < 13 && g_UserConsent == 0) {
		if (ODMessageBox(StringTable::LoadString("TXT_CONSENT_REQUIRED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2ACD), MB_YESNO, Wait_Callback_Thunk, false) == IDYES) {
			char url[256];
			sprintf(url, "http://apiregister.westwood.com/consent_form/index_%d.html", g_LanguageCode);
			ViewHTML(url, 1);
		}
		goto first_nick_retry;
	}
pick_dialog:
	Load_Registration_Screen_Art();
	if (g_UserAge < 13) {
		dialog_id = IDD_WOL_NEWNICK;
	} else {
		dialog_id = (g_UserAge >= 18) + IDD_WOL_NEWNICK_CONSENT;
	}
	dlg = WS_Create_Dialog(ProgramInstance, dialog_id, MainWindow, WOL_New_Nick_Dialog_Proc, FALSE);
	OwnerDraw::Show_Dialog(dlg, dialog_id);
	if (g_WOLRegistrationNick.length() > 0) {
		Set_Item_Text(dlg, IDC_NICKNAME, g_WOLRegistrationNick.get());
	} else {
		Set_Item_Text(dlg, IDC_NICKNAME, "");
	}
	if (g_WOLRegistrationParentEmail.length() > 0) {
		Set_Item_Text(dlg, IDC_CONSENT_PARENT_EMAIL, g_WOLRegistrationParentEmail.get());
	} else {
		Set_Item_Text(dlg, IDC_CONSENT_PARENT_EMAIL, "");
	}
	if (g_WOLRegistrationPassword.length() > 0) {
		Set_Item_Text(dlg, IDC_WOL_PASSWORD, g_WOLRegistrationPassword.get());
	} else {
		Set_Item_Text(dlg, IDC_WOL_PASSWORD, "");
	}
	if (g_WOLRegistrationVerify.length() > 0) {
		Set_Item_Text(dlg, IDC_VERIFY, g_WOLRegistrationVerify.get());
	} else {
		Set_Item_Text(dlg, IDC_VERIFY, "");
	}
	ShowWindow(dlg, SW_SHOWNORMAL);
	SendMessage(dlg, OD_SETTOP, 0, 1);
	if (WS_Wait_Dialog(dlg, (bool (*)(void))Wait_Callback_Thunk, false, true, true) != IDOK) {
		goto first_nick_retry;
	}
	nick[0] = 0;
	strcpy(nick, g_WOLRegistrationNick.get());
	pass[0] = 0;
	strcpy(pass, g_WOLRegistrationPassword.get());
	verify[0] = 0;
	strcpy(verify, g_WOLRegistrationVerify.get());
	parent_email[0] = 0;
	if (dialog_id == IDD_WOL_NEWNICK_CONSENT) {
		strcpy(parent_email, g_WOLRegistrationParentEmail.get());
	}
	shareinfo = 0;
	if (dialog_id == IDD_WOL_NEWNICK_NEWSLETTER) {
		shareinfo = g_WOLRegistrationShareInfo;
	}
	if (strcmp(pass, verify) != 0) {
		ODMessageBox(StringTable::LoadString("TXT_PASSWORD_VERIFY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2B41), MB_OK, Wait_Callback_Thunk, false);
		goto pick_dialog;
	}
	if (strlen(pass) != 8) {
		ODMessageBox(StringTable::LoadString("TXT_PASSWORD_TOO_SHORT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2B46), MB_OK, Wait_Callback_Thunk, false);
		goto pick_dialog;
	}
	if (g_pNetUtil->RequestNewNick(nick, pass, email, parent_email, newsletter, shareinfo) != S_OK) {
		goto cant_connect;
	}
	Show_Wait_Window(WOL_WAIT_NEW_NICK, StringTable::LoadString("TXT_REQ_NICK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2B4D), true);
	if (SUCCEEDED(g_OnNewNickResult)) {
		goto done;
	}
	goto pick_dialog;

date_chain:
	if (month < 12) {
		if (day > 0 && day <= 31) {
			if (year <= 0) {
				ODMessageBox(StringTable::LoadString("TXT_INVALID_YEAR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2AAE), MB_OK, Wait_Callback_Thunk, false);
				goto first_nick_retry;
			}
			if (strlen(email) < 6) {
				ODMessageBox(StringTable::LoadString("TXT_INVALID_EMAIL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2AB0), MB_OK, Wait_Callback_Thunk, false);
			} else {
				ODMessageBox(StringTable::LoadString("TXT_REQUIRED_FIELD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2AB2), MB_OK, Wait_Callback_Thunk, false);
			}
		} else {
			ODMessageBox(StringTable::LoadString("TXT_INVALID_DAY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2AAC), MB_OK, Wait_Callback_Thunk, false);
		}
		goto first_nick_retry;
	}
invalid_month:
	ODMessageBox(StringTable::LoadString("TXT_INVALID_MONTH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2AAA), MB_OK, Wait_Callback_Thunk, false);
	goto first_nick_retry;
cant_connect:
	ODMessageBox(StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2B4B), MB_OK, Wait_Callback_Thunk, false);
done:
	ShowWindow(win, SW_SHOW);
	OwnerDraw::SetUserData2(win, FALSE);
	Free_Registration_Screen_Art();
	} else {
		ShowWindow(win, SW_SHOWNORMAL);
		ShowWindow(win, SW_SHOW);
		OwnerDraw::SetUserData2(win, FALSE);
		Free_New_Nick_Art();
	}
}

// FUNCTION: GAMEMD 0x00789500
int __fastcall StoreLogin(char const * login, char const * password, bool plain, int locale)
{
	char const * nick;
	char const * pass;
	int nicknum = 0;
	int i;
	for (i = 1; i <= 32; i++) {
		nick = NULL;
		pass = NULL;
		if (g_pChat->GetNick(i, &nick, &pass) == 0 && nick != NULL && strcmp(nick, login) == 0) {
			nicknum = i;
			break;
		}
	}
	if (nicknum == 0) {
		for (i = 1; i <= 32; i++) {
			nick = NULL;
			pass = NULL;
			if (g_pChat->GetNick(i, &nick, &pass) != 0 || nick == NULL || strlen(nick) == 0) {
				nicknum = i;
				break;
			}
		}
	}
	if (nicknum == 0) {
		int slot = Session.LastNicknameSlot;
		if (Session.LastNicknameSlot == -1) {
			slot = 1;
		}
		nicknum = slot++;
		Session.LastNicknameSlot = slot;
		if (slot > 32) {
			Session.LastNicknameSlot = 1;
		}
	}
	if (nicknum != 0) {
		g_pChat->SetNick(nicknum, login, password, plain);
		g_pChat->SetNickLocale(nicknum, (Locale)locale);
	}
	return nicknum;
}

// FUNCTION: GAMEMD 0x00789630
Wstring __fastcall Server_Name_Without_Prefix(Server * server)
{
	Wstring name((char *)server->name);
	Wstring head;
	int pos = name.getToken(0, ":", head);
	if (pos >= 0) {
		name.remove(0, pos + 1);
	}
	return name;
}

int __fastcall Clear_ComboBox(HWND list);

static inline bool Same_Name(Wstring const & a, Wstring const & b)
{
	return a.toLower() == b.toLower();
}

// FUNCTION: GAMEMD 0x007896A0
bool __fastcall Populate_Server_Choices(HWND win, bool combo)
{
	if (combo) {
		Clear_ComboBox(win);
	} else {
		Clear_List_Box(win);
	}
	if (g_Servers.length() == 1) {
		if (combo) {
			SendMessage(win, OD_COMBOADDSTRING, 0, (LPARAM)"GUI:NoServersAvailable");
		} else {
			SendMessage(win, OD_ADDSTRING, 0, (LPARAM)"GUI:NoServersAvailable");
		}
		EnableWindow(win, FALSE);
		return false;
	}
	Wstring preferred;
	WOLOptionsClass options;
	rc_ptr<PlayerProfile> profile;
	if (options.IsStoreLoginAllowed()) {
		profile = Load_Profile(g_NickName);
	} else {
		profile = g_PlayerProfile;
	}
	if (profile.Get()) {
		preferred = profile->Name;
	}
	EnableWindow(win, TRUE);
	int selected = -1;
	for (int i = 1; i < g_Servers.length(); i++) {
		Server * server = NULL;
		g_Servers.getPointer(&server, i);
		DebugString("Server found %s\n", server->name);
		Wstring entry = Server_Name_Without_Prefix(server);
		int index;
		if (combo) {
			index = SendMessage(win, OD_COMBOADDSTRING, 0, (LPARAM)entry.text());
			SendMessage(win, CB_SETITEMDATA, index, i);
		} else {
			index = SendMessage(win, OD_ADDSTRING, 0, (LPARAM)entry.text());
			SendMessage(win, LB_SETITEMDATA, index, i);
		}
		if (preferred.length() > 0) {
			if (Same_Name(preferred, entry)) {
				selected = index;
				g_CurrentServerIndex = i;
				g_TargetServerIndex = i;
			}
		}
	}
	if (selected == -1) {
		selected = 0;
	}
	if (combo) {
		SendMessage(win, CB_SETCURSEL, selected, 0);
	} else {
		SendMessage(win, LB_SETCURSEL, selected, 0);
		SendMessage(win, LB_SETTOPINDEX, selected, 0);
	}
	return true;
}

class WonlineStringDialogControl : public SimpleWonlineDialogControl
{
	public:
		WonlineStringDialogControl(void);
		virtual ~WonlineStringDialogControl(void) {}

		Wstring Text;
};

// Bits of Channel::reserved. The lobby number takes the low byte.
#define CHANNEL_BATTLE_CLAN			0x0100
#define CHANNEL_LIMIT_640			0x0200
#define CHANNEL_LIMIT_800			0x0400
#define CHANNEL_QUICK_MATCH			0x0800
#define CHANNEL_WORLD_DOMINATION	0x1000

// FUNCTION: GAMEMD 0x00789960
bool __fastcall Join_Game_Channel(Channel * chan, bool extra)
{
	if (!Can_Join_Channel(chan, true, extra)) {
		return false;
	}
	unsigned int mask = chan->reserved;
	int limit;
	if (mask & CHANNEL_LIMIT_800) {
		limit = 800;
	} else if (mask & CHANNEL_LIMIT_640) {
		limit = 640;
	} else {
		limit = 1024;
	}
	if (Options.ScreenWidth > limit) {
		{
			const wchar_t * text;
			if (mask & CHANNEL_LIMIT_800) {
				text = StringTable::LoadString("WOL:ResolutionLimited800", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2CE3);
			} else {
				text = StringTable::LoadString("WOL:ResolutionLimited640", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2CE4);
			}
			WideWstring message(text);
			if (ODMessageBox(message.get(), MB_YESNO, Wait_Callback_Thunk, true) == IDYES) {
				Options.ScreenWidth = (limit == 800) ? 800 : 640;
				Options.ScreenHeight = (Options.ScreenWidth == 800) ? 600 : 480;
				Options.Save_Settings();
			}
		}
		if (Options.ScreenWidth > limit) {
			return false;
		}
	}
	Wstring name;
	if (chan->flags & CHAN_MODE_KEY) {
		Darken_Surface(NULL, true);
		WonlineStringDialogControl dialog;
		if (Run_Dialog_Control(IDD_WOL_PASSWORD, WOL_Password_Dialog_Proc, &dialog) == IDCANCEL) {
			return false;
		}
		name = dialog.Text;
		name.replace(" ", "_");
	}
	return Request_Channel_Join(chan, name, WideWstring(StringTable::LoadString("TXT_JOINLOB", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2D1B))) == S_OK;
}

char g_FindUserName[11];

// FUNCTION: GAMEMD 0x007AC610
inline WonlineStringDialogControl::WonlineStringDialogControl(void)
{
}

class CreateGameDialogControl : public WonlineStringDialogControl
{
	public:
		CreateGameDialogControl(bool limit_resolution, bool observer)
			: Tournament(false), BattleClan(false), LimitResolution(limit_resolution), Observer(observer) {}
		virtual ~CreateGameDialogControl(void) {}

		bool Tournament;
		bool BattleClan;
		bool LimitResolution;
		bool Observer;
};

BOOL CALLBACK WOL_New_Game_Dialog_Proc(HWND, UINT, WPARAM, LPARAM);
extern int g_MaxPlayers;

static inline wchar_t const * Wonline_Text(char const * label, int line) { return StringTable::LoadString(label, NULL, "D:\\ra2mdpost\\wonline.cpp", line); }

// SYNTHETIC: GAMEMD 0x007AC630
// ??_GCreateGameDialogControl@@UAEPAXI@Z

BOOL CALLBACK WOL_Game_Options_Proc(HWND, UINT, WPARAM, LPARAM);
void __fastcall Seat_First_Player(int slot);

static inline void Show_Game_Options(void)
{
	bool online = !Is_Internal_Session();
	if (online) {
		HWND window = WS_Top_Window();
		bool slide = window != NULL;
		if (slide) {
			OwnerDraw::DrawCampaignMenuTransition(window, false);
			Darken_Surface(NULL, true);
		}
		Darken_Surface(NULL, true);
		Load_Coop_Game_Setup_Art();
		HWND dialog = OwnerDraw::Begin_Dialog(IDD_WOL_GAMEOPT, WOL_Game_Options_Proc, 0);
		Session.MPGameMode->DeactivateMode();
		Session.MPGameMode->ActivateMode();
		Session.MPGameMode->ApplyMapSelection();
		Session.MPGameMode->UnfixAlliances();
		ShowWindow(dialog, SW_SHOWNORMAL);
		bool hide = window != NULL;
		if (hide) ShowWindow(window, SW_HIDE);
	}
}

// FUNCTION: GAMEMD 0x00789B60
bool __fastcall Host_Game(void)
{
	Wstring password;
	if (Options.ScreenWidth >= 1024) Session.WOLLimitResolution = false;
	CreateGameDialogControl control(Session.WOLLimitResolution, Game::ObserverMode == 1);
	g_GameStartRequested = false;
	if (Is_Internal_Session()) {
		g_MaxPlayers = 2;
	} else {
		Darken_Surface(NULL, true);
		if (Run_Dialog_Control(IDD_WOL_NEWGAME, WOL_New_Game_Dialog_Proc, &control) == IDCANCEL) return false;
		password = control.Text;
		password.replace(" ", "_");
	}
	g_pChat->RequestChannelLeave();
	Channel channel;
	memset(&channel, 0, sizeof(channel));
	sprintf((char *)channel.name, "%s's_game", g_NickName.c_str());
	channel.type = CHANNELTYPE_GAME;
	channel.minUsers = 1;
	bool few = g_MaxPlayers < 2;
	if (few) g_MaxPlayers = 6;
	strcpy((char *)channel.key, password.get());
	channel.maxUsers = g_MaxPlayers;
	char user_options[80];
	memset(user_options, 0, sizeof(user_options));
	Encode_Channel_ExInfo(user_options);
	user_options[40] = 0;
	strcpy((char *)channel.exInfo, user_options);
	if (Is_WDT_Session()) {
		channel.tournament = 1;
		channel.reserved |= CHANNEL_WORLD_DOMINATION;
	} else if (Is_Internal_Session()) {
		if (Is_Quick_Coop()) channel.tournament = 0;
		else channel.tournament = 1;
		channel.reserved |= CHANNEL_QUICK_MATCH;
	} else {
		channel.tournament = control.Tournament;
		if (control.BattleClan) channel.reserved |= CHANNEL_BATTLE_CLAN;
		Session.WOLLimitResolution = control.LimitResolution;
		if (control.LimitResolution) channel.reserved |= Options.ScreenWidth == 800 ? CHANNEL_LIMIT_800 : CHANNEL_LIMIT_640;
	}
	channel.reserved += g_CurrentLobby;
	Leave_Channel(WOL_WAIT_CHANNEL_LEAVE | WOL_WAIT_IDLE, false);
	Session.MPGameMode = First_Game_Mode();
	Session.Options.MPModeIndex = Session.MPGameMode->MPModeIndex;
	Session.MPGameMode->ActivateMode();
	Set_Scenario_Info_From_Index(0);
	Clear_Vector(&Session.Players);
	Clear_Slot_Lists();
	Reset_Slots();
	NodeNameType * who = new NodeNameType;
	memset(who, 0, sizeof(NodeNameType));
	WideWstring name = Wstring_To_Wide(g_NickName);
	wcscpy(who->Name, name.get());
	WOLOptionsClass options;
	rc_ptr<PlayerProfile> profile;
	if (options.IsStoreLoginAllowed()) profile = Load_Profile(g_NickName);
	else profile = g_PlayerProfile;
	if (profile.Get()) {
		Session.Set_Side(profile->Country, false);
		Session.Set_Color(profile->Color, false);
	}
	Session.Start = -1;
	Session.InitialStart = LOBBY_RANDOM;
	who->Set_Country(Session.Chosen_House());
	who->Set_Color(Session.Chosen_Color());
	who->Set_Start(LOBBY_RANDOM);
	who->Set_Team(LOBBY_RANDOM);
	who->Slot.Status = 1;
	who->Slot.ModeTeamIndex = 0;
	LobbyObserverSlot = MAX_PLAYERS - 1;
	Game::ObserverMode = control.Observer;
	Update_Observer_Buttons(NULL);
	if (Game::ObserverMode) {
		LobbyObserverSlot = 0;
		who->Slot.ModeTeamIndex = MODE_TEAM_OBSERVER;
		who->Set_Country(LOBBY_OBSERVER);
	}
	Session.Players.Add(who);
	Seat_First_Player(0);
	wcscpy(Session.GameName, name.get());
	HRESULT result = g_pChat->RequestChannelCreate(&channel);
	bool bad_key = result == CHAT_E_PARAMERROR;
	if (bad_key) {
		ODMessageBox(Wonline_Text("TXT_BAD_CHANKEY", 0x2E0D), MB_OK, Wait_Callback_Thunk, false);
		Close_Wonline_Wait(WOL_WAIT_IDLE);
		return false;
	}
	bool failed = result != S_OK;
	if (failed) {
		ODMessageBox(Wonline_Text("TXT_CANTCREATE_CHAN", 0x2E13), MB_OK, Wait_Callback_Thunk, false);
		Close_Wonline_Wait(WOL_WAIT_IDLE);
		return false;
	}
	WideWstring title(Wonline_Text("GUI:CreatingChannel", 0x2E1B));
	Show_Wait_Window(WOL_WAIT_CHANNEL_CREATE, title, false);
	Close_Wonline_Wait(WOL_WAIT_IDLE);
	Show_Wait_Window(WOL_WAIT_CHANNEL_CREATE, title, true);
	int index = Player_Name_To_Index(g_NickName);
	bool missing = index < 0;
	if (missing) return false;
	User * user = NULL;
	g_UserList.getPointer(&user, index);
	who->Address = User_To_IPX_Address(user);
	Show_Game_Options();
	return true;
}

// FUNCTION: GAMEMD 0x0078A470
int __fastcall Parse_Online_Command(wchar_t * input)
{
	wchar_t name[16];
	wchar_t prefix[64];
	User user;
	wchar_t message[256];
	int result = 0;

	wcscpy(prefix, StringTable::LoadString("TXT_ONLINE_COMMAND", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2E58));
	if (wcsncmp(input, prefix, wcslen(prefix)) == 0) {
		int length = 0;
		wchar_t * cursor = input + wcslen(prefix);
		while (wcsncmp(cursor, L" ", 1) == 0) {
			cursor++;
		}
		while (*cursor != 0 && wcsncmp(cursor, L" ", 1) != 0 && length < 10) {
			name[length++] = *cursor++;
		}
		name[length] = 0;
		if (wcslen(name) > 0) {
			strcpy((char *)user.name, Wide_To_Narrow(name));
			strcpy(g_FindUserName, Wide_To_Narrow(name));
			g_pChat->RequestFind(&user);
			result = 1;
		} else {
			swprintf(message, StringTable::LoadString("TXT_NO_NAME", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2E6C));
			HWND top = WS_Top_Window();
			if (top) {
				if (GetDlgItem(top, IDC_PMESSAGES)) {
					PMessagePrintf(ColorSystem, message);
				}
				if (GetDlgItem(top, IDC_SMESSAGES)) {
					SMessagePrintf(ColorSystem, message);
				}
			}
			if (Session.Is_In_Game()) {
				int scheme = GadgetClass::Get_Color_Scheme();
				Session.Messages.Add_Message(NULL, 0, message, scheme, TPF_TEXT, int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
			}
			result = 1;
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x0078A6B0
int __fastcall Parse_Page_Command(wchar_t * input)
{
	struct { wchar_t prefix[64]; wchar_t message[64]; } buf;
	User user;
	wchar_t name[16];
	int result = PAGE_COMMAND_NONE;

	wcscpy(buf.prefix, StringTable::LoadString("TXT_PAGE_COMMAND", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2E8E));
	if (wcsnicmp(input, buf.prefix, wcslen(buf.prefix)) == 0) {
		int length = 0;
		int size = wcslen(input) + 1;
		wchar_t * copy = (wchar_t *)operator new(size * sizeof(wchar_t));
		if (!copy) {
			return PAGE_COMMAND_NONE;
		}
		copy = wcsncpy(copy, input, size);
		if (!copy) {
			return PAGE_COMMAND_NONE;
		}
		wchar_t * cursor = copy + wcslen(buf.prefix);
		while (*cursor && wcsncmp(cursor, L" ", 1) == 0) {
			cursor++;
		}
		while (*cursor && wcsncmp(cursor, L" ", 1) != 0 && length <= MAX_USERNAME_LEN) {
			name[length++] = *cursor++;
		}
		name[length] = 0;
		while (*cursor && wcsncmp(cursor, L" ", 1) == 0) {
			cursor++;
		}
		if (length > MAX_USERNAME_LEN) {
			result = PAGE_COMMAND_DONE;
		} else if (length == 0) {
			result = PAGE_COMMAND_DONE;
		} else {
			bool muted = false;
			if (Is_Multiplayer_Observer()) {
				for (int i = 0; i < Session.Players.Count(); i++) {
					if (wcsicmp(Session.Players[i]->Name, name) == 0) {
						muted = true;
						break;
					}
				}
			}
			if (!muted) {
				if (wcslen(cursor) > 0) {
					strcpy((char *)user.name, Wide_To_Narrow(name));
					g_pChat->RequestUnicodePage(&user, cursor);
				}
				result = PAGE_COMMAND_DONE;
			} else {
				int scheme = GadgetClass::Get_Color_Scheme();
				Session.Messages.Add_Message(NULL, 0, StringTable::LoadString("TXT_OBSERVER_CANT_PAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2ECA), scheme, TPF_TEXT, int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
				result = PAGE_COMMAND_REFUSED;
			}
		}
		delete copy;
	}
	return result;
}

// The wide copy of `text`, valid until eight later conversions have reused its buffer.
inline wchar_t * Wide_Text(char const * text)
{
	return Narrow_To_Wide(text);
}

// FUNCTION: GAMEMD 0x0078A8F0
int __fastcall Reply_To_Last_Pager(wchar_t * input)
{
	wchar_t message[128];
	wchar_t shortcmd[128];
	User user;
	wchar_t cmd[128];
	int result = PAGE_COMMAND_NONE;

	wcscpy(cmd, StringTable::LoadString("TXT_REPLY_COMMAND", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2EDE));
	wcscpy(shortcmd, StringTable::LoadString("TXT_REPLY_COMMAND_SHORT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2EDF));
	if (wcsnicmp(input, cmd, wcslen(cmd)) == 0 || wcsncmp(input, shortcmd, wcslen(shortcmd)) == 0) {
		int size = wcslen(input) + 1;
		wchar_t * copy = (wchar_t *)operator new(size * sizeof(wchar_t));
		if (!copy) {
			return PAGE_COMMAND_NONE;
		}
		copy = wcsncpy(copy, input, size);
		if (!copy) {
			return PAGE_COMMAND_NONE;
		}
		wchar_t * cursor;
		if (wcsncmp(input, cmd, wcslen(cmd)) == 0) {
			cursor = copy + wcslen(cmd);
		} else {
			cursor = copy + wcslen(shortcmd);
		}
		while (*cursor && wcsncmp(cursor, L" ", 1) == 0) {
			cursor++;
		}
		bool muted = false;
		if (Is_Multiplayer_Observer()) {
			for (int i = 0; i < Session.Players.Count(); i++) {
				if (wcsicmp(Session.Players[i]->Name, Wide_Text(g_LastPagerName)) == 0) {
					muted = true;
					break;
				}
			}
		}
		if (!muted) {
			if (strlen(g_LastPagerName) != 0) {
				if (wcslen(cursor) > 0) {
					strcpy((char *)user.name, g_LastPagerName);
					g_pChat->RequestUnicodePage(&user, cursor);
				}
				result = PAGE_COMMAND_DONE;
			} else {
				wcscpy(message, StringTable::LoadString("TXT_NO_ONE_WHOM_TO_REPLY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2F12));
				HWND top = WS_Top_Window();
				if (top) {
					if (GetDlgItem(top, IDC_PMESSAGES)) {
						PMessagePrintf(ColorSystem, message);
					}
					if (GetDlgItem(top, IDC_SMESSAGES)) {
						SMessagePrintf(ColorSystem, message);
					}
				}
				if (Session.Is_In_Game()) {
					int scheme = GadgetClass::Get_Color_Scheme();
					Session.Messages.Add_Message(NULL, 0, message, scheme, TPF_TEXT, int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
				}
				result = PAGE_COMMAND_REFUSED;
			}
		} else {
			int scheme = GadgetClass::Get_Color_Scheme();
			Session.Messages.Add_Message(NULL, 0, StringTable::LoadString("TXT_OBSERVER_CANT_PAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2F2A), scheme, TPF_TEXT, int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
			result = PAGE_COMMAND_REFUSED;
		}
		delete copy;
	}
	return result;
}

// FUNCTION: GAMEMD 0x0078ABF0
void __fastcall Set_Chat_Auto_Reply(bool enabled, wchar_t const * text)
{
	g_ChatAutoReplyEnabled = enabled;
	g_ChatReplyMsg.set(text);
}

namespace OwnerDraw {
	int __fastcall Default_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
}
namespace OwnerDraw {
	void Draw_Dialog_Back(HWND window);
}
void __fastcall Slide_Pending_Dialog(HWND window);

int __fastcall Get_Control_Text(HWND window, Wstring * text);
int __fastcall Get_Control_Wide_Text(HWND window, WideWstring * text);
WideWstring __fastcall Limit_Name_Text(HWND edit);
bool __fastcall Focus_Next_Tab_Item(HWND window, bool previous);
extern int g_FindPageLastControl;

extern char g_LastSelectedGameName[17];
extern int g_LastJoinedGameIndex;
extern int g_LastSelectedGameIndex;
void __fastcall Set_Dialog_Waiting(HWND window);
void Load_WOL_Options_Art(void);
void Free_WOL_Options_Art(void);
bool Host_Game(void);
BOOL CALLBACK WOL_Options_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

// Timers that reload the two lists in the custom match lobby.
#define LOBBY_GAMES_TIMER		0
#define LOBBY_CHANNELS_TIMER	1

// FUNCTION: GAMEMD 0x0078AC10
BOOL CALLBACK WOL_Main_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	switch (message) {
		case WM_TIMER:
			switch (wparam) {
				case IDC_REFCHAN:
					KillTimer(window, IDC_REFCHAN);
					EnableWindow(GetDlgItem(window, IDC_REFCHAN), TRUE);
					return FALSE;

				case LOBBY_CHANNELS_TIMER:
					if (WS_Top_Window() == window && !Request_Chat_Channel_List(false)) {
						SetEvent(g_WaitEventHandles[EV_ERROR]);
					}
					break;

				case LOBBY_GAMES_TIMER:
					if (WS_Top_Window() == window && !Request_Game_Channel_List(1, false)) {
						SetEvent(g_WaitEventHandles[EV_ERROR]);
					}
					break;
			}
			break;

		case WOL_REFRESH_LISTS:
			EnableWindow(GetDlgItem(window, IDC_CHANNELS), FALSE);
			if (!Request_Chat_Channel_List(true) || !Request_Game_Channel_List(1, false)) {
				SetEvent(g_WaitEventHandles[EV_ERROR]);
			}
			EnableWindow(GetDlgItem(window, IDC_CHANNELS), TRUE);
			break;

		case WM_DESTROY:
			KillTimer(window, LOBBY_GAMES_TIMER);
			KillTimer(window, IDC_REFCHAN);
			Write_Observer_Mode();
			return FALSE;

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_SHOWWINDOW:
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_CHANNELS: {
					int index = SendMessage((HWND)lparam, LB_GETCURSEL, 0, 0);
					if (index == LB_ERR) {
						return FALSE;
					}
					int extra = SendMessage((HWND)lparam, LB_GETITEMDATA, index, 0);
					if (HIWORD(wparam) == LBN_SELCHANGE && extra != LB_ERR) {
						Channel chan;
						if (g_UserChannels.get(chan, extra)) {
							if (strcmp((char *)chan.name, (char *)g_CurrentChannel.name) != 0 && strcmp((char *)chan.name, (char *)s_TempChannel.name) != 0) {
								g_JoinLobbyNow = 1;
								g_CurrentLobby = atol((char *)chan.name + strlen(g_LobbyPrefix));
								SetEvent(g_WaitEventHandles[EV_NETIGNORE]);
								return FALSE;
							}
						}
					}
					return FALSE;
				}

				case IDC_USERS:
					return FALSE;

				case IDC_ACTION: {
					HWND input = GetDlgItem(window, IDC_INPUT);
					WideWstring text = Limit_Name_Text(input);
					SendMessage(input, OD_SETTEXTW, 0, (LPARAM)L"");
					SetFocus(input);
					InvalidateRect(input, NULL, FALSE);
					int color = ColorAction;
					if (strlen((char *)g_CurrentChannel.name) == 0) {
						PMessagePrintf(-1, StringTable::LoadString("TXT_NOT_IN_CHAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x324A));
					} else if (text.length() > 0) {
						if (Send_Chat_Action(text)) {
							color = ColorPrivAction;
						}
						wchar_t * message_text = text.get();
						PMessagePrintf(color, L"%hs %s", g_NickName.c_str(), message_text);
					} else {
						PMessagePrintf(-1, StringTable::LoadString("TXT_ENTER_MESSAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3252));
					}
					return FALSE;
				}

				case IDC_INPUT: {
					wchar_t nickname[16];
					wchar_t primary_command[64];
					wchar_t alternate_command[64];
					HWND input = GetDlgItem(window, IDC_INPUT);
					WideWstring text = Limit_Name_Text(input);
					if (HIWORD(wparam) == EN_MAXTEXT) {
						SendMessage(input, OD_SETTEXTW, 0, (LPARAM)L"");
						if (text.length() > 0) {
							int parsed = Parse_Page_Command(text.get());
							if (parsed != PAGE_COMMAND_NONE) {
								if (parsed == PAGE_COMMAND_DONE) {
									int count = 0;
									unsigned length = text.length() + 1;
									wchar_t * copy = (wchar_t *)operator new(length * sizeof(wchar_t));
									wcscpy(primary_command, StringTable::LoadString("TXT_PAGE_COMMAND", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x31C3));
									if (!copy) {
										return FALSE;
									}
									copy = wcsncpy(copy, text.get(), length);
									if (!copy) {
										return FALSE;
									}
									wchar_t * body = copy + wcslen(primary_command);
									while (*body && wcsncmp(body, L" ", 1) == 0) {
										++body;
									}
									while (*body) {
										if (wcsncmp(body, L" ", 1) == 0 || count > MAX_USERNAME_LEN) {
											break;
										}
										nickname[count++] = *body++;
									}
									nickname[count] = 0;
									while (*body && wcsncmp(body, L" ", 1) == 0) {
										++body;
									}
									if (count > MAX_USERNAME_LEN) {
										PMessagePrintf(-1, StringTable::LoadString("TXT_NAME_TOO_LONG", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x31E1));
									} else if (count == 0) {
										PMessagePrintf(-1, StringTable::LoadString("TXT_NO_NAME_SPECIFIED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x31E3));
									} else if (wcslen(body) > 0) {
										PMessagePrintf(ColorPriv, L"[%hs > %s] %s", g_NickName.c_str(), nickname, body);
									} else {
										PMessagePrintf(-1, StringTable::LoadString("TXT_CANT_SEND_BLANK_PAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x31E9));
									}
									operator delete(copy);
								}
							} else if (Reply_To_Last_Pager(text.get())) {
								unsigned length = text.length() + 1;
								wchar_t * copy = (wchar_t *)operator new(length * sizeof(wchar_t));
								wcscpy(primary_command, StringTable::LoadString("TXT_REPLY_COMMAND", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x31FB));
								wcscpy(alternate_command, StringTable::LoadString("TXT_REPLY_COMMAND_SHORT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x31FC));
								if (!copy) {
									return FALSE;
								}
								copy = wcsncpy(copy, text.get(), length);
								if (!copy) {
									return FALSE;
								}
								wchar_t * body = copy + (wcsncmp(copy, primary_command, wcslen(primary_command)) == 0
														  ? wcslen(primary_command)
														  : wcslen(alternate_command));
								while (*body && wcsncmp(body, L" ", 1) == 0) {
									++body;
								}
								wcscpy(nickname, Wide_Text(g_LastPagerName));
								if (wcslen(nickname) > 0 && wcslen(body) > 0) {
									PMessagePrintf(ColorPriv, L"[%hs > %s] %s", g_NickName.c_str(), nickname, body);
								} else if (wcslen(nickname) > 0) {
									PMessagePrintf(-1, StringTable::LoadString("TXT_CANT_SEND_BLANK_PAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3219));
								}
								operator delete(copy);
							} else if (Is_Buddy_Filter(text.get())) {
								g_WOLDisplayBuddies = !g_WOLDisplayBuddies;
								if (g_WOLDisplayBuddies) {
									PMessagePrintf(ColorAction, L"%s", StringTable::LoadString("TXT_BUDDY_FILTER_ON", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3223));
								} else {
									PMessagePrintf(ColorAction, L"%s", StringTable::LoadString("TXT_BUDDY_FITER_OFF", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3225));
								}
							} else if (Is_Clan_Filter(text.get())) {
								g_WOLDisplaySquad = !g_WOLDisplaySquad;
								if (g_WOLDisplaySquad) {
									PMessagePrintf(ColorAction, L"%s", StringTable::LoadString("TXT_CLAN_FILTER_ON", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x322A));
								} else {
									PMessagePrintf(ColorAction, L"%s", StringTable::LoadString("TXT_CLAN_FILTER_OFF", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x322C));
								}
							} else if (!Parse_Online_Command(text.get())) {
								if (strlen((char *)g_CurrentChannel.name) == 0) {
									PMessagePrintf(-1, StringTable::LoadString("TXT_NOT_IN_CHAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3230));
								} else {
									int color = ColorMe;
									if (Send_Chat_Message(text) == 1) {
										color = ColorPriv;
									}
									wchar_t * message_text = text.get();
									PMessagePrintf(color, L"[%hs] %s", g_NickName.c_str(), message_text);
								}
							}
						}
					}
					return FALSE;
				}

				case IDC_REFCHAN:
					EnableWindow((HWND)lparam, FALSE);
					SetTimer(window, IDC_REFCHAN, 3000, NULL);
					if (!Queue_Channel_List_Request(CHANNELTYPE_GAME, 1, false)) {
						SetEvent(g_WaitEventHandles[EV_ERROR]);
					}
					break;

				case IDEXIT:
				case IDC_CANCEL:
				case IDC_BACK:
					Set_Dialog_Waiting(window);
					SetEvent(g_WaitEventHandles[EV_EXIT]);
					return FALSE;

				case IDC_OPTIONBTN: {
					OwnerDraw::DrawCampaignMenuTransition(window, false);
					Darken_Surface(NULL, true);
					Load_WOL_Options_Art();
					HWND dialog = OwnerDraw::Begin_Dialog(IDD_WOL_OPTIONS, (DLGPROC)WOL_Options_Dialog_Proc, 0);
					ShowWindow(dialog, SW_SHOWNORMAL);
					int result = WS_Wait_Dialog(dialog, (bool (*)(void))Wait_Callback_Thunk, false, true, true);
					InvalidateRect(window, NULL, FALSE);
					ShowWindow(window, SW_SHOW);
					OwnerDraw::SetUserData2(window, FALSE);
					Free_WOL_Options_Art();
					if (result == 2) {
						Apply_WOL_Settings();
					} else {
						g_AllowPage = g_DialogAllowPage;
						g_AllowFind = g_DialogAllowFind;
						g_LangFilter = g_DialogLangFilter;
						g_LobbyMusic = g_DialogMusic;
						g_ShowAllChannels = g_DialogShowAllChannels;
						g_DisplayAsian = g_DialogDisplayAsian;
						g_DisplayLatin = g_DialogDisplayLatin;
						g_WOLDisplayBuddies = g_DialogBuddyDisplayState != 0;
						g_WOLDisplaySquad = g_DialogDisplaySquad != 0;
						Write_WOL_Settings();
						Apply_WOL_Settings();
					}
					SetFocus(GetDlgItem(window, IDC_INPUT));
					break;
				}

				case IDC_PAGE:
					DoFindPage();
					return FALSE;

				case IDC_JOINLEAVE: {
					HWND list = GetDlgItem(window, IDC_GAMES);
					int index = SendMessage(list, LB_GETCURSEL, 0, 0);
					bool joined = false;
					int extra = -1;
					if (index != LB_ERR) {
						extra = SendMessage(list, LB_GETITEMDATA, index, 0);
						if (extra >= 0 && extra < g_GameChannelList.length()) {
							Channel chan;
							memset(&chan, 0, sizeof(chan));
							g_GameChannelList.get(chan, extra);
							joined = Can_Join_Channel(&chan, extra != g_LastJoinedGameIndex, Game::ObserverMode != 0);
							if (joined) {
								EnableWindow(GetDlgItem(window, IDC_NEWCHAN), FALSE);
								EnableWindow(GetDlgItem(window, IDC_JOINLEAVE), FALSE);
								SendMessage(GetDlgItem(window, IDC_GAMES), LB_SETCURSEL, -1, 0);
								EnableWindow(GetDlgItem(window, IDC_LOBBY_PLAYBUDDY), FALSE);
								EnableWindow(GetDlgItem(window, IDC_CLAN), FALSE);
								EnableWindow(GetDlgItem(window, IDC_TOURNAMENT), FALSE);
								EnableWindow(GetDlgItem(window, IDC_NEWS), FALSE);
								EnableWindow(GetDlgItem(window, IDC_OPTIONBTN), FALSE);
								EnableWindow(GetDlgItem(window, IDC_PAGE), FALSE);
								EnableWindow(GetDlgItem(window, IDC_BACK), FALSE);
								bool started = Join_Game_Channel(&chan, Game::ObserverMode == 1);
								EnableWindow(GetDlgItem(window, IDC_NEWCHAN), TRUE);
								EnableWindow(GetDlgItem(window, IDC_LOBBY_PLAYBUDDY), TRUE);
								EnableWindow(GetDlgItem(window, IDC_CLAN), TRUE);
								EnableWindow(GetDlgItem(window, IDC_TOURNAMENT), TRUE);
								EnableWindow(GetDlgItem(window, IDC_NEWS), TRUE);
								EnableWindow(GetDlgItem(window, IDC_OPTIONBTN), TRUE);
								EnableWindow(GetDlgItem(window, IDC_PAGE), TRUE);
								EnableWindow(GetDlgItem(window, IDC_BACK), TRUE);
								if (started) {
									OwnerDraw::DrawCampaignMenuTransition(window, false);
									Darken_Surface(NULL, true);
									ShowWindow(window, SW_HIDE);
									OwnerDraw::SetUserData2(window, TRUE);
								}
							}
						}
					}
					g_LastJoinedGameIndex = extra;
					EnableWindow((HWND)lparam, joined);
					SetFocus(GetDlgItem(window, IDC_INPUT));
					return FALSE;
				}

				case IDC_NEWCHAN: {
					EnableWindow((HWND)lparam, FALSE);
					EnableWindow(GetDlgItem(window, IDC_JOINLEAVE), FALSE);
					SendMessage(GetDlgItem(window, IDC_GAMES), LB_SETCURSEL, -1, 0);
					EnableWindow(GetDlgItem(window, IDC_LOBBY_PLAYBUDDY), FALSE);
					EnableWindow(GetDlgItem(window, IDC_CLAN), FALSE);
					EnableWindow(GetDlgItem(window, IDC_TOURNAMENT), FALSE);
					EnableWindow(GetDlgItem(window, IDC_NEWS), FALSE);
					EnableWindow(GetDlgItem(window, IDC_OPTIONBTN), FALSE);
					EnableWindow(GetDlgItem(window, IDC_PAGE), FALSE);
					EnableWindow(GetDlgItem(window, IDC_BACK), FALSE);
					bool created = Host_Game();
					EnableWindow((HWND)lparam, TRUE);
					EnableWindow(GetDlgItem(window, IDC_LOBBY_PLAYBUDDY), TRUE);
					EnableWindow(GetDlgItem(window, IDC_CLAN), TRUE);
					EnableWindow(GetDlgItem(window, IDC_TOURNAMENT), TRUE);
					EnableWindow(GetDlgItem(window, IDC_NEWS), TRUE);
					EnableWindow(GetDlgItem(window, IDC_OPTIONBTN), TRUE);
					EnableWindow(GetDlgItem(window, IDC_PAGE), TRUE);
					EnableWindow(GetDlgItem(window, IDC_BACK), TRUE);
					if (!created) {
						SetFocus(GetDlgItem(window, IDC_INPUT));
					}
					return FALSE;
				}

				case IDC_SQUADMSG: {
					WideWstring text;
					HWND input = GetDlgItem(window, IDC_INPUT);
					Get_Control_Wide_Text(input, &text);
					SendMessage(input, OD_SETTEXTW, 0, (LPARAM)L"");
					SetFocus(input);
					if (g_OwnSquadID) {
						User user;
						memset(&user, 0, sizeof(user));
						strcpy((char *)user.name, "0");
						g_pChat->RequestPrivateUnicodeMessage(&user, text.get());
					} else {
						PMessagePrintf(-1, StringTable::LoadString("TXT_NOSQUAD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x326C));
					}
					return FALSE;
				}

				case IDC_CLAN:
					Open_Battleclans_Page();
					SetFocus(GetDlgItem(window, IDC_INPUT));
					return FALSE;

				case IDC_LOBBY_PLAYBUDDY:
					Session.WOLWelcomeChoice = WOL_CHOICE_PLAY_BUDDY;
					Session.WOLReturnChoice = WOL_CHOICE_CUSTOM_MATCH;
					Set_Dialog_Waiting(window);
					SetEvent(g_WaitEventHandles[EV_EXIT]);
					return FALSE;

				case IDC_GAMESORT_ALPHA:
					g_GameChannelListSortMode = (g_GameChannelListSortMode == GAMESORT_ALPHA);
					Refresh_Game_List();
					return FALSE;

				case IDC_GAMESORT_PING:
					g_GameChannelListSortMode = (g_GameChannelListSortMode == GAMESORT_PING) ? GAMESORT_PING_REVERSED : GAMESORT_PING;
					Refresh_Game_List();
					return FALSE;

				case IDC_GAMESORT_RESLOCK:
					if (g_GameChannelListSortMode == GAMESORT_RESOLUTION) {
						g_GameChannelListSortMode = GAMESORT_RESOLUTION_REVERSED;
					} else if (g_GameChannelListSortMode == GAMESORT_RESOLUTION_REVERSED) {
						g_GameChannelListSortMode = GAMESORT_OBSERVER;
					} else if (g_GameChannelListSortMode == GAMESORT_OBSERVER) {
						g_GameChannelListSortMode = GAMESORT_OBSERVER_REVERSED;
					} else {
						g_GameChannelListSortMode = GAMESORT_RESOLUTION;
					}
					Refresh_Game_List();
					return FALSE;

				case IDC_GAMES: {
					bool dblclk = false;
					switch (HIWORD(wparam)) {
						case LBN_SELCHANGE:
							break;

						case LBN_DBLCLK:
							dblclk = true;
							break;

						default:
							return FALSE;
					}
					int index = SendMessage((HWND)lparam, LB_GETCURSEL, 0, 0);
					int extra = -1;
					bool joinable = false;
					if (index != LB_ERR) {
						extra = SendMessage((HWND)lparam, LB_GETITEMDATA, index, 0);
						if (extra >= 0 && extra < g_GameChannelList.length()) {
							Channel chan;
							memset(&chan, 0, sizeof(chan));
							g_GameChannelList.get(chan, extra);
							if (g_LastSelectedGameIndex == -1) {
								g_LastSelectedGameName[0] = 0;
							}
							int changed = strcmp(g_LastSelectedGameName, (char *)chan.name);
							joinable = Can_Join_Channel(&chan, dblclk || changed != 0, Game::ObserverMode != 0);
							strcpy(g_LastSelectedGameName, (char *)chan.name);
							if (joinable && dblclk) {
								EnableWindow(GetDlgItem(window, IDC_NEWCHAN), FALSE);
								EnableWindow(GetDlgItem(window, IDC_JOINLEAVE), FALSE);
								SendMessage(GetDlgItem(window, IDC_GAMES), LB_SETCURSEL, -1, 0);
								EnableWindow(GetDlgItem(window, IDC_LOBBY_PLAYBUDDY), FALSE);
								EnableWindow(GetDlgItem(window, IDC_CLAN), FALSE);
								EnableWindow(GetDlgItem(window, IDC_TOURNAMENT), FALSE);
								EnableWindow(GetDlgItem(window, IDC_NEWS), FALSE);
								EnableWindow(GetDlgItem(window, IDC_OPTIONBTN), FALSE);
								EnableWindow(GetDlgItem(window, IDC_PAGE), FALSE);
								EnableWindow(GetDlgItem(window, IDC_BACK), FALSE);
								if (Join_Game_Channel(&chan, Game::ObserverMode == 1)) {
									OwnerDraw::DrawCampaignMenuTransition(window, false);
									Darken_Surface(NULL, true);
									ShowWindow(window, SW_HIDE);
									OwnerDraw::SetUserData2(window, TRUE);
								}
								EnableWindow(GetDlgItem(window, IDC_NEWCHAN), TRUE);
								EnableWindow(GetDlgItem(window, IDC_LOBBY_PLAYBUDDY), TRUE);
								EnableWindow(GetDlgItem(window, IDC_CLAN), TRUE);
								EnableWindow(GetDlgItem(window, IDC_TOURNAMENT), TRUE);
								EnableWindow(GetDlgItem(window, IDC_NEWS), TRUE);
								EnableWindow(GetDlgItem(window, IDC_OPTIONBTN), TRUE);
								EnableWindow(GetDlgItem(window, IDC_PAGE), TRUE);
								EnableWindow(GetDlgItem(window, IDC_BACK), TRUE);
							}
						} else {
							g_LastSelectedGameName[0] = 0;
						}
					}
					int selected = SendMessage((HWND)lparam, LB_GETCURSEL, 0, 0);
					if (!g_GameListResetPending || selected != LB_ERR) {
						g_LastSelectedGameIndex = extra;
					}
					if (g_GameListResetPending && selected == LB_ERR) {
						g_GameListResetPending = 0;
					}
					HWND join_button = GetDlgItem(window, IDC_JOINLEAVE);
					EnableWindow(join_button, joinable);
					return FALSE;
				}

				case IDC_OBSERVER_ICON:
				case IDC_OBSERVER_CHECK: {
					int checked = 0;
					HWND item = GetDlgItem(window, IDC_OBSERVER_CHECK);
					if (item) {
						checked = SendMessage(item, BM_GETCHECK, 0, 0);
					}
					if (LOWORD(wparam) == IDC_OBSERVER_ICON) {
						checked = !checked;
					}
					Game::ObserverMode = checked;
					Update_Observer_Buttons(NULL);
					return FALSE;
				}

				case IDC_GAMESORT_PASSWORD:
					g_GameChannelListSortMode = (g_GameChannelListSortMode == GAMESORT_PASSWORD) ? GAMESORT_PASSWORD_REVERSED : GAMESORT_PASSWORD;
					Refresh_Game_List();
					return FALSE;

				case IDC_TOURNAMENT:
					Open_Ladder_Page();
					SetFocus(GetDlgItem(window, IDC_INPUT));
					break;

				case IDC_NEWS:
					Open_News_Page();
					SetFocus(GetDlgItem(window, IDC_INPUT));
					break;

				case IDC_GAMESORT_GAMETYPE:
					if (g_GameChannelListSortMode == GAMESORT_NORMAL) {
						g_GameChannelListSortMode = GAMESORT_TOURNAMENT;
						Refresh_Game_List();
					} else if (g_GameChannelListSortMode == GAMESORT_NORMAL_REVERSED) {
						g_GameChannelListSortMode = GAMESORT_TOURNAMENT;
						Refresh_Game_List();
					} else if (g_GameChannelListSortMode == GAMESORT_TOURNAMENT) {
						g_GameChannelListSortMode = GAMESORT_BATTLECLAN;
						Refresh_Game_List();
					} else if (g_GameChannelListSortMode == GAMESORT_TOURNAMENT_REVERSED) {
						g_GameChannelListSortMode = GAMESORT_BATTLECLAN;
						Refresh_Game_List();
					} else {
						g_GameChannelListSortMode = GAMESORT_NORMAL;
						Refresh_Game_List();
					}
					return FALSE;

				case IDC_PLAYERSORT_ALPHA:
					if (g_UserListSortMode == USERSORT_NAME) {
						g_UserListSortMode = USERSORT_NAME_REVERSED;
						Sort_Users_By_Name(false);
					} else {
						g_UserListSortMode = USERSORT_NAME;
						Sort_Users_By_Name(true);
					}
					Draw_Player_List(0, true);
					return FALSE;

				case IDC_PLAYERSORT_RANK:
					if (g_UserListSortMode == USERSORT_RANK) {
						g_UserListSortMode = USERSORT_RANK_REVERSED;
						Sort_Users_By_Rank(false);
					} else {
						g_UserListSortMode = USERSORT_RANK;
						Sort_Users_By_Rank(true);
					}
					Draw_Player_List(0, true);
					return FALSE;

				case IDC_PLAYERSORT_CLAN:
					if (g_UserListSortMode == USERSORT_SQUAD) {
						g_UserListSortMode = USERSORT_SQUAD_REVERSED;
						Sort_Users_By_Squad(false);
					} else {
						g_UserListSortMode = USERSORT_SQUAD;
						Sort_Users_By_Squad(true);
					}
					Draw_Player_List(0, true);
					return FALSE;

				default:
					return FALSE;
			}
			break;

		case WM_SETFOCUS:
			SetFocus(GetDlgItem(window, IDC_INPUT));
			return FALSE;

		case OD_SUBCLASSED:
			Update_Observer_Buttons(window);
			SendDlgItemMessage(window, IDC_ACTION, OD_SETIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("wodact.pcx", NULL));
			SendDlgItemMessage(window, IDC_ACTION, OD_SETALTIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("wouact.pcx", NULL));
			SendDlgItemMessage(window, IDC_REFCHAN, OD_SETIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("wouref.pcx", NULL));
			SendDlgItemMessage(window, IDC_REFCHAN, OD_SETALTIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("wodref.pcx", NULL));
			SendDlgItemMessage(window, IDC_GAMESORT_GAMETYPE, OD_SETIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("woluclan.pcx", NULL));
			SendDlgItemMessage(window, IDC_GAMESORT_GAMETYPE, OD_SETALTIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("woldclan.pcx", NULL));
			SendDlgItemMessage(window, IDC_GAMESORT_PASSWORD, OD_SETIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("wolupriv.pcx", NULL));
			SendDlgItemMessage(window, IDC_GAMESORT_PASSWORD, OD_SETALTIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("woldpriv.pcx", NULL));
			SendDlgItemMessage(window, IDC_GAMESORT_RESLOCK, OD_SETIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("wolurslkob.pcx", NULL));
			SendDlgItemMessage(window, IDC_GAMESORT_RESLOCK, OD_SETALTIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("woldrslkob.pcx", NULL));
			g_Col_ChanIcon = 2;
			g_Col_ChanPrivate = 19;
			g_Col_GameObserver = 36;
			g_Col_ChanName = 53;
			g_Col_PingTime = 200;
			SendDlgItemMessage(window, IDC_GAMES, OD_ADDCOLUMN, g_Col_PingTime - g_Col_ChanName, g_Col_ChanName);
			SendDlgItemMessage(window, IDC_GAMES, OD_ADDCOLUMN, 0, g_Col_ChanIcon);
			SendDlgItemMessage(window, IDC_GAMES, OD_ADDCOLUMN, 0, g_Col_ChanPrivate);
			SendDlgItemMessage(window, IDC_GAMES, OD_ADDCOLUMN, 0, g_Col_PingTime);
			SendDlgItemMessage(window, IDC_GAMES, OD_ADDCOLUMN, 0, g_Col_GameObserver);
			g_Col_LobbyName = 2;
			SendDlgItemMessage(window, IDC_CHANNELS, OD_ADDCOLUMN, 0, g_Col_LobbyName);
			g_Col_Chanop = 2;
			g_Col_RankHundreds = 18;
			g_Col_RankTens = 26;
			g_Col_RankUnits = 34;
			g_Col_Coop = 44;
			g_Col_RankImage = 61;
			g_Col_Username = 78;
			g_Col_Rank = 240;
			g_Col_Squad = 170;
			SendDlgItemMessage(window, IDC_USERS, OD_ADDCOLUMN, g_Col_Rank - g_Col_Username, g_Col_Username);
			SendDlgItemMessage(window, IDC_USERS, OD_ADDCOLUMN, 0, g_Col_Chanop);
			SendDlgItemMessage(window, IDC_USERS, OD_ADDCOLUMN, 0, g_Col_Rank);
			SendDlgItemMessage(window, IDC_USERS, OD_ADDCOLUMN, 0, g_Col_RankHundreds);
			SendDlgItemMessage(window, IDC_USERS, OD_ADDCOLUMN, 0, g_Col_RankTens);
			SendDlgItemMessage(window, IDC_USERS, OD_ADDCOLUMN, 0, g_Col_RankUnits);
			SendDlgItemMessage(window, IDC_USERS, OD_ADDCOLUMN, 0, g_Col_Coop);
			SendDlgItemMessage(window, IDC_USERS, OD_ADDCOLUMN, 0, g_Col_RankImage);
			SendDlgItemMessage(window, IDC_USERS, OD_ADDCOLUMN, g_Col_Rank - g_Col_Squad, g_Col_Squad);
			Refresh_Lobby_List();
			Refresh_Game_List();
			Draw_Player_List(0, false);
			SetFocus(GetDlgItem(window, IDC_INPUT));
			SetTimer(window, LOBBY_GAMES_TIMER, 30000, NULL);
			SetTimer(window, LOBBY_CHANNELS_TIMER, 53000, NULL);
			return FALSE;

		case OD_GETITEMTIPTEXT: {
			TooltipRequest * request = (TooltipRequest *)lparam;
			if (request) {
				switch (GetDlgCtrlID(request->Window)) {
					case IDC_GAMES:
						request->Text = Game_List_Row_Text(request->Window, request->Index);
						break;

					case IDC_USERS:
						request->Text = User_List_Row_Text(request->Window, request->Index);
						break;
				}
			}
			return FALSE;
		}

		case OD_MOVEOUTDONE:
			ShowWindow(window, SW_HIDE);
			OwnerDraw::SetUserData2(window, TRUE);
			return FALSE;

		default:
			return FALSE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x0078D120
BOOL CALLBACK WOL_Find_Page_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	User user;
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	switch (message) {
		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_NAME: {
					Wstring name;
					Get_Control_Text((HWND)lparam, &name);
					WideWstring text;
					Get_Control_Wide_Text(GetDlgItem(window, IDC_INPUT), &text);
					EnableWindow(GetDlgItem(window, IDC_PAGE), name.length() > 0 && text.length() > 0);
					g_FindPageLastControl = IDC_NAME;
					HWND item = GetDlgItem(window, IDC_STATUS);
					if (item) {
						SendMessage(item, OD_SETTEXTW, 0, (LPARAM)L"");
					}
					return FALSE;
				}

				case IDC_INPUT: {
					WideWstring text = Limit_Name_Text((HWND)lparam);
					Wstring name;
					Get_Control_Text(GetDlgItem(window, IDC_NAME), &name);
					EnableWindow(GetDlgItem(window, IDC_PAGE), text.length() > 0 && name.length() > 0);
					if (g_FindPageLastControl == IDC_NAME) {
						if (g_pChat) {
							User userL;
							memset(&userL, 0, sizeof(userL));
							strcpy((char *)userL.name, name.get());
							g_pChat->RequestFind(&userL);
						}
						HWND item = GetDlgItem(window, IDC_STATUS);
						if (item) {
							SendMessage(item, OD_SETTEXTW, 0, (LPARAM)L"");
						}
					}
					g_FindPageLastControl = IDC_INPUT;
					return FALSE;
				}

				case IDCANCEL:
					WS_Destroy_Dialog(window, IDCANCEL);
					return FALSE;

				case IDC_PAGE: {
					if (g_FindPageLastControl == IDC_NAME) {
						if (g_pChat) {
							HWND item = GetDlgItem(window, IDC_NAME);
							if (item) {
								char name[MAX_USERNAME_LEN];
								SendMessage(item, OD_GETTEXT, MAX_USERNAME_LEN, (LPARAM)name);
								name[MAX_USERNAME_LEN - 1] = 0;
								memset(&user, 0, sizeof(user));
								strcpy((char *)user.name, name);
								g_pChat->RequestFind(&user);
							}
						}
						HWND item = GetDlgItem(window, IDC_STATUS);
						if (item) {
							SendMessage(item, OD_SETTEXTW, 0, (LPARAM)L"");
						}
					}
					g_FindPageLastControl = IDC_PAGE;
					HWND input = GetDlgItem(window, IDC_INPUT);
					WideWstring text = Limit_Name_Text(input);
					SendMessage(input, OD_SETTEXTW, 0, (LPARAM)L"");
					EnableWindow(GetDlgItem(window, IDC_PAGE), FALSE);
					SetFocus(input);
					if (!g_pChat) {
						return FALSE;
					}
					{
						Wstring name;
						Get_Control_Text(GetDlgItem(window, IDC_NAME), &name);
						name.truncate((unsigned int)9);
						User userL;
						strcpy((char *)userL.name, name.get());
						if (text.length() > 0 && strlen((char *)userL.name) != 0) {
							bool muted = false;
							if (Is_Multiplayer_Observer()) {
								for (int i = 0; i < Session.Players.Count(); i++) {
									NodeNameType * who = Session.Players[i];
									if (stricmp(Wide_To_Narrow(who->Name), (char *)userL.name) == 0) {
										muted = true;
										break;
									}
								}
							}
							if (muted) {
								SMessagePrintf(-1, StringTable::LoadString("TXT_OBSERVER_CANT_PAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3746));
							} else {
								g_pChat->RequestUnicodePage(&userL, text.get());
								wchar_t * body = text.get();
								SMessagePrintf(ColorMe, L"[%hs] %s", g_NickName.c_str(), body);
							}
						} else if (strlen((char *)userL.name) == 0) {
							SMessagePrintf(-1, StringTable::LoadString("TXT_NAME_ERROR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3752));
						} else {
							SMessagePrintf(-1, StringTable::LoadString("TXT_ENTER_MESSAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3754));
						}
					}
					return FALSE;
				}

				case IDC_SQUADPAGE:
					if (g_pChat) {
						if (g_OwnSquadID == 0) {
							SMessagePrintf(-1, StringTable::LoadString("TXT_NOSQUAD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3760));
							return FALSE;
						}
						WideWstring text;
						HWND input = GetDlgItem(window, IDC_INPUT);
						Get_Control_Wide_Text(input, &text);
						SendMessage(input, OD_SETTEXTW, 0, (LPARAM)L"");
						SetFocus(input);
						strcpy((char *)user.name, "0");
						if (text.length() > 0) {
							g_pChat->RequestUnicodePage(&user, text.get());
						} else {
							SMessagePrintf(-1, StringTable::LoadString("TXT_ENTER_MESSAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3773));
						}
						return FALSE;
					}
					break;

				case IDC_FIND:
					if (g_pChat) {
						char name[64];
						memset(name, 0, sizeof(name));
						SendDlgItemMessage(window, IDC_NAME, OD_GETTEXT, 60, (LPARAM)name);
						name[MAX_USERNAME_LEN - 1] = 0;
						strcpy((char *)user.name, name);
						if (strlen((char *)user.name) != 0) {
							g_pChat->RequestFind(&user);
							return FALSE;
						}
						SMessagePrintf(-1, StringTable::LoadString("TXT_NAME_ERROR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3700));
						return FALSE;
					}
					break;
			}
			break;

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return FALSE;

		case OD_SUBCLASSED: {
			SendDlgItemMessage(window, IDC_NAME, EM_LIMITTEXT, MAX_USERNAME_LEN - 1, 0);
			HWND item = GetDlgItem(window, IDC_NAME);
			SendMessage(item, OD_SETASCIIONLY, TRUE, 0);
			item = GetDlgItem(window, IDC_NAME);
			SendMessage(item, OD_SETTEXT, 0, (LPARAM)"");
			if (g_PageReplyTimer > 0) {
				item = GetDlgItem(window, IDC_NAME);
				SendMessage(item, OD_SETTEXT, 0, (LPARAM)g_LastPagerName);
				SetFocus(GetDlgItem(window, IDC_INPUT));
				g_PageReplyTimer = 0;
			}
			return FALSE;
		}

		case OD_TABPRESSED:
			Focus_Next_Tab_Item((HWND)lparam, wparam != 0);
			if ((HWND)lparam == GetDlgItem(window, IDC_NAME)) {
				if (g_pChat) {
					char name[MAX_USERNAME_LEN];
					SendMessage((HWND)lparam, OD_GETTEXT, MAX_USERNAME_LEN, (LPARAM)name);
					name[MAX_USERNAME_LEN - 1] = 0;
					memset(&user, 0, sizeof(user));
					strcpy((char *)user.name, name);
					g_pChat->RequestFind(&user);
				}
				HWND item = GetDlgItem(window, IDC_STATUS);
				if (item) {
					SendMessage(item, OD_SETTEXTW, 0, (LPARAM)L"");
				}
				g_FindPageLastControl = IDC_INPUT;
			}
			break;

		case OD_ENTERPRESSED:
			PostMessage(GetDlgItem(window, IDC_PAGE), BM_CLICK, 0, 0);
			break;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x0078DA30
BOOL CALLBACK WOL_Download_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == WM_INITDIALOG && lparam) {
		SetWindowLong(window, DWL_USER, ((int *)lparam)[1]);
	}
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	switch (message) {
		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDCANCEL:
					g_pDownload->Abort();
					WS_Destroy_Dialog(window, IDCANCEL);
					break;

				default:
					return FALSE;
			}
			break;

		case WM_INITDIALOG:
			break;

		case WOL_DOWNLOAD_COMPLETE:
			WS_Destroy_Dialog(window, IDOK);
			break;

		case WOL_DOWNLOAD_FAILED:
			ODMessageBox(StringTable::LoadString("TXT_DOWNLOAD_FAILED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3959), MB_OK, Wait_Callback_Thunk, false);
			g_pDownload->Abort();
			WS_Destroy_Dialog(window, IDCANCEL);
			break;

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_ERASEBKGND:
			break;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return FALSE;

		default:
			return FALSE;
	}
	return TRUE;
}

// FUNCTION: GAMEMD 0x0078DB70
BOOL CALLBACK WOL_New_Game_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == WM_INITDIALOG && lparam) {
		SetWindowLong(window, DWL_USER, ((int *)lparam)[1]);
	}
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	CreateGameDialogControl * control = (CreateGameDialogControl *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case WM_ERASEBKGND:
			return TRUE;

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDCANCEL:
					control->F1(window, IDCANCEL);
					return FALSE;

				case IDOK:
					{
						g_MaxPlayers = 7;
						Wstring text;
						Get_Control_Text(GetDlgItem(window, IDC_WOL_PASSWORD), &text);
						control->Text = text;
						control->F1(window, IDOK);
					}
					return FALSE;

				case IDC_NEWGAME_TOURNAMENT:
					if (SendDlgItemMessage(window, IDC_NEWGAME_TOURNAMENT, BM_GETCHECK, 0, 0) == BST_CHECKED) {
						SendDlgItemMessage(window, IDC_NEWGAME_BATTLECLAN, BM_SETCHECK, BST_UNCHECKED, 0);
						control->BattleClan = false;
						control->Tournament = true;
					} else {
						control->Tournament = false;
					}
					return FALSE;

				case IDC_NEWGAME_BATTLECLAN:
					if (SendDlgItemMessage(window, IDC_NEWGAME_BATTLECLAN, BM_GETCHECK, 0, 0) == BST_CHECKED) {
						SendDlgItemMessage(window, IDC_NEWGAME_TOURNAMENT, BM_SETCHECK, BST_UNCHECKED, 0);
						control->BattleClan = true;
						control->Tournament = false;
					} else {
						control->BattleClan = false;
					}
					return FALSE;

				case IDC_NEWGAME_1ON1:
					if (IsDlgButtonChecked(window, IDC_NEWGAME_2ON2)) {
						CheckDlgButton(window, IDC_NEWGAME_2ON2, BST_UNCHECKED);
					} else {
						CheckDlgButton(window, IDC_NEWGAME_1ON1, BST_CHECKED);
					}
					return FALSE;

				case IDC_WOL_PASSWORD:
					if (lparam) {
						Wstring text;
						Get_Control_Text((HWND)lparam, &text);
						EnableWindow(GetDlgItem(window, IDOK), !text.containsAny(" ,;"));
					}
					return FALSE;
				case IDC_NEWGAME_2ON2:
					if (IsDlgButtonChecked(window, IDC_NEWGAME_1ON1)) {
						CheckDlgButton(window, IDC_NEWGAME_1ON1, BST_UNCHECKED);
					} else {
						CheckDlgButton(window, IDC_NEWGAME_2ON2, BST_CHECKED);
					}
					return FALSE;

				case IDC_LIMITRES:
					control->LimitResolution = SendMessage((HWND)lparam, BM_GETCHECK, 0, 0) == BST_CHECKED;
					return FALSE;

				case IDC_OBSERVE:
					control->Observer = SendMessage((HWND)lparam, BM_GETCHECK, 0, 0) == BST_CHECKED;
					return FALSE;

			}
			break;

		case OD_SUBCLASSED:
			{
				HWND edit = GetDlgItem(window, IDC_WOL_PASSWORD);
				SendMessage(edit, OD_SETASCIIONLY, TRUE, 0);
				edit = GetDlgItem(window, IDC_WOL_PASSWORD);
				SendMessage(edit, OD_SETTEXT, 0, (LPARAM)"");
				SendDlgItemMessage(window, IDC_WOL_PASSWORD, EM_LIMITTEXT, MAX_PASSWORD_LEN - 1, 0);
				Focus_Dialog_Item(window, IDC_WOL_PASSWORD);
				CheckDlgButton(window, IDC_NEWGAME_TOURNAMENT, control->Tournament != false);
				CheckDlgButton(window, IDC_NEWGAME_BATTLECLAN, control->BattleClan != false);
				if (!(Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) && g_OwnSquadID < 1) {
					EnableWindow(GetDlgItem(window, IDC_NEWGAME_BATTLECLAN), FALSE);
				}
				HWND box = GetDlgItem(window, IDC_LIMITRES);
				bool big = Options.ScreenWidth >= 0x400;
				EnableWindow(box, !big);
				SendMessage(box, BM_SETCHECK, (control->LimitResolution && !big) ? BST_CHECKED : BST_UNCHECKED, 0);
				HWND box2 = GetDlgItem(window, IDC_OBSERVE);
				SendMessage(box2, BM_SETCHECK, control->Observer != false, 0);
			}
			break;

		case OD_ENTERPRESSED:
			PostMessage(GetDlgItem(window, IDOK), BM_CLICK, 0, 0);
			break;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x0078E030
BOOL CALLBACK WOL_Password_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == WM_INITDIALOG && lparam) {
		SetWindowLong(window, DWL_USER, ((int *)lparam)[1]);
	}
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	WonlineStringDialogControl * control = (WonlineStringDialogControl *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_WOL_PASSWORD:
					if (lparam) {
						Wstring text;
						Get_Control_Text((HWND)lparam, &text);
						EnableWindow(GetDlgItem(window, IDOK), !text.containsAny(" ,;"));
					}
					return FALSE;

				case IDCANCEL:
					control->F1(window, IDCANCEL);
					return FALSE;

				case IDOK:
					{
						Wstring text;
						Get_Control_Text(GetDlgItem(window, IDC_WOL_PASSWORD), &text);
						control->Text = text;
						control->F1(window, IDOK);
					}
					return FALSE;
			}
			break;

		case OD_SUBCLASSED:
			{
				HWND edit = GetDlgItem(window, IDC_WOL_PASSWORD);
				SendMessage(edit, OD_SETASCIIONLY, TRUE, 0);
				edit = GetDlgItem(window, IDC_WOL_PASSWORD);
				SendMessage(edit, OD_SETTEXT, 0, (LPARAM)"");
				SendDlgItemMessage(window, IDC_WOL_PASSWORD, EM_LIMITTEXT, MAX_PASSWORD_LEN - 1, 0);
				Focus_Dialog_Item(window, IDC_WOL_PASSWORD);
			}
			break;

		case OD_ENTERPRESSED:
			PostMessage(GetDlgItem(window, IDOK), BM_CLICK, 0, 0);
			break;
	}
	return FALSE;
}

namespace OwnerDraw { int __fastcall GetDialogID(HWND dialog); }

extern int g_PlayerBirthMonthIndex;
extern int g_PlayerBirthDay;
extern int g_PlayerBirthYear;
extern int g_WOLNewAccountNewsletterOptIn;

// FUNCTION: GAMEMD 0x0078E230
BOOL CALLBACK WOL_Begin_Nick_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message) {
		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDOK:
					{
						g_WOLUserAccountEmail.clear();
						HWND item = GetDlgItem(window, IDC_EMAIL);
						if (item) {
							Get_Control_Text(item, &g_WOLUserAccountEmail);
						}
						g_BirthDateMonthText.clear();
						item = GetDlgItem(window, IDC_BMONTH);
						if (item) {
							Get_Control_Text(item, &g_BirthDateMonthText);
							if (stricmp(g_BirthDateMonthText.get(), Wide_To_Narrow(StringTable::LoadString("TXT_JANUARY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3ADF))) == 0) {
								g_PlayerBirthMonthIndex = 0;
							} else if (stricmp(g_BirthDateMonthText.get(), Wide_To_Narrow(StringTable::LoadString("TXT_FEBRUARY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AE1))) == 0) {
								g_PlayerBirthMonthIndex = 1;
							} else if (stricmp(g_BirthDateMonthText.get(), Wide_To_Narrow(StringTable::LoadString("TXT_MARCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AE3))) == 0) {
								g_PlayerBirthMonthIndex = 2;
							} else if (stricmp(g_BirthDateMonthText.get(), Wide_To_Narrow(StringTable::LoadString("TXT_APRIL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AE5))) == 0) {
								g_PlayerBirthMonthIndex = 3;
							} else if (stricmp(g_BirthDateMonthText.get(), Wide_To_Narrow(StringTable::LoadString("TXT_MAY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AE7))) == 0) {
								g_PlayerBirthMonthIndex = 4;
							} else if (stricmp(g_BirthDateMonthText.get(), Wide_To_Narrow(StringTable::LoadString("TXT_JUNE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AE9))) == 0) {
								g_PlayerBirthMonthIndex = 5;
							} else if (stricmp(g_BirthDateMonthText.get(), Wide_To_Narrow(StringTable::LoadString("TXT_JULY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AEB))) == 0) {
								g_PlayerBirthMonthIndex = 6;
							} else if (stricmp(g_BirthDateMonthText.get(), Wide_To_Narrow(StringTable::LoadString("TXT_AUGUST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AED))) == 0) {
								g_PlayerBirthMonthIndex = 7;
							} else if (stricmp(g_BirthDateMonthText.get(), Wide_To_Narrow(StringTable::LoadString("TXT_SEPTEMBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AEF))) == 0) {
								g_PlayerBirthMonthIndex = 8;
							} else if (stricmp(g_BirthDateMonthText.get(), Wide_To_Narrow(StringTable::LoadString("TXT_OCTOBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AF1))) == 0) {
								g_PlayerBirthMonthIndex = 9;
							} else if (stricmp(g_BirthDateMonthText.get(), Wide_To_Narrow(StringTable::LoadString("TXT_NOVEMBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AF3))) == 0) {
								g_PlayerBirthMonthIndex = 10;
							} else if (stricmp(g_BirthDateMonthText.get(), Wide_To_Narrow(StringTable::LoadString("TXT_DECEMBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AF5))) == 0) {
								g_PlayerBirthMonthIndex = 11;
							}
						} else {
							g_PlayerBirthMonthIndex = 0;
						}
						g_BirthDateDayText.clear();
						item = GetDlgItem(window, IDC_BDAY);
						if (item) {
							Get_Control_Text(item, &g_BirthDateDayText);
							g_PlayerBirthDay = atol(g_BirthDateDayText.get());
						}
						g_BirthDateYearText.clear();
						item = GetDlgItem(window, IDC_BYEAR);
						if (item) {
							Get_Control_Text(item, &g_BirthDateYearText);
							g_PlayerBirthYear = atol(g_BirthDateYearText.get());
						}
						g_WOLNewAccountNewsletterOptIn = 0;
						item = GetDlgItem(window, IDC_NEWSLETTER);
						if (item) {
							g_WOLNewAccountNewsletterOptIn = SendMessage(item, BM_GETCHECK, 0, 0);
						}
						WS_Destroy_Dialog(window, IDOK);
					}
					return FALSE;

				case IDCANCEL:
					WS_Destroy_Dialog(window, IDCANCEL);
					return FALSE;

				case IDC_PRIVACY:
					ViewHTML("http://privacypolicy.westwood.com", 0);
					return FALSE;
			}
			return FALSE;

		case OD_SUBCLASSED:
			{
				HWND item = GetDlgItem(window, IDC_EMAIL);
				SendMessage(item, OD_SETASCIIONLY, TRUE, 0);
				SendMessage(GetDlgItem(window, IDC_BDAY), EM_LIMITTEXT, 2, 0);
				SendMessage(GetDlgItem(window, IDC_BYEAR), EM_LIMITTEXT, 4, 0);
				SetFocus(GetDlgItem(window, IDC_BDAY));
				HWND combo = GetDlgItem(window, IDC_BMONTH);
				Clear_ComboBox(combo);
				SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_JANUARY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B3A));
				SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_FEBRUARY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B3B));
				SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_MARCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B3C));
				SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_APRIL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B3D));
				SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_MAY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B3E));
				SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_JUNE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B3F));
				SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_JULY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B40));
				SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_AUGUST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B41));
				SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_SEPTEMBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B42));
				SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_OCTOBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B43));
				SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_NOVEMBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B44));
				SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_DECEMBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B45));
				SendDlgItemMessage(window, IDC_BMONTH, CB_SETCURSEL, 0, 0);
				SendMessage(window, OD_SETTOP, 0, TRUE);
			}
			return FALSE;

		case OD_TABPRESSED:
			Focus_Next_Tab_Item((HWND)lparam, wparam != 0);
			return FALSE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x0078E950
BOOL CALLBACK WOL_New_Nick_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message) {
		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDOK:
					{
						int mode = OwnerDraw::GetDialogID(window);
						g_WOLRegistrationNick.clear();
						HWND item = GetDlgItem(window, IDC_NICKNAME);
						if (item) {
							Get_Control_Text(item, &g_WOLRegistrationNick);
						}
						g_WOLRegistrationPassword.clear();
						item = GetDlgItem(window, IDC_WOL_PASSWORD);
						if (item) {
							Get_Control_Text(item, &g_WOLRegistrationPassword);
						}
						g_WOLRegistrationVerify.clear();
						item = GetDlgItem(window, IDC_VERIFY);
						if (item) {
							Get_Control_Text(item, &g_WOLRegistrationVerify);
						}
						if (mode == IDD_WOL_NEWNICK_CONSENT) {
							g_WOLRegistrationParentEmail.clear();
							item = GetDlgItem(window, IDC_CONSENT_PARENT_EMAIL);
							if (item) {
								Get_Control_Text(item, &g_WOLRegistrationParentEmail);
								WS_Destroy_Dialog(window, IDOK);
								return FALSE;
							}
						} else if (mode == IDD_WOL_NEWNICK_NEWSLETTER) {
							g_WOLRegistrationShareInfo = 0;
							item = GetDlgItem(window, IDC_NEWSLETTER_CONSENT);
							if (item) {
								g_WOLRegistrationShareInfo = SendMessage(item, BM_GETCHECK, 0, 0);
							}
						}
						WS_Destroy_Dialog(window, IDOK);
					}
					return FALSE;

				case IDCANCEL:
					WS_Destroy_Dialog(window, IDCANCEL);
					return FALSE;
			}
			break;

		case OD_SUBCLASSED:
			{
				HWND item = GetDlgItem(window, IDC_NICKNAME);
				SendMessage(item, OD_SETASCIIONLY, TRUE, 0);
				item = GetDlgItem(window, IDC_WOL_PASSWORD);
				SendMessage(item, OD_SETASCIIONLY, TRUE, 0);
				item = GetDlgItem(window, IDC_VERIFY);
				SendMessage(item, OD_SETASCIIONLY, TRUE, 0);
				item = GetDlgItem(window, IDC_CONSENT_PARENT_EMAIL);
				SendMessage(item, OD_SETASCIIONLY, TRUE, 0);
				SendMessage(GetDlgItem(window, IDC_NICKNAME), EM_LIMITTEXT, MAX_USERNAME_LEN - 1, 0);
				SendMessage(GetDlgItem(window, IDC_WOL_PASSWORD), EM_LIMITTEXT, MAX_PASSWORD_LEN - 1, 0);
				SendMessage(GetDlgItem(window, IDC_VERIFY), EM_LIMITTEXT, MAX_PASSWORD_LEN - 1, 0);
				Focus_Dialog_Item(window, IDC_NICKNAME);
			}
			break;

		case OD_TABPRESSED:
			g_NewNickTabCount++;
			Focus_Next_Tab_Item((HWND)lparam, wparam != 0);
			return FALSE;
	}
	return FALSE;
}

extern int g_DialogAllowPage;
extern int g_DialogAllowFind;
extern int g_DialogLangFilter;
extern int g_DialogMusic;
extern int g_DialogDisplayAsian;
extern int g_DialogDisplayLatin;
extern int g_DialogBuddyDisplayState;
extern int * g_OptionsData;
namespace OwnerDraw {
	void __fastcall DrawCampaignMenuTransition(HWND window, bool reverse);
}
void Load_WOL_Sound_Options_Art(void);
void Free_WOL_Sound_Options_Art(void);
#include "sounddlg.h"

// FUNCTION: GAMEMD 0x0078EBC0
BOOL CALLBACK WOL_Options_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	bool play;
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	switch (message) {
		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_DESTROY:
			GameActive = true;
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDCANCEL:
					delete g_OptionsData;
					g_OptionsData = NULL;
					WS_Destroy_Dialog(window, IDCANCEL);
					return FALSE;

				case IDOK:
					{
						HWND item;
						g_DialogAllowPage = 0;
						item = GetDlgItem(window, IDC_PAGEME);
						if (item) {
							g_DialogAllowPage = SendMessage(item, BM_GETCHECK, 0, 0);
						}
						g_DialogAllowFind = 0;
						item = GetDlgItem(window, IDC_FINDME);
						if (item) {
							g_DialogAllowFind = SendMessage(item, BM_GETCHECK, 0, 0);
						}
						g_DialogLangFilter = 0;
						item = GetDlgItem(window, IDC_LANGFILT);
						if (item) {
							g_DialogLangFilter = SendMessage(item, BM_GETCHECK, 0, 0);
						}
						g_DialogMusic = 0;
						item = GetDlgItem(window, IDC_MUSIC);
						if (item) {
							g_DialogMusic = SendMessage(item, BM_GETCHECK, 0, 0);
						}
						item = GetDlgItem(window, IDC_LOBGAME);
						if (item) {
							g_DialogShowAllChannels = SendMessage(item, BM_GETCHECK, 0, 0);
						}
						g_DialogDisplayAsian = 0;
						item = GetDlgItem(window, IDC_FILTER_ASIAN);
						if (item) {
							g_DialogDisplayAsian = SendMessage(item, BM_GETCHECK, 0, 0);
						}
						g_DialogDisplayLatin = 0;
						item = GetDlgItem(window, IDC_FILTER_NONASIAN);
						if (item) {
							g_DialogDisplayLatin = SendMessage(item, BM_GETCHECK, 0, 0);
						}
						g_DialogBuddyDisplayState = 0;
						item = GetDlgItem(window, IDC_FILTER_BUDDIES);
						if (item) {
							g_DialogBuddyDisplayState = SendMessage(item, BM_GETCHECK, 0, 0);
						}
						g_DialogDisplaySquad = 0;
						item = GetDlgItem(window, IDC_FILTER_CLAN);
						if (item) {
							g_DialogDisplaySquad = SendMessage(item, BM_GETCHECK, 0, 0);
						}
						delete g_OptionsData;
						g_OptionsData = NULL;
						WS_Destroy_Dialog(window, IDOK);
					}
					return FALSE;

				case IDC_MUSIC:
					if (HIWORD(wparam) != 1 && HIWORD(wparam) != 0) {
						return FALSE;
					}
					play = false;
					if (rc == 0) {
						play = SendMessage((HWND)lparam, BM_GETCHECK, 0, 0) == BST_CHECKED;
					}
					if (play) {
						if (!Theme.Still_Playing()) {
							Theme.Stop();
							Theme.Queue_Song(THEME_PICK_ANOTHER);
							return FALSE;
						}
						if (Theme.What_Is_Playing() == Theme.From_Name("INTRO")) {
							Theme.Stop();
							Theme.Queue_Song(THEME_PICK_ANOTHER);
							return FALSE;
						}
					} else {
						Theme.Queue_Song(THEME_QUIET);
						return FALSE;
					}
					return FALSE;

				case IDC_SOUNDOPT:
					OwnerDraw::DrawCampaignMenuTransition(window, false);
					Darken_Surface(NULL, true);
					GameActive = false;
					Load_WOL_Sound_Options_Art();
					SoundControlsClass().Dialog();
					ShowWindow(window, SW_SHOW);
					OwnerDraw::SetUserData2(window, FALSE);
					Free_WOL_Sound_Options_Art();
					return FALSE;
			}
			break;

		case OD_MOVEOUTDONE:
			ShowWindow(window, SW_HIDE);
			OwnerDraw::SetUserData2(window, TRUE);
			return FALSE;

		case OD_SUBCLASSED:
				if (g_AllowPage) {
					SendDlgItemMessage(window, IDC_PAGEME, BM_SETCHECK, BST_CHECKED, 0);
				}
				if (g_AllowFind) {
					SendDlgItemMessage(window, IDC_FINDME, BM_SETCHECK, BST_CHECKED, 0);
				}
				if (g_LangFilter) {
					SendDlgItemMessage(window, IDC_LANGFILT, BM_SETCHECK, BST_CHECKED, 0);
				}
				if (g_LobbyMusic) {
					SendDlgItemMessage(window, IDC_MUSIC, BM_SETCHECK, BST_CHECKED, 0);
				}
				if (g_ShowAllChannels) {
					SendDlgItemMessage(window, IDC_LOBGAME, BM_SETCHECK, BST_CHECKED, 0);
				}
				if (g_DisplayAsian) {
					SendDlgItemMessage(window, IDC_FILTER_ASIAN, BM_SETCHECK, BST_CHECKED, 0);
				}
				if (g_DisplayLatin) {
					SendDlgItemMessage(window, IDC_FILTER_NONASIAN, BM_SETCHECK, BST_CHECKED, 0);
				}
				if (g_WOLDisplayBuddies) {
					SendDlgItemMessage(window, IDC_FILTER_BUDDIES, BM_SETCHECK, BST_CHECKED, 0);
				}
				if (g_WOLDisplaySquad) {
					SendDlgItemMessage(window, IDC_FILTER_CLAN, BM_SETCHECK, BST_CHECKED, 0);
				}
			break;
	}
	return FALSE;
}

int __fastcall Find_Slot_By_Name(wchar_t const * name);

int __fastcall Scenario_Slot_Limit(int index);
bool __fastcall Is_AI_Entry(NodeNameType * slot);

// FUNCTION: GAMEMD 0x0078F000
void Update_Channel_Player_Limit(void)
{
	int count = Scenario_Slot_Limit(Session.Options.ScenarioIndex);
	if (Game::ObserverMode == 1) {
		count++;
	}
	int players = 0;
	int observers = 0;
	int extra = 0;
	int i;
	for (i = 1; i < count; i++) {
		NodeNameType * slot = Session.Slots[i];
		if (slot == LobbyOpenEntry || slot == LobbyObserverEntry) {
			observers++;
		} else if (Is_Real_Player(slot)) {
			players++;
		} else if (Is_AI_Entry(slot)) {
			extra++;
		}
	}
	for (; i < ARRAY_SIZE(Session.Slots); i++) {
		NodeNameType * slot = Session.Slots[i];
		if (slot == LobbyObserverEntry) {
			observers++;
		} else if (Is_Real_Player(slot)) {
			players++;
		}
	}
	if (g_pChat) {
		int total = observers + players + 1;
		Wstring message = Wstring("mode #") + Wstring((char *)g_CurrentChannel.name) + Wstring(" +l ") + Wstring_FromInt(total) + Wstring("\r\n");
		g_pChat->RequestRawMessage(message.get());
		char info[80];
		memset(info, 0, sizeof(info));
		Encode_Channel_ExInfo(info);
		info[40] = 0;
		g_pChat->SetChannelExInfo(info);
		g_pChat->RequestSetPlayerCount(1, total + extra);
	}
}

wchar_t g_PlayerStatsHintText[128];

// FUNCTION: GAMEMD 0x0078F200
wchar_t * __fastcall Player_Info_Tooltip(wchar_t const * name)
{
	Wstring player_name;
	Ladder player_ladder;
	memset(&player_ladder, 0, sizeof(player_ladder));
	player_name.set(Wide_To_Narrow(name));
	player_name.toLower();
	bool player_found = g_ActiveLadder && g_ActiveLadder->getValue(player_name, player_ladder);
	Ladder squad_ladder;
	memset(&squad_ladder, 0, sizeof(squad_ladder));
	Wstring squad_abbreviation;
	User user;
	for (int index = 0; index < g_UserList.length(); ++index) {
		g_UserList.get(user, index);
		if (strcmp((char *)user.name, Wide_To_Narrow(name)) == 0) break;
	}
	bool has_squad = false;
	bool squad_found = false;
	if (strlen((char *)user.squadname) != 0) {
		has_squad = true;
		squad_abbreviation.set((char *)user.squadabbrev);
		squad_abbreviation.toLower();
		if (g_BattleClansLadderDict.getValue(squad_abbreviation, squad_ladder)) squad_found = true;
	}
	if (player_found) {
		if (has_squad) {
			if (squad_found) {
				wchar_t * squad_name = Wide_Text((char const *)user.squadname);
				swprintf(g_PlayerStatsHintText, StringTable::LoadString("TXT_PLAYER_TOOLTIP_R_C_CR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D5C),
					StringTable::LoadString("TXT_RANK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D5C), player_ladder.rung, squad_name, squad_ladder.rung);
			} else {
				wchar_t * squad_name = Wide_Text((char const *)user.squadname);
				swprintf(g_PlayerStatsHintText, StringTable::LoadString("TXT_PLAYER_TOOLTIP_R_C_CUNR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D60),
					StringTable::LoadString("TXT_RANK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D60), player_ladder.rung, squad_name);
			}
		} else {
			swprintf(g_PlayerStatsHintText, StringTable::LoadString("TXT_PLAYER_TOOLTIP_R_NOC", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D64),
				StringTable::LoadString("TXT_RANK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D64), player_ladder.rung);
		}
	} else {
		if (has_squad) {
			if (squad_found) {
				wchar_t * squad_name = Wide_Text((char const *)user.squadname);
				swprintf(g_PlayerStatsHintText, StringTable::LoadString("TXT_PLAYER_TOOLTIP_UNR_C_CR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D6A),
					StringTable::LoadString("TXT_UNRANKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D6A), squad_name, squad_ladder.rung);
			} else {
				wchar_t * squad_name = Wide_Text((char const *)user.squadname);
				swprintf(g_PlayerStatsHintText, StringTable::LoadString("TXT_PLAYER_TOOLTIP_UNR_C_CUNR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D6E),
					StringTable::LoadString("TXT_UNRANKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D6E), squad_name);
			}
		} else {
			swprintf(g_PlayerStatsHintText, StringTable::LoadString("TXT_PLAYER_TOOLTIP_UNR_NOC", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D72),
				StringTable::LoadString("TXT_UNRANKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D72));
		}
	}
	return g_PlayerStatsHintText;
}

wchar_t g_PingIconHintText[256];

// FUNCTION: GAMEMD 0x0078F5C0
wchar_t * __fastcall Ping_Tooltip(wchar_t const * name)
{
	int ping = g_PlayerPings[Find_Slot_By_Name(name)];
	if (ping < 0) {
		swprintf(g_PingIconHintText, StringTable::LoadString("TXT_LATENCY_ICON_TOOLTIP_NOPING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D7D), name, StringTable::LoadString("TXT_UNKNOWN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D7D), StringTable::LoadString("TXT_UNKNOWN_PING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D7D));
	} else if (ping < 300) {
		swprintf(g_PingIconHintText, StringTable::LoadString("TXT_LATENCY_ICON_TOOLTIP_PING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D7F), name, StringTable::LoadString("TXT_GOOD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D7F), ping);
	} else if (ping < 500) {
		swprintf(g_PingIconHintText, StringTable::LoadString("TXT_LATENCY_ICON_TOOLTIP_PING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D81), name, StringTable::LoadString("TXT_FAIR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D81), ping);
	} else {
		swprintf(g_PingIconHintText, StringTable::LoadString("TXT_LATENCY_ICON_TOOLTIP_PING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D83), name, StringTable::LoadString("TXT_POOR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D83), ping);
	}
	return g_PingIconHintText;
}

// FUNCTION: GAMEMD 0x0078F6B0
int __fastcall Slot_From_Control_Id(int id)
{
	if (id == IDC_PING1) {
		return 0;
	}
	if (id == IDC_PING2) {
		return 1;
	}
	if (id == IDC_PING3) {
		return 2;
	}
	if (id == IDC_PING4) {
		return 3;
	}
	if (id == IDC_PING5) {
		return 4;
	}
	if (id == IDC_PING6) {
		return 5;
	}
	if (id == IDC_PING7) {
		return 6;
	}
	if (id == IDC_PING8) return 7;
	return -1;
}

// FUNCTION: GAMEMD 0x0078F720
void __fastcall Enforce_Tournament_Options(HWND window)
{
	if (Is_Current_Channel_Tournament()) {
		EnableWindow(GetDlgItem(window, IDC_AIPLAYERS), FALSE);
		EnableWindow(GetDlgItem(window, IDC_AILEVEL_SLIDER), FALSE);
		EnableWindow(GetDlgItem(window, IDC_ALLIES), FALSE);
		Session.Options.AIPlayers = 0;
		Session.Options.AlliesAllowed = false;
		HWND item = GetDlgItem(window, IDC_SHORT_GAME);
		SendMessage(item, BM_SETCHECK, BST_CHECKED, 0);
		EnableWindow(item, FALSE);
		item = GetDlgItem(window, IDC_BASES);
		SendMessage(item, BM_SETCHECK, BST_CHECKED, 0);
		EnableWindow(item, FALSE);
		Session.Options.ShortGame = true;
		Session.Options.Bases = true;
	}
}

namespace Game { extern int ObserverMode; }

#include "mapgen.h"
#include "progress.h"
extern bool LocalPlayerHasMap;

wchar_t *__fastcall Player_Info_Tooltip(wchar_t const *name);
int __fastcall Side_Combo_Player(int id);
wchar_t const *__fastcall Side_Name(int side);
void __fastcall Fill_Side_Combos(HWND dialog);
int __fastcall Color_Combo_Player(int id);
wchar_t const *__fastcall Color_Name(int color);
void Init_Color_Entries(void);
void __fastcall Fill_Color_Combos(HWND dialog);
int __fastcall Color_Combo_Data(HWND dialog, int id, int index);
int __fastcall Start_Combo_Player(int id);
void Init_Start_Entries(void);
void __fastcall Set_Start_Entry_Count(int count);
void __fastcall Fill_Start_Combos(HWND dialog);
int __fastcall Start_Combo_Data(HWND dialog, int id, int index);
int __fastcall Team_Combo_Player(int id);
void Init_Team_Entries(void);
void __fastcall Fill_Team_Combos(HWND dialog);
int __fastcall Team_Combo_Data(HWND dialog, int id, int index);
MultiplayerGameMode *First_Game_Mode(void);
void Set_Game_Mode_Item_Text(HWND dialog, MultiplayerGameMode *mode);
void __fastcall Set_Skirmish_Dialog_Text(HWND dialog);
int __fastcall Control_Slot(int id);
wchar_t const *__fastcall Entry_Type_Name(NodeNameType *slot);
NodeNameType * __fastcall Combo_Selected_Data(HWND dialog, int id, int index);
void __fastcall Set_Slot_Country(HWND dialog, int combo);
void __fastcall Set_Slot_Color(HWND dialog, int combo);
void __fastcall Set_Slot_Start(HWND dialog, int combo);
void __fastcall Set_Slot_Team(HWND dialog, int combo);
void __fastcall Reset_Slot_Teams(int only_slot);
WideWstring Get_Control_Tip_Text(HWND window, HWND control);
WideWstring Control_Tooltip(HWND window, HWND control);

#include "version.h"
#include "dbgprint.h"
#include "mapstate.hh"
#include "ra2enums.h"

bool __fastcall Is_Seated_Entry(NodeNameType *slot);
void __fastcall Save_Lobby_Options(HWND dialog, SessionOptionsClass *options);
void __fastcall Load_Lobby_Options(HWND dialog, SessionOptionsClass *options);
void __fastcall Set_Slot_Node(HWND dialog, int control, NodeNameType *slot, int mode);
void __fastcall Set_Slot_Teams(HWND dialog);
void Broadcast_Start_Reminder(void);
void __fastcall Clear_Observer_Slots(HWND dialog);
bool __fastcall Reset_AI_Slots(HWND dialog);
void __fastcall Change_Scenario_Slots(HWND dialog, int old_scenario, int scenario);
void __fastcall Load_Random_Map_Preview(HWND dialog);
void Update_Team_Controls(void);
void __fastcall Set_Slot_Starts(HWND dialog);
void __fastcall Select_Player_Side(HWND dialog, int slot);
void __fastcall Select_Player_Color(HWND dialog, int slot);
void __fastcall Select_Player_Start(HWND dialog, int slot);
void __fastcall Update_Slot_Controls(HWND dialog, int slot, bool enabled);
void __fastcall Refresh_Slot_Images(HWND dialog);

// Has the host broadcast every user's ping.
#define USER_PINGS_TIMER	0x14af8

// FUNCTION: GAMEMD 0x0078F7F0
BOOL CALLBACK WOL_Game_Options_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int i;
	int handled = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (handled)
		return handled;
	if (!g_GameStarted) {
		switch (message) {
		case OD_SUBCLASSED:
			Enforce_Tournament_Options(window);
			DisplayGameopts(window, TRUE);
			break;
		case WM_HSCROLL:
			if ((short)wparam == SB_ENDSCROLL) {
				if (GetDlgItem(window, IDC_UNITCOUNT))
					Session.Options.UnitCount = SendDlgItemMessageA(window, IDC_UNITCOUNT, TBM_GETPOS, 0, 0);
				if (GetDlgItem(window, IDC_CREDITS))
					Session.Options.Credits = SendDlgItemMessageA(window, IDC_CREDITS, TBM_GETPOS, 0, 0);
				if (GetDlgItem(window, IDC_GAME_SPEED_SLIDER))
					Session.Options.GameSpeed = 6 - SendDlgItemMessageA(window, IDC_GAME_SPEED_SLIDER, TBM_GETPOS, 0, 0);
				for (int accepted = 1; accepted < MAX_PLAYERS; ++accepted)
					g_UserInfo[accepted].Accepted = 0;
				Clear_Accept_States();
				Draw_Player_List(0, false);
			}
			break;
		case WM_COMMAND: {
			bool changed = false;
			switch (LOWORD(wparam)) {
			case IDC_REDEPLOY_MCV:
				Session.Options.MCVRedeploy = false;
				if (SendDlgItemMessageA(window, IDC_REDEPLOY_MCV, BM_GETCHECK, 0, 0) == BST_CHECKED)
					Session.Options.MCVRedeploy = true;
				changed = true;
				break;
			case IDC_CRATES:
				Session.Options.Goodies = false;
				if (SendDlgItemMessageA(window, IDC_CRATES, BM_GETCHECK, 0, 0) == BST_CHECKED)
					Session.Options.Goodies = true;
				changed = true;
				break;
			case IDC_MULTI_ENGINEER:
				Session.Options.CrapEngineers = false;
				if (SendDlgItemMessageA(window, IDC_MULTI_ENGINEER, BM_GETCHECK, 0, 0) == BST_CHECKED)
					Session.Options.CrapEngineers = true;
				changed = true;
				break;
			case IDC_HARVTRUCE:
				Session.Options.HarvTruce = false;
				if (SendDlgItemMessageA(window, IDC_HARVTRUCE, BM_GETCHECK, 0, 0) == BST_CHECKED)
					Session.Options.HarvTruce = true;
				changed = true;
				break;
			case IDC_ALLIES:
				Session.Options.AlliesAllowed = false;
				if (SendDlgItemMessageA(window, IDC_ALLIES, BM_GETCHECK, 0, 0) == BST_CHECKED)
					Session.Options.AlliesAllowed = true;
				changed = true;
				break;
			case IDC_FOG_OF_WAR:
				Session.Options.FogOfWar = false;
				if (SendDlgItemMessageA(window, IDC_FOG_OF_WAR, BM_GETCHECK, 0, 0) == BST_CHECKED)
					Session.Options.FogOfWar = true;
				changed = true;
				break;
			case IDC_BRIDGE_DESTROY:
				Session.Options.BridgeDestruction = false;
				if (SendDlgItemMessageA(window, IDC_BRIDGE_DESTROY, BM_GETCHECK, 0, 0) == BST_CHECKED)
					Session.Options.BridgeDestruction = true;
				changed = true;
				break;
			case IDC_SUPER_WEAPONS:
				Session.Options.SWAllowed = false;
				if (SendDlgItemMessageA(window, IDC_SUPER_WEAPONS, BM_GETCHECK, 0, 0) == BST_CHECKED)
					Session.Options.SWAllowed = true;
				break;
			case IDC_BASES:
				Session.Options.Bases = false;
				if (SendDlgItemMessageA(window, IDC_BASES, BM_GETCHECK, 0, 0) == BST_CHECKED)
					Session.Options.Bases = true;
				else if (!Session.Options.Bases) {
					Session.Options.ShortGame = false;
					SendDlgItemMessageA(window, IDC_SHORT_GAME, BM_SETCHECK, BST_UNCHECKED, 0);
				}
				changed = true;
				break;
			case IDC_SHORT_GAME:
				Session.Options.ShortGame = false;
				if (SendDlgItemMessageA(window, IDC_SHORT_GAME, BM_GETCHECK, 0, 0) == BST_CHECKED) {
					Session.Options.ShortGame = true;
					if (!Session.Options.Bases) {
						Session.Options.Bases = true;
						SendDlgItemMessageA(window, IDC_BASES, BM_SETCHECK, BST_CHECKED, 0);
					}
				}
				changed = true;
				break;
			case IDC_BUILD_OFF_ALLY:
				Session.Options.BuildOffAlly = false;
				if (SendDlgItemMessageA(window, IDC_BUILD_OFF_ALLY, BM_GETCHECK, 0, 0) == BST_CHECKED)
					Session.Options.BuildOffAlly = true;
				break;
			}
			if (changed) {
				for (int accepted = 1; accepted < MAX_PLAYERS; ++accepted)
					g_UserInfo[accepted].Accepted = 0;
				Clear_Accept_States();
				Draw_Player_List(0, false);
			}
			break;
		}
		}
	}
	switch (message) {
	case WM_NCHITTEST: {
		HWND tooltip = GetDlgItem(window, IDC_TOOLTIP_TEXT);
		if (!tooltip)
			goto host_unhandled;
		POINT point;
		point.x = LOWORD(lparam);
		point.y = HIWORD(lparam);
		RECT bounds;
		GetWindowRect(window, &bounds);
		point.x -= bounds.left;
		point.y -= bounds.top;
		WideWstring text;
		HWND child = ChildWindowFromPointEx(window, point, CWP_SKIPINVISIBLE);
		if (child) {
			text = Get_Control_Tip_Text(window, child);
			if (wcscmp(text.get(), L"") == 0)
				text = Control_Tooltip(window, child);
		}
		SendMessageA(tooltip, OD_SETTEXTW, 0, (LPARAM)text.text());
		return FALSE;
	}
	case WM_DRAWITEM:
		OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
		return TRUE;
	case WM_DESTROY:
		if (MultiplayerMapPreview) {
			delete MultiplayerMapPreview;
			MultiplayerMapPreview = NULL;
		}
		if (!Progress.Has_Dialog())
			goto host_unhandled;
		Progress.Clear_Dialog();
		return FALSE;
	case WM_PAINT:
		OwnerDraw::Draw_Dialog_Back(window);
		Slide_Pending_Dialog(window);
		if (MultiplayerMapPreview)
			MultiplayerMapPreview->Blit_Preview(window);
		else if (Session.Options.ScenarioIndex == -1 && RandomMapGen.MapPreview)
			RandomMapGen.MapPreview->Blit_Preview(window);
		if (Progress.Has_Dialog())
			Progress.Display_Progress();
		ValidateRect(window, NULL);
		return FALSE;
	case WM_COMMAND: {
		int command = LOWORD(wparam);
		switch (command) {
		case IDCANCEL:
			if (g_GameStarted)
				break;
			Save_Lobby_Options(window, &Session.WOL);
			Session.Write_MultiPlayer_Settings();
			if (MultiplayerMapPreview) {
				delete MultiplayerMapPreview;
				MultiplayerMapPreview = NULL;
			}
			WS_Destroy_Dialog(window, IDCANCEL);
			Free_Coop_Game_Setup_Art();
			ShowWindow(window, SW_HIDE);
			OwnerDraw::SetUserData2(window, TRUE);
			g_pChat->RequestChannelLeave();
			g_JoinLobbyNow = 1;
			return FALSE;
		case IDC_ACTION: {
			HWND input = GetDlgItem(window, IDC_INPUT);
			WideWstring text = Limit_Name_Text(input);
			SendMessageA(input, OD_SETTEXTW, 0, (LPARAM)L"");
			SetFocus(input);
			InvalidateRect(input, NULL, FALSE);
			int color = ColorAction;
			if (strlen((char *)g_CurrentChannel.name) == 0)
				PMessagePrintf(
					-1, StringTable::LoadString("TXT_NOT_IN_CHAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x41fe));
			else if (text.length() > 0) {
				if (Send_Chat_Action(text))
					color = ColorPrivAction;
				wchar_t *message_text = text.get();
				PMessagePrintf(color, L"%hs %s", g_NickName.c_str(), message_text);
			} else
				PMessagePrintf(
					-1, StringTable::LoadString("TXT_ENTER_MESSAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x4205));
			return FALSE;
		}
		case IDC_INPUT: {
			wchar_t nickname[16], primary_command[64], alternate_command[64];
			WideWstring text = Limit_Name_Text((HWND)lparam);
			if (HIWORD(wparam) == EN_MAXTEXT) {
				SendMessageA((HWND)lparam, OD_SETTEXTW, 0, (LPARAM)L"");
				if (text.length() > 0) {
					int parsed = Parse_Page_Command(text.get());
					if (parsed != PAGE_COMMAND_NONE) {
						if (parsed == PAGE_COMMAND_DONE) {
							int count = 0;
							unsigned length = text.length() + 1;
							wchar_t *copy = (wchar_t *)operator new(length * sizeof(wchar_t));
							wcscpy(primary_command, StringTable::LoadString("TXT_PAGE_COMMAND", NULL,
																			"D:\\ra2mdpost\\wonline.cpp", 0x418a));
							if (!copy)
								return FALSE;
							copy = wcsncpy(copy, text.get(), length);
							if (!copy)
								return FALSE;
							wchar_t *body = copy + wcslen(primary_command);
							while (*body && wcsncmp(body, L" ", 1) == 0)
								++body;
							while (*body) {
								if (wcsncmp(body, L" ", 1) == 0 || count > MAX_USERNAME_LEN)
									break;
								nickname[count++] = *body++;
							}
							nickname[count] = 0;
							while (*body && wcsncmp(body, L" ", 1) == 0)
								++body;
							if (count > MAX_USERNAME_LEN)
								PMessagePrintf(-1, StringTable::LoadString("TXT_NAME_TOO_LONG", NULL,
																		   "D:\\ra2mdpost\\wonline.cpp", 0x41a8));
							else if (count == 0)
								PMessagePrintf(-1, StringTable::LoadString("TXT_NO_NAME_SPECIFIED", NULL,
																		   "D:\\ra2mdpost\\wonline.cpp", 0x41aa));
							else if (wcslen(body) > 0)
								PMessagePrintf(ColorPriv, L"[%hs > %s] %s", g_NickName.c_str(), nickname, body);
							else
								PMessagePrintf(-1, StringTable::LoadString("TXT_CANT_SEND_BLANK_PAGE", NULL,
																		   "D:\\ra2mdpost\\wonline.cpp", 0x41b0));
							operator delete(copy);
						}
					} else if (Reply_To_Last_Pager(text.get())) {
						unsigned length = text.length() + 1;
						wchar_t *copy = (wchar_t *)operator new(length * sizeof(wchar_t));
						wcscpy(primary_command, StringTable::LoadString("TXT_REPLY_COMMAND", NULL,
																		"D:\\ra2mdpost\\wonline.cpp", 0x41c2));
						wcscpy(alternate_command, StringTable::LoadString("TXT_REPLY_COMMAND_SHORT", NULL,
																		  "D:\\ra2mdpost\\wonline.cpp", 0x41c3));
						if (!copy)
							return FALSE;
						copy = wcsncpy(copy, text.get(), length);
						if (!copy)
							return FALSE;
						wchar_t *body = copy + (wcsncmp(copy, primary_command, wcslen(primary_command)) == 0
													? wcslen(primary_command)
													: wcslen(alternate_command));
						while (*body && wcsncmp(body, L" ", 1) == 0)
							++body;
						wcscpy(nickname, Wide_Text(g_LastPagerName));
						if (wcslen(body) > 0 && wcslen(nickname) > 0)
							PMessagePrintf(ColorPriv, L"[%hs > %s] %s", g_NickName.c_str(), nickname, body);
						else if (wcslen(nickname) > 0)
							PMessagePrintf(-1, StringTable::LoadString("TXT_CANT_SEND_BLANK_PAGE", NULL,
																	   "D:\\ra2mdpost\\wonline.cpp", 0x41e0));
						operator delete(copy);
					} else if (!Parse_Online_Command(text.get())) {
						int color = ColorMe;
						if (Send_Chat_Message(text) == 1)
							color = ColorPriv;
						wchar_t *message_text = text.get();
						PMessagePrintf(color, L"[%hs] %s", g_NickName.c_str(), message_text);
					}
				}
			}
			return FALSE;
		}
		case IDC_PLAYER1:
		case IDC_PLAYER2:
		case IDC_PLAYER3:
		case IDC_PLAYER4:
		case IDC_PLAYER5:
		case IDC_PLAYER6:
		case IDC_PLAYER7:
		case IDC_PLAYER8:
			if (HIWORD(wparam) != CBN_SELCHANGE || g_GameStarted)
				break;
			if (!Is_Host())
				break;
			{
				NodeNameType *entry = Combo_Selected_Data(window, command, -1);
				Set_Slot_Node(window, command, entry, SLOT_NOTIFY_ALL);
			}
			return FALSE;
		case IDC_SIDE2:
		case IDC_SIDE3:
		case IDC_SIDE5:
		case IDC_SIDE4:
		case IDC_SIDE6:
		case IDC_SIDE7:
		case IDC_SIDE8:
		case IDC_SIDE1:
			if (HIWORD(wparam) == CBN_SELCHANGE && !g_GameStarted) {
				Set_Slot_Country(window, command);
				PumpGameopts(true, false);
				Refresh_Slot_Settings(window, true);
			}
			break;
		case IDC_COLOR2:
		case IDC_COLOR3:
		case IDC_COLOR4:
		case IDC_COLOR5:
		case IDC_COLOR6:
		case IDC_COLOR7:
		case IDC_COLOR8:
		case IDC_COLOR1:
			if (HIWORD(wparam) == CBN_SELCHANGE && !g_GameStarted) {
				Set_Slot_Color(window, command);
				PumpGameopts(true, false);
				Refresh_Slot_Settings(window, true);
			}
			break;
		case IDC_GO: {
			SetFocus(GetDlgItem(window, IDC_INPUT));
			if (g_GameStartRequested == true)
				break;
			Save_Lobby_Options(window, &Session.WOL);
			Session.Write_MultiPlayer_Settings();
			Refresh_Slot_Settings(window, true);
			int observers = 0;
			for (i = 0; i < Session.Players.Count(); ++i)
				if (Session.Players[i]->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER)
					++observers;
			if (g_UserList.length() - observers < 2) {
				PMessagePrintf(-1,
							   StringTable::LoadString("TXT_ONLY_ONE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x406c));
				return FALSE;
			}
			if (observers && Session.Options.AIPlayers) {
				PMessagePrintf(
					-1, StringTable::LoadString("TXT_NO_AI_OBSERVATION", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x4078));
				return FALSE;
			}
			bool missing = false;
			for (i = 1; i < Session.Players.Count(); ++i)
				if (Session.Players[i]->Slot.MapState == MAP_STATE_MISSING) {
					PMessagePrintf(
						-1, StringTable::LoadString("GUI:HostNoMap", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x4084),
						Session.Players[i], Session.Options.ScenarioDescription);
					missing = true;
				}
			if (missing)
				return FALSE;
			Set_Slot_Teams(window);
			int team = -1;
			bool all_allied = true;
			for (i = 0; i < ARRAY_SIZE(Session.Slots); ++i) {
				NodeNameType *slot = Session.Slots[i];
				if (Is_Seated_Entry(slot)) {
					if (Is_Real_Player(slot) && slot->Slot.ModeTeamIndex != MODE_TEAM_OBSERVER) {
						if (i == 0)
							team = slot->Slot.Team;
						else if (team != slot->Slot.Team) {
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
			if (all_allied && team >= 0 && !Session.MPGameMode->IsCooperative()) {
				PMessagePrintf(
					-1, StringTable::LoadString("TXT_CANNOT_ALLY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x40af));
				return FALSE;
			}
			for (i = 0; i < g_UserList.length(); ++i)
				if (!g_UserInfo[i].Accepted) {
					Broadcast_Start_Reminder();
					PMessagePrintf(-1, StringTable::LoadString("GUI:HostGameStartHost", NULL,
															   "D:\\ra2mdpost\\wonline.cpp", 0x40bf));
					return FALSE;
				}
			if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
				if (g_UserList.length() < (int)g_CurrentChannel.maxUsers) {
					PMessagePrintf(
						-1,
						StringTable::LoadString("TXT_NEED_MORE_PLAYERS", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x40c9),
						g_CurrentChannel.maxUsers);
					return FALSE;
				}
				int team1 = 0, team2 = 0;
				for (i = 0; i < g_UserList.length(); ++i) {
					if (g_UserInfo[i].House == HOUSE_GOOD)
						++team2;
					else
						++team1;
				}
				if (team1 != team2) {
					PMessagePrintf(-1, StringTable::LoadString("TXT_NEED_EQUAL_TEAMS", NULL,
															   "D:\\ra2mdpost\\wonline.cpp", 0x40d8));
					return FALSE;
				}
			}
			int limit = Scenario_Slot_Limit(Session.Options.ScenarioIndex);
			int const requested = SendDlgItemMessageA(window, IDC_AIPLAYERS, TBM_GETPOS, 0, 0);
			int const players = g_UserList.length();
			if (limit < (players - observers) + requested) {
				PMessagePrintf(
					-1, StringTable::LoadString("TXT_SCENARIO_TOO_SMALL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x40e3),
					limit);
				return FALSE;
			}
			if (players > 6) {
				PMessagePrintf(
					-1, StringTable::LoadString("TXT_TOO_MANY_PLAYERS", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x40eb));
				return FALSE;
			}
			MultiplayerGameMode *mode = Session.MPGameMode;
			WideWstring error;
			if (!mode->CheckStartConditions(&error)) {
				PMessagePrintf(-1, error.get());
				EnableWindow(GetDlgItem(WS_Top_Window(), IDC_GO), TRUE);
				return FALSE;
			}
			if (Is_Channel_Flag_8(&g_CurrentChannel)) {
				User *user = NULL;
				unsigned squad1 = 0, squad2 = 0;
				int count1 = 0, count2 = 0;
				char observer[10] = "";
				if (LobbyObserverSlot >= 0) {
					NodeNameType *node = Session.Slots[LobbyObserverSlot];
					if (Is_Seated_Entry(node) && node->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER) {
						char *name = Wide_To_Narrow(node->Name);
						strncpy(observer, name, MAX_USERNAME_LEN);
						observer[MAX_USERNAME_LEN - 1] = 0;
					}
				}
				for (i = 0; i < g_UserList.length(); ++i) {
					g_UserList.getPointer(&user, i);
					if (stricmp(observer, (char *)user->name)) {
						unsigned squad = user->squadID;
						if (squad < 1) {
							PMessagePrintf(-1, StringTable::LoadString("TXT_CLAN_NOSTART", NULL,
																	   "D:\\ra2mdpost\\wonline.cpp", 0x4115));
							return FALSE;
						}
						if (!squad1 || squad1 == squad) {
							squad1 = squad;
							++count1;
						} else {
							if (squad2 && squad2 != squad) {
								PMessagePrintf(-1, StringTable::LoadString("TXT_CLAN_NOSTART", NULL,
																		   "D:\\ra2mdpost\\wonline.cpp", 0x4124));
								return FALSE;
							}
							squad2 = squad;
							++count2;
						}
					}
				}
				if (count1 != count2) {
					PMessagePrintf(
						-1, StringTable::LoadString("TXT_CLAN_NOSTART", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x412a));
					return FALSE;
				}
			}
			mode->AddAIPlayers();
			Session.Assign_Random_Choices();
			Send_Player_List();
			PumpGameopts(true, true);
			mode->SendCampaignAISettings();
			mode->RequestPlayerRefresh();
			User *temp, *head = NULL;
			User slot_user;
			memset(&slot_user, 0, sizeof(slot_user));
			for (i = 0; i < g_UserList.length(); ++i) {
				g_UserList.get(slot_user, i);
				temp = new User;
				*temp = slot_user;
				temp->next = head;
				head = temp;
			}
			g_pChat->RequestGameStart(head);
			g_GameStarted = GAME_START_REQUESTED;
			g_GameStartRequested = true;
			temp = head;
			while (temp) {
				head = temp->next;
				delete temp;
				temp = head;
			}
			return FALSE;
		}
		case IDC_PAGE:
			DoFindPage();
			return FALSE;
		case IDC_START1:
		case IDC_START2:
		case IDC_START3:
		case IDC_START4:
		case IDC_START5:
		case IDC_START6:
		case IDC_START7:
		case IDC_START8:
			if (HIWORD(wparam) == CBN_SELCHANGE && !g_GameStarted) {
				Set_Slot_Start(window, command);
				PumpGameopts(true, false);
				Refresh_Slot_Settings(window, true);
			}
			break;
		case IDC_TEAM1:
		case IDC_TEAM2:
		case IDC_TEAM3:
		case IDC_TEAM4:
		case IDC_TEAM5:
		case IDC_TEAM6:
		case IDC_TEAM7:
		case IDC_TEAM8:
			if (HIWORD(wparam) == CBN_SELCHANGE && !g_GameStarted) {
				Set_Slot_Team(window, command);
				PumpGameopts(true, false);
				Refresh_Slot_Settings(window, true);
			}
			break;
		case IDC_MULTIMAP: {
			if (g_GameStarted)
				break;
			int old = Session.Options.ScenarioIndex;
			bool ai = !Session.MPGameMode || Session.MPGameMode->AreAIPlayersAllowed();
			bool observers = !Session.MPGameMode || Session.MPGameMode->AreObserversAllowed();
			char filename[132];
			wchar_t description[130];
			strcpy(filename, Session.ScenarioFileName);
			wcscpy(description, Session.Options.ScenarioDescription);
			IsRandomMap = false;
			OwnerDraw::DrawCampaignMenuTransition(window, false);
			Darken_Surface(NULL, true);
			bool cancelled = Scenario_Dialog(MainWindow) == IDCANCEL;
			ShowWindow(window, SW_SHOW);
			OwnerDraw::SetUserData2(window, FALSE);
			SetFocus(GetDlgItem(window, IDC_INPUT));
			if (cancelled) {
				Session.Options.ScenarioIndex = old;
				Set_Scenario_Info_From_Index(old);
				Update_Network_Dialog_Preview(window);
				IsRandomMap = true;
				ShowWindow(window, SW_SHOW);
				OwnerDraw::SetUserData2(window, FALSE);
				Load_Random_Map_Preview(window);
				PumpGameopts(true, false);
				InvalidateRect(window, NULL, FALSE);
				return FALSE;
			}
			if (!Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex))
				Session.Options.ScenarioIndex = old;
			else {
				bool new_ai = !Session.MPGameMode || Session.MPGameMode->AreAIPlayersAllowed();
				bool new_observers = !Session.MPGameMode || Session.MPGameMode->AreObserversAllowed();
				if (observers && !new_observers)
					Clear_Observer_Slots(window);
				if (ai && !new_ai) {
					if (Reset_AI_Slots(window)) {
						Session.Options.AIPlayers = 0;
						Send_Player_List();
						Draw_Player_List(0, false);
						PumpGameopts(true, false);
					} else
						Draw_Player_List(0, true);
				}
				Update_Team_Controls();
				Change_Scenario_Slots(window, old, Session.Options.ScenarioIndex);
			}
			Update_Channel_Player_Limit();
			IsRandomMap = true;
			ShowWindow(window, SW_SHOW);
			OwnerDraw::SetUserData2(window, FALSE);
			Set_Skirmish_Dialog_Text(window);
			if (strcmp(filename, Session.ScenarioFileName) ||
				wcscmp(description, Session.Options.ScenarioDescription)) {
				for (int accepted = 1; accepted < MAX_PLAYERS; ++accepted)
					g_UserInfo[accepted].Accepted = 0;
			}
			Clear_Accept_States();
			Load_Random_Map_Preview(window);
			int start_count = RandomMapWaypointCount(Session.Options.ScenarioIndex);
			if (Session.MPGameMode && Session.MPGameMode->IsCooperative() &&
				Scen->NumCoopHumanStartSpots <= start_count)
				Set_Start_Entry_Count(Scen->NumCoopHumanStartSpots);
			else
				Set_Start_Entry_Count(start_count);
			Fill_Start_Combos(window);
			Set_Slot_Starts(window);
			Fill_Team_Combos(window);
			Reset_Slot_Teams(-1);
			Refresh_Slot_Settings(window, true);
			PumpGameopts(true, false);
			InvalidateRect(window, NULL, FALSE);
			return FALSE;
		}
		}
		goto host_unhandled;
	}
	case OD_SUBCLASSED: {
		SendDlgItemMessageA(window, IDC_ACTION, OD_SETIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("wodact.pcx", NULL));
		SendDlgItemMessageA(window, IDC_ACTION, OD_SETALTIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("wouact.pcx", NULL));
		MultiplayerGameMode *mode = First_Game_Mode();
		Session.Options.MPModeIndex = mode->MPModeIndex;
		Session.MPGameMode = mode;
		mode->ActivateMode();
		Set_Game_Mode_Item_Text(window, mode);
		Session.Options.ScenarioIndex = mode->FirstValidMapIndex();
		Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex);
		Fill_Side_Combos(window);
		Init_Color_Entries();
		Fill_Color_Combos(window);
		Init_Start_Entries();
		Init_Team_Entries();
		Fill_Team_Combos(window);
		Reset_Slot_Teams(-1);
		for (int slot = 0; slot < ARRAY_SIZE(Session.Options.AISlots.Starts); ++slot) {
			Session.Options.AISlots.Starts[slot] = LOBBY_RANDOM;
			Session.Options.AISlots.Allies[slot] = LOBBY_RANDOM;
		}
		Select_Player_Side(window, Session.LocalSlot);
		Select_Player_Color(window, Session.LocalSlot);
		Select_Player_Start(window, Session.LocalSlot);
		Load_Lobby_Options(window, &Session.WOL);
		Enforce_Tournament_Options(window);
		if (Session.MPGameMode && !Session.MPGameMode->AreObserversAllowed()) {
			LobbyObserverSlot = -1;
			Game::ObserverMode = 0;
			Update_Observer_Buttons(NULL);
			Session.Players[0]->Slot.ModeTeamIndex = 0;
			Session.Slots[0]->Set_Country(Session.MPGameMode->DefaultCountry());
			Session.Slots[0]->Set_Color(LOBBY_RANDOM);
			Session.Slots[0]->Set_Start(LOBBY_RANDOM);
			Session.Slots[0]->Set_Team(Session.MPGameMode->DefaultTeam());
			Fill_Color_Combos(window);
		}
		Update_Slot_Controls(window, 0, true);
		Change_Scenario_Slots(window, -1, Session.Options.ScenarioIndex);
		Update_Channel_Player_Limit();
		Refresh_Slot_Images(window);
		Set_Game_Mode_Item_Text(window, Session.MPGameMode);
		Set_Skirmish_Dialog_Text(window);
		Load_Random_Map_Preview(window);
		int start_count = RandomMapWaypointCount(Session.Options.ScenarioIndex);
		if (Session.MPGameMode && Session.MPGameMode->IsCooperative() && Scen->NumCoopHumanStartSpots <= start_count)
			Set_Start_Entry_Count(Scen->NumCoopHumanStartSpots);
		else
			Set_Start_Entry_Count(start_count);
		Fill_Start_Combos(window);
		Fill_Team_Combos(window);
		Reset_Slot_Teams(-1);
		Session.PlayingAgainstVersion = VerNum.Version_Number();
		SetTimer(window, USER_PINGS_TIMER, 5000, NULL);
		DisplayGameopts(window, TRUE);
		Refresh_Slot_Settings(window, true);
		SetFocus(GetDlgItem(window, IDC_INPUT));
		if (g_GameStarted)
			goto host_unhandled;
		User user;
		memset(&user, 0, sizeof(user));
		int count = g_UserList.length();
		int handle = 0;
		int i = 0;
		if (count > 0) {
			do {
				g_UserList.get(user, i);
				in_addr address;
				address.s_addr = user.ipaddr;
				DebugString("Requesting ping for %s at %s\n", user.name, inet_ntoa(address));
				g_pNetUtil->RequestPing(inet_ntoa(address), PING_TIMEOUT, &handle);
				++i;
			} while (i < count);
			return FALSE;
		}
		goto host_unhandled;
	}
	case WM_HSCROLL:
	case WM_VSCROLL:
		if ((HWND)lparam == GetDlgItem(window, IDC_CAMPAIGN_DIFFICULTY)) {
			if (g_GameStarted)
				goto host_unhandled;
			Options.CampDifficulty = SendDlgItemMessageA(window, IDC_CAMPAIGN_DIFFICULTY, TBM_GETPOS, 0, 0);
			return FALSE;
		}
		if (!g_GameStarted) {
			Session.Options.UnitCount = SendDlgItemMessageA(window, IDC_UNITCOUNT, TBM_GETPOS, 0, 0);
			Session.Options.Credits = SendDlgItemMessageA(window, IDC_CREDITS, TBM_GETPOS, 0, 0);
			Session.Options.GameSpeed = 6 - SendDlgItemMessageA(window, IDC_GAME_SPEED_SLIDER, TBM_GETPOS, 0, 0);
			return FALSE;
		}
		goto host_unhandled;
	case WM_TIMER: {
		if (wparam != USER_PINGS_TIMER || !Is_Host())
			goto host_unhandled;
		Broadcast_User_Pings();
		if (g_GameStarted)
			goto host_unhandled;
		User user;
		memset(&user, 0, sizeof(user));
		int count = g_UserList.length();
		int handle = 0;
		int i = 0;
		if (count <= 0)
			goto host_unhandled;
		do {
			g_UserList.get(user, i);
			in_addr address;
			address.s_addr = user.ipaddr;
			DebugString("Requesting ping for %s at %s\n", user.name, inet_ntoa(address));
			g_pNetUtil->RequestPing(inet_ntoa(address), PING_TIMEOUT, &handle);
			++i;
		} while (i < count);
		return FALSE;
	}
	case OD_GETTIPTEXT: {
		HWND control = GetDlgItem(window, wparam);
		SendMessageA(control, OD_GETTEXTW, 0x7f, lparam);
		return FALSE;
	}
	case OD_GETITEMTIPTEXT: {
		TooltipRequest *request = (TooltipRequest *)lparam;
		int id;
		{
			WideWstring &text = request->Text;
			text = (wchar_t const *)NULL;
			if (!request->Window)
				return TRUE;
			id = GetDlgCtrlID((HWND)request->Window);
			if (request->Index != -1) {
				if (Control_Slot(id) == -1) {
					if (Side_Combo_Player(id) == -1) {
						if (Color_Combo_Player(id) != -1) {
							text = Color_Name(Color_Combo_Data(window, id, request->Index));
							return TRUE;
						}
					} else {
						int country = Side_Combo_Data(window, id, request->Index);
						if (country != -1) {
							text = Side_Name(country);
							return TRUE;
						}
					}
				} else {
					NodeNameType *entry = Combo_Selected_Data(window, id, request->Index);
					text = Entry_Type_Name(entry);
					return TRUE;
				}
				return TRUE;
			}
			if (Control_Slot(id) != -1) {
				NodeNameType *entry = Combo_Selected_Data(window, id, -1);
				if (entry) {
					WideWstring label = Control_Tooltip(window, request->Window);
					if ((wcscmp(label.get(), StringTable::LoadString("STT:GuestComboPlayer", NULL,
																	 "D:\\ra2mdpost\\wonline.cpp", 0x3e6b)) == 0 ||
						 wcscmp(label.get(), StringTable::LoadString("STT:HostComboPlayer", NULL,
																	 "D:\\ra2mdpost\\wonline.cpp", 0x3e6b)) ==
							 0) &&
						Is_Real_Player(entry))
						label = Player_Info_Tooltip(entry->Name);
					text = label.get();
				}
				return TRUE;
			}
		}
		{
			int player;
			if (id == IDC_PING1)
				player = 0;
			else if (id == IDC_PING2)
				player = 1;
			else if (id == IDC_PING3)
				player = 2;
			else if (id == IDC_PING4)
				player = 3;
			else if (id == IDC_PING5)
				player = 4;
			else if (id == IDC_PING6)
				player = 5;
			else if (id == IDC_PING7)
				player = 6;
			else if (id == IDC_PING8)
				player = 7;
			else
				return TRUE;
			WideWstring ping;
			int slot = Slot_Control_Id(player);
			if (slot != -1) {
				NodeNameType *entry = Combo_Selected_Data(window, slot, -1);
				if (entry && Is_Real_Player(entry)) {
					ping = Ping_Tooltip(entry->Name);
					request->Text = ping;
				}
			}
		}
		return TRUE;
	}
	case OD_MOVEOUTDONE:
		ShowWindow(window, SW_HIDE);
		OwnerDraw::SetUserData2(window, TRUE);
	host_unhandled:
		return FALSE;
	case WM_MOVE:
	case WM_SHOWWINDOW:
		goto host_unhandled;
	case WM_ERASEBKGND:
		return TRUE;
	default:
		return FALSE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x00791AA0
void __fastcall Leave_Channel_With_Message(HWND window)
{
	if (window) {
		if (!Game::ObserverMode) {
			ODMessageBox(StringTable::LoadString("TXT_CHANNEL_FULL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x4351), MB_OK, Wait_Callback_Thunk, false);
		} else {
			ODMessageBox(StringTable::LoadString("TXT_OBSERVER_FULL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x4353), MB_OK, Wait_Callback_Thunk, false);
		}
		if (FAILED(g_pChat->RequestChannelLeave())) {
			WS_Destroy_Dialog(window, IDCANCEL);
		}
	}
}

void Load_Wait_Cylo_Art(void);
BOOL CALLBACK WOL_Waiting_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

// FUNCTION: GAMEMD 0x00791B10
BOOL CALLBACK WOL_Guest_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int result = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (result) return result;
	switch (message) {
	case WM_NCHITTEST: {
		HWND label = GetDlgItem(window, IDC_TOOLTIP_TEXT);
		if (!label) return FALSE;
		RECT rect;
		POINT point = {LOWORD(lparam), HIWORD(lparam)};
		GetWindowRect(window, &rect);
		point.x -= rect.left;
		point.y -= rect.top;
		WideWstring text;
		HWND control = ChildWindowFromPointEx(window, point, CWP_SKIPINVISIBLE);
		if (control) {
			text = Get_Control_Tip_Text(window, control);
			if (wcscmp(text.get(), L"") == 0) text = Control_Tooltip(window, control);
		}
		SendMessage(label, OD_SETTEXTW, 0, (LPARAM)text.text());
		return FALSE;
	}

	case WM_DESTROY:
		if (Progress.Has_Dialog()) Progress.Clear_Dialog();
		if (MultiplayerMapPreview) {
			delete MultiplayerMapPreview;
			MultiplayerMapPreview = NULL;
		}
		return FALSE;
	case WM_PAINT:
		OwnerDraw::Draw_Dialog_Back(window);
		Slide_Pending_Dialog(window);
		Draw_Preview_Start_Points(window);
		if (Progress.Has_Dialog()) Progress.Display_Progress();
		ValidateRect(window, NULL);
		return FALSE;
	case WM_DRAWITEM:
		OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
		return TRUE;
	case WM_COMMAND:
		switch (LOWORD(wparam)) {
		case IDC_ACTION: {
			HWND edit = GetDlgItem(window, IDC_INPUT);
			WideWstring text = Limit_Name_Text(edit);
			SendMessage(edit, OD_SETTEXTW, 0, (LPARAM)L"");
			SetFocus(edit);
			InvalidateRect(edit, NULL, FALSE);
			int color = ColorAction;
			if (strlen((char *)g_CurrentChannel.name) == 0) {
				PMessagePrintf(-1, StringTable::LoadString("TXT_NOT_IN_CHAN", NULL,
														   "D:\\ra2mdpost\\wonline.cpp", 17692));
			} else {
				if (text.length() > 0) {
					if (Send_Chat_Action(text)) color = ColorPrivAction;
					wchar_t *message_text = text.get();
					PMessagePrintf(color, L"%hs %s", g_NickName.c_str(), message_text);
				} else {
					PMessagePrintf(-1, StringTable::LoadString("TXT_ENTER_MESSAGE", NULL,
															   "D:\\ra2mdpost\\wonline.cpp", 17700));
				}
			}
			return FALSE;
		}
		case IDC_INPUT: {
			HWND edit = (HWND)lparam;
			WideWstring text = Limit_Name_Text(edit);
			if (HIWORD(wparam) == EN_MAXTEXT) {
				SendMessage(edit, OD_SETTEXTW, 0, (LPARAM)L"");
				if (text.length() > 0) {
					int page = Parse_Page_Command(text.get());
					if (page) {
						if (page == PAGE_COMMAND_DONE) {
							int count = 0;
							int length = text.length() + 1;
							wchar_t *copy = new wchar_t[length];
							wchar_t command[64];
							wcscpy(command, StringTable::LoadString("TXT_PAGE_COMMAND", NULL,
																	"D:\\ra2mdpost\\wonline.cpp", 17577));
							if (!copy) return FALSE;
							{
								wchar_t *start = wcsncpy(copy, text.get(), length);
								if (!start) return FALSE;
								{
									wchar_t *message_text = start + wcslen(command);
									while (*message_text && wcsncmp(message_text, L" ", 1) == 0)
										++message_text;
									wchar_t name[16];
									while (*message_text && wcsncmp(message_text, L" ", 1) != 0 &&
										   count <= MAX_USERNAME_LEN) {
										name[count++] = *message_text++;
									}
									name[count] = 0;
									while (*message_text && wcsncmp(message_text, L" ", 1) == 0)
										++message_text;
									if (count > MAX_USERNAME_LEN) {
										PMessagePrintf(
											-1, StringTable::LoadString("TXT_NAME_TOO_LONG", NULL,
																		"D:\\ra2mdpost\\wonline.cpp", 17607));
									} else if (!count) {
										PMessagePrintf(
											-1, StringTable::LoadString("TXT_NO_NAME_SPECIFIED", NULL,
																		"D:\\ra2mdpost\\wonline.cpp", 17609));
									} else if (wcslen(message_text) > 0) {
										PMessagePrintf(ColorPriv, L"[%hs > %s] %s", g_NickName.c_str(), name,
													   message_text);
									} else {
										PMessagePrintf(
											-1, StringTable::LoadString("TXT_CANT_SEND_BLANK_PAGE", NULL,
																		"D:\\ra2mdpost\\wonline.cpp", 17615));
									}
									delete start;
								}
							}
						}
					} else if (Reply_To_Last_Pager(text.get())) {
						int length = text.length() + 1;
						wchar_t *copy = new wchar_t[length];
						wchar_t command[64], short_command[64];
						wcscpy(command, StringTable::LoadString("TXT_REPLY_COMMAND", NULL,
																"D:\\ra2mdpost\\wonline.cpp", 17633));
						wcscpy(short_command, StringTable::LoadString("TXT_REPLY_COMMAND_SHORT", NULL,
																	  "D:\\ra2mdpost\\wonline.cpp", 17634));
						if (!copy) return FALSE;
						{
							wchar_t *start = wcsncpy(copy, text.get(), length);
							if (!start) return FALSE;
							{
								int command_length;
								if (wcsncmp(start, command, wcslen(command)) == 0)
									command_length = wcslen(command);
								else
									command_length = wcslen(short_command);
								wchar_t *message_text = start + command_length;
								while (*message_text && wcsncmp(message_text, L" ", 1) == 0)
									++message_text;
								wchar_t name[16];
								wcscpy(name, Wide_Text(g_LastPagerName));
								if (wcslen(name) > 0 && wcslen(message_text) > 0) {
									PMessagePrintf(ColorPriv, L"[%hs > %s] %s", g_NickName.c_str(), name,
												   message_text);
								} else if (wcslen(name) > 0) {
									PMessagePrintf(
										-1, StringTable::LoadString("TXT_CANT_SEND_BLANK_PAGE", NULL,
																	"D:\\ra2mdpost\\wonline.cpp", 17663));
								}
								delete start;
							}
						}
					} else if (!Parse_Online_Command(text.get())) {
						int color = ColorMe;
						if (Send_Chat_Message(text) == 1) color = ColorPriv;
						wchar_t *message_text = text.get();
						PMessagePrintf(color, L"[%hs] %s", g_NickName.c_str(), message_text);
					}
				}
			}
			return FALSE;
		}

		case IDCANCEL:
			if (!g_GameStarted && FAILED(g_pChat->RequestChannelLeave())) {
				WS_Destroy_Dialog(window, IDCANCEL);
				Free_Coop_Game_Setup_Art();
			}
			return FALSE;
		case IDC_PAGE:
			DoFindPage();
			return FALSE;
		case IDC_ACCEPT: {
			char options[80];
			Session.Players[0]->Slot.Status = 1;
			sprintf(options, "A1");
			SendPublicGameopts(options);
			Enable_Player_Combos(window, false);
			HWND accept = GetDlgItem(window, IDC_ACCEPT);
			EnableWindow(accept, FALSE);
			InvalidateRect(accept, NULL, FALSE);
			SendMessage(accept, OD_FLASHBUTTON, 0, FALSE);
			Draw_Player_List(0, false);
			SetFocus(GetDlgItem(window, IDC_INPUT));
			return FALSE;
		}
		case IDC_SIDE2:
		case IDC_SIDE3:
		case IDC_SIDE5:
		case IDC_SIDE4:
		case IDC_SIDE6:
		case IDC_SIDE7:
		case IDC_SIDE8:
		case IDC_COLOR2:
		case IDC_COLOR3:
		case IDC_COLOR4:
		case IDC_COLOR5:
		case IDC_COLOR6:
		case IDC_COLOR7:
		case IDC_COLOR8:
		case IDC_SIDE1:
		case IDC_COLOR1:
		case IDC_START1:
		case IDC_START2:
		case IDC_START3:
		case IDC_START4:
		case IDC_START5:
		case IDC_START6:
		case IDC_START7:
		case IDC_START8:
		case IDC_TEAM1:
		case IDC_TEAM2:
		case IDC_TEAM3:
		case IDC_TEAM4:
		case IDC_TEAM5:
		case IDC_TEAM6:
		case IDC_TEAM7:
		case IDC_TEAM8:
			if (HIWORD(wparam) == CBN_SELCHANGE) {
				int country_slot = Side_Combo_Player(LOWORD(wparam));
				int color_slot = Color_Combo_Player(LOWORD(wparam));
				int start_slot = Start_Combo_Player(LOWORD(wparam));
				int team_slot = Team_Combo_Player(LOWORD(wparam));
				int slot = country_slot > color_slot ? country_slot : color_slot;
				slot = slot > start_slot ? slot : start_slot;
				slot = slot > team_slot ? slot : team_slot;
				int country_id = Player_Side_Combo_ID(slot);
				int color_id = Player_Color_Combo_ID(slot);
				int start_id = Player_Start_Combo_ID(slot);
				int team_id = Player_Team_Combo_ID(slot);
				if (slot == country_slot)
					Set_Slot_Country(window, country_id);
				else if (slot == color_slot)
					Set_Slot_Color(window, color_id);
				else if (slot == start_slot)
					Set_Slot_Start(window, start_id);
				else
					Set_Slot_Team(window, team_id);
				int country = Side_Combo_Data(window, country_id, -1);
				int color = Color_Combo_Data(window, color_id, -1);
				int start = Start_Combo_Data(window, start_id, -1);
				int team = Team_Combo_Data(window, team_id, -1);
				NetNumType net;
				NetNodeType node;
				unsigned short port;
				Session.LocalAddress.Get_Address(net, node, &port);
				char options[128];
				sprintf(options, "R%d,%d,%d,%d,%X,%x,%x", country, color, start, team, *(int *)node,
						(unsigned short)FirewallHelper.Detected, Session.PortBase);
				DebugString("Sending private game options (%s)\n", options);
				Wstring host = Wstring_Narrow(Session.GameName);
				SendPrivateGameopts(host.get(), options);
			}
			return FALSE;
		}
		return FALSE;
	case OD_MOVEOUTDONE:
		ShowWindow(window, SW_HIDE);
		OwnerDraw::SetUserData2(window, TRUE);
		return FALSE;
	case OD_GETITEMTIPTEXT: {
		TooltipRequest *request = (TooltipRequest *)lparam;
		request->Text = (wchar_t const *)NULL;
		if (request->Window) {
			int control = GetDlgCtrlID(request->Window);
			if (request->Index != -1) {
				if (Control_Slot(control) == -1) {
					if (Side_Combo_Player(control) == -1) {
						if (Color_Combo_Player(control) != -1)
							request->Text = Color_Name(Color_Combo_Data(window, control, request->Index));
					} else {
						int country = Side_Combo_Data(window, control, request->Index);
						if (country != -1) request->Text = Side_Name(country);
					}
				} else {
					NodeNameType *slot = Combo_Selected_Data(window, control, request->Index);
					request->Text = Entry_Type_Name(slot);
				}
			} else {
				if (Control_Slot(control) != -1) {
					NodeNameType *slot = Combo_Selected_Data(window, control, -1);
					if (slot) {
						WideWstring text = Control_Tooltip(window, request->Window);
						if (wcscmp(text.get(), StringTable::LoadString("STT:GuestComboPlayer", NULL,
																	   "D:\\ra2mdpost\\wonline.cpp", 17364)) ==
								0 ||
							wcscmp(text.get(), StringTable::LoadString("STT:HostComboPlayer", NULL,
																	   "D:\\ra2mdpost\\wonline.cpp", 17364)) ==
								0) {
							if (Is_Real_Player(slot)) text = Player_Info_Tooltip(slot->Name);
						}
						request->Text = text.get();
					}
				}
				{
					int slot_index = Slot_From_Control_Id(control);
					if (slot_index != -1) {
						WideWstring text;
						int combo = Slot_Control_Id(slot_index);
						if (combo != -1) {
							NodeNameType *slot = Combo_Selected_Data(window, combo, -1);
							if (slot && Is_Real_Player(slot)) {
								text = Ping_Tooltip(slot->Name);
								request->Text = text;
							}
						}
					}
				}
			}
		}

		return TRUE;
	}
	case OD_SUBCLASSED: {
		SetFocus(GetDlgItem(window, IDC_INPUT));
		SendDlgItemMessage(window, IDC_ACTION, OD_SETIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("wodact.pcx", NULL));
		SendDlgItemMessage(window, IDC_ACTION, OD_SETALTIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("wouact.pcx", NULL));
		MultiplayerGameMode *mode = First_Game_Mode();
		Session.Options.MPModeIndex = mode->MPModeIndex;
		Set_Game_Mode_Item_Text(window, mode);
		int scenario = mode->FirstValidMapIndex();
		Session.Options.ScenarioIndex = scenario;
		Set_Scenario_Info_From_Index(scenario);
		Fill_Side_Combos(window);
		Init_Color_Entries();
		Fill_Color_Combos(window);
		Init_Start_Entries();
		Init_Team_Entries();
		Fill_Team_Combos(window);
		Reset_Slot_Teams(-1);
		Set_Scenario_Info_From_Index(-1);
		LocalPlayerHasMap = false;
		Session.ScenarioMaxPlayers = MAX_PLAYERS;
		Set_Skirmish_Dialog_Text(window);
		Update_Network_Dialog_Preview(window);
		if (Session.MPGameMode && Session.MPGameMode->IsCooperative() &&
			Scen->NumCoopHumanStartSpots <= RandomMapWaypointCount(scenario))
			Set_Start_Entry_Count(Scen->NumCoopHumanStartSpots);
		else
			Set_Start_Entry_Count(RandomMapWaypointCount(scenario));
		Fill_Start_Combos(window);
		Fill_Team_Combos(window);
		Reset_Slot_Teams(-1);
		DisplayGameopts(window, TRUE);
		Draw_Player_List(0, false);
		return FALSE;
	}
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x00792BE0
void __fastcall Show_Wait_Window(int id, WideWstring const & text, char wait)
{
	HWND dialog = WS_Find_Dialog(IDD_WOL_WAITING);
	if (dialog) {
		g_ActiveWaitFlags |= id;
		if (text.length() > 0) {
			HWND list = GetDlgItem(dialog, IDC_TEXT);
			SendMessage(list, OD_SETTEXTW, 0, (LPARAM)text.text());
		}
	} else if (id) {
		HWND top = WS_Top_Window();
		HWND input = GetDlgItem(top, IDC_INPUT);
		Load_Wait_Cylo_Art();
		dialog = WS_Create_Dialog(ProgramInstance, IDD_WOL_WAITING, MainWindow, WOL_Waiting_Dialog_Proc, FALSE);
		OwnerDraw::Show_Dialog(dialog, IDD_WOL_WAITING);
		HWND list = GetDlgItem(dialog, IDC_TEXT);
		SendMessage(list, OD_SETTEXTW, 0, (LPARAM)text.text());
		g_ActiveWaitFlags = id;
		if (input) {
			SetFocus(input);
		}
	}
	if (wait && g_ActiveWaitFlags) {
		WS_Wait_Dialog(dialog, (bool (*)(void))Wait_Callback_Thunk, false, true, false);
	}
}

extern int g_WaitDialogDelay;

// Shows the wait dialog once it has been up for g_WaitDialogDelay.
#define WAIT_DIALOG_TIMER	0x45

// FUNCTION: GAMEMD 0x00792CF0
BOOL CALLBACK WOL_Waiting_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message) {
		case WM_INITDIALOG:
			return FALSE;

		case WM_DESTROY:
			KillTimer(window, WAIT_DIALOG_TIMER);
			return FALSE;

		case WM_ERASEBKGND:
			return TRUE;

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_CHECK_STATUS:
					Do_Web_Page_Dialog("NetStatus");
					return FALSE;

				case IDC_DISCON:
					SetEvent(g_WaitEventHandles[EV_ABORT]);
					WS_Destroy_Dialog(window, IDOK);
					break;
			}
			break;

		case WM_TIMER:
			if (wparam == WAIT_DIALOG_TIMER) {
				ShowWindow(window, SW_SHOW);
				KillTimer(window, WAIT_DIALOG_TIMER);
				return FALSE;
			}
			break;

		case OD_SUBCLASSED:
			SendMessage(window, OD_SETTOP, 0, TRUE);
			SetTimer(window, WAIT_DIALOG_TIMER, g_WaitDialogDelay, NULL);
			Set_Dialog_Waiting(window);
			HWND item = GetDlgItem(window, IDC_WAIT_ANIMATION);
			PostMessage(item, OD_SETFRAME, 0, 0);
			PostMessage(item, OD_STARTANIM, 0, 0);
			return FALSE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x00792E90
void __fastcall Set_Wait_Dialog_Text(wchar_t const * text)
{
	HWND dialog = WS_Find_Dialog(IDD_WOL_WAITING);
	if (dialog) {
		SendDlgItemMessage(dialog, IDC_TEXT, OD_SETTEXTW, 0, (LPARAM)text);
	}
}

// FUNCTION: GAMEMD 0x00792EC0
void __fastcall Close_Wonline_Wait(unsigned int mask)
{
	HWND dialog = WS_Find_Dialog(IDD_WOL_WAITING);
	if (dialog) {
		g_ActiveWaitFlags &= ~mask;
		if (g_ActiveWaitFlags == 0) {
			WS_Destroy_Dialog(dialog, 0);
		}
	}
	HWND top = WS_Top_Window();
	HWND input = GetDlgItem(top, IDC_INPUT);
	if (input) {
		SetFocus(input);
	}
}

#include "wsproto.h"
#include "fwtype.hh"

int WestwoodOnline_PingTimes[MAX_PLAYERS];
extern WinsockInterfaceClass * PacketTransport;
User g_OwnerUser;
bool __fastcall User_Is_Channel_Owner(Wstring & name);

// FUNCTION: GAMEMD 0x00792F10
void __fastcall User_List_To_Session_Players(User * unused)
{
	Session.NumPlayers = 1;
	for (int i = 0; i < g_UserList.length(); i++) {
		User user;
		g_UserList.get(user, i);
		NodeNameType * node = Find_Node(Wide_Text((char *)user.name));
		if (node && Is_Real_Player(node)) {
			node->Player.SquadID = user.squadID;
		}
		if (strcmpi((char *)user.name, g_NickName.get()) != 0) {
			if (user.flags & CHAT_USER_CHANNELOWNER) {
				NodeNameType * host = Find_Node(Wide_Text((char *)user.name));
				NetNumType net;
				NetNodeType addr;
				host->Address.Get_Address(net, addr);
				Session.HostAddress.Set_Address(net, addr, 0);
			}
			int ping = 0;
			g_pNetUtil->GetAvgPing(user.ipaddr, &ping);
			if (ping < 0) {
				ping = 0;
			}
			WestwoodOnline_PingTimes[Session.NumPlayers] = ping;
			Session.NumPlayers++;
		}
	}
	PacketTransport->Clear_Broadcast_Addresses();
	for (int p = 1; p < Session.Players.Count(); p++) {
		DebugString("Adding broadcast address %s\n", Session.Players[p]->Address.As_String(NULL));
		PacketTransport->Set_Broadcast_Address((char const *)&Session.Players[p]->Address, 0);
	}
	DebugString("User_List_To_Session_Players: Session.HostAddress = %s\n", Session.HostAddress.As_String(NULL));
}

// FUNCTION: GAMEMD 0x007930A0
bool Is_Channel_Owner(void)
{
	return User_Is_Channel_Owner(g_NickName);
}

// FUNCTION: GAMEMD 0x00793120
bool __fastcall User_Is_Channel_Owner(Wstring & name)
{
	User * host = Get_Channel_Host();
	if (!host) {
		return false;
	}
	if (strcmpi((char *)host->name, name.text()) != 0) {
		return false;
	}
	return true;
}

// FUNCTION: GAMEMD 0x007931A0
User * Get_Channel_Host(void)
{
	for (int i = 0; i < g_UserList.length(); i++) {
		g_UserList.get(g_OwnerUser, i);
		if (g_OwnerUser.flags & CHAT_USER_CHANNELOWNER) {
			return &g_OwnerUser;
		}
	}
	return NULL;
}

char g_ShowMOTD = 1;
int g_ServerType = -1;
int g_ListIconHeight = 14;
int g_BuddyColumns = 4;
int g_Col_BuddyMode = 210;
int g_Col_BuddyPassword = 227;
int g_Col_BuddyGameType = 240;
int g_Col_BuddyStatus = 257;
int g_Col_BuddyPing = 416;
int DAT_0084A1DC = 1;

// The rank lookup uses the player slot. For slots 4 through 7 it reads
// the first four checkbox IDs immediately following the four ranks.
enum { PlayerCheckboxOffset = 4 };

enum ReadinessControl {
	Player0Check = 1897,
	Player1Check = 1889,
	Player2Check = 1892,
	Player3Check = 1890,
	Player4Check = 1893,
	Player5Check = 1896,
	Player6Check = 1894,
	Player7Check = 1895
};
static int PlayerDialogValues[] = {
	1, 2, 0, 1,
	Player0Check, Player1Check, Player2Check, Player3Check, Player4Check, Player5Check, Player6Check, Player7Check,
};

char g_HasJoinedLobby = 1;
char g_LobbyPrefix[] = LOB_PREFIX;
char g_QuickMatchPrefix[] = "Lob_40_";
char g_WDTPrefix[] = "Lob_35_";
char g_QuickCoopPrefix[] = "Lob_39_";
int g_GameSKU = YURIS_REVENGE_SKU;
bool g_PlaintextPassword = true;
int g_LastJoinedGameIndex = -1;
int g_LastSelectedGameIndex = -1;
int DAT_0084A244 = -1;
int g_WaitDialogDelay = 7000;

// FUNCTION: GAMEMD 0x007931F0
void __fastcall Mark_Player_Checked(int index)
{
	if (index >= 0 && index < Session.Players.Count()) {
		HWND dialog = WS_Find_Dialog(IDD_WOL_CONNECTING);
		if (dialog) {
			HWND item = GetDlgItem(dialog, PlayerDialogValues[PlayerCheckboxOffset + index]);
			PlayerState.Checked[index] = true;
			SendMessage(item, BM_SETCHECK, BST_CHECKED, 0);
			PostMessage(dialog, WM_PAINT, 0, 0);
		}
	}
}

BOOL CALLBACK Player_Readiness_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

// FUNCTION: GAMEMD 0x00793250
void Open_Readiness_Dialog(void)
{
	HWND dialog = WS_Create_Dialog(ProgramInstance, IDD_WOL_CONNECTING, MainWindow, Player_Readiness_Dialog_Proc, FALSE);
	if (dialog) {
		OwnerDraw::Show_Dialog(dialog, IDD_WOL_CONNECTING);
	}
}

// FUNCTION: GAMEMD 0x00793280
BOOL CALLBACK Player_Readiness_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message) {
		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_COMMAND:
			{
				int id = LOWORD(wparam);
				switch (id) {
					case Player1Check:
					case Player3Check:
					case Player2Check:
					case Player4Check:
					case Player6Check:
					case Player7Check:
					case Player5Check:
					case Player0Check:
						if (PlayerState.Is_Checked(id - Player0Check)) {
							if (SendDlgItemMessage(window, id, BM_GETCHECK, 0, 0) == BST_UNCHECKED) {
								SendDlgItemMessage(window, id, BM_SETCHECK, BST_CHECKED, 0);
							}
						} else {
							if (SendDlgItemMessage(window, id, BM_GETCHECK, 0, 0) == BST_CHECKED) {
								SendDlgItemMessage(window, id, BM_SETCHECK, BST_UNCHECKED, 0);
							}
							return FALSE;
						}
						break;
				}
			}
			return FALSE;

		case WM_CTLCOLORMSGBOX:
		case WM_CTLCOLOREDIT:
		case WM_CTLCOLORLISTBOX:
		case WM_CTLCOLORBTN:
		case WM_CTLCOLORDLG:
		case WM_CTLCOLORSCROLLBAR:
		case WM_CTLCOLORSTATIC:
			return (BOOL)GetStockObject(BLACK_BRUSH);

		case OD_SUBCLASSED:
			{
				for (int i = 0; i < MAX_PLAYERS; i++) {
					HWND item = GetDlgItem(window, PlayerDialogValues[PlayerCheckboxOffset + i]);
					memset(PlayerState.Checked, 0, sizeof(PlayerState.Checked));
					if (i > Session.Players.Count() - 1) {
						DestroyWindow(item);
					}
				}
				for (int j = 0; j < Session.Players.Count(); j++) {
					HWND item = GetDlgItem(window, PlayerDialogValues[PlayerCheckboxOffset + j]);
					SendMessage(item, OD_SETTEXTW, 0, (LPARAM)Session.Players[j]);
					SendMessage(item, BM_SETCHECK, BST_UNCHECKED, 0);
				}
				SendMessage(window, OD_SETTOP, 0, TRUE);
				Set_Dialog_Waiting(window);
				ShowWindow(window, SW_SHOW);
			}
			return FALSE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x00793440
void Close_Readiness_Dialog(void)
{
	HWND dialog = WS_Find_Dialog(IDD_WOL_CONNECTING);
	if (dialog) {
		WS_Destroy_Dialog(dialog, 0);
	}
}

extern int g_ConnectionStatus[];

// FUNCTION: GAMEMD 0x00793460
void __fastcall Set_Connection_Status(int index, int value)
{
	if (index < Session.Players.Count()) {
		if (g_ConnectionStatus[index] < PlayerDialogValues[index]) {
			g_ConnectionStatus[index] = value;
		}
	}
}

// FUNCTION: GAMEMD 0x00793490
void Report_Connection_Errors(void)
{
	wchar_t message[256];

	User * host = Get_Channel_Host();
	if (!host) {
		return;
	}
	int host_slot = -1;
	for (int i = 0; i < Session.Players.Count(); i++) {
		if (stricmp(Wide_To_Narrow(Session.Players[i]->Name), (char *)host->name) == 0) {
			host_slot = i;
			break;
		}
	}
	bool reported = false;
	for (int slot = 0; slot < Session.Players.Count(); slot++) {
		switch (g_ConnectionStatus[slot]) {
			case TALK_REPORTED_PROBLEM:
				reported = true;
				DebugString("Player %s was unable to establish a connection\n", Wide_To_Narrow(Session.Players[slot]->Name));
				swprintf(message, StringTable::LoadString("TXT_TALK_REPORTED_PROBLEM", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x4998), Session.Players[slot]->Name);
				PMessagePrintf(ColorSystem, message);
				break;

			case TALK_LOCAL_PROBLEM:
				reported = true;
				DebugString("Unable to connect to player %s\n", Wide_To_Narrow(Session.Players[slot]->Name));
				swprintf(message, StringTable::LoadString("TXT_TALK_LOCAL_PROBLEM", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x49A2), Session.Players[slot]->Name);
				PMessagePrintf(ColorSystem, message);
				break;

			case TALK_FORWARDER_PROBLEM:
				reported = true;
				if (slot == host_slot) {
					DebugString("Unable to talk to the pserver port\n");
					PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_TALK_FORWARDER_PROBLEM_GUES", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x49AD));
				} else {
					DebugString("Player %s was unable to connect to the pserver port\n", Wide_To_Narrow(Session.Players[slot]->Name));
					swprintf(message, StringTable::LoadString("TXT_TALK_FORWARDER_PROBLEM_HOST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x49B0), Session.Players[slot]->Name);
					PMessagePrintf(ColorSystem, message);
				}
				break;

			case TALK_HOST_ABORTED:
				reported = true;
				DebugString("The game host reported a connection problem between players\n");
				PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_TALK_HOST_ABORTED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x49BB));
				break;
		}
	}
	if (!reported) {
		PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_FAILED_TO_TALK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x49C8));
	}
}

// FUNCTION: GAMEMD 0x00793710
unsigned short __fastcall Get_Port_Blitz_Port_Number(int send_port, int mangled_port, int unused, int port_spread)
{
	int port = send_port + mangled_port;
	if (port_spread != 1) {
		if (port_spread == 2) {
			port = mangled_port + send_port * 2;
		} else if (port_spread > 1) {
			port = mangled_port + send_port / 2 * port_spread + send_port % 2;
		} else if (port_spread < 0) {
			if (port_spread == -100) {
				port = mangled_port + send_port * 100;
			} else {
				port = send_port % 2 - send_port / 2 * port_spread + mangled_port;
			}
		}
	}
	DebugString("Get_Port_Blitz_Port_Number - send port = %d, mangled_port = %d, port_spread = %d, port = %d\n", send_port, mangled_port, port_spread, port);
	unsigned short result = port;
	if (result < 0x400) {
		result = 0x400;
	}
	return result;
}

// FUNCTION: GAMEMD 0x007937B0
int __fastcall Build_Player_Pairs(int (*pairs)[2])
{
	int order[MAX_PLAYERS];
	memset(order, 0, sizeof(order));
	int i = 0;
	int * out = order;
	for (; i < ARRAY_SIZE(Session.Slots); i++) {
		if (Is_Real_Player(Session.Slots[i])) {
			*out++ = i;
		}
	}
	for (int a = 0; a < Session.Players.Count(); a++) {
		for (int b = 0; b < Session.Players.Count() - 1; b++) {
			int cur_value = Session.PlayerFirewall[order[b]];
			int next_value = Session.PlayerFirewall[order[b + 1]];
			if (FirewallHelper.Rank_A(cur_value) < FirewallHelper.Rank_A(next_value)) {
				int temp = order[b];
				order[b] = order[b + 1];
				order[b + 1] = temp;
			}
		}
	}
	DebugString("Connection order = %d, %d, %d, %d, %d, %d\n", order[0], order[1], order[2], order[3], order[4], order[5]);
	int n = 0;
	DebugString("Connection pairs....\n");
	for (int x = 0; x < Session.Players.Count(); x++) {
		for (int y = x + 1; y < Session.Players.Count(); y++) {
			pairs[n][0] = order[x];
			pairs[n][1] = order[y];
			DebugString("\t%d & %d\n", order[x], order[y]);
			n++;
		}
	}
	return n;
}

// FUNCTION: GAMEMD 0x00793930
void __fastcall Register_Connection_State(char const * from, char const * to, int state)
{
	int from_slot = -1;
	int to_slot = -1;
	DebugString("Registering connection state from %s to %s. conn_state = %d\n", from, to, state);
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		if (stricmp(Wide_To_Narrow(Session.Slots[i]->Name), from) == 0) {
			from_slot = i;
		}
		if (stricmp(Wide_To_Narrow(Session.Slots[i]->Name), to) == 0) {
			to_slot = i;
		}
	}
	for (int j = 0; j < Session.NumConnectionPairs; j++) {
		if (Session.ConnectionPairs[j][0] == from_slot && Session.ConnectionPairs[j][1] == to_slot) {
			Session.ConnectionResults[j * 2] = state;
			return;
		}
		if (Session.ConnectionPairs[j][0] == to_slot && Session.ConnectionPairs[j][1] == from_slot) {
			Session.ConnectionResults[j * 2 + 1] = state;
			return;
		}
	}
}

// FUNCTION: GAMEMD 0x00793A10
void __fastcall Store_Player_Port(char const * name, unsigned short port)
{
	DebugString("Player %s is telling us we should send to port %d\n", name, port);
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		if (stricmp(Wide_To_Narrow(Session.Slots[i]->Name), name) == 0) {
			Session.OtherPlayersMangledPorts[i] = port;
			return;
		}
	}
}

// FUNCTION: GAMEMD 0x00793A70
void __fastcall Send_User_Port(char const * name, unsigned short port)
{
	char text[256];
	User * user = NULL;
	for (int i = 0; i < g_UserList.length(); i++) {
		g_UserList.getPointer(&user, i);
		if (stricmp(name, (char *)user->name) == 0) {
			text[0] = 'Z';
			text[1] = '4';
			sprintf(text + 2, "%d", port);
			DebugString("Sending string %s to user %s\n", text, name);
			g_pChat->RequestPrivateGameOptions(user, text);
		}
	}
}

// FUNCTION: GAMEMD 0x00793B30
void __fastcall Send_Public_Options(int mode, char const * options)
{
	char text[256];
	text[0] = 'Z';
	text[1] = '1';
	text[2] = (char)(mode + '0');
	if (options) {
		strcpy(text + 3, options);
	} else {
		text[3] = 0;
	}
	DebugString("Sending public options string %s\n", text);
	g_pChat->RequestPublicGameOptions(text);
}

// FUNCTION: GAMEMD 0x00793BB0
void Resend_Pending_Requests(void)
{
	for (int i = 0; i < Session.KeepAliveCount; ++i) {
		if (Session.KeepAliveTimers[i] == 0) {
			GlobalPacketType packet;
			memset(&packet, 0, sizeof(packet));
			packet.Command = NET_PING;
			strcpy(packet.Name, g_NickName.get());
			char const *name = Wide_To_Narrow(Session.Slots[Session.KeepAliveSlots[i]]->Name);
			DebugString("Sending keepalive NET_PING packet to %s\n", name);
			Ipx.Send_Global_Message_To_Name(&packet, offsetof(GlobalPacketType, GameInfo), 0, Session.Slots[Session.KeepAliveSlots[i]]->Name);
			Session.KeepAliveTimers[i] = CDTimerClass<SystemTimerClass>(20 * TIMER_SECOND);
		}
	}
}

// FUNCTION: GAMEMD 0x00793CD0
void __fastcall Queue_Peer_Timeout(int slot)
{
	Session.KeepAliveSlots[Session.KeepAliveCount] = slot;
	Session.KeepAliveTimers[Session.KeepAliveCount] = 20 * TIMER_SECOND;
	Session.KeepAliveCount++;
}

// How far a connection between two players has come.
#define CONNRESULT_FAILED		0
#define CONNRESULT_TRY1			1
#define CONNRESULT_CONNECTED	11

// FUNCTION: GAMEMD 0x00793D20
unsigned char __fastcall Start_Talking_To(int partner, int tag, int retries)
{
	CDTimerClass<SystemTimerClass> timeout;
	CDTimerClass<SystemTimerClass> resend_timer;
	bool mangling = true;
	int packet_len = 0;
	IPXAddressClass address;
	int peek_packet = 0;
	bool gotit = false;
	DebugString("Start_Talking_To player %d, retries = %d\n", partner, retries);

	int session_players_index = -1;
	for (int i = 0; i < Session.Players.Count(); i++) {
		const wchar_t * slot_name = Session.Slots[partner]->Name;
		char * player_name = Wide_To_Narrow(Session.Players[i]->Name);
		if (stricmp(player_name, Wide_To_Narrow(slot_name)) == 0) {
			session_players_index = i;
		}
	}
	if (session_players_index == -1) {
		Send_Public_Options(CONNRESULT_FAILED, NULL);
		DebugString("session_players_index == %d, returning false from Start_Talking_To.\n", session_players_index);
		return false;
	}

	for (int n = 0; n < MAX_PLAYERS && Session.NatPeerNames[n][0]; n++) {
		if (stricmp(Session.NatPeerNames[n], Wide_To_Narrow(Session.Slots[partner]->Name)) == 0) {
			DebugString("Behind the same NAT, mangling == false\n");
			mangling = false;
			break;
		}
	}

	int their_firewall = Session.PlayerFirewall[partner];
	if (mangling && !FirewallHelper.Is_NAT(their_firewall) && !FirewallHelper.Is_NAT(FirewallHelper.Get_Raw_Firewall_Behavior())) {
		DebugString("Both have crap firewalls, or modems, or somesuch. mangling = false\n");
		mangling = false;
	}

	int trying = 0;
	unsigned short last_send_port = 0;
	unsigned short my_mangled_port = 0;
	GlobalPacketType packet;
	GlobalPacketType receive_packet;
	unsigned short product_id;

	do {
		DebugString("Sending keep alive packets\n");
		Resend_Pending_Requests();

		if (!mangling) {
			unsigned short port = Session.PlayerPorts[session_players_index];
			DebugString("Easy mangling, Session.OtherPlayersMangledPorts[%d] = %d\n", partner, port);
			Session.OtherPlayersMangledPorts[partner] = port;
		} else {
			int behavior = FirewallHelper.Get_Raw_Firewall_Behavior();
			unsigned short mangled_port = 0;

			DebugString("Raw firewall behavior is %d\n", behavior);
			if ((behavior & FIREWALL_TYPE_DESTINATION_PORT_DELTA) == 0) {
				DebugString("No destination port delta - looking for earlier connections at the same address\n");
				for (int r = 0; r < Session.KeepAliveCount; r++) {
					int slot = Session.KeepAliveSlots[r];
					IPXAddressClass old_address = Session.Slots[slot]->Address;
					if (old_address.Is_Same_Node(Session.Slots[partner]->Address)) {
						mangled_port = Session.MyMangledPorts[slot];
						DebugString("Found old connection port number to use - port number %d\n", mangled_port);
					}
				}
			}

			if (mangled_port == 0) {
				DebugString("Work out what my port will be.\n");
				for (int p = 0; p < Session.Players.Count(); p++) {
					const wchar_t * player_name = Session.Players[p]->Name;
					char * name = Wide_To_Narrow(player_name);
					if (stricmp(name, g_NickName.get()) == 0) {
						unsigned short base_port = Session.PlayerPorts[p];
						DebugString("My default port = %d\n", base_port);
						mangled_port = FirewallHelper.Get_Next_Mangled_Source_Port(base_port);
						DebugString("My mangled port = %d\n", mangled_port);
						break;
					}
				}
			}

			Send_User_Port(Wide_To_Narrow(Session.Slots[partner]->Name), mangled_port);
			my_mangled_port = mangled_port;
		}

		timeout = CDTimerClass<SystemTimerClass>(6 * TIMER_SECOND);
		if (trying > 0) {
			timeout = CDTimerClass<SystemTimerClass>(4 * TIMER_SECOND);
		}
		while (timeout.Value() != 0 && ((mangling == true && Session.OtherPlayersMangledPorts[partner] == last_send_port) || (mangling == false && Session.OtherPlayersMangledPorts[partner] == 0))) {
			WOL_Wait_Callback();
		}

		last_send_port = Session.OtherPlayersMangledPorts[partner];
		if (last_send_port != 0) {
			DebugString("Session.OtherPlayersMangledPorts[%d] != 0\n", partner);
			Session.PlayerPorts[session_players_index] = Session.OtherPlayersMangledPorts[partner];
			Session.Players[session_players_index]->Address.Set_Port(Session.OtherPlayersMangledPorts[partner]);
			Session.Slots[partner]->Address.Set_Port(Session.OtherPlayersMangledPorts[partner]);

			memset(&packet, 0, offsetof(GlobalPacketType, GameInfo));
			packet.Command = NET_PORT_PROBE;
			strcpy(packet.Name, g_NickName.get());

			if (FirewallHelper.Is_Netgear() && !FirewallHelper.Is_Netgear(Session.PlayerFirewall[partner])) {
				DebugString("Doing the netgear sleep thing\n");
				CDTimerClass<SystemTimerClass> netgear_timer(4 * TIMER_SECOND);
				while (netgear_timer.Value() != 0) {
					WOL_Wait_Callback();
				}
			}

			const wchar_t * slot_name = Session.Slots[partner]->Name;
			char * name = Wide_To_Narrow(slot_name);
			DebugString("Sending NET_PORT_PROBE packet to %s at port %d\n", name, Session.PlayerPorts[session_players_index]);
			timeout = CDTimerClass<SystemTimerClass>(6 * TIMER_SECOND);
			resend_timer = CDTimerClass<SystemTimerClass>(0);

			do {
				if (resend_timer == 0) {
					DebugString("Sending NET_PORT_PROBE packet to player %S\n", Session.Slots[partner]->Name);
					Ipx.Send_Global_Message_To_Name(&packet, offsetof(GlobalPacketType, GameInfo), 0, Session.Slots[partner]->Name);
					resend_timer = CDTimerClass<SystemTimerClass>(TIMER_SECOND / 2);
				}
				WOL_Wait_Callback();

				if (!gotit) {
					if (peek_packet >= Ipx.Global_Num_Receive()) {
						peek_packet = 0;
					}
					if (Ipx.Peek_Global_Message(peek_packet, (int)&receive_packet, (int)&packet_len, (int)&address, (int)&product_id, NULL) && product_id == IPXGlobalConnClass::COMMAND_AND_CONQUER4) {
						if (receive_packet.Command == NET_PING || receive_packet.Command == NET_PORT_PROBE) {
							if (receive_packet.Command == NET_PORT_PROBE) {
								DebugString("Got NET_PORT_PROBE packet\n");
								if (Session.Players[session_players_index]->Address.Is_Same_Node(address)) {
									if (stricmp(Wide_To_Narrow(Session.Slots[partner]->Name), receive_packet.Name) == 0) {
										DebugString("Got NET_PORT_PROBE packet from %s\n", receive_packet.Name);
										Send_Public_Options(CONNRESULT_CONNECTED, receive_packet.Name);
										Mark_Player_Checked(session_players_index);
										Queue_Peer_Timeout(partner);
										gotit = true;
										Session.MyMangledPorts[partner] = my_mangled_port;
									}
								}
							}
							Ipx.Mark_Global_Message_Read(peek_packet);
						}
					}
				}

				if (gotit && Session.ConnectionResults[tag] == CONNRESULT_CONNECTED) {
					DebugString("Got connection result - my packet must have got through\n");
					break;
				}

				int result = Session.ConnectionResults[tag];
				if (result >= CONNRESULT_TRY1 && result < CONNRESULT_CONNECTED) {
					int their_try = result - CONNRESULT_TRY1;
					if (their_try > trying) {
						DebugString("Other player is trying again - their_try = %d\n", their_try);
						trying = their_try - 1;
						break;
					}
				}
				peek_packet++;
			} while (timeout.Value() != 0);
		}

		if (gotit && Session.ConnectionResults[tag] == CONNRESULT_CONNECTED) {
			DebugString("gotit && Session.ConnectionResults[completion_index] == CONNRESULT_CONNECTED\n");
			break;
		}
		if (trying >= retries) {
			DebugString("trying >= retries\n");
			break;
		}
		trying++;
		Send_Public_Options(trying + CONNRESULT_TRY1, Wide_To_Narrow(Session.Slots[partner]->Name));
		DebugString("Trying again - trying = %d\n", trying);
	} while (true);

	return gotit;
}


#include "wspudp.h"

#include <snmp.h>

struct tConnInfoStruct {
	unsigned int State;
	unsigned long LocalIP;
	unsigned short LocalPort;
	unsigned long RemoteIP;
	unsigned short RemotePort;
};

BOOL (__stdcall * SnmpExtensionInitPtr)(DWORD uptime, HANDLE * trap_event, AsnObjectIdentifier * first_region);
BOOL (__stdcall * SnmpExtensionQueryPtr)(BYTE pdu_type, SnmpVarBindList * bind_list, AsnInteger32 * error_status, AsnInteger32 * error_index);
LPVOID (__stdcall * SnmpUtilMemAllocPtr)(DWORD bytes);
VOID (__stdcall * SnmpUtilMemFreePtr)(LPVOID mem);

#include "ownertalk.h"
#include "wolapi/downloaddefs.h"
#include "wdtowner.hh"

extern int Frame;
bool Connect_Player_Pairs(void);

// How agreeing with the other players on the map went.
#define SCENARIO_TRANSFER_OK		0
#define SCENARIO_TRANSFER_REFUSED	1	// A player did not answer or is not ready to go.
#define SCENARIO_TRANSFER_MISMATCH	2	// A player does not have the map and could not be sent it.

int __fastcall Negotiate_Scenario_Transfer(bool go);
unsigned char __fastcall Start_Talking_To(int partner, int tag, int retries);
void Resend_Pending_Requests(void);

// FUNCTION: GAMEMD 0x007947B0
bool Connect_Player_Pairs(void)
{
	CDTimerClass<SystemTimerClass> timer;
	int tag = -1;
	int partner;
	Session.KeepAliveCount = 0;
	memset(Session.MyMangledPorts, 0, sizeof(Session.MyMangledPorts));
	g_SuspendChatPump = 0;
	if (!Session.NumConnectionPairs) {
		return false;
	}
	Session.Allocate_Player_Ports();
	Mark_Player_Checked(0);
	DebugString("Session.NumConnectionPairs = %d\n", Session.NumConnectionPairs);
	for (int i = 0; i < Session.NumConnectionPairs; i++) {
		int first = Session.ConnectionPairs[i][0];
		int second = Session.ConnectionPairs[i][1];
		partner = -1;
		NodeNameType * one = Session.Slots[first];
		NodeNameType * two = Session.Slots[second];
		char const * first_name = Wide_To_Narrow(one->Name);
		DebugString("Connecting pair %d, %s and %s\n", i, first_name, Wide_To_Narrow(two->Name));
		char const * name = Wide_To_Narrow(Session.Slots[first]->Name);
		if (stricmp(name, g_NickName.get()) == 0) {
			partner = second;
			tag = i * 2 + 1;
			Session.ConnectionResults[i * 2] = CONNRESULT_CONNECTED;
		}
		name = Wide_To_Narrow(Session.Slots[second]->Name);
		if (stricmp(name, g_NickName.get()) == 0) {
			partner = first;
			tag = i * 2;
			Session.ConnectionResults[i * 2 + 1] = CONNRESULT_CONNECTED;
		}
		if (partner != -1) {
			int retries;
			if (FirewallHelper.Rank_B(Session.PlayerFirewall[first]) > FirewallHelper.Rank_B(Session.PlayerFirewall[second])) {
				retries = FirewallHelper.Rank_B(Session.PlayerFirewall[first]);
			} else {
				retries = FirewallHelper.Rank_B(Session.PlayerFirewall[second]);
			}
			DebugString("About to enter Start_Talking_To, retries = %d", retries);
			if (!Start_Talking_To(partner, tag, retries)) {
				DebugString("Something went horribly wrong\n");
				return false;
			}
		} else {
			DebugString("Waiting for other guys to connect\n");
			timer = CDTimerClass<SystemTimerClass>(16 * TIMER_SECOND);
			int best = 0;
			do {
				Sleep(5);
				WOL_Wait_Callback();
				Resend_Pending_Requests();
				int res1 = Session.ConnectionResults[i * 2];
				int res2 = Session.ConnectionResults[i * 2 + 1];
				if ((res1 == CONNRESULT_CONNECTED || res1 == CONNRESULT_FAILED) && (res2 == CONNRESULT_CONNECTED || res2 == CONNRESULT_FAILED)) {
					DebugString("Got both results - woohoo!\n");
					break;
				}
				if (res1 >= CONNRESULT_TRY1 && res1 < CONNRESULT_CONNECTED && res1 - CONNRESULT_TRY1 > best) {
					DebugString("Connecting player 1 is trying again - try_now = %d\n", res1 - CONNRESULT_TRY1);
					best = res1 - CONNRESULT_TRY1;
					timer = CDTimerClass<SystemTimerClass>(14 * TIMER_SECOND);
				}
				if (res2 >= CONNRESULT_TRY1 && res2 < CONNRESULT_CONNECTED && res2 - CONNRESULT_TRY1 > best) {
					DebugString("Connecting player 2 is trying again - try_now = %d\n", res2 - CONNRESULT_TRY1);
					best = res2 - CONNRESULT_TRY1;
					timer = CDTimerClass<SystemTimerClass>(14 * TIMER_SECOND);
				}
			} while (timer.Value() != 0);
		}
		if (Session.ConnectionResults[i * 2] != CONNRESULT_CONNECTED) {
			DebugString("res1 != CONNRESULT_CONNECTED\n");
			return false;
		}
		if (Session.ConnectionResults[i * 2 + 1] != CONNRESULT_CONNECTED) {
			DebugString("res2 != CONNRESULT_CONNECTED\n");
			return false;
		}
		DebugString("Connection good, next pair\n");
	}
	DebugString("Everyones happy\n");
	return true;
}

// FUNCTION: GAMEMD 0x00794BA0
void Start_Game_Now(void)
{
	DebugString("Start_Game_Now\n");
	g_StartGameRunning = true;
	if (g_UserList.length() == 0) {
		g_GameStarted = GAME_START_NONE;
		if (Is_Matchmaking_Session()) {
			Set_Match_State(MATCH_STATE_FINISHED, -1, MATCH_FAILURE_NONE);
		}
		g_GameStartRequested = false;
		Start_Network_Session();
		g_StartGameReceived = false;
		g_StartGameRunning = false;
		return;
	}

	PacketTransport->Discard_In_Buffers();
	PacketTransport->Discard_Out_Buffers();
	memset(g_ConnectionStatus, -1, MAX_PLAYERS * sizeof(int));
	Open_Readiness_Dialog();
	for (int wait = 0; wait < 100; wait++) {
		Call_Back();
	}
	Ipx.Discard_Old_Global_Packets(5 * TIMER_SECOND);

	bool verified = Connect_Player_Pairs();
	if (!verified) {
		g_SuspendChatPump = 0;
		if (!Is_Channel_Owner()) {
			DebugString("Failed to verify connection paths\n");
		}
	}

	int result = Negotiate_Scenario_Transfer(verified);
	if (result) {
		DebugString("Negotiate_Scenario_Transfer failed\n");
		if (result == SCENARIO_TRANSFER_MISMATCH) {
			ODMessageBox(StringTable::LoadString("TXT_SCENARIOS_DO_NOT_MATCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x4F44), MB_OK, Wait_Callback_Thunk, false);
		}
		Close_Readiness_Dialog();
		g_GameStarted = GAME_START_NONE;
		if (Is_Matchmaking_Session()) {
			Set_Match_State(MATCH_STATE_FINISHED, -1, MATCH_FAILURE_NONE);
		}
		g_GameStartRequested = false;
		Report_Connection_Errors();
		Start_Network_Session();
		g_StartGameReceived = false;
		g_StartGameRunning = false;
		g_PlayingNetGame = true;
		DebugString("setting EV_EXIT\n");
		SetEvent(g_WaitEventHandles[EV_EXIT]);
		DebugString("Request channel leave in game start after scenario mismatch\n");
		g_pChat->RequestChannelLeave();
		if (Session.WOLWelcomeChoice == WOL_CHOICE_QUICK_MATCH || Session.WOLWelcomeChoice == WOL_CHOICE_QUICK_COOP || Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
			Set_Chat_Auto_Reply(true, StringTable::LoadString("TXT_AWAY_QUICKMATCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x4F69));
		} else {
			Set_Chat_Auto_Reply(false, L"");
		}
		return;
	}

	DebugString("Negotiate_Scenario_Transfer succeeded\n");
	for (int p = 0; p < Session.Players.Count(); p++) {
		if (Session.PlayerPorts[p] == 0) {
			Session.PlayerPorts[p] = UDPInterfaceClass::UDPListenPort;
		}
	}
	User * host = Get_Channel_Host();
	if (host) {
		for (int h = 0; h < Session.Players.Count(); h++) {
			if (stricmp(Wide_To_Narrow(Session.Players[h]->Name), (char *)host->name) == 0) {
				Session.PacketRouterPort = Session.PlayerPorts[h];
				break;
			}
		}
	}

	DebugString("Closing Verify Connections Dialog\n");
	Close_Readiness_Dialog();
	DebugString("Closed Verify Connections Dialog\n");

	if (!(Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION)) {
		Session.House = HOUSE_GOOD;
	}

	Session.FrameSendRate = 5;
	switch (Session.Options.GameSpeed) {
		case 0:
			Session.MaxAhead = 40;
			Session.PrecalcDesiredFrameRate = 60;
			Session.FrameSendRate = 10;
			break;
		case 1:
			Session.MaxAhead = 40;
			Session.PrecalcDesiredFrameRate = 45;
			Session.FrameSendRate = 10;
			break;
		case 2:
			Session.MaxAhead = 30;
			Session.PrecalcDesiredFrameRate = 30;
			break;
		case 3:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 20;
			break;
		case 4:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 15;
			break;
		case 5:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 12;
			break;
		default:
			Session.MaxAhead = 10;
			Session.PrecalcDesiredFrameRate = 10;
			break;
	}
	if (Session.UsePacketRouter) {
		Session.MaxAhead += 20;
	}
	Session.PrecalcMaxAhead = 0;
	if (!Is_Channel_Owner()) {
		Session.PrecalcDesiredFrameRate = 0;
	}

	int worst = 0;
	for (int q = 0; q < MAX_PLAYERS; q++) {
		if (WestwoodOnline_PingTimes[q] > worst) {
			worst = WestwoodOnline_PingTimes[q];
		}
	}
	if (Session.UsePacketRouter) {
		worst *= 2;
	}

	Session.LatencyFudge = 1;
	if (worst != 0 && worst != 1000) {
		DebugString("Max ping is %d ms\n", worst);
		if (worst > 1000) {
			Session.LatencyFudge = 2;
		} else if (worst < 600) {
			Session.LatencyFudge = 1;
		}
		int ticks = TIMER_SECOND * worst / 1000;
		ticks += 120 * ticks / 100;
		Ipx.Set_Timing(ticks, (unsigned int)-1, ticks * 8);
		if (Is_Channel_Owner()) {
			unsigned ahead;
			switch (Session.LatencyFudge) {
				case 0:
				case 1:
					ahead = Session.MaxAhead;
					break;
				case 2:
					ahead = (Session.MaxAhead / 2) + Session.MaxAhead;
					break;
				case 3:
					ahead = Session.MaxAhead * 2;
					break;
				default:
					ahead = Session.PrecalcMaxAhead;
					break;
			}
			ahead = 10 * (ahead / 10);
			Session.PrecalcMaxAhead = ahead;
		}
	} else {
		DebugString("Ping times not available - Using defaults\n");
		Session.PrecalcMaxAhead = 10 * (Session.MaxAhead / 10);
		if ((unsigned)Session.PrecalcMaxAhead <= 10) {
			Session.PrecalcMaxAhead = 10;
		}
	}

	DebugString("PrecalcMaxAhead is %d\n", Session.PrecalcMaxAhead);
	DebugString("PrecalcDesiredFrameRate is %d\n", Session.PrecalcDesiredFrameRate);
	DebugString("LatencyFudge is %d\n", Session.LatencyFudge);
	DebugString("FrameSendRate is %d\n", Session.FrameSendRate);
	Session.MaxMaxAhead = Session.MaxAhead;
	memset(Session.ConnectionStats, 0, sizeof(Session.ConnectionStats));
	UDPInterfaceClass::UDPListenPort = 1234;
	Options.GameSpeed = Session.Options.GameSpeed;
	AlternateSendPort = 1235;
	AlternateListenPort = 1236;
	PacketRouterLocalPort = 1237;
	Frame = 0;
	if (Session.UsePacketRouter) {
		OwnerTalk.Wait_For_Router_Shutdown(2000, true);
	}
	WestwoodOnline_Clan1_Players[0] = 0;
	WestwoodOnline_Clan2_Players[0] = 0;

	if (Is_Current_Channel_Flag_8()) {
		User * user = NULL;
		int squad1 = 0;
		int squad2 = 0;
		for (int i = 0; i < g_UserList.length(); i++) {
			g_UserList.getPointer(&user, i);
			if (squad1 == 0 || squad1 == (int)user->squadID) {
				strcat(WestwoodOnline_Clan1_Players, (char *)user->name);
				strcat(WestwoodOnline_Clan1_Players, ",");
				squad1 = user->squadID;
			} else if (squad2 == 0 || squad2 == (int)user->squadID) {
				strcat(WestwoodOnline_Clan2_Players, (char *)user->name);
				strcat(WestwoodOnline_Clan2_Players, ",");
				squad2 = user->squadID;
			}
		}
	}
	if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
		User * user = NULL;
		for (int i = 0; i < g_UserList.length(); i++) {
			g_UserList.getPointer(&user, i);
			if (g_UserInfo[i].House == HOUSE_GOOD) {
				strcat(WestwoodOnline_Clan1_Players, (char *)user->name);
				strcat(WestwoodOnline_Clan1_Players, ",");
			} else {
				strcat(WestwoodOnline_Clan2_Players, (char *)user->name);
				strcat(WestwoodOnline_Clan2_Players, ",");
			}
		}
	}

	DebugString("setting EV_STARTGAME\n");
	SetEvent(g_WaitEventHandles[EV_STARTGAME]);
	if (Is_Matchmaking_Session()) {
		Set_Match_State(MATCH_STATE_FINISHED, -1, MATCH_FAILURE_NONE);
	}
	g_PlayingNetGame = true;
	DebugString("Request channel leave in game start\n");
	g_pChat->RequestChannelLeave();
	PregameSetup();
	g_StartGameReceived = false;
	g_StartGameRunning = false;
	DebugString("Leaving Start_Game_Now\n");
}

// FUNCTION: GAMEMD 0x00795650
bool __fastcall Find_Local_Address(IPXAddressClass * address)
{
	enum {
		ESTABLISHED = 5
	};

	enum {
		tcpConnState = 1,
		tcpConnLocalAddress,
		tcpConnLocalPort,
		tcpConnRemAddress,
		tcpConnRemPort
	};

	char server_name[128];
	unsigned char server_address[4];
	unsigned char remote_address[4];
	HANDLE trap_handle;
	AsnObjectIdentifier first_supported_region;
	DynamicVectorClass<tConnInfoStruct *> connection_list;
	int last_field;
	int index;
	AsnInteger error_status;
	AsnInteger error_index;
	int conn_entry_type_index;
	int conn_entry_type;
	bool found;
	unsigned int server_port = 0;
	NetNumType net;
	NetNodeType node;

	if (g_CurrentServerIndex < 1 || g_CurrentServerIndex >= g_Servers.length()) {
		return(false);
	}

	DebugString("Finding local address used to talk to the chat server\n");

	Server * server = NULL;
	g_Servers.getPointer(&server, g_CurrentServerIndex);
	memset(server_name, 0, sizeof(server_name));
	strncpy(server_name, (char *)server->conndata + 4, sizeof(server_name));

	char * semi_colon_ptr = strchr(server_name, ';');
	if (semi_colon_ptr) {
		*semi_colon_ptr = 0;
		sscanf(semi_colon_ptr + 1, "%d", &server_port);
	} else {
		DebugString("Failed to parse server name\n");
		return(false);
	}
	DebugString("Current chat server name is %s\n", server_name);
	DebugString("Chat server port is %d\n", server_port);

	DebugString("About to call gethostbyname\n");
	hostent * host_info = gethostbyname(server_name);

	if (!host_info) {
		DebugString("gethostbyname failed! Error code %d\n", WSAGetLastError());
		return(false);
	}

	memcpy(server_address, &host_info->h_addr_list[0][0], sizeof(server_address));
	unsigned long temp = *((unsigned long *)(&server_address[0]));
	temp = ntohl(temp);
	*((unsigned long *)(&server_address[0])) = temp;

	DebugString("Host address is %d.%d.%d.%d\n", server_address[3], server_address[2], server_address[1], server_address[0]);

	DebugString("About to load INETMIB1.DLL\n");

	HINSTANCE mib_ii_dll = LoadLibraryA("inetmib1.dll");
	if (mib_ii_dll == NULL) {
		DebugString("Failed to load INETMIB1.DLL\n");
		return(false);
	}

	DebugString("About to load SNMPAPI.DLL\n");

	HINSTANCE snmpapi_dll = LoadLibraryA("snmpapi.dll");
	if (snmpapi_dll == NULL) {
		DebugString("Failed to load SNMPAPI.DLL\n");
		FreeLibrary(mib_ii_dll);
		return(false);
	}

	SnmpExtensionInitPtr = (BOOL (__stdcall *)(DWORD, HANDLE *, AsnObjectIdentifier *))GetProcAddress(mib_ii_dll, "SnmpExtensionInit");
	SnmpExtensionQueryPtr = (BOOL (__stdcall *)(BYTE, SnmpVarBindList *, AsnInteger32 *, AsnInteger32 *))GetProcAddress(mib_ii_dll, "SnmpExtensionQuery");
	SnmpUtilMemAllocPtr = (LPVOID (__stdcall *)(DWORD))GetProcAddress(snmpapi_dll, "SnmpUtilMemAlloc");
	SnmpUtilMemFreePtr = (VOID (__stdcall *)(LPVOID))GetProcAddress(snmpapi_dll, "SnmpUtilMemFree");
	if (SnmpExtensionInitPtr == NULL || SnmpExtensionQueryPtr == NULL || SnmpUtilMemAllocPtr == NULL || SnmpUtilMemFreePtr == NULL) {
		DebugString("Failed to get proc addresses for linked functions\n");
		FreeLibrary(snmpapi_dll);
		FreeLibrary(mib_ii_dll);
		return(false);
	}

	SnmpVarBindList * bind_list_ptr = (SnmpVarBindList *)SnmpUtilMemAllocPtr(sizeof(SnmpVarBindList));
	SnmpVarBind * bind_ptr = (SnmpVarBind *)SnmpUtilMemAllocPtr(sizeof(SnmpVarBind));

	DebugString("About to init INETMIB1.DLL\n");
	int ok = SnmpExtensionInitPtr(GetTickCount(), &trap_handle, &first_supported_region);

	if (!ok) {
		DebugString("Failed to init the .dll\n");
		SnmpUtilMemFreePtr(bind_list_ptr);
		SnmpUtilMemFreePtr(bind_ptr);
		FreeLibrary(snmpapi_dll);
		FreeLibrary(mib_ii_dll);
		return(false);
	}

	unsigned int mib_ii_name[] = {1,3,6,1,2,1,6,13,1,1};
	unsigned int * mib_ii_name_ptr = (unsigned int *)SnmpUtilMemAllocPtr(sizeof(mib_ii_name));
	memcpy(mib_ii_name_ptr, mib_ii_name, sizeof(mib_ii_name));

	conn_entry_type_index = ARRAY_SIZE(mib_ii_name) - 1;

	bind_ptr->name.idLength = ARRAY_SIZE(mib_ii_name);
	bind_ptr->name.ids = mib_ii_name;
	bind_list_ptr->list = bind_ptr;
	bind_list_ptr->len = 1;

	last_field = 1;
	index = 0;

	while (true) {

		if (!SnmpExtensionQueryPtr(SNMP_PDU_GETNEXT, bind_list_ptr, &error_status, &error_index)) {
			DebugString("SnmpExtensionQuery returned false\n");
			SnmpUtilMemFreePtr(bind_list_ptr);
			SnmpUtilMemFreePtr(bind_ptr);
			FreeLibrary(snmpapi_dll);
			FreeLibrary(mib_ii_dll);
			return(false);
		}

		if (bind_ptr->name.idLength < ARRAY_SIZE(mib_ii_name)) {
			break;
		}

		conn_entry_type = bind_ptr->name.ids[conn_entry_type_index];

		if (last_field != conn_entry_type) {
			index = 0;
			last_field = conn_entry_type;
		}

		switch (conn_entry_type) {

			case tcpConnState:
			{
				tConnInfoStruct * new_conn = new tConnInfoStruct;
				new_conn->State = bind_ptr->value.asnValue.number;
				connection_list.Add(new_conn);
				break;
			}

			case tcpConnLocalAddress:
				connection_list[index]->LocalIP = *((unsigned long *)bind_ptr->value.asnValue.address.stream);
				index++;
				break;

			case tcpConnLocalPort:
				connection_list[index]->LocalPort = (unsigned short)bind_ptr->value.asnValue.number;
				index++;
				break;

			case tcpConnRemAddress:
				connection_list[index]->RemoteIP = *((unsigned long *)bind_ptr->value.asnValue.address.stream);
				index++;
				break;

			case tcpConnRemPort:
				connection_list[index]->RemotePort = (unsigned short)bind_ptr->value.asnValue.number;
				index++;
				break;
		}
	}

	SnmpUtilMemFreePtr(bind_list_ptr);
	SnmpUtilMemFreePtr(bind_ptr);
	SnmpUtilMemFreePtr(mib_ii_name_ptr);

	DebugString("Got %d connections in list, parsing...\n", connection_list.Count());

	found = false;
	while (connection_list.Count()) {
		tConnInfoStruct * connection = connection_list[0];

		temp = ntohl(connection->RemoteIP);
		memcpy(remote_address, (unsigned char *)&temp, sizeof(remote_address));

		if (!found && memcmp(remote_address, server_address, sizeof(remote_address)) == 0) {
			DebugString("Found connection with same remote address as server\n");

			if (server_port == 0 || server_port == (unsigned int)connection->RemotePort) {

				DebugString("Connection has same port\n");
				if (connection->State == ESTABLISHED) {
					DebugString("Connection is ESTABLISHED\n");
					memcpy(node, &connection->LocalIP, sizeof(connection->LocalIP));
					address->Set_Address(net, node, connection->LocalPort);
					found = true;
				} else {
					DebugString("Connection is not ESTABLISHED - skipping\n");
				}
			} else {
				DebugString("Connection has different port. Port is %d, looking for %d\n", connection->RemotePort, server_port);
			}
		}

		delete connection_list[0];
		connection_list.Delete_Index(0);
	}

	if (found) {
		DebugString("Using address %s to talk to chat server\n", address->As_String(NULL));
	}

	FreeLibrary(snmpapi_dll);
	FreeLibrary(mib_ii_dll);

	return(found);
}

void __fastcall WideToCharString(char * dest, wchar_t const * src, int count);

bool __fastcall Get_File_From_Host(char * name, int type, bool show_progress);
bool Send_Remote_File(char const * file_name, int gametype, bool send_to_all, bool show_progress);
void Clear_Starting_Points(void);

// FUNCTION: GAMEMD 0x00795CD0
int __fastcall Negotiate_Scenario_Transfer(bool go)
{
	GlobalPacketType packet;
	int responses[MAX_PLAYERS];
	bool no_scenario = false;
	bool dont_go = !go;
	int result = SCENARIO_TRANSFER_OK;

	Ipx.Clear_Global_Routed();
	Ipx.Set_Timing(50, (unsigned int)-1, 5000);

	if (Is_Channel_Owner()) {
		memset(&packet, 0, sizeof(packet));

		memset(responses, 0, sizeof(responses));
		int num_responses = 0;
		bool send_scenario = false;
		DebugString("About to wait for 'GO' response.\n");

		CDTimerClass<SystemTimerClass> response_timer;
		response_timer = 15 * TIMER_SECOND;
		if (dont_go) {
			response_timer = 5 * TIMER_SECOND;
		}

		do {
			Call_Back();
			if (Ipx.Get_Global_Message(&Session.GPacket, &Session.GPacketlen, &Session.GAddress, &Session.GProductID) && Session.GProductID == IPXGlobalConnClass::COMMAND_AND_CONQUER4) {
				DebugString("Packet is YR packet\n");

				for (int i = 1; i < Session.Players.Count(); i++) {
					if (Session.Players[i]->Address.Is_Same_Node(Session.GAddress) && stricmp(Wide_To_Narrow(Session.Players[i]->Name), Session.GPacket.Name) == 0) {
						if (!responses[i]) {
							if (Session.GPacket.Command == NET_REQ_SCENARIO) {
								DebugString("Packet type is NET_REQ_SCENARIO\n");
								responses[i] = Session.GPacket.Command;
								send_scenario = true;
								num_responses++;
							}
							if (Session.GPacket.Command == NET_READY_TO_GO) {
								DebugString("Packet type is NET_READY_TO_GO\n");
								responses[i] = Session.GPacket.Command;
								num_responses++;
							}
							if (Session.GPacket.Command == NET_DONT_GO) {
								DebugString("Packet type is NET_DONT_GO\n");
								responses[i] = Session.GPacket.Command;
								num_responses++;
								dont_go = true;
								Set_Connection_Status(i, TALK_REPORTED_PROBLEM);
							}
							if (Session.GPacket.Command == NET_NO_SCENARIO) {
								DebugString("Packet type is NET_NO_SCENARIO\n");
								responses[i] = Session.GPacket.Command;
								result = SCENARIO_TRANSFER_MISMATCH;
								dont_go = true;
								no_scenario = true;
								num_responses++;
							}
						}
					}
				}
			}
		} while (num_responses < Session.Players.Count() - 1 && response_timer);

		if (no_scenario) {
			result = SCENARIO_TRANSFER_MISMATCH;
		}

		if (!dont_go && !no_scenario && send_scenario && num_responses == Session.Players.Count() - 1) {
			while (WS_Destroy_Dialog(NULL, 0) == true) {
			}
			memset(Session.ScenarioRequests, 0, sizeof(Session.ScenarioRequests));
			Session.RequestCount = 0;
			for (int i = 1; i < Session.Players.Count(); i++) {
				if (responses[i] == NET_REQ_SCENARIO) {
					Session.ScenarioRequests[Session.RequestCount++] = (char)i;
				}
			}
			if (!Send_Remote_File(Scen->ScenarioName, GAME_INTERNET, false, true)) {
				result = SCENARIO_TRANSFER_MISMATCH;
				dont_go = false;
			}
			if (Session.Is_Random_Map()) {
				if (!Send_Remote_File("RandMap.img", GAME_INTERNET, false, true)) {
					result = SCENARIO_TRANSFER_MISMATCH;
					dont_go = false;
				}
			}
		}

		memset(&packet, 0, sizeof(packet));
		if (!dont_go && num_responses == Session.Players.Count() - 1 && !no_scenario) {
			packet.Command = NET_GO;
		} else {
			packet.Command = NET_DONT_GO;
			dont_go = true;
			if (result == SCENARIO_TRANSFER_OK) {
				result = SCENARIO_TRANSFER_REFUSED;
			}
		}
		::WideToCharString(packet.Name, Session.Players[0]->Name, -1);

		for (int j = 1; j < Session.Players.Count(); j++) {
			CDTimerClass<SystemTimerClass> timer = 10 * TIMER_SECOND;
			if (dont_go) {
				timer = 5 * TIMER_SECOND;
			}
			do {
				Call_Back();
			} while (!Ipx.Send_Global_Message_To_Name(&packet, offsetof(GlobalPacketType, GameInfo), 1, Session.Players[j]->Name) && timer);
		}

	} else {

		if (Find_Local_Scenario(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest, Session.ScenarioIsOfficial, true)) {
			memset(&packet, 0, sizeof(packet));
			packet.Command = NET_READY_TO_GO;
			if (dont_go) {
				packet.Command = NET_DONT_GO;
			}
			::WideToCharString(packet.Name, Session.Players[0]->Name, -1);
			User * host = Get_Channel_Host();
			if (host) {
				Ipx.Send_Global_Message_To_Name(&packet, offsetof(GlobalPacketType, GameInfo), 1, Wide_Text((char *)host->name));
			}

			CDTimerClass<SystemTimerClass> timer;
			timer = 20 * TIMER_SECOND;
			if (dont_go) {
				timer = 5 * TIMER_SECOND;
			}
			while (Ipx.Global_Num_Send() > 0 && timer) {
				Call_Back();
			}

		} else {
			if ((Session.WOLWelcomeChoice != WOL_CHOICE_WORLD_DOMINATION && (Session.WOLWelcomeChoice == WOL_CHOICE_QUICK_MATCH || Session.WOLWelcomeChoice == WOL_CHOICE_QUICK_COOP)) || (Session.ScenarioIsOfficial && !Session.Is_Random_Map())) {
				memset(&packet, 0, sizeof(packet));
				packet.Command = NET_NO_SCENARIO;
				User * host = Get_Channel_Host();
				if (host) {
					Ipx.Send_Global_Message_To_Name(&packet, offsetof(GlobalPacketType, GameInfo), 1, Wide_Text((char *)host->name));
				}
				DebugString("Sent NET_NO_SCENARIO\n");

				CDTimerClass<SystemTimerClass> timer;
				timer = 20 * TIMER_SECOND;
				while (Ipx.Global_Num_Send() > 0 && timer) {
					Call_Back();
				}
				result = SCENARIO_TRANSFER_MISMATCH;
				dont_go = true;
			} else {
				while (WS_Destroy_Dialog(NULL, 0) == true) {
				}
				Clear_Starting_Points();
				if (!Get_File_From_Host(Session.ScenarioFileName, GAME_INTERNET, true)) {
					result = SCENARIO_TRANSFER_MISMATCH;
					dont_go = true;
				} else if (!dont_go && Session.Is_Random_Map()) {
					char preview_name[16];
					if (!Get_File_From_Host(preview_name, GAME_INTERNET, true)) {
						result = SCENARIO_TRANSFER_MISMATCH;
						dont_go = true;
					}
				}
			}
		}

		strcpy(Scen->ScenarioName, Session.ScenarioFileName);
		DebugString("About to wait for 'GO' from host.\n");

		CDTimerClass<SystemTimerClass> response_timer;
		response_timer = 20 * TIMER_SECOND;
		if (dont_go) {
			response_timer = 5 * TIMER_SECOND;
		}

		bool got_go = false;
		do {
			Call_Back();
			if (Ipx.Get_Global_Message(&Session.GPacket, &Session.GPacketlen, &Session.GAddress, &Session.GProductID) && Session.GProductID == IPXGlobalConnClass::COMMAND_AND_CONQUER4) {
				DebugString("Packet is YR packet\n");
				User * host = Get_Channel_Host();
				if (host && stricmp(Session.GPacket.Name, (char *)host->name) == 0) {
					if (Session.GPacket.Command == NET_GO) {
						DebugString("Got NET_GO from host\n");
						got_go = true;
						break;
					}
					if (Session.GPacket.Command == NET_DONT_GO) {
						DebugString("Got NET_DONT_GO from host\n");
						dont_go = true;
						int k;
						for (k = 0; k < Session.Players.Count(); k++) {
							if (stricmp(Wide_To_Narrow(Session.Players[k]->Name), (char *)host->name) == 0) {
								Set_Connection_Status(k, TALK_HOST_ABORTED);
								break;
							}
						}
						break;
					}
				}
			}
		} while (response_timer);

		if (!got_go && !response_timer) {
			dont_go = true;
		}
	}

	Ipx.Set_Timing(Ipx.Global_Response_Time() + 2, (unsigned int)-1, MAX(2 * TIMER_SECOND, Ipx.Global_Response_Time() * 8));
	Ipx.Set_Global_Routed();

	if (result != SCENARIO_TRANSFER_MISMATCH && dont_go) {
		result = SCENARIO_TRANSFER_REFUSED;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x00796710
bool Handle_Preview_Download(void)
{
	GlobalPacketType packet;
	int packet_len;
	unsigned short product_id;
	IPXAddressClass sender_address;

	if (g_CurrentChannel.type != CHANNELTYPE_CHAT && g_UserList.length() >= 2 && !Is_Channel_Owner() && !g_GameStarted && Ipx.Global_Num_Receive()) {
		Call_Back();
		packet_len = sizeof(packet);
		if (Ipx.Peek_Global_Message(0, (int)&packet, (int)&packet_len, (int)&sender_address, (int)&product_id, NULL) && packet.Command == NET_PREVIEW_MODE) {
			HWND dialog = WS_Find_Dialog(IDD_WOL_GUEST);
			if (dialog) {
				ShowWindow(GetDlgItem(dialog, IDC_PREVIEW_FRAME), SW_SHOWNORMAL);
			}
			User user;
			g_UserList.get(user, 0);
			user.next = NULL;
			User_List_To_Session_Players(&user);
			if (Ipx.Get_Global_Message(&packet, &packet_len, &sender_address, &product_id) && packet.Command == NET_PREVIEW_MODE && sender_address.Is_Same_Node(Session.HostAddress) && product_id == IPXGlobalConnClass::COMMAND_AND_CONQUER4) {
				User * host = Get_Channel_Host();
				if (host && stricmp(packet.Name, (char *)host->name) == 0) {
					DebugString("Received NET_PREVIEW_MODE packet from host\n");
					Ipx.Set_Timing(50, -1, 5000);
					g_RecievingPreview = true;
					Receive_Random_Map_Preview();
					g_RecievingPreview = false;
					Ipx.Set_Timing(TIMER_SECOND / 2, -1, 10 * TIMER_SECOND);
					return true;
				}
			}
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00796960
void Poke_The_Host(void)
{
	if (Session.Type != GAME_INTERNET) {
		IPXAddressClass address;
		if (g_UserList.length() >= 2 && !Is_Channel_Owner() && !g_GameStarted && g_CurrentChannel.type != CHANNELTYPE_CHAT) {
			User user;
			g_UserList.get(user, 0);
			user.next = NULL;
			User_List_To_Session_Players(&user);
			Call_Back();
			Ipx.Set_Timing(50, -1, 5000);
			DebugString("Poke_The_Host - Host address is %s\n", Session.HostAddress.As_String(NULL));
			GlobalPacketType packet;
			memset(&packet, 0, sizeof(packet));
			packet.Command = NET_PING;
			::WideToCharString(packet.Name, Session.Players[0]->Name, -1);
			User * host = Get_Channel_Host();
			if (host) {
				Ipx.Send_Global_Message_To_Name(&packet, sizeof(packet), 1, Wide_Text((char *)host->name));
			}
			Call_Back();
		}
	}
}

// FUNCTION: GAMEMD 0x00796B20
void FUN_00796B20(void)
{
}

// FUNCTION: GAMEMD 0x00796B30
int Select_WDT_Location(void)
{
	SimpleWonlineDialogControl dialog;
	int result = Run_Dialog_Control(IDD_WDT_LOCATION, Select_WDT_Location_Proc, &dialog);
	if (result < 0) {
		return LOC_UNKNOWN;
	}
	return result;
}

void __fastcall On_WM_NCDESTROY(HWND window);

// FUNCTION: GAMEMD 0x00796B90
BOOL CALLBACK Select_WDT_Location_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == WM_INITDIALOG) {
		if (lparam) {
			SetWindowLong(window, DWL_USER, ((int *)lparam)[1]);
		}
	}
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	int count;
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_NCDESTROY:
			On_WM_NCDESTROY(window);
			return FALSE;

		case OD_SUBCLASSED:
			{
				SendDlgItemMessage(window, IDC_LOCATION_LIST, LB_RESETCONTENT, 0, 0);
				count = 0;
				g_pChat->GetLocaleCount(&count);
				if (count > 0) {
					HWND list = GetDlgItem(window, IDC_LOCATION_LIST);
					for (int i = count - 1; i >= 0; i--) {
						WideWstring name(Locale_Name(i));
						DebugString("Adding country: %hs\n", name.get());
						int item;
						if (i < 2) {
							item = SendMessage(list, OD_INSERTSTRINGW, 0, (LPARAM)name.get());
						} else {
							item = SendMessage(list, OD_ADDSTRINGW, 0, (LPARAM)name.get());
						}
						SendMessage(list, LB_SETITEMDATA, item, i);
					}
					SendMessage(list, LB_SETCURSEL, -1, 0);
				}
			}
			break;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDOK:
					{
						HWND list = GetDlgItem(window, IDC_LOCATION_LIST);
						int data = LOC_UNKNOWN;
						int index = SendMessage(list, LB_GETCURSEL, 0, 0);
						if (index != LB_ERR) {
							data = SendMessage(list, LB_GETITEMDATA, index, 0);
						}
						control->F1(window, data);
					}
					return FALSE;

				case IDCANCEL:
					control->F1(window, LOC_UNKNOWN);
					return FALSE;

				case IDC_LOCATION_LIST:
					if (HIWORD(wparam) == LBN_SELCHANGE) {
						EnableWindow(GetDlgItem(window, IDOK), SendMessage((HWND)lparam, LB_GETCURSEL, 0, 0) != LB_ERR);
					}
					return FALSE;
			}
			break;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x00796DE0
void Add_Test_Player_Ol_Cruddy(void)
{
	NodeNameType * who = new NodeNameType;
	Char_To_Wide(who->Name, "Ol Cruddy", -1);
	who->Player.SquadID = -1;
	who->Player.House = HOUSE_GOOD;
	who->Player.Color = LOBBY_COLOR_GREEN;
	NetNumType netnum;
	NetNodeType net;
	memset(&netnum, 0, sizeof(netnum));
	net[5] = 0;
	net[4] = 0;
	net[3] = 0x52;
	net[2] = 0x51;
	net[1] = 2;
	net[0] = 10;
	who->Address.Set_Address(netnum, net, 0);
	Session.Players.Add(who);
	WestwoodOnline_PingTimes[Session.NumPlayers] = 100;
	Session.NumPlayers++;
}

// FUNCTION: GAMEMD 0x00796ED0
void Add_Test_Player_Potato(void)
{
	NodeNameType * who = new NodeNameType;
	Char_To_Wide(who->Name, "Potato", -1);
	who->Player.SquadID = -1;
	who->Player.House = HOUSE_GOOD;
	who->Player.Color = LOBBY_COLOR_GOLD;
	NetNumType netnum;
	NetNodeType net;
	memset(&netnum, 0, sizeof(netnum));
	net[5] = 0;
	net[4] = 0;
	net[3] = 0x61;
	net[2] = 0x14;
	net[1] = 2;
	net[0] = 10;
	who->Address.Set_Address(netnum, net, 0);
	Session.Players.Add(who);
	WestwoodOnline_PingTimes[Session.NumPlayers] = 100;
	Session.NumPlayers++;
}

// FUNCTION: GAMEMD 0x00796FC0
void Add_Test_Player_Potato_Too(void)
{
	NodeNameType * who = new NodeNameType;
	Char_To_Wide(who->Name, "PotatoToo", -1);
	who->Player.SquadID = -1;
	who->Player.House = HOUSE_BAD;
	who->Player.Color = LOBBY_COLOR_BLUE;
	NetNumType netnum;
	NetNodeType net;
	memset(&netnum, 0, sizeof(netnum));
	net[5] = 0;
	net[4] = 0;
	net[3] = 0xFA;
	net[2] = 0x50;
	net[1] = 2;
	net[0] = 10;
	who->Address.Set_Address(netnum, net, 0);
	Session.Players.Add(who);
	WestwoodOnline_PingTimes[Session.NumPlayers] = 100;
	Session.NumPlayers++;
	Session.HostAddress = who->Address;
}

namespace Game {
	namespace Network {
		extern int Tournament;
	}
}
int WestwoodOnline_GameSKU_TS;
char WestwoodOnline_LoginName[16];

// FUNCTION: GAMEMD 0x007970D0
void Start_Test_Game(void)
{
	char computer[0x3F8];
	unsigned long size;
	bool flag;

	WestwoodOnline_GameID = 0;
	WestwoodOnline_GameSKU_TS = g_GameSKU;
	WestwoodOnline_Tournament = 0;
	strcpy(WestwoodOnline_LoginName, g_NickName.get());
	Clear_Vector(&Session.Players);
	size = sizeof(computer) - 1;
	GetComputerName(computer, &size);
	flag = false;
	if (stricmp(computer, "STEVE-T3") == 0) {
		Add_Test_Player_Potato_Too();
		Add_Test_Player_Ol_Cruddy();
		Add_Test_Player_Potato();
		flag = true;
	} else if (stricmp(computer, "STEVE-T2") == 0) {
		Add_Test_Player_Potato();
		Add_Test_Player_Ol_Cruddy();
		Add_Test_Player_Potato_Too();
	} else {
		Add_Test_Player_Ol_Cruddy();
		Add_Test_Player_Potato();
		Add_Test_Player_Potato_Too();
	}
	PacketTransport->Clear_Broadcast_Addresses();
	char address[32] = {"xxx.xxx.xxx.xxx"};
	NetNumType dummy;
	NetNodeType ipaddr;
	for (int p = 1; p < Session.Players.Count(); p++) {
		Session.Players[p]->Address.Get_Address(dummy, ipaddr);
		PacketTransport->Set_Broadcast_Address(address, 0);
	}
	g_GameStarted = GAME_START_DONE;
	DebugString("Starting a %d player game.\n", Session.NumPlayers);
	Char_To_Wide(Session.MasterPlayerName, "PotatoToo", -1);
	Session.MasterPlayerID = -1;
	Session.House = HOUSE_GOOD;
	Seed = 1;
	BuildLevel = MPLAYER_BUILD_LEVEL_MAX;
	Session.Options.UnitCount = 10;
	Session.Options.Credits = 10000;
	Session.Options.FogOfWar = false;
	Session.Options.BridgeDestruction = true;
	Session.Options.Goodies = true;
	Session.Options.MCVRedeploy = true;
	Session.Options.AlliesAllowed = true;
	Session.Options.HarvTruce = false;
	Session.Options.Bases = true;
	Session.Options.CTF = false;
	Session.Options.AIPlayers = 0;
	Session.Options.AIDifficulty = DIFF_EASY;
	Session.Options.ShortGame = true;
	Session.Options.SWAllowed = true;
	Session.Options.BuildOffAlly = false;
	Session.Options.CrapEngineers = true;
	Session.Options.ScenarioIndex = 1;
	Session.Options.GameSpeed = 0;
	Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex);
	Session.Options.GameSpeed = 2;
	Options.GameSpeed = 2;
	Scen->Scenario = Session.Options.ScenarioIndex;
	Session.FrameSendRate = 5;
	switch (Session.Options.GameSpeed) {
		case 0:
			Session.MaxAhead = 40;
			Session.PrecalcDesiredFrameRate = 60;
			Session.FrameSendRate = 10;
			break;
		case 1:
			Session.MaxAhead = 40;
			Session.PrecalcDesiredFrameRate = 45;
			Session.FrameSendRate = 10;
			break;
		case 2:
			Session.MaxAhead = 30;
			Session.PrecalcDesiredFrameRate = 30;
			break;
		case 3:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 20;
			break;
		case 4:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 15;
			break;
		case 5:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 12;
			break;
		default:
			Session.MaxAhead = 10;
			Session.PrecalcDesiredFrameRate = 10;
			break;
	}
	Session.PrecalcMaxAhead = 0;
	if (!flag) {
		Session.PrecalcDesiredFrameRate = 0;
	}
	int worst = 0;
	for (int q = 0; q < Session.Players.Count(); q++) {
		if (WestwoodOnline_PingTimes[q] > worst) {
			worst = WestwoodOnline_PingTimes[q];
		}
	}
	Session.LatencyFudge = 1;
	if (worst != 0 && worst != 1000) {
		DebugString("Max ping is %d ms\n", worst);
		if (worst > 1000) {
			Session.LatencyFudge = 2;
		} else if (worst < 600) {
			Session.LatencyFudge = 1;
		}
		int ticks = TIMER_SECOND * worst / 1000;
		ticks += 120 * ticks / 100;
		Ipx.Set_Timing(ticks, (unsigned int)-1, ticks * 8);
		if (flag) {
			Ipx.Set_Lobby_Timing(5, (unsigned int)-1, 2 * TIMER_SECOND);
		}
		if (flag) {
			unsigned ahead;
			switch (Session.LatencyFudge) {
				case 0:
				case 1:
					ahead = Session.MaxAhead;
					break;
				case 2:
					ahead = (Session.MaxAhead / 2) + Session.MaxAhead;
					break;
				case 3:
					ahead = Session.MaxAhead * 2;
					break;
				default:
					ahead = Session.PrecalcMaxAhead;
					break;
			}
			ahead = 10 * (ahead / 10);
			Session.PrecalcMaxAhead = ahead;
		}
	} else {
		Session.PrecalcDesiredFrameRate = 0;
		DebugString("Ping times not available\n");
	}
	DebugString("PrecalcMaxAhead is %d\n", Session.PrecalcMaxAhead);
	DebugString("PrecalcDesiredFrameRate is %d\n", Session.PrecalcDesiredFrameRate);
	DebugString("LatencyFudge is %d\n", Session.LatencyFudge);
	DebugString("FrameSendRate is %d\n", Session.FrameSendRate);
	Session.MaxMaxAhead = Session.MaxAhead;
	memset(Session.ConnectionStats, 0, sizeof(Session.ConnectionStats));
	UDPInterfaceClass::UDPListenPort = 1234;
	Options.GameSpeed = Session.Options.GameSpeed;
	AlternateSendPort = 1235;
	AlternateListenPort = 1236;
	PacketRouterLocalPort = 1237;
	Frame = 0;
	WestwoodOnline_Clan1_Players[0] = 0;
	WestwoodOnline_Clan2_Players[0] = 0;
	PregameSetup();
}

// FUNCTION: GAMEMD 0x007975E0
int Request_Server_List_With_Wait(void)
{
	{
		WideWstring text(StringTable::LoadString("TXT_FETCHING_SERVLIST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5EEC));
		Show_Wait_Window(WOL_WAIT_LOGIN_DONE, text, false);
	}
	int sku = WORLDDOM_SKU;
	if (Session.WOLWelcomeChoice != WOL_CHOICE_WORLD_DOMINATION) {
		sku = YURIS_REVENGE_SKU;
	}
	return Request_And_Wait_Server_List(sku);
}

// FUNCTION: GAMEMD 0x00797640
int __fastcall Request_And_Wait_Server_List(int sku)
{
	char saved = g_IgnoreNetStatus;
	bool servers;
	bool done;
	DWORD index;
	int result;

	int version = g_LanguageCode | sku;
	g_IgnoreNetStatus = true;
	g_Servers.setEmpty();
	g_CurrentServerIndex = 0;
	g_TargetServerIndex = 0;
	g_pChat->RequestServerList(version, WOL_GAME_VERSION, "TibSun", "TibPass99", 0x1E);
	g_pChat->SetProductSKU(g_GameSKU);
	done = false;
	servers = false;
	while (true) {
		while ((index = WaitForMultipleObjects(EV_COUNT, g_WaitEventHandles, FALSE, 50)) == WAIT_TIMEOUT) {
			WOL_Wait_Callback();
		}
		Reset_Wait_Event_At(index);
		if (index == EV_ABORT) {
			result = SERVER_LIST_FAILED;
			break;
		}
		if (index == EV_QUITGAME) {
			result = SERVER_LIST_QUIT;
			break;
		}
		if (index == EV_GOT_SERVERS) {
			done = true;
			if (servers) {
				result = SERVER_LIST_OK;
				break;
			}
		} else if (index == EV_NETIGNORE) {
			bool fail = false;
			bool ok = false;
			switch (g_LastIgnoredStatus) {
				case CHAT_E_CON_NETDOWN:
				case CHAT_E_CON_LOOKUP_FAILED:
				case CHAT_E_CON_ERROR:
				case CHAT_E_TIMEOUT:
				case CHAT_E_STATUSERROR:
				case CHAT_E_UNKNOWNRESPONSE:
					ODMessageBox(StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5F45), MB_OK, Wait_Callback_Thunk, false);
					fail = true;
					break;
				case CHAT_S_CON_DISCONNECTED:
					servers = true;
					if (done) {
						ok = true;
					}
					break;
			}
			if (fail) {
				result = SERVER_LIST_FAILED;
				break;
			}
			if (ok) {
				result = SERVER_LIST_OK;
				break;
			}
		}
	}
	HWND dialog = WS_Find_Dialog(IDD_WOL_WAITING);
	if (dialog) {
		g_ActiveWaitFlags = 0;
		WS_Destroy_Dialog(dialog, 0);
	}
	HWND top = WS_Top_Window();
	HWND item = GetDlgItem(top, IDC_INPUT);
	if (item) {
		SetFocus(item);
	}
	g_IgnoreNetStatus = saved;
	return result;
}

static inline void Close_Wait_Dialog(void)
{
	HWND dialog = WS_Find_Dialog(IDD_WOL_WAITING);
	if (dialog) {
		g_ActiveWaitFlags = 0;
		WS_Destroy_Dialog(dialog, 0);
	}
	HWND top = WS_Top_Window();
	HWND item = GetDlgItem(top, IDC_INPUT);
	if (item) {
		SetFocus(item);
	}
}

// FUNCTION: GAMEMD 0x00797800
bool Request_WDT_Cycle(void)
{
	if (g_WDTServer.conndata == NULL) {
		ODMessageBox(StringTable::LoadString("TXT_WDT_NET_ERR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5F73), MB_OK, Wait_Callback_Thunk, false);
		return false;
	}
	for (int i = 0; i < EV_COUNT; i++) {
		Reset_Wait_Event_At(i);
	}
	long result = g_pNetUtil->RequestWDTState(g_WDTHost, g_WDTPort, WDT_REQ_STATE_EVERYTHING);
	DebugString("WDTHost is %s, port is %d\n", g_WDTHost, g_WDTPort);
	DebugString("Requesting current WDT cycle\n");
	if (result != S_OK) {
		ODMessageBox(StringTable::LoadString("TXT_WDT_NET_ERR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5F83), MB_OK, Wait_Callback_Thunk, false);
		return false;
	}
	{
		WideWstring text(StringTable::LoadString("TXT_FETCHING_WDT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5F87));
		Show_Wait_Window(WOL_WAIT_LOGIN_DONE, text, false);
	}
	DWORD index;
	while (true) {
		index = Wait_For_Wait_Event(30, EV_COUNT);
		if (index == EV_ABORT) {
			Close_Wait_Dialog();
			return false;
		}
		if (index == EV_ERROR) {
			ODMessageBox(StringTable::LoadString("TXT_WDT_NET_ERR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5F9A), MB_OK, Wait_Callback_Thunk, false);
			Close_Wait_Dialog();
			return false;
		}
		if (index == EV_COUNT) {
			ODMessageBox(StringTable::LoadString("TXT_WDT_NET_ERR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5FA0), MB_OK, Wait_Callback_Thunk, false);
			Close_Wait_Dialog();
			return false;
		}
		if (index == EV_11) {
			break;
		}
	}
	result = g_pNetUtil->RequestWDTState(g_WDTHost, g_WDTPort, WDT_REQ_STATE_LAST_CYCLE);
	DebugString("Requesting Previous Cycle\n");
	if (result != S_OK) {
		Close_Wait_Dialog();
		return false;
	}
	while (true) {
		index = WaitForMultipleObjects(EV_COUNT, g_WaitEventHandles, FALSE, 100);
		while (index == WAIT_TIMEOUT) {
			WOL_Wait_Callback();
			index = WaitForMultipleObjects(EV_COUNT, g_WaitEventHandles, FALSE, 100);
		}
		Reset_Wait_Event_At(index);
		if (index == EV_ABORT) {
			Close_Wait_Dialog();
			return false;
		}
		if (index == EV_ERROR) {
			ODMessageBox(StringTable::LoadString("TXT_WDT_NET_ERR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5FBB), MB_OK, Wait_Callback_Thunk, false);
			Close_Wait_Dialog();
			return false;
		}
		if (index == EV_11) {
			break;
		}
	}
	Close_Wait_Dialog();
	return true;
}

// FUNCTION: GAMEMD 0x00797C20
void Init_WDT_Sounds(void)
{
	if (g_WDTSoundsInited) {
		return;
	}
	static Wstring _sound_names[16];

	_sound_names[0].set("01-W024.V01");
	_sound_names[1].set("01-W026.V01");
	_sound_names[2].set("01-W028.V01");
	_sound_names[3].set("01-W018.V01");
	_sound_names[4].set("01-W020.V01");
	_sound_names[5].set("01-W022.V01");
	_sound_names[6].set("00-W022.V00");
	_sound_names[7].set("00-W024.V00");
	_sound_names[8].set("00-W026.V00");
	_sound_names[9].set("00-W017.V00");
	_sound_names[10].set("00-W018.V00");
	_sound_names[11].set("00-W020.V00");
	_sound_names[12].set("01-W032.V01");
	_sound_names[13].set("01-W030.V01");
	_sound_names[14].set("00-W031.V00");
	_sound_names[15].set("00-W029.V00");

	g_WDT_NodWinEmphasisSounds.clear();
	g_WDT_GDIWinEmphasisSounds.clear();
	g_WDT_NodLoseEmphasisSounds.clear();
	g_WDT_GDILoseEmphasisSounds.clear();
	g_WDT_NodTerritoryWinSounds.clear();
	g_WDT_GDITerritoryWinSounds.clear();
	g_WDT_NodTerritoryLoseSounds.clear();
	g_WDT_GDITerritoryLoseSounds.clear();

	g_WDT_NodWinEmphasisSounds.addHead(_sound_names[0]);
	g_WDT_NodWinEmphasisSounds.addHead(_sound_names[1]);
	g_WDT_NodWinEmphasisSounds.addHead(_sound_names[2]);
	g_WDT_NodLoseEmphasisSounds.addHead(_sound_names[3]);
	g_WDT_NodLoseEmphasisSounds.addHead(_sound_names[4]);
	g_WDT_NodLoseEmphasisSounds.addHead(_sound_names[5]);
	g_WDT_GDIWinEmphasisSounds.addHead(_sound_names[6]);
	g_WDT_GDIWinEmphasisSounds.addHead(_sound_names[7]);
	g_WDT_GDIWinEmphasisSounds.addHead(_sound_names[8]);
	g_WDT_GDILoseEmphasisSounds.addHead(_sound_names[9]);
	g_WDT_GDILoseEmphasisSounds.addHead(_sound_names[10]);
	g_WDT_GDILoseEmphasisSounds.addHead(_sound_names[11]);
	g_WDT_NodTerritoryWinSounds.addHead(_sound_names[12]);
	g_WDT_NodTerritoryLoseSounds.addHead(_sound_names[13]);
	g_WDT_GDITerritoryWinSounds.addHead(_sound_names[14]);
	g_WDT_GDITerritoryLoseSounds.addHead(_sound_names[15]);

	g_WDTSoundsInited = true;
}

// SYNTHETIC: GAMEMD 0x00798120 SYMBOL
// _$E370

// FUNCTION: GAMEMD 0x00798140
void Deinit_WDT_Sounds(void)
{
	g_WDT_NodWinEmphasisSounds.clear();
	g_WDT_GDIWinEmphasisSounds.clear();
	g_WDT_NodLoseEmphasisSounds.clear();
	g_WDT_GDILoseEmphasisSounds.clear();
	g_WDT_NodTerritoryWinSounds.clear();
	g_WDT_GDITerritoryWinSounds.clear();
	g_WDT_NodTerritoryLoseSounds.clear();
	g_WDT_GDITerritoryLoseSounds.clear();
	g_WDTSoundsInited = false;
}

// FUNCTION: GAMEMD 0x007982A0
void Play_WDT_Sound(ArrayList<Wstring> list)
{
}

// FUNCTION: GAMEMD 0x007982D0
int __fastcall Wait_For_Wait_Event(int seconds, int count)
{
	int remaining = seconds * 1000;
	DWORD index;
	while ((index = WaitForMultipleObjects(count, g_WaitEventHandles, FALSE, 100)) == WAIT_TIMEOUT) {
		remaining -= 100;
		if (remaining <= 0) {
			return EV_COUNT;
		}
		WOL_Wait_Callback();
	}
	Reset_Wait_Event_At(index);
	return index;
}

// FUNCTION: GAMEMD 0x00798340
void Reset_Wait_Events(void)
{
	for (int i = 0; i < EV_COUNT; i++) {
		Reset_Wait_Event_At(i);
	}
}

// FUNCTION: GAMEMD 0x00798360
void Open_Community_Page(void)
{
	HKEY key;
	DWORD size;
	DWORD type;
	char value[0x200];

	if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\Westwood\\Yuri's Revenge\\URL", 0, KEY_READ, &key) == ERROR_SUCCESS) {
		size = sizeof(value);
		LONG status = RegQueryValueEx(key, "Community", NULL, &type, (LPBYTE)value, &size);
		RegCloseKey(key);
		if (status == ERROR_SUCCESS) {
			ViewHTML(value, 0);
		}
	}
}

void __fastcall Set_Control_Image(HWND item, Surface * surface);

// FUNCTION: GAMEMD 0x007983E0
BOOL CALLBACK Wonline_Select_Limited_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == WM_INITDIALOG && lparam) {
		SetWindowLong(window, DWL_USER, ((int *)lparam)[1]);
	}
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_QUICK_MATCH:
					Session.WOLWelcomeChoice = WOL_CHOICE_QUICK_MATCH;
					control->F1(window, IDC_QUICK_MATCH);
					return FALSE;

				case IDC_BACK:
					Session.WOLWelcomeChoice = WOL_CHOICE_NONE;
					control->F1(window, IDC_BACK);
					return FALSE;

				case IDC_YURI_WEB_SITE:
					{
						HKEY key;
						DWORD size;
						DWORD type;
						char value[0x200];
						if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\Westwood\\Yuri's Revenge\\URL", 0, KEY_READ, &key) == ERROR_SUCCESS) {
							size = 0x200;
							LONG status = RegQueryValueEx(key, "Community", NULL, &type, (LPBYTE)value, &size);
							RegCloseKey(key);
							if (status == ERROR_SUCCESS) {
								ViewHTML(value, 0);
								return FALSE;
							}
						}
					}
					break;

				case IDC_CUSTOM_MATCH:
					Session.WOLWelcomeChoice = WOL_CHOICE_CUSTOM_MATCH;
					control->F1(window, IDC_CUSTOM_MATCH);
					return FALSE;

				case IDC_PLAY_BUDDY:
					Session.WOLWelcomeChoice = WOL_CHOICE_PLAY_BUDDY;
					Session.WOLReturnChoice = WOL_CHOICE_NONE;
					control->F1(window, IDC_PLAY_BUDDY);
					break;

				case IDC_WELCOME_WDT:
					Session.WOLWelcomeChoice = WOL_CHOICE_WORLD_DOMINATION;
					control->F1(window, IDC_WELCOME_WDT);
					return FALSE;

				case IDC_QUICK_COOP:
					Session.WOLWelcomeChoice = WOL_CHOICE_QUICK_COOP;
					control->F1(window, IDC_QUICK_COOP);
					return FALSE;
			}
			break;

		case OD_SUBCLASSED:
			{
				HWND item = GetDlgItem(window, IDC_ICON_NORMAL_GAME);
				Surface * surface = SurfaceCache.GetSurface("gt18.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_CLAN_GAME);
				surface = SurfaceCache.GetSurface("wolclan.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_RESOLUTION_LIMIT);
				surface = SurfaceCache.GetSurface("wolreslk.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_OBSERVER_ALLOWED);
				surface = SurfaceCache.GetSurface("wolob.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_PASSWORD);
				surface = SurfaceCache.GetSurface("wolpriv.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_PING_GREEN);
				surface = SurfaceCache.GetSurface("pingg.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_PING_YELLOW);
				surface = SurfaceCache.GetSurface("pingy.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_PING_RED);
				surface = SurfaceCache.GetSurface("pingr.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_BADGE_RANK1);
				surface = SurfaceCache.GetSurface("number1.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_BADGE_RANK2);
				surface = SurfaceCache.GetSurface("number0.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_BADGE_RANK3);
				surface = SurfaceCache.GetSurface("number0.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_BADGE_COOP);
				surface = SurfaceCache.GetSurface("cooperat.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_BADGE_CHIEF);
				surface = SurfaceCache.GetSurface("comchief.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
			}
			break;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x007988C0
BOOL CALLBACK Wonline_Select_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == WM_INITDIALOG && lparam) {
		SetWindowLong(window, DWL_USER, ((int *)lparam)[1]);
	}
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_QUICK_MATCH:
					Session.WOLWelcomeChoice = WOL_CHOICE_QUICK_MATCH;
					control->F1(window, IDC_QUICK_MATCH);
					return FALSE;

				case IDC_BACK:
					Session.WOLWelcomeChoice = WOL_CHOICE_NONE;
					control->F1(window, IDC_BACK);
					return FALSE;

				case IDC_YURI_WEB_SITE:
					{
						HKEY key;
						DWORD size;
						DWORD type;
						char value[0x200];
						if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\Westwood\\Yuri's Revenge\\URL", 0, KEY_READ, &key) == ERROR_SUCCESS) {
							size = 0x200;
							LONG status = RegQueryValueEx(key, "Community", NULL, &type, (LPBYTE)value, &size);
							RegCloseKey(key);
							if (status == ERROR_SUCCESS) {
								ViewHTML(value, 0);
								return FALSE;
							}
						}
					}
					break;

				case IDC_CUSTOM_MATCH:
					Session.WOLWelcomeChoice = WOL_CHOICE_CUSTOM_MATCH;
					control->F1(window, IDC_CUSTOM_MATCH);
					return FALSE;

				case IDC_PLAY_BUDDY:
					Session.WOLWelcomeChoice = WOL_CHOICE_PLAY_BUDDY;
					Session.WOLReturnChoice = WOL_CHOICE_NONE;
					control->F1(window, IDC_PLAY_BUDDY);
					break;

				case IDC_MY_INFORMATION:
					Session.WOLWelcomeChoice = WOL_CHOICE_MY_INFORMATION;
					control->F1(window, IDC_MY_INFORMATION);
					return FALSE;

				case IDC_QUICK_COOP:
					Session.WOLWelcomeChoice = WOL_CHOICE_QUICK_COOP;
					control->F1(window, IDC_QUICK_COOP);
					return FALSE;
			}
			break;

		case OD_SUBCLASSED:
			{
				if (g_NickName.length() > 0) {
					rc_ptr<PlayerProfile> profile = Load_Profile(g_NickName);
					if (profile.Get()) {
						profile->PopulateDialog(window, &g_NickName, true);
					}
				}
				HWND item = GetDlgItem(window, IDC_ICON_NORMAL_GAME);
				Surface * surface = SurfaceCache.GetSurface("gt18.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_CLAN_GAME);
				surface = SurfaceCache.GetSurface("wolclan.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_RESOLUTION_LIMIT);
				surface = SurfaceCache.GetSurface("wolreslk.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_OBSERVER_ALLOWED);
				surface = SurfaceCache.GetSurface("wolob.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_PASSWORD);
				surface = SurfaceCache.GetSurface("wolpriv.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_PING_GREEN);
				surface = SurfaceCache.GetSurface("pingg.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_PING_YELLOW);
				surface = SurfaceCache.GetSurface("pingy.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_PING_RED);
				surface = SurfaceCache.GetSurface("pingr.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_BADGE_RANK1);
				surface = SurfaceCache.GetSurface("number1.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_BADGE_RANK2);
				surface = SurfaceCache.GetSurface("number0.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_BADGE_RANK3);
				surface = SurfaceCache.GetSurface("number0.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_BADGE_COOP);
				surface = SurfaceCache.GetSurface("cooperat.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
				item = GetDlgItem(window, IDC_ICON_BADGE_CHIEF);
				surface = SurfaceCache.GetSurface("comchief.pcx", NULL);
				if (item && surface) {
					Set_Control_Image(item, surface);
				}
			}
			break;
	}
	return FALSE;
}

void Load_Multiplay_Selection_Art(void);
void Free_Multiplay_Selection_Art(void);

// FUNCTION: GAMEMD 0x00798DE0
int Run_Wonline_Selection_Dialog(void)
{
	WOLOptionsClass options;
	Darken_Surface(NULL, true);
	if (g_pNetUtil && strlen(g_LadderServerHost) != 0 && g_NickName.length() > 0) {
		g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, g_NickName.get(), LADDER_CODE(g_GameSKU), -1, NULL, NULL);
		g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, g_NickName.get(), LADDER_CODE(g_GameSKU));
	}
	Load_Multiplay_Selection_Art();
	if (options.IsStoreLoginAllowed()) {
		SimpleWonlineDialogControl dialog;
		Run_Dialog_Control(IDD_WOL_WELCOME, Wonline_Select_Dialog_Proc, &dialog);
		Free_Multiplay_Selection_Art();
		int chosen = Session.WOLWelcomeChoice;
		return chosen != WOL_CHOICE_NONE;
	}
	SimpleWonlineDialogControl dialog;
	Run_Dialog_Control(IDD_WOL_WELCOME_LIMITED, Wonline_Select_Limited_Dialog_Proc, &dialog);
	Free_Multiplay_Selection_Art();
	int chosen = Session.WOLWelcomeChoice;
	return chosen != WOL_CHOICE_NONE;
}

// FUNCTION: GAMEMD 0x00798F50
void __fastcall Fill_Locale_Combo(HWND combo)
{
	int count;

	Clear_ComboBox(combo);
	count = 0;
	g_pChat->GetLocaleCount(&count);
	WOLOptionsClass options;
	rc_ptr<PlayerProfile> profile;
	if (options.IsStoreLoginAllowed()) {
		profile = Load_Profile(g_NickName);
	} else {
		profile = g_PlayerProfile;
	}
	if (count > 0) {
		for (int i = count - 1; i >= 0; i--) {
			WideWstring name(Locale_Name(i));
			int item;
			if (i < 2) {
				item = SendMessage(combo, OD_COMBOINSERTSTRINGW, 0, (LPARAM)name.get());
			} else {
				item = SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)name.get());
			}
			SendMessage(combo, CB_SETITEMDATA, item, i);
			if (profile.Get() && i == profile->Locale) {
				SendMessage(combo, CB_SETCURSEL, item, 0);
			}
		}
	}
}

void Load_My_Information_Art(void);
void Free_My_Information_Art(void);
BOOL CALLBACK My_Information_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

void __fastcall Clear_Profile_Dialog(HWND dialog, bool clearBadge);
int __fastcall Get_Combo_Item_Wide_Text(HWND combo, int index, WideWstring * out);

// FUNCTION: GAMEMD 0x00799080
BOOL CALLBACK My_Information_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == WM_INITDIALOG) {
		if (lparam) {
			SetWindowLong(window, DWL_USER, ((int *)lparam)[1]);
		}
	}
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_INFO_PLAY_BUDDY:
					Session.WOLWelcomeChoice = WOL_CHOICE_PLAY_BUDDY;
					Session.WOLReturnChoice = WOL_CHOICE_MY_INFORMATION;
					control->F1(window, IDC_INFO_PLAY_BUDDY);
					return FALSE;

				case IDC_CLAN:
					Do_Web_Page_Dialog("Battleclans");
					return FALSE;

				case IDC_BACK:
					Session.WOLWelcomeChoice = WOL_CHOICE_NONE;
					control->F1(window, IDC_BACK);
					return FALSE;

				case IDC_NICKNAME:
					switch (HIWORD(wparam)) {
						case CBN_SELCHANGE: {
							HWND check = GetDlgItem(window, IDC_AUTOLOGIN);
							SendMessage(check, OD_DISABLEPAINT, 0, TRUE);
							ShowWindow(check, SW_HIDE);
							int item = SendMessage((HWND)lparam, CB_GETCURSEL, 0, 0);
							int index = -1;
							if (item != CB_ERR) {
								index = SendMessage((HWND)lparam, CB_GETITEMDATA, item, 0);
							}
							g_NickName.clear();
							if (index != CB_ERR) {
								char const * nick = NULL;
								char const * pass = NULL;
								if (g_pChat->GetNick(index, &nick, &pass) == 0) {
									g_NickName = nick;
								}
							}
							rc_ptr<PlayerProfile> profile = Load_Profile(g_NickName);
							Wstring autologin = WOL_Auto_Login_Persona();
							EnableWindow(check, index != CB_ERR);
							SendMessage(check, BM_SETCHECK, (autologin == g_NickName) ? BST_CHECKED : BST_UNCHECKED, 0);
							SendMessage(check, OD_DISABLEPAINT, 0, FALSE);
							ShowWindow(check, SW_SHOW);
							InvalidateRect(check, NULL, FALSE);
							if (profile.Get()) {
								profile->PopulateDialog(window, &g_NickName, false);
							}
							EnableWindow(GetDlgItem(window, IDC_FORGETACCOUNT), index != -1 && g_NickName.length() > 0);
							EnableWindow(GetDlgItem(window, IDC_INFO_PLAY_BUDDY), index != -1 && g_NickName.length() > 0);
							return FALSE;
						}
					}
					break;

				case IDC_PERSONA_SERVER:
					switch (HIWORD(wparam)) {
						case CBN_SELCHANGE: {
							Wstring text;
							Get_Control_Text((HWND)lparam, &text);
							rc_ptr<PlayerProfile> profile = Load_Profile(g_NickName);
							if (profile.Get()) {
								profile->SetName(&text);
								profile->Save(&g_NickName);
							}
							return FALSE;
						}
					}
					break;

				case IDC_PERSONA_LOCALE:
					switch (HIWORD(wparam)) {
						case CBN_SELCHANGE: {
							int locale = LOC_UNKNOWN;
							int item = SendMessage((HWND)lparam, CB_GETCURSEL, 0, 0);
							if (item != CB_ERR) {
								locale = SendMessage((HWND)lparam, CB_GETITEMDATA, item, 0);
							}
							rc_ptr<PlayerProfile> profile = Load_Profile(g_NickName);
							if (profile.Get()) {
								profile->SetLocale(locale, LOCALE_FROM_PLAYER);
								profile->Save(&g_NickName);
							}
							return FALSE;
						}
					}
					break;

				case IDC_PERSONA_COUNTRY:
					switch (HIWORD(wparam)) {
						case CBN_SELCHANGE: {
							int country = LOBBY_RANDOM;
							int item = SendMessage((HWND)lparam, CB_GETCURSEL, 0, 0);
							if (item != CB_ERR) {
								country = SendMessage((HWND)lparam, CB_GETITEMDATA, item, 0);
							}
							rc_ptr<PlayerProfile> profile = Load_Profile(g_NickName);
							if (profile.Get()) {
								profile->SetCountry(country);
								profile->Save(&g_NickName);
							}
							return FALSE;
						}
					}
					break;

				case IDC_PERSONA_COLOR:
					switch (HIWORD(wparam)) {
						case CBN_SELCHANGE: {
							int value = LOBBY_RANDOM;
							int item = SendMessage((HWND)lparam, CB_GETCURSEL, 0, 0);
							if (item != CB_ERR) {
								value = SendMessage((HWND)lparam, CB_GETITEMDATA, item, 0);
							}
							rc_ptr<PlayerProfile> profile = Load_Profile(g_NickName);
							if (profile.Get()) {
								profile->SetColor(value);
								profile->Save(&g_NickName);
							}
							return FALSE;
						}
					}
					break;

				case IDC_TOURNAMENT:
					Do_Web_Page_Dialog("Ladder");
					return FALSE;

				case IDC_AUTOLOGIN:
					if (SendMessage((HWND)lparam, BM_GETCHECK, 0, 0) == BST_CHECKED) {
						WOL_Set_Auto_Login_Persona(g_NickName);
						return FALSE;
					} else {
						Wstring const autologin = WOL_Auto_Login_Persona();
						if (autologin.toLower() == ((Wstring const &)g_NickName).toLower()) {
							WOL_Set_Auto_Login_Persona("");
						}
						return FALSE;
					}

				case IDC_PERSONA_MATCHRES:
					{
						rc_ptr<PlayerProfile> profile = Load_Profile(g_NickName);
						if (profile.Get()) {
							profile->SetMatchByRes(SendMessage((HWND)lparam, BM_GETCHECK, 0, 0) == BST_CHECKED);
							profile->Save(&g_NickName);
						}
					}
					return FALSE;

				case IDC_NEW_ACCOUNT:
					NewLogin(window);
					return FALSE;

				case IDC_FORGETACCOUNT:
					{
						HWND combo = GetDlgItem(window, IDC_NICKNAME);
						int item = SendMessage(combo, CB_GETCURSEL, 0, 0);
						if (item != CB_ERR) {
							WideWstring wide;
							Get_Combo_Item_Wide_Text(combo, item, &wide);
							Wstring name = Wstring_Narrow(wide);
							name.toLower();
							Wstring const autologin = WOL_Auto_Login_Persona();
							if (name == autologin.toLower()) {
								WOL_Set_Auto_Login_Persona("");
							}
							Wstring const lastvalid = WOL_Last_Valid_Persona();
							if (name == lastvalid.toLower()) {
								WOL_Set_Last_Valid_Persona("");
							}
							int slot = SendMessage(combo, CB_GETITEMDATA, item, 0);
							if (slot != CB_ERR) {
								g_pChat->SetNick(slot, "", "", 1);
								SendMessage(combo, CB_DELETESTRING, item, 0);
							}
							SendMessage(combo, CB_SETCURSEL, -1, 0);
						}
						Clear_Profile_Dialog(window, true);
						InvalidateRect(combo, NULL, FALSE);
						EnableWindow(GetDlgItem(window, IDC_FORGETACCOUNT), FALSE);
						SendMessage(combo, CB_SETCURSEL, 0, 0);
						rc_ptr<PlayerProfile> profile = Load_Default_Profile();
						if (profile.Get()) {
							profile->PopulateDialog(window, &(Wstring const &)"", false);
							HWND check = GetDlgItem(window, IDC_AUTOLOGIN);
							SendMessage(check, OD_DISABLEPAINT, 0, TRUE);
							EnableWindow(check, FALSE);
							SendMessage(check, BM_SETCHECK, BST_UNCHECKED, 0);
							SendMessage(check, OD_DISABLEPAINT, 0, FALSE);
							InvalidateRect(check, NULL, FALSE);
						}
					}
					return FALSE;

				case IDC_MANAGE_ACCOUNT:
					Do_Web_Page_Dialog("Manage");
					return FALSE;
			}
			break;

		case OD_SUBCLASSED:
			{
				HWND combo = GetDlgItem(window, IDC_NICKNAME);
				Clear_ComboBox(combo);
				SendMessage(combo, CB_LIMITTEXT, MAX_USERNAME_LEN - 1, 0);
				WideWstring text(StringTable::LoadString("GUI:Default", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x629F));
				int item = SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)text.text());
				SendMessage(combo, CB_SETITEMDATA, item, -1);
				SendMessage(combo, CB_SETCURSEL, item, 0);
				for (int i = 1; i <= 0x20; i++) {
					char const * nick = NULL;
					char const * pass = NULL;
					if (g_pChat->GetNick(i, &nick, &pass) == 0) {
						if (nick != NULL) {
							if (strlen(nick) != 0) {
								WideWstring wide = Wstring_To_Wide(nick);
								int added = SendMessage(combo, OD_COMBOADDSTRINGW, 0, (LPARAM)wide.text());
								SendMessage(combo, CB_SETITEMDATA, added, i);
							}
						}
					}
				}
				Fill_Locale_Combo(GetDlgItem(window, IDC_PERSONA_LOCALE));
				Fill_Side_Combo(window, IDC_PERSONA_COUNTRY);
				Init_Color_Entries();
				Fill_Color_Combo(window, IDC_PERSONA_COLOR);
				Populate_Server_Choices(GetDlgItem(window, IDC_PERSONA_SERVER), true);
				rc_ptr<PlayerProfile> profile = Load_Profile(g_NickName);
				if (profile.Get()) {
					profile->PopulateDialog(window, &g_NickName, true);
				}
				int index = -1;
				int sel = SendMessage(combo, CB_GETCURSEL, 0, 0);
				if (sel != CB_ERR) {
					index = SendMessage(combo, CB_GETITEMDATA, sel, 0);
				}
				BOOL valid = index != CB_ERR;
				EnableWindow(GetDlgItem(window, IDC_FORGETACCOUNT), valid);
				EnableWindow(GetDlgItem(window, IDC_INFO_PLAY_BUDDY), valid);
				HWND check = GetDlgItem(window, IDC_AUTOLOGIN);
				EnableWindow(check, valid);
				Wstring autologin = WOL_Auto_Login_Persona();
				SendMessage(GetDlgItem(window, IDC_AUTOLOGIN), BM_SETCHECK, (autologin == g_NickName) ? BST_CHECKED : BST_UNCHECKED, 0);
			}
			break;

		case OD_MOVEOUTDONE:
			ShowWindow(window, SW_HIDE);
			OwnerDraw::SetUserData2(window, TRUE);
			return FALSE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x00799CD0
void Clear_Channel_State(void)
{
	g_UserChannels.setEmpty();
	memset(&g_CurrentChannel, 0, sizeof(Channel));
	memset(&s_TempChannel, 0, sizeof(Channel));
	g_HasJoinedLobby = 1;
	g_GameChannelList.setEmpty();
	g_UserList.setEmpty();
	g_ChannelCount = 0;
}

// FUNCTION: GAMEMD 0x00799D10
void Close_All_Dialogs(void)
{
	HWND window = WS_Top_Window();
	if (window) {
		do {
			WS_Destroy_Dialog(window, 0);
			window = WS_Top_Window();
		} while (window);
	}
}

// FUNCTION: GAMEMD 0x00799D30
int Run_My_Information(void)
{
	int result = Initialize_Wonline();
	if (result == WONLINE_OK) {
		result = Request_Server_List_With_Wait();
		switch (result) {
			case SERVER_LIST_OK:
				break;
			case SERVER_LIST_QUIT:
				return WONLINE_DOWNLOAD_PATCH;
			default:
				return WONLINE_UNAVAILABLE;
		}
		if (g_pNetUtil && strlen(g_LadderServerHost) && g_NickName.length() > 0) {
			g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, g_NickName.get(), LADDER_CODE(g_GameSKU), -1, 0, 0);
			g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, g_NickName.get(), LADDER_CODE(g_GameSKU));
		}
		Load_My_Information_Art();
		SimpleWonlineDialogControl control;
		Run_Dialog_Control(IDD_WOL_MYINFO, My_Information_Dialog_Proc, &control);
		Free_My_Information_Art();
		return Session.WOLWelcomeChoice != WOL_CHOICE_NONE;
	}
	return result;
}

extern bool g_UpdatingLoginFields;
extern bool g_RememberAccount;
int __fastcall Get_Combo_Item_Text(HWND combo, int index, Wstring * out);

// FUNCTION: GAMEMD 0x00799EA0
BOOL CALLBACK Wonline_Account_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == WM_INITDIALOG && lparam) {
		SetWindowLong(window, DWL_USER, ((int *)lparam)[1]);
	}
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_PERSONA_SERVER:
					if (WS_Find_Dialog(IDD_WOL_LOGIN_LIMITED) && g_PlayerProfile.Get()) {
						Wstring text;
						Get_Control_Text(GetDlgItem(window, IDC_PERSONA_SERVER), &text);
						g_PlayerProfile.Get()->SetName(&text);
						return FALSE;
					}
					break;

				case IDC_NICKNAME:
					{
						bool open = WS_Find_Dialog(IDD_WOL_LOGIN_LIMITED) != NULL;
						switch (HIWORD(wparam)) {
							case CBN_EDITCHANGE:
							case EN_CHANGE:
								if (HIWORD(wparam) == EN_CHANGE && !open) {
									break;
								}
								if (HIWORD(wparam) == CBN_EDITCHANGE && open) {
									break;
								}
								if (g_UpdatingLoginFields) {
									break;
								}
								{
									Wstring text;
									Get_Control_Text((HWND)lparam, &text);
									bool found = Recall_Stored_Login(text);
									bool enable = found || g_RememberAccount;
									if (!found) {
										g_NickName = text;
									}
									g_UpdatingLoginFields = true;
									HWND edit = GetDlgItem(window, IDC_WOL_PASSWORD);
									SendMessage(edit, OD_SETTEXT, 0, (LPARAM)g_LoginPassword.text());
									InvalidateRect(edit, NULL, FALSE);
									g_UpdatingLoginFields = false;
									bool ready = g_NickName.length() > 0 && g_LoginPassword.length() == MAX_PASSWORD_LEN - 1;
									HWND check = GetDlgItem(window, IDC_REMEMBERACCOUNT);
									ShowWindow(check, SW_HIDE);
									SendMessage(check, OD_DISABLEPAINT, 0, TRUE);
									SendMessage(check, BM_SETCHECK, enable, 0);
									EnableWindow(check, FALSE);
									SendMessage(check, OD_DISABLEPAINT, 0, FALSE);
									ShowWindow(check, SW_SHOW);
									InvalidateRect(check, NULL, FALSE);
									EnableWindow(GetDlgItem(window, IDC_FORGETACCOUNT), g_NickName.length() > 0);
									EnableWindow(GetDlgItem(window, IDC_LOGIN), ready);
								}
								return FALSE;

							case CBN_SELCHANGE:
								if (open) {
									break;
								}
								{
									g_UpdatingLoginFields = true;
									g_NickName.clear();
									g_LoginPassword.clear();
									g_PlaintextPassword = true;
									HWND edit = GetDlgItem(window, IDC_WOL_PASSWORD);
									SendMessage(edit, OD_SETTEXT, 0, (LPARAM)g_LoginPassword.text());
									bool enable = g_RememberAccount;
									int item = SendMessage((HWND)lparam, CB_GETCURSEL, 0, 0);
									if (item != CB_ERR) {
										int slot = SendMessage((HWND)lparam, CB_GETITEMDATA, item, 0);
										if (slot > 0 && slot <= 0x20) {
											Get_Combo_Item_Text((HWND)lparam, item, &g_NickName);
											char const * nick;
											char const * pass;
											g_pChat->GetNick(slot, &nick, &pass);
											g_LoginPassword = pass;
											edit = GetDlgItem(window, IDC_WOL_PASSWORD);
											SendMessage(edit, OD_SETTEXT, 0, (LPARAM)g_LoginPassword.text());
											g_PlaintextPassword = false;
											enable = true;
										}
									}
									bool ready = g_NickName.length() > 0 && g_LoginPassword.length() == MAX_PASSWORD_LEN - 1;
									HWND check = GetDlgItem(window, IDC_REMEMBERACCOUNT);
									SendMessage(check, BM_SETCHECK, enable, 0);
									EnableWindow(check, FALSE);
									InvalidateRect(check, NULL, FALSE);
									EnableWindow(GetDlgItem(window, IDC_FORGETACCOUNT), g_NickName.length() > 0);
									EnableWindow(GetDlgItem(window, IDC_LOGIN), ready);
									g_UpdatingLoginFields = false;
								}
								return FALSE;
						}
					}
					break;

				case IDC_LOGIN:
					control->F1(window, IDC_LOGIN);
					return FALSE;

				case IDC_PERSONA_LOCALE:
					if (WS_Find_Dialog(IDD_WOL_LOGIN_LIMITED) && g_PlayerProfile.Get()) {
						HWND combo = GetDlgItem(window, IDC_PERSONA_LOCALE);
						int item = SendMessage(combo, CB_GETCURSEL, 0, 0);
						int locale = LOC_UNKNOWN;
						if (item != CB_ERR) {
							locale = SendMessage(combo, CB_GETITEMDATA, item, 0);
						}
						g_PlayerProfile.Get()->SetLocale(locale, LOCALE_FROM_PLAYER);
						return FALSE;
					}
					break;

				case IDC_PERSONA_COUNTRY:
					if (WS_Find_Dialog(IDD_WOL_LOGIN_LIMITED) && g_PlayerProfile.Get()) {
						int country = LOBBY_RANDOM;
						HWND combo = GetDlgItem(window, IDC_PERSONA_COUNTRY);
						int item = SendMessage(combo, CB_GETCURSEL, 0, 0);
						if (item != CB_ERR) {
							country = SendMessage(combo, CB_GETITEMDATA, item, 0);
						}
						g_PlayerProfile->SetCountry(country);
						return FALSE;
					}
					break;

				case IDC_BACK:
					control->F1(window, 2);
					return FALSE;

				case IDC_PERSONA_COLOR:
					if (WS_Find_Dialog(IDD_WOL_LOGIN_LIMITED) && g_PlayerProfile.Get()) {
						int value = LOBBY_RANDOM;
						HWND combo = GetDlgItem(window, IDC_PERSONA_COLOR);
						int item = SendMessage(combo, CB_GETCURSEL, 0, 0);
						if (item != CB_ERR) {
							value = SendMessage(combo, CB_GETITEMDATA, item, 0);
						}
						g_PlayerProfile->SetColor(value);
						return FALSE;
					}
					break;

				case IDC_WOL_PASSWORD:
					if (HIWORD(wparam) == EN_CHANGE && !g_UpdatingLoginFields) {
						g_PlaintextPassword = true;
						Get_Control_Text((HWND)lparam, &g_LoginPassword);
						Wstring text;
						Get_Control_Text(GetDlgItem(window, IDC_NICKNAME), &text);
						bool ready = text.length() > 0 && g_LoginPassword.length() == MAX_PASSWORD_LEN - 1;
						HWND check = GetDlgItem(window, IDC_REMEMBERACCOUNT);
						SendMessage(check, OD_DISABLEPAINT, 0, TRUE);
						EnableWindow(check, ready);
						InvalidateRect(check, NULL, FALSE);
						SendMessage(check, OD_DISABLEPAINT, 0, FALSE);
						EnableWindow(GetDlgItem(window, IDC_FORGETACCOUNT), FALSE);
						EnableWindow(GetDlgItem(window, IDC_LOGIN), ready);
						return FALSE;
					}
					break;

				case IDC_REMEMBERACCOUNT:
					g_RememberAccount = SendMessage((HWND)lparam, BM_GETCHECK, 0, 0) == BST_CHECKED;
					return FALSE;

				case IDC_FORGETACCOUNT:
					{
						g_UpdatingLoginFields = true;
						HWND combo = GetDlgItem(window, IDC_NICKNAME);
						int item = SendMessage(combo, OD_COMBOFINDSTRINGEXACT, -1, (LPARAM)g_NickName.text());
						if (item != CB_ERR) {
							Wstring name;
							Get_Combo_Item_Text(combo, item, &name);
							name.toLower();
							Wstring const autologin = WOL_Auto_Login_Persona();
							if (name == autologin.toLower()) {
								WOL_Set_Auto_Login_Persona("");
							}
							Wstring const lastvalid = WOL_Last_Valid_Persona();
							if (name == lastvalid.toLower()) {
								WOL_Set_Last_Valid_Persona("");
							}
							int slot = SendMessage(combo, CB_GETITEMDATA, item, 0);
							SendMessage(combo, CB_DELETESTRING, item, 0);
							g_pChat->SetNick(slot, "", "", 1);
						}
						SendMessage(combo, OD_SETTEXT, 0, (LPARAM)"");
						InvalidateRect(combo, NULL, FALSE);
						HWND edit = GetDlgItem(window, IDC_WOL_PASSWORD);
						SendMessage(edit, OD_SETTEXT, 0, (LPARAM)"");
						g_NickName.clear();
						g_LoginPassword.clear();
						g_PlaintextPassword = true;
						HWND check = GetDlgItem(window, IDC_REMEMBERACCOUNT);
						EnableWindow(check, FALSE);
						InvalidateRect(check, NULL, FALSE);
						EnableWindow(GetDlgItem(window, IDC_FORGETACCOUNT), FALSE);
						EnableWindow(GetDlgItem(window, IDC_LOGIN), FALSE);
						g_UpdatingLoginFields = false;
					}
					return FALSE;

				case IDC_NEW_ACCOUNT:
					NewLogin(window);
					return FALSE;

				case IDC_MANAGE_ACCOUNT:
					Do_Web_Page_Dialog("Manage");
					return FALSE;
			}
			break;

		case OD_SUBCLASSED:
			{
				g_UpdatingLoginFields = true;
				HWND combo = GetDlgItem(window, IDC_NICKNAME);
				HWND edit = GetDlgItem(window, IDC_WOL_PASSWORD);
				SendMessage(combo, OD_SETASCIIONLY, TRUE, 0);
				SendMessage(edit, OD_SETASCIIONLY, TRUE, 0);
				SendMessage(combo, EM_LIMITTEXT, MAX_USERNAME_LEN - 1, 0);
				SendMessage(edit, EM_LIMITTEXT, MAX_PASSWORD_LEN - 1, 0);
				Clear_ComboBox(combo);
				SendMessage(combo, CB_LIMITTEXT, MAX_USERNAME_LEN - 1, 0);
				for (int i = 1; i < 0x20; i++) {
					char const * nick;
					char const * pass;
					if (g_pChat->GetNick(i, &nick, &pass) == 0 && nick != NULL && strlen(nick) != 0) {
						int added = SendMessage(combo, OD_COMBOADDSTRING, 0, (LPARAM)nick);
						SendMessage(combo, CB_SETITEMDATA, added, i);
					}
				}
				Wstring saved(g_NickName);
				bool found = Recall_Stored_Login(g_NickName);
				if (!found) {
					g_NickName = saved;
				}
				SendMessage(combo, OD_SETTEXT, 0, (LPARAM)g_NickName.text());
				if (g_NickName.length() > 0) {
					SendMessage(edit, OD_SETTEXT, 0, (LPARAM)g_LoginPassword.text());
					g_PlaintextPassword = false;
				}
				bool ready = g_NickName.length() > 0 && g_LoginPassword.length() == MAX_PASSWORD_LEN - 1;
				HWND check = GetDlgItem(window, IDC_REMEMBERACCOUNT);
				SendMessage(check, OD_DISABLEPAINT, 0, TRUE);
				SendMessage(check, BM_SETCHECK, found, 0);
				EnableWindow(check, FALSE);
				InvalidateRect(check, NULL, FALSE);
				SendMessage(check, OD_DISABLEPAINT, 0, FALSE);
				EnableWindow(GetDlgItem(window, IDC_FORGETACCOUNT), g_NickName.length() > 0);
				EnableWindow(GetDlgItem(window, IDC_LOGIN), ready);
				WOLOptionsClass options;
				if (!options.IsStoreLoginAllowed()) {
					Fill_Locale_Combo(GetDlgItem(window, IDC_PERSONA_LOCALE));
					Fill_Side_Combo(window, IDC_PERSONA_COUNTRY);
					HWND country = GetDlgItem(window, IDC_PERSONA_COUNTRY);
					int count = SendMessage(country, CB_GETCOUNT, 0, 0);
					for (int j = 0; j < count; j++) {
						int data = SendMessage(country, CB_GETITEMDATA, j, 0);
						if (data == g_PlayerProfile.Get()->Country) {
							SendMessage(country, CB_SETCURSEL, j, 0);
							break;
						}
					}
					Init_Color_Entries();
					Fill_Color_Combo(window, IDC_PERSONA_COLOR);
					HWND side = GetDlgItem(window, IDC_PERSONA_COLOR);
					count = SendMessage(side, CB_GETCOUNT, 0, 0);
					for (int k = 0; k < count; k++) {
						int data = SendMessage(side, CB_GETITEMDATA, k, 0);
						if (data == g_PlayerProfile.Get()->Color) {
							SendMessage(side, CB_SETCURSEL, k, 0);
							break;
						}
					}
					Populate_Server_Choices(GetDlgItem(window, IDC_PERSONA_SERVER), true);
				}
				g_UpdatingLoginFields = false;
			}
			return FALSE;

		case OD_MOVEOUTDONE:
			ShowWindow(window, SW_HIDE);
			OwnerDraw::SetUserData2(window, TRUE);
			return FALSE;

		case OD_TABPRESSED:
			{
				bool previous = wparam != 0;
				HWND child = (HWND)lparam;
				HWND parent = GetParent(child);
				while (parent && child && parent != window) {
					child = parent;
					parent = GetParent(child);
				}
				if (child) {
					Focus_Next_Tab_Item(child, previous);
					return FALSE;
				}
			}
			break;

		case OD_ENTERPRESSED:
			{
				Get_Control_Text(GetDlgItem(window, IDC_WOL_PASSWORD), &g_LoginPassword);
				Wstring text;
				Get_Control_Text(GetDlgItem(window, IDC_NICKNAME), &text);
				if (text.length() > 0 && g_LoginPassword.length() == MAX_PASSWORD_LEN - 1) {
					PostMessage(GetDlgItem(window, IDC_LOGIN), BM_CLICK, 0, 0);
				}
			}
			break;
	}
	return FALSE;
}

void __fastcall WOL_Set_Auto_Login(bool value);

// FUNCTION: GAMEMD 0x0079AE00
BOOL CALLBACK Wonline_Autologin_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == WM_INITDIALOG && lparam) {
		SetWindowLong(window, DWL_USER, ((int *)lparam)[1]);
	}
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDOK:
					WOL_Set_Auto_Login_Persona(g_NickName);
					control->F1(window, 1);
					break;

				case IDCANCEL:
					bool checked = IsDlgButtonChecked(window, IDC_DO_NOT_ASK) == BST_CHECKED;
					WOL_Set_Auto_Login(!checked);
					control->F1(window, 2);
					break;
			}
			break;
	}
	return FALSE;
}

void __fastcall Update_Buddy_Buttons(HWND dialog);

// FUNCTION: GAMEMD 0x0079AF10
void __fastcall Refresh_Buddy_List(HWND dialog)
{
	HWND list = GetDlgItem(dialog, IDC_BUDDY_LIST);
	SendMessageA(list, OD_DISABLEPAINT, 0, TRUE);

	for (int i = 0; i < g_BuddyList.length(); ++i) {
		Wstring buddy;
		g_BuddyList.get(buddy, i);
		WideWstring display = Wstring_To_Wide(buddy);
		WolEntryState state = WOL_ENTRY_STATE_NONE;
		g_BuddyStatus.getValue(buddy, state);

		int row = SendMessageA(list, OD_FINDSTRINGEXACT, 0, (LPARAM)buddy.text());
		if (row == LB_ERR) {
			row = SendMessageA(list, OD_ADDSTRING, 0, (LPARAM)buddy.text());
		}

		OwnerDraw::CellData name;
		name.type = OwnerDraw::CellData::TEXT;
		name.string.set(display.get());
		name.hint.set(L"");

		OwnerDraw::CellData status;
		status.type = OwnerDraw::CellData::TEXT;
		status.hint.set(L"");

		OwnerDraw::CellData mode;
		mode.type = OwnerDraw::CellData::INVALID;
		mode.string.set(L"");
		mode.hint.set(L"");

		OwnerDraw::CellData password;
		password.type = OwnerDraw::CellData::INVALID;
		password.string.set(L"");
		password.hint.set(L"");

		OwnerDraw::CellData gameType;
		gameType.type = OwnerDraw::CellData::INVALID;
		gameType.string.set(L"");
		gameType.hint.set(L"");

		OwnerDraw::CellData ping;
		ping.type = OwnerDraw::CellData::INVALID;
		ping.string.set(L"");
		ping.hint.set(L"");

		switch (state) {
		case WOL_ENTRY_STATE_FIND_OFF:
			status.string.set(
			    StringTable::LoadString("WOL:BuddyDisabledFind", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x67BD));
			name.color = status.color = 0x808080;
			break;

		case WOL_ENTRY_STATE_OFFLINE:
			status.string.set(StringTable::LoadString("WOL:BuddyOffline", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x67C3));
			name.color = status.color = 0x808080;
			break;

		case WOL_ENTRY_STATE_ONLINE:
			status.string.set(StringTable::LoadString("WOL:BuddyOnline", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x67C9));
			name.color = status.color = 0xf0f0;
			break;

		case WOL_ENTRY_STATE_QUICKMATCH:
		case WOL_ENTRY_STATE_WDT:
			status.string.set(
			    StringTable::LoadString("WOL:BuddyQuickMatching", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x67D0));
			name.color = status.color = 0x80ff00;
			break;

		case WOL_ENTRY_STATE_LOBBY: {
			Channel channel;
			memset(&channel, 0, sizeof(channel));

			if (!g_BuddyChannels.getValue(buddy, channel)) {
				status.string.set(StringTable::LoadString("WOL:BuddyOnline", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x67E9));
				name.color = status.color = 0xf0f0;
			} else {
				if (channel.type == CHANNELTYPE_CHAT && strncmp((char *)channel.name, g_LobbyPrefix, strlen(g_LobbyPrefix)) == 0) {
					int lobby = atol((char *)channel.name + strlen(g_LobbyPrefix));
					int page = lobby / WOL_LOBBY_NUM;

					WideWstring location(g_Lobbies[lobby % WOL_LOBBY_NUM]);

					if (page) {
						location += L" ";
						location += WideWstring_FromInt(page + 1);
					}
					status.string.set(location.get());
				} else {
					status.string.set(Wide_Text((char *)channel.name));
				}
				name.color = status.color = 0xff4000;
			}
			break;
		}

		case WOL_ENTRY_STATE_GAME: {
			Channel game;
			memset(&game, 0, sizeof(game));
			char found = g_BuddyChannels.getValue(buddy, game);

			if (found) {
				Wstring game_name((char *)game.name);
				found = Find_Channel(&game_name, &g_GameChannelList, &game);
			}

			if (found) {
				char options[132];
				strncpy(options, (char *)game.exInfo, 128);
				int version = 0, rules_hash = 0, ai_players = 0;
				int seated_observer = 0, observer_allowed = 0;
				Wstring rest;

				Parse_Channel_Info(options, &version, &rules_hash, &ai_players, &seated_observer, &observer_allowed, &rest);

				unsigned int current = game.currentUsers - seated_observer + ai_players;
				int reserved = (seated_observer != 0 || observer_allowed != 0);
				unsigned int maximum = game.maxUsers - reserved;

				wchar_t details[80];
				swprintf(details, L"%hs %d/%d", game.name, current, maximum);
				status.string.set(details);
				name.color = status.color = 0xffff00;

				mode.type = OwnerDraw::CellData::SURFACE;

				if (game.tournament != 0) {
					mode.surf = SurfaceCache.GetSurface("woltrny.pcx", NULL);
					mode.hint.set(
					    StringTable::LoadString("TXT_TOURNAMENT_GAME", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x680D));
				} else if (game.reserved & CHANNEL_BATTLE_CLAN) {
					mode.surf = SurfaceCache.GetSurface("wolclan.pcx", NULL);
					mode.hint.set(
					    StringTable::LoadString("TXT_BATTLECLAN_GAME", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6810));
				} else {
					mode.surf = SurfaceCache.GetSurface("gt18.bmp", NULL);
					mode.hint.set(L"");
				}

				if (game.reserved & (CHANNEL_LIMIT_640|CHANNEL_LIMIT_800)) {
					if (seated_observer == 0 && observer_allowed != 0) {
						gameType.type = OwnerDraw::CellData::SURFACE;
						gameType.surf = SurfaceCache.GetSurface("wolrslkob.pcx", NULL);
					} else {
						gameType.type = OwnerDraw::CellData::SURFACE;
						gameType.surf = SurfaceCache.GetSurface("wolreslk.pcx", NULL);
					}
				} else if (seated_observer == 0 && observer_allowed != 0) {
					gameType.type = OwnerDraw::CellData::SURFACE;
					gameType.surf = SurfaceCache.GetSurface("wolob.pcx", NULL);
				}

				if (game.flags & CHAN_MODE_KEY) {
					password.type = OwnerDraw::CellData::SURFACE;
					password.surf = SurfaceCache.GetSurface("wolpriv.pcx", NULL);
					password.hint.set(
					    StringTable::LoadString("TXT_GAME_PASSWORD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6830));
				}

				ping.type = OwnerDraw::CellData::PING;
				ping.pingtime = game.latency;
				swprintf(details, StringTable::LoadString("WOL:GamePing", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6835),
				         game.latency);
				ping.hint.set(details);
			} else {
				status.string.set(StringTable::LoadString("WOL:BuddyOnline", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6838));
				name.color = status.color = 0xf0f0;
			}
			break;
		}

		case WOL_ENTRY_STATE_PLAYING:
			status.string.set(StringTable::LoadString("WOL:BuddyPlayingGame", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x683F));
			name.color = status.color = 0x3050ff;
			break;

		default:
			status.string.set(
			    StringTable::LoadString("WOL:BuddyUnknownStatus", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6845));
			name.color = status.color = 0x808080;
			break;
		}

		SendMessageA(list, OD_SETCELL, MAKEWPARAM(g_BuddyColumns, row), (LPARAM)&name);
		SendMessageA(list, OD_SETCELL, MAKEWPARAM(g_Col_BuddyMode, row), (LPARAM)&mode);
		SendMessageA(list, OD_SETCELL, MAKEWPARAM(g_Col_BuddyPassword, row), (LPARAM)&password);
		SendMessageA(list, OD_SETCELL, MAKEWPARAM(g_Col_BuddyGameType, row), (LPARAM)&gameType);
		SendMessageA(list, OD_SETCELL, MAKEWPARAM(g_Col_BuddyStatus, row), (LPARAM)&status);
		SendMessageA(list, OD_SETCELL, MAKEWPARAM(g_Col_BuddyPing, row), (LPARAM)&ping);
	}

	int wanted = -1;
	if (g_SelectedBuddy.length() > 0) {
		wanted = SendMessageA(list, OD_FINDSTRINGEXACT, 0, (LPARAM)g_SelectedBuddy.text());
	}

	if (wanted != SendMessageA(list, LB_GETCURSEL, 0, 0)) {
		SendMessageA(list, LB_SETCURSEL, wanted, 0);
	}

	SendMessageA(list, OD_DISABLEPAINT, 0, FALSE);
	InvalidateRect(list, NULL, FALSE);
	Update_Buddy_Buttons(dialog);
	Update_Buddy_Profile(dialog);
}

// FUNCTION: GAMEMD 0x0079BA60
bool __fastcall Can_Join_Channel(Channel * chan, bool verbose, bool observer)
{
	bool restricted = Is_Channel_Flag_11(chan) || Is_Channel_Flag_12(chan);
	if (restricted != Is_Matchmaking_Session()) {
		return false;
	}
	if (Is_Channel_Flag_8(chan) && g_OwnSquadID < 1) {
		if (!verbose) {
			return false;
		}
		PMessagePrintf(-1, StringTable::LoadString("TXT_NO_CLAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x686D));
		return false;
	}
	char text[0x84];
	strcpy(text, (char *)chan->exInfo);
	int version = 0;
	int rules_hash = 0;
	int ai_players = 0;
	int seated_observer = 0;
	int observer_allowed = 0;
	Wstring file;
	Parse_Channel_Info(text, &version, &rules_hash, &ai_players, &seated_observer, &observer_allowed, &file);
	int buildnum = Channel_Version();
	int crc = GetINIHash();
	if (buildnum == version && crc == rules_hash) {
		if (!observer) {
			int users = chan->currentUsers - seated_observer + ai_players;
			int reserved = (seated_observer != 0 || observer_allowed != 0) ? 1 : 0;
			if (users >= (int)chan->maxUsers - reserved) {
				if (verbose) {
					PMessagePrintf(-1, StringTable::LoadString("WOL:GameFull", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x689C));
				}
			} else {
				return true;
			}
		} else {
			if (observer_allowed == 0 || seated_observer != 0) {
				if (verbose) {
					PMessagePrintf(-1, StringTable::LoadString("TXT_OBSERVER_FULL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x68A4));
				}
			} else {
				return true;
			}
		}
	} else if (verbose) {
		PMessagePrintf(-1, StringTable::LoadString("TXT_MISMATCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6891));
	}
	return false;
}

// FUNCTION: GAMEMD 0x0079BC80
bool Can_Join_Selected_Buddy(void)
{
	if (g_SelectedBuddy.length() == 0) {
		return false;
	}
	WolEntryState state = WOL_ENTRY_STATE_NONE;
	g_BuddyStatus.getValue(g_SelectedBuddy, state);
	if (state == WOL_ENTRY_STATE_LOBBY) {
		return true;
	}
	if (state != WOL_ENTRY_STATE_GAME) {
		return false;
	}
	Channel channel;
	if (!g_BuddyChannels.getValue(g_SelectedBuddy, channel)) {
		return false;
	}
	Wstring game_name((char *)channel.name);
	Channel game;
	if (!Find_Channel(&game_name, &g_GameChannelList, &game)) {
		return false;
	}
	return(Can_Join_Channel(&game, false, Game::ObserverMode != 0));
}

// FUNCTION: GAMEMD 0x0079BE70
void Open_Buddy_Page_Dialog(void)
{
	HWND dialog = WS_Create_Dialog(ProgramInstance, IDD_WOL_PAGE_REPLY, MainWindow, WOL_Page_Reply_Dialog_Proc, FALSE);
	OwnerDraw::Show_Dialog(dialog, IDD_WOL_PAGE_REPLY);
	SendMessage(dialog, OD_SETTOP, 0, 1);
	ShowWindow(dialog, SW_SHOWNORMAL);
	WS_Wait_Dialog(dialog, WOL_Wait_Callback, false, true, true);
}

// FUNCTION: GAMEMD 0x0079BED0
bool Is_Selected_Buddy_Known(void)
{
	if (g_SelectedBuddy.length() == 0) {
		return false;
	}

	WolEntryState state = WOL_ENTRY_STATE_NONE;
	g_BuddyStatus.getValue(g_SelectedBuddy, state);

	if ((int)state >= WOL_ENTRY_STATE_NONE && (int)state <= WOL_ENTRY_STATE_OFFLINE) {
		return false;
	}

	return true;
}

int g_BuddyFindTime;

static inline void Set_Text(HWND window, wchar_t const * text)
{
	SendMessage(window, OD_SETTEXTW, 0, (LPARAM)text);
}

// FUNCTION: GAMEMD 0x0079BF50
void __fastcall Update_Buddy_Buttons(HWND dialog)
{
	EnableWindow(GetDlgItem(dialog, IDC_REMOVE_BUDDY), g_SelectedBuddy.length() > 0);

	EnableWindow(GetDlgItem(dialog, IDC_JOINLEAVE), Can_Join_Selected_Buddy());

	EnableWindow(GetDlgItem(dialog, IDC_PAGE), Is_Selected_Buddy_Known());
}

// FUNCTION: GAMEMD 0x0079C040
void __fastcall Update_Buddy_Profile(HWND dialog)
{
	HWND name_label = GetDlgItem(dialog, IDC_PERSONA_LABEL);
	HWND rank_label = GetDlgItem(dialog, IDC_PERSONA_RANK);
	HWND points_label = GetDlgItem(dialog, IDC_PERSONA_POINTS);
	HWND wins_label = GetDlgItem(dialog, IDC_PERSONA_WINS);
	HWND losses_label = GetDlgItem(dialog, IDC_PERSONA_LOSSES);
	HWND disconnects_label = GetDlgItem(dialog, IDC_PERSONA_DISCONNECTS);
	if (g_SelectedBuddy.length() == 0) {
		Set_Text(name_label, L"");
		Set_Text(rank_label, L"");
		Set_Text(points_label, L"");
		Set_Text(wins_label, L"");
		Set_Text(losses_label, L"");
		Set_Text(disconnects_label, L"");
		return;
	}
	WideWstring format(StringTable::LoadString("GUI:UserProfileLabel", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6902));
	wchar_t * text = new wchar_t[format.length() + g_SelectedBuddy.length() + 1];
	swprintf(text, format.get(), g_SelectedBuddy.get());
	HWND name_item = GetDlgItem(dialog, IDC_PERSONA_LABEL);
	Set_Text(name_item, text);
	delete text;
	Ladder ladder;
	memset(&ladder, 0, sizeof(ladder));
	Wstring key = ((Wstring const &)g_SelectedBuddy).toLower();
	if (g_GeneralLadderDict.getValue(key, ladder)) {
		Set_Text(rank_label, WideWstring_FromInt(ladder.rung).text());
		Set_Text(points_label, WideWstring_FromInt(ladder.points).text());
		Set_Text(wins_label, WideWstring_FromInt(ladder.wins).text());
		Set_Text(losses_label, WideWstring_FromInt(ladder.losses).text());
		Set_Text(disconnects_label, WideWstring_FromInt(ladder.disconnects).text());
	} else {
		WideWstring unknown(StringTable::LoadString("GUI:UnknownStats", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6913));
		Set_Text(rank_label, unknown.text());
		Set_Text(points_label, unknown.text());
		Set_Text(wins_label, unknown.text());
		Set_Text(losses_label, unknown.text());
		Set_Text(disconnects_label, unknown.text());
	}
}

// FUNCTION: GAMEMD 0x0079C3A0
void Request_Next_Buddy_Find(void)
{
	if (g_BuddyFindName.length() > 0) {
		if ((unsigned int)(time(NULL) - g_BuddyFindTime) < 5) {
			return;
		}
		g_BuddyFindName.clear();
	}
	if (g_BuddyRequests.length() == 0) {
		return;
	}
	g_BuddyRequests.removeHead(g_BuddyFindName);
	g_BuddyFindTime = time(NULL);
	User user;
	memset(&user, 0, sizeof(user));
	strcpy((char *)user.name, g_BuddyFindName.get());
	g_pChat->RequestFind(&user);
}

// FUNCTION: GAMEMD 0x0079C520
bool __fastcall Is_Valid_New_Buddy(Wstring * name)
{
	Wstring lower(*name);
	lower.toLower();
	if (name->length() == 0) {
		return false;
	}
	if (((Wstring const &)lower).toLower() == ((Wstring const &)g_NickName).toLower()) {
		return false;
	}
	if (name->containsAny(" ,;")) {
		return false;
	}
	for (int i = 0; i < g_BuddyList.length(); i++) {
		Wstring entry;
		g_BuddyList.get(entry, i);
		entry.toLower();
		if (entry == lower) {
			return false;
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x0079C650
void __fastcall Add_Buddy_Name(Wstring * name)
{
	if (!Is_Valid_New_Buddy(name)) {
		return;
	}
	Wstring entry(*name);
	g_BuddyList.addTail(entry);
	g_BuddyRequests.addTail(entry);
	g_BuddyAddQueue.addTail(entry);
	Request_Next_Buddy_Find();
}

// FUNCTION: GAMEMD 0x0079C8D0
void __fastcall Add_Buddy(Wstring * name)
{
	if (!Is_Valid_New_Buddy(name)) {
		return;
	}
	User user;
	memset(&user, 0, sizeof(user));
	strncpy((char *)user.name, name->text(), MAX_USERNAME_LEN - 1);
	g_pChat->RequestBuddyAdd(&user);
	if (Is_Valid_New_Buddy(name)) {
		Wstring entry(*name);
		g_BuddyList.addTail(entry);
		g_BuddyRequests.addTail(entry);
		g_BuddyAddQueue.addTail(entry);
		Request_Next_Buddy_Find();
	}
	Request_Buddy_Ladders();
}

// FUNCTION: GAMEMD 0x0079CBA0
void __fastcall Remove_Buddy(Wstring * name)
{
	User user;
	for (int i = 0; i < g_BuddyList.length(); i++) {
		Wstring entry;
		g_BuddyList.get(entry, i);
		if (entry == *name) {
			g_BuddyList.remove(i);
			Wstring key(*name);
			g_BuddyChannels.remove(key);
			g_BuddyStatus.remove(key);
			memset(&user, 0, sizeof(user));
			strncpy((char *)user.name, name->text(), MAX_USERNAME_LEN - 1);
			g_pChat->RequestBuddyDelete(&user);
			return;
		}
	}
}

int g_BuddyRefreshTime;

// FUNCTION: GAMEMD 0x0079CE70
void Refresh_Buddy_Status(void)
{
	g_BuddyRefreshTime = time(NULL);
	if (!Request_Game_Channel_List(1, false)) {
		SetEvent(g_WaitEventHandles[EV_ERROR]);
		return;
	}
	g_BuddyRequests.clear();
	for (int i = 0; i < g_BuddyList.length(); i++) {
		Wstring node;
		g_BuddyList.get(node, i);
		g_BuddyRequests.addTail(node);
	}
	Request_Next_Buddy_Find();
}

// FUNCTION: GAMEMD 0x0079D110
void Request_Buddy_Ladders(void)
{
	int count = g_BuddyAddQueue.length();
	if (count > 10) {
		count = 10;
	} else if (count == 0) {
		return;
	}
	Wstring keys;
	for (int i = 0; i < count; i++) {
		Wstring name;
		g_BuddyAddQueue.removeHead(name);
		if (keys.length() > 0) {
			keys += ":";
		}
		keys += name;
	}
	g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, keys.get(), LADDER_CODE(g_GameSKU), -1, 0, 0);
	g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, keys.get(), LADDER_CODE(g_GameSKU));
}

// FUNCTION: GAMEMD 0x0079D2F0
void Request_All_Buddy_Ladders(void)
{
	g_BuddyAddQueue.clear();
	for (int i = 0; i < g_BuddyList.length(); i++) {
		Wstring node;
		g_BuddyList.get(node, i);
		g_BuddyAddQueue.addTail(node);
	}
	Request_Buddy_Ladders();
}

int __fastcall Get_List_Item_Wide_Text(HWND listbox, int index, WideWstring * text);

// FUNCTION: GAMEMD 0x0079D4E0
void Reset_Buddy_Lists(void)
{
	g_BuddyList.clear();
	g_BuddyRequests.clear();
	g_BuddyStatus.clear();
	g_BuddyChannels.clear();
	g_pChat->RequestBuddyList();
	if (Session.WOLWelcomeChoice != WOL_CHOICE_WORLD_DOMINATION && Session.WOLWelcomeChoice != WOL_CHOICE_QUICK_MATCH && Session.WOLWelcomeChoice != WOL_CHOICE_QUICK_COOP) {
		Refresh_Buddy_Status();
	}
	Request_All_Buddy_Ladders();
}

// FUNCTION: GAMEMD 0x0079D720
BOOL CALLBACK WOL_Page_Buddy_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	switch (message) {
		case WM_DESTROY:
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_INPUT:
					switch (HIWORD(wparam)) {
						case EN_CHANGE: {
							WideWstring text;
							Get_Control_Wide_Text((HWND)lparam, &text);
							EnableWindow(GetDlgItem(window, IDC_PAGE), text.length() > 0);
							return FALSE;
						}

						case EN_UPDATE: {
							WideWstring text;
							Get_Control_Wide_Text((HWND)lparam, &text);
							text.trimTrailing(L"\n\r");
							return FALSE;
						}

						case EN_MAXTEXT:
							SendMessage(GetDlgItem(window, IDC_PAGE), BM_CLICK, 0, 0);
							return FALSE;

						default:
							return FALSE;
					}

				case IDC_PAGE: {
					WideWstring text;
					HWND edit = GetDlgItem(window, IDC_INPUT);
					Get_Control_Wide_Text(edit, &text);
					SendMessage(edit, OD_SETTEXTW, 0, (LPARAM)L"");
					if (text.length() > 0) {
						text.trimTrailing(L"\n\r");
						User user;
						memset(&user, 0, sizeof(user));
						strcpy((char *)user.name, g_SelectedBuddy.get());
						g_pChat->RequestUnicodePage(&user, text.get());
					}
					InvalidateRect(edit, NULL, FALSE);
					WS_Destroy_Dialog(window, IDC_PAGE);
					return FALSE;
				}

				case IDC_BACK:
					WS_Destroy_Dialog(window, IDC_BACK);
					return FALSE;

				default:
					return FALSE;
			}

		case OD_SUBCLASSED: {
			HWND edit = GetDlgItem(window, IDC_INPUT);
			SendMessage(edit, EM_LIMITTEXT, 0x78, 0);
			SendMessage(edit, OD_SETTEXTW, 0, (LPARAM)L"");
			EnableWindow(GetDlgItem(window, IDC_PAGE), FALSE);
			HWND label = GetDlgItem(window, IDC_PAGE_BUDDY_NAME);
			SendMessage(label, OD_SETTEXT, 0, (LPARAM)g_SelectedBuddy.text());
			return FALSE;
		}

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		default:
			return FALSE;
	}
}

// FUNCTION: GAMEMD 0x0079DA90
Wstring __fastcall Buddy_Name_From_List(HWND list)
{
	int index = SendMessage(list, LB_GETCURSEL, 0, 0);
	if (index == LB_ERR) {
		index = 0;
	}
	while (index < SendMessage(list, LB_GETCOUNT, 0, 0)) {
		WideWstring text;
		Get_List_Item_Wide_Text(list, index, &text);
		if (text.getChar(0) == L'(' && text.truncate(L')')) {
			text.removeChar(L'(');
			return Wstring_Narrow(text);
		}
		index++;
	}
	return g_SelectedBuddy;
}

static inline void Set_Item_Text(HWND item, Wstring const & text)
{
	SendMessage(item, OD_SETTEXT, 0, (LPARAM)text.text());
}

// FUNCTION: GAMEMD 0x0079DB50
BOOL CALLBACK WOL_Page_Reply_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	switch (message) {
		case WM_DESTROY:
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_PMESSAGES:
					switch (HIWORD(wparam)) {
						case LBN_SELCHANGE: {
							Wstring name = Buddy_Name_From_List((HWND)lparam);
							HWND label = GetDlgItem(window, IDC_PAGE_REPLYTO);
							SendMessage(label, OD_SETTEXT, 0, (LPARAM)name.text());
							return FALSE;
						}

						default:
							return FALSE;
					}

				case IDC_INPUT:
					switch (HIWORD(wparam)) {
						case EN_CHANGE: {
							WideWstring text;
							Get_Control_Wide_Text((HWND)lparam, &text);
							EnableWindow(GetDlgItem(window, IDC_PAGE), text.length() > 0);
							return FALSE;
						}

						case EN_UPDATE: {
							WideWstring text;
							Get_Control_Wide_Text((HWND)lparam, &text);
							text.trimTrailing(L"\n\r");
							return FALSE;
						}

						case EN_MAXTEXT: {
							WideWstring text;
							Get_Control_Wide_Text((HWND)lparam, &text);
							text.trimTrailing(L"\n\r");
							if (text.length() > 0) {
								SendMessage(GetDlgItem(window, IDC_PAGE), BM_CLICK, 0, 0);
							}
							return FALSE;
						}

						default:
							return FALSE;
					}

				case IDC_PAGE: {
					WideWstring text;
					HWND edit = GetDlgItem(window, IDC_INPUT);
					Get_Control_Wide_Text(edit, &text);
					SendMessage(edit, OD_SETTEXTW, 0, (LPARAM)L"");
					Wstring name = Buddy_Name_From_List(GetDlgItem(window, IDC_PMESSAGES));
					if (name.length() > 0 && text.length() > 0) {
						text.trimTrailing(L"\n\r");
						User user;
						memset(&user, 0, sizeof(user));
						strcpy((char *)user.name, name.get());
						g_pChat->RequestUnicodePage(&user, text.get());
						wchar_t * message = text.get();
						PMessagePrintf(ColorUser, L"[%hs] %s", g_NickName.c_str(), message);
					}
					EnableWindow((HWND)lparam, FALSE);
					InvalidateRect(edit, NULL, FALSE);
					return FALSE;
				}

				case IDC_BACK:
					WS_Destroy_Dialog(window, IDC_PAGE);
					return FALSE;

				default:
					return FALSE;
			}

		case OD_SUBCLASSED: {
			HWND edit = GetDlgItem(window, IDC_INPUT);
			SendMessage(edit, EM_LIMITTEXT, 0x78, 0);
			SendMessage(edit, OD_SETTEXTW, 0, (LPARAM)L"");
			EnableWindow(GetDlgItem(window, IDC_PAGE), FALSE);
			Set_Item_Text(GetDlgItem(window, IDC_PAGE_REPLYTO), Buddy_Name_From_List(GetDlgItem(window, IDC_PMESSAGES)));
			if (MouseCursor) {
				MouseCursor->Release_Mouse();
			}
			return FALSE;
		}

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		default:
			return FALSE;
	}
}

// FUNCTION: GAMEMD 0x0079DFE0
BOOL CALLBACK WOL_Add_Buddy_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == WM_INITDIALOG && lparam) {
		SetWindowLong(window, DWL_USER, ((int *)lparam)[1]);
	}
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_INPUT:
					if (HIWORD(wparam) != 0) {
						Wstring name;
						Get_Control_Text((HWND)lparam, &name);
						EnableWindow(GetDlgItem(window, IDC_ADD_BUDDY), Is_Valid_New_Buddy(&name));
					}
					return FALSE;

				case IDC_BACK:
					control->F1(window, IDC_BACK);
					return FALSE;

				case IDC_ADD_BUDDY: {
					Wstring name;
					HWND edit = GetDlgItem(window, IDC_INPUT);
					Get_Control_Text(edit, &name);
					SendMessage(edit, OD_SETTEXT, 0, (LPARAM)"");
					if (Is_Valid_New_Buddy(&name)) {
						Add_Buddy(&name);
					}
					InvalidateRect(edit, NULL, FALSE);
					control->F1(window, IDC_ADD_BUDDY);
					return FALSE;
				}

				default:
					return FALSE;
			}

		case OD_SUBCLASSED: {
			HWND edit = GetDlgItem(window, IDC_INPUT);
			SendMessage(edit, EM_LIMITTEXT, MAX_USERNAME_LEN - 1, 0);
			SendMessage(edit, OD_SETASCIIONLY, TRUE, 0);
			SendMessage(edit, OD_SETTEXT, 0, (LPARAM)"");
			EnableWindow(GetDlgItem(window, IDC_ADD_BUDDY), FALSE);
			return FALSE;
		}

		case OD_ENTERPRESSED:
			PostMessage(GetDlgItem(window, IDC_ADD_BUDDY), BM_CLICK, 0, 0);
			return FALSE;

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);

		case WM_ERASEBKGND:
			return TRUE;

		default:
			return FALSE;
	}
}

// FUNCTION: GAMEMD 0x0079E520
BOOL CALLBACK Buddy_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == WM_INITDIALOG && lparam) {
		SetWindowLong(window, DWL_USER, ((int *)lparam)[1]);
	}
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_DESTROY:
			KillTimer(window, 0);
			KillTimer(window, IDC_BUDDY_REFRESH);
			Write_Observer_Mode();
			return FALSE;

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case OD_SUBCLASSED:
			{
				Update_Observer_Buttons(window);
				HWND item = GetDlgItem(window, IDC_BUDDY_LIST);
				SendMessage(item, OD_ADDCOLUMN, g_BuddyNameWidth, g_BuddyColumns);
				SendMessage(item, OD_ADDCOLUMN, 0, g_Col_BuddyMode);
				SendMessage(item, OD_ADDCOLUMN, 0, g_Col_BuddyPassword);
				SendMessage(item, OD_ADDCOLUMN, 0, g_Col_BuddyGameType);
				SendMessage(item, OD_ADDCOLUMN, g_BuddyStatusWidth, g_Col_BuddyStatus);
				SendMessage(item, OD_ADDCOLUMN, 0, g_Col_BuddyPing);
				item = GetDlgItem(window, IDC_BUDDY_REFRESH);
				SendMessage(item, OD_SETIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("wouref.pcx", NULL));
				SendMessage(item, OD_SETALTIMAGE, 0, (LPARAM)SurfaceCache.GetSurface("wodref.pcx", NULL));
				Reset_Buddy_Lists();
				SetTimer(window, 0, 1000, NULL);
			}
			return FALSE;

		case WM_COMMAND:
			if (control->F2()) {
				return FALSE;
			}
			switch (LOWORD(wparam)) {
				case IDC_PAGE:
					Open_Buddy_Page_Dialog();
					return FALSE;

				case IDC_INPUT:
					switch (HIWORD(wparam)) {
						case EN_CHANGE: {
							Wstring text;
							Get_Control_Text((HWND)lparam, &text);
							EnableWindow(GetDlgItem(window, IDC_ADD_BUDDY), text.length() != 0);
							return FALSE;
						}

						default:
							return FALSE;
					}

				case IDC_NEWCHAN:
					control->F1(window, IDC_NEWCHAN);
					return FALSE;

				case IDC_BACK:
					control->F1(window, IDC_BACK);
					return FALSE;

				case IDC_JOINLEAVE:
					control->F1(window, IDC_JOINLEAVE);
					return FALSE;

				case IDC_OBSERVER_ICON:
				case IDC_OBSERVER_CHECK:
					{
						int checked = 0;
						HWND item = GetDlgItem(window, IDC_OBSERVER_CHECK);
						if (item) {
							checked = SendMessage(item, BM_GETCHECK, 0, 0);
						}
						if (LOWORD(wparam) == IDC_OBSERVER_ICON) {
							checked = checked == 0;
						}
						Game::ObserverMode = checked;
						Update_Observer_Buttons(NULL);
					}
					return FALSE;

				case IDC_ADD_BUDDY:
					{
						SimpleWonlineDialogControl dialog;
						Run_Dialog_Control(IDD_WOL_ADD_BUDDY, WOL_Add_Buddy_Dialog_Proc, &dialog);
						Refresh_Buddy_List(window);
					}
					return FALSE;

				case IDC_REMOVE_BUDDY:
					{
						HWND list = GetDlgItem(window, IDC_BUDDY_LIST);
						int sel = SendMessage(list, LB_GETCURSEL, 0, 0);
						if (sel == LB_ERR) {
							return FALSE;
						}
						Wstring name;
						Get_List_Item_Text(list, sel, &name);
						Remove_Buddy(&name);
						SendMessage(list, LB_DELETESTRING, sel, 0);
						g_SelectedBuddy.clear();
						Refresh_Buddy_List(window);
					}
					return FALSE;

				case IDC_BUDDY_REFRESH:
					EnableWindow((HWND)lparam, FALSE);
					Refresh_Buddy_Status();
					SetTimer(window, IDC_BUDDY_REFRESH, 3000, NULL);
					return FALSE;

				case IDC_BUDDY_LIST:
					switch (HIWORD(wparam)) {
						case LBN_SELCHANGE:
							{
								HWND list = (HWND)lparam;
								int sel = SendMessage(list, LB_GETCURSEL, 0, 0);
								if (sel == LB_ERR) {
									g_SelectedBuddy.clear();
								} else {
									Get_List_Item_Text(list, sel, &g_SelectedBuddy);
								}
								Update_Buddy_Buttons(window);
								Update_Buddy_Profile(window);
							}
							return FALSE;

						case LBN_DBLCLK:
							if (Can_Join_Selected_Buddy()) {
								SendMessage(GetDlgItem(window, IDC_JOINLEAVE), BM_CLICK, 0, 0);
								return FALSE;
							}
							if (Is_Selected_Buddy_Known()) {
								SendMessage(GetDlgItem(window, IDC_PAGE), BM_CLICK, 0, 0);
								return FALSE;
							}
							return FALSE;

						default:
							return FALSE;
					}

				default:
					return FALSE;
			}

		case WM_TIMER:
			switch (wparam) {
				case 0:
					if ((unsigned int)(time(NULL) - g_BuddyRefreshTime) > 30) {
						Refresh_Buddy_Status();
					}
					return FALSE;

				case IDC_BUDDY_REFRESH:
					KillTimer(window, wparam);
					EnableWindow(GetDlgItem(window, wparam), TRUE);
					return FALSE;

				default:
					return FALSE;
			}

		default:
			return FALSE;
	}
}
// FUNCTION: GAMEMD 0x0079F0A0
bool __fastcall Find_Channel(Wstring * name, ArrayList<Channel> * channels, Channel * result)
{
	memset(result, 0, sizeof(Channel));
	for (int i = 0; i < channels->length(); i++) {
		channels->get(*result, i);
		char * text = name->text();
		if (stricmp((char *)result->name, text) == 0) {
			return true;
		}
	}
	memset(result, 0, sizeof(Channel));
	return false;
}

BOOL CALLBACK Buddy_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
bool __fastcall Host_Game(void);
void Load_Buddy_List_Art(void);
void Free_Buddy_List_Art(void);

// FUNCTION: GAMEMD 0x0079F140
int Buddy_List_Main(bool first_time)
{
	g_PlayingNetGame = false;
	g_GameStarted = GAME_START_NONE;
	Start_Network_Session();
	if (!Request_Chat_Channel_List(true)) {
		Session.WOLReturnChoice = WOL_CHOICE_NONE;
		return WONLINE_BACK;
	}
	Leave_Channel(WOL_WAIT_CHANNEL_LEAVE, true);
	g_BuddyChannels.clear();

	while (true) {
		Load_Buddy_List_Art();
		SimpleWonlineDialogControl control;
		Reset_Wait_Events();
		HWND dialog = OwnerDraw::Begin_Dialog(IDD_WOL_BUDDY_LIST, Buddy_Dialog_Proc, (int)&control);
		OwnerDraw::Display_Dialog(dialog);
		while (!control.F2()) {
			DWORD index;
			while ((index = WaitForMultipleObjects(EV_COUNT, g_WaitEventHandles, FALSE, 100)) == WAIT_TIMEOUT && !control.F2()) {
				WOL_Wait_Callback();
			}
			ResetEvent(g_WaitEventHandles[index]);
			if (index == EV_ABORT) {
				Close_Wonline_Wait(WOL_WAIT_ALL);
				OwnerDraw::End_Dialog(dialog);
				Session.WOLReturnChoice = WOL_CHOICE_NONE;
				ODMessageBox(StringTable::LoadString("TXT_YOURE_DISCON", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6C7B), MB_OK, Wait_Callback_Thunk, false);
				Free_Buddy_List_Art();
				return WONLINE_BACK;
			}
			if (index == EV_ERROR) {
				Close_Wonline_Wait(WOL_WAIT_ALL);
				OwnerDraw::End_Dialog(dialog);
				Session.WOLReturnChoice = WOL_CHOICE_NONE;
				ODMessageBox(StringTable::LoadString("TXT_YOURE_DISCON", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6C84), MB_OK, Wait_Callback_Thunk, false);
				Free_Buddy_List_Art();
				return WONLINE_BACK;
			}
			Title_Screen_Restore(false);
		}
		OwnerDraw::End_Dialog(dialog);
		Free_Buddy_List_Art();

		switch (control.F3()) {
			case IDC_NEWCHAN:
				Reset_Wait_Events();
				if (!Host_Game()) {
					DebugString("Buddy List Host Create Game failed\n");
				} else {
					g_JoinLobbyNow = 0;
					do {
						DWORD index;
						do {
							index = WaitForMultipleObjects(EV_COUNT, g_WaitEventHandles, FALSE, 20);
							if (index == WAIT_TIMEOUT) {
								WOL_Wait_Callback();
							}
						} while (index == WAIT_TIMEOUT && !g_JoinLobbyNow);
						ResetEvent(g_WaitEventHandles[index]);
						if (index == EV_ABORT) {
							DebugString("EV_ABORT from Buddy List Host\n");
							g_JoinLobbyNow = 1;
						} else if (index == EV_EXIT) {
							DebugString("EV_EXIT from Buddy List Host\n");
							g_JoinLobbyNow = 1;
						} else if (index == EV_SKIRMISH) {
							DebugString("Skirmish from Buddy List\n");
							g_GameStartRequested = false;
							g_LastErrorMessage[0] = 0;
							g_PlayingNetGame = false;
							return WONLINE_SKIRMISH;
						} else if (index == EV_STARTGAME) {
							DebugString("Start Game from Buddy List Host\n");
							g_GameStartRequested = false;
							g_pChat->RequestChannelLeave();
							g_LastErrorMessage[0] = 0;
							g_PlayingNetGame = true;
							g_JoinLobbyNow = 0;
							return WONLINE_OK;
						}
					} while (!g_JoinLobbyNow);
					DebugString("Stop Buddy Host\n");
					g_JoinLobbyNow = 0;
				}
				Close_Wonline_Wait(WOL_WAIT_ALL);
				Reset_Wait_Events();
				if (g_LastErrorMessage[0]) {
					ODMessageBox(g_LastErrorMessage, MB_OK, Wait_Callback_Thunk, false);
				}
				while (WS_Destroy_Dialog(NULL, 0)) {
				}
				g_PlayingNetGame = false;
				break;

			case IDC_JOINLEAVE: {
				Channel chan;
				memset(&chan, 0, sizeof(chan));
				if (g_SelectedBuddy.length() > 0) {
					bool known = g_BuddyChannels.getValue(g_SelectedBuddy, chan);
					if (!known) {
						break;
					}
					WolEntryState state = WOL_ENTRY_STATE_NONE;
					if (!g_BuddyStatus.getValue(g_SelectedBuddy, state)) {
						break;
					}
					switch (state) {
						case WOL_ENTRY_STATE_LOBBY: {
							Channel other;
							memset(&other, 0, sizeof(other));
							Session.WOLReturnChoice = WOL_CHOICE_CUSTOM_MATCH;
							for (int j = 0; j < g_UserChannels.length(); j++) {
								g_UserChannels.get(other, j);
								if (stricmp((char *)other.name, (char *)chan.name) == 0) {
									Set_Lobby_Number(chan);
									g_HasJoinedLobby = 0;
									break;
								}
							}
							return WONLINE_BACK;
						}

						case WOL_ENTRY_STATE_GAME: {
							Wstring name((char *)chan.name);
							Channel other;
							bool found = Find_Channel(&name, &g_GameChannelList, &other);
							if (!found) {
								bool refreshed = Request_Game_Channel_List(0, true);
								if (!refreshed) {
									DebugString("Buddy List Guest Get Channel List failed\n");
									SetEvent(g_WaitEventHandles[EV_ERROR]);
								}
								found = refreshed ? Find_Channel(&name, &g_GameChannelList, &other) : false;
							}
							if (!found) {
								DebugString("Buddy List Guest Find Channel by name failed\n");
							} else if (!Join_Game_Channel(&other, Game::ObserverMode != 0)) {
								DebugString("Buddy List Guest Join_Game failed\n");
							} else {
								g_JoinLobbyNow = 0;
								int timeout = 500;
								while (true) {
									DWORD index;
									while ((index = WaitForMultipleObjects(EV_COUNT, g_WaitEventHandles, FALSE, 20)) == WAIT_TIMEOUT && !g_JoinLobbyNow) {
										WOL_Wait_Callback();
									}
									ResetEvent(g_WaitEventHandles[index]);
									if (index == EV_ABORT) {
										DebugString("EV_ABORT from Buddy List Guest\n");
										g_JoinLobbyNow = 1;
									}
									else if (index == EV_EXIT) {
										DebugString("EV_EXIT from Buddy List Guest\n");
										g_JoinLobbyNow = 1;
									}
									else if (index == EV_ERROR) {
										DebugString("EV_ERROR from Buddy List Guest\n");
										g_JoinLobbyNow = 1;
									}
									else if (index == EV_CHAN_JOIN_FAIL) {
										DebugString("EV_CHAN_JOIN_FAIL from Buddy List Guest\n");
										g_JoinLobbyNow = 1;
									}
									if (index == EV_STARTGAME) {
										DebugString("EV_STARTGAME from Buddy List Guest\n");
										g_GameStartRequested = false;
										g_pChat->RequestChannelLeave();
										g_LastErrorMessage[0] = 0;
										g_PlayingNetGame = true;
										g_JoinLobbyNow = 0;
										return WONLINE_OK;
									}
									if (timeout-- < 0) {
										DebugString("Timeout from Buddy List Guest\n");
										break;
									}
									if (g_JoinLobbyNow) {
										break;
									}
								}
								g_JoinLobbyNow = 0;
								DebugString("Exit from BuddyList Guest\n");
							}
							break;
						}
					}
				}
				break;
			}

			case IDC_CANCEL:
			case IDC_BACK:
				if (Session.WOLReturnChoice == WOL_CHOICE_CUSTOM_MATCH) {
					g_HasJoinedLobby = 0;
					return WONLINE_BACK;
				}
				return WONLINE_BACK;
		}
	}
}

// FUNCTION: GAMEMD 0x0079FC10
void __fastcall Set_Match_State(int state, int timeout, int result)
{
	g_MatchFailureReason = result;
	g_CurrentMatchmakingState = state;
	g_MatchStateTimeout = timeout;
	g_MatchStateTimestamp = time(NULL);
}

void Load_Quick_Match_Art(void);
void Free_Quick_Match_Art(void);
void Refresh_Buddy_Status(void);
void Queue_User_Pings(void);
bool Start_Match(void);
BOOL CALLBACK WOL_Match_Wait_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
BOOL CALLBACK WOL_Match_Found_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

// FUNCTION: GAMEMD 0x0079FC40
int Start_Quick_Match(void)
{
	if (Game::ObserverMode) {
		Game::ObserverMode = 0;
		Update_Observer_Buttons(NULL);
	}
	g_PlayingNetGame = false;
	Set_Match_State(MATCH_STATE_IDLE, -1, MATCH_FAILURE_NONE);
	Set_Chat_Auto_Reply(true, StringTable::LoadString("TXT_AWAY_QUICKMATCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6D63));
	g_GameStarted = GAME_START_NONE;
	Start_Network_Session();
	Set_Match_State(MATCH_STATE_JOIN_CHANNEL, 30, MATCH_FAILURE_NONE);
	g_UserChannels.clear();
	g_MatchOpponent.clear();
	if (!Request_Chat_Channel_List(true)) {
		Set_Chat_Auto_Reply(false, L"");
		return WONLINE_BACK;
	}
	if (g_UserChannels.length() == 0) {
		ODMessageBox(StringTable::LoadString("WOL:NoMatchingAgentFound", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6D8D), MB_OK, Wait_Callback_Thunk, false);
		Set_Chat_Auto_Reply(false, L"");
		return WONLINE_BACK;
	}

	Channel chan;
	memset(&chan, 0, sizeof(chan));
	char const * prefix = g_QuickCoopPrefix;
	if (Session.WOLWelcomeChoice != WOL_CHOICE_QUICK_COOP) {
		prefix = g_QuickMatchPrefix;
	}
	int i;
	for (i = 0; i < g_UserChannels.length(); i++) {
		g_UserChannels.get(chan, i);
		if (strnicmp((char *)chan.name, prefix, strlen(prefix)) == 0) {
			break;
		}
	}
	if (i >= g_UserChannels.length()) {
		ODMessageBox(StringTable::LoadString("WOL:MatchingServerUnavailable", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6DA5), MB_OK, Wait_Callback_Thunk, false);
		return WONLINE_BACK;
	}

	Load_Quick_Match_Art();
	HWND dialog = WS_Create_Dialog(ProgramInstance, IDD_WOL_MATCHING, MainWindow, WOL_Match_Wait_Dialog_Proc, FALSE);
	OwnerDraw::Show_Dialog(dialog, IDD_WOL_MATCHING);
	SendMessage(dialog, OD_SETTOP, 0, 1);
	ShowWindow(dialog, SW_SHOWNORMAL);
	Reset_Wait_Events();
	int result = WONLINE_BACK;
	Reset_Buddy_Lists();

	while (true) {
		if (g_CurrentMatchmakingState == MATCH_STATE_JOIN_CHANNEL) {
			long joined;
			{
				Wstring key(WOL_LOBBY_PASSWORD);
				joined = Request_Channel_Join(&chan, key, WideWstring(StringTable::LoadString("TXT_JOINLOB", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6DBF)));
			}
			if (joined != S_OK) {
				Set_Match_State(MATCH_STATE_FAILED, -1, MATCH_FAILURE_NO_AGENT);
				ODMessageBox(StringTable::LoadString("WOL:ChannelJoinFailure", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6DC2), MB_OK, Wait_Callback_Thunk, false);
				goto cleanup;
			}
			Set_Match_State(MATCH_STATE_IN_CHANNEL, 20, MATCH_FAILURE_NONE);
		}
		if (g_CurrentMatchmakingState == MATCH_STATE_IN_CHANNEL) {
			if (strcmp((char *)chan.name, (char *)g_CurrentChannel.name) == 0) {
				Request_Match();
			}
		}
		DWORD index;
		while ((index = WaitForMultipleObjects(EV_COUNT, g_WaitEventHandles, FALSE, 20)) == WAIT_TIMEOUT) {
			WOL_Wait_Callback();
		}
		Reset_Wait_Event_At(index);
		if (index == EV_ABORT || index == EV_EXIT) {
			goto cleanup;
		}
		if (index == EV_MATCH_FAILED) {
			Queue_User_Pings();
			Service_Pending_Player_Pings();
			continue;
		}
		if (index == EV_ERROR) {
			if (g_CurrentMatchmakingState == MATCH_STATE_FAILED) {
				Leave_Channel(WOL_WAIT_CHANNEL_LEAVE, false);
				switch (g_MatchFailureReason) {
					case MATCH_FAILURE_NO_AGENT:
						ODMessageBox(StringTable::LoadString("WOL:NoMatchingAgentFound", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6E0E), MB_OK, Wait_Callback_Thunk, false);
						break;
					case MATCH_FAILURE_TIMEOUT:
						ODMessageBox(StringTable::LoadString("WOL:MatchTimeout", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6E14), MB_OK, Wait_Callback_Thunk, false);
						break;
					default:
						ODMessageBox(StringTable::LoadString("WOL:MatchFailExit", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6E19), MB_OK, Wait_Callback_Thunk, false);
						break;
				}
cleanup:
				Set_Chat_Auto_Reply(false, L"");
				goto done;
			}
			continue;
		}
		if (index == EV_MATCH_START) {
			if (Start_Match() && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
				HWND match = OwnerDraw::Begin_Dialog(IDD_WOL_MATCH_FOUND, WOL_Match_Found_Dialog_Proc, 0);
				Set_Match_State(MATCH_STATE_WDT_FOUND, 180, MATCH_FAILURE_NONE);
				SendMessage(match, OD_SETTOP, 0, TRUE);
				ShowWindow(match, SW_SHOWNORMAL);
			}
			continue;
		}
		if (index == EV_STARTGAME) {
			break;
		}
	}

	PMessagePrintf(ColorSystem, StringTable::LoadString("WOL:MatchGameStarting", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6E33));
	g_GameStartRequested = false;
	result = WONLINE_OK;

done:
	WS_Destroy_Dialog(dialog, 0);
	Free_Quick_Match_Art();
	HWND match = WS_Find_Dialog(IDD_WOL_MATCH_FOUND);
	if (match) {
		WS_Destroy_Dialog(match, 0);
	}
	if (g_CurrentMatchmakingState != MATCH_STATE_FINISHED) {
		Set_Match_State(MATCH_STATE_IDLE, -1, MATCH_FAILURE_NONE);
	}
	Leave_Channel(WOL_WAIT_CHANNEL_LEAVE, true);
	if (MultiplayerMapPreview) {
		delete MultiplayerMapPreview;
		MultiplayerMapPreview = NULL;
	}
	return result;
}

// FUNCTION: GAMEMD 0x007A0430
void Queue_User_Pings(void)
{
	User user;
	memset(&user, 0, sizeof(user));
	DebugString("User list is %d long, adding to ping request queue\n", g_UserList.length());
	for (int i = 0; i < g_UserList.length(); i++) {
		g_UserList.get(user, i);
		if (user.flags & CHAT_USER_CHANNELOWNER) {
			DebugString("%s is channel operator, no ping request\n", user.name);
		} else if (stricmp((char *)user.name, g_NickName.get()) == 0) {
			DebugString("%s is local user, no ping request\n", user.name);
		} else {
			Wstring name((char *)user.name);
			DebugString("Adding %s to ping request queue\n", name.get());
			g_PingQueue.addTail(name);
		}
	}
}

int Get_Performance_Profile(void);
rc_ptr<WorldDominationTour::Campaign> * __cdecl WDT_Get_New_Campaign(void);
int g_MatchPingsReceived;

// FUNCTION: GAMEMD 0x007A0690
bool Request_Match(void)
{
	g_MatchOpponent.clear();
	HWND dialog = WS_Find_Dialog(IDD_WOL_MATCH_FOUND);
	if (dialog) {
		WS_Destroy_Dialog(dialog, 0);
	}
	g_GameStarted = GAME_START_NONE;
	Start_Network_Session();
	if (g_UserList.length() < 2) {
		Set_Match_State(MATCH_STATE_FAILED, -1, MATCH_FAILURE_NO_AGENT);
		return false;
	}
	g_PingQueue.clear();
	g_PingsPending.clear();
	g_MatchPingsReceived = 0;
	Queue_User_Pings();

	User user;
	memset(&user, 0, sizeof(user));
	int host_index = -1;
	DebugString("User list is %d long, adding to ping request queue\n", g_UserList.length());
	for (int i = 0; i < g_UserList.length(); i++) {
		g_UserList.get(user, i);
		if (user.flags & CHAT_USER_CHANNELOWNER) {
			host_index = i;
		}
	}
	if (host_index == -1) {
		Set_Match_State(MATCH_STATE_FAILED, -1, MATCH_FAILURE_NO_AGENT);
		return false;
	}

	User host;
	memset(&host, 0, sizeof(host));
	g_UserList.get(host, host_index);
	host.next = NULL;

	WOLOptionsClass options;
	rc_ptr<PlayerProfile> profile;
	if (options.IsStoreLoginAllowed()) {
		profile = Load_Profile(g_NickName);
	} else {
		profile = g_PlayerProfile;
	}
	int country = profile.Get()->Country;
	Wstring game("Match ");
	Wstring wdt;

	if (Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
		game = "MatchWDT ";
		rc_ptr<WorldDominationTour::Campaign> campaign = *WDT_Get_New_Campaign();
		if (campaign.Get() == NULL) {
			wdt = ", WDS=0";
		} else {
			switch (campaign.Get()->PlayerFaction) {
				case WDT_FACTION_ALLIED:
					wdt = ", WDS=0";
					if (country > COUNTRY_BRITAIN) {
						country = -1;
					}
					break;

				case WDT_FACTION_SOVIET:
					wdt = ", WDS=1";
					if (country >= COUNTRY_AMERICA && country <= COUNTRY_BRITAIN) {
						country = -1;
					}
					break;

				default:
					Set_Match_State(MATCH_STATE_FAILED, -1, MATCH_FAILURE_NONE);
					return false;
			}
		}
		wdt += ", WDT=";
		wdt += Wstring_FromInt(Session.WDTTerritory);
	}

	PMessagePrintf(ColorPriv, StringTable::LoadString("WOL:RequestingMatch", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6EEB));

	Wstring request(game);
	request += "COU=";
	request += Wstring_FromInt(country);
	request += ", COL=";
	request += Wstring_FromInt(profile.Get()->Color);
	request += ", MBR=";
	if (profile.Get()->MatchByRes) {
		request += "1";
	} else {
		request += "0";
	}

	Wstring nick(g_NickName);
	nick.toLower();
	if (g_UserLocales.contains(nick)) {
		int locale = LOC_UNKNOWN;
		g_UserLocales.getValue(nick, locale);
		request += ", LOC=";
		request += Wstring_FromInt(locale);
	}
	request += ", RAT=";
	request += Wstring_FromInt(Get_Performance_Profile());
	request += ", RES=";
	request += Wstring_FromInt(Options.ScreenWidth);

	NetNumType net;
	NetNodeType node;
	unsigned short port;
	Session.LocalAddress.Get_Address(net, node, &port);
	int address = *(int *)node;
	request += ", ADR=";
	request += Wstring_FromInt(address);
	request += ", NAT=";
	request += Wstring_FromInt((unsigned short)FirewallHelper.Detected);
	request += ", PRT=";
	request += Wstring_FromInt(Session.PortBase);
	request += wdt;

	g_pChat->RequestPrivateMessage(&host, request.get());
	Set_Match_State(MATCH_STATE_REQUESTED, 180, MATCH_FAILURE_NONE);
	Service_Pending_Player_Pings();
	return true;
}

// FUNCTION: GAMEMD 0x007A0D10
void Request_All_User_Pings(void)
{
	if (g_GameStarted == GAME_START_NONE) {
		User user;
		memset(&user, 0, sizeof(user));
		int count = g_UserList.length();
		int handle = 0;
		for (int i = 0; i < count; i++) {
			g_UserList.get(user, i);
			in_addr addr;
			addr.s_addr = user.ipaddr;
			DebugString("Requesting ping for %s at %s\n", user.name, inet_ntoa(addr));
			g_pNetUtil->RequestPing(inet_ntoa(addr), PING_TIMEOUT, &handle);
		}
	}
}

// FUNCTION: GAMEMD 0x007A0DD0
void __fastcall Clear_User_Ping(User * user)
{
	if (user) {
		for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
			if (Session.Slots[i] && strcmp(Wide_To_Narrow(Session.Slots[i]->Name), (char *)user->name) == 0) {
				HWND window = GameoptWindow();
				if (window) {
					Set_Player_Ping(window, i, -1);
				}
				return;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x007A0E50
void Store_Slot_Pings(void)
{
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		if (!Session.Slots[i] || !Is_Real_Player(Session.Slots[i])) {
			g_PlayerPings[i] = -1;
		}
		char const * name = Wide_To_Narrow(Session.Slots[i]->Name);
		Store_User_Ping(name, g_PlayerPings[i]);
	}
}

// FUNCTION: GAMEMD 0x007A0EA0
void __fastcall Store_User_Ping(char const * name, int ping)
{
	DebugString("Got ping from gameoptions.  name = %s, ping = %d\n", name, ping);
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		if (Session.Slots[i] && strcmp(Wide_To_Narrow(Session.Slots[i]->Name), name) == 0) {
			g_PlayerPings[i] = ping;
			HWND window = GameoptWindow();
			if (window) {
				if (ping < 0) {
					Set_Player_Ping(window, i, -1);
				} else if (ping < 300) {
					Set_Player_Ping(window, i, 0);
				} else if (ping < 500) {
					Set_Player_Ping(window, i, 1);
				} else {
					Set_Player_Ping(window, i, 2);
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x007A0F40
void Broadcast_User_Pings(void)
{
	int count = g_UserList.length();
	User user;
	memset(&user, 0, sizeof(user));
	char list[0x100];
	list[0] = 'P';
	list[1] = (char)(count + '0');
	list[2] = 0;
	if (g_GameStarted == GAME_START_NONE) {
		for (int i = 0; i < count; i++) {
			g_UserList.get(user, i);
			int ping;
			g_pNetUtil->GetAvgPing(user.ipaddr, &ping);
			char entry[0x80];
			sprintf(entry, ",%s,%d", user.name, ping);
			strcat(list, entry);
			Store_User_Ping((char *)user.name, ping);
		}
		DebugString("Sending pings for users: %s\n", list);
		SendPublicGameopts(list);
	}
}

// FUNCTION: GAMEMD 0x007A1060
void Service_Pending_Player_Pings(void)
{
	bool failed = false;
	User user;
	memset(&user, 0, sizeof(user));
	if (g_GameStarted == GAME_START_NONE) {
		DebugString("Requesting match pings, request list is %d long, pending list is %d long\n", g_PingQueue.length(), g_PingsPending.length());
		if (g_PingQueue.length() != 0) {
			unsigned long ip = user.ipaddr;
			while (g_PingQueue.length() != 0) {
				if (g_PingsPending.length() >= 10 || failed) {
					break;
				}
				{
					Wstring name;
					g_PingQueue.getHead(name);
					DebugString("Got %s from request list\n", name.get());
					int handle;
					int index;
					{
						Wstring key(name.get());
						index = Player_Name_To_Index(key);
					}
					if (index != -1) {
						g_UserList.get(user, index);
						ip = user.ipaddr;
						if (ip != 0) {
							DebugString("Pinging %s\n", name.get());
							in_addr addr;
							addr.s_addr = ip;
							if (g_pNetUtil->RequestPing(inet_ntoa(addr), PING_TIMEOUT, &handle) == 0 && handle >= 0) {
								g_PingsPending.addTail(name);
								g_PingQueue.removeHead(name);
								DebugString("Removing %s from request list\n", name.get());
							} else {
								failed = true;
							}
						} else {
							g_PingQueue.removeHead(name);
							DebugString("%s ipaddr is zero\n", name.get());
						}
					} else {
						if (g_PingQueue.getHead(name)) {
							g_PingQueue.remove(0);
						}
						DebugString("%s not found in info\n", name.get());
					}
				}
				if (g_PingQueue.length() == 0) {
					break;
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x007A1330
void Send_Pending_Ping_Report(void)
{
	int count = 0;
	User user;
	memset(&user, 0, sizeof(user));
	if (g_GameStarted == GAME_START_NONE) {
		Wstring pings("Pings ");
		DebugString("Sending ping list, pending list is %d long\n", g_PingsPending.length());
		if (g_PingsPending.length() != 0) {
			unsigned long ip = user.ipaddr;
			do {
				Wstring name;
				g_PingsPending.remove(name, g_PingsPending.length() - 1);
				DebugString("Removed %s from ping pending list\n", name.get());
				int index;
				{
					Wstring key(name.get());
					index = Player_Name_To_Index(key);
				}
				if (index == -1) {
					DebugString("%s not found in info\n", name.get());
				} else {
					g_UserList.get(user, index);
					ip = user.ipaddr;
					if (ip == 0) {
						DebugString("%s ipaddr is zero\n", name.get());
					} else {
						int ping = -1;
						g_pNetUtil->GetAvgPing(ip, &ping);
						if (ping != -1) {
							DebugString("%s avg ping is %d\n", name.get(), ping);
							pings += name + Wstring(",") + Wstring_FromInt(ping) + Wstring(";");
							count++;
						} else {
							DebugString("Error measuring %s/'s ping\n", name.get());
						}
					}
				}
			} while (g_PingsPending.length() != 0);
		}
		g_MatchPingsReceived = 0;
		if (count > 0) {
			User * host = Get_Channel_Host();
			if (host) {
				g_pChat->RequestPrivateMessage(host, pings.get());
				DebugString("Sending ping list : %s\n", pings.get());
			}
		}
	}
}

char g_MatchStartText[256];

static inline bool Match_Failed(char const * message)
{
	if (strnicmp(message, "Fail", 4) == 0) {
		PMessagePrintf(0x40FFFF, StringTable::LoadString("WOL:MatchFail", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6FFF));
		SetEvent(g_WaitEventHandles[EV_MATCH_FAILED]);
		return true;
	}
	if (strnicmp(message, "PingFail", 8) == 0) {
		PMessagePrintf(0x40FFFF, StringTable::LoadString("WOL:MatchFailPing", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7005));
		SetEvent(g_WaitEventHandles[EV_MATCH_FAILED]);
		return true;
	}
	if (strnicmp(message, "RankFail", 8) == 0) {
		PMessagePrintf(0x40FFFF, StringTable::LoadString("WOL:MatchFailRank", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x700B));
		SetEvent(g_WaitEventHandles[EV_MATCH_FAILED]);
		return true;
	}
	if (strnicmp(message, "WDTSideFail", 11) == 0) {
		PMessagePrintf(0x40FFFF, StringTable::LoadString("WOL:MatchFailWDTSide", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7011));
		SetEvent(g_WaitEventHandles[EV_MATCH_FAILED]);
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x007A16B0
void __fastcall Handle_Matchmaking_Command(char const * message, bool strict)
{
	if (strict && Match_Failed(message)) {
		return;
	}
	if (strnicmp(message, "Exit", 4) == 0) {
		PMessagePrintf(0x40FFFF, StringTable::LoadString("WOL:MatchFailExit", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7017));
		g_pChat->RequestChannelLeave();
		ODMessageBox(StringTable::LoadString("WOL:MatchFailExit", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x701A), MB_OK, Wait_Callback_Thunk, false);
		SetEvent(g_WaitEventHandles[EV_ABORT]);
		return;
	}
	if (strnicmp(message, "Working", 7) == 0) {
		if (g_CurrentMatchmakingState == MATCH_STATE_REQUESTED) {
			Set_Match_State(MATCH_STATE_SEARCHING, 0xB4, MATCH_FAILURE_NONE);
		}
		PMessagePrintf(ColorSystem, StringTable::LoadString("GUI:MatchingProgress2", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7026));
		return;
	}
	if (strnicmp(message, "Info ", 5) == 0) {
		PMessagePrintf(0xFF8080, Wide_Text(message + 5));
		return;
	}
	if (strnicmp(message, "Pool ", 5) == 0) {
		message += 5;
		PMessagePrintf(0xFF8080, StringTable::LoadString("WOL:MatchingPlayerPool", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7030), message);
		return;
	}
	if (strict && strnicmp(message, "Start ", 6) == 0) {
		message += 6;
		strncpy(g_MatchStartText, message, sizeof(g_MatchStartText) - 1);
		DebugString("%s\n", g_MatchStartText);
		SetEvent(g_WaitEventHandles[EV_MATCH_START]);
		return;
	}
	if (stricmp(message, "ack") == 0 || stricmp(message, "nack") == 0) {
		return;
	}
	if (strnicmp(message, "need ", 5) == 0) {
		DebugString("%s\n", message);
		return;
	}
	if (strict) {
		PMessagePrintf(0x40FFFF, StringTable::LoadString("WOL:MatchUnknownServerCommand", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7051));
	}
}

// FUNCTION: GAMEMD 0x007A19E0
void Report_Match_Player_Ping(void)
{
	PMessagePrintf(0xC0FFFF, StringTable::LoadString("WOL:MatchFoundWith", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7066), g_MatchOpponent.c_str());
	Wstring lower = ((Wstring const &)g_MatchOpponent).toLower();
	Ladder ladder;
	g_GeneralLadderDict.getValue(lower, ladder);
	int index;
	{
		Wstring key(g_MatchOpponent.get());
		index = Player_Name_To_Index(key);
	}
	if (index == -1) {
		PMessagePrintf(0xC0FFFF, StringTable::LoadString("WOL:MatchOpponentPingUnknown", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7073));
	} else {
		User user;
		memset(&user, 0, sizeof(user));
		g_UserList.get(user, index);
		if (user.ipaddr == 0) {
			PMessagePrintf(0xC0FFFF, StringTable::LoadString("WOL:MatchOpponentPingUnknown", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x707A));
		} else {
			int ping = -1;
			g_pNetUtil->GetAvgPing(user.ipaddr, &ping);
			if (ping != -1) {
				PMessagePrintf(0xC0FFFF, StringTable::LoadString("WOL:MatchOpponentPing", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7080), ping);
			} else {
				PMessagePrintf(0xC0FFFF, StringTable::LoadString("WOL:MatchOpponentPingUnknown", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7082));
			}
		}
	}
}

// FUNCTION: GAMEMD 0x007A1BB0
bool Start_Match(void)
{
	g_GameStarted = GAME_START_NONE;
	Start_Network_Session();
	char buffer[256];
	strncpy(buffer, g_MatchStartText, sizeof(buffer));
	strtok(buffer, ":");
	char * first = strtok(NULL, ",");
	strtok(NULL, ",");
	strtok(NULL, ",");
	strtok(NULL, ",");
	strtok(NULL, ",");
	strtok(NULL, ",");
	strtok(NULL, ",");
	strtok(NULL, ",");
	char * second = strtok(NULL, ",");
	if (first && second) {
		if (stricmp(first, g_NickName.get()) == 0 || stricmp(second, g_NickName.get()) == 0) {
			if (stricmp(first, g_NickName.get()) == 0) {
				g_MatchOpponent = second;
				Report_Match_Player_Ping();
				PMessagePrintf(ColorSystem, StringTable::LoadString("WOL:MatchCreatingGame", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70C3));
				g_GameStartRequested = false;
				Set_Match_State(MATCH_STATE_HOSTING, 30, MATCH_FAILURE_NONE);
				if (Host_Game()) {
					PMessagePrintf(ColorSystem, StringTable::LoadString("WOL:MatchWaitingForJoin", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70C7), second);
					return true;
				}
				PMessagePrintf(0x20C0FF, StringTable::LoadString("WOL:MatchErrorCreatingGame", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70CE));
				Set_Match_State(MATCH_STATE_JOIN_CHANNEL, 30, MATCH_FAILURE_NONE);
			} else {
				g_MatchOpponent = first;
				Report_Match_Player_Ping();
				Wstring game_name = Wstring(first) + Wstring("'s_game");
				PMessagePrintf(ColorSystem, StringTable::LoadString("WOL:MatchAttemptingToFindGame", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70D5), first);
				Set_Match_State(MATCH_STATE_JOINING_GAME, 30, MATCH_FAILURE_NONE);
				int attempts = 1;
				for (;;) {
					if (!Request_Game_Channel_List(0, false) || !Wait_For_Channel_List()) {
						PMessagePrintf(0x20C0FF, StringTable::LoadString("WOL:MatchGameChannelNotFound", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70D9), first);
						Set_Match_State(MATCH_STATE_IN_CHANNEL, 20, MATCH_FAILURE_NONE);
						return false;
					}
					Channel channel;
					memset(&channel, 0, sizeof(channel));
					for (int i = 0; i < g_GameChannelList.length(); i++) {
						g_GameChannelList.get(channel, i);
						if (stricmp((char *)channel.name, game_name.get()) == 0) {
							if (Join_Game_Channel(&channel, false)) {
								PMessagePrintf(ColorSystem, StringTable::LoadString("WOL:MatchJoinedGame", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70E3), first);
								Set_Match_State(MATCH_STATE_STARTING, 90, MATCH_FAILURE_NONE);
								return true;
							}
							PMessagePrintf(0x20C0FF, StringTable::LoadString("WOL:MatchErrorJoiningGame", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70EB));
							return false;
						}
					}
					WOL_Wait_Callback();
					Sleep(100);
					if (attempts++ >= 30) {
						PMessagePrintf(0x20C0FF, StringTable::LoadString("WOL:MatchGameChannelNotFound", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70F3), first);
						Set_Match_State(MATCH_STATE_JOIN_CHANNEL, 30, MATCH_FAILURE_NONE);
						break;
					}
				}
			}
		} else {
			PMessagePrintf(0x20C0FF, StringTable::LoadString("WOL:MatchBadParameters", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70B9));
			Set_Match_State(MATCH_STATE_IN_CHANNEL, 20, MATCH_FAILURE_NONE);
		}
	} else {
		PMessagePrintf(0x20C0FF, StringTable::LoadString("WOL:MatchBadParameters", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70AF));
		Set_Match_State(MATCH_STATE_IN_CHANNEL, 20, MATCH_FAILURE_NONE);
	}
	return false;
}

bool __fastcall Slots_Need_Confirm(HWND dialog, int count, bool allow_ai, bool allow_observers);
void Add_Chat_Dot(void);
bool WOL_Get_Add_Match_Buddies(void);

// FUNCTION: GAMEMD 0x007A2110
BOOL CALLBACK WOL_Match_Wait_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message) {
		case WM_DESTROY:
			KillTimer(window, 0);
			return FALSE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_CANCEL:
					if (g_CurrentMatchmakingState == MATCH_STATE_FINISHED) {
						WS_Destroy_Dialog(window, 0);
						return FALSE;
					}
					SetEvent(g_WaitEventHandles[EV_ABORT]);
					break;

				case 0x708:
					g_pChat->RequestPublicMessage("start 4439,0,0,10000,10,1,1,1,3,Match,1,0,MP18S3.MAP,Match:mshag,4,1,xyzkerble,7,4");
					return FALSE;

				case 0x709:
					g_pChat->RequestPublicMessage("start 4439,0,0,10000,10,1,1,1,3,Match,1,0,MP18S3.MAP,Match:xyzkerble,7,4,mshag,4,1,");
					return FALSE;
			}
			break;

		case WM_TIMER:
			if (wparam == 0) {
				Add_Chat_Dot();
				return FALSE;
			}
			break;

		case OD_SUBCLASSED:
			SetTimer(window, 0, 2000, NULL);
			return FALSE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x007A2230
void __fastcall Set_Player_Endpoint(char * name, char * ip, unsigned long second, unsigned long third)
{
	if (!name || !ip || !second || !third) {
		return;
	}
	char * third_text = (char *)third;
	char * second_text = (char *)second;
	unsigned long third_value;
	second = 0;
	third = 0;
	third_value = 0;
	sscanf(ip, "%X", &second);
	sscanf(second_text, "%X", &third);
	sscanf(third_text, "%X", &third_value);
	for (int i = 0; i < ARRAY_SIZE(Session.Slots); i++) {
		if (stricmp(name, Wide_To_Narrow(Session.Slots[i]->Name)) == 0) {
			unsigned long net = 0;
			unsigned char node[6];
			memset(node, 0, sizeof(node));
			*(unsigned long *)node = second;
			Session.PlayerLocalAddress[i].Set_Address((unsigned char *)&net, node, 0);
			Session.PlayerFirewall[i] = third;
			Session.PlayerPortBase[i] = third_value;
			return;
		}
	}
}

#include "cell.h"
#include "preview.h"

// FUNCTION: GAMEMD 0x007A2330
void __fastcall Apply_Endpoint_Map(char * options) {
	char buffer[256];
	strcpy(buffer, options);
	char * name = strtok(buffer, ":,");
	char * country_text = strtok(NULL, ",");
	int country = atol(country_text);
	char * color_text = strtok(NULL, ",");
	int color = atol(color_text);
	char * ip = strtok(NULL, ",");
	char * second = strtok(NULL, ",");
	char * third = strtok(NULL, ",");
	Set_Player_Endpoint(name, ip, (unsigned long)second, (unsigned long)third);
	Assign_House_And_Color(name, country, color, LOBBY_RANDOM, LOBBY_RANDOM);
	char * name2 = strtok(NULL, ",");
	char * country2_text = strtok(NULL, ",");
	int country2 = atol(country2_text);
	char * color2_text = strtok(NULL, ",");
	int color2 = atol(color2_text);
	char * ip2 = strtok(NULL, ",");
	char * second2 = strtok(NULL, ",");
	char * third2 = strtok(NULL, ",");
	Set_Player_Endpoint(name2, ip2, (unsigned long)second2, (unsigned long)third2);
	Assign_House_And_Color(name2, country2, color2, LOBBY_RANDOM, LOBBY_RANDOM);
	RandomMapGen.SeedData.NumPlayers = 4;
	strcpy(Session.ScenarioFileName, RANDOM_MAP_FILE_NAME);
	Session.Options.ScenarioIndex = -1;
	HWND dialog = WS_Find_Dialog(IDD_WOL_MATCH_FOUND);
	Do_Random_Map(dialog, Wait_Callback_Thunk);
	RandomMapGen.SeedData.Save(RANDOM_MAP_FILE_NAME);
	bool found = false;
	int index;
	for (index = 0; index < Session.Scenarios.Count(); index++) {
		if (Session.Scenarios[index]->Is_Random_Map()) {
			found = true;
			break;
		}
	}
	char * digest = CalcRandomMapDigest();
	if (!found) {
		MultiMission * map = new MultiMission(RANDOM_MAP_FILE_NAME, RandomMapGen.SeedData.MapDescription, digest, true, NULL, 2, 4);
		Session.Scenarios.Add(map);
	} else {
		Session.Scenarios[index]->Set_Digest(digest);
		Session.Scenarios[index]->Set_Description(RandomMapGen.SeedData.MapDescription);
	}
	delete digest;
	if (Set_Scenario_Info_From_Index(index) == true) {
		Session.Options.ScenarioIndex = index;
	}
}

// FUNCTION: GAMEMD 0x007A2600
BOOL CALLBACK WOL_Match_Found_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	BOOL rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	switch (message) {
		case WM_COMMAND:
			if (LOWORD(wparam) == IDC_CANCEL) {
				SetEvent(g_WaitEventHandles[EV_ABORT]);
				WS_Destroy_Dialog(window, IDC_CANCEL);
			}
			break;

		case WM_DESTROY:
			if (MultiplayerMapPreview) {
				delete MultiplayerMapPreview;
				MultiplayerMapPreview = NULL;
			}
			return FALSE;

		case WM_PAINT:
			{
				OwnerDraw::Draw_Dialog_Back(window);
				Slide_Pending_Dialog(window);
				if (MultiplayerMapPreview != NULL) {
					MultiplayerMapPreview->Blit_Preview(window);
				} else if (Session.Options.ScenarioIndex == -1 && RandomMapGen.MapPreview != NULL) {
					RandomMapGen.MapPreview->Blit_Preview(window);
				}
				if (Progress.Has_Dialog()) {
					Progress.Display_Progress();
				}
				ValidateRect(window, NULL);
			}
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case 0x5C0:
			return FALSE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x007A2730
void Wol_Send_Start_Reminder(void)
{
	if (g_pChat) {
		g_pChat->RequestPublicGameOptions("G");
	}
}

// FUNCTION: GAMEMD 0x007A2750
void Show_Joiner_Status(void)
{
	HWND dialog = WS_Top_Window();
	HWND list = GetDlgItem(dialog, IDC_ACCEPT);
	bool notHost;
	{
		Wstring empty((char *)NULL);
		notHost = GetPlayerAccepted(empty) != 1;
	}
	if (notHost) {
		SendMessage(list, OD_FLASHBUTTON, 0, TRUE);
		PMessagePrintf(-1, StringTable::LoadString("GUI:HostGameStartJoiner", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7212));
	}
}

// FUNCTION: GAMEMD 0x007A27D0
void Wol_Reset_Ready(void)
{
	HWND dialog = WS_Top_Window();
	HWND list = GetDlgItem(dialog, IDC_ACCEPT);
	SendMessage(list, OD_FLASHBUTTON, 0, FALSE);
}

// FUNCTION: GAMEMD 0x007A2800
bool __fastcall Lobby_Slots_Need_Confirm(int count, bool allow_ai, bool allow_observers)
{
	HWND dialog = WS_Find_Dialog(IDD_WOL_GAMEOPT);
	return Slots_Need_Confirm(dialog, count, allow_ai, allow_observers);
}

// FUNCTION: GAMEMD 0x007A2830
void __fastcall WOL_Kick_User(Wstring * name)
{
	User user;
	user.flags = 0;
	for (int i = 0; i < g_UserList.length(); i++) {
		g_UserList.get(user, i);
		if (stricmp(name->text(), (char *)user.name) == 0) {
			g_pChat->RequestUserKick(&user);
			return;
		}
	}
}

// FUNCTION: GAMEMD 0x007A28B0
void __fastcall Kick_Channel_User_Wide(wchar_t const * wide)
{
	if (wide) {
		User user;
		Wstring name = Wstring_Narrow(wide);
		user.flags = 0;
		for (int i = 0; i < g_UserList.length(); i++) {
			g_UserList.get(user, i);
			if (stricmp(name.text(), (char *)user.name) == 0) {
				g_pChat->RequestUserKick(&user);
				break;
			}
		}
	}
}

BOOL CALLBACK Buddy_Dialog(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

// FUNCTION: GAMEMD 0x007A2970
void Open_Buddy_Dialog(void)
{
	char busy = g_ConnectionLost;
	g_PlayingNetGame = false;
	if (!busy && WOL_Get_Add_Match_Buddies() && Is_Valid_New_Buddy(&g_MatchOpponent)) {
		SimpleWonlineDialogControl control;
		Run_Dialog_Control(IDD_WOL_ADD_BUDDY_QUERY, Buddy_Dialog, &control);
	}
}

void __fastcall WOL_Set_Add_Match_Buddies(bool value);

// FUNCTION: GAMEMD 0x007A29E0
BOOL CALLBACK Buddy_Dialog(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == WM_INITDIALOG && lparam) {
		SetWindowLong(window, DWL_USER, ((int *)lparam)[1]);
	}
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, DWL_USER);
	wchar_t buffer[128];
	switch (message) {
		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Draw_Dialog_Back(window);
			Slide_Pending_Dialog(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDOK:
					{
						bool checked = IsDlgButtonChecked(window, IDC_DO_NOT_ASK) == BST_CHECKED;
						WOL_Set_Add_Match_Buddies(!checked);
					}
					Add_Buddy(&g_MatchOpponent);
					control->F1(window, 1);
					return FALSE;

				case IDCANCEL:
					{
						bool checked = IsDlgButtonChecked(window, IDC_DO_NOT_ASK) == BST_CHECKED;
						WOL_Set_Add_Match_Buddies(!checked);
					}
					control->F1(window, 2);
					return FALSE;
			}
			break;

		case OD_SUBCLASSED:
			{
				swprintf(buffer, StringTable::LoadString("WOL:AddBuddyQuery", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x726B), g_MatchOpponent.get());
				HWND item = GetDlgItem(window, IDC_ADD_BUDDY_QUERY);
				SendMessage(item, OD_SETTEXTW, 0, (LPARAM)buffer);
			}
			return FALSE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x007AC500
// ATL::AtlModuleTerm

// TEMPLATE: GAMEMD 0x007AC670
// ??1?$CComPtr@UIConnectionPointContainer@@@ATL@@QAE@XZ

// TEMPLATE: GAMEMD 0x007AC680
// ??1?$CComPtr@UIConnectionPoint@@@ATL@@QAE@XZ

// TEMPLATE: GAMEMD 0x007AC690
// ?AddRef@?$CComObject@VCChatEventSink@@@ATL@@UAGKXZ

// TEMPLATE: GAMEMD 0x007AC6B0
// ?Release@?$CComObject@VCChatEventSink@@@ATL@@UAGKXZ

// TEMPLATE: GAMEMD 0x007AC700
// ?QueryInterface@?$CComObject@VCChatEventSink@@@ATL@@UAGJABU_GUID@@PAPAX@Z

// TEMPLATE: GAMEMD 0x007AC800
// ?AddRef@?$CComObject@VCNetUtilEventSink@@@ATL@@UAGKXZ

// TEMPLATE: GAMEMD 0x007AC820
// ?Release@?$CComObject@VCNetUtilEventSink@@@ATL@@UAGKXZ

// TEMPLATE: GAMEMD 0x007AC870
// ?QueryInterface@?$CComObject@VCNetUtilEventSink@@@ATL@@UAGJABU_GUID@@PAPAX@Z

// TEMPLATE: GAMEMD 0x007AC970
// ?Clear@?$DynamicVectorClass@PAUtConnInfoStruct@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x007AC9A0
// ?ID@?$DynamicVectorClass@PAUtConnInfoStruct@@@@UAEHPBQAUtConnInfoStruct@@@Z
// TEMPLATE: GAMEMD 0x007AC9C0
// ?GetItem@?$VectorClass@PAUtConnInfoStruct@@@@UBEPAUtConnInfoStruct@@H@Z
struct tConnInfoStruct;

// TEMPLATE: GAMEMD 0x007AD090
// ??8?$VectorClass@PAUtConnInfoStruct@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x007AD0D0
// ?Resize@?$VectorClass@PAUtConnInfoStruct@@@@UAE_NHPBQAUtConnInfoStruct@@@Z
// TEMPLATE: GAMEMD 0x007AD180
// ?Clear@?$VectorClass@PAUtConnInfoStruct@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x007AC9D0
// ?getPointer@?$ArrayList@UServer@@@@QBEDPAPAUServer@@H@Z

// TEMPLATE: GAMEMD 0x007ACA00
// ?add@?$ArrayList@UUser@@@@QAEDAAUUser@@H@Z

// TEMPLATE: GAMEMD 0x007ACB90
// ?get@?$ArrayList@UUser@@@@QBEDAAUUser@@H@Z

// TEMPLATE: GAMEMD 0x007ACBD0
// ?clear@?$ArrayList@I@@QAEXXZ

// TEMPLATE: GAMEMD 0x007ACBE0
// ?add@?$Dictionary@VWstring@@H@@QAEDAAVWstring@@AAH@Z

// TEMPLATE: GAMEMD 0x007ACD30
// ?clear@?$ArrayList@VWstring@@@@QAEXXZ

// TEMPLATE: GAMEMD 0x007ACD60
// ?remove@?$ArrayList@VWstring@@@@QAEDH@Z

// TEMPLATE: GAMEMD 0x007ACE30
// ?get@?$ArrayList@VWstring@@@@QBEDAAVWstring@@H@Z

// TEMPLATE: GAMEMD 0x007ACE60
// ?clear@?$Dictionary@VWstring@@W4WolEntryState@@@@QAEXXZ

// TEMPLATE: GAMEMD 0x007ACF70
// ?clear@?$Dictionary@VWstring@@UChannel@@@@QAEXXZ

// TEMPLATE: GAMEMD 0x007AD1B0
// ?ID@?$VectorClass@PAUtConnInfoStruct@@@@UAEHABQAUtConnInfoStruct@@@Z
// TEMPLATE: GAMEMD 0x007AD1F0
// ?ID@?$VectorClass@PAUtConnInfoStruct@@@@UAEHPBQAUtConnInfoStruct@@@Z
// TEMPLATE: GAMEMD 0x007AD210
// ?Resize@?$DynamicVectorClass@PAUtConnInfoStruct@@@@UAE_NHPBQAUtConnInfoStruct@@@Z
// TEMPLATE: GAMEMD 0x007AD2C0
// ?ID@?$DynamicVectorClass@PAUtConnInfoStruct@@@@UAEHABQAUtConnInfoStruct@@@Z
// SYNTHETIC: GAMEMD 0x007AD2F0
// ??_G?$DNode@VWstring@@ULadder@@@@QAEPAXI@Z
// SYNTHETIC: GAMEMD 0x007AD310
// ??_G?$DNode@VWstring@@H@@QAEPAXI@Z
// SYNTHETIC: GAMEMD 0x007AD330
// ??_GWstring@@QAEPAXI@Z
// SYNTHETIC: GAMEMD 0x007AD350
// ??_G?$DNode@VWstring@@UChannel@@@@QAEPAXI@Z
// SYNTHETIC: GAMEMD 0x007AD370
// ??_G?$VectorClass@PAUtConnInfoStruct@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x007AD3C0
// ??_G?$DynamicVectorClass@PAUtConnInfoStruct@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x007AD410
// ??0?$CComObject@VCDownloadEventSink@@@ATL@@QAE@PAX@Z

// TEMPLATE: GAMEMD 0x007AD620
// ?AddRef@?$CComObject@VCDownloadEventSink@@@ATL@@UAGKXZ

// TEMPLATE: GAMEMD 0x007AD640
// ?Release@?$CComObject@VCDownloadEventSink@@@ATL@@UAGKXZ

// TEMPLATE: GAMEMD 0x007AD690
// ?QueryInterface@?$CComObject@VCDownloadEventSink@@@ATL@@UAGJABU_GUID@@PAPAX@Z

// TEMPLATE: GAMEMD 0x007AD790
// ?add@?$ArrayList@UChannel@@@@QAEDAAUChannel@@H@Z

// TEMPLATE: GAMEMD 0x007AD930
// ?shrinkVector@?$ArrayList@UChannel@@@@AAEDXZ

// TEMPLATE: GAMEMD 0x007AD9D0
// ?growVector@?$ArrayList@UUser@@@@AAEDXZ

// TEMPLATE: GAMEMD 0x007ADA70
// ?shrinkVector@?$ArrayList@UUser@@@@AAEDXZ

// TEMPLATE: GAMEMD 0x007ADB00
// ?add@?$ArrayList@I@@QAEDAAIH@Z

// TEMPLATE: GAMEMD 0x007ADC60
// ?getPointer@?$Dictionary@VWstring@@ULadder@@@@QAEDAAVWstring@@PAPAULadder@@@Z

// TEMPLATE: GAMEMD 0x007ADCD0
// ?remove@?$Dictionary@VWstring@@ULadder@@@@QAEDAAVWstring@@AAULadder@@@Z

// TEMPLATE: GAMEMD 0x007ADF70
// ?shrink@?$Dictionary@VWstring@@ULadder@@@@AAEXXZ

// TEMPLATE: GAMEMD 0x007AE020
// ?expand@?$Dictionary@VWstring@@ULadder@@@@AAEXXZ

// TEMPLATE: GAMEMD 0x007AE0C0
// ?keyHash@?$Dictionary@VWstring@@ULadder@@@@AAEIAAVWstring@@@Z

// TEMPLATE: GAMEMD 0x007AE0E0
// ?expand@?$Dictionary@VWstring@@UHighscore@@@@AAEXXZ

// TEMPLATE: GAMEMD 0x007AE180
// ?getPointer@?$Dictionary@VWstring@@H@@QAEDAAVWstring@@PAPAH@Z

// TEMPLATE: GAMEMD 0x007AE1F0
// ?remove@?$Dictionary@VWstring@@H@@QAEDAAVWstring@@AAH@Z

// TEMPLATE: GAMEMD 0x007AE460
// ?shrink@?$Dictionary@VWstring@@H@@AAEXXZ

// TEMPLATE: GAMEMD 0x007AE510
// ?expand@?$Dictionary@VWstring@@H@@AAEXXZ

// TEMPLATE: GAMEMD 0x007AE5B0
// ?keyHash@?$Dictionary@VWstring@@H@@AAEIAAVWstring@@@Z

// TEMPLATE: GAMEMD 0x007AE5D0
// ?add@?$ArrayList@VWstring@@@@QAEDAAVWstring@@H@Z

// TEMPLATE: GAMEMD 0x007AE730
// ?shrinkVector@?$ArrayList@VWstring@@@@AAEDXZ

// TEMPLATE: GAMEMD 0x007AE7C0
// ?getPointer@?$Dictionary@VWstring@@W4WolEntryState@@@@QAEDAAVWstring@@PAPAW4WolEntryState@@@Z

// TEMPLATE: GAMEMD 0x007AE830
// ?shrink@?$Dictionary@VWstring@@W4WolEntryState@@@@AAEXXZ

// TEMPLATE: GAMEMD 0x007AE8E0
// ?getPointer@?$Dictionary@VWstring@@UChannel@@@@QAEDAAVWstring@@PAPAUChannel@@@Z

// TEMPLATE: GAMEMD 0x007AE950
// ?remove@?$Dictionary@VWstring@@UChannel@@@@QAEDAAVWstring@@AAUChannel@@@Z

// TEMPLATE: GAMEMD 0x007AEC00
// ?shrink@?$Dictionary@VWstring@@UChannel@@@@AAEXXZ

// TEMPLATE: GAMEMD 0x007AECB0
// ?keyHash@?$Dictionary@VWstring@@UChannel@@@@AAEIAAVWstring@@@Z

// TEMPLATE: GAMEMD 0x007AECD0
// ??0?$VectorClass@PAUtConnInfoStruct@@@@QAE@HPBQAUtConnInfoStruct@@@Z

// SYNTHETIC: GAMEMD 0x007AED20
// ??_G?$DNode@VWstring@@UHighscore@@@@QAEPAXI@Z

// TEMPLATE: GAMEMD 0x007AED40
// ?growVector@?$ArrayList@UServer@@@@AAEDXZ

// TEMPLATE: GAMEMD 0x007AEDD0
// ?remove@?$ArrayList@I@@QAEDH@Z

// TEMPLATE: GAMEMD 0x007AEE90
// ?get@?$ArrayList@I@@QBEDAAIH@Z

// TEMPLATE: GAMEMD 0x007AEEC0
// ?growVector@?$ArrayList@I@@AAEDXZ

// TEMPLATE: GAMEMD 0x007AEF50
// ?shrink@?$Dictionary@VWstring@@UHighscore@@@@AAEXXZ

// TEMPLATE: GAMEMD 0x007AF000
// ?growVector@?$ArrayList@VWstring@@@@AAEDXZ

// FUNCTION: GAMEMD 0x007AD440
inline HRESULT CDownloadEventSink::OnEnd(void)
{
	SendMessage(WS_Top_Window(), WOL_DOWNLOAD_COMPLETE, 0, 0);
	return S_OK;
}

// FUNCTION: GAMEMD 0x007AD460
inline HRESULT CDownloadEventSink::OnError(int error)
{
	SendMessage(WS_Top_Window(), WOL_DOWNLOAD_FAILED, 0, error);
	return S_OK;
}

// FUNCTION: GAMEMD 0x007AD480
inline HRESULT CDownloadEventSink::OnProgressUpdate(int bytesread, int totalsize, int timetaken, int timeleft)
{
	wchar_t buffer[200];

	buffer[0] = 0;
	SendDlgItemMessage(WS_Top_Window(), IDC_PROGRESS, PBM_SETPOS, bytesread * 100 / (unsigned)totalsize, 0);
	if (timeleft > 0) {
		swprintf(buffer, StringTable::LoadString("TXT_BYTES_W_TIME", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x142F), bytesread, totalsize, timeleft);
	} else {
		swprintf(buffer, StringTable::LoadString("TXT_BYTES_WO_TIME", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1434), bytesread, totalsize);
	}
	if (time(NULL) - prev_stat != 0) {
		HWND item = GetDlgItem(WS_Top_Window(), IDC_STATUS);
		SendMessage(item, OD_SETTEXTW, 0, (LPARAM)buffer);
		prev_stat = time(NULL);
	}
	return S_OK;
}

// FUNCTION: GAMEMD 0x007AD580
inline HRESULT CDownloadEventSink::OnStatusUpdate(int state)
{
	wchar_t buffer[200];

	buffer[0] = 0;
	switch (state) {
		case DOWNLOADSTATUS_CONNECTING:
			swprintf(buffer, StringTable::LoadString("TXT_CONNECTING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1447));
			break;

		case DOWNLOADSTATUS_FINDINGFILE:
			swprintf(buffer, StringTable::LoadString("TXT_FINDING_PATCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x144B));
			break;
	}
	HWND item = GetDlgItem(WS_Top_Window(), IDC_STATUS);
	SendMessage(item, OD_SETTEXTW, 0, (LPARAM)buffer);
	return S_OK;
}

// FUNCTION: GAMEMD 0x007AD610
inline HRESULT CDownloadEventSink::OnQueryResume(void)
{
	return S_OK;
}

char g_GameServerHost[128];

// Online session, lobby, channel and squad request state.
int g_LadderPos = 0;
int g_MatchStateTimeout = 0;
int g_LastChatListTime = 0;

char g_IgnoreNetStatus = false;
bool g_PlayingNetGame = false;
bool g_ConnectionLost = false;

unsigned int g_ActiveWaitFlags = 0;
int g_SuspendChatPump = 0;
int g_ChannelCount = 0;
int g_CurrentLobby = 0;
int g_JoinLobbyNow = 0;

int g_SquadInfoRequests = 0;
int g_RequestingOwnSquadInfo = 0;
int g_OwnSquadID = 0;
int g_LastIgnoredStatus = 0;

bool g_GameStartRequested = false;
long g_OnNewNickResult = 0;
int g_AgeCheckResult = 0;
long g_OnConnectionResult = 0;

int g_MaxPlayers = 0;
int g_RuleCRC = 0;
int g_ArtCRC = 0;
int g_AICRC = 0;

Dictionary<Wstring, Ladder> * g_ActiveLadder = NULL;

char g_WDTSoundsInited = 0;
int g_MatchFailureReason = MATCH_FAILURE_NONE;
int g_CommandLineRouterMode = ROUTER_MODE_UNKNOWN;
int ManglerServerCount = 0;
int CurrentManglerServer = 0;

unsigned char DAT_00B77E24[2] = { 0 };  // No code references this storage.

bool g_StartGameRunning = false;
bool g_StartGameReceived = false;
int g_GameStarted = GAME_START_NONE;
bool g_RecievingPreview = false;

char g_LastPagerName[16] = { 0 };
bool g_ChatAutoReplyEnabled = false;

int g_GameChannelListSortMode = GAMESORT_ALPHA;
int g_UserListSortMode = USERSORT_NAME;
int g_IsChannelCreator = 0;
int g_LanguageCode = 0;

DWORD g_dwChatAdvise = 0;
DWORD g_dwNetUtilAdvise = 0;
DWORD g_dwDownloadAdvise = 0;

int g_UserAge = 0;
int g_UserConsent = 0;

bool g_RememberAccount = false;

int prev_exinfo = 0;
int prev_ping = 0;

char g_GameListResetPending = 0;
char g_WOnlineInitialized = 0;

char g_LastSelectedGameName[17] = { 0 };
int g_FindPageLastControl = 0;
int g_NewNickTabCount = 0;
int WestwoodOnline_StartTime = 0;

int * g_OptionsData = NULL;
int WestwoodOnline_GameID = 0;
bool g_UpdatingLoginFields = false;

int icons_loaded = 0;
long prev_stat = 0;

char g_OwnSquadName[41];

int g_ShowAllChannels;

int WDT_TERRITORY_LOBBY_INDEXES[WOL_LOBBY_NUM];

int g_ConnectionStatus[MAX_PLAYERS];

char TCPStateNames[][32] = {
	"?",
	"CLOSED",
	"LISTENING",
	"SYN_SENT",
	"SEN_RECEIVED",
	"ESTABLISHED",
	"FIN_WAIT",
	"FIN_WAIT2",
	"CLOSE_WAIT",
	"LAST_ACK",
	"CLOSING",
	"TIME_WAIT",
	"DELETE_TCB",
};

// WOL storage that no code references.
unsigned char DAT_00B73818[4];
char DAT_00B73A28[128];
unsigned char DAT_00B73AC8[4];
unsigned char DAT_00B73AD4[12];
char DAT_00B73CF4[MAX_PATH];
unsigned char DAT_00B7616C[16];
unsigned char DAT_00B77AC4[12];
unsigned char DAT_00B77D78[8];
