// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "always.h"
#include "noinit.h"
#include "rect.h"
#include "win.h"
#include "msanim.h"
#include "xmouse.h"

class DSurface;
class BSurface;

class WWMouseClass : public Mouse {
	public:
		WWMouseClass(DSurface * surface, HWND window);
		WWMouseClass(NoInitClass const &) {}
		virtual ~WWMouseClass(void) override;

		virtual void Set_Cursor(Point2D const & hotspot, ShapeSet const * cursor, int shape) override;
		virtual bool Is_Hidden(void) const override { return RefCount < 0; }
		virtual void Hide_Mouse(void) override;
		virtual void Show_Mouse(void) override;
		virtual void Release_Mouse(void) override;
		virtual void Capture_Mouse(void) override;
		virtual bool Is_Captured(void) const override { return IsCaptured; }
		virtual void Conditional_Hide_Mouse(Rect region) override;
		virtual void Conditional_Show_Mouse(void) override;
		virtual int Get_Mouse_State(void) const override;
		virtual int Get_Mouse_X(void) const override { return CursorX; }
		virtual int Get_Mouse_Y(void) const override { return CursorY; }
		virtual Point2D Get_Mouse_Point(void) const override { return Point2D(CursorX, CursorY); }
		virtual void Set_Mouse_Point(int x, int y) override
		{
			CursorX = x;
			CursorY = y;
		}
		virtual void Draw_Mouse(Surface * scr, bool issidebarsurface = false) override;
		virtual void Erase_Mouse(Surface * scr, bool issidebarsurface = false) override;
		virtual void Convert_Coordinate(int & x, int & y) const override;

		void Calc_Confining_Rect(void);
		bool Is_Data_Valid(void);
		bool Validate_Copy_Buffer(void);
		Rect Matching_Rect(void);
		void Save_Background(void);
		void Restore_Background(void);
		void Raw_Draw_Mouse(DSurface * surface, int xoffset, int yoffset);
		void Low_Show_Mouse(void);
		void Low_Hide_Mouse(void);
		void Get_Bounded_Position(int & x, int & y) const;
		void Update_Mouse_Position(int x, int y, bool forced);
		void Process_Mouse(void);

		SHPStruct * Image;
		int ShapeNumber;
		int RefCount;
		bool IsCaptured;
		unsigned char field_11;
		unsigned char field_12;
		unsigned char field_13;
		int MouseX;
		int MouseY;
		int CursorX;
		int CursorY;
		DSurface * Surface;
		HWND hWnd;
		Rect ConfiningRect;
		int MouseXHot;
		int MouseYHot;
		BSurface * Background;
		Rect SavedRegion;
		BSurface * Alternate;
		Rect AltRegion;
		BSurface * SidebarAlternate;
		Rect SidebarAltRegion;
		Rect ConditionalRect;
		unsigned long ConditionalState;
		unsigned long TimerHandle;
};
