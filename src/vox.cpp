// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "audlist.h"
#include "geometry.h"
#include "voc.h"
#include "_mixfile.h"
#include "_rect.h"
#include "_tactica.h"
#include "ccini.h"
#include "dsaudio.h"
#include "globals.h"
#include "mixfile.h"
#include "ini.h"
#include "vector.h"
#include "vox.h"
#include "audplay.h"
#include <objidl.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include "country.hh"
#include "voxtype.hh"

enum VoxStateType {
	VOX_STATE_PLAYING,
	VOX_STATE_QUEUED,
	VOX_STATE_IDLE
};

// SYNTHETIC: GAMEMD 0x00752020 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00752050 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00752070 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x00752090 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x007520B0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x007520D0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x007520F0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00752130 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00752160 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00752190 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x007521C0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x007521D0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x007521F0 SYMBOL
// _$E38

// SYNTHETIC: GAMEMD 0x00752210 SYMBOL
// _$E52
// SYNTHETIC: GAMEMD 0x00752250 SYMBOL
// _$E50
DynamicVectorClass<VoxClass *> VoxArray;

extern int AudioDeviceAvailable(void);
extern AudioDevice * AudioGetDevice(void);
extern unsigned __int64 __fastcall AudioGetTime(void);

struct VoxNode : ListNode
{
	VoxClass * Vox;
	int Unused;
	int Priority;
	int Type;
	int Id;
};

volatile int SpeechHolds;
volatile int SpeechSuspendDepth;
ListHead ImmediateSpeechQueue;
ListHead HighPrioritySpeechQueue;
ListHead SpeechQueuesByPriority[4];
VoxNode * NextSpeechNode;
int SpeechQueuesReady;
int SpeechIdCounter;
VoxClass * CurrentSpeech;
int EVAIndex = 0;
AudioStreamer * EVAStream;
unsigned __int64 SpeechInterval;
int LastSpeechType;
int LastSpeechPriority;
extern bool Debug_Quiet;
extern AudioAttribs * AudioVoiceAttribs;
extern AudioAttribs * AudioGroupAttribs2;
void Flush_Speech(void);
VoxNode * __fastcall Speech_Find(VoxClass * vox);
void __fastcall Speech_Enqueue(VoxClass * vox, int type, int priority);
void Speak_AI(void);

// FUNCTION: GAMEMD 0x00752290
int Speech_Init(void)
{
	SpeechHolds = 0;
	SpeechSuspendDepth = 0;
	for (int i = 0; i < ARRAY_SIZE(SpeechQueuesByPriority); i++) {
		ListInit(&SpeechQueuesByPriority[i]);
	}
	ListInit(&HighPrioritySpeechQueue);
	ListInit(&ImmediateSpeechQueue);
	NextSpeechNode = NULL;
	SpeechQueuesReady = 1;
	if (!EVAStream) {
		EVAStream = AudioStreamerCreate(AudioGetDevice(), 3000);
		if (!EVAStream) {
			return 0;
		}
	}
	AudioStreamerSetName(EVAStream, "EVA Stream");
	AudioStreamerSetAttribs(EVAStream, AudioVoiceAttribs);
	AudioStreamerSetFadeAttribs(EVAStream, AudioGroupAttribs2);
	return 1;
}

// FUNCTION: GAMEMD 0x00752340
void Speech_Shutdown(void)
{
	Flush_Speech();
	if (EVAStream) {
		AudioStreamerStop(EVAStream);
		AudioStreamerDestroy(EVAStream);
		EVAStream = NULL;
	}
}

static inline VoxClass * Release_Vox_Node(VoxNode * node, bool cancel, int * type = NULL, int * priority = NULL)
{
	VoxClass * vox = node->Vox;
	if (cancel) {
		vox->State = VOX_STATE_IDLE;
	}
	if (type != NULL) {
		*type = node->Type;
	}
	if (priority != NULL) {
		*priority = node->Priority;
	}
	delete node;
	return vox;
}

// FUNCTION: GAMEMD 0x00752370
void Flush_Speech(void)
{
	if (!SpeechQueuesReady) {
		return;
	}
	if (NextSpeechNode) {
		NextSpeechNode->Vox->State = VOX_STATE_IDLE;
		delete NextSpeechNode;
		NextSpeechNode = NULL;
	}
	VoxNode * node;
	while ((node = (VoxNode *)ListFirstItem(&HighPrioritySpeechQueue)) != NULL) {
		ListNodeRemove(node);
		Release_Vox_Node(node, true);
	}
	while ((node = (VoxNode *)ListFirstItem(&ImmediateSpeechQueue)) != NULL) {
		ListNodeRemove(node);
		Release_Vox_Node(node, true);
	}
	for (int i = 0; i < ARRAY_SIZE(SpeechQueuesByPriority); i++) {
		while ((node = (VoxNode *)ListFirstItem(&SpeechQueuesByPriority[i])) != NULL) {
			ListNodeRemove(node);
			Release_Vox_Node(node, true);
		}
	}
}

// FUNCTION: GAMEMD 0x00752460
char const * __fastcall Speech_Name(VoxType index)
{
	if (index != VOX_NONE && index >= 0 && index < VoxArray.Count()) {
		return (char const *)VoxArray[index];
	}
	return "none";
}

// FUNCTION: GAMEMD 0x00752480
void VoxClass::PlayIndex(int index, int type, int priority)
{
	if (EVAStream && index >= 0 && index < VoxArray.Count() && !SpeechHolds) {
		VoxClass * vox = VoxArray[index];
		if (vox != CurrentSpeech) {
			if (type == -1) {
				type = vox->Type;
			}
			if (priority == -1) {
				priority = vox->Priority;
			}
			if (CurrentSpeech && type == VOX_TYPE_INTERRUPT) {
				VoxNode * node;
				while ((node = (VoxNode *)ListFirstItem(&ImmediateSpeechQueue)) != NULL) {
					ListNodeRemove(node);
					Release_Vox_Node(node, true);
				}
				if (CurrentSpeech) {
					CurrentSpeech->State = VOX_STATE_IDLE;
					CurrentSpeech = NULL;
				}
				if (EVAStream) {
					AudioStreamerStop(EVAStream);
				}
				Flush_Speech();
				SpeechInterval = 0;
			}
			VoxNode * found = Speech_Find(vox);
			if (!found || found->Type != type) {
				Speech_Enqueue(vox, type, priority);
			}
			Speak_AI();
		}
	}
}

// FUNCTION: GAMEMD 0x00752590
void __fastcall Speech_Enqueue(VoxClass * vox, int type, int priority)
{
	VoxNode * node = (VoxNode *)operator new(sizeof(VoxNode));
	ListNodeInit(node);
	node->Vox = vox;
	node->Priority = priority;
	node->Type = type;
	node->Id = SpeechIdCounter % 100;
	SpeechIdCounter++;
	vox->State = VOX_STATE_QUEUED;
	if (type == VOX_TYPE_QUEUED_INTERRUPT) {
		ListNodeInsert(&ImmediateSpeechQueue, node);
		return;
	}
	if (type == VOX_TYPE_QUEUE) {
		ListNodeInsert(&SpeechQueuesByPriority[priority], node);
		return;
	}
	if (priority == VOX_PRIORITY_CRITICAL) {
		ListNodeInsert(&HighPrioritySpeechQueue, node);
		return;
	}
	if (ImmediateSpeechQueue.prev == &ImmediateSpeechQueue && HighPrioritySpeechQueue.prev == &HighPrioritySpeechQueue) {
		if (!NextSpeechNode || NextSpeechNode->Priority < priority) {
			NextSpeechNode = node;
			return;
		}
	}
	vox->State = VOX_STATE_IDLE;
	delete node;
}

// FUNCTION: GAMEMD 0x00752680
VoxNode * __fastcall Speech_Find(VoxClass * vox)
{
	VoxNode * node;
	for (node = (VoxNode *)ListFirstItem(&HighPrioritySpeechQueue); node; node = (VoxNode *)ListNextItem(node)) {
		if (node->Vox == vox) {
			return node;
		}
	}
	if (NextSpeechNode && NextSpeechNode->Vox == vox) {
		return NextSpeechNode;
	}
	for (int i = VOX_PRIORITY_CRITICAL; i >= VOX_PRIORITY_LOW; i--) {
		for (node = (VoxNode *)ListFirstItem(&SpeechQueuesByPriority[i]); node; node = (VoxNode *)ListNextItem(node)) {
			if (node->Vox == vox) {
				return node;
			}
		}
	}
	for (node = (VoxNode *)ListFirstItem(&ImmediateSpeechQueue); node; node = (VoxNode *)ListNextItem(node)) {
		if (node->Vox == vox) {
			return node;
		}
	}
	return NULL;
}

static int FindVox(char const * name)
{
	for (int i = 0; i < VoxArray.Count(); i++) {
		if (strcmpi(name, (char const *)VoxArray[i]) == 0) {
			return i;
		}
	}
	return -1;
}

// FUNCTION: GAMEMD 0x00752700
void VoxClass::Play(char const * name, int type, int priority)
{
	if (name) {
		PlayIndex(FindVox(name), type, priority);
	}
}

// FUNCTION: GAMEMD 0x00752760
void Speak_AI(void)
{
	if (Debug_Quiet || !AudioDeviceAvailable() || !EVAStream || AudioStreamerIsPlaying(EVAStream)) {
		return;
	}
	if (AudioGetTime() <= SpeechInterval + AudioStreamerEndTimeStamp(EVAStream) || SpeechSuspendDepth) {
		return;
	}
	if (CurrentSpeech) {
		CurrentSpeech->State = VOX_STATE_IDLE;
		CurrentSpeech = NULL;
	}
	int type = 0;
	int priority = 0;
	VoxNode * node = (VoxNode *)ListFirstItem(&ImmediateSpeechQueue);
	if (node) {
		ListNodeRemove(node);
		if (NextSpeechNode) {
			delete NextSpeechNode;
			NextSpeechNode = NULL;
		}
	} else {
		node = (VoxNode *)ListFirstItem(&HighPrioritySpeechQueue);
		if (node) {
			ListNodeRemove(node);
			if (NextSpeechNode) {
				delete NextSpeechNode;
				NextSpeechNode = NULL;
			}
		} else if (NextSpeechNode) {
			node = NextSpeechNode;
			NextSpeechNode = NULL;
		} else {
			for (int i = VOX_PRIORITY_CRITICAL; i >= VOX_PRIORITY_LOW; --i) {
				node = (VoxNode *)ListFirstItem(&SpeechQueuesByPriority[i]);
				if (node) {
					ListNodeRemove(node);
					break;
				}
			}
		}
	}
	VoxClass * vox = NULL;
	if (node) {
		vox = Release_Vox_Node(node, false, &type, &priority);
	}
	if (vox) {
		vox->State = VOX_STATE_IDLE;
		char name[256];
		strcpy(name, vox->GetFilename());
		strcat(name, ".WAV");
		if (AudioStreamerPlayWAV(EVAStream, name, true)) {
			SpeechInterval = 500;
			CurrentSpeech = vox;
			LastSpeechType = type;
			LastSpeechPriority = priority;
			vox->State = VOX_STATE_PLAYING;
		}
	}
}

// FUNCTION: GAMEMD 0x007529A0
void __fastcall Speech_Stop(bool clear)
{
	if (CurrentSpeech) {
		CurrentSpeech->State = VOX_STATE_IDLE;
		CurrentSpeech = NULL;
	}
	if (EVAStream) {
		AudioStreamerStop(EVAStream);
	}
	if (clear) {
		Flush_Speech();
	}
}

static bool Speech_Lists_Empty(void)
{
	if (ImmediateSpeechQueue.prev != &ImmediateSpeechQueue || HighPrioritySpeechQueue.prev != &HighPrioritySpeechQueue || NextSpeechNode) {
		return false;
	}
	for (int i = 0; i < ARRAY_SIZE(SpeechQueuesByPriority); i++) {
		if (SpeechQueuesByPriority[i].prev != &SpeechQueuesByPriority[i]) {
			return false;
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x007529E0
bool Is_Speaking(void)
{
	Speak_AI();
	return EVAStream && (AudioStreamerIsPlaying(EVAStream) || !Speech_Lists_Empty());
}

// FUNCTION: GAMEMD 0x00752A40
void VoxClass::SilenceIndex(int index)
{
	if (index >= 0 && index < VoxArray.Count()) {
		VoxNode * node;
		while ((node = Speech_Find(VoxArray[index])) != NULL) {
			if (node->prev != node) {
				ListNodeRemove(node);
			}
			if (node == NextSpeechNode) {
				NextSpeechNode = NULL;
			}
			Release_Vox_Node(node, true);
		}
	}
}

AudioStreamer * TauntAudioStream = NULL;
int TauntHoldCount;
int SpeechVolume = 255;

// FUNCTION: GAMEMD 0x00752AB0
void __fastcall Set_Speech_Volume(int volume)
{
	SpeechVolume = volume;
	if (volume >= 255) {
		SpeechVolume = 255;
	}
}

// FUNCTION: GAMEMD 0x00752AD0
int Aux_Stream_Init(void)
{
	if (!TauntAudioStream) {
		TauntAudioStream = AudioStreamerCreate(AudioGetDevice(), 3000);
		if (!TauntAudioStream) {
			return 0;
		}
	}
	AudioStreamerSetName(TauntAudioStream, "Taunt Stream");
	AudioStreamerSetAttribs(EVAStream, AudioVoiceAttribs);
	AudioStreamerSetFadeAttribs(EVAStream, AudioGroupAttribs2);
	TauntHoldCount = 0;
	return 1;
}

// FUNCTION: GAMEMD 0x00752B40
void Aux_Stream_Shutdown(void)
{
	if (TauntAudioStream) {
		AudioStreamerStop(TauntAudioStream);
		AudioStreamerDestroy(TauntAudioStream);
		TauntAudioStream = NULL;
	}
}

// FUNCTION: GAMEMD 0x00752B70
int __fastcall Play_Taunt(char taunt)
{
	if (TauntAudioStream && !TauntHoldCount) {
		char number = taunt & 0xf;
		if (number >= 1 && number <= 8) {
			char buffer[20];
			switch ((taunt >> 4) & 0xf) {
			case COUNTRY_AMERICA:
				sprintf(buffer, "taunts\\tauam%02i.wav", number);
				break;
			case COUNTRY_KOREA:
				sprintf(buffer, "taunts\\tauko%02i.wav", number);
				break;
			case COUNTRY_FRANCE:
				sprintf(buffer, "taunts\\taufr%02i.wav", number);
				break;
			case COUNTRY_GERMANY:
				sprintf(buffer, "taunts\\tauge%02i.wav", number);
				break;
			case COUNTRY_BRITAIN:
				sprintf(buffer, "taunts\\taubr%02i.wav", number);
				break;
			case COUNTRY_LIBYA:
				sprintf(buffer, "taunts\\tauli%02i.wav", number);
				break;
			case COUNTRY_IRAQ:
				sprintf(buffer, "taunts\\tauir%02i.wav", number);
				break;
			case COUNTRY_CUBA:
				sprintf(buffer, "taunts\\taucu%02i.wav", number);
				break;
			case COUNTRY_RUSSIA:
				sprintf(buffer, "taunts\\tauru%02i.wav", number);
				break;
			case COUNTRY_YURI:
				sprintf(buffer, "taunts\\tauyu%02i.wav", number);
				break;
			default:
				return 0;
			}
			return AudioStreamerPlayWAV(TauntAudioStream, buffer, false);
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x00752CA0
void Aux_Stream_Stop(void)
{
	if (TauntAudioStream) {
		AudioStreamerStop(TauntAudioStream);
	}
}

// FUNCTION: GAMEMD 0x00752CB0
VoxClass::VoxClass(char const * name)
{
	Volume = 1.0f;
	strcpy(Name, name);
	Files[0][0] = '\0';
	Files[1][0] = '\0';
	Files[2][0] = '\0';
	Priority = VOX_PRIORITY_NORMAL;
	Type = VOX_TYPE_STANDARD;
	State = VOX_STATE_IDLE;
	VoxArray.Add(this);
}

// FUNCTION: GAMEMD 0x00752D60
VoxClass::~VoxClass(void)
{
	VoxArray.Delete(this);
}

// FUNCTION: GAMEMD 0x00752DB0
bool VoxClass::LoadFromINI(INIClass & ini)
{
	char buffer[500];

	ini.Reset();
	Volume = 1.0f;
	if (ini.Is_Present(Name)) {
		Volume = ini.Get_Float(Name, "Volume", Volume);
		ini.Get_String(Name, "Type", "", buffer, sizeof(buffer));
		if (strlen(buffer)) {
			if (!strcmpi(buffer, "QUEUE")) {
				Type = VOX_TYPE_QUEUE;
			} else if (!strcmpi(buffer, "STANDARD")) {
				Type = VOX_TYPE_STANDARD;
			} else if (!strcmpi(buffer, "INTERRUPT")) {
				Type = VOX_TYPE_INTERRUPT;
			} else if (!strcmpi(buffer, "QUEUED_INTERRUPT")) {
				Type = VOX_TYPE_QUEUED_INTERRUPT;
			}
		}
		ini.Get_String(Name, "Priority", "", buffer, sizeof(buffer));
		if (strlen(buffer)) {
			if (!strcmpi(buffer, "LOW")) {
				Priority = VOX_PRIORITY_LOW;
			} else if (!strcmpi(buffer, "NORMAL")) {
				Priority = VOX_PRIORITY_NORMAL;
			} else if (!strcmpi(buffer, "IMPORTANT")) {
				Priority = VOX_PRIORITY_IMPORTANT;
			} else if (!strcmpi(buffer, "CRITICAL")) {
				Priority = VOX_PRIORITY_CRITICAL;
			}
		}
		ini.Get_String(Name, "Yuri", "", buffer, sizeof(buffer));
		strncpy(Files[0], buffer, sizeof(Files[0]));
		Files[0][8] = '\0';
		ini.Get_String(Name, "Russian", "", buffer, sizeof(buffer));
		strncpy(Files[1], buffer, sizeof(Files[1]));
		Files[1][8] = '\0';
		ini.Get_String(Name, "Allied", "", buffer, sizeof(buffer));
		strncpy(Files[2], buffer, sizeof(Files[2]));
		Files[2][8] = '\0';
		return true;
	}
	return false;
}

static int FindVoxChecked(char const * name)
{
	if (name == NULL) return VOX_NONE;
	return FindVox(name);
}

// FUNCTION: GAMEMD 0x00753000
void __fastcall Init_Vox_List(INIClass & ini)
{
	char const * const SECTION = "DialogList";

	if (ini.Is_Present(SECTION)) {
		int count = ini.Entry_Count(SECTION);
		for (int i = 0; i < count; i++) {
			char name[200];
			if (ini.Get_String(SECTION, ini.Get_Entry(SECTION, i), "", name, sizeof(name))) {
				VoxClass * vox;
				int index = FindVoxChecked(name);
				if (index == VOX_NONE) {
					vox = new VoxClass(name);
				} else {
					vox = VoxArray[index];
				}
				vox->LoadFromINI(ini);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x007531A0
void Speech_Free_All(void)
{
	if (CurrentSpeech) {
		CurrentSpeech->State = VOX_STATE_IDLE;
		CurrentSpeech = NULL;
	}
	if (EVAStream) {
		AudioStreamerStop(EVAStream);
	}
	Flush_Speech();
	while (VoxArray.Count() > 0) {
		VoxClass * vox = VoxArray[0];
		delete vox;
	}
}

// FUNCTION: GAMEMD 0x00753250
VoxType __fastcall Vox_From_Name(char const * name)
{
	return (VoxType)FindVoxChecked(name);
}

// FUNCTION: GAMEMD 0x007532A0
bool __fastcall Is_Speech_Finished(int index)
{
	if (index >= 0 && index < VoxArray.Count()) {
		return VoxArray[index]->State == VOX_STATE_IDLE;
	}
	return true;
}

// FUNCTION: GAMEMD 0x007532D0
VoxClass * VoxClass_From_Name(char const * name)
{
	if (name == NULL) return(NULL);

	if (!strcmpi(name, "<none>")) return(NULL);

	for (VoxType vox = VOX_FIRST; vox < VoxArray.Count(); vox = VoxType(vox + 1)) {
		if (stricmp(name, (char const *)VoxArray[vox]) == 0) {
			return(VoxArray[vox]);
		}
	}

	return(NULL);
}

// FUNCTION: GAMEMD 0x00753330
char const * Vox_Name(VoxType vox)
{
	if (vox != VOX_NONE && vox < VoxArray.Count()) {
		return((char const *)VoxArray[vox]);
	}
	return("<none>");
}

// FUNCTION: GAMEMD 0x00753350
int __fastcall Vox_Index_Of(VoxClass * vox)
{
	return VoxArray.ID(vox);
}

// FUNCTION: GAMEMD 0x00753380
char const * VoxClass::GetFilename(void) const
{
	if (EVAIndex == 0) {
		return Files[2];
	}
	if (EVAIndex == 1) {
		return Files[1];
	}
	return Files[0];
}

// FUNCTION: GAMEMD 0x007533A0
bool FUN_007533A0(void)
{
	return true;
}

// FUNCTION: GAMEMD 0x007533B0
HRESULT __fastcall Speech_Save(IStream * stream)
{
	unsigned tag = 'VoxS';
	HRESULT hr = stream->Write(&tag, sizeof(tag), NULL);
	if (SUCCEEDED(hr)) {
		tag = 'VoxE';
		hr = stream->Write(&tag, sizeof(tag), NULL);
	}
	return hr;
}

// FUNCTION: GAMEMD 0x007533F0
HRESULT __fastcall Speech_Load(IStream * stream)
{
	unsigned tag;
	int buf[3];

	if (CurrentSpeech) {
		CurrentSpeech->State = VOX_STATE_IDLE;
		CurrentSpeech = NULL;
	}
	if (EVAStream) {
		AudioStreamerStop(EVAStream);
	}
	Flush_Speech();
	HRESULT hr = stream->Read(&tag, sizeof(tag), NULL);
	if (SUCCEEDED(hr) && tag == 'VoxS') {
		hr = stream->Read(&tag, sizeof(tag), NULL);
		while (SUCCEEDED(hr)) {
			if (tag == 'VoxE') {
				break;
			}
			if (tag != 'VoxI') {
				hr = E_FAIL;
				break;
			}
			hr = stream->Read(buf, sizeof(buf), NULL);
			if (FAILED(hr)) {
				break;
			}
			if (EVAStream && buf[0] >= 0 && buf[0] < VoxArray.Count()) {
				Speech_Enqueue(VoxArray[buf[0]], buf[1], buf[2]);
			}
			hr = stream->Read(&tag, sizeof(tag), NULL);
		}
	}
	return hr;
}

// FUNCTION: GAMEMD 0x007534E0
void Set_EVA_Index(int index = 0)
{
	if (index == -1) {
		Set_EVA_Index();
		return;
	}
	EVAIndex = index;
}

// FUNCTION: GAMEMD 0x00753500
void Aux_Stream_Pause(void)
{
	if (TauntAudioStream) {
		AudioStreamerPause(TauntAudioStream);
	}
}

// FUNCTION: GAMEMD 0x00753510
void Taunt_Resume(void)
{
	if (TauntAudioStream) {
		AudioStreamerResume(TauntAudioStream);
	}
}

// FUNCTION: GAMEMD 0x00753520
int Aux_Stream_Hold(void)
{
	if (TauntAudioStream) {
		return ++TauntHoldCount;
	}
}

// FUNCTION: GAMEMD 0x00753540
void Aux_Stream_Unblock(void)
{
	if (TauntAudioStream) {
		TauntHoldCount--;
		if (TauntHoldCount < 0) {
			TauntHoldCount = 0;
		}
	}
}

// FUNCTION: GAMEMD 0x00753570
int Add_Speech_Hold(void)
{
	int count = SpeechHolds + 1;
	SpeechHolds = count;
	return count;
}

// FUNCTION: GAMEMD 0x00753580
void Remove_Speech_Hold(void)
{
	if (SpeechHolds != 0) {
		if (--SpeechHolds < 0) {
			SpeechHolds = 0;
		}
	}
}

// FUNCTION: GAMEMD 0x007535B0
int Theme_Suspend(void)
{
	if (EVAStream) {
		AudioStreamerPause(EVAStream);
	}
	int count = SpeechSuspendDepth + 1;
	SpeechSuspendDepth = count;
	return count;
}

// FUNCTION: GAMEMD 0x007535D0
void Speech_Reset(void)
{
	if (CurrentSpeech) {
		CurrentSpeech->State = VOX_STATE_IDLE;
		CurrentSpeech = NULL;
	}
	if (EVAStream) {
		AudioStreamerStop(EVAStream);
	}
	Flush_Speech();
	SpeechSuspendDepth = 0;
	SpeechHolds = 0;
}

// FUNCTION: GAMEMD 0x00753620
void Theme_Resume(void)
{
	if (EVAStream) {
		AudioStreamerResume(EVAStream);
	}
	if (SpeechSuspendDepth != 0) {
		if (--SpeechSuspendDepth < 0) {
			SpeechSuspendDepth = 0;
		}
	}
}

// TEMPLATE: GAMEMD 0x00753650
// ?Clear@?$DynamicVectorClass@PAVVoxClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x00753680
// ?ID@?$DynamicVectorClass@PAVVoxClass@@@@UAEHPBQAVVoxClass@@@Z
// TEMPLATE: GAMEMD 0x007536A0
// ?GetItem@?$VectorClass@PAVVoxClass@@@@UBEPAVVoxClass@@H@Z
// TEMPLATE: GAMEMD 0x007536B0
// ??8?$VectorClass@PAVVoxClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x007536F0
// ?Resize@?$VectorClass@PAVVoxClass@@@@UAE_NHPBQAVVoxClass@@@Z

// TEMPLATE: GAMEMD 0x007537A0
// ?Clear@?$VectorClass@PAVVoxClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x007537D0
// ?ID@?$VectorClass@PAVVoxClass@@@@UAEHABQAVVoxClass@@@Z
// TEMPLATE: GAMEMD 0x00753810
// ?ID@?$VectorClass@PAVVoxClass@@@@UAEHPBQAVVoxClass@@@Z
// TEMPLATE: GAMEMD 0x00753830
// ?Resize@?$DynamicVectorClass@PAVVoxClass@@@@UAE_NHPBQAVVoxClass@@@Z
// TEMPLATE: GAMEMD 0x007538E0
// ?ID@?$DynamicVectorClass@PAVVoxClass@@@@UAEHABQAVVoxClass@@@Z
// SYNTHETIC: GAMEMD 0x00753910
// ??_G?$VectorClass@PAVVoxClass@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00753960
// ??_G?$DynamicVectorClass@PAVVoxClass@@@@UAEPAXI@Z
