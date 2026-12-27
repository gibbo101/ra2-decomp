// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "ipxaddr.h"
#include <cstdio>
#include <cstring>

// Values of IPXProtocol.
#define PROTOCOL_IPX	1
#define PROTOCOL_UDP	2

int IPXProtocol = PROTOCOL_IPX;

// FUNCTION: GAMEMD 0x0053ECB0
IPXAddressClass::IPXAddressClass(void)
{
	NetworkNumber[0] = 0xff;
	NetworkNumber[1] = 0xff;
	NetworkNumber[2] = 0xff;
	NetworkNumber[3] = 0xff;
	NodeAddress[0] = 0xff;
	NodeAddress[1] = 0xff;
	NodeAddress[2] = 0xff;
	NodeAddress[3] = 0xff;
	NodeAddress[4] = 0xff;
	NodeAddress[5] = 0xff;
}

// FUNCTION: GAMEMD 0x0053ECE0
IPXAddressClass::IPXAddressClass(NetNumType net, NetNodeType node, unsigned short port)
{
	memcpy(NodeAddress, node, 6);
	if (IPXProtocol == PROTOCOL_IPX) {
		memcpy(NetworkNumber, net, 4);
	} else {
		*(unsigned long *)NetworkNumber = 0;
		*(unsigned short *)NetworkNumber = port;
	}
}

// FUNCTION: GAMEMD 0x0053ED20
void IPXAddressClass::Set_Address(NetNumType net, NetNodeType node, unsigned short port)
{
	memcpy(NodeAddress, node, 6);
	if (IPXProtocol == PROTOCOL_IPX) {
		memcpy(NetworkNumber, net, 4);
	} else {
		*(unsigned long *)NetworkNumber = 0;
		*(unsigned short *)NetworkNumber = port;
	}
}

// FUNCTION: GAMEMD 0x0053ED60
void IPXAddressClass::Get_Address(NetNumType net, NetNodeType node, unsigned short * port)
{
	memcpy(node, NodeAddress, 6);
	if (IPXProtocol == PROTOCOL_IPX) {
		memcpy(net, NetworkNumber, 4);
	} else {
		*port = *(unsigned short *)NetworkNumber;
	}
}

// FUNCTION: GAMEMD 0x0053EDA0
void IPXAddressClass::Get_Address(NetNumType net, NetNodeType node)
{
	memcpy(node, NodeAddress, 6);
	memcpy(net, NetworkNumber, 4);
}

// FUNCTION: GAMEMD 0x0053EDC0
void IPXAddressClass::Get_Node(NetNodeType node)
{
	memcpy(node, NodeAddress, 6);
}

// FUNCTION: GAMEMD 0x0053EDE0
void IPXAddressClass::Set_Node(NetNodeType node)
{
	memcpy(NodeAddress, node, 6);
}

// FUNCTION: GAMEMD 0x0053EE00
int IPXAddressClass::Is_Broadcast(void)
{
	if (IPXProtocol == PROTOCOL_IPX) {
		if (NetworkNumber[0] == 0xff && NetworkNumber[1] == 0xff && NetworkNumber[2] == 0xff && NetworkNumber[3] == 0xff &&
			NodeAddress[0] == 0xff && NodeAddress[1] == 0xff && NodeAddress[2] == 0xff && NodeAddress[3] == 0xff &&
			NodeAddress[4] == 0xff && NodeAddress[5] == 0xff) {
			return 1;
		}
		return 0;
	}
	if (NodeAddress[0] == 0xff && NodeAddress[1] == 0xff && NodeAddress[2] == 0xff && NodeAddress[3] == 0xff &&
		NodeAddress[4] == 0xff && NodeAddress[5] == 0xff) {
		return 1;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x0053EE70
bool IPXAddressClass::operator == (IPXAddressClass & addr)
{
	if (IPXProtocol == PROTOCOL_UDP) {
		if (memcmp(NodeAddress, addr.NodeAddress, 4) == 0 && memcmp(NetworkNumber, addr.NetworkNumber, 2) == 0) {
			return true;
		}
		return false;
	}
	if ((NetworkNumber[0] == 0 && NetworkNumber[1] == 0 && NetworkNumber[2] == 0 && NetworkNumber[3] == 0) ||
		(addr.NetworkNumber[0] == 0 && addr.NetworkNumber[1] == 0 && addr.NetworkNumber[2] == 0 && addr.NetworkNumber[3] == 0)) {
		if (memcmp(NodeAddress, addr.NodeAddress, 6) == 0) {
			return true;
		} else {
			return false;
		}
	}
	if (memcmp(NodeAddress, addr.NodeAddress, 6) == 0 && memcmp(NetworkNumber, addr.NetworkNumber, sizeof(NetworkNumber)) == 0) {
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x0053EF30
bool IPXAddressClass::Is_Same_Node(IPXAddressClass & addr)
{
	return memcmp(NodeAddress, addr.NodeAddress, (IPXProtocol == PROTOCOL_UDP) ? 4 : 6) == 0;
}

// FUNCTION: GAMEMD 0x0053EF60
bool IPXAddressClass::operator != (IPXAddressClass & addr)
{
	if (IPXProtocol == PROTOCOL_UDP) {
		if (memcmp(NodeAddress, addr.NodeAddress, 4) == 0 && memcmp(NetworkNumber, addr.NetworkNumber, 2) == 0) {
			return false;
		}
		return true;
	}
	if ((NetworkNumber[0] == 0 && NetworkNumber[1] == 0 && NetworkNumber[2] == 0 && NetworkNumber[3] == 0) ||
		(addr.NetworkNumber[0] == 0 && addr.NetworkNumber[1] == 0 && addr.NetworkNumber[2] == 0 && addr.NetworkNumber[3] == 0)) {
		if (memcmp(NodeAddress, addr.NodeAddress, 6) == 0) {
			return false;
		} else {
			return true;
		}
	}
	if (memcmp(NodeAddress, addr.NodeAddress, 6) == 0 && memcmp(NetworkNumber, addr.NetworkNumber, sizeof(NetworkNumber)) == 0) {
		return false;
	}
	return true;
}

// FUNCTION: GAMEMD 0x0053F020
bool IPXAddressClass::operator > (IPXAddressClass & addr)
{
	return(memcmp(this, &addr, 10) > 0);
}

// FUNCTION: GAMEMD 0x0053F050
bool IPXAddressClass::operator < (IPXAddressClass & addr)
{
	return(memcmp(this, &addr, 10) < 0);
}

// FUNCTION: GAMEMD 0x0053F080
bool IPXAddressClass::operator >= (IPXAddressClass & addr)
{
	return(memcmp(this, &addr, 10) >= 0);
}

// FUNCTION: GAMEMD 0x0053F0B0
bool IPXAddressClass::operator <= (IPXAddressClass & addr)
{
	return(memcmp(this, &addr, 10) <= 0);
}

// FUNCTION: GAMEMD 0x0053F0E0
const char * IPXAddressClass::As_String(IPXAddressClass * address)
{
	static char _addr_str[128];
	NetNumType num;
	NetNodeType node;

	if (!address) address = this;
	memcpy(node, address->NodeAddress, 6);
	if (IPXProtocol == PROTOCOL_IPX) {
		memcpy(num, address->NetworkNumber, 4);
		sprintf(_addr_str, "%02X %02X %02X %02X : %02X %02X %02X %02X %02X %02X",
			num[0], num[1], num[2], num[3], node[0], node[1], node[2], node[3], node[4], node[5]);
	} else {
		sprintf(_addr_str, "%d.%d.%d.%d ; %d", node[0], node[1], node[2], node[3], *(unsigned short *)NetworkNumber);
	}
	return _addr_str;
}

// FUNCTION: GAMEMD 0x0053F1F0
void __fastcall Set_Address_Protocol(int value)
{
	IPXProtocol = value;
}

// FUNCTION: GAMEMD 0x0053F200
void IPXAddressClass::Set_Port(unsigned short port)
{
	if (IPXProtocol == PROTOCOL_UDP) {
		*(unsigned short *)NetworkNumber = port;
	}
}
