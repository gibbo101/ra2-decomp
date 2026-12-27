// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
class PlanningTokenClass;
class TechnoClass;
PlanningTokenClass * __fastcall Planning_New_Token(TechnoClass * techno);
#include "ftimer.h"
#include "vectornorm.h"
#include "dialog.h"
#include "geometry.h"
#include "techno.h"
#include "_bench.h"
#include "_convert.h"
#include "_keyboar.h"
#include "_map.h"
#include "_rtti.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "aircraft.h"
#include "airctype.h"
#include "airstrike.h"
#include "anim.h"
#include "bench.h"
#include "blit.h"
#include "bomblist.h"
#include "bound.h"
#include "bsurface.h"
#include "building.h"
#include "capmgr.h"
#include "builtype.h"
#include "bullet.h"
#include "bomb.h"
#include "bullettype.h"
#include "ccrand.h"
#include "cell.h"
#include "combat.h"
#include "data.h"
#include "dbgprint.h"
#include "dialog.h"
#include "draw.h"
#include "dsurface.h"
#include "_rect.h"
#include "ebolt.h"
#include "event.h"
#include "fog.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "infatype.h"
#include "inline.h"
#include "ipiggy.h"
#include "ion.h"
#include "isotile.h"
#include "isotype.h"
#include "language\language.h"
#include "laser.h"
#include "_logic.h"
#include "logic.h"
#include "lightcon.h"
#include "mono.h"
#include "overtype.h"
#include "notify.h"
#include "parasite.h"
#include "partsys.h"
#include "planning.h"
#include "psystype.h"
#include "queue.h"
#include "radbeam.h"
#include "revent.h"
#include "rules.h"
#include "scheme.h"
#include "session.h"
#include "shapeset.h"
#include "slavemgr.h"
#include "spawnmgr.h"
#include "stimer.h"
#include "sun.h"
#include "swizzle.h"
#include "tactical.h"
#include "tag.h"
#include "team.h"
#include "techtype.h"
#include "temporal.h"
#include "tracker.h"
#include "unit.h"
#include "unittype.h"
#include "vanim.h"
#include "vein.h"
#include "voc.h"
#include "vox.h"
#include "voxdrsys.h"
#include "stbuffer.h"
#include "cast.h"
#undef LoadString
#include "stringtable.h"
#include "_voxel.h"
#include "voxlib.h"
#include "warhead.h"
#include "wave.h"
#include "weapon.h"
#include "bench.hh"
#include "tube.hh"
#include "trajhelp.h"
#include "ra2enums.h"
#include "vhpscan.hh"
#include "audattr.h"
#include "ra2threat.hh"
#include "absflags.hh"
#include "teleport.hh"
#include "radbeam.hh"

enum LandTargetingType {
	LAND_TARGETING_OK,
	LAND_TARGETING_NOT_OK,
	LAND_TARGETING_SECONDARY
};

enum NavalTargetingType {
	NAVAL_TARGETING_UNDERWATER_NEVER,
	NAVAL_TARGETING_UNDERWATER_SECONDARY,
	NAVAL_TARGETING_UNDERWATER_ONLY,
	NAVAL_TARGETING_ORGANIC_SECONDARY,
	NAVAL_TARGETING_SEAL_SPECIAL,
	NAVAL_TARGETING_ALL,
	NAVAL_TARGETING_NONE,
	NAVAL_TARGETING_PRIMARY
};

#include "recoil.hh"

bool TechnoClass::ActionLines = true;

// SYNTHETIC: GAMEMD 0x006F28A0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x006F28D0 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x006F28F0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x006F2910 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x006F2930 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x006F2950 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x006F2970 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x006F29B0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x006F29E0 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x006F2A10 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x006F2A40 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x006F2A50 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x006F2A70 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x006F2A90 SYMBOL
// _$E41
// SYNTHETIC: GAMEMD 0x006F2AB0 SYMBOL
// _$E274
// SYNTHETIC: GAMEMD 0x006F2AD0 SYMBOL
// _$E271
CDTimerClass<FrameTimerClass> TechnoClass::ActionLineTimer;

// FUNCTION: GAMEMD 0x006F2AF0
// FUNCTION: GAMEMD 0x006F2B20
CDTimerClass<SystemTimerClass> TechnoClass::TalkBubbleTimer;

// FUNCTION: GAMEMD 0x006F2B40
TechnoClass::TechnoClass(HouseClass * house) :
	BASECLASS(),
	FlasherClass(),
	StageClass(),
	Cargo(),
	Transporter(NULL),
	LastFireBulletFrame(-100),
	CurrentTurretNumber(-1),
	LastTurretNumber(-1),
	BehindAnim(NULL),
	DeployAnim(NULL),
	InAir(false),
	CurrentWeaponNumber(0),
	CurrentRanking(-1),
	CurrentGattlingStage(0),
	GattlingValue(0),
	TurretAnimFrame(0),
	Veterancy(),
	ArmorBias(1),
	FirepowerBias(1),
	IdleTimer(0),
	RadarFlashTimer(0),
	TargetingTimer(45),
	IronCurtainTimer(0),
	IronTintTimer(0),
	IronTintStage(10),
	AirstrikeTimer(0),
	AirstrikeTintTimer(0),
	ForceShielded(0),
	Deactivated(false),
	DrainTarget(NULL),
	DrainingMe(NULL),
	DrainAnim(NULL),
	Disguised(false),
	DisguiseCreationFrame(0),
	InfantryBlinkTimer(0),
	DisguiseBlinkTimer(0),
	UnlimboingInfantry(false),
	ReloadTimer(0),
	RadarPos(0, 0),
	SpiedBy(0),
	Group(-1),
	ArchivedTarget(NULL),
	House(house),
	Cloak(UNCLOAKED),
	CloakingDevice(),
	CloakDelay(0),
	PredatorOffset(0),
	IsSightRevealed(false),
	LastSightCoords(COORD_NONE),
	LastSightRange(0),
	LastSightHeight(0),
	GapSuperCharged(false),
	GeneratingGap(false),
	GapRadius(0),
	BeingWarpedOut(false),
	WarpingOut(false),
	unknown_bool_272(false),
	TemporalImUsing(NULL),
	TemporalTargetingMe(NULL),
	IsImmobilized(false),
	TeleportState(TELEPORT_IDLE),
	ChronoLockRemaining(0),
	ChronoDestCoords(COORD_NONE),
	Airstrike(NULL),
	Berzerk(false),
	BerzerkDurationLeft(0),
	SprayOffsetIndex(0),
	Uncrushable(false),
	DirectRockerLinkedUnit(NULL),
	LocomotorTarget(NULL),
	LocomotorSource(NULL),
	TarCom(NULL),
	SuspendedTarCom(NULL),
	CaptureManager(NULL),
	MindControlledBy(NULL),
	MindControlledByAUnit(false),
	MindControlRingAnim(NULL),
	MindControlledByHouse(NULL),
	SpawnManager(NULL),
	SpawnOwner(NULL),
	SlaveManager(NULL),
	SlaveOwner(NULL),
	OriginallyOwnedByHouse(NULL),
	BunkerLinkedItem(NULL),
	PitchAngle(0),
	Arm(0),
	ChargeTurretDelay(0),
	Ammo(-1),
	PurchasePrice(0),
	Wave(NULL),
	AngleRotatedSideways(0),
	AngleRotatedForwards(0),
	RockingSidewaysPerFrame(0),
	RockingForwardsPerFrame(0),
	EnteredByInfType(INFANTRY_NONE),
	Storage(),
	Door(),
	BarrelPitch(3),
	PrimaryFacing(),
	SecondaryFacing(),
	BurstIndex(0),
	TargetingLaserTimer(0),
	SinkingYOffset(0),
	CountedAsOwned(false),
	IsSinking(false),
	WasSinkingAlready(false),
	IsNeedingRescue(false),
	IsUseless(false),
	IsTickedOff(false),
	IsCloakable(false),
	IsLeader(false),
	IsALoaner(false),
	IsInPlayfield(false),
	TurretRecoil(),
	BarrelRecoil(),
	IsTethered(false),
	IsAlternativeTether(false),
	IsOwnedByPlayer(false),
	IsDiscoveredByPlayer(false),
	IsDiscoveredByComputer(false),
	IsALemon(false),
	UnusedCooldown(0),
	Unused1(false),
	SightIncrease(0),
	IsTeamRecruitable(true),
	IsAutocreateRecruitable(true),
	IsRadarTracked(false),
	IsInTransport(false),
	IsRocking(false),
	WasCrashingAlready(false),
	IsBeingManipulated(false),
	BeingManipulatedBy(NULL),
	ChronoWarpedByHouse(NULL),
	IsOnPatrol(false),
	IsMouseHovering(false),
	ShouldBeReselectOnUnlimbo(false),
	OldTeam(NULL),
	CountedAsOwnedSpecial(false),
	Absorbed(false),
	IsOnWaypointPatrol(false),
	RadialFireSegment(0),
	CurrentTargetThreatValues(0, NULL),
	CurrentTargets(0, NULL),
	AttackedTargets(0, NULL),
	IsTurretRotateSoundPlaying(1),
	TurretIsRotating(0),
	IsGattlingSoundPlaying(false),
	unknown_4BC(0),
	IsUnusedGattlingSoundPlaying(false),
	unknown_4D8(0),
	SkipDeployVoice(false),
	LastTargetScanFrame(::Frame),
	QueueUpToEnter(NULL),
	StunDuration(0),
	FiringRadBeam(NULL),
	PlanningToken(NULL),
	Disguise(NULL),
	DisguisedAsHouse(NULL)
{
	TurretRotateSoundController.Init();
	GattlingSoundController.Init();
	UnusedGattlingSoundController.Init();
	QueuedVoiceSoundController.Init();
	QueuedVoiceIndex = -1;
	PlayingVoiceIndex = -1;
	Technos.Add(this);
	HousePtrTracker.Add(this);
	AbstractFlags |= ABSTRACT_TECHNO;
	InitialOwner = house;
	for (int i = 0; i < ARRAY_SIZE(ParticleSystems); i++) {
		ParticleSystems[i] = NULL;
	}
	SoundRandomSeed = Scen->RandomNumber();
}

// FUNCTION: GAMEMD 0x006F3270
TechnoTypeClass const * TechnoClass::Techno_Type_Class(void) const
{
	return((TechnoTypeClass const *)Class_Of());
}

// FUNCTION: GAMEMD 0x006F3280
bool TechnoClass::Can_Scatter(void) const
{
	if (Mission != MISSION_SLEEP && Mission != MISSION_STICKY && Mission != MISSION_UNLOAD && !TClass->IsTrain) {
		return(true);
	}

	return(false);
}

// FUNCTION: GAMEMD 0x006F32D0
bool TechnoClass::Is_Players_Army(void) const
{
	if (Strength <= 0) {
		return(false);
	}
	if (IsInLimbo || !IsInPlayfield) {
		return(false);
	}
	if (RTTI == RTTI_BUILDING) {
		return(false);
	}
	if (!IsDiscoveredByPlayer) {
		return(false);
	}
	if (!TClass->IsSelectable) {
		return(false);
	}
	if (!House->Is_Player_Control()) {
		return(false);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006F3330
int TechnoClass::What_Weapon_Should_I_Use(AbstractClass * target) const
{
	bool inwater;
	if (TClass->HasMultipleTurrets() && !TClass->IsGattling) {
		return(CurrentWeaponNumber == -1 ? 0 : CurrentWeaponNumber);
	}

	if (CanOccupyFire()) {
		return(0);
	}

	WeaponTypeClass const * secondary = SecondaryWeapon;
	if (secondary == NULL) {
		return(0);
	}
	WeaponTypeClass const * primary = PrimaryWeapon;
	if (primary == NULL) {
		return(0);
	}
	if (secondary->NeverUse) {
		return(0);
	}
	if (target == NULL) {
		return(0);
	}

	if (InOpenToppedTransport && TClass->OpenTransportWeapon != -1) {
		return(TClass->OpenTransportWeapon);
	}

	TechnoClass * techno = (target->AbstractFlags & ABSTRACT_TECHNO) ? (TechnoClass *)target : NULL;
	if (TClass->IsGattling) {
		int stage = CurrentGattlingStage;
		if (secondary->Bullet->IsAntiAircraft && techno != NULL && techno->In_Air()) {
			return(stage * 2 + 1);
		}
		return(stage * 2);
	}

	if (secondary->WarheadPtr->Airstrike) {
		if (target->RTTI == RTTI_BUILDING) {
			if (As_Building(target)->Class->CanC4) {
				if (!As_Building(target)->TClass->ResourceDestination) {
					goto success;
				}
				if (!As_Building(target)->TClass->ResourceGatherer) {
					return(1);
				}
			}
		}
		return(0);
	}

	if (primary->WarheadPtr->IsLocomotor && techno != NULL && techno->RTTI == RTTI_BUILDING) {
		return(1);
	}

	if (secondary->DrainWeapon && techno != NULL && techno->TClass->Drainable && DrainTarget == NULL && !House->Is_Ally(techno)) {
		return(1);
	}

	if (secondary->AreaFire && Mission == MISSION_UNLOAD) {
		return(1);
	}

	if (RTTI == RTTI_BUILDING && ((BuildingClass *)this)->IsOverpowered) {
		return(1);
	}

	if (target->RTTI == RTTI_BUILDING && House->Is_Ally(target) && secondary->WarheadPtr->ElectricAssault && ((BuildingClass *)target)->Class->Overpowerable) {
		return(1);
	}

	if (RTTI == RTTI_AIRCRAFT && ((AircraftClass *)this)->IsKamikaze) {
		return(1);
	}

	if (target->RTTI == RTTI_CELL) {
		CellClass * cell = (CellClass *)target;
		bool proceed = true;
		if (cell->Land_Type() == LAND_WATER || !cell->On_Ground()) {
			proceed = cell->IsUnderBridge && TClass->Naval;
		}
		if (proceed && !cell->In_Air() && TClass->LandTargeting == LAND_TARGETING_SECONDARY) {
			return(1);
		}
	}

	if (techno != NULL) {
		if (secondary->WarheadPtr->Modifier[techno->TClass->Armor] == 0.0) {
			return(0);
		}
		if (primary->WarheadPtr->Modifier[techno->TClass->Armor] == 0.0) {
			return(1);
		}
		inwater = techno->Get_Cell_Ptr()->Land_Type() == LAND_WATER || techno->Get_Cell_Ptr()->Land_Type() == LAND_BEACH;
		if (techno->In_Air()) {
			inwater = false;
		}
		if (!techno->IsOnBridge && inwater) {
			int result = SelectNavalTargeting(target);
			if (result == -1) {
				result = 0;
			}
			return(result);
		}
		if (!techno->In_Air() && TClass->LandTargeting == LAND_TARGETING_SECONDARY) {
			return(1);
		}
		if (secondary->Bullet->IsAntiAircraft) {
			if (techno->In_Air()) {
success:
				return(1);
			}
		}
		return(0);
	}
	return(0);
}

// FUNCTION: GAMEMD 0x006F3820
int TechnoClass::SelectNavalTargeting(AbstractClass * target) const
{
	if (target == NULL) goto none;
	if (!(target->AbstractFlags & 1)) {
none:
		return(-1);
	}
	TechnoClass * techno = (TechnoClass *)target;
	unsigned char underwater = techno->TClass->Underwater;
	bool organic = techno->TClass->Organic;
	bool hover = techno->TClass->Speed == SPEED_HOVER;
	bool unnatural = techno->TClass->Unnatural;

	switch (TClass->NavalTargeting) {
		case NAVAL_TARGETING_UNDERWATER_NEVER:
			if (underwater && techno->Cloak != UNCLOAKED) {
				return(-1);
			}
			break;

		case NAVAL_TARGETING_UNDERWATER_SECONDARY:
			return(underwater != 0);

		case NAVAL_TARGETING_UNDERWATER_ONLY:
			return(underwater ? 0 : -1);

		case NAVAL_TARGETING_ORGANIC_SECONDARY:
			if (organic || unnatural) {
				return(1);
			}
			break;

		case NAVAL_TARGETING_SEAL_SPECIAL:
			if (!hover && !organic) {
				return(1);
			}
			break;

		case NAVAL_TARGETING_NONE:
			return(-1);
		case NAVAL_TARGETING_PRIMARY:
			return(0);
	}
	return(0);
}

// FUNCTION: GAMEMD 0x006F3950
int TechnoClass::How_Many_Survivors(void) const
{
	if (TClass->IsCrew) {
		return(1);
	}
	return(0);
}

// FUNCTION: GAMEMD 0x006F3970
int TechnoClass::Combat_Damage(int which) const
{
	int value = 0;

	if (which == -1) {
		int divisor = 0;
		if (Has_Turret_Weapons() && !Techno_Type_Class()->IsGattling) {
			WeaponDataStruct const * wdata = Get_Class_Weapon_Data(CurrentWeaponNumber);
			if (wdata == NULL) {
				return(0);
			}
			WeaponTypeClass const * weapon = wdata->Weapon;
			if (weapon == NULL) {
				return(0);
			}
			value += weapon->Attack;
			value += weapon->AmbientDamage;
			divisor = 1;
		} else {
			if (PrimaryWeapon != NULL) {
				value += PrimaryWeapon->Attack;
				value += PrimaryWeapon->AmbientDamage;
				divisor = 1;
			}
			if (SecondaryWeapon != NULL) {
				value += SecondaryWeapon->Attack;
				value += SecondaryWeapon->AmbientDamage;
				divisor += 1;
			}
		}
		if (divisor > 0) {
			return(value / divisor);
		}
		return(0);
	} else {
		if (Get_Class_Weapon_Data(which)->Weapon != NULL) {
			value += Get_Class_Weapon_Data(which)->Weapon->Attack;
			value += Get_Class_Weapon_Data(which)->Weapon->AmbientDamage;
		}
		return(value);
	}
}

// FUNCTION: GAMEMD 0x006F3AD0
Coord TechnoClass::Fire_Coord(int which, Point3D base) const
{
	TechnoTypeClass const * tclass = TClass;
	int flhx = 0;
	int flhy = 0;
	int flhz = 0;

	if (which < 0) {
		which = -which;
		if (which <= ARRAY_SIZE(TClass->AlternativeFLH)) {
			TPoint3D<int> flh = TClass->AlternativeFLH[which - 1];
			flhx = flh.X;
			flhy = flh.Y;
			flhz = flh.Z;
		}
	} else {
		WeaponDataStruct const * weapon = Get_Class_Weapon_Data(which);
		flhx = weapon->FireFLH.X;
		flhy = weapon->FireFLH.Y;
		flhz = weapon->FireFLH.Z;
	}
	flhx += base.X;
	flhy += base.Y;
	flhz += base.Z;

	Matrix3D matrix;
	double angle;
	FootClass const * foot = static_cast<FootClass const *>(this);

	if (foot != NULL && (AbstractFlags & ABSTRACT_FOOT) && foot->Locomotion != NULL) {
		matrix = foot->Locomotion->Draw_Matrix(NULL);
		angle = Turret_Facing().As_Radian32() - PrimaryFacing.Current().As_Radian32();
	} else {
		matrix.Make_Identity();
		angle = Turret_Facing().As_Radian32();
	}

	matrix.Translate(tclass->TurretOffset, 0, 0);
	matrix.Rotate_Z(angle);
	matrix.Translate(flhx, flhy * (BurstIndex % 2 != 0 ? -1 : 1), flhz);

	Vector3 firevec = matrix * Vector3(0, 0, 0);
	Coord coord(firevec.X, -firevec.Y, firevec.Z);

	return(Render_Coord() + coord);
}

// FUNCTION: GAMEMD 0x006F3D60
Coord TechnoClass::Turret_Coord(int which) const
{
	TechnoTypeClass const * tclass = TClass;
	Matrix3D matrix;
	double angle;
	FootClass const * foot = static_cast<FootClass const *>(this);

	if (foot != NULL && (AbstractFlags & ABSTRACT_FOOT) && foot->Locomotion != NULL) {
		matrix = foot->Locomotion->Draw_Matrix(NULL);
		angle = Turret_Facing().As_Radian32() - PrimaryFacing.Current().As_Radian32();
	} else {
		matrix.Make_Identity();
		angle = Turret_Facing().As_Radian32();
	}

	matrix.Translate(tclass->TurretOffset, 0, 0);
	matrix.Rotate_Z(angle);

	Vector3 firevec = matrix * Vector3(0, 0, 0);
	Coord coord(firevec.X, -firevec.Y, firevec.Z);

	return(Render_Coord() + coord);
}

static inline void Set_Recoil(RecoilData & recoil, TurretControl const & control)
{
	recoil.Turret.Travel = control.Travel;
	recoil.Turret.CompressFrames = control.CompressFrames;
	recoil.Turret.RecoverFrames = control.RecoverFrames;
	recoil.Turret.HoldFrames = control.HoldFrames;
}

// FUNCTION: GAMEMD 0x006F3F40
void TechnoClass::Init(void)
{
	if (House != NULL) {
		if (PlayerPtr == House) {
			IsOwnedByPlayer = true;
		} else {
			IsOwnedByPlayer = false;
		}
	}

	if (TClass != NULL) {
		if (PlanningToken == NULL) {
			Planning_New_Token(this);
		}

		if (TClass->Spawns != NULL) {
			SpawnManager = new SpawnManagerClass(this, TClass->Spawns, TClass->SpawnsNumber, TClass->SpawnRegenRate, TClass->SpawnReloadRate);
		}

		if (TClass->Enslaves != NULL) {
			SlaveManager = new SlaveManagerClass(this, TClass->Enslaves, TClass->SlavesNumber, TClass->SlaveRegenRate, TClass->SlaveReloadRate);
		}

		if (Get_Class_Weapon_Data(0)->Weapon != NULL && Get_Class_Weapon_Data(0)->Weapon->WarheadPtr->MindControl) {
			CaptureManager = new CaptureManagerClass(this, Get_Class_Weapon_Data(0)->Weapon->Attack, Get_Class_Weapon_Data(0)->Weapon->InfiniteMindControl);
		}

		if (RTTI != RTTI_BUILDING && Get_Class_Weapon_Data(0)->Weapon != NULL && Get_Class_Weapon_Data(0)->Weapon->WarheadPtr->Parasite) {
			static_cast<FootClass *>(this)->ParasiteImUsing = new ParasiteClass(static_cast<FootClass *>(this));
		}

		if (Get_Class_Weapon_Data(0)->Weapon != NULL && Get_Class_Weapon_Data(0)->Weapon->WarheadPtr->Temporal) {
			TemporalImUsing = new TemporalClass(this);
			TemporalImUsing->WarpPerStep = Get_Class_Weapon_Data(0)->Weapon->Attack;
		}

		if (TClass->AirstrikeTeam > 0) {
			Airstrike = new AirstrikeClass(this);
		}

		if (TClass->CanDisguise && TClass->PermaDisguise) {
			Disguised = true;
			DisguisedAsHouse = House;
			if (House->ActLike == HOUSE_GOOD) {
				Disguise = (ObjectTypeClass *)Rule->AlliedDisguise;
			} else if (House->ActLike == HOUSE_BAD) {
				Disguise = (ObjectTypeClass *)Rule->SovietDisguise;
			} else {
				Disguise = (ObjectTypeClass *)Rule->ThirdDisguise;
			}
		}

		Set_Recoil(TurretRecoil, TClass->TurretAnimData);
		Set_Recoil(BarrelRecoil, TClass->BarrelAnimData);
		IsTurretRotateSoundPlaying = 1;
		TurretIsRotating = 0;
	}
}

// FUNCTION: GAMEMD 0x006F4300
TechnoClass::TechnoClass(NoInitClass const & x) :
	BASECLASS(x),
	FlasherClass(x),
	StageClass(x),
	Cargo(x),
	Veterancy(x),
	IdleTimer(x),
	RadarFlashTimer(x),
	TargetingTimer(x),
	IronCurtainTimer(x),
	IronTintTimer(x),
	InfantryBlinkTimer(x),
	DisguiseBlinkTimer(x),
	ReloadTimer(x),
	CloakDelay(x),
	Arm(x),
	Storage(x),
	Door(x),
	BarrelPitch(x),
	PrimaryFacing(x),
	SecondaryFacing(x),
	TargetingLaserTimer(x),
	CurrentTargetThreatValues(0, NULL),
	CurrentTargets(0, NULL),
	AttackedTargets(0, NULL)
{
	bool found = false;
	for (int i = 0; i < Technos.Count(); i++) {
		if (Technos[i] == this) {
			found = true;
			break;
		}
	}
	TurretRotateSoundController.Init();
	GattlingSoundController.Init();
	UnusedGattlingSoundController.Init();
	QueuedVoiceSoundController.Init();
	QueuedVoiceIndex = -1;
	PlayingVoiceIndex = -1;
	if (!found) {
		Technos.Add(this);
	}
}


// FUNCTION: GAMEMD 0x006F4500
TechnoClass::~TechnoClass(void)
{
	if (PlanningToken != NULL) {
		PlanningToken->Destroy();
		PlanningToken = NULL;
	}

	if (CaptureManager != NULL) {
		delete CaptureManager;
		CaptureManager = NULL;
	}

	if (SpawnManager != NULL) {
		delete SpawnManager;
		SpawnManager = NULL;
	}

	if (SlaveManager != NULL) {
		SlaveManager->Killed(NULL, NULL);
		delete SlaveManager;
		SlaveManager = NULL;
	}

	if (TemporalImUsing != NULL) {
		delete TemporalImUsing;
		TemporalImUsing = NULL;
	}

	if (Airstrike != NULL && Airstrike->Owner == this) {
		delete Airstrike;
		Airstrike = NULL;
	}

	TurretRotateSoundController.End();
	TurretRotateSoundController.ReleaseSound();
	GattlingSoundController.End();
	GattlingSoundController.ReleaseSound();
	UnusedGattlingSoundController.End();
	UnusedGattlingSoundController.ReleaseSound();
	QueuedVoiceSoundController.ReleaseSound();

	House = NULL;
	IsOwnedByPlayer = false;
	Technos.Delete(this);
	HousePtrTracker.Delete(this);

	if (BehindAnim != NULL) {
		BehindAnim->Delete_Me();
		BehindAnim = NULL;
	}

	if (DeployAnim != NULL) {
		DeployAnim->Delete_Me();
		DeployAnim = NULL;
	}
}

// FUNCTION: GAMEMD 0x006F47A0
int TechnoClass::Time_To_Build(void) const
{
	int val = Class_Of()->Time_To_Build();
	val = val * House->Buildtime_Multiplier(Techno_Type_Class());
	val = val * Techno_Type_Class()->BuildTimeMultiplier;

	float power = House->Power_Fraction();
	float modifier = 1.0f - (1.0f - power) * Rule->LowPowerPenaltyModifier;
	if ((double)Rule->MinLowPowerProductionSpeed >= (double)modifier) {
		modifier = Rule->MinLowPowerProductionSpeed;
	}
	if (power < 1.0f && (double)Rule->MaxLowPowerProductionSpeed <= (double)modifier) {
		modifier = Rule->MaxLowPowerProductionSpeed;
	}
	if (modifier == 0.0f) {
		modifier = 0.01f;
	}
	val = val / modifier;

	bool naval = false;
	if (Fetch_RTTI() == RTTI_UNIT) {
		TechnoTypeClass const * type = Techno_Type_Class();
		if (type != NULL) {
			naval = type->Naval;
		}
	}
	int count = House->Count_Factories(Fetch_RTTI(), naval);
	float multiple = Rule->MultipleFactory;
	if (multiple > 0.0f && count - 1 > 0) {
		for (int i = count - 1; i > 0; i--) {
			val = val * multiple;
		}
	}

	if (Fetch_RTTI() == RTTI_BUILDING && ((BuildingClass const *)this)->Class->IsWall) {
		return(val * Rule->WallBuildSpeedCoefficient);
	}
	return(val);
}

// FUNCTION: GAMEMD 0x006F4960
bool TechnoClass::Revealed(HouseClass * house)
{
	if (house == PlayerPtr) {
		if (IsDiscoveredByPlayer) {
			return(false);
		}
	} else {
		if (IsDiscoveredByComputer) {
			return(false);
		}
		IsDiscoveredByComputer = true;
	}

	if (BASECLASS::Revealed(house)) {
		if (!house->Is_Human_Player() && Get_Mission() == MISSION_AMBUSH) {
			QueueMission(MISSION_HUNT, false);
		}

		if (house == PlayerPtr) {
			IsDiscoveredByPlayer = true;
			House->RecalcPower = true;
			House->RecalcRadar = true;

			if (!IsOwnedByPlayer) {
				if (!ScenarioInit && Tag != NULL) {
					Tag->Spring(TEVENT_DISCOVERED, this);
				}

				House->IsDiscovered = true;
			}
		} else {
			IsDiscoveredByComputer = true;
		}
		return(true);
	}
	return(false);
}


// FUNCTION: GAMEMD 0x006F4A40
void TechnoClass::Hidden(void)
{
	if (IsDiscoveredByPlayer) {
		if (!House->Is_Human_Player()) {
			IsDiscoveredByPlayer = false;
		}
	}
}


// FUNCTION: GAMEMD 0x006F4A70
bool TechnoClass::Mark(MarkType mark)
{
	if (BASECLASS::Mark(mark)) {
		if (IsTethered) {
			Transmit_Message(RADIO_REDRAW);
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006F4AB0
RadioMessageType TechnoClass::Receive_Message(RadioClass * from, RadioMessageType message, int & param)
{
	WeaponDataStruct const * weapon;
	int cost;
	int step;
	switch (message) {
		case RADIO_ATTACK_THIS:
			weapon = GetTurretWeapon();
			if (weapon != NULL && weapon->Weapon != NULL) {
				Assign_Target((AbstractClass *)param);
				QueueMission(MISSION_ATTACK, false);
				return(RADIO_ROGER);
			}
			break;

		case RADIO_TETHER:
			if (RTTI == RTTI_AIRCRAFT && As_Aircraft(this)->Class->IsAirportBound) {
				break;
			}
			if (!IsTethered) {
				IsTethered = true;
				Transmit_Message(RADIO_TETHER, from);
				return(RADIO_ROGER);
			}
			break;

		case RADIO_UNTETHER:
			if (IsTethered) {
				IsTethered = false;
				Transmit_Message(RADIO_UNTETHER, from);
				return(RADIO_ROGER);
			}
			break;

		case RADIO_ALT_TETHER:
			if (!IsAlternativeTether) {
				IsAlternativeTether = true;
				Transmit_Message(RADIO_ALT_TETHER, from);
				return(RADIO_ROGER);
			}
			break;

		case RADIO_ALT_UNTETHER:
			if (IsAlternativeTether) {
				IsAlternativeTether = false;
				Transmit_Message(RADIO_ALT_UNTETHER, from);
				return(RADIO_ROGER);
			}
			break;

		case RADIO_UNLOADED:
			Transmit_Message(RADIO_UNTETHER, from);
			return(Transmit_Message(RADIO_OVER_OUT, from));

		case RADIO_OVER_OUT:
			if (IsTethered && ((TechnoClass *)from)->IsTethered) {
				Transmit_Message(RADIO_UNTETHER, from);
			}
			BASECLASS::Receive_Message(from, message, param);
			return(RADIO_ROGER);

		case RADIO_UNLOAD:
		case RADIO_BACKUP_NOW:
		case RADIO_HOLD_STILL:
			Transmit_Message(RADIO_TETHER, from);
			BASECLASS::Receive_Message(from, message, param);
			return(RADIO_ROGER);

		case RADIO_RELOAD:
			if (Ammo == Techno_Type_Class()->MaxAmmo) {
				return(RADIO_NEGATIVE);
			}
			Ammo++;
			return(RADIO_ROGER);

		case RADIO_REPAIR:
			if (HealthRatio < Rule->ConditionGreen) {
				cost = Techno_Type_Class()->Repair_Cost();
				step = Techno_Type_Class()->Repair_Step();
				if (step <= 1) {
					step = 1;
				}

				if (House->Available_Money() >= cost) {
					if (cost != 0) {
						House->Spend_Money(cost);
					}
					Strength += step;
					EstimatedHealth += step;

					if (Is_Foot() && ((FootClass *)this)->ParasiteEatingMe != NULL) {
						((FootClass *)this)->ParasiteEatingMe->ParasiteImUsing->SuppressionTimer = 50;
						((FootClass *)this)->ParasiteEatingMe->ParasiteImUsing->ExitUnit();
					}

					if (HealthRatio > Rule->ConditionYellow || HeightAGL < -10) {
						if (ParticleSystems[ATTACHED_PARTICLE_DAMAGE] != NULL) {
							ParticleSystems[ATTACHED_PARTICLE_DAMAGE]->Delete_Me();
						}
					}

					if (HealthRatio < Rule->ConditionGreen) {
						return(RADIO_ROGER);
					}
					EstimatedHealth = Strength = Techno_Type_Class()->MaxStrength;
					return(RADIO_ALL_DONE);
				}
				return(RADIO_CANT);
			}
			return(RADIO_NEGATIVE);

		default:
			break;
	}
	return(BASECLASS::Receive_Message(from, message, param));
}

// FUNCTION: GAMEMD 0x006F4EB0
void TechnoClass::Try_To_Cloak(void)
{
	int i;

	CellClass & cell = Map[Center_Coord().As_Cell()];
	if (Cloak == CLOAKED && PlayerPtr != NULL && House != PlayerPtr && !cell.Is_Sensed(PlayerPtr->HeapID)) {
		Unselect();
	}

	if (cell.Is_Cloaked(House->HeapID) && Is_Ready_To_Cloak()) {
		DynamicVectorClass<TechnoClass *> targeting_me;
		for (i = Technos.Count() - 1; i >= 0; i--) {
			TechnoClass * tech = Technos[i];
			if (tech->TarCom == this) {
				if (Map[Center_Coord()].Is_Sensed(tech->House->HeapID) || tech->House == House) {
					targeting_me.Add(tech);
				}
			}
		}
		Do_Cloak();
		for (i = targeting_me.Count() - 1; i >= 0; i--) {
			targeting_me[i]->Assign_Target(this);
		}
	}
}


// FUNCTION: GAMEMD 0x006F5090
void TechnoClass::Per_Cell_Process(PCPType why)
{
	if (why == PCP_END) {
		if (TemporalImUsing != NULL && TemporalImUsing->Target != NULL) {
			TemporalImUsing->LetGo();
		}

		Cell cell = Center_Coord().As_Cell();

		Try_To_Cloak();

		if (Tag != NULL) {
			Tag->Spring(TEVENT_NEAR_WAYPOINT, this);
		}

		if (!IsInPlayfield && Map.In_Local_Radar(cell, true)) {
			IsInPlayfield = true;
		}

		if (!IsDiscoveredByPlayer && Map[cell].IsVisible) {
			Revealed(PlayerPtr);
		}

		Map[cell].Trigger_Veins();
	}
}

// FUNCTION: GAMEMD 0x006F5190
void TechnoClass::Draw_Post_Render(Point2D const & point, Rect const & cliprect) const
{
	if (IsSinking) {
		return;
	}

	if (BombVisible && AttachedBomb != NULL) {
		if (!Map[Get_Cell()].Is_Shrouded()) {
			Point2D pixel;
			TacticalMap->Coord_To_Pixel(Render_Coord(), pixel);
			Draw_Shape(*LogicalSurface, *MouseDrawer, Rule->BOMBCURS_SHP, AttachedBomb->Get_Current_Flicker_Frame(), pixel, TacticalRect, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ALPHA));
		}
	}

	if (this != NULL && RTTI == RTTI_BUILDING && ((BuildingClass const *)((RTTI == RTTI_BUILDING) ? this : NULL))->IsRepairing) {
		if (!Map[Get_Cell()].Is_Shrouded()) {
			Point2D pixel;
			TacticalMap->Coord_To_Pixel(Render_Coord(), pixel);
			int frame = Options.Normalize_Delay(14) / 4;
			if (frame < 2) frame = 2;
			Draw_Shape(*LogicalSurface, *MouseDrawer, (ShapeSet const *)BuildingTypeClass::WrenchShapes, 6 * (Frame % frame) / (frame - 1), pixel, cliprect, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ALPHA));
		}
	}

	if (!IsDisguisedAs(PlayerPtr) && Visual_Character() != VISUAL_HIDDEN) {
		DrawVeterancyPips(point, cliprect);
	}

	if (IsSelected) {
		if (RTTI == RTTI_BUILDING) {

			int color = WHITE;
			if (HeightAGL < -4) {
				color = BLACK;
			}

			Point3D dim = TClass->Lepton_Dimensions();
			int x = dim.X / 2;
			int y = dim.Y / 2;
			color = NormalDrawer->Convert_Pixel(color);
			Coord center = Center_Coord();

			if (RTTI != RTTI_INFANTRY) {
				Draw_Double_Selection_Bracket(center + Coord(x, y, 0), center + Coord(-x, y, 0), color);
				Draw_Double_Selection_Bracket(center + Coord(x, y, 0), center + Coord(x, -y, 0), color);
				Draw_Double_Selection_Bracket(center + Coord(-x, y, 0), center + Coord(-x, y, dim.Z), color);
				Draw_Double_Selection_Bracket(center + Coord(x, -y, 0), center + Coord(x, -y, dim.Z), color);
			}

			if (Strength > 0 && (House->Is_Ally(PlayerPtr) || Rule->IsHealthBar)) {
				Draw_Health_Bar_Old(point, cliprect);
			}

			if (RTTI != RTTI_INFANTRY) {
				Draw_Single_Selection_Bracket(center + Coord(x, y, 0), center + Coord(x, y, dim.Z), color);
				Draw_Single_Selection_Bracket(center + Coord(x, -y, dim.Z), center + Coord(x, y, dim.Z), color);
				Draw_Single_Selection_Bracket(center + Coord(-x, y, dim.Z), center + Coord(x, y, dim.Z), color);
			} else {
				Draw_Single_Selection_Bracket(center + Coord(-x, y, 0), center + Coord(x, y, 0), color);
				Draw_Single_Selection_Bracket(center + Coord(-x, y, 0), center + Coord(-x, y, dim.Z), color);
				Draw_Single_Selection_Bracket(center + Coord(x, -y, dim.Z), center + Coord(x, -y, 0), color);
				Draw_Single_Selection_Bracket(center + Coord(x, -y, dim.Z), center + Coord(-x, -y, dim.Z), color);
			}
		}

		Draw_Health_Bar(point, cliprect, false);
	}

	if (IsMouseHovering && !IsSelected) {
		if (IsDisguisedAs(PlayerPtr)) {
			if (GetDisguiseHouse(true)) {
				Draw_Health_Bar(point, cliprect, true);
			}
		} else {
			Draw_Health_Bar(point, cliprect, true);
		}
	}

	if (TalkBubbleOwner == this && TalkBubbleType > 0 && (int)TalkBubbleTimer > 0) {
		Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)ObjectTypeClass::TalkBubbleShapes, TalkBubbleType - 1, point, cliprect, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL));
	}
}

// FUNCTION: GAMEMD 0x006F5EF0
void TechnoClass::Draw_Double_Selection_Bracket(Coord const & coord1, Coord const & coord2, int color)
{
	Coord c1 = (coord1 + coord1 + coord1 + coord2) / 4;
	Coord c2 = (coord2 + coord2 + coord2 + coord1) / 4;

	if (coord1.Z > c1.Z) {
		TacticalMap->Draw_3D_Line(coord1, c1, color, 0);
	} else {
		TacticalMap->Draw_3D_Line(c1, coord1, color, 0);
	}

	if (coord2.Z > c2.Z) {
		TacticalMap->Draw_3D_Line(coord2, c2, color, 0);
	} else {
		TacticalMap->Draw_3D_Line(c2, coord2, color, 0);
	}
}

// FUNCTION: GAMEMD 0x006F6030
void TechnoClass::Draw_Single_Selection_Bracket(Coord const & coord1, Coord const & coord2, int color)
{
	Coord c1 = (coord1 + coord1 + coord1 + coord2) / 4;

	if (coord1.Z > c1.Z) {
		TacticalMap->Draw_3D_Line(coord1, c1, color, 0);
	} else {
		TacticalMap->Draw_3D_Line(c1, coord1, color, 0);
	}
}

// FUNCTION: GAMEMD 0x006F60C0
void TechnoClass::Draw_Health_Bar_Old(Point2D const &, Rect const &) const
{
}

// FUNCTION: GAMEMD 0x006F60D0
void TechnoClass::Draw_Pre_Render(Point2D const & point, Rect const & cliprect) const
{
	if (RTTI == RTTI_BUILDING && IsSelected) {
		if (RTTI != RTTI_INFANTRY) {
			int color = WHITE;
			if (HeightAGL < -4) {
				color = BLACK;
			}
			Point3D dim = TClass->Lepton_Dimensions();
			dim.X /= 2;
			dim.Y /= 2;
			color = NormalDrawer->Convert_Pixel(color);
			Coord center = Center_Coord();
			Draw_Double_Selection_Bracket(center + Coord(-dim.X, -dim.Y, 0), center + Coord(-dim.X, -dim.Y, dim.Z), color);
			Draw_Double_Selection_Bracket(center + Coord(-dim.X, -dim.Y, 0), center + Coord(dim.X, -dim.Y, 0), color);
			Draw_Double_Selection_Bracket(center + Coord(-dim.X, -dim.Y, 0), center + Coord(-dim.X, dim.Y, 0), color);
			Draw_Double_Selection_Bracket(center + Coord(-dim.X, -dim.Y, dim.Z), center + Coord(-dim.X, dim.Y, dim.Z), color);
			Draw_Double_Selection_Bracket(center + Coord(-dim.X, -dim.Y, dim.Z), center + Coord(dim.X, -dim.Y, dim.Z), color);
		}
	}
}

// FUNCTION: GAMEMD 0x006F64A0
void TechnoClass::Draw_Health_Bar(Point2D const & xpoint, Rect const & cliprect, bool sensed_underground) const
{
	if (RTTI == RTTI_BUILDING) {
		Get_Height_AGL();

		Point3D dim = TClass->Lepton_Dimensions();
		Coord coord = dim - dim / 2;
		coord.Z = dim.Z;
		coord.X = -coord.X;

		Point2D p0 = TacticalMap->Coord_To_Pixel_Absolute(coord);
		coord.X = -coord.X;
		coord.Y = -coord.Y;
		coord.X = -coord.X;
		Point2D p1 = TacticalMap->Coord_To_Pixel_Absolute(coord);
		coord.Z = 0;
		coord.Y = -coord.Y;
		Point2D p2 = TacticalMap->Coord_To_Pixel_Absolute(coord);
		coord.X = -coord.X;
		coord.Y = -coord.Y;
		coord.X = -coord.X;

		int barlen = (p0.Y - p1.Y) / 2;

		int n = (int)(HealthRatio * barlen);
		if (n <= 1) {
			n = 1;
		}
		if (n >= barlen) {
			n = barlen;
		}

		int condcolor = 1;
		if (Is_Yellow_HP()) {
			condcolor = 2;
		} else if (Is_Red_HP()) {
			condcolor = 4;
		}

		Point2D bar(4 * barlen, 2 - 2 * barlen);

		int index;

		for (index = 0; index < n; index++) {
			Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)ObjectTypeClass::PipShapes, condcolor, xpoint + p0 + bar + Point2D(3, 2) - Point2D(4 * index, -2 * index), cliprect, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER));
		}

		for (index = n; index < barlen; index++) {
			Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)ObjectTypeClass::PipShapes, 0, xpoint + p0 + bar + Point2D(3, 2) - Point2D(4 * index, -2 * index), cliprect, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER));
		}

		bool showpips = false;
		if (House->Is_Ally(PlayerPtr) || (SpiedBy & (1 << PlayerPtr->Class->House))) {
			showpips = true;
		}
		if (this != NULL && RTTI == RTTI_BUILDING) {
			BuildingClass const * building = (RTTI == RTTI_BUILDING) ? (BuildingClass const *)this : NULL;
			if (building->Class->CanBeOccupied) {
				showpips = true;
			}
		}
		if (TClass->PipsDrawForAll || showpips) {
			Draw_Pips(xpoint + p2, xpoint, cliprect);
		}

	} else {
		Point2D offset;
		int health_bar_count;

		if (RTTI == RTTI_INFANTRY) {
			if (IsSelected) {
				Point2D adjust(11, TClass->PixelSelectionBracketDelta - 25);
				Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)ObjectTypeClass::SelectShapes, 1, xpoint + adjust, cliprect, ShapeFlags_Type(SHAPE_ALPHA|SHAPE_WIN_REL|SHAPE_CENTER));
			}
			offset = Point2D(-5, -24);
			offset.Y += TClass->PixelSelectionBracketDelta;
			health_bar_count = 8;
		} else {
			if (IsSelected) {
				Point2D adjust(1, TClass->PixelSelectionBracketDelta - 26);
				Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)ObjectTypeClass::SelectShapes, 0, xpoint + adjust, cliprect, ShapeFlags_Type(SHAPE_ALPHA|SHAPE_WIN_REL|SHAPE_CENTER));
			}
			offset = Point2D(-15, -25);
			offset.Y += TClass->PixelSelectionBracketDelta;
			health_bar_count = 17;
		}

		int n = (int)(HealthRatio * health_bar_count);
		if (n <= 1) {
			n = 1;
		}
		if (n >= health_bar_count) {
			n = health_bar_count;
		}

		int shapenum = 16;
		if (HealthRatio <= Rule->ConditionYellow) {
			shapenum = 17;
		}
		if (HealthRatio <= Rule->ConditionRed) {
			shapenum = 18;
		}

		for (int index = 0; index < n; index++) {
			Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)ObjectTypeClass::PipShapes, shapenum, xpoint + offset + Point2D(2 * index, 0), cliprect, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER));
		}

		if (House->Is_Ally(PlayerPtr) || (SpiedBy & (1 << PlayerPtr->Class->House))) {
			Draw_Pips(xpoint + Point2D(-10, 10), xpoint, cliprect);
		}
	}
}

// FUNCTION: GAMEMD 0x006F6AC0
bool TechnoClass::Limbo(void)
{
	if (!IsInLimbo && TClass != NULL) {
		if (TClass->RevealToAll) {
			RemoveSight(false, false, true, PlayerPtr);
		} else {
			RemoveSight(false, false, false, NULL);
		}
		Map.RevealArea3(Coord(Position), LastSightRange - 3, LastSightRange + 3, false);
		if (TClass->GapGenerator) {
			DestroyGap();
		}
		if (TClass->BombSight != 0) {
			BombListInstance.RemoveDetector(this);
		}
		if (TClass->OpenTopped) {
			TechnoClass * passenger = Cargo.Attached_Object();
			if (passenger != NULL) {
				do {
					passenger->Assign_Target(NULL);
					passenger = (TechnoClass *)passenger->Next;
				} while (passenger != NULL && (passenger->AbstractFlags & ABSTRACT_FOOT));
			}
		}
		House->Tracking_Active_Remove(this, false);
		if (Risk() > 0) {
			if (this != NULL && (AbstractFlags & ABSTRACT_FOOT)) {
				CellClass * cell = &Map[((FootClass *)this)->LastAdjacencyCell];
				if (cell != NULL) {
					cell->Adjust_Threat(Owner(), -ThreatPosed);
					ThreatPosed = 0;
				}
			} else {
				CellClass * cell = Get_Cell_Ptr();
				if (cell != NULL) {
					cell->Adjust_Threat(Owner(), -ThreatPosed);
					ThreatPosed = 0;
				}
			}
		}
		if (IsRadarTracked) {
			Radar_Untrack();
		}
		TurretRotateSoundController.EndLooping();
		IsTurretRotateSoundPlaying = true;
		TurretIsRotating = 0;
		GattlingSoundController.EndLooping();
		IsGattlingSoundPlaying = false;
		unknown_4BC = 0;
		UnusedGattlingSoundController.EndLooping();
		IsUnusedGattlingSoundPlaying = false;
		unknown_4D8 = 0;
	}
	return(BASECLASS::Limbo());
}

// FUNCTION: GAMEMD 0x006F6CA0
bool TechnoClass::Unlimbo(Coord const & coord, Dir256 dir)
{
	if (BASECLASS::Unlimbo(coord, dir)) {
		IsInPlayfield = Map.In_Local_Radar(coord.As_Cell());
		if (!IsActive) {
			return(true);
		}
		UpdateSight(false, false, false, NULL, 0);
		Map.RevealArea3(Coord(Position), 0, LastSightRange + 3, false);
		if (TClass->BombSight != 0) {
			BombListInstance.AddDetector(this);
		}
		House->Tracking_Active_Add(this, false);
		PrimaryFacing.Set(dir);
		BarrelPitch.Set(DIR_E << 8);
		BarrelPitch.Set_Desired(DirType(DIR_E << 8) - (TClass->FireAngle << 8));
		IsTurretRotateSoundPlaying = true;
		TurretIsRotating = 0;
		if (RTTI == RTTI_INFANTRY) {
			UnlimboingInfantry = true;
		}
		Enter_Idle_Mode(true);
		UnlimboingInfantry = false;
		if (Ready_To_Commence()) {
			Commence();
		}
		SightIncrease = Get_Sight_Bonus(coord);
		if (!Map.In_Local_Radar(coord.As_Cell())) {
			IsDiscoveredByPlayer = false;
		}
		CellClass * cell = Get_Cell_Ptr();
		if (cell != NULL) {
			cell->Adjust_Threat(Owner(), ThreatPosed = Risk());
		}
		RadarPos = Map.Coord_To_Radar_Pixel(PositionCoord, true);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006F6F40
int TechnoClass::Get_Sight_Bonus(Coord const & coord)
{
	return(10 * (coord.Z / Rule->LeptonsPerSightIncrease));
}

// FUNCTION: GAMEMD 0x006F6F60
int TechnoClass::Elevation_Distance(AbstractClass const * target) const
{
	if (!On_Ground() || !target->On_Ground()) {
		return(0);
	}
	Cell mycell = Center_Coord().As_Cell();
	Cell theircell = target->Center_Coord().As_Cell();
	CellClass * mine = &Map[mycell];
	CellClass * theirs = &Map[theircell];
	int diff = (mine->GetLevel() - theirs->GetLevel() < 0) ? 0 : mine->GetLevel() - theirs->GetLevel();
	double bonus = MIN((diff / Rule->ElevationIncrement) * Rule->ElevationIncrementBonus, Rule->ElevationBonusCap);
	int height = LEVEL_LEPTON_H * diff;
	int range = (int)bonus * CELL_LEPTON;
	return((int)fastmath::sqrt((double)(range * range + height * height)));
}

// FUNCTION: GAMEMD 0x006F70E0
int TechnoClass::Elevation_Range_Bonus(AbstractClass const * target) const
{
	if (!On_Ground() || !target->On_Ground()) {
		return(0);
	}
	Cell mycell = Center_Coord().As_Cell();
	Cell theircell = target->Center_Coord().As_Cell();
	CellClass * mine = &Map[mycell];
	CellClass * theirs = &Map[theircell];
	int diff = (mine->GetLevel() - theirs->GetLevel() < 0) ? 0 : mine->GetLevel() - theirs->GetLevel();
	double bonus = MIN((diff / Rule->ElevationIncrement) * Rule->ElevationIncrementBonus, Rule->ElevationBonusCap);
	return((int)bonus * CELL_LEPTON);
}

// A weapon's Range=-2 reaches any target.
#define WEAPON_RANGE_UNLIMITED	(-2 * CELL_LEPTON)

// FUNCTION: GAMEMD 0x006F7220
bool TechnoClass::In_Weapon_Range(Coord const & coord, AbstractClass * target, WeaponTypeClass * weapon) const
{
	if (target == NULL || weapon == NULL) {
		return(false);
	}
	int range = weapon->Range;
	if (range == WEAPON_RANGE_UNLIMITED) {
		return(true);
	}
	if (target->In_Air()) {
		range += TClass->AirRangeBonus;
	}
	if (CanOccupyFire()) {
		range = (GetOccupyRangeBonus() + Rule->OccupyWeaponRange) * CELL_LEPTON;
	}
	if (BunkerLinkedItem != NULL && RTTI != RTTI_BUILDING) {
		range += Rule->BunkerWeaponRangeBonus * CELL_LEPTON;
	}
	if (InOpenToppedTransport) {
		range += Rule->OpenToppedRangeBonus * CELL_LEPTON;
	}
	BulletTypeClass const * bullet = weapon->Bullet;
	int total = range;
	if (bullet->SubjectToElevation) {
		total = Elevation_Distance(target) + range;
	}
	Coord tcoord = target->Center_Coord();
	if (target->On_Ground()) {
		tcoord.Z = Map.Get_Height_GL(tcoord);
		if (Map[tcoord].IsUnderBridge) {
			tcoord.Z += BRIDGE_LEPTON_HEIGHT;
		}
	}
	int minrange = weapon->MinimumRange;
	if (minrange && (coord - tcoord).Length() < minrange) {
		return(false);
	}
	if (bullet->IsArcing) {
		Coord diff = tcoord - coord;
		int dist = diff.TPoint2D<int>::Length();
		total = range;
		if (bullet->SubjectToElevation) {
			total = Elevation_Range_Bonus(target) + range;
		}
		if (dist > total) {
			return(false);
		}
		double gravity = weapon->Bullet->IsFloater ? Get_Floater_Gravity() : (double)Rule->Gravity;
		int speed = Calculate_Projectile_Speed(total, gravity);
		if (!Is_Projectile_Trajectory_Valid(speed, dist, diff.Z, gravity)) {
			return(false);
		}
		if (Map[tcoord].IsUnderBridge && tcoord.Z - coord.Z >= 3 * LEVEL_LEPTON_H) {
			return(false);
		}
		if (TrajectoryHelper::FindFirstImpenetrableObstacle(coord, tcoord, weapon, House) != NULL) {
			return(false);
		}
		return(true);
	}
	if (target->RTTI == RTTI_BUILDING) {
		total += (((BuildingClass *)target)->Class->Height(false) + ((BuildingClass *)target)->Class->Width()) * (CELL_LEPTON / 4);
	}
	bool inrange;
	if (RTTI != RTTI_AIRCRAFTTYPE) {
		inrange = (coord - tcoord).Length() <= total;
	} else {
		inrange = (Point2D(coord) - Point2D(tcoord)).Length() <= total;
	}
	if (!inrange) {
		return(false);
	}
	if (Map[coord].IsUnderBridge) {
		int height = Map.Get_Height_GL(coord) + BRIDGE_LEPTON_HEIGHT;
		if (coord.Z < height && tcoord.Z >= height) {
			return(false);
		}
	}
	if (TrajectoryHelper::FindFirstImpenetrableObstacle(coord, tcoord, weapon, House) != NULL) {
		return(false);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006F7660
bool TechnoClass::TriggersCellInset(AbstractClass * target)
{
	if (IsAreaFire()) {
		WarheadTypeClass const * warhead = GetDeployWeapon()->Weapon->WarheadPtr;
		if (warhead != NULL) {
			float inset = warhead->SpreadFactor;
			inset -= warhead->CellInset;
			Cell mine = Center_Coord().As_Cell();
			Cell theirs = target->Center_Coord().As_Cell();
			if (mine.Distance_To(theirs) <= inset) {
				return(true);
			}
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006F7780
bool TechnoClass::IsCloseEnoughToAttack(AbstractClass * target) const
{
	return(In_Range(target, What_Weapon_Should_I_Use(target)));
}

// FUNCTION: GAMEMD 0x006F77B0
bool TechnoClass::In_Range(AbstractClass * target, int which) const
{
	if (target == NULL) {
		return(true);
	}
	Coord coord = Center_Coord();
	WeaponTypeClass * weapon = Get_Class_Weapon_Data(which)->Weapon;
	if (weapon != NULL && weapon->CellRangefinding) {
		coord = Map[Center_Coord().As_Cell()].Center_Coord();
		if (IsOnBridge) {
			coord.Z += BRIDGE_LEPTON_HEIGHT;
		}
	}
	if (In_Air()) {
		coord.Z = target->Center_Coord().Z;
	}
	return(In_Weapon_Range(coord, target, weapon));
}

// FUNCTION: GAMEMD 0x006F78D0
bool TechnoClass::InAuxiliarySearchRange(AbstractClass * target) const
{
	int which = GetSecondaryWeaponIndex();
	WeaponDataStruct const * data = Get_Class_Weapon_Data(which);
	if (data != NULL && data->Weapon != NULL && data->Weapon->NeverUse) {
		return(In_Range(target, which));
	}
	return(IsCloseEnoughToAttack(target));
}

// FUNCTION: GAMEMD 0x006F7930
bool TechnoClass::IsCloseEnoughToAttackCoords(Coord const & coord) const
{
	AbstractClass * target = &Map[coord];
	return(In_Range(target, What_Weapon_Should_I_Use(target)));
}

// FUNCTION: GAMEMD 0x006F7970
bool TechnoClass::In_Range(Coord const & coord, int which) const
{
	return(In_Range(&Map[coord], which));
}

static inline bool Can_Capture_Passive_Target(
	TechnoClass const * attacker,
	TechnoClass const * object)
{
	if (attacker->House->Is_Human_Player()
		|| object->RTTI != RTTI_BUILDING
		|| attacker->RTTI != RTTI_INFANTRY) return(false);

	bool defending_base = false;
	if (((FootClass *)attacker)->Team != NULL
		&& ((FootClass *)attacker)->Team->Class->IsBaseDefense) {
		defending_base = true;
	}

	bool needs_engineer =
		((BuildingClass *)object)->Class->NeedsEngineer
		&& ((InfantryClass *)attacker)->Class->IsEngineer
		&& object->House != attacker->House;
	bool can_occupy =
		((InfantryClass *)attacker)->Class->Occupier
		&& ((BuildingClass *)object)->CanBeOccupiedBy(
			(InfantryClass *)attacker);

	if (Session.Type == GAME_NORMAL || defending_base
		|| (!needs_engineer && !can_occupy)) return(false);
	return(true);
}

// FUNCTION: GAMEMD 0x006F79A0
double TechnoClass::Area_Modify(Cell const & cell) const
{
	WeaponDataStruct const * weapon_data = GetTurretWeapon();
	if (weapon_data == NULL || weapon_data->Weapon == NULL || !weapon_data->Weapon->IsSupressed) return(1);

	Rect const & bounds = Map.MapRect;
	int crange = Rule->SupressRadius / CELL_LEPTON;
	double odds = 1;

	for (int radius = 1; radius < crange; radius++) {
		for (int x = -radius; x <= radius; x++) {
			Cell newcell;

			if (cell.X + x < bounds.X) continue;
			if (cell.X + x >= (bounds.X+bounds.Width)) continue;

			if ((cell.Y - radius) >= bounds.Y) {
				newcell = cell + Cell(x, -radius);
				BuildingClass const * building = Map[newcell].Cell_Building();
				if (building != NULL && House->Is_Ally(building)) {
					odds /= 2;
				}
			}

			if ((cell.Y + radius) < (bounds.Y+bounds.Height)) {
				newcell = cell + Cell(x, radius);
				BuildingClass const * building = Map[newcell].Cell_Building();
				if (building != NULL && House->Is_Ally(building)) {
					odds /= 2;
				}
			}
		}
		for (int y = -(radius-1); y < radius; y++) {
			Cell newcell;

			if ((cell.Y + y) < bounds.Y) continue;
			if ((cell.Y + y) >= (bounds.Y+bounds.Height)) continue;

			if ((cell.X - radius) >= bounds.X) {
				newcell = cell + Cell(-radius, y);
				BuildingClass const * building = Map[newcell].Cell_Building();
				if (building != NULL && House->Is_Ally(building)) {
					odds /= 2;
				}
			}

			if ((cell.X + radius) < (bounds.X+bounds.Width)) {
				newcell = cell + Cell(radius, y);
				BuildingClass const * building = Map[newcell].Cell_Building();
				if (building != NULL && House->Is_Ally(building)) {
					odds /= 2;
				}
			}
		}
	}
	return(odds);
}

// FUNCTION: GAMEMD 0x006F7CA0
bool TechnoClass::Evaluate_Object(
	ThreatType method, int mask, int range,
	TechnoClass const * object, int & value,
	int zone, Coord const & coord) const
{
	bool engineer = Is_Renovator();
	int which = What_Weapon_Should_I_Use((TechnoClass *)object);
	WeaponTypeClass const * weapon = Get_Class_Weapon_Data(which)->Weapon;

	if (!(method & (THREAT_CAPTURE|THREAT_OCCUPIABLE_BUILDINGS|THREAT_TECH_BUILDINGS))
		&& GetFireErrorWithoutRange((TechnoClass *)object, which) == FIRE_ILLEGAL) {
		return(false);
	}
	if (object->EstimatedHealth <= 0 && TClass->VHPScan == VHPSCAN_STRONG) return(false);
	if (weapon != NULL && weapon->WarheadPtr != NULL
		&& (float)weapon->WarheadPtr->Modifier[object->TClass->Armor]
			<= 0.02f) return(false);
	if (TClass->LandTargeting == LAND_TARGETING_SECONDARY && object->On_Ground()
		&& object->Get_Cell_Ptr()->Land_Type() != LAND_WATER) return(false);

	if (object == NULL || object->IsInLimbo || object->Strength == 0) {
		return(false);
	}
	if (object->Cloak == CLOAKED) {
		if (!Map[object->Center_Coord()].Is_Sensed(House->HeapID)
			&& House != object->House) return(false);
	}
	if (!object->IsInPlayfield) return(false);
	if (object->Current_Mission_Control().IsNoThreat) return(false);
	if (object->HeightAGL < -20) return(false);

	Coord objectcoord = object->Center_Coord();
	if (zone != -1
		&& Map.Get_Cell_Zone(
			&objectcoord.As_Cell(), TClass->MZone, object->IsOnBridge)
			!= zone) return(false);

	bool controlled_transport = false;
	HouseClass * controlling_house = NULL;
	if (Transporter != NULL && Transporter->TClass->OpenTopped
		&& Transporter->MindControlledBy != NULL) {
		controlling_house = Transporter->MindControlledBy->House;
		controlled_transport = true;
	}

	if ((RTTI != RTTI_INFANTRY || !((InfantryClass *)this)->IsBerzerk)
		&& !TClass->AttackFriendlies && !Berzerk
		&& !controlled_transport) {
		if (House->Is_Ally(object)) {
			if (Combat_Damage() < 0 || engineer) {
				if (object->HealthRatio == Rule->ConditionGreen) return(false);
				if (object->RTTI == RTTI_AIRCRAFT && RTTI == RTTI_UNIT) {
					if (object->HeightAGL > 0) return(false);
					if (Map[object->Center_Coord()].Cell_Building()) {
						return(false);
					}
				} else if (RTTI == RTTI_UNIT && !object->Considered_Vehicle()) {
					return(false);
				}
			} else {
				return(false);
			}
		}
	} else if (controlled_transport && controlling_house != NULL
		&& controlling_house->Is_Ally(object)) {
		return(false);
	}

	if (this == object) return(false);
	if (Scen->Special.IsHarvesterImmune
		&& Rule->HarvesterUnit.Is_In_List(
			(UnitTypeClass const *)object->Class_Of())) return(false);

	int dist;
	if (object->In_Air()) {
		double x = object->Center_Coord().X - Center_Coord().X;
		double y = object->Center_Coord().Y - Center_Coord().Y;
		dist = (int)fastmath::sqrt(x * x + y * y);
		if (range > 0 && dist > range) return(false);
	} else {
		Coord separation = Center_Coord() - object->Center_Coord();
		double y = separation.Y;
		double z = separation.Z;
		double x = separation.X;
		dist = (int)fastmath::sqrt(x * x + z * z + y * y);
		if (range > 0 && dist > range) return(false);
	}

	if (range == 0) {
		if (!Is_Weapon_Equipped()) {
			if (dist > TClass->ThreatRange) return(false);
		} else {
			if (!In_Range((TechnoClass *)object, which)) return(false);
		}
	}

	if (House->Is_Player_Control() && !object->IsOwnedByPlayer
		&& !object->IsDiscoveredByPlayer && Session.Type == GAME_NORMAL
		&& object->RTTI != RTTI_AIRCRAFT) return(false);
	if (object->RTTI == RTTI_BUILDING
		&& ((BuildingClass *)object)->Class->IsInvisibleInGame) return(false);

	RTTIType otype = object->RTTI;
	if (!((1 << otype) & mask)
		&& (!(mask & (1 << RTTI_UNIT)) || !object->Considered_Vehicle())) return(false);

	TechnoTypeClass const * tclass = object->TClass;
	if (!tclass->IsLegalTarget) return(false);

	if (Session.Type != GAME_NORMAL
		&& object->House->Class->IsMultiplayPassive) {
		if (!Can_Capture_Passive_Target(this, object)) return(false);
	}
	if (tclass->IsInsignificant && object->MindControlledBy == NULL
		&& !object->MindControlledByAUnit
		&& (object->RTTI != RTTI_BUILDING
			|| object->House->Class->IsMultiplayPassive)) {
		if (!Can_Capture_Passive_Target(this, object)) return(false);
	}

	if (tclass->IsTrain && RTTI == RTTI_INFANTRY
		&& ((InfantryClass *)this)->Class->IsVehicleThief) return(false);

	if (object->IsDisguisedAs(House) && !TClass->DetectDisguise) {
		if (object->DisguiseBlinkTimer == 0
			|| House->Is_Human_Player()
			|| Random_Pick(0, 99)
				> Rule->DisabledDisguiseDetectionPercent[House->Difficulty]) {
			return(false);
		}
	}

	if (method & THREAT_CIVILIANS) {
		object->Owner_HouseClass();
		return(false);
	}
	if ((method & THREAT_CAPTURE)
		&& (otype != RTTI_BUILDING
			|| !((BuildingTypeClass const *)tclass)->IsCaptureable)) {
		return(false);
	}

	if ((!Is_Foot() || ((FootClass *)this)->Team == NULL)
		&& House->Is_Human_Player() && !object->Considered_Vehicle()
		&& otype == RTTI_BUILDING) {
		WeaponDataStruct const * turret = object->GetTurretWeapon();
		if (turret == NULL || turret->Weapon == NULL || object->Risk() == 0) {
			if (!engineer) return(false);
		}
	}

	if (engineer) {
		if (object->RTTI != RTTI_BUILDING
			|| (House->Is_Ally(object->House)
				&& (object->HealthRatio > Rule->ConditionRed
					|| !((BuildingClass *)object)->Class->Cost_Of(House)))) {
			return(false);
		}
	}

	if ((method & THREAT_TIBERIUM) && tclass->Capacity == 0) return(false);

	CellClass * cell_this = &Map[Get_Coord()];
	CellClass * cell_that = &Map[object->Get_Coord()];
	if (cell_this->IsUnderBridge && cell_that->IsUnderBridge
		&& IsOnBridge != object->IsOnBridge) return(false);

	value = (int)Target_Threat((TechnoClass *)object, coord);
	if (TClass->VHPScan == VHPSCAN_NORMAL) {
		if (object->EstimatedHealth <= 0) value /= 2;
		else if (object->EstimatedHealth <= object->TClass->MaxStrength / 2) {
			value *= 2;
		}
	}

	if (House->IsAllToHunt && House->Enemy != HOUSE_NONE
		&& object->House != Houses[House->Enemy]) value = 1;

	if ((method & THREAT_POWER) && otype == RTTI_BUILDING) {
		if (((BuildingTypeClass const *)tclass)->Power > 0) {
			value += ((BuildingTypeClass const *)tclass)->Power * 1000;
		} else {
			value = 0;
		}
	}
	if (method & THREAT_OCCUPIABLE_BUILDINGS) {
		if (otype != RTTI_BUILDING
			|| ((BuildingTypeClass const *)tclass)->MaxNumberOccupants <= 0) {
			return(false);
		}
		value += ((BuildingTypeClass const *)tclass)->MaxNumberOccupants * 1000;
	}
	if (method & THREAT_TECH_BUILDINGS) {
		if (otype != RTTI_BUILDING
			|| !((BuildingTypeClass const *)tclass)->NeedsEngineer) return(false);
		value += 1000;
	}
	if ((method & THREAT_FACTORIES) && otype == RTTI_BUILDING
		&& ((BuildingTypeClass const *)tclass)->ToBuild == RTTI_NONE) value = 0;

	if (method & THREAT_BASE_DEFENSE) {
		if (object->RTTI == RTTI_BUILDING
			&& As_Building(object)->Class->CanBeOccupied) {
			if (As_Building(object)->GetOccupantCount() == 0) return(false);
		} else {
			WeaponDataStruct const * turret = object->GetTurretWeapon();
			if (turret == NULL || turret->Weapon == NULL
				|| otype != RTTI_BUILDING) return(false);
		}
	}

	double areamod = Area_Modify(object->Center_Coord().As_Cell());
	if (areamod != 1) value = (int)(areamod * value);
	if (value) {
		value = MAX(1, value);
		return(true);
	}
	value = 0;
	return(false);
}

// FUNCTION: GAMEMD 0x006F8960
bool TechnoClass::Evaluate_Cell(ThreatType method, int mask, Cell const & cell, int range, TechnoClass const ** object, int & value, int zone) const
{
	*object = NULL;
	value = 0;

	CellClass * cellptr = &Map[cell];

	if (zone != -1 && Map.Get_Cell_Zone(&cell, TClass->MZone, true) != zone) {
		return(false);
	}

	ObjectClass const * tentative = cellptr->Cell_Occupier(true);
	TechnoClass * tech = NULL;
	if (tentative == NULL) {
		tentative = cellptr->Cell_Occupier(false);
	}

	bool controlled = false;
	HouseClass * controller = NULL;
	if (Transporter != NULL && Transporter->TClass->OpenTopped) {
		if (Transporter->MindControlledBy != NULL) {
			controller = Transporter->MindControlledBy->House;
			controlled = true;
		}
	}

	while (tentative != NULL) {
		if (tentative != this) {
			tech = (TechnoClass *)As_Techno(tentative);
			if (tech) {
				if (Combat_Damage() < 0) {
					if (tech->HealthRatio < Rule->ConditionGreen && House->Is_Ally(tech)) break;
				} else {
					if ((!House->Is_Ally(tech) && !controlled)
						|| TClass->AttackFriendlies
						|| Berzerk
						|| (controlled && controller != NULL && controller->Is_Ally(tech))
						|| (RTTI == RTTI_INFANTRY
							&& (((InfantryClass *)this)->IsBerzerk
							|| (((InfantryClass *)this)->Class->IsEngineer
								&& CurrentMission == MISSION_GUARD_AREA
								&& tech->HealthRatio <= Rule->ConditionRed
								&& tech->RTTI == RTTI_BUILDING
								&& ((BuildingClass *)tech)->Class->Cost_Of(tech->House) > 0)))) {
						break;
					}
				}
			}
		}
		tentative = tentative->Next;
	}

	if (tech == NULL) {
		return(false);
	}
	*object = tech;

	bool result = false;
	if (!House->Is_Ally(tech) || Combat_Damage() < 0
		|| (!House->Is_Human_Player() && this != NULL && RTTI == RTTI_INFANTRY
			&& ((InfantryClass *)((RTTI == RTTI_INFANTRY) ? this : NULL))->Class->IsEngineer)
		|| TClass->AttackFriendlies || Berzerk || controlled) {
		result = Evaluate_Object(method, mask, range, tech, value, -1, COORD_NONE);
	}
	return(result);
}

// FUNCTION: GAMEMD 0x006F8C10
int TechnoClass::Evaluate_Just_Cell(Cell const & cell) const
{
	if (House->Is_Human_Player()) {
		return(0);
	}

	if (!Rule->Diff[House->Difficulty].IsWallDestroyer) {
		return(0);
	}

	CellClass const * cellptr = &Map[cell];
	if (cellptr->Overlay == OVERLAY_NONE || !OverlayTypes[cellptr->Overlay]->IsWall) {
		return(0);
	}

	int primary = What_Weapon_Should_I_Use(&Map[cell]);
	if (!In_Range(cell, primary)) {
		return(0);
	}

	WeaponDataStruct const * data = GetTurretWeapon();
	if (data == NULL || data->Weapon == NULL || data->Weapon->WarheadPtr == NULL) {
		return(0);
	}

	if (data->Weapon->Bullet != NULL && !data->Weapon->Bullet->IsAntiGround) {
		return(0);
	}

	if (!data->Weapon->WarheadPtr->IsWallDestroyer) {
		return(0);
	}

	if (cellptr->Owner == HOUSE_NONE || House->Is_Ally(Houses[cellptr->Owner])) {
		return(0);
	}

	return(Weapon_Range(0) - Distance(cell));
}

// FUNCTION: GAMEMD 0x006F8DF0
AbstractClass * TechnoClass::Greatest_Threat(ThreatType method, Coord const & coord, bool onlyenemy) const
{
	ObjectClass const * bestobject = NULL;
	int bestval = -1;
	int zone = -1;

	TargetScan++;

	if (Techno_Type_Class()->IsNoAutoFire && House->Is_Human_Player()) {
		return(NULL);
	}

	if (!(method & THREAT_RANGE) && RTTI != RTTI_BUILDING && RTTI != RTTI_AIRCRAFT) {
		zone = Map.Get_Cell_Zone(&Center_Coord().As_Cell(), Techno_Type_Class()->MZone, true);
	}

	if (RTTI == RTTI_INFANTRY) {
		if (Combat_Damage(-1) < 0) {
			method = ThreatType(THREAT_INFANTRY|THREAT_ALLIES|(method & (THREAT_RANGE|THREAT_AREA)));
		} else if (((InfantryClass const *)this)->Class->IsEngineer) {
			method = ThreatType(method & ~(THREAT_INFANTRY|THREAT_VEHICLES));
		}
	} else if (RTTI == RTTI_UNIT) {
		if (Combat_Damage(-1) < 0) {
			method = ThreatType(THREAT_VEHICLES|THREAT_ALLIES|(method & (THREAT_RANGE|THREAT_AREA)));
		}
	}

	int mask = 0;
	if (method & THREAT_CIVILIANS) {
		mask |= ((1 << RTTI_BUILDING)|(1 << RTTI_INFANTRY)|(1 << RTTI_UNIT));
	}
	if (method & THREAT_AIR) {
		mask |= (1 << RTTI_AIRCRAFT);
	}
	if (method & (THREAT_CAPTURE|THREAT_BUILDINGS|THREAT_TIBERIUM|THREAT_POWER|THREAT_FACTORIES|THREAT_BASE_DEFENSE|THREAT_OCCUPIABLE_BUILDINGS|THREAT_TECH_BUILDINGS)) {
		mask |= (1 << RTTI_BUILDING);
	}
	if (method & THREAT_INFANTRY) {
		mask |= (1 << RTTI_INFANTRY);
	}
	if (method & (THREAT_VEHICLES|THREAT_TIBERIUM)) {
		mask |= (1 << RTTI_UNIT);
	}

	if (Techno_Type_Class()->DistributedFire) {
		CurrentTargets.Clear();
		CurrentTargetThreatValues.Clear();
	}

	bool controlled = false;
	if (Transporter != NULL && Transporter->Techno_Type_Class()->OpenTopped && Transporter->MindControlledBy != NULL) {
		controlled = true;
	}

	if (method & (THREAT_AREA|THREAT_RANGE)) {
		int range = 0;
		if (method & THREAT_RANGE) {
			range = Threat_Range(0);
		} else if (method & THREAT_AREA) {
			if (CurrentMission == MISSION_PATROL) {
				range = Threat_Range(2);
			} else {
				range = Threat_Range(1);
			}
		}

		if (Combat_Damage(-1) < 0 && CurrentMission == MISSION_GUARD) {
			range = CELL_LEPTON * 2;
		}

		int crange = range / CELL_LEPTON;
		if (range == 0) {
			if (Has_Turret_Weapons() && !Techno_Type_Class()->IsGattling) {
				crange = Weapon_Range(CurrentWeaponNumber) / CELL_LEPTON;
			} else if (Techno_Type_Class()->Underwater && Techno_Type_Class()->Organic && Techno_Type_Class()->IsSelfHealing) {
				crange = Techno_Type_Class()->ThreatRange / CELL_LEPTON;
			} else {
				crange = MAX(Weapon_Range(0), Weapon_Range(1)) / CELL_LEPTON;
			}
			crange = crange + Techno_Type_Class()->AirRangeBonus / CELL_LEPTON + 1;
		}
		Cell cell = coord.As_Cell();

		if (CanOccupyFire()) {
			crange = GetOccupyRangeBonus() + Rule->OccupyWeaponRange + 1;
		}

		if (method & THREAT_AIR) {
			int _mask = mask|(1 << RTTI_INFANTRY)|(1 << RTTI_UNIT);
			AircraftTracker.FillCurrentVector(&Map[cell], crange);
			FootClass * object;
			while ((object = AircraftTracker.Get()) != NULL) {
				int value = 0;
				if ((!House->Is_Ally(object) || Techno_Type_Class()->AttackFriendlies || Berzerk || controlled) &&
					(!(method & THREAT_ALLIES) || House->Is_Ally(object->House)) && object->IsDown &&
					object->In_Which_Layer() != LAYER_GROUND && (!onlyenemy || object->House->HeapID == House->Enemy) &&
					Evaluate_Object(method, _mask, range, object, value, -1, COORD_NONE)) {

					if (Techno_Type_Class()->DistributedFire) {
						CurrentTargets.Add(object);
						CurrentTargetThreatValues.Add(value);
					}
					if (value > bestval) {
						bestobject = object;
						bestval = value;
					}
				}
			}
		}

		if (method & THREAT_VEHICLES) {
			mask |= (1 << RTTI_AIRCRAFT);
		}

		if (!(method ^ (THREAT_RANGE|THREAT_AIR))) {
			return((ObjectClass *)bestobject);
		}

		Cell bestcell(0, 0);
		int bestcellvalue = 0;
		int value;

		for (int radius = 0; radius < crange; radius++) {
			TechnoClass const * object;
			for (int x = -radius; x <= radius; x++) {
				Cell newcell = cell + Cell(x, -radius);
				if (Map.In_Radar(newcell)) {
					if (Evaluate_Cell(method, mask, newcell, range, &object, value, zone) && object != NULL &&
						(!onlyenemy || object->House->HeapID == House->Enemy) &&
						(!(method & THREAT_ALLIES) || House->Is_Ally(object->House))) {
						if (Techno_Type_Class()->DistributedFire) {
							CurrentTargets.Add((AbstractClass *)object);
							CurrentTargetThreatValues.Add(value);
						}
						if (bestval < value) {
							bestobject = object;
							bestval = value;
						}
					}
					if (bestobject == NULL) {
						value = Evaluate_Just_Cell(newcell);
						if (bestcellvalue < value) {
							bestcellvalue = value;
							bestcell = newcell;
						}
					}
				}

				newcell = cell + Cell(x, radius);
				if (Map.In_Radar(newcell)) {
					if (Evaluate_Cell(method, mask, newcell, range, &object, value, zone) && object != NULL &&
						(!onlyenemy || object->House->HeapID == House->Enemy) &&
						(!(method & THREAT_ALLIES) || House->Is_Ally(object->House))) {
						if (Techno_Type_Class()->DistributedFire) {
							CurrentTargets.Add((AbstractClass *)object);
							CurrentTargetThreatValues.Add(value);
						}
						if (bestval < value) {
							bestobject = object;
							bestval = value;
						}
					}
					if (bestobject == NULL) {
						value = Evaluate_Just_Cell(newcell);
						if (bestcellvalue < value) {
							bestcellvalue = value;
							bestcell = newcell;
						}
					}
				}
			}

			for (int y = -(radius-1); y < radius; y++) {
				Cell newcell = cell + Cell(-radius, y);
				if (Map.In_Radar(newcell)) {
					if (Evaluate_Cell(method, mask, newcell, range, &object, value, zone) && object != NULL &&
						(!onlyenemy || object->House->HeapID == House->Enemy) &&
						(!(method & THREAT_ALLIES) || House->Is_Ally(object->House))) {
						if (Techno_Type_Class()->DistributedFire) {
							CurrentTargets.Add((AbstractClass *)object);
							CurrentTargetThreatValues.Add(value);
						}
						if (bestval < value) {
							bestobject = object;
							bestval = value;
						}
					}
					if (bestobject == NULL) {
						value = Evaluate_Just_Cell(newcell);
						if (bestcellvalue < value) {
							bestcellvalue = value;
							bestcell = newcell;
						}
					}
				}

				newcell = cell + Cell(radius, y);
				if (Map.In_Radar(newcell)) {
					if (Evaluate_Cell(method, mask, newcell, range, &object, value, zone) && object != NULL &&
						(!onlyenemy || object->House->HeapID == House->Enemy) &&
						(!(method & THREAT_ALLIES) || House->Is_Ally(object->House))) {
						if (Techno_Type_Class()->DistributedFire) {
							CurrentTargets.Add((AbstractClass *)object);
							CurrentTargetThreatValues.Add(value);
						}
						if (bestval < value) {
							bestobject = object;
							bestval = value;
						}
					}
					if (bestobject == NULL) {
						value = Evaluate_Just_Cell(newcell);
						if (bestcellvalue < value) {
							bestcellvalue = value;
							bestcell = newcell;
						}
					}
				}
			}

			if (bestobject != NULL) {
				if (radius == crange / 4) {
					return((ObjectClass *)bestobject);
				}
				if (radius == crange / 2) {
					return((ObjectClass *)bestobject);
				}
			}
			if (bestcell != CELL_NONE) {
				return(&Map[bestcell]);
			}
		}

	} else {
		int index;
		if (mask & (1 << RTTI_AIRCRAFT)) {
			for (index = 0; index < Aircraft.Count(); index++) {
				TechnoClass * object = Aircraft[index];
				int value = 0;
				if ((!House->Is_Ally(object) || Techno_Type_Class()->AttackFriendlies || Berzerk || controlled) &&
					(!onlyenemy || object->House->HeapID == House->Enemy) &&
					(!(method & THREAT_ALLIES) || House->Is_Ally(object->House)) &&
					Evaluate_Object(method, mask, -1, object, value, -1, COORD_NONE)) {
					if (value > bestval) {
						bestobject = object;
						bestval = value;
					}
				}
			}
		}

		if (method & THREAT_VEHICLES) {
			mask |= (1 << RTTI_AIRCRAFT);
		}

		for (index = 0; index < Technos.Count(); index++) {
			TechnoClass * object = Technos[index];
			int value = 0;
			if ((!House->Is_Ally(object) || Combat_Damage(-1) < 0 ||
				(!House->Is_Human_Player() && this != NULL && RTTI == RTTI_INFANTRY && ((InfantryClass const *)((RTTI == RTTI_INFANTRY) ? this : NULL))->Class->IsEngineer) ||
				Techno_Type_Class()->AttackFriendlies || Berzerk || controlled) &&
				object->Layer == LAYER_GROUND &&
				(!onlyenemy || object->House->HeapID == House->Enemy) &&
				(!(method & THREAT_ALLIES) || House->Is_Ally(object->House)) &&
				Evaluate_Object(method, mask, -1, object, value, zone, coord)) {
				if (value > bestval) {
					bestobject = object;
					bestval = value;
				}
			}
		}
	}

	return((ObjectClass *)bestobject);
}

// FUNCTION: GAMEMD 0x006F9DB0
HousesType TechnoClass::Owner(void) const
{
	return(House->HeapID);
}

// FUNCTION: GAMEMD 0x006F9DC0
HouseClass * TechnoClass::Owner_HouseClass(void) const
{
	return(House);
}

// FUNCTION: GAMEMD 0x006F9DD0
void TechnoClass::Clicked_As_Target(int count)
{
	if (!IsDisguisedAs(PlayerPtr) || GetDisguiseHouse(true)) {
		FlashCount = count;
	}
}

// FUNCTION: GAMEMD 0x006F9E10
bool TechnoClass::Is_Voxel_Loaded(void) const
{
	if (TClass->Voxel.VoxLib == NULL) {
		return(false);
	}
	if (TClass->Voxel.VoxLib->Load_Failed()) {
		return(false);
	}
	return(true);
}

AudioEvent * __fastcall Voc_Update_At(Coord const & coord, AudioController * controller);

// FUNCTION: GAMEMD 0x006F9E50
void TechnoClass::AI(void)
{
	if (IsMouseHovering) {
		IsMouseHovering = false;
	}
	if (Techno_Type_Class()->IsGattling) {
		Voc_Update_At(PositionCoord, &GattlingSoundController);
	}
	Update_Iron_Tint();
	Update_Airstrike_Tint();
	if (QueuedVoiceIndex != -1) {
		if (!QueuedVoiceSoundController.GetEvent()) {
			PlayingVoiceIndex = QueuedVoiceIndex;
			VocClass::PlayGlobal(PlayingVoiceIndex, 1.0f, AUDIO_PAN_CENTER, &QueuedVoiceSoundController);
			QueuedVoiceIndex = -1;
		} else if (PlayingVoiceIndex == QueuedVoiceIndex) {
			QueuedVoiceIndex = -1;
		}
	}
	if (Berzerk && --BerzerkDurationLeft <= 0) {
		Berzerk = false;
		BerzerkDurationLeft = 0;
		Assign_Target(NULL);
		if (House->IsHuman) {
			QueueMission(MISSION_GUARD, false);
		} else {
			QueueMission(MISSION_HUNT, false);
		}
	}
	if (EstimatedHealth > Strength) {
		EstimatedHealth = Strength;
	}
	if ((Frame & 4) && EstimatedHealth < Strength) {
		if (EstimatedHealth + 30 < 0) {
			EstimatedHealth = -30;
		}
		++EstimatedHealth;
	}
	if (Techno_Type_Class()->IsTurretEquipped) {
		if (TurretIsRotating) {
			if (IsTurretRotateSoundPlaying) {
				TurretRotateSoundController.Stop();
				VocClass::PlayAt(Techno_Type_Class()->TurretRotateSound, PositionCoord,
								 &TurretRotateSoundController);
				IsTurretRotateSoundPlaying = false;
			}
		} else {
			TurretRotateSoundController.EndLooping();
			IsTurretRotateSoundPlaying = true;
		}
		Voc_Update_At(PositionCoord, &TurretRotateSoundController);
	}
	if (CurrentRanking != Veterancy.Remaining_Levels()) {
		if (CurrentRanking != -1) {
			if (Veterancy.Remaining_Levels() == 0) {
				if (House->Is_Player_Control()) {
					VocClass::PlayAt(Rule->UpgradeEliteSound, PositionCoord);
					VoxClass::Play("EVA_UnitPromoted");
				}
				FlashCount = Rule->EliteFlashTimer;
			} else if (Veterancy.Remaining_Levels() == 1 && House->Is_Player_Control()) {
				VocClass::PlayAt(Rule->UpgradeVeteranSound, PositionCoord);
				VoxClass::Play("EVA_UnitPromoted");
			}
		}
		CurrentRanking = Veterancy.Remaining_Levels();
	}
	if (DrainingMe && Techno_Type_Class()->ResourceDestination && Frame % Rule->DrainMoneyFrameDelay == 0) {
		int amount = Rule->DrainMoneyAmount;
		if (House->Available_Money() < amount) {
			amount = House->Available_Money();
		}
		House->Spend_Money(amount);
		DrainingMe->House->Refund_Money(amount);
	}
	if (DrainTarget && DrainTarget->House->Is_Ally(this)) {
		if (DrainAnim) {
			DrainAnim->Delete_Me();
			DrainAnim = NULL;
		}
		if (DrainTarget) {
			DrainTarget->DrainingMe = NULL;
			if (DrainTarget->House) {
				DrainTarget->House->RecalcPower = true;
			}
			DrainTarget = NULL;
		}
	}

	if (Is_Voxel_Loaded()) {
		Rocking_AI();
		if (!IsActive) {
			return;
		}
	}

	Rect rect;
	Point2D point;
	Cell cell = Center_Coord().As_Cell();
	CellClass & cover = Map[cell];
	if (Techno_Type_Class()->CanBeHidden && cover.Is_Covered_By_Building() && !Is_Target_Aircraft(this)) {
		Draw_Behind_Marker(point, rect);
	} else if (BehindAnim) {
		if (RTTI != RTTI_BUILDING) {
			// The type lookup also occurs on the cleanup path.
			Techno_Type_Class();
		}
		BehindAnim->Delete_Me();
		BehindAnim = NULL;
	}
	bool use_controller = false;
	HouseClass * controller = NULL;
	if (Transporter && Transporter->Techno_Type_Class()->OpenTopped && Transporter->MindControlledBy) {
		controller = Transporter->MindControlledBy->House;
		use_controller = true;
	}
	if (((!use_controller && !House->Is_Human_Player()) || (use_controller && !controller->Is_Human_Player())) &&
		TarCom &&
		((!use_controller && House->Is_Ally(TarCom)) ||
		 (use_controller && controller->Is_Ally(TarCom)))) {
		bool infantry = RTTI == RTTI_INFANTRY;
		bool building = TarCom->Fetch_RTTI() == RTTI_BUILDING;
		bool occupy = infantry && building && ((BuildingClass *)TarCom)->CanBeOccupiedBy((InfantryClass *)this);
		bool engineer = infantry && ((InfantryClass *)this)->Class->IsEngineer;
		bool assault = Get_Class_Weapon_Data(1)->Weapon &&
					   Get_Class_Weapon_Data(1)->Weapon->WarheadPtr->ElectricAssault && building &&
					   ((BuildingClass *)TarCom)->Class->Overpowerable;
		if (!engineer && !assault && !occupy && !Berzerk) {
			Assign_Target(NULL);
		}
	}
	if (TarCom && Frame % 16 == 0 && CurrentMission != MISSION_CAPTURE && CurrentMission != MISSION_SABOTAGE) {
		int error = GetFireErrorWithoutRange(TarCom, What_Weapon_Should_I_Use(TarCom));
		if (error == FIRE_ILLEGAL || error == FIRE_CANT) {
			Assign_Target(NULL);
		}
	}

	if (Techno_Type_Class()->TurretRecoil) {
		TurretRecoil.Update();
		BarrelRecoil.Update();
	}

	if (Techno_Type_Class()->IsChargeTurret && Has_Turret_Weapons() &&
		!Techno_Type_Class()->IsGattling) {
		int n = 0;
		if (ChargeTurretDelay > 0) {
			n = Techno_Type_Class()->TurretCount * Arm.Value() / ChargeTurretDelay;
			if (n >= Techno_Type_Class()->TurretCount) {
				n = Techno_Type_Class()->TurretCount - 1;
			} else if (n < 0) {
				n = 0;
			}
		}
		CurrentTurretNumber = n;
	}
	Door.AI();
	if (UnusedCooldown) {
		--UnusedCooldown;
	}
	if (TarCom && ShouldLoseTargetNow && Is_Passive_Mission()) {
		Assign_Target(NULL);
	}
	++MissionAccumulateTime;
	MissionClass::AI();
	if (TargetingTimer.Value() == 0) {
		if (MegaMissionIsAttackMove()) {
			UpdateAttackMove();
		} else if (Is_Moving_Guarding_Or_Harvesting()) {
			Scan_For_Target();
		}
	}
	if (AttachedBomb && !IsInLimbo && AttachedBomb->Time_To_Explode()) {
		AttachedBomb->Detonate();
	}
	if (SlaveManager) {
		SlaveManager->AI();
	}
	if (CaptureManager) {
		CaptureManager->HandleOverload();
	}
	if (!IsActive) {
		return;
	}

	if (Should_Self_Heal_Now()) {
		Strength++;
		if (HealthRatio > Rule->ConditionYellow || HeightAGL < -10) {
			if (ParticleSystems[ATTACHED_PARTICLE_DAMAGE] != NULL) {
				ParticleSystems[ATTACHED_PARTICLE_DAMAGE]->Delete_Me();
			}
		}
	}

	bool skip_self_heal = false;
	if (Strength >= Techno_Type_Class()->MaxStrength) {
		skip_self_heal = true;
	}
	if (Strength == 0) {
		skip_self_heal = true;
	}
	if (RTTI == RTTI_UNIT && !Techno_Type_Class()->Organic && !skip_self_heal) {
		if (Frame % Rule->SelfHealUnitFrames == 0 && House->Has_Unit_Self_Heal()) {
			Strength += (House->GetUnitSelfHealStep() < Techno_Type_Class()->MaxStrength - Strength
							 ? House->GetUnitSelfHealStep()
							 : Techno_Type_Class()->MaxStrength - Strength);
			if ((HealthRatio > Rule->ConditionYellow || HeightAGL < -10) &&
				ParticleSystems[ATTACHED_PARTICLE_DAMAGE]) {
				ParticleSystems[ATTACHED_PARTICLE_DAMAGE]->Delete_Me();
			}
		}
	} else if ((RTTI == RTTI_INFANTRY || (RTTI == RTTI_UNIT && Techno_Type_Class()->Organic)) && !skip_self_heal &&
			   Frame % Rule->SelfHealInfantryFrames == 0 && House->Has_Infantry_Self_Heal()) {
		Strength += (House->GetInfSelfHealStep() < Techno_Type_Class()->MaxStrength - Strength
						 ? House->GetInfSelfHealStep()
						 : Techno_Type_Class()->MaxStrength - Strength);
	}
	Cloaking_AI();
	if (SpawnManager) {
		SpawnManager->AI();
	}

	if (Cloak == UNCLOAKED) {
		if (Map[Center_Coord()].Is_Cloaked(House->HeapID)) {
			Try_To_Cloak();
		}
	}

	if (Cloak == CLOAKED) {
		if (!Map[Center_Coord()].Is_Cloaked(House->HeapID)) {
			Try_To_Cloak();
		}
	}

	if (Session.Type == GAME_NORMAL && !House->Is_Player_Control() && TarCom && !House->Is_Ally(TarCom) &&
		Combat_Damage() < 0) {
		Assign_Target(NULL);
	}
	if (TarCom != NULL && Session.Type != GAME_NORMAL && House->IsHuman) {
		if (Combat_Damage() < 0 && !House->Is_Ally(TarCom)) {
			Assign_Target(NULL);
		}
	}

	if (TarCom != NULL && TarCom->RTTI == RTTI_AIRCRAFT) {
		AircraftClass * tarcom = (AircraftClass *)TarCom;
		if (RTTI == RTTI_UNIT && Combat_Damage() < 0 &&
			(tarcom->HeightAGL > 0 || Map[tarcom->Get_Coord()].Cell_Building() != NULL)) {
			Assign_Target(NULL);
		}
	}

	if (RTTI != RTTI_AIRCRAFT && TarCom != NULL && !Is_In_Team()) {
		FootClass * foot = NULL;
		if (Is_Foot()) {
			foot = (FootClass *)this;
		}
		if (foot == NULL || foot->NavCom == NULL) {
			if (!Is_In_Same_Zone_As((ObjectClass *)TarCom) || InOpenToppedTransport) {
				if (Is_Foot()) {
					foot->Approach_Target();
				}
				if (foot == NULL || foot->NavCom == NULL) {
					int primary = What_Weapon_Should_I_Use(TarCom);
					if (!In_Range(TarCom, primary)) {
						Assign_Target(NULL);
					}
				}
			}
		}
	}

	if (RTTI != RTTI_BUILDING) {
		Graphic_Logic();
	}

	unsigned int oldflash = FlashCount;
	bool was_flash_on = ((oldflash / 2) % 2) == 1;

	if (Process()) {
		Mark(MARK_CHANGE);
	}

	if (oldflash != 0 && oldflash != FlashCount && RTTI == RTTI_BUILDING) {
		if (was_flash_on != (((FlashCount / 2) % 2) == 1)) {
			TacticalMap->Register_Dirty_Area(Get_Render_Rect(), false);
			((BuildingClass *)this)->Update_Anim_Appearance();
		}
	}

	TechnoTypeClass const * tclass = TClass;
	if (tclass->IsDamageSparks && HealthRatio < Rule->ConditionYellow && HeightAGL > -10) {
		DynamicVectorClass<ParticleSystemTypeClass const *> sparks;
		for (int i = 0; i < tclass->DamageParticleSystems.Count(); i++) {
			if (tclass->DamageParticleSystems[i]->BehavesLike == PSYS_BEHAVIOR_SPARK) {
				sparks.Add(tclass->DamageParticleSystems[i]);
			}
		}

		if (ParticleSystems[ATTACHED_PARTICLE_SPARK] == NULL && sparks.Count() > 0) {
			double probability = HealthRatio < Rule->ConditionRed ? Rule->ConditionRedSparkingProbability
																  : Rule->ConditionYellowSparkingProbability;
			if (Random_Double(0.0, 1.0) < probability) {
				ParticleSystems[ATTACHED_PARTICLE_SPARK] = new ParticleSystemClass(
					sparks[Random_Pick(0, sparks.Count() - 1)], Coord(Techno_Type_Class()->GetParticleSysOffset() + Center_Coord()), NULL, this);
			}
		}
	}

	Update_Radar_Position();

	if ((int)StunDuration > 0) {
		StunDuration--;
		if (StunDuration == 0) {
			if (RTTI == RTTI_BUILDING) {
				BuildingClass * building = (BuildingClass *)this;
				if (building != NULL && !building->Class->IsInvisibleInGame) {
					building->Power_On();
					if (building->Class->IsRadar) {
						building->House->RecalcRadar = true;
					}
				}
			} else if (Is_Foot()) {
				FootClass * foot = (FootClass *)this;
				if (foot->Locomotion != NULL) {
					foot->Locomotion->Power_On();
				}
				for (int i = 0; i < Anims.Count(); i++) {
					AnimClass * anim = Anims[i];
					if (anim != NULL && anim->OwnerObject == this && anim->Type == Rule->EMPulseSparkles) {
						anim->Loops = 0;
					}
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006FB010
void TechnoClass::Reload(void)
{
	int max = TClass->MaxAmmo;
	if (max != -1 && Ammo < max) {
		if (ReloadTimer == 0) {
			Ammo++;
			Mark(MARK_CHANGE);
			StartReloading();
		}
	}
}

// FUNCTION: GAMEMD 0x006FB080
void TechnoClass::StartReloading(void)
{
	int max = TClass->MaxAmmo;
	if (Ammo < max) {
		if (Ammo == 0 && TClass->EmptyReload != -1) {
			ReloadTimer = TClass->EmptyReload;
			return;
		}
		int steps = (TClass->PipWrap == 0) ? 1 : Ammo / TClass->PipWrap;
		int delay = TClass->ReloadIncrement * steps * steps;
		ReloadTimer = TClass->Reload + delay;
	}
}

// FUNCTION: GAMEMD 0x006FB170
void TechnoClass::CreateGap(void)
{
	if (PlayerPtr != NULL && !GeneratingGap && IsPowerOnline()) {
		if (GapRadius == 0) {
			GapRadius = TClass->GapRadiusInCells;
		}
		GeneratingGap = true;

		Coord coord = Position;
		coord.X += (Tactical::Z_Lepton_To_Pixel(coord.Z) / -ISO_TILE_PIXEL_H) * CELL_LEPTON_W;
		coord.Y += (Tactical::Z_Lepton_To_Pixel(coord.Z) / -ISO_TILE_PIXEL_H) * CELL_LEPTON_H;
		Cell center = coord.As_Cell();

		int radius = GapRadius;
		for (int dx = -2 - radius; dx < radius + 2; dx++) {
			for (int dy = -2 - radius; dy < radius + 2; dy++) {
				if (dx * dx + dy * dy < (radius + 1) * (radius + 1)) {
					Cell cell = center + Cell(dx, dy);
					if (!Owner_HouseClass()->Is_Player_Control() && !House->Is_Ally(PlayerPtr) && !PlayerPtr->IsDefeated) {
						if (Map[cell].ShroudCounter != 1) {
							if (Map[cell].ShroudCounter >= 0) {
								++Map[cell].ShroudCounter;
							}
						}
						++Map[cell].GapsCoveringThisCell;
						if (Map[cell].ShroudCounter >= 1) {
							Map[cell].IsVisible = false;
							Map[cell].IsMapped = false;
						}
					}
					if (Owner_HouseClass()->Is_Player_Control() || House->Is_Ally(PlayerPtr) || PlayerPtr->IsDefeated) {
						++Map[cell].AlliedGapsCoveringThisCell;
					}
				}
			}
		}

		if (PlayerPtr != NULL) {
			PlayerPtr->IsVisionary = false;
		}
		Map.Complete_Radar_Refresh();
		Map.Flag_To_Redraw(GS_REDRAW_ALL);
	}
}

// FUNCTION: GAMEMD 0x006FB470
void TechnoClass::DestroyGap(void)
{
	if (PlayerPtr != NULL && GeneratingGap) {
		if (GapRadius == 0) {
			GapRadius = TClass->GapRadiusInCells;
		}
		GeneratingGap = false;

		Coord coord = Position;
		coord.X += (Tactical::Z_Lepton_To_Pixel(coord.Z) / -ISO_TILE_PIXEL_H) * CELL_LEPTON_W;
		coord.Y += (Tactical::Z_Lepton_To_Pixel(coord.Z) / -ISO_TILE_PIXEL_H) * CELL_LEPTON_H;
		Cell center = coord.As_Cell();

		int radius = GapRadius;
		for (int dx = -2 - radius; dx < radius + 2; dx++) {
			for (int dy = -2 - radius; dy < radius + 2; dy++) {
				if (dx * dx + dy * dy < (radius + 1) * (radius + 1)) {
					Cell cell = center + Cell(dx, dy);
					if (!Owner_HouseClass()->Is_Player_Control() && !House->Is_Ally(PlayerPtr) && !PlayerPtr->IsDefeated) {
						--Map[cell].GapsCoveringThisCell;
						if (PlayerPtr->SpySatActive && Map[cell].GapsCoveringThisCell <= 0) {
							--Map[cell].ShroudCounter;
							if (Map[cell].ShroudCounter <= 0) {
								Map[cell].IsMapped = true;
								Map[cell].IsVisible = true;
							}
						}
					}
					if (Owner_HouseClass()->Is_Player_Control() || House->Is_Ally(PlayerPtr) || PlayerPtr->IsDefeated) {
						--Map[cell].AlliedGapsCoveringThisCell;
					}
				}
			}
		}

		if (PlayerPtr != NULL) {
			PlayerPtr->IsVisionary = false;
		}
		Map.Complete_Radar_Refresh();
		Map.Flag_To_Redraw(GS_REDRAW_ALL);
	}
}

static inline Rect Moved_Rect(Rect const & rect, Point2D const & point)
{
	return(Rect(rect.Top_Left() + point, rect.Width, rect.Height));
}

static inline bool Overlay_Is_Rock(int overlay)
{
	OverlayTypeClass *otype = OverlayTypes[overlay];
	return otype->IsARock;
}

// FUNCTION: GAMEMD 0x006FB740
void TechnoClass::Cloaking_AI(bool)
{
	if (Cloak == UNCLOAKED) {
		if ((Is_Allowed_To_Recloak() && !Is_Immobilized()) || Has_Ability(ABILITY_CLOAK)) {
			RadioClass * radio = Radio_Link(0);
			if (radio == NULL || !(radio->Fetch_RTTI() == RTTI_BUILDING && ((BuildingClass *)radio)->Class->IsWeaponsFactory)) {
				CloakingDevice.Graphic_Logic();
				if (Is_Ready_To_Cloak()) {
					if (HealthRatio > Rule->ConditionRed) {
						Do_Cloak();
					} else {
						if (Scen->RandomNumber(0, 99) < 4) {
							Do_Cloak();
						}
					}
				}
			}
		}
	} else {
		CloakingDevice.Graphic_Logic();
		if (CloakingDevice.Fetch_Stage() < 0) {
			CloakingDevice.Set_Stage(0);
		}
		switch (Cloak) {
			case UNCLOAKING:
			{
				Mark(MARK_CHANGE);
				switch (Visual_Character(true)) {
					case VISUAL_NORMAL:
						CloakingDevice.Set_Rate(0);
						CloakingDevice.Set_Stage(0);
						Cloak = UNCLOAKED;
						CloakDelay = Rule->CloakDelay * TICKS_PER_MINUTE;
						Mark(MARK_CHANGE);
						break;

					case VISUAL_INDISTINCT:
						if (Is_Ready_To_Cloak()) {
							Do_Cloak(true);
						}
				}
				break;
			}
			case CLOAKING:
				Mark(MARK_CHANGE);
				if (!CloakingDevice.Fetch_Rate()) {
					CloakingDevice.Set_Rate(1);
				}
				switch (Visual_Character(true)) {
					case VISUAL_DARKEN:
						if (HealthRatio <= Rule->ConditionRed && Scen->RandomNumber(0, 99) < 10) {
							Do_Uncloak(true);
						}
						break;
					case VISUAL_SHADOWY:
					case VISUAL_HIDDEN:
						Cloak = CLOAKED;
						CloakingDevice.Set_Rate(0);
						CloakingDevice.Set_Stage(0);
						Mark(MARK_CHANGE);
						if (RTTI == RTTI_UNIT && ((UnitClass *)this)->Flagged != HOUSE_NONE) {
							Do_Shimmer();
						} else {
							int i;
							DynamicVectorClass<TechnoClass *> targeting_me;
							for (i = Technos.Count() - 1; i >= 0; i--) {
								TechnoClass * tech = Technos[i];
								if (tech->TarCom == this) {
									if (Map[Center_Coord()].Is_Sensed(tech->House->HeapID) || tech->House == House) {
										targeting_me.Add(tech);
									}
								}
							}
							Detach_All(false);
							for (i = targeting_me.Count() - 1; i >= 0; i--) {
								targeting_me[i]->Assign_Target(this);
							}
						}
						if (RTTI == RTTI_UNIT && !House->Is_Human_Player()) {
							Scatter(COORD_NONE, true);
						}
						break;
				}
				break;
			case CLOAKED:
				if (Should_Uncloak()) {
					Do_Uncloak();
				}
				break;
		}
	}
}

// FUNCTION: GAMEMD 0x006FBC90
bool TechnoClass::Should_Uncloak(void) const
{
	if (!(Is_Allowed_To_Recloak() || IsCloakable) || Is_Immobilized()) {
		if (Has_Ability(ABILITY_CLOAK)) {
			return(false);
		}
		if (!Map[Center_Coord().As_Cell()].Is_Cloaked(House->HeapID)) {
			return(true);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006FBDC0
bool TechnoClass::Is_Ready_To_Cloak(void) const
{
	if (!Is_Allowed_To_Recloak() && !Has_Ability(ABILITY_CLOAK)) {
		if (!Map[Center_Coord().As_Cell()].Is_Cloaked(House->HeapID) && !IsCloakable) {
			return(false);
		}
	}

	if (Cloak == CLOAKED) {
		return(false);
	}

	if (Arm != 0) {
		return(false);
	}

	if (TarCom != NULL && IsCloseEnoughToAttack(TarCom)) {
		return(false);
	}

	if (RTTI != RTTI_BUILDING && CloakingDevice.Fetch_Stage() != 0) {
		return(false);
	}

	if (CloakDelay != 0) {
		return(false);
	}

	FootClass * foot = (FootClass *)this;
	if (LocomotorSource != NULL && foot != NULL && (AbstractFlags & ABSTRACT_FOOT) && foot->IsAttackedByLocomotor) {
		return(false);
	}

	bool grounded = Get_Height_AGL() <= 0;
	return(grounded);
}


void Planning_Select_Members(TechnoClass * techno);

// FUNCTION: GAMEMD 0x006FBFA0
bool TechnoClass::Select(void)
{
	if (!IsDiscoveredByPlayer && !House->Is_Player_Control() && MainWindow) {
		return(false);
	}

	if (BASECLASS::Select()) {
		if (Tag != NULL) {
			Tag->Spring(TEVENT_SELECTED, this);
		}
		if (House->Is_Player_Control() || House->Class->IsMultiplayPassive) {
			if (AllowVoice) {
				Response_Select();
			}
		}
		Planning_Select_Members(this);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006FC030
bool TechnoClass::CanBeSelectedNow(void) const
{
	if (SlaveOwner != NULL) {
		return(false);
	}
	if (Deactivated) {
		return(false);
	}
	if (BunkerLinkedItem != NULL) {
		return(false);
	}
	if (IsTethered) {
		if (Get_Cell_Ptr()->Cell_Building() != NULL) {
			return(false);
		}
	}
	return(ObjectClass::CanBeSelectedNow());
}

// FUNCTION: GAMEMD 0x006FC090
int TechnoClass::GetFireErrorWithoutRange(AbstractClass * target, int which) const
{
	return(Can_Fire(target, which, false));
}

#include "temporal.h"

// FUNCTION: GAMEMD 0x006FC0B0
FireErrorType TechnoClass::Can_Fire(AbstractClass * target, int weaponIndex, bool check_range) const
{
	if (!target) {
		return FIRE_ILLEGAL;
	}
	if (SlaveOwner) {
		return FIRE_ILLEGAL;
	}
	if (IsWarpingIn()) {
		return FIRE_REARM;
	}
	if (LocomotorTarget == target) {
		return FIRE_REARM;
	}
	if (IsBeingWarpedOut()) {
		return FIRE_ILLEGAL;
	}
	if (Deactivated) {
		return FIRE_ILLEGAL;
	}
	if (IsSinking) {
		return FIRE_ILLEGAL;
	}
	if (target == DrainTarget) {
		return FIRE_ILLEGAL;
	}
	if (target == Transporter) {
		return FIRE_ILLEGAL;
	}
	if (IsWarpingSomethingOut() && TemporalImUsing && target == TemporalImUsing->Target) {
		return FIRE_REARM;
	}
	TechnoClass* techno = ((target->AbstractFlags & ABSTRACT_TECHNO) ? (TechnoClass *)target : NULL);
	CellClass* cell = &Map[target->Center_Coord()];
	if ((this && (AbstractFlags & ABSTRACT_FOOT)) && ((FootClass*)this)->IsAttackedByLocomotor) {
		return FIRE_ILLEGAL;
	}
	if (techno) {
		if (techno->IsInLimbo) {
			return FIRE_ILLEGAL;
		}
		if (Berzerk && techno->Techno_Type_Class()->BerserkFriendly) {
			return FIRE_ILLEGAL;
		}
		if (Techno_Type_Class()->Natural && techno->Techno_Type_Class()->Unnatural) {
			return FIRE_ILLEGAL;
		}
		if (techno->IsImmobilized) {
			return FIRE_ILLEGAL;
		}
		if (!House->IsHuman && techno->IsIronCurtained()) {
			return FIRE_ILLEGAL;
		}
		if (techno->Visual_Character(true, House) == VISUAL_HIDDEN && !cell->Is_Sensed(House->HeapID)) {
			if (Combat_Damage(-1) > 0 || !techno->House->Is_Ally(House)) {
				return FIRE_CANT;
			}
		}
		if (techno->IsTethered && techno->Techno_Type_Class()->BalloonHover && !techno->In_Air()) {
			return FIRE_ILLEGAL;
		}
	}
	if (IsFalling) {
		return FIRE_ILLEGAL;
	}
	if (IsUnderEMP()) {
		if (Fetch_RTTI() != RTTI_UNIT
			|| (!((UnitClass const *)this)->Class->LargeVisceroid
				&& !((UnitClass const *)this)->Class->SmallVisceroid)) {
			return FIRE_CANT;
		}
	}
	WeaponTypeClass const * weapon = Get_Class_Weapon_Data(weaponIndex)->Weapon;
	if (!weapon || (weapon->IsIonSensitive && House->IonSensitivesShouldBeOffline())) {
		return FIRE_CANT;
	}
	if (weapon->DrainWeapon && techno && techno->DrainingMe) {
		return FIRE_ILLEGAL;
	}
	if (weapon->DrainWeapon && techno && !techno->Is_Drainable()) {
		return FIRE_ILLEGAL;
	}
	if (techno && techno->BunkerLinkedItem && techno->Fetch_RTTI() == RTTI_UNIT && weapon->Range < 384.0) {
		return FIRE_ILLEGAL;
	}

	if (this && Fetch_RTTI() == RTTI_UNIT) {
		UnitClass const * unit;
		if (Fetch_RTTI() == RTTI_UNIT) unit = (UnitClass const *)this;
		else unit = NULL;
		if (unit->Is_Deploy_In_Progress()) {
			return FIRE_ILLEGAL;
		}
	}
	if (weapon->WarheadPtr && weapon->WarheadPtr->Psychedelic && techno && techno->Techno_Type_Class()->ImmuneToPsionics) {
		return FIRE_ILLEGAL;
	}
	if (weapon->WarheadPtr && weapon->WarheadPtr->Psychedelic && techno && techno->BunkerLinkedItem) {
		return FIRE_ILLEGAL;
	}
	if (weapon->WarheadPtr && weapon->WarheadPtr->IsLocomotor && target->Fetch_RTTI() == RTTI_UNIT) {
		UnitClass * unit;
		if (target->Fetch_RTTI() == RTTI_UNIT) unit = (UnitClass *)target;
		else unit = NULL;
		if (unit->Is_Deploy_In_Progress()) {
			return FIRE_ILLEGAL;
		}
	}
	if (weapon->WarheadPtr && weapon->WarheadPtr->IsLocomotor && (target->AbstractFlags & ABSTRACT_FOOT) && ((ObjectClass*)target)->Techno_Type_Class()->JumpJet) {
		FootClass* foot = ((target->AbstractFlags & ABSTRACT_FOOT) ? (FootClass *)target : NULL);
		if (foot->Locomotion == NULL) _com_issue_error(E_POINTER);
		ILocomotion * locomotion = foot->Locomotion;
		if (locomotion->Is_Moving_Now()) {
			return FIRE_ILLEGAL;
		}
	}
	if (weapon->WarheadPtr && weapon->WarheadPtr->IsLocomotor && target->Fetch_RTTI() == RTTI_UNIT
		&& ((target->Fetch_RTTI() == RTTI_UNIT) ? (UnitClass *)target : NULL)->Class->IsSimpleDeployer
		&& ((target->Fetch_RTTI() == RTTI_UNIT) ? (UnitClass *)target : NULL)->CurrentMission == MISSION_UNLOAD) {
		return FIRE_ILLEGAL;
	}
	if (weapon->WarheadPtr && weapon->WarheadPtr->IsLocomotor && techno && techno->Techno_Type_Class()->Organic) {
		return FIRE_ILLEGAL;
	}
	if (InOpenToppedTransport) {
		if (!weapon->FireInTransport) {
			return FIRE_ILLEGAL;
		}
	}
	if (InOpenToppedTransport && Transporter && Transporter->IsBeingWarpedOut()) {
		return FIRE_ILLEGAL;
	}
	if (InOpenToppedTransport && Transporter && Transporter->Transporter) {
		return FIRE_ILLEGAL;
	}
	if (techno && weapon->WarheadPtr && techno->IsBeingWarpedOut() && !weapon->WarheadPtr->Temporal) {
		return FIRE_ILLEGAL;
	}
	if (weapon->Spawner) {
		if (Is_Z_Fudge_Bridge() || IsParalyzed()) {
			return FIRE_CANT;
		}
		if (!SpawnManager->CountAliveSpawns()) {
			return FIRE_REARM;
		}
	}
	if (weapon->WarheadPtr->Temporal && techno && techno->Fetch_RTTI() == RTTI_AIRCRAFT && techno->Techno_Type_Class()->Spawned) {
		return FIRE_ILLEGAL;
	}
	WeaponTypeClass const * other = Get_Class_Weapon_Data(weaponIndex == 0)->Weapon;
	if (other) {
		if ((other->UseFireParticles && ParticleSystems[ATTACHED_PARTICLE_FIRE]) || (other->IsRailgun && ParticleSystems[ATTACHED_PARTICLE_RAILGUN])
			|| (other->UseSparkParticles && ParticleSystems[ATTACHED_PARTICLE_SPARK]) || (other->IsSonic && Wave)) {
			return FIRE_CANT;
		}
	}
	if (target->In_Air() && !weapon->Bullet->IsAntiAircraft) {
		return LocomotorTarget != target ? FIRE_ILLEGAL : FIRE_REARM;
	}
	if ((target->AbstractFlags & ABSTRACT_FOOT) && ((ObjectClass*)target)->In_Which_Layer() != LAYER_GROUND && !weapon->Bullet->IsAntiAircraft) {
		return FIRE_ILLEGAL;
	}
	if (techno) {
		CellClass* below = techno->Get_Cell_Ptr();
		bool onWater = below->Land_Type() == LAND_WATER || techno->Get_Cell_Ptr()->Land_Type() == LAND_BEACH;
		if (techno->In_Air()) {
			onWater = false;
		}
		if (techno->IsOnBridge) {
			onWater = false;
		} else if (onWater && SelectNavalTargeting(target) == -1) {
			return FIRE_ILLEGAL;
		}
		if (((ObjectClass*)target)->On_Ground() && !onWater) {
			if (Techno_Type_Class()->LandTargeting == LAND_TARGETING_NOT_OK) {
				return FIRE_ILLEGAL;
			}
		}
	} else {
		if (!target->In_Air() && !weapon->Bullet->IsAntiGround) {
			return FIRE_ILLEGAL;
		}
		if (target->Fetch_RTTI() == RTTI_CELL
			&& ((CellClass*)(target->Fetch_RTTI() == RTTI_CELL ? target : NULL))->Land_Type() != LAND_WATER
			&& ((CellClass*)(target->Fetch_RTTI() == RTTI_CELL ? target : NULL))->Land_Type() != LAND_BEACH) {
			if (Techno_Type_Class()->LandTargeting == LAND_TARGETING_NOT_OK) {
				return FIRE_ILLEGAL;
			}
		}
	}
	if (weapon->IsMagBeam && LocomotorTarget && LocomotorTarget != target && Wave && target->Fetch_RTTI() != RTTI_BUILDING) {
		return FIRE_REARM;
	}
	if (weapon->IsMagBeam && LocomotorTarget && LocomotorTarget == target && target->Fetch_RTTI() != RTTI_BUILDING) {
		return FIRE_REARM;
	}
	int phase;
	int syncFrame;

	if (weaponIndex == 0 && this && Fetch_RTTI() == RTTI_UNIT
		&& (phase = BurstIndex % weapon->Burst) < 2
		&& (syncFrame = ((UnitClass const *)this)->Class->FiringSyncFrame[phase]) != -1
		&& ((UnitClass*)this)->FiringSyncDelay != -1) {
		if (((UnitClass*)this)->FiringSyncDelay != syncFrame) {
			return FIRE_REARM;
		}
	} else {
		if (Arm.Value()) {
			return FIRE_REARM;
		}
	}
	if (weapon->UseFireParticles && ParticleSystems[ATTACHED_PARTICLE_FIRE]) {
		return FIRE_REARM;
	}
	if (weapon->IsRailgun && ParticleSystems[ATTACHED_PARTICLE_RAILGUN]) {
		return FIRE_REARM;
	}
	if (weapon->UseSparkParticles && ParticleSystems[ATTACHED_PARTICLE_SPARK]) {
		return FIRE_REARM;
	}
	if (weapon->IsSonic && Wave) {
		return FIRE_REARM;
	}
	if (Ammo == 0) {
		return FIRE_AMMO;
	}
	if (weapon->DecloakToFire && Cloak != UNCLOAKED && (Fetch_RTTI() != RTTI_AIRCRAFT || Cloak == CLOAKED)) {
		return FIRE_CLOAKED;
	}
	if (Techno_Type_Class()->IsHunterSeeker) {
		return FIRE_RANGE;
	}
	if (weapon->WarheadPtr->Parasite && (this && (AbstractFlags & ABSTRACT_FOOT))) {
		FootClass* victim = (target->AbstractFlags & ABSTRACT_FOOT) ? (FootClass*)target : NULL;
		if (!((FootClass const *)this)->ParasiteImUsing->CanInfect(victim)) {
			return FIRE_ILLEGAL;
		}
	}
	if (weapon->WarheadPtr->Parasite && (target->AbstractFlags & ABSTRACT_FOOT)
		&& Frame < ((FootClass*)target)->LastBeParasitedStartFrame) {
		return FIRE_ILLEGAL;
	}
	if (techno) {
		if (weapon->WarheadPtr->Parasite && techno->IsIronCurtained()) {
			return FIRE_ILLEGAL;
		}
		if (weapon->WarheadPtr->MindControl && !CaptureManager->CanCapture(techno)) {
			return FIRE_ILLEGAL;
		}
		if (weapon->WarheadPtr->Modifier[techno->Techno_Type_Class()->Armor] == 0.0) {
			return FIRE_ILLEGAL;
		}
		if (weapon->WarheadPtr->BombDisarm && !techno->AttachedBomb) {
			return FIRE_ILLEGAL;
		}
		if (weapon->WarheadPtr->IvanBomb && techno->AttachedBomb) {
			return FIRE_ILLEGAL;
		}
		if (techno->IsSinking) {
			return FIRE_ILLEGAL;
		}
		if (IsOnBridge != techno->IsOnBridge) {
			if (Get_Cell_Ptr() && Get_Cell_Ptr()->IsUnderBridge && !In_Air()
				&& techno->Get_Cell_Ptr() && techno->Get_Cell_Ptr()->IsUnderBridge) {
				return FIRE_ILLEGAL;
			}
			Coord here = Position;
			Coord there = techno->Position;
			if (weapon->WarheadPtr->Parasite && abs(here.Z - there.Z) > LEVEL_LEPTON_H * 2) {
				return FIRE_ILLEGAL;
			}
		}
	}
	if (Techno_Type_Class()->Organic && IsParalyzed()) {
		return FIRE_ILLEGAL;
	}
	if (check_range && !In_Range(target, weaponIndex)) {
		return FIRE_RANGE;
	}
	return FIRE_OK;
}

// FUNCTION: GAMEMD 0x006FCD40
void TechnoClass::Stun(void)
{
	Assign_Target(NULL);
	Assign_Destination(NULL);
	SendToEachLink(RADIO_OVER_OUT);

	FootClass * foot = (FootClass *)this;
	if (foot == NULL || !(AbstractFlags & ABSTRACT_FOOT) || !foot->IsAttackedByLocomotor) {
		if (SpawnManager != NULL) {
			SpawnManager->KillNodes();
			SpawnManager->ResetTarget();
		}
		Detach_All(true);
	}
	Unselect();
}

// FUNCTION: GAMEMD 0x006FCDB0
void TechnoClass::Assign_Target(AbstractClass * target)
{
	ShouldLoseTargetNow = false;
	if (target == TarCom) {
		return;
	}

	if (Airstrike != NULL && Airstrike->Owner == this) {
		Airstrike->ClearTarget();
	}

	if (Fetch_RTTI() == RTTI_AIRCRAFT) {
		if (target == NULL) {
			target = NULL;
		} else if (Techno_Type_Class()->Spawned != false && Techno_Type_Class()->MissileSpawn == false && Ammo != 0 && CurrentMission == MISSION_ATTACK && Status > 4 && Status < 10) {
			Ammo = 0;
			target = NULL;
		}
	}

	if (target == NULL) {
		target = NULL;
	} else {
		if (target->AbstractFlags & ABSTRACT_TECHNO) {
			TechnoClass * techno = (TechnoClass *)target;
			if (techno->BunkerLinkedItem != NULL && techno->Fetch_RTTI() != RTTI_BUILDING) {
				if (TemporalImUsing != NULL) {
					target = techno->BunkerLinkedItem;
				}
				WeaponDataStruct const * data = Get_Class_Weapon_Data(0);
				WeaponTypeClass * weapon = data->Weapon;
				if (weapon != NULL && weapon->WarheadPtr != NULL && weapon->WarheadPtr->IsLocomotor != false) {
					target = techno->BunkerLinkedItem;
				}
				if (Airstrike != NULL && Airstrike->Owner == this) {
					target = techno->BunkerLinkedItem;
				}
			}
		}

		if (target == this) {
			target = &Map[(Coord const &)PositionCoord];
		} else if (target != NULL && (target->AbstractFlags & ABSTRACT_OBJECT)) {
			ObjectClass * object = (ObjectClass *)target;
			if (object->IsActive == false || object->Strength == 0) {
				target = NULL;
			} else if (object->Is_Foot()) {
				TechnoClass * foot = (TechnoClass *)target;
				if (foot->IsSinking != false) {
					target = NULL;
				}
				if (foot->Fetch_RTTI() == RTTI_INFANTRY && ((InfantryClass *)foot)->Is_Dying()) {
					target = NULL;
				}
			}
		}
	}

	TarCom = target;

	if (SpawnManager != NULL && target == NULL) {
		SpawnManager->SetTarget(NULL);
	}

	if (TarCom == NULL) {
		BurstIndex = 0;
	}

	if (ParticleSystems[ATTACHED_PARTICLE_FIRE] != NULL) {
		if (!IsCloseEnoughToAttack(target)) {
			ParticleSystems[ATTACHED_PARTICLE_FIRE]->Delete_Me();
			ParticleSystems[ATTACHED_PARTICLE_FIRE] = NULL;
		}
	}
}

// FUNCTION: GAMEMD 0x006FCFA0
int TechnoClass::Rearm_Delay(int which) const
{
	if (RTTI == RTTI_BUILDING && Ammo > 1) {
		return(1);
	}

	WeaponTypeClass const * weapon = Get_Class_Weapon_Data(which)->Weapon;
	if (weapon == NULL) {
		return(1);
	}

	if (weapon->IsSonic
		|| (weapon->UseSparkParticles && ParticleSystems[ATTACHED_PARTICLE_SPARK])
		|| (weapon->UseFireParticles && ParticleSystems[ATTACHED_PARTICLE_FIRE])
		|| (weapon->IsRailgun && ParticleSystems[ATTACHED_PARTICLE_RAILGUN])) {
		return(weapon->ROF);
	}

	UnitClass const * unit = (this == NULL) ? NULL : ((RTTI == RTTI_UNIT) ? (UnitClass const *)this : NULL);
	if (BurstIndex < weapon->Burst) {
		int delay = -1;
		if (BurstIndex > 0 && BurstIndex <= ARRAY_SIZE(unit->Class->BurstDelay) && unit != NULL) {
			delay = unit->Class->BurstDelay[BurstIndex - 1];
		}
		return((delay != -1) ? delay : Random_Pick(3, 5));
	}

	int delay = weapon->ROF * House->ROFBias + Random_Pick(0, 2);

	if (Has_Ability(ABILITY_ROF)) {
		delay = delay * Rule->VeteranROF;
	}

	if (CanOccupyFire()) {
		if (GetOccupantCount() > 0) {
			delay = delay / GetOccupantCount();
		}
		if (Rule->OccupyROFMultiplier > 0.0f) {
			delay = delay / Rule->OccupyROFMultiplier;
		}
	}

	if (BunkerLinkedItem != NULL && RTTI != RTTI_BUILDING) {
		if (Rule->BunkerROFMultiplier != 0.0f) {
			delay = delay / Rule->BunkerROFMultiplier;
		}
	}

	return(delay);
}

// FUNCTION: GAMEMD 0x006FD210
LaserDrawClass * TechnoClass::Laser_Zap(AbstractClass * target, int which, WeaponTypeClass * weapon, Coord const & source_coord)
{
	RGBClass color;
	int duration = weapon->LaserDuration;
	RGBClass const * spread = &weapon->LaserOuterSpread;
	RGBClass const * inner;
	RGBClass const * outer;
	if (weapon->IsHouseColor) {
		inner = &House->LaserColor;
		color.Set_Red(inner->Get_Red() >> 1);
		color.Set_Green(inner->Get_Green() >> 1);
		color.Set_Blue(inner->Get_Blue() >> 1);
		outer = &color;
	} else {
		inner = &weapon->LaserInnerColor;
		outer = &weapon->LaserOuterColor;
	}

	Coord source;
	Coord dest;
	int zadjust = 0;

	if (source_coord != COORD_NONE) {
		source = source_coord;
	} else {
		source = Fire_Coord(which, Coord(0, 0, 0));
		if (RTTI == RTTI_BUILDING) {
			Point2D p1 = TacticalMap->Coord_To_Pixel_Absolute(source);
			Point2D p2 = TacticalMap->Coord_To_Pixel_Absolute(Render_Coord());
			zadjust = p1.Y - p2.Y;
			if (zadjust > 0) {
				zadjust = 0;
			}
		}
	}

	if (target != NULL && (target->AbstractFlags & ABSTRACT_OBJECT)) {
		dest = ((ObjectClass *)target)->Target_Coord();
	} else {
		dest = target->As_Coord();
	}

	LaserDrawClass * laser = new LaserDrawClass(source, dest, zadjust, true, *inner, *outer, *spread, duration, false, true, 1.0f, 0.0f);
	if (laser != NULL && weapon->IsHouseColor) {
		laser->IsHouseColor = true;
	}
	return(laser);
}

// FUNCTION: GAMEMD 0x006FD460
EBolt * TechnoClass::CreateEBolt(AbstractClass * target, WeaponTypeClass * weapon, Coord const & source_coord)
{
	int zadjust = 0;
	Coord dest;
	EBolt * ebolt = new EBolt();
	if (ebolt == NULL) {
		return(NULL);
	}

	if (RTTI == RTTI_BUILDING) {
		Point2D p1 = TacticalMap->Coord_To_Pixel_Absolute(source_coord);
		Point2D p2 = TacticalMap->Coord_To_Pixel_Absolute(Render_Coord());
		zadjust = p1.Y - p2.Y;
		if (zadjust > 0) {
			zadjust = 0;
		}
	}

	if (target != NULL && (target->AbstractFlags & ABSTRACT_OBJECT)) {
		dest = ((ObjectClass *)target)->Target_Coord();
	} else {
		dest = target->As_Coord();
	}

	if (weapon != NULL) {
		ebolt->AlternateColor = weapon->IsAlternateColor;
	}

	ebolt->Fire(source_coord, dest, zadjust);
	return(ebolt);
}

// FUNCTION: GAMEMD 0x006FD570
EBolt * TechnoClass::FireEBolt(ObjectClass * target)
{
	int which = What_Weapon_Should_I_Use(target);
	WeaponTypeClass * weapon = Get_Class_Weapon_Data(which)->Weapon;
	Coord source = Fire_Coord(which, Coord(0, 0, 0));
	EBolt * ebolt = CreateEBolt(target, weapon, source);
	if (ebolt != NULL && Fetch_RTTI() == RTTI_UNIT && IsActive && ((UnitClass *)this)->ElectricBolt == NULL) {
		((UnitClass *)this)->ElectricBolt = ebolt;
		ebolt->SetOwner(this, which);
	}
	return(ebolt);
}

// FUNCTION: GAMEMD 0x006FD620
RadBeam * TechnoClass::CreateRadBeam(ObjectClass * target, int type)
{
	RadBeam * beam = RadBeam::Allocate(RADBEAM_PULSE);
	int zadjust = 0;
	Coord source = Fire_Coord(0, Coord(0, 0, 0));
	Coord render = Render_Coord();
	if (source.Y != render.Y) {
		Point2D p1 = TacticalMap->Coord_To_Pixel_Absolute(source);
		Point2D p2 = TacticalMap->Coord_To_Pixel_Absolute(render);
		zadjust = p1.Y - p2.Y;
	}

	Coord dest;
	if (target == NULL) goto none;
	if (!(target->AbstractFlags & 2)) {
none:
		dest = target->As_Coord();
	} else {
		dest = target->Target_Coord();
	}

	RGBClass color;
	switch (type) {
		case RADBEAM_KIND_CHRONO:
			color = Rule->ChronoBeamColor;
			break;

		case RADBEAM_KIND_MAGNA:
			color = Rule->MagnaBeamColor;
			break;

		default:
			color = Rule->RadColor;
			break;
	}

	beam->Set_Source(source);
	beam->Set_Target(dest);
	beam->Set_Period(15);
	beam->Set_Amplitude(40.0);
	beam->Set_Color(color);
	beam->Set_Z_Adjust(zadjust);
	if (type == RADBEAM_KIND_MAGNA) {
		beam->Set_Frame_Step(1);
		beam->Set_Continuous(true);
		if (target != NULL && (target->AbstractFlags & ABSTRACT_TECHNO)) {
			beam->Owner = As_Techno(target);
			As_Techno(target)->FiringRadBeam = beam;
		}
	}
	return(beam);
}

// FUNCTION: GAMEMD 0x006FD800
void TechnoClass::CreateRadBeams(int spread)
{
	Coord source = Center_Coord();
	Cell cell = source.As_Cell();
	RGBClass color = Rule->RadColor;
	int longest = 0;
	for (int x = -1; x <= 1; x++) {
		for (int y = -1; y <= 1; y++) {
			if (x == 0 && y == 0) continue;
			int ox = x * spread;
			int oy = y * spread;
			Cell offset(ox, oy);
			Cell newcell = cell + offset;
			Coord dest = Map[newcell].Cell_Coord();
			int dx = NonCriticalRandomNumber(-CELL_LEPTON_W / 2, CELL_LEPTON_W / 2);
			int dy = NonCriticalRandomNumber(-CELL_LEPTON_H / 2, CELL_LEPTON_H / 2);
			dest.X += dx;
			dest.Y += dy;
			RadBeam * beam = RadBeam::Allocate(RADBEAM_SWING);
			beam->Set_Color(color);
			int period = NonCriticalRandomNumber(5, 20);
			int amplitude = NonCriticalRandomNumber(100, 500);
			int drift = NonCriticalRandomNumber(0, 20);
			beam->Set_Source(source);
			beam->Set_Target(dest);
			beam->Set_Period(period);
			beam->Set_Amplitude(amplitude);
			beam->Set_Drift_Scale(0.0);
			beam->Set_Drift(drift);
			if (longest <= period) longest = period;
		}
	}
}

// FUNCTION: GAMEMD 0x006FDA00
DirType TechnoClass::Barrel_Pitch(AbstractClass * target) const
{
	DirType pitch(Dir256(TClass->FireAngle));
	if (target != NULL) {
		Coord predicted = Predict_Target_Coord();
		int which = TClass->HasMultipleTurrets() ? CurrentWeaponNumber : 0;
		Coord coord = predicted - Turret_Coord(which);
		WeaponTypeClass const * weapon = Get_Class_Weapon_Data(which)->Weapon;
		double gravity = Rule->Gravity;
		BulletTypeClass const * bullet = weapon->Bullet;
		if (bullet != NULL && bullet->IsFloater) {
			gravity = Get_Floater_Gravity();
		}
		int distance = fastmath::sqrt(pow(coord.X, 2) + pow(coord.Y, 2));
		int speed = weapon->Get_Speed(distance);
		if (!Calculate_Projectile_Pitch(Should_Use_High_Arc(which), speed, distance, coord.Z, gravity, pitch)) {
			pitch = DIR_NW;
		}
	}
	return(pitch);
}

// FUNCTION: GAMEMD 0x006FDB80
int TechnoClass::Estimate_Damage(TechnoClass * target, WeaponTypeClass const * weapon) const
{
	if (target == NULL) {
		return(0);
	}
	int damage = weapon->Attack;
	if (weapon->IsSonic || weapon->UseFireParticles) {
		return(0);
	}

	if (damage > 0) {
		damage = (int)(House->FirepowerBias * FirepowerBias * damage);
		if (Has_Ability(ABILITY_FIREPOWER)) {
			damage = (int)(damage * Rule->VeteranCombat);
		}
		damage = (int)((double)damage / (target->House->GetArmorMultiplier(Techno_Type_Class()) * ArmorBias));
		if (target->Has_Ability(ABILITY_STRONGER)) {
			damage = (int)(damage / Rule->VeteranArmor);
		}
		if (damage < 1) {
			damage = 1;
		}
		damage = Modify_Damage(damage, weapon->WarheadPtr, target->Class_Of()->Armor, 0);
	}
	return(damage);
}

#include "disklaser.h"
#include "spotflag.hh"

// FUNCTION: GAMEMD 0x006FDD50
BulletClass * TechnoClass::Fire_At(AbstractClass * target, int which)
{
	WeaponTypeClass * weapon = Get_Class_Weapon_Data(which)->Weapon;
	if (weapon == NULL) {
		return(NULL);
	}

	ObjectClass * object = As_Object(target);
	BulletTypeClass const * btype = weapon->Bullet;

	if (Debug_Map || target == NULL) {
		return(NULL);
	}

	if (object != NULL && object->IsInLimbo) {
		return(NULL);
	}

	if (weapon->Suicide) {
		int damage = Techno_Type_Class()->MaxStrength;
		Take_Damage(damage, 0, Rule->C4Warhead, NULL, true);
		return(NULL);
	}

	if ((weapon->UseFireParticles && ParticleSystems[ATTACHED_PARTICLE_FIRE] != NULL)
		|| (weapon->IsRailgun && ParticleSystems[ATTACHED_PARTICLE_RAILGUN] != NULL)
		|| (weapon->UseSparkParticles && ParticleSystems[ATTACHED_PARTICLE_SPARK] != NULL)
		|| (weapon->IsSonic && Wave != NULL)) {

		return(NULL);
	}

	if (weapon->Spawner) {
		SpawnManager->SetTarget(target);
		if ((!IsOwnedByPlayer && !IsDiscoveredByPlayer) || ((Map.Is_Shrouded(Center_Coord()) || Map.Is_Fogged(Center_Coord())) && (Fetch_RTTI() != RTTI_AIRCRAFT || !IsOwnedByPlayer))) {
			if (object != NULL) {
				HouseClass * owner = object->Owner_HouseClass();
				if (owner != NULL && owner->Is_Player_Control() && weapon->RevealOnFire) {
					Map.RevealArea1(&Center_Coord(), 3, owner, false, false, false, true, false);
				}
				Map.RevealArea3(Center_Coord(), 0, 4, false);
				return(NULL);
			}
		}
		return(NULL);
	}

	if (weapon->DrainWeapon) {
		if (!(target->AbstractFlags & ABSTRACT_TECHNO)) {
			return(NULL);
		}
		if (!((TechnoClass *)target)->Is_Drainable()) {
			return(NULL);
		}
		Start_Drain((BuildingClass *)target);
		Assign_Target(NULL);
		return(NULL);
	}

	static Coord _spray_coords[8] = {
		Coord(CELL_LEPTON_W, 0, 0),
		Coord(180, 180, 0),
		Coord(0, CELL_LEPTON_H, 0),
		Coord(-180, 180, 0),
		Coord(-CELL_LEPTON_W, 0, 0),
		Coord(-180, -180, 0),
		Coord(0, -CELL_LEPTON_H, 0),
		Coord(180, -180, 0)
	};

	Coord target_coord;
	if (Techno_Type_Class()->SprayAttack) {
		int step = ARRAY_SIZE(_spray_coords) / weapon->Burst;
		if (BurstIndex == 0) {
			SprayOffsetIndex = Scen->RandomNumber(0, ARRAY_SIZE(_spray_coords) - 1);
		} else {
			SprayOffsetIndex = (SprayOffsetIndex + step) % ARRAY_SIZE(_spray_coords);
		}
		Coord coord = Position;
		target_coord = coord + _spray_coords[SprayOffsetIndex];
	} else if (weapon->AreaFire) {
		CellClass * cell = &Map[Cell(Center_Coord())];
		target_coord = cell->Center_Coord();
		target = &Map[target_coord];
	} else if (object != NULL) {
		target_coord = object->Target_Coord();
	} else {
		target_coord = target->As_Coord();
	}

	if (Techno_Type_Class()->SprayAttack) {
		target = &Map[target_coord];
	}

	Coord fire_coord = Fire_Coord(which, Coord(0, 0, 0));

	DirType dir;
	if (btype->ROT != 0 || btype->IsDropping) {
		dir = Fire_Direction();
		if (btype->IsDropping) {
			fire_coord = Center_Coord();
		}
	} else {
		dir = ::Direction(fire_coord, target_coord);
	}

	int firepower = weapon->Attack;
	if (weapon->IsSonic || weapon->UseFireParticles) {
		firepower = 0;
	}
	if (firepower > 0) {
		firepower = (int)(House->FirepowerBias * FirepowerBias * weapon->Attack);
		if (Has_Ability(ABILITY_FIREPOWER)) {
			firepower = (int)(firepower * Rule->VeteranCombat);
		}
	}
	if (CanOccupyFire()) {
		firepower = (int)(firepower * Rule->OccupyDamageMultiplier);
	}
	if (BunkerLinkedItem != NULL && Fetch_RTTI() != RTTI_BUILDING) {
		firepower = (int)(firepower * Rule->BunkerDamageMultiplier);
	}
	if (InOpenToppedTransport) {
		firepower = (int)(firepower * Rule->OpenToppedDamageMultiplier);
	}

	if (weapon->DiskLaser) {
		DiskLaserClass * disk = new DiskLaserClass;
		if (disk != NULL) {
			BurstIndex++;
			ChargeTurretDelay = Rearm_Delay(which);
			Arm = ChargeTurretDelay;
			BurstIndex %= weapon->Burst;
			disk->Fire(this, (TechnoClass *)target, weapon, firepower);
			return(NULL);
		}
	}

	Point2D offset = Point2D(target_coord) - Point2D(fire_coord);
	int max_speed = weapon->Get_Speed(fastmath::sqrt(offset.X * offset.X + offset.Y * offset.Y));
	BulletClass * bullet = Create_Bullet(weapon->Bullet, target, this, firepower, weapon->WarheadPtr, max_speed, weapon->IsBright);
	TVelocity3D<double> velocity;

	if (bullet != NULL) {
		bullet->Set_Weapon_Type(weapon);
		bullet->Limbo();

		if (Is_Foot() && ((FootClass *)this)->Locomotion->Is_Moving() && !Techno_Type_Class()->JumpJet) {
			bullet->IsInaccurate = true;
		}

		if (!bullet->IsInaccurate && !btype->IsInaccurate) {
			TechnoClass * tarcom = As_Techno(TarCom);
			WeaponTypeClass * bweapon = bullet->Get_Weapon_Type();
			if (tarcom != NULL && bweapon != NULL) {
				tarcom->EstimatedHealth -= Estimate_Damage(tarcom, bweapon);
			}
		}

		Coord displacement = Predict_Target_Coord() - fire_coord;

		if (btype->IsInaccurate && btype->IsArcing) {
			if (btype->FlakScatter && !btype->IsInvisible) {
				TPoint3D<float> delta = TPoint3D<float>(displacement.X, displacement.Y, displacement.Z);
				float distance = delta.Length();
				int scatter = Random_Pick(0, Rule->BallisticScatter);
				scatter *= (int)distance;
				scatter /= Weapon_Range(which);
				double scatter_angle = Random_Double(0.0, M_PI * 2.0);
				displacement = Move_Coord(displacement, DirType(scatter_angle), scatter);
			} else {
				int spread = Scen->RandomNumber(Rule->BallisticScatter / 2, Rule->BallisticScatter);
				double scatter_angle = Random_Double(0.0, M_PI * 2.0);
				displacement = Move_Coord(displacement, DirType(scatter_angle), spread);
			}
		}

		if (btype->ROT != 0 || btype->IsDropping) {
			dir = Fire_Direction();
			if (btype->IsDropping) {
				fire_coord = Center_Coord();
			}
		} else {
			dir = fastmath::atan2((double)-displacement.Y, (double)displacement.X);
		}

		if (max_speed > displacement.Length() / 2) {
			max_speed = displacement.Length() / 2;
		}

		int segments = Techno_Type_Class()->RadialFireSegments;
		if (weapon->Bullet->ROT > 0 || weapon->Bullet->Vertical) {
			if (segments == 0) {
				max_speed = 1;
			}
			bullet->MaxSpeed = weapon->MaxSpeed;
		}

		velocity.Set(0.0, 0.0, 0.0);
		velocity.Nonzero_Check();
		velocity *= max_speed / velocity.Speed();
		if (segments > 0) {
			double angle = M_PI / segments * RadialFireSegment - M_PI_2;
			DirType facing = PrimaryFacing.Current();
			velocity.Set_Yaw(DirType(facing.As_Radian() + angle));
			RadialFireSegment++;
			if (RadialFireSegment >= segments) {
				RadialFireSegment = 0;
			}
		} else {
			velocity.Set_Yaw(dir);
		}

		DirType pitch(0x3FFF);
		bool valid_arc = true;
		if (bullet->Class->IsArcing) {
			double gravity = Rule->Gravity;
			if (bullet->Class->IsFloater) {
				gravity = Get_Floater_Gravity();
			}

			int planar = Point2D(displacement).Length();
			valid_arc = Calculate_Projectile_Pitch(Should_Use_High_Arc(which), max_speed, planar, displacement.Z, gravity, pitch);
		} else if (bullet->Class->IsVoxel) {
			if (target->Center_Coord().Z < Center_Coord().Z) {
				pitch = DirType(DIR_S);
			} else {
				pitch = DirType(DIR_E);
			}
		} else {
			int abs_z = abs(displacement.Z);
			if (abs_z > 200) {
				double y = 20.0;
				BuildingClass * building = As_Building(TarCom);
				if (building != NULL) {
					Coord turret_coord = Turret_Coord(which);
					displacement.Z = 200 * building->Class->ZHeight - turret_coord.Z;
					abs_z = abs(displacement.Z);
					if ((double)abs_z < y) {
						y = 0.0;
					}
				}

				double planar = Point2D(displacement).Length();
				if (planar < 0.05) {
					planar = 0.05;
				}
				double angle = fastmath::atan2f((double)abs_z - y, planar);
				if (displacement.Z < 0) {
					angle = -angle;
				}
				pitch = angle;
			}
		}

		velocity.Set_Pitch(pitch);

		if (valid_arc) {
			if (!bullet->Unlimbo(fire_coord, velocity)) {
				bullet->Release();
				bullet = NULL;
			} else {

				if (CanOccupyFire() && As_Building(this) != NULL) {
					BuildingClass * building = As_Building(this);
					building->FiringOccupantIndex++;
					building->FiringOccupantIndex %= building->GetOccupantCount();
				}

				if (bullet->Class->IsInvisible && object != NULL && object->IsOnBridge) {
					bullet->IsOnBridge = true;
				}

				if (Is_Turret_Equipped() && Techno_Type_Class()->TurretRecoil) {
					TurretRecoil.Fire();
					BarrelRecoil.Fire();
				}

				if (weapon->UseFireParticles && ParticleSystems[ATTACHED_PARTICLE_FIRE] == NULL) {
					ParticleSystems[ATTACHED_PARTICLE_FIRE] = new ParticleSystemClass(weapon->AttachedParticleSystem, fire_coord, target, this);
				}
				if (weapon->UseSparkParticles && ParticleSystems[ATTACHED_PARTICLE_SPARK] == NULL) {
					ParticleSystems[ATTACHED_PARTICLE_SPARK] = new ParticleSystemClass(weapon->AttachedParticleSystem, fire_coord, target, this);
				}
				if (weapon->IsRailgun && ParticleSystems[ATTACHED_PARTICLE_RAILGUN] == NULL) {
					Coord end = Railgun_Beam_Damage(fire_coord, target, weapon);
					ParticleSystems[ATTACHED_PARTICLE_RAILGUN] = new ParticleSystemClass(weapon->AttachedParticleSystem, fire_coord, NULL, this, end);
				}

				BurstIndex++;
				int arm = Rearm_Delay(which);
				if (Berzerk) {
					arm /= 2;
				}
				ChargeTurretDelay = arm;
				Arm = arm;
				BurstIndex %= weapon->Burst;

				AnimTypeClass const * a = NULL;
				if (weapon->Anim.Count() == 8) {
					a = weapon->Anim[(Fire_Direction().As_Dir8() + FACING_NE) % FACING_COUNT];
				} else if (weapon->Anim.Count() > 0) {
					a = weapon->Anim[0];
				}
				if (CanOccupyFire()) {
					a = weapon->OccupantAnim;
				}
				if (a == NULL && InOpenToppedTransport && weapon->OpenToppedAnim != NULL) {
					a = weapon->OpenToppedAnim;
				}

				if (weapon->Sound.Count() > 0 && !Techno_Type_Class()->IsGattling) {
					VocClass::PlayAt(weapon->Sound.Pick(SoundRandomSeed), fire_coord);
				}

				if (a != NULL) {
					AnimClass * anim = new AnimClass(a, fire_coord);
					if (Fetch_RTTI() == RTTI_BUILDING) {
						int zadjust = (fire_coord - Render_Coord()).Y / -4;
						anim->ZAdjust = min(zadjust, 0);
						if (GetOccupantCount() > 0) {
							anim->ZAdjust = -200;
						}
					}
					if (anim != NULL && Fetch_RTTI() != RTTI_BUILDING) {
						anim->Attach_To(this);
					}
				}

				if (weapon->IsSonic) {
					Wave = new WaveClass(target_coord, fire_coord, this, WAVE_SONIC, (TechnoClass *)target);
				}

				if (Techno_Type_Class()->IsTargetLaser && House->Is_Player_Control()) {
					TargetingLaserTimer = TICKS_PER_SECOND;
				}

				if (weapon->IsLaser) {
					if (Fetch_RTTI() == RTTI_BUILDING) {
						WeaponTypeClass * turret_weapon = GetTurretWeapon()->Weapon;
						LaserDrawClass * laser = Laser_Zap(target, which, turret_weapon, COORD_NONE);
						if (laser != NULL && ((BuildingClass *)this)->Class == Rule->PrismType) {
							laser->Thickness = 3;
							if (((BuildingClass *)this)->SupportingPrisms > 0) {
								laser->IsSupported = true;
								laser->Thickness = 5;
							}
						}
					} else {
						LaserDrawClass * laser = Laser_Zap(target, which, weapon, COORD_NONE);
						if (laser != NULL && weapon->IsHouseColor) {
							laser->Thickness = 2;
						}
					}
				} else if (weapon->IsElectricBolt) {
					FireEBolt((ObjectClass *)target);
				} else if (weapon->IsRadBeam) {
					if (weapon->WarheadPtr != NULL && weapon->WarheadPtr->Temporal) {
						CreateRadBeam((ObjectClass *)target, RADBEAM_KIND_CHRONO);
					} else {
						CreateRadBeam((ObjectClass *)target, RADBEAM_KIND_RADIATION);
					}
				} else if (weapon->IsRadEruption) {
					CreateRadBeams(weapon->WarheadPtr->SpreadFactor);
				} else if (weapon->IsMagBeam) {
					if (Wave == NULL || (As_Building(target) == NULL && Wave == NULL)) {
						Wave = new WaveClass(target_coord, fire_coord, this, WAVE_MAGNETIC, (TechnoClass *)target);
					}
				}

				Reduce_Ammunition();
				Mark(MARK_CHANGE);

				if ((!IsOwnedByPlayer && !IsDiscoveredByPlayer) || ((Map.Is_Shrouded(Center_Coord()) || Map.Is_Fogged(Center_Coord())) && (Fetch_RTTI() != RTTI_AIRCRAFT || !IsOwnedByPlayer))) {
					ObjectClass * obj = As_Object(target);
					if (obj != NULL) {
						HouseClass * tgt_owner = obj->Owner_HouseClass();
						if (tgt_owner != NULL && tgt_owner->Is_Player_Control() && weapon->RevealOnFire) {
							Map.RevealArea1(&Center_Coord(), 3, tgt_owner, false, false, false, true, false);
							Map.RevealArea3(Center_Coord(), 0, 4, false);
						}
					}
				}
			}
		} else {
			bullet->Release();
			bullet = NULL;
		}
	}

	if (bullet != NULL) {
		LastFireBulletFrame = Frame;
	}

	if (weapon->LimboLaunch) {
		if (Techno_Type_Class()->ReselectIfLimboed && IsSelected && Owner_HouseClass()->Is_Player_Control() && target->Fetch_RTTI() == RTTI_INFANTRY) {
			ShouldBeReselectOnUnlimbo = true;
		}
		if (Techno_Type_Class()->RejoinTeamIfLimboed && As_Foot(this) != NULL && As_Foot(this)->Team != NULL && target->Fetch_RTTI() == RTTI_INFANTRY) {
			OldTeam = As_Foot(this)->Team;
		}
		Limbo();
		if (weapon->WarheadPtr->Parasite) {
			FootClass * foot = As_Foot(target);
			if (foot != NULL) {
				foot->LastBeParasitedStartFrame = Frame + 20;
			}
			bullet->Limbo();
			bullet->Set_Bullet_Data(weapon->Bullet, target, this, firepower, weapon->WarheadPtr, weapon->MaxSpeed, weapon->IsBright);
			bullet->Unlimbo(fire_coord, velocity);
		}
	}

	if (Techno_Type_Class()->DistributedFire) {
		if (CurrentMission != MISSION_ATTACK || Fetch_RTTI() == RTTI_BUILDING) {
			AttackedTargets.Add(target);
			Assign_Target(NULL);
		}
	}

	if (weapon->FireOnce) {
		FootClass * foot = As_Foot(this);
		if (foot != NULL && foot->Team != NULL) {
			foot->Team->Assign_Mission_Target(NULL);
			foot->Team->IsNextMission = true;
		}
		Assign_Target(NULL);
	}

	return(bullet);
}


// SYNTHETIC: GAMEMD 0x006FF950 SYMBOL
// _$E283
static inline Rect Target_Laser_Rect(Point2D const & point)
{
	return(Rect(point - Point2D(2, 2), 3, 3));
}

// FUNCTION: GAMEMD 0x006FF960
void TechnoClass::Draw_Target_Laser(void) const
{
	static bool _pattern[16] = {
		true, false, true, false, true, false, true, false,
		true, false, true, false, true, false, true, false
	};

	if (TarCom != NULL) {
		Coord coord = Turret_Coord(0);
		Coord predicted = Predict_Target_Coord();

		Point2D point;
		Point2D point2;

		TacticalMap->Coord_To_Pixel(coord, point);
		TacticalMap->Coord_To_Pixel(predicted, point2);

		point.Y += TacticalRect.Y;
		point2.Y += TacticalRect.Y;

		LogicalSurface->Fill_Rect(Intersect(TacticalRect, Rect(point, 3, 3) - Point2D(2, 2)), NormalDrawer->Convert_Pixel(RED));
		LogicalSurface->Fill_Rect(Intersect(TacticalRect, Target_Laser_Rect(point2)), NormalDrawer->Convert_Pixel(RED));

		Rect tacticalr = TacticalRect;
		if (Clip_Line_To_Rect(point, point2, tacticalr)) {
			LogicalSurface->Draw_Dashed_Line(point, point2, NormalDrawer->Convert_Pixel(RED), _pattern, 7 * Frame % 16);
		}
	}
}

bool Is_Attack_Move_Armed(void);
bool Planning_Active(void);
void Planning_Send_Event(EventClass event);

// FUNCTION: GAMEMD 0x006FFBE0
bool TechnoClass::Player_Assign_Mission(MissionType order, AbstractClass * target, AbstractClass * destination, AbstractClass * nearby)
{
	bool attack_move = Is_Attack_Move_Armed() && CanAttackOnTheMove();
	if ((order == MISSION_MOVE || order == MISSION_ATTACK) && attack_move) {
		order = MISSION_ATTACK_MOVE;
	}

	if (Planning_Active()) {
		EventClass event(PlayerPtr->HeapID, TargetClass(this), order, target, destination, nearby);
		Planning_Send_Event(event);
		return(false);
	}

	if (AllowVoice) {
		if (order == MISSION_HARVEST) {
			VoiceHarvest();
		} else if (order == MISSION_ATTACK) {
			Response_Attack(target);
		} else if (order == MISSION_MOVE || order == MISSION_ATTACK_MOVE) {
			Response_Move();
		} else if (order == MISSION_ENTER) {
			VoiceEnter();
		} else if (order == MISSION_CAPTURE) {
			VoiceCapture();
		} else if (order == MISSION_UNLOAD) {
			VoiceDeploy();
		} else if (Techno_Type_Class()->VoiceSpecialAttack.Count() > 0) {
			QueueVoice(Techno_Type_Class()->VoiceSpecialAttack.Pick(NonCriticalRandomNumber()));
		}
	}

	{
		TargetClass dest(destination);
		TargetClass targ(target);
		Queue_Mission(TargetClass(this), order, targ, dest);
	}
	return(true);
}

void __fastcall Planning_Refuse_Event(EventClass * event);

// FUNCTION: GAMEMD 0x006FFE00
bool TechnoClass::ClickedEvent(int event)
{
	EventClass ev(PlayerPtr->HeapID, (unsigned char)event, TargetClass(this));
	if (Planning_Active()) {
		Planning_Refuse_Event(&ev);
		return(false);
	}
	OutList.Add(ev);
	return(true);
}

// FUNCTION: GAMEMD 0x006FFEC0
ActionType TechnoClass::What_Action(ObjectClass const * object, bool disallow_force) const
{
	if (Berzerk) {
		return(ACTION_NONE);
	}
	if (DirectRockerLinkedUnit != NULL && !Techno_Type_Class()->Pushy) {
		return(ACTION_NONE);
	}
	if (object == NULL) {
		return(ACTION_NONE);
	}

	if (IsBeingWarpedOut()) {
		if (Is_Weapon_Equipped() && House->Is_Player_Control() && object->Owner() != Owner()) {
			return(ACTION_NONE);
		}
		if (IsALoaner && IsOwnedByPlayer) {
			return(ACTION_NONE);
		}
		if (!object->CanBeSelected() || object->IsSelected) {
			return(ACTION_NONE);
		}
		return(ACTION_SELECT);
	}

	if (object == this && CurrentObject.Count() == 1 && object->AttachedBomb != NULL && object->AttachedBomb->OwnerHouse->Is_Player_Control()) {
		if (object->AttachedBomb->Is_Death_Bomb() == 1 && Rule->CanDetonateDeathBomb) {
			return(ACTION_DETONATE);
		}
		if (!object->AttachedBomb->Is_Death_Bomb() && Rule->CanDetonateTimeBomb) {
			return(ACTION_DETONATE);
		}
	}

	bool altdown = !disallow_force && (Keyboard->Down(Options.KeyForceMove1) || Keyboard->Down(Options.KeyForceMove2));
	bool ctrldown = !disallow_force && (Keyboard->Down(Options.KeyForceAttack1) || Keyboard->Down(Options.KeyForceAttack2));
	bool shiftdown = !disallow_force && (Keyboard->Down(Options.KeySelect1) || Keyboard->Down(Options.KeySelect2));

	if (shiftdown) {
		if (ctrldown) {
			ctrldown = false;
		} else if (House->Is_Player_Control() && !IsALoaner) {
			return(ACTION_TOGGLE_SELECT);
		}
	}

	if (object == this && CurrentObject.Count() == 1) {
		if (House->Is_Player_Control()) {
			return(ACTION_SELF);
		}
		if (CurrentObject.Count() == 1 && House->IsPlayerControl && Session.Type == GAME_NORMAL) {
			if (this != NULL && RTTI == RTTI_UNIT && ((UnitClass const *)this)->Class->MaxPassengers > 0 && Cargo.How_Many() > 0) {
				return(ACTION_SELF);
			}
			if (this != NULL && RTTI == RTTI_AIRCRAFT && ((AircraftClass const *)this)->Passenger) {
				return(ACTION_SELF);
			}
		}
	}

	if (House->Is_Player_Control() && House->Is_Ally(object) && RTTI != RTTI_AIRCRAFT && ctrldown) {
		if (altdown && Can_Player_Move()) {
			return(ACTION_GUARD_AREA);
		}
	}
	if (altdown && House->Is_Player_Control() && Can_Player_Move()) {
		return(ACTION_MOVE);
	}

	TechnoTypeClass const * ttype = Techno_Type_Class();
	int primary = What_Weapon_Should_I_Use((ObjectClass *)object);
	if (object->Not_Underground()) {
		WeaponTypeClass * weapon = Get_Class_Weapon_Data(primary)->Weapon;
		bool enemy;
		bool bomb_ok;
		bool show_attack;
		bool flag;
		bool cursor;
		bool nohouse;
		bool disg;

		if (Rule->AttackCursorOnDisguise || ((object->AbstractFlags & ABSTRACT_TECHNO) && (object->Techno_Type_Class()->PermaDisguise || ((object->AbstractFlags & ABSTRACT_TECHNO) && ((TechnoClass const *)object)->DisguiseBlinkTimer)))) {
			cursor = true;
		} else {
			cursor = false;
		}

		if (object->IsDisguisedAs(House) && !cursor) {
			disg = true;
		} else {
			disg = false;
		}
		if (disg && object->GetDisguiseHouse(true) == NULL) {
			nohouse = true;
		} else {
			nohouse = false;
		}
		bool can_disguise = CanDisguiseAs((ObjectClass *)object);

		if (!disg || (nohouse && can_disguise)) {
			show_attack = true;
		} else {
			show_attack = false;
		}

		bomb_ok = (weapon != NULL && weapon->WarheadPtr->IvanBomb && object->Techno_Type_Class() != NULL && object->Techno_Type_Class()->MaxPassengers > 0);

		if (weapon != NULL && weapon->WarheadPtr->Sonic && object->Is_Foot() && ((FootClass const *)object)->ParasiteEatingMe) {
			flag = true;
		} else {
			flag = false;
		}
		flag = (Techno_Type_Class()->AttackFriendlies || (Techno_Type_Class()->AttackCursorOnFriendlies && !bomb_ok) || flag);

		enemy = (!House->Is_Ally(object) || flag);

		if (disg && flag) {
			flag = true;
		} else {
			flag = false;
		}

		if (House->Is_Player_Control()) {
			if (ctrldown || (enemy && (show_attack || flag) && (object->Class_Of()->IsLegalTarget || can_disguise))) {
				flag = (RTTI == RTTI_INFANTRY && ((InfantryTypeClass const *)ttype)->IsCapture);
				if ((Is_Weapon_Equipped() || flag) && (Can_Player_Move() || In_Range((ObjectClass *)object, primary))) {
					bool infil_ok = false;
					if (flag) {
						if ((!((InfantryClass const *)this)->Class->IsAgent && object->RTTI == RTTI_BUILDING && ((BuildingClass const *)object)->Class->IsCaptureable) ||
							(((InfantryClass const *)this)->Class->IsAgent && object->RTTI == RTTI_BUILDING && ((BuildingClass const *)object)->Class->Spyable) ||
							(((InfantryClass const *)this)->Class->IsBomber && object->RTTI == RTTI_BUILDING && ((BuildingClass const *)object)->Class->CanC4)) {
							infil_ok = true;
						}
					}
					if (Can_Fire((ObjectClass *)object, primary, true) != FIRE_ILLEGAL || infil_ok || ctrldown) {
						return(ACTION_ATTACK);
					}
				}
			}
		}
	}

	if (Is_Weapon_Equipped() && House->Is_Player_Control() && object->Owner() != Owner()) {
		return(ACTION_NONE);
	}
	if (IsALoaner && IsOwnedByPlayer) {
		return(ACTION_NONE);
	}
	if (!object->CanBeSelected() || object->IsSelected || object->IsBeingWarpedOut()) {
		return(ACTION_NONE);
	}
	return(ACTION_SELECT);
}

// FUNCTION: GAMEMD 0x00700600
ActionType TechnoClass::What_Action(Cell const & cell, bool check_fog, bool disallow_force) const
{
	if (Berzerk) {
		return(ACTION_NONE);
	}
	if (DirectRockerLinkedUnit != NULL && !Techno_Type_Class()->Pushy) {
		return(ACTION_NONE);
	}

	CellClass const * cellptr = &Map[cell];
	OverlayTypeClass const * optr = NULL;

	bool ctrldown = !disallow_force && (Keyboard->Down(Options.KeyForceAttack1) || Keyboard->Down(Options.KeyForceAttack2));
	bool shiftdown = !disallow_force && (Keyboard->Down(Options.KeySelect1) || Keyboard->Down(Options.KeySelect2));
	bool altdown = !disallow_force && (Keyboard->Down(Options.KeyForceMove1) || Keyboard->Down(Options.KeyForceMove2));
	if (shiftdown && ctrldown) {
		shiftdown = false;
		ctrldown = false;
	}

	OverlayType overlay = OVERLAY_NONE;
	bool legal = false;
	if (IsBeingWarpedOut()) {
		return(ACTION_NONE);
	}
	if (IsWarpingIn()) {
		return(ACTION_NONE);
	}
	if (Scen->Special.IsFogOfWar && check_fog) {
		if (cellptr->FoggedObjects != NULL) {
			for (int index = 0; index < cellptr->FoggedObjects->Count(); index++) {
				FoggedObjectClass * fogged = (*cellptr->FoggedObjects)[index];
				if (fogged->CanDraw) {
					if (fogged->RTTI == RTTI_OVERLAY) {
						overlay = fogged->Overlay;
					} else if (fogged->RTTI == RTTI_BUILDING && (fogged->House == NULL || !PlayerPtr->Is_Ally(fogged->House)) && (fogged->Get_Head_Record_Object_Type() == NULL || fogged->Get_Head_Record_Object_Type()->IsLegalTarget)) {
						legal = true;
					}
				}
			}

			if (overlay != OVERLAY_NONE) {
				optr = OverlayTypes[overlay];
				goto overlay_done;
			}
		}
	}
	if (cellptr->Overlay != OVERLAY_NONE) {
		optr = OverlayTypes[cellptr->Overlay];
	}
overlay_done:

	bool renovator = Is_Renovator();
	if (House->Is_Player_Control() && ((ctrldown && altdown) || IsOnWaypointPatrol) && Can_Player_Move() && (Can_Player_Fire() || renovator)) {
		if (PlayerPtr->Waypoint_At(cell) != NULL || IsOnWaypointPatrol) {
			return(ACTION_PATROL_WAYPOINT);
		}
		return(ACTION_GUARD_AREA);
	}

	WeaponDataStruct const * wdata;
	if (House->Is_Player_Control() && (wdata = GetTurretWeapon()) != NULL && wdata->Weapon != NULL) {
		int primary = What_Weapon_Should_I_Use(&Map[cell]);

		bool destroyable = Map[cell].Is_Tile_Destroyable_Cliff();
		if (destroyable) {
			WeaponTypeClass * w = GetTurretWeapon()->Weapon;
			if (w->WarheadPtr->IsFire) {
				destroyable = false;
			}
		}

		if (ctrldown || (optr != NULL && optr->IsLegalTarget) || destroyable || legal) {
			WarheadTypeClass const * warhead = GetTurretWeapon()->Weapon->WarheadPtr;
			bool isally;
			if (cellptr->Owner != HOUSE_NONE) {
				isally = !Houses[cellptr->Owner]->Is_Ally(House);
			} else {
				isally = false;
			}

			VeinholeMonsterClass * monster = VeinholeMonsterClass::Get_Monster_At(cell);
			bool isvein = (monster != NULL && !monster->IsDead && monster->Strength > 0);

			if (ctrldown || optr == NULL || isvein || (isally && optr->IsWall && (warhead->IsWallDestroyer || (warhead->IsWoodDestroyer && optr->Armor == ARMOR_WOOD)))) {
				if (Can_Player_Move() || In_Range(Coord(cell, 0), primary)) {
					return(ACTION_ATTACK);
				}
			}
		}
		if (CanDisguiseAs(const_cast<CellClass *>(cellptr))) {
			if (Can_Player_Move() || In_Range(Coord(cell, 0), primary)) {
				return(ACTION_ATTACK);
			}
		}
	}

	if (House->Is_Player_Control() && (Can_Player_Move() || Is_Move_Override())) {
		if (Map.In_Local_Radar(cell, true)) {
			if (shiftdown) {
				return(ACTION_MOVE);
			}

			if (Is_Move_Override() && altdown) {
				return(ACTION_MOVE);
			}

			if (Can_Player_Move()) {
				if (check_fog || Can_Enter_Cell(&Map[cell], FACING_NONE, -1, NULL, true) <= MOVE_CLOAK) {
					return(ACTION_MOVE);
				}
				if (this != NULL && RTTI == RTTI_BUILDING && Techno_Type_Class()->UndeploysInto != NULL && Techno_Type_Class()->UndeploysInto->ResourceGatherer) {
					return(ACTION_MOVE);
				}
				if (Techno_Type_Class()->IsSubterranean && Can_Enter_Cell(&Map[cell], FACING_NONE, -1, NULL, false) <= MOVE_CLOAK) {
					return(ACTION_MOVE);
				}
			}
		}
		return(ACTION_NOMOVE);
	}

	return(ACTION_NONE);
}

// FUNCTION: GAMEMD 0x00700C40
bool TechnoClass::Can_Player_Move(void) const
{
	if (!House->Is_Player_Control()) {
		return(false);
	}
	if (IsUnderEMP()) {
		return(false);
	}
	if (BunkerLinkedItem != NULL) {
		return(false);
	}
	if (Techno_Type_Class()->Spawned) {
		return(false);
	}
	if (IsParalyzed()) {
		return(false);
	}
	if (!IsNotWarping()) {
		return(false);
	}
	if (SlaveOwner != NULL) {
		return(false);
	}
	if (Deactivated) {
		return(false);
	}
	if (SpawnManager != NULL && SpawnManager->CountLaunchingSpawns() > 0) {
		if (SpawnManager->CountLaunchingSpawns() < Techno_Type_Class()->SpawnsNumber) {
			return(false);
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x00700D10
bool TechnoClass::Can_Attack_Now(void) const
{
	if (this != NULL && Fetch_RTTI() == RTTI_UNIT) {
		FootClass const * foot = (FootClass const *)this;
		if ((foot->CurrentTube >= TUBE_FIRST && foot->Deploy_To_Fire()) || IsUnderEMP()) {
			return(false);
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x00700D50
bool TechnoClass::Can_Deploy_Now(void) const
{
	Cell cell = PositionCell;
	CellClass * cellptr = &Map[cell];
	if (cellptr != NULL && cellptr->Is_Near_Tunnel_NW()) return(false);

	switch (Fetch_RTTI()) {
		case RTTI_BUILDING:
			return(((BuildingClass const *)this)->Class->Is_Deployable());
		case RTTI_UNIT: {
			UnitClass const * unit = (UnitClass const *)this;
			if (IsUnderEMP() || unit->CurrentTube >= TUBE_FIRST) return(false);
			if (unit->Class->DeploysInto == NULL && unit->Class->Max_Passengers() == 0 && !unit->Class->IsSimpleDeployer && BunkerLinkedItem == NULL && !unit->Has_Deploy_Fire()) return(false);
			if (unit->Class->DeploysInto != NULL && unit->ParasiteEatingMe != NULL) return(false);
			if (unit->Class->DeploysInto != NULL && unit->Class->DeploysInto->IsConstructionYard && MindControlledBy != NULL) return(false);
			if (unit->Class->Max_Passengers() > 0) {
				if (IsOnBridge) return(false);
				Cell here = PositionCell;
				CellClass * hereptr = &Map[here];
				if (hereptr != NULL) {
					CellClass * south = &Map[Adjacent_Cell(here, FACING_S)];
					CellClass * north = &Map[Adjacent_Cell(here, FACING_N)];
					CellClass * east = &Map[Adjacent_Cell(here, FACING_E)];
					CellClass * west = &Map[Adjacent_Cell(here, FACING_W)];
					if (hereptr->IsUnderBridge ||
						south != NULL && south->IsUnderBridge ||
						west != NULL && west->IsUnderBridge ||
						east != NULL && east->IsUnderBridge ||
						north != NULL && north->IsUnderBridge) return(false);
				}
				if (House->IsHuman && hereptr->Land_Type() == LAND_WATER) return(false);
				if (Get_Cell_Ptr()->Cell_Building() != NULL && !Get_Cell_Ptr()->Cell_Building()->Class->Bunker) return(false);
			}
			break;
		}
		case RTTI_INFANTRY: {
			InfantryClass const * infantry = (InfantryClass const *)this;
			if (infantry->Has_Undeploy_Delay() && (infantry->Is_Deploying() || infantry->Doing == DO_UNDEPLOY)) return(false);
			if (infantry->Has_Undeploy_Delay() && infantry->Arm) return(false);
			return(infantry->Is_Deployer());
		}
		default:
			if (IsUnderEMP() || TClass->Max_Passengers() == 0) return(false);
			break;
	}
	return(true);
}

// FUNCTION: GAMEMD 0x007010D0
bool TechnoClass::Can_Player_Fire(void) const
{
	if (!Deactivated && House->Is_Player_Control()) {
		WeaponDataStruct const * weapon = GetTurretWeapon();
		if (weapon != NULL && weapon->Weapon != NULL && !IsUnderEMP()) {
			return(true);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00701120
bool TechnoClass::Is_Weapon_Equipped(void) const
{
	WeaponDataStruct const * weapon = GetTurretWeapon();
	return(weapon != NULL && weapon->Weapon != NULL);
}

// FUNCTION: GAMEMD 0x00701140
bool TechnoClass::Can_Repair(void) const
{
	if (Fetch_RTTI() != RTTI_BUILDING) {
		return(false);
	}
	return(Techno_Type_Class()->IsRepairable && Strength != Class_Of()->MaxStrength);
}

// FUNCTION: GAMEMD 0x00701190
bool TechnoClass::IsPowerOnline(void) const
{
	return(false);
}

// FUNCTION: GAMEMD 0x007011A0
int TechnoClass::Elevation_Bonus(void)
{
	if (In_Air()) {
		return(0);
	}
	int increment = Rule->ElevationIncrement;
	if (increment == 0) {
		return(0);
	}
	double bonus = Rule->ElevationIncrementBonus;
	Cell where = Center_Coord().As_Cell();
	CellClass * cell = &Map[where];
	int lowest = Map.Get_Max_Level();
	int diff = (cell->Height - lowest) / increment;
	double scaled = diff * bonus;
	double cap = Rule->ElevationBonusCap;
	scaled = (scaled < cap) ? scaled : Rule->ElevationBonusCap;
	int height = cell->Height * LEVEL_LEPTON_H;
	int lift = (int)scaled * CELL_LEPTON;
	return((int)fastmath::sqrt(lift * lift + height * height));
}

static inline int Passenger_Range(TechnoClass const * transport)
{
	int range = INT_MAX;
	TechnoClass * passenger = transport->Cargo.Attached_Object();
	if (passenger != NULL) {
		do {
			WeaponTypeClass * weapon = passenger->GetTurretWeapon()->Weapon;
			if (weapon != NULL && weapon->Range < range) {
				range = weapon->Range;
			}
			passenger = (TechnoClass *)passenger->Next;
		} while (passenger != NULL && (passenger->AbstractFlags & ABSTRACT_FOOT));
	}
	return(range);
}

// FUNCTION: GAMEMD 0x007012C0
int TechnoClass::Weapon_Range(int which) const
{
	WeaponTypeClass * weapon = Get_Class_Weapon_Data(which)->Weapon;
	if (weapon != NULL) {
		int range = weapon->Range;
		if (Techno_Type_Class()->OpenTopped) {
			return((range < Passenger_Range(this)) ? range : Passenger_Range(this));
		}
		return(range);
	}
	return(0);
}

// FUNCTION: GAMEMD 0x007013A0
void TechnoClass::Override_Mission(MissionType mission, AbstractClass * tarcom, AbstractClass * navcom)
{
	SuspendedTarCom = TarCom;
	MissionClass::Override_Mission(mission, tarcom, navcom);
	Assign_Target(tarcom);
}

// FUNCTION: GAMEMD 0x007013E0
bool TechnoClass::Restore_Mission(void)
{
	if (MissionClass::Restore_Mission()) {
		Assign_Target(SuspendedTarCom);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00701410
void TechnoClass::Renovate(void)
{
	Mark(MARK_CHANGE);
	int max_strength = Techno_Type_Class()->MaxStrength;
	Strength = max_strength;
	EstimatedHealth = max_strength;
	if (Fetch_RTTI() == RTTI_BUILDING) {
		Repair(0);
		((BuildingClass *)this)->Set_Anim_Damage_State(HealthRatio <= Rule->ConditionYellow);
		VocClass::PlayAt(Rule->BuildingRepairedSound, Center_Coord(), NULL);
	}
}


extern void __fastcall Planning_Cancel_Token(TechnoClass * techno);

// FUNCTION: GAMEMD 0x007014A0
bool TechnoClass::Captured(HouseClass * newowner, bool announce)
{
	if (newowner != House) {
		if (House == PlayerPtr && IsSelected) {
			Unselect();
		}
		Assign_Target(NULL);
		Assign_Destination(NULL, true);
		if (!(this != NULL && Fetch_RTTI() == RTTI_UNIT && As_Unit(this)->Is_Deploy_In_Progress())) {
			ArchivedTarget = NULL;
		}
		if (CurrentMission != MISSION_DECONSTRUCTION) {
			if (!(this != NULL && Fetch_RTTI() == RTTI_UNIT && As_Unit(this)->Class->IsSimpleDeployer) || CurrentMission != MISSION_UNLOAD) {
				QueueMission(MISSION_GUARD, true);
			}
		}
		if (SpawnManager != NULL) {
			SpawnManager->KillNodes();
		}
		Planning_Cancel_Token(this);
		if (!IsInLimbo) {
			House->Tracking_Active_Remove(this, false);
		}
		Record_The_Kill(NULL);
		newowner->PointTotal += Techno_Type_Class()->Cost_Of(House);
		House->Tracking_Remove(this);
		newowner->Tracking_Add(this);
		switch (Fetch_RTTI()) {
			case RTTI_BUILDING:
				if (!Techno_Type_Class()->DontScore) {
					newowner->BuildingsKilled[Owner()]++;
				}
				break;
			case RTTI_UNIT:
			case RTTI_AIRCRAFT:
			case RTTI_INFANTRY:
				if (!Techno_Type_Class()->DontScore) {
					newowner->UnitsKilled[Owner()]++;
				}
				break;
			default:
				break;
		}
		House->WhoLastHurtMe = newowner->Class->House;
		if (!IsInLimbo) {
			Mark(MARK_UP);
		}
		Remove_Target();
		if (!IsInLimbo) {
			Mark(MARK_DOWN_FORCED);
		}
		CellClass * cell = NULL;
		if (!IsInLimbo) {
			if (!Is_Foot()) {
				cell = &Map[Coord(Position)];
			} else {
				cell = &Map[((FootClass *)this)->LastAdjacencyCell];
			}
			if (cell != NULL) {
				cell->Adjust_Threat(Owner(), -ThreatPosed);
				ThreatPosed = 0;
			}
			RemoveSight(false, false, false, NULL);
		}
		House = newowner;
		IsOwnedByPlayer = (House == PlayerPtr && PlayerPtr != NULL);
		if (!IsInLimbo) {
			if (cell != NULL) {
				cell->Adjust_Threat(Owner(), ThreatPosed = Risk());
			}
			House->Tracking_Active_Add(this, true);
		}
		OriginallyOwnedByHouse = NULL;
		if (CurrentMission == MISSION_RESCUE || MissionQueue == MISSION_RESCUE) {
			Set_Mission(MISSION_GUARD);
		}
		if (!IsInLimbo) {
			if (!(Fetch_RTTI() == RTTI_BUILDING && CurrentMission == MISSION_UNLOAD && ((BuildingClass *)this)->Class->IsWeaponsFactory)) {
				TechnoClass * radio;
				if (Radio_Link(0) == NULL || (radio = Radio_Link(0))->Fetch_RTTI() != RTTI_BUILDING || !((BuildingClass *)radio)->Class->IsWeaponsFactory) {
					Assign_Destination(NULL, true);
					Assign_Target(NULL);
					Enter_Idle_Mode(false, true);
				}
			}
			if (IsRadarTracked) {
				Radar_Untrack();
				Radar_Track();
			}
			UpdateSight(false, false, false, NULL, 0);
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x007018C0
void TechnoClass::Set_Owner(HouseClass * newowner)
{
	House = newowner;
	IsOwnedByPlayer = (newowner == PlayerPtr && PlayerPtr != NULL);
}

static inline void Stop_Drain(TechnoClass * drainer);

// FUNCTION: GAMEMD 0x00701900
ResultType TechnoClass::Take_Damage(int & damage, int distance, WarheadTypeClass const * warhead, TechnoClass * source, bool forced, bool no_crew, HouseClass * house)
{
	bool negative = damage < 0;

	if (!forced && !negative) {
		damage = (int)((double)damage / (House->GetArmorMultiplier(Techno_Type_Class()) * ArmorBias));
		if (Has_Ability(ABILITY_STRONGER)) {
			damage = (int)(damage / Rule->VeteranArmor);
		}
		if (damage < 1) {
			damage = 1;
		}
		if (source != NULL) {
			if (Techno_Type_Class()->IsTypeImmune) {
				if (Techno_Type_Class() == source->Techno_Type_Class() && House == source->House) {
					return(RESULT_NONE);
				}
			}
		}
	}

	if (IsIronCurtained() && !forced && !negative) {
		if (ForceShielded == 1) {
			Combat_Lighting(Position, damage * 2, warhead, true, SPOTLIGHT_NO_RED | SPOTLIGHT_NO_GREEN);
		} else {
			Combat_Lighting(Position, damage * 2, warhead, true, SPOTLIGHT_NO_COLOR);
		}
		damage = 0;
		return(RESULT_NONE);
	}

	if (IsBeingWarpedOut() && !forced) {
		damage = 0;
		return(RESULT_NONE);
	}

	if (Techno_Type_Class()->DamageReducesReadiness) {
		double ratio = (double)damage / Techno_Type_Class()->MaxStrength * Techno_Type_Class()->ReadinessReductionMultiplier;
		Ammo = (int)(Ammo - Techno_Type_Class()->MaxAmmo * ratio);
		if (Ammo < 0) {
			Ammo = 0;
		}
		StartReloading();
	}

	if (BunkerLinkedItem != NULL && !forced) {
		if (Fetch_RTTI() == RTTI_BUILDING) {
			if (warhead != NULL && warhead->PenetratesBunker) {
				damage = 0;
				return(RESULT_NONE);
			}
		} else if (warhead != NULL && !warhead->PenetratesBunker && Get_Cell_Ptr()->Cell_Building() == BunkerLinkedItem) {
			damage = 0;
			return(RESULT_NONE);
		}
	}

	if (warhead != NULL) {
		if (warhead->Radiation && Techno_Type_Class()->ImmuneToRadiation) {
			damage = 0;
			return(RESULT_NONE);
		}
		if (warhead->PsychicDamage && Techno_Type_Class()->ImmuneToPsionicWeapons) {
			damage = 0;
			return(RESULT_NONE);
		}
		if (warhead->Poison && Techno_Type_Class()->ImmuneToPoison) {
			damage = 0;
			return(RESULT_NONE);
		}
		if (!warhead->AffectsAllies && source != NULL && source->House->Is_Ally(House)) {
			damage = 0;
			return(RESULT_NONE);
		}
		if (warhead->Psychedelic) {
			if (House->Is_Ally(house)) {
				return(RESULT_NONE);
			}
			if (Techno_Type_Class()->ImmuneToPsionics) {
				return(RESULT_NONE);
			}
			if (this != NULL && Fetch_RTTI() == RTTI_BUILDING) {
				return(RESULT_NONE);
			}
			BerzerkDurationLeft = damage = Modify_Damage(damage, warhead, Class_Of()->Armor, 0);
			if (!Berzerk) {
				Berzerk = true;
				if (this != NULL && (AbstractFlags & ABSTRACT_FOOT)) {
					((FootClass *)this)->Remove_From_Team();
				}
				Assign_Target(NULL);
				QueueMission(MISSION_HUNT, false);
			}
			return(RESULT_LIGHT);
		}
	}

	ResultType result = ObjectClass::Take_Damage(damage, distance, warhead, source, forced, no_crew, house);

	if (source != NULL) {
		House->Add_Anger((int)(Techno_Type_Class()->Raw_Cost() * ((double)damage / Techno_Type_Class()->MaxStrength)), source->House);
	}

	if (result == RESULT_DESTROYED && Fetch_RTTI() == RTTI_BUILDING && warhead != NULL && warhead->CausesDelayKill) {
		BuildingClass * building = (this == NULL) ? NULL : As_Building(this);
		if (building->Class->EligibleForDelayKill) {
			int frames = warhead->DelayKillFrames;
			int delay = (int)(frames + (warhead->DelayKillAtMax * (double)frames - frames) / (double)((int)warhead->SpreadFactor * CELL_LEPTON) * distance);
			if (!building->IsGoingToBlow || delay < building->CountDown) {
				building->IsGoingToBlow = true;
				building->CountDown = delay;
			}
			IsActive = true;
			Strength = 1;
			result = RESULT_ALREADY_DESTROYED;
		}
	}

	if (result == RESULT_ALREADY_DESTROYED) {
		return(RESULT_ALREADY_DESTROYED);
	}

	if (result != RESULT_NONE) {
		RadarFlashTimer = Rule->RadarCombatFlashTime;
	}

	if (result != RESULT_NONE && result != RESULT_DESTROYED && Techno_Type_Class()->CanDisguise && !Techno_Type_Class()->PermaDisguise) {
		if (IsDisguised()) {
			ClearDisguise();
		}
		InfantryBlinkTimer = damage * 2;
	}

	if (Strength == 0) {
		result = RESULT_DESTROYED;
	}

	switch (result) {
		case RESULT_DESTROYED:
			if (SlaveManager != NULL) {
				SlaveManager->Killed(source);
			}
			if (DrainTarget != NULL) {
				Stop_Drain(this);
			}
			if (DrainingMe != NULL) {
				Stop_Drain(DrainingMe);
			}
			if (CaptureManager != NULL) {
				CaptureManager->FreeAll();
			}

			if (Techno_Type_Class()->VoiceDie.Count() > 0 && House->Is_Player_Control()) {
				VocClass::PlayAt(Techno_Type_Class()->VoiceDie.Pick(NonCriticalRandomNumber()), PositionCoord);
			}
			if (Techno_Type_Class()->DieSound.Count() > 0) {
				VocClass::PlayAt(Techno_Type_Class()->DieSound.Pick(NonCriticalRandomNumber()), PositionCoord);
			}

			SendToEachLink(RADIO_OVER_OUT);
			Stun();

			if (ParticleSystems[0] != NULL) {
				ParticleSystems[0]->Delete_Me();
				ParticleSystems[0] = NULL;
			}

			if (!(HeightAGL <= 10 && IsToExplode && Map[Get_Coord()].Land_Type() == LAND_WATER)) {
				if (Techno_Type_Class()->MaxDebris > 0) {
					int remaining = Random_Pick(Techno_Type_Class()->MinDebris, Techno_Type_Class()->MaxDebris - 1);
					if (Techno_Type_Class()->DebrisTypes.Count() > 0) {
						int index = 0;
						while (remaining > 0) {
							int count = abs((int)Scen->RandomNumber) % (Techno_Type_Class()->DebrisMaximums[index] + 1);
							if (count >= remaining) {
								count = remaining;
							}
							for (int j = 0; j < count; j++) {
								new VoxelAnimClass(Techno_Type_Class()->DebrisTypes[index], Center_Coord(), House);
							}
							remaining -= count;
							index++;
							if (index >= Techno_Type_Class()->DebrisTypes.Count()) {
								index = 0;
							}
						}
					}
					if (Techno_Type_Class()->DebrisAnims.Count() > 0) {
						for (int i = 0; i < remaining; i++) {
							new AnimClass(Techno_Type_Class()->DebrisAnims[Random_Pick(0, Techno_Type_Class()->DebrisAnims.Count() - 1)], Center_Coord() + Coord(0, 0, 20), 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), 0, false);
						}
					} else if (Techno_Type_Class()->DebrisTypes.Count() == 0) {
						for (int i = 0; i < remaining; i++) {
							new AnimClass(Rule->MetallicDebris[Random_Pick(0, Rule->MetallicDebris.Count() - 1)], Center_Coord() + Coord(0, 0, 20), 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), 0, false);
						}
					}
				}

				WeaponTypeClass const * weapon = Get_Class_Weapon_Data(CurrentWeaponNumber)->Weapon;
				if (Techno_Type_Class()->IsExploding || Has_Ability(ABILITY_EXPLODES) || (weapon != NULL && weapon->Suicide)) {
					Kill_Cargo(source);
					FireDeathWeapon(0);
				}
			}

			if (AttachedBomb != NULL) {
				AttachedBomb->Detonate();
			}
			break;

		case RESULT_HALF: {
			TechnoTypeClass const * ttype = Techno_Type_Class();
			if (ttype->VoiceFeedback.Count() > 0 && NonCriticalRandomNumber(0, 99) < 30 && House->Is_Player_Control()) {
				int pick = NonCriticalRandomNumber();
				VocClass::PlayAt(ttype->VoiceFeedback.Pick(pick), Center_Coord());
			}
			break;
		}

		case RESULT_NONE:
			break;

		case RESULT_MAJOR:
			break;

		default:
			if (Techno_Type_Class()->DamageSound != VOC_NONE) {
				VocClass::PlayIndexAtPos(Techno_Type_Class()->DamageSound, PositionCoord, 0);
			}
			if (Techno_Type_Class()->DamageSound != VOC_NONE) {
				VocClass::PlayIndexAtPos(Techno_Type_Class()->DamageSound, PositionCoord, 0);
			}
			if ((Techno_Type_Class()->IsToProtect || IsNeedingRescue) && !House->Is_Human_Player()) {
				if (source != NULL) {
					Base_Is_Attacked(source);
				}
			}
			break;
	}

	if (result != RESULT_DESTROYED) {
		if (source != NULL) {
			if (!House->Is_Ally(source)) {
				IsTickedOff = true;
			}
		}
		Do_Shimmer();

		if (HealthRatio > Rule->ConditionYellow) {
			if (ParticleSystems[3] != NULL) {
				ParticleSystems[3]->Delete_Me();
			}
		} else if (result == RESULT_HALF || result == RESULT_MAJOR) {
			DynamicVectorClass<ParticleSystemTypeClass const *> systems;

			for (int index = Techno_Type_Class()->DamageParticleSystems.Count() - 1; index >= 0; index--) {
				if (Techno_Type_Class()->DamageParticleSystems[index]->BehavesLike == PSYS_BEHAVIOR_SMOKE) {
					systems.Add(Techno_Type_Class()->DamageParticleSystems[index]);
				}
			}

			if (ParticleSystems[3] == NULL && systems.Count() > 0 && HeightAGL > -10) {
				Coord spawn = Techno_Type_Class()->GetParticleSysOffset();
				ParticleSystems[3] = new ParticleSystemClass(systems[Scen->RandomNumber(0, systems.Count() - 1)], PositionCoord + spawn, NULL, this, COORD_NONE, NULL);
			}
		}

		if (!negative) {
			if (Is_Allowed_To_Retaliate(source, (WarheadTypeClass *)warhead)) {
				if (source != NULL) {
					int which = What_Weapon_Should_I_Use(source);
					if (In_Range(source, which) || !House->Is_Human_Player() || (double)Distance_To(source) <= ((double)Techno_Type_Class()->SightRange + 0.5) * CELL_LEPTON) {
						Override_Mission(MISSION_ATTACK, source, NULL);
					}
				}

				if (this != NULL && (AbstractFlags & ABSTRACT_FOOT)) {
					FootClass * foot = (FootClass *)this;
					if (TarCom == NULL && foot->NavCom == NULL) {
						if (Rule->IsScatter || Has_Ability(ABILITY_SCATTER)) {
							Scatter(COORD_NONE, true, false);
						}
					}
				}
			} else if (this != NULL && (AbstractFlags & ABSTRACT_FOOT)) {
				FootClass * foot = (FootClass *)this;
				if (Current_Mission_Control().IsScatter && !IsTethered && !foot->Locomotion->Is_Moving() && TarCom == NULL && foot->NavCom == NULL && Fetch_RTTI() != RTTI_AIRCRAFT) {
					if (!House->Is_Human_Player() || Rule->IsScatter || Has_Ability(ABILITY_SCATTER)) {
						Scatter(COORD_NONE, true, false);
					}
				}
			}
		}
	}
	return(result);
}


// FUNCTION: GAMEMD 0x00702D40
void TechnoClass::Record_The_Kill(TechnoClass * destroyer)
{
	int total_recorded = 0;
	int points = Techno_Type_Class()->Cost_Of(House);
	if (IsActive && Tag && destroyer) Tag->Spring(TEVENT_ATTACKED, this);
	if (IsActive && Tag && destroyer) Tag->Spring(TEVENT_DISCOVERED, this);
	if (IsActive && Fetch_RTTI() != RTTI_UNIT) {
		if (IsActive && Tag && destroyer) Tag->Spring(TEVENT_DESTROYED, this);
		if (IsActive && Tag) Tag->Spring(TEVENT_DESTROYED_ANY, this);
		if (IsActive && Tag) Tag->Spring(TEVENT_DESTROYED_ANY_X, this);
	}
	if (!Techno_Type_Class()->DontScore) {
		if (destroyer != NULL) {
			if (destroyer->House->Is_Ally(this)) {
				points = 0;
			} else if (Veterancy.Is_Veteran()) {
				points += points;
			} else if (Veterancy.Is_Elite()) {
				points *= 3;
			}
			if (destroyer->InOpenToppedTransport && destroyer->Transporter != NULL && destroyer->Transporter->Techno_Type_Class()->IsTrainable) {
				destroyer->Transporter->Veterancy.Made_A_Kill(destroyer->Transporter->Techno_Type_Class()->Cost_Of(House), points);
			} else if (destroyer->Techno_Type_Class()->IsTrainable) {
				destroyer->Veterancy.Made_A_Kill(destroyer->Techno_Type_Class()->Cost_Of(House), points);
			} else if (destroyer->Techno_Type_Class()->MissileSpawn) {
				if (destroyer->SpawnOwner != NULL && destroyer->SpawnOwner->Techno_Type_Class()->IsTrainable) {
					destroyer->SpawnOwner->Veterancy.Made_A_Kill(destroyer->SpawnOwner->Techno_Type_Class()->Cost_Of(House), points);
				}
			} else if (destroyer->CanOccupyFire() && destroyer->Fetch_RTTI() == RTTI_BUILDING) {
				BuildingClass * building = (BuildingClass *)((destroyer->Fetch_RTTI() == RTTI_BUILDING) ? destroyer : NULL);
				InfantryClass * occupant = building->Occupants[building->FiringOccupantIndex];
				occupant->Veterancy.Made_A_Kill(occupant->Class->Cost_Of(House), points);
			}
			House->WhoLastHurtMe = destroyer->Owner();
			destroyer->House->PointTotal += points;
		}
		switch (Fetch_RTTI()) {
			case RTTI_BUILDING:
				if (!Techno_Type_Class()->IsInsignificant) {
					if (((BuildingClass *)this)->WhoLastHurtMe != HOUSE_NONE) {
						House->BuildingsLost++;
					}
					if (destroyer != NULL && !Techno_Type_Class()->DontScore) {
						destroyer->House->DestroyedBuildings.Increment_Unit_Total(((BuildingClass *)this)->Class->HeapID);
						destroyer->House->BuildingsKilled[Owner()]++;
					}
					if (Map.Is_Player_Names()) {
						Map.Redraw_Radar(false);
					}
				}
				break;
			case RTTI_AIRCRAFT:
				if (destroyer != NULL && !Techno_Type_Class()->DontScore) {
					destroyer->House->DestroyedAircraft.Increment_Unit_Total(((AircraftClass *)this)->Class->HeapID);
					total_recorded++;
				}
			case RTTI_INFANTRY:
				if (destroyer != NULL && !total_recorded && !Techno_Type_Class()->DontScore) {
					destroyer->House->DestroyedInfantry.Increment_Unit_Total(((InfantryClass *)this)->Class->HeapID);
					total_recorded++;
				}
			case RTTI_UNIT:
				if (destroyer != NULL && !total_recorded && !Techno_Type_Class()->DontScore) {
					destroyer->House->DestroyedUnits.Increment_Unit_Total(((UnitClass *)this)->Class->HeapID);
					total_recorded++;
				}
				House->UnitsLost++;
				if (destroyer != NULL && !Techno_Type_Class()->DontScore) {
					destroyer->House->UnitsKilled[Owner()]++;
				}
				if (Map.Is_Player_Names()) {
					Map.Redraw_Radar(false);
				}
				break;
			default:
				break;
		}
	}
}


// FUNCTION: GAMEMD 0x00703230
void TechnoClass::Record_House_Kill(HouseClass * source)
{
	int total_recorded = 0;
	int points = Techno_Type_Class()->Cost_Of(House);
	if (IsActive && Tag && source) Tag->Spring(TEVENT_ATTACKED, this);
	if (IsActive && Tag && source) Tag->Spring(TEVENT_DISCOVERED, this);
	if (IsActive && Fetch_RTTI() != RTTI_UNIT) {
		if (IsActive && Tag && source) Tag->Spring(TEVENT_DESTROYED, this);
		if (IsActive && Tag) Tag->Spring(TEVENT_DESTROYED_ANY, this);
		if (IsActive && Tag) Tag->Spring(TEVENT_DESTROYED_ANY_X, this);
	}
	if (source != NULL) {
		if (source->Is_Ally(this)) {
			points = 0;
		} else if (Veterancy.Is_Veteran()) {
			points += points;
		} else if (Veterancy.Is_Elite()) {
			points *= 3;
		}
		House->WhoLastHurtMe = source->HeapID;
		source->PointTotal += points;
	}
	switch (Fetch_RTTI()) {
		case RTTI_BUILDING:
			if (!Techno_Type_Class()->IsInsignificant) {
				if (((BuildingClass *)this)->WhoLastHurtMe != HOUSE_NONE) {
					House->BuildingsLost++;
				}
				if (source != NULL) {
					if (!Techno_Type_Class()->DontScore) {
						source->DestroyedBuildings.Increment_Unit_Total(((BuildingClass *)this)->Class->HeapID);
						source->BuildingsKilled[Owner()]++;
					}
				}
				if (Map.Is_Player_Names()) {
					Map.Redraw_Radar(false);
				}
			}
			break;
		case RTTI_AIRCRAFT:
			if (source != NULL && !Techno_Type_Class()->DontScore) {
				source->DestroyedAircraft.Increment_Unit_Total(((AircraftClass *)this)->Class->HeapID);
				total_recorded++;
			}
		case RTTI_INFANTRY:
			if (source != NULL && !total_recorded && !Techno_Type_Class()->DontScore) {
				source->DestroyedInfantry.Increment_Unit_Total(((InfantryClass *)this)->Class->HeapID);
				total_recorded++;
			}
		case RTTI_UNIT:
			if (source != NULL && !total_recorded && !Techno_Type_Class()->DontScore) {
				source->DestroyedUnits.Increment_Unit_Total(((UnitClass *)this)->Class->HeapID);
				total_recorded++;
			}
			House->UnitsLost++;
			if (source != NULL && !Techno_Type_Class()->DontScore) {
				source->UnitsKilled[Owner()]++;
			}
			if (Map.Is_Player_Names()) {
				Map.Redraw_Radar(false);
			}
			break;
		default:
			break;
	}
}

// FUNCTION: GAMEMD 0x00703590
Cell TechnoClass::Nearby_Location(TechnoClass const * techno) const
{
	SpeedType speed = Techno_Type_Class()->Speed;
	if (speed == SPEED_WINGED) {
		speed = SPEED_TRACK;
	}
	Cell cell;
	if (techno != NULL) {
		cell = techno->Center_Coord().As_Cell();
	} else {
		cell = Center_Coord().As_Cell();
	}
	MZoneType mzone = Techno_Type_Class()->MZone;
	int zone = mzone != MZONE_NONE ? Map.Get_Cell_Zone(&cell, mzone, IsOnBridge) : -1;
	return(Map.Nearby_Location(cell, speed, zone, mzone, IsOnBridge));
}

// FUNCTION: GAMEMD 0x007036C0
void TechnoClass::Do_Uncloak(bool silent)
{
	if (Cloak == CLOAKED || Cloak == CLOAKING) {
		Cloak = UNCLOAKING;
		CloakingDevice.Set_Stage(Rule->CloakingStages - 1);
		CloakingDevice.Set_Rate(Techno_Type_Class()->CloakingSpeed);
		CloakingDevice.Set_Step(-1);
		if (!silent) {
			VocClass::PlayAt(Rule->CloakSound, PositionCoord);
		}
	}
}

// FUNCTION: GAMEMD 0x00703770
void TechnoClass::Do_Cloak(bool silent)
{
	if (Cloak == UNCLOAKED || Cloak == UNCLOAKING) {
		Detach_All(false);
		Cloak = CLOAKING;
		CloakingDevice.Set_Stage(0);
		CloakingDevice.Set_Rate(Techno_Type_Class()->CloakingSpeed);
		CloakingDevice.Set_Step(1);
		if (!silent) {
			VocClass::PlayAt(Rule->CloakSound, PositionCoord);
		}
		if (House != PlayerPtr && IsSelected) {
			Unselect();
		}
	}
}

// FUNCTION: GAMEMD 0x00703850
void TechnoClass::Do_Shimmer(void)
{
	Do_Uncloak();
}

// FUNCTION: GAMEMD 0x00703860
VisualType TechnoClass::Visual_Character(bool raw, HouseClass const * house) const
{
	if (Techno_Type_Class()->IsInvisible && IsOwnedByPlayer) return(VISUAL_NORMAL);
	if (Techno_Type_Class()->IsInvisible && !IsOwnedByPlayer && !Debug_Map) return(VISUAL_HIDDEN);
	if (Cloak == UNCLOAKED || Debug_Map || Fetch_RTTI() == RTTI_BUILDING) return(VISUAL_NORMAL);
	if (Cloak == CLOAKED) {
		if (raw && house != NULL && Map[PositionCoord.As_Cell()].Is_Sensed(house->HeapID)) return(VISUAL_SHADOWY);
		if (!raw && !MainWindow) return(VISUAL_SHADOWY);
		if (!raw && IsOwnedByPlayer) return(VISUAL_SHADOWY);
		if (!raw && Map[PositionCoord.As_Cell()].Is_Sensed(PlayerPtr->HeapID)) return(VISUAL_SHADOWY);
		if (!raw && (Session.Type != GAME_NORMAL && House != NULL && PlayerPtr != NULL && PlayerPtr->Is_Ally(House) && House->Is_Ally(PlayerPtr))) return(VISUAL_SHADOWY);
		return(VISUAL_HIDDEN);
	}
	int stage = CloakingDevice.Fetch_Stage();
	if (stage <= 0) {
		return(VISUAL_NORMAL);
	}
	stage = double(stage) / Rule->CloakingStages * 256;
	if (stage < 0x0040) return(VISUAL_INDISTINCT);
	if (stage < 0x0080) return(VISUAL_DARKEN);
	if (stage < 0x00C0) return(VISUAL_SHADOWY);
	if (!raw && IsOwnedByPlayer) return(VISUAL_SHADOWY);
	if (stage < 0x00FF) return(VISUAL_RIPPLE);
	return(VISUAL_HIDDEN);
}

// FUNCTION: GAMEMD 0x00703B10
bool TechnoClass::Is_Z_Fudge_Bridge(void) const
{
	Cell cell = Get_Cell();
	CellClass * cptr = &Map[cell];

	if (cptr != NULL && !IsOnBridge) {
		CellClass * south = &Map[Adjacent_Cell(cell, FACING_S)];
		CellClass * north = &Map[Adjacent_Cell(cell, FACING_N)];
		CellClass * east = &Map[Adjacent_Cell(cell, FACING_E)];
		CellClass * west = &Map[Adjacent_Cell(cell, FACING_W)];

		if (cptr->IsUnderBridge ||
			(south != NULL && south->IsUnderBridge && south->IsBridgeEastWest) ||
			(west != NULL && west->IsUnderBridge && !west->IsBridgeEastWest) ||
			(east != NULL && east->IsUnderBridge && !east->IsBridgeEastWest) ||
			(north != NULL && north->IsUnderBridge && north->IsBridgeEastWest)) {
			return(true);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00703CC0
bool TechnoClass::Was_Z_Fudge_Bridge(void) const
{
	Cell cell = Get_Cell();
	CellClass * cptr = &Map[cell];

	if (cptr != NULL && !IsOnBridge) {
		CellClass * south = &Map[Adjacent_Cell(cell, FACING_S)];
		CellClass * north = &Map[Adjacent_Cell(cell, FACING_N)];
		CellClass * east = &Map[Adjacent_Cell(cell, FACING_E)];
		CellClass * west = &Map[Adjacent_Cell(cell, FACING_W)];

		if (cptr->WasUnderBridge ||
			(south != NULL && south->WasUnderBridge && south->IsBridgeEastWest) ||
			(west != NULL && west->WasUnderBridge && !west->IsBridgeEastWest) ||
			(east != NULL && east->WasUnderBridge && !east->IsBridgeEastWest) ||
			(north != NULL && north->WasUnderBridge && north->IsBridgeEastWest)) {
			return(true);
		}
	}
	return(false);
}

int const TechnoClass::BodyShape[FACING_COUNT * 4] = {28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0,31,30,29};

extern int const FirstFudgeBridgeTile = 7;
extern int const LastFudgeBridgeTile = 16;

// FUNCTION: GAMEMD 0x00703E70
int TechnoClass::Get_Z_Fudge_Column(void) const
{
	Cell cell = Get_Cell();
	int fudge = 0;
	CellClass * cptr = &Map[cell];

	if (cptr != NULL && (Is_Z_Fudge_Bridge() || Was_Z_Fudge_Bridge())) {
		CellClass * south = &Map[Adjacent_Cell(cell, FACING_S)];
		CellClass * east = &Map[Adjacent_Cell(cell, FACING_E)];
		CellClass * south_east = &Map[Adjacent_Cell(cell, FACING_SE)];

		if (south != NULL && east != NULL && south_east != NULL) {
			if (south->ITType != ISOTILE_NONE && south->ITType != ISOTILE_NONE_LEGACY) {
				int tile = south->ITType - IsometricTileTypeClass::BridgeSet + 1;
				if (tile >= FirstFudgeBridgeTile && tile <= LastFudgeBridgeTile) {
					fudge = 1;
				}
			}
			if (east->ITType != ISOTILE_NONE && east->ITType != ISOTILE_NONE_LEGACY) {
				int tile = east->ITType - IsometricTileTypeClass::BridgeSet + 1;
				if (tile >= FirstFudgeBridgeTile && tile <= LastFudgeBridgeTile) {
					fudge = 1;
				}
			}
			if (south_east->ITType != ISOTILE_NONE && south_east->ITType != ISOTILE_NONE_LEGACY) {
				int tile = south_east->ITType - IsometricTileTypeClass::BridgeSet + 1;
				if (tile >= FirstFudgeBridgeTile && tile <= LastFudgeBridgeTile) {
					fudge++;
				}
			}
		}
	}
	return(fudge);
}

// FUNCTION: GAMEMD 0x00704000
int TechnoClass::Get_Z_Fudge_Tunnel(void) const
{
	int fudge = 0;
	Cell cell = PositionCell;

	if (!IsOnBridge) {
		CellClass * north = &Map[Adjacent_Cell(cell, DIR_N)];
		CellClass * west = &Map[Adjacent_Cell(cell, DIR_W)];
		Cell tuncell = CELL_NONE;
		CellClass * own = &Map[cell];

		if (north != NULL && west != NULL) {
			if (own->Has_Tunnel()) {
				tuncell = own->Fetch_CellID();
			} else if (north->Has_Tunnel()) {
				tuncell = north->Fetch_CellID();
			} else if (west->Has_Tunnel()) {
				tuncell = west->Fetch_CellID();
			}

			if (tuncell != CELL_NONE) {
				north = &Map[Adjacent_Cell(tuncell, DIR_N)];
				west = &Map[Adjacent_Cell(tuncell, DIR_W)];

				if (north != NULL && west != NULL) {
					north = &Map[Adjacent_Cell(north->Fetch_CellID(), DIR_N)];
					west = &Map[Adjacent_Cell(west->Fetch_CellID(), DIR_W)];

					if (north != NULL && west != NULL) {
						if (west->Has_Tunnel() || north->Has_Tunnel()) {
							fudge = 1;
						}
					}
				}
			}
		}
	}
	return(fudge);
}

// FUNCTION: GAMEMD 0x00704240
int TechnoClass::Get_Z_Fudge_Cliff(void) const
{
	int fudge = 0;
	Cell cell = Get_Cell();
	CellClass * cptr = &Map[cell];

	if (!IsOnBridge) {
		CellClass * south_east = &Map[Adjacent_Cell(Get_Cell(), FACING_SE)];
		if (south_east != NULL) {
			if (south_east->Height - cptr->Height >= 4) {
				fudge = 2;
			}
			south_east = &Map[Adjacent_Cell(south_east->Fetch_CellID(), FACING_SE)];
			if (south_east != NULL) {
				if (south_east->Height - cptr->Height >= 4) {
					fudge = 1;
				}
			}
		}
	}
	return(fudge);
}

extern int const TallTileZAdjust = -2;
extern int const LevelGroundZAdjust = -1;
extern int const UnloadingZAdjust = -3;
extern int const RefineryZAdjust = -14;

// FUNCTION: GAMEMD 0x00704350
int TechnoClass::Get_Z_Adjust(void) const
{
	CellClass *cptrs[3];
	int width;
	int height;
	static int _techno_zadj_ramp1 = -1;
	static int _techno_zadj_ramp2 = -1;
	static int _techno_zadj_rock = 3;
	int z = -TacticalMap->Z_Lepton_To_Pixel(Get_Height());
	int zadjust2 = z;
	int zadjust = z;
	Cell cell = PositionCell;
	CellClass *cptr = &Map[cell];
	if (RTTI == RTTI_UNIT) {
		UnitClass const *unit = static_cast<UnitClass const *>(this);
		if (unit->IsTethered) {
			BuildingClass *building = (BuildingClass *)unit->Radio_Link_Const(0);
			if (building->RTTI == RTTI_BUILDING && building->Get_Mission() == MISSION_UNLOAD) {
				return zadjust2 + UnloadingZAdjust;
			}
		}
		if (unit->Class->Harvester) {
			BuildingClass *building = Get_Cell_Ptr()->Cell_Building();
			if (building != NULL && building->Class->IsRefinery) {
				return zadjust2 + RefineryZAdjust;
			}
		}
	}
	if (cptr->Ramp) {
		CellClass *cell_s = &Map[Adjacent_Cell(cell, FACING_S)];
		CellClass *cell_e = &Map[Adjacent_Cell(cell, FACING_E)];
		CellClass *cell_se = &Map[Adjacent_Cell(cell, FACING_SE)];
		if (cell_s != NULL && cell_e != NULL && cell_se != NULL) {
			bool rock = false;
			if (cell_s->Overlay != OVERLAY_NONE) {
				if (Overlay_Is_Rock(cell_s->Overlay)) {
					rock = true;
				}
			} else if (cell_e->Overlay != OVERLAY_NONE) {
				if (Overlay_Is_Rock(cell_e->Overlay)) {
					rock = true;
				}
			} else if (cell_se->Overlay != OVERLAY_NONE) {
				if (Overlay_Is_Rock(cell_se->Overlay)) {
					rock = true;
				}
			}
			if (rock) {
				return _techno_zadj_rock + zadjust2 - 1;
			}
		}
	}
	CellClass *ahead_right = &Map[Adjacent_Cell(cell, Facing_Add(PrimaryFacing.Current().As_Dir8(), FACING_45))];
	CellClass *ahead_left = &Map[Adjacent_Cell(cell, Facing_Sub(PrimaryFacing.Current().As_Dir8(), FACING_45))];
	CellClass *ahead = &Map[Adjacent_Cell(cell, Facing_Add(PrimaryFacing.Current().As_Dir8(), FACING_0))];
	CellClass *behind = &Map[Adjacent_Cell(cell, Facing_Sub(PrimaryFacing.Current().As_Dir8(), FACING_180))];
	CellClass *behind_right = &Map[Adjacent_Cell(cell, Facing_Add(PrimaryFacing.Current().As_Dir8(), FACING_135))];
	CellClass *behind_left = &Map[Adjacent_Cell(cell, Facing_Sub(PrimaryFacing.Current().As_Dir8(), FACING_135))];
	bool ramp = false;
	if (ahead_right != NULL && ahead_left != NULL && ahead != NULL) {
		if (ahead_right->Ramp == 0 && ahead_left->Ramp == 0 && ahead->Ramp == 0) {
			if (behind != NULL && behind_right != NULL && behind_left != NULL) {
				if (behind->Ramp == 0 && behind_right->Ramp == 0 && behind_left->Ramp == 0) {
					if (cptr->Ramp) {
						return zadjust + _techno_zadj_ramp1;
					}
					if (PrimaryFacing.Current().As_Dir8() == FACING_W || PrimaryFacing.Current().As_Dir8() == FACING_N) {
						cptrs[0] = behind;
						cptrs[1] = behind_right;
						cptrs[2] = behind_left;
					} else if (PrimaryFacing.Current().As_Dir8() == FACING_S || PrimaryFacing.Current().As_Dir8() == FACING_E) {
						cptrs[0] = ahead_right;
						cptrs[1] = ahead_left;
						cptrs[2] = ahead;
					} else {
						return zadjust + LevelGroundZAdjust;
					}
					if (cptr->IsOvershadowed) {
						return zadjust + LevelGroundZAdjust;
					}
					for (int i = 0; i < ARRAY_SIZE(cptrs); i++) {
						if (cptrs[i]->IsOvershadowed) {
							return zadjust + LevelGroundZAdjust;
						}
					}
					for (int j = 0; j < ARRAY_SIZE(cptrs); j++) {
						IsometricTileType ittype = cptrs[j]->ITType;
						int subtile;
						IsometricTileTypeClass *iptr;
						if (ittype == ISOTILE_NONE || ittype == ISOTILE_NONE_LEGACY) {
							iptr = IsometricTileTypes[TILE_CLEAR];
							subtile = 0;
						} else {
							iptr = IsometricTileTypes[ittype];
							subtile = cptrs[j]->SubTile;
						}
						iptr->Get_Tile_Pixel_Dimensions(subtile, width, height);
						if (height > 36) {
							return zadjust + TallTileZAdjust;
						}
					}
					return zadjust + LevelGroundZAdjust;
				} else {
					ramp = true;
				}
			}
		} else {
			ramp = true;
		}
	}
	if (ramp) {
		return _techno_zadj_ramp2 + zadjust;
	}
	return zadjust + LevelGroundZAdjust;
}

bool ActionLineDash[16] = {
	true, true, true, true, true, false, false, false, true, true, true, true, true, false, false, false,
};

// FUNCTION: GAMEMD 0x007049C0
void TechnoClass::Draw_Action_Line_Between(Coord start, Coord end, RGBClass color, unsigned char dashed, unsigned char draw_shadow) const
{
	Point2D start_point;
	Point2D end_point;
	TacticalMap->Coord_To_Pixel(start, start_point);
	TacticalMap->Coord_To_Pixel(end, end_point);
	start_point.Y += TacticalRect.Y;
	end_point.Y += TacticalRect.Y;
	Point2D shadow_start = start_point;
	shadow_start.Y += 1;
	Point2D shadow_end = end_point;
	shadow_end.Y += 1;
	char shadow = draw_shadow;
	if (shadow) {
		int black = NormalDrawer->Convert_Pixel(TBLACK);
		CompositeSurface->Fill_Rect(Intersect(TacticalRect, Moved_Rect(Rect(-2, -2, 3, 3), shadow_start)), black);
		black = NormalDrawer->Convert_Pixel(TBLACK);
		CompositeSurface->Fill_Rect(Intersect(TacticalRect, Moved_Rect(Rect(-2, -2, 3, 3), shadow_end)), black);
	}
	Rect clip = TacticalRect;
	if (shadow && Clip_Line_To_Rect(shadow_start, shadow_end, clip)) {
		CompositeSurface->Draw_Line(shadow_start, shadow_end, NormalDrawer->Convert_Pixel(TBLACK));
	}
	int pixel = ((color.Get_Red() >> DSurface::RedLeft) << DSurface::RedRight) | ((color.Get_Blue() >> DSurface::BlueLeft) << DSurface::BlueRight) | ((color.Get_Green() >> DSurface::GreenLeft) << DSurface::GreenRight);
	CompositeSurface->Fill_Rect(Intersect(TacticalRect, Moved_Rect(Rect(-2, -2, 3, 3), start_point)), pixel);
	CompositeSurface->Fill_Rect(Intersect(TacticalRect, Moved_Rect(Rect(-2, -2, 3, 3), end_point)), pixel);
	if (dashed) {
		int offset = (INT_MAX - Frame) % 15;
		if (Clip_Line_To_Rect(start_point, end_point, clip)) {
			CompositeSurface->Draw_Masked_Dashed_Line(start_point, end_point, pixel, ActionLineDash, offset, false);
		}
	} else {
		if (Clip_Line_To_Rect(start_point, end_point, clip)) {
			CompositeSurface->Draw_Line(start_point, end_point, pixel);
		}
	}
}

// FUNCTION: GAMEMD 0x00704E40
void TechnoClass::Draw_A_Link_To(Coord src, Coord dst, RGBClass color)
{
	RGBClass segment_color;
	RGBClass white(255, 255, 255);
	Point2D from;
	Point2D to;
	TacticalMap->Coord_To_Pixel(src, from);
	TacticalMap->Coord_To_Pixel(dst, to);
	from.Y += TacticalRect.Y;
	to.Y += TacticalRect.Y;
	int pixel = DSurface::Build_Hicolor_Pixel(color.Get_Red(), color.Get_Green(), color.Get_Blue());
	CompositeSurface->Fill_Rect(Intersect(TacticalRect, Moved_Rect(Rect(-2, -2, 3, 3), from)), pixel);
	CompositeSurface->Fill_Rect(Intersect(TacticalRect, Moved_Rect(Rect(-2, -2, 3, 3), to)), pixel);
	Rect clip = TacticalRect;
	unsigned time = timeGetTime() >> 4;
	int i = 1;
	int inverse = 31;
	Coord previous = src;
	Coord next;
	while (i <= 32) {
		int weighted_x = src.X * inverse + dst.X * i;
		next.X = weighted_x / 32;
		int weighted_y = src.Y * inverse + dst.Y * i;
		next.Y = weighted_y / 32;
		int weighted_z = src.Z * inverse + dst.Z * i;
		next.Z = weighted_z / 32;
		double t = i;
		t -= 16.0;
		t /= 16.0;
		double height = -t * t;
		height += 1.0;
		next.Z += height * 512.0;
		TacticalMap->Coord_To_Pixel(previous, from);
		TacticalMap->Coord_To_Pixel(next, to);
		from.Y += TacticalRect.Y;
		to.Y += TacticalRect.Y;
		if (Clip_Line_To_Rect(from, to, clip)) {
			segment_color = color;
			unsigned phase = ((i - time) * 8) & 0x1F8;
			if (phase <= 248 && phase != 0) {
				segment_color.Adjust(phase, white);
			}
			CompositeSurface->Draw_Line(from, to, DSurface::Build_Hicolor_Pixel(segment_color));
		}
		i++;
		inverse--;
		previous = next;
	}
}

// FUNCTION: GAMEMD 0x00705270
void TechnoClass::Draw_Shaded_Line(Coord src, Coord dst, RGBClass color, unsigned char shadow)
{
	RGBClass mixed;
	Point2D start_point;
	Point2D end_point;
	TacticalMap->Coord_To_Pixel(src, start_point);
	TacticalMap->Coord_To_Pixel(dst, end_point);
	start_point.Y += TacticalRect.Y;
	end_point.Y += TacticalRect.Y;
	int pixel = DSurface::Build_Hicolor_Pixel(color);
	int black = DSurface::Build_Hicolor_Pixel(BlackColor);
	Point2D shadow_start = start_point;
	shadow_start.Y += 1;
	Point2D shadow_end = end_point;
	shadow_end.Y += 1;
	if (shadow) {
		CompositeSurface->Fill_Rect(Intersect(TacticalRect, Rect(-2, -2, 3, 3) + shadow_start), pixel);
		CompositeSurface->Fill_Rect(Intersect(TacticalRect, Rect(-2, -2, 3, 3) + shadow_end), black);
	}
	Rect clip = TacticalRect;
	if (shadow && Clip_Line_To_Rect(shadow_start, shadow_end, clip)) {
		CompositeSurface->Draw_Line(shadow_start, shadow_end, NormalDrawer->Convert_Pixel(TBLACK));
	}
	CompositeSurface->Fill_Rect(Intersect(TacticalRect, Target_Laser_Rect(start_point)), black);
	CompositeSurface->Fill_Rect(Intersect(TacticalRect, Target_Laser_Rect(end_point)), pixel);
	Coord current = src;
	Coord next;
	int step = 1;
	int inverse = 63;
	while (step <= 64) {
		next.X = (src.X * inverse + dst.X * step) / 64;
		next.Y = (src.Y * inverse + dst.Y * step) / 64;
		next.Z = (src.Z * inverse + dst.Z * step) / 64;
		TacticalMap->Coord_To_Pixel(current, start_point);
		TacticalMap->Coord_To_Pixel(next, end_point);
		start_point.Y += TacticalRect.Y;
		end_point.Y += TacticalRect.Y;
		if (Clip_Line_To_Rect(start_point, end_point, clip)) {
			mixed = color;
			mixed.Adjust(MIN(inverse * 4, 254), BlackColor);
			CompositeSurface->Draw_Line(start_point, end_point, DSurface::Build_Hicolor_Pixel(mixed));
		}
		current = next;
		step++;
		inverse--;
	}
}

// FUNCTION: GAMEMD 0x00705860
void TechnoClass::Draw_Airstrike_Flare(Coord start, Coord end)
{
	Point2D start_point;
	Point2D end_point;

	TacticalMap->Coord_To_Pixel(start, start_point);
	TacticalMap->Coord_To_Pixel(end, end_point);

	int start_height = -32 - Tactical::Z_Lepton_To_Pixel(start.Z);
	int end_height = -32 - Tactical::Z_Lepton_To_Pixel(end.Z);
	int dx = abs(end_point.X - start_point.X);
	int dy = abs(end_point.Y - start_point.Y);

	if (!LogicalSurface->Is_Direct_Draw()) {
		return;
	}

	DSurface * surface = static_cast<DSurface *>(LogicalSurface);
	int r = NonCriticalRandomNumber(190, 270);
	RGBClass color;
	if (r > 255) {
		color.Set_Red(255);
		color.Set_Green((r - 256) * 110 / 14);
		color.Set_Blue((r - 256) * 30 / 14);
	} else {
		color.Set_Red(r);
	}

	if (end_point.Y < start_point.Y) {
		int pixel = DSurface::Build_Hicolor_Pixel(255, 0, 0);
		Point2D start_cross;
		Point2D end_cross;
		start_cross.X = end_point.X - 2;
		start_cross.Y = end_point.Y + 1;
		end_cross.X = end_point.X + 1;
		end_cross.Y = end_point.Y + 1;
		surface->Draw_Line(start_cross, end_cross, pixel);
		start_cross.X = end_point.X - 2;
		start_cross.Y = end_point.Y;
		end_cross.X = end_point.X + 1;
		end_cross.Y = end_point.Y;
		surface->Draw_Line(start_cross, end_cross, pixel);
		start_cross.X = end_point.X - 1;
		start_cross.Y = end_point.Y - 1;
		end_cross.X = end_point.X - 1;
		end_cross.Y = end_point.Y + 2;
		surface->Draw_Line(start_cross, end_cross, pixel);
		start_cross.X = end_point.X;
		start_cross.Y = end_point.Y - 1;
		end_cross.X = end_point.X;
		end_cross.Y = end_point.Y + 2;
		surface->Draw_Line(start_cross, end_cross, pixel);
	}

	Point2D delta(end_point.X - start_point.X, end_point.Y - start_point.Y);
	int dH = end_height - start_height;
	int weight = 100;
	Point2D previous = start_point;
	Point2D current;
	Point2D a;
	Point2D b;
	for (int step = 1; step <= 4; weight -= 25, step++) {
		current.X = start_point.X + (delta.X * step) / 4;
		current.Y = start_point.Y + (delta.Y * step) / 4;
		int height = start_height + (dH * step) / 4;

		surface->Draw_Trail_Line(TacticalRect, previous, current, color, 255 - ((step - 1) * 255) / 4, start_height, height);

		if (dx > dy) {
			a.X = previous.X;
			a.Y = previous.Y + 1;
			b.X = current.X;
			b.Y = current.Y + 1;
			surface->Draw_Trail_Line(TacticalRect, a, b, color, weight, start_height, height);
			a.X = previous.X;
			a.Y = previous.Y - 1;
			b.X = current.X;
			b.Y = current.Y - 1;
			surface->Draw_Trail_Line(TacticalRect, a, b, color, weight, start_height, height);
		} else {
			a.X = previous.X + 1;
			a.Y = previous.Y;
			b.X = current.X + 1;
			b.Y = current.Y;
			surface->Draw_Trail_Line(TacticalRect, a, b, color, weight, start_height, height);
			a.X = previous.X - 1;
			a.Y = previous.Y;
			b.X = current.X - 1;
			b.Y = current.Y;
			surface->Draw_Trail_Line(TacticalRect, a, b, color, weight, start_height, height);
		}
		previous = current;
		start_height = height;
	}
}

// FUNCTION: GAMEMD 0x00705CA0
Coord TechnoClass::GetAttackCoordinates(void) const
{
	if (Get_Mission() == MISSION_ATTACK && TarCom != NULL) {
		return(TarCom->As_Coord());
	}
	return(Position);
}

// FUNCTION: GAMEMD 0x00705D10
void TechnoClass::Set_Planning_Token(PlanningTokenClass * token)
{
	PlanningToken = token;
}

// FUNCTION: GAMEMD 0x00705D20
PlanningTokenClass * TechnoClass::Get_Planning_Token(void)
{
	return(PlanningToken);
}

// FUNCTION: GAMEMD 0x00705D30
bool TechnoClass::Has_Planning_Nodes(void)
{
	if (PlanningToken == NULL) {
		return(false);
	}
	return(PlanningToken->Node_Count() > 0 ? true : false);
}

// FUNCTION: GAMEMD 0x00705D50
bool TechnoClass::IsNotWarpingIn(void) const
{
	return(IsWarpingIn() ? false : true);
}

// FUNCTION: GAMEMD 0x00705D60
bool TechnoClass::Next_Planning_Node(void)
{
	return(TryNextPlanningTokenNode());
}

// FUNCTION: GAMEMD 0x00705D70
LightConvertClass * TechnoClass::GetRemapColour(void) const
{
	TechnoTypeClass const * type = Techno_Type_Class();
	int index = House->Scheme;
	DynamicVectorClass<ColorScheme *> * palette = type->Palette;
	if (palette != NULL) {
		return((*palette)[index]->Converter);
	}
	if (!IsClearlyVisibleTo(PlayerPtr) && GetDisguiseHouse(true) != NULL) {
		return(ColorSchemes[GetDisguiseHouse(true)->Scheme]->Converter);
	}
	return(ColorSchemes[index]->Converter);
}

#include "msanim.h"

// FUNCTION: GAMEMD 0x00705E00
void TechnoClass::Techno_Draw_Object(ShapeSet const * shapefile, int shapenum, Point2D const & xdrawpoint, Rect const & rect, Dir256 rotation, int scale, int xzadjust, ZGradientType zgrad, bool zwrite, int brightness, unsigned short tint, ShapeSet const * zshapefile, int zshapenum, Point2D zoff, ShapeFlags_Type negflags) const
{
	if (shapefile != NULL) {
		bool shadow = DrawShapeShadows;
		VisualType visual = Visual_Character();

		ShapeFlags_Type flags = SHAPE_NORMAL;
		if (negflags == SHAPE_NORMAL) {
			switch (visual) {
				case VISUAL_RIPPLE:
					{
						int stage = CloakingDevice.Fetch_Stage();
						if (stage == 0) {
							flags = SHAPE_TRANSLUCENT25;
						} else if (stage == 1) {
							flags = SHAPE_TRANSLUCENT50;
						} else {
							flags = SHAPE_TRANSLUCENT50;
						}
					}
					break;

				case VISUAL_INDISTINCT:
					flags = SHAPE_TRANSLUCENT25;
					break;

				case VISUAL_DARKEN:
				case VISUAL_SHADOWY:
					flags = SHAPE_TRANSLUCENT50;
					break;

				case VISUAL_HIDDEN:
					return;
			}
		}

		if (IsBeingWarpedOut() || IsWarpingIn()) {
			if (this != NULL && RTTI == RTTI_BUILDING && As_Building((TechnoClass *)this)->Class->DoubleThick) {
				flags = ShapeFlags_Type(flags|SHAPE_TRANSLUCENT75);
			} else {
				flags = ShapeFlags_Type(flags|SHAPE_TRANSLUCENT50);
			}
		}

		ConvertClass * converter;
		if (RTTI == RTTI_BUILDING && ((BuildingClass *)this)->Class->IsTerrainPalette) {
			CellClass * cptr = &Map[Center_Coord().As_Cell()];
			converter = cptr->Drawer;
			if (converter == NULL) {
				cptr->Init_Drawer();
				converter = cptr->Drawer;
				if (converter == NULL) return;
			}
			brightness = cptr->TileBrightness;
		} else {
			if (RTTI == RTTI_UNIT && ((UnitClass const *)this)->TerrainPalette) {
				converter = EightBitDrawer;
			} else {
				converter = GetRemapColour();
			}
		}

		Point2D drawpoint = xdrawpoint;
		int zadjust = xzadjust;

		switch ((RTTIType)RTTI) {
			case RTTI_UNIT:
				if (((UnitClass *)this)->Class->SmallVisceroid || ((UnitClass *)this)->Class->LargeVisceroid) {
					shadow = false;
				}
				// A unit takes the infantry height adjustment as well.

			case RTTI_INFANTRY:
				if (HeightAGL == 0) {
					zadjust += Get_Z_Adjust();
				} else {
					zadjust -= TacticalMap->Z_Lepton_To_Pixel(Get_Height());
					shadow = false;
				}
				break;

			case RTTI_AIRCRAFT:
				drawpoint.Y -= TacticalMap->Z_Lepton_To_Pixel(Get_Height());
				zadjust -= TacticalMap->Z_Lepton_To_Pixel(Get_Height());
				break;
		}

		if (Techno_Type_Class()->NoShadow) {
			shadow = false;
		}

		if (!IsClearlyVisibleTo(PlayerPtr)) {
			if (GetDisguise(true)->Fetch_RTTI() != RTTI_OVERLAYTYPE && GetDisguise(true)->Fetch_RTTI() != RTTI_TERRAINTYPE) {
				converter = ColorSchemes[GetDisguiseHouse(true)->Scheme]->Converter;
			} else {
				CellClass * cptr = Get_Cell_Ptr();
				converter = cptr->Drawer;
				if (converter == NULL) {
					cptr->Init_Drawer();
					converter = cptr->Drawer;
				}
				brightness = cptr->TileBrightness;
			}
			if (converter == NULL) {
				converter = ColorSchemes[PlayerPtr->Scheme]->Converter;
			}
		}

		if (zgrad != ZGRAD_NONE) flags = ShapeFlags_Type(flags|SHAPE_ZGRAD);
		if (zwrite) flags = ShapeFlags_Type(flags|SHAPE_ZWRITE);
		flags = ShapeFlags_Type(flags|SHAPE_ALPHA);

		if (RTTI == RTTI_UNIT && ((UnitClass const *)this)->TerrainPalette) {
			flags = ShapeFlags_Type(flags|SHAPE_NOTRANS);
			shadow = false;
		}

		flags = ShapeFlags_Type(flags & ~negflags);

		if (RTTI == RTTI_UNIT && ((UnitClass const *)this)->TerrainPalette) {
			Rect shaperect = ((SHPStruct const *)shapefile)->Get_Rect(shapenum);
			Rect drawrect;
			drawrect.X = drawpoint.X + shaperect.X - shapefile->Get_Width() / 2;
			drawrect.Y = drawpoint.Y + shaperect.Y - shapefile->Get_Height() / 2;
			drawrect.Width = shaperect.Width;
			drawrect.Height = shaperect.Height;
			UnitCompositeDirtyRect = Union(UnitCompositeDirtyRect, drawrect);
		}

		if (House->Is_Player_Control() && IsDisguised()) {
			flags = ShapeFlags_Type(GetDisguiseFlags(flags));
		}

		brightness = Apparent_Brightness(brightness);

		if (IsIronCurtained()) {
			brightness = GetEffectTintIntensity(brightness);
		} else if (this != NULL && RTTI == RTTI_BUILDING && Airstrike != NULL && Airstrike->Target == As_Building((TechnoClass *)this)) {
			brightness = GetEffectTintIntensity(brightness);
		}

		if (Map[Center_Coord().As_Cell()].Is_Shrouded()) {
			tint = 0;
		}

		switch (visual) {
			case VISUAL_NORMAL:
				Draw_Shape(*LogicalSurface, *converter, shapefile, shapenum, drawpoint, rect, ShapeFlags_Type(flags|SHAPE_CENTER|SHAPE_WIN_REL), NULL, zadjust - 2, zgrad, brightness, tint, zshapefile, zshapenum, zoff);
				if (shadow) {
					zadjust = -2 - TacticalMap->Z_Lepton_To_Pixel(Get_Height());
					if (IsInTransport) {
						drawpoint.Y -= 14;
					}
					Draw_Shape(*LogicalSurface, *converter, shapefile, shapenum + shapefile->Get_Count() / 2, drawpoint, rect, ShapeFlags_Type((flags & ~SHAPE_TRANSLUCENT75)|SHAPE_DARKEN|SHAPE_CENTER|SHAPE_WIN_REL), NULL, zadjust - 2);
				}
				break;

			case VISUAL_INDISTINCT:
				Draw_Shape(*LogicalSurface, *converter, shapefile, shapenum, drawpoint, rect, ShapeFlags_Type(flags|SHAPE_CENTER|SHAPE_WIN_REL), NULL, zadjust - 2, zgrad, brightness, tint, zshapefile, zshapenum, zoff);
				if (shadow) {
					zadjust = -2 - TacticalMap->Z_Lepton_To_Pixel(Get_Height());
					flags = ShapeFlags_Type(flags & ~SHAPE_TRANSLUCENT75);
					if (IsInTransport) {
						drawpoint.Y -= 14;
					}
					Draw_Shape(*LogicalSurface, *converter, shapefile, shapenum + shapefile->Get_Count() / 2, drawpoint, rect, ShapeFlags_Type(flags|SHAPE_DARKEN|SHAPE_CENTER|SHAPE_WIN_REL), NULL, zadjust - 2);
				}
				break;

			case VISUAL_DARKEN:
			case VISUAL_RIPPLE:
				Draw_Shape(*LogicalSurface, *converter, shapefile, shapenum, drawpoint, rect, ShapeFlags_Type(flags|SHAPE_CENTER|SHAPE_WIN_REL), NULL, zadjust - 2, zgrad, brightness, tint, zshapefile, zshapenum, zoff);
				break;

			case VISUAL_SHADOWY:
				Draw_Shape(*LogicalSurface, *converter, shapefile, shapenum, drawpoint, rect, ShapeFlags_Type(flags|SHAPE_CENTER|SHAPE_WIN_REL), NULL, zadjust - 2, zgrad, brightness, tint, zshapefile, zshapenum, zoff);
				break;
		}
	}
}

// FUNCTION: GAMEMD 0x00706640
void TechnoClass::Draw_Voxel(VoxelDataStruct const & voxeldata, int frame, int key, VoxelIndexClass * cache, Rect const & xcliprect, Point2D const & point, Matrix3D const & matrix, int brightness, unsigned short tint, ShapeFlags_Type negflags) const
{
	ShapeFlags_Type flags = SHAPE_ZGRAD;
	if (negflags == SHAPE_NORMAL) {
		switch (Visual_Character()) {
			case VISUAL_RIPPLE:
				{
					int stage = CloakingDevice.Fetch_Stage();
					if (stage == 0) {
						flags = ShapeFlags_Type(SHAPE_TRANSLUCENT25|SHAPE_PREDATOR|SHAPE_ZGRAD);
					} else if (stage == 1) {
						flags = ShapeFlags_Type(SHAPE_TRANSLUCENT50|SHAPE_PREDATOR|SHAPE_ZGRAD);
					} else {
						flags = ShapeFlags_Type(SHAPE_TRANSLUCENT50|SHAPE_PREDATOR|SHAPE_ZGRAD);
					}
				}
				break;

			case VISUAL_INDISTINCT:
				flags = ShapeFlags_Type(SHAPE_TRANSLUCENT25|SHAPE_ZGRAD);
				break;

			case VISUAL_DARKEN:
			case VISUAL_SHADOWY:
				flags = ShapeFlags_Type(SHAPE_TRANSLUCENT50|SHAPE_ZGRAD);
				break;

			case VISUAL_HIDDEN:
				return;
		}
	}

	if (IsBeingWarpedOut() || IsWarpingIn()) {
		if (!(RTTI == RTTI_UNIT && ((UnitClass const *)this)->TerrainPalette)) {
			if (this != NULL && RTTI == RTTI_BUILDING && As_Building((TechnoClass *)this)->Class->DoubleThick) {
				flags = ShapeFlags_Type(flags|SHAPE_TRANSLUCENT75|SHAPE_ZGRAD);
			} else {
				flags = ShapeFlags_Type(flags|SHAPE_TRANSLUCENT50|SHAPE_ZGRAD);
			}
		}
	}

	if (House->Is_Player_Control() && IsDisguised()) {
		if (!(RTTI == RTTI_UNIT && ((UnitClass const *)this)->TerrainPalette)) {
			flags = ShapeFlags_Type(GetDisguiseFlags(flags));
		}
	}

	flags = ShapeFlags_Type(~negflags & (flags|SHAPE_ALPHA));

	Rect cliprect = xcliprect;

	brightness = Apparent_Brightness(brightness);

	if (IsIronCurtained() || (this != NULL && RTTI == RTTI_BUILDING && Airstrike != NULL && Airstrike->Target == As_Building((TechnoClass *)this))) {
		brightness = GetAirstrikeTintIntensity(GetInvulnerabilityTintIntensity(brightness));
	}

	if (key != -1) {
		if (cache != NULL && !Techno_Type_Class()->DisableVoxelCache) {
			StaticBufferClass::Entry * entry = (*cache)[key];
			if (entry != NULL) {
				Techno_Blit_Voxel(*entry, point, cliprect, flags, brightness, tint);
				return;
			}
		} else {
			key = -1;
		}
	}

	if (voxeldata.VoxLib != NULL && voxeldata.MotLib != NULL) {
		SurfaceRegion region = Techno_Render_Voxel_Object(voxeldata, matrix, point, cliprect, frame, flags, brightness, tint);
		int width = region.Bounds.Width;
		int height = region.Bounds.Height;
		if (RTTI == RTTI_UNIT) {
			UnitCompositeDirtyRect = Union(UnitCompositeDirtyRect, Rect(region.Point + point, width, height));
		}

		if (key != -1) {
			StaticBufferClass::Entry * data = VoxelStaticBuffer.Add(*VoxelDrawSystem::Get_Surface(), region);
			if (data == NULL || !cache->Add_Index(key, data)) {
				Class_Of()->Clear_Voxel_Indexes();
				if (data == NULL) {
					data = VoxelStaticBuffer.Add(*VoxelDrawSystem::Get_Surface(), region);
				}
				cache->Add_Index(key, data);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00706BD0
void TechnoClass::Techno_Draw_Voxel_Shadow(VoxelDataStruct const & voxeldata, int layer_index, int key, VoxelIndexClass * cache, Rect const & cliprect, Point2D const & point, Matrix3D const & matrix, bool force_cache, Surface * surface, int shadow_x, int shadow_y) const
{
	if (Cloak != UNCLOAKED || Techno_Type_Class()->NoShadow || voxeldata.VoxLib->Load_Failed()) {
		return;
	}

	if (key != -1) {
		if (cache == NULL || Techno_Type_Class()->DisableShadowCache) {
			key = -1;
		} else {
			StaticBufferClass::Entry * entry = (*cache)[key];
			if (entry != NULL) {
				Techno_Blit_Voxel(*entry, point, cliprect, ShapeFlags_Type(SHAPE_DARKEN|SHAPE_ZGRAD), NORMAL_LIGHT, 0);
				return;
			}
			if (!force_cache) {
				return;
			}
		}
	}

	SurfaceRegion region = Techno_Render_Voxel_Shadow(voxeldata, matrix, point, cliprect, layer_index, ShapeFlags_Type(SHAPE_DARKEN|SHAPE_ZGRAD), key != -1, surface, shadow_x, shadow_y);
	if (key != -1) {
		StaticBufferClass::Entry * data = VoxelStaticBuffer.Add(*VoxelDrawSystem::Get_Surface(), region);
		if (data == NULL || !cache->Add_Index(key, data)) {
			Class_Of();
			ObjectTypeClass::Clear_Voxel_Indexes();
			if (data == NULL) {
				data = VoxelStaticBuffer.Add(*VoxelDrawSystem::Get_Surface(), region);
			}
			cache->Add_Index(key, data);
		}
		Techno_Draw_Voxel_Shadow(voxeldata, layer_index, key, cache, cliprect, point, matrix, false, NULL, 0, 0);
	}
}


// FUNCTION: GAMEMD 0x00706ED0
SurfaceRegion TechnoClass::Techno_Render_Voxel_Object(VoxelDataStruct const & voxeldata, Matrix3D const & matrix, Point2D const & point, Rect const & xcliprect, int frame, ShapeFlags_Type flags, int brightness, unsigned short tint) const
{
	Matrix3D mtx = matrix;
	Matrix3D mtx2 = matrix;

	if (Techno_Type_Class()->UseBuffer) {
		VoxelDrawSystem::EnableZBuffer = TRUE;
	}

	VoxelLibrary * voxlib = voxeldata.VoxLib;
	MotionLibrary * motlib = voxeldata.MotLib;

	VoxelDrawSystem::Precalculate_Light(voxlib, 0, 0, mtx2, VoxelCameraMatrix, VoxelLightSource, 3.0f);
	VoxelDrawSystem::Reset();

	for (unsigned layer = 0; layer < voxlib->Get_Layer_Count(); layer++) {
		if (motlib != NULL) {
			Matrix3D mtx3 = motlib->Get_Layer_Matrix(layer, frame);
			mtx = mtx2 * mtx3;
		}
		VoxelDrawSystem::Prep_For_Object(voxlib, layer, 0, VoxelCameraMatrix * mtx);
	}

	SurfaceRegion region = VoxelDrawSystem::Render();

	if (IsBeingWarpedOut() || IsWarpingIn()) {
		if (this != NULL && RTTI == RTTI_BUILDING && As_Building((TechnoClass *)this)->Class->DoubleThick) {
			flags = ShapeFlags_Type(flags|SHAPE_TRANSLUCENT75);
		} else {
			flags = ShapeFlags_Type(flags|SHAPE_TRANSLUCENT50);
		}
	}

	if (House->Is_Player_Control() && IsDisguised()) {
		flags = ShapeFlags_Type(GetDisguiseFlags(flags));
	}

	Rect cliprect = xcliprect;

	if (LogicalSurface != EightBitSurface) {
		if (SinkingYOffset > 0) {
			cliprect = Intersect(cliprect, Rect(0, 0, TacticalRect.Width, SinkingYOffset - TacticalMap->TacPixelY));
		} else if (IsSinking) {
			((TechnoClass *)this)->SinkingYOffset = TacticalMap->TacPixelY + point.Y + region.Point.Y + region.Bounds.Height;
		}
	}

	flags = ShapeFlags_Type(flags & ~SHAPE_REMAP);
	ConvertClass * converter = NULL;
	if (RTTI == RTTI_UNIT && ((UnitClass const *)this)->TerrainPalette) {
		converter = EightBitDrawer;
	} else {
		converter = GetRemapColour();
	}

	int predoffset = 0;
	if (flags & SHAPE_PREDATOR) {
		predoffset = Get_Predator_Offset();
	}

	Blit_Block(*LogicalSurface, *converter, *VoxelDrawSystem::Get_Surface(), region.Bounds, region.Point + point, cliprect, NULL, converter->Blitter_From_Flags(flags), Get_Z_Adjust(), Get_Z_Gradient(), brightness, tint, predoffset);

	if (Techno_Type_Class()->UseBuffer) {
		VoxelDrawSystem::EnableZBuffer = FALSE;
	}

	return(region);
}

// FUNCTION: GAMEMD 0x00707280
SurfaceRegion TechnoClass::Techno_Render_Voxel_Shadow(VoxelDataStruct const & voxeldata, Matrix3D const & matrix, Point2D const & point, Rect const & cliprect, int layer_index, ShapeFlags_Type flags, bool cached, Surface * surface, int shadow_x, int shadow_y) const
{
	Matrix3D mtx3;
	Matrix3D mtx2 = matrix * Matrix3D(voxeldata.MotLib->Get_Layer_Matrix(layer_index, 0));

	if (Techno_Type_Class()->UseBuffer) {
		VoxelDrawSystem::EnableZBuffer = TRUE;
	}

	mtx3.Make_Identity();
	if (Techno_Type_Class()->ConsideredAircraft) {
		mtx3.Scale(0.5f);
	}

	VoxelDrawSystem::Reset();
	VoxelDrawSystem::Prep_For_Shadow(voxeldata.VoxLib, layer_index, 0, VoxelCameraMatrix * mtx3, mtx2, VoxelShadowLightVector, surface, shadow_x, shadow_y);
	SurfaceRegion region = VoxelDrawSystem::Render();

	if (!cached) {
		Rect r = VoxelDrawSystem::Get_Surface()->Get_Rect();
		Blit_Block(*LogicalSurface, *NormalDrawer, *VoxelDrawSystem::Get_Surface(), region.Bounds, region.Point + point, cliprect, NULL, NormalDrawer->Blitter_From_Flags(flags), Get_Z_Adjust(), Get_Z_Gradient());
	}

	if (Techno_Type_Class()->UseBuffer) {
		VoxelDrawSystem::EnableZBuffer = TRUE;
	}

	return(region);
}

// FUNCTION: GAMEMD 0x00707480
void TechnoClass::Techno_Blit_Voxel(StaticBufferClass::Entry const & entry, Point2D const & point, Rect const & cliprect, ShapeFlags_Type flags, int brightness, unsigned short tint) const
{
	BSurface bsurface(entry.Width, entry.Height, 1, entry.Data);
	flags = ShapeFlags_Type(flags & ~SHAPE_REMAP);

	ConvertClass * converter = NULL;
	if (RTTI == RTTI_UNIT && ((UnitClass const *)this)->TerrainPalette) {
		converter = EightBitDrawer;
	} else {
		converter = GetRemapColour();
	}

	RLEBlitter const * blitter = converter->RLEBlitter_From_Flags(flags);

	int predoffset = 0;
	if (flags & SHAPE_PREDATOR) {
		predoffset = Get_Predator_Offset();
	}

	if (RTTI == RTTI_UNIT) {
		UnitCompositeDirtyRect = Union(UnitCompositeDirtyRect, Rect(entry.X + point.X, entry.Y + point.Y, entry.Width, entry.Height));
	}

	if (blitter != NULL) {
		RLE_Blit(*LogicalSurface, cliprect, Rect(entry.X + point.X, entry.Y + point.Y, entry.Width, entry.Height), bsurface, bsurface.Get_Rect(), bsurface.Get_Rect(), *blitter, Get_Z_Adjust(), Get_Z_Gradient(), brightness, predoffset, NULL, Point2D(0, 0), tint);
	}
}

// FUNCTION: GAMEMD 0x00707750
void TechnoClass::Calculate_Sinking_Offset(short height, int y)
{
	SinkingYOffset = TacticalMap->TacPixelY + height + y - 10;
	FacingType dir = PrimaryFacing.Current().As_Dir8();
	if (dir == FACING_N || dir == FACING_W) {
		SinkingYOffset -= 8;
	} else if (dir == FACING_NW) {
		SinkingYOffset -= 12;
	}
}

static inline void Stop_Drain(TechnoClass * drainer)
{
	if (drainer->DrainAnim != NULL) {
		drainer->DrainAnim->Delete_Me();
		drainer->DrainAnim = NULL;
	}
	if (drainer->DrainTarget != NULL) {
		drainer->DrainTarget->DrainingMe = NULL;
		if (drainer->DrainTarget->House != NULL) {
			drainer->DrainTarget->House->RecalcPower = true;
		}
		drainer->DrainTarget = NULL;
	}
}

// FUNCTION: GAMEMD 0x007077C0
void TechnoClass::Detach(AbstractClass const * target, bool all)
{
	BASECLASS::Detach(target, all);

	if (all) {
		Cargo.Detach((FootClass *)target);
	}

	bool clear_target = true;

	if (target == SpawnOwner) {
		SpawnOwner = NULL;
	}
	if (target == OriginallyOwnedByHouse) {
		OriginallyOwnedByHouse = NULL;
	}
	if (target == MindControlledByHouse) {
		MindControlledByHouse = NULL;
	}
	if (target == TemporalTargetingMe) {
		TemporalTargetingMe = NULL;
	}
	if (target == Airstrike) {
		Airstrike = NULL;
	}
	if (target == BeingManipulatedBy) {
		BeingManipulatedBy = NULL;
	}
	if (target == BunkerLinkedItem && ScenarioInit) {
		BunkerLinkedItem = NULL;
	}

	if (target == DrainTarget) {
		Stop_Drain(this);
		DrainTarget = NULL;
	}

	if (target == Transporter && Transporter != NULL) {
		if (!Transporter->IsActive || !Transporter->Strength || ScenarioInit) {
			Transporter = NULL;
		}
	}

	TechnoClass * drainer = DrainingMe;
	if (target == drainer) {
		Stop_Drain(drainer);
		DrainingMe = NULL;
	}

	if (target == DrainAnim) {
		DrainAnim = NULL;
	}
	if (target == MindControlRingAnim) {
		MindControlRingAnim = NULL;
	}
	if (target == DeployAnim) {
		DeployAnim = NULL;
	}

	if (!all && target != NULL && target->Is_Techno()) {
		CellClass * cptr = &Map[target->Center_Coord()];
		if (cptr->Is_Sensed(House->HeapID)) {
			clear_target = false;
		}
	}

	if (TarCom == target && clear_target) {
		if (all || target->Owner_HouseClass() != House) {
			Shorten_Targeting_Timer();
			Assign_Target(NULL);
			if (Has_Suspended_Mission()) {
				Restore_Mission();
				if (RTTI == RTTI_AIRCRAFT && CurrentMission == MISSION_PATROL) {
					Status = 0;
					((AircraftClass *)this)->IsLockedStraight = false;
				}
			}
		}
	}

	if (SuspendedTarCom == target && clear_target) {
		SuspendedTarCom = NULL;
	}

	if (House == target) {
		House = NULL;
		IsOwnedByPlayer = false;
	}

	if (IsDisguised() && GetDisguiseHouse(true) == target) {
		ClearDisguise();
	}

	for (int i = 0; i < ARRAY_SIZE(ParticleSystems); i++) {
		if (ParticleSystems[i] == target) {
			ParticleSystems[i] = NULL;
		}
	}

	if (Wave == target) {
		Wave = NULL;
	}

	if (all) {
		if (QueueUpToEnter == target) {
			QueueUpToEnter = NULL;
		}
		if (ArchivedTarget == target) {
			ArchivedTarget = NULL;
		}
		if (CaptureManager != NULL) {
			CaptureManager->Detach_Target((AbstractClass *)target);
		}
	}

	if (SpawnManager != NULL) {
		SpawnManager->UnlinkPointer((AbstractClass *)target);
	}

	if (TemporalImUsing != NULL) {
		TemporalImUsing->Detach_Techno((AbstractClass *)target);
	}

	if (Airstrike != NULL && Airstrike->Owner == this) {
		Airstrike->InvalidatePointer((AbstractClass *)target);
	}

	if (target == DirectRockerLinkedUnit) {
		DirectRockerLinkedUnit->DirectRockerLinkedUnit = NULL;
		DirectRockerLinkedUnit = NULL;
	}

	if (target == LocomotorTarget) {
		ReleaseLocomotor(true);
		if (LocomotorTarget != NULL) {
			LocomotorTarget->LocomotorSource = NULL;
			LocomotorTarget = NULL;
		}
	}

	if (target == LocomotorSource) {
		LocomotorSource->ReleaseLocomotor(true);
		if (LocomotorSource != NULL) {
			LocomotorSource->LocomotorTarget = NULL;
			LocomotorSource = NULL;
		}
	}

	if (target == OldTeam) {
		OldTeam = NULL;
	}

	if (target == BehindAnim) {
		BehindAnim = NULL;
	}

	int index = -1;
	for (int slot = 0; slot < CurrentTargets.Count(); slot++) {
		if (target == CurrentTargets[slot]) {
			index = slot;
			break;
		}
	}
	if (index != -1) {
		CurrentTargetThreatValues.Delete_Index(index);
		CurrentTargets.Delete((AbstractClass *)target);
	}
	AttackedTargets.Delete((AbstractClass *)target);
}

// FUNCTION: GAMEMD 0x00707CB0
void TechnoClass::Kill_Cargo(TechnoClass * source)
{
	while (Cargo.Is_Something_Attached()) {
		Cargo.Attached_Object()->Remove_From_Team();
		FootClass * foot = Cargo.Detach_Object();
		if (foot != NULL) {
			foot->Kill_Cargo(foot);
			foot->Record_The_Kill(source);
			foot->Delete_Me();
		}
	}
}

// FUNCTION: GAMEMD 0x00707D20
InfantryTypeClass const * TechnoClass::Crew_Type(void) const
{
	if (!TClass->IsCrew) {
		return(NULL);
	}

	InfantryTypeClass const * infantry;
	if (House->ActLike == HOUSE_GOOD) {
		infantry = Rule->AlliedCrew;
	} else if (House->ActLike == HOUSE_BAD) {
		infantry = Rule->SovietCrew;
	} else if (House->ActLike == HOUSE_NEUTRAL) {
		infantry = Rule->ThirdCrew;
	} else {
		infantry = Rule->Technician;
	}
	if (House->Class->Side != SIDE_NONE) {
		if (Is_Weapon_Equipped() && Percent_Chance(15)) {
			infantry = Rule->Technician;
		}
	} else {
		infantry = Rule->Technician;
	}
	return(infantry);
}

// FUNCTION: GAMEMD 0x00707DD0
int TechnoClass::Value(void) const
{
	int value = 0;

	if (Rule->Diff[House->Difficulty].IsContentScan || House->IQ >= Rule->IQContentScan) {
		if (Cargo.Is_Something_Attached()) {
			FootClass * object = Cargo.Attached_Object();

			while (object != NULL) {
				value += object->Value();
				object = (FootClass *)(ObjectClass *)object->Next;
			}
		}
	}

	return(Risk() + TClass->Reward + value);
}

// FUNCTION: GAMEMD 0x00707E60
int TechnoClass::Threat_Range(int control) const
{
	if (control == -1) return(-1);

	if (control == 0) {
		bool is_renovator = Is_Renovator();
		if (TClass->ThreatRange != 0 && !is_renovator) {
			return(TClass->ThreatRange);
		}
		return(0);
	}

	int range = TClass->ThreatRange;
	if (range == 0) {
		range = MAX(Weapon_Range(0), Weapon_Range(1));
	}

	range *= 2;
	if (control == 2) {
		range = Bound(range, 7 * CELL_LEPTON, 16 * CELL_LEPTON);
	} else {
		range = Bound(range, 0, 16 * CELL_LEPTON);
	}

	return(range);
}

// FUNCTION: GAMEMD 0x00707F60
bool TechnoClass::Is_In_Same_Zone(Coord const & coord) const
{
	MZoneType zone = TClass->MZone;

	if (zone != MZONE_NONE) {
		if (coord != COORD_NONE) {
			Cell cell1 = coord.As_Cell();
			Cell cell2 = Destination_Coord(NULL).As_Cell();

			return(Map.Is_Same_Cell_Zone(cell2, cell1, zone, ((ObjectClass *)this)->Is_Moving_Onto_Bridge(NULL), Map[cell1].IsUnderBridge, Is_Allowed_To_Leave_Map()));
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x00708080
void TechnoClass::Base_Is_Attacked(TechnoClass const * enemy)
{
	FootClass * defender[6];
	memset(defender, '\0', sizeof(defender));

	int value[ARRAY_SIZE(defender)];
	memset(value, '\0', sizeof(value));

	int count = 0;
	int weakest = 0;
	int desired = enemy->Risk() * Rule->ComputerBaseDefenseResponse;
	int risktotal = 0;

	if (enemy == NULL || House->Is_Ally(enemy) || House->Is_Human_Player() || enemy->IsInLimbo) {
		return;
	}

	if (Session.Type == GAME_NORMAL && Is_Weapon_Equipped()) return;

	if (enemy->RTTI != RTTI_INFANTRY && enemy->RTTI != RTTI_UNIT) {
		return;
	}

	if (TClass->IsInsignificant) {
		return;
	}

	if (enemy->Is_Foot() && ((FootClass *)enemy)->BaseAttackTimer != 0) {
		return;
	}

	TeamClass::Suspend_Teams(Rule->SuspendPriority, House);

	int index;
	for (index = 0; index < Infantry.Count() && desired > 0; index++) {
	 	InfantryClass * infantry = Infantry[index];
		if (infantry != NULL && infantry->IsActive && infantry->Owner() == Owner()) {

			bool basedefense = infantry->Team != NULL && infantry->Team->Class->IsBaseDefense;
			if (infantry->Team != NULL && !basedefense) {
				continue;
			}

			if (!infantry->IsTeamRecruitable || !infantry->Is_Weapon_Equipped() || !infantry->IsAutocreateRecruitable ||
					(!infantry->Current_Mission_Control().IsRecruitable && Session.Type == GAME_NORMAL)) continue;

			if (infantry->GetFireErrorWithoutRange((AbstractClass *)enemy, 0) == FIRE_ILLEGAL) {
				continue;
			}

			if (!Map.Is_Same_Cell_Zone(infantry->Destination_Coord().As_Cell(), Destination_Coord().As_Cell(), infantry->Class->MZone, infantry->Is_Moving_Onto_Bridge(), false, false)) continue;

			int threat = infantry->Rescue_Mission((AbstractClass *)enemy);

			if (!threat) {
				continue;
			}

			if (ArchiveTarget == this) {
				threat *= 100;
			}

			if (threat < 0) {
				desired += threat;
				continue;
			}

			if (count < ARRAY_SIZE(defender)) {
				defender[count] = infantry;
				value[count] = threat;
				count++;
				continue;
			}

			if (threat > weakest) {
				int newweakest = threat;

				for (int lp = 0; lp < count; lp++) {
					if (value[lp] == weakest) {
						value[lp] = threat;
						defender[lp] = (FootClass *) infantry;
						continue;
					}
					if (value[lp] < newweakest) {
						newweakest = value[lp];
					}
				}
				weakest = newweakest;
			}
		}
	}

	int index2;
	for (index2 = 0; index2 < Units.Count() && desired > 0; index2++) {
	 	UnitClass * unit = Units[index2];
		if (unit != NULL && unit->IsActive && unit->Owner() == Owner()) {

			bool basedefense = unit->Team != NULL && unit->Team->Class->IsBaseDefense;
			if (unit->Team != NULL && !basedefense) {
				continue;
			}

			if (!unit->IsTeamRecruitable || !unit->Is_Weapon_Equipped() || !unit->IsAutocreateRecruitable ||
					(!unit->Current_Mission_Control().IsRecruitable && Session.Type == GAME_NORMAL)) continue;

			if (unit->GetFireErrorWithoutRange((AbstractClass *)enemy, 0) == FIRE_ILLEGAL) {
				continue;
			}
			if (unit->Class->ResourceGatherer || unit->BunkerLinkedItem != NULL) {
				continue;
			}

			if (!Map.Is_Same_Cell_Zone(unit->Destination_Coord().As_Cell(), Destination_Coord().As_Cell(), unit->Class->MZone, unit->Is_Moving_Onto_Bridge(), false, false)) continue;

			int threat = unit->Rescue_Mission((AbstractClass *)enemy);

			if (!threat) {
				continue;
			}

			if (SlaveOwner != NULL) {
				continue;
			}

			if (threat > 0 && ArchiveTarget == this) {
				threat *= 10;
			}

			if (threat < 0) {
				desired += threat;
				continue;
			}

			if (count < ARRAY_SIZE(defender)) {
				defender[count] = unit;
				value[count] = threat;
				count++;
				continue;
			}
			if (threat > weakest) {
				int newweakest = threat;

				for (int lp = 0; lp < count; lp ++) {
					if (value[lp] == weakest) {
						value[lp] = threat;
						defender[lp] = (FootClass *) unit;
						continue;
					}
					if (value[lp] < newweakest) {
						newweakest = value[lp];
					}
				}
				weakest = newweakest;
			}
		}
	}

	if (desired > 0) {

		int lp;
		for (lp = 0; lp < count - 1; lp ++) {
			for (int lp2 = lp + 1; lp2 < count; lp2++) {
				if (value[lp] < value[lp2]) {

					value[lp] 	^= value[lp2];
					value[lp2]	^= value[lp];
					value[lp]	^= value[lp2];

					FootClass *temp;
					temp				= defender[lp];
					defender[lp]	= defender[lp2];
					defender[lp2]  = temp;
				}
			}
		}

		for (lp = 0; lp < count; lp ++) {
			bool basedefense = defender[lp]->Team != NULL && defender[lp]->Team->Class->IsBaseDefense;
			if (Percent_Chance(66) && !basedefense) {
				defender[lp]->QueueMission(MISSION_RESCUE, false);
				defender[lp]->ArchiveTarget = this;
			} else {
				defender[lp]->QueueMission(MISSION_GUARD_AREA, false);
				defender[lp]->ArchiveTarget = this;
			}
			defender[lp]->Assign_Target((AbstractClass *)enemy);
			risktotal += defender[lp]->Risk();
			if (risktotal > desired) {
				break;
			}
		}
	}

	if (risktotal > desired && enemy->Is_Foot()) {
		((FootClass *)enemy)->BaseAttackTimer = TICKS_PER_MINUTE * Rule->BaseDefenseDelay;
	}
}


// FUNCTION: GAMEMD 0x007087C0
bool TechnoClass::Is_Allowed_To_Retaliate(ObjectClass * attacker, WarheadTypeClass * warhead)
{
	if (attacker == NULL) return(false);

	if (!Techno_Type_Class()->CanRetaliate) return(false);

	if (SlaveOwner != NULL || SlaveManager != NULL) return(false);

	if (DrainTarget != NULL && !House->IsHuman) return(false);

	if (CaptureManager != NULL && CaptureManager->CannotControlAnyMore()) return(false);

	if (SpawnManager != NULL) return(false);

	if (House->Is_Human_Player() && TarCom != NULL) return(false);

	if (!Current_Mission_Control().IsRetaliate) return(false);

	if (House->Is_Ally(attacker)) return(false);

	if (attacker->IsDisguisedAs(House)) return(false);

	if (Combat_Damage() <= 0 || !Is_Weapon_Equipped()) return(false);

	TechnoTypeClass const * ttype = Techno_Type_Class();
	int which = What_Weapon_Should_I_Use(attacker);
	FireErrorType error = (FireErrorType)GetFireErrorWithoutRange(attacker, which);
	if (error == FIRE_ILLEGAL || error == FIRE_CANT) return(false);

	if (House->Is_Human_Player() && attacker->RTTI == RTTI_BUILDING &&
			(RTTI == RTTI_INFANTRY && ((InfantryTypeClass const *)ttype)->IsBomber || Has_Ability(ABILITY_C4))) {
		return(false);
	}

	if (House->Is_Human_Player() && RTTI == RTTI_UNIT) {
		BuildingTypeClass const * deploys_into = ((UnitClass const *)this)->Class->DeploysInto;
		if (deploys_into != NULL && deploys_into->IsArtillary) {
			return(false);
		}
	}

	if (House->Is_Human_Player() && !Rule->IsSmartDefense && RTTI != RTTI_BUILDING) {
		if (CurrentMission != MISSION_GUARD_AREA && CurrentMission != MISSION_GUARD && CurrentMission != MISSION_PATROL) {
			return(false);
		}
	}

	if (Is_Foot() && ((FootClass *)this)->Team != NULL && ((FootClass *)this)->Team->Class->IsSuicide) {
		return(false);
	}

	if (!House->Is_Human_Player() && TarCom->Is_Object()
			&& Target_Threat((TechnoClass *)TarCom) > Target_Threat((TechnoClass *)attacker)) {
		return(false);
	}

	if (Is_Foot() && attacker == ((FootClass *)this)->ParasiteEatingMe) {
		return(false);
	}

	WeaponDataStruct const * wdata = Get_Class_Weapon_Data(which);
	WeaponTypeClass const * weapon = wdata->Weapon;
	if (weapon != NULL && weapon->WarheadPtr != NULL) {
		if ((float)weapon->WarheadPtr->Modifier[attacker->Techno_Type_Class()->Armor] > 0.01f) {
			return(true);
		}
		return(false);
	}

	return(true);
}

// FUNCTION: GAMEMD 0x00708B30
int TechnoClass::Get_Ownable(void) const
{
	return(TClass->Get_Ownable());
}

// FUNCTION: GAMEMD 0x00708B40
int TechnoClass::Risk(void) const
{
	TechnoTypeClass const * ttptr = Techno_Type_Class();
	if (ttptr != NULL) {
		if (Fetch_RTTI() == RTTI_BUILDING) {
			if (GetOccupantCount() > 0) {
				int threat = Rule->ThreatPerOccupant;
				return(threat * GetOccupantCount());
			}
			if (BunkerLinkedItem != NULL) {
				return(BunkerLinkedItem->Techno_Type_Class()->Risk);
			}
		}
		return(ttptr->Risk);
	}

	return(0);
}

// FUNCTION: GAMEMD 0x00708BC0
double TechnoClass::Tiberium_Load(void) const
{
	if (Techno_Type_Class()->Capacity != 0) {
		double amount = Storage.Get_Total_Amount();
		return(amount / Techno_Type_Class()->Capacity);
	}
	return(0.0);
}

// FUNCTION: GAMEMD 0x00708C10
FacingType TechnoClass::Desired_Load_Dir(ObjectClass * , Cell & moveto) const
{
	moveto = CELL_NONE;
	return(FACING_N);
}

// FUNCTION: GAMEMD 0x00708C30
int TechnoClass::Pip_Count(void) const
{
	double maximum, current;
	switch (Techno_Type_Class()->PipScale) {

		case PIPSCALE_AMMO:
			current = Ammo;
			maximum = Techno_Type_Class()->Max_Pips();
			break;

		case PIPSCALE_CHARGE:
			if (CaptureManager == NULL) {
				return(0);
			}
			current = CaptureManager->GetControlledCount();
			maximum = Techno_Type_Class()->Max_Pips();
			break;

		case PIPSCALE_PASSENGERS:
			current = Cargo.How_Many();
			maximum = Techno_Type_Class()->Max_Pips();
			break;

		case PIPSCALE_TIBERIUM:
			current = Storage.Get_Total_Amount();
			maximum = Techno_Type_Class()->Capacity;
			break;

		default:
			return(0);
	}

	int retval = Techno_Type_Class()->Max_Pips() * (current / maximum) + 0.5;
	if (!retval && current > 0) retval = 1;
	return(retval);
}

// FUNCTION: GAMEMD 0x00708D70
DirType TechnoClass::Fire_Direction(void) const
{
	return(Turret_Facing());
}

// FUNCTION: GAMEMD 0x00708D90
void TechnoClass::QueueVoice(int voice)
{
	if (AllowVoice && voice != -1 && House->Is_Player_Control()) {
		QueuedVoiceIndex = voice;
	}
}

#pragma warning(push)
#pragma warning(disable : 4716)
// FUNCTION: GAMEMD 0x00708DC0
int TechnoClass::VoiceCapture(void)
{
	if (Techno_Type_Class()->VoiceCapture != -1) {
		QueueVoice(Techno_Type_Class()->VoiceCapture);
	} else {
		VoiceEnter();
	}
}
#pragma warning(pop)

#pragma warning(push)
#pragma warning(disable : 4716)
// FUNCTION: GAMEMD 0x00708E00
int TechnoClass::VoiceDeploy(void)
{
	if (!SkipDeployVoice) {
		if (this != NULL && Is_Infantry() && As_Infantry(this)->Is_Deploying()) {
			if (Techno_Type_Class()->VoiceUndeploy != -1) {
				QueueVoice(Techno_Type_Class()->VoiceUndeploy);
			}
		} else if (Techno_Type_Class()->VoiceDeploy != -1) {
			QueueVoice(Techno_Type_Class()->VoiceDeploy);
		}
	}
	SkipDeployVoice = false;
}
#pragma warning(pop)

// FUNCTION: GAMEMD 0x00708EB0
void TechnoClass::Response_Select(void)
{
	if (SlaveOwner != NULL) {
		if (Techno_Type_Class()->VoiceSelectEnslaved.Count()) {
			QueueVoice(Techno_Type_Class()->VoiceSelectEnslaved.Pick(NonCriticalRandomNumber()));
		}
	} else if (Deactivated) {
		if (Techno_Type_Class()->VoiceSelectDeactivated.Count()) {
			QueueVoice(Techno_Type_Class()->VoiceSelectDeactivated.Pick(NonCriticalRandomNumber()));
		}
	} else if (Techno_Type_Class()->VoiceSelect.Count()) {
		QueueVoice(Techno_Type_Class()->VoiceSelect.Pick(NonCriticalRandomNumber()));
	}
}

// FUNCTION: GAMEMD 0x00708FC0
void TechnoClass::Response_Move(void)
{
	if (Techno_Type_Class()->VoiceMove.Count()) {
		QueueVoice(Techno_Type_Class()->VoiceMove.Pick(NonCriticalRandomNumber()));
	}
}

#pragma warning(push)
#pragma warning(disable : 4716)
// FUNCTION: GAMEMD 0x00709020
int TechnoClass::VoiceEnter(void)
{
	if (Techno_Type_Class()->VoiceEnter != -1) {
		QueueVoice(Techno_Type_Class()->VoiceEnter);
	} else {
		Response_Move();
	}
}
#pragma warning(pop)

#pragma warning(push)
#pragma warning(disable : 4716)
// FUNCTION: GAMEMD 0x00709060
int TechnoClass::VoiceHarvest(void)
{
	if (Techno_Type_Class()->VoiceHarvest != -1) {
		QueueVoice(Techno_Type_Class()->VoiceHarvest);
	} else {
		Response_Move();
	}
}
#pragma warning(pop)

// FUNCTION: GAMEMD 0x007090A0
void TechnoClass::Response_Attack(AbstractClass *target)
{
	int voice = What_Weapon_Should_I_Use(target);
	WeaponTypeClass *weapon = Get_Class_Weapon_Data(voice)->Weapon;

	if (weapon != NULL && weapon->Attack < 0 && Is_Type_Named("FV")) {
		voice = Rule->VoiceIFVRepair;
	} else if (Veterancy.Is_Elite()) {
		if (voice == 0) {
			voice = Techno_Type_Class()->VoicePrimaryEliteWeaponAttack;
		} else {
			voice = Techno_Type_Class()->VoiceSecondaryEliteWeaponAttack;
		}
	} else {
		if (voice == 0) {
			voice = Techno_Type_Class()->VoicePrimaryWeaponAttack;
		} else {
			voice = Techno_Type_Class()->VoiceSecondaryWeaponAttack;
		}
	}

	if (Techno_Type_Class()->VoiceAttack.Count() == 0) {
		if (voice != -1) {
		queue:
			QueueVoice(voice);
		}
	} else if (voice != -1) {
		goto queue;
	} else {
		QueueVoice(Techno_Type_Class()->VoiceAttack.Pick(NonCriticalRandomNumber()));
	}
}

// FUNCTION: GAMEMD 0x007091D0
bool TechnoClass::CanPassiveAcquireTargets(void) const
{
	if (IsWarpingSomethingOut() || SlaveOwner != NULL) {
		return(false);
	}
	if (!Techno_Type_Class()->CanPassiveAquire) {
		return(false);
	}
	if (Fetch_RTTI() == RTTI_BUILDING && ((BuildingClass const *)this)->Class->CanBeOccupied && GetOccupantCount() == 0) {
		return(false);
	}
	bool cannotControl = (CaptureManager != NULL && CaptureManager->CannotControlAnyMore());
	if (Is_Renovator() && House->Is_Human_Player()) {
		return(false);
	}
	if (!cannotControl) {
		if (Is_Weapon_Equipped()) {
			return(true);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00709290
bool TechnoClass::CanOpportunityFire(void) const
{
	if (TarCom == NULL && !House->Is_Human_Player() && Is_Foot() && ((FootClass const *)this)->Team != NULL
		&& !((FootClass const *)this)->Team->Class->IsSuicide && ((FootClass const *)this)->Team->Class->IsAggressive
		&& CurrentMission == MISSION_MOVE) {
		return(true);
	}
	if (!CanPassiveAcquireTargets()) {
		return(false);
	}
	if (CurrentMission == MISSION_MOVE) {
		if (Techno_Type_Class()->BalloonHover) {
			if (!Is_Foot()) {
				return(false);
			}
			if (((FootClass const *)this)->NavCom == Get_Cell_Ptr()) {
				if (PlanningToken == NULL || PlanningToken->Node_Count() <= 0) {
					return(true);
				}
			}
		}
	}
	if (CurrentMission == MISSION_MOVE && this != NULL && Fetch_RTTI() == RTTI_UNIT) {
		UnitClass const * unit = (Fetch_RTTI() == RTTI_UNIT) ? (UnitClass const *)this : NULL;
		if (unit->Class->IsSimpleDeployer) {
			FootClass const * foot = (AbstractFlags & ABSTRACT_FOOT) ? (FootClass const *)this : NULL;
			if (foot->NavCom == Get_Cell_Ptr()) {
				if (PlanningToken == NULL || PlanningToken->Node_Count() <= 0) {
					return(true);
				}
			}
		}
	}
	if (Techno_Type_Class()->OpportunityFire) {
		return(true);
	}
	if (CurrentMission != MISSION_GUARD) {
		return(false);
	}
	int weapon = IsNotSprayAttack();
	WeaponDataStruct const * data = Get_Class_Weapon_Data(weapon);
	bool areaFire = (data != NULL && data->Weapon != NULL && data->Weapon->AreaFire);
	bool current = (What_Weapon_Should_I_Use(TarCom) == weapon);
	if (areaFire && current) {
		return(false);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x00709460
int TechnoClass::Can_Fire_From_Here(FireErrorType error) const
{
	if (error == FIRE_ILLEGAL || error == FIRE_CANT || error == FIRE_RANGE) {
		return(false);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x00709480
bool TechnoClass::Scan_For_Target(void)
{
	bool result = false;
	if (CanOpportunityFire()) {
		AbstractClass * old = TarCom;
		LastTargetScanFrame = ::Frame;
		if ((result = Target_Something_Nearby(Center_Coord(), THREAT_RANGE)) != false) {
			if (TarCom != old) {
				ShouldLoseTargetNow = true;
			}
		}
	}
	return(result);
}

// FUNCTION: GAMEMD 0x007094E0
bool TechnoClass::Is_Moving_Guarding_Or_Harvesting(void) const
{
	return(CurrentMission == MISSION_MOVE || CurrentMission == MISSION_HARVEST || CurrentMission == MISSION_GUARD);
}

// FUNCTION: GAMEMD 0x00709500
bool TechnoClass::Is_Passive_Mission(void) const
{
	return(CurrentMission == MISSION_SLEEP || CurrentMission == MISSION_ENTER || CurrentMission == MISSION_STOP
		|| CurrentMission == MISSION_AMBUSH || CurrentMission == MISSION_UNLOAD || CurrentMission == MISSION_CONSTRUCTION
		|| CurrentMission == MISSION_DECONSTRUCTION || CurrentMission == MISSION_REPAIR || CurrentMission == MISSION_MISSILE
		|| CurrentMission == MISSION_HARMLESS || CurrentMission == MISSION_WAIT || CurrentMission == MISSION_OPEN);
}

// FUNCTION: GAMEMD 0x00709550
void TechnoClass::Distribute_Fire(void)
{
	if (CurrentTargets.Count() == 0) {
		AttackedTargets.Clear();
		return;
	}

	for (int index = AttackedTargets.Count() - 1; index >= 0; --index) {
		AbstractClass * target = AttackedTargets[index];
		bool found = false;

		for (int current = 0; current < CurrentTargets.Count(); current++) {
			if (target == CurrentTargets[current]) {
				found = true;
				break;
			}
		}

		if (!found) {
			AttackedTargets.Delete_Index(index);
		}
	}

	DynamicVectorClass<AbstractClass *> targets;
	DynamicVectorClass<int> values;

	int attacked = AttackedTargets.Count();
	if (attacked > 0) {
		int count = CurrentTargets.Count();

		for (int index = 0; index < count; index++) {
			AbstractClass * target = CurrentTargets[index];
			bool found = false;

			for (int past = 0; past < attacked; past++) {
				if (target == AttackedTargets[past]) {
					found = true;
					break;
				}
			}

			if (!found) {
				targets.Add(target);
				values.Add(CurrentTargetThreatValues[index]);
			}
		}
	}

	if (targets.Count() == 0) {
		AttackedTargets.Clear();

		int count = CurrentTargets.Count();
		int best = 0;
		AbstractClass * pick = NULL;

		for (int index = 0; index < count; index++) {
			int value = CurrentTargetThreatValues[index];
			if (value > best) {
				best = value;
				pick = CurrentTargets[index];
			}
		}

		Assign_Target(pick);
	} else {
		int best = 0;
		AbstractClass * pick = NULL;
		int index = 0;

		if (index < targets.Count()) {
			do {
				AbstractClass * target = targets[index];

				if (values[index] > best) {
					pick = target;
					best = values[index];
				}

				index++;
			} while (index < targets.Count());
		}

		Assign_Target(pick);
	}
}

// FUNCTION: GAMEMD 0x00709800
int TechnoClass::Is_Not_Guard_Or_Sticky(FireErrorType error) const
{
	if (error == FIRE_ILLEGAL || error == FIRE_CANT) {
		return(false);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x00709820
bool TechnoClass::Target_Something_Nearby(Coord const & coord, ThreatType threat)
{
	LastTargetScanFrame = ::Frame;
	if (CurrentMission == MISSION_GUARD_AREA) {
		int r = Scen->RandomNumber(0, 2);
		TargetingTimer = Rule->GuardAreaTargetingDelay + r;
	} else {
		int r = Scen->RandomNumber(0, 2);
		TargetingTimer = Rule->NormalTargetingDelay + r;
	}
	threat = ThreatType(threat & (THREAT_RANGE|THREAT_AREA));

	if (TarCom != NULL && ShouldLoseTargetNow) {
		int primary = What_Weapon_Should_I_Use(TarCom);
		FireErrorType error = Can_Fire(TarCom, primary, true);
		if (error == FIRE_CANT && SpawnManager != NULL) {
			SpawnManager->ResetTarget();
		} else if (error == FIRE_CANT || error == FIRE_ILLEGAL || error == FIRE_RANGE) {
			Assign_Target(NULL);
		}
	}

	if (TarCom == NULL) {
		AbstractClass * found = Greatest_Threat(threat, coord, false);
		if (Techno_Type_Class()->DistributedFire) {
			Distribute_Fire();
		} else {
			if (found != NULL) {
				Assign_Target(found);
			}
			int weapon = What_Weapon_Should_I_Use(TarCom);
			TechnoClass * target = As_Techno(found);
			WeaponTypeClass const * wp = Get_Class_Weapon_Data(weapon)->Weapon;
			if (target != NULL && wp != NULL && !wp->Bullet->IsInaccurate) {
				target->EstimatedHealth -= Estimate_Damage(target, wp);
			}
		}
	}
	return(TarCom != NULL);
}

// FUNCTION: GAMEMD 0x007099D0
int TechnoClass::Exit_Object(TechnoClass *, Cell)
{
	return(0);
}

// FUNCTION: GAMEMD 0x007099E0
bool TechnoClass::Is_Ready_To_Random_Animate(void) const
{
	return(IdleTimer == 0);
}

// FUNCTION: GAMEMD 0x00709A20
void TechnoClass::Set_Follow_Target(AbstractClass *)
{
}

// FUNCTION: GAMEMD 0x00709A30
void TechnoClass::Assign_Destination(AbstractClass *, bool)
{
}

// FUNCTION: GAMEMD 0x00709A40
bool TechnoClass::Enter_Idle_Mode(bool, bool)
{
	if (TemporalImUsing != NULL && TemporalImUsing->Target != NULL) {
		TemporalImUsing->LetGo();
	}
	if (!RefreshMegaMission() && IsNotWarpingIn()) {
		TryNextPlanningTokenNode();
	}
	return(false);
}


Point2D Plain_Text_Print_Wide(wchar_t const * text, Surface * surface, Rect const * rect, Point2D const * pt, unsigned fore, unsigned back, TextPrintType flag, int scheme, int unused);

// FUNCTION: GAMEMD 0x00709A90
void TechnoClass::Draw_Pips(Point2D const &point, Point2D const &center, Rect const &window) const
{
	int i;
	Point2D offset(4, 2);
	Point2D xy = point + Point2D(6, -1);
	ShapeSet const *pip_shapes = (ShapeSet const *)Class_Of()->PipShapes;
	ShapeSet const *pips1 = (ShapeSet const *)Class_Of()->PipShapes;
	ShapeSet const *pips2 = (ShapeSet const *)Class_Of()->Pip2Shapes;
	bool building = Fetch_RTTI() == RTTI_BUILDING;
	if (!building) {
		xy = point + Point2D(-5, 0);
		offset = Point2D(4, 0);
		pip_shapes = pips2;
	}
	if (Fetch_RTTI() == RTTI_INFANTRY) xy = xy + Point2D(11, 0);
	if (building && Techno_Type_Class()->PipScale == PIPSCALE_TIBERIUM) return;
	int spawns = Techno_Type_Class()->SpawnsNumber;
	if (spawns > 0) {
		int docked = SpawnManager->CountDockedSpawns();
		for (i = 0; i < spawns; i++) {
			int full = PIP_GREEN;
			int empty = PIP_EMPTY;
			Draw_Shape(*LogicalSurface, *NormalDrawer, pip_shapes, i < docked ? full : empty, xy + offset * i, window, ShapeFlags_Type(SHAPE_CENTER | SHAPE_WIN_REL));
		}
	}
	if (building) {
		BuildingClass const *self = static_cast<BuildingClass const *>(this);
		int occupants = self->Class->MaxNumberOccupants;
		int count = self->GetOccupantCount();
		if (self->Class->ShowOccupantPips && occupants > 0) {
			for (i = 0; i < occupants; i++) {
				int frame;
				if (i < count && self->Occupants[i] != NULL) frame = self->Occupants[i]->Class->OccupyPip;
				else frame = PIP_PERSON_EMPTY;
				Draw_Shape(*LogicalSurface, *NormalDrawer, pip_shapes, frame, xy + offset * i, window, ShapeFlags_Type(SHAPE_CENTER | SHAPE_WIN_REL));
			}
		}
	}
	if (Techno_Type_Class()->Max_Passengers() > 0) {
		Point2D shift(0, 0);
		int pips = Class_Of()->Max_Pips();
		Techno_Type_Class();
		int *colors = new int[pips];
		for (int c = 0; c < pips; c++) colors[c] = PIP_EMPTY;
		int passengers = Cargo.How_Many();
		int index = Cargo.GetTotalSize() - 1;
		if (this && Fetch_RTTI() == RTTI_BUILDING && As_Building(this)->IsAbsorbAllowed()) {
			ObjectClass const *object = Cargo.Attached_Object();
			for (i = 0; i < passengers && object; i++) {
				if (object->Fetch_RTTI() == RTTI_INFANTRY) colors[i] = static_cast<InfantryClass const *>(object)->Class->Pip;
				else colors[i] = object->Fetch_RTTI() == RTTI_UNIT ? PIP_RED : PIP_GREEN;
				object = object->Next;
			}
		} else {
			if (index >= pips) {
				delete colors;
				return;
			}
			ObjectClass const *object = Cargo.Attached_Object();
			for (i = 0; i < passengers && object; i++) {
				if (object->Fetch_RTTI() == RTTI_INFANTRY) {
					int size = (int)(static_cast<TechnoClass const *>(object)->Techno_Type_Class()->Size - 1.0);
					for (int k = size; k > 0; k--) colors[index--] = PIP_WHITE;
					colors[index] = static_cast<InfantryClass const *>(object)->Class->Pip;
				} else if (object->Fetch_RTTI() == RTTI_UNIT) {
					int size = (int)(static_cast<TechnoClass const *>(object)->Techno_Type_Class()->Size - 1.0);
					for (int k = size; k > 0; k--) colors[index--] = PIP_WHITE;
					colors[index] = PIP_BLUE;
				} else colors[index] = PIP_GREEN;
				object = object->Next;
				index--;
			}
		}
		int start = 0;
		if (Techno_Type_Class()->Gunner) {
			Draw_Shape(*LogicalSurface, *NormalDrawer, pip_shapes, colors[0], xy, window, ShapeFlags_Type(SHAPE_CENTER | SHAPE_WIN_REL));
			start = 1;
			shift = offset * 2;
		}
		for (int j = start; j < pips; j++) {
			Draw_Shape(*LogicalSurface, *NormalDrawer, pip_shapes, colors[j], xy + shift + offset * j, window, ShapeFlags_Type(SHAPE_CENTER | SHAPE_WIN_REL));
		}
		delete colors;
	} else {
		int pips = Pip_Count();
		int maximum = Techno_Type_Class()->Max_Pips();
		if (Techno_Type_Class()->PipScale == PIPSCALE_CHARGE) {
			for (i = 0; i < maximum; i++) {
				int frame = PIP_EMPTY;
				if (i < pips) frame = PIP_GREEN;
				Draw_Shape(*LogicalSurface, *NormalDrawer, pip_shapes, frame, xy + offset * i, window, ShapeFlags_Type(SHAPE_CENTER | SHAPE_WIN_REL));
			}
			bool flag = false;
			if (CaptureManager && CaptureManager->IsOverloading(&flag)) {
				int overload_frame = PIP_WHITE;
				int ordinary_frame = PIP_RED;
				int frame = flag ? overload_frame : ordinary_frame;
				Draw_Shape(*LogicalSurface, *NormalDrawer, pip_shapes, frame, xy + offset * i, window, ShapeFlags_Type(SHAPE_CENTER | SHAPE_WIN_REL));
			}
		}
		if (Techno_Type_Class()->PipScale == PIPSCALE_TIBERIUM) {
			float gold = Storage.Get_Amount(0);
			float gems = Storage.Get_Amount(2);
			float ore = Storage.Get_Amount(3);
			float other = Storage.Get_Amount(1);
			int greenpips = (int)(maximum * ((double)(ore + gems + gold) / Techno_Type_Class()->Capacity) + 0.5);
			int bluepips = (int)(maximum * ((double)other / Techno_Type_Class()->Capacity) + 0.5);
			for (i = 0; i < maximum; i++) {
				int shape = PIP_EMPTY;
				if (bluepips > 0) {
					shape = PIP_BLUE;
					bluepips--;
				} else if (greenpips > 0) {
					shape = PIP_YELLOW;
					greenpips--;
				}
				Draw_Shape(*LogicalSurface, *NormalDrawer, pip_shapes, shape, xy + offset * i, window, ShapeFlags_Type(SHAPE_CENTER | SHAPE_WIN_REL));
			}
		} else if (Techno_Type_Class()->PipScale == PIPSCALE_AMMO) {
			int wrap = Techno_Type_Class()->PipWrap;
			if (wrap == 0) {
				int left = pips;
				for (int i = 0; i < maximum; i++) {
					if (left > 0) {
						left--;
						Draw_Shape(*LogicalSurface, *NormalDrawer, pips2, 13, xy + offset * i - Point2D(0, 3), window, ShapeFlags_Type(SHAPE_CENTER | SHAPE_WIN_REL));
					}
				}
			} else {
				int rows = maximum / wrap;
				for (i = 0; i < wrap; i++) {
					int frame = 14;
					for (int j = rows - 1; j >= 0; j--) {
						if (i + j * wrap < Ammo) {
							frame = j + 15;
							break;
						}
					}
					Draw_Shape(*LogicalSurface, *NormalDrawer, pips2, frame, xy + offset * i - Point2D(0, 3), window, ShapeFlags_Type(SHAPE_CENTER | SHAPE_WIN_REL));
				}
			}
		}
	}
	bool selfheal = false;
	bool flash = false;
	int healframe = 13;
	Point2D heal_offset(0, 0);
	if (Fetch_RTTI() == RTTI_INFANTRY || (Fetch_RTTI() == RTTI_UNIT && Techno_Type_Class()->Organic)) {
		if (House->Has_Infantry_Self_Heal()) {
			selfheal = true;
			if (Frame % Rule->SelfHealInfantryFrames <= 5 && Strength < Techno_Type_Class()->MaxStrength) flash = true;
			healframe = 13;
		}
	}
	if (Fetch_RTTI() == RTTI_UNIT && !Techno_Type_Class()->Organic) {
		if (House->Has_Unit_Self_Heal()) {
			selfheal = true;
			if (Frame % Rule->SelfHealUnitFrames <= 5 && Strength < Techno_Type_Class()->MaxStrength) flash = true;
			healframe = 20;
		}
	}
	if (Fetch_RTTI() == RTTI_UNIT) { heal_offset = Point2D(38, -32); }
	else if (Fetch_RTTI() == RTTI_INFANTRY) { heal_offset = Point2D(19, -35); }
	if (selfheal) {
		if (flash) Draw_Shape(*LogicalSurface, *NormalDrawer, pips1, healframe, heal_offset + xy, window, ShapeFlags_Type(SHAPE_CENTER | SHAPE_WIN_REL | SHAPE_DARKEN));
		else Draw_Shape(*LogicalSurface, *NormalDrawer, pips1, healframe, heal_offset + xy, window, ShapeFlags_Type(SHAPE_CENTER | SHAPE_WIN_REL));
	}
	if (Fetch_RTTI() != RTTI_BUILDING) Draw_Text_Overlay(point + Point2D(-10, 10), point, window);
	if (Group >= 0 && Group < 10) {
		int group = Group + 1;
		if (group == 10) group = 0;
		int yval = Fetch_RTTI() == RTTI_INFANTRY ? -36 : -33;
		wchar_t text[10];
		swprintf(text, L"%d", group < 10 ? group : 0);
		Point2D where = point + Point2D(-4, yval - 3);
		Rect box = Drawing_GetTextDimensions(text, where, TPF_EFNT|TPF_FULLSHADOW, 2, -2);
		box = Intersect(box, window);
		box.X--;
		box.Width++;
		RGBClass color = House->RemapColorRGB;
		int pixel = DSurface::Build_Hicolor_Pixel(color);
		LogicalSurface->Fill_Rect(box, 0);
		LogicalSurface->Draw_Rect(box, pixel);
		Plain_Text_Print_Wide(text, LogicalSurface, &window, &where, pixel, TBLACK, TextPrintType(TPF_EFNT|TPF_FULLSHADOW), -1, 1);
	}
}

// FUNCTION: GAMEMD 0x0070A990
void TechnoClass::DrawVeterancyPips(Point2D const & point, Rect const & rect) const
{
	ShapeSet const * shapes = (ShapeSet const *)Class_Of()->PipShapes;
	int frame = -1;
	if (Veterancy.Is_Veteran()) {
		frame = 14;
	}
	if (Veterancy.Is_Elite()) {
		frame = 15;
	}
	if (Veterancy.Is_Dumbass()) {
		frame = 19;
	} else if (frame == -1) {
		return;
	}

	Point2D xy = point + Point2D(5, 2);
	if (RTTI != RTTI_INFANTRY) {
		xy.X += 5;
		xy.Y += 4;
	}
	Draw_Shape(*LogicalSurface, *NormalDrawer, shapes, frame, xy, rect, ShapeFlags_Type(SHAPE_ALPHA|SHAPE_WIN_REL|SHAPE_CENTER), NULL, -2, ZGRAD_GROUND, NORMAL_LIGHT);
}

Point2D Simple_Text_Print_Wide(wchar_t const * text, Surface * surface, Rect const * bounds, Point2D const * pt, unsigned fore, unsigned back, TextPrintType flags, int unused);


// FUNCTION: GAMEMD 0x0070AA60
void TechnoClass::Draw_Text_Overlay(Point2D const & point1, Point2D const & point2, Rect const & cliprect) const
{
	wchar_t buffer[128];
	wchar_t const * text;

	if (RTTI == RTTI_BUILDING && ((BuildingClass const *)this)->Class->Power > 0 && !IsLeader) {
		swprintf(buffer, StringTable::LoadString("TXT_POWER_DRAIN2", NULL, "D:\\ra2mdpost\\Techno.CPP", 15483), House->Power_Output(), House->Power_Drain());
		Rect box = Drawing_GetTextDimensions(buffer, point2, TPF_EFNT|TPF_CENTER|TPF_FULLSHADOW, 4, 2);
		box = Intersect(box, cliprect);
		int color = DSurface::Build_Hicolor_Pixel(House->RemapColorRGB);
		LogicalSurface->Fill_Rect(box, 0);
		LogicalSurface->Draw_Rect(box, color);
		Simple_Text_Print_Wide(buffer, LogicalSurface, &cliprect, &point2, color, TBLACK, TextPrintType(TPF_EFNT|TPF_CENTER|TPF_FULLSHADOW), 1);
	}

	if (IsLeader) {
		text = StringTable::LoadString("TXT_PRIMARY", NULL, "D:\\ra2mdpost\\Techno.CPP", 15502);
		if (RTTI == RTTI_BUILDING && ((BuildingClass const *)this)->Class->Width() == 1) {
			text = StringTable::LoadString("TXT_PRI", NULL, "D:\\ra2mdpost\\Techno.CPP", 15504);
		}
		Rect box = Drawing_GetTextDimensions(text, point2, TPF_EFNT|TPF_CENTER|TPF_FULLSHADOW, 4, 2);
		box = Intersect(box, cliprect);
		int color = DSurface::Build_Hicolor_Pixel(House->RemapColorRGB);
		LogicalSurface->Fill_Rect(box, 0);
		LogicalSurface->Draw_Rect(box, color);
		Simple_Text_Print_Wide(text, LogicalSurface, &cliprect, &point2, color, TBLACK, TextPrintType(TPF_EFNT|TPF_CENTER|TPF_FULLSHADOW), 1);
	}
}

// FUNCTION: GAMEMD 0x0070AD50
Cell TechnoClass::Find_Exit_Cell(TechnoClass const * techno, unsigned) const
{
	return(Docking_Coord((TechnoClass *)techno).As_Cell());
}

// FUNCTION: GAMEMD 0x0070ADA0
int TechnoClass::Refund_Amount(void) const
{
	return(Techno_Type_Class()->GetRefund(House, false));
}

// FUNCTION: GAMEMD 0x0070ADC0
void TechnoClass::Look(bool incremental, bool dontmap)
{
	if (IsInPlayfield && (!House->Class->IsMultiplayPassive || Session.Type == GAME_NORMAL)) {
		Coord position = PositionCoord;
		int sight_increase = 10 * (position.Z / Rule->LeptonsPerSightIncrease);
		if (sight_increase > SightIncrease) {
			incremental = false;
		}
		SightIncrease = sight_increase;

		int sight_range = Techno_Type_Class()->SightRange * (SightIncrease * 0.01 + 1.0);
		if (Has_Ability(ABILITY_SIGHT) && Rule->VeteranSight != 0.0) {
			sight_range *= Rule->VeteranSight;
		}

		if (sight_range) {
			Coord reveal = PositionCoord;
			Map.RevealArea1(&reveal, sight_range, House, incremental, dontmap, false, true, true);
		}
	}
}

// FUNCTION: GAMEMD 0x0070AF50
void TechnoClass::UpdateSight(bool incremental, bool dont_map, bool use_house, HouseClass * house, int override_range)
{
	if (IsInPlayfield && !House->Class->IsMultiplayPassive) {
		if (Techno_Type_Class()->SightRange != 0 || override_range != 0) {
			Coord position = PositionCoord;
			int sight_increase = 10 * (position.Z / Rule->LeptonsPerSightIncrease);
			if (sight_increase > SightIncrease) {
				incremental = false;
			}
			SightIncrease = sight_increase;

			int sight_range = Techno_Type_Class()->SightRange * (SightIncrease * 0.01 + 1.0);
			if (Has_Ability(ABILITY_SIGHT) && Rule->VeteranSight != 0.0) {
				sight_range *= Rule->VeteranSight;
			}
			if (override_range != 0) {
				sight_range = override_range;
			}

			if (!IsSightRevealed) {
				IsSightRevealed = true;
				LastSightCoords = PositionCoord;
				LastSightRange = sight_range;
				if (sight_range != 0) {
					if (use_house && house != NULL) {
						Coord reveal = PositionCoord;
						Map.Sight_From(&reveal, sight_range, house, incremental, dont_map, false, true, false);
					} else {
						Coord reveal = PositionCoord;
						Map.Sight_From(&reveal, sight_range, House, incremental, dont_map, false, true, false);
					}
				}
			} else if (use_house && sight_range != 0 && house != NULL) {
				Coord reveal = PositionCoord;
				Map.Sight_From(&reveal, sight_range, house, incremental, dont_map, false, true, false);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0070B1D0
void TechnoClass::RemoveSight(bool incremental, bool dont_map, bool use_house, HouseClass * house)
{
	if (IsInPlayfield && !House->Class->IsMultiplayPassive) {
		if (IsSightRevealed) {
			int range = LastSightRange;
			IsSightRevealed = false;
			if (range != 0) {
				if (use_house && house != NULL) {
					Map.Sight_From(&LastSightCoords, range, house, incremental, dont_map, false, true, true);
					return;
				}
				if (LastSightRange != 0) {
					Map.Sight_From(&LastSightCoords, range, House, incremental, dont_map, false, true, true);
				}
			}
		} else if (use_house && LastSightRange != 0 && house != NULL) {
			Map.Sight_From(&LastSightCoords, LastSightRange, house, incremental, dont_map, false, true, true);
		}
	}
}

// FUNCTION: GAMEMD 0x0070B280
void TechnoClass::Rock(Coord const & coord, float force, bool full)
{
	if (Techno_Type_Class()->Voxel.VoxLib != NULL && !Techno_Type_Class()->Voxel.VoxLib->Load_Failed()) {
		Coord pos = PositionCoord;
		Vector3 vec1;
		vec1.X = pos.X - coord.X;
		vec1.Y = coord.Y - pos.Y;
		vec1.Z = pos.Z - coord.Z;
		Vector3 vec2 = vec1;

		double theta = PrimaryFacing.Current().As_Radian();
		float sangle = fastmath::sin(theta);
		Vector3 facing(fastmath::cos(theta), sangle, 0.0f);

		float dist1 = (float)fastmath::sqrt((double)vec1.X * vec1.X + (double)vec1.Y * vec1.Y + (double)vec1.Z * vec1.Z);

		float scale = (0.04f - dist1 * 0.000025f) * force / Techno_Type_Class()->Weight;

		if (fabs(dist1) >= 0.00002 && scale >= 0.01f) {
			if (scale > 0.05f) {
				scale = 0.05f;
			}

			vec2.Z = 0.0;
			double len = fastmath::sqrt(vec2.X * vec2.X + vec2.Y * vec2.Y);

			Vector3 normal;
			if (len != 0.0) {
				normal = vec2 / len;
			} else {
				normal = vec2;
			}

			float forward = normal * facing;
			Vector3 side = Vector3::Cross_Product(normal, facing);
			float dist2 = (float)fastmath::sqrt((double)side.X * side.X + (double)side.Y * side.Y + (double)side.Z * side.Z);
			float c2 = facing.X;
			float s2 = sangle;
			float c3 = facing.X;
			float s3 = sangle;
			if (fabs(c2 * forward - s2 * dist2 - normal.X) > 0.0002 || fabs(c3 * dist2 + s3 * forward - normal.Y) > 0.0002) {
				dist2 = -dist2;
			}
			RockingForwardsPerFrame = full ? forward * scale : forward * scale * 0.5f;
			RockingSidewaysPerFrame = -(dist2 * scale);
		}
	}
}

// FUNCTION: GAMEMD 0x0070B570
void TechnoClass::Rocking_AI(void)
{
	bool positive = AngleRotatedSideways > 2e-05;
	bool negative = AngleRotatedSideways < -2e-05;

	if (IsSinking) {
		if ((AngleRotatedForwards < 0.0f ? -AngleRotatedForwards : AngleRotatedForwards) < (float)(M_PI / 4)) {
			switch (PrimaryFacing.Current().As_Dir8()) {
				case FACING_N:
				case FACING_W:
				case FACING_NW:
					AngleRotatedForwards -= 0.01;
					return;

				default:
					AngleRotatedForwards += 0.01;
					return;
			}
		}
		return;
	}

	if (IsRocking) {
		AngleRotatedForwards += RockingForwardsPerFrame;
		AngleRotatedSideways += RockingSidewaysPerFrame;
		if (Techno_Type_Class()->BalloonHover) {
			AngleRotatedForwards = MAX(AngleRotatedForwards, (float)(-M_PI / 4));
			AngleRotatedSideways = MAX(AngleRotatedSideways, (float)(-M_PI / 4));
			AngleRotatedSideways = MIN(AngleRotatedSideways, (float)(M_PI / 4));
		}
		return;
	}

	bool over = false;
	if (AngleRotatedSideways > (float)(M_PI / 2)) over = true;
	if (AngleRotatedSideways < (float)(-M_PI / 2)) over = true;

	if (RockingSidewaysPerFrame != 0.0f) {
		float old = AngleRotatedSideways;
		AngleRotatedSideways += RockingSidewaysPerFrame;
		if (AngleRotatedSideways > (float)(M_PI / 4) && DirectRockerLinkedUnit == NULL && !over && old < (float)(M_PI / 4)) {
			AngleRotatedSideways = (float)(M_PI / 4);
			RockingSidewaysPerFrame = 0.0f;
		} else if (AngleRotatedSideways < (float)(-M_PI / 4) && DirectRockerLinkedUnit == NULL && !over && old > (float)(-M_PI / 4)) {
			AngleRotatedSideways = (float)(-M_PI / 4);
			RockingSidewaysPerFrame = 0.0f;
		}

		if (positive) {
			if (RockingSidewaysPerFrame > 0.0f) {
				if (DirectRockerLinkedUnit != NULL && !over) {
					RockingSidewaysPerFrame -= Rule->FallBackCoefficient * 0.002f;
				} else if (over) {
					RockingSidewaysPerFrame += 0.002f;
				} else {
					RockingSidewaysPerFrame -= 0.002f;
				}
			} else {
				if (DirectRockerLinkedUnit != NULL && !over) {
					RockingSidewaysPerFrame -= Rule->FallBackCoefficient * 0.002f;
				} else if (over) {
					RockingSidewaysPerFrame += 0.002f;
				} else {
					RockingSidewaysPerFrame -= 0.002f * 2.5;
				}
			}
		} else {
			if (RockingSidewaysPerFrame < 0.0f) {
				if (DirectRockerLinkedUnit != NULL && !over) {
					RockingSidewaysPerFrame += Rule->FallBackCoefficient * 0.002f;
				} else if (over) {
					RockingSidewaysPerFrame -= 0.002f;
				} else {
					RockingSidewaysPerFrame += 0.002f;
				}
			} else {
				if (DirectRockerLinkedUnit != NULL && !over) {
					RockingSidewaysPerFrame += Rule->FallBackCoefficient * 0.002f;
				} else if (over) {
					RockingSidewaysPerFrame -= 0.002f;
				} else {
					RockingSidewaysPerFrame += 0.002f * 2.5;
				}
			}
		}
	} else {
		AngleRotatedSideways = 0.0f;
	}

	if ((positive && AngleRotatedSideways < 2e-05) || (negative && AngleRotatedSideways > -2e-05)) {
		RockingSidewaysPerFrame = 0.0f;
		AngleRotatedSideways = 0.0f;
	}

	positive = AngleRotatedForwards > 2e-05;
	negative = AngleRotatedForwards < -2e-05;

	over = false;
	if (AngleRotatedForwards > (float)(M_PI / 2)) over = true;
	if (AngleRotatedForwards < (float)(-M_PI / 2)) over = true;

	if (RockingForwardsPerFrame != 0.0f) {
		float old = AngleRotatedForwards;
		float angle = RockingForwardsPerFrame + AngleRotatedForwards;
		AngleRotatedForwards = angle;
		float limit = (float)(M_PI / 4);
		if (Is_Foot() && ((FootClass *)this)->IsCrushing) {
			limit = (float)(M_PI / 10);
		}
		if (angle > limit && DirectRockerLinkedUnit == NULL && !over && old < limit) {
			AngleRotatedForwards = limit;
			RockingForwardsPerFrame = 0.0f;
		} else if (angle < -limit && DirectRockerLinkedUnit == NULL && !over && old > -limit) {
			AngleRotatedForwards = -limit;
			RockingForwardsPerFrame = 0.0f;
		}

		if (positive) {
			if (RockingForwardsPerFrame > 0.0f) {
				if (DirectRockerLinkedUnit != NULL && !over) {
					RockingForwardsPerFrame -= Rule->FallBackCoefficient * 0.002f;
				} else if (over) {
					RockingForwardsPerFrame += 0.002f;
				} else {
					RockingForwardsPerFrame -= 0.002f * 2.5;
				}
			} else {
				if (DirectRockerLinkedUnit != NULL && !over) {
					RockingForwardsPerFrame -= Rule->FallBackCoefficient * 0.002f;
				} else if (over) {
					RockingForwardsPerFrame += 0.002f;
				} else {
					RockingForwardsPerFrame -= 0.002f * 2.5;
				}
			}
		} else {
			if (RockingForwardsPerFrame < 0.0f) {
				if (DirectRockerLinkedUnit != NULL && !over) {
					RockingForwardsPerFrame += Rule->FallBackCoefficient * 0.002f;
				} else if (over) {
					RockingForwardsPerFrame -= 0.002f;
				} else {
					RockingForwardsPerFrame += 0.002f * 2.5;
				}
			} else {
				if (DirectRockerLinkedUnit != NULL && !over) {
					RockingForwardsPerFrame += Rule->FallBackCoefficient * 0.002f;
				} else if (over) {
					RockingForwardsPerFrame -= 0.002f;
				} else {
					RockingForwardsPerFrame += 0.002f * 2.5;
				}
			}
		}
	} else {
		AngleRotatedForwards = 0.0f;
	}

	if ((positive && AngleRotatedForwards < 2e-05) || (negative && AngleRotatedForwards > -2e-05)) {
		RockingForwardsPerFrame = 0.0f;
		AngleRotatedForwards = 0.0f;
	}

	if (AngleRotatedSideways > (float)M_PI || AngleRotatedSideways < (float)-M_PI || AngleRotatedForwards > (float)M_PI || AngleRotatedForwards < (float)-M_PI) {
		int damage = Techno_Type_Class()->MaxStrength;
		Take_Damage(damage, 0, Rule->C4Warhead, NULL, true, false, NULL);
	}
}

// FUNCTION: GAMEMD 0x0070BCB0
Coord TechnoClass::Predict_Target_Coord(void) const
{
	Coord coord = COORD_NONE;

	if (TarCom != NULL) {
		coord = TarCom->As_Coord();

		if (TarCom != NULL && TarCom->RTTI == RTTI_UNIT) {
			UnitClass * unit = (UnitClass *)TarCom;

			if (unit != NULL && unit->Locomotion->Is_Moving()) {
				int speed = unit->Current_Speed();
				int distance = Distance(TarCom);
				WeaponDataStruct const * wdata = GetTurretWeapon();

				if (wdata != NULL) {
					WeaponTypeClass const * weapon = wdata->Weapon;

					if (weapon != NULL) {
						double range = distance;
						int travel = range / (weapon->Get_Speed(distance) * 0.9) * speed;

						coord = Move_Coord(coord, unit->PrimaryFacing.Current(), travel);
					}
				}
			}
		}
	}

	return coord;
}

// FUNCTION: GAMEMD 0x0070BE50
int TechnoClass::Get_Predator_Offset(void) const
{
	return((Fetch_ID() + (int)PredatorOffset) % 400);
}

// FUNCTION: GAMEMD 0x0070BE80
bool TechnoClass::Should_Self_Heal_Now(void) const
{
	if (!TClass->IsSelfHealing) {
		if (!Has_Ability(ABILITY_SELF_HEAL)) {
			return(false);
		}
	}
	if ((::Frame % (int)(Rule->RepairRate * TICKS_PER_MINUTE)) != 0) {
		return(false);
	}
	int health = Strength;
	if (health == TClass->MaxStrength) {
		return(false);
	}
	if (health != 0) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0070BF50
HRESULT STDMETHODCALLTYPE TechnoClass::Load(IStream * stream)
{
	HRESULT result = BASECLASS::Load(stream);
	if (SUCCEEDED(result)) {
		PlanningToken = NULL;
		Swizzle_Pointer(&House);
		for (int i = 0; i < ARRAY_SIZE(ParticleSystems); i++) {
			Swizzle_Pointer(&ParticleSystems[i]);
		}
		Swizzle_Pointer(&InitialOwner);
		Swizzle_Pointer(&BunkerLinkedItem);
		Swizzle_Pointer(&ArchivedTarget);
		Swizzle_Pointer(&QueueUpToEnter);
		Swizzle_Pointer(&TarCom);
		Swizzle_Pointer(&SuspendedTarCom);
		Swizzle_Pointer(&CaptureManager);
		Swizzle_Pointer(&OldTeam);
		Swizzle_Pointer(&SpawnManager);
		Swizzle_Pointer(&SlaveManager);
		Swizzle_Pointer(&SlaveOwner);
		Swizzle_Pointer(&MindControlledBy);
		Swizzle_Pointer(&MindControlledByHouse);
		Swizzle_Pointer(&OriginallyOwnedByHouse);
		Swizzle_Pointer(&SpawnOwner);
		Swizzle_Pointer(&Disguise);
		Swizzle_Pointer(&DisguisedAsHouse);
		Swizzle_Pointer(&TemporalImUsing);
		Swizzle_Pointer(&TemporalTargetingMe);
		Swizzle_Pointer(&Airstrike);
		Swizzle_Pointer(&DrainTarget);
		Swizzle_Pointer(&DrainingMe);
		Swizzle_Pointer(&Transporter);
		Swizzle_Pointer(&DirectRockerLinkedUnit);
		Swizzle_Pointer(&LocomotorTarget);
		Swizzle_Pointer(&LocomotorSource);
		Swizzle_Pointer(&BeingManipulatedBy);
		Swizzle_Pointer(&ChronoWarpedByHouse);
		Swizzle_Pointer(&Cargo.CargoHold);
		Swizzle_Pointer(&Wave);
		Swizzle_Pointer(&DeployAnim);
		Swizzle_Pointer(&BehindAnim);
		Swizzle_Pointer(&MindControlRingAnim);
		Swizzle_Pointer(&DrainAnim);
		TurretRotateSoundController.Init();
		IsTurretRotateSoundPlaying = 1;
		TurretIsRotating = 0;
		GattlingSoundController.Init();
		IsGattlingSoundPlaying = false;
		unknown_4BC = 0;
		UnusedGattlingSoundController.Init();
		IsUnusedGattlingSoundPlaying = false;
		unknown_4D8 = 0;
		QueuedVoiceSoundController.Init();
		QueuedVoiceIndex = -1;
		PlayingVoiceIndex = -1;
		result = S_OK;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x0070C250
HRESULT STDMETHODCALLTYPE TechnoClass::Save(IStream * stream, BOOL cleardirty)
{
	BASECLASS::Save(stream, cleardirty);
	return(S_OK);
}

// FUNCTION: GAMEMD 0x0070C270
void TechnoClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(Group);
	crc(ArmorBias);
	crc(FirepowerBias);
	crc((int)IdleTimer);
	crc((int)SpiedBy);
	crc((int)Cloak);
	crc((int)CloakDelay);
	crc(PredatorOffset);
	crc(IsSightRevealed);
	crc(LastSightRange);
	crc(PitchAngle);
	crc((int)Arm);
	crc(Ammo);
	crc((int)ReloadTimer);
	crc(PurchasePrice);
	crc(AngleRotatedSideways);
	crc(AngleRotatedForwards);
	crc(RockingSidewaysPerFrame);
	crc(RockingForwardsPerFrame);
	crc(IsSinking);
	crc(IsNeedingRescue);
	crc(IsUseless);
	crc(IsTickedOff);
	crc(IsCloakable);
	crc(IsLeader);
	crc(IsALoaner);
	crc(IsInPlayfield);
	crc(IsTethered);
	crc(IsAlternativeTether);
	if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
		crc(IsOwnedByPlayer);
		crc(IsDiscoveredByPlayer);
		crc(IsDiscoveredByComputer);
	}
	crc(IsALemon);
	crc((int)StunDuration);
	crc((int)UnusedCooldown);
	crc((int)Unused1);
	crc(SightIncrease);
	int count = CurrentTargets.Count();
	crc(count);
	for (int i = 0; i < count; i++) {
		AbstractClass * target = CurrentTargets[i];
		int threat = CurrentTargetThreatValues[i];
		crc(target->Fetch_ID());
		crc(threat);
	}
	count = AttackedTargets.Count();
	crc(count);
	for (int j = 0; j < count; j++) {
		AbstractClass * attacked = AttackedTargets[j];
		crc(attacked->Fetch_ID());
	}
}

// FUNCTION: GAMEMD 0x0070C5A0
bool TechnoClass::Is_Allowed_To_Recloak(void) const
{
	if (IsCloakable) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0070C5B0
bool TechnoClass::IsBeingWarpedOut(void) const
{
	return(BeingWarpedOut);
}

// FUNCTION: GAMEMD 0x0070C5C0
bool TechnoClass::IsWarpingIn(void) const
{
	return(WarpingOut);
}

// FUNCTION: GAMEMD 0x0070C5D0
bool TechnoClass::IsWarpingSomethingOut(void) const
{
	if (TemporalImUsing != NULL && TemporalImUsing->Target != NULL) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0070C5F0
bool TechnoClass::IsNotWarping(void) const
{
	if (!BeingWarpedOut && !WarpingOut) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0070C610
void TechnoClass::Assign_Archive_Target(AbstractClass * target)
{
	ArchivedTarget = target;
}

// FUNCTION: GAMEMD 0x0070C620
bool TechnoClass::Is_On_Elevation(void) const
{
	Cell cell = TacticalMap->Coord_To_Cell(Get_Coord());
	return(cell != Get_Cell());
}

extern int const DAT_007F4928 = 50;

// FUNCTION: GAMEMD 0x0070C690
Coord TechnoClass::Railgun_Beam_Damage(Coord & coord, AbstractClass *abstract, WeaponTypeClass *weapon)
{
	Coord center = abstract->Center_Coord();

	bool target_found = false;

	Cell final_cell = coord.As_Cell();
	Vector3 start(coord.X, coord.Y, coord.Z);
	Vector3 end(center.X, center.Y, center.Z);

	Coord final_impact = coord;

	Vector3 delta = end - start;
	DynamicVectorClass<ObjectClass *> targets;

	for (int i = 0; i < RAILGUN_STEPS; i++) {
		final_impact = Lerp(coord, center, i * (1.0f / (RAILGUN_STEPS - 1)));

		if (final_impact.As_Cell() != final_cell) {
			final_cell = final_impact.As_Cell();
			CellClass *cptr = &Map[final_cell];

			ObjectClass *optr = cptr->Cell_Occupier(cptr->IsUnderBridge && final_impact.Z >= LEVEL_LEPTON_H * (cptr->Height + BRIDGE_CELL_HEIGHT));

			while (optr != NULL) {
				if (optr != this) {
					if (optr == abstract) {
						target_found = true;
					}
					if (optr->Is_Techno()) {
						float distance = 0.0f;
						if (optr->Fetch_RTTI() != RTTI_BUILDING) {
							// Project the object offset onto the direction perpendicular to the beam.
							// Normalize the projection to test the damage radius.
							Coord obj_coord = optr->PositionCoord;
							Vector3 obj(obj_coord.X, obj_coord.Y, obj_coord.Z);
							Vector3 off = obj - start;
							Vector3 cross;
							Vector3::Cross_Product(off, delta, &cross);
							Vector3 perp;
							Vector3::Cross_Product(cross, delta, &perp);
							distance = fabs((perp * off) / Vector3_Length(perp));
						}

						if (distance < Rule->RailgunDamageRadius || optr == abstract) {
							if (targets.Count() == 0 || targets.ID(optr) == -1) {
								targets.Add(optr);
							}
						}
					}
				}
				optr = optr->Next;
			}

			// We hit a cell higher than the impact point, halt gathering targets.
			if (Map.Get_Height_GL(final_impact) > final_impact.Z) {
				// If the impact was a cell and contains a collapseable cliff, try to collapse it.
				if (Map[final_impact].Is_Tile_Destroyable_Cliff()) {
					if (Percent_Chance(Rule->CollapseChance)) {
						Map.Collapse_Cliff(&Map[final_impact]);
					}
				}
				return(final_impact);
			}
		}
	}

	CellClass *cptr = (CellClass *)abstract;

	if (!target_found) {
		ObjectClass *obj = As_Object(abstract);

		if (obj != NULL) {
			if (targets.Count() == 0 || targets.ID(obj) == -1) {
				targets.Add(obj);
			}
		}
	}

	for (int j = 0; j < targets.Count(); j++) {
		int damage = weapon->AmbientDamage;
		targets[j]->Take_Damage(damage, 0, weapon->WarheadPtr, this);
	}

	// If the impact was a cell and contains a collapseable cliff, try to collapse it.
	if (cptr->Fetch_RTTI() == RTTI_CELL && cptr->Is_Tile_Destroyable_Cliff()) {
		if (Percent_Chance(Rule->CollapseChance)) {
			Map.Collapse_Cliff(cptr);
		}
	}

	return(center);
}

// FUNCTION: GAMEMD 0x0070CC90
void TechnoClass::Radar_Track(void)
{
	Map.Radar_Track(this, RadarPos);
	IsRadarTracked = true;
}

// FUNCTION: GAMEMD 0x0070CCC0
void TechnoClass::Radar_Untrack(void)
{
	Map.Radar_Untrack(this, RadarPos);
	IsRadarTracked = false;
}

// FUNCTION: GAMEMD 0x0070CCF0
void TechnoClass::Plot_On_Radar(void) const
{
	Map.Radar_Pixel(RadarPos);
}

// FUNCTION: GAMEMD 0x0070CD10
double TechnoClass::Target_Threat(TechnoClass * target, Coord const & firing_coord) const
{
	double target_effectiveness_coefficient;
	double target_special_threat_coefficient;
	double my_effectiveness_coefficient;
	double target_strength_coefficient;
	double target_distance_coefficient;

	TechnoTypeClass const * ttype = Techno_Type_Class();

	if (target->Class_Of() == NULL) {
		return(0);
	}

	if (House->IsThreatRatingNodeActive) {
		my_effectiveness_coefficient = ttype->MyEffectivenessCoefficient;
		target_effectiveness_coefficient = ttype->TargetEffectivenessCoefficient;
		target_special_threat_coefficient = ttype->TargetSpecialThreatCoefficient;
		target_strength_coefficient = ttype->TargetStrengthCoefficient;
		target_distance_coefficient = ttype->TargetDistanceCoefficient;
	} else {
		my_effectiveness_coefficient = Rule->DumbMyEffectivenessCoefficient;
		target_effectiveness_coefficient = Rule->DumbTargetEffectivenessCoefficient;
		target_special_threat_coefficient = Rule->DumbTargetSpecialThreatCoefficient;
		target_strength_coefficient = Rule->DumbTargetStrengthCoefficient;
		target_distance_coefficient = Rule->DumbTargetDistanceCoefficient;
	}

	int my_weapon_index = What_Weapon_Should_I_Use(target);
	WeaponTypeClass const * my_weapon = Get_Class_Weapon_Data(my_weapon_index)->Weapon;
	double threat = 0.0;
	RTTIType target_rtti = target->RTTI;

	if (target_rtti == RTTI_BUILDING || target_rtti == RTTI_INFANTRY || target_rtti == RTTI_UNIT || target_rtti == RTTI_AIRCRAFT) {
		if (target != NULL) {
			int target_weapon_index = target->What_Weapon_Should_I_Use((AbstractClass *)this);
			WeaponTypeClass const * target_weapon = target->Get_Class_Weapon_Data(target_weapon_index)->Weapon;
			WarheadTypeClass const * target_warhead = target_weapon != NULL ? target_weapon->WarheadPtr : NULL;
			if (target_warhead != NULL) {
				if (target->TarCom == (AbstractClass *)this) {
					threat = -target_effectiveness_coefficient * target_warhead->Modifier[ttype->Armor];
				} else {
					threat = target_effectiveness_coefficient * target_warhead->Modifier[ttype->Armor];
				}
			}

			threat += target_special_threat_coefficient * target->Techno_Type_Class()->SpecialThreatValue;

			if (House->Enemy != HOUSE_NONE && House->Enemy == target->House->HeapID) {
				threat += Rule->EnemyHouseThreatBonus;
			}
		}
	}

	if (my_weapon && my_weapon->WarheadPtr) {
		threat += my_effectiveness_coefficient * my_weapon->WarheadPtr->Modifier[target->Class_Of()->Armor];
	}

	threat += target->HealthRatio * target_strength_coefficient;

	int range = my_weapon != NULL ? my_weapon->Range : Techno_Type_Class()->ThreatRange;
	range /= CELL_LEPTON;

	int dist;
	if (firing_coord != COORD_NONE) {
		dist = firing_coord.Distance_To(target->Center_Coord());
	} else {
		dist = Center_Coord().Distance_To(target->Center_Coord()) / CELL_LEPTON;
	}

	threat += MAX(0, dist - range) * target_distance_coefficient;

	return(threat + 100000.0);
}

// FUNCTION: GAMEMD 0x0070D0D0
bool TechnoClass::Has_Ability(AbilityType ability) const
{
	if (Veterancy.Is_Veteran() || Veterancy.Is_Elite()) {
		TechnoTypeClass const * ttype = Techno_Type_Class();
		if (Veterancy.Is_Veteran() && ttype->VeteranAbilities[ability]) {
			return(true);
		}
		if (Veterancy.Is_Elite() && (ttype->VeteranAbilities[ability] || ttype->EliteAbilities[ability])) {
			return(true);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0070D150
void TechnoClass::Reset_Action_Line_Timer(void)
{
	ActionLineTimer = 25;
}

// FUNCTION: GAMEMD 0x0070D180
void TechnoClass::Set_Action_Lines(bool on)
{
	ActionLines = on;
}

// FUNCTION: GAMEMD 0x0070D190
int TechnoClass::Apparent_Brightness(int brightness) const
{
	if ((FlashCount & 2) == 2) {
		return(brightness > 1500 ? 500 : 2000);
	}
	return(brightness);
}

extern int const SubterraneanHeight = -20;

// FUNCTION: GAMEMD 0x0070D1D0
bool TechnoClass::Is_Radar_Visible(DetectedType & detected) const
{
	TechnoTypeClass const * ttype = Techno_Type_Class();
	if (ttype->IsInvisible || IsSinking || !IsActive || IsInLimbo) {
		return(false);
	}

	if (House->Is_Player_Control()) {
		return(IsDiscoveredByPlayer ? true : false);
	}

	if (!Map.In_Local_Radar(Cell(Center_Coord()), true)) {
		return(false);
	}

	int height = HeightAGL;
	bool ability_radar_invisible = Has_Ability(ABILITY_RADAR_INVISIBLE);
	bool is_shrouded = Map.Is_Shrouded(Get_Coord()) && MainWindow;
	bool is_fogged = Scen->Special.IsFogOfWar && Map.Is_Fogged(Get_Coord());

	if (!is_fogged && Cloak != CLOAKED && height >= -20 && !ability_radar_invisible && !is_shrouded) {
		return(true);
	}

	if (!Is_Sensed_By_Player()) {
		return(false);
	}

	if (!PlayerPtr->Is_Ally(House) && !ability_radar_invisible && !is_fogged && !is_shrouded) {
		detected = (height < -20) ? DETECTED_SUBTERRANEAN : DETECTED_CLOAKED;
	}
	return(true);
}

// FUNCTION: GAMEMD 0x0070D420
bool TechnoClass::Is_Sensed_By_Player(void) const
{
	if (PlayerPtr != NULL) {
		CellClass * cptr = &Map[Center_Coord()];
		return(cptr->Is_Sensed(PlayerPtr->HeapID));
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0070D460
bool TechnoClass::Is_Sensed_By_House(HouseClass const * house) const
{
	if (house != NULL) {
		CellClass * cptr = &Map[Center_Coord()];
		return(cptr->Is_Sensed(house->HeapID));
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0070D4A0
void AbstractClass::Remove_Target(void)
{
	TechnoClass * self = As_Techno(this);
	for (int i = Technos.Count() - 1; i >= 0; i--) {
		TechnoClass * techno = Technos[i];
		bool allowed = true;
		if (self != NULL && techno->Airstrike != NULL && techno->Airstrike->Target == this && self->Strength > 0 && self->IsActive) {
			allowed = false;
		}
		if (techno->TarCom == this && allowed) {
			techno->Restore_Mission();
			if (techno->Fetch_RTTI() == RTTI_AIRCRAFT && techno->CurrentMission == MISSION_PATROL) {
				techno->Status = 0;
				((AircraftClass *)techno)->IsLockedStraight = false;
			}
			if (techno->TarCom == this) {
				techno->Assign_Target(NULL);
			}
		}
	}
	for (int j = Teams.Count() - 1; j >= 0; j--) {
		TeamClass * team = Teams[j];
		if (team->MissionTarget == this) {
			team->MissionTarget = NULL;
		}
		if (team->Target == this) {
			team->Target = NULL;
		}
	}
}

// FUNCTION: GAMEMD 0x0070D590
bool TechnoClass::Should_Use_High_Arc(int which) const
{
	WeaponTypeClass const * weapon = Get_Class_Weapon_Data(which)->Weapon;
	if (weapon == NULL) {
		return(true);
	}

	bool result = weapon->IsLobber;

	if (!result) {
		if (TarCom != NULL) {
			int dz = TarCom->Center_Coord().Z - Get_Coord().Z;
			if (dz > 0) {
				if (Point2D(Get_Coord()).Distance_To(Point2D(TarCom->Center_Coord())) < dz) {
					result = true;
				}
			}
		}
	}

	return(result);
}

// FUNCTION: GAMEMD 0x0070D670
void TechnoClass::Reduce_Ammunition(void)
{
	if (Ammo > 0) {
		Ammo--;
	}
}

extern BulletClass * __fastcall Create_Bullet(BulletTypeClass const * type, AbstractClass * target, TechnoClass * payback, int strength, WarheadTypeClass const * warhead, int max_speed, bool bright);

// FUNCTION: GAMEMD 0x0070D690
int TechnoClass::FireDeathWeapon(int additional_damage)
{
	WeaponTypeClass const * weapon;
	TechnoTypeClass const * type;
	int damage;
	if (Techno_Type_Class()->DeathWeapon) {
		weapon = Techno_Type_Class()->DeathWeapon;
		type = Techno_Type_Class();
		damage = (int)(weapon->Attack * type->DeathWeaponDamageModifier);
	} else {
		WeaponDataStruct const * data = GetTurretWeapon();
		if (data && data->Weapon) {
			weapon = GetTurretWeapon()->Weapon;
			type = Techno_Type_Class();
			damage = (int)(weapon->Attack * type->DeathWeaponDamageModifier);
		} else {
			weapon = Rule->DeathWeapon;
			damage = (int)(Techno_Type_Class()->MaxStrength * 0.5);
		}
	}
	if (weapon == NULL) {
		return(0);
	}
	damage += additional_damage;
	BulletClass * bullet = Create_Bullet(weapon->Bullet, this, this, damage, weapon->WarheadPtr, 0, weapon->IsBright);
	if (bullet != NULL) {
		bullet->Set_Weapon_Type((WeaponTypeClass *)weapon);
		bullet->Limbo();
		bullet->Detonate(Center_Coord());
		bullet->Release();
	}
	return(damage);
}

// FUNCTION: GAMEMD 0x0070D7A0
void TechnoClass::Remove_Damage_Particle(void)
{
	if (HealthRatio > Rule->ConditionYellow || HeightAGL < -10) {
		if (ParticleSystems[ATTACHED_PARTICLE_DAMAGE]) {
			ParticleSystems[ATTACHED_PARTICLE_DAMAGE]->Delete_Me();
		}
	}
}

// FUNCTION: GAMEMD 0x0070D7E0
bool TechnoClass::Enter_Object_Nearby(void)
{
	TechnoClass * techno = QueueUpToEnter;
	if (techno != NULL) {
		if (techno->IsActive) {
			if (As_Techno(QueueUpToEnter) != NULL) {
				if (Transmit_Message(RADIO_HELLO, techno) == RADIO_ROGER) {
					if (Transmit_Message(RADIO_CAN_LOAD, techno) == RADIO_ROGER) {
						QueueMission(MISSION_ENTER, true);
						Assign_Destination(techno, true);
						QueueUpToEnter = NULL;
						return(true);
					}
					QueueMission(MISSION_NONE, false);
					Assign_Destination(NULL, true);
					QueueUpToEnter = NULL;
					Transmit_Message(RADIO_OVER_OUT, techno);
					return(true);
				}
				if (techno->Fetch_RTTI() == RTTI_BUILDING && Fetch_RTTI() == RTTI_AIRCRAFT) {
					BuildingTypeClass const * type = ((BuildingClass *)techno)->Class;
					if (type->IsCanUnitReload && !type->IsCanUnitRepair) {
						Transmit_Message(RADIO_DOCKING, techno);
						return(false);
					}
				}
			}
		} else {
			QueueUpToEnter = NULL;
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0070D8F0
bool TechnoClass::Move_To_Object_Nearby(void)
{
	TechnoClass * techno = QueueUpToEnter;
	if (techno != NULL) {
		if ((techno->AbstractFlags & ABSTRACT_TECHNO) && techno->IsActive) {
			Cell cell = Nearby_Location(techno);
			if (cell != CELL_NONE) {
				Assign_Destination(&Map[cell], true);
				QueueMission(MISSION_MOVE, false);
				return(true);
			}
			return(false);
		}
		QueueUpToEnter = NULL;
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0070D980
void TechnoClass::Scatter_Incoming_Infantry(void)
{
}

// FUNCTION: GAMEMD 0x0070D990
void TechnoClass::Update_Radar_Position(bool force_update)
{
	if (!IsDiscoveredByPlayer && Session.Type == GAME_NORMAL) {
		IsDiscoveredByPlayer = !Map.Is_Shrouded(Center_Coord());
	}

	Point2D point;
	if (Fetch_RTTI() == RTTI_BUILDING && !force_update) {
		point = RadarPos;
	} else {
		point = Map.Coord_To_Radar_Pixel(PositionCoord, false);
	}

	DetectedType detected = DETECTED_NONE;
	bool visible = Is_Radar_Visible(detected);
	Rect radar_rect = Map.RadarSurface->Get_Rect();

	if (detected != DETECTED_NONE && visible) {
		if (!Is_Foot() || ((FootClass *)this)->CurrentTube < TUBE_FIRST) {
			RadarEventClass::Create(RADAREVENT_ENEMY_SENSED, Get_Coord().As_Cell());
		}
	}

	if (!radar_rect.Is_Point_Within(point)) {
		if (visible) {
			visible = Map.In_Local_Radar(Get_Target_Cell_Ptr());
			if (visible) {
				point = Map.Coord_To_Radar_Pixel(PositionCoord, true);
			}
		}
	}

	if (IsInLimbo && visible) {
		visible = false;
	}

	if (IsRadarTracked) {
		if (point != RadarPos || !visible) {
			Radar_Untrack();
		}
	}

	RadarPos = point;

	if (!IsRadarTracked && visible) {
		Radar_Track();
	}

	if (House == PlayerPtr && RadarFlashTimer > 0) {
		if (((int)RadarFlashTimer) % Rule->FlashFrameTime == 0) {
			Plot_On_Radar();
		}
	}
}

// FUNCTION: GAMEMD 0x0070DC50
bool TechnoClass::Has_Turret_Tooltips(void) const
{
	return(Techno_Type_Class()->HasTurretTooltips);
}

// FUNCTION: GAMEMD 0x0070DC60
bool TechnoClass::Has_Turret_Weapons(void) const
{
	return(Techno_Type_Class()->HasMultipleTurrets());
}

// FUNCTION: GAMEMD 0x0070DC70
void TechnoClass::Set_Current_Weapon(int which)
{
	if (!Techno_Type_Class()->IsChargeTurret) {
		if (which >= 0 && which < TechnoTypeClass::MAX_WEAPONS) {
			CurrentTurretNumber = Techno_Type_Class()->Get_Turret_Weapon(which);
			CurrentWeaponNumber = which;
		} else {
			CurrentTurretNumber = Techno_Type_Class()->Get_Turret_Weapon(0);
			CurrentWeaponNumber = 0;
		}
	}
}

// FUNCTION: GAMEMD 0x0070DCE0
bool TechnoClass::Has_Current_Turret(void) const
{
	return(CurrentTurretNumber != -1);
}

// FUNCTION: GAMEMD 0x0070DCF0
int TechnoClass::Get_Current_Turret_Number(void) const
{
	return(CurrentTurretNumber);
}

// FUNCTION: GAMEMD 0x0070DD00
int TechnoClass::Turret_Changed(void)
{
	int changed = CurrentTurretNumber != LastTurretNumber;
	LastTurretNumber = CurrentTurretNumber;
	return(changed);
}

// FUNCTION: GAMEMD 0x0070DD20
int TechnoClass::Get_Current_Weapon_Number(void) const
{
	if (Has_Turret_Weapons()) {
		return(CurrentWeaponNumber);
	}
	return(0);
}

// FUNCTION: GAMEMD 0x0070DD50
bool TechnoClass::IsAreaFire(void) const
{
	WeaponDataStruct const * weapon = GetDeployWeapon();
	if (weapon != NULL && weapon->Weapon != NULL) {
		return(weapon->Weapon->AreaFire);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0070DD70
int TechnoClass::IsNotSprayAttack(void) const
{
	return(!Techno_Type_Class()->SprayAttack);
}

// FUNCTION: GAMEMD 0x0070DD90
int TechnoClass::GetSecondaryWeaponIndex(void) const
{
	return(1);
}

// FUNCTION: GAMEMD 0x0070DDA0
int TechnoClass::IsNotSprayAttack2(void) const
{
	return(!Techno_Type_Class()->SprayAttack);
}

// FUNCTION: GAMEMD 0x0070DDC0
int TechnoClass::Get_Gattling_Stage(void) const
{
	return(CurrentGattlingStage);
}

// FUNCTION: GAMEMD 0x0070DDD0
void TechnoClass::SetCurrentWeaponStage(int stage)
{
	if (stage >= 0) {
		CurrentGattlingStage = stage;
	}
}

// FUNCTION: GAMEMD 0x0070DDF0
int TechnoClass::Get_Gattling_Value(void)
{
	return(GattlingValue);
}

// FUNCTION: GAMEMD 0x0070DE00
void TechnoClass::Set_Gattling_Value(int value)
{
	if (value >= 0) {
		GattlingValue = value;
	}
}

// FUNCTION: GAMEMD 0x0070DE20
void TechnoClass::Raise_Gattling_Value(int amount)
{
	GattlingValue += amount;
}

// FUNCTION: GAMEMD 0x0070DE40
void TechnoClass::Lower_Gattling_Value(int amount)
{
	GattlingValue -= amount;
	if (GattlingValue < 0 || amount == 0) {
		GattlingValue = 0;
	}
}

// FUNCTION: GAMEMD 0x0070DE70
void TechnoClass::GattlingRateUp(int rate)
{
	TechnoTypeClass const * type = Techno_Type_Class();
	int stages = type->WeaponStages;
	int threshold;
	if (Veterancy.Is_Elite()) {
		threshold = Techno_Type_Class()->EliteStage[stages - 1];
	} else {
		threshold = Techno_Type_Class()->WeaponStage[stages - 1];
	}
	int value = Get_Gattling_Value();
	if (value < threshold) {
		Raise_Gattling_Value(Techno_Type_Class()->RateUp * rate);
	}
	int stage = Get_Gattling_Stage();
	WeaponTypeClass * weapon = Get_Class_Weapon_Data(stage * 2)->Weapon;
	UnusedGattlingSoundController.Stop();
	IsUnusedGattlingSoundPlaying = false;
	if (stage >= 0 && stage < stages - 1) {
		int next;
		if (Veterancy.Is_Elite()) {
			next = Techno_Type_Class()->EliteStage[stage];
		} else {
			next = Techno_Type_Class()->WeaponStage[stage];
		}
		if (value >= next) {
			stage++;
			SetCurrentWeaponStage(stage);
			weapon = Get_Class_Weapon_Data(stage * 2)->Weapon;
			GattlingSoundController.Stop();
			IsGattlingSoundPlaying = false;
		}
	}
	if (!IsGattlingSoundPlaying && weapon->Sound.Count() > 0) {
		GattlingSoundController.Stop();
		Coord coord = Position;
		VocClass::PlayAt(weapon->Sound.Pick(NonCriticalRandomNumber()), coord, &GattlingSoundController);
		IsGattlingSoundPlaying = true;
	}
}

// FUNCTION: GAMEMD 0x0070E000
void TechnoClass::GattlingRateDown(int rate)
{
	GattlingSoundController.EndLooping();
	IsGattlingSoundPlaying = false;
	Lower_Gattling_Value(Techno_Type_Class()->RateDown * rate);
	int value = GattlingValue;
	int stage = CurrentGattlingStage;
	if (value == 0 && stage == 0) {
		if (IsUnusedGattlingSoundPlaying || IsGattlingSoundPlaying) {
			GattlingSoundController.Stop();
			UnusedGattlingSoundController.Stop();
			IsUnusedGattlingSoundPlaying = false;
			IsGattlingSoundPlaying = false;
		}
		return;
	}
	Get_Class_Weapon_Data(stage * 2);
	if (stage > 0) {
		int threshold;
		if (Veterancy.Is_Elite()) {
			threshold = Techno_Type_Class()->EliteStage[stage - 1];
		} else {
			threshold = Techno_Type_Class()->WeaponStage[stage - 1];
		}
		if (value < threshold) {
			stage--;
			if (stage >= 0) {
				CurrentGattlingStage = stage;
			}
			Get_Class_Weapon_Data(stage * 2);
			UnusedGattlingSoundController.Stop();
			IsUnusedGattlingSoundPlaying = false;
		}
	}
}

// FUNCTION: GAMEMD 0x0070E120
WeaponDataStruct const * TechnoClass::GetDeployWeapon(void) const
{
	return(Get_Class_Weapon_Data(IsNotSprayAttack()));
}

// FUNCTION: GAMEMD 0x0070E140
WeaponDataStruct const * TechnoClass::Get_Class_Weapon_Data(int which) const
{
	if (which == -1) return(NULL);

	if (Veterancy.Is_Elite()) {
		WeaponDataStruct const * weapon = ((TechnoTypeClass *)Techno_Type_Class())->GetEliteWeapon(which);
		if (weapon != NULL && weapon->Weapon != NULL) return(weapon);
	}
	return(((TechnoTypeClass *)Techno_Type_Class())->Get_Weapon(which));
}

// FUNCTION: GAMEMD 0x0070E1A0
WeaponDataStruct const * TechnoClass::GetTurretWeapon(void) const
{
	return(Get_Class_Weapon_Data(Has_Turret_Weapons() ? CurrentWeaponNumber : 0));
}

// FUNCTION: GAMEMD 0x0070E1E0
int TechnoClass::Is_Valid_Weapon_Index(int which) const
{
	bool low = which < 2;
	bool valid = Has_Turret_Weapons() && which < Techno_Type_Class()->WeaponCount;
	if (which >= -1 && (low || valid)) {
		return(1);
	}
	return(0);
}

// FUNCTION: GAMEMD 0x0070E240
bool TechnoClass::Is_Weapon_Valid(WeaponDataStruct const * weapon) const
{
	return(weapon != NULL && weapon->Weapon != NULL);
}

// FUNCTION: GAMEMD 0x0070E260
bool TechnoClass::Has_Turret_Weapon(void) const
{
	WeaponDataStruct const * weapon = GetTurretWeapon();
	return(weapon != NULL && weapon->Weapon != NULL);
}

#pragma warning(push)
#pragma warning(disable : 4716)
// FUNCTION: GAMEMD 0x0070E280
unsigned TechnoClass::DisguiseAs(AbstractClass * target)
{
	if (target != NULL) {
		Disguised = true;
		DisguiseCreationFrame = ::Frame;
	}
	Plot_On_Radar();
}
#pragma warning(pop)

#pragma warning(push)
#pragma warning(disable : 4716)
// FUNCTION: GAMEMD 0x0070E2B0
int TechnoClass::IronCurtain(int duration, HouseClass * source, bool force_shield)
{
	IronCurtainTimer = duration;
	IronTintStage = 0;
	if (force_shield) {
		ForceShielded = 1;
	} else {
		ForceShielded = 0;
	}
}
#pragma warning(pop)

// FUNCTION: GAMEMD 0x0070E300
void TechnoClass::StartAirstrikeTimer(int duration)
{
	AirstrikeTimer = duration;
	AirstrikeTintStage = 0;
}

// FUNCTION: GAMEMD 0x0070E340
void TechnoClass::StopAirstrikeTimer(void)
{
	AirstrikeTimer = 0;
}

// FUNCTION: GAMEMD 0x0070E360
int TechnoClass::GetEffectTintIntensity(int brightness) const
{
	return(GetAirstrikeTintIntensity(GetInvulnerabilityTintIntensity(brightness)));
}

// FUNCTION: GAMEMD 0x0070E380
int TechnoClass::GetInvulnerabilityTintIntensity(int brightness) const
{
	int t = IronTintTimer.Value();
	int level;

	switch (IronTintStage) {
	case 1:
		level = ((12 - t) << 8) / 6;
		break;
	case 2:
	case 8:
		level = 512;
		break;
	case 3:
		level = (t + 1020 + 460 * t) / 20;
		break;
	case 4:
		level = (1024 - t * 77) / 8;
		break;
	case 5:
		level = (t * 77 + 816) / 16;
		break;
	case 6:
		level = 51;
		break;
	case 7:
		level = (3072 - t * 461) / 6;
		break;
	case 9:
		level = ((t + 20) << 8) / 20;
		break;
	default:
		return brightness;
	}
	level = (level * brightness) >> 8;
	if (level > 2000) level = 2000;
	return level;
}

// FUNCTION: GAMEMD 0x0070E4B0
int TechnoClass::GetAirstrikeTintIntensity(int brightness) const
{
	int level;
	int t = AirstrikeTintTimer;

	switch (AirstrikeTintStage) {
	case 1:
		level = ((12 - t) << 8) / 6;
		break;
	case 2:
		level = 512;
		break;
	case 3:
		level = ((t + 20) << 8) / 20;
		break;
	case 7:
		level = ((12 - t) << 8) / 6;
		break;
	case 8:
		level = 512;
		break;
	case 4:
		level = ((128 - t) << 8) / 64;
		break;
	case 5:
		level = ((t + 64) << 8) / 64;
		break;
	case 6:
		level = 256;
		break;
	case 9:
		level = ((t + 20) << 8) / 20;
		break;
	default:
		return brightness;
	}
	level = (level * brightness) >> 8;
	if (level > 2000) level = 2000;
	return level;
}

// FUNCTION: GAMEMD 0x0070E5A0
void TechnoClass::Update_Iron_Tint(void)
{
	if (IsIronCurtained()) {
	switch (IronTintStage) {
	case 0:
		IronTintStage = 1;
		IronTintTimer = 6;
		break;
	case 1:
		if (IronTintTimer.Value() == 0) {
			IronTintStage = 2;
			IronTintTimer = 4;
		}
		break;
	case 2:
		if (IronTintTimer.Value() == 0) {
			IronTintStage = 3;
			IronTintTimer = Scen->RandomNumber(-5, 5) + 20;
		}
		break;
	case 3:
		if (IronTintTimer.Value() == 0) {
			IronTintStage = 4;
			IronTintTimer = 8;
		}
		break;
	case 4:
		if (IronTintTimer.Value() == 0) {
			IronTintStage = 5;
			IronTintTimer = 16;
		}
		break;
	case 5:
		if (IronTintTimer.Value() == 0) {
			if (IronCurtainTimer() < 54) {
				IronTintStage = 6;
			} else {
				IronTintStage = 4;
				IronTintTimer = 8;
			}
		}
		break;
	case 6:
		if (IronCurtainTimer() <= 30) {
			IronTintStage = 7;
			IronTintTimer = 6;
		}
		break;
	case 7:
		if (IronTintTimer.Value() == 0) {
			IronTintStage = 8;
			IronTintTimer = 4;
		}
		break;
	case 8:
		if (IronTintTimer.Value() == 0) {
			IronTintStage = 9;
			IronTintTimer = 20;
		}
		break;
	case 9:
		if (IronTintTimer.Value() == 0) {
			IronTintStage = 10;
		}
		break;
	default:
		IronTintStage = 10;
		break;
	}
	} else {
		IronTintStage = 0;
	}
}

// FUNCTION: GAMEMD 0x0070E920
void TechnoClass::Update_Airstrike_Tint(void)
{
	if (this != NULL && RTTI == RTTI_BUILDING && Airstrike != NULL && Airstrike->Target == ((RTTI == RTTI_BUILDING) ? this : NULL)) {
	switch (AirstrikeTintStage) {
	case 0:
		AirstrikeTintStage = 1;
		AirstrikeTintTimer = 6;
		break;
	case 1:
		if (AirstrikeTintTimer.Value() == 0) {
			AirstrikeTintStage = 2;
			AirstrikeTintTimer = 4;
		}
		break;
	case 2:
		if (AirstrikeTintTimer.Value() == 0) {
			AirstrikeTintStage = 3;
			AirstrikeTintTimer = Scen->RandomNumber(-5, 5) + 20;
		}
		break;
	case 3:
		if (AirstrikeTintTimer.Value() == 0) {
			AirstrikeTintStage = 4;
			AirstrikeTintTimer = 64;
		}
		break;
	case 4:
		if (AirstrikeTintTimer.Value() == 0) {
			AirstrikeTintStage = 5;
			AirstrikeTintTimer = 64;
		}
		break;
	case 5:
		if (AirstrikeTintTimer.Value() == 0) {
			if (AirstrikeTimer() < 158) {
				AirstrikeTintStage = 6;
			} else {
				AirstrikeTintStage = 4;
				AirstrikeTintTimer = 64;
			}
		}
		break;
	case 6:
		if (AirstrikeTimer() <= 30) {
			AirstrikeTintStage = 7;
			AirstrikeTintTimer = 6;
		}
		break;
	case 7:
		if (AirstrikeTintTimer.Value() == 0) {
			AirstrikeTintStage = 8;
			AirstrikeTintTimer = 4;
		}
		break;
	case 8:
		if (AirstrikeTintTimer.Value() == 0) {
			AirstrikeTintStage = 9;
			AirstrikeTintTimer = 20;
		}
		break;
	case 9:
		if (AirstrikeTintTimer.Value() == 0) {
			AirstrikeTintStage = 10;
		}
		break;
	default:
		AirstrikeTintStage = 10;
		break;
	}
	} else {
		AirstrikeTintStage = 0;
	}
}

// FUNCTION: GAMEMD 0x0070ECE0
void RecoilData::Fire(void)
{
	int travel = Turret.Travel;
	if (travel != 0) {
		State = RECOIL_COMPRESSING;
		TravelFramesLeft = Turret.CompressFrames;
		if (TravelFramesLeft < 1) {
			TravelFramesLeft = 1;
		}
		TravelPerFrame = (float)travel / TravelFramesLeft;
	}
}

// FUNCTION: GAMEMD 0x0070ED10
void RecoilData::Update(void)
{
	if (State != RECOIL_INACTIVE) {
		TravelSoFar += TravelPerFrame;
		TravelFramesLeft--;
		if (TravelFramesLeft <= 0) {
			switch (State) {
			case RECOIL_COMPRESSING:
				State = RECOIL_HOLDING;
				TravelFramesLeft = Turret.HoldFrames;
				TravelPerFrame = 0;
				if (TravelFramesLeft > 1) {
					break;
				}
			case RECOIL_HOLDING:
				State = RECOIL_RECOVERING;
				TravelFramesLeft = Turret.RecoverFrames;
				if (TravelFramesLeft < 1) {
					TravelFramesLeft = 1;
				}
				TravelPerFrame = -((float)Turret.Travel / TravelFramesLeft);
				break;
			case RECOIL_RECOVERING:
				State = RECOIL_INACTIVE;
				TravelSoFar = 0;
				break;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0070ED80
unsigned TechnoClass::GetDisguiseFlags(unsigned flags) const
{
	unsigned result = flags;
	if (DisguiseBlinkTimer.Value() == 0 || House->Is_Player_Control()) {
		int phase = (Frame - (int)DisguiseCreationFrame + 64) % 256;
		if (phase >= 64) {
			if (phase < 68) {
				result |= SHAPE_TRANSLUCENT25;
			} else if (phase < 76) {
				result |= SHAPE_TRANSLUCENT50;
			} else if (phase < 80) {
				result |= SHAPE_TRANSLUCENT25;
			} else if (phase >= 112) {
				if (phase < 116) {
					result |= SHAPE_TRANSLUCENT25;
				} else if (phase < 124) {
					result |= SHAPE_TRANSLUCENT50;
				} else if (phase < 128) {
					result |= SHAPE_TRANSLUCENT25;
				}
			}
		}
	}
	return(result);
}

// FUNCTION: GAMEMD 0x0070EE30
bool TechnoClass::IsClearlyVisibleTo(HouseClass * house) const
{
	if (DisguiseBlinkTimer.Value() != 0 && !House->Is_Player_Control()) {
		return(true);
	}
	if (House->Is_Player_Control() && IsDisguised()) {
		int phase = (Frame - (int)DisguiseCreationFrame + 64) % 256;
		if (phase >= 72 && phase <= 119) {
			return(false);
		}
	} else {
		CellClass * cell = Get_Cell_Ptr();
		if (IsDisguised() && cell != NULL && !cell->Is_Disguise_Sensed(house->HeapID)) {
			return(false);
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x0070EF00
bool TechnoClass::CanDisguiseAs(AbstractClass * target) const
{
	WeaponTypeClass * weapon = Get_Class_Weapon_Data(What_Weapon_Should_I_Use(target))->Weapon;
	if (weapon != NULL) {
		if (target->RTTI == RTTI_TERRAIN) {
			if (Rule->IsTreeTarget || weapon->TerrainFire) {
				return(true);
			}
		} else if (weapon->TerrainFire) {
			if (target->RTTI == RTTI_CELL) {
				int overlay = ((CellClass *)target)->Overlay;
				if (overlay != OVERLAY_NONE && OverlayTypes[overlay]->IsARock) {
					return(true);
				}
			}
			if (target != NULL && (target->AbstractFlags & ABSTRACT_OBJECT)) {
				ObjectClass * object = (ObjectClass *)target;
				if (object->IsDisguised() && object->GetDisguiseHouse(true) == NULL) {
					return(true);
				}
			}
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0070EFD0
bool TechnoClass::IsUnderEMP(void) const
{
	return((int)StunDuration > 0);
}

// FUNCTION: GAMEMD 0x0070EFE0
int TechnoClass::Get_Max_Speed(void) const
{
	TechnoTypeClass const * type = Techno_Type_Class();
	if (type != NULL) {
		return(type->MaxSpeed);
	}
	return(0);
}

// FUNCTION: GAMEMD 0x0070F000
int TechnoClass::RespondMegaEventMission(void * event)
{
	return(((EventClass *)event)->Data.MegaMission.Mission);
}

// FUNCTION: GAMEMD 0x0070F010
void TechnoClass::ClearMegaMissionData(void)
{
}

// FUNCTION: GAMEMD 0x0070F020
bool TechnoClass::HaveMegaMission(void) const
{
	return(false);
}

// FUNCTION: GAMEMD 0x0070F030
bool TechnoClass::HaveAttackMoveTarget(void) const
{
	return(false);
}

// FUNCTION: GAMEMD 0x0070F040
int TechnoClass::GetMegaMission(void) const
{
	return(MISSION_NONE);
}

// FUNCTION: GAMEMD 0x0070F050
Coord TechnoClass::GetAttackMoveCoords(void)
{
	return(Coord(-1, -1, -1));
}

// FUNCTION: GAMEMD 0x0070F070
bool TechnoClass::CanUseWaypoint(void) const
{
	return(Techno_Type_Class()->CanUseWaypoint());
}

// FUNCTION: GAMEMD 0x0070F090
bool TechnoClass::CanAttackOnTheMove(void) const
{
	return(Techno_Type_Class()->CanAttackMove());
}

// FUNCTION: GAMEMD 0x0070F0B0
int __fastcall Attack_Move_Action(int action, Cell const & cell, ObjectClass * object)
{
	bool held = Is_Attack_Move_Armed();
	if (action == ACTION_MOVE) {
		if (held) {
			return(ACTION_ATTACK_MOVE_NAV);
		}
	} else if (action == ACTION_ATTACK) {
		if (held) {
			return(ACTION_ATTACK_MOVE_TAR);
		}
	}
	return(action);
}

// FUNCTION: GAMEMD 0x0070F0E0
bool TechnoClass::MegaMissionIsAttackMove(void) const
{
	return(false);
}

// FUNCTION: GAMEMD 0x0070F0F0
bool TechnoClass::ContinueMegaMission(void)
{
	return(false);
}

// FUNCTION: GAMEMD 0x0070F100
void TechnoClass::UpdateAttackMove(void)
{
}

// FUNCTION: GAMEMD 0x0070F110
bool TechnoClass::RefreshMegaMission(void)
{
	return(false);
}

// FUNCTION: GAMEMD 0x0070F120
void TechnoClass::Set_Talker(TechnoClass * techno, TalkType bubble)
{
	if (techno != NULL && bubble != TALK_NONE) {
		TalkBubbleType = bubble;
		TalkBubbleOwner = techno;
		TalkBubbleTimer = Rule->TalkBubbleTime;
		Map.RevealArea1(&techno->Center_Coord(), 2, PlayerPtr, false, false, false, true, true);
	} else {
		TalkBubbleType = TALK_NONE;
		TalkBubbleOwner = NULL;
		TalkBubbleTimer = 0;
	}
}

// FUNCTION: GAMEMD 0x0070F1D0
void TechnoClass::Draw_Behind_Marker(Point2D const &center, Rect const &rect)
{
	if (Visual_Character(false, NULL) == VISUAL_NORMAL && !BehindAnim) {
		if (Rule->Behind) {
			BehindAnim = new AnimClass(Rule->Behind, Center_Coord(), 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), 0);
			if (BehindAnim) {
				BehindAnim->Attach_To(this);
				if (!Options.ShowHidden)
					BehindAnim->Invisible = true;
			}
		} else {
			int color = NormalDrawer->Convert_Pixel(BLACK);
			Point2D origin = center;
			int outside, inside;
			if (Frame & 8) {
				outside = 12;
				inside = 8;
			} else {
				outside = 10;
				inside = 6;
			}
			for (int pass = 0; pass < 2; ++pass) {
				LogicalSurface->Draw_Line(origin + Point2D(-outside, -outside), origin + Point2D(-inside, -outside), color);
				LogicalSurface->Draw_Line(origin + Point2D(inside, -outside), origin + Point2D(outside, -outside), color);
				LogicalSurface->Draw_Line(origin + Point2D(outside, -outside), origin + Point2D(outside, -inside), color);
				LogicalSurface->Draw_Line(origin + Point2D(outside, inside), origin + Point2D(outside, outside), color);
				LogicalSurface->Draw_Line(origin + Point2D(outside, outside), origin + Point2D(inside, outside), color);
				LogicalSurface->Draw_Line(origin + Point2D(-inside, outside), origin + Point2D(-outside, outside), color);
				LogicalSurface->Draw_Line(origin + Point2D(-outside, outside), origin + Point2D(-outside, inside), color);
				LogicalSurface->Draw_Line(origin + Point2D(-outside, -inside), origin + Point2D(-outside, -outside), color);
				LogicalSurface->Draw_Line(origin + Point2D(-4, 0), origin + Point2D(4, 0), color);
				LogicalSurface->Draw_Line(origin + Point2D(0, -4), origin + Point2D(0, 4), color);
				++origin.X;
				++origin.Y;
				RGBClass rgb = ColorSchemes[PlayerPtr->Scheme]->HSV;
				color = DSurface::Build_Hicolor_Pixel(rgb.Get_Red(), rgb.Get_Green(), rgb.Get_Blue());
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0070F670
void TechnoClass::Add_Cell_Threat(CellClass * cell)
{
	if (cell != NULL) {
		ThreatPosed = Risk();
		cell->Adjust_Threat(Owner(), ThreatPosed);
	}
}

// FUNCTION: GAMEMD 0x0070F6A0
void TechnoClass::Remove_Cell_Threat(CellClass * cell)
{
	if (cell != NULL) {
		cell->Adjust_Threat(Owner(), -(int)ThreatPosed);
		ThreatPosed = 0;
	}
}

// FUNCTION: GAMEMD 0x0070F6E0
void TechnoClass::UpdateThreatInCell(CellClass * cell)
{
	if (cell != NULL) {
		cell->Adjust_Threat(Owner(), -(int)ThreatPosed);
		ThreatPosed = 0;
		ThreatPosed = Risk();
		cell->Adjust_Threat(Owner(), ThreatPosed);
	}
}

// FUNCTION: GAMEMD 0x0070F740
void TechnoClass::Set_Targeting_Timer(int delay)
{
	TargetingTimer = delay;
}

// FUNCTION: GAMEMD 0x0070F770
void TechnoClass::Shorten_Targeting_Timer(void)
{
	if (TargetingTimer > 10 && !ScenarioInit) {
		TargetingTimer = Scen->RandomNumber(4, 8);
	}
}

// FUNCTION: GAMEMD 0x0070F7E0
bool TechnoClass::TargetingTimerFinished(void)
{
	return(TargetingTimer == 0);
}

// FUNCTION: GAMEMD 0x0070F820
HouseClass * TechnoClass::GetOriginalOwner(void) const
{
	if (MindControlledBy != NULL) {
		return(MindControlledBy->CaptureManager->GetOriginalOwner((TechnoClass *)this));
	}
	if (MindControlledByHouse != NULL) {
		return(OriginallyOwnedByHouse);
	}
	return(House);
}

// FUNCTION: GAMEMD 0x0070F850
void TechnoClass::Guard(void)
{
	Assign_Destination(NULL, true);
	Assign_Target(NULL);
	ArchiveTarget = NULL;
	Set_Mission(MISSION_GUARD);
}

// FUNCTION: GAMEMD 0x0070F890
void TechnoClass::Go_Berzerk(int duration)
{
	BerzerkDurationLeft = duration;
	if (!Berzerk) {
		Berzerk = true;
		if (this != NULL && (AbstractFlags & ABSTRACT_FOOT) && ((FootClass *)this)->Team != NULL) {
			((FootClass *)this)->Team->Remove((FootClass *)this);
		}
		Assign_Target(NULL);
		QueueMission(MISSION_HUNT, false);
	}
}

// FUNCTION: GAMEMD 0x0070F8F0
Cell TechnoClass::Search_For_Tiberium(int rad, bool allow_weighted)
{
	Cell bestcell = CELL_NONE;

	Cell center = Center_Coord().As_Cell();
	if (Map[center].Land_Type() == LAND_TIBERIUM) {
		return(center);
	} else {
		Cell cell(0, 0);
		int bestvalue = -1;
		for (int radius = 1; radius < rad; radius++) {
			for (int x = -radius; x <= radius; x++) {
				cell = center + Cell(x, -radius);
				if (Map[cell].Is_Tiberium_Land()) {
					int value = Map[cell].Tiberium_Value();
					if (value > bestvalue) {
						bestvalue = value;
						bestcell = cell;
					}
				}

				cell = center + Cell(x, +radius);
				if (Map[cell].Is_Tiberium_Land()) {
					int value = Map[cell].Tiberium_Value();
					if (value > bestvalue) {
						bestvalue = value;
						bestcell = cell;
					}
				}

				cell = center + Cell(-radius, x);
				if (Map[cell].Is_Tiberium_Land()) {
					int value = Map[cell].Tiberium_Value();
					if (value > bestvalue) {
						bestvalue = value;
						bestcell = cell;
					}
				}

				cell = center + Cell(+radius, x);
				if (Map[cell].Is_Tiberium_Land()) {
					int value = Map[cell].Tiberium_Value();
					if (value > bestvalue) {
						bestvalue = value;
						bestcell = cell;
					}
				}
			}
			if (bestvalue != -1) break;
		}
	}
	return(bestcell);
}

// FUNCTION: GAMEMD 0x0070FB50
bool TechnoClass::Is_Bunkerable(void) const
{
	if (!TClass->Bunkerable) {
		return(false);
	}
	if (!TClass->IsTurretEquipped) {
		return(false);
	}
	WeaponDataStruct const * weapon = GetTurretWeapon();
	if (weapon == NULL ? true : weapon->Weapon == NULL) {
		return(false);
	}
	if (TClass->Speed == SPEED_HOVER) {
		return(false);
	}
	if (this != NULL && (AbstractFlags & ABSTRACT_FOOT)) {
		if (((FootClass const *)this)->ParasiteEatingMe != NULL) {
			return(false);
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x0070FBD0
bool UnitClass::IsDeactivated(void) const
{
	return(Deactivated);
}

// FUNCTION: GAMEMD 0x0070FBE0
void TechnoClass::Reactivate()
{
	Guard();
	if (this != NULL && (AbstractFlags & ABSTRACT_FOOT)) {
		((FootClass *)this)->Locomotion->Power_On();
	}
	if (Deactivated && Techno_Type_Class()->ActivateSound != VOC_NONE) {
		VocClass::PlayAt(Techno_Type_Class()->ActivateSound, PositionCoord, NULL);
	}
	Deactivated = false;
}

// FUNCTION: GAMEMD 0x0070FC90
void TechnoClass::Deactivate(void)
{
	if (IsTethered && Radio_Link(0) != NULL) {
		if (Get_Cell_Ptr()->Cell_Building() == Radio_Link(0)) {
			return;
		}
	}
	Guard();
	Unselect();
	if (this != NULL && (AbstractFlags & ABSTRACT_FOOT)) {
		((FootClass *)this)->Locomotion->Power_Off();
	}
	if (!Deactivated && Techno_Type_Class()->DeactivateSound != VOC_NONE) {
		VocClass::PlayAt(Techno_Type_Class()->DeactivateSound, PositionCoord, NULL);
	}
	Deactivated = true;
}

// FUNCTION: GAMEMD 0x0070FD70
void TechnoClass::Start_Drain(BuildingClass * building)
{
	if (building != NULL && Get_Cell_Ptr()->Cell_Building() == building) {
		building->DrainingMe = this;
		DrainTarget = building;
		building->House->RecalcPower = true;
		if (building->CaptureManager != NULL) {
			building->CaptureManager->FreeAll();
		}
		AnimClass * anim = new AnimClass(Rule->DrainAnimationType, Center_Coord(), 0, 1, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER));
		DrainAnim = anim;
		if (anim != NULL) {
			anim->Attach_To(this);
		}
		if (this != NULL && (AbstractFlags & ABSTRACT_FOOT) && ((FootClass *)this)->Team != NULL) {
			((FootClass *)this)->Team->Remove((FootClass *)this, -1, true);
		}
	}
}

// FUNCTION: GAMEMD 0x0070FE40
void TechnoClass::Set_Drainer(TechnoClass * drainer)
{
	DrainingMe = drainer;
}

// FUNCTION: GAMEMD 0x0070FE50
void TechnoClass::Stop_Draining(void)
{
	Stop_Drain(this);
}

// FUNCTION: GAMEMD 0x0070FEB0
bool TechnoClass::Is_Draining(void) const
{
	return(DrainTarget != NULL);
}

// FUNCTION: GAMEMD 0x0070FEC0
bool BuildingClass::IsBeingDrained(void) const
{
	return(DrainingMe != NULL);
}

// FUNCTION: GAMEMD 0x0070FED0
bool TechnoClass::Is_Drainable(void) const
{
	return(Techno_Type_Class()->Drainable);
}

// FUNCTION: GAMEMD 0x0070FEE0
void TechnoClass::ReleaseLocomotor(bool set_target)
{
	if (LocomotorTarget != NULL) {
		LocomotorTarget->LocomotorSource = NULL;
		if (LocomotorTarget != NULL && (LocomotorTarget->AbstractFlags & ABSTRACT_FOOT)) {
			if (LocomotorTarget->Get_Height_AGL() > 0) {
				LocomotorTarget->IsRocking = true;
				LocomotorTarget->IsBeingManipulated = true;
				LocomotorTarget->BeingManipulatedBy = this;
				LocomotorTarget->ChronoWarpedByHouse = House;
				LocomotorTarget->Stun();
				LocomotorTarget->Assign_Destination(NULL, true);
				LocomotorTarget = NULL;
				if (set_target) {
					Assign_Target(NULL);
				}
				return;
			}
			LocomotorTarget->Assign_Destination(NULL, true);
			FootClass * foot = LocomotorTarget;
			if (foot != NULL) {
				foot = (foot->AbstractFlags & ABSTRACT_FOOT) ? foot : NULL;
			}
			foot->IsLetGoByLocomotor = true;
			LocomotorTarget->Assign_Destination(NULL, true);
		}
		LocomotorTarget = NULL;
		if (set_target) {
			Assign_Target(NULL);
		}
	}
}

// FUNCTION: GAMEMD 0x00710000
void TechnoClass::ImbueLocomotor(FootClass * target, CLSID clsid)
{
	if (target != NULL) {
		if (target->SpawnManager != NULL) {
			target->SpawnManager->KillNodes();
		}
		if (target->ParasiteEatingMe != NULL && target->ParasiteEatingMe->ParasiteImUsing != NULL && target->ParasiteEatingMe->Techno_Type_Class()->Naval) {
			target->ParasiteEatingMe->ParasiteImUsing->ExitUnit();
		}

		IPiggybackPtr piggy(target->Locomotion);
		if (target->Techno_Type_Class()->ResourceGatherer && piggy != NULL && target->LocomotorSource == NULL && piggy->Is_Piggybacking()) {
			if (piggy->Is_Ok_To_End()) {
				piggy->End_Piggyback(&target->Locomotion);
			} else {
				target->Locomotion->Stop_Moving();
				target->Set_Mission(MISSION_NONE);
				target->QueueMission(MISSION_STOP, false);
			}
		} else {
			target->Locomotion->Mark_All_Occupation_Bits(MARK_UP);
			target->Locomotion->Force_Track(-1, COORD_NONE);
			target->Clear_Occupy_Bit(target->Center_Coord());
			target->IsOccupyingCell = true;
			target->Guard();

			IPiggybackPtr other(target->Locomotion);
			ILocomotionPtr locomotion(clsid);
			locomotion->Link_To_Object(target);
			other = IPiggybackPtr(locomotion);
			if (other != NULL) {
				if (LocomotorTarget != NULL) {
					ReleaseLocomotor(false);
				}
				if (target->LocomotorTarget != NULL) {
					target->ReleaseLocomotor(true);
				}
				other->Begin_Piggyback(target->Locomotion);
				target->Locomotion = locomotion;
				LocomotorTarget = (FootClass *)As_Techno(target);
				As_Techno(target)->LocomotorSource = (FootClass *)this;
				LocomotorTarget->Assign_Destination(this, true);
				LocomotorTarget->Unselect();
				if (target->Team != NULL) {
					target->Team->Remove(target, -1, false);
				}
				target->IsAttackedByLocomotor = true;
				TechnoClass * contact = target->Radio_Link(0);
				if (contact != NULL && contact->Fetch_RTTI() == RTTI_BUILDING) {
					target->SendToEachLink(RADIO_OVER_OUT);
				}
				LocomotorTarget->QueueMission(MISSION_GUARD, true);
				if (!LocomotorTarget->House->IsHuman && !LocomotorTarget->Techno_Type_Class()->ResourceGatherer && !LocomotorTarget->House->Class->IsMultiplayPassive) {
					LocomotorTarget->QueueMission(MISSION_HUNT, false);
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00710410
void TechnoClass::AnimPointerExpired(AnimClass * anim)
{
	if (anim == BehindAnim) {
		BehindAnim = NULL;
	}
	if (anim == DrainAnim) {
		DrainAnim = NULL;
	}
	if (anim == MindControlRingAnim) {
		MindControlRingAnim = NULL;
	}
	if (anim == DeployAnim) {
		DeployAnim = NULL;
	}
	ObjectClass::AnimPointerExpired(anim);
}

// FUNCTION: GAMEMD 0x00710460
void TechnoClass::Destroy(void)
{
	if (CaptureManager != NULL) {
		CaptureManager->FreeAll();
	}
}

// FUNCTION: GAMEMD 0x00710470
void TechnoClass::EnteredOpenTopped(TechnoClass * who)
{
	if (who != NULL) {
		who->InOpenToppedTransport = true;
		who->Guard();
		Logic.Submit(who, false);
	}
}

// FUNCTION: GAMEMD 0x007104A0
void TechnoClass::ExitedOpenTopped(TechnoClass * who)
{
	if (who != NULL) {
		who->InOpenToppedTransport = false;
	}
}

// FUNCTION: GAMEMD 0x007104C0
void TechnoClass::MarkPassengersAsExited(void)
{
	TechnoClass * passenger = Cargo.Attached_Object();
	while (passenger != NULL) {
		ExitedOpenTopped(passenger);
		ObjectClass * next = passenger->Next;
		passenger = As_Foot(next);
	}
}

// FUNCTION: GAMEMD 0x007104F0
void FootClass::UpdatePassengerCoords(void)
{
	TechnoClass * passenger = Cargo.Attached_Object();
	Coord coord = Position;
	if (passenger != NULL) {
		do {
			passenger->Set_Coord(coord);
			passenger = (TechnoClass *)passenger->Next;
		} while (passenger != NULL && (passenger->AbstractFlags & ABSTRACT_FOOT));
	}
}

// FUNCTION: GAMEMD 0x00710550
void TechnoClass::SetTargetForPassengers(AbstractClass * target)
{
	for (TechnoClass * passenger = Cargo.Attached_Object(); passenger != NULL; ) {
		passenger->Assign_Target(target);
		passenger = (TechnoClass *)passenger->Next;
		if (passenger == NULL || !(passenger->AbstractFlags & ABSTRACT_FOOT)) {
			break;
		}
	}
}

// FUNCTION: GAMEMD 0x00710590
int TechnoClass::Shortest_Passenger_Range(void)
{
	int result = INT_MAX;
	TechnoClass * passenger = Cargo.Attached_Object();
	if (passenger != NULL) {
		do {
			WeaponDataStruct const * weapon = passenger->GetTurretWeapon();
			if (weapon->Weapon != NULL && weapon->Weapon->Range < result) {
				result = weapon->Weapon->Range;
			}
			passenger = (TechnoClass *)passenger->Next;
		} while (passenger != NULL && (passenger->AbstractFlags & ABSTRACT_FOOT));
	}
	return(result);
}

// FUNCTION: GAMEMD 0x007105E0
bool TechnoClass::IsMindControlled(void) const
{
	return(MindControlledBy != NULL || MindControlledByAUnit);
}

// FUNCTION: GAMEMD 0x00710600
int TechnoClass::Is_Mechanical_Unit(void) const
{
	if (Fetch_RTTI() == RTTI_UNIT && !Techno_Type_Class()->Organic) {
		return(1);
	}
	return(0);
}

// FUNCTION: GAMEMD 0x00710630
int TechnoClass::Is_Organic(void) const
{
	if (Fetch_RTTI() == RTTI_INFANTRY || (Fetch_RTTI() == RTTI_UNIT && Techno_Type_Class()->Organic)) {
		return(1);
	}
	return(0);
}

// FUNCTION: GAMEMD 0x00710670
void TechnoClass::AddPassenger(FootClass * passenger)
{
	Cargo.Attach(passenger);
	if (passenger != NULL && Techno_Type_Class()->EnterTransportSound != VOC_NONE) {
		VocClass::PlayIndexAtPos(Techno_Type_Class()->EnterTransportSound, PositionCoord, 0);
	}
}


// SYNTHETIC: GAMEMD 0x007106E0
// ??_GTechnoClass@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x00710700
// ??K?$TPoint3D@H@@QBE?BV0@H@Z

// TEMPLATE: GAMEMD 0x00710750
// ?Increase_Table_Size@?$IndexClass@HPAUEntry@StaticBufferClass@@@@AAE_NH@Z

// TEMPLATE: GAMEMD 0x007107E0
// ?Search_For_Node@?$IndexClass@HPAUEntry@StaticBufferClass@@@@ABEPBUNodeElement@1@ABH@Z

// TEMPLATE: GAMEMD 0x00710860
// ?search_compfunc@?$IndexClass@HPAUEntry@StaticBufferClass@@@@CAHPBX0@Z

// TEMPLATE: GAMEMD 0x00710890
// ?Binary_Search@@YIPAUNodeElement@?$IndexClass@HPAUEntry@StaticBufferClass@@@@PAU12@HABU12@@Z


TechnoClass * TechnoClass::TalkBubbleOwner = NULL;

TalkType TechnoClass::TalkBubbleType = TALK_NONE;
