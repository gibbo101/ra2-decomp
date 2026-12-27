// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "ftimer.h"
#include "rect.h"
#include "geometry.h"
#include "cast.h"
#include "buildcat.hh"

extern bool AllowVoice;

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
bool AttackMoveMode = false;
BuildingClass * SidebarStructureTabObject = NULL;
BuildingClass * SidebarDefenseTabObject = NULL;
bool SelectAcrossMap = false;
namespace Unsorted { bool TypeSelecting = false; }
unsigned TypeSelectKeyTime = 0;
TechnoList * TypeSelectList = NULL;
int LastTypeCost = 0;

extern HouseClass * PlayerPtr;
extern QueueClass<EventClass, MAX_EVENTS> OutList;

int LastGroupSelectionTime = -100;
int LastSelectedGroup = -1;
int LastRadarEventRecallTime = -100;
int LastCheerFrame = -100;
int LastSelectedHealthStatus = -1;
int LastSelectedVeterancyLevel = -1;

bool Planning_Active(void);
void Planning_Refuse_No_Guard_Area(void);
void __fastcall Group_Reselect(int group);
void __fastcall Unselect_All_Objects(Tactical * tactical);

class PlanningNodeClass;
PlanningNodeClass * Planning_Get_Highlighted_Node(void);
void __fastcall Planning_Send_Delete_Event(PlanningNodeClass * node);
void Planning_Begin(void);
void Planning_End(void);
void __fastcall Planning_Intro(bool button, bool intro);
#include "beacon.h"
#include "audattr.h"
#include "absflags.hh"
#include "navcycle.hh"

enum VeterancyNavType {
	VETERANCY_ELITE,
	VETERANCY_VETERAN,
	VETERANCY_ROOKIE
};

extern BeaconManagerClass BeaconManager;


// FUNCTION: GAMEMD 0x00730970
void Free_Type_Select_List(void)
{
	if (TypeSelectList) {
		delete TypeSelectList;
		TypeSelectList = NULL;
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
int __fastcall Group_Count(int group)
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

static int Command_Message_Color(void)
{
	int color = 3;
	if (PlayerPtr) {
		color = PlayerPtr->Scheme;
	}
	return color;
}

// FUNCTION: GAMEMD 0x00730A90
void __fastcall Show_Command_Message(wchar_t const * text, int timeout)
{
	if (timeout == -1) {
		timeout = 4 * TIMER_SECOND;
	}
	Session.Messages.Add_Message(NULL, 0, text, Command_Message_Color(), TextPrintType(TPF_USE_GRAD_PAL | TPF_FULLSHADOW | TPF_6PT_GRAD), timeout, true);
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
void Deploy_Command(void)
{
	ObjectClass * object;
	bool played = false;
	if (CurrentObject.Count() <= 0) return;
	if (CurrentObject[0] != NULL) {
		BuildingClass * first = (BuildingClass *)CurrentObject[0];
		if (Is_Target_Building(first) && first->GetOccupantCount() > 0 && first->House->Is_Player_Control()) {
			object = CurrentObject[0];
			if (object && (object->AbstractFlags & ABSTRACT_TECHNO) && ((TechnoClass *)object)->ClickedEvent(EventClass::DEPLOY)) {
				VocClass::PlayGlobal(Rule->DeploySound, 1.0f, AUDIO_PAN_CENTER);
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
			if (object->RTTI == RTTI_INFANTRY && ((InfantryClass *)object)->Is_Deployer()) {
				if (((InfantryClass *)object)->Is_Deploying()) {
					deployed = true;
				} else {
					undeployed = true;
				}
				if (deployed && undeployed) break;
			} else if (object->RTTI == RTTI_UNIT && ((UnitClass *)object)->Class->IsSimpleDeployer) {
				if (((UnitClass *)object)->Is_Deployed_Or_Deploying()) {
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
		if (object && (object->Can_Player_Move() || object->Can_Player_Fire()) && (object->AbstractFlags & ABSTRACT_TECHNO)) {
			TechnoClass * techno = (TechnoClass *)object;
			if (techno->Can_Attack_Now() && techno->Can_Deploy_Now() && !techno->Berzerk) {
				InfantryClass * infantry = (object->RTTI == RTTI_INFANTRY) ? (InfantryClass *)object : NULL;
				UnitClass * unit = (object->RTTI == RTTI_UNIT) ? (UnitClass *)object : NULL;
				if (infantry && infantry->Is_Deployer() && deployed && undeployed && infantry->Is_Deploying()) {
					continue;
				}
				if (unit && unit->Class->IsSimpleDeployer && deployed && undeployed && unit->Is_Deployed_Or_Deploying()) {
					continue;
				}
				if (techno->ClickedEvent(EventClass::DEPLOY)) {
					played = true;
				}
			}
		}
	}
	if (played) {
		VocClass::PlayGlobal(Rule->DeploySound, 1.0f, AUDIO_PAN_CENTER);
	}
}

// FUNCTION: GAMEMD 0x00730D60
void Guard_Command(void)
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
			if (object && (object->AbstractFlags & ABSTRACT_TECHNO)) {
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
			VocClass::PlayGlobal(Rule->GuardSound, 1.0f, AUDIO_PAN_CENTER);
		}
	}
}

// FUNCTION: GAMEMD 0x00730EA0
void Stop_Command(void)
{
	if (CurrentObject.Count() > 0) {
		int count = CurrentObject.Count();
		bool ok = true;
		for (int i = 0; i < count; i++) {
			ObjectClass * object = CurrentObject[i];
			if (object && (object->AbstractFlags & ABSTRACT_TECHNO) && (object->Can_Player_Move() || object->Can_Player_Fire())) {
				ok = ((TechnoClass *)object)->ClickedEvent(EventClass::IDLE);
				if (!ok) {
					return;
				}
			}
		}
		if (ok) {
			VocClass::PlayGlobal(Rule->StopSound, 1.0f, AUDIO_PAN_CENTER);
		}
	}
}

// FUNCTION: GAMEMD 0x00730F30
void All_To_Cheer_Command(void)
{
	if (!Session.MultiplayerObserver && Rule->MaximumCheerRate + LastCheerFrame < ::Frame) {
		OutList.Add(EventClass(PlayerPtr->HeapID, (unsigned char)EventClass::ALL_CHEER));
		LastCheerFrame = ::Frame;
	}
}

// FUNCTION: GAMEMD 0x00730FE0
void Scatter_Command(void)
{
	if (CurrentObject.Count() > 0) {
		int count = CurrentObject.Count();
		bool ok = true;
		for (int i = 0; i < count; i++) {
			ObjectClass * object = CurrentObject[i];
			if (object && (object->AbstractFlags & ABSTRACT_TECHNO) && object->Can_Player_Move()) {
				ok = ((TechnoClass *)object)->ClickedEvent(EventClass::SCATTER);
				if (!ok) {
					return;
				}
			}
		}
		if (ok) {
			VocClass::PlayGlobal(Rule->ScatterSound, 1.0f, AUDIO_PAN_CENTER);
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
bool __fastcall Group_Is_Selection(int group)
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
void __fastcall Group_Select(int group)
{
	Cancel_Modes();
	if (timeGetTime() - LastGroupSelectionTime < 800 && group == LastSelectedGroup && Group_Is_Selection(group)) {
		Group_Reselect(group);
		return;
	}
	LastGroupSelectionTime = timeGetTime();
	LastSelectedGroup = group;
	Unselect_All_Objects(TacticalMap);
	AllowVoice = true;
	for (int i = 0; i < Technos.Count(); i++) {
		TechnoClass * techno = Technos[i];
		if (techno && !techno->IsInLimbo && techno->Group == group - 1 && Player_Owned(techno) && !techno->IsSelected) {
			techno->Select();
			techno->RadarFlashTimer = Rule->RadarCombatFlashTime;
			AllowVoice = false;
		}
	}
	AllowVoice = true;
	TechnoClass::Reset_Action_Line_Timer();
}

// FUNCTION: GAMEMD 0x007313A0
void __fastcall Group_Reselect(int group)
{
	Cancel_Modes();
	if (CurrentObject.Count()) {
		if (!CurrentObject[0]->Is_Foot() || ((FootClass *)CurrentObject[0])->Group != group - 1) {
			Unselect_All_Objects(TacticalMap);
		}
	}
	for (int i = 0; i < Technos.Count(); i++) {
		TechnoClass * techno = Technos[i];
		if (techno && !techno->IsInLimbo && techno->Group == group - 1 && Player_Owned(techno) && !techno->IsSelected) {
			techno->Select();
			AllowVoice = false;
		}
	}
	Map.Center_Map();
	Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
	AllowVoice = true;
}

// FUNCTION: GAMEMD 0x007314C0
void __fastcall Group_Select_Members(int group)
{
	Cancel_Modes();
	AllowVoice = true;
	for (int i = 0; i < Technos.Count(); i++) {
		TechnoClass * techno = Technos[i];
		if (techno && !techno->IsInLimbo && techno->Group == group - 1 && Player_Owned(techno) && !techno->IsSelected) {
			techno->Select();
			AllowVoice = false;
		}
	}
	AllowVoice = true;
}

// FUNCTION: GAMEMD 0x007315A0
void Center_On_Base(void)
{
	Coord yard = COORD_NONE;
	Coord other = COORD_NONE;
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
				} else if (other == COORD_NONE) {
					other = building->Center_Coord();
				}
			}
		}
		if (!(other == COORD_NONE && yard == COORD_NONE)) {
			goto place;
		}
	}
	if (PlayerPtr->CurUnits) {
		for (int j = Units.Count() - 1; j >= 0; j--) {
			UnitClass * unit = Units[j];
			if (unit && !unit->IsInLimbo && unit->House->Is_Player_Control()) {
				if (Rule->BaseUnit.Is_In_List(unit->Class)) {
					yard = unit->Center_Coord();
					break;
				}
			}
		}
	}
place:
	Coord base = PlayerPtr->Center_Of_Base();
	if (!(base == COORD_NONE) && !(base == CELL_CENTER_COORD)) {
		other = base;
	}
	if (!(yard == COORD_NONE)) {
		TacticalMap->Set_Tactical_Position(yard);
	} else if (!(other == COORD_NONE)) {
		TacticalMap->Set_Tactical_Position(other);
	}
	if (Map.PendingObject) {
		Map.Set_Cursor_Pos(CELL_NONE);
	}
	Map.Set_To_Follow(NULL);
	Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
}

// FUNCTION: GAMEMD 0x00731840
void __fastcall Request_Alliance(int house)
{
	if (Session.Type != GAME_NORMAL && !Scen->Special.IsAllianceFixed && Rule->AlliesAllowed && Rule->AllyChangeAllowed) {
		OutList.Add(EventClass(PlayerPtr->HeapID, (unsigned char)EventClass::ALLY, house));
	}
}

// FUNCTION: GAMEMD 0x007318F0
void Alliance_Command(void)
{
	if (CurrentObject.Count()) {
		if (!PlayerPtr->IsDefeated && CurrentObject[0]->Owner_HouseClass() != PlayerPtr && CurrentObject[0]->Owner_HouseClass()->IsHuman) {
			Request_Alliance(CurrentObject[0]->Owner());
		}
	}
}

// FUNCTION: GAMEMD 0x00731A10
void Delete_Command(void)
{
	PlanningNodeClass * node = Planning_Get_Highlighted_Node();
	if (node) {
		Planning_Send_Delete_Event(node);
	} else {
		BeaconManager.DeleteBeacon(HOUSE_NONE, -1);
	}
}

// FUNCTION: GAMEMD 0x00731A30
void Command_Beacon(void)
{
	if (!Session.MultiplayerObserver) {
		Map.Place_Beacon_Mode_Control(-1);
	}
}

// FUNCTION: GAMEMD 0x00731A50
void __fastcall Command_Planning_Mode_On(bool button)
{
	if (!Session.MultiplayerObserver) {
		Planning_Begin();
		Planning_Intro(button, true);
	}
}

// FUNCTION: GAMEMD 0x00731A70
void __fastcall Command_Planning_Mode_Off(bool button)
{
	Planning_End();
	if (!Session.MultiplayerObserver) {
		Planning_Intro(button, false);
	}
}

namespace Unsorted { int NavCycleMode = NAV_CYCLE_NONE; }

// FUNCTION: GAMEMD 0x00731A90
bool Planning_Mode_Active(void)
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
bool All_Can_Attack_Move(void)
{
	return All_Selected_Can_Attack_Move();
}

// FUNCTION: GAMEMD 0x00731AF0
void Attack_Move_Command(void)
{
	if (CurrentObject.Count() == 0) {
		Show_Command_Message(StringTable::LoadString("MSG:NothingSelected", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x358), -1);
		AttackMoveMode = true;
		return;
	}
	if (!All_Selected_Can_Attack_Move()) {
		Show_Command_Message(StringTable::LoadString("MSG:AttackMoveUnsupported", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x35e), -1);
		return;
	}
	AttackMoveMode = true;
}

// FUNCTION: GAMEMD 0x00731BE0
void Attack_Move_Disarm(void)
{
	AttackMoveMode = false;
}

// FUNCTION: GAMEMD 0x00731BF0
bool Is_Attack_Move_Armed(void)
{
	if (AttackMoveMode) {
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
int Attack_Move_Cursor(void)
{
	return MOUSE_ATTACK_MOVE;
}

// FUNCTION: GAMEMD 0x00731CC0
int Guard_Area_Cursor(void)
{
	return MOUSE_AREA_GUARD;
}

// FUNCTION: GAMEMD 0x00731CD0
int Attack_Move_Mouse_Frame(void)
{
	return Map.Get_Mouse_Start_Frame(MOUSE_ATTACK_MOVE_FRAME, false);
}

// FUNCTION: GAMEMD 0x00731CE0
int Guard_Area_Mouse_Frame(void)
{
	return Map.Get_Mouse_Start_Frame(MOUSE_GUARD_AREA_FRAME, false);
}

// FUNCTION: GAMEMD 0x00731CF0
void Attack_Move_Cancel(void)
{
	AttackMoveMode = false;
}

// FUNCTION: GAMEMD 0x00731D00
void __fastcall SetNavCycleMode(int mode)
{
	Unsorted::NavCycleMode = mode;
	AttackMoveMode = false;
}

// FUNCTION: GAMEMD 0x00731D10
wchar_t * __fastcall Selection_Scope_Message(wchar_t * buffer)
{
	if (CurrentObject.Count() == 0) {
		return wcscpy(buffer, StringTable::LoadString("MSG:NothingSelected", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x3f1));
	}
	if (SelectAcrossMap) {
		return wcscpy(buffer, StringTable::LoadString("MSG:SelAcrossMap", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x3f3));
	}
	return wcscpy(buffer, StringTable::LoadString("MSG:SelAcrossScreen", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x3f5));
}

unsigned char __fastcall Is_Techno(ObjectClass * object);
bool __fastcall Is_Owned_Active(TechnoClass * techno, int unused);
bool __fastcall Is_Selectable_Combatant(TechnoClass * techno, int unused);
bool __fastcall Unselect_Foreign_Object(Tactical * tactical);
extern Tactical * TacticalMap;

// FUNCTION: GAMEMD 0x00731D90
void __fastcall Get_Selection_Info_Text(wchar_t * buffer, wchar_t const * name)
{
	wchar_t upper[100];
	if (TypeSelectList->Count() && name) {
		wcscpy(upper, name);
		wcsupr(upper);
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
	int count = CurrentObject.Count();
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

static bool __fastcall Combatant_Selection_Test(TechnoClass * techno, int unused)
{
	bool selectable = techno->Fetch_RTTI() != RTTI_BUILDING && techno->Techno_Type_Class()->IsSelectableCombatant &&
		techno->CanBeSelectedNow();
	bool selected = techno->IsSelected;
	return selectable && !selected;
}

static void __fastcall Select_Combatant(TechnoClass * techno, int unused)
{
	if (Is_Selectable_Combatant(techno, unused)) {
		techno->Select();
	}
}

// FUNCTION: GAMEMD 0x00732280
void __fastcall Combatant_Select_Command(bool clear)
{
	wchar_t text[256];
	if (Session.MultiplayerObserver) {
		return;
	}
	Unselect_Foreign_Object(TacticalMap);
	if (Unsorted::NavCycleMode != NAV_CYCLE_COMBATANTS) {
		SelectAcrossMap = false;
	}

	TechnoList * list;
	if (SelectAcrossMap) {
		list = Collect_Technos(Is_Owned_Active, NULL);
	} else {
		list = Collect_Owned_Visible();
		if (!Any_Of(list, Combatant_Selection_Test, NULL)) {
			SelectAcrossMap = true;
		}
		if (SelectAcrossMap) {
			delete list;
			list = Collect_Technos(Is_Owned_Active, NULL);
		}
	}
	if (clear) {
		Unselect_All_Objects(TacticalMap);
	}
	For_Each(list, Select_Combatant, 0);
	Selection_Scope_Message(text);
	Show_Command_Message(text, 240);
	delete list;
	Unsorted::NavCycleMode = NAV_CYCLE_COMBATANTS;
	AttackMoveMode = false;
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
bool __fastcall Is_Selectable_Combatant(TechnoClass * techno, int unused)
{
	return techno->Fetch_RTTI() != RTTI_BUILDING && techno->Techno_Type_Class()->IsSelectableCombatant && techno->CanBeSelectedNow();
}

bool __fastcall Is_Player_Alive_Unit_Of(TechnoClass * techno, char const * name);

typedef bool (__fastcall *NamedUnitTest)(TechnoClass *, char const *);

static inline TechnoList * Collect_Visible_Named_Units(NamedUnitTest test, char const * name)
{
	TechnoList * list = new TechnoList(0, NULL);
	int count = TacticalMap->Selectable_Count();
	for (int i = 0; i < count; i++) {
		ObjectClass * object = TacticalMap->Selectable_Object(i);
		if (object && object->Is_Techno()) {
			TechnoClass * item = (TechnoClass *)object;
			if (test(item, name)) {
				list->Add(item);
			}
		}
	}
	return list;
}

static inline TechnoList * Collect_Named_Units(NamedUnitTest test, char const * name)
{
	TechnoList * list = new TechnoList(0, NULL);
	int count = Technos.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = Technos[i];
		if (test(techno, name)) {
			list->Add(techno);
		}
	}
	return list;
}

// FUNCTION: GAMEMD 0x00732600
void __fastcall Unselect_Units_Of_Type(char const * name)
{
	NamedUnitTest test = Is_Player_Alive_Unit_Of;
	TechnoList * list;
	if (SelectAcrossMap) {
		list = Collect_Named_Units(test, name);
	} else {
		list = Collect_Visible_Named_Units(test, name);
	}
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		(*list)[i]->Unselect();
	}
	delete list;
}

// FUNCTION: GAMEMD 0x00732770
bool __fastcall Is_Player_Alive_Unit_Of(TechnoClass * techno, char const * name)
{
	return techno && techno->IsActive && Player_Owned(techno) && techno->Is_Type_Named(name);
}

void __fastcall Type_Select_Command(void);

typedef DynamicVectorClass<char const *> NameList;
NameList * Collect_Selected_Type_Names(void);
bool __fastcall Is_Named_Selectable(TechnoClass * techno, NameList * names);

// FUNCTION: GAMEMD 0x007327D0
void __fastcall Select_Type(char const * name)
{
	bool feedback = AllowVoice;
	AllowVoice = false;
	NamedUnitTest test = Is_Player_Alive_Unit_Of;
	TechnoList * list;
	if (SelectAcrossMap) {
		list = Collect_Named_Units(test, name);
	} else {
		list = Collect_Visible_Named_Units(test, name);
	}
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		(*list)[i]->Select();
	}
	delete list;
	AllowVoice = feedback;
}

static bool __fastcall Named_Selection_Test(TechnoClass * techno, int context)
{
	bool selectable = Is_Named_Selectable(techno, (NameList *)context);
	bool selected = techno->IsSelected;
	return selectable && !selected;
}

// FUNCTION: GAMEMD 0x00732950
void __fastcall Type_Select_Command(void)
{
	wchar_t text[256];
	if (Session.MultiplayerObserver) {
		return;
	}
	Unselect_Foreign_Object(TacticalMap);
	if (Unsorted::NavCycleMode != NAV_CYCLE_TYPE) {
		SelectAcrossMap = false;
	}
	NameList * names = Collect_Selected_Type_Names();
	TechnoList * list;
	if (SelectAcrossMap) {
		list = Collect_Technos(Is_Owned_Active, NULL);
	} else {
		list = Collect_Owned_Visible();
		if (!Any_Of(list, Named_Selection_Test, (int)names)) {
			SelectAcrossMap = true;
		}
		if (SelectAcrossMap) {
			delete list;
			list = Collect_Technos(Is_Owned_Active, NULL);
		}
	}
	int count = list->Count();
	for (int i = 0; i < count; ++i) {
		TechnoClass * techno = (*list)[i];
		if (Is_Named_Selectable(techno, names)) {
			techno->Select();
		}
	}
	Selection_Scope_Message(text);
	Show_Command_Message(text, 240);
	Unsorted::NavCycleMode = NAV_CYCLE_TYPE;
	AttackMoveMode = false;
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
			Type_Select_Command();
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
NameList * Collect_Selected_Type_Names(void)
{
	NameList * list = new NameList(0, NULL);
	int count = CurrentObject.Count();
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
	NamedUnitTest test = Is_Player_Alive_Unit_Of;
	TechnoList * list;
	if (SelectAcrossMap) {
		list = Collect_Named_Units(test, name);
	} else {
		list = Collect_Visible_Named_Units(test, name);
	}
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		fn((*list)[i], arg);
	}
	delete list;
}

// FUNCTION: GAMEMD 0x00733160
void __fastcall Detach_From_Command_List(AbstractClass * object)
{
	if (TypeSelectList) {
		for (int i = TypeSelectList->Count() - 1; i >= 0; --i) {
			if ((*TypeSelectList)[i] == object) {
				TypeSelectList->Delete_Index(i);
				return;
			}
		}
	}
}

bool __fastcall Is_Own_Active_Unit(TechnoClass * techno, int unused);

// FUNCTION: GAMEMD 0x007331B0
void Refresh_Type_Select_List(void)
{
	Free_Type_Select_List();
	TechnoList * list = Collect_Selected();
	TypeSelectList = list;
	if (list->Count() == 0) {
		if (list) {
			delete list;
		}
		TypeSelectList = NULL;
		list = Collect_Visible(Is_Own_Active_Unit, NULL);
		TypeSelectList = list;
	}
}

int __fastcall Next_Health_State(int value);
wchar_t const * __fastcall Health_Name(int status);
int __fastcall Next_Veterancy_State(int value);
wchar_t const * __fastcall Veterancy_Name(int level);

// FUNCTION: GAMEMD 0x00733380
void __fastcall Health_Nav_Command(bool redraw)
{
	wchar_t text[256];
	if (Session.MultiplayerObserver) return;
	int status;
	if (Unsorted::NavCycleMode != NAV_CYCLE_HEALTH) {
		Refresh_Type_Select_List();
		Unselect_All_Objects(TacticalMap);
		status = HEALTH_RED;
	} else {
		status = Next_Health_State(LastSelectedHealthStatus);
		if (redraw) Unselect_All_Objects(TacticalMap);
	}
	TechnoList * list = TypeSelectList;
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = (*list)[i];
		if (techno->GetHealthStatus() == status) techno->Select();
	}
	wchar_t const * name = Health_Name(status);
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
	Get_Selection_Info_Text(text, name);
	Show_Command_Message(text, 240);
	LastSelectedHealthStatus = status;
	int remaining = TypeSelectList->Count();
	Unsorted::NavCycleMode = NAV_CYCLE_NONE;
	if (remaining) Unsorted::NavCycleMode = NAV_CYCLE_HEALTH;
	AttackMoveMode = false;
}

// FUNCTION: GAMEMD 0x007335F0
bool __fastcall Is_Own_Active_Unit(TechnoClass * techno, int unused)
{
	return(techno && techno->IsActive && Player_Owned(techno) && techno->Fetch_RTTI() != RTTI_BUILDING);
}

// FUNCTION: GAMEMD 0x00733640
wchar_t const * __fastcall Health_Name(int status)
{
	if (status == HEALTH_RED) {
		return StringTable::LoadString("MSG:Critical", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x644);
	}
	if (status == HEALTH_YELLOW) {
		return StringTable::LoadString("MSG:HeavilyDamaged", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x646);
	}
	if (status == HEALTH_GREEN) {
		return StringTable::LoadString("MSG:Healthy", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x648);
	}
	return L"";
}

// FUNCTION: GAMEMD 0x007336A0
int __fastcall Next_Health_State(int value)
{
	if (value == -1) {
		return HEALTH_RED;
	}
	if (value == HEALTH_RED) {
		return HEALTH_YELLOW;
	}
	return value == HEALTH_YELLOW ? HEALTH_GREEN : HEALTH_RED;
}

// FUNCTION: GAMEMD 0x007336C0
void __fastcall Veterancy_Nav_Command(bool redraw)
{
	wchar_t text[256];
	if (Session.MultiplayerObserver) return;
	int status;
	if (Unsorted::NavCycleMode != NAV_CYCLE_VETERANCY) {
		Refresh_Type_Select_List();
		Unselect_All_Objects(TacticalMap);
		status = VETERANCY_ELITE;
	} else {
		status = Next_Veterancy_State(LastSelectedVeterancyLevel);
		if (redraw) Unselect_All_Objects(TacticalMap);
	}
	TechnoList * list = TypeSelectList;
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = (*list)[i];
		if (techno->Veterancy.Remaining_Levels() == status) techno->Select();
	}
	wchar_t const * name = Veterancy_Name(status);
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
	Get_Selection_Info_Text(text, name);
	Show_Command_Message(text, 240);
	LastSelectedVeterancyLevel = status;
	int remaining = TypeSelectList->Count();
	Unsorted::NavCycleMode = NAV_CYCLE_NONE;
	if (remaining) Unsorted::NavCycleMode = NAV_CYCLE_VETERANCY;
	AttackMoveMode = false;
}

// FUNCTION: GAMEMD 0x00733930
wchar_t const * __fastcall Veterancy_Name(int level)
{
	if (level == VETERANCY_ELITE) {
		return StringTable::LoadString("MSG:Elite", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x68e);
	}
	if (level == VETERANCY_VETERAN) {
		return StringTable::LoadString("MSG:Veteran", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x690);
	}
	if (level == VETERANCY_ROOKIE) {
		return StringTable::LoadString("MSG:LittleExperience", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x692);
	}
	return L"";
}

// FUNCTION: GAMEMD 0x00733990
int __fastcall Next_Veterancy_State(int value)
{
	if (value == -1) {
		return VETERANCY_ELITE;
	}
	if (value == VETERANCY_ELITE) {
		return VETERANCY_VETERAN;
	}
	return value == VETERANCY_VETERAN ? VETERANCY_ROOKIE : VETERANCY_ELITE;
}

char LastTypeID[100];
char * __fastcall Pick_Type_By_Cost(TechnoList * items, char const * preferred, int limit, int * best);
int __fastcall Is_Selectable_Of_Type(TechnoClass * techno, char const * name);

// FUNCTION: GAMEMD 0x007339B0
void __fastcall Select_By_Cost(bool redraw)
{
	wchar_t text[256];
	if (Session.MultiplayerObserver) return;
	int cost;
	char * type;
	if (Unsorted::NavCycleMode != NAV_CYCLE_COST) {
		Refresh_Type_Select_List();
		Unselect_All_Objects(TacticalMap);
		type = Pick_Type_By_Cost(TypeSelectList, NULL, INT_MAX, &cost);
	} else {
		type = Pick_Type_By_Cost(TypeSelectList, LastTypeID, LastTypeCost, &cost);
		if (redraw) Unselect_All_Objects(TacticalMap);
	}
	TechnoList * list = TypeSelectList;
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = (*list)[i];
		if (Is_Selectable_Of_Type(techno, type)) techno->Select();
	}
	wchar_t const * name = NULL;
	SmartPtr<TechnoList> all(Collect_Selected());
	if (!All_Of(all, (bool (__fastcall *)(TechnoClass *, int))Is_Selectable_Of_Type, (int)type)) {
		name = StringTable::LoadString("MSG:Mixed", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x6c3);
	}
	if (!name && CurrentObject.Count() > 0) {
		name = CurrentObject[0]->Class_Of()->UIName;
	}
	Get_Selection_Info_Text(text, name);
	Show_Command_Message(text, 240);
	LastTypeCost = cost;
	strcpy(LastTypeID, type);
	if (type) delete [] type;
	int remaining = all->Count();
	Unsorted::NavCycleMode = NAV_CYCLE_NONE;
	if (remaining) Unsorted::NavCycleMode = NAV_CYCLE_COST;
	AttackMoveMode = false;
	delete all;
}

// FUNCTION: GAMEMD 0x00733C60
int __fastcall Is_Selectable_Of_Type(TechnoClass * techno, char const * name)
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
		char const * name = (*objects)[i]->Class_Of()->Name();
		if (Find_Name(list, name) == -1) {
			list->Add(name);
		}
	}
	return list;
}

typedef DynamicVectorClass<int> IntList;

// FUNCTION: GAMEMD 0x00733E10
char * __fastcall Pick_Type_By_Cost(TechnoList * items, char const * preferred, int limit, int * best)
{
	IntList * totals;
	NameList * names = Collect_Type_Names(items);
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
void Center_On_Radar_Event(void)
{
	Cell cell;
	if (timeGetTime() - LastRadarEventRecallTime < 1600) {
		cell = Recall_Previous_Radar_Event_Cell();
	} else {
		cell = Recall_Radar_Event_Cell();
	}
	LastRadarEventRecallTime = timeGetTime();
	if (cell != CELL_NONE) {
		Coord coord(cell);
		int lift = Map[coord].Height * CELL_LEPTON_W / 2;
		coord -= Coord(lift, lift, 0);
		TacticalMap->Set_Tactical_Position(coord);
		if (Map.PendingObject) {
			Map.Set_Cursor_Pos(CELL_NONE);
		}
	}
}

// FUNCTION: GAMEMD 0x00734210
void Reset_Command_Timers(void)
{
	LastGroupSelectionTime = timeGetTime() - 0x641;
	LastSelectedGroup = -1;
	LastRadarEventRecallTime = timeGetTime() - 0x641;
	LastCheerFrame = -100;
}

// FUNCTION: GAMEMD 0x00734250
void __fastcall Set_Tab_Building(BuildingClass * building)
{
	if (building->Class->BuildCat == BUILDCAT_COMBAT) {
		SidebarDefenseTabObject = building;
	} else {
		SidebarStructureTabObject = building;
	}
}

// FUNCTION: GAMEMD 0x00734270
void TechnoClass::ClearSidebarTabObject(void)
{
	if (this == NULL) {
		SidebarStructureTabObject = NULL;
		SidebarDefenseTabObject = NULL;
	} else if (this == (TechnoClass *)SidebarStructureTabObject) {
		SidebarStructureTabObject = NULL;
	} else if (this == (TechnoClass *)SidebarDefenseTabObject) {
		SidebarDefenseTabObject = NULL;
	}
}

// FUNCTION: GAMEMD 0x007342A0
BuildingClass * Get_Structure_Tab_Object(void)
{
	return SidebarStructureTabObject;
}

// FUNCTION: GAMEMD 0x007342B0
BuildingClass * Get_Defense_Tab_Object(void)
{
	return SidebarDefenseTabObject;
}

// FUNCTION: GAMEMD 0x007342C0
unsigned char __fastcall Is_Techno(ObjectClass * object)
{
	if (!object) {
		return false;
	}
	unsigned char flag = object->AbstractFlags & ABSTRACT_TECHNO;
	return flag;
}

// TEMPLATE: GAMEMD 0x007342D0
// ??0?$DynamicVectorClass@PAVTechnoClass@@@@QAE@IPBQAVTechnoClass@@@Z

// TEMPLATE: GAMEMD 0x00734330
// ??0?$DynamicVectorClass@PBD@@QAE@IPBQBD@Z
// TEMPLATE: GAMEMD 0x00734390
// ?Add@?$DynamicVectorClass@PBD@@QAE_NABQBD@Z

// TEMPLATE: GAMEMD 0x007343E0
// ??0?$VectorClass@PBD@@QAE@HPBQBD@Z
