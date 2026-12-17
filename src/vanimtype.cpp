// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#define INCLUDE_COM
#include "always.h"
#include "geometry.h"
#include "rect.h"
#include "vanimtype.h"
#include "animtype.h"
#include "ccfile.h"
#include "ccini.h"
#include "findmake.h"
#include "globals.h"
#include "psystype.h"
#include "stimer.h"
#include "sun.h"
#include "swizzle.h"
#include "techtype.h"
#include "tracker.h"
#include "vector.h"
#include "warhead.h"

// SYNTHETIC: GAMEMD 0x0074AB70 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x0074ABA0 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x0074ABC0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x0074ABE0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x0074AC00 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x0074AC20 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x0074AC40 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x0074AC80 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x0074ACB0 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x0074ACE0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x0074AD10 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x0074AD20 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x0074AD40 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x0074AD60 SYMBOL
// _$E41

// FUNCTION: GAMEMD 0x0074AD80
VoxelAnimTypeClass::VoxelAnimTypeClass(char const * ininame) :
	BASECLASS(ininame),
	IsNormalized(false),
	IsTranslucent(false),
	IsSharesSourceData(false),
	VoxelIndex(0),
	Duration(2 * TICKS_PER_SECOND),
	Elasticity(0.8f),
	MinAngularVelocity(0),
	MaxAngularVelocity(10.0 * (3.1415 / 180.0)),
	MinZVel(3.5),
	MaxZVel(5),
	MaxXYVel(15),
	IsMeteor(false),
	Spawns(NULL),
	SpawnCount(0),
	StartSound(VOC_NONE),
	StopSound(VOC_NONE),
	BounceAnim(NULL),
	ExpireAnim(NULL),
	TrailerAnim(NULL),
	Damage(0),
	DamageRadius(0),
	Warhead(NULL),
	AttachedSystem(NULL),
	IsTiberium(false)
{
	Create_ID();
	IsLegalTarget = false;
	IsSentient = true;
	IsStealthy = true;
	IsSelectable = true;
	IsInsignificant = true;
	IsImmune = true;
	IsFootprint = false;
	AbstractTypeClassTracker.Add(this);
	VoxelAnimTypes.Add(this);
}

// FUNCTION: GAMEMD 0x0074AF70
// FUNCTION: GAMEMD 0x0074BA30
VoxelAnimTypeClass::~VoxelAnimTypeClass(void)
{
	Detach_This_From_All(this);
	AbstractTypeClassTracker.Delete(this);
	VoxelAnimTypes.Delete(this);
	if (IsSharesSourceData) {
		Voxel.VoxLib = NULL;
		Voxel.MotLib = NULL;
	}
}

// FUNCTION: GAMEMD 0x0074B050
bool VoxelAnimTypeClass::Read_INI(CCINIClass & ini)
{
	ini.Reset();
	if (BASECLASS::Read_INI(ini)) {
		IsNormalized = ini.Get_Bool(IniName, "Normalized", IsNormalized);
		IsTranslucent = ini.Get_Bool(IniName, "Translucent", IsTranslucent);
		IsTiberium = ini.Get_Bool(IniName, "IsTiberium", IsTiberium);
		IsMeteor = ini.Get_Bool(IniName, "IsMeteor", IsMeteor);
		Elasticity = ini.Get_Float(IniName, "Elasticity", Elasticity);

		double min_angular_vel = ini.Get_Float(IniName, "MinAngularVelocity", -1.0);
		if (min_angular_vel != 0.0) {
			MinAngularVelocity = min_angular_vel * (3.1415 / 180.0);
		}

		double max_angular_vel = ini.Get_Float(IniName, "MaxAngularVelocity", -1.0);
		if (max_angular_vel != 0.0) {
			MaxAngularVelocity = max_angular_vel * (3.1415 / 180.0);
		}

		Duration = ini.Get_Int(IniName, "Duration", Duration);
		MinZVel = ini.Get_Float(IniName, "MinZVel", MinZVel);
		MaxZVel = ini.Get_Float(IniName, "MaxZVel", MaxZVel);
		MaxXYVel = ini.Get_Float(IniName, "MaxXYVel", MaxXYVel);

		Spawns = TGet_Class(ini, IniName, "Spawns", Spawns);
		SpawnCount = ini.Get_Int(IniName, "SpawnCount", SpawnCount);

		bool share_body_data = ini.Get_Bool(IniName, "ShareBodyData", false);
		bool share_turret_data = ini.Get_Bool(IniName, "ShareTurretData", false);
		bool share_barrel_data = ini.Get_Bool(IniName, "ShareBarrelData", false);

		VoxelIndex = ini.Get_Int(IniName, "VoxelIndex", VoxelIndex);

		StartSound = ini.Get_VocType(IniName, "StartSound", StartSound);
		StopSound = ini.Get_VocType(IniName, "StopSound", StopSound);

		BounceAnim = TGet_Class(ini, IniName, "BounceAnim", BounceAnim);
		ExpireAnim = TGet_Class(ini, IniName, "ExpireAnim", ExpireAnim);
		TrailerAnim = TGet_Class(ini, IniName, "TrailerAnim", TrailerAnim);

		Damage = ini.Get_Int(IniName, "Damage", Damage);
		DamageRadius = ini.Get_Int(IniName, "DamageRadius", DamageRadius);

		Warhead = TGet_Class(ini, IniName, "Warhead", Warhead);
		AttachedSystem = TGet_Class(ini, IniName, "AttachedSystem", AttachedSystem);

		IsSharesSourceData = share_body_data || share_barrel_data || share_turret_data;

		if (IsSharesSourceData) {
			TechnoTypeClass const * source = ini.Get_TechnoType(IniName, "ShareSource");
			if (source) {
				if (share_body_data) {
					Voxel = source->Voxel;
				} else if (share_turret_data) {
					Voxel = source->AuxVoxel;
				} else if (share_barrel_data) {
					Voxel = source->AuxVoxel2;
				}
			} else {
				Voxel.VoxLib = NULL;
				Voxel.MotLib = NULL;
			}
		} else {
			char path[512];
			_makepath(path, NULL, NULL, GraphicName, ".VXL");
			CCFileClass file(path);
			if (Voxel.VoxLib) {
				delete Voxel.VoxLib;
			}
			Voxel.VoxLib = new VoxelLibrary(file, false);
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0074B620
char const * VoxelAnimTypeClass::Name_From(VoxelAnimType anim)
{
	if ((unsigned)anim > (unsigned)VoxelAnimTypes.Count()) return("");
	return(VoxelAnimTypes[anim]->IniName);
}

// FUNCTION: GAMEMD 0x0074B640
VoxelAnimType VoxelAnimTypeClass::From_Name(char const * name)
{
	if (name != NULL) {
		for (int index = VANIM_FIRST; index < VoxelAnimTypes.Count(); index++) {
			if (stricmp(VoxelAnimTypes[index]->IniName, name) == 0) {
				return(VoxelAnimType(index));
			}
		}
	}
	return(VANIM_NONE);
}

// FUNCTION: GAMEMD 0x0074B690
void VoxelAnimTypeClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(IsNormalized);
	crc(IsTranslucent);
	crc(IsSharesSourceData);
	crc(VoxelIndex);
	crc(Duration);
	crc(Elasticity);
	crc(MinAngularVelocity);
	crc(MaxAngularVelocity);
	crc(MinZVel);
	crc(MaxZVel);
	crc(MaxXYVel);
	crc(IsMeteor);
	crc(SpawnCount);
	crc(StartSound);
	crc(StopSound);
	crc(Damage);
	crc(DamageRadius);
	crc(IsTiberium);
}

// FUNCTION: GAMEMD 0x0074B7D0
HRESULT STDMETHODCALLTYPE VoxelAnimTypeClass::GetClassID(CLSID * retval)
{
	if (retval == NULL) return(E_POINTER);
	*retval = CLSID_VoxelAnimTypeClass;
	return(S_OK);
}

// FUNCTION: GAMEMD 0x0074B810
HRESULT STDMETHODCALLTYPE VoxelAnimTypeClass::Load(IStream *stream)
{
	HRESULT result = BASECLASS::Load(stream);
	if (SUCCEEDED(result)) {
		new (this) VoxelAnimTypeClass(NoInitClass());

		Swizzle_Pointer(&Warhead);
		Swizzle_Pointer(&BounceAnim);
		Swizzle_Pointer(&ExpireAnim);
		Swizzle_Pointer(&TrailerAnim);
		Swizzle_Pointer(&Spawns);
		Swizzle_Pointer(&AttachedSystem);

		Fetch_Voxel_Image();

		result = S_OK;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x0074B8D0
HRESULT STDMETHODCALLTYPE VoxelAnimTypeClass::Save(IStream *stream, int cleardirty)
{
	HRESULT result = BASECLASS::Save(stream, cleardirty);
	if (SUCCEEDED(result)) {
		result = S_OK;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x0074B8F0
void VoxelAnimTypeClass::Detach(AbstractClass const * target, bool all)
{
	if (Warhead == target) {
		Warhead = NULL;
	}
	if (BounceAnim == target) {
		BounceAnim = NULL;
	}
	if (ExpireAnim == target) {
		ExpireAnim = NULL;
	}
	if (TrailerAnim == target) {
		TrailerAnim = NULL;
	}
	if (Spawns == target) {
		Spawns = NULL;
	}
	if (AttachedSystem == target) {
		AttachedSystem = NULL;
	}
}

// FUNCTION: GAMEMD 0x0074B960
VoxelAnimTypeClass * VoxelAnimTypeClass::Find_Or_Make(char const * name)
{
	return(TFind_Or_Make<VoxelAnimTypeClass>(name, VoxelAnimTypes));
}

// FUNCTION: GAMEMD 0x0074B9F0
// VoxelAnimTypeClass::Fetch_RTTI

// FUNCTION: GAMEMD 0x0074BA00
// VoxelAnimTypeClass::Fetch_Object_Size

// FUNCTION: GAMEMD 0x0074BA10
// VoxelAnimTypeClass::Create_And_Place

// FUNCTION: GAMEMD 0x0074BA20
// VoxelAnimTypeClass::Create_One_Of

// TEMPLATE: GAMEMD 0x0074BB20
// ?TFind_Or_Make@@YIPAVVoxelAnimTypeClass@@PBDABV?$DynamicVectorClass@PAVVoxelAnimTypeClass@@@@@Z
