// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include <windows.h>
#include <imm.h>
#include "ftimer.h"
#include "winstub.h"
#include "_keyboar.h"
#include "_map.h"
#include "_rect.h"
#include "_surface.h"
#include "_tooltip.h"
#include "ccfile.h"
#include "cctooltip.h"
#include "cdcntrl.h"
#include "convert.h"
#include "dbgprint.h"
#include "draw.h"
#include "dsaudio.h"
#include "dsurface.h"
#include "globals.h"
#include "init.h"
#include "misc.h"
#include "movie.h"
#include "movies.h"
#include "ownrdraw.h"
#include "pcx.h"
#include "resource.h"
#include "theme.h"
#include "webbrowser.h"
#include "win.h"
#include "windlg.h"
#include "winfix.h"
#include "wsproto.h"
#include "wwmous.h"
#include "mainopt.h"
#include "conquer.h"
#include "bsurface.h"
#include <commctrl.h>
#include <math.h>
#include "geometry.h"

// Class name and title of the game window.
#define WINDOW_NAME	"Yuri's Revenge"

HINSTANCE ProgramInstance;

HWND MainWindow;

// SYNTHETIC: GAMEMD 0x007771B0 SYMBOL
// _$E2

// SYNTHETIC: GAMEMD 0x007771D0 SYMBOL
// _$E9
// SYNTHETIC: GAMEMD 0x00777200 SYMBOL
// _$E12
// SYNTHETIC: GAMEMD 0x00777220 SYMBOL
// _$E15
// SYNTHETIC: GAMEMD 0x00777240 SYMBOL
// _$E18
// SYNTHETIC: GAMEMD 0x00777260 SYMBOL
// _$E21
// SYNTHETIC: GAMEMD 0x00777280 SYMBOL
// _$E24
// SYNTHETIC: GAMEMD 0x007772A0 SYMBOL
// _$E27
// SYNTHETIC: GAMEMD 0x007772E0 SYMBOL
// _$E30
// SYNTHETIC: GAMEMD 0x00777310 SYMBOL
// _$E33
// SYNTHETIC: GAMEMD 0x00777340 SYMBOL
// _$E36
// SYNTHETIC: GAMEMD 0x00777370 SYMBOL
// _$E39
// SYNTHETIC: GAMEMD 0x00777380 SYMBOL
// _$E42

namespace Game { HIMC hIMC; }

void __cdecl DebugString(char const * format, ...);
void __fastcall Pause_Ingame_Movie(bool state);
void Audio_Focus_Lose(void);
void Audio_Focus_Regain(void);

extern Mouse * MouseCursor;
bool _MouseCaptured = false;
bool _MouseWheel = false;
int DAT_00849E68 = 1;
ThemeType OldTheme = THEME_NONE;

// SYNTHETIC: GAMEMD 0x007773A0 SYMBOL
// _$E45

// FUNCTION: GAMEMD 0x007773C0
void Focus_Loss(void)
{
	DebugString("Focus_Loss()\n");
	Pause_Ingame_Movie(true);
	Audio_Focus_Lose();
	if (MouseCursor) {
		_MouseCaptured = MouseCursor->Is_Captured();
		DebugString("Focus_Loss(): _MouseCaptured = %s\n", _MouseCaptured ? "true" : "false");
		MouseCursor->Release_Mouse();
	}
}


// FUNCTION: GAMEMD 0x00777420
void Focus_Restore(void)
{
	DebugString("Focus_Restore()\n");
	Audio_Focus_Regain();
	DebugString("Focus_Restore(): _MouseCaptured = %s\n", _MouseCaptured ? "true" : "false");
	if (MouseCursor && _MouseCaptured == true && !Debug_Map) {
		MouseCursor->Capture_Mouse();
	}
	if (!WindowedMode) {
		if (AlternateSurface != NULL) {
			((DSurface *)AlternateSurface)->Restore_Check();
		}
		if (HiddenSurface != NULL) {
			((DSurface *)HiddenSurface)->Restore_Check();
		}
		if (CompositeSurface != NULL && ((DSurface *)CompositeSurface)->Restore_Check()) {
			if (!ScenarioActive || ::Frame > 16) {
				CompositeSurface->Fill(0);
			}
		}
		if (TileSurface != NULL && ((DSurface *)TileSurface)->Restore_Check()) {
			if (!ScenarioActive || ::Frame > 16) {
				TileSurface->Fill(0);
			}
		}
		if (SidebarSurface != NULL && ((DSurface *)SidebarSurface)->Restore_Check()) {
			Map.IsForceCompleteRedraw = true;
			if (!ScenarioActive || ::Frame > 16) {
				SidebarSurface->Fill(0);
			}
		}
		if (VisibleSurface != NULL && ((DSurface *)VisibleSurface)->Restore_Check()) {
			if (!ScenarioActive || ::Frame > 16) {
				VisibleSurface->Fill_Rect(VisibleRect, 0);
			}
		}
	}
	Map.Flag_To_Redraw(GS_REDRAW_ALL);
	InvalidateRect(MainWindow, 0, 0);
	Pause_Ingame_Movie(false);
	if (WS_Top_Window()) {
		SetActiveWindow(WS_Top_Window());
		SetFocus(WS_Top_Window());
	}
}

namespace Game { bool __fastcall IsMoviePlaying(void); void __fastcall BlitMovie(void); }
#ifndef WM_MOUSEWHEEL
#define WM_MOUSEWHEEL (WM_MOUSELAST+1)
#endif
#ifndef GET_WHEEL_DELTA_WPARAM
#define GET_WHEEL_DELTA_WPARAM(wParam) ((short)HIWORD(wParam))
#endif
extern bool MainWindowMinimized;
namespace OwnerDraw {
	int IMECompositionStringLength = 0;
	int IMECompositionCursorPos = 0;
	int IMEComposing = 0;
}
int IMEResult = 0;
wchar_t IMEResultString[257];
extern Mouse * MouseCursor;

namespace OwnerDraw { int __fastcall ServiceIMEMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam); }

// FUNCTION: GAMEMD 0x007775C0
LRESULT CALLBACK Windows_Procedure(HWND hwnd, UINT message, UINT wParam, LONG lParam)
{
	if (PacketTransport) {
		if (message == (UINT) PacketTransport->Protocol_Event_Message(INVALID_SOCKET) || message == WM_UDPASYNCEVENT + 1) {
			if (PacketTransport->Message_Handler(hwnd, message, wParam, lParam)) {
				return(DefWindowProc(hwnd, message, wParam, lParam));
			} else {
				return(0);
			}
		}
	}

	Map.Message_Handler(hwnd, message, wParam, lParam);

	if (MainWindow) {
		GetMenu(MainWindow);
	}

	if (OwnerDraw::ServiceIMEMessage(hwnd, message, wParam, lParam)) {
		DebugString("Default\n");
		return(IMEResult);
	}

	switch (message) {
		case WM_SHOWWINDOW:
			return(0);

		case WM_PAINT:
			if (SpecialDialog == SDLG_NONE) {
				if (GameInFocus == true || WindowedMode == true) {
					if (MouseCursor != NULL && VisibleSurface != NULL && HiddenSurface != NULL && CompositeSurface != NULL) {
						if (ScenarioActive == true) {
							Update_Visible_Surface(MouseCursor->Is_Captured(), CompositeSurface);
							Map.Blit_Sidebar(true);
							ValidateRect(hwnd, NULL);
							break;
						} else if (Game::IsMoviePlaying()) {
							Game::BlitMovie();
							ValidateRect(hwnd, NULL);
							break;
						} else if (!Is_Web_Browser_Visible()) {
							Update_Visible_Surface(MouseCursor->Is_Captured(), HiddenSurface);
						}
					}
				}
			}
			ValidateRect(hwnd, NULL);
			break;

		case WM_ERASEBKGND:
			return(1);

		case WM_CREATE:
			ToolTips = new CCToolTip(hwnd);
			break;

		case WM_MOVE:
			if (WindowedMode == true && MouseCursor != NULL) {
				((WWMouseClass *)MouseCursor)->Calc_Confining_Rect();
			}
			break;

		case WM_DESTROY:
			if (ToolTips != NULL) {
				delete ToolTips;
				ToolTips = NULL;
			}
			MainWindow = 0;
			switch (ReadyToQuit) {
				default:
				case 1:
					ReadyToQuit = 2;
					break;

				case 0:
					break;
			}
			return(0);

		case WM_SYSCOMMAND:
			switch (wParam) {
				case SC_CLOSE:
					return(0);

				case SC_MINIMIZE:
					MainWindowMinimized = true;
					break;

				case SC_RESTORE:
					MainWindowMinimized = false;
					break;

				case SC_SCREENSAVE:
					return(0);
			}
			break;

		case WM_ACTIVATEAPP:
			if (hwnd == MainWindow && GameInFocus != (wParam != 0)) {
				GameInFocus = (wParam != 0);
				if (!GameInFocus) {
					Focus_Loss();
					DebugString("Focus lost\n");
				} else {
					Focus_Restore();
					DebugString("Focus gained\n");
				}
				SurfacesRestored = true;
			}
			return(0);

		case WM_RBUTTONUP:
			Map.Set_Scroll_Coasting_Allowed(false);
			break;

		case WM_MOVING:
			return(On_WM_MOVING(hwnd, wParam, lParam));

		case WM_MOUSEWHEEL:
			if (!_MouseWheel) {
				_MouseWheel = true;
				if (GET_WHEEL_DELTA_WPARAM(wParam) < 0) {
					Execute_Command("SidebarDown");
				} else {
					Execute_Command("SidebarUp");
				}
				_MouseWheel = false;
			}
			break;
	}

	if (Keyboard->Message_Handler(hwnd, message, wParam, lParam)) {
		return(0);
	}

	if (message == WM_IME_CHAR) {
		int length = wcslen(IMEResultString);
		char mb[4];
		int wc;
		if (wParam & 0xFF00) {
			mb[0] = (char)(wParam >> 8);
			mb[1] = (char)wParam;
			mb[2] = 0;
		} else {
			mb[0] = (char)wParam;
			mb[1] = 0;
		}
		int converted = MultiByteToWideChar(CP_ACP, 0, mb, strlen(mb), (LPWSTR)&wc, 1);
		IMEResultString[length] = (converted == 1) ? wc : 0;
		IMEResultString[length + 1] = 0;
		return(0);
	}

	return(DefWindowProc(hwnd, message, wParam, lParam));
}

// FUNCTION: GAMEMD 0x00777AB0
void Build_Info(void)
{
}

// FUNCTION: GAMEMD 0x00777AC0
void Build_Date_String(char * buffer, int buflen)
{
	SYSTEMTIME systime;

	if (FileTimeToSystemTime ((LPFILETIME)(&BuildDate[28]), &systime) ) {
		sprintf(buffer, "%02d/%02d/%04d - %02d:%02d:%02d", systime.wMonth, systime.wDay, systime.wYear, systime.wHour, systime.wMinute, systime.wSecond);
	}
}

// FUNCTION: GAMEMD 0x00777B30
char *Build_Number_String(char * buffer, int buflen)
{
	sprintf (buffer, "%d", *(unsigned int*)(&BuildNumber[28]));
	return(buffer);
}

// FUNCTION: GAMEMD 0x00777B50
int Channel_Version(void)
{
	return(*(unsigned int *)&BuildNumber[28]);
}

// FUNCTION: GAMEMD 0x00777B60
char *Build_By_String(char * buffer, int buflen)
{
	strncpy(buffer, &BuildNumber[32], 32);
	return(buffer);
}

// FUNCTION: GAMEMD 0x00777B80
char *Build_By_Initials(char * buffer, int buflen)
{
	buffer[0] = BuildNumber[32];
	buffer[1] = 0;
	buffer[2] = 0;

	char *lastname = strchr(&BuildNumber[32], '_');
	if (lastname) {
		buffer[1] = lastname[1];
	}
	return(buffer);
}

// FUNCTION: GAMEMD 0x00777BB0
char *Build_Version_String(char * buffer, int buflen)
{
	char _buffer1[128];
	char _buffer2[128];

	sprintf(buffer, "%s-%s", Build_By_Initials(_buffer2, sizeof(_buffer2)), Build_Number_String(_buffer1, sizeof(_buffer1)));
	return(buffer);
}

HICON ProgramIcon;
HCURSOR ProgramCursor;
int ShowCommand;
extern "C" unsigned int __cdecl _mbsnccnt(const unsigned char * string, unsigned int count);

namespace OwnerDraw {
	wchar_t IMECompositionString[257];
	void CancelIMEComposition(void);
	void UpdateIMECompositionString(void);
}

// FUNCTION: GAMEMD 0x00777C30
void Create_Main_Window(HINSTANCE instance, int command_show, int width, int height)
{
	InitCommonControls();

	ProgramIcon = LoadIcon(instance, MAKEINTRESOURCE(IDI_SUN));
	ProgramCursor = LoadCursor(ProgramInstance, MAKEINTRESOURCE(IDC_CURSOR1));

	WNDCLASS wndclass;
	wndclass.style = CS_HREDRAW | CS_VREDRAW;
	wndclass.lpfnWndProc = Windows_Procedure;
	wndclass.cbClsExtra = 0;
	wndclass.cbWndExtra = 0;
	wndclass.hInstance = instance;
	wndclass.hIcon = ProgramIcon;
	wndclass.hCursor = ProgramCursor;
	wndclass.hbrBackground = NULL;
	wndclass.lpszMenuName = NULL;
	wndclass.lpszClassName = WINDOW_NAME;

	RegisterClass(&wndclass);

	if (WindowedMode) {
		MainWindow = CreateWindowEx(0, WINDOW_NAME, WINDOW_NAME, WS_SYSMENU|WS_CAPTION|WS_MINIMIZEBOX|WS_CLIPCHILDREN, 0, 0, 0, 0, NULL, NULL, instance, NULL);

		RECT rect;
		SetRect(&rect, 0, 0, width, height);
		AdjustWindowRectEx(&rect, GetWindowLong(MainWindow, GWL_STYLE), GetMenu(MainWindow) != 0, GetWindowLong(MainWindow, GWL_EXSTYLE));
		MoveWindow(MainWindow, 0, 0, rect.right - rect.left, rect.bottom - rect.top, 1);
	} else {
		MainWindow = CreateWindowEx(WS_EX_TOPMOST, WINDOW_NAME, WINDOW_NAME, WS_POPUP|WS_CLIPCHILDREN, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), NULL, NULL, instance, NULL);
	}

	Game::hIMC = ImmGetContext(MainWindow);
	ImmAssociateContext(MainWindow, NULL);

	ShowWindow(MainWindow, SW_NORMAL);
	ShowCommand = command_show;
	UpdateWindow(MainWindow);
	SetFocus(MainWindow);

	RegisterHotKey(MainWindow, 1, MOD_ALT|MOD_CONTROL|MOD_SHIFT, VK_M);

	SetCursor(LoadCursor(ProgramInstance, MAKEINTRESOURCE(IDC_CURSOR1)));
}

// FUNCTION: GAMEMD 0x00777E00
void OwnerDraw::CancelIMEComposition(void)
{
	IMECompositionString[0] = 0;
	IMECompositionStringLength = 0;
	IMECompositionCursorPos = 0;
	IMEComposing = 0;
	IMEResultString[0] = 0;
	if (Game::hIMC) {
		ImmNotifyIME(Game::hIMC, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
	}
}

struct IMECandidateList {
	unsigned long Size;
	unsigned long Style;
	unsigned long Count;
	unsigned long Selection;
	unsigned long PageStart;
	unsigned long PageSize;
	unsigned long Offset[1];
};

// FUNCTION: GAMEMD 0x00777E40
void __fastcall IME_Get_Candidate_Text(HIMC context, unsigned int index, char * buffer, int length)
{
	if (context) {
		unsigned int size = ImmGetCandidateListA(context, index, NULL, 0);
		if (size) {
			IMECandidateList * list = (IMECandidateList *)malloc(size);
			if (list) {
				if (list->Count && list->Selection < list->Count) {
					strncat(buffer, (char const *)list->Offset[list->Selection], length);
					buffer[length - 1] = 0;
				}
				free(list);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00777EA0
void OwnerDraw::UpdateIMECompositionString(void)
{
	IMECompositionString[0] = 0;
	IMECompositionStringLength = 0;
	IMECompositionCursorPos = 0;
	if (Game::hIMC) {
		char buffer[513];
		int size = ImmGetCompositionStringA(Game::hIMC, GCS_COMPSTR, buffer, sizeof(buffer) - 1);
		if (size > 0) {
			buffer[size] = 0;
			int wide = MultiByteToWideChar(CP_ACP, 0, buffer, -1, IMECompositionString, ARRAY_SIZE(IMECompositionString) - 1);
			IMECompositionString[ARRAY_SIZE(IMECompositionString) - 1] = 0;
			int length;
			if (wide < 0) {
				length = 0;
			} else {
				IMECompositionCursorPos = ImmGetCompositionStringA(Game::hIMC, GCS_CURSORPOS, NULL, 0) & 0xFFFF;
				length = wcslen(IMECompositionString);
			}
			int cursor = _mbsnccnt((unsigned char *)buffer, IMECompositionCursorPos);
			IMECompositionCursorPos = cursor;
			IMECompositionString[length] = 0;
			IMECompositionStringLength = length;
			if (cursor > length) {
				IMECompositionCursorPos = length;
			} else if (cursor < 0) {
				IMECompositionCursorPos = 0;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00777F90
void __fastcall IME_Send_Result(HWND window)
{
	if (Game::hIMC) {
		char buffer[513];
		int size = ImmGetCompositionStringA(Game::hIMC, GCS_RESULTSTR, buffer, sizeof(buffer) - 1);
		if (size > 0) {
			buffer[size] = 0;
			wchar_t wide[257];
			int count = MultiByteToWideChar(CP_ACP, 0, buffer, strlen(buffer), wide, ARRAY_SIZE(wide) - 1);
			if (count < 0) {
				count = 0;
			}
			wide[count] = 0;
			for (int i = 0; i < count; i++) {
				SendMessage(window, OD_INSERTCHAR, wide[i], wide[i]);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00778030
int __fastcall OwnerDraw::ServiceIMEMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message) {
		case WM_IME_COMPOSITION:
			UpdateIMECompositionString();
			IMEResult = DefWindowProc(hwnd, WM_IME_COMPOSITION, wParam, lParam);
			return(1);

		case WM_IME_ENDCOMPOSITION:
			UpdateIMECompositionString();
			IMEComposing = 0;
			IMEResult = DefWindowProc(hwnd, WM_IME_ENDCOMPOSITION, wParam, lParam);
			return(1);

		case WM_IME_STARTCOMPOSITION:
			UpdateIMECompositionString();
			IMEResultString[0] = 0;
			IMEComposing = 1;
			IMEResult = DefWindowProc(hwnd, WM_IME_STARTCOMPOSITION, wParam, lParam);
			return(1);

		case WM_IME_SETCONTEXT:
			IMEResult = DefWindowProc(hwnd, WM_IME_SETCONTEXT, wParam, lParam);
			return(1);

		case WM_IME_NOTIFY:
		case WM_IME_SELECT:
		case WM_IME_KEYDOWN:
		case WM_IME_KEYUP:
			IMEResult = DefWindowProc(hwnd, message, wParam, lParam);
			return(1);
	}
	return(0);
}

extern const int WideScreenThreshold;
void __fastcall Fill_Surface_Rect(Surface * surface, Rect const * rect, bool hide_button);
extern Rect __fastcall Get_Title_Screen_Area(void);

namespace OwnerDraw {
	int GetIMEResult(void);
	wchar_t ConvertIMECharToWide(unsigned int wparam, long lparam);
}

// FUNCTION: GAMEMD 0x00778120
int OwnerDraw::GetIMEResult(void)
{
	return(IMEResult);
}

// FUNCTION: GAMEMD 0x00778130
void IME_Close(void)
{
	if (Game::hIMC) {
		ImmSetOpenStatus(Game::hIMC, FALSE);
	}
}

// FUNCTION: GAMEMD 0x00778150
void IME_Close_Alt(void)
{
	if (Game::hIMC) {
		ImmSetOpenStatus(Game::hIMC, TRUE);
	}
}

// FUNCTION: GAMEMD 0x00778170
void FUN_00778170(void)
{
}

// FUNCTION: GAMEMD 0x00778180
void IME_Attach_Context(void)
{
	if (Game::hIMC) {
		ImmAssociateContext(MainWindow, Game::hIMC);
	}
}

// FUNCTION: GAMEMD 0x007781A0
void IME_Detach_Context(void)
{
	ImmAssociateContext(MainWindow, NULL);
}

// FUNCTION: GAMEMD 0x007781B0
wchar_t OwnerDraw::ConvertIMECharToWide(unsigned int wparam, long lparam)
{
	char mb[4];
	int wc;
	if (wparam & 0xFF00) {
		mb[0] = (char)(wparam >> 8);
		mb[1] = (char)wparam;
		mb[2] = 0;
	} else {
		mb[0] = (char)wparam;
		mb[1] = 0;
	}
	int converted = MultiByteToWideChar(CP_ACP, 0, mb, strlen(mb), (LPWSTR)&wc, 1);
	return (converted == 1) ? wc : 0;
}

// FUNCTION: GAMEMD 0x00778210
void __fastcall Load_Title_Screen(char const * name, Surface * surface, PaletteClass * palette)
{
	CCFileClass file(name);
	Surface * load_buffer = Read_PCX_File(file, palette);

	if (load_buffer) {
		int surface_width = surface->Get_Width();
		int surface_height = surface->Get_Height();
		Rect screen(0, 0, surface_width, surface_height);
		BSurface * black = new BSurface(surface_width, surface_height, 2);
		Fill_Surface_Rect(black, &screen, false);
		surface->Blit_From(*black, false, true);
		delete black;

		int x = 0;
		int y = 0;
		int width = load_buffer->Get_Width();
		int height = load_buffer->Get_Height();
		if (surface->Get_Width() > WideScreenThreshold) {
			Rect area = Get_Title_Screen_Area();
			x = (area.Width - width) / 2;
			y = (area.Height - height) / 2;
		}
		if (palette && load_buffer->Bytes_Per_Pixel() == 1) {
			ConvertClass * drawer = new ConvertClass(*palette, *palette, *surface);
			Blit_Block(*surface, *drawer, *load_buffer, load_buffer->Get_Rect(), Point2D(x, y), surface->Get_Rect());
			delete drawer;
		} else {
			surface->Blit_From(surface->Get_Rect(), Rect(x, y, load_buffer->Get_Width(), load_buffer->Get_Height()), *load_buffer, load_buffer->Get_Rect(), load_buffer->Get_Rect());
		}
		delete load_buffer;
	}
}

// SYNTHETIC: GAMEMD 0x007784A0
// ??_GCCToolTip@@UAEPAXI@Z

HWND	UnusedWindow;

HANDLE	MainThread;
