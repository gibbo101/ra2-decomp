// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include <string.h>
#include "geometry.h"
#include "convert.h"
#include "draw.h"
#include "dsurface.h"
#include "rect.h"
#include "shapeset.h"
#include "vector.h"
#include "_tactica.h"
#include "globals.h"
#include "house.h"
#include "tactical.h"
#include "techno.h"
#include "foot.h"
#include "event.h"
#include "target.h"
#include "planning.h"
#include <stddef.h>
#undef LoadString
#include "stringtable.h"
#include "voc.h"
#include "_rules.h"
#include "rules.h"
#include "notice.h"
#include "queue.h"
#include "mission.h"

void __fastcall Planning_Draw_Node(PlanningNodeClass * node);
void __fastcall Planning_Draw_Filled_Node(PlanningNodeClass * node);
static inline PlanningNodeClass * Hover_Node_At(Point2D point);
PlanningNodeClass * __fastcall FUN_0063AD40(void);
void __fastcall FUN_0063AD30(PlanningNodeClass * node);

extern double __cdecl FUN_004CAC40(double);
extern Rect __fastcall Get_Title_Screen_Area(void);
Coord __fastcall Planning_Event_Coord(EventClass const & event);
extern ConvertClass * FileSystem_MOUSE_PAL;
extern ShapeSet * DAT_00ABF294;

static inline void Shrink_Rect(Rect & r)
{
	if (r.Width <= -2) goto none;
	if (r.Height <= -2) {
none:
		r.Set(0, 0, 0, 0);
	} else {
		r.X += 1;
		r.Y += 1;
		r.Width -= 2;
		r.Height -= 2;
	}
}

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
// _$E109
// SYNTHETIC: GAMEMD 0x00633620 SYMBOL
// _$E106
// SYNTHETIC: GAMEMD 0x00633680 SYMBOL
// _$E115
// SYNTHETIC: GAMEMD 0x006336C0 SYMBOL
// _$E112
// SYNTHETIC: GAMEMD 0x00633720 SYMBOL
// _$E121
// SYNTHETIC: GAMEMD 0x00633760 SYMBOL
// _$E118
// SYNTHETIC: GAMEMD 0x006337C0 SYMBOL
// _$E127
// SYNTHETIC: GAMEMD 0x00633800 SYMBOL
// _$E124
// SYNTHETIC: GAMEMD 0x00633860 SYMBOL
// _$E132
// SYNTHETIC: GAMEMD 0x006338A0 SYMBOL
// _$E130
// SYNTHETIC: GAMEMD 0x00633900 SYMBOL
// _$E137
// SYNTHETIC: GAMEMD 0x00633940 SYMBOL
// _$E135

// FUNCTION: GAMEMD 0x006339A0
void __fastcall FUN_006339A0(void)
{
}

// FUNCTION: GAMEMD 0x006339B0
int __fastcall FUN_006339B0(TechnoClass * techno)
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
	pixel.X += DSurface::ViewBounds.X;
	pixel.Y += DSurface::ViewBounds.Y;
	return pixel;
}

// FUNCTION: GAMEMD 0x00633A20
PlanningMemberClass::PlanningMemberClass(void) : Owner(0), Packet(0), Branch(-1), Active(false)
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

// FUNCTION: GAMEMD 0x0063D630
void __fastcall FUN_0063D630(Point2D a, Point2D b, int outline, int fill, int frame)
{
	{
		Point2D d(a.X - b.X, a.Y - b.Y);
		double dx = d.X;
		double dy = d.Y;
		if ((int)FUN_004CAC40(dx * dx + dy * dy) < 37) {
			return;
		}
	}
	int cx = (b.X + a.X) / 2;
	int cy = (a.Y + b.Y) / 2;
	Point2D tl(cx - 10, cy - 10);
	Rect clip = Get_Title_Screen_Area();
	Rect rect(tl.X + 1, tl.Y + 1, 19, 19);
	DSurface::Composite->Draw_Rect(clip, rect, outline);
	Shrink_Rect(rect);
	DSurface::Composite->Fill_Rect(clip, rect, fill);
	Point2D pos = tl;
	Rect bounds = clip;
	Point2D size(DAT_00ABF294->Get_Width(), DAT_00ABF294->Get_Height());
	pos = Point2D(cx - size.X / 2 - 1, cy - size.Y / 2);
	Draw_Shape(*DSurface::Composite, *FileSystem_MOUSE_PAL, DAT_00ABF294, frame, pos, bounds, (ShapeFlags_Type)0x400);
}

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
template class DynamicVectorClass<PlanningNodeClass *>;

// SYNTHETIC: GAMEMD 0x0063EE30
// ??_G?$VectorClass@PAVEventClass@@@@UAEPAXI@Z
template class VectorClass<EventClass *>;

template class DynamicVectorClass<PlanningMemberClass *>;
template class DynamicVectorClass<PlanningBranchClass *>;

extern INoticeSink * DAT_00AC4B80;
extern PlanningNodeClass * DAT_00AC4CCC;
extern PlanningNodeClass * DAT_00AC4C38;
extern PlanningNodeClass * DAT_00AC4BF0;
extern bool DAT_00AC4CF5;
extern int DAT_00AC4B84[24];

void __fastcall FUN_00639F80(int slot);
void __fastcall Planning_Queue_Node(PlanningNodeClass * node);
void __fastcall Planning_Unlist_Token(PlanningTokenClass * token);
void __fastcall FUN_006377B0(TechnoClass * techno);

DynamicVectorClass<EventClass *> PlanningTokenClass::Events;
DynamicVectorClass<PlanningNodeClass *> PlanningNodeClass::Unknown3;
DynamicVectorClass<TechnoClass *> PlanningTokenClass::Technos;
DynamicVectorClass<PlanningNodeClass *> PlanningNodeClass::Unknown1;
DynamicVectorClass<PlanningNodeClass *> PlanningNodeClass::Unknown2;
DynamicVectorClass<PlanningTokenClass *> PlanningTokenClass::Array;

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
	PlanningTokenClass * token = techno->FUN_00705D20();
	return token->PlanningNodes.ID(this);
}

// FUNCTION: GAMEMD 0x00633EA0
PlanningNodeClass * PlanningNodeClass::Prev_Node(TechnoClass * techno)
{
	PlanningTokenClass * token = techno->FUN_00705D20();
	int index = token->PlanningNodes.ID(this);
	if (index == -1) return 0;
	int count = token->PlanningNodes.Count();
	if (count == 1) return this;
	index--;
	if (index < 0) index = count - 1;
	return token->Node_At(index);
}

// FUNCTION: GAMEMD 0x00633F20
PlanningNodeClass * PlanningNodeClass::Next_Node(TechnoClass * techno)
{
	PlanningTokenClass * token = techno->FUN_00705D20();
	int index = token->PlanningNodes.ID(this);
	if (index == -1) return 0;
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
	techno->FUN_00705D20()->Add_Node(this);
	FUN_00634E10(member);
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
	PlanningTokenClass * token = PlanningMembers[0]->Owner->FUN_00705D20();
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
		if (packet->Data.MegaMission.Mission == 2) packet->Data.MegaMission.Mission = 0x1d;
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
	return 0;
}

// FUNCTION: GAMEMD 0x00634770
TechnoClass * PlanningNodeClass::Active_Owner(void)
{
	int count = PlanningMembers.Count();
	for (int i = 0; i < count; i++) {
		PlanningMemberClass * m = PlanningMembers[i];
		if (m->Active) return m->Owner;
	}
	return 0;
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
	PlanningBranchClass * result = 0;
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
		FUN_00634E10(PlanningMembers[i]);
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
				LoopBranch.Set_Event(owner->FUN_00705D20()->Last_Node()->Get_Event_For(owner));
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

// FUNCTION: GAMEMD 0x00634CC0
int PlanningNodeClass::Find_Branch(TechnoClass * techno)
{
	PlanningNodeClass * prev = Prev_Node(techno);
	if (prev == techno->FUN_00705D20()->Last_Node()) return -1;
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
int PlanningNodeClass::FUN_00634E10(PlanningMemberClass * member)
{
	TechnoClass * owner = member->Get_Owner();
	int index = Find_Branch(owner);
	if (index == -1) {
		PlanningNodeClass * previous = Prev_Node(owner);
		PlanningNodeClass * last = owner->FUN_00705D20()->Last_Node();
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
	PlanningTokenClass * token = techno->FUN_00705D20();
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

void __fastcall FUN_00638A20(PlanningNodeClass * node);

// FUNCTION: GAMEMD 0x00635350
void PlanningNodeClass::Draw_Lead_Box(int color)
{
	Rect clip = Get_Title_Screen_Area();
	Rect const & rect = Lead_Rect();
	DSurface::Composite->Draw_Rect(clip, rect, color);
	if (clip.Is_Overlapping(rect)) {
		FUN_00638A20(this);
	}
}

// FUNCTION: GAMEMD 0x00635490
void PlanningNodeClass::Fill_Lead_Box(int color)
{
	Rect rect;
	Rect clip = Get_Title_Screen_Area();
	rect = Lead_Rect();
	Shrink_Rect(rect);
	DSurface::Composite->Fill_Rect(clip, rect, color);
}

static inline Rect Inflated(Rect const & r, int n)
{
	Rect o = r;
	o.X -= n;
	o.Y -= n;
	o.Width += 2 * n;
	o.Height += 2 * n;
	return o;
}

// FUNCTION: GAMEMD 0x00635560
void PlanningNodeClass::Frame_Lead_Box(int color)
{
	Rect clip = Get_Title_Screen_Area();
	Rect rect = Lead_Box_Rect();
	for (int i = 0; i < 3; i++) {
		DSurface::Composite->Draw_Rect(clip, rect, color);
		Shrink_Rect(rect);
	}
}

// FUNCTION: GAMEMD 0x00635680
void PlanningNodeClass::FUN_00635680(int color)
{
	Rect clip = Get_Title_Screen_Area();
	Rect rect = Lead_Box_Rect2();
	for (int i = 0; i < 3; i++) {
		DSurface::Composite->Draw_Rect(clip, rect, color);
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

extern RGBClass DAT_00A80220;
struct Drawing {
	static int RGB_To_Int(int red, int green, int blue);
	static int RGB_To_Int(RGBClass const & color) {return(RGB_To_Int(color.Get_Red(), color.Get_Green(), color.Get_Blue()));}
	static unsigned char RedShiftRight;
	static unsigned char GreenShiftRight;
	static unsigned char BlueShiftRight;
	static int RedShiftLeft;
	static int GreenShiftLeft;
	static int BlueShiftLeft;
};

// FUNCTION: GAMEMD 0x0063D070
int __fastcall Planning_Adjusted_Pixel(RGBClass const & color, RGBClass const & other, int ratio)
{
	RGBClass mixed = color;
	mixed.Adjust(ratio, other);
	return (mixed.Get_Red() >> Drawing::RedShiftRight << Drawing::RedShiftLeft)
		| (mixed.Get_Green() >> Drawing::GreenShiftRight << Drawing::GreenShiftLeft)
		| (mixed.Get_Blue() >> Drawing::BlueShiftRight << Drawing::BlueShiftLeft);
}

enum WaypointTint { WAYPOINT_NORMAL, WAYPOINT_BRIGHT };

static inline int Unit_Path_Tint(TechnoClass * techno, WaypointTint tint)
{
	int slot = FUN_006339B0(techno);
	RGBClass color = Houses[slot]->RemapColorRGB;
	if (tint == WAYPOINT_NORMAL) {
		return Planning_Adjusted_Pixel(color, BlackColor, 80);
	}
	return Planning_Adjusted_Pixel(color, DAT_00A80220, 100);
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
				goto done;
		}
		if (count == 0) {
			PlanningTokenClass * token = owner->FUN_00705D20();
			bool past = token->Reached(token->Node_Index(this));
			if (past) {
				Color = Unit_Path_Tint(owner, WAYPOINT_BRIGHT);
			}
		} else {
			Color = Unit_Path_Tint(owner, WAYPOINT_BRIGHT);
		}
		result = Color;
	}
done:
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
			PlanningTokenClass * token = owner->FUN_00705D20();
			if (!token->Reached(token->Node_Index(this))) {
				int slot = FUN_006339B0(owner);
				return branch->Color = Planning_Adjusted_Pixel(Houses[slot]->RemapColorRGB, BlackColor, 0x50);
			}
			last_owner = owner;
		}
	}
	if (last_owner == NULL) return -1;
	int slot = FUN_006339B0(last_owner);
	return branch->Color = Planning_Adjusted_Pixel(Houses[slot]->RemapColorRGB, DAT_00A80220, 0x64);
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
			PlanningTokenClass * token = owner->FUN_00705D20();
			if (!token->Get_F98()) {
				int slot = FUN_006339B0(owner);
				return LoopBranch.Color = Planning_Adjusted_Pixel(Houses[slot]->RemapColorRGB, BlackColor, 0x50);
			}
			last_owner = owner;
		}
	}
	if (last_owner == NULL) return -1;
	int slot = FUN_006339B0(last_owner);
	return LoopBranch.Color = Planning_Adjusted_Pixel(Houses[slot]->RemapColorRGB, DAT_00A80220, 0x64);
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
PlanningTokenClass::PlanningTokenClass(TechnoClass * owner) : F1C(false), F8C(-1), ClosedLoopNodeCount(-1), StepsToClosedLoop(-1), F98(false), F99(false)
{
	OwnerUnit = owner;
}

// FUNCTION: GAMEMD 0x00635F80
PlanningTokenClass::~PlanningTokenClass()
{
	if (OwnerUnit) {
		OwnerUnit->FUN_00705D10(0);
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
		FUN_006377B0(OwnerUnit);
	}
	PlanningNodes.Clear();
	F8C = -1;
	ClosedLoopNodeCount = -1;
	StepsToClosedLoop = -1;
	F98 = false;
	F99 = false;
}

// FUNCTION: GAMEMD 0x00636310
void PlanningTokenClass::Destroy(void)
{
	Cancel_Owner();
	OwnerUnit = 0;
	delete this;
}

// FUNCTION: GAMEMD 0x00636520
void PlanningTokenClass::Set_F1C(void)
{
	F1C = true;
}

// FUNCTION: GAMEMD 0x00636530
void PlanningTokenClass::Clear_F1C(void)
{
	F1C = false;
}

// FUNCTION: GAMEMD 0x00636540
bool PlanningTokenClass::Get_F1C(void)
{
	return F1C;
}

// FUNCTION: GAMEMD 0x00636550
bool PlanningTokenClass::Owner_Is_Mission(void)
{
	return OwnerUnit->CurrentMission == 0x1c || OwnerUnit->MissionQueue == 0x1c;
}

// FUNCTION: GAMEMD 0x00636570
bool PlanningTokenClass::Has_Started(void)
{
	return PlanningNodes.Count() > 0 && (F8C == -1 || F8C > 0);
}

static inline void Finish_Consumed_Step(PlanningTokenClass * token)
{
	token->F8C = max(-1, token->F8C - 1);
	if (token->Node_Count() == 0) {
		FUN_006377B0(token->Get_Owner());
	}
}

// FUNCTION: GAMEMD 0x00636590
EventClass PlanningTokenClass::Pop_Front(void)
{
	PlanningNodeClass * node = PlanningNodes[0];
	EventClass packet = Event_At(0);
	Popped = packet;
	PlanningNodes.Delete_Index(0);
	if (Loop_Start_Zero()) {
		F99 = true;
		PlanningNodes.Add(node);
		Planning_Queue_Node(node);
	} else {
		node->Remove_Member(OwnerUnit);
		if (Loop_Start_Positive()) {
			Dec_Loop_Start();
		}
	}
	Finish_Consumed_Step(this);
	return packet;
}

// FUNCTION: GAMEMD 0x006367B0
void PlanningTokenClass::Share_Range(TechnoClass * techno, int start, int count)
{
	if (techno->FUN_00705D20()) {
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
		F8C = -1;
	} else if (F8C > 0 && index < F8C) {
		F8C--;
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
void PlanningTokenClass::FUN_00636CE0(void)
{
	if (F98) {
		PlanningNodeClass * node = Loop_Node();
		if (node != NULL) node->Reset_Colors(true);
		F98 = false;
	}
	int start = F8C == -1 ? 0 : F8C;
	int count = PlanningNodes.Count();
	for (int index = start; index < count; index++) {
		PlanningNodeClass * node = PlanningNodes[index];
		if (node != NULL) node->Reset_Colors(true);
	}
	F8C = -1;
}


// FUNCTION: GAMEMD 0x00636D90
int PlanningTokenClass::Get_F8C(void)
{
	return F8C;
}

// FUNCTION: GAMEMD 0x00636DA0
bool PlanningTokenClass::Reached(int index)
{
	if (F8C == -1) return false;
	return index >= F8C;
}

// FUNCTION: GAMEMD 0x00636DC0
int PlanningTokenClass::Node_Count(void)
{
	return PlanningNodes.Count();
}

// FUNCTION: GAMEMD 0x00636DD0
int PlanningTokenClass::Current_Or_Count(void)
{
	if (F8C == -1) return PlanningNodes.Count();
	return F8C;
}

// FUNCTION: GAMEMD 0x00636DE0
int PlanningTokenClass::Remaining(void)
{
	if (F8C == -1) return 0;
	return PlanningNodes.Count() - F8C;
}

// FUNCTION: GAMEMD 0x00636E00
void PlanningTokenClass::Add_Node(PlanningNodeClass * node)
{
	PlanningNodes.Add(node);
	if (F8C == -1) {
		F8C = PlanningNodes.Count() - 1;
	}
}

// FUNCTION: GAMEMD 0x00636E60
PlanningNodeClass * PlanningTokenClass::Node_At(int index)
{
	int count = PlanningNodes.Count();
	if (count == 0) return 0;
	if (index >= count) {
		int start = StepsToClosedLoop;
		if (Loop_Start_Valid()) {
			index = (index - start) % ClosedLoopNodeCount + start;
		} else {
			return 0;
		}
	}
	if (index < 0 || index >= count) return 0;
	return PlanningNodes[index];
}

// FUNCTION: GAMEMD 0x00636EB0
PlanningNodeClass * PlanningTokenClass::Last_Node(void)
{
	int index = PlanningNodes.Count() - 1;
	if (index < 0) return 0;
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
	return *node->Get_Member(owner)->Packet;
}

// FUNCTION: GAMEMD 0x00636F60
EventClass PlanningTokenClass::Last_Popped(void)
{
	return Popped;
}

// FUNCTION: GAMEMD 0x00636F80
PlanningNodeClass * PlanningTokenClass::Loop_Node(void)
{
	if (StepsToClosedLoop == -1) return 0;
	return PlanningNodes[StepsToClosedLoop];
}

// FUNCTION: GAMEMD 0x00636FA0
void PlanningTokenClass::Set_Loop(int count, int start)
{
	ClosedLoopNodeCount = count;
	StepsToClosedLoop = start;
	F98 = true;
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
bool PlanningTokenClass::Get_F98(void)
{
	return F98;
}

// FUNCTION: GAMEMD 0x00637030
bool PlanningTokenClass::Get_F99(void)
{
	return F99;
}

// FUNCTION: GAMEMD 0x00637040
void PlanningTokenClass::Dec_Loop_Start(void)
{
	StepsToClosedLoop--;
	StepsToClosedLoop = (StepsToClosedLoop <= 0) ? 0 : StepsToClosedLoop;
}

extern bool DAT_00AC4CB0;
extern Point2D DAT_00AC4C68;

// FUNCTION: GAMEMD 0x00637060
void __fastcall FUN_00637060(INoticeSink * value)
{
	DAT_00AC4B80 = value;
}

// FUNCTION: GAMEMD 0x00637070
void __fastcall FUN_00637070(void)
{
	PlanningNodeClass::PlanningModeActive = false;
	DAT_00AC4CF5 = false;
	DAT_00AC4CCC = 0;
	DAT_00AC4C38 = 0;
	DAT_00AC4BF0 = 0;
	DAT_00AC4C68 = Point2D(0, 0);
	DAT_00AC4CB0 = false;
}

void __fastcall FUN_006370B0(void);

// FUNCTION: GAMEMD 0x006370A0
void __fastcall FUN_006370A0(void)
{
	FUN_006370B0();
}

extern bool DAT_00AC4CF6;
extern int DAT_00AC4BF4[5];
extern bool DAT_00AC4CD0;
extern bool DAT_00AC4CC8;
extern int DAT_00AC4C3C;
extern bool DAT_00AC4C08;
void __fastcall FUN_006DA740(Tactical * tactical);
extern int DAT_00AC4C90;

static inline void Reset_Planning_Command_Flags(void)
{
	DAT_00AC4CD0 = false;
	DAT_00AC4CC8 = false;
}

// FUNCTION: GAMEMD 0x006370B0
void __fastcall FUN_006370B0(void)
{
	int count = PlanningTokenClass::Array.Count();
	DAT_00AC4CF5 = true;
	PlanningNodeClass::PlanningModeActive = false;
	DAT_00AC4CF6 = false;
	for (int i = 0; i < count; i++) {
		PlanningTokenClass * token = PlanningTokenClass::Array[i];
		delete token;
	}
	memset(DAT_00AC4B84, 0, sizeof(DAT_00AC4B84));
	PlanningTokenClass::Technos.Clear();
	PlanningTokenClass::Array.Clear();
	PlanningNodeClass::Unknown1.Clear();
	PlanningNodeClass::Unknown2.Clear();
	DAT_00AC4CCC = 0;
	Reset_Planning_Command_Flags();
	DAT_00AC4C3C = 0;
	DAT_00AC4C08 = false;
	DAT_00AC4CF5 = false;
	DAT_00AC4C90 = -1;
	memset(DAT_00AC4BF4, 0, sizeof(DAT_00AC4BF4));
}

// FUNCTION: GAMEMD 0x00637550
void __fastcall Planning_Free_Nodes(void)
{
	for (int i = PlanningTokenClass::Events.Count() - 1; i >= 0; i--) {
		EventClass * event = PlanningTokenClass::Events[i];
		event->FUN_00652230();
		PlanningTokenClass::Events.Delete_Index(i);
		delete event;
	}
}

// FUNCTION: GAMEMD 0x006375B0
void __fastcall Planning_Store_Event(EventClass const & source)
{
	EventClass * event = new EventClass;
	*event = source;
	if (event->Type == EventClass::MEGAMISSION) {
		event->Data.MegaMission.IsPlanningEvent = 2;
	}
	PlanningTokenClass::Events.Add(event);
}

// FUNCTION: GAMEMD 0x00637640
void PlanningNodeClass::Planning_Unlist_Node(PlanningNodeClass * node)
{
	Unknown3.Delete(node);
	Unknown1.Delete(node);
	Unknown2.Delete(node);
	if (DAT_00AC4CCC == node) {
		DAT_00AC4CCC = 0;
	}
	if (DAT_00AC4C38 == node) {
		DAT_00AC4C38 = 0;
	}
	if (DAT_00AC4BF0 == node) {
		DAT_00AC4BF0 = 0;
	}
}

// FUNCTION: GAMEMD 0x00637750
void __fastcall Planning_Unlist_Token(PlanningTokenClass * token)
{
	if (!DAT_00AC4CF5) {
		PlanningTokenClass::Array.Delete(token);
	}
}

// FUNCTION: GAMEMD 0x006377B0
void __fastcall FUN_006377B0(TechnoClass * techno)
{
	int slot = FUN_006339B0(techno);
	FUN_00639F80(slot);
	PlanningTokenClass::Technos.Delete(techno);
}

// FUNCTION: GAMEMD 0x00637840
void __fastcall FUN_00637840(TechnoClass * techno)
{
	if (!DAT_00AC4CF6) {
		DAT_00AC4CF6 = true;
		if (PlanningNodeClass::PlanningModeActive) {
			PlanningTokenClass * token = techno->FUN_00705D20();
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
		DAT_00AC4CF6 = false;
	}
}

// FUNCTION: GAMEMD 0x006378B0
void __fastcall Planning_Queue_Node(PlanningNodeClass * node)
{
	if (node && !node->Get_Queued()) {
		node->Set_Queued();
		PlanningNodeClass::Unknown3.Add(node);
	}
}


void __fastcall FUN_006521C0(EventClass event);

// FUNCTION: GAMEMD 0x00637920
void __fastcall Planning_Process_Queue(void)
{
	int count = PlanningNodeClass::Unknown3.Count();
	for (int i = 0; i < count; i++) {
		PlanningNodeClass * node = PlanningNodeClass::Unknown3[i];
		node->Rebuild();
	}
	PlanningNodeClass::Unknown3.Clear();
}

// FUNCTION: GAMEMD 0x006379C0
void __fastcall FUN_006379C0(void)
{
	if (!PlanningNodeClass::PlanningModeActive) {
		PlanningNodeClass::PlanningModeActive = true;
		VocClass::PlayGlobal(Rule->StartPlanningModeSound, 1.0f, 0x2000);
		if (DAT_00AC4B80) {
			DAT_00AC4B80->INoticeSink_Unknown(0x11c7, 0);
		}
	}
}

// FUNCTION: GAMEMD 0x00637A10
void __fastcall FUN_00637A10(void)
{
	if (PlanningNodeClass::PlanningModeActive) {
		EventClass event(PlayerPtr->HeapID, EventClass::PLAN_COMMIT);
		FUN_006521C0(event);
		DAT_00AC4CCC = 0;
		DAT_00AC4C38 = 0;
		DAT_00AC4BF0 = 0;
		PlanningNodeClass::PlanningModeActive = false;
		VocClass::PlayGlobal(Rule->EndPlanningModeSound, 1.0f, 0x2000);
		if (DAT_00AC4B80) {
			DAT_00AC4B80->INoticeSink_Unknown(0x11c8, 0);
		}
	}
}

// FUNCTION: GAMEMD 0x00637AA0
bool __fastcall FUN_00637AA0(void)
{
	return PlanningNodeClass::PlanningModeActive;
}

bool __fastcall FUN_00638C70(TechnoClass * techno);

// FUNCTION: GAMEMD 0x00637AB0
void __fastcall Commit_Plans(int house)
{
	int count = Technos.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = Technos[i];
		if (house == FUN_006339B0(techno)) {
			PlanningTokenClass * token = techno->FUN_00705D20();
			if (token != NULL) {
				bool started = token->Has_Started();
				token->FUN_00636CE0();
				bool permitted = FUN_00638C70(techno);
				if (!started && permitted) {
					techno->TryNextPlanningTokenNode();
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00637D00
void __fastcall FUN_00637D00(PlanningNodeClass * node)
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
		FUN_006521C0(remove);
	}
}

// FUNCTION: GAMEMD 0x00637DB0
bool __fastcall FUN_00637DB0(int type)
{
	if (PlanningNodeClass::PlanningModeActive && type == 4) {
		return false;
	}
	return true;
}

// FUNCTION: GAMEMD 0x00637DD0
void __fastcall Planning_Send_Event(EventClass event)
{
	if (event.Type == EventClass::MEGAMISSION) {
		event.Data.MegaMission.IsPlanningEvent = true;
		FUN_006521C0(event);
	}
}

// FUNCTION: GAMEMD 0x006385C0
bool TechnoClass::TryNextPlanningTokenNode(void)
{
	PlanningTokenClass * token = FUN_00705D20();
	if (token && token->PlanningNodes.Count() > 0 && (token->F8C == -1 || token->F8C > 0) && !token->F1C) {
		QueueMission(MISSION_WAIT, true);
		EventClass popped = token->Pop_Front();
		Planning_Store_Event(popped);
		token->Set_F1C();
		return true;
	}
	return false;
}

void __fastcall FUN_00638840(TechnoClass * techno);

// FUNCTION: GAMEMD 0x006386E0
void __fastcall FUN_006386E0(TechnoClass * techno, EventClass * event)
{
	if (techno != NULL) {
		PlanningTokenClass * token = techno->FUN_00705D20();
		if (token != NULL) {
			int flag = event != NULL ? event->Data.MegaMission.IsPlanningEvent : 0;
			if (flag == 0 && token->Node_Count() > 0) {
				FUN_00638840(techno);
			}
			token->Clear_F1C();
		}
	}
}

// FUNCTION: GAMEMD 0x00638840
void __fastcall FUN_00638840(TechnoClass * techno)
{
	PlanningTokenClass * token = techno->FUN_00705D20();
	if (token != NULL) {
		token->Cancel_Owner();
	}
}

// FUNCTION: GAMEMD 0x00638A20
void __fastcall FUN_00638A20(PlanningNodeClass * node)
{
	PlanningNodeClass::Unknown2.Add(node);
}

// FUNCTION: GAMEMD 0x00638A80
PlanningTokenClass * __fastcall Planning_New_Token(TechnoClass * techno)
{
	PlanningTokenClass * token = new PlanningTokenClass(techno);
	PlanningTokenClass::Array.Add(token);
	techno->FUN_00705D10(token);
	return token;
}

// FUNCTION: GAMEMD 0x00638B50
bool __fastcall Planning_Stop_Type(char type)
{
	return type == 9 || type == 6 || type == 7;
}

#include "cell.h"

// FUNCTION: GAMEMD 0x00638B70
bool __fastcall FUN_00638B70(TechnoClass * techno, int mission, TargetClass target)
{
	if (mission == 0xb) {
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
	return mission == 7 || mission == 8 || mission == 9;
}

// FUNCTION: GAMEMD 0x00638C40
bool __fastcall Planning_Cell_Mission(int mission, xTargetClass target)
{
	if (mission == 1 || mission == 0xb) {
		if ((RTTIType)target == RTTI_CELL) {
			return true;
		}
		if (mission == 0xb && (RTTIType)target == RTTI_NONE) {
			return true;
		}
	}
	return false;
}

static inline bool Mission_Fits(int mission, xTargetClass target)
{
	if (mission == 1 || mission == 0xb) {
		if ((RTTIType)target == RTTI_CELL) goto fits;
		if (mission == 0xb && (RTTIType)target == RTTI_NONE) {
fits:
			return true;
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00638C70
bool __fastcall FUN_00638C70(TechnoClass * techno)
{
	if (techno) {
		int mission = techno->Get_Mission();
		if (mission == 5) {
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

static inline EventClass Last_Planning_Event(PlanningTokenClass * token)
{
	return token->Event_At(token->Node_Count() - 1);
}

// FUNCTION: GAMEMD 0x00638CE0
int __fastcall Planning_Order_Kind(TechnoClass * techno, EventClass const & event)
{
	if (Planning_Stop_Type(event.Type)) {
		return 0;
	}
	int mission = event.Data.MegaMission.Mission;
	xTargetClass const & target = event.Data.MegaMission.Target;
	if (FUN_00638B70(techno, mission, Planning_Target(target))) {
		return 0;
	}
	PlanningTokenClass * token = techno->FUN_00705D20();
	if (token != NULL && token->Node_Count() > 0) {
		EventClass previous = Last_Planning_Event(token);
		int last = previous.Data.MegaMission.Mission;
		if (Planning_Terminal_Mission(last)) {
			return 1;
		}
		if (Mission_Fits(last, Planning_Target(previous.Data.MegaMission.Target))) {
			return 2;
		}
	}
	return -1;
}

// FUNCTION: GAMEMD 0x00638DC0
void __fastcall FUN_00638DC0(PlanningNodeClass * node)
{
	PlanningNodeClass::Unknown1.Add(node);
}

// FUNCTION: GAMEMD 0x00638E20
void __fastcall Planning_Clear_Drawn(void)
{
	PlanningNodeClass::Unknown2.Clear();
}

extern bool DAT_00AC4CB0;
extern int DAT_00AC4C3C;
extern bool DAT_00AC4C08;
int __fastcall Planning_Selection_Node_State(PlanningNodeClass * node);
void __fastcall FUN_00634B20(PlanningNodeClass * node);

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
void __fastcall FUN_00638E60(void)
{
	if (!DAT_00AC4CB0) {
		int x = MouseCursor->Get_Mouse_X();
		int y = MouseCursor->Get_Mouse_Y();
		PlanningNodeClass * node = Find_Node_At(PlanningNodeClass::Unknown2, Point2D(x, y));
		if (node != DAT_00AC4CCC) {
			DAT_00AC4C3C = 0;
			if (node) {
				if (node->PlanningMembers[0]->Owner->House == PlayerPtr
					&& (DAT_00AC4C38 == 0 || DAT_00AC4C38 == node)
					&& Planning_Selection_Node_State(node) == -1) {
				} else {
					DAT_00AC4C3C = (int)node;
					node = 0;
				}
			}
			DAT_00AC4CCC = node;
			if (node) {
				FUN_00634B20(node);
			}
		}
	}
}







bool __fastcall Planning_Same_Last_Node(PlanningTokenClass * a, PlanningTokenClass * b);
void __fastcall FUN_00730A90(wchar_t const * text, int timeout);

// FUNCTION: GAMEMD 0x00639040
bool __fastcall FUN_00639040(void)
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
			PlanningTokenClass * first = ((TechnoClass *)object)->FUN_00705D20();
			for (i = 0; i < count; i++) {
				ObjectClass * other = CurrentObject[i];
				if (!other->Is_Techno()) goto fail;
				PlanningTokenClass * t = ((TechnoClass *)other)->FUN_00705D20();
				if (!Planning_Same_Last_Node(first, t)) goto fail;
			}
			return true;
		}
	}
	return false;
fail:
	if (!DAT_00AC4C08) {
		DAT_00AC4C08 = true;
		wchar_t const * text = StringTable::LoadString("MSG:PlanningModeHeteroSel", NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
		FUN_00730A90(text, 0x1e0);
		VocClass::PlayGlobal(Rule->ScoldSound, 1.0f, 0x2000);
	}
	return false;
}

int __fastcall FUN_00639FB0(int slot);
AbstractClass * __fastcall First_Target_Object(EventClass * event);

// FUNCTION: GAMEMD 0x00639130
bool __fastcall FUN_00639130(void)
{
	if (PlanningNodeClass::PlanningModeActive) {
		int used = FUN_00639FB0(PlayerPtr->HeapID);
		int count = CurrentObject.Count();
		int fresh = 0;
		for (int i = 0; i < count; i++) {
			ObjectClass * object = CurrentObject[i];
			if (object->Is_Techno()) {
				PlanningTokenClass * token = ((TechnoClass *)object)->FUN_00705D20();
				if (!token) {
					fresh++;
				} else if (token->PlanningNodes.Count() == 0) {
					fresh++;
				}
			}
		}
		if (used + fresh > 128) {
			if (!DAT_00AC4C08) {
				DAT_00AC4C08 = true;
				wchar_t const * text = StringTable::LoadString("MSG:PlannerMaximum", NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
				FUN_00730A90(text, 0x1e0);
				VocClass::PlayGlobal(Rule->ScoldSound, 1.0f, 0x2000);
			}
			return false;
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x00639210
PlanningNodeClass * __fastcall FUN_00639210(int house, Coord coord, int id)
{
	int count = PlanningNodeClass::Unknown1.Count();
	for (int i = 0; i < count; i++) {
		PlanningNodeClass * node = PlanningNodeClass::Unknown1[i];
		if (node->Lead_At(coord)) {
			if (id == -1 || id == node->Get_Id()) {
				int owner = FUN_006339B0(node->Member_Owner(0));
				if (house == -1 || house == owner) {
					return node;
				}
			}
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x006392D0
PlanningNodeClass * __fastcall FUN_006392D0(Point2D point)
{
	return Find_Node_At(PlanningNodeClass::Unknown1, point);
}

// FUNCTION: GAMEMD 0x006393A0
PlanningNodeClass * __fastcall FUN_006393A0(Point2D point)
{
	return Find_Node_At(PlanningNodeClass::Unknown2, point);
}

// FUNCTION: GAMEMD 0x00639470
PlanningNodeClass * __fastcall Planning_Find_Drawn(Coord coord)
{
	int count = PlanningNodeClass::Unknown2.Count();
	int i = 0;
	if (count > 0) {
		do {
			PlanningNodeClass * node = PlanningNodeClass::Unknown2[i];
			Coord at = Planning_Event_Coord(*node->PlanningMembers[0]->Packet);
			if (at.X == coord.X && at.Y == coord.Y && at.Z == coord.Z) {
				return node;
			}
			i++;
		} while (i < count);
	}
	return 0;
}

// FUNCTION: GAMEMD 0x006394E0
void __fastcall Planning_Send_Pair(AbstractClass * source, PlanningNodeClass * node)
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
		EventClass connect(PlayerPtr->HeapID, EventClass::PLAN_CONNECT, TargetClass(source), TargetClass(object));
		FUN_006521C0(connect);
	}
}

void __fastcall FUN_00639800(TechnoClass * techno, PlanningNodeClass * node);
extern bool DAT_00AC4CD0;
void __fastcall FUN_00639CB0(TechnoClass * techno);

// FUNCTION: GAMEMD 0x00639740
inline void __fastcall FUN_00639740(TechnoClass * techno, PlanningNodeClass * node)
{
	PlanningTokenClass * token = techno->FUN_00705D20();
	int index = token->Node_Index(node);
	token = techno->FUN_00705D20();
	token->Set_Loop(token->Node_Count() - index, index);
	if (!DAT_00AC4CC8) {
		if (techno->House->Is_Player_Control()) {
			DAT_00AC4CC8 = true;
			PlanningNodeClass * last = token->Last_Node();
			int count = last->Get_Count();
			for (int i = 0; i < count; i++) {
				TechnoClass * owner = last->Member_Owner(i);
				if (owner->IsSelected) {
					owner->Unselect();
				}
			}
		}
		FUN_00639CB0(techno);
	}
	node->Update_Active();
}


// FUNCTION: GAMEMD 0x00639800
void __fastcall FUN_00639800(TechnoClass * techno, PlanningNodeClass * node)
{
	TechnoClass * owner = node->Member_Owner(0);
	PlanningTokenClass * initial = owner->FUN_00705D20();
	int from = initial->Node_Index(node);
	PlanningTokenClass * source = owner->FUN_00705D20();
	source->Share_From(techno, from);

	int start = -1;
	int loop_count = -1;
	PlanningNodeClass * update = NULL;
	PlanningTokenClass * target = techno->FUN_00705D20();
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

	if (!DAT_00AC4CD0 && techno->House->Is_Player_Control()) {
		DAT_00AC4CD0 = true;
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
			PlanningTokenClass * token = owner->FUN_00705D20();
			token->Remove_Node_At(token->Node_Index(node));
		}
		if (next && next != node) {
			next->Rebuild();
		}
	}
}

// FUNCTION: GAMEMD 0x00639CB0
void __fastcall FUN_00639CB0(TechnoClass * techno)
{
	PlanningTokenClass * token = techno->FUN_00705D20();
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

// FUNCTION: GAMEMD 0x00639DA0
int FUN_00639DA0(void)
{
	int type = -1;
	int count = CurrentObject.Count();
	for (int i = 0; i < count; i++) {
		ObjectClass * object = CurrentObject[i];
		if (!object->Is_Techno()) {
			type = 2;
			break;
		}
		if (!((TechnoClass *)object)->CanUseWaypoint()) {
			if (object != NULL && object->Fetch_RTTI() == RTTI_AIRCRAFT) {
				type = 0;
			} else if (object != NULL && object->Fetch_RTTI() == RTTI_BUILDING) {
				type = 1;
			} else {
				type = 2;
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

static inline bool Slot_Valid(int slot)
{
	return slot >= 0 && slot < 24;
}

void __fastcall FUN_0063A230(char const * name);

void __fastcall FUN_0063A210(char const * name);

// FUNCTION: GAMEMD 0x00639F60
void __fastcall FUN_00639F60(int slot)
{
	if (Slot_Valid(slot)) {
		DAT_00AC4B84[slot]++;
	}
}

// FUNCTION: GAMEMD 0x00639F80
void __fastcall FUN_00639F80(int slot)
{
	if (slot >= 0 && slot < 24) {
		int value = DAT_00AC4B84[slot] - 1;
		DAT_00AC4B84[slot] = (value < 0) ? 0 : value;
	}
}

// FUNCTION: GAMEMD 0x00639FB0
int __fastcall FUN_00639FB0(int slot)
{
	bool valid = Slot_Valid(slot);
	int value = 0;
	if (valid) {
		value = DAT_00AC4B84[slot];
	}
	return value;
}

// FUNCTION: GAMEMD 0x00639FD0
void __fastcall FUN_00639FD0(EventClass * event)
{
	if (event->Type == EventClass::DEPLOY) {
		if (!DAT_00AC4C08) {
			DAT_00AC4C08 = true;
			wchar_t const * text = StringTable::LoadString("MSG:PlanningModeNoDeploy", NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
			FUN_00730A90(text, 0x1e0);
			VocClass::PlayGlobal(Rule->ScoldSound, 1.0f, 0x2000);
		}
	} else if (event->Type == EventClass::IDLE) {
		if (!DAT_00AC4C08) {
			DAT_00AC4C08 = true;
			wchar_t const * text = StringTable::LoadString("MSG:PlanningModeNoStop", NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
			FUN_00730A90(text, 0x1e0);
			VocClass::PlayGlobal(Rule->ScoldSound, 1.0f, 0x2000);
		}
	} else if (event->Type == EventClass::SCATTER) {
		if (!DAT_00AC4C08) {
			DAT_00AC4C08 = true;
			wchar_t const * text = StringTable::LoadString("MSG:PlanningModeNoScatter", NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
			FUN_00730A90(text, 0x1e0);
			VocClass::PlayGlobal(Rule->ScoldSound, 1.0f, 0x2000);
		}
	}
	VocClass::PlayGlobal(Rule->ScoldSound, 1.0f, 0x2000);
}

// FUNCTION: GAMEMD 0x0063A0D0
void __fastcall FUN_0063A0D0(void)
{
	FUN_0063A230("MSG:PlanningModeNoGuardArea");
}

// FUNCTION: GAMEMD 0x0063A120
void __fastcall FUN_0063A120(bool button, bool intro)
{
	int slot = intro ? (button == 0) : 2;
	int limit = button ? DAT_00AC4BF4[slot] + 1 : 1;
	if (DAT_00AC4BF4[slot] < limit) {
		if (intro) {
			if (button) {
				FUN_0063A210("MSG:PlanningModeIntro1Button");
			} else {
				FUN_0063A210("MSG:PlanningModeIntro1Key");
			}
		} else {
			FUN_0063A210("MSG:PlanningModeIntro3");
		}
		DAT_00AC4BF4[slot]++;
	}
}

// FUNCTION: GAMEMD 0x0063A1B0
void __fastcall FUN_0063A1B0(int slot)
{
	if (DAT_00AC4BF4[slot] < 1) {
		if (slot == 3) {
			wchar_t const * text = StringTable::LoadString("MSG:PlanningModeLoopHelp", NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
			FUN_00730A90(text, 0x1e0);
		} else if (slot == 4) {
			wchar_t const * text = StringTable::LoadString("MSG:PlanningModeDeleteHelp", NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
			FUN_00730A90(text, 0x1e0);
		}
		DAT_00AC4BF4[slot]++;
	}
}

// FUNCTION: GAMEMD 0x0063A210
void __fastcall FUN_0063A210(char const * name)
{
	wchar_t const * text = StringTable::LoadString(name, NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
	FUN_00730A90(text, 0x1e0);
}

// FUNCTION: GAMEMD 0x0063A230
void __fastcall FUN_0063A230(char const * name)
{
	if (!DAT_00AC4C08) {
		DAT_00AC4C08 = true;
		wchar_t const * text = StringTable::LoadString(name, NULL, "D:\\ra2mdpost\\PlanMgr.cpp", 0xca1);
		FUN_00730A90(text, 0x1e0);
		VocClass::PlayGlobal(Rule->ScoldSound, 1.0f, 0x2000);
	}
}

// FUNCTION: GAMEMD 0x0063A280
void __fastcall FUN_0063A280(EventClass const & event)
{
	if (event.Type == EventClass::DEPLOY) {
		FUN_0063A230("MSG:PlanningModeNoDeploy");
	} else if (event.Type == EventClass::IDLE) {
		FUN_0063A230("MSG:PlanningModeNoStop");
	} else if (event.Type == EventClass::SCATTER) {
		FUN_0063A230("MSG:PlanningModeNoScatter");
	}
}

// FUNCTION: GAMEMD 0x0063A360
void __fastcall FUN_0063A360(int kind)
{
	if (kind == 0) {
		FUN_0063A230("MSG:PlanningModeNoAircraft");
	} else if (kind == 1) {
		FUN_0063A230("MSG:PlanningModeNoBuildings");
	} else if (kind == 2) {
		FUN_0063A230("MSG:PlanningModeNoUnknowns");
	}
}

// FUNCTION: GAMEMD 0x0063A440
int __fastcall Planning_Event_Result(PlanningTokenClass * token, EventClass const & event)
{
	int mission = event.Data.MegaMission.Mission;
	xTargetClass const & target = event.Data.MegaMission.Target;
	if (Planning_Terminal_Mission(mission)) {
		return 0;
	}
	if (Planning_Cell_Mission(mission, target)) {
		return 0;
	}
	if (token->Node_Count() == 15) {
		return 2;
	}
	return -1;
}

// FUNCTION: GAMEMD 0x0063A4A0
void __fastcall FUN_0063A4A0(int value)
{
	DAT_00AC4C90 = value;
}

// FUNCTION: GAMEMD 0x0063A4B0
void __fastcall FUN_0063A4B0(int kind)
{
	FUN_006DA740(TacticalMap);
	if (kind == 0) {
		FUN_0063A230("MSG:PostTerminatingCommand");
	} else if (kind == 1) {
		FUN_0063A230("MSG:PostContinualCommand");
	} else if (kind == 2) {
		FUN_0063A230("MSG:NodeMaximum");
	}
}

// FUNCTION: GAMEMD 0x0063A5A0
bool __fastcall FUN_0063A5A0(Point2D xy)
{
	if (!FUN_00637AA0()) return false;

	PlanningNodeClass * selected = FUN_0063AD40();
	PlanningNodeClass * hit = Hover_Node_At(xy);
	if (hit && hit != selected) {
		Map.Set_Default_Mouse(MOUSE_NORMAL, true);
		FUN_0063AD30(hit);
	} else {
		PlanningNodeClass * node = Find_Node_At(PlanningNodeClass::Unknown1, xy);
		if (node) {
			if (Planning_Selection_Node_State(node) != -1) {
				FUN_0063A230("MSG:PlanningModeInvalidNodeX");
				return true;
			}
		} else {
			int kind = FUN_00639DA0();
			if (kind != -1) {
				FUN_0063A360(kind);
				return true;
			}
		}
	}
	return selected || hit;
}

extern int DAT_00A8ECC8;

// FUNCTION: GAMEMD 0x0063AAC0
void __stdcall FUN_0063AAC0(Point2D xy)
{
	DAT_00AC4CB0 = true;
	DAT_00AC4C68 = Point2D(-1, -1);
	if (PlanningNodeClass::PlanningModeActive && DAT_00A8ECC8 <= 0) {
		DAT_00AC4C68 = xy;
	}
}

// FUNCTION: GAMEMD 0x0063AB00
void __stdcall FUN_0063AB00(Point2D xy)
{
	DAT_00AC4CB0 = false;
	if (PlanningNodeClass::PlanningModeActive && DAT_00A8ECC8 <= 0 && DAT_00AC4BF0 != 0
		&& abs(xy.X - DAT_00AC4C68.X) <= 3 && abs(xy.Y - DAT_00AC4C68.Y) <= 3) {
		DAT_00AC4BF0 = 0;
	}
}

// FUNCTION: GAMEMD 0x0063AC60
PlanningNodeClass * __fastcall FUN_0063AC60(void)
{
	return DAT_00AC4BF0;
}


// FUNCTION: GAMEMD 0x0063AC70
int __fastcall Planning_Selection_Node_State(PlanningNodeClass * node)
{
	int count = CurrentObject.Count();
	for (int i = 0; i < count; i++) {
		ObjectClass * object = CurrentObject[i];
		if (object && object->Is_Techno()) {
			TechnoClass * techno = (TechnoClass *)object;
			PlanningTokenClass * token = techno->FUN_00705D20();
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
void __fastcall FUN_0063AD30(PlanningNodeClass * node)
{
	DAT_00AC4C38 = node;
}

// FUNCTION: GAMEMD 0x0063AD40
PlanningNodeClass * __fastcall FUN_0063AD40(void)
{
	return DAT_00AC4C38;
}

void __fastcall FUN_0063AD50(void);

static inline PlanningNodeClass * Hover_Node_At(Point2D point)
{
	PlanningNodeClass * hover = DAT_00AC4CCC;
	PlanningNodeClass * hit;
	if (!hover) {
		hit = NULL;
	} else {
		if (hover->Hit_Test(point.X, point.Y)) {
			hit = DAT_00AC4CCC;
		} else {
			hit = NULL;
		}
	}

	return hit;
}

// FUNCTION: GAMEMD 0x0063A8E0
bool __stdcall FUN_0063A8E0(Point2D point)
{
	if (!FUN_00637AA0()) return false;

	PlanningNodeClass * selected = FUN_0063AD40();
	PlanningNodeClass * hit = Hover_Node_At(point);

	if (hit && hit == selected) {
		Map.Set_Default_Mouse(MOUSE_NORMAL, true);
		FUN_0063AD50();
	} else {
		PlanningNodeClass * node = Find_Node_At(PlanningNodeClass::Unknown1, point);
		if (node && Planning_Selection_Node_State(node) != -1) return true;
		FUN_0063AD30(NULL);
	}
	return selected || hit;
}

static inline void Connect_Node_Target(PlanningNodeClass * node, TechnoClass * techno)
{
	EventClass packet = node->Get_Event(0);
	AbstractClass * target = First_Target_Object(&packet);
	if (target) {
		EventClass event(PlayerPtr->HeapID, EventClass::PLAN_CONNECT, TargetClass(techno), TargetClass(target));
		FUN_006521C0(event);
	}
}

// FUNCTION: GAMEMD 0x0063AD50
void __fastcall FUN_0063AD50(void)
{
	PlanningNodeClass * selected = FUN_0063AD40();
	FUN_0063AD30(NULL);
	int count = CurrentObject.Count();
	if (count > 0) {
		DynamicVectorClass<TechnoClass *> units;
		for (int i = 0; i < count; ++i) {
			ObjectClass * object = CurrentObject[i];
			if (object->Is_Techno()) {
				TechnoClass * techno = (TechnoClass *)object;
				PlanningTokenClass * token = techno->FUN_00705D20();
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
			TechnoClass * techno = units[j];
			Connect_Node_Target(selected, techno);
		}
		if (total > 0) FUN_0063A1B0(3);
	} else {
		DAT_00AC4BF0 = selected;
		FUN_0063A1B0(4);
	}
}

// FUNCTION: GAMEMD 0x0063B050
AbstractClass * __fastcall First_Target_Object(EventClass * event)
{
	AbstractClass * result = 0;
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
void __fastcall FUN_0063B080(PlanningNodeClass * node)
{
	DAT_00AC4BF0 = node;
}

// FUNCTION: GAMEMD 0x0063B090
void __fastcall FUN_0063B090(void)
{
	DAT_00AC4BF0 = 0;
}

extern char * DAT_00AC4C1C;
extern int DAT_00AC4C28;
extern bool DAT_00AC4C25;
extern int DAT_00AC4C20;

void __fastcall FUN_0063B550(TechnoClass * techno);

// FUNCTION: GAMEMD 0x0063B0A0
void __fastcall FUN_0063B0A0(void)
{
	DAT_00AC4C28 = 0;
	if (DAT_00AC4C1C && DAT_00AC4C25) {
		delete DAT_00AC4C1C;
		DAT_00AC4C1C = 0;
	}
	DAT_00AC4C25 = false;
	DAT_00AC4C20 = 0;
	int nodes = PlanningNodeClass::Unknown1.Count();
	for (int i = 0; i < nodes; i++) {
		PlanningNodeClass * node = PlanningNodeClass::Unknown1[i];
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
			FUN_0063B550(techno);
		}
	}
}

void __fastcall Draw_Filled_Unit_Waypoints(TechnoClass * techno);

// FUNCTION: GAMEMD 0x0063B150
void __fastcall FUN_0063B150(void)
{
	int nodes = PlanningNodeClass::Unknown1.Count();
	for (int i = 0; i < nodes; i++) {
		PlanningNodeClass * node = PlanningNodeClass::Unknown1[i];
		HouseClass * house = node->PlanningMembers[0]->Owner->House;
		if (house->Is_Ally(PlayerPtr)) {
			Planning_Draw_Filled_Node(node);
		}
	}
	for (int j = 0; j < nodes; j++) {
		PlanningNodeClass * node = PlanningNodeClass::Unknown1[j];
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

int __fastcall Planning_Pixel(RGBClass const & color);

// FUNCTION: GAMEMD 0x0063B2F0
void __fastcall FUN_0063B2F0(void)
{
	int color = Planning_Pixel(DAT_00A80220);
	if (DAT_00AC4CCC) DAT_00AC4CCC->Frame_Lead_Box(color);
	if (DAT_00AC4BF0) DAT_00AC4BF0->FUN_00635680(color);
}

// FUNCTION: GAMEMD 0x0063BE10
bool __fastcall FUN_0063BE10(TechnoClass * techno)
{
	if (techno->Get_Mission() == MISSION_GUARD_AREA) {
		if (techno->Is_Foot()) {
			FootClass * foot = (FootClass *)techno;
			if (foot->NavCom != 0 || foot->TarCom != 0) {
				return false;
			}
		}
		return true;
	}
	return false;
}
Coord __fastcall Planning_Event_Or_Object_Coord(EventClass const & event, TechnoClass * owner);
int __fastcall Planning_Pixel(RGBClass const & color);
void __fastcall Planning_Fill_Dot(Point2D p, int color);
int __fastcall FUN_0063D520(TechnoClass * techno);
int __fastcall Get_Event_Frame(EventClass const & event);
void __fastcall Planning_Draw_Line(Point2D from, Point2D to, int spread, int color, bool dashed);
void __fastcall Planning_Draw_Dashed_Thick_Line(Point2D from, Point2D to, int width, int color);
Point2D __fastcall Planning_Event_Pixel(EventClass const * event, TechnoClass * owner);
extern int FUN_00731CE0(void);
extern int FUN_00731CD0(void);

static inline bool Has_Planned_Nodes(PlanningTokenClass * token)
{
	int count;
	if (!token) count = 0;
	else count = token->Node_Count();
	return count > 0;
}

static inline bool Should_Draw_Active_Action(TechnoClass * techno, bool has_nodes)
{
	return techno->Get_Mission() != MISSION_GUARD && !FUN_0063BE10(techno)
		&& (has_nodes || techno->IsSelected);
}

static inline int Waypoint_Fill_Color(TechnoClass * techno)
{
	int normal = Drawing::RGB_To_Int(BlackColor);
	int result;
	if (techno) {
		int highlight = Planning_Pixel(DAT_00A80220);
		if (DAT_00AC4BF0) {
			if (DAT_00AC4BF0->Find_Member(techno) != -1) result = highlight;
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

static inline int Active_Waypoint_Frame(TechnoClass * techno, bool mega_mission, bool attack_move)
{
	int frame;
	if (mega_mission && !attack_move) frame = FUN_0063D520(techno);
	else frame = techno->Get_Mission() == MISSION_GUARD_AREA ? FUN_00731CE0() : -1;
	return frame;
}

static inline int Planned_Waypoint_Frame(EventClass order)
{
	return Get_Event_Frame(order);
}

// FUNCTION: GAMEMD 0x0063BE60
void __fastcall Draw_Filled_Unit_Waypoints(TechnoClass * techno)
{
	PlanningTokenClass * token = techno->FUN_00705D20();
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
	int fill = Waypoint_Fill_Color(techno);
	if (token && token->Owner_Is_Mission()) {
		EventClass packet(token->Popped);
		Coord coord = Planning_Event_Or_Object_Coord(packet, techno);
		Point2D target = Planning_Coord_Pixel(coord);
		Planning_Fill_Dot(center, color);
		Planning_Draw_Dashed_Thick_Line(center, target, 3, color);
		int frame = Get_Event_Frame(packet);
		if (frame != -1) FUN_0063D630(center, target, color, fill, frame);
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
		if (frame != -1) FUN_0063D630(center, action, color, fill, frame);
		Planning_Fill_Dot(action, color);
		if (attack_move) {
			Coord attack_coord = techno->GetAttackMoveCoords();
			Point2D dest = Planning_Coord_Pixel(attack_coord);
			Planning_Draw_Line(action, dest, 0, color, true);
			frame = techno->GetMegaMission() == MISSION_ATTACK_MOVE ? FUN_00731CD0() : -1;
			if (frame != -1) FUN_0063D630(action, dest, color, fill, frame);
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
	int frame = Planned_Waypoint_Frame(node->Get_Event_For(techno));
	if (frame != -1) FUN_0063D630(source, target, path_color, fill, frame);
}

int __fastcall FUN_0063D0F0(TechnoClass * techno);
void __fastcall Planning_Draw_Dot(Point2D p, int color);
int __fastcall FUN_0063D500(TechnoClass * techno);
void __fastcall Planning_Draw_Midpoint(Point2D a, Point2D b, int color);
void __fastcall Planning_Draw_Thick_Line(Point2D p1, Point2D p2, int width, int color);

// FUNCTION: GAMEMD 0x0063B550
void __fastcall FUN_0063B550(TechnoClass * techno)
{
	PlanningTokenClass * token = techno->FUN_00705D20();
	Coord origin = techno->As_Coord();
	Point2D center = Planning_Coord_Pixel(origin);
	Point2D source;
	source.X = center.X;
	source.Y = center.Y;
	int color = FUN_0063D0F0(techno);
	bool has_nodes = Has_Planned_Nodes(token);
	bool draw_action = Should_Draw_Active_Action(techno, has_nodes);
	int width = 4;
	if (token && token->Owner_Is_Mission()) {
		EventClass packet(token->Popped);
		Coord coord = Planning_Event_Or_Object_Coord(packet, techno);
		Point2D target = Planning_Coord_Pixel(coord);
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
		int frame = (mega_mission && !attack_move) ? FUN_0063D520(techno) : FUN_0063D500(techno);
		if (frame != -1) Planning_Draw_Midpoint(center, action, color);
		Planning_Draw_Dot(action, color);
		if (attack_move) {
			Coord attack_coord = techno->GetAttackMoveCoords();
			Point2D dest = Planning_Coord_Pixel(attack_coord);
			Planning_Draw_Thick_Line(action, dest, 3, color);
			frame = FUN_0063D520(techno);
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
	Point2D target = node->Lead_Pixel();
	PlanningBranchClass * branch = node->Branch_Of(techno);
	if (branch) target = Planning_Event_Pixel(&branch->Event, techno);
	Planning_Draw_Dot(source, color);
	Planning_Draw_Thick_Line(source, target, width, color);
	if (branch) Planning_Draw_Dot(target, color);
	int frame = Planned_Waypoint_Frame(node->Get_Event_For(techno));
	if (frame != -1) Planning_Draw_Midpoint(source, target, color);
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
			FUN_0063D630(source, pixel, color, fill, frame);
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
			FUN_0063D630(source, pixel, color, fill, frame);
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
	DSurface::Composite->Fill_Rect(clip, rect, color);
}

// FUNCTION: GAMEMD 0x0063CF10
int __fastcall FUN_0063CF10(TechnoClass * techno)
{
	int slot = FUN_006339B0(techno);
	RGBClass mixed = Houses[slot]->RemapColorRGB;
	mixed.Adjust(0x50, BlackColor);
	return (mixed.Get_Green() >> Drawing::GreenShiftRight << Drawing::GreenShiftLeft)
		| (mixed.Get_Red() >> Drawing::RedShiftRight << Drawing::RedShiftLeft)
		| (mixed.Get_Blue() >> Drawing::BlueShiftRight << Drawing::BlueShiftLeft);
}


extern "C" __declspec(dllimport) unsigned long __stdcall timeGetTime(void);
extern bool DAT_00836880[];
extern bool __fastcall Line_In_Bounds(Point2D & start, Point2D & end, Rect const & bounds);

// FUNCTION: GAMEMD 0x0063CFC0
int __fastcall FUN_0063CFC0(TechnoClass * techno)
{
	int slot = FUN_006339B0(techno);
	RGBClass mixed = Houses[slot]->RemapColorRGB;
	mixed.Adjust(0x64, DAT_00A80220);
	return (mixed.Get_Green() >> Drawing::GreenShiftRight << Drawing::GreenShiftLeft)
		| (mixed.Get_Red() >> Drawing::RedShiftRight << Drawing::RedShiftLeft)
		| (mixed.Get_Blue() >> Drawing::BlueShiftRight << Drawing::BlueShiftLeft);
}

int __fastcall Planning_Pixel(RGBClass const & c);

// FUNCTION: GAMEMD 0x0063D0F0
int __fastcall FUN_0063D0F0(TechnoClass * techno)
{
	int normal = Planning_Pixel(BlackColor);
	int result;
	if (techno) {
		int highlight = Planning_Pixel(DAT_00A80220);
		if (DAT_00AC4BF0) {
			if (DAT_00AC4BF0->Has_Member(techno)) result = highlight;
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
	return FUN_0063D0F0(Member_Owner(0));
}

// FUNCTION: GAMEMD 0x0063D400
void __fastcall Planning_Draw_Dot(Point2D p, int color)
{
	Rect clip = Get_Title_Screen_Area();
	Rect rect = Planning_Centered_Rect(p, 6);
	DSurface::Composite->Draw_Rect(clip, rect, color);
}

// FUNCTION: GAMEMD 0x0063D480
void __fastcall Planning_Fill_Dot(Point2D p, int color)
{
	Rect clip = Get_Title_Screen_Area();
	Rect rect = Planning_Centered_Rect(p, 6);
	Planning_Inflate(&rect, -1);
	DSurface::Composite->Fill_Rect(clip, rect, color);
}

// FUNCTION: GAMEMD 0x0063D500
int __fastcall FUN_0063D500(TechnoClass * techno)
{
	if (techno->Get_Mission() == MISSION_GUARD_AREA) {
		return FUN_00731CE0();
	}
	return -1;
}

// FUNCTION: GAMEMD 0x0063D520
int __fastcall FUN_0063D520(TechnoClass * techno)
{
	if (techno->GetMegaMission() == 0x1d) {
		return FUN_00731CD0();
	}
	return -1;
}

// FUNCTION: GAMEMD 0x0063D540
int __fastcall Get_Event_Frame(EventClass const & event)
{
	int mission = event.Data.MegaMission.Mission;
	if (mission == MISSION_GUARD_AREA) {
		return FUN_00731CE0();
	}
	if (mission == 0x1d) {
		return FUN_00731CD0();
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
	DSurface::Composite->Draw_Rect(clip, rect, color);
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
	Rect bounds = DSurface::ViewBounds;
	if (Line_In_Bounds(p1, p2, bounds)) {
		if (dashed) {
			int phase = -(int)timeGetTime() >> 5;
			DSurface::Composite->Draw_Dashed_Line(p1, p2, color, DAT_00836880, phase & 0xf);
		} else {
			DSurface::Composite->Draw_Line(p1, p2, color);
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
int __fastcall Planning_Pixel(RGBClass const & c)
{
	unsigned char rr = DSurface::RedLeft;
	unsigned char gr = DSurface::GreenLeft;
	unsigned char br = DSurface::BlueLeft;
	return (c.Get_Red() >> rr << Drawing::RedShiftLeft)
		| (c.Get_Green() >> gr << Drawing::GreenShiftLeft)
		| (c.Get_Blue() >> br << Drawing::BlueShiftLeft);
}

// FUNCTION: GAMEMD 0x0063DB20
// ?Is_Point_Within@?$TRect@H@@QBE_NABV?$TPoint2D@H@@@Z
template class TRect<int>;

// TEMPLATE: GAMEMD 0x0063DC80
// ?Clear@?$DynamicVectorClass@PAVEventClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0063DCB0
// ?ID@?$DynamicVectorClass@PAVEventClass@@@@UAEHPBQAVEventClass@@@Z
// TEMPLATE: GAMEMD 0x0063DCD0
// ?GetItem@?$VectorClass@PAVEventClass@@@@UBEPAVEventClass@@H@Z
template class DynamicVectorClass<EventClass *>;

// TEMPLATE: GAMEMD 0x0063DCE0
// ?Clear@?$DynamicVectorClass@PAVPlanningTokenClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0063DD10
// ?ID@?$DynamicVectorClass@PAVPlanningTokenClass@@@@UAEHPBQAVPlanningTokenClass@@@Z
// TEMPLATE: GAMEMD 0x0063DD30
// ?GetItem@?$VectorClass@PAVPlanningTokenClass@@@@UBEPAVPlanningTokenClass@@H@Z
template class DynamicVectorClass<PlanningTokenClass *>;

// TEMPLATE: GAMEMD 0x0063DD40
// ??8?$VectorClass@PAVPlanningMemberClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0063DD80
// ?Resize@?$VectorClass@PAVPlanningMemberClass@@@@UAE_NHPBQAVPlanningMemberClass@@@Z
// TEMPLATE: GAMEMD 0x0063DE60
// ?ID@?$VectorClass@PAVPlanningMemberClass@@@@UAEHABQAVPlanningMemberClass@@@Z
// TEMPLATE: GAMEMD 0x0063DEA0
// ?ID@?$VectorClass@PAVPlanningMemberClass@@@@UAEHPBQAVPlanningMemberClass@@@Z
template class VectorClass<PlanningMemberClass *>;

// TEMPLATE: GAMEMD 0x0063DEC0
// ??0?$DynamicVectorClass@PAVPlanningMemberClass@@@@QAE@IPBQAVPlanningMemberClass@@@Z
// TEMPLATE: GAMEMD 0x0063DF20
// ?Resize@?$DynamicVectorClass@PAVPlanningMemberClass@@@@UAE_NHPBQAVPlanningMemberClass@@@Z
// TEMPLATE: GAMEMD 0x0063E020
// ?ID@?$DynamicVectorClass@PAVPlanningMemberClass@@@@UAEHABQAVPlanningMemberClass@@@Z
template class DynamicVectorClass<PlanningMemberClass *>;

// TEMPLATE: GAMEMD 0x0063E050
// ??8?$VectorClass@PAVPlanningBranchClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0063E090
// ?Resize@?$VectorClass@PAVPlanningBranchClass@@@@UAE_NHPBQAVPlanningBranchClass@@@Z
// TEMPLATE: GAMEMD 0x0063E170
// ?ID@?$VectorClass@PAVPlanningBranchClass@@@@UAEHABQAVPlanningBranchClass@@@Z
// TEMPLATE: GAMEMD 0x0063E1B0
// ?ID@?$VectorClass@PAVPlanningBranchClass@@@@UAEHPBQAVPlanningBranchClass@@@Z
template class VectorClass<PlanningBranchClass *>;

// TEMPLATE: GAMEMD 0x0063E1D0
// ??0?$DynamicVectorClass@PAVPlanningBranchClass@@@@QAE@IPBQAVPlanningBranchClass@@@Z
// TEMPLATE: GAMEMD 0x0063E230
// ?Resize@?$DynamicVectorClass@PAVPlanningBranchClass@@@@UAE_NHPBQAVPlanningBranchClass@@@Z
// TEMPLATE: GAMEMD 0x0063E2E0
// ?ID@?$DynamicVectorClass@PAVPlanningBranchClass@@@@UAEHABQAVPlanningBranchClass@@@Z
template class DynamicVectorClass<PlanningBranchClass *>;

// TEMPLATE: GAMEMD 0x0063E310
// ??8?$VectorClass@PAVPlanningNodeClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0063E350
// ?Resize@?$VectorClass@PAVPlanningNodeClass@@@@UAE_NHPBQAVPlanningNodeClass@@@Z
// TEMPLATE: GAMEMD 0x0063E400
// ?Clear@?$VectorClass@PAVPlanningNodeClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0063E430
// ?ID@?$VectorClass@PAVPlanningNodeClass@@@@UAEHABQAVPlanningNodeClass@@@Z
template class VectorClass<PlanningNodeClass *>;

// TEMPLATE: GAMEMD 0x0063E470
// ?ID@?$VectorClass@PAVPlanningNodeClass@@@@UAEHPBQAVPlanningNodeClass@@@Z
template class VectorClass<PlanningNodeClass *>;

// TEMPLATE: GAMEMD 0x0063E490
// ?Resize@?$DynamicVectorClass@PAVPlanningNodeClass@@@@UAE_NHPBQAVPlanningNodeClass@@@Z
// TEMPLATE: GAMEMD 0x0063E620
// ?ID@?$DynamicVectorClass@PAVPlanningNodeClass@@@@UAEHABQAVPlanningNodeClass@@@Z
template class DynamicVectorClass<PlanningNodeClass *>;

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
template class VectorClass<EventClass *>;

// TEMPLATE: GAMEMD 0x0063E7D0
// ?Resize@?$DynamicVectorClass@PAVEventClass@@@@UAE_NHPBQAVEventClass@@@Z
// TEMPLATE: GAMEMD 0x0063E880
// ?Add@?$DynamicVectorClass@PAVEventClass@@@@QAE_NABQAVEventClass@@@Z
// TEMPLATE: GAMEMD 0x0063E8D0
// ?ID@?$DynamicVectorClass@PAVEventClass@@@@UAEHABQAVEventClass@@@Z
template class DynamicVectorClass<EventClass *>;

// TEMPLATE: GAMEMD 0x0063E950
// ??8?$VectorClass@PAVPlanningTokenClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0063E990
// ?Resize@?$VectorClass@PAVPlanningTokenClass@@@@UAE_NHPBQAVPlanningTokenClass@@@Z
// TEMPLATE: GAMEMD 0x0063EA40
// ?Clear@?$VectorClass@PAVPlanningTokenClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0063EA70
// ?ID@?$VectorClass@PAVPlanningTokenClass@@@@UAEHABQAVPlanningTokenClass@@@Z
template class VectorClass<PlanningTokenClass *>;

// TEMPLATE: GAMEMD 0x0063EAB0
// ?ID@?$VectorClass@PAVPlanningTokenClass@@@@UAEHPBQAVPlanningTokenClass@@@Z
template class VectorClass<PlanningTokenClass *>;

// TEMPLATE: GAMEMD 0x0063EAD0
// ?Resize@?$DynamicVectorClass@PAVPlanningTokenClass@@@@UAE_NHPBQAVPlanningTokenClass@@@Z
// TEMPLATE: GAMEMD 0x0063EB80
// ?Add@?$DynamicVectorClass@PAVPlanningTokenClass@@@@QAE_NABQAVPlanningTokenClass@@@Z
// TEMPLATE: GAMEMD 0x0063EC20
// ?ID@?$DynamicVectorClass@PAVPlanningTokenClass@@@@UAEHABQAVPlanningTokenClass@@@Z
template class DynamicVectorClass<PlanningTokenClass *>;

// SYNTHETIC: GAMEMD 0x0063EC50
// ??_G?$VectorClass@PAVPlanningMemberClass@@@@UAEPAXI@Z
template class VectorClass<PlanningMemberClass *>;

// SYNTHETIC: GAMEMD 0x0063ECA0
// ??_G?$DynamicVectorClass@PAVPlanningMemberClass@@@@UAEPAXI@Z
template class DynamicVectorClass<PlanningMemberClass *>;

// SYNTHETIC: GAMEMD 0x0063ECF0
// ??_G?$VectorClass@PAVPlanningBranchClass@@@@UAEPAXI@Z
template class VectorClass<PlanningBranchClass *>;

// SYNTHETIC: GAMEMD 0x0063ED40
// ??_G?$DynamicVectorClass@PAVPlanningBranchClass@@@@UAEPAXI@Z
template class DynamicVectorClass<PlanningBranchClass *>;

// SYNTHETIC: GAMEMD 0x0063ED90
// ??_G?$VectorClass@PAVPlanningNodeClass@@@@UAEPAXI@Z
template class VectorClass<PlanningNodeClass *>;

// SYNTHETIC: GAMEMD 0x0063EDE0
// ??_G?$DynamicVectorClass@PAVPlanningNodeClass@@@@UAEPAXI@Z
template class DynamicVectorClass<PlanningNodeClass *>;

// SYNTHETIC: GAMEMD 0x0063EE80
// ??_G?$DynamicVectorClass@PAVEventClass@@@@UAEPAXI@Z
template class DynamicVectorClass<EventClass *>;

// SYNTHETIC: GAMEMD 0x0063EED0
// ??_G?$VectorClass@PAVPlanningTokenClass@@@@UAEPAXI@Z
template class VectorClass<PlanningTokenClass *>;

// SYNTHETIC: GAMEMD 0x0063EF20
// ??_G?$DynamicVectorClass@PAVPlanningTokenClass@@@@UAEPAXI@Z
template class DynamicVectorClass<PlanningTokenClass *>;

// TEMPLATE: GAMEMD 0x0063EFB0
// ??0?$VectorClass@PAVPlanningNodeClass@@@@QAE@HPBQAVPlanningNodeClass@@@Z
template class VectorClass<PlanningNodeClass *>;

// TEMPLATE: GAMEMD 0x0063F000
// ?Delete_Index@?$DynamicVectorClass@PAVTechnoClass@@@@QAE_NH@Z
template class DynamicVectorClass<TechnoClass *>;

extern void __cdecl FUN_004068E0(char const * format, ...);

// FUNCTION: GAMEMD 0x00634B20
void __fastcall FUN_00634B20(PlanningNodeClass * node)
{
	int branch_count = node->PlanningBranches.Count();
	for (int branch_index = 0; branch_index < branch_count; ++branch_index) {
		PlanningBranchClass * branch = node->PlanningBranches[branch_index];
		int count = branch->Get_Count();
		EventClass event = branch->Get_Event();
		Coord origin = Planning_Event_Coord(event);
		FUN_004068E0("Branch [%d];  Member count[%d];  Origin event location[%d, %d, %d]\n",
			branch_index, count, origin.X, origin.Y, origin.Z);
		int member_count = node->PlanningMembers.Count();
		for (int member_index = 0; member_index < member_count; ++member_index) {
			PlanningMemberClass * member = node->PlanningMembers[member_index];
			if (member->Get_Branch() == branch_index) {
				TechnoClass * owner = member->Get_Owner();
				char const * name = owner->Class_Of()->IniName;
				Cell cell = owner->Get_Cell();
				FUN_004068E0("  Member [%s];  Cell location[%d, %d]\n", name, cell.X, cell.Y);
			}
		}
	}
	int count = node->LoopBranch.Get_Count();
	if (count > 0) {
		EventClass event = node->LoopBranch.Get_Event();
		Coord origin = Planning_Event_Coord(event);
		FUN_004068E0("Loop Branch [%d];  Member count[%d];  Origin event location[%d, %d, %d]\n",
			node->LoopBranchIndex, count, origin.X, origin.Y, origin.Z);
		int member_count = node->PlanningMembers.Count();
		for (int member_index = 0; member_index < member_count; ++member_index) {
			PlanningMemberClass * member = node->PlanningMembers[member_index];
			if (member->Get_Active()) {
				TechnoClass * owner = member->Get_Owner();
				char const * name = owner->Class_Of()->IniName;
				Cell cell = owner->Get_Cell();
				FUN_004068E0("  Member [%s];  Cell location[%d, %d]\n", name, cell.X, cell.Y);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006395B0
void __fastcall FUN_006395B0(TechnoClass * techno, PlanningNodeClass * node)
{
	PlanningTokenClass * token = techno->FUN_00705D20();
	if (!token)
		token = Planning_New_Token(techno);
	if (token->Has_Node(node)) {
		FUN_00639740(techno, node);
	} else {
		FUN_00639800(techno, node);
	}
}

// FUNCTION: GAMEMD 0x00637270
void __fastcall FUN_00637270(void)
{
	FUN_00638E60();
	if (DAT_00AC4BF0 && DAT_00A8ECC8 > 0) {
		DAT_00AC4BF0 = 0;
	}
	int count = PlanningTokenClass::Array.Count();
	for (int i = 0; i < count; ++i) {
		PlanningTokenClass * token = PlanningTokenClass::Array[i];
		TechnoClass * owner = token->OwnerUnit;
		for (int j = token->PlanningNodes.Count() - 1; j >= 0; --j) {
			EventClass event = token->Event_At(j);
			bool remove = true;
			if (event.Type == EventClass::MEGAMISSION) {
				if (event.Data.MegaMission.Target.Is_Valid()) {
					remove = event.Data.MegaMission.Target.As_Abstract() == 0;
				} else if (event.Data.MegaMission.Destination.Is_Valid()) {
					remove = event.Data.MegaMission.Destination.As_Abstract() == 0;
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
	int refusal = DAT_00AC4C90;
	if (refusal != -1) {
		FUN_0063A4B0(refusal);
		DAT_00AC4C90 = -1;
	}
	Reset_Planning_Command_Flags();
	DAT_00AC4C08 = false;
}

// FUNCTION: GAMEMD 0x00638F90
PlanningNodeClass * __fastcall Planning_Node_At(Point2D point)
{
	return Hover_Node_At(point);
}

// FUNCTION: GAMEMD 0x0063AB60
bool __stdcall FUN_0063AB60(int x, int y)
{
	if (!PlanningNodeClass::PlanningModeActive) {
		return false;
	}
	if (DAT_00AC4CB0) {
		return false;
	}
	PlanningNodeClass * sel = DAT_00AC4C38;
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

bool __fastcall FUN_00638120(TechnoClass * techno, EventClass * event);

// FUNCTION: GAMEMD 0x00637E00
void __fastcall FUN_00637E00(EventClass * event)
{
	if (event->Type == EventClass::PLAN_COMMIT) {
		Commit_Plans(event->ID);
	} else if (event->Type == EventClass::PLAN_CONNECT) {
		TechnoClass * techno = event->Data.NavCom.Whom.As_Techno();
		if (techno) {
			AbstractClass * object = event->Data.NavCom.Where.As_Abstract();
			if (object) {
				Coord coord = object->As_Coord();
				PlanningNodeClass * node = FUN_00639210(event->ID, coord, -1);
				if (node) {
					FUN_006395B0(techno, node);
				}
			}
		}
	} else if (event->Type == EventClass::PLAN_NODE_DELETE) {
		AbstractClass * object = event->Data.Target.Whom.As_Abstract();
		if (object) {
			Coord coord = object->As_Coord();
			int house = event->ID;
			PlanningNodeClass * node = FUN_00639210(house, coord, -1);
			if (node) {
				TechnoClass * owner = node->Member_Owner(0);
				int index = node->Index_In(owner);
				PlanningTokenClass * token = owner->FUN_00705D20();
				PlanningNodeClass * next = token->Node_At(index + 1);
				Planning_Remove_Node(node);
				if (next && house == PlayerPtr->HeapID) {
					FUN_0063B080(next);
				}
			}
		}
	} else {
		TechnoClass * techno = event->Data.Target.Whom.As_Techno();
		FUN_00638120(techno, event);
	}
}

// FUNCTION: GAMEMD 0x00638120
bool __fastcall FUN_00638120(TechnoClass * techno, EventClass * event)
{
	if (techno == NULL) return false;
	bool mine = event->ID == PlayerPtr->HeapID;
	Coord where = Planning_Event_Coord(*event);
	if (where == Coord(-1, -1, -1)) return false;
	PlanningNodeClass * node = FUN_00639210(event->ID, where, event->Frame);
	if (node && node->Has_Member(techno)) return true;
	int status = Planning_Order_Kind(techno, *event);
	if (status != -1) {
		if (mine) {
			if (status == 0) {
				FUN_0063A280(*event);
			} else if (status == 1) {
				FUN_0063A230("MSG:PostTerminatingCommand");
			} else if (status == 2) {
				FUN_0063A230("MSG:PostContinualCommand");
			}
		}
		return false;
	}
	PlanningTokenClass * token = techno->FUN_00705D20();
	if (!token) {
		token = Planning_New_Token(techno);
	}
	if (mine) {
		int refusal = Planning_Event_Result(token, *event);
		if (refusal != -1) {
			FUN_0063A4A0(refusal);
		}
	}
	if (token->Loop_Start_Valid()) {
		if (mine) {
			FUN_0063A230("MSG:PostLoop");
		}
		return false;
	}
	int count = token->Node_Count();
	if (count == 0) {
		PlanningTokenClass::Technos.Add(techno);
		FUN_00639F60(event->ID);
	} else if (count == 16) {
		if (mine) {
			FUN_0063A230("MSG:NodeMaximum");
		}
		return false;
	}
	if (!node) {
		node = new PlanningNodeClass(event->Frame);
		PlanningNodeClass::Unknown1.Add(node);
	}
	PlanningNodeClass * last = token->Last_Node();
	if (last) {
		Planning_Copy_Members(node, last, *event);
	} else {
		node->Add_Member(techno, event);
	}
	if (mine) {
		VocClass::PlayGlobal(Rule->AddPlanningModeCommandSound, 1.0f, 0x2000);
	}
	return true;
}
