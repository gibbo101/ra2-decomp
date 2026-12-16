// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "vector.h"

namespace WorldDominationTour {
	class Map;
}

#include "_surface.h"
#include "wdtconflict.h"
#include "refcount.h"
#include "surface.h"
#include "ini.h"

typedef VectorClass<Rect> RECT_LIST;
typedef VectorCursor<Rect, RECT_LIST> RECT_ITER;

#include "wdttour.h"
#include "wdtfaction.h"

#include <cstdio>
#include <math.h>
#include "geometry.h"
#include "rect.h"
#include "msbinkanim.h"
#include "convert.h"
#include "ccfile.h"
#include "gscreen.h"
#include "wdtnet.h"

using namespace WorldDominationTour;

bool DAT_008487BC = true;
bool DAT_008487BD = true;
void __fastcall FUN_0072E450(Surface * surface, Rect const * rect, bool flag);

class MSFrameAnim : public MSAnim
{
	public:
		MSFrameAnim(void);
		virtual ~MSFrameAnim(void) override;

		virtual bool Advance(Surface * surface, Rect & rect) override;
		virtual void Redraw(Surface * surface, Rect const * rect=NULL) override;
		virtual Rect Get_Rect(void) const override;
};

// SYNTHETIC: GAMEMD 0x00767C80 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00767CA0 SYMBOL
// _$E6
// SYNTHETIC: GAMEMD 0x00767CD0 SYMBOL
// _$E9
// SYNTHETIC: GAMEMD 0x00767CF0 SYMBOL
// _$E12
// SYNTHETIC: GAMEMD 0x00767D10 SYMBOL
// _$E15
// SYNTHETIC: GAMEMD 0x00767D30 SYMBOL
// _$E18
// SYNTHETIC: GAMEMD 0x00767D50 SYMBOL
// _$E21
// SYNTHETIC: GAMEMD 0x00767D70 SYMBOL
// _$E24
// SYNTHETIC: GAMEMD 0x00767DB0 SYMBOL
// _$E27
// SYNTHETIC: GAMEMD 0x00767DE0 SYMBOL
// _$E30
// SYNTHETIC: GAMEMD 0x00767E10 SYMBOL
// _$E33
// SYNTHETIC: GAMEMD 0x00767E40 SYMBOL
// _$E36
// SYNTHETIC: GAMEMD 0x00767E50 SYMBOL
// _$E39
// SYNTHETIC: GAMEMD 0x00767E70 SYMBOL
// _$E42

// FUNCTION: GAMEMD 0x00767E90
MSFrameAnim::MSFrameAnim(void) :
	MSAnim(0, 0, false)
{
}

// FUNCTION: GAMEMD 0x00767EC0
MSFrameAnim::~MSFrameAnim(void)
{
}

// FUNCTION: GAMEMD 0x00767ED0
bool MSFrameAnim::Advance(Surface * surface, Rect & rect)
{
	if (DAT_008487BC) {
		FUN_0072E450(surface, &rect, 1);
	}
	return false;
}

// FUNCTION: GAMEMD 0x00767EF0
void MSFrameAnim::Redraw(Surface * surface, Rect const * rect)
{
	if (DAT_008487BD) {
		int w = surface->Get_Width();
		int h = surface->Get_Height();
		if (rect) {
			Rect r = *rect;
			FUN_0072E450(surface, &r, 1);
		} else {
			Rect r(0, 0, w, h);
			FUN_0072E450(surface, &r, 1);
		}
	}
}

// FUNCTION: GAMEMD 0x00767F80
Rect MSFrameAnim::Get_Rect(void) const
{
	return Rect(0, 0, 640, 480);
}

// FUNCTION: GAMEMD 0x00767FB0
// ?FUN_00767FB0@WorldDominationTour@@YI?AV?$rc_ptr@VMap@WorldDominationTour@@@@HHH@Z
rc_ptr<Map> __fastcall WorldDominationTour::FUN_00767FB0(int map_id, int vq_anim, int faction)
{
	return rc_ptr<Map>(new Map(map_id, vq_anim, faction));
}

// FUNCTION: GAMEMD 0x00768000
// WorldDominationTour::Map::Map
Map::Map(int id, int vq_anim, int faction) :
	ID(id),
	VQAnim(vq_anim),
	Faction(faction),
	OverlayDrawer(NULL),
	IntroAnim(NULL),
	BackgroundAnim(NULL),
	HelpBarAnim(NULL),
	MaskSurface(NULL),
	Name(""),
	Origin(0, 0),
	CancelAnim(NULL),
	CancelActive(false),
	CancelFrame(0),
	CancelHoverFrame(0),
	CancelHovered(false),
	CancelDrawer(NULL)
{
}

// FUNCTION: GAMEMD 0x007680C0
// WorldDominationTour::Map::~Map
Map::~Map(void)
{
	delete MaskSurface;
	delete OverlayDrawer;
	for (int i = 0; i < Palettes.Count(); i++) {
		delete Palettes[i];
	}
	AlternateSurface->Fill(0);
	HiddenSurface->Fill(0);
	VisibleSurface->Blit_From(*HiddenSurface);
	delete CancelDrawer;
}

#include "pcx.h"

extern int VideoModeWidth;

// FUNCTION: GAMEMD 0x007681E0
// WorldDominationTour::Map::Load
void Map::Load(INIClass const & ini, Selection * selection, bool value)
{
	Wstring name;
	ini.Get_String("MAPS", Wstring_FromInt(ID), "", name);

	Wstring section;
	ini.Get_String(name, WDT_Faction_Name(Faction), "", section);

	Wstring art;
	bool found = ini.Get_String(section, "Art_" + Wstring_FromInt(VideoModeWidth), "", art) > 0;
	if (VideoModeWidth > 800 && !found) {
		ini.Get_String(section, "Art_800", "", art);
	}

	Point2D size(640, 400);
	size = ini.Get_Point(art, "Size", size);
	Point2D sidebar_size(0, 0);
	sidebar_size = ini.Get_Point(art, "SideBarSize", sidebar_size);
	Point2D helpbar_size(0, 0);
	helpbar_size = ini.Get_Point(art, "HelpBarSize", helpbar_size);

	Origin = Point2D((HiddenSurface->Get_Width() - sidebar_size.X - size.X) / 2, (HiddenSurface->Get_Height() - size.Y - helpbar_size.Y) / 2);
	HelpBarOrigin = Point2D(Origin.X, Origin.Y + size.Y);

	TextRect = ini.Get_Rect(art, "TextRect", TextRect);
	TextRect += Origin;
	TooltipRect = ini.Get_Rect(art, "TooltipRect", TooltipRect);
	TooltipRect += Origin;
	TitleRect = ini.Get_Rect(art, "TitleRect", TitleRect);
	TitleRect += Origin;
	BackTextRect = ini.Get_Rect(art, "BackTextRect", BackTextRect);
	BackTextRect += Origin;

	Wstring buffer;
	ini.Get_String(art, "Opening", "", buffer);
	if (buffer.length() > 0) {
		Rect area(Origin, size.X, size.Y);
		IntroAnim = new MSBinkAnim(buffer, AlternateSurface, selection->Get_Anims(), area, false);
		selection->Add_Animation(IntroAnim);
	}

	ini.Get_String(art, "Background", "", buffer);
	BackgroundAnim = new MSPCXAnim(buffer, selection->Get_Anims(), Origin, true);
	if (IntroAnim != NULL && BackgroundAnim != NULL) {
		BackgroundAnim->Set_Active(false);
	}
	selection->Add_Animation(BackgroundAnim);

	ini.Get_String(art, "ClickMap", (char const *)NULL, buffer);
	CCFileClass file(buffer);
	MaskSurface = Read_PCX_File(file);
	file.Close();

	MSAnim * sidebar = NULL;
	ini.Get_String(art, "SideBar", "", buffer);
	if (buffer.length() > 0) {
		Point2D pos = Point2D(Origin.X + size.X, (HiddenSurface->Get_Height() - sidebar_size.Y) / 2);
		sidebar = new MSPCXAnim(buffer, selection->Get_Anims(), pos, true);
	}
	selection->Add_Animation(sidebar);

	ini.Get_String(art, "HelpBar", "", buffer);
	if (buffer.length() > 0) {
		HelpBarAnim = new MSPCXAnim(buffer, selection->Get_Anims(), HelpBarOrigin, true);
	}
	selection->Add_Animation(HelpBarAnim);

	CancelRect = ini.Get_Rect(art, "BackButtonRectangle", CancelRect);
	Point2D button = ini.Get_Point(art, "BackButtonOrigin", CancelRect.Top_Left());
	CancelRect += Origin;
	button += Origin;

	ini.Get_String(art, "BackButtonPalette", "sdbtnanm.pal", buffer);
	delete CancelDrawer;
	CancelDrawer = Create_Drawer(buffer);
	CancelFrame = ini.Get_Int(art, "BackButtonNormalFrame", CancelFrame);
	CancelHoverFrame = ini.Get_Int(art, "BackButtonDepressedFrame", CancelHoverFrame);

	ini.Get_String(art, "BackButton", "", buffer);
	if (buffer.length() > 0) {
		CancelAnim = new MSOverlayAnim(buffer, button.X, button.Y, CancelDrawer, 0, selection->Get_Anims(), true, CancelFrame, false);
		selection->Add_Animation(CancelAnim);
	}
	ini.Get_String(art, "BackButtonHighlighted", "", buffer);

	ini.Get_String(art, "OverlayPrefix", (char const *)NULL, Name);
	ini.Get_String(art, "OverlayPalette", (char const *)NULL, buffer);
	OverlayDrawer = Create_Drawer(buffer);

	Wstring key = Wstring("WDT:") + name;
	ini.Get_String(section, "NameKeyPrefix", key, key);

	ConvertClass * palette = NULL;
	if (ini.Get_String(art, "DefaultPalette", (char const *)NULL, buffer) > 0) {
		palette = Get_Drawer(buffer);
	}

	MSShapeAnim * logo = Load_Anim(ini, art, "Logo", palette);
	if (logo != NULL) {
		selection->Add_Animation(logo);
	}

	for (int index = 0; index < 10; index++) {
		buffer = "Animation" + Wstring_FromInt(index);
		MSShapeAnim * anim = Load_Anim(ini, art, buffer, palette);
		if (anim != NULL) {
			selection->Add_Animation(anim);
		}
	}

	for (int id = 0; id < MAX_WDT_TERRITORIES; id++) {
		if (ini.Get_String(section, "Territory" + Wstring_FromInt(id, 2), (char const *)NULL, buffer) > 0) {
			rc_ptr<Territory> territory = FUN_0076F910(id, ini, buffer, Name, key);
			Territories.Add(territory);
		}
	}

	for (int owner = 0; owner < Territories.Count(); owner++) {
		Territories[owner]->FUN_0076FB90(selection, OverlayDrawer, Origin);
	}
	for (int highlight = 0; highlight < Territories.Count(); highlight++) {
		Territories[highlight]->FUN_0076FC50(selection, OverlayDrawer, Origin);
	}
}

// FUNCTION: GAMEMD 0x00768F50
// WorldDominationTour::Map::Load_Anim
MSShapeAnim * Map::Load_Anim(INIClass const & ini, Wstring const & section, Wstring const & entry, ConvertClass * fallback)
{
	Wstring buffer;
	bool found;
	{
		Wstring none((char const *)NULL);
		found = ini.Get_String(section, entry, none, buffer) > 0;
	}
	if (found) {
		Wstring name;
		Wstring xs;
		Wstring ys;
		Wstring rate_text;
		Wstring palette_name;
		int pos = buffer.getToken(0, ",", name);
		pos = buffer.getToken(pos, ",", xs);
		pos = buffer.getToken(pos, ",", ys);
		pos = buffer.getToken(pos, ",", rate_text);
		buffer.getToken(pos, ",", palette_name);
		if (ys != (char const *)NULL) {
			int x = xs.toInt() + Origin.X;
			int y = ys.toInt() + Origin.Y;
			int rate = 5;
			if (rate_text != (char const *)NULL && rate_text.length() > 0) {
				rate = rate_text.toInt();
			}
			ConvertClass * drawer = NULL;
			if (palette_name != (char const *)NULL && palette_name.length() > 0) {
				drawer = Get_Drawer(palette_name);
			}
			if (drawer == NULL) {
				drawer = fallback;
			}
			bool available = CCFileClass(name).Is_Available(0);
			if (available && drawer) {
				return new MSShapeAnim(name, x, y, drawer, rate, true, SHAPE_NORMAL);
			}
		}
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x007691E0
// WorldDominationTour::Map::Get_Drawer
ConvertClass * Map::Get_Drawer(Wstring const & name)
{
	ConvertClass * drawer = NULL;
	for (int i = 0; i < Palettes.Count(); i++) {
		if (Palettes[i]->Name == name) {
			return Palettes[i]->Drawer;
		}
	}
	drawer = Create_Drawer(name);
	if (drawer) {
		Palettes.Add(new AnimationPalette(name, drawer));
	}
	return drawer;
}

// FUNCTION: GAMEMD 0x007692B0
// WorldDominationTour::Map::AnimationPalette::AnimationPalette
Map::AnimationPalette::AnimationPalette(Wstring const & name, ConvertClass * drawer) :
	Name(name),
	Drawer(drawer)
{
}

// FUNCTION: GAMEMD 0x007692D0
// WorldDominationTour::Map::AnimationPalette::~AnimationPalette
Map::AnimationPalette::~AnimationPalette(void)
{
	delete Drawer;
}

// FUNCTION: GAMEMD 0x007692F0
// WorldDominationTour::Map::Start_Intro
void Map::Start_Intro(Selection * selection, Voices * voices)
{
	if (IntroAnim) {
		voices->Queue(0, true, 0);
		selection->Wait_For_Anim(IntroAnim);
	}
	if (BackgroundAnim) {
		BackgroundAnim->Set_Active(true);
	}
}

// FUNCTION: GAMEMD 0x00769330
// WorldDominationTour::Map::Territory_At
int Map::Territory_At(Point2D const & point)
{
	Point2D p = point - Origin;
	if (p.X >= 0 && p.X < MaskSurface->Get_Width() && p.Y >= 0 && p.Y < MaskSurface->Get_Height()) {
		return MaskSurface->Get_Pixel(p);
	}
	return -1;
}

// FUNCTION: GAMEMD 0x007693A0
// WorldDominationTour::Map::Set_Back_Hot
void Map::Set_Back_Hot(Selection * selection, bool hovered)
{
	if (CancelHovered != hovered) {
		CancelHovered = hovered;
		CancelAnim->Set_Frame((CancelHovered && CancelActive) ? CancelHoverFrame : CancelFrame);
		selection->Restore_Anims(CancelRect);
		selection->Restore_And_Advance();
	}
}

// FUNCTION: GAMEMD 0x007693F0
// WorldDominationTour::Map::Set_Back_Down
void Map::Set_Back_Down(Selection * selection, bool active)
{
	if (CancelActive != active) {
		CancelActive = active;
		CancelAnim->Set_Frame((CancelHovered && CancelActive) ? CancelHoverFrame : CancelFrame);
		selection->Restore_Anims(CancelRect);
		selection->Restore_And_Advance();
	}
}

// FUNCTION: GAMEMD 0x00769440
// WorldDominationTour::Map::Is_Over_Back
bool Map::Is_Over_Back(Point2D const & point)
{
	return (point.X >= CancelRect.X && point.X < CancelRect.X + CancelRect.Width && point.Y >= CancelRect.Y && point.Y < CancelRect.Y + CancelRect.Height);
}

// FUNCTION: GAMEMD 0x00769480
// WorldDominationTour::Centroid::Centroid
Centroid::Centroid(void) :
	Position(0, 0),
	Count(0)
{
}

// FUNCTION: GAMEMD 0x00769490
// WorldDominationTour::Centroid::operator+=
Centroid const & Centroid::operator+=(Point2D const & pt)
{
	Position.X += pt.X;
	Position.Y += pt.Y;
	Count++;
	return *this;
}

// FUNCTION: GAMEMD 0x007694C0
// WorldDominationTour::Centroid::Center_Point
Point2D Centroid::Center_Point(void) const
{
	return (Count > 0) ? Point2D(Position.X / Count, Position.Y / Count) : Point2D(0, 0);
}

// FUNCTION: GAMEMD 0x00769510
// WorldDominationTour::Centroid::operator==
bool Centroid::operator==(Centroid const & that) const
{
	return Position == that.Position && Count == that.Count;
}

// FUNCTION: GAMEMD 0x00769540
unsigned int __fastcall Territory_Index_From_Click_Map_Color(unsigned int value)
{
	if (value > 0x1d) {
		return 0xff;
	}
	return value;
}

#include "cdfile.h"
#include "wstring.h"

Wstring operator+(Wstring const & a, Wstring const & b);

inline void Rewind(RECT_ITER & it, RECT_LIST & list);

// FUNCTION: GAMEMD 0x00769550
void __fastcall FUN_00769550(Wstring const & map_name, Wstring const & pcx_file_name)
{
	CDFileClass ifile;
	ifile.Open("WDTMapMD.ini", 1);
	INIClass ini;
	ini.Load(ifile);
	ifile.Close();
	CDFileClass pfile(pcx_file_name);
	Surface * surf = Read_PCX_File(pfile);

	int height = surf->Get_Height();
	int width = surf->Get_Width();

	RECT_LIST rects(30);
	CENTROID_LIST centroids(30);

	RECT_ITER riter = rects;
	for (; riter; ++riter) {
		Rect & rect = *riter;
		rect.X = 0;
		rect.Y = 0;
		rect.Width = 0;
		rect.Height = 0;
	}

	Point2D point;
	for (point.Y = 0; point.Y < height; point.Y++) {
		for (point.X = 0; point.X < width; point.X++) {
			unsigned n = Territory_Index_From_Click_Map_Color(surf->Get_Pixel(point));
			if (n >= 0xFF) {
				continue;
			}

			if ((unsigned)centroids.Length() < n + 1) {
				centroids.Resize(n + 1);
			}
			centroids[n] += point;

			if ((unsigned)rects.Length() < n + 1) {
				int length = rects.Length();
				rects.Resize(n + 1);
				RECT_ITER iter(rects, length);
				for (; iter; ++iter) {
					Rect & blank = *iter;
					blank.X = 0;
					blank.Y = 0;
					blank.Width = 0;
					blank.Height = 0;
				}
			}
			Rect & rect = rects[n];
			if (rect.Width == 0) {
				rect.Height = 0;
			}
			if (!rect.Is_Point_Within(point)) {
				rect = Union(rect, Rect(point.X, point.Y, 1, 1));
			}
		}
	}

	Rewind(riter, rects);

	int ci = 0;
	while (riter) {
		Wstring section = operator+(map_name, Wstring_FromInt(ci, 2));
		Wstring width_text = Wstring_FromInt(VideoModeWidth);
		Point2D target = centroids[ci].Center_Point();
		Point2D center = target;
		ini.Put_Point(section, Wstring("Target_").operator+(width_text), center);
		++riter;
		ci++;
	}

	ifile.Open("WDTMapMD.ini", 2);
	ini.Save(ifile);
	ifile.Open("..\\code\\wdtmapMD.ini", 2);
	ini.Save(ifile);
}

template<class T>
struct VectorIteration {
	typedef VectorClass<T> List;
	typedef VectorCursor<T, List> Cursor;
	static Cursor First(List & list) { return(Cursor(list)); }
};

template<> inline RECT_ITER & VectorCursor<Rect, RECT_LIST>::operator=(RECT_ITER const & that)
{
	Vector = that.Vector;
	Cursor = that.Cursor;
	return(*this);
}

inline void Rewind(RECT_ITER & it, RECT_LIST & list)
{
	it = VectorIteration<Rect>::First(list);
}

// SYNTHETIC: GAMEMD 0x00769BD0
// ??_GMSFrameAnim@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00769C00
// ??_GMap@WorldDominationTour@@UAEPAXI@Z


// TEMPLATE: GAMEMD 0x00769C20
// ??4?$VectorCursor@V?$TRect@H@@V?$VectorClass@V?$TRect@H@@@@@@QAEAAV0@ABV0@@Z

// TEMPLATE: GAMEMD 0x00769C40
// ??0?$TRect@H@@QAE@XZ

// TEMPLATE: GAMEMD 0x00769C50
// ?Clear@?$DynamicVectorClass@V?$rc_ptr@VTerritory@WorldDominationTour@@@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00769C80
// ?ID@?$DynamicVectorClass@V?$rc_ptr@VTerritory@WorldDominationTour@@@@@@UAEHPBV?$rc_ptr@VTerritory@WorldDominationTour@@@@@Z

// TEMPLATE: GAMEMD 0x00769CA0
// ?GetItem@?$VectorClass@V?$rc_ptr@VTerritory@WorldDominationTour@@@@@@UBE?AV?$rc_ptr@VTerritory@WorldDominationTour@@@@H@Z

// TEMPLATE: GAMEMD 0x00769CD0
// ?Clear@?$DynamicVectorClass@PAUAnimationPalette@Map@WorldDominationTour@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00769D00
// ?ID@?$DynamicVectorClass@PAUAnimationPalette@Map@WorldDominationTour@@@@UAEHPBQAUAnimationPalette@Map@WorldDominationTour@@@Z

// TEMPLATE: GAMEMD 0x00769D20
// ?GetItem@?$VectorClass@PAUAnimationPalette@Map@WorldDominationTour@@@@UBEPAUAnimationPalette@Map@WorldDominationTour@@H@Z

// TEMPLATE: GAMEMD 0x00769D30
// ?GetItem@?$VectorClass@VCentroid@WorldDominationTour@@@@UBE?AVCentroid@WorldDominationTour@@H@Z

// TEMPLATE: GAMEMD 0x00769D60
// ??B?$VectorCursor@V?$TRect@H@@V?$VectorClass@V?$TRect@H@@@@@@UBE_NXZ

// TEMPLATE: GAMEMD 0x00769D70
// ?First@?$VectorIteration@V?$TRect@H@@@@SI?AV?$VectorCursor@V?$TRect@H@@V?$VectorClass@V?$TRect@H@@@@@@AAV?$VectorClass@V?$TRect@H@@@@@Z

// SYNTHETIC: GAMEMD 0x00769D90
// ??_G?$rc_ptr@VMap@WorldDominationTour@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00769DC0
// ??_G?$VectorCursor@V?$TRect@H@@V?$VectorClass@V?$TRect@H@@@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x00769DE0
// ??8?$VectorClass@V?$rc_ptr@VTerritory@WorldDominationTour@@@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x00769E30
// ?Resize@?$VectorClass@V?$rc_ptr@VTerritory@WorldDominationTour@@@@@@UAE_NHPBV?$rc_ptr@VTerritory@WorldDominationTour@@@@@Z

// TEMPLATE: GAMEMD 0x00769F50
// ?Clear@?$VectorClass@V?$rc_ptr@VTerritory@WorldDominationTour@@@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00769F80
// ?ID@?$VectorClass@V?$rc_ptr@VTerritory@WorldDominationTour@@@@@@UAEHABV?$rc_ptr@VTerritory@WorldDominationTour@@@@@Z

// TEMPLATE: GAMEMD 0x00769FC0
// ?ID@?$VectorClass@V?$rc_ptr@VTerritory@WorldDominationTour@@@@@@UAEHPBV?$rc_ptr@VTerritory@WorldDominationTour@@@@@Z

// TEMPLATE: GAMEMD 0x00769FE0
// ?Resize@?$DynamicVectorClass@V?$rc_ptr@VTerritory@WorldDominationTour@@@@@@UAE_NHPBV?$rc_ptr@VTerritory@WorldDominationTour@@@@@Z

// TEMPLATE: GAMEMD 0x0076A100
// ?ID@?$DynamicVectorClass@V?$rc_ptr@VTerritory@WorldDominationTour@@@@@@UAEHABV?$rc_ptr@VTerritory@WorldDominationTour@@@@@Z

// TEMPLATE: GAMEMD 0x0076A130
// ??8?$VectorClass@PAUAnimationPalette@Map@WorldDominationTour@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x0076A170
// ?Resize@?$VectorClass@PAUAnimationPalette@Map@WorldDominationTour@@@@UAE_NHPBQAUAnimationPalette@Map@WorldDominationTour@@@Z

// TEMPLATE: GAMEMD 0x0076A220
// ?Clear@?$VectorClass@PAUAnimationPalette@Map@WorldDominationTour@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x0076A250
// ?ID@?$VectorClass@PAUAnimationPalette@Map@WorldDominationTour@@@@UAEHABQAUAnimationPalette@Map@WorldDominationTour@@@Z

// TEMPLATE: GAMEMD 0x0076A290
// ?ID@?$VectorClass@PAUAnimationPalette@Map@WorldDominationTour@@@@UAEHPBQAUAnimationPalette@Map@WorldDominationTour@@@Z

// TEMPLATE: GAMEMD 0x0076A2B0
// ?Resize@?$DynamicVectorClass@PAUAnimationPalette@Map@WorldDominationTour@@@@UAE_NHPBQAUAnimationPalette@Map@WorldDominationTour@@@Z

// TEMPLATE: GAMEMD 0x0076A360
// ?ID@?$DynamicVectorClass@PAUAnimationPalette@Map@WorldDominationTour@@@@UAEHABQAUAnimationPalette@Map@WorldDominationTour@@@Z

// TEMPLATE: GAMEMD 0x0076A390
// ??8?$VectorClass@VCentroid@WorldDominationTour@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x0076A3F0
// ?Resize@?$VectorClass@VCentroid@WorldDominationTour@@@@UAE_NHPBVCentroid@WorldDominationTour@@@Z

// TEMPLATE: GAMEMD 0x0076A4F0
// ?Clear@?$VectorClass@VCentroid@WorldDominationTour@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x0076A520
// ?ID@?$VectorClass@VCentroid@WorldDominationTour@@@@UAEHABVCentroid@WorldDominationTour@@@Z

// TEMPLATE: GAMEMD 0x0076A570
// ?ID@?$VectorClass@VCentroid@WorldDominationTour@@@@UAEHPBVCentroid@WorldDominationTour@@@Z

// TEMPLATE: GAMEMD 0x0076A5A0
// ??E?$VectorCursor@V?$TRect@H@@V?$VectorClass@V?$TRect@H@@@@@@UAEAAV0@XZ

// TEMPLATE: GAMEMD 0x0076A5B0
// ??F?$VectorCursor@V?$TRect@H@@V?$VectorClass@V?$TRect@H@@@@@@UAEAAV0@XZ

// SYNTHETIC: GAMEMD 0x0076A5C0
// ??_G?$VectorClass@V?$rc_ptr@VTerritory@WorldDominationTour@@@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0076A610
// ??_E?$rc_ptr@VTerritory@WorldDominationTour@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0076A680
// ??_G?$DynamicVectorClass@V?$rc_ptr@VTerritory@WorldDominationTour@@@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0076A6D0
// ??_G?$VectorClass@PAUAnimationPalette@Map@WorldDominationTour@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0076A720
// ??_G?$DynamicVectorClass@PAUAnimationPalette@Map@WorldDominationTour@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0076A770
// ??_G?$VectorClass@VCentroid@WorldDominationTour@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x0076A7C0
// ??0?$rc_ptr@VTerritory@WorldDominationTour@@@@QAE@XZ

// TEMPLATE: GAMEMD 0x0076A7E0
// ??0?$VectorClass@V?$rc_ptr@VTerritory@WorldDominationTour@@@@@@QAE@HPBV?$rc_ptr@VTerritory@WorldDominationTour@@@@@Z
