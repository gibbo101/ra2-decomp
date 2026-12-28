// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "notice.h"
#include "point.h"
#include "rect.h"

class MixFileClass;
class BSurface;
class SHPStruct;
class Surface;

class LoadProgressMgr : public INoticeSink
{
	public:
		LoadProgressMgr(void);

		void Copy_Surface(Surface * target);
		void Release(void);

		virtual bool Handle_Notification(DWORD message, DWORD extra);


		static LoadProgressMgr * Create(void);
		static void Destroy(void);

		void Compute_Rects(void);
		Point2D Text_Origin(void);
		int Get_Row_Width(void);
		void Load_Mixes(void);
		void Draw(void);

		static LoadProgressMgr * CurrentManager;

		MixFileClass * LoadMix;
		MixFileClass * LoadMDMix;
		Rect TitleBarRect;
		Rect PictureRect;
		Rect TextBarRect;
		wchar_t const * LoadMessage;
		wchar_t const * LoadBriefing;
		SHPStruct * TitleBarShape;
		SHPStruct * PictureShape;
		SHPStruct * TextBarShape;
		bool TitleBarShapeLoaded;
		bool PictureShapeLoaded;
		bool TextBarShapeLoaded;
		int Field54;
		int Field58;
		int Field5C;
		BSurface * ProgressSurface;
};
