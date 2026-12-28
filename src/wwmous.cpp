// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"

#include "wwmous.h"

#include "bsurface.h"
#include "convert.h"
#include "draw.h"
#include "globals.h"
#include "goptions.h"
#include "dsurface.h"
#include "_rect.h"
#include "surface.h"
#include "win.h"

// SYNTHETIC: GAMEMD 0x007B84B0 SYMBOL
// _$E2

#include "dbgprint.h"

struct MouseThreadInfo {
	volatile int Stop;
	volatile int Count;
	volatile int Done;
	int Pad;
	volatile __int64 Delay;
	volatile int Running;
	HANDLE ThreadHandle;
	DWORD ThreadID;

	void Reset(void)
	{
		Stop = 0;
		Done = 0;
		Running = 0;
		Delay = 0x10;
		Count = 0;
	}
};

MouseThreadInfo MouseThread;
bool AllowNegativeY = false;
WWMouseClass * _Mouse = NULL;
HANDLE MouseMutex = NULL;
int MouseThreadActive = 0;
bool ForceMouseUpdate = false;

#include "_surface.h"
extern ConvertClass * MouseDrawer;

static void Block_Mouse(void);

static inline void Unblock_Mouse(void)
{
	ReleaseMutex(MouseMutex);
}

// FUNCTION: GAMEMD 0x007B84D0
void __cdecl Process_Mouse_Unthreaded(void)
{
	if (MouseThreadActive == 0 && _Mouse != NULL) {
		_Mouse->Process_Mouse();
	}
}


DWORD WINAPI Mouse_Thread(void * param);

// FUNCTION: GAMEMD 0x007B84F0
void __cdecl Start_Mouse_Thread(void)
{
	char message[1024];
	if (MouseMutex == NULL) {
		MouseMutex = CreateMutexA(NULL, FALSE, NULL);
	}
	if (MouseThreadActive == 0 && MouseMutex != NULL) {
		MouseThread.Reset();
		MouseThread.ThreadHandle = CreateThread(NULL, 0x1000, Mouse_Thread, &MouseThread, 0, &MouseThread.ThreadID);
		if (MouseThread.ThreadHandle != NULL) {
			MouseThreadActive = 1;
			if (SetThreadPriority(MouseThread.ThreadHandle, THREAD_PRIORITY_TIME_CRITICAL) == 0) {
				FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, NULL, GetLastError(), 0, message, ARRAY_SIZE(message), NULL);
				DebugString("Unable to change the priority of the mouse thread - %s\n", message);
				while (MouseThread.Done == 0) {
					Sleep(0);
				}
				WaitForSingleObject(MouseThread.ThreadHandle, 5000);
				CloseHandle(MouseThread.ThreadHandle);
				MouseThreadActive = 0;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x007B8610
DWORD WINAPI Mouse_Thread(void * param)
{
	MouseThreadInfo * info = (MouseThreadInfo *)param;
	info->Running = 1;
	info->Done = 0;
	if (info->Stop == 0) {
		do {
			Block_Mouse();
			if (_Mouse != NULL) {
				_Mouse->Process_Mouse();
			}
			Unblock_Mouse();
			Sleep((DWORD)info->Delay);
			info->Count++;
		} while (info->Stop == 0);
	}
	info->Done = 1;
	return 0;
}

// FUNCTION: GAMEMD 0x007B86B0
void Kill_Mouse_Thread(void)
{
	if (MouseThreadActive != 0) {
		MouseThread.Stop = 1;
		while (MouseThread.Done == 0) {
			Sleep(0);
		}
		WaitForSingleObject(MouseThread.ThreadHandle, 5000);
		CloseHandle(MouseThread.ThreadHandle);
		MouseThreadActive = 0;
	}
	if (MouseMutex != NULL) {
		CloseHandle(MouseMutex);
		MouseMutex = NULL;
	}
}

// FUNCTION: GAMEMD 0x007B8730
WWMouseClass::WWMouseClass(DSurface * surface, HWND window) :
	Image(NULL),
	ShapeNumber(0),
	RefCount(-1),
	IsCaptured(false),
	MouseX(0),
	MouseY(0),
	CursorX(0),
	CursorY(0),
	Surface(surface),
	hWnd(window),
	ConfiningRect(RECT_NONE),
	MouseXHot(0),
	MouseYHot(0),
	Background(NULL),
	SavedRegion(RECT_NONE),
	Alternate(NULL),
	AltRegion(RECT_NONE),
	SidebarAlternate(NULL),
	SidebarAltRegion(RECT_NONE),
	ConditionalRect(RECT_NONE),
	ConditionalState(-1),
	TimerHandle(0)
{
	Block_Mouse();
	Calc_Confining_Rect();
	MouseXHot = ConfiningRect.X + ConfiningRect.Width / 2;
	MouseYHot = ConfiningRect.Y + ConfiningRect.Height / 2;
	_Mouse = this;
	Unblock_Mouse();
	::ShowCursor(FALSE);
}

// FUNCTION: GAMEMD 0x007B88D0
WWMouseClass::~WWMouseClass(void)
{
	Block_Mouse();
	if (_Mouse == this) {
		_Mouse = NULL;
	}
	Unblock_Mouse();
	if (Background != NULL) {
		delete Background;
		Background = NULL;
	}
	if (Alternate != NULL) {
		delete Alternate;
		Alternate = NULL;
	}
	if (SidebarAlternate != NULL) {
		delete SidebarAlternate;
		SidebarAlternate = NULL;
	}
}

// FUNCTION: GAMEMD 0x007B8960
void WWMouseClass::Calc_Confining_Rect(void)
{
	RECT client;
	GetClientRect(hWnd, &client);
	POINT topleft;
	topleft.x = client.left;
	topleft.y = client.top;
	ClientToScreen(hWnd, &topleft);
	POINT bottomright;
	bottomright.x = client.right;
	bottomright.y = client.bottom;
	ClientToScreen(hWnd, &bottomright);
	Rect rect(topleft.x, topleft.y, bottomright.x - topleft.x, bottomright.y - topleft.y);
	ConfiningRect = rect;
	DebugString("Calc_Confining_Rect(%d,%d,%d,%d)\n", topleft.x, topleft.y, bottomright.x - topleft.x, bottomright.y - topleft.y);
}

// FUNCTION: GAMEMD 0x007B89F0
int WWMouseClass::Get_Mouse_State(void) const
{
	return RefCount;
}

// FUNCTION: GAMEMD 0x007B8A00
void WWMouseClass::Set_Cursor(Point2D const & hotspot, ShapeSet const * cursor, int shape)
{
	if (cursor != NULL) {
		if (Is_Captured()) {
			Block_Mouse();
			if (!Is_Hidden()) Low_Hide_Mouse();
			Image = (SHPStruct *)cursor;
			ShapeNumber = shape;
			MouseXHot = hotspot.X;
			MouseYHot = hotspot.Y;
			if (!Is_Hidden()) Low_Show_Mouse();
			Unblock_Mouse();
		} else {
			Image = (SHPStruct *)cursor;
			ShapeNumber = shape;
			MouseXHot = hotspot.X;
			MouseYHot = hotspot.Y;
		}
	}
}

// FUNCTION: GAMEMD 0x007B8C50
bool WWMouseClass::Is_Data_Valid(void)
{
	return Image ? true : false;
}

// FUNCTION: GAMEMD 0x007B8C60
bool WWMouseClass::Validate_Copy_Buffer(void)
{
	if (Image != NULL) {
		if (Background != NULL) {
			if (Image->Get_Width() > Background->Get_Width() || Image->Get_Height() > Background->Get_Height()) {
				delete Background;
				Background = NULL;
			}
		}
		if (Alternate != NULL) {
			if (Image->Get_Width() > Alternate->Get_Width() || Image->Get_Height() > Alternate->Get_Height()) {
				delete Alternate;
				Alternate = NULL;
			}
		}
		if (SidebarAlternate != NULL) {
			if (Image->Get_Width() > SidebarAlternate->Get_Width() || Image->Get_Height() > SidebarAlternate->Get_Height()) {
				delete SidebarAlternate;
				SidebarAlternate = NULL;
			}
		}
		if (Surface != NULL) {
			if (Background == NULL) {
				Background = new BSurface(Image->Get_Width(), Image->Get_Height(), Surface->Bytes_Per_Pixel());
			}
			if (Alternate == NULL) {
				Alternate = new BSurface(Image->Get_Width(), Image->Get_Height(), Surface->Bytes_Per_Pixel());
			}
			if (SidebarAlternate == NULL) {
				SidebarAlternate = new BSurface(Image->Get_Width(), Image->Get_Height(), Surface->Bytes_Per_Pixel());
			}
		}
		return(Background != NULL && Alternate != NULL && SidebarAlternate != NULL);
	}
	return false;
}

// FUNCTION: GAMEMD 0x007B8E80
Rect WWMouseClass::Matching_Rect(void)
{
	Rect rect(0, 0, 0, 0);
	if (Image != NULL) {
		Block_Mouse();
		rect = Image->Get_Rect(ShapeNumber);
		rect.X += MouseX - MouseXHot;
		rect.Y += MouseY - MouseYHot;
		Unblock_Mouse();
	}
	return rect;
}

// FUNCTION: GAMEMD 0x007B8F30
void WWMouseClass::Save_Background(void)
{
	if (Validate_Copy_Buffer() && Surface != NULL) {
		SavedRegion = Matching_Rect();
		Rect rect = SavedRegion;
		rect.X += ConfiningRect.X;
		rect.Y += ConfiningRect.Y;
		Background->Blit_From(Rect(0, 0, rect.Width, rect.Height), *Surface, rect, false, true);
	}
}

// FUNCTION: GAMEMD 0x007B9040
void WWMouseClass::Restore_Background(void)
{
	if (SavedRegion.Is_Valid() && Surface != NULL && Background != NULL) {
		Rect rect = SavedRegion;
		rect.X += ConfiningRect.X;
		rect.Y += ConfiningRect.Y;
		Surface->Blit_From(rect, *Background, Rect(0, 0, rect.Width, rect.Height), false, true);
	}
}

// FUNCTION: GAMEMD 0x007B90C0
void WWMouseClass::Draw_Mouse(::Surface * surface, bool issidebarsurface)
{
	BSurface * savesurface;
	Rect * savedregion;
	int xoffset;

	if (!Is_Hidden() && Is_Captured() && surface != NULL && surface != Surface) {
		if (issidebarsurface) {
			if (Options.IsSidebarOnRight) {
				xoffset = -TacticalRect.Width;
			} else {
				xoffset = 0;
			}
			savesurface = SidebarAlternate;
			savedregion = &SidebarAltRegion;
		} else {
			if (!Options.IsSidebarOnRight) {
				if (-SidebarSurface->Get_Width() > surface->Get_Width() - VisibleRect.Width) {
					xoffset = -SidebarSurface->Get_Width();
				} else {
					xoffset = surface->Get_Width() - VisibleRect.Width;
				}
			} else {
				xoffset = 0;
			}
			savesurface = Alternate;
			savedregion = &AltRegion;
		}

		if (savesurface != NULL && Background != NULL) {
			Block_Mouse();
			*savedregion = SavedRegion;
			savedregion->X += xoffset;
			savesurface->Blit_From(Rect(0, 0, savedregion->Width, savedregion->Height), *surface, *savedregion, false, true);
			if (issidebarsurface && savedregion->X < 0 && -savedregion->X < Background->Get_Width()) {
				Background->Blit_From(Rect(-savedregion->X, 0, savedregion->Width, savedregion->Height), *surface, Rect(0, savedregion->Y, savedregion->Width, savedregion->Height), false, true);
			} else {
				Background->Blit_From(Rect(0, 0, savedregion->Width, savedregion->Height), *surface, *savedregion, false, true);
			}
			Raw_Draw_Mouse((DSurface *)surface, xoffset, 0);
			Unblock_Mouse();
		} else {
			savedregion->Width = 0;
		}
	}
}

// FUNCTION: GAMEMD 0x007B92D0
void WWMouseClass::Erase_Mouse(::Surface * surface, bool issidebarsurface)
{
	if (!Is_Hidden() && Is_Captured() && surface != NULL && surface != Surface && Alternate != NULL && SidebarAlternate != NULL) {
		BSurface * savesurface;
		Rect savedregion;

		if (issidebarsurface) {
			savesurface = SidebarAlternate;
			savedregion = SidebarAltRegion;
		} else {
			savesurface = Alternate;
			savedregion = AltRegion;
		}

		if (savesurface != NULL) {
			Block_Mouse();
			surface->Blit_From(savedregion, *savesurface, Rect(0, 0, savedregion.Width, savedregion.Height), false, true);
			Unblock_Mouse();
		}
	}
}

// FUNCTION: GAMEMD 0x007B93F0
void WWMouseClass::Raw_Draw_Mouse(DSurface * surface, int xoffset, int yoffset)
{
	if (Image != NULL && surface != NULL && MouseDrawer != NULL) {
		Rect rect = SavedRegion;
		rect.X += xoffset;
		rect.Y += yoffset;
		BSurface mdata(rect.Width, rect.Height, 1, Image->Get_Data(ShapeNumber));
		if (surface == Surface) {
			Blit_Block(*surface, *MouseDrawer, mdata, Rect(0, 0, rect.Width, rect.Height), Point2D(rect.X, rect.Y), ConfiningRect);
		} else {
			Blit_Block(*surface, *MouseDrawer, mdata, Rect(0, 0, rect.Width, rect.Height), Point2D(rect.X, rect.Y), surface->Get_Rect());
		}
	}
}

// FUNCTION: GAMEMD 0x007B9530
void WWMouseClass::Low_Show_Mouse(void)
{
	Block_Mouse();
	Save_Background();
	Raw_Draw_Mouse(Surface, 0, 0);
	Unblock_Mouse();
}

// FUNCTION: GAMEMD 0x007B9690
void WWMouseClass::Low_Hide_Mouse(void)
{
	Block_Mouse();
	Restore_Background();
	Unblock_Mouse();
}

// FUNCTION: GAMEMD 0x007B9750
void WWMouseClass::Show_Mouse(void)
{
	if (RefCount != 0) {
		Block_Mouse();
		RefCount++;
		if (RefCount == 0) {
			if (Is_Captured()) {
				Low_Show_Mouse();
			} else {
				while (::ShowCursor(TRUE) < 0) {}
			}
		}
		if (RefCount > 0) {
			RefCount = 0;
		}
		Unblock_Mouse();
	}
}

// FUNCTION: GAMEMD 0x007B9930
void WWMouseClass::Hide_Mouse(void)
{
	Block_Mouse();
	if (RefCount == 0) {
		if (Is_Captured()) {
			Low_Hide_Mouse();
		} else {
			while (::ShowCursor(FALSE) >= 0) {}
		}
	}
	RefCount--;
	Unblock_Mouse();
}

// FUNCTION: GAMEMD 0x007B9A60
void WWMouseClass::Capture_Mouse(void)
{
	if (this != NULL && !Is_Captured()) {
		DebugString("Capture_Mouse()\n");
		Block_Mouse();
		IsCaptured = true;
		if (!Is_Hidden()) {
			Low_Show_Mouse();
		}
		::ShowCursor(FALSE);
		Unblock_Mouse();
	}
}

// FUNCTION: GAMEMD 0x007B9C30
void WWMouseClass::Release_Mouse(void)
{
	if (this != NULL && Is_Captured()) {
		DebugString("Release_Mouse()\n");
		Block_Mouse();
		IsCaptured = false;
		if (!Is_Hidden()) {
			Low_Hide_Mouse();
			while (::ShowCursor(TRUE) < 0) {}
		}
		Unblock_Mouse();
	}
}

// FUNCTION: GAMEMD 0x007B9D70
void WWMouseClass::Conditional_Hide_Mouse(Rect region)
{
	Hide_Mouse();
}

int __fastcall Get_Input_Record_Mode(void);

// FUNCTION: GAMEMD 0x007B9D80
// WWMouseClass::Conditional_Show_Mouse
void WWMouseClass::Conditional_Show_Mouse(void)
{
	Show_Mouse();
}

// FUNCTION: GAMEMD 0x007B9D90
void WWMouseClass::Convert_Coordinate(int & x, int & y) const
{
	x -= ConfiningRect.X;
	y -= ConfiningRect.Y;
	if (x < 0) x = 0;
	if (y < 0 && !AllowNegativeY) y = 0;
	if (x >= ConfiningRect.Width) x = ConfiningRect.Width - 1;
	if (y >= ConfiningRect.Height) y = ConfiningRect.Height - 1;
}

// FUNCTION: GAMEMD 0x007B9DF0
void WWMouseClass::Get_Bounded_Position(int & x, int & y) const
{
	POINT pt;
	GetCursorPos(&pt);
	x = pt.x;
	y = pt.y;
	Convert_Coordinate(x, y);
}

// FUNCTION: GAMEMD 0x007B9E30
void WWMouseClass::Update_Mouse_Position(int x, int y, bool forced)
{
	Block_Mouse();
	if (x != MouseX || y != MouseY || forced) {
		if (Is_Captured() && !Is_Hidden() && GameInFocus) {
			Low_Hide_Mouse();
		}
		MouseX = x;
		MouseY = y;
		if (Is_Captured() && !Is_Hidden() && GameInFocus) {
			Low_Show_Mouse();
		}
	}
	Unblock_Mouse();
}

// FUNCTION: GAMEMD 0x007BA090
void WWMouseClass::Process_Mouse(void)
{
	if (Surface != NULL) {
		Block_Mouse();
		int x;
		int y;
		if (Get_Input_Record_Mode()) {
			x = CursorX;
			y = CursorY;
		} else {
			Get_Bounded_Position(x, y);
			CursorX = x;
			CursorY = y;
		}
		if (!Surface->entry_64() && !ForceMouseUpdate) {
			MouseX = x;
			MouseY = y;
			ForceMouseUpdate = true;
		} else {
			Update_Mouse_Position(x, y, ForceMouseUpdate);
			ForceMouseUpdate = false;
		}
		Unblock_Mouse();
	}
}

// FUNCTION: GAMEMD 0x007BA2C0
#line 1274 "D:\\ra2mdpost\\wwmous.cpp"
static void Block_Mouse(void)
{
	if (WaitForSingleObject(MouseMutex, 10000) == WAIT_TIMEOUT) {
		DebugString("Warning: Probable deadlock occurred on MouseMutex. %s, line %d\n", __FILE__, __LINE__);
	}
}

// FUNCTION: GAMEMD 0x007BA2F0
void __cdecl Release_Mouse_Mutex(void)
{
	Unblock_Mouse();
}

// SYNTHETIC: GAMEMD 0x007BA300
// ??_GMouse@@UAEPAXI@Z

// FUNCTION: GAMEMD 0x007BA320
// WWMouseClass::Is_Hidden

// FUNCTION: GAMEMD 0x007BA330
// WWMouseClass::Is_Captured

// FUNCTION: GAMEMD 0x007BA340
// WWMouseClass::Get_Mouse_X

// FUNCTION: GAMEMD 0x007BA350
// WWMouseClass::Get_Mouse_Y

// FUNCTION: GAMEMD 0x007BA360
// WWMouseClass::Get_Mouse_Point

// FUNCTION: GAMEMD 0x007BA380
// WWMouseClass::Set_Mouse_Point

// SYNTHETIC: GAMEMD 0x007BA3A0
// ??_GWWMouseClass@@UAEPAXI@Z
