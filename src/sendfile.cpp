// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include <math.h>
#include "cd.h"
#include "ccfile.h"
#include "ini.h"
#include "conquer.h"
#include "globals.h"
#include "ipxmgr.h"
#include "msgloop.h"
#include "nullmgr.h"
#include "geometry.h"
#include "progress.h"
#include "rawfile.h"
#include "session.h"
#include "stimer.h"
#include "wolapi\wolapi.h"
#undef LoadString
#include "stringtable.h"


void __fastcall WideToCharString(char * dest, wchar_t const * src, int count);

// SYNTHETIC: GAMEMD 0x00693940 SYMBOL
// _$E22
// SYNTHETIC: GAMEMD 0x00693960 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00693990 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x006939B0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x006939D0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x006939F0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x00693A10 SYMBOL
// _$E41
// SYNTHETIC: GAMEMD 0x00693A30 SYMBOL
// _$E44
// SYNTHETIC: GAMEMD 0x00693A70 SYMBOL
// _$E47
// SYNTHETIC: GAMEMD 0x00693AA0 SYMBOL
// _$E50
// SYNTHETIC: GAMEMD 0x00693AD0 SYMBOL
// _$E53
// SYNTHETIC: GAMEMD 0x00693B00 SYMBOL
// _$E56
// SYNTHETIC: GAMEMD 0x00693B10 SYMBOL
// _$E59
// SYNTHETIC: GAMEMD 0x00693B30 SYMBOL
// _$E62

#define RESPONSE_TIMEOUT TIMER_MINUTE

// FUNCTION: GAMEMD 0x00693B50
int Send_Timeout_For_Type(int type)
{
	int t;
	switch (type) {
	case GAME_IPX:
		t = TIMER_MINUTE;
		break;
	case GAME_INTERNET:
		t = 3 * TIMER_MINUTE;
		break;
	default:
		t = TIMER_MINUTE;
		break;
	}
	return t;
}

#include "dbgprint.h"
User * Get_Channel_Host(void);
void __fastcall Darken_Surface(Surface * surface, bool update);
char * __fastcall Wide_To_Narrow(wchar_t const * text);
wchar_t * __fastcall Narrow_To_Wide(char const * text);
bool Receive_Remote_File(char * file_name, unsigned int file_length, int gametype, bool show_progress);


// FUNCTION: GAMEMD 0x00693B70
bool Get_File_From_Host(char * return_name, int gametype, bool show_progress)
{
	unsigned int file_length = 0;

	SerialPacketType send_packet;
	SerialPacketType receive_packet;
	GlobalPacketType net_send_packet;
	GlobalPacketType net_receive_packet;
	int packet_len;
	unsigned short product_id;

	IPXAddressClass sender_address;

	DebugString("Getting file from host\n");

	CDTimerClass<SystemTimerClass> response_timer;

	DebugString("Requesting file download\n");

	response_timer = RESPONSE_TIMEOUT;

	if (gametype == GAME_MODEM || gametype == GAME_NULL_MODEM) {
		memset((void *)&send_packet, 0, sizeof(send_packet));
		send_packet.Command = SERIAL_REQ_SCENARIO;
		NullModem.Send_Message(&send_packet, sizeof(send_packet), 1);
		while (NullModem.Num_Send() > 0 && response_timer) {
			Call_Back();
		}
	} else {
		memset((void *)&net_send_packet, 0, sizeof(net_send_packet));
		net_send_packet.Command = NET_REQ_SCENARIO;
		::WideToCharString(net_send_packet.Name, Session.Players[0]->Name, -1);
		if (Session.Type == GAME_IPX) {
			Ipx.Send_Global_Message(&net_send_packet, sizeof(net_send_packet), 1, &Session.HostAddress);
		} else {
			User * owner = Get_Channel_Host();
			if (owner != NULL) {
				Ipx.Send_Global_Message_To_Name(&net_send_packet, sizeof(net_send_packet), 1, Narrow_To_Wide((char *)owner->name));
			}
		}
		while (Ipx.Global_Num_Send() > 0 && response_timer) {
			Call_Back();
		}
	}

	if (!response_timer) {
		DebugString("Timeout waiting for REQ_SCENARIO packet send\n");
		return(false);
	}

	response_timer = RESPONSE_TIMEOUT;
	if (gametype == GAME_MODEM || gametype == GAME_NULL_MODEM) {
		do {
			Call_Back();

			if (NullModem.Get_Message((void *)&receive_packet, &packet_len) > 0) {
				if (receive_packet.Command == SERIAL_FILE_INFO) {
					strcpy(return_name, receive_packet.ScenarioInfo.ShortFileName);
					file_length = receive_packet.ScenarioInfo.FileLength;
					DebugString("Host responded with file info\n");
					DebugString("File name is %s\n", return_name);
					break;
				}
			}
		} while (response_timer);
	} else {
		do {
			Call_Back();
			int receive_packet_length = sizeof(net_receive_packet);
			if (Ipx.Get_Global_Message(&net_receive_packet, &receive_packet_length, &sender_address, &product_id)) {
				bool from_host = sender_address.Is_Same_Node(Session.HostAddress);
				if (Session.Type == GAME_INTERNET) {
					User * owner = Get_Channel_Host();
					if (owner != NULL && stricmp((char *)owner->name, net_receive_packet.Name) == 0) {
						from_host = true;
					} else {
						from_host = false;
					}
				}
				if (net_receive_packet.Command == NET_FILE_INFO && from_host) {
					strcpy(return_name, net_receive_packet.ScenarioInfo.ShortFileName);
					file_length = net_receive_packet.ScenarioInfo.FileLength;
					DebugString("Host responded with file info\n");
					DebugString("File name is %s\n", return_name);
					break;
				}
			}
		} while (response_timer);
	}

	if (!response_timer) {
		DebugString("Timeout waiting for host to respond to file info request\n");
		return(false);
	}

	DebugString("Sending file info received ack\n");

	response_timer = RESPONSE_TIMEOUT;
	if (gametype == GAME_MODEM || gametype == GAME_NULL_MODEM) {
		memset((void *)&send_packet, 0, sizeof(send_packet));
		send_packet.Command = SERIAL_FILE_INFO_ACK;
		NullModem.Send_Message(&send_packet, sizeof(send_packet), 1);
		while (NullModem.Num_Send() > 0 && response_timer) {
			Call_Back();
		}
	} else {
		memset((void *)&net_send_packet, 0, sizeof(net_send_packet));
		net_send_packet.Command = NET_FILE_INFO_ACK;
		strcpy(net_send_packet.Name, Wide_To_Narrow(Session.Players[0]->Name));
		if (Session.Type == GAME_INTERNET) {
			User * owner = Get_Channel_Host();
			if (owner != NULL) {
				Ipx.Send_Global_Message_To_Name(&net_send_packet, sizeof(net_send_packet), 1, Narrow_To_Wide((char *)owner->name));
			}
		} else {
			Ipx.Send_Global_Message(&net_send_packet, sizeof(net_send_packet), 1, &Session.HostAddress);
		}
		while (Ipx.Global_Num_Send() > 0 && response_timer) {
			Call_Back();
		}
	}

	if (!response_timer) {
		DebugString("Timeout waiting for FILE_INFO_ACK send\n");
		return(false);
	}

	bool res = Receive_Remote_File(return_name, file_length, gametype, show_progress);
	DebugString("Receive_Remote_File returned %s\n", res != 0 ? "true" : "false");
	return(res);
}

// FUNCTION: GAMEMD 0x006941A0
bool Receive_Remote_File(char * file_name, unsigned int file_length, int gametype, bool show_progress)
{
	CDTimerClass<SystemTimerClass> response_timer;
	unsigned short product_id;
	IPXAddressClass sender_address;
	bool return_code = false;
	int received_count;
	int progress;
	int packet_len;

	RemoteFileTransferType * receive_packet = new RemoteFileTransferType;

	DebugString("Receiving download of file %s\n", file_name);

	RawFileClass save_file(file_name);
	if (save_file.Is_Available()) save_file.Delete();
	save_file.Open(FileClass::WRITE);

	int total_blocks = file_length / (MAX_SEND_FILE_PACKET_SIZE);
	if (file_length % (MAX_SEND_FILE_PACKET_SIZE)) {
		total_blocks++;
	}

	char * block_received = new char[total_blocks];
	memset(block_received, 0, total_blocks);
	received_count = 0;

	char * file_buffer = new char[file_length];

	if (show_progress) {
		Progress.Initialize(100, 1, NULL);
		Progress.Set_Graphic_Data("PROGBARM.SHP", NULL, NULL);
		Progress.Set_Layout(Point2D(-1, -1), StringTable::LoadString("GUI:MapTransfer", NULL, "D:\\ra2mdpost\\SendFile.CPP", 0x163), false, true);
		Darken_Surface(NULL, true);
		Progress.Display_Progress();
		Progress.Set_Progress_Percent(0, 0);
	}

	response_timer = Send_Timeout_For_Type(gametype);
	if (Session.Type == GAME_INTERNET) {
		Ipx.Save_Timing();
		Ipx.Set_External_Timing(2 * TIMER_SECOND, -1, 20 * TIMER_SECOND);
	}
	response_timer = Send_Timeout_For_Type(gametype);
	progress = 0;
	while (true) {
		if (gametype == GAME_MODEM || gametype == GAME_NULL_MODEM) {
			Windows_Message_Handler();
			Call_Back();

			if (NullModem.Get_Message((void *)receive_packet, &packet_len) > 0) {
				if (receive_packet->Command == SERIAL_FILE_CHUNK) {
					if (!block_received[receive_packet->BlockNumber]) {
						block_received[receive_packet->BlockNumber] = true;
						received_count++;
						progress += 100;
						response_timer = RESPONSE_TIMEOUT / 2;
						DebugString("Received file chunk %d\n", receive_packet->BlockNumber);
						memcpy(file_buffer + (MAX_SEND_FILE_PACKET_SIZE) * receive_packet->BlockNumber,
							receive_packet->RawData, receive_packet->BlockLength);
						if (show_progress) {
							Progress.Set_Progress_Percent(0, progress / total_blocks);
						}
						if (received_count == total_blocks) {
							if (show_progress) {
								Progress.Set_Progress_Percent(0, 100);
							}
							return_code = true;
							break;
						}
					}
				}
			}
		} else {
			Windows_Message_Handler();
			Call_Back();

			int receive_packet_length = sizeof(RemoteFileTransferType);
			if (Ipx.Get_Global_Message(receive_packet, &receive_packet_length, &sender_address, &product_id)) {
				bool from_host = sender_address.Is_Same_Node(Session.HostAddress);
				if (Session.Type == GAME_INTERNET) {
					User * owner = Get_Channel_Host();
					if (owner != NULL && stricmp((char *)owner->name, receive_packet->Name) == 0) {
						from_host = true;
					} else {
						from_host = false;
					}
				}
				if (receive_packet->Command == (SerialCommandType)NET_FILE_CHUNK && from_host) {
					if (!block_received[receive_packet->BlockNumber]) {
						block_received[receive_packet->BlockNumber] = true;
						received_count++;
						progress += 100;
						response_timer = Send_Timeout_For_Type(gametype) / 2;
						int time_left = response_timer;
						DebugString("Received file chunk %d/%d with %d seconds left\n",
							receive_packet->BlockNumber, total_blocks, time_left);
						memcpy(file_buffer + (MAX_SEND_FILE_PACKET_SIZE) * receive_packet->BlockNumber,
							receive_packet->RawData, receive_packet->BlockLength);
						if (show_progress) {
							Progress.Set_Progress_Percent(0, progress / total_blocks);
						}
						if (received_count == total_blocks) {
							return_code = true;
							if (show_progress) {
								Progress.Set_Progress_Percent(0, 100);
							}
							break;
						}
					}
				}
			}
		}
		if (!response_timer) {
			break;
		}
	}

	if (Session.Type == GAME_INTERNET) {
		Ipx.Restore_Timing();
	}
	save_file.Write(file_buffer, file_length);
	delete[] file_buffer;
	delete[] block_received;

	if (return_code) {
		DebugString("File download completed OK\n");
	} else {
		DebugString("File download failed to complete\n");
	}
	save_file.Close();
	DebugString("Download file closed\n");

	if (!return_code && save_file.Is_Available()) {
		save_file.Delete();
		DebugString("Partial file deleted\n");
	}

	delete receive_packet;
	return return_code;
}

// FUNCTION: GAMEMD 0x00694760
bool Send_Remote_File(char const * file_name, int gametype, bool send_to_all, bool show_progress)
{
	CDTimerClass<SystemTimerClass> response_timer;
	bool return_code = false;

	DebugString("Send file %s to clients\n", file_name);

	int file_length;
	int block_number;
	int total_blocks;
	int progress;

	int packetlen;
	unsigned short product_id;

	char send_packet[offsetof(RemoteFileTransferType, RawData) + MAX_SEND_FILE_PACKET_SIZE];
	SerialPacketType file_info;
	GlobalPacketType net_file_info;

	GlobalPacketType net_receive_packet;
	SerialPacketType serial_receive_packet;

	CCFileClass send_file(file_name);

	if (!send_file.Is_Available()) {
		return(false);
	}
	file_length = send_file.Size();

	response_timer = RESPONSE_TIMEOUT;

	DebugString("Sending file info to clients\n");

	if (gametype == GAME_MODEM || gametype == GAME_NULL_MODEM) {
		file_info.Command = SERIAL_FILE_INFO;
		strcpy(file_info.ScenarioInfo.ShortFileName, file_name);
		file_info.ScenarioInfo.FileLength = file_length;

		NullModem.Send_Message(&file_info, sizeof(file_info), 1);
		while (NullModem.Num_Send() > 0 && response_timer) {
			Call_Back();
		}
	} else {
		net_file_info.Command = NET_FILE_INFO;
		strcpy(net_file_info.ScenarioInfo.ShortFileName, file_name);
		net_file_info.ScenarioInfo.FileLength = file_length;
		strcpy(net_file_info.Name, Wide_To_Narrow(Session.Players[0]->Name));

		if (send_to_all) {
			for (int i = 1; i < Session.Players.Count(); i++) {
				do {
					Call_Back();
				} while (Ipx.Send_Global_Message_To_Name(&net_file_info, sizeof(GlobalPacketType),
					1, Session.Players[i]->Name) == 0 && response_timer);
			}
		} else {
			for (int i = 0; i < Session.RequestCount; i++) {
				do {
					Call_Back();
					DebugString("Sending file info packet to player %d\n", Session.Players[Session.ScenarioRequests[i]]->Name);
				} while (Ipx.Send_Global_Message_To_Name(&net_file_info, sizeof(GlobalPacketType),
					1, Session.Players[Session.ScenarioRequests[i]]->Name) == 0 && response_timer);
			}
		}

		while (Ipx.Global_Num_Send() > 0 && response_timer) {
			Call_Back();
		}
	}

	if (!response_timer) {
		DebugString("File info send timed out\n");
		return(false);
	}

	IPXAddressClass sender_address;

	int count;
	int acks = 0;
	if (send_to_all) {
		count = Session.Players.Count() - 1;
	} else {
		count = Session.RequestCount;
	}

	response_timer = RESPONSE_TIMEOUT;

	if (gametype == GAME_MODEM || gametype == GAME_NULL_MODEM) {
		do {
			Call_Back();
			if (NullModem.Get_Message(&serial_receive_packet, &packetlen) > 0) {
				if (serial_receive_packet.Command == SERIAL_FILE_INFO_ACK) {
					DebugString("Client responded with file info ack\n");
					break;
				}
			}
		} while (response_timer && !(count <= 0));
	} else {
		int net_packetlen;
		do {
			Call_Back();
			net_packetlen = sizeof(net_receive_packet);
			if (Ipx.Get_Global_Message(&net_receive_packet, &net_packetlen, &sender_address, &product_id)) {
				if (net_receive_packet.Command == NET_FILE_INFO_ACK) {
					acks++;
				}
			}
		} while (response_timer && acks < count);
	}

	total_blocks = (file_length + (MAX_SEND_FILE_PACKET_SIZE) - 1) / (MAX_SEND_FILE_PACKET_SIZE);

	send_file.Open(FileClass::READ);

	block_number = 0;

	if (show_progress) {
		Progress.Initialize(100, 1, NULL);
		Progress.Set_Graphic_Data("PROGBARM.SHP", NULL, NULL);
		Progress.Set_Layout(Point2D(-1, -1), StringTable::LoadString("GUI:MapTransfer", NULL, "D:\\ra2mdpost\\SendFile.CPP", 0x292), false, true);
		Darken_Surface(NULL, true);
		Progress.Display_Progress();
		Progress.Set_Progress_Percent(0, 0);
	}

	response_timer = Send_Timeout_For_Type(gametype);
	if (Session.Type == GAME_INTERNET) {
		Ipx.Save_Timing();
		Ipx.Set_External_Timing(4 * TIMER_SECOND, -1, 20 * TIMER_SECOND);
	}
	response_timer = Send_Timeout_For_Type(gametype);
	progress = 0;

	RemoteFileTransferType & packet = (RemoteFileTransferType &)send_packet;
	while (response_timer) {
		if (gametype == GAME_MODEM || gametype == GAME_NULL_MODEM) {
			Windows_Message_Handler();
			Call_Back();

			if (block_number < total_blocks) {
				if (NullModem.Num_Send() < 2) {
					packet.Command = SERIAL_FILE_CHUNK;
					packet.BlockNumber = block_number;
					if (file_length < (MAX_SEND_FILE_PACKET_SIZE)) {
						packet.BlockLength = file_length;
					} else {
						packet.BlockLength = MAX_SEND_FILE_PACKET_SIZE;
					}

					file_length -= packet.BlockLength;

					if (send_file.Read(&packet.RawData[0], packet.BlockLength) == packet.BlockLength) {
						DebugString("Sending file chunk %d/%d, %d sec left\n", block_number, total_blocks, (int)response_timer);
						NullModem.Send_Message(&send_packet, sizeof(send_packet), 1);
					}

					block_number++;
					progress += 100;

					if (show_progress) {
						Progress.Set_Progress_Percent(0, progress / total_blocks);
					}
				}
			} else {
				if (NullModem.Num_Send() == 0) {
					return_code = true;
					if (show_progress) {
						Progress.Set_Progress_Percent(0, 100);
					}
					break;
				}
			}
		} else {
			Windows_Message_Handler();
			Call_Back();
			if (block_number < total_blocks) {
				if (Ipx.Global_Num_Send() < 10) {
					packet.Command = (SerialCommandType)NET_FILE_CHUNK;
					packet.BlockNumber = block_number;
					if (file_length < (MAX_SEND_FILE_PACKET_SIZE)) {
						packet.BlockLength = file_length;
					} else {
						packet.BlockLength = MAX_SEND_FILE_PACKET_SIZE;
					}
					strcpy(packet.Name, Wide_To_Narrow(Session.Players[0]->Name));

					file_length -= packet.BlockLength;

					if (send_file.Read(&packet.RawData[0], packet.BlockLength) == packet.BlockLength) {
						DebugString("Sending file chunk %d/%d, %d sec left\n", block_number, total_blocks, (int)response_timer);

						if (send_to_all) {
							for (int i = 1; i < Session.Players.Count(); i++) {
								int ret;
								do {
									ret = Ipx.Send_Global_Message_To_Name(&send_packet, sizeof(send_packet),
										1, Session.Players[i]->Name);
									Call_Back();
								} while (ret == 0);
							}
						} else {
							for (int i = 0; i < Session.RequestCount; i++) {
								int ret;
								do {
									ret = Ipx.Send_Global_Message_To_Name(&send_packet, sizeof(send_packet),
										1, Session.Players[Session.ScenarioRequests[i]]->Name);
									Call_Back();
								} while (ret == 0);
							}
						}
					}

					block_number++;
					progress += 100;

					if (show_progress) {
						Progress.Set_Progress_Percent(0, progress / total_blocks);
					}
				}
			} else {
				if (Ipx.Global_Num_Send() != 0) {
					continue;
				}

				if (Ipx.Global_Num_Send() == 0) {
					DebugString("We sent the file properly with %d seconds left!\n", (int)response_timer);
					return_code = true;
					if (show_progress) {
						Progress.Set_Progress_Percent(0, 100);
					}
					break;
				}
			}
		}
	}

	if (Session.Type == GAME_INTERNET) {
		Ipx.Restore_Timing();
	}

	DebugString("File upload completed - %s\n", return_code ? "success" : "failure");

	return(return_code);
}


// FUNCTION: GAMEMD 0x006951F0
bool Find_Local_Scenario(char * filename, unsigned int length, char * digest, bool official, bool checkcd)
{
	if (strcmpi(filename, "RandMap.Sed") != 0) {
		char digest_buffer[32];
		for (int index = 0; index < Session.Scenarios.Count(); index++) {
			if (!stricmp(Session.Scenarios[index]->Get_Filename(), filename)) {
				CCFileClass file(Session.Scenarios[index]->Get_Filename());

				if (!file.Is_Available() && checkcd == true) {
					MultiMission * mm = Session.Scenarios[index];
					if (!mm->Is_On_CD((DiskID)CD::Get_Current_Disk(TIMER_SECOND))) {
						CD::Set_Required_Disk(mm->On_Which_CD());
					}
					Session.Suspended++;
					if (!CD::Force_Available()) {
						Session.Suspended--;
						return false;
					}
					Session.Suspended--;
				}

				if (file.Is_Available()) {
					if ((unsigned)file.Size() == length) {
						INIClass ini;
						ini.Load(file);
						ini.Get_String("Digest", "1", "No digest here mate. Nope.", digest_buffer, sizeof(digest_buffer));
						if (digest == NULL || *digest == '\0' || !strcmp(digest, digest_buffer)) {
							strcpy(filename, Session.Scenarios[index]->Get_Filename());
							return true;
						}
					}
				}
			}
		}
	}
	return false;
}
