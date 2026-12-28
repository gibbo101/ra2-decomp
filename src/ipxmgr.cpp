// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "geometry.h"

#include "ipxmgr.h"

#include "_surface.h"
#include "dbgprint.h"
#include "dialog.h"
#include "globals.h"
#include "house.h"
#include "queue.h"
#include "scheme.h"
#include "session.h"
#include "stimer.h"
#include "stringtable.h"
#include "surface.h"
#include "vector.h"
#include "wspipx.h"
#include "wsproto.h"

void __fastcall WideToCharString(char * dest, wchar_t const * src, int count);

// SYNTHETIC: GAMEMD 0x005406E0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00540710 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00540730 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x00540750 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x00540770 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x00540790 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x005407B0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x005407F0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00540820 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00540850 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x00540880 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x00540890 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x005408B0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x005408D0 SYMBOL
// _$E52

void __cdecl DebugString(char const * format, ...);

#include "ownertalk.h"
#include "ipxchan.hh"

extern int PacketRouterLocalPort;

// FUNCTION: GAMEMD 0x005408F0
IPXManagerClass::IPXManagerClass (int glb_maxlen, int pvt_maxlen,
	int glb_num_packets, int pvt_num_packets, unsigned short socket,
	unsigned short product_id)
{
	int i;

	if ( PacketTransport ) {
		delete  PacketTransport;
		PacketTransport = NULL;
	}
	PacketTransport = new IPXInterfaceClass;

	if ( PacketTransport->Init() ){
		IPXStatus = 1;
	}else{
		IPXStatus = 0;
	}
	delete PacketTransport;
	PacketTransport = NULL;

	Listening = 0;

	Glb_MaxPacketLen = glb_maxlen;
	Glb_NumPackets = glb_num_packets;
	Pvt_MaxPacketLen = pvt_maxlen;
	Pvt_NumPackets = pvt_num_packets;
	Lobby_MaxPacketLen = glb_maxlen;
	Lobby_NumPackets = pvt_num_packets;

	ProductID = product_id;

	Socket = (unsigned short)( (((unsigned int)socket & 0x00ff) << 8) |
		(((unsigned int)socket & 0xff00) >> 8));

	ConnectionNum = 0;

	NumConnections = 0;
	CurConnection = 0;
	for (i = 0; i < CONNECT_MAX; i++) {
		Connection[i] = 0;
	}
	GlobalChannel = 0;
	LobbyChannel = NULL;
	MulticastChannel = NULL;

	SendOverflows = 0;
	ReceiveOverflows = 0;
	BadConnection = CONNECTION_NONE;

	RetryDelta = 2;
	MaxRetries = -1;
	Timeout = 60;
}

// FUNCTION: GAMEMD 0x005409F0
IPXManagerClass::~IPXManagerClass(void)
{
	int i;

	if (Listening) {
		IPXConnClass::Stop_Listening();
		Listening = 0;
	}

	if (GlobalChannel) {
		delete GlobalChannel;
		GlobalChannel = 0;
	}
	if (LobbyChannel) {
		delete LobbyChannel;
		LobbyChannel = NULL;
	}
	if (MulticastChannel) {
		delete MulticastChannel;
		MulticastChannel = NULL;
	}
	for (i = 0; i < NumConnections; i++) {
		delete Connection[i];
		Connection[i] = 0;
	}
	NumConnections = 0;
}

// FUNCTION: GAMEMD 0x00540A80
int IPXManagerClass::Init(void)
{
	int i;

	DebugString("**** IPXManagerClass::Init ***\n");
	if (PacketTransport) {
		PacketTransport->Discard_In_Buffers();
		PacketTransport->Discard_Out_Buffers();
	}

	if (Session.Type != GAME_INTERNET) {
		if (!IPXStatus) {
			return(0);
		}
		if (Listening) {
			IPXConnClass::Stop_Listening();
			Listening = 0;
		}
	} else {
		IPXStatus = 1;
	}

	if (GlobalChannel) {
		delete GlobalChannel;
		GlobalChannel = 0;
	}
	if (LobbyChannel) {
		delete LobbyChannel;
		LobbyChannel = NULL;
	}
	if (MulticastChannel) {
		delete MulticastChannel;
		MulticastChannel = NULL;
	}
	for (i = 0; i < NumConnections; i++) {
		delete Connection[i];
		Connection[i] = 0;
	}
	NumConnections = 0;

	GlobalChannel = new IPXGlobalConnClass (Glb_NumPackets, Glb_NumPackets * 2,
		Glb_MaxPacketLen, ProductID, 0x1236);
	if (!GlobalChannel) {
		return(0);
	}
	GlobalChannel->Init();
	GlobalChannel->Set_Retry_Delta (RetryDelta);
	GlobalChannel->Set_Max_Retries (MaxRetries);
	GlobalChannel->Set_TimeOut (Timeout);

	LobbyChannel = new IPXGlobalConnClass (Lobby_NumPackets, Lobby_NumPackets * 2,
		Lobby_MaxPacketLen, ProductID, 0xCDEF);
	if (!LobbyChannel) {
		return(0);
	}
	LobbyChannel->Init();
	LobbyChannel->Set_Retry_Delta (RetryDelta);
	LobbyChannel->Set_Max_Retries (MaxRetries);
	LobbyChannel->Set_TimeOut (Timeout);

	IPXConnClass::Configure(Socket, ConnectionNum,
		FirstHeaderBuf, SendHeader, FirstDataBuf, SendBuf, PacketLen);

	if (PacketTransport == NULL) {
		return(0);
	}

	if (Session.Type != GAME_INTERNET) {
		if (!IPXConnClass::Start_Listening()) return(0);
	}
	Listening = 1;

	return(1);
}

// FUNCTION: GAMEMD 0x00540C50
int IPXManagerClass::Is_IPX(void)
{
	return(IPXStatus);
}

// FUNCTION: GAMEMD 0x00540C60
void IPXManagerClass::Set_Timing (unsigned int retrydelta,
	unsigned int maxretries, unsigned int timeout, bool set_external)
{
	int i;

	RetryDelta = retrydelta;
	MaxRetries = maxretries;
	Timeout = timeout;

	DebugString("IPX Manager: RetryDelta = %d\n", retrydelta);
	DebugString("MaxAhead is %d\n", Session.MaxAhead);

	if (set_external) {
		Set_External_Timing(RetryDelta, MaxRetries, Timeout);
	}

	for (i = 0; i < NumConnections; i++) {
		Connection[i]->Set_Retry_Delta (RetryDelta);
		Connection[i]->Set_Max_Retries (MaxRetries);
		Connection[i]->Set_TimeOut (Timeout);
	}

	if (MulticastChannel) {
		MulticastChannel->Set_Retry_Delta (RetryDelta);
		MulticastChannel->Set_Max_Retries (MaxRetries);
		MulticastChannel->Set_TimeOut (Timeout);
	}
}

// FUNCTION: GAMEMD 0x00540D10
void IPXManagerClass::Set_External_Timing (unsigned int retrydelta,
	unsigned int maxretries, unsigned int timeout)
{
	if (GlobalChannel) {
		GlobalChannel->Set_Retry_Delta (retrydelta);
		GlobalChannel->Set_Max_Retries (maxretries);
		GlobalChannel->Set_TimeOut (timeout);
	}
}

// FUNCTION: GAMEMD 0x00540D40
void IPXManagerClass::Save_Timing(void)
{
	if (GlobalChannel) {
		SavedRetryDelta = GlobalChannel->Retry_Delta();
		SavedMaxRetries = GlobalChannel->Max_Retries();
		SavedTimeout = GlobalChannel->Time_Out();
	}
}

// FUNCTION: GAMEMD 0x00540D60
void IPXManagerClass::Restore_Timing(void)
{
	if (GlobalChannel) {
		GlobalChannel->Set_Retry_Delta (SavedRetryDelta);
		GlobalChannel->Set_Max_Retries (SavedMaxRetries);
		GlobalChannel->Set_TimeOut (SavedTimeout);
	}
}

// FUNCTION: GAMEMD 0x00540D80
void IPXManagerClass::Set_Lobby_Timing(unsigned int retrydelta,
	unsigned int maxretries, unsigned int timeout)
{
	if (LobbyChannel) {
		LobbyChannel->Set_Retry_Delta (retrydelta);
		LobbyChannel->Set_Max_Retries (maxretries);
		LobbyChannel->Set_TimeOut (timeout);
	}
	if (MulticastChannel) {
		MulticastChannel->Set_Retry_Delta (retrydelta);
		MulticastChannel->Set_Max_Retries (maxretries);
		MulticastChannel->Set_TimeOut (timeout);
	}
}

// FUNCTION: GAMEMD 0x00540DC0
int IPXManagerClass::Create_Connection(int id, wchar_t *name,
	IPXAddressClass *address)
{
	if (!IPXStatus) {
		return(0);
	}

	if (NumConnections==CONNECT_MAX) {
		return(0);
	}

	Connection[NumConnections] = new IPXConnClass(Pvt_NumPackets,
		Pvt_NumPackets, Pvt_MaxPacketLen, ProductID, address, id, name, 0);
	if (!Connection[NumConnections]) {
		return(0);
	}

	Connection[NumConnections]->Init ();
	Connection[NumConnections]->Set_Retry_Delta (RetryDelta);
	Connection[NumConnections]->Set_Max_Retries (MaxRetries);
	Connection[NumConnections]->Set_TimeOut (Timeout);

	NumConnections++;

	return(1);
}

// FUNCTION: GAMEMD 0x00540E70
int IPXManagerClass::Create_Multicast_Connection(void)
{
	if (!IPXStatus) {
		return(0);
	}

	MulticastChannel = new IPXConnClass(Pvt_NumPackets,
		Pvt_NumPackets, Pvt_MaxPacketLen, ProductID,
		&Session.Players[0]->Address, -1, Narrow_To_Wide("Multicast"));
	if (!MulticastChannel) {
		return(0);
	}

	MulticastChannel->Init ();
	MulticastChannel->Set_Retry_Delta (RetryDelta);
	MulticastChannel->Set_Max_Retries (MaxRetries);
	MulticastChannel->Set_TimeOut (Timeout);
	return(1);
}

// FUNCTION: GAMEMD 0x00540F00
int IPXManagerClass::Delete_Connection(int id)
{
	int i,j;

	if (!IPXStatus) {
		return(0);
	}

	if (NumConnections==0) {
		return(0);
	}

	for (i = 0; i < NumConnections; i++) {
		if (Connection[i]->ID==id) {
			delete Connection[i];

			for (j = i; j < NumConnections - 1; j++) {
				Connection[j] = Connection[j+1];
			}

			NumConnections--;
			if (CurConnection >= NumConnections)
				CurConnection = 0;
			return(1);
		}
	}

	return(0);
}

// FUNCTION: GAMEMD 0x00540F90
int IPXManagerClass::Num_Connections(void)
{
	return NumConnections;
}

// FUNCTION: GAMEMD 0x00540FA0
int IPXManagerClass::Connection_ID(int index)
{
	if (index >= 0 && index < NumConnections) {
		return Connection[index]->ID;
	}
	return CONNECTION_NONE;
}

// FUNCTION: GAMEMD 0x00540FC0
wchar_t *IPXManagerClass::Connection_Name(int id)
{
	int i;

	for (i = 0; i < NumConnections; i++) {
		if (Connection[i]->ID == id) {
			return Connection[i]->Name;
		}
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x00541000
IPXAddressClass * IPXManagerClass::Connection_Address(int id)
{
	int i;

	for (i = 0; i < NumConnections; i++) {
		if (Connection[i]->ID == id) {
			return &Connection[i]->Address;
		}
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x00541040
int IPXManagerClass::Connection_Index(int id)
{
	int i;

	for (i = 0; i < NumConnections; i++) {
		if (Connection[i]->ID == id) {
			return i;
		}
	}
	return CONNECTION_NONE;
}

// FUNCTION: GAMEMD 0x00541070
int IPXManagerClass::Index_Of_Connection(IPXConnClass * connection)
{
	int i;

	for (i = 0; i < NumConnections; i++) {
		if (Connection[i] == connection) {
			return i;
		}
	}
	if (connection == MulticastChannel) {
		return CONNECTION_MULTICAST;
	}
	if (connection == LobbyChannel) {
		return CONNECTION_LOBBY;
	}
	if (connection == GlobalChannel) {
		return CONNECTION_GLOBAL;
	}
	return CONNECTION_NONE;
}

// FUNCTION: GAMEMD 0x005410C0
void IPXManagerClass::Set_Connection_Parms(int index, int id, wchar_t *name)
{
	if (index >= NumConnections)
		return;

	Connection[index]->ID = id;
	wcscpy(Connection[index]->Name, name);
}

// FUNCTION: GAMEMD 0x005410F0
int IPXManagerClass::Send_Global_Message(void *buf, int buflen, int ack_req,
	IPXAddressClass *address, unsigned short port, int packet_id)
{
	int rc;

	if (!IPXStatus || !Listening) return 0;

	if (ack_req != 0 && (address == NULL || address->Is_Broadcast())) {
		ack_req = 0;
	}

	rc = GlobalChannel->Send_Packet(buf, buflen, address, ack_req, port, packet_id);
	if (!rc) {
		SendOverflows++;
		DebugString("Send overflow %d\n", SendOverflows);
	}
	return rc;
}

// FUNCTION: GAMEMD 0x00541170
int IPXManagerClass::Send_Global_Message_To_Player(void *buf, int buflen, int ack_req, int id)
{
	int i;
	unsigned short port;
	int count = Session.Players.Count();
	NodeNameType **players = &Session.Players[0];

	if (count && players[0]->Player.ID == id) return 0;
	for (i = 1; i < count; i++) {
		if (players[i]->Player.ID == id) {
			IPXAddressClass address = players[i]->Address;
			port = Session.PlayerPorts[i];

			return Send_Global_Message(buf, buflen, ack_req, &address, port, 0);
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x00541260
int IPXManagerClass::Send_Global_Message_To_Name(void *buf, int buflen, int ack_req, wchar_t *name)
{
	int i;
	unsigned short port;

	if (Session.Players.Count() && wcsicmp(Session.Players[0]->Name, name) == 0) return 0;
	for (i = 1; i < Session.Players.Count(); i++) {
		if (wcsicmp(Session.Players[i]->Name, name) == 0) {
			IPXAddressClass address = Session.Players[i]->Address;
			port = Session.PlayerPorts[i];

			return Send_Global_Message(buf, buflen, ack_req, &address, port, 0);
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x00541370
int IPXManagerClass::Get_Global_Message(void *buf, int *buflen,
	IPXAddressClass *address, unsigned short *product_id)
{
	if (!IPXStatus || !Listening) return 0;

	return GlobalChannel->Get_Packet(buf, buflen, address, product_id);
}

// FUNCTION: GAMEMD 0x005413B0
int IPXManagerClass::Peek_Global_Message(int index, int buf, int buflen, int address, int product_id, int packet_id)
{
	if (!IPXStatus || !Listening) return 0;

	return GlobalChannel->Peek_Packet(index, buf, buflen, address, product_id, packet_id);
}

// FUNCTION: GAMEMD 0x005413F0
void IPXManagerClass::Mark_Global_Message_Read(int index)
{
	if (!IPXStatus || !Listening) return;

	GlobalChannel->Mark_Packet_Read(index);
}

// FUNCTION: GAMEMD 0x00541410
int IPXManagerClass::Send_Lobby_Message(void *buf, int buflen, bool ack_req)
{
	int rc;

	if (!IPXStatus || !Listening || !LobbyChannel) return 0;

	rc = LobbyChannel->Send_Packet(buf, buflen, &LobbyChannel->Address, ack_req, 0, 0);
	if (!rc) {
		SendOverflows++;
		DebugString("Send overflow %d\n", SendOverflows);
	}
	return rc;
}

// FUNCTION: GAMEMD 0x00541480
int IPXManagerClass::Get_Lobby_Message(void *buf, int *buflen,
	IPXAddressClass *address, unsigned short *product_id)
{
	if (!IPXStatus || !Listening) return 0;

	return LobbyChannel->Get_Packet(buf, buflen, address, product_id);
}

// FUNCTION: GAMEMD 0x005414C0
int IPXManagerClass::Send_Private_Message(void *buf, int buflen, int ack_req,
	int conn_id)
{
	int i;
	int connect_idx;

	if (!IPXStatus || !Listening || (NumConnections == 0)) {
		return 0;
	}

	if (conn_id == CONNECTION_NONE) {
		if (Session.Type == GAME_INTERNET && Session.ViaPacketRouter) {
			if (MulticastChannel->Queue->Num_Send() >= MulticastChannel->Queue->Max_Send()) {
				SendOverflows++;
				return 0;
			}
			return MulticastChannel->Send_Packet(buf, buflen, ack_req, 0xff);
		}

		for (i = 0; i < NumConnections; i++) {
			if (Connection[i]->Queue->Num_Send() == Connection[i]->Queue->Max_Send()) {
				SendOverflows++;
				return 0;
			}
		}

		for (i = 0; i < NumConnections; i++) {
			Connection[i]->Send_Packet(buf, buflen, ack_req, 0);
		}
		return 1;
	}

	connect_idx = Connection_Index(conn_id);
	if (connect_idx == CONNECTION_NONE) {
		SendOverflows++;
		return 0;
	}
	if (Connection[connect_idx]->Queue->Num_Send() == Connection[connect_idx]->Queue->Max_Send()) {
		SendOverflows++;
		return 0;
	}
	Connection[connect_idx]->Send_Packet(buf, buflen, ack_req, 0);
	return 1;
}

// FUNCTION: GAMEMD 0x005415F0
int IPXManagerClass::Get_Private_Message(void *buf, int *buflen, int *conn_id)
{
	int i;
	int rc;
	int c_id;

	if (!IPXStatus || !Listening || (NumConnections == 0)) {
		return 0;
	}

	if (CurConnection >= NumConnections) {
		CurConnection = 0;
	}

	for (i = 0; i < NumConnections; i++) {
		rc = Connection[CurConnection]->Get_Packet(buf, buflen);
		c_id = Connection[CurConnection]->ID;

		CurConnection++;
		if (CurConnection >= NumConnections) {
			CurConnection = 0;
		}

		if (rc) {
			(*conn_id) = c_id;
			return 1;
		}
	}

	return 0;
}

// FUNCTION: GAMEMD 0x00541680
bool IPXManagerClass::Forward_Router_Packet(CommHeaderType *packet, void *buf, int buflen,
	char *from, unsigned short port)
{
	static unsigned long loopback[2] = {0, htonl(INADDR_LOOPBACK)};

	if (Session.Type == GAME_INTERNET && Session.ViaPacketRouter && OwnerTalk.RouterProcess) {
		if (packet->ForwardPort == PacketRouterLocalPort) {
			packet->ForwardPort = port;
			memcpy(&packet->ForwardAddress, from + 4, sizeof(packet->ForwardAddress));
			DebugString("Forwarding packet from %s ; %d to forwarder\n", ((IPXAddressClass *)from)->As_String(NULL), port);
			PacketTransport->WriteTo(buf, buflen, loopback, 12, false, true, PacketRouterLocalPort);
			return true;
		}
		if (packet->ForwardPort) {
			NetNodeType node;
			Session.Players[0]->Address.Get_Node(node);
			if (memcmp(node, &packet->ForwardAddress, sizeof(packet->ForwardAddress)) == 0 && Session.PlayerPorts[0] == packet->ForwardPort) {
				DebugString("Packet is supposed to be forwarded to us - just adding it to our queue\n");
				return false;
			}
			if (packet->ForwardAddress) {
				unsigned short oldport = packet->ForwardPort;
				IPXAddressClass address;
				NetNodeType dest;
				memcpy(dest, &packet->ForwardAddress, sizeof(packet->ForwardAddress));
				address.Set_Node(dest);
				address.Set_Port(oldport);
				packet->ForwardPort = 0;
				memset(&packet->ForwardAddress, 0, sizeof(packet->ForwardAddress));
				DebugString("Forwarding packet from router to %s\n", address.As_String(NULL));
				PacketTransport->WriteTo(buf, buflen, &address, 12, false, true, oldport);
				return true;
			}
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00541820
int IPXManagerClass::Service(void)
{
	int rc = 1;
	int i;
	CommHeaderType *packet;
	int packetlen;
	IPXAddressClass address;
	unsigned short port;

	unsigned char temp_receive_buffer[1024];
	int temp_receive_buffer_len;
	int temp_address_len;
	char temp_address[128];
	char name[22];

	if (PacketTransport) {

		do {
			temp_receive_buffer_len = sizeof(temp_receive_buffer);
			temp_address_len = sizeof(temp_address);
			port = 0;
			packetlen = PacketTransport->Read(temp_receive_buffer, temp_receive_buffer_len, temp_address, temp_address_len, port);
			if (packetlen) {
				CurDataBuf = (char *)temp_receive_buffer;
				address = *((IPXAddressClass *)temp_address);

				packet = (CommHeaderType *)CurDataBuf;
				if (packet->MagicNumber == GlobalChannel->Magic_Num()) {

					if (Forward_Router_Packet(packet, temp_receive_buffer, packetlen, temp_address, port)) {
						continue;
					}

					if (!GlobalChannel->Receive_Packet(packet, packetlen, &address, port)) {
						// A zero length ends the receive loop.
						packetlen = 0;
						ReceiveOverflows++;
						DebugString("GlobalChannel recive buffer overflow %d\n", ReceiveOverflows);
						continue;
					}

					if (Session.Type == GAME_INTERNET && Session.UsePacketRouter) {
						bool known = false;
						for (i = 0; i < Session.Players.Count(); i++) {
							if (Session.Players[i]->Address.Is_Same_Node(address) && Session.PlayerPorts[i] == port) {
								known = true;
								break;
							}
						}
						if (!known && Session.Players.Count()) {
							DebugString("NAT Alert - port number fiddling detected!\n");
							if (packetlen >= sizeof(GlobalHeaderType) && packet->Code != ConnectionClass::PACKET_ACK && packetlen >= 0x3FU) {
								GlobalPacketType *gpacket = (GlobalPacketType *)(CurDataBuf + sizeof(GlobalHeaderType));
								if (gpacket->Command == NET_IM_STILL_HERE || gpacket->Command == NET_PORT_PROBE || gpacket->Command == NET_PING) {
									memset(name, 0, sizeof(name));
									strncpy(name, gpacket->Name, MPLAYER_NAME_MAX);
									for (i = 0; i < Session.Players.Count(); i++) {
										wchar_t const *player_name = Session.Players[i]->Name;
										if (stricmp(Wide_To_Narrow(player_name), name) == 0) {
											if (Session.Players[i]->Address.Is_Same_Node(address) && Session.Players[i]->Address.Get_Port() == port) {
												break;
											}
											DebugString("Player %s is having his port translated to %d\n", name, port);
											unsigned short oldport = Session.PlayerPorts[i];
											Session.PlayerPorts[i] = port;
											OwnerTalk.Set_Port(Session.Players[i]->Player.ID, port);
											GlobalChannel->Discard_Packets_To(&address, oldport);
											GlobalChannel->Discard_Packets_To(&address, Session.Players[i]->Address.Get_Port());
											Session.Players[i]->Address = address;
											Session.Players[i]->Address.Set_Port(port);
											OwnerTalk.Set_Address(Session.Players[i]->Player.ID, &Session.Players[i]->Address);
											Session.Slots[Session.Player_To_Slot(i)]->Address = address;
											Session.Slots[Session.Player_To_Slot(i)]->Address.Set_Port(port);

											for (int j = 0; j < NumConnections; j++) {
												wchar_t const *conn_name = Connection[j]->Name;
												if (stricmp(Wide_To_Narrow(conn_name), name) == 0) {
													Connection[j]->Address = address;
													Connection[j]->Address.Set_Port(port);
													DebugString("Set address for connection %d to %s\n", j, Connection[j]->Address.As_String(NULL));
													break;
												}
											}

											if (!Session.NetOpen && NumConnections) {
												if (Houses.Count() > Session.Players[i]->Player.ID && Session.Am_I_Master(Houses[Session.Players[i]->Player.ID])) {
													DebugString("Frame %d, Router apparently changed address from %s to %s\n", Frame, MulticastChannel->Address.As_String(NULL), address.As_String(NULL));
													MulticastChannel->Address = address;
													MulticastChannel->Address.Set_Port(port);
													Session.HostAddress = address;
													Session.HostAddress.Set_Port(port);
													Session.PacketRouterAddress = address;
													Session.PacketRouterAddress.Set_Port(port);
													Session.PacketRouterPort = port;
												}
											}
											break;
										}
									}
								}
							}
						}
					}
				} else if (packet->MagicNumber == LobbyChannel->Magic_Num()) {
					if (Session.ViaPacketRouter) {
						if (!LobbyChannel->Receive_Packet(packet, packetlen, &address, 0)) {
							packetlen = 0;
							ReceiveOverflows++;
							DebugString("RouterChannel recive buffer overflow %d\n", ReceiveOverflows);
						}
					}
				} else if (packet->MagicNumber == ProductID) {

					if (Forward_Router_Packet(packet, temp_receive_buffer, packetlen, temp_address, port)) {
						continue;
					}

					bool found_address = false;
					if (Session.ViaPacketRouter && packet->DestSet == 0xFF) {
						found_address = true;
						if (packet->Code == ConnectionClass::PACKET_ACK) {
							MulticastChannel->Receive_Packet(packet, packetlen);
						} else if (NumConnections > 0) {
							switch (packet->Code) {
								case ConnectionClass::PACKET_DATA_ACK:
									DebugString("Adding DATA_ACK packet %d from %s ; %d to multicast queue\n", packet->PacketID, address.As_String(NULL), port);
									break;
								case ConnectionClass::PACKET_DATA_NOACK:
									DebugString("Adding DATA_NOACK packet %d from %s ; %d to multicast queue\n", packet->PacketID, address.As_String(NULL), port);
									break;
								case ConnectionClass::PACKET_ACK:
									DebugString("Adding ACK packet %d from %s ; %d to multicast queue\n", packet->PacketID, address.As_String(NULL), port);
									break;
								default:
									DebugString("Adding ??? packet %d from %s ; %d to multicast queue\n", packet->PacketID, address.As_String(NULL), port);
									break;
							}
							if (!Connection[0]->Receive_Packet(packet, packetlen)) {
								packetlen = 0;
								ReceiveOverflows++;
								DebugString("Receive buffer overflow %d\n", ReceiveOverflows);
							}
						}
					} else {
						for (i = 0; i < NumConnections; i++) {
							if ((Session.ViaPacketRouter && OwnerTalk.Mask_From_ID(Connection[i]->ID) == packet->DestSet) ||
								(!Session.ViaPacketRouter && Connection[i]->Address == address)) {
								found_address = true;
								break;
							}
						}
						if (found_address) {
							if (!Connection[i]->Receive_Packet(packet, packetlen)) {
								packetlen = 0;
								ReceiveOverflows++;
								DebugString("Reecive buffer overflow %d\n", ReceiveOverflows);
							}
						}
					}

					if (found_address && Session.Type == GAME_INTERNET && Session.ViaPacketRouter && address != MulticastChannel->Address) {
						for (i = 1; i < Session.Players.Count(); i++) {
							if (Session.Players[i]->Address.Is_Same_Node(MulticastChannel->Address) &&
								Session.Am_I_Master(Houses[Session.Players[i]->Player.ID])) {
								DebugString("Frame %d, Router apparently changed address from %s to %s\n", Frame, MulticastChannel->Address.As_String(NULL), address.As_String(NULL));
								Session.Players[i]->Address = address;
								MulticastChannel->Address = address;
								Session.HostAddress = address;
								Session.PacketRouterAddress = address;
								OwnerTalk.Set_Address(Session.Players[i]->Player.ID, &address);
							}
						}
					}
					if (!found_address) {
						if (Session.Type == GAME_INTERNET && !ScenarioInit) {
							if (Frame > 8 && !Session.ViaPacketRouter && packetlen > 15U) {
								if (packet->Code == ConnectionClass::PACKET_DATA_NOACK) {
									EventClass *event = (EventClass *)(((char *)packet) + sizeof(CommHeaderType));
									if (event->Type == EventClass::FRAMESYNC) {
										int id = event->ID;
										for (int k = 1; k < Session.Players.Count(); k++) {
											if (Session.Players[k]->Player.ID == id) {
												Session.Players[k]->Address = address;
												if (Connection_Index(id) != CONNECTION_NONE) {
													Connection[Connection_Index(id)]->Address = address;
												}
												break;
											}
										}
									}
								}
							}
						}
					}
				}
			}
		} while (packetlen);

	}

	if (GlobalChannel && PacketTransport) {
		if (!GlobalChannel->Service()) {
			GlobalChannel->Discard_Undeliverable_Packets();
			rc = 0;
		}
	}
	if (Session.ViaPacketRouter && LobbyChannel) {
		if (!LobbyChannel->Service()) {
			LobbyChannel->Discard_Undeliverable_Packets();
			rc = 0;
		}
		if (!Session.IsChangingMaster) {
			OwnerTalk.Handle_Router_Messages();
		}
	}
	if (Session.ViaPacketRouter && MulticastChannel) {
		if (!MulticastChannel->Service()) {
			DebugString("Multicast channel has gone bad\n");
			rc = 0;
		}
	}
	if (PacketTransport) {
		for (i = 0; i < NumConnections; i++) {
			if (!Connection[i]->Service()) {
				rc = 0;
				BadConnection = Connection[i]->ID;
				DebugString("Error - Connection %d has gone bad\n", BadConnection);
			}
		}
	}

	if (rc) {
		BadConnection = CONNECTION_NONE;
	}

	return(rc);
}

// FUNCTION: GAMEMD 0x00542280
void IPXManagerClass::Set_Connection_Address(int id, IPXAddressClass *address)
{
	int index = Connection_Index(id);

	if (index != CONNECTION_NONE && index < NumConnections) {
		Connection[index]->Address = *address;
	}
}

// FUNCTION: GAMEMD 0x005422C0
int IPXManagerClass::Get_Bad_Connection(void)
{
	return BadConnection;
}

// FUNCTION: GAMEMD 0x005422D0
int IPXManagerClass::Global_Num_Send(void)
{
	if (!IPXStatus || !Listening) return 0;

	return GlobalChannel->Queue->Num_Send();
}

// FUNCTION: GAMEMD 0x005422F0
int IPXManagerClass::Global_Num_Receive(void)
{
	if (!IPXStatus || !Listening) return 0;

	return GlobalChannel->Queue->Num_Receive();
}

// FUNCTION: GAMEMD 0x00542310
int IPXManagerClass::Lobby_Num_Send(void)
{
	if (!IPXStatus || !Listening || !LobbyChannel) return 0;

	return LobbyChannel->Queue->Num_Send();
}

// FUNCTION: GAMEMD 0x00542330
int IPXManagerClass::Lobby_Num_Receive(void)
{
	if (!IPXStatus || !Listening || !LobbyChannel) return 0;

	return LobbyChannel->Queue->Num_Receive();
}

// FUNCTION: GAMEMD 0x00542350
int IPXManagerClass::Private_Num_Send(int id)
{
	int i;
	int maxnum;

	if (!IPXStatus || !Listening || (NumConnections==0)) {
		return(0);
	}

	if (id != CONNECTION_NONE) {
		i = Connection_Index(id);
		if (i != CONNECTION_NONE) {
			return(Connection[i]->Queue->Num_Send());
		}
		else {
			return(0);
		}
	}
	else {
		maxnum = 0;
		for (i = 0; i < NumConnections; i++) {
			if (Connection[i]->Queue->Num_Send() > maxnum) {
				maxnum = Connection[i]->Queue->Num_Send();
			}
		}
		return(maxnum);
	}
}

// FUNCTION: GAMEMD 0x005423C0
int IPXManagerClass::Private_Num_Receive(int id)
{
	int i;
	int maxnum;

	if (!IPXStatus || !Listening || (NumConnections==0)) {
		return(0);
	}

	if (id != CONNECTION_NONE) {
		i = Connection_Index(id);
		if (i != CONNECTION_NONE) {
			return(Connection[i]->Queue->Num_Receive());
		}
		else {
			return(0);
		}
	}
	else {
		maxnum = 0;
		for (i = 0; i < NumConnections; i++) {
			if (Connection[i]->Queue->Num_Receive() > maxnum) {
				maxnum = Connection[i]->Queue->Num_Receive();
			}
		}
		return(maxnum);
	}
}

// FUNCTION: GAMEMD 0x00542430
void IPXManagerClass::Set_Socket(unsigned short socket)
{
	Socket = (unsigned short)( (((unsigned int)socket & 0x00ff) << 8) |
		(((unsigned int)socket & 0xff00) >> 8));
}

// FUNCTION: GAMEMD 0x00542450
unsigned int IPXManagerClass::Response_Time(void)
{
	unsigned int resp;
	unsigned int maxresp = 0;
	int i;

	for (i = 0; i < NumConnections; i++) {
		resp = Connection[i]->Queue->Avg_Response_Time();
		if (resp > maxresp) {
			maxresp = resp;
		}
	}

	if (MulticastChannel) {
		resp = MulticastChannel->Queue->Avg_Response_Time();
		if (resp > maxresp) {
			maxresp = resp;
		}
	}

	return(maxresp);
}

// FUNCTION: GAMEMD 0x005424A0
unsigned int IPXManagerClass::Avg_Response_Time(int index)
{
	return(Connection[index]->Queue->Avg_Response_Time());
}

// FUNCTION: GAMEMD 0x005424C0
unsigned int IPXManagerClass::Global_Response_Time(void)
{
	if (GlobalChannel) {
		return(GlobalChannel->Queue->Avg_Response_Time());
	}
	else {
		return(0);
	}
}

// FUNCTION: GAMEMD 0x005424E0
unsigned int IPXManagerClass::Lobby_Response_Time(void)
{
	if (LobbyChannel) {
		return(LobbyChannel->Queue->Avg_Response_Time());
	}
	else {
		return(0);
	}
}

// FUNCTION: GAMEMD 0x00542500
unsigned int IPXManagerClass::Multicast_Response_Time(void)
{
	if (MulticastChannel) {
		return(MulticastChannel->Queue->Avg_Response_Time());
	}
	else {
		return(0);
	}
}

// FUNCTION: GAMEMD 0x00542520
void IPXManagerClass::Store_Stats(void)
{
	for (int i = 0; i < NumConnections; i++) {
		HouseClass * house = Houses[Connection[i]->ID];

		if (house != NULL && house != PlayerPtr) {
			MPStatsType & stats = Session.ConnectionStats[i];
			if (stats.Name[0] == '\0') {
				::WideToCharString(stats.Name, Connection[i]->Name, -1);
				stats.Address = Connection[i]->Address;
			}

			int maxtime = Connection[i]->Queue->Max_Response_Time();
			stats.MaxRoundTrip = MAX(Session.ConnectionStats[i].MaxRoundTrip, 1000 * maxtime / TIMER_SECOND);

			unsigned int avgtime = Connection[i]->Queue->Avg_Response_Time();
			stats.MaxAvgRoundTrip = MAX(int(1000 * avgtime / TIMER_SECOND), Session.ConnectionStats[i].MaxAvgRoundTrip);

			stats.Resends = Connection[i]->Num_Resends();
			stats.Lost = Connection[i]->Num_Lost();
			stats.PercentLost = Connection[i]->Percent_Lost();
		}
	}
}

#include "dsurface.h"

extern unsigned long RouterResponseTimes[MAX_PLAYERS];

// FUNCTION: GAMEMD 0x00542620
void IPXManagerClass::Multiplayer_Debug_Print(void)
{
	wchar_t buffer[256];
	Surface * surface = CompositeSurface;

	swprintf(buffer, L"Rtry delta: %d", 1000 * RetryDelta / TIMER_SECOND);
	Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(0, 402), Fetch_Scheme_By_Name("Grey"), TBLACK, TextPrintType(TPF_NOSHADOW|TPF_EFNT));

	swprintf(buffer, L"Rtry timeout: %d", 1000 * Timeout / TIMER_SECOND);
	Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(0, 412), Fetch_Scheme_By_Name("Grey"), TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

	swprintf(buffer, L"Lat Fudge : %d", Session.LatencyFudge);
	Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(0, 422), Fetch_Scheme_By_Name("Grey"), TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

	if (SentFrameSyncTimer / TIMER_SECOND) {
		swprintf(buffer, L"FSPS : %d", SentFrameSyncCount / (SentFrameSyncTimer / TIMER_SECOND));
		Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(0, 432), Fetch_Scheme_By_Name("Grey"), TBLACK, TextPrintType(TPF_NOSHADOW|TPF_EFNT));
		if ((Frame & 0x7F) == 0x7F) {
			SentFrameSyncTimer = 0;
			SentFrameSyncCount = 0;
		}
	}

	if (Session.Type == GAME_INTERNET && Session.ViaPacketRouter) {
		swprintf(buffer, L"MC resp: %d", 1000 * Ipx.Multicast_Response_Time() / TIMER_SECOND);
		Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(0, 442), Fetch_Scheme_By_Name("Grey"), TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));
	}

	for (int i = 0; i < NumConnections; i++) {
		HouseClass * house = Houses[Connection[i]->ID];
		if (house != NULL && house != PlayerPtr) {
			int scheme = house->Scheme;
			int x = (i + 1) * 100;
			wchar_t name[200];

			swprintf(name, L"%s", Connection[i]->Name);
			Fancy_Text_Print_Wide(name, surface, &surface->Get_Rect(), &Point2D(x, 302), ColorSchemes[scheme], TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

			int avg = Connection[i]->Queue->Avg_Response_Time();
			swprintf(buffer, L"Average  : %d", 1000 * avg / TIMER_SECOND);
			Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(x, 311), ColorSchemes[scheme], TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

			int max = Connection[i]->Queue->Max_Response_Time();
			swprintf(buffer, L"Max      : %d", 1000 * max / TIMER_SECOND);
			Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(x, 319), ColorSchemes[scheme], TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

			int resends = Connection[i]->Num_Resends();
			swprintf(buffer, L"Resends  : %d", resends);
			Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(x, 327), ColorSchemes[scheme], TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

			int numlost = MAX(0, Connection[i]->Num_Lost());
			swprintf(buffer, L"Num lost : %d", numlost);
			Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(x, 335), ColorSchemes[scheme], TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

			int pcnt_lost = Connection[i]->Percent_Lost();
			swprintf(buffer, L"Pcnt lost: %d", pcnt_lost);
			Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(x, 343), ColorSchemes[scheme], TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

			int process_time = 0;
			for (int j = 0; j < Session.Players.Count(); ++j) {
				if (Connection[i]->ID == Session.Players[j]->Player.ID) {
					process_time = Session.Players[j]->Player.ProcessTime;
					break;
				}
			}
			swprintf(buffer, L"Process : %d", process_time);
			Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(x, 351), ColorSchemes[scheme], TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

			swprintf(buffer, L"Frame   : %d", -Session.PlayerLatency[i]);
			Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(x, 359), ColorSchemes[scheme], TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

			swprintf(buffer, L"Queue s/r: %d/%d", Connection[i]->Queue->Num_Send(), Connection[i]->Queue->Num_Receive());
			Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(x, 367), ColorSchemes[scheme], TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

			swprintf(buffer, L"Missed o/m: %d/%d", Connection[i]->Missed_Overall(), Connection[i]->Missed_Magic());
			Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(x, 375), ColorSchemes[scheme], TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

			if (Session.Type == GAME_INTERNET && Session.ViaPacketRouter) {
				swprintf(buffer, L"Rout resp: %d", 1000 * RouterResponseTimes[i] / TIMER_SECOND);
				Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(x, 383), ColorSchemes[scheme], TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00542EC0
void IPXManagerClass::Reset_Response_Time(bool zero)
{
	int i;

	for (i = 0; i < NumConnections; i++) {
		Connection[i]->Queue->Reset_Response_Time(zero);
	}

	if (GlobalChannel) {
		GlobalChannel->Queue->Reset_Response_Time(true);
	}
	if (LobbyChannel) {
		LobbyChannel->Queue->Reset_Response_Time(true);
	}
	if (MulticastChannel) {
		MulticastChannel->Queue->Reset_Response_Time(true);
	}
}

// FUNCTION: GAMEMD 0x00542F30
void * IPXManagerClass::Oldest_Send(void)
{
	int i,j;
	unsigned int time;
	unsigned int mintime = 0xffffffff;
	SendQueueType *send_entry;
	CommHeaderType *packet;
	void *buf = NULL;

	for (i = 0; i < NumConnections; i++) {

		send_entry = NULL;

		for (j = 0; j < Connection[i]->Queue->Num_Send(); j++) {
			send_entry = Connection[i]->Queue->Get_Send(j);
			if (send_entry) {
				packet = (CommHeaderType *)send_entry->Buffer;
				if (packet->Code == ConnectionClass::PACKET_DATA_ACK &&
					send_entry->IsACK == 0) {
					break;
				}
				else {
					send_entry = NULL;
				}
			}
		}

		if (send_entry!=NULL) {

			time = send_entry->FirstTime;

			if (time < mintime) {
				mintime = time;
				buf = send_entry->Buffer;
			}
		}
	}

	return(buf);
}

// FUNCTION: GAMEMD 0x00542FC0
void IPXManagerClass::Set_Bridge(NetNumType bridge)
{
	if (GlobalChannel) {
		GlobalChannel->Set_Bridge(bridge);
	}
}

// FUNCTION: GAMEMD 0x00542FE0
void IPXManagerClass::Configure_Debug(int index, int type_offset, int type_size,
	char **names, int namestart, int namecount)
{
	if (index == CONNECTION_NONE) {
		GlobalChannel->Queue->Configure_Debug(type_offset, type_size, names,
			namestart, namecount);
	} else if (Connection[index]) {
		Connection[index]->Queue->Configure_Debug(type_offset, type_size, names,
			namestart, namecount);
	}
}

// FUNCTION: GAMEMD 0x00543040
void IPXManagerClass::Mono_Debug_Print(int, int)
{
}

// FUNCTION: GAMEMD 0x00543050
void IPXManagerClass::Set_Lobby_Address(IPXAddressClass *address)
{
	if (LobbyChannel) {
		LobbyChannel->Address = *address;
	}
}

// FUNCTION: GAMEMD 0x00543080
void IPXManagerClass::Clear_Global_Routed(void)
{
	if (GlobalChannel) {
		GlobalChannel->IsRouted = false;
	}
}

// FUNCTION: GAMEMD 0x00543090
void IPXManagerClass::Set_Global_Routed(void)
{
	if (GlobalChannel) {
		GlobalChannel->IsRouted = true;
	}
}

// FUNCTION: GAMEMD 0x005430A0
void IPXManagerClass::Discard_Global_Packets_To(IPXAddressClass *address, unsigned short port)
{
	if (GlobalChannel) {
		GlobalChannel->Discard_Packets_To(address, port);
	}
}

// FUNCTION: GAMEMD 0x005430C0
void IPXManagerClass::Discard_Old_Global_Packets(unsigned age)
{
	if (GlobalChannel) {
		GlobalChannel->Discard_Old_Packets(age);
	}
}

// SYNTHETIC: GAMEMD 0x005430E0
// ??_GIPXManagerClass@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00543100
// ??_GConnManClass@@UAEPAXI@Z
