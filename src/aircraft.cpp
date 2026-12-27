// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#define INCLUDE_COM
#include "always.h"
#include <math.h>
#include "aircraft.h"
#include "_map.h"
#include "_rtti.h"
#include "_rules.h"
#include "_tactica.h"
#include "airctype.h"
#include "anim.h"
#include "animtype.h"
#include "building.h"
#include "builtype.h"
#include "bullet.h"
#include "bullettype.h"
#include "ccrand.h"
#include "cell.h"
#include "dbgprint.h"
#include "fastmath.h"
#include "findmake.h"
#include "house.h"
#include "houstype.h"
#include "incdec.h"
#include "infantry.h"
#include "infatype.h"
#include "inline.h"
#include "ion.h"
#include "map.h"
#include "mono.h"
#include "partsys.h"
#include "queue.h"
#include "rules.h"
#include "scenario.h"
#include "session.h"
#include "stimer.h"
#include "sun.h"
#include "swizzle.h"
#include "tactical.h"
#include "tag.h"
#include "tagtype.h"
#include "team.h"
#include "temporal.h"
#include "tracker.h"
#include "unit.h"
#include "geometry.h"
#include "waypoint.h"
#include "weapon.h"
#include "cast.h"

#include "velocity.h"
#include "absflags.hh"

inline int AircraftClass::Fetch_Object_Size(void) const
{
	return(sizeof(*this));
}

inline RTTIType AircraftClass::Fetch_RTTI(void) const
{
	return(RTTI_AIRCRAFT);
}

inline HRESULT STDMETHODCALLTYPE AircraftClass::GetClassID(CLSID * retval)
{
	if (retval == NULL) return(E_POINTER);
	*retval = CLSID_AircraftClass;
	return(S_OK);
}

inline wchar_t const * AircraftClass::Full_Name(void) const
{
	return(Class->UIName);
}

inline DirType AircraftClass::Turret_Facing(void) const
{
	return(SecondaryFacing.Current());
}

inline ObjectTypeClass const * AircraftClass::Class_Of(void) const
{
	return(Class);
}

inline AircraftClass::AircraftClass(NoInitClass const & x) : BASECLASS(x) {}


// SYNTHETIC: GAMEMD 0x00413AC0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00413AF0 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00413B10 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x00413B30 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x00413B50 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x00413B70 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x00413B90 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00413BD0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00413C00 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00413C30 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x00413C60 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x00413C70 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x00413C90 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x00413CB0 SYMBOL
// _$E41

// FUNCTION: GAMEMD 0x00413CD0
bool Counts_As_Civ_Evac(ObjectClass const * candidate)
{
	if (candidate == NULL) return(false);

	InfantryClass const * inf = (candidate->RTTI == RTTI_INFANTRY) ? (InfantryClass const *)candidate : NULL;

	if (inf == NULL) return(false);

	if (!inf->Class->IsCivilian) return(false);

	if (inf->IsTechnician) return(false);

	return(true);
}

// FUNCTION: GAMEMD 0x00413D20
AircraftClass::AircraftClass(AircraftTypeClass const * type, HouseClass * house) :
	BASECLASS(house),
	Class((AircraftTypeClass *)type),
	IsToSpendAmmo(false),
	Passenger(false),
	IsKamikaze(false),
	DockNowHeadingTo(NULL),
	unknown_bool_6D0(false),
	unknown_bool_6D1(false),
	IsLockedStraight(false),
	NumParadropsLeft(5),
	IsCarryallNotLanding(true),
	IsReturningFromAttackRun(true)
{
	Create_ID();

	if (Class != NULL) {
		Locomotion.CreateInstance(Class->Locomotor, NULL, CLSCTX_ALL);
		Locomotion->Link_To_Object(this);
	}

	Init();

	Aircraft.Add(this);

	TargetTracker.Add_Index(Fetch_ID(), this);
}

// FUNCTION: GAMEMD 0x00413F80
void AircraftClass::Init(void)
{
	BASECLASS::Init();
	if (Class != NULL) {
		if (House != NULL && House->Class->VeteranAircraft.Is_In_List(Class)) {
			Veterancy.Set_Veteran(true);
		}
		PrimaryFacing.Set_ROT(Class->ROT);
		SecondaryFacing.Set_ROT(Class->ROT);
		SecondaryFacing.Set(PrimaryFacing.Current());
		Set_Height_AGL(Class->Flight_Level());
		Ammo = (Class->InitialAmmo == -1) ? Class->MaxAmmo : Class->InitialAmmo;
		EstimatedHealth = Strength = Class->MaxStrength;
	}

	if (House != NULL) {
		House->Tracking_Add(this);
	}
}

// FUNCTION: GAMEMD 0x00414080
AircraftClass::~AircraftClass(void)
{
	if (GameActive && Class) {
		if (House->Can_Build(Class, false, false) == -1) {
			House->IsRecalcNeeded = true;
		}

		Kill_Cargo(NULL);

		if (Team) {
			Team->Remove(this);
			Team = NULL;
		}

		House->Tracking_Remove(this);

		AircraftClass::Limbo();
		Class = NULL;
	}

	Detach_This_From_All(this);
	Aircraft.Delete(this);
	TargetTracker.Remove_Index(Fetch_ID());
	IsActive = false;
}

// FUNCTION: GAMEMD 0x00414290
HRESULT STDMETHODCALLTYPE AircraftClass::QueryInterface(struct _GUID const &guid, void **ppv)
{
	HRESULT res = BASECLASS::QueryInterface(guid, ppv);
	if (FAILED(res)) {
		if (guid == IID_IFlyControl) {
			*ppv = (IFlyControl *)(this);
		}
		res = S_OK;
		AddRef();
	}
	return(res);
}

// FUNCTION: GAMEMD 0x004142F0
ULONG STDMETHODCALLTYPE AircraftClass::AddRef(void)
{
	return(BASECLASS::AddRef());
}

// FUNCTION: GAMEMD 0x00414300
ULONG STDMETHODCALLTYPE AircraftClass::Release(void)
{
	return(BASECLASS::Release());
}

// FUNCTION: GAMEMD 0x00414310
bool AircraftClass::Unlimbo(Coord const & coord, Dir256 dir)
{
	Coord ucoord = coord;
	if (!Class->MissileSpawn) {
		if (!IsALoaner && Map.In_Local_Radar(coord)) {
			ucoord.Z = Map.Get_Height_GL(coord);
		} else {
			ucoord.Z = Map.Get_Height_GL(coord) + Class->Flight_Level();
		}
	}

	if (BASECLASS::Unlimbo(ucoord, dir)) {

		if (!Class->IsSelectable || !Class->IsLandable ||
			(Get_Class_Weapon_Data(0)->Weapon != NULL && Get_Class_Weapon_Data(0)->Weapon->IsCamera)) {
			IsALoaner = true;
		}

		if (Cargo.Is_Something_Attached()) {
			Passenger = true;
		}

		SecondaryFacing.Set(dir);

		Set_Rate(1);
		Set_Stage(0);

		if (HeightAGL == Class->Flight_Level()) {
			Set_Speed(1);
		} else {
			Set_Speed(0);
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x004144B0
void AircraftClass::Draw_It(Point2D const & xpoint, Rect const & cliprect) const
{
	if (!Debug_Map && MainWindow && Scen->Special.IsFogOfWar) {
		Coord headto = (Coord)Locomotion->Head_To_Coord();
		headto.Z = Get_Coord().Z;
		if (Map.Is_Fogged(headto) && Map.Is_Fogged(Get_Coord()) && !House->Is_Player_Control()) {
			return;
		}
	}

	ObjectTypeClass const * type = Class;
	if (!IsClearlyVisibleTo(PlayerPtr)) {
		type = GetDisguise(true);
	}
	int frame = TotalFramesWalked % type->Voxel.MotLib->Get_Frame_Count();

	Point2D point = xpoint;
	point += Locomotion->Draw_Point();

	if (Cargo.Is_Something_Attached() && Class->IsCarryall) {
		Cargo.Attached_Object()->Draw_It(point, cliprect);
	}

	Get_Cell();

	if (Class->IsVoxel && Class->Voxel.VoxLib != NULL) {
		Coord coord = Position;
		coord.Z = Map.Get_Height_GL(coord);

		Point2D shadow;
		TacticalMap->Coord_To_Pixel(coord, shadow);
		shadow += Locomotion->Shadow_Point();

		int key = 0;
		int height = HeightAGL;
		if (key != -1) {
			key = (key << 5) | (frame & 0x1f);
		}

		bool occupies_cell = Occupies_Cells();
		((AircraftClass &)*this).IsOccupyingCell = false;

		CellClass * cellptr = &Map[Get_Coord()];

		bool draw_on_ground = false;
		if ((IsOnBridge || height < BRIDGE_LEPTON_HEIGHT) && (!IsOnBridge || height < 0)) {
			draw_on_ground = true;
		} else {
			if (cellptr->IsUnderBridge &&
				(cellptr->IsBridgeEastWest && cellptr->Adjacent_Cell(FACING_N).IsUnderBridge ||
				!cellptr->IsBridgeEastWest && cellptr->Adjacent_Cell(FACING_W).IsUnderBridge)) {

				((AircraftClass &)*this).HeightAGL = BRIDGE_LEPTON_HEIGHT;
				shadow.Y -= TacticalMap->Z_Lepton_To_Pixel(BRIDGE_LEPTON_HEIGHT);
			} else {
				draw_on_ground = true;
			}
		}

		if (draw_on_ground) {
			((AircraftClass &)*this).HeightAGL = 0;
		}

		Matrix3D matrix;
		matrix = Locomotion->Shadow_Matrix(&key);
		if (!IsSinking) {
			Draw_Voxel_Shadow(Class->Voxel, Class->ShadowIndex, key, &Class->ShadowVoxelIndex, cliprect, shadow, Get_Isometric_View_Matrix() * matrix, true, NULL, 0, 0);
		}

		((AircraftClass &)*this).HeightAGL = height;
		((AircraftClass &)*this).IsOccupyingCell = occupies_cell;

		TacticalMap->Add_To_Selectables((AircraftClass *)this, point);

		int brightness;
		if (IonStormClass::Is_Ion_Storm_Active()) {
			brightness = Scen->IonLighting.LevelLight;
		} else {
			brightness = Scen->NormalLighting.LevelLight;
		}

		brightness *= (HeightAGL / (2 * LEVEL_LEPTON_H));
		int newbrightness = brightness + Map[coord].Brightness + Rule->ExtraAircraftLight;

		key = frame & 0x1f;
		matrix = Locomotion->Draw_Matrix(&key);
		Draw_Voxel(Class->Voxel, frame, key, &Class->VoxelIndex, cliprect, point, Get_Isometric_View_Matrix() * matrix, newbrightness, SHAPE_NORMAL, 0);
	}

	BASECLASS::Draw_It(xpoint, cliprect);
}



// FUNCTION: GAMEMD 0x00414A10
void AircraftClass::Draw_Rotors(Point2D const & xy, Rect const & cliprect) const
{
}

// FUNCTION: GAMEMD 0x00414A20
bool AircraftClass::Is_Mission_Allowed(MissionType mission) const
{
	switch (mission) {
		case MISSION_RETREAT:
		case MISSION_PARADROP_APPROACH:
		case MISSION_PARADROP_OVERFLY:
		case MISSION_SPYPLANE_APPROACH:
		case MISSION_SPYPLANE_OVERFLY:
			return(Airstrike != NULL) ? true : false;

		default:
			return(true);
	}
}

// FUNCTION: GAMEMD 0x00414A80
int AircraftClass::Do_MISSION_HUNT(void)
{
	if (!Ammo) {
		if (Team) Team->Remove(this);
		Enter_Idle_Mode();
	} else {
		if (TarCom == NULL) {
			if (Session.Type != GAME_NORMAL) {
				Assign_Target(Greatest_Threat(THREAT_TIBERIUM, Get_Coord(), false));
			}
			if (TarCom == NULL) {
				Assign_Target(Greatest_Threat(THREAT_NORMAL, Get_Coord(), false));
			}
			if (TarCom == NULL) {
				Enter_Idle_Mode();
				return(1);
			}
		}

		QueueMission(MISSION_ATTACK, false);
		return(1);
	}
	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}
// FUNCTION: GAMEMD 0x00414BB0
void AircraftClass::AI(void)
{
	switch (CurrentMission) {
		case MISSION_ATTACK:
		case MISSION_PARADROP_OVERFLY:
		case MISSION_SPYPLANE_APPROACH:
		case MISSION_SPYPLANE_OVERFLY:
			break;

		default:
			IsLockedStraight = false;
			break;
	}

	if (TemporalTargetingMe != NULL) {
		TemporalTargetingMe->AI();
	}

	if (IsBeingWarpedOut() || IsWarpingIn()) {
		if (Frame % 24 == 0 && Rule->ChronoSparkle1 != NULL) {
			new AnimClass(Rule->ChronoSparkle1, PositionCoord, 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), 0, false);
		}
	}

	if (IsWarpingIn() || (IsBeingWarpedOut() && IsImmobilized)) {
		Locomotion->Process();
		if (!IsActive) {
			return;
		}
	}

	if ((IsWarpingIn() && TemporalTargetingMe != NULL) || IsBeingWarpedOut()) {
		if (TarCom != NULL) {
			Assign_Target(NULL);
		}
		if (NavCom != NULL) {
			Assign_Destination(NULL, true);
		}
		return;
	}

	if (TarCom != NULL) {
		if (TarCom->In_Air()) {
			Assign_Target(NULL);
		} else if (TarCom->Is_Techno() && !House->Is_Ally(TarCom) && ((TechnoClass *)TarCom)->Cloak == CLOAKED && !((TechnoClass *)TarCom)->Is_Sensed_By_House(House)) {
			Assign_Target(NULL);
		}
	}

	BASECLASS::AI();
	if (!IsActive) {
		return;
	}

	if (IsSinking) {
		Coord coord = PositionCoord;
		Set_Coord(Coord(coord.X, coord.Y, coord.Z - 5));
		if (HeightAGL < -400) {
			Record_The_Kill(NULL);
			Delete_Me();
			return;
		}
		if ((Frame & 3) == 0) {
			int dy = Scen->RandomNumber(-170, 170);
			int dx = Scen->RandomNumber(-170, 170);
			coord = PositionCoord + Coord(dx, dy, -HeightAGL);
			new AnimClass(Rule->Wake, coord, 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), 0, false);
		}
	}

	Coord trail = PositionCoord;
	if (Class->Trailer != NULL && Frame % Class->SpawnDelay == 0) {
		new AnimClass(Class->Trailer, trail, 1, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), 0, false);
	}

	if (!Class->IsFlyBy && !Class->IsFlyBack) {
		if (!Map.In_Local_Radar(PositionCell) && Should_Delete_Off_Map()) {
			Delete_Me();
			return;
		}
	}

	if (!Map.In_Radar(PositionCell) && Should_Delete_Off_Map()) {
		Delete_Me();
		return;
	}

	if (NavCom == &InvalidCell) {
		Assign_Destination(NULL);
		Assign_Target(NULL);
		Enter_Idle_Mode();
	}

	if (TarCom == &InvalidCell) {
		Assign_Destination(NULL);
		Assign_Target(NULL);
		Enter_Idle_Mode();
	}

	if (Ready_To_Commence()) {
		Commence();
	}

	if (IsToSpendAmmo) {
		if (CurrentMission != MISSION_ATTACK) {
			IsToSpendAmmo = false;
			Ammo--;
		}
	}

	if (HealthRatio < Rule->ConditionRed && HeightAGL > 0) {
		if (Percent_Chance(Strength != 0 ? 10 : 80)) {
			new AnimClass(AnimTypes[AnimTypeClass::From_Name("SGRYSMK1")], PositionCoord, 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), 0, false);
		}
	}

	if (Cargo.Is_Something_Attached() && Class->IsCarryall) {
		Cargo.Attached_Object()->PrimaryFacing = SecondaryFacing;
		Cargo.Attached_Object()->SecondaryFacing = SecondaryFacing;
		Cargo.Attached_Object()->PositionCoord = PositionCoord;
	}
}

// FUNCTION: GAMEMD 0x004151E0
int AircraftClass::Do_MISSION_UNLOAD(void)
{
	enum {
		SEARCH_FOR_LZ,
		FLY_TO_LZ,
		LAND_ON_LZ,
		UNLOAD_PASSENGERS,
		TAKE_OFF
	};

	switch (Status) {
		case SEARCH_FOR_LZ:
			if (HeightAGL == 0 && (double)PitchAngle == 0 && (NavCom == NULL || (PositionCoord == NavCom->Center_Coord()))) {
				Status = UNLOAD_PASSENGERS;
			} else {
				if (NavCom == NULL && Class->IsDropship && HeightAGL > 0) {
					BuildingClass * building = TryNearestDockBuilding((TypeList<BuildingTypeClass *> *)&Class->Dock, 0, 0);
					if (building != NULL) {
						Assign_Destination(building, true);
					} else {
						Assign_Destination(Good_LZ(), true);
					}
				} else if (NavCom == NULL) {
					Status = LAND_ON_LZ;
				} else if (Is_LZ_Clear(NavCom)) {
					FootClass * foot = Cargo.Attached_Object();
					if (foot != NULL && foot->Team && foot->Team->Class->Get_Origin() != CELL_NONE) {
						Assign_Destination(New_LZ(&Map[foot->Team->Class->Get_Origin()]), true);
					} else {
						Assign_Destination(New_LZ(&Map[Scen->Get_Waypoint_Cell(WAYPT_REINF)]), true);
						if (Team != NULL) {
							Team->Assign_Mission_Target(NavCom);
						}
					}
				} else {
					if (HeightAGL != Class->Flight_Level()) {
						Status = TAKE_OFF;
					} else {
						Status = FLY_TO_LZ;
					}
				}
			}
			break;

		case FLY_TO_LZ:
			if (!Locomotion->Is_Moving()) {
				Status = LAND_ON_LZ;
			}
			if (!Is_LZ_Clear(NavCom)) {
				Status = SEARCH_FOR_LZ;
			}
			break;

		case LAND_ON_LZ:
			if (!Locomotion->Is_Moving()) {
				Status = UNLOAD_PASSENGERS;
			}
			return(1);

		case UNLOAD_PASSENGERS:
			if (!IsTethered) {
				if (Cargo.Is_Something_Attached()) {
					if (Class->IsCarryall) {
						Mark(MARK_UP);
						Drop_Off_Cargo();
						Mark(MARK_DOWN);
					} else {
						FootClass * unit = (FootClass *)Cargo.Detach_Object();

						Map.Pick_Up(&PositionCell, this);

						if (Exit_Object(unit, CELL_NONE)) {
							unit->IsInTransport = false;
						}

						Map.Place_Down(&PositionCell, this);

						if (!unit->IsInTransport) {
							if (unit->Team != NULL) {
								Team->Add(unit, false);
							}
						}

						if (!Cargo.Is_Something_Attached()) {
							Enter_Idle_Mode();
						}
					}
				} else {
					Enter_Idle_Mode();
				}
			}
			break;

		case TAKE_OFF:
			Status = SEARCH_FOR_LZ;
			return(1);

		default:
			break;
	}
	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}

// FUNCTION: GAMEMD 0x004155F0
int AircraftClass::Do_MISSION_SPYPLANE_APPROACH(void)
{
	int dist = Planar_Distance(TarCom);
	if (TarCom == NULL) {
		Assign_Destination(NULL, true);
		QueueMission(MISSION_RETREAT, false);
	} else if (NavCom == NULL) {
		Assign_Destination(TarCom, true);
	} else if (dist <= Get_Class_Weapon_Data(0)->Weapon->Range) {
		RemoveSight(false, false, false, NULL);
		UpdateSight(false, false, false, NULL, Get_Class_Weapon_Data(0)->Weapon->Attack);
		Map.RevealArea3(PositionCoord, 0, LastSightRange + 3, false);
		VocClass::PlayAt(Rule->SpyPlaneCamera, PositionCoord);
	}

	if (dist <= 3 * CELL_LEPTON_W) {
		QueueMission(MISSION_SPYPLANE_OVERFLY, false);
		IsLockedStraight = true;
		int edge = House->Get_Opposite_Edge();
		Cell cell = Map.Calculated_Cell((SourceType)edge, CELL_NONE, CELL_NONE, SPEED_WINGED, true, MZONE_NORMAL);
		if (cell != CELL_NONE) {
			Assign_Destination(&Map[cell], true);
		}
	}
	return(Rule->SpyPlaneCameraFrames);
}

// FUNCTION: GAMEMD 0x004157C0
int AircraftClass::Do_MISSION_SPYPLANE_OVERFLY(void)
{
	int dist = Planar_Distance(TarCom);
	if (dist <= Get_Primary_Weapon()->Range) {
		RemoveSight(false, false, false, NULL);
		UpdateSight(false, false, false, NULL, Get_Class_Weapon_Data(0)->Weapon->Attack);
		Coord coord = PositionCoord;
		Map.RevealArea3(coord, 0, LastSightRange + 3, false);
	}

	if (NavCom == NULL) {
		int edge = House->Get_Opposite_Edge();
		Cell cell = Map.Calculated_Cell((SourceType)edge, CELL_NONE, CELL_NONE, SPEED_WINGED, true, MZONE_NORMAL);
		if (cell != CELL_NONE) {
			Assign_Destination(&Map[cell], true);
		}
	}
	return(3);
}

// FUNCTION: GAMEMD 0x004158E0
int AircraftClass::Do_MISSION_PARADROP_APPROACH(void)
{
	if (TarCom == NULL) {
		Assign_Destination(NULL, true);
		QueueMission(MISSION_RETREAT, false);
		return(3);
	}

	if (NavCom == NULL) {
		Assign_Destination(TarCom, true);
		return(3);
	}

	if (Planar_Distance(TarCom) <= Rule->ParadropRadius) {
		QueueMission(MISSION_PARADROP_OVERFLY, false);
		NumParadropsLeft--;
	}
	return(3);
}

// FUNCTION: GAMEMD 0x00415960
int AircraftClass::Do_MISSION_PARADROP_OVERFLY(void)
{
	IsLockedStraight = true;
	if (TarCom != NULL && Cargo.Is_Something_Attached()) {
		if (Planar_Distance(TarCom) > Rule->ParadropRadius) {
			IsLockedStraight = false;
			if (NumParadropsLeft > 0) {
				QueueMission(MISSION_PARADROP_APPROACH, false);
			} else {
				Assign_Target(NULL);
				Assign_Destination(NULL, true);
				QueueMission(MISSION_RETREAT, false);
			}
		} else if (Map.In_Local_Radar(PositionCoord)) {
			Paradrop_Cargo();
		}
	} else {
		IsLockedStraight = false;
		Assign_Target(NULL);
		Assign_Destination(NULL, true);
		QueueMission(MISSION_RETREAT, false);
	}
	return(5);
}

// FUNCTION: GAMEMD 0x00415A50
int AircraftClass::Do_MISSION_RETREAT(void)
{
	if (NavCom == NULL) {
		int edge = House->Control.Edge;
		if (edge < SOURCE_NORTH || edge > SOURCE_WEST) edge = House->Get_Edge();
		Cell cell = Map.Calculated_Cell((SourceType)edge, CELL_NONE, CELL_NONE, SPEED_WINGED, true, MZONE_NORMAL);
		if (cell != CELL_NONE) {
			Assign_Destination(&Map[cell], true);
			return(3);
		}
	} else if (NavCom == Get_Cell_Ptr()) {
		Assign_Destination(NULL, true);
	}
	return(3);
}

// FUNCTION: GAMEMD 0x00415B10
int AircraftClass::Exit_Object(TechnoClass * unit, Cell)
{
	static FacingType _toface[FACING_COUNT] = {FACING_S, FACING_SW, FACING_SE, FACING_NW, FACING_NE, FACING_N, FACING_W, FACING_E};
	Cell cell(0, 0);

	FacingType face;
	for (face = FACING_N; face < FACING_COUNT; face++) {
		FacingType dir = _toface[face];
		cell = AdjacentCell[(int)dir & 7] + PositionCell;
		if (unit->Can_Enter_Cell(&Map[cell]) == MOVE_OK) break;
	}

	if (unit->Unlimbo(PositionCoord, DirType(_toface[face]).As_Dir256())) {
		unit->QueueMission(MISSION_MOVE, false);
		unit->Assign_Destination(&Map[cell]);
		if (Transmit_Message(RADIO_HELLO, unit) == RADIO_ROGER) {
			Transmit_Message(RADIO_UNLOAD);
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00415C60
int AircraftClass::Paradrop_Cargo(void)
{
	FootClass * passenger = (FootClass *)Cargo.Detach_Object();
	if (passenger != NULL) {
		Ammo--;
		Coord drop = Center_Coord();
		DirType dir;
		if (Ammo & 1) {
			dir = PrimaryFacing.Current().Left_90();
		} else {
			dir = PrimaryFacing.Current().Right_90();
		}
		double rad = dir.As_Radian();
		drop = Coord((int)(fastmath::cos(rad) * 128.0 + drop.X), (int)((double)drop.Y - fastmath::sin(rad) * 128.0), drop.Z);
		CellClass * cell = &Map[drop];

		if (passenger->Can_Enter_Cell(cell) == MOVE_OK) {
			Coord sub = cell->Closest_Free_Spot(drop, false, false, false);
			if (sub != COORD_NONE) {
				drop.X = sub.X;
				drop.Y = sub.Y;
				if (passenger->Paradrop(drop)) {
					VocClass::PlayAt(Rule->ChuteSound, PositionCoord);
					passenger->LastAdjacencyCell = Map[drop].Center_Coord().As_Cell();
					if (Team != NULL) {
						Team->Remove(passenger, -1, false);
					}
					Arm = 0;
					NumParadropsLeft = 5;
					return(0);
				}
			}
		}
		Cargo.Attach(passenger);
		passenger->Hidden();
		Ammo++;
	}
	return(0);
}

static inline Point3D Aircraft_Coord_Offset(Coord coord, Point3D const & offset)
{
	return Point3D(offset.X + coord.X, offset.Y + coord.Y, offset.Z + coord.Z);
}

static inline void Reveal_Aircraft_Coord(Coord coord, int range, HouseClass *house, bool overbridge)
{
	Map.Sight_From(&coord, range, house, false, false, false, true, overbridge);
}

// FUNCTION: GAMEMD 0x00415EE0
BulletClass * AircraftClass::Fire_At(AbstractClass * target, int which)
{
	if (Cargo.Is_Something_Attached()) {
		Paradrop_Cargo();
		return NULL;
	}
	BulletClass * bullet = BASECLASS::Fire_At(target, which);
	if (bullet) {
		if (bullet->Class->ROT == 0) {
			bullet->Velocity.Set_Speed(Locomotion->Apparent_Speed());
			bullet->Velocity.Set_Pitch(DIR_E);
			bullet->Velocity.Set_Yaw(SecondaryFacing.Current());
		}
		if (bullet->Class->ROT == 1) {
			Point3D diff = target->Center_Coord() - Center_Coord();
			TVelocity3D<double> dir = TVelocity3D<double>(diff.X, diff.Y, diff.Z);
			bullet->Velocity.Set_Yaw(dir.Get_Yaw());
			bullet->Velocity.Set_Pitch(dir.Get_Pitch());
			bullet->Velocity.Set_Speed(PrimaryWeapon->MaxSpeed);
		}
		if (House->Is_Player_Control()) {
			if (Map.Is_Shrouded(PositionCoord) ||
				Map.Is_Shrouded(Aircraft_Coord_Offset(PositionCoord, Coord(2 * CELL_LEPTON_W, 2 * CELL_LEPTON_H))) ||
				Map.Is_Shrouded(Aircraft_Coord_Offset(PositionCoord, Coord(-2 * CELL_LEPTON_W, -2 * CELL_LEPTON_H))) ||
				Map.Is_Shrouded(Aircraft_Coord_Offset(PositionCoord, Coord(2 * CELL_LEPTON_W, -2 * CELL_LEPTON_H))) ||
				Map.Is_Shrouded(Aircraft_Coord_Offset(PositionCoord, Coord(2 * CELL_LEPTON_W, -2 * CELL_LEPTON_H))) ||
				Map.Is_Shrouded(target->Center_Coord())) {
				Reveal_Aircraft_Coord(PositionCoord, Rule->AttackingAircraftSightRange, House, false);
				Reveal_Aircraft_Coord(PositionCoord, Rule->AttackingAircraftSightRange, House, true);
			}
		}
	}
	if (IsKamikaze) Delete_Me();
	return bullet;
}

// FUNCTION: GAMEMD 0x004165C0
ResultType AircraftClass::Take_Damage(int & damage, int distance, WarheadTypeClass const * warhead, TechnoClass * source, bool forced, bool no_crew, HouseClass * source_house)
{
	ResultType res = BASECLASS::Take_Damage(damage, distance, warhead, source, forced, no_crew, source_house);

	switch (res) {
		case RESULT_DESTROYED:
			Death_Announcement(NULL);
			if (Class->Explosion.Count() > 0) {
				new AnimClass(Class->Explosion.Pick(Scen->RandomNumber), Target_Coord());
			}

			if (!Crash(source)) {
				Delete_Me();
			}
			break;

		case RESULT_ALREADY_DESTROYED:
			res = RESULT_ALREADY_DESTROYED;
			break;

		default:
			break;
	}
	return(res);
}

// FUNCTION: GAMEMD 0x004166C0
int AircraftClass::Do_MISSION_MOVE(void)
{
	if (Class->IsCarryall) {
		return(Do_MISSION_MOVE_Carryall());
	}
	return(Do_MISSION_MOVE_Normal());
}

// The cell holding the point the aircraft's navigation target sends it to.
static inline Cell Aircraft_Dest_Cell(AircraftClass * aircraft)
{
	return(aircraft->NavCom->Destination_Coord(aircraft).As_Cell());
}

// FUNCTION: GAMEMD 0x004166E0
int AircraftClass::Do_MISSION_MOVE_Normal(void)
{
	enum {
		VALIDATE_LZ,
		TAKE_OFF,
		FLY_TO_LZ,
		IDLE,
		LAND
	};
	switch (Status) {
		case VALIDATE_LZ:
			if (NavCom == NULL) {
				Enter_Idle_Mode();
			} else {
				Assign_Destination(New_LZ(NavCom), true);
				Status = TAKE_OFF;
			}
			break;

		case TAKE_OFF:
			if (NavCom == NULL) {
				Enter_Idle_Mode();
				return(1);
			} else {
				Locomotion->Move_To(NavCom->Destination_Coord(this));
				Status = FLY_TO_LZ;
				return(1);
			}
			break;

		case FLY_TO_LZ:
			if (CurrentPath != PATH_NONE) {
				bool proceed_to_wp = false;
				if (NavCom != NULL) {
					Coord tar_coord = NavCom->Center_Coord();
					Coord here_coord = PositionCoord;
					proceed_to_wp = Coord(here_coord.X, here_coord.Y, 0).Distance_To(Coord(tar_coord.X, tar_coord.Y, 0)) < CELL_LEPTON;
				} else {
					proceed_to_wp = true;
				}
				if (proceed_to_wp) {
					WaypointClass * wp = PlayerPtr->Paths[CurrentPath]->Get_Waypoint(NextWaypoint);
					WaypointClass * nwp = PlayerPtr->Paths[CurrentPath]->Get_Next_Waypoint(wp);
					Execute_Waypoint_Path(nwp);
				}
			}

			if (Locomotion->Is_Moving()) {
				if (NavCom == NULL || Aircraft_Dest_Cell(this) != PositionCell) {
					if (NavCom != NULL && !Cell_Seems_Ok(Aircraft_Dest_Cell(this), true)) {
						Status = VALIDATE_LZ;
					} else {
						Status = LAND;
					}
				} else {
					Status = IDLE;
				}
			} else {
				Status = IDLE;
			}
			return(1);

		case IDLE:
			if (!Locomotion->Is_Moving()) {
				Enter_Idle_Mode();
			}
			return(1);

		case LAND:
			if (Locomotion->Is_Moving()) {
				if ((NavCom == NULL || Aircraft_Dest_Cell(this) != PositionCell)) {
					if (NavCom != NULL && !Cell_Seems_Ok(Aircraft_Dest_Cell(this), true)) {
						Status = VALIDATE_LZ;
					}
				} else {
					Status = IDLE;
				}
			} else {
				Status = IDLE;
			}
			return(1);

		default:
			break;
	}

	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}



// FUNCTION: GAMEMD 0x00416AF0
void AircraftClass::Drop_Off_Cargo(void)
{
	DebugString("Do_MISSION_MOVE_Carryall - LAND - Dropping off cargo\n");

	FootClass * unit = Cargo.Detach_Object();

	Coord coord = PositionCoord;
	coord.Z = Map.Get_Height_GL(coord);
	if (Map[coord].IsUnderBridge) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
		unit->IsOnBridge = true;
	} else {
		unit->IsOnBridge = false;
	}

	unit->Locomotion.Release();
	unit->Locomotion = ILocomotionPtr(unit->TClass->Locomotor);
	unit->Locomotion->Link_To_Object(unit);

	if (!unit->Unlimbo(coord)) {
		Cargo.Attach(unit);
	} else {
		unit->IsInTransport = false;
		unit->RemoveSight(false, false, false, NULL);
		unit->UpdateSight(false, false, false, NULL, 0);
		Map.RevealArea3(PositionCoord, unit->LastSightRange - 3, unit->LastSightRange + 3, false);
		Cell nearby = Nearby_Location();
		if (Radio_Link(0) == unit) {
			Transmit_Message(RADIO_UNTETHER);
			Transmit_Message(RADIO_OVER_OUT);
		}
		if (nearby != CELL_NONE) {
			Assign_Destination(&Map[nearby]);
		} else {
			Assign_Destination(NULL);
		}
	}
}

// FUNCTION: GAMEMD 0x00416D50
int AircraftClass::Do_MISSION_MOVE_Carryall(void)
{
	enum {
		VALIDATE_LZ,
		TAKE_OFF,
		FLY_TO_LZ,
		LAND
	};

	TechnoClass * target;

	switch (Status) {
		case VALIDATE_LZ:
			DebugString("Do_MISSION_MOVE_Carryall - VALIDATE_LZ\n");
			if (NavCom == NULL) {
				DebugString("Do_MISSION_MOVE_Carryall - VALIDATE_LZ - NavCom == NULL\n");
				Enter_Idle_Mode();
				break;
			}

			target = Dynamic_Cast<TechnoClass *>(NavCom);
			if (target != NULL &&
				!Cargo.Is_Something_Attached() &&
				House->Is_Ally(target) &&
				(!target->Is_Techno() || target->Owner_HouseClass()->Is_Ally(this))
				&& target->RTTI == RTTI_UNIT) {
				DebugString("Do_MISSION_MOVE_Carryall - VALIDATE_LZ - target != NULL\n");
				if (Radio_Link(0) != target) {
					Transmit_Message(RADIO_OVER_OUT);
				}
				if (Transmit_Message(RADIO_HELLO, target) == RADIO_ROGER) {
					DebugString("Do_MISSION_MOVE_Carryall - VALIDATE_LZ - RADIO_HELLO got RADIO_ROGER\n");
					if (Transmit_Message(RADIO_WANT_RIDE) != RADIO_ROGER) {
						DebugString("Do_MISSION_MOVE_Carryall - VALIDATE_LZ - RADIO_WANT_RIDE did not get RADIO_ROGER\n");
						Transmit_Message(RADIO_OVER_OUT);
						Enter_Idle_Mode();
						break;
					} else {
						Transmit_Message(RADIO_HOLD_STILL);
					}
				} else {
					Assign_Destination(NULL);
					Enter_Idle_Mode();
					break;
				}
			}
			Assign_Destination(New_LZ(NavCom));
			if (Team != NULL) {
				Team->Assign_Mission_Target(NavCom);
			}
			Status = TAKE_OFF;
			DebugString("Do_MISSION_MOVE_Carryall - VALIDATE_LZ - Status = TAKE_OFF\n");
			break;

		case TAKE_OFF:
			if (NavCom == NULL) {
				Enter_Idle_Mode();
				return(1);
			}
			Locomotion->Move_To(NavCom->Center_Coord());
			Status = FLY_TO_LZ;
			return(1);

		case FLY_TO_LZ:
			if (NavCom != NULL && !Is_Target_Cell(NavCom) && Radio_Link(0) != NavCom) {
				DebugString("Do_MISSION_MOVE_Carryall - FLY_TO_LZ - Lost contact\n");
				Status = VALIDATE_LZ;
				return(1);
			}

			if (Is_Target_Cell(NavCom) && !Is_LZ_Clear(NavCom)) {
				Status = VALIDATE_LZ;
				return(1);
			}

			if (Locomotion->Get_Status() == 1) {
				DebugString("Do_MISSION_MOVE_Carryall - FLY_TO_LZ - Begin landing\n");
				if (NavCom != NULL && NavCom->RTTI == RTTI_UNIT) {
					UnitClass *unit = ((UnitClass *)NavCom);
					if (unit->PositionCoord.As_Cell() != PositionCoord.As_Cell()) {
						Status = VALIDATE_LZ;
						DebugString("Do_MISSION_MOVE_Carryall - FLY_TO_LZ - Target moved\n");
						return(1);
					} else {
						IsCarryallNotLanding = false;
					}
				} else {
					IsCarryallNotLanding = false;
				}
			}
			if (!Locomotion->Is_Moving()) {
				DebugString("Do_MISSION_MOVE_Carryall - FLY_TO_LZ - Stopped moving\n");
				Status = LAND;
			}
			return(1);

		case LAND:
			DebugString("Do_MISSION_MOVE_Carryall - LAND\n");
			if (Cargo.Is_Something_Attached() && QueueUpToEnter != NULL) {
				IsCarryallNotLanding = true;
			} else if (Cargo.Is_Something_Attached()) {
				Mark(MARK_UP);
				Drop_Off_Cargo();
				Mark(MARK_DOWN);
				Status = VALIDATE_LZ;
			} else {
				DebugString("Do_MISSION_MOVE_Carryall - LAND - Picking up cargo\n");
				Mark(MARK_UP);
				UnitClass * unit = Map[(Coord const &)PositionCoord].Cell_Unit(Map[(Coord const &)PositionCoord].IsUnderBridge);
				if (unit != NULL && unit == Radio_Link(0)) {
					DebugString("Do_MISSION_MOVE_Carryall - LAND - Got Cell_Unit\n");
					if (Transmit_Message(RADIO_NEED_TO_MOVE) == RADIO_ROGER) {
						DebugString("Do_MISSION_MOVE_Carryall - LAND - RADIO_NEED_TO_MOVE got RADIO_ROGER\n");
						unit->Limbo();
						unit->IsOnBridge = false;
						unit->IsInTransport = true;
						Cargo.Attach(unit);
					} else {
						Status = VALIDATE_LZ;
					}
				} else {
					Status = VALIDATE_LZ;
				}
				Transmit_Message(RADIO_OVER_OUT);
				Mark(MARK_DOWN);
				IsCarryallNotLanding = true;
				Enter_Idle_Mode();
			}
			return(1);
	}

	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}

// The cell holding the landing point an aircraft uses to reach the target.
static inline Cell LZ_Cell(AbstractClass * navcom, AircraftClass * aircraft)
{
	return Cell(navcom->Destination_Coord(aircraft));
}

// FUNCTION: GAMEMD 0x00417300
int AircraftClass::Do_MISSION_PATROL(void)
{
	enum {
		VALIDATE_LZ,
		TAKE_OFF,
		FLY_TO_LZ,
		IDLE,
		LAND,
	};

	IsOnPatrol = true;

	switch (Status) {
		case VALIDATE_LZ:
			if (NavCom == NULL) {
				Enter_Idle_Mode();
			} else {
				Assign_Destination(New_LZ(NavCom));
				if (Team != NULL) {
					Team->Assign_Mission_Target(NavCom);
				}
				Status = TAKE_OFF;
			}
			break;

		case TAKE_OFF:
			if (NavCom == NULL) {
				Enter_Idle_Mode();
				return(1);
			} else {
				Locomotion->Move_To(NavCom->Destination_Coord(this));
				Status = FLY_TO_LZ;
				return(1);
			}
			break;

		case FLY_TO_LZ:
			if (Ammo == 0) {
				BuildingClass * building = TryNearestDockBuilding((TypeList<BuildingTypeClass *> *)&Class->Dock, 0, 0);
				if (building != NULL) {
					Override_Mission(MISSION_ENTER, NULL, building);
					Status = VALIDATE_LZ;
					return(1);
				}
			}

			if (Ammo != 0) {
				AbstractClass * found = Greatest_Threat(THREAT_AREA, PositionCoord, false);
				ObjectClass * threat = NULL;
				if (found != NULL && (found->AbstractFlags & ABSTRACT_OBJECT)) {
					threat = (ObjectClass *)found;
				}
				if (threat != NULL) {
					Override_Mission(MISSION_ATTACK, threat, NULL);
					Status = VALIDATE_LZ;
					return(1);
				}
			}

			if (CurrentPath != PATH_NONE) {
				bool proceed_to_wp = false;
				if (NavCom != NULL) {
					Coord tar_coord = NavCom->Center_Coord();
					Coord diff = PositionCoord - (Point2D)tar_coord;
					proceed_to_wp = ((Point2D)diff).Length() < CELL_LEPTON;
				} else {
					proceed_to_wp = true;
				}
				if (proceed_to_wp) {
					WaypointClass * wp = PlayerPtr->Paths[CurrentPath]->Get_Waypoint(NextWaypoint);
					WaypointClass * nwp = PlayerPtr->Paths[CurrentPath]->Get_Next_Waypoint(wp);
					Execute_Waypoint_Path(nwp);
				}
			}

			if (!Locomotion->Is_Moving()) {
				Status = IDLE;
			} else {
				if (NavCom != NULL && !Cell_Seems_Ok(LZ_Cell(NavCom, this), true)) {
					Status = VALIDATE_LZ;
				} else {
					Status = LAND;
				}
			}
			return(1);

		case IDLE:
			Enter_Idle_Mode();
			return(1);

		case LAND:
			if (!Locomotion->Is_Moving()) {
				Status = IDLE;
			} else {
				if (NavCom != NULL) {
					if (!Cell_Seems_Ok(LZ_Cell(NavCom, this), true)) {
						Status = VALIDATE_LZ;
					}
				}
			}
			return(1);

		default:
			break;
	}

	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}

// FUNCTION: GAMEMD 0x004176F0
bool AircraftClass::Enter_Idle_Mode(bool initial, bool resume_waypoint)
{
	if (Has_Suspended_Mission()) {
		Restore_Mission();
		if (CurrentMission == MISSION_PATROL) {
			Status = 0;
			IsLockedStraight = false;
		}
		return(false);
	}

	switch (CurrentMission) {
		case MISSION_RETREAT:
		case MISSION_PARADROP_APPROACH:
		case MISSION_PARADROP_OVERFLY:
		case MISSION_SPYPLANE_APPROACH:
		case MISSION_SPYPLANE_OVERFLY:
			if (Airstrike == NULL) {
				return(false);
			}
			goto proceed;
		case MISSION_GUARD:
		case MISSION_STICKY:
		case MISSION_ENTER:
		case MISSION_CAPTURE:
		case MISSION_EATEN:
		case MISSION_HARVEST:
		case MISSION_GUARD_AREA:
		case MISSION_RETURN:
		case MISSION_STOP:
		case MISSION_AMBUSH:
		case MISSION_HUNT:
		case MISSION_UNLOAD:
		case MISSION_SABOTAGE:
		case MISSION_CONSTRUCTION:
		case MISSION_DECONSTRUCTION:
		case MISSION_REPAIR:
		case MISSION_RESCUE:
		case MISSION_MISSILE:
		case MISSION_HARMLESS:
		case MISSION_OPEN:
		case MISSION_PATROL:
		case MISSION_WAIT:
		case MISSION_ATTACK_MOVE:
			goto proceed;
	}
proceed:

	if (MissionQueue == MISSION_PARADROP_APPROACH || MissionQueue == MISSION_SPYPLANE_APPROACH) {
		Commence();
		return(false);
	}

	bool result = BASECLASS::Enter_Idle_Mode(initial, resume_waypoint);

	MissionType mission = (House->Is_Human_Player() || Team || !Is_Weapon_Equipped()) ? MISSION_GUARD : MISSION_GUARD_AREA;

	int landingalt = Landing_Altitude();
	if (In_Which_Layer() == LAYER_GROUND || Get_Height_AGL() <= landingalt || Class->MissileSpawn) {
		if (IsALoaner) {
			if (Cargo.Is_Something_Attached()) {
				if (Team != NULL) {
					mission = MISSION_GUARD;
				} else {
					mission = MISSION_UNLOAD;
				}
			} else if (Team == NULL) {
				Assign_Target(NULL);
				Assign_Destination(NULL);
				mission = MISSION_RETREAT;
			}
		} else {
			Assign_Destination(NULL);
			Assign_Target(NULL);
			if (!House->Is_Human_Player() && Team == NULL && Is_Weapon_Equipped()) {
				mission = MISSION_GUARD_AREA;
			} else {
				mission = MISSION_GUARD;
			}
		}
	} else {
		if (Cargo.Is_Something_Attached()) {
			if (IsALoaner) {
				if (Team != NULL) {
					mission = MISSION_GUARD;
				} else {
					mission = MISSION_UNLOAD;
					Assign_Destination(Good_LZ());
				}
			} else {
				Assign_Destination(Good_LZ());
				mission = MISSION_MOVE;
			}
		} else {
			if ((IsALoaner && House->Is_Human_Player()) || (!House->Is_Human_Player() && !Class->MaxAmmo)) {
				if (Team != NULL && Team->Has_Entered_Map()) {
					Team->Remove(this, -1, false);
				}
			}

			if (Get_Class_Weapon_Data(0)->Weapon != NULL) {
				if (IsALoaner) {
					if (Ammo == 0) {
						if (Team != NULL) {
							Team->Remove(this, -1, false);
						}
						Assign_Target(NULL);
						Assign_Destination(NULL);
						mission = MISSION_RETREAT;
					} else {
						if (Team == NULL) {
							mission = MISSION_HUNT;
						}
					}
				} else if ((Ammo != 0 && TarCom != NULL && Get_Mission() == MISSION_ATTACK) || MissionQueue == MISSION_ATTACK) {
					mission = MISSION_ATTACK;
				} else if (In_Air()) {
					if (NavCom == NULL || CurrentMission != MISSION_ENTER) {
						if (Class->Dock.Count() > 0 && (IsInPlayfield || Team == NULL)) {
							BuildingClass * building = TryNearestDockBuilding((TypeList<BuildingTypeClass *> *)&Class->Dock, 0, 0);
							Assign_Destination(NULL);
							if (building != NULL && Transmit_Message(RADIO_HELLO, building) == RADIO_ROGER) {
								Assign_Destination(building);
								mission = MISSION_ENTER;
							} else if (Class->IsAirportBound) {
								Crash(NULL);
								return(false);
							} else {
								Assign_Destination(Good_LZ());
								mission = MISSION_MOVE;
							}
						}
					}
				}
			} else {
				if (Team != NULL) {
					return(false);
				}
				Assign_Destination(Good_LZ());
				mission = MISSION_MOVE;
			}
		}
	}

	if (Ammo == 0 && Is_Weapon_Equipped() && !HasAnyLink()) {
		BuildingClass * building = TryNearestDockBuilding((TypeList<BuildingTypeClass *> *)&Class->Dock, 0, 0);
		if (building != NULL) {
			Assign_Destination(building);
			Assign_Target(NULL);
			mission = MISSION_ENTER;
		} else if (Class->IsAirportBound) {
			Crash(NULL);
			return(false);
		}
	}
	if (HasAnyLink()) {
		mission = MISSION_ENTER;
	}

	QueueMission(mission, false);
	if (Ready_To_Commence()) {
		Commence();
	}

	return(result);
}

// FUNCTION: GAMEMD 0x00417BD0
bool AircraftClass::Active_Click_With(ActionType action, ObjectClass * object, bool is_waypoint)
{
	action = What_Action(object, is_waypoint);

	switch (action) {
		case ACTION_TOTE:
			return(Player_Assign_Mission(MISSION_MOVE, NULL, object));

		case ACTION_NOMOVE:
			return(false);

		case ACTION_ENTER:
			return(Player_Assign_Mission(MISSION_ENTER, NULL, object));

		case ACTION_SELF:
			return(Player_Assign_Mission(MISSION_UNLOAD, NULL, NULL));

		default:
			break;
	}

	return(BASECLASS::Active_Click_With(action, object, is_waypoint));
}

// FUNCTION: GAMEMD 0x00417C80
bool AircraftClass::Active_Click_With(ActionType action, Cell const & cell, Cell const & cell2, bool is_waypoint)
{
	return(BASECLASS::Active_Click_With(action, cell, cell2, is_waypoint));
}

// FUNCTION: GAMEMD 0x00417CA0
bool AircraftClass::Player_Assign_Mission(MissionType mission, AbstractClass * target, AbstractClass * destination, AbstractClass * nearby)
{
	return(BASECLASS::Player_Assign_Mission(mission, target, destination, nearby));
}

// FUNCTION: GAMEMD 0x00417CC0
ActionType AircraftClass::What_Action(ObjectClass const * target, bool disallow_force) const
{
	ActionType action = BASECLASS::What_Action(target, disallow_force);

	if (action == ACTION_TOGGLE_SELECT) {
		return(action);
	}

	if (action == ACTION_GUARD_AREA && Class->IsAirportBound) {
		action = ACTION_NONE;
	}

	if (Class->IsCarryall && House->Is_Player_Control()) {
		if (action == ACTION_SELECT || action == ACTION_NONE) {
			if (House->Is_Ally(target)) {
				if (!target->Is_Techno() || target->Owner_HouseClass()->Is_Ally(this)) {
					if (!Cargo.Is_Something_Attached() && target->RTTI == RTTI_UNIT) {
						action = ACTION_TOTE;
					}
				}
			}
		}
	}

	if (action == ACTION_NONE) {
		action = What_Action(target->Center_Coord().As_Cell(), false, disallow_force);
	}

	if (action == ACTION_SELF) {
		if (!Cargo.How_Many()) {
			action = ACTION_NONE;
		}
	} else if (action == ACTION_ATTACK && Get_Class_Weapon_Data(0)->Weapon == NULL) {
		action = ACTION_NONE;
	}

	if (House->Is_Player_Control() && action == ACTION_SELECT && target->RTTI == RTTI_BUILDING) {
		BuildingClass * building = (BuildingClass *)target;
		if (building->Class->IsCanUnitRepair) {
			if (Class->Dock.Is_In_List(building->Class) && building->HasFreeLink(this) && !building->Cargo.Is_Something_Attached() && ((AircraftClass *)this)->Transmit_Message(RADIO_CAN_LOAD, building) == RADIO_ROGER) {
				action = ACTION_ENTER;
			} else {
				action = ACTION_NO_ENTER;
			}
		}
	}

	if (Class->IsCarryall && action == ACTION_TOTE) {
		Cell cell = target->PositionCell;
		if (cell != CELL_NONE) {
			BuildingClass * building = (BuildingClass *)Map[cell].Cell_Building();
			if (building != NULL && building->Class->IsWeaponsFactory) {
				action = ACTION_NONE;
			}
		}
	} else if (action == ACTION_NOMOVE) {
		if (target->IsDisguised() && target->GetDisguiseHouse(true) == NULL && target->GetDisguise(true)->Fetch_RTTI() == RTTI_OVERLAYTYPE) {
			action = ACTION_MOVE;
		}
	} else if (action == ACTION_ATTACK) {
		if (target->Class_Of()->IsImmune) {
			action = ACTION_NOMOVE;
		}
	}

	return(action);
}

// FUNCTION: GAMEMD 0x00417F80
ActionType AircraftClass::What_Action(Cell const & cell, bool check_fog, bool disallow_force) const
{
	if (!House->Is_Player_Control()) {
		return(ACTION_NONE);
	}

	ActionType action = BASECLASS::What_Action(cell, check_fog, disallow_force);

	if (action == ACTION_ATTACK && Get_Class_Weapon_Data(0)->Weapon == NULL) {
		action = ACTION_NONE;
	}

	return(action);
}

// FUNCTION: GAMEMD 0x00417FD0
Dir256 AircraftClass::Pose_Dir(void) const
{
	return(Rule->PoseDir);
}

// FUNCTION: GAMEMD 0x00417FE0
int AircraftClass::Do_MISSION_ATTACK(void)
{
	enum {
		VALIDATE_AZ,
		PICK_ATTACK_LOCATION,
		TAKE_OFF,
		FLY_TO_POSITION,
		FIRE_AT_TARGET,
		FIRE_AT_TARGET2,
		STRAFE_SHOT2,
		STRAFE_SHOT3,
		STRAFE_SHOT4,
		STRAFE_LAST_SHOT,
		RETURN_TO_BASE
	};

	int burst;

	switch (Status) {
		case VALIDATE_AZ:
			IsLockedStraight = false;
			if (TarCom == NULL) {
				Status = RETURN_TO_BASE;
			} else {
				Status = PICK_ATTACK_LOCATION;
			}
			return(1);

		case PICK_ATTACK_LOCATION:
			IsLockedStraight = false;
			if (IsToSpendAmmo) {
				IsToSpendAmmo = false;
				Ammo--;
			}

			if (TarCom == NULL || Ammo == 0) {
				Status = RETURN_TO_BASE;
			} else {
				Assign_Destination(Good_Fire_Location(TarCom), true);
				if (NavCom != NULL) {
					Status = FLY_TO_POSITION;
				} else {
					Status = RETURN_TO_BASE;
				}
			}
			break;

		case FLY_TO_POSITION:
			if (IsToSpendAmmo) {
				IsToSpendAmmo = false;
				Ammo--;
			}
			IsLockedStraight = false;

			if (TarCom != NULL && Ammo) {
				if (Is_Strafe()) {
					if (Planar_Distance(TarCom) < Get_Class_Weapon_Data(0)->Weapon->Range) {
						Status = FIRE_AT_TARGET;
						return(1);
					}
					Assign_Destination(TarCom, true);
				} else {
					if (Is_Fighter() || !Locomotion->Is_Moving_Now()) {
						Status = FIRE_AT_TARGET;
						return(1);
					}
				}

				if (NavCom == NULL) {
					Status = PICK_ATTACK_LOCATION;
					return(1);
				}

				int distance = Planar_Distance(NavCom);
				if (distance < 2 * CELL_LEPTON_W) {
					SecondaryFacing.Set_Desired(Direction(TarCom));
					if (distance < 0x0010) {
						Status = FIRE_AT_TARGET;
						Assign_Destination(NULL, true);
					}
				} else {
					SecondaryFacing.Set_Desired(DirType().Direction(Fire_Coord(0, Coord(0, 0, 0)), NavCom->Center_Coord()));
					return(1);
				}
			} else {
				Status = RETURN_TO_BASE;
			}
			return(1);

		case FIRE_AT_TARGET:
			if (TarCom == NULL || Ammo == 0) {
				Status = RETURN_TO_BASE;
				return(1);
			}

			if (!Is_Strafe()) {
				PrimaryFacing.Set_Desired(Direction(TarCom));
				SecondaryFacing.Set_Desired(Direction(TarCom));
			}

			switch (Can_Fire(TarCom, What_Weapon_Should_I_Use(TarCom), true)) {
				case FIRE_CLOAKED:
					Do_Uncloak(false);
					break;

				case FIRE_REARM:
					break;

				case FIRE_FACING:
					if (!Ammo) {
						Status = RETURN_TO_BASE;
					} else {
						if (IsCloseEnoughToAttack(TarCom) && !Is_Strafe()) {
							if (Is_Fighter()) {
								Status = FIRE_AT_TARGET;
							} else {
								Status = Rule->IsCurleyShuffle ? PICK_ATTACK_LOCATION : FIRE_AT_TARGET;
							}
						} else {
							Status = PICK_ATTACK_LOCATION;
						}
						if (Is_Strafe()) {
							return(45);
						}
					}
					break;

				case FIRE_OK:
					IsToSpendAmmo = true;
					for (burst = 0; burst < Get_Class_Weapon_Data(What_Weapon_Should_I_Use(TarCom))->Weapon->Burst; burst++) {
						Fire_At(TarCom, What_Weapon_Should_I_Use(TarCom));
					}
					Map[TarCom->Center_Coord()].Incoming(PositionCoord, true);
					if (Is_Strafe()) {
						Status = STRAFE_SHOT2;
						IsLockedStraight = true;
						return(Get_Class_Weapon_Data(0)->Weapon->ROF);
					}
					if (Is_Fighter()) {
						Status = (Ammo <= 0) ? RETURN_TO_BASE : PICK_ATTACK_LOCATION;
						IsLockedStraight = true;
						return(Get_Class_Weapon_Data(0)->Weapon->ROF);
					}
					Status = FIRE_AT_TARGET2;
					break;

				default:
					if (!Ammo) {
						Status = RETURN_TO_BASE;
					} else {
						if (!Is_Strafe()) {
							Status = FIRE_AT_TARGET2;
						}
					}
					break;
			}
			return(1);

		case FIRE_AT_TARGET2:
			if (TarCom == NULL) {
				Status = RETURN_TO_BASE;
				return(1);
			}

			PrimaryFacing.Set_Desired(Direction(TarCom));
			SecondaryFacing.Set_Desired(Direction(TarCom));

			switch (Can_Fire(TarCom, What_Weapon_Should_I_Use(TarCom), true)) {
				case FIRE_CLOAKED:
					Do_Uncloak(false);
					break;

				case FIRE_REARM:
					break;

				case FIRE_FACING:
					if (!Ammo) {
						Status = RETURN_TO_BASE;
					} else {
						if (IsCloseEnoughToAttack(TarCom) && !Is_Strafe()) {
							Status = Rule->IsCurleyShuffle ? PICK_ATTACK_LOCATION : FIRE_AT_TARGET;
						} else {
							Status = PICK_ATTACK_LOCATION;
						}
						if (Is_Strafe()) {
							return(45);
						}
					}
					break;

				case FIRE_OK:
					Fire_At(TarCom, What_Weapon_Should_I_Use(TarCom));
					Map[TarCom->Center_Coord()].Incoming(PositionCoord, true);
					if (Ammo) {
						Status = Rule->IsCurleyShuffle ? PICK_ATTACK_LOCATION : FIRE_AT_TARGET;
					} else {
						Status = RETURN_TO_BASE;
					}
					break;

				default:
					if (!Ammo) {
						Status = RETURN_TO_BASE;
					} else {
						if (!IsCloseEnoughToAttack(TarCom)) {
							Status = PICK_ATTACK_LOCATION;
						} else {
							Status = Rule->IsCurleyShuffle ? PICK_ATTACK_LOCATION : FIRE_AT_TARGET;
						}
					}
					break;
			}
			break;

		case STRAFE_SHOT2:
			if (TarCom == NULL) {
				Status = RETURN_TO_BASE;
				return(1);
			}

			switch (Can_Fire(TarCom, What_Weapon_Should_I_Use(TarCom), true)) {
				case FIRE_OK:
				case FIRE_FACING:
				case FIRE_CLOAKED:
					break;

				case FIRE_RANGE:
					Assign_Destination(TarCom, true);
					break;

				default:
					if (!Ammo) {
						Status = RETURN_TO_BASE;
						IsLockedStraight = false;
					}
					return(1);
			}

			Fire_At(TarCom, What_Weapon_Should_I_Use(TarCom));
			Map[TarCom->Center_Coord()].Incoming(PositionCoord, true);
			Assign_Destination(TarCom, true);
			Status = STRAFE_SHOT3;
			return(Get_Class_Weapon_Data(0)->Weapon->ROF);

		case STRAFE_SHOT3:
			if (TarCom == NULL) {
				Status = RETURN_TO_BASE;
				return(1);
			}

			switch (Can_Fire(TarCom, What_Weapon_Should_I_Use(TarCom), true)) {
				case FIRE_OK:
				case FIRE_FACING:
				case FIRE_CLOAKED:
					break;

				case FIRE_RANGE:
					Assign_Destination(TarCom, true);
					break;

				default:
					if (!Ammo) {
						Status = RETURN_TO_BASE;
						IsLockedStraight = false;
					}
					return(1);
			}

			Fire_At(TarCom, What_Weapon_Should_I_Use(TarCom));
			Map[TarCom->Center_Coord()].Incoming(PositionCoord, true);
			Assign_Destination(TarCom, true);
			Status = STRAFE_SHOT4;
			return(Get_Class_Weapon_Data(0)->Weapon->ROF);

		case STRAFE_SHOT4:
			if (TarCom == NULL) {
				Status = RETURN_TO_BASE;
				return(1);
			}

			switch (Can_Fire(TarCom, What_Weapon_Should_I_Use(TarCom), true)) {
				case FIRE_OK:
				case FIRE_FACING:
				case FIRE_CLOAKED:
					break;

				case FIRE_RANGE:
					Assign_Destination(TarCom, true);
					break;

				default:
					if (!Ammo) {
						Status = RETURN_TO_BASE;
						IsLockedStraight = false;
					}
					return(1);
			}

			Fire_At(TarCom, What_Weapon_Should_I_Use(TarCom));
			Map[TarCom->Center_Coord()].Incoming(PositionCoord, true);
			Assign_Destination(TarCom, true);
			Status = STRAFE_LAST_SHOT;
			return(Get_Class_Weapon_Data(0)->Weapon->ROF);

		case STRAFE_LAST_SHOT:
			if (TarCom == NULL) {
				Status = RETURN_TO_BASE;
				return(1);
			}

			switch (Can_Fire(TarCom, What_Weapon_Should_I_Use(TarCom), true)) {
				case FIRE_OK:
				case FIRE_FACING:
				case FIRE_RANGE:
				case FIRE_CLOAKED:
					Fire_At(TarCom, What_Weapon_Should_I_Use(TarCom));
					Map[TarCom->Center_Coord()].Incoming(PositionCoord, true);
					Status = FLY_TO_POSITION;
					return((Get_Class_Weapon_Data(0)->Weapon->Range + 4 * CELL_LEPTON_W) / Class->MaxSpeed);

				default:
					if (!Ammo) {
						Status = RETURN_TO_BASE;
						IsLockedStraight = false;
					}
					break;
			}
			return(1);

		case RETURN_TO_BASE:
			IsLockedStraight = false;
			if (IsToSpendAmmo) {
				IsToSpendAmmo = false;
				if (Ammo > 0) {
					Ammo--;
				}
			}

			if (!Ammo) {
				if (IsALoaner || House->Is_Human_Player()) {
					Assign_Target(NULL);
				}
			} else if (TarCom != NULL) {
				Status = PICK_ATTACK_LOCATION;
				return(1);
			}

			{
				IsLockedStraight = false;
				int edge = House->Get_Edge();
				Cell cell = Map.Calculated_Cell((SourceType)edge, CELL_NONE, CELL_NONE, SPEED_WINGED, true, MZONE_NORMAL);
				Assign_Destination(&Map[cell], true);
			}
			IsReturningFromAttackRun = false;
			if (Airstrike != NULL && Ammo > 0) {
				QueueMission(MISSION_RETREAT, false);
			} else {
				Enter_Idle_Mode(false, true);
			}
			IsReturningFromAttackRun = true;
			return(1);

		default:
			break;
	}

	return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
}


// FUNCTION: GAMEMD 0x00418E20
AbstractClass * AircraftClass::New_LZ(AbstractClass * oldlz) const
{
	if (oldlz != NULL && (Team == NULL || !Team->Is_Leaving_Map()) && (!Is_LZ_Clear(oldlz) || !Cell_Seems_Ok(oldlz->Destination_Coord(NULL).As_Cell(), false))) {
		Coord coord = oldlz->Center_Coord();

		if (ScenarioInit) {
			return(oldlz);
		}

		for (int radius = 0; radius < Rule->LZScanRadius / CELL_LEPTON_W; radius++) {
			FacingType modifier = Random_Pick(FACING_N, FACING_NW);
			Cell lastcell(0, 0);

			for (FacingType facing = FACING_N; facing < FACING_COUNT; facing++) {
				Cell newcell = Move_Cell(Cell(coord), DirType(Facing_Dir(FacingType(facing + modifier))).As_Int() & -(DIR_STEP_8 << 8), radius);
				if (Map.In_Local_Radar(newcell)) {
					AbstractClass * newtarget = &Map[newcell];

					if (newcell != lastcell && Is_LZ_Clear(newtarget) && Cell_Seems_Ok(newcell, false)) {
						return(newtarget);
					}
					lastcell = newcell;
				}
			}
		}
	}
	return(oldlz);
}

// FUNCTION: GAMEMD 0x004190B0
RadioMessageType AircraftClass::Receive_Message(RadioClass * from, RadioMessageType message, int & param)
{
	AbstractClass * target;

	switch (CurrentMission) {
		case MISSION_RETREAT:
		case MISSION_PARADROP_APPROACH:
		case MISSION_PARADROP_OVERFLY:
		case MISSION_SPYPLANE_APPROACH:
		case MISSION_SPYPLANE_OVERFLY:
			if (Airstrike == NULL) {
				return(RADIO_STATIC);
			}
			goto proceed;
		case MISSION_GUARD:
		case MISSION_STICKY:
		case MISSION_ENTER:
		case MISSION_CAPTURE:
		case MISSION_EATEN:
		case MISSION_HARVEST:
		case MISSION_GUARD_AREA:
		case MISSION_RETURN:
		case MISSION_STOP:
		case MISSION_AMBUSH:
		case MISSION_HUNT:
		case MISSION_UNLOAD:
		case MISSION_SABOTAGE:
		case MISSION_CONSTRUCTION:
		case MISSION_DECONSTRUCTION:
		case MISSION_REPAIR:
		case MISSION_RESCUE:
		case MISSION_MISSILE:
		case MISSION_HARMLESS:
		case MISSION_OPEN:
		case MISSION_PATROL:
		case MISSION_WAIT:
		case MISSION_ATTACK_MOVE:
			goto proceed;
	}
proceed:

	switch (message) {
		case RADIO_RELOAD:
			if (Ammo >= (Class->MaxAmmo / 2) && TarCom != NULL) {
				return(RADIO_ROGER);
			}
			return(BASECLASS::Receive_Message(from, message, param));

		case RADIO_PREPARED:
			if (TarCom != NULL) {
				return(RADIO_NEGATIVE);
			}
			return((Ammo != Class->MaxAmmo) ? RADIO_NEGATIVE : RADIO_ROGER);

		case RADIO_ALL_DONE:
			return((Ammo != Class->MaxAmmo) ? RADIO_NEGATIVE : RADIO_ROGER);

		case RADIO_RUN_AWAY:
			QueueMission(MISSION_MOVE, false);
			Assign_Destination(Good_LZ());
			Transmit_Message(RADIO_OVER_OUT);
			break;

		case RADIO_MOVE_HERE:
			BASECLASS::Receive_Message(from, message, param);
			target = (AbstractClass *)param;
			if (target != NULL && target->Fetch_RTTI() == RTTI_BUILDING) {
				if (Transmit_Message(RADIO_CAN_LOAD, Dynamic_Cast<TechnoClass *>(target)) != RADIO_ROGER) {
					return(RADIO_NEGATIVE);
				}
				QueueMission(MISSION_ENTER, false);
				Assign_Destination(target);
			} else {
				QueueMission(MISSION_MOVE, false);
				Assign_Destination(target);
			}
			Commence();
			return(RADIO_ROGER);

		case RADIO_NEED_TO_MOVE:
			BASECLASS::Receive_Message(from, message, param);
			if (!Locomotion->Is_Moving() || NavCom == NULL) {
				return(RADIO_ROGER);
			}
			if (Class->IsAirportBound && NavCom->Fetch_RTTI() == RTTI_CELL && NavCom == Get_Cell_Ptr()) {
				return(RADIO_ROGER);
			}
			return(RADIO_NEGATIVE);

		case RADIO_IM_IN:
			if (Cargo.How_Many() == Class->Max_Passengers()) {
				Door.Close_Door(Class->DeployTime);
			}
			if (Counts_As_Civ_Evac(from)) {
				Assign_Target(NULL);
				Assign_Destination(NULL);
				QueueMission(MISSION_RETREAT, false);
			}
			return(RADIO_ATTACH);

		case RADIO_DOCKING:
			if (Class->Max_Passengers() > 0 && Cargo.How_Many() < Class->Max_Passengers()) {
				BASECLASS::Receive_Message(from, message, param);

				if (!Locomotion->Is_Moving()) {
					Door.Open_Door(Class->DeployTime);

					if (Transmit_Message(RADIO_NEED_TO_MOVE, from) == RADIO_ROGER) {
						param = (int)this;
						if (Transmit_Message(RADIO_MOVE_HERE, param, from) != RADIO_ROGER) {
							Transmit_Message(RADIO_OVER_OUT, from);
							return(RADIO_ROGER);
						}
						Radio_Link(0)->Unselect();
					}
				}
				return(RADIO_ROGER);
			}
			break;

		case RADIO_CAN_LOAD:
			if (Class->Max_Passengers() == 0 || from == NULL || !House->Is_Ally(from)) {
				return(RADIO_STATIC);
			}
			return((Cargo.How_Many() < Class->Max_Passengers()) ? RADIO_ROGER : RADIO_NEGATIVE);

		case RADIO_UNLOADED:
			if (Class->IsCarryall && Get_Mission() == MISSION_MOVE && IsTethered) {
				if ((Cargo.Is_Something_Attached() && Cargo.Attached_Object() == from) || NavCom == from) {
					return(RADIO_NEGATIVE);
				}
			}
			break;

		default:
			break;
	}

	return(BASECLASS::Receive_Message(from, message, param));
}

// FUNCTION: GAMEMD 0x004195A0
FacingType AircraftClass::Desired_Load_Dir(ObjectClass * object, Cell & moveto) const
{
	static FacingType _toface[FACING_COUNT] = {FACING_S, FACING_SW, FACING_SE, FACING_W, FACING_E, FACING_NW, FACING_NE, FACING_N};

	moveto = CELL_NONE;

	Cell center = Center_Coord().As_Cell();
	for (int face = FACING_N; face < FACING_COUNT; face++) {
		moveto = AdjacentCell[(int)_toface[face] & 7] + center;
		if (Map.In_Radar(moveto) && (object->Center_Coord().As_Cell() == moveto || Map[moveto].Is_Clear_To_Move(SPEED_FOOT, false, false))) {
			return(FACING_N);
		}
	}
	return(FACING_N);
}

// FUNCTION: GAMEMD 0x004196B0
MoveType AircraftClass::Can_Enter_Cell(CellClass const * cell, FacingType, int cell_height, CellClass const *, bool) const
{
	if (Team && Team->Is_Leaving_Map() && !Map.In_Local_Radar(cell)) return(MOVE_OK);

	ObjectClass const * occupier = cell->Cell_Occupier();

	if (occupier == NULL ||
		!occupier->Is_Techno() ||
		((TechnoClass *)occupier)->House->Is_Ally(House) ||
		(((TechnoClass *)occupier)->Cloak != CLOAKED &&
			(ScenarioInit == 0 && (occupier->RTTI != RTTI_BUILDING || !((BuildingClass*)occupier)->Class->IsInvisible)) )
		) {

		if (!cell->Is_Clear_To_Move(SPEED_WINGED, false, false)) return(MOVE_NO);
	}

	if (Session.Type == GAME_NORMAL && IsOwnedByPlayer && !IsALoaner && Map.Is_Shrouded(cell->Center_Coord())) {
		return(MOVE_NO);
	}

	return(MOVE_OK);
}

// FUNCTION: GAMEMD 0x004197C0
AbstractClass * AircraftClass::Good_Fire_Location(AbstractClass * target) const
{
	if (target != NULL) {
		if (((AircraftClass *)this)->Is_Strafe()) {
			return(target);
		}

		int range = Weapon_Range(0);
		Coord tcoord = target->Center_Coord();
		Cell bestcell = CELL_NONE;
		Cell best2cell = CELL_NONE;
		int bestval = -1;
		int best2val = -1;

		Coord altcoord = COORD_NONE;
		if (target->AbstractFlags & ABSTRACT_FOOT) {
			AbstractClass * alttarg = ((FootClass *)target)->NavCom;
			if (alttarg != NULL) {
				altcoord = alttarg->Center_Coord();
			}
		}

		for (int r = range-CELL_LEPTON; r > CELL_LEPTON; r -= CELL_LEPTON) {
			for (int face = 0; face < DIR_MAX; face += DIR_STEP_16) {
				Coord newcoord = Move_Coord(tcoord, (Dir256)face, r);
				Cell newcell = newcoord.As_Cell();

				if (Map.In_Local_Radar(newcell) && (Session.Type != GAME_NORMAL || IsALoaner || Map[newcell].IsVisible) && Cell_Seems_Ok(newcell, true)) {
					int dist;
					if (altcoord != COORD_NONE) {
						dist = Point2D(newcoord).Distance_To(Point2D(altcoord));
					} else {
						dist = Point2D(Center_Coord()).Distance_To(Point2D(newcoord));
					}
					if (bestval == -1 || dist < bestval) {
						best2val = bestval;
						best2cell = bestcell;
						bestval = dist;
						bestcell = newcell;
					}
				}
			}
			if (bestval != -1) break;
		}

		if (best2val == -1) {
			best2cell = bestcell;
		}

		if (bestval != -1) {
			if (Percent_Chance(50)) {
				return(&Map[bestcell]);
			} else {
				return(&Map[best2cell]);
			}
		}
	}
	return(NULL);
}

// FUNCTION: GAMEMD 0x00419B00
bool AircraftClass::Cell_Seems_Ok(Cell const & cell, bool strict) const
{
	if (!Map.In_Local_Radar(cell)) {
		return(true);
	}

	if (Class->Spawned) {
		TechnoClass * techno = Map[cell].Cell_Techno();
		if (techno != NULL) {
			if (techno->SpawnManager != NULL || techno->Techno_Type_Class()->Spawned) {
				return(true);
			}
		}
	}

	if (Class->IsAirportBound) {
		return(true);
	}

	bool is_toting = (Class->IsCarryall && NavCom != NULL && NavCom->Fetch_RTTI() == RTTI_UNIT);

	AbstractClass * astarget = &Map[cell];
	for (int index = 0; index < Feet.Count(); index++) {
		AircraftClass * air = (AircraftClass *)Feet[index];
		if (air && (!is_toting || NavCom != air) && (strict || air != this) && !air->IsInLimbo && air->IsDown) {
			if (air->PositionCell == cell || air->NavCom == astarget) {
				return(false);
			}
		}
	}
	return(true);
}

// The object as a building, or NULL when it is not one.
// FUNCTION: GAMEMD 0x00419C80
int AircraftClass::Do_MISSION_ENTER(void)
{
	enum {
		INITIAL,
		TAKEOFF,
		ALTITUDE,
		STACK,
		DOWNWIND,
		CROSSWIND,
		TRAVEL,
		LANDING
	};

	if (Get_Height_AGL() == 0 && Class->IsAirportBound && NavCom != NULL && NavCom != Get_Cell_Ptr()->Cell_Building()) {
		DockNowHeadingTo = As_Building(NavCom);
		Transmit_Message(RADIO_OVER_OUT);
		QueueMission(MISSION_MOVE, true);
		return(1);
	}

	if (Get_Height_AGL() > 0 && DockNowHeadingTo != NavCom && NavCom != NULL && NavCom->Fetch_RTTI() == RTTI_BUILDING) {
		DockNowHeadingTo = As_Building(NavCom);
	}

	if (NavCom == NULL && In_Which_Layer() != LAYER_GROUND) {
		if (Transmit_Message(RADIO_DOCKING) != RADIO_ROGER && !Move_To_Object_Nearby()) {
			Enter_Idle_Mode();
			return(1);
		}
	}

	switch (Status) {
		case INITIAL:
			Status = TRAVEL;
			IsCarryallNotLanding = true;
			break;

		case TAKEOFF:
		case ALTITUDE:
		case STACK:
		case DOWNWIND:
		case CROSSWIND:
			IsCarryallNotLanding = true;
			break;

		case TRAVEL:
			if (Class->IsAirportBound && Get_Height_AGL() != 0) {
				Transmit_Message(RADIO_DOCKING);
			}
			if (!HasAnyLink()) {
				if (!Move_To_Object_Nearby()) {
					if (Locomotion->Get_Status() == 1) {
						Status = LANDING;
						IsCarryallNotLanding = true;
					}
					if (MissionQueue == MISSION_NONE) {
						Assign_Destination(NULL);
						Enter_Idle_Mode();
						IsCarryallNotLanding = true;
						break;
					} else {
						IsCarryallNotLanding = true;
					}
				}
				IsCarryallNotLanding = true;
				break;
			} else {
				if (Locomotion->Get_Status() == 1 || (Class->IsAirportBound && Get_Height_AGL() == 0)) {
					Status = LANDING;
					IsCarryallNotLanding = false;
				}
				return(3);
			}
			break;

		case LANDING:
			if (Locomotion->Get_Status() == 1) {
				AbstractClass * target = NavCom;
				if (target != NULL) {
					Coord nav = (target->Fetch_RTTI() == RTTI_BUILDING) ? ((ObjectClass *)target)->Docking_Coord(this) : NavCom->Center_Coord();
					Coord pos = PositionCoord;
					int x = nav.X - pos.X;
					int y = nav.Y - pos.Y;
					x = x > 0 ? min(5, x) : max(-5, x);
					y = y > 0 ? min(5, y) : max(-5, y);
					pos += Coord(x, y, 0);
					PositionCoord = pos;
				}
				IsCarryallNotLanding = true;
			} else {
				IsCarryallNotLanding = true;
				switch (Transmit_Message(RADIO_IM_IN)) {
					case RADIO_ROGER:
						if (Class->IsCarryall && Cargo.Is_Something_Attached()) {
							TechnoClass * contact = Radio_Link(0);
							TechnoClass * cargo = Cargo.Detach_Object();
							Transmit_Message(RADIO_OVER_OUT);
							if (cargo->Transmit_Message(RADIO_HELLO, contact) == RADIO_ROGER) {
								Cargo.Attach((FootClass *)cargo);
								Mark(MARK_UP);
								Drop_Off_Cargo();
								Mark(MARK_DOWN);
							} else {
								Assign_Destination(Good_LZ());
							}
							QueueMission(MISSION_MOVE, false);
						} else {
							QueueMission(MISSION_GUARD, false);
						}
						break;

					case RADIO_ATTACH:
						Limbo();
						Radio_Link(0)->Cargo.Attach(this);
						break;

					default:
						Enter_Idle_Mode();
				}
			}
			break;

		default:
			break;
	}
	return(1);
}



// FUNCTION: GAMEMD 0x0041A160
AbstractClass * AircraftClass::Good_LZ(void) const
{
	Cell bestcell = Cell(0, 0);
	int bestdist = -1;
	int index;

	if (Class->Dock.Count() > 0) {
		int count = House->Buildings.Count();
		for (index = 0; index < count; index++) {
			BuildingClass * building = House->Buildings[index];

			if (building && !building->IsInLimbo) {
				int dist = Distance(building->Center_Coord());
				if (building->Class == Class->Dock[0]) {
					dist /= 4;
				}
				if (bestdist == -1 || dist < bestdist) {
					Cell cell = building->Get_Cell();
					cell = Map.Nearby_Location(cell, SPEED_FOOT, Map.Get_Cell_Zone(&cell), MZONE_NORMAL, false, Point2D(3, 3));
					if (cell != CELL_NONE) {
						bestdist = dist;
						bestcell = cell;
					}
				}
			}
		}
	}

	if (bestdist != -1) {
		if (bestdist < CELL_LEPTON) {
			Cell cell = Map.Nearby_Location(Get_Cell(), SPEED_FOOT, Map.Get_Cell_Zone(&Get_Cell()));
			return(&Map[cell]);
		}
		return(&Map[bestcell]);
	}

	if (bestdist == -1) {
		for (index = 0; index < Objects.Count(); index++) {
			TechnoClass * techno = Dynamic_Cast<TechnoClass *>(Objects[index]);
			if (techno && !techno->IsInLimbo && techno->House == House && techno != (AircraftClass *)this) {
				int dist = Distance_To(techno);
				if (bestdist == -1 || dist < bestdist) {
					Cell cell = techno->Get_Cell();
					cell = Map.Nearby_Location(cell, SPEED_FOOT, Map.Get_Cell_Zone(&cell));
					if (cell != CELL_NONE) {
						bestdist = dist;
						bestcell = cell;
					}
				}
			}
		}
	}

	if (bestdist != -1) {
		return(&Map[bestcell]);
	}

	return(&Map[(Coord const &)PositionCoord]);
}

// FUNCTION: GAMEMD 0x0041A570
DirType AircraftClass::Fire_Direction(void) const
{
	return(SecondaryFacing.Current());
}

// FUNCTION: GAMEMD 0x0041A590
void AircraftClass::Scatter(Coord const & , bool, bool )
{
	if (!Current_Mission_Control().IsScatter) return;

	Enter_Idle_Mode();
}

bool GuardRearmAtZeroAmmo;
bool GuardRearmBelowHalfAmmo;

// FUNCTION: GAMEMD 0x0041A5C0
int AircraftClass::Do_MISSION_GUARD(void)
{
	if (Get_Height_AGL() == Class->Flight_Level()) {
		if (Team) {
			if (NavCom != NULL) {
				IsCarryallNotLanding = true;
				QueueMission(MISSION_MOVE, false);
			}
			return(Current_Mission_Control().Normal_Delay());
		}

		if (Get_Class_Weapon_Data(0)->Weapon == NULL) {
			Assign_Destination(&Map[(Coord const &)PositionCoord]);
			QueueMission(MISSION_MOVE, false);
			return(1);
		}
		if (Team == NULL) {
			IsCarryallNotLanding = true;
			Enter_Idle_Mode();
		}
		return(1);
	}

	bool rearm;
	if (GuardRearmAtZeroAmmo) {
		rearm = (Ammo == 0 && Is_Weapon_Equipped());
	} else if (GuardRearmBelowHalfAmmo) {
		rearm = (Is_Weapon_Equipped() && Ammo < Class->MaxAmmo / 2);
	} else {
		rearm = (Is_Weapon_Equipped() && Ammo < Class->MaxAmmo);
	}

	if (rearm && !HasAnyLink()) {
		BuildingClass * building = TryNearestDockBuilding((TypeList<BuildingTypeClass *> *)&Class->Dock, 0, 0);
		if (building != NULL) {
			QueueMission(MISSION_ENTER, false);
			Assign_Destination(building);
			Assign_Target(NULL);
			return(1);
		}
	}

	if (Ammo != -1 && Ammo < (Class->MaxAmmo / 2) && HasAnyLink()) {
		if (Radio_Link(0)->Fetch_RTTI() == RTTI_BUILDING && ((BuildingClass *)Radio_Link(0))->Class->IsCanUnitReload) {
			return(1);
		}
	}

	if (TarCom != NULL) {
		QueueMission(MISSION_ATTACK, false);
		return(1);
	}

	if (!Is_Weapon_Equipped()) {
		return(TICKS_PER_SECOND*3);
	}

	if (Get_Height_AGL() == 0 && !HasAnyLink()) {
		return(TICKS_PER_SECOND*3);
	}

	if (!House->Is_Human_Player()) {
		AbstractClass * target = House->Find_Juicy_Target(PositionCoord);

		if (target != NULL) {
			Assign_Target(target);
			QueueMission(MISSION_ATTACK, false);
		}
	}

	if (House->Is_Human_Player() && !In_Air()) {
		return(Current_Mission_Control().Normal_Delay() + Random_Pick(0, 2));
	}

	return(BASECLASS::Do_MISSION_GUARD());
}

// FUNCTION: GAMEMD 0x0041A940
int AircraftClass::Do_MISSION_GUARD_AREA(void)
{
	if (Get_Height_AGL() == Class->Flight_Level()) {
		if (Team == NULL) Enter_Idle_Mode();
		return(1);
	}
	if (Ammo == 0 && Is_Weapon_Equipped() && !HasAnyLink()) {
		Enter_Idle_Mode();
	}
	if (TarCom != NULL) {
		QueueMission(MISSION_ATTACK, false);
		return(1);
	}
	return(BASECLASS::Do_MISSION_GUARD_AREA());
}

// FUNCTION: GAMEMD 0x0041A9E0
FireErrorType AircraftClass::Can_Fire(AbstractClass * target, int which, bool check_range) const
{
	FireErrorType fire = BASECLASS::Can_Fire(target, which, check_range);
	if (fire != FIRE_OK) {
		return(fire);
	}

	if (Passenger && !Cargo.Is_Something_Attached()) {
		return(FIRE_AMMO);
	}

	DirType dir = SecondaryFacing.Current();
	if (!((AircraftClass *)this)->Is_Fighter()) {
		dir -= Direction(target);
		if (DIR_STEP_32 < dir) {
			return(FIRE_FACING);
		}
	}

	return(FIRE_OK);
}

// FUNCTION: GAMEMD 0x0041AA80
void AircraftClass::Assign_Destination(AbstractClass * dest, bool immediate)
{
	if (dest != NULL) {
		if (dest->In_Air()) {
			dest = NULL;
		} else {
			if (dest->What_Am_I() == RTTI_BUILDING && (Get_Mission() == MISSION_ENTER || MissionQueue == MISSION_ENTER)) {
				BuildingClass * destination = (BuildingClass *)dest;

				if (!HasAnyLink()) {
					if (!destination->HasFreeLink(this)) {
						Assign_Archive_Target(dest);

						if (destination->Class->IsHelipad) {
							dest = TryNearestDockBuilding((TypeList<BuildingTypeClass *> *)&Class->Dock, 0, 0);

							Assign_Destination(NULL);

							MissionType mission = MISSION_MOVE;
							if (dest != NULL && Transmit_Message(RADIO_CAN_LOAD, (TechnoClass *)dest) == RADIO_ROGER) {
								Transmit_Message(RADIO_HELLO, (TechnoClass *)dest);
								mission = MISSION_ENTER;
							} else {
								dest = Good_LZ();
							}
							QueueMission(mission, false);
							if (Ready_To_Commence()) {
								Commence();
							}
						}

						if (destination->Class->IsCanUnitRepair) {
							QueueUpToEnter = destination;
							dest = NULL;
						}
					} else {
						if (Transmit_Message(RADIO_DOCKING, (TechnoClass *)dest) != RADIO_ROGER) {
							Transmit_Message(RADIO_OVER_OUT);
							if (((BuildingClass *)dest)->Class->IsCanUnitRepair || ((BuildingClass *)dest)->Class->IsCanUnitReload) {
								Assign_Archive_Target(dest);
								dest = NULL;
							}
						}

						if (destination->Class->IsCanUnitRepair || destination->Class->IsCanUnitReload) {
							if (NavCom != NULL) {
								Assign_Archive_Target(NavCom);
							}
						} else {
							Assign_Archive_Target(dest);
						}
					}
				} else {
					TechnoClass * building = Dynamic_Cast<TechnoClass *>(dest);
					if (building != NULL) {
						if (!building->HasFreeLink(this)) {
							Assign_Archive_Target(dest);
						} else if (!building->ContainsLink(this)) {
							if (Transmit_Message(RADIO_DOCKING) == RADIO_ROGER) {
								return;
							}
							Transmit_Message(RADIO_OVER_OUT);
							if (((BuildingClass *)dest)->Class->IsCanUnitRepair || ((BuildingClass *)dest)->Class->IsCanUnitReload) {
								Assign_Archive_Target(dest);
								dest = NULL;
							}
						}
					}
				}
			}

			CellClass * cellptr = Get_Cell_Ptr();
			if (!cellptr->IsUnderBridge) {
				BuildingClass * occupier = (BuildingClass *)cellptr->Cell_Occupier();

				while (occupier != NULL) {
					if (occupier != (BuildingClass *)this && occupier->Fetch_RTTI() == RTTI_BUILDING) {
						break;
					}
					occupier = (BuildingClass *)occupier->Next;
				}

				if (occupier != NULL && (occupier->Class->IsCanUnitRepair || occupier->Class->IsCanUnitReload)) {
					if (!Locomotion->Is_Powered() && !House->IonSensitivesShouldBeOffline()) {
						Locomotion->Power_On();
					}

					if (Radio_Link(0) == (TechnoClass *)occupier && dest != Radio_Link(0)) {
						Transmit_Message(RADIO_OVER_OUT);
					}
				}
			}
		}
	}

	BASECLASS::Assign_Destination(dest, immediate);
}

// FUNCTION: GAMEMD 0x0041ADC0
LayerType AircraftClass::In_Which_Layer(void) const
{
	return(Locomotion->In_Which_Layer());
}

// FUNCTION: GAMEMD 0x0041ADF0
void AircraftClass::Look(bool incremental, bool dont_map)
{
	Coord coord;
	int sight_range = Class->SightRange;
	if (Get_Height_AGL() == 0) {
		sight_range = 1;
	}

	if (sight_range) {
		coord = PositionCoord;
		Map.Sight_From(&coord, sight_range, House, incremental, dont_map, false, true, false);
		coord = PositionCoord;
		Map.Sight_From(&coord, sight_range, House, incremental, dont_map, false, true, true);
	} else {
		if (Scen->Special.IsFogOfWar) {
			sight_range = Rule->AircraftFogReveal;
			coord = PositionCoord;
			Map.Sight_From(&coord, sight_range, House, false, false, true, Get_Height_AGL() < (Rule->FlightLevel / 2), false);
			coord = PositionCoord;
			Map.Sight_From(&coord, sight_range, House, false, false, true, Get_Height_AGL() < (Rule->FlightLevel / 2), true);
		}
	}
}

// FUNCTION: GAMEMD 0x0041AF80
void AircraftClass::Write_INI(CCINIClass & ini)
{
	ini.Clear(INI_NAME);

	for (int index = 0; index < Aircraft.Count(); index++) {
		AircraftClass * air = Aircraft[index];
		if (air != NULL && !air->IsInLimbo && air->IsActive) {
			char uname[10];
			char buf[128];

			sprintf(uname, "%d", index);
			sprintf(buf, "%s,%s,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d",
				(char const *)air->House->IniName,
				(char const *)air->Class->IniName,
				(int)(air->HealthRatio * 256),
				air->PositionCell.X,
				air->PositionCell.Y,
				air->PrimaryFacing.Current().As_Dir256(),
				MissionClass::Mission_Name(air->Get_Mission()),
				(air->Tag != NULL) ? (char const *)air->Tag->Class->IniName : "None",
				air->Veterancy.To_Integer(),
				air->Group,
				air->IsTeamRecruitable,
				air->IsAutocreateRecruitable
				);
			ini.Put_String(INI_NAME, uname, buf);
		}
	}
}

// FUNCTION: GAMEMD 0x0041B110
void AircraftClass::Read_INI(CCINIClass & ini)
{
	AircraftClass * air;
	int inhouse;
	AircraftType classid;
	char buf[128];

	ini.Reset();

	int counter = ini.Entry_Count(INI_NAME);

	for (int index = 0; index < counter; index++) {
		char const * entry = ini.Get_Entry(INI_NAME, index);

		ini.Get_String(INI_NAME, entry, NULL, buf, sizeof(buf));

		inhouse = HouseClass::FindIndexByName(strtok(buf, ","));
		if (inhouse != HOUSE_NONE) {
			classid = AircraftTypeClass::From_Name(strtok(NULL, ","));

			if (classid != AIRCRAFT_NONE) {
				HouseClass * inhousep = Houses[inhouse];

				air = new AircraftClass(AircraftTypes[classid], inhousep);
				if (air) {
					int strength = atoi(strtok(NULL, ","));

					Cell cell;
					if (NewINIFormat >= 4) {
						unsigned short x = atoi(strtok(NULL, ","));
						unsigned short y = atoi(strtok(NULL, ","));
						cell = Cell(x, y);
					} else {
						int c = atoi(strtok(NULL, ","));
						cell = Cell(c);
					}

					Coord coord = cell.As_Coord();

					Dir256 dir = (Dir256)atoi(strtok(NULL, ","));

					MissionType mission = MissionClass::Mission_From_Name(strtok(NULL, ","));

					TagTypeClass * tp = TagTypeClass::From_Name(strtok(NULL, ","));
					if (tp != NULL) {
						TagClass * tt = Find_Or_Make(tp);
						if (tt != NULL) {
							air->Attach_Tag(tt);
						}
					}

					char * token = strtok(NULL, ",");
					if (token != NULL) {
						air->Veterancy.From_Integer(atoi(token));
					}

					token = strtok(NULL, ",");
					if (token != NULL) {
						air->Group = atoi(token);
					}

					token = strtok(NULL, ",");
					if (token != NULL) {
						air->IsTeamRecruitable = atoi(token) != 0;
					}

					token = strtok(NULL, ",");
					if (token != NULL) {
						air->IsAutocreateRecruitable = atoi(token) != 0;
					}

					if (air->Unlimbo(coord, dir)) {
						air->Strength = (int)((double)(float)strength * air->Class->MaxStrength / 256.0);
						if (air->Strength > air->Class->MaxStrength - 3) air->Strength = air->Class->MaxStrength;
						if (air->Strength == 0) air->Strength = 1;
						air->EstimatedHealth = air->Strength;
						air->QueueMission(mission, false);
						air->Commence();
					} else {
						delete air;
					}
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0041B430
HRESULT STDMETHODCALLTYPE AircraftClass::Load(IStream * stream)
{
	TargetTracker.Remove_Index(Fetch_ID());
	HRESULT result = BASECLASS::Load(stream);
	if (SUCCEEDED(result)) {
		ILocomotion * locomotion = Locomotion;

		new (this) AircraftClass(NoInitClass());

		Locomotion = locomotion;
		locomotion->Release();

		TargetTracker.Add_Index(Fetch_ID(), this);

		Swizzle_Pointer(&Class);
		Swizzle_Pointer(&DockNowHeadingTo);

		result = S_OK;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x0041B5C0
HRESULT STDMETHODCALLTYPE AircraftClass::Save(IStream * stream, int cleardirty)
{
	return(BASECLASS::Save(stream, cleardirty));
}

// FUNCTION: GAMEMD 0x0041B5E0
bool AircraftClass::Ready_To_Commence(void) const
{
	if (CurrentMission != MISSION_STICKY && CurrentMission != MISSION_RESCUE && (!IsLockedStraight || CurrentMission == MISSION_SPYPLANE_APPROACH)) {
		if (IsCarryallNotLanding) {
			return(true);
		}
		return(false);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0041B610
void AircraftClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(Passenger);
	crc(unknown_bool_6D0);
	crc(unknown_bool_6D1);
	crc((int)NumParadropsLeft);
}

// FUNCTION: GAMEMD 0x0041B660
void AircraftClass::Detach(AbstractClass const * target, bool all)
{
	BASECLASS::Detach(target, all);
	if (DockNowHeadingTo == target) {
		DockNowHeadingTo = NULL;
	}
	if (Class == target) {
		Class = NULL;
	}
}

// FUNCTION: GAMEMD 0x0041B6A0
LONG STDMETHODCALLTYPE AircraftClass::Landing_Altitude(void)
{
	if (Class->IsCarryall && !Cargo.Is_Something_Attached() && HasAnyLink()) {
		TechnoClass * tptr = Radio_Link_Const(0);
		if (Get_Mission() == MISSION_ENTER) {
			if (tptr != NULL && tptr->Fetch_RTTI() == RTTI_BUILDING) {
				BuildingClass * bptr = (BuildingClass *)tptr;
				if (bptr->Class->IsCanUnitRepair || bptr->Class->IsHelipad) {
					return(0);
				}
			}
		}
	}

	if ((HasAnyLink() && Class->IsCarryall) || (Cargo.Is_Something_Attached() && Class->IsCarryall)) {
		return(100);
	}

	return(0);
}

// FUNCTION: GAMEMD 0x0041B760
LONG STDMETHODCALLTYPE AircraftClass::Landing_Direction(void)
{
	if (HasAnyLink()) {
		TechnoClass * tptr = Radio_Link_Const(0);
		return(tptr->PrimaryFacing.Current().As_Dir8());
	}
	if (Cargo.Is_Something_Attached()) {
		return(SecondaryFacing.Current().As_Dir8());
	}
	return(Rule->PoseDir);
}

// FUNCTION: GAMEMD 0x0041B7D0
BOOL STDMETHODCALLTYPE AircraftClass::Is_Loaded(void)
{
	return(Cargo.Is_Something_Attached());
}

// FUNCTION: GAMEMD 0x0041B7F0
LONG STDMETHODCALLTYPE AircraftClass::Is_Strafe(void)
{
	const WeaponDataStruct * data = Get_Class_Weapon_Data(0);
	if (data == NULL) {
		return(false);
	}
	WeaponTypeClass *weapon = data->Weapon;
	if (weapon == NULL) {
		return(false);
	}
	if (weapon->Bullet->ROT > 1) {
		return(false);
	}
	if (weapon->Bullet->IsInvisible) {
		return(false);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x0041B840
LONG STDMETHODCALLTYPE AircraftClass::Is_Fighter(void)
{
	return(Class->IsFighter != false);
}

// FUNCTION: GAMEMD 0x0041B860
LONG STDMETHODCALLTYPE AircraftClass::Is_Locked(void)
{
	return(IsLockedStraight);
}

// FUNCTION: GAMEMD 0x0041B870
bool AircraftClass::Commence(void)
{
	if (CurrentMission != MISSION_SPYPLANE_APPROACH) {
		IsLockedStraight = false;
	}
	return(BASECLASS::Commence());
}

// FUNCTION: GAMEMD 0x0041B890
bool AircraftClass::Should_Delete_Off_Map(void)
{
	if ((TarCom == NULL || CurrentMission == MISSION_SPYPLANE_OVERFLY) && IsInPlayfield &&
		Get_Mission() != MISSION_PARADROP_APPROACH && Get_Mission() != MISSION_PARADROP_OVERFLY) {
		if ((Team == NULL && IsALoaner) || (Team != NULL && Team->Is_Leaving_Map())) {
			return(true);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0041B900
void AircraftClass::Reduce_Ammunition(void)
{
}

// FUNCTION: GAMEMD 0x0041B910
bool AircraftClass::Considered_Vehicle(void) const
{
	return(On_Ground());
}

// FUNCTION: GAMEMD 0x0041B920
bool AircraftClass::In_Air(void) const
{
	if (Class == Rule->V3Rocket.Type || Class == Rule->DMisl.Type) {
		return(Locomotion->Is_Moving_Now() != 0);
	}
	return(BASECLASS::In_Air());
}

// FUNCTION: GAMEMD 0x0041B980
bool AircraftClass::On_Ground(void) const
{
	if (Class == Rule->V3Rocket.Type || Class == Rule->DMisl.Type) {
		return(Locomotion->Is_Moving_Now() == 0);
	}
	return(BASECLASS::On_Ground());
}

// FUNCTION: GAMEMD 0x0041B9E0
bool AircraftClass::IsNotWarpingIn(void) const
{
	return(IsReturningFromAttackRun);
}

// FUNCTION: GAMEMD 0x0041B9F0
void AircraftClass::Set_Mission(MissionType mission)
{
	switch (CurrentMission) {
		case MISSION_RETREAT:
		case MISSION_PARADROP_APPROACH:
		case MISSION_PARADROP_OVERFLY:
		case MISSION_SPYPLANE_APPROACH:
		case MISSION_SPYPLANE_OVERFLY:
			if (Airstrike == NULL) {
				switch (mission) {
					case MISSION_RETREAT:
					case MISSION_PARADROP_APPROACH:
					case MISSION_PARADROP_OVERFLY:
					case MISSION_SPYPLANE_APPROACH:
					case MISSION_SPYPLANE_OVERFLY:
						break;

					default:
						return;
				}
			}
			break;
	}
	BASECLASS::Set_Mission(mission);
}

// FUNCTION: GAMEMD 0x0041BA90
void AircraftClass::QueueMission(MissionType mission, bool start)
{
	switch (CurrentMission) {
		case MISSION_RETREAT:
		case MISSION_PARADROP_APPROACH:
		case MISSION_PARADROP_OVERFLY:
		case MISSION_SPYPLANE_APPROACH:
		case MISSION_SPYPLANE_OVERFLY:
			if (Airstrike == NULL) {
				switch (mission) {
					case MISSION_RETREAT:
					case MISSION_PARADROP_APPROACH:
					case MISSION_PARADROP_OVERFLY:
					case MISSION_SPYPLANE_APPROACH:
					case MISSION_SPYPLANE_OVERFLY:
						break;

					default:
						return;
				}
			}
			break;
	}
	BASECLASS::QueueMission(mission, start);
}

// FUNCTION: GAMEMD 0x0041BB30
void AircraftClass::Override_Mission(MissionType mission, AbstractClass * tarcom, AbstractClass * navcom)
{
	switch (CurrentMission) {
		case MISSION_RETREAT:
		case MISSION_PARADROP_APPROACH:
		case MISSION_PARADROP_OVERFLY:
		case MISSION_SPYPLANE_APPROACH:
		case MISSION_SPYPLANE_OVERFLY:
			if (Airstrike == NULL) {
				switch (mission) {
					case MISSION_RETREAT:
					case MISSION_PARADROP_APPROACH:
					case MISSION_PARADROP_OVERFLY:
					case MISSION_SPYPLANE_APPROACH:
					case MISSION_SPYPLANE_OVERFLY:
						break;

					default:
						return;
				}
			}
			break;
	}
	BASECLASS::Override_Mission(mission, tarcom, navcom);
}

// FUNCTION: GAMEMD 0x0041BBD0
BuildingClass * AircraftClass::TryNearestDockBuilding(TypeList<BuildingTypeClass *> * list, unsigned unused, unsigned allowbusy) const
{
	if (Class->IsAirportBound && DockNowHeadingTo != NULL) {
		if (((AircraftClass *)this)->Transmit_Message(RADIO_CAN_LOAD, DockNowHeadingTo) != RADIO_ROGER) {
			((AircraftClass *)this)->DockNowHeadingTo = NULL;
		} else {
			return(DockNowHeadingTo);
		}
	}
	return(((AircraftClass *)this)->DockNowHeadingTo = BASECLASS::TryNearestDockBuilding(list, 0, allowbusy));
}

extern BulletClass * __fastcall Create_Bullet(BulletTypeClass const * type, AbstractClass * target, TechnoClass * payback, int strength, WarheadTypeClass const * warhead, int max_speed, bool bright);

// FUNCTION: GAMEMD 0x0041BC30
bool AircraftClass::Handle_Notification(DWORD message, DWORD extra)
{
	if (IsAttackedByLocomotor) {
		int strength = Rule->CurrentStrengthDamage ? Strength : Class->MaxStrength;
		int damage = (int)(strength * Rule->FallingDamageMultiplier);
		if (damage < 0) damage = 0;

		TechnoClass * payback = this;
		if (BeingManipulatedBy != NULL) {
			payback = BeingManipulatedBy;
		}

		BulletClass * bullet = Create_Bullet(Rule->DeathWeapon->Bullet, this, payback, damage, Rule->C4Warhead, 0, true);
		Coord coord = Center_Coord();
		coord.Z -= Get_Height_AGL();
		if (bullet != NULL) {
			bullet->Limbo();
			bullet->Detonate(coord);
			bullet->Release();
		}

		if (BeingManipulatedBy != NULL) {
			Record_The_Kill(BeingManipulatedBy);
		} else if (ChronoWarpedByHouse != NULL) {
			Record_House_Kill(ChronoWarpedByHouse);
		}

		coord = Center_Coord();
		bullet = Create_Bullet(Rule->DeathWeapon->Bullet, this, payback, damage, Rule->C4Warhead, 0, true);
		if (bullet != NULL) {
			bullet->Limbo();
			bullet->Detonate(coord);
			bullet->Release();
		}

		Delete_Me();
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0041BDD0
// ObjectClass::Target_Coord

// FUNCTION: GAMEMD 0x0041BE00
// ObjectClass::Render_Coord

// FUNCTION: GAMEMD 0x0041BE30
// ObjectClass::Exit_Coord

// FUNCTION: GAMEMD 0x0041BE60
// ObjectClass::GetDisguise

// FUNCTION: GAMEMD 0x0041BE70
// ObjectClass::GetDisguiseHouse

// FUNCTION: GAMEMD 0x0041BE80
// ObjectClass::Draw_Radial_Indicator

// FUNCTION: GAMEMD 0x0041BE90
// ObjectClass::Assign_Mission

// FUNCTION: GAMEMD 0x0041BEA0
// ObjectClass::Get_Cell

// FUNCTION: GAMEMD 0x0041BEE0
// TechnoClass::Is_Move_Override

// FUNCTION: GAMEMD 0x0041BEF0
// TechnoClass::Is_Ready_To_Move

// FUNCTION: GAMEMD 0x0041BF00
// TechnoClass::Anti_Air

// FUNCTION: GAMEMD 0x0041BF10
// TechnoClass::Anti_Armor

// FUNCTION: GAMEMD 0x0041BF20
// TechnoClass::Anti_Infantry

// FUNCTION: GAMEMD 0x0041BF30
// TechnoClass::Is_Renovator

// FUNCTION: GAMEMD 0x0041BF40
// TechnoClass::IsIronCurtained

// FUNCTION: GAMEMD 0x0041BF80
// TechnoClass::CanCheer

// FUNCTION: GAMEMD 0x0041BF90
// TechnoClass::Cheer

// FUNCTION: GAMEMD 0x0041BFA0
// TechnoClass::Is_Turret_Equipped

// FUNCTION: GAMEMD 0x0041BFB0
// TechnoClass::CanOccupyFire

// FUNCTION: GAMEMD 0x0041BFC0
// TechnoClass::GetOccupyRangeBonus

// FUNCTION: GAMEMD 0x0041BFD0
// TechnoClass::GetOccupantCount

// FUNCTION: GAMEMD 0x0041BFE0
// TechnoClass::Reacquire_Target

// FUNCTION: GAMEMD 0x0041BFF0
// TechnoClass::vt_entry_434

// FUNCTION: GAMEMD 0x0041C000
// TechnoClass::UpdateRefinerySmokeSystems

// FUNCTION: GAMEMD 0x0041C010
// TechnoClass::IsDisguised

// FUNCTION: GAMEMD 0x0041C020
// TechnoClass::IsDisguisedAs

// FUNCTION: GAMEMD 0x0041C030
// TechnoClass::ClearDisguise

// FUNCTION: GAMEMD 0x0041C040
// TechnoClass::Random_Animate

// FUNCTION: GAMEMD 0x0041C050
// FootClass::Is_In_Team

// FUNCTION: GAMEMD 0x0041C060
// FootClass::Deploy_To_Fire

// FUNCTION: GAMEMD 0x0041C070
// FootClass::Occupies_Cells

// FUNCTION: GAMEMD 0x0041C080
// FootClass::JumpJet_To_Walk

// TEMPLATE: GAMEMD 0x0041C090
// ?Draw_Object@FootClass@@UBEXPBVShapeSet@@HABVPoint2D@@ABV?$TRect@H@@W4Dir256@@HHW4ZGradientType@@_NHG0HV3@W4ShapeFlags_Type@@@Z

// FUNCTION: GAMEMD 0x0041C0F0
// FootClass::Berzerk

// FUNCTION: GAMEMD 0x0041C100
// FootClass::Start_Fear

// FUNCTION: GAMEMD 0x0041C110
// FootClass::Stop_Fear

// FUNCTION: GAMEMD 0x0041C120
// FootClass::Do_Idle

// FUNCTION: GAMEMD 0x0041C130
// FootClass::Overrun_Square

// FUNCTION: GAMEMD 0x0041C140
// FootClass::Fixup_Path

// FUNCTION: GAMEMD 0x0041C150
// FootClass::GetLastFlightMapCoords

// FUNCTION: GAMEMD 0x0041C160
// FootClass::SetLastFlightMapCoords

// FUNCTION: GAMEMD 0x0041C170
// AircraftClass::Fetch_Object_Size

// FUNCTION: GAMEMD 0x0041C180
// AircraftClass::Fetch_RTTI

// FUNCTION: GAMEMD 0x0041C190
// AircraftClass::GetClassID

// FUNCTION: GAMEMD 0x0041C1D0
// AircraftClass::Full_Name

// FUNCTION: GAMEMD 0x0041C1E0
// AircraftClass::Turret_Facing

// FUNCTION: GAMEMD 0x0041C200
// AircraftClass::Class_Of

// SYNTHETIC: GAMEMD 0x0041C210
// ??_GAircraftClass@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x0041C230
// ??0?$TPoint3D@H@@QAE@HHH@Z

// TEMPLATE: GAMEMD 0x0041C250
// ?CreateInstance@?$_com_ptr_t@V?$_com_IIID@UILocomotion@@$1?_GUID_070f3290_9841_11d1_b709_00a024ddafd1@@3U__s_GUID@@A@@@@QAEJABU_GUID@@PAUIUnknown@@K@Z

// TEMPLATE: GAMEMD 0x0041C2E0
// ?Get_Pitch@?$TVelocity3D@N@@QBE?AVDirType@@XZ

// TEMPLATE: GAMEMD 0x0041C350
// ?Horizontal_Speed@?$TVelocity3D@N@@QBENXZ

// TEMPLATE: GAMEMD 0x0041C380
// ?Length@?$TPoint3D@H@@QBEHXZ

// TEMPLATE: GAMEMD 0x0041C3C0
// ?Speed@?$TVelocity3D@N@@QBENXZ

// TEMPLATE: GAMEMD 0x0041C3F0
// ?Nonzero_Check@?$TVelocity3D@N@@QAEXXZ

// TEMPLATE: GAMEMD 0x0041C430
// ?Speed@?$TVelocity2D@N@@QBENXZ

// TEMPLATE: GAMEMD 0x0041C460
// ?Nonzero_Check@?$TVelocity2D@N@@QAEXXZ

// SYNTHETIC: GAMEMD 0x0041C490
// ??_EWaypointClass@@QAEPAXI@Z

// TEMPLATE: GAMEMD 0x0041C500
// ?Increase_Table_Size@?$IndexClass@HPAVAbstractClass@@@@AAE_NH@Z

// TEMPLATE: GAMEMD 0x0041C590
// ?Search_For_Node@?$IndexClass@HPAVAbstractClass@@@@ABEPBUNodeElement@1@ABH@Z

// TEMPLATE: GAMEMD 0x0041C610
// ?search_compfunc@?$IndexClass@HPAVAbstractClass@@@@CAHPBX0@Z

// FUNCTION: GAMEMD 0x0041C640
// AircraftClass::QueryInterface

// FUNCTION: GAMEMD 0x0041C650
// AircraftClass::AddRef

// FUNCTION: GAMEMD 0x0041C660
// AircraftClass::Release

// FUNCTION: GAMEMD 0x0041C670
// AircraftClass::QueryInterface

// FUNCTION: GAMEMD 0x0041C680
// AircraftClass::AddRef

// FUNCTION: GAMEMD 0x0041C690
// AircraftClass::Release

char const * const AircraftClass::INI_NAME = "Aircraft";
