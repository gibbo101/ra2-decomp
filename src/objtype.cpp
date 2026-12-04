// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "geometry.h"
#include "objtype.h"
#include "sun.h"
#include "_mixfile.h"
#include "_rules.h"
#include "_theater.h"
#include "aircraft.h"
#include "airctype.h"
#include "building.h"
#include "builtype.h"
#include "ccfile.h"
#include "coord.h"
#include "globals.h"
#include "house.h"
#include "mixfile.h"
#include "rules.h"
#include "scenario.h"
#include "shapeset.h"
#include "unittype.h"
#include "vector.h"
#include "voc.h"
#include "rawfile.h"
#include "data.h"
#include "techtype.h"
#include "msanim.h"

// SYNTHETIC: GAMEMD 0x005F6DE0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x005F6E10 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x005F6E30 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x005F6E50 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x005F6E70 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x005F6E90 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x005F6EB0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x005F6EF0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x005F6F20 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x005F6F50 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x005F6F80 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x005F6F90 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x005F6FB0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x005F6FD0 SYMBOL
// _$E41

extern char DAT_00889F64[];
extern int DAT_00AC1474;

extern bool DAT_00AC1488;
extern bool DAT_00AC1489;
extern bool DAT_00AC148A;
extern bool DAT_00AC148B;

struct FileSystem {
	static void const * LoadFile(char const * name, bool flag);
};

// SYNTHETIC: GAMEMD 0x005F6FF0 SYMBOL
// _$E97
// SYNTHETIC: GAMEMD 0x005F7030 SYMBOL
// _$E94
DynamicVectorClass<ObjectTypeClass *> ObjectTypeClass::ObjectTypes;

// FUNCTION: GAMEMD 0x005F7090
ObjectTypeClass::ObjectTypeClass(char const * ininame) :
	BASECLASS(ininame),
	RadialColor(0, 0, 0),
	Armor(ARMOR_NONE),
	MaxStrength(0),
	ImageData(NULL),
	ImageAllocated(false),
	AlphaImageData(NULL),
	NoSpawnAlt(false),
	MaxSize(0),
	CrushSound(VOC_NONE),
	AmbientSound(-1),
	GraphicName(),
	AlternateArcticArt(false),
	ArcticArtInUse(false),
	AlphaGraphicName(),
	IsTheater(false),
	IsCrushable(false),
	IsBombable(true),
	IsStealthy(false),
	IsSelectable(true),
	IsLegalTarget(true),
	IsInsignificant(false),
	IsImmune(false),
	IsSentient(false),
	IsFootprint(true),
	IsVoxel(false),
	IsNewTheater(false),
	IsHasRadialIndicator(false),
	IsIgnoresFirestorm(false),
	UseLineTrail(false),
	LineTrailColor(128, 128, 128),
	LineTrailColorDecrement(16)
{
	GraphicName = IniName;
	TStringID<24> alpha = TStringID<24>(DAT_00889F64);
	AlphaGraphicName = alpha;
	ObjectTypes.Add(this);
}

// FUNCTION: GAMEMD 0x005F7320
ObjectTypeClass::ObjectTypeClass(NoInitClass const & x) :
	BASECLASS(x),
	RadialColor(x),
	GraphicName(x),
	AlphaGraphicName(x),
	Voxel(x),
	AuxVoxel(x),
	AuxVoxel2(x),
	LineTrailColor(x),
	ImageData(NULL)
{
}

// FUNCTION: GAMEMD 0x005F7400
ObjectTypeClass::~ObjectTypeClass(void)
{
	ObjectTypes.Delete(this);
	if (ImageAllocated && ImageData != NULL) {
		delete [] (char *)ImageData;
		ImageData = NULL;
		ImageAllocated = false;
	}
	Free_Voxels();
}

// FUNCTION: GAMEMD 0x005F75B0
int ObjectTypeClass::Max_Pips(void) const
{
	return(0);
}

// FUNCTION: GAMEMD 0x005F75C0
Point3D ObjectTypeClass::Pixel_Dimensions(void) const
{
	return(Point3D(10, 10, 10));
}

// FUNCTION: GAMEMD 0x005F75E0
Point3D ObjectTypeClass::Lepton_Dimensions(void) const
{
	return(Point3D(CELL_LEPTON_W, CELL_LEPTON_H, 2 * DAT_00AC1474));
}

// FUNCTION: GAMEMD 0x005F7610
int ObjectTypeClass::Cost_Of(HouseClass * house) const
{
	return(0);
}

// FUNCTION: GAMEMD 0x005F7620
int ObjectTypeClass::Time_To_Build(void) const
{
	return(0);
}

// FUNCTION: GAMEMD 0x005F7630
void const * ObjectTypeClass::Get_Cameo_Data(void) const
{
	return(NULL);
}

// FUNCTION: GAMEMD 0x005F7640
Cell const * ObjectTypeClass::Occupy_List(bool) const
{
	static Cell const _list[] = {Cell(0, 0), REFRESH_EOL};
	return(_list);
}

// SYNTHETIC: GAMEMD 0x005F76A0 SYMBOL
// _$E100

// FUNCTION: GAMEMD 0x005F76B0
void FUN_005F76B0(void)
{
	if (ObjectTypeClass::SelectShapes == NULL) {
		RawFileClass file("PIPBRD.SHP");
		ObjectTypeClass::SelectShapes = Load_Alloc_Data(file);
		DAT_00AC1488 = ObjectTypeClass::SelectShapes != NULL;
		if (ObjectTypeClass::SelectShapes == NULL) {
			ObjectTypeClass::SelectShapes = FileSystem::LoadFile("PIPBRD.SHP", false);
		}
	}
	if (ObjectTypeClass::PipShapes == NULL) {
		RawFileClass file("PIPS.SHP");
		ObjectTypeClass::PipShapes = Load_Alloc_Data(file);
		DAT_00AC1489 = ObjectTypeClass::PipShapes != NULL;
		if (ObjectTypeClass::PipShapes == NULL) {
			ObjectTypeClass::PipShapes = FileSystem::LoadFile("PIPS.SHP", false);
		}
	}
	if (ObjectTypeClass::Pip2Shapes == NULL) {
		RawFileClass file("PIPS2.SHP");
		ObjectTypeClass::Pip2Shapes = Load_Alloc_Data(file);
		DAT_00AC148A = ObjectTypeClass::Pip2Shapes != NULL;
		if (ObjectTypeClass::Pip2Shapes == NULL) {
			ObjectTypeClass::Pip2Shapes = FileSystem::LoadFile("PIPS2.SHP", false);
		}
	}
	if (ObjectTypeClass::TalkBubbleShapes == NULL) {
		RawFileClass file("TALKBUBL.SHP");
		ObjectTypeClass::TalkBubbleShapes = Load_Alloc_Data(file);
		DAT_00AC148B = ObjectTypeClass::TalkBubbleShapes != NULL;
		if (ObjectTypeClass::TalkBubbleShapes == NULL) {
			ObjectTypeClass::TalkBubbleShapes = FileSystem::LoadFile("TALKBUBL.SHP", false);
		}
	}
}

// FUNCTION: GAMEMD 0x005F77F0
void FUN_005F77F0(void)
{
	if (DAT_00AC1488) {
		delete [] (SHPReference *)ObjectTypeClass::SelectShapes;
		DAT_00AC1488 = false;
	}
	if (DAT_00AC1489) {
		delete [] (SHPReference *)ObjectTypeClass::PipShapes;
		DAT_00AC1489 = false;
	}
	if (DAT_00AC148A) {
		delete [] (SHPReference *)ObjectTypeClass::Pip2Shapes;
		DAT_00AC148A = false;
	}
	if (DAT_00AC148B) {
		delete [] (SHPReference *)ObjectTypeClass::TalkBubbleShapes;
		DAT_00AC148B = false;
	}
}

// FUNCTION: GAMEMD 0x005F7900
BuildingClass * ObjectTypeClass::Who_Can_Build_Me(bool intheory, bool needsnopower, bool legal, HouseClass * house) const
{
	BuildingClass * freebuilding = NULL;
	int ownable = Get_Ownable();

	int count = house->Buildings.Count();
	for (int index = 0; index < count; index++) {
		BuildingClass * building = house->Buildings[index];

		if (!building->IsInLimbo &&
			building->Class->ToBuild == RTTI &&
			(!needsnopower || building->IsOn) &&
			building->Mission != MISSION_DECONSTRUCTION && building->MissionQueue != MISSION_DECONSTRUCTION &&
			(!legal || building->House->Can_Build(this, true, true) > 0) &&
			(building->Class->Get_Ownable() & ownable)) {

			if (!intheory && building->HasAnyLink() && RTTI == RTTI_AIRCRAFTTYPE) {
				if (RTTI == RTTI_AIRCRAFTTYPE && building->HasFreeLink()) {
					if (building->IsLeader) return(building);
					freebuilding = building;
				}
			} else {
				if (RTTI == RTTI_UNITTYPE && ((TechnoTypeClass const *)this)->Naval) {
					if (building->Class->Naval) {
						if (building->IsLeader) return(building);
						goto leader;
					}
				} else {
					if (!building->Class->Naval) {
						leader:
						if (building->IsLeader) return(building);
						freebuilding = building;
					}
				}
			}
		}
	}
	if (freebuilding != NULL) {
		return(freebuilding);
	}
	return(NULL);
}

// FUNCTION: GAMEMD 0x005F7A90
bool ObjectTypeClass::Fetch_Charger_Turret(char const * graphic, int index)
{
	char buffer[256];
	char name[260];

	if (index == 0) {
		sprintf(buffer, "%sTUR", graphic);
	} else {
		sprintf(buffer, "%sTUR%d", graphic, index);
	}
	_makepath(name, NULL, NULL, buffer, ".VXL");
	CCFileClass vxl(name);
	if (!vxl.Is_Available()) {
		return(false);
	}

	if (ChargerTurrets[index].VoxLib != NULL) {
		delete ChargerTurrets[index].VoxLib;
		ChargerTurrets[index].VoxLib = NULL;
	}
	bool voxok = false;
	ChargerTurrets[index].VoxLib = new VoxelLibrary(vxl);
	if (ChargerTurrets[index].VoxLib != NULL && !ChargerTurrets[index].VoxLib->Load_Failed()) {
		voxok = true;
	}

	if (index == 0) {
		sprintf(buffer, "%sTUR", graphic);
	} else {
		sprintf(buffer, "%sTUR%d", graphic, index);
	}
	_makepath(name, NULL, NULL, buffer, ".HVA");
	CCFileClass hva(name);

	if (ChargerTurrets[index].MotLib != NULL) {
		delete ChargerTurrets[index].MotLib;
		ChargerTurrets[index].MotLib = NULL;
	}
	bool motok = false;
	ChargerTurrets[index].MotLib = new MotionLibrary(hva);
	if (ChargerTurrets[index].MotLib != NULL && !ChargerTurrets[index].MotLib->Load_Failed()) {
		motok = true;
	}

	if (voxok && motok) {
		ChargerTurrets[index].MotLib->Scale(ChargerTurrets[index].VoxLib->Get_Layer_Info(0, 0).Scale);
		return(true);
	}
	if (ChargerTurrets[index].VoxLib != NULL) {
		delete ChargerTurrets[index].VoxLib;
		ChargerTurrets[index].VoxLib = NULL;
	}
	if (ChargerTurrets[index].MotLib != NULL) {
		delete ChargerTurrets[index].MotLib;
		ChargerTurrets[index].MotLib = NULL;
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005F7DB0
bool ObjectTypeClass::Fetch_Charger_Barrel(char const * graphic, int index)
{
	char buffer[256];
	char name[260];

	if (index == 0) {
		sprintf(buffer, "%sBARL", graphic);
	} else {
		sprintf(buffer, "%sBARL%d", graphic, index);
	}
	_makepath(name, NULL, NULL, buffer, ".VXL");
	CCFileClass vxl(name);
	if (!vxl.Is_Available()) {
		return(true);
	}

	bool voxok = false;
	ChargerBarrels[index].VoxLib = new VoxelLibrary(vxl);
	if (ChargerBarrels[index].VoxLib != NULL && !ChargerBarrels[index].VoxLib->Load_Failed()) {
		voxok = true;
	}

	if (index == 0) {
		sprintf(buffer, "%sBARL", graphic);
	} else {
		sprintf(buffer, "%sBARL%d", graphic, index);
	}
	_makepath(name, NULL, NULL, buffer, ".HVA");
	CCFileClass hva(name);

	bool motok = false;
	ChargerBarrels[index].MotLib = new MotionLibrary(hva);
	if (ChargerBarrels[index].MotLib != NULL && !ChargerBarrels[index].MotLib->Load_Failed()) {
		motok = true;
	}

	if (voxok && motok) {
		ChargerBarrels[index].MotLib->Scale(ChargerBarrels[index].VoxLib->Get_Layer_Info(0, 0).Scale);
		return(true);
	}
	delete ChargerBarrels[index].VoxLib;
	delete ChargerBarrels[index].MotLib;
	return(false);
}

// FUNCTION: GAMEMD 0x005F8080
void ObjectTypeClass::Free_Voxels(void)
{
	for (int index = 0; index < 18; index++) {
		if (ChargerTurrets[index].VoxLib != NULL) {
			delete ChargerTurrets[index].VoxLib;
			ChargerTurrets[index].VoxLib = NULL;
		}
		if (ChargerTurrets[index].MotLib != NULL) {
			delete ChargerTurrets[index].MotLib;
			ChargerTurrets[index].MotLib = NULL;
		}
		if (ChargerBarrels[index].VoxLib != NULL) {
			delete ChargerBarrels[index].VoxLib;
			ChargerBarrels[index].VoxLib = NULL;
		}
		if (ChargerBarrels[index].MotLib != NULL) {
			delete ChargerBarrels[index].MotLib;
			ChargerBarrels[index].MotLib = NULL;
		}
	}
}

// FUNCTION: GAMEMD 0x005F8110
void ObjectTypeClass::Fetch_Voxel_Image(void)
{
	char buffer[256];
	char name[260];

	bool failed = false;

	_makepath(name, 0, 0, (const char *)GraphicName, ".VXL");
	CCFileClass vxl(name);

	if (vxl.Is_Available()) {
		delete Voxel.VoxLib;
		Voxel.VoxLib = new VoxelLibrary(vxl);
		if (Voxel.VoxLib == NULL || Voxel.VoxLib->Load_Failed()) {
			failed = true;
		}
		_makepath(name, 0, 0, (const char *)GraphicName, ".HVA");
		CCFileClass hva(name);
		delete Voxel.MotLib;
		Voxel.MotLib = new MotionLibrary(hva);
		if (Voxel.MotLib == NULL || Voxel.MotLib->Load_Failed()) {
			failed = true;
		} else {
			Voxel.MotLib->Scale(Voxel.VoxLib->Get_Layer_Info(0, 0).Scale);
		}
	} else {
		failed = true;
	}

	TechnoTypeClass * ttype = (TechnoTypeClass *)this;
	UnitTypeClass * utype = (UnitTypeClass *)this;

	if (RTTI == RTTI_UNITTYPE && !ttype->IsTurretEquipped) {
		if (strcmp((const char *)IniName, "APC") == 0) {
		sprintf(buffer, "%sW", (const char *)GraphicName);
		_makepath(name, 0, 0, buffer, ".VXL");
		CCFileClass wvxl(name);

		if (wvxl.Is_Available()) {
			delete AuxVoxel.VoxLib;
			AuxVoxel.VoxLib = new VoxelLibrary(wvxl);
			if (AuxVoxel.VoxLib == NULL || AuxVoxel.VoxLib->Load_Failed()) {
				failed = true;
			}
			sprintf(buffer, "%sW", (const char *)GraphicName);
			_makepath(name, 0, 0, buffer, ".HVA");
			CCFileClass whva(name);

			delete AuxVoxel.MotLib;
			AuxVoxel.MotLib = new MotionLibrary(whva);
			if (AuxVoxel.MotLib == NULL || AuxVoxel.MotLib->Load_Failed()) {
				failed = true;
			} else {
				AuxVoxel.MotLib->Scale(AuxVoxel.VoxLib->Get_Layer_Info(0, 0).Scale);
			}
		}
		}

		if (NoSpawnAlt) {
			sprintf(buffer, "%sWO", (const char *)GraphicName);
			_makepath(name, 0, 0, buffer, ".VXL");
			CCFileClass wovxl(name);

			if (wovxl.Is_Available()) {
				delete AuxVoxel.VoxLib;
				AuxVoxel.VoxLib = new VoxelLibrary(wovxl);
				if (AuxVoxel.VoxLib == NULL || AuxVoxel.VoxLib->Load_Failed()) {
					failed = true;
				}
				sprintf(buffer, "%sWO", (const char *)GraphicName);
				_makepath(name, 0, 0, buffer, ".HVA");
				CCFileClass wohva(name);

				delete AuxVoxel.MotLib;
				AuxVoxel.MotLib = new MotionLibrary(wohva);
				if (AuxVoxel.MotLib == NULL || AuxVoxel.MotLib->Load_Failed()) {
					failed = true;
				} else {
					AuxVoxel.MotLib->Scale(AuxVoxel.VoxLib->Get_Layer_Info(0, 0).Scale);
				}
			}
		}
	} else if (RTTI == RTTI_UNITTYPE && ttype->HasMultipleTurrets() && !ttype->IsGattling) {
		int count = ttype->TurretCount;
		for (int i = 0; i < count; i++) {
			if (!Fetch_Charger_Turret((const char *)GraphicName, i)) {
				failed = true;
				break;
			}
		}
	} else {
		sprintf(buffer, "%sTUR", (const char *)GraphicName);
		_makepath(name, 0, 0, buffer, ".VXL");
		CCFileClass tvxl(name);

		if (tvxl.Is_Available()) {
			delete AuxVoxel.VoxLib;
			AuxVoxel.VoxLib = new VoxelLibrary(tvxl);
			if (AuxVoxel.VoxLib == NULL || AuxVoxel.VoxLib->Load_Failed()) {
				failed = true;
			}

			sprintf(buffer, "%sTUR", (const char *)GraphicName);
			_makepath(name, 0, 0, buffer, ".HVA");
			CCFileClass thva(name);

			delete AuxVoxel.MotLib;
			AuxVoxel.MotLib = new MotionLibrary(thva);
			if (AuxVoxel.MotLib == NULL || AuxVoxel.MotLib->Load_Failed()) {
				failed = true;
			} else {
				AuxVoxel.MotLib->Scale(AuxVoxel.VoxLib->Get_Layer_Info(0, 0).Scale);
			}
		}
	}

	if (RTTI == RTTI_UNITTYPE && !ttype->IsTurretEquipped) {
	} else if (RTTI == RTTI_UNITTYPE && ttype->HasMultipleTurrets() && !ttype->IsGattling) {
		int count = ttype->TurretCount;
		for (int i = 0; i < count; i++) {
			if (!Fetch_Charger_Barrel((const char *)GraphicName, i)) {
				failed = true;
				break;
			}
		}
	} else {
		sprintf(buffer, "%sBARL", (const char *)GraphicName);
		_makepath(name, 0, 0, buffer, ".VXL");
		CCFileClass bvxl(name);

		if (bvxl.Is_Available()) {
			delete AuxVoxel2.VoxLib;
			AuxVoxel2.VoxLib = new VoxelLibrary(bvxl);
			if (AuxVoxel2.VoxLib == NULL || AuxVoxel2.VoxLib->Load_Failed()) {
				failed = true;
			}

			sprintf(buffer, "%sBARL", (const char *)GraphicName);
			_makepath(name, 0, 0, buffer, ".HVA");
			CCFileClass bhva(name);

			delete AuxVoxel2.MotLib;
			AuxVoxel2.MotLib = new MotionLibrary(bhva);
			if (AuxVoxel2.MotLib == NULL || AuxVoxel2.MotLib->Load_Failed()) {
				failed = true;
			} else {
				AuxVoxel2.MotLib->Scale(AuxVoxel2.VoxLib->Get_Layer_Info(0, 0).Scale);
			}
		}
	}

	if (failed) {
		if (Voxel.VoxLib != NULL) {
			delete Voxel.VoxLib;
			Voxel.VoxLib = NULL;
		}
		if (Voxel.MotLib != NULL) {
			delete Voxel.MotLib;
			Voxel.MotLib = NULL;
		}
		if (RTTI == RTTI_UNITTYPE && ttype->HasMultipleTurrets() && !ttype->IsGattling) {
			Free_Voxels();
		} else {
			if (AuxVoxel.VoxLib != NULL) {
				delete AuxVoxel.VoxLib;
				AuxVoxel.VoxLib = NULL;
			}
			if (AuxVoxel.MotLib != NULL) {
				delete AuxVoxel.MotLib;
				AuxVoxel.MotLib = NULL;
			}
		}
	} else {
		int largest = Voxel.VoxLib->Get_Layer_Info(0, 0).XSize;
		for (int i = 0; i < (int)Voxel.VoxLib->Get_Layer_Count(); i++) {
			if (largest <= Voxel.VoxLib->Get_Layer_Info(i, 0).XSize) {
				largest = Voxel.VoxLib->Get_Layer_Info(i, 0).XSize;
			}
			if (largest <= Voxel.VoxLib->Get_Layer_Info(i, 0).YSize) {
				largest = Voxel.VoxLib->Get_Layer_Info(i, 0).YSize;
			}
			if (largest <= Voxel.VoxLib->Get_Layer_Info(i, 0).ZSize) {
				largest = Voxel.VoxLib->Get_Layer_Info(i, 0).ZSize;
			}
		}
		MaxSize = max(largest, 8);
		Clear_Voxel_Index();
	}
}

// FUNCTION: GAMEMD 0x005F8CE0
void ObjectTypeClass::Fetch_Aux_Voxel_Image(void)
{
	char buffer[256];
	char name[260];

	if (RTTI == RTTI_UNITTYPE && Get_Image_Data() != NULL && ((TechnoTypeClass *)this)->IsTurretEquipped) {
		sprintf(buffer, "%sTUR", (char const *)GraphicName);
		_makepath(name, NULL, NULL, buffer, ".VXL");
		CCFileClass tvxl(name);

		if (tvxl.Is_Available()) {
			delete AuxVoxel.VoxLib;
			AuxVoxel.VoxLib = new VoxelLibrary(tvxl);

			if (AuxVoxel.VoxLib != NULL && !AuxVoxel.VoxLib->Load_Failed()) {
				sprintf(buffer, "%sTUR", (char const *)GraphicName);
				_makepath(name, NULL, NULL, buffer, ".HVA");
				CCFileClass thva(name);

				delete AuxVoxel.MotLib;
				AuxVoxel.MotLib = new MotionLibrary(thva);
				AuxVoxel.MotLib->Scale(AuxVoxel.VoxLib->Get_Layer_Info(0, 0).Scale);
			}
		}

		sprintf(buffer, "%sBARL", (char const *)GraphicName);
		_makepath(name, NULL, NULL, buffer, ".VXL");
		CCFileClass bvxl(name);

		if (bvxl.Is_Available()) {
			delete AuxVoxel2.VoxLib;
			AuxVoxel2.VoxLib = new VoxelLibrary(bvxl);

			if (AuxVoxel2.VoxLib != NULL && !AuxVoxel2.VoxLib->Load_Failed()) {
				sprintf(buffer, "%sBARL", (char const *)GraphicName);
				_makepath(name, NULL, NULL, buffer, ".HVA");
				CCFileClass bhva(name);

				delete AuxVoxel2.MotLib;
				AuxVoxel2.MotLib = new MotionLibrary(bhva);
				AuxVoxel2.MotLib->Scale(AuxVoxel2.VoxLib->Get_Layer_Info(0, 0).Scale);
			}
		}
	}
}

void FUN_005F96B0(char * name, TheaterType theater);
void FUN_005F9710(char * name);

// FUNCTION: GAMEMD 0x005F9070
void ObjectTypeClass::Fetch_Normal_Image(void)
{
	char fullname[260];

	if (AlternateArcticArt && Scen->Theater == THEATER_SNOW && !ImageAllocated) {
		if (!ArcticArtInUse) {
			char arctic[256];
			sprintf(arctic, "%sA", (char const *)GraphicName);
			GraphicName = arctic;
			ArcticArtInUse = true;
		}
	} else {
		ArcticArtInUse = false;
	}

	_makepath(fullname, NULL, NULL, GraphicName, ".SHP");

	if (IsTheater) {
		_makepath(fullname, NULL, NULL, GraphicName, Theaters[Scen->Theater].Suffix);
	} else if (IsNewTheater) {
		FUN_005F96B0(fullname, Scen->Theater);
	}

	if (ImageAllocated && ImageData != NULL) {
		delete [] (char *)ImageData;
	}
	ImageData = NULL;
	ImageAllocated = false;

	if (RTTI == RTTI_OVERLAYTYPE || RTTI == RTTI_ANIMTYPE) {
		ImageData = FileSystem::LoadFile(fullname, true);
		if (ImageData == NULL) {
			FUN_005F9710(fullname);
			ImageData = FileSystem::LoadFile(fullname, true);
		}
	} else if (RTTI != RTTI_SMUDGETYPE && RTTI != RTTI_TERRAINTYPE) {
		ImageData = FileSystem::LoadFile(fullname, false);
		if (ImageData == NULL) {
			FUN_005F9710(fullname);
			ImageData = FileSystem::LoadFile(fullname, false);
		}
	}

	if (ImageData != NULL) {
		ShapeSet const * image = (ShapeSet const *)ImageData;
		int maxsize = MAX(image->Get_Width(), image->Get_Height());
		maxsize = MAX(maxsize, 8);
		MaxSize = maxsize;
	}
}

// FUNCTION: GAMEMD 0x005F92D0
bool ObjectTypeClass::Read_INI(CCINIClass & ini)
{
	char namebuffer[25];
	char path[_MAX_PATH];

	ini.Reset();
	if (BASECLASS::Read_INI(ini)) {
		strcpy(namebuffer, GraphicName);
		ini.Get_String(IniName, "Image", namebuffer, GraphicName, sizeof(namebuffer));

		strcpy(namebuffer, AlphaGraphicName);
		ini.Get_String(IniName, "AlphaImage", namebuffer, AlphaGraphicName, sizeof(namebuffer));

		CrushSound = ini.Get_VocType(IniName, "CrushSound", CrushSound);
		AmbientSound = ini.Get_VocType(IniName, "AmbientSound", (VocType)AmbientSound);

		IsCrushable = ini.Get_Bool(IniName, "Crushable", IsCrushable);
		IsBombable = ini.Get_Bool(IniName, "Bombable", IsBombable);
		NoSpawnAlt = ini.Get_Bool(IniName, "NoSpawnAlt", NoSpawnAlt);
		AlternateArcticArt = ini.Get_Bool(IniName, "AlternateArcticArt", AlternateArcticArt);
		IsStealthy = ini.Get_Bool(IniName, "RadarInvisible", IsStealthy);
		IsSelectable = ini.Get_Bool(IniName, "Selectable", IsSelectable);
		IsLegalTarget = ini.Get_Bool(IniName, "LegalTarget", IsLegalTarget);
		Armor = ini.Get_ArmorType(IniName, "Armor", Armor);
		MaxStrength = ini.Get_Int(IniName, "Strength", MaxStrength);
		IsImmune = ini.Get_Bool(IniName, "Immune", IsImmune);
		IsInsignificant = ini.Get_Bool(IniName, "Insignificant", IsInsignificant);
		IsHasRadialIndicator = ini.Get_Bool(IniName, "HasRadialIndicator", IsHasRadialIndicator);
		RadialColor = ini.Get_RGBClass(IniName, "RadialColor", RadialColor);
		IsIgnoresFirestorm = ini.Get_Bool(IniName, "IgnoresFirestorm", IsIgnoresFirestorm);

		UseLineTrail = ArtINI.Get_Bool(GraphicName, "UseLineTrail", UseLineTrail);
		LineTrailColor = ArtINI.Get_RGBClass(GraphicName, "LineTrailColor", LineTrailColor);
		LineTrailColorDecrement = ArtINI.Get_Int(GraphicName, "LineTrailColorDecrement", LineTrailColorDecrement);
		IsTheater = ArtINI.Get_Bool(GraphicName, "Theater", IsTheater);
		IsNewTheater = ArtINI.Get_Bool(GraphicName, "NewTheater", IsNewTheater);
		IsVoxel = ArtINI.Get_Bool(GraphicName, "Voxel", IsVoxel);

		if (!IsVoxel && RTTI != RTTI_ANIMTYPE) {
			Fetch_Normal_Image();
		}

		if (AlphaGraphicName[0] != '\0') {
			_makepath(path, NULL, NULL, AlphaGraphicName, ".SHP");
			AlphaImageData = FileSystem::LoadFile(path, false);
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005F96B0
void FUN_005F96B0(char * name, TheaterType theater)
{
	if (theater != THEATER_NONE) {
		char first = name[0];
		char second = name[1];
		if (first >= 'A' && first <= 'Z') first += 32;
		if (second >= 'A' && second <= 'Z') second += 32;
		if (first == 'g' || first == 'n' || first == 'c' || first == 'y') {
			if (second == 'a' || second == 't') {
				name[1] = Theaters[theater].Letter[0];
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005F9710
void FUN_005F9710(char * name)
{
	name[1] = 'G';
}

// FUNCTION: GAMEMD 0x005F9720
HRESULT STDMETHODCALLTYPE ObjectTypeClass::Load(IStream * stream)
{
	char filename[260];

	Clear_Voxel_Index();

	delete Voxel.VoxLib;
	Voxel.VoxLib = NULL;

	delete Voxel.MotLib;
	Voxel.MotLib = NULL;

	delete AuxVoxel.VoxLib;
	AuxVoxel.VoxLib = NULL;

	delete AuxVoxel.MotLib;
	AuxVoxel.MotLib = NULL;

	delete AuxVoxel2.VoxLib;
	AuxVoxel2.VoxLib = NULL;

	delete AuxVoxel2.MotLib;
	AuxVoxel2.MotLib = NULL;

	Free_Voxels();

	HRESULT result = BASECLASS::Load(stream);
	if (SUCCEEDED(result)) {
		ImageData = NULL;
		ImageAllocated = false;
		AlphaImageData = NULL;

		new (&VoxelIndex) VoxelIndexClass;
		new (&AuxVoxelIndex) VoxelIndexClass;
		new (&ShadowVoxelIndex) VoxelIndexClass;
		new (&AuxVoxel2Index) VoxelIndexClass;

		Voxel.VoxLib = NULL;
		Voxel.MotLib = NULL;
		AuxVoxel.VoxLib = NULL;
		AuxVoxel.MotLib = NULL;
		AuxVoxel2.VoxLib = NULL;
		AuxVoxel2.MotLib = NULL;

		for (int index = 0; index < 18; index++) {
			ChargerTurrets[index].VoxLib = NULL;
			ChargerTurrets[index].MotLib = NULL;
			ChargerBarrels[index].VoxLib = NULL;
			ChargerBarrels[index].MotLib = NULL;
		}

		if (*AlphaGraphicName != NULL) {
			_makepath(filename, NULL, NULL, AlphaGraphicName, ".SHP");
			AlphaImageData = FileSystem::LoadFile(filename, false);
		}

		result = S_OK;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x005F9950
HRESULT STDMETHODCALLTYPE ObjectTypeClass::Save(IStream *stream, int cleardirty)
{
	HRESULT result = BASECLASS::Save(stream, cleardirty);
	if (SUCCEEDED(result)) {
		result = S_OK;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x005F9970
HRESULT STDMETHODCALLTYPE ObjectTypeClass::GetSizeMax(ULARGE_INTEGER *pcbSize)
{
	HRESULT res = BASECLASS::GetSizeMax(pcbSize);
	if (SUCCEEDED(res)) {
		res = S_OK;
	}
	return(res);
}

// FUNCTION: GAMEMD 0x005F9990
ObjectTypeClass const * ObjectTypeClass::From_Name(char const * name)
{
	for (int classid = 0; classid < ObjectTypes.Count(); classid++) {
		if (stricmp(ObjectTypes[classid]->IniName, name) == 0) {
			return(ObjectTypes[classid]);
		}
	}
	return(NULL);
}

// FUNCTION: GAMEMD 0x005F99E0
void ObjectTypeClass::Clear_Voxel_Indexes(void)
{
	for (int classid = 0; classid < ObjectTypes.Count(); classid++) {
		ObjectTypes[classid]->Clear_Voxel_Index();
	}

	VoxelStaticBuffer.Reset();
}

// SYNTHETIC: GAMEMD 0x005F9AE0
// ??_GObjectTypeClass@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x005F9B00
// ?Clear@?$DynamicVectorClass@PAVObjectTypeClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005F9B30
// ?ID@?$DynamicVectorClass@PAVObjectTypeClass@@@@UAEHPBQAVObjectTypeClass@@@Z
// TEMPLATE: GAMEMD 0x005F9B50
// ?GetItem@?$VectorClass@PAVObjectTypeClass@@@@UBEPAVObjectTypeClass@@H@Z
template class DynamicVectorClass<ObjectTypeClass *>;

// TEMPLATE: GAMEMD 0x005F9B60
// ?Clear@?$IndexClass@HPAUEntry@StaticBufferClass@@@@QAEXXZ
template class IndexClass<int, StaticBufferClass::Entry *>;

// TEMPLATE: GAMEMD 0x005F9B80
// ??8?$VectorClass@PAVObjectTypeClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x005F9BC0
// ?Resize@?$VectorClass@PAVObjectTypeClass@@@@UAE_NHPBQAVObjectTypeClass@@@Z
// TEMPLATE: GAMEMD 0x005F9C70
// ?Clear@?$VectorClass@PAVObjectTypeClass@@@@UAEXXZ
template class VectorClass<ObjectTypeClass *>;

// TEMPLATE: GAMEMD 0x005F9CA0
// ?ID@?$VectorClass@PAVObjectTypeClass@@@@UAEHABQAVObjectTypeClass@@@Z
// TEMPLATE: GAMEMD 0x005F9CE0
// ?ID@?$VectorClass@PAVObjectTypeClass@@@@UAEHPBQAVObjectTypeClass@@@Z
// TEMPLATE: GAMEMD 0x005F9D00
// ?Resize@?$DynamicVectorClass@PAVObjectTypeClass@@@@UAE_NHPBQAVObjectTypeClass@@@Z
// TEMPLATE: GAMEMD 0x005F9DB0
// ?ID@?$DynamicVectorClass@PAVObjectTypeClass@@@@UAEHABQAVObjectTypeClass@@@Z
// SYNTHETIC: GAMEMD 0x005F9DE0
// ??_G?$VectorClass@PAVObjectTypeClass@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005F9E30
// ??_G?$DynamicVectorClass@PAVObjectTypeClass@@@@UAEPAXI@Z

void const * ObjectTypeClass::SelectShapes;
void const * ObjectTypeClass::PipShapes;
void const * ObjectTypeClass::Pip2Shapes;
void const * ObjectTypeClass::TalkBubbleShapes;
