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

enum AudioFileModeType {
	AUDIO_FILE_CLOSED,
	AUDIO_FILE_RECORD,
	AUDIO_FILE_PLAYBACK
};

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

// Kinds of entry in a session recording.
#define AUDIO_RECORD_MESSAGE	0
#define AUDIO_RECORD_MOUSE		1

DWORD WINAPI Audio_File_Thread(StreamerThreadData * data);
void __fastcall Audio_File_Shutdown(void);
void __fastcall Add_Audio_File_Window(HWND window);

short KeyStates[256] = {0};
int AudioFileNextFrame = 0;
unsigned int AudioFileNextCount = 0;
int AudioFileNextType = 0;
int AudioFileWindowSlots = 0;

StreamerThreadData AudioFileThread = {0};
HANDLE AudioFileThreadHandle = NULL;
DWORD AudioFileThreadId = 0;
CRITICAL_SECTION AudioFileCursorLock = {0};
CRITICAL_SECTION AudioFileLock = {0};

int MessageLoopCount = 0;
int AudioFileCursorX = 0;
int AudioFileCursorY = 0;
int AudioFileLastCursorX = 0;
int AudioFileLastCursorY = 0;
int AudioFileMode = AUDIO_FILE_CLOSED;
int AudioFileReady = 0;
int * AudioFileWindows = NULL;
int AudioFileWindowCount = 0;
int AudioFileLocksReady = 0;
int AudioFileThreadRunning = 0;

STM_STREAM * AudioFileRing = NULL;
STM_ACCESS * AudioFileReadQueue = NULL;
STM_ACCESS * AudioFileFlushQueue = NULL;
FILE * AudioFileStream = NULL;
int AudioFileFillFailed = 0;
int AudioFileFoundId = 0;
int AudioFileFoundIndex = 0;
int AudioFileHeaderRead = 0;

// FUNCTION: GAMEMD 0x0053DE00
int __fastcall Audio_File_Init(int count, int size)
{
	char message[0x400];

	InitializeCriticalSection(&AudioFileLock);
	InitializeCriticalSection(&AudioFileCursorLock);
	AudioFileLocksReady = 1;
	if (count > 0) {
		if (size < 0x2800) size = 0x2800;
		AudioFileWindows = new int[count];
		if (AudioFileWindows) {
			memset(AudioFileWindows, 0, count * sizeof(HWND));
			AudioFileWindowCount = 0;
			AudioFileWindowSlots = count;
			AudioFileThread.Stop = 0;
			AudioFileThread.Done = 0;
			AudioFileThread.Flag = 0;
			AudioFileThread.Period = 100;
			AudioFileThread.Ticks = 0;
			AudioServiceInfoInit(&AudioFileThread.Timer);
			AudioServiceSetInterval(&AudioFileThread.Timer, AudioFileThread.Period);
			AudioServiceSetMustServiceInterval(&AudioFileThread.Timer, AudioFileThread.Period * 4);
			AudioServiceSetResetInterval(&AudioFileThread.Timer, AudioFileThread.Period * 4);
			AudioFileThreadHandle = CreateThread(NULL, 0x1000, (LPTHREAD_START_ROUTINE)Audio_File_Thread, &AudioFileThread, 0, &AudioFileThreadId);
			if (AudioFileThreadHandle) {
				AudioFileThreadRunning = 1;
				if (!SetThreadPriority(AudioFileThreadHandle, THREAD_PRIORITY_HIGHEST)) {
					FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM, NULL, GetLastError(), 0, message, ARRAY_SIZE(message), NULL);
					DebugString("Unable to change the priority of the Streamer Thread - %s\n", message);
				} else {
					AudioFileRing = STM_StreamCreate();
					if (AudioFileRing) {
						if (STM_StreamCreateSBuffers(AudioFileRing, 1, size, 0)) {
							STM_StreamReset(AudioFileRing);
							AudioFileReadQueue = STM_StreamAcquireAccess(AudioFileRing, 0);
							AudioFileFlushQueue = STM_StreamAcquireAccess(AudioFileRing, 1);
							if (AudioFileReadQueue && AudioFileFlushQueue) {
								HWND window = MainWindow;
								AudioFileReady = 1;
								memset(KeyStates, 0, sizeof(KeyStates));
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
		STM_STREAM * stream = AudioFileRing;
		if (AudioFileRing && AudioFileMode && AudioFileStream) {
			EnterCriticalSection(&AudioFileLock);
			if (AudioFileMode == AUDIO_FILE_PLAYBACK && STM_StreamTotalBytesIn(stream) < (unsigned int)STM_StreamTotalBytes(stream) / 2) {
				if (AudioFileReadQueue) {
					int transferred;
					if (STM_AccessCRTFileTransfer(AudioFileReadQueue, AudioFileStream, STM_StreamTotalBytesTillFull(stream), &transferred) != STM_OK) {
						AudioFileFillFailed = 1;
					}
				}
			} else if (AudioFileMode == AUDIO_FILE_RECORD && STM_StreamTotalBytesTillFull(stream) < (unsigned int)STM_StreamTotalBytes(stream) / 2) {
				if (AudioFileFlushQueue) {
					STM_AccessCRTFileTransfer(AudioFileFlushQueue, AudioFileStream, (unsigned int)STM_StreamTotalBytes(stream) / 2, NULL);
					fflush(AudioFileStream);
				}
			}
			LeaveCriticalSection(&AudioFileLock);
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
	if (AudioFileReady) {
		StreamerThreadFlush();
		Audio_File_Close_Stream();
	}
	if (AudioFileWindows) {
		delete AudioFileWindows;
		AudioFileWindows = NULL;
	}
	AudioFileWindowCount = 0;
	if (AudioFileThreadRunning) {
		AudioFileThread.Stop = 1;
		while (!AudioFileThread.Done) Sleep(0);
		WaitForSingleObject(AudioFileThreadHandle, 5000);
		CloseHandle(AudioFileThreadHandle);
		AudioFileThreadRunning = 0;
	}
	if (AudioFileReadQueue) {
		STM_AccessRelease(AudioFileReadQueue);
		AudioFileReadQueue = NULL;
	}
	if (AudioFileFlushQueue) {
		STM_AccessRelease(AudioFileFlushQueue);
		AudioFileFlushQueue = NULL;
	}
	if (AudioFileRing) {
		STM_StreamDestroy(AudioFileRing);
		AudioFileRing = NULL;
	}
	if (AudioFileLocksReady) {
		DeleteCriticalSection(&AudioFileLock);
		DeleteCriticalSection(&AudioFileCursorLock);
		AudioFileLocksReady = 0;
	}
	AudioFileReady = 0;
}

// FUNCTION: GAMEMD 0x0053E3C0
void __fastcall Add_Audio_File_Window(HWND window)
{
	if (AudioFileReady && window) {
		int * slot = AudioFileWindows;
		int * empty = NULL;
		for (int i = 1; i < AudioFileWindowSlots; i++, slot++) {
			if (!*slot) {
				if (!empty) empty = slot;
			} else if (*slot == (int)window) {
				return;
			}
		}
		if (empty) {
			*empty = (int)window;
			AudioFileWindowCount++;
		}
	}
}

// FUNCTION: GAMEMD 0x0053E420
void __fastcall Remove_Audio_File_Window(HWND window)
{
	if (AudioFileReady && window) {
		int count = AudioFileWindowSlots;
		int * slot = AudioFileWindows;
		for (int i = 1; i < count; i++, slot++) {
			if (*slot == (int)window) {
				*slot = NULL;
				AudioFileWindowCount--;
				return;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0053E470
int __fastcall Audio_File_Find(int value)
{
	if (AudioFileReady) {
		int cached = AudioFileFoundId;
		int * table = AudioFileWindows;
		if (value == cached) return AudioFileFoundIndex;
		int count = AudioFileWindowSlots;
		for (int i = 0; i < count; i++) {
			if (table[i] == value) {
				AudioFileFoundId = value;
				AudioFileFoundIndex = i;
				return i;
			}
		}
	}
	return -1;
}

// FUNCTION: GAMEMD 0x0053E4C0
int __fastcall Audio_File_Window(int index)
{
	if (AudioFileReady && index >= 0 && index < AudioFileWindowSlots) return AudioFileWindows[index];
	return NULL;
}

// FUNCTION: GAMEMD 0x0053E4F0
int __fastcall Audio_File_Record(char const * name)
{
	if (AudioFileReady && !AudioFileStream) {
		EnterCriticalSection(&AudioFileLock);
		AudioFileStream = fopen(name, "wb");
		if (AudioFileStream) AudioFileMode = AUDIO_FILE_RECORD;
		LeaveCriticalSection(&AudioFileLock);
		return AudioFileStream != NULL;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x0053E550
int __fastcall Audio_File_Open_Stream(char const * name)
{
	if (AudioFileReady && !AudioFileStream) {
		EnterCriticalSection(&AudioFileLock);
		AudioFileStream = fopen(name, "rb");
		AudioFileFillFailed = 0;
		if (AudioFileStream) {
			AudioFileMode = AUDIO_FILE_PLAYBACK;
			if (STM_AccessCRTFileTransfer(AudioFileReadQueue, AudioFileStream, STM_AccessTotalBytes(AudioFileReadQueue), NULL) != STM_OK) {
				AudioFileFillFailed = 1;
			}
		}
		LeaveCriticalSection(&AudioFileLock);
		return AudioFileStream != NULL;
	}
	return false;
}

// FUNCTION: GAMEMD 0x0053E5F0
void __fastcall Audio_File_Close_Stream(void)
{
	if (AudioFileReady) {
		EnterCriticalSection(&AudioFileLock);
		StreamerThreadFlush();
		AudioFileMode = AUDIO_FILE_CLOSED;
		if (AudioFileStream) {
			fclose(AudioFileStream);
			AudioFileStream = NULL;
		}
		LeaveCriticalSection(&AudioFileLock);
	}
}

// FUNCTION: GAMEMD 0x0053E6B0
void __fastcall StreamerThreadFlush(void)
{
	if (AudioFileReady) {
		EnterCriticalSection(&AudioFileLock);
		if (AudioFileStream && AudioFileRing && AudioFileMode == AUDIO_FILE_RECORD && AudioFileFlushQueue) {
			STM_AccessCRTFileTransfer(AudioFileFlushQueue, AudioFileStream, STM_AccessTotalBytes(AudioFileFlushQueue), NULL);
			fflush(AudioFileStream);
		}
		LeaveCriticalSection(&AudioFileLock);
	}
}

// FUNCTION: GAMEMD 0x0053E720
int __fastcall Get_Input_Record_Mode(void)
{
	return AudioFileMode;
}

int __fastcall Peek_Windows_Message(MSG * msg, HWND window, unsigned int filter_min, unsigned int filter_max, unsigned int remove);

// FUNCTION: GAMEMD 0x0053E730
int __fastcall Get_Windows_Message(MSG * msg, HWND window, unsigned int filter_min, unsigned int filter_max)
{
	int result;
	do {
		result = Peek_Windows_Message(msg, window, filter_min, filter_max, PM_REMOVE);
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

	if (AudioFileMode == AUDIO_FILE_RECORD && MouseCursor) {
		GetCursorPos(&pt);
		AudioFileCursorX = pt.x;
		AudioFileCursorY = pt.y;
		MouseCursor->Convert_Coordinate(AudioFileCursorX, AudioFileCursorY);
		if (AudioFileCursorX != AudioFileLastCursorX || AudioFileCursorY != AudioFileLastCursorY) {
			rec.mouse.Type = AUDIO_RECORD_MOUSE;
			rec.mouse.Counter = MessageLoopCount;
			rec.mouse.Frame = ::Frame;
			EnterCriticalSection(&AudioFileCursorLock);
			MouseCursor->Set_Mouse_Point(AudioFileCursorX, AudioFileCursorY);
			rec.mouse.X = AudioFileCursorX;
			rec.mouse.Y = AudioFileCursorY;
			AudioFileLastCursorX = AudioFileCursorX;
			AudioFileLastCursorY = AudioFileCursorY;
			LeaveCriticalSection(&AudioFileCursorLock);
			STM_AccessTransfer(AudioFileReadQueue, &rec, 0x14);
		}
	}

	for (;;) {
		if (AudioFileMode == AUDIO_FILE_PLAYBACK) {
			bool restart = false;
			while (PeekMessageA(msg, NULL, 0, 0, PM_REMOVE)) {
				if (msg->message == WM_KEYDOWN && msg->wParam == VK_ESCAPE) {
					Audio_File_Close_Stream();
					restart = true;
					break;
				}
				if (msg->message == WM_PAINT) DispatchMessageA(msg);
			}
			if (restart) continue;
			for (;;) {
				if (!AudioFileHeaderRead) {
					unsigned int avail = STM_AccessTotalBytes(AudioFileFlushQueue);
					if (avail == 0) {
						if (AudioFileFillFailed) {
							Audio_File_Close_Stream();
							restart = true;
							break;
						}
						continue;
					}
					if (avail < 0xc) continue;
					STM_AccessTransfer(AudioFileFlushQueue, &AudioFileNextFrame, 0xc);
					AudioFileHeaderRead = 1;
				}
				if (AudioFileNextCount > (unsigned int)MessageLoopCount) return 0;
				AudioFileHeaderRead = 0;
				if (AudioFileNextType == AUDIO_RECORD_MOUSE) {
					STM_AccessTransfer(AudioFileFlushQueue, &pt, sizeof(pt));
					EnterCriticalSection(&AudioFileCursorLock);
					AudioFileCursorX = pt.x;
					AudioFileCursorY = pt.y;
					if (MouseCursor) MouseCursor->Set_Mouse_Point(pt.x, pt.y);
					LeaveCriticalSection(&AudioFileCursorLock);
				} else {
					STM_AccessTransfer(AudioFileFlushQueue, msg, sizeof(MSG));
					msg->hwnd = (HWND)Audio_File_Window((int)msg->hwnd);
					if (msg->hwnd) {
						result = 1;
						break;
					}
				}
			}
			if (restart) continue;
		} else {
			result = PeekMessageA(msg, window, filter_min, filter_max, remove);
		}

		if (AudioFileMode == AUDIO_FILE_RECORD && result) {
			int index = Audio_File_Find((int)msg->hwnd);
			if (index < 0) {
				if (!remove) PeekMessageA(msg, window, filter_min, filter_max, PM_REMOVE);
				continue;
			}
			rec.message.Type = AUDIO_RECORD_MESSAGE;
			rec.message.Counter = MessageLoopCount;
			rec.message.Frame = ::Frame;
			rec.message.Message = *msg;
			rec.message.Message.hwnd = (HWND)index;
			STM_AccessTransfer(AudioFileReadQueue, &rec, sizeof(rec));
		}
		return result;
	}
}

// FUNCTION: GAMEMD 0x0053EC00
void __fastcall Audio_File_Get_Cursor(int * x, int * y)
{
	if (AudioFileReady && AudioFileMode) {
		EnterCriticalSection(&AudioFileCursorLock);
		*x = AudioFileCursorX;
		*y = AudioFileCursorY;
		LeaveCriticalSection(&AudioFileCursorLock);
	}
}

// FUNCTION: GAMEMD 0x0053EC40
void __fastcall Set_Key_State(int key, bool up)
{
	if (AudioFileMode) {
		KeyStates[key & 0xff] = up ? 0 : -0x8000;
	}
}

// FUNCTION: GAMEMD 0x0053EC70
short __fastcall Get_Key_State(int key)
{
	if (!AudioFileMode) return GetKeyState(key);
	return KeyStates[key & 0xff];
}

// FUNCTION: GAMEMD 0x0053EC90
short __fastcall Get_Async_Key_State(int key)
{
	if (!AudioFileMode) return GetAsyncKeyState(key);
	return KeyStates[key & 0xff];
}
