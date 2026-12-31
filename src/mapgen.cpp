// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "geometry.h"
#include "rect.h"
#include "_rules.h"
#include "mapgen.h"
#include "house.h"
#include "_keyboar.h"
#include "_map.h"
#include "_palette.h"
#include "_tactica.h"
#include "_theater.h"
#include "animtype.h"
#include "astar.h"
#include "building.h"
#include "builtype.h"
#include "ccrand.h"
#include "cell.h"
#include "conquer.h"
#include "coord.h"
#include "data.h"
#include "dbgprint.h"
#include "fastmath.h"
#include "houstype.h"
#include "incdec.h"
#include "findmake.h"
#include "infantry.h"
#include "infatype.h"
#include "index.h"
#include "init.h"
#include "inline.h"
#include "isotype.h"
#include "keyboard.h"
#include "language\language.h"
#include "netshare.h"
#include "nodes.h"
#include "overtype.h"
#include "pcx.h"
#include "preview.h"
#include "ownrdraw.h"
#include "progress.h"
#include "queue.h"
#include "rules.h"
#include "smartdeform.h"
#include "smudtype.h"
#include "stringtable.h"
#include "tactical.h"
#include "tagtype.h"
#include "terrain.h"
#include "terrtype.h"
#include "tiberium.h"
#include "trigtype.h"
#include "unit.h"
#include "unittype.h"
#include "vector.h"
#include "vein.h"
#include "wdtnet.h"
#include "winfix.h"
#include "worlddom.h"
#include "ramp.hh"
#include "resources/resource_ids.h"
#include "wolopt.h"

enum RandomMapType {
	MAPTYPE_ARCHIPELAGO,
	MAPTYPE_CONTINENT,
	MAPTYPE_TEAM_CONTINENTS,
	MAPTYPE_INLAND,
	MAPTYPE_MOUNTAINOUS,
	MAPTYPE_COUNT
};

MapRegionClass::CellData *RMGCellData;
int MapRegionClass::MapStartDiagonal;
int MapRegionClass::MapEndDiagonal;
int MapRegionClass::TotalCount;

double Random_Fraction(void);

unsigned int Pick_Random_UInt(unsigned int minval, unsigned int maxval);

double Sample_Normal(double mean, double standard_dev);

extern bool MapSeedRebuildPreview;

MapGeneratorClass RandomMapGen;

Random2Class RMGRandom;

#define RMG_RANDOM_DOUBLE(max_value) ((unsigned int)RMGRandom() * (double)(max_value)) * (1.0 / UINT_MAX)
#define RMG_RANDOM_DOUBLE2(max_value) ((unsigned int)RMGRandom() * (1.0 / UINT_MAX)) * (double)(max_value)

struct DirtRoadLink {
	DirtRoadLink(void);
	DirtRoadLink(Cell const & cell, FacingType dir);
	DirtRoadLink(DirtRoadLink const & that);

	Cell Offset;
	FacingType Facing;
};

struct DirtRoadTile {
	DirtRoadTile(DirtRoadLink const & link1);
	DirtRoadTile(DirtRoadLink const & link1, DirtRoadLink const & link2);
	DirtRoadTile(DirtRoadLink const & link1, DirtRoadLink const & link2, DirtRoadLink const & link3);
	DirtRoadTile(DirtRoadLink const & link1, DirtRoadLink const & link2, DirtRoadLink const & link3, DirtRoadLink const & link4);
	DirtRoadTile(void);
	~DirtRoadTile(void);

	int Count;
	DirtRoadLink * Links;
	IsometricTileType ITType;
};

struct DirtRoadNode {
	DirtRoadNode(void);
	DirtRoadNode(IsometricTileType road_tile, Cell const & origin, IsometricTileType cap_tile, Cell const & cap_origin, int link_index);
	DirtRoadNode(DirtRoadNode const & that);

	IsometricTileType Tile;
	Cell Origin;
	IsometricTileType CapTile;
	Cell CapOrigin;
	int BackLinkIndex;
};

extern DirtRoadTile DirtRoadTiles[];

class NormalDistribution
{
	public:
		NormalDistribution(double (*function)(void));
		double operator() (void);

		bool HasSpare;
		double Spare;
		double (*Rand)(void);
};

NormalDistribution RMGGaussian(Random_Fraction);

namespace OwnerDraw { void Display_Dialog(HWND window); }
namespace OwnerDraw {
	HWND __fastcall Begin_Dialog(int resource, DLGPROC proc, int param);
	void __fastcall End_Dialog(HWND window);
	bool Dialog_Message_Handler(void);
}
bool (*RMGCallback)() = MapGen_Call_Back;
BOOL CALLBACK Map_Seed_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
char * CalcRandomMapDigest(void);
void __fastcall Send_Preview_To_Guests(MapPreviewClass * preview);
extern int Is_String_Table_Loaded(void);
int StartingPointCount;
int MapPreviewMinY;
int MapPreviewMinX;
int MapPreviewWidth;
int MapPreviewHeight;
Cell StartingPointCells[MAX_PLAYERS];
Point2D StartingPointPositions[MAX_PLAYERS];

extern int MapSeedCitiesMin[];
extern int MapSeedAccessibilityMin[];
static float const _waterfall_chance = 0.25f;

namespace MapSize {
	static int const _width_min[] = {70, 70, 70, 80, 90, 100, 100};
	static int const _width_max[] = {80, 80, 80, 90, 100, 110, 120};
	static int const _height_min[] = {70, 70, 70, 80, 90, 100, 100};
	static int const _height_max[] = {80, 80, 80, 90, 100, 110, 120};
}

extern bool Debug_Map;

// SYNTHETIC: GAMEMD 0x0058B530 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x0058B560 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x0058B580 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x0058B5A0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x0058B5C0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x0058B5E0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x0058B600 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x0058B640 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x0058B670 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x0058B6A0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x0058B6D0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x0058B6E0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x0058B700 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x0058B720 SYMBOL
// _$E41
// SYNTHETIC: GAMEMD 0x0058B740 SYMBOL
// _$E224
// SYNTHETIC: GAMEMD 0x0058B760 SYMBOL
// _$E222
// SYNTHETIC: GAMEMD 0x0058B770 SYMBOL
// _$E227
// SYNTHETIC: GAMEMD 0x0058B780 SYMBOL
// _$E230
// SYNTHETIC: GAMEMD 0x0058B7B0 SYMBOL
// _$E233
// SYNTHETIC: GAMEMD 0x0058B7C0 SYMBOL
// _$E236
// FUNCTION: GAMEMD 0x0058B7D0
int Get_Starting_Point_Count(void)
{
	return StartingPointCount;
}

// FUNCTION: GAMEMD 0x0058B7E0
int Get_Map_Preview_Min_X(void)
{
	return MapPreviewMinX;
}

// FUNCTION: GAMEMD 0x0058B7F0
int Get_Map_Preview_Min_Y(void)
{
	return MapPreviewMinY;
}

// FUNCTION: GAMEMD 0x0058B800
int Get_Map_Preview_Width(void)
{
	return MapPreviewWidth;
}

// FUNCTION: GAMEMD 0x0058B810
int Get_Map_Preview_Height(void)
{
	return MapPreviewHeight;
}

Point2D Get_Starting_Point_Position(int index);
void Set_Scenario_Preview_Info(void);

// FUNCTION: GAMEMD 0x0058B820
void Compute_Map_Preview_Info(void)
{
	StartingPointCount = 0;
	if (Scen == NULL || TacticalMap == NULL) {
		return;
	}
	for (int i = 0; i < MAX_PLAYERS; i++) {
		if (!Scen->Is_Valid_Waypoint(i)) {
			break;
		}
		CellClass * cell = &Map[Scen->Get_Waypoint_Cell(i)];
		int x;
		int y;
		TacticalMap->Lepton_To_Map_Pixel(cell->Center_Coord().X, cell->Center_Coord().Y, x, y);
		StartingPointCells[StartingPointCount] = Scen->Get_Waypoint_Cell(i);
		StartingPointPositions[StartingPointCount] = Point2D(x / ISO_TILE_PIXEL_W, y / ISO_TILE_PIXEL_H);
		StartingPointCount++;
	}

	Map.Reset_Iterator();
	int minx = 10000;
	int miny = 10000;
	int maxx = 0;
	int maxy = 0;
	CellClass * cptr;
	while ((cptr = Map.Iterate()) != NULL) {
		if (Map.In_Local_Radar(cptr->CellID, true)) {
			int x;
			int y;
			TacticalMap->Lepton_To_Map_Pixel(cptr->Center_Coord().X, cptr->Center_Coord().Y, x, y);
			int px = x / ISO_TILE_PIXEL_W;
			int py = y / ISO_TILE_PIXEL_H;
			if (px < minx) minx = px;
			if (px > maxx) maxx = px;
			if (py < miny) miny = py;
			if (py > maxy) maxy = py;
		}
	}
	MapPreviewMinY = miny;
	MapPreviewMinX = minx;
	MapPreviewWidth = maxx - minx;
	MapPreviewHeight = maxy - miny;

	Set_Scenario_Preview_Info();
}

// FUNCTION: GAMEMD 0x0058BB00
Point2D Get_Starting_Point_Position(int index)
{
	if (index >= 0 && index < StartingPointCount) {
		return StartingPointPositions[index];
	}
	return Point2D(0, 0);
}

// FUNCTION: GAMEMD 0x0058BB30
void Set_Scenario_Preview_Info(void)
{
	if (Scen != NULL) {
		Scen->NumberStartingPoints = StartingPointCount;
		for (int j = 0; j < Scen->NumberStartingPoints; j++) {
			Scen->StartingPoints[j] = Get_Starting_Point_Position(j);
			Scen->HouseHomeCells[j] = StartingPointCells[j];
		}
		Scen->StartX = MapPreviewMinX;
		Scen->StartY = MapPreviewMinY;
		Scen->Width = MapPreviewWidth;
		Scen->Height = MapPreviewHeight;
	}
}

// FUNCTION: GAMEMD 0x0058BC20
void Clear_Starting_Points(void)
{
	StartingPointCount = 0;
}

DynamicVectorClass<MapRegionClass *> MapRegionClass::MapRegions;

// SYNTHETIC: GAMEMD 0x0058BC30 SYMBOL
// _$E242
// SYNTHETIC: GAMEMD 0x0058BC70 SYMBOL
// _$E239
// FUNCTION: GAMEMD 0x0058BCD0
bool Is_Continent_Inland_Or_Mountain_Map(int value)
{
	return value == MAPTYPE_CONTINENT || value == MAPTYPE_INLAND || value == MAPTYPE_MOUNTAINOUS;
}

bool Is_Inland_Or_Mountain_Map(int value);

// FUNCTION: GAMEMD 0x0058BCF0
bool Is_Not_Inland_Or_Mountain_Map(int value)
{
	return !Is_Inland_Or_Mountain_Map(value);
}

// FUNCTION: GAMEMD 0x0058BD20
bool Is_Inland_Or_Mountain_Map(int value)
{
	return value == MAPTYPE_INLAND || value == MAPTYPE_MOUNTAINOUS;
}

// FUNCTION: GAMEMD 0x0058BD40
bool Is_Mountain_Or_Inland_Map(int value)
{
	return value == MAPTYPE_MOUNTAINOUS || value == MAPTYPE_INLAND;
}

// FUNCTION: GAMEMD 0x0058BD60
bool Is_Inland_Or_Mountain_Map_Alt(int value)
{
	return value == MAPTYPE_INLAND || value == MAPTYPE_MOUNTAINOUS;
}

// MapSeedClass::Resources, in the order of MapSeedResourceLabels.
#define RESOURCES_LOW			0
#define RESOURCES_MODERATE		1
#define RESOURCES_HIGH			2
#define RESOURCES_EXTREME		3
#define RESOURCES_COUNT			4

// FUNCTION: GAMEMD 0x0058BD80
bool Use_Nearest_Resource_Start(int map_type, int resources)
{
	switch (map_type) {
		case MAPTYPE_ARCHIPELAGO:
			return resources == RESOURCES_EXTREME;
		case MAPTYPE_CONTINENT:
		case MAPTYPE_INLAND:
		case MAPTYPE_MOUNTAINOUS:
			return resources != RESOURCES_EXTREME;
		case MAPTYPE_TEAM_CONTINENTS:
			return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x0058BDC0
MapRegionClass::CellData::CellData(void) :
	CellID(0,0),
	HillHeight(0),
	HillVolatility(0),
	GreenTileChance(0),
	SandTileChance(0),
	RoughTileChance(0),
	ForestChance(0),
	RegionID(0),
	SpreadID(0),
	WaterMask(-1),
	Interior(false),
	Inviolate(false),
	TilePlaced(false),
	Forested(false),
	Iced(false),
	InFillArea(false),
	InFillReach(true),
	CanExpand(false)
{
}

// FUNCTION: GAMEMD 0x0058BE20
Cell MapRegionClass::Pick_Random_Map_Cell(void)
{
	int grid_size = MapCellStride * MapCellStride;
	unsigned int index;
	do {
		index = Pick_Random_UInt(0, grid_size - 1);
	} while (RMGCellData[index].CellID == Cell(0,0));
	return(RMGCellData[index].CellID);
}

// FUNCTION: GAMEMD 0x0058BEA0
Cell MapRegionClass::Pick_Random_Clear_Map_Cell(void)
{
	int tries = 0;
	while (true) {
		Cell cell = Pick_Random_Map_Cell();
		if (++tries > 200) {
			return(Cell(0,0));
		}
		if (Map[cell].Is_Tile_Clear()) {
			return(cell);
		}
	}
}

// FUNCTION: GAMEMD 0x0058BF70
MapRegionClass::MapRegionClass(Cell cell) :
	TiberiumLayoutCells(NULL),
	NeighborRegions(0),
	ID(TotalCount),
	CellCount(0),
	CellHeight(Map[cell].Height),
	ContainsWater(Map[cell].Is_Tile_With_Water()),
	Position(cell),
	Unsplittable(false),
	HasConnections(true),
	SplitCount(0),
	StartCount(0),
	Discardable(false),
	Cells(),
	RegionBounds(0,0,0,0)
{
	Cells.Set_Growth_Step(100000);

	TotalCount++;
	MapRegions.Add(this);
}

// FUNCTION: GAMEMD 0x0058C070
MapRegionClass::~MapRegionClass(void)
{
	if (TiberiumLayoutCells != NULL) {
		delete TiberiumLayoutCells;
		TiberiumLayoutCells = NULL;
	}
	MapRegions.Delete(this);
}

// FUNCTION: GAMEMD 0x0058C100
void MapRegionClass::Delete_All_Regions(void)
{
	MapRegionClass::TotalCount = 0;

	for (int i = MapRegionClass::MapRegions.Count() - 1; i >= 0; i--) {
		MapRegionClass * region = MapRegionClass::MapRegions[i];
		if (region != NULL) {
			delete region;
		}
	}
}

// FUNCTION: GAMEMD 0x0058C1C0
bool MapRegionClass::CellData::Is_Not_Inviolate(Cell const &cell)
{
	return(!MapRegionClass::Get_Cell_Data(cell).Inviolate);
}

// FUNCTION: GAMEMD 0x0058C1F0
bool MapRegionClass::CellData::Is_Interior(Cell const &cell)
{
	return(MapRegionClass::Get_Cell_Data(cell).Interior);
}

// FUNCTION: GAMEMD 0x0058C210
void MapRegionClass::CellData::Set_Inviolate(Cell const &cell)
{
	MapRegionClass::Get_Cell_Data(cell).Inviolate = true;
}

// FUNCTION: GAMEMD 0x0058C240
void MapRegionClass::CellData::Clear_Inviolate(Cell const &cell)
{
	MapRegionClass::Get_Cell_Data(cell).Inviolate = false;
}

// FUNCTION: GAMEMD 0x0058C270
void MapRegionClass::CellData::Clear_Inviolates(void)
{
	int grid_size = MapCellStride * MapCellStride;
	for (int i = 0; i < grid_size; i++) {
		MapRegionClass::Get_Cell_Data(grid_size).Inviolate = false;
	}
}

// FUNCTION: GAMEMD 0x0058C2A0
MapRegionClass::CellData & MapRegionClass::Get_Cell_Data(Cell const & cell)
{
	return(RMGCellData[cell.X + cell.Y * (int)MapCellStride]);
}

// FUNCTION: GAMEMD 0x0058C2C0
MapRegionClass::CellData & MapRegionClass::Get_Cell_Data(int index)
{
	return(RMGCellData[index]);
}

// FUNCTION: GAMEMD 0x0058C2D0
void MapRegionClass::Recount_Cells(void)
{
	CellCount = 0;
	int grid_size = MapCellStride * MapCellStride;

	for (int i = 0; i < grid_size; i++) {
		if (RMGCellData[i].RegionID == ID) {
			Cell empty_cell;
			empty_cell.X = 0;
			empty_cell.Y = 0;
			if (RMGCellData[i].CellID != empty_cell) {
				CellCount++;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0058C320
Cell MapRegionClass::Pick_Random_Cell(void)
{
	int grid_size = MapCellStride * MapCellStride;
	unsigned int index = 0;
	do {
		index = Pick_Random_UInt(0, grid_size - 1);
	} while (RMGCellData[index].RegionID != ID || RMGCellData[index].CellID == Cell(0,0));

	return(RMGCellData[index].CellID);
}

// FUNCTION: GAMEMD 0x0058C3B0
Cell MapRegionClass::Pick_Random_Clear_Cell(void)
{
	int tries = 0;
	while (true) {
		Cell cell = Pick_Random_Cell();
		if (++tries > 200) {
			return(Cell(0,0));
		}
		if (Map[cell].Is_Tile_Clear()) {
			return(cell);
		}
	}
}

// FUNCTION: GAMEMD 0x0058C4A0
Cell MapRegionClass::Pick_Random_Clear_Interior_Cell(void)
{
	MapRegionClass::CellData & data = RMGCellData[0];
	int grid_size = MapCellStride * MapCellStride;
	int tries = 0;
	do {
		data = RMGCellData[Pick_Random_UInt(0, grid_size - 1)];
		if (++tries >= 100) {
			return(Cell(0,0));
		}
	} while (data.RegionID != ID || data.CellID == Cell(0, 0) || !data.Interior || !Map[data.CellID].Is_Tile_Clear());
	return(data.CellID);
}

// FUNCTION: GAMEMD 0x0058C5A0
Cell MapRegionClass::Pick_Random_Clear_Cell_In_Zone(int zone, int region_id)
{
	MapRegionClass::CellData & data = RMGCellData[0];
	int grid_size = MapCellStride * MapCellStride;
	int tries = 0;
	CellClass * cellptr;
	do {
		data = RMGCellData[Pick_Random_UInt(0, grid_size - 1)];
		if (++tries >= 100) {
			return(Cell(0,0));
		}
		cellptr = &Map[data.CellID];
	} while (data.CellID == Cell(0,0)
			|| Map.Get_Cell_Zone(&cellptr->CellID, MZONE_NORMAL, false) != zone
			|| !cellptr->Is_Tile_Clear()
			|| (region_id != -1 && data.RegionID != region_id));
	return(data.CellID);
}

// FUNCTION: GAMEMD 0x0058C6C0
void MapRegionClass::CellData::Reset_Spreads(bool)
{
	int grid_size = MapCellStride * MapCellStride;
	for (int i = 0; i < grid_size; i++) {
		RMGCellData[i].SpreadID = -1;
	}
}

extern double const RMGAngleScoreRandomRange = 2.5;

// FUNCTION: GAMEMD 0x0058C6F0
double MapRegionClass::Get_Angle_Score(const Cell & cell1, const Cell & cell2, double ref_angle)
{
	static const double _length_weight = 0.15;
	static const double _angle_weight = 1.5;

	int dx = cell2.X - cell1.X;
	int dy = cell2.Y - cell1.Y;

	double length = fastmath::sqrt((double)(dx * dx + dy * dy));

	double angle = (dx != 0) ? fastmath::atan(-((double)dy / (double)dx)) : M_PI_2;
	if (dx < 0) {
		angle += M_PI;
	}

	double angle_diff = fabs(angle - ref_angle);
	while (angle_diff >= M_PI * 2) {
		angle_diff -= M_PI * 2;
	}
	if (angle_diff > M_PI) {
		angle_diff = M_PI * 2 - angle_diff;
	}

	return(RMG_RANDOM_DOUBLE2(RMGAngleScoreRandomRange) + _length_weight * length + _angle_weight * angle_diff);
}

static inline bool In_Zone_Map_Bounds(Cell const & cell);
static inline Cell Offset_Cell(Cell const & cell, int dx, int dy);

// FUNCTION: GAMEMD 0x0058C800
MapRegionClass * MapRegionClass::Create_Region_From_Cell(CellClass * cptr)
{
	int i;
	int region_id = MapRegionClass::TotalCount;

	DynamicVectorClass<Cell> cells;
	cells.Set_Growth_Step(50000);
	cells.Add(cptr->Fetch_CellID());

	bool has_water = cptr->Is_Tile_With_Water() || cptr->Is_Tile_Clear_To_Green_LAT();
	int cell_height = cptr->Height;
	int processed_count = 0;

	int pending = cells.Count();
	while (pending) {
		Cell cell = cells[pending - 1];
		cells.Delete_Index(pending - 1);

		CellData::Set_Spread(cell, region_id);
		CellData::Set_Region(cell, region_id);

		for (i = 0; i < FACING_COUNT; i++) {
			Cell ncell = Adjacent_Cell(cell, (FacingType)i);
			CellData & ndata = MapRegionClass::Get_Cell_Data(ncell);
			if (My_In_Radar(ncell) && ndata.RegionID == -1 && ndata.SpreadID != region_id) {
				ndata.SpreadID = region_id;
				if (Map[ncell].Height == cell_height) {
					int n_has_water = Map[ncell].Is_Tile_With_Water() || Map[ncell].Is_Tile_Clear_To_Green_LAT();
					if (!(has_water ^ n_has_water)) {
						cells.Add(ncell);
					}
				}
			}
		}

		processed_count++;
		pending = cells.Count();
	}

	if (processed_count < 75 && !has_water) {
		bool reset_done = false;

		if (region_id == 0) {
			DynamicVectorClass<Cell> * region_cells = RandomMapGen.Build_Region_Border_Cell_List(0);
			Cell region_cell = (*region_cells)[Pick_Random_UInt(0, region_cells->Count() - 1)];

			for (i = 0; i < FACING_COUNT; i++) {
				Cell ncell = Adjacent_Cell(region_cell, (FacingType)i);
				if (My_In_Radar(ncell) && Map[ncell].Height != Map[region_cell].Height && !Map[ncell].Is_Tile_With_Water()) {
					RandomMapGen.Clear_Region_Cells(0, -1, Map[ncell].Height, ISOTILE_CLEAR);

					reset_done = true;
					break;
				}
			}

			delete region_cells;
		} else {
			Cell side_cell = Offset_Cell(cptr->Fetch_CellID(), -1, 0);
			if (!My_In_Radar(side_cell)) {
				side_cell = Offset_Cell(cptr->Fetch_CellID(), 0, -1);
			}

			if (In_Zone_Map_Bounds(side_cell)) {
				RandomMapGen.Clear_Region_Cells(region_id, CellData::Get_Region(side_cell), Map[side_cell].Height, ISOTILE_CLEAR);

				reset_done = true;
			}
		}

		if (reset_done) {
			return(NULL);
		}
	}

	MapRegionClass * region = new MapRegionClass(cptr->Fetch_CellID());
	region->CellHeight = cell_height;
	region->ContainsWater = has_water;
	region->Recount_Cells();
	return(region);
}

// FUNCTION: GAMEMD 0x0058CE90
void MapRegionClass::Destroy_Cell_Regions(void)
{
	if (RMGCellData != NULL) {
		int grid_size = MapCellStride * MapCellStride;
		for (int i = 0; i < grid_size; i++) {
			RMGCellData[i].RegionID = -1;
			RMGCellData[i].SpreadID = -1;
		}
	}

	for (int i = MapRegionClass::MapRegions.Count() - 1; i >= 0; i--) {
		MapRegionClass * region = MapRegionClass::MapRegions[i];
		delete region;
	}

	MapRegionClass::TotalCount = 0;
}

// FUNCTION: GAMEMD 0x0058CF90
void MapRegionClass::Create_Water_Regions(void)
{
	int grid_size = MapCellStride * MapCellStride;

	for (int i = 0; i < grid_size; i++) {
		Cell cell = RMGCellData[i].CellID;
		CellClass *cptr = &Map[cell];
		if (RMGCellData[i].RegionID == -1 && RMGCellData[i].CellID != Cell(0,0)) {
			if (cptr->Is_Tile_With_Water() || cptr->Is_Tile_Clear_To_Green_LAT()) {
				Create_Region_From_Cell(cptr);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0058D010
void MapRegionClass::Create_Land_Regions(bool unsplittable)
{
	int grid_size = MapCellStride * MapCellStride;

	for (int i = 0; i < grid_size; i++) {
		if (RMGCellData[i].RegionID == -1 && RMGCellData[i].CellID != Cell(0,0)) {
			CellClass *cptr = &Map[RMGCellData[i].CellID];
			MapRegionClass *rgn = Create_Region_From_Cell(cptr);
			if (rgn != NULL) {
				rgn->Unsplittable = unsplittable;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0058D070
void MapRegionClass::CellData::Set_Region(Cell const &cell, int region_id)
{
	if (RMGCellData != NULL) {
		CellData & data = MapRegionClass::Get_Cell_Data(cell);
		data.RegionID = region_id;
	}
}

// FUNCTION: GAMEMD 0x0058D0A0
int MapRegionClass::CellData::Get_Region(Cell const &cell)
{
	if (RMGCellData == NULL) {
		return(-1);
	}
	return(RMGCellData[cell.X + cell.Y * (int)MapCellStride].RegionID);
}

// FUNCTION: GAMEMD 0x0058D0D0
void MapRegionClass::CellData::Set_Spread(Cell const &cell, int patch_id)
{
	MapRegionClass::Get_Cell_Data(cell).SpreadID = patch_id;
}

// FUNCTION: GAMEMD 0x0058D100
int MapRegionClass::CellData::Get_Spread(Cell const &cell)
{
	return(MapRegionClass::Get_Cell_Data(cell).SpreadID);
}

// FUNCTION: GAMEMD 0x0058D120
void MapRegionClass::Clear_Cells(int new_id, int cell_height)
{
	int grid_size = MapCellStride * MapCellStride;

	for (int i = 0; i < grid_size; i++) {
		if (RMGCellData[i].RegionID == ID) {
			RMGCellData[i].RegionID = new_id;
			RMGCellData[i].CanExpand = false;
			Cell cell = RMGCellData[i].CellID;
			CellClass *cptr = &Map[cell];
			cptr->ITType = ISOTILE_CLEAR;
			cptr->SubTile = 0;
			if (cell_height != -1) {
				cptr->Height = cell_height;
			}
		}
	}
	CellCount = 0;
}

// FUNCTION: GAMEMD 0x0058D1C0
void MapRegionClass::Reassign_Border_Cells(int rings, unsigned int region_id)
{
	DynamicVectorClass<Cell> * cells = Build_Border_Cell_List();
	if (rings > 1) {
		CellData::Reset_Spreads(false);
	}

	for (int i = 0; i < rings; i++) {

		int index;
		for (index = cells->Count() - 1; index >= 0; index--) {
			Cell c = (*cells)[index];
			CellData::Set_Region(c, region_id);
		}

		if (i < rings - 1) {
			DynamicVectorClass<Cell> * ncells = new DynamicVectorClass<Cell>;
			ncells->Set_Growth_Step(cells->Count());

			for (index = cells->Count() - 1; index >= 0; index--) {
				Cell cell = (*cells)[index];
				Cell ncell;
				for (int dir = 0; dir < FACING_COUNT; dir++) {
					ncell = Adjacent_Cell(cell, (FacingType)dir);
					if (My_In_Radar(ncell)) {
						MapRegionClass::CellData * data = &MapRegionClass::Get_Cell_Data(ncell);
						if (data->RegionID == ID && data->SpreadID != i + 1) {
							ncells->Add(ncell);
							data->SpreadID = i + 1;
						}
					}
				}
			}
			delete cells;
			cells = ncells;
		}
	}

	delete cells;

	if (rings > 1) {
		CellData::Reset_Spreads(false);
	}
}

// FUNCTION: GAMEMD 0x0058D410
DynamicVectorClass<Cell> *MapRegionClass::Build_Border_Cell_List(void)
{
	DynamicVectorClass<Cell> *cells = new DynamicVectorClass<Cell>;

	Map.Reset_Iterator();
	CellClass *cptr = Map.Iterate();

	while (cptr != NULL) {

		if (CellData::Get_Region(cptr->Fetch_CellID()) == ID) {
			bool add = false;

			for (int facing = FACING_FIRST; facing < FACING_COUNT; facing++) {
				Cell ncell = cptr->Adjacent_Cell((FacingType)facing).Fetch_CellID();
				if (My_In_Radar(ncell)) {
					if (CellData::Get_Region(ncell) != ID) {
						add = true;
					}
				}
			}

			if (add) {
				cells->Add(cptr->Fetch_CellID());
			}
		}

		cptr = Map.Iterate();
	}

	return(cells);
}

// FUNCTION: GAMEMD 0x0058D5A0
void MapRegionClass::Increase_Height(char cell_height)
{
	Map.Reset_Iterator();
	CellClass *cptr = Map.Iterate();
	while (cptr != NULL) {
		int rid = CellData::Get_Region(cptr->Fetch_CellID());
		if (rid == ID) {
			cptr->Height += cell_height;
		}
		cptr = Map.Iterate();
	}
}

// FUNCTION: GAMEMD 0x0058D620
bool MapRegionClass::Split_Region(void)
{
	int i;
	int j;
	MapRegionClass * region;

	if (Unsplittable) {
		return(false);
	}

	DynamicVectorClass<Cell> const & source_cells = Cells;
	CellNode * nodes = new CellNode[(2 * CellCount) + 10];
	PriorityQueueClass<CellNode> * queue = new PriorityQueueClass<CellNode>((2 * CellCount) + 10);
	queue->Clear();

	CellData::Reset_Spreads(false);

	int spread_count = 0;
	for (i = Cells.Count() - 1; i >= 0; i--) {
		MapRegionClass::Get_Cell_Data(source_cells[i]).RegionID = -2;
	}

	unsigned int target_count = Pick_Random_UInt(CellCount / 8, CellCount / 3);
	unsigned int seed_index = Pick_Random_UInt(0, source_cells.Count() - 1);

	int node_count = 1;
	Cell seed = source_cells[seed_index];
	nodes[0].Element = seed;
	nodes[0].Score = 0.0f;
	MapRegionClass::Get_Cell_Data(seed).SpreadID = -3;
	queue->Insert(nodes[0]);

	CellNode * node = queue->Extract_Min();
	double dist = (unsigned int)RMGRandom() * (DEG_TO_RAD(360) / UINT_MAX);

	while (node != NULL) {
		if (spread_count >= (int)target_count) {
			break;
		}

		CellData::Set_Region(node->Element, -3);

		int cell_index = node->Element.X + MapCellStride * node->Element.Y;
		CellNode * newnode = &nodes[node_count];

		for (j = FACING_FIRST; j < FACING_COUNT; j += FACING_90) {
			Cell ncell = Adjacent_Cell(node->Element, (FacingType)j);
			if (My_In_Radar(ncell)) {
				if (CellData::Get_Region(ncell) == -2 && CellData::Get_Spread(ncell) != -3 && Map[ncell].Is_Tile_Clear()) {
					newnode->Element = ncell;
					newnode->Score = Get_Angle_Score(seed, ncell, dist);
					MapRegionClass::Get_Cell_Data(cell_index + AStarFacingToOffset[j]).SpreadID = -3;
					node_count++;
					queue->Insert(*newnode++);
				}
			}
		}

		spread_count++;
		dist += Sample_Normal(0, DEG_TO_RAD(22.5));
		node = queue->Extract_Min();
	}

	CellData::Reset_Spreads(false);

	CellNode * remaining = queue->Extract_Min();
	DynamicVectorClass<Cell> ncells;

	while (remaining != NULL) {
		Cell c = remaining->Element;
		MapRegionClass::Get_Cell_Data(c).RegionID = -3;
		remaining = queue->Extract_Min();
	}

	delete[] nodes;
	delete queue;

	DynamicVectorClass<MapRegionClass *> new_regions;
	for (i = source_cells.Count() - 1; i >= 0; i--) {
		Cell cell = source_cells[i];
		int cell_index = cell.X + MapCellStride * cell.Y;
		if (MapRegionClass::Get_Cell_Data(cell_index).RegionID < -1) {
			int old_id = MapRegionClass::Get_Cell_Data(cell_index).RegionID;

			MapRegionClass * new_region = new MapRegionClass(cell);
			new_region->Cells.Add(cell);
			new_region->CellCount++;
			new_regions.Add(new_region);
			MapRegionClass::Get_Cell_Data(cell_index).RegionID = new_region->ID;

			DynamicVectorClass<Cell> open;
			open.Set_Growth_Step(100000);
			open.Add(cell);

			while (open.Count() != 0) {
				int index = open.Count() - 1;
				Cell c = open[index];
				open.Delete_Index(index);

				for (j = 0; j < FACING_COUNT; j++) {
					Cell ncell = Adjacent_Cell(c, (FacingType)j);
					if (My_In_Radar(ncell)) {
						CellData & ndata = MapRegionClass::Get_Cell_Data(ncell);
						if (ndata.RegionID == old_id) {
							new_region->Cells.Add(ncell);
							new_region->CellCount++;
							ndata.RegionID = new_region->ID;
							open.Add(ncell);
						}
					}
				}
			}
		}
	}

	for (i = new_regions.Count() - 1; i >= 0; i--) {
		region = new_regions[i];
		if (region->Discardable) {
			continue;
		}

		DynamicVectorClass<Cell> * cells = region->Build_Border_Cell_List2();
		bool * adjacent = new bool[MapRegionClass::TotalCount];
		for (j = 0; j < MapRegionClass::TotalCount; j++) {
			adjacent[j] = false;
		}

		for (j = cells->Count() - 1; j >= 0; j--) {
			Cell c = (*cells)[j];
			for (int m = 0; m < FACING_COUNT; m++) {
				Cell ncell = Adjacent_Cell(c, (FacingType)m);
				if (My_In_Radar(ncell)) {
					int id = MapRegionClass::Get_Cell_Data(ncell).RegionID;
					if (id >= 0 && id != region->ID) {
						adjacent[id] = true;
					}
				}
			}
		}

		delete cells;

		MapRegionClass * merge_target = NULL;
		int merge_height = -1;
		int max_count = -1;
		int min_height = -1;
		int max_height = -1;

		for (j = 0; j < MapRegionClass::TotalCount; j++) {
			if (adjacent[j]) {
				MapRegionClass * other = MapRegionClass::From_ID(j);

				if (!other->Discardable) {
					if (other->CellCount > max_count && !other->ContainsWater) {
						max_count = other->CellCount;
						merge_target = other;
						merge_height = other->CellHeight;
					}

					if (min_height == -1) {
						min_height = other->CellHeight;
						max_height = other->CellHeight;
					} else {
						if (other->CellHeight > max_height) {
							max_height = other->CellHeight;
						}
						if (other->CellHeight < min_height) {
							min_height = other->CellHeight;
						}
					}
				}
			}
		}

		DynamicVectorClass<int> heights;
		int diff = max_height - min_height;
		if (diff != 0) {
			if (diff != 4) {
				if (diff == 8) {
					heights.Add((max_height + min_height) / 2);
				}
			} else {
				heights.Add(max_height);
				heights.Add(min_height);
			}
		} else {
			if (min_height >= 4) {
				heights.Add(min_height - 4);
			}
			if (max_height <= 7) {
				heights.Add(max_height + 4);
			}
		}

		if (Is_Inland_Or_Mountain_Map(RandomMapGen.SeedData.MapType)) {
			for (j = heights.Count() - 1; j >= 0; j--) {
				if (heights[j] == 0) {
					heights.Delete_Index(j);
				}
			}
		}

		delete[] adjacent;

		if (region->CellCount > 100) {
			int old_height = region->CellHeight;
			unsigned int max_index = (unsigned int)heights.Count() - 1;
			unsigned int index = Pick_Random_UInt(0, max_index);

			region->CellHeight = heights[index];
			int height_diff = region->CellHeight - old_height;
			region->Increase_Height(height_diff);
			continue;
		}
		if (merge_target != NULL) {
			int old_height = region->CellHeight;
			region->CellHeight = merge_height;
			int height_diff = region->CellHeight - old_height;
			region->Increase_Height(height_diff);

			for (j = region->Cells.Count() - 1; j >= 0; j--) {
				Cell c = region->Cells[j];
				merge_target->Cells.Add(c);
				merge_target->CellCount++;
				MapRegionClass::Get_Cell_Data(c).RegionID = merge_target->ID;
			}

			region->Discardable = true;
		}
	}

	for (i = MapRegionClass::MapRegions.Count() - 1; i >= 0; i--) {
		region = MapRegionClass::MapRegions[i];
		if (region != this && region->Discardable) {
			delete MapRegionClass::MapRegions[i];
		}
	}

	SplitCount++;
	return(true);
}

// FUNCTION: GAMEMD 0x0058E5D0
DynamicVectorClass<Cell> *MapRegionClass::Build_Border_Cell_List2(void)
{
	DynamicVectorClass<Cell> *cells = new DynamicVectorClass<Cell>;
	cells->Set_Growth_Step(MAX(10, CellCount / 2));

	for (int i = Cells.Count() - 1; i >= 0; i--) {
		Cell cell = Cells[i];
		bool add = false;
		for (int facing = FACING_FIRST; facing < FACING_COUNT; facing++) {
			Cell ncell = Adjacent_Cell(cell, (FacingType)facing);
			if (My_In_Radar(ncell)) {
				if (CellData::Get_Region(ncell) != ID) {
					add = true;
					break;
				}
			}
		}

		if (add) {
			cells->Add(cell);
		}
	}

	return(cells);
}

// FUNCTION: GAMEMD 0x0058E740
bool MapRegionClass::Grow(int rings)
{
	DynamicVectorClass<Cell> * cells = Build_Border_Cell_List();

	for (int i = 0; i < rings; i++) {
		DynamicVectorClass<Cell> * ncells = new DynamicVectorClass<Cell>;
		ncells->Set_Growth_Step(3 * cells->Count());

		for (int j = 0; j < cells->Count(); j++) {
			for (FacingType dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
				Cell const & cell = (*cells)[j];
				Cell ncell = Adjacent_Cell(cell, dir);
				if (My_In_Radar(ncell)) {
					if (Map[ncell].Height == CellHeight) {
						MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(ncell);
						int id = data.RegionID;
						if (id == -1 && (Map[ncell].Is_Tile_Clear() || Map[ncell].Is_Tile_Clear_To_Green_LAT())) {
							ncells->Add(ncell);
							data.RegionID = ID;
							Map[ncell].Height = CellHeight;
						} else if (id != ID) {
							delete cells;
							delete ncells;
							return(false);
						}
					}
				}
			}
		}

		delete cells;
		cells = ncells;
	}

	delete cells;
	return(true);
}

// FUNCTION: GAMEMD 0x0058E9B0
bool MapRegionClass::Claim_Expandable_Cells(void)
{
	int i;
	int j;

	DynamicVectorClass<Cell> * cells = Build_Border_Cell_List();

	DynamicVectorClass<Cell> ncells;
	ncells.Set_Growth_Step(50000);

	for (i = 0; i < cells->Count(); i++) {
		ncells.Add((*cells)[i]);
	}

	delete cells;

	while (ncells.Count() > 0) {
		j = ncells.Count() - 1;
		Cell c = ncells[j];
		ncells.Delete_Index(j);
		for (FacingType dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
			Cell ncell = Adjacent_Cell(c, dir);
			if (My_In_Radar(ncell)) {
				MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(ncell);
				int id = data.RegionID;
				if (id == -1 && data.CanExpand) {
					data.RegionID = ID;
					ncells.Add(ncell);
				}
			}
		}
	}

	return(true);
}

// FUNCTION: GAMEMD 0x0058EBC0
void MapRegionClass::Make_Ice_Regions(void)
{
	int i;
	for (i = 0; i < MapRegionClass::MapRegions.Count(); i++) {
		MapRegionClass::MapRegions[i]->Cells.Clear();
		MapRegionClass::MapRegions[i]->CellCount = 0;
		MapRegionClass::MapRegions[i]->RegionBounds = Rect(9999, 9999, 0, 0);
	}

	int grid_size = MapCellStride * MapCellStride;
	for (i = grid_size - 1; i >= 0; i--) {
		CellData & data = MapRegionClass::Get_Cell_Data(i);
		Cell cell = data.CellID;
		int y = cell.Y;
		int x = cell.X;
		if (My_In_Radar(cell)) {
			int id = data.RegionID;
			if (id >= 0 && id < MapRegionClass::MapRegions.Count()) {
				MapRegionClass::MapRegions[id]->CellCount++;
				MapRegionClass::MapRegions[id]->Cells.Add(cell);

				Rect & rect = MapRegionClass::MapRegions[id]->RegionBounds;
				if (!rect.Width) {
					rect.X = x;
					rect.Y = y;
					rect.Width = 1;
					rect.Height = 1;
				}

				int old_x = rect.X;
				if (x >= rect.X + rect.Width) {
					rect.Width = x - old_x + 1;
				}
				if (x < old_x) {
					int old_width = rect.Width;
					rect.X = x;
					rect.Width = old_x - x + old_width;
				}

				int old_y = rect.Y;
				if (y >= rect.Y + rect.Height) {
					rect.Height = y - old_y + 1;
				}
				if (y < old_y) {
					int old_height = rect.Height;
					rect.Y = y;
					rect.Height = old_y - y + old_height;
				}
			}
		}
	}

	double size_limit = ((double)RandomMapGen.SeedData.Cliffs * 0.005 + 0.05) * (double)(int)RandomMapGen.LocalWidth * (double)(int)RandomMapGen.LocalHeight;
	int limit = (int)(size_limit + size_limit);

	while (true) {
		bool restart = false;

		for (int i = 0; i < MapRegionClass::MapRegions.Count(); i++) {
			MapRegionClass * region = MapRegionClass::MapRegions[i];
			if (!region->Unsplittable && !region->ContainsWater) {
				if (region->CellCount > limit) {
					if (region->Split_Region()) {
						delete region;
						restart = true;
						break;
					}
				} else {
					region->Unsplittable = true;
				}
			}
		}

		if (!restart) {
			break;
		}
	}
}

// FUNCTION: GAMEMD 0x0058EEA0
void MapRegionClass::Mark_Interior_Cells(void)
{
	int grid_size = MapCellStride * MapCellStride;
	for (int i = 0; i < grid_size; i++) {
		MapRegionClass::Get_Cell_Data(i).Interior = false;
	}

	Reassign_Border_Cells(8, -2);

	for (int j = 0; j < grid_size; j++) {
		CellData & data = RMGCellData[j];
		if (data.RegionID == ID) {
			RMGCellData[j].Interior = true;
		} else if (data.RegionID == -2) {
			RMGCellData[j].RegionID = ID;
		}
	}
}

// FUNCTION: GAMEMD 0x0058EF10
bool MapRegionClass::Make_Regions(void)
{
	bool success = RandomMapGen.Expand_All_High_Ground();
	Destroy_Cell_Regions();
	Create_Land_Regions(false);
	if (success) {
		int i;
		for (i = 0; i < MapRegions.Count(); i++) {
			MapRegions[i]->Build_Neighbor_Regions();
		}
		for (i = 0; i < MapRegions.Count(); i++) {
			MapRegions[i]->Make_Region_Connections();
		}
		for (i = 0; i < MapRegions.Count(); i++) {
			delete MapRegions[i]->NeighborRegions;
			MapRegions[i]->NeighborRegions = NULL;
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x0058F0C0
void MapRegionClass::Build_Neighbor_Regions(void)
{
	NeighborRegions = new DynamicVectorClass<int>;
	bool * adjacent = new bool[MapRegionClass::TotalCount];
	for (int i = 0; i < MapRegionClass::TotalCount; ++i) {
		adjacent[i] = false;
	}
	DynamicVectorClass<Cell> * cells = Build_Border_Cell_List();

	for (int j = 0; j < cells->Count(); j++) {
		Cell cell = (*cells)[j];
		for (FacingType facing = FACING_FIRST; facing < FACING_COUNT; facing++) {
			Cell ncell = Adjacent_Cell(cell, facing);
			if (My_In_Radar(ncell)) {
				int id = CellData::Get_Region(ncell);
				if (id >= 0) {
					adjacent[id] = true;
				}
			}
		}
	}

	for (int k = 0; k < MapRegionClass::TotalCount; k++) {
		if (adjacent[k] && k != ID) {
			NeighborRegions->Add(k);
		}
	}

	Recount_Cells();

	delete cells;
	delete[] adjacent;
}

extern int const RMGBridgeAttemptLimit = 200;
extern int const RMGInitialMaximumBridgeLength = 8;

// FUNCTION: GAMEMD 0x0058F2C0
bool MapRegionClass::Connect_Regions_With_Bridge(MapRegionClass * region1, MapRegionClass * region2)
{
	int id1 = region1->ID;
	int id2 = region2->ID;

	int tries = 0;
	bool result = false;

	for (; tries < RMGBridgeAttemptLimit && !result; ++tries) {
		Cell cell = Pick_Random_Cell();

		Rect north(cell.X - 1, cell.Y, 3, 1);
		Rect south = north;
		Rect east(cell.X, cell.Y - 1, 1, 3);
		Rect west = east;

		bool allow_horizontal = true;
		bool allow_vertical = true;

		while (!MapGeneratorClass::Can_Place_Paved_Road(north, false, false)) {
			north.Y--;
			Cell cell1(north.X, north.Y);
			Cell cell2(north.X + 2, north.Y);
			CellClass * cptr1 = &Map[cell1];
			CellClass * cptr2 = &Map[cell2];
			if (!Map.In_Local_Radar(cell1) || !Map.In_Local_Radar(cell2) || cptr1->Is_Tile_Cliff() || cptr2->Is_Tile_Cliff()) {
				allow_vertical = false;
				break;
			}
		}

		if (allow_vertical) {
			if (MapGeneratorClass::Can_Place_Paved_Road(Rect(north.X, north.Y - 3, 3, 3), false, false)) {
				while (!MapGeneratorClass::Can_Place_Paved_Road(south, false, false)) {
					south.Y++;
					Cell cell1(south.X, south.Y);
					Cell cell2(south.X + 2, south.Y);
					CellClass * cptr1 = &Map[cell1];
					CellClass * cptr2 = &Map[cell2];
					if (!Map.In_Local_Radar(cell1) || !Map.In_Local_Radar(cell2) || cptr1->Is_Tile_Cliff() || cptr2->Is_Tile_Cliff()) {
						allow_vertical = false;
						break;
					}
				}

				if (allow_vertical) {
					if (!MapGeneratorClass::Can_Place_Paved_Road(Rect(south.X, south.Y + 1, 3, 3), false, false)) {
						allow_vertical = false;
					}
				}
			} else {
				allow_vertical = false;
			}
		}

		while (!MapGeneratorClass::Can_Place_Paved_Road(west, false, false)) {
			west.X--;
			Cell cell1(west.X, west.Y);
			Cell cell2(west.X, west.Y + 2);
			CellClass * cptr1 = &Map[cell1];
			CellClass * cptr2 = &Map[cell2];
			if (!Map.In_Local_Radar(cell1) || !Map.In_Local_Radar(cell2) || cptr1->Is_Tile_Cliff() || cptr2->Is_Tile_Cliff()) {
				allow_horizontal = false;
				break;
			}
		}

		if (allow_horizontal) {
			if (MapGeneratorClass::Can_Place_Paved_Road(Rect(west.X - 3, west.Y, 3, 3), false, false)) {
				while (!MapGeneratorClass::Can_Place_Paved_Road(east, false, false)) {
					east.X++;
					Cell cell1(east.X, east.Y);
					Cell cell2(east.X, east.Y + 2);
					CellClass * cptr1 = &Map[cell1];
					CellClass * cptr2 = &Map[cell2];
					if (!Map.In_Local_Radar(cell1) || !Map.In_Local_Radar(cell2) || cptr1->Is_Tile_Cliff() || cptr2->Is_Tile_Cliff()) {
						allow_horizontal = false;
						break;
					}
				}

				if (allow_horizontal) {
					if (!MapGeneratorClass::Can_Place_Paved_Road(Rect(east.X + 1, east.Y, 3, 3), false, false)) {
						allow_horizontal = false;
					}
				}
			} else {
				allow_horizontal = false;
			}
		}

		int vertical_length = 999;
		int horizontal_length = 999;
		int north_region = -1;
		int south_region = -1;
		int east_region = -1;
		int west_region = -1;

		if (allow_vertical) {
			vertical_length = abs(south.Y - north.Y);
			north_region = CellData::Get_Region(Cell(north.X, north.Y));
			south_region = CellData::Get_Region(Cell(south.X, south.Y));
		}

		if (allow_horizontal) {
			horizontal_length = abs(east.X - west.X);
			east_region = CellData::Get_Region(Cell(east.X, east.Y));
			west_region = CellData::Get_Region(Cell(west.X, west.Y));
		}

		if (allow_vertical) {
			if ((north_region != id1 || south_region != id2) && (north_region != id2 || south_region != id1)) {
				allow_vertical = false;
			}
		}

		if (allow_horizontal && (east_region != id1 || west_region != id2) && (east_region != id2 || west_region != id1)) {
			allow_horizontal = false;
		}

		if (allow_horizontal && allow_vertical) {
			if (vertical_length < horizontal_length) {
				allow_horizontal = false;
			} else {
				allow_vertical = false;
			}
		}

		Rect bridge(0, 0, 0, 0);
		int max_len = tries / 25 + RMGInitialMaximumBridgeLength;

		if (allow_horizontal && horizontal_length < max_len) {
			bridge = Rect(west.X, west.Y, east.X - west.X + 1, 3);
		} else if (allow_vertical && vertical_length < max_len) {
			bridge = Rect(north.X, north.Y, 3, south.Y - north.Y + 1);
		}

		if (bridge.Is_Valid() && allow_horizontal) {
			if (Is_Bridge_Allowed(bridge)) {
				for (int y = bridge.Y; y < bridge.Y + bridge.Height; y++) {
					for (int x = bridge.X; x < bridge.X + bridge.Width; x++) {
						if (x == bridge.X) {
							Map[Cell(x, y)].Overlay = OVERLAY_LOWBRIDGE_21;
						} else if (x == bridge.X + bridge.Width - 1) {
							Map[Cell(x, y)].Overlay = OVERLAY_LOWBRIDGE_19;
						} else {
							Map[Cell(x, y)].Overlay = (OverlayType)(OVERLAY_LOWBRIDGE_01 + (x % 4));
						}
						Map[Cell(x, y)].OverlayData = y - bridge.Y;
					}
				}

				if (MapGeneratorClass::Can_Place_Paved_Road_End(Rect(bridge.X + bridge.Width, bridge.Y - 2, 6, 6), false) && Pick_Random_UInt(0, 1)) {
					MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoads + 10), Cell(bridge.X + bridge.Width, bridge.Y));
				} else {
					MapGeneratorClass::Place_Tile(IsometricTileTypeClass::PavedRoadEnds, Cell(bridge.X + bridge.Width, bridge.Y));
				}

				if (MapGeneratorClass::Can_Place_Paved_Road_End(Rect(bridge.X - 6, bridge.Y - 2, 6, 6), false) && Pick_Random_UInt(0, 1)) {
					MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoads + 9), Cell(bridge.X - 4, bridge.Y));
				} else {
					MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoadEnds + 2), Cell(bridge.X - 1, bridge.Y));
				}

				if (!Place_Bridge_Hut(Rect(bridge.X, bridge.Y - 1, 2, 5))) {
					Place_Bridge_Hut(Rect(bridge.X - 1, bridge.Y - 2, 3, 7));
				}

				if (!Place_Bridge_Hut(Rect(bridge.X + bridge.Width - 2, bridge.Y - 1, 2, 5))) {
					Place_Bridge_Hut(Rect(bridge.X + bridge.Width - 2, bridge.Y - 2, 3, 7));
				}

				result = true;
			}
		} else if (bridge.Is_Valid() && allow_vertical && Is_Bridge_Allowed(bridge)) {
			for (int y = bridge.Y; y < bridge.Y + bridge.Height; y++) {
				for (int x = bridge.X; x < bridge.X + bridge.Width; x++) {
					if (y == bridge.Y) {
						Map[Cell(x, y)].Overlay = OVERLAY_LOWBRIDGE_23;
					} else if (y == bridge.Y + bridge.Height - 1) {
						Map[Cell(x, y)].Overlay = OVERLAY_LOWBRIDGE_25;
					} else {
						Map[Cell(x, y)].Overlay = (OverlayType)(OVERLAY_LOWBRIDGE_10 + (y % 4));
					}
					Map[Cell(x, y)].OverlayData = x - bridge.X;
				}
			}

			if (MapGeneratorClass::Can_Place_Paved_Road_End(Rect(bridge.X - 2, bridge.Y - 6, 7, 6), false) && Pick_Random_UInt(0, 1)) {
				MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoads + 13), Cell(bridge.X, bridge.Y - 4));
			} else {
				MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoadEnds + 1), Cell(bridge.X, bridge.Y - 1));
			}

			if (MapGeneratorClass::Can_Place_Paved_Road_End(Rect(bridge.X - 2, bridge.Y + bridge.Height, 7, 6), false) && Pick_Random_UInt(0, 1)) {
				MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoads + 12), Cell(bridge.X, bridge.Y + bridge.Height));
			} else {
				MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoadEnds + 3), Cell(bridge.X, bridge.Y + bridge.Height));
			}

			if (!Place_Bridge_Hut(Rect(bridge.X - 1, bridge.Y, 5, 2))) {
				Place_Bridge_Hut(Rect(bridge.X - 2, bridge.Y - 1, 7, 3));
			}

			if (!Place_Bridge_Hut(Rect(bridge.X - 1, bridge.Y + bridge.Height - 2, 5, 2))) {
				Place_Bridge_Hut(Rect(bridge.X - 2, bridge.Y + bridge.Height - 2, 7, 3));
			}

			result = true;
		}
	}

	return(result);
}

// FUNCTION: GAMEMD 0x005902C0
bool MapRegionClass::Is_Bridge_Allowed(Rect const & rect) const
{
	int height = Map[Cell(rect.X, rect.Y)].Height;

	if (My_In_Radar(Cell(rect.X, rect.Y)) &&
		My_In_Radar(Cell(rect.X + rect.Width - 1, rect.Y)) &&
		My_In_Radar(Cell(rect.X, rect.Y + rect.Height - 1)) &&
		My_In_Radar(Cell(rect.X + rect.Width - 1,rect.Y + rect.Height - 1))) {
		for (int y = rect.Y; y < rect.Y + rect.Height + 1; y++) {
			for (int x = rect.X; x < rect.X + rect.Width + 1; x++) {
				CellClass *cptr = &Map[Cell(x,y)];
				if (cptr->Overlay != OVERLAY_NONE) {
					return(false);
				}
				if (cptr->Height != height) {
					return(false);
				}
				if (!cptr->Is_Tile_Clear() && !cptr->Is_Tile_With_Water()) {
					return(false);
				}
			}
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005904B0
bool MapRegionClass::Place_Bridge_Hut(Rect const & rect) const
{
	for (int y = rect.Y; y < rect.Y + rect.Height + 1; y++) {
		for (int x = rect.X; x < rect.X + rect.Width + 1; x++) {
			CellClass *cptr = &Map[Cell(x,y)];
			if (cptr->Overlay == OVERLAY_NONE && cptr->Is_Tile_Clear() && cptr->Cell_Occupier() == NULL) {
				HouseClass *hptr = HouseClass::House_From_HousesType(HouseTypeClass::From_Name("Neutral"));
				StructType caba = BuildingTypeClass::From_Name("CABHUT");
				BuildingClass *thehut = new BuildingClass(BuildingTypes[caba], hptr);
				thehut->Unlimbo(cptr->CellID);
				return(true);
			}
		}
	}
	return(false);
}

extern int const RMGConnectionRegionSizeThreshold = 50;
extern int const RMGRegionConnectionAttemptLimit = 100;

// FUNCTION: GAMEMD 0x005905D0
void MapRegionClass::Make_Region_Connections(void)
{
	if (ContainsWater) {
		for (int i = 0; i < NeighborRegions->Count() - 1; i++) {
			MapRegionClass * region = From_ID((*NeighborRegions)[i]);
			if (region->NeighborRegions->Count() > 1 || region->CellCount > RMGConnectionRegionSizeThreshold) {
				for (int k = i + 1; k < NeighborRegions->Count(); k++) {
					MapRegionClass * region2 = From_ID((*NeighborRegions)[k]);
					if ((region2->NeighborRegions->Count() > 1 || region2->CellCount > RMGConnectionRegionSizeThreshold)
							&& !region2->ContainsWater) {
						if (region2->CellHeight == region->CellHeight && region->CellHeight == CellHeight) {
							Connect_Regions_With_Bridge(region, region2);
						}
					}
				}
			}
		}
	} else {
		for (int i = 0; i < NeighborRegions->Count(); i++) {
			MapRegionClass * region = From_ID((*NeighborRegions)[i]);
			if (region->ID > ID && region->CellHeight != CellHeight) {
				int total = 0;
				int target = ((int)Pick_Random_UInt(0, 100) < RandomMapGen.SeedData.Accessibility ? Pick_Random_UInt(1, 2) : 0) + 1;

				int tries = 0;

				int id1 = region->CellHeight > CellHeight ? region->ID : ID;
				int id2 = region->CellHeight > CellHeight ? ID : region->ID;

				MapRegionClass * region2 = From_ID(id1);
				DynamicVectorClass<Cell> * cells = region2->Build_Border_Cell_List();

				while (total < target && tries < RMGRegionConnectionAttemptLimit) {
					Cell cell = (*cells)[Pick_Random_UInt(0, cells->Count() - 1)];
					if (Map.In_Local_Radar(cell)) {
						total += region2->Connect_Regions_With_Ramp(cell, id2,
								(float)tries / RMGRegionConnectionAttemptLimit) ? 1 : 0;
					}
					tries++;
				}
				if (total == 0) {
					HasConnections = false;
				}

				delete cells;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00590970
bool MapRegionClass::Connect_Regions_With_Ramp(Cell const & cell, int region_id, float threshold)
{
	bool valid = true;
	unsigned mask = Build_Neighbor_Region_Mask(cell, valid, region_id, threshold);
	if (!valid) {
		return(false);
	}

	bool result = false;

	if (mask == (MG_FACINGF_N | MG_FACINGF_NE | MG_FACINGF_E | MG_FACINGF_SE | MG_FACINGF_S | MG_FACINGF_SW | MG_FACINGF_W | MG_FACINGF_NW)) {
		return(false);
	}

	{
		Cell c1;
		Cell c2;

		if ((mask & (MG_FACINGF_N | MG_FACINGF_E)) == (MG_FACINGF_N | MG_FACINGF_E)
			&& (mask & (MG_FACINGF_S | MG_FACINGF_SW | MG_FACINGF_W)) == 0) {
			c1.X = cell.X - 1;
			c1.Y = cell.Y - 5;
			c2.X = cell.X + 5;
			c2.Y = cell.Y + 1;
			if ((mask & MG_FACINGF_NW) != 0) {
				++c1.Y;
			}
			if ((mask & MG_FACINGF_SE) != 0) {
				--c2.X;
			}
			result = Build_Corner_Ramp_SW(c1, c2, region_id);
		}

		if (!result && (mask & (MG_FACINGF_E | MG_FACINGF_S)) == (MG_FACINGF_E | MG_FACINGF_S)
			&& (mask & (MG_FACINGF_NE | MG_FACINGF_SW)) == 0) {
			c1.X = cell.X + 5;
			c1.Y = cell.Y - 1;
			c2.X = cell.X - 1;
			c2.Y = cell.Y + 5;
			if ((mask & MG_FACINGF_SW) != 0) {
				--c2.Y;
			}
			if ((mask & MG_FACINGF_NE) != 0) {
				--c1.X;
			}
			result = Build_Corner_Ramp_NW(c1, c2, region_id);
		}

		if (!result && (mask & (MG_FACINGF_S | MG_FACINGF_W)) == (MG_FACINGF_S | MG_FACINGF_W)
			&& (mask & (MG_FACINGF_N | MG_FACINGF_NE | MG_FACINGF_E)) == 0) {
			c1.X = cell.X + 1;
			c1.Y = cell.Y + 5;
			c2.X = cell.X - 5;
			c2.Y = cell.Y - 1;
			if ((mask & MG_FACINGF_NW) != 0) {
				--c2.X;
			}
			if ((mask & MG_FACINGF_SE) != 0) {
				--c1.Y;
			}
			result = Build_Corner_Ramp_NE(c1, c2, region_id);
		}

		if (!result && (mask & (MG_FACINGF_N | MG_FACINGF_W)) == (MG_FACINGF_N | MG_FACINGF_W)
			&& (mask & (MG_FACINGF_E | MG_FACINGF_SE | MG_FACINGF_S)) == 0) {
			c1.X = cell.X - 5;
			c1.Y = cell.Y + 1;
			c2.X = cell.X + 1;
			c2.Y = cell.Y - 5;
			if ((mask & MG_FACINGF_NE) != 0) {
				++c2.Y;
			}
			if ((mask & MG_FACINGF_SW) != 0) {
				++c1.X;
			}
			result = Build_Corner_Ramp_NE(c1, c2, region_id);
		}

		if (!result && (mask & (MG_FACINGF_SW | MG_FACINGF_W | MG_FACINGF_NW)) == 0
			&& (mask & (MG_FACINGF_N | MG_FACINGF_S)) != 0) {
			c1.X = cell.X - 1;
			c1.Y = cell.Y - 4;
			c2.X = c1.X;
			c2.Y = cell.Y + 4;
			if ((mask & MG_FACINGF_N) != 0) {
				++c1.Y;
				++c2.Y;
			}
			if ((mask & MG_FACINGF_S) != 0) {
				--c2.Y;
				--c1.Y;
			}

			c1.X += Pick_Random_UInt(0, 1);
			c2.X += Pick_Random_UInt(0, 1);

			result = Build_West_Ramp(c1, c2, region_id);
		}

		if (!result && (mask & (MG_FACINGF_NE | MG_FACINGF_E | MG_FACINGF_SE)) == 0
			&& (mask & (MG_FACINGF_N | MG_FACINGF_S)) != 0) {
			c1.X = cell.X + 1;
			c1.Y = cell.Y + 4;
			c2.X = c1.X;
			c2.Y = cell.Y - 4;
			if ((mask & MG_FACINGF_N) != 0) {
				++c2.Y;
				++c1.Y;
			}
			if ((mask & MG_FACINGF_S) != 0) {
				--c1.Y;
				--c2.Y;
			}

			c1.X += Pick_Random_UInt(0, 1) - 1;
			c2.X += Pick_Random_UInt(0, 1) - 1;

			result = Build_East_Ramp(c1, c2, region_id);
		}

		if (!result && (mask & (MG_FACINGF_N | MG_FACINGF_NE | MG_FACINGF_NW)) == 0
			&& (mask & (MG_FACINGF_E | MG_FACINGF_W)) != 0) {
			c1.X = cell.X + 4;
			c1.Y = cell.Y - 1;
			c2.X = cell.X - 4;
			c2.Y = c1.Y;
			if ((mask & MG_FACINGF_W) != 0) {
				++c2.X;
				++c1.X;
			}
			if ((mask & MG_FACINGF_E) != 0) {
				--c1.X;
				--c2.X;
			}

			c1.Y += Pick_Random_UInt(0, 1);
			c2.Y += Pick_Random_UInt(0, 1);

			result = Build_North_Ramp(c1, c2, region_id);
		}

		if (!result && (mask & (MG_FACINGF_SE | MG_FACINGF_S | MG_FACINGF_SW)) == 0
			&& (mask & (MG_FACINGF_E | MG_FACINGF_W)) != 0) {
			c1.X = cell.X - 4;
			c1.Y = cell.Y + 1;
			c2.X = cell.X + 4;
			c2.Y = c1.Y;
			if ((mask & MG_FACINGF_W) != 0) {
				++c1.X;
				++c2.X;
			}
			if ((mask & MG_FACINGF_E) != 0) {
				--c2.X;
				--c1.X;
			}

			c1.Y += Pick_Random_UInt(0, 1) - 1;
			c2.Y += Pick_Random_UInt(0, 1) - 1;

			result = Build_South_Ramp(c1, c2, region_id);
		}
	}

	if (threshold > 0.5f) {
		if (!result) {
			if ((mask & MG_FACINGF_S) == 0) {
				Cell first(cell.X - 4, cell.Y + 1);
				Cell second(cell.X + 4, cell.Y + 1);
				result = Build_South_Ramp(first, second, region_id);
			}

			if (!result && (mask & MG_FACINGF_E) == 0) {
				Cell first(cell.X + 1, cell.Y + 4);
				Cell second(cell.X + 1, cell.Y - 4);
				result = Build_East_Ramp(first, second, region_id);
			}

			if (!result && (mask & MG_FACINGF_S) == 0) {
				Cell first(cell.X + 4, cell.Y - 1);
				Cell second(cell.X - 4, cell.Y - 1);
				result = Build_North_Ramp(first, second, region_id);
			}

			if (!result && (mask & MG_FACINGF_W) == 0) {
				Cell first(cell.X - 1, cell.Y - 4);
				Cell second(cell.X - 1, cell.Y + 4);
				result = Build_West_Ramp(first, second, region_id);
			}
		}
	}

	return(result);
}

extern int const RMGNeighborPatchWidth = 5;
extern int const RMGNeighborPatchHeight = 5;

// FUNCTION: GAMEMD 0x00590FD0
unsigned MapRegionClass::Build_Neighbor_Region_Mask(Cell const & cell, bool & valid, int unknown, float threshold)
{
	static const double lo = 5.0;
	static const double hi = 15.0;
	int min_count = (int)(((hi - lo) * (1.0f - threshold)) + lo);
	Cell c = (cell - Cell(RMGNeighborPatchWidth / 2, RMGNeighborPatchHeight / 2));
	int ox = c.X;
	int oy = c.Y;

	if (!MapGeneratorClass::Region_Cell_Count_At_Least(Rect(ox, oy, RMGNeighborPatchWidth, RMGNeighborPatchHeight),
			ID, unknown, min_count)) {
		valid = false;
		return(0);
	}

	unsigned mask = 0;
	for (int y = 0; y < 3; y++) {
		for (int x = 0; x < 3; x++) {
			if (y != 1 || x != 1) {
				if (MapGeneratorClass::Region_Cell_Count_At_Least(Rect(ox + RMGNeighborPatchWidth * (x - 1),
						oy + RMGNeighborPatchHeight * (y - 1), RMGNeighborPatchWidth, RMGNeighborPatchHeight),
						ID, unknown, min_count)) {
					static int _facing_bits[3][3] = {
						MG_FACINGF_NW, MG_FACINGF_N, MG_FACINGF_NE,
						MG_FACINGF_W, 0, MG_FACINGF_E,
						MG_FACINGF_SW, MG_FACINGF_S, MG_FACINGF_SE
					};
					mask |= _facing_bits[y][x];
				}
			}
		}
	}

	return(mask);
}

// FUNCTION: GAMEMD 0x005910F0
bool MapRegionClass::Build_South_Ramp(Cell const & first, Cell const & second, int lowRegion)
{
	static int heights[5] = {3, 2, 1, 0, 0};
	static int ramps[10] = {11, 15, 15, 15, 7, 12, 16, 16, 16, 8};
	Rect area(first.X - 5, (first.Y < second.Y ? first.Y : second.Y) - 3, second.X - first.X + 9,
			  (first.Y > second.Y ? first.Y : second.Y) - (first.Y < second.Y ? first.Y : second.Y) + 11);
	if (!Is_Ramp_Area_Clear(area, lowRegion)) {
		return false;
	}
	int drift = second.Y - first.Y;
	int span = abs(drift);
	int width = second.X - first.X;
	if (span > width - 5) {
		return false;
	}
	int half = (width + 1) / 2 + 3;
	Flatten_Area(Rect(area.X, first.Y + 1, half + 2, area.Y + area.Height - first.Y + 1), lowRegion);
	Flatten_Area(Rect(second.X - half + 3, second.Y + 1, half + 2, area.Y + area.Height - second.Y + 1),
				 lowRegion);
	Flatten_Area(Rect(area.X + 4, area.Y + 2, half - 2, first.Y - area.Y - 1));
	Flatten_Area(Rect(second.X - half + 2, area.Y + 2, half - 1, second.Y - area.Y - 1));
	MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces), first,
								  lowRegion, CellHeight);
	MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 1),
								  second - Cell(2, 0), lowRegion, CellHeight);
	Cell tail(0, 0);
	if (drift != 0) {
		int pick = Pick_Random_UInt(0, 1);
		Cell bias;
		bias.X = 0;
		int down = drift > 0;
		bias.Y = drift < 0 ? -1 : 0;
		if (pick == 1) {
			tail += Cell(span, drift);
		} else {
			bias.X = (second - Cell(span, 0)).X - first.X - 5;
		}
		for (int forward = 0; forward < span; forward++) {
			for (int row = 0; row < ARRAY_SIZE(heights); row++) {
				short offset = down ? forward : -forward;
				Cell position = Cell(first.X + 3, first.Y) + Cell(forward, row) + bias;
				position = Cell(position.X, position.Y + offset);
				CellClass & target = Map[position];
				target.Height = CellHeight + heights[row] - 4;
				target.Ramp = ramps[5 * down + row];
				target.ITType = (IsometricTileType)(IsometricTileTypeClass::RampStart + target.Ramp - 1);
				target.SubTile = 0;
			}
		}
	}
	for (int column = 0; column < second.X - first.X - span - 5; column++) {
		for (int row = 0; row < 4; row++) {
			Cell position = Cell(first.X + 3, first.Y) + Cell(column, row) + tail;
			CellData::Set_Region(position, lowRegion);
			CellClass & target = Map[position];
			target.Height = CellHeight - row - 1;
			target.Ramp = 4;
			target.ITType = (IsometricTileType)(IsometricTileTypeClass::RampStart + 3);
			target.SubTile = 0;
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x00591740
bool MapRegionClass::Build_East_Ramp(Cell const & first, Cell const & second, int lowRegion)
{
	static int heights[5] = {3, 2, 1, 0, 0};
	static int ramps[10] = {10, 14, 14, 14, 6, 11, 15, 15, 15, 7};
	Rect area((first.X < second.X ? first.X : second.X) - 3, second.Y - 4,
			  (first.X > second.X ? first.X : second.X) - (first.X < second.X ? first.X : second.X) + 11,
			  first.Y - second.Y + 9);
	if (!Is_Ramp_Area_Clear(area, lowRegion)) {
		return false;
	}
	int drift = second.X - first.X;
	int span = abs(drift);
	int height = first.Y - second.Y;
	if (span > height - 5) {
		return false;
	}
	int half = (height + 1) / 2 + 2;
	Flatten_Area(Rect(first.X + 1, first.Y - half + 2, 7, half + 3), lowRegion);
	Flatten_Area(Rect(second.X + 1, area.Y, 7, half + 2), lowRegion);
	Flatten_Area(Rect(area.X + 2, first.Y - half + 2, first.X - area.X - 1, half - 1));
	Flatten_Area(Rect(area.X + 2, second.Y, second.X - area.X - 1, half - 2));
	MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 2),
								  first - Cell(0, 2), lowRegion, CellHeight);
	MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 3), second,
								  lowRegion, CellHeight);
	Cell tail(0, 0);
	if (drift != 0) {
		int pick = Pick_Random_UInt(0, 1);
		int down = drift > 0;
		Cell bias(drift < 0 ? -1 : 0, 0);
		if (pick == 1) {
			tail += Cell(drift, -span);
		} else {
			bias -= Cell(0, first.Y - (short)span - second.Y - 5);
		}
		for (int forward = 0; forward < span; forward++) {
			for (int row = 0; row < ARRAY_SIZE(heights); row++) {
				short offset = down ? forward : -forward;
				Cell position = Cell(first.X, first.Y - 3) + Cell(row, -forward) + bias;
				position = Cell(position.X + offset, position.Y);
				CellClass & target = Map[position];
				target.Height = CellHeight + heights[row] - 4;
				target.Ramp = ramps[5 * down + row];
				target.ITType = (IsometricTileType)(IsometricTileTypeClass::RampStart + target.Ramp - 1);
				target.SubTile = 0;
			}
		}
	}
	for (int column = 0; column < first.Y - second.Y - span - 5; column++) {
		for (int row = 0; row < 4; row++) {
			Cell position = Cell(first.X, first.Y - 3) + Cell(row, -column) + tail;
			CellData::Set_Region(position, lowRegion);
			CellClass & target = Map[position];
			target.Height = CellHeight - row - 1;
			target.Ramp = 3;
			target.ITType = (IsometricTileType)(IsometricTileTypeClass::RampStart + 2);
			target.SubTile = 0;
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x00591D80
bool MapRegionClass::Build_North_Ramp(
	Cell const &first,
	Cell const &second,
	int lowRegion)
{
	static int heights[5] = {3, 2, 1, 0, 0};
	static int ramps[10] = {10, 14, 14, 14, 6, 9, 13, 13, 13, 5};

	Rect area(
		second.X - 4,
		(first.Y < second.Y ? first.Y : second.Y) - 7,
		first.X - second.X + 8,
		(first.Y > second.Y ? first.Y : second.Y)
			- (first.Y < second.Y ? first.Y : second.Y) + 11);

	if (!Is_Ramp_Area_Clear(area, lowRegion)) {
		return false;
	}

	int drift = second.Y - first.Y;
	int span = abs(drift);
	int width = first.X - second.X;

	if (span > width - 5) {
		return false;
	}

	int half = (width + 1) / 2 + 3;

	Flatten_Area(
		Rect(area.X, area.Y, half + 2, second.Y - area.Y),
		lowRegion);
	Flatten_Area(
		Rect(first.X - half + 2, area.Y, half + 3, first.Y - area.Y),
		lowRegion);
	Flatten_Area(
		Rect(second.X, second.Y, half - 2,
			 area.Y + area.Height - second.Y - 2));
	Flatten_Area(
		Rect(first.X - half + 2, first.Y, half - 1,
			 area.Y + area.Height - first.Y - 2));

	MapGeneratorClass::Place_Tile(
		(IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 4),
		second - Cell(0, 3), lowRegion, CellHeight);
	MapGeneratorClass::Place_Tile(
		(IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 5),
		first - Cell(2, 3), lowRegion, CellHeight);
	MapGeneratorClass::Place_Tile(
		(IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 6),
		first - Cell(1, 1), lowRegion, CellHeight);

	Cell tail(0, 0);

	if (drift != 0) {
		int pick = Pick_Random_UInt(0, 1);
		Cell bias;
		bias.X = 0;

		int down = drift > 0;
		bias.Y = drift < 0;

		if (pick == 1) {
			tail += Cell(span, -drift);
		} else {
			bias.X = (first - Cell(span, 0)).X - second.X - 5;
		}

		for (int forward = 0; forward < span; forward++) {
			for (int row = 0; row < ARRAY_SIZE(heights); row++) {
				short offset = down ? -forward : forward;
				Cell position =
					Cell(second.X + 3, second.Y)
					+ Cell(forward, -row) + bias;
				position = Cell(position.X, position.Y + offset);

				CellClass &target = Map[position];
				short height = heights[row];
				target.Height = height + CellHeight - 4;
				target.Ramp = (unsigned char)ramps[5 * down + row];
				target.ITType = (IsometricTileType)(
					IsometricTileTypeClass::RampStart + target.Ramp - 1);
				target.SubTile = 0;
			}
		}
	}

	for (int column = 0;
		 column < first.X - second.X - span - 5;
		 column++) {
		for (int row = 0; row < 4; row++) {
			Cell position =
				Cell(second.X + 3, second.Y)
				+ Cell(column, -row) + tail;

			CellData::Set_Region(position, lowRegion);
			CellClass &target = Map[position];
			target.Height = CellHeight - row - 1;
			target.Ramp = 2;
			target.ITType = (IsometricTileType)(
				IsometricTileTypeClass::RampStart + 1);
			target.SubTile = 0;
		}
	}

	return true;
}

// FUNCTION: GAMEMD 0x00592440
bool MapRegionClass::Build_West_Ramp(
	Cell const & cell1, Cell const & cell2, int region_id)
{
	Rect rect(
		MIN(cell1.X, cell2.X) - 7,
		cell1.Y - 4,
		MAX(cell1.X, cell2.X) - MIN(cell1.X, cell2.X) + 11,
		cell2.Y - cell1.Y + 9);

	if (!Is_Ramp_Area_Clear(rect, region_id)) {
		return(false);
	}

	int dx = cell2.X - cell1.X;
	int abs_dx = abs(dx);
	if (abs_dx > cell2.Y - cell1.Y - 5) {
		return(false);
	}

	int half = (cell2.Y - cell1.Y + 1) / 2 + 2;

	Flatten_Area(
		Rect(rect.X, rect.Y, cell1.X - rect.X, half + 2),
		region_id);
	Flatten_Area(
		Rect(rect.X, cell2.Y - half + 3, cell2.X - rect.X, half + 2),
		region_id);
	Flatten_Area(
		Rect(cell1.X, cell1.Y,
			 rect.X + rect.Width - cell1.X - 1, half - 1));
	Flatten_Area(
		Rect(cell2.X, cell2.Y - half + 3,
			 rect.X + rect.Width - cell2.X - 1, half - 2));

	MapGeneratorClass::Place_Tile(
		(IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 7),
		cell1 - Cell(3, 0), region_id, CellHeight);
	MapGeneratorClass::Place_Tile(
		(IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 8),
		cell2 - Cell(3, 2), region_id, CellHeight);
	MapGeneratorClass::Place_Tile(
		(IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 9),
		cell2 - Cell(1, 1), region_id, CellHeight);

	Cell tail(0, 0);

	if (dx != 0) {
		int rsel = Pick_Random_UInt(0, 1);

		int right = dx > 0;
		Cell bias(dx > 0, 0);

		if (rsel == 1) {
			tail += Cell(dx, abs_dx);
		} else {
			bias += Cell(0, cell2.Y - abs_dx - cell1.Y - 5);
		}

		int forward = 0;
		if (abs_dx > 0) {
			int backward = 0;
			do {
				static int _heights[] = {3, 2, 1, 0, 0};
				static int _ramps[] = {9, 13, 13, 13, 5, 12, 16, 16, 16, 8};

				for (int row = 0; row < 5; row++) {
					short add_x = right ? forward : backward;

					Cell cell;
					Cell pos =
						Cell(cell1.X, cell1.Y + 3)
						+ Cell(-row, forward)
						+ bias;
					cell = Cell(pos.X + add_x, pos.Y);

					CellClass * cellptr = &Map[cell];

					cellptr->Height = CellHeight + _heights[row] - 4;
					cellptr->Ramp = _ramps[5 * right + row];
					cellptr->ITType = (IsometricTileType)(
						IsometricTileTypeClass::RampStart
						+ cellptr->Ramp - 1);
					cellptr->SubTile = 0;
				}

				forward++;
				backward--;
			} while (forward < abs_dx);
		}
	}

	for (int y = 0; y < cell2.Y - cell1.Y - abs_dx - 5; y++) {
		for (int i = 0; i < 4; i++) {
			Cell cell = Cell(cell1.X, cell1.Y + 3) + Cell(-i, y) + tail;
			CellData::Set_Region(cell, region_id);
			CellClass * cellptr = &Map[cell];
			cellptr->Height = CellHeight - i - 1;
			cellptr->Ramp = 1;
			cellptr->ITType = IsometricTileTypeClass::RampStart;
			cellptr->SubTile = 0;
		}
	}

	return(true);
}

// FUNCTION: GAMEMD 0x00592AF0
bool MapRegionClass::Build_Corner_Ramp_SE(Cell const & cell1, Cell const & cell2, int region_id)
{
	int dx = cell2.X - cell1.X;
	if (dx >= 3) {
		int dy = cell1.Y - cell2.Y;
		if (dy >= 3) {
			Rect rect(cell1.X - 2, cell2.Y - 2, dx + 10, dy + 10);
			if (Is_Ramp_Area_Clear(rect, region_id)) {

				Flatten_Area(Rect(rect.X, cell1.Y + 1, rect.Width, 7), region_id);
				Flatten_Area(Rect(cell2.X + 1, rect.Y, 7, rect.Height), region_id);
				Flatten_Area(Rect(cell1.X, cell1.Y - 1, 1, 2));
				Flatten_Area(Rect(cell2.X - 1, cell2.X, 2, 1));
				Flatten_Area(Rect(cell1.X + 1, cell2.Y + 1, cell2.X - cell1.X - 1, cell1.Y - cell2.Y - 1));

				MapGeneratorClass::Place_Tile(IsometricTileTypeClass::SlopeSetPieces, cell1, region_id, CellHeight);
				MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 3), cell2, region_id, CellHeight);

				for (int i = 0; i < 4; ++i) {
					Cell const & offset = Cell(i, i);
					CellClass * cptr = &Map[Cell(cell2.X + offset.X, cell1.Y + offset.Y)];
					cptr->Height = CellHeight - (char)i - 1;
					cptr->Ramp = 7;
					cptr->ITType = (IsometricTileType)(IsometricTileTypeClass::RampStart + 6);
					cptr->SubTile = 0;
				}

				for (int j = 0; j < 4; ++j) {
					for (int k = 0; k < cell2.X - cell1.X + j - 3; ++k) {
						CellClass * cptr = &Map[Cell(cell1.X + k + 3, cell1.Y + j)];
						cptr->Height = CellHeight - (char)j - 1;
						cptr->Ramp = 4;
						cptr->ITType = (IsometricTileType)(IsometricTileTypeClass::RampStart + 3);
						cptr->SubTile = 0;
					}
				}

				for (int m = 0; m < 4; ++m) {
					for (int n = 0; n < cell1.Y - cell2.Y + m - 3; ++n) {
						CellClass * cptr = &Map[Cell(cell2.X + m, cell2.Y + n + 3)];
						cptr->Height = CellHeight - (char)m - 1;
						cptr->Ramp = 3;
						cptr->ITType = (IsometricTileType)(IsometricTileTypeClass::RampStart + 2);
						cptr->SubTile = 0;
					}
				}

				return(true);
			}
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00593030
bool MapRegionClass::Build_Corner_Ramp_NE(
	Cell const & cell1, Cell const & cell2, int region_id)
{
	int dx = cell1.X - cell2.X;
	if (dx >= 3) {
		int dy = cell1.Y - cell2.Y;
		if (dy >= 3) {
			Rect rect(
				cell2.X - 2, cell2.Y - 7, dx + 10,
				cell1.Y - cell2.Y + 10);

			if (Is_Ramp_Area_Clear(rect, region_id)) {
				Flatten_Area(
					Rect(rect.X, rect.Y, rect.Width, 7),
					region_id);
				Flatten_Area(
					Rect(cell1.X + 1, rect.Y, 7, rect.Height),
					region_id);
				Flatten_Area(Rect(cell2.X, cell2.Y, 1, 2));
				Flatten_Area(Rect(cell1.X - 1, cell1.Y, 2, 1));
				Flatten_Area(Rect(
					cell2.X + 1, cell2.Y + 1,
					cell1.X - cell2.X - 1,
					cell1.Y - cell2.Y - 1));

				MapGeneratorClass::Place_Tile(
					(IsometricTileType)(
						IsometricTileTypeClass::SlopeSetPieces + 2),
					cell1 - Cell(0, 2), region_id, CellHeight);
				MapGeneratorClass::Place_Tile(
					(IsometricTileType)(
						IsometricTileTypeClass::SlopeSetPieces + 4),
					cell2 - Cell(0, 3), region_id, CellHeight);

				for (int i = 0; i < 4; ++i) {
					CellClass * cptr =
						&Map[Cell(cell1.X + i, cell2.Y - i)];
					cptr->Height = CellHeight - (char)i - 1;
					cptr->Ramp = 6;
					cptr->ITType = (IsometricTileType)(
						IsometricTileTypeClass::RampStart + 5);
					cptr->SubTile = 0;
				}

				for (int j = 0; j < 4; ++j) {
					for (int k = 0;
						k < cell1.Y - cell2.Y + j - 3;
						++k) {
						CellClass * cptr = &Map[Cell(
							cell1.X + j, cell1.Y - k - 3)];
						cptr->Height = CellHeight - (char)j - 1;
						cptr->Ramp = 3;
						cptr->ITType = (IsometricTileType)(
							IsometricTileTypeClass::RampStart + 2);
						cptr->SubTile = 0;
					}
				}

				for (int m = 0; m < 4; ++m) {
					for (int n = 0;
						n < cell1.X - cell2.X + m - 3;
						++n) {
						CellClass * cptr = &Map[Cell(
							cell2.X + n + 3, cell2.Y - m)];
						cptr->Height = CellHeight - (char)m - 1;
						cptr->Ramp = 2;
						cptr->ITType = (IsometricTileType)(
							IsometricTileTypeClass::RampStart + 1);
						cptr->SubTile = 0;
					}
				}

				return true;
			}
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00593550
bool MapRegionClass::Build_Corner_Ramp_NW(Cell const & cell2, Cell const & cell1, int region_id)
{
	int dx = cell2.X - cell1.X;
	if (dx >= 3) {
		int dy = cell1.Y - cell2.Y;
		if (dy >= 3) {
			Rect rect(cell1.X - 7, cell2.Y - 7, dx + 10, dy + 10);
			if (Is_Ramp_Area_Clear(rect, region_id)) {

				Flatten_Area(Rect(rect.X, rect.Y, rect.Width, 7), region_id);
				Flatten_Area(Rect(rect.X, rect.Y, 7, rect.Height), region_id);
				Flatten_Area(Rect(cell2.X, cell2.Y, 1, 2));
				Flatten_Area(Rect(cell1.X, cell1.Y, 2, 1));
				Flatten_Area(Rect(cell1.X + 1, cell2.Y + 1, cell2.X - cell1.X - 1, cell1.Y - cell2.Y - 1));

				MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 5), cell2 - Cell(2, 3), region_id, CellHeight);
				MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 6), cell2 - Cell(1, 1), region_id, CellHeight);
				MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 8), cell1 - Cell(3, 2), region_id, CellHeight);
				MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 9), cell1 - Cell(1, 1), region_id, CellHeight);

				for (int i = 0; i < 4; ++i) {
					CellClass * cptr = &Map[Cell(cell1.X - i, cell2.Y - i)];
					cptr->Height = CellHeight - (char)i - 1;
					cptr->Ramp = 5;
					cptr->ITType = (IsometricTileType)(IsometricTileTypeClass::RampStart + 4);
					cptr->SubTile = 0;
				}

				for (int j = 0; j < 4; ++j) {
					for (int k = 0; k < cell2.X - cell1.X + j - 3; ++k) {
						CellClass * cptr = &Map[Cell(cell2.X - k - 3, cell2.Y - j)];
						cptr->Height = CellHeight - (char)j - 1;
						cptr->Ramp = 2;
						cptr->ITType = (IsometricTileType)(IsometricTileTypeClass::RampStart + 1);
						cptr->SubTile = 0;
					}
				}

				for (int m = 0; m < 4; ++m) {
					for (int n = 0; n < cell1.Y - cell2.Y + m - 3; ++n) {
						CellClass * cptr = &Map[Cell(cell1.X - m, cell1.Y - n - 3)];
						cptr->Height = CellHeight - (char)m - 1;
						cptr->Ramp = 1;
						cptr->ITType = IsometricTileTypeClass::RampStart;
						cptr->SubTile = 0;
					}
				}

				return(true);
			}
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00593AF0
bool MapRegionClass::Build_Corner_Ramp_SW(Cell const & cell1, Cell const & cell2, int region_id)
{
	int dx = cell2.X - cell1.X;
	if (dx >= 3) {
		int dy = cell2.Y - cell1.Y;
		if (dy >= 3) {
			Rect rect(cell1.X - 7, cell1.Y - 4, dx + 10, dy + 10);
			if (Is_Ramp_Area_Clear(rect, region_id)) {
				Flatten_Area(Rect(rect.X, rect.Y, 7, rect.Height), region_id);
				Flatten_Area(Rect(rect.X, cell2.Y + 1, rect.Width, 7), region_id);
				Flatten_Area(Rect(cell1.X, cell1.Y, 2, 1));
				Flatten_Area(Rect(cell2.X, cell2.Y - 1, 1, 2));
				Flatten_Area(Rect(cell1.X + 1, cell1.Y + 1, cell2.X - cell1.X - 1, cell2.Y - cell1.Y - 1));

				MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 7), cell1 - Cell(3, 0), region_id, CellHeight);
				MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::SlopeSetPieces + 1), cell2 - Cell(2, 0), region_id, CellHeight);

				for (int i = 0; i < 4; ++i) {
					CellClass * cptr = &Map[Cell(cell1.X - i, cell2.Y + i)];
					cptr->Height = CellHeight - (char)i - 1;
					cptr->Ramp = 8;
					cptr->ITType = (IsometricTileType)(IsometricTileTypeClass::RampStart + 7);
					cptr->SubTile = 0;
				}

				for (int j = 0; j < 4; ++j) {
					for (int k = 0; k < cell2.Y - cell1.Y + j - 3; ++k) {
						CellClass * cptr = &Map[Cell(cell1.X - j, cell1.Y + k + 3)];
						cptr->Height = CellHeight - (char)j - 1;
						cptr->Ramp = 1;
						cptr->ITType = IsometricTileTypeClass::RampStart;
						cptr->SubTile = 0;
					}
				}

				for (int m = 0; m < 4; ++m) {
					for (int n = 0; n < cell2.X - cell1.X + m - 3; ++n) {
						CellClass * cptr = &Map[Cell(cell2.X - n - 3, cell2.Y + m)];
						cptr->Height = CellHeight - (char)m - 1;
						cptr->Ramp = 4;
						cptr->ITType = (IsometricTileType)(IsometricTileTypeClass::RampStart + 3);
						cptr->SubTile = 0;
					}
				}

				return(true);
			}
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00594010
bool MapRegionClass::Is_Ramp_Area_Clear(Rect & rect, int id)
{
	if (Map.In_Local_Radar(Cell(rect.X, rect.Y)) &&
		Map.In_Local_Radar(Cell(rect.X + rect.Width - 1, rect.Y)) &&
		Map.In_Local_Radar(Cell(rect.X, rect.Y + rect.Height - 1)) &&
		Map.In_Local_Radar(Cell(rect.X + rect.Width - 1,rect.Y + rect.Height - 1))) {

		for (int y = rect.Y; y < rect.Y + rect.Height; y++) {
			for (int x = rect.X; x < rect.X + rect.Width; x++) {
				Cell cell(x, y);
				int rid = CellData::Get_Region(cell);
				if (rid != ID && rid != id) {
					return(false);
				}
				CellClass * cptr = &Map[cell];
				if (!cptr->Is_Tile_Clear()) {
					return(false);
				}
			}
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00594190
void MapRegionClass::Flatten_Area(Rect const & rect, int region_id)
{
	for (int y = rect.Y; y < rect.Y + rect.Height; y++) {
		for (int x = rect.X; x < rect.X + rect.Width; x++) {
			Cell cell(x, y);
			if (My_In_Radar(cell)) {
				CellData::Set_Region(cell, region_id);
				CellClass * cellptr = &Map[cell];
				cellptr->Height = From_ID(region_id)->CellHeight;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005942F0
void MapRegionClass::Flatten_Area(Rect const & rect)
{
	for (int y = rect.Y; y < rect.Y + rect.Height; y++) {
		for (int x = rect.X; x < rect.X + rect.Width; x++) {
			Cell cell(x, y);
			if (My_In_Radar(cell)) {
				CellData::Set_Region(cell, ID);
				CellClass * cellptr = &Map[cell];
				cellptr->Height = CellHeight;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005943E0
MapRegionClass * MapRegionClass::From_ID(int id)
{
	for (int i = 0; i < MapRegions.Count(); i++) {
		if (MapRegions[i]->ID == id) {
			return(MapRegions[i]);
		}
	}
	return(NULL);
}

static inline Cell Offset_Cell(Cell const & cell, int dx, int dy)
{
	return Cell(cell.X + dx, cell.Y + dy);
}

static inline bool In_Zone_Map_Bounds(Cell const & cell)
{
	int x = cell.X;
	int y = cell.Y;
	int diagonal = y + cell.X;
	return diagonal > MapRegionClass::MapStartDiagonal &&
		x - y < MapRegionClass::MapStartDiagonal &&
		y - x < MapRegionClass::MapStartDiagonal &&
		diagonal <= MapRegionClass::MapEndDiagonal;
}

// FUNCTION: GAMEMD 0x00594420
void Create_Zone_Region(CellClass * cptr, MZoneType mzone, int zone)
{
	MapRegionClass * region = new MapRegionClass(cptr->CellID);
	int id = region->ID;
	DynamicVectorClass<Cell> pending;
	pending.Set_Growth_Step(20000);
	MapRegionClass::CellData::Set_Spread(cptr->CellID, id);
	pending.Add(cptr->CellID);
	while (pending.Count() > 0) {
		Cell cell = pending[pending.Count() - 1];
		pending.Delete_Index(pending.Count() - 1);
		MapRegionClass::Get_Cell_Data(cell).RegionID = id;
		region->CellCount++;
		region->Cells.Add(cell);
		for (FacingType dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
			CellClass & other = Map[Adjacent_Cell(cell, dir)];
			Cell const & next = other.CellID;
			if (In_Zone_Map_Bounds(other.CellID)) {
				MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(next);
				if (other.Passability == PASSABLE_LAND && Map.Get_Cell_Zone(&next, mzone, false) == zone && data.SpreadID == -1) {
					data.SpreadID = id;
					pending.Add(next);
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00594700
void Create_Zone_Regions(MZoneType mzone, int zone)
{
	MapRegionClass::Destroy_Cell_Regions();

	Map.Reset_Iterator();
	CellClass * cptr;
	while ((cptr = Map.Iterate()) != NULL) {
		if (My_In_Radar(cptr->CellID) &&
			MapRegionClass::Get_Cell_Data(cptr->CellID).RegionID == -1 &&
			cptr->Passability == PASSABLE_LAND &&
			Map.Get_Cell_Zone(&cptr->CellID, mzone, false) == zone) {
			Create_Zone_Region(cptr, mzone, zone);
		}
	}
}

extern int const DAT_007ED6E8[] = {2, 2, 2, 2, 2, 2, 2, 2};
extern int const RMGStartPointAttemptLimit = 300;

// FUNCTION: GAMEMD 0x00594870
void MapRegionClass::Pick_Start_Points(int first_waypoint)
{
	Rect bounds = Map.LocalRect;
	bounds.X += 4;
	bounds.Y += 4;
	bounds.Width -= 8;
	bounds.Height -= 8;
	DynamicVectorClass<Cell> cells;

	int target = Pick_Random_UInt(0, 2) + StartCount * 15;
	for (int tries = 0; cells.Count() < target && tries < RMGStartPointAttemptLimit; tries++) {
		Cell c = Cells[Pick_Random_UInt(0, Cells.Count() - 1)];
		Rect rect(c.X - 3, c.Y - 3, 6, 6);
		if (MapGeneratorClass::Can_Place_Paved_Road(rect, false, false) && Map.In_Area_Radar(bounds, c, true)) {
			cells.Add(c);
		}
	}

	DynamicVectorClass<Cell> * layout = Pick_Spread_Cells(cells);
	if (layout == NULL) {
		return;
	}

	for (int k = 0; k < ARRAY_SIZE(Scen->HouseHomeCells); k++) {
		Scen->HouseHomeCells[k] = CELL_NONE;
	}

	int wp = first_waypoint;
	for (int i = 0; i < StartCount; i++) {
		Scen->Set_Waypoint((WAYPOINT)wp, (*layout)[i]);
		Map[Scen->Get_Waypoint_Cell((WAYPOINT)wp)].IsWaypoint = true;
		Scen->HouseHomeCells[i] = (*layout)[i];
		wp++;
	}

	for (int j = 0; j < StartCount; j++) {
		if (layout->Count() > 0) {
			layout->Delete_Index(0);
		}
	}

	if (TiberiumLayoutCells != NULL) {
		delete TiberiumLayoutCells;
	}
	TiberiumLayoutCells = layout;
}

// FUNCTION: GAMEMD 0x00594B50
bool Generate_Starting_Points(void)
{
	MZoneType map_zones[MAPTYPE_COUNT] = {MZONE_AMPHIBIOUS, MZONE_AMPHIBIOUS, MZONE_AMPHIBIOUS, MZONE_NORMAL, MZONE_NORMAL};
	int region_size_threshold = MAX(400.0, (double)RandomMapGen.LocalWidth * RandomMapGen.LocalHeight * 0.03);
	int cell_index = Map.Zone_Reset();
	MZoneType mzone = map_zones[RandomMapGen.SeedData.MapType];
	int zone = Map.Zones[mzone][cell_index];
	Create_Zone_Regions(mzone, zone);

	int total = MapRegionClass::MapRegions.Count();
	int i;
	for (i = MapRegionClass::MapRegions.Count() - 1; i >= 0; i--) {
		if (MapRegionClass::MapRegions[i]->CellCount < region_size_threshold) {
			delete MapRegionClass::MapRegions[i];
		}
	}
	DynamicVectorClass<MapRegionClass *> regions;
	IndexClass<int, MapRegionClass *> ordered;
	regions.Clear();
	for (i = 0; i < MapRegionClass::MapRegions.Count(); i++) {
		int score = 500000 - MapRegionClass::MapRegions[i]->CellCount;
		score *= total;
		score += MapRegionClass::MapRegions[i]->ID;
		ordered.Add_Index(score, MapRegionClass::MapRegions[i]);
	}
	for (i = 0; i < ordered.Count(); i++) {
		regions.Add(ordered.Fetch_By_Position(i));
	}
	int cells = 0;
	for (i = 0; i < regions.Count(); i++) {
		cells += regions[i]->CellCount;
	}
	int running = 0;
	int assigned = 0;
	int players = RandomMapGen.SeedData.NumPlayers;
	for (i = 0; i < regions.Count(); i++) {
		MapRegionClass *region = regions[i];
		running += region->CellCount;
		int count;
		if (i == regions.Count() - 1) {
			count = players - assigned;
		} else {
			count = (double)running / cells * players + 0.5 - assigned;
		}
		region->StartCount = count;
		assigned += count;
	}
	int waypoint = 0;
	for (i = 0; i < regions.Count(); i++) {
		regions[i]->Pick_Start_Points(waypoint);
		waypoint += regions[i]->StartCount;
	}
	if (RandomMapGen.SeedData.MapType == MAPTYPE_ARCHIPELAGO) {
		for (i = 0; i < regions.Count(); i++) {
			if (regions[i]->StartCount == 0 && Random_Fraction() < 0.5) {
				regions[i]->Place_Neutral_Building();
			}
		}
	}
	Compute_Map_Preview_Info();
	return true;
}

// FUNCTION: GAMEMD 0x00594F40
DynamicVectorClass<Cell> * MapRegionClass::Pick_Spread_Cells(DynamicVectorClass<Cell> & cells)
{
	double max_distance = -1.0;
	int max_cell_index = -1;
	double layout_fraction = (double)RandomMapGen.SeedData.TiberiumLayout * 0.01;
	int target_count = (int)((layout_fraction * 12.0 / (double)RandomMapGen.SeedData.NumPlayers + 2.0) * (double)StartCount);
	if (StartCount == 0 && cells.Count() > 0) {
		target_count = cells.Count();
	}
	if (target_count > cells.Count() || target_count == 0) {
		if (StartCount == 0) {
			return NULL;
		}
		target_count = cells.Count();
	}

	DynamicVectorClass<Cell> *layout = new DynamicVectorClass<Cell>;

	int first;
	for (first = 0; first < cells.Count() - 1; first++) {
		Cell c1 = cells[first];
		int region1 = MapRegionClass::CellData::Get_Region(c1);
		int current = first + 1;
		if (current < cells.Count()) {
			int c1x = c1.X;
			int c1y = c1.Y;
			do {
				Cell c2 = cells[current];
				int dx = c1x - c2.X;
				int dy = c1y - c2.Y;
				int region2 = MapRegionClass::CellData::Get_Region(c2);
				double score = fastmath::sqrt((double)(dy * dy + dx * dx)) + (double)(region2 != region1 ? 20 : 0);
				if (current && score > max_distance) {
					max_distance = score;
					max_cell_index = first;
				}
				current++;
			} while (current < cells.Count());
		}
	}

	if (max_cell_index != -1) {
		layout->Add(cells[max_cell_index]);
	} else if (cells.Count() != 0) {
		layout->Add(cells[0]);
		return layout;
	}

	while (layout->Count() < target_count) {
		double best_score = -1.0;
		int best_index = -1;

		for (first = 0; first < cells.Count(); first++) {
			Cell c1 = cells[first];
			int region1 = MapRegionClass::CellData::Get_Region(c1);

			double min_score = 9999999.0;
			for (int j = 0; j < layout->Count(); j++) {
				Cell c2 = (*layout)[j];
				int dx = c1.X - c2.X;
				int dy = c1.Y - c2.Y;
				int region2 = MapRegionClass::CellData::Get_Region(c2);

				double score = fastmath::sqrt((double)(dy * dy + dx * dx)) + (double)(region2 != region1 ? 20 : 0);
				if (score < min_score) {
					min_score = score;
				}
			}

			if (min_score > best_score) {
				best_score = min_score;
				best_index = first;
			}
		}

		layout->Add(cells[best_index]);
	}

	return(layout);
}

// FUNCTION: GAMEMD 0x00595400
void MapRegionClass::Place_Neutral_Building(void)
{
	HouseClass * neutral = HouseClass::House_From_HousesType(HouseTypeClass::From_Name("Neutral"));
	bool placed = false;
	int tries = 0;

	BuildingClass * building = new BuildingClass(Rule->NeutralTechBuildings[Pick_Random_UInt(0, Rule->NeutralTechBuildings.Count() - 1)], neutral);

	while (!placed) {
		if (tries >= 100) {
			break;
		}

		Cell building_cell = Cells[Pick_Random_UInt(0, Cells.Count() - 1)];
		int height = Map[building_cell].Height;

		Cell const * list = building->Class->Occupy_List(true);
		bool ok = true;
		while (*list != REFRESH_EOL) {
			CellClass * cellptr = &Map[building_cell + *list];
			if (cellptr->Cell_Occupier() != NULL || !cellptr->Is_Tile_Clear() || cellptr->Height != height || cellptr->Land_Type() == LAND_ROCK || !Map.In_Local_Radar(cellptr) || !MapRegionClass::CellData::Is_Not_Inviolate(cellptr->CellID)) {
				ok = false;
			}
			list++;
			if (!ok) break;
		}

		if (ok) {
			if (building->Unlimbo(Coord(building_cell, 0))) {
				placed = true;
			}
		}
		tries++;
	}

	if (!placed) {
		if (building != NULL) {
			delete building;
		}
	}
}

// FUNCTION: GAMEMD 0x00595680
MapSeedClass::MapSeedClass(void) :
	Biome(BIOME_TUNDRA),
	MapType(MAPTYPE_CONTINENT),
	Resources(RESOURCES_MODERATE),
	Hills(0),
	Time(TIME_OF_DAY_AFTERNOON),
	WaterAmount(0),
	NumPlayers(2),
	Tiberium(0),
	TiberiumLayout(0),
	Vegetation(0),
	Cities(0),
	Width(0),
	Height(0),
	Accessibility(0),
	Cliffs(0),
	Seed(-1)
{
	Extension = "SED";
	MapDescription[0] = L'\0';
	Description = MapDescription;
	if (Is_String_Table_Loaded()) {
		Reload_Description();
	}
}

// FUNCTION: GAMEMD 0x00595710
void MapSeedClass::Reload_Description(void)
{
	wcscpy(MapDescription, StringTable::LoadString("TXT_RANDOM_MAP_DESCRIPTION", NULL, "D:\\ra2mdpost\\MapGen.cpp", 3934));
}

// FUNCTION: GAMEMD 0x00595740
MapGeneratorClass::MapGeneratorClass(void) :
	SeedData(),
	MapSeeder(NULL),
	MapPreview(NULL),
	LocalWidth(0),
	LocalHeight(0),
	RMGMinimumTiberium(2500),
	RMGMaximumTiberium(5500),
	MaxTrees(500),
	PreviewStale(true),
	SeededWaterAmount(0),
	CellHeight(4),
	PlaceWaterfall(false)
{
}

// FUNCTION: GAMEMD 0x005958E0
MapGeneratorClass::~MapGeneratorClass(void)
{
	MapRegionClass::Destroy_Cell_Regions();

	if (RMGCellData != NULL) {
		delete [] RMGCellData;
		RMGCellData = NULL;
	}

	if (MapSeeder != NULL) {
		delete MapSeeder;
		MapSeeder = NULL;
	}

	if (MapPreview != NULL) {
		delete MapPreview;
		MapPreview = NULL;
	}
}

// FUNCTION: GAMEMD 0x00595BC0
int Do_Random_Map_Dialog(bool (*callback)())
{
	LONG res = 0;

	RandomMapGen.Load_Settings();

	HWND dialog = OwnerDraw::Begin_Dialog(IDD_RANDOM_MAP, Map_Seed_Dialog_Proc, 0);
	if (dialog) {
		RMGCallback = callback;
		RandomMapGen.SeedData.Callback = callback;
		SetWindowLongA(dialog, DWL_USER, (LONG)&res);
		SendMessageA(dialog, OD_SETTOP, 0, TRUE);
		OwnerDraw::Display_Dialog(dialog);
		while (res == 0) {
			if (OwnerDraw::Dialog_Message_Handler() == true) {
				break;
			}
			if (callback != NULL) {
				callback();
			}
			Title_Screen_Restore(false);
		}
		OwnerDraw::End_Dialog(dialog);
	}

	RMGCallback = MapGen_Call_Back;
	RandomMapGen.SeedData.Callback = NULL;

	if (RandomMapGen.MapPreview != NULL) {
		if (RandomMapGen.MapPreview->Get_Preview_Surface() != NULL) {
			RawFileClass file("RandMap.img");
			Write_PCX_File(file, *RandomMapGen.MapPreview->Get_Preview_Surface(), &GamePalette);
		}
		delete RandomMapGen.MapPreview;
		RandomMapGen.MapPreview = NULL;
	}

	if (RandomMapGen.MapSeeder != NULL) {
		delete RandomMapGen.MapSeeder;
		RandomMapGen.MapSeeder = NULL;
	}

	return(res);
}

// FUNCTION: GAMEMD 0x00595CE0
void Clean_Up_RMCache(void)
{
	WIN32_FIND_DATA *ff;

	DynamicVectorClass<WIN32_FIND_DATA *> files;

	ff = new WIN32_FIND_DATA;
	HANDLE handle = FindFirstFile("rmcache\\*.mmp", ff);

	if (handle != INVALID_HANDLE_VALUE) {
		files.Add(ff);

		ff = new WIN32_FIND_DATA;
		while (FindNextFile(handle, ff) != 0) {
			files.Add(ff);
			ff = new WIN32_FIND_DATA;
		}
		FindClose(handle);
	}

	delete ff;

	while (files.Count() > 70) {
		FILETIME oldesttime;
		oldesttime.dwLowDateTime = 0xFFFFFFFF;
		oldesttime.dwHighDateTime = 0x7FFFFFFF;

		int oldest = -1;
		for (int index = 0; index < files.Count(); index++) {
			WIN32_FIND_DATA * file = files[index];

			if (file->ftLastAccessTime.dwHighDateTime != 0) {
				if (CompareFileTime(&file->ftLastAccessTime, &oldesttime) == -1) {
					oldest = index;
					oldesttime.dwLowDateTime = files[index]->ftLastAccessTime.dwLowDateTime;
					oldesttime.dwHighDateTime = files[index]->ftLastAccessTime.dwHighDateTime;
				}
			} else if (file->ftCreationTime.dwHighDateTime != 0) {
				if (CompareFileTime(&file->ftCreationTime, &oldesttime) == -1) {
					oldest = index;
					oldesttime.dwLowDateTime = files[index]->ftCreationTime.dwLowDateTime;
					oldesttime.dwHighDateTime = files[index]->ftCreationTime.dwHighDateTime;
				}
			} else if (file->ftLastWriteTime.dwHighDateTime != 0) {
				if (CompareFileTime(&file->ftLastWriteTime, &oldesttime) == -1) {
					oldest = index;
					oldesttime.dwLowDateTime = files[index]->ftLastWriteTime.dwLowDateTime;
					oldesttime.dwHighDateTime = files[index]->ftLastWriteTime.dwHighDateTime;
				}
			}
		}

		if (oldest == -1) {
			break;
		}

		if (!DeleteFile(files[oldest]->cFileName)) {
			break;
		}

		delete files[oldest];
		files.Delete_Index(oldest);
	}

	while (files.Count()) {
		delete files[0];
		files.Delete_Index(0);
	}
}

// FUNCTION: GAMEMD 0x00595FB0
void Do_Random_Map(HWND dialog, bool (*callback)())
{
	rc_ptr<WDTTerritory> territory;
	if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
		territory = WDT_Get_Territory(Session.WDTTerritory);
	}
	if (territory.Get() != NULL) {
		RandomMapGen.SeedData.NumPlayers = 4;
	}
	char *digest = CalcRandomMapDigest();
	char name[128];
	memset(name, 0, sizeof(name));
	strncpy(name, "rmcache\\", sizeof(name));
	strncat(name, digest, sizeof(name));
	delete digest;
	strncat(name, ".mmp", sizeof(name));
	CCFileClass cfile(name);

	if (cfile.Is_Available()) {
		if (RandomMapGen.MapPreview == NULL) {
			RandomMapGen.MapPreview = new MapPreviewClass;
		}
		if (RandomMapGen.MapPreview->Read_PCX_Preview(name)) {
			RawFileClass file("RandMap.img");
			Write_PCX_File(file, *RandomMapGen.MapPreview->Get_Preview_Surface(), &GamePalette);
			delete RandomMapGen.MapPreview;
			RandomMapGen.MapPreview = NULL;
			return;
		}

		delete RandomMapGen.MapPreview;
		RandomMapGen.MapPreview = NULL;
	}

	RMGCallback = callback;
	RandomMapGen.SeedData.Callback = callback;
	if (RandomMapGen.SeedData.Seed == -1) {
		RandomMapGen.SeedData.Seed = Sim_Random_Pick(0U, 65535U);
	}
	RandomMapGen.Generate_Random_Map(true, dialog);
	RandomMapGen.MapPreview->Create_Preview();
	if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
		Send_Preview_To_Guests(RandomMapGen.MapPreview);
	}

	if (RandomMapGen.MapSeeder != NULL) {
		delete RandomMapGen.MapSeeder;
	}

	RandomMapGen.MapSeeder = new MapSeedClass;
	memcpy(RandomMapGen.MapSeeder, &RandomMapGen.SeedData, sizeof(RandomMapGen.SeedData));

	Scen->Set_Scenario_Name("RandomMap");
	Title_Screen_Restore(false);

	if (RandomMapGen.MapPreview != NULL) {
		if (RandomMapGen.MapPreview->Get_Preview_Surface() != NULL) {
			RawFileClass file("RandMap.img");
			Write_PCX_File(file, *RandomMapGen.MapPreview->Get_Preview_Surface(), &GamePalette);
			WIN32_FIND_DATA ff;
			if (FindFirstFile("rmcache", &ff) == INVALID_HANDLE_VALUE) {
				CreateDirectory("rmcache", 0);
			}
			CopyFile("RandMap.img", name, FALSE);
			Clean_Up_RMCache();
		}
		delete RandomMapGen.MapPreview;
		RandomMapGen.MapPreview = NULL;
	}

	if (RandomMapGen.MapSeeder != NULL) {
		delete RandomMapGen.MapSeeder;
		RandomMapGen.MapSeeder = NULL;
	}
}

namespace OwnerDraw {
	int __fastcall Default_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
}
char Get_Skip_Draw(HWND dialog);

// MapSeedClass::Width and Height, in the order of MapSeedMapSizeLabels.

// FUNCTION: GAMEMD 0x00596300
BOOL CALLBACK Map_Seed_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	static int _unused = -1;

	BOOL result = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (result) {
		return(result);
	}

	LONG * state = (LONG *)GetWindowLongA(window, DWL_USER);
	HWND handle;
	bool enable;

	switch (message) {

		case WM_PAINT:
			if (RandomMapGen.MapPreview != NULL) {
				if (!Get_Skip_Draw(GetDlgItem(window, IDC_PREVIEW_FRAME))) {
					RandomMapGen.MapPreview->Blit_Preview(window);
				}
			}
			if (Progress.Has_Dialog()) {
				Progress.Display_Progress();
			}
			ValidateRect(window, NULL);
			return(0);

		case OD_SUBCLASSED: {
			_unused = -1;
			HWND preview = GetDlgItem(window, IDC_MAPGEN_PREVIEW);
			if (Debug_Map) {
				EnableWindow(preview, false);
			} else {
				EnableWindow(preview, true);
			}
			if (RandomMapGen.SeedData.Seed == -1) {
				RandomMapGen.SeedData.Seed = Scen->RandomNumber(0, 65535);
				RandomMapGen.PreviewStale = true;
			}
			MapSeedRebuildPreview = true;
			RandomMapGen.SeedData.Set_Settings(window);
			enable = RandomMapGen.SeedData.Files_Present();
			handle = GetDlgItem(window, IDC_MAPGEN_LOAD);
			if (handle != NULL) {
				EnableWindow(handle, enable);
			}
			handle = GetDlgItem(window, IDC_MAPGEN_DELETE);
			if (handle != NULL) {
				EnableWindow(handle, enable);
			}
			handle = GetDlgItem(window, IDC_MAPGEN_USE);
			if (handle != NULL) {
				EnableWindow(handle, false);
			}
			handle = GetDlgItem(window, IDC_MAPGEN_SAVE);
			if (handle != NULL) {
				EnableWindow(handle, false);
			}
			return(0);
		}

		case WM_COMMAND:
			switch (LOWORD(wparam)) {

				case IDC_MAPGEN_TIME_OF_DAY:
				case IDC_MAPGEN_MAP_TYPE:
				case IDC_MAPGEN_MAP_SIZE:
				case IDC_MAPGEN_THEATER:
				case IDC_MAPGEN_RESOURCES:
					if (HIWORD(wparam) != CBN_SELCHANGE) {
						return(0);
					}
					handle = GetDlgItem(window, IDC_MAPGEN_USE);
					if (handle != NULL) {
						EnableWindow(handle, false);
					}
					handle = GetDlgItem(window, IDC_MAPGEN_SAVE);
					if (handle != NULL) {
						EnableWindow(handle, false);
					}
					RandomMapGen.SeedData.Get_Settings(window);
					InvalidateRect(window, NULL, false);
					return(0);

				case IDC_CANCEL:
					*state = 2;
					return(1);

				case IDC_MAPGEN_PREVIEW: {
					MouseCursor->Hide_Mouse();
					if (MapSeedRebuildPreview) {
						RandomMapGen.PreviewStale = true;
					} else {
						RandomMapGen.PreviewStale = false;
						MapSeedRebuildPreview = true;
					}
					RandomMapGen.SeedData.Get_Settings(window);
					StartingPointCount = 0;
					int i;
					for (i = 0; i < FACING_COUNT; i++) {
						StartingPointCells[i] = CELL_NONE;
						StartingPointPositions[i] = Point2D(0, 0);
					}
					MapPreviewMinX = 0;
					MapPreviewMinY = 0;
					MapPreviewWidth = 0;
					MapPreviewHeight = 0;
					if (Scen != NULL) {
						Scen->NumberStartingPoints = StartingPointCount;
						for (i = 0; i < Scen->NumberStartingPoints; i++) {
							Point2D point;
							if (i >= 0 && i < StartingPointCount) {
								point = StartingPointPositions[i];
							} else {
								point.X = 0;
								point.Y = 0;
							}
							Scen->StartingPoints[i] = point;
							Scen->HouseHomeCells[i] = StartingPointCells[i];
						}
						Scen->StartX = MapPreviewMinX;
						Scen->StartY = MapPreviewMinY;
						Scen->Width = MapPreviewWidth;
						Scen->Height = MapPreviewHeight;
					}
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_MAP_TYPE), false);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_TIME_OF_DAY), false);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_THEATER), false);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_MAP_SIZE), false);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_RESOURCES), false);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_PLAYERS), false);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_SURPRISE), false);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_PREVIEW), false);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_LOAD), false);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_SAVE), false);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_DELETE), false);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_USE), false);
					EnableWindow(GetDlgItem(window, IDC_CANCEL), false);
					wcscpy(RandomMapGen.SeedData.MapDescription, StringTable::LoadString("TXT_RANDOM_MAP_DESCRIPTION", NULL, "D:\\ra2mdpost\\MapGen.cpp", 3934));
					RandomMapGen.Generate_Random_Map(true, window);
					RandomMapGen.MapPreview->Create_Preview();
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_MAP_TYPE), true);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_TIME_OF_DAY), true);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_THEATER), true);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_MAP_SIZE), true);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_RESOURCES), true);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_PLAYERS), true);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_SURPRISE), true);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_PREVIEW), true);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_LOAD), true);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_SAVE), true);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_DELETE), true);
					EnableWindow(GetDlgItem(window, IDC_MAPGEN_USE), true);
					EnableWindow(GetDlgItem(window, IDC_CANCEL), true);
					if (RandomMapGen.MapSeeder != NULL) {
						delete RandomMapGen.MapSeeder;
					}
					MapSeedClass * seeder = new MapSeedClass;
					RandomMapGen.MapSeeder = seeder;
					memcpy(seeder, &RandomMapGen.SeedData, sizeof(MapSeedClass));
					MouseCursor->Show_Mouse();
					Keyboard->Clear();
					PostMessageA(window, WM_PAINT, 0, 0);
					return(0);
				}

				case IDC_MAPGEN_SURPRISE:
					RandomMapGen.SeedData.Get_Settings(window);
					RandomMapGen.SeedData.Set_Settings(window);
					RandomMapGen.SeedData.Biome = Sim_Random_Pick(0U, 100U) >= 50;
					RandomMapGen.SeedData.MapType = NonCriticalRandomNumber(MAPTYPE_CONTINENT, MAPTYPE_MOUNTAINOUS);
					RandomMapGen.SeedData.Time = NonCriticalRandomNumber(TIME_OF_DAY_FIRST, TIME_OF_DAY_COUNT - 1);
					RandomMapGen.SeedData.Resources = NonCriticalRandomNumber(RESOURCES_LOW, RESOURCES_EXTREME);
					RandomMapGen.SeedData.Height = RandomMapGen.SeedData.Width = NonCriticalRandomNumber(MAPSIZE_SMALL, MAPSIZE_VERY_LARGE);
					RandomMapGen.SeedData.Randomize(RandomMapGen.SeedData.MapType);
					wcscpy(RandomMapGen.SeedData.MapDescription, StringTable::LoadString("TXT_RANDOM_MAP_DESCRIPTION", NULL, "D:\\ra2mdpost\\MapGen.cpp", 3934));
					RandomMapGen.SeedData.Seed = NonCriticalRandomNumber(0, 65535);
					RandomMapGen.SeedData.Fixup_Settings();
					RandomMapGen.SeedData.Set_Settings(window);
					delete RandomMapGen.MapPreview;
					RandomMapGen.MapPreview = NULL;
					handle = GetDlgItem(window, IDC_MAPGEN_USE);
					if (handle != NULL) {
						EnableWindow(handle, false);
					}
					handle = GetDlgItem(window, IDC_MAPGEN_SAVE);
					if (handle != NULL) {
						EnableWindow(handle, false);
					}
					InvalidateRect(window, NULL, false);
					return(0);

				case IDC_MAPGEN_SAVE:
					RandomMapGen.SeedData.Get_Settings(window);
					RandomMapGen.SeedData.LoadOptionsClass::Save(RandomMapGen.SeedData.MapDescription);
					enable = RandomMapGen.SeedData.Files_Present();
					handle = GetDlgItem(window, IDC_MAPGEN_LOAD);
					if (handle != NULL) {
						EnableWindow(handle, enable);
					}
					handle = GetDlgItem(window, IDC_MAPGEN_DELETE);
					if (handle == NULL) {
						break;
					}
					EnableWindow(handle, enable);
					return(0);

				case IDC_MAPGEN_LOAD: {
					RandomMapGen.SeedData.Get_Settings(window);
					bool loaded = RandomMapGen.SeedData.LoadOptionsClass::Load() != false;
					if (loaded) {
						MapSeedRebuildPreview = !loaded;
						PostMessageA(window, WM_COMMAND, IDC_MAPGEN_PREVIEW, (LPARAM)GetDlgItem(window, IDC_MAPGEN_PREVIEW));
					}
					while (MouseCursor->Get_Mouse_State()) {
						MouseCursor->Show_Mouse();
					}
					RandomMapGen.SeedData.Set_Settings(window);
					return(0);
				}

				case IDC_MAPGEN_DELETE:
					RandomMapGen.SeedData.Get_Settings(window);
					RandomMapGen.SeedData.LoadOptionsClass::Delete();
					enable = RandomMapGen.SeedData.Files_Present();
					handle = GetDlgItem(window, IDC_MAPGEN_LOAD);
					if (handle != NULL) {
						EnableWindow(handle, enable);
					}
					handle = GetDlgItem(window, IDC_MAPGEN_DELETE);
					if (handle == NULL) {
						break;
					}
					EnableWindow(handle, enable);
					return(0);

				case IDC_MAPGEN_USE:
					RandomMapGen.SeedData.Get_Settings(window);
					if (Debug_Map) {
						RandomMapGen.Generate_Random_Map(false, window);
						Scen->Set_Scenario_Name("Random Map");
						Write_Scenario_INI("RandMap.Map", true);
					} else if (RandomMapGen.MapPreview == NULL || RandomMapGen.MapPreview->Get_Preview_Surface() == NULL) {
						RandomMapGen.Generate_Random_Map(true, window);
						if (Debug_Map) {
							Scen->Set_Scenario_Name("Random Map");
							Write_Scenario_INI("RandMap.Map", true);
						}
					}
					*state = 1;
					return(1);
			}
			break;

		case WM_HSCROLL:
			if (lparam != 0 && GetDlgCtrlID((HWND)lparam) == IDC_MAPGEN_PLAYERS) {
				handle = GetDlgItem(window, IDC_MAPGEN_USE);
				if (handle != NULL) {
					EnableWindow(handle, false);
				}
				handle = GetDlgItem(window, IDC_MAPGEN_SAVE);
				if (handle != NULL) {
					EnableWindow(handle, false);
				}
				RandomMapGen.SeedData.Get_Settings(window);
				InvalidateRect(window, NULL, false);
				return(0);
			}
			return(0);
	}

	return(0);
}

bool MapSeedRebuildPreview = true;

char const * MapSeedMapTypeLabels[MAPTYPE_COUNT] = {
	"TXT_MAP_ARCHIPELAGO", "TXT_MAP_CONTINENT", "TXT_MAP_TEAM_CONTINENTS", "TXT_MAP_INLAND", "TXT_MAP_MOUNTAINOUS"
};

char const * MapSeedResourceLabels[RESOURCES_COUNT] = {
	"TXT_RESOURCE_LOW", "TXT_RESOURCE_MODERATE", "TXT_RESOURCE_HIGH", "TXT_RESOURCE_EXTREME"
};

char const * MapSeedTheaterLabels[2] = {
	"TXT_THEATER_TEMPERATE", "TXT_THEATER_SNOW"
};

char const * MapSeedTimeOfDayLabels[TIME_OF_DAY_COUNT] = {
	"TXT_TIME_MORNING", "TXT_TIME_AFTERNOON", "TXT_TIME_DUSK", "TXT_TIME_NIGHT"
};

char const * MapSeedMapSizeLabels[MAPSIZE_COUNT] = {
	"TXT_MAPSIZE_SMALL", "TXT_MAPSIZE_MEDIUM", "TXT_MAPSIZE_LARGE", "TXT_MAPSIZE_VERY_LARGE"
};

int MapSeedCliffsMin[MAPTYPE_COUNT] = {50, 0, 35, 0, 0};
int MapSeedCliffsMax[MAPTYPE_COUNT] = {100, 100, 100, 100, 50};
int MapSeedWaterAmountMin[MAPTYPE_COUNT] = {75, 0, 50, 0, 0};
int MapSeedWaterAmountMax[MAPTYPE_COUNT] = {100, 25, 100, 100, 100};
int MapSeedAccessibilityMax[MAPTYPE_COUNT] = {100, 100, 100, 100, 20};
int DAT_0082B0E4[MAPTYPE_COUNT] = {100, 100, 100, 100, 100};
int MapSeedCitiesMax[MAPTYPE_COUNT] = {50, 100, 100, 100, 0};
int MapSeedHillsMin[MAPTYPE_COUNT] = {20, 20, 20, 20, 20};
int MapSeedHillsMax[MAPTYPE_COUNT] = {100, 100, 100, 100, 100};

// FUNCTION: GAMEMD 0x00596C70
void MapSeedClass::Get_Settings(HWND dialog)
{
	HWND handle;
	int old;

	old = MapType;
	handle = GetDlgItem(dialog, IDC_MAPGEN_MAP_TYPE);
	MapType = ComboBox_GetItemData(handle, ComboBox_GetCurSel(handle));
	if (old != MapType) {
		RandomMapGen.PreviewStale = true;
	}

	old = Biome;
	handle = GetDlgItem(dialog, IDC_MAPGEN_THEATER);
	Biome = ComboBox_GetItemData(handle, ComboBox_GetCurSel(handle));
	if (old != Biome) {
		RandomMapGen.PreviewStale = true;
	}

	old = Resources;
	handle = GetDlgItem(dialog, IDC_MAPGEN_RESOURCES);
	Resources = ComboBox_GetItemData(handle, ComboBox_GetCurSel(handle));
	if (old != Resources) {
		RandomMapGen.PreviewStale = true;
	}

	old = Time;
	handle = GetDlgItem(dialog, IDC_MAPGEN_TIME_OF_DAY);
	Time = ComboBox_GetItemData(handle, ComboBox_GetCurSel(handle));
	if (old != Time) {
		RandomMapGen.PreviewStale = true;
	}

	old = Width;
	handle = GetDlgItem(dialog, IDC_MAPGEN_MAP_SIZE);
	Height = Width = ComboBox_GetItemData(handle, ComboBox_GetCurSel(handle));
	if (old != Width) {
		RandomMapGen.PreviewStale = true;
	}

	int old_players = NumPlayers;
	handle = GetDlgItem(dialog, IDC_MAPGEN_PLAYERS);
	NumPlayers = SendMessageA(handle, WM_USER, 0, 0);
	if (old_players != NumPlayers) {
		RandomMapGen.PreviewStale = true;
	}

	if (RandomMapGen.PreviewStale) {
		Randomize(MapType);
		if (RandomMapGen.MapPreview != NULL) {
			delete RandomMapGen.MapPreview;
		}
		RandomMapGen.MapPreview = NULL;
		RandomMapGen.PreviewStale = false;
	}

	Fixup_Settings();
}

// FUNCTION: GAMEMD 0x00596E50
void MapSeedClass::Set_Settings(HWND dialog)
{
	static char seed_text[24];
	HWND handle;
	LRESULT item;
	int i;

	Fixup_Settings();

	handle = GetDlgItem(dialog, IDC_MAPGEN_TIME_OF_DAY);
	while (SendMessageA(handle, CB_GETCOUNT, 0, 0) > 0) {
		SendMessageA(handle, CB_DELETESTRING, 0, 0);
	}
	for (i = TIME_OF_DAY_FIRST; i < ARRAY_SIZE(MapSeedTimeOfDayLabels); i++) {
		item = SendMessageA(handle, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString(MapSeedTimeOfDayLabels[i], NULL, "D:\\ra2mdpost\\MapGen.cpp", 4883));
		SendMessageA(handle, CB_SETITEMDATA, item, i);
	}
	item = SendMessageA(handle, OD_COMBOFINDSTRINGW, 0, (LPARAM)StringTable::LoadString(MapSeedTimeOfDayLabels[Time], NULL, "D:\\ra2mdpost\\MapGen.cpp", 4887));
	SendMessageA(handle, CB_SETCURSEL, item, 0);

	handle = GetDlgItem(dialog, IDC_MAPGEN_MAP_SIZE);
	while (SendMessageA(handle, CB_GETCOUNT, 0, 0) > 0) {
		SendMessageA(handle, CB_DELETESTRING, 0, 0);
	}
	for (i = 0; i < ARRAY_SIZE(MapSeedMapSizeLabels); i++) {
		item = SendMessageA(handle, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString(MapSeedMapSizeLabels[i], NULL, "D:\\ra2mdpost\\MapGen.cpp", 4898));
		SendMessageA(handle, CB_SETITEMDATA, item, i);
	}
	item = SendMessageA(handle, OD_COMBOFINDSTRINGW, 0, (LPARAM)StringTable::LoadString(MapSeedMapSizeLabels[Width], NULL, "D:\\ra2mdpost\\MapGen.cpp", 4902));
	SendMessageA(handle, CB_SETCURSEL, item, 0);

	handle = GetDlgItem(dialog, IDC_MAPGEN_MAP_TYPE);
	while (SendMessageA(handle, CB_GETCOUNT, 0, 0) > 0) {
		SendMessageA(handle, CB_DELETESTRING, 0, 0);
	}
	for (i = 1; i < ARRAY_SIZE(MapSeedMapTypeLabels); i++) {
		item = SendMessageA(handle, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString(MapSeedMapTypeLabels[i], NULL, "D:\\ra2mdpost\\MapGen.cpp", 4914));
		SendMessageA(handle, CB_SETITEMDATA, item, i);
	}
	item = SendMessageA(handle, OD_COMBOFINDSTRINGW, 0, (LPARAM)StringTable::LoadString(MapSeedMapTypeLabels[MapType], NULL, "D:\\ra2mdpost\\MapGen.cpp", 4918));
	SendMessageA(handle, CB_SETCURSEL, item, 0);

	handle = GetDlgItem(dialog, IDC_MAPGEN_THEATER);
	while (SendMessageA(handle, CB_GETCOUNT, 0, 0) > 0) {
		SendMessageA(handle, CB_DELETESTRING, 0, 0);
	}
	for (i = 0; i < 2; i++) {
		item = SendMessageA(handle, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString(Theaters[i].UIName, NULL, "D:\\ra2mdpost\\MapGen.cpp", 4930));
		SendMessageA(handle, CB_SETITEMDATA, item, i);
	}
	item = SendMessageA(handle, OD_COMBOFINDSTRINGW, 0, (LPARAM)StringTable::LoadString(Theaters[Biome].UIName, NULL, "D:\\ra2mdpost\\MapGen.cpp", 4934));
	SendMessageA(handle, CB_SETCURSEL, item, 0);

	handle = GetDlgItem(dialog, IDC_MAPGEN_RESOURCES);
	while (SendMessageA(handle, CB_GETCOUNT, 0, 0) > 0) {
		SendMessageA(handle, CB_DELETESTRING, 0, 0);
	}
	for (i = 0; i < ARRAY_SIZE(MapSeedResourceLabels); i++) {
		item = SendMessageA(handle, OD_COMBOADDSTRINGW, 0, (LPARAM)StringTable::LoadString(MapSeedResourceLabels[i], NULL, "D:\\ra2mdpost\\MapGen.cpp", 4945));
		SendMessageA(handle, CB_SETITEMDATA, item, i);
	}
	item = SendMessageA(handle, OD_COMBOFINDSTRINGW, 0, (LPARAM)StringTable::LoadString(MapSeedResourceLabels[Resources], NULL, "D:\\ra2mdpost\\MapGen.cpp", 4949));
	SendMessageA(handle, CB_SETCURSEL, item, 0);

	handle = GetDlgItem(dialog, IDC_MAPGEN_DIMENSION_EDIT);
	sprintf(seed_text, "%d", Seed);
	SendMessageA(handle, OD_SETTEXT, 0, (LPARAM)seed_text);

	handle = GetDlgItem(dialog, IDC_MAPGEN_PLAYERS);
	int players = NumPlayers;
	SendMessageA(handle, TBM_SETRANGE, TRUE, MAKELONG(2, MAX_PLAYERS));
	SendMessageA(handle, TBM_SETPOS, TRUE, players);
	NumPlayers = players;
}

// FUNCTION: GAMEMD 0x00597260
void MapSeedClass::Randomize(int map_type)
{
	WaterAmount = Sim_Random_Pick(MapSeedWaterAmountMin[map_type], MapSeedWaterAmountMax[map_type]);
	Hills = Sim_Random_Pick(MapSeedHillsMin[map_type], MapSeedHillsMax[map_type]);
	Cities = Sim_Random_Pick(MapSeedCitiesMin[map_type], MapSeedCitiesMax[map_type]);
	Accessibility = Sim_Random_Pick(MapSeedAccessibilityMin[map_type], MapSeedAccessibilityMax[map_type]);
	Cliffs = Sim_Random_Pick(MapSeedCliffsMin[map_type], MapSeedCliffsMax[map_type]);
	Tiberium = Resources * 20;
	TiberiumLayout = Sim_Random_Pick(0, 100);

	int low = RandomMapGen.RMGVegetationMinimums[map_type];
	int high = RandomMapGen.RMGVegetationMaximums[map_type];
	if (low < 0) {
		low = 0;
	} else if (low > 100) {
		low = 100;
	}
	if (high < 0) {
		high = 0;
	} else if (high > 100) {
		high = 100;
	}
	if (low > high) {
		low = high;
	}
	Vegetation = Sim_Random_Pick(low, high);
	Seed = Sim_Random_Pick(0, 65535);
}

// FUNCTION: GAMEMD 0x00597380
void MapSeedClass::Randomize(void)
{
	Biome = Sim_Random_Pick(0U, 100U) >= 50;
	MapType = Sim_Random_Pick((int)MAPTYPE_CONTINENT, (int)MAPTYPE_MOUNTAINOUS);
	Time = Sim_Random_Pick((int)TIME_OF_DAY_FIRST, (int)TIME_OF_DAY_COUNT - 1);
	Resources = Sim_Random_Pick(RESOURCES_LOW, RESOURCES_EXTREME);
	Height = Width = Sim_Random_Pick(MAPSIZE_SMALL, MAPSIZE_VERY_LARGE);
	Randomize(MapType);
	Reload_Description();
	Seed = Sim_Random_Pick(0, 65535);
	Fixup_Settings();
}

// FUNCTION: GAMEMD 0x00597430
void MapSeedClass::Fixup_WDT_Settings(void)
{
	rc_ptr<WDTTerritory> territory;
	if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
		territory = WDT_Get_Territory(Session.WDTTerritory);
	}

	if (territory.Get() != NULL) {
		Seed = territory->Seed == 0 ? Sim_Random_Pick(0U, 65535U) : territory->Seed;

		switch (territory->Width) {
			case 0:
				Width = 0;
				break;
			case 1:
				Width = 1;
				break;
			case 2:
				Width = 2;
				break;
			case 3:
				Width = 3;
				break;
			default:
				Width = 1;
				break;
		}

		switch (territory->Height) {
			case 0:
				Height = 0;
				break;
			case 1:
				Height = 1;
				break;
			case 2:
				Height = 2;
				break;
			case 3:
				Height = 3;
				break;
			default:
				Height = 1;
				break;
		}

		NumPlayers = 4;

		switch (territory->Time) {
			case 2:
				Time = TIME_OF_DAY_MORNING;
				break;
			case 0:
				Time = TIME_OF_DAY_AFTERNOON;
				break;
			case 1:
				Time = TIME_OF_DAY_DUSK;
				break;
			case 3:
				Time = TIME_OF_DAY_NIGHT;
				break;
			default:
				Time = TIME_OF_DAY_AFTERNOON;
				break;
		}

		MapType = territory->MapType;
		Biome = territory->Biome;
		Cliffs = territory->CliffsDefault;
		Accessibility = territory->AccessibilityDefault;
		Hills = territory->HillsDefault;
		WaterAmount = territory->WaterDefault;
		Tiberium = territory->TiberiumAmountDefault;
		TiberiumLayout = territory->TiberiumFieldsDefault;
		Vegetation = territory->VegetationDefault;
		Cities = territory->CitiesDefault;
		Resources = territory->Resources;
	}
}

// FUNCTION: GAMEMD 0x005975E0
void MapSeedClass::Fixup_Settings(void)
{
	if (Resources >= RESOURCES_COUNT) {
		Resources = RESOURCES_EXTREME;
	} else if (Resources < RESOURCES_LOW) {
		Resources = RESOURCES_LOW;
	}
	if (MapType >= MAPTYPE_COUNT) {
		MapType = MAPTYPE_MOUNTAINOUS;
	} else if (MapType < MAPTYPE_ARCHIPELAGO) {
		MapType = MAPTYPE_ARCHIPELAGO;
	}
	if (Time >= TIME_OF_DAY_COUNT) {
		Time = TIME_OF_DAY_COUNT - 1;
	} else if (Time < TIME_OF_DAY_FIRST) {
		Time = TIME_OF_DAY_FIRST;
	}
	if (Hills > 100) {
		Hills = 100;
	} else if (Hills < 0) {
		Hills = 0;
	}
	if (WaterAmount > 100) {
		WaterAmount = 100;
	} else if (WaterAmount < 0) {
		WaterAmount = 0;
	}
	if (NumPlayers > MAX_PLAYERS) {
		NumPlayers = MAX_PLAYERS;
	} else if (NumPlayers < 2) {
		NumPlayers = 2;
	}
	if (Tiberium > 100) {
		Tiberium = 100;
	} else if (Tiberium < 1) {
		Tiberium = 1;
	}
	if (TiberiumLayout > 100) {
		TiberiumLayout = 100;
	} else if (TiberiumLayout < 0) {
		TiberiumLayout = 0;
	}
	if (Vegetation > 100) {
		Vegetation = 100;
	} else if (Vegetation < 0) {
		Vegetation = 0;
	}
	if (Cities > 100) {
		Cities = 100;
	} else if (Cities < 0) {
		Cities = 0;
	}
	if (Width >= 4) {
		Width = MAPSIZE_VERY_LARGE;
	} else if (Width < 0) {
		Width = 0;
	}
	if (Height >= 4) {
		Height = MAPSIZE_VERY_LARGE;
	} else if (Height < 0) {
		Height = 0;
	}
	if (Accessibility > 100) {
		Accessibility = 100;
	} else if (Accessibility < 0) {
		Accessibility = 0;
	}
	if (Cliffs > 100) {
		Cliffs = 100;
	} else if (Cliffs < 0) {
		Cliffs = 0;
	}
	if (Seed > 65535) {
		Seed = 65535;
	} else if (Seed < 0) {
		Seed = 0;
	}
}

// FUNCTION: GAMEMD 0x00597730
bool MapSeedClass::Save(const char * name)
{
	if (name) {
		return(Save_File(name, MapDescription));
	}

	if (BASECLASS::Save(MapDescription)) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00597760
bool MapSeedClass::Save_File(const char * file_name, const wchar_t * descr)
{
	if (file_name != NULL) {
		DebugString("Saving random map: %s - %ls\n", file_name, descr);
		CCFileClass file(file_name);
		INIClass ini;
		if (descr) {
			wcscpy(MapDescription, descr);
		}
		ini.Put_UnicodeString("RandomMap", "Description", descr);
		ini.Put_Int("RandomMap", "Width", Width, 0);
		ini.Put_Int("RandomMap", "Height", Height, 0);
		ini.Put_Int("RandomMap", "NumPlayers", NumPlayers, 0);
		ini.Put_Int("RandomMap", "Seed", Seed, 0);
		ini.Put_Int("RandomMap", "MapType", MapType, 0);
		ini.Put_Int("RandomMap", "Theater", Biome, BIOME_FIRST);
		ini.Put_Int("RandomMap", "Time", Time, TIME_OF_DAY_FIRST);
		ini.Put_Int("RandomMap", "RegionSize", Cliffs, 0);
		ini.Put_Int("RandomMap", "Ruggedness", Hills, 0);
		ini.Put_Int("RandomMap", "Accessibility", Accessibility, 0);
		ini.Put_Int("RandomMap", "WaterAmount", WaterAmount, 0);
		ini.Put_Int("RandomMap", "Tiberium", Tiberium, 0);
		ini.Put_Int("RandomMap", "TiberiumLayout", TiberiumLayout, 0);
		ini.Put_Int("RandomMap", "Vegetation", Vegetation, 0);
		ini.Put_Int("RandomMap", "UrbanPresence", Cities, 0);
		ini.Put_Int("RandomMap", "Resources", Resources, 0);
		ini.Save(file);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00597A10
bool MapSeedClass::Load(const char * name)
{
	if (name) {
		return(Load_File(name));
	}

	if (BASECLASS::Load()) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00597A30
bool MapSeedClass::Load_File(const char * file_name)
{
	if (file_name != NULL) {
		DebugString("Loading random map: %s\n", file_name);
		CCFileClass file(file_name);
		INIClass ini;

		if (ini.Load(file, false)) {
			ini.Get_UnicodeString("RandomMap", "Description", StringTable::LoadString("TXT_RANDOM_MAP_DESCRIPTION", NULL, "D:\\ra2mdpost\\MapGen.cpp", 5433), MapDescription, ARRAY_SIZE(MapDescription));
			Width = ini.Get_Int("RandomMap", "Width", Width);
			Height = ini.Get_Int("RandomMap", "Height", Height);
			NumPlayers = ini.Get_Int("RandomMap", "NumPlayers", NumPlayers);
			Seed = ini.Get_Int("RandomMap", "Seed", Seed);
			MapType = ini.Get_Int("RandomMap", "MapType", MapType);
			Biome = ini.Get_Int("RandomMap", "Theater", Biome);
			Time = ini.Get_Int("RandomMap", "Time", Time);
			Cliffs = ini.Get_Int("RandomMap", "RegionSize", Cliffs);
			Hills = ini.Get_Int("RandomMap", "Ruggedness", Hills);
			Accessibility = ini.Get_Int("RandomMap", "Accessibility", Accessibility);
			WaterAmount = ini.Get_Int("RandomMap", "WaterAmount", WaterAmount);
			Tiberium = ini.Get_Int("RandomMap", "Tiberium", Tiberium);
			TiberiumLayout = ini.Get_Int("RandomMap", "TiberiumLayout", TiberiumLayout);
			Vegetation = ini.Get_Int("RandomMap", "Vegetation", Vegetation);
			Cities = ini.Get_Int("RandomMap", "UrbanPresence", Cities);
			Resources = ini.Get_Int("RandomMap", "Resources", Resources);
			return(true);
		}
		return(false);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00597D40
bool MapSeedClass::Delete(void)
{
	return(BASECLASS::Delete());
}

// FUNCTION: GAMEMD 0x00597D50
bool MapSeedClass::Delete_File(const char * file_name)
{
	return(BASECLASS::Delete_File(file_name));
}

// FUNCTION: GAMEMD 0x00597D60
bool MapSeedClass::Read_File(FileEntryClass * entry, WIN32_FIND_DATAA * ff)
{
	wchar_t buffer[128];

	if (entry != NULL && ff != NULL) {
		if (stricmp(ff->cFileName, RANDOM_MAP_FILE_NAME) && stricmp(ff->cFileName, "lastmap.sed")) {
			CCFileClass file(ff->cFileName);
			INIClass ini;
			if (ini.Load(file, false)) {
				if (ini.Get_UnicodeString("RandomMap", "Description", L"", buffer, ARRAY_SIZE(buffer)) > 0) {
					wcsncpy(entry->Descr, buffer, ARRAY_SIZE(entry->Descr));
					entry->Old = false;
					entry->Valid = true;
				} else {
					entry->Descr[0] = 0;
					entry->Old = true;
					entry->Valid = false;
				}
				entry->Scenario = 0;
				entry->House = HOUSE_FIRST;
				strncpy(entry->Filename, ff->cFileName, sizeof(entry->Filename));
				if (!strlen(entry->Filename)) {
					strncpy(entry->Filename, ff->cAlternateFileName, sizeof(entry->Filename));
				}
				entry->DateTime.dwHighDateTime = ff->ftLastWriteTime.dwHighDateTime;
				entry->DateTime.dwLowDateTime = ff->ftLastWriteTime.dwLowDateTime;
				return(true);
			}
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00597F80
wchar_t const * MapSeedClass::GetUIString_Load(void) const
{
	return StringTable::LoadString("GUI:LoadMapMenu", NULL, "D:\\ra2mdpost\\MapGen.cpp", 5572);
}

// FUNCTION: GAMEMD 0x00597FA0
wchar_t const * MapSeedClass::GetUIString_Save(void) const
{
	return StringTable::LoadString("GUI:SaveMapMenu", NULL, "D:\\ra2mdpost\\MapGen.cpp", 5578);
}

// FUNCTION: GAMEMD 0x00597FC0
wchar_t const * MapSeedClass::GetUIString_Delete(void) const
{
	return StringTable::LoadString("GUI:DeleteMapMenu", NULL, "D:\\ra2mdpost\\MapGen.cpp", 5584);
}

// FUNCTION: GAMEMD 0x00597FE0
wchar_t const * MapSeedClass::GetUIString_GameSaved(void) const
{
	return StringTable::LoadString("GUI:MapSaved", NULL, "D:\\ra2mdpost\\MapGen.cpp", 5590);
}

// FUNCTION: GAMEMD 0x00598000
double Random_Fraction(void)
{
	return RMG_RANDOM_DOUBLE(1);
}

// FUNCTION: GAMEMD 0x00598030
unsigned int Pick_Random_UInt(unsigned int minval, unsigned int maxval)
{
	unsigned int value = 0;
	while (true) {
		value = ((Random_Fraction() * (maxval - minval + 1)) + (double)minval);
		if (value <= maxval) {
			break;
		}
	}
	return(value);
}

// FUNCTION: GAMEMD 0x005980A0
NormalDistribution::NormalDistribution(double (*function)(void))
{
	HasSpare = false;
	Spare = 0;
	Rand = function;
}

// FUNCTION: GAMEMD 0x005980C0
double NormalDistribution::operator ()(void)
{
	if (HasSpare) {
		HasSpare = false;
		return Spare;
	}

	double u = 0.0;
	double v = 0.0;
	double s = 0.0;

	do {
		u = 2.0 * Rand() - 1.0;
		v = 2.0 * Rand() - 1.0;
		s = v * v + u * u;
	} while (s >= 1.0 || s == 0.0);

	double l = log(s);
	double f = fastmath::sqrt((-l - l) / s);
	double r1 = f * u;
	double r2 = f * v;
	Spare = r2;
	HasSpare = true;
	return(r1);
}

// FUNCTION: GAMEMD 0x00598160
double Sample_Normal(double mean, double standard_dev)
{
	return(standard_dev * RMGGaussian() + mean);
}

// FUNCTION: GAMEMD 0x00598180
double Sample_Truncated_Normal(double mean, double scale, double lower_bound, double upper_bound)
{
	double value;

	if (mean - scale > upper_bound || mean + scale < lower_bound) {
		scale = (upper_bound - lower_bound) * 0.5;
		mean = scale + lower_bound;
	}
	do {
		value = Sample_Normal(mean, scale);
	} while (value < lower_bound || value > upper_bound);
	return(value);
}

bool Generate_Starting_Points(void);

static inline void Show_Progress_Control(HWND dialog, int show)
{
	HWND control = GetDlgItem(dialog, IDC_PROGRESS_TEXT);
	if (control) ShowWindow(control, show);
}

static inline void Initialize_Map_Progress(HWND dialog)
{
	Progress.Initialize(100.0, 1, dialog);
	Progress.Set_Graphic_Data("PROGBAR2.SHP", NULL, NULL);
	Progress.Set_Layout(Point2D(-1, -1), NULL, false, true);
	Progress.Display_Progress();
	Show_Progress_Control(dialog, SW_SHOW);
}

// FUNCTION: GAMEMD 0x005981F0
void MapGeneratorClass::Load_Settings(void)
{
	static char const * section = "General";
	CCFileClass file("RMGMD.INI");
	CCINIClass * ini = new CCINIClass;
	ini->Reset();
	ini->Load(file, false, false);

	RMGLevelLightSettings.Clear();
	RMGVegetationMinimums.Clear();
	RMGVegetationMaximums.Clear();
	TemperateOrePatchLamps.Clear();
	SnowOrePatchLamps.Clear();
	TemperateAmbientLight.Clear();
	SnowAmbientLight.Clear();

	int minimum = ini->Get_Int(section, "RMGMinimumTiberium", RMGMinimumTiberium);
	RMGMinimumTiberium = minimum;
	int maximum = ini->Get_Int(section, "RMGMaximumTiberium", RMGMaximumTiberium);
	RMGMaximumTiberium = maximum;
	RMGLevelLightSettings = ini->Get_IntList(section, "RMGLevelLightSettings", RMGLevelLightSettings);
	RMGVegetationMinimums = ini->Get_IntList(section, "RMGVegetationMinimums", RMGVegetationMinimums);
	RMGVegetationMaximums = ini->Get_IntList(section, "RMGVegetationMaximums", RMGVegetationMaximums);
	TemperateAmbientLight = ini->Get_IntList(section, "TemperateAmbientLight", TemperateAmbientLight);
	SnowAmbientLight = ini->Get_IntList(section, "SnowAmbientLight", SnowAmbientLight);
	TemperateAmbientRed = ini->Get_IntList(section, "TemperateAmbientRed", TemperateAmbientRed);
	TemperateAmbientGreen = ini->Get_IntList(section, "TemperateAmbientGreen", TemperateAmbientGreen);
	TemperateAmbientBlue = ini->Get_IntList(section, "TemperateAmbientBlue", TemperateAmbientBlue);
	SnowAmbientRed = ini->Get_IntList(section, "SnowAmbientRed", SnowAmbientRed);
	SnowAmbientGreen = ini->Get_IntList(section, "SnowAmbientGreen", SnowAmbientGreen);
	SnowAmbientBlue = ini->Get_IntList(section, "SnowAmbientBlue", SnowAmbientBlue);
	int trees = ini->Get_Int(section, "MaxTrees", MaxTrees);
	MaxTrees = trees;
	TemperateOrePatchLamps = TGet_TypeList<BuildingTypeClass>(*ini, section, "TemperateOrePatchLamps", TemperateOrePatchLamps);
	SnowOrePatchLamps = TGet_TypeList<BuildingTypeClass>(*ini, section, "SnowOrePatchLamps", SnowOrePatchLamps);

	delete ini;
	file.Close();
}

char const * MapGenUrbanBuildingNames[18] = {
	"CITY01", "CITY02", "CITY03", "CITY04", "CITY05", "CITY06", "CITY07", "CITY08", "CITY09", "CITY10", "CITY11", "CITY12", "CITY13", "CITY14", "CITY15", "CITY16", "CITY17", "CITY18"
};

char const * MapGenUrbanUnitNames[7] = {
	"CIV1", "CIV2", "CIV3", "PICK", "WINI", "BUS", "CAR"
};

int DAT_0082B19C[MAPTYPE_COUNT] = {4, 6, 6, 3, 0};

// FUNCTION: GAMEMD 0x00598960
void MapGeneratorClass::Generate_Random_Map(bool full_init, HWND dialog)
{
	int index;
	CellClass *cell;

	if (RMGCallback) RMGCallback();
	RMGRandom = Random2Class(SeedData.Seed);
	RMGGaussian = NormalDistribution(Random_Fraction);
	if (RMGCallback) RMGCallback();

	bool showProgress = !Scen->IsReadingScenario;
	if (showProgress) {
		Initialize_Map_Progress(dialog);
	}
	if (RMGCallback) RMGCallback();
	DebugString("RMG: Init random map\n");
	Init_Map(full_init);
	if (RMGCallback) RMGCallback();
	ScenarioInit++;
	if (full_init) {
		RandomMapGen.MapPreview->Create_Preview();
		SendMessage(dialog, WM_PAINT, 0, 0);
		if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
			Send_Preview_To_Guests(RandomMapGen.MapPreview);
		}
	}
	if (RMGCallback) RMGCallback();
	Load_Settings();
	DebugString("RMG: Seeding water\n");
	if (SeedData.MapType == MAPTYPE_INLAND || SeedData.MapType == MAPTYPE_MOUNTAINOUS) {
		if (SeedData.WaterAmount) Seed_Water();
	} else {
		Seed_Land();
	}
	Vary_Water_Tiles();
	Update_Progress(55);
	if (RMGCallback) RMGCallback();
	if (full_init) {
		RandomMapGen.MapPreview->Create_Preview();
		SendMessage(dialog, WM_PAINT, 0, 0);
		if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
			Send_Preview_To_Guests(RandomMapGen.MapPreview);
		}
	}
	if (RMGCallback) RMGCallback();
	Update_Progress(60);
	if (RMGCallback) RMGCallback();
	if (full_init) {
		RandomMapGen.MapPreview->Create_Preview();
		SendMessage(dialog, WM_PAINT, 0, 0);
		if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
			Send_Preview_To_Guests(RandomMapGen.MapPreview);
		}
	}
	if (RMGCallback) RMGCallback();
	DebugString("RMG: Init regions\n");
	Init_Regions();
	Update_Progress(65);
	if (RMGCallback) RMGCallback();
	DebugString("RMG: Making regions\n");
	Make_Regions();
	Update_Progress(70);
	if (RMGCallback) RMGCallback();
	if (full_init) {
		RandomMapGen.MapPreview->Create_Preview();
		SendMessage(dialog, WM_PAINT, 0, 0);
		if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
			Send_Preview_To_Guests(RandomMapGen.MapPreview);
		}
	}
	if (RMGCallback) RMGCallback();
	Scatter_Green_Tiles();
	DebugString("RMG: Recalculating cell attributes\n");
	Map.Reset_Iterator();
	while ((cell = Map.Iterate()) != NULL) {
		cell->Recalc_Attributes(-1);
	}
	if (RMGCallback) RMGCallback();
	Update_Progress(75);
	DebugString("RMG: Creating starting points\n");
	bool starts = false;
	while (!starts) {
		starts = Generate_Starting_Points();
		if (starts) starts = Init_Start_Points();
	}
	DebugString("RMG: Adding tech buildings\n");
	if (SeedData.MapType != MAPTYPE_ARCHIPELAGO) Generate_Neutral_Buildings();
	if (RMGCallback) RMGCallback();
	DebugString("RMG: Creating tiberium\n");
	Create_Tiberium();
	if (RMGCallback) RMGCallback();

	if (RMGCellData) {
		int size = MapCellStride * MapCellStride;
		for (index = 0; index < size; ++index) {
			RMGCellData[index].RegionID = -1;
			RMGCellData[index].SpreadID = -1;
		}
	}
	for (index = MapRegionClass::MapRegions.Count() - 1; index >= 0; --index) {
		MapRegionClass *region = MapRegionClass::MapRegions[index];
		if (region) delete region;
	}
	MapRegionClass::TotalCount = 0;
	DebugString("RMG: Recalculating cell attributes\n");
	Map.Reset_Iterator();
	while ((cell = Map.Iterate()) != NULL) {
		cell->Recalc_Attributes(-1);
	}
	Update_Progress(80);
	if (RMGCallback) RMGCallback();
	if (full_init) {
		RandomMapGen.MapPreview->Create_Preview();
		SendMessage(dialog, WM_PAINT, 0, 0);
		if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
			Send_Preview_To_Guests(RandomMapGen.MapPreview);
		}
	}
	if (RMGCallback) RMGCallback();
	Update_Progress(85);
	if (RMGCallback) RMGCallback();
	if (full_init) {
		RandomMapGen.MapPreview->Create_Preview();
		SendMessage(dialog, WM_PAINT, 0, 0);
		if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
			Send_Preview_To_Guests(RandomMapGen.MapPreview);
		}
	}
	if (RMGCallback) RMGCallback();
	DebugString("RMG: Recalculating cell attributes\n");
	Map.Reset_Iterator();
	while ((cell = Map.Iterate()) != NULL) {
		cell->Recalc_Attributes(-1);
	}
	if (RMGCallback) RMGCallback();
	DebugString("RMG: Creating hills\n");
	Generate_Hills();
	Update_Progress(90);
	if (RMGCallback) RMGCallback();
	if (full_init) {
		RandomMapGen.MapPreview->Create_Preview();
		SendMessage(dialog, WM_PAINT, 0, 0);
		if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
			Send_Preview_To_Guests(RandomMapGen.MapPreview);
		}
	}
	if (RMGCallback) RMGCallback();
	DebugString("RMG: Creating LATs, rocks etc\n");
	if (SeedData.Biome == BIOME_TUNDRA) {
		Seed_Vegetation();
		Generate_Vegetation();
	} else {
		Seed_Arctic_Vegetation();
		Generate_Arctic_Vegetation();
	}
	if (RMGCallback) RMGCallback();
	Update_Progress(95);
	if (RMGCallback) RMGCallback();
	if (full_init) {
		RandomMapGen.MapPreview->Create_Preview();
		SendMessage(dialog, WM_PAINT, 0, 0);
		if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) {
			Send_Preview_To_Guests(RandomMapGen.MapPreview);
		}
	}
	ScenarioInit--;
	if (RMGCallback) RMGCallback();
	DebugString("RMG: Recalculating cell attributes\n");
	Map.Reset_Iterator();
	while ((cell = Map.Iterate()) != NULL) {
		cell->Recalc_Attributes(-1);
	}
	if (RMGCallback) RMGCallback();
	TiberiumClass::Init_Tiberium_Growth_System();
	TiberiumClass::Init_Tiberium_Spread_System();
	DebugString("RMG: Cleanup\n");
	Cleanup();
	Update_Progress(100);
	DebugString("RMG: Done\n");
	if (showProgress) {
		Show_Progress_Control(dialog, SW_HIDE);
		Update_Progress(0);
		Progress.Clear_Dialog();
	}
}

// FUNCTION: GAMEMD 0x00599530
void MapGeneratorClass::Cleanup(void)
{
	SeededWaterAmount = 0;
	WorkingRegionID = 0;

	if (RMGCellData != NULL) {
		delete [] RMGCellData;
		RMGCellData = NULL;
	}

	MapRegionClass::Destroy_Cell_Regions();
	Map.Overpass(true);
	DebugString("RMG: Compute Radar Image\n");
	Map.Set_Local_Dimensions(Map.LocalRect);
	Map.Compute_Radar_Image();
}

extern int const DAT_007ED70C[] = {3, 5, 0, 0};

// FUNCTION: GAMEMD 0x00599650
void MapGeneratorClass::Init_Map(bool full_init)
{
	int size_index = SeedData.NumPlayers - 2;
	float width_frac = SeedData.Width * (1.0f / 3.0f);
	float height_frac = SeedData.Height * (1.0f / 3.0f);

	Load_Settings();

	if (SeedData.MapType != MAPTYPE_INLAND && SeedData.MapType != MAPTYPE_MOUNTAINOUS) {
		width_frac = MIN(width_frac, 1.2);
		height_frac = MIN(height_frac, 1.2);
	}

	LocalWidth = (int)(MapSize::_width_min[size_index] * (1.0f - width_frac) + MapSize::_width_max[size_index] * width_frac);
	LocalHeight = (int)(MapSize::_height_min[size_index] * (1.0f - height_frac) + MapSize::_height_max[size_index] * height_frac);

	Rect size(0, 0, LocalWidth + 4, LocalHeight + 12);
	Rect lsize(2, 5, LocalWidth, LocalHeight);

	CellHeight = 4;

	CCINIClass ini;

	ini.Clear();

	CellHeight = 4;

	ini.Put_String("Map", "Theater", Theaters[SeedData.Biome].Name);
	ini.Put_Rect("Map", "Size", size);
	ini.Put_Rect("Map", "LocalSize", lsize);
	ini.Put_Int("Map", "Level", CellHeight, 0);
	ini.Put_String(HouseTypes[HOUSE_GOOD]->IniName, "TechLevel", "0");
	ini.Put_String("Basic", "Player", HouseTypes[HOUSE_GOOD]->IniName);

	double ambient = (SeedData.Biome == THEATER_TEMPERATE ? TemperateAmbientLight[SeedData.Time] : SnowAmbientLight[SeedData.Time]) * 0.01;
	ini.Put_Float("Lighting", "Ambient", ambient);
	ini.Put_Float("Lighting", "RedTint", 1.0);
	ini.Put_Float("Lighting", "GreenTint", 1.0);
	ini.Put_Float("Lighting", "BlueTint", 1.0);
	ini.Put_Float("Lighting", "Ground", 0.0);
	ini.Put_Float("Lighting", "Level", RMGLevelLightSettings[SeedData.Time] / 100);
	ini.Put_Float("Lighting", "IonAmbient", ambient);
	ini.Put_Float("Lighting", "IonRed", 0.3);
	ini.Put_Float("Lighting", "IonGreen", 0.4);
	ini.Put_Float("Lighting", "IonBlue", 0.75);
	ini.Put_Float("Lighting", "IonGround", 0.0);
	ini.Put_Float("Lighting", "IonLevel", 0.0);

	if (!Scen->IsReadingScenario) {
		Progress.Set_Progress_Percent(0, 1);
	}

	if (RMGCallback != NULL) RMGCallback();

	TiberiumClass::Deinit_Tiberium_Spread_System();
	TiberiumClass::Deinit_Tiberium_Growth_System();
	if (!full_init) {
		ScenarioInit++;
		Scen->Set_Scenario_Name("");
		if (Debug_Map) {
			Clear_Scenario();
		}
		Read_Scenario_INI(ini, true);
		Fill_In_Data();
		Cell c(Map.PlayRect.Width / 2 + Map.PlayRect.Height / 2 + 1, Map.PlayRect.Width / 2 + Map.PlayRect.Height / 2);
		Scen->Set_Waypoint(WAYPT_REINF, c);
		Scen->Set_Waypoint(Scen->Home, Scen->Get_Waypoint_Cell(WAYPT_REINF));
		Map[Scen->Get_Waypoint_Cell(Scen->Home)].IsWaypoint = true;
		Map.Set_Tactical_Position(Scen->Get_Waypoint_Coord(Scen->Home));
		ScenarioInit--;
	} else {

		Scen->Reset();
		if (MapPreview == NULL) {
			MapPreview = new MapPreviewClass;
		}

		Update_Progress(2);

		TheaterType theater = (TheaterType)SeedData.Biome;
		bool changed = true;
		TheaterType last = Scen->Theater;

		if (MapSeeder != NULL) {
			last = (TheaterType)MapSeeder->Biome;
			if (MapSeeder->Width == SeedData.Width && MapSeeder->Height == SeedData.Height && last == theater
					&& MapSeeder->NumPlayers == SeedData.NumPlayers) {
				changed = false;
			}
		}

		if (RMGCallback != NULL) RMGCallback();

		if (MapSeeder == NULL || theater != last || changed) {
			for (int index = AbstractTypes.Count() - 1; index >= 0; index--) {
				if (AbstractTypes[index]->What_Am_I() == RTTI_ISOTILETYPE) {
					AbstractTypes.Delete_Index(index);
				}
			}

			if (RMGCallback != NULL) RMGCallback();

			Delete_All_Objects();

			if (RMGCallback != NULL) RMGCallback();

			for (int tile_index = 0; tile_index < IsometricTileTypes.Count(); tile_index++) {
				AbstractTypes.Add(IsometricTileTypes[tile_index]);
			}
		}

		Update_Progress(5);

		if (RMGCallback != NULL) RMGCallback();

		if (changed) {
			Map.Init_Clear();
			Map.Set_Map_Dimensions(size, true, 0, true);
			Map.Set_Local_Dimensions(lsize);
			if (TacticalMap != NULL) {
				delete TacticalMap;
			}
			TacticalMap = new Tactical;
			TacticalMap->Reset_Dirty_Rectangles();
		}

		Update_Progress(10);

		while (Units.Count() > 0) {
			delete Units[Units.Count() - 1];
		}

		while (Infantry.Count() > 0) {
			delete Infantry[Infantry.Count() - 1];
		}

		while (Buildings.Count() > 0) {
			delete Buildings[Buildings.Count() - 1];
		}

		while (Terrains.Count() > 0) {
			delete Terrains[Terrains.Count() - 1];
		}

		if (RMGCallback != NULL) RMGCallback();

		Map.Reset_Iterator();
		CellClass *cptr = Map.Iterate();
		while (cptr != NULL) {
			cptr->Ramp = 0;
			cptr->Height = 4;
			cptr->ITType = ISOTILE_CLEAR;
			cptr->SubTile = 0;
			cptr->Overlay = OVERLAY_NONE;
			cptr->OverlayData = 0;
			cptr = Map.Iterate();
		}

		if (RMGCallback != NULL) RMGCallback();

		Update_Progress(15);

		Map.Compute_Zone_Connections();
		Map.Zone_Reset();
		Map.Reset_All_Subzones();

		Update_Progress(20);

		if (RMGCallback != NULL) RMGCallback();

		Scen->Clear_All_Waypoints();
		Cell c(Map.PlayRect.Width / 2 + Map.PlayRect.Height / 2 + 1, Map.PlayRect.Width / 2 + Map.PlayRect.Height / 2);
		Scen->Set_Waypoint(WAYPT_REINF, c);
		Scen->Set_Waypoint(WAYPT_HOME, Scen->Get_Waypoint_Cell(WAYPT_REINF));
		Map[Scen->Get_Waypoint_Cell(WAYPT_HOME)].IsWaypoint = true;
		Map.Set_Tactical_Position(Scen->Get_Waypoint_Coord(WAYPT_HOME));

		Update_Progress(25);

		if (RMGCallback != NULL) RMGCallback();

		ScenarioInit++;

		if (theater != Scen->Theater) {
			Init_Theater(theater);
			Scen->Theater = theater;
		}

		Update_Progress(30);

		if (RMGCallback != NULL) RMGCallback();

		if (MapSeeder == NULL || theater != last || changed) {
			Rule->Initialize(*RuleINI);
			Scen->Read_Global_INI(*RuleINI);
		}

		Update_Progress(35);

		if (RMGCallback != NULL) RMGCallback();

		if (MapSeeder == NULL || theater != last || changed) {

			if (Houses.Count() == 0) {
				for (int house = 0; house < HouseTypes.Count(); house++) {
					HouseClass * hptr = new HouseClass(HouseTypes[house]);
					hptr->Read_INI(ini);
				}
			}

			if (RMGCallback != NULL) RMGCallback();

			TerrainTypeClass::Init(Scen->Theater);
			if (Scen->Theater != LastTheater) {
				IsometricTileTypeClass::Read_Control_File(Scen->Theater, true);
			} else {
				IsometricTileTypeClass::Clear_Use_Counts();
			}

			OverlayTypeClass::Init(Scen->Theater);

			if (RMGCallback != NULL) RMGCallback();
			if (RMGCallback != NULL) RMGCallback();
			if (RMGCallback != NULL) RMGCallback();

			BuildingTypeClass::Init(Scen->Theater);

			if (RMGCallback != NULL) RMGCallback();

			AnimTypeClass::Init(Scen->Theater);

			if (RMGCallback != NULL) RMGCallback();

			SmudgeTypeClass::Init(Scen->Theater);

			if (RMGCallback != NULL) RMGCallback();

			IsometricTileTypeClass::Load_Tiles(0, 1);
		}
		LastTheater = Scen->Theater;
		ScenarioInit--;
	}

	Update_Progress(40);

	if (RMGCallback != NULL) RMGCallback();

	if (RMGCellData != NULL) {
		delete [] RMGCellData;
	}

	RMGCellData = new MapRegionClass::CellData[MapCellStride * MapCellStride];

	Map.Reset_Iterator();
	CellClass *cptr = Map.Iterate();
	while (cptr != NULL) {
		Cell cell = cptr->CellID;
		MapRegionClass::Get_Cell_Data(cell).CellID = cell;
		cptr->Height = CellHeight;
		cptr = Map.Iterate();
	}

	Update_Progress(45);

	if (RMGCallback != NULL) RMGCallback();

	MapRegionClass::Delete_All_Regions();

	SeededWaterAmount = 0;
	WorkingRegionID = 0;
	PlaceWaterfall = Random_Fraction() < _waterfall_chance;
	Map.Clear_Radar();
	Map.Set_Local_Dimensions(lsize);
	Map.Init_Radar();
	Map.Compute_Radar_Image();

	Scen->AmbientLight = SeedData.Biome == THEATER_TEMPERATE ? TemperateAmbientLight[SeedData.Time] : SnowAmbientLight[SeedData.Time];
	Scen->NormalLighting.LevelLight = RMGLevelLightSettings[SeedData.Time];
	Scen->NormalLighting.RedTint = SeedData.Biome == THEATER_TEMPERATE ? TemperateAmbientRed[SeedData.Time] : SnowAmbientRed[SeedData.Time];
	Scen->NormalLighting.GreenTint = SeedData.Biome == THEATER_TEMPERATE ? TemperateAmbientGreen[SeedData.Time] : SnowAmbientGreen[SeedData.Time];
	Scen->NormalLighting.BlueTint = SeedData.Biome == THEATER_TEMPERATE ? TemperateAmbientBlue[SeedData.Time] : SnowAmbientBlue[SeedData.Time];

	Update_Progress(50);

	if (wcslen(SeedData.MapDescription) == 0) {
		wcscpy(SeedData.MapDescription, StringTable::LoadString("TXT_RANDOM_MAP_DESCRIPTION", NULL, "D:\\ra2mdpost\\MapGen.cpp", 6746));
	}
}

// FUNCTION: GAMEMD 0x0059A670
void MapGeneratorClass::Update_Progress(int percent_progress)
{
	if (Scen->IsReadingScenario) {
		Session.Update_Progress(percent_progress + 99);
	} else {
		Progress.Set_Progress_Percent(0, percent_progress);
	}
}

// FUNCTION: GAMEMD 0x0059A6C0
void MapGeneratorClass::Seed_Land(void)
{
	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr != NULL) {
		cptr->ITType = IsometricTileTypeClass::WaterSet;
		cptr = Map.Iterate();
	}

	switch (SeedData.MapType) {
		case MAPTYPE_ARCHIPELAGO:
			Seed_Land_Type0();
			break;
		case MAPTYPE_CONTINENT:
			Seed_Land_Type1();
			break;
		case MAPTYPE_TEAM_CONTINENTS:
			Seed_Land_Type2();
			break;
	}

	Map.Reset_Iterator();
	cptr = Map.Iterate();
	while (cptr != NULL) {
		if (cptr->ITType == IsometricTileTypeClass::WaterSet) {
			bool inland = true;
			for (int facing = FACING_N; facing < FACING_COUNT; facing += FACING_90) {
				if (!cptr->Adjacent_Cell((FacingType)facing).Is_Tile_Clear()) {
					inland = false;
				}
			}
			if (inland) {
				cptr->ITType = ISOTILE_CLEAR;
			}
		}
		cptr = Map.Iterate();
	}

	Map.Build_All_Shores(0, false);

	if (RMGCellData != NULL) {
		int grid_size = MapCellStride * MapCellStride;
		for (int i = 0; i < grid_size; i++) {
			MapRegionClass::Get_Cell_Data(i).RegionID = -1;
			MapRegionClass::Get_Cell_Data(i).SpreadID = -1;
		}
	}

	for (int i = MapRegionClass::MapRegions.Count() - 1; i >= 0; i--) {
		MapRegionClass * region = MapRegionClass::MapRegions[i];
		if (region != NULL) {
			delete region;
		}
	}

	MapRegionClass::TotalCount = 0;

	Green_Shores();
}

// FUNCTION: GAMEMD 0x0059A8F0
void MapGeneratorClass::Partition_Rect(DynamicVectorClass<Rect> & rects, int count, Rect const & area)
{
	int root = (int)fastmath::sqrt((double)count);
	int cols = (root * root == count) ? root : root + 1;
	int rows = (cols * root >= count) ? root : cols;
	int cell_w = area.Width / cols;
	int cell_h = area.Height / cols;
	int step_x = 0;
	int step_y = 0;
	int skip_x = 0;
	int skip_y = 0;

	if (Random_Fraction() < 0.5) {
		cell_w = area.Width / rows;
		skip_y = cell_h;
		step_x = cell_w;
	} else {
		cell_h = area.Height / rows;
		skip_x = cell_w;
		step_y = cell_h;
	}

	int empty = rows * cols - count;
	Point2D pos = area.Top_Left();

	DynamicVectorClass<int> lengths;
	DynamicVectorClass<int> open;
	for (int i = 0; i < rows; i++) {
		lengths.Add(cols);
		open.Add(i);
	}

	for (int n = 0; n < empty; n++) {
		unsigned int last = open.Count() - 1;
		unsigned int pick;
		do {
			pick = (unsigned int)(RMG_RANDOM_DOUBLE(last + 1));
		} while (pick > last);
		lengths[open[pick]] = root;
		open.Delete_Index(pick);
	}

	for (int row = 0; row < rows; row++) {
		int length = lengths[row];
		if (length < cols) {
			if (skip_x > 0) {
				pos.X += cell_w / 2;
			} else {
				pos.Y += cell_h / 2;
			}
		}
		for (int j = 0; j < length; j++) {
			rects.Add(Rect(pos.X + 2, pos.Y + 2, cell_w - 4, cell_h - 4));
			pos.X += skip_x;
			pos.Y += skip_y;
		}
		pos.X += step_x;
		pos.Y += step_y;
		if (skip_x > 0) {
			pos.X = area.X;
		} else {
			pos.Y = area.Y;
		}
	}
}

// FUNCTION: GAMEMD 0x0059AD10
void MapGeneratorClass::Seed_Land_Type0(void)
{
	WorkingRegionID = 1;
	DynamicVectorClass<Rect> regions;
	unsigned int range = MAX(2, SeedData.NumPlayers / 2);
	unsigned int selected;
	do {
		selected = (unsigned int)(RMG_RANDOM_DOUBLE(range) + 1.0);
	} while (selected > range);
	Rect area = Map.LocalRect;
	Partition_Rect(regions, SeedData.NumPlayers + selected, area);
	Clear_Cell_Data_Spreads();
	while (regions.Count() > 0) {
		Rect region = regions[0];
		double const fraction = (unsigned int)RMGRandom() * (1.0 / UINT_MAX);
		int count = (int)((fraction * 0.05 + 0.45) * (region.Width * region.Height * 2));
		Point2D center;
		center.X = region.Width / 2 + region.Height / 2 + region.Y + region.X + 1;
		center.Y = region.Height / 2 - region.Width / 2 - region.X + Map.PlayRect.Width + region.Y;
		int attempt = 0;
		int result = 0;
		while (!result && attempt < 10) {
			result = Spread_Land(count, region, center, true, Cell(center.X, center.Y), 0.25, false);
			if (!result) ++WorkingRegionID;
			++attempt;
		}
		regions.Delete_Index(0);
	}
}

extern int const RMGLandType1MaximumTries = 100;

extern double const RMGLandType1MinimumFraction = 0.45;
extern double const RMGLandType1MaximumFraction = 0.5;
extern double const RMGLandType1ChunkFraction = 0.03;

// FUNCTION: GAMEMD 0x0059AFA0
void MapGeneratorClass::Seed_Land_Type1(void)
{
	WorkingRegionID = 1;
	int total = Map_Cell_Count();
	int placed = 0;
	int tries = 0;
	double current = 0.0;
	double target = (1.0 - SeedData.WaterAmount * 0.01) * (RMGLandType1MaximumFraction - RMGLandType1MinimumFraction) + RMGLandType1MinimumFraction;
	int maximum = (int)((double)total * RMGLandType1ChunkFraction * target);
	Point2D origin(Map.PlayRect.Width / 2 + Map.PlayRect.Height / 2 + 1,
				   Map.PlayRect.Width / 2 + Map.PlayRect.Height / 2);
	Point2D seed = origin;

	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr != NULL) {
		MapRegionClass::Get_Cell_Data(cptr->Fetch_CellID()).SpreadID = 0;
		cptr = Map.Iterate();
	}

	Rect bounds = Map.LocalRect;
	bounds.X++;
	bounds.Y++;
	bounds.Width -= 2;
	bounds.Height -= 2;
	while (current < target && tries < RMGLandType1MaximumTries) {
		int size = (int)((target - current) * (double)total);
		size = MIN(size, maximum);
		current = (double)(placed += Spread_Land(size, bounds, seed, true, Cell(origin.X, origin.Y), 0.75, true)) / (double)total;
		tries++;

		int nearest = 50000;
		Cell closest(0, 0);
		Map.Reset_Iterator();
		cptr = Map.Iterate();
		while (cptr != NULL) {
			if (MapRegionClass::Get_Cell_Data(cptr->CellID).SpreadID == 0) {
				int distance = abs(cptr->CellID.X - origin.X) + abs(cptr->CellID.Y - origin.Y);
				if (distance < nearest) {
					nearest = distance;
					closest = cptr->CellID;
				}
			}
			cptr = Map.Iterate();
		}
		seed = Point2D(closest.X, closest.Y);
	}
}

extern int const RMGLandType2MaximumTries = 100;

extern double const RMGLandType2MinimumFraction = 0.15;
extern double const RMGLandType2MaximumFraction = 0.2;
extern double const RMGLandType2ChunkFraction = 0.06;

// FUNCTION: GAMEMD 0x0059B200
void MapGeneratorClass::Seed_Land_Type2(void)
{
	WorkingRegionID = 1;
	int total = Map_Cell_Count();
	int tries = 0;
	double target = (1.0 - SeedData.WaterAmount * 0.01) * (RMGLandType2MaximumFraction - RMGLandType2MinimumFraction) + RMGLandType2MinimumFraction;
	int maximum = (int)((double)total * RMGLandType2ChunkFraction * target);

	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr != NULL) {
		MapRegionClass::Get_Cell_Data(cptr->Fetch_CellID()).SpreadID = 0;
		cptr = Map.Iterate();
	}

	Rect halves[2];
	if (Random_Fraction() < 0.5) {
		halves[0] = Rect(Map.LocalRect.X, Map.LocalRect.Y, Map.LocalRect.Width / 2 - 1, Map.LocalRect.Height);
		halves[1] = Rect(Map.LocalRect.X + Map.LocalRect.Width / 2 + 1, Map.LocalRect.Y, Map.LocalRect.Width / 2 - 1, Map.LocalRect.Height);
	} else {
		halves[0] = Rect(Map.LocalRect.X, Map.LocalRect.Y, Map.LocalRect.Width, Map.LocalRect.Height / 2 - 1);
		halves[1] = Rect(Map.LocalRect.X, Map.LocalRect.Y + Map.LocalRect.Height / 2 + 1, Map.LocalRect.Width, Map.LocalRect.Height / 2 - 1);
	}

	for (int half = 0; half < ARRAY_SIZE(halves); half++) {
		int placed = 0;
		double current = 0.0;
		Rect bounds = halves[half];
		Point2D origin(bounds.X + bounds.Width / 2 + bounds.Height / 2 + bounds.Y + 1,
					   bounds.Y + Map.PlayRect.Width + bounds.Height / 2 - bounds.Width / 2 - bounds.X);
		Point2D seed = origin;
		double x_scale;
		double y_scale;
		if (bounds.Height > bounds.Width) {
			x_scale = (double)bounds.Height / (double)bounds.Width * 1.2;
			y_scale = 1.0;
		} else {
			x_scale = 1.0;
			y_scale = (double)bounds.Width / (double)bounds.Height * 1.2;
		}
		double half_width = (double)bounds.Width * 0.5;
		double inverse_x = 1.0 / (half_width * half_width);
		double half_height = (double)bounds.Height * 0.5;
		double inverse_y = 1.0 / (half_height * half_height);

		while (current < target && tries < RMGLandType2MaximumTries) {
			int size = (int)((target - current) * (double)total);
			size = MIN(size, maximum);
			current = (double)(placed += Spread_Land(size, bounds, seed, true, Cell(origin.X, origin.Y), 0.75, true)) / (double)total;
			tries++;

			int nearest = 50000;
			Cell closest(0, 0);
			int count = MapCellStride * MapCellStride;
			int minimum_diagonal = bounds.X * 2 - Map.PlayRect.Width + 1;
			int maximum_diagonal = minimum_diagonal + bounds.Width * 2 + 2;
			int minimum_sum = Map.PlayRect.Width + bounds.Y * 2 + 1;
			int maximum_sum = minimum_sum + bounds.Height * 2 + 2;
			for (int index = 0; index < count; index++) {
				MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(index);
				Cell const & candidate = data.CellID;
				int sum = candidate.X + candidate.Y;
				int diagonal = candidate.X - candidate.Y;
				if (sum >= minimum_sum && sum <= maximum_sum && diagonal >= minimum_diagonal && diagonal <= maximum_diagonal && data.SpreadID == 0 && Cell_In_Generation_Shape(candidate, bounds, true, inverse_x, inverse_y)) {
					double dy = (double)abs(candidate.Y - origin.Y) * y_scale;
					double dx = (double)abs(candidate.X - origin.X) * x_scale;
					int distance = (int)(dy + dx);
					if (distance < nearest) {
						nearest = distance;
						closest = candidate;
					}
				}
			}
			seed = Point2D(closest.X, closest.Y);
		}
	}
}

// FUNCTION: GAMEMD 0x0059B6D0
void MapGeneratorClass::Green_Shores(void)
{
	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr != NULL) {
		if (cptr->Is_Tile_Shore()) {
			for (int facing = FACING_N; facing < FACING_COUNT; facing += FACING_90) {
				CellClass * adjacent = &cptr->Adjacent_Cell((FacingType)facing);
				if (adjacent->Is_Tile_Clear()) {
					adjacent->ITType = IsometricTileTypeClass::GreenTile;
				}
			}
		}
		cptr = Map.Iterate();
	}
}

// FUNCTION: GAMEMD 0x0059B740
void MapGeneratorClass::Scatter_Green_Tiles(void)
{
	DynamicVectorClass<CellClass *> candidates;
	candidates.Set_Growth_Step(10000);

	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr != NULL) {
		if (cptr->Is_Tile_Clear_To_Green_LAT()) {
			for (int facing = FACING_N; facing < FACING_COUNT; facing += FACING_90) {
				CellClass * adjacent = &cptr->Adjacent_Cell((FacingType)facing);
				if (adjacent->Is_Tile_Clear()) {
					candidates.Add(adjacent);
				}
			}
		}
		cptr = Map.Iterate();
	}

	int passes = candidates.Count() / 3;
	if (passes > 1000) {
		passes = 1000;
	}
	for (int pass = passes; pass > 0; pass--) {
		int index = Pick_Random_UInt(0, candidates.Count() - 1);
		CellClass * chosen = candidates[index];
		candidates.Delete_Index(index);
		chosen->ITType = IsometricTileTypeClass::GreenTile;
		for (int facing = FACING_N; facing < FACING_COUNT; facing += FACING_90) {
			CellClass * adjacent = &chosen->Adjacent_Cell((FacingType)facing);
			if (adjacent->Is_Tile_Clear()) {
				candidates.Add(adjacent);
			}
		}
	}
}

static double Map_Cell_Distance(Cell const & from, Cell const & to)
{
	int dx = from.X - to.X;
	int dy = from.Y - to.Y;
	return fastmath::sqrt((double)(dy * dy + dx * dx));
}

// FUNCTION: GAMEMD 0x0059B940
float MapGeneratorClass::Direction_Weighted_Cell_Distance(Cell const & from, Cell const & to, Rect const & rect, Cell const & center, float weight_x, float weight_y)
{
	if (!(rect == RECT_NONE)) {
		int u = abs(((to.X - to.Y) >> 1) - ((center.X - center.Y) >> 1));
		int v = abs(((to.X + to.Y) >> 1) - ((center.X + center.Y) >> 1));
		if (u == 0 && v == 0) {
			return 0.0f;
		}
		double length = fastmath::sqrt((double)(v * v + u * u));
		double ratio_u = u / length;
		double ratio_v = v / length;
		int x = from.X - to.X;
		int y = from.Y - to.Y;
		double steps = MAX(abs(x), abs(y));
		return (weight_x * ratio_u + ratio_v * weight_y) * steps;
	}
	return Map_Cell_Distance(from, to);
}

// FUNCTION: GAMEMD 0x0059BAB0
bool MapGeneratorClass::Cell_In_Generation_Shape(Cell const & cell, Rect const & rect, bool ellipse, double scale_x, double scale_y)
{
	if (rect == RECT_NONE) {
		return true;
	}
	if (ellipse) {
		int a = cell.X - rect.X * 2 - cell.Y + Map.PlayRect.Width - 1;
		int b = cell.X - rect.Y * 2 - Map.PlayRect.Width + cell.Y - 1;
		double u = a * 0.5 - rect.Width * 0.5;
		double v = b * 0.5 - rect.Height * 0.5;
		return (u * u) * scale_x + (v * v) * scale_y < 1.0;
	}
	return rect.Is_Point_Within(Point2D(cell.X, cell.Y));
}

// FUNCTION: GAMEMD 0x0059BBC0
int MapGeneratorClass::Spread_Land(int size, Rect const & bounds, Point2D const & seed,
	bool ellipse, Cell const & center, double ratio, bool directional)
{
	size = MAX(size, 400);
	int capacity = MAX(size * 8 + 2, 100);
	CellNode * nodes = new CellNode[capacity];
	PriorityQueueClass<CellNode> * heap = new PriorityQueueClass<CellNode>(capacity);
	Cell start;
	if (seed.X == 0 && seed.Y == 0) {
		int tries = 0;
		do {
			unsigned int x = Pick_Random_UInt(0, Map.PlayRect.Width - 1);
			unsigned int y = Pick_Random_UInt(0, Map.PlayRect.Height - 1);
			Cell first_offset = Cell(1, Map.PlayRect.Width) + Cell(x, -x);
			start = first_offset + Cell(y, y);
		} while (++tries < 200 && !(MapRegionClass::CellData::Get_Region(start) == 0 && Map[start].Is_Tile_With_Water()));
		if (tries >= 200) return 0;
	} else {
		start = Cell(seed.X, seed.Y);
	}

	float weight_x = 0.0f;
	float weight_y = 0.0f;
	if (!(bounds == RECT_NONE)) {
		int width = bounds.Width;
		int height = bounds.Height;
		if (width > height) {
			weight_x = 1.0f;
			weight_y = (double)width / height * 1.2;
		} else {
			weight_x = (double)height / width * 1.2;
			weight_y = 1.0f;
		}
	}

	double current_x = start.X;
	double current_y = start.Y;
	int seeded_count = 0;
	heap->Clear();
	int used = 1;
	nodes[0].Element = start;
	nodes[0].Score = 0.0f;
	MapRegionClass::CellData::Set_Spread(start, WorkingRegionID);
	heap->Insert(nodes[0]);
	CellNode * node = heap->Extract_Min();
	double scale_x = 1.0 / ((bounds.Width * 0.5) * (bounds.Width * 0.5));
	double scale_y = 1.0 / ((bounds.Height * 0.5) * (bounds.Height * 0.5));
	while (seeded_count < size) {
		if (node == NULL) break;
		MapRegionClass::CellData::Set_Region(node->Element, WorkingRegionID);
		Map[node->Element].ITType = ISOTILE_CLEAR;
		int facing = FACING_FIRST;
		for (; facing < FACING_COUNT; facing += FACING_90) {
			Cell adjacent = node->Element + AdjacentCell[facing & 7];
			if (My_In_Radar(adjacent)) {
				MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(adjacent);
				if (data.RegionID == 0 && data.SpreadID != WorkingRegionID &&
					Map[adjacent].Is_Tile_With_Water() && used < capacity &&
					Cell_In_Generation_Shape(adjacent, bounds, ellipse, scale_x, scale_y)) {
					nodes[used].Element = adjacent;
					Cell moving_seed = Cell((int)(current_x + 0.5), (int)(current_y + 0.5));
					if (directional) {
						nodes[used].Score = Direction_Weighted_Cell_Distance(moving_seed, adjacent, bounds, center, weight_x, weight_y);
					} else {
						nodes[used].Score = Get_Tile_Patch_Score(adjacent, moving_seed);
					}
					data.SpreadID = WorkingRegionID;
					heap->Insert(nodes[used++]);
				}
			}
		}
		current_x += RMGGaussian() * ratio;
		current_y += RMGGaussian() * ratio;
		++seeded_count;
		node = heap->Extract_Min();
	}

	CellNode * remaining = heap->Extract_Min();
	while (remaining != NULL) {
		CellClass * current = &Map[remaining->Element];
		MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(remaining->Element);
		if (data.RegionID == 0 && current->Is_Tile_With_Water()) {
			current->ITType = ISOTILE_CLEAR;
			data.RegionID = WorkingRegionID;
		}
		remaining = heap->Extract_Min();
		++seeded_count;
	}
	delete[] nodes;
	delete heap;
	bool success = Map.Build_All_Shores(WorkingRegionID, true);
	Clear_Shore_Tiles();
	int result;
	if (!success) {
		Clear_Region_Cells(WorkingRegionID, 0, -1, IsometricTileTypeClass::WaterSet);
		result = 0;
	} else {
		result = seeded_count;
		WorkingRegionID++;
	}
	return result;
}

// FUNCTION: GAMEMD 0x0059C530
void MapGeneratorClass::Clear_Shore_Tiles(void)
{
	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr != NULL) {
		if (cptr->ITType >= IsometricTileTypeClass::ShorePieces && cptr->ITType < IsometricTileTypeClass::ShorePieces + SHORE_PIECES_COUNT) {
			cptr->ITType = ISOTILE_CLEAR;
			cptr->SubTile = 0;
		}
		cptr = Map.Iterate();
	}
}

// FUNCTION: GAMEMD 0x0059C580
void MapGeneratorClass::Seed_Water(void)
{
	WorkingRegionID++;

	bool river_seeded;
	bool lake_seeded;
	int i;
	int j;

	if ((SeedData.MapType == MAPTYPE_INLAND || SeedData.MapType == MAPTYPE_MOUNTAINOUS) && SeedData.WaterAmount > 20) {
		i = 0;
		river_seeded = false;
		while (!river_seeded && i < 10) {
			river_seeded = Seed_River(Cell(0, 0), 0.0, 0);
			i++;
		}
		if (river_seeded) {
			WorkingRegionID++;
		}
	}

	j = 0;
	lake_seeded = false;
	while (!lake_seeded && j < 10) {
		lake_seeded = Seed_Lake(Cell(0, 0));
		j++;
	}
	if (lake_seeded) {
		WorkingRegionID++;
	}
}

// FUNCTION: GAMEMD 0x0059C630
void MapGeneratorClass::Vary_Water_Tiles(void)
{
	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr != NULL) {
		if (cptr->ITType == IsometricTileTypeClass::WaterSet && cptr->SubTile == 0) {
			CellClass * east = &cptr->Adjacent_Cell(FACING_E);
			CellClass * south = &cptr->Adjacent_Cell(FACING_S);
			CellClass * southeast = &cptr->Adjacent_Cell(FACING_SE);
			if (east->ITType == IsometricTileTypeClass::WaterSet && east->SubTile == 0
				&& south->ITType == IsometricTileTypeClass::WaterSet && south->SubTile == 0
				&& southeast->ITType == IsometricTileTypeClass::WaterSet && southeast->SubTile == 0
				&& Pick_Random_UInt(1, 10) != 1) {
				int pick = Pick_Random_UInt(0, 241);
				int tile_index;
				if (pick >= 240) {
					tile_index = 247 - pick;
				} else {
					tile_index = pick / 40;
				}
				MapGeneratorClass::Place_Tile((IsometricTileType)(IsometricTileTypeClass::WaterSet + tile_index), cptr->CellID, MapRegionClass::CellData::Get_Region(cptr->CellID), -1);
			} else {
				cptr->ITType = (IsometricTileType)(IsometricTileTypeClass::WaterSet + 8 + Pick_Random_UInt(0, 200) / 40);
			}
		}
		cptr = Map.Iterate();
	}
}

// FUNCTION: GAMEMD 0x0059C800
bool MapGeneratorClass::Green_Region_Tiles(int region_id)
{
	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr != NULL) {
		if (MapRegionClass::CellData::Get_Region(cptr->CellID) == region_id) {
			if (cptr->ITType == ISOTILE_CLEAR || cptr->ITType == ISOTILE_NONE) {
				cptr->ITType = IsometricTileTypeClass::GreenTile;
			}
		}
		cptr = Map.Iterate();
	}
	return true;
}

// FUNCTION: GAMEMD 0x0059C880
void MapGeneratorClass::Clear_Region_Cells(int id, int new_id, int cell_height, IsometricTileType ittype)
{
	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr != NULL) {
		MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(cptr->Fetch_CellID());
		if (data.RegionID == id) {
			data.RegionID = new_id;
			data.CanExpand = false;
			cptr->ITType = ittype;
			cptr->SubTile = 0;
			cptr->Height = cell_height == -1 ? CellHeight : cell_height;
		}
		cptr = Map.Iterate();
	}
}

// FUNCTION: GAMEMD 0x0059C920
bool MapGeneratorClass::Seed_Lake(Cell const & origin)
{
	unsigned char success = true;
	int spreadLimit = Get_Target_Water_Amount() - SeededWaterAmount;
	if (spreadLimit <= 75)
		return false;
	int capacity = spreadLimit * 2 + 2;
	CellNode * nodes = new CellNode[capacity > 100 ? capacity : 100];
	PriorityQueueClass<CellNode> * heap = new PriorityQueueClass<CellNode>(capacity > 100 ? capacity : 100);
	Map.Reset_Iterator();
	for (CellClass * cell = Map.Iterate(); cell; cell = Map.Iterate()) {
		Cell position = cell->CellID;
		unsigned index = position.Y * MapCellStride + position.X;
		RMGCellData[index].SpreadID = 0;
	}
	Cell const no_origin(0, 0);
	int gridSize = MapCellStride * MapCellStride;
	if (origin == no_origin) {
		for (int i = 0; i < gridSize; ++i)
			MapRegionClass::Get_Cell_Data(i).Interior = false;
		Clear_Region_Border(0, 2, -2);
		for (i = 0; i < gridSize; ++i) {
			int storedRegion = MapRegionClass::Get_Cell_Data(i).RegionID;
			if (storedRegion == 0 || storedRegion == WorkingRegionID)
				MapRegionClass::Get_Cell_Data(i).Interior = true;
			else if (storedRegion == -2)
				MapRegionClass::Get_Cell_Data(i).RegionID = 0;
		}
	} else {
		for (int i = 0; i < gridSize; ++i)
			MapRegionClass::Get_Cell_Data(i).Interior = true;
	}
	int tries = 0;
	Cell seed;
	if (origin == no_origin) {
		for (;;) {
			int x = (int)Pick_Random_UInt(0, Map.PlayRect.Width - 1);
			int y = (int)Pick_Random_UInt(0, Map.PlayRect.Height - 1);
			seed = Cell(1, Map.PlayRect.Width) + Cell(x, -x) + Cell(y, y);
			if (++tries >= 200)
				return false;
			int region = MapRegionClass::CellData::Get_Region(seed);
			if (region == 0 && Map[seed].Is_Tile_Clear() &&
				RMGCellData[seed.Y * MapCellStride + seed.X].Interior) {
				if (tries < 200)
					break;
				return false;
			}
		}
	} else
		seed = origin;
	int processed = 0;
	int maximum = 76;
	if (spreadLimit >= 76)
		maximum = spreadLimit;
	double mean = spreadLimit / 3;
	int spreadCount =
		(int)Sample_Truncated_Normal(mean, (double)(spreadLimit / 6), 75.0, (double)maximum);
	heap->Clear();
	int used = 1;
	nodes[0].Element = seed;
	nodes[0].Score = 0.0f;
	MapRegionClass::CellData::Set_Spread(seed, WorkingRegionID);
	heap->Insert(nodes[0]);
	CellNode * node = heap->Extract_Min();
	while (processed < spreadCount) {
		{
			if (node == NULL || !success)
				break;
			MapRegionClass::CellData::Set_Region(node->Element, WorkingRegionID);
			CellClass * current = &Map[node->Element];
			current->ITType = IsometricTileTypeClass::WaterSet;
			current->SubTile = 0;
			FacingType facing = FACING_FIRST;
			CellNode * next = nodes + used;
			for (; facing < FACING_COUNT; facing = FacingType(facing + FACING_90)) {
				Cell adjacent = Adjacent_Cell(node->Element, facing);
				if (My_In_Radar(adjacent)) {
					unsigned index = adjacent.Y * MapCellStride + adjacent.X;
					MapRegionClass::CellData & data = RMGCellData[index];
					if (data.RegionID == 0 && data.SpreadID != WorkingRegionID &&
						Map[adjacent].Is_Tile_Clear() && data.Interior) {
						next->Element = adjacent;
						next->Score = Get_Spread_Score(seed, adjacent, processed);
						data.SpreadID = WorkingRegionID;
						++used;
						heap->Insert(*next++);
					} else if (data.RegionID != 0 && data.RegionID != WorkingRegionID)
						success = false;
				}
			}
			++processed;
			node = heap->Extract_Min();
		}
	}
	CellNode * remaining = heap->Extract_Min();
	while (remaining) {
		if (!success)
			break;
		CellClass * current = &Map[remaining->Element];
		unsigned index = remaining->Element.Y * MapCellStride + remaining->Element.X;
		MapRegionClass::CellData & data = RMGCellData[index];
		if (data.RegionID == 0 && current->Is_Tile_Clear() && data.Interior) {
			current->ITType = IsometricTileTypeClass::WaterSet;
			current->SubTile = 0;
			data.RegionID = WorkingRegionID;
		} else
			success = false;
		remaining = heap->Extract_Min();
		++processed;
	}
	if (success) {
		if (processed <= 75 || processed <= spreadCount / 4)
			success = false;
		else {
			success = true;
			if (origin == no_origin)
				success = Map.Build_All_Shores(WorkingRegionID, false);
		}
	}
	if (success && origin == no_origin) {
		success = Grow_Region(WorkingRegionID, 1, Rect(0, 0, MAP_CELL_W, MAP_CELL_H), 0, 0);
		if (success) {
			int region = WorkingRegionID;
			Map.Reset_Iterator();
			for (CellClass * cell = Map.Iterate(); cell; cell = Map.Iterate()) {
				int index = MapRegionClass::CellData::Get_Region(cell->CellID);
				if (index == region && (cell->ITType == ISOTILE_CLEAR || cell->ITType == ISOTILE_NONE))
					cell->ITType = IsometricTileTypeClass::GreenTile;
			}
			success = true;
		}
	}
	delete heap;
	delete[] nodes;
	if (success) {
		SeededWaterAmount = SeededWaterAmount + processed;
		return true;
	}
	Clear_Region_Cells(WorkingRegionID, 0, -1, ISOTILE_CLEAR);
	return false;
}

// FUNCTION: GAMEMD 0x0059D440
int MapGeneratorClass::Get_Target_Water_Amount(void)
{
	if (SeedData.WaterAmount == 0) {
		return(0);
	}
	return(0.008 * SeedData.WaterAmount * LocalWidth * LocalHeight + 100.0);
}

extern int const DAT_007ED758[] = {10, 1, 2};

// FUNCTION: GAMEMD 0x0059D480
double MapGeneratorClass::Get_Spread_Score(const Cell & cell1, const Cell & cell2, int spread_step) const
{
	static const float scale = 0.5;
	static const float _random_range = 10.0f;
	static const float _step_weight = 0.02f;

	int x = cell1.X - cell2.X;
	int y = cell1.Y - cell2.Y;
	float dist = fastmath::sqrt(x * x + y * y);

	return (_random_range * Random_Fraction() + dist * scale - spread_step * _step_weight);
}

extern int const DAT_007ED770 = 1;

extern int const RMGRiverSeedThreshold = 40;
extern double const RMGRiverRaiseChance = 0.7;

// FUNCTION: GAMEMD 0x0059D510
bool MapGeneratorClass::Seed_River(const Cell & cell, double start_angle, bool is_branch)
{
	bool orig_subcall = is_branch;
	bool success = true;
	int waterfall_count = 0;

	Cell seed_cell;
	double angle;

	if (cell == Cell(0, 0)) {
		Cell corner(1, Map.PlayRect.Width);
		Cell far_corner = corner + Cell(Map.PlayRect.Width, -Map.PlayRect.Width) + Cell(Map.PlayRect.Height, Map.PlayRect.Height) + Cell(-2, 0);

		int dir4 = (int)Pick_Random_UInt(0, 3);
		int x = (int)Pick_Random_UInt(0, Map.PlayRect.Width - 1);
		int y = (int)Pick_Random_UInt(0, Map.PlayRect.Height - 1);

		Cell candidates[4];
		candidates[0] = corner + Cell(x, -x);
		candidates[1] = far_corner - Cell(y, y);
		candidates[2] = far_corner - Cell(x, -x);
		candidates[3] = corner + Cell(y, y);

		double base_angle = DEG_TO_RAD(315) - (double)dir4 * M_PI_2;

		seed_cell = candidates[dir4];
		angle = Sample_Truncated_Normal(base_angle, DEG_TO_RAD(30), base_angle - M_PI_4, base_angle + M_PI_4);
	} else {
		seed_cell = cell;
		angle = start_angle;
	}

	if (!My_In_Radar(seed_cell)) {
		return(false);
	}

	int seeded_count = 0;

	double width_d = (double)SeedData.WaterAmount * 0.07;
	if (1.0 > width_d) {
		width_d = 1.0;
	}
	int width_top = (int)width_d;
	double width_pick = (double)Pick_Random_UInt(1, width_top);
	double width = width_pick;
	int half = (int)width_pick / 2;
	double width_hi = (double)half + width_pick;
	double width_lo = width_pick - (double)half;

	int length = (int)Pick_Random_UInt(35, 125);

	double cur_x = (double)seed_cell.X + 0.5;
	double cur_y = (double)seed_cell.Y + 0.5;
	double cur_angle = angle;
	double angle_hi = angle + M_PI_2;
	double angle_lo = angle - M_PI_2;

	double stop_roll = 1.0;
	while (My_In_Radar(Cell((int)cur_x, (int)cur_y)) && success) {

		double step_y = fastmath::cos(cur_angle);
		double step_x = fastmath::sin(cur_angle);

		int span = (int)(width + 0.5);
		bool x_run = true;
		bool y_run = true;

		double offset_x = (double)(span - 1) * step_x * 0.5;
		double px = cur_x - offset_x;
		double offset_y = (double)(span - 1) * step_y * 0.5;
		double py = cur_y - offset_y;

		for (int i = 0; i < span; i++) {
			if (My_In_Radar(Cell((int)px, (int)py))) {
				Cell pcell = Cell((int)px, (int)py);
				if (Get_Cell_Data_Region(pcell) == 0
						&& Map[pcell].Is_Tile_Clear()
						|| Get_Cell_Data_Region(pcell) == WorkingRegionID) {

					Set_Cell_Data_Region(pcell, WorkingRegionID);
					CellClass * cellptr = &Map[Cell((int)px, (int)py)];
					cellptr->ITType = IsometricTileTypeClass::WaterSet;
					cellptr->SubTile = 0;
				} else {
					success = false;
				}
			}

			if ((int)px != (int)(px + step_x)) {
				x_run = false;
			}
			if ((int)py != (int)(py + step_y)) {
				y_run = false;
			}

			px += step_x;
			py += step_y;
		}

		if (fabs(step_y) > fabs(step_x)) {
			y_run = false;
		} else {
			x_run = false;
		}

		if (!is_branch && (x_run || y_run) && waterfall_count < 1
				&& (double)abs((int)(cur_angle - angle)) < M_PI_4) {

			if (PlaceWaterfall) {
				if (seeded_count > length) {
					int type;
					if (x_run) {
						type = (step_y > 0.0) ? 2 : 6;
					} else {
						type = (step_x > 0.0) ? 0 : 4;
					}

					bool placed = false;
					Cell from((int)(px - step_x), (int)(py - step_y));
					Cell to((int)(cur_x - offset_x), (int)(cur_y - offset_y));
					Place_Waterfall(WorkingRegionID, to, from, type, placed, cur_x, cur_y);
					if (placed) {
						WorkingRegionID++;
						waterfall_count++;
					}
				}
			}
		}

		cur_x += step_y;
		cur_y -= step_x;

		if (Random_Fraction() < 0.01) {
			if (success) {
				if (!is_branch && waterfall_count == 0) {
					is_branch = true;
					double branch_base = cur_angle + M_PI_2;
					success = Seed_River(Cell((int)px, (int)py), Sample_Truncated_Normal(branch_base, DEG_TO_RAD(30),
							cur_angle + DEG_TO_RAD(30), cur_angle + DEG_TO_RAD(150)), true);
				}
			}
		}

		if (seeded_count > 5) {
			double delta_angle = Sample_Truncated_Normal(0.0, DEG_TO_RAD(18),
					angle_lo - cur_angle, angle_hi - cur_angle);
			cur_angle += delta_angle;
		}

		if (half > 0) {
			double hi = width_hi - width;
			double lo = width_lo - width;
			double delta_width = Sample_Truncated_Normal(0.0, 0.5, lo, hi);
			width += delta_width;
		}

		stop_roll = Random_Fraction();
		seeded_count++;
		if (stop_roll < 0.005) {
			break;
		}
	}

	if (seeded_count < RMGRiverSeedThreshold) {
		success = false;
	}

	if (stop_roll < 0.005) {
		if (My_In_Radar(Cell((int)cur_x, (int)cur_y)) && success) {
			if (!Seed_Lake(Cell((int)cur_x, (int)cur_y))) {
				success = false;
			}
		}
	}

	if (!orig_subcall && success) {
		success = Map.Build_All_Shores(WorkingRegionID, false);
		if (success) {
			success = Grow_Region(WorkingRegionID, 1, Rect(0, 0, MAP_CELL_W, MAP_CELL_H), 0, 0);
			Green_Region_Tiles(WorkingRegionID);
		}
	}

	bool raised = false;

	if (waterfall_count == 0 && success && CellHeight == 4 && !orig_subcall) {

		if (Random_Fraction() < RMGRiverRaiseChance) {

			Rect bounds(0, 0, MAP_CELL_W, MAP_CELL_H);
			if (Grow_Water_Region(WorkingRegionID, 0.01f, bounds, seed_cell, true)) {
				success = Grow_Region(WorkingRegionID, 6, Rect(0, 0, MAP_CELL_W, MAP_CELL_H), 0, 0);
				if (success) {
					int region_id = WorkingRegionID;
					Map.Reset_Iterator();
					CellClass * cptr = Map.Iterate();
					while (cptr != NULL) {
						Cell c = cptr->CellID;
						int rid = Get_Cell_Data_Region(c);
						if (rid != region_id) {
							cptr->Height += 4;
						}
						cptr = Map.Iterate();
					}
					raised = true;
				}
			} else {
				success = false;
			}
		}
	}

	if (!orig_subcall && success && waterfall_count == 0) {
		if (!raised) {
			success = Grow_Region(WorkingRegionID, 2, Rect(0, 0, MAP_CELL_W, MAP_CELL_H), 0, 0);
		}
	} else if (waterfall_count > 0) {
		if (success) {
			success = Grow_Region(WorkingRegionID, 2, Rect(0, 0, MAP_CELL_W, MAP_CELL_H), 1, CellHeight);
		}
	}

	if (success) {
		if (raised) {
			CellHeight += 4;
		}
		SeededWaterAmount += seeded_count;
		return(true);
	}

	Clear_Region_Cells(WorkingRegionID, 0, -1, ISOTILE_CLEAR);

	if (waterfall_count > 0) {
		Clear_Region_Cells(WorkingRegionID - 1, 0, -1, ISOTILE_CLEAR);
	}

	return(false);
}

// FUNCTION: GAMEMD 0x0059E640
void MapGeneratorClass::Set_Height_Of_ID(int id, char cell_height)
{
	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr != NULL) {
		if (MapRegionClass::CellData::Get_Region(cptr->Fetch_CellID()) == id) {
			cptr->Height = cell_height;
		}
		cptr = Map.Iterate();
	}
}

// FUNCTION: GAMEMD 0x0059E6C0
void MapGeneratorClass::Increase_Height_Of_ID(int id, char cell_height)
{
	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr != NULL) {
		if (MapRegionClass::CellData::Get_Region(cptr->Fetch_CellID()) == id) {
			cptr->Height += cell_height;
		}
		cptr = Map.Iterate();
	}
}

extern int const RMGWaterfallPreparationDepth = 12;
extern int const RMGWaterfallSeedDepth = 4;
extern int const RMGWaterfallPatchDepth = 8;

// FUNCTION: GAMEMD 0x0059E740
bool MapGeneratorClass::Place_Waterfall(int region_id, Cell const & cell1, Cell const & cell2, int direction, bool & placed, double & head_x, double & head_y)
{
	placed = false;

	Rect pre(0, 0, 0, 0);
	Rect seed(0, 0, 0, 0);
	Rect patch(0, 0, 0, 0);
	Rect bounds_rect(0, 0, 0, 0);
	Cell center;

	switch (direction) {
		case FACING_N: {
			pre = Rect(cell1.X - 2, cell1.Y - RMGWaterfallPreparationDepth, cell2.X - cell1.X + 5, RMGWaterfallPreparationDepth);
			seed = Rect(cell1.X, cell1.Y - RMGWaterfallSeedDepth, cell2.X - cell1.X + 1, RMGWaterfallSeedDepth);
			patch = Rect(cell1.X, cell1.Y - RMGWaterfallPreparationDepth, cell2.X - cell1.X + 1, RMGWaterfallPatchDepth);

			bounds_rect = Rect(0, seed.Y, MAP_CELL_W, MAP_CELL_H - seed.Y);
			center = Cell(seed.X, seed.Y);
			break;
		}
		case FACING_S: {
			pre = Rect(cell2.X - 2, cell2.Y + 1, cell1.X - cell2.X + 5, RMGWaterfallPreparationDepth);
			seed = Rect(cell2.X, cell2.Y + 1, cell1.X - cell2.X + 1, RMGWaterfallSeedDepth);
			patch = Rect(cell2.X, cell2.Y + 1 + RMGWaterfallSeedDepth, cell1.X - cell2.X + 1, RMGWaterfallPatchDepth);

			bounds_rect = Rect(0, 0, MAP_CELL_W, patch.Y - 1);
			center = Cell(seed.X, seed.Y);
			break;
		}
		case FACING_E: {
			pre = Rect(cell1.X + 1, cell1.Y - 2, RMGWaterfallPreparationDepth, cell2.Y - cell1.Y + 5);
			seed = Rect(cell1.X + 1, cell1.Y, RMGWaterfallSeedDepth, cell2.Y - cell1.Y + 1);
			patch = Rect(cell1.X + 1 + RMGWaterfallSeedDepth, cell1.Y, RMGWaterfallPatchDepth, cell2.Y - cell1.Y + 1);

			bounds_rect = Rect(0, 0, patch.X - 1, MAP_CELL_H);
			center = Cell(patch.X, patch.Y);
			break;
		}
		case FACING_W: {
			pre = Rect(cell2.X - RMGWaterfallPreparationDepth, cell2.Y - 2, RMGWaterfallPreparationDepth, cell1.Y - cell2.Y + 5);
			seed = Rect(cell2.X - RMGWaterfallSeedDepth, cell2.Y, RMGWaterfallSeedDepth, cell1.Y - cell2.Y + 1);
			patch = Rect(cell2.X - RMGWaterfallPreparationDepth, cell2.Y, RMGWaterfallPatchDepth, cell1.Y - cell2.Y + 1);

			bounds_rect = Rect(seed.X, 0, MAP_CELL_W - seed.X, MAP_CELL_H);
			center = Cell(seed.X, seed.Y);
			break;
		}
		default:
			break;
	}

	int yy;
	int xx;

	for (yy = pre.Y; yy < pre.Y + pre.Height; yy++) {
		for (xx = pre.X; xx < pre.X + pre.Width; xx++) {
			if (My_In_Radar(Cell(xx, yy))) {
				if (MapRegionClass::CellData::Get_Region(Cell(xx, yy)) != 0) {
					return(true);
				}

				if (!Map[Cell(xx, yy)].Is_Tile_Clear()) {
					return(true);
				}
			}
		}
	}

	for (yy = seed.Y; yy < seed.Y + seed.Height; yy++) {
		for (xx = seed.X; xx < seed.X + seed.Width; xx++) {
			if (My_In_Radar(Cell(xx, yy))) {
				int tile_index = Pick_Random_UInt(0, 5);
				Map[Cell(xx, yy)].ITType = (IsometricTileType)(tile_index + IsometricTileTypeClass::WaterSet);

				int subtile = Pick_Random_UInt(0, 3);
				Map[Cell(xx, yy)].SubTile = subtile;

				Set_Cell_Data_Region(Cell(xx, yy), region_id);
			}
		}
	}

	bool success = Grow_Water_Region(WorkingRegionID, 0.003f, bounds_rect, center, false);
	if (success) {
		success = Map.Build_All_Shores(WorkingRegionID, false);
		if (success) {
			success = Grow_Region(WorkingRegionID, 2, bounds_rect, 0, 0);
			if (success) {
				int region = WorkingRegionID;
				Map.Reset_Iterator();
				CellClass * cptr = Map.Iterate();
				while (cptr != NULL) {
					Cell c = cptr->CellID;
					int other_region = MapRegionClass::CellData::Get_Region(c);
					if (other_region == region) {
						cptr->Height += 4;
					}
					cptr = Map.Iterate();
				}

				for (yy = patch.Y; yy < patch.Y + patch.Height; yy++) {
					for (xx = patch.X; xx < patch.X + patch.Width; xx++) {
						if (My_In_Radar(Cell(xx, yy))) {
							int tile_index = Pick_Random_UInt(0, 5);
							Map[Cell(xx, yy)].ITType = (IsometricTileType)(tile_index + IsometricTileTypeClass::WaterSet);

							int subtile = Pick_Random_UInt(0, 3);
							Map[Cell(xx, yy)].SubTile = subtile;

							Set_Cell_Data_Region(Cell(xx, yy), region_id);
						}
					}
				}

				bool place_ok = true;

				switch (direction) {
					case FACING_E: {
						Cell base(patch.X, patch.Y + patch.Height);
						int height = Map[base + Cell(2, 0)].Height;

						Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallEast];
						Map.Set_Cursor_Pos(base);
						Map.Pick_Random_Tile_Variant(ISOTILE_CLEAR, ISOTILE_NONE + 1, height, WorkingRegionID, place_ok, false);

						Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallEast + WATERFALL_EAST_COUNT - 1];
						Map.Set_Cursor_Pos(base - Cell(0, patch.Height + 2));
						Map.Pick_Random_Tile_Variant(ISOTILE_CLEAR, ISOTILE_NONE + 1, height, WorkingRegionID, place_ok, false);

						Cell top = base + Cell(0, 2);
						Cell bottom = base - Cell(0, patch.Height + 3);

						if (My_In_Radar(top)) {
							Map[top].ITType = ISOTILE_NONE;
							Map[top].Height += 4;
							Map[top].SubTile = 0;
							Set_Cell_Data_Region(top, WorkingRegionID);
						}

						if (My_In_Radar(bottom)) {
							Map[bottom].ITType = ISOTILE_NONE;
							Map[bottom].Height += 4;
							Map[bottom].SubTile = 0;
							Set_Cell_Data_Region(bottom, WorkingRegionID);
						}

						int seg = 0;
						if (seg < patch.Height) {
							int remaining = patch.Height;
							do {
								if (remaining % 2) {
									Map.Set_Cursor_Pos(base - Cell(0, seg + 1));
									Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallEast + 1];
									seg++;
									remaining--;
								} else {
									Map.Set_Cursor_Pos(base - Cell(0, seg + 2));
									Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallEast + 2];
									seg += 2;
									remaining -= 2;
								}
								Map.Pick_Random_Tile_Variant(ISOTILE_CLEAR, ISOTILE_NONE + 1, height, WorkingRegionID, place_ok, false);
							} while (seg < patch.Height);
						}
						break;
					}

					case FACING_W: {
						Cell base(seed.X - 2, patch.Y + patch.Height);
						int height = Map[base - Cell(2, 0)].Height;

						Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallWest];
						Map.Set_Cursor_Pos(base);
						Map.Pick_Random_Tile_Variant(ISOTILE_CLEAR, ISOTILE_NONE + 1, height, WorkingRegionID, place_ok, false);

						Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallWest + WATERFALL_WEST_COUNT - 1];
						Map.Set_Cursor_Pos(base - Cell(0, patch.Height + 2));
						Map.Pick_Random_Tile_Variant(ISOTILE_CLEAR, ISOTILE_NONE + 1, height, WorkingRegionID, place_ok, false);

						Map[base - Cell(0, 1)].ITType = ISOTILE_NONE;
						Map[base + Cell(0, patch.Width + 2)].ITType = ISOTILE_NONE;

						for (int i = 0; i < patch.Height + 2; i++) {
							Map[base - Cell(0, i)].Height -= 4;
						}

						Cell top = base + Cell(1, 2);
						Cell bottom = base - Cell(-1, patch.Height + 3);

						if (My_In_Radar(top)) {
							Map[top].ITType = ISOTILE_NONE;
							Map[top].Height += 4;
							Map[top].SubTile = 0;
							Set_Cell_Data_Region(top, WorkingRegionID);
						}

						if (My_In_Radar(bottom)) {
							Map[bottom].ITType = ISOTILE_NONE;
							Map[bottom].Height += 4;
							Map[bottom].SubTile = 0;
							Set_Cell_Data_Region(bottom, WorkingRegionID);
						}

						int seg = 0;
						if (seg < patch.Height) {
							int remaining = patch.Height;
							do {
								if (remaining % 2) {
									Map.Set_Cursor_Pos(base - Cell(-1, seg + 1));
									Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallWest + 1];
									seg++;
									remaining--;
								} else {
									Map.Set_Cursor_Pos(base - Cell(-1, seg + 2));
									Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallWest + 2];
									seg += 2;
									remaining -= 2;
								}
								Map.Pick_Random_Tile_Variant(ISOTILE_CLEAR, ISOTILE_NONE + 1, height, WorkingRegionID, place_ok, false);
							} while (seg < patch.Height);
						}
						break;
					}

					case FACING_S: {
						Cell base(patch.X - 2, patch.Y);
						int height = Map[base + Cell(0, 2)].Height;

						Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallSouth];
						Map.Set_Cursor_Pos(base);
						Map.Pick_Random_Tile_Variant(ISOTILE_CLEAR, ISOTILE_NONE + 1, height, WorkingRegionID, place_ok, false);

						Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallSouth + WATERFALL_SOUTH_COUNT - 1];
						Map.Set_Cursor_Pos(base + Cell(patch.Width + 2, 0));
						Map.Pick_Random_Tile_Variant(ISOTILE_CLEAR, ISOTILE_NONE + 1, height, WorkingRegionID, place_ok, false);

						Cell left = base + Cell(-1, 0);
						Cell right = base + Cell(patch.Width + 4, 0);

						if (My_In_Radar(left)) {
							Map[left].ITType = ISOTILE_NONE;
							Map[left].Height += 4;
							Map[left].SubTile = 0;
							Set_Cell_Data_Region(left, WorkingRegionID);
						}

						if (My_In_Radar(right)) {
							Map[right].ITType = ISOTILE_NONE;
							Map[right].Height += 4;
							Map[right].SubTile = 0;
							Set_Cell_Data_Region(right, WorkingRegionID);
						}

						int seg = 0;
						if (seg < patch.Width) {
							int remaining = patch.Width;
							do {
								if (remaining % 2) {
									Map.Set_Cursor_Pos(base + Cell(seg + 2, 0));
									Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallSouth + 1];
									seg++;
									remaining--;
								} else {
									Map.Set_Cursor_Pos(base + Cell(seg + 2, 0));
									Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallSouth + 2];
									seg += 2;
									remaining -= 2;
								}
								Map.Pick_Random_Tile_Variant(ISOTILE_CLEAR, ISOTILE_NONE + 1, height, WorkingRegionID, place_ok, false);
							} while (seg < patch.Width);
						}
						break;
					}

					case FACING_N: {
						Cell base(seed.X - 2, seed.Y - 2);
						int height = Map[base - Cell(0, 2)].Height;

						Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallNorth];
						Map.Set_Cursor_Pos(base);
						Map.Pick_Random_Tile_Variant(ISOTILE_CLEAR, ISOTILE_NONE + 1, height, WorkingRegionID, place_ok, false);

						Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallNorth + WATERFALL_NORTH_COUNT - 1];
						Map.Set_Cursor_Pos(base + Cell(patch.Width + 2, 0));
						Map.Pick_Random_Tile_Variant(ISOTILE_CLEAR, ISOTILE_NONE + 1, height, WorkingRegionID, place_ok, false);

						Map[base + Cell(1, 0)].ITType = ISOTILE_NONE;
						Map[base + Cell(patch.Width + 2, 0)].ITType = ISOTILE_NONE;

						for (int i = 0; i < patch.Width + 2; i++) {
							Map[base + Cell(i + 1, 0)].Height -= 4;
						}

						Cell left = base + Cell(-1, 1);
						Cell right = base + Cell(patch.Width + 4, 1);

						if (My_In_Radar(left)) {
							Map[left].ITType = ISOTILE_NONE;
							Map[left].Height += 4;
							Map[left].SubTile = 0;
							Set_Cell_Data_Region(left, WorkingRegionID);
						}

						if (My_In_Radar(right)) {
							Map[right].ITType = ISOTILE_NONE;
							Map[right].Height += 4;
							Map[right].SubTile = 0;
							Set_Cell_Data_Region(right, WorkingRegionID);
						}

						int seg = 0;
						if (seg < patch.Width) {
							int remaining = patch.Width;
							do {
								if (remaining % 2) {
									Map.Set_Cursor_Pos(base + Cell(seg + 2, 1));
									Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallNorth + 1];
									seg++;
									remaining--;
								} else {
									Map.Set_Cursor_Pos(base + Cell(seg + 2, 1));
									Map.PendingObject = IsometricTileTypes[IsometricTileTypeClass::WaterfallNorth + 2];
									seg += 2;
									remaining -= 2;
								}
								Map.Pick_Random_Tile_Variant(ISOTILE_CLEAR, ISOTILE_NONE + 1, height, WorkingRegionID, place_ok, false);
							} while (seg < patch.Width);
						}
						break;
					}

					default:
						break;
				}
			}
		}
	}

	int x_offsets[4] = { 0, 12, 0, -12 };
	int y_offsets[4] = { -12, 0, 12, 0 };

	if (success) {
		head_x += (double)x_offsets[direction / 2];
		head_y += (double)y_offsets[direction / 2];
	}

	placed = success;
	return(success);
}

// FUNCTION: GAMEMD 0x005A0090
void MapGeneratorClass::Set_Cell_Data_Region(Cell const &cell, int region_id)
{
	MapRegionClass::CellData::Set_Region(cell, region_id);
}

// FUNCTION: GAMEMD 0x005A00C0
int MapGeneratorClass::Get_Cell_Data_Region(Cell const &cell)
{
	return(MapRegionClass::CellData::Get_Region(cell));
}

// FUNCTION: GAMEMD 0x005A0100
void MapGeneratorClass::Set_Cell_Data_Spread(Cell const &cell, int patch_id)
{
	MapRegionClass::CellData::Set_Spread(cell, patch_id);
}

// FUNCTION: GAMEMD 0x005A0130
int MapGeneratorClass::Get_Cell_Data_Spread(Cell const &cell)
{
	return(MapRegionClass::CellData::Get_Spread(cell));
}

// FUNCTION: GAMEMD 0x005A0160
bool MapGeneratorClass::Grow_Region(int id, int rings, Rect rect, char set_height, int height)
{
	DynamicVectorClass<Cell> * cells = Build_Region_Border_Cell_List(id);

	DynamicVectorClass<Cell> * ncells;
	for (int i = 0; i < rings; i++) {
		ncells = new DynamicVectorClass<Cell>;
		ncells->Set_Growth_Step(3 * cells->Count());

		for (int j = 0; j < cells->Count(); j++) {
			for (int dir = 0; dir < FACING_COUNT; dir++) {
				Cell ncell = Adjacent_Cell((*cells)[j], (FacingType)dir);
				if (My_In_Radar(ncell) && rect.Is_Point_Within(Point2D(ncell.X, ncell.Y))) {
					MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(ncell);
					int rid = data.RegionID;
					bool reclaim = set_height && rid == id - 1;
					CellClass * cptr = &Map[ncell];
					if ((rid == 0 || reclaim) && (cptr->Is_Tile_Clear() || (reclaim && cptr->Is_Tile_With_Water()))) {
						ncells->Add(ncell);
						data.RegionID = id;
						if (set_height && cptr->Is_Tile_Clear()) {
							Map[ncell].Height = height;
						}
					} else if (rid != id) {
						delete cells;
						delete ncells;
						return(false);
					}
				}
			}
		}

		delete cells;
		cells = ncells;
	}

	delete cells;
	return(true);
}

// FUNCTION: GAMEMD 0x005A0410
bool MapGeneratorClass::Clear_Region_Border(int id, int rings, int new_id)
{
	int i;
	int j;

	DynamicVectorClass<Cell> * cells = Build_Region_Border_Cell_List(id);

	if (rings > 1) {
		Map.Reset_Iterator();
		CellClass *cptr = Map.Iterate();
		while (cptr != NULL) {
			MapRegionClass::Get_Cell_Data(cptr->Fetch_CellID()).SpreadID = 0;
			cptr = Map.Iterate();
		}
	}

	for (i = 0; i < rings; i++) {

		for (j = cells->Count() - 1; j >= 0; j--) {
			Cell c = (*cells)[j];
			MapRegionClass::CellData::Set_Region(c, new_id);
			CellClass *cptr = &Map[c];
			cptr->ITType = ISOTILE_CLEAR;
			cptr->SubTile = 0;
			cptr->Height = CellHeight;
		}

		if (i < rings - 1) {
			DynamicVectorClass<Cell> * ncells = new DynamicVectorClass<Cell>;
			ncells->Set_Growth_Step(cells->Count());

			for (j = cells->Count() - 1; j >= 0; j--) {
				Cell c = (*cells)[j];
				for (int dir = 0; dir < FACING_COUNT; dir++) {
					Cell ncell = Adjacent_Cell(c, (FacingType)dir);
					if (My_In_Radar(ncell)) {
						MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(ncell);
						if (data.RegionID == id && data.SpreadID != i + 1) {
							ncells->Add(ncell);
							data.SpreadID = i + 1;
						}
					}
				}
			}

			delete cells;
			cells = ncells;
		}
	}

	delete cells;

	if (rings > 1) {
		Map.Reset_Iterator();
		CellClass *cptr = Map.Iterate();
		while (cptr != NULL) {
			MapRegionClass::Get_Cell_Data(cptr->Fetch_CellID()).SpreadID = 0;
			cptr = Map.Iterate();
		}
	}

	return(true);
}

// FUNCTION: GAMEMD 0x005A0700
DynamicVectorClass<Cell> *MapGeneratorClass::Build_Region_Border_Cell_List(int id)
{
	DynamicVectorClass<Cell> *cells = new DynamicVectorClass<Cell>;
	cells->Set_Growth_Step(LocalWidth * LocalHeight);

	int grid_size = MapCellStride * MapCellStride;
	for (int i = 0; i < grid_size; i++) {
		Cell cell = RMGCellData[i].CellID;
		if (cell != Cell(0, 0) && MapRegionClass::CellData::Get_Region(cell) == id) {
			bool add = false;
			for (FacingType facing = FACING_FIRST; facing < FACING_COUNT; facing++) {
				Cell ncell = Adjacent_Cell(cell, facing);
				if (My_In_Radar(ncell)) {
					if (MapRegionClass::CellData::Get_Region(ncell) != id) {
						add = true;
						break;
					}
				}
			}

			if (add) {
				cells->Add(cell);
			}
		}
	}

	return(cells);
}

// FUNCTION: GAMEMD 0x005A08D0
bool MapGeneratorClass::Grow_Water_Region(int region_id, float spread_scale, Rect const & bounds, Cell const & origin, bool claim_frontier)
{
	CellNode * nodes = new CellNode[max(2 * LocalHeight * LocalWidth, 100)];
	PriorityQueueClass<CellNode> * queue = new PriorityQueueClass<CellNode>(max(2 * LocalHeight * LocalWidth, 100));

	int marker_index = 0;
	bool result_flag = true;

	double angle = 0.0;
	if (bounds.X != 0) {
		angle = 0.0;
	} else if (bounds.Width != MAP_CELL_W) {
		angle = M_PI;
	}
	if (bounds.Y != 0) {
		angle = 3 * M_PI_2;
	} else if (bounds.Height != MAP_CELL_H) {
		angle = M_PI_2;
	}

	Clear_Cell_Data_Spreads();

	DynamicVectorClass<Cell> * seed_cells = Build_Region_Border_Cell_List(region_id);
	int seed_count = seed_cells->Count();

	for (int seed_index = 0; seed_index < seed_count; seed_index++) {
		Cell seed = (*seed_cells)[seed_index];
		if (bounds.Is_Point_Within(Point2D(seed.X, seed.Y))) {

			nodes[marker_index].Element = seed;
			nodes[marker_index].Score = Get_Angle_Score(origin, seed, angle);
			queue->Insert(nodes[marker_index++]);
		}
	}

	delete seed_cells;

	double scale = log((double)seed_count);
	scale = max(1.0, scale);

	int spread_count = (int)(1.0f / ((float)(1.0 / scale) * spread_scale) * 0.5f);
	spread_count += Pick_Random_UInt(0, spread_count / 2);

	CellNode * node = queue->Extract_Min();

	int spread_step = 0;
	while (spread_step < spread_count && result_flag && node != NULL) {

		MapRegionClass::CellData & ndata = MapRegionClass::Get_Cell_Data(node->Element);
		if (!ndata.RegionID) {
			if (Map[node->Element].Is_Tile_Clear()) {
				ndata.CanExpand = true;
				ndata.RegionID = region_id;
			}
		}

		for (FacingType dir = FACING_FIRST; dir < FACING_COUNT; dir = FacingType(dir + FACING_90)) {
			Cell newcell = Adjacent_Cell(node->Element, dir);
			if (My_In_Radar(newcell)) {
				if (MapRegionClass::CellData::Get_Region(newcell) == 0 &&
					MapRegionClass::Get_Cell_Data(newcell).SpreadID != region_id &&
					newcell.X >= bounds.X && newcell.X < bounds.X + bounds.Width && newcell.Y >= bounds.Y && newcell.Y < bounds.Y + bounds.Height &&
					Map[newcell].Is_Tile_Clear()) {
					nodes[marker_index].Element = newcell;
					nodes[marker_index].Score = Get_Angle_Score(origin, newcell, angle);
					Set_Cell_Data_Spread(newcell, region_id);
					queue->Insert(nodes[marker_index++]);
				} else {
					if (MapRegionClass::CellData::Get_Region(newcell) != 0 && MapRegionClass::CellData::Get_Region(newcell) != region_id) {
						result_flag = false;
					}
				}
			}
		}

		spread_step++;
		angle += Sample_Normal(0, M_PI_4);
		node = queue->Extract_Min();
	}

	if (claim_frontier) {
		for (CellNode * remaining = queue->Extract_Min(); remaining != NULL && result_flag; remaining = queue->Extract_Min()) {

			if (MapRegionClass::CellData::Get_Region(remaining->Element) == 0) {
				MapRegionClass::Get_Cell_Data(remaining->Element).RegionID = region_id;
			} else if (MapRegionClass::CellData::Get_Region(remaining->Element) != region_id) {
				result_flag = false;
			}

		}
	}

	delete[] nodes;
	delete queue;

	return(result_flag);
}


// FUNCTION: GAMEMD 0x005A1190
double MapGeneratorClass::Get_Angle_Score(const Cell & cell1, const Cell & cell2, double ref_angle)
{
	static const double _random_weight = 2.0;
	static const double _angle_weight = 1.5;

	int dx = cell2.X - cell1.X;
	int dy = cell2.Y - cell1.Y;

	double angle = (dx != 0) ? fastmath::atan(-((double)dy / (double)dx)) : M_PI_2;
	if (dx < 0) {
		angle += M_PI;
	}

	const double full_turn = M_PI * 2;
	double difference = angle - ref_angle;
	double angle_diff = fabs(difference);
	while (angle_diff >= full_turn) {
		angle_diff -= full_turn;
	}
	if (angle_diff > M_PI) {
		angle_diff = full_turn - angle_diff;
	}

	double score = Random_Fraction();
	return(score * _random_weight + _angle_weight * angle_diff);
}

// FUNCTION: GAMEMD 0x005A1270
void MapGeneratorClass::Clear_Cell_Data_Spreads(void)
{
	Map.Reset_Iterator();
	CellClass *cptr = Map.Iterate();
	while (cptr != NULL) {
		Set_Cell_Data_Spread(cptr->Fetch_CellID(), 0);
		cptr = Map.Iterate();
	}
}

// FUNCTION: GAMEMD 0x005A12D0
void MapGeneratorClass::Increase_Height_Except_ID(int cell_height, int id)
{
	Map.Reset_Iterator();
	CellClass *cptr = Map.Iterate();
	while (cptr != NULL) {
		int rid = Get_Cell_Data_Region(cptr->Fetch_CellID());
		if (rid != id) {
			cptr->Height += cell_height;
		}
		cptr = Map.Iterate();
	}
}

// FUNCTION: GAMEMD 0x005A1350
IsometricTileType MapGeneratorClass::Pick_Alternate_Cliff(IsometricTileType type)
{
	int cliff = type - IsometricTileTypeClass::CliffSet;
	switch (cliff) {
		case 4:
			cliff = 4 + Pick_Random_UInt(1, 2);
			break;
		case 5:
			cliff = 4 + Pick_Random_UInt(0, 1) * 2;
			break;
		case 6:
			cliff = 4 + Pick_Random_UInt(0, 1);
			break;
		case 8:
			cliff = 8 + Pick_Random_UInt(1, 2);
			break;
		case 9:
			cliff = 8 + Pick_Random_UInt(0, 1) * 2;
			break;
		case 10:
			cliff = 8 + Pick_Random_UInt(0, 1);
			break;
		case 11:
			cliff = 11 + Pick_Random_UInt(1, 2);
			break;
		case 12:
			cliff = 11 + Pick_Random_UInt(0, 1) * 2;
			break;
		case 13:
			cliff = 11 + Pick_Random_UInt(0, 1);
			break;
		case 14:
			cliff = 14 + Pick_Random_UInt(1, 2);
			break;
		case 15:
			cliff = 14 + Pick_Random_UInt(0, 1) * 2;
			break;
		case 16:
			cliff = 14 + Pick_Random_UInt(0, 1);
			break;
		case 22:
			cliff = 22 + Pick_Random_UInt(1, 2);
			break;
		case 23:
			cliff = 22 + Pick_Random_UInt(0, 1) * 2;
			break;
		case WM_SHOWWINDOW:
			cliff = 22 + Pick_Random_UInt(0, 1);
			break;
		case 28:
			cliff = 29;
			break;
		case 29:
			cliff = 28;
			break;
		case 34:
			cliff = 34 + Pick_Random_UInt(1, 2);
			break;
		case 35:
			cliff = 34 + Pick_Random_UInt(0, 1) * 2;
			break;
		case 36:
			cliff = 34 + Pick_Random_UInt(0, 1);
			break;
	}
	return (IsometricTileType)(IsometricTileTypeClass::CliffSet + cliff);
}

// FUNCTION: GAMEMD 0x005A17F0
void MapGeneratorClass::Fixup_Cliff_Edges(void)
{
	Map.Reset_Iterator();
	CellClass * cellptr = Map.Iterate();
	while (cellptr != NULL) {
		if (cellptr->ITType >= IsometricTileTypeClass::CliffSet &&
			cellptr->ITType < IsometricTileTypeClass::CliffSet + CLIFF_COUNT) {
			CellClass & south = cellptr->Adjacent_Cell(FACING_S);
			CellClass & east = cellptr->Adjacent_Cell(FACING_E);
			if (cellptr->ITType == south.ITType && cellptr->SubTile > south.SubTile) {
				IsometricTileType tile = Pick_Alternate_Cliff(cellptr->ITType);
				if (tile != cellptr->ITType) {
					int subtile = south.SubTile;
					IsometricTileTypeClass * type = IsometricTileTypes[cellptr->ITType];
					Cell origin = south.CellID - Cell(subtile % type->Width, subtile / type->Width);
					Place_Tile(tile, origin, MapRegionClass::CellData::Get_Region(origin), -1);
				}
			}
			if (cellptr->ITType == east.ITType && cellptr->SubTile > east.SubTile) {
				IsometricTileType tile = Pick_Alternate_Cliff(cellptr->ITType);
				if (tile != cellptr->ITType) {
					IsometricTileTypeClass * type = IsometricTileTypes[cellptr->ITType];
					int subtile = east.SubTile;
					Cell origin = east.CellID - Cell(subtile % type->Width, subtile / type->Width);
					Place_Tile(tile, origin, MapRegionClass::CellData::Get_Region(origin), -1);
				}
			}
		}
		cellptr = Map.Iterate();
	}
}

// FUNCTION: GAMEMD 0x005A19E0
void MapGeneratorClass::Fixup_Cliff_Corners(void)
{
	Map.Reset_Iterator();
	CellClass *cptr = Map.Iterate();
	while (cptr != NULL) {
		CellClass *c5 = &cptr->Adjacent_Cell(FACING_SW);
		CellClass *c1 = &cptr->Adjacent_Cell(FACING_NE);
		CellClass *c3 = &cptr->Adjacent_Cell(FACING_SE);
		CellClass *c2 = &cptr->Adjacent_Cell(FACING_E);
		CellClass *c6 = &cptr->Adjacent_Cell(FACING_W);

		int mask = Map.Get_High_Ground_Mask(cptr);
		if (mask == (MG_FACINGF_N | MG_FACINGF_NE | MG_FACINGF_E)) {
			if (Map.Get_High_Ground_Mask(c3) == (MG_FACINGF_N | MG_FACINGF_NE | MG_FACINGF_E) && c2->Is_Tile_Clear() && Pick_Random_UInt(0, 1) == 0) {
				c2->Height -= 4;
				Set_Cell_Data_Region(c2->CellID, Get_Cell_Data_Region(cptr->CellID));
			}
		} else if (mask == (MG_FACINGF_S | MG_FACINGF_SW | MG_FACINGF_W)) {
			if (Map.Get_High_Ground_Mask(c3) == (MG_FACINGF_S | MG_FACINGF_SW | MG_FACINGF_W) && c6->Is_Tile_Clear() && Pick_Random_UInt(0, 1) == 0) {
				c6->Height -= 4;
				Set_Cell_Data_Region(c6->CellID, Get_Cell_Data_Region(cptr->CellID));
			}
		} else if (mask == (MG_FACINGF_N | MG_FACINGF_W | MG_FACINGF_NW)) {
			if (Map.Get_High_Ground_Mask(c5) == (MG_FACINGF_N | MG_FACINGF_W | MG_FACINGF_NW) && Map.Get_High_Ground_Mask(c1) == (MG_FACINGF_N | MG_FACINGF_W | MG_FACINGF_NW) && cptr->Is_Tile_Clear()) {
				cptr->Height += 4;
				Set_Cell_Data_Region(cptr->CellID, Get_Cell_Data_Region(c6->CellID));
			}
		}

		cptr = Map.Iterate();
	}
}

extern double const DAT_007ED7A0 = 0.2;
extern int const RMGLargeRegionCellThreshold = 8000;

// FUNCTION: GAMEMD 0x005A1C70
void MapGeneratorClass::Init_Regions(void)
{
	int i;

	MapRegionClass::Destroy_Cell_Regions();
	MapRegionClass::Create_Water_Regions();

	for (i = 0; i < MapRegionClass::MapRegions.Count(); i++) {
		MapRegionClass *ptr = MapRegionClass::MapRegions[i];
		if (ptr->ContainsWater) {
			ptr->Grow(4 + (ptr->CellCount > RMGLargeRegionCellThreshold) + !Is_Inland_Or_Mountain_Map(SeedData.MapType));
			ptr->Claim_Expandable_Cells();
		}
	}

	MapRegionClass::Create_Land_Regions(false);
}

// FUNCTION: GAMEMD 0x005A1E10
void MapGeneratorClass::Make_Regions(void)
{
	if (SeedData.MapType == MAPTYPE_MOUNTAINOUS || SeedData.MapType == MAPTYPE_INLAND) {
		MapRegionClass::Make_Ice_Regions();
		MapRegionClass::Make_Regions();
		Fixup_Cliff_Corners();
		Map.Build_All_Cliffs(0, -1);
		Fixup_Cliff_Edges();
	}
}

// FUNCTION: GAMEMD 0x005A1E50
bool MapGeneratorClass::Region_Cell_Count_At_Least(Rect const & rect, int region_id, int, int count)
{
	Cell cell(rect.X, rect.Y);
	int actual = 0;

	for (int y = 0; y < rect.Height; y++) {
		for (int x = 0; x < rect.Width; x++) {
			if (My_In_Radar(cell + Cell(x, y))) {
				if (MapRegionClass::CellData::Get_Region(cell + Cell(x, y)) == region_id) {
					actual++;
					if (actual >= count) {
						return(true);
					}
				}
			}
		}
	}

	return(false);
}

// FUNCTION: GAMEMD 0x005A1F60
bool MapGeneratorClass::Expand_All_High_Ground(void)
{
	bool success = true;
	Map.Set_Cursor_Shape(NULL);
	Map.Reset_Iterator();
	CellClass *cptr = cptr = Map.Iterate();
	while (cptr != NULL) {
		if (!success) {
			break;
		}
		success = Map.Expand_High_Ground(cptr, -1);
		cptr = Map.Iterate();
	}
	return(success);
}

extern int const RMGStartPointSpreadLimit = 400;

// FUNCTION: GAMEMD 0x005A1FB0
bool MapGeneratorClass::Init_Start_Points(void)
{
	int player_index = 0;

	if (SeedData.NumPlayers > 0) {
		do {
			Cell seed = Scen->Get_Waypoint_Cell((WAYPOINT)player_index);

			CellNode * nodes = new CellNode[800];
			PriorityQueueClass<CellNode> * queue = new PriorityQueueClass<CellNode>(800);

			Clear_Cell_Data_Spreads();
			int spread_count = 0;
			player_index++;
			queue->Clear();

			int node_count = 1;
			nodes[0].Element = seed;
			nodes[0].Score = 0.0f;
			MapRegionClass::Get_Cell_Data(seed).SpreadID = player_index;
			queue->Insert(nodes[0]);

			CellNode * node = queue->Extract_Min();
			while (node != NULL && spread_count < RMGStartPointSpreadLimit) {
				MapRegionClass::Get_Cell_Data(node->Element).Inviolate = true;

				FacingType dir = FACING_FIRST;
				CellNode * newnode = &nodes[node_count];
				for (; dir < FACING_COUNT; dir++) {
					Cell ncell = Adjacent_Cell(node->Element, dir);
					if (My_In_Radar(ncell) && MapRegionClass::Get_Cell_Data(ncell).SpreadID == 0) {
						if (Map[ncell].Is_Tile_Clear()) {
							newnode->Element = ncell;
							int dx = ncell.X - seed.X;
							int dy = ncell.Y - seed.Y;
							newnode->Score = fastmath::sqrt((double)(dx * dx + dy * dy));
							MapRegionClass::Get_Cell_Data(ncell).SpreadID = player_index;
							node_count++;
							queue->Insert(*newnode++);
						}
					}
				}

				spread_count++;
				node = queue->Extract_Min();
			}

			delete[] nodes;
			delete queue;

		} while (player_index < SeedData.NumPlayers);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005A23A0
void MapGeneratorClass::Create_Tiberium(void)
{
	int waypoint_base = 0;
	bool use_nearest = Use_Nearest_Resource_Start(SeedData.MapType, SeedData.Resources);

	for (int r = 0; r < MapRegionClass::MapRegions.Count(); r++) {
		MapRegionClass * region = MapRegionClass::MapRegions[r];
		if (region->TiberiumLayoutCells == NULL) {
			continue;
		}

		int chosen = -1;
		if (use_nearest) {
			Cell center(0, 0);
			if (region->StartCount > 0) {
				for (int w = 0; w < region->StartCount; w++) {
					Cell waypoint = Scen->Get_Waypoint_Cell((WAYPOINT)(waypoint_base + w));
					center += waypoint;
				}
				center.X = center.X / region->StartCount;
				center.Y = center.Y / region->StartCount;
			} else {
				center = region->Cells[Pick_Random_UInt(0, region->Cells.Count() - 1)];
			}

			int best = 500000;
			for (int k = 0; k < region->TiberiumLayoutCells->Count(); k++) {
				Cell c = (*region->TiberiumLayoutCells)[k];
				int dx = c.X - center.X;
				int dy = c.Y - center.Y;
				double dist = fastmath::sqrt((double)(dy * dy + dx * dx));
				if (dist < best) {
					best = (int)dist;
					chosen = k;
				}
			}
		}

		int total = (int)((RMGMaximumTiberium - RMGMinimumTiberium) * (SeedData.Tiberium * 0.01) + RMGMinimumTiberium);
		double weight = MAX(0.5, (double)region->StartCount);
		int amount = (int)(total * weight);
		int layout_count = region->TiberiumLayoutCells->Count();
		if (layout_count == 0 || amount == 0) {
			continue;
		}

		int per_patch = amount / layout_count;
		for (int p = 0; p < region->TiberiumLayoutCells->Count(); p++) {
			int patch_amount = (int)(per_patch + Sample_Truncated_Normal(0.0, 50.0, -100.0, 100.0));
			if (patch_amount >= 0) {
				Create_Tiberium_Patch((*region->TiberiumLayoutCells)[p], patch_amount, waypoint_base + p + 1, p == chosen);
			}
		}

		DynamicVectorClass<double> mean_distances;
		Cell waypoint;
		Cell c;
		for (int s = 0; s < region->StartCount; s++) {
			double total_distance = 0.0;
			waypoint = Scen->Get_Waypoint_Cell((WAYPOINT)(waypoint_base + s));
			for (int q = 0; q < region->TiberiumLayoutCells->Count(); q++) {
				c = (*region->TiberiumLayoutCells)[q];
				total_distance += Map_Cell_Distance(c, waypoint);
			}
			mean_distances.Add(total_distance / (double)region->TiberiumLayoutCells->Count());
		}

		double min_mean_distance = 9999999.0;
		for (int m = 0; m < region->StartCount; m++) {
			if (mean_distances[m] < min_mean_distance) {
				min_mean_distance = mean_distances[m];
			}
		}

		static const double _distance_scale = 15.0;

		bool flag = (SeedData.Resources == RESOURCES_EXTREME && Is_Continent_Inland_Or_Mountain_Map(SeedData.MapType));
		for (int f = 0; f < region->StartCount; f++) {
			amount = (int)((mean_distances[f] - min_mean_distance) * _distance_scale);
			Create_Tiberium_Patch(Scen->Get_Waypoint_Cell((WAYPOINT)(waypoint_base + f)), amount + 500, waypoint_base + f + 1, flag);
		}

		waypoint_base += region->StartCount;
	}
}

// FUNCTION: GAMEMD 0x005A28C0
void MapGeneratorClass::Create_Tiberium_Patch(Cell const &cell, int count, int patch_id, bool use_gems)
{
	int marker_index = 0;
	CellNode *nodes = new CellNode[10 * count];
	PriorityQueueClass<CellNode> *queue = new PriorityQueueClass<CellNode>(10 * count);

	bool queue_was_reset_for_spread = false;
	Cell spread_origin = cell;
	int placed_count = 0;
	int restart_count = 0;
	int overlay_base = use_gems ? OVERLAY_LARGE_TIBERIUM01 : OVERLAY_TIBERIUM01;

	queue->Clear();
	CellNode *node = NULL;

	while (placed_count < count) {
		if (restart_count >= 10) {
			break;
		}

		if (node == NULL) {
			queue->Clear();
			Clear_Cell_Data_Spreads();

			marker_index = 0;
			nodes[marker_index].Element = cell;
			nodes[marker_index].Score = 0;
			marker_index++;
			Set_Cell_Data_Spread(cell, patch_id);
			queue->Insert(nodes[0]);
			node = queue->Extract_Min();
			queue_was_reset_for_spread = false;
			restart_count++;
			spread_origin = cell;
		}

		CellClass *cellptr = &Map[node->Element];
		if (MapRegionClass::CellData::Is_Not_Inviolate(node->Element)) {
			if (!queue_was_reset_for_spread) {
				spread_origin = node->Element;
				queue_was_reset_for_spread = true;
				queue->Clear();
				marker_index = 0;

				if (!use_gems) {
					char name[20];
					sprintf(name, "TIBTRE0%d", (int)Pick_Random_UInt(1, 3) % 10);
					new TerrainClass(TerrainTypes[TerrainTypeClass::From_Name(name)], spread_origin);
				}
			}

			if (cellptr->Overlay == OVERLAY_NONE) {
				cellptr->Overlay = OverlayType(Pick_Random_UInt(0, 11) + overlay_base);
				placed_count++;
			} else if (cellptr->OverlayData < OVERLAYDATA_TIBERIUM_MAX) {
				cellptr->OverlayData++;
				placed_count++;
			}
		}

		CellNode *newnode = &nodes[marker_index];
		for (int dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
			Cell newcell = Adjacent_Cell(node->Element, (FacingType)dir);
			if (Map.In_Local_Radar(newcell, true)) {
				CellClass *newcellptr = &Map[newcell];
				if (newcellptr->Is_Tile_Clear()) {
					if ((newcellptr->Overlay == OVERLAY_NONE && Get_Cell_Data_Spread(newcell) != patch_id)
							|| (newcellptr->OverlayData < OVERLAYDATA_TIBERIUM_MAX && newcellptr->Tiberium_Type_Here() != TIBERIUM_NONE)) {
						newnode->Element = newcell;
						newnode->Score = Get_Tiberium_Score(spread_origin, newcell);
						Set_Cell_Data_Spread(newcell, patch_id);
						marker_index++;
						queue->Insert(*newnode++);
					}
				}
			}
		}

		node = queue->Extract_Min();
	}

	delete[] nodes;
	delete queue;
}

extern int const DAT_007ED7B8 = 500;

// FUNCTION: GAMEMD 0x005A2ED0
double MapGeneratorClass::Get_Tiberium_Score(const Cell & cell1, const Cell & cell2) const
{
	static const double _random_range = 5.0;

	int x = cell1.X - cell2.X;
	int y = cell1.Y - cell2.Y;
	double dist = fastmath::sqrt(x * x + y * y);
	return(RMG_RANDOM_DOUBLE(_random_range) + dist);
}

// FUNCTION: GAMEMD 0x005A2F50
void MapGeneratorClass::Seed_Hill_Heights(void)
{
	static const double scale = 0.025;

	int i;
	int grid_size = MapCellStride * MapCellStride;
	double height_step = SeedData.Hills * 0.0001 + 0.1;
	double min_volatility = SeedData.Hills * 0.0025;
	double max_volatility = SeedData.Hills * 0.005;

	if (min_volatility >= scale) {
		for (i = 0; i < grid_size; i++) {
			MapRegionClass::CellData * pdata = &MapRegionClass::Get_Cell_Data(i);
			MapRegionClass::CellData & data = *pdata;
			Cell cell = data.CellID;
			if (cell.X != 0 || cell.Y != 0) {
				data.HillVolatility = 0;
				double up_height = 0.0;
				double height_trend = 0.0;

				if (My_In_Radar(cell - Cell(1, 1))) {
					up_height = MapRegionClass::Get_Cell_Data(cell - Cell(1, 1)).HillHeight;
				}

				Cell newcell = cell - Cell(1, 0);
				if (My_In_Radar(newcell)) {
					MapRegionClass::CellData & data2 = MapRegionClass::Get_Cell_Data(newcell);
					pdata->HillHeight += data2.HillHeight;
					data.HillVolatility = data2.HillVolatility;
					height_trend += data2.HillHeight - up_height;
				} else {
					pdata->HillHeight = data.HillHeight;
					data.HillVolatility = min_volatility;
				}

				newcell = cell - Cell(0, 1);
				if (My_In_Radar(newcell)) {
					MapRegionClass::CellData & data2 = MapRegionClass::Get_Cell_Data(newcell);
					double height2 = data2.HillHeight;
					data.HillHeight = height2 + data.HillHeight;
					data.HillVolatility = data2.HillVolatility + data.HillVolatility;
					height_trend += data2.HillHeight - up_height;
				} else {
					pdata->HillHeight = data.HillHeight;
					data.HillVolatility = min_volatility + data.HillVolatility;
				}

				data.HillHeight *= 0.5;
				data.HillVolatility *= 0.5;
				if (height_trend > 0.0) {
					height_trend = height_step;
				} else if (height_trend < 0.0) {
					height_trend = -height_step;
				}
				if (data.Inviolate) {
					data.HillHeight = (data.HillHeight <= 0.0) ? 0.0 : data.HillHeight;
					data.HillVolatility = 0.0025;
				}
				const double mean = 0.0;
				data.HillVolatility += Sample_Truncated_Normal(mean, scale, -data.HillVolatility, max_volatility - data.HillVolatility);

				double min_height = -2.0 - data.HillHeight;
				double max_height = 2.0 - data.HillHeight;
				double trend;
				if (height_trend < min_height) {
					trend = min_height;
				} else if (height_trend > max_height) {
					trend = max_height;
				} else {
					trend = height_trend;
				}
				data.HillHeight += Sample_Truncated_Normal(trend, data.HillVolatility, min_height, max_height);
			}
		}

		for (i = 0; i < grid_size; i++) {
			MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(i);
			if (data.HillHeight < 0) {
				data.HillHeight = (int)(data.HillHeight - 0.5);
			} else if (data.HillHeight > 0) {
				data.HillHeight = (int)(data.HillHeight + 0.5);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005A33F0
void MapGeneratorClass::Seed_Hill_Anchors(void)
{
	Map.Reset_Iterator();

	CellClass * cptr = Map.Iterate();
	while (cptr != NULL) {
		if (cptr->Is_Tile_Shore()) {
			for (int dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
				Cell cell = Adjacent_Cell(cptr->Fetch_CellID(), (FacingType)dir);
				if (My_In_Radar(cell) && Map[cell].Is_Tile_Clear()) {
					MapRegionClass::Get_Cell_Data(cell).HillHeight = 0.5;
					MapRegionClass::Get_Cell_Data(cell).Inviolate = true;
					break;
				}
			}
		} else if (cptr->Is_Tile_Cliff()) {
			for (int dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
				Cell cell = Adjacent_Cell(cptr->Fetch_CellID(), (FacingType)dir);
				if (My_In_Radar(cell) && Map[cell].Is_Tile_Clear()) {
					MapRegionClass::Get_Cell_Data(cell).Inviolate = true;
					break;
				}
			}
		}
		cptr = Map.Iterate();
	}
}

// FUNCTION: GAMEMD 0x005A35F0
void MapGeneratorClass::Generate_Hills(void)
{
	Seed_Hill_Anchors();
	Seed_Hill_Heights();

	Init_Deform_Grid_RMG();

	int grid_size = MapCellStride * MapCellStride;
	for (int i = 0; i < grid_size; i++) {
		MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(i);
		if (data.CellID != Cell(0, 0)) {
			CellClass * cellptr = &Map[data.CellID];
			int change = cellptr->Height + data.HillHeight - Get_Deformed_Cell_Height(cellptr);
			int steps = abs(change);
			int direction = change < 0 ? -1 : 1;
			while (steps > 0) {
				Deform_Cell_RMG(data.CellID, direction, 0, Get_Deformable_Cell_Corners(cellptr, direction));
				steps--;
			}
		}
	}

	Commit_Deform_Grid_RMG();

	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();

	Cell offsets[] = { Cell(0, 0), Cell(1, 0), Cell(1, 1), Cell(0, 1)};
	RampType ramps[] = { RAMP_MID_SE, RAMP_MID_SW, RAMP_MID_NW, RAMP_MID_NE };

	while (cptr != NULL) {
		int height_step = 0;
		bool raise = true;
		if (cptr->Ramp == RAMP_CORNER_NW) {
			for (int i = 0; i < ARRAY_SIZE(offsets); i++) {
				if (Map[cptr->Fetch_CellID() + offsets[i]].Ramp != RAMP_CORNER_NW + i) {
					raise = false;
				}
			}
		} else if (cptr->Ramp == RAMP_MID_SE) {
			height_step += 1;
			for (int i = 0; i < ARRAY_SIZE(offsets); i++) {
				if (Map[cptr->Fetch_CellID() + offsets[i]].Ramp != ramps[i]) {
					raise = false;
				}
			}
		} else {
			raise = false;
		}

		if (raise) {
			for (int i = 0; i < ARRAY_SIZE(offsets); i++) {
				CellClass * cellptr = &Map[cptr->Fetch_CellID() + offsets[i]];
				cellptr->ITType = ISOTILE_NONE;
				cellptr->SubTile = 0;
				cellptr->Ramp = RAMP_NONE;
				cellptr->Height += height_step;
			}
		}

		cptr = Map.Iterate();
	}
}

extern int const DAT_007ED7D0 = 10;

// FUNCTION: GAMEMD 0x005A38C0
void MapGeneratorClass::Seed_Vegetation(void)
{
	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();

	static const double rough = 0.005;
	static const double green = 0.02;
	static const double sand = 0.005;
	double density = SeedData.Vegetation * 0.01;

	while (cptr != NULL) {
		MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(cptr->Fetch_CellID());
		if (cptr->Is_Tile_Shore()) {
			for (int x = cptr->Fetch_CellID().X - 2; x < cptr->Fetch_CellID().X + 3; x++) {
				for (int y = cptr->Fetch_CellID().Y - 2; y < cptr->Fetch_CellID().Y + 3; y++) {
					if (My_In_Radar(Cell(x, y))) {
						data.RoughTileChance = rough;
						data.GreenTileChance = density * green * 10.0;
						data.SandTileChance = 0;
					}
				}
			}
		} else if (data.RoughTileChance == 0.0) {
			data.RoughTileChance = rough;
			data.GreenTileChance = density * green;
			data.SandTileChance = sand;
		}
		cptr = Map.Iterate();
	}
}

// FUNCTION: GAMEMD 0x005A3A60
void MapGeneratorClass::Seed_Arctic_Vegetation(void)
{
	static const double rough = 0.005;
	static const double sand = 0.001;

	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();

	while (cptr != NULL) {
		MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(cptr->Fetch_CellID());
		data.RoughTileChance = rough;
		data.SandTileChance = sand;
		cptr = Map.Iterate();
	}
}

static inline void Fixup_Vegetation_LAT(CellClass * cell)
{
	while (cell != NULL) {
		cell->Fixup_LAT();
		cell = Map.Iterate();
	}
}

// FUNCTION: GAMEMD 0x005A3AE0
void MapGeneratorClass::Generate_Vegetation(void)
{
	CellClass * cptr;

	Clear_Cell_Data_Spreads();

	Map.Reset_Iterator();
	cptr = Map.Iterate();

	int rough_mean = Pick_Random_UInt(20, 40);
	int sand_mean = Pick_Random_UInt(20, 40);
	int green_mean = Pick_Random_UInt(20, 40);

	while (cptr != NULL) {
		MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(cptr->Fetch_CellID());
		if (cptr->Is_Tile_Clear() && cptr->Ramp == RAMP_NONE && cptr->Overlay == OVERLAY_NONE && cptr->Cell_Occupier() == NULL && !data.Inviolate) {
			Cell cell = cptr->Fetch_CellID();
			int origin_id = cell.X + cell.Y * MAP_CELL_W;
			if (Random_Fraction() < data.GreenTileChance) {
				Place_Tile_Patch(cptr, IsometricTileTypeClass::RoughTile, Sample_Truncated_Normal(rough_mean, 20, 4, 80), origin_id, false);
			} else {
				if (Random_Fraction() < data.RoughTileChance) {
					Place_Tile_Patch(cptr, IsometricTileTypeClass::SandTile, Sample_Truncated_Normal(sand_mean, 20, 4, 80), origin_id, false);
				} else {
					if (Random_Fraction() < data.SandTileChance) {
						Place_Tile_Patch(cptr, IsometricTileTypeClass::GreenTile, Sample_Truncated_Normal(green_mean, 20, 4, 80), origin_id, false);
					}
				}
			}
		}
		cptr = Map.Iterate();
	}

	Map.Reset_Iterator();
	Fixup_Vegetation_LAT(Map.Iterate());

	int tree_count = (int)((SeedData.Width * 0.1 + 0.7) * (SeedData.Vegetation * 0.01) * MaxTrees);
	for (int tries = 0; tree_count > 0 && tries < 100; tries++) {
		Cell cell = MapRegionClass::Pick_Random_Clear_Map_Cell();
		tree_count -= Place_Forest(&Map[cell], Sample_Truncated_Normal(25, 10, 10, 35), Sample_Truncated_Normal(0.2, 0.1, 0.05, 0.4));
	}

	int overlay_count = Pick_Random_UInt(0, Map_Cell_Count() / 200);

	int placed = 0;
	for (tries = 0; tries < overlay_count * 5 && placed < overlay_count; tries++) {
		Cell cell = MapRegionClass::Pick_Random_Map_Cell();
		CellClass * cellptr = &Map[cell];
		if (cellptr->Overlay == OVERLAY_NONE) {
			if (cellptr->Is_Tile_Clear_To_Sand_LAT()) {
				cellptr->Overlay = OverlayType(Pick_Random_UInt(0, 4) + OVERLAY_SAND_ROCK_01);
			} else {
				if (cellptr->Is_Tile_Clear() || cellptr->Is_Tile_Clear_To_Green_LAT()) {
					cellptr->Overlay = OverlayType(Pick_Random_UInt(0, 4) + OVERLAY_CLEAR_ROCK_01);
				}
			}
			cellptr->OverlayData = 0;
			cellptr->Recalc_Attributes();
			placed++;
		}
	}
}

// FUNCTION: GAMEMD 0x005A4280
void MapGeneratorClass::Generate_Arctic_Vegetation(void)
{
	CellClass * cptr;

	Clear_Cell_Data_Spreads();

	Map.Reset_Iterator();
	cptr = Map.Iterate();

	while (cptr != NULL) {
		MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(cptr->Fetch_CellID());
		if (cptr->Is_Tile_Clear() && cptr->Ramp == RAMP_NONE && !data.Inviolate) {
			Cell cell = cptr->Fetch_CellID();
			int origin_id = cell.X + cell.Y * MAP_CELL_W;
			if ((unsigned int)RMGRandom() * (1.0 / UINT_MAX) < data.RoughTileChance) {
				double patch_size = Sample_Truncated_Normal(20, 15, 4, 60);
				Place_Tile_Patch(cptr, IsometricTileTypeClass::RoughTile, patch_size, origin_id, false);
			}
		}
		cptr = Map.Iterate();
	}

	Map.Reset_Iterator();
	Fixup_Vegetation_LAT(Map.Iterate());

	int tree_count = (int)((SeedData.Width * 0.1 + 0.7) * (SeedData.Vegetation * 0.01) * MaxTrees);
	for (int tries = 0; tree_count > 0 && tries < 100; tries++) {
		Cell cell = MapRegionClass::Pick_Random_Clear_Map_Cell();
		tree_count -= Place_Forest(&Map[cell], Sample_Truncated_Normal(25, 10, 10, 35), Sample_Truncated_Normal(0.2, 0.1, 0.05, 0.4));
	}
}

// FUNCTION: GAMEMD 0x005A45E0
int MapGeneratorClass::Place_Forest(CellClass const * cellptr, int count, double density)
{
	int capacity = 25 * count;
	CellNode * nodes = new CellNode[capacity];
	PriorityQueueClass<CellNode> * queue = new PriorityQueueClass<CellNode>(capacity);

	queue->Clear();

	int node_count = 0;
	Cell cell = cellptr->Fetch_CellID();
	nodes[node_count].Element = cell;
	nodes[node_count].Score = 0;
	node_count++;

	Cell position = cellptr->Fetch_CellID();
	MapRegionClass::Get_Cell_Data(position).Forested = true;

	queue->Insert(*nodes);

	CellNode * node = queue->Extract_Min();

	int i = 0;
	while (i < count && node != NULL && node_count < capacity) {
		CellClass * cptr = &Map[node->Element];
		if (cptr->Is_Tile_Clear() && cptr->Cell_Occupier() == NULL && cptr->Overlay == OVERLAY_NONE && cptr->Land_Type() != LAND_ROCK) {
			if (Random_Fraction() < density) {
				char tree_name[20];
				int tree_index = Pick_Random_UInt(1, 25);
				sprintf(tree_name, "TREE%d%d", tree_index / 10, tree_index % 10);
				new TerrainClass(TerrainTypes[TerrainTypeClass::From_Name(tree_name)], cptr->Fetch_CellID());
				i++;
			}
		}

		FacingType dir = FACING_FIRST;
		CellNode * newnode = &nodes[node_count];
		for (; dir < FACING_COUNT; dir++) {
			Cell newcell = Adjacent_Cell(node->Element, dir);
			if (My_In_Radar(newcell)) {
				MapRegionClass::CellData & data = MapRegionClass::Get_Cell_Data(newcell);
				if (!data.Forested && !data.Inviolate && node_count < capacity) {
					newnode->Element = newcell;
					newnode->Score = Get_Forest_Score(cellptr->Fetch_CellID(), newcell);
					data.Forested = true;
					node_count++;
					queue->Insert(*newnode++);
				}
			}
		}

		node = queue->Extract_Min();
	}

	delete[] nodes;
	delete queue;
	return i;
}

// FUNCTION: GAMEMD 0x005A4AE0
double MapGeneratorClass::Get_Forest_Score(const Cell & cell1, const Cell & cell2) const
{
	static const double _random_range = 5.0;

	int x = cell1.X - cell2.X;
	int y = cell1.Y - cell2.Y;
	double dist = fastmath::sqrt(x * x + y * y);
	return(RMG_RANDOM_DOUBLE(_random_range) + dist);
}

// FUNCTION: GAMEMD 0x005A4B60
void MapGeneratorClass::Place_Tile_Patch(CellClass * cellptr, IsometricTileType ittype, int count, int origin_id, bool on_pavement)
{
	CellNode * node = NULL;
	CellNode * nodes = new CellNode[10 * count];
	PriorityQueueClass<CellNode> * queue = new PriorityQueueClass<CellNode>(10 * count);
	int i = 0;
	queue->Clear();

	int node_count = 0;
	Cell cell = cellptr->Fetch_CellID();
	nodes[node_count].Element = cell;
	nodes[node_count].Score = 0;
	node_count++;

	MapRegionClass::Get_Cell_Data(cellptr->Fetch_CellID()).SpreadID = origin_id;

	queue->Insert(*nodes);

	node = queue->Extract_Min();
	while (i < count && node != NULL) {
		CellClass * cptr = &Map[node->Element];
		cptr->ITType = ittype;

		FacingType dir = FACING_FIRST;
		CellNode * newnode = &nodes[node_count];
		for (; dir < FACING_COUNT; dir++) {
			Cell newcell = Adjacent_Cell(node->Element, dir);
			if (My_In_Radar(newcell)) {
				CellClass * newcellptr = &Map[newcell];
				if (newcellptr->Is_Tile_Clear() || on_pavement && (newcellptr->Is_Tile_Pavement() || newcellptr->Is_Tile_Misc_Pavement())) {
					if (MapRegionClass::Get_Cell_Data(newcell).SpreadID != origin_id && newcellptr->Ramp == RAMP_NONE && newcellptr->Overlay == OVERLAY_NONE && newcellptr->Cell_Occupier() == NULL) {
						newnode->Element = newcell;
						newnode->Score = Get_Tile_Patch_Score(cellptr->Fetch_CellID(), newcell);
						MapRegionClass::Get_Cell_Data(newcell).SpreadID = origin_id;
						node_count++;
						queue->Insert(*newnode++);
					}
				}
			}
		}

		i++;
		node = queue->Extract_Min();
	}

	delete[] nodes;
	delete queue;
}

// FUNCTION: GAMEMD 0x005A4FA0
double MapGeneratorClass::Get_Tile_Patch_Score(const Cell & cell1, const Cell & cell2) const
{
	static const double _random_range = 5.0;

	int x = cell1.X - cell2.X;
	int y = cell1.Y - cell2.Y;
	double dist = fastmath::sqrt(x * x + y * y);
	return(RMG_RANDOM_DOUBLE(_random_range) + dist);
}

void Init_Dirt_Roads(void);
int Dirt_Road_Tile_Index(IsometricTileType ittype);

extern int const RMGUrbanSiteAttemptLimit = 20;
extern int const RMGUrbanAttemptLimit = 10;

// FUNCTION: GAMEMD 0x005A5020
void MapGeneratorClass::Generate_Urban_Areas(void)
{
	int count = (SeedData.Cities + 0.32) * 3;
	int tries = 0;
	int placed = 0;

	Init_Dirt_Roads();

	while (true) {
		if (placed >= count) {
			break;
		}
		Cell cell(0, 0);
		int tries_here = 0;
		while (true) {
			cell = MapRegionClass::Pick_Random_Clear_Map_Cell();
			if (++tries_here >= RMGUrbanSiteAttemptLimit) break;
			if (MapRegionClass::CellData::Is_Not_Inviolate(cell) || Is_Area_Cliff_Free(cell)) {
				break;
			}
		}

		if (Random_Fraction() < (1.0 - SeedData.Cities)) {
			if (Generate_Rural_Roads(cell)) {
				Generate_Rural_Buildings(cell);
				Generate_Rural_Units(cell);
				placed++;
			}
		} else {
			if (tries_here != RMGUrbanSiteAttemptLimit) {
				int size = Sample_Truncated_Normal(2 * Map.PlayRect.Width * Map.PlayRect.Height / 30, 300, 100, 2000);
				DynamicVectorClass<Cell> * cells = Create_Urban_Area(cell, size);
				if (cells != NULL) {
					Generate_Urban_Roads(*cells);
					Generate_Urban_Buildings(*cells);
					Generate_Urban_Units(*cells);
					Generate_Urban_Pavement(*cells);
					placed++;
					delete cells;
				}
			}
			tries++;
		}

		if (tries >= RMGUrbanAttemptLimit) {
			break;
		}
	}
}

// FUNCTION: GAMEMD 0x005A5360
DynamicVectorClass<Cell> * MapGeneratorClass::Create_Urban_Area(Cell const & cell, int size)
{
	DynamicVectorClass<Cell> * cells;
	CellNode * nodes = new CellNode[10 * size];
	PriorityQueueClass<CellNode> * queue = new PriorityQueueClass<CellNode>(10 * size);
	int processed = 0;
	queue->Clear();

	Map.Reset_Iterator();
	CellClass * cptr = Map.Iterate();
	while (cptr != NULL) {
		Cell c = cptr->CellID;
		Set_Cell_Data_Spread(c, 0);
		cptr = Map.Iterate();
	}

	int node_count = 0;
	nodes[node_count].Element = cell;
	nodes[node_count].Score = 0;
	Set_Cell_Data_Spread(cell, 1);
	node_count++;
	queue->Insert(nodes[0]);

	CellNode * node = queue->Extract_Min();

	cells = new DynamicVectorClass<Cell>;
	cells->Set_Growth_Step(size + 2);

	while (processed < size && node != NULL) {
		Map[node->Element].ITType = IsometricTileTypeClass::PaveTile;
		cells->Add(node->Element);

		CellNode * newnode = &nodes[node_count];
		for (FacingType dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
			Cell newcell = Adjacent_Cell(node->Element, dir);
			if (My_In_Radar(newcell)) {
				CellClass * newcellptr = &Map[newcell];
				if (newcellptr->Is_Tile_Clear() && newcellptr->Overlay == OVERLAY_NONE) {
					if (Get_Cell_Data_Spread(newcell) != 1 && MapRegionClass::CellData::Is_Not_Inviolate(newcell)) {
						newnode->Element = newcell;
						newnode->Score = Get_Urban_Score(cell, newcell);
						Set_Cell_Data_Spread(newcell, 1);
						node_count++;
						queue->Insert(*newnode++);
					}
				}
			}
		}

		processed++;
		node = queue->Extract_Min();
	}

	delete[] nodes;
	delete queue;

	Rect bounds = Get_Cell_Bounding_Rect(*cells);

	if (processed <= 100 || (double)(bounds.Width * bounds.Height) >= (double)cells->Count() * 1.6) {
		for (int j = cells->Count() - 1; j >= 0; j--) {
			Map[(*cells)[j]].ITType = ISOTILE_NONE;
		}
		delete cells;
		return(NULL);
	}

	for (int cell_index = cells->Count() - 1; cell_index >= 0; cell_index--) {
		Cell c = (*cells)[cell_index];
		for (FacingType dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
			Cell newcell = Adjacent_Cell(c, dir);
			if (My_In_Radar(newcell) && Map[newcell].ITType != IsometricTileTypeClass::PaveTile) {
				cells->Delete_Index(cell_index);
			}
		}
	}

	for (int k = 0; k < cells->Count(); k++) {
		MapRegionClass::CellData::Set_Inviolate((*cells)[k]);
	}

	int patch_count = cells->Count() / 3;
	for (int i = 0; i < patch_count; i++) {
		Cell base = (*cells)[Pick_Random_UInt(0, cells->Count() - 1)];
		int tile_variant = Pick_Random_UInt(0, 6);

		bool place = true;
		if (tile_variant > 3) {
			for (int m = 0; m < 2; m++) {
				for (int n = 0; n < 2; n++) {
					Cell c = base + Cell(m, n);
					if (!MapRegionClass::Get_Cell_Data(c).Inviolate || Map[c].ITType != IsometricTileTypeClass::PaveTile) {
						place = false;
					}
				}
			}
		}

		if (place) {
			Place_Tile((IsometricTileType)(IsometricTileTypeClass::MiscPaveTile + tile_variant), base, -1, -1);
		}
	}

	return(cells);
}

// FUNCTION: GAMEMD 0x005A5AE0
double MapGeneratorClass::Get_Urban_Score(const Cell & cell1, const Cell & cell2) const
{
	static const double _random_range = 3.0;

	int x = cell1.X - cell2.X;
	int y = cell1.Y - cell2.Y;
	double dist = MAX(abs(x), abs(y));
	return(RMG_RANDOM_DOUBLE(_random_range) + dist);
}

// FUNCTION: GAMEMD 0x005A5B50
void MapGeneratorClass::Generate_Urban_Roads(DynamicVectorClass<Cell> const & cells)
{
	Cell start;
	Rect bounds = Get_Cell_Bounding_Rect(cells);

	if (bounds.Height > 5) {
		start.Y = bounds.Y + 2;
		start.X = bounds.X;
		int remaining = bounds.Height - 2;

		while (remaining > 3) {
			Cell junction = Plan_Paved_Road_Junction(start, bounds, FACING_E);
			Cell end = Plan_Paved_Road(junction, bounds, FACING_E);

			bool valid = false;
			int first;

			if (end != Cell(0, 0) && start != Cell(0, 0)) {
				first = start.X;
				valid = true;
			}

			if (valid && end.X - first >= 6) {
				if (Can_Place_Paved_Road(Rect(junction.X - 4, junction.Y, 4, 3), false, false) &&
					Pick_Random_UInt(0, 1)) {
					Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoads + 9),
							   junction - Cell(3, 0));
				} else {
					Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoadEnds + 2), junction);
				}

				for (int x = 0; x < end.X - junction.X - 1; x++) {
					Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoads),
							   junction + Cell(x + 1, 0));
				}

				if (Can_Place_Paved_Road(Rect(end.X, end.Y, 4, 3), false, false) && Pick_Random_UInt(0, 1)) {
					Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoads + 10), end);
				} else {
					Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoadEnds), end);
				}

				remaining -= 10;
				start.Y += 10;
			} else {
				start.Y += 2;
				remaining -= 2;
			}
		}
	}

	if (bounds.Width > 8) {
		int remaining = bounds.Height - 5;
		start.X = bounds.X + 5;
		start.Y = bounds.Y;

		while (remaining > 3) {
			Cell cursor = Plan_Paved_Road_Junction(start, bounds, FACING_S);
			Cell end = Plan_Paved_Road(cursor, bounds, FACING_S);

			if (end != Cell(0, 0) && start != Cell(0, 0) && end.Y - start.Y >= 6) {
				bool in_segment = false;
				bool initial = true;
				bool median_pending = false;
				bool median_flip = false;
				bool skip_tail = false;

				while (cursor.Y < end.Y) {
					if (!in_segment) {
						Rect road_rect;
						Rect junction_rect;
						road_rect = Rect(cursor.X, cursor.Y, 3, 2);
						junction_rect = Rect(cursor.X, cursor.Y - 3, 3, 4);

						if (end.Y - cursor.Y < 2) {
							skip_tail = true;
							break;
						}

						if (initial &&
							Can_Place_Paved_Road(Rect(cursor.X, cursor.Y - 3, 3, 4), false, false) &&
							Pick_Random_UInt(0, 1)) {
							Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoads + 13),
									   cursor - Cell(0, 3));
							in_segment = true;
						} else if (Can_Place_Paved_Road_Junction(junction_rect)) {
							Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoads + 5),
									   cursor - Cell(0, 3));
							Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoads + 1), cursor);
							in_segment = true;
						} else if (Can_Place_Paved_Road(road_rect, false, false)) {
							Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoadEnds + 1),
									   cursor);
							in_segment = true;
						}
					} else {
						if (Can_Place_Paved_Road(Rect(cursor.X, cursor.Y, 3, 1), false, false)) {
							Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoads + 1), cursor);

							if (median_pending) {
								if (median_flip) {
									Place_Tile((IsometricTileType)(IsometricTileTypeClass::Medians + 5),
											   cursor + Cell(1, 0));
									median_flip = false;
								} else {
									Place_Tile((IsometricTileType)(IsometricTileTypeClass::Medians + 4),
											   cursor + Cell(1, 0));
								}
							}
						} else {
							Rect junction_rect(cursor.X, cursor.Y, 3, 4);

							if (median_pending) {
								Place_Tile((IsometricTileType)(IsometricTileTypeClass::Medians + 3),
										   cursor + Cell(1, -1));
								median_pending = false;
							}

							if (Can_Place_Paved_Road_Junction(junction_rect)) {
								int bottom = end.Y;

								if (bottom - cursor.Y < 4) {
									Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoads + 7),
											   cursor);
									skip_tail = true;
									break;
								}

								if (Can_Place_Paved_Road(Rect(cursor.X, cursor.Y + 3, 3, 2), false, false)) {
									if (bottom - cursor.Y > 5) {
										median_pending = true;
										median_flip = true;
									}
								}

								Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoads + 3),
										   cursor);

								if (Can_Place_Paved_Road(Rect(cursor.X - 1, cursor.Y, 1, 3), true, false)) {
									Place_Tile((IsometricTileType)(IsometricTileTypeClass::Medians + 12),
											   cursor - Cell(1, 0));
								}

								if (Can_Place_Paved_Road(Rect(cursor.X + 3, cursor.Y, 1, 3), true, false)) {
									Place_Tile((IsometricTileType)(IsometricTileTypeClass::Medians + 12),
											   cursor + Cell(3, 0));
								}

								cursor.Y += 2;
							} else {
								Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoadEnds + 3),
										   cursor - Cell(0, 1));

								CellClass * cellptr = &Map[cursor + Cell(1, -2)];

								if (cellptr->Is_Tile_Road_Median()) {
									while (cellptr->Is_Tile_Road_Median()) {
										cellptr->ITType =
											(IsometricTileType)(IsometricTileTypeClass::PavedRoads + 1);
										cellptr->SubTile = 1;
										cellptr = &cellptr->Adjacent_Cell(FACING_N);
									}
								}

								in_segment = false;
							}
						}
					}

					initial = false;
					cursor.Y++;
				}

				if (!skip_tail) {
					if (median_pending) {
						Place_Tile((IsometricTileType)(IsometricTileTypeClass::Medians + 3),
								   cursor + Cell(1, -1));
					}

					if (Can_Place_Paved_Road(Rect(cursor.X, cursor.Y, 3, 4), false, false) &&
						Pick_Random_UInt(0, 1)) {
						Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoads + 12), cursor);
					} else {
						Place_Tile((IsometricTileType)(IsometricTileTypeClass::PavedRoadEnds + 3), cursor);
					}
				}

				remaining -= 10;
				start.X += 10;
			} else {
				start.X += 2;
				remaining -= 2;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005A6510
void MapGeneratorClass::Generate_Urban_Buildings(const DynamicVectorClass<Cell> & cells)
{
	int count = Pick_Random_UInt(cells.Count() / 20, cells.Count() / 10) / 2;
	int tries = 0;
	int placed = 0;

	DynamicVectorClass<char *> names;
	for (int i = 0; i < ARRAY_SIZE(MapGenUrbanBuildingNames); i++) {
		names.Add((char *&)MapGenUrbanBuildingNames[i]);
	}

	HouseClass * neutral = HouseClass::House_From_HousesType(HouseTypeClass::From_Name("Neutral"));

	if (count > 0) {
		while (true) {
			if (tries >= 2 * count || names.Count() <= 1) {
				break;
			}
			int name_index = Pick_Random_UInt(0, names.Count() - 1);
			StructType bindex = BuildingTypeClass::From_Name(names[name_index]);
			BuildingClass * building = new BuildingClass(BuildingTypes[bindex], neutral);

			int tries_here = 0;
			bool was_placed = false;
			while (!was_placed) {
				if (tries_here >= 60) {
					break;
				}

				Cell building_cell = cells[Pick_Random_UInt(0, cells.Count() - 1)];

				Cell const * list = building->Class->Occupy_List(true);
				bool ok = true;
				while (*list != REFRESH_EOL) {
					CellClass * cellptr = &Map[building_cell + *list];
					if (!cellptr->Is_Tile_Pavement() && !cellptr->Is_Tile_Misc_Pavement() || cellptr->Cell_Occupier() != NULL || cellptr->Land_Type() == LAND_ROCK || !Map.In_Local_Radar(cellptr)) {
						ok = false;
					}
					list++;
					if (!ok) break;
				}

				if (ok) {
					if (building->Unlimbo(Coord(building_cell, 0))) {
						building->Strength = building->Class->MaxStrength;
						building->EstimatedHealth = building->Strength;
						building->Mark(MARK_CHANGE);
						was_placed = true;
						placed++;
						if (name_index > 17) {
							names.Delete_Index(name_index);
						}
					}
				}
				tries_here++;
			}

			if (!was_placed) {
				delete building;
			}

			tries++;
			if (placed >= count) {
				break;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005A6920
void MapGeneratorClass::Generate_Urban_Units(const DynamicVectorClass<Cell> & cells)
{
	HouseClass * neutral = HouseClass::House_From_HousesType(HouseTypeClass::From_Name("Neutral"));
	int count = Pick_Random_UInt(1, 5);

	int tries = 0;
	int placed = 0;

	if (count > 0) {
		while (true) {
			if (tries >= 2 * count) {
				break;
			}

			int unit_index = Pick_Random_UInt(0, ARRAY_SIZE(MapGenUrbanUnitNames) - 1);
			FootClass * foot = NULL;
			if (unit_index <= 2) {
				foot = new InfantryClass(InfantryTypes[InfantryTypeClass::From_Name(MapGenUrbanUnitNames[unit_index])], neutral);
			} else {
				foot = new UnitClass(UnitTypes[UnitTypeClass::From_Name(MapGenUrbanUnitNames[unit_index])], neutral);
			}

			int tries_here = 0;
			bool was_placed = false;
			while (!was_placed) {
				if (tries_here >= 60) {
					break;
				}
				Cell unit_cell = cells[Pick_Random_UInt(0, cells.Count() - 1)];
				if (Map.In_Local_Radar(unit_cell) && Map[unit_cell].Cell_Occupier() == NULL) {
					if (foot->Unlimbo(Coord(unit_cell), (Dir256)(Pick_Random_UInt(FACING_FIRST, FACING_COUNT - 1) * DIR_STEP_8))) {
						foot->Strength = foot->Techno_Type_Class()->MaxStrength;
						foot->EstimatedHealth = foot->Strength;
						foot->Mark(MARK_CHANGE);
						was_placed = true;
						placed++;
					}
				}
				tries_here++;
			}

			if (!was_placed) {
				delete foot;
			}

			tries++;
			if (placed >= count) {
				break;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005A6BA0
bool MapGeneratorClass::Is_Area_Cliff_Free(const Cell & cell)
{
	int yy = cell.Y;
	int xx = cell.X;

	int xmin = xx - 7;
	int ymin = yy - 7;
	int xmax = xx + 7;
	int ymax = yy + 7;

	for (int x = xmin; x < xmax; x++) {
		for (int y = ymin; y < ymax; y++) {
			if (Map[Cell(x, y)].Is_Tile_Cliff()) {
				return(false);
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005A6C10
void MapGeneratorClass::Place_Tile(IsometricTileType ittype, const Cell & cell, int region, int height)
{
	IsometricTileTypeClass * itype = IsometricTileTypes[ittype];
	IsoTileSet * set = (IsoTileSet *)itype->Get_Image_Data();
	if (set != NULL) {
		for (int y = 0; y < itype->Height; y++) {
			for (int x = 0; x < itype->Width; x++) {
				Cell ncell = cell + Cell(x, y);
				if (My_In_Radar(ncell)) {
					CellClass * cptr = &Map[ncell];
					int subtile = itype->SubTile_Index(x, y);
					IsoTileRecord const * record = set->Fetch_Record_Pointer_Unsafe(subtile);
					if (record != NULL) {
						cptr->ITType = itype->HeapID;
						cptr->SubTile = subtile;
						if (height != -1) {
							cptr->Height = height + record->Height - 4;
						}
						cptr->Ramp = record->RampType;
						MapRegionClass::CellData::Set_Region(ncell, region);
					}
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005A6D80
Cell MapGeneratorClass::Plan_Paved_Road_Junction(Cell const & cell, Rect const & rect, FacingType dir)
{
	Cell wcell = cell;

	int margin_x = 0;
	int margin_y = 0;
	int margin_width = 0;
	int margin_height = 0;
	Rect tile_size;

	bool south = dir == FACING_S;

	if (dir == FACING_E) {
		tile_size = Rect(0, 0, 1, 3);
		margin_y = -3;
		margin_height = 6;
	} else {
		tile_size = Rect(0, 0, 3, 1);
		margin_x = -3;
		margin_width = 6;
	}

	while (true) {
		if (!(wcell.X < rect.X + rect.Width && wcell.Y < rect.Y + rect.Height)) return(Cell(0, 0));
		if (Map[wcell].ITType == IsometricTileTypeClass::PaveTile) {
			break;
		}
		wcell = Adjacent_Cell(wcell, dir);
	}

	while (true) {
		if (!(wcell.X < rect.X + rect.Width && wcell.Y < rect.Y + rect.Height)) return(Cell(0, 0));
		if (Can_Place_Paved_Road(Rect(margin_x + wcell.X, margin_y + wcell.Y, margin_width + tile_size.Width, margin_height + tile_size.Height), south, south)) {
			break;
		}
		wcell = Adjacent_Cell(wcell, dir);
	}

	int length = MAX(wcell.Y - cell.Y, wcell.X - cell.X);
	if (length > 0) {
		int shorten = Pick_Random_UInt(0, length);
		while (shorten > 0) {
			Cell back = Adjacent_Cell(wcell, Facing_Sub(dir, FACING_180));
			if (!Can_Place_Paved_Road(Rect(margin_x + back.X, margin_y + back.Y, margin_width + tile_size.Width, margin_height + tile_size.Height), false, false)) break;
			wcell = back;
			shorten--;
		}
	}

	return(wcell);
}

// FUNCTION: GAMEMD 0x005A7070
Cell MapGeneratorClass::Plan_Paved_Road(Cell const & cell, Rect const & rect, FacingType dir)
{
	bool south = dir == FACING_S;
	Cell wcell = cell;

	int margin_x = 0;
	int margin_y = 0;
	int margin_width = 0;
	int margin_height = 0;
	Rect tile_size;

	if (dir == FACING_E) {
		tile_size = Rect(0, 0, 1, 3);
		margin_y = -3;
		margin_height = 6;
	} else {
		tile_size = Rect(0, 0, 3, 1);
		margin_x = -3;
		margin_width = 6;
	}

	while (true) {
		if (!(wcell.X < rect.X + rect.Width + 1 && wcell.Y < rect.Y + rect.Height + 1)) break;
		if (!Can_Place_Paved_Road(Rect(margin_x + wcell.X, margin_y + wcell.Y, margin_width + tile_size.Width, margin_height + tile_size.Height), south, south)) {
			break;
		}
		{ Cell next = Adjacent_Cell(wcell, dir); wcell = next; }
	}

	wcell = Adjacent_Cell(wcell, Facing_Sub(dir, FACING_180));

	int length = MAX(wcell.X - cell.X, wcell.Y - cell.Y);
	if (length > 6) {
		int shorten = Pick_Random_UInt(0, 3);
		while (shorten > 0) {
			Cell back = Adjacent_Cell(wcell, Facing_Sub(dir, FACING_180));
			shorten--;
			wcell = back;
		}
	}

	return(wcell);
}

// FUNCTION: GAMEMD 0x005A7250
bool MapGeneratorClass::Can_Place_Paved_Road(Rect const & rect, bool overlap_road, bool overlap_road_end)
{
	if (My_In_Radar(Cell(rect.X, rect.Y)) &&
		My_In_Radar(Cell(rect.X + rect.Width - 1, rect.Y)) &&
		My_In_Radar(Cell(rect.X, rect.Y + rect.Height - 1)) &&
		My_In_Radar(Cell(rect.X + rect.Width - 1, rect.Y + rect.Height - 1))) {
		for (int y = rect.Y; y < rect.Y + rect.Height; y++) {
			for (int x = rect.X; x < rect.X + rect.Width; x++) {
				CellClass * cptr = &Map[Cell(x, y)];
				if (cptr->Is_Tile_Paved_Road()) {
					if (!overlap_road) {
						return(false);
					}
				} else if (cptr->Is_Tile_Paved_Road_End()) {
					if (!overlap_road_end) {
						return(false);
					}
				} else if (!cptr->Is_Tile_Clear() && !cptr->Is_Tile_Misc_Pavement() && !cptr->Is_Tile_Pavement()) {
					return(false);
				}
			}
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005A7440
bool MapGeneratorClass::Can_Place_Paved_Road_End(Rect const & rect, bool overlap_road)
{
	if (My_In_Radar(Cell(rect.X, rect.Y)) &&
		My_In_Radar(Cell(rect.X + rect.Width - 1, rect.Y)) &&
		My_In_Radar(Cell(rect.X, rect.Y + rect.Height - 1)) &&
		My_In_Radar(Cell(rect.X + rect.Width - 1, rect.Y + rect.Height - 1))) {

		int height = Map[Cell(rect.X, rect.Y)].Height;

		for (int y = rect.Y; y < rect.Y + rect.Height; y++) {
			for (int x = rect.X; x < rect.X + rect.Width; x++) {
				CellClass * cptr = &Map[Cell(x, y)];
				if (cptr->Height != height) {
					return(false);
				}
				if (cptr->Is_Tile_Paved_Road() || cptr->Is_Tile_Paved_Road_End()) {
					if (!overlap_road) {
						return(false);
					}
				} else if (!cptr->Is_Tile_Clear() && !cptr->Is_Tile_Misc_Pavement() && !cptr->Is_Tile_Pavement()) {
					return(false);
				}
			}
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005A7640
Rect MapGeneratorClass::Get_Cell_Bounding_Rect(const DynamicVectorClass<Cell> & cells)
{
	Cell cmin;
	Cell cmax;
	cmin.X = 999;
	cmax.X = 0;
	cmin.Y = 999;
	cmax.Y = 0;
	for (int i = cells.Count() - 1; i >= 0; i--) {
		Cell cell = cells[i];
		cmin.X = MIN(cell.X, cmin.X);
		cmin.Y = MIN(cell.Y, cmin.Y);
		cmax.X = MAX(cell.X, cmax.X);
		cmax.Y = MAX(cell.Y, cmax.Y);
	}
	return(Rect(cmin.X, cmin.Y, (cmax.X - cmin.X) + 1, (cmax.Y - cmin.Y) + 1));
}

// FUNCTION: GAMEMD 0x005A76E0
bool MapGeneratorClass::Can_Place_Paved_Road_Junction(Rect & rect)
{
	if (My_In_Radar(Cell(rect.X, rect.Y)) &&
		My_In_Radar(Cell(rect.X + rect.Width - 1, rect.Y)) &&
		My_In_Radar(Cell(rect.X, rect.Y + rect.Height - 1)) &&
		My_In_Radar(Cell(rect.X + rect.Width - 1,rect.Y + rect.Height - 1))) {

		for (int y = rect.Y; y < rect.Y + 3; y++) {
			for (int x = rect.X; x < rect.X + 3; x++) {
				CellClass * cptr = &Map[Cell(x, y)];
				if ((cptr->ITType < IsometricTileTypeClass::PavedRoads || cptr->ITType > IsometricTileTypeClass::PavedRoads + 1) && !cptr->Is_Tile_Road_Median()) {
					return(false);
				}
			}
		}
		for (int x = rect.X; x < rect.X + 3; x++) {
			CellClass * cptr = &Map[Cell(x, rect.Y + 3)];
			if (!cptr->Is_Tile_Pavement() && !cptr->Is_Tile_Clear() && !cptr->Is_Tile_Misc_Pavement()) {
				return(false);
			}
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005A78D0
void MapGeneratorClass::Generate_Urban_Pavement(DynamicVectorClass<Cell> & cells)
{
	Rect sizes[5] = {
		Rect(0, 0, 6, 4),
		Rect(0, 0, 4, 6),
		Rect(0, 0, 4, 4),
		Rect(0, 0, 4, 2),
		Rect(0, 0, 2, 4)
	};

	int count = cells.Count() / 50;
	int placed = 0;

	for (int tries = 0; tries < 10 * count && placed < count; tries++) {
		Cell cell = cells[Pick_Random_UInt(0, cells.Count() - 1)];
		int size = 0;
		bool place = false;
		Rect area(cell.X, cell.Y, 0, 0);
		while (!place) {
			if (size >= 5) {
				break;
			}
			area.Width = sizes[size].Width;
			area.Height = sizes[size].Height;
			if (Can_Place_Misc_Pavement(area)) {
				place = true;
			}
			size++;
		}
		if (place) {
			IsometricTileType tile = (IsometricTileType)(Pick_Random_UInt(0, 5) + IsometricTileTypeClass::MiscPaveTile + 8);
			for (int y = 0; y < area.Height / 2; y++) {
				for (int x = 0; x < area.Width / 2; x++) {
					Place_Tile(tile, Cell(area.X + 2 * x, area.Y + 2 * y));
				}
			}
			placed++;
		}
	}
}

// FUNCTION: GAMEMD 0x005A7B40
bool MapGeneratorClass::Can_Place_Misc_Pavement(Rect const & rect)
{
	if (My_In_Radar(Cell(rect.X, rect.Y)) &&
		My_In_Radar(Cell((rect.X - 1) + rect.Width, rect.Y)) &&
		My_In_Radar(Cell(rect.X, (rect.Y - 1) + rect.Height)) &&
		My_In_Radar(Cell((rect.X - 1) + rect.Width, (rect.Y - 1) + rect.Height))) {

		for (int y = rect.Y; y < rect.Y + rect.Height; y++) {
			for (int x = rect.X; x < rect.X + rect.Width; x++) {
				CellClass *cptr = &Map[Cell(x,y)];
				IsometricTileType itype = cptr->ITType;
				if (!cptr->Is_Tile_Pavement() && (itype < IsometricTileTypeClass::MiscPaveTile || itype > IsometricTileTypeClass::MiscPaveTile + 7)) {
					return(false);
				}
				if (cptr->Cell_Occupier() != NULL) {
					return(false);
				}
			}
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005A7D00
bool MapGeneratorClass::Can_Place_Tile(IsometricTileType ittype, Cell const & cell, bool collision, bool in_map)
{
	IsometricTileTypeClass * itype = IsometricTileTypes[ittype];
	IsoTileSet * set = (IsoTileSet *)itype->Get_Image_Data();
	if (set != NULL) {
		for (int y = 0; y < itype->Height; y++) {
			for (int x = 0; x < itype->Width; x++) {
				Cell ncell = cell + Cell(x, y);
				if (My_In_Radar(ncell)) {
					CellClass * cptr = &Map[ncell];
					int subtile = itype->SubTile_Index(x, y);
					IsoTileRecord const * record = set->Fetch_Record_Pointer_Unsafe(subtile);
					if (record != NULL) {
						if ((!cptr->Is_Tile_Clear() && !cptr->Is_Tile_Ramp()) || cptr->Ramp != record->RampType || collision && MapRegionClass::Get_Cell_Data(ncell).TilePlaced) {
							return(false);
						}
					}
				} else if (in_map) {
					return(false);
				}
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005A7E90
void MapGeneratorClass::Remove_Tile(IsometricTileType ittype, Cell const & cell)
{
	IsometricTileTypeClass * itype = IsometricTileTypes[ittype];
	IsoTileSet * set = (IsoTileSet *)itype->Get_Image_Data();
	if (set != NULL) {
		for (int y = 0; y < itype->Height; y++) {
			for (int x = 0; x < itype->Width; x++) {
				Cell ncell = cell + Cell(x, y);
				if (My_In_Radar(ncell)) {
					CellClass * cptr = &Map[ncell];
					int subtile = itype->SubTile_Index(x, y);
					IsoTileRecord const * record = set->Fetch_Record_Pointer_Unsafe(subtile);
					if (record != NULL) {
						cptr->ITType = TILE_NONE;
						cptr->SubTile = 0;
					}
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005A7FA0
void MapGeneratorClass::Mark_Tile(IsometricTileType ittype, Cell const & cell, bool placed)
{
	IsometricTileTypeClass * itype = IsometricTileTypes[ittype];
	IsoTileSet * set = (IsoTileSet *)itype->Get_Image_Data();
	if (set != NULL) {
		for (int y = 0; y < itype->Height; y++) {
			for (int x = 0; x < itype->Width; x++) {
				Cell ncell = cell + Cell(x, y);
				if (My_In_Radar(ncell)) {
					int subtile = itype->SubTile_Index(x, y);
					IsoTileRecord const * record = set->Fetch_Record_Pointer_Unsafe(subtile);
					if (record != NULL) {
						MapRegionClass::Get_Cell_Data(ncell).TilePlaced = placed;
					}
				}
			}
		}
	}
}

extern int const DAT_007ED820[] = {7, 5};
extern int const RMGRuralSiteAttemptLimit = 20;
extern int const RMGRuralAttemptLimit = 10;

// FUNCTION: GAMEMD 0x005A80B0
void MapGeneratorClass::Generate_Rural_Areas(void)
{
	Init_Dirt_Roads();

	int count = (SeedData.Cities + 0.49) * 2;
	int tries = 0;
	int placed = 0;

	while (true) {
		if (placed >= count) {
			break;
		}
		Cell cell(0, 0);
		int tries_here = 0;
		while (true) {
			cell = MapRegionClass::Pick_Random_Clear_Map_Cell();
			if (++tries_here >= RMGRuralSiteAttemptLimit) break;
			if (MapRegionClass::CellData::Is_Not_Inviolate(cell) && Can_Place_Paved_Road(Rect(cell.X - 4, cell.Y - 4, 8, 8), false, false) && Map.In_Local_Radar(cell)) {
				break;
			}
		}

		if (tries_here != RMGRuralSiteAttemptLimit) {
			if (Generate_Rural_Roads(cell)) {
				Generate_Rural_Buildings(cell);
				Generate_Rural_Units(cell);
				placed++;
			}
		}

		tries++;
		if (tries >= RMGRuralAttemptLimit) {
			break;
		}
	}
}

// FUNCTION: GAMEMD 0x005A82E0
void MapGeneratorClass::Generate_Rural_Buildings(const Cell & cell)
{
	static char const * _names[] = {
		"ABAN01",
		"ABAN02",
		"ABAN03",
		"ABAN04",
		"ABAN05",
		"ABAN06",
		"ABAN07",
		"ABAN08",
		"ABAN09",
		"ABAN10",
		"ABAN11",
		"ABAN12",
		"ABAN13",
		"ABAN14",
		"ABAN15",
		"CA0001",
		"CA0002",
		"CA0003",
		"CA0004",
		"CA0005",
		"CA0006",
		"CA0007",
		"CA0008",
		"CA0009",
		"CA0010",
		"CA0011",
		"CA0012",
		"CA0013",
		"CA0014",
		"CA0015",
		"CA0016",
		"CA0017",
		"CA0018",
		"CA0019",
		"CA0020",
		"CA0021"
	};

	int count = Pick_Random_UInt(8, 12);
	int tries = 0;
	int placed = 0;

	CellClass & center = Map[cell];
	int height = center.Height;

	int min_building = 0;
	int max_building = ARRAY_SIZE(_names) - 1;
	if (SeedData.Biome == BIOME_TUNDRA) {
		min_building = 15;
	}

	DynamicVectorClass<char *> names;
	for (int i = 0; i < ARRAY_SIZE(_names); i++) {
		names.Add((char *&)_names[i]);
	}

	HouseClass * neutral = HouseClass::House_From_HousesType(HouseTypeClass::From_Name("Neutral"));

	if (count > 0) {
		while (placed < count) {
			if (tries >= 2 * count) {
				break;
			}
			int name_index = Pick_Random_UInt(min_building, max_building);
			StructType bindex = BuildingTypeClass::From_Name(names[name_index]);
			if (bindex != STRUCT_NONE) {
				BuildingClass * building = new BuildingClass(BuildingTypes[bindex], neutral);

				int tries_here = 0;
				bool was_placed = false;
				while (!was_placed) {
					if (tries_here >= 60) {
						break;
					}

					Cell building_cell = cell + Cell(Pick_Random_UInt(0, 14) - 7, Pick_Random_UInt(0, 14) - 7);

					Cell const * list = building->Class->Occupy_List(true);
					bool ok = true;
					while (*list != REFRESH_EOL) {
						CellClass * cellptr = &Map[building_cell + *list];
						if (cellptr->Cell_Occupier() != NULL || !cellptr->Is_Tile_Clear() || cellptr->Height != height || cellptr->Land_Type() == LAND_ROCK || !Map.In_Local_Radar(cellptr)) {
							ok = false;
						}
						list++;
						if (!ok) break;
					}

					if (ok) {
						if (building->Unlimbo(Coord(building_cell, 0))) {
							was_placed = true;
							placed++;
							names.Delete_Index(name_index);
							max_building--;
						}
					}
					tries_here++;
				}

				if (!was_placed) {
					delete building;
				}

				tries++;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005A8720
void MapGeneratorClass::Generate_Rural_Units(const Cell & cell)
{
	static char const * _names[] = {
		"CIV1",
		"CIV2",
		"CIV3",
		"PICK",
		"WINI",
		"CAR"
	};

	HouseClass * neutral = HouseClass::House_From_HousesType(HouseTypeClass::From_Name("Neutral"));
	int count = Pick_Random_UInt(1, 4);

	int tries = 0;
	int placed = 0;

	while (placed < count) {
		if (tries >= 2 * count) {
			break;
		}

		int unit_index = Pick_Random_UInt(0, ARRAY_SIZE(_names) - 1);
		FootClass * foot = NULL;
		if (unit_index <= 2) {
			foot = new InfantryClass(InfantryTypes[InfantryTypeClass::From_Name(_names[unit_index])], neutral);
		} else {
			foot = new UnitClass(UnitTypes[UnitTypeClass::From_Name(_names[unit_index])], neutral);
		}

		int tries_here = 0;
		bool was_placed = false;
		while (!was_placed) {
			if (tries_here >= 60) {
				break;
			}
			Cell unit_cell = cell + Cell(Pick_Random_UInt(0, 16) - 8, Pick_Random_UInt(0, 16) - 8);
			if (Map.In_Local_Radar(unit_cell) && Map[unit_cell].Cell_Occupier() == NULL) {
				if (foot->Unlimbo(Coord(unit_cell), (Dir256)(Pick_Random_UInt(FACING_FIRST, FACING_COUNT - 1) * DIR_STEP_8))) {
					foot->Strength = foot->Techno_Type_Class()->MaxStrength;
					foot->EstimatedHealth = foot->Strength;
					foot->Mark(MARK_CHANGE);
					was_placed = true;
					placed++;
				}
			}
			tries_here++;
		}

		if (!was_placed) {
			delete foot;
		}

		tries++;
	}
}


static int Road_N_1Way[] = {95, 96, 97};
static int Road_N_2Way[] = {0, 1, 2, 3, 4, 5, 11, 84, 85, 86, 87, 88, 89, 90, 91, 98, 99};
static int Road_N_3Way[] = {24, 26, 27};
static int Road_N_4Way[] = {28};

// --- FACING 1 (NORTHEAST) ---
static int Road_NE_1Way[] = {45, 46, 47};
static int Road_NE_2Way[] = {0, 6, 7, 8, 9, 10, 11, 35, 36, 37, 38, 39, 40, 41, 48, 49};
static int Road_NE_3Way[] = {29, 31, 32, 34};
static int Road_NE_4Way[] = {33};

// --- FACING 2 (EAST) ---
static int Road_E_1Way[] = {62, 63, 64};
static int Road_E_2Way[] = {1, 6, 12, 13, 14, 15, 51, 52, 53, 54, 55, 56, 57, 58, 65, 66};
static int Road_E_3Way[] = {24, 25, 27, 34};
static int Road_E_4Way[] = {28};

// --- FACING 3 (SOUTHEAST) ---
static int Road_SE_1Way[] = {78, 79, 80};
static int Road_SE_2Way[] = {2, 7, 12, 16, 17, 18, 68, 69, 70, 71, 72, 73, 74, 81, 82};
static int Road_SE_3Way[] = {29, 30, 32};
static int Road_SE_4Way[] = {33};

// --- FACING 4 (SOUTH) ---
static int Road_S_1Way[] = {92, 93, 94};
static int Road_S_2Way[] = {8, 13, 16, 19, 20, 21, 84, 85, 86, 87, 88, 89, 90, 91, 98, 99};
static int Road_S_3Way[] = {24, 25, 26};
static int Road_S_4Way[] = {28};

// --- FACING 5 (SOUTHWEST) ---
static int Road_SW_1Way[] = {42, 43, 44};
static int Road_SW_2Way[] = {3, 14, 17, 19, 22, 35, 36, 37, 38, 39, 40, 41, 48, 49};
static int Road_SW_3Way[] = {29, 30, 31};
static int Road_SW_4Way[] = {33};

// --- FACING 6 (WEST) ---
static int Road_W_1Way[] = {59, 60, 61};
static int Road_W_2Way[] = {4, 9, 18, 20, 23, 51, 52, 53, 54, 55, 56, 57, 58, 65, 66};
static int Road_W_3Way[] = {25, 26, 27, 34};
static int Road_W_4Way[] = {28};

// --- FACING 7 (NORTHWEST) ---
static int Road_NW_1Way[] = {75, 76, 77};
static int Road_NW_2Way[] = {5, 10, 15, 21, 22, 23, 68, 69, 70, 71, 72, 73, 74, 81, 82};
static int Road_NW_3Way[] = {30, 31, 32};
static int Road_NW_4Way[] = {33};


static int * RoadTileLibrary[FACING_COUNT][4] = {
	{ Road_N_1Way,  Road_N_2Way,  Road_N_3Way,  Road_N_4Way  }, // North
	{ Road_NE_1Way, Road_NE_2Way, Road_NE_3Way, Road_NE_4Way }, // North-East
	{ Road_E_1Way,  Road_E_2Way,  Road_E_3Way,  Road_E_4Way  }, // East
	{ Road_SE_1Way, Road_SE_2Way, Road_SE_3Way, Road_SE_4Way }, // South-East
	{ Road_S_1Way,  Road_S_2Way,  Road_S_3Way,  Road_S_4Way  }, // South
	{ Road_SW_1Way, Road_SW_2Way, Road_SW_3Way, Road_SW_4Way }, // South-West
	{ Road_W_1Way,  Road_W_2Way,  Road_W_3Way,  Road_W_4Way  }, // West
	{ Road_NW_1Way, Road_NW_2Way, Road_NW_3Way, Road_NW_4Way }  // North-West
};


static int RoadTileCounts[FACING_COUNT][4] = {
	{ ARRAY_SIZE(Road_N_1Way),  ARRAY_SIZE(Road_N_2Way),  ARRAY_SIZE(Road_N_3Way),  ARRAY_SIZE(Road_N_4Way)  }, // N
	{ ARRAY_SIZE(Road_NE_1Way), ARRAY_SIZE(Road_NE_2Way), ARRAY_SIZE(Road_NE_3Way), ARRAY_SIZE(Road_NE_4Way) }, // NE
	{ ARRAY_SIZE(Road_E_1Way),  ARRAY_SIZE(Road_E_2Way),  ARRAY_SIZE(Road_E_3Way),  ARRAY_SIZE(Road_E_4Way)  }, // E
	{ ARRAY_SIZE(Road_SE_1Way), ARRAY_SIZE(Road_SE_2Way), ARRAY_SIZE(Road_SE_3Way), ARRAY_SIZE(Road_SE_4Way) }, // SE
	{ ARRAY_SIZE(Road_S_1Way),  ARRAY_SIZE(Road_S_2Way),  ARRAY_SIZE(Road_S_3Way),  ARRAY_SIZE(Road_S_4Way)  }, // S
	{ ARRAY_SIZE(Road_SW_1Way), ARRAY_SIZE(Road_SW_2Way), ARRAY_SIZE(Road_SW_3Way), ARRAY_SIZE(Road_SW_4Way) }, // SW
	{ ARRAY_SIZE(Road_W_1Way),  ARRAY_SIZE(Road_W_2Way),  ARRAY_SIZE(Road_W_3Way),  ARRAY_SIZE(Road_W_4Way)  }, // W
	{ ARRAY_SIZE(Road_NW_1Way), ARRAY_SIZE(Road_NW_2Way), ARRAY_SIZE(Road_NW_3Way), ARRAY_SIZE(Road_NW_4Way) }  // NW
};

static inline bool Road_Tile_Set(IsometricTileType tile)
{
	return tile != ISOTILE_NONE;
}

extern int const RMGRuralRoadQueueCapacity = 1024;

// FUNCTION: GAMEMD 0x005A89D0
bool MapGeneratorClass::Generate_Rural_Roads(const Cell & cell)
{
	QueueClass<DirtRoadNode, RMGRuralRoadQueueCapacity> queue;
	int processed = 0;

	unsigned int random_offset = Pick_Random_UInt(0, 10);
	int attempt = 0;
	IsometricTileType junction;
	while (true) {
		junction = (IsometricTileType)(
			IsometricTileTypeClass::DirtRoadJunction
			+ (int)(random_offset + attempt) % DIRT_ROAD_JUNCTION_COUNT);
		if (Can_Place_Tile(junction, cell, false, false)) {
			break;
		}
		if (++attempt >= 11) {
			return(false);
		}
	}

	DirtRoadNode root(junction, cell, ISOTILE_NONE, cell, -1);
	queue.Add(root);
	while (queue.Count != 0) {
		if (queue.Count >= 1020) {
			break;
		}
		bool success = true;
		DirtRoadNode node = queue.First();
		bool placed = Road_Tile_Set(node.Tile);

		int child_count = 0;
		DirtRoadNode * children = NULL;

		if (placed) {
			if (Road_Tile_Set(node.CapTile)) {
				Mark_Tile(node.CapTile, node.CapOrigin, false);
			}
			Place_Tile(node.Tile, node.Origin);

			DirtRoadTile & tile =
				DirtRoadTiles[Dirt_Road_Tile_Index(node.Tile)];

			if (tile.Count > 1) {
				int link_count =
					tile.Count - (node.BackLinkIndex != -1);
				children = new DirtRoadNode[link_count];
				if (children != NULL) {
					DirtRoadNode * child = children;
					for (int link_index = 0;
						 link_index < tile.Count;
						 link_index++) {
						if (link_index != node.BackLinkIndex) {
							DirtRoadLink link = tile.Links[link_index];
							FacingType reverse =
								Facing_Sub(link.Facing, FACING_180);

							Cell connection = Adjacent_Cell(
								node.Origin + link.Offset, link.Facing);
							int cap_link = 0;
							if (Find_Dirt_Road_Tile(
									reverse, connection, 1,
									child->CapTile, child->CapOrigin,
									cap_link)) {
								if (!Find_Dirt_Road_Tile(
										reverse, connection, 4,
										child->Tile, child->Origin,
										child->BackLinkIndex)) {
									child->BackLinkIndex = cap_link;
								} else {
									Mark_Tile(
										child->Tile,
										child->Origin, true);
								}
								Mark_Tile(
									child->CapTile,
									child->CapOrigin, true);
								child_count++;
								child++;
							} else {
								success = false;
								break;
							}
						}
					}
				}
			}
		}

		if (placed && success) {
			if (children != NULL) {
				DirtRoadNode * src = children;
				for (int j = 0; j < child_count; j++) {
					queue.Add(*src);
					src++;
				}
			}
		} else {
			if (Road_Tile_Set(node.Tile)) {
				Remove_Tile(node.Tile, node.Origin);
				DirtRoadNode * undo = children;
				while (child_count > 0) {
					if (Road_Tile_Set(undo->Tile)) {
						Mark_Tile(undo->Tile, undo->Origin, false);
					}
					if (Road_Tile_Set(undo->CapTile)) {
						Mark_Tile(
							undo->CapTile, undo->CapOrigin, false);
					}
					undo++;
					--child_count;
				}
			}
			if (Road_Tile_Set(node.CapTile)) {
				Place_Tile(node.CapTile, node.CapOrigin);
			}
		}

		if (children != NULL) {
			delete [] children;
		}

		queue.Next();
		processed++;
	}

	while (queue.Count != 0) {
		DirtRoadNode node = queue.First();
		Place_Tile(node.CapTile, node.CapOrigin);
		queue.Next();
	}
	if (processed > 1) {
		return true;
	}
	return false;
}

extern double const RMGRoadTileOffsetChance = 0.7;

// FUNCTION: GAMEMD 0x005A8F00
bool MapGeneratorClass::Find_Dirt_Road_Tile(FacingType facing,Cell const &target_cell,int max_connections,IsometricTileType &tile,Cell &origin,int &link_index)
{
	int current=1;
	int initial=1;
	if(max_connections>1) {
		double roll=Sample_Truncated_Normal(2.0,0.5,2.0,max_connections);
		current=roll;
		initial=current;
	}
	while(true) {
		int tile_count=RoadTileCounts[facing][current-1];
		int *tile_list=RoadTileLibrary[facing][current-1];
		int start_index;
		if(current==2 && Random_Fraction()<RMGRoadTileOffsetChance) {
			start_index=Pick_Random_UInt(7,tile_count-1);
		} else {
			start_index=Pick_Random_UInt(0,tile_count-1);
		}
		for(int i=0;i<tile_count;i++) {
			DirtRoadTile &path=DirtRoadTiles[tile_list[(i+start_index)%tile_count]];
			int index;
			for(index=0;index<path.Count;index++) {
				DirtRoadLink connection=path.Links[index];
				if(connection.Facing==facing) {
					break;
				}
			}
			DirtRoadLink link;
			link.Offset=path.Links[index].Offset;
			Cell position=target_cell-link.Offset;
			if(Can_Place_Tile(path.ITType,position,true,true)) {
				DirtRoadLink link2;
				link2.Offset=path.Links[index].Offset;
				origin=target_cell-link2.Offset;
				tile=path.ITType;
				link_index=index;
				return true;
			}
		}
		current=(current+1)%(max_connections+1);
		if(current==0) {
			current=1;
		}
		if(current==initial) {
			tile=ISOTILE_NONE;
			origin=Cell(0,0);
			link_index=-1;
			return false;
		}
	}
}

extern int const RMGLightDistance = 8;

// FUNCTION: GAMEMD 0x005A91E0
void MapGeneratorClass::Generate_Lights(void)
{
	StructType glite = BuildingTypeClass::From_Name("GALITE");
	if (glite != STRUCT_NONE) {
		HouseClass * hptr = HouseClass::House_From_HousesType(HouseTypeClass::From_Name("Special"));
		if (hptr != NULL) {
			bool old = Debug_Map;
			Debug_Map = true;
			int i;
			for (i = 0; i < SeedData.NumPlayers; i++) {
				Cell waypoint = Scen->Get_Waypoint_Cell(i);
				int tries = 20;

				static const int _light_counts[] = {0, 0, 2, 4};
				int light_count = _light_counts[SeedData.Time];

				bool can_place = false;
				int j;
				while (tries >= 0 && !can_place) {
					double angle = Random_Fraction() * DEG_TO_RAD(360);
					can_place = true;

					for (j = 0; j < light_count; j++) {
						Coord pc = Move_Coord(Coord(waypoint), j * DEG_TO_RAD(360) / light_count + angle, RMGLightDistance * CELL_LEPTON);
						Cell place_cell = pc.As_Cell();
						if (!BuildingTypes[glite]->Legal_Placement(place_cell, hptr) || !Map.In_Radar(place_cell)) {
							can_place = false;
							break;
						}
					}

					if (can_place) {
						for (j = 0; j < light_count; j++) {
							Coord pc = Move_Coord(Coord(waypoint), j * DEG_TO_RAD(360) / light_count + angle, RMGLightDistance * CELL_LEPTON);
						Cell place_cell = pc.As_Cell();
							BuildingClass * light = new BuildingClass(BuildingTypes[glite], hptr);
							if (!light->Unlimbo(Coord(place_cell))) {
								delete light;
							}
						}
					}

					tries--;
				}
			}
			Debug_Map = old;
		}
	}
}

// FUNCTION: GAMEMD 0x005A95B0
void MapGeneratorClass::Generate_Neutral_Buildings(void)
{
	MapRegionClass * region;
	int j;
	if (SeedData.MapType == MAPTYPE_TEAM_CONTINENTS) {
		int count = Pick_Random_UInt(0, 2);
		int i = 0;
		while (i < count) {
			j = 0;
			if (MapRegionClass::MapRegions.Count() > 0) {
				do {
					region = MapRegionClass::MapRegions[j];
					MapRegionClass * same = region;
					region = same;
					if (MapRegionClass::MapRegions[j]->StartCount > 0) {
						region->Place_Neutral_Building();
					}
					j++;
				} while (j < MapRegionClass::MapRegions.Count());
			}
			i++;
		}
		return;
	}

	HouseClass * neutral = HouseClass::House_From_HousesType(HouseTypeClass::From_Name("Neutral"));
	int count = Pick_Random_UInt(0, 4);

	for (int i = 0; i < count; i++) {
		bool placed = false;
		int tries = 0;

		BuildingClass * building = new BuildingClass(Rule->NeutralTechBuildings[Pick_Random_UInt(0, Rule->NeutralTechBuildings.Count() - 1)], neutral);

		for (; !placed; ++tries) {
			if (tries >= 100) {
				break;
			}

			Cell building_cell = MapRegionClass::Pick_Random_Clear_Map_Cell();
			int height = Map[building_cell].Height;

			Cell const * list = building->Class->Occupy_List(true);
			bool ok = true;
			while (*list != REFRESH_EOL) {
				CellClass * cellptr = &Map[building_cell + *list];
				if (cellptr->Cell_Occupier() != NULL || !cellptr->Is_Tile_Clear() || cellptr->Height != height || cellptr->Land_Type() == LAND_ROCK || !Map.In_Local_Radar(cellptr) || !MapRegionClass::CellData::Is_Not_Inviolate(cellptr->CellID)) {
					ok = false;
				}
				list++;
				if (!ok) break;
			}

			if (ok) {
				if (building->Unlimbo(Coord(building_cell, 0))) {
					placed = true;
				}
			}
		}

		if (!placed) {
			if (building != NULL) {
				delete building;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005A9920
DirtRoadLink::DirtRoadLink(Cell const & cell, FacingType dir) :
	Offset(cell),
	Facing(dir)
{
}

// FUNCTION: GAMEMD 0x005A9940
DirtRoadLink::DirtRoadLink(void) :
	Offset(0, 0),
	Facing(FACING_NONE)
{
}

// FUNCTION: GAMEMD 0x005A9960
DirtRoadLink::DirtRoadLink(DirtRoadLink const & that) :
	Offset(that.Offset),
	Facing(that.Facing)
{
}

// FUNCTION: GAMEMD 0x005A9980
DirtRoadNode::DirtRoadNode(IsometricTileType road_tile, Cell const & origin, IsometricTileType cap_tile, Cell const & cap_origin, int link_index) :
	Tile(road_tile),
	Origin(origin),
	CapTile(cap_tile),
	CapOrigin(cap_origin),
	BackLinkIndex(link_index)
{
}

// FUNCTION: GAMEMD 0x005A99B0
DirtRoadNode::DirtRoadNode(void) :
	Tile(ISOTILE_NONE),
	Origin(Cell(0, 0)),
	CapTile(ISOTILE_NONE),
	CapOrigin(Cell(0, 0)),
	BackLinkIndex(-1)
{
}

// FUNCTION: GAMEMD 0x005A99F0
DirtRoadNode::DirtRoadNode(DirtRoadNode const & that) :
	Tile(that.Tile),
	Origin(that.Origin),
	CapTile(that.CapTile),
	CapOrigin(that.CapOrigin),
	BackLinkIndex(that.BackLinkIndex)
{
}

// FUNCTION: GAMEMD 0x005A9A20
DirtRoadTile::DirtRoadTile(DirtRoadLink const & link1) :
	ITType(ISOTILE_CLEAR)
{
	Count = 1;
	Links = new DirtRoadLink[1];
	Links[0] = link1;
}

// FUNCTION: GAMEMD 0x005A9A70
DirtRoadTile::DirtRoadTile(DirtRoadLink const & link1, DirtRoadLink const & link2) :
	ITType(ISOTILE_CLEAR)
{
	Count = 2;
	Links = new DirtRoadLink[2];
	Links[0] = link1;
	Links[1] = link2;
}

// FUNCTION: GAMEMD 0x005A9AE0
DirtRoadTile::DirtRoadTile(DirtRoadLink const & link1, DirtRoadLink const & link2, DirtRoadLink const & link3) :
	ITType(ISOTILE_CLEAR)
{
	Count = 3;
	Links = new DirtRoadLink[3];
	Links[0] = link1;
	Links[1] = link2;
	Links[2] = link3;
}

// FUNCTION: GAMEMD 0x005A9B60
DirtRoadTile::DirtRoadTile(DirtRoadLink const & link1, DirtRoadLink const & link2, DirtRoadLink const & link3, DirtRoadLink const & link4) :
	ITType(ISOTILE_CLEAR)
{
	Count = 4;
	Links = new DirtRoadLink[4];
	Links[0] = link1;
	Links[1] = link2;
	Links[2] = link3;
	Links[3] = link4;
}

// FUNCTION: GAMEMD 0x005A9BF0
DirtRoadTile::DirtRoadTile()
{
	Count = 0;
	Links = NULL;
}

// FUNCTION: GAMEMD 0x005A9C00
DirtRoadTile::~DirtRoadTile(void)
{
	delete Links;
	Links = NULL;
}

// SYNTHETIC: GAMEMD 0x005A9C20 SYMBOL
// _$E258
// SYNTHETIC: GAMEMD 0x005A9C40 SYMBOL
// _$E255
// SYNTHETIC: GAMEMD 0x005AC190 SYMBOL
// _$E256
DirtRoadTile DirtRoadTiles[] = {
	/* 0 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(2, 0), FACING_NE)),
	/* 1 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(1, 0), FACING_E)),
	/* 2 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(1, 1), FACING_SE)),
	/* 3 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(1, 0), FACING_SW)),
	/* 4 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(0, 0), FACING_W)),
	/* 5 */ DirtRoadTile(DirtRoadLink(Cell(1, 0), FACING_N), DirtRoadLink(Cell(1, 1), FACING_NW)),
	/* 6 */ DirtRoadTile(DirtRoadLink(Cell(1, 0), FACING_NE), DirtRoadLink(Cell(1, 1), FACING_E)),
	/* 7 */ DirtRoadTile(DirtRoadLink(Cell(1, 0), FACING_NE), DirtRoadLink(Cell(1, 1), FACING_SE)),
	/* 8 */ DirtRoadTile(DirtRoadLink(Cell(1, 0), FACING_NE), DirtRoadLink(Cell(0, 1), FACING_S)),
	/* 9 */ DirtRoadTile(DirtRoadLink(Cell(1, 0), FACING_NE), DirtRoadLink(Cell(0, 0), FACING_W)),
	/* 10 */ DirtRoadTile(DirtRoadLink(Cell(2, 0), FACING_NE), DirtRoadLink(Cell(1, 1), FACING_NW)),
	/* 11 */ DirtRoadTile(DirtRoadLink(Cell(2, 0), FACING_NE), DirtRoadLink(Cell(0, 0), FACING_N)),
	/* 12 */ DirtRoadTile(DirtRoadLink(Cell(1, 0), FACING_E), DirtRoadLink(Cell(1, 2), FACING_SE)),
	/* 13 */ DirtRoadTile(DirtRoadLink(Cell(1, 0), FACING_E), DirtRoadLink(Cell(0, 1), FACING_S)),
	/* 14 */ DirtRoadTile(DirtRoadLink(Cell(1, 0), FACING_E), DirtRoadLink(Cell(1, 0), FACING_SW)),
	/* 15 */ DirtRoadTile(DirtRoadLink(Cell(1, 0), FACING_E), DirtRoadLink(Cell(1, 1), FACING_NW)),
	/* 16 */ DirtRoadTile(DirtRoadLink(Cell(2, 1), FACING_SE), DirtRoadLink(Cell(0, 1), FACING_S)),
	/* 17 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_SE), DirtRoadLink(Cell(1, 0), FACING_SW)),
	/* 18 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_SE), DirtRoadLink(Cell(0, 0), FACING_W)),
	/* 19 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_S), DirtRoadLink(Cell(1, 0), FACING_SW)),
	/* 20 */ DirtRoadTile(DirtRoadLink(Cell(0, 1), FACING_S), DirtRoadLink(Cell(0, 0), FACING_W)),
	/* 21 */ DirtRoadTile(DirtRoadLink(Cell(0, 1), FACING_S), DirtRoadLink(Cell(1, 1), FACING_NW)),
	/* 22 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_SW), DirtRoadLink(Cell(1, 1), FACING_NW)),
	/* 23 */ DirtRoadTile(DirtRoadLink(Cell(0, 1), FACING_W), DirtRoadLink(Cell(1, 1), FACING_NW)),
	/* 24 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(1, 0), FACING_E), DirtRoadLink(Cell(0, 1), FACING_S)),
	/* 25 */ DirtRoadTile(DirtRoadLink(Cell(1, 0), FACING_E), DirtRoadLink(Cell(0, 1), FACING_S), DirtRoadLink(Cell(0, 0), FACING_W)),
	/* 26 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(0, 1), FACING_S), DirtRoadLink(Cell(0, 0), FACING_W)),
	/* 27 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(1, 0), FACING_E), DirtRoadLink(Cell(0, 0), FACING_W)),
	/* 28 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(1, 0), FACING_E), DirtRoadLink(Cell(0, 1), FACING_S), DirtRoadLink(Cell(0, 0), FACING_W)),
	/* 29 */ DirtRoadTile(DirtRoadLink(Cell(2, 0), FACING_NE), DirtRoadLink(Cell(2, 2), FACING_SE), DirtRoadLink(Cell(1, 1), FACING_SW)),
	/* 30 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_NW), DirtRoadLink(Cell(1, 1), FACING_SW), DirtRoadLink(Cell(2, 2), FACING_SE)),
	/* 31 */ DirtRoadTile(DirtRoadLink(Cell(2, 0), FACING_NE), DirtRoadLink(Cell(1, 1), FACING_NW), DirtRoadLink(Cell(1, 1), FACING_SW)),
	/* 32 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_NW), DirtRoadLink(Cell(2, 0), FACING_NE), DirtRoadLink(Cell(2, 2), FACING_SE)),
	/* 33 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_NW), DirtRoadLink(Cell(1, 1), FACING_SW), DirtRoadLink(Cell(2, 0), FACING_NE), DirtRoadLink(Cell(2, 2), FACING_SE)),
	/* 34 */ DirtRoadTile(DirtRoadLink(Cell(3, 0), FACING_NE), DirtRoadLink(Cell(3, 2), FACING_E), DirtRoadLink(Cell(0, 2), FACING_W)),
	/* 35 */ DirtRoadTile(DirtRoadLink(Cell(3, 0), FACING_NE), DirtRoadLink(Cell(1, 2), FACING_SW)),
	/* 36 */ DirtRoadTile(DirtRoadLink(Cell(3, 0), FACING_NE), DirtRoadLink(Cell(1, 2), FACING_SW)),
	/* 37 */ DirtRoadTile(DirtRoadLink(Cell(3, 0), FACING_NE), DirtRoadLink(Cell(1, 2), FACING_SW)),
	/* 38 */ DirtRoadTile(DirtRoadLink(Cell(3, 0), FACING_NE), DirtRoadLink(Cell(1, 2), FACING_SW)),
	/* 39 */ DirtRoadTile(DirtRoadLink(Cell(2, 0), FACING_NE), DirtRoadLink(Cell(1, 1), FACING_SW)),
	/* 40 */ DirtRoadTile(DirtRoadLink(Cell(1, 0), FACING_NE), DirtRoadLink(Cell(1, 0), FACING_SW)),
	/* 41 */ DirtRoadTile(DirtRoadLink(Cell(1, 0), FACING_NE), DirtRoadLink(Cell(1, 0), FACING_SW)),
	/* 42 */ DirtRoadTile(DirtRoadLink(Cell(1, 2), FACING_SW)),
	/* 43 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_SW)),
	/* 44 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_SW)),
	/* 45 */ DirtRoadTile(DirtRoadLink(Cell(3, 0), FACING_NE)),
	/* 46 */ DirtRoadTile(DirtRoadLink(Cell(2, 0), FACING_NE)),
	/* 47 */ DirtRoadTile(DirtRoadLink(Cell(2, 0), FACING_NE)),
	/* 48 */ DirtRoadTile(DirtRoadLink(Cell(4, 0), FACING_NE), DirtRoadLink(Cell(1, 1), FACING_SW)),
	/* 49 */ DirtRoadTile(DirtRoadLink(Cell(2, 0), FACING_NE), DirtRoadLink(Cell(1, 3), FACING_SW)),
	/* 50 */ DirtRoadTile(),
	/* 51 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_W), DirtRoadLink(Cell(3, 0), FACING_E)),
	/* 52 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_W), DirtRoadLink(Cell(3, 0), FACING_E)),
	/* 53 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_W), DirtRoadLink(Cell(3, 0), FACING_E)),
	/* 54 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_W), DirtRoadLink(Cell(3, 0), FACING_E)),
	/* 55 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_W), DirtRoadLink(Cell(2, 0), FACING_E)),
	/* 56 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_W), DirtRoadLink(Cell(1, 0), FACING_E)),
	/* 57 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_W), DirtRoadLink(Cell(0, 0), FACING_E)),
	/* 58 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_W), DirtRoadLink(Cell(0, 0), FACING_E)),
	/* 59 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_W)),
	/* 60 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_W)),
	/* 61 */ DirtRoadTile(DirtRoadLink(Cell(0, 1), FACING_W)),
	/* 62 */ DirtRoadTile(DirtRoadLink(Cell(2, 0), FACING_E)),
	/* 63 */ DirtRoadTile(DirtRoadLink(Cell(1, 0), FACING_E)),
	/* 64 */ DirtRoadTile(DirtRoadLink(Cell(1, 0), FACING_E)),
	/* 65 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_W), DirtRoadLink(Cell(3, 1), FACING_E)),
	/* 66 */ DirtRoadTile(DirtRoadLink(Cell(0, 1), FACING_W), DirtRoadLink(Cell(3, 0), FACING_E)),
	/* 67 */ DirtRoadTile(),
	/* 68 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_NW), DirtRoadLink(Cell(3, 3), FACING_SE)),
	/* 69 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_NW), DirtRoadLink(Cell(3, 3), FACING_SE)),
	/* 70 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_NW), DirtRoadLink(Cell(3, 3), FACING_SE)),
	/* 71 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_NW), DirtRoadLink(Cell(3, 3), FACING_SE)),
	/* 72 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_NW), DirtRoadLink(Cell(2, 2), FACING_SE)),
	/* 73 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_NW), DirtRoadLink(Cell(1, 1), FACING_SE)),
	/* 74 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_NW), DirtRoadLink(Cell(1, 1), FACING_SE)),
	/* 75 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_NW)),
	/* 76 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_NW)),
	/* 77 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_NW)),
	/* 78 */ DirtRoadTile(DirtRoadLink(Cell(3, 3), FACING_SE)),
	/* 79 */ DirtRoadTile(DirtRoadLink(Cell(1, 2), FACING_SE)),
	/* 80 */ DirtRoadTile(DirtRoadLink(Cell(2, 2), FACING_SE)),
	/* 81 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_NW), DirtRoadLink(Cell(4, 2), FACING_SE)),
	/* 82 */ DirtRoadTile(DirtRoadLink(Cell(1, 1), FACING_NW), DirtRoadLink(Cell(2, 4), FACING_SE)),
	/* 83 */ DirtRoadTile(),
	/* 84 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(0, 3), FACING_S)),
	/* 85 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(0, 3), FACING_S)),
	/* 86 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(0, 3), FACING_S)),
	/* 87 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(0, 3), FACING_S)),
	/* 88 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(0, 2), FACING_S)),
	/* 89 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(0, 1), FACING_S)),
	/* 90 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(0, 0), FACING_S)),
	/* 91 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(0, 0), FACING_S)),
	/* 92 */ DirtRoadTile(DirtRoadLink(Cell(0, 3), FACING_S)),
	/* 93 */ DirtRoadTile(DirtRoadLink(Cell(0, 2), FACING_S)),
	/* 94 */ DirtRoadTile(DirtRoadLink(Cell(0, 2), FACING_S)),
	/* 95 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N)),
	/* 96 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N)),
	/* 97 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N)),
	/* 98 */ DirtRoadTile(DirtRoadLink(Cell(1, 0), FACING_N), DirtRoadLink(Cell(0, 3), FACING_S)),
	/* 99 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(1, 3), FACING_S)),
	/* 100 */ DirtRoadTile(),
	/* 101 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_W), DirtRoadLink(Cell(0, 0), FACING_E)),
	/* 102 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_W), DirtRoadLink(Cell(0, 0), FACING_E)),
	/* 103 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(0, 0), FACING_S)),
	/* 104 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(0, 0), FACING_S)),
	/* 105 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_W), DirtRoadLink(Cell(0, 0), FACING_E)),
	/* 106 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_W), DirtRoadLink(Cell(0, 0), FACING_E)),
	/* 107 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(0, 0), FACING_S)),
	/* 108 */ DirtRoadTile(DirtRoadLink(Cell(0, 0), FACING_N), DirtRoadLink(Cell(0, 0), FACING_S))
};

// FUNCTION: GAMEMD 0x005AC1C0
int Dirt_Road_Tile_Index(IsometricTileType ittype)
{
	if (ittype >= IsometricTileTypeClass::DirtRoadCurve && ittype < IsometricTileTypeClass::DirtRoadCurve + DIRT_ROAD_TILE_TOTAL) {
		return(ittype - IsometricTileTypeClass::DirtRoadCurve);
	}
	if (ittype < IsometricTileTypeClass::DirtRoadSlopes || ittype >= IsometricTileTypeClass::DirtRoadSlopes + DIRT_ROAD_SLOPES_COUNT) {
		return(0);
	}
	return(ittype - IsometricTileTypeClass::DirtRoadSlopes + DIRT_ROAD_TILE_TOTAL);
}

// FUNCTION: GAMEMD 0x005AC1F0
void Init_Dirt_Roads(void)
{
	int i;
	for (i = 0; i < DIRT_ROAD_TILE_TOTAL; i++) {
		DirtRoadTiles[i].ITType = IsometricTileType(IsometricTileTypeClass::DirtRoadCurve + i);
	}
	for (i = 0; i < FACING_COUNT; i++) {
		DirtRoadTiles[i + DIRT_ROAD_TILE_TOTAL].ITType = IsometricTileType(IsometricTileTypeClass::DirtRoadSlopes + i);
	}
}

// FUNCTION: GAMEMD 0x005AC230
// My_In_Radar

// SYNTHETIC: GAMEMD 0x005AC270
// ??_GMapSeedClass@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x005AC340
// ??_G?$PriorityQueueClass@UCellNode@@@@QAEPAXI@Z

// TEMPLATE: GAMEMD 0x005AC370
// ??9?$TPoint2D@F@@QBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x005AC3A0
// ?Clear@?$DynamicVectorClass@PAVMapRegionClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005AC3D0
// ?ID@?$DynamicVectorClass@PAVMapRegionClass@@@@UAEHPBQAVMapRegionClass@@@Z
// TEMPLATE: GAMEMD 0x005AC3F0
// ?GetItem@?$VectorClass@PAVMapRegionClass@@@@UBEPAVMapRegionClass@@H@Z

// TEMPLATE: GAMEMD 0x005AC400
// ??0?$TypeList@PBVBuildingTypeClass@@@@QAE@XZ

// TEMPLATE: GAMEMD 0x005AC430
// ??4?$DynamicVectorClass@PBVBuildingTypeClass@@@@QAEAAV0@ABV0@@Z

// TEMPLATE: GAMEMD 0x005AC4C0
// ?Clear@?$DynamicVectorClass@PAU_WIN32_FIND_DATAA@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005AC4F0
// ?ID@?$DynamicVectorClass@PAU_WIN32_FIND_DATAA@@@@UAEHPBQAU_WIN32_FIND_DATAA@@@Z
// TEMPLATE: GAMEMD 0x005AC510
// ?GetItem@?$VectorClass@PAU_WIN32_FIND_DATAA@@@@UBEPAU_WIN32_FIND_DATAA@@H@Z

// TEMPLATE: GAMEMD 0x005AC520
// ?Clear@?$DynamicVectorClass@V?$TRect@H@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005AC550
// ?ID@?$DynamicVectorClass@V?$TRect@H@@@@UAEHPBV?$TRect@H@@@Z
// TEMPLATE: GAMEMD 0x005AC570
// ?GetItem@?$VectorClass@V?$TRect@H@@@@UBE?AV?$TRect@H@@H@Z

// TEMPLATE: GAMEMD 0x005AC5A0
// ?Clear@?$DynamicVectorClass@PAVCellClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005AC5D0
// ?ID@?$DynamicVectorClass@PAVCellClass@@@@UAEHPBQAVCellClass@@@Z

// TEMPLATE: GAMEMD 0x005AC5F0
// ?Clear@?$DynamicVectorClass@N@@UAEXXZ
// TEMPLATE: GAMEMD 0x005AC620
// ?ID@?$DynamicVectorClass@N@@UAEHPBN@Z
// TEMPLATE: GAMEMD 0x005AC640
// ?GetItem@?$VectorClass@N@@UBENH@Z

// SYNTHETIC: GAMEMD 0x005AC650
// ??_G?$TypeList@PBVBuildingTypeClass@@@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x005AC6A0
// ??8?$VectorClass@PAVMapRegionClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x005AC6E0
// ?Resize@?$VectorClass@PAVMapRegionClass@@@@UAE_NHPBQAVMapRegionClass@@@Z
// TEMPLATE: GAMEMD 0x005AC790
// ?Clear@?$VectorClass@PAVMapRegionClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005AC7C0
// ?ID@?$VectorClass@PAVMapRegionClass@@@@UAEHABQAVMapRegionClass@@@Z
// TEMPLATE: GAMEMD 0x005AC800
// ?ID@?$VectorClass@PAVMapRegionClass@@@@UAEHPBQAVMapRegionClass@@@Z

// TEMPLATE: GAMEMD 0x005AC820
// ?Resize@?$DynamicVectorClass@PAVMapRegionClass@@@@UAE_NHPBQAVMapRegionClass@@@Z
// TEMPLATE: GAMEMD 0x005AC8D0
// ?ID@?$DynamicVectorClass@PAVMapRegionClass@@@@UAEHABQAVMapRegionClass@@@Z
// TEMPLATE: GAMEMD 0x005AC900
// ??0?$DynamicVectorClass@PBVBuildingTypeClass@@@@QAE@IPBQBVBuildingTypeClass@@@Z
// TEMPLATE: GAMEMD 0x005AC960
// ?Extract_Min@?$PriorityQueueClass@UCellNode@@@@QAEPAUCellNode@@XZ
// TEMPLATE: GAMEMD 0x005ACA60
// ??8?$VectorClass@PAU_WIN32_FIND_DATAA@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x005ACAA0
// ?Resize@?$VectorClass@PAU_WIN32_FIND_DATAA@@@@UAE_NHPBQAU_WIN32_FIND_DATAA@@@Z
// TEMPLATE: GAMEMD 0x005ACB50
// ?Clear@?$VectorClass@PAU_WIN32_FIND_DATAA@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005ACB80
// ?ID@?$VectorClass@PAU_WIN32_FIND_DATAA@@@@UAEHABQAU_WIN32_FIND_DATAA@@@Z
// TEMPLATE: GAMEMD 0x005ACBC0
// ?ID@?$VectorClass@PAU_WIN32_FIND_DATAA@@@@UAEHPBQAU_WIN32_FIND_DATAA@@@Z
// TEMPLATE: GAMEMD 0x005ACBE0
// ?Resize@?$DynamicVectorClass@PAU_WIN32_FIND_DATAA@@@@UAE_NHPBQAU_WIN32_FIND_DATAA@@@Z
// TEMPLATE: GAMEMD 0x005ACC90
// ?ID@?$DynamicVectorClass@PAU_WIN32_FIND_DATAA@@@@UAEHABQAU_WIN32_FIND_DATAA@@@Z

// TEMPLATE: GAMEMD 0x005ACCC0
// ??8?$VectorClass@V?$TRect@H@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x005ACD30
// ?Resize@?$VectorClass@V?$TRect@H@@@@UAE_NHPBV?$TRect@H@@@Z
// TEMPLATE: GAMEMD 0x005ACE20
// ?Clear@?$VectorClass@V?$TRect@H@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005ACE50
// ?ID@?$VectorClass@V?$TRect@H@@@@UAEHABV?$TRect@H@@@Z
// TEMPLATE: GAMEMD 0x005ACEB0
// ?ID@?$VectorClass@V?$TRect@H@@@@UAEHPBV?$TRect@H@@@Z
// TEMPLATE: GAMEMD 0x005ACED0
// ?Resize@?$DynamicVectorClass@V?$TRect@H@@@@UAE_NHPBV?$TRect@H@@@Z
// TEMPLATE: GAMEMD 0x005ACFC0
// ?ID@?$DynamicVectorClass@V?$TRect@H@@@@UAEHABV?$TRect@H@@@Z

// TEMPLATE: GAMEMD 0x005AD010
// ?Resize@?$DynamicVectorClass@PAVCellClass@@@@UAE_NHPBQAVCellClass@@@Z
// TEMPLATE: GAMEMD 0x005AD0C0
// ?ID@?$DynamicVectorClass@PAVCellClass@@@@UAEHABQAVCellClass@@@Z
// TEMPLATE: GAMEMD 0x005AD0F0
// ??8?$VectorClass@N@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x005AD130
// ?Resize@?$VectorClass@N@@UAE_NHPBN@Z
// TEMPLATE: GAMEMD 0x005AD1F0
// ?Clear@?$VectorClass@N@@UAEXXZ
// TEMPLATE: GAMEMD 0x005AD220
// ?ID@?$VectorClass@N@@UAEHABN@Z
// TEMPLATE: GAMEMD 0x005AD270
// ?ID@?$VectorClass@N@@UAEHPBN@Z
// TEMPLATE: GAMEMD 0x005AD290
// ?Resize@?$DynamicVectorClass@N@@UAE_NHPBN@Z
// TEMPLATE: GAMEMD 0x005AD350
// ?ID@?$DynamicVectorClass@N@@UAEHABN@Z
// SYNTHETIC: GAMEMD 0x005AD390
// ??_G?$VectorClass@PAVMapRegionClass@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005AD3E0
// ??_G?$DynamicVectorClass@PAVMapRegionClass@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005AD430
// ??_G?$VectorClass@PAU_WIN32_FIND_DATAA@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005AD480
// ??_G?$DynamicVectorClass@PAU_WIN32_FIND_DATAA@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005AD4D0
// ??_G?$VectorClass@V?$TRect@H@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005AD520
// ??_G?$DynamicVectorClass@V?$TRect@H@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005AD570
// ??_G?$DynamicVectorClass@PAVCellClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x005AD5C0
// ??_G?$VectorClass@N@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005AD610
// ??_G?$DynamicVectorClass@N@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x005AD660
// ??0?$TypeList@PBVBuildingTypeClass@@@@QAE@ABV0@@Z

// TEMPLATE: GAMEMD 0x005AD6F0
// ??0?$VectorClass@PAD@@QAE@HPBQAD@Z

// TEMPLATE: GAMEMD 0x005AD740
// ??0?$VectorClass@PAVMapRegionClass@@@@QAE@HPBQAVMapRegionClass@@@Z
// TEMPLATE: GAMEMD 0x005AD790
// ?Delete_Index@?$DynamicVectorClass@PAVMapRegionClass@@@@QAE_NH@Z

// TEMPLATE: GAMEMD 0x005AD7D0
// ?Add@?$DynamicVectorClass@PBVBuildingTypeClass@@@@QAE_NABQBVBuildingTypeClass@@@Z

// TEMPLATE: GAMEMD 0x005AD820
// ??0?$VectorClass@PAVCellClass@@@@QAE@HPBQAVCellClass@@@Z

// TEMPLATE: GAMEMD 0x005AD870
// ?Heapify@?$PriorityQueueClass@UCellNode@@@@QAEXH@Z

// TEMPLATE: GAMEMD 0x005AD930
// ?Increase_Table_Size@?$IndexClass@HPAVMapRegionClass@@@@AAE_NH@Z
// TEMPLATE: GAMEMD 0x005AD9C0
// ?search_compfunc@?$IndexClass@HPAVMapRegionClass@@@@CAHPBX0@Z

// TEMPLATE: GAMEMD 0x005AD9F0
// ??0?$VectorClass@PAU_WIN32_FIND_DATAA@@@@QAE@HPBQAU_WIN32_FIND_DATAA@@@Z

// TEMPLATE: GAMEMD 0x005ADA40
// ??0?$VectorClass@V?$TRect@H@@@@QAE@HPBV?$TRect@H@@@Z

// TEMPLATE: GAMEMD 0x005ADAB0
// ??0?$VectorClass@N@@QAE@HPBN@Z



// SYNTHETIC: GAMEMD 0x005AC290
// ??_GMapRegionClass@@QAEPAXI@Z

int MapSeedAccessibilityMin[MAPTYPE_COUNT] = {0, 0, 0, 0, 0};

// Unused minimum table; the maximum tables have the same five-int gap.
int DAT_00ABED2C[MAPTYPE_COUNT] = {0, 0, 0, 0, 0};

int MapSeedCitiesMin[MAPTYPE_COUNT] = {0, 0, 0, 0, 0};
