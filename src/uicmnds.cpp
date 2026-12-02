// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "rect.h"
#include "geometry.h"
#include "cast.h"

// SYNTHETIC: GAMEMD 0x00730760 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00730780 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x007307B0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x007307D0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x007307F0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x00730810 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x00730830 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00730850 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00730890 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x007308C0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x007308F0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x00730920 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x00730930 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x00730950 SYMBOL
// _$E41


#include "_keyboar.h"
#include "_rules.h"
#include "building.h"
#include "event.h"
#include "goptions.h"
#include "house.h"
#include "infantry.h"
#include "keyboard.h"
#include "msglist.h"
#include "object.h"
#include "queue.h"
#include "rules.h"
#include "session.h"
#include "techno.h"
#include "unit.h"
#include "unittype.h"
#include "vector.h"
#include "voc.h"
#include "_map.h"
#include "_tactica.h"
#include "display.h"
#include "mouse.h"
#include "tactical.h"
#include "scenario.h"
#include "cell.h"
#include <mmsystem.h>
#include <string.h>
#include <math.h>
#ifdef LoadString
#undef LoadString
#endif
#include "stringtable.h"

typedef DynamicVectorClass<TechnoClass *> TechnoList;
extern TechnoList * DAT_00B0FE6C;
extern HouseClass * PlayerPtr;
extern QueueClass<EventClass, 128> OutList;
extern int DAT_0084555C;
namespace Unsorted { extern int MuteSWLaunches; extern int CurrentFrame; }
bool Planning_Active(void);
void Planning_Refuse_No_Guard_Area(void);
extern int DAT_00845550;
extern int DAT_00845554;
void __fastcall Group_Reselect(int group);
void __fastcall FUN_006DA740(Tactical * tactical);
void FUN_0070D150(void);
namespace Unsorted { extern bool MoveFeedback; }
extern Coord DAT_00B0FE10;
extern Coord DAT_00B0FE38;
extern Cell DAT_00B0FDF0;
extern int DAT_00880990;
class PlanningNode;
PlanningNode * FUN_0063AC60(void);
void __fastcall FUN_00637D00(PlanningNode * node);
void Planning_Begin(void);
void Planning_End(void);
void __fastcall Planning_Intro(bool a, bool b);
#include "beacon.h"
extern BeaconManagerClass BeaconManager;


// FUNCTION: GAMEMD 0x00730970
void FUN_00730970(void)
{
	if (DAT_00B0FE6C) {
		delete DAT_00B0FE6C;
		DAT_00B0FE6C = NULL;
	}
}

static inline bool Player_Owned(TechnoClass * techno)
{
	if (Session.Type == GAME_NORMAL) {
		return techno->House->IsPlayerControl;
	}
	return techno->House->Is_Player_Control();
}

// FUNCTION: GAMEMD 0x00730990
bool __fastcall Group_Is_All_Selected(int group)
{
	int count = Technos.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = Technos[i];
		if (techno && !techno->IsInLimbo && Player_Owned(techno) && !techno->IsSelected && techno->Group == group - 1) {
			return false;
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x00730A10
int __fastcall FUN_00730A10(int group)
{
	int total = 0;
	int count = Technos.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = Technos[i];
		if (techno && !techno->IsInLimbo && Player_Owned(techno) && techno->Group == group - 1) {
			total++;
		}
	}
	return total;
}

// FUNCTION: GAMEMD 0x00730A90
void __fastcall FUN_00730A90(wchar_t const * text, int timeout)
{
	if (timeout == -1) {
		timeout = 240;
	}
	int color = 3;
	if (PlayerPtr) {
		color = PlayerPtr->Scheme;
	}
	Session.Messages.Add_Message(NULL, 0, text, color, TextPrintType(TPF_USE_GRAD_PAL | TPF_FULLSHADOW | TPF_6PT_GRAD), timeout, true);
}

// FUNCTION: GAMEMD 0x00730AD0
int Command_Message_Style(void)
{
	return TPF_USE_GRAD_PAL | TPF_FULLSHADOW | TPF_6PT_GRAD;
}

// FUNCTION: GAMEMD 0x00730AE0
int Command_Message_Time(void)
{
	return 240;
}


// FUNCTION: GAMEMD 0x00730AF0
void FUN_00730AF0(void)
{
	ObjectClass * object;
	bool played = false;
	if (CurrentObject.Count() <= 0) return;
	if (CurrentObject[0] != NULL) {
		BuildingClass * first = (BuildingClass *)CurrentObject[0];
		if (Is_Target_Building(first) && first->GetOccupantCount() > 0 && first->House->Is_Player_Control()) {
			object = CurrentObject[0];
			if (object && (object->AbstractFlags & 1) && ((TechnoClass *)object)->ClickedEvent(EventClass::DEPLOY)) {
				VocClass::PlayGlobal(Rule->DeploySound, 1.0f, 0x2000);
			}
			return;
		}
	}
	bool deployed = false;
	bool undeployed = false;
	int count = CurrentObject.Count();
	for (int i = 0; i < count; i++) {
		object = CurrentObject[i];
		if (object) {
			if (object->RTTI == RTTI_INFANTRY && ((InfantryClass *)object)->FUN_005224E0()) {
				if (((InfantryClass *)object)->Is_Deploying()) {
					deployed = true;
				} else {
					undeployed = true;
				}
				if (deployed && undeployed) break;
			} else if (object->RTTI == RTTI_UNIT && ((UnitClass *)object)->Class->IsSimpleDeployer) {
				if (((UnitClass *)object)->FUN_00746D90()) {
					deployed = true;
				} else {
					undeployed = true;
				}
				if (deployed && undeployed) break;
			}
		}
	}
	for (int j = 0; j < count; j++) {
		object = CurrentObject[j];
		if (object && (object->Can_Player_Move() || object->Can_Player_Fire()) && (object->AbstractFlags & 1)) {
			TechnoClass * techno = (TechnoClass *)object;
			if (techno->Can_Attack_Now() && techno->Can_Deploy_Now() && !techno->Berzerk) {
				InfantryClass * infantry = (object->RTTI == RTTI_INFANTRY) ? (InfantryClass *)object : NULL;
				UnitClass * unit = (object->RTTI == RTTI_UNIT) ? (UnitClass *)object : NULL;
				if (infantry && infantry->FUN_005224E0() && deployed && undeployed && infantry->Is_Deploying()) {
					continue;
				}
				if (unit && unit->Class->IsSimpleDeployer && deployed && undeployed && unit->FUN_00746D90()) {
					continue;
				}
				if (techno->ClickedEvent(EventClass::DEPLOY)) {
					played = true;
				}
			}
		}
	}
	if (played) {
		VocClass::PlayGlobal(Rule->DeploySound, 1.0f, 0x2000);
	}
}

// FUNCTION: GAMEMD 0x00730D60
void FUN_00730D60(void)
{
	if (Planning_Active()) {
		Planning_Refuse_No_Guard_Area();
		return;
	}
	if (CurrentObject.Count() > 0) {
		bool ok = true;
		int count = CurrentObject.Count();
		for (int i = 0; i < count; i++) {
			ObjectClass * object = CurrentObject[i];
			if (object && (object->AbstractFlags & 1)) {
				if (object->Can_Player_Move() && object->Can_Player_Fire() && object->RTTI != RTTI_BUILDING) {
					ok = ((TechnoClass *)object)->Player_Assign_Mission(MISSION_GUARD_AREA, (AbstractClass *)object->Get_Target_Cell_Ptr(), NULL, NULL);
					if (!ok) {
						return;
					}
				} else if (object->RTTI == RTTI_UNIT) {
					if (As_Unit(object)->SlaveManager || As_Unit(object)->Class->Harvester) {
						ok = ((TechnoClass *)object)->Player_Assign_Mission(MISSION_GUARD_AREA, (AbstractClass *)object->Get_Target_Cell_Ptr(), NULL, NULL);
						if (!ok) {
							return;
						}
					}
				}
			}
		}
		if (ok) {
			VocClass::PlayGlobal(Rule->GuardSound, 1.0f, 0x2000);
		}
	}
}

// FUNCTION: GAMEMD 0x00730EA0
void FUN_00730EA0(void)
{
	if (CurrentObject.Count() > 0) {
		int count = CurrentObject.Count();
		bool ok = true;
		for (int i = 0; i < count; i++) {
			ObjectClass * object = CurrentObject[i];
			if (object && (object->AbstractFlags & 1) && (object->Can_Player_Move() || object->Can_Player_Fire())) {
				ok = ((TechnoClass *)object)->ClickedEvent(6);
				if (!ok) {
					return;
				}
			}
		}
		if (ok) {
			VocClass::PlayGlobal(Rule->StopSound, 1.0f, 0x2000);
		}
	}
}

// FUNCTION: GAMEMD 0x00730F30
void FUN_00730F30(void)
{
	if (!Unsorted::MuteSWLaunches && Rule->MaximumCheerRate + DAT_0084555C < Unsorted::CurrentFrame) {
		OutList.Add(EventClass(PlayerPtr->HeapID, (unsigned char)EventClass::ALL_CHEER));
		DAT_0084555C = Unsorted::CurrentFrame;
	}
}

// FUNCTION: GAMEMD 0x00730FE0
void FUN_00730FE0(void)
{
	if (CurrentObject.Count() > 0) {
		int count = CurrentObject.Count();
		bool ok = true;
		for (int i = 0; i < count; i++) {
			ObjectClass * object = CurrentObject[i];
			if (object && (object->AbstractFlags & 1) && object->Can_Player_Move()) {
				ok = ((TechnoClass *)object)->ClickedEvent(7);
				if (!ok) {
					return;
				}
			}
		}
		if (ok) {
			VocClass::PlayGlobal(Rule->ScatterSound, 1.0f, 0x2000);
		}
	}
}

// FUNCTION: GAMEMD 0x00731060
void __fastcall Group_Assign(int group)
{
	int count = Technos.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = Technos[i];
		if (techno && Player_Owned(techno)) {
			if (techno->Group == group - 1) {
				techno->Group = -1;
			}
			if (techno->IsSelected) {
				techno->Group = group - 1;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x007310D0
void __fastcall Group_Clear(int group)
{
	int count = Technos.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = Technos[i];
		if (techno && Player_Owned(techno) && techno->Group == group - 1) {
			techno->Group = -1;
		}
	}
}

// FUNCTION: GAMEMD 0x00731130
bool __fastcall FUN_00731130(int group)
{
	for (int i = Technos.Count() - 1; i >= 0; i--) {
		TechnoClass * techno = Technos[i];
		if (techno && !techno->IsInLimbo && Player_Owned(techno)) {
			if (techno->Group == group - 1 && !techno->IsSelected) {
				return false;
			}
			if (techno->Group != group - 1 && techno->IsSelected) {
				return false;
			}
		}
	}
	return true;
}

static inline void Cancel_Modes(void)
{
	Map.Power_Mode_Control(0);
	Map.Waypoint_Mode_Control(0, false);
	Map.Repair_Mode_Control(0);
	Map.Sell_Mode_Control(0);
	Map.Place_Beacon_Mode_Control(0);
}

// FUNCTION: GAMEMD 0x007311C0
void __fastcall FUN_007311C0(int group)
{
	Cancel_Modes();
	if (timeGetTime() - DAT_00845550 < 800 && group == DAT_00845554 && FUN_00731130(group)) {
		Group_Reselect(group);
		return;
	}
	DAT_00845550 = timeGetTime();
	DAT_00845554 = group;
	FUN_006DA740(TacticalMap);
	Unsorted::MoveFeedback = true;
	for (int i = 0; i < Technos.Count(); i++) {
		TechnoClass * techno = Technos[i];
		if (techno && !techno->IsInLimbo && techno->Group == group - 1 && Player_Owned(techno) && !techno->IsSelected) {
			techno->Select();
			techno->RadarFlashTimer = Rule->RadarCombatFlashTime;
			Unsorted::MoveFeedback = false;
		}
	}
	Unsorted::MoveFeedback = true;
	FUN_0070D150();
}

// FUNCTION: GAMEMD 0x007313A0
void __fastcall Group_Reselect(int group)
{
	Cancel_Modes();
	if (CurrentObject.Count()) {
		if (!CurrentObject[0]->Is_Foot() || ((FootClass *)CurrentObject[0])->Group != group - 1) {
			FUN_006DA740(TacticalMap);
		}
	}
	for (int i = 0; i < Technos.Count(); i++) {
		TechnoClass * techno = Technos[i];
		if (techno && !techno->IsInLimbo && techno->Group == group - 1 && Player_Owned(techno) && !techno->IsSelected) {
			techno->Select();
			Unsorted::MoveFeedback = false;
		}
	}
	Map.Center_Map();
	Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
	Unsorted::MoveFeedback = true;
}

// FUNCTION: GAMEMD 0x007314C0
void __fastcall Group_Select_Members(int group)
{
	Cancel_Modes();
	Unsorted::MoveFeedback = true;
	for (int i = 0; i < Technos.Count(); i++) {
		TechnoClass * techno = Technos[i];
		if (techno && !techno->IsInLimbo && techno->Group == group - 1 && Player_Owned(techno) && !techno->IsSelected) {
			techno->Select();
			Unsorted::MoveFeedback = false;
		}
	}
	Unsorted::MoveFeedback = true;
}

static inline bool Is_Base_Unit(UnitTypeClass const * type)
{
	for (int k = 0; k < Rule->BaseUnit.Count(); k++) {
		if (Rule->BaseUnit[k] == type) {
			return true;
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x007315A0
void FUN_007315A0(void)
{
	Coord yard = DAT_00B0FE10;
	Coord other = DAT_00B0FE10;
	int i = PlayerPtr->Buildings.Count() - 1;
	if (i >= 0) {
		for (; i >= 0; i--) {
			BuildingClass * building = PlayerPtr->Buildings[i];
			if (building && !building->IsInLimbo) {
				if (building->Class->IsConstructionYard) {
					yard = building->Center_Coord();
					if (building->IsLeader) {
						break;
					}
				} else if (other == DAT_00B0FE10) {
					other = building->Center_Coord();
				}
			}
		}
		if (!(other == DAT_00B0FE10 && yard == DAT_00B0FE10)) {
			goto place;
		}
	}
	if (PlayerPtr->CurUnits) {
		for (int j = Units.Count() - 1; j >= 0; j--) {
			UnitClass * unit = Units[j];
			if (unit && !unit->IsInLimbo && unit->House->Is_Player_Control()) {
				if (Is_Base_Unit(unit->Class)) {
					yard = unit->Center_Coord();
					break;
				}
			}
		}
	}
place:
	Coord base = PlayerPtr->Get_Base_Coord();
	if (!(base == DAT_00B0FE10) && !(base == DAT_00B0FE38)) {
		other = base;
	}
	if (!(yard == DAT_00B0FE10)) {
		TacticalMap->Set_Tactical_Position(yard);
	} else if (!(other == DAT_00B0FE10)) {
		TacticalMap->Set_Tactical_Position(other);
	}
	if (DAT_00880990) {
		Map.Set_Cursor_Pos(DAT_00B0FDF0);
	}
	Map.Set_To_Follow(NULL);
	Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
}

// FUNCTION: GAMEMD 0x00731840
void __fastcall FUN_00731840(int house)
{
	if (Session.Type != GAME_NORMAL && !Scen->Special.IsAllianceFixed && Rule->AlliesAllowed && Rule->AllyChangeAllowed) {
		OutList.Add(EventClass(PlayerPtr->HeapID, (unsigned char)EventClass::ALLY, house));
	}
}

// FUNCTION: GAMEMD 0x007318F0
void FUN_007318F0(void)
{
	if (CurrentObject.Count()) {
		if (!PlayerPtr->IsDefeated && CurrentObject[0]->Owner_HouseClass() != PlayerPtr && CurrentObject[0]->Owner_HouseClass()->IsHuman) {
			FUN_00731840(CurrentObject[0]->Owner());
		}
	}
}

// FUNCTION: GAMEMD 0x00731A10
void Delete_Command(void)
{
	PlanningNode * node = FUN_0063AC60();
	if (node) {
		FUN_00637D00(node);
	} else {
		BeaconManager.DeleteBeacon(-1, -1);
	}
}

// FUNCTION: GAMEMD 0x00731A30
void Command_Beacon(void)
{
	if (!Unsorted::MuteSWLaunches) {
		Map.Place_Beacon_Mode_Control(-1);
	}
}

// FUNCTION: GAMEMD 0x00731A50
void __fastcall Command_Planning_Mode_On(bool flag)
{
	if (!Unsorted::MuteSWLaunches) {
		Planning_Begin();
		Planning_Intro(flag, true);
	}
}

// FUNCTION: GAMEMD 0x00731A70
void __fastcall Command_Planning_Mode_Off(bool flag)
{
	Planning_End();
	if (!Unsorted::MuteSWLaunches) {
		Planning_Intro(flag, false);
	}
}

extern bool DAT_00B0FE58;
extern bool DAT_00B0FE64;
namespace Unsorted { extern int NavCycleMode; }

// FUNCTION: GAMEMD 0x00731A90
bool FUN_00731A90(void)
{
	return Planning_Active();
}

static inline bool All_Selected_Can_Attack_Move(void)
{
	int count = CurrentObject.Count();
	for (int i = 0; i < count; i++) {
		ObjectClass * object = CurrentObject[i];
		if (object && object->Is_Techno()) {
			if (!((TechnoClass *)object)->CanAttackOnTheMove()) {
				return false;
			}
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x00731AA0
bool FUN_00731AA0(void)
{
	return All_Selected_Can_Attack_Move();
}

// FUNCTION: GAMEMD 0x00731AF0
void FUN_00731AF0(void)
{
	if (CurrentObject.Count() == 0) {
		FUN_00730A90(StringTable::LoadString("MSG:NothingSelected", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x358), -1);
		DAT_00B0FE58 = true;
		return;
	}
	if (!All_Selected_Can_Attack_Move()) {
		FUN_00730A90(StringTable::LoadString("MSG:AttackMoveUnsupported", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x35e), -1);
		return;
	}
	DAT_00B0FE58 = true;
}

// FUNCTION: GAMEMD 0x00731BE0
void FUN_00731BE0(void)
{
	DAT_00B0FE58 = false;
}

// FUNCTION: GAMEMD 0x00731BF0
bool FUN_00731BF0(void)
{
	if (DAT_00B0FE58) {
		return true;
	}
	bool a = Keyboard->Down(Options.KeyForceAttack1) || Keyboard->Down(Options.KeyForceAttack2);
	bool b = Keyboard->Down(Options.KeySelect1) || Keyboard->Down(Options.KeySelect2);
	if (a && b) {
		int count = CurrentObject.Count();
		for (int i = 0; i < count; i++) {
			ObjectClass * object = CurrentObject[i];
			if (object && object->Is_Techno()) {
				if (!((TechnoClass *)object)->CanAttackOnTheMove()) {
					return false;
				}
			}
		}
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00731CB0
int FUN_00731CB0(void)
{
	return 0x47;
}

// FUNCTION: GAMEMD 0x00731CC0
int FUN_00731CC0(void)
{
	return 0x16;
}

// FUNCTION: GAMEMD 0x00731CD0
int FUN_00731CD0(void)
{
	return Map.Get_Mouse_Start_Frame((MouseType)0x4d, false);
}

// FUNCTION: GAMEMD 0x00731CE0
int FUN_00731CE0(void)
{
	return Map.Get_Mouse_Start_Frame((MouseType)0x4c, false);
}

// FUNCTION: GAMEMD 0x00731CF0
void FUN_00731CF0(void)
{
	DAT_00B0FE58 = false;
}

// FUNCTION: GAMEMD 0x00731D00
void __fastcall SetNavCycleMode(int mode)
{
	Unsorted::NavCycleMode = mode;
	DAT_00B0FE58 = false;
}

// FUNCTION: GAMEMD 0x00731D10
wchar_t * __fastcall FUN_00731D10(wchar_t * buffer)
{
	if (CurrentObject.Count() == 0) {
		return wcscpy(buffer, StringTable::LoadString("MSG:NothingSelected", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x3f1));
	}
	if (DAT_00B0FE64) {
		return wcscpy(buffer, StringTable::LoadString("MSG:SelAcrossMap", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x3f3));
	}
	return wcscpy(buffer, StringTable::LoadString("MSG:SelAcrossScreen", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x3f5));
}


extern bool DAT_00B0FE64;
extern int DAT_00A8ECC8;
unsigned char __fastcall Is_Techno(ObjectClass * object);
bool __fastcall Is_Owned_Active(TechnoClass * techno, int unused);
int __fastcall FUN_007325C0(TechnoClass * techno, int unused);
void __fastcall FUN_006DA770(Tactical * tactical);
extern Tactical * TacticalMap;

// FUNCTION: GAMEMD 0x00731D90
void __fastcall FUN_00731D90(wchar_t * buffer, wchar_t const * name)
{
	wchar_t upper[100];
	if (DAT_00B0FE6C->Count() && name) {
		wcscpy(upper, name);
		_wcsupr(upper);
		int count = CurrentObject.Count();
		if (count == 0) {
			swprintf(buffer, StringTable::LoadString("MSG:NoUnitsSel", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x408), upper);
			return;
		}
		int total = 0;
		for (int i = 0; i < count; i++) {
			ObjectClass * object = CurrentObject[i];
			if (object && object->Is_Techno()) {
				HouseClass * house = ((TechnoClass *)object)->House;
				total += object->Class_Of()->Cost_Of(house);
			}
		}
		swprintf(buffer, StringTable::LoadString("MSG:UnitsWorth", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x41c), count, upper, total);
		return;
	}
	wcscpy(buffer, StringTable::LoadString("MSG:NavEmpty", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x3fe));
}

// FUNCTION: GAMEMD 0x00731EB0
TechnoList * __fastcall Collect_Technos(bool (__fastcall * test)(TechnoClass *, int), int arg)
{
	TechnoList * result = new TechnoList;
	int count = Technos.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = Technos[i];
		if (test(techno, arg)) {
			result->Add(techno);
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x00731F70
TechnoList * __fastcall Collect_Visible(bool (__fastcall * test)(TechnoClass *, int), int arg)
{
	TechnoList * result = new TechnoList;
	int count = TacticalMap->Selectable_Count();
	for (int i = 0; i < count; i++) {
		ObjectClass * object = TacticalMap->Selectable_Object(i);
		if (object && object->Is_Techno() && test((TechnoClass *)object, arg)) {
			result->Add((TechnoClass *)object);
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x00732050
TechnoList * Collect_Selected(void)
{
	TechnoList * result = new TechnoList;
	int count = DAT_00A8ECC8;
	for (int i = 0; i < count; i++) {
		ObjectClass * object = CurrentObject[i];
		if (object && object->Is_Techno()) {
			result->Add((TechnoClass *)object);
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x00732110
void __fastcall For_Each(TechnoList * list, void (__fastcall * fn)(TechnoClass *, int), int arg)
{
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		fn((*list)[i], arg);
	}
}

// FUNCTION: GAMEMD 0x00732140
void __fastcall For_Each_If(TechnoList * list, bool (__fastcall * test)(TechnoClass *, int), void (__fastcall * fn)(TechnoClass *, int), int test_arg, int fn_arg)
{
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = (*list)[i];
		if (test(techno, test_arg)) {
			fn(techno, fn_arg);
		}
	}
}

// FUNCTION: GAMEMD 0x00732190
bool __fastcall All_Of(TechnoList * list, bool (__fastcall * test)(TechnoClass *, int), int arg)
{
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		if (!test((*list)[i], arg)) {
			return false;
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x007321D0
bool __fastcall Any_Of(TechnoList * list, bool (__fastcall * test)(TechnoClass *, int), int arg)
{
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		if (test((*list)[i], arg)) {
			return true;
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00732210
int __fastcall Find_Name(DynamicVectorClass<char const *> * list, char const * name)
{
	for (int i = 0; i < list->Count(); i++) {
		if (strcmp(name, (*list)[i]) == 0) {
			return i;
		}
	}
	return -1;
}

static inline TechnoList * Collect_Owned_Visible(void)
{
	TechnoList * list = new TechnoList;
	int count = TacticalMap->Selectable_Count();
	for (int i = 0; i < count; ++i) {
		ObjectClass * object = TacticalMap->Selectable_Object(i);
		if (Is_Techno(object)) {
			TechnoClass * item = (TechnoClass *)object;
			if (Is_Owned_Active(item, 0)) {
				list->Add(item);
			}
		}
	}
	return list;
}

static inline bool Has_Unselected_Combatants(TechnoList * list)
{
	int count = list->Count();
	for (int i = 0; i < count; ++i) {
		TechnoClass * techno = (*list)[i];
		if (techno->Fetch_RTTI() != RTTI_BUILDING && techno->Techno_Type_Class()->IsSelectableCombatant &&
		    techno->CanBeSelectedNow() && !techno->IsSelected) {
			return true;
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00732280
void __fastcall FUN_00732280(bool clear)
{
	wchar_t text[256];
	if (Unsorted::MuteSWLaunches) {
		return;
	}
	FUN_006DA770(TacticalMap);
	if (Unsorted::NavCycleMode != 1) {
		DAT_00B0FE64 = false;
	}

	TechnoList * list;
	if (DAT_00B0FE64) {
		list = Collect_Technos(Is_Owned_Active, 0);
	} else {
		list = Collect_Owned_Visible();
		if (!Has_Unselected_Combatants(list)) {
			DAT_00B0FE64 = true;
		}
		if (DAT_00B0FE64) {
			delete list;
			list = Collect_Technos(Is_Owned_Active, 0);
		}
	}
	if (clear) {
		FUN_006DA740(TacticalMap);
	}
	int count = list->Count();
	for (int i = 0; i < count; ++i) {
		TechnoClass * techno = (*list)[i];
		if ((unsigned char)FUN_007325C0(techno, 0)) {
			techno->Select();
		}
	}
	FUN_00731D10(text);
	FUN_00730A90(text, 240);
	delete list;
	Unsorted::NavCycleMode = 1;
	DAT_00B0FE58 = false;
}

// FUNCTION: GAMEMD 0x00732580
bool __fastcall Is_Owned_Active(TechnoClass * techno, int unused)
{
	bool active = techno && techno->IsActive;
	bool owned = false;
	if (active) {
		if (Session.Type == GAME_NORMAL) {
			owned = techno->House->IsPlayerControl;
		} else {
			owned = techno->House->Is_Player_Control();
		}
	}
	return active && owned;
}

// FUNCTION: GAMEMD 0x007325C0
int __fastcall Is_Selectable_Combatant(TechnoClass * techno, int unused)
{
	if (techno->Fetch_RTTI() != RTTI_BUILDING && techno->Techno_Type_Class()->IsSelectableCombatant && techno->CanBeSelectedNow()) {
		return true;
	}
	return false;
}

bool __fastcall FUN_00732770(TechnoClass * techno, char const * name);

static inline TechnoList * Visible_Of_Name(char const * name)
{
	TechnoList * list = new TechnoList(0, NULL);
	int count = TacticalMap->Selectable_Count();
	for (int i = 0; i < count; i++) {
		ObjectClass * object = TacticalMap->Selectable_Object(i);
		if (object && object->Is_Techno()) {
			TechnoClass * item = (TechnoClass *)object;
			if (FUN_00732770(item, name)) {
				list->Add(item);
			}
		}
	}
	return list;
}

static inline TechnoList * All_Of_Name(char const * name)
{
	TechnoList * list = new TechnoList(0, NULL);
	int count = Technos.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = Technos[i];
		if (FUN_00732770(techno, name)) {
			list->Add(techno);
		}
	}
	return list;
}

// FUNCTION: GAMEMD 0x00732600
void __fastcall Unselect_Units_Of_Type(char const * name)
{
	TechnoList * list;
	if (DAT_00B0FE64) {
		list = All_Of_Name(name);
	} else {
		list = Visible_Of_Name(name);
	}
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		(*list)[i]->Unselect();
	}
	if (list) {
		delete list;
	}
}

// FUNCTION: GAMEMD 0x00732770
int __fastcall Is_Player_Alive_Unit_Of(TechnoClass * techno, char const * name)
{
	if (techno && techno->IsActive && Player_Owned(techno) && techno->Is_Type_Named(name)) {
		return true;
	}
	return false;
}

namespace Unsorted { extern bool TypeSelecting; }
extern unsigned TypeSelectKeyTime;
void __fastcall FUN_00732950(void);

typedef DynamicVectorClass<char const *> NameList;
NameList * FUN_00732D10(void);
bool __fastcall Is_Named_Selectable(TechnoClass * techno, NameList * names);

namespace Game { void __fastcall UICommands_TypeSelect_7327D0(char const * name); }

// FUNCTION: GAMEMD 0x007327D0
void __fastcall Game::UICommands_TypeSelect_7327D0(char const * name)
{
	bool feedback = Unsorted::MoveFeedback;
	Unsorted::MoveFeedback = false;
	TechnoList * list;
	if (DAT_00B0FE64) {
		list = All_Of_Name(name);
	} else {
		list = Visible_Of_Name(name);
	}
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		(*list)[i]->Select();
	}
	if (list) {
		delete list;
	}
	Unsorted::MoveFeedback = feedback;
}

static bool __fastcall Named_Selection_Test(TechnoClass * techno, int context)
{
	bool selectable = Is_Named_Selectable(techno, (NameList *)context);
	bool selected = techno->IsSelected;
	return selectable && !selected;
}

// FUNCTION: GAMEMD 0x00732950
void __fastcall FUN_00732950(void)
{
	wchar_t text[256];
	if (Unsorted::MuteSWLaunches) {
		return;
	}
	FUN_006DA770(TacticalMap);
	if (Unsorted::NavCycleMode != 2) {
		DAT_00B0FE64 = false;
	}
	NameList * names = FUN_00732D10();
	TechnoList * list;
	if (DAT_00B0FE64) {
		list = Collect_Technos(Is_Owned_Active, 0);
	} else {
		list = Collect_Owned_Visible();
		if (!Any_Of(list, Named_Selection_Test, (int)names)) {
			DAT_00B0FE64 = true;
		}
		if (DAT_00B0FE64) {
			delete list;
			list = Collect_Technos(Is_Owned_Active, 0);
		}
	}
	int count = list->Count();
	for (int i = 0; i < count; ++i) {
		TechnoClass * techno = (*list)[i];
		if (Is_Named_Selectable(techno, names)) {
			techno->Select();
		}
	}
	FUN_00731D10(text);
	FUN_00730A90(text, 240);
	Unsorted::NavCycleMode = 2;
	DAT_00B0FE58 = false;
	delete names;
	delete list;
}

// FUNCTION: GAMEMD 0x00732C30
bool __fastcall Is_Named_Selectable(TechnoClass * techno, DynamicVectorClass<char const *> * names)
{
	int count = names->Count();
	for (int i = 0; i < count; i++) {
		char const * name = (*names)[i];
		bool matches_name = techno->Is_Type_Named(name);
		if (matches_name) {
			bool selectable_now = techno->CanBeSelectedNow();
			if (selectable_now) {
				return true;
			}
			if (techno && techno->Fetch_RTTI() == RTTI_BUILDING) {
				TechnoTypeClass const * type = techno->Techno_Type_Class();
				bool can_undeploy = type->UndeploysInto != NULL;
				if (can_undeploy) {
					return true;
				}
			}
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00732CA0
void Type_Select_Key_Down(void)
{
	if (!Unsorted::TypeSelecting) {
		Unsorted::TypeSelecting = true;
		TypeSelectKeyTime = timeGetTime();
	}
}

// FUNCTION: GAMEMD 0x00732CC0
void Type_Select_Key_Up(void)
{
	if (Unsorted::TypeSelecting) {
		Unsorted::TypeSelecting = false;
		if (abs((int)(timeGetTime() - TypeSelectKeyTime)) <= 500) {
			FUN_00732950();
			Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
		}
	}
}

// FUNCTION: GAMEMD 0x00732D00
bool IsTypeSelecting(void)
{
	return Unsorted::TypeSelecting;
}

typedef DynamicVectorClass<char const *> NameList;

static inline bool Add_Name(NameList * list, char const * name)
{
	int index = -1;
	for (int i = 0; i < list->Count(); i++) {
		if (strcmp(name, (*list)[i]) == 0) {
			index = i;
			break;
		}
	}
	if (index == -1) {
		list->Add((char *)name);
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00732D10
NameList * FUN_00732D10(void)
{
	NameList * list = new NameList(0, NULL);
	int count = DAT_00A8ECC8;
	for (int i = 0; i < count; i++) {
		ObjectClass * object = CurrentObject[i];
		if (Add_Name(list, object->Class_Of()->IniName)) {
			if (object->Techno_Type_Class()->DeploysInto) {
				Add_Name(list, object->Techno_Type_Class()->DeploysInto->IniName);
			}
			if (object->Techno_Type_Class()->UndeploysInto) {
				Add_Name(list, object->Techno_Type_Class()->UndeploysInto->IniName);
			}
		}
	}
	return list;
}

// FUNCTION: GAMEMD 0x00732FF0
void __fastcall For_Each_Of_Type(char const * name, void (__fastcall * fn)(ObjectClass *, int), int arg)
{
	TechnoList * list;
	if (DAT_00B0FE64) {
		list = new TechnoList(0, NULL);
		int count = Technos.Count();
		for (int i = 0; i < count; i++) {
			TechnoClass * techno = Technos[i];
			if (FUN_00732770(techno, name)) {
				list->Add(techno);
			}
		}
	} else {
		list = Visible_Of_Name(name);
	}
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		fn((*list)[i], arg);
	}
	if (list) {
		delete list;
	}
}

// FUNCTION: GAMEMD 0x00733160
void __fastcall Detach_From_Command_List(AbstractClass * object)
{
	if (DAT_00B0FE6C) {
		for (int i = DAT_00B0FE6C->Count() - 1; i >= 0; --i) {
			if ((*DAT_00B0FE6C)[i] == object) {
				DAT_00B0FE6C->Delete_Index(i);
				return;
			}
		}
	}
}

bool __fastcall FUN_007335F0(TechnoClass * techno, int unused);

// FUNCTION: GAMEMD 0x007331B0
void Refresh_Type_Select_List(void)
{
	FUN_00730970();
	TechnoList * list = Collect_Selected();
	DAT_00B0FE6C = list;
	if (list->Count() == 0) {
		if (list) {
			delete list;
		}
		DAT_00B0FE6C = NULL;
		list = Collect_Visible(FUN_007335F0, 0);
		DAT_00B0FE6C = list;
	}
}

extern wchar_t const DAT_00887734[];

// FUNCTION: GAMEMD 0x007335F0
bool __fastcall FUN_007335F0(TechnoClass * techno, int unused)
{
	return(techno && techno->IsActive && Player_Owned(techno) && techno->Fetch_RTTI() != RTTI_BUILDING);
}

// FUNCTION: GAMEMD 0x00733640
wchar_t const * __fastcall FUN_00733640(int status)
{
	if (status == 0) {
		return StringTable::LoadString("MSG:Critical", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x644);
	}
	if (status == 1) {
		return StringTable::LoadString("MSG:HeavilyDamaged", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x646);
	}
	if (status == 2) {
		return StringTable::LoadString("MSG:Healthy", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x648);
	}
	return DAT_00887734;
}

// FUNCTION: GAMEMD 0x007336A0
int __fastcall FUN_007336A0(int value)
{
	if (value == -1) {
		return 0;
	}
	if (value == 0) {
		return 1;
	}
	return value == 1 ? 2 : 0;
}

// FUNCTION: GAMEMD 0x00733930
wchar_t const * __fastcall FUN_00733930(int level)
{
	if (level == 0) {
		return StringTable::LoadString("MSG:Elite", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x68e);
	}
	if (level == 1) {
		return StringTable::LoadString("MSG:Veteran", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x690);
	}
	if (level == 2) {
		return StringTable::LoadString("MSG:LittleExperience", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x692);
	}
	return DAT_00887734;
}

// FUNCTION: GAMEMD 0x00733990
int __fastcall FUN_00733990(int value)
{
	if (value == -1) {
		return 0;
	}
	if (value == 0) {
		return 1;
	}
	return value == 1 ? 2 : 0;
}

// FUNCTION: GAMEMD 0x00733C60
int __fastcall FUN_00733C60(TechnoClass * techno, char const * name)
{
	char const * id = techno->Class_Of()->IniName;
	if (name && strcmp(id, name) == 0 && techno->CanBeSelectedNow()) {
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00733CD0
NameList * __fastcall Collect_Type_Names(TechnoList * objects)
{
	NameList * list = new NameList(0, NULL);
	int count = objects->Count();
	for (int i = 0; i < count; i++) {
		Add_Name(list, (*objects)[i]->Class_Of()->IniName);
	}
	return list;
}

extern int DAT_00845558;

typedef DynamicVectorClass<int> IntList;

static inline NameList * Names_Of(TechnoList * items)
{
	NameList * names = new NameList(0, 0);
	int count = items->Count();
	for (int i = 0; i < count; i++) {
		char const * name = (*items)[i]->Class_Of()->Name();
		if (Find_Name(names, name) == -1) {
			names->Add(name);
		}
	}
	return names;
}

// FUNCTION: GAMEMD 0x00733E10
char * __fastcall Pick_Type_By_Cost(TechnoList * items, char const * preferred, int limit, int * best)
{
	IntList * totals;
	NameList * names = Names_Of(items);
	int i;
	int j;
	int count;
	totals = new IntList;
	int namecount = names->Count();
	for (int n = namecount; n > 0; n--) {
		totals->Add(0);
	}
	count = items->Count();
	for (i = 0; i < count; i++) {
		TechnoClass * item = (*items)[i];
		char const * name = item->Class_Of()->Name();
		int found = Find_Name(names, name);
		HouseClass * key = item->House;
		int old = (*totals)[found];
		int cost = item->Class_Of()->Cost_Of(key);
		(*totals)[found] = old + cost;
	}
	*best = 0;
	int pick = -1;
	if (preferred) {
		for (j = 0; j < namecount; j++) {
			if (strcmp(preferred, (*names)[j]) && (*totals)[j] < limit && (*totals)[j] > *best) {
				*best = (*totals)[j];
				pick = j;
			}
		}
	}
	if (!preferred || *best == 0) {
		int max = 0;
		int idx = -1;
		for (j = 0; j < namecount; j++) {
			if ((*totals)[j] > max) {
				max = (*totals)[j];
				idx = j;
			}
		}
		*best = max;
		pick = idx;
	}
	char const * chosen = preferred;
	if (pick != -1) {
		chosen = (*names)[pick];
	}
	char * result = new char[100];
	if (chosen) {
		strcpy(result, chosen);
	}
	delete names;
	delete totals;
	return(result);
}

Cell Recall_Radar_Event_Cell(void);
Cell Recall_Previous_Radar_Event_Cell(void);

// FUNCTION: GAMEMD 0x00734120
void FUN_00734120(void)
{
	Cell cell;
	if (timeGetTime() - DAT_00845558 < 1600) {
		cell = Recall_Previous_Radar_Event_Cell();
	} else {
		cell = Recall_Radar_Event_Cell();
	}
	DAT_00845558 = timeGetTime();
	if (cell != DAT_00B0FDF0) {
		Coord coord(cell);
		int lift = Map[coord].Height * CELL_LEPTON_W / 2;
		coord -= Coord(lift, lift, 0);
		TacticalMap->Set_Tactical_Position(coord);
		if (Map.PendingObject) {
			Map.Set_Cursor_Pos(DAT_00B0FDF0);
		}
	}
}

// FUNCTION: GAMEMD 0x00734210
void FUN_00734210(void)
{
	DAT_00845550 = timeGetTime() - 0x641;
	DAT_00845554 = -1;
	DAT_00845558 = timeGetTime() - 0x641;
	DAT_0084555C = -100;
}

extern BuildingClass * DAT_00B0FE5C;
extern BuildingClass * DAT_00B0FE60;

// FUNCTION: GAMEMD 0x00734250
void __fastcall FUN_00734250(BuildingClass * building)
{
	if (building->Class->BuildCat == 5) {
		DAT_00B0FE60 = building;
	} else {
		DAT_00B0FE5C = building;
	}
}

// FUNCTION: GAMEMD 0x00734270
void TechnoClass::ClearSidebarTabObject(void)
{
	if (this == NULL) {
		DAT_00B0FE5C = NULL;
		DAT_00B0FE60 = NULL;
	} else if (this == (TechnoClass *)DAT_00B0FE5C) {
		DAT_00B0FE5C = NULL;
	} else if (this == (TechnoClass *)DAT_00B0FE60) {
		DAT_00B0FE60 = NULL;
	}
}

// FUNCTION: GAMEMD 0x007342A0
BuildingClass * FUN_007342A0(void)
{
	return DAT_00B0FE5C;
}

// FUNCTION: GAMEMD 0x007342B0
BuildingClass * FUN_007342B0(void)
{
	return DAT_00B0FE60;
}

// FUNCTION: GAMEMD 0x007342C0
unsigned char __fastcall Is_Techno(ObjectClass * object)
{
	if (!object) {
		return 0;
	}
	unsigned char flag = object->AbstractFlags & 1;
	return flag;
}

// TEMPLATE: GAMEMD 0x007342D0
// ??0?$DynamicVectorClass@PAVTechnoClass@@@@QAE@IPBQAVTechnoClass@@@Z
template class DynamicVectorClass<TechnoClass *>;

// TEMPLATE: GAMEMD 0x00734330
// ??0?$DynamicVectorClass@PBD@@QAE@IPBQBD@Z
// TEMPLATE: GAMEMD 0x00734390
// ?Add@?$DynamicVectorClass@PBD@@QAE_NABQBD@Z
template class DynamicVectorClass<char const *>;

// TEMPLATE: GAMEMD 0x007343E0
// ??0?$VectorClass@PBD@@QAE@HPBQBD@Z
template class VectorClass<char const *>;

extern int DAT_00845560;
extern int DAT_00845564;
int __fastcall FUN_007336A0(int value);
wchar_t const * __fastcall FUN_00733640(int status);
int __fastcall FUN_00733990(int value);
wchar_t const * __fastcall FUN_00733930(int level);

// FUNCTION: GAMEMD 0x00733380
void __fastcall FUN_00733380(bool redraw)
{
	wchar_t text[256];
	if (Unsorted::MuteSWLaunches) return;
	int status;
	if (Unsorted::NavCycleMode != 3) {
		Refresh_Type_Select_List();
		FUN_006DA740(TacticalMap);
		status = 0;
	} else {
		status = FUN_007336A0(DAT_00845560);
		if (redraw) FUN_006DA740(TacticalMap);
	}
	TechnoList * list = DAT_00B0FE6C;
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = (*list)[i];
		if (techno->GetHealthStatus() == status) techno->Select();
	}
	wchar_t const * name = FUN_00733640(status);
	SmartPtr<TechnoList> all(Collect_Selected());
	int selected = all->Count();
	for (int j = 0; j < selected; j++) {
		TechnoClass * techno = (*all)[j];
		if (techno->GetHealthStatus() != status) {
			name = StringTable::LoadString("MSG:Mixed", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x62f);
			break;
		}
	}
	delete all;
	FUN_00731D90(text, name);
	FUN_00730A90(text, 240);
	DAT_00845560 = status;
	int remaining = DAT_00B0FE6C->Count();
	Unsorted::NavCycleMode = 0;
	if (remaining) Unsorted::NavCycleMode = 3;
	DAT_00B0FE58 = false;
}

// FUNCTION: GAMEMD 0x007336C0
void __fastcall FUN_007336C0(bool redraw)
{
	wchar_t text[256];
	if (Unsorted::MuteSWLaunches) return;
	int status;
	if (Unsorted::NavCycleMode != 4) {
		Refresh_Type_Select_List();
		FUN_006DA740(TacticalMap);
		status = 0;
	} else {
		status = FUN_00733990(DAT_00845564);
		if (redraw) FUN_006DA740(TacticalMap);
	}
	TechnoList * list = DAT_00B0FE6C;
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = (*list)[i];
		if (techno->Veterancy.Remaining_Levels() == status) techno->Select();
	}
	wchar_t const * name = FUN_00733930(status);
	SmartPtr<TechnoList> all(Collect_Selected());
	int selected = all->Count();
	for (int j = 0; j < selected; j++) {
		TechnoClass * techno = (*all)[j];
		if (techno->Veterancy.Remaining_Levels() != status) {
			name = StringTable::LoadString("MSG:Mixed", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x67a);
			break;
		}
	}
	delete all;
	FUN_00731D90(text, name);
	FUN_00730A90(text, 240);
	DAT_00845564 = status;
	int remaining = DAT_00B0FE6C->Count();
	Unsorted::NavCycleMode = 0;
	if (remaining) Unsorted::NavCycleMode = 4;
	DAT_00B0FE58 = false;
}

extern int DAT_00B0FE70;
extern char DAT_00B0FD70[];

// FUNCTION: GAMEMD 0x007339B0
void __fastcall FUN_007339B0(bool redraw)
{
	wchar_t text[256];
	if (Unsorted::MuteSWLaunches) return;
	int cost;
	char * type;
	if (Unsorted::NavCycleMode != 5) {
		Refresh_Type_Select_List();
		FUN_006DA740(TacticalMap);
		type = Pick_Type_By_Cost(DAT_00B0FE6C, NULL, INT_MAX, &cost);
	} else {
		type = Pick_Type_By_Cost(DAT_00B0FE6C, DAT_00B0FD70, DAT_00B0FE70, &cost);
		if (redraw) FUN_006DA740(TacticalMap);
	}
	TechnoList * list = DAT_00B0FE6C;
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = (*list)[i];
		if (FUN_00733C60(techno, type)) techno->Select();
	}
	wchar_t const * name = NULL;
	SmartPtr<TechnoList> all(Collect_Selected());
	if (!All_Of(all, (bool (__fastcall *)(TechnoClass *, int))FUN_00733C60, (int)type)) {
		name = StringTable::LoadString("MSG:Mixed", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x6c3);
	}
	if (!name && CurrentObject.Count() > 0) {
		name = CurrentObject[0]->Class_Of()->UIName;
	}
	FUN_00731D90(text, name);
	FUN_00730A90(text, 240);
	DAT_00B0FE70 = cost;
	strcpy(DAT_00B0FD70, type);
	if (type) delete [] type;
	int remaining = all->Count();
	Unsorted::NavCycleMode = 0;
	if (remaining) Unsorted::NavCycleMode = 5;
	DAT_00B0FE58 = false;
	delete all;
}
