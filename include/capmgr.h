// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#include "abstract.h"
#include "ftimer.h"
#include "timer.h"
#include "vector.h"

class HouseClass;
class TechnoClass;

struct ControlNode
{
		TechnoClass * Unit;
		HouseClass * OriginalOwner;
		CDTimerClass<FrameTimerClass> LinkDrawTimer;
};

class CaptureManagerClass : public AbstractClass
{
		typedef AbstractClass BASECLASS;

	public:
		DynamicVectorClass<ControlNode *> ControlNodes;
		int MaxControlNodes;
		bool InfiniteMindControl;
		bool OverloadDeathSoundPlayed;
		int OverloadPipState;
		TechnoClass * Owner;
		int OverloadDamageDelay;

		CaptureManagerClass(void);
		CaptureManagerClass(TechnoClass * owner, int damage, bool infinite);
		CaptureManagerClass(NoInitClass const & x);
		virtual ~CaptureManagerClass(void) override;

		bool CaptureUnit(AbstractClass * target);
		void HandleOverload(void);
		void DecideUnitFate(TechnoClass * techno);
		void FreeAll(void);
		bool FreeUnit(TechnoClass * techno);
		bool MakeOriginalOwnerCivilian(TechnoClass * techno);
		bool CanControlOnlyOne(void) const;
		bool CannotControlAnyMore(void);
		bool Detach_Target(AbstractClass * ptr);
		int GetControlledCount(void) const;
		HouseClass * GetOriginalOwner(TechnoClass * techno) const;
		bool CanCapture(TechnoClass * techno);
		bool IsControllingSomething(void) const;
		bool IsOverloading(bool * pip_on);
		bool NeedsToDrawLinks(void) const;
		void DrawLinks(void) const;

		virtual HRESULT STDMETHODCALLTYPE GetClassID(CLSID * retval) override;
		virtual HRESULT STDMETHODCALLTYPE Load(IStream * stream) override;
		virtual HRESULT STDMETHODCALLTYPE Save(IStream * stream, BOOL cleardirty) override;

		virtual RTTIType Fetch_RTTI(void) const override;
		virtual int Fetch_Object_Size(void) const override;
		virtual void Compute_CRC(CRCEngine & crc) const override;
};

extern DynamicVectorClass<CaptureManagerClass *> CaptureManagerArray;
