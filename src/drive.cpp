// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "globals.h"
#include "geometry.h"
#include "rect.h"
#include "drive.h"
#include "_map.h"
#include "_rules.h"
#include "anim.h"
#include "assert.h"
#include "cell.h"
#include "foot.h"
#include "house.h"
#include "infantry.h"
#include "inline.h"
#include "noinit.h"
#include "overtype.h"
#include "rules.h"
#include "spawnmgr.h"
#include "team.h"
#include "tube.h"
#include "unit.h"
#include "unittype.h"
#include "voc.h"
#include "wave.h"
#include "layer.hh"
#include "tube.hh"
#include <new.h>

// SYNTHETIC: GAMEMD 0x004AF330 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x004AF360 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x004AF380 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x004AF3A0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x004AF3C0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x004AF3E0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x004AF400 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x004AF440 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x004AF470 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x004AF4A0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x004AF4D0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x004AF4E0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x004AF500 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x004AF520 SYMBOL
// _$E41

static const double _deaccel = 0.3f;
static const double _sinking = 0.1f;
static const double _sinking_scale = 0.0015f;

// FUNCTION: GAMEMD 0x004AF540
DriveLocomotionClass::DriveLocomotionClass(void) :
	BASECLASS(),
	CurrentRamp(0),
	PreviousRamp(0),
	RampTimer(),
	DestinationCoord(COORD_NONE),
	HeadToCoord(COORD_NONE),
	IsOnShortTrack(false),
	IsTurretLockedDown(false),
	IsRotating(false),
	IsDriving(false),
	IsRocking(false),
	IsLocomotorUnlocked(true),
	SpeedAccum(0),
	TargetSpeed(0),
	TrackNumber(-1),
	TrackIndex(-1),
	Piggybacker(NULL)
{
}

// FUNCTION: GAMEMD 0x004AF5E0
DriveLocomotionClass::~DriveLocomotionClass(void)
{
}

// FUNCTION: GAMEMD 0x004AF610
HRESULT DriveLocomotionClass::Piggyback_CLSID(CLSID * classid)
{
	if (classid == NULL) {
		return(E_POINTER);
	}

	if (Piggybacker != NULL) {
		IPersistPtr ptr(Piggybacker);
		if (ptr == NULL) {
			return(E_FAIL);
		}
		return(ptr->GetClassID(classid));
	}

	IPersistPtr ptr(this);
	if (ptr == NULL) {
		return(E_FAIL);
	}
	return(ptr->GetClassID(classid));
}

// FUNCTION: GAMEMD 0x004AF720
HRESULT STDMETHODCALLTYPE DriveLocomotionClass::QueryInterface(REFIID riid, LPVOID * ppvObject)
{
	HRESULT result = BASECLASS::QueryInterface(riid, ppvObject);

	if (result == E_NOINTERFACE) {
		if (riid == IID_IPiggyback) {
			*ppvObject = (IPiggyback*)this;
		}
		if (*ppvObject == NULL) {
			result = E_NOINTERFACE;
		} else {
			AddRef();
			result = S_OK;
		}
	}
	return(result);
}

// FUNCTION: GAMEMD 0x004AF780
HRESULT STDMETHODCALLTYPE DriveLocomotionClass::Load(IStream * stream)
{
	HRESULT result = BASECLASS::Load(stream);
	if (SUCCEEDED(result)) {
		new (this) DriveLocomotionClass(NoInitClass());

		bool haspiggy;
		stream->Read(&haspiggy, sizeof(haspiggy), NULL);

		if (haspiggy) {
			result = OleLoadFromStream(stream, IID_ILocomotion, (void**)&Piggybacker);
		}
	}
	return(result);
}

// FUNCTION: GAMEMD 0x004AF800
HRESULT STDMETHODCALLTYPE DriveLocomotionClass::Save(IStream * stream, BOOL cleardirty)
{
	HRESULT result = BASECLASS::Save(stream, cleardirty);
	if (SUCCEEDED(result)) {
		bool haspiggy;
		if (Piggybacker != NULL) {
			haspiggy = true;
			stream->Write(&haspiggy, sizeof(haspiggy), NULL);
			IPersistStreamPtr ptr(Piggybacker);
			result = OleSaveToStream(ptr, stream);
		} else {
			haspiggy = false;
			stream->Write(&haspiggy, sizeof(haspiggy), NULL);
		}
	}
	return(result);
}

// FUNCTION: GAMEMD 0x004AF8E0
HRESULT STDMETHODCALLTYPE DriveLocomotionClass::Begin_Piggyback(ILocomotion *pointer)
{
	if (pointer == NULL) {
		return(E_POINTER);
	}
	if (Piggybacker == NULL) {
		Piggybacker = pointer;
		return(S_OK);
	}
	return(E_FAIL);
}

// FUNCTION: GAMEMD 0x004AF930
HRESULT DriveLocomotionClass::End_Piggyback(ILocomotion **pointer)
{
	if (pointer == NULL) {
		return(E_POINTER);
	}
	if (Piggybacker != NULL) {
		*pointer = Piggybacker;
		Piggybacker.Detach();
		return(S_OK);
	}
	return(S_FALSE);
}

// FUNCTION: GAMEMD 0x004AF970
boolean DriveLocomotionClass::Is_Ok_To_End(void)
{
	if (!Is_Moving() && (Piggybacker != NULL && IsLocomotorUnlocked && !LinkedTo->IsAttackedByLocomotor)) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x004AF9B0
Matrix3D DriveLocomotionClass::Get_Slope_Matrix(void) const
{
	Matrix3D mtx(true);

	if (RampTimer.Progress() < 1.0) {
		mtx = ::Get_Slope_Transition_Matrix(PreviousRamp, CurrentRamp, Get_Slope_Ratio());
	} else if (CurrentRamp) {
		mtx = ::Get_Slope_Matrix(CurrentRamp);
	}

	return(mtx);
}

// FUNCTION: GAMEMD 0x004AFAA0
double DriveLocomotionClass::Get_Slope_Ratio(void) const
{
	return(RampTimer.Progress());
}

// FUNCTION: GAMEMD 0x004AFB00
void DriveLocomotionClass::Set_Slope(int ramp)
{
	int cur = CurrentRamp;
	if (ramp != cur) {
		PreviousRamp = cur;
		CurrentRamp = ramp;
		RampTimer = 3;
	}
}

// FUNCTION: GAMEMD 0x004AFB40
void STDMETHODCALLTYPE DriveLocomotionClass::Force_New_Slope(int ramp)
{
	PreviousRamp = ramp;
	CurrentRamp = ramp;
	RampTimer = 0;
}

// FUNCTION: GAMEMD 0x004AFB80
boolean STDMETHODCALLTYPE DriveLocomotionClass::Is_Moving(void)
{
	if (DestinationCoord != COORD_NONE) {
		return(true);
	}
	if (HeadToCoord != COORD_NONE && (HeadToCoord.X != LinkedTo->PositionCoord.X || HeadToCoord.Y != LinkedTo->PositionCoord.Y)) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x004AFC20
boolean STDMETHODCALLTYPE DriveLocomotionClass::Is_Moving_Now(void)
{
	if (LinkedTo->PrimaryFacing.Is_Rotating()) {
		return(true);
	}
	if (Is_Moving() && HeadToCoord != COORD_NONE && LinkedTo->Current_Speed() > 0) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x004AFC90
CoordStruct STDMETHODCALLTYPE DriveLocomotionClass::Destination(void)
{
	return(DestinationCoord);
}

// FUNCTION: GAMEMD 0x004AFCC0
CoordStruct STDMETHODCALLTYPE DriveLocomotionClass::Head_To_Coord(void)
{
	if (HeadToCoord != COORD_NONE) {
		return(HeadToCoord);
	}
	return(LinkedTo->PositionCoord);
}

// FUNCTION: GAMEMD 0x004AFD40
void STDMETHODCALLTYPE DriveLocomotionClass::Move_To(CoordStruct to)
{
	if (!LinkedTo->IsUnderEMP() && !LinkedTo->IsParalyzed() && !LinkedTo->IsBeingWarpedOut() && !LinkedTo->IsWarpingIn()) {
		DestinationCoord = to;
		if (Coord(to) != COORD_NONE) {
			if (Map[to].IsUnderBridge) {
				DestinationCoord.Z += BRIDGE_LEPTON_HEIGHT;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x004AFE00
void STDMETHODCALLTYPE DriveLocomotionClass::Stop_Moving(void)
{
	if (HeadToCoord != COORD_NONE) {
		if (LinkedTo->TClass->IsTrain) {
			UnitClass *unit = (UnitClass *)LinkedTo;

			if (!unit->IsFollowing) {
				UnitClass *follower = unit->FollowingMe;
				while (follower != NULL) {
					follower->Locomotion->Stop_Moving();
					follower = follower->FollowingMe;
					if (follower == NULL || follower == follower->FollowingMe) {
						break;
					}
				}
			}
		}
	}

	TargetSpeed = TargetSpeed < _deaccel ? TargetSpeed : _deaccel;
	DestinationCoord = COORD_NONE;
}

// FUNCTION: GAMEMD 0x004AFED0
BOOL DriveLocomotionClass::Is_Angled(void) const
{
	float percent = Get_Slope_Ratio();
	if (percent == 1.0) {
		if ((float)fabs(LinkedTo->AngleRotatedSideways) < 0.005 && (float)fabs(LinkedTo->AngleRotatedForwards) < 0.005) {
			return(true);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x004AFF60
Matrix3DStruct STDMETHODCALLTYPE DriveLocomotionClass::Draw_Matrix(int *key)
{
	Matrix3DStruct m;

	if (!Is_Angled()) {
		Matrix3D m1, m2;
		m1.Make_Identity();
		m2.Make_Identity();

		float val = LinkedTo->Techno_Type_Class()->VoxelCenterY;
		float val2 = LinkedTo->Techno_Type_Class()->VoxelCenterX;

		float fcos = fastmath::cos(LinkedTo->AngleRotatedForwards);
		float fsin = fastmath::sin(LinkedTo->AngleRotatedForwards);

		float scos = fastmath::cos(LinkedTo->AngleRotatedSideways);
		float ssin = fastmath::sin(LinkedTo->AngleRotatedSideways);

		int num = fabs(ssin) * val + fabs(fsin) * val2;

		int x_shift = (int)(val2 - (float)(int)(fcos * val2));
		int x_offset = x_shift;
		int y_offset = (int)(val - (float)(int)(scos * val));
		if (LinkedTo->AngleRotatedForwards < 0.0f) {
			x_offset = -x_shift;
		}
		if (LinkedTo->AngleRotatedSideways > 0.0f) {
			y_offset = -y_offset;
		}

		m1.Translate_Z(num);
		m2.Translate_X(x_offset);
		m2.Translate_Y(y_offset);
		m2.Rotate_X(LinkedTo->AngleRotatedSideways);
		m2.Rotate_Y(LinkedTo->AngleRotatedForwards);

		if (key) {
			*key = -1;
		}

		m = (Matrix3DStruct &)(((m1 * Get_Slope_Matrix()) * BASECLASS::Draw_Matrix(key)) * m2);
	} else {
		if (Is_Cache_Key(key)) {
			*key = *key << 6;
			*key += CurrentRamp;
		}

		m = (Matrix3DStruct &)(Get_Slope_Matrix() * BASECLASS::Draw_Matrix(key));
	}
	return(m);
}
// FUNCTION: GAMEMD 0x004B0410
Matrix3DStruct STDMETHODCALLTYPE DriveLocomotionClass::Shadow_Matrix(int *key)
{
	if (!Is_Angled()) {
		if (key) {
			*key = -1;
		}
	}
	return(BASECLASS::Shadow_Matrix(key));
}

// FUNCTION: GAMEMD 0x004B04D0
void STDMETHODCALLTYPE DriveLocomotionClass::Unlimbo(void)
{
	Force_New_Slope(LinkedTo->Get_Cell_Ptr()->Ramp);
}

// FUNCTION: GAMEMD 0x004B0DA0
bool DriveLocomotionClass::Stop_Driver(void)
{
	if (HeadToCoord != COORD_NONE) {
		HeadToCoord = COORD_NONE;
		IsDriving = false;
		return(true);
	}
	return(false);
}


// FUNCTION: GAMEMD 0x004B4890
bool DriveLocomotionClass::Abandon_Navigation(void)
{
	if (LinkedTo->RouteQueue.Count() == 0) {
		LinkedTo->Assign_Destination(NULL);
		return(false);
	}

	LinkedTo->AbortMotion();
	return(LinkedTo->Enter_Idle_Mode());
}


// FUNCTION: GAMEMD 0x004B0500
boolean STDMETHODCALLTYPE DriveLocomotionClass::Process(void)
{
	Set_Slope(LinkedTo->Get_Cell_Ptr()->Ramp);

	if (TrackNumber != -1 && IsDriving) {
		if (While_Moving()) return(false);
		if (!LinkedTo->IsActive) return(false);
		if (TrackNumber == -1 && (Is_Moving() || LinkedTo->Path[0] != FACING_NONE) && (LinkedTo->Fetch_RTTI() != RTTI_UNIT || !((UnitClass*)LinkedTo)->IsDumping)) {
			bool res = false;
			if (LinkedTo->Fetch_RTTI() == RTTI_UNIT && LinkedTo->NavCom != NULL && LinkedTo->NavCom->Fetch_RTTI() == RTTI_INFANTRY) {
				Coord dest = LinkedTo->NavCom->Destination_Coord(LinkedTo);
				if (dest != DestinationCoord) {
					Move_To(dest);
				}
			}
			Start_Of_Move(res);
			if (res) return(false);
			if (!LinkedTo->IsActive) return(false);
			While_Moving(true);
			if (LinkedTo == NULL || !LinkedTo->IsActive) return(false);
		}
	} else {
		if (LinkedTo->NavCom != NULL && LinkedTo->NavCom->Fetch_RTTI() == RTTI_CELL && LinkedTo->PositionCell == ((CellClass *)LinkedTo->NavCom)->CellID) {
			Abandon_Navigation();
			return(false);
		} else {
			if (LinkedTo->CurrentMission == MISSION_GUARD && !IsDriving && DestinationCoord != COORD_NONE && LinkedTo->PositionCoord == DestinationCoord) {
				Abandon_Navigation();
				return(false);
			}

			if (LinkedTo->PrimaryFacing.Is_Rotating()) {
				IsRotating = true;
			} else {
				if (IsRotating) {
					IsRotating = false;
					LinkedTo->Per_Cell_Process(PCP_ROTATION);
					if (!LinkedTo->IsActive || LinkedTo->IsInLimbo || LinkedTo->IsFalling) return(false);
				}

				if ((LinkedTo->Mission != MISSION_GUARD || Is_Moving()) && LinkedTo->Mission != MISSION_UNLOAD) {
					if (Is_Moving() || LinkedTo->Path[0] != FACING_NONE) {
						if (LinkedTo->IsInPlayfield && LinkedTo->Mission != MISSION_ENTER && Is_Moving() && !LinkedTo->Is_In_Same_Zone(DestinationCoord)) {
							Stop_Driver();
							if (Abandon_Navigation()) {
								return(false);
							}
						} else {
							bool res = false;
							Start_Of_Move(res);
							if (res) return(false);
							if (!LinkedTo->IsActive) return(false);
							While_Moving();
							if (LinkedTo == NULL || !LinkedTo->IsActive) return(false);
						}
					} else if (LinkedTo->IsSinking) {
						Stop_Driver();
						TargetSpeed = 0;
					} else {
						if (LinkedTo->NavCom != NULL) {
							Move_To(LinkedTo->NavCom->Destination_Coord(LinkedTo));
						}
					}
				}
			}
		}
	}

	if (Is_Moving_Now() && (Frame % 10) == 0) {
		if (!LinkedTo->IsOnBridge && LinkedTo->Get_Cell_Ptr()->Land_Type() == LAND_WATER) {
			if (Rule->Wake != NULL) {
				new AnimClass(Rule->Wake, LinkedTo->PositionCoord, 0, 1, ShapeFlags_Type(0x600), 0, false);
			}
		}
	}

	if (DestinationCoord == COORD_NONE && HeadToCoord == COORD_NONE) {
		if (LinkedTo->Path[0] == FACING_NONE && LinkedTo->Speed > 0) {
			LinkedTo->Set_Speed(0);
		}
	}

	return(Is_Moving());
}


// FUNCTION: GAMEMD 0x004B0AD0
void DriveLocomotionClass::Mark_Track(Coord const & headto, MarkType type)
{
	if (headto != COORD_NONE) {
		if (!IsOnShortTrack && TrackNumber != -1) {
			int tracknum = TrackControl[TrackNumber].Track;
			if (tracknum) {
				TrackType const * ptr = RawTracks[tracknum - 1].Track;
				int cellidx = RawTracks[tracknum - 1].Cell;
				if (cellidx > -1) {
					Dir256 dir = ptr[cellidx].Facing;

					if (TrackIndex < cellidx && cellidx != -1) {
						Point2D offset = Smooth_Turn(ptr[cellidx].Offset, dir);
						if (type == MARK_UP) {
							Coord coord(offset.X, offset.Y, LinkedTo->Height);
							LinkedTo->Clear_Occupy_Bit(coord);
						} else {
							if (type == MARK_DOWN || type == MARK_DOWN_FORCED) {
								Coord coord(offset.X, offset.Y, LinkedTo->Height);
								LinkedTo->Set_Occupy_Bit(coord);
							}
						}
					}
				}
			}
		}

		if (type == MARK_UP) {
			LinkedTo->Clear_Occupy_Bit(headto);
		} else {
			if (type == MARK_DOWN || type == MARK_DOWN_FORCED) {
				LinkedTo->Set_Occupy_Bit(headto);
			}
		}
	}
}


// FUNCTION: GAMEMD 0x004B0C40
void STDMETHODCALLTYPE DriveLocomotionClass::Force_Track(int track, CoordStruct coord)
{
	TrackNumber = track;
	TrackIndex = 0;
	if ((Coord)coord != COORD_NONE) {
		if (Start_Driver(coord)) {
			DestinationCoord = coord;
			TargetSpeed = 1.0;
		}
	}
}


// FUNCTION: GAMEMD 0x004B0DF0
bool DriveLocomotionClass::Start_Driver(Coord const & headto)
{
	Stop_Driver();
	if (headto != COORD_NONE) {
		HeadToCoord = headto;
		IsDriving = true;

		if (Map[headto].Goodie_Check(LinkedTo) && !LinkedTo->IsInLimbo) {
			Mark_Track(headto, MARK_DOWN);
			return(true);
		}
		if (!LinkedTo->IsActive) return(false);

		HeadToCoord = COORD_NONE;
		IsDriving = false;
	}
	return(false);
}


// FUNCTION: GAMEMD 0x004B0EF0
void STDMETHODCALLTYPE DriveLocomotionClass::Do_Turn(DirStruct coord)
{
	DirType dir = (DirType &)coord;
	LinkedTo->PrimaryFacing.Set_Desired(dir);
}


// FUNCTION: GAMEMD 0x004B2630
bool DriveLocomotionClass::Start_Of_Move(bool &stop_processing, bool retry, bool force_straight)
{
	FacingType facing = LinkedTo->Path[0];

	if (!Is_Moving() && facing == FACING_NONE) {
		IsTurretLockedDown = false;
		Stop_Driver();
		if (LinkedTo->Get_Mission() == MISSION_MOVE) {
			stop_processing = LinkedTo->Enter_Idle_Mode(false, true);
		}
		return false;
	}

	if (DestinationCoord == COORD_NONE)
		return false;

	if (LinkedTo->IsBeingWarpedOut() || LinkedTo->IsWarpingIn())
		return false;
	if (LinkedTo->SpawnManager != NULL && LinkedTo->SpawnManager->CountLaunchingSpawns() != 0)
		return true;
	if (LinkedTo->IsUnderEMP() || LinkedTo->IsParalyzed())
		return true;

	if (facing != FACING_NONE) {
		if ((LinkedTo->NavCom != NULL && LinkedTo->NavCom->Fetch_RTTI() == RTTI_UNIT) ||
			(LinkedTo->NavCom != NULL && LinkedTo->NavCom->Fetch_RTTI() == RTTI_INFANTRY)) {
			int dist = Lepton_To_Cell((LEPTON)LinkedTo->Distance(DestinationCoord));
			if (dist < CONQUER_PATH_MAX) {
				LinkedTo->Path[dist] = FACING_NONE;
				facing = LinkedTo->Path[0];
			}
		}
	}

	if (facing == FACING_NONE) {
		if (LinkedTo->PathDelay != 0) {
			return false;
		}
		LinkedTo->PathDelay = CDTimerClass<FrameTimerClass>((int)(Rule->PathDelay * TICKS_PER_MINUTE));

		if (!LinkedTo->Basic_Path(DestinationCoord.As_Cell(), 0, 0)) {
			if (LinkedTo == NULL) {
				stop_processing = true;
				return false;
			}
			if (!LinkedTo->Is_In_Same_Zone(DestinationCoord)) {
				LinkedTo->Assign_Destination(NULL, true);
				return false;
			}

			if (DestinationCoord == COORD_NONE)
				return false;

			if (!LinkedTo->Is_On_Priority_Mission() &&
				LinkedTo->Distance(DestinationCoord) < Rule->CloseEnoughDistance &&
				(LinkedTo->Get_Mission() == MISSION_MOVE || LinkedTo->Get_Mission() == MISSION_GUARD_AREA)) {
				Stop_Driver();
				if (Abandon_Navigation())
					return true;
				if (!LinkedTo->IsActive)
					return false;
			} else {
				Cell cell =
					Adjacent_Cell(LinkedTo->Center_Coord().As_Cell(), LinkedTo->PrimaryFacing.Current().As_Dir8());
				if (Map.In_Local_Radar(cell, true)) {
					MoveType ok = LinkedTo->Can_Enter_Cell(&Map[cell], LinkedTo->PrimaryFacing.Current().As_Dir8(),
														   LinkedTo->Get_Cell_Height(), 0, true);
					if (ok == MOVE_CLOSED_GATE) {
						Incoming(cell);
					} else if (ok == MOVE_TEMP) {
						CellClass *cellptr = &Map[cell];
						int altitude = LinkedTo->Get_Coord().Z;
						TechnoClass *blockage = cellptr->Cell_Techno(
							Point2D(0, 0), altitude > Map.Get_Height_GL(cell) + 2 * LEVEL_LEPTON_H);
						if (blockage != NULL && LinkedTo->House->Is_Ally(blockage) &&
							!LinkedTo->Techno_Type_Class()->IsTrain) {
							if (LinkedTo->Distance(DestinationCoord) < Rule->CloseEnoughDistance &&
								!LinkedTo->HasAnyLink()) {
								if (abs(DestinationCoord.Z - LinkedTo->PositionCoord.Z) < 2 * LEVEL_LEPTON_H) {
									if (Map[LinkedTo->Get_Coord()].Land_Type() != LAND_TUNNEL) {
										Stop_Driver();
										if (Abandon_Navigation())
											return true;
										return false;
									}
								}
							}
							bool is_bridge = cellptr->IsUnderBridge &&
											 abs(LinkedTo->PositionCoord.Z / LEVEL_LEPTON_H - cellptr->Height) > 2;
							cellptr->Incoming(COORD_NONE, true, true, is_bridge);
						}
					}
				}

				if (LinkedTo->TryTryAgain > 0) {
					LinkedTo->TryTryAgain--;
				} else {
					Stop_Driver();
					if (Abandon_Navigation())
						return true;
					if (!LinkedTo->IsActive)
						return false;
					if (LinkedTo->IsNewNavCom)
						VocClass::PlayGlobal(Rule->ScoldSound, 1.0f, 0x2000, 0);
					LinkedTo->IsNewNavCom = false;
				}
			}

			if (!Is_Moving() && LinkedTo->TarCom != NULL && !LinkedTo->IsCloseEnoughToAttack(LinkedTo->TarCom)) {
				LinkedTo->IsScanLimited = true;
				if (LinkedTo->Team != NULL)
					LinkedTo->Team->Scan_Limit();
				LinkedTo->Assign_Target(NULL);
			}

			Stop_Driver();
			TrackNumber = -1;
			IsTurretLockedDown = false;
			return false;
		}

		if (LinkedTo->Path[0] == FACING_COUNT) {
			return false;
		}

		Cell cell = Adjacent_Cell(LinkedTo->Center_Coord().As_Cell(), LinkedTo->Path[0]);
		if (Map.In_Local_Radar(cell, true)) {
			MoveType ok =
				LinkedTo->Can_Enter_Cell(&Map[cell], LinkedTo->Path[0], LinkedTo->Get_Cell_Height(), 0, true);
			if (ok == MOVE_CLOSED_GATE) {
				Incoming(cell);
			} else if (ok == MOVE_TEMP) {
				CellClass *cellptr = &Map[cell];
				TechnoClass *blockage = cellptr->Cell_Techno(
					Point2D(0, 0), LinkedTo->Get_Coord().Z > Map.Get_Height_GL(cell) + 2 * LEVEL_LEPTON_H);
				if (blockage != NULL && LinkedTo->House->Is_Ally(blockage) &&
					!LinkedTo->Techno_Type_Class()->IsTrain) {
					if (LinkedTo->Distance(DestinationCoord) < Rule->CloseEnoughDistance &&
						!LinkedTo->HasAnyLink()) {
						if (abs(DestinationCoord.Z - LinkedTo->PositionCoord.Z) < 2 * LEVEL_LEPTON_H) {
							if (Map[LinkedTo->Get_Coord()].Land_Type() != LAND_TUNNEL) {
								Stop_Driver();
								return Abandon_Navigation();
							}
						}
					}
					bool is_bridge = cellptr->IsUnderBridge &&
									 abs(LinkedTo->PositionCoord.Z / LEVEL_LEPTON_H - cellptr->Height) > 2;
					cellptr->Incoming(COORD_NONE, true, true, is_bridge);
				}
			}
		}

		LinkedTo->TryTryAgain = FootClass::PATH_RETRY;
		facing = LinkedTo->Path[0];
	}

	if (facing == FACING_COUNT) {
		return false;
	}

	Coord origin = LinkedTo->Get_Coord();
	Coord dest = Adjacent_Cell(origin, facing);

	CellClass const &here = Map[LinkedTo->Get_Coord()];
	int cell_height = here.Height + (LinkedTo->IsOnBridge ? BRIDGE_CELL_HEIGHT : 0);

	CellClass const &next = Map[Adjacent_Cell(LinkedTo->PositionCoord, facing)];
	if (LinkedTo->IsOnBridge ^ next.IsUnderBridge) {
		LinkedTo->IsPlanningToLook = true;
	}
	if (!LinkedTo->Is_Ready_To_Move()) {
		return true;
	}
	if (!Incoming(dest.As_Cell())) {
		return true;
	}

	if (DirType(DIR_MIN) < (LinkedTo->PrimaryFacing.Current() - DirType(facing))) {
		Do_Turn((DirStruct &)DirType(facing));
		return true;
	} else {
		Cell destcell = dest.As_Cell();
		CellClass *destptr = &Map[destcell];
		bool crushable_dest = false;
		LinkedTo->Mark(MARK_UP);
		MoveType cando = LinkedTo->Can_Enter_Cell(destptr, facing, cell_height, 0, true);
		LinkedTo->Mark(MARK_DOWN);

		if (cando < MOVE_NO && LinkedTo->Techno_Type_Class()->IsTrain) {
			cando = MOVE_OK;
		} else if ((cando == MOVE_DESTROYABLE || cando == MOVE_FRIENDLY_DESTROYABLE) &&
				   LinkedTo->Techno_Type_Class()->IsCrusher && destptr->Overlay == OVERLAY_SANDBAG_WALL) {
			cando = MOVE_OK;
		}

		if (destptr->Overlay != OVERLAY_NONE && cando == MOVE_OK && OverlayTypes[destptr->Overlay]->IsCrushable) {
			crushable_dest = true;
		} else if (destptr->Overlay != OVERLAY_NONE && cando == MOVE_OK &&
				   OverlayTypes[destptr->Overlay]->IsWall &&
				   LinkedTo->Techno_Type_Class()->MZone == MZONE_CRUSHER_ALL) {
			crushable_dest = true;
		}

		if (cando != MOVE_OK) {
			if (cando == MOVE_CLOSED_GATE) {
				Incoming(destcell);
			} else if (cando == MOVE_TEMP) {
				if (!LinkedTo->Techno_Type_Class()->IsTrain) {
					if (retry) {
						LinkedTo->Path[0] = FACING_NONE;
						LinkedTo->PathDelay = CDTimerClass<FrameTimerClass>(0);
						return Start_Of_Move(stop_processing, false, false);
					}
					if (LinkedTo->Distance(DestinationCoord) >= Rule->CloseEnoughDistance ||
						abs(DestinationCoord.Z - LinkedTo->PositionCoord.Z) >= 2 * LEVEL_LEPTON_H ||
						Map[LinkedTo->Get_Coord()].Land_Type() == LAND_TUNNEL) {
						bool is_bridge =
							Map[destcell].IsUnderBridge &&
							abs(LinkedTo->PositionCoord.Z / LEVEL_LEPTON_H - Map[destcell].Height) > 2;
						Map[destcell].Incoming(COORD_NONE, true, true, is_bridge);
					} else {
						Stop_Driver();
						if (Abandon_Navigation()) {
							return true;
						}
					}
				}
			} else if (cando == MOVE_CLOAK) {
				Map[destcell].Shimmer();
				if (retry) {
					LinkedTo->Path[0] = FACING_NONE;
					return Start_Of_Move(stop_processing, false, false);
				}
				Stop_Driver();
				return Abandon_Navigation();
			}

			Stop_Driver();
			if (cando == MOVE_MOVING_BLOCK) {
				if (!LinkedTo->IsToPathAroundBlockage) {
					LinkedTo->IsToPathAroundBlockage = true;
					LinkedTo->BlockagePathDelay = CDTimerClass<FrameTimerClass>(Rule->BlockagePathDelay);
				}
				if (LinkedTo->PathDelay == 0) {
					bool around_blockage = LinkedTo->IsToPathAroundBlockage && LinkedTo->BlockagePathDelay == 0;
					bool ok = LinkedTo->Basic_Path(DestinationCoord.As_Cell(), 0, (around_blockage != NULL) + 1);
					if (LinkedTo == NULL) {
						stop_processing = true;
						return false;
					}
					if (ok || LinkedTo->Is_In_Same_Zone(DestinationCoord)) {
						LinkedTo->PathDelay =
							CDTimerClass<FrameTimerClass>((int)(Rule->PathDelay * TICKS_PER_MINUTE));
						return true;
					}
					LinkedTo->Assign_Destination(NULL, true);
					return false;
				}
			}

			if (cando == MOVE_DESTROYABLE || cando == MOVE_FRIENDLY_DESTROYABLE) {
				if (retry) {
					LinkedTo->Path[0] = FACING_NONE;
					LinkedTo->PathDelay = CDTimerClass<FrameTimerClass>(0);
					return Start_Of_Move(stop_processing, false, false);
				}
				if (Map[destcell].Cell_Object(Point2D(0, 0), 0)) {
					if (!LinkedTo->House->Is_Ally(Map[destcell].Cell_Object(Point2D(0, 0), 0))) {
						LinkedTo->Override_Mission(MISSION_ATTACK, Map[destcell].Cell_Object(Point2D(0, 0), 0), 0);
					}
				} else {
					if (Map[destcell].Overlay != OVERLAY_NONE && OverlayTypes[Map[destcell].Overlay]->IsWall) {
						LinkedTo->Override_Mission(MISSION_ATTACK, &Map[destcell], 0);
					}
				}
			} else {
				if (LinkedTo->IsNewNavCom)
					VocClass::PlayGlobal(Rule->ScoldSound, 1.0f, 0x2000, 0);
			}

			if (cando == MOVE_NO && retry) {
				LinkedTo->Path[0] = FACING_NONE;
				LinkedTo->PathDelay = CDTimerClass<FrameTimerClass>(0);
				return Start_Of_Move(stop_processing, false, false);
			} else if (cando == MOVE_NO && !retry) {
				Stop_Driver();
				return Abandon_Navigation();
			}

			LinkedTo->IsNewNavCom = false;
			TrackNumber = -1;
			return true;
		}

		int height;
		LandType ground;
		if (abs(cell_height - Map[destcell].Height) < 2) {
			height = Map[destcell].Height;
			ground = Map[destcell].Land_Type();
		} else {
			height = cell_height;
			ground = LAND_ROAD;
		}

		TechnoTypeClass const *ttype = LinkedTo->Techno_Type_Class();
		double speed = Ground[ground].Cost[ttype->Speed];
		if (speed > 1.0)
			speed = 1.0;

		int destheight = Map.Get_Height_GL(Map[destcell].Cell_Coord());
		int unitheight = Map.Get_Height_GL(LinkedTo->PositionCoord);
		if (destheight > unitheight && LinkedTo->Fetch_RTTI() == RTTI_UNIT) {
			if (LinkedTo->Techno_Type_Class()->Speed == SPEED_TRACK) {
				speed *= Rule->TrackedUphill;
			} else {
				speed *= Rule->WheeledUphill;
			}
		} else if (destheight < unitheight && LinkedTo->Fetch_RTTI() == RTTI_UNIT) {
			if (LinkedTo->Techno_Type_Class()->Speed == SPEED_TRACK) {
				speed *= Rule->TrackedDownhill;
			} else {
				speed *= Rule->WheeledDownhill;
			}
		}
		if (speed == 0.0)
			speed = 0.5;

		if (LinkedTo->Get_Health_Ratio() <= Rule->ConditionYellow) {
			speed *= 0.75;
		}
		if (TrackNumber < FACING_COUNT * FACING_COUNT) {
			TargetSpeed = speed;
		} else {
			if (speed != LinkedTo->Speed) {
				LinkedTo->Set_Speed(speed);
			}
		}

		LinkedTo->Overrun_Square(dest.As_Cell(), true);

		FacingType nextface = LinkedTo->Path[1];
		if (nextface == FACING_NONE) {
			if (LinkedTo->Distance(DestinationCoord) > 2 * CELL_LEPTON_W) {
				int patharg = LinkedTo->Techno_Type_Class()->IsTrain ? 1 : 0;
				bool found = LinkedTo->Basic_Path(DestinationCoord.As_Cell(), patharg, 0);
				if (!found) {
					if (LinkedTo == NULL) {
						stop_processing = true;
						return found;
					}
					if (!LinkedTo->Is_In_Same_Zone(DestinationCoord)) {
						LinkedTo->Assign_Destination(NULL, true);
					}
				}
				nextface = LinkedTo->Path[1];
			}
		}
		if (nextface == FACING_COUNT)
			nextface = facing;
		if (nextface == FACING_NONE || force_straight) {
			nextface = facing;
		}

		CellClass const *adjcell;
		if (nextface != FACING_NONE && (adjcell = &destptr->Adjacent_Cell(nextface)) != 0 &&
				adjcell->Overlay != OVERLAY_NONE &&
				(OverlayTypes[adjcell->Overlay]->IsCrushable ||
				 OverlayTypes[adjcell->Overlay]->IsWall &&
					 LinkedTo->Techno_Type_Class()->MZone == MZONE_CRUSHER_ALL ||
				 LinkedTo->Techno_Type_Class()->MZone == MZONE_CRUSHER_ALL && adjcell->Cell_Unit() != 0) ||
			crushable_dest) {
			nextface = facing;
			IsRocking = true;
		} else {
			IsRocking = false;
		}

		IsOnShortTrack = false;
		TrackNumber = facing * FACING_COUNT + nextface;
		if (TrackControl[TrackNumber].Track == 0) {
			TrackNumber = facing * FACING_COUNT + facing;
		}

		if (TrackControl[TrackNumber].Flag & F_D) {
			MoveType nextcando;
			if (!Map[destcell].Goodie_Check(LinkedTo) && !LinkedTo->IsInLimbo) {
				nextcando = MOVE_NO;
				if (!LinkedTo->IsActive)
					return false;
			} else {
				if (!LinkedTo->IsActive)
					return false;
				dest = Adjacent_Cell(dest, nextface);
				destcell = dest.As_Cell();
				nextcando = LinkedTo->Can_Enter_Cell(&Map[destcell], nextface, height, 0, true);
				if (nextcando < MOVE_NO && LinkedTo->Techno_Type_Class()->IsTrain) {
					nextcando = MOVE_OK;
				} else if ((nextcando == MOVE_FRIENDLY_DESTROYABLE || nextcando == MOVE_DESTROYABLE) &&
						   LinkedTo->Techno_Type_Class()->IsCrusher &&
						   Map[destcell].Overlay == OVERLAY_SANDBAG_WALL) {
					nextcando = MOVE_OK;
				}
			}
			if (!LinkedTo->IsActive)
				return false;

			if (nextcando != MOVE_OK) {
				if (nextcando == MOVE_CLOSED_GATE) {
					Incoming(destcell);
				} else if (nextcando == MOVE_MOVING_BLOCK) {
					return Start_Of_Move(stop_processing, retry, true);
				} else if (nextcando == MOVE_TEMP) {
					if (!LinkedTo->Techno_Type_Class()->IsTrain) {
						if (retry) {
							LinkedTo->Path[0] = FACING_NONE;
							LinkedTo->PathDelay = CDTimerClass<FrameTimerClass>(0);
							return Start_Of_Move(stop_processing, false, false);
						}
						if (LinkedTo->Distance(DestinationCoord) >= Rule->CloseEnoughDistance ||
							abs(DestinationCoord.Z - LinkedTo->PositionCoord.Z) >= 2 * LEVEL_LEPTON_H ||
							Map[LinkedTo->Get_Coord()].Land_Type() == LAND_TUNNEL) {
							CellClass *cellptr = &Map[destcell];
							bool is_bridge = cellptr->IsUnderBridge &&
											 abs(LinkedTo->PositionCoord.Z / LEVEL_LEPTON_H - cellptr->Height) > 2;
							cellptr->Incoming(COORD_NONE, true, true, is_bridge);
						} else {
							Stop_Driver();
							if (Abandon_Navigation()) {
								return true;
							}
						}
					}
				} else if (nextcando == MOVE_CLOAK) {
					Map[destcell].Shimmer();
					if (retry) {
						LinkedTo->Path[0] = FACING_NONE;
						return Start_Of_Move(stop_processing, false, false);
					}
					Stop_Driver();
					return Abandon_Navigation();
				} else if (nextcando == MOVE_NO) {
					if (retry) {
						LinkedTo->Path[0] = FACING_NONE;
						LinkedTo->PathDelay = CDTimerClass<FrameTimerClass>(0);
						return Start_Of_Move(stop_processing, false, false);
					}
					Stop_Driver();
					return Abandon_Navigation();
				}

				LinkedTo->Path[0] = FACING_NONE;
				TrackNumber = -1;
				dest = COORD_NONE;
				if (nextcando == MOVE_DESTROYABLE || nextcando == MOVE_FRIENDLY_DESTROYABLE) {
					return Start_Of_Move(stop_processing, retry, true);
				}
			} else {
				memcpy(&LinkedTo->Path[0], &LinkedTo->Path[2], sizeof(LinkedTo->Path[0]) * (CONQUER_PATH_MAX - 2));
				LinkedTo->Path[CONQUER_PATH_MAX - 2] = FACING_NONE;
				LinkedTo->IsPlanningToLook = true;
			}
		} else {
			memcpy(&LinkedTo->Path[0], &LinkedTo->Path[1], sizeof(LinkedTo->Path[0]) * (CONQUER_PATH_MAX - 1));
		}

		LinkedTo->Path[CONQUER_PATH_MAX - 1] = FACING_NONE;
		LinkedTo->LastPathingCell = dest.As_Cell();
		LinkedTo->IsNewNavCom = false;
		TrackIndex = 0;
		if (!Start_Driver(dest)) {
			TrackNumber = -1;
			LinkedTo->Path[0] = FACING_NONE;
			LinkedTo->Set_Speed(0);
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x004B0F20
bool DriveLocomotionClass::While_Moving(bool just_started)
{
	if ((!IsDriving || TrackNumber == -1) && LinkedTo->Path[0] != FACING_COUNT || (IsRotating && !LinkedTo->TClass->IsTurretEquipped)) {
		SpeedAccum = 0;
		return(false);
	}
	if (LinkedTo->TClass->IsAccelerates) {
		bool not_passive = LinkedTo->RTTI != RTTI_UNIT || !((UnitClass *)LinkedTo)->Class->Passive;
		if (TrackNumber < BACKUP_INTO_REFINERY && not_passive) {
			Coord dest_coord = DestinationCoord;
			dest_coord.Z = Map.Get_Height_GL(dest_coord) + (Map[dest_coord].IsUnderBridge ? BRIDGE_LEPTON_HEIGHT : 0);
			int distance = (LinkedTo->PositionCoord - dest_coord).Length();

			bool forced_speed = false;
			double speed = LinkedTo->Speed;

			TechnoTypeClass const * tclass = LinkedTo->TClass;
			int maxspeed = LinkedTo->Get_Max_Speed();

			if (distance < tclass->SlowdownDistance) {
				forced_speed = true;
				speed = MAX(_deaccel, speed - maxspeed * tclass->DeaccelerationFactor);
			} else if (LinkedTo->IsSinking) {
				speed = MAX(_sinking, speed - maxspeed * _sinking_scale);
				forced_speed = true;
			}

			if (LinkedTo->IsCrushing) {
				TargetSpeed = MIN(TargetSpeed, 0.2);
				LinkedTo->Set_Speed(TargetSpeed);
			} else if (forced_speed) {
				LinkedTo->Set_Speed(speed);
			} else if (LinkedTo->Speed < TargetSpeed) {
				LinkedTo->Set_Speed(MIN(TargetSpeed, LinkedTo->Speed + tclass->AccelerationFactor));
			} else if (LinkedTo->Speed > TargetSpeed) {
				LinkedTo->Set_Speed(MAX(TargetSpeed, LinkedTo->Speed - maxspeed * tclass->DeaccelerationFactor));
			}

			if (LinkedTo->RTTI == RTTI_UNIT) {
				UnitClass * unit = (UnitClass *)LinkedTo;
				UnitClass * following = unit->FollowingMe;
				if (following != NULL) {
					do {
						following->Set_Speed(LinkedTo->Speed);
						following = following->FollowingMe;
					} while (following && following != following->FollowingMe);
				}
			}
		}
	} else {
		LinkedTo->Set_Speed(TargetSpeed);
	}

	int maxspeed = LinkedTo->Current_Speed();

	int actual;
	actual = SpeedAccum + (just_started ? 0 : maxspeed);

	FacingType nextface;
	nextface = LinkedTo->Path[0];

	if (nextface == FACING_COUNT && TrackNumber == -1) {
		LinkedTo->Mark(MARK_UP);
		Stop_Driver();

		TubeType tubenum = (TubeType)LinkedTo->Get_Cell_Ptr()->Tube;
		if (tubenum >= TUBE_FIRST && tubenum < Tubes.Count()) {
			TubeClass * tube = Tubes[tubenum];
			Cell c = tube->Exit;
			HeadToCoord = c.As_Coord();
			memcpy((char*)&LinkedTo->Path, (char*)&LinkedTo->Path[1], sizeof(LinkedTo->Path[0]) * (CONQUER_PATH_MAX-1));
			LinkedTo->Path[CONQUER_PATH_MAX-1] = FACING_NONE;
			LinkedTo->CurrentTube = tubenum;
			LinkedTo->CurrentTubeDir = FACING_FIRST;
			Cell entry = tube->Enter;
			LinkedTo->LastTubeCoord = Map[Adjacent_Cell(entry, tube->Dirs[0])].Cell_Coord();

			int current_height = Map.Get_Height_GL(LinkedTo->PositionCoord);
			Cell exit = tube->Exit;
			int count = tube->Count;
			LinkedTo->LastTubeCoord.Z = current_height + (Map.Get_Height_GL(exit) - current_height) / count;
			IsDriving = true;
			TrackNumber = -1;
		} else {
			LinkedTo->Path[0] = FACING_NONE;
			TrackNumber = -1;
			HeadToCoord = COORD_NONE;
			Stop_Driver();
		}
		return(false);
	}

	if (actual > ((PIXEL_LEPTON_W + PIXEL_LEPTON_H) / 2)) {
		TurnTrackType	const * track;
		TrackType		const	* ptr;
		int				tracknum;
		bool				adj;

		track = &TrackControl[TrackNumber];
		if (IsOnShortTrack) {
			tracknum = track->StartTrack;
		} else {
			tracknum = track->Track;
		}
		ptr = RawTracks[tracknum-1].Track;

		if (nextface < FACING_NONE || nextface > FACING_COUNT) {
			LinkedTo->Path[0] = FACING_NONE;
			return(false);
		}

		adj = false;
		if (nextface != FACING_COUNT && nextface != FACING_NONE && Dir_Facing(track->Facing) != nextface) {
			adj = true;
		}

		while (actual > (PIXEL_LEPTON_W + PIXEL_LEPTON_H) / 2) {
			Point2D	offset;
			Dir256	dir;

			actual -= (PIXEL_LEPTON_W + PIXEL_LEPTON_H) / 2;

			offset = ptr[TrackIndex].Offset;
			if (offset != Point2D(0, 0) || !TrackIndex) {
				if (LinkedTo->Occupies_Cells()) {
					LinkedTo->Clear_Occupy_Bit(LinkedTo->PositionCoord);
					LinkedTo->IsOccupyingCell = false;
					LinkedTo->IsToPathAroundBlockage = false;
				}

				Cell oldcell;
				if (!TrackIndex) {
					oldcell = LinkedTo->PositionCell;
				} else {
					dir = ptr[TrackIndex - 1].Facing;
					Point2D prevoffset = ptr[TrackIndex - 1].Offset;
					oldcell = Coord(Smooth_Turn(prevoffset, dir), 0).As_Cell();
				}

				dir = ptr[TrackIndex].Facing;
				Coord movement = Coord(Smooth_Turn(offset, dir) - LinkedTo->PositionCoord, 0);
				Coord newcoord = movement + LinkedTo->PositionCoord;
				Cell step_cell = newcoord.As_Cell();
				Cell current_cell = LinkedTo->PositionCoord.As_Cell();
				Cell newcell = step_cell;

				if (step_cell != current_cell) {
					LinkedTo->Mark(MARK_UP);
					LinkedTo->PositionCoord = newcoord;
					CellClass * oldcellptr = &Map[oldcell];
					CellClass * newcellptr = &Map[newcell];
					if (newcellptr->Height == oldcellptr->Height - BRIDGE_CELL_HEIGHT && newcellptr->IsUnderBridge) {
						LinkedTo->IsOnBridge = true;
					}
					if (!newcellptr->IsUnderBridge && oldcellptr->IsUnderBridge) {
						LinkedTo->IsOnBridge = false;
					}
					if (LinkedTo->TClass->IsTrain) {
						UnitClass * unit = (UnitClass *)LinkedTo;
						if (!unit->IsFollowing) {
							bool is_bridge = LinkedTo->IsOnBridge || (LinkedTo->PositionCoord.Z >= (Map.Get_Height_GL(LinkedTo->PositionCoord) + BRIDGE_LEPTON_HEIGHT));
							ObjectClass * occupier = is_bridge ? Map[newcell].Cell_Bridge_Occupier() : Map[newcell].Cell_Occupier();
							while (occupier != NULL) {
								ObjectClass * next = occupier->Next;
								if (!occupier->IsCrushable(LinkedTo)) {
									int strength = 10000;
									occupier->Take_Damage(strength, 0, Rule->C4Warhead, NULL, true, true);
									strength = 20;
									unit->Take_Damage(strength, 0, Rule->C4Warhead, NULL, true, false);
								}
								occupier = next;
							}
						}
					}
					if (!LinkedTo->IsActive) return(false);
					LinkedTo->Mark(MARK_DOWN);

					if (newcellptr->Overlay != OVERLAY_NONE) {
						OverlayTypeClass * otype = OverlayTypes[newcellptr->Overlay];
						if (IsRocking && (LinkedTo->TClass->IsCrusher || LinkedTo->Has_Ability(ABILITY_CRUSHER)) && otype->IsWall) {
							if (LinkedTo->TClass->IsTiltsWhenCrushes) {
								LinkedTo->RockingForwardsPerFrame = -0.05f;
							}
						}
					}
					if (IsRocking && newcellptr->Cell_Unit() != NULL && LinkedTo->TClass->MZone == MZONE_CRUSHER_ALL) {
						LinkedTo->IsCrushing = true;
						if (LinkedTo->TClass->IsTiltsWhenCrushes) {
							LinkedTo->RockingForwardsPerFrame = -0.05f;
						}
					}
				} else {
					bool down = LinkedTo->IsDown;
					LinkedTo->IsDown = false;
					LinkedTo->PositionCoord = newcoord;
					LinkedTo->IsDown = down;
				}

				if (!LinkedTo->IsActive) {
					return(false);
				}

				bool down = LinkedTo->IsDown;
				LinkedTo->IsDown = false;
				LinkedTo->HeightAGL = 0;
				LinkedTo->IsDown = down;

				LinkedTo->PrimaryFacing.Set(dir);

				if (TrackIndex && RawTracks[tracknum-1].Cell == TrackIndex) {
					LinkedTo->Clear_Occupy_Bit(LinkedTo->PositionCoord);
				}

				if (nextface != FACING_COUNT && nextface != FACING_NONE && adj && RawTracks[tracknum-1].Jump == TrackIndex && TrackIndex) {
					TurnTrackType const * newtrack;
					int	tnum;

					tnum = (int)(Dir_Facing(track->Facing) * FACING_COUNT) + (int)nextface;
					newtrack = &TrackControl[tnum];
					if (newtrack->Track && RawTracks[newtrack->Track-1].Entry) {
						double oldspeed = LinkedTo->Speed;

						Coord c = Adjacent_Cell(HeadToCoord, nextface);

						switch (LinkedTo->Can_Enter_Cell(&Map[c.As_Cell()], nextface, LinkedTo->Get_Cell_Height())) {
							case MOVE_OK:
							case MOVE_MOVING_BLOCK:
								if (LinkedTo->RTTI == RTTI_UNIT && !((UnitClass *)LinkedTo)->Class->Passive) break;
								IsOnShortTrack = false;
								TrackNumber = tnum;
								track = newtrack;

								tracknum = track->Track;
								TrackIndex = RawTracks[tracknum-1].Entry-1;
								ptr = RawTracks[tracknum-1].Track;
								adj = false;

								Stop_Driver();
								IsDriving = true;
								LinkedTo->Per_Cell_Process(PCP_END);
								IsDriving = false;
								if (!LinkedTo->IsActive || LinkedTo->IsInLimbo || LinkedTo->IsFalling) return(false);
								if (Start_Driver(c)) {
									LinkedTo->Set_Speed(oldspeed);
									memcpy((char*)&LinkedTo->Path, (char*)&LinkedTo->Path[1], sizeof(LinkedTo->Path[0]) * (CONQUER_PATH_MAX-1));
									LinkedTo->Path[CONQUER_PATH_MAX-1] = FACING_NONE;
								}
								break;

							case MOVE_CLOAK:
								Map[c].Shimmer();
								break;

							case MOVE_CLOSED_GATE: {
									Cell gate = c.As_Cell();
									Map.Try_Open_Gate(LinkedTo, gate);
								}
								break;

							case MOVE_TEMP: {
									bool bridge;
									if (!Map[c].IsUnderBridge || abs(LinkedTo->PositionCoord.Z / LEVEL_LEPTON_H - Map[c].Height) <= 2) {
										bridge = false;
									} else {
										bridge = true;
									}
									Map[HeadToCoord].Incoming(COORD_NONE, true, true, bridge);
								}
								break;
						}
					}
				}
				TrackIndex++;

			} else {
				Coord dc = HeadToCoord - LinkedTo->PositionCoord;
				int d = abs(dc.X) + abs(dc.Y);
				actual += (int)((1.0 - (double)d / 11.0) * 7.0);
				LinkedTo->IsOccupyingCell = true;
				LinkedTo->IsToPathAroundBlockage = false;

				Cell poscell = LinkedTo->PositionCoord.As_Cell();
				if (poscell != HeadToCoord.As_Cell()) {

					LinkedTo->Mark(MARK_UP);
					LinkedTo->PositionCoord = HeadToCoord;
					LinkedTo->HeightAGL = 0;
					LinkedTo->Mark(MARK_DOWN);
				} else {
					bool down = LinkedTo->IsDown;
					LinkedTo->IsDown = false;
					LinkedTo->PositionCoord = HeadToCoord;
					LinkedTo->HeightAGL = 0;
					LinkedTo->IsDown = down;
				}

				Stop_Driver();
				TrackNumber = -1;
				TrackIndex = NULL;

				bool arrived = false;
				AbstractClass * target = LinkedTo->NavCom;
				if (target != NULL && LinkedTo->PositionCell == target->Destination_Coord(LinkedTo).As_Cell()) {
					if (abs(LinkedTo->Destination_Coord(LinkedTo).Z - DestinationCoord.Z) < 2 * LEVEL_LEPTON_H) {
						arrived = true;
						DestinationCoord = COORD_NONE;
						Stop_Driver();
						IsDriving = false;
					}
				}

				LinkedTo->Per_Cell_Process(PCP_END);
				if (LinkedTo == NULL || !LinkedTo->IsActive || LinkedTo->IsInLimbo || LinkedTo->IsFalling) return(true);

				if (arrived) {
					LinkedTo->AbortMotion();
					LinkedTo->Path[0] = FACING_NONE;
					if (LinkedTo->Mission == MISSION_MOVE && LinkedTo->Enter_Idle_Mode()) {
						return(true);
					}
				}

				if (LinkedTo->Is_Docked_For_Repair()) {
					return(true);
				}

				if (!LinkedTo->IsActive) return(false);

				break;
			}
		}
	}

	SpeedAccum = actual;

	if (actual > 0 && TrackNumber > -1) {
		TurnTrackType	const * track;
		TrackType		const	* ptr;
		int				tracknum;

		track = &TrackControl[TrackNumber];
		if (IsOnShortTrack) {
			tracknum = track->StartTrack;
		} else {
			tracknum = track->Track;
		}
		ptr = RawTracks[tracknum-1].Track;

		Dir256	dir;
		Point2D offset = ptr[TrackIndex].Offset;
		if (offset != Point2D(0, 0) || !TrackIndex) {

			Coord oldcoord = LinkedTo->PositionCoord;

			dir = ptr[TrackIndex].Facing;
			Coord movement(Smooth_Turn(offset, dir) - LinkedTo->PositionCoord, 0);
			Coord stepcoord = movement + LinkedTo->PositionCoord;
			CellClass * stepcellptr = &Map[stepcoord];

			Coord partial(0, 0, 0);
			movement = Lerp(partial, movement, SpeedAccum / 7.0);
			Coord partialcoord = oldcoord + movement;

			CellClass * oldcellptr = &Map[oldcoord];
			CellClass * partialcellptr = &Map[partialcoord];

			Coord coord = LinkedTo->PositionCoord;

			if (partialcellptr != stepcellptr && partialcellptr != oldcellptr) {
				if (SpeedAccum > 3) {
					coord = stepcoord;
				}
			} else {
				coord = partialcoord;
			}

			CellClass * newcellptr = &Map[Coord(coord)];

			if (coord.As_Cell() != LinkedTo->PositionCoord.As_Cell()) {
				LinkedTo->Mark(MARK_UP);
				LinkedTo->PositionCoord = coord;
				if (newcellptr->Height == oldcellptr->Height - BRIDGE_CELL_HEIGHT && newcellptr->IsUnderBridge) {
					LinkedTo->IsOnBridge = true;
				}
				if (!newcellptr->IsUnderBridge && oldcellptr->IsUnderBridge) {
					LinkedTo->IsOnBridge = false;
				}
				LinkedTo->Mark(MARK_DOWN);
			} else {
				bool down = LinkedTo->IsDown;
				LinkedTo->IsDown = false;
				LinkedTo->PositionCoord = coord;
				LinkedTo->IsDown = down;
			}
		}
	}

	return(false);
}

// FUNCTION: GAMEMD 0x004B4820
LayerType STDMETHODCALLTYPE DriveLocomotionClass::In_Which_Layer(void)
{
	return(LAYER_GROUND);
}

// FUNCTION: GAMEMD 0x004B4830
HRESULT STDMETHODCALLTYPE DriveLocomotionClass::GetClassID(CLSID * retval)
{
	if (retval == NULL) return(E_POINTER);
	*retval = CLSID_DriveLocomotion;
	return(S_OK);
}

// FUNCTION: GAMEMD 0x004B4770
void DriveLocomotionClass::Lay_Track(void)
{
}


// FUNCTION: GAMEMD 0x004B4780
Point2D DriveLocomotionClass::Smooth_Turn(Point2D const & adj, Dir256 & dir)
{
	Dir256 workdir = dir;
	int x,y;
	int temp;
	TrackControlType flags = TrackControl[TrackNumber].Flag;

	x = adj.X;
	y = adj.Y;

	if (flags & F_T) {
		temp	= x;
		x		= y;
		y 		= temp;
		workdir = (Dir256)((DIR_W - workdir) & DIR_MAX);
	}

	if (flags & F_X) {
		x 		 = -x;
		workdir = (Dir256)(-workdir & DIR_MAX);
	}

	if (flags & F_Y) {
		y = -y;
		workdir = (Dir256)((DIR_S - workdir) & DIR_MAX);
	}

	dir = workdir;

	return(Point2D(HeadToCoord.X + x, HeadToCoord.Y + y));
}


// FUNCTION: GAMEMD 0x004B4800
bool DriveLocomotionClass::Incoming(Cell cell)
{
	return(Map.Try_Open_Gate(LinkedTo, cell));
}


// FUNCTION: GAMEMD 0x004B4880
ZGradientType STDMETHODCALLTYPE DriveLocomotionClass::Z_Gradient(void)
{
	return(BASECLASS::Z_Gradient());
}

// FUNCTION: GAMEMD 0x004B4870
int STDMETHODCALLTYPE DriveLocomotionClass::Z_Adjust(void)
{
	return(0);
}


// FUNCTION: GAMEMD 0x004B48D0
void STDMETHODCALLTYPE DriveLocomotionClass::Mark_All_Occupation_Bits(int mark)
{
	if (HeadToCoord != COORD_NONE) {
		Mark_Track(HeadToCoord, (MarkType)mark);
	}
}


// FUNCTION: GAMEMD 0x004B4920
boolean STDMETHODCALLTYPE DriveLocomotionClass::Is_Moving_Here(CoordStruct to)
{
	Coord coord = Head_To_Coord();

	if (coord != COORD_NONE) {
		if (!IsOnShortTrack && TrackNumber != -1) {
			int tracknum = TrackControl[TrackNumber].Track;
			if (tracknum) {
				TrackType const * ptr = RawTracks[tracknum - 1].Track;
				int cellidx = RawTracks[tracknum - 1].Cell;
				if (cellidx > -1) {
					Dir256 dir = ptr[cellidx].Facing;

					if (TrackIndex < cellidx && cellidx != -1) {
						Point2D pt = Smooth_Turn(ptr[cellidx].Offset, dir);
						Coord coord = LinkedTo->PositionCoord;
						coord.X = pt.X;
						coord.Y = pt.Y;
						if (coord.As_Cell() == ((Coord &)to).As_Cell() && abs(coord.Z - to.Z) <= LEVEL_LEPTON_H) {
							return(true);
						}
					}
				}
			}
		}

		if (coord.As_Cell() == ((Coord &)to).As_Cell() && abs(coord.Z - to.Z) <= LEVEL_LEPTON_H) {
			return(true);
		}
	}

	return(false);
}


// FUNCTION: GAMEMD 0x004B4B00
boolean STDMETHODCALLTYPE DriveLocomotionClass::Will_Jump_Tracks(void)
{
	TurnTrackType	const * track;
	int				tracknum;
	FacingType		nextface;
	bool				adj;

	nextface = LinkedTo->Path[0];

	if (nextface >= FACING_NONE && nextface <= FACING_COUNT) {

		track = &TrackControl[TrackNumber];
		if (IsOnShortTrack) {
			tracknum = track->StartTrack;
		} else {
			tracknum = track->Track;
		}

		adj = false;
		if (nextface != FACING_COUNT && nextface != FACING_NONE && Dir_Facing(track->Facing) != nextface) {
			adj = true;
		}

		if (nextface != FACING_COUNT && nextface != FACING_NONE && adj && RawTracks[tracknum-1].Jump == TrackIndex && TrackIndex) {
			TurnTrackType const * newtrack;
			int	tnum;

			tnum = (int)(Dir_Facing(track->Facing) * FACING_COUNT) + (int)nextface;
			newtrack = &TrackControl[tnum];
			if (newtrack->Track && RawTracks[newtrack->Track-1].Entry) {
				return(true);
			}
		}
	}
	return(false);
}


// FUNCTION: GAMEMD 0x004B4BE0
void STDMETHODCALLTYPE DriveLocomotionClass::Lock(void)
{
	IsLocomotorUnlocked = false;
}

// FUNCTION: GAMEMD 0x004B4BF0
void STDMETHODCALLTYPE DriveLocomotionClass::Unlock(void)
{
	IsLocomotorUnlocked = true;
}

// FUNCTION: GAMEMD 0x004B4C00
int STDMETHODCALLTYPE DriveLocomotionClass::Get_Track_Number(void)
{
	return(TrackNumber);
}

// FUNCTION: GAMEMD 0x004B4C10
int STDMETHODCALLTYPE DriveLocomotionClass::Get_Track_Index(void)
{
	return(TrackIndex);
}

// FUNCTION: GAMEMD 0x004B4C20
int STDMETHODCALLTYPE DriveLocomotionClass::Get_Speed_Accum(void)
{
	return(SpeedAccum);
}

// FUNCTION: GAMEMD 0x004B4C30
// LocomotionClass::IsDirty

// FUNCTION: GAMEMD 0x004B4C50
// LocomotionClass::Is_Really_Moving_Now

// FUNCTION: GAMEMD 0x004B4C60
// LocomotionClass::Get_Status

// FUNCTION: GAMEMD 0x004B4C70
// LocomotionClass::Acquire_Hunter_Seeker_Target

// FUNCTION: GAMEMD 0x004B4C80
// LocomotionClass::Is_Surfacing

// FUNCTION: GAMEMD 0x004B4C90
// LocomotionClass::Stop_Movement_Animation

// FUNCTION: GAMEMD 0x004B4CA0
// LocomotionClass::Limbo

// FUNCTION: GAMEMD 0x004B4CB0
ULONG STDMETHODCALLTYPE DriveLocomotionClass::AddRef(void)
{
	return(BASECLASS::AddRef());
}

// FUNCTION: GAMEMD 0x004B4CC0
ULONG STDMETHODCALLTYPE DriveLocomotionClass::Release(void)
{
	return(BASECLASS::Release());
}

// FUNCTION: GAMEMD 0x004B4CD0
// DriveLocomotionClass::Is_Piggybacking

// FUNCTION: GAMEMD 0x004B4CF0
// DriveLocomotionClass::Fetch_Object_Size

// SYNTHETIC: GAMEMD 0x004B4D00
// ??_GDriveLocomotionClass@@UAEPAXI@Z


// TEMPLATE: GAMEMD 0x004B4D50
// ?_Release@?$_com_ptr_t@V?$_com_IIID@UIPersist@@$1?_GUID_0000010c_0000_0000_c000_000000000046@@3U__s_GUID@@A@@@@AAEXXZ
template class _com_ptr_t<_com_IIID<IPersist, &__uuidof(IPersist)> >;

// TEMPLATE: GAMEMD 0x004B4D60
// ?_Release@?$_com_ptr_t@V?$_com_IIID@UIPersistStream@@$1?_GUID_00000109_0000_0000_c000_000000000046@@3U__s_GUID@@A@@@@AAEXXZ
template class _com_ptr_t<_com_IIID<IPersistStream, &__uuidof(IPersistStream)> >;

// TEMPLATE: GAMEMD 0x004B4D70
// ?Value@?$CDTimerClass@VFrameTimerClass@@@@QBEHXZ
template class CDTimerClass<FrameTimerClass>;

// FUNCTION: GAMEMD 0x004B4D90
// DriveLocomotionClass::QueryInterface

// FUNCTION: GAMEMD 0x004B4DA0
// DriveLocomotionClass::AddRef

// FUNCTION: GAMEMD 0x004B4DB0
// DriveLocomotionClass::Release

// FUNCTION: GAMEMD 0x004B4DC0
// DriveLocomotionClass::QueryInterface

// FUNCTION: GAMEMD 0x004B4DD0
// DriveLocomotionClass::AddRef

// FUNCTION: GAMEMD 0x004B4DE0
// DriveLocomotionClass::Release

// Smooth-turn offsets are relative to the destination cell.
DriveLocomotionClass::TrackType const DriveLocomotionClass::Track1[24] = {
	{{0, 245}, (Dir256)0},
	{{0, 234}, (Dir256)0},
	{{0, 223}, (Dir256)0},
	{{0, 212}, (Dir256)0},
	{{0, 201}, (Dir256)0},
	{{0, 190}, (Dir256)0},
	{{0, 179}, (Dir256)0},
	{{0, 168}, (Dir256)0},
	{{0, 157}, (Dir256)0},
	{{0, 146}, (Dir256)0},
	{{0, 135}, (Dir256)0},
	{{0, 124}, (Dir256)0},		// Track jump check here.
	{{0, 113}, (Dir256)0},
	{{0, 102}, (Dir256)0},
	{{0, 91}, (Dir256)0},
	{{0, 80}, (Dir256)0},
	{{0, 69}, (Dir256)0},
	{{0, 58}, (Dir256)0},
	{{0, 47}, (Dir256)0},
	{{0, 36}, (Dir256)0},
	{{0, 25}, (Dir256)0},
	{{0, 14}, (Dir256)0},
	{{0, 3}, (Dir256)0},
	{{0, 0}, (Dir256)0}
};

DriveLocomotionClass::TrackType const DriveLocomotionClass::Track2[] = {
	{{-248, 248}, (Dir256)32},
	{{-240, 240}, (Dir256)32},
	{{-232, 232}, (Dir256)32},
	{{-224, 224}, (Dir256)32},
	{{-216, 216}, (Dir256)32},
	{{-208, 208}, (Dir256)32},
	{{-200, 200}, (Dir256)32},
	{{-192, 192}, (Dir256)32},
	{{-184, 184}, (Dir256)32},
	{{-176, 176}, (Dir256)32},
	{{-168, 168}, (Dir256)32},
	{{-160, 160}, (Dir256)32},
	{{-152, 152}, (Dir256)32},
	{{-144, 144}, (Dir256)32},
	{{-136, 136}, (Dir256)32},
	{{-129, 129}, (Dir256)32},		// Track jump check here.
	{{-120, 120}, (Dir256)32},
	{{-112, 112}, (Dir256)32},
	{{-104, 104}, (Dir256)32},
	{{-96, 96}, (Dir256)32},
	{{-88, 88}, (Dir256)32},
	{{-80, 80}, (Dir256)32},
	{{-72, 72}, (Dir256)32},
	{{-64, 64}, (Dir256)32},
	{{-56, 56}, (Dir256)32},
	{{-48, 48}, (Dir256)32},
	{{-40, 40}, (Dir256)32},
	{{-32, 32}, (Dir256)32},
	{{-24, 24}, (Dir256)32},
	{{-16, 16}, (Dir256)32},
	{{-8, 8}, (Dir256)32},
	{{0, 0}, (Dir256)32}
};

DriveLocomotionClass::TrackType const DriveLocomotionClass::Track3[] = {
	{{-256, 501}, (Dir256)0},
	{{-256, 490}, (Dir256)0},
	{{-256, 479}, (Dir256)0},
	{{-256, 468}, (Dir256)0},
	{{-256, 457}, (Dir256)0},
	{{-256, 446}, (Dir256)0},
	{{-256, 435}, (Dir256)0},
	{{-256, 424}, (Dir256)0},
	{{-256, 413}, (Dir256)0},
	{{-256, 402}, (Dir256)0},
	{{-256, 391}, (Dir256)0},
	{{-256, 383}, (Dir256)0},
	{{-256, 373}, (Dir256)0},		// Jump entry point here.
	{{-256, 363}, (Dir256)0},
	{{-254, 352}, (Dir256)1},
	{{-252, 341}, (Dir256)3},
	{{-250, 332}, (Dir256)4},
	{{-248, 321}, (Dir256)5},
	{{-245, 311}, (Dir256)7},
	{{-241, 302}, (Dir256)8},
	{{-237, 292}, (Dir256)9},
	{{-233, 282}, (Dir256)11},
	{{-229, 272}, (Dir256)12},
	{{-225, 263}, (Dir256)13},		// Center cell processing here.
	{{-220, 252}, (Dir256)15},
	{{-216, 243}, (Dir256)16},
	{{-212, 236}, (Dir256)17},
	{{-206, 224}, (Dir256)19},
	{{-202, 215}, (Dir256)20},
	{{-195, 207}, (Dir256)21},
	{{-190, 198}, (Dir256)23},
	{{-183, 186}, (Dir256)24},
	{{-179, 176}, (Dir256)25},
	{{-168, 168}, (Dir256)27},
	{{-160, 160}, (Dir256)28},
	{{-152, 152}, (Dir256)29},
	{{-144, 144}, (Dir256)31},
	{{-136, 136}, (Dir256)32},
	{{-129, 129}, (Dir256)32},		// Track jump check here.
	{{-120, 120}, (Dir256)32},
	{{-112, 112}, (Dir256)32},
	{{-104, 104}, (Dir256)32},
	{{-96, 96}, (Dir256)32},
	{{-88, 88}, (Dir256)32},
	{{-80, 80}, (Dir256)32},
	{{-72, 72}, (Dir256)32},
	{{-64, 64}, (Dir256)32},
	{{-56, 56}, (Dir256)32},
	{{-48, 48}, (Dir256)32},
	{{-40, 40}, (Dir256)32},
	{{-32, 32}, (Dir256)32},
	{{-24, 24}, (Dir256)32},
	{{-16, 16}, (Dir256)32},
	{{-8, 8}, (Dir256)32},
	{{0, 0}, (Dir256)32}
};

DriveLocomotionClass::TrackType const DriveLocomotionClass::Track4[] = {
	{{-256, 245}, (Dir256)0},
	{{-256, 235}, (Dir256)0},
	{{-256, 224}, (Dir256)0},
	{{-256, 213}, (Dir256)0},
	{{-255, 203}, (Dir256)0},
	{{-253, 192}, (Dir256)0},
	{{-251, 181}, (Dir256)1},
	{{-249, 171}, (Dir256)1},
	{{-246, 160}, (Dir256)2},
	{{-243, 149}, (Dir256)3},
	{{-240, 139}, (Dir256)4},
	{{-236, 127}, (Dir256)5},		// Track entry here.
	{{-232, 117}, (Dir256)8},
	{{-228, 109}, (Dir256)12},
	{{-222, 99}, (Dir256)16},
	{{-219, 90}, (Dir256)20},
	{{-213, 82}, (Dir256)23},
	{{-206, 72}, (Dir256)27},
	{{-201, 64}, (Dir256)32},
	{{-195, 56}, (Dir256)36},
	{{-186, 48}, (Dir256)39},
	{{-177, 43}, (Dir256)43},
	{{-168, 36}, (Dir256)47},
	{{-160, 32}, (Dir256)51},
	{{-147, 27}, (Dir256)54},
	{{-135, 23}, (Dir256)57},
	{{-126, 20}, (Dir256)60},		// Track jump here.
	{{-113, 17}, (Dir256)62},
	{{-104, 13}, (Dir256)63},
	{{-94, 9}, (Dir256)64},
	{{-84, 6}, (Dir256)64},
	{{-75, 4}, (Dir256)66},
	{{-64, 3}, (Dir256)64},
	{{-53, 2}, (Dir256)64},
	{{-43, 1}, (Dir256)64},
	{{-32, 0}, (Dir256)64},
	{{-21, 0}, (Dir256)64},
	{{-11, 0}, (Dir256)64},
	{{0, 0}, (Dir256)64}
};

DriveLocomotionClass::TrackType const DriveLocomotionClass::Track5[] = {
	{{-504, -8}, (Dir256)32},
	{{-496, -16}, (Dir256)32},
	{{-488, -24}, (Dir256)32},
	{{-480, -32}, (Dir256)32},
	{{-472, -40}, (Dir256)32},
	{{-464, -48}, (Dir256)32},
	{{-456, -56}, (Dir256)32},
	{{-448, -64}, (Dir256)32},
	{{-440, -72}, (Dir256)32},
	{{-432, -80}, (Dir256)32},
	{{-424, -88}, (Dir256)32},
	{{-416, -96}, (Dir256)32},
	{{-408, -104}, (Dir256)32},
	{{-400, -112}, (Dir256)32},
	{{-392, -120}, (Dir256)32},
	{{-385, -127}, (Dir256)32},		// Track entry here.
	{{-376, -136}, (Dir256)32},
	{{-368, -143}, (Dir256)32},
	{{-361, -150}, (Dir256)32},
	{{-353, -158}, (Dir256)32},
	{{-344, -166}, (Dir256)32},
	{{-336, -173}, (Dir256)35},
	{{-329, -181}, (Dir256)38},
	{{-322, -188}, (Dir256)41},
	{{-316, -194}, (Dir256)44},
	{{-306, -199}, (Dir256)47},
	{{-296, -204}, (Dir256)50},
	{{-288, -208}, (Dir256)53},
	{{-277, -211}, (Dir256)56},
	{{-267, -212}, (Dir256)59},
	{{-256, -213}, (Dir256)62},
	{{-245, -212}, (Dir256)66},
	{{-235, -211}, (Dir256)69},
	{{-225, -208}, (Dir256)72},
	{{-216, -204}, (Dir256)75},
	{{-208, -199}, (Dir256)78},
	{{-198, -194}, (Dir256)81},
	{{-188, -188}, (Dir256)84},
	{{-181, -181}, (Dir256)87},
	{{-176, -173}, (Dir256)90},
	{{-168, -166}, (Dir256)93},
	{{-160, -158}, (Dir256)96},
	{{-152, -150}, (Dir256)96},
	{{-144, -143}, (Dir256)96},
	{{-136, -136}, (Dir256)96},
	{{-129, -129}, (Dir256)96},		// Track jump check here.
	{{-120, -120}, (Dir256)96},
	{{-112, -112}, (Dir256)96},
	{{-104, -104}, (Dir256)96},
	{{-96, -96}, (Dir256)96},
	{{-88, -88}, (Dir256)96},
	{{-80, -80}, (Dir256)96},
	{{-72, -72}, (Dir256)96},
	{{-64, -64}, (Dir256)96},
	{{-56, -56}, (Dir256)96},
	{{-48, -48}, (Dir256)96},
	{{-40, -40}, (Dir256)96},
	{{-32, -32}, (Dir256)96},
	{{-24, -24}, (Dir256)96},
	{{-16, -16}, (Dir256)96},
	{{-8, -8}, (Dir256)96},
	{{0, 0}, (Dir256)96}
};

DriveLocomotionClass::TrackType const DriveLocomotionClass::Track6[] = {
	{{-512, 256}, (Dir256)32},
	{{-504, 248}, (Dir256)32},
	{{-496, 240}, (Dir256)32},
	{{-488, 232}, (Dir256)32},
	{{-480, 224}, (Dir256)32},
	{{-472, 216}, (Dir256)32},
	{{-464, 208}, (Dir256)32},
	{{-456, 200}, (Dir256)32},
	{{-448, 192}, (Dir256)32},
	{{-440, 184}, (Dir256)32},
	{{-432, 176}, (Dir256)32},
	{{-424, 168}, (Dir256)32},
	{{-416, 160}, (Dir256)32},
	{{-408, 152}, (Dir256)32},
	{{-400, 144}, (Dir256)32},
	{{-392, 136}, (Dir256)32},
	{{-385, 129}, (Dir256)32},		// Jump entry point here.
	{{-376, 120}, (Dir256)32},
	{{-368, 112}, (Dir256)32},
	{{-360, 104}, (Dir256)32},
	{{-352, 96}, (Dir256)32},
	{{-344, 88}, (Dir256)32},
	{{-338, 85}, (Dir256)32},
	{{-328, 78}, (Dir256)35},
	{{-320, 72}, (Dir256)37},
	{{-311, 66}, (Dir256)40},
	{{-302, 59}, (Dir256)43},
	{{-294, 55}, (Dir256)45},
	{{-285, 50}, (Dir256)48},
	{{-277, 43}, (Dir256)51},
	{{-267, 38}, (Dir256)53},
	{{-258, 34}, (Dir256)56},
	{{-248, 28}, (Dir256)59},
	{{-238, 25}, (Dir256)61},
	{{-229, 21}, (Dir256)64},
	{{-218, 17}, (Dir256)64},
	{{-208, 14}, (Dir256)64},
	{{-199, 11}, (Dir256)64},
	{{-189, 9}, (Dir256)64},
	{{-178, 7}, (Dir256)64},
	{{-169, 5}, (Dir256)64},
	{{-158, 3}, (Dir256)64},
	{{-147, 1}, (Dir256)64},
	{{-137, 0}, (Dir256)64},
	{{-129, 0}, (Dir256)64},		// Track jump check here.
	{{-117, 0}, (Dir256)64},
	{{-107, 0}, (Dir256)64},
	{{-96, 0}, (Dir256)64},
	{{-85, 0}, (Dir256)64},
	{{-75, 0}, (Dir256)64},
	{{-64, 0}, (Dir256)64},
	{{-53, 0}, (Dir256)64},
	{{-43, 0}, (Dir256)64},
	{{-32, 0}, (Dir256)64},
	{{-21, 0}, (Dir256)64},
	{{-11, 0}, (Dir256)64},
	{{0, 0}, (Dir256)64}
};

DriveLocomotionClass::TrackType const DriveLocomotionClass::Track7[] = {
	{{-1, 6}, (Dir256)0},
	{{-2, 12}, (Dir256)4},
	{{-4, 17}, (Dir256)8},
	{{-6, 24}, (Dir256)12},
	{{-10, 31}, (Dir256)16},
	{{-13, 36}, (Dir256)19},
	{{-16, 43}, (Dir256)22},
	{{-3, 48}, (Dir256)23},
	{{-21, 53}, (Dir256)24},
	{{-24, 56}, (Dir256)25},
	{{-26, 60}, (Dir256)26},
	{{-29, 64}, (Dir256)27},
	{{-32, 67}, (Dir256)28},
	{{-35, 70}, (Dir256)29},
	{{-33, 67}, (Dir256)30},
	{{-31, 64}, (Dir256)30},
	{{-29, 60}, (Dir256)30},
	{{-27, 56}, (Dir256)30},
	{{-25, 53}, (Dir256)31},
	{{-23, 48}, (Dir256)31},
	{{-21, 43}, (Dir256)31},
	{{-19, 36}, (Dir256)31},
	{{-15, 31}, (Dir256)31},
	{{-12, 24}, (Dir256)32},
	{{-9, 17}, (Dir256)32},
	{{-6, 12}, (Dir256)32},
	{{-3, 6}, (Dir256)32},
	{{0, 0}, (Dir256)32}
};

DriveLocomotionClass::TrackType const DriveLocomotionClass::Track8[] = {
	{{-4, 3}, (Dir256)32},
	{{-9, 6}, (Dir256)36},
	{{-15, 10}, (Dir256)40},
	{{-21, 12}, (Dir256)44},
	{{-28, 13}, (Dir256)46},
	{{-36, 14}, (Dir256)48},
	{{-43, 15}, (Dir256)50},
	{{-48, 16}, (Dir256)52},
	{{-55, 17}, (Dir256)54},
	{{-62, 18}, (Dir256)56},
	{{-64, 17}, (Dir256)58},
	{{-62, 16}, (Dir256)60},
	{{-55, 14}, (Dir256)62},
	{{-49, 12}, (Dir256)64},
	{{-43, 10}, (Dir256)64},
	{{-38, 8}, (Dir256)64},
	{{-30, 6}, (Dir256)64},
	{{-23, 4}, (Dir256)64},
	{{-17, 2}, (Dir256)64},
	{{-11, 1}, (Dir256)64},
	{{-7, 0}, (Dir256)64},
	{{0, 0}, (Dir256)64}
};

DriveLocomotionClass::TrackType const DriveLocomotionClass::Track9[] = {
	{{2, -11}, (Dir256)0},
	{{4, -21}, (Dir256)2},
	{{6, -32}, (Dir256)4},
	{{9, -43}, (Dir256)6},
	{{12, -50}, (Dir256)9},
	{{15, -56}, (Dir256)11},
	{{18, -64}, (Dir256)13},
	{{21, -72}, (Dir256)16},
	{{18, -64}, (Dir256)18},
	{{14, -56}, (Dir256)20},
	{{10, -50}, (Dir256)22},
	{{4, -43}, (Dir256)24},
	{{0, -34}, (Dir256)26},
	{{-8, -23}, (Dir256)28},
	{{-14, -18}, (Dir256)30},
	{{-21, -11}, (Dir256)32},
	{{-31, -3}, (Dir256)34},
	{{-40, 2}, (Dir256)36},
	{{-46, 7}, (Dir256)39},
	{{-53, 11}, (Dir256)41},
	{{-59, 16}, (Dir256)43},
	{{-66, 19}, (Dir256)45},
	{{-73, 21}, (Dir256)48},
	{{-66, 19}, (Dir256)50},
	{{-59, 17}, (Dir256)52},
	{{-52, 11}, (Dir256)54},
	{{-44, 8}, (Dir256)56},
	{{-33, 5}, (Dir256)58},
	{{-21, 3}, (Dir256)62},
	{{-11, 1}, (Dir256)64},
	{{0, 0}, (Dir256)64}
};

DriveLocomotionClass::TrackType const DriveLocomotionClass::Track10[] = {
	{{11, -10}, (Dir256)32},
	{{21, -16}, (Dir256)37},
	{{32, -21}, (Dir256)42},
	{{43, -23}, (Dir256)47},
	{{50, -27}, (Dir256)52},
	{{56, -29}, (Dir256)57},
	{{64, -32}, (Dir256)60},
	{{56, -30}, (Dir256)62},
	{{50, -28}, (Dir256)64},
	{{42, -27}, (Dir256)68},
	{{30, -26}, (Dir256)70},
	{{21, -25}, (Dir256)72},
	{{11, -24}, (Dir256)74},
	{{0, -23}, (Dir256)76},
	{{-11, -24}, (Dir256)78},
	{{-21, -25}, (Dir256)80},
	{{-32, -26}, (Dir256)82},
	{{-43, -27}, (Dir256)84},
	{{-50, -28}, (Dir256)86},
	{{-59, -30}, (Dir256)88},
	{{-64, -32}, (Dir256)90},
	{{-59, -29}, (Dir256)92},
	{{-50, -27}, (Dir256)94},
	{{-43, -23}, (Dir256)95},
	{{-32, -21}, (Dir256)96},
	{{-21, -16}, (Dir256)96},
	{{-11, -10}, (Dir256)96},
	{{0, 0}, (Dir256)96}
};

DriveLocomotionClass::TrackType const DriveLocomotionClass::Track11[] = {
	{{0, 256}, DIR_SW},
	{{8, 243}, DIR_SW},
	{{16, 229}, DIR_SW},
	{{24, 214}, DIR_SW},
	{{32, 200}, DIR_SW},
	{{40, 185}, DIR_SW},
	{{48, 171}, DIR_SW},
	{{56, 156}, DIR_SW},
	{{64, 141}, DIR_SW},
	{{72, 127}, DIR_SW},
	{{80, 113}, DIR_SW},
	{{88, 100}, DIR_SW},
	{{96, 85}, DIR_SW},

	{{0, 0}, DIR_SW}
};

DriveLocomotionClass::TrackType const DriveLocomotionClass::Track12[] = {
	{{96, -171}, DIR_SW},
	{{88, -156}, DIR_SW},
	{{80, -143}, DIR_SW},
	{{72, -129}, DIR_SW},
	{{64, -115}, DIR_SW},
	{{56, -100}, DIR_SW},
	{{48, -85}, DIR_SW},
	{{40, -71}, DIR_SW},
	{{32, -56}, DIR_SW},
	{{24, -42}, DIR_SW},
	{{16, -27}, DIR_SW},
	{{8, -13}, DIR_SW},

	{{0, 0}, DIR_SW}
};

DriveLocomotionClass::TrackType const DriveLocomotionClass::Track13[] = {
	{{-670, -68}, DIR_E},
	{{-660, -67}, DIR_E},
	{{-650, -66}, DIR_E},
	{{-639, -65}, DIR_E},
	{{-630, -64}, DIR_E},
	{{-620, -63}, DIR_E},
	{{-610, -62}, DIR_E},
	{{-600, -61}, DIR_E},
	{{-590, -60}, DIR_E},
	{{-580, -59}, DIR_E},
	{{-570, -58}, DIR_E},
	{{-560, -57}, DIR_E},
	{{-550, -56}, DIR_E},
	{{-540, -55}, DIR_E},
	{{-530, -54}, DIR_E},
	{{-520, -53}, DIR_E},
	{{-510, -52}, DIR_E},
	{{-500, -51}, DIR_E},
	{{-490, -50}, DIR_E},
	{{-480, -49}, DIR_E},
	{{-470, -48}, DIR_E},
	{{-460, -47}, DIR_E},
	{{-450, -46}, DIR_E},
	{{-440, -45}, DIR_E},
	{{-430, -44}, DIR_E},
	{{-420, -43}, DIR_E},
	{{-410, -42}, DIR_E},
	{{-400, -41}, DIR_E},
	{{-390, -40}, DIR_E},
	{{-380, -39}, DIR_E},
	{{-370, -38}, DIR_E},
	{{-360, -37}, DIR_E},
	{{-350, -36}, DIR_E},
	{{-340, -35}, DIR_E},
	{{-330, -34}, DIR_E},
	{{-320, -33}, DIR_E},
	{{-310, -32}, DIR_E},
	{{-300, -31}, DIR_E},
	{{-290, -30}, DIR_E},
	{{-280, -29}, DIR_E},
	{{-270, -28}, DIR_E},
	{{-260, -27}, DIR_E},
	{{-250, -26}, DIR_E},
	{{-240, -25}, DIR_E},
	{{-230, -24}, DIR_E},
	{{-220, -23}, DIR_E},
	{{-210, -22}, DIR_E},
	{{-200, -21}, DIR_E},
	{{-190, -20}, DIR_E},
	{{-180, -19}, DIR_E},
	{{-170, -18}, DIR_E},
	{{-160, -17}, DIR_E},
	{{-150, -16}, DIR_E},
	{{-140, -15}, DIR_E},
	{{-130, -14}, DIR_E},
	{{-120, -13}, DIR_E},
	{{-110, -12}, DIR_E},
	{{-100, -11}, DIR_E},
	{{-90, -10}, DIR_E},
	{{-80, -9}, DIR_E},
	{{-70, -8}, DIR_E},
	{{-60, -7}, DIR_E},
	{{-50, -6}, DIR_E},
	{{-40, -5}, DIR_E},
	{{-30, -4}, DIR_E},
	{{-20, -3}, DIR_E},
	{{-10, -2}, DIR_E},
	{{0, -1}, DIR_E},

	{{0, 0}, DIR_E}
};

// Bunker entry follows the last half of the straight northeast track.
DriveLocomotionClass::TrackType const DriveLocomotionClass::BunkerEntryTrack[] = {
	{{-120, 120}, DIR_NE},
	{{-112, 112}, DIR_NE},
	{{-104, 104}, DIR_NE},
	{{-96, 96}, DIR_NE},
	{{-88, 88}, DIR_NE},
	{{-80, 80}, DIR_NE},
	{{-72, 72}, DIR_NE},
	{{-64, 64}, DIR_NE},
	{{-56, 56}, DIR_NE},
	{{-48, 48}, DIR_NE},
	{{-40, 40}, DIR_NE},
	{{-32, 32}, DIR_NE},
	{{-24, 24}, DIR_NE},
	{{-16, 16}, DIR_NE},
	{{-8, 8}, DIR_NE},
	{{0, 0}, DIR_NE}
};

DriveLocomotionClass::TrackType const DriveLocomotionClass::BunkerExitTrack[17] = {
	{{128, -128}, DIR_S},
	{{124, -112}, (Dir256)132},
	{{119, -96}, (Dir256)136},
	{{115, -80}, (Dir256)140},
	{{111, -64}, (Dir256)144},
	{{106, -57}, (Dir256)148},
	{{101, -50}, (Dir256)152},
	{{96, -44}, (Dir256)156},
	{{91, -37}, DIR_SW},
	{{84, -32}, (Dir256)164},
	{{77, -27}, (Dir256)168},
	{{70, -22}, (Dir256)172},
	{{64, -17}, (Dir256)176},
	{{48, -12}, (Dir256)180},
	{{32, -8}, (Dir256)184},
	{{16, -4}, (Dir256)188},
	{{0, 0}, DIR_W}
};

// Each raw track supplies the jump, entry, and cell processing indices.
DriveLocomotionClass::RawTrackType const DriveLocomotionClass::RawTracks[15] = {
	{Track1, -1, 0, -1},
	{Track2, -1, 0, -1},
	{Track3, 37, 12, 22},
	{Track4, 26, 11, 19},
	{Track5, 45, 15, 31},
	{Track6, 44, 16, 27},
	{Track7, -1, 0, -1},
	{Track8, -1, 0, -1},
	{Track9, -1, 0, -1},
	{Track10, -1, 0, -1},
	{Track11, -1, 0, -1},
	{Track12, -1, 0, -1},
	{Track13, -1, 0, -1},
	{BunkerEntryTrack, -1, 0, -1},
	{BunkerExitTrack, -1, 0, -1}
};

// Index by incoming and outgoing facing, followed by the special forced tracks.
DriveLocomotionClass::TurnTrackType const DriveLocomotionClass::TrackControl[72] = {
	{1, 0, DIR_N, F_},
	{3, 7, DIR_NE, F_D},
	{4, 9, DIR_E, F_D},
	{0, 0, DIR_SE, F_},
	{0, 0, DIR_S, F_},
	{0, 0, DIR_SW, F_},
	{4, 9, DIR_W, (TrackControlType)(F_X | F_D)},
	{3, 7, DIR_NW, (TrackControlType)(F_X | F_D)},
	{6, 8, DIR_N, (TrackControlType)(F_T | F_X | F_Y | F_D)},
	{2, 0, DIR_NE, F_},
	{6, 8, DIR_E, F_D},
	{5, 10, DIR_SE, F_D},
	{0, 0, DIR_S, F_},
	{0, 0, DIR_SW, F_},
	{0, 0, DIR_W, F_},
	{5, 10, DIR_NW, (TrackControlType)(F_T | F_X | F_Y | F_D)},
	{4, 9, DIR_N, (TrackControlType)(F_T | F_X | F_Y | F_D)},
	{3, 7, DIR_NE, (TrackControlType)(F_T | F_X | F_Y | F_D)},
	{1, 0, DIR_E, (TrackControlType)(F_T | F_X)},
	{3, 7, DIR_SE, (TrackControlType)(F_T | F_X | F_D)},
	{4, 9, DIR_S, (TrackControlType)(F_T | F_X | F_D)},
	{0, 0, DIR_SW, F_},
	{0, 0, DIR_W, F_},
	{0, 0, DIR_NW, F_},
	{0, 0, DIR_N, F_},
	{5, 10, DIR_NE, (TrackControlType)(F_Y | F_D)},
	{6, 8, DIR_E, (TrackControlType)(F_Y | F_D)},
	{2, 0, DIR_SE, F_Y},
	{6, 8, DIR_S, (TrackControlType)(F_T | F_X | F_D)},
	{5, 10, DIR_SW, (TrackControlType)(F_T | F_X | F_D)},
	{0, 0, DIR_W, F_},
	{0, 0, DIR_NW, F_},
	{0, 0, DIR_N, F_},
	{0, 0, DIR_NE, F_},
	{4, 9, DIR_E, (TrackControlType)(F_Y | F_D)},
	{3, 7, DIR_SE, (TrackControlType)(F_Y | F_D)},
	{1, 0, DIR_S, F_Y},
	{3, 7, DIR_SW, (TrackControlType)(F_X | F_Y | F_D)},
	{4, 9, DIR_W, (TrackControlType)(F_X | F_Y | F_D)},
	{0, 0, DIR_NW, F_},
	{0, 0, DIR_N, F_},
	{0, 0, DIR_NE, F_},
	{0, 0, DIR_E, F_},
	{5, 10, DIR_SE, (TrackControlType)(F_T | F_D)},
	{6, 8, DIR_S, (TrackControlType)(F_T | F_D)},
	{2, 0, DIR_SW, F_T},
	{6, 8, DIR_W, (TrackControlType)(F_X | F_Y | F_D)},
	{5, 10, DIR_NW, (TrackControlType)(F_X | F_Y | F_D)},
	{4, 9, DIR_N, (TrackControlType)(F_T | F_Y | F_D)},
	{0, 0, DIR_NE, F_},
	{0, 0, DIR_E, F_},
	{0, 0, DIR_SE, F_},
	{4, 9, DIR_S, (TrackControlType)(F_T | F_D)},
	{3, 7, DIR_SW, (TrackControlType)(F_T | F_D)},
	{1, 0, DIR_W, F_T},
	{3, 7, DIR_NW, (TrackControlType)(F_T | F_Y | F_D)},
	{6, 8, DIR_N, (TrackControlType)(F_T | F_Y | F_D)},
	{5, 10, DIR_NE, (TrackControlType)(F_T | F_Y | F_D)},
	{0, 0, DIR_E, F_},
	{0, 0, DIR_SE, F_},
	{0, 0, DIR_S, F_},
	{5, 10, DIR_SW, (TrackControlType)(F_X | F_D)},
	{6, 8, DIR_W, (TrackControlType)(F_X | F_D)},
	{2, 0, DIR_NW, F_X},

	{11, 11, DIR_SW, F_},
	{12, 12, DIR_SW, F_},
	{13, 13, DIR_SW, F_},

	// Controls 67 through 70 enter a bunker from the four diagonal headings.
	{14, 14, DIR_NE, F_},
	{14, 14, DIR_SE, F_Y},
	{14, 14, DIR_SW, F_T},
	{14, 14, DIR_NW, F_X},
	// Control 71 is used when a building unloads the bunker.
	{15, 15, DIR_W, F_}
};
