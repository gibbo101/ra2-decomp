// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#define INCLUDE_COM
#include "always.h"
#include "ftimer.h"
#include "slavemgr.h"
#include "geometry.h"
#include "_rules.h"
#include "rules.h"
#include "coord.h"
#include "swizzle.h"
#include "infantry.h"
#include "infatype.h"
#include "techno.h"
#include "cast.h"

enum SlaveControlStatus {
	SLAVE_WAITING,
	SLAVE_SCANNING,
	SLAVE_MOVING_TO_TIBERIUM,
	SLAVE_HARVESTING,
	SLAVE_BRINGING_IT_BACK,
	SLAVE_RESPAWNING,
	SLAVE_DEAD
};

enum SlaveManagerStatus {
	SLAVEMGR_READY,
	SLAVEMGR_SCANNING,
	SLAVEMGR_TRAVELLING,
	SLAVEMGR_DEPLOYING,
	SLAVEMGR_WORKING,
	SLAVEMGR_SCANNING_AGAIN,
	SLAVEMGR_PACKING_UP
};

// SYNTHETIC: GAMEMD 0x006AEF10 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x006AEF40 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x006AEF60 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x006AEF80 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x006AEFA0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x006AEFC0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x006AEFE0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x006AF020 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x006AF050 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x006AF080 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x006AF0B0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x006AF0C0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x006AF0E0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x006AF100 SYMBOL
// _$E49
extern "C" const CLSID CLSID_SlaveManagerClass;
#include "side.h"

DynamicVectorClass<SlaveManagerClass *> SlaveManagers;

// SYNTHETIC: GAMEMD 0x006AF120 SYMBOL
// _$E74
// SYNTHETIC: GAMEMD 0x006AF160 SYMBOL
// _$E72
#include "house.h"
#include "houstype.h"
#include "voc.h"
#include "building.h"
#include "builtype.h"
#include "cell.h"
#include "_map.h"
#include "map.h"
#include "unit.h"

// FUNCTION: GAMEMD 0x006AF1A0
SlaveManagerClass::SlaveManagerClass(TechnoClass * owner, InfantryTypeClass const * type, int number, int regen, int reload) :
	AbstractClass()
{
	Owner = owner;
	SlaveType = type;
	SlaveCount = number;
	RegenRate = regen;
	ReloadRate = reload;
	for (int index = 0; index < SlaveCount; index++) {
		SlaveControl * node = new SlaveControl;
		CreateSlave(node);
		SlaveNodes.Add(node);
	}
	RespawnTimer = CDTimerClass<FrameTimerClass>(10);
	State = SLAVEMGR_READY;
	LastScanFrame = 0;
	SlaveManagers.Add(this);
}

// FUNCTION: GAMEMD 0x006AF360
SlaveManagerClass::SlaveManagerClass(void) :
	AbstractClass()
{
	Owner = NULL;
	SlaveType = NULL;
	SlaveCount = 0;
	RegenRate = 0;
	ReloadRate = 0;
	RespawnTimer = CDTimerClass<FrameTimerClass>(0);
	State = SLAVEMGR_READY;
	LastScanFrame = 0;
	SlaveManagers.Add(this);
}

// FUNCTION: GAMEMD 0x006AF440
SlaveManagerClass::SlaveManagerClass(NoInitClass const & x) :
	AbstractClass(x)
{
}

// FUNCTION: GAMEMD 0x006AF4A0
SlaveManagerClass::~SlaveManagerClass(void)
{
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		delete SlaveNodes[index];
	}
	SlaveNodes.Delete_All();
	SlaveManagers.Delete(this);
}

// FUNCTION: GAMEMD 0x006AF580
void SlaveManagerClass::SetOwner(TechnoClass * owner)
{
	Owner->SlaveManager = NULL;
	Owner = owner;
	if (owner->SlaveManager != NULL) {
		owner->SlaveManager->Killed(NULL, NULL);
		delete owner->SlaveManager;
	}
	owner->SlaveManager = this;
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		if (SlaveNodes[index]->Slave != NULL) {
			SlaveNodes[index]->Slave->SlaveOwner = Owner;
		}
	}
}

// FUNCTION: GAMEMD 0x006AF5F0
void SlaveManagerClass::AI(void)
{
	if (RespawnTimer == 0) {
		RespawnTimer = CDTimerClass<FrameTimerClass>(10);
		if (Owner != NULL) {
			Update_Slaves();
			Update_Owner();
		}
	}
}

// FUNCTION: GAMEMD 0x006AF650
void SlaveManagerClass::CreateSlave(SlaveControl * node)
{
	node->Slave = (InfantryClass *)SlaveType->Create_One_Of(Owner->Owner_HouseClass());
	if (node->Slave != NULL) {
		node->Slave->Limbo();
		node->Slave->SlaveOwner = Owner;
		node->State = SLAVE_WAITING;
		node->RespawnTimer = CDTimerClass<FrameTimerClass>(0);
	}
}

// FUNCTION: GAMEMD 0x006AF6C0
void SlaveManagerClass::Update_Slaves(void)
{
	for (int index = 0; index < SlaveNodes.Count(); index++) {
		SlaveControl * node = SlaveNodes[index];
		InfantryClass * slave = node->Slave;
		if (slave == NULL && node->State != SLAVE_DEAD) {
			Begin_Slave_Respawn(index);
		}
		switch (node->State) {
			case SLAVE_SCANNING: {
				Cell cell = slave->Search_For_Tiberium(Rule->SlaveMinerSlaveScan / CELL_LEPTON_W, false);
				if (cell != CELL_NONE) {
					slave->Assign_Destination(&Map[cell]);
					slave->QueueMission(MISSION_MOVE, false);
					node->State = SLAVE_MOVING_TO_TIBERIUM;
				} else {
					slave->Assign_Archive_Target(NULL);
					slave->Assign_Destination(&Map[Get_Dock_Cell()]);
					slave->QueueMission(MISSION_MOVE, false);
					node->State = SLAVE_BRINGING_IT_BACK;
				}
				break;
			}
			case SLAVE_MOVING_TO_TIBERIUM:
				if (slave->Get_Cell_Ptr()->Is_Tiberium_Land()) {
					slave->Start_Harvesting();
					node->State = SLAVE_HARVESTING;
				} else if (slave->NavCom == NULL) {
					node->State = SLAVE_SCANNING;
				}
				break;
			case SLAVE_HARVESTING:
				if (slave->Is_Fully_Loaded()) {
					slave->Assign_Archive_Target(slave->Get_Cell_Ptr());
					slave->Assign_Destination(&Map[Get_Dock_Cell()]);
					slave->QueueMission(MISSION_MOVE, false);
					node->State = SLAVE_BRINGING_IT_BACK;
					break;
				}
				if (!slave->Get_Cell_Ptr()->Is_Tiberium_Land()) {
					slave->Stop_Harvesting();
					node->State = SLAVE_SCANNING;
					break;
				}
				if (!slave->Is_Harvesting()) {
					node->State = SLAVE_SCANNING;
				}
				break;
			case SLAVE_BRINGING_IT_BACK: {
				bool reset = false;
				if (slave->NavCom != NULL) {
					if (Distance(Cell(slave->NavCom->Center_Coord()), Get_Dock_Cell()) > Rule->ApproachTargetResetMultiplier) {
						reset = true;
					}
				}
				if (!(slave->Get_Cell() == Get_Dock_Cell() && slave->NavCom == NULL)) {
					if (slave->NavCom == NULL || reset) {
						slave->Assign_Destination(&Map[Get_Dock_Cell()]);
						slave->QueueMission(MISSION_MOVE, false);
					}
				} else {
					slave->Unload_Tiberium(Owner);
					slave->Limbo();
					int reload = ReloadRate;
					node->RespawnTimer = CDTimerClass<FrameTimerClass>(reload);
					node->State = SLAVE_RESPAWNING;
				}
				break;
			}
			case SLAVE_RESPAWNING: {
				int remaining = node->RespawnTimer.Value();
				if (remaining == 0) {
					slave->Strength = slave->Class->MaxStrength;
					slave->EstimatedHealth = slave->Class->MaxStrength;
					node->State = SLAVE_WAITING;
				}
				break;
			}
			case SLAVE_DEAD: {
				int remaining = node->RespawnTimer.Value();
				if (remaining == 0) {
					CreateSlave(node);
				}
				break;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006AFD60
void SlaveManagerClass::Update_Owner(void)
{
	switch (State) {
	case SLAVEMGR_READY:
		{
			BuildingClass *building = As_Building(Owner);
			if (building != NULL && building->CurrentMission != MISSION_DECONSTRUCTION && building->CurrentMission != MISSION_CONSTRUCTION) {
				Set_State(SLAVEMGR_SCANNING_AGAIN);
			}
		}
		break;
	case SLAVEMGR_SCANNING:
		{
			UnitClass *unit = As_Unit(Owner);
			if (unit != NULL && unit->NavCom != NULL) {
				Set_State(SLAVEMGR_TRAVELLING);
				break;
			}
			Cell target = Find_Tiberium();
			Cell cell = target;
			if (cell == CELL_NONE) {
				Set_State(SLAVEMGR_READY);
				break;
			}
			cell = Find_Deploy_Cell(cell);
			if (cell == CELL_NONE) {
				Set_State(SLAVEMGR_READY);
			} else {
				Owner->Assign_Destination(&Map[cell]);
				Owner->QueueMission(MISSION_MOVE, false);
				Set_State(SLAVEMGR_TRAVELLING);
			}
		}
		break;
	case SLAVEMGR_TRAVELLING:
		{
			UnitClass *unit = As_Unit(Owner);
			if (unit == NULL) {
				Set_State(SLAVEMGR_READY);
			} else if (unit->NavCom == NULL) {
				if (unit->Try_To_Deploy()) {
					Set_State(SLAVEMGR_WORKING);
				} else {
					RespawnTimer = CDTimerClass<FrameTimerClass>(30);
					Set_State(SLAVEMGR_DEPLOYING);
				}
			}
		}
		break;
	case SLAVEMGR_DEPLOYING:
		{
			UnitClass *unit = As_Unit(Owner);
			if (unit == NULL) {
				Set_State(SLAVEMGR_READY);
			} else if (unit->Try_To_Deploy()) {
				Set_State(SLAVEMGR_WORKING);
			} else {
				Set_State(SLAVEMGR_SCANNING);
			}
		}
		break;
	case SLAVEMGR_WORKING:
		if (Owner->Fetch_RTTI() == RTTI_BUILDING && As_Building(Owner)->BState != BSTATE_CONSTRUCTION) {
			Set_State(SLAVEMGR_SCANNING_AGAIN);
		} else if (As_Unit(Owner) && !As_Unit(Owner)->IsDeploying && Owner->CurrentMission == MISSION_GUARD) {
			Set_State(SLAVEMGR_TRAVELLING);
		}
		break;
	case SLAVEMGR_SCANNING_AGAIN:
		if (As_Unit(Owner)) {
			Set_State(SLAVEMGR_READY);
			break;
		}
		if (!Is_Tiberium_Nearby()) {
			Cell target = Find_Tiberium();
			Cell cell = Find_Deploy_Cell(target);
			short nearer = Distance(cell, target);
			short farther = Distance(Owner->Get_Cell(), target);
			if (nearer + Rule->SlaveMinerScanCorrection / CELL_LEPTON_W < farther) {
				Owner->SkipDeployVoice = true;
				Owner->Assign_Archive_Target(Owner->Get_Cell_Ptr());
				Owner->QueueMission(MISSION_DECONSTRUCTION, false);
				Set_State(SLAVEMGR_PACKING_UP);
			}
		}
		if (State != SLAVEMGR_PACKING_UP) Send_Out_Slaves();
		break;
	case SLAVEMGR_PACKING_UP:
		if (Owner->Fetch_RTTI() == RTTI_UNIT) {
			Guard_Slaves();
			Set_State(SLAVEMGR_SCANNING);
		}
		break;
	}
}

// FUNCTION: GAMEMD 0x006B0260
bool SlaveManagerClass::Is_Tiberium_Nearby(void)
{
	Cell cell = Owner->Search_For_Tiberium(Rule->SlaveMinerShortScan / CELL_LEPTON_W, false);
	return cell != CELL_NONE;
}

// FUNCTION: GAMEMD 0x006B02C0
Cell SlaveManagerClass::Find_Tiberium(void)
{
	return Owner->Search_For_Tiberium(Rule->SlaveMinerLongScan / CELL_LEPTON_W, true);
}

// FUNCTION: GAMEMD 0x006B0300
Cell SlaveManagerClass::Find_Deploy_Cell(Cell cell)
{
	int height;
	int width;
	if (Owner != NULL && Owner->Fetch_RTTI() == RTTI_BUILDING) {
		width = As_Building(Owner)->Class->Width();
		height = As_Building(Owner)->Class->Height(false);
	} else if (Owner->Techno_Type_Class()->DeploysInto != NULL) {
		width = Owner->Techno_Type_Class()->DeploysInto->Width();
		height = Owner->Techno_Type_Class()->DeploysInto->Height(false);
	} else {
		width = 1;
		height = width;
	}
	Cell found = Map.Nearby_Location(cell, SPEED_TRACK, Map.Get_Cell_Zone(&Owner->Get_Cell(), MZONE_NORMAL, false), MZONE_NORMAL, false, Point2D(width, height), true, false, false, false, cell, false, true);
	if (found == CELL_NONE) {
		return CELL_NONE;
	}
	if (width > 2) {
		found = Cell(found.X + 1, found.Y);
	}
	if (height > 2) {
		found = Cell(found.X, found.Y + 1);
	}
	return found;
}

// FUNCTION: GAMEMD 0x006B0490
void SlaveManagerClass::Guard_Slaves(void)
{
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		SlaveControl * node = SlaveNodes[index];
		int state = node->State;
		InfantryClass * slave = node->Slave;
		if (state != SLAVE_DEAD && slave != NULL) {
			slave->Guard();
		}
	}
}

// FUNCTION: GAMEMD 0x006B04C0
void SlaveManagerClass::Send_Out_Slaves(void)
{
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		SlaveControl * node = SlaveNodes[index];
		InfantryClass * slave = node->Slave;
		if (node->State == SLAVE_WAITING) {
			Cell cell;
			if (Owner != NULL && Owner->Fetch_RTTI() == RTTI_BUILDING) {
				BuildingClass * building = As_Building(Owner);
				int width = building->Class->Width();
				int height = building->Class->Height(false);
				cell = Owner->Get_Cell() + Cell(width - 1, height / 2);
			} else {
				cell = Owner->Get_Cell();
			}
			Cell target = cell;
			if (target != CELL_NONE) {
				Coord coord = Map[target].Center_Coord();
				coord = Map.Closest_Free_Spot(coord, false);
				if (coord != COORD_NONE && coord != CELL_CENTER_COORD && slave->Unlimbo(coord, DIR_N)) {
					slave->Scatter(Owner->Center_Coord(), true, true);
					node->State = SLAVE_SCANNING;
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006B0690
Cell SlaveManagerClass::Get_Dock_Cell(void)
{
	if (As_Building(Owner)) {
		BuildingClass * building = As_Building(Owner);
		int width = building->Class->Width();
		int height = building->Class->Height(false);
		return Owner->Get_Cell() + Cell(width - 1, height / 2);
	}
	return Owner->Get_Cell();
}

// FUNCTION: GAMEMD 0x006B0750
Cell SlaveManagerClass::Get_Upper_Dock_Cell(void)
{
	if (As_Building(Owner)) {
		Cell above = Get_Dock_Cell();
		above = above + Cell(0, -1);
		if (Map[above].Cell_Building() == Owner) {
			return above;
		} else {
			return CELL_NONE;
		}
	}
	return CELL_NONE;
}

// FUNCTION: GAMEMD 0x006B0880
bool SlaveManagerClass::Can_Slave_Enter(TechnoClass * slave, CellClass * cell)
{
	Cell center = Get_Dock_Cell();
	Cell above = Get_Upper_Dock_Cell();
	if (cell != &Map[center] && (above == CELL_NONE || cell != &Map[above])) {
		return false;
	}
	SlaveControl * node = NULL;
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		SlaveControl * candidate = SlaveNodes[index];
		if (candidate->Slave == slave) {
			node = candidate;
			break;
		}
	}
	if (node == NULL) {
		return false;
	}
	return true;
}

// FUNCTION: GAMEMD 0x006B0A20
void SlaveManagerClass::LostSlave(InfantryClass * slave)
{
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		if (SlaveNodes[index]->Slave == slave) {
			Begin_Slave_Respawn(index);
			return;
		}
	}
}

// FUNCTION: GAMEMD 0x006B0A90
void SlaveManagerClass::Begin_Slave_Respawn(int index)
{
	SlaveControl * node = SlaveNodes[index];
	if (node->Slave != NULL) {
		node->Slave->SlaveOwner = NULL;
	}
	node->Slave = NULL;
	node->State = SLAVE_DEAD;
	node->RespawnTimer = CDTimerClass<FrameTimerClass>(RegenRate);
}

// FUNCTION: GAMEMD 0x006B0AE0
void SlaveManagerClass::Killed(TechnoClass * killer, HouseClass * owner)
{
	if (Owner == NULL) {
		return;
	}
	HouseClass * civilian = NULL;
	int count = Houses.Count();
	SideType side = SideClass::From_Name("Civilian");
	for (int i = 0; i < count; i++) {
		if (Houses[i]->Class->Side == side) {
			civilian = Houses[i];
			break;
		}
	}
	TechnoClass * first = NULL;
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		InfantryClass * slave = SlaveNodes[index]->Slave;
		if (slave != NULL && GameActive) {
			bool limbo = slave->IsInLimbo;
			slave->SlaveOwner = NULL;
			if (limbo) {
				slave->Record_The_Kill(killer);
				slave->Delete_Me();
			} else {
				HouseClass * house;
				if (killer != NULL) {
					house = killer->House;
				} else if (owner != NULL) {
					house = owner;
				} else if (civilian != NULL) {
					house = civilian;
				} else {
					int damage = slave->Strength;
					slave->Take_Damage(damage, 0, Rule->C4Warhead, NULL, false, false, NULL);
					continue;
				}
				slave->Captured(house, true);
				slave->Guard();
				slave->Cheer(true);
				if (first == NULL) {
					first = slave;
				}
			}
		}
	}
	if (GameActive && first != NULL && !ScenarioInit && Rule->SlavesFreeSound != VOC_NONE) {
		VocClass::PlayAt(Rule->SlavesFreeSound, Coord(first->Position));
	}
	Owner = NULL;
}

// FUNCTION: GAMEMD 0x006B0C80
void SlaveManagerClass::AllGuard(void)
{
	State = SLAVEMGR_READY;
	LastScanFrame = ::Frame;
	Guard_Slaves();
}

// FUNCTION: GAMEMD 0x006B0CC0
void SlaveManagerClass::Wake_Up(void)
{
	if (State == SLAVEMGR_READY) {
		State = SLAVEMGR_SCANNING;
		LastScanFrame = INT_MAX;
		Guard_Slaves();
	}
}

// FUNCTION: GAMEMD 0x006B0D10
void SlaveManagerClass::Begin_Deploy(void)
{
	if (State == SLAVEMGR_READY) {
		State = SLAVEMGR_WORKING;
		LastScanFrame = INT_MAX;
		Guard_Slaves();
	}
}

// FUNCTION: GAMEMD 0x006B0D60
void SlaveManagerClass::Building_Placed(void)
{
	if (State == SLAVEMGR_READY) {
		State = SLAVEMGR_WORKING;
		LastScanFrame = INT_MAX;
		Guard_Slaves();
	}
}

// FUNCTION: GAMEMD 0x006B0DB0
void SlaveManagerClass::Relocate(void)
{
	if (Owner != NULL && Owner->Fetch_RTTI() == RTTI_UNIT && As_Unit(Owner)->NavCom != NULL) {
		Cell target = As_Unit(Owner)->NavCom->Center_Coord();
		Cell cell;
		cell = Find_Deploy_Cell(target);
		if (cell == CELL_NONE) {
			Set_State(SLAVEMGR_READY);
			Owner->QueueMission(MISSION_GUARD, false);
			return;
		}
		Owner->Assign_Destination(&Map[cell]);
		Owner->QueueMission(MISSION_MOVE, false);
		Set_State(SLAVEMGR_TRAVELLING);
		Guard_Slaves();
	} else if (Owner != NULL && Owner->Fetch_RTTI() == RTTI_BUILDING && Owner->ArchiveTarget != NULL) {
		Cell target = Owner->ArchiveTarget->Center_Coord();
		Cell cell;
		cell = Find_Deploy_Cell(target);
		if (cell != CELL_NONE) {
			Owner->Assign_Archive_Target(&Map[cell]);
			Set_State(SLAVEMGR_PACKING_UP);
			Guard_Slaves();
		}
	} else {
		Owner->QueueMission(MISSION_GUARD, false);
		Set_State(SLAVEMGR_READY);
	}
}

// FUNCTION: GAMEMD 0x006B1020
bool SlaveManagerClass::ShouldWakeUpNow(void)
{
	if (Owner != NULL && State == SLAVEMGR_READY) {
		if (!Owner->House->IsHuman) {
			return true;
		}
		if (Owner->Get_Cell_Ptr()->Land_Type() == LAND_TIBERIUM) {
			return true;
		}
		if (Rule->SlaveMinerKickFrameDelay + LastScanFrame < ::Frame) {
			Cell cell = Owner->Search_For_Tiberium(Rule->SlaveMinerShortScan / CELL_LEPTON_W, false);
			if (cell != CELL_NONE) {
				return true;
			}
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x006B10D0
void SlaveManagerClass::Set_State(int state)
{
	State = state;
	if (state == SLAVEMGR_READY) {
		LastScanFrame = ::Frame;
	} else {
		LastScanFrame = INT_MAX;
	}
}

// FUNCTION: GAMEMD 0x006B10F0
void SlaveManagerClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(State);
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		crc(SlaveNodes[index]->State);
	}
}

// FUNCTION: GAMEMD 0x006B1130
HRESULT STDMETHODCALLTYPE SlaveManagerClass::GetClassID(CLSID * retval)
{
	if (retval == NULL) return(E_POINTER);
	*retval = CLSID_SlaveManagerClass;
	return(S_OK);
}

// FUNCTION: GAMEMD 0x006B1170
HRESULT STDMETHODCALLTYPE SlaveManagerClass::Load(IStream * stream)
{
	int count;
	HRESULT result = BASECLASS::Load(stream);
	if (SUCCEEDED(result)) {
		new (this) SlaveManagerClass(NoInitClass());
		result = stream->Read(&count, sizeof(count), NULL);
		if (SUCCEEDED(result)) {
			new (&SlaveNodes) DynamicVectorClass<SlaveControl *>();
			int index;
			for (index = 0; index < count; index++) {
				SlaveControl * node = new SlaveControl;
				result = stream->Read(node, sizeof(SlaveControl), NULL);
				if (FAILED(result)) {
					return result;
				}
				SlaveNodes.Add(node);
			}
			for (index = 0; index < count; index++) {
				Swizzle_Pointer(&SlaveNodes[index]->Slave);
			}
			Swizzle_Pointer(&Owner);
			Swizzle_Pointer(&SlaveType);
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x006B1300
HRESULT STDMETHODCALLTYPE SlaveManagerClass::Save(IStream * stream, BOOL cleardirty)
{
	HRESULT result = BASECLASS::Save(stream, cleardirty);
	if (SUCCEEDED(result)) {
		int count = SlaveNodes.Count();
		result = stream->Write(&count, sizeof(count), NULL);
		if (SUCCEEDED(result)) {
			for (int index = 0; index < count; index++) {
				result = stream->Write(SlaveNodes[index], sizeof(SlaveControl), NULL);
				if (FAILED(result)) {
					break;
				}
			}
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x006B1370
int SlaveManagerClass::Fetch_Object_Size(void) const
{
	return(sizeof(*this));
}

// FUNCTION: GAMEMD 0x006B1380
RTTIType SlaveManagerClass::Fetch_RTTI(void) const
{
	return(RTTI_SLAVEMANAGER);
}

// SYNTHETIC: GAMEMD 0x006B1390
// ??_GSlaveManagerClass@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x006B13B0
// ?Clear@?$DynamicVectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x006B13E0
// ?ID@?$DynamicVectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEHPBQAUSlaveControl@SlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B1400
// ?GetItem@?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@UBEPAUSlaveControl@SlaveManagerClass@@H@Z

// TEMPLATE: GAMEMD 0x006B1410
// ?Clear@?$DynamicVectorClass@PAVSlaveManagerClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x006B1440
// ?ID@?$DynamicVectorClass@PAVSlaveManagerClass@@@@UAEHPBQAVSlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B1460
// ?GetItem@?$VectorClass@PAVSlaveManagerClass@@@@UBEPAVSlaveManagerClass@@H@Z

// TEMPLATE: GAMEMD 0x006B1470
// ??8?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x006B14B0
// ?Resize@?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAE_NHPBQAUSlaveControl@SlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B1560
// ?Clear@?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x006B1590
// ?ID@?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEHABQAUSlaveControl@SlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B15D0
// ?ID@?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEHPBQAUSlaveControl@SlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B15F0
// ?Resize@?$DynamicVectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAE_NHPBQAUSlaveControl@SlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B16A0
// ?ID@?$DynamicVectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEHABQAUSlaveControl@SlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B16D0
// ??8?$VectorClass@PAVSlaveManagerClass@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x006B1710
// ?Resize@?$VectorClass@PAVSlaveManagerClass@@@@UAE_NHPBQAVSlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B17C0
// ?Clear@?$VectorClass@PAVSlaveManagerClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x006B17F0
// ?ID@?$VectorClass@PAVSlaveManagerClass@@@@UAEHABQAVSlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B1830
// ?ID@?$VectorClass@PAVSlaveManagerClass@@@@UAEHPBQAVSlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B1850
// ?Resize@?$DynamicVectorClass@PAVSlaveManagerClass@@@@UAE_NHPBQAVSlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B1900
// ?ID@?$DynamicVectorClass@PAVSlaveManagerClass@@@@UAEHABQAVSlaveManagerClass@@@Z

// SYNTHETIC: GAMEMD 0x006B1930
// ??_G?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x006B1980
// ??_G?$DynamicVectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x006B19D0
// ??_G?$VectorClass@PAVSlaveManagerClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x006B1A20
// ??_G?$DynamicVectorClass@PAVSlaveManagerClass@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x006B1A70
// ?Length@?$TPoint2D@F@@QBEFXZ

// TEMPLATE: GAMEMD 0x006B1AB0
// ??0?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@QAE@HPBQAUSlaveControl@SlaveManagerClass@@@Z
