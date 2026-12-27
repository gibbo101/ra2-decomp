// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "rect.h"
#include "geometry.h"

// SYNTHETIC: GAMEMD 0x00552830 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00552850 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00552880 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x005528A0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x005528C0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x005528E0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x00552900 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00552920 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00552960 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00552990 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x005529C0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x005529F0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x00552A00 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x00552A20 SYMBOL
// _$E41

#include "ldprgmgr.h"
#include "mixfile.h"
#include "session.h"
#include "scenario.h"
#include "bitfont.h"
#include "surface.h"
#include "dsurface.h"
#include "_surface.h"
#include "bsurface.h"
#include "rgb.h"
#include <string.h>
#include "country.hh"
#include "noticeid.hh"

extern int VideoModeWidth;
extern int VideoModeHeight;

extern const int LowResWidth;
extern const int StandardResWidth;
extern const int LowResHeight;
extern const int StandardResHeight;
extern PKey FastKey;

void __fastcall Free_Loading_Screen_Palettes(void);
void __fastcall Free_Multiplayer_Load_Screen_Palettes(void);
void __cdecl DebugStringNoPrefix(char const * text, ...);
Point2D __fastcall Rect_Top_Left(Rect const * rect);
void __fastcall Inset_Rect(Rect * rect, int amount);
void __fastcall Load_Loading_Screen_Palettes(int side);
void __fastcall Load_Multiplayer_Load_Screen_Palette(int country);
void __fastcall ODFillRectTrans(Rect * rect, Surface * surface, unsigned short color, int alpha);

LoadProgressMgr * LoadProgressMgr::CurrentManager;

// FUNCTION: GAMEMD 0x00552A40
LoadProgressMgr * LoadProgressMgr::Create(void)
{
	if (CurrentManager == NULL) {
		LoadProgressMgr * manager = new LoadProgressMgr;
		CurrentManager = manager;
	}
	return CurrentManager;
}

// FUNCTION: GAMEMD 0x00552AA0
void LoadProgressMgr::Destroy(void)
{
	if (CurrentManager != NULL) {
		CurrentManager->Release();
		operator delete(CurrentManager);
	}
	CurrentManager = NULL;
}

// FUNCTION: GAMEMD 0x00552AD0
LoadProgressMgr::LoadProgressMgr(void)
{
	LoadMix = NULL;
	LoadMDMix = NULL;
	LoadMessage = NULL;
	LoadBriefing = NULL;
	TitleBarShape = NULL;
	PictureShape = NULL;
	TextBarShape = NULL;
	TitleBarShapeLoaded = false;
	PictureShapeLoaded = false;
	TextBarShapeLoaded = false;
	Field54 = 0;
	Field58 = 0;
	Field5C = 0;
	ProgressSurface = NULL;
}


// FUNCTION: GAMEMD 0x00552B10
void LoadProgressMgr::Compute_Rects(void)
{
	int render_width = VideoModeWidth;
	bool low_res = render_width == 640;
	int width = low_res ? LowResWidth : StandardResWidth;
	if (Session.Type == GAME_NORMAL) {
		int height = (low_res ? LowResHeight : StandardResHeight) - 80;
		int x = (render_width - width) / 2;
		int y = (VideoModeHeight - height - 80) / 2;
		TextBarRect.Width = PictureRect.Width = TitleBarRect.Width = width;
		PictureRect.X = TitleBarRect.X = x;
		TitleBarRect.Y = y;
		TitleBarRect.Height = 40;
		y += 40;
		PictureRect.Y = y;
		TextBarRect.X = x;
		PictureRect.Height = height;
		y += height;
		TextBarRect.Y = y;
		TextBarRect.Height = 40;
	} else {
		int height = low_res ? LowResHeight : StandardResHeight;
		PictureRect.Set((render_width - width) / 2, (VideoModeHeight - height) / 2, width, height);
	}
}

// FUNCTION: GAMEMD 0x00552BE0
Point2D LoadProgressMgr::Text_Origin(void)
{
	Point2D p;
	if (Session.Type == GAME_NORMAL) {
		p.X = TextBarRect.X;
		if (VideoModeWidth == LowResWidth) {
			p.X += 0x54;
		} else {
			p.X += 0xa4;
		}
		p.Y = TextBarRect.Y + 7;
	} else {
		p = Rect_Top_Left(&PictureRect);
		if (VideoModeWidth == LowResWidth) {
			p.X += 0xc;
			p.Y += 0x100;
		} else {
			p.X += 0x10;
			p.Y += 0x141;
		}
	}
	return p;
}

// FUNCTION: GAMEMD 0x00552C90
int LoadProgressMgr::Get_Row_Width(void)
{
	int result = -1;
	if (Session.Type != GAME_NORMAL) {
		result = 0x146 + ((VideoModeWidth != LowResWidth) ? 0x50 : 0);
	}
	return result;
}

// FUNCTION: GAMEMD 0x00552CC0
void LoadProgressMgr::Load_Mixes(void)
{
	if (LoadMDMix == NULL) {
		DebugStringNoPrefix(" loadmd.MIX");
		LoadMDMix = new MixFileClass("LOADMD.MIX", &FastKey);
		if (LoadMDMix == NULL) {
			return;
		}
	}
	if (LoadMix == NULL) {
		LoadMix = new MixFileClass("LOAD.MIX", &FastKey);
		if (LoadMix == NULL) {
			return;
		}
	}
	if (Session.Type == GAME_NORMAL) {
		Load_Loading_Screen_Palettes(Scen->PlayerSideIndex);
	} else {
		Load_Multiplayer_Load_Screen_Palette(Session.Players[0]->Get_Country());
	}
}

#include <stdio.h>
#include <wchar.h>
#include "stringtable.h"
#undef LoadString
#include "draw.h"
#include "dialog.h"
#include "scheme.h"
#include "hsv.h"
#include "progress.h"
#include "preview.h"
#include "ccini.h"
#include "ccfile.h"
#include "coopcamp.h"
#include "multiplayer.h"
#include "modeteam.hh"

char const * UKShapeName = "ls%sukingdom.shp";
char const * CubaShapeName = "ls%scuba.shp";
char const * FranceShapeName = "ls%sfrance.shp";
char const * GermanyShapeName = "ls%sgermany.shp";
char const * IraqShapeName = "ls%siraq.shp";
char const * KoreaShapeName = "ls%skorea.shp";
char const * LibyaShapeName = "ls%slibya.shp";
char const * RussiaShapeName = "ls%srussia.shp";
char const * USShapeName = "ls%sustates.shp";
char const * ObserverShapeName = "ls%sobs.shp";
char const * YuriShapeName = "ls%syuri.shp";
char const * Suffix640 = "640";
char const * Suffix800 = "800";

char const * __fastcall Get_Title_Bar_File(int width, int height, int side);
char const * __fastcall Get_Load_Bar_File(int width, int height, int side);
ConvertClass * Get_Load_Screen_Converter(void);
ConvertClass * Get_Side_Load_Screen_Converter(void);
ConvertClass * Get_Load_Bar_Converter(void);
void __fastcall Load_Side_Load_Screen_Palette(char const * name);
ConvertClass * Get_Multiplayer_Load_Screen_Converter(void);
ConvertClass * Get_Coop_Load_Screen_Converter(void);
void __fastcall Load_Coop_Load_Screen_Palette(char const * name);

// FUNCTION: GAMEMD 0x00554100
static inline void __fastcall Center_Area(Rect * rect)
{
	int width = VideoModeWidth;
	int box_width = StandardResWidth;
	if (width >= box_width) {
		int dy = (VideoModeHeight - StandardResHeight) / 2;
		int dx = (width - box_width) / 2;
		rect->X += dx;
		rect->Y += dy;
	}
}

// FUNCTION: GAMEMD 0x00554150
static inline Rect __fastcall Get_Loading_Text_Area(void)
{
	Rect rect;
	if (VideoModeWidth == LowResWidth) {
		rect = Rect(0x10, 0xeb, 200, 20);
	} else {
		rect = Rect(0x14, 0x12c, 200, 20);
	}
	Center_Area(&rect);
	return rect;
}

// FUNCTION: GAMEMD 0x005541C0
static inline void __fastcall Shade_Text_Area(wchar_t const * text, Surface * surface, Point2D point, int max_width, unsigned char align, bool fixed_width)
{
	int width = 0;
	int height = 0;
	BitFont::Instance->GetTextDimension(text, &width, &height, max_width);
	if (fixed_width) {
		width = max_width;
	}
	Rect area(point.X, point.Y, width, height);
	Rect rect(area);
	if (align & DT_CENTER) {
		rect.X = point.X + (max_width - width) / 2;
	} else if (align & DT_RIGHT) {
		rect.X = point.X - width + max_width;
	}
	Inset_Rect(&rect, -4);
	ODFillRectTrans(&rect, surface, 0, 0x9f);
}

namespace OwnerDraw {
int __fastcall DrawWideText(Surface * surface, wchar_t const * text, LTRBStruct * rect, BitFont * font, unsigned color, int style, int unused1, int unused2, int reveal, int fade);
}

inline RGBClass Int_To_RGB(unsigned short color)
{
	return RGBClass(color >> DSurface::RedRight << DSurface::RedLeft, color >> DSurface::GreenRight << DSurface::GreenLeft, color >> DSurface::BlueRight << DSurface::BlueLeft);
}

// FUNCTION: GAMEMD 0x00554280
static inline void __fastcall Draw_Area_Text(wchar_t const * text, Surface * surface, Rect * rect, unsigned short color, int style)
{
	BitFont * font = BitFont::Instance;
	LTRBStruct bounds;
	bounds.Left = rect->X;
	bounds.Top = rect->Y;
	bounds.Right = rect->X + rect->Width;
	bounds.Bottom = rect->Y + rect->Height;
	RGBClass rgb = Int_To_RGB(color);
	OwnerDraw::DrawWideText(surface, text, &bounds, font, (((rgb.Get_Blue() << 8) | rgb.Get_Green()) << 8) | rgb.Get_Red(), style, 0xc, 0, 0, 0);
}

static inline bool Is_Observer(void)
{
	return (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) && Session.Players[0]->Slot.ModeTeamIndex == MODE_TEAM_OBSERVER;
}

static void Loading_Filename(char * name, int country, char const * suffix)
{
	if (country == COUNTRY_AMERICA) {
		sprintf(name, USShapeName, suffix);
	} else if (country == COUNTRY_KOREA) {
		sprintf(name, KoreaShapeName, suffix);
	} else if (country == COUNTRY_FRANCE) {
		sprintf(name, FranceShapeName, suffix);
	} else if (country == COUNTRY_GERMANY) {
		sprintf(name, GermanyShapeName, suffix);
	} else if (country == COUNTRY_BRITAIN) {
		sprintf(name, UKShapeName, suffix);
	} else if (country == COUNTRY_LIBYA) {
		sprintf(name, LibyaShapeName, suffix);
	} else if (country == COUNTRY_IRAQ) {
		sprintf(name, IraqShapeName, suffix);
	} else if (country == COUNTRY_CUBA) {
		sprintf(name, CubaShapeName, suffix);
	} else if (country == COUNTRY_RUSSIA) {
		sprintf(name, RussiaShapeName, suffix);
	} else if (country == COUNTRY_YURI) {
		sprintf(name, YuriShapeName, suffix);
	}
}

static wchar_t const * Country_Name(int country)
{
	wchar_t const * name;
	if (Is_Observer()) {
		name = StringTable::LoadString("Name:Observer", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xb2);
	} else if (country == COUNTRY_AMERICA) {
		name = StringTable::LoadString("Name:Americans", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xb7);
	} else if (country == COUNTRY_KOREA) {
		name = StringTable::LoadString("Name:Alliance", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xb9);
	} else if (country == COUNTRY_FRANCE) {
		name = StringTable::LoadString("Name:French", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xbb);
	} else if (country == COUNTRY_GERMANY) {
		name = StringTable::LoadString("Name:Germans", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xbd);
	} else if (country == COUNTRY_BRITAIN) {
		name = StringTable::LoadString("Name:British", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xbf);
	} else if (country == COUNTRY_LIBYA) {
		name = StringTable::LoadString("Name:Africans", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xc1);
	} else if (country == COUNTRY_IRAQ) {
		name = StringTable::LoadString("Name:Arabs", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xc3);
	} else if (country == COUNTRY_CUBA) {
		name = StringTable::LoadString("Name:Confederation", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xc5);
	} else if (country == COUNTRY_RUSSIA) {
		name = StringTable::LoadString("Name:Russians", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xc7);
	} else if (country == COUNTRY_YURI) {
		name = StringTable::LoadString("Name:YuriCountry", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xc9);
	} else {
		name = NULL;
	}
	return name;
}

static wchar_t const * Country_Unit_Name(int country)
{
	wchar_t const * name;
	if (country == COUNTRY_AMERICA) {
		name = StringTable::LoadString("Name:Para", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xf7);
	} else if (country == COUNTRY_KOREA) {
		name = StringTable::LoadString("Name:BEAGLE", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xf9);
	} else if (country == COUNTRY_FRANCE) {
		name = StringTable::LoadString("Name:GTGCAN", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xfb);
	} else if (country == COUNTRY_GERMANY) {
		name = StringTable::LoadString("Name:TNKD", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xfd);
	} else if (country == COUNTRY_BRITAIN) {
		name = StringTable::LoadString("Name:SNIPE", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xff);
	} else if (country == COUNTRY_LIBYA) {
		name = StringTable::LoadString("Name:DTRUCK", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x101);
	} else if (country == COUNTRY_IRAQ) {
		name = StringTable::LoadString("Name:DESO", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x103);
	} else if (country == COUNTRY_CUBA) {
		name = StringTable::LoadString("Name:TERROR", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x105);
	} else if (country == COUNTRY_RUSSIA) {
		name = StringTable::LoadString("Name:TTNK", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x107);
	} else if (country == COUNTRY_YURI) {
		name = StringTable::LoadString("Name:YURI", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x109);
	} else {
		name = NULL;
	}
	return name;
}

static wchar_t const * Country_Brief(int country)
{
	wchar_t const * brief;
	if (country == COUNTRY_AMERICA) {
		brief = StringTable::LoadString("LoadBrief:USA", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x12a);
	} else if (country == COUNTRY_KOREA) {
		brief = StringTable::LoadString("LoadBrief:Korea", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x12c);
	} else if (country == COUNTRY_FRANCE) {
		brief = StringTable::LoadString("LoadBrief:French", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x12e);
	} else if (country == COUNTRY_GERMANY) {
		brief = StringTable::LoadString("LoadBrief:Germans", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x130);
	} else if (country == COUNTRY_BRITAIN) {
		brief = StringTable::LoadString("LoadBrief:British", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x132);
	} else if (country == COUNTRY_LIBYA) {
		brief = StringTable::LoadString("LoadBrief:Lybia", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x134);
	} else if (country == COUNTRY_IRAQ) {
		brief = StringTable::LoadString("LoadBrief:Iraq", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x136);
	} else if (country == COUNTRY_CUBA) {
		brief = StringTable::LoadString("LoadBrief:Cuba", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x138);
	} else if (country == COUNTRY_RUSSIA) {
		brief = StringTable::LoadString("LoadBrief:Russia", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x13a);
	} else if (country == COUNTRY_YURI) {
		brief = StringTable::LoadString("LoadBrief:YuriCountry", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x13c);
	} else {
		brief = NULL;
	}
	return brief;
}

static Rect Coop_Brief_Rect(void)
{
	Rect rect;
	if (VideoModeWidth == LowResWidth) {
		rect.X = 0x10;
		rect.Y = 0x7e;
		rect.Width = 0x13e;
		rect.Height = 0x68;
	} else {
		rect.X = 0x14;
		rect.Y = 0x17c;
		rect.Width = 0x18e;
		rect.Height = 0x82;
	}
	Center_Area(&rect);
	return rect;
}

static void Upper_Case(wchar_t * text)
{
	for (; *text; text++) {
		if ((*text >= 'a' && *text <= 'z') || (*text >= 0xe0 && *text <= 0xfe)) {
			*text -= 0x20;
		}
	}
}

static Rect Brief_Rect(void)
{
	Rect rect;
	if (VideoModeWidth == LowResWidth) {
		rect.X = 0x10;
		rect.Y = 0x7e;
		rect.Width = 0x13e;
		rect.Height = 0x68;
	} else {
		rect.X = 0x14;
		rect.Y = 0x9e;
		rect.Width = 0x18e;
		rect.Height = 0x82;
	}
	Center_Area(&rect);
	return rect;
}

#include "filesystem.h"

// FUNCTION: GAMEMD 0x00552D60
void LoadProgressMgr::Draw(void)
{
	bool low_res = (VideoModeWidth == LowResWidth);
	ProgressSurface = new BSurface(VideoModeWidth, VideoModeHeight, 2);
	if (ProgressSurface == NULL) {
		return;
	}
	int color = DSurface::Build_Hicolor_Pixel(BlackColor);
	Rect rect(0, 0, 0, 0);
	rect.Width = VideoModeWidth;
	rect.Height = VideoModeHeight;
	ProgressSurface->Fill_Rect(rect, rect, color);

	if (Session.Type == GAME_NORMAL) {
		char const * background;
		if (low_res) {
			background = Scen->LS640BkgdName;
		} else {
			background = Scen->LS800BkgdName;
		}
		if (*background == '\0') {
			return;
		}
		Load_Side_Load_Screen_Palette(Scen->LS800BkgdPal);
		LoadMessage = NULL;
		if (*Scen->LSLoadMessage != '\0') {
			LoadMessage = StringTable::LoadString(Scen->LSLoadMessage, NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x297);
		}
		LoadBriefing = NULL;
		if (*Scen->LSBrief != '\0') {
			LoadBriefing = StringTable::LoadString(Scen->LSBrief, NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x29b);
		}
		int side = Progress.Get_Side();
		char const * titlebar = Get_Title_Bar_File(VideoModeWidth, VideoModeHeight, side);
		char const * loadbar = Get_Load_Bar_File(VideoModeWidth, VideoModeHeight, side);
		TitleBarShape = (SHPStruct *)FileSystem::LoadWholeFileEx(titlebar, TitleBarShapeLoaded);
		TextBarShape = (SHPStruct *)FileSystem::LoadWholeFileEx(loadbar, TextBarShapeLoaded);
		PictureShape = (SHPStruct *)FileSystem::LoadWholeFileEx(background, PictureShapeLoaded);
		ConvertClass * titlebar_drawer = Get_Load_Screen_Converter();
		ConvertClass * screen_drawer = Get_Side_Load_Screen_Converter();
		ConvertClass * loadbar_drawer = Get_Load_Bar_Converter();

		Point2D pt(TitleBarRect.X, TitleBarRect.Y);
		if (TitleBarShape != NULL) {
			Draw_Shape(*ProgressSurface, *titlebar_drawer, (ShapeSet *)TitleBarShape, 0, pt, rect, SHAPE_WIN_REL);
		} else {
			ProgressSurface->Fill_Rect(rect, TitleBarRect, color);
		}
		pt.Y = PictureRect.Y;
		Draw_Shape(*ProgressSurface, *screen_drawer, (ShapeSet *)PictureShape, 0, pt, rect, SHAPE_WIN_REL);
		pt.Y = TextBarRect.Y;
		if (TextBarShape != NULL) {
			Draw_Shape(*ProgressSurface, *loadbar_drawer, (ShapeSet *)TextBarShape, 0, pt, rect, SHAPE_WIN_REL);
		} else {
			ProgressSurface->Fill_Rect(rect, TextBarRect, color);
		}

		pt.X = TitleBarRect.X + 10;
		pt.Y = TitleBarRect.Y + 10;
		ColorScheme * scheme = Progress.Side_Scheme();
		if (LoadMessage != NULL) {
			Fancy_Text_Print_Wide(LoadMessage, ProgressSurface, &rect, &pt, scheme, TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));
		}
		if (LoadBriefing != NULL) {
			if (low_res) {
				pt.X = Scen->LS640BriefLocX + PictureRect.X;
				pt.Y = Scen->LS640BriefLocY + PictureRect.Y;
			} else {
				pt.X = Scen->LS800BriefLocX + PictureRect.X;
				pt.Y = Scen->LS800BriefLocY + PictureRect.Y;
			}
			wchar_t buffer[2048];
			wcscpy(buffer, LoadBriefing);
			RGBClass rgb = scheme->HSV;
			int text_color = DSurface::Build_Hicolor_Pixel(rgb);
			int width = 0;
			int height = 0;
			BitFont::Instance->GetTextDimension(buffer, &width, &height, 400);
			Rect text_rect;
			text_rect = Rect(pt.X, pt.Y, width, height);
			Shade_Text_Area(buffer, ProgressSurface, pt, 400, DT_LEFT, false);
			Draw_Area_Text(buffer, ProgressSurface, &text_rect, text_color, DT_LEFT);
		}
		return;
	} else {
		int country = Session.Players[0]->Get_Country();
		char name[32];
		ConvertClass * drawer;
		bool found = false;
		if (Session.MPGameMode != NULL && Session.MPGameMode->IsCampaignMode()) {
			CoopCampEntry * entry = NULL;
			CoopCampaignList.Find_Campaign_By_Map(Session.ScenarioFileName, &entry);
			if (entry->LoadScreenPalette.length() != 0 && entry->LoadScreenName.length() != 0) {
				Load_Coop_Load_Screen_Palette(entry->LoadScreenPalette.get());
				drawer = Get_Coop_Load_Screen_Converter();
				strcpy(name, entry->LoadScreenName.get());
				found = true;
			}
		}
		if (found == false) {
			char const * suffix;
			if (VideoModeWidth == LowResWidth) {
				suffix = Suffix640;
			} else {
				suffix = Suffix800;
			}
			if (Is_Observer()) {
				sprintf(name, ObserverShapeName, suffix);
			} else {
				Loading_Filename(name, country, suffix);
			}
			drawer = Get_Multiplayer_Load_Screen_Converter();
		}
		PictureShape = (SHPStruct *)FileSystem::LoadWholeFileEx(name, PictureShapeLoaded);
		CCINIClass ini;
		CCFileClass file(Session.ScenarioFileName);
		ini.Load(file, true, false);
		MapPreviewClass * preview = new MapPreviewClass;
		if (Scen->IsRandom) {
			preview->Read_PCX_Preview("RandMap.img");
		} else {
			preview->Read_INI_Preview(Session.ScenarioFileName);
		}
		Point2D origin = Rect_Top_Left(&PictureRect);
		if (drawer != NULL && PictureShape != NULL) {
			Draw_Shape(*ProgressSurface, *drawer, (ShapeSet *)PictureShape, 0, origin, rect, SHAPE_WIN_REL);
		}
		ColorScheme * scheme = Progress.Loading_Scheme();
		RGBClass rgb = scheme->HSV;
		int text_color = DSurface::Build_Hicolor_Pixel(rgb);
		preview->DrawMap(*ProgressSurface);
		delete preview;

		wchar_t const * country_name = Country_Name(country);
		Rect name_rect;
		if (VideoModeWidth == LowResWidth) {
			name_rect.Set(0x181, 0x1b4, 200, 20);
		} else {
			name_rect.Set(0x21c, 0x136, 200, 20);
		}
		Center_Area(&name_rect);
		Rect box(name_rect);
		origin = Rect_Top_Left(&box);
		Shade_Text_Area(country_name, ProgressSurface, origin, box.Width, DT_RIGHT, false);
		Draw_Area_Text(country_name, ProgressSurface, &box, text_color, DT_RIGHT);

		if (!Is_Observer()) {
			wchar_t unit_name[128];
			wcscpy(unit_name, Country_Unit_Name(country));
			Upper_Case(unit_name);
			Rect unit_rect;
			if (VideoModeWidth == LowResWidth) {
				unit_rect.Set(0x10, 0x48, 200, 20);
			} else {
				unit_rect.Set(0x14, 0x5a, 200, 20);
			}
			Center_Area(&unit_rect);
			box = unit_rect;
			int black = DSurface::Build_Hicolor_Pixel(BlackColor);
			Draw_Area_Text(unit_name, ProgressSurface, &box, black, DT_LEFT);

			wchar_t const * brief = Country_Brief(country);
			if (Session.MPGameMode != NULL && Session.MPGameMode->IsCampaignMode()) {
				box = Coop_Brief_Rect();
			} else {
				box = Brief_Rect();
			}
			origin = Rect_Top_Left(&box);
			Shade_Text_Area(brief, ProgressSurface, origin, box.Width, DT_LEFT, true);
			Draw_Area_Text(brief, ProgressSurface, &box, text_color, DT_LEFT);
		}

		wchar_t const * loading = StringTable::LoadString("GUI:LoadingEx", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x365);
		box = Get_Loading_Text_Area();
		origin = Rect_Top_Left(&box);
		Shade_Text_Area(loading, ProgressSurface, origin, box.Width, DT_LEFT, false);
		Draw_Area_Text(loading, ProgressSurface, &box, text_color, DT_LEFT);
	}
}


// FUNCTION: GAMEMD 0x00554350
void LoadProgressMgr::Copy_Surface(Surface * target)
{
	if (ProgressSurface != NULL) {
		target->Blit_From(*ProgressSurface, false, true);
	}
}

// FUNCTION: GAMEMD 0x00554370
void LoadProgressMgr::Release(void)
{
	if (TitleBarShapeLoaded && TitleBarShape != NULL) {
		operator delete(TitleBarShape);
	}
	TitleBarShape = NULL;
	if (PictureShapeLoaded && PictureShape != NULL) {
		operator delete(PictureShape);
	}
	PictureShape = NULL;
	if (TextBarShapeLoaded && TextBarShape != NULL) {
		operator delete(TextBarShape);
	}
	TextBarShape = NULL;
	Free_Loading_Screen_Palettes();
	Free_Multiplayer_Load_Screen_Palettes();
	if (LoadMix != NULL) {
		delete LoadMix;
		LoadMix = NULL;
	}
	if (LoadMDMix != NULL) {
		delete LoadMDMix;
		LoadMDMix = NULL;
	}
	if (ProgressSurface != NULL) {
		delete ProgressSurface;
	}
	ProgressSurface = NULL;
}

// FUNCTION: GAMEMD 0x00554400
bool LoadProgressMgr::Handle_Notification(DWORD message, DWORD extra)
{
	if (message == NOTICE_LOAD_PROGRESS) {
		Copy_Surface(HiddenSurface);
		return true;
	}
	return false;
}
