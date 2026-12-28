// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#define INCLUDE_COM
#include "always.h"
#include "geometry.h"
#include "globals.h"
#include "taction.h"
#include "_keyboar.h"
#include "_map.h"
#include "_rtti.h"
#include "_rules.h"
#include "_tactica.h"
#include "_weapon.h"
#include "_xmouse.h"
#include "anim.h"
#include "blight.h"
#include "building.h"
#include "builtype.h"
#include "bullet.h"
#include "ccrand.h"
#include "cell.h"
#include "combat.h"
#include "empulse.h"
#include "foot.h"
#include "house.h"
#include "houstype.h"
#include "incdec.h"
#include "infantry.h"
#include "ion.h"
#include "ionblast.h"
#include "map.h"
#include "movie.h"
#include "stringtable.h"
#include "partsys.h"
#include "reinf.h"
#include "revent.h"
#include "rules.h"
#include "scenario.h"
#include "session.h"
#include "sun.h"
#include "super.h"
#include "suprtype.h"
#include "swizzle.h"
#include "tactical.h"
#include "tag.h"
#include "tagtype.h"
#include "team.h"
#include "teamtype.h"
#include "theme.h"
#include "tracker.h"
#include "trigger.h"
#include "trigtype.h"
#include "vanim.h"
#include "vector.h"
#include "velocity.h"
#include "voc.h"
#include "vox.h"
#include "warhead.h"
#include "waypoint.h"
#include "weapon.h"
#include "draw.hh"
#include "need.hh"
#include "ra2enums.h"
#include <cstdio>

char const * __fastcall Voc_Name(int index);
bool __fastcall Do_Chrono_Reinforcements(TeamTypeClass const * teamtype, WAYPOINT wp);
void __fastcall Hold_Scenario(int seconds);

void __fastcall RecalcLighting(int r, int g, int b, bool tint);
void __fastcall Clear_Smudges(MapClass * map);
int MeteorShowerCounts[SHOWER_COUNT] = {1, 5, 9, 15};
BulletClass * __fastcall Create_Bullet(BulletTypeClass const * type, AbstractClass * target, TechnoClass * owner, int damage, WarheadTypeClass const * warhead, int speed, bool bright);
bool __fastcall Index_IsMP(int index);
#include "chronoscreen.h"
#include "audattr.h"
#include "voxtype.hh"

// How the parameter of an action is written in the INI file.
enum ParamCodeType {
	PARAM_CODE_OTHER,
	PARAM_CODE_TEAM,
	PARAM_CODE_TRIGGER,
	PARAM_CODE_TAG,
	PARAM_CODE_TEXT,
	PARAM_CODE_TEAM_AND_TIME,
	PARAM_CODE_SPEECH,
	PARAM_CODE_SOUND,
	PARAM_CODE_THEME,
	PARAM_CODE_NUMBER_AND_TECHNO,
	PARAM_CODE_BUILDING_AND_LOCATION,
	PARAM_CODE_NUMBER_AND_SUPER
};

HouseClass * __fastcall FindByPlayerAt(int index);

DynamicVectorClass<TActionClass *> Actions;

void __fastcall Load_Interface_Art(void);
void __fastcall Free_Interface_Art(void);
void __fastcall Toggle_Display_Mode(bool enable);
void __fastcall Play_Movie(VQType movie, ThemeType theme, bool clrscrn_after, bool stretch, bool clrscrn_before);

void __fastcall Sound_Stop_At(Coord const * coord, int mask);
void __fastcall Play_Ingame_Movie(VQType movie, bool pause);

void __fastcall Lock_Scenario_Input(void);
extern bool IgnoreInput;
void __fastcall Center_On_Base(void);

VoxType __fastcall Vox_From_Name(char const * name);

// FUNCTION: GAMEMD 0x00642740
// ??0Coord@@QAE@ABVCell@@H@Z

// SYNTHETIC: GAMEMD 0x006DCD70 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x006DCDA0 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x006DCDC0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x006DCDE0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x006DCE00 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x006DCE20 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x006DCE40 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x006DCE80 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x006DCEB0 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x006DCEE0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x006DCF10 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x006DCF20 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x006DCF40 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x006DCF60 SYMBOL
// _$E41
// SYNTHETIC: GAMEMD 0x006DCF80 SYMBOL
// _$E166
// SYNTHETIC: GAMEMD 0x006DCFC0 SYMBOL
// _$E164
// FUNCTION: GAMEMD 0x006DD000
TActionClass::TActionClass(void) :
	HeapID(-1),
	Next(NULL),
	Action(TACTION_NONE),
	Team(NULL),
	TriggerRect(0,0,0,0),
	EffectLocation(0),
	Value2(0),
	Tag(NULL),
	Trigger(NULL),
	TechnoID()
{
	Actions.Add(this);
	HeapID = Actions.ID(this);

	AbstractTypePtrTracker.Add(this);
	EventActionPtrTracker.Add(this);
	Text[0] = 0;
	Data.Value = 0;
}

// FUNCTION: GAMEMD 0x006DD180
TActionClass::TActionClass(NoInitClass const & x) :
	BASECLASS(x),
	TechnoID(x)
{
}

// FUNCTION: GAMEMD 0x006DD1B0
TActionClass::~TActionClass(void)
{
	Detach_This_From_All(this, true);

	AbstractTypePtrTracker.Delete(this);
	EventActionPtrTracker.Delete(this);
	Actions.Delete(this);
	Text[0] = 0;
}

// FUNCTION: GAMEMD 0x006DD2C0
void TActionClass::Detach(AbstractClass const * target, bool all)
{
	if (Next == target) {
		Next = Next->Next;
	}
	if (Team == target) {
		Team = NULL;
	}
	if (Trigger == target) {
		Trigger = NULL;
	}
	if (Tag == target) {
		Tag = NULL;
	}
}

// FUNCTION: GAMEMD 0x006DD300
void TActionClass::Build_INI_Entry(char * ptr) const
{
	int mode = Action_Needs(Action);
	int val = Data.Value;
	int type = PARAM_CODE_OTHER;
	char const * str = NULL;
	int super = 0;
	int amount = 0;

	if (mode == NEED_BUILDING_AND_NUMBER) {
		type = PARAM_CODE_NUMBER_AND_TECHNO;
		str = TechnoID;
	} else if (mode == NEED_NUMBER_AND_SUPER) {
		type = PARAM_CODE_NUMBER_AND_SUPER;
		super = val;
		amount = Value2;
	} else if (mode == NEED_NUMBER_AND_TECHNO) {
		type = PARAM_CODE_NUMBER_AND_TECHNO;
		str = TechnoID;
	} else if (mode == NEED_BUILDING_AND_LOCATION) {
		type = PARAM_CODE_BUILDING_AND_LOCATION;
		str = TechnoID;
	} else if (Team != NULL && mode == NEED_TEAM_AND_TIME) {
		val = Team->HeapID;
		type = PARAM_CODE_TEAM_AND_TIME;
		str = Team->IniName;
	} else if (Team != NULL && (mode == NEED_TEAM || mode == NEED_TEAM_AND_LOCATION)) {
		val = Team->HeapID;
		type = PARAM_CODE_TEAM;
		str = Team->IniName;
	} else if (Trigger != NULL && mode == NEED_TRIGGER) {
		val = Trigger->HeapID;
		type = PARAM_CODE_TRIGGER;
		str = Trigger->IniName;
	} else if (Tag != NULL && mode == NEED_TAG) {
		val = Tag->HeapID;
		type = PARAM_CODE_TAG;
		str = Tag->IniName;
	} else if (mode == NEED_TEXT) {
		type = PARAM_CODE_TEXT;
		str = Text;
		if (!*str || !str) {
			str = "-1";
		}
	} else if (mode == NEED_SPEECH) {
		type = PARAM_CODE_SPEECH;
		str = Speech_Name((VoxType)val);
	} else if (mode == NEED_SOUND || mode == NEED_SOUND_AND_LOCATION) {
		type = PARAM_CODE_SOUND;
		str = Voc_Name(val);
	} else if (mode == NEED_THEME) {
		type = PARAM_CODE_THEME;
		str = Theme.INI_Name((ThemeType)val);
	}

	ptr += strlen(ptr);
	if (type == PARAM_CODE_NUMBER_AND_SUPER) {
		sprintf(ptr, "%d,%d,%d,%d,%d,%d,%d,%d", Action, type, super, TriggerRect.X, TriggerRect.Y, TriggerRect.Width, TriggerRect.Height, amount);
	} else if (type == PARAM_CODE_BUILDING_AND_LOCATION) {
		sprintf(ptr, "%d,%d,%s,%d,%d,%d,%d,%s", Action, type, str, TriggerRect.X, TriggerRect.Y, TriggerRect.Width, TriggerRect.Height, Waypoint_To_Name(EffectLocation));
	} else if (type == PARAM_CODE_TEAM_AND_TIME || type == PARAM_CODE_NUMBER_AND_TECHNO) {
		sprintf(ptr, "%d,%d,%s,%d,%d,%d,%d,%d", Action, type, str, TriggerRect.X, TriggerRect.Y, TriggerRect.Width, TriggerRect.Height, Data.Value);
	} else if (type != PARAM_CODE_OTHER) {
		sprintf(ptr, "%d,%d,%s,%d,%d,%d,%d,%s", Action, type, str, TriggerRect.X, TriggerRect.Y, TriggerRect.Width, TriggerRect.Height, Waypoint_To_Name(EffectLocation));
	} else {
		sprintf(ptr, "%d,%d,%d,%d,%d,%d,%d,%s", Action, PARAM_CODE_OTHER, val, TriggerRect.X, TriggerRect.Y, TriggerRect.Width, TriggerRect.Height, Waypoint_To_Name(EffectLocation));
	}
}

// FUNCTION: GAMEMD 0x006DD5B0
void TActionClass::Read_INI(void)
{
	Data.Value = 0;
	Action = TActionType(atoi(strtok(NULL, ",")));
	int code = atoi(strtok(NULL, ","));
	char * text = strtok(NULL, ",");
	int val = atoi(text);

	switch (code) {
		case PARAM_CODE_OTHER:
		case PARAM_CODE_NUMBER_AND_SUPER:
			Data.Value = val;
			break;

		case PARAM_CODE_TEAM:
		case PARAM_CODE_TEAM_AND_TIME:
			if (val == -1) {
				Team = NULL;
			} else if (strlen(text) < 3) {
				Team = TeamTypes[val];
			} else {
				Team = TeamTypeClass::Find_Or_Make(text);
			}
			break;

		case PARAM_CODE_TRIGGER:
			if (val == -1) {
				Trigger = NULL;
			} else if (strlen(text) < 3) {
				Trigger = TriggerTypes[val];
			} else {
				Trigger = TriggerTypeClass::Find_Or_Make(text);
			}
			break;

		case PARAM_CODE_TAG:
			if (val == -1) {
				Tag = NULL;
			} else if (strlen(text) < 3) {
				Tag = TagTypes[val];
			} else {
				Tag = TagTypeClass::Find_Or_Make(text);
			}
			break;

		case PARAM_CODE_TEXT:
			if (val == -1) {
				Text[0] = 0;
			} else {
				char * src = text;
				Text[0] = 0;
				if (src != NULL) {
					while (*src && (unsigned char)*src <= ' ') {
						src++;
					}
					if (*src) {
						strncpy(Text, src, sizeof(Text) - 1);
						Text[sizeof(Text) - 1] = 0;
						int len = strlen(Text);
						while (len != 0 && (unsigned char)Text[len - 1] <= ' ') {
							len--;
						}
						Text[len] = 0;
					}
				}
			}
			break;

		case PARAM_CODE_SPEECH:
			Data.Value = Vox_From_Name(text);
			break;

		case PARAM_CODE_SOUND:
			Data.Value = VocClass::From_Name(text);
			break;

		case PARAM_CODE_THEME:
			Data.Value = Theme.From_Name(text);
			break;

		case PARAM_CODE_NUMBER_AND_TECHNO:
		case PARAM_CODE_BUILDING_AND_LOCATION:
			TechnoID = TStringID<24>(text);
			break;
	}

	TriggerRect.X = atoi(strtok(NULL, ","));
	TriggerRect.Y = atoi(strtok(NULL, ","));
	TriggerRect.Width = atoi(strtok(NULL, ","));
	TriggerRect.Height = atoi(strtok(NULL, ","));
	char * temp = strtok(NULL, ",");
	if (temp != NULL) {
		if (code == PARAM_CODE_TEAM_AND_TIME) {
			Data.Value = atoi(temp);
		} else if (code == PARAM_CODE_NUMBER_AND_TECHNO) {
			Data.Value = atoi(temp);
		} else if (code == PARAM_CODE_NUMBER_AND_SUPER) {
			Value2 = atoi(temp);
		} else {
			EffectLocation = Waypoint_From_Name(temp);
		}
	}
}

// FUNCTION: GAMEMD 0x006DD8B0
bool TActionClass::operator() (HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell)
{
	bool success = true;

	if (object != NULL && !object->IsActive) {
		object = NULL;
	}

	switch (Action) {
		case TACTION_TOGGLE_TRAIN_CARGO: success = TAction_TOGGLE_TRAIN_CARGO(house, object, trig, cell); break;
		case TACTION_ION_CANNON: success = TAction_ION_CANNON(house, object, trig, cell); break;
		case TACTION_MULTI_MISSILE: success = TAction_MULTI_MISSILE(house, object, trig, cell); break;
		case TACTION_LIGHTNING_STORM: success = TAction_LIGHTNING_STORM(house, object, trig, cell); break;
		case TACTION_CHEM_MISSILE: success = TAction_CHEM_MISSILE(house, object, trig, cell); break;
		case TACTION_CHANGE_ZOOM:
		case TACTION_ACTIVATE_FIRESTORM:
		case TACTION_DEACTIVATE_FIRESTORM: success = TAction_DEACTIVATE_FIRESTORM(house, object, trig, cell); break;
		case TACTION_GO_BERZERK: success = TAction_GO_BERZERK(house, object, trig, cell); break;
		case TACTION_WAKEUP_SELF: success = TAction_WAKEUP_SELF(house, object, trig, cell); break;
		case TACTION_VEIN_GROWTH: success = TAction_VEIN_GROWTH(house, object, trig, cell); break;
		case TACTION_TIB_GROWTH: success = TAction_TIB_GROWTH(house, object, trig, cell); break;
		case TACTION_ICE_GROWTH: success = TAction_ICE_GROWTH(house, object, trig, cell); break;
		case TACTION_WAKEUP_ALL_SLEEP: success = TAction_WAKEUP_ALL_SLEEP(house, object, trig, cell); break;
		case TACTION_WAKEUP_ALL_HARMLESS: success = TAction_WAKEUP_ALL_HARMLESS(house, object, trig, cell); break;
		case TACTION_WAKEUP_GROUP: success = TAction_WAKEUP_GROUP(house, object, trig, cell); break;
		case TACTION_ANNOUNCE_WIN: success = TAction_ANNOUNCE_WIN(house, object, trig, cell); break;
		case TACTION_ANNOUNCE_LOSE: success = TAction_ANNOUNCE_LOSE(house, object, trig, cell); break;
		case TACTION_FORCE_END: success = TAction_FORCE_END(house, object, trig, cell); break;
		case TACTION_DAMAGE: success = TAction_DAMAGE(house, object, trig, cell); break;
		case TACTION_LIGHT_SMALL: success = TAction_LIGHT_SMALL(house, object, trig, cell); break;
		case TACTION_LIGHT_MEDIUM: success = TAction_LIGHT_MEDIUM(house, object, trig, cell); break;
		case TACTION_LIGHT_LARGE: success = TAction_LIGHT_LARGE(house, object, trig, cell); break;
		case TACTION_SELL_ATTACHED: success = TAction_SELL_ATTACHED(house, object, trig, cell); break;
		case TACTION_TURN_OFF_ATTACHED: success = TAction_TURN_OFF_ATTACHED(house, object, trig, cell); break;
		case TACTION_TURN_ON_ATTACHED: success = TAction_TURN_ON_ATTACHED(house, object, trig, cell); break;
		case TACTION_CHANGE_HOUSE: success = TAction_CHANGE_HOUSE(house, object, trig, cell); break;
		case TACTION_ALL_CHANGE_HOUSE: success = TAction_ALL_CHANGE_HOUSE(house, object, trig, cell); break;
		case TACTION_TEXT_TRIGGER: success = TAction_TEXT_TRIGGER(house, object, trig, cell); break;
		case TACTION_MAKE_ALLY: success = TAction_MAKE_ALLY(house, object, trig, cell); break;
		case TACTION_MAKE_ENEMY: success = TAction_MAKE_ENEMY(house, object, trig, cell); break;
		case TACTION_PREFERRED_TARGET: success = TAction_PREFERRED_TARGET(house, object, trig, cell); break;
		case TACTION_BASE_BUILDING: success = TAction_BASE_BUILDING(house, object, trig, cell); break;
		case TACTION_CREEP_SHADOW: success = TAction_CREEP_SHADOW(house, object, trig, cell); break;
		case TACTION_SET_GLOBAL: success = TAction_SET_GLOBAL(house, object, trig, cell); break;
		case TACTION_CLEAR_GLOBAL: success = TAction_CLEAR_GLOBAL(house, object, trig, cell); break;
		case TACTION_REDUCE_TIBERIUM: success = TAction_REDUCE_TIBERIUM(house, object, trig, cell); break;
		case TACTION_REVEAL_SOME: success = TAction_REVEAL_SOME(house, object, trig, cell); break;
		case TACTION_REVEAL_ZONE: success = TAction_REVEAL_ZONE(house, object, trig, cell); break;
		case TACTION_REVEAL_ALL: success = TAction_REVEAL_ALL(house, object, trig, cell); break;
		case TACTION_START_TIMER: success = TAction_START_TIMER(house, object, trig, cell); break;
		case TACTION_STOP_TIMER: success = TAction_STOP_TIMER(house, object, trig, cell); break;
		case TACTION_ADD_TIMER: success = TAction_ADD_TIMER(house, object, trig, cell); break;
		case TACTION_SUB_TIMER: success = TAction_SUB_TIMER(house, object, trig, cell); break;
		case TACTION_SET_TIMER: success = TAction_SET_TIMER(house, object, trig, cell); break;
		case TACTION_SET_TIMER_TEXT: success = TAction_SET_TIMER_TEXT(house, object, trig, cell); break;
		case TACTION_PLAY_MOVIE: success = TAction_PLAY_MOVIE(house, object, trig, cell); break;
		case TACTION_PLAY_SOUND: success = TAction_PLAY_SOUND(house, object, trig, cell); break;
		case TACTION_PLAY_SOUND_RANDOM: success = TAction_PLAY_SOUND_RANDOM(house, object, trig, cell); break;
		case TACTION_PLAY_SOUND_AT: success = TAction_PLAY_SOUND_AT(house, object, trig, cell); break;
		case TACTION_REVEAL_AROUND_WAYPOINT: success = TAction_REVEAL_AROUND_WAYPOINT(house, object, trig, cell); break;
		case TACTION_PLAY_MUSIC: success = TAction_PLAY_MUSIC(house, object, trig, cell); break;
		case TACTION_PLAY_SPEECH: success = TAction_PLAY_SPEECH(house, object, trig, cell); break;
		case TACTION_1_SPECIAL: success = TAction_1_SPECIAL(house, object, trig, cell); break;
		case TACTION_FULL_SPECIAL: success = TAction_FULL_SPECIAL(house, object, trig, cell); break;
		case TACTION_DZ: success = TAction_DZ(house, object, trig, cell); break;
		case TACTION_WIN: success = TAction_WIN(house, object, trig, cell); break;
		case TACTION_LOSE: success = TAction_LOSE(house, object, trig, cell); break;
		case TACTION_BEGIN_PRODUCTION: success = TAction_BEGIN_PRODUCTION(house, object, trig, cell); break;
		case TACTION_FIRE_SALE: success = TAction_FIRE_SALE(house, object, trig, cell); break;
		case TACTION_AUTOCREATE: success = TAction_AUTOCREATE(house, object, trig, cell); break;
		case TACTION_CREATE_TEAM: success = TAction_CREATE_TEAM(house, object, trig, cell); break;
		case TACTION_DESTROY_TEAM: success = TAction_DESTROY_TEAM(house, object, trig, cell); break;
		case TACTION_REINFORCEMENTS: success = TAction_REINFORCEMENTS(house, object, trig, cell); break;
		case TACTION_REINFORCEMENTS_SPECIAL: success = TAction_REINFORCEMENTS_SPECIAL(house, object, trig, cell); break;
		case TACTION_ALL_HUNT: success = TAction_ALL_HUNT(house, object, trig, cell); break;
		case TACTION_DESTROY_OBJECT: success = TAction_DESTROY_OBJECT(house, object, trig, cell); break;
		case TACTION_RESIZE_PLAYER_VIEW: success = TAction_RESIZE_PLAYER_VIEW(house, object, trig, cell); break;
		case TACTION_PLAY_ANIM: success = TAction_PLAY_ANIM(house, object, trig, cell); break;
		case TACTION_DO_EXPLOSION: success = TAction_DO_EXPLOSION(house, object, trig, cell); break;
		case TACTION_METEOR_IMPACT: success = TAction_METEOR_IMPACT(house, object, trig, cell); break;
		case TACTION_ION_STORM_START: success = TAction_ION_STORM_START(house, object, trig, cell); break;
		case TACTION_ION_STORM_STOP: success = TAction_ION_STORM_STOP(house, object, trig, cell); break;
		case TACTION_LOCK_INPUT: success = TAction_CLEAR_MODES(house, object, trig, cell); break;
		case TACTION_UNLOCK_INPUT: success = TAction_UNLOCK_INPUT(house, object, trig, cell); break;
		case TACTION_CENTER_VIEWPOINT: success = TAction_CENTER_VIEWPOINT(house, object, trig, cell); break;
		case TACTION_ZOOM_IN: success = TAction_ZOOM_IN(house, object, trig, cell); break;
		case TACTION_ZOOM_OUT: success = TAction_ZOOM_OUT(house, object, trig, cell); break;
		case TACTION_RESHROUD: success = TAction_RESHROUD(house, object, trig, cell); break;
		case TACTION_CHANGE_SPOTLIGHT_BEHAVIOR: success = TAction_CHANGE_SPOTLIGHT_BEHAVIOR(house, object, trig, cell); break;
		case TACTION_DESTROY_TRIGGER: success = TAction_DESTROY_TRIGGER(house, object, trig, cell); break;
		case TACTION_DESTROY_TAG: success = TAction_DESTROY_TAG(house, object, trig, cell); break;
		case TACTION_FORCE_TRIGGER: success = TAction_FORCE_TRIGGER(house, object, trig, cell); break;
		case TACTION_ENABLE_TRIGGER: success = TAction_ENABLE_TRIGGER(house, object, trig, cell); break;
		case TACTION_DISABLE_TRIGGER: success = TAction_DISABLE_TRIGGER(house, object, trig, cell); break;
		case TACTION_RADAR_EVENT: success = TAction_RADAR_EVENT(house, object, trig, cell); break;
		case TACTION_SET_LOCAL: success = TAction_SET_LOCAL(house, object, trig, cell); break;
		case TACTION_CLEAR_LOCAL: success = TAction_CLEAR_LOCAL(house, object, trig, cell); break;
		case TACTION_METEOR_SHOWER: success = TAction_METEOR_SHOWER(house, object, trig, cell); break;
		case TACTION_SET_AMBIENT_STEP: success = TAction_SET_AMBIENT_STEP(house, object, trig, cell); break;
		case TACTION_SET_AMBIENT_RATE: success = TAction_SET_AMBIENT_RATE(house, object, trig, cell); break;
		case TACTION_SET_AMBIENT_LIGHT: success = TAction_SET_AMBIENT_LIGHT(house, object, trig, cell); break;
		case TACTION_BEGIN_AI_TRIGGERS: success = TAction_BEGIN_AI_TRIGGERS(house, object, trig, cell); break;
		case TACTION_STOP_AI_TRIGGERS: success = TAction_STOP_AI_TRIGGERS(house, object, trig, cell); break;
		case TACTION_SET_AI_TRIGGER_TEAM_RATIO: success = TAction_SET_AI_TRIGGER_TEAM_RATIO(house, object, trig, cell); break;
		case TACTION_SET_TEAM_AIRCRAFT_RATIO: success = TAction_SET_TEAM_AIRCRAFT_RATIO(house, object, trig, cell); break;
		case TACTION_SET_TEAM_INFANTRY_RATIO: success = TAction_SET_TEAM_INFANTRY_RATIO(house, object, trig, cell); break;
		case TACTION_SET_TEAM_UNIT_RATIO: success = TAction_SET_TEAM_UNIT_RATIO(house, object, trig, cell); break;
		case TACTION_PARTICLE_ANIM: success = TAction_PARTICLE_ANIM(house, object, trig, cell); break;
		case TACTION_REMOVE_PARTICLE_ANIM: success = TAction_REMOVE_PARTICLE_ANIM(house, object, trig, cell); break;
		case TACTION_ION_LIGHTNING_STRIKE: success = TAction_ION_LIGHTNING_STRIKE(house, object, trig, cell); break;
		case TACTION_PLAY_INGAME_MOVIE: success = TAction_PLAY_INGAME_MOVIE(house, object, trig, cell); break;
		case TACTION_FLASH_TEAM: success = TAction_FLASH_TEAM(house, object, trig, cell); break;
		case TACTION_TALK_BUBBLE: success = TAction_TALK_BUBBLE(house, object, trig, cell); break;
		case TACTION_SET_TECH_LEVEL: success = TAction_SET_TECH_LEVEL(house, object, trig, cell); break;
		case TACTION_CHRONO_IN_TEAM: success = TAction_CHRONO_IN_TEAM(house, object, trig, cell); break;
		case TACTION_CREATE_CRATE: success = TAction_CREATE_CRATE(house, object, trig, cell); break;
		case TACTION_IRON_CURTAIN: success = TAction_IRON_CURTAIN(house, object, trig, cell); break;
		case TACTION_PAUSE_SCENARIO: success = TAction_PAUSE_SCENARIO(house, object, trig, cell); break;
		case TACTION_EJECT_OCCUPANTS: success = TAction_EJECT_OCCUPANTS(house, object, trig, cell); break;
		case TACTION_JUMP_VIEWPOINT: success = TAction_JUMP_VIEWPOINT(house, object, trig, cell); break;
		case TACTION_CHEER: success = TAction_CHEER(house, object, trig, cell); break;
		case TACTION_SWITCH_TAB: success = TAction_SWITCH_TAB(house, object, trig, cell); break;
		case TACTION_FLASH_CAMEO: success = TAction_FlashCameo(house, object, trig, cell); break;
		case TACTION_STOP_SOUND_AT: success = TAction_STOP_SOUND_AT(house, object, trig, cell); break;
		case TACTION_PLAY_INGAME_MOVIE_PAUSE: success = TAction_PLAY_INGAME_MOVIE_PAUSE(house, object, trig, cell); break;
		case TACTION_CLEAR_SMUDGES: success = TAction_CLEAR_SMUDGES(house, object, trig, cell); break;
		case TACTION_DESTROY_ALL_OBJECTS: success = TAction_DESTROY_ALL_OBJECTS(house, object, trig, cell); break;
		case TACTION_DESTROY_ALL_BUILDINGS: success = TAction_DESTROY_ALL_BUILDINGS(house, object, trig, cell); break;
		case TACTION_DESTROY_ALL_NON_NAVAL_UNITS: success = TAction_DESTROY_ALL_NON_NAVAL_UNITS(house, object, trig, cell); break;
		case TACTION_DESTROY_ALL_NAVAL_UNITS: success = TAction_DESTROY_ALL_NAVAL_UNITS(house, object, trig, cell); break;
		case TACTION_MIND_CONTROL_BUILDINGS: success = TAction_MIND_CONTROL_BUILDINGS(house, object, trig, cell); break;
		case TACTION_RELINQUISH_BUILDINGS: success = TAction_RELINQUISH_BUILDINGS(house, object, trig, cell); break;
		case TACTION_CREATE_BUILDING_AT: success = TAction_CreateBuildingAt(house, object, trig, cell); break;
		case TACTION_RESTORE_STARTING_UNITS: success = TAction_RESTORE_STARTING_UNITS(house, object, trig, cell); break;
		case TACTION_SET_CHRONO_SCREEN_EFFECT: success = TAction_SET_CHRONO_SCREEN_EFFECT(house, object, trig, cell); break;
		case TACTION_TELEPORT_HOUSE: success = TAction_TELEPORT_HOUSE(house, object, trig, cell); break;
		case TACTION_SET_SW_CHARGE_LEVEL: success = TAction_SetSWChargeLevel(house, object, trig, cell); break;
		case TACTION_RESTORE_STARTING_BUILDINGS: success = TAction_RESTORE_STARTING_BUILDINGS(house, object, trig, cell); break;
		case TACTION_FLASH_BUILDINGS_OF_TYPE: success = TAction_FlashBuildingsOfType(house, object, trig, cell); break;
		case TACTION_SET_SW_RECHARGE_TIME: success = TAction_SetSWRechargeTime(house, object, trig, cell); break;
		case TACTION_RESET_SW_RECHARGE_TIME: success = TAction_ResetSWRechargeTime(house, object, trig, cell); break;
		case TACTION_RESET_SW: success = TAction_ResetSW(house, object, trig, cell); break;
		case TACTION_SET_PREFERRED_TARGET_CELL: success = TAction_SetPreferredTargetCell(house, object, trig, cell); break;
		case TACTION_RESET_TARGET_CELL: success = TAction_ResetTargetCell(house, object, trig, cell); break;
		case TACTION_SET_BASE_CENTER: success = TAction_SetBaseCenter(house, object, trig, cell); break;
		case TACTION_RESET_BASE_CENTER: success = TAction_ResetBaseCenter(house, object, trig, cell); break;
		case TACTION_RADAR_BLACKOUT: success = TAction_RADAR_BLACKOUT(house, object, trig, cell); break;
		case TACTION_SET_DEFENSE_CELL: success = TAction_SetDefenseCell(house, object, trig, cell); break;
		case TACTION_RESET_DEFENSE_CELL: success = TAction_ResetDefenseCell(house, object, trig, cell); break;
		case TACTION_SET_TINT_RED: success = TAction_SET_TINT_RED(house, object, trig, cell); break;
		case TACTION_SET_TINT_GREEN: success = TAction_SET_TINT_GREEN(house, object, trig, cell); break;
		case TACTION_SET_TINT_BLUE: success = TAction_SET_TINT_BLUE(house, object, trig, cell); break;
		case TACTION_CENTER_ON_BASE: success = TAction_CENTER_ON_BASE(house, object, trig, cell); break;

		default:
			break;
	}
	return(success);
}

// FUNCTION: GAMEMD 0x006E0030
bool TActionClass::TAction_DEACTIVATE_FIRESTORM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	return(true);
}

// FUNCTION: GAMEMD 0x006E0040
bool TActionClass::TAction_ACTIVATE_FIRESTORM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	return(true);
}

// FUNCTION: GAMEMD 0x006E0050
bool TActionClass::TAction_ION_LIGHTNING_STRIKE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	IonStormClass::Lightning_Bolt(Scen->Get_Waypoint_Cell(EffectLocation));
	return(true);
}

// FUNCTION: GAMEMD 0x006E0080
bool TActionClass::TAction_REMOVE_PARTICLE_ANIM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell cell2 = Scen->Get_Waypoint_Cell(EffectLocation);

	for (int index = 0; index < ParticleSystems.Count(); index++) {
		ParticleSystemClass * psys = ParticleSystems[index];

		if (psys->IsActive && psys->PositionCell == cell2) {
			psys->Delete_Me();
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E0110
bool TActionClass::TAction_PARTICLE_ANIM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell cell2 = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord(cell2);
	coord.Z = Map.Get_Height_GL(cell2);
	new ParticleSystemClass(ParticleSystemTypes[Data.PAnim], coord, NULL);
	return(true);
}

// FUNCTION: GAMEMD 0x006E01C0
bool TActionClass::TAction_WAKEUP_SELF(HouseClass * , ObjectClass * , TriggerClass * trigger, Cell const & )
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->RTTI != RTTI_BUILDING && techno->IsActive && techno->IsDown && techno->Tag != NULL && techno->Tag->Is_Trigger_Attached(trigger)) {
			if (techno->Mission == MISSION_SLEEP || techno->Mission == MISSION_HARMLESS) {
				techno->QueueMission(MISSION_GUARD, false);
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E0250
bool TActionClass::TAction_VEIN_GROWTH(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->IsVeinGrowth = Data.Bool;
	return(true);
}

// FUNCTION: GAMEMD 0x006E0270
bool TActionClass::TAction_TIB_GROWTH(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->IsTibGrowth = Data.Bool;
	return(true);
}

// FUNCTION: GAMEMD 0x006E0290
bool TActionClass::TAction_ICE_GROWTH(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->IsIceGrowth = Data.Bool;
	return(true);
}

// FUNCTION: GAMEMD 0x006E02B0
bool TActionClass::TAction_WAKEUP_ALL_SLEEP(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	for (int index = 0; index < Feet.Count(); index++) {
		FootClass * techno = Feet[index];
		if (techno->Mission == MISSION_SLEEP && techno->Strength > 0 && techno->IsActive && techno->IsDown && !techno->IsInLimbo && house != techno->House ) {
			techno->QueueMission(MISSION_GUARD, false);
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E0330
bool TActionClass::TAction_WAKEUP_ALL_HARMLESS(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	for (int index = 0; index < Feet.Count(); index++) {
		FootClass * techno = Feet[index];
		if (techno->Mission == MISSION_HARMLESS && techno->Strength > 0 && techno->IsActive && techno->IsDown && !techno->IsInLimbo && techno->House == house) {
			techno->QueueMission(MISSION_GUARD, false);
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E03B0
bool TActionClass::TAction_WAKEUP_GROUP(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * foot = Technos[index];
		if (foot->Group == Data.Value &&
				(foot->Mission == MISSION_SLEEP || foot->Mission == MISSION_HARMLESS) &&
				foot->Strength > 0 &&
				foot->IsActive &&
				foot->IsDown &&
				!foot->IsInLimbo) {
			foot->QueueMission(MISSION_GUARD, false);
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E0440
bool TActionClass::TAction_ANNOUNCE_WIN(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	PlayerPtr->Flag_To_Win(true);
	return(true);
}

// FUNCTION: GAMEMD 0x006E0460
bool TActionClass::TAction_ANNOUNCE_LOSE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	PlayerPtr->Flag_To_Lose(true);
	return(true);
}

// FUNCTION: GAMEMD 0x006E0480
bool TActionClass::TAction_FORCE_END(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	PlayerPtr->Flag_To_End();
	return(true);
}

// FUNCTION: GAMEMD 0x006E0490
bool TActionClass::TAction_DAMAGE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	int damage = 100;
	Explosion_Damage(Waypoint_As_Coord(), damage, NULL, Rule->C4Warhead, true, NULL);
	damage = 100;
	Explosion_Damage(Waypoint_As_Coord() + Coord(CELL_LEPTON_W/3, CELL_LEPTON_H/3, 0), damage, NULL, Rule->C4Warhead, true, NULL);
	damage = 100;
	Explosion_Damage(Waypoint_As_Coord() + Coord(-CELL_LEPTON_W/3, CELL_LEPTON_H/3, 0), damage, NULL, Rule->C4Warhead, true, NULL);
	damage = 100;
	Explosion_Damage(Waypoint_As_Coord() + Coord(CELL_LEPTON_W/3, -CELL_LEPTON_H/3, 0), damage, NULL, Rule->C4Warhead, true, NULL);
	damage = 100;
	Explosion_Damage(Waypoint_As_Coord() + Coord(-CELL_LEPTON_W/3, -CELL_LEPTON_H/3, 0), damage, NULL, Rule->C4Warhead, true, NULL);

	if (Scen->Is_Valid_Waypoint(Data.Value)) {
		Cell cell = Scen->Get_Waypoint_Cell(Data.Value);
		int tries = 3;
		while (Map.Damage_Bridge(cell) == false && tries-- > 0) {};
		Point2D point;
		Coord coord = Coord(cell);
		coord.Z += BRIDGE_LEPTON_HEIGHT;
		TacticalMap->Coord_To_Pixel(coord, point);
		Rect dirty (point.X-128, point.Y-128, 256, 256);
		TacticalMap->Register_Dirty_Area(dirty);
	}

	return(true);
}

// FUNCTION: GAMEMD 0x006E0790
bool TActionClass::TAction_LIGHT_SMALL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	WarheadTypeClass const * warhead = Rule->C4Warhead;
	Combat_Lighting(Waypoint_As_Coord(), 50, warhead, false, 0);
	return(true);
}

// FUNCTION: GAMEMD 0x006E07F0
bool TActionClass::TAction_LIGHT_MEDIUM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	WarheadTypeClass const * warhead = Rule->C4Warhead;
	Combat_Lighting(Waypoint_As_Coord(), 100, warhead, false, 0);
	return(true);
}

// FUNCTION: GAMEMD 0x006E0850
bool TActionClass::TAction_LIGHT_LARGE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	WarheadTypeClass const * warhead = Rule->C4Warhead;
	Combat_Lighting(Waypoint_As_Coord(), 300, warhead, false, 0);
	return(true);
}

// FUNCTION: GAMEMD 0x006E08B0
bool TActionClass::TAction_SELL_ATTACHED(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	bool success = false;

	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->IsActive &&
				building->IsDown &&
				!building->IsInLimbo &&
				building->Tag != NULL &&
				building->Tag->Is_Trigger_Attached(trig)) {

			building->Sell_Back(1);
			success = true;
		}
	}
	return(success);
}

// FUNCTION: GAMEMD 0x006E0930
bool TActionClass::TAction_GO_BERZERK(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	bool success = false;

	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass * infantry = Infantry[index];
		if (infantry->IsActive &&
				infantry->IsDown &&
				!infantry->IsInLimbo &&
				infantry->Tag != NULL &&
				infantry->Tag->Is_Trigger_Attached(trig)) {

			infantry->Berzerk();
			success = true;
		}
	}
	return(success);
}

// FUNCTION: GAMEMD 0x006E09A0
bool TActionClass::TAction_TURN_OFF_ATTACHED(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	bool success = false;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->IsActive &&
				building->IsDown &&
				!building->IsInLimbo &&
				building->Tag != NULL &&
				building->Tag->Is_Trigger_Attached(trig) &&
				building->IsOn) {

			building->Turn_Off();
			success = true;
		}
	}
	return(success);
}

// FUNCTION: GAMEMD 0x006E0A20
bool TActionClass::TAction_TURN_ON_ATTACHED(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	bool success = false;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->IsActive && building->IsDown && !building->IsInLimbo && building->Tag != NULL && building->Tag->Is_Trigger_Attached(trig) && !building->IsOn) {
			building->Turn_On();
			success = true;
		}
	}
	return(success);
}

// FUNCTION: GAMEMD 0x006E0AA0
bool TActionClass::TAction_CHANGE_HOUSE(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = FindHouseByIndex(trig, Data.Value);
	if (hptr == NULL) {
		return(false);
	}
	bool success = false;

	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->IsActive &&
				techno->IsDown &&
				!techno->IsInLimbo &&
				techno->Tag != NULL &&
				techno->Tag->Is_Trigger_Attached(trig)) {

			techno->Captured(hptr, false);
			success = true;
		}
	}
	return(success);
}

// FUNCTION: GAMEMD 0x006E0B60
bool TActionClass::TAction_ALL_CHANGE_HOUSE(HouseClass * house, ObjectClass * , TriggerClass * trig, Cell const & )
{
	bool retval = false;

	HouseClass * hptr = FindHouseByIndex(trig, Data.Value);
	if (hptr == NULL) {
		return(false);
	}

	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->House == house) {
			BuildingClass * building = (BuildingClass *)techno;
			if (techno == NULL || techno->RTTI != RTTI_BUILDING || building->Class == NULL || (!building->Class->IsPowered && !building->Class->PoweredSpecial)) {
				Technos[index]->Captured(hptr, false);
				retval = true;
			}
		}
	}

	for (int index2 = 0; index2 < Technos.Count(); index2++) {
		TechnoClass * techno = Technos[index2];
		if (techno->House == house) {
			BuildingClass * building = (BuildingClass *)techno;
			if (techno != NULL && techno->RTTI == RTTI_BUILDING && building->Class != NULL && (building->Class->IsPowered || building->Class->PoweredSpecial)) {
				Technos[index2]->Captured(hptr, false);
				building->Update_Power_State();
				retval = true;
			}
		}
	}

	return(retval);
}

// FUNCTION: GAMEMD 0x006E0CA0
bool TActionClass::TAction_MIND_CONTROL_BUILDINGS(HouseClass * house, ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = FindHouseByIndex(trig, Data.Value);
	if (hptr == NULL) {
		return(false);
	}
	house->MindControlBuildings(hptr);
	return(true);
}

// FUNCTION: GAMEMD 0x006E0D00
bool TActionClass::TAction_RELINQUISH_BUILDINGS(HouseClass * house, ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = FindHouseByIndex(trig, Data.Value);
	if (hptr == NULL) {
		return(false);
	}
	house->RelinquishBuildings(hptr);
	return(true);
}

// FUNCTION: GAMEMD 0x006E0D60
bool TActionClass::TAction_TEXT_TRIGGER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	char * label = Text[0] ? Text : NULL;
	int side = Scen->PlayerSideIndex;
	int scheme = Session.Color_Index_To_Scheme(side == SIDE_GDI ? 2 : (side == SIDE_NOD ? 1 : 5));
	if (label != NULL) {
		Session.Messages.Add_Message(NULL, 0, StringTable::LoadString(label, NULL, "D:\\ra2mdpost\\TAction.CPP", 1766), scheme, TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW), int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E0DF0
bool TActionClass::TAction_MAKE_ALLY(HouseClass * house, ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * house2 = FindHouseByIndex(trig, Data.Value);
	if (house2 == NULL) {
		return(false);
	}
	house->Make_Ally(house2, false);
	house2->Make_Ally(house, false);
	return(true);
}

// FUNCTION: GAMEMD 0x006E0E60
bool TActionClass::TAction_MAKE_ENEMY(HouseClass * house, ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * house2 = FindHouseByIndex(trig, Data.Value);
	if (house2 == NULL) {
		return(false);
	}
	house->Make_Enemy(house2, false);
	house2->Make_Enemy(house, false);
	return(true);
}

// FUNCTION: GAMEMD 0x006E0ED0
bool TActionClass::TAction_PREFERRED_TARGET(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house != NULL) {
		house->PreferredTarget = Data.Quarry;
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E0EF0
bool TActionClass::TAction_BASE_BUILDING(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (Data.Bool) {
		house->IsBaseBuilding = true;
		if (house->ConYards.Count() > 0) {
			BuildingClass *building = house->ConYards[0];
			Cell base_cell = building->Get_Coord().As_Cell();
			house->Set_Base_Spawn_Cell(base_cell);
			house->Base.PlacementCenter = base_cell;
		}
		if (house->Base.Nodes.Count() == 0) {
			house->Begin_Construction_At_Yard();
		}
	} else {
		house->IsBaseBuilding = false;
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E0F90
bool TActionClass::TAction_CREEP_SHADOW(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Map.Encroach_Shadow();
	return(true);
}

// FUNCTION: GAMEMD 0x006E0FA0
bool TActionClass::TAction_SET_GLOBAL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->Set_Global_To(Data.Value, true);
	return(true);
}

// FUNCTION: GAMEMD 0x006E0FC0
bool TActionClass::TAction_CLEAR_GLOBAL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->Set_Global_To(Data.Value, false);
	return(true);
}

// FUNCTION: GAMEMD 0x006E0FE0
bool TActionClass::TAction_REVEAL_SOME(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (!PlayerPtr->IsVisionary) {
		Cell waypoint = Scen->Get_Waypoint_Cell(Data.Value);
		int height = Map[waypoint].Height + ((Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge) ? BRIDGE_CELL_HEIGHT : 0);
		{
			Coord c1 = Coord(waypoint - Cell(height/2, height/2)) + Coord(0, 0, height * LEVEL_LEPTON_H);
			Map.Sight_From(&c1, Rule->RevealTriggerRadius, PlayerPtr, false, false, false, true, false);
		}
		{
			Coord c2 = Coord(waypoint - Cell(height/2, height/2)) + Coord(0, 0, height * LEVEL_LEPTON_H);
			Map.Sight_From(&c2, Rule->RevealTriggerRadius, PlayerPtr, false, false, false, true, true);
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E1180
bool TActionClass::TAction_REDUCE_TIBERIUM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell cell1 = Scen->Get_Waypoint_Cell(Data.Value);
	Map.Area_Reduce_Tiberium(cell1);
	return(true);
}

// FUNCTION: GAMEMD 0x006E11C0
bool TActionClass::TAction_REVEAL_ZONE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (!PlayerPtr->IsVisionary) {
		int zone = Map.Get_Cell_Zone(&Scen->Get_Waypoint_Cell(Data.Value), MZONE_CRUSHER);

		Map.Reset_Local_Iterator();
		CellClass *cellptr = Map.Local_Iterate();

		while (cellptr) {
			if (Map.Get_Cell_Zone(&cellptr->CellID, MZONE_CRUSHER) == zone) {
				int height = cellptr->Height/2;
				Coord c1 = Coord(cellptr->CellID - Cell(height/2, height/2)) + Coord(0, 0, height * LEVEL_LEPTON_H);
				Map.Sight_From(&c1, 2, PlayerPtr, false, false, false, true, false);
				Coord c2 = Coord(cellptr->CellID - Cell(height/2, height/2)) + Coord(0, 0, height * LEVEL_LEPTON_H);
				Map.Sight_From(&c2, 2, PlayerPtr, false, false, false, true, true);
			}
			cellptr = Map.Local_Iterate();
		}

	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E1330
bool TActionClass::TAction_REVEAL_ALL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (!PlayerPtr->IsVisionary) {
		PlayerPtr->IsVisionary = true;

		Map.Reset_Iterator();
		CellClass *cellptr = Map.Iterate();

		while (cellptr) {
			Map.Map_Cell(cellptr->CellID, PlayerPtr);
			cellptr = Map.Iterate();
		}
		Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E13A0
bool TActionClass::TAction_START_TIMER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (!Scen->MissionTimer.Is_Active()) {
		Scen->MissionTimer.Start();
		Map.Redraw_Tab();
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E13E0
bool TActionClass::TAction_STOP_TIMER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Scen->MissionTimer.Is_Active()) {
		Scen->MissionTimer.Stop();
		Map.Redraw_Tab();
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E1440
bool TActionClass::TAction_ADD_TIMER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->MissionTimer = Scen->MissionTimer + Data.Value * TICKS_PER_SECOND;
	Map.Redraw_Tab();
	return(true);
}

// FUNCTION: GAMEMD 0x006E14A0
bool TActionClass::TAction_SUB_TIMER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Scen->MissionTimer <= Data.Value * TICKS_PER_SECOND) {
		Scen->MissionTimer = 0;
	} else {
		Scen->MissionTimer = Scen->MissionTimer - Data.Value * TICKS_PER_SECOND;
	}
	Map.Redraw_Tab();
	return(true);
}

// FUNCTION: GAMEMD 0x006E1530
bool TActionClass::TAction_SET_TIMER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->MissionTimer = Data.Value * TICKS_PER_SECOND;
	Scen->MissionTimer.Start();
	Scen->MissionTimerTextCSF = L"";
	Scen->MissionTimerText = "";
	Map.Redraw_Tab();
	return(true);
}

// FUNCTION: GAMEMD 0x006E15F0
bool TActionClass::TAction_SET_TIMER_TEXT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	char const * text = Text[0] ? Text : NULL;
	TStringID<31> label(text);
	if (text) {
		Scen->MissionTimerTextCSF = StringTable::LoadString(text, NULL, "D:\\ra2mdpost\\TAction.CPP", 2242);
		Scen->MissionTimerText = label;
	} else {
		Scen->MissionTimerTextCSF = L"";
		Scen->MissionTimerText = "";
	}
	Map.Redraw_Tab();
	return(true);
}

// FUNCTION: GAMEMD 0x006E16D0
bool TActionClass::TAction_PLAY_MOVIE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Load_Interface_Art();
	MouseCursor->Release_Mouse();
	Toggle_Display_Mode(false);
	Play_Movie(Data.Movie, THEME_NONE, true, true, true);
	Toggle_Display_Mode(true);
	MouseCursor->Capture_Mouse();
	Free_Interface_Art();
	return(true);
}

// FUNCTION: GAMEMD 0x006E1720
bool TActionClass::TAction_PLAY_INGAME_MOVIE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Play_Ingame_Movie(Data.Movie, false);
	return(true);
}

// FUNCTION: GAMEMD 0x006E1740
bool TActionClass::TAction_PLAY_INGAME_MOVIE_PAUSE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Play_Ingame_Movie(Data.Movie, true);
	return(true);
}

// FUNCTION: GAMEMD 0x006E1760
bool TActionClass::TAction_PLAY_SOUND(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	VocClass::PlayGlobal(Data.Sound, 1.0f, AUDIO_PAN_CENTER);
	return(true);
}

// FUNCTION: GAMEMD 0x006E1780
bool TActionClass::TAction_PLAY_SOUND_RANDOM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell list[100];
	int count = 0;

	for (int index = 0; index < WAYPT_COUNT; index++) {
		if (Scen->Is_Valid_Waypoint(index)) {
			list[count++] = Scen->Get_Waypoint_Cell(index);
			if (count == sizeof(list)) break;
		}
	}

	VocClass::PlayIndexAtPos(Data.Sound, Coord(list[Random_Pick(0, count-1)]), 0);
	return(true);
}

// FUNCTION: GAMEMD 0x006E1830
ObjectClass * __fastcall Coord_Object(Coord const & coord)
{
	Cell cell = Cell(coord);
	ObjectClass * object = NULL;
	if (cell != CELL_NONE) {
		CellClass * cellptr = &Map[cell];
		object = cellptr->Cell_Building();
		if (object == NULL) {
			object = (ObjectClass *)cellptr->Cell_Terrain(false);
		}
	}
	return(object);
}

// FUNCTION: GAMEMD 0x006E18B0
bool TActionClass::TAction_PLAY_SOUND_AT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Coord coord = Scen->Get_Waypoint_Coord(EffectLocation);
	ObjectClass * object = Coord_Object(coord);
	if (object != NULL) {
		object->Set_Ambient_Sound(Data.Sound);
	} else {
		VocClass::PlayIndexAtPos(Data.Sound, coord, 1);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E1980
bool TActionClass::TAction_STOP_SOUND_AT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Coord coord = Scen->Get_Waypoint_Coord(EffectLocation);
	ObjectClass * object = Coord_Object(coord);
	if (object != NULL) {
		object->Set_Ambient_Sound(VOC_NONE);
	} else {
		Sound_Stop_At(&coord, 1);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E1A40
bool TActionClass::TAction_TELEPORT_HOUSE(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	Cell cell = Scen->Get_Waypoint_Cell(EffectLocation);
	house->Teleport_Units(cell);
	return(true);
}

// FUNCTION: GAMEMD 0x006E1A70
bool TActionClass::TAction_REVEAL_AROUND_WAYPOINT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (!PlayerPtr->IsVisionary) {
		Cell waypoint = Scen->Get_Waypoint_Cell(Data.Value);
		int height = Map[waypoint].Height + ((Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge) ? BRIDGE_CELL_HEIGHT : 0);
		Map.Shroud_Gap_Area(Coord(waypoint - Cell(height/2, height/2)) + Coord(0, 0, height * LEVEL_LEPTON_H), Rule->RevealTriggerRadius);
		Map.Refresh_Shroud();
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E1B90
bool TActionClass::TAction_PLAY_MUSIC(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Theme.Queue_Song(Data.Theme);
	return(true);
}

// FUNCTION: GAMEMD 0x006E1BB0
bool TActionClass::TAction_PLAY_SPEECH(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	VoxClass::PlayIndex(Data.Speech, VOX_TYPE_INTERRUPT, -1);
	return(true);
}

// FUNCTION: GAMEMD 0x006E1BD0
bool TActionClass::TAction_1_SPECIAL(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	house->SuperWeapon[Data.Special]->Enable(true, false, false);

	if (PlayerPtr == house) {
		Map.Add(RTTI_SPECIAL, Data.Special);
		Map.RepaintSidebar(SidebarClass::GetObjectTabIdx(RTTI_SPECIAL, Data.Special, false));
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E1C40
bool TActionClass::TAction_FULL_SPECIAL(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	house->SuperWeapon[Data.Special]->Enable(false, false, false);
	house->SuperWeapon[Data.Special]->NeedsBuilding = false;

	if (PlayerPtr == house) {
		Map.Add(RTTI_SPECIAL, Data.Special);
		Map.RepaintSidebar(SidebarClass::GetObjectTabIdx(RTTI_SPECIAL, Data.Special, false));
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E1CC0
bool TActionClass::TAction_DZ(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord(waypoint);
	coord.Z = Map.Get_Height_GL(coord);
	if ( Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge ) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}

	AnimClass * anim = new AnimClass(Rule->FlareAnim, coord);
	anim->IsInert = true;
	return(true);
}

// FUNCTION: GAMEMD 0x006E1DC0
bool TActionClass::TAction_WIN(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Data.House == PlayerPtr->Class->House) {
		PlayerPtr->Flag_To_Win();
	} else {
		PlayerPtr->Flag_To_Lose();
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E1E00
bool TActionClass::TAction_LOSE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Data.House != PlayerPtr->Class->House) {
		PlayerPtr->Flag_To_Win();
	} else {
		PlayerPtr->Flag_To_Lose();
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E1E40
bool TActionClass::TAction_BEGIN_PRODUCTION(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * h = FindHouseByIndex(trig, Data.House);
	if (h == NULL) return(false);
	h->Begin_Production();
	return(true);
}

// FUNCTION: GAMEMD 0x006E1EA0
bool TActionClass::TAction_FIRE_SALE(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * h = FindHouseByIndex(trig, Data.House);
	if (h == NULL) return(false);
	h->State = STATE_ENDGAME;
	return(true);
}

// FUNCTION: GAMEMD 0x006E1F00
bool TActionClass::TAction_AUTOCREATE(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * h = FindHouseByIndex(trig, Data.House);
	if (h == NULL) return(false);
	h->IsAlerted = true;
	return(true);
}

// FUNCTION: GAMEMD 0x006E1F60
bool TActionClass::TAction_CREATE_TEAM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	ScenarioInit++;
	if (Team != NULL) {
		Team->Create_One_Of(NULL);
	}
	ScenarioInit--;
	return(true);
}

// FUNCTION: GAMEMD 0x006E1F90
bool TActionClass::TAction_DESTROY_TEAM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Team != NULL) {
		Team->Destroy_All_Of();
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E1FB0
bool TActionClass::TAction_REINFORCEMENTS(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Team != NULL) {
		return(Do_Reinforcements(Team, -1));
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006E1FD0
bool TActionClass::TAction_REINFORCEMENTS_SPECIAL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Team == NULL || EffectLocation == -1) return(false);
	return(Do_Reinforcements(Team, EffectLocation));
}

// FUNCTION: GAMEMD 0x006E1FF0
bool TActionClass::TAction_ALL_HUNT(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * h = FindHouseByIndex(trig, Data.House);
	if (h == NULL) return(false);
	h->All_To_Hunt();
	return(true);
}

// FUNCTION: GAMEMD 0x006E2050
bool TActionClass::TAction_DESTROY_OBJECT(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & cell)
{
	bool any = false;
	bool process = true;
	while (process) {
		process = false;
		for (int index = 0; index < Technos.Count(); index++) {
			TechnoClass * techno = Technos[index];
			if (techno->Strength > 0 && techno->IsActive && techno->IsDown && !techno->IsInLimbo && techno->Tag != NULL && techno->Tag->Is_Trigger_Attached(trig)) {
				int damage = techno->Strength;
				techno->Take_Damage(damage, 0, Rule->C4Warhead, 0, true);
				any = true;
				process = true;
				index--;
			}
		}
	}

	if (cell != CELL_NONE) {
		int tries = 3;
		while (Map.Damage_Bridge(cell) == false && tries-- > 0) {};
		Point2D point;
		Coord coord = Coord(cell);
		coord.Z += BRIDGE_LEPTON_HEIGHT;
		TacticalMap->Coord_To_Pixel(coord, point);
		Rect dirty (point.X-128, point.Y-128, 256, 256);
		TacticalMap->Register_Dirty_Area(dirty);
	}
	return(any);
}

// FUNCTION: GAMEMD 0x006E21D0
bool TActionClass::TAction_CHANGE_ZOOM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	return(true);
}

// FUNCTION: GAMEMD 0x006E21E0
bool TActionClass::TAction_RESIZE_PLAYER_VIEW(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Map.LocalRect = TriggerRect;
	Map.Reset_Radar();

	Map.Reset_Iterator();
	CellClass *cptr = Map.Iterate();

	while (cptr) {
		cptr->Recalc_Attributes();
		cptr = Map.Iterate();
	}

	Map.Zone_Reset();
	Map.Reset_All_Subzones();

	Map.Complete_Radar_Refresh();

	for (int i = Buildings.Count() - 1; i >= 0; i--) {
		Buildings[i]->Update_Radar_Position(true);
	}

	return(true);
}

// FUNCTION: GAMEMD 0x006E2290
bool TActionClass::TAction_PLAY_ANIM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);
	if ( Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge ) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}
	AnimClass * anim = new AnimClass(AnimTypes[Data.Anim], coord);
	anim->IsInert = true;
	return(true);
}

// FUNCTION: GAMEMD 0x006E2390
bool TActionClass::TAction_DO_EXPLOSION(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);
	if ( Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge ) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}
	WeaponType weapon = Data.Weapon;
	WeaponTypeClass * ww = Weapons[weapon];
	int damage = ww->Attack;
	AnimTypeClass const * aptr = Combat_Anim(damage, ww->WarheadPtr, Map[coord].Land_Type(), coord);

	if (aptr) {
		new AnimClass(aptr, coord, 0, 1, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ZGRAD), Get_Explosion_Z(coord));
	}

	Combat_Lighting(coord, damage, Weapons[weapon]->WarheadPtr, false, 0);
	Explosion_Damage(coord, damage, NULL, Weapons[weapon]->WarheadPtr, true, NULL);
	return(true);
}

// FUNCTION: GAMEMD 0x006E2520
bool TActionClass::TAction_METEOR_IMPACT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);
	if ( Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge ) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}
	new VoxelAnimClass(VoxelAnimTypes[Data.VAnim], coord, NULL);
	return(true);
}

// FUNCTION: GAMEMD 0x006E2600
bool TActionClass::TAction_ION_STORM_START(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (IonStormClass::Is_Ion_Storm_Active()) {
		return(false);
	}
	IonStormClass::Ion_Storm_Begin(Data.Value, Rule->LightningDeferment, CELL_NONE, NULL);
	return(true);
}

// FUNCTION: GAMEMD 0x006E2640
bool TActionClass::TAction_ION_STORM_STOP(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (!IonStormClass::Is_Ion_Storm_Active()) {
		return(false);
	}

	IonStormClass::Ion_Storm_End();
	return(true);
}

// FUNCTION: GAMEMD 0x006E2660
bool TActionClass::TAction_CLEAR_MODES(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Map.PendingObjectPtr = NULL;
	Map.PendingObject = NULL;
	Map.PendingHouse = HOUSE_NONE;
	Map.Set_Cursor_Shape(NULL);
	Map.Repair_Mode_Control(0);
	Map.Sell_Mode_Control(0);
	Map.IsPowerMode = false;
	Map.IsWaypointMode = false;
	Map.PlaceBeaconMode = false;
	Lock_Scenario_Input();
	return(true);
}

// FUNCTION: GAMEMD 0x006E26C0
bool TActionClass::TAction_UNLOCK_INPUT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Unlock_Scenario_Input();
	return(true);
}

// FUNCTION: GAMEMD 0x006E26D0
bool TActionClass::TAction_CENTER_VIEWPOINT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);

	if (Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}

	TacticalMap->Setup_Trigger_Scroll(coord, Data.Speed);
	return(true);
}

// FUNCTION: GAMEMD 0x006E2790
bool TActionClass::TAction_JUMP_VIEWPOINT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);

	if (Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}

	TacticalMap->Set_Tactical_Position(coord);
	return(true);
}

// FUNCTION: GAMEMD 0x006E2850
bool TActionClass::TAction_CENTER_ON_BASE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Center_On_Base();
	return(true);
}

// FUNCTION: GAMEMD 0x006E2860
bool TActionClass::TAction_ZOOM_IN(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	TacticalMap->ZoomFactor = Rule->ZoomInFactor;
	IgnoreInput = true;
	Keyboard->Clear();

	Hide_Mouse();
	Map.Abort_Drag_Select();
	Map.Flag_To_Redraw();
	Map.Render();

	Sleep(1000);
	return(true);
}

// FUNCTION: GAMEMD 0x006E28E0
bool TActionClass::TAction_ZOOM_OUT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	TacticalMap->ZoomFactor = 1;
	Keyboard->Clear();
	IgnoreInput = Scen->IsInputLocked;

	Show_Mouse();
	Map.Flag_To_Redraw();
	Map.Render();

	return(true);
}

// FUNCTION: GAMEMD 0x006E2950
bool TActionClass::TAction_RESHROUD(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	Map.Reset_Shroud_All(house);
	return(true);
}

// FUNCTION: GAMEMD 0x006E2970
bool TActionClass::TAction_CHANGE_SPOTLIGHT_BEHAVIOR(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	bool success = false;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * ptr = Buildings[index];
		if (ptr->Strength > 0 &&
				ptr->IsActive &&
				ptr->IsDown &&
				!ptr->IsInLimbo &&
				ptr->Class->HasSpotlight &&
				ptr->BuildingLight != NULL &&
				ptr->Tag != NULL &&
				ptr->Tag->Is_Trigger_Attached(trig)) {
			ptr->BuildingLight->Set_Behavior_Type(Data.LightBehavior);
			success = true;
		}
	}
	return(success);
}

// FUNCTION: GAMEMD 0x006E2A10
bool TActionClass::TAction_DESTROY_TRIGGER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Trigger != NULL) {
		for (int index = Triggers.Count() - 1; index >= 0; index--) {
			if (Triggers[index]->Class == Trigger) {
				Triggers[index]->Mark_To_Delete();
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E2A50
bool TActionClass::TAction_DESTROY_TAG(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Tag != NULL) {
		int count = Tags.Count();
		for (int index = 0; index < count; index++) {
			if (Tags[index]->Class == Tag) {
				delete Tags[index];
				index--;
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E2AA0
bool TActionClass::TAction_FORCE_TRIGGER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Trigger != NULL) {
		for (int index = 0; index < Triggers.Count(); index++) {
			if (Triggers[index]->Class == Trigger) {
				Triggers[index]->Spring(NULL, CELL_NONE);
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E2AF0
bool TActionClass::TAction_ENABLE_TRIGGER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Trigger != NULL) {
		for (int index = 0; index < Triggers.Count(); index++) {
			if (Triggers[index]->Class == Trigger) {
				if ((Scen->Difficulty != DIFF_EASY || Triggers[index]->Class->IsEnabledOnEasy) &&
						(Scen->Difficulty != DIFF_NORMAL || Triggers[index]->Class->IsEnabledOnMedium) &&
						(Scen->Difficulty != DIFF_HARD || Triggers[index]->Class->IsEnabledOnHard)) {
					Triggers[index]->Enable();
				}
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E2B70
bool TActionClass::TAction_DISABLE_TRIGGER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Trigger != NULL) {
		for (int index = 0; index < Triggers.Count(); index++) {
			if (Triggers[index]->Class == Trigger) {
				Triggers[index]->Disable();
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E2BB0
bool TActionClass::TAction_RADAR_EVENT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	RadarEventClass::Create(Data.RadarEvent, Scen->Get_Waypoint_Cell(EffectLocation));
	return(true);
}

// FUNCTION: GAMEMD 0x006E2BE0
bool TActionClass::TAction_SET_LOCAL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->Set_Local_To(Data.Value, true);
	return(true);
}

// FUNCTION: GAMEMD 0x006E2C00
bool TActionClass::TAction_CLEAR_LOCAL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->Set_Local_To(Data.Value, false);
	return(true);
}

// FUNCTION: GAMEMD 0x006E2C20
bool TActionClass::TAction_CLEAR_SMUDGES(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Clear_Smudges(&Map);
	Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
	return(true);
}

// FUNCTION: GAMEMD 0x006E2C40
bool TActionClass::TAction_METEOR_SHOWER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	static const int _scale = 70;

	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);
	if ( Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge ) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}
	int count = MeteorShowerCounts[Data.MeteorShower] + abs(Scen->RandomNumber) % 3;
	AnimType met_large = Anim_From_Name("METLARGE");
	AnimType met_small = Anim_From_Name("METSMALL");

	int distance = count * _scale;
	for (int i = 0; i < count; i++) {
		Coord meteor_coord = coord + Coord(Scen->RandomNumber % distance, Scen->RandomNumber % distance);
		meteor_coord.Z = Map.Get_Height_GL(meteor_coord);

		new AnimClass(AnimTypes[abs(Scen->RandomNumber) % 2 ? met_large : met_small], meteor_coord);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E2E20
bool TActionClass::TAction_SET_AMBIENT_STEP(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Rule->AmbientLightChangeStep = (double)Data.Float;
	return(true);
}

// FUNCTION: GAMEMD 0x006E2E40
bool TActionClass::TAction_SET_AMBIENT_RATE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Rule->AmbientLightChangeRate = (double)Data.Float;
	return(true);
}

// FUNCTION: GAMEMD 0x006E2E60
bool TActionClass::TAction_SET_TINT_RED(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	RecalcLighting(Data.Value * 10, Scen->NormalLighting.GreenTint * 10, Scen->NormalLighting.BlueTint * 10, false);
	Scen->NormalLighting.RedTint = Data.Value;
	return(true);
}

// FUNCTION: GAMEMD 0x006E2EB0
bool TActionClass::TAction_SET_TINT_GREEN(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	RecalcLighting(Scen->NormalLighting.RedTint * 10, Data.Value * 10, Scen->NormalLighting.BlueTint * 10, false);
	Scen->NormalLighting.GreenTint = Data.Value;
	return(true);
}

// FUNCTION: GAMEMD 0x006E2F00
bool TActionClass::TAction_SET_TINT_BLUE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	RecalcLighting(Scen->NormalLighting.RedTint * 10, Scen->NormalLighting.GreenTint * 10, Data.Value * 10, false);
	Scen->NormalLighting.BlueTint = Data.Value;
	return(true);
}

// FUNCTION: GAMEMD 0x006E2F50
bool TActionClass::TAction_SET_AMBIENT_LIGHT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->AmbientLight = Data.Value;
	if (!IonStormClass::Is_Ion_Storm_Active()) {
		Scen->DesiredAmbientLight = Scen->AmbientLight;
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E2F90
bool TActionClass::TAction_SET_CHRONO_SCREEN_EFFECT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	ChronoScreenEffect::Start(Data.Value);
	return(true);
}

// FUNCTION: GAMEMD 0x006E2FA0
bool TActionClass::TAction_BEGIN_AI_TRIGGERS(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = FindHouseByIndex(trig, Data.Value);
	if (hptr == NULL) return(false);
	hptr->IsAITriggersOn = true;
	return(true);
}

// FUNCTION: GAMEMD 0x006E3000
bool TActionClass::TAction_STOP_AI_TRIGGERS(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = FindHouseByIndex(trig, Data.Value);
	if (hptr == NULL) return(false);
	hptr->IsAITriggersOn = false;
	return(true);
}

// FUNCTION: GAMEMD 0x006E3060
bool TActionClass::TAction_CHEER(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = FindHouseByIndex(trig, Data.Value);
	if (hptr == NULL) return(false);
	hptr->Cheer();
	return(true);
}

// FUNCTION: GAMEMD 0x006E30C0
bool TActionClass::TAction_RESTORE_STARTING_UNITS(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = FindHouseByIndex(trig, Data.Value);
	if (hptr == NULL) return(false);
	hptr->RespawnStartingForces();
	return(true);
}

// FUNCTION: GAMEMD 0x006E3120
bool TActionClass::TAction_RESTORE_STARTING_BUILDINGS(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = FindHouseByIndex(trig, Data.Value);
	if (hptr == NULL) return(false);
	hptr->RespawnStartingBuildings();
	return(true);
}

// FUNCTION: GAMEMD 0x006E3180
bool TActionClass::TAction_DESTROY_ALL_OBJECTS(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = FindHouseByIndex(trig, Data.Value);
	if (hptr == NULL) return(false);
	hptr->Blowup_All();
	return(true);
}

// FUNCTION: GAMEMD 0x006E31E0
bool TActionClass::TAction_DESTROY_ALL_BUILDINGS(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = FindHouseByIndex(trig, Data.Value);
	if (hptr == NULL) return(false);
	hptr->Destroy_All_Buildings();
	return(true);
}

// FUNCTION: GAMEMD 0x006E3240
bool TActionClass::TAction_DESTROY_ALL_NON_NAVAL_UNITS(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = FindHouseByIndex(trig, Data.Value);
	if (hptr == NULL) return(false);
	hptr->Destroy_All_Non_Buildings_Non_Naval();
	return(true);
}

// FUNCTION: GAMEMD 0x006E32A0
bool TActionClass::TAction_DESTROY_ALL_NAVAL_UNITS(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = FindHouseByIndex(trig, Data.Value);
	if (hptr == NULL) return(false);
	hptr->Destroy_All_Non_Buildings_Naval();
	return(true);
}

// FUNCTION: GAMEMD 0x006E3300
bool TActionClass::TAction_SET_AI_TRIGGER_TEAM_RATIO(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house != NULL) {
		house->RatioAITriggerTeam = Data.Value;
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E3320
bool TActionClass::TAction_SET_TEAM_AIRCRAFT_RATIO(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house != NULL) {
		house->RatioTeamAircraft = Data.Value;
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E3340
bool TActionClass::TAction_SET_TEAM_INFANTRY_RATIO(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house != NULL) {
		house->RatioTeamInfantry = Data.Value;
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E3360
bool TActionClass::TAction_SET_TEAM_UNIT_RATIO(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house != NULL) {
		house->RatioTeamUnits = Data.Value;
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E3380
bool TActionClass::TAction_ION_CANNON(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);

	new IonBlastClass(coord);
	return(true);
}

// FUNCTION: GAMEMD 0x006E3410
bool TActionClass::TAction_MULTI_MISSILE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);
	if (Map[waypoint].IsUnderBridge) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}

	WeaponTypeClass * weapon_type = Weapons[WeaponTypeClass::From_Name("NukePayload")];
	BulletTypeClass const * bullet_type = weapon_type->Bullet;
	BulletClass * bullet = Create_Bullet(bullet_type, &Map[coord], NULL, weapon_type->Attack, weapon_type->WarheadPtr, 50, false);
	bullet->Set_Weapon_Type(weapon_type);

	Coord launch(coord.X, coord.Y, coord.Z + 20000);
	if (bullet != NULL) {
		TVelocity3D<double> velocity(Dir256(DIR_N), Dir256(DIR_N), -100.0);
		bullet->Unlimbo(launch, velocity);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006E35F0
bool TActionClass::TAction_LIGHTNING_STORM(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);
	if (Map[waypoint].IsUnderBridge) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}
	Cell cell = coord.As_Cell();
	if (!IonStormClass::Is_Ion_Storm_Active()) {
		IonStormClass::Ion_Storm_Begin(Rule->LightningStormDuration, Rule->LightningDeferment, cell, house);
		return(true);
	}
	return(false);
}

namespace Unsorted { extern Cell CellSpreadTable[]; }

// FUNCTION: GAMEMD 0x006E36E0
bool TActionClass::TAction_IRON_CURTAIN(HouseClass *, ObjectClass *, TriggerClass *, Cell const &)
{
	Cell cell;
	Cell center = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Map[center].Center_Coord();
	new AnimClass(Rule->IronCurtainInvokeAnim, coord + Coord(0, 0, 5));
	int count = MapClass::RadiusCount[1];
	for (int index = 0; index < count; index++) {
		Cell const & offset = Unsorted::CellSpreadTable[index];
		cell = TPoint2D<short>(center.X + offset.X, center.Y + offset.Y);
		ObjectClass * object = Map[cell].Cell_Occupier();
		while (object != NULL) {
			object->IronCurtain(Rule->IronCurtainDuration, NULL, false);
			object = object->Next;
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E37F0
bool TActionClass::TAction_SET_TECH_LEVEL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	for (int index = TechnoTypes.Count() - 1; index >= 0; index--) {
		TechnoTypeClass * type = TechnoTypes[index];
		if (TechnoID == type->IniName) {
			type->Level = Data.Value;
			break;
		}
	}
	for (int house_index = Houses.Count() - 1; house_index >= 0; house_index--) {
		Houses[house_index]->IsRecalcNeeded = true;
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E3890
bool TActionClass::TAction_CHRONO_IN_TEAM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Team != NULL && EffectLocation != -1) {
		return(Do_Chrono_Reinforcements(Team, EffectLocation));
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006E38B0
bool TActionClass::TAction_CREATE_CRATE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell cell = Scen->Get_Waypoint_Cell(EffectLocation);
	return(Map.PlacePowerupCrate(cell, Data.Value));
}

// FUNCTION: GAMEMD 0x006E38F0
bool TActionClass::TAction_CHEM_MISSILE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);
	if (Map[waypoint].IsUnderBridge) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}

	Cell closest = Map.Closest_Edge_Cell(coord.As_Cell());

	WeaponTypeClass * weapon_type = Weapons[WeaponTypeClass::From_Name("ChemLauncher")];
	BulletTypeClass const * bullet_type = weapon_type->Bullet;
	BulletClass * bullet = Create_Bullet(bullet_type, &Map[coord], NULL, weapon_type->Attack, weapon_type->WarheadPtr, 20, false);

	if (bullet != NULL) {
		TVelocity3D<double> velocity(DirType(DIR_N), DirType(DIR_E), 100);
		bullet->Unlimbo(closest, velocity);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006E3B20
bool TActionClass::TAction_TOGGLE_TRAIN_CARGO(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->IsTrainCargo = (Scen->IsTrainCargo == false);
	return(true);
}

// FUNCTION: GAMEMD 0x006E3B40
bool TActionClass::TAction_RADAR_BLACKOUT(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house == NULL) {
		return(false);
	}
	house->Create_Radar_Outage(Data.Value);
	return(true);
}

// FUNCTION: GAMEMD 0x006E3B60
int TActionClass::Action_Needs(TActionType action)
{
	switch (action) {
		case TACTION_TEXT_TRIGGER: case TACTION_SET_TIMER_TEXT:
			return(NEED_TEXT);

		case TACTION_1_SPECIAL: case TACTION_FULL_SPECIAL: case TACTION_RESET_SW:
			return(NEED_SPECIAL);

		case TACTION_WIN: case TACTION_LOSE: case TACTION_BEGIN_PRODUCTION: case TACTION_ALL_HUNT: case TACTION_FIRE_SALE: case TACTION_AUTOCREATE: case TACTION_CHANGE_HOUSE: case TACTION_ALL_CHANGE_HOUSE: case TACTION_MAKE_ALLY: case TACTION_MAKE_ENEMY: case TACTION_BEGIN_AI_TRIGGERS: case TACTION_STOP_AI_TRIGGERS: case TACTION_CHEER: case TACTION_DESTROY_ALL_OBJECTS: case TACTION_DESTROY_ALL_BUILDINGS: case TACTION_DESTROY_ALL_NON_NAVAL_UNITS: case TACTION_DESTROY_ALL_NAVAL_UNITS: case TACTION_MIND_CONTROL_BUILDINGS: case TACTION_RELINQUISH_BUILDINGS: case TACTION_RESTORE_STARTING_UNITS: case TACTION_RESTORE_STARTING_BUILDINGS:
			return(NEED_HOUSE);

		case TACTION_BASE_BUILDING: case TACTION_VEIN_GROWTH: case TACTION_TIB_GROWTH: case TACTION_ICE_GROWTH:
			return(NEED_BOOL);

		case TACTION_CREATE_TEAM: case TACTION_DESTROY_TEAM: case TACTION_REINFORCEMENTS: case TACTION_TALK_BUBBLE:
			return(NEED_TEAM);

		case TACTION_FLASH_TEAM:
			return(NEED_TEAM_AND_TIME);

		case TACTION_REINFORCEMENTS_SPECIAL: case TACTION_CHRONO_IN_TEAM:
			return(NEED_TEAM_AND_LOCATION);

		case TACTION_PARTICLE_ANIM:
			return(NEED_PARTICLE_AND_LOCATION);

		case TACTION_DESTROY_TRIGGER: case TACTION_FORCE_TRIGGER: case TACTION_ENABLE_TRIGGER: case TACTION_DISABLE_TRIGGER:
			return(NEED_TRIGGER);

		case TACTION_PLAY_MUSIC:
			return(NEED_THEME);

		case TACTION_PLAY_MOVIE: case TACTION_PLAY_INGAME_MOVIE: case TACTION_PLAY_INGAME_MOVIE_PAUSE:
			return(NEED_MOVIE);

		case TACTION_PLAY_SOUND: case TACTION_PLAY_SOUND_RANDOM:
			return(NEED_SOUND);

		case TACTION_PLAY_SPEECH:
			return(NEED_SPEECH);

		case TACTION_DESTROY_TAG:
			return(NEED_TAG);

		case TACTION_SET_TECH_LEVEL: case TACTION_FLASH_CAMEO:
			return(NEED_NUMBER_AND_TECHNO);

		case TACTION_SET_SW_CHARGE_LEVEL: case TACTION_SET_SW_RECHARGE_TIME: case TACTION_RESET_SW_RECHARGE_TIME:
			return(NEED_NUMBER_AND_SUPER);

		case TACTION_SET_GLOBAL: case TACTION_CLEAR_GLOBAL:
			return(NEED_GLOBAL);

		case TACTION_SET_LOCAL: case TACTION_CLEAR_LOCAL:
			return(NEED_LOCAL);

		case TACTION_PREFERRED_TARGET:
			return(NEED_QUARRY);

		case TACTION_RESIZE_PLAYER_VIEW:
			return(NEED_RECT);

		case TACTION_PLAY_ANIM:
			return(NEED_ANIM_AND_LOCATION);

		case TACTION_PLAY_SOUND_AT:
			return(NEED_SOUND_AND_LOCATION);

		case TACTION_DZ: case TACTION_REVEAL_SOME: case TACTION_REVEAL_ZONE: case TACTION_REDUCE_TIBERIUM: case TACTION_DAMAGE: case TACTION_LIGHT_SMALL: case TACTION_LIGHT_MEDIUM: case TACTION_LIGHT_LARGE: case TACTION_REMOVE_PARTICLE_ANIM: case TACTION_ION_LIGHTNING_STRIKE: case TACTION_ION_CANNON: case TACTION_MULTI_MISSILE: case TACTION_CHEM_MISSILE: case TACTION_REVEAL_AROUND_WAYPOINT: case TACTION_LIGHTNING_STORM: case TACTION_IRON_CURTAIN: case TACTION_JUMP_VIEWPOINT: case TACTION_STOP_SOUND_AT: case TACTION_TELEPORT_HOUSE: case TACTION_SET_PREFERRED_TARGET_CELL: case TACTION_SET_BASE_CENTER: case TACTION_SET_DEFENSE_CELL:
			return(NEED_WAYPOINT);

		case TACTION_DO_EXPLOSION:
			return(NEED_WEAPON_AND_LOCATION);

		case TACTION_METEOR_IMPACT:
			return(NEED_METEOR_AND_LOCATION);

		case TACTION_CENTER_VIEWPOINT:
			return(NEED_SPEED_AND_LOCATION);

		case TACTION_ADD_TIMER: case TACTION_SUB_TIMER: case TACTION_SET_TIMER: case TACTION_CHANGE_ZOOM: case TACTION_ION_STORM_START: case TACTION_SET_AMBIENT_LIGHT: case TACTION_SET_AI_TRIGGER_TEAM_RATIO: case TACTION_SET_TEAM_AIRCRAFT_RATIO: case TACTION_SET_TEAM_INFANTRY_RATIO: case TACTION_SET_TEAM_UNIT_RATIO: case TACTION_WAKEUP_GROUP: case TACTION_PAUSE_SCENARIO: case TACTION_SWITCH_TAB: case TACTION_SET_CHRONO_SCREEN_EFFECT: case TACTION_RADAR_BLACKOUT: case TACTION_SET_TINT_RED: case TACTION_SET_TINT_GREEN: case TACTION_SET_TINT_BLUE:
			return(NEED_NUMBER);

		case TACTION_CHANGE_SPOTLIGHT_BEHAVIOR:
			return(NEED_LIGHT_BEHAVIOR);

		case TACTION_RADAR_EVENT:
			return(NEED_EVENT_AND_LOCATION);

		case TACTION_METEOR_SHOWER:
			return(NEED_SHOWER_AND_LOCATION);

		case TACTION_SET_AMBIENT_STEP: case TACTION_SET_AMBIENT_RATE:
			return(NEED_FLOAT);

		case TACTION_CREATE_CRATE:
			return(NEED_CRATE_AND_LOCATION);

		case TACTION_CREATE_BUILDING_AT:
			return(NEED_BUILDING_AND_LOCATION);

		case TACTION_FLASH_BUILDINGS_OF_TYPE:
			return(NEED_BUILDING_AND_NUMBER);

		default:
			break;
	}
	return(NEED_NONE);
}

// FUNCTION: GAMEMD 0x006E3D70
HRESULT STDMETHODCALLTYPE TActionClass::GetClassID(CLSID * retval)
{
	if (retval == NULL) return(E_POINTER);
	*retval = CLSID_ActionClass;
	return(S_OK);
}

// FUNCTION: GAMEMD 0x006E3DB0
HRESULT STDMETHODCALLTYPE TActionClass::Load(IStream * stream)
{
	HRESULT result = BASECLASS::Load(stream);
	if (SUCCEEDED(result)) {
		new (this) TActionClass(NoInitClass());

		Swizzle_Pointer(&Next);
		Swizzle_Pointer(&Team);
		Swizzle_Pointer(&Tag);
		Swizzle_Pointer(&Trigger);

		result = S_OK;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x006E3E30
HRESULT STDMETHODCALLTYPE TActionClass::Save(IStream * stream, BOOL cleardirty)
{
	HRESULT result = BASECLASS::Save(stream, cleardirty);
	if (SUCCEEDED(result)) {
		result = S_OK;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x006E3E50
void TActionClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);

	if (Next != NULL) crc(Next->Fetch_ID());
	crc(Action);
	if (Team != NULL) crc(Team->Fetch_ID());
	if (Tag != NULL) crc(Tag->Fetch_ID());
	if (Trigger != NULL) crc(Trigger->Fetch_ID());
	crc((int)Data.Value);
}

// FUNCTION: GAMEMD 0x006E3EE0
AttachType Attaches_To(TActionType action)
{
	AttachType flags = ATTACH_NONE;
	switch (action) {
		case TACTION_CHANGE_HOUSE: case TACTION_DESTROY_OBJECT: case TACTION_SELL_ATTACHED: case TACTION_TURN_OFF_ATTACHED: case TACTION_TURN_ON_ATTACHED: case TACTION_GO_BERZERK: case TACTION_EJECT_OCCUPANTS:
			flags = ATTACH_OBJECT;
			break;
		default:
			break;
	}
	return(flags);
}

// FUNCTION: GAMEMD 0x006E3F70
Coord TActionClass::Waypoint_As_Coord(void)
{
	return(Scen->Get_Waypoint_Coord(Data.Value));
}

// FUNCTION: GAMEMD 0x006E3FB0
void TActionClass::Set_Text(char const * text)
{
	Text[0] = '\0';
	if (text != NULL) {
		while (*text != '\0' && (unsigned char)*text <= ' ') {
			text++;
		}
		if (*text != '\0') {
			strncpy(Text, text, sizeof(Text) - 1);
			Text[sizeof(Text) - 1] = '\0';
			int length = strlen(Text);
			while (length != 0 && (unsigned char)Text[length - 1] <= ' ') {
				length--;
			}
			Text[length] = '\0';
		}
	}
}

// FUNCTION: GAMEMD 0x006E4010
char * TActionClass::Get_Text(void)
{
	return(Text[0] != '\0' ? Text : NULL);
}

// FUNCTION: GAMEMD 0x006E4020
bool TActionClass::TAction_FLASH_TEAM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Team != NULL) {
		Team->Flash(Data.Value);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E4040
bool TActionClass::TAction_TALK_BUBBLE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Team != NULL) {
		TeamClass * team = Team->Find_First_Of_Type();
		if (team != NULL) {
			TechnoClass::Set_Talker(team->Member, (TalkType)Data.Value);
		}
	} else {
		TechnoClass::Set_Talker(NULL, TALK_NONE);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x006E4080
bool TActionClass::TAction_PAUSE_SCENARIO(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Hold_Scenario(Data.Value);
	return(true);
}

// FUNCTION: GAMEMD 0x006E4090
bool TActionClass::TAction_EJECT_OCCUPANTS(HouseClass * , ObjectClass * , TriggerClass * trigger, Cell const & )
{
	bool result = false;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->IsActive && building->IsDown && !building->IsInLimbo && building->Tag != NULL && building->Tag->Is_Trigger_Attached(trigger)) {
			building->Eject_Occupants(false, false);
			result = true;
			break;
		}
	}
	return(result);
}

// FUNCTION: GAMEMD 0x006E4100
bool TActionClass::TAction_SWITCH_TAB(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	int tab = Data.Value;
	if (tab >= SidebarClass::STRIPS || tab < 0) {
		return(false);
	}
	if (!Map.Column[tab].Has_Buildables()) {
		return(false);
	}
	Map.SetTab(tab);
	return(true);
}

// FUNCTION: GAMEMD 0x006E4150
bool TActionClass::TAction_FlashCameo(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	int found = -1;
	for (int index = TechnoTypes.Count() - 1; index >= 0; index--) {
		if (TechnoID == TechnoTypes[index]->IniName) {
			found = index;
			break;
		}
	}
	if (found < TechnoTypes.Count() && found >= 0) {
		Map.Flash_Cameo(TechnoTypes[found], Data.Value);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006E4200
bool TActionClass::TAction_CreateBuildingAt(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house != NULL) {
		Cell cell = Scen->Get_Waypoint_Cell(EffectLocation);
		Coord coord = Map[cell].Center_Coord();
		int type = BuildingTypeClass::From_Name(TechnoID);
		if (type >= 0 && type <= BuildingTypes.Count() && BuildingTypes[type] != NULL) {
			BuildingClass * building = (BuildingClass *)BuildingTypes[type]->Create_One_Of(house);
			if (building != NULL) {
				if (!building->ForceCreate(coord, DIR_N)) {
					building->Delete_Me();
				} else {
					building->Grand_Opening(false);
					return(true);
				}
			}
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006E42D0
bool TActionClass::TAction_SetSWChargeLevel(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house != NULL && Data.Value >= 0 && Data.Value <= house->SuperWeapon.Count()) {
		SuperClass * super = house->SuperWeapon[Data.Value];
		if (super->IsPresent && Value2 >= 0 && Value2 <= 100) {
			super->SetCharge(Value2);
			return(true);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006E4320
bool TActionClass::TAction_SetSWRechargeTime(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house != NULL && Data.Value >= 0 && Data.Value <= house->SuperWeapon.Count()) {
		house->SuperWeapon[Data.Value]->SetRechargeTime(Value2);
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006E4360
bool TActionClass::TAction_ResetSWRechargeTime(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house != NULL && Data.Value >= 0 && Data.Value <= house->SuperWeapon.Count()) {
		house->SuperWeapon[Data.Value]->ResetRechargeTime();
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006E43A0
bool TActionClass::TAction_ResetSW(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house != NULL && Data.Value >= 0 && Data.Value <= house->SuperWeapon.Count()) {
		house->SuperWeapon[Data.Value]->Reset();
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006E43E0
bool TActionClass::TAction_SetPreferredTargetCell(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house == NULL) {
		return(false);
	}
	Cell cell = Scen->Get_Waypoint_Cell(EffectLocation);
	if (cell == CELL_NONE) {
		return(false);
	}
	house->Set_Preferred_Target_Cell(cell);
	return(true);
}

// FUNCTION: GAMEMD 0x006E4440
bool TActionClass::TAction_ResetTargetCell(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house == NULL) {
		return(false);
	}
	house->Clear_Preferred_Target_Cell();
	return(true);
}

// FUNCTION: GAMEMD 0x006E4460
bool TActionClass::TAction_SetDefenseCell(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house == NULL) {
		return(false);
	}
	Cell cell = Scen->Get_Waypoint_Cell(EffectLocation);
	if (cell == CELL_NONE) {
		return(false);
	}
	house->Set_Preferred_Defensive_Cell(cell);
	return(true);
}

// FUNCTION: GAMEMD 0x006E44C0
bool TActionClass::TAction_ResetDefenseCell(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house == NULL) {
		return(false);
	}
	house->Clear_Preferred_Defensive_Cells();
	return(true);
}

// FUNCTION: GAMEMD 0x006E44E0
bool TActionClass::TAction_SetBaseCenter(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house == NULL) {
		return(false);
	}
	Cell cell = Scen->Get_Waypoint_Cell(EffectLocation);
	if (cell == CELL_NONE) {
		return(false);
	}
	house->Set_Base_Center(cell);
	return(true);
}

// FUNCTION: GAMEMD 0x006E4540
bool TActionClass::TAction_ResetBaseCenter(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house == NULL) {
		return(false);
	}
	house->Clear_Base_Center();
	return(true);
}

#undef Buildings

// FUNCTION: GAMEMD 0x006E4560
bool TActionClass::TAction_FlashBuildingsOfType(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house == NULL) {
		return(false);
	}
	for (int index = house->Buildings.Count() - 1; index >= 0; index--) {
		BuildingClass * building = house->Buildings[index];
		if (TechnoID == building->Class->IniName) {
			building->FlashCount = Data.Value;
		}
	}
	return(true);
}

// House number in an action that stands for the owner of the trigger.
#define HOUSE_TRIGGER_OWNER	0x2325

// FUNCTION: GAMEMD 0x006E45E0
HouseClass * TActionClass::FindHouseByIndex(TriggerClass * trig, int index) const
{
	if (trig == NULL) {
		return(NULL);
	}
	return((index == HOUSE_TRIGGER_OWNER) ? trig->Get_House() : ((index == -1) ? NULL : (Index_IsMP(index) ? FindByPlayerAt(index) : HouseClass::House_From_HousesType(index))));
}

// FUNCTION: GAMEMD 0x006E4630
// TActionClass::Fetch_Object_Size
// FUNCTION: GAMEMD 0x006E4640
// TActionClass::Fetch_RTTI
// FUNCTION: GAMEMD 0x006E4650
// TActionClass::Fetch_Heap_ID
// SYNTHETIC: GAMEMD 0x006E4660
// ??_GTActionClass@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x006E4790
// ??0?$TStringID@$0BP@@@QAE@PBD@Z
// TEMPLATE: GAMEMD 0x006E47C0
// ??4?$TStringID@$0BP@@@QAE?AU0@ABU0@@Z

// TEMPLATE: GAMEMD 0x006E47F0
// ?Clear@?$DynamicVectorClass@PAVTActionClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x006E4820
// ?ID@?$DynamicVectorClass@PAVTActionClass@@@@UAEHPBQAVTActionClass@@@Z
// TEMPLATE: GAMEMD 0x006E4840
// ?GetItem@?$VectorClass@PAVTActionClass@@@@UBEPAVTActionClass@@H@Z
// TEMPLATE: GAMEMD 0x006E4850
// ??8?$VectorClass@PAVTActionClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x006E4890
// ?Resize@?$VectorClass@PAVTActionClass@@@@UAE_NHPBQAVTActionClass@@@Z
// TEMPLATE: GAMEMD 0x006E4940
// ?Clear@?$VectorClass@PAVTActionClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x006E4970
// ?ID@?$VectorClass@PAVTActionClass@@@@UAEHABQAVTActionClass@@@Z
// TEMPLATE: GAMEMD 0x006E49B0
// ?ID@?$VectorClass@PAVTActionClass@@@@UAEHPBQAVTActionClass@@@Z

// TEMPLATE: GAMEMD 0x006E49D0
// ?Resize@?$DynamicVectorClass@PAVTActionClass@@@@UAE_NHPBQAVTActionClass@@@Z
// TEMPLATE: GAMEMD 0x006E4A80
// ?ID@?$DynamicVectorClass@PAVTActionClass@@@@UAEHABQAVTActionClass@@@Z

// SYNTHETIC: GAMEMD 0x006E4AB0
// ??_G?$VectorClass@PAVTActionClass@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x006E4B00
// ??_G?$DynamicVectorClass@PAVTActionClass@@@@UAEPAXI@Z
