// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "ftimer.h"
#include "wsproto.h"
#include "_xmouse.h"
#include "audstrm.h"
#include "audsvc.h"
#include <cstdio>
#include <cstring>

#include <windows.h>
#include <stdio.h>
#include "win.h"

// SYNTHETIC: GAMEMD 0x0053DDE0 SYMBOL
// _$E2

struct StreamerThreadData {
	volatile int Stop;
	volatile int Ticks;
	volatile int Done;
	volatile __int64 Period;
	volatile int Flag;
	AudioServiceInfo Timer;
};

void __fastcall Audio_File_Close_Stream(void);
void __fastcall StreamerThreadFlush(void);

struct MouseRecord {
	int Frame;
	int Counter;
	int Type;
	int X;
	int Y;
};

struct MessageRecord {
	int Frame;
	int Counter;
	int Type;
	MSG Message;
};

#include "dbgprint.h"

DWORD WINAPI Audio_File_Thread(StreamerThreadData * data);
void __fastcall Audio_File_Shutdown(void);
void __fastcall Add_Audio_File_Window(HWND window);

short DAT_00AA0168[256] = {0};
int DAT_00AA0368 = 0;
unsigned int DAT_00AA036C = 0;
int DAT_00AA0370 = 0;
int DAT_00AA0374 = 0;

StreamerThreadData DAT_00AA0378 = {0};
HANDLE DAT_00AA03F8 = NULL;
DWORD DAT_00AA03FC = 0;
CRITICAL_SECTION DAT_00AA0400 = {0};
CRITICAL_SECTION DAT_00AA0418 = {0};

int MessageLoopCount = 0;
int DAT_00AA0434 = 0;
int DAT_00AA0438 = 0;
int DAT_00AA043C = 0;
int DAT_00AA0440 = 0;
int DAT_00AA0444 = 0;
int DAT_00AA0448 = 0;
int * DAT_00AA044C = NULL;
int DAT_00AA0450 = 0;
int DAT_00AA0454 = 0;
int DAT_00AA0458 = 0;

STM_STREAM * DAT_00AA045C = NULL;
STM_ACCESS * DAT_00AA0460 = NULL;
STM_ACCESS * DAT_00AA0464 = NULL;
FILE * DAT_00AA0468 = NULL;
int DAT_00AA046C = 0;
int DAT_00AA0470 = 0;
int DAT_00AA0474 = 0;
int DAT_00AA0478 = 0;

// FUNCTION: GAMEMD 0x0053DE00
int __fastcall Audio_File_Init(int count, int size)
{
	char message[0x400];

	InitializeCriticalSection(&DAT_00AA0418);
	InitializeCriticalSection(&DAT_00AA0400);
	DAT_00AA0454 = 1;
	if (count > 0) {
		if (size < 0x2800) size = 0x2800;
		DAT_00AA044C = new int[count];
		if (DAT_00AA044C) {
			memset(DAT_00AA044C, 0, count * 4);
			DAT_00AA0450 = 0;
			DAT_00AA0374 = count;
			DAT_00AA0378.Stop = 0;
			DAT_00AA0378.Done = 0;
			DAT_00AA0378.Flag = 0;
			DAT_00AA0378.Period = 100;
			DAT_00AA0378.Ticks = 0;
			AudioServiceInfoInit(&DAT_00AA0378.Timer);
			AudioServiceSetInterval(&DAT_00AA0378.Timer, DAT_00AA0378.Period);
			AudioServiceSetMustServiceInterval(&DAT_00AA0378.Timer, DAT_00AA0378.Period * 4);
			AudioServiceSetResetInterval(&DAT_00AA0378.Timer, DAT_00AA0378.Period * 4);
			DAT_00AA03F8 = CreateThread(0, 0x1000, (LPTHREAD_START_ROUTINE)Audio_File_Thread, &DAT_00AA0378, 0, &DAT_00AA03FC);
			if (DAT_00AA03F8) {
				DAT_00AA0458 = 1;
				if (!SetThreadPriority(DAT_00AA03F8, 2)) {
					FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM, 0, GetLastError(), 0, message, 0x400, 0);
					DebugString("Unable to change the priority of the Streamer Thread - %s\n", message);
				} else {
					DAT_00AA045C = STM_StreamCreate();
					if (DAT_00AA045C) {
						if (STM_StreamCreateSBuffers(DAT_00AA045C, 1, size, 0)) {
							STM_StreamReset(DAT_00AA045C);
							DAT_00AA0460 = STM_StreamAcquireAccess(DAT_00AA045C, 0);
							DAT_00AA0464 = STM_StreamAcquireAccess(DAT_00AA045C, 1);
							if (DAT_00AA0460 && DAT_00AA0464) {
								HWND window = MainWindow;
								DAT_00AA0448 = 1;
								memset(DAT_00AA0168, 0, sizeof(DAT_00AA0168));
								if (window) Add_Audio_File_Window(window);
								return 1;
							}
						}
					}
				}
			}
		}
	}
	Audio_File_Shutdown();
	return 0;
}

// FUNCTION: GAMEMD 0x0053E070
DWORD WINAPI Audio_File_Thread(StreamerThreadData * data)
{
	data->Flag = 1;
	data->Done = 0;
	while (!data->Stop) {
		AudioServicePerform(&data->Timer, AudioGetTime());
		STM_STREAM * stream = DAT_00AA045C;
		if (DAT_00AA045C && DAT_00AA0444 && DAT_00AA0468) {
			EnterCriticalSection(&DAT_00AA0418);
			if (DAT_00AA0444 == 2 && STM_StreamTotalBytesIn(stream) < (unsigned int)STM_StreamTotalBytes(stream) / 2) {
				if (DAT_00AA0460) {
					int transferred;
					if (STM_AccessCRTFileTransfer(DAT_00AA0460, DAT_00AA0468, STM_StreamTotalBytesTillFull(stream), &transferred) != 1) {
						DAT_00AA046C = 1;
					}
				}
			} else if (DAT_00AA0444 == 1 && STM_StreamTotalBytesTillFull(stream) < (unsigned int)STM_StreamTotalBytes(stream) / 2) {
				if (DAT_00AA0464) {
					STM_AccessCRTFileTransfer(DAT_00AA0464, DAT_00AA0468, (unsigned int)STM_StreamTotalBytes(stream) / 2, 0);
					fflush(DAT_00AA0468);
				}
			}
			LeaveCriticalSection(&DAT_00AA0418);
		}
		Sleep((DWORD)data->Period);
		++data->Ticks;
	}
	data->Done = 1;
	return 0;
}

// FUNCTION: GAMEMD 0x0053E1D0
void __fastcall Audio_File_Shutdown(void)
{
	if (DAT_00AA0448) {
		StreamerThreadFlush();
		Audio_File_Close_Stream();
	}
	if (DAT_00AA044C) {
		delete DAT_00AA044C;
		DAT_00AA044C = 0;
	}
	DAT_00AA0450 = 0;
	if (DAT_00AA0458) {
		DAT_00AA0378.Stop = 1;
		while (!DAT_00AA0378.Done) Sleep(0);
		WaitForSingleObject(DAT_00AA03F8, 5000);
		CloseHandle(DAT_00AA03F8);
		DAT_00AA0458 = 0;
	}
	if (DAT_00AA0460) {
		STM_AccessRelease(DAT_00AA0460);
		DAT_00AA0460 = 0;
	}
	if (DAT_00AA0464) {
		STM_AccessRelease(DAT_00AA0464);
		DAT_00AA0464 = 0;
	}
	if (DAT_00AA045C) {
		STM_StreamDestroy(DAT_00AA045C);
		DAT_00AA045C = 0;
	}
	if (DAT_00AA0454) {
		DeleteCriticalSection(&DAT_00AA0418);
		DeleteCriticalSection(&DAT_00AA0400);
		DAT_00AA0454 = 0;
	}
	DAT_00AA0448 = 0;
}

// FUNCTION: GAMEMD 0x0053E3C0
void __fastcall Add_Audio_File_Window(HWND window)
{
	if (DAT_00AA0448 && window) {
		int * slot = DAT_00AA044C;
		int * empty = 0;
		for (int i = 1; i < DAT_00AA0374; i++, slot++) {
			if (!*slot) {
				if (!empty) empty = slot;
			} else if (*slot == (int)window) {
				return;
			}
		}
		if (empty) {
			*empty = (int)window;
			DAT_00AA0450++;
		}
	}
}

// FUNCTION: GAMEMD 0x0053E420
void __fastcall Remove_Audio_File_Window(HWND window)
{
	if (DAT_00AA0448 && window) {
		int count = DAT_00AA0374;
		int * slot = DAT_00AA044C;
		for (int i = 1; i < count; i++, slot++) {
			if (*slot == (int)window) {
				*slot = 0;
				DAT_00AA0450--;
				return;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0053E470
int __fastcall Audio_File_Find(int value)
{
	if (DAT_00AA0448) {
		int cached = DAT_00AA0470;
		int * table = DAT_00AA044C;
		if (value == cached) return DAT_00AA0474;
		int count = DAT_00AA0374;
		for (int i = 0; i < count; i++) {
			if (table[i] == value) {
				DAT_00AA0470 = value;
				DAT_00AA0474 = i;
				return i;
			}
		}
	}
	return -1;
}

// FUNCTION: GAMEMD 0x0053E4C0
int __fastcall Audio_File_Window(int index)
{
	if (DAT_00AA0448 && index >= 0 && index < DAT_00AA0374) return DAT_00AA044C[index];
	return 0;
}

// FUNCTION: GAMEMD 0x0053E4F0
int __fastcall Audio_File_Record(char const * name)
{
	if (DAT_00AA0448 && !DAT_00AA0468) {
		EnterCriticalSection(&DAT_00AA0418);
		DAT_00AA0468 = fopen(name, "wb");
		if (DAT_00AA0468) DAT_00AA0444 = 1;
		LeaveCriticalSection(&DAT_00AA0418);
		return DAT_00AA0468 != 0;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x0053E550
int __fastcall Audio_File_Open_Stream(char const * name)
{
	if (DAT_00AA0448 && !DAT_00AA0468) {
		EnterCriticalSection(&DAT_00AA0418);
		DAT_00AA0468 = fopen(name, "rb");
		DAT_00AA046C = 0;
		if (DAT_00AA0468) {
			DAT_00AA0444 = 2;
			if (STM_AccessCRTFileTransfer(DAT_00AA0460, DAT_00AA0468, STM_AccessTotalBytes(DAT_00AA0460), 0) != 1) {
				DAT_00AA046C = 1;
			}
		}
		LeaveCriticalSection(&DAT_00AA0418);
		return DAT_00AA0468 != 0;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x0053E5F0
void __fastcall Audio_File_Close_Stream(void)
{
	if (DAT_00AA0448) {
		EnterCriticalSection(&DAT_00AA0418);
		StreamerThreadFlush();
		DAT_00AA0444 = 0;
		if (DAT_00AA0468) {
			fclose(DAT_00AA0468);
			DAT_00AA0468 = 0;
		}
		LeaveCriticalSection(&DAT_00AA0418);
	}
}

// FUNCTION: GAMEMD 0x0053E6B0
void __fastcall StreamerThreadFlush(void)
{
	if (DAT_00AA0448) {
		EnterCriticalSection(&DAT_00AA0418);
		if (DAT_00AA0468 && DAT_00AA045C && DAT_00AA0444 == 1 && DAT_00AA0464) {
			STM_AccessCRTFileTransfer(DAT_00AA0464, DAT_00AA0468, STM_AccessTotalBytes(DAT_00AA0464), 0);
			fflush(DAT_00AA0468);
		}
		LeaveCriticalSection(&DAT_00AA0418);
	}
}

// FUNCTION: GAMEMD 0x0053E720
int __fastcall FUN_0053E720(void)
{
	return DAT_00AA0444;
}

int __fastcall Peek_Windows_Message(MSG * msg, HWND window, unsigned int filter_min, unsigned int filter_max, unsigned int remove);

// FUNCTION: GAMEMD 0x0053E730
int __fastcall Get_Windows_Message(MSG * msg, HWND window, unsigned int filter_min, unsigned int filter_max)
{
	int result;
	do {
		result = Peek_Windows_Message(msg, window, filter_min, filter_max, 1);
	} while (!result);
	if (msg->message == WM_QUIT) result = 0;
	return result;
}

// FUNCTION: GAMEMD 0x0053E770
int __fastcall Peek_Windows_Message(MSG * msg, HWND window, unsigned int filter_min, unsigned int filter_max, unsigned int remove)
{
	int result = 0;
	union {
		MouseRecord mouse;
		MessageRecord message;
	} rec;
	POINT pt;

	if (DAT_00AA0444 == 1 && MouseCursor) {
		GetCursorPos(&pt);
		DAT_00AA0434 = pt.x;
		DAT_00AA0438 = pt.y;
		MouseCursor->Convert_Coordinate(DAT_00AA0434, DAT_00AA0438);
		if (DAT_00AA0434 != DAT_00AA043C || DAT_00AA0438 != DAT_00AA0440) {
			rec.mouse.Type = 1;
			rec.mouse.Counter = MessageLoopCount;
			rec.mouse.Frame = ::Frame;
			EnterCriticalSection(&DAT_00AA0400);
			MouseCursor->Set_Mouse_Point(DAT_00AA0434, DAT_00AA0438);
			rec.mouse.X = DAT_00AA0434;
			rec.mouse.Y = DAT_00AA0438;
			DAT_00AA043C = DAT_00AA0434;
			DAT_00AA0440 = DAT_00AA0438;
			LeaveCriticalSection(&DAT_00AA0400);
			STM_AccessTransfer(DAT_00AA0460, &rec, 0x14);
		}
	}

top:
	if (DAT_00AA0444 == 2) {
		while (PeekMessageA(msg, 0, 0, 0, 1)) {
			if (msg->message == WM_KEYDOWN && msg->wParam == VK_ESCAPE) {
				Audio_File_Close_Stream();
				goto top;
			}
			if (msg->message == WM_PAINT) DispatchMessageA(msg);
		}
		for (;;) {
			if (!DAT_00AA0478) {
				unsigned int avail = STM_AccessTotalBytes(DAT_00AA0464);
				if (avail == 0) {
					if (DAT_00AA046C) {
						Audio_File_Close_Stream();
						goto top;
					}
					continue;
				}
				if (avail < 0xc) continue;
				STM_AccessTransfer(DAT_00AA0464, &DAT_00AA0368, 0xc);
				DAT_00AA0478 = 1;
			}
			if (DAT_00AA036C > (unsigned int)MessageLoopCount) return 0;
			DAT_00AA0478 = 0;
			if (DAT_00AA0370 == 1) {
				STM_AccessTransfer(DAT_00AA0464, &pt, 8);
				EnterCriticalSection(&DAT_00AA0400);
				DAT_00AA0434 = pt.x;
				DAT_00AA0438 = pt.y;
				if (MouseCursor) MouseCursor->Set_Mouse_Point(pt.x, pt.y);
				LeaveCriticalSection(&DAT_00AA0400);
			} else {
				STM_AccessTransfer(DAT_00AA0464, msg, 0x1c);
				msg->hwnd = (HWND)Audio_File_Window((int)msg->hwnd);
				if (msg->hwnd) {
					result = 1;
					break;
				}
			}
		}
	} else {
		result = PeekMessageA(msg, window, filter_min, filter_max, remove);
	}

	if (DAT_00AA0444 == 1 && result) {
		int index = Audio_File_Find((int)msg->hwnd);
		if (index < 0) {
			if (!remove) PeekMessageA(msg, window, filter_min, filter_max, 1);
			goto top;
		}
		rec.message.Type = 0;
		rec.message.Counter = MessageLoopCount;
		rec.message.Frame = ::Frame;
		rec.message.Message = *msg;
		rec.message.Message.hwnd = (HWND)index;
		STM_AccessTransfer(DAT_00AA0460, &rec, 0x28);
	}
	return result;
}

// FUNCTION: GAMEMD 0x0053EC00
void __fastcall Audio_File_Get_Cursor(int * x, int * y)
{
	if (DAT_00AA0448 && DAT_00AA0444) {
		EnterCriticalSection(&DAT_00AA0400);
		*x = DAT_00AA0434;
		*y = DAT_00AA0438;
		LeaveCriticalSection(&DAT_00AA0400);
	}
}

// FUNCTION: GAMEMD 0x0053EC40
void __fastcall Set_Key_State(int key, bool up)
{
	if (DAT_00AA0444) {
		DAT_00AA0168[key & 0xff] = up ? 0 : -0x8000;
	}
}

// FUNCTION: GAMEMD 0x0053EC70
short __fastcall FUN_0053EC70(int key)
{
	if (!DAT_00AA0444) return GetKeyState(key);
	return DAT_00AA0168[key & 0xff];
}

// FUNCTION: GAMEMD 0x0053EC90
short __fastcall FUN_0053EC90(int key)
{
	if (!DAT_00AA0444) return GetAsyncKeyState(key);
	return DAT_00AA0168[key & 0xff];
}
