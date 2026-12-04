// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "netdlg.h"
#include "_map.h"
#include "_rules.h"
#include "data.h"
#include "dbgprint.h"
#include "event.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "ipxmgr.h"
#include "language\language.h"
#include "list.h"
#include "msglist.h"
#include "nulldlg.h"
#include "queue.h"
#include "rules.h"
#include "session.h"
#include "stringtable.h"
#include "wonline.h"
#include "wsproto.h"
#include <ctime>
#include <math.h>
#include "geometry.h"

extern int WestwoodOnline_Tournament;

// SYNTHETIC: GAMEMD 0x005DA4B0 SYMBOL
// _$E2

// SYNTHETIC: GAMEMD 0x005DA4D0 SYMBOL
// _$E80
// SYNTHETIC: GAMEMD 0x005DA500 SYMBOL
// _$E83
// SYNTHETIC: GAMEMD 0x005DA520 SYMBOL
// _$E86
// SYNTHETIC: GAMEMD 0x005DA540 SYMBOL
// _$E89
// SYNTHETIC: GAMEMD 0x005DA560 SYMBOL
// _$E92
// SYNTHETIC: GAMEMD 0x005DA580 SYMBOL
// _$E95
// SYNTHETIC: GAMEMD 0x005DA5A0 SYMBOL
// _$E98
// SYNTHETIC: GAMEMD 0x005DA5E0 SYMBOL
// _$E101
// SYNTHETIC: GAMEMD 0x005DA610 SYMBOL
// _$E104
// SYNTHETIC: GAMEMD 0x005DA640 SYMBOL
// _$E107
// SYNTHETIC: GAMEMD 0x005DA670 SYMBOL
// _$E110
// SYNTHETIC: GAMEMD 0x005DA680 SYMBOL
// _$E113
// SYNTHETIC: GAMEMD 0x005DA6A0 SYMBOL
// _$E116

// FUNCTION: GAMEMD 0x005DA6C0
bool Init_Network(void)
{
	NetNumType net;
	NetNodeType node;

	if (!Ipx.Init()) {
		return false;
	}
	if (Session.Type != GAME_INTERNET) {
		if (Session.IsBridge) {
			Session.BridgeNet.Get_Address(net, node);
			Ipx.Set_Bridge(net);
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x005DA720
void Shutdown_Network(void)
{
	Session.GameName[0] = 0;
	if (PacketTransport) {
		delete PacketTransport;
	}
	PacketTransport = NULL;
}

namespace Unsorted { extern int CurrentFrame; }
namespace Game { namespace Network { extern int Tournament; } }
extern void __cdecl FUN_004068E0(char const *, ...);
extern NodeNameType * LobbyOpenEntry;

#include "ownertalk.h"

// FUNCTION: GAMEMD 0x005DA750
void __fastcall Destroy_Connection(int id, int error)
{
	int i;
	HouseClass *housep;
	wchar_t txt[80];

	housep = Houses[id];

	if (Debug_Print_Events) {
		FUN_004068E0("Destroying connection for house %d (%ls)\n", id, housep->UIName);
	}

	if (!housep || !housep->IsHuman) {
		return;
	}

	txt[0] = 0;
	if (error == 1) {
		swprintf(txt, StringTable::LoadString("TXT_CONNECTION_LOST", NULL, "D:\\ra2mdpost\\NetDlg.CPP", 0x1d0), housep->UIName);
	} else if (error == 0) {
		swprintf(txt, StringTable::LoadString("TXT_LEFT_GAME", NULL, "D:\\ra2mdpost\\NetDlg.CPP", 0x1d2), housep->UIName);
	}

	if (wcslen(txt)) {
		Session.Messages.Add_Message(NULL, 0, txt, housep->Class->Scheme, TextPrintType(0x4046), int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
		Map.Flag_To_Redraw();
	}

	Ipx.Delete_Connection(id);

	if (error) {
		if (Unsorted::CurrentFrame == 0) {
			housep->Flag_To_Die();
		} else {
			OutList.Add(EventClass(PlayerPtr->HeapID, (unsigned char)EventClass::REMOVEPLAYER, id));
		}
	} else if (Session.Type == GAME_INTERNET) {
		if (WestwoodOnline_Tournament) {
			housep->Flag_To_Die();
		}
		if (Session.Type == GAME_INTERNET && Session.ViaPacketRouter) {
			OwnerTalk.Send_Remove_Player(id);
		}
	}

	if (Session.Type == GAME_INTERNET && Session.ViaPacketRouter && Session.Am_I_Master(housep)) {
		*(bool *)&Session.unknown_3098 = true;
		int newid = OwnerTalk.Update_Master();
		if (newid != -1) {
			HouseClass *newmaster = Houses[newid];
			if (newmaster) {
				int count = Session.Players.Count();
				if (count > 2) {
					IPXAddressClass *addr = NULL;
					for (i = 0; i < count; i++) {
						if (Session.Players[i]->Player.ID == newid) {
							addr = &Session.Players[i]->Address;
							Session.PacketRouterPort = Session.PlayerPorts[i];
							break;
						}
					}
					NetNumType net;
					NetNodeType node;
					addr->Get_Address(net, node);
					Session.PacketRouterAddress.Set_Address(net, node, 0);
					FUN_004068E0("Session.PacketRouterAddress = %s\n", Session.PacketRouterAddress.As_String(0));
					FUN_004068E0("Session.PacketRouterPort = %d\n", Session.PacketRouterPort);
					Ipx.Set_Lobby_Address(&Session.PacketRouterAddress);
				}
				wcscpy(Session.MasterPlayerName, newmaster->UIName);
				FUN_004068E0("New game host is %ls\n", Session.MasterPlayerName);
				Session.MasterPlayerID = newid;
				if (Session.Am_I_Master(NULL)) {
					OwnerTalk.Send_Player_List();
				}
			}
		}
	}

	for (i = 0; i < Session.Players.Count(); i++) {
		if (Session.Players[i]->Player.ID == id) {
			for (int j = 0; j < 8; j++) {
				if (Session.Slots[j] == Session.Players[i]) {
					Session.Slots[j] = LobbyOpenEntry;
					break;
				}
			}
			delete Session.Players[i];
			Session.Players.Delete(Session.Players[i]);
			Session.Remove_Player_Port(i);
			if (Session.Type == GAME_INTERNET && Session.ViaPacketRouter) {
				OwnerTalk.Send_Remove_Player(id);
			}
			break;
		}
	}
	Session.NumPlayers--;
}



// FUNCTION: GAMEMD 0x005DAB80
unsigned int Compute_Name_CRC(char *name)
{
	char buf[80];
	unsigned int crc = 0L;
	int i;

	strcpy (buf, name);
	_strupr (buf);

	for (i = 0; (unsigned)i < strlen(buf); i++) {
		Add_CRC (&crc, (unsigned int)buf[i]);
	}

	return(crc);
}

// FUNCTION: GAMEMD 0x005DAC00
unsigned int Compute_Name_CRC_W(wchar_t *name)
{
	wchar_t buf[80];
	unsigned int crc = 0L;
	unsigned int i;

	wcscpy(buf, name);
	_wcsupr(buf);

	for (i = 0; i < wcslen(buf); i++) {
		Add_CRC(&crc, (unsigned int)buf[i]);
	}
	return crc;
}

// FUNCTION: GAMEMD 0x005DAC80
void Clear_Listbox(ListClass *list)
{
	wchar_t *item;

	while (list->Count()) {
		item = (wchar_t *)list->Get_Item(0);
		list->Remove_Item(item);
		delete item;
	}
	list->Flag_To_Redraw();
}
