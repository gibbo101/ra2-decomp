// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "vox.h"
#include "rect.h"
#include "geometry.h"
#include "motlib.h"
#include "debugpage.h"
#include "wwfile.h"
#include "voxel.hh"
#include "voc.h"
#include "audioctl.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <wchar.h>
#include <math.h>
#include "audpan.hh"

// SYNTHETIC: GAMEMD 0x005BBF70 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x005BBF90 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x005BBFC0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x005BBFE0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x005BC000 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x005BC020 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x005BC040 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x005BC060 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x005BC0A0 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x005BC0D0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x005BC100 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x005BC130 SYMBOL
// _$E35

extern int const DAT_007EDF88 = 32;

struct DebugPoint {
	int X;
	int Y;
	DebugPoint * Cell_Origin(int col, int row);
};

DebugPage * MonoPages[8];

extern HINSTANCE MonoInstance;
extern HWND MonoParent;
extern bool MonoWindowAllowed;
extern bool MonoWindowRequested;
extern bool MonoWindowVisible;
extern DebugPage * CurrentMonoPage;
extern HWND MonoWindow;
extern HGDIOBJ MonoFont;
TEXTMETRIC MonoFontMetrics;
extern void Mono_Window_Create(void);
extern void Mono_Window_Show(void);
extern void __fastcall Remove_Audio_File_Window(HWND);
extern void __fastcall Add_Audio_File_Window(HWND);
int MonoBackgroundColor;
int MonoWindowTextColor;
extern BOOL CALLBACK Debug_Window_Proc(HWND, UINT, WPARAM, LPARAM);

// SYNTHETIC: GAMEMD 0x005BC140 SYMBOL
// _$E38

// SYNTHETIC: GAMEMD 0x005BC160 SYMBOL
// _$E41

void Debug_Window_Reset_Pages(void);

// FUNCTION: GAMEMD 0x005BC180
void __fastcall Mono_Window_Init(HINSTANCE instance, HWND window, bool enabled)
{
	MonoInstance = instance;
	MonoParent = window;
	MonoWindowAllowed = enabled;
	for (int i = 0; i < ARRAY_SIZE(MonoPages); i++) {
		MonoPages[i] = new DebugPage(i);
	}
	CurrentMonoPage = MonoPages[0];
	Debug_Window_Reset_Pages();
	if (MonoWindowRequested && MonoWindowAllowed) {
		if (MonoWindow == NULL) {
			Mono_Window_Create();
		}
		MonoWindowVisible = true;
		ShowWindow(MonoWindow, SW_SHOWNORMAL);
		SetFocus(MonoParent);
	}
}

// FUNCTION: GAMEMD 0x005BC300
void Mono_Window_Shutdown(void)
{
	for (int i = 0; i < ARRAY_SIZE(MonoPages); i++) {
		if (MonoPages[i] != NULL) {
			delete MonoPages[i];
			MonoPages[i] = NULL;
		}
	}
	if (MonoWindow != NULL) {
		DeleteObject(MonoFont);
		Remove_Audio_File_Window(MonoWindow);
		DestroyWindow(MonoWindow);
		MonoFont = NULL;
		MonoWindow = NULL;
	}
}

// FUNCTION: GAMEMD 0x005BC370
void Debug_Window_Show_Or_Defer(void)
{
	if (MonoParent == NULL) {
		MonoWindowRequested = true;
		return;
	}
	Mono_Window_Show();
}

// FUNCTION: GAMEMD 0x005BC3C0
void Mono_Window_Show(void)
{
	if (MonoWindowAllowed) {
		if (MonoWindow == NULL) {
			Mono_Window_Create();
		}
		MonoWindowVisible = true;
		ShowWindow(MonoWindow, SW_SHOWNORMAL);
		SetFocus(MonoParent);
	}
}

// FUNCTION: GAMEMD 0x005BC400
void Mono_Window_Hide(void)
{
	MonoWindowRequested = false;
	if (MonoWindow != NULL) {
		MonoWindowVisible = false;
		ShowWindow(MonoWindow, SW_HIDE);
	}
}

// FUNCTION: GAMEMD 0x005BC420
int Debug_Window_Is_Shown(void)
{
	if (MonoWindowVisible || MonoWindowRequested) {
		return 1;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x005BC440
DebugPage * Debug_Window_Current_Page(void)
{
	return CurrentMonoPage;
}

// FUNCTION: GAMEMD 0x005BC450
DebugPage * __fastcall Debug_Window_Get_Page(int index)
{
	return MonoPages[index];
}

// FUNCTION: GAMEMD 0x005BC460
void __fastcall Debug_Window_Select_Page(int index)
{
	DebugPage * page = MonoPages[index];
	CurrentMonoPage = page;
	page->Reset();
	CurrentMonoPage->Refresh(0, 0, 80, 25);
}

// FUNCTION: GAMEMD 0x005BC4D0
void Debug_Window_Reset_Pages(void)
{
	for (int i = 0; i < ARRAY_SIZE(MonoPages); i++) {
		MonoPages[i]->Reset();
	}
}

// FUNCTION: GAMEMD 0x005BC530
void Mono_Window_Create(void)
{
	MonoWindow = CreateDialogParamA(MonoInstance, MAKEINTRESOURCE(248), MonoParent, (DLGPROC)Debug_Window_Proc, 0);
	Add_Audio_File_Window(MonoWindow);
	HDC dc = GetDC(MonoWindow);

	LOGFONT lf;
	lf.lfHeight = -MulDiv(8, GetDeviceCaps(dc, LOGPIXELSY), 72);
	lf.lfWidth = 0;
	lf.lfEscapement = 0;
	lf.lfOrientation = 0;
	lf.lfWeight = 0;
	lf.lfItalic = 0;
	lf.lfUnderline = 0;
	lf.lfStrikeOut = 0;
	lf.lfCharSet = ANSI_CHARSET;
	lf.lfOutPrecision = 0;
	lf.lfClipPrecision = 0;
	lf.lfQuality = 0;
	lf.lfPitchAndFamily = 0;
	static char const font_name[] = "Courier";
	strcpy(lf.lfFaceName, font_name);
	MonoFont = CreateFontIndirect(&lf);
	HGDIOBJ old = SelectObject(dc, MonoFont);
	GetTextMetrics(dc, &MonoFontMetrics);
	SelectObject(dc, old);
	MonoBackgroundColor = GetSysColor(COLOR_BTNFACE);
	MonoWindowTextColor = GetSysColor(COLOR_WINDOWTEXT);

	RECT rect;
	rect.left = 0;
	rect.top = 0;
	rect.right = MonoFontMetrics.tmMaxCharWidth * 79 + 20;
	rect.bottom = (MonoFontMetrics.tmHeight + MonoFontMetrics.tmExternalLeading) * 25 + 20;
	AdjustWindowRect(&rect, WS_CAPTION, FALSE);
	RECT parent;
	GetWindowRect(MonoParent, &parent);
	MoveWindow(MonoWindow, parent.right + 5, 0, rect.right - rect.left, rect.bottom - rect.top, TRUE);
	ShowWindow(MonoWindow, SW_HIDE);
	SetFocus(MonoParent);
	ReleaseDC(MonoWindow, dc);
}

int DebugNKeyToggle = 0;
int DebugVoxIndex = 0;
AudioController * DebugAudioControl = NULL;
int DebugStreamCount = 0;
int DebugVoxPriority = 0;

HINSTANCE MonoInstance = NULL;
HWND MonoParent = NULL;
bool MonoWindowAllowed = false;
bool MonoWindowRequested = false;
bool MonoWindowVisible = false;
DebugPage * CurrentMonoPage = NULL;
HWND MonoWindow = NULL;
HGDIOBJ MonoFont = NULL;

AudioController MonoAudioController;
#include "vector.h"
#include "voxtype.hh"
class VoxClass;
extern DynamicVectorClass<VoxClass *> VoxArray;
struct AudioStreamer;
struct AudioDevice;
extern AudioDevice * AudioGetDevice(void);
extern AudioStreamer * __fastcall AudioStreamerCreate(AudioDevice * dev, unsigned __int64 buffering);
extern void __fastcall AudioStreamerDestroy(AudioStreamer * as);
extern int __fastcall AudioStreamerPlayWAV(AudioStreamer * as, const char * filename, int mix_only);
extern void __fastcall AudioStreamerStop(AudioStreamer * as);
extern void Audio_Stop_All(void);
AudioStreamer * DebugStreams[5];

static void Init_Debug_Audio(void)
{
	if (DebugAudioControl == NULL) {
		AudioController * controller = &MonoAudioController;
		DebugAudioControl = controller;
		controller->Init();
	}
}

static void Start_Debug_Stream(void)
{
	if (DebugStreamCount < ARRAY_SIZE(DebugStreams)) {
		AudioStreamer * stream = AudioStreamerCreate(AudioGetDevice(), 5000);
		DebugStreams[DebugStreamCount] = stream;
		if (stream != NULL) {
			if (AudioStreamerPlayWAV(stream, "intro.wav", true) != 0) {
				DebugStreamCount++;
				return;
			}
			AudioStreamerDestroy(DebugStreams[DebugStreamCount]);
		}
	}
}

static void Stop_Debug_Stream(void)
{
	if (DebugStreamCount > 0) {
		AudioStreamer * last = DebugStreams[DebugStreamCount - 1];
		DebugStreamCount--;
		AudioStreamerStop(last);
		AudioStreamerDestroy(DebugStreams[DebugStreamCount]);
	}
}

// FUNCTION: GAMEMD 0x005BC6E0
BOOL CALLBACK Debug_Window_Proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	if (msg == WM_PAINT) {
		InvalidateRect(hwnd, NULL, TRUE);
		PAINTSTRUCT ps;
		BeginPaint(hwnd, &ps);
		DebugPage * page = Debug_Window_Current_Page();
		if (page != NULL) {
			page->Show();
		}
		EndPaint(hwnd, &ps);
		return TRUE;
	}
	if (msg == WM_CHAR) {
		Init_Debug_Audio();
		switch (wparam) {
		case '1':
		case '2':
		case '3':
		case '4':
			DebugVoxPriority = wparam - '1';
			return FALSE;
		case 'Q':
		case 'q':
			if (DebugVoxIndex > 16 || DebugVoxIndex >= VoxArray.Count()) {
				DebugVoxIndex = 0;
			}
			VoxClass::PlayIndex(DebugVoxIndex, VOX_TYPE_QUEUE, DebugVoxPriority);
			DebugVoxIndex++;
			return FALSE;
		case 'W':
		case 'w':
			if (DebugVoxIndex > 16 || DebugVoxIndex >= VoxArray.Count()) {
				DebugVoxIndex = 0;
			}
			VoxClass::PlayIndex(DebugVoxIndex, VOX_TYPE_STANDARD, DebugVoxPriority);
			DebugVoxIndex++;
			return FALSE;
		case 'E':
		case 'e':
			if (DebugVoxIndex > 16 || DebugVoxIndex >= VoxArray.Count()) {
				DebugVoxIndex = 0;
			}
			VoxClass::PlayIndex(DebugVoxIndex, VOX_TYPE_INTERRUPT, DebugVoxPriority);
			DebugVoxIndex++;
			return FALSE;
		case 'O':
		case 'o':
			if (DebugVoxIndex > 16 || DebugVoxIndex >= VoxArray.Count()) {
				DebugVoxIndex = 0;
			}
			VoxClass::PlayIndex(DebugVoxIndex, -1, -1);
			DebugVoxIndex++;
			return FALSE;
		case 'L':
		case 'l':
			if (DebugAudioControl->GetEvent() != NULL) {
				DebugAudioControl->End();
				return FALSE;
			}
			VocClass::PlayGlobal(VocClass::From_Name("TestEnvelopeFShift"), 1.0f, AUDIO_PAN_CENTER, DebugAudioControl);
			return FALSE;
		case 'T':
		case 't':
			VocClass::PlayGlobal(VocClass::From_Name("TestEffect"), 1.0f, AUDIO_PAN_CENTER, NULL);
			return FALSE;
		case '[':
			Start_Debug_Stream();
			return FALSE;
		case ']':
			Stop_Debug_Stream();
			return FALSE;
		case 'N':
		case 'n':
			DebugNKeyToggle = (DebugNKeyToggle == 0);
			return FALSE;
		case 'S':
		case 's':
			Audio_Stop_All();
			return FALSE;
		case 'A':
		case 'a':
			Debug_Window_Select_Page(5);
			return FALSE;
		case 'I':
		case 'i':
			Debug_Window_Select_Page(7);
			return FALSE;
		case 'M':
		case 'm':
			Debug_Window_Select_Page(6);
			return FALSE;
		case ',':
		case '<': {
			int next = Debug_Window_Current_Page()->Get_Index() + 1;
			if (next == ARRAY_SIZE(MonoPages)) {
				next = 0;
			}
			CurrentMonoPage = MonoPages[next];
			CurrentMonoPage->Reset();
			CurrentMonoPage->Refresh(0, 0, 80, 25);
			return FALSE;
		}
		case '.':
		case '>': {
			int prev = Debug_Window_Current_Page()->Get_Index() - 1;
			if (prev < 0) {
				prev = ARRAY_SIZE(MonoPages) - 1;
			}
			CurrentMonoPage = MonoPages[prev];
			CurrentMonoPage->Reset();
			CurrentMonoPage->Refresh(0, 0, 80, 25);
			return FALSE;
		}
		default:
			return FALSE;
		}
	}
	if (msg == WM_COMMAND) {
		Mono_Window_Hide();
		return TRUE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x005BCB60
DebugPoint * DebugPoint::Cell_Origin(int col, int row)
{
	DebugPoint p;
	p.X = MonoFontMetrics.tmMaxCharWidth * col + 10;
	p.Y = (MonoFontMetrics.tmHeight + MonoFontMetrics.tmExternalLeading) * row + 10;
	*this = p;
	return this;
}

// FUNCTION: GAMEMD 0x005BCB90
DebugPage::DebugPage(int index) :
	Index(index), CursorX(0), CursorY(0), WindowX(0), WindowY(0), Columns(80), Rows(25)
{
	Reset();
}

// FUNCTION: GAMEMD 0x005BCC20
void FUN_005BCC20(void)
{
}

// FUNCTION: GAMEMD 0x005BCC30
int DebugPage::Get_Index(void)
{
	return Index;
}

// FUNCTION: GAMEMD 0x005BCC40
void DebugPage::Set_Cursor(int x, int y)
{
	CursorX = x;
	CursorY = y;
}

// FUNCTION: GAMEMD 0x005BCC60
void DebugPage::Set_Window(int x, int y, int w, int h)
{
	WindowX = x;
	WindowY = y;
	Columns = w;
	Rows = h;
}

// FUNCTION: GAMEMD 0x005BCC90
void DebugPage::Reset(void)
{
	for (int row = 0; row < ARRAY_SIZE(Text[0]); row++) {
		for (int col = 0; col < ARRAY_SIZE(Text); col++) {
			Text[col][row] = ' ';
			Attr[col][row] = 0;
		}
	}
	Dirty = true;
	Refresh(0, 0, 80, 25);
}

// FUNCTION: GAMEMD 0x005BCCE0
bool DebugPage::Is_Dirty(void)
{
	return Dirty;
}

// FUNCTION: GAMEMD 0x005BCCF0
void DebugPage::Show(void)
{
	if (MonoWindowVisible) {
		if (CurrentMonoPage != this) {
			CurrentMonoPage = this;
			Reset();
		}
		Refresh(0, 0, 80, 25);
	}
}

// FUNCTION: GAMEMD 0x005BCD70
void DebugPage::Set_Pad(int value)
{
	if (MonoWindowVisible) {
		Pad[0] = value;
	}
}

// FUNCTION: GAMEMD 0x005BCD90
void DebugPage::Fill(int x, int y, int w, int h, int attr)
{
	if (MonoWindowVisible) {
		int cx = WindowX + x;
		int cy = WindowY + y;
		int ex = cx + w;
		int ey = cy + h;
		for (int row = cy; row < ey; row++) {
			for (int col = cx; col < ex; col++) {
				Attr[col][row] = attr;
			}
		}
		Refresh(cx, cy, w, h);
	}
}

// FUNCTION: GAMEMD 0x005BCE10
void DebugPage::Scroll_Vertical(int amount)
{
	if (MonoWindowVisible) {
		int x = WindowX;
		int y = WindowY;
		int w = Columns;
		int h = Rows;
		if (amount > 0) {
			for (int col = x; col < x + w; col++) {
				for (int row = y; row < y + h - 1; row++) {
					Text[col][row] = Text[col][row + 1];
					Attr[col][row] = Attr[col][row + 1];
				}
				Text[col][y + h - 1] = ' ';
				Attr[col][y + h - 1] = 0;
			}
		} else if (amount < 0) {
			for (int col = x; col < x + w; col++) {
				for (int row = y + h - 1; row > y; row--) {
					Text[col][row] = Text[col][row - 1];
					Attr[col][row] = Attr[col][row - 1];
				}
				Text[col][y] = ' ';
				Attr[col][y] = 0;
			}
		}
		Refresh(0, 0, 80, 25);
	}
}

// FUNCTION: GAMEMD 0x005BCF90
void DebugPage::Scroll_Horizontal(int amount)
{
	if (MonoWindowVisible) {
		int x = WindowX;
		int w = Columns;
		int y = WindowY;
		int h = Rows;
		if (amount > 0) {
			for (int row = y; row < y + h; row++) {
				for (int col = x; col < x + w - 1; col++) {
					Text[col][row] = Text[col + 1][row];
					Attr[col][row] = Attr[col + 1][row];
				}
				Text[x + w - 1][row] = ' ';
				Attr[x + w - 1][row] = 0;
			}
		} else if (amount < 0) {
			for (int row = y; row < y + h; row++) {
				for (int col = x + w - 1; col > x; col--) {
					Text[col][row] = Text[col - 1][row];
					Attr[col][row] = Attr[col - 1][row];
				}
				Text[x][row] = ' ';
				Attr[x][row] = 0;
			}
		}
		Refresh(0, 0, 80, 25);
	}
}

// FUNCTION: GAMEMD 0x005BD0D0
void DebugPage::Print_Raw(char const * text)
{
	if (MonoWindowVisible) {
		int cx = CursorX;
		int start = WindowX + cx;
		int row = WindowY + CursorY;
		int limit = Columns + WindowX;
		Dirty = false;
		int end = (int)strlen(text) + start;
		if (end > limit) {
			end = limit;
		}
		for (int col = start, i = 0; col < end; col++, i++) {
			char c = text[i];
			Text[col][row] = Translate(c);
			Attr[col][row] = Pad[0];
			if (c == '\n') {
				CursorX = 0;
				CursorY++;
			} else {
				CursorX++;
			}
		}
		Refresh(start, row, end - start, 1);
	}
}

// FUNCTION: GAMEMD 0x005BD1F0
void __cdecl Debug_Page_Printf(DebugPage * page, char const * format, ...)
{
	char buffer[256];
	if (MonoWindowVisible) {
		va_list args;
		va_start(args, format);
		vsprintf(buffer, format, args);
		buffer[sizeof(buffer) - 1] = '\0';
		page->Print_Raw(buffer);
	}
}

// FUNCTION: GAMEMD 0x005BD240
void __cdecl Printf(DebugPage * page, wchar_t const * format, ...)
{
	char buffer[256];
	wchar_t wide[256];
	if (MonoWindowVisible) {
		va_list args;
		va_start(args, format);
		vswprintf(wide, format, args);
		sprintf(buffer, "%S", wide);
		page->Print_Raw(buffer);
	}
}

// FUNCTION: GAMEMD 0x005BD2A0
void DebugPage::Print_At(char const * text, int x, int y, int attr)
{
	if (MonoWindowVisible) {
		CursorX = x;
		CursorY = y;
		Set_Pad(attr);
		Print_Raw(text);
	}
}

// FUNCTION: GAMEMD 0x005BD2E0
void DebugPage::Print_At(wchar_t const * text, int x, int y, int attr)
{
	char buffer[1024];
	if (MonoWindowVisible) {
		CursorX = x;
		CursorY = y;
		Set_Pad(attr);
		sprintf(buffer, "%S", text);
		Print_Raw(buffer);
	}
}

// FUNCTION: GAMEMD 0x005BD360
char DebugPage::Translate(char c)
{
	if (c == '\n') {
		return ' ';
	}
	if ((unsigned char)c == 0xB3) {
		return '|';
	}
	if ((unsigned char)c == 0xC4) {
		return '-';
	}
	if ((unsigned char)c == 0xCD) {
		return '=';
	}
	if ((unsigned char)c == 0xDA || (unsigned char)c == 0xC2 || (unsigned char)c == 0xBF ||
		(unsigned char)c == 0xC6 || (unsigned char)c == 0xC3 || (unsigned char)c == 0xD1 ||
		(unsigned char)c == 0xC5 || (unsigned char)c == 0xD8 || (unsigned char)c == 0xB5 ||
		(unsigned char)c == 0xC0 || (unsigned char)c == 0xC1 || (unsigned char)c == 0xD9 ||
		(unsigned char)c == 0xD5 || (unsigned char)c == 0xB4) {
		return '+';
	}
	return c;
}

// FUNCTION: GAMEMD 0x005BD3D0
void DebugPage::Draw_Cell(HDC dc, int col, int row)
{
	int attr = Attr[col][row];
	if (attr != Pad[1]) {
		if (attr == 1) {
			SetBkColor(dc, MonoWindowTextColor);
			SetTextColor(dc, MonoBackgroundColor);
		} else {
			SetBkColor(dc, MonoBackgroundColor);
			SetTextColor(dc, MonoWindowTextColor);
		}
		Pad[1] = attr;
	}
	char ch = Text[col][row];
	DebugPoint origin;
	origin.Cell_Origin(col, row);
	TextOutA(dc, origin.X, origin.Y, &ch, 1);
}

// FUNCTION: GAMEMD 0x005BD490
void DebugPage::Refresh(int x, int y, int w, int h)
{
	if (MonoWindowVisible && this == CurrentMonoPage) {
		HDC dc = GetDC(MonoWindow);
		SetBkMode(dc, OPAQUE);
		SetBkColor(dc, MonoBackgroundColor);
		SetTextColor(dc, MonoWindowTextColor);
		if (dc) {
			HGDIOBJ old = SelectObject(dc, MonoFont);
			for (int row = y; row < y + h; row++) {
				for (int col = x; col < x + w; col++) {
					Draw_Cell(dc, col, row);
				}
			}
			SelectObject(dc, old);
			ReleaseDC(MonoWindow, dc);
		}
	}
}

// FUNCTION: GAMEMD 0x005BD560
MotionLibrary::MotionLibrary() :
	LoadFailed(false),
	LayerCount(0),
	FrameCount(0),
	LayerMatrices(NULL)
{
}

// FUNCTION: GAMEMD 0x005BD570
MotionLibrary::MotionLibrary(FileClass & file) :
	LoadFailed(false),
	LayerCount(0),
	FrameCount(0),
	LayerMatrices(NULL)
{
	if (!Read_File(file)) {
		LoadFailed = true;
	}
}

// FUNCTION: GAMEMD 0x005BD5A0
MotionLibrary::~MotionLibrary()
{
	Clear();
}

// FUNCTION: GAMEMD 0x005BD5C0
BOOL MotionLibrary::Read_File(FileClass & file)
{
	Clear();

	bool result = file.Open(FileClass::READ) != 0;
	if (!result) {
		return(false);
	}

	VoxelAnimFileHeaderStruct header;

	file.Read(&header, sizeof(header));
	LayerCount = header.LayerCount;
	FrameCount = header.FrameCount;
	if (LayerMatrices != NULL) {
		delete [] LayerMatrices;
	}

	int count = LayerCount * FrameCount;
	LayerMatrices = new Matrix3D[count];

	if (LayerMatrices == NULL) {
		LayerMatrices = NULL;
		file.Close();
		return(false);
	}

	file.Seek(MAX_VOXEL_NAME_LENGTH * LayerCount);

	for (unsigned frame = 0; frame < FrameCount; frame++) {
		for (unsigned layer = 0; layer < LayerCount; layer++) {
			float m[12];
			if (file.Read(&m, sizeof(m)) == sizeof(m)) {
				LayerMatrices[layer + frame * LayerCount] = Matrix3D(m);
			} else {
				file.Close();
				Clear();
				return(false);
			}
		}
	}

	file.Close();
	return(true);
}

// FUNCTION: GAMEMD 0x005BD730
void MotionLibrary::Scale(float scale)
{
	for (unsigned frame = 0; frame < FrameCount; frame++) {
		for (unsigned layer = 0; layer < LayerCount; layer++) {
			LayerMatrices[layer + frame * LayerCount][0].W = scale * LayerMatrices[layer + frame * LayerCount][0].W;
			LayerMatrices[layer + frame * LayerCount][1].W = scale * LayerMatrices[layer + frame * LayerCount][1].W;
			LayerMatrices[layer + frame * LayerCount][2].W = scale * LayerMatrices[layer + frame * LayerCount][2].W;
		}
	}
}

// FUNCTION: GAMEMD 0x005BD7C0
void MotionLibrary::Clear()
{
	if (LayerMatrices != NULL) {
		delete [] LayerMatrices;
	}
	LayerMatrices = NULL;
}
