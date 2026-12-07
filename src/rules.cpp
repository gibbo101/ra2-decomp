// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "rules.h"
#include "_palette.h"
#include "_rules.h"
#include "_warhead.h"
#include "_weapon.h"
#include "addon.h"
#include "airctype.h"
#include "anim.h"
#include "animtype.h"
#include "bench.h"
#include "builtype.h"
#include "bullettype.h"
#include "ccfile.h"
#include "conquer.h"
#include "convert.h"
#include "dbgprint.h"
#include "findmake.h"
#include "geometry.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "infatype.h"
#include "levitate.h"
#include "mission.h"
#include "movie.h"
#include "multiplayer.h"
#include "overtype.h"
#include "psystype.h"
#include "rect.h"
#include "ptype.h"
#include "scheme.h"
#include "session.h"
#include "script.h"
#include "side.h"
#include "smudtype.h"
#include "stimer.h"
#include "sun.h"
#include "suprtype.h"
#include "swizzle.h"
#include "taskforc.h"
#include "teamtype.h"
#include "terrtype.h"
#include "tiberium.h"
#include "unittype.h"
#include "vanimtype.h"
#include "vector.h"
#include "warhead.h"
#include "weapon.h"
#include "bench.hh"
#include <cstring>

#include "filesystem.h"

template<> void VectorClass<ColorScheme *>::Clear(void);
void SchemeLibrary_Free(void);
void __fastcall SchemeLibrary_Add(char const * name, HSVClass const & hsv);
void Difficulty_Get(CCINIClass const & ini, DifficultyClass & diff, char const * section);
int Game_Mode_Total(void);
namespace Powerups {
extern int Weights[19];
extern AnimType Anims[19];
extern double Arguments[19];
extern bool Naval[19];
}
extern int DAT_008427CC;
void __fastcall FUN_006CFD20(int button, int slot);
int __fastcall FUN_006CFCC0(char const * name);
void __fastcall FUN_006CFDB0(int count);

// SYNTHETIC: GAMEMD 0x00664B10 SYMBOL
// _$E35

// SYNTHETIC: GAMEMD 0x00664B40 SYMBOL
// _$E38

// SYNTHETIC: GAMEMD 0x00664B60 SYMBOL
// _$E41

// SYNTHETIC: GAMEMD 0x00664B80 SYMBOL
// _$E44

// SYNTHETIC: GAMEMD 0x00664BA0 SYMBOL
// _$E47

// SYNTHETIC: GAMEMD 0x00664BC0 SYMBOL
// _$E50

// SYNTHETIC: GAMEMD 0x00664BE0 SYMBOL
// _$E53

// SYNTHETIC: GAMEMD 0x00664C20 SYMBOL
// _$E56

// SYNTHETIC: GAMEMD 0x00664C50 SYMBOL
// _$E59

// SYNTHETIC: GAMEMD 0x00664C80 SYMBOL
// _$E62

// SYNTHETIC: GAMEMD 0x00664CB0 SYMBOL
// _$E65

// SYNTHETIC: GAMEMD 0x00664CC0 SYMBOL
// _$E68

// SYNTHETIC: GAMEMD 0x00664CE0 SYMBOL
// _$E71

// SYNTHETIC: GAMEMD 0x00664D00 SYMBOL
// _$E10

// FUNCTION: GAMEMD 0x00664D20
RulesClass::RulesClass(NoInitClass const & x) :
	RadColor(x),
	LineTrailColorOverride(x),
	ChronoBeamColor(x),
	MagnaBeamColor(x)
{
	x();
}

// FUNCTION: GAMEMD 0x00665650
RulesClass::RulesClass(void) :
	DetailMinFrameRateNormal(15),
	DetailMinFrameRateMovie(20),
	DetailBufferZoneWidth(5),
	AmmoCrateDamage(100),
	LargeVisceroid(NULL),
	SmallVisceroid(NULL),
	AttackingAircraftSightRange(5),
	TunnelSpeed(1.0),
	TiberiumHeal(1.0/60.0),
	SelfHealInfantryFrames(1000),
	SelfHealInfantryAmount(1),
	SelfHealUnitFrames(1000),
	SelfHealUnitAmount(1),
	IsFreeMCV(false),
	IsBerzerkAllowed(false),
	PoseDir(DIR_N),
	DeployDir(0),
	DropPodPuff(NULL),
	WaypointAnimationSpeed(12),
	BarrelExplode(NULL),
	BarrelDebris(),
	BarrelParticle(NULL),
	RadarEventColorSpeed(0.05f),
	RadarEventMinRadius(5),
	RadarEventSpeed(1.0f),
	RadarEventRotationSpeed(0.1f),
	FlashFrameTime(7),
	RadarCombatFlashTime(21),
	MaxWaypointPathLength(15),
	Wake(NULL),
	NukeTakeOff(NULL),
	InfantryExplode(NULL),
	FlamingInfantry(NULL),
	InfantryHeadPop(NULL),
	InfantryNuked(NULL),
	InfantryVirus(NULL),
	InfantryBrute(NULL),
	InfantryMutate(NULL),
	Behind(NULL),
	AITriggerSuccessWeightDelta(1.0),
	AITriggerFailureWeightDelta(-1.0),
	AITriggerTrackRecordCoefficient(1.0),
	VeinholeMonsterStrength(10000),
	MaxVeinholeGrowth(1000),
	VeinholeGrowthRate(100),
	VeinholeShrinkRate(100),
	VeinAttack(NULL),
	VeinDamage(2),
	MaximumQueuedObjects(5),
	AircraftFogReveal(6),
	WoodCrateImg(NULL),
	CrateImg(NULL),
	WaterCrateImg(NULL),
	DropPod(),
	DeadBodies(),
	MetallicDebris(),
	BridgeExplosions(),
	DigSound(VOC_NONE),
	CreateUnitSound(-1),
	CreateInfantrySound(-1),
	CreateAircraftSound(-1),
	BaseUnderAttackSound(-1),
	GUIMainButtonSound(-1),
	GUIBuildSound(-1),
	GUITabSound(-1),
	GUIOpenSound(-1),
	GUICloseSound(-1),
	GUIMoveOutSound(-1),
	GUIMoveInSound(-1),
	GUIComboOpenSound(-1),
	GUIComboCloseSound(-1),
	GUICheckboxSound(-1),
	ScoreAnimSound(-1),
	IFVTransformSound(-1),
	PsychicSensorDetectSound(-1),
	BuildingGarrisonedSound(-1),
	BuildingAbandonedSound(-1),
	BuildingRepairedSound(-1),
	CheerSound(-1),
	PlaceBeaconSound(-1),
	DefaultChronoSound(-1),
	StartPlanningModeSound(-1),
	AddPlanningModeCommandSound(-1),
	ExecutePlanSound(-1),
	EndPlanningModeSound(-1),
	CrateMoneySound(-1),
	CrateRevealSound(-1),
	CrateFireSound(-1),
	CrateArmourSound(-1),
	CrateSpeedSound(-1),
	CrateUnitSound(-1),
	CratePromoteSound(-1),
	ImpactWaterSound(-1),
	ImpactLandSound(-1),
	SinkingSound(-1),
	BombTickingSound(-1),
	BombAttachSound(-1),
	ChronoInSound(-1),
	ChronoOutSound(-1),
	SpySatActivationSound(-1),
	SpySatDeactivationSound(-1),
	UpgradeVeteranSound(-1),
	UpgradeEliteSound(-1),
	VoiceIFVRepair(-1),
	SlavesFreeSound(-1),
	SlaveMinerDeploySound(-1),
	SlaveMinerUndeploySound(-1),
	BunkerWallsUpSound(-1),
	BunkerWallsDownSound(-1),
	RepairBridgeSound(-1),
	PsychicDominatorActivateSound(-1),
	GeneticMutatorActivateSound(-1),
	PsychicRevealActivateSound(-1),
	MasterMindOverloadDeathSound(-1),
	AirstrikeAbortSound(-1),
	AirstrikeAttackVoice(-1),
	MindClearedSound(-1),
	EnterGrinderSound(-1),
	LeaveGrinderSound(-1),
	EnterBioReactorSound(-1),
	LeaveBioReactorSound(-1),
	ActivateSound(-1),
	DeactivateSound(-1),
	SpyPlaneCamera(-1),
	LetsDoTheTimeWarpOutAgain(-1),
	LetsDoTheTimeWarpInAgain(-1),
	DiskLaserChargeUp(-1),
	SpyPlaneCameraFrames(16),
	Dig(NULL),
	IonBlast(NULL),
	IonBeam(NULL),
	DamageFireTypes(),
	WeatherConClouds(),
	WeatherConBolts(),
	WeatherConBoltExplosion(NULL),
	DominatorWarhead(NULL),
	DominatorFirstAnim(NULL),
	DominatorSecondAnim(NULL),
	DominatorFireAtPercentage(50),
	DominatorCaptureRange(2),
	DominatorDamage(50),
	MindControlAttackLineFrames(15),
	DrainMoneyFrameDelay(100),
	DrainMoneyAmount(0),
	DrainAnimationType(NULL),
	ControlledAnimationType(NULL),
	PermaControlledAnimationType(NULL),
	ChronoBlast(NULL),
	ChronoBlastDest(NULL),
	ChronoPlacement(NULL),
	ChronoBeam(NULL),
	WarpIn(NULL),
	WarpOut(NULL),
	WarpAway(NULL),
	ChronoSparkle1(NULL),
	IronCurtainInvokeAnim(NULL),
	ForceShieldInvokeAnim(NULL),
	WeaponNullifyAnim(NULL),
	AtmosphereEntry(NULL),
	PrerequisitePower(),
	PrerequisiteFactory(),
	PrerequisiteBarracks(),
	PrerequisiteRadar(),
	PrerequisiteTech(),
	PrerequisiteProc(),
	PrerequisiteProcAlternate(NULL),
	GateUpSound(VOC_NONE),
	GateDownSound(VOC_NONE),
	JumpjetTurnRate(3),
	JumpjetSpeed(30),
	JumpjetClimb(5.0),
	JumpjetCruiseHeight(400),
	JumpjetAcceleration(0.25),
	JumpjetWobblesPerSecond(0.25),
	JumpjetWobbleDeviation(40),
	RadarEventSuppressionDistances(),
	RadarEventVisibilityDurations(),
	RadarEventDurations(),
	IonCannonDamage(700),
	RailgunDamageRadius(128),
	PrismType(NULL),
	PrismSupportModifier(100),
	PrismSupportMax(8),
	PrismSupportDelay(100),
	PrismSupportDuration(15),
	PrismSupportHeight(300),
	ParadropRadius(1024),
	ZoomInFactor(2.0),
	ConditionRedSparkingProbability(0.02),
	ConditionYellowSparkingProbability(0.01),
	TiberiumExplosionDamage(100),
	TiberiumStrength(10),
	MinLowPowerProductionSpeed(0.5f),
	MaxLowPowerProductionSpeed(0.9f),
	LowPowerPenaltyModifier(1.0f),
	MultipleFactory(1.0f),
	MaximumCheerRate(1),
	TreeFlammability(0.1),
	MissileSpeedVar(0.25),
	MissileROTVar(0.25),
	MissileSafetyAltitude(500),
	DropPodWeapon(NULL),
	DropPodHeight(1500),
	DropPodSpeed(40),
	DropPodAngle(M_PI/2),
	ScrollMultiplier(1.0),
	CrewEscape(0.5),
	ShakeScreen(400),
	HoverHeight(120),
	HoverBob(30.0),
	HoverBoost(1.3),
	HoverAcceleration(0.03),
	HoverBrake(0.03),
	HoverDampen(0.8),
	PlacementDelay(0.05),
	ExplosiveVoxelDebris(),
	TireVoxelDebris(NULL),
	ScrapVoxelDebris(NULL),
	BridgeVoxelMax(3),
	CloakingStages(9),
	RevealTriggerRadius(5),
	ShipSinkingWeight(3.0),
	IceCrackingWeight(2.0),
	IceBreakingWeight(4.0),
	IceCrackSounds(),
	CliffBackImpassability(0),
	VeteranRatio(10.0),
	VeteranCombat(1.0),
	VeteranSpeed(1.0),
	VeteranSight(1.0),
	VeteranArmor(1.0),
	VeteranROF(1.0),
	VeteranCap(1.0),
	CloakSound(VOC_NONE),
	SellSound(VOC_NONE),
	GameClosed(VOC_NONE),
	IncomingMessage(VOC_NONE),
	SystemError(VOC_NONE),
	OptionsChanged(VOC_NONE),
	GameForming(VOC_NONE),
	PlayerLeft(VOC_NONE),
	PlayerJoined(VOC_NONE),
	MessageCharTyped(-1),
	Construction(VOC_NONE),
	CreditTicks(),
	BuildingDieSound(-1),
	BuildingSlam(VOC_NONE),
	RadarOn(VOC_NONE),
	RadarOff(VOC_NONE),
	MovieOn(-1),
	MovieOff(-1),
	ScoldSound(VOC_NONE),
	TeslaCharge(VOC_NONE),
	TeslaZap(VOC_NONE),
	GenericClick(VOC_NONE),
	GenericBeep(VOC_NONE),
	BuildingDamageSound(-1),
	HealCrateSound(VOC_NONE),
	ChuteSound(VOC_NONE),
	StopSound(VOC_NONE),
	GuardSound(VOC_NONE),
	ScatterSound(VOC_NONE),
	DeploySound(VOC_NONE),
	StormSound(-1),
	LightningSounds(),
	ShellButtonSlideSound(-1),
	WallBuildSpeedCoefficient(0.5),
	ChargeToDrainRatio(3.0),
	TrackedUphill(1.0),
	TrackedDownhill(1.0),
	WheeledUphill(1.0),
	WheeledDownhill(1.0),
	SpotlightMovementRadius(2000),
	SpotlightLocationRadius(1000),
	SpotlightSpeed(0.05),
	SpotlightAcceleration(0.005),
	SpotlightAngle(20.0),
	SpotlightRadius(175),
	WindDirection(FACING_NONE),
	CameraRange(2304),
	FlightLevel(500),
	ParachuteMaxFallRate(-3),
	NoParachuteMaxFallRate(-100),
	BuildingDrop(VOC_NONE),
	Scorches(),
	Scorches1(),
	Scorches2(),
	Scorches3(),
	Scorches4(),
	RepairBay(),
	GDIGateOne(NULL),
	GDIGateTwo(NULL),
	NodGateOne(NULL),
	NodGateTwo(NULL),
	WallTower(NULL),
	Shipyard(),
	GDIPowerPlant(NULL),
	NodRegularPower(NULL),
	NodAdvancedPower(NULL),
	ThirdPowerPlant(NULL),
	BuildConst(),
	BuildPower(),
	BuildRefinery(),
	BuildBarracks(),
	BuildTech(),
	BuildWeapons(),
	AlliedBaseDefenses(),
	SovietBaseDefenses(),
	ThirdBaseDefenses(),
	AIForcePredictionFudge(),
	BuildDefense(),
	BuildPDefense(),
	BuildAA(),
	BuildHelipad(),
	BuildRadar(),
	ConcreteWalls(),
	NSGates(),
	EWGates(),
	BuildNavalYard(),
	BuildDummy(),
	NeutralTechBuildings(),
	GDIWallDefense(6.0),
	GDIWallDefenseCoefficient(3.0),
	NodBaseDefenseCoefficient(1.0),
	GDIBaseDefenseCoefficient(1.0),
	ComputerBaseDefenseResponse(3),
	MaximumBaseDefenseValue(60),
	BaseUnit(),
	HarvesterUnit(),
	PadAircraft(),
	OnFire(),
	TreeFire(),
	Smoke1(NULL),
	Smoke_(NULL),
	MoveFlash(NULL),
	BombParachute(NULL),
	Parachute(NULL),
	SplashList(),
	SmallFire(NULL),
	LargeFire(NULL),
	Paratrooper(NULL),
	EliteFlashTimer(100),
	ChronoDelay(60),
	ChronoReinfDelay(60),
	ChronoDistanceFactor(32),
	ChronoTrigger(true),
	ChronoMinimumDelay(0),
	ChronoRangeMinimum(0),
	AmerParaDropInf(),
	AmerParaDropNum(),
	AllyParaDropInf(),
	AllyParaDropNum(),
	SovParaDropInf(),
	SovParaDropNum(),
	YuriParaDropInf(),
	YuriParaDropNum(),
	AnimToInfantry(),
	SecretInfantry(),
	SecretUnits(),
	SecretBuildings(),
	SecretSum(0),
	AlliedDisguise(NULL),
	SovietDisguise(NULL),
	ThirdDisguise(NULL),
	SpyPowerBlackout(0),
	SpyMoneyStealPercent(0.5f),
	AttackCursorOnDisguise(false),
	AIMinorSuperReadyPercent(0.8f),
	AISafeDistance(8),
	HarvesterTooFarDistance(5),
	ChronoHarvTooFarDistance(50),
	AlliedBaseDefenseCounts(),
	SovietBaseDefenseCounts(),
	ThirdBaseDefenseCounts(),
	AIPickWallDefensePercent(),
	AIRestrictReplaceTime(500),
	ThreatPerOccupant(5),
	ApproachTargetResetMultiplier(1),
	CampaignMoneyDeltaEasy(5000),
	CampaignMoneyDeltaHard(-5000),
	GuardAreaTargetingDelay(36),
	NormalTargetingDelay(27),
	AINavalYardAdjacency(20),
	DisabledDisguiseDetectionPercent(),
	AIAutoDeployFrameDelay(),
	MaximumBuildingPlacementFailures(5),
	AICaptureNormal(),
	AICaptureWounded(),
	AICaptureLowPower(),
	AICaptureLowMoney(),
	AISuperDefenseProbability(),
	AISuperDefenseFrames(25),
	AISuperDefenseDistance(10),
	OverloadCount(),
	OverloadDamage(),
	OverloadFrames(),
	PurifierBonus(0.25f),
	OccupyDamageMultiplier(1.0f),
	OccupyROFMultiplier(1.0f),
	OccupyWeaponRange(5),
	BunkerDamageMultiplier(1.0f),
	BunkerROFMultiplier(1.0f),
	BunkerWeaponRangeBonus(2),
	OpenToppedDamageMultiplier(1.0f),
	OpenToppedRangeBonus(2),
	OpenToppedWarpDistance(5),
	FallingDamageMultiplier(1.0f),
	CurrentStrengthDamage(true),
	Technician(NULL),
	Engineer(NULL),
	Pilot(NULL),
	AlliedCrew(NULL),
	SovietCrew(NULL),
	ThirdCrew(NULL),
	FlameDamage(NULL),
	FlameDamage2(NULL),
	NukeWarhead(NULL),
	NukeProjectile(NULL),
	NukeDown(NULL),
	MutateWarhead(NULL),
	MutateExplosionWarhead(NULL),
	EMPulseWarhead(NULL),
	EMPulseProjectile(NULL),
	C4Warhead(NULL),
	CrushWarhead(NULL),
	V3Warhead(NULL),
	DMislWarhead(NULL),
	V3EliteWarhead(NULL),
	DMislEliteWarhead(NULL),
	CMislWarhead(NULL),
	CMislEliteWarhead(NULL),
	IvanWarhead(NULL),
	IvanDamage(100),
	IvanTimedDelay(450),
	CanDetonateTimeBomb(false),
	CanDetonateDeathBomb(false),
	IvanIconFlickerRate(8),
	DeathWeapon(NULL),
	BOMBCURS_SHP(NULL),
	CHRONOSK_SHP(NULL),
	IronCurtainDuration(0),
	PsychicRevealRadius(3),
	IonCannonWarhead(NULL),
	VeinholeTypeClass(NULL),
	DefaultMirageDisguises(),
	InfantryBlinkDisguiseTime(0),
	DefaultLargeGreySmokeSystem(NULL),
	DefaultSmallGreySmokeSystem(NULL),
	DefaultSparkSystem(NULL),
	DefaultLargeRedSmokeSystem(NULL),
	DefaultSmallRedSmokeSystem(NULL),
	DefaultDebrisSmokeSystem(NULL),
	DefaultFireStreamSystem(NULL),
	DefaultTestParticleSystem(NULL),
	DefaultRepairParticleSystem(NULL),
	MyEffectivenessCoefficientDefault(0.0),
	TargetEffectivenessCoefficientDefault(0.0),
	TargetSpecialThreatCoefficientDefault(0.0),
	TargetStrengthCoefficientDefault(0.0),
	TargetDistanceCoefficientDefault(0.0),
	DumbMyEffectivenessCoefficient(0.0),
	DumbTargetEffectivenessCoefficient(0.0),
	DumbTargetSpecialThreatCoefficient(0.0),
	DumbTargetStrengthCoefficient(0.0),
	DumbTargetDistanceCoefficient(0.0),
	EnemyHouseThreatBonus(0.0),
	TurboBoost(1.5),
	AttackInterval(3.0),
	AttackDelay(5.0),
	PowerEmergencyFraction(0.75),
	AirstripRatio(0.12),
	AirstripLimit(5),
	HelipadRatio(0.12),
	HelipadLimit(5),
	TeslaRatio(0.16),
	TeslaLimit(10),
	AARatio(0.14),
	AALimit(10),
	DefenseRatio(0.5),
	DefenseLimit(40),
	WarRatio(0.1),
	WarLimit(2),
	BarracksRatio(0.16),
	BarracksLimit(2),
	RefineryLimit(4),
	RefineryRatio(0.16),
	BaseSizeAdd(3),
	PowerSurplus(50),
	InfantryReserve(2000),
	InfantryBaseMult(2),
	SoloCrateMoney(2000),
	TreeStrength(25),
	UnitCrateType(NULL),
	PatrolTime(0.016),
	TeamDelays(),
	AIHateDelays(),
	DissolveUnfilledTeamDelay(5000),
	AIIonCannonConYardValue(),
	AIIonCannonWarFactoryValue(),
	AIIonCannonPowerValue(),
	AIIonCannonTechCenterValue(),
	AIIonCannonEngineerValue(),
	AIIonCannonThiefValue(),
	AIIonCannonHarvesterValue(),
	AIIonCannonMCVValue(),
	AIIonCannonAPCValue(),
	AIIonCannonBaseDefenseValue(),
	AIIonCannonPlugValue(),
	AIIonCannonHelipadValue(),
	AIIonCannonTempleValue(),
	AIAlternateProductionCreditCutoff(1000),
	MultiplayerAICreditMultipliers(),
	AIVirtualPurifiers(),
	AISlaveMinerNumber(),
	HarvestersPerRefinery(),
	AIExtraRefineries(),
	MinimumAIDefensiveTeams(),
	MaximumAIDefensiveTeams(),
	TotalAITeamCap(),
	AIUseTurbineUpgradeChance(1.0),
	FillEarliestTeamProbability(),
	CloakDelay(0.0),
	GameSpeedBias(1.0),
	NervousBias(1.0),
	ExplosionSpread(0.5),
	SupressRadius(256),
	MaxIQ(5),
	IQSuperWeapons(4),
	IQProduction(5),
	IQGuardArea(4),
	IQRepairSell(3),
	IQCrush(2),
	IQScatter(3),
	IQContentScan(4),
	IQAircraft(4),
	IQHarvester(3),
	IQSellBack(2),
	AIBaseSpacing(1),
	SilverCrate(CRATE_HEAL_BASE),
	WoodCrate(CRATE_MONEY),
	WaterCrate(CRATE_MONEY),
	CrateMinimum(1),
	CrateMaximum(255),
	LZScanRadius(8192),
	FlareAnim(NULL),
	MinMoney(2500),
	MPMoney(10000),
	MPMaxMoney(10000),
	MoneyIncrement(100),
	MinUnitCount(1),
	MPUnitCount(10),
	MaxUnitCount(20),
	MPBuildLevel(10),
	GameSpeed(6),
	AIDifficultyStruct(1),
	AIPlayers(1),
	IsMPBridgeDestruction(true),
	IsMPShadowGrow(false),
	Shroud(true),
	IsMPBasesOn(true),
	IsMPTiberiumGrow(true),
	IsMPCrates(true),
	IsMPCaptureTheFlag(false),
	HarvesterTruce(false),
	MultiEngineer(false),
	AlliesAllowed(false),
	ShortGame(false),
	FogOfWar(false),
	MCVRedeploys(true),
	SuperWeaponsAllowed(true),
	BuildOffAlly(true),
	AllyChangeAllowed(true),
	DropZoneRadius(1024),
	MessageDelay(0.6),
	SavourDelay(0.03),
	MaxPlayers(8),
	BaseDefenseDelay(0.25),
	SuspendPriority(20),
	SuspendDelay(2.0),
	SurvivorFraction(0.5),
	AlliedSurvivorDivisor(200),
	SovietSurvivorDivisor(100),
	ThirdSurvivorDivisor(300),
	ReloadRate(0.05),
	AutocreateTime(5.0),
	BuildupTime(0.05),
	HarvesterLoadRate(2),
	HarvesterDumpRate(0.016),
	AtomDamage(1000),
	GrowthRate(2.0),
	ShroudRate(4.0),
	FogRate(0.05),
	IceGrowthRate(1.0),
	VeinGrowthRate(1.0),
	IceSolidifyDelay(500),
	AmbientLightChangeRate(0.2),
	AmbientLightChangeStep(0.1),
	CrateTime(10.0),
	TimerWarning(2.0),
	NukeTime(14.0),
	EMPulseTime(5.0),
	IonCannonTime(10.0),
	SpeakDelay(2.0),
	DamageDelay(1.0),
	Gravity(3),
	LeptonsPerSightIncrease(50),
	Incoming(MPH_IMMOBILE),
	MinDamage(1),
	MaxDamage(1000),
	RepairStep(5),
	RepairPercent(0.25),
	IRepairStep(1),
	RepairRate(0.016),
	URepairRate(0.016),
	IRepairRate(0.016),
	ConditionGreen(1.0),
	ConditionYellow(0.5),
	ConditionRed(0.5),
	RandomAnimateTime(0.083),
	CloseEnoughDistance(640),
	StrayDistance(512),
	RelaxedStray(512),
	CrushDistance(384),
	CrateRadius(640),
	HomingScatter(512),
	BallisticScatter(256),
	RefundPercent(0.5),
	BridgeStrength(1000),
	BuildSpeedBias(1.0),
	C4Delay(0.03),
	RepairThreshhold(1000),
	PathDelay(0.016),
	BlockagePathDelay(60),
	MovieTime(0.25),
	TiberiumShortScan(1536),
	TiberiumLongScan(8192),
	SlaveMinerShortScan(1280),
	SlaveMinerSlaveScan(4096),
	SlaveMinerLongScan(20480),
	SlaveMinerScanCorrection(768),
	SlaveMinerKickFrameDelay(INT_MAX),
	LightningDeferment(250),
	LightningDamage(200),
	LightningStormDuration(900),
	LightningHitDelay(90),
	LightningScatterDelay(10),
	LightningCellSpread(10),
	LightningSeparation(3),
	LightningPrintText(true),
	LightningWarhead(NULL),
	ForceShieldRadius(10),
	ForceShieldDuration(400),
	ForceShieldBlackoutDuration(800),
	ForceShieldPlayFadeSoundTime(50),
	MutateExplosion(false),
	CollapseChance(100),
	WeedCapacity(0),
	ExtraUnitLight(0),
	ExtraInfantryLight(0),
	ExtraAircraftLight(0),
	IsComputerParanoid(true),
	IsCurleyShuffle(false),
	IsBlendedFog(true),
	IsCompEasyBonus(true),
	IsFineDifficulty(false),
	IsExplosiveHarvester(false),
	IsHealthBar(true),
	IsAllyReveal(true),
	IsSeparate(false),
	IsTreeTarget(false),
	IsNamed(false),
	IsAutoCrush(false),
	IsSmartDefense(false),
	IsScatter(false),
	IsRevealByHeight(true),
	IsShroudedSubteranneanMovesAllowed(false),
	IsShroudGrow(false),
	NodAIBuildsWalls(true),
	AIBuildsWalls(true),
	UseMinDefenseRule(true),
	EMPulseSparkles(NULL),
	EngineerCaptureLevel(1.0f),
	EngineerCaptureLevel_(0.0f),
	TalkBubbleTime(300),
	RadDurationMultiple(0),
	RadApplicationDelay(0),
	RadLevelMax(0),
	RadLevelDelay(0),
	RadLightDelay(0),
	RadLevelFactor(0.0),
	RadLightFactor(0.0),
	RadTintFactor(0.0),
	RadColor(0, 0, 0),
	RadSiteWarhead(NULL),
	ElevationIncrement(0),
	ElevationIncrementBonus(1.0),
	ElevationBonusCap(0.0),
	AlliedWallTransparency(false),
	WallPenetratorThreshold(0.5),
	LocalRadarColor(255, 255, 255),
	LineTrailColorOverride(0, 0, 0),
	ChronoBeamColor(0, 0, 0),
	MagnaBeamColor(0, 0, 0),
	OreTwinkleChance(50),
	OreTwinkle(NULL),
	LaserTargetColor(0),
	IronCurtainColor(0),
	BerserkColor(0),
	ForceShieldColor(0),
	DirectRockingCoefficient(1.0f),
	FallBackCoefficient(1.0f)
{
	V3Rocket.PauseFrames = 0;
	V3Rocket.TiltFrames = 60;
	V3Rocket.PitchInitial = 0.0f;
	V3Rocket.PitchFinal = 1.0f;
	V3Rocket.TurnRate = 0.05f;
	V3Rocket.RaiseRate = 1;
	V3Rocket.Acceleration = 0.4f;
	V3Rocket.Altitude = 768;
	V3Rocket.Damage = 1000;
	V3Rocket.EliteDamage = 1000;
	V3Rocket.BodyLength = 256;
	V3Rocket.LazyCurve = true;
	V3Rocket.Type = NULL;

	DMisl.PauseFrames = 10;
	DMisl.TiltFrames = 60;
	DMisl.PitchInitial = 0.0f;
	DMisl.PitchFinal = 1.0f;
	DMisl.TurnRate = 0.05f;
	DMisl.RaiseRate = 1;
	DMisl.Acceleration = 0.4f;
	DMisl.Altitude = 768;
	DMisl.Damage = 1000;
	DMisl.EliteDamage = 1000;
	DMisl.BodyLength = 128;
	DMisl.LazyCurve = false;
	DMisl.Type = NULL;

	CMisl.PauseFrames = 10;
	CMisl.TiltFrames = 30;
	CMisl.PitchInitial = 1.0f;
	CMisl.PitchFinal = 1.0f;
	CMisl.TurnRate = 1.0f;
	CMisl.RaiseRate = 1;
	CMisl.Acceleration = 0.6f;
	CMisl.Altitude = 768;
	CMisl.Damage = 500;
	CMisl.EliteDamage = 500;
	CMisl.BodyLength = 128;
	CMisl.LazyCurve = false;
	CMisl.Type = NULL;

	for (int index = 0; index < ARRAY_SIZE(ColorAdd); index++) {
		ColorAdd[index] = RGBClass(0, 0, 0);
	}
}

// FUNCTION: GAMEMD 0x00667A30
RulesClass::~RulesClass(void)
{
}

// FUNCTION: GAMEMD 0x006686C0
void RulesClass::Initialize(CCINIClass & ini)
{
	while (ColorSchemes.Count()) {
		delete ColorSchemes[0];
	}
	ColorSchemes.Clear();
	SchemeLibrary_Free();
	while (TeamTypes.Count()) {
		delete TeamTypes[0];
	}
	while (TaskForces.Count()) {
		delete TaskForces[0];
	}
	while (ScriptTypes.Count()) {
		delete ScriptTypes[0];
	}
	while (OverlayTypes.Count()) {
		delete OverlayTypes[0];
	}
	while (SmudgeTypes.Count()) {
		delete SmudgeTypes[0];
	}
	while (TerrainTypes.Count()) {
		delete TerrainTypes[0];
	}
	while (InfantryTypes.Count()) {
		delete InfantryTypes[0];
	}
	while (UnitTypes.Count()) {
		delete UnitTypes[0];
	}
	while (AircraftTypes.Count()) {
		delete AircraftTypes[0];
	}
	while (BulletTypes.Count()) {
		delete BulletTypes[0];
	}
	while (BuildingTypes.Count()) {
		delete BuildingTypes[0];
	}
	while (SuperWeaponTypes.Count()) {
		delete SuperWeaponTypes[0];
	}
	while (AnimTypes.Count()) {
		delete AnimTypes[0];
	}
	while (Weapons.Count()) {
		delete Weapons[0];
	}
	while (::Warheads.Count()) {
		delete ::Warheads[0];
	}
	while (VoxelAnimTypes.Count()) {
		delete VoxelAnimTypes[0];
	}
	while (ParticleTypes.Count()) {
		delete ParticleTypes[0];
	}
	while (ParticleSystemTypes.Count()) {
		delete ParticleSystemTypes[0];
	}
	while (::Houses.Count()) {
		delete ::Houses[0];
	}
	while (HouseTypes.Count()) {
		delete HouseTypes[0];
	}

	Heap_Maximums(ini);
	Addition(ini);

	for (int index = 0; index < 16; index++) {
		ColorAdd[index] = RGBClass(0, 0, 0);
	}

	CCFileClass langfile("LANGRULE.INI");
	if (langfile.Is_Available() == true) {
		CCINIClass langini;
		if (langini.Load(langfile, true) > 1) {
			return;
		}
		Addition(langini);
	}

	Read_ColorAdd(ini);

	if (Session.Type != GAME_NORMAL && Session.MPGameMode != NULL) {
		Addition(*Session.MPGameMode->GetINI());
	}
}

// FUNCTION: GAMEMD 0x00668BF0
bool RulesClass::Addition(CCINIClass & ini)
{
	Color_Schemes(ini);
	Read_ColorAdd(ini);
	Do_HouseTypes(ini);
	Do_Sides(ini);
	Do_OverlayTypes(ini);
	Do_SuperWeaponTypes(ini);
	Do_WarheadTypes(ini);
	Do_SmudgeTypes(ini);
	Do_TerrainTypes(ini);
	Do_BuildingTypes(ini);
	Do_VehicleTypes(ini);
	Do_AircraftTypes(ini);
	Do_InfantryTypes(ini);
	Do_AnimTypes(ini);
	Do_VoxelAnimTypes(ini);
	Do_ParticleTypes(ini);
	Do_ParticleSystemTypes(ini);

	Jumpjet_Controls(ini);
	MPlayer(ini);
	AI(ini);
	Powerups(ini);
	Land_Types(ini);
	IQ(ini);

	General(ini);
	Objects(ini);
	Difficulty(ini);
	Crate_Rules(ini);
	Combat_Damage(ini);
	Radiation(ini);
	Elevation_Model(ini);
	Wall_Model(ini);
	Audio_Visual_Rules(ini);
	Special_Weapons(ini);
	TiberiumClass::Process(ini);

	return(Read_AdvancedCommandBar(ini, Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH));
}

// FUNCTION: GAMEMD 0x00668FB0
bool RulesClass::Special_Weapons(CCINIClass & ini)
{
	static char const * SPECIALWEAPONS = "SpecialWeapons";
	if (ini.Is_Present(SPECIALWEAPONS)) {
		NukeWarhead = TGet_Class(ini, SPECIALWEAPONS, "NukeWarhead", NukeWarhead);
		NukeProjectile = TGet_Class(ini, SPECIALWEAPONS, "NukeProjectile", NukeProjectile);
		NukeDown = TGet_Class(ini, SPECIALWEAPONS, "NukeDown", NukeDown);
		MutateWarhead = TGet_Class(ini, SPECIALWEAPONS, "MutateWarhead", MutateWarhead);
		MutateExplosionWarhead = TGet_Class(ini, SPECIALWEAPONS, "MutateExplosionWarhead", MutateExplosionWarhead);
		EMPulseWarhead = TGet_Class(ini, SPECIALWEAPONS, "EMPulseWarhead", EMPulseWarhead);
		EMPulseProjectile = TGet_Class(ini, SPECIALWEAPONS, "EMPulseProjectile", EMPulseProjectile);
		for (int i = 0; i < ::Warheads.Count(); i++) {
			::Warheads[i]->Read_INI(ini);
		}
		return(true);
	}
	return(false);
}

static char const * AUDIOVISUAL = "AudioVisual";

// FUNCTION: GAMEMD 0x006691E0
bool RulesClass::Audio_Visual_Rules(CCINIClass const & ini)
{
	if (ini.Is_Present(AUDIOVISUAL)) {
		DetailMinFrameRateNormal = ini.Get_Int(AUDIOVISUAL, "DetailMinFrameRateNormal", DetailMinFrameRateNormal);
		DetailMinFrameRateMovie = ini.Get_Int(AUDIOVISUAL, "DetailMinFrameRateMovie", DetailMinFrameRateMovie);
		DetailBufferZoneWidth = ini.Get_Int(AUDIOVISUAL, "DetailBufferZoneWidth", DetailBufferZoneWidth);
		PoseDir = (Dir256)ini.Get_Int(AUDIOVISUAL, "PoseDir", PoseDir);
		DeployDir = ini.Get_Int(AUDIOVISUAL, "DeployDir", DeployDir >> 5) << 5;
		DropPodPuff = TGet_Class(ini, AUDIOVISUAL, "DropPodPuff", DropPodPuff);
		WaypointAnimationSpeed = ini.Get_Int(AUDIOVISUAL, "WaypointAnimationSpeed", WaypointAnimationSpeed);
		VeinAttack = TGet_Class(ini, AUDIOVISUAL, "VeinAttack", VeinAttack);
		VocType dig_sound = ini.Get_VocType(AUDIOVISUAL, "DigSound", DigSound);
		DigSound = dig_sound;
		VocType gui_main_button_sound = ini.Get_VocType(AUDIOVISUAL, "GUIMainButtonSound", (VocType)GUIMainButtonSound);
		GUIMainButtonSound = gui_main_button_sound;
		VocType gui_build_sound = ini.Get_VocType(AUDIOVISUAL, "GUIBuildSound", (VocType)GUIBuildSound);
		GUIBuildSound = gui_build_sound;
		VocType gui_tab_sound = ini.Get_VocType(AUDIOVISUAL, "GUITabSound", (VocType)GUITabSound);
		GUITabSound = gui_tab_sound;
		VocType gui_open_sound = ini.Get_VocType(AUDIOVISUAL, "GUIOpenSound", (VocType)GUIOpenSound);
		GUIOpenSound = gui_open_sound;
		VocType gui_close_sound = ini.Get_VocType(AUDIOVISUAL, "GUICloseSound", (VocType)GUICloseSound);
		GUICloseSound = gui_close_sound;
		VocType gui_move_out_sound = ini.Get_VocType(AUDIOVISUAL, "GUIMoveOutSound", (VocType)GUIMoveOutSound);
		GUIMoveOutSound = gui_move_out_sound;
		VocType gui_move_in_sound = ini.Get_VocType(AUDIOVISUAL, "GUIMoveInSound", (VocType)GUIMoveInSound);
		GUIMoveInSound = gui_move_in_sound;
		VocType gui_combo_open_sound = ini.Get_VocType(AUDIOVISUAL, "GUIComboOpenSound", (VocType)GUIComboOpenSound);
		GUIComboOpenSound = gui_combo_open_sound;
		VocType gui_combo_close_sound = ini.Get_VocType(AUDIOVISUAL, "GUIComboCloseSound", (VocType)GUIComboCloseSound);
		GUIComboCloseSound = gui_combo_close_sound;
		VocType gui_checkbox_sound = ini.Get_VocType(AUDIOVISUAL, "GUICheckboxSound", (VocType)GUICheckboxSound);
		GUICheckboxSound = gui_checkbox_sound;
		VocType score_anim_sound = ini.Get_VocType(AUDIOVISUAL, "ScoreAnimSound", (VocType)ScoreAnimSound);
		ScoreAnimSound = score_anim_sound;
		VocType cheer_sound = ini.Get_VocType(AUDIOVISUAL, "CheerSound", (VocType)CheerSound);
		CheerSound = cheer_sound;
		VocType default_chrono_sound = ini.Get_VocType(AUDIOVISUAL, "DefaultChronoSound", (VocType)DefaultChronoSound);
		DefaultChronoSound = default_chrono_sound;
		VocType start_planning_mode_sound = ini.Get_VocType(AUDIOVISUAL, "StartPlanningModeSound", (VocType)StartPlanningModeSound);
		StartPlanningModeSound = start_planning_mode_sound;
		VocType end_planning_mode_sound = ini.Get_VocType(AUDIOVISUAL, "EndPlanningModeSound", (VocType)EndPlanningModeSound);
		EndPlanningModeSound = end_planning_mode_sound;
		VocType crate_money_sound = ini.Get_VocType(AUDIOVISUAL, "CrateMoneySound", (VocType)CrateMoneySound);
		CrateMoneySound = crate_money_sound;
		VocType crate_reveal_sound = ini.Get_VocType(AUDIOVISUAL, "CrateRevealSound", (VocType)CrateRevealSound);
		CrateRevealSound = crate_reveal_sound;
		VocType crate_fire_sound = ini.Get_VocType(AUDIOVISUAL, "CrateFireSound", (VocType)CrateFireSound);
		CrateFireSound = crate_fire_sound;
		VocType crate_armour_sound = ini.Get_VocType(AUDIOVISUAL, "CrateArmourSound", (VocType)CrateArmourSound);
		CrateArmourSound = crate_armour_sound;
		VocType crate_speed_sound = ini.Get_VocType(AUDIOVISUAL, "CrateSpeedSound", (VocType)CrateSpeedSound);
		CrateSpeedSound = crate_speed_sound;
		VocType crate_unit_sound = ini.Get_VocType(AUDIOVISUAL, "CrateUnitSound", (VocType)CrateUnitSound);
		CrateUnitSound = crate_unit_sound;
		VocType crate_promote_sound = ini.Get_VocType(AUDIOVISUAL, "CratePromoteSound", (VocType)CratePromoteSound);
		CratePromoteSound = crate_promote_sound;
		VocType impact_water_sound = ini.Get_VocType(AUDIOVISUAL, "ImpactWaterSound", (VocType)ImpactWaterSound);
		ImpactWaterSound = impact_water_sound;
		VocType impact_land_sound = ini.Get_VocType(AUDIOVISUAL, "ImpactLandSound", (VocType)ImpactLandSound);
		ImpactLandSound = impact_land_sound;
		VocType sinking_sound = ini.Get_VocType(AUDIOVISUAL, "SinkingSound", (VocType)SinkingSound);
		SinkingSound = sinking_sound;
		VocType chrono_in_sound = ini.Get_VocType(AUDIOVISUAL, "ChronoInSound", (VocType)ChronoInSound);
		ChronoInSound = chrono_in_sound;
		VocType chrono_out_sound = ini.Get_VocType(AUDIOVISUAL, "ChronoOutSound", (VocType)ChronoOutSound);
		ChronoOutSound = chrono_out_sound;
		VocType bomb_ticking_sound = ini.Get_VocType(AUDIOVISUAL, "BombTickingSound", (VocType)BombTickingSound);
		BombTickingSound = bomb_ticking_sound;
		VocType bomb_attach_sound = ini.Get_VocType(AUDIOVISUAL, "BombAttachSound", (VocType)BombAttachSound);
		BombAttachSound = bomb_attach_sound;
		VocType yuri_mind_control_sound = ini.Get_VocType(AUDIOVISUAL, "YuriMindControlSound", (VocType)YuriMindControlSound);
		YuriMindControlSound = yuri_mind_control_sound;
		VocType add_planning_mode_command_sound = ini.Get_VocType(AUDIOVISUAL, "AddPlanningModeCommandSound", (VocType)AddPlanningModeCommandSound);
		AddPlanningModeCommandSound = add_planning_mode_command_sound;
		VocType execute_plan_sound = ini.Get_VocType(AUDIOVISUAL, "ExecutePlanSound", (VocType)ExecutePlanSound);
		ExecutePlanSound = execute_plan_sound;
		VocType place_beacon_sound = ini.Get_VocType(AUDIOVISUAL, "PlaceBeaconSound", (VocType)PlaceBeaconSound);
		PlaceBeaconSound = place_beacon_sound;
		VocType building_garrisoned_sound = ini.Get_VocType(AUDIOVISUAL, "BuildingGarrisonedSound", (VocType)BuildingGarrisonedSound);
		BuildingGarrisonedSound = building_garrisoned_sound;
		VocType building_abandoned_sound = ini.Get_VocType(AUDIOVISUAL, "BuildingAbandonedSound", (VocType)BuildingAbandonedSound);
		BuildingAbandonedSound = building_abandoned_sound;
		VocType building_repaired_sound = ini.Get_VocType(AUDIOVISUAL, "BuildingRepairedSound", (VocType)BuildingRepairedSound);
		BuildingRepairedSound = building_repaired_sound;
		VocType base_under_attack_sound = ini.Get_VocType(AUDIOVISUAL, "BaseUnderAttackSound", (VocType)BaseUnderAttackSound);
		BaseUnderAttackSound = base_under_attack_sound;
		VocType upgrade_veteran_sound = ini.Get_VocType(AUDIOVISUAL, "UpgradeVeteranSound", (VocType)UpgradeVeteranSound);
		UpgradeVeteranSound = upgrade_veteran_sound;
		VocType upgrade_elite_sound = ini.Get_VocType(AUDIOVISUAL, "UpgradeEliteSound", (VocType)UpgradeEliteSound);
		UpgradeEliteSound = upgrade_elite_sound;
		VocType voice_ifv_repair = ini.Get_VocType(AUDIOVISUAL, "VoiceIFVRepair", (VocType)VoiceIFVRepair);
		VoiceIFVRepair = voice_ifv_repair;
		VocType slaves_free_sound = ini.Get_VocType(AUDIOVISUAL, "SlavesFreeSound", (VocType)SlavesFreeSound);
		SlavesFreeSound = slaves_free_sound;
		VocType slave_miner_deploy_sound = ini.Get_VocType(AUDIOVISUAL, "SlaveMinerDeploySound", (VocType)SlaveMinerDeploySound);
		SlaveMinerDeploySound = slave_miner_deploy_sound;
		VocType slave_miner_undeploy_sound = ini.Get_VocType(AUDIOVISUAL, "SlaveMinerUndeploySound", (VocType)SlaveMinerUndeploySound);
		SlaveMinerUndeploySound = slave_miner_undeploy_sound;
		VocType bunker_walls_up_sound = ini.Get_VocType(AUDIOVISUAL, "BunkerWallsUpSound", (VocType)BunkerWallsUpSound);
		BunkerWallsUpSound = bunker_walls_up_sound;
		VocType bunker_walls_down_sound = ini.Get_VocType(AUDIOVISUAL, "BunkerWallsDownSound", (VocType)BunkerWallsDownSound);
		BunkerWallsDownSound = bunker_walls_down_sound;
		VocType repair_bridge_sound = ini.Get_VocType(AUDIOVISUAL, "RepairBridgeSound", (VocType)RepairBridgeSound);
		RepairBridgeSound = repair_bridge_sound;
		VocType psychic_dominator_activate_sound = ini.Get_VocType(AUDIOVISUAL, "PsychicDominatorActivateSound", (VocType)PsychicDominatorActivateSound);
		PsychicDominatorActivateSound = psychic_dominator_activate_sound;
		VocType genetic_mutator_activate_sound = ini.Get_VocType(AUDIOVISUAL, "GeneticMutatorActivateSound", (VocType)GeneticMutatorActivateSound);
		GeneticMutatorActivateSound = genetic_mutator_activate_sound;
		VocType psychic_reveal_activate_sound = ini.Get_VocType(AUDIOVISUAL, "PsychicRevealActivateSound", (VocType)PsychicRevealActivateSound);
		PsychicRevealActivateSound = psychic_reveal_activate_sound;
		VocType master_mind_overload_death_sound = ini.Get_VocType(AUDIOVISUAL, "MasterMindOverloadDeathSound", (VocType)MasterMindOverloadDeathSound);
		MasterMindOverloadDeathSound = master_mind_overload_death_sound;
		VocType airstrike_abort_sound = ini.Get_VocType(AUDIOVISUAL, "AirstrikeAbortSound", (VocType)AirstrikeAbortSound);
		AirstrikeAbortSound = airstrike_abort_sound;
		VocType airstrike_attack_voice = ini.Get_VocType(AUDIOVISUAL, "AirstrikeAttackVoice", (VocType)AirstrikeAttackVoice);
		AirstrikeAttackVoice = airstrike_attack_voice;
		VocType mind_cleared_sound = ini.Get_VocType(AUDIOVISUAL, "MindClearedSound", (VocType)MindClearedSound);
		MindClearedSound = mind_cleared_sound;
		VocType enter_grinder_sound = ini.Get_VocType(AUDIOVISUAL, "EnterGrinderSound", (VocType)EnterGrinderSound);
		EnterGrinderSound = enter_grinder_sound;
		VocType leave_grinder_sound = ini.Get_VocType(AUDIOVISUAL, "LeaveGrinderSound", (VocType)LeaveGrinderSound);
		LeaveGrinderSound = leave_grinder_sound;
		VocType enter_bio_reactor_sound = ini.Get_VocType(AUDIOVISUAL, "EnterBioReactorSound", (VocType)EnterBioReactorSound);
		EnterBioReactorSound = enter_bio_reactor_sound;
		VocType leave_bio_reactor_sound = ini.Get_VocType(AUDIOVISUAL, "LeaveBioReactorSound", (VocType)LeaveBioReactorSound);
		LeaveBioReactorSound = leave_bio_reactor_sound;
		VocType activate_sound = ini.Get_VocType(AUDIOVISUAL, "ActivateSound", (VocType)ActivateSound);
		ActivateSound = activate_sound;
		VocType deactivate_sound = ini.Get_VocType(AUDIOVISUAL, "DeactivateSound", (VocType)DeactivateSound);
		DeactivateSound = deactivate_sound;
		VocType spy_plane_camera = ini.Get_VocType(AUDIOVISUAL, "SpyPlaneCamera", (VocType)SpyPlaneCamera);
		SpyPlaneCamera = spy_plane_camera;
		VocType lets_do_the_time_warp_out_again = ini.Get_VocType(AUDIOVISUAL, "LetsDoTheTimeWarpOutAgain", (VocType)LetsDoTheTimeWarpOutAgain);
		LetsDoTheTimeWarpOutAgain = lets_do_the_time_warp_out_again;
		VocType lets_do_the_time_warp_in_again = ini.Get_VocType(AUDIOVISUAL, "LetsDoTheTimeWarpInAgain", (VocType)LetsDoTheTimeWarpInAgain);
		LetsDoTheTimeWarpInAgain = lets_do_the_time_warp_in_again;
		VocType disk_laser_charge_up = ini.Get_VocType(AUDIOVISUAL, "DiskLaserChargeUp", (VocType)DiskLaserChargeUp);
		DiskLaserChargeUp = disk_laser_charge_up;
		SpyPlaneCameraFrames = ini.Get_Int(AUDIOVISUAL, "SpyPlaneCameraFrames", SpyPlaneCameraFrames);
		VocType create_unit_sound = ini.Get_VocType(AUDIOVISUAL, "CreateUnitSound", (VocType)CreateUnitSound);
		CreateUnitSound = create_unit_sound;
		VocType create_infantry_sound = ini.Get_VocType(AUDIOVISUAL, "CreateInfantrySound", (VocType)CreateInfantrySound);
		CreateInfantrySound = create_infantry_sound;
		VocType create_aircraft_sound = ini.Get_VocType(AUDIOVISUAL, "CreateAircraftSound", (VocType)CreateAircraftSound);
		CreateAircraftSound = create_aircraft_sound;
		VocType ifv_transform_sound = ini.Get_VocType(AUDIOVISUAL, "IFVTransformSound", (VocType)IFVTransformSound);
		IFVTransformSound = ifv_transform_sound;
		VocType psychic_sensor_detect_sound = ini.Get_VocType(AUDIOVISUAL, "PsychicSensorDetectSound", (VocType)PsychicSensorDetectSound);
		PsychicSensorDetectSound = psychic_sensor_detect_sound;
		VocType spy_sat_activation_sound = ini.Get_VocType(AUDIOVISUAL, "SpySatActivationSound", (VocType)SpySatActivationSound);
		SpySatActivationSound = spy_sat_activation_sound;
		VocType spy_sat_deactivation_sound = ini.Get_VocType(AUDIOVISUAL, "SpySatDeactivationSound", (VocType)SpySatDeactivationSound);
		SpySatDeactivationSound = spy_sat_deactivation_sound;
		Dig = TGet_Class(ini, AUDIOVISUAL, "Dig", Dig);
		AtmosphereEntry = TGet_Class(ini, AUDIOVISUAL, "AtmosphereEntry", AtmosphereEntry);
		VocType gate_up = ini.Get_VocType(AUDIOVISUAL, "GateUp", GateUpSound);
		GateUpSound = gate_up;
		VocType gate_down = ini.Get_VocType(AUDIOVISUAL, "GateDown", GateDownSound);
		GateDownSound = gate_down;
		IsShroudGrow = ini.Get_Bool(AUDIOVISUAL, "ShroudGrow", IsShroudGrow);
		double scroll_multiplier = ini.Get_Float(AUDIOVISUAL, "ScrollMultiplier", ScrollMultiplier);
		ScrollMultiplier = scroll_multiplier;
		ShakeScreen = ini.Get_Int(AUDIOVISUAL, "ShakeScreen", ShakeScreen);
		VocType cloak_sound = ini.Get_VocType(AUDIOVISUAL, "CloakSound", CloakSound);
		CloakSound = cloak_sound;
		VocType sell_sound = ini.Get_VocType(AUDIOVISUAL, "SellSound", SellSound);
		SellSound = sell_sound;
		VocType game_closed = ini.Get_VocType(AUDIOVISUAL, "GameClosed", GameClosed);
		GameClosed = game_closed;
		VocType incoming_message = ini.Get_VocType(AUDIOVISUAL, "IncomingMessage", IncomingMessage);
		IncomingMessage = incoming_message;
		VocType message_char_typed = ini.Get_VocType(AUDIOVISUAL, "MessageCharTyped", (VocType)MessageCharTyped);
		MessageCharTyped = message_char_typed;
		VocType system_error = ini.Get_VocType(AUDIOVISUAL, "SystemError", SystemError);
		SystemError = system_error;
		VocType options_changed = ini.Get_VocType(AUDIOVISUAL, "OptionsChanged", OptionsChanged);
		OptionsChanged = options_changed;
		VocType game_forming = ini.Get_VocType(AUDIOVISUAL, "GameForming", GameForming);
		GameForming = game_forming;
		VocType player_left = ini.Get_VocType(AUDIOVISUAL, "PlayerLeft", PlayerLeft);
		PlayerLeft = player_left;
		VocType player_joined = ini.Get_VocType(AUDIOVISUAL, "PlayerJoined", PlayerJoined);
		PlayerJoined = player_joined;
		VocType construction = ini.Get_VocType(AUDIOVISUAL, "Construction", Construction);
		Construction = construction;
		CreditTicks = ini.Get_VocType_List(ini, AUDIOVISUAL, "CreditTicks", CreditTicks);
		VocType building_die_sound = ini.Get_VocType(AUDIOVISUAL, "BuildingDieSound", (VocType)BuildingDieSound);
		BuildingDieSound = building_die_sound;
		VocType building_slam = ini.Get_VocType(AUDIOVISUAL, "BuildingSlam", BuildingSlam);
		BuildingSlam = building_slam;
		VocType radar_on = ini.Get_VocType(AUDIOVISUAL, "RadarOn", RadarOn);
		RadarOn = radar_on;
		VocType radar_off = ini.Get_VocType(AUDIOVISUAL, "RadarOff", RadarOff);
		RadarOff = radar_off;
		VocType movie_on = ini.Get_VocType(AUDIOVISUAL, "MovieOn", (VocType)MovieOn);
		MovieOn = movie_on;
		VocType movie_off = ini.Get_VocType(AUDIOVISUAL, "MovieOff", (VocType)MovieOff);
		MovieOff = movie_off;
		VocType scold_sound = ini.Get_VocType(AUDIOVISUAL, "ScoldSound", ScoldSound);
		ScoldSound = scold_sound;
		VocType tesla_charge = ini.Get_VocType(AUDIOVISUAL, "TeslaCharge", TeslaCharge);
		TeslaCharge = tesla_charge;
		VocType tesla_zap = ini.Get_VocType(AUDIOVISUAL, "TeslaZap", TeslaZap);
		TeslaZap = tesla_zap;
		VocType building_damage_sound = ini.Get_VocType(AUDIOVISUAL, "BuildingDamageSound", (VocType)BuildingDamageSound);
		BuildingDamageSound = building_damage_sound;
		VocType chute_sound = ini.Get_VocType(AUDIOVISUAL, "ChuteSound", ChuteSound);
		ChuteSound = chute_sound;
		VocType generic_click = ini.Get_VocType(AUDIOVISUAL, "GenericClick", GenericClick);
		GenericClick = generic_click;
		VocType generic_beep = ini.Get_VocType(AUDIOVISUAL, "GenericBeep", GenericBeep);
		GenericBeep = generic_beep;
		VocType building_drop = ini.Get_VocType(AUDIOVISUAL, "BuildingDrop", BuildingDrop);
		BuildingDrop = building_drop;
		VocType stop_sound = ini.Get_VocType(AUDIOVISUAL, "StopSound", StopSound);
		StopSound = stop_sound;
		VocType guard_sound = ini.Get_VocType(AUDIOVISUAL, "GuardSound", GuardSound);
		GuardSound = guard_sound;
		VocType scatter_sound = ini.Get_VocType(AUDIOVISUAL, "ScatterSound", ScatterSound);
		ScatterSound = scatter_sound;
		VocType storm_sound = ini.Get_VocType(AUDIOVISUAL, "StormSound", (VocType)StormSound);
		StormSound = storm_sound;
		LightningSounds = ini.Get_VocType_List(ini, AUDIOVISUAL, "LightningSounds", LightningSounds);
		VocType shell_button_slide_sound = ini.Get_VocType(AUDIOVISUAL, "ShellButtonSlideSound", (VocType)ShellButtonSlideSound);
		ShellButtonSlideSound = shell_button_slide_sound;
		TreeFire = TGet_TypeList<AnimTypeClass>(ini, AUDIOVISUAL, "TreeFire", TreeFire);
		OnFire = TGet_TypeList<AnimTypeClass>(ini, AUDIOVISUAL, "OnFire", OnFire);
		Smoke1 = TGet_Class(ini, AUDIOVISUAL, "Smoke", Smoke1);
		Smoke_ = TGet_Class(ini, AUDIOVISUAL, "Smoke", Smoke_);
		EliteFlashTimer = ini.Get_Int(AUDIOVISUAL, "EliteFlashTimer", EliteFlashTimer);
		SmallFire = TGet_Class(ini, AUDIOVISUAL, "SmallFire", SmallFire);
		LargeFire = TGet_Class(ini, AUDIOVISUAL, "LargeFire", LargeFire);
		IsAllyReveal = ini.Get_Bool(AUDIOVISUAL, "AllyReveal", IsAllyReveal);
		ConditionGreen = 1.0;
		double condition_red = ini.Get_Float(AUDIOVISUAL, "ConditionRed", ConditionRed);
		ConditionRed = condition_red;
		double condition_yellow = ini.Get_Float(AUDIOVISUAL, "ConditionYellow", ConditionYellow);
		ConditionYellow = condition_yellow;
		DropZoneRadius = ini.Get_Lepton(AUDIOVISUAL, "DropZoneRadius", DropZoneRadius);
		IsHealthBar = ini.Get_Bool(AUDIOVISUAL, "EnemyHealth", IsHealthBar);
		Gravity = ini.Get_Int(AUDIOVISUAL, "Gravity", Gravity);
		double idle_action_frequency = ini.Get_Float(AUDIOVISUAL, "IdleActionFrequency", RandomAnimateTime);
		RandomAnimateTime = idle_action_frequency;
		double message_delay = ini.Get_Float(AUDIOVISUAL, "MessageDelay", MessageDelay);
		MessageDelay = message_delay;
		double movie_time = ini.Get_Float(AUDIOVISUAL, "MovieTime", MovieTime);
		MovieTime = movie_time;
		IsNamed = ini.Get_Bool(AUDIOVISUAL, "NamedCivilians", IsNamed);
		double savour_delay = ini.Get_Float(AUDIOVISUAL, "SavourDelay", SavourDelay);
		SavourDelay = savour_delay;
		double shroud_rate = ini.Get_Float(AUDIOVISUAL, "ShroudRate", ShroudRate);
		ShroudRate = shroud_rate;
		double fog_rate = ini.Get_Float(AUDIOVISUAL, "FogRate", FogRate);
		FogRate = fog_rate;
		double vein_growth_rate = ini.Get_Float(AUDIOVISUAL, "VeinGrowthRate", VeinGrowthRate);
		VeinGrowthRate = vein_growth_rate;
		double ice_growth_rate = ini.Get_Float(AUDIOVISUAL, "IceGrowthRate", IceGrowthRate);
		IceGrowthRate = ice_growth_rate;
		IceSolidifyDelay = ini.Get_Int(AUDIOVISUAL, "IceSolidifyFrameTime", IceSolidifyDelay);
		IceCrackSounds.Clear();
		IceCrackSounds = ini.Get_VocType_List(ini, AUDIOVISUAL, "IceCrackSounds", IceCrackSounds);
		double ambient_change_rate = ini.Get_Float(AUDIOVISUAL, "AmbientChangeRate", AmbientLightChangeRate);
		AmbientLightChangeRate = ambient_change_rate;
		double ambient_change_step = ini.Get_Float(AUDIOVISUAL, "AmbientChangeStep", AmbientLightChangeStep);
		AmbientLightChangeStep = ambient_change_step;
		double speak_delay = ini.Get_Float(AUDIOVISUAL, "SpeakDelay", SpeakDelay);
		SpeakDelay = speak_delay;
		double timer_warning = ini.Get_Float(AUDIOVISUAL, "TimerWarning", TimerWarning);
		TimerWarning = timer_warning;
		ExtraUnitLight = (int)(NORMAL_LIGHT * ini.Get_Float(AUDIOVISUAL, "ExtraUnitLight", ExtraUnitLight / NORMAL_LIGHT));
		ExtraInfantryLight = (int)(NORMAL_LIGHT * ini.Get_Float(AUDIOVISUAL, "ExtraInfantryLight", ExtraInfantryLight / NORMAL_LIGHT));
		ExtraAircraftLight = (int)(NORMAL_LIGHT * ini.Get_Float(AUDIOVISUAL, "ExtraAircraftLight", ExtraAircraftLight / NORMAL_LIGHT));
		LocalRadarColor = ini.Get_RGBClass(AUDIOVISUAL, "LocalRadarColor", LocalRadarColor);
		LineTrailColorOverride = ini.Get_RGBClass(AUDIOVISUAL, "LineTrailColorOverride", LineTrailColorOverride);
		ChronoBeamColor = ini.Get_RGBClass(AUDIOVISUAL, "ChronoBeamColor", ChronoBeamColor);
		MagnaBeamColor = ini.Get_RGBClass(AUDIOVISUAL, "MagnaBeamColor", MagnaBeamColor);
		OreTwinkleChance = ini.Get_Int(AUDIOVISUAL, "OreTwinkleChance", OreTwinkleChance);
		LaserTargetColor = ini.Get_Int(AUDIOVISUAL, "LaserTargetColor", LaserTargetColor);
		IronCurtainColor = ini.Get_Int(AUDIOVISUAL, "IronCurtainColor", IronCurtainColor);
		BerserkColor = ini.Get_Int(AUDIOVISUAL, "BerserkColor", BerserkColor);
		ForceShieldColor = ini.Get_Int(AUDIOVISUAL, "ForceShieldColor", ForceShieldColor);
		double direct_rocking_coefficient = ini.Get_Float(AUDIOVISUAL, "DirectRockingCoefficient", DirectRockingCoefficient);
		DirectRockingCoefficient = direct_rocking_coefficient;
		double fall_back_coefficient = ini.Get_Float(AUDIOVISUAL, "FallBackCoefficient", FallBackCoefficient);
		FallBackCoefficient = fall_back_coefficient;
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0066B900
bool RulesClass::Crate_Rules(CCINIClass const & ini)
{
	static char const * CRATERULES = "CrateRules";
	if (ini.Is_Present(CRATERULES)) {
		IsFreeMCV = ini.Get_Bool(CRATERULES, "FreeMCV", IsFreeMCV);
		WoodCrateImg = TGet_Class(ini, CRATERULES, "WoodCrateImg", WoodCrateImg);
		CrateImg = TGet_Class(ini, CRATERULES, "CrateImg", CrateImg);
		WaterCrateImg = TGet_Class(ini, CRATERULES, "WaterCrateImg", WaterCrateImg);
		HealCrateSound = ini.Get_VocType(CRATERULES, "HealCrateSound", HealCrateSound);
		CrateMinimum = ini.Get_Int(CRATERULES, "CrateMinimum", CrateMinimum);
		CrateMaximum = ini.Get_Int(CRATERULES, "CrateMaximum", CrateMaximum);
		CrateRadius = ini.Get_Lepton(CRATERULES, "CrateRadius", CrateRadius);
		CrateTime = ini.Get_Float(CRATERULES, "CrateRegen", CrateTime);
		UnitCrateType = TGet_Class(ini, CRATERULES, "UnitCrateType", UnitCrateType);
		SoloCrateMoney = ini.Get_Int(CRATERULES, "SoloCrateMoney", SoloCrateMoney);
		SilverCrate = ini.Get_CrateType(CRATERULES, "SilverCrate", SilverCrate);
		WoodCrate = ini.Get_CrateType(CRATERULES, "WoodCrate", WoodCrate);
		WaterCrate = ini.Get_CrateType(CRATERULES, "WaterCrate", WaterCrate);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0066BBB0
bool RulesClass::Combat_Damage(CCINIClass const & ini)
{
	static char const * COMBATDAMAGE = "CombatDamage";
	if (ini.Is_Present(COMBATDAMAGE)) {
		AmmoCrateDamage = ini.Get_Int(COMBATDAMAGE, "AmmoCrateDamage", AmmoCrateDamage);
		IonCannonDamage = ini.Get_Int(COMBATDAMAGE, "IonCannonDamage", IonCannonDamage);
		RailgunDamageRadius = ini.Get_Int(COMBATDAMAGE, "RailgunDamageRadius", RailgunDamageRadius);
		TiberiumExplosionDamage = ini.Get_Int(COMBATDAMAGE, "TiberiumExplosionDamage", TiberiumExplosionDamage);
		TiberiumStrength = ini.Get_Int(COMBATDAMAGE, "TiberiumStrength", TiberiumStrength);
		Scorches = TGet_TypeList<SmudgeTypeClass>(ini, COMBATDAMAGE, "Scorches", Scorches);
		Scorches1 = TGet_TypeList<SmudgeTypeClass>(ini, COMBATDAMAGE, "Scorches1", Scorches1);
		Scorches2 = TGet_TypeList<SmudgeTypeClass>(ini, COMBATDAMAGE, "Scorches2", Scorches2);
		Scorches3 = TGet_TypeList<SmudgeTypeClass>(ini, COMBATDAMAGE, "Scorches3", Scorches3);
		Scorches4 = TGet_TypeList<SmudgeTypeClass>(ini, COMBATDAMAGE, "Scorches4", Scorches4);
		SplashList = TGet_TypeList<AnimTypeClass>(ini, COMBATDAMAGE, "SplashList", SplashList);
		FlameDamage = TGet_Class(ini, COMBATDAMAGE, "FlameDamage", FlameDamage);
		FlameDamage2 = TGet_Class(ini, COMBATDAMAGE, "FlameDamage2", FlameDamage2);
		C4Warhead = TGet_Class(ini, COMBATDAMAGE, "C4Warhead", C4Warhead);
		CrushWarhead = TGet_Class(ini, COMBATDAMAGE, "CrushWarhead", CrushWarhead);
		V3Warhead = TGet_Class(ini, COMBATDAMAGE, "V3Warhead", V3Warhead);
		DMislWarhead = TGet_Class(ini, COMBATDAMAGE, "DMislWarhead", DMislWarhead);
		{
			char name[128];
			WarheadTypeClass const * fallback = V3Warhead;
			V3EliteWarhead = ini.Get_String(COMBATDAMAGE, "V3EliteWarhead", "", name, sizeof(name))
				? WarheadTypeClass::Find_Or_Make(name) : fallback;
		}
		{
			char name[128];
			WarheadTypeClass const * fallback = DMislWarhead;
			DMislEliteWarhead = ini.Get_String(COMBATDAMAGE, "DMislEliteWarhead", "", name, sizeof(name))
				? WarheadTypeClass::Find_Or_Make(name) : fallback;
		}
		CMislWarhead = TGet_Class(ini, COMBATDAMAGE, "CMislWarhead", CMislWarhead);
		{
			char name[128];
			WarheadTypeClass const * fallback = CMislWarhead;
			CMislEliteWarhead = ini.Get_String(COMBATDAMAGE, "CMislEliteWarhead", "", name, sizeof(name))
				? WarheadTypeClass::Find_Or_Make(name) : fallback;
		}
		IvanWarhead = TGet_Class(ini, COMBATDAMAGE, "IvanWarhead", IvanWarhead);
		CanDetonateTimeBomb = ini.Get_Bool(COMBATDAMAGE, "CanDetonateTimeBomb", CanDetonateTimeBomb);
		CanDetonateDeathBomb = ini.Get_Bool(COMBATDAMAGE, "CanDetonateDeathBomb", CanDetonateDeathBomb);
		DeathWeapon = TGet_Class(ini, COMBATDAMAGE, "DeathWeapon", DeathWeapon);
		IvanDamage = ini.Get_Int(COMBATDAMAGE, "IvanDamage", IvanDamage);
		IvanTimedDelay = ini.Get_Int(COMBATDAMAGE, "IvanTimedDelay", IvanTimedDelay);
		BOMBCURS_SHP = (ShapeSet const *)FileSystem::LoadFile("BOMBCURS.SHP", false);
		CHRONOSK_SHP = (ShapeSet const *)FileSystem::LoadFile("CHRONOSK.SHP", false);
		IvanIconFlickerRate = ini.Get_Int(COMBATDAMAGE, "IvanIconFlickerRate", IvanIconFlickerRate);
		IronCurtainDuration = ini.Get_Int(COMBATDAMAGE, "IronCurtainDuration", IronCurtainDuration);
		PsychicRevealRadius = ini.Get_Int(COMBATDAMAGE, "PsychicRevealRadius", PsychicRevealRadius);
		OccupyDamageMultiplier = ini.Get_Float(COMBATDAMAGE, "OccupyDamageMultiplier", OccupyDamageMultiplier);
		OccupyROFMultiplier = ini.Get_Float(COMBATDAMAGE, "OccupyROFMultiplier", OccupyROFMultiplier);
		OccupyWeaponRange = ini.Get_Int(COMBATDAMAGE, "OccupyWeaponRange", OccupyWeaponRange);
		BunkerDamageMultiplier = ini.Get_Float(COMBATDAMAGE, "BunkerDamageMultiplier", BunkerDamageMultiplier);
		BunkerROFMultiplier = ini.Get_Float(COMBATDAMAGE, "BunkerROFMultiplier", BunkerROFMultiplier);
		BunkerWeaponRangeBonus = ini.Get_Int(COMBATDAMAGE, "BunkerWeaponRangeBonus", BunkerWeaponRangeBonus);
		OpenToppedDamageMultiplier = ini.Get_Float(COMBATDAMAGE, "OpenToppedDamageMultiplier", OpenToppedDamageMultiplier);
		OpenToppedRangeBonus = ini.Get_Int(COMBATDAMAGE, "OpenToppedRangeBonus", OpenToppedRangeBonus);
		OpenToppedWarpDistance = ini.Get_Int(COMBATDAMAGE, "OpenToppedWarpDistance", OpenToppedWarpDistance);
		OverloadCount = ini.Get_IntList(COMBATDAMAGE, "OverloadCount", OverloadCount);
		OverloadDamage = ini.Get_IntList(COMBATDAMAGE, "OverloadDamage", OverloadDamage);
		OverloadFrames = ini.Get_IntList(COMBATDAMAGE, "OverloadFrames", OverloadFrames);
		MindControlAttackLineFrames = ini.Get_Int(COMBATDAMAGE, "MindControlAttackLineFrames", MindControlAttackLineFrames);
		DrainAnimationType = TGet_Class(ini, COMBATDAMAGE, "DrainAnimationType", DrainAnimationType);
		DrainMoneyFrameDelay = ini.Get_Int(COMBATDAMAGE, "DrainMoneyFrameDelay", DrainMoneyFrameDelay);
		DrainMoneyAmount = ini.Get_Int(COMBATDAMAGE, "DrainMoneyAmount", DrainMoneyAmount);
		FallingDamageMultiplier = ini.Get_Float(COMBATDAMAGE, "FallingDamageMultiplier", FallingDamageMultiplier);
		CurrentStrengthDamage = ini.Get_Bool(COMBATDAMAGE, "CurrentStrengthDamage", CurrentStrengthDamage);
		ControlledAnimationType = TGet_Class(ini, COMBATDAMAGE, "ControlledAnimationType", ControlledAnimationType);
		PermaControlledAnimationType = TGet_Class(ini, COMBATDAMAGE, "PermaControlledAnimationType", PermaControlledAnimationType);
		IonCannonWarhead = TGet_Class(ini, COMBATDAMAGE, "IonCannonWarhead", IonCannonWarhead);
		DefaultLargeGreySmokeSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultLargeGreySmokeSystem", DefaultLargeGreySmokeSystem);
		DefaultSmallGreySmokeSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultSmallGreySmokeSystem", DefaultSmallGreySmokeSystem);
		DefaultSparkSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultSparkSystem", DefaultSparkSystem);
		DefaultLargeRedSmokeSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultLargeRedSmokeSystem", DefaultLargeRedSmokeSystem);
		DefaultSmallRedSmokeSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultSmallRedSmokeSystem", DefaultSmallRedSmokeSystem);
		DefaultDebrisSmokeSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultDebrisSmokeSystem", DefaultDebrisSmokeSystem);
		DefaultFireStreamSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultFireStreamSystem", DefaultFireStreamSystem);
		DefaultTestParticleSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultTestParticleSystem", DefaultTestParticleSystem);
		DefaultRepairParticleSystem = TGet_Class(ini, COMBATDAMAGE, "DefaultRepairParticleSystem", DefaultRepairParticleSystem);
		IsBerzerkAllowed = ini.Get_Bool(COMBATDAMAGE, "BerzerkAllowed", IsBerzerkAllowed);
		TurboBoost = ini.Get_Float(COMBATDAMAGE, "TurboBoost", TurboBoost);
		AtomDamage = ini.Get_Int(COMBATDAMAGE, "AtomDamage", AtomDamage);
		BallisticScatter = ini.Get_Lepton(COMBATDAMAGE, "BallisticScatter", BallisticScatter);
		BridgeStrength = ini.Get_Int(COMBATDAMAGE, "BridgeStrength", BridgeStrength);
		C4Delay = ini.Get_Float(COMBATDAMAGE, "C4Delay", C4Delay);
		CrushDistance = ini.Get_Lepton(COMBATDAMAGE, "Crush", CrushDistance);
		ExplosionSpread = ini.Get_Float(COMBATDAMAGE, "ExpSpread", ExplosionSpread);
		SupressRadius = ini.Get_Lepton(COMBATDAMAGE, "FireSupress", SupressRadius);
		HomingScatter = ini.Get_Lepton(COMBATDAMAGE, "HomingScatter", HomingScatter);
		MaxDamage = ini.Get_Int(COMBATDAMAGE, "MaxDamage", MaxDamage);
		MinDamage = ini.Get_Int(COMBATDAMAGE, "MinDamage", MinDamage);
		IsExplosiveHarvester = ini.Get_Bool(COMBATDAMAGE, "TiberiumExplosive", IsExplosiveHarvester);
		IsAutoCrush = ini.Get_Bool(COMBATDAMAGE, "PlayerAutoCrush", IsAutoCrush);
		IsSmartDefense = ini.Get_Bool(COMBATDAMAGE, "PlayerReturnFire", IsSmartDefense);
		IsScatter = ini.Get_Bool(COMBATDAMAGE, "PlayerScatter", IsScatter);
		IsTreeTarget = ini.Get_Bool(COMBATDAMAGE, "TreeTargeting", IsTreeTarget);
		Incoming = ini.Get_MPHType(COMBATDAMAGE, "Incoming", Incoming);
		CollapseChance = ini.Get_Int(COMBATDAMAGE, "CollapseChance", CollapseChance);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0066CF70
bool RulesClass::Radiation(CCINIClass const & ini)
{
	static char const * RADIATION = "Radiation";
	if (ini.Is_Present(RADIATION)) {
		RadDurationMultiple = ini.Get_Int(RADIATION, "RadDurationMultiple", RadDurationMultiple);
		RadApplicationDelay = ini.Get_Int(RADIATION, "RadApplicationDelay", RadApplicationDelay);
		RadLevelMax = ini.Get_Int(RADIATION, "RadLevelMax", RadLevelMax);
		RadLevelDelay = ini.Get_Int(RADIATION, "RadLevelDelay", RadLevelDelay);
		RadLightDelay = ini.Get_Int(RADIATION, "RadLightDelay", RadLightDelay);
		RadLevelFactor = ini.Get_Float(RADIATION, "RadLevelFactor", RadLevelFactor);
		RadLightFactor = ini.Get_Float(RADIATION, "RadLightFactor", RadLightFactor);
		RadTintFactor = ini.Get_Float(RADIATION, "RadTintFactor", RadTintFactor);
		RadColor = ini.Get_RGBClass(RADIATION, "RadColor", RadColor);
		RadSiteWarhead = TGet_Class(ini, RADIATION, "RadSiteWarhead", RadSiteWarhead);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0066D150
bool RulesClass::Elevation_Model(CCINIClass const & ini)
{
	static char const * ELEVATIONMODEL = "ElevationModel";
	if (ini.Is_Present(ELEVATIONMODEL)) {
		ElevationIncrement = ini.Get_Int(ELEVATIONMODEL, "ElevationIncrement", ElevationIncrement);
		ElevationIncrementBonus = ini.Get_Float(ELEVATIONMODEL, "ElevationIncrementBonus", ElevationIncrementBonus);
		ElevationBonusCap = ini.Get_Float(ELEVATIONMODEL, "ElevationBonusCap", ElevationBonusCap);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0066D1F0
bool RulesClass::Wall_Model(CCINIClass const & ini)
{
	static char const * WALLMODEL = "WallModel";
	if (ini.Is_Present(WALLMODEL)) {
		AlliedWallTransparency = ini.Get_Bool(WALLMODEL, "AlliedWallTransparency", AlliedWallTransparency);
		WallPenetratorThreshold = ini.Get_Float(WALLMODEL, "WallPenetratorThreshold", WallPenetratorThreshold);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0066D270
void Difficulty_Get(CCINIClass const & ini, DifficultyClass & diff, char const * section)
{
	if (ini.Is_Present(section)) {
		diff.FirepowerBias = ini.Get_Float(section, "FirePower", 1);
		diff.GroundspeedBias = ini.Get_Float(section, "Groundspeed", 1);
		diff.AirspeedBias = ini.Get_Float(section, "Airspeed", 1);
		diff.ArmorBias = ini.Get_Float(section, "Armor", 1);
		diff.ROFBias = ini.Get_Float(section, "ROF", 1);
		diff.CostBias = ini.Get_Float(section, "Cost", 1);
		diff.RepairDelay = ini.Get_Float(section, "RepairDelay", .02);
		diff.BuildDelay = ini.Get_Float(section, "BuildDelay", .03);
		diff.IsBuildSlowdown = ini.Get_Bool(section, "BuildSlowdown", false);
		diff.BuildSpeedBias = ini.Get_Float(section, "BuildTime", 1);
		diff.IsWallDestroyer = ini.Get_Bool(section, "DestroyWalls", true);
		diff.IsContentScan = ini.Get_Bool(section, "ContentScan", false);
	}
}

// FUNCTION: GAMEMD 0x0066D3A0
bool RulesClass::Color_Schemes(CCINIClass const & ini)
{
	static char const * COLORS = "Colors";
	if (ini.Is_Present(COLORS)) {
		int count = ini.Entry_Count(COLORS);
		for (int i = 0; i < count; i++) {
			char const * name = ini.Get_Entry(COLORS, i);
			HSVClass hsv = ini.Get_HSVClass(COLORS, name, HSVClass(0, 0, 0));
			SchemeLibrary_Add(name, hsv);
			ColorScheme::Find_Or_Make(name, hsv, SchemePalette, GamePalette, 1);
			ColorScheme::Find_Or_Make(name, hsv, SchemePalette, GamePalette, 0x35);
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0066D480
bool RulesClass::Read_ColorAdd(CCINIClass const & ini)
{
	static char const * COLORADD = "ColorAdd";
	if (ini.Is_Present(COLORADD)) {
		int count = ini.Entry_Count(COLORADD);
		for (int index = 0; index < count; index++) {
			RGBClass color;
			char const * key = ini.Get_Entry(COLORADD, index);
			color = ini.Get_RGBClass(COLORADD, key, RGBClass(0, 0, 0));
			ColorAdd[index] = color;
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x0066D530
bool RulesClass::General(CCINIClass const & ini)
{
	static char const * const GENERAL = "General";
	if (ini.Is_Present(GENERAL)) {
		DamageFireTypes = TGet_TypeList<AnimTypeClass>(ini, GENERAL, "DamageFireTypes", DamageFireTypes);
		OreTwinkle = TGet_Class(ini, GENERAL, "OreTwinkle", OreTwinkle);
		BarrelExplode = TGet_Class(ini, GENERAL, "BarrelExplode", BarrelExplode);
		BarrelDebris = TGet_TypeList<VoxelAnimTypeClass>(ini, GENERAL, "BarrelDebris", BarrelDebris);
		BarrelParticle = TGet_Class(ini, GENERAL, "BarrelParticle", BarrelParticle);
		NukeTakeOff = TGet_Class(ini, GENERAL, "NukeTakeOff", NukeTakeOff);
		Wake = TGet_Class(ini, GENERAL, "Wake", Wake);
		DropPod = TGet_TypeList<AnimTypeClass>(ini, GENERAL, "DropPod", DropPod);
		DeadBodies = TGet_TypeList<AnimTypeClass>(ini, GENERAL, "DeadBodies", DeadBodies);
		MetallicDebris = TGet_TypeList<AnimTypeClass>(ini, GENERAL, "MetallicDebris", MetallicDebris);
		BridgeExplosions = TGet_TypeList<AnimTypeClass>(ini, GENERAL, "BridgeExplosions", BridgeExplosions);
		IonBlast = TGet_Class(ini, GENERAL, "IonBlast", IonBlast);
		IonBeam = TGet_Class(ini, GENERAL, "IonBeam", IonBeam);
		WeatherConClouds = TGet_TypeList<AnimTypeClass>(ini, GENERAL, "WeatherConClouds", WeatherConClouds);
		WeatherConBolts = TGet_TypeList<AnimTypeClass>(ini, GENERAL, "WeatherConBolts", WeatherConBolts);
		WeatherConBoltExplosion = TGet_Class(ini, GENERAL, "WeatherConBoltExplosion", WeatherConBoltExplosion);
		DominatorWarhead = TGet_Class(ini, GENERAL, "DominatorWarhead", DominatorWarhead);
		DominatorFirstAnim = TGet_Class(ini, GENERAL, "DominatorFirstAnim", DominatorFirstAnim);
		DominatorSecondAnim = TGet_Class(ini, GENERAL, "DominatorSecondAnim", DominatorSecondAnim);
		DominatorFireAtPercentage = ini.Get_Int(GENERAL, "DominatorFireAtPercentage", DominatorFireAtPercentage);
		DominatorCaptureRange = ini.Get_Int(GENERAL, "DominatorCaptureRange", DominatorCaptureRange);
		DominatorDamage = ini.Get_Int(GENERAL, "DominatorDamage", DominatorDamage);
		ChronoPlacement = TGet_Class(ini, GENERAL, "ChronoPlacement", ChronoPlacement);
		ChronoBeam = TGet_Class(ini, GENERAL, "ChronoBeam", ChronoBeam);
		ChronoBlast = TGet_Class(ini, GENERAL, "ChronoBlast", ChronoBlast);
		ChronoBlastDest = TGet_Class(ini, GENERAL, "ChronoBlastDest", ChronoBlastDest);
		WarpIn = TGet_Class(ini, GENERAL, "WarpIn", WarpIn);
		WarpOut = TGet_Class(ini, GENERAL, "WarpOut", WarpOut);
		WarpAway = TGet_Class(ini, GENERAL, "WarpAway", WarpAway);
		IronCurtainInvokeAnim = TGet_Class(ini, GENERAL, "IronCurtainInvokeAnim", IronCurtainInvokeAnim);
		ForceShieldInvokeAnim = TGet_Class(ini, GENERAL, "ForceShieldInvokeAnim", ForceShieldInvokeAnim);
		WeaponNullifyAnim = TGet_Class(ini, GENERAL, "WeaponNullifyAnim", WeaponNullifyAnim);
		ChronoSparkle1 = TGet_Class(ini, GENERAL, "ChronoSparkle1", ChronoSparkle1);
		InfantryExplode = TGet_Class(ini, GENERAL, "InfantryExplode", InfantryExplode);
		FlamingInfantry = TGet_Class(ini, GENERAL, "FlamingInfantry", FlamingInfantry);
		InfantryHeadPop = TGet_Class(ini, GENERAL, "InfantryHeadPop", InfantryHeadPop);
		InfantryNuked = TGet_Class(ini, GENERAL, "InfantryNuked", InfantryNuked);
		InfantryVirus = TGet_Class(ini, GENERAL, "InfantryVirus", InfantryVirus);
		InfantryBrute = TGet_Class(ini, GENERAL, "InfantryBrute", InfantryBrute);
		InfantryMutate = TGet_Class(ini, GENERAL, "InfantryMutate", InfantryMutate);
		Behind = TGet_Class(ini, GENERAL, "Behind", Behind);
		MoveFlash = TGet_Class(ini, GENERAL, "MoveFlash", MoveFlash);
		Parachute = TGet_Class(ini, GENERAL, "Parachute", Parachute);
		BombParachute = TGet_Class(ini, GENERAL, "BombParachute", BombParachute);
		FlareAnim = TGet_Class(ini, GENERAL, "DropZoneAnim", FlareAnim);
		EMPulseSparkles = TGet_Class(ini, GENERAL, "EMPulseSparkles", EMPulseSparkles);
		LargeVisceroid = TGet_Class(ini, GENERAL, "LargeVisceroid", LargeVisceroid);
		SmallVisceroid = TGet_Class(ini, GENERAL, "SmallVisceroid", SmallVisceroid);

		TiberiumHeal = ini.Get_Float(GENERAL, "TiberiumHeal", TiberiumHeal);
		SelfHealInfantryFrames = ini.Get_Int(GENERAL, "SelfHealInfantryFrames", SelfHealInfantryFrames);
		SelfHealInfantryAmount = ini.Get_Int(GENERAL, "SelfHealInfantryAmount", SelfHealInfantryAmount);
		SelfHealUnitFrames = ini.Get_Int(GENERAL, "SelfHealUnitFrames", SelfHealUnitFrames);
		SelfHealUnitAmount = ini.Get_Int(GENERAL, "SelfHealUnitAmount", SelfHealUnitAmount);

		PrerequisitePower = ini.Get_BuildingType_List(ini, GENERAL, "PrerequisitePower", PrerequisitePower);
		PrerequisiteFactory = ini.Get_BuildingType_List(ini, GENERAL, "PrerequisiteFactory", PrerequisiteFactory);
		{
			TypeList<int> const & current = PrerequisiteBarracks;
			PrerequisiteBarracks = ini.Get_BuildingType_List(ini, GENERAL, "PrerequisiteBarracks", current);
		}
		PrerequisiteRadar = ini.Get_BuildingType_List(ini, GENERAL, "PrerequisiteRadar", PrerequisiteRadar);
		PrerequisiteTech = ini.Get_BuildingType_List(ini, GENERAL, "PrerequisiteTech", PrerequisiteTech);
		PrerequisiteProc = ini.Get_BuildingType_List(ini, GENERAL, "PrerequisiteProc", PrerequisiteProc);

		ZoomInFactor = ini.Get_Float(GENERAL, "ZoomInFactor", ZoomInFactor);
		IsRevealByHeight = ini.Get_Bool(GENERAL, "RevealByHeight", IsRevealByHeight);
		IsShroudedSubteranneanMovesAllowed = ini.Get_Bool(GENERAL, "AllowShroudedSubteranneanMoves", IsShroudedSubteranneanMovesAllowed);
		AircraftFogReveal = ini.Get_Int(GENERAL, "AircraftFogReveal", AircraftFogReveal);
		MinLowPowerProductionSpeed = ini.Get_Float(GENERAL, "MinLowPowerProductionSpeed", MinLowPowerProductionSpeed);
		MaxLowPowerProductionSpeed = ini.Get_Float(GENERAL, "MaxLowPowerProductionSpeed", MaxLowPowerProductionSpeed);
		LowPowerPenaltyModifier = ini.Get_Float(GENERAL, "LowPowerPenaltyModifier", LowPowerPenaltyModifier);
		MultipleFactory = ini.Get_Float(GENERAL, "MultipleFactory", MultipleFactory);
		MaximumCheerRate = ini.Get_Int(GENERAL, "MaximumCheerRate", MaximumCheerRate);
		TreeFlammability = ini.Get_Float(GENERAL, "TreeFlammability", TreeFlammability);
		MissileROTVar = ini.Get_Float(GENERAL, "MissileROTVar", MissileROTVar);
		MissileSafetyAltitude = ini.Get_Int(GENERAL, "MissileSafetyAltitude", MissileSafetyAltitude);
		MissileSpeedVar = ini.Get_Float(GENERAL, "MissileSpeedVar", MissileSpeedVar);
		DropPodWeapon = TGet_Class(ini, GENERAL, "DropPodWeapon", DropPodWeapon);
		DropPodHeight = ini.Get_Int(GENERAL, "DropPodHeight", DropPodHeight);
		DropPodSpeed = ini.Get_Int(GENERAL, "DropPodSpeed", DropPodSpeed);

		DropPodAngle = ini.Get_Float(GENERAL, "DropPodAngle", DropPodAngle);
		DropPodAngle = MIN(DropPodAngle, DEG_TO_RAD(67.5));
		DropPodAngle = MAX(DropPodAngle, DEG_TO_RAD(22.5));
		CrewEscape = ini.Get_Float(GENERAL, "CrewEscape", CrewEscape);
		TunnelSpeed = ini.Get_Float(GENERAL, "TunnelSpeed", TunnelSpeed);
		HoverDampen = ini.Get_Float(GENERAL, "HoverDampen", HoverDampen);
		HoverBob = ini.Get_Float(GENERAL, "HoverBob", HoverBob);
		HoverHeight = ini.Get_Int(GENERAL, "HoverHeight", HoverHeight);
		HoverBoost = ini.Get_Float(GENERAL, "HoverBoost", HoverBoost);
		HoverAcceleration = ini.Get_Float(GENERAL, "HoverAcceleration", HoverAcceleration);
		HoverBrake = ini.Get_Float(GENERAL, "HoverBrake", HoverBrake);
		VeteranRatio = ini.Get_Float(GENERAL, "VeteranRatio", VeteranRatio);
		VeteranCombat = ini.Get_Float(GENERAL, "VeteranCombat", VeteranCombat);
		VeteranSpeed = ini.Get_Float(GENERAL, "VeteranSpeed", VeteranSpeed);
		VeteranSight = ini.Get_Float(GENERAL, "VeteranSight", VeteranSight);
		VeteranArmor = ini.Get_Float(GENERAL, "VeteranArmor", VeteranArmor);
		VeteranROF = ini.Get_Float(GENERAL, "VeteranROF", VeteranROF);
		VeteranCap = ini.Get_Float(GENERAL, "VeteranCap", VeteranCap);

		ExplosiveVoxelDebris = TGet_TypeList<VoxelAnimTypeClass>(ini, GENERAL, "ExplosiveVoxelDebris", ExplosiveVoxelDebris);
		BridgeVoxelMax = ini.Get_Int(GENERAL, "BridgeVoxelMax", BridgeVoxelMax);
		TireVoxelDebris = TGet_Class(ini, GENERAL, "TireVoxelDebris", TireVoxelDebris);
		ScrapVoxelDebris = TGet_Class(ini, GENERAL, "ScrapVoxelDebris", ScrapVoxelDebris);
		CloakingStages = ini.Get_Int(GENERAL, "CloakingStages", CloakingStages);
		ShipSinkingWeight = ini.Get_Float(GENERAL, "ShipSinkingWeight", ShipSinkingWeight);
		IceCrackingWeight = ini.Get_Float(GENERAL, "IceCrackingWeight", IceCrackingWeight);
		IceBreakingWeight = ini.Get_Float(GENERAL, "IceBreakingWeight", IceBreakingWeight);
		CliffBackImpassability = ini.Get_Int(GENERAL, "CliffBackImpassability", CliffBackImpassability);
		PlacementDelay = ini.Get_Float(GENERAL, "PlacementDelay", PlacementDelay);
		TrackedUphill = ini.Get_Float(GENERAL, "TrackedUphill", TrackedUphill);
		TrackedDownhill = ini.Get_Float(GENERAL, "TrackedDownhill", TrackedDownhill);
		WheeledUphill = ini.Get_Float(GENERAL, "WheeledUphill", WheeledUphill);
		WheeledDownhill = ini.Get_Float(GENERAL, "WheeledDownhill", WheeledDownhill);
		WindDirection = (FacingType)ini.Get_Int(GENERAL, "WindDirection", WindDirection);
		CameraRange = ini.Get_Lepton(GENERAL, "CameraRange", CameraRange);
		FlightLevel = ini.Get_Int(GENERAL, "FlightLevel", FlightLevel);
		ParachuteMaxFallRate = ini.Get_Int(GENERAL, "ParachuteMaxFallRate", ParachuteMaxFallRate);
		NoParachuteMaxFallRate = ini.Get_Int(GENERAL, "NoParachuteMaxFallRate", NoParachuteMaxFallRate);

		RepairBay = TGet_TypeList<BuildingTypeClass>(ini, GENERAL, "RepairBay", RepairBay);
		GDIGateOne = TGet_Class(ini, GENERAL, "GDIGateOne", GDIGateOne);
		GDIGateTwo = TGet_Class(ini, GENERAL, "GDIGateTwo", GDIGateTwo);
		NodGateOne = TGet_Class(ini, GENERAL, "NodGateOne", NodGateOne);
		NodGateTwo = TGet_Class(ini, GENERAL, "NodGateTwo", NodGateTwo);
		WallTower = TGet_Class(ini, GENERAL, "WallTower", WallTower);
		Shipyard = TGet_TypeList<BuildingTypeClass>(ini, GENERAL, "Shipyard", Shipyard);
		GDIPowerPlant = TGet_Class(ini, GENERAL, "GDIPowerPlant", GDIPowerPlant);
		NodRegularPower = TGet_Class(ini, GENERAL, "NodRegularPower", NodRegularPower);
		NodAdvancedPower = TGet_Class(ini, GENERAL, "NodAdvancedPower", NodAdvancedPower);
		ThirdPowerPlant = TGet_Class(ini, GENERAL, "ThirdPowerPlant", ThirdPowerPlant);
		PrerequisiteProcAlternate = TGet_Class(ini, GENERAL, "PrerequisiteProcAlternate", PrerequisiteProcAlternate);

		BaseUnit = TGet_TypeList<UnitTypeClass>(ini, GENERAL, "BaseUnit", BaseUnit);
		HarvesterUnit = TGet_TypeList<UnitTypeClass>(ini, GENERAL, "HarvesterUnit", HarvesterUnit);
		PadAircraft = TGet_TypeList<AircraftTypeClass>(ini, GENERAL, "PadAircraft", PadAircraft);
		Paratrooper = TGet_Class(ini, GENERAL, "Paratrooper", Paratrooper);

		SecretInfantry = TGet_TypeList<InfantryTypeClass>(ini, GENERAL, "SecretInfantry", SecretInfantry);
		SecretUnits = TGet_TypeList<UnitTypeClass>(ini, GENERAL, "SecretUnits", SecretUnits);
		SecretBuildings = TGet_TypeList<BuildingTypeClass>(ini, GENERAL, "SecretBuildings", SecretBuildings);
		SecretSum = SecretInfantry.Count() + SecretUnits.Count() + SecretBuildings.Count();
		ChronoDelay = ini.Get_Int(GENERAL, "ChronoDelay", ChronoDelay);
		ChronoReinfDelay = ini.Get_Int(GENERAL, "ChronoReinfDelay", ChronoReinfDelay);
		ChronoDistanceFactor = ini.Get_Int(GENERAL, "ChronoDistanceFactor", ChronoDistanceFactor);
		ChronoTrigger = ini.Get_Bool(GENERAL, "ChronoTrigger", ChronoTrigger);
		ChronoMinimumDelay = ini.Get_Int(GENERAL, "ChronoMinimumDelay", ChronoMinimumDelay);
		ChronoRangeMinimum = ini.Get_Int(GENERAL, "ChronoRangeMinimum", ChronoRangeMinimum);
		AlliedDisguise = TGet_Class(ini, GENERAL, "AlliedDisguise", AlliedDisguise);
		SovietDisguise = TGet_Class(ini, GENERAL, "SovietDisguise", SovietDisguise);
		ThirdDisguise = TGet_Class(ini, GENERAL, "ThirdDisguise", ThirdDisguise);
		SpyPowerBlackout = ini.Get_Int(GENERAL, "SpyPowerBlackout", SpyPowerBlackout);
		SpyMoneyStealPercent = ini.Get_Float(GENERAL, "SpyMoneyStealPercent", SpyMoneyStealPercent);
		AttackCursorOnDisguise = ini.Get_Bool(GENERAL, "AttackCursorOnDisguise", AttackCursorOnDisguise);
		PurifierBonus = ini.Get_Float(GENERAL, "PurifierBonus", PurifierBonus);
		Engineer = TGet_Class(ini, GENERAL, "Engineer", Engineer);
		Technician = TGet_Class(ini, GENERAL, "Technician", Technician);
		Pilot = TGet_Class(ini, GENERAL, "Pilot", Pilot);
		AlliedCrew = TGet_Class(ini, GENERAL, "AlliedCrew", AlliedCrew);
		SovietCrew = TGet_Class(ini, GENERAL, "SovietCrew", SovietCrew);
		ThirdCrew = TGet_Class(ini, GENERAL, "ThirdCrew", ThirdCrew);
		IsCurleyShuffle = ini.Get_Bool(GENERAL, "CurleyShuffle", IsCurleyShuffle);
		IsFineDifficulty = ini.Get_Bool(GENERAL, "FineDiffControl", IsFineDifficulty);
		TeamDelays = ini.Get_IntList(GENERAL, "TeamDelays", TeamDelays);
		AIHateDelays = ini.Get_IntList(GENERAL, "AIHateDelays", AIHateDelays);
		AIAlternateProductionCreditCutoff = ini.Get_Int(GENERAL, "AIAlternateProductionCreditCutoff", AIAlternateProductionCreditCutoff);
		AIUseTurbineUpgradeChance = ini.Get_Float(GENERAL, "AIUseTurbineUpgradeProbability", AIUseTurbineUpgradeChance);
		NodAIBuildsWalls = ini.Get_Bool(GENERAL, "NodAIBuildsWalls", NodAIBuildsWalls);
		AIBuildsWalls = ini.Get_Bool(GENERAL, "AIBuildsWalls", AIBuildsWalls);
		FillEarliestTeamProbability = ini.Get_IntList(GENERAL, "FillEarliestTeamProbability", FillEarliestTeamProbability);
		MinimumAIDefensiveTeams = ini.Get_IntList(GENERAL, "MinimumAIDefensiveTeams", MinimumAIDefensiveTeams);
		MaximumAIDefensiveTeams = ini.Get_IntList(GENERAL, "MaximumAIDefensiveTeams", MaximumAIDefensiveTeams);
		TotalAITeamCap = ini.Get_IntList(GENERAL, "TotalAITeamCap", TotalAITeamCap);
		UseMinDefenseRule = ini.Get_Bool(GENERAL, "UseMinDefenseRule", UseMinDefenseRule);
		DissolveUnfilledTeamDelay = ini.Get_Int(GENERAL, "DissolveUnfilledTeamDelay", DissolveUnfilledTeamDelay);
		AISafeDistance = ini.Get_Int(GENERAL, "AISafeDistance", AISafeDistance);
		AIMinorSuperReadyPercent = ini.Get_Float(GENERAL, "AIMinorSuperReadyPercent", AIMinorSuperReadyPercent);
		HarvesterTooFarDistance = ini.Get_Int(GENERAL, "HarvesterTooFarDistance", HarvesterTooFarDistance);
		ChronoHarvTooFarDistance = ini.Get_Int(GENERAL, "ChronoHarvTooFarDistance", ChronoHarvTooFarDistance);
		AlliedBaseDefenseCounts = ini.Get_IntList(GENERAL, "AlliedBaseDefenseCounts", AlliedBaseDefenseCounts);
		SovietBaseDefenseCounts = ini.Get_IntList(GENERAL, "SovietBaseDefenseCounts", SovietBaseDefenseCounts);
		ThirdBaseDefenseCounts = ini.Get_IntList(GENERAL, "ThirdBaseDefenseCounts", ThirdBaseDefenseCounts);
		AIPickWallDefensePercent = ini.Get_IntList(GENERAL, "AIPickWallDefensePercent", AIPickWallDefensePercent);
		AIRestrictReplaceTime = ini.Get_Int(GENERAL, "AIRestrictReplaceTime", AIRestrictReplaceTime);
		ThreatPerOccupant = ini.Get_Int(GENERAL, "ThreatPerOccupant", ThreatPerOccupant);
		ApproachTargetResetMultiplier = ini.Get_Int(GENERAL, "ApproachTargetResetMultiplier", ApproachTargetResetMultiplier);
		CampaignMoneyDeltaEasy = ini.Get_Int(GENERAL, "CampaignMoneyDeltaEasy", CampaignMoneyDeltaEasy);
		CampaignMoneyDeltaHard = ini.Get_Int(GENERAL, "CampaignMoneyDeltaHard", CampaignMoneyDeltaHard);
		GuardAreaTargetingDelay = ini.Get_Int(GENERAL, "GuardAreaTargetingDelay", GuardAreaTargetingDelay);
		NormalTargetingDelay = ini.Get_Int(GENERAL, "NormalTargetingDelay", NormalTargetingDelay);
		AINavalYardAdjacency = ini.Get_Int(GENERAL, "AINavalYardAdjacency", AINavalYardAdjacency);
		DisabledDisguiseDetectionPercent = ini.Get_IntList(GENERAL, "DisabledDisguiseDetectionPercent", DisabledDisguiseDetectionPercent);
		AIAutoDeployFrameDelay = ini.Get_IntList(GENERAL, "AIAutoDeployFrameDelay", AIAutoDeployFrameDelay);
		MaximumBuildingPlacementFailures = ini.Get_Int(GENERAL, "MaximumBuildingPlacementFailures", MaximumBuildingPlacementFailures);
		TiberiumShortScan = ini.Get_Lepton(GENERAL, "TiberiumShortScan", TiberiumShortScan);
		TiberiumLongScan = ini.Get_Lepton(GENERAL, "TiberiumLongScan", TiberiumLongScan);
		SlaveMinerShortScan = ini.Get_Lepton(GENERAL, "SlaveMinerShortScan", SlaveMinerShortScan);
		SlaveMinerSlaveScan = ini.Get_Lepton(GENERAL, "SlaveMinerSlaveScan", SlaveMinerSlaveScan);
		SlaveMinerLongScan = ini.Get_Lepton(GENERAL, "SlaveMinerLongScan", SlaveMinerLongScan);
		SlaveMinerScanCorrection = ini.Get_Lepton(GENERAL, "SlaveMinerScanCorrection", SlaveMinerScanCorrection);
		SlaveMinerKickFrameDelay = ini.Get_Int(GENERAL, "SlaveMinerKickFrameDelay", SlaveMinerKickFrameDelay);
		AISuperDefenseProbability = ini.Get_IntList(GENERAL, "AISuperDefenseProbability", AISuperDefenseProbability);
		AISuperDefenseFrames = ini.Get_Int(GENERAL, "AISuperDefenseFrames", AISuperDefenseFrames);
		AISuperDefenseDistance = ini.Get_Lepton(GENERAL, "AISuperDefenseDistance", AISuperDefenseDistance);
		AICaptureNormal = ini.Get_IntList(GENERAL, "AICaptureNormal", AICaptureNormal);
		AICaptureWounded = ini.Get_IntList(GENERAL, "AICaptureWounded", AICaptureWounded);
		AICaptureLowPower = ini.Get_IntList(GENERAL, "AICaptureLowPower", AICaptureLowPower);
		AICaptureLowMoney = ini.Get_IntList(GENERAL, "AICaptureLowMoney", AICaptureLowMoney);
		AICaptureLowMoneyMark = ini.Get_Int(GENERAL, "AICaptureLowMoneyMark", AICaptureLowMoneyMark);
		AICaptureWoundedMark = ini.Get_Float(GENERAL, "AICaptureWoundedMark", AICaptureWoundedMark);
		MultiplayerAICreditMultipliers = ini.Get_IntList(GENERAL, "MultiplayerAICM", MultiplayerAICreditMultipliers);
		AIVirtualPurifiers = ini.Get_IntList(GENERAL, "AIVirtualPurifiers", AIVirtualPurifiers);
		AISlaveMinerNumber = ini.Get_IntList(GENERAL, "AISlaveMinerNumber", AISlaveMinerNumber);
		HarvestersPerRefinery = ini.Get_IntList(GENERAL, "HarvestersPerRefinery", HarvestersPerRefinery);
		AIExtraRefineries = ini.Get_IntList(GENERAL, "AIExtraRefineries", AIExtraRefineries);

		AmerParaDropInf = TGet_TypeList<InfantryTypeClass>(ini, GENERAL, "AmerParaDropInf", AmerParaDropInf);
		AmerParaDropNum = ini.Get_IntList(GENERAL, "AmerParaDropNum", AmerParaDropNum);
		AllyParaDropInf = TGet_TypeList<InfantryTypeClass>(ini, GENERAL, "AllyParaDropInf", AllyParaDropInf);
		AllyParaDropNum = ini.Get_IntList(GENERAL, "AllyParaDropNum", AllyParaDropNum);
		SovParaDropInf = TGet_TypeList<InfantryTypeClass>(ini, GENERAL, "SovParaDropInf", SovParaDropInf);
		SovParaDropNum = ini.Get_IntList(GENERAL, "SovParaDropNum", SovParaDropNum);
		YuriParaDropInf = TGet_TypeList<InfantryTypeClass>(ini, GENERAL, "YuriParaDropInf", YuriParaDropInf);
		YuriParaDropNum = ini.Get_IntList(GENERAL, "YuriParaDropNum", YuriParaDropNum);
		AnimToInfantry = TGet_TypeList<InfantryTypeClass>(ini, GENERAL, "AnimToInfantry", AnimToInfantry);
		AIIonCannonConYardValue = ini.Get_IntList(GENERAL, "AIIonCannonConYardValue", AIIonCannonConYardValue);
		AIIonCannonWarFactoryValue = ini.Get_IntList(GENERAL, "AIIonCannonWarFactoryValue", AIIonCannonWarFactoryValue);
		AIIonCannonPowerValue = ini.Get_IntList(GENERAL, "AIIonCannonPowerValue", AIIonCannonPowerValue);
		AIIonCannonTechCenterValue = ini.Get_IntList(GENERAL, "AIIonCannonTechCenterValue", AIIonCannonTechCenterValue);
		AIIonCannonEngineerValue = ini.Get_IntList(GENERAL, "AIIonCannonEngineerValue", AIIonCannonEngineerValue);
		AIIonCannonThiefValue = ini.Get_IntList(GENERAL, "AIIonCannonThiefValue", AIIonCannonThiefValue);
		AIIonCannonHarvesterValue = ini.Get_IntList(GENERAL, "AIIonCannonHarvesterValue", AIIonCannonHarvesterValue);
		AIIonCannonMCVValue = ini.Get_IntList(GENERAL, "AIIonCannonMCVValue", AIIonCannonMCVValue);
		AIIonCannonAPCValue = ini.Get_IntList(GENERAL, "AIIonCannonAPCValue", AIIonCannonAPCValue);
		AIIonCannonBaseDefenseValue = ini.Get_IntList(GENERAL, "AIIonCannonBaseDefenseValue", AIIonCannonBaseDefenseValue);
		AIIonCannonPlugValue = ini.Get_IntList(GENERAL, "AIIonCannonPlugValue", AIIonCannonPlugValue);
		AIIonCannonHelipadValue = ini.Get_IntList(GENERAL, "AIIonCannonHelipadValue", AIIonCannonHelipadValue);
		AIIonCannonTempleValue = ini.Get_IntList(GENERAL, "AIIonCannonTempleValue", AIIonCannonTempleValue);
		CloakDelay = ini.Get_Float(GENERAL, "CloakDelay", CloakDelay);
		GameSpeedBias = ini.Get_Float(GENERAL, "GameSpeedBias", GameSpeedBias);
		NervousBias = ini.Get_Float(GENERAL, "BaseBias", NervousBias);
		IsSeparate = ini.Get_Bool(GENERAL, "SeparateAircraft", IsSeparate);
		BaseDefenseDelay = ini.Get_Float(GENERAL, "BaseDefenseDelay", BaseDefenseDelay);
		SuspendPriority = ini.Get_Int(GENERAL, "SuspendPriority", SuspendPriority);
		SuspendDelay = ini.Get_Float(GENERAL, "SuspendDelay", SuspendDelay);
		SurvivorFraction = ini.Get_Float(GENERAL, "SurvivorRate", SurvivorFraction);
		AlliedSurvivorDivisor = ini.Get_Int(GENERAL, "AlliedSurvivorDivisor", AlliedSurvivorDivisor);
		SovietSurvivorDivisor = ini.Get_Int(GENERAL, "SovietSurvivorDivisor", SovietSurvivorDivisor);
		ThirdSurvivorDivisor = ini.Get_Int(GENERAL, "ThirdSurvivorDivisor", ThirdSurvivorDivisor);
		ReloadRate = ini.Get_Float(GENERAL, "ReloadRate", ReloadRate);
		BuildupTime = ini.Get_Float(GENERAL, "BuildupTime", BuildupTime);
		HarvesterDumpRate = ini.Get_Float(GENERAL, "HarvesterDumpRate", HarvesterDumpRate);
		HarvesterLoadRate = ini.Get_Int(GENERAL, "HarvesterLoadRate", HarvesterLoadRate);
		BuildSpeedBias = ini.Get_Float(GENERAL, "BuildSpeed", BuildSpeedBias);
		DamageDelay = ini.Get_Float(GENERAL, "DamageDelay", DamageDelay);
		GrowthRate = ini.Get_Float(GENERAL, "GrowthRate", GrowthRate);
		RefundPercent = ini.Get_Float(GENERAL, "RefundPercent", RefundPercent);
		RepairPercent = ini.Get_Float(GENERAL, "RepairPercent", RepairPercent);
		RepairStep = ini.Get_Int(GENERAL, "RepairStep", RepairStep);
		IRepairStep = ini.Get_Int(GENERAL, "IRepairStep", IRepairStep);
		RepairRate = ini.Get_Float(GENERAL, "RepairRate", RepairRate);
		URepairRate = ini.Get_Float(GENERAL, "URepairRate", URepairRate);
		IRepairRate = ini.Get_Float(GENERAL, "IRepairRate", IRepairRate);
		StrayDistance = ini.Get_Lepton(GENERAL, "Stray", StrayDistance);
		RelaxedStray = ini.Get_Lepton(GENERAL, "RelaxedStray", RelaxedStray);
		GuardModeStray = ini.Get_Lepton(GENERAL, "GuardModeStray", GuardModeStray);
		CloseEnoughDistance = ini.Get_Lepton(GENERAL, "CloseEnough", CloseEnoughDistance);
		IsBlendedFog = ini.Get_Bool(GENERAL, "BlendedFog", IsBlendedFog);
		AttackingAircraftSightRange = ini.Get_Int(GENERAL, "AttackingAircraftSightRange", AttackingAircraftSightRange);
		LeptonsPerSightIncrease = ini.Get_Int(GENERAL, "LeptonsPerSightIncrease", LeptonsPerSightIncrease);
		TiberiumTransmogrify = ini.Get_Int(GENERAL, "TiberiumTransmogrify", TiberiumTransmogrify);
		LightningDeferment = ini.Get_Int(GENERAL, "LightningDeferment", LightningDeferment);
		LightningDamage = ini.Get_Int(GENERAL, "LightningDamage", LightningDamage);
		LightningStormDuration = ini.Get_Int(GENERAL, "LightningStormDuration", LightningStormDuration);
		LightningHitDelay = ini.Get_Int(GENERAL, "LightningHitDelay", LightningHitDelay);
		LightningScatterDelay = ini.Get_Int(GENERAL, "LightningScatterDelay", LightningScatterDelay);
		LightningCellSpread = ini.Get_Int(GENERAL, "LightningCellSpread", LightningCellSpread);
		LightningSeparation = ini.Get_Int(GENERAL, "LightningSeparation", LightningSeparation);
		LightningWarhead = TGet_Class(ini, GENERAL, "LightningWarhead", LightningWarhead);
		LightningPrintText = ini.Get_Bool(GENERAL, "LightningPrintText", LightningPrintText);
		ForceShieldRadius = ini.Get_Int(GENERAL, "ForceShieldRadius", ForceShieldRadius);
		ForceShieldDuration = ini.Get_Int(GENERAL, "ForceShieldDuration", ForceShieldDuration);
		ForceShieldBlackoutDuration = ini.Get_Int(GENERAL, "ForceShieldBlackoutDuration", ForceShieldBlackoutDuration);
		ForceShieldPlayFadeSoundTime = ini.Get_Int(GENERAL, "ForceShieldPlayFadeSoundTime", ForceShieldPlayFadeSoundTime);
		MutateExplosion = ini.Get_Bool(GENERAL, "MutateExplosion", MutateExplosion);
		PrismType = TGet_Class(ini, GENERAL, "PrismType", PrismType);

		PrismSupportModifier = int(ini.Get_Float(GENERAL, "PrismSupportModifier", PrismSupportModifier) * 100.0);
		PrismSupportMax = ini.Get_Int(GENERAL, "PrismSupportMax", PrismSupportMax);
		PrismSupportDelay = ini.Get_Int(GENERAL, "PrismSupportDelay", PrismSupportDelay);
		PrismSupportDuration = ini.Get_Int(GENERAL, "PrismSupportDuration", PrismSupportDuration);
		PrismSupportHeight = ini.Get_Int(GENERAL, "PrismSupportHeight", PrismSupportHeight);
		V3Rocket.PauseFrames = ini.Get_Int(GENERAL, "V3RocketPauseFrames", V3Rocket.PauseFrames);
		V3Rocket.TiltFrames = ini.Get_Int(GENERAL, "V3RocketTiltFrames", V3Rocket.TiltFrames);
		V3Rocket.PitchInitial = ini.Get_Float(GENERAL, "V3RocketPitchInitial", V3Rocket.PitchInitial);
		V3Rocket.PitchFinal = ini.Get_Float(GENERAL, "V3RocketPitchFinal", V3Rocket.PitchFinal);
		V3Rocket.TurnRate = ini.Get_Float(GENERAL, "V3RocketTurnRate", V3Rocket.TurnRate);
		V3Rocket.RaiseRate = ini.Get_Float(GENERAL, "V3RocketRaiseRate", V3Rocket.RaiseRate);
		V3Rocket.Acceleration = ini.Get_Float(GENERAL, "V3RocketAcceleration", V3Rocket.Acceleration);
		V3Rocket.Altitude = ini.Get_Int(GENERAL, "V3RocketAltitude", V3Rocket.Altitude);
		V3Rocket.Damage = ini.Get_Int(GENERAL, "V3RocketDamage", V3Rocket.Damage);
		V3Rocket.EliteDamage = ini.Get_Int(GENERAL, "V3RocketEliteDamage", V3Rocket.EliteDamage);
		V3Rocket.BodyLength = ini.Get_Int(GENERAL, "V3RocketBodyLength", V3Rocket.BodyLength);
		V3Rocket.LazyCurve = ini.Get_Bool(GENERAL, "V3RocketLazyCurve", V3Rocket.LazyCurve);
		V3Rocket.Type = TGet_Class(ini, GENERAL, "V3RocketType", V3Rocket.Type);
		DMisl.PauseFrames = ini.Get_Int(GENERAL, "DMislPauseFrames", DMisl.PauseFrames);
		DMisl.TiltFrames = ini.Get_Int(GENERAL, "DMislTiltFrames", DMisl.TiltFrames);
		DMisl.PitchInitial = ini.Get_Float(GENERAL, "DMislPitchInitial", DMisl.PitchInitial);
		DMisl.PitchFinal = ini.Get_Float(GENERAL, "DMislPitchFinal", DMisl.PitchFinal);
		DMisl.TurnRate = ini.Get_Float(GENERAL, "DMislTurnRate", DMisl.TurnRate);
		DMisl.RaiseRate = ini.Get_Float(GENERAL, "DMislRaiseRate", DMisl.RaiseRate);
		DMisl.Acceleration = ini.Get_Float(GENERAL, "DMislAcceleration", DMisl.Acceleration);
		DMisl.Altitude = ini.Get_Int(GENERAL, "DMislAltitude", DMisl.Altitude);
		DMisl.Damage = ini.Get_Int(GENERAL, "DMislDamage", DMisl.Damage);
		DMisl.EliteDamage = ini.Get_Int(GENERAL, "DMislEliteDamage", DMisl.EliteDamage);
		DMisl.BodyLength = ini.Get_Int(GENERAL, "DMislBodyLength", DMisl.BodyLength);
		DMisl.LazyCurve = ini.Get_Bool(GENERAL, "DMislLazyCurve", DMisl.LazyCurve);
		DMisl.Type = TGet_Class(ini, GENERAL, "DMislType", DMisl.Type);
		CMisl.PauseFrames = ini.Get_Int(GENERAL, "CMislPauseFrames", CMisl.PauseFrames);
		CMisl.TiltFrames = ini.Get_Int(GENERAL, "CMislTiltFrames", CMisl.TiltFrames);
		CMisl.PitchInitial = ini.Get_Float(GENERAL, "CMislPitchInitial", CMisl.PitchInitial);
		CMisl.PitchFinal = ini.Get_Float(GENERAL, "CMislPitchFinal", CMisl.PitchFinal);
		CMisl.TurnRate = ini.Get_Float(GENERAL, "CMislTurnRate", CMisl.TurnRate);
		CMisl.RaiseRate = ini.Get_Float(GENERAL, "CMislRaiseRate", CMisl.RaiseRate);
		CMisl.Acceleration = ini.Get_Float(GENERAL, "CMislAcceleration", DMisl.Acceleration);
		CMisl.Altitude = ini.Get_Int(GENERAL, "CMislAltitude", CMisl.Altitude);
		CMisl.Damage = ini.Get_Int(GENERAL, "CMislDamage", CMisl.Damage);
		CMisl.EliteDamage = ini.Get_Int(GENERAL, "CMislEliteDamage", CMisl.EliteDamage);
		CMisl.BodyLength = ini.Get_Int(GENERAL, "CMislBodyLength", CMisl.BodyLength);
		CMisl.LazyCurve = ini.Get_Bool(GENERAL, "CMislLazyCurve", CMisl.LazyCurve);
		CMisl.Type = TGet_Class(ini, GENERAL, "CMislType", CMisl.Type);
		ParadropRadius = ini.Get_Int(GENERAL, "ParadropRadius", ParadropRadius);
		SpotlightMovementRadius = ini.Get_Int(GENERAL, "SpotlightMovementRadius", SpotlightMovementRadius);
		SpotlightLocationRadius = ini.Get_Int(GENERAL, "SpotlightLocationRadius", SpotlightLocationRadius);
		SpotlightSpeed = ini.Get_Float(GENERAL, "SpotlightSpeed", SpotlightSpeed);
		SpotlightAcceleration = ini.Get_Float(GENERAL, "SpotlightAcceleration", SpotlightAcceleration);
		SpotlightAngle = ini.Get_Float(GENERAL, "SpotlightAngle", SpotlightAngle);
		SpotlightRadius = ini.Get_Int(GENERAL, "SpotlightRadius", SpotlightRadius);
		RevealTriggerRadius = ini.Get_Int(GENERAL, "RevealTriggerRadius", RevealTriggerRadius);
		ChargeToDrainRatio = ini.Get_Float(GENERAL, "ChargeToDrainRatio", ChargeToDrainRatio);
		WallBuildSpeedCoefficient = ini.Get_Float(GENERAL, "WallBuildSpeedCoefficient", WallBuildSpeedCoefficient);
		ConditionYellowSparkingProbability = ini.Get_Float(GENERAL, "ConditionYellowSparkingProbability", ConditionYellowSparkingProbability);
		ConditionRedSparkingProbability = ini.Get_Float(GENERAL, "ConditionRedSparkingProbability", ConditionRedSparkingProbability);
		AITriggerSuccessWeightDelta = ini.Get_Float(GENERAL, "AITriggerSuccessWeightDelta", AITriggerSuccessWeightDelta);
		AITriggerFailureWeightDelta = ini.Get_Float(GENERAL, "AITriggerFailureWeightDelta", AITriggerFailureWeightDelta);
		AITriggerTrackRecordCoefficient = ini.Get_Float(GENERAL, "AITriggerTrackRecordCoefficient", AITriggerTrackRecordCoefficient);
		WeedCapacity = ini.Get_Int(GENERAL, "WeedCapacity", WeedCapacity);
		FlashFrameTime = ini.Get_Int(GENERAL, "FlashFrameTime", FlashFrameTime);
		RadarCombatFlashTime = ini.Get_Int(GENERAL, "RadarCombatFlashTime", RadarCombatFlashTime);
		RadarEventSpeed = ini.Get_Float(GENERAL, "RadarEventSpeed", RadarEventSpeed);
		RadarEventRotationSpeed = ini.Get_Float(GENERAL, "RadarEventRotationSpeed", RadarEventRotationSpeed);
		RadarEventSuppressionDistances = ini.Get_IntList(GENERAL, "RadarEventSuppressionDistances", RadarEventSuppressionDistances);
		RadarEventVisibilityDurations = ini.Get_IntList(GENERAL, "RadarEventVisibilityDurations", RadarEventVisibilityDurations);
		RadarEventDurations = ini.Get_IntList(GENERAL, "RadarEventDurations", RadarEventDurations);
		RadarEventMinRadius = ini.Get_Int(GENERAL, "RadarEventMinRadius", RadarEventMinRadius);
		RadarEventColorSpeed = ini.Get_Float(GENERAL, "RadarEventColorSpeed", RadarEventColorSpeed);
		MyEffectivenessCoefficientDefault = ini.Get_Float(GENERAL, "MyEffectivenessCoefficientDefault", MyEffectivenessCoefficientDefault);
		TargetEffectivenessCoefficientDefault = ini.Get_Float(GENERAL, "TargetEffectivenessCoefficientDefault", TargetEffectivenessCoefficientDefault);
		TargetSpecialThreatCoefficientDefault = ini.Get_Float(GENERAL, "TargetSpecialThreatCoefficientDefault", TargetSpecialThreatCoefficientDefault);
		TargetStrengthCoefficientDefault = ini.Get_Float(GENERAL, "TargetStrengthCoefficientDefault", TargetStrengthCoefficientDefault);
		TargetDistanceCoefficientDefault = ini.Get_Float(GENERAL, "TargetDistanceCoefficientDefault", TargetDistanceCoefficientDefault);
		DumbMyEffectivenessCoefficient = ini.Get_Float(GENERAL, "DumbMyEffectivenessCoefficient", DumbMyEffectivenessCoefficient);
		DumbTargetEffectivenessCoefficient = ini.Get_Float(GENERAL, "DumbTargetEffectivenessCoefficient", DumbTargetEffectivenessCoefficient);
		DumbTargetSpecialThreatCoefficient = ini.Get_Float(GENERAL, "DumbTargetSpecialThreatCoefficient", DumbTargetSpecialThreatCoefficient);
		DumbTargetStrengthCoefficient = ini.Get_Float(GENERAL, "DumbTargetStrengthCoefficient", DumbTargetStrengthCoefficient);
		DumbTargetDistanceCoefficient = ini.Get_Float(GENERAL, "DumbTargetDistanceCoefficient", DumbTargetDistanceCoefficient);
		EnemyHouseThreatBonus = ini.Get_Float(GENERAL, "EnemyHouseThreatBonus", EnemyHouseThreatBonus);
		VeinholeMonsterStrength = ini.Get_Int(GENERAL, "VeinholeMonsterStrength", VeinholeMonsterStrength);
		MaxVeinholeGrowth = ini.Get_Int(GENERAL, "MaxVeinholeGrowth", MaxVeinholeGrowth);
		VeinholeGrowthRate = ini.Get_Int(GENERAL, "VeinholeGrowthRate", VeinholeGrowthRate);
		VeinholeShrinkRate = ini.Get_Int(GENERAL, "VeinholeShrinkRate", VeinholeShrinkRate);
		VeinDamage = ini.Get_Int(GENERAL, "VeinDamage", VeinDamage);
		VeinholeTypeClass = TGet_Class(ini, GENERAL, "VeinholeTypeClass", VeinholeTypeClass);

		DefaultMirageDisguises = TGet_TypeList<TerrainTypeClass>(ini, GENERAL, "DefaultMirageDisguises", DefaultMirageDisguises);
		InfantryBlinkDisguiseTime = ini.Get_Int(GENERAL, "InfantryBlinkDisguiseTime", InfantryBlinkDisguiseTime);
		MaximumQueuedObjects = ini.Get_Int(GENERAL, "MaximumQueuedObjects", MaximumQueuedObjects);

		MaxWaypointPathLength = ini.Get_Int(GENERAL, "MaxWaypointPathLength", MaxWaypointPathLength);
		TreeStrength = ini.Get_Int(GENERAL, "TreeStrength", TreeStrength);
		EngineerCaptureLevel = ini.Get_Float(GENERAL, "EngineerCaptureLevel", EngineerCaptureLevel);
		EngineerCaptureLevel_ = ini.Get_Float(GENERAL, "EngineerCaptureLevel", EngineerCaptureLevel_);
		TalkBubbleTime = int(TIMER_SECOND * ini.Get_Float(GENERAL, "TalkBubbleTime", TalkBubbleTime * (1.0f / TIMER_SECOND)));
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00671EA0
bool RulesClass::MPlayer(CCINIClass const & ini)
{
	static char const * MPLAYER = "MultiplayerDialogSettings";
	if (ini.Is_Present(MPLAYER)) {
		MinMoney = ini.Get_Int(MPLAYER, "MinMoney", MinMoney);
		MPMoney = ini.Get_Int(MPLAYER, "Money", MPMoney);
		MPMaxMoney = ini.Get_Int(MPLAYER, "MaxMoney", MPMaxMoney);
		MoneyIncrement = ini.Get_Int(MPLAYER, "MoneyIncrement", MoneyIncrement);
		MinUnitCount = ini.Get_Int(MPLAYER, "MinUnitCount", MinUnitCount);
		MPUnitCount = ini.Get_Int(MPLAYER, "UnitCount", MPUnitCount);
		MaxUnitCount = ini.Get_Int(MPLAYER, "MaxUnitCount", MaxUnitCount);
		MPBuildLevel = ini.Get_Int(MPLAYER, "TechLevel", MPBuildLevel);
		GameSpeed = ini.Get_Int(MPLAYER, "GameSpeed", GameSpeed);
		AIDifficultyStruct = ini.Get_Int(MPLAYER, "AIDifficulty", AIDifficultyStruct);
		AIPlayers = ini.Get_Int(MPLAYER, "AIPlayers", AIPlayers);
		IsMPBridgeDestruction = ini.Get_Bool(MPLAYER, "BridgeDestruction", IsMPBridgeDestruction);
		IsMPShadowGrow = ini.Get_Bool(MPLAYER, "ShadowGrow", IsMPShadowGrow);
		Shroud = ini.Get_Bool(MPLAYER, "Shroud", Shroud);
		IsMPBasesOn = ini.Get_Bool(MPLAYER, "Bases", IsMPBasesOn);
		IsMPTiberiumGrow = ini.Get_Bool(MPLAYER, "TiberiumGrows", IsMPTiberiumGrow);
		IsMPCrates = ini.Get_Bool(MPLAYER, "Crates", IsMPCrates);
		IsMPCaptureTheFlag = ini.Get_Bool(MPLAYER, "CaptureTheFlag", IsMPCaptureTheFlag);
		HarvesterTruce = ini.Get_Bool(MPLAYER, "HarvesterTruce", HarvesterTruce);
		MultiEngineer = ini.Get_Bool(MPLAYER, "MultiEngineer", MultiEngineer);
		AlliesAllowed = ini.Get_Bool(MPLAYER, "AlliesAllowed", AlliesAllowed);
		AllyChangeAllowed = ini.Get_Bool(MPLAYER, "AllyChangeAllowed", AllyChangeAllowed);
		ShortGame = ini.Get_Bool(MPLAYER, "ShortGame", ShortGame);
		SuperWeaponsAllowed = ini.Get_Bool(MPLAYER, "SuperWeaponsAllowed", SuperWeaponsAllowed);
		BuildOffAlly = ini.Get_Bool(MPLAYER, "BuildOffAlly", BuildOffAlly);
		FogOfWar = ini.Get_Bool(MPLAYER, "FogOfWar", FogOfWar);
		MCVRedeploys = ini.Get_Bool(MPLAYER, "MCVRedeploys", MCVRedeploys);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00672230
bool RulesClass::Heap_Maximums(CCINIClass const & ini)
{
	static char const * MAXIMUMS = "Maximums";
	if (ini.Is_Present(MAXIMUMS)) {
		MaxPlayers = ini.Get_Int(MAXIMUMS, "Players", MaxPlayers);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x00672280
bool RulesClass::Do_InfantryTypes(CCINIClass const & ini)
{
	static char const * INFANTRYTYPES = "InfantryTypes";
	char buffer[32];
	int count = ini.Entry_Count(INFANTRYTYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(INFANTRYTYPES, ini.Get_Entry(INFANTRYTYPES, i), "", buffer, sizeof(buffer))) {
			InfantryTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x006722F0
bool RulesClass::Do_HouseTypes(CCINIClass const & ini)
{
	static char const * HOUSES = "Countries";
	char buffer[32];
	int count = ini.Entry_Count(HOUSES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(HOUSES, ini.Get_Entry(HOUSES, i), "", buffer, sizeof(buffer))) {
			HouseTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x00672360
bool RulesClass::Do_VehicleTypes(CCINIClass const & ini)
{
	static char const * VEHICLETYPES = "VehicleTypes";
	char buffer[32];
	int count = ini.Entry_Count(VEHICLETYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(VEHICLETYPES, ini.Get_Entry(VEHICLETYPES, i), "", buffer, sizeof(buffer))) {
			UnitTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x006723D0
bool RulesClass::Do_AircraftTypes(CCINIClass const & ini)
{
	static char const * AIRCRAFTTYPES = "AircraftTypes";
	char buffer[32];
	int count = ini.Entry_Count(AIRCRAFTTYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(AIRCRAFTTYPES, ini.Get_Entry(AIRCRAFTTYPES, i), "", buffer, sizeof(buffer))) {
			AircraftTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x00672440
bool RulesClass::Do_Sides(CCINIClass const & ini)
{
	static char const * SIDES = "Sides";
	int count = ini.Entry_Count(SIDES);
	DebugString("Processing sides.\n");
	for (int i = 0; i < count; i++) {
		char const * name = ini.Get_Entry(SIDES, i);
		int side = SideClass::From_Name(name);
		SideClass * sidep;
		if (side == SIDE_NONE) {
			sidep = new SideClass(name);
		} else {
			sidep = ::Sides[side];
		}
		DebugString("Side %d: %s \n", i, (char const *)sidep->IniName);
		sidep->Houses = ini.Get_House_List(SIDES, name, sidep->Houses);
		for (int house = 0; house < sidep->Houses.Count(); house++) {
			side = sidep->Houses[house];
			HouseTypes[side]->Side = (SideType)::Sides.ID(sidep);
			DebugString("  %s\n", (char const *)HouseTypes[side]->IniName);
		}
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x006725F0
bool RulesClass::Do_SuperWeaponTypes(CCINIClass const & ini)
{
	static char const * SUPERWEAPONTYPES = "SuperWeaponTypes";
	char buffer[32];
	int count = ini.Entry_Count(SUPERWEAPONTYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(SUPERWEAPONTYPES, ini.Get_Entry(SUPERWEAPONTYPES, i), "", buffer, sizeof(buffer))) {
			SuperWeaponTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x00672660
bool RulesClass::Do_BuildingTypes(CCINIClass const & ini)
{
	static char const * BUILDINGTYPES = "BuildingTypes";
	char buffer[32];
	int count = ini.Entry_Count(BUILDINGTYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(BUILDINGTYPES, ini.Get_Entry(BUILDINGTYPES, i), "", buffer, sizeof(buffer))) {
			BuildingTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x006726D0
bool RulesClass::Do_TerrainTypes(CCINIClass const & ini)
{
	static char const * TERRAINTYPES = "TerrainTypes";
	char buffer[32];
	int count = ini.Entry_Count(TERRAINTYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(TERRAINTYPES, ini.Get_Entry(TERRAINTYPES, i), "", buffer, sizeof(buffer))) {
			TerrainTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x00672740
bool RulesClass::Do_TeamTypes(CCINIClass & ini)
{
	static char const * TEAMS = "Teams";
	int count = ini.Entry_Count(TEAMS);
	for (int i = 0; i < count; i++) {
		TeamTypeClass * team = TGet_Class<TeamTypeClass>(ini, TEAMS, ini.Get_Entry(TEAMS, i), NULL);
		team->Read_INI(ini);
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x006727D0
bool RulesClass::Do_SmudgeTypes(CCINIClass const & ini)
{
	static char const * SMUDGETYPES = "SmudgeTypes";
	char buffer[32];
	int count = ini.Entry_Count(SMUDGETYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(SMUDGETYPES, ini.Get_Entry(SMUDGETYPES, i), "", buffer, sizeof(buffer))) {
			SmudgeTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x00672840
bool RulesClass::Do_OverlayTypes(CCINIClass const & ini)
{
	static char const * OVERLAYTYPES = "OverlayTypes";
	char buffer[32];
	int count = ini.Entry_Count(OVERLAYTYPES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(OVERLAYTYPES, ini.Get_Entry(OVERLAYTYPES, i), "", buffer, sizeof(buffer))) {
			OverlayTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x006728B0
bool RulesClass::Do_AnimTypes(CCINIClass const & ini)
{
	char const * const ANIMATIONS = "Animations";
	char buffer[32];
	int count = ini.Entry_Count(ANIMATIONS);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(ANIMATIONS, ini.Get_Entry(ANIMATIONS, i), "", buffer, sizeof(buffer))) {
			AnimTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x00672920
bool RulesClass::Do_VoxelAnimTypes(CCINIClass const & ini)
{
	char const * const VOXELANIMS = "VoxelAnims";
	char buffer[32];
	int count = ini.Entry_Count(VOXELANIMS);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(VOXELANIMS, ini.Get_Entry(VOXELANIMS, i), "", buffer, sizeof(buffer))) {
			VoxelAnimTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x00672990
bool RulesClass::Do_WarheadTypes(CCINIClass const & ini)
{
	char buffer[32];
	int count = ini.Entry_Count("Warheads");
	for (int i = 0; i < count; i++) {
		if (ini.Get_String("Warheads", ini.Get_Entry("Warheads", i), "", buffer, sizeof(buffer))) {
			WarheadTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x00672A00
bool RulesClass::Do_ParticleTypes(CCINIClass const & ini)
{
	char const * const PARTICLES = "Particles";
	char buffer[32];
	int count = ini.Entry_Count(PARTICLES);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(PARTICLES, ini.Get_Entry(PARTICLES, i), "", buffer, sizeof(buffer))) {
			ParticleTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x00672A70
bool RulesClass::Do_ParticleSystemTypes(CCINIClass const & ini)
{
	char const * const PARTICLESYSTEMS = "ParticleSystems";
	char buffer[32];
	int count = ini.Entry_Count(PARTICLESYSTEMS);
	for (int i = 0; i < count; i++) {
		if (ini.Get_String(PARTICLESYSTEMS, ini.Get_Entry(PARTICLESYSTEMS, i), "", buffer, sizeof(buffer))) {
			ParticleSystemTypeClass::Find_Or_Make(buffer);
		}
	}
	return(count > 0);
}

// FUNCTION: GAMEMD 0x00672AE0
bool RulesClass::AI(CCINIClass const & ini)
{
	static char const * AI = "AI";
	if (ini.Is_Present(AI)) {
		{
			TypeList<BuildingTypeClass const *> const & parsed = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildConst", BuildConst);
			BuildConst = parsed;
		}
		{
			TypeList<BuildingTypeClass const *> const & parsed = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildPower", BuildPower);
			BuildPower = parsed;
		}
		{
			TypeList<BuildingTypeClass const *> const & parsed = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildRefinery", BuildRefinery);
			BuildRefinery = parsed;
		}
		{
			TypeList<BuildingTypeClass const *> const & parsed = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildBarracks", BuildBarracks);
			BuildBarracks = parsed;
		}
		{
			TypeList<BuildingTypeClass const *> const & parsed = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildTech", BuildTech);
			BuildTech = parsed;
		}
		{
			TypeList<BuildingTypeClass const *> const & parsed = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildWeapons", BuildWeapons);
			BuildWeapons = parsed;
		}
		{
			TypeList<BuildingTypeClass const *> const & parsed = TGet_TypeList<BuildingTypeClass>(ini, AI, "AlliedBaseDefenses", AlliedBaseDefenses);
			AlliedBaseDefenses = parsed;
		}
		{
			TypeList<BuildingTypeClass const *> const & parsed = TGet_TypeList<BuildingTypeClass>(ini, AI, "SovietBaseDefenses", SovietBaseDefenses);
			SovietBaseDefenses = parsed;
		}
		{
			TypeList<BuildingTypeClass const *> const & parsed = TGet_TypeList<BuildingTypeClass>(ini, AI, "ThirdBaseDefenses", ThirdBaseDefenses);
			ThirdBaseDefenses = parsed;
		}
		AIForcePredictionFudge = ini.Get_IntList(AI, "AIForcePredictionFudge", AIForcePredictionFudge);
		{
			TypeList<BuildingTypeClass const *> const & parsed = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildDefense", BuildDefense);
			BuildDefense = parsed;
		}
		BuildPDefense = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildPDefense", BuildPDefense);
		BuildAA = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildAA", BuildAA);
		BuildHelipad = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildHelipad", BuildHelipad);
		BuildRadar = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildRadar", BuildRadar);
		ConcreteWalls = TGet_TypeList<BuildingTypeClass>(ini, AI, "ConcreteWalls", ConcreteWalls);
		NSGates = TGet_TypeList<BuildingTypeClass>(ini, AI, "NSGates", NSGates);
		EWGates = TGet_TypeList<BuildingTypeClass>(ini, AI, "EWGates", EWGates);
		BuildNavalYard = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildNavalYard", BuildNavalYard);
		BuildDummy = TGet_TypeList<BuildingTypeClass>(ini, AI, "BuildDummy", BuildDummy);
		NeutralTechBuildings = TGet_TypeList<BuildingTypeClass>(ini, AI, "NeutralTechBuildings", NeutralTechBuildings);
		AttackInterval = ini.Get_Float(AI, "AttackInterval", AttackInterval);
		AttackDelay = ini.Get_Float(AI, "AttackDelay", AttackDelay);
		PatrolTime = ini.Get_Float(AI, "PatrolScan", PatrolTime);
		RepairThreshhold = ini.Get_Int(AI, "CreditReserve", RepairThreshhold);
		PathDelay = ini.Get_Float(AI, "PathDelay", PathDelay);
		BlockagePathDelay = ini.Get_Int(AI, "BlockagePathDelay", BlockagePathDelay);
		AutocreateTime = ini.Get_Float(AI, "AutocreateTime", AutocreateTime);
		InfantryReserve = ini.Get_Int(AI, "InfantryReserve", InfantryReserve);
		InfantryBaseMult = ini.Get_Int(AI, "InfantryBaseMult", InfantryBaseMult);
		PowerSurplus = ini.Get_Int(AI, "PowerSurplus", PowerSurplus);
		BaseSizeAdd = ini.Get_Int(AI, "BaseSizeAdd", BaseSizeAdd);
		RefineryRatio = ini.Get_Float(AI, "RefineryRatio", RefineryRatio);
		RefineryLimit = ini.Get_Int(AI, "RefineryLimit", RefineryLimit);
		BarracksRatio = ini.Get_Float(AI, "BarracksRatio", BarracksRatio);
		BarracksLimit = ini.Get_Int(AI, "BarracksLimit", BarracksLimit);
		WarRatio = ini.Get_Float(AI, "WarRatio", WarRatio);
		WarLimit = ini.Get_Int(AI, "WarLimit", WarLimit);
		DefenseRatio = ini.Get_Float(AI, "DefenseRatio", DefenseRatio);
		DefenseLimit = ini.Get_Int(AI, "DefenseLimit", DefenseLimit);
		AARatio = ini.Get_Float(AI, "AARatio", AARatio);
		AALimit = ini.Get_Int(AI, "AALimit", AALimit);
		TeslaRatio = ini.Get_Float(AI, "TeslaRatio", TeslaRatio);
		TeslaLimit = ini.Get_Int(AI, "TeslaLimit", TeslaLimit);
		HelipadRatio = ini.Get_Float(AI, "HelipadRatio", HelipadRatio);
		HelipadLimit = ini.Get_Int(AI, "HelipadLimit", HelipadLimit);
		AirstripRatio = ini.Get_Float(AI, "AirstripRatio", AirstripRatio);
		AirstripLimit = ini.Get_Int(AI, "AirstripLimit", AirstripLimit);
		IsCompEasyBonus = ini.Get_Bool(AI, "CompEasyBonus", IsCompEasyBonus);
		IsComputerParanoid = ini.Get_Bool(AI, "Paranoid", IsComputerParanoid);
		PowerEmergencyFraction = ini.Get_Float(AI, "PowerEmergency", PowerEmergencyFraction);
		AIBaseSpacing = ini.Get_Int(AI, "AIBaseSpacing", AIBaseSpacing);
		GDIWallDefense = ini.Get_Float(AI, "GDIWallDefense", GDIWallDefense);
		GDIWallDefenseCoefficient = ini.Get_Float(AI, "GDIWallDefenseCoefficient", GDIWallDefenseCoefficient);
		NodBaseDefenseCoefficient = ini.Get_Float(AI, "NodBaseDefenseCoefficient", NodBaseDefenseCoefficient);
		GDIBaseDefenseCoefficient = ini.Get_Float(AI, "GDIBaseDefenseCoefficient", GDIBaseDefenseCoefficient);
		MaximumBaseDefenseValue = ini.Get_Int(AI, "MaximumBaseDefenseValue", MaximumBaseDefenseValue);
		ComputerBaseDefenseResponse = ini.Get_Int(AI, "ComputerBaseDefenseResponse", ComputerBaseDefenseResponse);
		return(true);
	}
	return(false);
}

#include "trim.h"

// FUNCTION: GAMEMD 0x00673E80
bool RulesClass::Powerups(CCINIClass const & ini)
{
	static char const * POWERUPS = "Powerups";
	if (ini.Is_Present(POWERUPS)) {
		for (int crate = 0; crate < 19; crate++) {
			char buffer[128];
			if (ini.Get_String(POWERUPS, CrateNames[crate], "0,NONE", buffer, sizeof(buffer))) {
				char * token = strtok(buffer, ",");
				if (token) {
					strtrim(token);
					::Powerups::Weights[crate] = atoi(token);
				}
				token = strtok(NULL, ",");
				if (token) {
					strtrim(token);
					::Powerups::Anims[crate] = Anim_From_Name(token);
				}
				token = strtok(NULL, ",");
				if (token != NULL) {
					strtrim(token);
					if (stricmp(token, "yes") == 0) {
						::Powerups::Naval[crate] = true;
					} else if (stricmp(token, "no") == 0) {
						::Powerups::Naval[crate] = false;
					}
				}
				token = strtok(NULL, ",");
				if (token != NULL) {
					if (strchr(token, '%') != NULL) {
						::Powerups::Arguments[crate] = atof(token) * 0.01;
					} else {
						strtrim(token);
						::Powerups::Arguments[crate] = atof(token);
					}
				}
			}
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00674000
bool RulesClass::Land_Types(CCINIClass const & ini)
{
	static char const * _lands[LAND_COUNT] = {
		"Clear", "Road", "Water", "Rock", "Wall", "Tiberium",
		"Beach", "Rough", "Ice", "Railroad", "Tunnel", "Weeds",
	};
	for (int land = LAND_FIRST; land < LAND_COUNT; land++) {
		GroundType * gptr = &Ground[land];
		if (ini.Is_Present(_lands[land])) {
			gptr->Cost[SPEED_HOVER] = MIN(ini.Get_Float(_lands[land], "Hover", 1.0), 1.0);
			gptr->Cost[SPEED_FOOT] = MIN(ini.Get_Float(_lands[land], "Foot", 1.0), 1.0);
			gptr->Cost[SPEED_TRACK] = MIN(ini.Get_Float(_lands[land], "Track", 1.0), 1.0);
			gptr->Cost[SPEED_WHEEL] = MIN(ini.Get_Float(_lands[land], "Wheel", 1.0), 1.0);
			gptr->Cost[SPEED_WINGED] = 1.0f;
			gptr->Cost[SPEED_FLOAT] = MIN(ini.Get_Float(_lands[land], "Float", 1.0), 1.0);
			gptr->Cost[SPEED_AMPHIBIOUS] = MIN(ini.Get_Float(_lands[land], "Amphibious", 1.0), 1.0);
			gptr->Cost[SPEED_CREEP] = MIN(ini.Get_Float(_lands[land], "FloatBeach", 1.0), 1.0);
			gptr->Build = ini.Get_Bool(_lands[land], "Buildable", false);
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x00674240
bool RulesClass::IQ(CCINIClass const & ini)
{
	static char const * IQCONTROL = "IQ";
	if (ini.Is_Present(IQCONTROL)) {
		MaxIQ = ini.Get_Int(IQCONTROL, "MaxIQLevels", MaxIQ);
		IQSuperWeapons = ini.Get_Int(IQCONTROL, "SuperWeapons", IQSuperWeapons);
		IQProduction = ini.Get_Int(IQCONTROL, "Production", IQProduction);
		IQGuardArea = ini.Get_Int(IQCONTROL, "GuardArea", IQGuardArea);
		IQRepairSell = ini.Get_Int(IQCONTROL, "RepairSell", IQRepairSell);
		IQCrush = ini.Get_Int(IQCONTROL, "AutoCrush", IQCrush);
		IQScatter = ini.Get_Int(IQCONTROL, "Scatter", IQScatter);
		IQContentScan = ini.Get_Int(IQCONTROL, "ContentScan", IQContentScan);
		IQAircraft = ini.Get_Int(IQCONTROL, "Aircraft", IQAircraft);
		IQHarvester = ini.Get_Int(IQCONTROL, "Harvester", IQHarvester);
		IQSellBack = ini.Get_Int(IQCONTROL, "SellBack", IQSellBack);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006743D0
bool RulesClass::Jumpjet_Controls(CCINIClass const & ini)
{
	static char const * SECTION = "JumpjetControls";
	if (ini.Is_Present(SECTION)) {
		JumpjetTurnRate = ini.Get_Int(SECTION, "TurnRate", JumpjetTurnRate);
		JumpjetSpeed = ini.Get_Int(SECTION, "Speed", JumpjetSpeed);
		JumpjetClimb = ini.Get_Float(SECTION, "Climb", JumpjetClimb);
		JumpjetCruiseHeight = ini.Get_Int(SECTION, "CruiseHeight", JumpjetCruiseHeight);
		JumpjetAcceleration = ini.Get_Float(SECTION, "Acceleration", JumpjetAcceleration);
		JumpjetWobblesPerSecond = ini.Get_Float(SECTION, "WobblesPerSecond", JumpjetWobblesPerSecond);
		JumpjetWobbleDeviation = ini.Get_Int(SECTION, "WobbleDeviation", JumpjetWobbleDeviation);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00674500
bool RulesClass::Difficulty(CCINIClass const & ini)
{
	Difficulty_Get(ini, Diff[DIFF_EASY], "Easy");
	Difficulty_Get(ini, Diff[DIFF_NORMAL], "Normal");
	Difficulty_Get(ini, Diff[DIFF_HARD], "Difficult");
	return(true);
}

// FUNCTION: GAMEMD 0x00674550
bool RulesClass::Do_Movies(CCINIClass const & ini)
{
	static char const * const MOVIES = "Movies";
	char buffer[32];
	if (ini.Is_Present(MOVIES)) {
		int count = ini.Entry_Count(MOVIES);
		for (int i = 0; i < count; i++) {
			if (ini.Get_String(MOVIES, ini.Get_Entry(MOVIES, i), "<none>", buffer, sizeof(buffer))) {
				if (VQ_From_Name(buffer) == -1) {
					::Movies.Add(strdup(buffer));
				}
			}
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00674650
bool RulesClass::Read_AdvancedCommandBar(CCINIClass const & ini, bool multiplayer)
{
	static char const * BAR = "AdvancedCommandBar";
	static char const * MPBAR = "MultiplayerAdvancedCommandBar";
	static char const * BUTTONLIST = "ButtonList";
	static char const * NONE = "";
	char const * section = multiplayer ? MPBAR : BAR;
	char buffer[512];
	if (ini.Is_Present(section)) {
		for (int i = 0; i < 25; i++) {
			FUN_006CFD20(i, DAT_008427CC);
		}
		if (ini.Get_String(section, BUTTONLIST, NONE, buffer, sizeof(buffer))) {
			int count = 0;
			int slot = 0;
			for (char * token = strtok(buffer, ","); token; token = strtok(NULL, ",")) {
				int button = FUN_006CFCC0(token);
				if (button != DAT_008427CC) {
					FUN_006CFD20(button, slot);
				}
				count++;
				slot++;
			}
			FUN_006CFDB0(count);
		}
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00674730
void RulesClass::Save(IStream * stream)
{
	stream->Write(this, sizeof(*this), NULL);
	AIIonCannonConYardValue.Save(stream);
	AIIonCannonWarFactoryValue.Save(stream);
	AIIonCannonPowerValue.Save(stream);
	AIIonCannonTechCenterValue.Save(stream);
	AIIonCannonEngineerValue.Save(stream);
	AIIonCannonThiefValue.Save(stream);
	AIIonCannonHarvesterValue.Save(stream);
	AIIonCannonMCVValue.Save(stream);
	AIIonCannonAPCValue.Save(stream);
	AIIonCannonBaseDefenseValue.Save(stream);
	AIIonCannonPlugValue.Save(stream);
	AIIonCannonHelipadValue.Save(stream);
	AIIonCannonTempleValue.Save(stream);
	FillEarliestTeamProbability.Save(stream);
	TeamDelays.Save(stream);
	AIForcePredictionFudge.Save(stream);
	AlliedBaseDefenseCounts.Save(stream);
	SovietBaseDefenseCounts.Save(stream);
	ThirdBaseDefenseCounts.Save(stream);
	OverloadCount.Save(stream);
	OverloadDamage.Save(stream);
	OverloadFrames.Save(stream);
	DisabledDisguiseDetectionPercent.Save(stream);
	AISuperDefenseProbability.Save(stream);
	AIAutoDeployFrameDelay.Save(stream);
	AIPickWallDefensePercent.Save(stream);
	MinimumAIDefensiveTeams.Save(stream);
	MaximumAIDefensiveTeams.Save(stream);
	AICaptureNormal.Save(stream);
	AICaptureWounded.Save(stream);
	AICaptureLowPower.Save(stream);
	AICaptureLowMoney.Save(stream);
	MultiplayerAICreditMultipliers.Save(stream);
	AIVirtualPurifiers.Save(stream);
	AISlaveMinerNumber.Save(stream);
	HarvestersPerRefinery.Save(stream);
	AIExtraRefineries.Save(stream);
	TotalAITeamCap.Save(stream);
	AIHateDelays.Save(stream);
	RadarEventSuppressionDistances.Save(stream);
	RadarEventVisibilityDurations.Save(stream);
	RadarEventDurations.Save(stream);
	BarrelDebris.Save(stream);
	ExplosiveVoxelDebris.Save(stream);
	PrerequisitePower.Save(stream);
	PrerequisiteFactory.Save(stream);
	PrerequisiteBarracks.Save(stream);
	PrerequisiteRadar.Save(stream);
	PrerequisiteTech.Save(stream);
	PrerequisiteProc.Save(stream);
	CreditTicks.Save(stream);
	LightningSounds.Save(stream);
	Scorches.Save(stream);
	Scorches1.Save(stream);
	Scorches2.Save(stream);
	Scorches3.Save(stream);
	Scorches4.Save(stream);
	RepairBay.Save(stream);
	Shipyard.Save(stream);
	BuildConst.Save(stream);
	BuildPower.Save(stream);
	BuildRefinery.Save(stream);
	BuildBarracks.Save(stream);
	BuildTech.Save(stream);
	BuildWeapons.Save(stream);
	AlliedBaseDefenses.Save(stream);
	SovietBaseDefenses.Save(stream);
	ThirdBaseDefenses.Save(stream);
	BuildDefense.Save(stream);
	BuildPDefense.Save(stream);
	BuildAA.Save(stream);
	BuildHelipad.Save(stream);
	BuildRadar.Save(stream);
	ConcreteWalls.Save(stream);
	NSGates.Save(stream);
	EWGates.Save(stream);
	BuildNavalYard.Save(stream);
	BuildDummy.Save(stream);
	NeutralTechBuildings.Save(stream);
	PadAircraft.Save(stream);
	OnFire.Save(stream);
	TreeFire.Save(stream);
	SplashList.Save(stream);
	BaseUnit.Save(stream);
	DefaultMirageDisguises.Save(stream);
	HarvesterUnit.Save(stream);
	SecretInfantry.Save(stream);
	SecretUnits.Save(stream);
	SecretBuildings.Save(stream);
	DeadBodies.Save(stream);
	DropPod.Save(stream);
	MetallicDebris.Save(stream);
	BridgeExplosions.Save(stream);
	IceCrackSounds.Save(stream);
	AmerParaDropInf.Save(stream);
	AmerParaDropNum.Save(stream);
	AllyParaDropInf.Save(stream);
	AllyParaDropNum.Save(stream);
	SovParaDropInf.Save(stream);
	SovParaDropNum.Save(stream);
	YuriParaDropInf.Save(stream);
	YuriParaDropNum.Save(stream);
	AnimToInfantry.Save(stream);
	DamageFireTypes.Save(stream);
	WeatherConClouds.Save(stream);
	WeatherConBolts.Save(stream);
	for (int index = 0; index < 16; index++) {
		ColorAdd[index].Save(stream);
	}
}

// FUNCTION: GAMEMD 0x00675210
void RulesClass::Load(IStream * stream)
{
	AIIonCannonConYardValue.Clear();
	AIIonCannonWarFactoryValue.Clear();
	AIIonCannonPowerValue.Clear();
	AIIonCannonTechCenterValue.Clear();
	AIIonCannonEngineerValue.Clear();
	AIIonCannonThiefValue.Clear();
	AIIonCannonHarvesterValue.Clear();
	AIIonCannonMCVValue.Clear();
	AIIonCannonAPCValue.Clear();
	AIIonCannonBaseDefenseValue.Clear();
	AIIonCannonPlugValue.Clear();
	AIIonCannonHelipadValue.Clear();
	AIIonCannonTempleValue.Clear();
	FillEarliestTeamProbability.Clear();
	TeamDelays.Clear();
	AIForcePredictionFudge.Clear();
	AlliedBaseDefenseCounts.Clear();
	SovietBaseDefenseCounts.Clear();
	ThirdBaseDefenseCounts.Clear();
	OverloadCount.Clear();
	OverloadDamage.Clear();
	OverloadFrames.Clear();
	DisabledDisguiseDetectionPercent.Clear();
	AISuperDefenseProbability.Clear();
	AIAutoDeployFrameDelay.Clear();
	AIPickWallDefensePercent.Clear();
	MinimumAIDefensiveTeams.Clear();
	MaximumAIDefensiveTeams.Clear();
	AICaptureNormal.Clear();
	AICaptureWounded.Clear();
	AICaptureLowPower.Clear();
	AICaptureLowMoney.Clear();
	MultiplayerAICreditMultipliers.Clear();
	AIVirtualPurifiers.Clear();
	AISlaveMinerNumber.Clear();
	HarvestersPerRefinery.Clear();
	AIExtraRefineries.Clear();
	TotalAITeamCap.Clear();
	AIHateDelays.Clear();
	RadarEventSuppressionDistances.Clear();
	RadarEventVisibilityDurations.Clear();
	RadarEventDurations.Clear();
	ExplosiveVoxelDebris.Clear();
	PrerequisitePower.Clear();
	PrerequisiteFactory.Clear();
	PrerequisiteBarracks.Clear();
	PrerequisiteRadar.Clear();
	PrerequisiteTech.Clear();
	PrerequisiteProc.Clear();
	CreditTicks.Clear();
	LightningSounds.Clear();
	Scorches.Clear();
	Scorches1.Clear();
	Scorches2.Clear();
	Scorches3.Clear();
	Scorches4.Clear();
	RepairBay.Clear();
	Shipyard.Clear();
	BuildConst.Clear();
	BuildPower.Clear();
	BuildRefinery.Clear();
	BuildBarracks.Clear();
	BuildTech.Clear();
	BuildWeapons.Clear();
	AlliedBaseDefenses.Clear();
	SovietBaseDefenses.Clear();
	ThirdBaseDefenses.Clear();
	BuildDefense.Clear();
	BuildPDefense.Clear();
	BuildAA.Clear();
	BuildHelipad.Clear();
	BuildRadar.Clear();
	ConcreteWalls.Clear();
	NSGates.Clear();
	EWGates.Clear();
	BuildNavalYard.Clear();
	BuildDummy.Clear();
	NeutralTechBuildings.Clear();
	PadAircraft.Clear();
	OnFire.Clear();
	TreeFire.Clear();
	SplashList.Clear();
	BaseUnit.Clear();
	DefaultMirageDisguises.Clear();
	HarvesterUnit.Clear();
	SecretInfantry.Clear();
	SecretUnits.Clear();
	SecretBuildings.Clear();
	IceCrackSounds.Clear();
	AmerParaDropInf.Clear();
	AmerParaDropNum.Clear();
	AllyParaDropInf.Clear();
	AllyParaDropNum.Clear();
	SovParaDropInf.Clear();
	SovParaDropNum.Clear();
	YuriParaDropInf.Clear();
	YuriParaDropNum.Clear();
	AnimToInfantry.Clear();

	stream->Read(this, sizeof(*this), NULL);
	new(this) RulesClass(NoInitClass());

	AIIonCannonConYardValue.Load(stream);
	AIIonCannonWarFactoryValue.Load(stream);
	AIIonCannonPowerValue.Load(stream);
	AIIonCannonTechCenterValue.Load(stream);
	AIIonCannonEngineerValue.Load(stream);
	AIIonCannonThiefValue.Load(stream);
	AIIonCannonHarvesterValue.Load(stream);
	AIIonCannonMCVValue.Load(stream);
	AIIonCannonAPCValue.Load(stream);
	AIIonCannonBaseDefenseValue.Load(stream);
	AIIonCannonPlugValue.Load(stream);
	AIIonCannonHelipadValue.Load(stream);
	AIIonCannonTempleValue.Load(stream);
	FillEarliestTeamProbability.Load(stream);
	TeamDelays.Load(stream);
	AIForcePredictionFudge.Load(stream);
	AlliedBaseDefenseCounts.Load(stream);
	SovietBaseDefenseCounts.Load(stream);
	ThirdBaseDefenseCounts.Load(stream);
	OverloadCount.Load(stream);
	OverloadDamage.Load(stream);
	OverloadFrames.Load(stream);
	DisabledDisguiseDetectionPercent.Load(stream);
	AISuperDefenseProbability.Load(stream);
	AIAutoDeployFrameDelay.Load(stream);
	AIPickWallDefensePercent.Load(stream);
	MinimumAIDefensiveTeams.Load(stream);
	MaximumAIDefensiveTeams.Load(stream);
	AICaptureNormal.Load(stream);
	AICaptureWounded.Load(stream);
	AICaptureLowPower.Load(stream);
	AICaptureLowMoney.Load(stream);
	MultiplayerAICreditMultipliers.Load(stream);
	AIVirtualPurifiers.Load(stream);
	AISlaveMinerNumber.Load(stream);
	HarvestersPerRefinery.Load(stream);
	AIExtraRefineries.Load(stream);
	TotalAITeamCap.Load(stream);
	AIHateDelays.Load(stream);
	RadarEventSuppressionDistances.Load(stream);
	RadarEventVisibilityDurations.Load(stream);
	RadarEventDurations.Load(stream);
	BarrelDebris.Load(stream);
	ExplosiveVoxelDebris.Load(stream);
	PrerequisitePower.Load(stream);
	PrerequisiteFactory.Load(stream);
	PrerequisiteBarracks.Load(stream);
	PrerequisiteRadar.Load(stream);
	PrerequisiteTech.Load(stream);
	PrerequisiteProc.Load(stream);
	CreditTicks.Load(stream);
	LightningSounds.Load(stream);
	Scorches.Load(stream);
	Scorches1.Load(stream);
	Scorches2.Load(stream);
	Scorches3.Load(stream);
	Scorches4.Load(stream);
	RepairBay.Load(stream);
	Shipyard.Load(stream);
	BuildConst.Load(stream);
	BuildPower.Load(stream);
	BuildRefinery.Load(stream);
	BuildBarracks.Load(stream);
	BuildTech.Load(stream);
	BuildWeapons.Load(stream);
	AlliedBaseDefenses.Load(stream);
	SovietBaseDefenses.Load(stream);
	ThirdBaseDefenses.Load(stream);
	BuildDefense.Load(stream);
	BuildPDefense.Load(stream);
	BuildAA.Load(stream);
	BuildHelipad.Load(stream);
	BuildRadar.Load(stream);
	ConcreteWalls.Load(stream);
	NSGates.Load(stream);
	EWGates.Load(stream);
	BuildNavalYard.Load(stream);
	BuildDummy.Load(stream);
	NeutralTechBuildings.Load(stream);
	PadAircraft.Load(stream);
	OnFire.Load(stream);
	TreeFire.Load(stream);
	SplashList.Load(stream);
	BaseUnit.Load(stream);
	DefaultMirageDisguises.Load(stream);
	HarvesterUnit.Load(stream);
	SecretInfantry.Load(stream);
	SecretUnits.Load(stream);
	SecretBuildings.Load(stream);
	DeadBodies.Load(stream);
	DropPod.Load(stream);
	MetallicDebris.Load(stream);
	BridgeExplosions.Load(stream);
	IceCrackSounds.Load(stream);
	AmerParaDropInf.Load(stream);
	AmerParaDropNum.Load(stream);
	AllyParaDropInf.Load(stream);
	AllyParaDropNum.Load(stream);
	SovParaDropInf.Load(stream);
	SovParaDropNum.Load(stream);
	YuriParaDropInf.Load(stream);
	YuriParaDropNum.Load(stream);
	AnimToInfantry.Load(stream);
	DamageFireTypes.Load(stream);
	WeatherConClouds.Load(stream);
	WeatherConBolts.Load(stream);

	int index;
	for (index = 0; index < 16; index++) {
		ColorAdd[index].Load(stream);
	}

	Swizzle_Pointer(&NukeWarhead);
	Swizzle_Pointer(&MutateWarhead);
	Swizzle_Pointer(&MutateExplosionWarhead);
	Swizzle_Pointer(&FlameDamage);
	Swizzle_Pointer(&FlameDamage2);
	Swizzle_Pointer(&LargeVisceroid);
	Swizzle_Pointer(&SmallVisceroid);
	Swizzle_Pointer(&DropPodWeapon);
	Swizzle_Pointer(&EMPulseWarhead);
	Swizzle_Pointer(&C4Warhead);
	Swizzle_Pointer(&CrushWarhead);
	Swizzle_Pointer(&V3Warhead);
	Swizzle_Pointer(&DMislWarhead);
	Swizzle_Pointer(&V3EliteWarhead);
	Swizzle_Pointer(&DMislEliteWarhead);
	Swizzle_Pointer(&CMislWarhead);
	Swizzle_Pointer(&CMislEliteWarhead);
	Swizzle_Pointer(&V3Rocket.Type);
	Swizzle_Pointer(&DMisl.Type);
	Swizzle_Pointer(&CMisl.Type);
	Swizzle_Pointer(&PrismType);
	Swizzle_Pointer(&IvanWarhead);
	Swizzle_Pointer(&DeathWeapon);
	Swizzle_Pointer(&IonCannonWarhead);
	Swizzle_Pointer(&DefaultLargeGreySmokeSystem);
	Swizzle_Pointer(&DefaultSmallGreySmokeSystem);
	Swizzle_Pointer(&DefaultSparkSystem);
	Swizzle_Pointer(&DefaultLargeRedSmokeSystem);
	Swizzle_Pointer(&DefaultSmallRedSmokeSystem);
	Swizzle_Pointer(&DefaultDebrisSmokeSystem);
	Swizzle_Pointer(&DefaultFireStreamSystem);
	Swizzle_Pointer(&DefaultTestParticleSystem);
	Swizzle_Pointer(&DefaultRepairParticleSystem);
	Swizzle_Pointer(&VeinholeTypeClass);
	Swizzle_Pointer(&WeatherConBoltExplosion);
	Swizzle_Pointer(&DominatorFirstAnim);
	Swizzle_Pointer(&DominatorSecondAnim);
	Swizzle_Pointer(&DrainAnimationType);
	Swizzle_Pointer(&ControlledAnimationType);
	Swizzle_Pointer(&PermaControlledAnimationType);
	Swizzle_Pointer(&Smoke1);
	Swizzle_Pointer(&Smoke_);
	Swizzle_Pointer(&MoveFlash);
	Swizzle_Pointer(&BombParachute);
	Swizzle_Pointer(&Parachute);
	Swizzle_Pointer(&SmallFire);
	Swizzle_Pointer(&LargeFire);
	Swizzle_Pointer(&FlareAnim);
	Swizzle_Pointer(&UnitCrateType);
	Swizzle_Pointer(&Paratrooper);
	Swizzle_Pointer(&AlliedDisguise);
	Swizzle_Pointer(&SovietDisguise);
	Swizzle_Pointer(&ThirdDisguise);
	Swizzle_Pointer(&Technician);
	Swizzle_Pointer(&Engineer);
	Swizzle_Pointer(&Pilot);
	Swizzle_Pointer(&AlliedCrew);
	Swizzle_Pointer(&SovietCrew);
	Swizzle_Pointer(&ThirdCrew);
	Swizzle_Pointer(&GDIGateOne);
	Swizzle_Pointer(&GDIGateTwo);
	Swizzle_Pointer(&NodGateOne);
	Swizzle_Pointer(&NodGateTwo);
	Swizzle_Pointer(&WallTower);
	Swizzle_Pointer(&GDIPowerPlant);
	Swizzle_Pointer(&NodRegularPower);
	Swizzle_Pointer(&NodAdvancedPower);
	Swizzle_Pointer(&ThirdPowerPlant);
	Swizzle_Pointer(&PrerequisiteProcAlternate);
	Swizzle_Pointer(&NukeProjectile);
	Swizzle_Pointer(&NukeDown);
	Swizzle_Pointer(&EMPulseProjectile);
	Swizzle_Pointer(&TireVoxelDebris);
	Swizzle_Pointer(&ScrapVoxelDebris);
	Swizzle_Pointer(&AtmosphereEntry);
	Swizzle_Pointer(&InfantryExplode);
	Swizzle_Pointer(&IonBlast);
	Swizzle_Pointer(&ChronoBeam);
	Swizzle_Pointer(&ChronoBlast);
	Swizzle_Pointer(&ChronoBlastDest);
	Swizzle_Pointer(&ChronoPlacement);
	Swizzle_Pointer(&IonBeam);
	Swizzle_Pointer(&WarpIn);
	Swizzle_Pointer(&WarpOut);
	Swizzle_Pointer(&WarpAway);
	Swizzle_Pointer(&ChronoSparkle1);
	Swizzle_Pointer(&IronCurtainInvokeAnim);
	Swizzle_Pointer(&ForceShieldInvokeAnim);
	Swizzle_Pointer(&WeaponNullifyAnim);
	Swizzle_Pointer(&Dig);
	Swizzle_Pointer(&EMPulseSparkles);
	Swizzle_Pointer(&Wake);
	Swizzle_Pointer(&OreTwinkle);
	Swizzle_Pointer(&FlamingInfantry);
	Swizzle_Pointer(&NukeTakeOff);
	Swizzle_Pointer(&InfantryHeadPop);
	Swizzle_Pointer(&InfantryNuked);
	Swizzle_Pointer(&InfantryVirus);
	Swizzle_Pointer(&InfantryBrute);
	Swizzle_Pointer(&InfantryMutate);
	Swizzle_Pointer(&Behind);
	Swizzle_Pointer(&VeinAttack);
	Swizzle_Pointer(&BarrelExplode);
	Swizzle_Pointer(&BarrelParticle);
	Swizzle_Pointer(&DropPodPuff);
	Swizzle_Pointer(&LightningWarhead);
	Swizzle_Pointer(&DominatorWarhead);
	Swizzle_Pointer(&RadSiteWarhead);
	Swizzle_Pointer(&WoodCrateImg);
	Swizzle_Pointer(&CrateImg);
	Swizzle_Pointer(&WaterCrateImg);

	BOMBCURS_SHP = (ShapeSet const *)FileSystem::LoadFile("BOMBCURS.SHP", false);
	CHRONOSK_SHP = (ShapeSet const *)FileSystem::LoadFile("CHRONOSK.SHP", false);

#define SWIZZLE_LIST(list) \
	do { \
		int index = 0; \
		if ((list).Count() > 0) { \
			do { \
				Swizzle_Pointer(&(list)[index]); \
			} while (++index < (list).Count()); \
		} \
	} while (0)
	SWIZZLE_LIST(BarrelDebris);
	SWIZZLE_LIST(OnFire);
	SWIZZLE_LIST(TreeFire);
	SWIZZLE_LIST(SplashList);
	SWIZZLE_LIST(Scorches);
	SWIZZLE_LIST(Scorches1);
	SWIZZLE_LIST(Scorches2);
	SWIZZLE_LIST(Scorches3);
	SWIZZLE_LIST(Scorches4);
	SWIZZLE_LIST(BaseUnit);
	SWIZZLE_LIST(DefaultMirageDisguises);
	SWIZZLE_LIST(HarvesterUnit);
	SWIZZLE_LIST(SecretInfantry);
	SWIZZLE_LIST(SecretUnits);
	SWIZZLE_LIST(SecretBuildings);
	SWIZZLE_LIST(RepairBay);
	SWIZZLE_LIST(Shipyard);
	SWIZZLE_LIST(BuildConst);
	SWIZZLE_LIST(BuildPower);
	SWIZZLE_LIST(BuildRefinery);
	SWIZZLE_LIST(BuildBarracks);
	SWIZZLE_LIST(BuildTech);
	SWIZZLE_LIST(BuildWeapons);
	SWIZZLE_LIST(AlliedBaseDefenses);
	SWIZZLE_LIST(SovietBaseDefenses);
	SWIZZLE_LIST(ThirdBaseDefenses);
	SWIZZLE_LIST(BuildDefense);
	SWIZZLE_LIST(BuildPDefense);
	SWIZZLE_LIST(BuildAA);
	SWIZZLE_LIST(BuildHelipad);
	SWIZZLE_LIST(BuildRadar);
	SWIZZLE_LIST(ConcreteWalls);
	SWIZZLE_LIST(NSGates);
	SWIZZLE_LIST(EWGates);
	SWIZZLE_LIST(BuildNavalYard);
	SWIZZLE_LIST(BuildDummy);
	SWIZZLE_LIST(NeutralTechBuildings);
	SWIZZLE_LIST(PadAircraft);
	SWIZZLE_LIST(ExplosiveVoxelDebris);
	SWIZZLE_LIST(DeadBodies);
	SWIZZLE_LIST(DropPod);
	SWIZZLE_LIST(MetallicDebris);
	SWIZZLE_LIST(BridgeExplosions);
	int count = WeatherConClouds.Count();
	index = 0;
	if (count > 0) {
		do {
			Swizzle_Pointer(&WeatherConClouds[index]);
		} while (++index < count);
	}
	count = WeatherConBolts.Count();
	index = 0;
	if (count > 0) {
		do {
			Swizzle_Pointer(&WeatherConBolts[index]);
		} while (++index < count);
	}
	SWIZZLE_LIST(AmerParaDropInf);
	SWIZZLE_LIST(AllyParaDropInf);
	SWIZZLE_LIST(SovParaDropInf);
	SWIZZLE_LIST(YuriParaDropInf);
	SWIZZLE_LIST(AnimToInfantry);
#undef SWIZZLE_LIST

	count = DamageFireTypes.Count();
	index = 0;
	if (count > 0) {
		do {
			Swizzle_Pointer(&DamageFireTypes[index]);
		} while (++index < count);
	}
}

// FUNCTION: GAMEMD 0x00678850
void RulesClass::Detach(AbstractClass const * target, bool all)
{
	if (target == LargeVisceroid) LargeVisceroid = NULL;
	if (target == SmallVisceroid) SmallVisceroid = NULL;
	if (target == VeinAttack) VeinAttack = NULL;
	if (target == Wake) Wake = NULL;
	if (target == OreTwinkle) OreTwinkle = NULL;
	if (target == FlamingInfantry) FlamingInfantry = NULL;
	if (target == NukeTakeOff) NukeTakeOff = NULL;
	if (target == InfantryHeadPop) InfantryHeadPop = NULL;
	if (target == InfantryNuked) InfantryNuked = NULL;
	if (target == InfantryVirus) InfantryVirus = NULL;
	if (target == InfantryBrute) InfantryBrute = NULL;
	if (target == InfantryMutate) InfantryMutate = NULL;
	if (target == Behind) Behind = NULL;
	if (target == DropPodWeapon) DropPodWeapon = NULL;
	if (target == FlameDamage) FlameDamage = NULL;
	if (target == FlameDamage2) FlameDamage2 = NULL;
	if (target == NukeWarhead) NukeWarhead = NULL;
	if (target == MutateWarhead) MutateWarhead = NULL;
	if (target == MutateExplosionWarhead) MutateExplosionWarhead = NULL;
	if (target == EMPulseWarhead) EMPulseWarhead = NULL;
	if (target == C4Warhead) C4Warhead = NULL;
	if (target == CrushWarhead) C4Warhead = NULL;
	if (target == V3Warhead) V3Warhead = NULL;
	if (target == DMislWarhead) DMislWarhead = NULL;
	if (target == V3EliteWarhead) V3EliteWarhead = NULL;
	if (target == DMislEliteWarhead) DMislEliteWarhead = NULL;
	if (target == CMislWarhead) CMislWarhead = NULL;
	if (target == CMislEliteWarhead) CMislEliteWarhead = NULL;
	if (target == V3Rocket.Type) V3Rocket.Type = NULL;
	if (target == DMisl.Type) DMisl.Type = NULL;
	if (target == CMisl.Type) CMisl.Type = NULL;
	if (target == IvanWarhead) IvanWarhead = NULL;
	if (target == DeathWeapon) DeathWeapon = NULL;
	if (target == IonCannonWarhead) IonCannonWarhead = NULL;
	if (target == EMPulseSparkles) EMPulseSparkles = NULL;
	if (target == DefaultLargeGreySmokeSystem) DefaultLargeGreySmokeSystem = NULL;
	if (target == DefaultSmallGreySmokeSystem) DefaultSmallGreySmokeSystem = NULL;
	if (target == DefaultSparkSystem) DefaultSparkSystem = NULL;
	if (target == DefaultLargeRedSmokeSystem) DefaultLargeRedSmokeSystem = NULL;
	if (target == DefaultSmallRedSmokeSystem) DefaultSmallRedSmokeSystem = NULL;
	if (target == DefaultDebrisSmokeSystem) DefaultDebrisSmokeSystem = NULL;
	if (target == DefaultFireStreamSystem) DefaultFireStreamSystem = NULL;
	if (target == DefaultTestParticleSystem) DefaultTestParticleSystem = NULL;
	if (target == DefaultRepairParticleSystem) DefaultRepairParticleSystem = NULL;
	if (target == VeinholeTypeClass) VeinholeTypeClass = NULL;
	if (target == WeatherConBoltExplosion) WeatherConBoltExplosion = NULL;
	if (target == DominatorFirstAnim) DominatorFirstAnim = NULL;
	if (target == DominatorSecondAnim) DominatorSecondAnim = NULL;
	if (target == DrainAnimationType) DrainAnimationType = NULL;
	if (target == ControlledAnimationType) ControlledAnimationType = NULL;
	if (target == PermaControlledAnimationType) PermaControlledAnimationType = NULL;
	if (target == Smoke1) Smoke1 = NULL;
	if (target == Smoke_) Smoke_ = NULL;
	if (target == MoveFlash) MoveFlash = NULL;
	if (target == BombParachute) BombParachute = NULL;
	if (target == Parachute) Parachute = NULL;
	if (target == SmallFire) SmallFire = NULL;
	if (target == LargeFire) LargeFire = NULL;
	if (target == FlareAnim) FlareAnim = NULL;
	if (target == UnitCrateType) UnitCrateType = NULL;
	if (target == Paratrooper) Paratrooper = NULL;
	if (target == AlliedDisguise) AlliedDisguise = NULL;
	if (target == SovietDisguise) SovietDisguise = NULL;
	if (target == ThirdDisguise) ThirdDisguise = NULL;
	if (target == Technician) Technician = NULL;
	if (target == Engineer) Engineer = NULL;
	if (target == Pilot) Pilot = NULL;
	if (target == AlliedCrew) AlliedCrew = NULL;
	if (target == SovietCrew) SovietCrew = NULL;
	if (target == ThirdCrew) ThirdCrew = NULL;
	if (target == GDIGateOne) GDIGateOne = NULL;
	if (target == GDIGateTwo) GDIGateTwo = NULL;
	if (target == NodGateOne) NodGateOne = NULL;
	if (target == NodGateTwo) NodGateTwo = NULL;
	if (target == WallTower) WallTower = NULL;
	if (target == GDIPowerPlant) GDIPowerPlant = NULL;
	if (target == NodRegularPower) NodRegularPower = NULL;
	if (target == NodAdvancedPower) NodAdvancedPower = NULL;
	if (target == ThirdPowerPlant) ThirdPowerPlant = NULL;
	if (target == PrerequisiteProcAlternate) ThirdPowerPlant = NULL;
	if (target == NukeProjectile) NukeProjectile = NULL;
	if (target == NukeDown) NukeDown = NULL;
	if (target == EMPulseProjectile) EMPulseProjectile = NULL;
	if (target == TireVoxelDebris) TireVoxelDebris = NULL;
	if (target == ScrapVoxelDebris) ScrapVoxelDebris = NULL;
	if (target == AtmosphereEntry) AtmosphereEntry = NULL;
	if (target == InfantryExplode) InfantryExplode = NULL;
	if (target == IonBlast) IonBlast = NULL;
	if (target == IonBeam) IonBeam = NULL;
	if (target == ChronoBlast) ChronoBlast = NULL;
	if (target == ChronoBlastDest) ChronoBlastDest = NULL;
	if (target == ChronoPlacement) ChronoPlacement = NULL;
	if (target == ChronoBeam) ChronoBeam = NULL;
	if (target == WarpIn) WarpIn = NULL;
	if (target == WarpOut) WarpOut = NULL;
	if (target == WarpAway) WarpAway = NULL;
	if (target == ChronoSparkle1) ChronoSparkle1 = NULL;
	if (target == IronCurtainInvokeAnim) IronCurtainInvokeAnim = NULL;
	if (target == ForceShieldInvokeAnim) ForceShieldInvokeAnim = NULL;
	if (target == WeaponNullifyAnim) WeaponNullifyAnim = NULL;
	if (target == Dig) Dig = NULL;
	if (target == BarrelExplode) BarrelExplode = NULL;
	if (target == BarrelParticle) BarrelParticle = NULL;
	if (target == DropPodPuff) DropPodPuff = NULL;
	if (target == LightningWarhead) LightningWarhead = NULL;
	if (target == DominatorWarhead) DominatorWarhead = NULL;
	if (target == RadSiteWarhead) RadSiteWarhead = NULL;
	BarrelDebris.Delete((VoxelAnimTypeClass const *)target);
	OnFire.Delete((AnimTypeClass const *)target);
	TreeFire.Delete((AnimTypeClass const *)target);
	SplashList.Delete((AnimTypeClass const *)target);
	Scorches.Delete((SmudgeTypeClass const *)target);
	Scorches1.Delete((SmudgeTypeClass const *)target);
	Scorches2.Delete((SmudgeTypeClass const *)target);
	Scorches3.Delete((SmudgeTypeClass const *)target);
	Scorches4.Delete((SmudgeTypeClass const *)target);
	BaseUnit.Delete((UnitTypeClass const *)target);
	DefaultMirageDisguises.Delete((TerrainTypeClass const *)target);
	HarvesterUnit.Delete((UnitTypeClass const *)target);
	SecretInfantry.Delete((InfantryTypeClass const *)target);
	SecretUnits.Delete((UnitTypeClass const *)target);
	SecretBuildings.Delete((BuildingTypeClass const *)target);
	RepairBay.Delete((BuildingTypeClass const *)target);
	Shipyard.Delete((BuildingTypeClass const *)target);
	BuildConst.Delete((BuildingTypeClass const *)target);
	BuildPower.Delete((BuildingTypeClass const *)target);
	BuildRefinery.Delete((BuildingTypeClass const *)target);
	BuildBarracks.Delete((BuildingTypeClass const *)target);
	BuildTech.Delete((BuildingTypeClass const *)target);
	BuildWeapons.Delete((BuildingTypeClass const *)target);
	AlliedBaseDefenses.Delete((BuildingTypeClass const *)target);
	SovietBaseDefenses.Delete((BuildingTypeClass const *)target);
	ThirdBaseDefenses.Delete((BuildingTypeClass const *)target);
	BuildDefense.Delete((BuildingTypeClass const *)target);
	BuildPDefense.Delete((BuildingTypeClass const *)target);
	BuildAA.Delete((BuildingTypeClass const *)target);
	BuildHelipad.Delete((BuildingTypeClass const *)target);
	BuildRadar.Delete((BuildingTypeClass const *)target);
	ConcreteWalls.Delete((BuildingTypeClass const *)target);
	NSGates.Delete((BuildingTypeClass const *)target);
	EWGates.Delete((BuildingTypeClass const *)target);
	BuildNavalYard.Delete((BuildingTypeClass const *)target);
	BuildDummy.Delete((BuildingTypeClass const *)target);
	NeutralTechBuildings.Delete((BuildingTypeClass const *)target);
	PadAircraft.Delete((AircraftTypeClass const *)target);
	DeadBodies.Delete((AnimTypeClass const *)target);
	DropPod.Delete((AnimTypeClass const *)target);
	MetallicDebris.Delete((AnimTypeClass const *)target);
	BridgeExplosions.Delete((AnimTypeClass const *)target);
	WeatherConClouds.Delete((AnimTypeClass const *)target);
	WeatherConBolts.Delete((AnimTypeClass const *)target);
	AmerParaDropInf.Delete((InfantryTypeClass const *)target);
	AllyParaDropInf.Delete((InfantryTypeClass const *)target);
	SovParaDropInf.Delete((InfantryTypeClass const *)target);
	YuriParaDropInf.Delete((InfantryTypeClass const *)target);
	AnimToInfantry.Delete((InfantryTypeClass const *)target);
	DamageFireTypes.Delete((AnimTypeClass const *)target);
}

// FUNCTION: GAMEMD 0x00679A10
bool RulesClass::Objects(CCINIClass & ini)
{
	for (int house = HOUSE_FIRST; house < HouseTypes.Count(); house++) {
		HouseTypes[house]->Read_INI(ini);
	}
	for (int index = 0; index < SuperWeaponTypes.Count(); index++) {
		SuperWeaponTypes[index]->Read_INI(ini);
	}
	for (int anim = 0; anim < AnimTypes.Count(); anim++) {
		AnimTypes[anim]->Read_INI(ArtINI);
	}
	int bindex;
	for (bindex = 0; bindex < BuildingTypes.Count(); bindex++) {
		BuildingTypes[bindex]->Read_INI(ini);
	}
	for (int aindex = 0; aindex < AircraftTypes.Count(); aindex++) {
		AircraftTypes[aindex]->Read_INI(ini);
	}
	for (int uindex = 0; uindex < UnitTypes.Count(); uindex++) {
		UnitTypes[uindex]->Read_INI(ini);
	}
	for (int iindex = 0; iindex < InfantryTypes.Count(); iindex++) {
		InfantryTypes[iindex]->Read_INI(ini);
	}
	int windex;
	for (windex = 0; windex < Weapons.Count(); windex++) {
		Weapons[windex]->Read_INI(ini);
	}
	for (int proj = 0; proj < BulletTypes.Count(); proj++) {
		BulletTypes[proj]->Read_INI(ini);
	}
	for (int whead = 0; whead < ::Warheads.Count(); whead++) {
		::Warheads[whead]->Read_INI(ini);
	}
	for (windex = 0; windex < Weapons.Count(); windex++) {
		Weapons[windex]->Init_Max_Speed();
	}
	for (bindex = 0; bindex < BuildingTypes.Count(); bindex++) {
		BuildingTypes[bindex]->Calculate_Base_Defense_Values();
	}
	for (int tindex = 0; tindex < TerrainTypes.Count(); tindex++) {
		TerrainTypes[tindex]->Read_INI(ini);
	}
	for (int sindex = 0; sindex < SmudgeTypes.Count(); sindex++) {
		SmudgeTypes[sindex]->Read_INI(ini);
	}
	for (int oindex = 0; oindex < OverlayTypes.Count(); oindex++) {
		OverlayTypes[oindex]->Read_INI(ini);
	}
	for (int pindex = 0; pindex < ParticleTypes.Count(); pindex++) {
		ParticleTypes[pindex]->Read_INI(ini);
	}
	for (int psindex = 0; psindex < ParticleSystemTypes.Count(); psindex++) {
		ParticleSystemTypes[psindex]->Read_INI(ini);
	}
	for (int vindex = 0; vindex < VoxelAnimTypes.Count(); vindex++) {
		VoxelAnimTypes[vindex]->Read_INI(ini);
	}
	for (int mission = MISSION_FIRST; mission < MISSION_COUNT; mission++) {
		MissionControlClass * miss = &MissionControl[mission];
		miss->Mission = (MissionType)mission;
		miss->Read_INI(ini);
	}
	return(true);
}

bool CoopCampLoaded;

unsigned int CoopCampUniqueID;

// FUNCTION: GAMEMD 0x00679CC0
int Coop_Camp_Unique_ID(void)
{
	if (!CoopCampLoaded) {
		CCINIClass ini;
		CCFileClass file("CoopCampMD.ini");
		if (ini.Load(file, false, false)) {
			CoopCampUniqueID = ini.Get_Unique_ID();
		}
		CoopCampLoaded = true;
	}
	return CoopCampUniqueID;
}

// FUNCTION: GAMEMD 0x00679D90
int RulesClass::Get_Rule_Unique_ID(void)
{
	int id = RuleINI->Get_Unique_ID();
	int count = Game_Mode_Total();
	for (int index = 1; index <= count; index++) {
		MultiplayerGameMode * mode = MultiplayerGameMode::Get(index);
		if (mode != NULL) {
			id += mode->GetINI()->Get_Unique_ID();
		}
	}
	return id + Coop_Camp_Unique_ID();
}

// FUNCTION: GAMEMD 0x00679EC0
int RulesClass::Get_Art_Unique_ID(void)
{
	return ArtINI.Get_Unique_ID();
}

// FUNCTION: GAMEMD 0x00679ED0
int RulesClass::Get_AI_Unique_ID(void)
{
	return AIINI.Get_Unique_ID();
}

// FUNCTION: GAMEMD 0x00679EE0
void RulesClass::Load_Art_INI(void)
{
	ArtINI.Clear();
	CCFileClass art("ARTMD.INI");
	ArtINI.Load(art, false, false);
}

// FUNCTION: GAMEMD 0x00679F40
// INIClass::Is_Present

// TEMPLATE: GAMEMD 0x00679F70
// ??1?$TypeList@H@@UAE@XZ
template class VectorClass<int>;

class BuildingTypeClass;
class UnitTypeClass;
class AircraftTypeClass;
class InfantryTypeClass;

// TEMPLATE: GAMEMD 0x00679FA0
// ??1?$TypeList@PBVBuildingTypeClass@@@@UAE@XZ
// TEMPLATE: GAMEMD 0x0067B180
// ??4?$VectorClass@PBVBuildingTypeClass@@@@QAEAAV0@ABV0@@Z
template class VectorClass<BuildingTypeClass const *>;

// TEMPLATE: GAMEMD 0x00679FD0
// ??1?$TypeList@PBVUnitTypeClass@@@@UAE@XZ
template class VectorClass<UnitTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A000
// ??1?$TypeList@PBVAircraftTypeClass@@@@UAE@XZ
template class VectorClass<AircraftTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A030
// ??1?$TypeList@PBVInfantryTypeClass@@@@UAE@XZ
template class VectorClass<InfantryTypeClass const *>;

class TerrainTypeClass;
class VoxelAnimTypeClass;

// TEMPLATE: GAMEMD 0x0067A060
// ??1?$TypeList@PBVTerrainTypeClass@@@@UAE@XZ
template class VectorClass<TerrainTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A090
// ??4?$TypeList@H@@QAEAAV0@ABV0@@Z
template class TypeList<int>;

// TEMPLATE: GAMEMD 0x0067A110
// ??4?$TypeList@PBVBuildingTypeClass@@@@QAEAAV0@ABV0@@Z
template class TypeList<BuildingTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A190
// ??4?$TypeList@PBVUnitTypeClass@@@@QAEAAV0@ABV0@@Z
template class TypeList<UnitTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A210
// ??4?$TypeList@PBVAircraftTypeClass@@@@QAEAAV0@ABV0@@Z
template class TypeList<AircraftTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A290
// ??4?$TypeList@PBVInfantryTypeClass@@@@QAEAAV0@ABV0@@Z
template class TypeList<InfantryTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A310
// ??4?$TypeList@PBVTerrainTypeClass@@@@QAEAAV0@ABV0@@Z
template class TypeList<TerrainTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A390
// ??0?$TypeList@PBVVoxelAnimTypeClass@@@@QAE@XZ
// TEMPLATE: GAMEMD 0x0067A3C0
// ?Save@?$TypeList@PBVVoxelAnimTypeClass@@@@QBEXPAUIStream@@@Z
// TEMPLATE: GAMEMD 0x0067A410
// ?Clear@?$DynamicVectorClass@PBVVoxelAnimTypeClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0067A440
// ?ID@?$DynamicVectorClass@PBVVoxelAnimTypeClass@@@@UAEHPBQBVVoxelAnimTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067A460
// ?GetItem@?$VectorClass@PBVVoxelAnimTypeClass@@@@UBEPBVVoxelAnimTypeClass@@H@Z
template class TypeList<VoxelAnimTypeClass const *>;

class AnimTypeClass;
class SmudgeTypeClass;

// TEMPLATE: GAMEMD 0x0067A470
// ??0?$TypeList@PBVAnimTypeClass@@@@QAE@XZ
// TEMPLATE: GAMEMD 0x0067A4A0
// ?Save@?$TypeList@PBVAnimTypeClass@@@@QBEXPAUIStream@@@Z
template class TypeList<AnimTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A4F0
// ??0?$TypeList@H@@QAE@XZ
// TEMPLATE: GAMEMD 0x0067A520
// ?Save@?$TypeList@H@@QBEXPAUIStream@@@Z
// TEMPLATE: GAMEMD 0x0067A570
// ??4?$DynamicVectorClass@H@@QAEAAV0@ABV0@@Z
template class DynamicVectorClass<int>;

// TEMPLATE: GAMEMD 0x0067A600
// ??0?$TypeList@PBVSmudgeTypeClass@@@@QAE@XZ
// TEMPLATE: GAMEMD 0x0067A630
// ?Save@?$TypeList@PBVSmudgeTypeClass@@@@QBEXPAUIStream@@@Z
// TEMPLATE: GAMEMD 0x0067A680
// ?Clear@?$DynamicVectorClass@PBVSmudgeTypeClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0067A6B0
// ?ID@?$DynamicVectorClass@PBVSmudgeTypeClass@@@@UAEHPBQBVSmudgeTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067A6D0
// ?GetItem@?$VectorClass@PBVSmudgeTypeClass@@@@UBEPBVSmudgeTypeClass@@H@Z
template class TypeList<SmudgeTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A6E0
// ?Save@?$TypeList@PBVBuildingTypeClass@@@@QBEXPAUIStream@@@Z
template class TypeList<BuildingTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A730
// ?Count@?$DynamicVectorClass@PBVBuildingTypeClass@@@@QBEHXZ
template class DynamicVectorClass<BuildingTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A740
// ??0?$TypeList@PBVUnitTypeClass@@@@QAE@XZ
// TEMPLATE: GAMEMD 0x0067A770
// ?Save@?$TypeList@PBVUnitTypeClass@@@@QBEXPAUIStream@@@Z
template class TypeList<UnitTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A7C0
// ?Count@?$DynamicVectorClass@PBVUnitTypeClass@@@@QBEHXZ
template class DynamicVectorClass<UnitTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A7D0
// ?Save@?$TypeList@PBVAircraftTypeClass@@@@QBEXPAUIStream@@@Z
template class TypeList<AircraftTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A820
// ??0?$TypeList@PBVInfantryTypeClass@@@@QAE@XZ
// TEMPLATE: GAMEMD 0x0067A850
// ?Save@?$TypeList@PBVInfantryTypeClass@@@@QBEXPAUIStream@@@Z
template class TypeList<InfantryTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A8A0
// ?Count@?$DynamicVectorClass@PBVInfantryTypeClass@@@@QBEHXZ
template class DynamicVectorClass<InfantryTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067A8B0
// ??0?$TypeList@PBVTerrainTypeClass@@@@QAE@XZ
// TEMPLATE: GAMEMD 0x0067A8E0
// ?Save@?$TypeList@PBVTerrainTypeClass@@@@QBEXPAUIStream@@@Z
// TEMPLATE: GAMEMD 0x0067A930
// ?Clear@?$DynamicVectorClass@PBVTerrainTypeClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0067A960
// ?ID@?$DynamicVectorClass@PBVTerrainTypeClass@@@@UAEHPBQBVTerrainTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067A980
// ?GetItem@?$VectorClass@PBVTerrainTypeClass@@@@UBEPBVTerrainTypeClass@@H@Z
template class TypeList<TerrainTypeClass const *>;

// SYNTHETIC: GAMEMD 0x0067A990
// ??_G?$TypeList@PBVVoxelAnimTypeClass@@@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x0067C310
// ??0?$VectorClass@PBVVoxelAnimTypeClass@@@@QAE@HPBQBVVoxelAnimTypeClass@@@Z
template class VectorClass<VoxelAnimTypeClass const *>;

// SYNTHETIC: GAMEMD 0x0067A9E0
// ??_G?$TypeList@PBVSmudgeTypeClass@@@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x0067C3A0
// ??0?$VectorClass@PBVSmudgeTypeClass@@@@QAE@HPBQBVSmudgeTypeClass@@@Z
template class VectorClass<SmudgeTypeClass const *>;

// SYNTHETIC: GAMEMD 0x0067AA30
// ??_G?$TypeList@PBVTerrainTypeClass@@@@UAEPAXI@Z
template class TypeList<TerrainTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067AA80
// ??4?$VectorClass@PBVVoxelAnimTypeClass@@@@QAEAAV0@ABV0@@Z
// TEMPLATE: GAMEMD 0x0067AAF0
// ??8?$VectorClass@PBVVoxelAnimTypeClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0067AB30
// ?Resize@?$VectorClass@PBVVoxelAnimTypeClass@@@@UAE_NHPBQBVVoxelAnimTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067ABE0
// ?Clear@?$VectorClass@PBVVoxelAnimTypeClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0067AC10
// ?ID@?$VectorClass@PBVVoxelAnimTypeClass@@@@UAEHABQBVVoxelAnimTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067AC50
// ?ID@?$VectorClass@PBVVoxelAnimTypeClass@@@@UAEHPBQBVVoxelAnimTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067AC70
// ??0?$DynamicVectorClass@PBVVoxelAnimTypeClass@@@@QAE@IPBQBVVoxelAnimTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067ACD0
// ?Resize@?$DynamicVectorClass@PBVVoxelAnimTypeClass@@@@UAE_NHPBQBVVoxelAnimTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067AD80
// ?Add@?$DynamicVectorClass@PBVVoxelAnimTypeClass@@@@QAE_NABQBVVoxelAnimTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067C1F0
// ??0?$TypeList@PBVVoxelAnimTypeClass@@@@QAE@ABV0@@Z
// TEMPLATE: GAMEMD 0x0067C360
// ?Delete_Index@?$DynamicVectorClass@PBVAnimTypeClass@@@@QAE_NH@Z
template class DynamicVectorClass<VoxelAnimTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067ADD0
// ?ID@?$DynamicVectorClass@PBVVoxelAnimTypeClass@@@@UAEHABQBVVoxelAnimTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067AE00
// ??4?$VectorClass@PBVSmudgeTypeClass@@@@QAEAAV0@ABV0@@Z
// TEMPLATE: GAMEMD 0x0067AE70
// ??8?$VectorClass@PBVSmudgeTypeClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0067AEB0
// ?Resize@?$VectorClass@PBVSmudgeTypeClass@@@@UAE_NHPBQBVSmudgeTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067AF60
// ?Clear@?$VectorClass@PBVSmudgeTypeClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0067AF90
// ?ID@?$VectorClass@PBVSmudgeTypeClass@@@@UAEHABQBVSmudgeTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067AFD0
// ?ID@?$VectorClass@PBVSmudgeTypeClass@@@@UAEHPBQBVSmudgeTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067AFF0
// ??0?$DynamicVectorClass@PBVSmudgeTypeClass@@@@QAE@IPBQBVSmudgeTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067B050
// ?Resize@?$DynamicVectorClass@PBVSmudgeTypeClass@@@@UAE_NHPBQBVSmudgeTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067B100
// ?Add@?$DynamicVectorClass@PBVSmudgeTypeClass@@@@QAE_NABQBVSmudgeTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067B150
// ?ID@?$DynamicVectorClass@PBVSmudgeTypeClass@@@@UAEHABQBVSmudgeTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067C280
// ??0?$TypeList@PBVSmudgeTypeClass@@@@QAE@ABV0@@Z
// TEMPLATE: GAMEMD 0x0067C3F0
// ?Delete_Index@?$DynamicVectorClass@PBVInfantryTypeClass@@@@QAE_NH@Z
template class DynamicVectorClass<SmudgeTypeClass const *>;

// TEMPLATE: GAMEMD 0x0067B1F0
// ??8?$VectorClass@PBVTerrainTypeClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0067B230
// ?Resize@?$VectorClass@PBVTerrainTypeClass@@@@UAE_NHPBQBVTerrainTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067B2E0
// ?Clear@?$VectorClass@PBVTerrainTypeClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0067B310
// ?ID@?$VectorClass@PBVTerrainTypeClass@@@@UAEHABQBVTerrainTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067B350
// ?ID@?$VectorClass@PBVTerrainTypeClass@@@@UAEHPBQBVTerrainTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067B370
// ??0?$DynamicVectorClass@PBVTerrainTypeClass@@@@QAE@IPBQBVTerrainTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067B3D0
// ?Resize@?$DynamicVectorClass@PBVTerrainTypeClass@@@@UAE_NHPBQBVTerrainTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067B480
// ?Add@?$DynamicVectorClass@PBVTerrainTypeClass@@@@QAE_NABQBVTerrainTypeClass@@@Z
// TEMPLATE: GAMEMD 0x0067B4D0
// ?ID@?$DynamicVectorClass@PBVTerrainTypeClass@@@@UAEHABQBVTerrainTypeClass@@@Z
template class DynamicVectorClass<TerrainTypeClass const *>;

// FUNCTION: GAMEMD 0x0067B500
// ?TGet_Class@@YIPBVWarheadTypeClass@@ABVCCINIClass@@PBD1PBV1@@Z
template WarheadTypeClass const * TGet_Class<WarheadTypeClass const>(CCINIClass const &, char const *, char const *, WarheadTypeClass const *);

// TEMPLATE: GAMEMD 0x0067B550
// ?TGet_TypeList@@YI?AV?$TypeList@PBVBuildingTypeClass@@@@ABVCCINIClass@@PBD1ABV1@@Z

// TEMPLATE: GAMEMD 0x0067B720
// ?TGet_TypeList@@YI?AV?$TypeList@PBVUnitTypeClass@@@@ABVCCINIClass@@PBD1ABV1@@Z

// TEMPLATE: GAMEMD 0x0067B8F0
// ?TGet_TypeList@@YI?AV?$TypeList@PBVAircraftTypeClass@@@@ABVCCINIClass@@PBD1ABV1@@Z

// FUNCTION: GAMEMD 0x0067BAC0
// ?TGet_Class@@YIPBVInfantryTypeClass@@ABVCCINIClass@@PBD1PBV1@@Z
template InfantryTypeClass const * TGet_Class<InfantryTypeClass const>(CCINIClass const &, char const *, char const *, InfantryTypeClass const *);

// TEMPLATE: GAMEMD 0x0067BB10
// ?TGet_TypeList@@YI?AV?$TypeList@PBVInfantryTypeClass@@@@ABVCCINIClass@@PBD1ABV1@@Z

// FUNCTION: GAMEMD 0x0067BCE0
// ?TGet_Class@@YIPBVBuildingTypeClass@@ABVCCINIClass@@PBD1PBV1@@Z
template BuildingTypeClass const * TGet_Class<BuildingTypeClass const>(CCINIClass const &, char const *, char const *, BuildingTypeClass const *);

// FUNCTION: GAMEMD 0x0067BD30
// ?TGet_Class@@YIPBVAircraftTypeClass@@ABVCCINIClass@@PBD1PBV1@@Z
template AircraftTypeClass const * TGet_Class<AircraftTypeClass const>(CCINIClass const &, char const *, char const *, AircraftTypeClass const *);

// FUNCTION: GAMEMD 0x0067BD80
// ?TGet_Class@@YIPBVTerrainTypeClass@@ABVCCINIClass@@PBD1PBV1@@Z
template TerrainTypeClass const * TGet_Class<TerrainTypeClass const>(CCINIClass const &, char const *, char const *, TerrainTypeClass const *);

// TEMPLATE: GAMEMD 0x0067BDD0
// ?TGet_TypeList@@YI?AV?$TypeList@PBVTerrainTypeClass@@@@ABVCCINIClass@@PBD1ABV1@@Z

// TEMPLATE: GAMEMD 0x0067BFA0
// ??4?$VectorClass@PBVTerrainTypeClass@@@@QAEAAV0@ABV0@@Z

// SYNTHETIC: GAMEMD 0x0067C010
// ??_G?$VectorClass@PBVVoxelAnimTypeClass@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x0067C060
// ??_G?$DynamicVectorClass@PBVVoxelAnimTypeClass@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x0067C0B0
// ??_G?$VectorClass@PBVSmudgeTypeClass@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x0067C100
// ??_G?$DynamicVectorClass@PBVSmudgeTypeClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0067C150
// ??_G?$VectorClass@PBVTerrainTypeClass@@@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x0067C430
// ??0?$VectorClass@PBVTerrainTypeClass@@@@QAE@HPBQBVTerrainTypeClass@@@Z
template class VectorClass<TerrainTypeClass const *>;

// SYNTHETIC: GAMEMD 0x0067C1A0
// ??_G?$DynamicVectorClass@PBVTerrainTypeClass@@@@UAEPAXI@Z
template class DynamicVectorClass<TerrainTypeClass const *>;

DynamicVectorClass<VoxelAnimTypeClass const *> * Copy_Voxel_Vector(DynamicVectorClass<VoxelAnimTypeClass const *> const & src)
{
	return new DynamicVectorClass<VoxelAnimTypeClass const *>(src);
}

DynamicVectorClass<SmudgeTypeClass const *> * Copy_Smudge_Vector(DynamicVectorClass<SmudgeTypeClass const *> const & src)
{
	return new DynamicVectorClass<SmudgeTypeClass const *>(src);
}
