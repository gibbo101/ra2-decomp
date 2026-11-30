// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#define INCLUDE_COM
#include "always.h"
#include "geometry.h"
#include "tactical.h"
#include "_alpha.h"
#include "_convert.h"
#include "_font.h"
#include "_map.h"
#include "_rect.h"
#include "_rtti.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "_zbuffer.h"
#include "airstrike.h"
#include "alphashp.h"
#include "anim.h"
#include "animtype.h"
#include "beacon.h"
#include "bitfont.h"
#include "building.h"
#include "builtype.h"
#include "capmgr.h"
#include "cast.h"
#include "cell.h"
#include "convert.h"
#include "coord.h"
#include "data.h"
#include "dialog.h"
#include "display.h"
#include "draw.h"
#include "dsurface.h"
#include "ebolt.h"
#include "fog.h"
#include "font.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "incdec.h"
#include "inline.h"
#include "ionblast.h"
#include "isotype.h"
#include "laser.h"
#include "layer.h"
#include "linetrail.h"
#include "mixfile.h"
#include "mouse.h"
#include "overtype.h"
#include "ovrlight.h"
#include "radbeam.h"
#include "rules.h"
#include "scenario.h"
#include "scheme.h"
#include "session.h"
#include "shapeset.h"
#include "stimer.h"
#include "stringtable.h"
#include "sun.h"
#include "swap.h"
#include "swizzle.h"
#include "terrain.h"
#include "terrtype.h"
#include "vector.h"
#include "vein.h"
#include "waypoint.h"
#include "zbuffer.h"
#include "ramp.hh"
#include "scrspeed.hh"
#include "fastmath.h"
#include "goptions.h"
#include "suprtype.h"
#include <wchar.h>

// FUNCTION: GAMEMD 0x0043A0B0
// ??0Vector3@@QAE@MMM@Z

// SYNTHETIC: GAMEMD 0x006D1830 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x006D1860 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x006D1880 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x006D18A0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x006D18C0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x006D18E0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x006D1900 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x006D1940 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x006D1970 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x006D19A0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x006D19D0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x006D19E0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x006D1A00 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x006D1A20 SYMBOL
// _$E47
// SYNTHETIC: GAMEMD 0x006D1A40 SYMBOL
// _$E272

extern BeaconManagerClass BeaconManager;
bool __fastcall FUN_0043B150(TechnoClass * techno);
bool __fastcall FUN_00637AA0(void);
void __fastcall FUN_0063B0A0(void);
void __fastcall FUN_0063B150(void);
void __fastcall FUN_0063B2F0(void);

static inline int Draw_Super_Weapon_Timers(int index);

extern Rect TacticalDimensions;
void __fastcall SetNavCycleMode(int mode);
extern ObjectClass const * DAT_00880978;
extern int DAT_0088097C;
extern int DAT_00880980;
namespace Unsorted { extern bool ArmageddonMode; }
struct FileSystem {
	static void const * LoadFile(char const * name, bool as_shape);
	static ShapeSet * GRFXTXT_SHP;
	static ConvertClass * GRFXTXT_Convert;
};
Point2D Lerp(Point2D const & a, Point2D const & b, float t);

static inline bool Is_Foot_Object(ObjectClass const * object)
{
	if (object == NULL) {
		return(false);
	}
	unsigned char flag = (object->AbstractFlags >> 2) & 1;
	return(flag != 0);
}


DynamicVectorClass<DirtyAreaStruct> Tactical::DirtyAreas;

Tactical::Selectable Tactical::SelectableObjects[Tactical::MAX_SELECTABLE_OBJECTS];

DynamicVectorClass<ShadowControlClass *> Tactical::ShadowControls;

static double PixelsPerLepton;
static double ZPixelsPerLepton = fastmath::sin(RAD_60) * (PixelsPerLepton = 60.0 / CELL_LEPTON_DIAG);
static double ZLeptonsPerPixel = CELL_LEPTON_DIAG / (fastmath::sin(RAD_60) * 60.0);

// SYNTHETIC: GAMEMD 0x006D1A60 SYMBOL
// _$E247

// SYNTHETIC: GAMEMD 0x006D1AA0 SYMBOL
// _$E244

// SYNTHETIC: GAMEMD 0x006D1B00 SYMBOL
// _$E41

// SYNTHETIC: GAMEMD 0x006D1B10 SYMBOL
// _$E256

// SYNTHETIC: GAMEMD 0x006D1B50 SYMBOL
// _$E253

// SYNTHETIC: GAMEMD 0x006D1BB0 SYMBOL
// _$E259

// SYNTHETIC: GAMEMD 0x006D1BF0 SYMBOL
// _$E262

// FUNCTION: GAMEMD 0x006D1C20
Tactical::Tactical(void) :
	LastAIFrame(-1),
	Flags(false, false),
	TacPixelX(0),
	TacPixelY(0),
	LastTacPixelX(0),
	LastTacPixelY(0),
	ZoomFactor(1.0),
	SelectableCount(0),
	MoveFrom(COORD_NONE),
	MoveTo(COORD_NONE),
	MoveSpeed(0),
	MoveFactor(0),
	CellRedrawCount(0),
	TacticalCoord(0,0),
	LastTacticalCoord(0,0),
	DesiredTacticalCoord(0,0),
	IsFirstRender(true),
	IsToRedraw(false),
	UnusedBool(false),
	VisibleCellRect(RECT_NONE),
	RubberBandStart(0,0),
	RubberBandEnd(0,0),
	WaypointAnimCounter(0),
	WaypointAnimTimer()
{
	for (int i = 0; i < ARRAY_SIZE(CellRedraw); i++) {
		CellRedraw[i] = NULL;
	}

	ScreenText[0] = '\0';
	EndGameGraphicsFrame = -1;

	CoordToPixelMatrix.Make_Identity();
	CoordToPixelMatrix.Rotate_X(RAD_60);
	CoordToPixelMatrix.Rotate_Z(RAD_45);
	CoordToPixelMatrix.Scale(60.0f / (float)CELL_LEPTON_DIAG);

	float x_scale = 8.5334f;
	float y_scale = 4.2667f;
	PixelToCoordMatrix.Set(
		 y_scale, x_scale, 0.0f, 0.0f,
		-y_scale, x_scale, 0.0f, 0.0f,
		 0.0f,    0.0f,    1.0f, 0.0f);

	TacticalMap = this;
}

// FUNCTION: GAMEMD 0x006D1E30
Tactical::Tactical(const NoInitClass &x) :
	BASECLASS(x)
{
}

// FUNCTION: GAMEMD 0x006D1E80
Tactical::~Tactical(void)
{
	TacticalMap = NULL;
}

// FUNCTION: GAMEMD 0x006D1EB0
Point2D Tactical::Rectangular_To_Isometric(Point2D point)
{
	Point2D iso;
	iso.X = point.X * 60 / 2;
	iso.Y = point.X * 30 / 2;
	iso.X += point.Y * 60 / -2;
	iso.Y += point.Y * 30 / 2;
	return(iso);
}

// FUNCTION: GAMEMD 0x006D1F10
Point2D Tactical::Coord_To_Pixel_Absolute(Coord const & coord)
{
	Point2D pixel = Rectangular_To_Isometric(Point2D(coord.X, coord.Y));
	pixel.X /= 256;
	pixel.Y /= 256;
	pixel.Y -= Z_Lepton_To_Pixel(coord.Z);
	return(pixel);
}

// FUNCTION: GAMEMD 0x006D1FE0
Point2D Tactical::Coord_To_Pixel_Absolute(Point2D const & point)
{
	Point2D pixel = Rectangular_To_Isometric(point);
	pixel.X /= 256;
	pixel.Y /= 256;
	return(pixel);
}

// FUNCTION: GAMEMD 0x006D2070
Point2D Tactical::Pixel_To_Lepton(Point2D const & pixel)
{
	Vector3 vector(pixel.X, pixel.Y, 0.0);
	vector = PixelToCoordMatrix * vector;
	return(Point2D(vector.X, vector.Y));
}

// FUNCTION: GAMEMD 0x006D20E0
int Tactical::Z_Lepton_To_Pixel(LEPTON lepton)
{
	int fudge = 0;
	if (lepton >= 728) {
		fudge = 1;
	}
	return(int(lepton * ZPixelsPerLepton + fudge + 0.5));
}

// FUNCTION: GAMEMD 0x006D2120
LEPTON Tactical::Pixel_To_Z_Lepton(int pixel)
{
	return(LEPTON(ZLeptonsPerPixel * (pixel - 0.5)));
}

// FUNCTION: GAMEMD 0x006D2140
bool Tactical::Coord_To_Pixel(Coord const & coord, Point2D & pixel)
{
	pixel = Coord_To_Pixel_Absolute(coord);
	pixel.TPoint2D<int>::operator-=(Point2D(TacPixelX, TacPixelY));

	if (pixel.X < -360) {
		return(false);
	}

	if (pixel.X > TacticalDimensions.Width + 360) {
		return(false);
	}

	if (pixel.Y < -180) {
		return(false);
	}

	if (pixel.Y > TacticalDimensions.Height + 180) {
		return(false);
	}

	return(true);
}

// FUNCTION: GAMEMD 0x006D2280
Coord Tactical::Pixel_To_Coord(Point2D const & pixel)
{
	if (pixel.X < TacticalDimensions.Width && pixel.Y < TacticalDimensions.Height + TacticalDimensions.Y) {
		Point2D lepton = Pixel_To_Lepton(pixel + Point2D(TacPixelX, TacPixelY));
		return(Coord(lepton.X, lepton.Y, 0));
	}

	return(COORD_NONE);
}

// FUNCTION: GAMEMD 0x006D2360
Coord Tactical::Pixel_To_Coord_Absolute(Point2D const & pixel)
{
	if (pixel.X < TacticalDimensions.Width && pixel.Y < TacticalDimensions.Height) {
		Point2D lepton = Pixel_To_Lepton(pixel);
		return(Coord(lepton.X, lepton.Y, 0));
	}

	return(COORD_NONE);
}

// FUNCTION: GAMEMD 0x006D2420
void Tactical::Setup_Trigger_Scroll(Coord const & coord, int speed)
{
	static float _speeds[SCROLL_SPEED_COUNT] = {
		0.0015f,
		0.0030f,
		0.0075f,
		0.0300f,
		0.0600f
	};

	MoveFactor = 0;
	MoveSpeed = _speeds[speed];

	Point2D to;
	Coord_To_Pixel(coord, to);
	to.X += TacPixelX;
	to.Y += TacPixelY;
	MoveTo = to;
	MoveFrom = TacticalCoord;
}

// FUNCTION: GAMEMD 0x006D2540
void Tactical::AI(void)
{
	bool coordchanged = false;

	if (Session.Play) {
		return;
	}

	if (LastAIFrame != Frame) {
		if (ScenarioActive) {
			if (MoveTo != COORD_NONE && MoveSpeed != 0) {
				MoveFactor += MoveSpeed;
				if (MoveFactor > 1.0) {
					MoveFactor = 1.0;
				}

				Point2D move = Lerp(MoveFrom, MoveTo, MoveFactor);

				if (MoveFactor >= 1.0) {
					MoveTo = Point2D(0,0);
					MoveFrom = Point2D(0,0);
					MoveSpeed = 0;
					MoveFactor = 0;
				}

				Set_Tactical_Position(move);
				coordchanged = true;
			}
		}

		if (WaypointAnimTimer == 0) {
			WaypointAnimTimer = Rule->WaypointAnimationSpeed;
			WaypointAnimCounter++;
		}
	}

	LastAIFrame = Frame;

	if (DesiredTacticalCoord != TacticalCoord && !coordchanged) {
		Set_Tactical_Position(DesiredTacticalCoord);
	}
}

// FUNCTION: GAMEMD 0x006D2790
void Tactical::Register_Dirty_Area(Rect area, bool refresh_shroud)
{
	int best_index = -1;
	int best = 0x7FFFFFFF;

	for (int i = 0; i < DirtyAreas.Count(); i++) {
		Rect rect = DirtyAreas[i].Area;
		Rect inter = Intersect(rect, area);
		Rect whole = Union(rect, area);

		if (inter.Is_Valid()) {
			if (inter == area) {
				if (!refresh_shroud || DirtyAreas[i].IsToRefreshShroud) {
					return;
				}
			} else if (inter == rect) {
				if (refresh_shroud || !DirtyAreas[i].IsToRefreshShroud) {
					DirtyAreas.Delete_Index(i);
					i--;
				}
			} else {
				int size = whole.Size();
				if (size < (rect.Size() + area.Size()) && size < best) {
					best = size;
					best_index = i;
				}
			}
		}
	}

	if (best_index == -1) {
		DirtyAreas.Add(DirtyAreaStruct(area, refresh_shroud));
	} else {
		DirtyAreas[best_index] = DirtyAreaStruct(Union(area, DirtyAreas[best_index].Area), refresh_shroud || DirtyAreas[best_index].IsToRefreshShroud);
	}
}

// FUNCTION: GAMEMD 0x006D2B50
void Tactical_noop(int, int, int, int)
{
}

// FUNCTION: GAMEMD 0x006D2B60
void Tactical::Wipe_Depth(bool fullredraw, int xoff, int yoff, Rect const & cliprect)
{
	if (!fullredraw && DirtyAreas.Count()) {
		for (int i = DirtyAreas.Count() - 1; i >= 0; i--) {
			Rect redraw = DirtyAreas[i].Area;
			redraw += Point2D(xoff, yoff);
			redraw = Intersect(TacticalRect - TacticalRect.TopLeft, redraw);
			DirtyAreas[i].Area = redraw;

			if (!redraw.Is_Valid()) {
				DirtyAreas.Delete_Index(i);
			} else {
				DepthBuffer->Update(redraw);
			}
		}
	}

	if (CellRedrawCount > 0 && !fullredraw) {
		for (int i = 0; i < CellRedrawCount; i++) {
			Coord coord = CellRedraw[i]->Cell_Coord();
			coord.Z = 0;
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);
			Point2D at = TacticalRect.TopLeft + (pixel + Point2D(-30, -15));

			if (MainWindow) {
				CellRedraw[i]->Wipe_Depth(at, cliprect);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006D2DE0
void Tactical::Render_Tiles(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw)
{
	if (fullredraw) {
		Draw_Tiles(TacticalRect, TacticalRect);
	} else {
		if (xpanrect.Is_Valid()) {
			Draw_Tiles(xpanrect, xpanrect);
		}
		if (ypanrect.Is_Valid()) {
			Draw_Tiles(ypanrect, ypanrect);
		}
	}

	if (CellRedrawCount > 0 && !fullredraw) {
		for (int i = 0; i < CellRedrawCount; i++) {
			Coord coord = Coord_Whole(Coord(CellRedraw[i]->Fetch_CellID()));
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);
			Rect rect;
			(Point2D &)rect = Point2D(pixel.X - 30, pixel.Y);
			((Point2D *)&rect)[1] = Point2D(60, 30);
			rect.Y += TacticalRect.Y;

			Rect inter = Intersect(TacticalRect, rect);

			if (inter.Is_Valid()) {
				Draw_Tiles(CellRedraw[i]->Fetch_CellID(), rect);
			}
		}
	}

	if (DirtyAreas.Count() && !fullredraw) {
		for (int j = DirtyAreas.Count() - 1; j >= 0; j--) {
			Rect redraw = DirtyAreas[j].Area;
			redraw.Y += TacticalRect.Y;
			redraw = Intersect(TacticalRect, redraw);

			if (redraw.Is_Valid()) {
				Draw_Tiles(redraw, redraw);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006D3290
void Tactical::Render_Overlays(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw)
{
	if (fullredraw) {
		Draw_Overlays(TacticalRect);
	} else {
		if (xpanrect.Is_Valid()) {
			Draw_Overlays(xpanrect);
		}
		if (ypanrect.Is_Valid()) {
			Draw_Overlays(ypanrect);
		}
	}

	if (CellRedrawCount > 0 && !fullredraw) {
		for (int i = 0; i < CellRedrawCount; i++) {
			Coord coord = Coord_Whole(Coord(CellRedraw[i]->Fetch_CellID()));
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);

			Rect rect;
			rect.X = pixel.X - 30;
			rect.Width = 60;
			rect.Height = 30;
			rect.Y = pixel.Y;
			Rect rect2 = rect;
			rect2.Y += TacticalRect.Y;

			Draw_Overlays(rect2);
		}
	}

	if (DirtyAreas.Count()) {
		for (int i = DirtyAreas.Count() - 1; i >= 0; i--) {
			Rect redraw = DirtyAreas[i].Area;
			redraw.Y += TacticalRect.Y;
			redraw = Intersect(TacticalRect, redraw);

			if (redraw.Is_Valid()) {
				Draw_Overlays(redraw);
			}
		}
	}
}

static inline void Fogged_Rect(Rect const & r)
{
	::Draw_Fogged_Objects(r);
}

// FUNCTION: GAMEMD 0x006D3470
void Tactical::Render_Fogged_Objects(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw)
{
	if (fullredraw) {
		::Draw_Fogged_Objects(TacticalRect);
	} else {
		if (xpanrect.Is_Valid()) {
			::Draw_Fogged_Objects(xpanrect);
		}
		if (ypanrect.Is_Valid()) {
			::Draw_Fogged_Objects(ypanrect);
		}
	}

	if (CellRedrawCount > 0 && !fullredraw) {
		for (int i = 0; i < CellRedrawCount; i++) {
			Coord coord = Coord_Whole(Coord(CellRedraw[i]->Fetch_CellID()));
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);

			Rect rect;
			rect.X = pixel.X - 30;
			rect.Width = 60;
			rect.Height = 30;
			rect.Y = pixel.Y;
			Rect rect2 = rect;
			rect2.Y += TacticalRect.Y;

			Fogged_Rect(rect2);
		}
	}

	if (DirtyAreas.Count()) {
		for (int i = DirtyAreas.Count() - 1; i >= 0; i--) {
			Rect redraw = DirtyAreas[i].Area;
			redraw.Y += TacticalRect.Y;
			redraw = Intersect(TacticalRect, redraw);

			if (redraw.Is_Valid()) {
				::Draw_Fogged_Objects(redraw);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006D3660
void Tactical::Render_Shroud(Rect const & xpanrect, Rect const & ypanrect, Rect const & cliprect, bool fullredraw)
{
	if (CellRedrawCount > 0 && !fullredraw) {
		for (int i = 0; i < CellRedrawCount; i++) {
			Coord coord = CellRedraw[i]->Cell_Coord();
			coord.Z = 0;
			Point2D raw;
			Coord_To_Pixel(coord, raw);
			Point2D pixel = raw - Point2D(30, 15) + TacticalRect.TopLeft;

			if (MainWindow) {
				CellRedraw[i]->Draw_Shroud_And_Fog(pixel, cliprect);
			}
			AlphaShapeClass::Draw_In_Area(pixel, cliprect);
		}
	} else if (fullredraw) {
		Draw_Shroud(TacticalRect);
	}

	if (xpanrect.Is_Valid() && !fullredraw) {
		Draw_Shroud(xpanrect);
	}
	if (ypanrect.Is_Valid() && !fullredraw) {
		Draw_Shroud(ypanrect);
	}

	for (int i = 0; i < DirtyAreas.Count(); i++) {
		Rect redraw = DirtyAreas[i].Area + Point2D(TacticalRect.X, TacticalRect.Y);
		Rect inter = Intersect(redraw, cliprect);

		if (DirtyAreas[i].IsToRefreshShroud) {
			AlphaBuffer->Update(inter);
			Draw_Shroud(inter);
		}
	}
}

// FUNCTION: GAMEMD 0x006D3870
void Tactical::Render_Buildings(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw)
{
	if (CellRedrawCount > 0) {
		for (int i = 0; i < CellRedrawCount; i++) {
			Coord coord = Coord_Whole(Coord(CellRedraw[i]->Fetch_CellID()));
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);

			Rect rect;
			rect.X = pixel.X - ISO_TILE_PIXEL_W / 2;
			rect.Width = ISO_TILE_PIXEL_W;
			rect.Height = ISO_TILE_PIXEL_H;
			rect.Y = pixel.Y;
			Rect viewrect = rect;
			viewrect.Y += TacticalRect.Y;

			Draw_Buildings(true, viewrect, Rect(viewrect));
		}
	}

	if (DirtyAreas.Count()) {
		for (int i = DirtyAreas.Count() - 1; i >= 0; i--) {
			Rect redraw = DirtyAreas[i].Area;
			redraw.Y += TacticalRect.Y;
			redraw = Intersect(TacticalRect, redraw);
			if (redraw.Is_Valid()) {
				Rect cliprect = redraw;
				Draw_Buildings(true, redraw, cliprect);
			}
		}
	}

	if (fullredraw) {
		Draw_Buildings(true, TacticalRect, TacticalRect);
	} else {
		if (xpanrect.Is_Valid()) {
			Draw_Buildings(true, xpanrect, xpanrect);
		}
		if (ypanrect.Is_Valid()) {
			Draw_Buildings(true, ypanrect, ypanrect);
		}
	}
}

// FUNCTION: GAMEMD 0x006D3AC0
void Tactical::Render_Terrain(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw)
{
	if (CellRedrawCount > 0) {
		for (int i = 0; i < CellRedrawCount; i++) {
			Coord coord = Coord_Whole(Coord(CellRedraw[i]->Fetch_CellID()));
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);

			Rect rect;
			rect.X = pixel.X - ISO_TILE_PIXEL_W / 2;
			rect.Width = ISO_TILE_PIXEL_W;
			rect.Height = ISO_TILE_PIXEL_H;
			rect.Y = pixel.Y;
			Rect viewrect = rect;
			viewrect.Y += TacticalRect.Y;

			Draw_Terrain(true, viewrect, Rect(viewrect));
		}
	}

	if (DirtyAreas.Count()) {
		for (int i = DirtyAreas.Count() - 1; i >= 0; i--) {
			Rect redraw = DirtyAreas[i].Area;
			redraw.Y += TacticalRect.Y;
			redraw = Intersect(TacticalRect, redraw);
			if (redraw.Is_Valid()) {
				Rect cliprect = redraw;
				Draw_Terrain(true, redraw, cliprect);
			}
		}
	}

	if (fullredraw) {
		Draw_Terrain(true, TacticalRect, TacticalRect);
	} else {
		if (xpanrect.Is_Valid()) {
			Draw_Terrain(true, xpanrect, xpanrect);
		}
		if (ypanrect.Is_Valid()) {
			Draw_Terrain(true, ypanrect, ypanrect);
		}
	}
}


// FUNCTION: GAMEMD 0x006D3D10
void Tactical::Render(Surface * surface, bool fullredraw, int drawpass)
{
	static bool scrolled_off_screen = false;
	static int timeshift = 7;

	SelectableCount = 0;
	bool has_selectable_buildings = Contains_Selectable_Buildings(TacticalRect);

	int xoffset = LastTacPixelX - TacPixelX;
	int yoffset = LastTacPixelY - TacPixelY;

	if (drawpass == DRAW_PASS_PAN) {
		if (abs(xoffset) < TacticalRect.Width && abs(yoffset) < TacticalRect.Height) {
			scrolled_off_screen = false;
		} else {
			fullredraw = true;
			scrolled_off_screen = true;
		}
	} else {
		if (scrolled_off_screen) {
			fullredraw = true;
		}
	}

	if (fullredraw) {
		xoffset = 0;
		yoffset = 0;
	}

	if (drawpass != DRAW_PASS_FOREGROUND) {
		bool render = fullredraw;
		bool moved = true;
		if (!render) {
			if (IsFirstRender) {
				render = has_selectable_buildings;
			} else if (has_selectable_buildings) {
				render = true;
			} else if (DirtyAreas.Count() == 0) {
				if (IsToRedraw) {
					render = true;
				} else {
					moved = TacticalCoord.X != LastTacticalCoord.X || TacticalCoord.Y != LastTacticalCoord.Y;
				}
			}
			if (!render && moved) {
				render = IsToRedraw || DirtyAreas.Count() != 0 || TacPixelX != LastTacPixelX || TacPixelY != LastTacPixelY;
			}
		}

		if (render) {
			unsigned panwidth = abs(xoffset);
			int width = TacticalDimensions.Width - panwidth;
			unsigned panheight = abs(yoffset);
			int height = TacticalDimensions.Height - panheight;

			Rect sourcerect(TacticalDimensions.X + ((xoffset < 0) ? -xoffset : 0), TacticalDimensions.Y + ((yoffset < 0) ? -yoffset : 0), width, height);
			Rect destrect(TacticalDimensions.X + ((xoffset <= 0) ? 0 : xoffset), TacticalDimensions.Y + ((yoffset <= 0) ? 0 : yoffset), width, height);

			if (xoffset != 0 || yoffset != 0) {
				if (drawpass == DRAW_PASS_PAN || drawpass == DRAW_PASS_FULL) {
					CompositeSurface->Blit_From(destrect, *TileSurface, sourcerect);
				}
				if (drawpass == DRAW_PASS_PAN || drawpass == DRAW_PASS_FULL) {
					DepthBuffer->Pan(-xoffset, -yoffset, 0xFFFF);
				}
				if (drawpass == DRAW_PASS_PAN || drawpass == DRAW_PASS_FULL) {
					AlphaBuffer->Pan(-xoffset, -yoffset, 0x7F);
				}
				if (drawpass == DRAW_PASS_PAN || drawpass == DRAW_PASS_FULL) {
					Surface * oldcomp = CompositeSurface;
					CompositeSurface = TileSurface;
					TileSurface = oldcomp;
					surface = CompositeSurface;
					LogicalSurface = surface;
				}
			} else {
				if (fullredraw && (drawpass == DRAW_PASS_PAN || drawpass == DRAW_PASS_FULL)) {
					DepthBuffer->Fill(0xFFFF);
					AlphaBuffer->Fill(0x7F);
				}
			}

			if (drawpass == DRAW_PASS_PAN) {
				return;
			}

			if (!Debug_Map) {
				Register_Dirty_Buildings(Rect(TacticalRect.X - 64, TacticalRect.Y - 64, TacticalRect.Width + 128, TacticalRect.Height + 128));
			}

			Surface * prevlogical = LogicalSurface;
			LogicalSurface = TileSurface;
			TileSurface->Lock();

			if (drawpass == DRAW_PASS_BACKGROUND || drawpass == DRAW_PASS_FULL) {
				bool scrolled_left = LastTacPixelX > TacPixelX;
				bool scrolled_right = LastTacPixelX < TacPixelX;
				bool scrolled_up = LastTacPixelY > TacPixelY;
				bool scrolled_down = LastTacPixelY < TacPixelY;

				Rect leftstrip(TacticalRect.X, TacticalRect.Y, panwidth, TacticalRect.Height);
				Rect rightstrip(TacticalRect.X + TacticalRect.Width - panwidth, TacticalRect.Y, panwidth, TacticalRect.Height);
				Rect leftclip = Intersect(leftstrip, TacticalRect);
				Rect rightclip = Intersect(rightstrip, TacticalRect);

				Rect topstrip;
				Rect bottomstrip;
				if (scrolled_left) {
					int strip_x = TacticalRect.X + abs(xoffset);
					topstrip = Rect(strip_x, TacticalRect.Y, TacticalRect.Width - panwidth, panheight);
					bottomstrip = Rect(strip_x, TacticalRect.Y + TacticalRect.Height - panheight, TacticalRect.Width - panwidth, panheight);
				} else if (scrolled_right) {
					topstrip = Rect(TacticalRect.X, TacticalRect.Y, TacticalRect.Width - panwidth, panheight);
					bottomstrip = Rect(TacticalRect.X, TacticalRect.Y + TacticalRect.Height - panheight, TacticalRect.Width - panwidth, panheight);
				} else {
					topstrip = Rect(TacticalRect.X, TacticalRect.Y, TacticalRect.Width, panheight);
					bottomstrip = Rect(TacticalRect.X, TacticalRect.Y + TacticalRect.Height - panheight, TacticalRect.Width, panheight);
				}
				Rect topclip = Intersect(topstrip, TacticalRect);
				Rect bottomclip = Intersect(bottomstrip, TacticalRect);

				Point2D offset;
				offset.Y = scrolled_up ? panheight : 0;
				offset.X = scrolled_left ? panwidth : 0;
				Rect bounds(TacticalRect.X + offset.X, TacticalRect.Y + offset.Y, TacticalRect.Width - panwidth, TacticalRect.Height - panheight);


				Rect xpanrect(0, 0, 0, 0);
				Rect ypanrect(0, 0, 0, 0);
				if (scrolled_left) {
					xpanrect = leftclip;
				} else if (scrolled_right) {
					xpanrect = rightclip;
				}
				if (scrolled_up) {
					ypanrect = topclip;
				} else if (scrolled_down) {
					ypanrect = bottomclip;
				}

				Wipe_Depth(fullredraw, xoffset, yoffset, bounds);
				Render_Shroud(xpanrect, ypanrect, bounds, fullredraw);
				Render_Tiles(xpanrect, ypanrect, fullredraw);
				Render_Fogged_Objects(xpanrect, ypanrect, fullredraw);
				Render_Overlays(xpanrect, ypanrect, fullredraw);
				Render_Terrain(xpanrect, ypanrect, fullredraw);
				Render_Tile_Shadows(xpanrect, ypanrect, fullredraw);
				Render_Buildings(xpanrect, ypanrect, fullredraw);

				for (int index = DirtyAreas.Count() - 1; index >= 0; index--) {
					DirtyAreas.Delete_Index(index);
				}

				LogicalSurface->Unlock();
				LogicalSurface = prevlogical;
				CellRedrawCount = 0;
			}
		}
	}

	LastTacticalCoord.X = TacticalCoord.X;
	LastTacticalCoord.Y = TacticalCoord.Y;
	LastTacPixelX = TacPixelX;
	LastTacPixelY = TacPixelY;

	if (drawpass == DRAW_PASS_BACKGROUND || drawpass == DRAW_PASS_FULL) {
		LogicalSurface->Blit_From(TacticalRect, *TileSurface, TacticalRect);
		if (drawpass == DRAW_PASS_BACKGROUND) {
			return;
		}
	}

	if (drawpass == DRAW_PASS_FOREGROUND || drawpass == DRAW_PASS_FULL) {
		int i;

		Add_Buildings_To_Selectable(TacticalRect);
		surface->Lock();
		Surface * savedlogical = LogicalSurface;
		LogicalSurface = surface;
		Draw_Waypoints(false);
		Draw_Rally_Points(false);
		Draw_Placement(false);
		IonBlastClass::Draw_All();
		Draw_Objects(true);
		SpotLightClass::Draw_All();
		LaserDrawClass::Draw_All();
		EBolt::FUN_004C2830();
		LineTrail::Process_All();
		RadBeam::Update_All();
		Draw_Radial_Indicators();
		BeaconManager.Draw(LogicalSurface, TacticalRect);
		Draw_Rubber_Band();
		Draw_Waypoints(true);
		Draw_Rally_Points(true);
		Draw_Placement(true);

		bool planning = FUN_00637AA0();
		if (planning) {
			FUN_0063B0A0();
			FUN_0063B150();
		}

		int count = Technos.Count();
		for (i = 0; i < count; i++) {
			TechnoClass * techno = Technos[i];
			if (techno->House->Is_Player_Control()) {
				if (planning) continue;
				if (techno->IsSelected && TechnoClass::ActionLines) {
					techno->Draw_Action_Line(false, 0);
				}
			} else {
				if (FUN_0043B150(techno) && Is_Foot_Object(techno) && !techno->IsInLimbo) {
					((FootClass *)techno)->FUN_004DC340();
				}
				if (planning) continue;
			}

			if (techno->Strength && techno->CaptureManager && techno->CaptureManager->NeedsToDrawLinks()) {
				techno->CaptureManager->DrawLinks();
			}
			if (techno->Strength && techno->MindControlledBy && techno->MindControlledBy->CaptureManager && techno->MindControlledBy->CaptureManager->NeedsToDrawLinks()) {
				techno->MindControlledBy->CaptureManager->DrawLinks();
			}

			if (techno->Airstrike && techno->Airstrike->Owner == techno && techno->Airstrike->Target) {
				BuildingClass * target = As_Building(techno->Airstrike->Target);
				if (target != NULL) {
					DWORD phase = timeGetTime();
					phase >>= timeshift;
					Coord end = target->Center_Coord();
					double angle = phase;
					end.Z += fastmath::sin(angle) * 15.0;
					end.X += fastmath::cos(angle * 0.37) * 15.0;
					Coord start = techno->Fire_Coord(0, Coord(0, 0, 0));
					techno->FUN_00705860(start, end);
				}
			}
		}

		if (planning) {
			FUN_0063B2F0();
		}

		Draw_Sparkles(TacticalRect, TacticalRect);

		LogicalSurface = savedlogical;
		surface->Unlock();

		int line = 0;
		if (Scen->MissionTimer.Is_Active()) {
			DrawTimer(0, ColorSchemes[PlayerPtr->Scheme], Scen->MissionTimer / 15, Scen->MissionTimerTextCSF, NULL, NULL);
			++line;
		}
		line = Draw_Super_Weapon_Timers(line);
		int houses = Houses.Count();
		for (i = 0; i < houses; i++) {
			int time = Houses[i]->PowerBlackoutTimer;
			if (time > 0) {
#line 452 "D:\\ra2mdpost\\Tactical.CPP"
				DrawTimer(line, ColorSchemes[Houses[i]->Scheme], time / 15, StringTable::LoadString("MSG:BlackoutTimer", NULL, __FILE__, __LINE__), NULL, NULL);
				line++;
			}
		}

		Draw_Screen_Text(ScreenText);

		IsFirstRender = false;
		IsToRedraw = false;
	}
}

BitFont * __fastcall FUN_004A60D0(int flags);
#include "audtimer.h"

// FUNCTION: GAMEMD 0x006D4B50
void Tactical::DrawTimer(int index, ColorScheme * scheme, int time, wchar_t const * text, unsigned __int64 * flashtime, bool * flashstate)
{
	wchar_t buf1[256];
	wchar_t buf2[256];
	wchar_t buf3[256];
	BitFont * font = FUN_004A60D0(0x4618);

	int total_minutes = time / 60;
	int hours = total_minutes / 60;
	int seconds = time % 60;
	int minutes = total_minutes % 60;

	if (hours) {
		swprintf(buf1, L"%s  %d:%02d:%02d", text, hours, minutes, seconds);
		swprintf(buf2, L"%s  ", text);
		swprintf(buf3, L"%d:%02d:%02d", hours, minutes, seconds);
	} else {
		swprintf(buf1, L"%s  %02d:%02d", text, minutes, seconds);
		swprintf(buf2, L"%s  ", text);
		swprintf(buf3, L"%02d:%02d", minutes, seconds);
	}

	int width = 0;
	font->GetTextDimension(buf3, &width, NULL, TacticalRect.Width);

	ColorScheme * flash = scheme;
	if (time == 0 && flashtime && flashstate) {
		if (*flashtime <= AudioGetTime()) {
			*flashtime = AudioGetTime() + 1000;
			*flashstate = !*flashstate;
		}
		if (*flashstate) {
			flash = ColorSchemes[5];
		}
	}

	Point2D pt1(TacticalRect.Width - width - 3, TacticalRect.Height - (font->field_1C + 2) * (index + 1));
	Fancy_Text_Print_Wide(buf2, DSurface::Composite, &DSurface::Composite->Get_Rect(), &pt1, scheme, 0, TextPrintType(0x4618));

	Point2D pt2(TacticalRect.Width - 3, TacticalRect.Height - (font->field_1C + 2) * (index + 1));
	Fancy_Text_Print_Wide(buf3, DSurface::Composite, &DSurface::Composite->Get_Rect(), &pt2, flash, 0, TextPrintType(0x4618));
}

// FUNCTION: GAMEMD 0x006D4DB0
void Tactical::Set_Caption_Text(wchar_t const * text, int frame)
{
	if (!text) {
		Clear_Caption_Text();
	} else {
		wcscpy(ScreenText, text);
	}
	EndGameGraphicsFrame = frame;
}

// FUNCTION: GAMEMD 0x006D4E00
void Tactical::Clear_Caption_Text(void)
{
	EndGameGraphicsFrame = -1;
	ScreenText[0] = L'\0';
}

// FUNCTION: GAMEMD 0x006D4E20
void Tactical::Draw_Screen_Text(wchar_t const * text)
{
	if (Unsorted::ArmageddonMode) {
		return;
	}
	if (text == NULL || wcslen(text) == 0) {
		if (EndGameGraphicsFrame == -1) {
			return;
		}
	}
	if (!DSurface::Composite->Is_Direct_Draw()) {
		return;
	}

	int frame = EndGameGraphicsFrame;
	if (frame != -1 && FileSystem::GRFXTXT_Convert && FileSystem::GRFXTXT_SHP && FileSystem::GRFXTXT_SHP->Get_Count() > frame) {
		Point2D point((TacticalRect.Width - FileSystem::GRFXTXT_SHP->Get_Width()) / 2, (TacticalRect.Height - FileSystem::GRFXTXT_SHP->Get_Height()) / 2);
		Draw_Shape(*DSurface::Composite, *FileSystem::GRFXTXT_Convert, FileSystem::GRFXTXT_SHP, frame, point, TacticalRect);
		return;
	}

	if (text && wcslen(text) > 0) {
		Rect rect = TacticalRect;
		unsigned color = DSurface::Build_Hicolor_Pixel(255, 255, 255);
		BitFont * font = BitFont::Instance;
		int width;
		int height;
		font->GetTextDimension(text, &width, &height, rect.Width);

		int x = rect.X + (rect.Width - width) / 2;
		int y = rect.Y + (rect.Height - height) / 2;
		LTRBStruct bounds = { rect.X, rect.Y, rect.X + rect.Width, rect.Y + rect.Height };
		font->SetClipMode(true);
		font->SetBounds(&bounds);
		font->SetColor(color);
		BitText::Instance->Print(font, DSurface::Composite, text, x, y, 0, 0);
	}
}

// FUNCTION: GAMEMD 0x006D5030
void Tactical::Draw_Placement(bool drawtrans)
{
	Cell start = Cell(0, 0);
	Cell dims;
	if (Map.PendingObject != NULL) {
		Point2D mouse = MouseCursor->Get_Mouse_Point();
		if (!TacticalRect.Is_Point_Within(mouse)) {
			return;
		}

		if (Map.PendingObject->Fetch_RTTI() == RTTI_BUILDINGTYPE && ((BuildingTypeClass const *)Map.PendingObject)->IsGate) {
			dims = Cell(3, 3);
			start = Cell(-1, -1);
		} else {
			dims = Map.Get_Occupy_Dimensions(Map.CursorSize);
		}

		bool all_valid = true;
		for (int cx = start.X; cx < dims.X; cx++) {
			for (int cy = start.Y; cy < dims.Y; cy++) {
				Cell cell = Cell(cx, cy) + Map.ZoneCell + Map.ZoneOffset;
				Coord coord = Coord_Whole(Coord(cell));
				Point2D pixel;
				Coord_To_Pixel(coord, pixel);
				pixel.X = ISO_TILE_PIXEL_W / -2 + pixel.X;
				if (Map.In_Radar(cell)) {
					CellClass * cellptr = &Map[cell];
					all_valid = cellptr->Draw_Placement_Cursor(pixel, TacticalRect, drawtrans) && all_valid;
				}
			}
		}

		RTTIType rtti = Map.PendingObject->Fetch_RTTI();

		if (Unsorted::ArmageddonMode && Map.PendingObjectPtr != NULL) {
			Coord coord = Coord(start + Map.ZoneCell + Map.ZoneOffset, 0);
			if (rtti == RTTI_BUILDINGTYPE) {
				coord = Coord_Whole(coord);
			}
			coord.Z = Map.Get_Height_GL(coord);
			Map.PendingObjectPtr->Set_Coord(coord);
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);
			if (rtti != RTTI_ISOTILETYPE) {
				Map.PendingObjectPtr->Editor_Draw_It(pixel, TacticalRect);
			}
		}

		if (all_valid && Map.PendingObjectPtr != NULL && Map.PendingObjectPtr->Fetch_RTTI() == RTTI_BUILDING) {
			BuildingClass * bptr = (BuildingClass *)Map.PendingObjectPtr;
			if (bptr->Class->IsLaserFencePost) {
				Draw_Fence_Placement(drawtrans, Cell(start.X, start.Y) + Map.ZoneCell + Map.ZoneOffset);
			} else if (bptr->Class->IsFirestormWall) {
				Draw_Firestorm_Wall_Placement(drawtrans, Cell(start.X, start.Y) + Map.ZoneCell + Map.ZoneOffset);
			} else if (bptr->Class->ToOverlay != NULL && bptr->Class->ToOverlay->IsWall) {
				Draw_Wall_Placement(drawtrans, Cell(start.X, start.Y) + Map.ZoneCell + Map.ZoneOffset);
			}
		}
	}

	if (!Unsorted::ArmageddonMode && Map.CurrentBuildingTypeCopy) {
		if (Map.CurrentBuildingTypeCopy->Fetch_RTTI() == RTTI_BUILDINGTYPE && ((BuildingTypeClass const *)Map.CurrentBuildingTypeCopy)->IsGate) {
			dims = Cell(3, 3);
			start = Cell(-1, -1);
		} else {
			dims = Map.Get_Occupy_Dimensions(Map.CurrentFoundationCopy_Data);
		}
		for (int cx = start.X; cx < dims.X; cx++) {
			for (int cy = start.Y; cy < dims.Y; cy++) {
				Cell cell = Cell(cx, cy) + Map.CurrentFoundationCopy_CenterCell + Map.CurrentFoundationCopy_TopLeftOffset;
				Coord coord = Coord_Whole(Coord(cell));
				Point2D pixel;
				Coord_To_Pixel(coord, pixel);
				pixel.X = ISO_TILE_PIXEL_W / -2 + pixel.X;
				if (Map.In_Radar(cell)) {
					CellClass * cellptr = &Map[cell];
					cellptr->Draw_Placement_Cursor(pixel, TacticalRect, drawtrans);
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006D5730
void Tactical::Draw_Fence_Placement(bool drawtrans, Cell cell)
{
	for (int index = 0; index < FACING_COUNT; index += FACING_COUNT / 4) {
		Cell scan = cell;
		int count = 0;
		int range = ((BuildingClass *)Map.PendingObjectPtr)->Class->ThreatRange >> 8;
		if (range <= 0) {
			continue;
		}

		FacingType facing = (FacingType)index;
		BuildingClass * building;
		bool found = false;
		while (true) {
			scan = Adjacent_Cell(scan, facing);
			building = Map[scan].Cell_Building();
			if (building) {
				found = true;
				break;
			}
			CellClass * nearby = &Map[scan];
			if (nearby->Cell_Terrain(false) || nearby->Ramp > 0 || nearby->Passability != PASSABLE_LAND || ++count >= range) {
				break;
			}
		}
		if (found && building->Class->IsLaserFencePost && building->House->Is_Player_Control() && count > 0) {
			int flags = drawtrans ? (SHAPE_ZERO_ALPHA | SHAPE_WIN_REL | SHAPE_CENTER | SHAPE_TRANSLUCENT75)
				: (SHAPE_NONZERO_ALPHA | SHAPE_WIN_REL | SHAPE_CENTER | SHAPE_TRANSLUCENT75);
			Cell drawcell = Adjacent_Cell(cell, facing);
			for (int i = 0; i < count; ++i, drawcell = Adjacent_Cell(drawcell, facing)) {
				int height = (ISO_TILE_PIXEL_H / 2) * Map[drawcell].Height;
				int zheight = (ISO_TILE_PIXEL_H / 2) * Map[drawcell].Height;
				Point2D cursor_offset(ISO_TILE_PIXEL_W / 2, -1 - height);
				int zoff = -2 - zheight;
				Coord coord = Coord_Whole(drawcell.As_Coord());
				Point2D tile_origin;
				Coord_To_Pixel(coord, tile_origin);
				tile_origin.X -= ISO_TILE_PIXEL_W / 2;
				int px = tile_origin.X + cursor_offset.X;
				int py = cursor_offset.Y + tile_origin.Y;
				Point2D point(px, py);
				Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)DisplayClass::PlacementShapes, 0, point,
					TacticalRect, (ShapeFlags_Type)flags, 0, zoff);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006D59D0
void Tactical::Draw_Firestorm_Wall_Placement(bool drawtrans, Cell cell)
{
	for (int index = 0; index < FACING_COUNT; index += FACING_COUNT / 4) {
		Cell scan = cell;
		int count = 0;
		BuildingTypeClass * type = ((BuildingClass *)Map.PendingObjectPtr)->Class;
		int range = type->ThreatRange >> 8;

		FacingType facing = (FacingType)index;
		bool found = false;
		for (; count < range; count++) {
			scan = Adjacent_Cell(scan, facing);
			BuildingClass * building = Map[scan].Cell_Building();
			if (building != NULL && building->Class->IsFirestormWall && building->House->Is_Player_Control()) {
				found = true;
				break;
			}
			if (!Map[scan].Is_Clear_To_Build(type->Speed, type, PlayerPtr)) {
				break;
			}
		}

		if (found && count > 0) {
			int flags = drawtrans ? (SHAPE_ZERO_ALPHA | SHAPE_WIN_REL | SHAPE_CENTER | SHAPE_TRANSLUCENT75)
				: (SHAPE_NONZERO_ALPHA | SHAPE_WIN_REL | SHAPE_CENTER | SHAPE_TRANSLUCENT75);
			Cell drawcell = Adjacent_Cell(cell, facing);
			for (int i = 0; i < count; ++i, drawcell = Adjacent_Cell(drawcell, facing)) {
				int height = (ISO_TILE_PIXEL_H / 2) * Map[drawcell].Height;
				int zheight = (ISO_TILE_PIXEL_H / 2) * Map[drawcell].Height;
				Point2D cursor_offset(ISO_TILE_PIXEL_W / 2, -1 - height);
				int zoff = -2 - zheight;
				Coord coord = Coord_Whole(Coord(drawcell));
				Point2D tile_origin;
				Coord_To_Pixel(coord, tile_origin);
				tile_origin.X -= ISO_TILE_PIXEL_W / 2;
				int px = tile_origin.X + cursor_offset.X;
				int py = cursor_offset.Y + tile_origin.Y;
				Point2D point(px, py);
				Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)DisplayClass::PlacementShapes, 0, point,
					TacticalRect, (ShapeFlags_Type)flags, 0, zoff);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006D5C50
void Tactical::Draw_Wall_Placement(bool drawtrans, Cell cell)
{
	OverlayTypeClass const * to_overlay = ((BuildingClass *)Map.PendingObjectPtr)->Class->ToOverlay;
	if (to_overlay == 0) {
		return;
	}

	for (int index = 0; index < FACING_COUNT; index += FACING_COUNT / 4) {
		FacingType facing = (FacingType)index;
		Cell scan = cell;
		int count = 0;
		BuildingTypeClass * type = ((BuildingClass *)Map.PendingObjectPtr)->Class;
		int range = type->ThreatRange >> 8;
		if (range <= 0) {
			continue;
		}
		bool found = false;
		for (; count < range; count++) {
			scan = Adjacent_Cell(scan, facing);
			CellClass * cellptr = &Map[scan];
			if (cellptr->Overlay != OVERLAY_NONE && to_overlay->HeapID == cellptr->Overlay && PlayerPtr->HeapID == Map[scan].Owner) {
				found = true;
				break;
			}
			if (!Map[scan].Is_Clear_To_Build(type->Speed, type, PlayerPtr)) {
				break;
			}
		}

		if (found && count > 0) {
			int flags = drawtrans ? (SHAPE_ZERO_ALPHA | SHAPE_WIN_REL | SHAPE_CENTER | SHAPE_TRANSLUCENT75)
				: (SHAPE_NONZERO_ALPHA | SHAPE_WIN_REL | SHAPE_CENTER | SHAPE_TRANSLUCENT75);
			Cell drawcell = cell;
			drawcell = Adjacent_Cell(drawcell, facing);
			for (int i = 0; i < count; i++, drawcell = Adjacent_Cell(drawcell, facing)) {
				int height = (ISO_TILE_PIXEL_H / 2) * Map[drawcell].Height;
				int zoff = (ISO_TILE_PIXEL_H / 2) * Map[drawcell].Height;
				Point2D cursor_offset(ISO_TILE_PIXEL_W / 2, -1 - height);
				zoff = -2 - zoff;
				Coord coord = Coord_Whole(Coord(drawcell));
				Point2D tile_origin;
				Coord_To_Pixel(coord, tile_origin);
				tile_origin.X -= ISO_TILE_PIXEL_W / 2;
				Point2D point;
				point.X = tile_origin.X + cursor_offset.X;
				point.Y = tile_origin.Y + cursor_offset.Y;
				Draw_Shape(*LogicalSurface, *NormalDrawer, (ShapeSet const *)DisplayClass::PlacementShapes, 0, point,
					TacticalRect, (ShapeFlags_Type)flags, 0, zoff);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006D5F30
bool Tactical::Blit_Tiles(void)
{
	return(LogicalSurface->Blit_From(TacticalRect, *TileSurface, TacticalRect));
}

// FUNCTION: GAMEMD 0x006D5F60
void Tactical::Set_View_Dimensions(Rect const & dimensions)
{
	TacticalDimensions = dimensions;
	Set_Tactical_Position(DesiredTacticalCoord);
}

// FUNCTION: GAMEMD 0x006D6000
void Tactical::Set_Tactical_Position(Point2D const & point)
{
	Point2D clamped = point;
	Point2D result;
	if (Clamp_To_Tactical_Rect(clamped) && !Unsorted::ArmageddonMode) {
		result = clamped;
	} else {
		result = point;
	}
	TacticalCoord = result;
	DesiredTacticalCoord = result;
	Update_Visible_Cells();
	IsToRedraw = true;
}

static inline Point2D Project_Isometric_Point(Point2D const & iso, Coord const & coord)
{
	Point2D pixel = iso;
	pixel.X /= CELL_LEPTON;
	pixel.Y /= CELL_LEPTON;
	pixel.Y -= Tactical::Z_Lepton_To_Pixel(coord.Z);
	return(pixel);
}

static inline void World_To_View_Pixel(Tactical const & view, Coord const & coord, Point2D & relative)
{
	Point2D pixel = Tactical::Rectangular_To_Isometric(Point2D(coord.X, coord.Y));
	relative = Project_Isometric_Point(pixel, coord);
	relative -= Point2D(view.TacPixelX, view.TacPixelY);
}

// FUNCTION: GAMEMD 0x006D6070
void Tactical::Set_Tactical_Position(Coord const & coord)
{
	Point2D pixel;
	World_To_View_Pixel(*this, coord, pixel);
	pixel += Point2D(TacPixelX, TacPixelY);
	Set_Tactical_Position(pixel);
}

// FUNCTION: GAMEMD 0x006D6170
Point2D Tactical::Get_Tactical_Position(void)
{
	return(TacticalCoord);
}

// FUNCTION: GAMEMD 0x006D6190
Point2D Tactical::Get_Relative_Tactical_Position(void)
{
	Point2D tac_offset = Point2D(TacPixelX, TacPixelY);
	return(TacticalCoord - tac_offset);
}

// FUNCTION: GAMEMD 0x006D61C0
void Tactical::Rectangular_To_Isometric(int xin, int yin, int & xout, int & yout)
{
	xout = xin * 60 / 2;
	yout = xin * 30 / 2;
	xout += yin * 60 / -2;
	yout += yin * 30 / 2;
}

// FUNCTION: GAMEMD 0x006D6220
void Tactical::Isometric_To_Rectangular(int xin, int yin, int & xout, int & yout)
{
	xout = ((60 / 2) * yin + (30 / 2) * xin) / 576 - 65536;
	yout = ((60 / 2) * yin - (30 / 2) * xin) / 576 + 65536;
}

// FUNCTION: GAMEMD 0x006D6280
void Tactical::Cell_To_Rectangular(int xin, int yin, int & xout, int & yout)
{
	int xsh = xin << 8;
	int ysh = yin << 8;
	xout = ((60 / 2) * ysh + (30 / 2) * xsh) / 576 - 65536;
	yout = ((60 / 2) * ysh - (30 / 2) * xsh) / 576 + 65536;
}

// FUNCTION: GAMEMD 0x006D62E0
void Tactical::Lepton_To_Map_Pixel(int xin, int yin, int & xout, int & yout)
{
	Rectangular_To_Isometric(xin, yin, xout, yout);

	xout = xout / 256;
	yout = yout / 256;

	xout += (60 / 2) * 512;
}

// FUNCTION: GAMEMD 0x006D6370
void Tactical::Cell_To_Rectangular_Centered(int xin, int yin, int & xout, int & yout)
{
	static int xoff = -1;
	static int yoff = -1;

	int x, y;
	Cell_To_Rectangular(xin, yin, x, y);

	if (xoff == -1 && yoff == -1) {
		xoff = -65536;
		yoff = 65536;
	}

	x -= xoff;
	y -= yoff;

	xout = x;
	yout = y;
}

// FUNCTION: GAMEMD 0x006D6590
Cell Tactical::Pixel_To_Cell(Point2D const &point)
{
	Point2D lepton = Pixel_To_Lepton(point + Point2D(TacPixelX, TacPixelY) - TacticalRect.Top_Left());

	Cell fallback(lepton.X / CELL_LEPTON_W, lepton.Y / CELL_LEPTON_H);

	// Project the offset within the first cell before scanning the terrain.
	Point2D abspixel;
	Coord_To_Pixel(Coord(lepton.X & (CELL_LEPTON_W - 1), lepton.Y & (CELL_LEPTON_H - 1), 0), abspixel);
	Point2D xy = point - TacticalRect.Top_Left();

	Point2D scan = xy;
	const int scan_height = 12 * (ISO_TILE_PIXEL_H / 2);
	scan.Y += scan_height;

	int count = 0;
	while (count < scan_height) {
		abspixel = scan + Point2D(TacPixelX, TacPixelY);

		Point2D scanlepton = Pixel_To_Lepton(abspixel);
		Cell cell(scanlepton.X / CELL_LEPTON_W, scanlepton.Y / CELL_LEPTON_H);

		CellClass *cellptr = &Map[cell];
		int celly = scan.Y - cellptr->Height * (ISO_TILE_PIXEL_H / 2);

		if (cellptr->IsUnderBridge) {
			CellClass &east = cellptr->Adjacent_Cell(FACING_E);
			CellClass &south = cellptr->Adjacent_Cell(FACING_S);

			bool north_end = (cellptr->IsBridgeEastWest) && !(cellptr->Adjacent_Cell(FACING_N).IsUnderBridge);
			bool west_end = !(cellptr->IsBridgeEastWest) && !(cellptr->Adjacent_Cell(FACING_W).IsUnderBridge);
			bool south_end = (cellptr->IsBridgeEastWest) && !(south.IsUnderBridge);
			bool east_end = !(cellptr->IsBridgeEastWest) && !(east.IsUnderBridge);
			bool east_approach =
				(cellptr->IsBridgeEastWest) && abs(cellptr->Height - east.Height) <= 1 && !(east.IsUnderBridge);
			bool south_approach =
				!(cellptr->IsBridgeEastWest) && abs(cellptr->Height - south.Height) <= 1 && !(south.IsUnderBridge);

			Coord topcoord = Coord(cellptr->CellID) - Coord(CELL_LEPTON_W / 2, CELL_LEPTON_H / 2, 0);
			Point2D top;
			Coord_To_Pixel(topcoord, top);
			top.Y += ISO_TILE_PIXEL_H * cellptr->Height / -2;

			if (top.Y <= xy.Y) {
				if (south_end || south_approach) {
					fallback = cell + Cell(0, 1);
					break;
				}
				if (east_end || east_approach) {
					fallback = cell + Cell(1, 0);
					break;
				}
			}

			if (north_end || west_end) {
				int dx = xy.X - top.X;
				int dy = xy.Y - top.Y;
				if ((north_end && dy - dx / 2 > ISO_TILE_PIXEL_H / 2) ||
					(west_end && dx / 2 + dy > ISO_TILE_PIXEL_H / 2)) {
					celly -= ((cellptr->IsUnderBridge) ? BRIDGE_CELL_HEIGHT * (ISO_TILE_PIXEL_H / 2) : 0);
				}
			} else {
				celly -= ((cellptr->IsUnderBridge) ? BRIDGE_CELL_HEIGHT * (ISO_TILE_PIXEL_H / 2) : 0);
			}
		}

		if (celly <= xy.Y) {
			fallback = cell;
			break;
		}

		scan.Y--;
		count++;
	}

	return fallback;
}

// FUNCTION: GAMEMD 0x006D6A90
int Tactical::Get_Cell_Height(Coord const & coord)
{
	CellClass *cellptr = &Map[coord];
	return(cellptr->Get_Height(coord));
}

// FUNCTION: GAMEMD 0x006D6AD0
int Tactical::Get_Cell_Ramp(Coord const & coord)
{
	return(Map[coord].Ramp);
}

// FUNCTION: GAMEMD 0x006D6AF0
void Tactical::Add_Shadow_Control(ShadowControlClass control)
{
	ShadowControlClass *ctrl = new ShadowControlClass(control);
	ShadowControls.Add(ctrl);
}

// FUNCTION: GAMEMD 0x006D6BB0
CellClass * Tactical::Find_Bridge_Owner_Cell(Cell const & cell)
{
	CellClass * cellptr;
	Cell scan;
	int i;

	// Scan south along the two columns an east-west span could reach this cell from.
	scan = cell + Cell(2, 0);
	for (i = 0; i < 5; ++i) {
		cellptr = &Map[scan];
		if (cellptr->IsBridgeDeck && cellptr->Overlay && cellptr->IsBridgeEastWest) {
			return(cellptr);
		}
		scan.Y++;
	}

	scan = cell + Cell(1, 0);
	for (i = 0; i < 5; ++i) {
		cellptr = &Map[scan];
		if (cellptr->IsBridgeDeck && cellptr->Overlay && cellptr->IsBridgeEastWest) {
			return(cellptr);
		}
		scan.Y++;
	}

	// Then scan east along the two rows a north-south span could reach it from.
	scan = cell + Cell(0, 2);
	for (i = 0; i < 5; ++i) {
		cellptr = &Map[scan];
		if (cellptr->IsBridgeDeck && cellptr->Overlay && !cellptr->IsBridgeEastWest) {
			return(cellptr);
		}
		scan.X++;
	}

	scan = cell + Cell(0, 1);
	for (i = 0; i < 5; ++i) {
		cellptr = &Map[scan];
		if (cellptr->IsBridgeDeck && cellptr->Overlay && !cellptr->IsBridgeEastWest) {
			return(cellptr);
		}
		scan.X++;
	}

	return(NULL);
}

static inline void Draw_Cell_Overlay_Shadow(Tactical & view, CellClass * cellptr, Rect const & cliprect, Coord const & coord)
{
	Point2D pixel;
	view.Coord_To_Pixel(coord, pixel);
	pixel.X -= ISO_TILE_PIXEL_W / 2;
	cellptr->Draw_Overlay_Shadow(pixel, cliprect);
}

// FUNCTION: GAMEMD 0x006D6D10
void Tactical::Draw_Overlays(Rect const & area)
{
	Coord lepton = Coord(Pixel_To_Lepton(area.Top_Left() + Point2D(TacPixelX, TacPixelY) - TacticalRect.Top_Left()), 0);
	if (lepton.Y < 0) {
		lepton.Y = 0;
	}
	if (lepton.X < 0) {
		lepton.X = 0;
	}

	Cell base = Map[lepton].Fetch_CellID();

	int ycount = area.Height / (ISO_TILE_PIXEL_H / 2) + 20;
	int xcount = area.Width / ISO_TILE_PIXEL_W + 4;

	Rect cliprect = Intersect(TacticalRect, area);
	base.X -= 4;
	base.Y -= 2;

	int ix, iy;
	for (iy = ycount + 1; iy >= 0; iy--) {
		Cell step(iy / 2, (iy + 1) / 2);
		Cell cell = base + step;

		for (ix = xcount; ix > 0; ix--) {
			if (Map.In_Radar(cell)) {
				CellClass * cellptr = &Map[cell];
				if (cellptr->Overlay != OVERLAY_NONE) {
					Rect render = cellptr->Overlay_Render_Rect();
					if (Intersect(cliprect, render).Is_Valid()) {
						Point2D pixel;
						Coord coord = Coord_Whole(Coord(cell));
						Coord_To_Pixel(coord, pixel);
						pixel.X -= ISO_TILE_PIXEL_W / 2;
						cellptr->Draw_Overlay(pixel, cliprect);
					}
				}
			}
			++cell.X;
			--cell.Y;
		}
	}

	// Draw shadows after all overlays in the band.
	for (iy = ycount + 1; iy >= 0; iy--) {
		Cell step(iy / 2, (iy + 1) / 2);
		Cell cell = base + step;

		for (ix = xcount; ix > 0; ix--) {
			if (Map.In_Radar(cell)) {
				CellClass * cellptr = &Map[cell];
				if (cellptr->Overlay != OVERLAY_NONE) {
					Rect shadow = cellptr->Overlay_Shadow_Render_Rect();
					if (Intersect(cliprect, shadow).Is_Valid()) {
						Coord center(cell);
						Coord coord = Point3D(center.X / CELL_LEPTON_W * CELL_LEPTON_W,
							center.Y / CELL_LEPTON_H * CELL_LEPTON_H, center.Z);
						Draw_Cell_Overlay_Shadow(*this, cellptr, cliprect, coord);
					}
				}
			}
			++cell.X;
			--cell.Y;
		}
	}
}

// FUNCTION: GAMEMD 0x006D71E0
void Tactical::Draw_Shroud(Rect const & area)
{
	Coord lepton(Pixel_To_Lepton(area.Top_Left() + Point2D(TacPixelX, TacPixelY) - TacticalRect.Top_Left()), 0);
	if (lepton.Y < 0) {
		lepton.Y = 0;
	}
	if (lepton.X < 0) {
		lepton.X = 0;
	}

	Cell base = Map[lepton].Fetch_CellID();

	int ycount = area.Height / (ISO_TILE_PIXEL_H / 2) + 17;
	int xcount = area.Width / ISO_TILE_PIXEL_W + 4;

	base.X -= 2;
	Cell cell = base;

	if (MainWindow != NULL) {
		int ix, iy;
		for (iy = 0; iy < ycount; iy++) {
			Cell step(iy / 2, (iy + 1) / 2);
			cell = base + step;

			for (ix = xcount; ix > 0; ix--) {
				if (Map.In_Radar(cell)) {
					CellClass * cellptr = &Map[cell];

					Coord coord = Coord_Whole(Coord(cell));
					Point2D pixel;
					Coord_To_Pixel(coord, pixel);
					pixel.X += ISO_TILE_PIXEL_W / -2;

					Rect cellrect;
					cellrect.X = pixel.X;
					cellrect.Y = TacticalRect.Y + pixel.Y;
					cellrect.Width = ISO_TILE_PIXEL_W;
					cellrect.Height = ISO_TILE_PIXEL_H;
					Rect inter = Intersect(cellrect, area);
					Rect drawrect = Intersect(TacticalRect, inter);

					if (drawrect.Is_Valid()) {
						cellptr->Draw_Shroud_And_Fog(pixel + TacticalRect.Top_Left(), drawrect);
					}
				}
				cell += Cell(1, -1);
			}
		}
	}

	AlphaShapeClass::Draw_All(area);
}

static inline Point2D Pixel_To_Ground_Point(Matrix3D const & matrix, Point2D const & pixel)
{
	Vector3 ground;
	ground.X = pixel.X;
	ground.Y = pixel.Y;
	ground.Z = 0;
	ground = matrix * ground;
	return(Point2D(ground.X, ground.Y));
}

static inline void Project_Tile_Left(Tactical & view, Coord const & coord, Point2D & pixel)
{
	view.Coord_To_Pixel(coord, pixel);
	pixel.X -= ISO_TILE_PIXEL_W / 2;
}

// FUNCTION: GAMEMD 0x006D7560
void Tactical::Draw_Tiles(Rect const & area, Rect const & cliprect)
{
	Point2D point = Pixel_To_Ground_Point(PixelToCoordMatrix, area.Top_Left() + Point2D(TacPixelX, TacPixelY) - TacticalRect.Top_Left());
	Coord lepton(point.X, point.Y, 0);
	Cell origin(lepton.X / CELL_LEPTON_W, lepton.Y / CELL_LEPTON_H);
	Cell base = origin;

	int ycount = area.Height / (ISO_TILE_PIXEL_H / 2) + 17;
	int xcount = area.Width / ISO_TILE_PIXEL_W + 4;

	base.X -= 2;
	int ix, iy;
	for (iy = 0; iy < ycount; iy++) {
		Cell step(iy / 2, (iy + 1) / 2);
		Cell cell = base + step;

		for (ix = xcount; ix > 0; ix--) {
			if (Map.In_Radar(cell)) {
				CellClass * cellptr = &Map[cell];
				Rect render = cellptr->Cell_Render_Rect();
				Rect inter = Intersect(area, render);
				Point2D pixel;
				Project_Tile_Left(*this, Coord_Whole(Coord(cell)), pixel);
				if (render.Is_Valid() && inter.Is_Valid()) {
					cellptr->Draw_It(pixel, cliprect, 0);
				}
			}
			cell += Cell(1, -1);
		}
	}
}

#include "pixelfx.h"

namespace FPSCounter { extern unsigned CurrentFrameRate; }
namespace Detail { unsigned GetMinFrameRate(void); }

// FUNCTION: GAMEMD 0x006D7840
void Tactical::Draw_Sparkles(Rect const & area, Rect const & cliprect)
{
	static unsigned _lasttime = 0;
	Point2DStruct pixel = {0, 0};

	if (FPSCounter::CurrentFrameRate >= Detail::GetMinFrameRate() && LogicalSurface->Bytes_Per_Pixel() == 2 && Options.DetailLevel != 0) {
		unsigned short * buffer = (unsigned short *)LogicalSurface->Lock();
		if (buffer != NULL) {
			unsigned now = timeGetTime();
			unsigned elapsed = now - _lasttime;
			_lasttime = now;
			if (elapsed > 1000) {
				elapsed = 1000;
			}
			int pitch = LogicalSurface->Stride();

			Point2D lepton = Pixel_To_Lepton(area.Top_Left() + Point2D(TacPixelX, TacPixelY) - TacticalRect.Top_Left());
			Cell base = Cell(lepton.X / CELL_LEPTON_W, lepton.Y / CELL_LEPTON_H);

			int ycount = area.Height / (ISO_TILE_PIXEL_H / 2) + 17;
			int xcount = area.Width / ISO_TILE_PIXEL_W + 4;

			base.X -= 2;
			Cell cell;
			int ix, iy;
			for (iy = 0; iy < ycount; iy++) {
				Cell step(iy / 2, (iy + 1) / 2);
				cell = base + step;

				for (ix = xcount; ix > 0; ix--) {
					if (Map.In_Radar(cell)) {
						CellClass * cellptr = &Map[cell];
						int value = cellptr->Tiberium_Value();
						if (cellptr->IsVisible && !cellptr->Is_Shrouded() && (cellptr->Land_Type() == LAND_WATER || value != 0) && cellptr->Cell_Occupier() == NULL && !cellptr->IsBridgeSurface) {
							PixelFXClass * fx = cellptr->PixelFX;
							int type = (value != 0);
							if (fx == NULL) {
								fx = new PixelFXClass(type);
								cellptr->PixelFX = fx;
							} else {
								if (fx->Phase >= 0x2000) {
									fx->Init(type);
								}
							}
							if (fx != NULL && fx->Expire(elapsed)) {
								Rect render = cellptr->Cell_Render_Rect();
								pixel.X = render.X + render.Width / 2;
								pixel.Y = render.Y + render.Height / 2;
								pixel.X += fx->OffsetX;
								pixel.Y += fx->OffsetY;
								if (cliprect.Is_Point_Within(Point2D(pixel))) {
									fx->Update(elapsed);
									((unsigned short *)((char *)buffer + pixel.Y * pitch))[pixel.X] = DSurface::Build_Hicolor_Pixel(fx->Current[0], fx->Current[1], fx->Current[2]);
								}
							}
						}
					}
					++cell.X;
					--cell.Y;
				}
			}
			LogicalSurface->Unlock();
		}
	}
}

static inline Coord Tile_Center(Cell const & cell)
{
	Coord center;
	center.X = cell.X * CELL_LEPTON_W + CELL_LEPTON_W / 2;
	center.Y = cell.Y * CELL_LEPTON_H + CELL_LEPTON_H / 2;
	center.Z = 0;
	return(center);
}

// FUNCTION: GAMEMD 0x006D7C00
void Tactical::Draw_Tile_Shadows(Rect const & area, Rect const & cliprect)
{
	Coord lepton(Pixel_To_Lepton(area.Top_Left() + Point2D(TacPixelX, TacPixelY) - TacticalRect.Top_Left()), 0);
	Cell base = lepton.As_Cell();
	base.X -= 2;
	Cell cell = base;

	lepton = Coord(Pixel_To_Lepton(area.Top_Left() + Point2D(TacPixelX, TacPixelY) - TacticalRect.Top_Left()), 0);
	base = Map[lepton].Fetch_CellID();
	int ycount = area.Height / (ISO_TILE_PIXEL_H / 2) + 20;
	int xcount = area.Width / ISO_TILE_PIXEL_W + 7;
	base.X -= 2;
	base.Y += 3;

	int ix, iy;
	for (iy = 0; iy < ycount; iy++) {
		Cell step(iy / 2, (iy + 1) / 2);
		cell = base + step;

		for (ix = xcount; ix > 0; ix--) {
			if (Map.In_Radar(cell)) {
				Coord coord = Coord_Whole(Tile_Center(cell));
				Point2D pixel;
				Coord_To_Pixel(coord, pixel);
				pixel.X += ISO_TILE_PIXEL_W / -2;
				Map[cell].Draw_Shadow_Cast(pixel, cliprect);
			}
			++cell.X;
			--cell.Y;
		}
	}
}

static inline void Set_Ground_Position(Coord & coord, Point2D const & point)
{
	coord.X = point.X;
	coord.Y = point.Y;
	coord.Z = 0;
}

// FUNCTION: GAMEMD 0x006D7F20
void Tactical::Draw_Tiles(Cell const & cell, Rect const &)
{
	CellClass * basecell = &Map[cell];

	Point2D screen;
	Coord coord = Coord_Whole(Tile_Center(cell));
	Coord_To_Pixel(coord, screen);
	if (basecell->Height < 2) {
		Point2D pixel;
		pixel.X = screen.X - ISO_TILE_PIXEL_W / 2;
		pixel.Y = screen.Y;
		basecell->Draw_It(pixel, TacticalRect, 0);
	}

	int x = cell.X;
	int y = cell.Y;
	// Scan three cells across each diagonal of the redraw area.
	for (int row = 0; row < 12; ++row) {
		int level = row * 2;
		for (int col = 0; col < 3; col++) {
			int cx = x + ((col + 1) >> 1);
			int cy = y - (col >> 1) + 1;
			if (Map.In_Radar(Cell(cx, cy))) {
				CellClass * cellptr = &Map[Cell(cx, cy)];
				bool draw = false;
				int height;
				if (col != 1) {
					height = cellptr->Height;
					if (height == level + 1) {
						draw = true;
					}
				} else {
					height = cellptr->Height;
					if (height > level && height < level + 4) {
						draw = true;
					}
				}

				if (cellptr->Elevation > 0 && draw == false) {
					int diff = height - level;
					if (col != 1) {
						if (diff < 0 && cellptr->Elevation + diff >= 0) {
							draw = true;
						}
					} else if (diff + 1 <= 0) {
						if (cellptr->Elevation + diff + 1 > 0) {
							draw = true;
						}
					}
				}

				// A level tile can still overlap the redraw area through its extra graphics.
				if (height == level && !draw) {
					int subtile = cellptr->SubTile;
					int ittype = cellptr->ITType;
					if (ittype == ISOTILE_NONE || ittype == ISOTILE_NONE_LEGACY) {
						continue;
					}
					IsometricTileTypeClass * type = IsometricTileTypes[ittype];
					if (type == NULL) {
						continue;
					}
					IsoTileSet const * set = (IsoTileSet const *)type->Get_Image_Data();
					if (set == NULL) {
						continue;
					}
					if (subtile >= set->Tile_Count() - 1) {
						subtile = set->Tile_Count() - 1;
					}
					IsoTileRecord const * record = set->Fetch_Record_Pointer_Unsafe(subtile);
					if (record == NULL) {
						continue;
					}
					if (!record->IsHasExtraData) {
						continue;
					}
					draw = true;
				}
				if (!draw) {
					continue;
				}

				Cell above(cx, cy);
				coord = Coord_Whole(Coord(above));
				Point2D screen;
				Coord_To_Pixel(coord, screen);
				Point2D pixel = screen - Point2D(ISO_TILE_PIXEL_W / 2, 0);
				Map[above].Draw_It(pixel, TacticalRect, 0);
			}
		}
		x++;
		y++;
	}
}

// FUNCTION: GAMEMD 0x006D8260
void Tactical::Draw_Tile_Shadows(int, Rect const & area)
{
	Point2D sample = area.Top_Left() + Point2D(TacPixelX, TacPixelY) - TacticalRect.Top_Left();
	Coord lepton;
	Set_Ground_Position(lepton, Pixel_To_Lepton(sample));
	if (lepton.Y < 0) {
		lepton.X -= lepton.Y;
		lepton.Y = 0;
	}
	if (lepton.X < 0) {
		lepton.Y -= lepton.X;
		lepton.X = 0;
	}

	Cell base = Map[lepton].Fetch_CellID();
	int ycount = area.Height / (ISO_TILE_PIXEL_H / 2) + 20;
	int xcount = area.Width / ISO_TILE_PIXEL_W + 7;
	base.X -= 2;
	base.Y += 3;

	int ix, iy;
	for (iy = 0; iy < ycount; iy++) {
		Cell step(iy / 2, (iy + 1) / 2);
		Cell cell = base + step;

		for (ix = xcount; ix > 0; ix--) {
			if (Map.In_Radar(cell)) {
				Point2D pixel;
				Coord_To_Pixel(Coord_Whole(cell.As_Coord()), pixel);
				pixel.X += ISO_TILE_PIXEL_W / -2;
				Map[cell].Draw_Shadow_Cast(pixel, area);
			}
			++cell.X;
			--cell.Y;
		}
	}
}

// FUNCTION: GAMEMD 0x006D84D0
Point2D Tactical::Clamp_Pixel_To_Tactical(Point2D const & pixel)
{
	Point2D clamped = pixel;
	if (Clamp_To_Tactical_Rect(clamped) && !Debug_Map) {
		return(clamped);
	} else {
		return(pixel);
	}
}

// FUNCTION: GAMEMD 0x006D8530
void Tactical::Scroll_Map(FacingType facing, int distance)
{
	static Point2D _scroll[FACING_COUNT] = 	{
		Point2D(0, -1),
		Point2D(1, -1),
		Point2D(1, 0),
		Point2D(1, 1),
		Point2D(0, 1),
		Point2D(-1, 1),
		Point2D(-1, 0),
		Point2D(-1, -1)
	};

	int & old_x = TacticalCoord.X;
	int & old_y = TacticalCoord.Y;

	int new_x = old_x + distance * _scroll[facing].X;
	int new_y = old_y + distance * _scroll[facing].Y;

	if (old_x != new_x || old_y != new_y) {
		new_x = new_x - old_x;
		new_y = new_y - old_y;
		DesiredTacticalCoord.X += new_x;
		DesiredTacticalCoord.Y += new_y;
	}
}

// SYNTHETIC: GAMEMD 0x006D8630 SYMBOL
// _$E265

// FUNCTION: GAMEMD 0x006D8640
bool Tactical::Clamp_To_Tactical_Rect(Point2D & pixel)
{
	int xmin = TacticalRect.Width / 2 - (60 >> 1) * (Map.PlayRect.Width - 2 * Map.LocalRect.X);
	int xmax = xmin + 60 * Map.LocalRect.Width - TacticalRect.Width;

	int ymin = TacticalRect.Height / 2 + (30 >> 1) * (Map.PlayRect.Width + 2 * Map.LocalRect.Y - 5);
	int ymax = ymin + 30 * (2 * Map.LocalRect.Height + 9) / 2 - TacticalRect.Height;

	bool clamped = false;

	if (pixel.Y < ymin) {
		clamped = true;
		pixel.Y = ymin;
	} else if (pixel.Y > ymax) {
		pixel.Y = ymax;
		clamped = true;
	}

	if (pixel.X < xmin) {
		pixel.X = xmin;
		clamped = true;
	} else if (pixel.X > xmax) {
		pixel.X = xmax;
		clamped = true;
	}

	return(clamped);
}

// FUNCTION: GAMEMD 0x006D8700
int Tactical::Cell_Shadow(Cell const & cell, bool fog)
{
	static char const _shadow[1 << FACING_COUNT]={
		-1,33, 2, 2,34,37, 2, 2,
		 4,26, 6, 6, 4,26, 6, 6,
		35,45,17,17,38,41,17,17,
		 4,26, 6, 6, 4,26, 6, 6,
		 8,21,10,10,27,31,10,10,
		12,23,14,14,12,23,14,14,
		 8,21,10,10,27,31,10,10,
		12,23,14,14,12,23,14,14,

		32,36,25,25,44,40,25,25,
		19,30,20,20,19,30,20,20,
		39,43,29,29,42,46,29,29,
		19,30,20,20,19,30,20,20,
		 8,21,10,10,27,31,10,10,
		12,23,14,14,12,23,14,14,
		 8,21,10,10,27,31,10,10,
		12,23,14,14,12,23,14,14,

		 1, 1, 3, 3,16,16, 3, 3,
		 5, 5, 7, 7, 5, 5, 7, 7,
		24,24,18,18,28,28,18,18,
		 5, 5, 7, 7, 5, 5, 7, 7,
		 9, 9,11,11,22,22,11,11,
		13,13,-2,-2,13,13,-2,-2,
		 9, 9,11,11,22,22,11,11,
		13,13,-2,-2,13,13,-2,-2,

		 1, 1, 3, 3,16,16, 3, 3,
		 5, 5, 7, 7, 5, 5, 7, 7,
		24,24,18,18,28,28,18,18,
		 5, 5, 7, 7, 5, 5, 7, 7,
		 9, 9,11,11,22,22,11,11,
		13,13,-2,-2,13,13,-2,-2,
		 9, 9,11,11,22,22,11,11,
		13,13,-2,-2,13,13,-2,-2
	};

	int index = 0, value = -1;

	CellClass const * cellptr = &Map[cell];

	if (fog) {
		// Presume solid black if that is what is here already.
		if (!cellptr->IsFogVisible && !cellptr->IsFogMapped) value = -2;

		if (cellptr->IsFogMapped) {
			// Index the lookup table by which of the 8 surrounding cells are black; bit 0x80 is
			// directly north and the bits run clockwise from the upper-right corner.
			Cell c;
			c = cell + Cell(-1, -1);
			if (!Map[c].IsFogMapped) index |= 0x40;
			c = cell + Cell(+0, -1);
			if (!Map[c].IsFogMapped) index |= 0x80;
			c = cell + Cell(+1, -1);
			if (!Map[c].IsFogMapped) index |= 0x01;
			c = cell + Cell(-1, +0);
			if (!Map[c].IsFogMapped) index |= 0x20;
			c = cell + Cell(+1, +0);
			if (!Map[c].IsFogMapped) index |= 0x02;
			c = cell + Cell(-1, +1);
			if (!Map[c].IsFogMapped) index |= 0x10;
			c = cell + Cell(+0, +1);
			if (!Map[c].IsFogMapped) index |= 0x08;
			c = cell + Cell(+1, +1);
			if (!Map[c].IsFogMapped) index |= 0x04;

			value = _shadow[index];
		}
	} else {

		// Presume solid black if that is what is here already.
		if (!cellptr->IsVisible && !cellptr->IsMapped) value = -2;

		if (cellptr->IsMapped) {
			// Index the lookup table by which of the 8 surrounding cells are black; bit 0x80 is
			// directly north and the bits run clockwise from the upper-right corner.
			Cell c;
			c = cell + Cell(-1, -1);
			if (!Map[c].IsMapped) index |= 0x40;
			c = cell + Cell(+0, -1);
			if (!Map[c].IsMapped) index |= 0x80;
			c = cell + Cell(+1, -1);
			if (!Map[c].IsMapped) index |= 0x01;
			c = cell + Cell(-1, +0);
			if (!Map[c].IsMapped) index |= 0x20;
			c = cell + Cell(+1, +0);
			if (!Map[c].IsMapped) index |= 0x02;
			c = cell + Cell(-1, +1);
			if (!Map[c].IsMapped) index |= 0x10;
			c = cell + Cell(+0, +1);
			if (!Map[c].IsMapped) index |= 0x08;
			c = cell + Cell(+1, +1);
			if (!Map[c].IsMapped) index |= 0x04;

			value = _shadow[index];
		}
	}
	return(value);
}

// FUNCTION: GAMEMD 0x006D8AE0
bool Tactical::Is_Cell_Visible(Cell const & cell)
{
	Point2D point = Point2D(cell.X, cell.Y);
	if (VisibleCellRect.Is_Point_Within(point)) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006D8B30
void Tactical::Update_Visible_Cells(void)
{
	TacPixelX = TacticalCoord.X;
	TacPixelY = TacticalCoord.Y;
	TacPixelX -= TacticalDimensions.Width / 2;
	TacPixelY -= TacticalDimensions.Height / 2;

	Point2D lepton;
	lepton = Pixel_To_Lepton(Point2D(TacPixelX - ISO_TILE_PIXEL_W, TacPixelY - ISO_TILE_PIXEL_H));

	VisibleCellRect.X = lepton.X / CELL_LEPTON;
	VisibleCellRect.Y = lepton.Y / CELL_LEPTON;
	VisibleCellRect.Width = TacticalDimensions.Width / ISO_TILE_PIXEL_W + 2;
	VisibleCellRect.Height = TacticalDimensions.Height / (ISO_TILE_PIXEL_H / 2) + 4;
}

// FUNCTION: GAMEMD 0x006D8C60
void Tactical::Draw_Render_Hooks(ObjectClass * object, Rect const & cliprect)
{
	Point2D pixel;
	if (TacticalMap->Coord_To_Pixel(object->Center_Coord(), pixel)) {
		object->Draw_Pre_Render(pixel, cliprect);
		object->Draw_Post_Render(pixel, cliprect);
	}
}

// FUNCTION: GAMEMD 0x006D8DB0
void Tactical::Draw_Objects(bool forced)
{
	int width = TacticalRect.Width;
	int pixelx = TacPixelX;
	int pixely = TacPixelY;
	int height = TacticalRect.Height;
	Point2D top = Pixel_To_Lepton(Point2D(pixelx + width / 2, pixely - height));
	Point2D right = Pixel_To_Lepton(Point2D(pixelx + width * 2, pixely + height / 2));
	Point2D left = Pixel_To_Lepton(Point2D(pixelx - width, pixely + height / 2));
	Rect view(top.X, top.Y, (right.X - top.X) * 2, (left.Y - top.Y) * 2);
	Coord position;

	for (int layer = LAYER_FIRST; layer < LAYER_COUNT; layer++) {
		for (int index = 0; index < DisplayClass::Layer[layer].Count(); index++) {
			ObjectClass * obj = DisplayClass::Layer[layer][index];
			obj->IsVisible = false;

			if (Is_Foot_Object(obj)) {
				position = obj->PositionCoord;
				if (view.Is_Point_Within(Point2D(position.X, position.Y))) {
					obj->Destination_Coord();
					if (Scen->Special.IsFogOfWar && Map.IsLocationFogged(position)) {
						continue;
					}
					Point2D pixel;
					if (TacticalMap->Coord_To_Pixel(obj->Center_Coord(), pixel)) {
						obj->IsVisible = true;
						obj->Draw_Pre_Render(pixel, TacticalRect);
						obj->Render(TacticalRect, forced, false);
					}
				}
			} else if (obj->Is_Techno()) {
				position = obj->PositionCoord;
				if (view.Is_Point_Within(Point2D(position.X, position.Y))) {
					obj->IsVisible = true;
					Draw_Render_Hooks(obj, TacticalRect);
					obj->Render(TacticalRect, forced, true);
				}
			} else {
				RTTIType rtti = obj->Fetch_RTTI();
				if (rtti == RTTI_ANIM) {
					position = obj->Center_Coord();
					if (view.Is_Point_Within(Point2D(position.X, position.Y))) {
						AnimClass * anim = (AnimClass *)obj;
						obj->IsVisible = true;
						if (!anim->IsBuildingAnim && anim->Type->ShouldFogRemove && Map.IsLocationFogged(obj->Center_Coord())) {
							continue;
						}
						obj->Render(TacticalRect, forced, false);
					}
				} else if (rtti == RTTI_TERRAIN) {
					if (((TerrainClass *)obj)->Is_Animating()) {
						position = obj->PositionCoord;
						if (view.Is_Point_Within(Point2D(position.X, position.Y))) {
							if (Map.IsLocationFogged(position)) {
								continue;
							}
							obj->IsVisible = true;
							obj->Render(TacticalRect, forced, false);
						}
					}
				} else {
					position = obj->PositionCoord;
					if (view.Is_Point_Within(Point2D(position.X, position.Y))) {
						Point2D pixel;
						if (TacticalMap->Coord_To_Pixel(obj->Center_Coord(), pixel)) {
							obj->IsVisible = true;
							obj->Draw_Pre_Render(pixel, TacticalRect);
							obj->Render(TacticalRect, forced, false);
						}
					}
				}
			}
		}

		if (layer == LAYER_GROUND) {
			for (int bindex = 0; bindex < Buildings.Count(); bindex++) {
				BuildingClass * bptr = Buildings[bindex];
				if (bptr->IsDown && bptr->IsVisible) {
					Point2D pixel;
					if (TacticalMap->Coord_To_Pixel(bptr->Render_Coord(), pixel)) {
						Rect rect = TacticalRect;
						if (rect.X > TacticalRect.X) pixel.X += TacticalRect.X - rect.X;
						if (rect.Y > TacticalRect.Y) pixel.Y += TacticalRect.Y - rect.Y;
						bptr->DrawInfoTipAndSpiedSelection(&pixel, &rect);
					}
				}
			}
		}
	}

	for (int layer2 = LAYER_FIRST; layer2 < LAYER_COUNT; layer2++) {
		int count = DisplayClass::Layer[layer2].Count();
		for (int index2 = 0; index2 < count; index2++) {
			ObjectClass * obj2 = DisplayClass::Layer[layer2][index2];
			if (obj2->IsVisible && obj2 != NULL && obj2->Is_Techno()) {
				if (Is_Foot_Object(obj2)) {
					obj2->Destination_Coord();
					if (MainWindow && !Unsorted::ArmageddonMode && Scen->Special.IsFogOfWar && Map.IsLocationFogged(obj2->PositionCoord)) {
						continue;
					}
				}
				Point2D pixel;
				if (TacticalMap->Coord_To_Pixel(obj2->Center_Coord(), pixel)) {
					obj2->Draw_Post_Render(pixel, TacticalRect);
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006D97D0
void Tactical::Draw_Terrain(bool forced, Rect const & area, Rect const & cliprect)
{
	Rect inter = Intersect(area, cliprect);
	for (int i = DisplayClass::Layer[LAYER_GROUND].Count() - 1; i >= 0; i--) {
		ObjectClass * obj = DisplayClass::Layer[LAYER_GROUND][i];
		if (obj->RTTI == RTTI_TERRAIN && !obj->Is_Inactive() && !((TerrainClass*)obj)->Is_Animating()) {
			Rect render = obj->Get_Render_Rect() + Point2D(TacticalRect.X, TacticalRect.Y);
			if (render.Is_Overlapping(inter)) {
				Rect clip = cliprect;
				obj->Render(clip, forced, false);
				obj->IsToDisplay = false;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006D9910
void Tactical::Draw_Fogged_Objects(Rect const & area)
{
	::Draw_Fogged_Objects(area);
}

// FUNCTION: GAMEMD 0x006D9920
void Tactical::Draw_Buildings(bool forced, Rect const & area, Rect const & cliprect)
{
	Rect inter = Intersect(area, cliprect);
	for (int i = 0; i < DisplayClass::Layer[LAYER_GROUND].Count(); i++) {
		ObjectClass * obj = DisplayClass::Layer[LAYER_GROUND][i];
		if (obj->RTTI == RTTI_BUILDING && (!((BuildingClass*)obj)->IsFogged || Unsorted::ArmageddonMode)) {
			Rect render = obj->Get_Render_Rect() + Point2D(TacticalRect.X, TacticalRect.Y);
			if (render.Is_Overlapping(inter)) {
				Rect clip = cliprect;
				obj->Render(clip, forced, false);
				obj->IsToDisplay = false;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006D9A50
void Tactical::Register_Dirty_Buildings(Rect area)
{
	for (int i = 0; i < DisplayClass::Layer[LAYER_GROUND].Count(); i++) {
		ObjectClass * obj = DisplayClass::Layer[LAYER_GROUND][i];
		if (obj->RTTI == RTTI_BUILDING && obj->IsToDisplay) {
			Rect render = obj->Get_Render_Rect();
			if (area.Is_Overlapping(render + Point2D(TacticalRect.X, TacticalRect.Y))) {
				Register_Dirty_Area(render);
				obj->IsToDisplay = false;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006D9B50
bool Tactical::Contains_Selectable_Buildings(Rect rect)
{
	Point2D top_left;
	Point2D bottom_right;
	top_left.X = rect.X + TacPixelX;
	top_left.Y = rect.Y + TacPixelY;
	bottom_right.X = rect.X + TacPixelX + rect.Width;
	bottom_right.Y = rect.Y + TacPixelY + rect.Height;

	for (int i = 0; i < Buildings.Count(); i++) {
		BuildingClass * bptr = Buildings[i];
		if (bptr->IsActive && bptr->IsToDisplay && bptr->IsDown) {
			Point2D point = Coord_To_Pixel_Absolute(bptr->Render_Coord());
			if (point.X >= top_left.X && point.X <= bottom_right.X && point.Y >= top_left.Y && point.Y <= bottom_right.Y) {
				return(true);
			}
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006D9CE0
void Tactical::Add_Buildings_To_Selectable(Rect rect)
{
	Point2D top_left;
	Point2D bottom_right;
	top_left.X = rect.X + TacPixelX;
	top_left.Y = rect.Y + TacPixelY;
	bottom_right.X = rect.X + TacPixelX + rect.Width;
	bottom_right.Y = rect.Y + TacPixelY + rect.Height;

	for (int i = 0; i < Buildings.Count(); i++) {
		BuildingClass *bptr = Buildings[i];
		if (bptr->IsActive  && bptr->IsDown && !bptr->Class->IsInvisibleInGame) {
			Point2D point = Coord_To_Pixel_Absolute(bptr->PositionCoord);
			if (point.X >= top_left.X && point.X <= bottom_right.X && point.Y >= top_left.Y && point.Y <= bottom_right.Y) {
				Add_To_Selectables(bptr, point - Point2D(TacPixelX, TacPixelY));
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006D9EF0
bool Tactical::Add_To_Selectables(ObjectClass * object, Point2D point)
{
	if (SelectableCount != MAX_SELECTABLE_OBJECTS) {
		if (point.X >= -32 && point.X <= TacticalRect.Width + 32 && point.Y >= -32 && point.Y <= TacticalRect.Height + 32) {
			SelectableObjects[SelectableCount].Object = object;
			SelectableObjects[SelectableCount].Position = point + Point2D(TacPixelX, TacPixelY);
			SelectableCount++;
			return(true);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006D9F80
void Tactical::Start_Rubber_Band(Point2D const & point)
{
	if (RubberBandStart == Point2D(0, 0)) {
		RubberBandStart = point;
		RubberBandEnd = point;
	}
}

// FUNCTION: GAMEMD 0x006D9FC0
void Tactical::Modify_Rubber_Band(Point2D const & point)
{
	if (RubberBandStart != Point2D(0, 0)) {
		RubberBandEnd = point;
	}
}

// FUNCTION: GAMEMD 0x006D9FF0
void Tactical::Select_Rubber_Band(void (*select_callback)(ObjectClass * object))
{
	if (RubberBandStart != Point2D(0, 0)) {

		Point2D start = RubberBandStart;
		Point2D end = RubberBandEnd;

		if (start.X > end.X) {
			swap(start.X, end.X);
		}
		if (start.Y > end.Y) {
			swap(start.Y, end.Y);
		}

		Select_These(Rect(start, end.X - start.X + 1, end.Y - start.Y + 1), select_callback);
		RubberBandStart = Point2D(0, 0);
	}
}

// FUNCTION: GAMEMD 0x006DA080
int Tactical::Rubber_Band_Contains_Selectable(void)
{
	Point2D start = RubberBandStart;
	Point2D end = RubberBandEnd;

	if (start.X > end.X) {
		swap(start.X, end.X);
	}
	if (start.Y > end.Y) {
		swap(start.Y, end.Y);
	}

	Rect rect(start, end.X - start.X + 1, end.Y - start.Y + 1);
	if (rect.Is_Valid()) {
		for (int index = 0; index < SelectableCount; index++) {
			if (SelectableObjects[index].Object != NULL && SelectableObjects[index].Object->IsActive) {
				Point2D pos = SelectableObjects[index].Position - Point2D(TacPixelX, TacPixelY);
				if (rect.Is_Point_Within(pos)) {
					return(true);
				}
			}
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006DA160
void Tactical::End_Rubber_Band(void)
{
	RubberBandStart = Point2D(0, 0);
	RubberBandEnd = Point2D(0, 0);
}

// FUNCTION: GAMEMD 0x006DA180
void Tactical::Draw_Rubber_Band(void)
{
	if (RubberBandStart != Point2D(0, 0)) {

		Point2D start = RubberBandStart;
		Point2D end = RubberBandEnd;

		if (end.X < start.X) {
			swap(start.X, end.X);
		}
		if (end.Y < start.Y) {
			swap(start.Y, end.Y);
		}

		int w = (end.X - start.X) + 1;
		int h = (end.Y - start.Y) + 1;
		int color = NormalDrawer->Convert_Pixel(15);
		Rect rect(start, w, h);
		LogicalSurface->Draw_Rect(TacticalRect, rect, color);
	}
}

// FUNCTION: GAMEMD 0x006DA230
FacingType Tactical::Scroll_Dir(FacingType dir)
{
	static Point2D _scroll[FACING_COUNT] = 	{
		Point2D(0, -1),
		Point2D(1, -1),
		Point2D(1, 0),
		Point2D(1, 1),
		Point2D(0, 1),
		Point2D(-1, 1),
		Point2D(-1, 0),
		Point2D(-1, -1)
	};

	static FacingType _newdir[9] = {
		FACING_NW, FACING_N, FACING_NE,
		FACING_W, FACING_NONE, FACING_E,
		FACING_SW, FACING_S, FACING_SE
	};

	Point2D oldpos = TacticalCoord;
	Point2D newpos = oldpos + _scroll[dir];

	if (newpos != oldpos) {
		Point2D diff = TacticalCoord - Clamp_Pixel_To_Tactical(newpos);
		return(_newdir[(diff.Y + 1) * 3 + diff.X + 1]);
	}
	return(dir);
}

// SYNTHETIC: GAMEMD 0x006DA350 SYMBOL
// _$E267

// FUNCTION: GAMEMD 0x006DA360
Cell Tactical::Clamp_Cursor_To_Tactical(Cell const & cell, Cell const * list)
{
	return(cell);
}

// FUNCTION: GAMEMD 0x006DA370
void Tactical::Noop(int)
{
}

// FUNCTION: GAMEMD 0x006DA380
ObjectClass * Tactical::Get_Selectable_Object(Point2D const & point)
{
	ObjectClass * best = NULL;
	unsigned int bestdist = -1;

	int pixelx = point.X + TacPixelX;
	int pixely = point.Y + TacPixelY;

	for (int index = 0; index < SelectableCount; index++) {
		Selectable & sel = SelectableObjects[index];
		ObjectClass * obj = sel.Object;

		if (obj != NULL) {

			TechnoClass const * tech = Dynamic_Cast<TechnoClass const *>((AbstractClass const *)obj);
			bool pass = false;

			if (tech != NULL) {
				if (obj->IsActive && !tech->IsInLimbo) {
					if (tech->IsOwnedByPlayer || tech->Cloak != CLOAKED || Map[tech->Center_Coord()].Is_Sensed(PlayerPtr->HeapID)) {
						pass = true;
					}
				}
			}

			if (tech == NULL) {
				if (obj->Class_Of() != NULL && obj->Class_Of()->RTTI == RTTI_TERRAINTYPE) {
					TerrainTypeClass * type = (TerrainTypeClass *)obj->Class_Of();
					if (type->IsVeinhole) {
						pass = true;
					}
				}
			}

			if (pass) {
				Point2D pos = sel.Position - Point2D(pixelx, pixely);
				unsigned int dist = int(double(pos.X * pos.X) + double(pos.Y * pos.Y) * 0.5);
				if (dist < bestdist && dist < 200) {
					bestdist = dist;
					best = obj;
				}
			}
		}
	}
	if (best != NULL) {
		return(best);
	}

	return(Map[Cell(Pixel_To_Cell(TacticalRect.Top_Left() + point))].Cell_Occupier());
}

// FUNCTION: GAMEMD 0x006DA560
void Tactical::Detach(AbstractClass const * target, bool all)
{
	for (int index = 0; index < MAX_SELECTABLE_OBJECTS; index++) {
		Selectable & sel = SelectableObjects[index];
		if (sel.Object == (ObjectClass *)target) {
			sel.Object = NULL;
		}
	}

	if (target == DAT_00880978) {
		Map.FUN_004A8D50(NULL);
		DAT_00880978 = NULL;
		DAT_0088097C = 0;
		DAT_00880980 = -1;
	}
}

bool IsTypeSelecting(void);
namespace Game { void __fastcall UICommands_TypeSelect_7327D0(char const * name); }

// FUNCTION: GAMEMD 0x006DA5C0
void Tactical::Select_These(Rect const & rect, void (*select_callback)(ObjectClass * object))
{
	AllowVoice = true;

	if (rect.Is_Valid()) {

		for (int index = 0; index < SelectableCount; index++) {
			ObjectClass * obj = SelectableObjects[index].Object;

			if (obj == NULL || !obj->IsActive) {
				continue;
			}

			Point2D pos = SelectableObjects[index].Position - Point2D(TacPixelX, TacPixelY);

			if (!rect.Is_Point_Within(pos)) {
				continue;
			}

			if (IsTypeSelecting()) {
				Game::UICommands_TypeSelect_7327D0(obj->Class_Of()->IniName);
				continue;
			}

			if (select_callback == NULL) {

				bool force = false;

				if (obj->RTTI == RTTI_BUILDING) {
					BuildingTypeClass * type = ((BuildingClass *)obj)->Class;
					if (type->UndeploysInto && type->IsVehicle()) {
						force = true;
					}
				}

				HouseClass * hptr = obj->Owner_HouseClass();
				if (hptr != NULL && hptr->Is_Player_Control() &&
					obj->CanBeSelected() &&
					(obj->RTTI != RTTI_BUILDING || force)) {
					if (obj->Select()) {
						AllowVoice = false;
					}
				}
			} else {
				select_callback(obj);
			}
		}
	}
	AllowVoice = true;
}

// FUNCTION: GAMEMD 0x006DA740
void __fastcall FUN_006DA740(Tactical * tactical)
{
	while (CurrentObject.Count()) {
		CurrentObject[0]->Unselect();
	}
	SetNavCycleMode(0);
}

// FUNCTION: GAMEMD 0x006DA7D0
void Tactical::Flag_Cell(CellClass & cell)
{
	if (Map.DrawFlags == GS_REDRAW_DIRTY && cell.LastRedrawFrame != Frame && (cell.IsMapped || cell.VisibilityChanged)) {
		cell.LastRedrawFrame = Frame;

		Coord coord = cell.Cell_Coord();

		Coord ground = Coord(coord.X, coord.Y, 0);

		Point2D pixel;
		if (cell.IsMapped && cell.IsVisible) {
			Coord_To_Pixel(ground, pixel);
		} else {
			Coord_To_Pixel(ground, pixel);
		}

		if (pixel.X >= DSurface::ViewBounds.X - 30
			&& pixel.Y >= -30
			&& pixel.X <= DSurface::ViewBounds.X + DSurface::ViewBounds.Width + 30
			&& pixel.Y <= DSurface::ViewBounds.Y + DSurface::ViewBounds.Height + 15) {

			if (CellRedrawCount < 799) {
				CellRedraw[CellRedrawCount] = &cell;
				CellRedrawCount++;
			}
			cell.VisibilityChanged = false;
			IsToRedraw = true;
		}
	}
}

// FUNCTION: GAMEMD 0x006DA980
void Tactical::Reset_Dirty_Rectangles(void)
{
	while (DirtyAreas.Count() > 0) {
		DirtyAreas.Delete_Index(0);
	}
}


// FUNCTION: GAMEMD 0x006DA9D0
void Tactical::Draw_Rally_Points(bool inshroud)
{
	static bool _pattern[16] = {true, true, true, true, true, false, false, false,
								true, true, true, true, true, false, false, false};
	int phase = (0x7FFFFFFF - Frame) % TICKS_PER_SECOND;
	int shadow = DSurface::Build_Hicolor_Pixel(BlackColor);
	for (int index = CurrentObject.Count() - 1; index >= 0; --index) {
		ObjectClass * object = CurrentObject[index];
		if (object->Fetch_RTTI() == RTTI_BUILDING && object->IsActive && object->IsSelected) {
			BuildingClass * building = (BuildingClass *)object;
			if (building->House == PlayerPtr && building->Is_Move_Override() &&
				building->ArchiveTarget != NULL) {
				Coord center = building->Center_Coord();
				Point2D start;
				Coord_To_Pixel(center, start);
				start += Point2D(TacticalRect.X, TacticalRect.Y);
				Coord rally = building->ArchiveTarget->Center_Coord();
				rally.Z = Map.Get_Height_GL(rally);
				if (Map[rally].IsUnderBridge) {
					rally.Z += BRIDGE_LEPTON_HEIGHT;
				}
				Point2D end;
				Coord_To_Pixel(rally, end);
				end += Point2D(TacticalRect.X, TacticalRect.Y);
				Point2D offset(0, 2);
				start += offset;
				end += offset;
				if (Clip_Line_To_Rect(start, end, TacticalRect)) {
					LogicalSurface->Draw_Masked_Dashed_Line(start, end, shadow, _pattern, phase, inshroud);
				}
				RGBClass & rgb = building->House->RemapColorRGB;
				int color = DSurface::Build_Hicolor_Pixel(rgb);
				start.Y--;
				end.Y--;
				if (Clip_Line_To_Rect(start, end, TacticalRect)) {
					LogicalSurface->Draw_Masked_Dashed_Line(start, end, color, _pattern, phase, inshroud);
				}
				start.Y--;
				end.Y--;
				if (Clip_Line_To_Rect(start, end, TacticalRect)) {
					LogicalSurface->Draw_Masked_Dashed_Line(start, end, color, _pattern, phase, inshroud);
				}
			}
		}
	}
}

static bool WaypointLinePattern[16] = {
	true, true, true, true, true, false, false, false,
	true, true, true, true, true, false, false, false
};

// FUNCTION: GAMEMD 0x006DAD60
void Tactical::Draw_Waypoints(bool inshroud)
{
	int phase = (0x7FFFFFFF - Frame) % TICKS_PER_SECOND;
	MouseType cursor = MouseType(60);
	int start = Map.Get_Mouse_Start_Frame(cursor);
	int framecount = Map.Get_Mouse_Frame_Count(cursor);
	int frame = WaypointAnimCounter % framecount + start;

	if (Unsorted::ArmageddonMode) {
		return;
	}

	unsigned short * table = (unsigned short *)MouseDrawer->Get_Translate_Table();
	unsigned short saved_colors[8];
	memcpy(saved_colors, table + 1, sizeof(saved_colors));

	static ShapeSet const * mouseshapes = NULL;
	if (mouseshapes == NULL) {
		mouseshapes = (ShapeSet const *)FileSystem::LoadFile("MOUSE.SHA", false);
	}

	Point2D offset(0, TacticalRect.Y + 1);
	int coloridx = (Scen->Theater != THEATER_SNOW) ? LTGREY : BLACK;

	PathType path = PATH_FIRST;
	do {
		PlayerPtr->Ensure_Path(path);

		int count = PlayerPtr->Paths[path]->Waypoint_Count();
		if (count != 0) {
			Map.Update_Waypoint_Color(path);
		}

		for (int index = 0; index < count; index++) {
			WaypointClass * waypoint = PlayerPtr->Paths[path]->Get_Waypoint(index);

			Point2D pixel;
			bool onscreen = Coord_To_Pixel(waypoint->Location, pixel)
				&& ((inshroud && Map.Is_Shrouded(waypoint->Location))
					|| (!inshroud && !Map.Is_Shrouded(waypoint->Location)));
			pixel.Y += TacticalRect.Y;

			if (onscreen) {
				Draw_Shape(*DSurface::Temp, *MouseDrawer, mouseshapes, frame, pixel - offset,
					TacticalRect, (ShapeFlags_Type)(SHAPE_CENTER | SHAPE_WIN_REL));

				static wchar_t buffer[4];
				swprintf(buffer, L"%d", index);
				Point2D relative = pixel - offset;
				Simple_Text_Print_Wide(buffer, DSurface::Temp, &TacticalRect, &Point2D(relative.X - 1, relative.Y - 25),
					ColorSchemes[coloridx], 0, (TextPrintType)(TPF_CENTER | TPF_EFNT), 1);
			}

			WaypointClass * next = PlayerPtr->Paths[path]->Get_Next_Waypoint(waypoint);
			if (next != NULL) {
				Point2D nextpixel;
				Coord_To_Pixel(next->Location, nextpixel);
				nextpixel.Y += TacticalRect.Y;

				if (Clip_Line_To_Rect(pixel, nextpixel, TacticalRect)) {
					if (path == PlayerPtr->SelectedPath) {
						phase = DSurface::Temp->Draw_Masked_Dashed_Line(pixel, nextpixel,
							MouseDrawer->Convert_Pixel(3), WaypointLinePattern, phase, inshroud);
					} else {
						DSurface::Temp->Draw_Masked_Line(pixel, nextpixel,
							MouseDrawer->Convert_Pixel(3), inshroud);
					}
				}
			}
		}
	} while (++path < PATH_COUNT);

	memcpy(table + 1, saved_colors, sizeof(saved_colors));
}

// FUNCTION: GAMEMD 0x006DB210
void Tactical::Debug_Draw_Occupier_Links(void)
{
	Map.Reset_Iterator();
	CellClass * cellptr = Map.Iterate();
	int ocolor1 = DSurface::Build_Hicolor_Pixel(255, 255, 0);
	int lcolor = DSurface::Build_Hicolor_Pixel(255, 0, 255);
	int ocolor2 = DSurface::Build_Hicolor_Pixel(0, 255, 255);
	while (cellptr != NULL) {
		ObjectClass * object;

		object = cellptr->Cell_Occupier(false);
		if (object != NULL) {
			Coord coord1 = cellptr->Cell_Coord();
			Point2D start;
			Coord_To_Pixel(coord1, start);
			Coord coord2 = object->Center_Coord();
			Point2D end;
			Coord_To_Pixel(coord2, end);
			Rect rect(start.X - 1, start.Y - 1, 3, 3);
			DSurface::Temp->Fill_Rect(DSurface::ViewBounds, rect, ocolor1);
			DSurface::Temp->Draw_Line(DSurface::ViewBounds, start, end, ocolor1);
		}

		object = cellptr->Cell_Occupier(true);
		if (object != NULL) {
			Coord coord1 = cellptr->Cell_Coord();
			Point2D start;
			Coord_To_Pixel(coord1, start);
			start += Point2D(0, -60);
			Coord coord2 = object->Center_Coord();
			Point2D end;
			Coord_To_Pixel(coord2, end);
			Rect rect(start.X - 1, start.Y - 1, 3, 3);
			DSurface::Temp->Fill_Rect(DSurface::ViewBounds, rect, ocolor2);
			DSurface::Temp->Draw_Line(DSurface::ViewBounds, start, end, ocolor2);
		}
		cellptr = Map.Iterate();
	}

	for (int i = Objects.Count() - 1; i >= 0; i--) {
		ObjectClass * object = Objects[i];
		if (object->Next != NULL) {
			Coord coord1 = object->Center_Coord();
			Point2D start;
			Coord_To_Pixel(coord1, start);
			Coord coord2 = object->Next->Center_Coord();
			Point2D end;
			Coord_To_Pixel(coord2, end);
			DSurface::Temp->Draw_Line(DSurface::ViewBounds, start, end, lcolor);
		}
	}
}

// FUNCTION: GAMEMD 0x006DB620
void Tactical::Debug_Draw_Occupation_Flags(void)
{
	Map.Reset_Iterator();
	CellClass *cellptr = Map.Iterate();
	int color = DSurface::Build_Hicolor_Pixel(255, 255, 0);
	while (cellptr != NULL) {
		Rect render = cellptr->Cell_Render_Rect();
		Rect inter = Intersect(render, TacticalRect);
		if (inter.Is_Valid()) {
			Coord coord = cellptr->Cell_Coord();
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);
			Rect rect;
			rect = Rect(pixel.X - 2, TacticalRect.Y + pixel.Y - 2, 4, 4);

			// Mark ground occupancy.
			if (cellptr->Flag.Occupy.NE) {
				LogicalSurface->Fill_Rect(rect + Point2D(10, 0), color);
			}
			if (cellptr->Flag.Occupy.SE) {
				LogicalSurface->Fill_Rect(rect + Point2D(0, 6), color);
			}
			if (cellptr->Flag.Occupy.SW) {
				LogicalSurface->Fill_Rect(rect + Point2D(-10, 0), color);
			}
			if (cellptr->Flag.Occupy.Building || cellptr->Flag.Occupy.Monolith || cellptr->Flag.Occupy.Vehicle) {
				LogicalSurface->Fill_Rect(rect, color);
			}

			// Mark bridge occupancy above ground.
			if (cellptr->BridgeFlag.Occupy.NE) {
				LogicalSurface->Fill_Rect(rect + Point2D(10, -60), color);
			}
			if (cellptr->BridgeFlag.Occupy.SE) {
				LogicalSurface->Fill_Rect(rect + Point2D(0, -66), color);
			}
			if (cellptr->BridgeFlag.Occupy.SW) {
				LogicalSurface->Fill_Rect(rect + Point2D(-10, -60), color);
			}
			if (cellptr->BridgeFlag.Occupy.Building || cellptr->BridgeFlag.Occupy.Monolith || cellptr->BridgeFlag.Occupy.Vehicle) {
				LogicalSurface->Fill_Rect(rect + Point2D(0, -60), color);
			}
		}
		cellptr = Map.Iterate();
	}
}

// FUNCTION: GAMEMD 0x006DBB60
bool Tactical::Draw_3D_Line(Coord const & coord1, Coord const & coord2, int color, bool write_depth)
{
	Point2D start;
	Coord_To_Pixel(coord1, start);
	Point2D end;
	Coord_To_Pixel(coord2, end);

	DSurface::Temp->Draw_Depth_Shaded_Line(DSurface::ViewBounds, start, end, color,
		14 - Z_Lepton_To_Pixel(coord1.Z), 14 - Z_Lepton_To_Pixel(coord2.Z), write_depth);
	return(true);
}

// FUNCTION: GAMEMD 0x006DBCE0
HRESULT STDMETHODCALLTYPE Tactical::GetClassID(CLSID * retval)
{
	if (retval == NULL) return(E_POINTER);
	*retval = CLSID_TacticalMapClass;
	return(S_OK);
}

// FUNCTION: GAMEMD 0x006DBD20
HRESULT STDMETHODCALLTYPE Tactical::Load(IStream * stream)
{
	HRESULT result = BASECLASS::Load(stream);
	if (SUCCEEDED(result)) {
		new (this) Tactical(NoInitClass());

		SelectableCount = 0;
		for (int i = 0; i < CellRedrawCount; i++) {
			Swizzle_Pointer(&CellRedraw[i]);
		}

		Set_Tactical_Position(TacticalCoord);
		result = S_OK;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x006DBE00
HRESULT STDMETHODCALLTYPE Tactical::Save(IStream * stream, BOOL cleardirty)
{
	HRESULT result = BASECLASS::Save(stream, cleardirty);
	if (SUCCEEDED(result)) {
		result = S_OK;
	}
	return(result);
}

extern int CurrentSWType;

// FUNCTION: GAMEMD 0x006DBE20
void Tactical::Draw_Radial_Indicators(void)
{
	int count = CurrentObject.Count();
	for (int i = 0; i < count; ++i) {
		ObjectClass * object = CurrentObject[i];
		if (object->Class_Of() && object->Class_Of()->IsHasRadialIndicator) {
			object->Draw_Radial_Indicator(1);
		}
	}
	if (!Options.ActionLines) return;
	BuildingClass * pending = (BuildingClass *)Map.PendingObjectPtr;
	if (pending && pending->Fetch_RTTI() == RTTI_BUILDING) {
		if (pending->GetRadialIndicatorRange() > 0) {
			Cell zone = Map.ZoneCell;
			Coord center = Map[zone].Cell_Coord();
			static RGBClass black(0, 0, 0);
			static int pulse = 0;
			static int direction = 1;
			pulse += direction * 10;
			if (pulse >= 100) direction = -1;
			else if (pulse <= 0) direction = 1;
			RGBClass color = pending->House->RemapColorRGB;
			color.Adjust(pulse, black);
			int range = pending->GetRadialIndicatorRange();
			DrawRadialIndicator(center, color, (float)range, false, true, false, true);
			int nearest = INT_MAX;
			int buildings = PlayerPtr->Buildings.Count();
			for (int j = 0; j < buildings; ++j) {
				BuildingClass * building = PlayerPtr->Buildings[j];
				if (building && building->IsActive && building != pending && building->Class == pending->Class) {
					Cell zone = Map.ZoneCell;
					int distance = zone.Distance_To(building->Center_Coord().As_Cell());
					if (distance <= range * 2 && distance < nearest) nearest = distance;
				}
			}
			for (int k = 0; k < buildings; ++k) {
				BuildingClass * building = PlayerPtr->Buildings[k];
				if (building && building->IsActive && building != pending && building->Class == pending->Class) {
					Cell zone = Map.ZoneCell;
					int distance = zone.Distance_To(building->Center_Coord().As_Cell());
					if (distance == nearest) building->Draw_Radial_Indicator(0);
				}
			}
		}
	} else if (CurrentSWType != -1) {
		SuperWeaponTypeClass * type = SuperWeaponTypes[CurrentSWType];
		float range = type->Range;
		if (range > 0) {
			Cell zone = Map.ZoneCell;
			Coord position = Map[zone].Cell_Coord();
			Coord center(position.X + (2 - CELL_LEPTON_W / 2), position.Y + (2 - CELL_LEPTON_H / 2), position.Z);
			static RGBClass black(0, 0, 0);
			static int pulse = 0;
			static int direction = 1;
			pulse += direction * 10;
			if (pulse >= 100) direction = -1;
			else if (pulse <= 0) direction = 1;
			int shade = pulse;
			int step = direction;
			RGBClass color = Houses[PlayerPtr->HeapID]->RemapColorRGB;
			RGBClass faded;
			if (type->LineMultiplier > 0) {
				for (int line = 0; line <= type->LineMultiplier * range; ++line) {
					faded = color;
					shade += step * 10;
					if (shade >= 100) step = -1;
					else if (shade <= 0) step = 1;
					faded.Adjust(shade, black);
					DrawRadialIndicator(center, faded, (float)line / type->LineMultiplier, false, true, false, false);
				}
			} else {
				color.Adjust(shade, black);
				DrawRadialIndicator(center, color, range, false, true, false, true);
			}
		}
	}
}


// SYNTHETIC: GAMEMD 0x006DC400 SYMBOL
// _$E270

// SYNTHETIC: GAMEMD 0x006DC410 SYMBOL
// _$E269

// FUNCTION: GAMEMD 0x006DC420
int Tactical::Selectable_Count(void)
{
	return(SelectableCount);
}

// FUNCTION: GAMEMD 0x006DC430
ObjectClass * Tactical::Selectable_Object(int index)
{
	return(SelectableObjects[index].Object);
}

// FUNCTION: GAMEMD 0x006DC450
// Tactical::Fetch_RTTI

// FUNCTION: GAMEMD 0x006DC460
// Tactical::Fetch_Object_Size

// SYNTHETIC: GAMEMD 0x006DC470
// ??_GTactical@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x006DC4C0
// ??Z?$TPoint2D@H@@QAEABV0@ABV0@@Z
template class TPoint2D<int>;

// TEMPLATE: GAMEMD 0x006DC4E0
// ?Clear@?$DynamicVectorClass@UDirtyAreaStruct@@@@UAEXXZ
template class DynamicVectorClass<DirtyAreaStruct>;

// TEMPLATE: GAMEMD 0x006DC510
// ?ID@?$DynamicVectorClass@UDirtyAreaStruct@@@@UAEHPBUDirtyAreaStruct@@@Z

// TEMPLATE: GAMEMD 0x006DC540
// ?GetItem@?$VectorClass@UDirtyAreaStruct@@@@UBE?AUDirtyAreaStruct@@H@Z

// TEMPLATE: GAMEMD 0x006DC580
// ?Clear@?$DynamicVectorClass@PAVShadowControlClass@@@@UAEXXZ
template class DynamicVectorClass<ShadowControlClass *>;

// TEMPLATE: GAMEMD 0x006DC5B0
// ?ID@?$DynamicVectorClass@PAVShadowControlClass@@@@UAEHPBQAVShadowControlClass@@@Z

// TEMPLATE: GAMEMD 0x006DC5D0
// ?GetItem@?$VectorClass@PAVShadowControlClass@@@@UBEPAVShadowControlClass@@H@Z

// TEMPLATE: GAMEMD 0x006DC5E0
// ??8?$VectorClass@UDirtyAreaStruct@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x006DC660
// ?Resize@?$VectorClass@UDirtyAreaStruct@@@@UAE_NHPBUDirtyAreaStruct@@@Z
template class VectorClass<DirtyAreaStruct>;

// TEMPLATE: GAMEMD 0x006DC780
// ?Clear@?$VectorClass@UDirtyAreaStruct@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x006DC7B0
// ?ID@?$VectorClass@UDirtyAreaStruct@@@@UAEHABUDirtyAreaStruct@@@Z

// TEMPLATE: GAMEMD 0x006DC820
// ?ID@?$VectorClass@UDirtyAreaStruct@@@@UAEHPBUDirtyAreaStruct@@@Z

// TEMPLATE: GAMEMD 0x006DC850
// ?Resize@?$DynamicVectorClass@UDirtyAreaStruct@@@@UAE_NHPBUDirtyAreaStruct@@@Z

// TEMPLATE: GAMEMD 0x006DC970
// ?ID@?$DynamicVectorClass@UDirtyAreaStruct@@@@UAEHABUDirtyAreaStruct@@@Z

// TEMPLATE: GAMEMD 0x006DC9D0
// ??8?$VectorClass@PAVShadowControlClass@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x006DCA10
// ?Resize@?$VectorClass@PAVShadowControlClass@@@@UAE_NHPBQAVShadowControlClass@@@Z

// TEMPLATE: GAMEMD 0x006DCAC0
// ?Clear@?$VectorClass@PAVShadowControlClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x006DCAF0
// ?ID@?$VectorClass@PAVShadowControlClass@@@@UAEHABQAVShadowControlClass@@@Z

// TEMPLATE: GAMEMD 0x006DCB30
// ?ID@?$VectorClass@PAVShadowControlClass@@@@UAEHPBQAVShadowControlClass@@@Z

// TEMPLATE: GAMEMD 0x006DCB50
// ?Resize@?$DynamicVectorClass@PAVShadowControlClass@@@@UAE_NHPBQAVShadowControlClass@@@Z

// TEMPLATE: GAMEMD 0x006DCC00
// ?ID@?$DynamicVectorClass@PAVShadowControlClass@@@@UAEHABQAVShadowControlClass@@@Z
template class VectorClass<ShadowControlClass *>;

// SYNTHETIC: GAMEMD 0x006DCC30
// ??_G?$VectorClass@UDirtyAreaStruct@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x006DCC80
// ??_G?$DynamicVectorClass@UDirtyAreaStruct@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x006DCCD0
// ??_G?$VectorClass@PAVShadowControlClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x006DCD20
// ??_G?$DynamicVectorClass@PAVShadowControlClass@@@@UAEPAXI@Z
Rect TacticalDimensions(0,0,0,0);


// FUNCTION: GAMEMD 0x006DA770
bool __fastcall FUN_006DA770(void)
{
	if (CurrentObject.Count() == 1) {
		ObjectClass * object = CurrentObject[0];
		if (object->Owner_HouseClass() != NULL) {
			if (Session.Type == GAME_NORMAL) {
				if (!object->Owner_HouseClass()->IsPlayerControl) {
					object->Unselect();
					return true;
				}
			} else {
				if (!object->Owner_HouseClass()->Is_Player_Control()) {
					object->Unselect();
					return true;
				}
			}
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x006D6410
Cell Tactical::Coord_To_Cell(Coord const & coord)
{
	Cell cell = coord.As_Cell();
	Coord center(cell);

	bool isbridge = Map[cell].IsBridgeSurface;
	int baseheight = Map[cell].Height;

	Coord origin;
	Set_Ground_Position(origin, Point2D(center.X + CELL_LEPTON_W * 6, center.Y + CELL_LEPTON_H * 6));
	Coord scan = origin;

	Cell scancell = cell;
	while (true) {
		scan -= Coord(8, 8, 0);
		scancell = scan;

		CellClass *cellptr = &Map[scancell];
		int heightdiff = cellptr->Height - baseheight;
		if (isbridge) {
			heightdiff += BRIDGE_CELL_HEIGHT * cellptr->IsUnderBridge;
		}

		Cell projected = Coord(scan - Coord(heightdiff * (CELL_LEPTON_H / 2), heightdiff * (CELL_LEPTON_H / 2)));
		if (projected.X <= cell.X && projected.Y <= cell.Y) {
			return(scancell);
		}
		if (scancell == cell) {
			return(cell);
		}
	}
}

// FUNCTION: GAMEMD 0x006D3040
void Tactical::Render_Tile_Shadows(Rect const & xpanrect, Rect const & ypanrect, bool fullredraw)
{
	// Redraw the view or the strips exposed by panning.
	if (fullredraw) {
		Draw_Tile_Shadows(TacticalRect, TacticalRect);
	} else {
		if (xpanrect.Is_Valid()) {
			Draw_Tile_Shadows(xpanrect, xpanrect);
		}
		if (ypanrect.Is_Valid()) {
			Draw_Tile_Shadows(ypanrect, ypanrect);
		}
	}

	// Refresh cells flagged for redraw.
	if (CellRedrawCount > 0 && !fullredraw) {
		for (int i = 0; i < CellRedrawCount; i++) {
			Coord coord = Coord_Whole(Coord(CellRedraw[i]->Fetch_CellID()));
			Point2D pixel;
			Coord_To_Pixel(coord, pixel);

			Rect rect;
			(Point2D &)rect = Point2D(pixel.X - ISO_TILE_PIXEL_W / 2, pixel.Y);
			((Point2D *)&rect)[1] = Point2D(ISO_TILE_PIXEL_W, ISO_TILE_PIXEL_H);
			rect.Y += TacticalRect.Y;

			Rect inter = Intersect(TacticalRect, rect);

			if (inter.Is_Valid()) {
				Draw_Tile_Shadows(inter, inter);
			}
		}
	}

	// Refresh registered dirty areas.
	if (DirtyAreas.Count()) {
		for (int j = DirtyAreas.Count() - 1; j >= 0; j--) {
			Rect redraw = DirtyAreas[j].Area;
			redraw.Y += TacticalRect.Y;
			redraw = Intersect(TacticalRect, redraw);

			if (redraw.Is_Valid()) {
				Draw_Tile_Shadows(redraw, redraw);
			}
		}
	}
}


#include "super.h"

static inline int Draw_Super_Weapon_Timers(int index)
{
	int supers = ShowTimers.Count();
	for (int s = 0; s < supers; s++) {
		bool suspended = ShowTimers[s]->IsSuspended;
		if (!suspended || Session.Type != GAME_NORMAL || ShowTimers[s]->Control != ShowTimers[s]->GetRechargeTime()) {
			Tactical::DrawTimer(index, ColorSchemes[ShowTimers[s]->House->Scheme], ShowTimers[s]->Control / 15, ShowTimers[s]->Class->UIName, &ShowTimers[s]->BlinkTimer, &ShowTimers[s]->BlinkState);
			index++;
		}
	}
	return(index);
}
