// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "audlist.h"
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

VocClass * __fastcall Audio_Event_Type_Find(char const * name);
struct SoundNode : ListNode
{
	AudioController Controller;
	Coord Position;
	int Flag;
	volatile int Retired;

	void Pause(void);
	void Resume(void);
};

struct SoundPool
{
	void FUN_00407510(void);
	SoundNode * FUN_00407520(void);
	void __fastcall FUN_00407530(SoundNode * node);
};

extern ListHead DAT_00B1D320;
extern SoundPool * DAT_00B1D3A4;
extern int Audio_Static_Sound_Count;
extern int Audio_Static_Sound_Maximum;

float __fastcall Volume_At(Coord const & coord, int * panning, VocClass * voc);
AudioEvent * __fastcall FUN_00750D40(Coord const & coord, AudioController * controller);
SoundPool * __fastcall FUN_004074D0(int a, int b);
int __fastcall Audio_Priority_From_Name(char const * name, int * priority);
int __fastcall Audio_Control_Apply_Keyword(int * control, char const * name);
int __fastcall Audio_Event_Apply_Keyword(int * type, char const * name);
void Audio_Stop_Events(void);
void __fastcall Audio_Stop_Events(void);

bool DAT_008464AC = true;
int DAT_008464B0 = 2;
float DAT_008464B4 = 80.0f;
float DAT_008464B8 = 20.0f;
int DAT_008464BC = 0x20;
int DAT_008464C0 = 10;
int DAT_008464C4 = 5;
int DAT_00B1D3B0;
ListHead DAT_00B1D320;
SoundPool * DAT_00B1D3A4;
int Audio_Static_Sound_Count;
int Audio_Static_Sound_Maximum;
extern const float DAT_007EAAE0;

DynamicVectorClass<VocEntry *> VocArray;

DynamicVectorClass<VocClass *> Vocs;

#include "_map.h"
#include "cell.h"
#include "map.h"

// SYNTHETIC: GAMEMD 0x007500F0 SYMBOL
// _$E55
// SYNTHETIC: GAMEMD 0x00750110 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00750140 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00750160 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x00750180 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x007501A0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x007501C0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x007501E0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00750220 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00750250 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00750280 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x007502B0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x007502C0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x007502E0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x00750300 SYMBOL
// _$E69
// SYNTHETIC: GAMEMD 0x00750340 SYMBOL
// _$E67

// FUNCTION: GAMEMD 0x00750380
VocEntry::VocEntry(char const * name)
{
	Voc = NULL;
	VocArray.Add(this);
	Voc = Audio_Event_Type_Find(name);
}

// FUNCTION: GAMEMD 0x007503F0
VocEntry::~VocEntry(void)
{
	VocArray.Delete(this);
}

// FUNCTION: GAMEMD 0x00750440
bool VocEntry::Read_INI(INIClass & ini)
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

	float volume = ini.Get_Float(Name(), "Volume", DAT_008464B4) * DAT_007EAAE0;
	if (volume > 1.0) {
		volume = 1.0f;
	} else if (volume <= 0.0f) {
		volume = 0.0f;
	}
	Voc->Audio_Event_Type_Set_Volume((int)(volume * 16384.0f));

	Voc->Audio_Event_Type_Set_Percent(ini.Get_Int(Name(), "VShift", 0));

	float minVolume = ini.Get_Float(Name(), "MinVolume", DAT_008464B8) * DAT_007EAAE0;
	if (minVolume > 1.0) {
		minVolume = 1.0f;
	} else if (minVolume <= 0.0f) {
		minVolume = 0.0f;
	}
	Voc->Audio_Event_Type_Set_Min_Volume(minVolume);

	ini.Get_String(Name(), "Priority", "NORMAL", buffer, sizeof(buffer));
	int priority = DAT_008464B0;
	Audio_Priority_From_Name(buffer, &priority);
	Voc->Audio_Event_Type_Set_Priority(priority);

	Voc->Audio_Event_Type_Set_Intro(ini.Get_Int(Name(), "Attack", 0));
	Voc->Audio_Event_Type_Set_Outro(ini.Get_Int(Name(), "Decay", 0));

	ini.Get_String(Name(), "Control", "", buffer, sizeof(buffer));
	token = strtok(buffer, " \t\n");
	int control = DAT_00B1D3B0;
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
	int type = DAT_008464BC;
	if (token != NULL) {
		type = 0x20;
		while (token != NULL) {
			Audio_Event_Apply_Keyword(&type, token);
			token = strtok(NULL, " \t\n");
		}
	}
	Voc->Audio_Event_Type_Set_Type(type);

	Voc->Audio_Event_Type_Set_Limit(ini.Get_Int(Name(), "Limit", DAT_008464C4));
	Voc->Audio_Event_Type_Set_Loop(ini.Get_Int(Name(), "Loop", 0));
	Voc->Audio_Event_Type_Set_Range(ini.Get_Int(Name(), "Range", DAT_008464C0));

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
	if (!DAT_008464AC) {
		return NULL;
	}

	VocClass * type = NULL;
	if (voc >= 0 && voc < VocArray.Count()) {
		type = VocArray[voc]->Voc;
	}

	AudioEvent * event = NULL;
	if (controller != NULL) {
		event = controller->GetEvent();
		if (event != NULL && AudioController::FUN_00406310(event) != type) {
			event->FUN_004052F0();
			event = NULL;
		}
	}

	if (type != NULL) {
		unsigned level = (unsigned)(volume * 16384.0f);
		if (level >= 0x4000) {
			level = 0x4000;
		}
		if (event == NULL) {
			event = type->FUN_00405190();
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
	if (!DAT_008464AC) {
		return NULL;
	}

	AudioEvent * event = NULL;
	VocClass * type = NULL;
	if (voc >= 0 && voc < VocArray.Count()) {
		type = VocArray[voc]->Voc;
	}

	if (controller != NULL) {
		event = controller->GetEvent();
		if (event != NULL && AudioController::FUN_00406310(event) != type) {
			event->FUN_004052F0();
			event = NULL;
		}
	}

	if (type != NULL) {
		int panning;
		float volume = Volume_At(coord, &panning, type);
		if (volume > 0.0f) {
			unsigned level = (unsigned)(volume * 16384.0f);
			if (level >= 0x4000) {
				level = 0x4000;
			}
			if (event == NULL) {
				event = type->FUN_00405190();
			}
			if (event != NULL) {
				AudioController::AdjustAudioEventVolume(event, level);
				AudioController::AdjustAudioEventPanning(event, panning);
			}
		} else if (event != NULL) {
			event->FUN_004052F0();
			event = NULL;
		}
	}

	if (controller != NULL) {
		controller->SetEvent(event, type);
	}
	return event;
}

// FUNCTION: GAMEMD 0x00750AC0
float __fastcall Volume_At(Coord const & coord, int * panning, VocClass * voc)
{
	*panning = 0;
	float volume = 0.0f;
	float halfWidth = TacticalRect.Width * 0.5f;
	float halfHeight = TacticalRect.Height * 0.5f;
	float width = halfWidth + halfWidth;
	float range = (float)(voc->Audio_Event_Type_Range() * 60);
	int type = voc->Audio_Event_Type_Flags();

	if (type & 0x800) {
		Cell cell = Cell(coord.X / 256, coord.Y / 256);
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
	if (!(type & 0x40)) {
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

	if (type & 0x10) {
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
	*panning = (int)(offset * 8192.0f / width + 8192.0f);
	return volume;
}

// FUNCTION: GAMEMD 0x00750D40
AudioEvent * __fastcall FUN_00750D40(Coord const & coord, AudioController * controller)
{
	AudioEvent * event = NULL;
	if (controller != NULL) {
		event = controller->GetEvent();
		VocClass * type = controller->GetEventType();
		if (type != NULL) {
			int panning;
			float volume = Volume_At(coord, &panning, type);
			if (volume > 0.0f) {
				if (event == NULL && type->Audio_Event_Type_Loops_Forever() && DAT_008464AC) {
					event = type->FUN_00405190();
					if (event != NULL) {
						event->Audio_Event_Set_Flag_8();
					}
				}
				if (event != NULL) {
					unsigned level = (unsigned)(volume * 16384.0f);
					if (level >= 0x4000) {
						level = 0x4000;
					}
					AudioController::AdjustAudioEventVolume(event, level);
					AudioController::AdjustAudioEventPanning(event, panning);
				}
			} else if (event != NULL) {
				event->FUN_004052F0();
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

	SoundNode * node = DAT_00B1D3A4->FUN_00407520();
	if (node == NULL) {
		return NULL;
	}

	node->Controller.Init();
	ListNodeInit(node);
	node->Retired = 0;
	node->Position = coord;
	node->Flag = flag;
	void * event = PlayAt(voc, node->Position, &node->Controller);
	ListNodeInsert(&DAT_00B1D320, node);
	Audio_Static_Sound_Count++;
	if (Audio_Static_Sound_Count > Audio_Static_Sound_Maximum) {
		Audio_Static_Sound_Maximum = Audio_Static_Sound_Count;
	}
	return event;
}

// FUNCTION: GAMEMD 0x00750EC0
void Sound_Service(void)
{
	SoundNode * node = (SoundNode *)ListFirstItem(&DAT_00B1D320);
	while (node != NULL) {
		SoundNode * next = (SoundNode *)ListNextItem(node);
		if (node->Retired == 0) {
			FUN_00750D40(node->Position, &node->Controller);
		}
		if (node->Controller.GetEvent() == NULL) {
			VocClass * type = node->Controller.GetEventType();
			if (type == NULL || !type->Audio_Event_Type_Loops_Forever()) {
				ListNodeRemove(node);
				DAT_00B1D3A4->FUN_00407530(node);
				Audio_Static_Sound_Count--;
			}
		}
		node = next;
	}
}

// FUNCTION: GAMEMD 0x00750F40
void __fastcall FUN_00750F40(Coord const * coord, int mask)
{
	SoundNode * node = (SoundNode *)ListFirstItem(&DAT_00B1D320);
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
	SoundNode * node = (SoundNode *)ListFirstItem(&DAT_00B1D320);
	while (node != NULL) {
		SoundNode * next = (SoundNode *)ListNextItem(node);
		node->Controller.Stop();
		ListNodeRemove(node);
		DAT_00B1D3A4->FUN_00407530(node);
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
	SoundNode * node = (SoundNode *)ListFirstItem(&DAT_00B1D320);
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
	SoundNode * node = (SoundNode *)ListFirstItem(&DAT_00B1D320);
	while (node != NULL) {
		node->Resume();
		node = (SoundNode *)ListNextItem(node);
	}
}

// FUNCTION: GAMEMD 0x007510D0
void FUN_007510D0(INIClass & ini)
{
	char buffer[2048];
	char name[32];

	ListInit(&DAT_00B1D320);
	DAT_00B1D3A4 = FUN_004074D0(200, 60);
	Audio_Static_Sound_Count = 0;
	Audio_Static_Sound_Maximum = 0;

	if (ini.Is_Present("Defaults")) {
		DAT_008464B4 = (float)ini.Get_Float("Defaults", "Volume", DAT_008464B4);
		DAT_008464B8 = (float)ini.Get_Float("Defaults", "MinVolume", DAT_008464B8);

		ini.Get_String("Defaults", "Priority", "NORMAL", buffer, sizeof(buffer));
		Audio_Priority_From_Name(buffer, &DAT_008464B0);

		ini.Get_String("Defaults", "Control", "", buffer, sizeof(buffer));
		char * token = strtok(buffer, " \t\n");
		if (token != NULL) {
			DAT_00B1D3B0 = 0;
			while (token != NULL) {
				Audio_Control_Apply_Keyword(&DAT_00B1D3B0, token);
				token = strtok(NULL, " \t\n");
			}
		}

		ini.Get_String("Defaults", "Type", "", buffer, sizeof(buffer));
		token = strtok(buffer, " \t\n");
		if (token != NULL) {
			DAT_008464BC = 0x20;
			while (token != NULL) {
				Audio_Event_Apply_Keyword(&DAT_008464BC, token);
				token = strtok(NULL, " \t\n");
			}
		}

		DAT_008464C4 = ini.Get_Int("Defaults", "Limit", DAT_008464C4);
		DAT_008464C0 = ini.Get_Int("Defaults", "Range", DAT_008464C0);
	}

	if (ini.Is_Present("SoundList")) {
		int count = ini.Entry_Count("SoundList");
		for (int i = 0; i < count; i++) {
			if (ini.Get_String("SoundList", ini.Get_Entry("SoundList", i), "", name, sizeof(name))) {
				int index = VocClass::FindIndex(name);
				VocEntry * entry;
				if (index == -1) {
					entry = new VocEntry(name);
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
		VocEntry * entry = VocArray[0];
		if (entry != NULL) {
			delete entry;
		}
	}

	if (DAT_00B1D3A4 != NULL) {
		Sound_Clear_Static();
		DAT_00B1D3A4->FUN_00407510();
		DAT_00B1D3A4 = NULL;
	}
}

// FUNCTION: GAMEMD 0x007514D0
// VocClass::FindIndex
int __fastcall VocClass::FindIndex(char const * name)
{
	if (name != NULL) {
		for (int i = 0; i < VocArray.Count(); i++) {
			if (stricmp(name, VocArray[i]->Name()) == 0) {
				return i;
			}
		}
	}
	return -1;
}

// FUNCTION: GAMEMD 0x00751520
VocEntry * __fastcall VocClass_From_Name(char const * name)
{
	if (name != NULL && stricmp(name, "<none>") != 0) {
		for (int i = 0; i < VocArray.Count(); i++) {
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
	VocClass * voc = VocArray[index]->Voc;
	if (voc != NULL) {
		return voc->Audio_Event_Type_Name();
	}
	return "Invalid Voc";
}

// FUNCTION: GAMEMD 0x007515C0
int __fastcall FUN_007515C0(VocEntry * entry)
{
	for (int i = 0; i < VocArray.Count(); i++) {
		if (VocArray[i] == entry) {
			return i;
		}
	}
	return -1;
}

// FUNCTION: GAMEMD 0x007515F0
bool __fastcall FUN_007515F0(VocEntry * entry)
{
	return entry->Voc != NULL;
}

// FUNCTION: GAMEMD 0x00751600
char const * VocEntry::Name(void)
{
	return Voc != NULL ? Voc->Audio_Event_Type_Name() : "Invalid Voc";
}

// FUNCTION: GAMEMD 0x00751620
HRESULT __fastcall Voc_Static_Save(IStream * stream)
{
	int count = ListCountItems(&DAT_00B1D320);
	HRESULT result = stream->Write(&count, sizeof(count), NULL);
	if (SUCCEEDED(result)) {
		SoundNode * node = (SoundNode *)ListFirstItem(&DAT_00B1D320);
		while (node) {
			struct VocStaticRecord {
				int Index;
				Coord Position;
			} entry;
			int index = -1;
			entry.Index = index;
			if (node->Controller.EventType) {
				char const * name = node->Controller.EventType->Audio_Event_Type_Name();
				if (name) index = VocClass::FindIndex(name);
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
			if (entry.Index != -1 && entry.Index < VocArray.Count() && entry.Index >= 0) {
				VocEntry * restored = VocArray[entry.Index];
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
void __fastcall FUN_007518C0(bool enabled)
{
	DAT_008464AC = enabled;
}

// TEMPLATE: GAMEMD 0x007518D0
// ?Clear@?$DynamicVectorClass@PAVVocClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x00751900
// ?ID@?$DynamicVectorClass@PAVVocClass@@@@UAEHPBQAVVocClass@@@Z
// TEMPLATE: GAMEMD 0x00751920
// ?GetItem@?$VectorClass@PAVVocClass@@@@UBEPAVVocClass@@H@Z
template class DynamicVectorClass<VocEntry *>;

// TEMPLATE: GAMEMD 0x00751930
// ??8?$VectorClass@PAVVocClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x00751970
// ?Resize@?$VectorClass@PAVVocClass@@@@UAE_NHPBQAVVocClass@@@Z
template class VectorClass<VocEntry *>;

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
template class VectorClass<VocClass *>;
template class DynamicVectorClass<VocClass *>;
