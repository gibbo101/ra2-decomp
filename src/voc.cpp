// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "audlist.h"
#include "audmem.h"
#include "rect.h"
#include "geometry.h"
#include "voc.h"
#include "audevent.h"
#include "_mixfile.h"
#include "_rect.h"
#include "_tactica.h"
#include "ccini.h"
#include "dsaudio.h"
#include "globals.h"
#include "goptions.h"
#include "mixfile.h"
#include "tactical.h"
#include "ini.h"
#include "vector.h"
#include "vox.h"
#include <objidl.h>
#include <math.h>
#include <string.h>
#include <stdio.h>

VocEvent * __fastcall Audio_Event_Type_Find(char const * name);
struct SoundNode : ListNode
{
	AudioController Controller;
	Coord Position;
	int Flag;
	volatile int Retired;

	void Pause(void);
	void Resume(void);
};


extern ListHead Audio_Static_Sound_List;
extern AudioMemoryPool * Audio_Static_Sound_Pool;
extern int Audio_Static_Sound_Count;
extern int Audio_Static_Sound_Maximum;

float __fastcall Volume_At(Coord const & coord, int * panning, VocEvent * voc);
AudioEvent * __fastcall Voc_Update_At(Coord const & coord, AudioController * controller);
int __fastcall Audio_Priority_From_Name(char const * name, int * priority);
int __fastcall Audio_Control_Apply_Keyword(int * control, char const * name);
int __fastcall Audio_Event_Apply_Keyword(int * type, char const * name);
void Audio_Stop_Events(void);
void __fastcall Audio_Stop_Events(void);

bool SoundsEnabled = true;
int DefaultSoundPriority = AUDIO_PRIORITY_NORMAL;
float DefaultSoundVolume = 80.0f;
float DefaultSoundMinVolume = 20.0f;
int DefaultSoundType = AUDIO_EVENT_TYPE_SCREEN;
int DefaultSoundRange = 10;
int DefaultSoundLimit = 5;
ListHead Audio_Static_Sound_List;
AudioMemoryPool * Audio_Static_Sound_Pool;
int Audio_Static_Sound_Count = 0;
int Audio_Static_Sound_Maximum = 0;
int DefaultSoundControl = 0;

DynamicVectorClass<VocClass *> VocArray;

#include "_map.h"
#include "cell.h"
#include "map.h"

void __fastcall AudioEventKill(AudioEvent * event);

// SYNTHETIC: GAMEMD 0x007500F0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00750110 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00750140 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x00750160 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x00750180 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x007501A0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x007501C0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x007501E0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00750220 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00750250 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x00750280 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x007502B0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x007502C0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x007502E0 SYMBOL
// _$E41
// SYNTHETIC: GAMEMD 0x00750300 SYMBOL
// _$E63
// SYNTHETIC: GAMEMD 0x00750340 SYMBOL
// _$E61

// FUNCTION: GAMEMD 0x00750380
VocClass::VocClass(char const * name)
{
	Voc = NULL;
	VocArray.Add(this);
	Voc = Audio_Event_Type_Find(name);
}

// FUNCTION: GAMEMD 0x007503F0
VocClass::~VocClass(void)
{
	VocArray.Delete(this);
}

// FUNCTION: GAMEMD 0x00750440
bool VocClass::Read_INI(INIClass & ini)
{
	char buffer[2048];

	ini.Reset();
	if (Voc == NULL || !ini.Is_Present(Voc->Audio_Event_Type_Name())) {
		return false;
	}

	ini.Get_String(Name(), "Sounds", "", buffer, sizeof(buffer));
	char * token = strtok(buffer, " \t\n");
	while (token != NULL) {
		Voc->Audio_Event_Type_Add_Sample(token);
		token = strtok(NULL, " \t\n");
	}

	float volume = ini.Get_Float(Name(), "Volume", DefaultSoundVolume);
	volume /= 100.0f;
	if (volume > 1.0) {
		volume = 1.0f;
	} else if (volume <= 0.0f) {
		volume = 0.0f;
	}
	Voc->Audio_Event_Type_Set_Volume((int)(volume * AUDIO_VOLUME_MAX));

	Voc->Audio_Event_Type_Set_Percent(ini.Get_Int(Name(), "VShift", 0));

	float minVolume = ini.Get_Float(Name(), "MinVolume", DefaultSoundMinVolume);
	minVolume /= 100.0f;
	if (minVolume > 1.0) {
		minVolume = 1.0f;
	} else if (minVolume <= 0.0f) {
		minVolume = 0.0f;
	}
	Voc->Audio_Event_Type_Set_Min_Volume(minVolume);

	ini.Get_String(Name(), "Priority", "NORMAL", buffer, sizeof(buffer));
	int priority = DefaultSoundPriority;
	Audio_Priority_From_Name(buffer, &priority);
	Voc->Audio_Event_Type_Set_Priority(priority);

	Voc->Audio_Event_Type_Set_Intro(ini.Get_Int(Name(), "Attack", 0));
	Voc->Audio_Event_Type_Set_Outro(ini.Get_Int(Name(), "Decay", 0));

	ini.Get_String(Name(), "Control", "", buffer, sizeof(buffer));
	token = strtok(buffer, " \t\n");
	int control = DefaultSoundControl;
	if (token != NULL) {
		control = 0;
		while (token != NULL) {
			Audio_Control_Apply_Keyword(&control, token);
			token = strtok(NULL, " \t\n");
		}
	}
	Voc->Audio_Event_Type_Set_Flags(control);

	ini.Get_String(Name(), "Type", "", buffer, sizeof(buffer));
	token = strtok(buffer, " \t\n");
	int type = DefaultSoundType;
	if (token != NULL) {
		type = AUDIO_EVENT_TYPE_SCREEN;
		while (token != NULL) {
			Audio_Event_Apply_Keyword(&type, token);
			token = strtok(NULL, " \t\n");
		}
	}
	Voc->Audio_Event_Type_Set_Type(type);

	Voc->Audio_Event_Type_Set_Limit(ini.Get_Int(Name(), "Limit", DefaultSoundLimit));
	Voc->Audio_Event_Type_Set_Loop(ini.Get_Int(Name(), "Loop", 0));
	Voc->Audio_Event_Type_Set_Range(ini.Get_Int(Name(), "Range", DefaultSoundRange));

	ini.Get_String(Name(), "Delay", "", buffer, sizeof(buffer));
	token = strtok(buffer, " \t\n");
	int minDelay = 0;
	if (token != NULL) {
		minDelay = atoi(token);
		token = strtok(NULL, " \t\n");
	}
	int maxDelay = minDelay;
	if (token != NULL) {
		maxDelay = atoi(token);
	}
	Voc->Audio_Event_Type_Set_Delay(minDelay, maxDelay);

	ini.Get_String(Name(), "FShift", "", buffer, sizeof(buffer));
	token = strtok(buffer, " \t\n");
	int minShift = 0;
	if (token != NULL) {
		minShift = atoi(token);
		token = strtok(NULL, " \t\n");
	}
	int maxShift = minShift;
	if (token != NULL) {
		maxShift = atoi(token);
	}
	Voc->Audio_Event_Type_Set_FShift(minShift, maxShift);

	return true;
}

// FUNCTION: GAMEMD 0x00750920
void * VocClass::PlayGlobal(int voc, float volume, int panning, AudioController * controller)
{
	if (!SoundsEnabled) {
		return NULL;
	}

	VocEvent * type = NULL;
	if (voc >= 0 && voc < VocArray.Count()) {
		type = VocArray[voc]->Voc;
	}

	AudioEvent * event = NULL;
	if (controller != NULL) {
		event = controller->GetEvent();
		if (event != NULL && AudioController::GetEventClass(event) != type) {
			AudioEventKill(event);
			event = NULL;
		}
	}

	if (type != NULL) {
		unsigned level = (unsigned)(volume * AUDIO_VOLUME_MAX);
		if (level >= AUDIO_VOLUME_MAX) {
			level = AUDIO_VOLUME_MAX;
		}
		if (event == NULL) {
			event = AudioEventCreate(type);
		}
		if (event != NULL) {
			AudioController::AdjustAudioEventVolume(event, level);
			AudioController::AdjustAudioEventPanning(event, panning);
		}
	}

	if (controller != NULL) {
		controller->SetEvent(event, type);
	}
	return event;
}

// FUNCTION: GAMEMD 0x007509E0
void * VocClass::PlayAt(int voc, Coord const & coord, AudioController * controller)
{
	if (!SoundsEnabled) {
		return NULL;
	}

	AudioEvent * event = NULL;
	VocEvent * type = NULL;
	if (voc >= 0 && voc < VocArray.Count()) {
		type = VocArray[voc]->Voc;
	}

	if (controller != NULL) {
		event = controller->GetEvent();
		if (event != NULL && AudioController::GetEventClass(event) != type) {
			AudioEventKill(event);
			event = NULL;
		}
	}

	if (type != NULL) {
		int panning;
		float volume = Volume_At(coord, &panning, type);
		if (volume > 0.0f) {
			unsigned level = (unsigned)(volume * AUDIO_VOLUME_MAX);
			if (level >= AUDIO_VOLUME_MAX) {
				level = AUDIO_VOLUME_MAX;
			}
			if (event == NULL) {
				event = AudioEventCreate(type);
			}
			if (event != NULL) {
				AudioController::AdjustAudioEventVolume(event, level);
				AudioController::AdjustAudioEventPanning(event, panning);
			}
		} else if (event != NULL) {
			AudioEventKill(event);
			event = NULL;
		}
	}

	if (controller != NULL) {
		controller->SetEvent(event, type);
	}
	return event;
}

// FUNCTION: GAMEMD 0x00750AC0
float __fastcall Volume_At(Coord const & coord, int * panning, VocEvent * voc)
{
	*panning = 0;
	float volume = 0.0f;
	float halfWidth = TacticalRect.Width * 0.5f;
	float halfHeight = TacticalRect.Height * 0.5f;
	float width = halfWidth + halfWidth;
	float range = (float)(voc->Audio_Event_Type_Range() * ISO_TILE_PIXEL_W);
	int type = voc->Audio_Event_Type_Flags();

	if (type & AUDIO_EVENT_TYPE_SHROUD) {
		Cell cell = Cell(coord.X / CELL_LEPTON_W, coord.Y / CELL_LEPTON_H);
		if (cell == CELL_NONE) {
			return 0.0f;
		}
		CellClass & cellptr = Map[cell];
		if (!cellptr.IsMapped && !cellptr.IsVisible) {
			return 0.0f;
		}
	}

	Point2D point;
	TacticalMap->Coord_To_Pixel(coord, point);
	float offset = point.X - halfWidth;
	float x = abs((int)offset);
	float y = abs((int)(point.Y - halfHeight));
	if (!(type & AUDIO_EVENT_TYPE_LOCAL)) {
		x -= halfWidth;
		y -= halfHeight;
		if (x < 0.0f) {
			x = 0.0f;
		}
		if (y < 0.0f) {
			y = 0.0f;
		}
	}
	y = y + y;

	if (x < range && y < range && range > 0.0f) {
		volume = (range - (x > y ? x : y)) / range;
	}

	if (type & AUDIO_EVENT_TYPE_GLOBAL) {
		if (voc->Audio_Event_Type_Get_Rate() > volume) {
			volume = voc->Audio_Event_Type_Get_Rate();
		}
	}

	if (volume < 0.05) {
		return 0.0f;
	}

	if (offset < -width) {
		offset = -width;
	} else if (offset > width) {
		offset = width;
	}
	*panning = (int)(offset * AUDIO_PAN_CENTER / width + AUDIO_PAN_CENTER);
	return volume;
}

// FUNCTION: GAMEMD 0x00750D40
AudioEvent * __fastcall Voc_Update_At(Coord const & coord, AudioController * controller)
{
	AudioEvent * event = NULL;
	if (controller != NULL) {
		event = controller->GetEvent();
		VocEvent * type = controller->GetEventType();
		if (type != NULL) {
			int panning;
			float volume = Volume_At(coord, &panning, type);
			if (volume > 0.0f) {
				if (event == NULL && type->Audio_Event_Type_Loops_Forever() && SoundsEnabled) {
					event = AudioEventCreate(type);
					if (event != NULL) {
						event->Audio_Event_Set_Flag_8();
					}
				}
				if (event != NULL) {
					unsigned level = (unsigned)(volume * AUDIO_VOLUME_MAX);
					if (level >= AUDIO_VOLUME_MAX) {
						level = AUDIO_VOLUME_MAX;
					}
					AudioController::AdjustAudioEventVolume(event, level);
					AudioController::AdjustAudioEventPanning(event, panning);
				}
			} else if (event != NULL) {
				AudioEventKill(event);
				event = NULL;
			}
		}
		controller->SetEvent(event, type);
	}
	return event;
}

// FUNCTION: GAMEMD 0x00750E20
void * VocClass::PlayIndexAtPos(int voc, Coord const & coord, int flag)
{
	if (voc < 0) {
		return NULL;
	}

	SoundNode * node = (SoundNode *)MemoryPoolGetItem(Audio_Static_Sound_Pool);
	if (node == NULL) {
		return NULL;
	}

	node->Controller.Init();
	ListNodeInit(node);
	node->Retired = 0;
	node->Position = coord;
	node->Flag = flag;
	void * event = PlayAt(voc, node->Position, &node->Controller);
	ListNodeInsert(&Audio_Static_Sound_List, node);
	Audio_Static_Sound_Count++;
	if (Audio_Static_Sound_Count > Audio_Static_Sound_Maximum) {
		Audio_Static_Sound_Maximum = Audio_Static_Sound_Count;
	}
	return event;
}

// FUNCTION: GAMEMD 0x00750EC0
void Sound_Service(void)
{
	SoundNode * node = (SoundNode *)ListFirstItem(&Audio_Static_Sound_List);
	while (node != NULL) {
		SoundNode * next = (SoundNode *)ListNextItem(node);
		if (node->Retired == 0) {
			Voc_Update_At(node->Position, &node->Controller);
		}
		if (node->Controller.GetEvent() == NULL) {
			VocEvent * type = node->Controller.GetEventType();
			if (type == NULL || !type->Audio_Event_Type_Loops_Forever()) {
				ListNodeRemove(node);
				MemoryPoolReturnItem(Audio_Static_Sound_Pool, node);
				Audio_Static_Sound_Count--;
			}
		}
		node = next;
	}
}

// FUNCTION: GAMEMD 0x00750F40
void __fastcall Sound_Stop_At(Coord const * coord, int mask)
{
	SoundNode * node = (SoundNode *)ListFirstItem(&Audio_Static_Sound_List);
	while (node != NULL) {
		if ((node->Flag & mask) && node->Position == *coord) {
			node->Controller.End();
		}
		node = (SoundNode *)ListNextItem(node);
	}
}

// FUNCTION: GAMEMD 0x00750FA0
void Sound_Clear_Static(void)
{
	SoundNode * node = (SoundNode *)ListFirstItem(&Audio_Static_Sound_List);
	while (node != NULL) {
		SoundNode * next = (SoundNode *)ListNextItem(node);
		node->Controller.Stop();
		ListNodeRemove(node);
		MemoryPoolReturnItem(Audio_Static_Sound_Pool, node);
		Audio_Static_Sound_Count--;
		node = next;
	}
}

// FUNCTION: GAMEMD 0x00750FF0
void SoundNode::Pause(void)
{
	Retired++;
	AudioEvent * event = Controller.GetEvent();
	if (event == NULL) {
		return;
	}
	event->Audio_Event_Pause();
}

// FUNCTION: GAMEMD 0x00751010
void SoundNode::Resume(void)
{
	if (Retired != 0) {
		if (--Retired < 0) {
			Retired = 0;
		}
		AudioEvent * event = Controller.GetEvent();
		if (event != NULL) {
			event->Audio_Event_Resume();
		}
	}
}

// FUNCTION: GAMEMD 0x00751040
void Sound_Pause_All(void)
{
	SoundNode * node = (SoundNode *)ListFirstItem(&Audio_Static_Sound_List);
	while (node != NULL) {
		node->Retired++;
		AudioEvent * event = node->Controller.GetEvent();
		if (event != NULL) {
			event->Audio_Event_Pause();
		}
		node = (SoundNode *)ListNextItem(node);
	}
}

// FUNCTION: GAMEMD 0x00751080
void Sound_Resume_All(void)
{
	SoundNode * node = (SoundNode *)ListFirstItem(&Audio_Static_Sound_List);
	while (node != NULL) {
		node->Resume();
		node = (SoundNode *)ListNextItem(node);
	}
}

// FUNCTION: GAMEMD 0x007510D0
void Init_Vocs(INIClass & ini)
{
	char buffer[2048];
	char name[32];

	ListInit(&Audio_Static_Sound_List);
	Audio_Static_Sound_Pool = MemoryPoolCreate(200, 60);
	Audio_Static_Sound_Count = 0;
	Audio_Static_Sound_Maximum = 0;

	if (ini.Is_Present("Defaults")) {
		DefaultSoundVolume = (float)ini.Get_Float("Defaults", "Volume", DefaultSoundVolume);
		DefaultSoundMinVolume = (float)ini.Get_Float("Defaults", "MinVolume", DefaultSoundMinVolume);

		ini.Get_String("Defaults", "Priority", "NORMAL", buffer, sizeof(buffer));
		Audio_Priority_From_Name(buffer, &DefaultSoundPriority);

		ini.Get_String("Defaults", "Control", "", buffer, sizeof(buffer));
		char * token = strtok(buffer, " \t\n");
		if (token != NULL) {
			DefaultSoundControl = 0;
			while (token != NULL) {
				Audio_Control_Apply_Keyword(&DefaultSoundControl, token);
				token = strtok(NULL, " \t\n");
			}
		}

		ini.Get_String("Defaults", "Type", "", buffer, sizeof(buffer));
		token = strtok(buffer, " \t\n");
		if (token != NULL) {
			DefaultSoundType = AUDIO_EVENT_TYPE_SCREEN;
			while (token != NULL) {
				Audio_Event_Apply_Keyword(&DefaultSoundType, token);
				token = strtok(NULL, " \t\n");
			}
		}

		DefaultSoundLimit = ini.Get_Int("Defaults", "Limit", DefaultSoundLimit);
		DefaultSoundRange = ini.Get_Int("Defaults", "Range", DefaultSoundRange);
	}

	if (ini.Is_Present("SoundList")) {
		int count = ini.Entry_Count("SoundList");
		for (int i = 0; i < count; i++) {
			if (ini.Get_String("SoundList", ini.Get_Entry("SoundList", i), "", name, sizeof(name))) {
				int index = VocClass::From_Name(name);
				VocClass * entry;
				if (index == VOC_NONE) {
					entry = new VocClass(name);
				} else {
					entry = VocArray[index];
				}
				entry->Read_INI(ini);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x007513F0
void Free_Vocs(void)
{
	while (VocArray.Count() > 0) {
		VocClass * entry = VocArray[0];
		if (entry != NULL) {
			delete entry;
		}
	}

	if (Audio_Static_Sound_Pool != NULL) {
		Sound_Clear_Static();
		MemoryPoolDestroy(Audio_Static_Sound_Pool);
		Audio_Static_Sound_Pool = NULL;
	}
}

// FUNCTION: GAMEMD 0x007514D0
// VocClass::From_Name
int __fastcall VocClass::From_Name(char const * name)
{
	if (name != NULL) {
		for (int i = 0; i < VocArray.Count(); i++) {
			if (stricmp(name, VocArray[i]->Name()) == 0) {
				return i;
			}
		}
	}
	return VOC_NONE;
}

// FUNCTION: GAMEMD 0x00751520
VocClass * __fastcall VocClass_From_Name(char const * name)
{
	if (name != NULL && stricmp(name, "<none>") != 0) {
		for (int i = VOC_FIRST; i < VocArray.Count(); i++) {
			if (stricmp(name, VocArray[i]->Name()) == 0) {
				return VocArray[i];
			}
		}
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x00751590
char const * __fastcall Voc_Name(int index)
{
	if (index < 0 || index >= VocArray.Count()) {
		return "<none>";
	}
	VocEvent * voc = VocArray[index]->Voc;
	if (voc != NULL) {
		return voc->Audio_Event_Type_Name();
	}
	return "Invalid Voc";
}

// FUNCTION: GAMEMD 0x007515C0
int __fastcall Voc_Index_Of(VocClass * entry)
{
	for (int i = 0; i < VocArray.Count(); i++) {
		if (VocArray[i] == entry) {
			return i;
		}
	}
	return VOC_NONE;
}

// FUNCTION: GAMEMD 0x007515F0
bool __fastcall Voc_Has_Event(VocClass * entry)
{
	return entry->Voc != NULL;
}

// FUNCTION: GAMEMD 0x00751600
char const * VocClass::Name(void)
{
	return Voc != NULL ? Voc->Audio_Event_Type_Name() : "Invalid Voc";
}

// FUNCTION: GAMEMD 0x00751620
HRESULT __fastcall Voc_Static_Save(IStream * stream)
{
	int count = ListCountItems(&Audio_Static_Sound_List);
	HRESULT result = stream->Write(&count, sizeof(count), NULL);
	if (SUCCEEDED(result)) {
		SoundNode * node = (SoundNode *)ListFirstItem(&Audio_Static_Sound_List);
		while (node) {
			struct VocStaticRecord {
				int Index;
				Coord Position;
			} entry;
			int index = VOC_NONE;
			entry.Index = index;
			if (node->Controller.EventType) {
				char const * name = node->Controller.EventType->Audio_Event_Type_Name();
				if (name) index = VocClass::From_Name(name);
				entry.Index = index;
			}
			entry.Position.X = node->Position.X;
			entry.Position.Y = node->Position.Y;
			entry.Position.Z = node->Position.Z;
			result = stream->Write(&entry, sizeof(entry), NULL);
			if (FAILED(result)) return result;
			node = (SoundNode *)ListNextItem(node);
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x00751710
HRESULT __fastcall Static_Sounds_Load(IStream * stream)
{
	Sound_Clear_Static();
	Audio_Stop_Events();
	int count;
	HRESULT result = stream->Read(&count, sizeof(count), NULL);
	if (SUCCEEDED(result)) {
		for (int i = 0; i < count; i++) {
			struct VocStaticRecord {
				int Index;
				CoordStruct Position;
			} entry;
			result = stream->Read(&entry, sizeof(entry), NULL);
			if (FAILED(result)) break;
			if (entry.Index != VOC_NONE && entry.Index < VocArray.Count() && entry.Index >= 0) {
				VocClass * restored = VocArray[entry.Index];
				if (restored->Voc != NULL && restored->Voc->Audio_Event_Type_Loops_Forever()) {
					VocClass::PlayIndexAtPos(entry.Index, Coord(entry.Position), 0);
				}
			}
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x007518A0
void __fastcall Controller_Set_Voc(AudioController * controller, int voc)
{
	if (voc >= 0 && voc < VocArray.Count()) {
		controller->SetEvent(NULL, VocArray[voc]->Voc);
	}
}

// FUNCTION: GAMEMD 0x007518C0
void __fastcall Set_Sounds_Enabled(bool enabled)
{
	SoundsEnabled = enabled;
}

// TEMPLATE: GAMEMD 0x007518D0
// ?Clear@?$DynamicVectorClass@PAVVocClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x00751900
// ?ID@?$DynamicVectorClass@PAVVocClass@@@@UAEHPBQAVVocClass@@@Z
// TEMPLATE: GAMEMD 0x00751920
// ?GetItem@?$VectorClass@PAVVocClass@@@@UBEPAVVocClass@@H@Z

// TEMPLATE: GAMEMD 0x00751930
// ??8?$VectorClass@PAVVocClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x00751970
// ?Resize@?$VectorClass@PAVVocClass@@@@UAE_NHPBQAVVocClass@@@Z

// TEMPLATE: GAMEMD 0x00751A20
// ?Clear@?$VectorClass@PAVVocClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x00751A50
// ?ID@?$VectorClass@PAVVocClass@@@@UAEHABQAVVocClass@@@Z
// TEMPLATE: GAMEMD 0x00751A90
// ?ID@?$VectorClass@PAVVocClass@@@@UAEHPBQAVVocClass@@@Z
// TEMPLATE: GAMEMD 0x00751AB0
// ?Resize@?$DynamicVectorClass@PAVVocClass@@@@UAE_NHPBQAVVocClass@@@Z
// TEMPLATE: GAMEMD 0x00751B60
// ?ID@?$DynamicVectorClass@PAVVocClass@@@@UAEHABQAVVocClass@@@Z
// SYNTHETIC: GAMEMD 0x00751B90
// ??_G?$VectorClass@PAVVocClass@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00751BE0
// ??_G?$DynamicVectorClass@PAVVocClass@@@@UAEPAXI@Z
