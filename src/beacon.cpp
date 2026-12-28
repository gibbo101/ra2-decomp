// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "ftimer.h"
#include "rect.h"
#include "globals.h"
#include "geometry.h"
#include "ra2enums.h"

// SYNTHETIC: GAMEMD 0x0042FF80 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x0042FFA0 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x0042FFD0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x0042FFF0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x00430010 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x00430030 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x00430050 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00430070 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x004300B0 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x004300E0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x00430110 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x00430140 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x00430150 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x00430170 SYMBOL
// _$E41
#include "_convert.h"
#include "mouse.h"
#include <windows.h>
#include <mmsystem.h>
#include <wchar.h>
#include "beacon.h"
#include "bitfont.h"
#include "convert.h"
#include "draw.h"
#include "dsurface.h"
#include "house.h"
#include "scheme.h"
#include "session.h"
#include "shapeset.h"
#include "surface.h"
#include "tactical.h"
#include "audattr.h"

extern template Rect const Intersect<int>(Rect const &, Rect const &, int *, int *);
extern Tactical * TacticalMap;
extern MouseClass Map;
ShapeSet * BeaconArt;
ShapeSet * RadarBeaconArt;

// SYNTHETIC: GAMEMD 0x00430190 SYMBOL
// _$E133
// SYNTHETIC: GAMEMD 0x004301C0 SYMBOL
// _$E131
BeaconManagerClass BeaconManager;

// FUNCTION: GAMEMD 0x00430210
BeaconClass::BeaconClass(void)
{
	BeaconCoord = COORD_NONE;
	IsActive = false;
	IsFlashing = false;
	memset(Text, 0, sizeof(Text));
}

// FUNCTION: GAMEMD 0x00430250
void BeaconClass::Draw(Surface * surface, Rect bounds)
{
	ColorScheme * scheme = ColorSchemes[Houses[HouseID]->Scheme];
	Point2D pt;
	if (!TacticalMap->Coord_To_Pixel(BeaconCoord, pt)) {
		return;
	}

	int half = BeaconManager.BeaconFrameCount / 2;
	Draw_Shape(*surface, *(ConvertClass *)scheme->Converter, BeaconArt, ::Frame % half + (IsFlashing ? half : 0), pt, bounds, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), NULL, 0, ZGRAD_GROUND, NORMAL_LIGHT, 0, NULL, 0, Point2D(0, 0));

	if (wcslen(Text) == 0) {
		return;
	}
	wchar_t text[128];
	memcpy(text, Text, sizeof(text));

	if (IsFlashing) {
		if (Session.Messages.Is_Edit() && timeGetTime() % 500 < 250) {
			wchar_t * cursor = wcsrchr(text, L'_');
			if (cursor && wcslen(cursor) == 1) {
				*cursor = L' ';
			}
		}
	}
	if (!IsFlashing || !Session.Messages.Is_Edit()) {
		wchar_t * cursor = wcsrchr(text, L'_');
		if (!cursor || wcslen(cursor) != 1) {
			cursor = wcsrchr(text, L' ');
			if (cursor && wcslen(cursor) == 1) {
				*cursor = 0;
			}
		} else {
			*cursor = 0;
		}
	}

	BitFont * font = BitFont::Instance;
	int width = 0;
	int height = 0;
	font->GetTextDimension(text, &width, &height, 200);
	Rect box(pt.X - width / 2 - 4, pt.Y + 32, width + 8, height + 8);
	RGBClass rgb = scheme->HSV;
	Rect clip = Intersect<int>(box, bounds, (int *) NULL, (int *) NULL);
	int color = DSurface::Build_Hicolor_Pixel(rgb);
	surface->Fill_Rect(clip, 0);
	surface->Draw_Rect(clip, color);
	font->SetClipMode(true);
	LTRBStruct ltrb = { bounds.X, bounds.Y, bounds.X + bounds.Width - 1, bounds.Y + bounds.Height - 1 };
	font->SetBounds(&ltrb);
	font->SetColor(color);
	BitText::Instance->DrawText(font, surface, text, box.X + 4, box.Y + 4, 200, box.Height, DT_LEFT, 0, 0);
}

// FUNCTION: GAMEMD 0x00430580
void __stdcall FUN_00430580(int, int, int, int, int, int, int)
{
}

// FUNCTION: GAMEMD 0x00430590
void BeaconClass::SetCoordAndHouse(Coord coord, int house)
{
	if (!(coord == COORD_NONE)) {
		BeaconCoord = coord;
	}
	if (house < MAX_PLAYERS) {
		HouseID = house;
		IsActive = true;
	}
}

// FUNCTION: GAMEMD 0x004305E0
void BeaconClass::SetFlashing(bool flashing)
{
	IsFlashing = flashing;
}

// FUNCTION: GAMEMD 0x00430600
void FUN_00430600(void)
{
}

// FUNCTION: GAMEMD 0x00430610
void BeaconClass::ClearActive(void)
{
	IsActive = false;
}

// FUNCTION: GAMEMD 0x00430620
void BeaconClass::SetText(wchar_t const * text)
{
	memset(Text, 0, sizeof(Text));
	if (text) {
		wcsncpy(Text, text, ARRAY_SIZE(Text) - 1);
	}
}

// FUNCTION: GAMEMD 0x00430650
void BeaconClass::DrawRadar(Surface * surface, Rect bounds, bool toclear)
{
	int frame = ::Frame % BeaconManager.RadarBeaconAnimPeriod;
	if (frame >= BeaconManager.RadarBeaconFrameCount + 1 && !toclear) {
		return;
	}

	Point2D pt = Map.Coord_To_Radar_Pixel(BeaconCoord, true);
	if (frame < BeaconManager.RadarBeaconFrameCount && !toclear) {
		Draw_Shape(*surface, *(ConvertClass *)ColorSchemes[Houses[HouseID]->Scheme]->Converter, RadarBeaconArt, frame, pt, bounds, ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), NULL, 0, ZGRAD_GROUND, NORMAL_LIGHT, 0, NULL, 0, Point2D(0, 0));
	}

	int w = BeaconManager.RadarBeaconSize.X;
	int h = BeaconManager.RadarBeaconSize.Y;
	Rect box(pt.X - w / 2, pt.Y - h / 2, w, h);
	Map.LastDrawRect = Intersect<int>(Union(Map.LastDrawRect, box.Bias_To(Map.RadarRect)), Map.RadarRect, NULL, NULL);

	for (int y = box.Y; y < box.Y + h; y++) {
		for (int x = box.X; x < box.X + w; x++) {
			Map.Radar_Pixel(Point2D(x, y));
		}
	}
}

// FUNCTION: GAMEMD 0x004308B0
bool BeaconClass::VisibleToPlayer(void) const
{
	if (IsActive && PlayerPtr->Is_Ally((HousesType)HouseID) && Houses[HouseID]->Is_Ally(PlayerPtr) && !Houses[HouseID]->IsDefeated) {
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00430910
BeaconManagerClass::BeaconManagerClass(void)
{
	memset(Beacons, 0, sizeof(Beacons));
	AllocatedCount = 0;
	RadarBeaconAnimPeriod = 0;
}

// FUNCTION: GAMEMD 0x00430930
BeaconManagerClass::~BeaconManagerClass(void)
{
	Reset();
}

#define BEACONS_PER_HOUSE	3

// FUNCTION: GAMEMD 0x00430980
void BeaconManagerClass::Reset(void)
{
	if (AllocatedCount) {
		for (int i = 0; i < ARRAY_SIZE(Beacons); i++) {
			for (int j = 0; j < BEACONS_PER_HOUSE; j++) {
				if (Beacons[i][j]) {
					delete Beacons[i][j];
					Beacons[i][j] = NULL;
				}
			}
		}
		AllocatedCount = 0;
	}
}

#include "rawfile.h"
#include "filesystem.h"
void * Load_Alloc_Data(FileClass & file);
#include "dbgprint.h"
void __fastcall Unselect_All(void);

// FUNCTION: GAMEMD 0x004309D0
void BeaconManagerClass::LoadArt(void)
{
	RawFileClass file("PBEACON.SHP");
	BeaconArt = (ShapeSet *)Load_Alloc_Data(file);
	if (!BeaconArt) {
		BeaconArt = (ShapeSet *)FileSystem::LoadFile("PBEACON.SHP", false);
	}
	if (BeaconArt) {
		BeaconSize.X = BeaconArt->Get_Width();
		BeaconSize.Y = BeaconArt->Get_Height();
		BeaconFrameCount = BeaconArt->Get_Count();
	} else {
		DebugString("Failed to load BeaconArt");
	}

	RawFileClass radarfile("RDRBEACN.SHP");
	RadarBeaconArt = (ShapeSet *)Load_Alloc_Data(radarfile);
	if (!RadarBeaconArt) {
		RadarBeaconArt = (ShapeSet *)FileSystem::LoadFile("RDRBEACN.SHP", false);
	}
	if (RadarBeaconArt) {
		RadarBeaconSize.X = RadarBeaconArt->Get_Width();
		RadarBeaconSize.Y = RadarBeaconArt->Get_Height();
		RadarBeaconFrameCount = RadarBeaconArt->Get_Count();
		RadarBeaconAnimPeriod = RadarBeaconFrameCount * 4;
	} else {
		DebugString("Failed to load RadarBeaconArt");
	}
}

// FUNCTION: GAMEMD 0x00430AC0
void BeaconManagerClass::Draw(Surface * surface, Rect bounds)
{
	if (AllocatedCount) {
		for (int i = 0; i < ARRAY_SIZE(Beacons); i++) {
			for (int j = 0; j < BEACONS_PER_HOUSE; j++) {
				BeaconClass * beacon = Beacons[i][j];
				if (beacon && beacon->VisibleToPlayer()) {
					beacon->Draw(surface, bounds);
				}
			}
		}
	}
}

#include "ipxmgr.h"
#include "revent.h"
#include "rules.h"
#include "stringtable.h"
#include "voc.h"
#include "vox.h"
char * __fastcall Wide_To_Narrow(wchar_t const * text);
extern IPXManagerClass Ipx;

// FUNCTION: GAMEMD 0x00430BA0
void BeaconManagerClass::PlaceBeacon(int house, Coord coord, int id)
{
	if (!CanPlaceBeacon(house) && id == -1) {
		return;
	}
	BeaconClass * beacon = new BeaconClass;
	bool full = false;
	if (id == -1) {
		full = true;
		int j;
		for (j = 0; j < BEACONS_PER_HOUSE; j++) {
			if (!Beacons[house][j]) {
				full = false;
				break;
			}
		}
		if (!full) {
			id = j;
			Beacons[house][id] = beacon;
		}
	} else {
		if (Beacons[house][id]) {
			delete Beacons[house][id];
			AllocatedCount--;
		}
		Beacons[house][id] = beacon;
	}
	if (full) {
		delete beacon;
		return;
	}
	beacon->SetCoordAndHouse(coord, house);
	AllocatedCount++;

	if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH) {
		if (house == PlayerPtr->HeapID) {
			Session.Messages.Add_Message(NULL, 0, StringTable::LoadString("TXT_BEACON_HELP1", NULL, "D:\\ra2mdpost\\Beacon.CPP", 0x32b), PlayerPtr->Scheme, TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW), 0xe1, false);
			Session.Messages.Add_Message(NULL, 0, StringTable::LoadString("TXT_BEACON_HELP2", NULL, "D:\\ra2mdpost\\Beacon.CPP", 0x32c), PlayerPtr->Scheme, TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW), 0xe1, false);
			VoxClass::Play("EVA_BeaconPlaced", -1, -1);
			VocClass::PlayGlobal(Rule->PlaceBeaconSound, 1.0f, AUDIO_PAN_CENTER);

			GlobalPacketType packet;
			packet.Command = NET_PLACE_BEACON;
			strcpy(packet.Name, Wide_To_Narrow(Session.Players[0]->Name));
			packet.Beacon.X = coord.X;
			packet.Beacon.Y = coord.Y;
			packet.Beacon.Z = coord.Z;
			packet.Beacon.ID = id;
			packet.Beacon.House = house;
			for (int p = 1; p < Session.Players.Count(); p++) {
				DebugString("Sending beacon placement to %s\n", Session.Players[p]);
				Ipx.Send_Global_Message(&packet, offsetof(GlobalPacketType, Beacon) + sizeof(packet.Beacon), 1, &Session.Players[p]->Address, 0, 0);
			}
		} else if (beacon->VisibleToPlayer()) {
			if (RadarEventClass::Create(RADAREVENT_BEACON_PLACED, coord.As_Cell())) {
				VoxClass::Play("EVA_BeaconDetected", -1, -1);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00430F30
bool BeaconManagerClass::CanPlaceBeacon(int house)
{
	for (int i = 0; i < BEACONS_PER_HOUSE; i++) {
		if (!Beacons[house][i]) {
			return true;
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00430F60
Point2D __stdcall FUN_00430F60(void)
{
	return Point2D(0, 0);
}

static inline int Coord_Dist3(Coord a, Coord b)
{
	return (a - b).Length();
}

// FUNCTION: GAMEMD 0x00430F70
bool BeaconManagerClass::SelectBeacon(Coord coord)
{
	if (AllocatedCount) {
		for (int i = 0; i < ARRAY_SIZE(Beacons); i++) {
			for (int j = 0; j < BEACONS_PER_HOUSE; j++) {
				if (Beacons[i][j] && Coord_Dist3(coord, Beacons[i][j]->BeaconCoord) < CELL_LEPTON_W / 2) {
					BeaconClass * beacon = Beacons[i][j];
					if (!beacon) {
						return false;
					}
					Unselect_All();
					beacon->IsFlashing = true;
					return true;
				}
			}
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00431060
void BeaconManagerClass::ClearSelection(void)
{
	if (AllocatedCount) {
		for (int i = 0; i < ARRAY_SIZE(Beacons); i++) {
			for (int j = 0; j < BEACONS_PER_HOUSE; j++) {
				if (Beacons[i][j]) {
					Beacons[i][j]->IsFlashing = false;
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00431090
BeaconClass * BeaconManagerClass::FindBeaconAt(Coord coord)
{
	if (AllocatedCount) {
		for (int i = 0; i < ARRAY_SIZE(Beacons); i++) {
			for (int j = 0; j < BEACONS_PER_HOUSE; j++) {
				if (Beacons[i][j] && Coord_Dist3(coord, Beacons[i][j]->BeaconCoord) < CELL_LEPTON_W / 2) {
					return Beacons[i][j];
				}
			}
		}
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x00431170
BeaconClass * BeaconManagerClass::FindSelected(int house)
{
	if (AllocatedCount) {
		for (int i = 0; i < ARRAY_SIZE(Beacons); i++) {
			for (int j = 0; j < BEACONS_PER_HOUSE; j++) {
				BeaconClass * beacon = Beacons[i][j];
				if (beacon && beacon->IsFlashing) {
					if (house == HOUSE_NONE || house == beacon->HouseID) {
						return beacon;
					}
				}
			}
		}
	}
	return NULL;
}

wchar_t * __fastcall Narrow_To_Wide(char const * text);
// FUNCTION: GAMEMD 0x004311C0
void BeaconManagerClass::DeleteBeacon(int house, int id)
{
	if (!AllocatedCount) {
		return;
	}
	bool selected;
	BeaconClass * beacon;
	GlobalPacketType packet;
	int beaconhouse;
	int k;
	selected = house == HOUSE_NONE && id == -1;
	if (selected) {
		beacon = FindSelected(HOUSE_NONE);
	} else {
		beacon = Beacons[house][id];
	}
	if (!beacon) {
		return;
	}
	beaconhouse = beacon->HouseID;
	if (beaconhouse != PlayerPtr->HeapID && selected) {
		beacon->IsActive = false;
		beacon->IsFlashing = false;
		return;
	}
	if (beacon->IsActive && PlayerPtr->Is_Ally((HousesType)beaconhouse) && Houses[beacon->HouseID]->Is_Ally(PlayerPtr) && !Houses[beacon->HouseID]->IsDefeated) {
		beacon->DrawRadar(Map.RadarSurface, Map.RadarSurface->Get_Rect(), true);
	}
	delete beacon;
	for (k = 0; k < BEACONS_PER_HOUSE; k++) {
		if (beacon == Beacons[beaconhouse][k]) {
			Beacons[beaconhouse][k] = NULL;
			AllocatedCount--;
			if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
				return;
			}
			if (beaconhouse == PlayerPtr->HeapID && selected) {
				packet.Command = NET_DELETE_BEACON;
				strcpy(packet.Name, Wide_To_Narrow(Session.Players[0]->Name));
				packet.Beacon.House = (unsigned char)beaconhouse;
				packet.Beacon.ID = (unsigned char)k;
				for (int p = 1; p < Session.Players.Count(); p++) {
					DebugString("Sending beacon delete to %s\n", Session.Players[p]);
					Ipx.Send_Global_Message(&packet, offsetof(GlobalPacketType, Beacon) + sizeof(packet.Beacon), 1, &Session.Players[p]->Address, 0, 0);
				}
			}
			return;
		}
	}
	return;
}

// FUNCTION: GAMEMD 0x00431410
void BeaconManagerClass::DeleteAllBeacons(int house)
{
	if (AllocatedCount) {
		for (int i = 0; i < BEACONS_PER_HOUSE; i++) {
			if (Beacons[house][i]) {
				DeleteBeacon(house, i);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00431450
void BeaconManagerClass::EditBeaconMessage(wchar_t * message, int house, int id, bool broadcast)
{
	bool selected = house == HOUSE_NONE && id == -1;
	BeaconClass * beacon;
	GlobalPacketType packet;
	if (selected) {
		beacon = FindSelected(HOUSE_NONE);
	} else {
		beacon = Beacons[house][id];
	}
	if (!beacon) {
		return;
	}
	beacon->SetText(message);
	if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
		return;
	}
	if (selected && beacon->HouseID == PlayerPtr->HeapID && broadcast) {
		packet.Command = NET_BEACON_TEXT;
		strcpy(packet.Name, Wide_To_Narrow(Session.Players[0]->Name));
		if (message) {
			wcsncpy(packet.BeaconText.Text, message, ARRAY_SIZE(packet.BeaconText.Text));
		} else {
			wcscpy(packet.BeaconText.Text, Narrow_To_Wide(""));
		}
		packet.BeaconText.House = (char)PlayerPtr->HeapID;
		packet.BeaconText.ID = -1;
		for (int j = 0; j < BEACONS_PER_HOUSE; j++) {
			if (Beacons[packet.BeaconText.House][j] == beacon) {
				packet.BeaconText.ID = j;
			}
		}
		if (packet.BeaconText.ID == -1) {
			return;
		}
		for (int p = 1; p < Session.Players.Count(); p++) {
			DebugString("Sending beacon text to %s\n", Session.Players[p]);
			Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &Session.Players[p]->Address, 0, 0);
		}
	} else if (beacon->HouseID != PlayerPtr->HeapID) {
		if (beacon->VisibleToPlayer()) {
			Coord coord = beacon->BeaconCoord;
			RadarEventClass::Create(RADAREVENT_BEACON_PLACED, coord.As_Cell());
		}
	}
}

// FUNCTION: GAMEMD 0x00431700
void BeaconManagerClass::DrawRadar(Surface * surface, Rect bounds)
{
	if (AllocatedCount) {
		if (::Frame % RadarBeaconAnimPeriod < BeaconManager.RadarBeaconFrameCount + 1) {
			for (int i = 0; i < ARRAY_SIZE(Beacons); i++) {
				for (int j = 0; j < BEACONS_PER_HOUSE; j++) {
					BeaconClass * beacon = Beacons[i][j];
					if (beacon && beacon->VisibleToPlayer()) {
						beacon->DrawRadar(surface, bounds, false);
					}
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00431800
bool BeaconManagerClass::RadarBeaconPulsing(void)
{
	if (AllocatedCount) {
		bool any = false;
		for (int i = 0; i < ARRAY_SIZE(Beacons); i++) {
			for (int j = 0; j < BEACONS_PER_HOUSE; j++) {
				BeaconClass * beacon = Beacons[i][j];
				if (beacon && beacon->VisibleToPlayer()) {
					any = true;
					break;
				}
			}
		}
		if (any) {
			if (::Frame % RadarBeaconAnimPeriod < BeaconManager.RadarBeaconFrameCount + 1) {
				return true;
			}
		}
	}
	return false;
}
