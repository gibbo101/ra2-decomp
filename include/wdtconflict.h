// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "data.h"
#include "wstring.h"
#include "widewstring.h"
#include "point.h"
#include "vector.h"
#include "msanim.h"
#include "msengine.h"
#include "rcptr.h"
#include "refcount.h"

#include "wdtnet.h"

namespace WorldDominationTour
{
	enum Outcome {
		OUTCOME_WIN,
		OUTCOME_LOSE,
		OUTCOME_DRAW,
		OUTCOME_COUNT
	};

	class Selection;
	class Voices;

	class State : public ReferenceCounted {
		public:
			State(void);
			State(rc_ptr<WDTState> const & state, unsigned int tick);
			virtual ~State(void);
			int Get_Territory_State(int territory);
			int Count_Owned_Territories(int faction);

		public:
			rc_ptr<WDTState> TourState;
			unsigned char * Owners;
	};

	rc_ptr<State> __fastcall WDT_New_Map_State(rc_ptr<WDTState> const & state, unsigned int tick);
	rc_ptr<State> __fastcall WDT_New_Empty_Map_State(void);

	class History : public ReferenceCounted {
		public:
			History(rc_ptr<WDTState> const & state);
			virtual ~History(void);
			rc_ptr<State> Get_State(int tick);
			bool Is_Tick_Valid(unsigned int ticks);

		public:
			rc_ptr<WDTState> TourState;
	};

	class Conflict : public ReferenceCounted {
		public:
			Conflict(rc_ptr<WDTTerritory> const & territory);
			virtual ~Conflict(void);
			bool operator==(Conflict const & that) const;
			bool Is_Territory_Set(void) const;
			int Get_Territory_Index(void);
			static void Init_Game_Options(void);
			static void Deinit_Game_Options(void);
			WideWstring Process_Game_Options(void);

		public:
			rc_ptr<WDTTerritory> Territory;
	};

	typedef DynamicVectorClass<rc_ptr<Conflict> > CONFLICT_LIST;
	typedef VectorCursor<rc_ptr<Conflict>, CONFLICT_LIST> CONFLICT_ITER;
};
