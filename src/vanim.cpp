// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#define INCLUDE_COM
#include "always.h"
#include "geometry.h"
#include "vanim.h"
#include "_convert.h"
#include "_rect.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "_vanim.h"
#include "anim.h"
#include "cell.h"
#include "combat.h"
#include "crc.h"
#include "draw.h"
#include "house.h"
#include "inline.h"
#include "lightcon.h"
#include "notify.h"
#include "overlay.h"
#include "overtype.h"
#include "partsys.h"
#include "rect.h"
#include "rules.h"
#include "scheme.h"
#include "sun.h"
#include "swizzle.h"
#include "tactical.h"
#include "techno.h"
#include "tiberium.h"
#include "tracker.h"
#include "vanimtype.h"
#include "voc.h"
#include "voxdrsys.h"
#include "_voxel.h"

#include <math.h>
#include "ramp.hh"

// SYNTHETIC: GAMEMD 0x007491A0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x007491D0 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x007491F0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x00749210 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x00749230 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x00749250 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x00749270 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x007492B0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x007492E0 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00749310 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x00749340 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x00749350 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x00749370 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x00749390 SYMBOL
// _$E41

// FUNCTION: GAMEMD 0x007493B0
VoxelAnimClass::VoxelAnimClass(VoxelAnimTypeClass const * type, Coord const & coord, HouseClass * house) :
	BASECLASS(),
	Class((VoxelAnimTypeClass *)type),
	Unused1(-1),
	AttachedParticleSys(NULL),
	House(house),
	IsToDie(false),
	IsInvisible(false),
	ECCounter(0)
{
	Create_ID();
	StartSoundAudioController.Init();
	StopSoundAudioController.Init();
	ECCounter = Class->Duration;
	VoxelAnims.Add(this);

	Vector3 velocity;
	if (!Class->IsMeteor) {
		Unlimbo(coord);
		Coord center = Center_Coord() + Coord(0, 0, 10);
		int r1 = Scen->RandomNumber;
		int r2 = Scen->RandomNumber;
		int r3 = Scen->RandomNumber;
		int r4 = Scen->RandomNumber;
		float y = (abs(r3) % int(Class->MaxXYVel + Class->MaxXYVel)) - Class->MaxXYVel;

		velocity.Set((float)((abs(r4) % int(Class->MaxXYVel + Class->MaxXYVel)) - Class->MaxXYVel),
						 y, (float)((abs(r2) % int(Class->MaxZVel - Class->MinZVel + 1.0)) + Class->MinZVel));
		BounceClass::Init(center, Class->Elasticity, 1.4f, 0.0, velocity, (abs(r1) % int(Class->MaxAngularVelocity - Class->MinAngularVelocity + 1.0)) + Class->MinAngularVelocity);

	} else {
		velocity.Set((abs(Scen->RandomNumber) % int(Class->MaxXYVel + Class->MaxXYVel)) - Class->MaxXYVel,
						 (float)((abs(Scen->RandomNumber) % int(Class->MaxXYVel + Class->MaxXYVel)) - Class->MaxXYVel), Class->MinZVel);

		if (velocity.X < -velocity.Y) {
			velocity.X = -velocity.X;
			velocity.Y = -velocity.Y;
		}

		ECCounter -= abs(Scen->RandomNumber % 20);
		Unlimbo(Coord(coord.X - ECCounter * velocity.X, coord.Y - ECCounter * velocity.Y, coord.Z - ECCounter * velocity.Z));
		int rnd = Scen->RandomNumber;
		BounceClass::Init(Center_Coord(), Class->Elasticity, 1.4f, 0.0, velocity, (abs(rnd) % int(Class->MaxAngularVelocity - Class->MinAngularVelocity + 1.0)) + Class->MinAngularVelocity);
	}

	if (Class->StartSound != VOC_NONE) {
		VocClass::PlayAt(Class->StartSound, coord, &StartSoundAudioController);
	} else {
		StartSoundAudioController.EndLooping();
	}
	StopSoundAudioController.End();

	if (Class->AttachedSystem) {
		AttachedParticleSys = new ParticleSystemClass(Class->AttachedSystem, coord, &Map[coord], this);
	}
}

// FUNCTION: GAMEMD 0x007498D0
VoxelAnimClass::VoxelAnimClass(void) :
	BASECLASS(),
	Class(NULL),
	Unused1(-1),
	AttachedParticleSys(NULL),
	House(NULL),
	IsToDie(false),
	IsInvisible(false),
	ECCounter(0)
{
	Create_ID();
	StartSoundAudioController.Init();
	StopSoundAudioController.Init();
	VoxelAnims.Add(this);
}

// FUNCTION: GAMEMD 0x007499F0
VoxelAnimClass::~VoxelAnimClass(void)
{
	Detach_This_From_All(this);
	VoxelAnims.Delete(this);
	if (AttachedParticleSys != NULL) {
		AttachedParticleSys->Delete_Me();
		AttachedParticleSys = NULL;
	}
	if (GameActive) {
		Limbo();
	}
	StartSoundAudioController.EndLooping();
	StopSoundAudioController.EndLooping();
	StartSoundAudioController.ReleaseSound();
	StopSoundAudioController.ReleaseSound();
	AbstractTypePtrTracker.Delete(this);
	Class = NULL;
}

// FUNCTION: GAMEMD 0x00749B20
bool VoxelAnimClass::Render(Rect &cliprect, bool forced, bool extras_only) const
{
	if (Map[Center_Coord()].IsVisible) {
		IsToDisplay = true;
	}
	return(BASECLASS::Render(cliprect, forced, false));
}

// FUNCTION: GAMEMD 0x00749B70
void VoxelAnimClass::Draw_It(Point2D const & xpoint, Rect const & cliprect) const
{
	int x, y;
	Coord pos;
	int z;
	Point2D pixel;
	Rect fromrect;
	Matrix3D matrix;

	if (Scen->Special.IsFogOfWar && Map.Is_Fogged(Coord(Position))) {
		return;
	}

	Point2D point = xpoint;
	pos = Position;
	pos.Z = Map.Get_Height_GL(pos);

	if (Map[pos].IsUnderBridge && Coord(Position).Z >= pos.Z + BRIDGE_LEPTON_HEIGHT) {
		z = pos.Z + BRIDGE_LEPTON_HEIGHT;
		Coord coord = pos + Coord(0, 0, BRIDGE_LEPTON_HEIGHT + 1);
		TacticalMap->Coord_To_Pixel(coord, pixel);
	} else {
		z = pos.Z;
		TacticalMap->Coord_To_Pixel(pos, pixel);
	}

	if (IsInvisible) {
		return;
	}
	VoxelLibrary * voxlib = Class->Voxel.VoxLib;
	if (voxlib == NULL) {
		return;
	}

	matrix = BounceClass::Get_Matrix();
	VoxelDrawSystem::Reset();
	VoxelDrawSystem::Prep_For_Shadow(voxlib, Class->VoxelIndex, 0, VoxelCameraMatrix, matrix, VoxelShadowLightVector);

	VoxelDrawSystem::Render(fromrect, x, y);

	{
		Point2D drawpoint;
		drawpoint.X = pixel.X + x;
		drawpoint.Y = y + pixel.Y;

		Blit_Block(*LogicalSurface, *VoxelDrawer, *VoxelDrawSystem::Get_Surface(), fromrect, drawpoint, cliprect, 0, VoxelDrawer->Blitter_From_Flags(ShapeFlags_Type(SHAPE_DARKEN|SHAPE_ZGRAD)), -4 - TacticalMap->Z_Lepton_To_Pixel(z));
	}

	matrix = BounceClass::Get_Matrix();
	VoxelDrawSystem::Precalculate_Light(voxlib, 0, 0, matrix, VoxelLightSource);
	VoxelDrawSystem::Reset();
	VoxelDrawSystem::Prep_For_Object(voxlib, Class->VoxelIndex, 0, VoxelCameraMatrix * matrix);

	VoxelDrawSystem::Render(fromrect, x, y);

	ShapeFlags_Type flags = ShapeFlags_Type(SHAPE_ALPHA|SHAPE_ZGRAD);
	if (Class->IsTranslucent) {
		flags = ShapeFlags_Type(SHAPE_TRANSLUCENT50|SHAPE_ALPHA|SHAPE_ZGRAD);
	}

	int brightness = Map[Coord(Position)].Brightness;

	ConvertClass * drawer;
	if (House != NULL) {
		drawer = ColorSchemes[House->Scheme]->Converter;
	} else if (Class->IsTiberium) {
		drawer = TiberiumDrawer;
	} else {
		drawer = VoxelDrawer;
		brightness = NORMAL_LIGHT;
	}

	{
		Point2D drawpoint;
		drawpoint.X = point.X + x;
		drawpoint.Y = y + point.Y;

		Blit_Block(*LogicalSurface, *drawer, *VoxelDrawSystem::Get_Surface(), fromrect, drawpoint, cliprect, 0, drawer->Blitter_From_Flags(flags), -2 - TacticalMap->Z_Lepton_To_Pixel(Height), ZGRAD_GROUND, brightness);
	}
}

// FUNCTION: GAMEMD 0x00749F00
void VoxelAnimClass::Init_Clear(void)
{
	while (VoxelAnims.Count()) {
		delete VoxelAnims[0];
	}
}

AudioEvent * __fastcall Voc_Update_At(Coord const & coord, AudioController * controller);

// FUNCTION: GAMEMD 0x00749F30
void VoxelAnimClass::AI(void)
{
	if (Class->StartSound != VOC_NONE) {
		Voc_Update_At(Center_Coord(), &StartSoundAudioController);
	}
	if (IsToDie) {
		Delete_Me();
		return;
	}
	if (ECCounter != 0) {
		ECCounter--;
	}
	if (ECCounter <= 0) {
		bool water = Map[Coord(Position)].Land_Type() == LAND_WATER;
		bool bridge = Coord(Position).Z >= Map.Get_Height_GL(Coord(Position)) + BRIDGE_LEPTON_HEIGHT;
		if (water && !bridge) {
			if (Class->IsMeteor) {
				new AnimClass(Rule->SplashList[Rule->SplashList.Count() - 1], Coord(Position) + Coord(0, 0, 5), 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), 0);
			} else {
				new AnimClass(Rule->Wake, Coord(Position), 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), 0);
				new AnimClass(Rule->SplashList[0], Coord(Position) + Coord(0, 0, 10), 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), 0);
			}
		} else if (Class->ExpireAnim != NULL) {
			new AnimClass(Class->ExpireAnim,
				Coord(MyCoord.X, MyCoord.Y, MyCoord.Z),
				0, 1, ShapeFlags_Type(SHAPE_ZGRAD|SHAPE_WIN_REL|SHAPE_CENTER), -30);
			Explosion_Damage(Get_Bounce_Coord(), Class->Damage, 0, Class->Warhead, 1);
			Combat_Lighting(Get_Bounce_Coord(), Class->Damage, Class->Warhead, false, 0);
		}
		if (!water || bridge) {
			Rect dirty(0, 0, 0, 0);
			if (Class->IsMeteor) {
				Coord center = Get_Bounce_Coord();
				if (Class->Spawns != NULL && Class->SpawnCount > 0) {
					int count = Random_Pick(0, Class->SpawnCount) + Random_Pick(0, Class->SpawnCount);
					for (int index = 0; index < count; index++) {
						new VoxelAnimClass(Class->Spawns, center, NULL);
					}
				}
				if (Class->IsTiberium && !bridge) {
					for (int facing = FACING_FIRST; facing < FACING_COUNT; facing++) {
						CellClass &cell = Map[Adjacent_Cell(Cell(center), (FacingType)facing)];
						if (cell.Can_Tiberium_Germinate(NULL)) {
							TiberiumClass *tiberium = Tiberiums[Which_Tiberium_Type(OVERLAY_TIBERIUM2_01)];
							if (cell.Ramp != RAMP_NONE) {
								new OverlayClass(OverlayTypes[tiberium->Overlay->HeapID + cell.Ramp * 2 + tiberium->Variety + Random_Pick(0, 1) - 2], Cell(cell.CellID), HOUSE_NONE);
							} else {
								new OverlayClass(OverlayTypes[tiberium->Overlay->HeapID + Random_Pick(0, 11)], Cell(cell.CellID), HOUSE_NONE);
							}
							tiberium->Queue_Growth(cell.CellID);
							cell.OverlayData = 0;
							Rect rect = cell.Overlay_Render_Rect();
							rect.Y -= TacticalRect.Y;
							dirty = Union(dirty, rect);
							Map.Radar_Background(cell.CellID);
						}
					}
					TacticalMap->Register_Dirty_Area(dirty, false);
				}
			} else if (Class->IsTiberium && !bridge) {
				CellClass &cell = Map[Get_Bounce_Coord()];
				if (cell.Can_Tiberium_Germinate(NULL)) {
					TiberiumClass *tiberium = Tiberiums[Which_Tiberium_Type(OVERLAY_TIBERIUM2_01)];
					if (cell.Ramp != RAMP_NONE) {
						new OverlayClass(OverlayTypes[tiberium->Overlay->HeapID + cell.Ramp * 2 + tiberium->Variety + Random_Pick(0, 1) - 2], Cell(cell.CellID), HOUSE_NONE);
					} else {
						new OverlayClass(OverlayTypes[tiberium->Overlay->HeapID + Random_Pick(0, 11)], Cell(cell.CellID), HOUSE_NONE);
					}
					tiberium->Queue_Growth(cell.CellID);
					cell.OverlayData = 0;
					dirty = cell.Overlay_Render_Rect();
					Map.Radar_Background(cell.CellID);
				}
			}
		}
		Delete_Me();
		return;
	}
	if (Class->TrailerAnim != NULL && Frame % 2 == 0) {
		new AnimClass(Class->TrailerAnim,
			Coord(MyCoord.X, MyCoord.Y, (MyCoord.Z * CELL_LEPTON_DIAG / (ISO_TILE_PIXEL_W * 0.8660254037844) + 0.5)),
			1, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), 0);
	}
	int result = BounceClass::AI();
	if (Class->IsMeteor) {
		Velocity.Z += Gravity;
	}
	switch (result) {
		case BOUNCE_IMPACT:
			if (Map[Coord(Position)].Land_Type() == LAND_WATER) {
				ECCounter = 0;
			} else {
				if (Class->BounceAnim != NULL) {
					new AnimClass(Class->BounceAnim, Coord(Position), 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), 0);
				}
				for (ObjectClass *object = Map[Get_Bounce_Coord()].Cell_Occupier(); object; object = object->Next) {
					Coord delta = Get_Bounce_Coord() - Coord(object->Position);
					int distance = abs(delta.Y) + abs(delta.X);
					if (distance <= Class->DamageRadius) {
						object->Take_Damage(Class->Damage, Tactical::Z_Lepton_To_Pixel(distance), Class->Warhead, NULL, false, false);
					}
				}
			}
			break;
		case BOUNCE_SETTLED:
			ECCounter = 0;
			break;
	}
	Set_Coord(Get_Bounce_Coord());
}

// FUNCTION: GAMEMD 0x0074A960
LayerType VoxelAnimClass::In_Which_Layer(void) const
{
	return(LAYER_AIR);
}

// FUNCTION: GAMEMD 0x0074A970
HRESULT STDMETHODCALLTYPE VoxelAnimClass::Load(IStream * stream)
{
	HRESULT result = BASECLASS::Load(stream);
	if (SUCCEEDED(result)) {
		new (this) VoxelAnimClass(NoInitClass());
		StartSoundAudioController.Init();
		StopSoundAudioController.Init();

		Swizzle_Pointer(&Class);
		Swizzle_Pointer(&AttachedParticleSys);
		Swizzle_Pointer(&House);
	}
	return(result);
}

// FUNCTION: GAMEMD 0x0074AA10
HRESULT STDMETHODCALLTYPE VoxelAnimClass::Save(IStream * stream, BOOL cleardirty)
{
	return(BASECLASS::Save(stream, cleardirty));
}

// FUNCTION: GAMEMD 0x0074AA30
void VoxelAnimClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(Unused1);
	crc(Class->Fetch_ID());
	if (AttachedParticleSys != NULL) {
		crc(AttachedParticleSys->Fetch_ID());
	}
	crc(House->Fetch_ID());
	crc(IsToDie);
	crc(IsInvisible);
	crc(ECCounter);
}

// FUNCTION: GAMEMD 0x0074AAD0
HRESULT STDMETHODCALLTYPE VoxelAnimClass::GetClassID(CLSID * retval)
{
	if (retval == NULL) return(E_POINTER);
	*retval = CLSID_VoxelAnimClass;
	return(S_OK);
}

// FUNCTION: GAMEMD 0x0074AB10
int VoxelAnimClass::Fetch_Object_Size(void) const
{
	return(sizeof(*this));
}

// FUNCTION: GAMEMD 0x0074AB20
RTTIType VoxelAnimClass::Fetch_RTTI(void) const
{
	return(RTTI_VOXELANIM);
}

// FUNCTION: GAMEMD 0x0074AB30
ObjectTypeClass const * VoxelAnimClass::Class_Of(void) const
{
	return(Class);
}

// FUNCTION: GAMEMD 0x0074AB40
Cell const * VoxelAnimClass::Occupy_List(bool placement) const
{
	return(NULL);
}

// SYNTHETIC: GAMEMD 0x0074AB50
// ??_GVoxelAnimClass@@UAEPAXI@Z
