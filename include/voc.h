// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "audioctl.h"
#include "audlist.h"
#include "audlevel.h"
#include "coord.h"
#include "vector.h"

#include "voc.hh"

class CCINIClass;
class INIClass;
class VocClass;
class VocEntry;

extern DynamicVectorClass<VocEntry *> VocArray;
extern bool DAT_008464AC;

void Init_Vocs(CCINIClass const &ini);
void Free_Vocs(void);

int Sound_Effect(VocType voc, float volume=1, int=0);
int Voice_Sound_Effect(VocType voc, float volume=1);
int Sound_Effect(VocType voc, Coord const & coord);
VocClass * VocClass_From_Name(char const * name);
VocEntry * __fastcall FUN_00751520(char const * name);
int __fastcall FUN_007515C0(VocEntry * entry);
char const * Voc_Name(VocType voc);

enum ContextType {
	IN_NOVAR,
	IN_VAR
};

class VocClass
{
	public:

		static void * PlayAt(int voc, Coord const & coord, AudioController * controller = NULL);
		static void * PlayGlobal(int voc, float volume, int panning, AudioController * controller = NULL);
		static void * PlayIndexAtPos(int voc, Coord const & coord, int flag);
		static VocType From_Name(char const * name);
		VocType Voc_Type(void);
		static int __fastcall FindIndex(char const * name);

		char const * Audio_Event_Type_Name(void);
		int Audio_Event_Type_Range(void);
		float Audio_Event_Type_Get_Rate(void);
		int Audio_Event_Type_Flags(void);
		AudioEvent * FUN_00405190(void);
		int Audio_Event_Type_Loops_Forever(void);
		int __fastcall Audio_Event_Type_Add_Sample(char const * sample);
		void __fastcall Audio_Event_Type_Set_Intro(int attack);
		void __fastcall Audio_Event_Type_Set_Outro(int decay);
		void __fastcall Audio_Event_Type_Set_Priority(int priority);
		void __fastcall Audio_Event_Type_Set_Volume(int volume);
		void __fastcall Audio_Event_Type_Set_Type(int type);
		void __fastcall Audio_Event_Type_Set_Limit(int limit);
		void __fastcall Audio_Event_Type_Set_Range(int range);
		void Audio_Event_Type_Set_Min_Volume(float minVolume);
		void __fastcall Audio_Event_Type_Set_Flags(int control);
		void __fastcall Audio_Event_Type_Set_Delay(int minDelay, int maxDelay);
		void __fastcall Audio_Event_Type_Set_FShift(int minShift, int maxShift);
		void __fastcall Audio_Event_Type_Set_Percent(int shift);
		void __fastcall Audio_Event_Type_Set_Loop(int loop);

		ListNode Header;
		int SamplesOK;
		unsigned Control;
		unsigned Type;
		AudioLevel Volume;
		unsigned unknown_38;
		unsigned unknown_3C;
		int Priority;
		int Count;
		int Limit;
		int Loop;
		int Range;
		float MinVolume;
		unsigned MinDelay;
		unsigned MaxDelay;
		int MinFDelta;
		int MaxFDelta;
		int VShift;
		char Name[32];
		ListHead local;
		int lastFrame;
		unsigned lastBucketStamp;
		int maxPri;
		ListNode nodeVol;
		unsigned maxVol;
		int SampleIndex[32];
		int NumSamples;
		int Attack;
		int Decay;
		unsigned unknown_140;
		unsigned unknown_144;
};

class VocEntry
{
	public:
		VocEntry(char const * name);
		~VocEntry(void);

		bool Read_INI(INIClass & ini);

		char const * Name(void);

		VocClass * Voc;
};
