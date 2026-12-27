// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).


#include "always.h"
#include "geometry.h"
#include "mouse.h"
#include "_mixfile.h"
#include "animtype.h"
#include "builtype.h"
#include "cell.h"
#include "data.h"
#include "hashtable.h"
#include "isotype.h"
#include "mixfile.h"
#include "msanim.h"
#include "overtype.h"
#include "rawfile.h"
#include "scenario.h"
#include "shapeset.h"
#include "smudtype.h"
#include "swizzle.h"
#include "terrtype.h"
#include "xmouse.h"

extern Mouse * MouseCursor;

#define MOUSE_HOTSPOT_MIN 0
#define MOUSE_HOTSPOT_CENTER 12345
#define MOUSE_HOTSPOT_MAX 54321

// SYNTHETIC: GAMEMD 0x005BD7E0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x005BD810 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x005BD830 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x005BD850 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x005BD870 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x005BD890 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x005BD8B0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x005BD8F0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x005BD920 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x005BD950 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x005BD980 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x005BD990 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x005BD9B0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x005BD9D0 SYMBOL
// _$E41

ShapeSet const * MouseClass::MouseShapes;

static bool MouseShapesLoaded;

// SYNTHETIC: GAMEMD 0x005BD9F0 SYMBOL
// _$E173
// SYNTHETIC: GAMEMD 0x005BDA20 SYMBOL
// _$E170
CDTimerClass<SystemTimerClass> MouseClass::Timer = 0;

// FUNCTION: GAMEMD 0x005BDA40
MouseClass::MouseClass(void) :
	IsSmall(false),
	CurrentMouseShape(MOUSE_NORMAL),
	NormalMouseShape(MOUSE_NORMAL),
	Frame(0)
{
}

// FUNCTION: GAMEMD 0x005BDA80
void MouseClass::Set_Default_Mouse(MouseType mouse, bool size)
{
	NormalMouseShape = mouse;
	Override_Mouse_Shape(mouse, size);
}

// FUNCTION: GAMEMD 0x005BDAA0
void MouseClass::Revert_Mouse_Shape(void)
{
	Override_Mouse_Shape(NormalMouseShape, false);
}

// FUNCTION: GAMEMD 0x005BDAB0
void MouseClass::Mouse_Small(bool wsmall)
{
	if (IsSmall == wsmall) {
		return;
	}

	IsSmall = wsmall;

	MouseCursor->Set_Cursor(Get_Mouse_Hotspot(CurrentMouseShape), MouseShapes, Get_Mouse_Current_Frame(CurrentMouseShape, wsmall));
}

// FUNCTION: GAMEMD 0x005BDB90
int MouseClass::Get_Mouse_Start_Frame(MouseType mouse, bool wsmall) const
{
	MouseStruct const * control = &MouseControl[mouse];

	if (wsmall) {
		if (control->SmallFrame != -1) {
			return(control->SmallFrame);
		}
	}

	return(control->StartFrame);
}

// FUNCTION: GAMEMD 0x005BDBC0
int MouseClass::Get_Mouse_Current_Frame(MouseType mouse, bool wsmall) const
{
	return(Frame + Get_Mouse_Start_Frame(mouse, wsmall));
}

// FUNCTION: GAMEMD 0x005BDC00
Point2D MouseClass::Get_Mouse_Hotspot(MouseType mouse) const
{
	Point2D hotspot(0,0);

	MouseStruct const * control = &MouseControl[mouse];

	if (control->X == MOUSE_HOTSPOT_CENTER) {
		hotspot.X = MouseShapes->Get_Width() / 2;
	}
	if (control->X == MOUSE_HOTSPOT_MAX) {
		hotspot.X = MouseShapes->Get_Width();
	}

	if (control->Y == MOUSE_HOTSPOT_CENTER) {
		hotspot.Y = MouseShapes->Get_Height() / 2;
	}
	if (control->Y == MOUSE_HOTSPOT_MAX) {
		hotspot.Y = MouseShapes->Get_Height();
	}

	return(hotspot);
}

// FUNCTION: GAMEMD 0x005BDC80
bool MouseClass::Override_Mouse_Shape(MouseType mouse, bool wsmall)
{
	MouseStruct const * control = &MouseControl[mouse];
	static bool startup = false;

	if (control->SmallFrame == -1) {
		wsmall = false;
	}

	if (!startup || (MouseShapes && ((mouse != CurrentMouseShape) || (wsmall != IsSmall)))) {
		startup = true;

		Timer = control->FrameRate;
		Frame = 0;

		MouseCursor->Set_Cursor(Get_Mouse_Hotspot(mouse), MouseShapes, Get_Mouse_Current_Frame(mouse, wsmall));
		CurrentMouseShape = mouse;
		IsSmall = wsmall;
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005BDDC0
void MouseClass::AI(KeyNumType &input, Point2D const & xy)
{
	MouseStruct const * control = &MouseControl[CurrentMouseShape];

	if (control->FrameRate && Timer == 0) {

		Frame++;
		if (IsSmall) {
			Frame %= control->SmallFrameCount;
		} else {
			Frame %= control->FrameCount;
		}
		Timer = control->FrameRate;

		MouseCursor->Set_Cursor(Get_Mouse_Hotspot(CurrentMouseShape), MouseShapes, Get_Mouse_Current_Frame(CurrentMouseShape, IsSmall));
	}

	BASECLASS::AI(input, xy);
}

#include "filesystem.h"

// FUNCTION: GAMEMD 0x005BDF30
void MouseClass::One_Time(void)
{
	BASECLASS::One_Time();
	MouseShapes = (ShapeSet const *)FileSystem::LoadWholeFileEx("MOUSE.SHA", MouseShapesLoaded);
}

// FUNCTION: GAMEMD 0x005BDF50
void MouseClass::Init_Clear(void)
{
	BASECLASS::Init_Clear();
	IsSmall = false;
	NormalMouseShape = MOUSE_NORMAL;
}

static HRESULT Read_Cell(IStream * stream, Cell & cell)
{
	return stream->Read(&cell, sizeof(cell), NULL);
}

// FUNCTION: GAMEMD 0x005BDF70
HRESULT MouseClass::Load(IStream * stream)
{
	int i;

	TaggedCells.Clear();
	PendingBridgeCells.Clear();

	HRESULT result = BASECLASS::Load(stream);
	if (SUCCEEDED(result)) {
		int theater;
		result = stream->Read(&theater, sizeof(theater), NULL);
		if (FAILED(result)) {
			return(result);
		}

		LastTheater = THEATER_NONE;

		Free_Cells();

		delete CellSubzones;
		CellSubzones = NULL;
		delete CellZones;
		CellZones = NULL;
		delete ZoneAdjacency;
		ZoneAdjacency = NULL;

		for (i = 0; i < SUBZONE_COUNT; i++) {
			SubzoneTracking[i].Clear();
		}

		for (i = 0; i < MZONE_COUNT; i++) {
			delete Zones[i];
			Zones[i] = NULL;
		}

		for (i = 0; i < SUBZONE_COUNT; i++) {
			if (SubzoneConnectionHashTable[i] != NULL) {
				delete SubzoneConnectionHashTable[i];
				SubzoneConnectionHashTable[i] = NULL;
			}
		}

		Array.Clear();

		result = stream->Read(this, sizeof(*this), NULL);
		if (FAILED(result)) {
			return(result);
		}

		new (this) MouseClass(NoInitClass());

		for (i = 0; i < SidebarClass::STRIPS; i++) {
			for (int j = 0; j < SidebarClass::StripClass::MAX_BUILDABLES; j++) {
				Swizzle_Pointer(&Column[i].Buildables[j].Factory);
			}
		}

		Swizzle_Pointer(&PendingObjectPtr);
		Swizzle_Pointer(&PendingObject);
		Swizzle_Pointer(&FollowingObjectPtr);

		Alloc_Cells();
		Init_Cells();

		CellSubzones = NULL;
		CellZones = NULL;

		Set_Map_Dimensions(PlayRect, 1, 0, false);

		if (CellSubzones) {
			delete CellSubzones;
			CellSubzones = NULL;
		}
		if (CellZones) {
			delete CellZones;
			CellZones = NULL;
		}

		CellSubzones = new CellSubzoneStruct[CellZoneCount];
		CellZones = new CellZoneStruct[CellZoneCount];
		ZoneAdjacency = new ZONE_PAIR_HASH_SET(20, 256, SubzoneHash);

		for (i = 0; i < SUBZONE_COUNT; i++) {
			int v = (1 << (i + 1));
			SubzoneTracking[i].Clear();
			SubzoneTracking[i].Set_Growth_Step((4 * PlayRect.Width * PlayRect.Height) / (v * v));
			SUBZONE_CONNECTION_HASH_SET * connections = new SUBZONE_CONNECTION_HASH_SET(20, 256, SubzoneHash);
			SubzoneConnectionHashTable[i] = connections;
		}

		result = stream->Read(CellZones, sizeof(*CellZones) * CellZoneCount, NULL);
		if (FAILED(result)) {
			return(result);
		}

		for (i = 0; i < MZONE_COUNT; i++) {
			Zones[i] = new unsigned short[ZoneCount];
			result = stream->Read(Zones[i], sizeof(unsigned short) * ZoneCount, NULL);
			if (FAILED(result)) {
				return(result);
			}
		}

		int zcount = 0;
		result = stream->Read(&zcount, sizeof(zcount), NULL);
		if (FAILED(result)) {
			return(result);
		}
		ZoneConnections.Clear();
		for (i = 0; i < zcount; i++) {
			ZoneConnectionClass zcon;
			result = stream->Read(&zcon, sizeof(zcon), NULL);
			if (FAILED(result)) {
				return(result);
			}
			ZoneConnections.Add(zcon);
		}

		for (i = 0; i < Array.Length(); i++) {
			if (Array[i] != NULL) {
				delete Array[i];
				Array[i] = NULL;
			}
		}
		int count;
		result = stream->Read(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}
		for (i = 0; i < count; i++) {
			LPVOID ptr;
			OleLoadFromStream(stream, IID_IUnknown, &ptr);
		}

		result = stream->Read(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}
		for (i = 0; i < count; i++) {
			Cell cell;
			result = Read_Cell(stream, cell);
			if (FAILED(result)) {
				return(result);
			}
			TaggedCells.Add(cell);
		}

		result = stream->Read(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}
		for (i = 0; i < count; i++) {
			Cell cell;
			result = Read_Cell(stream, cell);
			if (FAILED(result)) {
				return(result);
			}
			PendingBridgeCells.Add(cell);
		}

		TerrainTypeClass::Init(Scen->Theater);
		if (Scen->Theater != LastTheater) {
			IsometricTileTypeClass::Read_Control_File(Scen->Theater, true);
		} else {
			IsometricTileTypeClass::Clear_Use_Counts();
		}
		IsometricTileTypeClass::Load_Tiles(false, false);
		OverlayTypeClass::Init(Scen->Theater);
		BuildingTypeClass::Init(Scen->Theater);
		AnimTypeClass::Init(Scen->Theater);
		SmudgeTypeClass::Init(Scen->Theater);
		DraggedWaypoint = NULL;
		LastTheater = Scen->Theater;

		result = S_OK;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x005BE6D0
HRESULT MouseClass::Save(IStream * stream)
{
	int i;
	int count;
	HRESULT result = BASECLASS::Save(stream);
	if (SUCCEEDED(result)) {
		int theater = Scen->Theater;
		result = stream->Write(&theater, sizeof(theater), NULL);
		if (FAILED(result)) {
			return(result);
		}

		result = stream->Write(this, sizeof(*this), NULL);
		if (FAILED(result)) {
			return(result);
		}

		result = stream->Write(CellZones, sizeof(*CellZones) * CellZoneCount, NULL);
		if (FAILED(result)) {
			return(result);
		}

		for (i = 0; i < MZONE_COUNT; i++) {
			result = stream->Write(Zones[i], sizeof(unsigned short) * ZoneCount, NULL);
			if (FAILED(result)) {
				return(result);
			}
		}

		int zcount = ZoneConnections.Count();
		result = stream->Write(&zcount, sizeof(zcount), NULL);
		if (FAILED(result)) {
			return(result);
		}
		for (i = 0; i < zcount; i++) {
			ZoneConnectionClass zcon = ZoneConnections[i];
			result = stream->Write(&zcon, sizeof(zcon), NULL);
			if (FAILED(result)) {
				return(result);
			}
		}

		count = 0;
		Reset_Iterator();
		CellClass *cptr = Iterate();
		while (cptr != NULL) {
			Cell cell = cptr->CellID;
			if (Is_Valid(cell)) {
				count++;
			}
			cptr = Iterate();
		}
		result = stream->Write(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}

		Reset_Iterator();
		cptr = Iterate();
		while (cptr != NULL) {
			Cell cell = cptr->CellID;
			if (Is_Valid(cell)) {
				OleSaveToStream(cptr, stream);
				count--;
			}
			cptr = Iterate();
		}
		if (count != 0) {
			return(result);
		}

		count = TaggedCells.Count();
		result = stream->Write(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}
		for (i = 0; i < count; i++) {
			result = stream->Write(&TaggedCells[i], sizeof(TaggedCells[i]), NULL);
			if (FAILED(result)) {
				return(result);
			}
		}

		count = PendingBridgeCells.Count();
		result = stream->Write(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}
		for (i = 0; i < count; i++) {
			result = stream->Write(&PendingBridgeCells[i], sizeof(PendingBridgeCells[0]), NULL);
			if (FAILED(result)) {
				return(result);
			}
		}

		result = S_OK;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x005BE940
void Free_Mouse_Shapes(void)
{
	if (MouseClass::MouseShapes) {
		delete (SHPStruct *)MouseClass::MouseShapes;
		MouseShapesLoaded = false;
	}
	MouseClass::MouseShapes = NULL;
}

// FUNCTION: GAMEMD 0x005BE970
int MouseClass::Get_Mouse_Start_Frame(MouseType mouse) const
{
	return(MouseControl[mouse].StartFrame);
}

// FUNCTION: GAMEMD 0x005BE990
int MouseClass::Get_Mouse_Frame_Count(MouseType mouse) const
{
	return(MouseControl[mouse].FrameCount);
}

inline MouseClass::MouseClass(NoInitClass const & x) :
	BASECLASS(x)
{
}

// FUNCTION: GAMEMD 0x005BE9B0
// ??0TabClass@@QAE@ABVNoInitClass@@@Z

// SYNTHETIC: GAMEMD 0x005BE9E0
// ??_GTabClass@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x005BEA30
// ??0?$DynamicVectorClass@U?$HashObject@II@@@@QAE@IPBU?$HashObject@II@@@Z

#define HSMIN MOUSE_HOTSPOT_MIN
#define HSMAX MOUSE_HOTSPOT_MAX
#define HSCNR MOUSE_HOTSPOT_CENTER

MouseClass::MouseStruct MouseClass::MouseControl[MOUSE_COUNT] = {
	{0, 1, 0, 1, 1, HSMIN, HSMIN},	// MOUSE_NORMAL
	{2, 1, 0, -1, -1, HSCNR, HSMIN},	// MOUSE_N
	{3, 1, 0, -1, -1, HSMAX, HSMIN},	// MOUSE_NE
	{4, 1, 0, -1, -1, HSMAX, HSCNR},	// MOUSE_E
	{5, 1, 0, -1, -1, HSMAX, HSMAX},	// MOUSE_SE
	{6, 1, 0, -1, -1, HSCNR, HSMAX},	// MOUSE_S
	{7, 1, 0, -1, -1, HSMIN, HSMAX},	// MOUSE_SW
	{8, 1, 0, -1, -1, HSMIN, HSCNR},	// MOUSE_W
	{9, 1, 0, -1, -1, HSMIN, HSMIN},	// MOUSE_NW
	{10, 1, 0, -1, -1, HSCNR, HSMIN},	// MOUSE_NO_N
	{11, 1, 0, -1, -1, HSMAX, HSMIN},	// MOUSE_NO_NE
	{12, 1, 0, -1, -1, HSMAX, HSCNR},	// MOUSE_NO_E
	{13, 1, 0, -1, -1, HSMAX, HSMAX},	// MOUSE_NO_SE
	{14, 1, 0, -1, -1, HSCNR, HSMAX},	// MOUSE_NO_S
	{15, 1, 0, -1, -1, HSMIN, HSMAX},	// MOUSE_NO_SW
	{16, 1, 0, -1, -1, HSMIN, HSCNR},	// MOUSE_NO_W
	{17, 1, 0, -1, -1, HSMIN, HSMIN},	// MOUSE_NO_NW
	{18, 13, 4, -1, -1, HSCNR, HSCNR},	// MOUSE_CAN_SELECT
	{31, 10, 4, 42, 10, HSCNR, HSCNR},	// MOUSE_CAN_MOVE
	{41, 1, 0, 52, 1, HSCNR, HSCNR},	// MOUSE_NO_MOVE
	{53, 5, 4, 63, 5, HSCNR, HSCNR},	// MOUSE_STAY_ATTACK
	{58, 5, 4, 63, 5, HSCNR, HSCNR},	// MOUSE_CAN_ATTACK
	{68, 5, 4, 73, 5, HSCNR, HSCNR},	// MOUSE_AREA_GUARD
	{78, 10, 4, -1, 10, HSCNR, HSCNR},	// MOUSE_TOTE
	{88, 1, 0, -1, 1, HSCNR, HSCNR},	// MOUSE_NO_TOTE
	{89, 10, 4, 100, 10, HSCNR, HSCNR},	// MOUSE_ENTER
	{99, 1, 0, 63, 1, HSCNR, HSCNR},	// MOUSE_NO_ENTER
	{110, 9, 4, -1, -1, HSCNR, HSCNR},	// MOUSE_DEPLOY
	{119, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_NO_DEPLOY
	{120, 9, 4, -1, -1, HSCNR, HSCNR},	// MOUSE_UNDEPLOY
	{129, 10, 4, -1, -1, HSCNR, HSCNR},	// MOUSE_SELL_BACK
	{139, 10, 4, -1, -1, HSCNR, HSCNR},	// MOUSE_SELL_UNIT
	{149, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_NO_SELL_BACK
	{150, 20, 4, -1, -1, HSCNR, HSCNR},	// MOUSE_GREPAIR
	{170, 20, 4, -1, -1, HSCNR, HSCNR},	// MOUSE_REPAIR
	{190, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_NO_REPAIR
	{191, 7, 0, -1, -1, HSCNR, HSCNR},
	{199, 5, 0, -1, -1, HSCNR, HSCNR},
	{204, 5, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_IVAN_BOMB
	{209, 5, 0, -1, -1, HSCNR, HSCNR},
	{214, 5, 0, -1, -1, HSCNR, HSCNR},
	{219, 5, 0, -1, -1, HSCNR, HSCNR},
	{224, 5, 0, -1, -1, HSCNR, HSCNR},
	{229, 5, 0, -1, -1, HSCNR, HSCNR},
	{234, 5, 0, -1, -1, HSCNR, HSCNR},
	{239, 10, 0, -1, -1, HSCNR, HSCNR},
	{249, 10, 0, -1, -1, HSCNR, HSCNR},
	{259, 10, 0, 516, -1, HSCNR, HSCNR},	// MOUSE_PARA_DROP
	{269, 10, 0, -1, -1, HSCNR, HSCNR},
	{356, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_LOOP_WAYPOINT_PATH
	{279, 20, 4, 514, 1, HSCNR, HSCNR},	// MOUSE_LIGHTNING_STORM
	{299, 10, 0, -1, -1, HSCNR, HSCNR},
	{309, 10, 4, -1, -1, HSCNR, HSCNR},	// MOUSE_DEMOLITIONS
	{319, 10, 4, 513, 1, HSCNR, HSCNR},	// MOUSE_NUCLEAR_BOMB
	{329, 10, 0, -1, -1, HSCNR, HSCNR},
	{339, 6, 0, -1, -1, HSCNR, HSCNR},
	{345, 1, 0, -1, -1, HSCNR, HSCNR},
	{346, 5, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_IRON_CURTAIN
	{357, 12, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_CHRONOSPHERE
	{369, 15, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_DISARM
	{384, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_DISALLOWED
	{385, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_SCROLL_COASTING
	{386, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_SCROLL_COASTING_N
	{387, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_SCROLL_COASTING_NE
	{388, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_SCROLL_COASTING_E
	{389, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_SCROLL_COASTING_SE
	{390, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_SCROLL_COASTING_S
	{391, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_SCROLL_COASTING_SW
	{392, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_SCROLL_COASTING_W
	{393, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_SCROLL_COASTING_NW
	{394, 10, 4, -1, -1, HSCNR, HSCNR},
	{404, 9, 4, 63, 5, HSCNR, HSCNR},	// MOUSE_ATTACK_MOVE
	{413, 9, 4, -1, -1, HSCNR, HSCNR},
	{422, 9, 4, -1, -1, HSCNR, HSCNR},
	{431, 1, 0, -1, -1, HSCNR, HSCNR},
	{432, 1, 0, -1, -1, HSCNR, HSCNR},
	{433, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_GUARD_AREA_FRAME
	{434, 1, 0, -1, -1, HSCNR, HSCNR},	// MOUSE_ATTACK_MOVE_FRAME
	{435, 15, 4, -1, -1, HSCNR, HSCNR},	// MOUSE_BEACON
	{450, 10, 4, -1, 1, HSCNR, HSCNR},	// MOUSE_FORCE_SHIELD
	{460, 10, 4, -1, -1, HSCNR, HSCNR},	// MOUSE_NO_FORCE_SHIELD
	{470, 10, 4, -1, -1, HSCNR, HSCNR},	// MOUSE_GENETIC_CONVERTER
	{480, 8, 4, -1, -1, HSCNR, HSCNR},	// MOUSE_AIR_STRIKE
	{488, 8, 4, 516, -1, HSCNR, HSCNR},	// MOUSE_PSYCHIC_DOMINATOR
	{496, 8, 4, 515, 1, HSCNR, HSCNR},	// MOUSE_PSYCHIC_REVEAL
	{504, 8, 4, 512, 1, HSCNR, HSCNR},	// MOUSE_SPY_PLANE
};
