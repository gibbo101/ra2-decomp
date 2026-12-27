// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "geometry.h"
#include "rect.h"
#include "vector.h"
#include "session.h"
#include "_timer.h"
#include "conquer.h"
#include "dbgprint.h"
#include "event.h"
#include "globals.h"
#include "house.h"
#include "ipxaddr.h"
#include "ipxmgr.h"
#include "ownertalk.h"
#include "queue.h"
#include "wsproto.h"

// Messages between the game and the packet router.
enum {
	TALK_PLAYER_LIST = 1,
	TALK_REMOVE_PLAYER = 2,
	TALK_SHUTDOWN = 3,
	TALK_HELLO = 4,
	TALK_ADDRESS_CHANGE = 5,
	TALK_PORT_BLITZ = 6
};

static char PacketRouterProgram[] = "mphmd.exe";

// SYNTHETIC: GAMEMD 0x006635F0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00663620 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00663640 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x00663660 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x00663680 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x006636A0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x006636C0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00663700 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00663730 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00663760 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x00663790 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x006637A0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x006637C0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x006637E0 SYMBOL
// _$E41
char * __fastcall Wide_To_Narrow(wchar_t const * text);

#pragma pack(push, 1)
struct TalkPacketType {
	unsigned char Command;
	unsigned char Param;
	OwnerTalkClass::ConnectionListStruct Entries[8];
};
#pragma pack(pop)

OwnerTalkClass OwnerTalk;

#pragma pack(push, 1)
struct RouterMessageType {
	unsigned char Command;
	signed char ID;
	unsigned long Address;
	unsigned char Pad[0x3F8];
};
#pragma pack(pop)

RouterMessageType LobbyMessageBuffer;


// SYNTHETIC: GAMEMD 0x00663800 SYMBOL
// _$E80
// SYNTHETIC: GAMEMD 0x00663850 SYMBOL
// _$E78
// FUNCTION: GAMEMD 0x006638E0
OwnerTalkClass::OwnerTalkClass(void) :
	IsRouterRunning(false),
	RouterProcess(NULL)
{
}

// FUNCTION: GAMEMD 0x00663910
void OwnerTalkClass::Reset(void)
{
	while (ConnectionList.Count() != 0) {
		delete ConnectionList[0];
		ConnectionList.Delete_Index(0);
	}
	IsRouterRunning = false;
	RouterProcess = NULL;
}

// FUNCTION: GAMEMD 0x00663960
OwnerTalkClass::~OwnerTalkClass(void)
{
	while (ConnectionList.Count() != 0) {
		delete ConnectionList[0];
		ConnectionList.Delete_Index(0);
	}
}

// FUNCTION: GAMEMD 0x006639D0
bool OwnerTalkClass::Send_Player_List(void)
{
	TalkPacketType packet = {0};
	CDTimerClass<SystemTimerClass> timer;

	if (!IsRouterRunning) {
		return(false);
	}
	DebugString("About to send master player list to router\n");
	packet.Command = TALK_PLAYER_LIST;
	packet.Param = ConnectionList.Count();
	for (int i = 0; i < ConnectionList.Count(); i++) {
		packet.Entries[i] = *ConnectionList[i];
		if (Ipx.Connection_Index(ConnectionList[i]->ID) == IPXManagerClass::CONNECTION_NONE && PlayerPtr->HeapID != ConnectionList[i]->ID) {
			DebugString("Marking player %s as inactive\n", ConnectionList[i]->Name);
			packet.Entries[i].IsActive = false;
			packet.Entries[i].IsMaster = false;
		}
	}
	Ipx.Send_Lobby_Message(&packet, sizeof(packet), true);
	DebugString("Player list sent to router\n");
	timer = 15 * TIMER_SECOND;
	while (Ipx.Lobby_Num_Send() > 0 && timer != 0) {
		Call_Back();
	}
	return(true);
}

// FUNCTION: GAMEMD 0x00663B40
void OwnerTalkClass::Build_Connection_List(void)
{
	while (ConnectionList.Count() != 0) {
		delete ConnectionList[0];
		ConnectionList.Delete_Index(0);
	}
	for (int i = 0; i < Houses.Count(); i++) {
		HouseClass * house = Houses[i];
		if (house->Is_Human_Player() && !house->IsToDie) {
			ConnectionListStruct * entry = new ConnectionListStruct;
			entry->ID = i;
			strncpy(entry->Name, Wide_To_Narrow(house->UIName), sizeof(entry->Name));
			for (int j = 0; j < Session.Players.Count(); j++) {
				if (Session.Players[j]->Player.ID == i) {
					NetNumType net;
					NetNodeType node;
					Session.Players[j]->Address.Get_Address(net, node);
					entry->Address = *(unsigned long *)node;
					entry->Port = Session.PlayerPorts[j];
					break;
				}
			}
			entry->IsActive = true;
			entry->IsMaster = (Session.MasterPlayerID == house->HeapID);
			entry->Mask = 1 << i;
			ConnectionList.Add(entry);
		}
	}
}

// FUNCTION: GAMEMD 0x00663CD0
char OwnerTalkClass::Mask_From_Address(IPXAddressClass * address)
{
	if (address == NULL) {
		return(-1);
	}
	if (address->Is_Broadcast()) {
		return(-1);
	}
	NetNumType net;
	NetNodeType node;
	char mask = 0;
	address->Get_Address(net, node);
	for (int i = 0; i < ConnectionList.Count(); i++) {
		if (*(unsigned long *)node == ConnectionList[i]->Address) {
			mask = ConnectionList[i]->Mask;
			break;
		}
	}
	return(mask);
}

// FUNCTION: GAMEMD 0x00663D60
unsigned char OwnerTalkClass::Mask_From_ID(int id)
{
	unsigned char mask = 0;

	if (id == -1) {
		return(0xFF);
	}
	for (int i = 0; i < ConnectionList.Count(); i++) {
		if (id == ConnectionList[i]->ID) {
			mask = ConnectionList[i]->Mask;
			break;
		}
	}
	if (mask == 0) {
		mask = 0xFF;
	}
	return(mask);
}

// FUNCTION: GAMEMD 0x00663DB0
bool OwnerTalkClass::Start_Router(unsigned char * ip)
{
	CDTimerClass<SystemTimerClass> timer;
	IPXAddressClass address;
	STARTUPINFO startup;
	PROCESS_INFORMATION process;
	char command[256];
	char buffer[1024];
	int length;
	unsigned short product_id;

	DebugString("Starting packet router process\n");
	GetStartupInfo(&startup);
	if (!PacketTransport->Get_Num_Local_Addresses()) {
		return(false);
	}
	if (ip == NULL) {
		if (Session.Players.Count() == 0) {
			unsigned char * local = PacketTransport->Get_Local_Address(0);
			sprintf(command, "mphmd.exe %d.%d.%d.%d", local[0], local[1], local[2], local[3]);
		} else {
			IPXAddressClass * player = &Session.Players[0]->Address;
			if (player != NULL) {
				NetNumType net;
				NetNodeType node;
				player->Get_Address(net, node);
				sprintf(command, "mphmd.exe %d.%d.%d.%d", node[0], node[1], node[2], node[3]);
				Session.PacketRouterAddressTranslate = *player;
				Session.PacketRouterPort = 0;
				DebugString("Session.PacketRouterAddressTranslate = %s\n", Session.PacketRouterAddressTranslate.As_String(NULL));
			}
		}
	} else {
		sprintf(command, "mphmd.exe %d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
		IPXAddressClass * player = &Session.Players[0]->Address;
		if (player != NULL) {
			NetNumType net;
			NetNodeType node;
			player->Get_Address(net, node);
			node[0] = ip[0];
			node[1] = ip[1];
			node[2] = ip[2];
			node[3] = ip[3];
			Session.PacketRouterAddressTranslate.Set_Address(net, node, 0);
			Session.PacketRouterAddressTranslate.Set_Port(Session.Players[0]->Address.Get_Port());
			Session.PacketRouterPort = Session.Players[0]->Address.Get_Port();
			Session.PacketRouterAddress = Session.Players[0]->Address;
			DebugString("Session.PacketRouterAddressTranslate = %s\n", Session.PacketRouterAddressTranslate.As_String(NULL));
		}
	}
	int result = CreateProcess(PacketRouterProgram, command, NULL, NULL, FALSE, CREATE_NEW_PROCESS_GROUP, NULL, NULL, &startup, &process);
	if (!result) {
		DebugString("CreateProcess failed with error %d, %s\n", GetLastError(), result);
	} else {
		RouterProcess = process.hProcess;
		DebugString("hRouterProcess = %d\n", process.hProcess);
		SetFocus(MainWindow);
		timer = 30 * TIMER_SECOND;
		result = FALSE;
		while (timer) {
			Call_Back();
			if (Ipx.Get_Lobby_Message(buffer, &length, &address, &product_id) && buffer[0] == TALK_HELLO) {
				result = TRUE;
				DebugString("Received TALK_HELLO from router\n");
				IsRouterRunning = true;
				break;
			}
		}
	}
	return(result != FALSE);
}

// FUNCTION: GAMEMD 0x006640E0
void OwnerTalkClass::Handle_Router_Messages(void)
{
	IPXAddressClass address;
	int length;
	unsigned short product_id;

	if (Frame > 0) {
		while (Ipx.Get_Lobby_Message(&LobbyMessageBuffer, &length, &address, &product_id)) {
			if (LobbyMessageBuffer.Command != TALK_ADDRESS_CHANGE) {
				DebugString("Got spurious message %d from the router\n", LobbyMessageBuffer.Command);
			} else {
				DebugString("Received change of address notification.\n");
				int id = LobbyMessageBuffer.ID;
				NetNumType net;
				NetNodeType node;
				memset(node, 0, sizeof(node));
				*(unsigned long *)node = LobbyMessageBuffer.Address;
				IPXAddressClass new_address;
				new_address.Set_Address(net, node, 0);
				OutList.Add(EventClass(PlayerPtr->HeapID, new_address, id));
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00664240
void OwnerTalkClass::Set_Address(int id, IPXAddressClass * address)
{
	NetNumType net;
	NetNodeType node;

	address->Get_Address(net, node);
	for (int i = 0; i < ConnectionList.Count(); i++) {
		if (ConnectionList[i]->ID == id) {
			ConnectionList[i]->Address = *(unsigned long *)node;
			break;
		}
	}
}

// FUNCTION: GAMEMD 0x006642A0
IPXAddressClass * OwnerTalkClass::Address_From_Name(char const * name)
{
	static IPXAddressClass address;
	NetNodeType node;

	memset(node, 0, sizeof(node));

	address.Set_Node(node);
	address.Set_Port(0);
	for (int i = 0; i < ConnectionList.Count(); i++) {
		if (stricmp(ConnectionList[i]->Name, name) == 0) {
			NetNodeType found;

			*(unsigned long *)found = ConnectionList[i]->Address;
			address.Set_Node(found);
			address.Set_Port(ConnectionList[i]->Port);
			break;
		}
	}
	return(&address);
}

// SYNTHETIC: GAMEMD 0x00664380 SYMBOL
// _$E83
// FUNCTION: GAMEMD 0x00664390
unsigned short OwnerTalkClass::Port_From_Name(char const * name)
{
	for (int i = 0; i < ConnectionList.Count(); i++) {
		if (stricmp(ConnectionList[i]->Name, name) == 0) {
			return(ConnectionList[i]->Port);
		}
	}
	return(0);
}

// FUNCTION: GAMEMD 0x006643E0
char * OwnerTalkClass::Name_From_Index(int index)
{
	if (index < ConnectionList.Count()) {
		return(ConnectionList[index]->Name);
	}
	return(NULL);
}

// FUNCTION: GAMEMD 0x00664400
void OwnerTalkClass::Set_Port(int id, unsigned short port)
{
	for (int i = 0; i < ConnectionList.Count(); i++) {
		if (ConnectionList[i]->ID == id) {
			ConnectionList[i]->Port = port;
			break;
		}
	}
}

// FUNCTION: GAMEMD 0x00664440
int OwnerTalkClass::Update_Master(void)
{
	int id = Session.FallbackHost;
	int i;

	if (id == -1) {
		for (i = 0; i < ConnectionList.Count(); i++) {
			if (ConnectionList[i]->IsActive && !ConnectionList[i]->IsMaster) {
				id = ConnectionList[i]->ID;
				ConnectionList[i]->IsMaster = true;
			}
		}
	} else {
		for (i = 0; i < ConnectionList.Count(); i++) {
			if (ConnectionList[i]->ID == id) {
				ConnectionList[i]->IsMaster = true;
			} else {
				ConnectionList[i]->IsMaster = false;
			}
		}
	}
	if (!Session.Am_I_Master(NULL) && id != -1 && id == PlayerPtr->HeapID && Session.Players.Count() > 2) {
		IPXAddressClass * address = NULL;
		NetNumType net;
		NetNodeType node;
		for (i = 0; i < Session.Players.Count(); i++) {
			if (Session.Players[i]->Player.ID == id) {
				address = &Session.Players[i]->Address;
				break;
			}
		}
		address->Get_Address(net, node);
		Start_Router(node);
	}
	return(id);
}

// FUNCTION: GAMEMD 0x00664530
void OwnerTalkClass::Send_Shutdown(void)
{
	TalkPacketType packet = {0};
	CDTimerClass<SystemTimerClass> timer;

	if (IsRouterRunning && RouterProcess != NULL) {
		packet.Command = TALK_SHUTDOWN;
		Ipx.Send_Lobby_Message(&packet, sizeof(packet), true);
		timer = 15 * TIMER_SECOND;
		while (Ipx.Lobby_Num_Send() > 0 && timer != 0) {
			Call_Back();
		}
	}
}

// FUNCTION: GAMEMD 0x00664610
bool OwnerTalkClass::Wait_For_Router_Shutdown(unsigned long ms, bool force)
{
	DebugString("Wait_For_Router_Shutdown - hRouterProcess = %d\n", RouterProcess);
	if (RouterProcess != NULL) {
		if (WaitForMultipleObjects(1, &RouterProcess, FALSE, ms) == WAIT_TIMEOUT) {
			if (!force) {
				return(false);
			}
			DebugString("***Router process still running - shutting it down***\n");
			BOOL result = TerminateProcess(RouterProcess, 0);
			if (!result) {
				DebugString("Failed to shut down router - error code %d - %s\n", GetLastError(), result);
			} else {
				RouterProcess = NULL;
			}
			return(result ? true : false);
		}
		DebugString("Router not running\n");
		RouterProcess = NULL;
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006646C0
void OwnerTalkClass::Send_Remove_Player(int id)
{
	TalkPacketType packet = {0};

	for (int i = 0; i < ConnectionList.Count(); i++) {
		ConnectionListStruct * entry = ConnectionList[i];
		if (entry->ID == id) {
			entry->IsActive = false;
			entry->IsMaster = false;
		}
	}
	if (IsRouterRunning) {
		packet.Command = TALK_REMOVE_PLAYER;
		packet.Param = id;
		DebugString("Sending TALK_REMOVE_PLAYER to router\n");
		Ipx.Send_Lobby_Message(&packet, sizeof(packet), true);
	}
}

// FUNCTION: GAMEMD 0x00664750
void OwnerTalkClass::Send_Port_Blitz(char port)
{
	TalkPacketType packet = {0};

	if (IsRouterRunning) {
		packet.Command = TALK_PORT_BLITZ;
		packet.Param = port;
		DebugString("Sending TALK_PORT_BLITZ to router\n");
		Ipx.Send_Lobby_Message(&packet, sizeof(packet), true);
	}
}

// TEMPLATE: GAMEMD 0x006647B0
// ?Clear@?$DynamicVectorClass@PAUConnectionListStruct@OwnerTalkClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x006647E0
// ?ID@?$DynamicVectorClass@PAUConnectionListStruct@OwnerTalkClass@@@@UAEHPBQAUConnectionListStruct@OwnerTalkClass@@@Z
// TEMPLATE: GAMEMD 0x00664800
// ?GetItem@?$VectorClass@PAUConnectionListStruct@OwnerTalkClass@@@@UBEPAUConnectionListStruct@OwnerTalkClass@@H@Z

// TEMPLATE: GAMEMD 0x00664810
// ??8?$VectorClass@PAUConnectionListStruct@OwnerTalkClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x00664850
// ?Resize@?$VectorClass@PAUConnectionListStruct@OwnerTalkClass@@@@UAE_NHPBQAUConnectionListStruct@OwnerTalkClass@@@Z
// TEMPLATE: GAMEMD 0x00664900
// ?Clear@?$VectorClass@PAUConnectionListStruct@OwnerTalkClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x00664930
// ?ID@?$VectorClass@PAUConnectionListStruct@OwnerTalkClass@@@@UAEHABQAUConnectionListStruct@OwnerTalkClass@@@Z
// TEMPLATE: GAMEMD 0x00664970
// ?ID@?$VectorClass@PAUConnectionListStruct@OwnerTalkClass@@@@UAEHPBQAUConnectionListStruct@OwnerTalkClass@@@Z
// TEMPLATE: GAMEMD 0x00664990
// ?Resize@?$DynamicVectorClass@PAUConnectionListStruct@OwnerTalkClass@@@@UAE_NHPBQAUConnectionListStruct@OwnerTalkClass@@@Z
// TEMPLATE: GAMEMD 0x00664A40
// ?ID@?$DynamicVectorClass@PAUConnectionListStruct@OwnerTalkClass@@@@UAEHABQAUConnectionListStruct@OwnerTalkClass@@@Z
// SYNTHETIC: GAMEMD 0x00664A70
// ??_G?$VectorClass@PAUConnectionListStruct@OwnerTalkClass@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00664AC0
// ??_G?$DynamicVectorClass@PAUConnectionListStruct@OwnerTalkClass@@@@UAEPAXI@Z
