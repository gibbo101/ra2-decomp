// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"

#include "_surface.h"
#include "geometry.h"
#include <string.h>
#include "stringtable.h"
#include "notice.h"
#include "target.h"
#include "convert.h"
#include "draw.h"
#include "dsurface.h"
#include "_rect.h"
#include "rect.h"
#include "shapeset.h"
#include <stddef.h>
#include "_tactica.h"
#include "globals.h"
#include "house.h"
#include "vector.h"
#include "point.h"
#include "planning.h"
#include "techno.h"
#include "foot.h"
#include "event.h"
#undef LoadString
#include "voc.h"
#include "_rules.h"
#include "rules.h"
#include "fastmath.h"
#include "mission.h"

void __fastcall Planning_Draw_Node(PlanningNodeClass * node);
void __fastcall Planning_Draw_Filled_Node(PlanningNodeClass * node);
static inline PlanningNodeClass * Hover_Node_At(Point2D point);
PlanningNodeClass * __fastcall Planning_Get_Selected_Node(void);
void __fastcall Planning_Set_Selected_Node(PlanningNodeClass * node);
void __fastcall Planning_Connect_Selection(void);

extern Rect __fastcall Get_Title_Screen_Area(void);
Coord __fastcall Planning_Event_Coord(EventClass const & event);
void __fastcall Schedule_Event_Next_Frame(EventClass * event);
extern ConvertClass * MouseDrawer;
#include "mouse.h"

static inline void Shrink_Rect(Rect & r)
{
	bool empty = r.Width <= -2 || r.Height <= -2;
	if (empty) {
		r.Set(0, 0, 0, 0);
	} else {
		r.X += 1;
		r.Y += 1;
		r.Width -= 2;
		r.Height -= 2;
	}
}

bool PlanningNodeClass::PlanningModeActive = false;

// SYNTHETIC: GAMEMD 0x006333D0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00633400 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00633420 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x00633440 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x00633460 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x00633480 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x006334A0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x006334E0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00633510 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00633540 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x00633570 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x00633580 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x006335A0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x006335C0 SYMBOL
// _$E42
// SYNTHETIC: GAMEMD 0x006335E0 SYMBOL
// _$E138
// SYNTHETIC: GAMEMD 0x00633620 SYMBOL
// _$E135
// SYNTHETIC: GAMEMD 0x00633680 SYMBOL
// _$E144
// SYNTHETIC: GAMEMD 0x006336C0 SYMBOL
// _$E141
// SYNTHETIC: GAMEMD 0x00633720 SYMBOL
// _$E150
// SYNTHETIC: GAMEMD 0x00633760 SYMBOL
// _$E147
// SYNTHETIC: GAMEMD 0x006337C0 SYMBOL
// _$E156
// SYNTHETIC: GAMEMD 0x00633800 SYMBOL
// _$E153
// SYNTHETIC: GAMEMD 0x00633860 SYMBOL
// _$E161
// SYNTHETIC: GAMEMD 0x006338A0 SYMBOL
// _$E159
// SYNTHETIC: GAMEMD 0x00633900 SYMBOL
// _$E166
// SYNTHETIC: GAMEMD 0x00633940 SYMBOL
// _$E164
DynamicVectorClass<EventClass *> PlanningTokenClass::OwnedEventVector;
DynamicVectorClass<PlanningNodeClass *> PlanningNodeClass::NodeRebuildQueue;
DynamicVectorClass<TechnoClass *> PlanningTokenClass::Technos;
DynamicVectorClass<PlanningNodeClass *> PlanningNodeClass::PlanNodeArray;
DynamicVectorClass<PlanningNodeClass *> PlanningNodeClass::DrawnNodeArray;
DynamicVectorClass<PlanningTokenClass *> PlanningTokenClass::Tokens;

#include "tactical.h"
#include "noticeid.hh"
#include "audpan.hh"
#include "planevt.hh"

enum PlanningOrderType {
	PLANNING_ORDER_ACCEPTED = -1,
	PLANNING_ORDER_REFUSED,
	PLANNING_ORDER_AFTER_TERMINATING,
	PLANNING_ORDER_AFTER_CONTINUAL
};

// SYNTHETIC: GAMEMD 0x006339A0 SYMBOL
// _$E172
Point2D PlanningMouseDown;

// FUNCTION: GAMEMD 0x006339B0
int __fastcall Planning_House(TechnoClass * techno)
{
	HouseClass * house = techno->House;
	int index = house->HeapID;
	if (house->Is_Player_Control() && PlayerPtr) {
		index = PlayerPtr->HeapID;
	}
	return index;
}

// FUNCTION: GAMEMD 0x006339E0
Point2D __fastcall Planning_Coord_Pixel(Coord const & coord)
{
	Point2D pixel;
	TacticalMap->Coord_To_Pixel(coord, pixel);
	pixel.X += TacticalRect.X;
	pixel.Y += TacticalRect.Y;
	return pixel;
}

// FUNCTION: GAMEMD 0x00633A20
PlanningMemberClass::PlanningMemberClass(void) : Owner(NULL), Packet(NULL), Branch(-1), Active(false)
{
}

// FUNCTION: GAMEMD 0x00633A40
void PlanningMemberClass::Set_Owner(TechnoClass * owner)
{
	Owner = owner;
}

// FUNCTION: GAMEMD 0x00633A50
void PlanningMemberClass::Set_Packet(EventClass * packet)
{
	Packet = packet;
}

// FUNCTION: GAMEMD 0x00633A60
void PlanningMemberClass::Set_Branch(int branch)
{
	Branch = branch;
}

// FUNCTION: GAMEMD 0x00633A70
void PlanningMemberClass::Set_Active(bool active)
{
	Active = active;
}

// FUNCTION: GAMEMD 0x00633A80
TechnoClass * PlanningMemberClass::Get_Owner(void)
{
	return Owner;
}

// FUNCTION: GAMEMD 0x00633A90
EventClass * PlanningMemberClass::Get_Packet(void)
{
	return Packet;
}

// FUNCTION: GAMEMD 0x00633AA0
int PlanningMemberClass::Get_Branch(void)
{
	return Branch;
}

// FUNCTION: GAMEMD 0x00633AB0
bool PlanningMemberClass::Get_Active(void)
{
	return Active;
}

void __fastcall Planning_Draw_Midpoint_Shape(Point2D a, Point2D b, int outline, int fill, int frame);

// SYNTHETIC: GAMEMD 0x0063D9C0
// ??_GPlanningNodeClass@@QAEPAXI@Z

// TEMPLATE: GAMEMD 0x0063DB60
// ?Clear@?$DynamicVectorClass@PAVPlanningMemberClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0063DB90
// ?ID@?$DynamicVectorClass@PAVPlanningMemberClass@@@@UAEHPBQAVPlanningMemberClass@@@Z
// TEMPLATE: GAMEMD 0x0063DBB0
// ?GetItem@?$VectorClass@PAVPlanningMemberClass@@@@UBEPAVPlanningMemberClass@@H@Z
// TEMPLATE: GAMEMD 0x0063DBC0
// ?Clear@?$DynamicVectorClass@PAVPlanningBranchClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0063DBF0
// ?ID@?$DynamicVectorClass@PAVPlanningBranchClass@@@@UAEHPBQAVPlanningBranchClass@@@Z
// TEMPLATE: GAMEMD 0x0063DC10
// ?GetItem@?$VectorClass@PAVPlanningBranchClass@@@@UBEPAVPlanningBranchClass@@H@Z
// TEMPLATE: GAMEMD 0x0063DC20
// ?Clear@?$DynamicVectorClass@PAVPlanningNodeClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0063DC50
// ?ID@?$DynamicVectorClass@PAVPlanningNodeClass@@@@UAEHPBQAVPlanningNodeClass@@@Z
// TEMPLATE: GAMEMD 0x0063DC70
// ?GetItem@?$VectorClass@PAVPlanningNodeClass@@@@UBEPAVPlanningNodeClass@@H@Z
// TEMPLATE: GAMEMD 0x0063DE30
// ?Clear@?$VectorClass@PAVPlanningMemberClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0063DFD0
// ?Delete@?$DynamicVectorClass@PAVPlanningMemberClass@@@@QAE_NABQAVPlanningMemberClass@@@Z
// TEMPLATE: GAMEMD 0x0063E140
// ?Clear@?$VectorClass@PAVPlanningBranchClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0063E590
// ?Delete_Index@?$DynamicVectorClass@PAVPlanningNodeClass@@@@QAE_NH@Z
// TEMPLATE: GAMEMD 0x0063E5D0
// ?Delete@?$DynamicVectorClass@PAVPlanningNodeClass@@@@QAE_NABQAVPlanningNodeClass@@@Z
// TEMPLATE: GAMEMD 0x0063E900
// ?Delete@?$DynamicVectorClass@PAVTechnoClass@@@@QAE_NABQAVTechnoClass@@@Z
// TEMPLATE: GAMEMD 0x0063EBD0
// ?Delete@?$DynamicVectorClass@PAVPlanningTokenClass@@@@QAE_NABQAVPlanningTokenClass@@@Z
// TEMPLATE: GAMEMD 0x0063EF70
// ?Delete_Index@?$DynamicVectorClass@PAVPlanningMemberClass@@@@QAE_NH@Z
// TEMPLATE: GAMEMD 0x0063F040
// ?Delete_Index@?$DynamicVectorClass@PAVPlanningTokenClass@@@@QAE_NH@Z
// TEMPLATE: GAMEMD 0x0063E540
// ?Add@?$DynamicVectorClass@PAVPlanningNodeClass@@@@QAE_NABQAVPlanningNodeClass@@@Z

// SYNTHETIC: GAMEMD 0x0063EE30
// ??_G?$VectorClass@PAVEventClass@@@@UAEPAXI@Z


INoticeSink * PlanningNoticeListener;
PlanningNodeClass * PlanningHoverNode;
PlanningNodeClass * PlanningSelectedNode;
PlanningNodeClass * PlanningHighlightedNode;
bool PlanningClearingTokens = false;
int PlanningPerHouseCounts[24];

void __fastcall Planning_Uncount(int slot);
void __fastcall Planning_Queue_Node(PlanningNodeClass * node);
void __fastcall Planning_Unlist_Token(PlanningTokenClass * token);
void __fastcall Planning_Unlist_Techno(TechnoClass * techno);

// FUNCTION: GAMEMD 0x00633AC0
PlanningBranchClass::PlanningBranchClass(void) : Count(0), Color(-1)
{
}

// FUNCTION: GAMEMD 0x00633AE0
void PlanningBranchClass::Set_Event(EventClass const & event)
{
	Event = event;
}

// FUNCTION: GAMEMD 0x00633B00
void PlanningBranchClass::Set_Count(int count)
{
	Count = count;
}

// FUNCTION: GAMEMD 0x00633B10
void PlanningBranchClass::Set_Color(int color)
{
	Color = color;
}

// FUNCTION: GAMEMD 0x00633B20
void PlanningBranchClass::Clear_Count(void)
{
	Count = 0;
}

// FUNCTION: GAMEMD 0x00633B30
int PlanningBranchClass::Inc_Count(void)
{
	return ++Count;
}

// FUNCTION: GAMEMD 0x00633B40
int PlanningBranchClass::Dec_Count(void)
{
	return --Count;
}

// FUNCTION: GAMEMD 0x00633B50
EventClass PlanningBranchClass::Get_Event(void)
{
	return Event;
}

// FUNCTION: GAMEMD 0x00633B70
int PlanningBranchClass::Get_Count(void)
{
	return Count;
}

// FUNCTION: GAMEMD 0x00633B80
int PlanningBranchClass::Get_Color(void)
{
	return Color;
}

// FUNCTION: GAMEMD 0x00633B90
Coord PlanningBranchClass::Get_Coord(void)
{
	return Coord(Planning_Event_Coord(Event));
}

// FUNCTION: GAMEMD 0x00633BC0
Coord __fastcall Planning_Event_Coord(EventClass const & event)
{
	if (event.Type == EventClass::MEGAMISSION) {
		AbstractClass * object;
		if (event.Data.MegaMission.Target.Is_Valid()) {
			object = event.Data.MegaMission.Target.As_Abstract();
			if (object) {
				return object->As_Coord();
			}
		} else if (event.Data.MegaMission.Follow.Is_Valid()) {
			object = event.Data.MegaMission.Follow.As_Abstract();
			if (object) {
				return object->As_Coord();
			}
		} else if (event.Data.MegaMission.Destination.Is_Valid()) {
			object = event.Data.MegaMission.Destination.As_Abstract();
			if (object) {
				return object->As_Coord();
			}
		}
	}
	return Coord(-1, -1, -1);
}

// FUNCTION: GAMEMD 0x00633C60
Point2D PlanningBranchClass::Get_Pixel(void)
{
	Coord coord = Planning_Event_Coord(Event);
	return Planning_Coord_Pixel(coord);
}

// FUNCTION: GAMEMD 0x00633CC0
PlanningNodeClass::PlanningNodeClass(int id) : Id(id), Queued(false), LoopBranchIndex(-1), Color(-1)
{
}

// FUNCTION: GAMEMD 0x00633D30
PlanningNodeClass::~PlanningNodeClass()
{
	Clear();
	Planning_Unlist_Node(this);
}

// FUNCTION: GAMEMD 0x00633E50
int PlanningNodeClass::Get_Id(void)
{
	return Id;
}

// FUNCTION: GAMEMD 0x00633E60
int PlanningNodeClass::Get_Count(void)
{
	return PlanningMembers.Count();
}

// FUNCTION: GAMEMD 0x00633E70
int PlanningNodeClass::Index_In(TechnoClass * techno)
{
	PlanningTokenClass * token = techno->Get_Planning_Token();
	return token->PlanningNodes.ID(this);
}

// FUNCTION: GAMEMD 0x00633EA0
PlanningNodeClass * PlanningNodeClass::Prev_Node(TechnoClass * techno)
{
	PlanningTokenClass * token = techno->Get_Planning_Token();
	int index = token->PlanningNodes.ID(this);
	if (index == -1) return NULL;
	int count = token->PlanningNodes.Count();
	if (count == 1) return this;
	index--;
	if (index < 0) index = count - 1;
	return token->Node_At(index);
}

// FUNCTION: GAMEMD 0x00633F20
PlanningNodeClass * PlanningNodeClass::Next_Node(TechnoClass * techno)
{
	PlanningTokenClass * token = techno->Get_Planning_Token();
	int index = token->PlanningNodes.ID(this);
	if (index == -1) return NULL;
	int count = token->PlanningNodes.Count();
	if (count == 1) return this;
	index++;
	if (index >= count) index = 0;
	return token->Node_At(index);
}

// FUNCTION: GAMEMD 0x00633FA0
void PlanningNodeClass::Add_Member(TechnoClass * techno, EventClass const * event)
{
	PlanningMemberClass * member = new PlanningMemberClass;
	member->Set_Owner(techno);
	EventClass * packet = new EventClass;
	*packet = *event;
	member->Set_Packet(packet);
	PlanningMembers.Add(member);
	techno->Get_Planning_Token()->Add_Node(this);
	Assign_Branch(member);
}

// FUNCTION: GAMEMD 0x006340B0
void PlanningNodeClass::Remove_Member(TechnoClass * techno)
{
	PlanningMemberClass * member = Get_Member(techno);
	if (member) {
		Detach(member);
		delete member->Get_Packet();
		PlanningMembers.Delete(member);
		delete member;
		if (Get_Count() == 0) {
			delete this;
		}
	}
}

// FUNCTION: GAMEMD 0x00634290
int PlanningNodeClass::Find_Member(TechnoClass * techno)
{
	int result = -1;
	int count = PlanningMembers.Count();
	for (int i = 0; i < count; i++) {
		if (PlanningMembers[i]->Get_Owner() == techno) {
			result = i;
			break;
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x006342D0
TechnoClass * PlanningNodeClass::Member_Owner(int index)
{
	PlanningMemberClass * member = PlanningMembers[index];
	return member->Get_Owner();
}

Rect __fastcall Planning_Centered_Rect(Point2D center, int size);

// FUNCTION: GAMEMD 0x006342E0
EventClass PlanningNodeClass::Get_Event(int index)
{
	PlanningMemberClass * member = PlanningMembers[index];
	return *member->Get_Packet();
}

// FUNCTION: GAMEMD 0x00634310
EventClass PlanningNodeClass::Get_Event_For(TechnoClass * techno)
{
	return *Get_Member(techno)->Packet;
}

// FUNCTION: GAMEMD 0x00634360
bool PlanningNodeClass::Has_Member(TechnoClass * techno)
{
	return Find_Member(techno) != -1;
}

// FUNCTION: GAMEMD 0x006343B0
HouseClass * PlanningNodeClass::Lead_House(void)
{
	return PlanningMembers[0]->Owner->House;
}

// FUNCTION: GAMEMD 0x006343C0
Coord PlanningNodeClass::Lead_Coord(void)
{
	Coord coord = Planning_Event_Coord(*PlanningMembers[0]->Get_Packet());
	return coord;
}

// FUNCTION: GAMEMD 0x00634400
Point2D PlanningNodeClass::Lead_Pixel(void)
{
	Coord coord = Lead_Coord();
	Point2D pixel = Planning_Coord_Pixel(coord);
	return pixel;
}

// FUNCTION: GAMEMD 0x00634470
bool PlanningNodeClass::Hit_Test(int x, int y)
{
	return Lead_Box_Rect().Is_Point_Within(Point2D(x, y));
}

// FUNCTION: GAMEMD 0x00634510
Rect __fastcall Planning_Centered_Rect(Point2D center, int size)
{
	int offset = -(size / 2);
	Point2D corner;
	corner = center;
	corner.X += offset;
	corner.Y += offset;
	Rect rect(corner.X, corner.Y, size, size);
	return rect;
}

// FUNCTION: GAMEMD 0x00634550
bool PlanningNodeClass::Lead_At(Coord coord)
{
	Coord c;
	c = Lead_Coord();
	return c == coord;
}

// FUNCTION: GAMEMD 0x006345A0
Rect PlanningNodeClass::Lead_Rect(void)
{
	Point2D pixel;
	pixel = Lead_Pixel();
	return Planning_Centered_Rect(pixel, 8);
}

// FUNCTION: GAMEMD 0x00634630
bool PlanningNodeClass::Is_Past_Start(void)
{
	if (PlanningMembers.Count() == 0) return false;
	PlanningTokenClass * token = PlanningMembers[0]->Owner->Get_Planning_Token();
	int index = token->PlanningNodes.ID(this);
	int start = token->StepsToClosedLoop;
	return start != -1 && index >= start;
}

// FUNCTION: GAMEMD 0x00634680
void PlanningNodeClass::Promote_Events(void)
{
	int count = PlanningMembers.Count();
	for (int i = 0; i < count; i++) {
		EventClass * packet = PlanningMembers[i]->Packet;
		if (packet->Data.MegaMission.Mission == MISSION_MOVE) packet->Data.MegaMission.Mission = MISSION_ATTACK_MOVE;
	}
}

// FUNCTION: GAMEMD 0x006346B0
PlanningMemberClass * PlanningNodeClass::Get_Member(TechnoClass * techno)
{
	int index = Find_Member(techno);
	if (index == -1) {
		return NULL;
	}
	return PlanningMembers[index];
}

// FUNCTION: GAMEMD 0x00634700
int PlanningNodeClass::Branch_Count(void)
{
	return PlanningBranches.Count();
}

// FUNCTION: GAMEMD 0x00634710
int PlanningNodeClass::Has_Loop(void)
{
	return LoopBranch.Count > 0;
}

// FUNCTION: GAMEMD 0x00634720
int PlanningNodeClass::Is_Loop_Alone(void)
{
	if (LoopBranch.Count > 0 && LoopBranchIndex == -1) return 1;
	return 0;
}

// FUNCTION: GAMEMD 0x00634740
TechnoClass * PlanningNodeClass::Owner_At_Branch(int branch)
{
	int count = PlanningMembers.Count();
	for (int i = 0; i < count; i++) {
		PlanningMemberClass * m = PlanningMembers[i];
		if (m->Branch == branch) return m->Owner;
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x00634770
TechnoClass * PlanningNodeClass::Active_Owner(void)
{
	int count = PlanningMembers.Count();
	for (int i = 0; i < count; i++) {
		PlanningMemberClass * m = PlanningMembers[i];
		if (m->Active) return m->Owner;
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x006347A0
PlanningBranchClass * PlanningNodeClass::Get_Branch(int index)
{
	return PlanningBranches[index];
}

// FUNCTION: GAMEMD 0x006347B0
PlanningBranchClass * PlanningNodeClass::Branch_Of(TechnoClass * techno)
{
	PlanningMemberClass * member = Get_Member(techno);
	int branch = member->Branch;
	PlanningBranchClass * result = NULL;
	if (branch != -1) result = PlanningBranches[branch];
	return result;
}

// FUNCTION: GAMEMD 0x00634800
EventClass * PlanningNodeClass::Loop_Event(void)
{
	return &LoopBranch.Event;
}

// FUNCTION: GAMEMD 0x00634810
Coord PlanningNodeClass::Branch_Coord(int index)
{
	Coord coord = Get_Branch(index)->Get_Coord();
	return coord;
}

// FUNCTION: GAMEMD 0x00634850
Coord PlanningNodeClass::Loop_Coord(void)
{
	Coord coord = LoopBranch.Get_Coord();
	return coord;
}

// FUNCTION: GAMEMD 0x00634880
Point2D PlanningNodeClass::Branch_Pixel(int index)
{
	return PlanningBranches[index]->Get_Pixel();
}

// FUNCTION: GAMEMD 0x006348F0
Point2D PlanningNodeClass::Loop_Pixel(void)
{
	return LoopBranch.Get_Pixel();
}

// FUNCTION: GAMEMD 0x00634950
void PlanningNodeClass::Set_Queued(void)
{
	Queued = true;
}

// FUNCTION: GAMEMD 0x00634960
bool PlanningNodeClass::Get_Queued(void)
{
	return Queued;
}

// FUNCTION: GAMEMD 0x00634970
void PlanningNodeClass::Rebuild(void)
{
	Clear();
	int count = PlanningMembers.Count();
	for (int i = 0; i < count; i++) {
		Assign_Branch(PlanningMembers[i]);
	}
	Update_Active();
	Queued = false;
}

// FUNCTION: GAMEMD 0x006349B0
void PlanningNodeClass::Update_Active(void)
{
	int count = PlanningMembers.Count();
	for (int i = 0; i < count; i++) {
		PlanningMemberClass * member = PlanningMembers[i];
		TechnoClass * owner = member->Owner;
		if (Is_Loop_Start(owner)) {
			member->Active = true;
			if (LoopBranch.Inc_Count() == 1) {
				LoopBranch.Set_Event(owner->Get_Planning_Token()->Last_Node()->Get_Event_For(owner));
			}
		}
	}
	LoopBranchIndex = -1;
	if (LoopBranch.Get_Count() != 0) {
		EventClass self = LoopBranch.Get_Event();
		int branches = PlanningBranches.Count();
		int b = 0;
		if (branches > 0) {
			do {
				EventClass other = PlanningBranches[b]->Get_Event();
				Coord a = Planning_Event_Coord(self);
				Coord c = Planning_Event_Coord(other);
				if (a == c) {
					LoopBranchIndex = b;
					return;
				}
				b++;
			} while (b < branches);
		}
	}
}

extern void __cdecl DebugString(char const * format, ...);

// FUNCTION: GAMEMD 0x00634B20
void __fastcall Planning_Dump_Node(PlanningNodeClass * node)
{
	int branch_count = node->PlanningBranches.Count();
	for (int branch_index = 0; branch_index < branch_count; ++branch_index) {
		PlanningBranchClass * branch = node->PlanningBranches[branch_index];
		int count = branch->Get_Count();
		EventClass event = branch->Get_Event();
		Coord origin = Planning_Event_Coord(event);
		DebugString("Branch [%d];  Member count[%d];  Origin event location[%d, %d, %d]\n",
			branch_index, count, origin.X, origin.Y, origin.Z);
		int member_count = node->PlanningMembers.Count();
		for (int member_index = 0; member_index < member_count; ++member_index) {
			PlanningMemberClass * member = node->PlanningMembers[member_index];
			if (member->Get_Branch() == branch_index) {
				TechnoClass * owner = member->Get_Owner();
				char const * name = owner->Class_Of()->IniName;
				Cell cell = owner->Get_Cell();
				DebugString("  Member [%s];  Cell location[%d, %d]\n", name, cell.X, cell.Y);
			}
		}
	}
	int count = node->LoopBranch.Get_Count();
	if (count > 0) {
		EventClass event = node->LoopBranch.Get_Event();
		Coord origin = Planning_Event_Coord(event);
		DebugString("Loop Branch [%d];  Member count[%d];  Origin event location[%d, %d, %d]\n",
			node->LoopBranchIndex, count, origin.X, origin.Y, origin.Z);
		int member_count = node->PlanningMembers.Count();
		for (int member_index = 0; member_index < member_count; ++member_index) {
			PlanningMemberClass * member = node->PlanningMembers[member_index];
			if (member->Get_Active()) {
				TechnoClass * owner = member->Get_Owner();
				char const * name = owner->Class_Of()->IniName;
				Cell cell = owner->Get_Cell();
				DebugString("  Member [%s];  Cell location[%d, %d]\n", name, cell.X, cell.Y);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00634CC0
int PlanningNodeClass::Find_Branch(TechnoClass * techno)
{
	PlanningNodeClass * prev = Prev_Node(techno);
	if (prev == techno->Get_Planning_Token()->Last_Node()) return -1;
	EventClass event = prev->Get_Event_For(techno);
	int count = PlanningBranches.Count();
	if (count == 0) return -1;
	Coord origin = Planning_Event_Coord(event);
	for (int i = 0; i < count; i++) {
		PlanningBranchClass * branch = PlanningBranches[i];
		if (branch->Get_Count()) {
			EventClass other = branch->Get_Event();
			Coord c = Planning_Event_Coord(other);
			if (origin == c) return i;
		}
	}
	return -1;
}

static inline void Find_Loop_Branch(PlanningNodeClass * node)
{
	node->LoopBranchIndex = -1;
	if (node->LoopBranch.Get_Count()) {
		EventClass self = node->LoopBranch.Get_Event();
		int branches = node->PlanningBranches.Count();
		for (int b = 0; b < branches; b++) {
			EventClass other = node->PlanningBranches[b]->Get_Event();
			Coord a = Planning_Event_Coord(self);
			Coord c = Planning_Event_Coord(other);
			if (a == c) {
				node->LoopBranchIndex = b;
				return;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00634E10
int PlanningNodeClass::Assign_Branch(PlanningMemberClass * member)
{
	TechnoClass * owner = member->Get_Owner();
	int index = Find_Branch(owner);
	if (index == -1) {
		PlanningNodeClass * previous = Prev_Node(owner);
		PlanningNodeClass * last = owner->Get_Planning_Token()->Last_Node();
		if (previous == last) {
			member->Set_Branch(-1);
			return -1;
		}
		EventClass event = previous->Get_Event_For(owner);
		PlanningBranchClass * branch = new PlanningBranchClass;
		branch->Set_Event(event);
		branch->Inc_Count();
		PlanningBranches.Add(branch);
		int count = PlanningBranches.Count() - 1;
		if (Is_Loop_Alone()) {
			Find_Loop_Branch(this);
		}
		Reset_Colors(false);
		member->Set_Branch(count);
		return count;
	} else {
		PlanningBranchClass * branch = PlanningBranches[index];
		branch->Set_Color(-1);
		Reset_Colors(false);
		branch->Inc_Count();
		member->Set_Branch(index);
		return index;
	}
}

// FUNCTION: GAMEMD 0x00635060
void PlanningNodeClass::Detach(PlanningMemberClass * member)
{
	if (member->Get_Active()) {
		Deactivate(member);
	}
	if (member->Get_Branch() != -1) {
		PlanningBranchClass * branch = PlanningBranches[member->Get_Branch()];
		branch->Set_Color(-1);
		Reset_Colors(false);
		if (branch->Dec_Count() == 0) {
			Planning_Queue_Node(this);
		}
	}
	member->Set_Branch(-1);
}

// FUNCTION: GAMEMD 0x00635120
void PlanningNodeClass::Clear(void)
{
	int branches = PlanningBranches.Count();
	for (int i = 0; i < branches; i++) {
		delete PlanningBranches[i];
	}
	PlanningBranches.Clear();
	int members = PlanningMembers.Count();
	for (int j = 0; j < members; j++) {
		PlanningMemberClass * member = PlanningMembers[j];
		member->Set_Branch(-1);
		member->Set_Active(false);
	}
	LoopBranch.Clear_Count();
	LoopBranchIndex = -1;
}

// FUNCTION: GAMEMD 0x006351A0
bool PlanningNodeClass::Is_Loop_Start(TechnoClass * techno)
{
	PlanningTokenClass * token = techno->Get_Planning_Token();
	return token->PlanningNodes.ID(this) == token->StepsToClosedLoop;
}

// FUNCTION: GAMEMD 0x006351E0
void PlanningNodeClass::Deactivate(PlanningMemberClass * member)
{
	member->Set_Active(false);
	if (LoopBranch.Dec_Count() == 0) {
		LoopBranchIndex = -1;
	}
}

// FUNCTION: GAMEMD 0x00635210
void PlanningNodeClass::Locate_Loop_Branch(void)
{
	Find_Loop_Branch(this);
}

// FUNCTION: GAMEMD 0x006352D0
void PlanningNodeClass::Select_All(void)
{
	int count = PlanningMembers.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * owner = PlanningMembers[i]->Owner;
		if (!owner->IsSelected) {
			owner->Select();
		}
	}
}

// FUNCTION: GAMEMD 0x00635310
void PlanningNodeClass::Unselect_All(void)
{
	int count = PlanningMembers.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * owner = PlanningMembers[i]->Owner;
		if (owner->IsSelected) {
			owner->Unselect();
		}
	}
}

void __fastcall Planning_Add_To_Drawn(PlanningNodeClass * node);

// FUNCTION: GAMEMD 0x00635350
void PlanningNodeClass::Draw_Lead_Box(int color)
{
	Rect clip = Get_Title_Screen_Area();
	Rect const & rect = Lead_Rect();
	CompositeSurface->Draw_Rect(clip, rect, color);
	if (clip.Is_Overlapping(rect)) {
		Planning_Add_To_Drawn(this);
	}
}

// FUNCTION: GAMEMD 0x00635490
void PlanningNodeClass::Fill_Lead_Box(int color)
{
	Rect rect;
	Rect clip = Get_Title_Screen_Area();
	rect = Lead_Rect();
	Shrink_Rect(rect);
	CompositeSurface->Fill_Rect(clip, rect, color);
}

// FUNCTION: GAMEMD 0x00635560
void PlanningNodeClass::Frame_Lead_Box(int color)
{
	Rect clip = Get_Title_Screen_Area();
	Rect rect = Lead_Box_Rect();
	for (int i = 0; i < 3; i++) {
		CompositeSurface->Draw_Rect(clip, rect, color);
		Shrink_Rect(rect);
	}
}

// FUNCTION: GAMEMD 0x00635680
void PlanningNodeClass::Frame_Lead_Box_Outer(int color)
{
	Rect clip = Get_Title_Screen_Area();
	Rect rect = Lead_Box_Rect2();
	for (int i = 0; i < 3; i++) {
		CompositeSurface->Draw_Rect(clip, rect, color);
		Shrink_Rect(rect);
	}
}

// FUNCTION: GAMEMD 0x006357D0
void __fastcall Planning_Inflate(Rect * rect, int amount)
{
	int twice = amount * 2;
	if (twice < 0 && (twice >= rect->Width || twice >= rect->Height)) {
		rect->X = 0;
		rect->Y = 0;
		rect->Width = 0;
		rect->Height = 0;
		return;
	}
	rect->X -= amount;
	rect->Y -= amount;
	rect->Width += twice;
	rect->Height += twice;
}

extern RGBClass WhiteColor;

int __fastcall Planning_Adjusted_Pixel(RGBClass const & color, RGBClass const & other, int ratio);

enum WaypointTint { WAYPOINT_NORMAL, WAYPOINT_BRIGHT };

static inline int Unit_Path_Tint(TechnoClass * techno, WaypointTint tint)
{
	int slot = Planning_House(techno);
	RGBClass color = Houses[slot]->RemapColorRGB;
	if (tint == WAYPOINT_NORMAL) {
		return Planning_Adjusted_Pixel(color, BlackColor, 80);
	}
	return Planning_Adjusted_Pixel(color, WhiteColor, 100);
}

// FUNCTION: GAMEMD 0x00635830
int PlanningNodeClass::Node_Color(void)
{
	int result = Color;
	if (result == -1) {
		TechnoClass * owner = PlanningMembers[0]->Owner;
		result = Unit_Path_Tint(owner, WAYPOINT_NORMAL);
		Color = result;
		int count = PlanningBranches.Count();
		for (int i = 0; i < count; i++) {
			if (PlanningBranches[i]->Get_Color() == result)
				return result;
		}
		if (count == 0) {
			PlanningTokenClass * token = owner->Get_Planning_Token();
			bool past = token->Reached(token->Node_Index(this));
			if (past) {
				Color = Unit_Path_Tint(owner, WAYPOINT_BRIGHT);
			}
		} else {
			Color = Unit_Path_Tint(owner, WAYPOINT_BRIGHT);
		}
		result = Color;
	}
	return result;
}

// FUNCTION: GAMEMD 0x00635A40
int PlanningNodeClass::Branch_Color(int index)
{
	PlanningBranchClass * branch = PlanningBranches[index];
	if (branch->Color != -1) return branch->Color;
	TechnoClass * last_owner = NULL;
	int count = PlanningMembers.Count();
	for (int i = 0; i < count; ++i) {
		PlanningMemberClass * member = PlanningMembers[i];
		if (member->Branch == index) {
			TechnoClass * owner = member->Owner;
			PlanningTokenClass * token = owner->Get_Planning_Token();
			if (!token->Reached(token->Node_Index(this))) {
				int slot = Planning_House(owner);
				return branch->Color = Planning_Adjusted_Pixel(Houses[slot]->RemapColorRGB, BlackColor, 0x50);
			}
			last_owner = owner;
		}
	}
	if (last_owner == NULL) return -1;
	int slot = Planning_House(last_owner);
	return branch->Color = Planning_Adjusted_Pixel(Houses[slot]->RemapColorRGB, WhiteColor, 0x64);
}

// FUNCTION: GAMEMD 0x00635C10
int PlanningNodeClass::Loop_Color(void)
{
	if (LoopBranch.Color != -1) return LoopBranch.Color;
	TechnoClass * last_owner = NULL;
	int count = PlanningMembers.Count();
	for (int i = 0; i < count; ++i) {
		PlanningMemberClass * member = PlanningMembers[i];
		if (member->Active) {
			TechnoClass * owner = member->Owner;
			PlanningTokenClass * token = owner->Get_Planning_Token();
			if (!token->Is_Loop_New()) {
				int slot = Planning_House(owner);
				return LoopBranch.Color = Planning_Adjusted_Pixel(Houses[slot]->RemapColorRGB, BlackColor, 0x50);
			}
			last_owner = owner;
		}
	}
	if (last_owner == NULL) return -1;
	int slot = Planning_House(last_owner);
	return LoopBranch.Color = Planning_Adjusted_Pixel(Houses[slot]->RemapColorRGB, WhiteColor, 0x64);
}

// FUNCTION: GAMEMD 0x00635DB0
void PlanningNodeClass::Reset_Colors(bool all)
{
	Color = -1;
	if (all) {
		int count = PlanningBranches.Count();
		int i = 0;
		if (count > 0) do {
			PlanningBranches[i]->Set_Color(-1);
			i++;
		} while (i < count);
		LoopBranch.Set_Color(-1);
	}
}

// FUNCTION: GAMEMD 0x00635DF0
Rect PlanningNodeClass::Lead_Box_Rect(void)
{
	Rect rect = Lead_Rect();
	Planning_Inflate(&rect, 4);
	return rect;
}

// FUNCTION: GAMEMD 0x00635E90
Rect PlanningNodeClass::Lead_Box_Rect2(void)
{
	Rect rect = Lead_Box_Rect();
	Planning_Inflate(&rect, 4);
	return rect;
}

// FUNCTION: GAMEMD 0x00635F20
PlanningTokenClass::PlanningTokenClass(TechnoClass * owner) : EventPending(false), FirstNewIndex(-1), ClosedLoopNodeCount(-1), StepsToClosedLoop(-1), LoopIsNew(false), HasLooped(false)
{
	OwnerUnit = owner;
}

// FUNCTION: GAMEMD 0x00635F80
PlanningTokenClass::~PlanningTokenClass()
{
	if (OwnerUnit) {
		OwnerUnit->Set_Planning_Token(NULL);
	}
	Planning_Unlist_Token(this);
	Cancel_Owner();
}

// FUNCTION: GAMEMD 0x00636110
TechnoClass * PlanningTokenClass::Get_Owner(void)
{
	return OwnerUnit;
}

// FUNCTION: GAMEMD 0x00636120
void PlanningTokenClass::Cancel_Owner(void)
{
	int count = PlanningNodes.Count();
	bool none = (count == 0);
	for (int i = 0; i < count; i++) {
		PlanningNodeClass * node = PlanningNodes[i];
		node->Remove_Member(Get_Owner());
	}
	if (!none) {
		Planning_Unlist_Techno(OwnerUnit);
	}
	PlanningNodes.Clear();
	FirstNewIndex = -1;
	ClosedLoopNodeCount = -1;
	StepsToClosedLoop = -1;
	LoopIsNew = false;
	HasLooped = false;
}

// FUNCTION: GAMEMD 0x00636310
void PlanningTokenClass::Destroy(void)
{
	Cancel_Owner();
	OwnerUnit = NULL;
	delete this;
}

// FUNCTION: GAMEMD 0x00636520
void PlanningTokenClass::Set_Event_Pending(void)
{
	EventPending = true;
}

// FUNCTION: GAMEMD 0x00636530
void PlanningTokenClass::Clear_Event_Pending(void)
{
	EventPending = false;
}

// FUNCTION: GAMEMD 0x00636540
bool PlanningTokenClass::Is_Event_Pending(void)
{
	return EventPending;
}

// FUNCTION: GAMEMD 0x00636550
bool PlanningTokenClass::Owner_Is_Mission(void)
{
	return OwnerUnit->CurrentMission == MISSION_WAIT || OwnerUnit->MissionQueue == MISSION_WAIT;
}

// FUNCTION: GAMEMD 0x00636570
bool PlanningTokenClass::Has_Started(void)
{
	return PlanningNodes.Count() > 0 && (FirstNewIndex == -1 || FirstNewIndex > 0);
}

// FUNCTION: GAMEMD 0x00636590
EventClass PlanningTokenClass::Pop_Front(void)
{
	PlanningNodeClass * node = PlanningNodes[0];
	EventClass packet = Event_At(0);
	Popped = packet;
	PlanningNodes.Delete_Index(0);
	if (Loop_Start_Zero()) {
		HasLooped = true;
		PlanningNodes.Add(node);
		Planning_Queue_Node(node);
	} else {
		node->Remove_Member(OwnerUnit);
		if (Loop_Start_Positive()) {
			Dec_Loop_Start();
		}
	}
	FirstNewIndex = max(-1, FirstNewIndex - 1);
	if (Node_Count() == 0) {
		Planning_Unlist_Techno(Get_Owner());
	}
	return packet;
}

// FUNCTION: GAMEMD 0x006367B0
void PlanningTokenClass::Share_Range(TechnoClass * techno, int start, int count)
{
	if (techno->Get_Planning_Token()) {
		for (int i = start; i < count + start; i++) {
			PlanningNodeClass * node = PlanningNodes[i];
			EventClass event = node->Get_Event_For(OwnerUnit);
			event.Data.Target.Whom = TargetClass(techno);
			node->Add_Member(techno, &event);
		}
	}
}

// FUNCTION: GAMEMD 0x00636980
void PlanningTokenClass::Share_From(TechnoClass * techno, int start)
{
	int count = PlanningNodes.Count() - start;
	Share_Range(techno, start, count);
}

// FUNCTION: GAMEMD 0x00636B50
void PlanningTokenClass::Remove_Node_At(int index)
{
	if (PlanningNodes.Count() == 1) {
		FirstNewIndex = -1;
	} else if (FirstNewIndex > 0 && index < FirstNewIndex) {
		FirstNewIndex--;
	}
	if (StepsToClosedLoop >= 0) {
		if (index < StepsToClosedLoop) {
			StepsToClosedLoop--;
		} else {
			ClosedLoopNodeCount--;
			if (ClosedLoopNodeCount < 3) {
				StepsToClosedLoop = -1;
				ClosedLoopNodeCount = 0;
			}
		}
	}
	PlanningNodeClass * node = PlanningNodes[index];
	node->Remove_Member(OwnerUnit);
	PlanningNodes.Delete_Index(index);
}


// FUNCTION: GAMEMD 0x00636CE0
void PlanningTokenClass::Reset_Node_Colors(void)
{
	if (LoopIsNew) {
		PlanningNodeClass * node = Loop_Node();
		if (node != NULL) node->Reset_Colors(true);
		LoopIsNew = false;
	}
	int start = FirstNewIndex == -1 ? 0 : FirstNewIndex;
	int count = PlanningNodes.Count();
	for (int index = start; index < count; index++) {
		PlanningNodeClass * node = PlanningNodes[index];
		if (node != NULL) node->Reset_Colors(true);
	}
	FirstNewIndex = -1;
}


// FUNCTION: GAMEMD 0x00636D90
int PlanningTokenClass::Get_First_New_Index(void)
{
	return FirstNewIndex;
}

// FUNCTION: GAMEMD 0x00636DA0
bool PlanningTokenClass::Reached(int index)
{
	if (FirstNewIndex == -1) return false;
	return index >= FirstNewIndex;
}

// FUNCTION: GAMEMD 0x00636DC0
int PlanningTokenClass::Node_Count(void)
{
	return PlanningNodes.Count();
}

// FUNCTION: GAMEMD 0x00636DD0
int PlanningTokenClass::Current_Or_Count(void)
{
	if (FirstNewIndex == -1) return PlanningNodes.Count();
	return FirstNewIndex;
}

// FUNCTION: GAMEMD 0x00636DE0
int PlanningTokenClass::Remaining(void)
{
	if (FirstNewIndex == -1) return 0;
	return PlanningNodes.Count() - FirstNewIndex;
}

// FUNCTION: GAMEMD 0x00636E00
void PlanningTokenClass::Add_Node(PlanningNodeClass * node)
{
	PlanningNodes.Add(node);
	if (FirstNewIndex == -1) {
		FirstNewIndex = PlanningNodes.Count() - 1;
	}
}

// FUNCTION: GAMEMD 0x00636E60
PlanningNodeClass * PlanningTokenClass::Node_At(int index)
{
	int count = PlanningNodes.Count();
	if (count == 0) return NULL;
	if (index >= count) {
		int start = StepsToClosedLoop;
		if (Loop_Start_Valid()) {
			index = (index - start) % ClosedLoopNodeCount + start;
		} else {
			return NULL;
		}
	}
	if (index < 0 || index >= count) return NULL;
	return PlanningNodes[index];
}

// FUNCTION: GAMEMD 0x00636EB0
PlanningNodeClass * PlanningTokenClass::Last_Node(void)
{
	int index = PlanningNodes.Count() - 1;
	if (index < 0) return NULL;
	return PlanningNodes[index];
}

// FUNCTION: GAMEMD 0x00636EC0
bool PlanningTokenClass::Has_Node(PlanningNodeClass * node)
{
	return PlanningNodes.ID(node) != -1;
}

// FUNCTION: GAMEMD 0x00636EE0
int PlanningTokenClass::Node_Index(PlanningNodeClass * node)
{
	return PlanningNodes.ID(node);
}

// FUNCTION: GAMEMD 0x00636F00
EventClass PlanningTokenClass::Event_At(int index)
{
	PlanningNodeClass * node = PlanningNodes[index];
	TechnoClass * owner = OwnerUnit;
	return *node->Get_Member(owner)->Get_Packet();
}

// FUNCTION: GAMEMD 0x00636F60
EventClass PlanningTokenClass::Last_Popped(void)
{
	return Popped;
}

// FUNCTION: GAMEMD 0x00636F80
PlanningNodeClass * PlanningTokenClass::Loop_Node(void)
{
	if (StepsToClosedLoop == -1) return NULL;
	return PlanningNodes[StepsToClosedLoop];
}

// FUNCTION: GAMEMD 0x00636FA0
void PlanningTokenClass::Set_Loop(int count, int start)
{
	ClosedLoopNodeCount = count;
	StepsToClosedLoop = start;
	LoopIsNew = true;
}

// FUNCTION: GAMEMD 0x00636FC0
int PlanningTokenClass::Get_Loop_Count(void)
{
	return ClosedLoopNodeCount;
}

// FUNCTION: GAMEMD 0x00636FD0
int PlanningTokenClass::Get_Loop_Start(void)
{
	return StepsToClosedLoop;
}

// FUNCTION: GAMEMD 0x00636FE0
bool PlanningTokenClass::Loop_Start_Valid(void)
{
	return StepsToClosedLoop > 0 || StepsToClosedLoop == 0;
}

// FUNCTION: GAMEMD 0x00637000
bool PlanningTokenClass::Loop_Start_Positive(void)
{
	return StepsToClosedLoop > 0;
}

// FUNCTION: GAMEMD 0x00637010
bool PlanningTokenClass::Loop_Start_Zero(void)
{
	return StepsToClosedLoop == 0;
}

// FUNCTION: GAMEMD 0x00637020
bool PlanningTokenClass::Is_Loop_New(void)
{
	return LoopIsNew;
}

// FUNCTION: GAMEMD 0x00637030
bool PlanningTokenClass::Has_Looped(void)
{
	return HasLooped;
}

// FUNCTION: GAMEMD 0x00637040
void PlanningTokenClass::Dec_Loop_Start(void)
{
	StepsToClosedLoop--;
	StepsToClosedLoop = (StepsToClosedLoop <= 0) ? 0 : StepsToClosedLoop;
}

bool PlanningMouseIsDown;

// FUNCTION: GAMEMD 0x00637060
void __fastcall Planning_Set_Sink(INoticeSink * sink)
{
	PlanningNoticeListener = sink;
}

// FUNCTION: GAMEMD 0x00637070
void __fastcall Planning_Reset(void)
{
	PlanningNodeClass::PlanningModeActive = false;
	PlanningClearingTokens = false;
	PlanningHoverNode = NULL;
	PlanningSelectedNode = NULL;
	PlanningHighlightedNode = NULL;
	PlanningMouseDown = Point2D(0, 0);
	PlanningMouseIsDown = false;
}

void __fastcall Planning_Reset_State(void);

// FUNCTION: GAMEMD 0x006370A0
void __fastcall Planning_Shutdown(void)
{
	Planning_Reset_State();
}

bool PlanningSelectingMembers = false;
int PlanningHintDisplayCounts[5];
bool PlanningSelectionHandled;
bool PlanningLoopSelectionHandled;
int PlanningRejectedHoverAddress;
bool PlanningRefusalMessageShown;
void __fastcall Unselect_All_Objects(Tactical * tactical);
int PlanningPendingRefusal;

static inline void Reset_Planning_Command_Flags(void)
{
	PlanningSelectionHandled = false;
	PlanningLoopSelectionHandled = false;
}

// Why the last order in planning mode was refused.
#define PLANNING_REFUSAL_NONE			-1
#define PLANNING_REFUSAL_TERMINATING	0
#define PLANNING_REFUSAL_CONTINUAL		1
#define PLANNING_REFUSAL_NODE_MAXIMUM	2

#define MAX_PLANNING_NODES	16

// FUNCTION: GAMEMD 0x006370B0
void __fastcall Planning_Reset_State(void)
{
	int count = PlanningTokenClass::Tokens.Count();
	PlanningClearingTokens = true;
	PlanningNodeClass::PlanningModeActive = false;
	PlanningSelectingMembers = false;
	for (int i = 0; i < count; i++) {
		PlanningTokenClass * token = PlanningTokenClass::Tokens[i];
		delete token;
	}
	memset(PlanningPerHouseCounts, 0, sizeof(PlanningPerHouseCounts));
	PlanningTokenClass::Technos.Clear();
	PlanningTokenClass::Tokens.Clear();
	PlanningNodeClass::PlanNodeArray.Clear();
	PlanningNodeClass::DrawnNodeArray.Clear();
	PlanningHoverNode = NULL;
	Reset_Planning_Command_Flags();
	PlanningRejectedHoverAddress = 0;
	PlanningRefusalMessageShown = false;
	PlanningClearingTokens = false;
	PlanningPendingRefusal = PLANNING_REFUSAL_NONE;
	memset(PlanningHintDisplayCounts, 0, sizeof(PlanningHintDisplayCounts));
}

void __fastcall Planning_Hover(void);
void __fastcall Planning_Process_Queue(void);
void __fastcall Planning_Refuse_Command(int kind);

// FUNCTION: GAMEMD 0x00637270
void __fastcall Planning_Update(void)
{
	Planning_Hover();
	if (PlanningHighlightedNode && CurrentObject.Count() > 0) {
		PlanningHighlightedNode = NULL;
	}
	int count = PlanningTokenClass::Tokens.Count();
	for (int i = 0; i < count; ++i) {
		PlanningTokenClass * token = PlanningTokenClass::Tokens[i];
		TechnoClass * owner = token->OwnerUnit;
		for (int j = token->PlanningNodes.Count() - 1; j >= 0; --j) {
			EventClass event = token->Event_At(j);
			bool remove = true;
			if (event.Type == EventClass::MEGAMISSION) {
				if (event.Data.MegaMission.Target.Is_Valid()) {
					remove = event.Data.MegaMission.Target.As_Abstract() == NULL;
				} else if (event.Data.MegaMission.Destination.Is_Valid()) {
					remove = event.Data.MegaMission.Destination.As_Abstract() == NULL;
				}
			}
			if (!remove) {
				continue;
			}
			PlanningNodeClass * node = token->Node_At(j);
			PlanningNodeClass * next = node->Next_Node(owner);
			Planning_Queue_Node(next);
			token->Remove_Node_At(j);
		}
	}
	Planning_Process_Queue();
	int refusal = PlanningPendingRefusal;
	if (refusal != PLANNING_REFUSAL_NONE) {
		Planning_Refuse_Command(refusal);
		PlanningPendingRefusal = PLANNING_REFUSAL_NONE;
	}
	Reset_Planning_Command_Flags();
	PlanningRefusalMessageShown = false;
}

// FUNCTION: GAMEMD 0x00637550
void __fastcall Planning_Free_Nodes(void)
{
	for (int i = PlanningTokenClass::OwnedEventVector.Count() - 1; i >= 0; i--) {
		EventClass * event = PlanningTokenClass::OwnedEventVector[i];
		Schedule_Event_Next_Frame(event);
		PlanningTokenClass::OwnedEventVector.Delete_Index(i);
		delete event;
	}
}

// FUNCTION: GAMEMD 0x006375B0
void __fastcall Planning_Store_Event(EventClass const & source)
{
	EventClass * event = new EventClass;
	*event = source;
	if (event->Type == EventClass::MEGAMISSION) {
		event->Data.MegaMission.IsPlanningEvent = PLANNING_EVENT_REPLAY;
	}
	PlanningTokenClass::OwnedEventVector.Add(event);
}

// FUNCTION: GAMEMD 0x00637640
void PlanningNodeClass::Planning_Unlist_Node(PlanningNodeClass * node)
{
	NodeRebuildQueue.Delete(node);
	PlanNodeArray.Delete(node);
	DrawnNodeArray.Delete(node);
	if (PlanningHoverNode == node) {
		PlanningHoverNode = NULL;
	}
	if (PlanningSelectedNode == node) {
		PlanningSelectedNode = NULL;
	}
	if (PlanningHighlightedNode == node) {
		PlanningHighlightedNode = NULL;
	}
}

// FUNCTION: GAMEMD 0x00637750
void __fastcall Planning_Unlist_Token(PlanningTokenClass * token)
{
	if (!PlanningClearingTokens) {
		PlanningTokenClass::Tokens.Delete(token);
	}
}

// FUNCTION: GAMEMD 0x006377B0
void __fastcall Planning_Unlist_Techno(TechnoClass * techno)
{
	int slot = Planning_House(techno);
	Planning_Uncount(slot);
	PlanningTokenClass::Technos.Delete(techno);
}

// FUNCTION: GAMEMD 0x00637840
void __fastcall Planning_Select_Members(TechnoClass * techno)
{
	if (!PlanningSelectingMembers) {
		PlanningSelectingMembers = true;
		if (PlanningNodeClass::PlanningModeActive) {
			PlanningTokenClass * token = techno->Get_Planning_Token();
			if (token) {
				PlanningNodeClass * node = token->Last_Node();
				if (node) {
					int count = node->PlanningMembers.Count();
					for (int i = 0; i < count; i++) {
						TechnoClass * owner = node->PlanningMembers[i]->Owner;
						if (!owner->IsSelected) {
							owner->Select();
						}
					}
				}
			}
		}
		PlanningSelectingMembers = false;
	}
}

// FUNCTION: GAMEMD 0x006378B0
void __fastcall Planning_Queue_Node(PlanningNodeClass * node)
{
	if (node && !node->Get_Queued()) {
		node->Set_Queued();
		PlanningNodeClass::NodeRebuildQueue.Add(node);
	}
}


bool __fastcall Add_Outgoing_Event(EventClass event);

// FUNCTION: GAMEMD 0x00637920
void __fastcall Planning_Process_Queue(void)
{
	int count = PlanningNodeClass::NodeRebuildQueue.Count();
	for (int i = 0; i < count; i++) {
		PlanningNodeClass * node = PlanningNodeClass::NodeRebuildQueue[i];
		node->Rebuild();
	}
	PlanningNodeClass::NodeRebuildQueue.Clear();
}

// FUNCTION: GAMEMD 0x006379C0
void __fastcall Planning_Begin(void)
{
	if (!PlanningNodeClass::PlanningModeActive) {
		PlanningNodeClass::PlanningModeActive = true;
		VocClass::PlayGlobal(Rule->StartPlanningModeSound, 1.0f, AUDIO_PAN_CENTER);
		if (PlanningNoticeListener) {
			PlanningNoticeListener->Handle_Notification(NOTICE_PLANNING_BEGIN, 0);
		}
	}
}

// FUNCTION: GAMEMD 0x00637A10
void __fastcall Planning_End(void)
{
	if (PlanningNodeClass::PlanningModeActive) {
		EventClass event(PlayerPtr->HeapID, EventClass::PLAN_COMMIT);
		Add_Outgoing_Event(event);
		PlanningHoverNode = NULL;
		PlanningSelectedNode = NULL;
		PlanningHighlightedNode = NULL;
		PlanningNodeClass::PlanningModeActive = false;
		VocClass::PlayGlobal(Rule->EndPlanningModeSound, 1.0f, AUDIO_PAN_CENTER);
		if (PlanningNoticeListener) {
			PlanningNoticeListener->Handle_Notification(NOTICE_PLANNING_END, 0);
		}
	}
}

// FUNCTION: GAMEMD 0x00637AA0
bool __fastcall Planning_Active(void)
{
	return PlanningNodeClass::PlanningModeActive;
}

bool __fastcall Planning_Mission_Allows(TechnoClass * techno);

// FUNCTION: GAMEMD 0x00637AB0
void __fastcall Commit_Plans(int house)
{
	int count = Technos.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = Technos[i];
		if (house == Planning_House(techno)) {
			PlanningTokenClass * token = techno->Get_Planning_Token();
			if (token != NULL) {
				bool started = token->Has_Started();
				token->Reset_Node_Colors();
				bool permitted = Planning_Mission_Allows(techno);
				if (!started && permitted) {
					techno->TryNextPlanningTokenNode();
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00637D00
void __fastcall Planning_Send_Delete_Event(PlanningNodeClass * node)
{
	EventClass event = *node->PlanningMembers[0]->Packet;
	xTargetClass * target;
	if (event.Data.MegaMission.Target.Is_Valid()) {
		target = &event.Data.MegaMission.Target;
	} else if (event.Data.MegaMission.Follow.Is_Valid()) {
		target = &event.Data.MegaMission.Follow;
	} else if (event.Data.MegaMission.Destination.Is_Valid()) {
		target = &event.Data.MegaMission.Destination;
	} else {
		return;
	}
	AbstractClass * object = target->As_Abstract();
	if (object) {
		EventClass remove(PlayerPtr->HeapID, EventClass::PLAN_NODE_DELETE, TargetClass(object));
		Add_Outgoing_Event(remove);
	}
}

// FUNCTION: GAMEMD 0x00637DB0
bool __fastcall Planning_Allows_Event_Type(int type)
{
	if (PlanningNodeClass::PlanningModeActive && type == ACTION_SELF) {
		return false;
	}
	return true;
}

// FUNCTION: GAMEMD 0x00637DD0
void __fastcall Planning_Send_Event(EventClass event)
{
	if (event.Type == EventClass::MEGAMISSION) {
		event.Data.MegaMission.IsPlanningEvent = PLANNING_EVENT_ADD;
		Add_Outgoing_Event(event);
	}
}

bool __fastcall Planning_Add_Order(TechnoClass * techno, EventClass * event);
PlanningNodeClass * __fastcall Planning_Find_Node(int house, Coord coord, int id);
void __fastcall Planning_Path_Add(TechnoClass * techno, PlanningNodeClass * node);
void __fastcall Planning_Remove_Node(PlanningNodeClass * node);
void __fastcall Planning_Set_Highlighted_Node(PlanningNodeClass * node);
int __fastcall Planning_Order_Kind(TechnoClass * techno, EventClass const & event);
void __fastcall Planning_Refuse_Order(EventClass const & event);
void __fastcall Planning_Refuse(char const * name);
PlanningTokenClass * __fastcall Planning_New_Token(TechnoClass * techno);
int __fastcall Planning_Event_Result(PlanningTokenClass * token, EventClass const & event);
void __fastcall Planning_Set_Pending_Refusal(int value);
void __fastcall Planning_Raise_Count(int slot);
void __fastcall Planning_Copy_Members(PlanningNodeClass * node, PlanningNodeClass * last, EventClass event);

// FUNCTION: GAMEMD 0x00637E00
void __fastcall Planning_Execute(EventClass * event)
{
	if (event->Type == EventClass::PLAN_COMMIT) {
		Commit_Plans(event->ID);
	} else if (event->Type == EventClass::PLAN_CONNECT) {
		TechnoClass * techno = event->Data.NavCom.Whom.As_Techno();
		if (techno) {
			AbstractClass * object = event->Data.NavCom.Where.As_Abstract();
			if (object) {
				Coord coord = object->As_Coord();
				PlanningNodeClass * node = Planning_Find_Node(event->ID, coord, -1);
				if (node) {
					Planning_Path_Add(techno, node);
				}
			}
		}
	} else if (event->Type == EventClass::PLAN_NODE_DELETE) {
		AbstractClass * object = event->Data.Target.Whom.As_Abstract();
		if (object) {
			Coord coord = object->As_Coord();
			int house = event->ID;
			PlanningNodeClass * node = Planning_Find_Node(house, coord, -1);
			if (node) {
				TechnoClass * owner = node->Member_Owner(0);
				int index = node->Index_In(owner);
				PlanningTokenClass * token = owner->Get_Planning_Token();
				PlanningNodeClass * next = token->Node_At(index + 1);
				Planning_Remove_Node(node);
				if (next && house == PlayerPtr->HeapID) {
					Planning_Set_Highlighted_Node(next);
				}
			}
		}
	} else {
		TechnoClass * techno = event->Data.Target.Whom.As_Techno();
		Planning_Add_Order(techno, event);
	}
}

// FUNCTION: GAMEMD 0x00638120
bool __fastcall Planning_Add_Order(TechnoClass * techno, EventClass * event)
{
	if (techno == NULL) return false;
	bool mine = event->ID == PlayerPtr->HeapID;
	Coord where = Planning_Event_Coord(*event);
	if (where == Coord(-1, -1, -1)) return false;
	PlanningNodeClass * node = Planning_Find_Node(event->ID, where, event->Frame);
	if (node && node->Has_Member(techno)) return true;
	int status = Planning_Order_Kind(techno, *event);
	if (status != PLANNING_ORDER_ACCEPTED) {
		if (mine) {
			if (status == PLANNING_ORDER_REFUSED) {
				Planning_Refuse_Order(*event);
			} else if (status == PLANNING_ORDER_AFTER_TERMINATING) {
				Planning_Refuse("MSG:PostTerminatingCommand");
			} else if (status == PLANNING_ORDER_AFTER_CONTINUAL) {
				Planning_Refuse("MSG:PostContinualCommand");
			}
		}
		return false;
	}
	PlanningTokenClass * token = techno->Get_Planning_Token();
	if (!token) {
		token = Planning_New_Token(techno);
	}
	if (mine) {
		int refusal = Planning_Event_Result(token, *event);
		if (refusal != PLANNING_REFUSAL_NONE) {
			Planning_Set_Pending_Refusal(refusal);
		}
	}
	if (token->Loop_Start_Valid()) {
		if (mine) {
			Planning_Refuse("MSG:PostLoop");
		}
		return false;
	}
	int count = token->Node_Count();
	if (count == 0) {
		PlanningTokenClass::Technos.Add(techno);
		Planning_Raise_Count(event->ID);
	} else if (count == MAX_PLANNING_NODES) {
		if (mine) {
			Planning_Refuse("MSG:NodeMaximum");
		}
		return false;
	}
	if (!node) {
		node = new PlanningNodeClass(event->Frame);
		PlanningNodeClass::PlanNodeArray.Add(node);
	}
	PlanningNodeClass * last = token->Last_Node();
	if (last) {
		Planning_Copy_Members(node, last, *event);
	} else {
		node->Add_Member(techno, event);
	}
	if (mine) {
		VocClass::PlayGlobal(Rule->AddPlanningModeCommandSound, 1.0f, AUDIO_PAN_CENTER);
	}
	return true;
}

// FUNCTION: GAMEMD 0x006385C0
bool TechnoClass::TryNextPlanningTokenNode(void)
{
	PlanningTokenClass * token = Get_Planning_Token();
	if (token && token->PlanningNodes.Count() > 0 && (token->FirstNewIndex == -1 || token->FirstNewIndex > 0) && !token->EventPending) {
		QueueMission(MISSION_WAIT, true);
		EventClass popped = token->Pop_Front();
		Planning_Store_Event(popped);
		token->Set_Event_Pending();
		return true;
	}
	return false;
}

void __fastcall Planning_Cancel_Token(TechnoClass * techno);

// FUNCTION: GAMEMD 0x006386E0
void __fastcall Planning_Clear_Techno(TechnoClass * techno, EventClass * event)
{
	if (techno != NULL) {
		PlanningTokenClass * token = techno->Get_Planning_Token();
		if (token != NULL) {
			int flag = event != NULL ? event->Data.MegaMission.IsPlanningEvent : PLANNING_EVENT_NONE;
			if (flag == PLANNING_EVENT_NONE && token->Node_Count() > 0) {
				Planning_Cancel_Token(techno);
			}
			token->Clear_Event_Pending();
		}
	}
}

// FUNCTION: GAMEMD 0x00638840
void __fastcall Planning_Cancel_Token(TechnoClass * techno)
{
	PlanningTokenClass * token = techno->Get_Planning_Token();
	if (token != NULL) {
		token->Cancel_Owner();
	}
}

// FUNCTION: GAMEMD 0x00638A20
void __fastcall Planning_Add_To_Drawn(PlanningNodeClass * node)
{
	PlanningNodeClass::DrawnNodeArray.Add(node);
}

// FUNCTION: GAMEMD 0x00638A80
PlanningTokenClass * __fastcall Planning_New_Token(TechnoClass * techno)
{
	PlanningTokenClass * token = new PlanningTokenClass(techno);
	PlanningTokenClass::Tokens.Add(token);
	techno->Set_Planning_Token(token);
	return token;
}

// FUNCTION: GAMEMD 0x00638B50
bool __fastcall Planning_Stop_Type(char type)
{
	return type == EventClass::DEPLOY || type == EventClass::IDLE || type == EventClass::SCATTER;
}

#include "cell.h"
#include "dbgprint.h"

// FUNCTION: GAMEMD 0x00638B70
bool __fastcall Planning_Order_Stays_Put(TechnoClass * techno, int mission, TargetClass target)
{
	if (mission == MISSION_GUARD_AREA) {
		if (!target.Is_Valid()) {
			return true;
		}
		if (techno) {
			Cell here = techno->Get_Cell();
			Cell there = techno->Get_Cell();
			CellClass * cell = target.As_Cell();
			if (cell) {
				there = cell->CellID;
			} else {
				TechnoClass * other = target.As_Techno();
				if (other) {
					there = other->Get_Cell();
				}
			}
			if (here.X == there.X && here.Y == there.Y) {
				return true;
			}
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00638C20
bool __fastcall Planning_Terminal_Mission(int mission)
{
	return mission == MISSION_ENTER || mission == MISSION_CAPTURE || mission == MISSION_EATEN;
}

// FUNCTION: GAMEMD 0x00638C40
bool __fastcall Planning_Cell_Mission(int mission, xTargetClass target)
{
	if (mission == MISSION_ATTACK || mission == MISSION_GUARD_AREA) {
		if ((RTTIType)target == RTTI_CELL) {
			return true;
		}
		if (mission == MISSION_GUARD_AREA && (RTTIType)target == RTTI_NONE) {
			return true;
		}
	}
	return false;
}

static inline bool Mission_Fits(int mission, xTargetClass target)
{
	if (mission == MISSION_ATTACK || mission == MISSION_GUARD_AREA) {
		bool fits = (RTTIType)target == RTTI_CELL || (mission == MISSION_GUARD_AREA && (RTTIType)target == RTTI_NONE);
		if (fits) {
			return true;
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00638C70
bool __fastcall Planning_Mission_Allows(TechnoClass * techno)
{
	if (techno) {
		int mission = techno->Get_Mission();
		if (mission == MISSION_GUARD) {
			return true;
		}
		return Mission_Fits(mission, TargetClass(techno->TarCom));
	}
	return false;
}

static inline TargetClass Planning_Target(xTargetClass const & packed)
{
	TargetClass target;
	static_cast<xTargetClass &>(target) = packed;
	return target;
}

// FUNCTION: GAMEMD 0x00638CE0
int __fastcall Planning_Order_Kind(TechnoClass * techno, EventClass const & event)
{
	if (Planning_Stop_Type(event.Type)) {
		return PLANNING_ORDER_REFUSED;
	}
	int mission = event.Data.MegaMission.Mission;
	xTargetClass const & target = event.Data.MegaMission.Target;
	if (Planning_Order_Stays_Put(techno, mission, Planning_Target(target))) {
		return PLANNING_ORDER_REFUSED;
	}
	PlanningTokenClass * token = techno->Get_Planning_Token();
	if (token == NULL) {
		return PLANNING_ORDER_ACCEPTED;
	}
	int count = token->Node_Count();
	if (count > 0) {
		EventClass const & previous = token->Event_At(count - 1);
		int last = previous.Data.MegaMission.Mission;
		if (Planning_Terminal_Mission(last)) {
			return PLANNING_ORDER_AFTER_TERMINATING;
		}
		if (Mission_Fits(last, Planning_Target(previous.Data.MegaMission.Target))) {
			return PLANNING_ORDER_AFTER_CONTINUAL;
		}
	}
	return PLANNING_ORDER_ACCEPTED;
}

// FUNCTION: GAMEMD 0x00638DC0
void __fastcall Planning_Add_To_Nodes(PlanningNodeClass * node)
{
	PlanningNodeClass::PlanNodeArray.Add(node);
}

// FUNCTION: GAMEMD 0x00638E20
void __fastcall Planning_Clear_Drawn(void)
{
	PlanningNodeClass::DrawnNodeArray.Clear();
}

extern bool PlanningMouseIsDown;
extern int PlanningRejectedHoverAddress;
extern bool PlanningRefusalMessageShown;
int __fastcall Planning_Selection_Node_State(PlanningNodeClass * node);
void __fastcall Planning_Dump_Node(PlanningNodeClass * node);

static inline PlanningNodeClass * Find_Node_At(DynamicVectorClass<PlanningNodeClass *> const & nodes, Point2D const & point)
{
	int count = nodes.Count();
	for (int i = 0; i < count; ++i) {
		PlanningNodeClass * node = nodes[i];
		if (node->Hit_Test(point.X, point.Y)) return node;
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x00638E60
void __fastcall Planning_Hover(void)
{
	if (!PlanningMouseIsDown) {
		int x = MouseCursor->Get_Mouse_X();
		int y = MouseCursor->Get_Mouse_Y();
		PlanningNodeClass * node = Find_Node_At(PlanningNodeClass::DrawnNodeArray, Point2D(x, y));
		if (node != PlanningHoverNode) {
			PlanningRejectedHoverAddress = 0;
			if (node) {
				if (node->PlanningMembers[0]->Owner->House == PlayerPtr
					&& (PlanningSelectedNode == NULL || PlanningSelectedNode == node)
					&& Planning_Selection_Node_State(node) == -1) {
				} else {
					PlanningRejectedHoverAddress = (int)node;
					node = NULL;
				}
			}
			PlanningHoverNode = node;
			if (node) {
				Planning_Dump_Node(node);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00638F90
PlanningNodeClass * __fastcall Planning_Node_At(Point2D point)
{
	return Hover_Node_At(point);
}







bool __fastcall Planning_Same_Last_Node(PlanningTokenClass * a, PlanningTokenClass * b);
void __fastcall Show_Command_Message(wchar_t const * text, int timeout);
void __fastcall Planning_Refuse(char const * name);

// FUNCTION: GAMEMD 0x00639040
bool __fastcall Is_Planning_Selection_Valid(void)
{
	if (!PlanningNodeClass::PlanningModeActive) {
		return true;
	}
	int count = CurrentObject.Count();
	if (count == 0) {
		return true;
	}
	int i;
	for (i = 0; i < count; i++) {
		ObjectClass * object = CurrentObject[i];
		if (object->Is_Techno()) {
			PlanningTokenClass * first = ((TechnoClass *)object)->Get_Planning_Token();
			for (i = 0; i < count; i++) {
				ObjectClass * other = CurrentObject[i];
				PlanningTokenClass * t = NULL;
				bool same = false;
				if (other->Is_Techno()) {
					t = ((TechnoClass *)other)->Get_Planning_Token();
					same = Planning_Same_Last_Node(first, t);
				}
				if (!same) {
					Planning_Refuse("MSG:PlanningModeHeteroSel");
					return false;
				}
			}
			return true;
		}
	}
	return false;
}

int __fastcall Planning_Count(int slot);
AbstractClass * __fastcall First_Target_Object(EventClass * event);

#define MAX_PLANNING_UNITS	128

// FUNCTION: GAMEMD 0x00639130
bool __fastcall Planning_Can_Add(void)
{
	if (PlanningNodeClass::PlanningModeActive) {
		int used = Planning_Count(PlayerPtr->HeapID);
		int count = CurrentObject.Count();
		int fresh = 0;
		for (int i = 0; i < count; i++) {
			ObjectClass * object = CurrentObject[i];
			if (object->Is_Techno()) {
				PlanningTokenClass * token = ((TechnoClass *)object)->Get_Planning_Token();
				if (!token) {
					fresh++;
				} else if (token->PlanningNodes.Count() == 0) {
					fresh++;
				}
			}
		}
		if (used + fresh > MAX_PLANNING_UNITS) {
			if (!PlanningRefusalMessageShown) {
				PlanningRefusalMessageShown = true;
				wchar_t const * text = StringTable::LoadString("MSG:PlannerMaximum", NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
				Show_Command_Message(text, 0x1e0);
				VocClass::PlayGlobal(Rule->ScoldSound, 1.0f, AUDIO_PAN_CENTER);
			}
			return false;
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x00639210
PlanningNodeClass * __fastcall Planning_Find_Node(int house, Coord coord, int id)
{
	int count = PlanningNodeClass::PlanNodeArray.Count();
	for (int i = 0; i < count; i++) {
		PlanningNodeClass * node = PlanningNodeClass::PlanNodeArray[i];
		if (node->Lead_At(coord)) {
			if (id == -1 || id == node->Get_Id()) {
				int owner = Planning_House(node->Member_Owner(0));
				if (house == HOUSE_NONE || house == owner) {
					return node;
				}
			}
		}
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x006392D0
PlanningNodeClass * __fastcall Planning_Pick_Node(Point2D point)
{
	return Find_Node_At(PlanningNodeClass::PlanNodeArray, point);
}

// FUNCTION: GAMEMD 0x006393A0
PlanningNodeClass * __fastcall Planning_Pick_Drawn(Point2D point)
{
	return Find_Node_At(PlanningNodeClass::DrawnNodeArray, point);
}

// FUNCTION: GAMEMD 0x00639470
PlanningNodeClass * __fastcall Planning_Find_Drawn(Coord coord)
{
	int count = PlanningNodeClass::DrawnNodeArray.Count();
	int i = 0;
	if (count > 0) {
		do {
			PlanningNodeClass * node = PlanningNodeClass::DrawnNodeArray[i];
			Coord at = Planning_Event_Coord(*node->PlanningMembers[0]->Packet);
			if (at.X == coord.X && at.Y == coord.Y && at.Z == coord.Z) {
				return node;
			}
			i++;
		} while (i < count);
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x006394E0
void __fastcall Planning_Send_Pair(AbstractClass * source, PlanningNodeClass * node)
{
	EventClass event = node->Get_Event(0);
	AbstractClass * object = First_Target_Object(&event);
	if (object) {
		EventClass connect(PlayerPtr->HeapID, EventClass::PLAN_CONNECT, TargetClass(source), TargetClass(object));
		Add_Outgoing_Event(connect);
	}
}

void __fastcall Planning_Path_Append(TechnoClass * techno, PlanningNodeClass * node);
extern bool PlanningSelectionHandled;
static void __fastcall Planning_Close_Loop(TechnoClass * techno, PlanningNodeClass * node);
void __fastcall Planning_Convert_Loop_Moves(TechnoClass * techno);

// FUNCTION: GAMEMD 0x006395B0
void __fastcall Planning_Path_Add(TechnoClass * techno, PlanningNodeClass * node)
{
	PlanningTokenClass * token = techno->Get_Planning_Token();
	if (!token)
		token = Planning_New_Token(techno);
	if (token->Has_Node(node)) {
		Planning_Close_Loop(techno, node);
	} else {
		Planning_Path_Append(techno, node);
	}
}

// FUNCTION: GAMEMD 0x00639740
static void __fastcall Planning_Close_Loop(TechnoClass * techno, PlanningNodeClass * node)
{
	PlanningTokenClass * token = techno->Get_Planning_Token();
	int index = token->Node_Index(node);
	token = techno->Get_Planning_Token();
	token->Set_Loop(token->Node_Count() - index, index);
	if (!PlanningLoopSelectionHandled) {
		if (techno->House->Is_Player_Control()) {
			PlanningLoopSelectionHandled = true;
			PlanningNodeClass * last = token->Last_Node();
			int count = last->Get_Count();
			for (int i = 0; i < count; i++) {
				TechnoClass * owner = last->Member_Owner(i);
				if (owner->IsSelected) {
					owner->Unselect();
				}
			}
		}
		Planning_Convert_Loop_Moves(techno);
	}
	node->Update_Active();
}


// FUNCTION: GAMEMD 0x00639800
void __fastcall Planning_Path_Append(TechnoClass * techno, PlanningNodeClass * node)
{
	TechnoClass * owner = node->Member_Owner(0);
	PlanningTokenClass * initial = owner->Get_Planning_Token();
	int from = initial->Node_Index(node);
	PlanningTokenClass * source = owner->Get_Planning_Token();
	source->Share_From(techno, from);

	int start = -1;
	int loop_count = -1;
	PlanningNodeClass * update = NULL;
	PlanningTokenClass * target = techno->Get_Planning_Token();
	if (source->Loop_Start_Valid()) {
		int const source_loop_count = source->Get_Loop_Count();
		int step = source->Get_Loop_Start();
		if (source->Loop_Start_Positive() && from < step) {
			PlanningNodeClass * loop = source->Node_At(step);
			start = target->Node_Index(loop);
			update = loop;
		} else {
			source->Share_Range(techno, step, from - step);
			start = target->Node_Index(node);
			update = node;
		}
		loop_count = source_loop_count;
	}
	target->Set_Loop(loop_count, start);
	if (update) {
		update->Update_Active();
	}

	if (!PlanningSelectionHandled && techno->House->Is_Player_Control()) {
		PlanningSelectionHandled = true;
		PlanningNodeClass * last = target->Last_Node();
		if (!update) {
			last->Select_All();
		} else {
			last->Unselect_All();
		}
	}
}

// FUNCTION: GAMEMD 0x00639A50
void __fastcall Planning_Copy_Members(PlanningNodeClass * node, PlanningNodeClass * last, EventClass event)
{
	int count = last->PlanningMembers.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * owner = last->Member_Owner(i);
		event.Data.Target.Whom = TargetClass(owner);
		node->Add_Member(owner, &event);
	}
}

// FUNCTION: GAMEMD 0x00639BC0
void __fastcall Planning_Remove_Node(PlanningNodeClass * node)
{
	if (node) {
		PlanningNodeClass * next = node->Next_Node(node->Member_Owner(0));
		for (int i = node->PlanningMembers.Count() - 1; i >= 0; i--) {
			TechnoClass * owner = node->Member_Owner(i);
			PlanningTokenClass * token = owner->Get_Planning_Token();
			token->Remove_Node_At(token->Node_Index(node));
		}
		if (next && next != node) {
			next->Rebuild();
		}
	}
}

// FUNCTION: GAMEMD 0x00639CB0
void __fastcall Planning_Convert_Loop_Moves(TechnoClass * techno)
{
	PlanningTokenClass * token = techno->Get_Planning_Token();
	int count = token->Node_Count();
	int start = token->Get_Loop_Start();
	PlanningNodeClass * first = token->Node_At(0);
	int members = first->Get_Count();
	bool attack_move = false;
	for (int i = 0; i < members; ++i) {
		TechnoClass * owner = first->Member_Owner(i);
		if (owner->CanAttackOnTheMove()) {
			attack_move = true;
			break;
		}
	}
	if (attack_move) {
		for (int j = start; j < count; ++j) token->Node_At(j)->Promote_Events();
	}
}

enum PlanningSelectionType {
	PLANNING_SELECTION_VALID = -1,
	PLANNING_SELECTION_AIRCRAFT,
	PLANNING_SELECTION_BUILDINGS,
	PLANNING_SELECTION_UNKNOWNS
};

// FUNCTION: GAMEMD 0x00639DA0
int Planning_Selection_Kind(void)
{
	int type = PLANNING_SELECTION_VALID;
	int count = CurrentObject.Count();
	for (int i = 0; i < count; i++) {
		ObjectClass * object = CurrentObject[i];
		if (!object->Is_Techno()) {
			type = PLANNING_SELECTION_UNKNOWNS;
			break;
		}
		if (!((TechnoClass *)object)->CanUseWaypoint()) {
			if (object != NULL && object->Fetch_RTTI() == RTTI_AIRCRAFT) {
				type = PLANNING_SELECTION_AIRCRAFT;
			} else if (object != NULL && object->Fetch_RTTI() == RTTI_BUILDING) {
				type = PLANNING_SELECTION_BUILDINGS;
			} else {
				type = PLANNING_SELECTION_UNKNOWNS;
			}
			break;
		}
	}
	return(type);
}

// FUNCTION: GAMEMD 0x00639E30
bool __fastcall Planning_Same_Last_Node(PlanningTokenClass * a, PlanningTokenClass * b)
{
	if (!a && !b) {
		return true;
	}
	int countA = 0;
	if (a) {
		countA = a->PlanningNodes.Count();
	}
	int countB = 0;
	if (b) {
		countB = b->PlanningNodes.Count();
	}
	if (countA == 0 && countB == 0) {
		return true;
	}
	if (countA == 0 || countB == 0) {
		return false;
	}
	PlanningNodeClass * nodeA = a->Node_At(countA - 1);
	PlanningNodeClass * nodeB = b->Node_At(countB - 1);
	TechnoClass * ownerA = a->OwnerUnit;
	TechnoClass * ownerB = b->OwnerUnit;
	if (nodeA->Find_Member(ownerB) == -1) {
		return false;
	}
	if (nodeB->Find_Member(ownerA) == -1) {
		return false;
	}
	return true;
}

void __fastcall Planning_Message(char const * name);

// FUNCTION: GAMEMD 0x00639F60
void __fastcall Planning_Raise_Count(int slot)
{
	if (slot >= 0 && slot < ARRAY_SIZE(PlanningPerHouseCounts)) {
		PlanningPerHouseCounts[slot] = PlanningPerHouseCounts[slot] + 1;
	}
}

// FUNCTION: GAMEMD 0x00639F80
void __fastcall Planning_Uncount(int slot)
{
	if (slot >= 0 && slot < ARRAY_SIZE(PlanningPerHouseCounts)) {
		int value = PlanningPerHouseCounts[slot] - 1;
		if (value < 0) {
			PlanningPerHouseCounts[slot] = 0;
		} else {
			PlanningPerHouseCounts[slot] = value;
		}
	}
}

// FUNCTION: GAMEMD 0x00639FB0
int __fastcall Planning_Count(int slot)
{
	bool valid = slot >= 0 && slot < ARRAY_SIZE(PlanningPerHouseCounts);
	int value = 0;
	if (valid) {
		value = PlanningPerHouseCounts[slot];
	}
	return value;
}

// FUNCTION: GAMEMD 0x00639FD0
void __fastcall Planning_Refuse_Event(EventClass * event)
{
	if (event->Type == EventClass::DEPLOY) {
		if (!PlanningRefusalMessageShown) {
			PlanningRefusalMessageShown = true;
			wchar_t const * text = StringTable::LoadString("MSG:PlanningModeNoDeploy", NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
			Show_Command_Message(text, 0x1e0);
			VocClass::PlayGlobal(Rule->ScoldSound, 1.0f, AUDIO_PAN_CENTER);
		}
	} else if (event->Type == EventClass::IDLE) {
		if (!PlanningRefusalMessageShown) {
			PlanningRefusalMessageShown = true;
			wchar_t const * text = StringTable::LoadString("MSG:PlanningModeNoStop", NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
			Show_Command_Message(text, 0x1e0);
			VocClass::PlayGlobal(Rule->ScoldSound, 1.0f, AUDIO_PAN_CENTER);
		}
	} else if (event->Type == EventClass::SCATTER) {
		if (!PlanningRefusalMessageShown) {
			PlanningRefusalMessageShown = true;
			wchar_t const * text = StringTable::LoadString("MSG:PlanningModeNoScatter", NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
			Show_Command_Message(text, 0x1e0);
			VocClass::PlayGlobal(Rule->ScoldSound, 1.0f, AUDIO_PAN_CENTER);
		}
	}
	VocClass::PlayGlobal(Rule->ScoldSound, 1.0f, AUDIO_PAN_CENTER);
}

// FUNCTION: GAMEMD 0x0063A0D0
void __fastcall Planning_Refuse_No_Guard_Area(void)
{
	Planning_Refuse("MSG:PlanningModeNoGuardArea");
}

// FUNCTION: GAMEMD 0x0063A120
void __fastcall Planning_Intro(bool button, bool intro)
{
	int slot = intro ? (button == false) : 2;
	int limit = button ? PlanningHintDisplayCounts[slot] + 1 : 1;
	if (PlanningHintDisplayCounts[slot] < limit) {
		if (intro) {
			if (button) {
				Planning_Message("MSG:PlanningModeIntro1Button");
			} else {
				Planning_Message("MSG:PlanningModeIntro1Key");
			}
		} else {
			Planning_Message("MSG:PlanningModeIntro3");
		}
		PlanningHintDisplayCounts[slot]++;
	}
}

#define PLANNING_HELP_LOOP		3
#define PLANNING_HELP_DELETE	4

// FUNCTION: GAMEMD 0x0063A1B0
void __fastcall Planning_Help(int slot)
{
	if (PlanningHintDisplayCounts[slot] < 1) {
		if (slot == PLANNING_HELP_LOOP) {
			wchar_t const * text = StringTable::LoadString("MSG:PlanningModeLoopHelp", NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
			Show_Command_Message(text, 0x1e0);
		} else if (slot == PLANNING_HELP_DELETE) {
			wchar_t const * text = StringTable::LoadString("MSG:PlanningModeDeleteHelp", NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
			Show_Command_Message(text, 0x1e0);
		}
		PlanningHintDisplayCounts[slot]++;
	}
}

// FUNCTION: GAMEMD 0x0063A210
void __fastcall Planning_Message(char const * name)
{
	wchar_t const * text = StringTable::LoadString(name, NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
	Show_Command_Message(text, 0x1e0);
}

// FUNCTION: GAMEMD 0x0063A230
void __fastcall Planning_Refuse(char const * name)
{
	if (!PlanningRefusalMessageShown) {
		PlanningRefusalMessageShown = true;
		Planning_Message(name);
		VocClass::PlayGlobal(Rule->ScoldSound, 1.0f, AUDIO_PAN_CENTER);
	}
}

// FUNCTION: GAMEMD 0x0063A280
void __fastcall Planning_Refuse_Order(EventClass const & event)
{
	if (event.Type == EventClass::DEPLOY) {
		Planning_Refuse("MSG:PlanningModeNoDeploy");
	} else if (event.Type == EventClass::IDLE) {
		Planning_Refuse("MSG:PlanningModeNoStop");
	} else if (event.Type == EventClass::SCATTER) {
		Planning_Refuse("MSG:PlanningModeNoScatter");
	}
}

// FUNCTION: GAMEMD 0x0063A360
void __fastcall Planning_Refuse_Selection(int kind)
{
	if (kind == PLANNING_SELECTION_AIRCRAFT) {
		Planning_Refuse("MSG:PlanningModeNoAircraft");
	} else if (kind == PLANNING_SELECTION_BUILDINGS) {
		Planning_Refuse("MSG:PlanningModeNoBuildings");
	} else if (kind == PLANNING_SELECTION_UNKNOWNS) {
		Planning_Refuse("MSG:PlanningModeNoUnknowns");
	}
}

// FUNCTION: GAMEMD 0x0063A440
int __fastcall Planning_Event_Result(PlanningTokenClass * token, EventClass const & event)
{
	int mission = event.Data.MegaMission.Mission;
	xTargetClass const & target = event.Data.MegaMission.Target;
	if (Planning_Terminal_Mission(mission)) {
		return PLANNING_REFUSAL_TERMINATING;
	}
	if (Planning_Cell_Mission(mission, target)) {
		return PLANNING_REFUSAL_TERMINATING;
	}
	if (token->Node_Count() == MAX_PLANNING_NODES - 1) {
		return PLANNING_REFUSAL_NODE_MAXIMUM;
	}
	return PLANNING_REFUSAL_NONE;
}

// FUNCTION: GAMEMD 0x0063A4A0
void __fastcall Planning_Set_Pending_Refusal(int value)
{
	PlanningPendingRefusal = value;
}

// FUNCTION: GAMEMD 0x0063A4B0
void __fastcall Planning_Refuse_Command(int kind)
{
	Unselect_All_Objects(TacticalMap);
	if (kind == PLANNING_REFUSAL_TERMINATING) {
		Planning_Refuse("MSG:PostTerminatingCommand");
	} else if (kind == PLANNING_REFUSAL_CONTINUAL) {
		Planning_Refuse("MSG:PostContinualCommand");
	} else if (kind == PLANNING_REFUSAL_NODE_MAXIMUM) {
		Planning_Refuse("MSG:NodeMaximum");
	}
}

// FUNCTION: GAMEMD 0x0063A5A0
bool __fastcall Planning_Left_Press(Point2D xy)
{
	if (!Planning_Active()) return false;

	PlanningNodeClass * selected = Planning_Get_Selected_Node();
	PlanningNodeClass * hit = Hover_Node_At(xy);
	if (hit && hit != selected) {
		Map.Set_Default_Mouse(MOUSE_NORMAL, true);
		Planning_Set_Selected_Node(hit);
	} else {
		PlanningNodeClass * node = Find_Node_At(PlanningNodeClass::PlanNodeArray, xy);
		if (node) {
			if (Planning_Selection_Node_State(node) != -1) {
				Planning_Refuse("MSG:PlanningModeInvalidNodeX");
				return true;
			}
		} else {
			int kind = Planning_Selection_Kind();
			if (kind != -1) {
				Planning_Refuse_Selection(kind);
				return true;
			}
		}
	}
	return selected || hit;
}

// FUNCTION: GAMEMD 0x0063A8E0
bool __stdcall Planning_Left_Up(Point2D point)
{
	if (!Planning_Active()) return false;

	PlanningNodeClass * selected = Planning_Get_Selected_Node();
	PlanningNodeClass * hit = Hover_Node_At(point);

	if (hit && hit == selected) {
		Map.Set_Default_Mouse(MOUSE_NORMAL, true);
		Planning_Connect_Selection();
	} else {
		PlanningNodeClass * node = Find_Node_At(PlanningNodeClass::PlanNodeArray, point);
		if (node && Planning_Selection_Node_State(node) != -1) return true;
		Planning_Set_Selected_Node(NULL);
	}
	return selected || hit;
}

// FUNCTION: GAMEMD 0x0063AAC0
void __stdcall Planning_Mouse_Down(Point2D xy)
{
	PlanningMouseIsDown = true;
	PlanningMouseDown = Point2D(-1, -1);
	if (PlanningNodeClass::PlanningModeActive && CurrentObject.Count() <= 0) {
		PlanningMouseDown = xy;
	}
}

// FUNCTION: GAMEMD 0x0063AB00
void __stdcall Planning_Mouse_Up(Point2D xy)
{
	PlanningMouseIsDown = false;
	if (PlanningNodeClass::PlanningModeActive && CurrentObject.Count() <= 0 && PlanningHighlightedNode != NULL
		&& abs(xy.X - PlanningMouseDown.X) <= 3 && abs(xy.Y - PlanningMouseDown.Y) <= 3) {
		PlanningHighlightedNode = NULL;
	}
}

// FUNCTION: GAMEMD 0x0063AB60
bool __stdcall Planning_Mouse_Move(int x, int y)
{
	if (!PlanningNodeClass::PlanningModeActive) {
		return false;
	}
	if (PlanningMouseIsDown) {
		return false;
	}
	PlanningNodeClass * sel = PlanningSelectedNode;
	PlanningNodeClass * hit = Planning_Node_At(Point2D(x, y));
	if (sel == NULL) {
		if (hit == NULL) {
			return false;
		}
		Map.Set_Default_Mouse(MOUSE_NORMAL, true);
	} else if (hit != sel) {
		Map.Set_Default_Mouse(MOUSE_NORMAL, false);
	} else {
		Map.Set_Default_Mouse(MOUSE_NORMAL, true);
	}
	return true;
}

// FUNCTION: GAMEMD 0x0063AC60
PlanningNodeClass * __fastcall Planning_Get_Highlighted_Node(void)
{
	return PlanningHighlightedNode;
}


// FUNCTION: GAMEMD 0x0063AC70
int __fastcall Planning_Selection_Node_State(PlanningNodeClass * node)
{
	int count = CurrentObject.Count();
	for (int i = 0; i < count; i++) {
		ObjectClass * object = CurrentObject[i];
		if (object && object->Is_Techno()) {
			TechnoClass * techno = (TechnoClass *)object;
			PlanningTokenClass * token = techno->Get_Planning_Token();
			if (token) {
				if (token->Loop_Start_Valid()) {
					return 1;
				}
				PlanningNodeClass * key = node;
				int index = token->PlanningNodes.ID(key);
				if (index == -1) {
					return 5;
				}
				int last = token->PlanningNodes.Count();
				if (index == last - 1) {
					return 2;
				}
				if (index == last - 2) {
					return 3;
				}
			}
		}
	}
	return -1;
}

// FUNCTION: GAMEMD 0x0063AD30
void __fastcall Planning_Set_Selected_Node(PlanningNodeClass * node)
{
	PlanningSelectedNode = node;
}

// FUNCTION: GAMEMD 0x0063AD40
PlanningNodeClass * __fastcall Planning_Get_Selected_Node(void)
{
	return PlanningSelectedNode;
}

static inline PlanningNodeClass * Hover_Node_At(Point2D point)
{
	PlanningNodeClass * hover = PlanningHoverNode;
	PlanningNodeClass * hit;
	if (!hover) {
		hit = NULL;
	} else {
		if (hover->Hit_Test(point.X, point.Y)) {
			hit = PlanningHoverNode;
		} else {
			hit = NULL;
		}
	}

	return hit;
}

// FUNCTION: GAMEMD 0x0063AD50
void __fastcall Planning_Connect_Selection(void)
{
	PlanningNodeClass * selected = Planning_Get_Selected_Node();
	Planning_Set_Selected_Node(NULL);
	int count = CurrentObject.Count();
	if (count > 0) {
		DynamicVectorClass<TechnoClass *> units;
		for (int i = 0; i < count; ++i) {
			ObjectClass * object = CurrentObject[i];
			if (object->Is_Techno()) {
				TechnoClass * techno = (TechnoClass *)object;
				PlanningTokenClass * token = techno->Get_Planning_Token();
				if (token) {
					PlanningNodeClass * last = token->Last_Node();
					if (!last) {
						units.Add(techno);
					} else {
						int members = last->Get_Count();
						for (int j = 0; j < members; ++j) {
							TechnoClass * owner = last->Member_Owner(j);
							if (units.ID(owner) == -1) units.Add(owner);
						}
					}
				} else {
					units.Add(techno);
				}
			}
		}
		int total = units.Count();
		for (int j = 0; j < total; ++j) {
			Planning_Send_Pair(units[j], selected);
		}
		if (total > 0) Planning_Help(PLANNING_HELP_LOOP);
	} else {
		PlanningHighlightedNode = selected;
		Planning_Help(PLANNING_HELP_DELETE);
	}
}

// FUNCTION: GAMEMD 0x0063B050
AbstractClass * __fastcall First_Target_Object(EventClass * event)
{
	AbstractClass * result = NULL;
	if (event->Data.MegaMission.Target.Is_Valid()) {
		result = event->Data.MegaMission.Target.As_Abstract();
	} else if (event->Data.MegaMission.Follow.Is_Valid()) {
		result = event->Data.MegaMission.Follow.As_Abstract();
	} else if (event->Data.MegaMission.Destination.Is_Valid()) {
		result = event->Data.MegaMission.Destination.As_Abstract();
	}
	return result;
}

// FUNCTION: GAMEMD 0x0063B080
void __fastcall Planning_Set_Highlighted_Node(PlanningNodeClass * node)
{
	PlanningHighlightedNode = node;
}

// FUNCTION: GAMEMD 0x0063B090
void __fastcall Planning_Clear_Highlighted_Node(void)
{
	PlanningHighlightedNode = NULL;
}

void __fastcall Planning_Draw_Techno(TechnoClass * techno);

// FUNCTION: GAMEMD 0x0063B0A0
void __fastcall Planning_Redraw(void)
{
	PlanningNodeClass::DrawnNodeArray.Clear();
	int nodes = PlanningNodeClass::PlanNodeArray.Count();
	for (int i = 0; i < nodes; i++) {
		PlanningNodeClass * node = PlanningNodeClass::PlanNodeArray[i];
		HouseClass * house = node->PlanningMembers[0]->Owner->House;
		if (house->Is_Ally(PlayerPtr)) {
			Planning_Draw_Node(node);
		}
	}
	int count = Technos.Count();
	for (int j = 0; j < count; j++) {
		TechnoClass * techno = Technos[j];
		HouseClass * house = techno->House;
		if (house->Is_Ally(PlayerPtr)) {
			Planning_Draw_Techno(techno);
		}
	}
}

void __fastcall Draw_Filled_Unit_Waypoints(TechnoClass * techno);

// FUNCTION: GAMEMD 0x0063B150
void __fastcall Planning_Draw_All(void)
{
	int nodes = PlanningNodeClass::PlanNodeArray.Count();
	for (int i = 0; i < nodes; i++) {
		PlanningNodeClass * node = PlanningNodeClass::PlanNodeArray[i];
		HouseClass * house = node->PlanningMembers[0]->Owner->House;
		if (house->Is_Ally(PlayerPtr)) {
			Planning_Draw_Filled_Node(node);
		}
	}
	for (int j = 0; j < nodes; j++) {
		PlanningNodeClass * node = PlanningNodeClass::PlanNodeArray[j];
		HouseClass * house = node->PlanningMembers[0]->Owner->House;
		if (house->Is_Ally(PlayerPtr)) {
			node->Fill_Lead_Box(node->Node_Color());
		}
	}
	int count = Technos.Count();
	for (int k = 0; k < count; k++) {
		TechnoClass * techno = Technos[k];
		HouseClass * house = techno->House;
		if (house->Is_Ally(PlayerPtr)) {
			Draw_Filled_Unit_Waypoints(techno);
		}
	}
}

// FUNCTION: GAMEMD 0x0063B2F0
void __fastcall Planning_Draw_Remembered(void)
{
	int color = DSurface::Build_Hicolor_Pixel(WhiteColor);
	if (PlanningHoverNode) PlanningHoverNode->Frame_Lead_Box(color);
	if (PlanningHighlightedNode) PlanningHighlightedNode->Frame_Lead_Box_Outer(color);
}

bool __fastcall Planning_Idle_Mover(TechnoClass * techno);
Coord __fastcall Planning_Event_Or_Object_Coord(EventClass const & event, TechnoClass * owner);
int __fastcall Planning_Techno_Color(TechnoClass * techno);
void __fastcall Planning_Fill_Dot(Point2D p, int color);
int __fastcall Planning_Mega_Frame(TechnoClass * techno);
int __fastcall Get_Event_Frame(EventClass const & event);
void __fastcall Planning_Draw_Line(Point2D from, Point2D to, int spread, int color, bool dashed);
void __fastcall Planning_Draw_Dashed_Thick_Line(Point2D from, Point2D to, int width, int color);
Point2D __fastcall Planning_Event_Pixel(EventClass const * event, TechnoClass * owner);
extern int Guard_Area_Mouse_Frame(void);
extern int Attack_Move_Mouse_Frame(void);

static inline bool Has_Planned_Nodes(PlanningTokenClass * token)
{
	int count;
	if (!token) count = 0;
	else count = token->Node_Count();
	return count > 0;
}

static inline bool Should_Draw_Active_Action(TechnoClass * techno, bool has_nodes)
{
	return techno->Get_Mission() != MISSION_GUARD && !Planning_Idle_Mover(techno)
		&& (has_nodes || techno->IsSelected);
}

static inline int Active_Waypoint_Frame(TechnoClass * techno, bool mega_mission, bool attack_move)
{
	int frame;
	if (mega_mission && !attack_move) frame = Planning_Mega_Frame(techno);
	else frame = techno->Get_Mission() == MISSION_GUARD_AREA ? Guard_Area_Mouse_Frame() : -1;
	return frame;
}

void __fastcall Planning_Draw_Dot(Point2D p, int color);
void __fastcall Planning_Draw_Midpoint(Point2D a, Point2D b, int color);
void __fastcall Planning_Draw_Thick_Line(Point2D p1, Point2D p2, int width, int color);

// FUNCTION: GAMEMD 0x0063B550
void __fastcall Planning_Draw_Techno(TechnoClass * techno)
{
	PlanningTokenClass * token = techno->Get_Planning_Token();
	Coord origin = techno->As_Coord();
	Point2D center = Planning_Coord_Pixel(origin);
	Point2D source;
	Point2D target;
	source.X = center.X;
	source.Y = center.Y;
	int color = Planning_Techno_Color(techno);
	bool has_nodes = Has_Planned_Nodes(token);
	bool draw_action = Should_Draw_Active_Action(techno, has_nodes);
	int width = 4;
	if (token && token->Owner_Is_Mission()) {
		EventClass packet(token->Popped);
		Coord coord = Planning_Event_Or_Object_Coord(packet, techno);
		target = Planning_Coord_Pixel(coord);
		Planning_Draw_Dot(center, color);
		Planning_Draw_Thick_Line(center, target, 3, color);
		int frame = Get_Event_Frame(packet);
		if (frame != -1) Planning_Draw_Midpoint(center, target, color);
		Planning_Draw_Dot(target, color);
		return;
	}

	if (draw_action) {
		bool mega_mission = techno->HaveMegaMission();
		bool attack_move = techno->HaveAttackMoveTarget();
		Coord coord = techno->GetAttackCoordinates();
		Point2D action = Planning_Coord_Pixel(coord);
		if (techno->IsInLimbo) {
			Planning_Draw_Dot(action, color);
			return;
		}
		Planning_Draw_Dot(center, color);
		Planning_Draw_Thick_Line(center, action, 3, color);
		int frame = Active_Waypoint_Frame(techno, mega_mission, attack_move);
		if (frame != -1) Planning_Draw_Midpoint(center, action, color);
		Planning_Draw_Dot(action, color);
		if (attack_move) {
			Coord attack_coord = techno->GetAttackMoveCoords();
			Point2D dest = Planning_Coord_Pixel(attack_coord);
			Planning_Draw_Thick_Line(action, dest, 3, color);
			frame = Planning_Mega_Frame(techno);
			if (frame != -1) Planning_Draw_Midpoint(action, dest, color);
			Planning_Draw_Dot(dest, color);
			return;
		}
		if (!has_nodes) return;
		source = action;
		width = 3;
	} else if (!has_nodes) {
		return;
	}

	PlanningNodeClass * node = token->Node_At(0);
	target = node->Lead_Pixel();
	PlanningBranchClass * branch = node->Branch_Of(techno);
	if (branch) target = Planning_Event_Pixel(&branch->Event, techno);
	Planning_Draw_Dot(source, color);
	Planning_Draw_Thick_Line(source, target, width, color);
	if (branch) Planning_Draw_Dot(target, color);
	int frame;
	{
		EventClass const event = node->Get_Event_For(techno);
		frame = Get_Event_Frame(event);
	}
	if (frame != -1) Planning_Draw_Midpoint(source, target, color);
}

// FUNCTION: GAMEMD 0x0063BE10
bool __fastcall Planning_Idle_Mover(TechnoClass * techno)
{
	if (techno->Get_Mission() == MISSION_GUARD_AREA) {
		if (techno->Is_Foot()) {
			FootClass * foot = (FootClass *)techno;
			if (foot->NavCom != NULL || foot->TarCom != NULL) {
				return false;
			}
		}
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x0063BE60
void __fastcall Draw_Filled_Unit_Waypoints(TechnoClass * techno)
{
	PlanningTokenClass * token = techno->Get_Planning_Token();
	Coord origin = techno->As_Coord();
	Point2D center = Planning_Coord_Pixel(origin);
	Point2D source;
	source.X = center.X;
	source.Y = center.Y;
	int color = Unit_Path_Tint(techno, WAYPOINT_NORMAL);
	int bright = Unit_Path_Tint(techno, WAYPOINT_BRIGHT);
	bool has_nodes = Has_Planned_Nodes(token);
	bool draw_action = Should_Draw_Active_Action(techno, has_nodes);
	int width = 4;
	int fill = Planning_Techno_Color(techno);
	if (token && token->Owner_Is_Mission()) {
		EventClass packet = token->Popped;
		Coord coord = Planning_Event_Or_Object_Coord(packet, techno);
		Point2D target = Planning_Coord_Pixel(coord);
		Planning_Fill_Dot(center, color);
		Planning_Draw_Dashed_Thick_Line(center, target, 3, color);
		int frame = Get_Event_Frame(packet);
		if (frame != -1) Planning_Draw_Midpoint_Shape(center, target, color, fill, frame);
		Planning_Fill_Dot(target, color);
		return;
	}

	if (draw_action) {
		bool mega_mission = techno->HaveMegaMission();
		bool attack_move = techno->HaveAttackMoveTarget();
		Coord coord = techno->GetAttackCoordinates();
		Point2D action = Planning_Coord_Pixel(coord);
		if (techno->IsInLimbo) {
			Planning_Fill_Dot(action, color);
			return;
		}
		Planning_Fill_Dot(center, color);
		Planning_Draw_Dashed_Thick_Line(center, action, 3, color);
		int frame = Active_Waypoint_Frame(techno, mega_mission, attack_move);
		if (frame != -1) Planning_Draw_Midpoint_Shape(center, action, color, fill, frame);
		Planning_Fill_Dot(action, color);
		if (attack_move) {
			Coord attack_coord = techno->GetAttackMoveCoords();
			Point2D dest = Planning_Coord_Pixel(attack_coord);
			Planning_Draw_Line(action, dest, 0, color, true);
			frame = techno->GetMegaMission() == MISSION_ATTACK_MOVE ? Attack_Move_Mouse_Frame() : -1;
			if (frame != -1) Planning_Draw_Midpoint_Shape(action, dest, color, fill, frame);
			Planning_Fill_Dot(dest, color);
			return;
		}
		if (!has_nodes) return;
		source = action;
		width = 3;
	} else if (!has_nodes) {
		return;
	}

	PlanningNodeClass * node = token->Node_At(0);
	Point2D target = node->Lead_Pixel();
	PlanningBranchClass * branch = node->Branch_Of(techno);
	if (branch) target = Planning_Event_Pixel(&branch->Event, techno);
	int path_color = token->Reached(0) ? bright : color;
	Planning_Fill_Dot(source, path_color);
	Planning_Draw_Dashed_Thick_Line(source, target, width, path_color);
	if (branch) Planning_Fill_Dot(target, path_color);
	int frame;
	{
		EventClass const event = node->Get_Event_For(techno);
		frame = Get_Event_Frame(event);
	}
	if (frame != -1) Planning_Draw_Midpoint_Shape(source, target, path_color, fill, frame);
}

// FUNCTION: GAMEMD 0x0063C690
void __fastcall Planning_Draw_Node(PlanningNodeClass * node)
{
	Point2D pixel = node->Lead_Pixel();
	int frame = -1;
	if (node->Get_Count() > 0) {
		EventClass event = node->Get_Event(0);
		frame = Get_Event_Frame(event);
	}
	int color = node->Lead_Color();
	int count = node->Branch_Count();
	for (int index = 0; index < count; index++) {
		Coord coord = node->Branch_Coord(index);
		Point2D start = Planning_Coord_Pixel(coord);
		if (coord == Coord(-1, -1, -1)) {
			PlanningBranchClass * branch = node->Get_Branch(index);
			start = Planning_Event_Pixel(&branch->Event, node->Owner_At_Branch(index));
		}
		Planning_Draw_Thick_Line(start, pixel, 4, color);
		if (frame != -1) {
			Planning_Draw_Midpoint(start, pixel, color);
		}
	}
	if (node->Is_Loop_Alone()) {
		Coord coord = node->Loop_Coord();
		Point2D start = Planning_Coord_Pixel(coord);
		if (coord == Coord(-1, -1, -1)) {
			start = Planning_Event_Pixel(node->Loop_Event(), node->Active_Owner());
		}
		Planning_Draw_Thick_Line(start, pixel, 4, color);
		if (frame != -1) {
			Planning_Draw_Midpoint(start, pixel, color);
		}
	}
	node->Draw_Lead_Box(color);
}

// FUNCTION: GAMEMD 0x0063CA80
Coord __fastcall Planning_Event_Or_Object_Coord(EventClass const & event, TechnoClass * owner)
{
	Coord coord = Planning_Event_Coord(event);
	if (coord == Coord(-1, -1, -1) && owner) {
		coord = owner->As_Coord();
	}
	return coord;
}

// FUNCTION: GAMEMD 0x0063CAE0
void __fastcall Planning_Draw_Filled_Node(PlanningNodeClass * node)
{
	Point2D pixel = node->Lead_Pixel();
	int frame = -1;
	if (node->Get_Count() > 0) {
		EventClass event = node->Get_Event(0);
		frame = Get_Event_Frame(event);
	}
	int fill = node->Lead_Color();
	int count = node->Branch_Count();
	for (int i = 0; i < count; i++) {
		int color = node->Branch_Color(i);
		Coord coord = node->Branch_Coord(i);
		Point2D source = Planning_Coord_Pixel(coord);
		if (coord == Coord(-1, -1, -1)) {
			PlanningBranchClass * branch = node->Get_Branch(i);
			TechnoClass * owner = node->Owner_At_Branch(i);
			source = Planning_Event_Pixel(&branch->Event, owner);
		}
		Planning_Draw_Dashed_Thick_Line(source, pixel, 4, color);
		if (frame != -1) {
			Planning_Draw_Midpoint_Shape(source, pixel, color, fill, frame);
		}
	}
	if (node->Is_Loop_Alone()) {
		int color = node->Loop_Color();
		Coord coord = node->Loop_Coord();
		Point2D source = Planning_Coord_Pixel(coord);
		if (coord == Coord(-1, -1, -1)) {
			TechnoClass * owner = node->Active_Owner();
			source = Planning_Event_Pixel(node->Loop_Event(), owner);
		}
		Planning_Draw_Dashed_Thick_Line(source, pixel, 4, color);
		if (frame != -1) {
			Planning_Draw_Midpoint_Shape(source, pixel, color, fill, frame);
		}
	}
	node->Fill_Lead_Box(node->Node_Color());
}

// FUNCTION: GAMEMD 0x0063CE40
void __fastcall Planning_Fill_Node(PlanningNodeClass * node)
{
	int color = node->Node_Color();
	Rect clip = Get_Title_Screen_Area();
	Rect rect = Planning_Centered_Rect(node->Lead_Pixel(), 8);
	Shrink_Rect(rect);
	CompositeSurface->Fill_Rect(clip, rect, color);
}

// FUNCTION: GAMEMD 0x0063CF10
int __fastcall Planning_Dim_Color(TechnoClass * techno)
{
	int slot = Planning_House(techno);
	RGBClass mixed = Houses[slot]->RemapColorRGB;
	return Planning_Adjusted_Pixel(mixed, BlackColor, 0x50);
}


extern "C" __declspec(dllimport) unsigned long __stdcall timeGetTime(void);
bool PlanningDashPattern[16] = {
	true, true, true, true, false, false, false, false, true, true, true, true, false, false, false, false,
};

// FUNCTION: GAMEMD 0x0063CFC0
int __fastcall Planning_Bright_Color(TechnoClass * techno)
{
	int slot = Planning_House(techno);
	RGBClass mixed = Houses[slot]->RemapColorRGB;
	return Planning_Adjusted_Pixel(mixed, WhiteColor, 0x64);
}

// FUNCTION: GAMEMD 0x0063D070
int __fastcall Planning_Adjusted_Pixel(RGBClass const & color, RGBClass const & other, int ratio)
{
	RGBClass mixed = color;
	mixed.Adjust(ratio, other);
	return (mixed.Get_Red() >> DSurface::RedLeft << DSurface::RedRight)
		| (mixed.Get_Green() >> DSurface::GreenLeft << DSurface::GreenRight)
		| (mixed.Get_Blue() >> DSurface::BlueLeft << DSurface::BlueRight);
}

// FUNCTION: GAMEMD 0x0063D0F0
int __fastcall Planning_Techno_Color(TechnoClass * techno)
{
	int normal = DSurface::Build_Hicolor_Pixel(BlackColor);
	int result;
	if (techno) {
		int highlight = DSurface::Build_Hicolor_Pixel(WhiteColor);
		if (PlanningHighlightedNode) {
			if (PlanningHighlightedNode->Has_Member(techno)) result = highlight;
			else result = normal;
		} else if (techno->IsSelected) {
			result = highlight;
		} else {
			result = normal;
		}
	} else {
		result = normal;
	}
	return result;
}

// FUNCTION: GAMEMD 0x0063D210
Point2D __fastcall Planning_Event_Pixel(EventClass const * event, TechnoClass * owner)
{
	Point2D pixel(-1, -1);
	if (event) {
		EventClass copy = *event;
		Coord coord = Planning_Event_Or_Object_Coord(copy, owner);
		pixel = Planning_Coord_Pixel(coord);
	}
	return pixel;
}

// FUNCTION: GAMEMD 0x0063D2D0
int PlanningNodeClass::Lead_Color(void)
{
	return Planning_Techno_Color(Member_Owner(0));
}

// FUNCTION: GAMEMD 0x0063D400
void __fastcall Planning_Draw_Dot(Point2D p, int color)
{
	Rect clip = Get_Title_Screen_Area();
	Rect rect = Planning_Centered_Rect(p, 6);
	CompositeSurface->Draw_Rect(clip, rect, color);
}

// FUNCTION: GAMEMD 0x0063D480
void __fastcall Planning_Fill_Dot(Point2D p, int color)
{
	Rect clip = Get_Title_Screen_Area();
	Rect rect = Planning_Centered_Rect(p, 6);
	Planning_Inflate(&rect, -1);
	CompositeSurface->Fill_Rect(clip, rect, color);
}

// FUNCTION: GAMEMD 0x0063D500
int __fastcall Planning_Guard_Frame(TechnoClass * techno)
{
	if (techno->Get_Mission() == MISSION_GUARD_AREA) {
		return Guard_Area_Mouse_Frame();
	}
	return -1;
}

// FUNCTION: GAMEMD 0x0063D520
int __fastcall Planning_Mega_Frame(TechnoClass * techno)
{
	if (techno->GetMegaMission() == MISSION_ATTACK_MOVE) {
		return Attack_Move_Mouse_Frame();
	}
	return -1;
}

// FUNCTION: GAMEMD 0x0063D540
int __fastcall Get_Event_Frame(EventClass const & event)
{
	int mission = event.Data.MegaMission.Mission;
	if (mission == MISSION_GUARD_AREA) {
		return Guard_Area_Mouse_Frame();
	}
	if (mission == MISSION_ATTACK_MOVE) {
		return Attack_Move_Mouse_Frame();
	}
	return -1;
}

// FUNCTION: GAMEMD 0x0063D560
void __fastcall Planning_Draw_Midpoint(Point2D a, Point2D b, int color)
{
	if (Distance(a, b) < 0x25) {
		return;
	}
	int x = (a.X + b.X) / 2 - 10;
	int y = (a.Y + b.Y) / 2 - 10;
	Rect clip = Get_Title_Screen_Area();
	Rect rect(x, y, 0x15, 0x15);
	CompositeSurface->Draw_Rect(clip, rect, color);
}

// FUNCTION: GAMEMD 0x0063D630
void __fastcall Planning_Draw_Midpoint_Shape(Point2D a, Point2D b, int outline, int fill, int frame)
{
	{
		Point2D d(a.X - b.X, a.Y - b.Y);
		double dx = d.X;
		double dy = d.Y;
		if ((int)fastmath::sqrt(dx * dx + dy * dy) < 37) {
			return;
		}
	}
	int cx = (b.X + a.X) / 2;
	int cy = (a.Y + b.Y) / 2;
	Point2D tl(cx - 10, cy - 10);
	Rect clip = Get_Title_Screen_Area();
	Rect rect(tl.X + 1, tl.Y + 1, 19, 19);
	CompositeSurface->Draw_Rect(clip, rect, outline);
	Shrink_Rect(rect);
	CompositeSurface->Fill_Rect(clip, rect, fill);
	Point2D pos = tl;
	Rect bounds = clip;
	Point2D size(MouseClass::MouseShapes->Get_Width(), MouseClass::MouseShapes->Get_Height());
	pos = Point2D(cx - size.X / 2 - 1, cy - size.Y / 2);
	Draw_Shape(*CompositeSurface, *MouseDrawer, MouseClass::MouseShapes, frame, pos, bounds, ShapeFlags_Type(SHAPE_WIN_REL));
}

// FUNCTION: GAMEMD 0x0063D810
void __fastcall Planning_Draw_Line(Point2D p1, Point2D p2, int spread, int color, bool dashed)
{
	bool horizontal = abs(p2.X - p1.X) > abs(p2.Y - p1.Y);
	int shiftX = horizontal ? 0 : spread;
	int shiftY = horizontal ? spread : 0;
	p1.X += shiftX;
	p1.Y += shiftY;
	p2.X += shiftX;
	p2.Y += shiftY;
	Rect bounds = TacticalRect;
	if (Clip_Line_To_Rect(p1, p2, bounds)) {
		if (dashed) {
			int phase = -(int)timeGetTime() >> 5;
			CompositeSurface->Draw_Dashed_Line(p1, p2, color, PlanningDashPattern, phase & 0xf);
		} else {
			CompositeSurface->Draw_Line(p1, p2, color);
		}
	}
}

// FUNCTION: GAMEMD 0x0063D910
void __fastcall Planning_Draw_Thick_Line(Point2D p1, Point2D p2, int width, int color)
{
	int high = width / 2;
	for (int i = high - width + 1; i <= high; i++) {
		Planning_Draw_Line(p1, p2, i, color, false);
	}
}

// FUNCTION: GAMEMD 0x0063D960
void __fastcall Planning_Draw_Dashed_Thick_Line(Point2D p1, Point2D p2, int width, int color)
{
	int span = width - 2;
	int high;
	int low;
	if (span <= 0) {
		low = 0;
		high = 0;
	} else {
		high = span / 2;
		low = high - span + 1;
	}
	for (int i = low; i <= high; i++) {
		Planning_Draw_Line(p1, p2, i, color, true);
	}
}

// FUNCTION: GAMEMD 0x0063DAD0
// ?Build_Hicolor_Pixel@DSurface@@SIHABVRGBClass@@@Z

// FUNCTION: GAMEMD 0x0063DB20
// ?Is_Point_Within@?$TRect@H@@QBE_NABV?$TPoint2D@H@@@Z

// TEMPLATE: GAMEMD 0x0063DC80
// ?Clear@?$DynamicVectorClass@PAVEventClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0063DCB0
// ?ID@?$DynamicVectorClass@PAVEventClass@@@@UAEHPBQAVEventClass@@@Z
// TEMPLATE: GAMEMD 0x0063DCD0
// ?GetItem@?$VectorClass@PAVEventClass@@@@UBEPAVEventClass@@H@Z

// TEMPLATE: GAMEMD 0x0063DCE0
// ?Clear@?$DynamicVectorClass@PAVPlanningTokenClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0063DD10
// ?ID@?$DynamicVectorClass@PAVPlanningTokenClass@@@@UAEHPBQAVPlanningTokenClass@@@Z
// TEMPLATE: GAMEMD 0x0063DD30
// ?GetItem@?$VectorClass@PAVPlanningTokenClass@@@@UBEPAVPlanningTokenClass@@H@Z

// TEMPLATE: GAMEMD 0x0063DD40
// ??8?$VectorClass@PAVPlanningMemberClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0063DD80
// ?Resize@?$VectorClass@PAVPlanningMemberClass@@@@UAE_NHPBQAVPlanningMemberClass@@@Z
// TEMPLATE: GAMEMD 0x0063DE60
// ?ID@?$VectorClass@PAVPlanningMemberClass@@@@UAEHABQAVPlanningMemberClass@@@Z
// TEMPLATE: GAMEMD 0x0063DEA0
// ?ID@?$VectorClass@PAVPlanningMemberClass@@@@UAEHPBQAVPlanningMemberClass@@@Z

// TEMPLATE: GAMEMD 0x0063DEC0
// ??0?$DynamicVectorClass@PAVPlanningMemberClass@@@@QAE@IPBQAVPlanningMemberClass@@@Z
// TEMPLATE: GAMEMD 0x0063DF20
// ?Resize@?$DynamicVectorClass@PAVPlanningMemberClass@@@@UAE_NHPBQAVPlanningMemberClass@@@Z
// TEMPLATE: GAMEMD 0x0063E020
// ?ID@?$DynamicVectorClass@PAVPlanningMemberClass@@@@UAEHABQAVPlanningMemberClass@@@Z

// TEMPLATE: GAMEMD 0x0063E050
// ??8?$VectorClass@PAVPlanningBranchClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0063E090
// ?Resize@?$VectorClass@PAVPlanningBranchClass@@@@UAE_NHPBQAVPlanningBranchClass@@@Z
// TEMPLATE: GAMEMD 0x0063E170
// ?ID@?$VectorClass@PAVPlanningBranchClass@@@@UAEHABQAVPlanningBranchClass@@@Z
// TEMPLATE: GAMEMD 0x0063E1B0
// ?ID@?$VectorClass@PAVPlanningBranchClass@@@@UAEHPBQAVPlanningBranchClass@@@Z

// TEMPLATE: GAMEMD 0x0063E1D0
// ??0?$DynamicVectorClass@PAVPlanningBranchClass@@@@QAE@IPBQAVPlanningBranchClass@@@Z
// TEMPLATE: GAMEMD 0x0063E230
// ?Resize@?$DynamicVectorClass@PAVPlanningBranchClass@@@@UAE_NHPBQAVPlanningBranchClass@@@Z
// TEMPLATE: GAMEMD 0x0063E2E0
// ?ID@?$DynamicVectorClass@PAVPlanningBranchClass@@@@UAEHABQAVPlanningBranchClass@@@Z

// TEMPLATE: GAMEMD 0x0063E310
// ??8?$VectorClass@PAVPlanningNodeClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0063E350
// ?Resize@?$VectorClass@PAVPlanningNodeClass@@@@UAE_NHPBQAVPlanningNodeClass@@@Z
// TEMPLATE: GAMEMD 0x0063E400
// ?Clear@?$VectorClass@PAVPlanningNodeClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0063E430
// ?ID@?$VectorClass@PAVPlanningNodeClass@@@@UAEHABQAVPlanningNodeClass@@@Z

// TEMPLATE: GAMEMD 0x0063E470
// ?ID@?$VectorClass@PAVPlanningNodeClass@@@@UAEHPBQAVPlanningNodeClass@@@Z

// TEMPLATE: GAMEMD 0x0063E490
// ?Resize@?$DynamicVectorClass@PAVPlanningNodeClass@@@@UAE_NHPBQAVPlanningNodeClass@@@Z
// TEMPLATE: GAMEMD 0x0063E620
// ?ID@?$DynamicVectorClass@PAVPlanningNodeClass@@@@UAEHABQAVPlanningNodeClass@@@Z

// TEMPLATE: GAMEMD 0x0063E650
// ??8?$VectorClass@PAVEventClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0063E690
// ?Resize@?$VectorClass@PAVEventClass@@@@UAE_NHPBQAVEventClass@@@Z
// TEMPLATE: GAMEMD 0x0063E740
// ?Clear@?$VectorClass@PAVEventClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0063E770
// ?ID@?$VectorClass@PAVEventClass@@@@UAEHABQAVEventClass@@@Z
// TEMPLATE: GAMEMD 0x0063E7B0
// ?ID@?$VectorClass@PAVEventClass@@@@UAEHPBQAVEventClass@@@Z

// TEMPLATE: GAMEMD 0x0063E7D0
// ?Resize@?$DynamicVectorClass@PAVEventClass@@@@UAE_NHPBQAVEventClass@@@Z
// TEMPLATE: GAMEMD 0x0063E880
// ?Add@?$DynamicVectorClass@PAVEventClass@@@@QAE_NABQAVEventClass@@@Z
// TEMPLATE: GAMEMD 0x0063E8D0
// ?ID@?$DynamicVectorClass@PAVEventClass@@@@UAEHABQAVEventClass@@@Z

// TEMPLATE: GAMEMD 0x0063E950
// ??8?$VectorClass@PAVPlanningTokenClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0063E990
// ?Resize@?$VectorClass@PAVPlanningTokenClass@@@@UAE_NHPBQAVPlanningTokenClass@@@Z
// TEMPLATE: GAMEMD 0x0063EA40
// ?Clear@?$VectorClass@PAVPlanningTokenClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0063EA70
// ?ID@?$VectorClass@PAVPlanningTokenClass@@@@UAEHABQAVPlanningTokenClass@@@Z

// TEMPLATE: GAMEMD 0x0063EAB0
// ?ID@?$VectorClass@PAVPlanningTokenClass@@@@UAEHPBQAVPlanningTokenClass@@@Z

// TEMPLATE: GAMEMD 0x0063EAD0
// ?Resize@?$DynamicVectorClass@PAVPlanningTokenClass@@@@UAE_NHPBQAVPlanningTokenClass@@@Z
// TEMPLATE: GAMEMD 0x0063EB80
// ?Add@?$DynamicVectorClass@PAVPlanningTokenClass@@@@QAE_NABQAVPlanningTokenClass@@@Z
// TEMPLATE: GAMEMD 0x0063EC20
// ?ID@?$DynamicVectorClass@PAVPlanningTokenClass@@@@UAEHABQAVPlanningTokenClass@@@Z

// SYNTHETIC: GAMEMD 0x0063EC50
// ??_G?$VectorClass@PAVPlanningMemberClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0063ECA0
// ??_G?$DynamicVectorClass@PAVPlanningMemberClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0063ECF0
// ??_G?$VectorClass@PAVPlanningBranchClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0063ED40
// ??_G?$DynamicVectorClass@PAVPlanningBranchClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0063ED90
// ??_G?$VectorClass@PAVPlanningNodeClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0063EDE0
// ??_G?$DynamicVectorClass@PAVPlanningNodeClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0063EE80
// ??_G?$DynamicVectorClass@PAVEventClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0063EED0
// ??_G?$VectorClass@PAVPlanningTokenClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0063EF20
// ??_G?$DynamicVectorClass@PAVPlanningTokenClass@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x0063EFB0
// ??0?$VectorClass@PAVPlanningNodeClass@@@@QAE@HPBQAVPlanningNodeClass@@@Z

// TEMPLATE: GAMEMD 0x0063F000
// ?Delete_Index@?$DynamicVectorClass@PAVTechnoClass@@@@QAE_NH@Z

