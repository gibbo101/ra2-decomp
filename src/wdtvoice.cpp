// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "audplay.h"

#include "vox.h"
#include "_mixfile.h"
#include "ccfile.h"
#include "ccrand.h"
#include "data.h"
#include "dsaudio.h"
#include "globals.h"
#include "goptions.h"
#include "ini.h"
#include "mixfile.h"
#include "wdttour.h"
#include "wdtfaction.h"
#include "geometry.h"

#include <math.h>
#include "wdtowner.hh"

// SYNTHETIC: GAMEMD 0x00770060 SYMBOL
// _$E9
// SYNTHETIC: GAMEMD 0x00770080 SYMBOL
// _$E19
// SYNTHETIC: GAMEMD 0x007700B0 SYMBOL
// _$E22
// SYNTHETIC: GAMEMD 0x007700D0 SYMBOL
// _$E25
// SYNTHETIC: GAMEMD 0x007700F0 SYMBOL
// _$E28
// SYNTHETIC: GAMEMD 0x00770110 SYMBOL
// _$E31
// SYNTHETIC: GAMEMD 0x00770130 SYMBOL
// _$E34
// SYNTHETIC: GAMEMD 0x00770150 SYMBOL
// _$E37
// SYNTHETIC: GAMEMD 0x00770190 SYMBOL
// _$E40
// SYNTHETIC: GAMEMD 0x007701C0 SYMBOL
// _$E43
// SYNTHETIC: GAMEMD 0x007701F0 SYMBOL
// _$E46
// SYNTHETIC: GAMEMD 0x00770220 SYMBOL
// _$E49
// SYNTHETIC: GAMEMD 0x00770230 SYMBOL
// _$E52
// SYNTHETIC: GAMEMD 0x00770250 SYMBOL
// _$E55

using namespace WorldDominationTour;

Wstring operator+(Wstring const & a, Wstring const & b);
extern void __fastcall Speech_Stop(bool clear);
struct AudioDevice;
extern AudioDevice * AudioGetDevice(void);

void __fastcall Parse_Index_List(Wstring const & text, VOICEINDEX_LIST & list);
bool __fastcall WDT_Make_Sound_Filename(int side, int index, Wstring & out);
bool __fastcall WDT_Random_Pick_Sound_Filename(int side, VOICEINDEX_LIST & list, Wstring & out);

VoxType __fastcall Vox_From_Name(char const * name);

// FUNCTION: GAMEMD 0x00770270
// WorldDominationTour::Voices::Voices
Voices::Voices(int side) :
	Side(side),
	IsIdle(true),
	QueuedSampleCount(0),
	Stream(NULL)
{
	AudioGetDevice();
	{ Wstring name("OldCycle"); Categories[VOICECAT_OLD_CYCLE].Set_Name(name); }
	{ Wstring name("History"); Categories[VOICECAT_HISTORY].Set_Name(name); }
	{ Wstring name("Status"); Categories[VOICECAT_STATUS].Set_Name(name); }
	{ Wstring name("Territory"); Categories[VOICECAT_TERRITORY].Set_Name(name); }
	{ Wstring name("Game"); Categories[VOICECAT_GAME].Set_Name(name); }
	{ Wstring name("Evacuate"); Categories[VOICECAT_EVACUATE].Set_Name(name); }
}

// FUNCTION: GAMEMD 0x00770430
// WorldDominationTour::Voices::~Voices
Voices::~Voices(void)
{
	if (QueuedSamples.Count() > 0) {
		Speech_Stop(true);
		QueuedSamples.Clear();
	}
	Timer = 0;
	if (Stream != NULL) {
		AudioStreamerDestroy((AudioStreamer *)Stream);
	}
}

// FUNCTION: GAMEMD 0x00770550
// WorldDominationTour::Voices::Init
void Voices::Init(INIClass const & ini, Wstring const & section)
{
	for (int i = 0; i < ARRAY_SIZE(Categories); i++) {
		int side = Side;
		{ Wstring name("Win"); Categories[i].Read_Voiceover(ini, section, side, OUTCOME_WIN, name); }
		{ Wstring name("Lose"); Categories[i].Read_Voiceover(ini, section, side, OUTCOME_LOSE, name); }
		{ Wstring name("Draw"); Categories[i].Read_Voiceover(ini, section, side, OUTCOME_DRAW, name); }
	}
	{ Wstring name("Startup"); Init_Standalone(ini, section, VOICE_STARTUP, name); }
	{ Wstring name("TerritorySelect"); Init_Standalone(ini, section, VOICE_TERRITORY_SELECT, name); }
}

// FUNCTION: GAMEMD 0x00770850
// WorldDominationTour::Voices::Init_Standalone
void Voices::Init_Standalone(INIClass const & ini, Wstring const & section, int voice, Wstring const & name)
{
	Wstring entry = operator+(WDT_Faction_Name(Side), name);
	Wstring result;
	{
		Wstring none("");
		ini.Get_String(section, entry, none, result);
	}
	Parse_Index_List(result, StandaloneVoices[voice]);
}

// FUNCTION: GAMEMD 0x00770970
// WorldDominationTour::Voices::Pick_Standard_Voice
bool Voices::Pick_Standard_Voice(int category, int outcome, Wstring & out)
{
	return(Categories[category].Pick_Standard_Sound(Side, outcome, out));
}

// FUNCTION: GAMEMD 0x00770A50
// WorldDominationTour::Voices::Pick_Emphasis_Voice
bool Voices::Pick_Emphasis_Voice(int category, int outcome, Wstring & out)
{
	return(Categories[category].Pick_Emphasis_Sound(Side, outcome, out));
}

// FUNCTION: GAMEMD 0x00770B30
// WorldDominationTour::Voices::Pick_Standalone_Voice
bool Voices::Pick_Standalone_Voice(int voice, Wstring & out)
{
	return(WDT_Random_Pick_Sound_Filename(Side, StandaloneVoices[voice], out));
}

// FUNCTION: GAMEMD 0x00770C10
bool __fastcall WDT_Random_Pick_Sound_Filename(int side, VOICEINDEX_LIST & list, Wstring & out)
{
	out.clear();
	int count = list.Count();
	if (count <= 0) {
		return(false);
	}
	return(WDT_Make_Sound_Filename(side, list[count == 1 ? 0 : NonCriticalRandomNumber(0, count - 1)], out));
}

// FUNCTION: GAMEMD 0x00770CE0
bool __fastcall WDT_Make_Sound_Filename(int side, int index, Wstring & out)
{
	if (side == WDT_FACTION_SOVIET) {
		out = "WWD-Soviet" + Wstring_FromInt(index, 2);
	} else {
		out = "WWD_Allied" + Wstring_FromInt(index, 2);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x00770D70
void __fastcall Parse_Index_List(Wstring const & text, VOICEINDEX_LIST & list)
{
	list.Clear();
	Wstring token;
	int pos = text.getToken(0, ",", token);
	while (pos != -1) {
		list.Add(token.toInt());
		pos = text.getToken(pos, ",", token);
	}
}

// FUNCTION: GAMEMD 0x00770E10
// WorldDominationTour::Voices::Category::Category
Voices::Category::Category(void)
{
	Name = "";
}

// FUNCTION: GAMEMD 0x00770E60
// WorldDominationTour::Voices::Category::Set_Name
void Voices::Category::Set_Name(Wstring const & name)
{
	Name = name;
}

// FUNCTION: GAMEMD 0x00770E70
// WorldDominationTour::Voices::Category::Read
void Voices::Category::Read(INIClass const & ini, Wstring const & section, int side)
{
	{ Wstring name("Win"); Read_Voiceover(ini, section, side, OUTCOME_WIN, name); }
	{ Wstring name("Lose"); Read_Voiceover(ini, section, side, OUTCOME_LOSE, name); }
	{ Wstring name("Draw"); Read_Voiceover(ini, section, side, OUTCOME_DRAW, name); }
}

// FUNCTION: GAMEMD 0x00770F10
// WorldDominationTour::Voices::Category::Pick_Standard_Sound
bool Voices::Category::Pick_Standard_Sound(int side, int outcome, Wstring & out)
{
	return(WDT_Random_Pick_Sound_Filename(side, VoiceIndexes[outcome][0], out));
}

// FUNCTION: GAMEMD 0x00770FE0
// WorldDominationTour::Voices::Category::Pick_Emphasis_Sound
bool Voices::Category::Pick_Emphasis_Sound(int side, int outcome, Wstring & out)
{
	return(WDT_Random_Pick_Sound_Filename(side, VoiceIndexes[outcome][1], out));
}


// FUNCTION: GAMEMD 0x007710B0
// WorldDominationTour::Voices::Category::Read_Voiceover
void Voices::Category::Read_Voiceover(INIClass const & ini, Wstring const & section, int side, int outcome, Wstring const & name)
{
	Wstring entry = operator+(WDT_Faction_Name(side), Name).operator+(name);
	Wstring result;
	{
		Wstring none("");
		ini.Get_String(section, entry, none, result);
	}
	Parse_Index_List(result, VoiceIndexes[outcome][0]);
	entry += "Emphasis";
	{
		Wstring none("");
		ini.Get_String(section, entry, none, result);
	}
	Parse_Index_List(result, VoiceIndexes[outcome][1]);
}

// FUNCTION: GAMEMD 0x007712C0
// WorldDominationTour::Voices::Queue
void Voices::Queue(int category, int outcome, bool emphasis, bool count_queued, int delay)
{
	Discard();
	Wstring name;
	if (Pick_Standard_Voice(category, outcome, name)) {
		if (!Is_Speaking()) {
			Timer = delay;
		}
		QueuedSamples.Add(name);
		if (count_queued) {
			QueuedSampleCount++;
		}
		if (emphasis) {
			if (Pick_Emphasis_Voice(category, outcome, name)) {
				QueuedSamples.Add(name);
				if (count_queued) {
					QueuedSampleCount++;
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x007714B0
// WorldDominationTour::Voices::Queue
void Voices::Queue(int voice, bool count_queued, int delay)
{
	Discard();
	Wstring name;
	if (Pick_Standalone_Voice(voice, name)) {
		if (!Is_Speaking()) {
			Timer = delay;
		}
		QueuedSamples.Add(name);
		if (count_queued) {
			QueuedSampleCount++;
		}
	}
}

// FUNCTION: GAMEMD 0x00771620
// WorldDominationTour::Voices::Advance
void Voices::Advance(void)
{
	if (Timer == 0 && QueuedSamples.Count() > 0 && !Is_Speaking()) {
		if (!IsIdle) {
			QueuedSamples.Delete_Index(0);
			if (QueuedSampleCount > 0) {
				QueuedSampleCount--;
			}
		}
		if (QueuedSamples.Count() > 0) {
			VoxClass::PlayIndex(Vox_From_Name(QueuedSamples[0].get()), -1, -1);
			IsIdle = false;
		} else {
			QueuedSampleCount = 0;
			IsIdle = true;
		}
	}
}

// FUNCTION: GAMEMD 0x00771710
// WorldDominationTour::Voices::Discard
void Voices::Discard(void)
{
	int last = QueuedSamples.Count();
	while (last-- > QueuedSampleCount) {
		QueuedSamples.Delete_Index(last);
	}
	if (QueuedSampleCount == 0) {
		IsIdle = true;
	}
}

// FUNCTION: GAMEMD 0x00771780
void Voices_Noop1(void)
{
}

// FUNCTION: GAMEMD 0x00771790
void Voices_Noop2(void)
{
}

// FUNCTION: GAMEMD 0x007717A0
// WorldDominationTour::Voices::Cleanup
void Voices::Cleanup(void)
{
	if (QueuedSamples.Count() > 0) {
		Speech_Stop(true);
		QueuedSamples.Clear();
	}
	Timer = 0;
}

// FUNCTION: GAMEMD 0x007717F0
// WorldDominationTour::Voices::Playing
bool Voices::Playing(void)
{
	return(Is_Speaking());
}

// FUNCTION: GAMEMD 0x00771800
// WorldDominationTour::Voices::Create_Anim
MSAnim * Voices::Create_Anim(void)
{
	return(new Anim(this));
}

// FUNCTION: GAMEMD 0x00771850
// WorldDominationTour::Voices::Anim::Anim
Voices::Anim::Anim(Voices * voices) :
	MSAnim(0, 0, false),
	VoicePlayer(voices)
{
}

// FUNCTION: GAMEMD 0x00771890
// WorldDominationTour::Voices::Anim::~Anim
Voices::Anim::~Anim(void)
{
}

// FUNCTION: GAMEMD 0x007718A0
// WorldDominationTour::Voices::Anim::Set_Active
void Voices::Anim::Set_Active(bool active)
{
	Active = active;
	if (!Active) {
		VoicePlayer->Cleanup();
	}
}

// FUNCTION: GAMEMD 0x00771900
// WorldDominationTour::Voices::Anim::Pause
void Voices::Anim::Pause(void)
{
	Timer.Stop();
}

// FUNCTION: GAMEMD 0x00771950
// WorldDominationTour::Voices::Anim::Resume
void Voices::Anim::Resume(void)
{
	Timer.Start();
}

// TEMPLATE: GAMEMD 0x00771970
// ?Advance@Anim@Voices@WorldDominationTour@@UAE_NPAVSurface@@AAV?$TRect@H@@@Z
bool Voices::Anim::Advance(Surface * surface, Rect & rect)
{
	VoicePlayer->Advance();
	return(false);
}

// TEMPLATE: GAMEMD 0x00771980
// ?Redraw@Anim@Voices@WorldDominationTour@@UAEXPAVSurface@@PBV?$TRect@H@@@Z
void Voices::Anim::Redraw(Surface * surface, Rect const * rect)
{
	VoicePlayer->Advance();
}

// TEMPLATE: GAMEMD 0x00771990
// ?Get_Rect@Anim@Voices@WorldDominationTour@@UBE?AV?$TRect@H@@XZ
Rect Voices::Anim::Get_Rect(void) const
{
	return(Rect());
}

// FUNCTION: GAMEMD 0x007719C0
// WorldDominationTour::Voices::Anim::Has_Finished
bool Voices::Anim::Has_Finished(void) const
{
	return(VoicePlayer->Playing() == false);
}

// TEMPLATE: GAMEMD 0x007719D0
// ?Restore@Anim@Voices@WorldDominationTour@@UAEXABV?$TRect@H@@@Z
void Voices::Anim::Restore(Rect const & rect)
{
	VoicePlayer->Advance();
}

// TEMPLATE: GAMEMD 0x007719E0
// ??_F?$DynamicVectorClass@I@@QAEXXZ

// TEMPLATE: GAMEMD 0x00771A00
// ??1?$DynamicVectorClass@I@@UAE@XZ

// SYNTHETIC: GAMEMD 0x00771A30
// ??_GAnim@Voices@WorldDominationTour@@UAEPAXI@Z
