// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "conquer.h"
#include "_rect.h"
#include "rect.h"
#include "coord.h"
#include "geometry.h"
#include "zone.hh"
#include "astar.h"
#include "hashtable.h"
#include "ra2enums.h"
#include "cell.h"
#include "houstype.h"
#include "map.h"
#include "_alpha.h"
#include "_map.h"
#include "_rtti.h"
#include "house.h"
#include "_rules.h"
#include "_tactica.h"
#include "_zbuffer.h"
#include "anim.h"
#include "building.h"
#include "builtype.h"
#include "ccrand.h"
#include "dbgprint.h"
#include "foot.h"
#include "globals.h"
#include "incdec.h"
#include "inline.h"
#include "isotype.h"
#include "lcwpipe.h"
#include "lcwstraw.h"
#include "lzopipe.h"
#include "lzostraw.h"
#include "mapgen.h"
#include "overlay.h"
#include "overtype.h"
#include "partsys.h"
#include "psystype.h"
#include "rules.h"
#include "smartdeform.h"
#include "smudtype.h"
#include "swap.h"
#include "tactical.h"
#include "tag.h"
#include "tiberium.h"
#include "tube.h"
#include "vein.h"
#include "zbuffer.h"
#include "multiplayer.h"
#include "overlay.hh"
#include "ramp.hh"
#include <new>
#include <cmath>
#include <stdio.h>
#include "cast.h"
#include "ra2overlay.hh"
#include "cratrand.hh"

int SubzoneHash(unsigned int const & key);
extern const char * _mzones[MZONE_COUNT];

#define IS_TILE_IN_SET(setname, setsize) (tile >= IsometricTileTypeClass::setname && tile < IsometricTileTypeClass::setname + setsize)

void __cdecl DebugString(char const * format, ...);

// SYNTHETIC: GAMEMD 0x005616F0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00561710 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00561740 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x00561760 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x00561780 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x005617A0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x005617C0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x005617E0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00561820 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00561850 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x00561880 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x005618B0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x005618C0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x005618E0 SYMBOL
// _$E41
// SYNTHETIC: GAMEMD 0x00561900 SYMBOL
// _$E215
// SYNTHETIC: GAMEMD 0x00561910 SYMBOL
// _$E214
namespace Unsorted {
Cell CellSpreadTable[] = {
	Cell(0,0),
	Cell(1,-1),Cell(0,-1),Cell(-1,-1),Cell(-1,0),Cell(1,0),Cell(-1,1),Cell(0,1),Cell(1,1),
	Cell(-1,-2),Cell(0,-2),Cell(1,-2),Cell(-2,-1),Cell(2,-1),Cell(-2,0),Cell(2,0),Cell(-2,1),Cell(2,1),Cell(-1,2),Cell(0,2),Cell(1,2),
	Cell(-1,-3),Cell(0,-3),Cell(1,-3),Cell(-2,-2),Cell(2,-2),Cell(-3,-1),Cell(3,-1),Cell(-3,0),Cell(3,0),Cell(-3,1),Cell(3,1),Cell(-2,2),Cell(2,2),Cell(-1,3),Cell(0,3),Cell(1,3),
	Cell(-1,-4),Cell(0,-4),Cell(1,-4),Cell(-3,-3),Cell(-2,-3),Cell(2,-3),Cell(3,-3),Cell(-3,-2),Cell(3,-2),Cell(-4,-1),Cell(4,-1),Cell(-4,0),Cell(4,0),Cell(-4,1),Cell(4,1),Cell(-3,2),Cell(3,2),Cell(-3,3),Cell(-2,3),Cell(2,3),Cell(3,3),Cell(-1,4),Cell(0,4),Cell(1,4),
	Cell(-1,-5),Cell(0,-5),Cell(1,-5),Cell(-3,-4),Cell(-2,-4),Cell(2,-4),Cell(3,-4),Cell(-4,-3),Cell(4,-3),Cell(-4,-2),Cell(4,-2),Cell(-5,-1),Cell(5,-1),Cell(-5,0),Cell(5,0),Cell(-5,1),Cell(5,1),Cell(-4,2),Cell(4,2),Cell(-4,3),Cell(4,3),Cell(-3,4),Cell(-2,4),Cell(2,4),Cell(3,4),Cell(-1,5),Cell(0,5),Cell(1,5),
	Cell(-1,-6),Cell(0,-6),Cell(1,-6),Cell(-3,-5),Cell(-2,-5),Cell(2,-5),Cell(3,-5),Cell(-4,-4),Cell(4,-4),Cell(-5,-3),Cell(5,-3),Cell(-5,-2),Cell(5,-2),Cell(-6,-1),Cell(6,-1),Cell(-6,0),Cell(6,0),Cell(-6,1),Cell(6,1),Cell(-5,2),Cell(5,2),Cell(-5,3),Cell(5,3),Cell(-4,4),Cell(4,4),Cell(-3,5),Cell(-2,5),Cell(2,5),Cell(3,5),Cell(-1,6),Cell(0,6),Cell(1,6),
	Cell(-1,-7),Cell(0,-7),Cell(1,-7),Cell(-3,-6),Cell(-2,-6),Cell(2,-6),Cell(3,-6),Cell(-5,-5),Cell(-4,-5),Cell(4,-5),Cell(5,-5),Cell(-5,-4),Cell(5,-4),Cell(-6,-3),Cell(6,-3),Cell(-6,-2),Cell(6,-2),Cell(-7,-1),Cell(7,-1),Cell(-7,0),Cell(7,0),Cell(-7,1),Cell(7,1),Cell(-6,2),Cell(6,2),Cell(-6,3),Cell(6,3),Cell(-5,4),Cell(5,4),Cell(-5,5),Cell(-4,5),Cell(4,5),Cell(5,5),Cell(-3,6),Cell(-2,6),Cell(2,6),Cell(3,6),Cell(-1,7),Cell(0,7),Cell(1,7),
	Cell(-1,-8),Cell(0,-8),Cell(1,-8),Cell(-3,-7),Cell(-2,-7),Cell(2,-7),Cell(3,-7),Cell(-5,-6),Cell(-4,-6),Cell(4,-6),Cell(5,-6),Cell(-6,-5),Cell(6,-5),Cell(-6,-4),Cell(6,-4),Cell(-7,-3),Cell(7,-3),Cell(-7,-2),Cell(7,-2),Cell(-8,-1),Cell(8,-1),Cell(-8,0),Cell(8,0),Cell(-8,1),Cell(8,1),Cell(-7,2),Cell(7,2),Cell(-7,3),Cell(7,3),Cell(-6,4),Cell(6,4),Cell(-6,5),Cell(6,5),Cell(-5,6),Cell(-4,6),Cell(4,6),Cell(5,6),Cell(-3,7),Cell(-2,7),Cell(2,7),Cell(3,7),Cell(-1,8),Cell(0,8),Cell(1,8),
	Cell(-1,-9),Cell(0,-9),Cell(1,-9),Cell(-3,-8),Cell(-2,-8),Cell(2,-8),Cell(3,-8),Cell(-5,-7),Cell(-4,-7),Cell(4,-7),Cell(5,-7),Cell(-6,-6),Cell(6,-6),Cell(-7,-5),Cell(7,-5),Cell(-7,-4),Cell(7,-4),Cell(-8,-3),Cell(8,-3),Cell(-8,-2),Cell(8,-2),Cell(-9,-1),Cell(9,-1),Cell(-9,0),Cell(9,0),Cell(-9,1),Cell(9,1),Cell(-8,2),Cell(8,2),Cell(-8,3),Cell(8,3),Cell(-7,4),Cell(7,4),Cell(-7,5),Cell(7,5),Cell(-6,6),Cell(6,6),Cell(-5,7),Cell(-4,7),Cell(4,7),Cell(5,7),Cell(-3,8),Cell(-2,8),Cell(2,8),Cell(3,8),Cell(-1,9),Cell(0,9),Cell(1,9),
	Cell(-1,-10),Cell(0,-10),Cell(1,-10),Cell(-3,-9),Cell(-2,-9),Cell(2,-9),Cell(3,-9),Cell(-5,-8),Cell(-4,-8),Cell(4,-8),Cell(5,-8),Cell(-7,-7),Cell(-6,-7),Cell(6,-7),Cell(7,-7),Cell(-7,-6),Cell(7,-6),Cell(-8,-5),Cell(8,-5),Cell(-8,-4),Cell(8,-4),Cell(-9,-3),Cell(9,-3),Cell(-9,-2),Cell(9,-2),Cell(-10,-1),Cell(10,-1),Cell(-10,0),Cell(10,0),Cell(-10,1),Cell(10,1),Cell(-9,2),Cell(9,2),Cell(-9,3),Cell(9,3),Cell(-8,4),Cell(8,4),Cell(-8,5),Cell(8,5),Cell(-7,6),Cell(7,6),Cell(-7,7),Cell(-6,7),Cell(6,7),Cell(7,7),Cell(-5,8),Cell(-4,8),Cell(4,8),Cell(5,8),Cell(-3,9),Cell(-2,9),Cell(2,9),Cell(3,9),Cell(-1,10),Cell(0,10),Cell(1,10),
	Cell(0,11),Cell(0,-11),Cell(-1,11),Cell(1,11),Cell(-1,-11),Cell(1,-11),Cell(-2,11),Cell(2,11),Cell(-2,-11),Cell(2,-11),Cell(-3,11),Cell(3,11),Cell(-3,-11),Cell(-3,11),Cell(-4,9),Cell(4,9),Cell(-4,-9),Cell(4,-9),Cell(-5,9),Cell(5,9),Cell(-5,-9),Cell(5,-9),Cell(-6,8),Cell(6,8),Cell(-6,-8),Cell(6,-8),Cell(-7,8),Cell(7,8),Cell(-7,-8),Cell(7,-8),Cell(-8,7),Cell(8,7),Cell(-8,-7),Cell(8,-7),Cell(-8,6),Cell(8,6),Cell(-8,-6),Cell(8,-6),Cell(-9,5),Cell(9,5),Cell(-9,-5),Cell(9,-5),Cell(-9,4),Cell(9,4),Cell(-9,-4),Cell(9,-4),Cell(-10,3),Cell(10,3),Cell(-10,-3),Cell(10,-3),Cell(-10,2),Cell(10,2),Cell(-10,-2),Cell(10,-2),Cell(-11,1),Cell(11,1),Cell(-11,-1),Cell(11,-1),Cell(11,0),Cell(-11,0)
};
}

// SYNTHETIC: GAMEMD 0x005638C0 SYMBOL
// _$E218
// SYNTHETIC: GAMEMD 0x005638D0 SYMBOL
// _$E217
Cell const MapClass::OcclusionOffset[] = {
	Cell(0,0),
	Cell(-1,1),Cell(0,1),Cell(1,1),Cell(1,0),Cell(-1,0),Cell(1,-1),Cell(0,-1),Cell(-1,-1),
	Cell(1,1),Cell(0,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,0),Cell(-1,0),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(0,-1),Cell(-1,-1),
	Cell(0,1),Cell(0,1),Cell(0,1),Cell(1,1),Cell(-1,1),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,-1),Cell(-1,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),
	Cell(0,1),Cell(0,1),Cell(0,1),Cell(1,1),Cell(1,1),Cell(-1,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(1,-1),Cell(-1,-1),Cell(-1,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),
	Cell(0,1),Cell(0,1),Cell(0,1),Cell(1,1),Cell(1,1),Cell(-1,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(1,-1),Cell(-1,-1),Cell(-1,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),
	Cell(0,1),Cell(0,1),Cell(0,1),Cell(1,1),Cell(0,1),Cell(0,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,0),Cell(1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(0,-1),Cell(0,-1),Cell(-1,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),
	Cell(0,1),Cell(0,1),Cell(0,1),Cell(1,1),Cell(0,1),Cell(0,1),Cell(-1,1),Cell(1,1),Cell(1,1),Cell(-1,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(1,-1),Cell(-1,-1),Cell(-1,-1),Cell(1,-1),Cell(0,-1),Cell(0,-1),Cell(-1,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),
	Cell(0,1),Cell(0,1),Cell(0,1),Cell(0,1),Cell(0,1),Cell(0,1),Cell(0,1),Cell(1,1),Cell(1,1),Cell(-1,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(1,-1),Cell(-1,-1),Cell(-1,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),
	Cell(0,1),Cell(0,1),Cell(0,1),Cell(0,1),Cell(0,1),Cell(0,1),Cell(0,1),Cell(1,1),Cell(1,1),Cell(-1,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(1,-1),Cell(-1,-1),Cell(-1,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),
	Cell(0,1),Cell(0,1),Cell(0,1),Cell(0,1),Cell(0,1),Cell(0,1),Cell(0,1),Cell(1,1),Cell(1,1),Cell(-1,1),Cell(-1,1),Cell(1,1),Cell(1,1),Cell(-1,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,1),Cell(-1,1),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,0),Cell(-1,0),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(-1,-1),Cell(1,-1),Cell(1,-1),Cell(-1,-1),Cell(-1,-1),Cell(1,-1),Cell(1,-1),Cell(-1,-1),Cell(-1,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1),Cell(0,-1)
};

// SYNTHETIC: GAMEMD 0x00565060 SYMBOL
// _$E223
// SYNTHETIC: GAMEMD 0x00565080 SYMBOL
// _$E221
CellClass InvalidCell;

// FUNCTION: GAMEMD 0x00565090
MapClass::MapClass(void)
{
	MaxLevel = 13;
}

// FUNCTION: GAMEMD 0x00565190
MapClass::MapClass(NoInitClass const & x) :
	BASECLASS(x),
	unknown_10(false),
	ZoneAdjacency(NULL),
	ZoneConnections(),
	PendingBridgeCells(),
	Array(x),
	Crates(),
	TaggedCells()
{
	int i;

	for (i = 0; i < MZONE_COUNT; i++) {
		Zones[i] = NULL;
	}
	for (i = 0; i < SUBZONE_COUNT; i++) {
		SubzoneConnectionHashTable[i] = NULL;
	}
	for (i = 0; i < SUBZONE_COUNT; i++) {
		SubzoneTracking[i].Clear();
		SubzoneConnectionHashTable[i] = NULL;
	}
	ZoneAdjacency = NULL;
}

// FUNCTION: GAMEMD 0x005652C0
MapClass::~MapClass(void)
{
	VeinholeMonsterClass::Reset();
	VeinholeMonsterClass::Clear_Global_Data();
	TiberiumClass::Deinit_Tiberium_Spread_System();
	TiberiumClass::Deinit_Tiberium_Growth_System();

	if (CellZones != NULL) {
		delete [] CellZones;
		CellZones = NULL;
	}

	if (ZoneAdjacency != NULL) {
		delete ZoneAdjacency;
		ZoneAdjacency = NULL;
	}

	if (CellSubzones != NULL) {
		delete [] CellSubzones;
		CellSubzones = NULL;
	}

	for (int i = 0; i < SUBZONE_COUNT; i++) {
		if (SubzoneConnectionHashTable[i] != NULL)  {
			delete SubzoneConnectionHashTable[i];
			SubzoneConnectionHashTable[i] = NULL;
		}
	}
}

// FUNCTION: GAMEMD 0x00565470
Point2D MapClass::PlayRect_To_Cell_Point(Point2D const & point) const
{
	int x = ((point.Y + 1) >> 1) + point.X;
	int y = ((point.Y >> 1) - point.X) + PlayRect.Width;
	return(Point2D(x, y));
}

// FUNCTION: GAMEMD 0x005654A0
Point2D MapClass::LocalRect_To_Cell_Point(Point2D const & point) const
{
	return(PlayRect_To_Cell_Point(point + LocalRect.Top_Left()));
}

// FUNCTION: GAMEMD 0x005654E0
Point2D MapClass::Cell_To_PlayRect_Point(Point2D const & point) const
{
	int px = point.X;
	int py = point.Y;
	int w = PlayRect.Width;

	int d;
	if ((w & 1) != 0) {
		d = px - py + 1;
	} else {
		d = px - py;
	}
	int x = w / 2 + (d >> 1);
	int y = px + py - w;
	return(Point2D(x, y));
}

// FUNCTION: GAMEMD 0x00565520
Point2D MapClass::Cell_To_LocalRect_Point(Point2D const & point) const
{
	return(Cell_To_PlayRect_Point(point) - LocalRect.Top_Left());
}

// FUNCTION: GAMEMD 0x00565580
Cell MapClass::PlayRect_To_Cell(Cell const & cell)
{
	Point2D pt = PlayRect_To_Cell_Point(Point2D(cell.X, cell.Y));
	return(Cell(pt.X, pt.Y));
}

// FUNCTION: GAMEMD 0x005655C0
Cell MapClass::LocalRect_To_Cell(Cell const & cell)
{
	Point2D pt = LocalRect_To_Cell_Point(Point2D(cell.X, cell.Y));
	return(Cell(pt.X, pt.Y));
}

// FUNCTION: GAMEMD 0x00565610
Cell MapClass::Cell_To_PlayRect(Cell const & cell)
{
	Point2D pt = Cell_To_PlayRect_Point(Point2D(cell.X, cell.Y));
	return(Cell(pt.X, pt.Y));
}

// FUNCTION: GAMEMD 0x00565660
Cell MapClass::Cell_To_LocalRect(Cell const & cell)
{
	Point2D pt = Cell_To_LocalRect_Point(Point2D(cell.X, cell.Y));
	return(Cell(pt.X, pt.Y));
}

// FUNCTION: GAMEMD 0x005656D0
LONG STDMETHODCALLTYPE MapClass::Is_Visible(CellStruct cell)
{
	return((*this)[cell].IsMapped);
}

// FUNCTION: GAMEMD 0x00565730
CellClass & MapClass::operator[](Coord const & coord) const
{
	int x = coord.X / CELL_LEPTON_W;
	int y = coord.Y / CELL_LEPTON_H;

	int cellnum = x + y * MAP_CELL_H;

	if (cellnum >= 0 && cellnum < Array.Length() && Array[cellnum] != NULL) {
		return(*Array[cellnum]);
	}

	InvalidCell.CellID = Cell(x, y);
	return(InvalidCell);
}

// FUNCTION: GAMEMD 0x005657A0
CellClass & MapClass::operator[](Cell const & cell) const
{
	int cellnum = cell.X + cell.Y * MAP_CELL_H;

	if (cellnum >= 0 && cellnum < MAP_CELL_TOTAL && Array[cellnum] != NULL) {
		return(*Array[cellnum]);
	}

	InvalidCell.CellID = cell;
	return(InvalidCell);
}

// FUNCTION: GAMEMD 0x005657E0
bool MapClass::Is_Valid(Cell const & cell)
{
	int cellnum = cell.X + cell.Y * MAP_CELL_H;

	if (Array[cellnum] != NULL) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00565800
void MapClass::One_Time(void)
{
	BASECLASS::One_Time();

	XSize = MAP_CELL_W;
	YSize = MAP_CELL_H;
	Size = XSize * YSize;

	Alloc_Cells();

	if (ZoneAdjacency == NULL) {
		ZoneAdjacency = new ZONE_PAIR_HASH_SET(20, 256, SubzoneHash);
	}

	int i;
	for (i = 0; i < ARRAY_SIZE(SubzoneTracking); i++) {
		SubzoneTracking[i].Clear();
		SubzoneConnectionHashTable[i] = new SUBZONE_CONNECTION_HASH_SET(20, 256, SubzoneHash);
	}

	for (i = 0; i < MZONE_COUNT; i++) {
		Zones[i] = NULL;
	}
}

// FUNCTION: GAMEMD 0x005659F0
void MapClass::Init_Clear(void)
{
	DebugString("MapClass::Init_Clear entry\n");
	Call_Back();
	DepthBuffer->Fill(0xFFFF);
	AlphaBuffer->Fill(127);
	Call_Back();
	BASECLASS::Init_Clear();
	Call_Back();
	for (int index = 0; index < ARRAY_SIZE(Crates); index++) {
		Crates[index].Init();
	}
	MaxLevel = 13;
	Redraws = 0;
	DebugString("MapClass::Init_Clear done\n");
}

// FUNCTION: GAMEMD 0x00565AA0
void MapClass::Alloc_Cells(void)
{
	new (&Array) VectorClass<CellClass *>;
	Array.Resize(Size);

	for (int i = 0; i < Size; i++) {
		Array[i] = NULL;
	}
}

// FUNCTION: GAMEMD 0x00565B00
void MapClass::Free_Cells(void)
{
	int i;

	for (i = 0; i < Array.Length(); i++) {
		CellClass * cptr = Array[i];
		if (cptr != NULL) {
			cptr->BridgeDeckCell = NULL;
			cptr->UnusedCell = 0;
		}
	}

	for (i = 0; i < Array.Length(); i++) {
		if (Array[i] != NULL) {
			delete Array[i];
			Array[i] = NULL;
		}
	}

	IsometricTileTypeClass::Free_Unused_Drawers(0, true);

	if (Array.Length() < MAP_CELL_TOTAL) {
		Array.Resize(MAP_CELL_TOTAL);
		for (i = 0; i < Array.Length(); i++) {
			Array[i] = NULL;
		}
	}
}

// FUNCTION: GAMEMD 0x00565BC0
void MapClass::Init_Cells(void)
{
	TotalValue = 0;
	for (int y = 0; y < MAP_CELL_H; y++) {
		for (int x = 0; x < MAP_CELL_W; x++) {
			int cellnum = x + y * MAP_CELL_H;
			if (cellnum < Array.Length() && Array[cellnum] != NULL) {
				new (Array[cellnum]) CellClass;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00565C10
void MapClass::Set_Map_Dimensions(Rect const & rect, bool reset_cells, int cell_height, bool refresh_map)
{
	int i = 0;

	int w = PlayRect.Width;
	CellClass *cptr;
	CellClass *cells = NULL;
	CellClass *cells_base = NULL;
	int h = 2 * Map.PlayRect.Height + 8;

	Cell cell(CELL_NONE);

	for (i = 0; i < Objects.Count(); i++) {
		Objects[i]->Mark(MARK_UP);
	}

	for (i = 0; i < Array.Length(); i++) {
		if (!In_Radar(Cell(i % MAP_CELL_W, i / MAP_CELL_H))) {
			CellClass *c = Array[i];
			if (c != NULL) {
				c->Height = cell_height;
			}
		}
	}

	int cellcount = 0;

	if (!reset_cells) {
		cells = (CellClass *) new char[sizeof(CellClass) * w * h];
		cells_base = cells;
		Reset_Iterator();
		cptr = Iterate();
		cell = cptr->CellID;
		while (cptr != NULL) {
			cells[cellcount] = *cptr;
			cells[cellcount].BridgeDeckCell = NULL;
			cells[cellcount].UnusedCell = NULL;
			cptr = Iterate();
			cellcount++;
		}
	}

	PlayRect = rect;
	PlayRect.X = 0;
	PlayRect.Y = 0;

	if (PlayRect.Width > 63 || PlayRect.Height > 63) {
		Map.Set_Radar_Scale(2);
	}

	MapRegionClass::MapStartDiagonal = Map.PlayRect.Width;
	MapRegionClass::MapEndDiagonal = Map.PlayRect.Width + 2 * Map.PlayRect.Height;

	MapRect.X = 1;
	MapRect.Y = 1;
	int msize = rect.Height + rect.Width - 1;
	MapRect.Width = msize;
	MapRect.Height = msize;

	for (int y = 0; y < 2 * MapRect.Height + 2; y++) {
		for (int x = 0; x < MapRect.Width + 2; x++) {
			Cell cell(x, y);
			if (In_Radar(cell)) {
				int idx = (MAP_CELL_H * y) + x;
				if (Array[idx] == NULL) {
					CellClass *cc = new CellClass;
					cc->Set_CellID(cell);
					Array[idx] = cc;
				} else {
					CellClass *c = new(Array[idx]) CellClass;
					c->Set_CellID(cell);
				}
				Array[idx]->Height = cell_height;
			}
		}
	}

	bool freshcalled = false;
	if (!reset_cells) {
		Reset_Iterator();
		Cell icell = Iterate()->Fetch_CellID();
		Cell offset = Cell((icell - cell) - Cell(rect.Y + rect.X, rect.Y - rect.X));

		for (int j = 0; j < cellcount; j++) {
			CellClass & saved = cells_base[j];
			Cell scell = saved.Fetch_CellID();
			Cell shifted = Cell(scell + offset);

			CellClass *c = &(*this)[shifted];

			Cell dcell = c->Fetch_CellID();
			if (c != NULL) {
				*c = saved;
				c->Set_CellID(dcell);
			}

		}

		Reset_Iterator();
		cptr = Iterate();
		while (cptr != NULL) {

			Cell c = cptr->Fetch_CellID();

			if (c.X + c.Y < PlayRect.Width - 2 * rect.Y + 1 ||
				c.Y - c.X > PlayRect.Width + 2 * rect.X - 1 ||
				c.X + c.Y > PlayRect.Width + 2 * (h + PlayRect.Height - rect.Y - Map.PlayRect.Height) ||
				c.X - c.Y > PlayRect.Width + 2 * (w - rect.X - Map.PlayRect.Width) - 1) {

				int cellindex = c.X + c.Y * MAP_CELL_W;

				delete Array[cellindex];
				Array[cellindex] = new CellClass;
				Array[cellindex]->Set_CellID(c);
				Array[cellindex]->ITType = ISOTILE_NONE;
				Array[cellindex]->SubTile = 0;
				Array[cellindex]->Ramp = 0;
				Array[cellindex]->Overlay = OVERLAY_NONE;
				Array[cellindex]->Height = cell_height;
			}
			cptr = Iterate();
		}

		for (i = 0; i < WAYPT_COUNT; i++) {
			if (Scen->Is_Valid_Waypoint(i)) {
				Scen->Set_Waypoint(i, Scen->Get_Waypoint_Cell(i) + offset);
			}
		}

		for (i = 0; i < Tubes.Count(); i++) {
			TubeClass *tube = Tubes[i];
			tube->Shift(offset);
		}

		Coord coord = Coord(offset, 0) - Coord(CELL_LEPTON_W / 2, CELL_LEPTON_H / 2, 0);

		for (i = 0; i < Objects.Count(); i++) {
			ObjectClass *obj = Objects[i];
			if (obj->RTTI != RTTI_ANIM) {
				obj->Set_Coord(obj->Get_Coord() + coord);
			}
		}

		for (i = Houses.Count() - 1; i >= 0; i--) {
			Houses[i]->Shift_Base_Nodes(offset);
		}

		for (i = 0; i < Anims.Count(); i++) {
			AnimClass *anim = Anims[i];
			if (anim->OwnerObject == NULL) {
				anim->Set_Coord(coord + anim->Get_Coord());
			}
		}

		ScenarioInit++;

		for (i = 0; i < Objects.Count(); i++) {
			if (Objects[i]->RTTI != RTTI_PARTICLESYSTEM || ((ParticleSystemClass *)Objects[i])->Class->Behaves_Like() != PSYS_BEHAVIOR_GAS) {
				Cell cell = Objects[i]->PositionCell;
				const Cell *list = Objects[i]->Occupy_List();
				while (*list != REFRESH_EOL) {
					Cell ncell = cell + *list;
					if (!In_Radar(ncell)) {
						Objects[i]->Limbo();
						delete Objects[i];
						i--;
						break;
					}
					list++;
				}
			}
		}

		ScenarioInit--;

		for (i = 0; i < Array.Length(); i++) {
			CellClass *c1 = Array[i];
			CellClass **c2 = &Array[i];
			if (c1 != NULL) {
				if (!In_Radar(Cell(i % MAP_CELL_W, i / MAP_CELL_H))) {
					*c2 = NULL;
					delete c1;
				}
			}
		}

		Reset_Iterator();
		cptr = Iterate();
		while (cptr != NULL) {
			if (cptr->IsBridgeDeck && cptr->BridgeDeckCell == NULL) {
				FacingType facing = cptr->IsBridgeEastWest ? FACING_N : FACING_E;
				if (!cptr->Is_Overlay_Bridge()) {
					cptr->Set_Under_Rail_Bridge(facing);
				} else {
					cptr->Set_Under_Bridge(facing);
				}
			}
			cptr = Iterate();
		}

		if (refresh_map) {
			Fresh_Map();
			freshcalled = true;
		}

		for (i = 0; i < Objects.Count(); i++) {
			Objects[i]->Mark(MARK_DOWN);
		}

		Map.Flag_To_Redraw(GS_REDRAW_ALL);

	}

	if (!freshcalled && refresh_map) {
		Fresh_Map();
	}

	new(&InvalidCell) CellClass;
	operator delete(cells);
}

// FUNCTION: GAMEMD 0x00567110
void MapClass::Fresh_Map(void)
{
	int i;

	if (CellZones != NULL) {
		delete [] CellZones;
		CellZones = NULL;
	}
	if (CellSubzones != NULL) {
		delete [] CellSubzones;
		CellSubzones = NULL;
	}

	CellZoneCount = (PlayRect.Width + PlayRect.Height + 1) * (PlayRect.Width + PlayRect.Height + 1);

	CellZones = new CellZoneStruct[CellZoneCount];
	CellSubzones = new CellSubzoneStruct[CellZoneCount];

	Search.Update_Map_Dimensions(PlayRect);

	for (i = 0; i < SUBZONE_COUNT; i++) {
		int v = (1 << (i + 1));
		SubzoneTracking[i].Set_Growth_Step((4 * PlayRect.Width * PlayRect.Height) / (v * v));
	}

	Overpass();
	Compute_Zone_Connections();
	Zone_Reset();
	for (int index = SUBZONE_COUNT - 1; index >= 0; index--) {
		SubzoneTracking[index].Clear();
		Reset_Subzone(index);
	}
	Search.Reset();
}

// FUNCTION: GAMEMD 0x00567230
void MapClass::Set_Local_Dimensions(Rect const & size)
{
	LocalRect = Intersect(size, PlayRect);
	LocalRect.X = MAX(LocalRect.X, 2);
	LocalRect.Y = MAX(LocalRect.Y, 2);
	LocalRect.Width = MIN(LocalRect.Width, PlayRect.Width - LocalRect.X - 2);
	LocalRect.Height = MIN(LocalRect.Height, PlayRect.Height - LocalRect.Y - (2 * 3));

	Map.Flag_To_Redraw(GS_REDRAW_ALL);
	for (int i = 0; i < Technos.Count(); i++) {
		TechnoClass * t = Technos[i];
		bool was = t->IsInPlayfield;
		t->IsInPlayfield = In_Local_Radar(t->PositionCell);
		if (!was && t->IsInPlayfield && t->House->Is_Player_Control() && t->RTTI != RTTI_BUILDING && t->IsActive && !t->IsInLimbo) {
			t->Look();
		}
	}
}

// FUNCTION: GAMEMD 0x00567370
void MapClass::RevealArea0(int, int, Coord * coord, int sightrange, HouseClass * house, bool incremental, bool dont_map, bool unfog, bool byheight)
{
	RevealArea1(coord, sightrange, house, incremental, dont_map, unfog, byheight, true);
}

// FUNCTION: GAMEMD 0x005673A0
void MapClass::RevealArea1(Coord * xcoord, int sightrange, HouseClass * house, bool incremental, bool dont_map, bool unfog, bool byheight, bool increase)
{
	int cell_height = xcoord->Z / LEVEL_LEPTON_H;

	Coord coord = *xcoord;
	coord.X = coord.X + (Tactical::Z_Lepton_To_Pixel(coord.Z) / -ISO_TILE_PIXEL_H) * CELL_LEPTON;
	coord.Y = coord.Y + (Tactical::Z_Lepton_To_Pixel(coord.Z) / -ISO_TILE_PIXEL_H) * CELL_LEPTON;

	Cell cell = coord.As_Cell();
	Cell hoffset = cell - xcoord->As_Cell() - Cell(2, 2);

	if (!In_Radar(cell)) return;
	if (!sightrange) return;
	if (sightrange >= 11 || sightrange > 10) {
		sightrange = 10;
	}

	int xx = cell.X;
	int count = MapClass::RadiusCount[sightrange];
	Cell const * ptr = &Unsorted::CellSpreadTable[0];
	Cell const * ptr2 = &OcclusionOffset[0];
	if (!Rule->IsRevealByHeight && incremental) {
		if (sightrange > 2) {
			ptr += MapClass::RadiusCount[sightrange - 3];
			ptr2 += MapClass::RadiusCount[sightrange - 3];
			count -= MapClass::RadiusCount[sightrange - 3];
		}
	}
	ptr2--;

	if (house != NULL && PlayerPtr != NULL) {
		if (house != PlayerPtr) {
			if ((house->RadarSpied & (1 << PlayerPtr->Class->House)) != 0) {
				house = PlayerPtr;
			}
		}
		if (house != PlayerPtr) {
			if (house->Is_Ally(PlayerPtr) && Rule->IsAllyReveal) {
				house = PlayerPtr;
			}
		}
	}

	if (house != PlayerPtr) {
		return;
	}

	bool edge = (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) && Session.MPGameMode != NULL && !Session.MPGameMode->IsCooperative();

	while (count--) {
		Cell newcell;
		newcell = cell + *ptr++;
		ptr2++;

		if (!In_Radar(newcell)) continue;
		if (abs(newcell.X - xx) > sightrange) continue;
		if (Distance(newcell, cell) > sightrange) continue;

		CellClass * cellptr = &(*this)[newcell];
		if (byheight && Rule->IsRevealByHeight) {
			Cell offcell;
			offcell.X = newcell.X - hoffset.X;
			offcell.Y = newcell.Y - hoffset.Y;
			if (Map[*ptr2 + offcell].Height > cell_height + 3) continue;
		}

		int cx = cellptr->CellID.X;
		int cy = cellptr->CellID.Y;
		cellptr->IsToFog = false;
		if (edge) {
			if (cx == 7) {
				if (cy == PlayRect.Width + 5) continue;
			} else if (cx == 13) {
				if (cy == PlayRect.Width + 11) continue;
			}
			if (cx == PlayRect.Height + 13) {
				if (cy == PlayRect.Width + PlayRect.Height - 15) continue;
			}
		}
		if (unfog) {
			if ((!cellptr->IsFogVisible || !cellptr->IsFogMapped) && cellptr->IsMapped) {
				Map.Fog_Map_Cell(newcell, house);
			}
		} else {
			if ((!cellptr->IsMapped || !cellptr->IsVisible || !cellptr->IsFogVisible || !cellptr->IsFogMapped) && !dont_map) {
				if (increase) {
					Map.RevealFogShroud(newcell, house, false);
				} else {
					cellptr->Unshroud();
				}
			}
		}
	}
	RevealArea3(coord, 0, sightrange + 3, false);
}

// FUNCTION: GAMEMD 0x005678E0
void MapClass::Sight_From(Coord * xcoord, int sightrange, HouseClass * house, bool incremental, bool dont_map, bool unfog, bool byheight, bool increase)
{
	int cell_height = xcoord->Z / LEVEL_LEPTON_H;

	Coord coord = *xcoord;
	coord.X = coord.X + (Tactical::Z_Lepton_To_Pixel(coord.Z) / -ISO_TILE_PIXEL_H) * CELL_LEPTON;
	coord.Y = coord.Y + (Tactical::Z_Lepton_To_Pixel(coord.Z) / -ISO_TILE_PIXEL_H) * CELL_LEPTON;

	Cell cell = coord.As_Cell();
	Cell hoffset = cell - xcoord->As_Cell() - Cell(2, 2);

	bool edge = (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) && Session.MPGameMode != NULL && !Session.MPGameMode->IsCooperative();

	if (!In_Radar(cell)) return;
	if (!sightrange) return;
	if (sightrange >= 11 || sightrange > 10) {
		sightrange = 10;
	}

	int count = RadiusCount[sightrange];
	Cell const * ptr = &Unsorted::CellSpreadTable[0];
	Cell const * ptr2 = &OcclusionOffset[0];
	if (!Rule->IsRevealByHeight && incremental) {
		if (sightrange > 2) {
			ptr += RadiusCount[sightrange - 3];
			ptr2 += RadiusCount[sightrange - 3];
			count -= RadiusCount[sightrange - 3];
		}
	}
	ptr2--;

	if (house != NULL && PlayerPtr != NULL) {
		if (house != PlayerPtr) {
			if ((house->RadarSpied & (1 << PlayerPtr->Class->House)) != 0) {
				house = PlayerPtr;
			}
		}
		if (house != PlayerPtr) {
			if (house->Is_Ally(PlayerPtr) && Rule->IsAllyReveal) {
				house = PlayerPtr;
			}
		}
	}

	if (house != PlayerPtr) {
		return;
	}

	while (count--) {
		Cell newcell;
		ptr2++;
		newcell = cell + *ptr++;

		if (!In_Radar(newcell)) continue;
		if (abs(newcell.X - cell.X) > sightrange) continue;
		if (Distance(newcell, cell) > sightrange) continue;

		CellClass * cellptr = &(*this)[newcell];
		if (byheight && Rule->IsRevealByHeight) {
			Cell offcell;
			offcell.X = newcell.X - hoffset.X;
			offcell.Y = newcell.Y - hoffset.Y;
			if (Map[*ptr2 + offcell].Height > cell_height + 3) continue;
		}

		int cx = cellptr->CellID.X;
		int cy = cellptr->CellID.Y;
		cellptr->IsToFog = false;
		if (unfog) {
			if (cellptr->IsFogVisible && cellptr->IsFogMapped) continue;
			if (!cellptr->IsMapped) continue;
			Map.Fog_Map_Cell(newcell, house);
		} else {
			if (edge) {
				if (cx == 7) {
					if (cy == PlayRect.Width + 5) continue;
				} else if (cx == 13) {
					if (cy == PlayRect.Width + 11) continue;
				}
				if (cx == PlayRect.Height + 13) {
					if (cy == PlayRect.Width + PlayRect.Height - 15) continue;
				}
			}
			Map.RevealFogShroud(newcell, house, increase);
		}
	}
}


// FUNCTION: GAMEMD 0x00567DA0
void MapClass::RevealArea3(Coord const & coord, int height, int radius, int skipreveal)
{
	if (radius > 11) {
		radius = 11;
	} else if (radius < 3) {
		radius = 3;
	}

	if (height < 0) {
		height = 0;
	} else if (height > 8) {
		height = 8;
	}
	int count = height == 0 ? RadiusCount[radius] : RadiusCount[radius] - RadiusCount[height - 1];

	if (!skipreveal) {
		Coord c = coord;
		c.X += (Tactical::Z_Lepton_To_Pixel(c.Z) / -ISO_TILE_PIXEL_H) * CELL_LEPTON;
		c.Y += (Tactical::Z_Lepton_To_Pixel(c.Z) / -ISO_TILE_PIXEL_H) * CELL_LEPTON;
		Cell center = c.As_Cell();
		Cell const * ptr = Unsorted::CellSpreadTable;
		if (height != 0) {
			ptr += RadiusCount[height - 1];
		}
		while (count--) {
			Cell cell = *ptr++ + center;
			CellClass * cptr = &(*this)[cell];
			char occ = TacticalMap->Cell_Shadow(cell, false);
			if (occ != cptr->ShadowFrame) {
				cptr->ShadowFrame = occ;
				cptr->VisibilityChanged = true;
				TacticalMap->Flag_Cell(*cptr);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00567F70
void MapClass::Shroud_Gap_Area(Coord const & coord, int radius)
{
	Coord c = coord;
	c.X += (Tactical::Z_Lepton_To_Pixel(c.Z) / -ISO_TILE_PIXEL_H) * CELL_LEPTON_W;
	c.Y += (Tactical::Z_Lepton_To_Pixel(c.Z) / -ISO_TILE_PIXEL_H) * CELL_LEPTON_H;
	Cell center = c.As_Cell();

	for (int dx = -2 - radius; dx < radius + 2; dx++) {
		for (int dy = -2 - radius; dy < radius + 2; dy++) {
			if (dx * dx + dy * dy < (radius + 1) * (radius + 1)) {
				Cell cell = center + Cell(dx, dy);
				if (Map[cell].ShroudCounter == 0) {
					Map[cell].ShroudCounter = 1;
					Map[cell].IsMapped = false;
					Map[cell].IsVisible = false;
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00568140
void MapClass::Unshroud_Gap_Area(Coord const & coord, int radius)
{
	Coord c = coord;
	c.X += (Tactical::Z_Lepton_To_Pixel(c.Z) / -ISO_TILE_PIXEL_H) * CELL_LEPTON_W;
	c.Y += (Tactical::Z_Lepton_To_Pixel(c.Z) / -ISO_TILE_PIXEL_H) * CELL_LEPTON_H;
	Cell center = c.As_Cell();

	for (int dx = -2 - radius; dx < radius + 2; dx++) {
		for (int dy = -2 - radius; dy < radius + 2; dy++) {
			if (dx * dx + dy * dy < (radius + 1) * (radius + 1)) {
				Cell cell = center + Cell(dx, dy);
				Map[cell].ShroudCounter = 0;
				Map[cell].GapsCoveringThisCell = 0;
				Map[cell].IsVisible = true;
				Map[cell].IsMapped = true;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00568300
bool MapClass::In_Radar(Cell const & cell) const
{
	int x = cell.X;
	int y = cell.Y;
	if ((x + y > PlayRect.Width) &&
		(x - y < PlayRect.Width) &&
		(y - x < PlayRect.Width) &&
		(x + y <= PlayRect.Width + 2 * PlayRect.Height)) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00568350
bool MapClass::In_Radar(Coord const & coord) const
{
	return(In_Radar(coord.As_Cell()));
}

// FUNCTION: GAMEMD 0x005683C0
void MapClass::Place_Down(Cell const * coords, TechnoClass * content)
{
	if (!content) return;
	Cell const * list;
	int height;
	int length = Array.Length();

	if (content->Class_Of()->IsFootprint && content->In_Which_Layer() == LAYER_GROUND) {
		Cell xlist[32];
		List_Copy(content->Occupy_List(), ARRAY_SIZE(xlist), xlist);
		for (list = xlist; *list != REFRESH_EOL; list++) {
			Cell newcell = *coords + *list;
			int cellnum = newcell.X + newcell.Y * MAP_CELL_H;
			if (cellnum >= 0 && cellnum < length && Is_Valid(newcell)) {
				(*this)[newcell].Occupy_Down(content, content->IsOnBridge);
				(*this)[newcell].Recalc_Attributes();
			}
		}

		if (content->RTTI == RTTI_BUILDING) {
			BuildingClass * building = As_Building(content);
			if (building->Class->CanHideThings) {
				height = building->Class->OccupyHeight - 1;
				if (height <= 0) height = 1;

				char seen[2048];
				memset(seen, 0, sizeof(seen));
				for (list = xlist; *list != REFRESH_EOL; list++) {
					Cell newcell = *coords + *list;
					int rx = list->X;
					int ry = list->Y;
					for (int i = height; i > 0; i--) {
						if (newcell.X < 0 || newcell.Y < 0) continue;
						if (rx < 0) rx += 16;
						if (ry < 0) ry += 16;
						if (!seen[ry * 16 + rx]) {
							seen[ry * 16 + rx] = 1;
							int cellnum = newcell.X + newcell.Y * MAP_CELL_H;
							if (cellnum >= 0 && cellnum < length && Is_Valid(newcell)) {
								CellClass & cell = (*this)[newcell];
								cell.OccupyHeightsCoveringMe++;
							}
						}
						newcell.X--;
						newcell.Y--;
						rx--;
						ry--;
					}
				}

				for (int i = 0; i < ARRAY_SIZE(building->Class->RemoveOccupy); i++) {
					if (building->Class->RemoveOccupy[i].X != 0xFFFF || building->Class->RemoveOccupy[i].Y != 0xFFFF) {
						Point2D const & offset = building->Class->RemoveOccupy[i];
						Cell newcell = *coords;
						newcell.X += offset.X;
						newcell.Y += offset.Y;
						int cellnum = newcell.X + newcell.Y * MAP_CELL_H;
						if (cellnum >= 0 && cellnum < length && Is_Valid(newcell)) {
							CellClass & cell = (*this)[newcell];
							cell.OccupyHeightsCoveringMe++;
						}
					}
					if (building->Class->AddOccupy[i].X != 0xFFFF || building->Class->AddOccupy[i].Y != 0xFFFF) {
						Point2D const & offset = building->Class->AddOccupy[i];
						Cell newcell = *coords;
						newcell.X += offset.X;
						newcell.Y += offset.Y;
						int cellnum = newcell.X + newcell.Y * MAP_CELL_H;
						if (cellnum >= 0 && cellnum < length && Is_Valid(newcell)) {
							CellClass & cell = (*this)[newcell];
							if (cell.OccupyHeightsCoveringMe) cell.OccupyHeightsCoveringMe--;
						}
					}
				}
			}
		}
	}
}


// FUNCTION: GAMEMD 0x005687F0
void MapClass::Pick_Up(Cell const * coords, TechnoClass * content)
{
	if (!content) return;
	Cell const * list;
	int height;
	int length = Array.Length();

	if (content->Class_Of()->IsFootprint && content->In_Which_Layer() == LAYER_GROUND) {
		Cell xlist[32];
		List_Copy(content->Occupy_List(), ARRAY_SIZE(xlist), xlist);
		for (list = xlist; *list != REFRESH_EOL; list++) {
			Cell newcell = *coords + *list;
			int cellnum = newcell.X + newcell.Y * MAP_CELL_H;
			if (cellnum >= 0 && cellnum < length && Is_Valid(newcell)) {
				(*this)[newcell].Occupy_Up(content, content->IsOnBridge);
				(*this)[newcell].Recalc_Attributes();
			}
		}

		if (content->RTTI == RTTI_BUILDING) {
			BuildingClass * building = As_Building(content);
			if (building->Class->CanHideThings) {
				height = building->Class->OccupyHeight - 1;
				if (height <= 0) height = 1;

				char seen[2048];
				memset(seen, 0, sizeof(seen));
				for (list = xlist; *list != REFRESH_EOL; list++) {
					Cell newcell = *coords + *list;
					int rx = list->X;
					int ry = list->Y;
					for (int i = height; i > 0; i--) {
						if (newcell.X < 0 || newcell.Y < 0) continue;
						if (rx < 0) rx += 16;
						if (ry < 0) ry += 16;
						if (!seen[ry * 16 + rx]) {
							seen[ry * 16 + rx] = 1;
							int cellnum = newcell.X + newcell.Y * MAP_CELL_H;
							if (cellnum >= 0 && cellnum < length && Is_Valid(newcell)) {
								CellClass & cell = (*this)[newcell];
								if (cell.OccupyHeightsCoveringMe) cell.OccupyHeightsCoveringMe--;
							}
						}
						newcell.X--;
						newcell.Y--;
						rx--;
						ry--;
					}
				}

				for (int i = 0; i < ARRAY_SIZE(building->Class->RemoveOccupy); i++) {
					if (building->Class->RemoveOccupy[i].X != 0xFFFF || building->Class->RemoveOccupy[i].Y != 0xFFFF) {
						Cell newcell = *coords;
						newcell.X += building->Class->RemoveOccupy[i].X;
						newcell.Y += building->Class->RemoveOccupy[i].Y;
						int cellnum = newcell.X + newcell.Y * MAP_CELL_H;
						if (cellnum >= 0 && cellnum < length && Is_Valid(newcell)) {
							CellClass & cell = (*this)[newcell];
							if (cell.OccupyHeightsCoveringMe) cell.OccupyHeightsCoveringMe--;
						}
					}
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00568BB0
int MapClass::Overpass(bool adjust)
{
	int i;
	int value = 0;

	for (i = 0; i < Anims.Count(); i++) {
		if (Anims[i]->IsToDeleteOnOverpass) {
			delete Anims[i];
			i--;
		}
	}

	Reset_Iterator();

	CellClass * iter = Iterate();
	while (iter) {
		iter->IsHorizontalLine = false;
		iter->IsVerticalLine = false;
		iter = Iterate();
	}

	Reset_Iterator();

	iter = Iterate();
	while (iter) {
		iter->UnusedCell = NULL;
		iter->Init_Drawer();
		iter->IsAnimAttached = false;

		if (iter->Tag) {
			if (iter->Tag->Is_Cross_Horizontal()) {
				for (i = 0; i < Map.MapRect.Width; i++) {
					Map[Cell(i + MapRect.X, iter->CellID.Y)].IsHorizontalLine = true;
				}
			} else if (iter->Tag->Is_Cross_Vertical()) {
				for (i = 0; i < Map.MapRect.Height; i++) {
					Map[Cell(iter->CellID.X, i + MapRect.Y)].IsVerticalLine = true;
				}
			}
		}

		if (adjust) {
			value += iter->Tiberium_Adjust(false);
		} else {
			value += iter->Tiberium_Value();
		}
		iter->Recalc_Attributes();
		if (iter->Overlay != OVERLAY_NONE) {
			if (OverlayTypes[iter->Overlay]->IsWall) {
				iter->Set_Wall_Owner();
			}
		}

		iter = Iterate();
	}
	return(value);
}

enum {
	BRIDGE_MIDDLE_OK,
	BRIDGE_MIDDLE_DAMAGED_1,
	BRIDGE_MIDDLE_DAMAGED_2,
	BRIDGE_MIDDLE_DAMAGED_3,
	BRIDGE_MIDDLE_DESTROYED
};

static inline void Destroy_Bridge_At(Cell const & cell)
{
	Map[cell].Destroy_Bridge();
}

static inline Cell Adjacent_Cell_L(Cell const &cell, FacingType facing)
{
	return (AdjacentCell[(int)facing & 7] + cell);
}

// FUNCTION: GAMEMD 0x00568E40
void MapClass::Repair_High_Bridge_Span(CellClass * cptr, FacingType dir, Rect * dirty)
{
	Cell cell = CELL_NONE;
	CellClass * cellptr = &Map[cptr->Fetch_CellID()];

	bool reset_zones = false;
	DynamicVectorClass<Cell> cells;

	int length = 1;
	while (length < 30) {
		cell = Adjacent_Cell(cellptr->Fetch_CellID(), dir);
		cellptr = &Map[cell];

		int ittype = cellptr->ITType - IsometricTileTypeClass::BridgeSet + 1;

		if (dir == FACING_E) {

			if (ittype == IsometricTileTypeClass::BridgeBottomRight1 && cellptr->SubTile == 4) {
				Set_Bridge_End_State(cell, false, false);
				reset_zones |= Register_Subzone_Connections(Adjacent_Cell(cell, FACING_W));
				break;
			}
			if (ittype == IsometricTileTypeClass::BridgeBottomRight2 && cellptr->SubTile == 4) {
				Set_Bridge_End_State(cell, false, false);
				reset_zones |= Register_Subzone_Connections(Adjacent_Cell(cell, FACING_W));
				break;
			}

			if ((ittype == IsometricTileTypeClass::BridgeMiddle1 || ittype == IsometricTileTypeClass::BridgeMiddle1 + 3 || ittype == IsometricTileTypeClass::BridgeMiddle1 + 4 || ittype == IsometricTileTypeClass::BridgeMiddle1 + 1 || ittype == IsometricTileTypeClass::BridgeMiddle1 + 2) && cellptr->SubTile == 4) {

				Set_Bridge_Middle_State(cell, IsometricTileType(IsometricTileTypeClass::BridgeMiddle1 + IsometricTileTypeClass::BridgeSet - 1), ISOTILE_INVALID, -1, false);
				reset_zones |= Register_Subzone_Connections(cell);

				if (ittype == IsometricTileTypeClass::BridgeMiddle1 + 4) {
					Map[cell].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(cell, FACING_N)].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(cell, FACING_S)].Height += BRIDGE_CELL_HEIGHT;

					for (int x = 0; x < 2; x++) {
						for (int y = -2; y < 3; y++) {
							cells.Add(Cell(cell + Cell(x, y)));
						}
					}
				}
			}

		} else if (dir == FACING_S) {

			if (ittype == IsometricTileTypeClass::BridgeBottomLeft1 && cellptr->SubTile == 2) {
				Set_Bridge_End_State(cell, false, false);
				reset_zones |= Register_Subzone_Connections(Adjacent_Cell(cell, FACING_N));
				break;
			}
			if (ittype == IsometricTileTypeClass::BridgeBottomLeft2 && cellptr->SubTile == 2) {
				Set_Bridge_End_State(cell, false, false);
				reset_zones |= Register_Subzone_Connections(Adjacent_Cell(cell, FACING_N));
				break;
			}

			if (0 != (ittype == IsometricTileTypeClass::BridgeMiddle2 || ittype == IsometricTileTypeClass::BridgeMiddle2 + 3 || ittype == IsometricTileTypeClass::BridgeMiddle2 + 4 || ittype == IsometricTileTypeClass::BridgeMiddle2 + 2 || ittype == IsometricTileTypeClass::BridgeMiddle2 + 1) && cellptr->SubTile == 2) {

				Set_Bridge_Middle_State(cell, IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle2 - 1), ISOTILE_INVALID, -1, false);
				reset_zones |= Register_Subzone_Connections(cell);

				if (ittype == IsometricTileTypeClass::BridgeMiddle2 + 4) {
					Map[cell].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(cell, FACING_E)].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(cell, FACING_W)].Height += BRIDGE_CELL_HEIGHT;

					for (int y = 0; y < 2; y++) {
						for (int x = -2; x < 3; x++) {
							cells.Add(Cell(cell + Cell(x, y)));
						}
					}
				}
			}
		}

		length++;
	}

	if (length == 30) {
		return;
	}

	cellptr = &Map[cptr->Fetch_CellID()];

	if (dirty != NULL) {
		Coord coord(cptr->Fetch_CellID());
		coord.Z = LEVEL_LEPTON_H * cptr->Height;
		Point2D point;
		TacticalMap->Coord_To_Pixel(coord, point);
		dirty->X = point.X;
		dirty->Y = point.Y;
	}

	if (length > 0) {
		int remaining = length;
		do {
			int ittype = cellptr->ITType - IsometricTileTypeClass::BridgeSet + 1;
			if ((ittype != IsometricTileTypeClass::BridgeMiddle1 || (cellptr->SubTile & 1) != 0) != false && (ittype != IsometricTileTypeClass::BridgeMiddle2 || (unsigned char)cellptr->SubTile >= 5)) {
				if (dir == FACING_E) {
					new OverlayClass(OverlayTypes[OVERLAY_BRIDGE1], cellptr->Fetch_CellID(), HOUSE_NONE);
				} else {
					new OverlayClass(OverlayTypes[OVERLAY_BRIDGE2], cellptr->Fetch_CellID(), HOUSE_NONE);
				}
			}

			cell = Adjacent_Cell(cellptr->Fetch_CellID(), dir);
			cellptr = &Map[cell];

			remaining--;
		} while (remaining != 0);
	}

	if (dirty != NULL) {
		Coord coord = Coord(cell, LEVEL_LEPTON_H * Map[cell].Height);
		Point2D point;
		TacticalMap->Coord_To_Pixel(coord, point);

		Point2D start(dirty->X, dirty->Y);
		dirty->X = min(start.X, point.X) - 64;
		dirty->Y = min(start.Y, point.Y) - 64;
		dirty->Width = abs(start.X - point.X) + 128;
		dirty->Height = abs(start.Y - point.Y) + 128;
	}

	if (reset_zones) {
		Zone_Reset();
	}

	if (cells.Count() > 0) {
		Recalc_Cells_In_List(cells);
	}
}

// FUNCTION: GAMEMD 0x00569760
void MapClass::Repair_Train_Bridge_Span(CellClass * cptr, FacingType dir, Rect * dirty)
{
	Cell cell = CELL_NONE;
	CellClass * cellptr = &Map[cptr->Fetch_CellID()];

	bool reset_zones = false;
	DynamicVectorClass<Cell> cells;

	int length = 1;
	while (length < 30) {
		cell = Adjacent_Cell(cellptr->Fetch_CellID(), dir);
		cellptr = &Map[cell];

		int ittype = cellptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1;

		if (dir == FACING_E) {

			if (ittype == IsometricTileTypeClass::BridgeBottomRight1 && cellptr->SubTile == 4) {
				Set_Bridge_End_State(cell, false, false);
				reset_zones |= Register_Subzone_Connections(Adjacent_Cell(cell, FACING_W));
				break;
			}
			if (ittype == IsometricTileTypeClass::BridgeBottomRight2 && cellptr->SubTile == 4) {
				Set_Bridge_End_State(cell, false, false);
				reset_zones |= Register_Subzone_Connections(Adjacent_Cell(cell, FACING_W));
				break;
			}

			if ((ittype == IsometricTileTypeClass::BridgeMiddle1 || ittype == IsometricTileTypeClass::BridgeMiddle1 + 3 || ittype == IsometricTileTypeClass::BridgeMiddle1 + 4 || ittype == IsometricTileTypeClass::BridgeMiddle1 + 1 || ittype == IsometricTileTypeClass::BridgeMiddle1 + 2) && cellptr->SubTile == 4) {

				Set_Bridge_Middle_State(cell, IsometricTileType(IsometricTileTypeClass::BridgeMiddle1 + IsometricTileTypeClass::TrainBridgeSet - 1), ISOTILE_INVALID, -1, false);
				reset_zones |= Register_Subzone_Connections(cell);

				if (ittype == IsometricTileTypeClass::BridgeMiddle1 + 4) {
					Map[cell].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(cell, FACING_N)].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(cell, FACING_S)].Height += BRIDGE_CELL_HEIGHT;

					for (int x = 0; x < 2; x++) {
						for (int y = -2; y < 3; y++) {
							cells.Add(Cell(cell + Cell(x, y)));
						}
					}
				}
			}

		} else if (dir == FACING_S) {

			if (ittype == IsometricTileTypeClass::BridgeBottomLeft1 && cellptr->SubTile == 2) {
				Set_Bridge_End_State(cell, false, false);
				reset_zones |= Register_Subzone_Connections(Adjacent_Cell(cell, FACING_N));
				break;
			}
			if (ittype == IsometricTileTypeClass::BridgeBottomLeft2 && cellptr->SubTile == 2) {
				Set_Bridge_End_State(cell, false, false);
				reset_zones |= Register_Subzone_Connections(Adjacent_Cell(cell, FACING_N));
				break;
			}

			if (0 != (ittype == IsometricTileTypeClass::BridgeMiddle2 || ittype == IsometricTileTypeClass::BridgeMiddle2 + 3 || ittype == IsometricTileTypeClass::BridgeMiddle2 + 4 || ittype == IsometricTileTypeClass::BridgeMiddle2 + 2 || ittype == IsometricTileTypeClass::BridgeMiddle2 + 1) && cellptr->SubTile == 2) {

				Set_Bridge_Middle_State(cell, IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle2 - 1), ISOTILE_INVALID, -1, false);
				reset_zones |= Register_Subzone_Connections(cell);

				if (ittype == IsometricTileTypeClass::BridgeMiddle2 + 4) {
					Map[cell].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(cell, FACING_E)].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(cell, FACING_W)].Height += BRIDGE_CELL_HEIGHT;

					for (int y = 0; y < 2; y++) {
						for (int x = -2; x < 3; x++) {
							cells.Add(Cell(cell + Cell(x, y)));
						}
					}
				}
			}
		}

		length++;
	}

	if (length == 30) {
		return;
	}

	cellptr = &Map[cptr->Fetch_CellID()];

	if (dirty != NULL) {
		Coord coord(cptr->Fetch_CellID());
		coord.Z = LEVEL_LEPTON_H * cptr->Height;
		Point2D point;
		TacticalMap->Coord_To_Pixel(coord, point);
		dirty->X = point.X;
		dirty->Y = point.Y;
	}

	if (length > 0) {
		int remaining = length;
		do {
			int ittype = cellptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1;
			if ((ittype != IsometricTileTypeClass::BridgeMiddle1 || (cellptr->SubTile & 1) != 0) != false && (ittype != IsometricTileTypeClass::BridgeMiddle2 || (unsigned char)cellptr->SubTile >= 5)) {
				if (dir == FACING_E) {
					new OverlayClass(OverlayTypes[OVERLAY_BRIDGEHEAD21], cellptr->Fetch_CellID(), HOUSE_NONE);
				} else {
					new OverlayClass(OverlayTypes[OVERLAY_BRIDGEHEAD22], cellptr->Fetch_CellID(), HOUSE_NONE);
				}
			}

			cell = Adjacent_Cell(cellptr->Fetch_CellID(), dir);
			cellptr = &Map[cell];

			remaining--;
		} while (remaining != 0);
	}

	if (dirty != NULL) {
		Coord coord = Coord(cell, LEVEL_LEPTON_H * Map[cell].Height);
		Point2D point;
		TacticalMap->Coord_To_Pixel(coord, point);

		Point2D start(dirty->X, dirty->Y);
		dirty->X = min(start.X, point.X) - 64;
		dirty->Y = min(start.Y, point.Y) - 64;
		dirty->Width = abs(start.X - point.X) + 128;
		dirty->Height = abs(start.Y - point.Y) + 128;
	}

	if (reset_zones) {
		Zone_Reset();
	}

	if (cells.Count() != 0) {
		Recalc_Cells_In_List(cells);
	}
}

static inline bool Is_Severely_Damaged_Bridge_Middle(int tile, int intact_tile)
{
	return(tile == intact_tile + BRIDGE_MIDDLE_DAMAGED_3 ||
	       tile == intact_tile + BRIDGE_MIDDLE_DESTROYED);
}

// FUNCTION: GAMEMD 0x0056A080
void MapClass::Repair_All_High_Bridges(void)
{
	for (int y = MapRect.Y; y < MapRect.Y + MapRect.Height; y++) {
		for (int x = MapRect.X; x < MapRect.X + MapRect.Width; x++) {
			Cell cell(x, y);

			if (!Is_Valid(cell)) {
				continue;
			}
			CellClass * cptr = &Map[cell];

			int bridgetile = cptr->ITType - IsometricTileTypeClass::BridgeSet + 1;

			if ((bridgetile == IsometricTileTypeClass::BridgeTopLeft1 || bridgetile == IsometricTileTypeClass::BridgeTopLeft2) && cptr->SubTile == 8) {
				Repair_High_Bridge_Span(cptr, FACING_E);
			}

			if ((bridgetile == IsometricTileTypeClass::BridgeMiddle1 ||
			     Is_Severely_Damaged_Bridge_Middle(bridgetile, IsometricTileTypeClass::BridgeMiddle1) ||
			     bridgetile == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1 ||
			     bridgetile == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2) &&
			    cptr->SubTile == 5) {

				if (bridgetile == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DESTROYED) {
					Set_Bridge_Middle_State(cell, IsometricTileType(IsometricTileTypeClass::BridgeMiddle1 + IsometricTileTypeClass::BridgeSet - 1), ISOTILE_INVALID, -1, false);

					Cell base = Adjacent_Cell(cell, FACING_W);
					Map[base].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(base, FACING_N)].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(base, FACING_S)].Height += BRIDGE_CELL_HEIGHT;
				}

				Repair_High_Bridge_Span(cptr, FACING_E);
			}

			if ((bridgetile == IsometricTileTypeClass::BridgeTopRight1 || bridgetile == IsometricTileTypeClass::BridgeTopRight2) && cptr->SubTile == 12) {
				Repair_High_Bridge_Span(cptr, FACING_S);
			}

			if ((bridgetile == IsometricTileTypeClass::BridgeMiddle2 ||
			     Is_Severely_Damaged_Bridge_Middle(bridgetile, IsometricTileTypeClass::BridgeMiddle2) ||
			     bridgetile == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2 ||
			     bridgetile == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1) &&
			    cptr->SubTile == 7) {

				if (bridgetile == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DESTROYED) {
					Set_Bridge_Middle_State(cell, IsometricTileType(IsometricTileTypeClass::BridgeMiddle2 + IsometricTileTypeClass::BridgeSet - 1), ISOTILE_INVALID, -1, false);

					Cell base = Adjacent_Cell(cell, FACING_N);
					Map[base].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(base, FACING_E)].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(base, FACING_W)].Height += BRIDGE_CELL_HEIGHT;
				}

				Repair_High_Bridge_Span(cptr, FACING_S);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0056A4C0
void MapClass::Repair_High_Bridge_From_Cell(Cell const &origin)
{
	int radius = 1;
	for (;;) {
		int extent = MapRect.Width > MapRect.Height ? MapRect.Width : MapRect.Height;
		if (radius >= extent)
			return;
		for (int dy = -radius; dy < radius; ++dy) {
			for (int dx = -radius; dx < radius; ++dx) {
				Cell cell = origin + Cell(dx, dy);
				if (cell.X < MapRect.X || cell.X > MapRect.X + MapRect.Width || cell.Y < MapRect.Y ||
				    cell.Y > MapRect.Y + MapRect.Height || !Is_Valid(cell))
					continue;
				CellClass *piece = &Map[cell];
				int tile = piece->ITType - IsometricTileTypeClass::BridgeSet + 1;
				if ((tile == IsometricTileTypeClass::BridgeTopLeft1 || tile == IsometricTileTypeClass::BridgeTopLeft2) &&
				    piece->SubTile == 8) {
					Set_Bridge_End_State(cell, false, false);
					Repair_High_Bridge_Span(piece, FACING_E, NULL);
					return;
				}
				if ((tile == IsometricTileTypeClass::BridgeMiddle1 || tile == IsometricTileTypeClass::BridgeMiddle1 + 3 ||
				     tile == IsometricTileTypeClass::BridgeMiddle1 + 4 ||
				     tile == IsometricTileTypeClass::BridgeMiddle1 + 1 ||
				     tile == IsometricTileTypeClass::BridgeMiddle1 + 2) &&
				    piece->SubTile == 5) {
					if (tile == IsometricTileTypeClass::BridgeMiddle1 + 4) {
						Set_Bridge_Middle_State(
						    cell,
						    IsometricTileType(IsometricTileTypeClass::BridgeMiddle1 - 1 + IsometricTileTypeClass::BridgeSet),
						    ISOTILE_INVALID, -1, false);
						Cell const &base = Adjacent_Cell(cell, FACING_W);
						Map[base].Height += BRIDGE_CELL_HEIGHT;
						Map[Adjacent_Cell(base, FACING_N)].Height += BRIDGE_CELL_HEIGHT;
						Map[Adjacent_Cell(base, FACING_S)].Height += BRIDGE_CELL_HEIGHT;
					}
					Repair_High_Bridge_Span(piece, FACING_E, NULL);
					return;
				}
				if ((tile == IsometricTileTypeClass::BridgeTopRight1 || tile == IsometricTileTypeClass::BridgeTopRight2) &&
				    piece->SubTile == 12) {
					Set_Bridge_End_State(cell, false, false);
					Repair_High_Bridge_Span(piece, FACING_S, NULL);
					return;
				}
				if ((tile == IsometricTileTypeClass::BridgeMiddle2 || tile == IsometricTileTypeClass::BridgeMiddle2 + 3 ||
				     tile == IsometricTileTypeClass::BridgeMiddle2 + 4 ||
				     tile == IsometricTileTypeClass::BridgeMiddle2 + 2 ||
				     tile == IsometricTileTypeClass::BridgeMiddle2 + 1) &&
				    piece->SubTile == 7) {
					if (tile == IsometricTileTypeClass::BridgeMiddle2 + 4) {
						Set_Bridge_Middle_State(
						    cell,
						    IsometricTileType(IsometricTileTypeClass::BridgeMiddle2 - 1 + IsometricTileTypeClass::BridgeSet),
						    ISOTILE_INVALID, -1, false);
						Cell const &base = Adjacent_Cell(cell, FACING_N);
						Map[base].Height += BRIDGE_CELL_HEIGHT;
						Map[Adjacent_Cell(base, FACING_E)].Height += BRIDGE_CELL_HEIGHT;
						Map[Adjacent_Cell(base, FACING_W)].Height += BRIDGE_CELL_HEIGHT;
					}
					Repair_High_Bridge_Span(piece, FACING_S, NULL);
					return;
				}
			}
		}
		++radius;
	}
}

// FUNCTION: GAMEMD 0x0056A980
void MapClass::Repair_Train_Bridge_From_Cell(Cell const &origin)
{
	int radius = 1;
	for (;;) {
		int extent = MapRect.Width > MapRect.Height ? MapRect.Width : MapRect.Height;
		if (radius >= extent)
			return;
		for (int dy = -radius; dy < radius; ++dy) {
			for (int dx = -radius; dx < radius; ++dx) {
				Cell cell = origin + Cell(dx, dy);
				if (cell.X < MapRect.X || cell.X > MapRect.X + MapRect.Width || cell.Y < MapRect.Y ||
				    cell.Y > MapRect.Y + MapRect.Height || !Is_Valid(cell))
					continue;
				CellClass *piece = &Map[cell];
				int tile = piece->ITType - IsometricTileTypeClass::TrainBridgeSet + 1;
				if ((tile == IsometricTileTypeClass::BridgeTopLeft1 || tile == IsometricTileTypeClass::BridgeTopLeft2) &&
				    piece->SubTile == 8) {
					Set_Bridge_End_State(cell, false, false);
					Repair_Train_Bridge_Span(piece, FACING_E, NULL);
					return;
				}
				if ((tile == IsometricTileTypeClass::BridgeMiddle1 || tile == IsometricTileTypeClass::BridgeMiddle1 + 3 ||
				     tile == IsometricTileTypeClass::BridgeMiddle1 + 4 ||
				     tile == IsometricTileTypeClass::BridgeMiddle1 + 1 ||
				     tile == IsometricTileTypeClass::BridgeMiddle1 + 2) &&
				    piece->SubTile == 5) {
					if (tile == IsometricTileTypeClass::BridgeMiddle1 + 4) {
						Set_Bridge_Middle_State(cell,
						                        IsometricTileType(IsometricTileTypeClass::BridgeMiddle1 - 1 +
						                                          IsometricTileTypeClass::TrainBridgeSet),
						                        ISOTILE_INVALID, -1, false);
						Cell const &base = Adjacent_Cell(cell, FACING_W);
						Map[base].Height += BRIDGE_CELL_HEIGHT;
						Map[Adjacent_Cell(base, FACING_N)].Height += BRIDGE_CELL_HEIGHT;
						Map[Adjacent_Cell(base, FACING_S)].Height += BRIDGE_CELL_HEIGHT;
					}
					Repair_Train_Bridge_Span(piece, FACING_E, NULL);
					return;
				}
				if ((tile == IsometricTileTypeClass::BridgeTopRight1 || tile == IsometricTileTypeClass::BridgeTopRight2) &&
				    piece->SubTile == 12) {
					Set_Bridge_End_State(cell, false, false);
					Repair_Train_Bridge_Span(piece, FACING_S, NULL);
					return;
				}
				if ((tile == IsometricTileTypeClass::BridgeMiddle2 || tile == IsometricTileTypeClass::BridgeMiddle2 + 3 ||
				     tile == IsometricTileTypeClass::BridgeMiddle2 + 4 ||
				     tile == IsometricTileTypeClass::BridgeMiddle2 + 2 ||
				     tile == IsometricTileTypeClass::BridgeMiddle2 + 1) &&
				    piece->SubTile == 7) {
					if (tile == IsometricTileTypeClass::BridgeMiddle2 + 4) {
						Set_Bridge_Middle_State(cell,
						                        IsometricTileType(IsometricTileTypeClass::BridgeMiddle2 - 1 +
						                                          IsometricTileTypeClass::TrainBridgeSet),
						                        ISOTILE_INVALID, -1, false);
						Cell const &base = Adjacent_Cell(cell, FACING_N);
						Map[base].Height += BRIDGE_CELL_HEIGHT;
						Map[Adjacent_Cell(base, FACING_E)].Height += BRIDGE_CELL_HEIGHT;
						Map[Adjacent_Cell(base, FACING_W)].Height += BRIDGE_CELL_HEIGHT;
					}
					Repair_Train_Bridge_Span(piece, FACING_S, NULL);
					return;
				}
			}
		}
		++radius;
	}
}

// FUNCTION: GAMEMD 0x0056AE40
int MapClass::Write_Binary_1(Pipe & pipe)
{
	int total = 0;

	LCWPipe comp(LCWPipe::COMPRESS);
	comp.Put_To(&pipe);

	for (int i = 0; i < Array.Length(); i++) {
		CellClass * cellptr = Array[i];
		if (cellptr) {
			total += comp.Put(&cellptr->ITType, 2);
		} else {
			total += comp.Put(&InvalidCell.ITType, 2);
		}
	}

	for (int j = 0; j < Array.Length(); j++) {
		CellClass * cellptr = Array[j];
		if (cellptr) {
			total += comp.Put(&cellptr->SubTile, 1);
		} else {
			total += comp.Put(&InvalidCell.SubTile, sizeof(InvalidCell.SubTile));
		}
	}

	for (int k = 0; k < Array.Length(); k++) {
		CellClass * cellptr = Array[k];
		if (cellptr) {
			total += comp.Put(&cellptr->Height, 1);
		} else {
			total += comp.Put(&InvalidCell.Height, sizeof(InvalidCell.Height));
		}
	}

	return(total);
}

// FUNCTION: GAMEMD 0x0056AF40
int MapClass::Write_Binary_2(Pipe & pipe)
{
	int total = 0;

	LCWPipe comp(LCWPipe::COMPRESS);
	comp.Put_To(&pipe);

	int i;
	for (i = 0; i < Array.Length(); i++) {
		CellClass * cellptr = Array[i];
		if (i != 0 && cellptr) {
			if (In_Radar(cellptr->Fetch_CellID())) {
				if (cellptr->Fetch_CellID() != CELL_NONE && cellptr != &InvalidCell && (cellptr->ITType != ISOTILE_NONE || cellptr->Height > 0)) {
					Cell cell = cellptr->Fetch_CellID();
					total += comp.Put(&cell, sizeof(cell));
					total += comp.Put(&cellptr->ITType, sizeof(cellptr->ITType));
					total += comp.Put(&cellptr->SubTile, sizeof(cellptr->SubTile));
					total += comp.Put(&cellptr->Height, sizeof(cellptr->Height));
				}
			}
		}
	}

	Cell empty = CELL_NONE;
	total += comp.Put(&empty, sizeof(empty));
	for (i = 0; i < 100; i++) {
		total += comp.Put(&empty, sizeof(empty));
	}
	comp.End();

	return(total);
}

// FUNCTION: GAMEMD 0x0056B0F0
int MapClass::Write_Binary_3(Pipe & pipe)
{
	int total = 0;

	for (int i = 0; i < Array.Length(); i++) {
		CellClass * cellptr = Array[i];
		if (i != 0 && cellptr) {
			if (In_Radar(cellptr->Fetch_CellID())) {
				if (cellptr->Fetch_CellID() != CELL_NONE && cellptr != &InvalidCell && (cellptr->ITType != ISOTILE_NONE || cellptr->Height > 0)) {
					Cell cell = cellptr->Fetch_CellID();
					total += pipe.Put(&cell, sizeof(cell));
					total += pipe.Put(&cellptr->ITType, sizeof(cellptr->ITType));
					total += pipe.Put(&cellptr->SubTile, sizeof(cellptr->SubTile));
					total += pipe.Put(&cellptr->Height, sizeof(cellptr->Height));
				}
			}
		}
	}

	Cell empty = CELL_NONE;
	total += pipe.Put(&empty, sizeof(empty));

	return(total);
}

// FUNCTION: GAMEMD 0x0056B250
int MapClass::Write_Binary_4(Pipe & pipe)
{
	LZOPipe comp(LZOPipe::COMPRESS);
	comp.Put_To(&pipe);
	int total = 0;

	for (int i = 0; i < Array.Length(); i++) {
		CellClass * cellptr = Array[i];
		if (i != 0 && cellptr) {
			if (In_Radar(cellptr->Fetch_CellID())) {
				if (cellptr->Fetch_CellID() != CELL_NONE && cellptr != &InvalidCell && (cellptr->ITType != ISOTILE_NONE || cellptr->Height > 0)) {
					Cell cell = cellptr->Fetch_CellID();
					total += comp.Put(&cell, sizeof(cell));
					total += comp.Put(&cellptr->ITType, sizeof(cellptr->ITType));
					total += comp.Put(&cellptr->SubTile, sizeof(cellptr->SubTile));
					total += comp.Put(&cellptr->Height, sizeof(cellptr->Height));
				}
			}
		}
	}

	Cell empty = CELL_NONE;
	total += comp.Put(&empty, sizeof(empty));
	total += comp.End();

	return(total);
}

// FUNCTION: GAMEMD 0x0056B3F0
int MapClass::Write_Binary_5(Pipe & pipe)
{
	LZOPipe comp(LZOPipe::COMPRESS);
	comp.Put_To(&pipe);
	int total = 0;

	for (int i = 0; i < Array.Length(); i++) {
		CellClass * cellptr = Array[i];
		if (i != 0 && cellptr) {
			if (In_Radar(cellptr->Fetch_CellID())) {
				if (cellptr->Fetch_CellID() != CELL_NONE && cellptr != &InvalidCell && (cellptr->ITType != ISOTILE_NONE || cellptr->Height > 0)) {
					Cell cell = cellptr->Fetch_CellID();
					total += comp.Put(&cell, sizeof(cell));
					total += comp.Put(&cellptr->ITType, sizeof(cellptr->ITType));
					total += comp.Put(&cellptr->SubTile, sizeof(cellptr->SubTile));
					total += comp.Put(&cellptr->Height, sizeof(cellptr->Height));
					total += comp.Put(&cellptr->IsIceGrowthAllowed, sizeof(cellptr->IsIceGrowthAllowed));
				}
			}
		}
	}

	Cell empty = CELL_NONE;
	total += comp.Put(&empty, sizeof(empty));
	total += comp.End();

	return(total);
}

// FUNCTION: GAMEMD 0x0056B5A0
bool MapClass::Read_Binary_1(Straw & straw)
{
	LCWStraw decomp(LCWStraw::DECOMPRESS);
	decomp.Get_From(&straw);

	int i;

	for (i = 0; i < MAP_CELL_TOTAL/16; i++) {
		CellClass * cellptr = &(*this)[Cell(i % 128, i / 128)];
		if (cellptr != NULL) {
			cellptr->ITType = ISOTILE_NONE;
			decomp.Get(&cellptr->ITType, sizeof(cellptr->ITType)/2);
			cellptr->ITType = IsometricTileTypeClass::Fixup_Tile_Type(cellptr->ITType);
		} else {
			decomp.Get(&InvalidCell.ITType, sizeof(InvalidCell.ITType)/2);
		}
	}

	for (i = 0; i < MAP_CELL_TOTAL/16; i++) {
		CellClass * cellptr = &(*this)[Cell(i % 128, i / 128)];
		if (cellptr != NULL) {
			decomp.Get(&cellptr->SubTile, sizeof(cellptr->SubTile));
		} else {
			decomp.Get(&InvalidCell.SubTile, sizeof(InvalidCell.SubTile));
		}
	}

	for (i = 0; i < MAP_CELL_TOTAL/16; i++) {
		CellClass * cellptr = &(*this)[Cell(i % 128, i / 128)];
		if (cellptr != NULL) {
			decomp.Get(&cellptr->Height, sizeof(cellptr->Height));
		} else {
			decomp.Get(&InvalidCell.Height, sizeof(InvalidCell.Height));
		}
	}

	new (&InvalidCell) CellClass;
	return(true);
}

// FUNCTION: GAMEMD 0x0056B780
bool MapClass::Read_Binary_2(Straw & straw)
{
	LCWStraw decomp(LCWStraw::DECOMPRESS);
	decomp.Get_From(&straw);

	Cell cell;
	decomp.Get(&cell, sizeof(cell));

	while (cell != CELL_NONE) {
		CellClass * cellptr = &(*this)[cell];
		if (cellptr != NULL && cellptr != &InvalidCell) {
			cellptr->ITType = ISOTILE_NONE;
			decomp.Get(&cellptr->ITType, sizeof(cellptr->ITType));
			cellptr->ITType = IsometricTileTypeClass::Fixup_Tile_Type(cellptr->ITType);
			decomp.Get(&cellptr->SubTile, sizeof(cellptr->SubTile));
			decomp.Get(&cellptr->Height, sizeof(cellptr->Height));
		} else {
			char tmp[sizeof(cellptr->ITType) + sizeof(cellptr->SubTile) + sizeof(cellptr->Height)];
			decomp.Get(&tmp, sizeof(tmp));
		}
		cell = CELL_NONE;
		decomp.Get(&cell, sizeof(cell));
	}
	new (&InvalidCell) CellClass;
	return(true);
}

// FUNCTION: GAMEMD 0x0056B8A0
bool MapClass::Read_Binary_3(Straw & straw)
{
	Cell cell;
	straw.Get(&cell, sizeof(cell));

	while (cell != CELL_NONE) {
		CellClass * cellptr = &(*this)[cell];
		if (cellptr != NULL && cellptr != &InvalidCell) {
			cellptr->ITType = ISOTILE_NONE;
			straw.Get(&cellptr->ITType, sizeof(cellptr->ITType));
			cellptr->ITType = IsometricTileTypeClass::Fixup_Tile_Type(cellptr->ITType);
			straw.Get(&cellptr->SubTile, sizeof(cellptr->SubTile));
			straw.Get(&cellptr->Height, sizeof(cellptr->Height));
		} else {
			char tmp[sizeof(cellptr->ITType) + sizeof(cellptr->SubTile) + sizeof(cellptr->Height)];
			straw.Get(&tmp, sizeof(tmp));
		}
		cell = CELL_NONE;
		straw.Get(&cell, sizeof(cell));
	}
	new (&InvalidCell) CellClass;
	return(true);
}

// FUNCTION: GAMEMD 0x0056B9A0
bool MapClass::Read_Binary_4(Straw & straw)
{
	LZOStraw decomp(LZOStraw::DECOMPRESS);
	decomp.Get_From(&straw);

	Cell cell;
	decomp.Get(&cell, sizeof(cell));

	while (cell != CELL_NONE) {
		CellClass * cellptr = &(*this)[cell];
		if (cellptr != NULL && cellptr != &InvalidCell) {
			cellptr->ITType = ISOTILE_NONE;
			decomp.Get(&cellptr->ITType, sizeof(cellptr->ITType));
			cellptr->ITType = IsometricTileTypeClass::Fixup_Tile_Type(cellptr->ITType);
			decomp.Get(&cellptr->SubTile, sizeof(cellptr->SubTile));
			decomp.Get(&cellptr->Height, sizeof(cellptr->Height));
		} else {
			char tmp[sizeof(cellptr->ITType) + sizeof(cellptr->SubTile) + sizeof(cellptr->Height)];
			decomp.Get(&tmp, sizeof(tmp));
		}
		cell = CELL_NONE;
		decomp.Get(&cell, sizeof(cell));
	}
	new (&InvalidCell) CellClass;
	return(true);
}

// FUNCTION: GAMEMD 0x0056BAC0
bool MapClass::Read_Binary_5(Straw & straw)
{
	LZOStraw decomp(LZOStraw::DECOMPRESS);
	decomp.Get_From(&straw);

	Cell cell;
	decomp.Get(&cell, sizeof(cell));

	while (cell != CELL_NONE) {
		CellClass * cellptr = &(*this)[cell];
		if (cellptr != NULL && cellptr != &InvalidCell) {
			cellptr->ITType = ISOTILE_NONE;
			decomp.Get(&cellptr->ITType, sizeof(cellptr->ITType));
			cellptr->ITType = IsometricTileTypeClass::Fixup_Tile_Type(cellptr->ITType);
			decomp.Get(&cellptr->SubTile, sizeof(cellptr->SubTile));
			decomp.Get(&cellptr->Height, sizeof(cellptr->Height));
			decomp.Get(&cellptr->IsIceGrowthAllowed, sizeof(cellptr->IsIceGrowthAllowed));
		} else {
			char tmp[sizeof(cellptr->ITType) + sizeof(cellptr->SubTile) + sizeof(cellptr->Height) + sizeof(cellptr->IsIceGrowthAllowed)];
			decomp.Get(&tmp, sizeof(tmp));
		}
		cell = CELL_NONE;
		decomp.Get(&cell, sizeof(cell));
	}
	new (&InvalidCell) CellClass;
	return(true);
}

// FUNCTION: GAMEMD 0x0056BBE0
void MapClass::Logic(void)
{
	if (Session.Type != GAME_NORMAL && Session.Options.Goodies) {
		for (int index = 0; index < ARRAY_SIZE(Crates); index++) {
			if (Crates[index].Is_Expired()) {
				Crates[index].Remove_It();
				Place_Random_Crate();
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0056BC50
int MapClass::Cell_Region(Cell const & cell)
{
	return((cell.X / REGION_WIDTH) + 1) + (((cell.Y / REGION_HEIGHT) + 1) * MAP_REGION_WIDTH);
}

// FUNCTION: GAMEMD 0x0056BC80
Cell MapClass::Region_To_Cell(int region) const
{
	return(Cell((region % MAP_REGION_WIDTH) * REGION_WIDTH - 2, (region / MAP_REGION_WIDTH) * REGION_HEIGHT - 2));
}

// FUNCTION: GAMEMD 0x0056BCD0
int MapClass::Cell_Threat(Cell const & cell, HouseClass * house) const
{
	Cell c = Map[cell].Fetch_CellID();
	return(house->Regions[Map.Cell_Region(c)].Threat_Value());
}

// FUNCTION: GAMEMD 0x0056BD40
bool MapClass::Place_Random_Crate(void)
{
	int crateindex = 0;
	for (crateindex = 0; crateindex < ARRAY_SIZE(Crates); crateindex++) {
		if (!Crates[crateindex].Is_Valid()) break;
	}
	if (crateindex == ARRAY_SIZE(Crates)) {
		return(false);
	}

	for (int index = 0; index < 1000; index++) {
		Cell cell = Map.Pick_Random_Location();
		if (Map[cell].Land_Type() == LAND_WATER) {
			cell = Map.Nearby_Location(cell, SPEED_FLOAT);
		} else {
			cell = Map.Nearby_Location(cell, SPEED_TRACK);
		}

		if (Crates[crateindex].Create_Crate(cell)) {
			return(true);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0056BEC0
bool MapClass::PlacePowerupCrate(Cell cell, int powerup)
{
	if (Map[cell].Land_Type() == LAND_WATER) {
		cell = Map.Nearby_Location(cell, SPEED_FLOAT);
	} else {
		cell = Map.Nearby_Location(cell, SPEED_TRACK);
	}

	int crateindex = 0;
	for (crateindex = 0; crateindex < ARRAY_SIZE(Crates); crateindex++) {
		if (!Crates[crateindex].Is_Valid()) break;
	}
	if (crateindex != ARRAY_SIZE(Crates) && Crates[crateindex].Create_Crate(cell)) {
		if (powerup != CRATE_RANDOM) {
			Map[cell].OverlayData = powerup;
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0056C020
bool MapClass::Remove_Crate(Cell const & cell)
{
	if (Session.Type != GAME_NORMAL) {
		for (int index = 0; index < ARRAY_SIZE(Crates); index++) {
			if (Crates[index].Is_Here(cell)) {
				return(Crates[index].Remove_It());
			}
		}
	} else {
		CellClass * cellptr = &(*this)[cell];
		if (cellptr->Overlay != OVERLAY_NONE && OverlayTypes[cellptr->Overlay]->IsCrate) {
			Rect dirty = Union(cellptr->Overlay_Render_Rect(), cellptr->Overlay_Shadow_Render_Rect());
			dirty.Y -= TacticalRect.Y;
			TacticalMap->Register_Dirty_Area(dirty);
			cellptr->Overlay = OVERLAY_NONE;
			cellptr->OverlayData = 0;
			return(true);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0056C200
int MapClass::Validate(void)
{
	return(1);
}

// FUNCTION: GAMEMD 0x0056C210
ObjectClass * MapClass::Close_Object(Coord const & coord) const
{
	ObjectClass * object = 0;
	int distance = 0;
	Cell cell = coord.As_Cell();

	static Cell _offsets[] = {Cell(0,0), Cell(-1,0), Cell(1,0), Cell(0,-1), Cell(0,1), Cell(-1,1), Cell(1,1), Cell(1,-1), Cell(-1,-1)};
	for (int index = 0; index < ARRAY_SIZE(_offsets); index++) {
		Cell newcell = Cell(cell + _offsets[index]);
		if (In_Radar(newcell)) {
			for (ObjectClass * o = (*this)[newcell].Cell_Occupier(); o != NULL; o = o->Next) {
				TechnoClass * t = As_Techno(o);
				if (!t || t->IsOwnedByPlayer || t->Cloak != CLOAKED) {
					int d=-1;
					if (o->RTTI == RTTI_BUILDING) {
						d = Distance(coord, (Coord)newcell);
						if (d > 0x00B5) d = -1;
					} else {
						d = Distance(coord, o->Center_Coord());
					}
					if (d >= 0 && (!object || d < distance)) {
						distance = d;
						object = o;
					}
				}
			}
		}
	}

	if (object && distance > 0xB5) {
		object = 0;
	}
	return(object);
}

// SYNTHETIC: GAMEMD 0x0056C500 SYMBOL
// _$E233
extern int LastAdjacentZone;

// Packs a pair of zone numbers into one key.
static unsigned Zone_Pack32(int zone1, int zone2)
{
	return(zone2 | (zone1 << 16));
}

// Packs a pair of zone numbers into the index of its adjacency bucket.
static unsigned Zone_Pack8(int zone1, int zone2)
{
	return(zone2 & 0xF | ((zone1 & 0xF) << 4));
}

// FUNCTION: GAMEMD 0x0056C510
int MapClass::Zone_Reset(void)
{
	int i;
	int j;
	int k;
	int bestzone = -1;
	int bestspan = -1;

	CellZoneStruct * end = &CellZones[CellZoneCount];

	DynamicVectorClass<PassabilityType> vec;
	vec.Set_Growth_Step(300);

	ZoneAdjacency->Clear();

	for (i = 0; i < MZONE_COUNT; i++) {
		if (Zones[i] != NULL) {
			delete Zones[i];
			Zones[i] = NULL;
		}
	}

	CellZoneStruct * czone = CellZones;
	for (; czone < end; czone++) {
		czone->ZoneID = 0;
	}

	int zone = 1;			// Starting zone number.

	vec.Add(PASSABLE_OUTSIDE);

	int skip = 0;
	czone = CellZones;
	while (czone < end) {
		PassabilityType pass = (PassabilityType)czone->Passability;
		if (pass != PASSABLE_OUTSIDE && czone->ZoneID == 0) {
			LastAdjacentZone = 0;
			int span = Zone_Span(czone, zone, skip);
			if (span > bestspan) {
				bestzone = (unsigned short)zone;
				bestspan = span;
			}
			vec.Add(pass);
			zone++;
			czone += skip;
		} else {
			czone++;
		}
	}

	ZoneCount = (unsigned short)zone;

	for (i = ZoneConnections.Count() - 1; i >= 0; i--) {
		if (!ZoneConnections[i].IsPassable) {
			continue;
		}
		int from_zone = Get_Cell_Zone_ID(ZoneConnections[i].From);
		int to_zone = Get_Cell_Zone_ID(ZoneConnections[i].To);
		if (to_zone != from_zone) {
			if (to_zone < from_zone) {
				swap(to_zone, from_zone);
			}
			ZoneAdjacency->Add_Object(ZONE_PAIR_HASH_SET::ObjectType(from_zone, to_zone));
		}
	}

	unsigned short * zone_degree = new unsigned short[ZoneCount];
	for (i = 0; i < ZoneCount; i++) {
		zone_degree[i] = 0;
	}

	for (i = 0; i < 256; i++) {
		ZONE_PAIR_HASH_SET::BucketType & bucket = ZoneAdjacency->Buckets[i];
		j = bucket.Count();
		if (j > 0) {
			ZONE_PAIR_HASH_SET::ObjectType * obj = &bucket[0];
			do {
				unsigned int value = obj->Value;
				unsigned short zone1 = LOWORD(value);
				unsigned short zone2 = HIWORD(value);
				zone_degree[zone1]++;
				zone_degree[zone2]++;
				obj++;
			} while (--j);
		}
	}

	unsigned short ** zone_neighbors = new unsigned short *[ZoneCount];
	for (i = 0; i < ZoneCount; i++) {
		zone_neighbors[i] = new unsigned short[zone_degree[i]];
	}

	for (i = 0; i < ZoneCount; i++) {
		zone_degree[i] = 0;
	}

	for (i = 0; i < 256; i++) {
		ZONE_PAIR_HASH_SET::BucketType & bucket = ZoneAdjacency->Buckets[i];
		if (bucket.Count() > 0) {
			ZONE_PAIR_HASH_SET::ObjectType * obj = &bucket[0];
			for (j = bucket.Count(); j > 0; j--) {
				unsigned int value = obj->Value;
				unsigned short zone1 = LOWORD(value);
				unsigned short zone2 = HIWORD(value);
				zone_neighbors[zone1][zone_degree[zone1]] = zone2;
				zone_neighbors[zone2][zone_degree[zone2]] = zone1;
				zone_degree[zone1]++;
				zone_degree[zone2]++;
				obj++;
			}
		}
	}

	unsigned char * zone_passability = new unsigned char[ZoneCount];
	for (i = 0; i < ZoneCount; i++) {
		zone_passability[i] = vec[i];
	}

	unsigned short * stack = new unsigned short[ZoneCount];

	for (MZoneType mzone = MZONE_FIRST; mzone < MZONE_COUNT; mzone++) {
		int next_movement_zone = 2;
		int * table = MZonePassability[mzone];

		unsigned short * nzone = new unsigned short[ZoneCount];
		Zones[mzone] = nzone;

		for (int n = 0; n < ZoneCount; n++) {
			nzone[n] = table[zone_passability[n]] != TRAVERSAL_PASSABLE;
		}

		for (int zone_index = 0; zone_index < ZoneCount; zone_index++) {
			if (nzone[zone_index] == 0) {
				int stackcount = 1;
				stack[0] = zone_index;
				nzone[zone_index] = next_movement_zone;
				int passable = table[zone_passability[zone_index]];
				while (stackcount) {
					int current = stack[--stackcount];
					unsigned short * neighbors = zone_neighbors[current];
					int degree = zone_degree[current];
					for (k = degree - 1; k >= 0; k--) {
						int neighbor = neighbors[k];
						if (table[zone_passability[neighbor]] == passable && nzone[neighbor] == 0) {
							stack[stackcount++] = neighbor;
							nzone[neighbor] = next_movement_zone;
						}
					}
				}
				next_movement_zone++;
			}
		}

		nzone[0] = -1;
	}

	for (i = 0 ; i < ZoneCount; i++) {
		delete zone_neighbors[i];
	}

	delete [] zone_passability;
	delete [] zone_neighbors;
	delete [] zone_degree;
	delete [] stack;

	return(bestzone);
}

// FUNCTION: GAMEMD 0x0056CB80
int SubzoneHash(unsigned int const & key)
{
	return(key & 0xF | ((key >> 12) & 0xF));
}

// FUNCTION: GAMEMD 0x0056CB90
int MapClass::Zone_Span(CellZoneStruct * data, int zone, int & skip)
{
	CellZoneStruct * begin = data;
	CellZoneStruct * end = data;
	int passability = data->Passability;
	bool nopass = passability == PASSABLE_NO;
	int cell_height = data->Height;
	ZONE_PAIR_HASH_SET::ObjectType connection;

	while (begin->Passability == passability) {
		if (abs(begin->Height - cell_height) >= 2) {
			break;
		}
		begin->ZoneID = zone;
		cell_height = begin->Height;
		begin--;
	}

	int begin_zone = begin->ZoneID;
	if (begin_zone != 0 && (abs(begin->Height - cell_height) < 2 || nopass) && begin_zone != LastAdjacentZone && begin_zone != (unsigned short)zone) {
		connection.Key = Zone_Pack32(begin_zone, (unsigned short)zone);
		connection.Value = connection.Key;
		ZoneAdjacency->Add_Object(Zone_Pack8(begin_zone, (unsigned short)zone), connection);
		LastAdjacentZone = begin_zone;
	}

	while (end->Passability == passability) {
		if (abs(end->Height - cell_height) >= 4) {
			break;
		}
		end->ZoneID = zone;
		cell_height = end->Height;
		end++;
	}

	begin_zone = end->ZoneID;
	if (begin_zone != 0 && (abs(end->Height - cell_height) < 2 || nopass) && begin_zone != LastAdjacentZone && begin_zone != (unsigned short)zone) {
		connection.Key = Zone_Pack32(begin_zone, (unsigned short)zone);
		connection.Value = connection.Key;
		ZoneAdjacency->Add_Object(Zone_Pack8(begin_zone, (unsigned short)zone), connection);
		LastAdjacentZone = begin_zone;
	}

	int filled = end - begin - 1;
	skip = end - data - 1;
	begin++;
	int skip1 = 0;
	int skip2 = 0;
	end--;

	int stride = PlayRect.Height + PlayRect.Width + 1;
	int diag = stride + 1;

	CellZoneStruct * fbegin = begin - diag;
	CellZoneStruct * fbegin2 = begin + stride - 1;
	CellZoneStruct * fend = end - stride + 1;
	CellZoneStruct * fend2 = end + diag;

	while (fbegin <= fend) {
		int zzone = fbegin->ZoneID;
		CellZoneStruct * adjacent;
		if (fbegin < fend - 1) {
			adjacent = fbegin + diag;
		} else {
			adjacent = fbegin == fend - 1 ? fbegin + stride : fbegin - 1 + stride;
		}
		if (zzone == 0) {
			if (fbegin->Passability == passability && abs(fbegin->Height - adjacent->Height) < 2) {
				filled += Zone_Span(fbegin, zone, skip1);
				fbegin += skip1;
			} else {
				fbegin++;
			}
		} else {
			if (zzone != (unsigned short)zone && zzone != LastAdjacentZone && (abs(fbegin->Height - adjacent->Height) < 2 || nopass)) {
				connection.Key = Zone_Pack32(zzone, (unsigned short)zone);
				connection.Value = connection.Key;
				ZoneAdjacency->Add_Object(Zone_Pack8(zzone, (unsigned short)zone), connection);
				LastAdjacentZone = zzone;
			}
			fbegin++;
		}
	}

	while (fbegin2 <= fend2) {
		int id = fbegin2->ZoneID;
		CellZoneStruct * adjacent;
		if (fbegin2 < fend2 - 1) {
			adjacent = fbegin2 - stride + 1;
		} else {
			adjacent = fbegin2 == fend2 - 1 ? fbegin2 - stride : fbegin2 - diag;
		}
		if (id == 0) {
			if (fbegin2->Passability == passability && abs(fbegin2->Height - adjacent->Height) < 2) {
				filled += MapClass::Zone_Span(fbegin2, zone, skip2);
				fbegin2 += skip2;
			} else {
				fbegin2++;
			}
		} else {
			if (id != (unsigned short)zone && id != LastAdjacentZone && (abs(fbegin2->Height - adjacent->Height) < 2 || nopass)) {
				connection.Key = Zone_Pack32(id, (unsigned short)zone);
				connection.Value = connection.Key;
				ZoneAdjacency->Add_Object(Zone_Pack8(id, (unsigned short)zone), connection);
				LastAdjacentZone = id;
			}
			fbegin2++;
		}
	}

	return(filled);
}

// FUNCTION: GAMEMD 0x0056D100
bool MapClass::Is_Same_Cell_Zone(Cell const & from, Cell const & to, MZoneType mzone, bool from_bridge, bool to_bridge, bool leavemap)
{
	if (mzone == MZONE_NONE) {
		return(true);
	}

	bool flocal = Map.In_Local_Radar(from);
	bool finradar = Map.In_Radar(from);

	if (!flocal && finradar) {
		return(true);
	}

	bool tlocal = Map.In_Local_Radar(to);
	bool tinradar = Map.In_Radar(to);

	if (leavemap && flocal && !tlocal && tinradar) {
		return(true);
	}

	return(Get_Cell_Zone(&from, mzone, from_bridge) == Get_Cell_Zone(&to, mzone, to_bridge));
}

// FUNCTION: GAMEMD 0x0056D230
int MapClass::Get_Cell_Zone(Cell const * cell, MZoneType mzone, bool bridge)
{
	if (bridge && Map[*cell].IsUnderBridge) {
		int index = Zone_Connection_Index(*cell, 1, 0);
		if (index != -1) {
			ZoneConnectionClass & connection = ZoneConnections[index];
			if (connection.IsPassable) {
				cell = &connection.From;
			} else {
				CellClass * cptr = &Map[*cell];
				FacingType facing = connection.From.X == connection.To.X ? FACING_S : FACING_E;
				while (cptr->IsUnderBridge) {
					cptr = &cptr->Adjacent_Cell(facing);
				}
				if ((cptr->Is_Tile_Bridge() || cptr->Is_Tile_Train_Bridge()) && cptr->Land_Type() != LAND_ROCK) {
					cell = &connection.To;
				} else {
					cell = &connection.From;
				}
			}
		} else {
			return(-1);
		}
	}
	return(Zones[mzone][Get_Cell_Zone_ID(*cell)]);
}


// FUNCTION: GAMEMD 0x0056D3A0
int MapClass::Get_Cell_Zone_ID(Cell const & cell)
{
	return(CellZones[Get_Cell_Zone_Index(cell)].ZoneID);
}

// FUNCTION: GAMEMD 0x0056D3F0
int MapClass::Get_Cell_Zone_Index(Cell const & cell)
{
	int index = Get_Cell_Subzone_Index(cell);
	if (index < 0) {
		index = 0;
	} else if (index >= CellZoneCount) {
		index = CellZoneCount - 1;
	}
	return(index);
}

// FUNCTION: GAMEMD 0x0056D430
int MapClass::Get_Cell_Subzone_Index(Cell const & cell)
{
	return(cell.X + cell.Y * (PlayRect.Height + PlayRect.Width + 1));
}

static inline CellZoneStruct * Zone_Of(MapClass * map, Cell const & cell)
{
	return(&map->CellZones[map->Get_Cell_Zone_Index(cell)]);
}

// FUNCTION: GAMEMD 0x0056D460
void MapClass::Update_Cell_Zone(Cell const & cell)
{
	CellZoneStruct * cell_data = Zone_Of(this, cell);

	int stride = Map.PlayRect.Width + Map.PlayRect.Height + 1;
	int offsets[FACING_COUNT] = {
		-(stride + 0),
		-(stride - 1),
		1,
		stride + 1,
		stride + 0,
		stride - 1,
		-1,
		-(stride + 1),
	};

	if (cell_data->Passability != PASSABLE_OUTSIDE) {
		CellZoneStruct * land_neighbor = NULL;
		bool has_land_neighbor = false;
		for (FacingType i = FACING_FIRST; i < FACING_COUNT; i++) {
			land_neighbor = &cell_data[offsets[i]];
			if (land_neighbor->Passability == PASSABLE_LAND) {
				has_land_neighbor = true;
				break;
			}
		}

		if (has_land_neighbor && land_neighbor != NULL) {
			int transitions = 0;
			int prev_zone = 0;

			for (FacingType j = FACING_FIRST; j < FACING_COUNT; j++) {
				CellZoneStruct * neighbor = &cell_data[offsets[j]];
				if (Zones[MZONE_NORMAL][neighbor->ZoneID] != Zones[MZONE_NORMAL][prev_zone] && neighbor->Passability != PASSABLE_OUTSIDE) {
					prev_zone = neighbor->ZoneID;
					transitions++;
				}
			}

			if (transitions <= 3 && cell_data->Passability == PASSABLE_LAND) {
				cell_data->ZoneID = land_neighbor->ZoneID;
				return;
			}
		}

		Map.Zone_Reset();
	}
}

// FUNCTION: GAMEMD 0x0056D5A0
void MapClass::Update_Cell_Zone_Constructively(Cell const & cell)
{
	CellZoneStruct * cell_data = Zone_Of(this, cell);
	int passability = cell_data->Passability;

	int stride = Map.PlayRect.Width + Map.PlayRect.Height + 1;
	int offsets[FACING_COUNT] = {
		-(stride + 0),
		-(stride - 1),
		1,
		stride + 1,
		stride + 0,
		stride - 1,
		-1,
		-(stride + 1),
	};

	if (passability != PASSABLE_OUTSIDE) {
		CellZoneStruct * land_neighbor = NULL;
		bool has_land_neighbor = false;
		for (FacingType i = FACING_FIRST; i < FACING_COUNT; i++) {
			land_neighbor = &cell_data[offsets[i]];
			if (land_neighbor->Passability == passability) {
				has_land_neighbor = true;
				break;
			}
		}

		if (has_land_neighbor && land_neighbor != NULL) {
			int transitions = 0;
			int prev_zone = 0;

			for (FacingType j = FACING_FIRST; j < FACING_COUNT; j++) {
				if (Zones[MZONE_NORMAL][cell_data[offsets[j]].ZoneID] != Zones[MZONE_NORMAL][prev_zone] && cell_data[offsets[j]].Passability != PASSABLE_OUTSIDE) {
					prev_zone = cell_data[offsets[j]].ZoneID;
					transitions++;
				}
			}

			if (transitions <= 3) {
				cell_data->ZoneID = land_neighbor->ZoneID;
				return;
			}
		}

		Map.Zone_Reset();
	}
}

int MZonePassability[MZONE_COUNT][PASSABLE_COUNT] = {
	{TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_ILLEGAL},
	{TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_ILLEGAL},
	{TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_ILLEGAL},
	{TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_ILLEGAL},
	{TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_ILLEGAL},
	{TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_ILLEGAL},
	{TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_ILLEGAL},
	{TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_ILLEGAL},
	{TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_ILLEGAL},
	{TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_ILLEGAL},
	{TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_ILLEGAL},
	{TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_ILLEGAL},
	{TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_PASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_IMPASSABLE, TRAVERSAL_ILLEGAL},
};

// FUNCTION: GAMEMD 0x0056D6E0
void MapClass::Compute_Zone_Connections(void)
{
	static int _bridge_subtiles1[] = {
		7, 7, -1, 7, 7, -1, 4, 4,
		4, 4,  4, 2, 2,  2, 2, 2
	};
	static FacingType _facings[] = {
		FACING_E, FACING_E, FACING_NONE, FACING_S, FACING_S, FACING_NONE, FACING_E, FACING_E,
		FACING_E, FACING_E,    FACING_E, FACING_S, FACING_S,    FACING_S, FACING_S, FACING_S
	};
	static int _bridge_subtiles2[] = {
		-1, -1, 4, -1, -1, 2, 4, 4,
		 4,  4, 4,  2,  2, 2, 2, 2
	};

	ZoneConnections.Clear();
	Reset_Iterator();
	CellClass * cptr = Iterate();

	while (cptr != NULL) {

		if (!cptr->Is_Tile_Bridge() && !cptr->Is_Tile_Train_Bridge()) {

			if (cptr->Has_Tunnel()) {
				if ((cptr->Adjacent_Cell(FACING_E).Has_Tunnel() && cptr->Adjacent_Cell(FACING_W).Has_Tunnel()) ||
					(cptr->Adjacent_Cell(FACING_S).Has_Tunnel() && cptr->Adjacent_Cell(FACING_N).Has_Tunnel())) {

					if (Map_Cell_Index(cptr->CellID) < Map_Cell_Index(cptr->Get_Tunnel()->Get_Exit())) {
						Cell exit = cptr->Get_Tunnel()->Get_Exit();
						ZoneConnectionClass con;
						con.From = cptr->CellID;
						con.To = exit;
						con.IsPassable = true;
						con.Type = 1;
						ZoneConnections.Add(con);
					}
				}
			}

		} else {

			int faceindex;
			if (cptr->Is_Tile_Bridge()) {
				faceindex = cptr->ITType - IsometricTileTypeClass::BridgeSet;
			} else {
				faceindex = cptr->ITType - IsometricTileTypeClass::TrainBridgeSet;
			}

			if (_bridge_subtiles1[faceindex] == cptr->SubTile) {

				bool crossed = false;
				FacingType facing = _facings[faceindex];
				bool passable = true;

				CellClass * bptr = &cptr->Adjacent_Cell(facing);
				while (In_Radar(bptr->CellID) && !crossed) {
					int index = -1;
					if (bptr->Is_Tile_Bridge()) {
						index = bptr->ITType - IsometricTileTypeClass::BridgeSet;
					} else if (bptr->Is_Tile_Train_Bridge()) {
						index = bptr->ITType - IsometricTileTypeClass::TrainBridgeSet;
					} else if (!bptr->IsUnderBridge) {
						passable = false;
					}
					if (index != -1 && _bridge_subtiles2[index] == bptr->SubTile) {
						crossed = true;
					}
					bptr = &bptr->Adjacent_Cell(facing);
				}

				if (crossed) {
					ZoneConnectionClass con;
					con.To = bptr->Adjacent_Cell(Facing_Sub(facing, FACING_180)).CellID;
					con.From = cptr->CellID;
					con.IsPassable = passable;
					con.Type = 0;
					ZoneConnections.Add(con);
				}
			}
		}

		cptr = Iterate();
	}
}

// FUNCTION: GAMEMD 0x0056DA10
int MapClass::Zone_Connection_Index(Cell const & cell, int maxdist, int index)
{
	for (int i = index; i < ZoneConnections.Count(); i++) {
		ZoneConnectionClass * con = &ZoneConnections[i];
		if (con->Type == 0) {
			Cell f = con->From;
			Cell t = con->To;
			if ((f.X - t.X) == 0) {
				if (cell.Y >= f.Y && cell.Y <= t.Y && abs(cell.X - f.X) <= maxdist) {
					return(i);
				}
			} else {
				if (cell.X <= t.X && cell.X >= f.X && abs(cell.Y - f.Y) <= maxdist) {
					return(i);
				}
			}
		}
	}
	return(-1);
}

// FUNCTION: GAMEMD 0x0056DAE0
bool MapClass::Unregister_Subzone_Connections(Cell const & cell)
{
	int index = Zone_Connection_Index(cell, 3);
	if (index == -1) {
		Compute_Zone_Connections();
		index = Zone_Connection_Index(cell, 3);
		if (index == -1) {
			return(false);
		}
	}

	bool result = false;

	while (index != -1) {
		if (ZoneConnections[index].IsPassable) {
			Unregister_Subzone_Connection(&ZoneConnections[index]);
			ZoneConnections[index].IsPassable = false;
			result = true;
		}
		index = Zone_Connection_Index(cell, 3, index + 1);
	};

	return(result);
}

// FUNCTION: GAMEMD 0x0056DB70
bool MapClass::Register_Subzone_Connections(Cell const & cell)
{
	int index = Zone_Connection_Index(cell, 3);
	if (index == -1) {
		Compute_Zone_Connections();
		index = Zone_Connection_Index(cell, 3);
		if (index == -1) {
			return(false);
		}
	}

	bool result = false;

	while (index != -1) {
		if (!ZoneConnections[index].IsPassable) {
			ZoneConnections[index].IsPassable = true;
			Register_Subzone_Connection(&ZoneConnections[index]);
			if (!Is_Same_Cell_Zone(ZoneConnections[index].From, ZoneConnections[index].To)) {
				result = true;
			}
		}
		index = Zone_Connection_Index(cell, 3, index + 1);
	};

	return(result);
}

// FUNCTION: GAMEMD 0x0056DC20
Cell MapClass::Nearby_Location(Cell const &cell, SpeedType speed, int zone, MZoneType check, bool checkbridge,
                               Point2D dimensions, bool checkoverlay, bool checkheight, bool checkburrow,
                               bool allowunderbridge, Cell const &nearto, bool flag, bool buildable) const
{
	Cell candidates[24];
	int count = 0;
	int xx = cell.X;
	int yy = cell.Y;
	bool found = false;

	if (zone == 0xffff)
		zone = -1;

	int height = Map[cell].Height;
	if (checkbridge) {
		if (Map[cell].IsUnderBridge)
			height += BRIDGE_CELL_HEIGHT;
	}

	int const maxradius = PlayRect.Height + PlayRect.Width > 32 ? 32 : PlayRect.Height + PlayRect.Width;

	for (int radius = 0; radius < maxradius; ++radius) {
		for (int x = -radius; x <= radius; ++x) {
			Cell newcell;
			CellClass *cellptr;

			if (flag == false) {
				newcell = Cell(xx + x, yy - radius);
				cellptr = &Map[newcell];

				Rect area(newcell.X, newcell.Y, dimensions.X, dimensions.Y);

				if (In_Local_Radar(cellptr, true) &&
				    ((MapClass *)this)
				        ->Is_Clear_To_Move(newcell, dimensions.X, dimensions.Y, speed, zone, check, -1, checkbridge,
				                           checkoverlay)) {
					if (!checkheight || abs(height - BRIDGE_CELL_HEIGHT * cellptr->IsUnderBridge - cellptr->Height) < 2) {
						if ((!checkburrow || cellptr->Can_Burrow_Here()) &&
						    (allowunderbridge || !cellptr->IsUnderBridge)) {
							if (!buildable || ((MapClass *)this)->Is_Area_Available(area, HOUSE_NONE)) {
								candidates[count++] = newcell;

								if (checkbridge || newcell == TacticalMap->Coord_To_Cell(Coord(newcell, 0))) {
									found = true;
								}
							}
						}
					}
				}
			}

			if (count == ARRAY_SIZE(candidates))
				break;

			if (flag == false || x > -radius) {
				int bottom_y = yy + radius;
				newcell = Cell(xx + x, bottom_y);
				cellptr = &Map[newcell];

				Rect area(newcell.X, newcell.Y, dimensions.X, dimensions.Y);

				if (In_Local_Radar(cellptr, true) &&
				    ((MapClass *)this)
				        ->Is_Clear_To_Move(newcell, dimensions.X, dimensions.Y, speed, zone, check, -1, checkbridge,
				                           checkoverlay)) {
					if (!checkheight || abs(height - BRIDGE_CELL_HEIGHT * cellptr->IsUnderBridge - cellptr->Height) < 2) {
						if ((!checkburrow || cellptr->Can_Burrow_Here()) &&
						    (allowunderbridge || !cellptr->IsUnderBridge)) {
							if (!buildable || ((MapClass *)this)->Is_Area_Available(area, HOUSE_NONE)) {
								candidates[count++] = newcell;

								if (checkbridge || newcell == TacticalMap->Coord_To_Cell(Coord(newcell, 0))) {
									found = true;
								}
							}
						}
					}
				}
			}

			if (count == ARRAY_SIZE(candidates))
				break;
		}

		if (count == ARRAY_SIZE(candidates))
			break;

		for (int y = -radius + 1; y <= radius - 1; ++y) {
			Cell newcell;
			CellClass *cellptr;

			if (flag == false) {
				newcell = Cell(xx - radius, yy + y);
				cellptr = &Map[newcell];

				Rect area(newcell.X, newcell.Y, dimensions.X, dimensions.Y);

				if (In_Local_Radar(cellptr, true) &&
				    ((MapClass *)this)
				        ->Is_Clear_To_Move(newcell, dimensions.X, dimensions.Y, speed, zone, check, -1, checkbridge,
				                           checkoverlay)) {
					if (!checkheight || abs(height - BRIDGE_CELL_HEIGHT * cellptr->IsUnderBridge - cellptr->Height) < 2) {
						if ((!checkburrow || cellptr->Can_Burrow_Here()) &&
						    (allowunderbridge || !cellptr->IsUnderBridge)) {
							if (!buildable || ((MapClass *)this)->Is_Area_Available(area, HOUSE_NONE)) {
								candidates[count++] = newcell;

								if (checkbridge || newcell == TacticalMap->Coord_To_Cell(Coord(newcell, 0))) {
									found = true;
								}
							}
						}
					}
				}
			}

			if (count == ARRAY_SIZE(candidates))
				break;

			newcell = Cell(xx + radius, yy + y);
			cellptr = &Map[newcell];

			Rect area(newcell.X, newcell.Y, dimensions.X, dimensions.Y);

			if (In_Local_Radar(cellptr, true) && ((MapClass *)this)
			                                         ->Is_Clear_To_Move(newcell, dimensions.X, dimensions.Y, speed,
			                                                            zone, check, -1, checkbridge, checkoverlay)) {
				if (!checkheight || abs(height - BRIDGE_CELL_HEIGHT * cellptr->IsUnderBridge - cellptr->Height) < 2) {
					if ((!checkburrow || cellptr->Can_Burrow_Here()) && (allowunderbridge || !cellptr->IsUnderBridge)) {
						if (!buildable || ((MapClass *)this)->Is_Area_Available(area, HOUSE_NONE)) {
							candidates[count++] = newcell;

							if (checkbridge || newcell == TacticalMap->Coord_To_Cell(Coord(newcell, 0))) {
								found = true;
							}
						}
					}
				}
			}

			if (count == ARRAY_SIZE(candidates))
				break;
		}

		if (count == ARRAY_SIZE(candidates))
			break;
		if (found)
			break;
	}

	if (count > 0) {
		Cell visible[ARRAY_SIZE(candidates)];
		Cell hidden[ARRAY_SIZE(candidates)];
		int visible_count = 0;
		int hidden_count = 0;
		int index;

		for (index = 0; index < count; ++index) {
			Cell projected = TacticalMap->Coord_To_Cell(Coord(candidates[index], 0));

			if (projected == candidates[index]) {
				visible[visible_count++] = candidates[index];
			} else {
				hidden[hidden_count++] = candidates[index];
			}
		}

		if (nearto == CELL_NONE) {
			if (visible_count != 0) {
				return visible[Frame % visible_count];
			}
			return hidden[Frame % hidden_count];
		}

		int total = visible_count;
		if (visible_count == 0)
			total = hidden_count;

		double best_distance = 100000.0;
		Cell best = CELL_NONE;

		for (index = 0; index < total; ++index) {
			Cell candidate = visible_count != 0 ? visible[index] : hidden[index];

			int dx = candidate.X - nearto.X;
			int dy = candidate.Y - nearto.Y;
			double distance = fastmath::sqrt((double)(dy * dy + dx * dx));

			if (distance < best_distance) {
				best_distance = distance;
				best = candidate;
			}
		}

		return best;
	}

	return CELL_NONE;
}

// FUNCTION: GAMEMD 0x0056E7C0
bool MapClass::Is_Clear_To_Move(Cell const & cell, int width, int height, SpeedType speed, int zone, MZoneType check, int cell_height, bool checkbridge, bool block_overlays)
{
	for (int x = 0; x < width; x++) {
		for (int y = 0; y < height; y++) {
			Cell newcell = Cell(x,y) + cell;
			CellClass * cellptr = &Map[newcell];
			if ((block_overlays && cellptr->Overlay != OVERLAY_NONE) || !cellptr->Is_Clear_To_Move(speed, false, false, zone, check, cell_height, checkbridge)) {
				return(false);
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x0056E890
bool MapClass::Base_Region(Cell const & cell, HousesType & house, ZoneType & zone) const
{
	if (cell != CELL_NONE && In_Radar(cell)) {
		for (int index = HOUSE_FIRST; index < Houses.Count(); index++) {
			HouseClass * h = Houses[index];

			if (h && !h->IsDefeated && h->Center_Of_Base() != COORD_NONE) {
				zone = h->Which_Zone(cell);
				if (zone != ZONE_NONE) {
					house = h->Class->House;
					return(true);
				}
			}
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0056E990
void MapClass::Set_Bridge_End_State(Cell const & cell, bool damaged, bool recursive)
{
	CellClass * cellptr = &Map[cell];
	if (!recursive) {
		if (cellptr->ITType == ISOTILE_NONE || cellptr->ITType == ISOTILE_NONE_LEGACY) {
			return;
		}
		IsometricTileTypeClass * isotype = IsometricTileTypes[cellptr->ITType];
		if (!isotype->Is_Randomized(cellptr->SubTile)) {
			return;
		}
		Point2D point;
		TacticalMap->Coord_To_Pixel((Coord)cell, point);
		point.Y -= (ISO_TILE_PIXEL_H / 2) * cellptr->Height;
		TacticalMap->Register_Dirty_Area(Rect(point - Point2D(128, 128), 256, 256));
	}

	if (damaged != (bool)cellptr->IsBridgeDamaged) {
		cellptr->IsBridgeDamaged = damaged;
		IsometricTileType ittype = cellptr->ITType;
		Map.Radar_Background(cellptr->CellID);
		FacingType facing = FACING_FIRST;
		for (int i = 0; i < FACING_COUNT; i++) {
			Cell adjacent = AdjacentCell[(int)facing & 0x07] + cell;
			CellClass * c = &Map[adjacent];
			if (c->ITType == ittype) {
				Set_Bridge_End_State(adjacent, damaged, true);
			}
			facing = FacingType(unsigned(facing + FACING_45) % FACING_COUNT);
		}
	}
}

// FUNCTION: GAMEMD 0x0056EB80
void MapClass::Set_Bridge_Middle_State(Cell const & cell, IsometricTileType new_tile, IsometricTileType match_tile, int cell_height, bool recursive)
{
	CellClass * cellptr = &Map[cell];
	IsometricTileType old_tile;
	if (!recursive) {
		Point2D point;
		TacticalMap->Coord_To_Pixel((Coord)cell, point);
		point.Y -= (ISO_TILE_PIXEL_H / 2) * cellptr->Height;
		TacticalMap->Register_Dirty_Area(Rect(point - Point2D(128, 128), 256, 256));
		old_tile = cellptr->ITType;
		if (new_tile == old_tile) {
			return;
		}
	} else {
		old_tile = match_tile;
	}

	bool changed = cellptr->ITType != new_tile;
	if (changed) {
		cellptr->ITType = new_tile;
		cellptr->Recalc_Attributes(cell_height);
		Map.Radar_Background(cellptr->CellID);
		FacingType facing = FACING_FIRST;
		for (int i = 0; i < FACING_COUNT; i++) {
			Cell adjacent = Adjacent_Cell(cell, facing);
			CellClass * c = &Map[adjacent];
			bool matches = c->ITType == old_tile;
			if (matches) {
				Set_Bridge_Middle_State(adjacent, new_tile, old_tile, cell_height, true);
			}
			facing = FacingType(unsigned(facing + FACING_45) % FACING_COUNT);
		}
	}
}

// FUNCTION: GAMEMD 0x0056ED40
void MapClass::Internal_Damage_Train_Bridge_EW_BottomRight(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_EW_FULL4) {
			if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_EW_TRANSITION2) {
				adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_EW_DAMAGED;
			}
		} else {
			adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_EW_TRANSITION1;
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1);
	if (ittype == IsometricTileTypeClass::BridgeBottomRight1 || ittype == IsometricTileTypeClass::BridgeBottomRight2) {
		Set_Bridge_End_State(adjacent, true, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_OK) {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_OK), ISOTILE_INVALID, -1, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2)  {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
	}
}


// FUNCTION: GAMEMD 0x0056EE40
void MapClass::Internal_Damage_Train_Bridge_EW_TopLeft(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_EW_FULL4) {
			if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_EW_TRANSITION1) {
				adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_EW_DAMAGED;
			}
		} else {
			adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_EW_TRANSITION2;
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1);
	if (ittype == IsometricTileTypeClass::BridgeTopLeft1 || ittype == IsometricTileTypeClass::BridgeTopLeft2) {
		Set_Bridge_End_State(adjacent, true, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_OK) {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1), ISOTILE_INVALID, -1, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1)  {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
	}
}


// FUNCTION: GAMEMD 0x0056EF50
void MapClass::Internal_Destroy_Train_Bridge_EW_BottomRight(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_EW_DAMAGED) {
			if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_EW_END2) {
				Internal_Destroy_Train_Bridge_EW_BottomRight(adjacent, dir);
				adjacentptr->Set_Under_Rail_Bridge(FACING_N, false);
				adjacentptr->OverlayData = 0;
				adjacentptr->Overlay = OVERLAY_NONE;
				Map.Radar_Background(adjacentptr->CellID);
			}
		} else {
			adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_EW_END1;
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1);
	if (ittype != IsometricTileTypeClass::BridgeBottomRight1 && ittype != IsometricTileTypeClass::BridgeBottomRight2) {
		if (ittype == IsometricTileTypeClass::BridgeMiddle1 || ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2) {
			Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
		} else if (ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3) {
			Internal_Destroy_Train_Bridge_EW_BottomRight(adjacent, dir);
			if ((adjacentptr->SubTile & 1) != 0) {
				Map[adjacent + Cell(-1, 0)].Destroy_Bridge();
				Map[adjacent + Cell(-1, -1)].Destroy_Bridge();
				Map[adjacent + Cell(-1, 1)].Destroy_Bridge();
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent + Cell(-1, 0)].Height - BRIDGE_CELL_HEIGHT, 0);
			} else {
				Map[adjacent + Cell(0, 0)].Destroy_Bridge();
				Map[adjacent + Cell(0, -1)].Destroy_Bridge();
				Map[adjacent + Cell(0, 1)].Destroy_Bridge();
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent].Height - BRIDGE_CELL_HEIGHT, 0);
			}
		}
	} else {
		Set_Bridge_End_State(adjacent, true, false);
	}
}


// FUNCTION: GAMEMD 0x0056F2F0
void MapClass::Internal_Destroy_Train_Bridge_EW_TopLeft(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_EW_DAMAGED) {
			if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_EW_END1) {
				Internal_Destroy_Train_Bridge_EW_TopLeft(adjacent, dir);
				adjacentptr->Set_Under_Rail_Bridge(FACING_N, false);
				adjacentptr->OverlayData = 0;
				adjacentptr->Overlay = OVERLAY_NONE;
				Map.Radar_Background(adjacentptr->CellID);
			}
		} else {
			adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_EW_END2;
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1);
	if (ittype != IsometricTileTypeClass::BridgeTopLeft1 && ittype != IsometricTileTypeClass::BridgeTopLeft2) {
		if (ittype == IsometricTileTypeClass::BridgeMiddle1 || ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1) {
			Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
		} else if (ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3) {
			Internal_Destroy_Train_Bridge_EW_TopLeft(adjacent, dir);
			if ((adjacentptr->SubTile & 1) != 0) {
				Map[adjacent + Cell(-1, 0)].Destroy_Bridge();
				Map[adjacent + Cell(-1, -1)].Destroy_Bridge();
				Map[adjacent + Cell(-1, 1)].Destroy_Bridge();
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent + Cell(-1, 0)].Height - BRIDGE_CELL_HEIGHT, 0);
			} else {
				Map[adjacent + Cell(0, 0)].Destroy_Bridge();
				Map[adjacent + Cell(0, -1)].Destroy_Bridge();
				Map[adjacent + Cell(0, 1)].Destroy_Bridge();
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent].Height - BRIDGE_CELL_HEIGHT, 0);
			}
		}
	} else {
		Set_Bridge_End_State(adjacent, true, false);
	}
}


// FUNCTION: GAMEMD 0x0056F690
void MapClass::Internal_Damage_Train_Bridge_NS_BottomLeft(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData >= OVERLAYDATA_BRIDGE_NS_FULL1) {
			if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_NS_FULL4) {
				if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_NS_TRANSITION1) {
					adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_NS_DAMAGED;
				}
			} else {
				adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_NS_TRANSITION2;
			}
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1);
	if (ittype == IsometricTileTypeClass::BridgeBottomLeft1 || ittype == IsometricTileTypeClass::BridgeBottomLeft2) {
		Set_Bridge_End_State(adjacent, true, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_OK) {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_OK), ISOTILE_INVALID, -1, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2)  {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
	}
}


// FUNCTION: GAMEMD 0x0056F7A0
void MapClass::Internal_Damage_Train_Bridge_NS_TopRight(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData >= OVERLAYDATA_BRIDGE_NS_FULL1) {
			if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_NS_FULL4) {
				if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_NS_TRANSITION2) {
					adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_NS_DAMAGED;
				}
			} else {
				adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_NS_TRANSITION1;
			}
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1);
	if (ittype == IsometricTileTypeClass::BridgeTopRight1 || ittype == IsometricTileTypeClass::BridgeTopRight2) {
		Set_Bridge_End_State(adjacent, true, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_OK) {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1), ISOTILE_INVALID, -1, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1)  {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
	}
}

// FUNCTION: GAMEMD 0x0056F8B0
void MapClass::Internal_Destroy_Train_Bridge_NS_BottomLeft(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData >= OVERLAYDATA_BRIDGE_NS_FULL1) {
			if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_NS_DAMAGED) {
				if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_NS_END1) {
					Internal_Destroy_Train_Bridge_NS_BottomLeft(adjacent, dir);
					adjacentptr->Set_Under_Rail_Bridge(FACING_W, false);
					adjacentptr->OverlayData = 0;
					adjacentptr->Overlay = OVERLAY_NONE;
					Map.Radar_Background(adjacentptr->CellID);
				}
			} else {
				adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_NS_END2;
			}
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1);
	if (ittype != IsometricTileTypeClass::BridgeBottomLeft1 && ittype != IsometricTileTypeClass::BridgeBottomLeft2) {
		if (ittype == IsometricTileTypeClass::BridgeMiddle2 || ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2) {
			Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
		} else if (ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3) {
			Internal_Destroy_Train_Bridge_NS_BottomLeft(adjacent, dir);
			if (adjacentptr->SubTile > 4) {
				Map[adjacent + Cell(-1, -1)].Destroy_Bridge();
				Map[adjacent + Cell(0, -1)].Destroy_Bridge();
				Map[adjacent + Cell(1, -1)].Destroy_Bridge();
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent + Cell(0, -1)].Height - BRIDGE_CELL_HEIGHT, 0);
			} else {
				Map[adjacent + Cell(-1, 0)].Destroy_Bridge();
				Map[adjacent + Cell(0, 0)].Destroy_Bridge();
				Destroy_Bridge_At(adjacent + Cell(1, 0));
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent].Height - BRIDGE_CELL_HEIGHT, 0);
			}
		}
	} else {
		Set_Bridge_End_State(adjacent, true, false);
	}
}


// FUNCTION: GAMEMD 0x0056FC80
void MapClass::Internal_Destroy_Train_Bridge_NS_TopRight(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData >= OVERLAYDATA_BRIDGE_NS_FULL1) {
			if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_NS_DAMAGED) {
				if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_NS_END2) {
					Internal_Destroy_Train_Bridge_NS_TopRight(adjacent, dir);
					adjacentptr->Set_Under_Rail_Bridge(FACING_W, false);
					adjacentptr->OverlayData = 0;
					adjacentptr->Overlay = OVERLAY_NONE;
					Map.Radar_Background(adjacentptr->CellID);
				}
			} else {
				adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_NS_END1;
			}
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1);
	if (ittype != IsometricTileTypeClass::BridgeTopRight1 && ittype != IsometricTileTypeClass::BridgeTopRight2) {
		if (ittype == IsometricTileTypeClass::BridgeMiddle2 || ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1) {
			Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
		} else if (ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3) {
			Internal_Destroy_Train_Bridge_NS_TopRight(adjacent, dir);
			if (adjacentptr->SubTile > 4) {
				Map[adjacent + Cell(-1, -1)].Destroy_Bridge();
				Map[adjacent + Cell(0, -1)].Destroy_Bridge();
				Map[adjacent + Cell(1, -1)].Destroy_Bridge();
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent + Cell(0, -1)].Height - BRIDGE_CELL_HEIGHT, 0);
			} else {
				Map[adjacent + Cell(-1, 0)].Destroy_Bridge();
				Map[adjacent + Cell(0, 0)].Destroy_Bridge();
				Destroy_Bridge_At(adjacent + Cell(1, 0));
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::TrainBridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent].Height - BRIDGE_CELL_HEIGHT, 0);
			}
		}
	} else {
		Set_Bridge_End_State(adjacent, true, false);
	}
}

// FUNCTION: GAMEMD 0x00570050
void MapClass::Repair_Train_Bridge(Cell const & cell)
{
	for (int x = -2; x < 3; x++) {
		for (int y = -2; y < 3; y++) {
			if (Is_Low_Bridge(cell + Cell(x, y))) {
				Repair_Low_Bridge_Span(cell + Cell(x, y));
				return;
			}
		}
	}

	CellClass * cellptr = &Map[cell];

	FacingType facing = FACING_N;
	if (!cellptr->IsUnderBridge && !cellptr->WasUnderBridge) {
		for (int index = 0; index < FACING_COUNT; index++) {

			Cell adjacent = Adjacent_Cell(cell, facing);
			cellptr = &Map[adjacent];
			if (cellptr->IsUnderBridge || cellptr->WasUnderBridge) {
				break;
			}

			adjacent = Adjacent_Cell(adjacent, facing);
			cellptr = &Map[adjacent];
			if (cellptr->IsUnderBridge || cellptr->WasUnderBridge) {
				break;
			}

			adjacent = Adjacent_Cell(adjacent, facing);
			cellptr = &Map[adjacent];
			if (cellptr->IsUnderBridge || cellptr->WasUnderBridge) {
				break;
			}

			facing = Facing_Add(facing, FACING_45);
		}
	}

	if (!cellptr->IsUnderBridge && !cellptr->WasUnderBridge) {
		return;
	}

	Cell origin;
	if (cellptr->IsUnderBridge) {

		origin = cellptr->Get_Bridge_Deck_Cell();

	} else {

		int count = 0;
		FacingType step = cellptr->IsBridgeEastWest ? FACING_S : FACING_E;
		origin = cellptr->Fetch_CellID();
		bool found = false;
		for (; count < 4; count++) {
			origin = Adjacent_Cell(origin, step);
			if (!Map[origin].WasUnderBridge) {
				found = true;
				break;
			}
		}
		if (!found) {
			return;
		}

		FacingType back = Facing_Sub(step, FACING_180);
		origin = Adjacent_Cell(origin + AdjacentCell[(int)back & 7], back);
	}

	FacingType advance = cellptr->IsBridgeEastWest ? FACING_W : FACING_N;
	Cell spancell = origin;

	char zonechanged = 0;
	IsometricTileType ittype = ISOTILE_CLEAR;

	DynamicVectorClass<Cell> cells;

	Rect dirty;

	while (true) {

		if (!Map.In_Radar(spancell)) {
			break;
		}

		if (Array[spancell.X + spancell.Y * MAP_CELL_W] != NULL) {

			CellClass * spanptr = &Map[spancell];
			ittype = IsometricTileType(spanptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1);

			if ((ittype == IsometricTileTypeClass::BridgeTopLeft1
					|| ittype == IsometricTileTypeClass::BridgeTopLeft2) && 8 == spanptr->SubTile) {
				Set_Bridge_End_State(spancell, false, false);
				Repair_Train_Bridge_Span(&Map[spancell], FACING_E, &dirty);
				TacticalMap->Register_Dirty_Area(dirty, false);
				break;
			}

			if ((ittype == IsometricTileTypeClass::BridgeMiddle1
					|| ittype == IsometricTileTypeClass::BridgeMiddle1 + 3
					|| ittype == IsometricTileTypeClass::BridgeMiddle1 + 4
					|| ittype == IsometricTileTypeClass::BridgeMiddle1 + 1
					|| ittype == IsometricTileTypeClass::BridgeMiddle1 + 2) && spanptr->SubTile == 5) {

				if (ittype == IsometricTileTypeClass::BridgeMiddle1 + 4) {

					Set_Bridge_Middle_State(spancell, IsometricTileType(IsometricTileTypeClass::BridgeMiddle1 + IsometricTileTypeClass::TrainBridgeSet - 1), ISOTILE_INVALID, -1, false);

					Cell middle = Adjacent_Cell(spancell, FACING_W);
					Map[middle].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(middle, FACING_N)].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(middle, FACING_S)].Height += BRIDGE_CELL_HEIGHT;

					zonechanged = Register_Subzone_Connections(middle);

					for (int dx = 0; dx < 2; dx++) {
						for (int dy = -2; dy < 3; dy++) {
							cells.Add(Cell(middle + Cell(dx, dy)));
						}
					}
				}

				Repair_Train_Bridge(spancell + Cell(-2, 0));
				Repair_Train_Bridge_Span(&Map[spancell], FACING_E, &dirty);
				TacticalMap->Register_Dirty_Area(dirty, false);
				break;
			}

			if ((ittype == IsometricTileTypeClass::BridgeTopRight1
					|| ittype == IsometricTileTypeClass::BridgeTopRight2) && spanptr->SubTile == 12) {
				Set_Bridge_End_State(spancell, false, false);
				Repair_Train_Bridge_Span(&Map[spancell], FACING_S, &dirty);
				TacticalMap->Register_Dirty_Area(dirty, false);
				break;
			}

			if ((ittype == IsometricTileTypeClass::BridgeMiddle2
					|| ittype == IsometricTileTypeClass::BridgeMiddle2 + 3
					|| ittype == IsometricTileTypeClass::BridgeMiddle2 + 4
					|| ittype == IsometricTileTypeClass::BridgeMiddle2 + 1
					|| ittype == IsometricTileTypeClass::BridgeMiddle2 + 2) && spanptr->SubTile == 7) {

				if (ittype == IsometricTileTypeClass::BridgeMiddle2 + 4) {

					Set_Bridge_Middle_State(spancell, IsometricTileType(IsometricTileTypeClass::BridgeMiddle2 + IsometricTileTypeClass::TrainBridgeSet - 1), ISOTILE_INVALID, -1, false);

					Cell middle = Adjacent_Cell(spancell, FACING_N);
					Map[middle].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(middle, FACING_E)].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(middle, FACING_W)].Height += BRIDGE_CELL_HEIGHT;

					zonechanged = Register_Subzone_Connections(middle);

					for (int dy = 0; dy < 2; dy++) {
						for (int dx = -2; dx < 3; dx++) {
							cells.Add(Cell(middle + Cell(dx, dy)));
						}
					}
				}

				Repair_Train_Bridge(spancell + Cell(0, -2));
				Repair_Train_Bridge_Span(&Map[spancell], FACING_S, &dirty);
				TacticalMap->Register_Dirty_Area(dirty, false);
				break;
			}
		}

		spancell = Adjacent_Cell(spancell, advance);
	}

	if (zonechanged) {
		Zone_Reset();
	}

	if (cells.Count() > 0) {
		Recalc_Cells_In_List(cells);
	}
}

// FUNCTION: GAMEMD 0x00570AE0
bool MapClass::Destroy_Train_Bridge_Span(Cell const &cell, FacingType dir, Rect *dirty)
{
	CellClass *cellptr = &Map[cell];
	int count = 1;
	CellClass *startptr;
	bool was_owner;
	Cell ownercell;
	bool sprung;
	int index;
	Cell spanstart = Adjacent_Cell(cellptr->Fetch_CellID(), dir);
	Cell lastcell = spanstart;
	int ittype;

	while (true) {
		lastcell = Adjacent_Cell(cellptr->Fetch_CellID(), dir);
		cellptr = &Map[lastcell];
		ittype = int(cellptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1);

		if (dir == FACING_E) {
			if (ittype == IsometricTileTypeClass::BridgeBottomRight1 && cellptr->SubTile == 4 ||
			    ittype == IsometricTileTypeClass::BridgeBottomRight2 && cellptr->SubTile == 4 ||
			    (ittype == IsometricTileTypeClass::BridgeMiddle1 ||
			     ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3 ||
			     ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1 ||
			     ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2) &&
			        cellptr->SubTile == 4) {
				break;
			}
		} else if (dir == FACING_S && (ittype == IsometricTileTypeClass::BridgeBottomLeft1 && cellptr->SubTile == 2 ||
		                               ittype == IsometricTileTypeClass::BridgeBottomLeft2 && cellptr->SubTile == 2 ||
		                               (ittype == IsometricTileTypeClass::BridgeMiddle2 ||
		                                ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3 ||
		                                ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1 ||
		                                ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2) &&
		                                   cellptr->SubTile == 2)) {
			break;
		}
		if (++count >= 30)
			break;
	}

	if (count != 30) {
		startptr = &Map[cell];

		if (dirty != NULL) {
			Point2D startpix;
			TacticalMap->Coord_To_Pixel(Coord(cell, LEVEL_LEPTON_H * startptr->Height), startpix);

			Point2D endpix;
			TacticalMap->Coord_To_Pixel(Coord(lastcell, LEVEL_LEPTON_H * startptr->Height), endpix);

			Rect bounds;
			bounds.X = min(startpix.X, endpix.X) - 64;
			bounds.Y = min(startpix.Y, endpix.Y) - 64;
			bounds.Width = abs(startpix.X - endpix.X) + 128;
			bounds.Height = abs(startpix.Y - endpix.Y) + 128;
			*dirty = Union(*dirty, bounds);
		}

		was_owner = false;
		ownercell = Cell(-1, -1);
		sprung = false;

		for (index = 0; index < count; index++) {
			if (startptr->IsBridgeDeck && was_owner) {
				ownercell = startptr->CellID;
			}
			if (!startptr->IsBridgeDeck && !was_owner && ownercell != Cell(-1, -1)) {
				Cell behind = Adjacent_Cell_L(startptr->Fetch_CellID(), Facing_Sub(dir, FACING_180));
				CellClass *behindptr = &Map[behind];
				if (dir == FACING_E) {
					behindptr->Set_Under_Rail_Bridge(FACING_N, false);
				} else {
					behindptr->Set_Under_Rail_Bridge(FACING_W, false);
				}
				behindptr->OverlayData = 0;
				behindptr->Overlay = OVERLAY_NONE;
				Map.Radar_Background(behindptr->CellID);
				Destroy_Train_Bridge_Span(cell, dir, dirty);
				return (true);
			}

			was_owner = !startptr->IsBridgeDeck;
			if (was_owner && !sprung) {
				sprung = true;
				Spring_Bridge_Destruction_Triggers(spanstart, lastcell);
			}

			Cell next = Adjacent_Cell(startptr->Fetch_CellID(), dir);
			startptr = &Map[next];
		}
	}

	return (false);
}

// FUNCTION: GAMEMD 0x00571050
void MapClass::Destroy_Train_Bridge_Connections(Cell const & cell)
{
	CellClass * cellptr = &InvalidCell;
	int facing = FACING_N;
	for (int index = 0; index < FACING_COUNT; index++) {
		Cell adjacent = Adjacent_Cell(cell, FacingType(facing));
		cellptr = &Map[adjacent];
		if (cellptr->IsUnderBridge || cellptr->WasUnderBridge) {
			break;
		}
		facing = Facing_Add(facing, FACING_NE);
	}

	if (!cellptr->IsUnderBridge && !cellptr->WasUnderBridge) {
		return;
	}

	Cell origin;
	if (cellptr->IsUnderBridge) {
		origin = cellptr->Get_Bridge_Deck_Cell();
	} else {
		Cell walk = cellptr->Fetch_CellID();
		int count = 0;
		int step;
		if (cellptr->IsBridgeEastWest) {
			step = FACING_S;
		} else {
			step = FACING_E;
		}
		CellClass * walkptr;
		while (true) {
			Cell next = Adjacent_Cell(walk, FacingType(step));
			walk = next;
			walkptr = &Map[next];
			if (walkptr->WasUnderBridge) {
				if (++count >= 4) {
					return;
				}
			} else {
				break;
			}
		}
		FacingType back = Facing_Sub(step, FACING_S);
		origin = Adjacent_Cell(walk + AdjacentCell[back & 7], back);
	}

	int advance = cellptr->IsBridgeEastWest ? FACING_W : FACING_N;
	Rect dirty = RECT_NONE;
	Cell current = origin;

	while (current.X >= MapRect.X) {
		if (current.X > MapRect.X + MapRect.Width) {
			return;
		}
		if (current.Y < MapRect.Y || current.Y > MapRect.Y + MapRect.Height) {
			return;
		}

		int cellnum = current.X + current.Y * MAP_CELL_W;
		if (Array[cellnum] != NULL) {
			CellClass * spanptr = &Map[current];
			int ittype = spanptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1;

			if ((ittype == IsometricTileTypeClass::BridgeTopLeft1 || ittype == IsometricTileTypeClass::BridgeTopLeft2) && spanptr->SubTile == 8) {
				if (Destroy_Train_Bridge_Span(current, FACING_E, &dirty)) {
					if (dirty != RECT_NONE) {
						TacticalMap->Register_Dirty_Area(dirty, false);
					}
				}
				return;
			}

			if ((ittype == IsometricTileTypeClass::BridgeMiddle1 || ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3 ||
				ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1 || ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2) &&
				spanptr->SubTile == 5) {
				if (Destroy_Train_Bridge_Span(current, FACING_E, &dirty)) {
					if (dirty != RECT_NONE) {
						TacticalMap->Register_Dirty_Area(dirty, false);
					}
				}
				return;
			}

			if ((ittype == IsometricTileTypeClass::BridgeTopRight1 || ittype == IsometricTileTypeClass::BridgeTopRight2) && spanptr->SubTile == 12) {
				if (Destroy_Train_Bridge_Span(current, FACING_S, &dirty)) {
					if (dirty != RECT_NONE) {
						TacticalMap->Register_Dirty_Area(dirty, false);
					}
				}
				return;
			}

			if ((ittype == IsometricTileTypeClass::BridgeMiddle2 || ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3 ||
				ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2 || ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1) &&
				spanptr->SubTile == 7) {
				if (Destroy_Train_Bridge_Span(current, FACING_S, &dirty)) {
					if (dirty != RECT_NONE) {
						TacticalMap->Register_Dirty_Area(dirty, false);
					}
				}
				return;
			}
		}

		current = Adjacent_Cell(current, FacingType(advance));
	}
}

// FUNCTION: GAMEMD 0x00571490
bool MapClass::Damage_Train_Bridge(Cell const & cell)
{
	CellClass * bridge_deck_cell = &Map[cell];
	int ittype = bridge_deck_cell->ITType - IsometricTileTypeClass::TrainBridgeSet + 1;

	if (!bridge_deck_cell->IsUnderBridge) {
		bool valid_span =
			ittype == IsometricTileTypeClass::BridgeMiddle1 ||
			ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1 ||
			ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2 ||
			ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3 ||
			ittype == IsometricTileTypeClass::BridgeMiddle2 ||
			ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1 ||
			ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2 ||
			ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3;
		if (!valid_span) {
			return(false);
		}
	}

	if (!bridge_deck_cell->IsUnderBridge) {
		int subtile = bridge_deck_cell->SubTile;
		CellClass * middle_cellptr;

		if (ittype == IsometricTileTypeClass::BridgeMiddle1 ||
				ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3 ||
				ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1 ||
				ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2) {
			if ((subtile & 1) != 0) {
				return(false);
			}

			Cell middle_cell = bridge_deck_cell->CellID;
			while (subtile != 4) {
				if (subtile < 4) {
					middle_cell = Adjacent_Cell(middle_cell, FACING_S);
				} else {
					middle_cell = Adjacent_Cell(middle_cell, FACING_N);
				}
				subtile = Map[middle_cell].SubTile;
			}

			middle_cellptr = &Map[middle_cell];

			if (ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3) {
				Cell zone_cell = middle_cellptr->CellID;

				if ((middle_cellptr->SubTile & 1) != 0) {
					zone_cell += Cell(-1, 0);
					Map[middle_cell + Cell(-1, -1)].Destroy_Bridge();
					Map[middle_cell + Cell(-1, 0)].Destroy_Bridge();
					Map[middle_cell + Cell(-1, 1)].Destroy_Bridge();

					Cell cellid = middle_cellptr->Fetch_CellID();
					Set_Bridge_Middle_State(
						middle_cellptr->Fetch_CellID(),
						IsometricTileType(IsometricTileTypeClass::TrainBridgeSet +
							IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3),
						ISOTILE_INVALID,
						Map[cellid + Cell(-1, 0)].Height - BRIDGE_CELL_HEIGHT,
						false
					);
				} else {
					Map[middle_cell + Cell(0, -1)].Destroy_Bridge();
					Map[Cell(middle_cell.X, middle_cell.Y)].Destroy_Bridge();
					Map[middle_cell + Cell(0, 1)].Destroy_Bridge();

					Set_Bridge_Middle_State(
						middle_cellptr->Fetch_CellID(),
						IsometricTileType(IsometricTileTypeClass::TrainBridgeSet +
							IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3),
						ISOTILE_INVALID,
						middle_cellptr->Height - BRIDGE_CELL_HEIGHT,
						false
					);
				}

				Internal_Destroy_Train_Bridge_EW_BottomRight(
					middle_cellptr->Fetch_CellID(), FACING_E);
				Internal_Destroy_Train_Bridge_EW_TopLeft(
					middle_cellptr->Fetch_CellID(), FACING_W);

				Destroy_Train_Bridge_Connections(
					Adjacent_Cell(middle_cellptr->Fetch_CellID(), FACING_W));
				Destroy_Train_Bridge_Connections(
					Adjacent_Cell(middle_cellptr->Fetch_CellID(), FACING_E));

				if (Unregister_Subzone_Connections(zone_cell)) {
					Zone_Reset();
				}

				DynamicVectorClass<Cell> cells;
				for (int x = 0; x < 2; x++) {
					for (int y = -2; y < 3; y++) {
						cells.Add(Cell(zone_cell + Cell(x, y)));
					}
				}
				Map.Recalc_Cells_In_List(cells);
			}

			if (ittype == IsometricTileTypeClass::BridgeMiddle1 ||
					ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1 ||
					ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2) {
				Set_Bridge_Middle_State(
					middle_cellptr->Fetch_CellID(),
					IsometricTileType(IsometricTileTypeClass::TrainBridgeSet +
						IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2),
					ISOTILE_INVALID,
					-1,
					false
				);
				Internal_Damage_Train_Bridge_EW_BottomRight(
					middle_cellptr->Fetch_CellID(), FACING_E);
				Internal_Damage_Train_Bridge_EW_TopLeft(
					middle_cellptr->Fetch_CellID(), FACING_W);
			}

			return(false);
		} else {
			if (subtile > 4) {
				return(false);
			}

			Cell middle_cell = bridge_deck_cell->CellID;
			while (subtile != 2) {
				if (subtile < 2) {
					middle_cell = Adjacent_Cell(middle_cell, FACING_E);
				} else {
					middle_cell = Adjacent_Cell(middle_cell, FACING_W);
				}
				subtile = Map[middle_cell].SubTile;
			}

			middle_cellptr = &Map[middle_cell];

			if (ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3) {
				Cell zone_cell = middle_cellptr->CellID;

				if (middle_cellptr->SubTile > 4) {
					zone_cell += Cell(0, -1);
					Map[middle_cell + Cell(-1, -1)].Destroy_Bridge();
					Map[middle_cell + Cell(0, -1)].Destroy_Bridge();
					Map[middle_cell + Cell(1, -1)].Destroy_Bridge();

					Cell cellid = middle_cellptr->Fetch_CellID();
					Set_Bridge_Middle_State(
						middle_cellptr->Fetch_CellID(),
						IsometricTileType(IsometricTileTypeClass::TrainBridgeSet +
							IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3),
						ISOTILE_INVALID,
						Map[cellid + Cell(0, -1)].Height - BRIDGE_CELL_HEIGHT,
						false
					);
				} else {
					Map[middle_cell + Cell(-1, 0)].Destroy_Bridge();
					Map[Cell(middle_cell.X, middle_cell.Y)].Destroy_Bridge();
					Map[middle_cell + Cell(1, 0)].Destroy_Bridge();

					Set_Bridge_Middle_State(
						middle_cellptr->Fetch_CellID(),
						IsometricTileType(IsometricTileTypeClass::TrainBridgeSet +
							IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3),
						ISOTILE_INVALID,
						middle_cellptr->Height - BRIDGE_CELL_HEIGHT,
						false
					);
				}

				Internal_Destroy_Train_Bridge_NS_BottomLeft(
					middle_cellptr->Fetch_CellID(), FACING_S);
				Internal_Destroy_Train_Bridge_NS_TopRight(
					middle_cellptr->Fetch_CellID(), FACING_N);

				Destroy_Train_Bridge_Connections(
					Adjacent_Cell(middle_cellptr->Fetch_CellID(), FACING_N));
				Destroy_Train_Bridge_Connections(
					Adjacent_Cell(middle_cellptr->Fetch_CellID(), FACING_S));

				if (Unregister_Subzone_Connections(zone_cell)) {
					Zone_Reset();
				}

				DynamicVectorClass<Cell> cells;
				for (int y = 0; y < 2; y++) {
					for (int x = -2; x < 3; x++) {
						cells.Add(Cell(zone_cell + Cell(x, y)));
					}
				}
				Map.Recalc_Cells_In_List(cells);
			}

			if (ittype == IsometricTileTypeClass::BridgeMiddle2 ||
					ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1 ||
					ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2) {
				Set_Bridge_Middle_State(
					middle_cellptr->Fetch_CellID(),
					IsometricTileType(IsometricTileTypeClass::TrainBridgeSet +
						IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2),
					ISOTILE_INVALID,
					-1,
					false
				);
				Internal_Damage_High_Bridge_NS_BottomLeft(
					middle_cellptr->Fetch_CellID(), FACING_S);
				Internal_Damage_High_Bridge_NS_TopRight(
					middle_cellptr->Fetch_CellID(), FACING_N);
			}

			return(false);
		}
	} else {
		if (!bridge_deck_cell->IsBridgeDeck) {
			bridge_deck_cell = bridge_deck_cell->BridgeDeckCell;
		}

		int overlay_data = bridge_deck_cell->OverlayData;
		FacingType dir =
			overlay_data < OVERLAYDATA_BRIDGE_NS_FULL1 ? FACING_E : FACING_S;

		switch (overlay_data) {
			case OVERLAYDATA_BRIDGE_EW_FULL1:
			case OVERLAYDATA_BRIDGE_EW_FULL2:
			case OVERLAYDATA_BRIDGE_EW_FULL3:
			case OVERLAYDATA_BRIDGE_EW_FULL4:
			case OVERLAYDATA_BRIDGE_EW_TRANSITION1:
			case OVERLAYDATA_BRIDGE_EW_TRANSITION2:
				bridge_deck_cell->OverlayData = OVERLAYDATA_BRIDGE_EW_DAMAGED;
				Internal_Damage_Train_Bridge_EW_BottomRight(
					bridge_deck_cell->Fetch_CellID(), dir);
				Internal_Damage_Train_Bridge_EW_TopLeft(
					bridge_deck_cell->Fetch_CellID(), Facing_Sub(dir, FACING_180));
				return(false);

			case OVERLAYDATA_BRIDGE_EW_DAMAGED:
				Internal_Destroy_Train_Bridge_EW_BottomRight(
					bridge_deck_cell->Fetch_CellID(), dir);
				Internal_Destroy_Train_Bridge_EW_TopLeft(
					bridge_deck_cell->Fetch_CellID(), Facing_Sub(dir, FACING_180));
				bridge_deck_cell->Set_Under_Rail_Bridge(FACING_N, false);
				bridge_deck_cell->OverlayData = 0;
				bridge_deck_cell->Overlay = OVERLAY_NONE;
				Destroy_Train_Bridge_Connections(cell);
				if (Unregister_Subzone_Connections(bridge_deck_cell->CellID)) {
					Zone_Reset();
				}
				return(true);

			case OVERLAYDATA_BRIDGE_EW_END1:
				Internal_Destroy_Train_Bridge_EW_BottomRight(
					bridge_deck_cell->Fetch_CellID(), dir);
				bridge_deck_cell->Set_Under_Rail_Bridge(FACING_N, false);
				bridge_deck_cell->OverlayData = 0;
				bridge_deck_cell->Overlay = OVERLAY_NONE;
				Destroy_Train_Bridge_Connections(cell);
				if (Unregister_Subzone_Connections(bridge_deck_cell->CellID)) {
					Zone_Reset();
				}
				return(true);

			case OVERLAYDATA_BRIDGE_EW_END2:
				Internal_Destroy_Train_Bridge_EW_TopLeft(
					bridge_deck_cell->Fetch_CellID(), Facing_Sub(dir, FACING_180));
				bridge_deck_cell->Set_Under_Rail_Bridge(FACING_N, false);
				bridge_deck_cell->OverlayData = 0;
				bridge_deck_cell->Overlay = OVERLAY_NONE;
				Destroy_Train_Bridge_Connections(cell);
				if (Unregister_Subzone_Connections(bridge_deck_cell->CellID)) {
					Zone_Reset();
				}
				return(true);

			case OVERLAYDATA_BRIDGE_NS_FULL1:
			case OVERLAYDATA_BRIDGE_NS_FULL2:
			case OVERLAYDATA_BRIDGE_NS_FULL3:
			case OVERLAYDATA_BRIDGE_NS_FULL4:
			case OVERLAYDATA_BRIDGE_NS_TRANSITION1:
			case OVERLAYDATA_BRIDGE_NS_TRANSITION2:
				bridge_deck_cell->OverlayData = OVERLAYDATA_BRIDGE_NS_DAMAGED;
				Internal_Damage_Train_Bridge_NS_BottomLeft(
					bridge_deck_cell->Fetch_CellID(), dir);
				Internal_Damage_Train_Bridge_NS_TopRight(
					bridge_deck_cell->Fetch_CellID(), Facing_Sub(dir, FACING_180));
				return(false);

			case OVERLAYDATA_BRIDGE_NS_DAMAGED:
				Internal_Destroy_Train_Bridge_NS_BottomLeft(
					bridge_deck_cell->Fetch_CellID(), dir);
				Internal_Destroy_Train_Bridge_NS_TopRight(
					bridge_deck_cell->Fetch_CellID(), Facing_Sub(dir, FACING_180));
				bridge_deck_cell->Set_Under_Rail_Bridge(FACING_W, false);
				bridge_deck_cell->OverlayData = 0;
				bridge_deck_cell->Overlay = OVERLAY_NONE;
				Destroy_Train_Bridge_Connections(cell);
				if (Unregister_Subzone_Connections(bridge_deck_cell->CellID)) {
					Zone_Reset();
				}
				return(true);

			case OVERLAYDATA_BRIDGE_NS_END1:
				Internal_Destroy_Train_Bridge_NS_TopRight(
					bridge_deck_cell->Fetch_CellID(), Facing_Sub(dir, FACING_180));
				bridge_deck_cell->Set_Under_Rail_Bridge(FACING_W, false);
				bridge_deck_cell->OverlayData = 0;
				bridge_deck_cell->Overlay = OVERLAY_NONE;
				Destroy_Train_Bridge_Connections(cell);
				if (Unregister_Subzone_Connections(bridge_deck_cell->CellID)) {
					Zone_Reset();
				}
				return(true);

			case OVERLAYDATA_BRIDGE_NS_END2:
				Internal_Destroy_Train_Bridge_NS_BottomLeft(
					bridge_deck_cell->Fetch_CellID(), dir);
				bridge_deck_cell->Set_Under_Rail_Bridge(FACING_W, false);
				bridge_deck_cell->OverlayData = 0;
				bridge_deck_cell->Overlay = OVERLAY_NONE;
				Destroy_Train_Bridge_Connections(cell);
				if (Unregister_Subzone_Connections(bridge_deck_cell->CellID)) {
					Zone_Reset();
				}
				return(true);

			default:
				return(false);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00572230
void MapClass::Internal_Damage_High_Bridge_EW_BottomRight(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_EW_FULL4) {
			if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_EW_TRANSITION2) {
				adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_EW_DAMAGED;
			}
		} else {
			adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_EW_TRANSITION1;
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::BridgeSet + 1);
	if (ittype == IsometricTileTypeClass::BridgeBottomRight1 || ittype == IsometricTileTypeClass::BridgeBottomRight2) {
		Set_Bridge_End_State(adjacent, true, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_OK) {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_OK), ISOTILE_INVALID, -1, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2)  {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
	}
}


// FUNCTION: GAMEMD 0x00572330
void MapClass::Internal_Damage_High_Bridge_EW_TopLeft(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_EW_FULL4) {
			if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_EW_TRANSITION1) {
				adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_EW_DAMAGED;
			}
		} else {
			adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_EW_TRANSITION2;
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::BridgeSet + 1);
	if (ittype == IsometricTileTypeClass::BridgeTopLeft1 || ittype == IsometricTileTypeClass::BridgeTopLeft2) {
		Set_Bridge_End_State(adjacent, true, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_OK) {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1), ISOTILE_INVALID, -1, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1)  {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
	}
}


// FUNCTION: GAMEMD 0x00572440
void MapClass::Internal_Destroy_High_Bridge_EW_BottomRight(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_EW_DAMAGED) {
			if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_EW_END2) {
				Internal_Destroy_High_Bridge_EW_BottomRight(adjacent, dir);
				adjacentptr->Set_Under_Bridge(FACING_N, false);
				adjacentptr->OverlayData = 0;
				adjacentptr->Overlay = OVERLAY_NONE;
				Map.Radar_Background(adjacentptr->CellID);
			}
		} else {
			adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_EW_END1;
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::BridgeSet + 1);
	if (ittype != IsometricTileTypeClass::BridgeBottomRight1 && ittype != IsometricTileTypeClass::BridgeBottomRight2) {
		if (ittype == IsometricTileTypeClass::BridgeMiddle1 || ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2) {
			Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
		} else if (ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3) {
			Internal_Destroy_High_Bridge_EW_BottomRight(adjacent, dir);
			if ((adjacentptr->SubTile & 1) != 0) {
				Map[adjacent + Cell(-1, 0)].Destroy_Bridge();
				Map[adjacent + Cell(-1, -1)].Destroy_Bridge();
				Map[adjacent + Cell(-1, 1)].Destroy_Bridge();
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent + Cell(-1, 0)].Height - BRIDGE_CELL_HEIGHT, 0);
			} else {
				Map[adjacent + Cell(0, 0)].Destroy_Bridge();
				Map[adjacent + Cell(0, -1)].Destroy_Bridge();
				Map[adjacent + Cell(0, 1)].Destroy_Bridge();
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent].Height - BRIDGE_CELL_HEIGHT, 0);
			}
		}
	} else {
		Set_Bridge_End_State(adjacent, true, false);
	}
}


// FUNCTION: GAMEMD 0x005727E0
void MapClass::Internal_Destroy_High_Bridge_EW_TopLeft(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_EW_DAMAGED) {
			if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_EW_END1) {
				Internal_Destroy_High_Bridge_EW_TopLeft(adjacent, dir);
				adjacentptr->Set_Under_Bridge(FACING_N, false);
				adjacentptr->OverlayData = 0;
				adjacentptr->Overlay = OVERLAY_NONE;
				Map.Radar_Background(adjacentptr->CellID);
			}
		} else {
			adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_EW_END2;
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::BridgeSet + 1);
	if (ittype != IsometricTileTypeClass::BridgeTopLeft1 && ittype != IsometricTileTypeClass::BridgeTopLeft2) {
		if (ittype == IsometricTileTypeClass::BridgeMiddle1 || ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1) {
			Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
		} else if (ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3) {
			Internal_Destroy_High_Bridge_EW_TopLeft(adjacent, dir);
			if ((adjacentptr->SubTile & 1) != 0) {
				Map[adjacent + Cell(-1, 0)].Destroy_Bridge();
				Map[adjacent + Cell(-1, -1)].Destroy_Bridge();
				Map[adjacent + Cell(-1, 1)].Destroy_Bridge();
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent + Cell(-1, 0)].Height - BRIDGE_CELL_HEIGHT, 0);
			} else {
				Map[adjacent + Cell(0, 0)].Destroy_Bridge();
				Map[adjacent + Cell(0, -1)].Destroy_Bridge();
				Map[adjacent + Cell(0, 1)].Destroy_Bridge();
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent].Height - BRIDGE_CELL_HEIGHT, 0);
			}
		}
	} else {
		Set_Bridge_End_State(adjacent, true, false);
	}
}


// FUNCTION: GAMEMD 0x00572B80
void MapClass::Internal_Damage_High_Bridge_NS_BottomLeft(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData >= OVERLAYDATA_BRIDGE_NS_FULL1) {
			if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_NS_FULL4) {
				if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_NS_TRANSITION1) {
					adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_NS_DAMAGED;
				}
			} else {
				adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_NS_TRANSITION2;
			}
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::BridgeSet + 1);
	if (ittype == IsometricTileTypeClass::BridgeBottomLeft1 || ittype == IsometricTileTypeClass::BridgeBottomLeft2) {
		Set_Bridge_End_State(adjacent, true, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_OK) {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_OK), ISOTILE_INVALID, -1, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2)  {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
	}
}


// FUNCTION: GAMEMD 0x00572C90
void MapClass::Internal_Damage_High_Bridge_NS_TopRight(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData >= OVERLAYDATA_BRIDGE_NS_FULL1) {
			if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_NS_FULL4) {
				if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_NS_TRANSITION2) {
					adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_NS_DAMAGED;
				}
			} else {
				adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_NS_TRANSITION1;
			}
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::BridgeSet + 1);
	if (ittype == IsometricTileTypeClass::BridgeTopRight1 || ittype == IsometricTileTypeClass::BridgeTopRight2) {
		Set_Bridge_End_State(adjacent, true, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_OK) {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1), ISOTILE_INVALID, -1, false);
	} else if (ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1)  {
		Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
	}
}


// FUNCTION: GAMEMD 0x00572DA0
void MapClass::Internal_Destroy_High_Bridge_NS_BottomLeft(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData >= OVERLAYDATA_BRIDGE_NS_FULL1) {
			if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_NS_DAMAGED) {
				if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_NS_END1) {
					Internal_Destroy_High_Bridge_NS_BottomLeft(adjacent, dir);
					adjacentptr->Set_Under_Bridge(FACING_W, false);
					adjacentptr->OverlayData = 0;
					adjacentptr->Overlay = OVERLAY_NONE;
					Map.Radar_Background(adjacentptr->CellID);
				}
			} else {
				adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_NS_END2;
			}
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::BridgeSet + 1);
	if (ittype != IsometricTileTypeClass::BridgeBottomLeft1 && ittype != IsometricTileTypeClass::BridgeBottomLeft2) {
		if (ittype == IsometricTileTypeClass::BridgeMiddle2 || ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2) {
			Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
		} else if (ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3) {
			Internal_Destroy_High_Bridge_NS_BottomLeft(adjacent, dir);
			if (adjacentptr->SubTile > 4) {
				Map[adjacent + Cell(-1, -1)].Destroy_Bridge();
				Map[adjacent + Cell(0, -1)].Destroy_Bridge();
				Map[adjacent + Cell(1, -1)].Destroy_Bridge();
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent + Cell(0, -1)].Height - BRIDGE_CELL_HEIGHT, 0);
			} else {
				Map[adjacent + Cell(-1, 0)].Destroy_Bridge();
				Map[adjacent + Cell(0, 0)].Destroy_Bridge();
				Destroy_Bridge_At(adjacent + Cell(1, 0));
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent].Height - BRIDGE_CELL_HEIGHT, 0);
			}
		}
	} else {
		Set_Bridge_End_State(adjacent, true, false);
	}
}


// FUNCTION: GAMEMD 0x00573170
void MapClass::Internal_Destroy_High_Bridge_NS_TopRight(Cell const & cell, FacingType dir)
{
	Cell adjacent = Adjacent_Cell(cell, dir);
	CellClass * adjacentptr = &Map[adjacent];
	if (adjacentptr->IsBridgeDeck) {
		if (adjacentptr->OverlayData >= OVERLAYDATA_BRIDGE_NS_FULL1) {
			if (adjacentptr->OverlayData > OVERLAYDATA_BRIDGE_NS_DAMAGED) {
				if (adjacentptr->OverlayData == OVERLAYDATA_BRIDGE_NS_END2) {
					Internal_Destroy_High_Bridge_NS_TopRight(adjacent, dir);
					adjacentptr->Set_Under_Bridge(FACING_W, false);
					adjacentptr->OverlayData = 0;
					adjacentptr->Overlay = OVERLAY_NONE;
					Map.Radar_Background(adjacentptr->CellID);
				}
			} else {
				adjacentptr->OverlayData = OVERLAYDATA_BRIDGE_NS_END1;
			}
		}
	}
	IsometricTileType ittype = IsometricTileType(adjacentptr->ITType - IsometricTileTypeClass::BridgeSet + 1);
	if (ittype != IsometricTileTypeClass::BridgeTopRight1 && ittype != IsometricTileTypeClass::BridgeTopRight2) {
		if (ittype == IsometricTileTypeClass::BridgeMiddle2 || ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1) {
			Set_Bridge_Middle_State(adjacent, IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2), ISOTILE_INVALID, -1, false);
		} else if (ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3) {
			Internal_Destroy_High_Bridge_NS_TopRight(adjacent, dir);
			if (adjacentptr->SubTile > 4) {
				Map[adjacent + Cell(-1, -1)].Destroy_Bridge();
				Map[adjacent + Cell(0, -1)].Destroy_Bridge();
				Map[adjacent + Cell(1, -1)].Destroy_Bridge();
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent + Cell(0, -1)].Height - BRIDGE_CELL_HEIGHT, 0);
			} else {
				Map[adjacent + Cell(-1, 0)].Destroy_Bridge();
				Map[adjacent + Cell(0, 0)].Destroy_Bridge();
				Destroy_Bridge_At(adjacent + Cell(1, 0));
				Set_Bridge_Middle_State(adjacent,  IsometricTileType(IsometricTileTypeClass::BridgeSet + IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3), ISOTILE_INVALID, Map[adjacent].Height - BRIDGE_CELL_HEIGHT, 0);
			}
		}
	} else {
		Set_Bridge_End_State(adjacent, true, false);
	}
}

// FUNCTION: GAMEMD 0x00573540
void MapClass::Repair_Bridge(Cell const & cell)
{
	for (int x = -2; x < 3; x++) {
		for (int y = -2; y < 3; y++) {
			if (Is_Low_Bridge2(cell + Cell(x, y))) {
				Repair_Low_Bridge2_Span(cell + Cell(x, y));
				return;
			}
		}
	}

	CellClass * cellptr = &Map[cell];
	FacingType step;
	FacingType facing = FACING_N;
	if (!cellptr->IsUnderBridge && !cellptr->WasUnderBridge) {
		for (int index = 0; index < FACING_COUNT; index++) {

			Cell adjacent = Adjacent_Cell(cell, facing);
			cellptr = &Map[adjacent];
			if (cellptr->IsUnderBridge || cellptr->WasUnderBridge) {
				break;
			}

			adjacent = Adjacent_Cell(adjacent, facing);
			cellptr = &Map[adjacent];
			if (cellptr->IsUnderBridge || cellptr->WasUnderBridge) {
				break;
			}

			adjacent = Adjacent_Cell(adjacent, facing);
			cellptr = &Map[adjacent];
			if (cellptr->IsUnderBridge || cellptr->WasUnderBridge) {
				break;
			}

			facing = Facing_Add(facing, FACING_45);
		}
	}

	if (!cellptr->IsUnderBridge && !cellptr->WasUnderBridge) {
		return;
	}

	Cell origin;
	if (cellptr->IsUnderBridge) {

		origin = cellptr->Get_Bridge_Deck_Cell();

	} else {

		Cell walk = cellptr->Fetch_CellID();
		int count = 0;
		if (cellptr->IsBridgeEastWest)
			step = FACING_S;
		else
			step = FACING_E;
		CellClass * walkptr;
		while (true) {
			Cell const & from = walk;
			walk = Adjacent_Cell_L(from, step);
			walkptr = &Map[walk];
			if (walkptr->WasUnderBridge) {
				if (++count >= 4)
					return;
			} else {
				break;
			}
		}
		FacingType back = Facing_Sub(step, FACING_180);
		origin = Adjacent_Cell(Adjacent_Cell(walk, back), back);
	}

	FacingType advance;
	if (cellptr->IsBridgeEastWest) {
		advance = FACING_W;
	} else {
		advance = FACING_N;
	}
	Cell spancell = origin;

	DynamicVectorClass<Cell> cells;

	char zonechanged = 0;

	Rect dirty;

	while (spancell.X >= MapRect.X) {

		if (spancell.X > MapRect.X + MapRect.Width) {
			break;
		}
		if (spancell.Y < MapRect.Y || spancell.Y > MapRect.Y + MapRect.Height) {
			break;
		}

		if (Array[spancell.X + spancell.Y * MAP_CELL_W] != NULL) {

			CellClass * spanptr = &Map[spancell];
			IsometricTileType ittype = IsometricTileType(spanptr->ITType - IsometricTileTypeClass::BridgeSet + 1);

			if ((ittype == IsometricTileTypeClass::BridgeTopLeft1
					|| ittype == IsometricTileTypeClass::BridgeTopLeft2) && 8 == spanptr->SubTile) {
				Set_Bridge_End_State(spancell, false, false);
				Repair_High_Bridge_Span(&Map[spancell], FACING_E, &dirty);
				TacticalMap->Register_Dirty_Area(dirty, false);
				break;
			}

			if ((ittype == IsometricTileTypeClass::BridgeMiddle1
					|| ittype == IsometricTileTypeClass::BridgeMiddle1 + 3
					|| ittype == IsometricTileTypeClass::BridgeMiddle1 + 4
					|| ittype == IsometricTileTypeClass::BridgeMiddle1 + 1
					|| ittype == IsometricTileTypeClass::BridgeMiddle1 + 2) && spanptr->SubTile == 5) {

				if (ittype == IsometricTileTypeClass::BridgeMiddle1 + 4) {

					Set_Bridge_Middle_State(spancell, IsometricTileType(IsometricTileTypeClass::BridgeMiddle1 + IsometricTileTypeClass::BridgeSet - 1), ISOTILE_INVALID, -1, false);

					Cell middle = Adjacent_Cell(spancell, FACING_W);
					Map[middle].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(middle, FACING_N)].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(middle, FACING_S)].Height += BRIDGE_CELL_HEIGHT;

					zonechanged = Register_Subzone_Connections(middle);

					for (int dx = 0; dx < 2; dx++) {
						for (int dy = -2; dy < 3; dy++) {
							cells.Add(Cell(middle + Cell(dx, dy)));
						}
					}
				}

				Repair_Bridge(spancell + Cell(-2, 0));
				Repair_High_Bridge_Span(&Map[spancell], FACING_E, &dirty);
				TacticalMap->Register_Dirty_Area(dirty, false);
				break;
			}

			if ((ittype == IsometricTileTypeClass::BridgeTopRight1
					|| ittype == IsometricTileTypeClass::BridgeTopRight2) && spanptr->SubTile == 12) {
				Set_Bridge_End_State(spancell, false, false);
				Repair_High_Bridge_Span(&Map[spancell], FACING_S, &dirty);
				TacticalMap->Register_Dirty_Area(dirty, false);
				break;
			}

			if ((ittype == IsometricTileTypeClass::BridgeMiddle2
					|| ittype == IsometricTileTypeClass::BridgeMiddle2 + 3
					|| ittype == IsometricTileTypeClass::BridgeMiddle2 + 4
					|| ittype == IsometricTileTypeClass::BridgeMiddle2 + 1
					|| ittype == IsometricTileTypeClass::BridgeMiddle2 + 2) && spanptr->SubTile == 7) {

				if (ittype == IsometricTileTypeClass::BridgeMiddle2 + 4) {

					Set_Bridge_Middle_State(spancell, IsometricTileType(IsometricTileTypeClass::BridgeMiddle2 + IsometricTileTypeClass::BridgeSet - 1), ISOTILE_INVALID, -1, false);

					Cell middle = Adjacent_Cell(spancell, FACING_N);
					Map[middle].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(middle, FACING_E)].Height += BRIDGE_CELL_HEIGHT;
					Map[Adjacent_Cell(middle, FACING_W)].Height += BRIDGE_CELL_HEIGHT;

					zonechanged = Register_Subzone_Connections(middle);

					for (int dy = 0; dy < 2; dy++) {
						for (int dx = -2; dx < 3; dx++) {
							cells.Add(Cell(middle + Cell(dx, dy)));
						}
					}
				}

				Repair_Bridge(spancell + Cell(0, -2));
				Repair_High_Bridge_Span(&Map[spancell], FACING_S, &dirty);
				TacticalMap->Register_Dirty_Area(dirty, false);
				break;
			}
		}

		spancell = Adjacent_Cell(spancell, advance);
	}

	if (zonechanged) {
		Zone_Reset();
	}

	if (cells.Count() > 0) {
		Recalc_Cells_In_List(cells);
	}
}

// FUNCTION: GAMEMD 0x00574000
void MapClass::DestroyConcreteBridgeAt(Cell const &cell)
{
	for (int x = -2; x < 3; ++x) {
		for (int y = -2; y < 3; ++y) {
			if (Is_Low_Bridge2(cell + Cell(x, y))) {
				Destroy_Low_Bridge2_Span(cell + Cell(x, y));
				return;
			}
		}
	}
	CellClass *cellptr = &Map[cell];
	FacingType step;
	FacingType facing = FACING_N;
	if (!cellptr->IsUnderBridge && !cellptr->WasUnderBridge) {
		for (int index = 0; index < FACING_COUNT; ++index) {
			Cell adjacent = Adjacent_Cell(cell, facing);
			cellptr = &Map[adjacent];
			if (cellptr->IsUnderBridge || cellptr->WasUnderBridge)
				break;
			Cell adjacent2 = Adjacent_Cell(adjacent, facing);
			cellptr = &Map[adjacent2];
			if (cellptr->IsUnderBridge || cellptr->WasUnderBridge)
				break;
			adjacent = Adjacent_Cell(adjacent2, facing);
			cellptr = &Map[adjacent];
			if (cellptr->IsUnderBridge || cellptr->WasUnderBridge)
				break;
			facing = Facing_Add(facing, FACING_NE);
		}
	}
	if (!cellptr->IsUnderBridge && !cellptr->WasUnderBridge)
		return;
	Cell origin;
	if (cellptr->IsUnderBridge) {
		if (cellptr->IsBridgeDeck)
			origin = cellptr->CellID;
		else
			origin = cellptr->BridgeDeckCell->CellID;
	} else {
		Cell walk = cellptr->Fetch_CellID();
		int count = 0;
		if (cellptr->IsBridgeEastWest)
			step = FACING_S;
		else
			step = FACING_E;
		CellClass *walkptr;
		while (true) {
			Cell const &from = walk;
			walk = Adjacent_Cell_L(from, step);
			walkptr = &Map[walk];
			if (walkptr->WasUnderBridge) {
				if (++count >= 4)
					return;
			} else {
				break;
			}
		}
		FacingType back = Facing_Sub(step, FACING_180);
		origin = (AdjacentCell[back & 7] + walk) + AdjacentCell[back & 7];
	}
	FacingType shared_direction = cellptr->IsBridgeEastWest ? FACING_W : FACING_N;
	Cell spancell = origin;
	DynamicVectorClass<Cell> cells;
	int tile;
	CellClass *spanptr;
	if (spancell.X >= MapRect.X) {
		while (spancell.X >= MapRect.X) {
			if (spancell.X > MapRect.X + MapRect.Width)
				break;
			if (spancell.Y < MapRect.Y || spancell.Y > MapRect.Y + MapRect.Height)
				break;
			if (Array[spancell.X + spancell.Y * MAP_CELL_W] != NULL) {
				spanptr = &Map[spancell];
				tile = spanptr->ITType - IsometricTileTypeClass::BridgeSet + 1;
				if (Is_Bridge_Span_Start(tile, spanptr)) {
					goto destroy_span;
				}
			}
			spancell = Adjacent_Cell(spancell, shared_direction);
		}
	}
	goto finished;

destroy_span:
	{
		step = Facing_Sub(shared_direction, FACING_180);
		Cell end = spancell;
		int hits;
		for (hits = 0; hits < 3; ++hits) {
			if (Damage_Bridge(spancell))
				break;
		}
		while (true) {
			end = Adjacent_Cell(end, step);
			spanptr = &Map[end];
			if (end.X < MapRect.X || end.X > MapRect.X + MapRect.Width || end.Y < MapRect.Y ||
			    end.Y > MapRect.Y + MapRect.Height)
				goto destroy_connections;
			tile = spanptr->ITType - IsometricTileTypeClass::BridgeSet + 1;
			if (Is_Bridge_Span_End(tile, step, spanptr))
				break;
		}
		if (tile != -1) {
			end = end + AdjacentCell[(step - 4) & 7];
			for (hits = 0; hits < 3; ++hits) {
				if (Damage_Bridge(end))
					break;
			}
		}
	destroy_connections:
		Destroy_High_Bridge_Connections(spancell);
		TacticalMap->IsFirstRender = true;
	}

finished:
	Zone_Reset();
}

// FUNCTION: GAMEMD 0x00574600
bool Is_Bridge_Span_End(int tile, int dir, CellClass * cell)
{
	if (dir == FACING_E) {
		if (tile == IsometricTileTypeClass::BridgeBottomRight1 && cell->SubTile == 4) {
			return true;
		}
		if (tile == IsometricTileTypeClass::BridgeBottomRight2 && cell->SubTile == 4) {
			return true;
		}
		if ((tile == IsometricTileTypeClass::BridgeMiddle1 || tile == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3 || tile == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1 || tile == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2) && cell->SubTile == 4) {
			return true;
		}
	} else if (dir == FACING_S) {
		if (tile == IsometricTileTypeClass::BridgeBottomLeft1 && cell->SubTile == 2) {
			return true;
		}
		if (tile == IsometricTileTypeClass::BridgeBottomLeft2 && cell->SubTile == 2) {
			return true;
		}
		if ((tile == IsometricTileTypeClass::BridgeMiddle2 || tile == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3 || tile == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1 || tile == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2) && cell->SubTile == 2) {
			return true;
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x005746C0
bool Is_Bridge_Span_Start(int tile, CellClass * cell)
{
	if (tile == IsometricTileTypeClass::BridgeTopRight1 && cell->SubTile == 12) {
		return true;
	}
	if (tile == IsometricTileTypeClass::BridgeTopRight2 && cell->SubTile == 12) {
		return true;
	}
	if ((tile == IsometricTileTypeClass::BridgeMiddle1 || tile == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3 || tile == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1 || tile == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2) && cell->SubTile == 4) {
		return true;
	}
	if (tile == IsometricTileTypeClass::BridgeTopLeft1 && cell->SubTile == 8) {
		return true;
	}
	if (tile == IsometricTileTypeClass::BridgeTopLeft2 && cell->SubTile == 8) {
		return true;
	}
	if ((tile == IsometricTileTypeClass::BridgeMiddle2 || tile == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3 || tile == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1 || tile == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2) && cell->SubTile == 2) {
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00574780
void MapClass::Destroy_Low_Bridge_Span(Cell const & cell)
{
	int overlay = Map[cell].Overlay;
	if (overlay >= OVERLAY_LOWBRIDGE_01 && overlay <= OVERLAY_LOWBRIDGE_09 || overlay >= OVERLAY_LOWBRIDGE_19 && overlay <= OVERLAY_LOWBRIDGE_22 || overlay == OVERLAY_LOWBRIDGE_27) {
		if (!Is_Low_Bridge(cell + Cell(0, -1))) {
			Destroy_Low_Bridge_EW(cell + Cell(0, 1));
		} else if (!Is_Low_Bridge(cell + Cell(0, -2))) {
			Destroy_Low_Bridge_EW(cell);
		} else {
			Destroy_Low_Bridge_EW(cell + Cell(0, -1));
		}
	} else if (overlay >= OVERLAY_LOWBRIDGE_10 && overlay <= OVERLAY_LOWBRIDGE_18 || overlay >= OVERLAY_LOWBRIDGE_23 && overlay <= OVERLAY_LOWBRIDGE_26 || overlay == OVERLAY_LOWBRIDGE_28) {
		if (!Is_Low_Bridge(cell + Cell(-1, 0))) {
			Destroy_Low_Bridge_NS(cell + Cell(1, 0));
		} else if (!Is_Low_Bridge(cell + Cell(-2, 0))) {
			Destroy_Low_Bridge_NS(cell);
		} else {
			Destroy_Low_Bridge_NS(cell - Cell(1, 0));
		}
	}
}

// FUNCTION: GAMEMD 0x005749C0
void MapClass::Destroy_Low_Bridge2_Span(Cell const & cell)
{
	int overlay = Map[cell].Overlay;
	if (overlay >= OVERLAY_LOWBRIDGE2_01 && overlay <= OVERLAY_LOWBRIDGE2_09 || overlay >= OVERLAY_LOWBRIDGE2_19 && overlay <= OVERLAY_LOWBRIDGE2_22 || overlay == OVERLAY_LOWBRIDGE2_27) {
		if (!Is_Low_Bridge2(cell + Cell(0, -1))) {
			Destroy_Low_Bridge2_EW(cell + Cell(0, 1));
		} else if (!Is_Low_Bridge2(cell + Cell(0, -2))) {
			Destroy_Low_Bridge2_EW(cell);
		} else {
			Destroy_Low_Bridge2_EW(cell + Cell(0, -1));
		}
	} else if (overlay >= OVERLAY_LOWBRIDGE2_10 && overlay <= OVERLAY_LOWBRIDGE2_18 || overlay >= OVERLAY_LOWBRIDGE2_23 && overlay <= OVERLAY_LOWBRIDGE2_26 || overlay == OVERLAY_LOWBRIDGE2_28) {
		if (!Is_Low_Bridge2(cell + Cell(-1, 0))) {
			Destroy_Low_Bridge2_NS(cell + Cell(1, 0));
		} else if (!Is_Low_Bridge2(cell + Cell(-2, 0))) {
			Destroy_Low_Bridge2_NS(cell);
		} else {
			Destroy_Low_Bridge2_NS(cell - Cell(1, 0));
		}
	}
}

// FUNCTION: GAMEMD 0x00574C20
void MapClass::DestroyWoodBridgeAt(Cell const &cell)
{
	for (int x = -2; x < 3; ++x) {
		for (int y = -2; y < 3; ++y) {
			if (Is_Low_Bridge(cell + Cell(x, y))) {
				Destroy_Low_Bridge_Span(cell + Cell(x, y));
				return;
			}
		}
	}
	CellClass *cellptr = &Map[cell];
	FacingType step;
	FacingType facing = FACING_N;
	if (!cellptr->IsUnderBridge && !cellptr->WasUnderBridge) {
		for (int index = 0; index < FACING_COUNT; ++index) {
			Cell adjacent = Adjacent_Cell(cell, facing);
			cellptr = &Map[adjacent];
			if (cellptr->IsUnderBridge || cellptr->WasUnderBridge)
				break;
			Cell adjacent2 = Adjacent_Cell(adjacent, facing);
			cellptr = &Map[adjacent2];
			if (cellptr->IsUnderBridge || cellptr->WasUnderBridge)
				break;
			adjacent = Adjacent_Cell(adjacent2, facing);
			cellptr = &Map[adjacent];
			if (cellptr->IsUnderBridge || cellptr->WasUnderBridge)
				break;
			facing = Facing_Add(facing, FACING_NE);
		}
	}
	if (!cellptr->IsUnderBridge && !cellptr->WasUnderBridge)
		return;
	Cell origin;
	if (cellptr->IsUnderBridge) {
		if (cellptr->IsBridgeDeck)
			origin = cellptr->CellID;
		else
			origin = cellptr->BridgeDeckCell->CellID;
	} else {
		Cell walk = cellptr->Fetch_CellID();
		int count = 0;
		if (cellptr->IsBridgeEastWest)
			step = FACING_S;
		else
			step = FACING_E;
		CellClass *walkptr;
		while (true) {
			Cell const &from = walk;
			walk = Adjacent_Cell_L(from, step);
			walkptr = &Map[walk];
			if (walkptr->WasUnderBridge) {
				if (++count >= 4)
					return;
			} else {
				break;
			}
		}
		FacingType back = Facing_Sub(step, FACING_180);
		origin = (AdjacentCell[back & 7] + walk) + AdjacentCell[back & 7];
	}
	FacingType shared_direction = cellptr->IsBridgeEastWest ? FACING_W : FACING_N;
	Cell spancell = origin;
	DynamicVectorClass<Cell> cells;
	int tile;
	CellClass *spanptr;
	if (spancell.X >= MapRect.X) {
		while (spancell.X >= MapRect.X) {
			if (spancell.X > MapRect.X + MapRect.Width)
				break;
			if (spancell.Y < MapRect.Y || spancell.Y > MapRect.Y + MapRect.Height)
				break;
			if (Array[spancell.X + spancell.Y * MAP_CELL_W] != NULL) {
				spanptr = &Map[spancell];
				tile = spanptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1;
				if (Is_Bridge_Span_Start(tile, spanptr)) {
					goto destroy_span;
				}
			}
			spancell = Adjacent_Cell(spancell, shared_direction);
		}
	}
	goto finished;

destroy_span:
	{
		step = Facing_Sub(shared_direction, FACING_180);
		Cell end = spancell;
		int hits;
		for (hits = 0; hits < 3; ++hits) {
			if (Damage_Bridge(spancell))
				break;
		}
		while (true) {
			end = Adjacent_Cell(end, step);
			spanptr = &Map[end];
			if (end.X < MapRect.X || end.X > MapRect.X + MapRect.Width || end.Y < MapRect.Y ||
			    end.Y > MapRect.Y + MapRect.Height)
				goto destroy_connections;
			tile = spanptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1;
			if (Is_Bridge_Span_End(tile, step, spanptr))
				break;
		}
		if (tile != -1) {
			end = end + AdjacentCell[(step - 4) & 7];
			for (hits = 0; hits < 3; ++hits) {
				if (Damage_Bridge(end))
					break;
			}
		}
	destroy_connections:
		Destroy_High_Bridge_Connections(spancell);
		TacticalMap->IsFirstRender = true;
	}

finished:
	Zone_Reset();
}

// FUNCTION: GAMEMD 0x00575220
void MapClass::Destroy_Low_Bridge_EW(Cell const & cell)
{
	int back = 0;
	Cell c = cell;
	Cell start = c;
	int step = 1;
	int fwd = 0;
	do {
		c.X--;
		back++;
	} while (Is_Low_Bridge(c));
	c = start;
	do {
		c.X++;
		fwd++;
	} while (Is_Low_Bridge(c));
	if (fwd < back) {
		step = -1;
	}
	c = start;
	c.X = start.X - (back - fwd) / 2;
	int count = 4;
	while (true) {
		if (count <= 0) {
			break;
		}
		if (Map[c].Overlay != OVERLAY_LOWBRIDGE_27) {
			Cell tmp = Cell(c.X, c.Y - 1);
			for (int i = 0; i < 3; i++) {
				CellClass * cellptr = &Map[tmp];
				Coord coord = cellptr->Fetch_CellID();
				coord.Z = LEVEL_LEPTON_H * cellptr->Height;
				coord.X += Random_Double(-0.5, 0.5) * 50;
				coord.Y += Random_Double(-0.5, 0.5) * 50;
				new AnimClass(Rule->BridgeExplosions[Random_Pick(0, Rule->BridgeExplosions.Count() - 1)], coord, Random_Pick(1, 5));
				tmp = Cell(tmp.X, tmp.Y + 1);
			}
		}
		for (int j = 0; j < 3; j++) {
			if (Damage_Low_Bridge(c)) {
				break;
			}
		}
		c.X += step;
		count--;
		int overlay = Map[c].Overlay;
		if (overlay < OVERLAY_LOWBRIDGE_01 || overlay > OVERLAY_LOWBRIDGE_28) {
			break;
		}
	}
	Zone_Reset();
	TacticalMap->IsFirstRender = true;
}

// FUNCTION: GAMEMD 0x00575540
void MapClass::Destroy_Low_Bridge_NS(Cell const & cell)
{
	int back = 0;
	Cell c = cell;
	Cell start = c;
	int step = 1;
	int fwd = 0;
	do {
		c.Y--;
		back++;
	} while (Is_Low_Bridge(c));
	c = start;
	do {
		c.Y++;
		fwd++;
	} while (Is_Low_Bridge(c));
	if (fwd < back) {
		step = -1;
	}
	c = start;
	c.Y = start.Y - (back - fwd) / 2;
	int count = 4;
	while (true) {
		if (count <= 0) {
			break;
		}
		if (Map[c].Overlay != OVERLAY_LOWBRIDGE_28) {
			Cell tmp = Cell(c.X - 1, c.Y);
			for (int i = 0; i < 3; i++) {
				CellClass * cellptr = &Map[tmp];
				Coord coord = cellptr->Fetch_CellID();
				coord.Z = LEVEL_LEPTON_H * cellptr->Height;
				coord.X += Random_Double(-0.5, 0.5) * 50;
				coord.Y += Random_Double(-0.5, 0.5) * 50;
				new AnimClass(Rule->BridgeExplosions[Random_Pick(0, Rule->BridgeExplosions.Count() - 1)], coord, Random_Pick(1, 5));
				tmp = Cell(tmp.X + 1, tmp.Y);
			}
		}
		for (int j = 0; j < 3; j++) {
			if (Damage_Low_Bridge(c)) {
				break;
			}
		}
		c.Y += step;
		count--;
		int overlay = Map[c].Overlay;
		if (overlay < OVERLAY_LOWBRIDGE_01 || overlay > OVERLAY_LOWBRIDGE_28) {
			break;
		}
	}
	Zone_Reset();
	TacticalMap->IsFirstRender = true;
}

// FUNCTION: GAMEMD 0x00575870
void MapClass::Destroy_Low_Bridge2_EW(Cell const & cell)
{
	int back = 0;
	Cell c = cell;
	Cell start = c;
	int step = 1;
	int fwd = 0;
	do {
		c.X--;
		back++;
	} while (Is_Low_Bridge2(c));
	c = start;
	do {
		c.X++;
		fwd++;
	} while (Is_Low_Bridge2(c));
	if (fwd < back) {
		step = -1;
	}
	c = start;
	c.X = start.X - (back - fwd) / 2;
	int count = 4;
	while (true) {
		if (count <= 0) {
			break;
		}
		if (Map[c].Overlay != OVERLAY_LOWBRIDGE2_27) {
			Cell tmp = Cell(c.X, c.Y - 1);
			for (int i = 0; i < 3; i++) {
				CellClass * cellptr = &Map[tmp];
				Coord coord = cellptr->Fetch_CellID();
				coord.Z = LEVEL_LEPTON_H * cellptr->Height;
				coord.X += Random_Double(-0.5, 0.5) * 50;
				coord.Y += Random_Double(-0.5, 0.5) * 50;
				new AnimClass(Rule->BridgeExplosions[Random_Pick(0, Rule->BridgeExplosions.Count() - 1)], coord, Random_Pick(1, 5));
				tmp = Cell(tmp.X, tmp.Y + 1);
			}
		}
		for (int j = 0; j < 3; j++) {
			if (Damage_Low_Bridge2(c)) {
				break;
			}
		}
		c.X += step;
		count--;
		int overlay = Map[c].Overlay;
		if (overlay < OVERLAY_LOWBRIDGE2_01 || overlay > OVERLAY_LOWBRIDGE2_28) {
			break;
		}
	}
	Zone_Reset();
	TacticalMap->IsFirstRender = true;
}

// FUNCTION: GAMEMD 0x00575BA0
void MapClass::Destroy_Low_Bridge2_NS(Cell const & cell)
{
	int back = 0;
	Cell c = cell;
	Cell start = c;
	int step = 1;
	int fwd = 0;
	do {
		c.Y--;
		back++;
	} while (Is_Low_Bridge2(c));
	c = start;
	do {
		c.Y++;
		fwd++;
	} while (Is_Low_Bridge2(c));
	if (fwd < back) {
		step = -1;
	}
	c = start;
	c.Y = start.Y - (back - fwd) / 2;
	int count = 4;
	while (true) {
		if (count <= 0) {
			break;
		}
		if (Map[c].Overlay != OVERLAY_LOWBRIDGE2_28) {
			Cell tmp = Cell(c.X - 1, c.Y);
			for (int i = 0; i < 3; i++) {
				CellClass * cellptr = &Map[tmp];
				Coord coord = cellptr->Fetch_CellID();
				coord.Z = LEVEL_LEPTON_H * cellptr->Height;
				coord.X += Random_Double(-0.5, 0.5) * 50;
				coord.Y += Random_Double(-0.5, 0.5) * 50;
				new AnimClass(Rule->BridgeExplosions[Random_Pick(0, Rule->BridgeExplosions.Count() - 1)], coord, Random_Pick(1, 5));
				tmp = Cell(tmp.X + 1, tmp.Y);
			}
		}
		for (int j = 0; j < 3; j++) {
			if (Damage_Low_Bridge2(c)) {
				break;
			}
		}
		c.Y += step;
		count--;
		int overlay = Map[c].Overlay;
		if (overlay < OVERLAY_LOWBRIDGE2_01 || overlay > OVERLAY_LOWBRIDGE2_28) {
			break;
		}
	}
	Zone_Reset();
	TacticalMap->IsFirstRender = true;
}


// FUNCTION: GAMEMD 0x00575EE0
void MapClass::Spring_Bridge_Destruction_Triggers(Cell cell1, Cell cell2)
{
	bool is_east_west = false;
	Cell current;
	Cell end;
	if (cell1.Y == cell2.Y) {
		is_east_west = true;
		if (cell1.X > cell2.X) {
			swap(cell1, cell2);
		}
	} else if (cell1.Y > cell2.Y) {
		swap(cell1, cell2);
	}
	current = cell1;
	end = cell2;

	while (current != end) {
		CellClass * cptr = &Map[current];
		if (cptr->Tag != NULL) {
			cptr->Tag->Spring(TEVENT_BRIDGE_DESTROYED);
		}

		if (is_east_west) {
			cptr = &Map[Adjacent_Cell(current, FACING_S)];
			if (cptr->Tag != NULL) {
				cptr->Tag->Spring(TEVENT_BRIDGE_DESTROYED);
			}
			cptr = &Map[Adjacent_Cell(current, FACING_N)];
			if (cptr->Tag != NULL) {
				cptr->Tag->Spring(TEVENT_BRIDGE_DESTROYED);
			}
			cptr = &Map[Adjacent_Cell(cptr->CellID, FACING_N)];
			if (cptr->Tag != NULL) {
				cptr->Tag->Spring(TEVENT_BRIDGE_DESTROYED);
			}
			current += Cell(1, 0);
		} else {
			cptr = &Map[Adjacent_Cell(current, FACING_E)];
			if (cptr->Tag != NULL) {
				cptr->Tag->Spring(TEVENT_BRIDGE_DESTROYED);
			}
			cptr = &Map[Adjacent_Cell(current, FACING_W)];
			if (cptr->Tag != NULL) {
				cptr->Tag->Spring(TEVENT_BRIDGE_DESTROYED);
			}
			cptr = &Map[Adjacent_Cell(cptr->CellID, FACING_W)];
			if (cptr->Tag != NULL) {
				cptr->Tag->Spring(TEVENT_BRIDGE_DESTROYED);
			}
			current.Y++;
		}
	}
}

// FUNCTION: GAMEMD 0x00576200
bool MapClass::Destroy_High_Bridge_Span(Cell const &cell, FacingType dir, Rect *dirty)
{
	CellClass *cellptr = &Map[cell];
	int count = 1;
	CellClass *startptr;
	bool was_owner;
	Cell ownercell;
	bool sprung;
	int index;
	Cell spanstart = Adjacent_Cell(cellptr->Fetch_CellID(), dir);
	Cell lastcell = spanstart;
	int ittype;

	while (true) {
		lastcell = Adjacent_Cell(cellptr->Fetch_CellID(), dir);
		cellptr = &Map[lastcell];
		ittype = int(cellptr->ITType - IsometricTileTypeClass::BridgeSet + 1);

		if (dir == FACING_E) {
			if (ittype == IsometricTileTypeClass::BridgeBottomRight1 && cellptr->SubTile == 4 ||
			    ittype == IsometricTileTypeClass::BridgeBottomRight2 && cellptr->SubTile == 4 ||
			    (ittype == IsometricTileTypeClass::BridgeMiddle1 ||
			     ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3 ||
			     ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1 ||
			     ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2) &&
			        cellptr->SubTile == 4) {
				break;
			}
		} else if (dir == FACING_S && (ittype == IsometricTileTypeClass::BridgeBottomLeft1 && cellptr->SubTile == 2 ||
		                               ittype == IsometricTileTypeClass::BridgeBottomLeft2 && cellptr->SubTile == 2 ||
		                               (ittype == IsometricTileTypeClass::BridgeMiddle2 ||
		                                ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3 ||
		                                ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1 ||
		                                ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2) &&
		                                   cellptr->SubTile == 2)) {
			break;
		}

		if (++count >= 30) {
			break;
		}
	}

	if (count != 30) {
		startptr = &Map[cell];

		if (dirty != NULL) {
			Point2D startpix;
			TacticalMap->Coord_To_Pixel(Coord(cell, LEVEL_LEPTON_H * startptr->Height), startpix);

			Point2D endpix;
			TacticalMap->Coord_To_Pixel(Coord(lastcell, LEVEL_LEPTON_H * startptr->Height), endpix);

			Rect bounds;
			bounds.X = min(startpix.X, endpix.X) - 64;
			bounds.Y = min(startpix.Y, endpix.Y) - 64;
			bounds.Width = abs(startpix.X - endpix.X) + 128;
			bounds.Height = abs(startpix.Y - endpix.Y) + 128;
			*dirty = Union(*dirty, bounds);
		}

		was_owner = false;
		ownercell = Cell(-1, -1);
		sprung = false;

		for (index = 0; index < count; index++) {
			if (startptr->IsBridgeDeck && was_owner) {
				ownercell = startptr->CellID;
			}

			if (!startptr->IsBridgeDeck && !was_owner && ownercell != Cell(-1, -1)) {
				Cell behind = Adjacent_Cell_L(startptr->Fetch_CellID(), Facing_Sub(dir, FACING_180));
				CellClass *behindptr = &Map[behind];

				if (dir == FACING_E)
					behindptr->Set_Under_Bridge(FACING_N, false);
				else
					behindptr->Set_Under_Bridge(FACING_W, false);

				behindptr->OverlayData = 0;
				behindptr->Overlay = OVERLAY_NONE;
				Map.Radar_Background(behindptr->CellID);
				Destroy_High_Bridge_Span(cell, dir, dirty);
				return (true);
			}

			was_owner = !startptr->IsBridgeDeck;
			if (was_owner && !sprung) {
				sprung = true;
				Spring_Bridge_Destruction_Triggers(spanstart, lastcell);
			}

			Cell next = Adjacent_Cell(startptr->Fetch_CellID(), dir);
			startptr = &Map[next];
		}
	}

	return (false);
}

// FUNCTION: GAMEMD 0x00576770
void MapClass::Destroy_High_Bridge_Connections(Cell const & cell)
{
	CellClass * cellptr = &InvalidCell;
	int facing = FACING_N;
	for (int index = 0; index < FACING_COUNT; index++) {
		Cell adjacent = Adjacent_Cell(cell, FacingType(facing));
		cellptr = &Map[adjacent];
		if (cellptr->IsUnderBridge || cellptr->WasUnderBridge) {
			break;
		}
		facing = Facing_Add(facing, FACING_NE);
	}

	if (!cellptr->IsUnderBridge && !cellptr->WasUnderBridge) {
		return;
	}

	Cell origin;
	if (cellptr->IsUnderBridge) {
		origin = cellptr->Get_Bridge_Deck_Cell();
	} else {
		Cell walk = cellptr->Fetch_CellID();
		int count = 0;
		int step;
		if (cellptr->IsBridgeEastWest) {
			step = FACING_S;
		} else {
			step = FACING_E;
		}
		CellClass * walkptr;
		while (true) {
			Cell next = Adjacent_Cell(walk, FacingType(step));
			walk = next;
			walkptr = &Map[next];
			if (walkptr->WasUnderBridge) {
				if (++count >= 4) {
					return;
				}
			} else {
				break;
			}
		}
		FacingType back = Facing_Sub(step, FACING_S);
		origin = Adjacent_Cell(Adjacent_Cell(walk, back), back);
	}

	int advance = cellptr->IsBridgeEastWest ? FACING_W : FACING_N;
	Cell current = origin;
	Rect dirty = RECT_NONE;

	while (true) {
		if (!Map.In_Radar(current)) {
			return;
		}

		int cellnum = current.X + current.Y * MAP_CELL_W;
		if (Array[cellnum] != NULL) {
			CellClass * spanptr = &Map[current];
			int ittype = spanptr->ITType - IsometricTileTypeClass::BridgeSet + 1;

			if ((ittype == IsometricTileTypeClass::BridgeTopLeft1 || ittype == IsometricTileTypeClass::BridgeTopLeft2) && spanptr->SubTile == 8) {
				if (Destroy_High_Bridge_Span(current, FACING_E, &dirty)) {
					if (dirty != RECT_NONE) {
						TacticalMap->Register_Dirty_Area(dirty, false);
					}
				}
				return;
			}

			if ((ittype == IsometricTileTypeClass::BridgeMiddle1 || ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3 ||
				ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1 || ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2) &&
				spanptr->SubTile == 5) {
				if (Destroy_High_Bridge_Span(current, FACING_E, &dirty)) {
					if (dirty != RECT_NONE) {
						TacticalMap->Register_Dirty_Area(dirty, false);
					}
				}
				return;
			}

			if ((ittype == IsometricTileTypeClass::BridgeTopRight1 || ittype == IsometricTileTypeClass::BridgeTopRight2) && spanptr->SubTile == 12) {
				if (Destroy_High_Bridge_Span(current, FACING_S, &dirty)) {
					if (dirty != RECT_NONE) {
						TacticalMap->Register_Dirty_Area(dirty, false);
					}
				}
				return;
			}

			if ((ittype == IsometricTileTypeClass::BridgeMiddle2 || ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3 ||
				ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2 || ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1) &&
				spanptr->SubTile == 7) {
				if (Destroy_High_Bridge_Span(current, FACING_S, &dirty)) {
					if (dirty != RECT_NONE) {
						TacticalMap->Register_Dirty_Area(dirty, false);
					}
				}
				return;
			}
		}

		current = Adjacent_Cell(current, FacingType(advance));
	}
}

static inline void Update_Bridge_Zones(MapClass & map, Cell const & cell)
{
	if (!map.Unregister_Subzone_Connections(cell)) {
		return;
	}
	map.Zone_Reset();
}

// FUNCTION: GAMEMD 0x00576BA0
bool MapClass::Damage_High_Bridge(Cell const & cell)
{
	CellClass * bridge_deck_cell = &Map[cell];
	IsometricTileType ittype = IsometricTileType(
		bridge_deck_cell->ITType - IsometricTileTypeClass::BridgeSet + 1);

	if (!bridge_deck_cell->IsUnderBridge &&
			ittype != IsometricTileTypeClass::BridgeMiddle1 &&
			ittype != IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1 &&
			ittype != IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2 &&
			ittype != IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3 &&
			ittype != IsometricTileTypeClass::BridgeMiddle2 &&
			ittype != IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1 &&
			ittype != IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2 &&
			ittype != IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3) {
		return(false);
	}

	if (!bridge_deck_cell->IsUnderBridge) {
		int subtile = bridge_deck_cell->SubTile;

		if (ittype == IsometricTileTypeClass::BridgeMiddle1 ||
				ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3 ||
				ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1 ||
				ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2) {
			if ((subtile & 1) != 0) {
				return(false);
			}

			Cell middle_cell = bridge_deck_cell->CellID;
			while (subtile != 4) {
				if (subtile < 4) {
					middle_cell = Adjacent_Cell(middle_cell, FACING_S);
				} else {
					middle_cell = Adjacent_Cell(middle_cell, FACING_N);
				}
				subtile = Map[middle_cell].SubTile;
			}

			CellClass * middle_cellptr = &Map[middle_cell];

			if (ittype == IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3) {
				Cell zone_cell = middle_cellptr->CellID;

				if ((middle_cellptr->SubTile & 1) != 0) {
					zone_cell.X--;
					Map[middle_cell + Cell(-1, -1)].Destroy_Bridge();
					Map[middle_cell + Cell(-1, 0)].Destroy_Bridge();
					Map[middle_cell + Cell(-1, 1)].Destroy_Bridge();

					Cell cellid = middle_cellptr->Fetch_CellID();
					Set_Bridge_Middle_State(
						middle_cellptr->Fetch_CellID(),
						IsometricTileType(IsometricTileTypeClass::BridgeSet +
							IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3),
						ISOTILE_INVALID,
						Map[cellid + Cell(-1, 0)].Height - BRIDGE_CELL_HEIGHT,
						false
					);
				} else {
					Map[middle_cell + Cell(0, -1)].Destroy_Bridge();
					Map[Cell(middle_cell.X, middle_cell.Y)].Destroy_Bridge();
					Map[middle_cell + Cell(0, 1)].Destroy_Bridge();

					Set_Bridge_Middle_State(
						middle_cellptr->Fetch_CellID(),
						IsometricTileType(IsometricTileTypeClass::BridgeSet +
							IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_3),
						ISOTILE_INVALID,
						middle_cellptr->Height - BRIDGE_CELL_HEIGHT,
						false
					);
				}

				Internal_Destroy_High_Bridge_EW_BottomRight(
					middle_cellptr->Fetch_CellID(), FACING_E);
				Internal_Destroy_High_Bridge_EW_TopLeft(
					middle_cellptr->Fetch_CellID(), FACING_W);

				Destroy_High_Bridge_Connections(
					Adjacent_Cell(middle_cellptr->Fetch_CellID(), FACING_W));
				Destroy_High_Bridge_Connections(
					Adjacent_Cell(middle_cellptr->Fetch_CellID(), FACING_E));

				if (Unregister_Subzone_Connections(zone_cell)) {
					Zone_Reset();
				}

				DynamicVectorClass<Cell> cells;
				for (int x = 0; x < 2; x++) {
					for (int y = -2; y < 3; y++) {
						cells.Add(Cell(zone_cell.X + x, zone_cell.Y + y));
					}
				}
				Map.Recalc_Cells_In_List(cells);
				return(true);
			}

			if (ittype != IsometricTileTypeClass::BridgeMiddle1 &&
					ittype != IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_1 &&
					ittype != IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2) {
				return(false);
			}

			Set_Bridge_Middle_State(
				middle_cellptr->Fetch_CellID(),
				IsometricTileType(IsometricTileTypeClass::BridgeSet +
					IsometricTileTypeClass::BridgeMiddle1 + BRIDGE_MIDDLE_DAMAGED_2),
				ISOTILE_INVALID,
				-1,
				false
			);
			Internal_Damage_High_Bridge_EW_BottomRight(
				middle_cellptr->Fetch_CellID(), FACING_E);
			Internal_Damage_High_Bridge_EW_TopLeft(
				middle_cellptr->Fetch_CellID(), FACING_W);

			return(false);
		} else {
			if (subtile <= 4) {
				Cell middle_cell = bridge_deck_cell->CellID;
				while (subtile != 2) {
					if (subtile < 2) {
						middle_cell = Adjacent_Cell(middle_cell, FACING_E);
					} else {
						middle_cell = Adjacent_Cell(middle_cell, FACING_W);
					}
					subtile = Map[middle_cell].SubTile;
				}

				CellClass * middle_cellptr = &Map[middle_cell];

				if (ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3) {
					Cell zone_cell = middle_cellptr->CellID;

					if (middle_cellptr->SubTile > 4) {
						zone_cell.Y--;
						Map[middle_cell + Cell(-1, -1)].Destroy_Bridge();
						Map[middle_cell + Cell(0, -1)].Destroy_Bridge();
						Map[middle_cell + Cell(1, -1)].Destroy_Bridge();

						Cell cellid = middle_cellptr->Fetch_CellID();
						Set_Bridge_Middle_State(
							middle_cellptr->Fetch_CellID(),
							IsometricTileType(IsometricTileTypeClass::BridgeSet +
								IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3),
							ISOTILE_INVALID,
							Map[cellid + Cell(0, -1)].Height - BRIDGE_CELL_HEIGHT,
							false
						);
					} else {
						Map[middle_cell + Cell(-1, 0)].Destroy_Bridge();
						Map[Cell(middle_cell.X, middle_cell.Y)].Destroy_Bridge();
						Map[middle_cell + Cell(1, 0)].Destroy_Bridge();

						Set_Bridge_Middle_State(
							middle_cellptr->Fetch_CellID(),
							IsometricTileType(IsometricTileTypeClass::BridgeSet +
								IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_3),
							ISOTILE_INVALID,
							middle_cellptr->Height - BRIDGE_CELL_HEIGHT,
							false
						);
					}

					Internal_Destroy_High_Bridge_NS_BottomLeft(
						middle_cellptr->Fetch_CellID(), FACING_S);
					Internal_Destroy_High_Bridge_NS_TopRight(
						middle_cellptr->Fetch_CellID(), FACING_N);

					Destroy_High_Bridge_Connections(
						middle_cellptr->Fetch_CellID() + AdjacentCell[FACING_N]);
					Destroy_High_Bridge_Connections(
						middle_cellptr->Fetch_CellID() + AdjacentCell[FACING_S]);

					if (Unregister_Subzone_Connections(zone_cell)) {
						Zone_Reset();
					}

					DynamicVectorClass<Cell> cells;
					for (int y = 0; y < 2; y++) {
						for (int x = -2; x < 3; x++) {
							cells.Add(Cell(zone_cell.X + x, zone_cell.Y + y));
						}
					}
					Map.Recalc_Cells_In_List(cells);
					return(true);
				}

				if (ittype == IsometricTileTypeClass::BridgeMiddle2 ||
						ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_1 ||
						ittype == IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2) {
					Set_Bridge_Middle_State(
						middle_cellptr->Fetch_CellID(),
						IsometricTileType(IsometricTileTypeClass::BridgeSet +
							IsometricTileTypeClass::BridgeMiddle2 + BRIDGE_MIDDLE_DAMAGED_2),
						ISOTILE_INVALID,
						-1,
						false
					);
					Internal_Damage_High_Bridge_NS_BottomLeft(
						middle_cellptr->Fetch_CellID(), FACING_S);
					Internal_Damage_High_Bridge_NS_TopRight(
						middle_cellptr->Fetch_CellID(), FACING_N);
				}
			}

			return(false);
		}
	} else {
		if (!bridge_deck_cell->IsBridgeDeck) {
			bridge_deck_cell = bridge_deck_cell->BridgeDeckCell;
		}

		int overlay_data = bridge_deck_cell->OverlayData;
		FacingType dir =
			overlay_data < OVERLAYDATA_BRIDGE_NS_FULL1 ? FACING_E : FACING_S;

		switch (overlay_data) {
			case OVERLAYDATA_BRIDGE_EW_FULL1:
			case OVERLAYDATA_BRIDGE_EW_FULL2:
			case OVERLAYDATA_BRIDGE_EW_FULL3:
			case OVERLAYDATA_BRIDGE_EW_FULL4:
			case OVERLAYDATA_BRIDGE_EW_TRANSITION1:
			case OVERLAYDATA_BRIDGE_EW_TRANSITION2:
				bridge_deck_cell->OverlayData = OVERLAYDATA_BRIDGE_EW_DAMAGED;
				Internal_Damage_High_Bridge_EW_BottomRight(
					bridge_deck_cell->Fetch_CellID(), dir);
				Internal_Damage_High_Bridge_EW_TopLeft(
					bridge_deck_cell->Fetch_CellID(), Facing_Sub(dir, FACING_180));
				return(false);

			case OVERLAYDATA_BRIDGE_EW_DAMAGED:
				Internal_Destroy_High_Bridge_EW_BottomRight(
					bridge_deck_cell->Fetch_CellID(), dir);
				Internal_Destroy_High_Bridge_EW_TopLeft(
					bridge_deck_cell->Fetch_CellID(), Facing_Sub(dir, FACING_180));
				bridge_deck_cell->Set_Under_Bridge(FACING_N, false);
				bridge_deck_cell->OverlayData = 0;
				bridge_deck_cell->Overlay = OVERLAY_NONE;
				Destroy_High_Bridge_Connections(cell);
				Update_Bridge_Zones(*this, bridge_deck_cell->CellID);
				return(true);

			case OVERLAYDATA_BRIDGE_EW_END1:
				Internal_Destroy_High_Bridge_EW_BottomRight(
					bridge_deck_cell->Fetch_CellID(), dir);
				bridge_deck_cell->Set_Under_Bridge(FACING_N, false);
				bridge_deck_cell->OverlayData = 0;
				bridge_deck_cell->Overlay = OVERLAY_NONE;
				Destroy_High_Bridge_Connections(cell);
				Update_Bridge_Zones(*this, bridge_deck_cell->CellID);
				return(true);

			case OVERLAYDATA_BRIDGE_EW_END2:
				Internal_Destroy_High_Bridge_EW_TopLeft(
					bridge_deck_cell->Fetch_CellID(), Facing_Sub(dir, FACING_180));
				bridge_deck_cell->Set_Under_Bridge(FACING_N, false);
				bridge_deck_cell->OverlayData = 0;
				bridge_deck_cell->Overlay = OVERLAY_NONE;
				Destroy_High_Bridge_Connections(cell);
				Update_Bridge_Zones(*this, bridge_deck_cell->CellID);
				return(true);

			case OVERLAYDATA_BRIDGE_NS_FULL1:
			case OVERLAYDATA_BRIDGE_NS_FULL2:
			case OVERLAYDATA_BRIDGE_NS_FULL3:
			case OVERLAYDATA_BRIDGE_NS_FULL4:
			case OVERLAYDATA_BRIDGE_NS_TRANSITION1:
			case OVERLAYDATA_BRIDGE_NS_TRANSITION2:
				bridge_deck_cell->OverlayData = OVERLAYDATA_BRIDGE_NS_DAMAGED;
				Internal_Damage_High_Bridge_NS_BottomLeft(
					bridge_deck_cell->Fetch_CellID(), dir);
				Internal_Damage_High_Bridge_NS_TopRight(
					bridge_deck_cell->Fetch_CellID(), Facing_Sub(dir, FACING_180));
				return(false);

			case OVERLAYDATA_BRIDGE_NS_DAMAGED:
				Internal_Destroy_High_Bridge_NS_BottomLeft(
					bridge_deck_cell->Fetch_CellID(), dir);
				Internal_Destroy_High_Bridge_NS_TopRight(
					bridge_deck_cell->Fetch_CellID(), Facing_Sub(dir, FACING_180));
				bridge_deck_cell->Set_Under_Bridge(FACING_W, false);
				bridge_deck_cell->OverlayData = 0;
				bridge_deck_cell->Overlay = OVERLAY_NONE;
				Destroy_High_Bridge_Connections(cell);
				Update_Bridge_Zones(*this, bridge_deck_cell->CellID);
				return(true);

			case OVERLAYDATA_BRIDGE_NS_END1:
				Internal_Destroy_High_Bridge_NS_TopRight(
					bridge_deck_cell->Fetch_CellID(), Facing_Sub(dir, FACING_180));
				bridge_deck_cell->Set_Under_Bridge(FACING_W, false);
				bridge_deck_cell->OverlayData = 0;
				bridge_deck_cell->Overlay = OVERLAY_NONE;
				Destroy_High_Bridge_Connections(cell);
				Update_Bridge_Zones(*this, bridge_deck_cell->CellID);
				return(true);

			case OVERLAYDATA_BRIDGE_NS_END2:
				Internal_Destroy_High_Bridge_NS_BottomLeft(
					bridge_deck_cell->Fetch_CellID(), dir);
				bridge_deck_cell->Set_Under_Bridge(FACING_W, false);
				bridge_deck_cell->OverlayData = 0;
				bridge_deck_cell->Overlay = OVERLAY_NONE;
				Destroy_High_Bridge_Connections(cell);
				Update_Bridge_Zones(*this, bridge_deck_cell->CellID);
				return(true);

			default:
				return(false);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00577920
void MapClass::Detach(AbstractClass const * target, bool all)
{
	if (target->RTTI == RTTI_TAG) {
		for (int index = 0; index < TaggedCells.Count(); index++) {
			CellClass *cellptr = &(*this)[TaggedCells[index]];
			if (cellptr != NULL && cellptr->Tag == (TagClass *)target) {
				cellptr->Attach_Tag(NULL);
				TaggedCells.Delete(cellptr->CellID);
				index--;
			}
		}
		InvalidCell.Detach(target);
	}

	if (target->RTTI == RTTI_TAG) {
		MapTags.Delete((TagClass *)target);
	}
}

// FUNCTION: GAMEMD 0x00577A50
Cell MapClass::Pick_Random_Location(void) const
{
	int x = Map.MapRect.X + Random_Pick(0, Map.MapRect.Width-1);
	int y = Map.MapRect.Y + Random_Pick(0, Map.MapRect.Height-1);
	return(Cell(x, y));
}

// FUNCTION: GAMEMD 0x00577AB0
void MapClass::Reshroud(HouseClass * house)
{
	if (house != NULL) {
		Houses[house->HeapID]->MapIsClear = false;
	}

	if (house == PlayerPtr || house == NULL) {
		if (house == NULL) {
			DebugString("We tried to reset the shroud without an owner");
		}
		Map.Update_Technos_Visibility(false, false);
		Reset_Iterator();
		CellClass * cellptr = Iterate();
		while (cellptr != NULL) {
			cellptr->IsMapped = false;
			cellptr->IsVisible = false;
			cellptr->ShroudCounter = 1;
			cellptr->GapsCoveringThisCell = 0;
			cellptr->IsFogMapped = false;
			cellptr->IsFogVisible = false;
			cellptr = Iterate();
		}
		Map.Reveal_Technos(false, false);
		PlayerPtr->IsVisionary = false;
		Map.Complete_Radar_Refresh();
		Flag_To_Redraw(GS_REDRAW_ALL);
	}
}

// FUNCTION: GAMEMD 0x00577BB0
void MapClass::Shroud_The_Map(HouseClass * house)
{
	if (house != NULL) {
		Houses[house->HeapID]->MapIsClear = false;
	}

	if (house == PlayerPtr || house == NULL) {
		if (house == NULL) {
			DebugString("We tried to reset the shroud without an owner");
		}
		Reset_Iterator();
		CellClass * cellptr = Iterate();
		while (cellptr != NULL) {
			cellptr->IsMapped = false;
			cellptr->IsVisible = false;
			cellptr->IsFogMapped = false;
			cellptr->IsFogVisible = false;
			cellptr = Iterate();
		}
		Map.All_To_Look(false, false);
		PlayerPtr->IsVisionary = false;
		Map.Complete_Radar_Refresh();
		Flag_To_Redraw(GS_REDRAW_ALL);
	}
}

// FUNCTION: GAMEMD 0x00577C90
void MapClass::Reset_Shroud_All(HouseClass * house)
{
	if (house != NULL) {
		Houses[house->HeapID]->MapIsClear = false;
	}

	if (house == PlayerPtr || house == NULL) {
		if (house == NULL) {
			DebugString("We tried to reset the shroud without an owner");
		}
		Map.Update_Technos_Visibility(false, false);
		Reset_Iterator();
		CellClass * cellptr = Iterate();
		while (cellptr != NULL) {
			cellptr->IncreaseShroudCounter();
			if (cellptr->ShroudCounter >= 0) {
				cellptr->IsMapped = false;
				cellptr->IsVisible = false;
				cellptr->IsFogMapped = false;
				cellptr->IsFogVisible = false;
			}
			cellptr = Iterate();
		}
		Map.Reveal_Technos(false, false);
		PlayerPtr->IsVisionary = false;
		Map.Complete_Radar_Refresh();
		Flag_To_Redraw(GS_REDRAW_ALL);
	}
}

// FUNCTION: GAMEMD 0x00577D90
void MapClass::Reveal(HouseClass * house)
{
	if (house != NULL) {
		Houses[house->HeapID]->MapIsClear = true;
	}

	if (house == PlayerPtr || house == NULL) {
		if (house == NULL) {
			DebugString("We tried to clear the shroud without an owner");
		}
		bool edge = (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) && Session.MPGameMode != NULL && !Session.MPGameMode->IsCooperative();
		if (!PlayerPtr->IsVisionary) {
			Map.Update_Technos_Visibility(false, false);
			PlayerPtr->IsVisionary = true;
			Map.Reset_Iterator();
			for (CellClass * cellptr = Map.Iterate(); cellptr != NULL; cellptr = Map.Iterate()) {
				if (edge) {
					int x = cellptr->CellID.X;
					int y = cellptr->CellID.Y;
					if (x == 7) {
						if (y == PlayRect.Width + 5) continue;
					} else if (x == 13) {
						if (y == PlayRect.Width + 11) continue;
					}
					if (x == PlayRect.Height + 13) {
						if (y == PlayRect.Width + PlayRect.Height - 15) continue;
					}
					cellptr->ShroudCounter = 0;
					cellptr->GapsCoveringThisCell = 0;
					cellptr->IsMapped = true;
					cellptr->IsVisible = true;
					cellptr->IsFogMapped = true;
					cellptr->IsFogVisible = true;
				} else {
					cellptr->ShroudCounter = 0;
					cellptr->GapsCoveringThisCell = 0;
					cellptr->IsMapped = true;
					cellptr->IsVisible = true;
					cellptr->IsFogMapped = true;
					cellptr->IsFogVisible = true;
				}
			}
			Map.Reveal_Technos(false, false);
			Map.Complete_Radar_Refresh();
			Map.Flag_To_Redraw(GS_REDRAW_ALL);
		}
	}
}

// FUNCTION: GAMEMD 0x00577F30
void MapClass::Reveal_The_Map(HouseClass * house)
{
	if (house != NULL) {
		Houses[house->HeapID]->MapIsClear = true;
	}

	if (house == PlayerPtr || house == NULL) {
		if (house == NULL) {
			DebugString("We tried to clear the shroud without an owner");
		}
		bool edge = (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) && Session.MPGameMode != NULL && !Session.MPGameMode->IsCooperative();
		if (!PlayerPtr->IsVisionary) {
			PlayerPtr->IsVisionary = true;
			Map.Reset_Iterator();
			CellClass * cellptr = Map.Iterate();
			while (cellptr != NULL) {
				int x = cellptr->CellID.X;
				int y = cellptr->CellID.Y;
				if (!edge || !((x == 7 && y == PlayRect.Width + 5) ||
					(x == 13 && y == PlayRect.Width + 11) ||
					(x == PlayRect.Height + 13 && y == PlayRect.Width + PlayRect.Height - 15))) {
					Map.Shadow_Map_Cell(cellptr->CellID, PlayerPtr);
				}
				cellptr = Map.Iterate();
			}
			Map.Complete_Radar_Refresh();
			Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
		}
	}
}

// FUNCTION: GAMEMD 0x00578080
int MapClass::Get_Height_GL(Coord const & coord)
{
	return(Map[coord].Get_Height(coord));
}

// FUNCTION: GAMEMD 0x00578100
void MapClass::Refresh_Shroud(void)
{
	Reset_Iterator();
	CellClass * cellptr = Iterate();
	while (cellptr != NULL) {
		if (cellptr->IsToShroud) {
			cellptr->IsMapped = false;
			cellptr->IsVisible = false;
			cellptr->IsFogMapped = false;
			cellptr->IsFogVisible = false;
			cellptr->IsToShroud = false;
			cellptr->VisibilityChanged = true;
			TacticalMap->Flag_Cell(*cellptr);
			if (cellptr->ShadowFrame == -2) {
				Map.Reveal_Nearby_Technos(cellptr, PlayerPtr, true);
			}
		}
		cellptr = Iterate();
	}

	Reset_Iterator();
	cellptr = Iterate();
	while (cellptr != NULL) {
		Cell cell = cellptr->Center_Coord().As_Cell();
		char frame = TacticalMap->Cell_Shadow(cell, false);
		if (frame != cellptr->ShadowFrame) {
			cellptr->ShadowFrame = frame;
			cellptr->VisibilityChanged = true;
			TacticalMap->Flag_Cell(*cellptr);
			if (cellptr->ShadowFrame == -2) {
				Map.Reveal_Nearby_Technos(cellptr, PlayerPtr, true);
			}
		}
		cellptr = Iterate();
	}
}

// FUNCTION: GAMEMD 0x00578290
CellClass * MapClass::Iterate(void)
{
	CellClass ** iter = IterCell;

	if (IterColumn != 0) {
		IterX++;
		IterY--;
		IterColumn--;
		IterCell = iter - (MAP_CELL_W - 1);
		return(*iter);
	}

	unsigned x = IterX;
	unsigned y = IterY;
	IterX = y;
	IterY = x;

	if (((IterX + IterY) - (PlayRect.Width + 1)) % 2) {
		IterY++;
		IterColumn = PlayRect.Width - 1;
	} else {
		IterX++;
		IterColumn = PlayRect.Width - 2;
	}

	IterCell = &Array[IterX + (IterY * MAP_CELL_H)];

	return(*iter);
}

// FUNCTION: GAMEMD 0x00578350
void MapClass::Reset_Iterator(void)
{
	IterX = 1;
	IterY = PlayRect.Width;
	IterColumn = PlayRect.Width - 1;
	IterCell = &Array[IterX + (IterY * MAP_CELL_H)];
}

// FUNCTION: GAMEMD 0x00578390
bool MapClass::In_Local_Radar(Rect const & rect, bool useheight) const
{
	return(In_Local_Radar(Cell(rect.X, rect.Y), useheight) &&
		In_Local_Radar(Cell(rect.X + rect.Width - 1, rect.Y), useheight) &&
		In_Local_Radar(Cell(rect.X, rect.Y + rect.Height - 1), useheight) &&
		In_Local_Radar(Cell(rect.X + rect.Width - 1, rect.Y + rect.Height - 1), useheight) ? 1 : 0);
}

// FUNCTION: GAMEMD 0x00578460
bool MapClass::In_Local_Radar(Cell const & cell, bool useheight) const
{
	int x = cell.X;
	int y = cell.Y;
	int cell_height = 0;

	if (useheight) {
		CellClass *cellptr = &Map[cell];

		cell_height = cellptr->Height;
		if (cellptr->Ramp && x + y < PlayRect.Width + 2*LocalRect.Y + 4 + cell_height) {
			cell_height++;
		}
	}

	if ((x + y > PlayRect.Width + 2*LocalRect.Y + cell_height) &&
		(x + y <= PlayRect.Width + 2*(LocalRect.Y + LocalRect.Height + 1) + cell_height) &&
		(x - y < 2*(LocalRect.X + LocalRect.Width) - PlayRect.Width) &&
		(y - x < PlayRect.Width - 2*LocalRect.X)) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00578540
bool MapClass::In_Local_Radar(CellClass const * cell, bool useheight) const
{
	int x = cell->CellID.X;
	int y = cell->CellID.Y;
	int cell_height = 0;
	if (useheight) {
		cell_height = cell->Height;
		if (cell->Ramp && x + y < PlayRect.Width + 2*LocalRect.Y + 4 + cell_height) {
			cell_height++;
		}
	}

	if ((x + y > PlayRect.Width + 2*LocalRect.Y + cell_height) &&
		(x + y <= PlayRect.Width + 2*(LocalRect.Y + LocalRect.Height + 1) + cell_height) &&
		(x - y < 2*(LocalRect.X + LocalRect.Width) - PlayRect.Width) &&
		(y - x < PlayRect.Width - 2*LocalRect.X)) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005785F0
bool MapClass::In_Local_Radar(Coord const & coord) const
{
	return(In_Local_Radar(coord.As_Cell()));
}

// FUNCTION: GAMEMD 0x00578640
bool MapClass::In_Area_Radar(Rect const & rect, Cell const & cell, bool useheight) const
{
	int x = cell.X;
	int y = cell.Y;
	int cell_height = 0;
	if (useheight) {
		CellClass *cellptr = &Map[cell];

		cell_height = cellptr->Height;
		if (cellptr->Ramp && x + y < PlayRect.Width + 2*rect.Y + 4 + cell_height) {
			cell_height++;
		}
	}

	if ((x + y > PlayRect.Width + 2*rect.Y + cell_height) &&
		(x + y <= PlayRect.Width + 2*(rect.Y + rect.Height + 1) + cell_height) &&
		(x - y < 2*(rect.X + rect.Width) - PlayRect.Width) &&
		(y - x < PlayRect.Width - 2*rect.X)) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00578710
CellClass * MapClass::Local_Iterate(void)
{
	while (LocalIterX + LocalIterY <= PlayRect.Width + 2 * (LocalRect.Height + LocalRect.Y) + 12) {

		int x = LocalIterX;
		int y = LocalIterY;

		Cell cell(x, y);

		if (x - y >= 2 * (LocalRect.X + LocalRect.Width) - PlayRect.Width - 2) {
			int t = ((LocalIterX - PlayRect.Width) + LocalIterY - 1) & 1;
			bool odd = (t == 1);

			int delta = odd ? 2 : 1;

			int w = LocalRect.Width;
			w -= delta;

			LocalIterX -= w;
			LocalIterY += w;

			if (odd) {
				LocalIterY++;
			} else {
				LocalIterX++;
			}
		} else {
			LocalIterX++;
			LocalIterY--;
		}

		if (In_Local_Radar(cell, true)) {
			return(&(*this)[cell]);
		}
	}

	return(NULL);
}

// FUNCTION: GAMEMD 0x00578850
void MapClass::Reset_Local_Iterator(void)
{
	LocalIterX = LocalRect.X + LocalRect.Y + 1;
	LocalIterY = PlayRect.Width - LocalRect.X + LocalRect.Y;
}

// FUNCTION: GAMEMD 0x00578880
CellClass * MapClass::Get_Local_Grid_Cell(Cell const & cell, int spacing, bool unbiased)
{
	if (spacing == 1) {
		return(&Map[cell]);
	}

	int x = cell.X;
	int y = cell.Y;
	Cell local(LocalRect.X + LocalRect.Y + 1, PlayRect.Width - LocalRect.X + LocalRect.Y);
	int xx = (6000 * spacing + local.X - x) % spacing;
	int yy = (6000 * spacing + local.Y - y) % spacing;

	if (xx > 0) {
		x += spacing - xx;
	}
	if (yy > 0) {
		y += spacing - yy;
	}

	int dsum = local.X + local.Y;
	if (unbiased || (y + x < dsum + 2 * LocalRect.Height / 3)) {
		return(&Map[Cell(x, y)]);
	} else if (y + x < dsum + 4 * LocalRect.Height / 3 && spacing > 2) {
		return(&Map[Cell(x, y) - Cell((spacing / 2), (spacing / 2))]);
	} else {
		return(&Map[Cell(x, y) - Cell((spacing - 1), (spacing - 1))]);
	}
}

// FUNCTION: GAMEMD 0x00578AC0
void MapClass::Increment_Redraw_Counter(void)
{
	Redraws++;
}

// FUNCTION: GAMEMD 0x00578AD0
bool MapClass::Try_Open_Gate(FootClass * foot, Cell const & cell)
{
	FootClass * optr = (FootClass *)Map[cell].Cell_Occupier();
	while (optr != NULL) {

		if (foot != optr) {

			BuildingClass * bptr = (BuildingClass *)optr;
			if (bptr->RTTI == RTTI_BUILDING && bptr->Class->IsGate) {

				if (bptr->House->Is_Ally(foot)) {
					return(bptr->Open_Gate());
				}

				if (bptr->Is_Gate_Open()) {
					return(true);
				}
			}
		}

		optr = (FootClass *)optr->Next;
	}
	return(true);
}

// FUNCTION: GAMEMD 0x00578B70
int MapClass::Cell_To_Local_Sector_Index(Cell const & cell)
{
	int w1 = (2 * LocalRect.Width - 1) % 3;
	int w2 = (2 * LocalRect.Width - 1) / 3;

	int h1 = (2 * LocalRect.Height - 1) % 3;
	int h2 = (2 * LocalRect.Height - 1) / 3;

	int x1 = LocalRect.X + LocalRect.Y + 1;
	int y1 = PlayRect.Width - LocalRect.X + LocalRect.Y;

	Cell pos = Cell(x1, y1);

	int x2 = (cell.X + (pos.Y - (w1 ? 1 : 0) - pos.X - cell.Y)) / w2;
	int y2 = (cell.X + (cell.Y - (h1 ? 1 : 0) - pos.X - pos.Y)) / h2;

	if (x2 == 3) {
		x2 = 2;
	}
	if (y2 == 3) {
		y2 = 2;
	}

	return(x2 + 3 * y2 + 1);
}

// FUNCTION: GAMEMD 0x00578C50
Cell MapClass::Local_Sector_Index_To_Cell(int index)
{
	int w1 = (2 * LocalRect.Width - 1) % 3;
	int w2 = (2 * LocalRect.Width - 1) / 3;

	int h1 = (2 * LocalRect.Height - 1) % 3;
	int h2 = (2 * LocalRect.Height - 1) / 3;

	int x = (index - 1) % 3;
	int y = (index - 1) / 3;

	int sector_x1 = (w1 ? 1 : 0) + (x * w2);
	int sector_y1 = (h1 ? 1 : 0) + (y * h2);

	Cell pos = Cell(LocalRect.X + LocalRect.Y + 1, PlayRect.Width - LocalRect.X + LocalRect.Y);

	int sector_x2 = sector_x1 + ((sector_x1 & 1) ? 1 : 0);
	int sector_y2 = sector_y1 + ((sector_y1 & 1) ? 1 : 0);

	int x2 = (sector_y2 + sector_x2) / 2;
	int y2 = (sector_y1 - sector_x1) / 2;

	return(Cell(x2,y2) + pos);
}

// FUNCTION: GAMEMD 0x00578D60
bool MapClass::Is_Tile_Shore(IsometricTileType tile)
{
	if (IS_TILE_IN_SET(ShorePieces, SHORE_PIECES_COUNT)) return(true);

	return(false);
}

// FUNCTION: GAMEMD 0x00578D80
bool MapClass::Is_Tile_Cliff(IsometricTileType tile, int subtile)
{
	if (IS_TILE_IN_SET(CliffSet, CLIFF_COUNT)) return(true);

	if (IS_TILE_IN_SET(WaterfallEast, WATERFALL_EAST_COUNT)) {
		if (tile == IsometricTileTypeClass::WaterfallEast || tile == IsometricTileTypeClass::WaterfallEast + WATERFALL_EAST_COUNT-1) {
			if (subtile == 0 || subtile == 4) {
				return(false);
			}
		}
		return(true);
	}

	if (IS_TILE_IN_SET(WaterfallWest, WATERFALL_WEST_COUNT)) {
		if (tile == IsometricTileTypeClass::WaterfallWest || tile == IsometricTileTypeClass::WaterfallWest + WATERFALL_WEST_COUNT-1) {
			if (subtile == 1 || subtile == 3) {
				return(false);
			}
		}
		return(true);
	}

	if (IS_TILE_IN_SET(WaterfallSouth, WATERFALL_SOUTH_COUNT)) {
		if (tile == IsometricTileTypeClass::WaterfallSouth || tile == IsometricTileTypeClass::WaterfallSouth + WATERFALL_SOUTH_COUNT-1) {
			if (subtile == 0 || subtile == 1) {
				return(false);
			}
		}
		return(true);
	}

	if (IS_TILE_IN_SET(WaterfallNorth, WATERFALL_NORTH_COUNT)) {
		if (tile == IsometricTileTypeClass::WaterfallNorth || tile == IsometricTileTypeClass::WaterfallNorth + WATERFALL_NORTH_COUNT-1) {
			if (subtile == 2 || subtile == 3) {
				return(false);
			}
		}
		return(true);
	}

	if (IS_TILE_IN_SET(CliffRamps, CLIFF_RAMPS_COUNT)) return(true);

	return(false);
}

// FUNCTION: GAMEMD 0x00578E60
bool MapClass::Build_All_Cliffs(int, int region_id)
{
	bool expanded = true;

	bool is_temp_data = false;
	if (RMGCellData == NULL) {
		RMGCellData = new MapRegionClass::CellData[MapCellStride * MapCellStride];
		is_temp_data = true;
	}

	int r = MapCellStride;
	int s = r * r;
	for (int i = 0; i < s; i++) {
		MapRegionClass::Get_Cell_Data(i).InFillReach = true;
	}

	Map.Set_Cursor_Shape(NULL);

	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr != NULL && expanded) {
		expanded = Expand_High_Ground(cptr, region_id);
		cptr = Map.Iterate();
	}

	Map.Reset_Iterator();
	cptr = Map.Iterate();
	while (cptr != NULL && expanded) {
		if (cptr->Ramp == 0 && cptr->Is_Tile_Clear()) {
			expanded = Place_Cliff(cptr, region_id);
		}
		cptr = Map.Iterate();
	}

	ObjectClass * obj = Map.PendingObjectPtr;
	Map.PendingObject = NULL;
	if (obj) {
		delete obj;
		Map.PendingObjectPtr = NULL;
	}

	if (is_temp_data) {
		delete [] RMGCellData;
		RMGCellData = NULL;
	}

	return(expanded);
}

// FUNCTION: GAMEMD 0x00579010
bool MapClass::Expand_High_Ground(CellClass * cellptr, int region_id)
{
	bool expand = false;
	int mask = Get_High_Ground_Mask(cellptr);

	if ((mask & (MG_FACINGF_N | MG_FACINGF_W)) == (MG_FACINGF_N | MG_FACINGF_W) &&
		(mask & (MG_FACINGF_SW | MG_FACINGF_NE)) == (MG_FACINGF_SW | MG_FACINGF_NE)) {
		expand = true;
	}

	if ((mask & MG_FACINGF_W) != 0) {
		if ((Get_High_Ground_Mask(&Map[cellptr->Fetch_CellID() + Cell(1, 0)]) & MG_FACINGF_E) != 0) {
			expand = true;
		}
	}

	if ((mask & MG_FACINGF_E) != 0) {
		if ((Get_High_Ground_Mask(&Map[cellptr->Fetch_CellID() + Cell(-1, 0)]) & MG_FACINGF_W) != 0) {
			expand = true;
		}
	}

	if ((mask & MG_FACINGF_S) != 0) {
		if ((Get_High_Ground_Mask(&Map[cellptr->Fetch_CellID() + Cell(0, -1)]) & MG_FACINGF_N) != 0) {
			expand = true;
		}
	}

	if ((mask & MG_FACINGF_N) != 0) {
		if ((Get_High_Ground_Mask(&Map[cellptr->Fetch_CellID() + Cell(0, 1)]) & MG_FACINGF_S) != 0) {
			expand = true;
		}
	}

	if ((mask & (MG_FACINGF_SW | MG_FACINGF_NE)) == (MG_FACINGF_SW | MG_FACINGF_NE) &&
		((mask & (MG_FACINGF_S | MG_FACINGF_E)) != (MG_FACINGF_S | MG_FACINGF_E) ||
		 (mask & (MG_FACINGF_N | MG_FACINGF_NW | MG_FACINGF_W)) != 0) &&
		((mask & (MG_FACINGF_N | MG_FACINGF_W)) != (MG_FACINGF_N | MG_FACINGF_W) ||
		 (mask & (MG_FACINGF_S | MG_FACINGF_SE | MG_FACINGF_E)) != 0)) {
		expand = true;
	}

	if ((mask & (MG_FACINGF_NW | MG_FACINGF_SE)) == (MG_FACINGF_NW | MG_FACINGF_SE) &&
		((mask & (MG_FACINGF_W | MG_FACINGF_S)) != (MG_FACINGF_W | MG_FACINGF_S) ||
		 (mask & (MG_FACINGF_N | MG_FACINGF_E | MG_FACINGF_NE)) != 0) &&
		((mask & (MG_FACINGF_N | MG_FACINGF_E)) != (MG_FACINGF_N | MG_FACINGF_E) ||
		 (mask & (MG_FACINGF_W | MG_FACINGF_SW | MG_FACINGF_S)) != 0)) {
		expand = true;
	}

	if ((mask & (MG_FACINGF_W | MG_FACINGF_S | MG_FACINGF_SE)) == (MG_FACINGF_W | MG_FACINGF_SE) ||
		(mask & (MG_FACINGF_N | MG_FACINGF_W | MG_FACINGF_NE)) == (MG_FACINGF_W | MG_FACINGF_NE) ||
		(mask & (MG_FACINGF_SW | MG_FACINGF_S | MG_FACINGF_E)) == (MG_FACINGF_SW | MG_FACINGF_E) ||
		(mask & (MG_FACINGF_N | MG_FACINGF_NW | MG_FACINGF_E)) == (MG_FACINGF_NW | MG_FACINGF_E) ||
		(mask & (MG_FACINGF_S | MG_FACINGF_E | MG_FACINGF_NE)) == (MG_FACINGF_S | MG_FACINGF_NE) ||
		(mask & (MG_FACINGF_NW | MG_FACINGF_W | MG_FACINGF_S)) == (MG_FACINGF_NW | MG_FACINGF_S) ||
		(mask & (MG_FACINGF_N | MG_FACINGF_SE | MG_FACINGF_E)) == (MG_FACINGF_N | MG_FACINGF_SE) ||
		(mask & (MG_FACINGF_N | MG_FACINGF_W | MG_FACINGF_SW)) == (MG_FACINGF_N | MG_FACINGF_SW)) {
		expand = true;
	}

	if ((mask & (MG_FACINGF_N | MG_FACINGF_S)) == (MG_FACINGF_N | MG_FACINGF_S) ||
		(mask & (MG_FACINGF_W | MG_FACINGF_E)) == (MG_FACINGF_W | MG_FACINGF_E)) {
		expand = true;
	}

	if (expand) {
		int cell_region_id = RandomMapGen.Get_Cell_Data_Region(cellptr->Fetch_CellID());
		if (cell_region_id > 0 && cell_region_id != region_id && region_id != -1) {
			return(false);
		}
		cellptr->Height += 4;
		RandomMapGen.Set_Cell_Data_Region(cellptr->Fetch_CellID(), region_id);
		for (FacingType dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
			Expand_High_Ground(&cellptr->Adjacent_Cell(dir), region_id);
		}
	}
	return(true);
}

// SYNTHETIC: GAMEMD 0x00579320 SYMBOL
// _$E236
const Cell CliffVariantOffsets[] = {
	Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0),
	Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0),
	Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0),
	Cell(0, 0), Cell(1, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0), Cell(0, 0),
};

unsigned int Pick_Random_UInt(unsigned int minval, unsigned int maxval);

// FUNCTION: GAMEMD 0x00579620
bool MapClass::Place_Cliff(CellClass * cellptr, int region_id)
{
	int random6 = Pick_Random_UInt(0, 5);
	int mask = Get_High_Ground_Mask(cellptr);

	int variant = -1;
	int south;
	int east;
	int southeast;

	if ((mask & (MG_FACINGF_N | MG_FACINGF_W)) == (MG_FACINGF_N | MG_FACINGF_W)) {

		south = Get_High_Ground_Mask(&Map[cellptr->Fetch_CellID() + Cell(0, 1)]);
		east = Get_High_Ground_Mask(&Map[cellptr->Fetch_CellID() + Cell(1, 0)]);

		if ((south & MG_FACINGF_W) != 0 || (east & MG_FACINGF_N) != 0) {
			variant = 34;
		} else {
			variant = random6 % 3 + 9;
		}

	} else if ((mask & (MG_FACINGF_N | MG_FACINGF_E)) == (MG_FACINGF_N | MG_FACINGF_E)) {
		variant = 39;

	} else if ((mask & (MG_FACINGF_E | MG_FACINGF_S)) == (MG_FACINGF_E | MG_FACINGF_S)) {
		variant = 33;

	} else if ((mask & (MG_FACINGF_S | MG_FACINGF_W)) == (MG_FACINGF_S | MG_FACINGF_W)) {
		variant = 40;
	}

	if (variant == -1) {

		if ((mask & MG_FACINGF_E) != 0) {

			south = Get_High_Ground_Mask(&Map[cellptr->Fetch_CellID() + Cell(0, 1)]);
			southeast = Get_High_Ground_Mask(&Map[cellptr->Fetch_CellID() + Cell(1, 1)]);

			if ((mask & MG_FACINGF_SE) != 0 && (mask & (MG_FACINGF_SW | MG_FACINGF_S)) == 0 && (south & (MG_FACINGF_E | MG_FACINGF_S)) != (MG_FACINGF_E | MG_FACINGF_S)) {
				variant = random6 % 3 + 35;
			} else if ((mask & (MG_FACINGF_SE | MG_FACINGF_S)) != 0 || (southeast & MG_FACINGF_E) != 0 || (random6 & 1) == 0) {
				variant = 38;
			} else {
				variant = 1;
			}

		} else if ((mask & MG_FACINGF_W) != 0) {

			south = Get_High_Ground_Mask(&Map[cellptr->Fetch_CellID() + Cell(0, 1)]);

			if ((mask & MG_FACINGF_SW) == 0 || (mask & (MG_FACINGF_SE | MG_FACINGF_S)) != 0 || (south & (MG_FACINGF_S | MG_FACINGF_W)) == (MG_FACINGF_S | MG_FACINGF_W)) {
				variant = 18;
			} else {
				variant = random6 % 3 + 15;
			}

		} else if ((mask & MG_FACINGF_S) != 0) {

			east = Get_High_Ground_Mask(&Map[cellptr->Fetch_CellID() + Cell(1, 0)]);
			southeast = Get_High_Ground_Mask(&Map[cellptr->Fetch_CellID() + Cell(1, 1)]);

			if ((mask & MG_FACINGF_SE) == 0 || (mask & (MG_FACINGF_NE | MG_FACINGF_E)) != 0 || (east & (MG_FACINGF_E | MG_FACINGF_S)) == (MG_FACINGF_E | MG_FACINGF_S)) {
				if ((mask & (MG_FACINGF_E | MG_FACINGF_SE)) != 0 || (southeast & MG_FACINGF_S) != 0 || (random6 & 1) == 0) {
					variant = 26;
				} else {
					variant = 21;
				}
			} else {
				variant = random6 % 3 + 23;
			}

		} else if ((mask & MG_FACINGF_N) != 0) {

			east = Get_High_Ground_Mask(&Map[cellptr->Fetch_CellID() + Cell(1, 0)]);

			if ((mask & MG_FACINGF_NE) == 0 || (mask & (MG_FACINGF_E | MG_FACINGF_SE)) != 0 || (east & (MG_FACINGF_N | MG_FACINGF_E)) == (MG_FACINGF_N | MG_FACINGF_E)) {
				variant = 8;
			} else {
				variant = random6 % 3 + 5;
			}
		}
	}

	if (variant == -1) {

		if ((mask & MG_FACINGF_NE) != 0) {
			variant = 2;

		} else if ((mask & MG_FACINGF_SE) != 0) {
			variant = (random6 & 1) + 29;

		} else if ((mask & MG_FACINGF_SW) != 0) {
			variant = 22;

		} else if ((mask & MG_FACINGF_NW) != 0) {
			variant = random6 % 3 + 12;

		} else {
			goto done;
		}
	}

	if (variant <= 0) {
		goto done;
	}

	Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::CliffSet + variant - 1];

	{
		Cell target = cellptr->Fetch_CellID();
		target = CliffVariantOffsets[variant - 1] + target;
		Map.Set_Cursor_Pos(target);

		bool success = true;
		bool picked = Pick_Random_Tile_Variant(ISOTILE_CLEAR, 0, cellptr->Height, region_id, success, false);

		if (!picked && !success) {
			return(false);
		}
	}

done:
	return(true);
}

// FUNCTION: GAMEMD 0x00579B70
int MapClass::Get_High_Ground_Mask(CellClass * cellptr)
{
	int mask = 0;
	int height = cellptr->Height;
	Cell origin = cellptr->Fetch_CellID();

	if (!Map.In_Radar(origin) || !MapRegionClass::Get_Cell_Data(origin).InFillReach) {
		return(0);
	}

	CellClass * cptr_ne = &Map[Cell(origin + Cell(1, -1))];
	CellClass * cptr_e = &Map[Cell(origin + Cell(1, 0))];
	CellClass * cptr_se = &Map[Cell(origin + Cell(1, 1))];
	CellClass * cptr_s = &Map[Cell(origin + Cell(0, 1))];
	CellClass * cptr_sw = &Map[Cell(origin + Cell(-1, 1))];
	CellClass * cptr_w = &Map[Cell(origin + Cell(-1, 0))];
	CellClass * cptr_nw = &Map[Cell(origin + Cell(-1, -1))];
	CellClass * cptr_n = &Map[Cell(origin + Cell(0, -1))];

	if (Map.In_Radar(origin + Cell(-1, -1)) && cptr_nw->Height == height + 4 && !cptr_nw->Is_Tile_Cliff()) {
		mask |= MG_FACINGF_NW;
	}
	if (Map.In_Radar(origin + Cell(0, -1)) && cptr_n->Height == height + 4 && !cptr_n->Is_Tile_Cliff()) {
		mask |= MG_FACINGF_N;
	}
	if (Map.In_Radar(origin + Cell(1, -1)) && cptr_ne->Height == height + 4 && !cptr_ne->Is_Tile_Cliff()) {
		mask |= MG_FACINGF_NE;
	}
	if (Map.In_Radar(origin + Cell(-1, 0)) && cptr_w->Height == height + 4 && !cptr_w->Is_Tile_Cliff()) {
		mask |= MG_FACINGF_W;
	}
	if (Map.In_Radar(origin + Cell(1, 0)) && cptr_e->Height == height + 4 && !cptr_e->Is_Tile_Cliff()) {
		mask |= MG_FACINGF_E;
	}
	if (Map.In_Radar(origin + Cell(-1, 1)) && cptr_sw->Height == height + 4 && !cptr_sw->Is_Tile_Cliff()) {
		mask |= MG_FACINGF_SW;
	}
	if (Map.In_Radar(origin + Cell(0, 1)) && cptr_s->Height == height + 4 && !cptr_s->Is_Tile_Cliff()) {
		mask |= MG_FACINGF_S;
	}
	if (Map.In_Radar(origin + Cell(1, 1)) && cptr_se->Height == height + 4 && !cptr_se->Is_Tile_Cliff()) {
		mask |= MG_FACINGF_SE;
	}
	return(mask);
}

// FUNCTION: GAMEMD 0x0057A0C0
bool MapClass::Build_All_Shores(int region_id, bool flat_height)
{
	Map.Set_Cursor_Shape(NULL);

	bool is_temp_data = false;
	if (RMGCellData == NULL) {
		RMGCellData = new MapRegionClass::CellData[MapCellStride * MapCellStride];
		is_temp_data = true;
	}

	int r = MapCellStride;
	int s = r * r;
	for (int i = 0; i < s; i++) {
		MapRegionClass::Get_Cell_Data(i).WaterMask = -1;
	}

	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	bool expanded = true;
	while (cptr != NULL && expanded) {
		expanded = Expand_Water(cptr, region_id, flat_height);
		cptr = Map.Iterate();
	}

	Map.Reset_Iterator();
	cptr = Map.Iterate();
	while (cptr != NULL && expanded) {
		Prune_Water(cptr, region_id, flat_height);
		cptr = Map.Iterate();
	}

	Map.Reset_Iterator();
	cptr = Map.Iterate();
	while (cptr != NULL && expanded) {
		expanded = Place_Shore(cptr, 1, region_id, flat_height);
		cptr = Map.Iterate();
	}

	Map.Reset_Iterator();
	cptr = Map.Iterate();
	while (cptr != NULL && expanded) {
		expanded = Place_Shore(cptr, 2, region_id, flat_height);
		cptr = Map.Iterate();
	}

	ObjectClass * obj = Map.PendingObjectPtr;
	Map.PendingObject = NULL;
	if (obj) {
		delete obj;
		Map.PendingObjectPtr = NULL;
	}

	if (is_temp_data) {
		delete [] RMGCellData;
		RMGCellData = NULL;
	}

	return(expanded);
}

// FUNCTION: GAMEMD 0x0057A320
void MapClass::Prune_Water(CellClass * cellptr, int region_id, bool flat_height)
{
	IsometricTileType itype = cellptr->ITType;
	if (itype >= IsometricTileTypeClass::WaterSet && itype < IsometricTileType(IsometricTileTypeClass::WaterSet + WATER_COUNT-2)) {
		int mask = Get_Water_Mask(cellptr, 2);
		if (mask == (MG_FACINGF_N | MG_FACINGF_NE | MG_FACINGF_E | MG_FACINGF_SE | MG_FACINGF_NW) ||
			mask == (MG_FACINGF_SE | MG_FACINGF_S | MG_FACINGF_SW | MG_FACINGF_W | MG_FACINGF_NW) ||
			mask == (MG_FACINGF_N | MG_FACINGF_NE | MG_FACINGF_SW | MG_FACINGF_W | MG_FACINGF_NW) ||
			mask == (MG_FACINGF_NE | MG_FACINGF_E | MG_FACINGF_SE | MG_FACINGF_S | MG_FACINGF_SW) ||
			mask == (MG_FACINGF_N | MG_FACINGF_E | MG_FACINGF_SE | MG_FACINGF_NW) ||
			mask == (MG_FACINGF_SE | MG_FACINGF_S | MG_FACINGF_W | MG_FACINGF_NW) ||
			mask == (MG_FACINGF_N | MG_FACINGF_NE | MG_FACINGF_SW | MG_FACINGF_W) ||
			mask == (MG_FACINGF_NE | MG_FACINGF_E | MG_FACINGF_S | MG_FACINGF_SW)) {

			cellptr->ITType = ISOTILE_NONE;
			cellptr->SubTile = 0;
			if (flat_height) {
				MapRegionClass::Get_Cell_Data(cellptr->CellID).RegionID = region_id;
			}
			for (FacingType facing = FACING_N; facing < FACING_COUNT; facing++) {
				CellClass * adjptr = &cellptr->Adjacent_Cell(facing);
				if (My_In_Radar(adjptr->Fetch_CellID())) {
					MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(adjptr->Fetch_CellID());
					data.WaterMask = -1;
					data.WaterMask = Get_Water_Mask(adjptr, 2);
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0057A430
bool MapClass::Expand_Water(CellClass * cellptr, int region_id, bool flat_height)
{
	bool expand = false;

	MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(cellptr->Fetch_CellID());
	data.WaterMask = Get_Water_Mask(cellptr, 2);

	int mask = Get_Water_Mask(cellptr, 0);
	if (mask > 0) {

		if (mask == (MG_FACINGF_NE | MG_FACINGF_E | MG_FACINGF_S) ||
			mask == (MG_FACINGF_E | MG_FACINGF_S | MG_FACINGF_SW)) {
			expand = true;
		}

		if ((mask & (MG_FACINGF_W | MG_FACINGF_N)) == (MG_FACINGF_W | MG_FACINGF_N) && (mask & (MG_FACINGF_NE | MG_FACINGF_SW)) == 0 ||
			(mask & (MG_FACINGF_E | MG_FACINGF_N)) == (MG_FACINGF_E | MG_FACINGF_N) && (mask & (MG_FACINGF_SE | MG_FACINGF_NW)) == 0 ||
			(mask & (MG_FACINGF_E | MG_FACINGF_S)) == (MG_FACINGF_E | MG_FACINGF_S) && (mask & (MG_FACINGF_NE | MG_FACINGF_SW)) == 0 ||
			(mask & (MG_FACINGF_S | MG_FACINGF_W)) == (MG_FACINGF_S | MG_FACINGF_W) && (mask & (MG_FACINGF_SE | MG_FACINGF_NW)) == 0) {
			expand = true;
		}

		if ((mask & MG_FACINGF_W) != 0) {
			int mask1 = Get_Water_Mask(&Map[cellptr->Fetch_CellID() + Cell(1, 0)], 0);
			int mask2 = Get_Water_Mask(&Map[cellptr->Fetch_CellID() + Cell(2, 0)], 0);
			if ((mask1 & MG_FACINGF_E) != 0 || (mask2 & MG_FACINGF_E) != 0) {
				expand = true;
			}
		}

		if ((mask & MG_FACINGF_E) != 0) {
			int mask1 = Get_Water_Mask(&Map[cellptr->Fetch_CellID() + Cell(-1, 0)], 0);
			int mask2 = Get_Water_Mask(&Map[cellptr->Fetch_CellID() + Cell(-2, 0)], 0);
			if ((mask1 & MG_FACINGF_W) != 0 || (mask2 & MG_FACINGF_W) != 0) {
				expand = true;
			}
		}

		if ((mask & MG_FACINGF_S) != 0) {
			int mask1 = Get_Water_Mask(&Map[cellptr->Fetch_CellID() + Cell(0, -1)], 0);
			int mask2 = Get_Water_Mask(&Map[cellptr->Fetch_CellID() + Cell(0, -2)], 0);
			if ((mask1 & MG_FACINGF_N) != 0 || (mask2 & MG_FACINGF_N) != 0) {
				expand = true;
			}
		}

		if ((mask & MG_FACINGF_N) != 0) {
			int mask1 = Get_Water_Mask(&Map[cellptr->Fetch_CellID() + Cell(0, 1)], 0);
			int mask2 = Get_Water_Mask(&Map[cellptr->Fetch_CellID() + Cell(0, 2)], 0);
			if ((mask1 & MG_FACINGF_S) != 0 || (mask2 & MG_FACINGF_S) != 0) {
				expand = true;
			}
		}

		if ((mask & (MG_FACINGF_N | MG_FACINGF_S)) == (MG_FACINGF_N | MG_FACINGF_S) ||
			(mask & (MG_FACINGF_E | MG_FACINGF_W)) == (MG_FACINGF_E | MG_FACINGF_W) ||
			expand) {

			int cell_region_id = RandomMapGen.Get_Cell_Data_Region(cellptr->Fetch_CellID());
			if (cell_region_id > 0 && cell_region_id != region_id && !flat_height) {
				return(false);
			}
			cellptr->ITType = IsometricTileType(IsometricTileTypeClass::WaterSet);
			cellptr->SubTile = 0;
			if (flat_height) {
				RandomMapGen.Set_Cell_Data_Region(cellptr->Fetch_CellID(), 0);
			} else {
				RandomMapGen.Set_Cell_Data_Region(cellptr->Fetch_CellID(), region_id);
			}
			for (FacingType dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
				CellClass * adjptr = &cellptr->Adjacent_Cell(dir);
				if (My_In_Radar(adjptr->Fetch_CellID())) {
					MapRegionClass::Get_Cell_Data(adjptr->Fetch_CellID()).WaterMask = -1;
					Expand_Water(adjptr, region_id, flat_height);
				}
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x0057A900
int MapClass::Straight_Shore_Length(CellClass * cellptr, FacingType direction)
{
	FacingType snap[4] = {
		FACING_E,
		FACING_S,
		FACING_E,
		FACING_S,
	};

	int count = 1;
	FacingType s_direction = snap[direction / 2];
	CellClass * adj1 = &cellptr->Adjacent_Cell(s_direction);
	CellClass * adj2 = &adj1->Adjacent_Cell(direction);
	bool side_1_is_land = adj1->Is_Tile_Water() == false;
	bool side_2_is_water = adj2->Is_Tile_Water();

	while (side_1_is_land && side_2_is_water) {
		count++;
		adj1 = &adj1->Adjacent_Cell(s_direction);
		adj2 = &adj2->Adjacent_Cell(s_direction);
		side_1_is_land = adj1->Is_Tile_Water() == false;
		side_2_is_water = adj2->Is_Tile_Water();
	}

	return(count);
}

int ShorePieceGroups[] = {
	0, 0, 0, 1, 2, 3, 4, 4, 5, 5,
	5, 6, 7, 8, 9, 9, 10, 10, 10, 11,
	12, 13, 14, 14, 15, 15, 15, 16, 17, 18,
	19, 19, 20, 20, 21, 21, 22, 22, 23, 23,
	24, 25
};

int ShorePieceFacings[] = {
	4, 4, 4, 4, 4, 4, 3, 3, 2, 2,
	2, 2, 2, 2, 1, 1, 0, 0, 0, 0,
	0, 0, 7, 7, 6, 6, 6, 6, 6, 6,
	5, 5, 3, 3, 1, 1, 7, 7, 5, 5,
	4, 4
};

FacingType BridgeSideFacings[] = {
	FACING_N,
	FACING_N,
	FACING_NONE,
	FACING_E,
	FACING_E,
	FACING_NONE,
	FACING_N,
	FACING_N,
	FACING_N,
	FACING_N,
	FACING_N,
	FACING_E,
	FACING_E,
	FACING_E,
	FACING_E,
	FACING_E
};

// GLOBAL: GAMEMD 0x0082A984
int FromRegionQuadrants[FACING_COUNT][2] = {
	{ 0, 1 }, { 1, 1 }, { 1, 3 }, { 3, 3 }, { 2, 3 }, { 2, 2 }, { 0, 2 }, { 0, 0 },
};

// GLOBAL: GAMEMD 0x0082A9C4
int ToRegionQuadrants[FACING_COUNT][2] = {
	{ 2, 3 }, { 2, 2 }, { 0, 2 }, { 0, 0 }, { 0, 1 }, { 1, 1 }, { 1, 3 }, { 3, 3 },
};

// SYNTHETIC: GAMEMD 0x0057A9C0 SYMBOL
// _$E240
Cell ShorePieceOffsets[] = {
	Cell(0, -1),
	Cell(0, -1),
	Cell(0, -1),
	Cell(0, -1),
	Cell(0, -2),
	Cell(-1, -2),
	Cell(-1, -1),
	Cell(-1, -1),
	Cell(-1, 0),
	Cell(-1, 0),
	Cell(-1, 0),
	Cell(-1, 0),
	Cell(-2, -1),
	Cell(-2, 0),
	Cell(-1, 0),
	Cell(-1, 0),
	Cell(0, 0),
	Cell(0, 0),
	Cell(0, 0),
	Cell(0, 0),
	Cell(0, 0),
	Cell(-1, 0),
	Cell(0, 0),
	Cell(0, 0),
	Cell(0, 0),
	Cell(0, 0),
	Cell(0, 0),
	Cell(0, 0),
	Cell(0, -1),
	Cell(0, 0),
	Cell(0, -1),
	Cell(0, -1),
	Cell(-1, -1),
	Cell(-1, -1),
	Cell(-1, 0),
	Cell(-1, 0),
	Cell(0, 0),
	Cell(0, 0),
	Cell(0, -1),
	Cell(0, -1),
	Cell(0, 0),
	Cell(0, 0)
};

// FUNCTION: GAMEMD 0x0057ACF0
bool MapClass::Place_Shore(CellClass * cellptr, int pass, int region_id, bool flat_height)
{
	int random = Pick_Random_UInt(0, 5);

	int mask;
	if (pass == 2) {
		mask = Get_Water_Mask(cellptr, 1);
	} else {
		mask = Get_Water_Mask(cellptr, 0);
	}
	if (mask == 0) {
		return(true);
	}

	int index;
	int count;
	CellClass * adj1;
	CellClass * adj2;
	bool side_1_is_land;
	bool side_2_is_water;

	if (pass == 2) {

		if ((mask & (MG_FACINGF_N | MG_FACINGF_W)) == (MG_FACINGF_N | MG_FACINGF_W)) {
			if ((mask & (MG_FACINGF_NE | MG_FACINGF_SW)) == (MG_FACINGF_NE | MG_FACINGF_SW)) {
				index = (random & 1) + 23;
			} else {
				if ((mask & MG_FACINGF_NE) != 0) {
				index = 21;
			} else {
				index = 30;
			}
			}
		} else if ((mask & (MG_FACINGF_N | MG_FACINGF_E)) == (MG_FACINGF_N | MG_FACINGF_E)) {
			if ((mask & (MG_FACINGF_NW | MG_FACINGF_SE)) == (MG_FACINGF_NW | MG_FACINGF_SE)) {
				index = (random & 1) + 15;
			} else {
				if ((mask & MG_FACINGF_SE) != 0) {
				index = 14;
			} else {
				index = 22;
			}
			}
		} else if ((mask & (MG_FACINGF_S | MG_FACINGF_E)) == (MG_FACINGF_S | MG_FACINGF_E)) {
			if ((mask & (MG_FACINGF_NE | MG_FACINGF_SW)) == (MG_FACINGF_NE | MG_FACINGF_SW)) {
				index = (random & 1) + 7;
			} else {
				if ((mask & MG_FACINGF_NE) != 0) {
				index = 13;
			} else {
				index = 6;
			}
			}
		} else {
			if ((mask & (MG_FACINGF_W | MG_FACINGF_S)) != (MG_FACINGF_W | MG_FACINGF_S)) {
				return(true);
			}
			if ((mask & (MG_FACINGF_NW | MG_FACINGF_SE)) == (MG_FACINGF_NW | MG_FACINGF_SE)) {
				index = (random & 1) + 31;
			} else {
				if ((mask & MG_FACINGF_SE) != 0) {
				index = 5;
			} else {
				index = 29;
			}
			}
		}

	} else {
		index = -1;
	if ((mask & MG_FACINGF_E) != 0) {
		count = 1;
		adj1 = &cellptr->Adjacent_Cell(FACING_S);
		adj2 = &adj1->Adjacent_Cell(FACING_E);
		side_1_is_land = adj1->Is_Tile_Water() == false;
		side_2_is_water = adj2->Is_Tile_Water();
		while (side_1_is_land && side_2_is_water) {
			count++;
			adj1 = &adj1->Adjacent_Cell(FACING_S);
			adj2 = &adj2->Adjacent_Cell(FACING_S);
			side_1_is_land = adj1->Is_Tile_Water() == false;
			side_2_is_water = adj2->Is_Tile_Water();
		}
		if ((count & 1) != 0 && (mask & MG_FACINGF_N) == 0) {
			index = 12;
		} else if ((mask & MG_FACINGF_SE) == 0 || (mask & (MG_FACINGF_S | MG_FACINGF_SW)) != 0) {
			index = 12;
		} else {
			index = abs(random % 3) + 9;
		}
	} else if ((mask & MG_FACINGF_W) != 0) {
		count = 1;
		adj1 = &cellptr->Adjacent_Cell(FACING_S);
		adj2 = &adj1->Adjacent_Cell(FACING_W);
		side_1_is_land = adj1->Is_Tile_Water() == false;
		side_2_is_water = adj2->Is_Tile_Water();
		while (side_1_is_land && side_2_is_water) {
			count++;
			adj1 = &adj1->Adjacent_Cell(FACING_S);
			adj2 = &adj2->Adjacent_Cell(FACING_S);
			side_1_is_land = adj1->Is_Tile_Water() == false;
			side_2_is_water = adj2->Is_Tile_Water();
		}
		if ((count & 1) != 0 && (mask & MG_FACINGF_N) == 0) {
			index = 28;
		} else if ((mask & MG_FACINGF_SW) == 0 || (mask & (MG_FACINGF_SE | MG_FACINGF_S)) != 0) {
			index = 28;
		} else {
			index = random % 3 + 25;
		}
	} else if ((mask & MG_FACINGF_S) != 0) {
		count = 1;
		adj1 = &cellptr->Adjacent_Cell(FACING_E);
		adj2 = &adj1->Adjacent_Cell(FACING_S);
		side_1_is_land = adj1->Is_Tile_Water() == false;
		side_2_is_water = adj2->Is_Tile_Water();
		while (side_1_is_land && side_2_is_water) {
			count++;
			adj1 = &adj1->Adjacent_Cell(FACING_E);
			adj2 = &adj2->Adjacent_Cell(FACING_E);
			side_1_is_land = adj1->Is_Tile_Water() == false;
			side_2_is_water = adj2->Is_Tile_Water();
		}
		if ((count & 1) != 0) {
			index = 4;
		} else if ((mask & MG_FACINGF_SE) == 0 || (mask & (MG_FACINGF_NE | MG_FACINGF_E)) != 0) {
			index = 4;
		} else {
			index = random % 3 + 1;
		}
	} else if ((mask & MG_FACINGF_N) != 0) {
		count = 1;
		adj1 = &cellptr->Adjacent_Cell(FACING_E);
		adj2 = &adj1->Adjacent_Cell(FACING_N);
		side_1_is_land = adj1->Is_Tile_Water() == false;
		side_2_is_water = adj2->Is_Tile_Water();
		while (side_1_is_land && side_2_is_water) {
			count++;
			adj1 = &adj1->Adjacent_Cell(FACING_E);
			adj2 = &adj2->Adjacent_Cell(FACING_E);
			side_1_is_land = adj1->Is_Tile_Water() == false;
			side_2_is_water = adj2->Is_Tile_Water();
		}
		if ((count & 1) != 0) {
			index = 20;
		} else if ((mask & MG_FACINGF_NE) == 0 || (mask & (MG_FACINGF_E | MG_FACINGF_SE)) != 0) {
			index = 20;
		} else {
			index = random % 3 + 17;
		}
	}

	if (index == -1) {

		if ((mask & MG_FACINGF_NE) != 0) {
			index = (random & 1) + 35;
		} else if ((mask & MG_FACINGF_SE) != 0) {
			index = (random & 1) + 33;
		} else if ((mask & MG_FACINGF_SW) != 0) {
			index = (random & 1) + 39;
		} else {
			if ((mask & MG_FACINGF_NW) == 0) {
				return(true);
			}
			index = (random & 1) + 37;
		}
	}
	}

	if (index > 0) {

		Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::ShorePieces + index - 1];

		Cell cellid = cellptr->Fetch_CellID();
		Cell cursor = Map.Set_Cursor_Pos(cellid + ShorePieceOffsets[index - 1]);

		bool result = true;
		if (pass == 1) {
			Pick_Random_Tile_Variant(ISOTILE_CLEAR, ISOTILE_CLEAR, cellptr->Height, region_id, result, flat_height);
		} else {
			if (pass != 2) {
				return(true);
			}
			Pick_Random_Tile_Variant(IsometricTileTypeClass::ShorePieces, IsometricTileTypeClass::ShorePieces + SHORE_PIECES_COUNT - 1, cellptr->Height, region_id, result, flat_height);
		}

		if (!result) {
			return(false);
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x0057B210
int MapClass::Get_Water_Mask(CellClass * cellptr, int control)
{
	int mask = 0;
	Cell cell = cellptr->Fetch_CellID();

	IsometricTileType water_start = IsometricTileType(IsometricTileTypeClass::WaterSet);
	IsometricTileType water_end = IsometricTileType(water_start + WATER_COUNT);

	bool is_water = cellptr->Is_Tile_Water();
	int x = cell.X;
	int y = cell.Y;

	if (!My_In_Radar(cell)) {
		return(mask);
	}

	if (control == 0) {
		if (!cellptr->CellClass::Is_Tile_Clear()) {
			return(mask);
		}
	} else if (control == 1) {
		if (cellptr->ITType >= water_start && cellptr->ITType < water_end) {
			return(mask);
		}
	}

	MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(cellptr->Fetch_CellID());
	if (!data.InFillReach) {
		return(mask);
	}
	if (data.WaterMask >= 0) {
		return(data.WaterMask);
	}

	CellClass ** cptr = &Array[x + y * MAP_CELL_H - MAP_CELL_W - 1];

	CellClass * tptr = cptr[0];
	if (tptr && tptr->Is_Tile_Water() || cptr[0] == NULL && is_water) {
		mask |= MG_FACINGF_NW;
	}
	cptr += 1;
	tptr = cptr[0];
	if (tptr && tptr->Is_Tile_Water() || cptr[0] == NULL && is_water) {
		mask |= MG_FACINGF_N;
	}
	cptr += 1;
	tptr = cptr[0];
	if (tptr && tptr->Is_Tile_Water() || cptr[0] == NULL && is_water) {
		mask |= MG_FACINGF_NE;
	}
	cptr += MAP_CELL_W - 2;
	tptr = cptr[0];
	if (tptr && tptr->Is_Tile_Water() || cptr[0] == NULL && is_water) {
		mask |= MG_FACINGF_W;
	}
	cptr += 2;
	tptr = cptr[0];
	if (tptr && tptr->Is_Tile_Water() || cptr[0] == NULL && is_water) {
		mask |= MG_FACINGF_E;
	}
	cptr += MAP_CELL_W - 2;
	tptr = cptr[0];
	if (tptr && tptr->Is_Tile_Water() || cptr[0] == NULL && is_water) {
		mask |= MG_FACINGF_SW;
	}
	cptr += 1;
	tptr = cptr[0];
	if (tptr && tptr->Is_Tile_Water() || cptr[0] == NULL && is_water) {
		mask |= MG_FACINGF_S;
	}
	cptr += 1;
	tptr = cptr[0];
	if (tptr && tptr->Is_Tile_Water() || cptr[0] == NULL && is_water) {
		mask |= MG_FACINGF_SE;
	}
	return(mask);
}

// FUNCTION: GAMEMD 0x0057B440
bool MapClass::Pick_Random_Tile_Variant(IsometricTileType tile, int max_tile, int base_height, int seed, bool & success, bool flat_height)
{
	if (Map.PendingObject->RTTI == RTTI_ISOTILETYPE) {
		if (flat_height) {
			seed = 0;
		}
		IsometricTileTypeClass * ttype = (IsometricTileTypeClass *)Map.PendingObject;
		IsoTileSet const * image = (IsoTileSet const *)ttype->Get_Image_Data();
		if (image != NULL) {
			for (int row = 0; row < ttype->Height; row++) {
				for (int col = 0; col < ttype->Width; col++) {
					Cell cell;
					cell = Map.ZoneCell + Cell(col, row);
					if (!Map.In_Radar(cell)) {
						continue;
					}
					CellClass * cellptr = &Map[cell];
					int subtile = col + ttype->Width * row;
					IsoTileRecord const * record = image->Fetch_Record_Pointer_Unsafe(subtile);
					if (record == NULL) {
						continue;
					}
					int id = RandomMapGen.Get_Cell_Data_Region(cell);
					if (flat_height) {
						id = 0;
					}
					int existing;
					int pending;
					bool place = true;
					if (id > 0 && id != seed && seed != -1) {
						existing = cellptr->ITType - IsometricTileTypeClass::ShorePieces;
						pending = ttype->HeapID - IsometricTileTypeClass::ShorePieces;
						if (!cellptr->Is_Tile_Clear()) {
							if (existing < 0 || pending < 0 || existing > 41 || pending > 41
								|| ShorePieceGroups[existing] != ShorePieceGroups[pending]) {
								success = false;
								return(false);
							}
							return(true);
						}
						RandomMapGen.Set_Cell_Data_Region(cell, seed);
					} else if (id == seed) {
						existing = cellptr->ITType - IsometricTileTypeClass::ShorePieces;
						pending = ttype->HeapID - IsometricTileTypeClass::ShorePieces;
						if (existing >= 0 && pending >= 0 && existing <= 41 && pending <= 41) {
							int diff = abs(ShorePieceFacings[existing] - ShorePieceFacings[pending]);
							if (diff >= 3 && diff <= 5) {
								success = false;
								return(false);
							}
						}
					} else {
						place = cellptr->Is_Tile_Clear();
						if (place) {
							RandomMapGen.Set_Cell_Data_Region(cell, seed);
						} else if (seed != -1) {
							success = false;
							return(false);
						}
					}
					if (place) {
						if (cellptr->Is_Tile_Clear()
							|| (cellptr->ITType >= tile && cellptr->ITType <= max_tile)) {
							cellptr->ITType = ttype->HeapID;
							cellptr->SubTile = subtile;
							cellptr->Height = base_height + record->Height;
							continue;
						}
						if (cellptr->Is_Tile_Shore() && MapClass::Is_Tile_Cliff(ttype->HeapID, subtile)
							|| (ttype->HeapID >= IsometricTileTypeClass::ShorePieces
								&& ttype->HeapID < IsometricTileTypeClass::ShorePieces + SHORE_PIECES_COUNT
								&& cellptr->Is_Tile_Cliff())) {
							success = false;
						}
						return(false);
					}
				}
			}
			return(true);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0057B790
void MapClass::Area_Reduce_Tiberium(Cell const & cell)
{
	for (int x = -5; x <= 5; x++) {
		for (int y = -5; y <= 5; y++) {
			Cell c1 = Cell(cell + Cell(x,y));
			Cell c2 = (cell - c1);
			if (c2.Length() <= 5) {
				CellClass * cellptr = &Map[cell];
				if (cellptr != NULL) {
					cellptr->Reduce_Tiberium(1);
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0057B870
int MapClass::Get_Low_Bridge_EW_Neighbor_Mask(Cell const & cell)
{
	OverlayType o1 = Map[cell + Cell(-1, 0)].Overlay;
	OverlayType o2 = Map[cell + Cell(1, 0)].Overlay;

	int index = 0;
	switch (o2) {
		case OVERLAY_LOWBRIDGE_05:
		case OVERLAY_LOWBRIDGE_07:
		case OVERLAY_LOWBRIDGE_09:
		case OVERLAY_LOWBRIDGE_20:
			index |= 1;
			break;
		case OVERLAY_LOWBRIDGE_08:
		case OVERLAY_LOWBRIDGE_27:
			index |= 2;
			break;
		default:
			break;
	}

	switch (o1) {
		case OVERLAY_LOWBRIDGE_06:
		case OVERLAY_LOWBRIDGE_07:
		case OVERLAY_LOWBRIDGE_08:
		case OVERLAY_LOWBRIDGE_22:
			index |= 4;
			break;
		case OVERLAY_LOWBRIDGE_09:
		case OVERLAY_LOWBRIDGE_27:
			index |= 8;
			break;
		default:
			break;
	}

	return(index);
}

// FUNCTION: GAMEMD 0x0057B990
int MapClass::Get_Low_Bridge_NS_Neighbor_Mask(Cell const & cell)
{
	OverlayType o1 = Map[cell + Cell(0, -1)].Overlay;
	OverlayType o2 = Map[cell + Cell(0, 1)].Overlay;

	int index = 0;
	switch (o1) {
		case OVERLAY_LOWBRIDGE_14:
		case OVERLAY_LOWBRIDGE_16:
		case OVERLAY_LOWBRIDGE_18:
		case OVERLAY_LOWBRIDGE_24:
			index |= 1;
			break;
		case OVERLAY_LOWBRIDGE_17:
		case OVERLAY_LOWBRIDGE_28:
			index |= 2;
			break;
		default:
			break;
	}

	switch (o2) {
		case OVERLAY_LOWBRIDGE_15:
		case OVERLAY_LOWBRIDGE_16:
		case OVERLAY_LOWBRIDGE_17:
		case OVERLAY_LOWBRIDGE_26:
			index |= 4;
			break;
		case OVERLAY_LOWBRIDGE_18:
		case OVERLAY_LOWBRIDGE_28:
			index |= 8;
			break;
		default:
			break;
	}

	return(index);
}

// FUNCTION: GAMEMD 0x0057BAA0
bool MapClass::Damage_Low_Bridge(Cell const & cell)
{
	OverlayType otype = Map[cell].Overlay;
	if (otype >= OVERLAY_LOWBRIDGE_01 && otype <= OVERLAY_LOWBRIDGE_09 || otype >= OVERLAY_LOWBRIDGE_19 && otype <= OVERLAY_LOWBRIDGE_22 || otype == OVERLAY_LOWBRIDGE_27) {
		if (!Is_Low_Bridge(cell + Cell(0, -1))) {
			return(Damage_Low_Bridge_EW(cell + Cell(0, 1)));
		} else {
			if (!Is_Low_Bridge(cell + Cell(0, -2))) {
				return(Damage_Low_Bridge_EW(cell));
			} else {
				return(Damage_Low_Bridge_EW(cell - Cell(0, 1)));
			}
		}
	} else if (otype >= OVERLAY_LOWBRIDGE_10 && otype <= OVERLAY_LOWBRIDGE_18 || otype >= OVERLAY_LOWBRIDGE_23 && otype <= OVERLAY_LOWBRIDGE_26 || otype == OVERLAY_LOWBRIDGE_28) {
		if (!Is_Low_Bridge(cell + Cell(-1, 0))) {
			return(Damage_Low_Bridge_NS(cell + Cell(1, 0)));
		} else {
			if (!Is_Low_Bridge(cell + Cell(-2, 0))) {
				return(Damage_Low_Bridge_NS(cell));
			} else {
				return(Damage_Low_Bridge_NS(cell - Cell(1, 0)));
			}
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0057BCF0
bool MapClass::Damage_Low_Bridge_EW(Cell const & cell)
{
	CellClass * cellptr1 = &Map[cell];
	CellClass * cellptr2 = &Map[cell - Cell(0, 1)];
	CellClass * cellptr3 = &Map[cell + Cell(0, 1)];

	OverlayType otype = cellptr1->Overlay;
	bool kill = false;
	bool didwork = false;

	Rect draw_rect = Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect());
	Rect recalc_rect(0, 0, 0, 0);

	do {
		if (otype == OVERLAY_LOWBRIDGE_19) {
			cellptr2->Overlay = OVERLAY_LOWBRIDGE_20;
			cellptr3->Overlay = OVERLAY_LOWBRIDGE_20;
			cellptr1->Overlay = OVERLAY_LOWBRIDGE_20;
			Damage_Low_Bridge_Piece_EW(cell - Cell(1, 0));
		} else if (otype == OVERLAY_LOWBRIDGE_21) {
			cellptr2->Overlay = OVERLAY_LOWBRIDGE_22;
			cellptr3->Overlay = OVERLAY_LOWBRIDGE_22;
			cellptr1->Overlay = OVERLAY_LOWBRIDGE_22;
			Damage_Low_Bridge_Piece_EW(cell + Cell(1, 0));
		} else if (otype < OVERLAY_LOWBRIDGE_07) {
			cellptr2->Overlay = OVERLAY_LOWBRIDGE_07;
			cellptr3->Overlay = OVERLAY_LOWBRIDGE_07;
			cellptr1->Overlay = OVERLAY_LOWBRIDGE_07;
			Damage_Low_Bridge_Piece_EW(cell - Cell(1, 0));
			Damage_Low_Bridge_Piece_EW(cell + Cell(1, 0));
		} else if (otype < OVERLAY_LOWBRIDGE_10) {
			cellptr2->Overlay = OVERLAY_LOWBRIDGE_27;
			cellptr3->Overlay = OVERLAY_LOWBRIDGE_27;
			cellptr1->Overlay = OVERLAY_LOWBRIDGE_27;
			Map.Radar_Background(cellptr2->CellID);
			Map.Radar_Background(cellptr3->CellID);
			Map.Radar_Background(cellptr1->CellID);
			kill = true;
			Damage_Low_Bridge_Piece_EW(cell - Cell(1, 0));
			Damage_Low_Bridge_Piece_EW(cell + Cell(1, 0));
			Spring_Low_Bridge_Destroyed_EW(cell);
			didwork = true;
			recalc_rect = Rect(cell.X - 1, cell.Y - 1, 3, 3);
		} else {
			break;
		}

		draw_rect = Union(draw_rect, Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect())) - TacticalRect.TopLeft;
		TacticalMap->Register_Dirty_Area(draw_rect);

		cellptr1->Recalc_Attributes(-1);
		cellptr2->Recalc_Attributes(-1);
		cellptr3->Recalc_Attributes(-1);
		cellptr1->Kill_Illegal_Occupiers(kill);
		cellptr2->Kill_Illegal_Occupiers(kill);
		cellptr3->Kill_Illegal_Occupiers(kill);

		if (didwork) {
			Zone_Reset();
		}

		if (recalc_rect.Is_Valid()) {
			Recalc_Cells_In_Rect(recalc_rect);
		}
	} while (false);

	return(didwork);
}

// FUNCTION: GAMEMD 0x0057C2B0
bool MapClass::Damage_Low_Bridge_NS(Cell const & cell)
{
	CellClass * cellptr1 = &Map[cell];
	CellClass * cellptr2 = &Map[cell - Cell(1, 0)];
	CellClass * cellptr3 = &Map[cell + Cell(1, 0)];

	OverlayType otype = cellptr1->Overlay;
	bool kill = false;
	bool didwork = false;

	Rect draw_rect = Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect());
	Rect recalc_rect(0, 0, 0, 0);

	do {
		if (otype == OVERLAY_LOWBRIDGE_23) {
			cellptr2->Overlay = OVERLAY_LOWBRIDGE_24;
			cellptr3->Overlay = OVERLAY_LOWBRIDGE_24;
			cellptr1->Overlay = OVERLAY_LOWBRIDGE_24;
			Damage_Low_Bridge_Piece_NS(cell + Cell(0, 1));
		} else if (otype == OVERLAY_LOWBRIDGE_25) {
			cellptr2->Overlay = OVERLAY_LOWBRIDGE_26;
			cellptr3->Overlay = OVERLAY_LOWBRIDGE_26;
			cellptr1->Overlay = OVERLAY_LOWBRIDGE_26;
			Damage_Low_Bridge_Piece_NS(cell - Cell(0, 1));
		} else if (otype < OVERLAY_LOWBRIDGE_16) {
			cellptr2->Overlay = OVERLAY_LOWBRIDGE_16;
			cellptr3->Overlay = OVERLAY_LOWBRIDGE_16;
			cellptr1->Overlay = OVERLAY_LOWBRIDGE_16;
			Damage_Low_Bridge_Piece_NS(cell - Cell(0, 1));
			Damage_Low_Bridge_Piece_NS(cell + Cell(0, 1));
		} else if (otype < OVERLAY_LOWBRIDGE_19) {
			cellptr2->Overlay = OVERLAY_LOWBRIDGE_28;
			cellptr3->Overlay = OVERLAY_LOWBRIDGE_28;
			cellptr1->Overlay = OVERLAY_LOWBRIDGE_28;
			Map.Radar_Background(cellptr2->CellID);
			Map.Radar_Background(cellptr3->CellID);
			Map.Radar_Background(cellptr1->CellID);
			kill = true;
			Damage_Low_Bridge_Piece_NS(cell - Cell(0, 1));
			Damage_Low_Bridge_Piece_NS(cell + Cell(0, 1));
			Spring_Low_Bridge_Destroyed_NS(cell);
			didwork = true;
			recalc_rect = Rect(cell.X - 1, cell.Y - 1, 3, 3);
		} else {
			break;
		}

		draw_rect = Union(draw_rect, Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect())) - TacticalRect.TopLeft;
		TacticalMap->Register_Dirty_Area(draw_rect);

		cellptr1->Recalc_Attributes(-1);
		cellptr2->Recalc_Attributes(-1);
		cellptr3->Recalc_Attributes(-1);
		cellptr1->Kill_Illegal_Occupiers(kill);
		cellptr2->Kill_Illegal_Occupiers(kill);
		cellptr3->Kill_Illegal_Occupiers(kill);

		if (didwork) {
			Zone_Reset();
		}

		if (recalc_rect.Is_Valid()) {
			Recalc_Cells_In_Rect(recalc_rect);
		}
	} while (false);

	return(didwork);
}

#define LB2(n) ((OverlayType)(OVERLAY_LOWBRIDGE2_01 - 1 + (n)))

// FUNCTION: GAMEMD 0x0057C870
void MapClass::Spring_Low_Bridge_Destroyed_NS(Cell cell)
{
	Cell tmp = cell;
	OverlayType overlay;
	do {
		tmp = Adjacent_Cell(tmp, FACING_N);
		overlay = Map[tmp].Overlay;
	} while (overlay >= OVERLAY_LOWBRIDGE_01 && overlay <= OVERLAY_LOWBRIDGE_28);

	Cell start = Adjacent_Cell(tmp, FACING_S);

	tmp = cell;
	do {
		tmp = Adjacent_Cell(tmp, FACING_S);
		overlay = Map[tmp].Overlay;
	} while (overlay >= OVERLAY_LOWBRIDGE_01 && overlay <= OVERLAY_LOWBRIDGE_28);

	Cell end = Adjacent_Cell(tmp, FACING_N);

	Spring_Bridge_Destruction_Triggers(start, end);
}

// FUNCTION: GAMEMD 0x0057C990
void MapClass::Spring_Low_Bridge_Destroyed_EW(Cell cell)
{
	Cell tmp = cell;
	OverlayType overlay;
	do {
		tmp = Adjacent_Cell(tmp, FACING_W);
		overlay = Map[tmp].Overlay;
	} while (overlay >= OVERLAY_LOWBRIDGE_01 && overlay <= OVERLAY_LOWBRIDGE_28);

	Cell start = Adjacent_Cell(tmp, FACING_E);

	tmp = cell;
	do {
		tmp = Adjacent_Cell(tmp, FACING_E);
		overlay = Map[tmp].Overlay;
	} while (overlay >= OVERLAY_LOWBRIDGE_01 && overlay <= OVERLAY_LOWBRIDGE_28);

	Cell end = Adjacent_Cell(tmp, FACING_W);

	Spring_Bridge_Destruction_Triggers(start, end);
}

// FUNCTION: GAMEMD 0x0057CAB0
int MapClass::Get_Low_Bridge2_EW_Neighbor_Mask(Cell const & cell)
{
	OverlayType o1 = Map[cell + Cell(-1, 0)].Overlay;
	OverlayType o2 = Map[cell + Cell(1, 0)].Overlay;

	int index = 0;
	switch (o2) {
		case LB2(5):
		case LB2(7):
		case LB2(9):
		case LB2(20):
			index |= 1;
			break;
		case LB2(8):
		case LB2(27):
			index |= 2;
			break;
		default:
			break;
	}

	switch (o1) {
		case LB2(6):
		case LB2(7):
		case LB2(8):
		case LB2(22):
			index |= 4;
			break;
		case LB2(9):
		case LB2(27):
			index |= 8;
			break;
		default:
			break;
	}

	return(index);
}

// FUNCTION: GAMEMD 0x0057CBE0
int MapClass::Get_Low_Bridge2_NS_Neighbor_Mask(Cell const & cell)
{
	OverlayType o1 = Map[cell + Cell(0, -1)].Overlay;
	OverlayType o2 = Map[cell + Cell(0, 1)].Overlay;

	int index = 0;
	switch (o1) {
		case LB2(14):
		case LB2(16):
		case LB2(18):
		case LB2(24):
			index |= 1;
			break;
		case LB2(17):
		case LB2(28):
			index |= 2;
			break;
		default:
			break;
	}

	switch (o2) {
		case LB2(15):
		case LB2(16):
		case LB2(17):
		case LB2(26):
			index |= 4;
			break;
		case LB2(18):
		case LB2(28):
			index |= 8;
			break;
		default:
			break;
	}

	return(index);
}

// FUNCTION: GAMEMD 0x0057CCF0
bool MapClass::Damage_Low_Bridge2(Cell const & cell)
{
	OverlayType otype = Map[cell].Overlay;
	if (otype >= LB2(1) && otype <= LB2(9) || otype >= LB2(19) && otype <= LB2(22) || otype == LB2(27)) {
		if (!Is_Low_Bridge2(cell + Cell(0, -1))) {
			return(Damage_Low_Bridge2_EW(cell + Cell(0, 1)));
		} else {
			if (!Is_Low_Bridge2(cell + Cell(0, -2))) {
				return(Damage_Low_Bridge2_EW(cell));
			} else {
				return(Damage_Low_Bridge2_EW(cell - Cell(0, 1)));
			}
		}
	} else if (otype >= LB2(10) && otype <= LB2(18) || otype >= LB2(23) && otype <= LB2(26) || otype == LB2(28)) {
		if (!Is_Low_Bridge2(cell + Cell(-1, 0))) {
			return(Damage_Low_Bridge2_NS(cell + Cell(1, 0)));
		} else {
			if (!Is_Low_Bridge2(cell + Cell(-2, 0))) {
				return(Damage_Low_Bridge2_NS(cell));
			} else {
				return(Damage_Low_Bridge2_NS(cell - Cell(1, 0)));
			}
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0057CF60
bool MapClass::Damage_Low_Bridge2_EW(Cell const & cell)
{
	CellClass * cellptr1 = &Map[cell];
	CellClass * cellptr2 = &Map[cell - Cell(0, 1)];
	CellClass * cellptr3 = &Map[cell + Cell(0, 1)];

	OverlayType otype = cellptr1->Overlay;
	bool kill = false;
	bool didwork = false;

	Rect draw_rect = Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect());
	Rect recalc_rect(0, 0, 0, 0);

	do {
		if (otype == OVERLAY_LOWBRIDGE2_19) {
			cellptr2->Overlay = LB2(20);
			cellptr3->Overlay = LB2(20);
			cellptr1->Overlay = LB2(20);
			Damage_Low_Bridge2_Piece_EW(cell - Cell(1, 0));
		} else if (otype == OVERLAY_LOWBRIDGE2_21) {
			cellptr2->Overlay = LB2(22);
			cellptr3->Overlay = LB2(22);
			cellptr1->Overlay = LB2(22);
			Damage_Low_Bridge2_Piece_EW(cell + Cell(1, 0));
		} else if (otype < LB2(7)) {
			cellptr2->Overlay = LB2(7);
			cellptr3->Overlay = LB2(7);
			cellptr1->Overlay = LB2(7);
			Damage_Low_Bridge2_Piece_EW(cell - Cell(1, 0));
			Damage_Low_Bridge2_Piece_EW(cell + Cell(1, 0));
		} else if (otype < OVERLAY_LOWBRIDGE2_10) {
			cellptr2->Overlay = LB2(27);
			cellptr3->Overlay = LB2(27);
			cellptr1->Overlay = LB2(27);
			Map.Radar_Background(cellptr2->CellID);
			Map.Radar_Background(cellptr3->CellID);
			Map.Radar_Background(cellptr1->CellID);
			kill = true;
			Damage_Low_Bridge2_Piece_EW(cell - Cell(1, 0));
			Damage_Low_Bridge2_Piece_EW(cell + Cell(1, 0));
			Spring_Low_Bridge2_Destroyed_EW(cell);
			didwork = true;
			recalc_rect = Rect(cell.X - 1, cell.Y - 1, 3, 3);
		} else {
			break;
		}

		draw_rect = Union(draw_rect, Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect())) - TacticalRect.TopLeft;
		TacticalMap->Register_Dirty_Area(draw_rect);

		cellptr1->Recalc_Attributes(-1);
		cellptr2->Recalc_Attributes(-1);
		cellptr3->Recalc_Attributes(-1);
		cellptr1->Kill_Illegal_Occupiers(kill);
		cellptr2->Kill_Illegal_Occupiers(kill);
		cellptr3->Kill_Illegal_Occupiers(kill);

		if (didwork) {
			Zone_Reset();
		}

		if (recalc_rect.Is_Valid()) {
			Recalc_Cells_In_Rect(recalc_rect);
		}
	} while (false);

	return(didwork);
}

// FUNCTION: GAMEMD 0x0057D530
bool MapClass::Damage_Low_Bridge2_NS(Cell const & cell)
{
	CellClass * cellptr1 = &Map[cell];
	CellClass * cellptr2 = &Map[cell - Cell(1, 0)];
	CellClass * cellptr3 = &Map[cell + Cell(1, 0)];

	OverlayType otype = cellptr1->Overlay;
	bool collapsed = false;

	Rect draw_rect = Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect());
	Rect recalc_rect(0, 0, 0, 0);

	do {
		if (otype == OVERLAY_LOWBRIDGE2_23) {
			OverlayType const replacement = LB2(24);
			cellptr2->Overlay = replacement;
			cellptr3->Overlay = replacement;
			cellptr1->Overlay = replacement;
			Damage_Low_Bridge2_Piece_NS(cell + Cell(0, 1));
		} else if (otype == OVERLAY_LOWBRIDGE2_25) {
			OverlayType const replacement = LB2(26);
			cellptr2->Overlay = replacement;
			cellptr3->Overlay = replacement;
			cellptr1->Overlay = replacement;
			Damage_Low_Bridge2_Piece_NS(cell - Cell(0, 1));
		} else if (otype < LB2(16)) {
			OverlayType const replacement = LB2(16);
			cellptr2->Overlay = replacement;
			cellptr3->Overlay = replacement;
			cellptr1->Overlay = replacement;
			Damage_Low_Bridge2_Piece_NS(cell - Cell(0, 1));
			Damage_Low_Bridge2_Piece_NS(cell + Cell(0, 1));
		} else if (otype < OVERLAY_LOWBRIDGE2_19) {
			OverlayType const replacement = LB2(28);
			cellptr2->Overlay = replacement;
			cellptr3->Overlay = replacement;
			cellptr1->Overlay = replacement;
			Map.Radar_Background(cellptr2->CellID);
			Map.Radar_Background(cellptr3->CellID);
			Map.Radar_Background(cellptr1->CellID);
			Damage_Low_Bridge2_Piece_NS(cell - Cell(0, 1));
			Damage_Low_Bridge2_Piece_NS(cell + Cell(0, 1));
			Spring_Low_Bridge2_Destroyed_NS(cell);
			collapsed = true;
			recalc_rect = Rect(cell.X - 1, cell.Y - 1, 3, 3);
		} else {
			break;
		}

		draw_rect = Union(draw_rect, Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect())) - TacticalRect.TopLeft;
		TacticalMap->Register_Dirty_Area(draw_rect);

		cellptr1->Recalc_Attributes(-1);
		cellptr2->Recalc_Attributes(-1);
		cellptr3->Recalc_Attributes(-1);
		cellptr1->Kill_Illegal_Occupiers(true);
		cellptr2->Kill_Illegal_Occupiers(true);
		cellptr3->Kill_Illegal_Occupiers(true);

		if (collapsed) {
			Zone_Reset();
		}

		if (recalc_rect.Is_Valid()) {
			Recalc_Cells_In_Rect(recalc_rect);
		}
	} while (false);

	return(collapsed);
}

// FUNCTION: GAMEMD 0x0057DAF0
void MapClass::Spring_Low_Bridge2_Destroyed_NS(Cell cell)
{
	Cell tmp = cell;
	OverlayType overlay;
	do {
		tmp = Adjacent_Cell(tmp, FACING_N);
		overlay = Map[tmp].Overlay;
	} while (overlay >= LB2(1) && overlay <= LB2(28));

	Cell start = Adjacent_Cell(tmp, FACING_S);

	tmp = cell;
	do {
		tmp = Adjacent_Cell(tmp, FACING_S);
		overlay = Map[tmp].Overlay;
	} while (overlay >= LB2(1) && overlay <= LB2(28));

	Cell end = Adjacent_Cell(tmp, FACING_N);

	Spring_Bridge_Destruction_Triggers(start, end);
}

// FUNCTION: GAMEMD 0x0057DC20
void MapClass::Spring_Low_Bridge2_Destroyed_EW(Cell cell)
{
	Cell tmp = cell;
	OverlayType overlay;
	do {
		tmp = Adjacent_Cell(tmp, FACING_W);
		overlay = Map[tmp].Overlay;
	} while (overlay >= LB2(1) && overlay <= LB2(28));

	Cell start = Adjacent_Cell(tmp, FACING_E);

	tmp = cell;
	do {
		tmp = Adjacent_Cell(tmp, FACING_E);
		overlay = Map[tmp].Overlay;
	} while (overlay >= LB2(1) && overlay <= LB2(28));

	Cell end = Adjacent_Cell(tmp, FACING_W);

	Spring_Bridge_Destruction_Triggers(start, end);
}

// FUNCTION: GAMEMD 0x0057DD50
void MapClass::Damage_Low_Bridge_Piece_EW(Cell const & cell)
{
	if (!Is_Low_Bridge(cell)) {
		return;
	}

	CellClass * cellptr1 = &Map[cell];
	CellClass * cellptr2 = &Map[cell - Cell(0, 1)];
	CellClass * cellptr3 = &Map[cell + Cell(0, 1)];

	bool kill = false;
	Rect draw_rect = Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect());

	OverlayType lookup[16] = {
		OVERLAY_NONE,
		OVERLAY_LOWBRIDGE_06,
		OVERLAY_LOWBRIDGE_09,
		OVERLAY_NONE,
		OVERLAY_LOWBRIDGE_05,
		OVERLAY_LOWBRIDGE_07,
		OVERLAY_LOWBRIDGE_09,
		OVERLAY_NONE,
		OVERLAY_LOWBRIDGE_08,
		OVERLAY_LOWBRIDGE_08,
		OVERLAY_LOWBRIDGE_27,
		OVERLAY_NONE,
		OVERLAY_NONE,
		OVERLAY_NONE,
		OVERLAY_NONE,
		OVERLAY_NONE
	};

	int mask = Get_Low_Bridge_EW_Neighbor_Mask(cell);
	OverlayType current = Map[cell].Overlay;

	if (mask > 0) {
		OverlayType newoverlay;

		if (current >= OVERLAY_LOWBRIDGE_19) {
			if (current == OVERLAY_LOWBRIDGE_19) {
				newoverlay = OVERLAY_LOWBRIDGE_20;
			} else if (current == OVERLAY_LOWBRIDGE_21) {
				newoverlay = OVERLAY_LOWBRIDGE_22;
			} else {
				return;
			}
		} else {
			newoverlay = lookup[mask];
			if (current == newoverlay) {
				return;
			}
		}

		cellptr3->Overlay = cellptr2->Overlay = cellptr1->Overlay = newoverlay;

		draw_rect = Union(draw_rect, Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect())) - TacticalRect.TopLeft;
		TacticalMap->Register_Dirty_Area(draw_rect, false);

		if (newoverlay == OVERLAY_LOWBRIDGE_27) {
			kill = true;
			Map.Radar_Background(cell);
			Map.Radar_Background(cell + Cell(0, 1));
			Map.Radar_Background(cell - Cell(0, 1));
		}

		cellptr1->Recalc_Attributes(-1);
		cellptr2->Recalc_Attributes(-1);
		cellptr3->Recalc_Attributes(-1);
		cellptr1->Kill_Illegal_Occupiers(kill);
		cellptr2->Kill_Illegal_Occupiers(kill);
		cellptr3->Kill_Illegal_Occupiers(kill);
	}
}

// FUNCTION: GAMEMD 0x0057E2A0
void MapClass::Damage_Low_Bridge_Piece_NS(Cell const & cell)
{
	if (!Is_Low_Bridge(cell)) {
		return;
	}

	CellClass * cellptr1 = &Map[cell];
	CellClass * cellptr2 = &Map[cell - Cell(1, 0)];
	CellClass * cellptr3 = &Map[cell + Cell(1, 0)];

	bool kill = false;
	Rect draw_rect = Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect());

	OverlayType lookup[16] = {
		OVERLAY_NONE,
		OVERLAY_LOWBRIDGE_15,
		OVERLAY_LOWBRIDGE_18,
		OVERLAY_NONE,
		OVERLAY_LOWBRIDGE_14,
		OVERLAY_LOWBRIDGE_16,
		OVERLAY_LOWBRIDGE_18,
		OVERLAY_NONE,
		OVERLAY_LOWBRIDGE_17,
		OVERLAY_LOWBRIDGE_17,
		OVERLAY_LOWBRIDGE_28,
		OVERLAY_NONE,
		OVERLAY_NONE,
		OVERLAY_NONE,
		OVERLAY_NONE,
		OVERLAY_NONE
	};

	int mask = Get_Low_Bridge_NS_Neighbor_Mask(cell);
	OverlayType current = cellptr1->Overlay;

	if (mask > 0) {
		OverlayType newoverlay;

		if (current >= OVERLAY_LOWBRIDGE_23) {
			if (current == OVERLAY_LOWBRIDGE_23) {
				newoverlay = OVERLAY_LOWBRIDGE_24;
			} else if (current == OVERLAY_LOWBRIDGE_25) {
				newoverlay = OVERLAY_LOWBRIDGE_26;
			} else {
				return;
			}
		} else {
			newoverlay = lookup[mask];
			if (newoverlay == current) {
				return;
			}
		}

		cellptr3->Overlay = cellptr2->Overlay = cellptr1->Overlay = newoverlay;

		draw_rect = Union(draw_rect, Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect())) - TacticalRect.TopLeft;
		TacticalMap->Register_Dirty_Area(draw_rect, false);

		if (newoverlay == OVERLAY_LOWBRIDGE_28) {
			kill = true;
			Map.Radar_Background(cell);
			Map.Radar_Background(cell + Cell(1, 0));
			Map.Radar_Background(cell - Cell(1, 0));
		}

		cellptr1->Recalc_Attributes(-1);
		cellptr2->Recalc_Attributes(-1);
		cellptr3->Recalc_Attributes(-1);
		cellptr1->Kill_Illegal_Occupiers(kill);
		cellptr2->Kill_Illegal_Occupiers(kill);
		cellptr3->Kill_Illegal_Occupiers(kill);
	}
}

// FUNCTION: GAMEMD 0x0057E7A0
void MapClass::Damage_Low_Bridge2_Piece_EW(Cell const & cell)
{
	if (!Is_Low_Bridge2(cell)) {
		return;
	}

	CellClass * cellptr1 = &Map[cell];
	CellClass * cellptr2 = &Map[cell - Cell(0, 1)];
	CellClass * cellptr3 = &Map[cell + Cell(0, 1)];

	bool kill = false;
	Rect draw_rect = Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect());

	OverlayType lookup[16] = {
		OVERLAY_NONE,
		LB2(6),
		LB2(9),
		OVERLAY_NONE,
		LB2(5),
		LB2(7),
		LB2(9),
		OVERLAY_NONE,
		LB2(8),
		LB2(8),
		LB2(27),
		OVERLAY_NONE,
		OVERLAY_NONE,
		OVERLAY_NONE,
		OVERLAY_NONE,
		OVERLAY_NONE
	};

	int mask = Get_Low_Bridge2_EW_Neighbor_Mask(cell);
	OverlayType current = Map[cell].Overlay;

	if (mask > 0) {
		OverlayType newoverlay;

		if (current >= LB2(19)) {
			if (current == LB2(19)) {
				newoverlay = LB2(20);
			} else if (current == LB2(21)) {
				newoverlay = LB2(22);
			} else {
				return;
			}
		} else {
			newoverlay = lookup[mask];
			if (current == newoverlay) {
				return;
			}
		}

		cellptr3->Overlay = cellptr2->Overlay = cellptr1->Overlay = newoverlay;

		draw_rect = Union(draw_rect, Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect())) - TacticalRect.TopLeft;
		TacticalMap->Register_Dirty_Area(draw_rect, false);

		if (newoverlay == LB2(27)) {
			kill = true;
			Map.Radar_Background(cell);
			Map.Radar_Background(cell + Cell(0, 1));
			Map.Radar_Background(cell - Cell(0, 1));
		}

		cellptr1->Recalc_Attributes(-1);
		cellptr2->Recalc_Attributes(-1);
		cellptr3->Recalc_Attributes(-1);
		cellptr1->Kill_Illegal_Occupiers(kill);
		cellptr2->Kill_Illegal_Occupiers(kill);
		cellptr3->Kill_Illegal_Occupiers(kill);
	}
}

// FUNCTION: GAMEMD 0x0057ED00
void MapClass::Damage_Low_Bridge2_Piece_NS(Cell const & cell)
{
	if (!Is_Low_Bridge2(cell)) {
		return;
	}

	CellClass * cellptr1 = &Map[cell];
	CellClass * cellptr2 = &Map[cell - Cell(1, 0)];
	CellClass * cellptr3 = &Map[cell + Cell(1, 0)];

	bool kill = false;
	Rect draw_rect = Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect());

	OverlayType lookup[16] = {
		OVERLAY_NONE,
		LB2(15),
		LB2(18),
		OVERLAY_NONE,
		LB2(14),
		LB2(16),
		LB2(18),
		OVERLAY_NONE,
		LB2(17),
		LB2(17),
		LB2(28),
		OVERLAY_NONE,
		OVERLAY_NONE,
		OVERLAY_NONE,
		OVERLAY_NONE,
		OVERLAY_NONE
	};

	int mask = Get_Low_Bridge2_NS_Neighbor_Mask(cell);
	OverlayType current = cellptr1->Overlay;

	if (mask > 0) {
		OverlayType newoverlay;

		if (current >= LB2(23)) {
			if (current == LB2(23)) {
				newoverlay = LB2(24);
			} else if (current == LB2(25)) {
				newoverlay = LB2(26);
			} else {
				return;
			}
		} else {
			newoverlay = lookup[mask];
			if (newoverlay == current) {
				return;
			}
		}

		cellptr3->Overlay = cellptr2->Overlay = cellptr1->Overlay = newoverlay;

		draw_rect = Union(draw_rect, Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect())) - TacticalRect.TopLeft;
		TacticalMap->Register_Dirty_Area(draw_rect, false);

		if (newoverlay == LB2(28)) {
			kill = true;
			Map.Radar_Background(cell);
			Map.Radar_Background(cell + Cell(1, 0));
			Map.Radar_Background(cell - Cell(1, 0));
		}

		cellptr1->Recalc_Attributes(-1);
		cellptr2->Recalc_Attributes(-1);
		cellptr3->Recalc_Attributes(-1);
		cellptr1->Kill_Illegal_Occupiers(kill);
		cellptr2->Kill_Illegal_Occupiers(kill);
		cellptr3->Kill_Illegal_Occupiers(kill);
	}
}

// FUNCTION: GAMEMD 0x0057F200
void MapClass::Repair_Low_Bridge_Span(Cell const & cell)
{
	OverlayType overlay = Map[cell].Overlay;

	if (overlay >= OVERLAY_LOWBRIDGE_01 && overlay <= OVERLAY_LOWBRIDGE_09 || overlay >= OVERLAY_LOWBRIDGE_19 && overlay <= OVERLAY_LOWBRIDGE_22 || overlay == OVERLAY_LOWBRIDGE_27) {
		if (!Is_Low_Bridge(cell - Cell(0, 1))) {
			Repair_Low_Bridge_EW(cell + Cell(0, 1));
		} else {
			if (!Is_Low_Bridge(cell - Cell(0, 2))) {
				Repair_Low_Bridge_EW(cell);
			} else {
				Repair_Low_Bridge_EW(cell - Cell(0, 1));
			}
		}
	} else if (overlay >= OVERLAY_LOWBRIDGE_10 && overlay <= OVERLAY_LOWBRIDGE_18 || overlay >= OVERLAY_LOWBRIDGE_23 && overlay <= OVERLAY_LOWBRIDGE_26 || overlay == OVERLAY_LOWBRIDGE_28) {
		if (!Is_Low_Bridge(cell - Cell(1, 0))) {
			Repair_Low_Bridge_NS(cell + Cell(1, 0));
		} else {
			if (!Is_Low_Bridge(cell - Cell(2, 0))) {
				Repair_Low_Bridge_NS(cell);
			} else {
				Repair_Low_Bridge_NS(cell - Cell(1, 0));
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0057F440
void MapClass::Repair_Low_Bridge2_Span(Cell const & cell)
{
	OverlayType overlay = Map[cell].Overlay;

	if (overlay >= LB2(1) && overlay <= LB2(9) || overlay >= LB2(19) && overlay <= LB2(22) || overlay == LB2(27)) {
		if (!Is_Low_Bridge2(cell - Cell(0, 1))) {
			Repair_Low_Bridge2_EW(cell + Cell(0, 1));
		} else {
			if (!Is_Low_Bridge2(cell - Cell(0, 2))) {
				Repair_Low_Bridge2_EW(cell);
			} else {
				Repair_Low_Bridge2_EW(cell - Cell(0, 1));
			}
		}
	} else if (overlay >= LB2(10) && overlay <= LB2(18) || overlay >= LB2(23) && overlay <= LB2(26) || overlay == LB2(28)) {
		if (!Is_Low_Bridge2(cell - Cell(1, 0))) {
			Repair_Low_Bridge2_NS(cell + Cell(1, 0));
		} else {
			if (!Is_Low_Bridge2(cell - Cell(2, 0))) {
				Repair_Low_Bridge2_NS(cell);
			} else {
				Repair_Low_Bridge2_NS(cell - Cell(1, 0));
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0057F6A0
void MapClass::Repair_Low_Bridge_EW(Cell const & cell)
{
	Cell cellnum = cell;
	bool changed = false;

	do {
		cellnum.X--;
	} while (Is_Low_Bridge(cellnum));
	cellnum.X++;

	Rect recalc_rect(0, 0, 0, 0);

	do {
		CellClass * cellptr1 = &Map[cellnum];
		CellClass * cellptr2 = &Map[cellnum - Cell(0, 1)];
		CellClass * cellptr3 = &Map[cellnum + Cell(0, 1)];

		Rect draw_rect = Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect());

		OverlayType otype = cellptr1->Overlay;
		OverlayType newtype = otype;

		switch (otype) {
			case OVERLAY_LOWBRIDGE_19:
			case OVERLAY_LOWBRIDGE_20:
				newtype = OVERLAY_LOWBRIDGE_19;
				break;

			case OVERLAY_LOWBRIDGE_21:
			case OVERLAY_LOWBRIDGE_22:
				newtype = OVERLAY_LOWBRIDGE_21;
				break;

			case OVERLAY_LOWBRIDGE_05:
			case OVERLAY_LOWBRIDGE_06:
			case OVERLAY_LOWBRIDGE_07:
			case OVERLAY_LOWBRIDGE_08:
			case OVERLAY_LOWBRIDGE_09:
			case OVERLAY_LOWBRIDGE_27:
				newtype = (OverlayType)(Pick_Random_UInt(0, 3) + OVERLAY_LOWBRIDGE_01);
				{ Rect r(cellnum.X, cellnum.Y - 1, 1, 3);
				recalc_rect = Union(recalc_rect, r); }
				changed = true;
				break;

			default:
				break;
		}

		if (newtype != otype) {
			cellptr1->Overlay = newtype;
			cellptr2->Overlay = newtype;
			cellptr3->Overlay = newtype;

			draw_rect = Union(draw_rect, Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect())) - TacticalRect.TopLeft;
			TacticalMap->Register_Dirty_Area(draw_rect, false);

			bool was_destroyed = otype == OVERLAY_LOWBRIDGE_27;
			if (was_destroyed) {
				Map.Radar_Background(cellnum);
				Map.Radar_Background(cellnum + Cell(0, 1));
				Map.Radar_Background(cellnum - Cell(0, 1));
			}

			cellptr1->Recalc_Attributes(-1);
			cellptr2->Recalc_Attributes(-1);
			cellptr3->Recalc_Attributes(-1);
			cellptr1->Kill_Illegal_Occupiers(false);
			cellptr2->Kill_Illegal_Occupiers(false);
			cellptr3->Kill_Illegal_Occupiers(false);
		}

		cellnum.X++;
	} while (Is_Low_Bridge(cellnum));

	if (changed) {
		Zone_Reset();
	}

	if (recalc_rect.Is_Valid() != false) {
		Recalc_Cells_In_Rect(recalc_rect);
	}
}

// FUNCTION: GAMEMD 0x0057FBC0
void MapClass::Repair_Low_Bridge_NS(Cell const & cell)
{
	Cell cellnum = cell;
	Rect recalc_rect(0, 0, 0, 0);
	bool changed = false;

	do {
		cellnum.Y--;
	} while (Is_Low_Bridge(cellnum));
	cellnum.Y++;

	do {
		CellClass * cellptr1 = &Map[cellnum];
		CellClass * cellptr2 = &Map[cellnum - Cell(1, 0)];
		CellClass * cellptr3 = &Map[cellnum + Cell(1, 0)];

		Rect draw_rect = Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect());

		OverlayType otype = cellptr1->Overlay;
		OverlayType newtype = otype;

		switch (otype) {
			case OVERLAY_LOWBRIDGE_23:
			case OVERLAY_LOWBRIDGE_24:
				newtype = OVERLAY_LOWBRIDGE_23;
				break;

			case OVERLAY_LOWBRIDGE_25:
			case OVERLAY_LOWBRIDGE_26:
				newtype = OVERLAY_LOWBRIDGE_25;
				break;

			case OVERLAY_LOWBRIDGE_14:
			case OVERLAY_LOWBRIDGE_15:
			case OVERLAY_LOWBRIDGE_16:
			case OVERLAY_LOWBRIDGE_17:
			case OVERLAY_LOWBRIDGE_18:
			case OVERLAY_LOWBRIDGE_28:
				newtype = (OverlayType)(Pick_Random_UInt(0, 3) + OVERLAY_LOWBRIDGE_10);
				{ Rect r(cellnum.X - 1, cellnum.Y, 3, 1);
				recalc_rect = Union(recalc_rect, r); }
				changed = true;
				break;

			default:
				break;
		}

		if (newtype != otype) {
			cellptr1->Overlay = newtype;
			cellptr2->Overlay = newtype;
			cellptr3->Overlay = newtype;

			draw_rect = Union(draw_rect, Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect())) - TacticalRect.TopLeft;
			TacticalMap->Register_Dirty_Area(draw_rect, false);

			bool was_destroyed = otype == OVERLAY_LOWBRIDGE_28;
			if (was_destroyed) {
				Map.Radar_Background(cellnum);
				Map.Radar_Background(cellnum + Cell(1, 0));
				Map.Radar_Background(cellnum - Cell(1, 0));
			}

			cellptr1->Recalc_Attributes(-1);
			cellptr2->Recalc_Attributes(-1);
			cellptr3->Recalc_Attributes(-1);
			cellptr1->Kill_Illegal_Occupiers(false);
			cellptr2->Kill_Illegal_Occupiers(false);
			cellptr3->Kill_Illegal_Occupiers(false);
		}

		cellnum.Y++;
	} while (Is_Low_Bridge(cellnum));

	if (changed) {
		Zone_Reset();
	}

	if (recalc_rect.Is_Valid() != false) {
		Recalc_Cells_In_Rect(recalc_rect);
	}
}

// FUNCTION: GAMEMD 0x005800D0
void MapClass::Repair_Low_Bridge2_EW(Cell const & cell)
{
	Cell cellnum = cell;
	bool changed = false;

	do {
		cellnum.X--;
	} while (Is_Low_Bridge2(cellnum));
	cellnum.X++;

	Rect recalc_rect(0, 0, 0, 0);

	do {
		CellClass * cellptr1 = &Map[cellnum];
		CellClass * cellptr2 = &Map[cellnum - Cell(0, 1)];
		CellClass * cellptr3 = &Map[cellnum + Cell(0, 1)];

		Rect draw_rect = Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect());

		OverlayType otype = cellptr1->Overlay;
		OverlayType newtype = otype;

		switch (otype) {
			case LB2(19):
			case LB2(20):
				newtype = LB2(19);
				break;

			case LB2(21):
			case LB2(22):
				newtype = LB2(21);
				break;

			case LB2(5):
			case LB2(6):
			case LB2(7):
			case LB2(8):
			case LB2(9):
			case LB2(27):
				newtype = (OverlayType)(Pick_Random_UInt(0, 3) + LB2(1));
				{ Rect r(cellnum.X, cellnum.Y - 1, 1, 3);
				recalc_rect = Union(recalc_rect, r); }
				changed = true;
				break;

			default:
				break;
		}

		if (newtype != otype) {
			cellptr1->Overlay = newtype;
			cellptr2->Overlay = newtype;
			cellptr3->Overlay = newtype;

			draw_rect = Union(draw_rect, Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect())) - TacticalRect.TopLeft;
			TacticalMap->Register_Dirty_Area(draw_rect, false);

			bool was_destroyed = otype == LB2(27);
			if (was_destroyed) {
				Map.Radar_Background(cellnum);
				Map.Radar_Background(cellnum + Cell(0, 1));
				Map.Radar_Background(cellnum - Cell(0, 1));
			}

			cellptr1->Recalc_Attributes(-1);
			cellptr2->Recalc_Attributes(-1);
			cellptr3->Recalc_Attributes(-1);
			cellptr1->Kill_Illegal_Occupiers(false);
			cellptr2->Kill_Illegal_Occupiers(false);
			cellptr3->Kill_Illegal_Occupiers(false);
		}

		cellnum.X++;
	} while (Is_Low_Bridge2(cellnum));

	if (changed) {
		Zone_Reset();
	}

	if (recalc_rect.Is_Valid() != false) {
		Recalc_Cells_In_Rect(recalc_rect);
	}
}

// FUNCTION: GAMEMD 0x00580600
void MapClass::Repair_Low_Bridge2_NS(Cell const & cell)
{
	Cell cellnum = cell;
	Rect recalc_rect(0, 0, 0, 0);
	bool changed = false;

	do {
		cellnum.Y--;
	} while (Is_Low_Bridge2(cellnum));
	cellnum.Y++;

	do {
		CellClass * cellptr1 = &Map[cellnum];
		CellClass * cellptr2 = &Map[cellnum - Cell(1, 0)];
		CellClass * cellptr3 = &Map[cellnum + Cell(1, 0)];

		Rect draw_rect = Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect());

		OverlayType otype = cellptr1->Overlay;
		OverlayType newtype = otype;

		switch (otype) {
			case LB2(23):
			case LB2(24):
				newtype = LB2(23);
				break;

			case LB2(25):
			case LB2(26):
				newtype = LB2(25);
				break;

			case LB2(14):
			case LB2(15):
			case LB2(16):
			case LB2(17):
			case LB2(18):
			case LB2(28):
				newtype = (OverlayType)(Pick_Random_UInt(0, 3) + LB2(10));
				{ Rect r(cellnum.X - 1, cellnum.Y, 3, 1);
				recalc_rect = Union(recalc_rect, r); }
				changed = true;
				break;

			default:
				break;
		}

		if (newtype != otype) {
			cellptr1->Overlay = newtype;
			cellptr2->Overlay = newtype;
			cellptr3->Overlay = newtype;

			draw_rect = Union(draw_rect, Union(cellptr1->Overlay_Render_Rect(), cellptr1->Overlay_Shadow_Render_Rect())) - TacticalRect.TopLeft;
			TacticalMap->Register_Dirty_Area(draw_rect, false);

			bool was_destroyed = otype == LB2(28);
			if (was_destroyed) {
				Map.Radar_Background(cellnum);
				Map.Radar_Background(cellnum + Cell(1, 0));
				Map.Radar_Background(cellnum - Cell(1, 0));
			}

			cellptr1->Recalc_Attributes(-1);
			cellptr2->Recalc_Attributes(-1);
			cellptr3->Recalc_Attributes(-1);
			cellptr1->Kill_Illegal_Occupiers(false);
			cellptr2->Kill_Illegal_Occupiers(false);
			cellptr3->Kill_Illegal_Occupiers(false);
		}

		cellnum.Y++;
	} while (Is_Low_Bridge2(cellnum));

	if (changed) {
		Zone_Reset();
	}

	if (recalc_rect.Is_Valid() != false) {
		Recalc_Cells_In_Rect(recalc_rect);
	}
}

// FUNCTION: GAMEMD 0x00580B20
bool MapClass::Is_Low_Bridge(Cell const & cell)
{
	OverlayType overlay = Map[cell].Overlay;
	return(overlay >= OVERLAY_LOWBRIDGE_01 && overlay <= OVERLAY_LOWBRIDGE_28);
}

// FUNCTION: GAMEMD 0x00580B70
bool MapClass::Is_Low_Bridge2(Cell const & cell)
{
	OverlayType overlay = Map[cell].Overlay;
	return(overlay >= LB2(1) && overlay <= LB2(28));
}

// FUNCTION: GAMEMD 0x00580BC0
CellClass * MapClass::Find_Nearby_Shroud(FootClass * foot)
{
	Cell cells[24];

	Cell center = foot->Center_Coord().As_Cell();
	int found = 0;

	int xx = center.X;
	int yy = center.Y;

	int radius = 32;
	if (PlayRect.Width + PlayRect.Height <= 32) {
		radius = PlayRect.Width + PlayRect.Height;
	}

	for (int ring = 0; ring < radius; ring++) {
		for (int x = -ring; x <= ring; x++) {
			Cell cell = Cell(xx + x, yy - ring);
			if (In_Local_Radar(cell, true)) {
				Coord coord = cell.As_Coord(0);
				coord.Z = Get_Height_GL(coord);
				if (Is_Shrouded(coord)) {
					cells[found++] = cell;
				}
			}
			if (found == 24) {
				break;
			}

			cell = Cell(xx + x, yy + ring);
			if (In_Local_Radar(cell, true)) {
				Coord coord = cell.As_Coord(0);
				coord.Z = Get_Height_GL(coord);
				if (Is_Shrouded(coord)) {
					cells[found++] = cell;
				}
			}
			if (found == 24) {
				break;
			}
		}
		if (found == 24) {
			break;
		}

		for (int y = -ring + 1; y <= ring - 1; y++) {
			Cell cell = Cell(xx - ring, yy + y);
			if (In_Local_Radar(cell, true)) {
				Coord coord = cell.As_Coord(0);
				coord.Z = Get_Height_GL(coord);
				if (Is_Shrouded(coord)) {
					cells[found++] = cell;
				}
			}
			if (found == 24) {
				break;
			}

			cell = Cell(xx + ring, yy + y);
			if (In_Local_Radar(cell, true)) {
				Coord coord = cell.As_Coord(0);
				coord.Z = Get_Height_GL(coord);
				if (Is_Shrouded(coord)) {
					cells[found++] = cell;
				}
			}
			if (found == 24) {
				break;
			}
		}
		if (found == 24) {
			break;
		}
	}

	if (found > 0) {
		return(&Map[cells[Scen->RandomNumber(0, found - 1)]]);
	}

	return(&Map[center]);
}

// FUNCTION: GAMEMD 0x00581090
void MapClass::Shutdown(void)
{
	int index;

	for (index = 0; index < MZONE_COUNT; index++) {
		if (Zones[index] != NULL) {
			delete Zones[index];
			Zones[index] = NULL;
		}
	}

	if (ZoneAdjacency != NULL) {
		delete ZoneAdjacency;
		ZoneAdjacency = NULL;
	}

	for (index = 0; index < SUBZONE_COUNT; index++) {
		SubzoneTracking[index].Clear();
		if (SubzoneConnectionHashTable[index] != NULL) {
			delete SubzoneConnectionHashTable[index];
			SubzoneConnectionHashTable[index] = NULL;
		}
	}

	VeinholeMonsterClass::Reset();
	VeinholeMonsterClass::Clear_Global_Data();
	TiberiumClass::Deinit_Tiberium_Spread_System();
	TiberiumClass::Deinit_Tiberium_Growth_System();
}

static inline CellSubzoneStruct * Subzone_Of(MapClass * map, Cell const & cell)
{
	return(&map->CellSubzones[map->Get_Cell_Zone_Index(cell)]);
}

// FUNCTION: GAMEMD 0x00581140
void MapClass::Collapse_Cliff(CellClass *cptr)
{
	if (cptr->ITType == IsometricTileTypeClass::DestroyableCliffs + DESTROYABLE_CLIFFS_COUNT - 2) {
		Cell point = Cell(-(cptr->SubTile % 6), cptr->SubTile / -6) + cptr->CellID;
		ObjectClass *tile = IsometricTileTypes[IsometricTileTypeClass::DestroyableCliffs]->Create_One_Of(NULL);
		tile->Set_Coord(Coord(point));
		tile->IsInLimbo = false;
		tile->IsDown = true;
		tile->Mark(MARK_UP);
		delete tile;
		ObjectClass *slope1 = IsometricTileTypes[IsometricTileTypeClass::SlopeSetPieces]->Create_One_Of(NULL);
		slope1->Unlimbo(Coord(point), DIR_N);
		ObjectClass *slope2 = IsometricTileTypes[IsometricTileTypeClass::SlopeSetPieces + 1]->Create_One_Of(NULL);
		slope2->Unlimbo(Coord(point + Cell(3, 0)), DIR_N);
		Zone_Reset();
		IsometricTileTypeClass *ittype = IsometricTileTypes[IsometricTileTypeClass::DestroyableCliffs];
		IsoTileSet const *image = (IsoTileSet const *)ittype->Get_Image_Data();
		int x;
		int y;
		for (y = 0; y < ittype->Height; y++) {
			for (x = 0; x < ittype->Width; x++) {
				Cell cell = point + Cell(x, y);
				if (image->Fetch_Record_Pointer_Unsafe(x + y * ittype->Width) != NULL) {
					if (In_Local_Radar(cell, true)) {
						Subzone_Of(this, cell)->SubzoneID[SUBZONE_FINE] = 0;
						Map[cell].Recalc_Attributes();
					}
				}
			}
		}
		for (y = 0; y < ittype->Height; y++) {
			for (x = 0; x < ittype->Width; x++) {
				Cell cell = point + Cell(x, y);
				if (image->Fetch_Record_Pointer_Unsafe(x + y * ittype->Width) != NULL) {
					if (In_Local_Radar(cell, true) && Subzone_Of(this, cell)->SubzoneID[SUBZONE_FINE] == 0) {
						Update_Cell_Subzones(cell);
					}
				}
			}
		}
		for (y = 0; y < ittype->Height; y++) {
			for (x = 0; x < ittype->Width; x++) {
				Cell cell = point + Cell(x, y);
				if (image->Fetch_Record_Pointer_Unsafe(x + y * ittype->Width) != NULL) {
					if (In_Local_Radar(cell, true)) {
						Map[cell].Remove_Target();
						Map.Radar_Background(cell);
					}
				}
			}
		}
		Point2D pixel1;
		TacticalMap->Coord_To_Pixel(Coord(point, LEVEL_LEPTON_H * Map[point].Height), pixel1);
		Point2D pixel2;
		TacticalMap->Coord_To_Pixel(Coord(point + Cell(5, 3), LEVEL_LEPTON_H * Map[point + Cell(5, 3)].Height), pixel2);
		Rect dirty;
		dirty.X = pixel1.X - 2 * ISO_TILE_PIXEL_W;
		dirty.Y = pixel1.Y - 2 * ISO_TILE_PIXEL_H;
		dirty.Width = pixel2.X + 4 * ISO_TILE_PIXEL_W - pixel1.X;
		dirty.Height = pixel2.Y + 4 * ISO_TILE_PIXEL_H - pixel1.Y;
		TacticalMap->Register_Dirty_Area(dirty, false);
		AnimTypeClass *med1 = AnimTypes[AnimTypeClass::From_Name("XGRYMED1")];
		AnimTypeClass *med2 = AnimTypes[AnimTypeClass::From_Name("XGRYMED2")];
		AnimTypeClass *sml1 = AnimTypes[AnimTypeClass::From_Name("XGRYSML1")];
		for (y = point.Y; y < point.Y + 3; y++) {
			for (x = point.X; x < point.X + 5; x++) {
				Cell cell(x, y);
				AnimTypeClass *type = NULL;
				for (int i = 0; i < 2; i++) {
					switch (Scen->RandomNumber(0, 2)) {
					case 0:
						type = med1;
						break;
					case 1:
						type = med2;
						break;
					case 2:
						type = sml1;
						break;
					}
					AnimClass *anim =
					    new AnimClass(type,
						              Coord(cell, LEVEL_LEPTON_H * Map[cell].Height) +
						                  Coord(Scen->RandomNumber(-12, 12), Scen->RandomNumber(-8, 8), 0),
						              Random_Pick(0, 2), 1, ShapeFlags_Type(SHAPE_CENTER | SHAPE_WIN_REL), 0);
				}
			}
		}
	} else if (cptr->ITType == IsometricTileTypeClass::DestroyableCliffs + DESTROYABLE_CLIFFS_COUNT - 1) {
		Cell point = cptr->CellID + Cell(-(cptr->SubTile % 4), -(cptr->SubTile >> 2));
		ObjectClass *tile =
		    IsometricTileTypes[IsometricTileTypeClass::DestroyableCliffs + DESTROYABLE_CLIFFS_COUNT - 1]->Create_One_Of(
		        NULL);
		tile->Set_Coord(Coord(point));
		tile->IsInLimbo = false;
		tile->IsDown = true;
		tile->Mark(MARK_UP);
		delete tile;
		ObjectClass *slope1 = IsometricTileTypes[IsometricTileTypeClass::SlopeSetPieces + 3]->Create_One_Of(NULL);
		slope1->Unlimbo(Coord(point), DIR_N);
		ObjectClass *slope2 = IsometricTileTypes[IsometricTileTypeClass::SlopeSetPieces + 2]->Create_One_Of(NULL);
		slope2->Unlimbo(Coord(point + Cell(0, 3)), DIR_N);
		Zone_Reset();
		IsometricTileTypeClass *ittype =
		    IsometricTileTypes[IsometricTileTypeClass::DestroyableCliffs + DESTROYABLE_CLIFFS_COUNT - 1];
		IsoTileSet const *image = (IsoTileSet const *)ittype->Get_Image_Data();
		int x;
		int y;
		int row_width;
		for (y = 0; y < ittype->Height; y++) {
			row_width = ittype->Width;
			for (x = 0; x < row_width; row_width = ittype->Width, x++) {
				Cell cell = point + Cell(x, y);
				if (image->Fetch_Record_Pointer_Unsafe(x + y * row_width) != NULL) {
					if (In_Local_Radar(cell, true)) {
						Subzone_Of(this, cell)->SubzoneID[SUBZONE_FINE] = 0;
						Map[cell].Recalc_Attributes();
					}
				}
			}
		}
		for (y = 0; y < ittype->Height; y++) {
			row_width = ittype->Width;
			for (x = 0; x < row_width; row_width = ittype->Width, x++) {
				Cell cell = point + Cell(x, y);
				if (image->Fetch_Record_Pointer_Unsafe(x + y * row_width) != NULL) {
					if (In_Local_Radar(cell, true) && Subzone_Of(this, cell)->SubzoneID[SUBZONE_FINE] == 0) {
						Update_Cell_Subzones(cell);
					}
				}
			}
		}
		for (y = 0; y < ittype->Height; y++) {
			row_width = ittype->Width;
			for (x = 0; x < row_width; row_width = ittype->Width, x++) {
				Cell cell = point + Cell(x, y);
				if (image->Fetch_Record_Pointer_Unsafe(x + y * row_width) != NULL) {
					if (In_Local_Radar(cell, true)) {
						Map[cell].Remove_Target();
						Map.Radar_Background(cell);
					}
				}
			}
		}
		Point2D pixel1;
		TacticalMap->Coord_To_Pixel(Coord(point, LEVEL_LEPTON_H * Map[point].Height), pixel1);
		Point2D pixel2;
		TacticalMap->Coord_To_Pixel(Coord(point + Cell(3, 5), LEVEL_LEPTON_H * Map[point + Cell(3, 5)].Height), pixel2);
		Rect dirty;
		dirty.X = pixel2.X - 2 * ISO_TILE_PIXEL_W;
		dirty.Y = pixel1.Y - 2 * ISO_TILE_PIXEL_H;
		dirty.Width = pixel1.X + 4 * ISO_TILE_PIXEL_W - pixel2.X;
		dirty.Height = pixel2.Y + 4 * ISO_TILE_PIXEL_H - pixel1.Y;
		TacticalMap->Register_Dirty_Area(dirty, false);
		AnimTypeClass *med1 = AnimTypes[AnimTypeClass::From_Name("XGRYMED1")];
		AnimTypeClass *med2 = AnimTypes[AnimTypeClass::From_Name("XGRYMED2")];
		AnimTypeClass *sml1 = AnimTypes[AnimTypeClass::From_Name("XGRYSML1")];
		for (y = point.Y; y < point.Y + 5; y++) {
			for (x = point.X; x < point.X + 3; x++) {
				Cell cell(x, y);
				AnimTypeClass *type = NULL;
				for (int i = 0; i < 2; i++) {
					switch (Scen->RandomNumber(0, 2)) {
					case 0:
						type = med1;
						break;
					case 1:
						type = med2;
						break;
					case 2:
						type = sml1;
						break;
					}
					AnimClass *anim =
					    new AnimClass(type,
						              Coord(cell, LEVEL_LEPTON_H * Map[cell].Height) +
						                  Coord(Scen->RandomNumber(-12, 12), Scen->RandomNumber(-8, 8), 0),
						              Random_Pick(0, 2), 1, ShapeFlags_Type(SHAPE_CENTER | SHAPE_WIN_REL), 0);
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00581F50
void MapClass::Reset_All_Subzones(void)
{
	for (int index = SUBZONE_COUNT-1; index >= 0; index--) {
		SubzoneTracking[index].Clear();
		Reset_Subzone(index);
	}
	Search.Reset();
}


// FUNCTION: GAMEMD 0x00581F90
void MapClass::Reset_Subzone(int subzone)
{
	CellSubzoneStruct * subend = &CellSubzones[CellZoneCount];
	SUBZONE_CONNECTION_HASH_SET * set = SubzoneConnectionHashTable[subzone];
	DynamicVectorClass<SubzoneTrackingStruct> * track = &SubzoneTracking[subzone];
	set->Clear();

	CellSubzoneStruct * subptr = CellSubzones;
	CellZoneStruct * zoneptr = CellZones;
	if (subptr < subend) {
		do {
			subptr->SubzoneID[subzone] = 0;
			subptr->ZoneID = zoneptr->ZoneID;
			subptr->Height = zoneptr->Height;
			subptr++;
			zoneptr++;
		} while (subptr < subend);
	}

	int entry_count = 1;
	track->Add(SubzoneTrackingStruct());
	(*track)[0].ParentSubzoneID = 0;
	(*track)[0].Passability = PASSABLE_OUTSIDE;

	subptr = CellSubzones;
	zoneptr = CellZones;
	int regionmask = (1 << (subzone + 1)) - 1;
	int rowwidth = Map.PlayRect.Width + Map.PlayRect.Height + 1;
	Rect bounds(0, 0, 1 << (subzone + 1), 1 << (subzone + 1));
	int X = 0;
	int Y = 0;
	while (subptr < subend) {
		int passability = zoneptr->Passability;
		int parent;
		if (subzone + 1 < SUBZONE_COUNT) {
			parent = subptr->SubzoneID[subzone + 1];
		} else {
			parent = 0;
		}

		if (passability == PASSABLE_OUTSIDE || subptr->SubzoneID[subzone] != 0) {
			subptr++;
			zoneptr++;
			X++;
		} else {
			LastAdjacentZone = 0;
			int count = Subzone_Span(subptr, subzone, entry_count, bounds, Cell(X, Y));

			track->Add(SubzoneTrackingStruct());

			SubzoneTrackingStruct * added = &(*track)[(unsigned short)entry_count];
			added->ParentSubzoneID = (unsigned short)parent;
			added->Passability = (PassabilityType)passability;
			added->Connections.Set_Growth_Step(16);
			added->ThreatRegion = Cell_Region(Cell(X, Y));

			entry_count++;
			subptr = &subptr[count];
			zoneptr = &zoneptr[count];
			X += count;
		}

		if (X == rowwidth) {
			Y++;
			X = 0;
			bounds.X = 0;
			bounds.Y = Y - (regionmask & Y);
		} else if ((X & regionmask) == 0) {
			bounds.X = X;
		}
	}

	SubzoneTrackingEntryCount[subzone] = (unsigned short)entry_count;

	Register_Subzone_Zone_Connections(subzone);

	for (int bucket_index = 0; bucket_index < 256; bucket_index++) {
		SUBZONE_CONNECTION_HASH_SET::BucketType & bucket = set->Buckets[bucket_index];
		if (bucket.Count() > 0) {
			SUBZONE_CONNECTION_HASH_SET::ObjectType * object = &bucket[0];
			for (int index = bucket.Count(); index > 0; index--) {
				unsigned packed = object->Value.SubzoneID;
				WORD low = LOWORD(packed);
				WORD high = HIWORD(packed);
				bool costly = object->Value.IsCrossBlock;

				SubzoneConnectionStruct conn(high);
				conn.IsCrossBlock = costly;
				(*track)[low].Connections.Add(conn);

				SubzoneConnectionStruct conn2(low);
				conn2.IsCrossBlock = costly;
				(*track)[high].Connections.Add(conn2);

				object++;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005824A0
int MapClass::Subzone_Span(CellSubzoneStruct * seed, int subzone_level, int subzone_id, Rect const & bounds, Cell const & cell)
{
	int zone = seed->ZoneID;
	CellSubzoneStruct * begin = seed;
	CellSubzoneStruct * end = seed;
	SUBZONE_CONNECTION_HASH_SET::ObjectType entry;
	int last_adjacent = -1;
	int y = cell.Y;
	int x = cell.X;
	int end_x = x;
	int xmin = bounds.X;
	int ymin = bounds.Y;
	int begin_x = x;
	int xmax = bounds.Width + bounds.X - 1;
	int ymax = bounds.Height + bounds.Y - 1;
	SUBZONE_CONNECTION_HASH_SET * table = SubzoneConnectionHashTable[subzone_level];
	int prev_height = seed->Height;

	while (begin->ZoneID == zone) {
		if (x < xmin) {
			break;
		}
		if (abs(begin->Height - prev_height) >= 2) {
			break;
		}
		begin->SubzoneID[subzone_level] = (short)subzone_id;
		prev_height = begin->Height;
		begin--;
		x--;
	}

	begin_x = x;
	int neighbor = begin->SubzoneID[subzone_level];
	if (neighbor > 0 && abs(begin->Height - prev_height) < 2 && neighbor != last_adjacent) {
		if (In_Local_Radar(Cell(x, y), true)) {
			if (In_Local_Radar(Cell(x + 1, y), true)) {
				int packed_pair = Zone_Pack32(neighbor, (unsigned short)subzone_id);
				entry.Value.IsCrossBlock = false;
				entry.Key = entry.Value.SubzoneID = packed_pair;
				table->Add_Object(Zone_Pack8(neighbor, (unsigned short)subzone_id), entry);
				last_adjacent = neighbor;
			}
		}
	}

	prev_height = seed->Height;
	while (end->ZoneID == zone) {
		if (end_x > xmax) {
			break;
		}
		if (abs(end->Height - prev_height) >= 2) {
			break;
		}
		end->SubzoneID[subzone_level] = (short)subzone_id;
		prev_height = end->Height;
		end++;
		end_x++;
	}

	neighbor = end->SubzoneID[subzone_level];
	if (neighbor > 0 && abs(end->Height - prev_height) < 2 && neighbor != last_adjacent) {
		if (In_Local_Radar(Cell(end_x, y), true)) {
			if (In_Local_Radar(Cell(end_x - 1, y), true)) {
				int packed_pair = Zone_Pack32(neighbor, (unsigned short)subzone_id);
				entry.Value.IsCrossBlock = false;
				entry.Key = entry.Value.SubzoneID = packed_pair;
				table->Add_Object(Zone_Pack8(neighbor, (unsigned short)subzone_id), entry);
				last_adjacent = neighbor;
			}
		}
	}

	int skip = end - seed - 1;
	int stride = PlayRect.Width + PlayRect.Height + 1;

	CellSubzoneStruct * above = &begin[-stride];
	CellSubzoneStruct * below = &begin[stride];
	int scan_x = begin_x;

	Cell span_cell;
	span_cell.X = 0;
	span_cell.Y = 0;

	while (scan_x <= end_x) {
		neighbor = above->SubzoneID[subzone_level];
		CellSubzoneStruct * span_ptr;
		if (scan_x == begin_x) {
			span_cell = Cell(scan_x + 1, y);
			span_ptr = &above[stride + 1];
		} else if (scan_x < end_x) {
			span_cell = Cell(scan_x, y);
			span_ptr = &above[stride];
		} else {
			span_cell = Cell(scan_x - 1, y);
			span_ptr = &above[stride - 1];
		}

		if (neighbor != 0 || y <= ymin || scan_x < xmin || scan_x > xmax) {
			if (neighbor != (unsigned short)subzone_id && neighbor != last_adjacent) {
				if (neighbor != 0) {
					if (abs(span_ptr->Height - above->Height) < 2 && In_Local_Radar(span_cell, true)) {
						Cell shadow_cell;
						shadow_cell.Y = y - 1;
						shadow_cell.X = scan_x;
						if (In_Local_Radar(shadow_cell, true)) {
							int packed_pair = Zone_Pack32(neighbor, (unsigned short)subzone_id);
							if (scan_x < xmin) {
								entry.Value.IsCrossBlock = true;
							} else {
								entry.Value.IsCrossBlock = false;
								if (scan_x > xmax) {
									entry.Value.IsCrossBlock = true;
								}
							}
							entry.Key = entry.Value.SubzoneID = packed_pair;
							table->Add_Object(Zone_Pack8(neighbor, (unsigned short)subzone_id), entry);
							last_adjacent = neighbor;
						}
					}
				}
			}
			above++;
			scan_x++;
		} else if (above->ZoneID == zone) {
			if (abs(span_ptr->Height - above->Height) < 2) {
				Cell shadow_cell;
				shadow_cell.X = scan_x;
				shadow_cell.Y = y - 1;
				Subzone_Span(above, subzone_level, subzone_id, bounds, shadow_cell);
				continue;
			}
			above++;
			scan_x++;
		} else {
			above++;
			scan_x++;
		}
	}

	scan_x = begin_x;
	while (scan_x <= end_x) {
		neighbor = below->SubzoneID[subzone_level];
		CellSubzoneStruct * span_ptr;
		if (scan_x == begin_x) {
			span_ptr = &below[-stride + 1];
			span_cell = Cell(scan_x + 1, y);
		} else if (scan_x < end_x) {
			span_ptr = &below[-stride];
			span_cell = Cell(scan_x, y);
		} else {
			span_ptr = &below[-stride - 1];
			span_cell = Cell(scan_x - 1, y);
		}

		if (neighbor != 0 || y >= ymax || scan_x < xmin || scan_x > xmax) {
			if (neighbor != (unsigned short)subzone_id && neighbor != last_adjacent) {
				if (neighbor != 0) {
					if (abs(below->Height - span_ptr->Height) < 2 && In_Local_Radar(span_cell, true)) {
						Cell shadow_cell;
						shadow_cell.X = scan_x;
						shadow_cell.Y = y + 1;
						if (In_Local_Radar(shadow_cell, true)) {
							int packed_pair = Zone_Pack32(neighbor, (unsigned short)subzone_id);
							if (scan_x < xmin) {
								entry.Value.IsCrossBlock = true;
							} else {
								entry.Value.IsCrossBlock = false;
								if (scan_x > xmax) {
									entry.Value.IsCrossBlock = true;
								}
							}
							entry.Key = entry.Value.SubzoneID = packed_pair;
							table->Add_Object(Zone_Pack8(neighbor, (unsigned short)subzone_id), entry);
							last_adjacent = neighbor;
						}
					}
				}
			}
			below++;
			scan_x++;
		} else if (below->ZoneID == zone && abs(below->Height - span_ptr->Height) < 2) {
			Subzone_Span(below, subzone_level, subzone_id, bounds, Cell(scan_x, y + 1));
		} else {
			below++;
			scan_x++;
		}
	}

	return(skip);
}


// FUNCTION: GAMEMD 0x00582D30
void MapClass::Register_Subzone_Zone_Connections(int subzone)
{
	for (int i = 0; i < ZoneConnections.Count(); i++) {
		ZoneConnectionClass & connection = ZoneConnections[i];
		if (connection.IsPassable) {
			Register_Zone_Connection_Entries(connection, subzone);
		}
	}
}

static inline void Set_Zone_Record(SUBZONE_CONNECTION_HASH_SET::ObjectType & record, unsigned int key)
{
	record.Key = key;
	record.Value.SubzoneID = key;
	record.Value.IsCrossBlock = false;
}

// FUNCTION: GAMEMD 0x00582D70
void MapClass::Register_Zone_Connection_Entries(
	ZoneConnectionClass & connection, int index)
{
	SUBZONE_CONNECTION_HASH_SET::ObjectType connstr;
	SUBZONE_CONNECTION_HASH_SET * set = SubzoneConnectionHashTable[index];

	Cell from = connection.From;
	Cell to = connection.To;

	Cell enter1;
	Cell enter2;
	Cell newcell1;
	Cell newcell2;

	CellClass * cell1ptr = &Map[from];

	if (!cell1ptr->Is_Tile_Bridge() &&
		!cell1ptr->Is_Tile_Train_Bridge()) {
		FacingType enter_dir = cell1ptr->Get_Tunnel()->EnterDir;
		enter1 = Adjacent_Cell(from, (FacingType)(enter_dir + FACING_90));
		enter2 = from + AdjacentCell[(enter_dir - FACING_90) & 7];

		CellClass * enterptr1 = &Map[enter1];
		TubeClass * tube1 = enterptr1->Get_Tunnel();
		CellClass * enterptr2 = &Map[enter2];
		TubeClass * tube2 = enterptr2->Get_Tunnel();

		if (tube1 == NULL || tube2 == NULL) {
			return;
		}

		int count1 = tube1->Count;
		newcell1 = Follow_Path(enter1, count1, tube1->Dirs);
		int count2 = tube2->Count;
		newcell2 = Follow_Path(enter2, count2, tube2->Dirs);
	} else {
		int tile_offset;
		if (cell1ptr->Is_Tile_Bridge()) {
			tile_offset = cell1ptr->ITType - IsometricTileTypeClass::BridgeSet;
		} else {
			tile_offset = cell1ptr->ITType - IsometricTileTypeClass::TrainBridgeSet;
		}
		FacingType dir = BridgeSideFacings[tile_offset];
		enter1 = Adjacent_Cell(from, dir);
		enter2 = Adjacent_Cell(from, (FacingType)(dir - FACING_180));
		newcell1 = Adjacent_Cell(to, dir);
		newcell2 = Adjacent_Cell(to, (FacingType)(dir - FACING_180));
	}

	{
		int from_zone = CellSubzones[Get_Cell_Zone_Index(from)].SubzoneID[index];
		int to_zone = CellSubzones[Get_Cell_Zone_Index(to)].SubzoneID[index];

		int value = Zone_Pack32(from_zone, to_zone);
		Set_Zone_Record(connstr, value);
		set->Add_Object(Zone_Pack8(from_zone, to_zone), connstr);
	}

	{
		int from_zone = CellSubzones[Get_Cell_Zone_Index(enter1)].SubzoneID[index];
		int to_zone = CellSubzones[Get_Cell_Zone_Index(newcell1)].SubzoneID[index];

		int value = Zone_Pack32(from_zone, to_zone);
		Set_Zone_Record(connstr, value);
		set->Add_Object(Zone_Pack8(from_zone, to_zone), connstr);
	}

	{
		int from_zone = CellSubzones[Get_Cell_Zone_Index(enter2)].SubzoneID[index];
		int to_zone = CellSubzones[Get_Cell_Zone_Index(newcell2)].SubzoneID[index];

		int value = Zone_Pack32(from_zone, to_zone);
		Set_Zone_Record(connstr, value);
		set->Add_Object(Zone_Pack8(from_zone, to_zone), connstr);
	}
}

// FUNCTION: GAMEMD 0x00583180
Cell MapClass::Get_Bridge_Zone_Connection_Cell(CellClass * cptr, bool isbridge)
{
	Cell ncell;

	if (isbridge && cptr->IsUnderBridge) {
		int cidx = Map.Zone_Connection_Index(cptr->CellID, 2, 0);
		bool none = cidx == -1;
		if (none) {
			ncell = Find_Bridge_Span_End_Cell(cptr->CellID, cptr->CellID);
			if (ncell != CELL_NONE) {
				return(ncell);
			}
		}

		ZoneConnectionClass *zcon = &Map.ZoneConnections[cidx];
		if (cptr->IsBridgeEastWest) {
			ncell = Cell(0, cptr->CellID.Y - zcon->From.Y);
		} else {
			ncell = Cell(cptr->CellID.X - zcon->From.X, 0);
		}

		if (zcon->IsPassable) {
			if ((zcon->From + ncell - cptr->CellID).Length() < (zcon->To + ncell - cptr->CellID).Length()) {
				return(zcon->From + ncell);
			} else {
				return(zcon->To + ncell);
			}
		} else {
			FacingType facing = zcon->From.X != zcon->To.X ? FACING_E : FACING_S;
			while (cptr->IsUnderBridge) {
				CellClass * next = &cptr->Adjacent_Cell(facing);
				cptr = next;
			}
			if ((cptr->Is_Tile_Bridge() || cptr->Is_Tile_Train_Bridge()) && cptr->Land_Type() != LAND_ROCK) {
				return(ncell + zcon->To);
			} else {
				return(ncell + zcon->From);
			}
		}
	}

	return(cptr->CellID);
}

// FUNCTION: GAMEMD 0x005833F0
Cell MapClass::Get_Zone_Connection_Destination(Cell const & cell, Cell const & reference)
{
	Cell ncell;

	int cidx = Map.Zone_Connection_Index(cell, 1, 0);
	if (cidx != -1) {

		ZoneConnectionClass *zcon = &Map.ZoneConnections[cidx];

		if (zcon->IsPassable) {
			if ((reference - zcon->From).Length() < (reference - zcon->To).Length()) {
				return(zcon->From);
			} else {
				return(zcon->To);
			}
		} else {
			FacingType facing = zcon->From.X != zcon->To.X ? FACING_E : FACING_S;
			CellClass *cptr = &Map[cell];
			while (cptr->IsUnderBridge) {
				cptr = &cptr->Adjacent_Cell(facing);
			}
			if ((cptr->Is_Tile_Bridge() || cptr->Is_Tile_Train_Bridge()) && cptr->Land_Type() != LAND_ROCK) {
				return(zcon->To);
			} else {
				return(zcon->From);
			}
		}
	}

	ncell = Find_Bridge_Span_End_Cell(cell, reference);
	if (ncell != CELL_NONE) {
		return(ncell);
	}

	return(cell);
}

// FUNCTION: GAMEMD 0x005835D0
Cell MapClass::Find_Bridge_Span_End_Cell(Cell const &cell, Cell const &reference)
{
	CellClass *cptr = &Map[cell];

	if (!cptr->IsUnderBridge) {
		return cptr->CellID;
	}

	FacingType fwd = cptr->IsBridgeEastWest ? FACING_E : FACING_S;
	FacingType bwd = Facing_Sub(fwd, FACING_180);

	CellClass *fcell = cptr;
	CellClass *bcell = cptr;

	Cell fresult = CELL_NONE;
	Cell bresult = CELL_NONE;

	while (true) {
		if (fcell->IsUnderBridge) {
			fcell = &fcell->Adjacent_Cell(fwd);
			if (!fcell->IsUnderBridge &&
				(fcell->Is_Tile_Bridge() || fcell->Is_Tile_Train_Bridge()) && fcell->Land_Type() != LAND_ROCK)
				fresult = fcell->CellID;
		}
		if (bcell->IsUnderBridge) {
			bcell = &bcell->Adjacent_Cell(bwd);
			if (!bcell->IsUnderBridge &&
				(bcell->Is_Tile_Bridge() || bcell->Is_Tile_Train_Bridge()) && bcell->Land_Type() != LAND_ROCK)
				bresult = bcell->CellID;
		}
		if (!bcell->IsUnderBridge && !fcell->IsUnderBridge) break;
	}

	Cell result = CELL_NONE;

	if (Map.In_Local_Radar(fresult, true)) {
		result = fresult;
	}

	if (Map.In_Local_Radar(bresult, true)) {
		if (result == CELL_NONE || bresult.Distance_To(reference) < fresult.Distance_To(reference)) {
			result = bresult;
		}
	}

	return result;
}

// FUNCTION: GAMEMD 0x00583820
Cell MapClass::Find_Bridge_End_Cell_For_Subzone(Cell const & cell, int subzone_level, int subzone_id)
{
	CellClass * cellptr = &Map[cell];
	if (!cellptr->IsUnderBridge) {
		return(cellptr->CellID);
	}

	FacingType facing = cellptr->IsBridgeEastWest ? FACING_E : FACING_S;
	FacingType reverse = Facing_Sub(facing, FACING_180);

	CellClass * cptr1 = cellptr;
	CellClass * cptr2 = cellptr;

	Cell bridge_start = CELL_NONE;
	Cell bridge_end = CELL_NONE;

	while (true) {
		if (cptr1->IsUnderBridge) {
			CellClass * next = &cptr1->Adjacent_Cell(facing);
			cptr1 = next;
			if (!cptr1->IsUnderBridge && (cptr1->Is_Tile_Bridge() || cptr1->Is_Tile_Train_Bridge()) && cptr1->Land_Type() != LAND_ROCK) {
				bridge_start = cptr1->CellID;
			}
		}
		if (cptr2->IsUnderBridge) {
			cptr2 = &cptr2->Adjacent_Cell(reverse);
			if (!cptr2->IsUnderBridge && (cptr2->Is_Tile_Bridge() || cptr2->Is_Tile_Train_Bridge()) && cptr2->Land_Type() != LAND_ROCK) {
				bridge_end = cptr2->CellID;
			}
		}
		if (!cptr2->IsUnderBridge && !cptr1->IsUnderBridge) {
			break;
		}
	}

	Cell cells[6];
	cells[0] = bridge_start;
	cells[1] = Adjacent_Cell(bridge_start, Facing_Add(facing, FACING_90));
	cells[2] = Adjacent_Cell(bridge_start, Facing_Sub(facing, FACING_90));
	cells[3] = bridge_end;
	cells[4] = bridge_end + AdjacentCell[(facing + FACING_90) & 7];
	cells[5] = bridge_end + AdjacentCell[(facing - FACING_90) & 7];

	for (int i = 0; i < ARRAY_SIZE(cells); i++) {
		Cell c = cells[i];
		if (Map.In_Local_Radar(c, true)) {
			if (Subzone_Of(this, c)->SubzoneID[subzone_level] == subzone_id) {
				return(c);
			}
		}
	}

	return(CELL_NONE);
}


// FUNCTION: GAMEMD 0x00583AD0
int MapClass::Find_Largest_Water_Zone(int * zone)
{
	DynamicVectorClass<int> counts;

	Map.Reset_Local_Iterator();
	CellClass * cptr = Map.Local_Iterate();
	while (cptr != NULL) {
		if (cptr->Passability == PASSABLE_WATER) {
			int id = Get_Cell_Zone(&cptr->CellID, MZONE_WATER, false);
			if (id >= 0) {
				if (id >= counts.Count()) {
					for (int n = id - counts.Count() + 1; n > 0; n--) {
						counts.Add(0);
					}
				}
				counts[id]++;
			}
		}
		cptr = Map.Local_Iterate();
	}

	int best = -1;
	int best_count = 0;
	for (int index = 0; index < counts.Count(); index++) {
		if (counts[index] > best_count) {
			best = index;
			best_count = counts[index];
		}
	}

	*zone = best;
	if (best >= 0) {
		return(counts[best]);
	}
	return(0);
}

// FUNCTION: GAMEMD 0x00583C60
void MapClass::Find_Water_Cells_Around(Cell const * center, int max_radius, int max_cells, MZoneType mzone, int zone, DynamicVectorClass<Cell> * found, int width, int height)
{
	for (int radius = 1; radius <= max_radius; radius++) {
		int negative_radius = -radius;
		for (int offset = negative_radius; offset <= radius; ++offset) {
			Cell candidate = Cell(*center + Cell(radius, offset));
			if (Get_Cell_Zone(&candidate, mzone, false) == zone) {
				if (Is_Area_Shore_Or_Water(Rect(candidate.X, candidate.Y, width, height)))
					found->Add(candidate);
			}
			candidate = Cell(*center + Cell(-radius, offset));
			if (Get_Cell_Zone(&candidate, mzone, false) == zone) {
				if (Is_Area_Shore_Or_Water(Rect(candidate.X, candidate.Y, width, height)))
					found->Add(candidate);
			}
			if (offset != radius && offset != negative_radius) {
				candidate = Cell(*center + Cell(offset, radius));
				if (Get_Cell_Zone(&candidate, mzone, false) == zone) {
					if (Is_Area_Shore_Or_Water(Rect(candidate.X, candidate.Y, width, height)))
						found->Add(candidate);
				}
				candidate = Cell(*center + Cell(offset, negative_radius));
				if (Get_Cell_Zone(&candidate, mzone, false) == zone) {
					if (Is_Area_Shore_Or_Water(Rect(candidate.X, candidate.Y, width, height)))
						found->Add(candidate);
				}
			}
		}
		if (found->Count() > max_cells) return;
	}
}

// FUNCTION: GAMEMD 0x00584030
bool MapClass::Is_Area_Shore_Or_Water(Rect const & rect)
{
	int height = rect.Height;
	int width = rect.Width;
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			int left = rect.X;
			int top = rect.Y;
			int cx = left + x;
			int cy = top + y;
			PassabilityType kind = Map[Cell(cx, cy)].Passability;
			if (kind != PASSABLE_WATER && kind != PASSABLE_BEACH) {
				return(false);
			}
		}
	}
	return(true);
}

static inline unsigned short Cell_Subzone(MapClass *map, Cell const &cell, int layer)
{
	return (Subzone_Of(map, cell)->SubzoneID[layer]);
}

// FUNCTION: GAMEMD 0x005840C0
bool MapClass::Build_Reachable_Subzones(CellClass *cptr, int layer, DynamicVectorClass<unsigned short> &connections,
                                        FootClass const *foot)
{
	static CellClass *_subzone_flood_stack[64];
	static char _subzone_flood_visited[8][8] = {0};
	int dim = 1 << (layer + 1);
	int facing;
	DynamicVectorClass<unsigned short> list;
	list.Clear();
	if (dim > 0) {
		for (facing = 0; facing < dim; facing++) {
			memset(_subzone_flood_visited[facing], 0, dim);
		}
	}
	unsigned short start_subzone = Cell_Subzone(this, cptr->CellID, layer);
	unsigned short other_subzone = 0;
	_subzone_flood_stack[0] = cptr;
	_subzone_flood_visited[(dim - 1) & cptr->CellID.X][(dim - 1) & cptr->CellID.Y] = 1;
	int count = 1;
	int *mzone_table = MZonePassability[foot->TClass->MZone];
	while (true) {
		facing = FACING_N;
		count--;
		CellClass **slot = &_subzone_flood_stack[count];
		CellClass *cur = *slot;
		while (true) {
			CellClass *adj = &cur->Adjacent_Cell((FacingType)facing);
			int ax = (dim - 1) & adj->CellID.X;
			int ay = (dim - 1) & adj->CellID.Y;
			unsigned short adj_subzone = Cell_Subzone(this, adj->CellID, layer);
			if (foot->Can_Enter_Cell(adj, (FacingType)facing, adj->Height, NULL, true) == MOVE_OK ||
			    mzone_table[adj->Passability] != TRAVERSAL_PASSABLE) {
				if (adj_subzone == start_subzone) {
					if (!_subzone_flood_visited[ax][ay]) {
						_subzone_flood_visited[ax][ay]++;
						_subzone_flood_stack[count] = adj;
						count++;
					}
				} else if (adj_subzone != other_subzone) {
					if (adj_subzone != 0) {
						other_subzone = adj_subzone;
						int j;
						for (j = list.Count() - 1; j >= 0; j--) {
							if (list[j] == adj_subzone) {
								break;
							}
						}
						if (j == -1) {
							list.Add(adj_subzone);
						}
					}
				}
			}
			facing++;
			if (facing >= FACING_COUNT) {
				break;
			}
		}
		if (count <= 0) {
			break;
		}
	}
	int x = cptr->CellID.X;
	int y = cptr->CellID.Y;
	int bx = (dim - 1) & x;
	int by = (dim - 1) & y;
	for (facing = 0; facing < dim; facing++) {
		for (int col = 0; col < dim; col++) {
			Cell c = Cell(bx, by) + cptr->CellID;
			if (In_Local_Radar(c, true)) {
				if (start_subzone == (unsigned short)Subzone_Of(this, c)->SubzoneID[layer] &&
				    !_subzone_flood_visited[facing][col]) {
					return true;
				}
			}
		}
	}
	DynamicVectorClass<SubzoneConnectionStruct> &track = SubzoneTracking[layer][start_subzone].Connections;
	SubzoneConnectionStruct *vec = &track[0];
	for (int i = track.Count() - 1; i >= 0; i--) {
		SubzoneConnectionStruct &conn = vec[i];
		int sub = conn.SubzoneID;
		int j;
		for (j = list.Count() - 1; j >= 0; j--) {
			if (list[j] == sub) {
				break;
			}
		}
		if (j == -1) {
			connections.Add(sub);
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00584550
void MapClass::Update_Cell_Subzones(Cell const & cell)
{
	if (In_Local_Radar(cell, true)) {

		int y;
		int x;
		for (int subzone = SUBZONE_COUNT-1; subzone >= 0; subzone--) {

			int size = 1 << (subzone + 1);
			Rect bounds = Rect(Point2D(cell.X - cell.X % size, cell.Y - cell.Y % size), size, size);

			DynamicVectorClass<unsigned short> collected;
			SUBZONE_CONNECTION_HASH_SET * set = SubzoneConnectionHashTable[subzone];
			set->Clear();

			DynamicVectorClass<SubzoneTrackingStruct> * track = &SubzoneTracking[subzone];

			for (y = bounds.Y; y < bounds.Y + bounds.Height; y++) {
				for (x = bounds.X; x < bounds.Width + bounds.X; x++) {
					CellSubzoneStruct * subptr = Subzone_Of(this, Cell(x, y));
					unsigned short subid = subptr->SubzoneID[subzone];
					if (subid != 0) {
						int found;
						for (found = collected.Count() - 1; found >= 0; found--) {
							if (collected[found] == subid) {
								break;
							}
						}
						if (found == -1) {
							collected.Add(subid);
						}
					}
					subptr->SubzoneID[subzone] = 0;
					subptr->ZoneID = Zone_Of(this, Cell(x, y))->ZoneID;
				}
			}

			for (y = collected.Count() - 1; y >= 0; y--) {
				unsigned short subid = collected[y];
				SubzoneTrackingStruct * entry = &SubzoneTracking[subzone][subid];
				for (x = entry->Connections.Count() - 1; x >= 0; x--) {
					SubzoneTrackingStruct * neighbor = &SubzoneTracking[subzone][entry->Connections[x].SubzoneID];
					int j;
					for (j = neighbor->Connections.Count() - 1; j >= 0; j--) {
						if (neighbor->Connections[j].SubzoneID == subid) {
							neighbor->Connections.Delete_Index(j);
							break;
						}
					}
				}
				entry->Connections.Clear();
			}

			int entry_count = SubzoneTrackingEntryCount[subzone];
			for (y = bounds.Y; y < bounds.Y + bounds.Height; y++) {
				for (x = bounds.X; x < bounds.Width + bounds.X; x++) {

					if (In_Local_Radar(Cell(x, y), true)) {

						CellSubzoneStruct * subptr = Subzone_Of(this, Cell(x, y));
						int passability = Zone_Of(this, Cell(x, y))->Passability;
						if (passability != PASSABLE_OUTSIDE && subptr->SubzoneID[subzone] == 0) {

							Cell seed(x, y);
							Subzone_Span(subptr, subzone, entry_count, bounds, seed);

							track->Add(SubzoneTrackingStruct());

							SubzoneTrackingStruct * added = &(*track)[entry_count];
							int parent;
							if (subzone == SUBZONE_COUNT-1) {
								parent = 0;
							} else {
								parent = subptr->SubzoneID[subzone + 1];
							}
							added->ParentSubzoneID = (unsigned short)parent;
							added->Passability = (PassabilityType)passability;
							added->Connections.Set_Growth_Step(16);
							added->ThreatRegion = Cell_Region(Cell(x, y));

							entry_count++;
							if (entry_count == 0) {
								Reset_All_Subzones();
								return;
							}
						}
					}
				}
			}
			SubzoneTrackingEntryCount[subzone] = entry_count;

			for (int connection_index = ZoneConnections.Count() - 1; connection_index >= 0; connection_index--) {
				ZoneConnectionClass & connection = ZoneConnections[connection_index];
				if (bounds.Is_Point_Within(Point2D(connection.From.X, connection.From.Y))
					|| bounds.Is_Point_Within(Point2D(connection.To.X, connection.To.Y))) {
					if (connection.IsPassable) {
						Register_Zone_Connection_Entries(connection, subzone);
					}
				}
			}

			for (int bucket_index = 0; bucket_index < 256; bucket_index++) {
				SUBZONE_CONNECTION_HASH_SET::BucketType & bucket = set->Buckets[bucket_index];
				if (bucket.Count() > 0) {
					SUBZONE_CONNECTION_HASH_SET::ObjectType * object = &bucket[0];
					for (int index = bucket.Count(); index > 0; index--) {
						unsigned packed = object->Value.SubzoneID;
						WORD low = LOWORD(packed);
						WORD high = HIWORD(packed);
						bool costly = object->Value.IsCrossBlock;

						SubzoneConnectionStruct conn(high);
						conn.IsCrossBlock = costly;
						(*track)[low].Connections.Add(conn);

						SubzoneConnectionStruct conn2(low);
						conn2.IsCrossBlock = costly;
						(*track)[high].Connections.Add(conn2);

						object++;
					}
				}
			}
		}

		Rect block(cell.X - cell.X % 8, cell.Y - cell.Y % 8, 8, 8);
		for (y = block.Y; y < block.Y + block.Height; y++) {
			for (x = block.X; x < block.Width + block.X; x++) {
				Cell probe(x, y);
				if (In_Local_Radar(probe, true)) {
					CellSubzoneStruct * subptr = Subzone_Of(this, Cell(x, y));
					for (int level = 0; level < SUBZONE_COUNT-1; level++) {
						SubzoneTracking[level][subptr->SubzoneID[level]].ParentSubzoneID = subptr->SubzoneID[level + 1];
					}
				}
			}
		}
		Search.Reset();
	}
}

// FUNCTION: GAMEMD 0x00584E50
void MapClass::Unregister_Subzone_Connection(ZoneConnectionClass * connection)
{
	Cell from = connection->From;
	Cell to = connection->To;

	CellClass * from_cptr = &Map[from];
	Cell none = CELL_NONE;
	Cell from_adj1 = none;
	Cell from_adj2 = none;
	Cell to_adj1 = none;
	Cell to_adj2 = none;

	if (from_cptr->Is_Tile_Bridge() || from_cptr->Is_Tile_Train_Bridge()) {
		int faceindex;
		if (from_cptr->Is_Tile_Bridge()) {
			faceindex = from_cptr->ITType - IsometricTileTypeClass::BridgeSet;
		} else {
			faceindex = from_cptr->ITType - IsometricTileTypeClass::TrainBridgeSet;
		}
		FacingType facing = BridgeSideFacings[faceindex];
		from_adj1 = Adjacent_Cell(from, facing);
		from_adj2 = Adjacent_Cell(from, Facing_Sub(facing, FACING_180));
		to_adj1 = Adjacent_Cell(to, facing);
		to_adj2 = Adjacent_Cell(to, Facing_Sub(facing, FACING_180));
	}

	int sidx1;
	int sidx2;
	for (int i = 0; i < ARRAY_SIZE(SubzoneTracking); i++) {
		sidx1 = Subzone_Of(this, from)->SubzoneID[i];
		sidx2 = Subzone_Of(this, to)->SubzoneID[i];

		SubzoneTracking[i][sidx1].Connections.Delete(SubzoneConnectionStruct(sidx2));

		SubzoneTracking[i][sidx2].Connections.Delete(SubzoneConnectionStruct(sidx1));

		sidx1 = Subzone_Of(this, from_adj1)->SubzoneID[i];
		sidx2 = Subzone_Of(this, to_adj1)->SubzoneID[i];

		SubzoneTracking[i][sidx1].Connections.Delete(SubzoneConnectionStruct(sidx2));

		SubzoneTracking[i][sidx2].Connections.Delete(SubzoneConnectionStruct(sidx1));

		sidx1 = Subzone_Of(this, from_adj2)->SubzoneID[i];
		sidx2 = Subzone_Of(this, to_adj2)->SubzoneID[i];

		SubzoneTracking[i][sidx1].Connections.Delete(SubzoneConnectionStruct(sidx2));

		SubzoneTracking[i][sidx2].Connections.Delete(SubzoneConnectionStruct(sidx1));
	}
}

// FUNCTION: GAMEMD 0x005851B0
void MapClass::Register_Subzone_Connection(ZoneConnectionClass * connection)
{
	Cell from = connection->From;
	Cell to = connection->To;

	CellClass * from_cptr = &Map[from];
	Cell from_adj1;
	Cell from_adj2;
	Cell to_adj1;
	Cell to_adj2 = CELL_NONE;

	if (from_cptr->Is_Tile_Bridge() || from_cptr->Is_Tile_Train_Bridge()) {
		int faceindex;
		if (from_cptr->Is_Tile_Bridge()) {
			faceindex = from_cptr->ITType - IsometricTileTypeClass::BridgeSet;
		} else {
			faceindex = from_cptr->ITType - IsometricTileTypeClass::TrainBridgeSet;
		}
		FacingType facing = BridgeSideFacings[faceindex];
		from_adj1 = Adjacent_Cell(from, facing);
		from_adj2 = Adjacent_Cell(from, Facing_Sub(facing, FACING_180));
		to_adj1 = Adjacent_Cell(to, facing);
		to_adj2 = Adjacent_Cell(to, Facing_Sub(facing, FACING_180));
	}

	int sidx1;
	int sidx2;
	for (int i = 0; i < ARRAY_SIZE(SubzoneTracking); i++) {
		sidx1 = Subzone_Of(this, from)->SubzoneID[i];
		sidx2 = Subzone_Of(this, to)->SubzoneID[i];

		SubzoneTracking[i][sidx1].Connections.Add(SubzoneConnectionStruct(sidx2));

		SubzoneTracking[i][sidx2].Connections.Add(SubzoneConnectionStruct(sidx1));

		sidx1 = Subzone_Of(this, from_adj1)->SubzoneID[i];
		sidx2 = Subzone_Of(this, to_adj1)->SubzoneID[i];

		SubzoneTracking[i][sidx1].Connections.Add(SubzoneConnectionStruct(sidx2));

		SubzoneTracking[i][sidx2].Connections.Add(SubzoneConnectionStruct(sidx1));

		sidx1 = Subzone_Of(this, from_adj2)->SubzoneID[i];
		sidx2 = Subzone_Of(this, to_adj2)->SubzoneID[i];

		SubzoneTracking[i][sidx1].Connections.Add(SubzoneConnectionStruct(sidx2));

		SubzoneTracking[i][sidx2].Connections.Add(SubzoneConnectionStruct(sidx1));
	}
}

// FUNCTION: GAMEMD 0x005855A0
void MapClass::Initialize_Wall_Ownership(void)
{
	Reset_Iterator();
	CellClass * cellptr = MapClass::Iterate();

	while (cellptr != NULL) {
		if (cellptr->Overlay != OVERLAY_NONE) {
			if (OverlayTypes[cellptr->Overlay]->IsWall) {
				int bestindex = -1;
				int index = 0;
				int bestdist = 0x7FFFFFFF;

				for (index = 0; index < Buildings.Count(); index++) {
					BuildingClass * bptr = Buildings[index];
					int dist = bptr->Distance(cellptr);
					if (bptr->IsActive && bptr->IsDown && bptr->House->Class->IsWallOwner) {
						if (bestindex == -1 || dist < bestdist) {
							bestdist = dist;
							bestindex = index;
						}
					}
				}

				if (bestindex != -1) {
					cellptr->Owner = Buildings[bestindex]->House->HeapID;
				}
			}
		}
		cellptr = Iterate();
	}
}

// FUNCTION: GAMEMD 0x005856B0
bool MapClass::Rebuild_Shores_At(Cell const & origin)
{
	Map.Set_Cursor_Shape(NULL);

	bool is_temp_data = false;
	if (RMGCellData == NULL) {
		RMGCellData = new MapRegionClass::CellData[MapCellStride * MapCellStride];
		is_temp_data = true;
	}

	int r = MapCellStride;
	int s = r * r;
	for (int i = 0; i < s; i++) {
		MapRegionClass::Get_Cell_Data(i).InFillReach = true;
		MapRegionClass::Get_Cell_Data(i).WaterMask = -1;
	}

	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	bool expanded = true;
	while (cptr != NULL && expanded) {
		expanded = Expand_Water(cptr, 0, false);
		cptr = Map.Iterate();
	}

	Map.Reset_Iterator();
	cptr = Map.Iterate();
	while (cptr != NULL && expanded) {
		Prune_Water(cptr, 0, false);
		cptr = Map.Iterate();
	}

	Mark_Fill_Area(origin, true);

	Map.Reset_Iterator();
	cptr = Map.Iterate();
	while (cptr != NULL && expanded) {
		expanded = Place_Shore(cptr, 1, 0, false);
		cptr = Map.Iterate();
	}

	Map.Reset_Iterator();
	cptr = Map.Iterate();
	while (cptr != NULL && expanded) {
		expanded = Place_Shore(cptr, 2, 0, false);
		cptr = Map.Iterate();
	}

	ObjectClass * obj = Map.PendingObjectPtr;
	Map.PendingObject = NULL;
	if (obj) {
		delete obj;
		Map.PendingObjectPtr = NULL;
	}

	for (int j = 0; j < s; j++) {
		MapRegionClass::Get_Cell_Data(j).InFillReach = true;
	}

	if (is_temp_data) {
		delete [] RMGCellData;
		RMGCellData = NULL;
	}

	return(expanded);
}

static inline void Init_Fill_Cells(DynamicVectorClass<Cell> & cells, int growth)
{
	cells.DynamicVectorClass<Cell>::Clear();
	cells.Set_Growth_Step(growth);
}

// FUNCTION: GAMEMD 0x00585930
void MapClass::Mark_Fill_Area(Cell const & origin, bool on_water)
{
	DynamicVectorClass<Cell> region_cells;
	Init_Fill_Cells(region_cells, 100);

	DynamicVectorClass<Cell> frontier_cells;
	Init_Fill_Cells(frontier_cells, 1000);

	for (int i = MapCellStride * MapCellStride - 1; i >= 0; i--) {
		MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(i);
		data.InFillArea = false;
		data.InFillReach = false;
	}

	frontier_cells.Add(origin);
	region_cells.Add(origin);

	if (In_Radar(origin)) {
		MapRegionClass::Get_Cell_Data(origin).InFillArea = true;
	}

	int height = Map[origin].Height;

	while (frontier_cells.Count()) {
		Cell cell = frontier_cells[frontier_cells.Count() - 1];
		frontier_cells.Delete_Index(frontier_cells.Count() - 1);

		for (int dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
			Cell adjacent = Adjacent_Cell(cell, (FacingType)dir);
			if (In_Radar(adjacent)) {
				MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(adjacent);
				CellClass * adjptr = &Map[adjacent];
				if (!data.InFillArea) {
					if (on_water && adjptr->Is_Tile_With_Water() || !on_water && adjptr->Height == height && adjptr->Is_Tile_Clear()) {
						frontier_cells.Add(adjacent);
						region_cells.Add(adjacent);
						data.InFillArea = true;
					}
				}
			}
		}
	}

	for (int j = 0; j < region_cells.Count(); j++) {
		Cell cell = region_cells[j];
		for (int y = cell.Y - 1; y < cell.Y + 2; y++) {
			for (int x = cell.X - 1; x < cell.X + 2; x++) {
				Cell influence(x, y);
				if (In_Radar(influence)) {
					MapRegionClass::Get_Cell_Data(Cell(x, y)).InFillReach = true;
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00585D00
bool MapClass::Rebuild_Cliffs_At(Cell const & cell)
{
	int s = MapCellStride * MapCellStride;
	bool expanded = true;

	bool is_temp_data = false;
	if (RMGCellData == NULL) {
		RMGCellData = new MapRegionClass::CellData[s];
		is_temp_data = true;
	} else {
		for (int i = 0; i < s; i++) {
			MapRegionClass::Get_Cell_Data(i).InFillReach = true;
		}
	}

	Map.Set_Cursor_Shape(NULL);

	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr != NULL && expanded) {
		expanded = Expand_High_Ground(cptr, 0);
		cptr = Map.Iterate();
	}

	Mark_Fill_Area(cell, false);

	Map.Reset_Iterator();
	cptr = Map.Iterate();
	while (cptr != NULL && expanded) {
		if (cptr->Ramp == RAMP_NONE && cptr->Is_Tile_Clear()) {
			expanded = Place_Cliff(cptr, 0);
		}
		cptr = Map.Iterate();
	}

	ObjectClass * obj = Map.PendingObjectPtr;
	Map.PendingObject = NULL;
	if (obj) {
		delete obj;
		Map.PendingObjectPtr = NULL;
	}

	for (int i = 0; i < s; i++) {
		MapRegionClass::Get_Cell_Data(i).InFillReach = true;
	}

	if (is_temp_data) {
		delete [] RMGCellData;
		RMGCellData = NULL;
	}

	return(expanded);
}

// SYNTHETIC: GAMEMD 0x00585EE0 SYMBOL
// _$E245
Cell RegionQuadrantOffsets[4] = {
	Cell(0, 0), Cell(REGION_WIDTH, 0), Cell(0, REGION_HEIGHT), Cell(REGION_WIDTH, REGION_HEIGHT),
};

// FUNCTION: GAMEMD 0x00585F40
int MapClass::Region_Threat(HouseClass * house, int level, int from_subzone, int to_subzone)
{
	switch (level) {
		default:
			break;

		case 0:
			return(0);

		case 1:
			return(house->Regions[Map.SubzoneTracking[level][to_subzone].ThreatRegion].Threat_Value());

		case 2: {
			int from_region = Map.SubzoneTracking[level][from_subzone].ThreatRegion;
			int index = from_region - 1;
			int col = index % MAP_REGION_WIDTH;
			int row = (from_region - col) / MAP_REGION_HEIGHT;
			int from_x = REGION_WIDTH * col;
			int from_y = REGION_HEIGHT * (row - 1);

			short from_block_x = from_x - (from_x / REGION_WIDTH % 2 != 0);
			short from_block_y = from_y - (from_y / REGION_HEIGHT % 2 != 0);

			int to_region = Map.SubzoneTracking[level][to_subzone].ThreatRegion;
			index = to_region - 1;
			col = index % MAP_REGION_WIDTH;
			row = (to_region - col) / MAP_REGION_HEIGHT;
			int to_x = REGION_WIDTH * col;
			int to_y = REGION_HEIGHT * (row - 1);

			short to_block_x = to_x - (to_x / REGION_WIDTH % 2 != 0);
			short to_block_y = to_y - (to_y / REGION_HEIGHT % 2 != 0);

			if (from_block_x == to_block_x && from_block_y == to_block_y) {
				return((house->Regions[Cell_Region(Cell(from_x, from_y))].Threat_Value() + house->Regions[Cell_Region(Cell(to_x, to_y))].Threat_Value()) >> 1);
			}

			int facing;
			if (to_block_x > from_block_x) {
				if (to_block_y > from_block_y) {
					facing = FACING_SE;
				} else if (to_block_y >= from_block_y) {
					facing = FACING_E;
				} else {
					facing = FACING_NE;
				}
			} else if (to_block_x < from_block_x) {
				if (to_block_y > from_block_y) {
					facing = FACING_SW;
				} else if (to_block_y >= from_block_y) {
					facing = FACING_W;
				} else {
					facing = FACING_NW;
				}
			} else if (to_block_y > from_block_y) {
				facing = FACING_S;
			} else {
				facing = FACING_N;
			}

			Cell from_cell(from_block_x, from_block_y);
			Cell to_cell(to_block_x, to_block_y);
			int from_threat1 = house->Regions[Cell_Region(RegionQuadrantOffsets[FromRegionQuadrants[facing][0]] + from_cell)].Threat_Value();
			int from_threat2 = house->Regions[Cell_Region(RegionQuadrantOffsets[FromRegionQuadrants[facing][1]] + from_cell)].Threat_Value();
			int from_threat = from_threat1;
			if (from_threat1 >= from_threat2) {
				from_threat = from_threat2;
			}

			int to_threat1 = house->Regions[Cell_Region(RegionQuadrantOffsets[ToRegionQuadrants[facing][0]] + to_cell)].Threat_Value();
			int to_threat2 = house->Regions[Cell_Region(RegionQuadrantOffsets[ToRegionQuadrants[facing][1]] + to_cell)].Threat_Value();
			if (to_threat1 >= to_threat2) {
				to_threat1 = to_threat2;
			}

			return((to_threat1 + from_threat) >> 1);
		}
	}
	return(0);
}

// FUNCTION: GAMEMD 0x005862C0
bool MapClass::Is_Something_Nearby(Cell const & cell, int radius)
{
	for (int y = cell.Y - radius; y <= cell.Y + radius; y++) {
		for (int x = cell.X - radius; x <= cell.X + radius; x++) {
			CellClass * cptr = &Map[Cell(x,y)];
			if (cptr->Cell_Occupier() != NULL) {
				return(true);
			}
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00586360
bool MapClass::Is_Shrouded(Coord const & coord)
{
	int level_height = coord.Z / LEVEL_LEPTON_H;
	if ((level_height & 1) != 0) {
		int offset = level_height / 2 + 1;
		Cell cell = coord.As_Cell();
		CellClass * cptr = &Map[Cell(cell.X - offset, cell.Y - offset)];
		if (cptr->IsMapped) {
			return(false);
		}
		cptr = &cptr->Adjacent_Cell(FACING_SE);
		if (!cptr->IsMapped) {
			return(true);
		}
	} else {
		int offset = level_height / 2;
		Cell cell = coord.As_Cell();
		CellClass * cptr = &Map[Cell(cell.X - offset, cell.Y - offset)];
		if (!cptr->IsMapped) {
			return(true);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005864A0
bool MapClass::Is_Under_Fog(Coord const & coord)
{
	CellClass * cptr;
	int level_height = coord.Z / LEVEL_LEPTON_H;
	if ((level_height & 1) != 0) {
		int offset = level_height / 2 + 1;
		Cell cell = coord.As_Cell();
		cptr = &Map[Cell(cell.X - offset, cell.Y - offset)];
		if ((int)cptr->AlliedGapsCoveringThisCell <= 0) {
			goto not_fogged;
		}
		cptr = &cptr->Adjacent_Cell(FACING_SE);
	} else {
		int offset = level_height / 2;
		Cell cell = coord.As_Cell();
		cptr = &Map[Cell(cell.X - offset, cell.Y - offset)];
	}
	if ((int)cptr->AlliedGapsCoveringThisCell > 0) {
		return(true);
	}
not_fogged:
	return(false);
}

// FUNCTION: GAMEMD 0x005865E0
bool MapClass::Is_Fogged(Coord const & coord)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005865F0
void MapClass::Reveal_Nearby_Technos(CellClass * cptr, HouseClass * house, bool onradar)
{
	Cell cell = cptr->CellID;

	for (int i = 1; i < 15; i += 2) {
		CellClass * cellptr = &Map[cell];
		int cell_height = cellptr->Height;
		if (cell_height >= i - 2 && cell_height <= i) {
			if (onradar) {
				Map.Radar_Cell(cellptr->CellID);
			}
			TechnoClass * t = cellptr->Cell_Techno();
			if (t != NULL) {
				t->Revealed(house);
			}
		}
		cell += Cell(1,1);
	}
}

// FUNCTION: GAMEMD 0x005866C0
void MapClass::Init_Fog_System(void)
{
	Reset_Iterator();
	CellClass * cellptr = Iterate();
	while (cellptr != NULL) {
		if (!cellptr->IsFogMapped) {
			cellptr->Fog_Cell();
		}
		cellptr = Iterate();
	}
}

// FUNCTION: GAMEMD 0x00586720
void MapClass::Deinit_Fog_System(void)
{
	Reset_Iterator();
	CellClass * cellptr = Iterate();
	while (cellptr != NULL) {
		cellptr->Unfog_Cell();
		cellptr = Iterate();
	}
}

// FUNCTION: GAMEMD 0x00586780
bool MapClass::Is_Area_Available(Rect const & rect, int house)
{
	int mask = (house != HOUSE_NONE) ? (1 << house) : 0;
	for (int x = rect.X; x < rect.X + rect.Width; x++) {
		for (int y = rect.Y; y < rect.Y + rect.Height; y++) {
			CellClass * cptr = &Map[Cell(x,y)];
			if (cptr->Cell_Terrain() != NULL || (cptr->OccupiedBy & mask) || cptr->Overlay != OVERLAY_NONE || cptr->Passability != PASSABLE_LAND || cptr->Ramp != RAMP_NONE || cptr->Cell_Building() != NULL) {
				return(false);
			}
		}
	}
	return(In_Local_Radar(rect));
}

// FUNCTION: GAMEMD 0x005868A0
void MapClass::Recalc_Cells_In_Rect(Rect const & rect)
{
	DynamicVectorClass<Cell> cells;
	for (int x = rect.X; x < rect.X + rect.Width; x++) {
		for (int y = rect.Y; y < rect.Y + rect.Height; y++) {
			cells.Add(Cell(x,y));
		}
	}
	Recalc_Cells_In_List(cells);
}

// FUNCTION: GAMEMD 0x00586990
void MapClass::Recalc_Cells_In_List(DynamicVectorClass<Cell> const & vec)
{
	int i;
	for (i = vec.Count() - 1; i >= 0; i--) {
		if (In_Local_Radar(vec[i])) {
			CellSubzones[Get_Cell_Zone_Index(vec[i])].SubzoneID[0] = 0;
			CellClass * cptr = &Map[vec[i]];
			cptr->Recalc_Attributes();
		}
	}
	for (i = vec.Count() - 1; i >= 0; i--) {
		Cell cell = vec[i];
		if (In_Local_Radar(cell)) {
			if (CellSubzones[Get_Cell_Zone_Index(cell)].SubzoneID[0] == 0) {
				Update_Cell_Subzones(cell);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00586AC0
Cell MapClass::Closest_Edge_Cell(Cell const & cell, bool inset)
{
	Point2D coord(cell.X, cell.Y);
	Point2D point = Cell_To_PlayRect_Point(coord);
	int local_x = point.X - LocalRect.X;
	int local_y = point.Y - LocalRect.Y;
	point = Point2D(local_x, local_y);

	int y = point.Y - LocalRect.Height / 2;
	int x = point.X - LocalRect.Width / 2;

	if (abs(x) < abs(y)) {
		if (point.X < LocalRect.Width / 2) {
			point.X = inset ? 1 : 0;
		} else {
			point.X = inset ? LocalRect.Width - 1 : LocalRect.Width;
		}
	} else {
		if (point.Y < LocalRect.Height / 2) {
			point.Y = inset ? 1 : 0;
		} else {
			point.Y = inset ? LocalRect.Height - 1 : LocalRect.Height;
		}
	}

	point = LocalRect_To_Cell_Point(point);
	return(Cell(point.X, point.Y));
}


// FUNCTION: GAMEMD 0x00586BF0
void MapClass::Set_WasUnderBridge_Flags(void)
{
	for (int index = ZoneConnections.Count() - 1; index >= 0; index--) {
		ZoneConnectionClass * con = &ZoneConnections[index];

		if (con->Type == 0 && !con->IsPassable) {
			if (con->From.X == con->To.X) {
				FacingType facing = con->From.Y < con->To.Y ? FACING_S : FACING_N;
				Cell cell = Adjacent_Cell(con->From, facing);
				while (cell != con->To) {
					if (!Map[cell].IsUnderBridge) {
						for (int offset = -2; offset <= 1; offset++) {
							CellClass & cptr = Map[cell + Cell(offset, 0)];
							cptr.IsBridgeEastWest = false;
							cptr.WasUnderBridge = true;
						}
					}
					cell = Adjacent_Cell(cell, facing);
				}
			} else {
				FacingType facing = con->From.X < con->To.X ? FACING_E : FACING_W;
				Cell cell = Adjacent_Cell(con->From, facing);
				while (cell != con->To) {
					if (!Map[cell].IsUnderBridge) {
						for (int offset = -2; offset <= 1; offset++) {
							CellClass & cptr = Map[cell + Cell(0, offset)];
							cptr.IsBridgeEastWest = true;
							cptr.WasUnderBridge = true;
						}
					}
					cell = Adjacent_Cell(cell, facing);
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00586E50
Cell MapClass::Clip_To_Map(Cell const & cell)
{
	int x = cell.X;
	int y = cell.Y;

	if (x - y >= 2 * (LocalRect.X + LocalRect.Width) - PlayRect.Width) {
		int tmp = (x + PlayRect.Width + 2 * (1 - LocalRect.X - LocalRect.Width) - y);
		x -= tmp / 2;
		y += tmp / 2;
	} else if (y - x >= PlayRect.Width - 2 * LocalRect.X) {
		int tmp = (y + 2 * LocalRect.X + 2 - PlayRect.Width - x);
		y -= tmp / 2;
		x += tmp / 2;
	}

	CellClass *cptr = &Map[Cell(x,y)];
	int cell_height = cptr->Height;
	int ramp = cptr->Ramp;

	if (ramp != 0) {
		if (x + y < cell_height + PlayRect.Width + 2 * LocalRect.Y + 4) {
			cell_height++;
		}
	}

	if (x + y <= cell_height + PlayRect.Width + 2 * LocalRect.Y) {
		do {
			x++;
			y++;
		} while (!In_Local_Radar(Cell(x,y)));
	} else if (x + y > cell_height + PlayRect.Width + 2 * (LocalRect.Y + LocalRect.Height) + 2) {
		do {
			x--;
			y--;
		} while (!In_Local_Radar(Cell(x,y)));
	}

	return(Cell(x,y));
}

// FUNCTION: GAMEMD 0x00586FC0
Cell MapClass::Closest_Passable_Cell(Cell const & tarcell, Cell const & objcell)
{
	Cell best_cell = CELL_NONE;
	double best_dist = 10000.0;
	CellClass *cptr = &Map[tarcell];

	if (cptr->ITType < ISOTILE_FIRST) {
		return(tarcell);
	}

	IsometricTileTypeClass *iptr = IsometricTileTypes[cptr->ITType];
	IsoTileSet *set = (IsoTileSet*)iptr->Get_Image_Data();

	int w = iptr->Width;
	int h = iptr->Height;
	int s = cptr->SubTile;

	Cell d = tarcell - Cell(s % w, s / w);

	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			Cell cell = d + Cell(x, y);
			if (set->Fetch_Record_Pointer_Unsafe(x + y * iptr->Width) != NULL && In_Local_Radar(cell)) {
				int xdiff = cell.X - objcell.X;
				int ydiff = cell.Y - objcell.Y;
				double dist = fastmath::sqrt(double(xdiff * xdiff + ydiff * ydiff));
				if (dist < best_dist) {
					best_dist = dist;
					best_cell = cell;
				}
			}
		}
	}

	return(best_cell);
}

// FUNCTION: GAMEMD 0x00587180
bool MapClass::Damage_Bridge(Cell const & cell)
{
	bool result = false;
	PendingBridgeCells.Clear();
	CellClass *cptr = &Map[cell];

	if (cptr->Overlay >= OVERLAY_LOWBRIDGE_01 && cptr->Overlay <= OVERLAY_LOWBRIDGE_26) {
		result = Damage_Low_Bridge(cell);
	} else if (cptr->Overlay >= OVERLAY_LOWBRIDGE2_01 && cptr->Overlay <= OVERLAY_LOWBRIDGE2_26) {
		result = Damage_Low_Bridge2(cell);
	} else {
		IsometricTileType ittype = IsometricTileType(cptr->ITType - IsometricTileTypeClass::BridgeSet + 1);
		CellClass * bcptr = cptr->Get_Bridge_Deck_CellClass();

		if (
			(bcptr != NULL && (bcptr->Overlay == OVERLAY_BRIDGE1 || bcptr->Overlay == OVERLAY_BRIDGE2)) ||
			(
				ittype == IsometricTileTypeClass::BridgeMiddle1 + 0 ||
				ittype == IsometricTileTypeClass::BridgeMiddle1 + 1 ||
				ittype == IsometricTileTypeClass::BridgeMiddle1 + 2 ||
				ittype == IsometricTileTypeClass::BridgeMiddle1 + 3 ||
				ittype == IsometricTileTypeClass::BridgeMiddle2 + 0 ||
				ittype == IsometricTileTypeClass::BridgeMiddle2 + 1 ||
				ittype == IsometricTileTypeClass::BridgeMiddle2 + 2 ||
				ittype == IsometricTileTypeClass::BridgeMiddle2 + 3
			)
		) {
			result = Damage_High_Bridge(cell);
		} else {
			ittype = IsometricTileType(cptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1);
			if (
				(bcptr != NULL && (bcptr->Overlay == OVERLAY_BRIDGEHEAD21 || bcptr->Overlay == OVERLAY_BRIDGEHEAD22)) ||
				(
					ittype == IsometricTileTypeClass::BridgeMiddle1 + 0 ||
					ittype == IsometricTileTypeClass::BridgeMiddle1 + 1 ||
					ittype == IsometricTileTypeClass::BridgeMiddle1 + 2 ||
					ittype == IsometricTileTypeClass::BridgeMiddle1 + 3 ||
					ittype == IsometricTileTypeClass::BridgeMiddle2 + 0 ||
					ittype == IsometricTileTypeClass::BridgeMiddle2 + 1 ||
					ittype == IsometricTileTypeClass::BridgeMiddle2 + 2 ||
					ittype == IsometricTileTypeClass::BridgeMiddle2 + 3
				)
			) {
				result = Damage_Train_Bridge(cell);
			}
		}
	}

	for (int i = 0; i < PendingBridgeCells.Count(); i++) {
		Map[PendingBridgeCells[i]].On_Bridge_Collapse();
	}

	PendingBridgeCells.Clear();
	return(result);
}

// FUNCTION: GAMEMD 0x00587410
bool MapClass::Can_Repair_Bridge(Cell const & cell)
{
	static short _entry_x[] = {
		1, 1, 0, 2, 2, 2, 0, 0,
		0, 0, 0, 2, 2, 2, 2, 2
	};
	static short _entry_y[] = {
		2, 2, 2, 1, 1, 0, 2, 2,
		2, 2, 2, 0, 0, 0, 0, 0
	};
	static FacingType _entry_facings[] = {
		FACING_E,    FACING_E,    FACING_W,    FACING_S,    FACING_S,    FACING_N,    FACING_NONE, FACING_NONE,
		FACING_NONE, FACING_NONE, FACING_NONE, FACING_NONE, FACING_NONE, FACING_NONE, FACING_NONE, FACING_NONE
	};

	bool found = false;
	bool concrete = false;
	CellClass * cellptr = NULL;
	int offset = -1;

	for (int y = -2; y < 3; y++) {
		for (int x = -2; x < 3; x++) {
			int ittype = Map[Cell(Cell(x, y) + cell)].ITType;

			if (ittype >= IsometricTileTypeClass::TrainBridgeSet && ittype < IsometricTileTypeClass::TrainBridgeSet + ARRAY_SIZE(_entry_facings)) {
				found = true;
				cellptr = &Map[Cell(Cell(x, y) + cell)];
				offset = ittype - IsometricTileTypeClass::TrainBridgeSet;
			} else if (ittype >= IsometricTileTypeClass::BridgeSet && ittype < IsometricTileTypeClass::BridgeSet + ARRAY_SIZE(_entry_facings)) {
				found = true;
				cellptr = &Map[Cell(Cell(x, y) + cell)];
				offset = ittype - IsometricTileTypeClass::BridgeSet;
			} else if (Is_Low_Bridge(Cell(x, y) + cell)) {
				found = false;
				concrete = false;
				cellptr = &Map[Cell(Cell(x, y) + cell)];
			} else if (Is_Low_Bridge2(Cell(x, y) + cell)) {
				found = false;
				concrete = true;
				cellptr = &Map[Cell(Cell(x, y) + cell)];
			}
		}
	}

	if (found) {
		IsometricTileTypeClass * isotype = IsometricTileTypes[cellptr->ITType];
		Cell topleft = cellptr->CellID - Cell(cellptr->SubTile % isotype->Width, cellptr->SubTile / isotype->Width);
		Cell search = Cell(_entry_x[offset], _entry_y[offset]) + topleft;
		FacingType dir = _entry_facings[offset];

		if (dir != FACING_NONE) {
			Cell entry = search;
			bool broken = false;
			while (!broken) {
				int index = Zone_Connection_Index(search, 3, 0);
				if (index < 0) {
					break;
				}
				if (!ZoneConnections[index].IsPassable) {
					broken = true;
				}
				if (!broken) {
					ZoneConnectionClass * con = &ZoneConnections[index];
					if (con->From == entry) {
						entry = con->To;
						search = Adjacent_Cell(entry, dir);
					} else if (con->To == entry) {
						entry = con->From;
						search = Adjacent_Cell(entry, dir);
					} else {
						return(true);
					}
				}
			}
			if (broken) {
				return(true);
			}
		}
		return(false);
	}

	if (cellptr == NULL) {
		return(false);
	}

	if (concrete) {
		int overlay = cellptr->Overlay;
		Cell walk;
		Cell scan;
		if (overlay >= LB2(1) && overlay <= LB2(9) || overlay >= LB2(19) && overlay <= LB2(22) || overlay == LB2(27)) {
			walk = cellptr->CellID;
			while (Is_Low_Bridge2(walk)) {
				int end = Map[walk].Overlay;
				if (end == LB2(27) || end == LB2(28)) {
					return(true);
				}
				walk -= Cell(1, 0);
			}
			scan = cellptr->CellID;
			while (Is_Low_Bridge2(scan)) {
				int end = Map[scan].Overlay;
				if (end == LB2(27) || end == LB2(28)) {
					return(true);
				}
				scan.X++;
			}
			return(false);
		}
		scan = cellptr->CellID;
		while (Is_Low_Bridge2(scan)) {
			int end = Map[scan].Overlay;
			if (end == LB2(27) || end == LB2(28)) {
				return(true);
			}
			scan.Y++;
		}
		walk = cellptr->CellID;
		while (Is_Low_Bridge2(walk)) {
			int end = Map[walk].Overlay;
			if (end == LB2(27) || end == LB2(28)) {
				return(true);
			}
			walk -= Cell(0, 1);
		}
		return(false);
	} else {
		int overlay = cellptr->Overlay;
		Cell walk;
		Cell scan;
		if (overlay >= OVERLAY_LOWBRIDGE_01 && overlay <= OVERLAY_LOWBRIDGE_09 || overlay >= OVERLAY_LOWBRIDGE_19 && overlay <= OVERLAY_LOWBRIDGE_22 || overlay == OVERLAY_LOWBRIDGE_27) {
			walk = cellptr->CellID;
			while (Is_Low_Bridge(walk)) {
				int end = Map[walk].Overlay;
				if (end == OVERLAY_LOWBRIDGE_27 || end == OVERLAY_LOWBRIDGE_28) {
					return(true);
				}
				walk -= Cell(1, 0);
			}
			scan = cellptr->CellID;
			while (Is_Low_Bridge(scan)) {
				int end = Map[scan].Overlay;
				if (end == OVERLAY_LOWBRIDGE_27 || end == OVERLAY_LOWBRIDGE_28) {
					return(true);
				}
				scan.X++;
			}
			return(false);
		}
		scan = cellptr->CellID;
		while (Is_Low_Bridge(scan)) {
			int end = Map[scan].Overlay;
			if (end == OVERLAY_LOWBRIDGE_27 || end == OVERLAY_LOWBRIDGE_28) {
				return(true);
			}
			scan.Y++;
		}
		walk = cellptr->CellID;
		while (Is_Low_Bridge(walk)) {
			int end = Map[walk].Overlay;
			if (end == OVERLAY_LOWBRIDGE_27 || end == OVERLAY_LOWBRIDGE_28) {
				return(true);
			}
			walk -= Cell(0, 1);
		}
		return(false);
	}
}

// FUNCTION: GAMEMD 0x00587C50
bool MapClass::Check_Map_Integrity(void)
{
	bool from_ground;
	bool from_bridge;
	bool to_ground;
	bool to_bridge;
	CellClass * from;
	CellClass * to;
	CellClass *bcptr;

	bool passed = true;

	FILE * file = fopen("MapCheck.txt", "w");

	Reset_Iterator();
	from = Iterate();
	while (from != NULL) {
		if (In_Local_Radar(from)) {

			for (MZoneType mzone = MZONE_NORMAL; mzone < MZONE_COUNT; mzone++) {
				if (mzone != MZONE_FLYER && mzone != MZONE_SUBTERANNEAN) {

					from_ground = MZonePassability[mzone][from->Passability] == TRAVERSAL_PASSABLE;

					from_bridge = from->IsUnderBridge
						&& ((from->IsBridgeEastWest && ((bcptr = from->BridgeDeckCell) == NULL || bcptr->CellID.Y - from->CellID.Y != 2))
							|| (!from->IsBridgeEastWest && ((bcptr = from->BridgeDeckCell) == NULL || bcptr->CellID.X - from->CellID.X != 2)));

					if (from_ground || from_bridge) {
						Reset_Local_Iterator();
						to = Local_Iterate();
						while (to != NULL) {

							if ((to->CellID.X + to->CellID.Y > from->CellID.X + from->CellID.Y) || (to->CellID.X + to->CellID.Y == from->CellID.X + from->CellID.Y && to->CellID.X - to->CellID.Y > from->CellID.X - from->CellID.Y)) {
								to_ground = MZonePassability[mzone][to->Passability] == TRAVERSAL_PASSABLE;
								to_bridge = to->IsUnderBridge
									&& ((to->IsBridgeEastWest && ((bcptr = to->BridgeDeckCell) == NULL || bcptr->CellID.Y - to->CellID.Y != 2))
										|| (!to->IsBridgeEastWest && ((bcptr = to->BridgeDeckCell) == NULL || bcptr->CellID.X - to->CellID.X != 2)));

								if (to_ground
									&& from_ground
									&& Is_Same_Cell_Zone(from->CellID, to->CellID, mzone, false, false, false)
									&& Search.Test_Cell_Walk(from->CellID, to->CellID, NULL, false, false, mzone) == 0x7FFFFFFF) {
									passed = false;
									fprintf(file, "Failure: (%d,%d)->(%d,%d) ; (ground->ground) ; MZONE %s\n", from->CellID.X, from->CellID.Y, to->CellID.X, to->CellID.Y, _mzones[mzone]);
								}

								if (to_bridge) {
									if (from_bridge
										&& Is_Same_Cell_Zone(from->CellID, to->CellID, mzone, true, true, false)
										&& Search.Test_Cell_Walk(from->CellID, to->CellID, NULL, true, true, mzone) == 0x7FFFFFFF) {
										passed = false;
										fprintf(file, "Failure: (%d,%d)->(%d,%d) ; (bridge->bridge) ; MZONE %s\n", from->CellID.X, from->CellID.Y, to->CellID.X, to->CellID.Y, _mzones[mzone]);
									}

									if (from_ground
										&& Is_Same_Cell_Zone(from->CellID, to->CellID, mzone, false, true, false)
										&& Search.Test_Cell_Walk(from->CellID, to->CellID, NULL, false, true, mzone) == 0x7FFFFFFF) {
										passed = false;
										fprintf(file, "Failure: (%d,%d)->(%d,%d) ; (ground->bridge) ; MZONE %s\n", from->CellID.X, from->CellID.Y, to->CellID.X, to->CellID.Y, _mzones[mzone]);
									}
								}

								if (to_ground
									&& from_bridge
									&& Is_Same_Cell_Zone(from->CellID, to->CellID, mzone, true, false, false)
									&& Search.Test_Cell_Walk(from->CellID, to->CellID, NULL, true, false, mzone) == 0x7FFFFFFF) {
									passed = false;
									fprintf(file, "Failure: (%d,%d)->(%d,%d) ; (bridge->ground) ; MZONE %s\n", from->CellID.X, from->CellID.Y, to->CellID.X, to->CellID.Y, _mzones[mzone]);
								}
							}

							to = Local_Iterate();
						}
					}
				}
			}
		}

		from = Iterate();
	}

	fclose(file);
	return(passed);
}

// FUNCTION: GAMEMD 0x005880A0
Coord MapClass::Firestorm_On_Path(Coord const & from, Coord const & to, HouseClass * house)
{
	if (from != to) {

		if ((short)(from.X / CELL_LEPTON_W) == (short)(to.X / CELL_LEPTON_W)) {
			Cell current_cell(from);
			Cell target_cell(to);
			int step = current_cell.Y < target_cell.Y ? 1 : -1;

			while (current_cell != target_cell) {
				BuildingClass * building = Map[current_cell].Cell_Building();
				if (building != NULL && building->Class->IsFirestormWall) {
					HouseClass * owner = building->House;
					if (owner->FirestormDefenseActivated && owner != house) {
						return(Coord(current_cell));
					}
				}

				current_cell.Y += step;
			}

		} else if ((short)(from.Y / CELL_LEPTON_H) == (short)(to.Y / CELL_LEPTON_H)) {
			Cell current_cell(from);
			Cell target_cell(to);
			int step = current_cell.X < target_cell.X ? 1 : -1;

			while (current_cell != target_cell) {
				BuildingClass * building = Map[current_cell].Cell_Building();
				if (building != NULL && building->Class->IsFirestormWall) {
					HouseClass * owner = building->House;
					if (owner->FirestormDefenseActivated && owner != house) {
						return(Coord(current_cell));
					}
				}

				current_cell.X += step;
			}

		} else {
			int x_step = from.X < to.X ? CELL_LEPTON_W : -CELL_LEPTON_W;
			int y_step = from.Y < to.Y ? CELL_LEPTON_H : -CELL_LEPTON_H;
			int current_x = x_step < 0 ? from.X - from.X % CELL_LEPTON_W : from.X - from.X % CELL_LEPTON_W + CELL_LEPTON_W;
			int current_y = y_step < 0 ? from.Y - from.Y % CELL_LEPTON_H : from.Y - from.Y % CELL_LEPTON_H + CELL_LEPTON_H;
			int delta_x = to.X - from.X;
			double x_progress = (double)(current_x - from.X) / (double)delta_x;
			int delta_y = to.Y - from.Y;
			double y_progress = (double)(current_y - from.Y) / (double)delta_y;
			double inv_delta_x = 1.0 / (double)delta_x;
			double inv_delta_y = 1.0 / (double)delta_y;

			while ((x_progress <= 1.0 || y_progress <= 1.0) && x_progress >= 0.0 && y_progress >= 0.0) {
				BuildingClass * building = Map[Coord(current_x, current_y)].Cell_Building();
				if (building != NULL && building->Class->IsFirestormWall) {
					HouseClass * owner = building->House;
					if (owner->FirestormDefenseActivated && owner != house) {
						return(Coord(current_x, current_y, 0));
					}
				}

				if (x_progress < y_progress) {
					current_x += x_step;
					x_progress = (double)(current_x - from.X) * inv_delta_x;
				} else {
					current_y += y_step;
					y_progress = (double)(current_y - from.Y) * inv_delta_y;
				}
			}
		}
	}

	return(COORD_NONE);
}

// FUNCTION: GAMEMD 0x00588570
void MapClass::Place_Firestorm_Wall(Cell const & cell, HouseClass * owner, BuildingTypeClass * type)
{
	for (FacingType dir = FACING_FIRST; dir < FACING_COUNT; dir = FacingType(dir + FACING_90)) {

		Cell current_cell = cell;
		int radius = type->ThreatRange >> 8;

		for (int distance = 0; distance < radius; distance++) {
			current_cell = (Cell)Adjacent_Cell(current_cell, dir);

			BuildingClass * building = Map[current_cell].Cell_Building();
			if (building != NULL && building->Class->IsFirestormWall && building->House == owner) {
				if (distance > 0) {
					Cell place_cell = (Cell)Adjacent_Cell(cell, dir);
					for (int i = 0; i < distance; i++) {
						ObjectClass * building = type->Create_One_Of(owner);
						building->Unlimbo(place_cell);
						place_cell = (Cell)Adjacent_Cell(place_cell, dir);
					}
				}
				break;
			}

			if (!Map[current_cell].Is_Clear_To_Build(type->Speed, type, owner)) {
				break;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00588750
void MapClass::Place_Wall(Cell const & cell, HouseClass * owner, BuildingTypeClass * type)
{
	OverlayTypeClass const * overtype = type->ToOverlay;
	if (overtype == NULL) {
		return;
	}

	for (FacingType dir = FACING_FIRST; dir < FACING_COUNT; dir = FacingType(dir + FACING_90)) {

		Cell current_cell = cell;
		int radius = type->ThreatRange >> 8;

		for (int distance = 0; distance < radius; distance++) {
			current_cell = (Cell)Adjacent_Cell(current_cell, dir);

			OverlayType overlay = Map[current_cell].Overlay;
			if (overlay != OVERLAY_NONE && overtype->HeapID == overlay && owner->HeapID == Map[current_cell].Owner) {
				if (distance > 0) {
					Cell place_cell = (Cell)Adjacent_Cell(cell, dir);
					for (int i = 0; i < distance; i++) {
						ObjectClass * building = type->Create_One_Of(owner);
						building->Unlimbo(place_cell);
						place_cell = (Cell)Adjacent_Cell((Cell)place_cell, dir);
					}
				}
				break;
			}

			if (!Map[current_cell].Is_Clear_To_Build(type->Speed, type, owner)) {
				break;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00588960
void MapClass::Lower_Max_Level(int level)
{
	MaxLevel = MIN(MaxLevel, level);
	MaxLevel = MAX(MaxLevel, 0);
}

// FUNCTION: GAMEMD 0x00588990
int MapClass::Get_Max_Level(void)
{
	if (MaxLevel >= 13) {
		int count = Array.Length();
		for (int index = 0; index < count; index++) {
			CellClass * cell = Array[index];
			if (cell != NULL) {
				Lower_Max_Level(cell->Height);
			}
		}
	}
	return(MaxLevel);
}

// FUNCTION: GAMEMD 0x005889F0
int __fastcall Find_Compatible_Passability_Row(int zone, int other)
{
	int best = -1;
	int best_count = 0;

	for (int index = 0; index < MZONE_COUNT; index++) {
		bool usable = true;
		int count = 0;

		for (int pass = 0; pass < PASSABLE_COUNT; pass++) {
			int a = MZonePassability[zone][pass];
			int b = MZonePassability[other][pass];
			int c = MZonePassability[index][pass];
			if ((a == 2 || b == 2) && c == 1) {
				usable = false;
			}
			if (a == c && b == c && c == 1) {
				count++;
			}
		}

		if (usable && count > best_count) {
			best_count = count;
			best = index;
		}
	}

	return(best);
}

// FUNCTION: GAMEMD 0x00588AC0
void __fastcall Clear_Smudges(MapClass * map)
{
	map->Reset_Iterator();

	CellClass * cellptr = map->Iterate();
	while (cellptr != NULL) {
		if (cellptr->Smudge != SMUDGE_NONE) {
			SmudgeTypeClass * smudge_type = SmudgeTypes[cellptr->Smudge];
			Cell smudge_cell = cellptr->CellID;
			smudge_cell -= Cell(cellptr->SmudgeData % smudge_type->Width, cellptr->SmudgeData / smudge_type->Width);
			for (int y = 0; y < smudge_type->Height; y++) {
				for (int x = 0; x < smudge_type->Width; x++) {
					Map[smudge_cell + Cell(x, y)].Smudge = SMUDGE_NONE;
				}
			}
		}
		cellptr = map->Iterate();
	}
}

// SYNTHETIC: GAMEMD 0x00588BF0
// ??_GMapClass@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x00588C40
// ??Y?$TPoint2D@F@@QAEABV0@ABV0@@Z

// TEMPLATE: GAMEMD 0x00588C60
// ??G?$TPoint2D@F@@QBE?BV0@ABV0@@Z

// TEMPLATE: GAMEMD 0x00588C90
// ?Clear@?$DynamicVectorClass@USubzoneConnectionStruct@@@@UAEXXZ


// TEMPLATE: GAMEMD 0x00588CC0
// ?ID@?$DynamicVectorClass@USubzoneConnectionStruct@@@@UAEHPBUSubzoneConnectionStruct@@@Z

// TEMPLATE: GAMEMD 0x00588CE0
// ?Clear@?$DynamicVectorClass@UZoneConnectionClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00588D10
// ?ID@?$DynamicVectorClass@UZoneConnectionClass@@@@UAEHPBUZoneConnectionClass@@@Z

// TEMPLATE: GAMEMD 0x00588D30
// ?GetItem@?$VectorClass@UZoneConnectionClass@@@@UBE?AUZoneConnectionClass@@H@Z

// TEMPLATE: GAMEMD 0x00588D60
// ?Clear@?$DynamicVectorClass@USubzoneTrackingStruct@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00588DE0
// ?ID@?$DynamicVectorClass@USubzoneTrackingStruct@@@@UAEHPBUSubzoneTrackingStruct@@@Z

// TEMPLATE: GAMEMD 0x00588E10
// ?GetItem@?$VectorClass@USubzoneTrackingStruct@@@@UBE?AUSubzoneTrackingStruct@@H@Z

// TEMPLATE: GAMEMD 0x00588EF0
// ?GetItem@?$VectorClass@PAVCellClass@@@@UBEPAVCellClass@@H@Z

// TEMPLATE: GAMEMD 0x00588F00
// ?Clear@?$DynamicVectorClass@W4PassabilityType@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00588F30
// ?ID@?$DynamicVectorClass@W4PassabilityType@@@@UAEHPBW4PassabilityType@@@Z

// TEMPLATE: GAMEMD 0x00588F50
// ?GetItem@?$VectorClass@W4PassabilityType@@@@UBE?AW4PassabilityType@@H@Z

// TEMPLATE: GAMEMD 0x00588F60
// ?Clear@?$DynamicVectorClass@U?$HashObject@II@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00588F90
// ?ID@?$DynamicVectorClass@U?$HashObject@II@@@@UAEHPBU?$HashObject@II@@@Z

// TEMPLATE: GAMEMD 0x00588FB0
// ?GetItem@?$VectorClass@U?$HashObject@II@@@@UBE?AU?$HashObject@II@@H@Z

// TEMPLATE: GAMEMD 0x00588FD0
// ?Clear@?$DynamicVectorClass@U?$HashObject@IUSubzoneConnectionStruct@@@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00589000
// ?ID@?$DynamicVectorClass@U?$HashObject@IUSubzoneConnectionStruct@@@@@@UAEHPBU?$HashObject@IUSubzoneConnectionStruct@@@@@Z

// TEMPLATE: GAMEMD 0x00589030
// ?GetItem@?$VectorClass@U?$HashObject@IUSubzoneConnectionStruct@@@@@@UBE?AU?$HashObject@IUSubzoneConnectionStruct@@@@H@Z

// SYNTHETIC: GAMEMD 0x00589060
// ??_G?$VectorClass@PAVCellClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x005890B0
// ??_G?$DynamicVectorClass@USubzoneConnectionStruct@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x00589100
// ??0?$DynamicVectorClass@USubzoneConnectionStruct@@@@QAE@IPBUSubzoneConnectionStruct@@@Z

// TEMPLATE: GAMEMD 0x00589190
// ?Resize@?$DynamicVectorClass@USubzoneConnectionStruct@@@@UAE_NHPBUSubzoneConnectionStruct@@@Z

// TEMPLATE: GAMEMD 0x00589290
// ?Delete_Index@?$DynamicVectorClass@USubzoneConnectionStruct@@@@QAE_NH@Z

// TEMPLATE: GAMEMD 0x005892D0
// ?ID@?$DynamicVectorClass@USubzoneConnectionStruct@@@@UAEHABUSubzoneConnectionStruct@@@Z

// TEMPLATE: GAMEMD 0x00589300
// ??8?$VectorClass@UZoneConnectionClass@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x00589370
// ?Resize@?$VectorClass@UZoneConnectionClass@@@@UAE_NHPBUZoneConnectionClass@@@Z

// TEMPLATE: GAMEMD 0x005894A0
// ?Clear@?$VectorClass@UZoneConnectionClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x005894D0
// ?ID@?$VectorClass@UZoneConnectionClass@@@@UAEHABUZoneConnectionClass@@@Z

// TEMPLATE: GAMEMD 0x00589530
// ?ID@?$VectorClass@UZoneConnectionClass@@@@UAEHPBUZoneConnectionClass@@@Z

// TEMPLATE: GAMEMD 0x00589550
// ?Resize@?$DynamicVectorClass@UZoneConnectionClass@@@@UAE_NHPBUZoneConnectionClass@@@Z

// FUNCTION: GAMEMD 0x00589680
// ZoneConnectionClass::ZoneConnectionClass

// TEMPLATE: GAMEMD 0x005896A0
// ?ID@?$DynamicVectorClass@UZoneConnectionClass@@@@UAEHABUZoneConnectionClass@@@Z

// TEMPLATE: GAMEMD 0x005896F0
// ??8?$VectorClass@USubzoneTrackingStruct@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x00589740
// ?Resize@?$VectorClass@USubzoneTrackingStruct@@@@UAE_NHPBUSubzoneTrackingStruct@@@Z

// TEMPLATE: GAMEMD 0x00589960
// ?Clear@?$VectorClass@USubzoneTrackingStruct@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x005899E0
// ?ID@?$VectorClass@USubzoneTrackingStruct@@@@UAEHABUSubzoneTrackingStruct@@@Z

// TEMPLATE: GAMEMD 0x00589A30
// ?ID@?$VectorClass@USubzoneTrackingStruct@@@@UAEHPBUSubzoneTrackingStruct@@@Z

// TEMPLATE: GAMEMD 0x00589A60
// ?Resize@?$DynamicVectorClass@USubzoneTrackingStruct@@@@UAE_NHPBUSubzoneTrackingStruct@@@Z

// FUNCTION: GAMEMD 0x00589BD0
// SubzoneTrackingStruct::SubzoneTrackingStruct

// TEMPLATE: GAMEMD 0x00589C10
// ?ID@?$DynamicVectorClass@USubzoneTrackingStruct@@@@UAEHABUSubzoneTrackingStruct@@@Z

// TEMPLATE: GAMEMD 0x00589C50
// ?Add@?$DynamicVectorClass@VCell@@@@QAE_NABVCell@@@Z

// TEMPLATE: GAMEMD 0x00589CA0
// ??8?$VectorClass@PAVCellClass@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x00589CE0
// ?Resize@?$VectorClass@PAVCellClass@@@@UAE_NHPBQAVCellClass@@@Z

// TEMPLATE: GAMEMD 0x00589D90
// ?Clear@?$VectorClass@PAVCellClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00589DC0
// ?ID@?$VectorClass@PAVCellClass@@@@UAEHABQAVCellClass@@@Z

// TEMPLATE: GAMEMD 0x00589E00
// ?ID@?$VectorClass@PAVCellClass@@@@UAEHPBQAVCellClass@@@Z

// TEMPLATE: GAMEMD 0x00589E20
// ?Add_Object@?$HashTableClass@IUSubzoneConnectionStruct@@@@QAE_NHABU?$HashObject@IUSubzoneConnectionStruct@@@@@Z

// TEMPLATE: GAMEMD 0x00589EB0
// ??8?$VectorClass@W4PassabilityType@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x00589EF0
// ?Resize@?$VectorClass@W4PassabilityType@@@@UAE_NHPBW4PassabilityType@@@Z

// TEMPLATE: GAMEMD 0x00589FA0
// ?Clear@?$VectorClass@W4PassabilityType@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00589FD0
// ?ID@?$VectorClass@W4PassabilityType@@@@UAEHABW4PassabilityType@@@Z

// TEMPLATE: GAMEMD 0x0058A010
// ?ID@?$VectorClass@W4PassabilityType@@@@UAEHPBW4PassabilityType@@@Z


// TEMPLATE: GAMEMD 0x0058A030
// ?Resize@?$DynamicVectorClass@W4PassabilityType@@@@UAE_NHPBW4PassabilityType@@@Z

// TEMPLATE: GAMEMD 0x0058A0E0
// ?ID@?$DynamicVectorClass@W4PassabilityType@@@@UAEHABW4PassabilityType@@@Z


// TEMPLATE: GAMEMD 0x0058A110
// ??8?$VectorClass@U?$HashObject@II@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x0058A150
// ?Resize@?$DynamicVectorClass@U?$HashObject@II@@@@UAE_NHPBU?$HashObject@II@@@Z

// TEMPLATE: GAMEMD 0x0058A230
// ?ID@?$DynamicVectorClass@U?$HashObject@II@@@@UAEHABU?$HashObject@II@@@Z

// TEMPLATE: GAMEMD 0x0058A260
// ??8?$VectorClass@U?$HashObject@IUSubzoneConnectionStruct@@@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x0058A2A0
// ?Resize@?$DynamicVectorClass@U?$HashObject@IUSubzoneConnectionStruct@@@@@@UAE_NHPBU?$HashObject@IUSubzoneConnectionStruct@@@@@Z

// TEMPLATE: GAMEMD 0x0058A3A0
// ?ID@?$DynamicVectorClass@U?$HashObject@IUSubzoneConnectionStruct@@@@@@UAEHABU?$HashObject@IUSubzoneConnectionStruct@@@@@Z

// SYNTHETIC: GAMEMD 0x0058A3D0
// ??_G?$VectorClass@UZoneConnectionClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0058A420
// ??_G?$DynamicVectorClass@UZoneConnectionClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0058A470
// ??_G?$VectorClass@USubzoneTrackingStruct@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0058A500
// SubzoneTrackingStruct::operator=

// SYNTHETIC: GAMEMD 0x0058A5B0
// ??_G?$DynamicVectorClass@USubzoneTrackingStruct@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0058A630
// ??_E?$DynamicVectorClass@U?$HashObject@II@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x0058A6E0
// ?Resize@?$VectorClass@U?$HashObject@II@@@@UAE_NHPBU?$HashObject@II@@@Z

// TEMPLATE: GAMEMD 0x0058A7B0
// ?Clear@?$VectorClass@U?$HashObject@II@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x0058A7E0
// ?ID@?$VectorClass@U?$HashObject@II@@@@UAEHABU?$HashObject@II@@@Z

// TEMPLATE: GAMEMD 0x0058A820
// ?ID@?$VectorClass@U?$HashObject@II@@@@UAEHPBU?$HashObject@II@@@Z

// SYNTHETIC: GAMEMD 0x0058A840
// ??_E?$DynamicVectorClass@U?$HashObject@IUSubzoneConnectionStruct@@@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x0058A8F0
// ?Resize@?$VectorClass@U?$HashObject@IUSubzoneConnectionStruct@@@@@@UAE_NHPBU?$HashObject@IUSubzoneConnectionStruct@@@@@Z

// TEMPLATE: GAMEMD 0x0058A9F0
// ?Clear@?$VectorClass@U?$HashObject@IUSubzoneConnectionStruct@@@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x0058AA20
// ?ID@?$VectorClass@U?$HashObject@IUSubzoneConnectionStruct@@@@@@UAEHABU?$HashObject@IUSubzoneConnectionStruct@@@@@Z

// TEMPLATE: GAMEMD 0x0058AA60
// ?ID@?$VectorClass@U?$HashObject@IUSubzoneConnectionStruct@@@@@@UAEHPBU?$HashObject@IUSubzoneConnectionStruct@@@@@Z

// SYNTHETIC: GAMEMD 0x0058AA90
// ??_G?$VectorClass@W4PassabilityType@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0058AAE0
// ??_G?$DynamicVectorClass@W4PassabilityType@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0058AB30
// ??_G?$VectorClass@U?$HashObject@II@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0058AB80
// ??_G?$VectorClass@U?$HashObject@IUSubzoneConnectionStruct@@@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x0058ABD0
// ??4?$DynamicVectorClass@USubzoneConnectionStruct@@@@QAEAAV0@ABV0@@Z

// TEMPLATE: GAMEMD 0x0058AC70
// ??0?$VectorClass@USubzoneConnectionStruct@@@@QAE@HPBUSubzoneConnectionStruct@@@Z

// TEMPLATE: GAMEMD 0x0058AD10
// ??4?$VectorClass@USubzoneConnectionStruct@@@@QAEAAV0@ABV0@@Z

// TEMPLATE: GAMEMD 0x0058ADB0
// ??0?$VectorClass@UZoneConnectionClass@@@@QAE@HPBUZoneConnectionClass@@@Z

// TEMPLATE: GAMEMD 0x0058AE60
// ??0?$VectorClass@USubzoneTrackingStruct@@@@QAE@HPBUSubzoneTrackingStruct@@@Z

// TEMPLATE: GAMEMD 0x0058AF80
// ?Add@?$DynamicVectorClass@U?$HashObject@IUSubzoneConnectionStruct@@@@@@QAE_NABU?$HashObject@IUSubzoneConnectionStruct@@@@@Z

// TEMPLATE: GAMEMD 0x0058AFF0
// ??0?$VectorClass@U?$HashObject@II@@@@QAE@HPBU?$HashObject@II@@@Z


// TEMPLATE: GAMEMD 0x0058B070
// ??0?$VectorClass@U?$HashObject@IUSubzoneConnectionStruct@@@@@@QAE@HPBU?$HashObject@IUSubzoneConnectionStruct@@@@@Z

// SYNTHETIC: GAMEMD 0x00588C10
// ??4AbstractClass@@QAEAAV0@ABV0@@Z

int LastAdjacentZone;

int const MapClass::RadiusCount[] = {
	/* 0  */	1,
	/* 1  */	1 + 8,
	/* 2  */	1 + 8 + 12,
	/* 3  */	1 + 8 + 12 + 16,
	/* 4  */	1 + 8 + 12 + 16 + 24,
	/* 5  */	1 + 8 + 12 + 16 + 24 + 28,
	/* 6  */	1 + 8 + 12 + 16 + 24 + 28 + 32,
	/* 7  */	1 + 8 + 12 + 16 + 24 + 28 + 32 + 40,
	/* 8  */	1 + 8 + 12 + 16 + 24 + 28 + 32 + 40 + 44,
	/* 9  */	1 + 8 + 12 + 16 + 24 + 28 + 32 + 40 + 44 + 48,
	/* 10 */	1 + 8 + 12 + 16 + 24 + 28 + 32 + 40 + 44 + 48 + 56,
	/* 11 */	369,
};
