// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "geometry.h"

#include "tracker.h"

#include "object.h"
#include "_logic.h"
#include "_map.h"
#include "_rules.h"
#include "_tactica.h"
#include "abstract.h"
#include "aircraft.h"
#include "building.h"
#include "infantry.h"
#include "partsys.h"
#include "rules.h"
#include "tactical.h"
#include "unit.h"
#include "vector.h"

#include <typeinfo>

// SYNTHETIC: GAMEMD 0x007250C0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x007250F0 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00725110 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x00725130 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x00725150 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x00725170 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x00725190 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x007251D0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00725200 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00725230 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x00725260 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x00725270 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x00725290 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x007252B0 SYMBOL
// _$E41
// SYNTHETIC: GAMEMD 0x007252D0 SYMBOL
// _$E127
DynamicVectorClass<AbstractClass *> ObjectClassTracker;

// SYNTHETIC: GAMEMD 0x00725310 SYMBOL
// _$E125
// SYNTHETIC: GAMEMD 0x00725350 SYMBOL
// _$E132
DynamicVectorClass<AbstractClass *> AbstractTypeClassTracker;

// SYNTHETIC: GAMEMD 0x00725390 SYMBOL
// _$E130
// SYNTHETIC: GAMEMD 0x007253D0 SYMBOL
// _$E137
DynamicVectorClass<AbstractClass *> TagClassTracker;

// SYNTHETIC: GAMEMD 0x00725410 SYMBOL
// _$E135
// SYNTHETIC: GAMEMD 0x00725450 SYMBOL
// _$E142
DynamicVectorClass<AbstractClass *> TriggerClassTracker;

// SYNTHETIC: GAMEMD 0x00725490 SYMBOL
// _$E140
// SYNTHETIC: GAMEMD 0x007254D0 SYMBOL
// _$E147
DynamicVectorClass<AbstractClass *> AnimTracker;

// SYNTHETIC: GAMEMD 0x00725510 SYMBOL
// _$E145
// SYNTHETIC: GAMEMD 0x00725550 SYMBOL
// _$E152
DynamicVectorClass<AbstractClass *> FactoryClassTracker;

// SYNTHETIC: GAMEMD 0x00725590 SYMBOL
// _$E150
// SYNTHETIC: GAMEMD 0x007255D0 SYMBOL
// _$E157
DynamicVectorClass<AbstractClass *> EventActionTracker;

// SYNTHETIC: GAMEMD 0x00725610 SYMBOL
// _$E155
// SYNTHETIC: GAMEMD 0x00725650 SYMBOL
// _$E162
DynamicVectorClass<AbstractClass *> WaypointPathClassTracker;

// SYNTHETIC: GAMEMD 0x00725690 SYMBOL
// _$E160
// SYNTHETIC: GAMEMD 0x007256D0 SYMBOL
// _$E167
DynamicVectorClass<AbstractClass *> TeamClassTracker;

// SYNTHETIC: GAMEMD 0x00725710 SYMBOL
// _$E165
// SYNTHETIC: GAMEMD 0x00725750 SYMBOL
// _$E172
DynamicVectorClass<AbstractClass *> HouseTracker;

// SYNTHETIC: GAMEMD 0x00725790 SYMBOL
// _$E170
// SYNTHETIC: GAMEMD 0x007257D0 SYMBOL
// _$E177
DynamicVectorClass<AbstractClass *> NeuronTracker;

// SYNTHETIC: GAMEMD 0x00725810 SYMBOL
// _$E175
// SYNTHETIC: GAMEMD 0x00725850 SYMBOL
// _$E182
DynamicVectorClass<AbstractClass *> ObjectsToDeleteList;

// SYNTHETIC: GAMEMD 0x00725890 SYMBOL
// _$E180
#include "bomblist.h"
#include "disklaser.h"
#include "foot.h"
#include "kamikaze.h"

void __fastcall Detach_From_Command_List(AbstractClass * target);

// FUNCTION: GAMEMD 0x007258D0
void Detach_This_From_All(AbstractClass const * target, bool all)
{
	int index = 0;
	RTTIType rtti = target->RTTI;

	if (Map.PendingObjectPtr == target) {
		Map.PendingObjectPtr = NULL;
	}

	if (Map.PendingObject == target) {
		Map.PendingObject = NULL;
		Map.Set_Cursor_Shape(NULL);
	}

	if (rtti == RTTI_PARTICLESYSTEM && target == GasSystem) {
		GasSystem = NULL;
	}

	if (rtti == RTTI_HOUSE) {
		for (index = 0; index < HouseTracker.Count(); index++) {
			HouseTracker[index]->Detach(target, all);
		}
		Logic.Detach(target, all);
		return;
	}

	if (rtti == RTTI_ANIM) {
		for (index = 0; index < AnimTracker.Count(); index++) {
			AnimTracker[index]->Detach(target, all);
		}
		return;
	}

	if (target->Is_Object()) {
		for (index = 0; index < ObjectClassTracker.Count(); index++) {
			ObjectClassTracker[index]->Detach(target, all);
		}
		ActiveBombList.PointerGotInvalid((AbstractClass *)target);
		KamikazeInstance.Remove((AbstractClass *)target);
		for (index = DiskLasers.Count() - 1; index >= 0; index--) {
			DiskLasers[index]->PointerGotInvalid((AbstractClass *)target);
		}
		if (rtti == RTTI_INFANTRY || rtti == RTTI_UNIT || rtti == RTTI_AIRCRAFT) {
			AirborneUnitTracker.FUN_00413490((AbstractClass *)target);
		}
		Detach_From_Command_List((AbstractClass *)target);
		if (TacticalMap != NULL) {
			TacticalMap->Detach(target, true);
		}
		Logic.Detach(target, all);
		return;
	}

	if (target->As_AbstractTypeClass() != NULL) {
		for (index = 0; index < AbstractTypeClassTracker.Count(); index++) {
			AbstractTypeClassTracker[index]->Detach(target, all);
		}
		Rules->Detach(target, all);
		return;
	}

	switch (rtti)
	{
		case RTTI_TAG:
			for (index = 0; index < TagClassTracker.Count(); index++) {
				TagClassTracker[index]->Detach(target, all);
			}
			Map.Detach(target, true);
			Logic.Detach(target, all);
			break;

		case RTTI_TRIGGER:
			for (index = 0; index < TriggerClassTracker.Count(); index++) {
				TriggerClassTracker[index]->Detach(target, all);
			}
			break;

		case RTTI_FACTORY:
			for (index = 0; index < FactoryClassTracker.Count(); index++) {
				FactoryClassTracker[index]->Detach(target, all);
			}
			Map.Detach(target, true);
			break;

		case RTTI_EVENT:
		case RTTI_ACTION:
			for (index = 0; index < EventActionTracker.Count(); index++) {
				EventActionTracker[index]->Detach(target, all);
			}
			break;

		case RTTI_WAYPOINT:
			for (index = 0; index < WaypointPathClassTracker.Count(); index++) {
				WaypointPathClassTracker[index]->Detach(target, all);
			}
			break;

		case RTTI_TEAM:
			for (index = 0; index < TeamClassTracker.Count(); index++) {
				TeamClassTracker[index]->Detach(target, all);
			}
			break;

		case RTTI_NEURON:
			for (index = 0; index < NeuronTracker.Count(); index++) {
				NeuronTracker[index]->Detach(target, all);
			}
			break;
	}
}

// FUNCTION: GAMEMD 0x00725C70
void Process_Deferred_Deletion(void)
{
	int index = 0;
	while (index < ObjectsToDeleteList.Count()) {
		AbstractClass *obj = ObjectsToDeleteList[index];
		if (obj->Is_Inactive()) {
			while (true) {
				if (!ObjectsToDeleteList.Delete(obj)) {
					break;
				}
			}
			if (obj->Release()) {
				if (typeid(BuildingClass) == typeid(*obj)
				 || typeid(UnitClass) == typeid(*obj)
				 || typeid(InfantryClass) == typeid(*obj)
				 || typeid(AircraftClass) == typeid(*obj)) {
					((ObjectClass *)obj)->IsActive = true;
				}
				delete obj;
			}
		} else {
			++index;
		}
	}
}
