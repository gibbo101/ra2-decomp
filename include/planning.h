// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "vector.h"
#include "event.h"

class TechnoClass;
class HouseClass;
class PlanningNodeClass;

class PlanningMemberClass
{
	public:
		PlanningMemberClass(void);
		void Set_Owner(TechnoClass * owner);
		void Set_Packet(EventClass * packet);
		void Set_Branch(int branch);
		void Set_Active(bool active);
		TechnoClass * Get_Owner(void);
		EventClass * Get_Packet(void);
		int Get_Branch(void);
		bool Get_Active(void);

		TechnoClass * Owner;
		EventClass * Packet;
		int Branch;
		bool Active;
};

class PlanningBranchClass
{
	public:
		PlanningBranchClass(void);
		void Set_Event(EventClass const & event);
		void Set_Count(int count);
		void Set_Color(int color);
		void Clear_Count(void);
		int Inc_Count(void);
		int Dec_Count(void);
		EventClass Get_Event(void);
		int Get_Count(void);
		int Get_Color(void);
		Coord Get_Coord(void);
		Point2D Get_Pixel(void);

		EventClass Event;
		int Count;
		int Color;
};

class PlanningNodeClass
{
	public:
		static bool PlanningModeActive;

		PlanningNodeClass(int id);
		~PlanningNodeClass();
		int Get_Id(void);
		int Get_Count(void);
		int Index_In(TechnoClass * techno);
		PlanningNodeClass * Prev_Node(TechnoClass * techno);
		PlanningNodeClass * Next_Node(TechnoClass * techno);
		void Add_Member(TechnoClass * techno, EventClass const * event);
		void Remove_Member(TechnoClass * techno);
		int Find_Member(TechnoClass * techno);
		TechnoClass * Member_Owner(int index);
		EventClass Get_Event(int index);
		EventClass Get_Event_For(TechnoClass * techno);
		bool Has_Member(TechnoClass * techno);
		HouseClass * Lead_House(void);
		Coord Lead_Coord(void);
		Point2D Lead_Pixel(void);
		bool Hit_Test(int x, int y);
		bool Lead_At(Coord coord);
		Rect Lead_Rect(void);
		Rect Lead_Box_Rect(void);
		Rect Lead_Box_Rect2(void);
		bool Is_Past_Start(void);
		void Promote_Events(void);
		PlanningMemberClass * Get_Member(TechnoClass * techno);
		TechnoClass * Owner_At_Branch(int branch);
		TechnoClass * Active_Owner(void);
		PlanningBranchClass * Get_Branch(int index);
		PlanningBranchClass * Branch_Of(TechnoClass * techno);
		EventClass * Loop_Event(void);
		Coord Branch_Coord(int index);
		Coord Loop_Coord(void);
		Point2D Branch_Pixel(int index);
		int Branch_Count(void);
		int Has_Loop(void);
		int Is_Loop_Alone(void);
		Point2D Loop_Pixel(void);
		void Set_Queued(void);
		bool Get_Queued(void);
		void Rebuild(void);
		void Update_Active(void);
		int Assign_Branch(PlanningMemberClass * member);
		int Find_Branch(TechnoClass * techno);
		void Detach(PlanningMemberClass * member);
		void Clear(void);
		bool Is_Loop_Start(TechnoClass * techno);
		void Deactivate(PlanningMemberClass * member);
		void Locate_Loop_Branch(void);
		void Select_All(void);
		void Unselect_All(void);
		void Draw_Lead_Box(int color);
		void Fill_Lead_Box(int color);
		void Frame_Lead_Box(int color);
		void Frame_Lead_Box_Outer(int color);
		int Node_Color(void);
		int Lead_Color(void);
		int Branch_Color(int index);
		int Loop_Color(void);
		void Reset_Colors(bool all);
		static void Planning_Unlist_Node(PlanningNodeClass * node);

		DynamicVectorClass<PlanningMemberClass *> PlanningMembers;
		int Id;
		bool Queued;
		DynamicVectorClass<PlanningBranchClass *> PlanningBranches;
		PlanningBranchClass LoopBranch;
		int LoopBranchIndex;
		int Color;

		static DynamicVectorClass<PlanningNodeClass *> PlanNodeArray;
		static DynamicVectorClass<PlanningNodeClass *> DrawnNodeArray;
		static DynamicVectorClass<PlanningNodeClass *> NodeRebuildQueue;
};

class PlanningTokenClass
{
	public:
		static DynamicVectorClass<EventClass *> OwnedEventVector;
		static DynamicVectorClass<TechnoClass *> Technos;
		static DynamicVectorClass<PlanningTokenClass *> Tokens;

		PlanningTokenClass(TechnoClass * owner);
		~PlanningTokenClass();
		TechnoClass * Get_Owner(void);
		void Cancel_Owner(void);
		void Destroy(void);
		void Set_Event_Pending(void);
		void Clear_Event_Pending(void);
		bool Is_Event_Pending(void);
		bool Owner_Is_Mission(void);
		bool Has_Started(void);
		EventClass Pop_Front(void);
		void Share_Range(TechnoClass * techno, int start, int count);
		void Share_From(TechnoClass * techno, int start);
		int Get_First_New_Index(void);
		bool Reached(int index);
		int Node_Count(void);
		int Current_Or_Count(void);
		int Remaining(void);
		void Add_Node(PlanningNodeClass * node);
		PlanningNodeClass * Node_At(int index);
		PlanningNodeClass * Last_Node(void);
		bool Has_Node(PlanningNodeClass * node);
		int Node_Index(PlanningNodeClass * node);
		EventClass Event_At(int index);
		EventClass Last_Popped(void);
		PlanningNodeClass * Loop_Node(void);
		void Set_Loop(int count, int start);
		int Get_Loop_Count(void);
		int Get_Loop_Start(void);
		bool Loop_Start_Valid(void);
		bool Loop_Start_Positive(void);
		bool Loop_Start_Zero(void);
		bool Is_Loop_New(void);
		bool Has_Looped(void);
		void Dec_Loop_Start(void);
		void Reset_Node_Colors(void);
		void Remove_Node_At(int index);

		TechnoClass * OwnerUnit;
		DynamicVectorClass<PlanningNodeClass *> PlanningNodes;
		bool EventPending;
		EventClass Popped;
		int FirstNewIndex;
		int ClosedLoopNodeCount;
		int StepsToClosedLoop;
		bool LoopIsNew;
		bool HasLooped;
};
