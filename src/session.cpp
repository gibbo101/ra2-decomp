// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "ftimer.h"
#include "_timer.h"
#include "audattr.h"
#include "rect.h"
#include "geometry.h"
#include "_keyboar.h"
#include "session.h"
#include "_map.h"
#include "_rules.h"
#include "addon.h"
#include "ccini.h"
#include "conquer.h"
#include "data.h"
#include "dbgprint.h"
#include "firewall.h"
#include "globals.h"
#include "goptions.h"
#include "ipxmgr.h"
#include "language\language.h"
#include "msgloop.h"
#include "nullmgr.h"
#include "phone.h"
#include "progress.h"
#include "queue.h"
#include "rules.h"
#include "scenario.h"
#include "special.h"
#include "lobcolor.hh"
#include "wonline.h"
#include "stringtable.h"
#include "narrow.h"
#include "cctooltip.h"
#include "multiplayer.h"
#include "xstraw.h"
#include <ctime> // for station ID computation
#include <dos.h> // for station ID computation
#include <math.h>
#include "wolopt.h"
#include "skirslot.hh"

extern unsigned char const DAT_007F11A0[16] = {0};

MultiplayerGameMode * First_Game_Mode(void);
extern CCINIClass ConfigINI;
// One wide description per scenario slot.
wchar_t SessionClass::Descriptions[100][40];

char const * SessionClass::DialMethodCheck[ DIAL_METHODS ] = {
	"T",
	"P"
};

char const * SessionClass::CallWaitStringIDs[CALL_WAIT_STRINGS_NUM] = {
	"TXT_CWAIT_STAR70", "TXT_CWAIT_70NUM", "TXT_CWAIT_1170", "TXT_CUSTOM"
};

signed char PlayerColorToColorSchemeLUT[LOBBY_COLOR_COUNT] = {
	3, 11, 21, 29, 13, 25, 17, 15, 5,
};

int SavedGameSpeed = -1;
void __fastcall Char_To_Wide(wchar_t * dest, char const * source, int length);
char * __fastcall Wide_To_Narrow(wchar_t const * text);
void __cdecl DebugString(char const * format, ...);
void __fastcall Lock_Scenario_Input(void);
extern AudioAttribs * AudioGroupAttribs1;
extern CCToolTip * ToolTips;
void Leave_Game_Hook(void);
void Stop_Ingame_Movie(void);
void Audio_Stop_Events(void);
void Sound_Clear_Static(void);
void Speech_Reset(void);
void Aux_Stream_Stop(void);

void __fastcall WideToCharString(char * dest, wchar_t const * src, int count);

// SYNTHETIC: GAMEMD 0x00696D00 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00696D20 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00696D50 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x00696D70 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x00696D90 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x00696DB0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x00696DD0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00696DF0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00696E30 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00696E60 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x00696E90 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x00696EC0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x00696ED0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x00696EF0 SYMBOL
// _$E41

// FUNCTION: GAMEMD 0x00696F10
int NodeNameType::Get_Country(void)
{
	return (Slot.InitialCountry == LOBBY_RANDOM) ? LOBBY_RANDOM : Slot.Country;
}

// FUNCTION: GAMEMD 0x00696F20
int NodeNameType::Get_Color(void)
{
	return (Slot.InitialColor == LOBBY_RANDOM) ? LOBBY_RANDOM : Slot.ColorIdx;
}

// FUNCTION: GAMEMD 0x00696F30
int NodeNameType::Get_Color_Or_Random(void)
{
	if (Slot.InitialColor != LOBBY_RANDOM || Slot.ColorIdx != -1) {
		return Slot.ColorIdx;
	}
	return LOBBY_RANDOM;
}

// FUNCTION: GAMEMD 0x00696F50
int NodeNameType::Get_Start(void)
{
	if (Slot.InitialStart != LOBBY_RANDOM || Slot.Start != -1) {
		return Slot.Start;
	}
	return LOBBY_RANDOM;
}

// FUNCTION: GAMEMD 0x00696F70
int NodeNameType::Get_Team(void)
{
	if (Slot.InitialTeam != LOBBY_RANDOM || Slot.Team != -1) {
		return Slot.Team;
	}
	return LOBBY_RANDOM;
}

// FUNCTION: GAMEMD 0x00696F90
void NodeNameType::Set_Country(int value)
{
	if (value == LOBBY_RANDOM) {
		Slot.Country = 0;
		Slot.InitialCountry = value;
	} else {
		Slot.Country = value;
		Slot.InitialCountry = -1;
	}
}

// FUNCTION: GAMEMD 0x00696FC0
void NodeNameType::Set_Color(int value)
{
	if (value == LOBBY_RANDOM) {
		Slot.ColorIdx = -1;
		Slot.InitialColor = value;
	} else {
		Slot.ColorIdx = value;
		Slot.InitialColor = -1;
	}
}

// FUNCTION: GAMEMD 0x00696FF0
void NodeNameType::Set_Start(int value)
{
	if (value == LOBBY_RANDOM) {
		Slot.Start = -1;
		Slot.InitialStart = value;
	} else {
		Slot.Start = value;
		Slot.InitialStart = -1;
	}
}

// FUNCTION: GAMEMD 0x00697020
void NodeNameType::Set_Team(int value)
{
	if (value == LOBBY_RANDOM) {
		Slot.Team = -1;
		Slot.InitialTeam = value;
	} else {
		Slot.Team = value;
		Slot.InitialTeam = -1;
	}
}

// FUNCTION: GAMEMD 0x00697050
SessionOptionsClass::SessionOptionsClass(void)
{
	MPGameMode = 0;
	ScenIndex = 0;
	GameSpeed = 1;
	Credits = 10000;
	UnitCount = 10;
	ShortGame = true;
	SuperWeaponsAllowed = true;
	BuildOffAlly = true;
	MCVRepacks = true;
	CratesAppear = true;
	for (int i = 0; i < ARRAY_SIZE(SlotData); i++) {
		SlotData[i][0] = 0;
		SlotData[i][1] = 0;
		SlotData[i][2] = 0;
	}
}

// FUNCTION: GAMEMD 0x006970A0
SessionClass::SessionClass(void) :
	MPGameMode(NULL)
{
	Type = GAME_NORMAL;
	CommProtocol = DEFAULT_COMM_PROTOCOL;

	Options.ScenarioIndex = 0;
	Options.Bases = true;
	Options.Credits = 0;
	Options.BridgeDestruction = false;
	Options.Goodies = false;
	Options.Ghosts = false;
	Options.UnitCount = 0;
	Options.ShortGame = false;
	Options.SWAllowed = false;
	Options.BuildOffAlly = false;
	Options.GameSpeed = 0;
	Options.CrapEngineers = false;
	Options.AlliesAllowed = false;
	Options.HarvTruce = false;
	Options.CTF = false;
	Options.FogOfWar = false;
	Options.MCVRedeploy = false;
	Options.AIDifficulty = DIFF_NORMAL;

	UniqueID = 0;
	Handle[0] = 0;
	House = HOUSE_FIRST;
	idxSide2 = -1;
	PrefColor = 2;
	ColorIdx = -1;
	Side = House;
	Side2 = idxSide2;
	Color = PrefColor;
	Color2 = ColorIdx;

	WOLTaunts = true;
	LANTaunts = true;
	WOLScrollText = true;
	LANScrollText = true;

	for (int p = 0; p < MAX_PLAYERS; p++) {
		PlayerPorts[p] = 0;
	}
	IsExitQueued = false;
	PortProbeDue = false;
	RouterProbePort = 0;
	RouterProbePort2 = 0;
	PortBase = 1250;
	ForcePortBase = 0;
	RotatePortBase = true;
	SendDelay = false;
	PortNumberOverride = 0;
	memset(ManglerServerNames, 0, sizeof(ManglerServerNames));
	memset(ManglerServerPorts, 0, sizeof(ManglerServerPorts));

	MultiplayerObserver = FALSE;
	Unknown_304 = 0;
	LastNicknameSlot = -1;
	WOLLimitResolution = false;
	ViaPacketRouter = false;
	MasterPlayerID = -1;
	memset(MasterPlayerName, 0, sizeof(MasterPlayerName));
	SlowestResponse = 0;
	UsePacketRouter = true;
	FallbackHost = -1;
	IsChangingMaster = false;
	RouterResponseTime = 20;
	MasterChangeFrame = 0;
	ExitEventFrame = 0;
	ExitEventPlayer = -1;
	PacketRouterPort = 0;

	SquadAlliances = false;
	SawGameCompletion = false;
	OutOfSync = false;
	MaxPlayers = MAX_PLAYERS;
	NumPlayers = 0;
	FrameSendRate = DEFAULT_FRAME_SEND_RATE;
	MaxAhead = FrameSendRate * 3;
	MaxMaxAhead = MaxAhead;
	memset(ConnectionStats, 0, sizeof(ConnectionStats));
	PrecalcMaxAhead = 0;
	PrecalcDesiredFrameRate = 0;
	EnableMultiplayerDebug = false;
	DrawMPDebugStats = false;
	LoadGame = 0;
	EmergencySave = 0;
	LastMessage[0] = 0;
	WWChat = 0;

	RecordFile.Set_Name("RECORD.BIN");
	Record = 0;
	Play = 0;
	Attract = 0;

	IsBridge = 0;
	NetStealth = false;
	NetProtect = true;
	NetOpen = false;
	GameName[0] = 0;
	GProductID = 0;
	Suspended = 0;
	LatencyFudge = 1;
	MetaSize = MAX_IPX_PACKET_SIZE;

	memset(KickVoteCount, 0, sizeof(KickVoteCount));
	memset(KickVoteWho, -1, sizeof(KickVoteWho));

	ModemService = true;
	CurPhoneIdx = 0;
	SerialDefaults.Port = 0x2f8;
	SerialDefaults.IRQ = 3;
	SerialDefaults.Baud = 9600;
	SerialDefaults.DialMethod = DIAL_TOUCH_TONE;
	SerialDefaults.InitStringIndex = -1;
	SerialDefaults.CallWaitStringIndex = 0;
	strcpy(SerialDefaults.CallWaitString, "");
	ModemType = MODEM_NULL_HOST;

	TrapFrame = 0x7fffffff;
	TrapObjType = RTTI_NONE;
	TrapObject.Ptr.All = NULL;
	TrapCoord = COORD_NONE;
	TrapTarget.Invalidate();
	TrapCell = NULL;
	TrapCheckHeap = 0;
	TrapPrintCRC = 0;

	IsStartReminded = false;
	Options.AIPlayers = 0;
	for (int i = 0; i < ARRAY_SIZE(Options.AISlots.Countries); i++) {
		Options.AISlots.Countries[i] = -1;
		Options.AISlots.Colors[i] = -1;
	}
	WOLWelcomeChoice = WOL_CHOICE_NONE;
	WOLReturnChoice = WOL_CHOICE_NONE;
	ScenarioFileName[0] = 0;
	ScenarioFileLength = 0;
	ScenarioIsOfficial = false;
	ScenarioMaxPlayers = 0;
}

// FUNCTION: GAMEMD 0x006977C0
void SessionClass::Load_Call_Wait_Strings(void)
{
	for (int i = 0; i < CALL_WAIT_STRINGS_NUM; i++) {
		CallWaitStrings.Add(wcsdup(StringTable::LoadString(CallWaitStringIDs[i], NULL, "D:\\ra2mdpost\\Session.CPP", 593)));
	}
}

// FUNCTION: GAMEMD 0x00697840
SessionClass::~SessionClass(void)
{
	while (InitStrings.Count()) {
		delete[] InitStrings[0];
		InitStrings.Delete_Index(0);
	}

	while (CallWaitStrings.Count()) {
		free((void *)CallWaitStrings[0]);
		CallWaitStrings.Delete_Index(0);
	}
}

// FUNCTION: GAMEMD 0x00697AD0
void SessionClass::One_Time(void)
{
	Read_Scenario_Descriptions();

	UniqueID = Compute_Unique_ID();
	DebugString("Session one time init. UniqueID is %08x\n", UniqueID);
}

// FUNCTION: GAMEMD 0x00697B60
void SessionClass::Init(void)
{
}

#include "ownertalk.h"

// FUNCTION: GAMEMD 0x00697B70
int SessionClass::Create_Connections(void)
{
	int i;
	NetNumType net;
	NetNodeType node;

	DebugString("Entering Create_Connections\n");

	if (Session.Type != GAME_IPX && Session.Type != GAME_INTERNET) {
		return(0);
	}

	for (i = 0; i < Players.Count(); i++) {
		DebugString("Player %d, Name: %s, ID %d\n", i, Players[i]->Name, Players[i]->Player.ID);

		if (!wcsicmp(Players[i]->Name, Houses[Players[i]->Player.ID]->UIName)) {
			if (wcsicmp(Players[i]->Name, MasterPlayerName) == 0) {
				MasterPlayerID = Players[i]->Player.ID;
				Session.Players[i]->Address.Get_Address(net, node);
				Session.PacketRouterAddress.Set_Address(net, node, 0);
				Ipx.Set_Lobby_Address(&Session.PacketRouterAddress);
			}

			Houses[Players[i]->Player.ID]->SquadID = Players[i]->Player.SquadID;

			Session.Players[i]->Address.Get_Address(net, node);

			unsigned int ip = 0;
			for (int k = 0; k < 4; k++) {
				ip <<= 8;
				ip |= node[k];
			}

			DebugString("House[%d] IP = %X  Clan=%d\n", Players[i]->Player.ID, ip, Players[i]->Player.SquadID);

			Houses[Players[i]->Player.ID]->IPAddress = ip;
			Houses[Players[i]->Player.ID]->LostConnection = false;

			if (i > 0) {
				Ipx.Create_Connection((int)Players[i]->Player.ID, Players[i]->Name, &(Players[i]->Address));
				Players[i]->Player.ProcessTime = -1;
			}
		} else {
			return(0);
		}
	}

	for (i = 0; i < ARRAY_SIZE(Session.LastPortProbeTime); i++) {
		Session.LastPortProbeTime[i] = TickCount;
	}

	if (Type == GAME_INTERNET && UsePacketRouter) {
		NetNumType zero_net;
		NetNodeType zero_node;
		zero_net[0] = 0;
		zero_net[1] = 0;
		zero_net[2] = 0;
		zero_net[3] = 0;
		zero_node[0] = 0;
		zero_node[1] = 0;
		zero_node[2] = 0;
		zero_node[3] = 0;
		zero_node[4] = 0;
		zero_node[5] = 0;
		Session.PacketRouterAddressTranslate.Set_Address(zero_net, zero_node, 0);
		ViaPacketRouter = true;
		SlowestResponse = 0;
		RouterResponseTime = 20;
		FallbackHost = -1;
		Ipx.Create_Multicast_Connection();
		OwnerTalk.Build_Connection_List();
		if (Session.Am_I_Master(NULL)) {
			bool r = OwnerTalk.Start_Router(NULL);
			if (r) r = OwnerTalk.Send_Player_List();
			if (!r) {
				Session.ViaPacketRouter = false;
			}
		}
	} else {
		Session.ViaPacketRouter = false;
	}

	DebugString("Session.ViaPacketRouter = %s\n", Session.ViaPacketRouter ? "true" : "false");
	DebugString("Leaving Create_Connections\n");
	return(1);
}

// FUNCTION: GAMEMD 0x00697E70
bool SessionClass::Am_I_Master(HouseClass * who)
{
	int i;
	HouseClass * hptr;

	if (who == NULL) {
		who = PlayerPtr;
	}

	if (Session.Type == GAME_INTERNET && who) {
		if (MasterPlayerID != -1) {
			return(who->HeapID == MasterPlayerID);
		}

		if (wcsicmp(who->UIName, MasterPlayerName) == 0) {
			return(true);
		}
	}

	for (i = 0; i < Houses.Count(); i++) {
		hptr = Houses[i];
		if (hptr->IsHuman && !hptr->IsDefeated) {
			if (who == hptr) {
				return(true);
			} else {
				return(false);
			}
		}
	}

	return(false);
}

// FUNCTION: GAMEMD 0x00697F10
void SessionOptionsClass::Read(CCINIClass & ini, char const * section, int default_slot, int default_first_slot)
{
	char entry[16];

	ini.Reset();
	int mode = First_Game_Mode()->MPModeIndex;
	MPGameMode = ini.Get_Int(section, "GameMode", mode);
	ScenIndex = ini.Get_Int(section, "ScenIndex", 0);
	GameSpeed = ini.Get_Int(section, "GameSpeed", Rule->GameSpeed);
	Credits = ini.Get_Int(section, "Credits", Rule->MPMoney);
	UnitCount = ini.Get_Int(section, "UnitCount", Rule->MPUnitCount);
	ShortGame = ini.Get_Bool(section, "ShortGame", Rule->ShortGame);
	SuperWeaponsAllowed = ini.Get_Bool(section, "SuperWeaponsAllowed", Rule->SuperWeaponsAllowed);
	BuildOffAlly = ini.Get_Bool(section, "BuildOffAlly", Rule->BuildOffAlly);
	MCVRepacks = ini.Get_Bool(section, "MCVRepacks", Rule->MCVRedeploys);
	CratesAppear = ini.Get_Bool(section, "CratesAppear", Rule->IsMPCrates);

	for (int i = 1; i < ARRAY_SIZE(SlotData); i++) {
		sprintf(entry, "Slot%02d", i);
		int first = (i == 1) ? default_first_slot : default_slot;
		int second = LOBBY_RANDOM;
		int third = LOBBY_RANDOM;
		ini.Get_Int3(section, entry, &first, &second, &third);
		SlotData[i][0] = first;
		SlotData[i][1] = second;
		SlotData[i][2] = third;
	}
}

#include "_rand.h"
int ScenarioInputUnlockFrame = 0;
bool SessionPortSettingsRead;

// FUNCTION: GAMEMD 0x006980C0
void SessionClass::Read_MultiPlayer_Settings(void)
{
	char * tokenptr;
	PhoneEntryClass * phone;
	char * entry;
	char buf[0x400];
	int i;

	Rule->Do_HouseTypes(*RuleINI);

	for (i = 0; i < InitStrings.Count(); i++) {
		delete[] InitStrings[i];
	}
	InitStrings.Clear();

	for (i = 0; i < PhoneBook.Count(); i++) {
		delete PhoneBook[i];
	}
	PhoneBook.Clear();

	CCFileClass file("RA2MD.INI");

	if (!SessionPortSettingsRead) {
		PortBase = ConfigINI.Get_Int("MultiPlayer", "PortBase", 0x4E2);
		ForcePortBase = ConfigINI.Get_Int("MultiPlayer", "ForcePortBase", 0);
		FirewallHelper.Port =
			ConfigINI.Get_Int("MultiPlayer", "PortPool", NonCriticalRandomNumber(0, 0x8000) + 0x1000);
		SessionPortSettingsRead = true;
		FirewallHelper.Read_Settings();
	}
	Session.SendDelay = ConfigINI.Get_Bool("MultiPlayer", "SendDelay", false);
	Session.PortNumberOverride = ConfigINI.Get_Int("MultiPlayer", "PortNumberOverride", 0);

	buf[0] = 0;
	CurPhoneIdx = ConfigINI.Get_Int("MultiPlayer", "PhoneIndex", -1);
	TrapCheckHeap = ConfigINI.Get_Int("MultiPlayer", "CheckHeap", 0);
	WOLLimitResolution = ConfigINI.Get_Bool("MultiPlayer", "WOLLimitResolution", WOLLimitResolution);
	LastNicknameSlot = ConfigINI.Get_Int("MultiPlayer", "LastNickSlot", -1);

	wchar_t handle[MPLAYER_NAME_MAX];
	ConfigINI.Get_UnicodeString(
		"MultiPlayer", "Handle",
		StringTable::LoadString("TXT_NONAME", NULL, "D:\\ra2mdpost\\Session.CPP", 0x4ee), handle, ARRAY_SIZE(handle));
	::WideToCharString(Handle, handle, -1);

	Color = ConfigINI.Get_Int("MultiPlayer", "Color", Color);
	Color2 = ConfigINI.Get_Int("MultiPlayer", "ColorEx", Color2);
	Side = ConfigINI.Get_HousesType("MultiPlayer", "Side", (HousesType)Side);
	Side2 = ConfigINI.Get_Int("MultiPlayer", "SideEx", Side2);
	WOLTaunts = ConfigINI.Get_Bool("MultiPlayer", "WOLTaunts", WOLTaunts);
	LANTaunts = ConfigINI.Get_Bool("MultiPlayer", "LANTaunts", LANTaunts);
	WOLScrollText = ConfigINI.Get_Bool("MultiPlayer", "WOLScrollText", WOLScrollText);
	LANScrollText = ConfigINI.Get_Bool("MultiPlayer", "LANScrollText", LANScrollText);

	House = Side;
	if (House == LOBBY_RANDOM) {
		House = HOUSE_FIRST;
	}
	idxSide2 = Side2;

	MPGameMode = MultiplayerGameMode::Get(ConfigINI.Get_Int("MultiPlayer", "GameMode", 1));
	if (!MPGameMode) {
		MPGameMode = First_Game_Mode();
	}
	Skirmish.Read(ConfigINI, "Skirmish", SKIRMISH_SLOT_EMPTY, SKIRMISH_SLOT_EASY_AI);
	LAN.Read(ConfigINI, "LAN", 2, 2);
	WOL.Read(ConfigINI, "WonlinePref", 2, 2);

	ConfigINI.Get_String("SerialDefaults", "ModemName", buf, SerialDefaults.ModemName, MODEM_NAME_MAX);
	if (strcmp(SerialDefaults.ModemName, buf) == 0) {
		SerialDefaults.ModemName[0] = 0;
	}
	SerialDefaults.Port = ConfigINI.Get_Int("SerialDefaults", "Port", 0);
	SerialDefaults.IRQ = ConfigINI.Get_Int("SerialDefaults", "IRQ", -1);
	SerialDefaults.Baud = ConfigINI.Get_Int("SerialDefaults", "Baud", -1);
	SerialDefaults.Compression = ConfigINI.Get_Int("SerialDefaults", "Compression", 0);
	SerialDefaults.ErrorCorrection = ConfigINI.Get_Int("SerialDefaults", "ErrorCorrection", 0);

	ConfigINI.Get_String("SerialDefaults", "DialMethod", "T", buf, 2);
	for (i = 0; i < DIAL_METHODS; i++) {
		if (!_stricmp(buf, DialMethodCheck[i])) {
			SerialDefaults.DialMethod = (DialMethodType)i;
			break;
		}
	}
	if (i == DIAL_METHODS) {
		SerialDefaults.DialMethod = DIAL_TOUCH_TONE;
	}

	SerialDefaults.InitStringIndex = ConfigINI.Get_Int("SerialDefaults", "InitStringIndex", -1);
	SerialDefaults.CallWaitStringIndex = ConfigINI.Get_Int("SerialDefaults", "CallWaitStringIndex", CALL_WAIT_CUSTOM);
	ConfigINI.Get_String("SerialDefaults", "CallWaitString", "", SerialDefaults.CallWaitString, CWAITSTRBUF_MAX);

	if (SerialDefaults.IRQ == 0 || SerialDefaults.Baud == 0) {
		SerialDefaults.Port = 0;
		SerialDefaults.IRQ = -1;
		SerialDefaults.Baud = -1;
	}

	int initcount = ConfigINI.Entry_Count("InitStrings");
	int index;
	for (index = 0; index < initcount; index++) {
		entry = new char[INITSTRBUF_MAX];
		if (entry) {
			entry[0] = 0;
			ConfigINI.Get_String("InitStrings", ConfigINI.Get_Entry("InitStrings", index), NULL, entry,
									INITSTRBUF_MAX);
			_strupr(entry);
			InitStrings.Add(entry);
		}
	}
	SerialDefaults.InitStringIndex = initcount ? 0 : -1;

	int phonecount = ConfigINI.Entry_Count("PhoneBook");
	for (index = 0; index < phonecount; index++) {
		phone = new PhoneEntryClass;
		ConfigINI.Get_String("PhoneBook", ConfigINI.Get_Entry("PhoneBook", index), NULL, buf, sizeof(buf));

		tokenptr = strtok(buf, "|");
		if (tokenptr) {
			Char_To_Wide(phone->Name, tokenptr, -1);
			wcsupr(phone->Name);
		} else {
			phone->Name[0] = 0;
		}

		tokenptr = strtok(NULL, "|");
		if (tokenptr) {
			strcpy(phone->Number, tokenptr);
			_strupr(phone->Number);
		} else {
			phone->Number[0] = 0;
		}

		tokenptr = strtok(NULL, "|");
		if (tokenptr) {
			sscanf(tokenptr, "%x", &phone->Settings.Port);
		} else {
			phone->Settings.Port = 0;
		}

		tokenptr = strtok(NULL, "|");
		if (tokenptr) {
			phone->Settings.IRQ = atoi(tokenptr);
		} else {
			phone->Settings.IRQ = -1;
		}

		tokenptr = strtok(NULL, "|");
		if (tokenptr) {
			phone->Settings.Baud = atoi(tokenptr);
		} else {
			phone->Settings.Baud = -1;
		}

		tokenptr = strtok(NULL, "|");
		if (tokenptr) {
			phone->Settings.Compression = atoi(tokenptr);
		} else {
			phone->Settings.Compression = -1;
		}

		tokenptr = strtok(NULL, "|");
		if (tokenptr) {
			phone->Settings.ErrorCorrection = atoi(tokenptr);
		} else {
			phone->Settings.ErrorCorrection = 0;
		}

		tokenptr = strtok(NULL, "|");
		if (tokenptr) {
			strcpy(buf, tokenptr);
			for (i = 0; i < DIAL_METHODS; i++) {
				if (!_stricmp(buf, DialMethodCheck[i])) {
					phone->Settings.DialMethod = (DialMethodType)i;
					break;
				}
			}
			if (i == DIAL_METHODS) {
				phone->Settings.DialMethod = DIAL_TOUCH_TONE;
			}
		} else {
			phone->Settings.DialMethod = DIAL_TOUCH_TONE;
		}

		tokenptr = strtok(NULL, "|");
		if (tokenptr) {
			phone->Settings.InitStringIndex = atoi(tokenptr);
		} else {
			phone->Settings.InitStringIndex = -1;
		}

		tokenptr = strtok(NULL, "|");
		if (tokenptr) {
			phone->Settings.CallWaitStringIndex = atoi(tokenptr);
		} else {
			phone->Settings.CallWaitStringIndex = CALL_WAIT_CUSTOM;
		}

		tokenptr = strtok(NULL, "|");
		if (tokenptr) {
			strcpy(phone->Settings.CallWaitString, tokenptr);
		} else {
			phone->Settings.CallWaitString[0] = 0;
		}

		PhoneBook.Add(phone);
	}

	if (Session.Play) {
		TrapFrame = ConfigINI.Get_Int("SyncBug", "Frame", INT_MAX);
		ConfigINI.Get_String("SyncBug", "Type", "NONE", buf, 0x50);
		if (!_stricmp(buf, "AIRCRAFT")) {
			TrapObjType = RTTI_AIRCRAFT;
		} else if (!_stricmp(buf, "ANIM")) {
			TrapObjType = RTTI_ANIM;
		} else if (!_stricmp(buf, "BUILDING")) {
			TrapObjType = RTTI_BUILDING;
		} else if (!_stricmp(buf, "BULLET")) {
			TrapObjType = RTTI_BULLET;
		} else if (!_stricmp(buf, "INFANTRY")) {
			TrapObjType = RTTI_INFANTRY;
		} else if (!_stricmp(buf, "UNIT")) {
			TrapObjType = RTTI_UNIT;
		} else {
			TrapObjType = RTTI_NONE;
		}

		ConfigINI.Get_String("SyncBug", "Coord", "0", buf, 0x50);
		int x;
		int y;
		int z;
		sscanf(buf, "%d,%d,%d", &x, &y, &z);
		int target = ConfigINI.Get_Int("SyncBug", "Target", -1);
		TrapTarget.Decode(target);

		ConfigINI.Get_String("SyncBug", "Cell", "0,0", buf, 0x50);
		sscanf(buf, "%d,%d", &x, &y);
		Cell cell(x, y);
		if (cell != CELL_NONE) {
			TrapCell = &Map[cell];
		}

		TrapPrintCRC = ConfigINI.Get_Int("SyncBug", "PrintCRC", INT_MAX);
	}
}

// FUNCTION: GAMEMD 0x00698CB0
bool SessionClass::Log_To_File(FILE * out)
{
	int i;
	int j;
	NetNumType net;
	NetNodeType node;

	if (Session.Options.ScenarioIndex < 0) {
		fprintf(out, "BOGUS scenario index!?!\n");
		Session.Options.ScenarioIndex = 0;
	}

	fprintf(out, "Scenario = %s\n", Session.Scenarios[Session.Options.ScenarioIndex]->Description());
	fprintf(out, "Handle = %s\n", Handle);

	for (i = 0; i < NumPlayers; i++) {
		Session.Players[i]->Address.Get_Address(net, node);
		fprintf(out, "Player Addr[%d] = ", i);
		for (j = 0; j < sizeof(NetNumType); j++) {
			fprintf(out, "%02X", net[j]);
		}
		fprintf(out, ":");
		for (j = 0; j < sizeof(NetNodeType); j++) {
			fprintf(out, "%02X", node[j]);
		}
		fprintf(out, "\n");
	}
	fprintf(out, "\n");

	Session.HostAddress.Get_Address(net, node);
	fprintf(out, "Address = ");
	for (i = 0; i < sizeof(NetNumType); i++) {
		fprintf(out, "%02X", net[i]);
	}

	fprintf(out, ":");
	for (i = 0; i < sizeof(NetNodeType); i++) {
		fprintf(out, "%02X", node[i]);
	}

	fprintf(out, "\n\n");
	fprintf(out, "MaxAhead = %d\n", MaxAhead);
	fprintf(out, "LoadGame = %d\n", LoadGame);
	fprintf(out, "PrefColor = %d\n", Color);
	fprintf(out, "ColorIdx = %d\n", PrefColor);
	fprintf(out, "House = %d\n", House);
	fprintf(out, "NumPlayers = %d\n", NumPlayers);
	fprintf(out, "Options.Bases = %d\n", Options.Bases);
	fprintf(out, "Options.Credits = %d\n", Options.Credits);
	fprintf(out, "Options.BridgeDestruction = %d\n", Options.BridgeDestruction);
	fprintf(out, "Options.Goodies = %d\n", Options.Goodies);
	fprintf(out, "Options.Ghosts = %d\n", Options.Ghosts);
	fprintf(out, "Options.UnitCount = %d\n", Options.UnitCount);
	fprintf(out, "Options.AIPlayers = %d\n", Options.AIPlayers);
	fprintf(out, "Options.AIDifficulty = %d\n", Options.AIDifficulty);
	fprintf(out, "ObiWan = %d\n", MultiplayerObserver);

	if (Session.Type == GAME_IPX) {
		fprintf(out, "Type = IPX\n");
	} else if (Session.Type == GAME_INTERNET) {
		fprintf(out, "Type = INTERNET\n");
	} else {
		fprintf(out, "Type = !!Unknown!!\n");
	}

	return(true);
}

// FUNCTION: GAMEMD 0x00698F90
void SessionOptionsClass::Write(CCINIClass & ini, char const * section)
{
	char entry[16];

	ini.Put_Int(section, "GameMode", MPGameMode);
	ini.Put_Int(section, "ScenIndex", ScenIndex);
	ini.Put_Int(section, "GameSpeed", GameSpeed);
	ini.Put_Int(section, "Credits", Credits);
	ini.Put_Int(section, "UnitCount", UnitCount);
	ini.Put_Bool(section, "ShortGame", ShortGame);
	ini.Put_Bool(section, "SuperWeaponsAllowed", SuperWeaponsAllowed);
	ini.Put_Bool(section, "BuildOffAlly", BuildOffAlly);
	ini.Put_Bool(section, "MCVRepacks", MCVRepacks);
	ini.Put_Bool(section, "CratesAppear", CratesAppear);

	for (int i = 1; i < ARRAY_SIZE(SlotData); i++) {
		sprintf(entry, "Slot%02d", i);
		ini.Put_Int3(section, entry, SlotData[i][0], SlotData[i][1], SlotData[i][2]);
	}
}

// FUNCTION: GAMEMD 0x006990A0
void SessionClass::Write_MultiPlayer_Settings(void)
{
	RawFileClass file("RA2MD.INI");

	ConfigINI.Put_Int("MultiPlayer", "PhoneIndex", CurPhoneIdx);
	ConfigINI.Put_Bool("MultiPlayer", "WOLLimitResolution", WOLLimitResolution);
	ConfigINI.Put_Int("MultiPlayer", "LastNickSlot", LastNicknameSlot);
	ConfigINI.Put_UnicodeString("MultiPlayer", "Handle", Narrow_To_Wide(Handle));
	ConfigINI.Put_Int("MultiPlayer", "Color", Color);
	ConfigINI.Put_Int("MultiPlayer", "ColorEx", Color2);
	ConfigINI.Put_HousesType("MultiPlayer", "Side", (HousesType)Side);
	ConfigINI.Put_Int("MultiPlayer", "SideEx", Side2);
	if (MPGameMode) {
		ConfigINI.Put_Int("MultiPlayer", "GameMode", MPGameMode->MPModeIndex);
	} else {
		ConfigINI.Put_Int("MultiPlayer", "GameMode", 0);
	}

	Skirmish.Write(ConfigINI, "Skirmish");
	LAN.Write(ConfigINI, "LAN");
	WOL.Write(ConfigINI, "WonlinePref");

	ConfigINI.Clear("SerialDefaults");
	ConfigINI.Put_String("SerialDefaults", "CallWaitString", SerialDefaults.CallWaitString);
	ConfigINI.Put_Int("SerialDefaults", "CallWaitStringIndex", SerialDefaults.CallWaitStringIndex);
	ConfigINI.Put_Int("SerialDefaults", "InitStringIndex", SerialDefaults.InitStringIndex);
	ConfigINI.Put_String("SerialDefaults", "DialMethod", DialMethodCheck[SerialDefaults.DialMethod]);
	ConfigINI.Put_Int("SerialDefaults", "Baud", SerialDefaults.Baud);
	ConfigINI.Put_Int("SerialDefaults", "IRQ", SerialDefaults.IRQ);
	ConfigINI.Put_Int("SerialDefaults", "Port", SerialDefaults.Port, 1);
	ConfigINI.Put_Int("SerialDefaults", "Compression", SerialDefaults.Compression);
	ConfigINI.Put_Int("SerialDefaults", "ErrorCorrection", SerialDefaults.ErrorCorrection);
	ConfigINI.Put_String("SerialDefaults", "ModemName", SerialDefaults.ModemName);

	ConfigINI.Clear("InitStrings");

	for (int index = 0; index < InitStrings.Count(); index++) {
		char buf[10];
		wsprintf(buf, "%03d", index);
		ConfigINI.Put_String("InitStrings", buf, InitStrings[index]);
	}

	ConfigINI.Clear("PhoneBook");

	for (int i = (PhoneBook.Count() - 1); i >= 0; i--) {
		char buf[128];
		char entrytext[10];
		wsprintf(buf, "%s|%s|%x|%d|%d|%d|%d|%s|%d|%d|%s",
			PhoneBook[i]->Name,
			PhoneBook[i]->Number,
			PhoneBook[i]->Settings.Port,
			PhoneBook[i]->Settings.IRQ,
			PhoneBook[i]->Settings.Baud,
			PhoneBook[i]->Settings.Compression,
			PhoneBook[i]->Settings.ErrorCorrection,
			DialMethodCheck[PhoneBook[i]->Settings.DialMethod],
			PhoneBook[i]->Settings.InitStringIndex,
			PhoneBook[i]->Settings.CallWaitStringIndex,
			PhoneBook[i]->Settings.CallWaitString);
		wsprintf(entrytext, "%03d", i);
		ConfigINI.Put_String("PhoneBook", entrytext, buf);
	}

	ConfigINI.Save(file, false);
}

// FUNCTION: GAMEMD 0x00699450
void SessionClass::Write_Chat_Settings(void)
{
	RawFileClass file("RA2MD.INI");

	ConfigINI.Put_Bool("MultiPlayer", "WOLTaunts", WOLTaunts);
	ConfigINI.Put_Bool("MultiPlayer", "LANTaunts", LANTaunts);
	ConfigINI.Put_Bool("MultiPlayer", "WOLScrollText", WOLScrollText);
	ConfigINI.Put_Bool("MultiPlayer", "LANScrollText", LANScrollText);
	ConfigINI.Save(file, false);
}

#include "mixfile.h"
#include "cd.h"
#include "country.hh"
#include "mapgen.h"

extern PKey FastKey;
extern DynamicVectorClass<MixFileClass *> ExpandYROMix;
void __fastcall Read_Map_Header(char const * filename, wchar_t * description, char * digest, char * game_modes, bool * official, int * min_players, int * max_players);

static inline void Add_Missions(DynamicVectorClass<MultiMission *> & scenarios, INIClass & ini, char * name_buffer)
{
	int count = ini.Entry_Count("MultiMaps");
	for (int index = 0; index < count; index++) {
		if (ini.Get_String("MultiMaps", ini.Get_Entry("MultiMaps", index), "", name_buffer, 64)) {
			scenarios.Add(new MultiMission(ini, name_buffer));
		}
	}
}

// FUNCTION: GAMEMD 0x006994F0
void __fastcall Read_Map_Header(char const *filename, wchar_t *description, char *digest, char *modes, bool *official,
                             int *min_players, int *max_players)
{
	CCFileClass file(filename);
	if (!file.Is_Available() || !file.Open(FileClass::READ)) {
		return;
	}

	int percent = 0;
	int size;
	char *head = NULL;
	char *end;
	do {
		percent += 5;
		size = file.Size() * percent / 100;
		if (head) {
			delete[] head;
		}
		head = new char[size + 1];
		if (!head) {
			return;
		}
		file.Seek(0, SEEK_SET);
		file.Read(head, size);
		head[size] = '\0';
		char *start = strstr(head, "[Basic]");
		if (start) {
			end = strstr(start + 5, "\n[");
			if (end > start) {
				break;
			}
		}
		if (percent >= 100) {
			delete[] head;
			return;
		}
	} while (true);
	end[1] = '\0';
	DebugString("Read first %d%% of file looking for [Basic] section\n", percent);

	percent = 0;
	char *tail = NULL;
	int length;
	do {
		percent++;
		length = file.Size() * percent / 100;
		if (tail) {
			delete[] tail;
		}
		tail = new char[length + 1];
		if (!tail) {
			return;
		}
		file.Seek(-length, SEEK_END);
		file.Read(tail, length);
		tail[length] = '\0';
		if (strstr(tail, "[Digest]")) {
			break;
		}
		if (percent >= 100) {
			delete[] head;
			delete[] tail;
			return;
		}
	} while (true);
	DebugString("Read last  %d%% of file looking for [Digest] section\n", percent);

	CCINIClass ini;
	BufferStraw straw(head, end - head);
	ini.Load(straw, false, false);
	CCINIClass digest_ini;
	BufferStraw digest_straw(tail, strlen(tail) + 1);
	digest_ini.Load(digest_straw, false, false);

	int min = ini.Get_Int("Basic", "MinPlayers", *min_players);
	*min_players = min;
	int max = ini.Get_Int("Basic", "MaxPlayers", *max_players);
	*max_players = max;
	ini.Get_String("Basic", "GameMode", "", modes, 0x100);
	char name[0x40];
	ini.Get_String("Basic", "Name", "No Name", name, sizeof(name));
	Char_To_Wide(description, name, -1);
	digest_ini.Get_String("Digest", "1", "No Digest", digest, 0x20);
	*official = ini.Get_Bool("Basic", "Official", false);
	DebugString("MPR %s (%d/%d): official: %d, desc: %s\n", filename, *min_players, *max_players, *official, name);
	DebugString("\t\tGameModes: %s\n", modes);
	delete[] head;
	delete[] tail;
}

// FUNCTION: GAMEMD 0x00699980
void SessionClass::Read_Scenario_Descriptions(void)
{
	INIClass ini;
	char name_buffer[64];
	WIN32_FIND_DATA block;
	HANDLE handle;

	Scenarios.Clear();

	CCFileClass file("MISSIONSMD.PKT");
	if (file.Is_Available()) {
		ini.Load(file, false);
		Add_Missions(Scenarios, ini, name_buffer);
	}
	ini.Clear();
	file.Close();

	handle = FindFirstFile("*.PKT", &block);
	while (handle != INVALID_HANDLE_VALUE) {
		if ((block.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_TEMPORARY)) == 0) {
			char const * name = &block.cAlternateFileName[0];
			if (strlen(name) == 0) {
				name = &block.cFileName[0];
			}

			if (stricmp(name, "MISSIONSMD.PKT")) {
				file.Set_Name(name);
				ini.Load(file, false);
				Add_Missions(Scenarios, ini, name_buffer);
			}
		}

		if (FindNextFile(handle, &block) == 0) {
			break;
		}
	}

	if (handle != INVALID_HANDLE_VALUE) {
		FindClose(handle);
	}

	ini.Clear();
	file.Close();

	handle = FindFirstFile("*.YRO", &block);
	DiskID previous_disk = CD::Get_Required_Disk();
	CD::Set_Required_Disk(DISK_LOCAL);
	while (handle != INVALID_HANDLE_VALUE) {
		if ((block.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_TEMPORARY)) == 0) {
			char const * name = &block.cAlternateFileName[0];
			if (strlen(name) == 0) {
				name = &block.cFileName[0];
			}

			if (stricmp(name, "MISSIONS.YRO")) {
				MixFileClass * mix = new MixFileClass(name, &FastKey);
				if (mix != NULL) {
					ExpandYROMix.Add(mix);

					char pkt_name[_MAX_PATH];
					int length = strlen(name);
					strncpy(pkt_name, name, length - 3);
					pkt_name[length - 3] = 0;
					strcat(pkt_name, "PKT");
					pkt_name[length] = 0;
					file.Set_Name(pkt_name);
					if (file.Is_Available()) {
						ini.Load(file, false);

						int count = ini.Entry_Count("MultiMaps");
						for (int index = 0; index < count; index++) {
							if (ini.Get_String("MultiMaps", ini.Get_Entry("MultiMaps", index), "", name_buffer, sizeof(name_buffer))) {
								MultiMission * mission = new MultiMission(ini, name_buffer);
								if (mission != NULL) {
									wchar_t players[64];
									wchar_t text[44];
									int max_count = mission->MaxPlayers;
									int min_count = mission->MinPlayers;
									if (min_count != max_count) {
										swprintf(players, L"%c%d-%d%c", L'(', min_count, max_count, L')');
									} else {
										swprintf(players, L"%c%d%c", L'(', min_count, L')');
									}
									int length = wcslen(mission->Description());
									int & used = length;
									wcscpy(text, mission->Description());
									wcsncat(text, L" ", ARRAY_SIZE(text) - used);
									used++;
									wcsncat(text, players, ARRAY_SIZE(text) - used);
									mission->Set_Description(text);
									Scenarios.Add(mission);
								}
							}
						}
						ini.Clear();
					} else {
						DebugString("Can't see .pkt inside .yro!\n");
					}
				}
			}
		}

		if (FindNextFile(handle, &block) == 0) {
			break;
		}
	}

	CD::Set_Required_Disk(previous_disk);
	if (handle != INVALID_HANDLE_VALUE) {
		FindClose(handle);
	}

	ini.Clear();
	file.Close();

	char digest_buffer[32];
	wchar_t description[64];
	char game_modes[256];
	bool official = false;
	int min_players;
	int max_players;

	handle = FindFirstFile("*.YRM", &block);
	official = false;
	while (handle != INVALID_HANDLE_VALUE) {
		if ((block.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_TEMPORARY)) == 0) {
			char const * file_name = &block.cAlternateFileName[0];
			if (strlen(file_name) == 0) {
				file_name = &block.cFileName[0];
			}

			ini.Get_String("Basic", "Name", "No Name", name_buffer, sizeof(name_buffer));
			ini.Get_String("Digest", "1", "No Digest", digest_buffer, sizeof(digest_buffer));
			Char_To_Wide(description, name_buffer, -1);
			official = ini.Get_Bool("Basic", "Official", false);
			min_players = 2;
			max_players = 4;

			Read_Map_Header(file_name, description, digest_buffer, game_modes, &official, &min_players, &max_players);
			MultiMission * mission = new MultiMission(file_name, description, digest_buffer, official, game_modes, min_players, max_players);
			Scenarios.Add(mission);
		}

		if (FindNextFile(handle, &block) == 0) {
			break;
		}
	}

	if (handle != INVALID_HANDLE_VALUE) {
		FindClose(handle);
	}
}

// FUNCTION: GAMEMD 0x0069A1F0
void SessionClass::Free_Scenario_Descriptions(void)
{
	int i;

	for (int index = 0; index < Scenarios.Count(); index++) {
		delete Scenarios[index];
	}
	Scenarios.Clear();

	for (i = 0; i < InitStrings.Count(); i++) {
		delete [] InitStrings[i];
	}
	InitStrings.Clear();

	for (i = 0; i < PhoneBook.Count(); i++) {
		if (PhoneBook[i] != NULL) {
			delete PhoneBook[i];
		}
	}
	PhoneBook.Clear();
}

// FUNCTION: GAMEMD 0x0069A300
void SessionClass::Trap_Object(void)
{
}

// FUNCTION: GAMEMD 0x0069A310
int SessionClass::Color_Index_To_Scheme(int id)
{
	if (id == LOBBY_RANDOM) {
		id = 8;
	}
	if ((unsigned)id < ARRAY_SIZE(PlayerColorToColorSchemeLUT)) {
		return PlayerColorToColorSchemeLUT[id];
	}
	return id;
}

// FUNCTION: GAMEMD 0x0069A340
unsigned int SessionClass::Compute_Unique_ID(void)
{
	unsigned int id;
	char *path;
	unsigned i;

	id = timeGetTime();

	unsigned int space_available = Disk_Space_Available();
	Add_CRC(&id, space_available);

	path = getenv("PATH");
	if (path) {
		for (i = 0; i < strlen(path); i++) {
			Add_CRC(&id, (unsigned int)path[i]);
		}
	}

	return(id);
}

// FUNCTION: GAMEMD 0x0069A3B0
MultiMission::MultiMission(INIClass const & ini, char const * name)
{
	char buffer[128];
	char *token;

	ScenarioDescription[0] = L'\0';
	Filename[sizeof(Filename) - 1] = '\0';
	Set_Digest(NULL);
	IsOfficial = true;
	MinPlayers = 2;
	MaxPlayers = 4;
	Disks.Clear();

	if (name != NULL) {

		strcpy(Filename, name);
		strcat(Filename, ".MAP");

		if (ini.Is_Present(name, "DescriptionText")) {
			char text[ARRAY_SIZE(ScenarioDescription)];
			ini.Get_String(name, "DescriptionText", "", text, sizeof(text));
			Char_To_Wide(ScenarioDescription, text, -1);
		} else {
			ini.ReadStringtableEntry(name, "Description", ScenarioDescription, ARRAY_SIZE(ScenarioDescription));
		}

		MinPlayers = ini.Get_Int(name, "MinPlayers", MinPlayers);
		MaxPlayers = ini.Get_Int(name, "MaxPlayers", MaxPlayers);

		if (ini.Get_String(name, "CD", "", buffer, sizeof(buffer))) {
			token = strtok(buffer, ",");

			while (token != NULL && *token != '\0') {
				Disks.Add((DiskID)atoi(token));
				token = strtok(NULL, ",");
			}
		}

		Wstring modes;
		if (ini.Get_String(name, "GameMode", "", modes) > 0) {
			Wstring mode;
			int pos = 0;
			while ((pos = modes.getToken(pos, ",", mode)) != -1) {
				mode.trimLeading(" ");
				mode.trimTrailing(" ");
				GameModes.Add(mode);
			}
		}

		CCFileClass file(Filename);

		if (!file.Is_Available()) {
			DebugString("Unable to locate scenario %s - No digest info will be loaded\n", Filename);
		}else{
			if (!file.Open(FileClass::READ)) {
				return;
			}
			char digestbuf[128];

			file.Seek(-((int)sizeof(digestbuf) - 28), SEEK_END);
			memset(digestbuf, 0, sizeof(digestbuf));
			file.Read(digestbuf, sizeof(digestbuf) - 28);
			file.Close();

			char *digest = strstr(digestbuf, "[Digest]");

			if (digest != NULL) {
				CCINIClass mapini;
				BufferStraw straw(digestbuf, sizeof(digestbuf) - 28);
				mapini.Load(straw, false, false);
				mapini.Get_String("Digest", "1", NULL, digestbuf, sizeof(digestbuf));
				Set_Digest(digestbuf);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0069A980
MultiMission::MultiMission(char const * filename, wchar_t const * description, char const * digest, bool official, char const * game_modes, int min_players, int max_players)
{
	Set_Filename(filename);
	Set_Description(description);
	Set_Digest(digest);
	IsOfficial = official;
	MinPlayers = min_players;
	MaxPlayers = max_players;
	Disks.Clear();

	Disks.Add(DISK_LOCAL);

	if (game_modes != NULL) {
		Wstring modes(game_modes);
		if (modes.length() > 0) {
			Wstring mode;
			int pos = 0;
			while ((pos = modes.getToken(pos, ",", mode)) != -1) {
				mode.trimLeading(" ");
				mode.trimTrailing(" ");
				GameModes.Add(mode);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0069AC30
bool MultiMission::Is_On_CD(DiskID cd) const
{
	if (cd == DISK_LOCAL) {
		return RawFileClass(Filename).Is_Available();
	}
	if (Disks.Is_In_List(DISK_ANY) == true) {
		return true;
	}
	return Disks.Is_In_List(cd);
}

// FUNCTION: GAMEMD 0x0069ACC0
DiskID MultiMission::On_Which_CD(void) const
{
	return Disks[0];
}

// FUNCTION: GAMEMD 0x0069ACD0
void MultiMission::Set_Description(wchar_t const * description)
{
	if (description != NULL) {
		wcsncpy(ScenarioDescription, description, ARRAY_SIZE(ScenarioDescription));
		ScenarioDescription[ARRAY_SIZE(ScenarioDescription) - 1] = L'\0';
	} else {
#line 2845 "D:\\ra2mdpost\\Session.CPP"
		wcscpy(ScenarioDescription, StringTable::LoadString("MSG:NoDescription", NULL, __FILE__, __LINE__));
	}
}

// FUNCTION: GAMEMD 0x0069AD20
void MultiMission::Set_Filename(char const * filename)
{
	if (filename != NULL) {
		strncpy(Filename, filename, ARRAY_SIZE(Filename));
		Filename[ARRAY_SIZE(Filename) - 1] = '\0';
	} else {
		strcpy(Filename, "No File Name");
	}
}

// FUNCTION: GAMEMD 0x0069AD80
void MultiMission::Set_Digest(char const * digest)
{
	if (digest != NULL) {
		strncpy(Digest, digest, ARRAY_SIZE(Digest));
		Digest[ARRAY_SIZE(Digest) - 1] = '\0';
	} else {
		strcpy(Digest, "No Digest");
	}
}

// FUNCTION: GAMEMD 0x0069ADE0
void MultiMission::Set_Official(bool official)
{
	IsOfficial = official;
}

// FUNCTION: GAMEMD 0x0069ADF0
bool MultiMission::Is_Random_Map(void) const
{
	return stricmp(Filename, RANDOM_MAP_FILE_NAME) == 0;
}

// FUNCTION: GAMEMD 0x0069AE10
bool MultiMission::Supports_Game_Mode(Wstring & mode) const
{
	if (GameModes.Count() == 0) {
		return mode == "standard";
	}
	for (int index = 0; index < GameModes.Count(); index++) {
		if (mode == GameModes[index]) {
			return true;
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x0069AE70
bool SessionClass::Is_Random_Map(void) const
{
	return stricmp(ScenarioFileName, RANDOM_MAP_FILE_NAME) == 0;
}

extern char WestwoodOnline_Clan1_Players[];
extern char WestwoodOnline_Clan2_Players[];

static inline void Copy_Player_Name(char * destination, wchar_t const * name)
{
	strcpy(destination, Wide_To_Narrow(name));
}

// FUNCTION: GAMEMD 0x0069AE90
void SessionClass::Update_Progress(int percent)
{
	if (Debug_Map) {
		return;
	}

	int new_percent = percent;
	if (Scen->IsRandom) {
		new_percent = new_percent / 2;
	}

	if (Progress.Get_Current_Progress(0) * 100.0 < new_percent) {
		Progress.Set_Progress_Percent(0, new_percent);
	}

	if (Players.Count() == 1) {
		return;
	}

	CDTimerClass<SystemTimerClass> timer = 4 * TIMER_SECOND;

	switch (Type) {
		case GAME_IPX:
		case GAME_INTERNET: {
				GlobalPacketType prog_packet;
				memset((void *)&prog_packet, 0, sizeof(prog_packet));

				prog_packet.Command = NET_PROGRESS_REPORT;
				prog_packet.Progress.Percent = int(100.0 * Progress.Get_Current_Progress(0));

				strcpy(prog_packet.Name, Wide_To_Narrow(Session.Players[0]->Name));

				if (prog_packet.Progress.Percent < 99.95) {
					Ipx.Send_Global_Message(&prog_packet, offsetof(GlobalPacketType, Progress) + sizeof(prog_packet.Progress), 0, NULL);
				} else {
					for (int p = 1; p < Session.Players.Count(); p++) {
						DebugString("Sending guarenteed progress message to all players\n");
						Ipx.Send_Global_Message_To_Name(&prog_packet, offsetof(GlobalPacketType, Progress) + sizeof(prog_packet.Progress), 1, Session.Players[p]->Name);
					}
				}

				Call_Back();

				while (Ipx.Global_Num_Send() > 5 && timer > 0) {
					Sleep(20);
					Windows_Message_Handler();
					Call_Back();
				}
			}
			break;

		case GAME_MODEM:
		case GAME_NULL_MODEM: {
				SerialPacketType send_packet;
				memset((void *)&send_packet, 0, sizeof(send_packet));

				send_packet.Command = SERIAL_PROGRESS_REPORT;
				send_packet.Progress.Percent = int(100.0 * Progress.Get_Current_Progress(0));
				send_packet.ID = Session.ModemType;

				NullModem.Send_Message(&send_packet, sizeof(send_packet), 0);
				NullModem.Service();

				while (NullModem.Num_Send() > 5 && timer > 0) {
					Sleep(20);
					Keyboard->Check();
					NullModem.Service();
				}
			}
			break;

		default:
			break;
	}

	Call_Back();
}

// FUNCTION: GAMEMD 0x0069B170
void SessionClass::Init_Fixed_Alliances(void)
{
	HouseClass * hptr;
	int i;
	int j;

	SquadAlliances = false;

	if (Type != GAME_INTERNET) {
		return;
	}

	Scen->Special.IsAllianceFixed = false;

	char * names1 = WestwoodOnline_Clan1_Players;
	char * names2 = WestwoodOnline_Clan2_Players;

	DebugString("Squad 1 = %s\n", names1);
	DebugString("Squad 2 = %s\n", names2);

	if (strlen(names1) == 0 || strlen(names2) == 0) {
		return;
	}

	DynamicVectorClass<HouseClass *> squad1;
	DynamicVectorClass<HouseClass *> squad2;

	char * buffer = new char [MAX(strlen(names1), strlen(names2)) + 32];

	strcpy(buffer, names1);
	char * token = strtok(buffer, ",");

	while (token != NULL && *token != '\0') {
		for (i = 0; i < Houses.Count(); i++) {
			hptr = Houses[i];
			if (hptr->IsHuman && (stricmp(hptr->IniName, token) == 0)) {
				squad1.Add(hptr);
			}
		}
		token = strtok(NULL, ",");
	}

	strcpy(buffer, names2);
	token = strtok(buffer, ",");

	while (token != NULL && *token != '\0') {
		for (i = 0; i < Houses.Count(); i++) {
			hptr = Houses[i];
			if (hptr->IsHuman && (stricmp(hptr->IniName, token) == 0)) {
				squad2.Add(hptr);
			}
		}
		token = strtok(NULL, ",");
	}

	if (squad1.Count() > 1) {
		for (i = 0; i < squad1.Count(); i++) {
			for (j = 0; j < squad1.Count(); j++) {
				if (squad1[i]->HeapID != squad1[j]->HeapID) {
					squad1[i]->Make_Ally(squad1[j], false);
				}
			}
		}
	}

	if (squad2.Count() > 1) {
		for (i = 0; i < squad2.Count(); i++) {
			for (j = 0; j < squad2.Count(); j++) {
				if (squad2[i]->HeapID != squad2[j]->HeapID) {
					squad2[i]->Make_Ally(squad2[j], false);
				}
			}
		}
	}

	delete [] buffer;

	SquadAlliances = true;
	Scen->Special.IsAllianceFixed = true;
}

// FUNCTION: GAMEMD 0x0069B540
void GameOptionsType::Reset_AI(void)
{
	AIPlayers = 0;
	for (int index = 0; index < ARRAY_SIZE(AISlots.Countries); index++) {
		AISlots.Countries[index] = -1;
		AISlots.Colors[index] = -1;
	}
}

// FUNCTION: GAMEMD 0x0069B560
bool GameOptionsType::Save(IStream * stream) const
{
	if (stream != NULL) {
		unsigned int size = sizeof(*this);
		HRESULT res = stream->Write(&size, sizeof(size), NULL);
		if (SUCCEEDED(res)) {
			res = stream->Write(this, size, NULL);
			if (SUCCEEDED(res)) {
				return(true);
			}
		}
	}

	return(false);
}

// FUNCTION: GAMEMD 0x0069B5B0
bool GameOptionsType::Load(IStream * stream)
{
	if (stream != NULL) {
		unsigned int size;
		HRESULT res = stream->Read(&size, sizeof(size), NULL);
		if (SUCCEEDED(res)) {
			if (size == sizeof(*this)) {
				res = stream->Read(this, size, NULL);
				ScenarioIndex = -1;
				if (SUCCEEDED(res)) {
					return(true);
				}
			}
		}
	}

	return(false);
}

// FUNCTION: GAMEMD 0x0069B600
bool SessionClass::Is_Color_Used(int color) const
{
	if (color == LOBBY_RANDOM) {
		return false;
	}
	for (int index = 0; index < Players.Count(); index++) {
		if (Players[index]->Get_Color_Or_Random() == color) {
			return true;
		}
	}
	for (int slot = 0; slot < ARRAY_SIZE(Options.AISlots.Colors); slot++) {
		if (Options.AISlots.Colors[slot] == color) {
			return true;
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x0069B670
int SessionClass::Random_Side(void)
{
	return Scen->RandomNumber(COUNTRY_AMERICA, COUNTRY_YURI);
}

// FUNCTION: GAMEMD 0x0069B690
int SessionClass::Random_Color(void)
{
	int color;
	do {
		color = Scen->RandomNumber(0, 7);
	} while (Is_Color_Used(color));
	return color;
}

// FUNCTION: GAMEMD 0x0069B700
int SessionClass::Chosen_House(void) const
{
	return (idxSide2 == LOBBY_RANDOM) ? LOBBY_RANDOM : House;
}

// FUNCTION: GAMEMD 0x0069B720
int SessionClass::Chosen_Color(void) const
{
	return (ColorIdx == LOBBY_RANDOM) ? LOBBY_RANDOM : PrefColor;
}

// FUNCTION: GAMEMD 0x0069B740
int SessionClass::Chosen_Start(void) const
{
	return (InitialStart == LOBBY_RANDOM) ? LOBBY_RANDOM : Start;
}

// FUNCTION: GAMEMD 0x0069B760
void SessionClass::Set_Side(int side, bool random)
{
	if (side == LOBBY_RANDOM) {
		if (random) {
			Side = Scen->RandomNumber(COUNTRY_AMERICA, COUNTRY_YURI);
		} else {
			Side = COUNTRY_AMERICA;
		}
		Side2 = LOBBY_RANDOM;
	} else {
		Side = side;
		Side2 = -1;
	}
	House = Side;
	idxSide2 = Side2;
}

// FUNCTION: GAMEMD 0x0069B7E0
void SessionClass::Set_Color(int color, bool random)
{
	if (color == LOBBY_RANDOM) {
		if (random) {
			int pick;
			do {
				pick = Scen->RandomNumber(0, 7);
			} while (Is_Color_Used(pick));
			Color = pick;
		} else {
			Color = 0;
		}
		Color2 = LOBBY_RANDOM;
	} else {
		Color = color;
		Color2 = -1;
	}
	PrefColor = Color;
	ColorIdx = Color2;
}

// FUNCTION: GAMEMD 0x0069B8B0
void __stdcall FUN_0069B8B0(int, int)
{
}

// FUNCTION: GAMEMD 0x0069B8C0
void SessionClass::Assign_Random_Choices(void)
{
	DebugString("Processing Random Assignments...\n");
	int count = Session.Players.Count();
	for (int i = 0; i < count; i++) {
		NodeNameType * player = Session.Players[i];
		if (player->Slot.InitialCountry != LOBBY_OBSERVER && player->Slot.Country != LOBBY_OBSERVER) {
			if (player->Slot.InitialCountry == LOBBY_RANDOM) {
				player->Slot.InitialCountry = -1;
				if (MPGameMode != NULL) {
					player->Slot.Country = MPGameMode->RandomHumanCountryIndex();
				} else {
					player->Slot.Country = Scen->RandomNumber(COUNTRY_AMERICA, COUNTRY_YURI);
				}
			}
			if (player->Slot.InitialColor == LOBBY_RANDOM) {
				player->Slot.InitialColor = -1;
				player->Slot.ColorIdx = -1;
				player->Slot.ColorIdx = Session.Random_Color();
			}
		} else {
			player->Set_Country(LOBBY_OBSERVER);
			player->Set_Color(LOBBY_COLOR_OBSERVER);
		}
		if (i == 0) {
			Session.PrefColor = player->Slot.ColorIdx;
		}
		DebugString("Player %i, %s: Side = %i, Color = %i\n", i, Wide_To_Narrow(player->Name), player->Get_Country(), player->Get_Color());
	}
	for (int k = 0; k < ARRAY_SIZE(Session.Options.AISlots.Countries); k++) {
		if (Session.Options.AISlots.Countries[k] == LOBBY_RANDOM) {
			if (MPGameMode != NULL) {
				Session.Options.AISlots.Countries[k] = MPGameMode->RandomAICountryIndex();
			} else {
				Session.Options.AISlots.Countries[k] = Session.Random_Side();
			}
		}
		if (Session.Options.AISlots.Colors[k] == LOBBY_RANDOM) {
			Session.Options.AISlots.Colors[k] = Session.Random_Color();
		}
		DebugString("AI %i: Side = %i, Color = %i\n", k, Session.Options.AISlots.Countries[k], Session.Options.AISlots.Colors[k]);
	}
}

// FUNCTION: GAMEMD 0x0069BAB0
void SessionClass::Resume(void)
{
	if (!CurrentlyInGame && GameActive) {
		CurrentlyInGame = true;
		if (SavedGameSpeed == -1) {
			SavedGameSpeed = ::Options.GameSpeed;
		}
		if (Type == GAME_NORMAL) {
			::Options.GameSpeed = 2;
		}
		if (!Scen->IsInputLocked) {
			Lock_Scenario_Input();
			ScenarioInputUnlockFrame = ::Frame + 3;
		}
		if (!MouseCursor->Is_Captured()) {
			MouseCursor->Capture_Mouse();
		}
		AudioLevelSet(&AudioGroupAttribs1->VolumeLevel, AUDIO_LEVEL_MAX);
	}
}

// FUNCTION: GAMEMD 0x0069BB40
void SessionClass::Pause(void)
{
	if (CurrentlyInGame) {
		CurrentlyInGame = false;
		if (SavedGameSpeed != -1) {
			::Options.GameSpeed = SavedGameSpeed;
			SavedGameSpeed = -1;
		}
		Leave_Game_Hook();
		Stop_Ingame_Movie();
		Audio_Stop_Events();
		Sound_Clear_Static();
		Speech_Reset();
		Aux_Stream_Stop();
		AudioLevelSet(&AudioGroupAttribs1->VolumeLevel, AUDIO_LEVEL_MAX);
		if (ToolTips) {
			ToolTips->Activate(false);
		}
		if (MouseCursor->Is_Captured()) {
			MouseCursor->Release_Mouse();
		}
		MouseCursor->Hide_Mouse();
		ScenarioInputUnlockFrame = 0;
	}
}

// FUNCTION: GAMEMD 0x0069BBE0
bool SessionClass::Is_In_Game(void) const
{
	return CurrentlyInGame;
}

// FUNCTION: GAMEMD 0x0069BBF0
void SessionClass::Remove_Player_Port(int index)
{
	for (int i = index; i < MAX_PLAYERS - 1; i++) {
		PlayerPorts[i] = PlayerPorts[i + 1];
	}
}

// FUNCTION: GAMEMD 0x0069BC20
unsigned short SessionClass::Player_Port(int connection_id)
{
	int count = Session.Players.Count();
	for (int i = 0; i < count; i++) {
		if (Session.Players[i]->Player.ID == connection_id) {
			return PlayerPorts[i];
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x0069BC60
int SessionClass::Player_To_Slot(int index)
{
	int i = 0;
	NodeNameType * node;
	char * a;
	char * b;

	for (NodeNameType ** slot = Session.Slots;
		 (int)slot < (int)&Session.Slots[ARRAY_SIZE(Session.Slots)];
		 i++, slot++) {
		node = *slot;
		a = Wide_To_Narrow(Session.Players[index]->Name);
		b = Wide_To_Narrow(node->Name);
		if (stricmp(a, b) == 0) {
			return i;
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x0069BCC0
int SessionClass::Name_To_Slot(char const * name)
{
	int i = 0;
	for (NodeNameType ** slot = Session.Slots; (int)slot < (int)&Session.Slots[ARRAY_SIZE(Session.Slots)]; slot++, i++) {
		if (stricmp(name, Wide_To_Narrow((*slot)->Name)) == 0) {
			return i;
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x0069BD00
int SessionClass::Slot_To_Player(int slot)
{
	for (int i = 0; i < Session.Players.Count(); i++) {
		if (stricmp(Narrow_Text(Session.Players[i]->Name), Narrow_Text(Session.Slots[slot]->Name)) == 0) {
			return i;
		}
	}
	return 0;
}

#include "wspudp.h"
extern WinsockInterfaceClass * PacketTransport;

// FUNCTION: GAMEMD 0x0069BD60
void SessionClass::Allocate_Player_Ports(void)
{
	int player;
	unsigned short port_offset = 1;
	DynamicVectorClass<NodeNameType *> ordered;

	DebugString("Allocating port numbers and local addresses\n");
	if (Players.Count() < 2) {
		return;
	}

	int local_count = 0;
	memset(NatPeerNames, 0, sizeof(NatPeerNames));
	RotatePortBase = true;

	for (player = 0; player < Players.Count(); player++) {
		int slot = Player_To_Slot(player);
		if (slot >= 0 && slot < MAX_PLAYERS) {
			Players[player]->Address.Set_Port(PlayerPortBase[slot]);
			DebugString("Allocated port for player %s - %s\n", Narrow_Text(Players[player]->Name), Players[player]->Address.As_String(NULL));
		}
	}

	bool used[MAX_PLAYERS];
	memset(used, 0, sizeof(used));

	for (int i = 0; i < Players.Count(); i++) {
		int index = INT_MAX;
		int smallest = INT_MAX;

		for (int j = 0; j < Players.Count(); j++) {
			if (!used[j] && Players[j]->Slot.ColorIdx < smallest) {
				smallest = Players[j]->Slot.ColorIdx;
				index = j;
			}
		}

		if (index == INT_MAX) {
			break;
		}

		used[index] = true;
		ordered.Add(Players[index]);

		if (ordered.Count() == Players.Count()) {
			break;
		}
	}

	memset(used, 0, sizeof(used));

	for (i = 0; i < ordered.Count(); i++) {
		if (!used[i]) {
			IPXAddressClass address = ordered[i]->Address;

			for (int j = 0; j < ordered.Count(); j++) {
				if (j != i && !used[j] &&
					address.Is_Same_Node(ordered[j]->Address)) {
					int peer_slot =
						Name_To_Slot(Wide_To_Narrow(ordered[j]->Name));
					int local_slot =
						Name_To_Slot(Wide_To_Narrow(ordered[i]->Name));

					if (PlayerPortBase[peer_slot] == PlayerPortBase[local_slot]) {
						ordered[j]->Address.Set_Port(
							PlayerPortBase[peer_slot] + port_offset++);
						used[j] = true;
						DebugString(
							"Adjusted port number to %d for player %s\n",
							port_offset - 1,
							Wide_To_Narrow(ordered[j]->Name));
					} else {
						DebugString(
							"Two player behand the same NAT but they are using different port bases anyway\n");
					}

					if (stricmp(Narrow_Text(ordered[i]->Name), g_NickName.get()) == 0) {
						Copy_Player_Name(
							NatPeerNames[local_count++], ordered[j]->Name);
					}

					if (stricmp(Narrow_Text(ordered[j]->Name), g_NickName.get()) == 0) {
						Copy_Player_Name(
							NatPeerNames[local_count++], ordered[i]->Name);
					}
				}
			}
		}
	}

	if (PortNumberOverride) {
		DebugString("Using %d for local port\n", PortNumberOverride);
		Players[0]->Address.Set_Port(PortNumberOverride);
		Slots[Player_To_Slot(0)]->Address.Set_Port(PortNumberOverride);
	}

	for (i = 0; i < Players.Count(); i++) {
		PlayerPorts[i] = Players[i]->Address.Get_Port();
		if (PlayerPorts[i] == 0) {
			PlayerPorts[i] = 1234;
		}
	}

	IPXAddressClass own_address = Players[0]->Address;
	NetNodeType own_node;
	own_address.Get_Node(own_node);

	for (i = 1; i < Players.Count(); i++) {
		if (own_address.Is_Same_Node(Players[i]->Address)) {
			DebugString(
				"%s has the same IP address as me\n",
				Wide_To_Narrow(Players[i]->Name));

			for (int j = 0; j < MAX_PLAYERS; j++) {
				if (stricmp(Narrow_Text(Players[i]->Name), Narrow_Text(Slots[j]->Name)) == 0) {
					NetNodeType local_node;
					PlayerLocalAddress[j].Get_Node(local_node);
					Players[i]->Address.Set_Address(
						NULL, local_node, Players[i]->Address.Get_Port());

					DebugString(
						"Talking to NAT player %s on IP address %s\n",
						Narrow_Text(Players[i]->Name),
						Players[i]->Address.As_String(NULL));
				}
			}
		}
	}

	if (PacketTransport) {
		((UDPInterfaceClass *)PacketTransport)->Close_All_Port_Sockets();
		((UDPInterfaceClass *)PacketTransport)->OpenSocket(PlayerPorts[0]);
		PacketTransport->Start_Listening();
	}
}

// TEMPLATE: GAMEMD 0x0069C4A0
// ?Clear@?$DynamicVectorClass@W4DiskID@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0069C4D0
// ?ID@?$DynamicVectorClass@W4DiskID@@@@UAEHPBW4DiskID@@@Z
// TEMPLATE: GAMEMD 0x0069C4F0
// ?GetItem@?$VectorClass@W4DiskID@@@@UBE?AW4DiskID@@H@Z

// TEMPLATE: GAMEMD 0x0069C500
// ?Clear@?$DynamicVectorClass@VWstring@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0069C560
// ?ID@?$DynamicVectorClass@VWstring@@@@UAEHPBVWstring@@@Z

// TEMPLATE: GAMEMD 0x0069C580
// ?GetItem@?$VectorClass@VWstring@@@@UBE?AVWstring@@H@Z
// TEMPLATE: GAMEMD 0x0069C5A0
// ?Clear@?$DynamicVectorClass@PAVMultiMission@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0069C5D0
// ?ID@?$DynamicVectorClass@PAVMultiMission@@@@UAEHPBQAVMultiMission@@@Z
// TEMPLATE: GAMEMD 0x0069C5F0
// ?GetItem@?$VectorClass@PAVMultiMission@@@@UBEPAVMultiMission@@H@Z

// TEMPLATE: GAMEMD 0x0069C600
// ?Clear@?$DynamicVectorClass@PAUGlobalPacketType@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0069C630
// ?ID@?$DynamicVectorClass@PAUGlobalPacketType@@@@UAEHPBQAUGlobalPacketType@@@Z
// TEMPLATE: GAMEMD 0x0069C650
// ?GetItem@?$VectorClass@PAUGlobalPacketType@@@@UBEPAUGlobalPacketType@@H@Z

// TEMPLATE: GAMEMD 0x0069C660
// ?Clear@?$DynamicVectorClass@PAVPhoneEntryClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0069C690
// ?ID@?$DynamicVectorClass@PAVPhoneEntryClass@@@@UAEHPBQAVPhoneEntryClass@@@Z
// TEMPLATE: GAMEMD 0x0069C6B0
// ?GetItem@?$VectorClass@PAVPhoneEntryClass@@@@UBEPAVPhoneEntryClass@@H@Z

// SYNTHETIC: GAMEMD 0x0069C6C0
// ??_G?$TypeList@W4DiskID@@@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x0069C710
// ??8?$VectorClass@W4DiskID@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x0069C750
// ?Resize@?$VectorClass@W4DiskID@@@@UAE_NHPBW4DiskID@@@Z
// TEMPLATE: GAMEMD 0x0069C800
// ?Clear@?$VectorClass@W4DiskID@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0069C830
// ?ID@?$VectorClass@W4DiskID@@@@UAEHABW4DiskID@@@Z
// TEMPLATE: GAMEMD 0x0069C870
// ?ID@?$VectorClass@W4DiskID@@@@UAEHPBW4DiskID@@@Z
// TEMPLATE: GAMEMD 0x0069C890
// ?Resize@?$DynamicVectorClass@W4DiskID@@@@UAE_NHPBW4DiskID@@@Z
// TEMPLATE: GAMEMD 0x0069C940
// ?ID@?$DynamicVectorClass@W4DiskID@@@@UAEHABW4DiskID@@@Z
// TEMPLATE: GAMEMD 0x0069C970
// ??8?$VectorClass@VWstring@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0069C9C0
// ?Resize@?$VectorClass@VWstring@@@@UAE_NHPBVWstring@@@Z
// TEMPLATE: GAMEMD 0x0069CB00
// ?Clear@?$VectorClass@VWstring@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0069CB50
// ?ID@?$VectorClass@VWstring@@@@UAEHABVWstring@@@Z
// TEMPLATE: GAMEMD 0x0069CBA0
// ?ID@?$VectorClass@VWstring@@@@UAEHPBVWstring@@@Z
// TEMPLATE: GAMEMD 0x0069CBC0
// ?Resize@?$DynamicVectorClass@VWstring@@@@UAE_NHPBVWstring@@@Z
// TEMPLATE: GAMEMD 0x0069CD00
// ?ID@?$DynamicVectorClass@VWstring@@@@UAEHABVWstring@@@Z
// TEMPLATE: GAMEMD 0x0069CD40
// ??8?$VectorClass@PAVMultiMission@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0069CD80
// ?Resize@?$VectorClass@PAVMultiMission@@@@UAE_NHPBQAVMultiMission@@@Z
// TEMPLATE: GAMEMD 0x0069CE30
// ?Clear@?$VectorClass@PAVMultiMission@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0069CE60
// ?ID@?$VectorClass@PAVMultiMission@@@@UAEHABQAVMultiMission@@@Z
// TEMPLATE: GAMEMD 0x0069CEA0
// ?ID@?$VectorClass@PAVMultiMission@@@@UAEHPBQAVMultiMission@@@Z
// TEMPLATE: GAMEMD 0x0069CEC0
// ?Resize@?$DynamicVectorClass@PAVMultiMission@@@@UAE_NHPBQAVMultiMission@@@Z
// TEMPLATE: GAMEMD 0x0069CF70
// ?ID@?$DynamicVectorClass@PAVMultiMission@@@@UAEHABQAVMultiMission@@@Z
// TEMPLATE: GAMEMD 0x0069CFA0
// ??8?$VectorClass@PAUGlobalPacketType@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0069CFE0
// ?Resize@?$VectorClass@PAUGlobalPacketType@@@@UAE_NHPBQAUGlobalPacketType@@@Z
// TEMPLATE: GAMEMD 0x0069D090
// ?Clear@?$VectorClass@PAUGlobalPacketType@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0069D0C0
// ?ID@?$VectorClass@PAUGlobalPacketType@@@@UAEHABQAUGlobalPacketType@@@Z
// TEMPLATE: GAMEMD 0x0069D100
// ?ID@?$VectorClass@PAUGlobalPacketType@@@@UAEHPBQAUGlobalPacketType@@@Z
// TEMPLATE: GAMEMD 0x0069D120
// ?Resize@?$DynamicVectorClass@PAUGlobalPacketType@@@@UAE_NHPBQAUGlobalPacketType@@@Z
// TEMPLATE: GAMEMD 0x0069D1D0
// ?ID@?$DynamicVectorClass@PAUGlobalPacketType@@@@UAEHABQAUGlobalPacketType@@@Z
// TEMPLATE: GAMEMD 0x0069D200
// ??8?$VectorClass@PAVPhoneEntryClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0069D240
// ?Resize@?$VectorClass@PAVPhoneEntryClass@@@@UAE_NHPBQAVPhoneEntryClass@@@Z
// TEMPLATE: GAMEMD 0x0069D2F0
// ?Clear@?$VectorClass@PAVPhoneEntryClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0069D320
// ?ID@?$VectorClass@PAVPhoneEntryClass@@@@UAEHABQAVPhoneEntryClass@@@Z
// TEMPLATE: GAMEMD 0x0069D360
// ?ID@?$VectorClass@PAVPhoneEntryClass@@@@UAEHPBQAVPhoneEntryClass@@@Z
// TEMPLATE: GAMEMD 0x0069D380
// ?Resize@?$DynamicVectorClass@PAVPhoneEntryClass@@@@UAE_NHPBQAVPhoneEntryClass@@@Z
// TEMPLATE: GAMEMD 0x0069D430
// ?ID@?$DynamicVectorClass@PAVPhoneEntryClass@@@@UAEHABQAVPhoneEntryClass@@@Z
// SYNTHETIC: GAMEMD 0x0069D460
// ??_G?$VectorClass@W4DiskID@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x0069D4B0
// ??_G?$VectorClass@VWstring@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0069D520
// ??_G?$DynamicVectorClass@VWstring@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x0069D590
// ??_G?$VectorClass@PAVMultiMission@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x0069D5E0
// ??_G?$DynamicVectorClass@PAVMultiMission@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x0069D630
// ??_G?$VectorClass@PAUGlobalPacketType@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x0069D680
// ??_G?$DynamicVectorClass@PAUGlobalPacketType@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x0069D6D0
// ??_G?$VectorClass@PAVPhoneEntryClass@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x0069D720
// ??_G?$DynamicVectorClass@PAVPhoneEntryClass@@@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x0069D770
// ??0?$VectorClass@W4DiskID@@@@QAE@HPBW4DiskID@@@Z
// TEMPLATE: GAMEMD 0x0069D7C0
// ??0?$VectorClass@VWstring@@@@QAE@HPBVWstring@@@Z
// TEMPLATE: GAMEMD 0x0069D870
// ??0?$VectorClass@PAVHouseClass@@@@QAE@HPBQAVHouseClass@@@Z

#include "firewall.h"
