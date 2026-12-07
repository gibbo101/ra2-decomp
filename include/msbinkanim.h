// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "msanim.h"

class BinkHandle;

class MSBinkAnim : public MSAnim
{
	public:
		MSBinkAnim(Wstring const & filename, Surface * draw_surface, MS_ANIM_LIST * vector, Rect const & rect, bool persistent);
		virtual ~MSBinkAnim(void) override;

		virtual bool Advance(Surface * surface, Rect & rect) override;
		virtual void Redraw(Surface * surface, Rect const * rect=NULL) override;
		virtual Rect Get_Rect(void) const override;
		virtual bool Has_Finished(void) const override;
		virtual void Restore(Rect const & rect) override;

	protected:

		BinkHandle * Movie;

		Surface * TargetSurface;

		Rect Area;

		MS_ANIM_LIST * Anims;

		bool Persistent;
};
