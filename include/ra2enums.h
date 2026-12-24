// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

// Values Red Alert 2 adds to Tiberian Sun's enums. They are macros in their own header because
// longer enums, or macros in shared headers, change the bytes VC6 makes for unrelated files.

// Trigger actions.
#define TACTION_SET_TECH_LEVEL							((TActionType)106)		// Set the tech level of an object type.
#define TACTION_CHRONO_IN_TEAM							((TActionType)107)		// Bring in a reinforcement team by chronosphere.
#define TACTION_CREATE_CRATE							((TActionType)108)		// Place a crate at waypoint.
#define TACTION_IRON_CURTAIN							((TActionType)109)		// Fire the Iron Curtain at waypoint.
#define TACTION_PAUSE_SCENARIO							((TActionType)110)		// Pause the scenario for a time.
#define TACTION_EJECT_OCCUPANTS							((TActionType)111)		// Turn the occupants out of the attached building.
#define TACTION_JUMP_VIEWPOINT							((TActionType)112)		// Jump the tactical view to waypoint.
#define TACTION_CHEER									((TActionType)113)		// Make a house's infantry cheer.
#define TACTION_SWITCH_TAB								((TActionType)114)		// Open the specified sidebar tab.
#define TACTION_FLASH_CAMEO								((TActionType)115)		// Flash a cameo in the sidebar.
#define TACTION_STOP_SOUND_AT							((TActionType)116)		// Stop the sounds at waypoint.
#define TACTION_PLAY_INGAME_MOVIE_PAUSE					((TActionType)117)		// Play movie ingame with the game paused.
#define TACTION_CLEAR_SMUDGES							((TActionType)118)		// Remove all smudges from the map.
#define TACTION_DESTROY_ALL_OBJECTS						((TActionType)119)		// Destroy everything a house owns.
#define TACTION_DESTROY_ALL_BUILDINGS					((TActionType)120)		// Destroy all of a house's buildings.
#define TACTION_DESTROY_ALL_NON_NAVAL_UNITS				((TActionType)121)		// Destroy all of a house's land units.
#define TACTION_DESTROY_ALL_NAVAL_UNITS					((TActionType)122)		// Destroy all of a house's naval units.
#define TACTION_MIND_CONTROL_BUILDINGS					((TActionType)123)		// Take over a house's buildings by mind control.
#define TACTION_RELINQUISH_BUILDINGS					((TActionType)124)		// Give mind-controlled buildings back.
#define TACTION_CREATE_BUILDING_AT						((TActionType)125)		// Create a building at waypoint.
#define TACTION_RESTORE_STARTING_UNITS					((TActionType)126)
#define TACTION_SET_CHRONO_SCREEN_EFFECT				((TActionType)127)		// Start the chrono effect over the screen.
#define TACTION_TELEPORT_HOUSE							((TActionType)128)		// Teleport a house's units to waypoint.
#define TACTION_SET_SW_CHARGE_LEVEL						((TActionType)129)		// Set the charge of a super weapon.
#define TACTION_RESTORE_STARTING_BUILDINGS				((TActionType)130)
#define TACTION_FLASH_BUILDINGS_OF_TYPE					((TActionType)131)		// Flash all buildings of a type.
#define TACTION_SET_SW_RECHARGE_TIME					((TActionType)132)		// Set the recharge time of a super weapon.
#define TACTION_RESET_SW_RECHARGE_TIME					((TActionType)133)		// Put a super weapon's recharge time back to normal.
#define TACTION_RESET_SW								((TActionType)134)		// Start a super weapon's recharge again.
#define TACTION_SET_PREFERRED_TARGET_CELL				((TActionType)135)
#define TACTION_RESET_TARGET_CELL						((TActionType)136)
#define TACTION_SET_BASE_CENTER							((TActionType)137)
#define TACTION_RESET_BASE_CENTER						((TActionType)138)
#define TACTION_RADAR_BLACKOUT							((TActionType)139)		// Black out the radar for a time.
#define TACTION_SET_DEFENSE_CELL						((TActionType)140)
#define TACTION_RESET_DEFENSE_CELL						((TActionType)141)
#define TACTION_SET_TINT_RED							((TActionType)142)		// Set the red part of the map tint.
#define TACTION_SET_TINT_GREEN							((TActionType)143)		// Set the green part of the map tint.
#define TACTION_SET_TINT_BLUE							((TActionType)144)		// Set the blue part of the map tint.
#define TACTION_CENTER_ON_BASE							((TActionType)145)

// Trigger events.
#define TEVENT_LAND_UNITS_DESTROYED						((TEventType)56)		// All of a house's land units and infantry destroyed.
#define TEVENT_BUILDING_NOT_EXIST						((TEventType)57)		// When the specified building does not exist.
#define TEVENT_POWER_FULL								((TEventType)58)		// When power is at 100% or more.
#define TEVENT_ENTERED_OR_OVERFLOWN						((TEventType)59)		// When a unit enters or flies over.
#define TEVENT_TECHTYPE_EXISTS							((TEventType)60)		// When enough objects of a type exist.
#define TEVENT_TECHTYPE_NOT_EXIST						((TEventType)61)		// When no object of a type exists.

// Team missions.
#define TMISSION_MOVE_TO_ENEMY_APPROACH					((TeamMissionType)53)
#define TMISSION_MOVE_TO_BASE_FRONT						((TeamMissionType)54)
#define TMISSION_IRON_CURTAIN							((TeamMissionType)55)
#define TMISSION_CHRONO_BUILDING						((TeamMissionType)56)
#define TMISSION_CHRONO_ATTACK							((TeamMissionType)57)
#define TMISSION_MOVETO_FRIENDLY_BUILDING_WITH_PROPERTY	((TeamMissionType)58)
#define TMISSION_ATT_WAYPT_BUILDING						((TeamMissionType)59)
#define TMISSION_ENTER_GRINDER							((TeamMissionType)60)
#define TMISSION_ENTER_TANK_BUNKER						((TeamMissionType)61)
#define TMISSION_ENTER_BIO_REACTOR						((TeamMissionType)62)
#define TMISSION_ENTER_BATTLE_BUNKER					((TeamMissionType)63)
#define TMISSION_GARRISON_STRUCTURE						((TeamMissionType)64)

// Infantry actions.
#define DO_SWIM											((DoType)17)
#define DO_WET_IDLE1									((DoType)18)
#define DO_WET_IDLE2									((DoType)19)
#define DO_WET_DIE1										((DoType)20)
#define DO_WET_DIE2										((DoType)21)
#define DO_WET_ATTACK									((DoType)22)
#define DO_DEPLOY										((DoType)27)
#define DO_DEPLOYED										((DoType)28)
#define DO_DEPLOYED_FIRE								((DoType)29)
#define DO_DEPLOYED_IDLE								((DoType)30)
#define DO_UNDEPLOY										((DoType)31)
#define DO_CHEER										((DoType)32)
#define DO_PARADROP										((DoType)33)
#define DO_AIR_DEATH_START								((DoType)34)
#define DO_AIR_DEATH_FALLING							((DoType)35)
#define DO_AIR_DEATH_FINISH								((DoType)36)
#define DO_PANIC										((DoType)37)
#define DO_SHOVEL										((DoType)38)
#define DO_CARRY										((DoType)39)
#define DO_SECONDARY_FIRE								((DoType)40)
#define DO_SECONDARY_PRONE								((DoType)41)

// Network commands.
#define NET_TAUNT										((NetCommandType)29)
#define NET_PLACE_BEACON								((NetCommandType)32)
#define NET_DELETE_BEACON								((NetCommandType)33)
#define NET_BEACON_TEXT									((NetCommandType)34)
#define NET_COOP_CONFIRM								((NetCommandType)35)
#define NET_COOP_LEAVE									((NetCommandType)36)
#define NET_COOP_NOT_READY								((NetCommandType)37)
#define NET_COOP_READY									((NetCommandType)38)
#define NET_START_REMINDER								((NetCommandType)40)
#define NET_DONT_GO										((NetCommandType)42)
#define NET_COOP_NEXT_MISSION							((NetCommandType)49)
#define NET_COOP_OPTIONS								((NetCommandType)50)
#define NET_COOP_SLOT									((NetCommandType)51)
#define NET_COOP_REQUEST_CONFIRM						((NetCommandType)52)

// AI trigger conditions.
#define AIT_IRON_CURTAIN_CHARGED						((AITriggerEnum)5)
#define AIT_CHRONOSPHERE_CHARGED						((AITriggerEnum)6)
#define AIT_CIVILIAN_OWNS_X_COND_N						((AITriggerEnum)7)

// Special dialogs.
#define SDLG_RESTATE_MISSION							((SpecialDialogType)9)

// Waves.
#define WAVE_MAGNETIC									((WaveType)3)

// Overlays.
#define OVERLAY_LOWBRIDGE2_27							((OverlayType)0xE7)
#define OVERLAY_LOWBRIDGE2_28							((OverlayType)0xE8)
