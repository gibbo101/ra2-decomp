// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "vector.h"
#include "win.h"

class ObjectClass;
struct IStream;

class LayerClass : public DynamicVectorClass<ObjectClass *>
{
	public:
		HRESULT Load(IStream * stream);
		HRESULT Save(IStream * stream);

	public:

		//-----------------------------------------------------------------
		void Sort(void);
		virtual bool Submit(ObjectClass const * object, bool sort=false);
		int Sorted_Add(ObjectClass const * const object);


		virtual void Init(void) {Clear();};
		virtual void One_Time(void) {};
};
