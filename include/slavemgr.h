// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#include "abstract.h"
#include "ftimer.h"
#include "timer.h"
#include "vector.h"

class Cell;
class CellClass;
class HouseClass;
class InfantryClass;
class InfantryTypeClass;
class TechnoClass;

class SlaveManagerClass : public AbstractClass
{
		typedef AbstractClass BASECLASS;

	public:
		struct SlaveControl
		{
			InfantryClass * Slave;
			int State;
			CDTimerClass<FrameTimerClass> RespawnTimer;

			SlaveControl(void) : RespawnTimer(0) {}
		};

		TechnoClass * Owner;
		InfantryTypeClass const * SlaveType;
		int SlaveCount;
		int RegenRate;
		int ReloadRate;
		DynamicVectorClass<SlaveControl *> SlaveNodes;
		CDTimerClass<FrameTimerClass> RespawnTimer;
		int State;
		int LastScanFrame;

		SlaveManagerClass(void);
		SlaveManagerClass(TechnoClass * owner, InfantryTypeClass const * type, int number, int regen, int reload);
		SlaveManagerClass(NoInitClass const & x);
		virtual ~SlaveManagerClass(void) override;

		virtual HRESULT STDMETHODCALLTYPE GetClassID(CLSID * retval) override;
		virtual HRESULT STDMETHODCALLTYPE Load(IStream * stream) override;
		virtual HRESULT STDMETHODCALLTYPE Save(IStream * stream, BOOL cleardirty) override;

		virtual RTTIType Fetch_RTTI(void) const override;
		virtual int Fetch_Object_Size(void) const override;
		virtual void Compute_CRC(CRCEngine & crc) const override;
		virtual void AI(void) override;

		void SetOwner(TechnoClass * owner);
		void CreateSlave(SlaveControl * node);
		void Update_Slaves(void);
		void Update_Owner(void);
		Cell Find_Deploy_Cell(Cell cell);
		void Guard_Slaves(void);
		void Begin_Slave_Respawn(int index);
		void Send_Out_Slaves(void);
		Cell Get_Dock_Cell(void);
		Cell Get_Upper_Dock_Cell(void);
		bool Is_Tiberium_Nearby(void);
		Cell Find_Tiberium(void);
		bool Can_Slave_Enter(TechnoClass * slave, CellClass * cell);
		void LostSlave(InfantryClass * slave);
		void Killed(TechnoClass * killer, HouseClass * owner = NULL);
		void AllGuard(void);
		bool ShouldWakeUpNow(void);
		void Wake_Up(void);
		void Begin_Deploy(void);
		void Relocate(void);
		void Set_State(int state);
		void Building_Placed(void);
};

extern DynamicVectorClass<SlaveManagerClass *> SlaveManagers;
