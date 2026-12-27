// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "multiplayer.h"
#include "radar.h"
#include "_convert.h"
#include "_keyboar.h"
#include "_map.h"
#include "_mixfile.h"
#include "_rect.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "bsurface.h"
#include "builtype.h"
#include "cell.h"
#include "convert.h"
#include "dbgprint.h"
#include "dialog.h"
#include "draw.h"
#include "dsaudio.h"
#include "dsurface.h"
#include "goptions.h"
#include "houstype.h"
#include "house.h"
#include "incdec.h"
#include "infantry.h"
#include "infatype.h"
#include "init.h"
#include "language\language.h"
#include "lightcon.h"
#include "mixfile.h"
#include "movies.h"
#include "revent.h"
#include "rules.h"
#include "shapebtn.h"
#include "scheme.h"
#include "tactical.h"
#include "voc.h"
#include "vox.h"
#include "zbuffer.h"
#include "vqa.h"
#include "beacon.h"
#include "fastmath.h"
#include "coord.h"
#include "geometry.h"
#include "ra2enums.h"
#include "audattr.h"

// Button numbers beside the radar.
#define BUTTON_BRIEFING	242
#define BUTTON_OPTIONS	243

// Steps between a briefing announcement and its movie.
enum {
	TRANSMISSION_ANNOUNCE,
	TRANSMISSION_SPEAKING,
	TRANSMISSION_FADING
};

// SYNTHETIC: GAMEMD 0x00652660 SYMBOL
// _$E2
extern ObjectClass * __fastcall Best_Selected_Object(Cell const * cell, ObjectClass const * target);
extern bool __fastcall Planning_Active();
extern int __fastcall Planning_Selection_Kind();

extern BeaconManagerClass BeaconManager;
extern HouseClass * PlayerPtr;
inline bool RadarTrackingStruct::Use_Head(void) const { return(Object->House == PlayerPtr); }
void __fastcall Set_Frame_Rate_Limit(int value);

// SYNTHETIC: GAMEMD 0x00652680 SYMBOL
// _$E9
// SYNTHETIC: GAMEMD 0x006526B0 SYMBOL
// _$E12
// SYNTHETIC: GAMEMD 0x006526D0 SYMBOL
// _$E15
// SYNTHETIC: GAMEMD 0x006526F0 SYMBOL
// _$E18
// SYNTHETIC: GAMEMD 0x00652710 SYMBOL
// _$E21
// SYNTHETIC: GAMEMD 0x00652730 SYMBOL
// _$E24
// SYNTHETIC: GAMEMD 0x00652750 SYMBOL
// _$E27
// SYNTHETIC: GAMEMD 0x00652790 SYMBOL
// _$E30
// SYNTHETIC: GAMEMD 0x006527C0 SYMBOL
// _$E33
// SYNTHETIC: GAMEMD 0x006527F0 SYMBOL
// _$E36
// SYNTHETIC: GAMEMD 0x00652820 SYMBOL
// _$E39
// SYNTHETIC: GAMEMD 0x00652830 SYMBOL
// _$E42
// SYNTHETIC: GAMEMD 0x00652850 SYMBOL
// _$E45

// SYNTHETIC: GAMEMD 0x00652870 SYMBOL
// _$E150
// SYNTHETIC: GAMEMD 0x006528A0 SYMBOL
// _$E147
RadarClass::RTacticalClass RadarClass::RadarButton;

struct RadarStatics {
	static ShapeButtonClass BriefingButton;
	static ShapeButtonClass OptionsButton;
};

// SYNTHETIC: GAMEMD 0x006528C0 SYMBOL
// _$E155
Rect BriefingButtonRect;

// SYNTHETIC: GAMEMD 0x006528D0 SYMBOL
// _$E160
// SYNTHETIC: GAMEMD 0x006528F0 SYMBOL
// _$E158
ShapeButtonClass RadarStatics::BriefingButton;

// SYNTHETIC: GAMEMD 0x00652910 SYMBOL
// _$E163
Rect OptionsButtonRect;

// SYNTHETIC: GAMEMD 0x00652920 SYMBOL
// _$E168
// SYNTHETIC: GAMEMD 0x00652940 SYMBOL
// _$E166
ShapeButtonClass RadarStatics::OptionsButton;

VoxType __fastcall Vox_From_Name(char const * name);

// FUNCTION: GAMEMD 0x00652960
RadarClass::RadarClass(void) :
	RadY(0),
	RadWidth(0),
	RadHeight(0),
	RadOffX(0),
	RadOffY(0),
	RadIWidth(0),
	RadIHeight(0),
	RadPWidth(0),
	LastDrawRect(RECT_NONE),
	RadarSurface(0),
	BackgroundSurface(0),
	BackgroundColors(NULL),
	RadarCellWidth(0),
	RadarCellHeight(0),
	CellRedrawRect(0,0,0,0),
	RadarTrackingTable(0),
	PixelFlags(0),
	ZoomFactor(0),
	RadarScale(1),
	RadarX(0),
	field_149C(0),
	RadarY(0),
	RadarRect(RECT_NONE),
	RadarState(0),
	RadarMode(0),
	SuspendedRadarMode(0),
	IsScenarioHeld(false),
	IsMoviePlaying(false),
	TransmissionVox(VOX_NONE),
	DoesRadarExist(false),
	IsToRedraw(0),
	FullRedraw(0),
	RadarViewRect(RECT_NONE),
	RadarAnimFrame(0)
{
	Init_Radar();
	PixelStack.Set_Growth_Step(500);
	MovieSound.Init();
}

// FUNCTION: GAMEMD 0x00652C00
RadarClass::~RadarClass(void)
{
	MovieSound.ReleaseSound();
	Clear_Radar();
}

// FUNCTION: GAMEMD 0x00652CD0
void RadarClass::Queue_Next_Movie(void)
{
	RadarState = RSTATE_NEXT_MOVIE;
	RadarAnimFrame = RADAR_ACTIVATED_FRAME;
}

#include "multiplayer.h"
#include "session.h"
#include "tooltip.h"
#undef LoadString
#include "stringtable.h"

extern const int SidebarWidth;
class SHPStruct;
extern SHPStruct * RadarAnimShape;
char const * BriefingButtonShapeName = "DIPLOBTN.SHP";
char const * OptionsButtonShapeName = "OPTBTN.SHP";
void * BriefingButtonShape = NULL;
void * OptionsButtonShape = NULL;
bool IsBriefingButtonShapeLoaded;
bool IsOptionsButtonShapeLoaded;

#include "movies.h"
#include "chronoscreen.h"
void __fastcall Remove_Speech_Hold(void);

ConvertClass * __fastcall Get_Radar_Converter(void);

#include "msanim.h"

struct FileSystem {
	static void * __fastcall LoadWholeFileEx(char const * name, bool & allocated);
};

#include "_tooltip.h"
#include "cctooltip.h"
#include "ownrdraw.h"
#include "voxtype.hh"
#include "resources/resource_ids.h"
#include "wolopt.h"

extern RGBClass TooltipColor;

// FUNCTION: GAMEMD 0x00652CF0
void RadarClass::One_Time(void)
{
	DebugString("RadarClass::One_Time()\n");
	RadX = 0;
	RadY = 16;
	RadWidth = 48;
	RadIHeight = 140;
	RadPWidth = 108;
	RadOffY = 140;
	RadIWidth = 108;
	RadOffX = 49;

	BASECLASS::One_Time();

	RadarButton.Y = RadOffX;
	RadarButton.Width = RadIHeight;
	RadarButton.Height = RadPWidth;
	RadarButton.Set_Flags(GadgetClass::LEFTPRESS | GadgetClass::LEFTHELD | GadgetClass::LEFTRELEASE
		| GadgetClass::LEFTUP | GadgetClass::RIGHTPRESS | GadgetClass::RIGHTRELEASE | GadgetClass::RIGHTUP);
	TransmissionVox = Vox_From_Name("EVA_IncomingTransmission");
}

// FUNCTION: GAMEMD 0x00652D90
void RadarClass::DisposeOfArt(void)
{
	if (IsBriefingButtonShapeLoaded) {
		delete (char *)BriefingButtonShape;
		IsBriefingButtonShapeLoaded = false;
	}
	BriefingButtonShape = NULL;
	if (IsOptionsButtonShapeLoaded) {
		delete (char *)OptionsButtonShape;
		IsOptionsButtonShapeLoaded = false;
	}
	OptionsButtonShape = NULL;
}

// FUNCTION: GAMEMD 0x00652DE0
void RadarClass::Init_Clear(void)
{
	BASECLASS::Init_Clear();
	DebugString("RadarClass::Init_Clear\n");

	RadarState = RSTATE_INACTIVE;
	RadarMode = RMODE_UNAVAILABLE;
	IsMoviePlaying = false;
	IsScenarioHeld = false;
	RadarAnimFrame = 0;
	DoesRadarExist = false;
	IsToRedraw = true;
	BackgroundStack.Clear();
	PixelStack.Clear();
	DebugString("RadarClass::Init_Clear done\n");
}

// FUNCTION: GAMEMD 0x00652E50
void RadarClass::Set_Buttons(bool on)
{
	if (on) {
		Add_A_Button(RadarStatics::BriefingButton);
		Add_A_Button(RadarStatics::OptionsButton);
	} else {
		Remove_A_Button(RadarStatics::BriefingButton);
		Remove_A_Button(RadarStatics::OptionsButton);
	}
}

#include "scenario.h"
#include "toggletp.hh"

// FUNCTION: GAMEMD 0x00652E90
void RadarClass::Init_For_House(void)
{
	DebugString("RadarClass::Init_For_House()\n");
	DisposeOfArt();

	int side = Scen->PlayerSideIndex;
	if (side == SIDE_GDI) {
		RadHeight = (SidebarWidth - 144) / 2 + 4;
		BriefingButtonRect.X = RadX + 11;
		BriefingButtonRect.Y = RadY + 4;
		OptionsButtonRect.X = RadX + 83;
	} else if (side == SIDE_NOD) {
		RadHeight = (SidebarWidth - 145) / 2 + 5;
		BriefingButtonRect.X = RadX + 14;
		BriefingButtonRect.Y = RadY + 5;
		OptionsButtonRect.X = RadX + 86;
	} else {
		RadHeight = (SidebarWidth - 145) / 2 + 5;
		BriefingButtonRect.X = RadX + 14;
		BriefingButtonRect.Y = RadY + 5;
		OptionsButtonRect.X = RadX + 86;
	}
	OptionsButtonRect.Y = BriefingButtonRect.Y;
	RadarButton.X = RadHeight;

	BriefingButtonShape = FileSystem::LoadWholeFileEx(BriefingButtonShapeName, IsBriefingButtonShapeLoaded);
	OptionsButtonShape = FileSystem::LoadWholeFileEx(OptionsButtonShapeName, IsOptionsButtonShapeLoaded);
	BriefingButtonRect.Width = ((SHPStruct *)BriefingButtonShape)->Width;
	BriefingButtonRect.Height = ((SHPStruct *)BriefingButtonShape)->Height;
	OptionsButtonRect.Width = ((SHPStruct *)OptionsButtonShape)->Width;
	OptionsButtonRect.Height = ((SHPStruct *)OptionsButtonShape)->Height;
	RadarAnim = RadarAnimShape;

	RadPHeight = DSurface::Build_Hicolor_Pixel(TooltipColor.Get_Red(), TooltipColor.Get_Green(), TooltipColor.Get_Blue());
}

// FUNCTION: GAMEMD 0x00653010
void RadarClass::Init_IO(void)
{
	BASECLASS::Init_IO();

	if (!Debug_Map) {
		RadarStatics::BriefingButton.ID = BUTTON_BRIEFING;
		RadarStatics::BriefingButton.DrawOnSidebar = true;
		RadarStatics::BriefingButton.ShapeDrawer = SidebarDrawer;
		RadarStatics::BriefingButton.IsOn = false;
		RadarStatics::BriefingButton.IsToggleType = TOGGLE_NONE;
		RadarStatics::BriefingButton.Set_Flags(GadgetClass::LEFTPRESS | GadgetClass::LEFTRELEASE);
		RadarStatics::BriefingButton.Set_Position(BriefingButtonRect.X, BriefingButtonRect.Y);
		RadarStatics::BriefingButton.Set_Shape((ShapeSet const *)BriefingButtonShape, 0, 0);
		RadarStatics::BriefingButton.Flag_To_Redraw();

		RadarStatics::OptionsButton.ShapeDrawer = SidebarDrawer;
		RadarStatics::OptionsButton.ID = BUTTON_OPTIONS;
		RadarStatics::OptionsButton.DrawOnSidebar = true;
		RadarStatics::OptionsButton.IsOn = false;
		RadarStatics::OptionsButton.IsToggleType = TOGGLE_NONE;
		RadarStatics::OptionsButton.Set_Flags(GadgetClass::LEFTPRESS | GadgetClass::LEFTRELEASE);
		RadarStatics::OptionsButton.Set_Position(OptionsButtonRect.X, OptionsButtonRect.Y);
		RadarStatics::OptionsButton.Set_Shape((ShapeSet const *)OptionsButtonShape, 0, 0);
		RadarStatics::OptionsButton.Flag_To_Redraw();
	}
}

class SHPStruct;
extern SHPStruct * RadarFrameShape;

// FUNCTION: GAMEMD 0x00653100
void RadarClass::Draw_It(bool forced)
{
	bool timer_fired = false;

	if (Debug_Map) {
		FullRedraw = false;
		IsToRedraw = false;
		return;
	}

	FullRedraw = FullRedraw == true || forced == true;
	IsToRedraw = IsToRedraw == true || FullRedraw == true;

	if (IsToRedraw) {
		ShapeSet const * frame_shape = (ShapeSet const *)RadarFrameShape;
		Draw_Shape(*SidebarSurface, *SidebarDrawer, frame_shape, 0, Point2D(RadX, RadY), SidebarSurface->Get_Rect());
		RadarStatics::BriefingButton.Draw_Me(true);
		RadarStatics::OptionsButton.Draw_Me(true);
	}

	if (RadarState != RSTATE_ACTIVE) {
		if (RadarState != RSTATE_INACTIVE) {
			if (!RadarAnimTimer) {
				RadarAnimTimer = 4;
				timer_fired = true;

				if (RadarState == RSTATE_DEACTIVATING) {
					if (--RadarAnimFrame <= 0) {
						RadarState = RSTATE_INACTIVE;
						MovieSound.EndLooping();
						RadarAnimFrame = 0;
					}
				} else {
					if (++RadarAnimFrame >= MAX_RADAR_FRAMES) {
						MovieSound.EndLooping();
						RadarState = RSTATE_ACTIVE;
						FullRedraw = true;
						RadarAnimFrame = MAX_RADAR_FRAMES;
					}
				}
			}
		}

		if (RadarState != RSTATE_ACTIVE) {
			if (IsToRedraw == true || timer_fired) {
				if (RadarAnimFrame >= 0 && RadarAnimFrame < ((SHPStruct *)RadarAnim)->Count) {
					ConvertClass * drawer = Get_Radar_Converter();
					Draw_Shape(*SidebarSurface, *drawer, (ShapeSet const *)RadarAnim, RadarAnimFrame, Point2D(RadX, RadWidth), SidebarSurface->Get_Rect());
					LastDrawRect = Rect(RadX, RadWidth, SidebarWidth, 110);
				}
			}
		}
	}

	Process_Radar_Events();
	Render_Radar();

	if (RadarState == RSTATE_ACTIVE) {
		switch (RadarMode) {
			case RMODE_TACTICAL:
				break;

			case RMODE_PLAYER_NAMES:
				if (IsToRedraw) {
					bool full = FullRedraw;
					IsToRedraw = false;
					if (full) {
						ConvertClass * drawer = Get_Radar_Converter();
						Draw_Shape(*SidebarSurface, *drawer, (ShapeSet const *)RadarAnim, MAX_RADAR_FRAMES, Point2D(RadX, RadWidth), SidebarSurface->Get_Rect());
						Draw_Names();
						LastDrawRect = Rect(RadX, RadWidth, SidebarWidth, 110);
					} else {
						Draw_Names();
						LastDrawRect = Rect(RadHeight, RadOffX, RadIHeight, RadPWidth);
					}
				}
				break;

			case RMODE_MOVIE:
				Play_Movie();
				break;

			case RMODE_4:
				break;

			default:
				if (IsToRedraw) {
					IsToRedraw = false;
					ConvertClass * drawer = Get_Radar_Converter();
					Draw_Shape(*SidebarSurface, *drawer, (ShapeSet const *)RadarAnim, 0, Point2D(RadX, RadWidth), SidebarSurface->Get_Rect());
					LastDrawRect = Rect(RadX, RadWidth, SidebarWidth, 110);
				}
				break;
		}
	}

	if (FullRedraw) {
		FullRedraw = false;
		SidebarClass::Repair.Draw_Me(true);
		SidebarClass::Power.Draw_Me(true);
	}

	if (RadarStatics::BriefingButton.IsDrawn) {
		LastDrawRect = Union(LastDrawRect, BriefingButtonRect);
		SidebarClass::IsToBlitSidebar = true;
	}

	if (RadarStatics::OptionsButton.IsDrawn) {
		LastDrawRect = Union(LastDrawRect, OptionsButtonRect);
		SidebarClass::IsToBlitSidebar = true;
	}
}

// FUNCTION: GAMEMD 0x00653750
void RadarClass::Noop(int, int)
{
}

// FUNCTION: GAMEMD 0x00653760
Cell RadarClass::Click_Cell_Calc(Point2D const & point) const
{
	Point2D pixel = point;
	Coord coord = TacticalMap->Pixel_To_Coord(pixel);

	if (coord != COORD_NONE) {
		if (Debug_Map) {
			return(TacticalMap->Pixel_To_Cell(pixel));
		} else {
			return(TacticalMap->Pixel_To_Cell(pixel));
		}
	}

	return(CELL_NONE);
}

// FUNCTION: GAMEMD 0x00653810
bool RadarClass::Map_Cell(Cell const & cell, HouseClass * house)
{
	if (BASECLASS::Map_Cell(cell, house)) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00653830
bool RadarClass::RevealFogShroud(Cell const & cell, HouseClass * house, bool increase)
{
	if (BASECLASS::RevealFogShroud(cell, house, increase)) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00653850
void RadarClass::AI(KeyNumType & input, Point2D const & xy)
{
	BASECLASS::AI(input, xy);

	int offset = Options.IsSidebarOnRight ? TacticalRect.Width : 0;

	Rect r1 = BriefingButtonRect;
	r1.X += offset;
	if (r1.Is_Point_Within(xy)) {
		Map.Override_Mouse_Shape(MOUSE_NORMAL, false);
	}

	Rect r2 = OptionsButtonRect;
	r2.X += offset;
	if (r2.Is_Point_Within(xy)) {
		Map.Override_Mouse_Shape(MOUSE_NORMAL, false);
	}

	if (input == (BUTTON_BRIEFING | KN_BUTTON)) {
		if (Session.Type != GAME_NORMAL && !((Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) && Session.MPGameMode && Session.MPGameMode->IsCampaignMode() && Session.MPGameMode->IsCooperative())) {
			SpecialDialog = SDLG_SPECIAL;
		} else {
			SpecialDialog = SDLG_RESTATE_MISSION;
		}
	} else if (input == (BUTTON_OPTIONS | KN_BUTTON)) {
		SpecialDialog = SDLG_OPTIONS;
	}

	if (IngameVQ.Count() > 0 && RadarMode != RMODE_MOVIE && RadarMode != RMODE_4) {
		SuspendedRadarMode = RadarMode;
		Radar_Activate(RMODE_4, false);
		TransmissionState = TRANSMISSION_ANNOUNCE;
	}

	if (RadarMode == RMODE_4) {
		Update_Transmission();
	} else if (!ChronoScreenEffect::Is_Running()) {
		Remove_Speech_Hold();
	}
}

// FUNCTION: GAMEMD 0x006539D0
int RadarClass::RTacticalClass::Action(unsigned flags, KeyNumType & key, int modifier)
{
	if (flags & (RIGHTHELD | LEFTHELD)) {
		return(false);
	}
	if (Map.Is_Playing_Movie()) {
		return(false);
	}
	if (!Map.Is_Radar_Tactical()) {
		return(false);
	}

	int x, y;
	if (flags & (LEFTPRESS | LEFTRELEASE | RIGHTPRESS | RIGHTRELEASE)) {
		x = Keyboard->MouseQX;
		y = Keyboard->MouseQY;
	} else {
		x = Get_Mouse_X();
		y = Get_Mouse_Y();
	}
	x -= Options.IsSidebarOnRight ? TacticalRect.Width : 0;
	if (x < Map.RadarRect.X || x >= Map.RadarRect.X + Map.RadarRect.Width ||
	    y < Map.RadarRect.Y || y >= Map.RadarRect.Y + Map.RadarRect.Height) {
		Map.Override_Mouse_Shape(MOUSE_NORMAL);
		return(false);
	}

	Point2D click(x, y);
	Cell cell(0, 0);
	bool shadow;
	ObjectClass * object = NULL;
	ActionType action;
	Map.Resolve_Radar_Point(click, cell, object);
	if (cell != CELL_NONE) {
		Coord coord = cell.As_Coord();
		coord.Z = Map.Get_Height_GL(coord);
		shadow = (Map.Is_Shrouded(coord) && MainWindow);

		bool multi_missile = Map.IsTargettingMode == SUPER_MULTI_MISSILE;
		bool iron_curtain = Map.IsTargettingMode == SUPER_IRON_CURTAIN;
		bool lightning_storm = Map.IsTargettingMode == SUPER_LIGHTNING_STORM;
		bool para_drop = Map.IsTargettingMode == SUPER_PARA_DROP;
		bool amer_para_drop = Map.IsTargettingMode == SUPER_AMER_PARA_DROP;
		bool psychic_dominator = Map.IsTargettingMode == SUPER_PSYCHIC_DOMINATOR;
		bool spy_plane = Map.IsTargettingMode == SUPER_SPY_PLANE;
		bool genetic_converter = Map.IsTargettingMode == SUPER_GENETIC_CONVERTER;
		bool psychic_reveal = Map.IsTargettingMode == SUPER_PSYCHIC_REVEAL;
		bool right = (flags & (RIGHTPRESS | RIGHTRELEASE)) != 0;
		bool handled = false;
		if (!right && (CurrentObject.Count() || multi_missile || iron_curtain || lightning_storm ||
	               para_drop || psychic_dominator || spy_plane || genetic_converter ||
	               psychic_reveal || amer_para_drop)) {
			if (multi_missile) {
				action = ACTION_NUKE_BOMB;
			} else if (iron_curtain) {
				action = ACTION_IRON_CURTAIN;
			} else if (lightning_storm) {
				action = ACTION_LIGHTNING_STORM;
			} else if (psychic_dominator) {
				action = ACTION_PSYCHIC_DOMINATOR;
			} else if (spy_plane) {
				action = ACTION_SPY_PLANE;
			} else if (genetic_converter) {
				action = ACTION_GENETIC_CONVERTER;
			} else if (psychic_reveal) {
				action = ACTION_PSYCHIC_REVEAL;
			} else if (para_drop) {
				action = ACTION_PARA_DROP;
			} else if (amer_para_drop) {
				action = ACTION_AMER_PARA_DROP;
			} else if (object) {
				action = Best_Selected_Object(NULL, object)->What_Action(object);
			} else {
				action = Best_Selected_Object(&cell, NULL)->What_Action(cell);
			}

			switch (action) {
				case ACTION_MOVE:
				case ACTION_NOMOVE:
				case ACTION_ENTER:
				case ACTION_ATTACK:
				case ACTION_HARVEST:
				case ACTION_CAPTURE:
				case ACTION_SABOTAGE:
				case ACTION_NUKE_BOMB:
				case ACTION_GUARD_AREA:
				case ACTION_LIGHTNING_STORM:
				case ACTION_PARA_DROP:
				case ACTION_AMER_PARA_DROP:
				case ACTION_PSYCHIC_DOMINATOR:
				case ACTION_SPY_PLANE:
				case ACTION_PSYCHIC_REVEAL:
					break;
				default:
					action = ACTION_NONE;
					object = NULL;
					break;
			}
			if ((!Planning_Active() || Planning_Selection_Kind() == -1) && action != ACTION_NONE) {
				if (flags & LEFTUP) {
					Map.Mouse_Left_Up(cell, shadow, object, action, true);
				}
				if (flags & LEFTRELEASE && !drag_select_aborted) {
					Map.Mouse_Left_Release(Coord(cell), cell, object, action, true);
				}
				handled = true;
			}
		}
		if (!handled) {
			if (!right) {
				Map.Set_Default_Mouse(MOUSE_NORMAL, true);
			}
			if ((flags & LEFTPRESS) || (flags & RIGHTPRESS)) {
				if (cell != Cell(0, 0)) {
					const int tactical_tile_width = ISO_TILE_PIXEL_W;
					const int tactical_tile_height = ISO_TILE_PIXEL_H;
					int side_edge = Map.PlayRect.Width - (TacticalRect.Width / tactical_tile_width + 2) / 2 - 1;
					int half_view_height = TacticalRect.Height / (2 * tactical_tile_height);
					int top_edge = half_view_height + Map.PlayRect.Width + 1;
					int bottom_edge = 2 * Map.PlayRect.Height - half_view_height + Map.PlayRect.Width - 1;
					int adjust;

					if ((cell.Y - cell.X) > side_edge) {
						adjust = (cell.Y - cell.X) - side_edge;
						cell.Y -= adjust;
						cell.X += adjust;
					}
					if ((cell.X - cell.Y) > side_edge - 1) {
						adjust = (cell.X - cell.Y) - side_edge + 1;
						cell.Y += adjust;
						cell.X -= adjust;
					}
					if (cell.X + cell.Y < top_edge) {
						adjust = top_edge - cell.Y - cell.X;
						cell.X += adjust;
						cell.Y += adjust;
					}
					if ((cell.X + cell.Y) > bottom_edge) {
						adjust = (cell.X + cell.Y) - bottom_edge;
						cell.X -= adjust;
						cell.Y -= adjust;
					}
					Coord coord = Map[cell].Cell_Coord();
					TacticalMap->Set_Tactical_Position(coord);
					Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
					if (DepthBuffer) {
						DepthBuffer->Set_Scroll(ZBUFFER_MAX);
					}
				}
			}
		}
	}

	GadgetClass::Action(0, key, 0);
	return(true);
}

// FUNCTION: GAMEMD 0x00653F50
void RadarClass::Set_Map_Dimensions(Rect const & size, bool reset_cells, int cell_height, bool refresh_map)
{
	BASECLASS::Set_Map_Dimensions(size, reset_cells, cell_height, refresh_map);
}

// FUNCTION: GAMEMD 0x00653F70
void RadarClass::Set_Tactical_Position(Coord const & coord)
{
	TacticalMap->Set_Tactical_Position(coord);
}

// FUNCTION: GAMEMD 0x00653F90
bool RadarClass::Cell_On_Radar(Cell const & cell)
{
	return(In_Local_Radar(cell));
}

// FUNCTION: GAMEMD 0x00653FA0
void RadarClass::Draw_Names(void)
{
	int c_idx;
	int house;
	HouseClass * ptr;
	int y;
	wchar_t txt[40];
	int h;
	int kills;
	ColorScheme * color;
	int style;

	if (!Map.IsSidebarActive) {
		return;
	}

	ConvertClass * drawer = Get_Radar_Converter();
	Draw_Shape(*SidebarSurface, *drawer, (ShapeSet const *)RadarAnim, MAX_RADAR_FRAMES, Point2D(RadX, RadWidth), SidebarSurface->Get_Rect());

	y = RadOffX + 2;
	Fancy_Text_Print_Wide(StringTable::LoadString("TXT_NAME_COLON", NULL, "D:\\ra2mdpost\\Radar.CPP", 1268), SidebarSurface, &SidebarSurface->Get_Rect(), &(Point2D const &)Point2D(RadHeight, y), Fetch_Scheme_By_Name("Grey", 1), TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));
	Fancy_Text_Print_Wide(StringTable::LoadString("TXT_KILLS_COLON", NULL, "D:\\ra2mdpost\\Radar.CPP", 1270), SidebarSurface, &SidebarSurface->Get_Rect(), &(Point2D const &)Point2D(RadOffY + RadHeight - 2, y), Fetch_Scheme_By_Name("Grey", 1), TBLACK, TextPrintType(TPF_EFNT|TPF_RIGHT|TPF_NOSHADOW));

	y += 7;
	SidebarSurface->Draw_Line(Point2D(RadHeight, y), Point2D(RadOffY + RadHeight - 1, y), SidebarDrawer->Convert_Pixel(LTGREY));
	y += 4;

	for (house = HOUSE_FIRST; house < Houses.Count(); house++) {
		ptr = Houses[house];

		if (!ptr || !ptr->Class->IsMultiplay) continue;

		c_idx = ptr->Scheme;

		if (ptr->IsDefeated) {
			color = Fetch_Scheme_By_Name("Grey", 1);
			style = TPF_EFNT|TPF_NOSHADOW;
		} else {
			color = ColorSchemes[c_idx];
			style = TPF_EFNT|TPF_USE_GRAD_PAL|TPF_NOSHADOW;
		}

		txt[0] = 0;
		swprintf(txt, L"%s", ptr->UIName);

		if (wcslen(txt) == 0) {
			wcscpy(txt, L"________");
		}

		if (wcslen(txt) > 18) {
			txt[18] = '.';
			txt[19] = 0;
		}
		Fancy_Text_Print_Wide(txt, SidebarSurface, &SidebarSurface->Get_Rect(), &(Point2D const &)Point2D(RadHeight, y), color, TBLACK, TextPrintType(style));

		kills = 0;
		for (h = HOUSE_FIRST; h < ARRAY_SIZE(ptr->UnitsKilled); h++) {
			kills += ptr->UnitsKilled[h];
			kills += ptr->BuildingsKilled[h];
		}
		swprintf(txt, L"%2d", kills);
		Fancy_Text_Print_Wide(txt, SidebarSurface, &SidebarSurface->Get_Rect(), &(Point2D const &)Point2D(RadOffY + RadHeight - 2, y), color, TBLACK, TextPrintType(style | TPF_RIGHT));

		y += 9;
	}
}

// FUNCTION: GAMEMD 0x00654320
void RadarClass::Reposition_Sidebar(void)
{
	BASECLASS::Reposition_Sidebar();

	int offset = Options.IsSidebarOnRight ? TacticalRect.Width : 0;

	RadarStatics::BriefingButton.DrawOffset.X = -offset;
	RadarStatics::BriefingButton.Set_Position(BriefingButtonRect.X + offset, BriefingButtonRect.Y);
	RadarStatics::BriefingButton.Flag_To_Redraw();

	RadarStatics::OptionsButton.DrawOffset.X = -offset;
	RadarStatics::OptionsButton.Set_Position(OptionsButtonRect.X + offset, OptionsButtonRect.Y);
	RadarStatics::OptionsButton.Flag_To_Redraw();

	RadarButton.Set_Position(RadHeight + offset, RadOffX);
	RadarButton.Flag_To_Redraw();

	ToolTip tip;
	tip.ID = BUTTON_BRIEFING;
	tip.Text = (int)"Tip:BriefingButton";
	if (Session.Type != GAME_NORMAL) {
		tip.Text = (int)"Tip:DiplomacyButton";
	}
	tip.Region.X = RadarStatics::BriefingButton.X;
	tip.Region.Y = RadarStatics::BriefingButton.Y;
	tip.Region.Width = RadarStatics::BriefingButton.Width;
	tip.Region.Height = RadarStatics::BriefingButton.Height;
	ToolTips->Remove(BUTTON_BRIEFING);
	ToolTips->Add(&tip);

	tip.ID = BUTTON_OPTIONS;
	tip.Text = (int)"Tip:OptionsButton";
	tip.Region.X = RadarStatics::OptionsButton.X;
	tip.Region.Y = RadarStatics::OptionsButton.Y;
	tip.Region.Width = RadarStatics::OptionsButton.Width;
	tip.Region.Height = RadarStatics::OptionsButton.Height;
	ToolTips->Remove(BUTTON_OPTIONS);
	ToolTips->Add(&tip);

	FullRedraw = true;
}

// FUNCTION: GAMEMD 0x00654490
void RadarClass::Set_Local_Dimensions(Rect const & size)
{
	BASECLASS::Set_Local_Dimensions(size);

	RadarRect.Y = 10000;
	RadarRect.X = 10000;
	RadarRect.Height = 0;
	RadarRect.Width = 0;

	Cell corner(LocalRect.Y + LocalRect.X + 1, LocalRect.Y + PlayRect.Width - LocalRect.X);
	Cell corner2(corner);
	int x = LocalRect.Width - 1;
	int y = 1 - LocalRect.Width;
	Cell opposite = corner + Cell(x, y);

	RadarX = corner2.Y - corner.X;
	field_149C = opposite.X - opposite.Y;
	RadarY = -1;

	Map.Reset_Iterator();
	CellClass * iter = Iterate();

	while (iter != NULL) {
		Cell cell = iter->CellID;

		if (In_Local_Radar(cell)) {

			if (RadarY == -1) {
				RadarY = iter->CellID.X + iter->CellID.Y;
			}

			cell = iter->CellID;
			Rect r = Cell_Radar_Rect(cell);

			if (r.X < RadarRect.X) {
				RadarRect.X = r.X;
			} else if (r.X + r.Width > RadarRect.X + RadarRect.Width) {
				RadarRect.Width = r.X + r.Width - RadarRect.X;
			}

			if (r.Y < RadarRect.Y) {
				RadarRect.Y = r.Y;
			} else if (r.Y + r.Height > RadarRect.Y + RadarRect.Height) {
				RadarRect.Height = r.Y + r.Height - RadarRect.Y;
			}
		}
		iter = Iterate();
	}
}

// FUNCTION: GAMEMD 0x00654650
void RadarClass::Compute_Radar_Image(void)
{
	if (!RadarRect.Is_Valid()) {
		return;
	}

	RadarRect.Y = 0;
	RadarRect.X = 0;

	if (BackgroundSurface != NULL) {
		delete BackgroundSurface;
		BackgroundSurface = NULL;
	}
	if (BackgroundColors != NULL) {
		delete BackgroundColors;
		BackgroundColors = NULL;
	}
	if (PixelFlags != NULL) {
		delete [] PixelFlags;
		PixelFlags = NULL;
	}

	Compute_Background(RadarRect, RadarRect, true);

	RadarRect.Width = BackgroundSurface->Get_Width();
	RadarRect.Height = BackgroundSurface->Get_Height();

	RadarRect.X = RadHeight;
	if (RadarRect.Width < 140) {
		RadarRect.X += (140 - RadarRect.Width) / 2;
	}

	RadarRect.Y = RadOffX;
	if (RadarRect.Height < 108) {
		RadarRect.Y += (108 - RadarRect.Height) / 2;
	}

	if (RadarSurface != NULL) {
		delete RadarSurface;
		RadarSurface = NULL;
	}

	RadarSurface = new DSurface(BackgroundSurface->Get_Width(), BackgroundSurface->Get_Height(), true);
	RadarSurface->Fill(TBLACK);

	Compute_Foundations();
}

// FUNCTION: GAMEMD 0x006547C0
Rect RadarClass::Compute_Background(Rect const & cell_rect, Rect & update_rect, bool fill_in)
{
	if (fill_in && !update_rect.Is_Valid()) {
		update_rect = cell_rect;
	}
	if (BackgroundColors == NULL) {
		BackgroundColors = new RGBClass[cell_rect.Height * cell_rect.Width];
		memset(BackgroundColors, 0, cell_rect.Height * cell_rect.Width * sizeof(RGBClass));
		RadarCellWidth = cell_rect.Width;
		RadarCellHeight = cell_rect.Height;
	}
	if (fill_in) {
		Fill_In_Background(cell_rect, update_rect);
	}

	int cell_width = cell_rect.Width;
	float zoom_scale = ZoomFactor;
	int surface_width;
	int surface_height;
	if (BackgroundSurface == NULL) {
		zoom_scale = 140 / (float)cell_width;
		float scaled_height = cell_rect.Height * zoom_scale;
		if (scaled_height < 108) {
			surface_width = 140;
			surface_height = scaled_height;
		} else {
			zoom_scale = 108 / (float)cell_rect.Height;
			float scaled_width = cell_width * zoom_scale;
			surface_width = scaled_width;
			surface_height = 108;
		}
		ZoomFactor = zoom_scale;
		BackgroundSurface = new BSurface(surface_width, surface_height, 2);
		BackgroundSurface->Fill(TBLACK);
	} else {
		surface_width = BackgroundSurface->Get_Width();
		surface_height = BackgroundSurface->Get_Height();
	}

	float pixels_per_cell_x = (float)cell_rect.Width / (float)surface_width;
	float pixels_per_cell_y = (float)cell_rect.Height / (float)surface_height;
	float inv_area = 1.0 / (pixels_per_cell_x * pixels_per_cell_y);
	unsigned short *data = (unsigned short *)BackgroundSurface->Lock();
	int surf_left = (int)(update_rect.X * zoom_scale);
	int surf_right = min((int)((update_rect.X + update_rect.Width) * zoom_scale) + 1, surface_width);
	int surf_top = (int)(update_rect.Y * zoom_scale);
	float scaled_bottom = (update_rect.Y + update_rect.Height) * zoom_scale;
	int surf_bottom = MIN((int)scaled_bottom + 1, surface_height);
	float src_x = surf_left / zoom_scale;
	float src_y = surf_top / zoom_scale;
	if (surf_top < surf_bottom) {
		for (int surfy = surf_top; surfy < surf_bottom; ++surfy) {
			int src_y_min = MIN(RadarCellHeight, (int)src_y);
			float src_y_end = src_y + pixels_per_cell_y;
			int src_y_max = MIN(RadarCellHeight, (int)src_y_end + 1);
			if (surf_left < surf_right) {
				unsigned short *pixel_data = data + surf_left + surface_width * surfy;
				for (int surfx = surf_left; surfx < surf_right; ++surfx) {
					float accum_r = 0.0f;
					float accum_g = 0.0f;
					float accum_b = 0.0f;
					int src_x_min = MIN(RadarCellWidth, (int)src_x);
					float src_x_end = src_x + pixels_per_cell_x;
					int src_x_max = MIN(RadarCellWidth, (int)src_x_end + 1);
					for (int srcy = src_y_min; srcy < src_y_max; ++srcy) {
						float y_weight;
						if (src_y_max - src_y_min <= 1) {
							y_weight = pixels_per_cell_y;
						} else if (srcy == src_y_min) {
							y_weight = (float)(srcy + 1) - src_y;
						} else if (srcy == src_y_max - 1) {
							y_weight = src_y_end - (float)srcy;
						} else {
							y_weight = 1.0f;
						}
						int idx = src_x_min + srcy * cell_width;
						for (int srcx = src_x_min; srcx < src_x_max; ++srcx, ++idx) {
							float x_weight;
							if (src_x_max - src_x_min <= 1) {
								x_weight = pixels_per_cell_x;
							} else if (srcx == src_x_min) {
								x_weight = (float)(srcx + 1) - src_x;
							} else if (srcx == src_x_max - 1) {
								x_weight = src_x_end - (float)srcx;
							} else {
								x_weight = 1.0f;
							}
							float weight = x_weight * y_weight * inv_area;
							if (idx < RadarCellHeight * RadarCellWidth) {
								RGBClass &color = BackgroundColors[idx];
								accum_r += (float)color.Get_Red() * weight;
								accum_g += (float)color.Get_Green() * weight;
								accum_b += (float)color.Get_Blue() * weight;
							}
						}
					}
					*pixel_data++ = DSurface::Build_Hicolor_Pixel(
						MIN(255, (int)(accum_r + 0.5)),
						MIN(255, (int)(accum_g + 0.5)),
						MIN(255, (int)(accum_b + 0.5)));
					src_x = src_x_end;
				}
			}
			src_x = surf_left / zoom_scale;
			src_y = src_y_end;
		}
	}

	BackgroundSurface->Unlock();
	int pixel_count = (surface_width * surface_height) / 8 + 1;
	if (PixelFlags == NULL) {
		PixelFlags = new unsigned char[pixel_count];
		memset(PixelFlags, 0, pixel_count);
	}
	Rect result(surf_left, surf_top, surf_right - surf_left, surf_bottom - surf_top);
	return result;
}

// FUNCTION: GAMEMD 0x00654EA0
void RadarClass::Fill_In_Background(Rect const & cell_rect, Rect const & update_rect)
{
	RGBClass low(0, 0, 0);
	RGBClass high(0, 0, 0);

	Reset_Iterator();
	CellClass * iter = Map.Iterate();

	int a = 2 * Map.LocalRect.X - Map.PlayRect.Width + 1;

	while (iter != NULL) {

		int x = iter->CellID.X;
		int y = iter->CellID.Y;

		if (x + y >= RadarY) {
			int origx = x - y - a;
			int origy = x + y - RadarY;
			Rect mrect(origx, origy, 2, 1);
			mrect = Intersect(mrect, update_rect);
			if (mrect.Is_Valid()) {
				int idx = mrect.X + mrect.Y * cell_rect.Width;
				iter->Cell_Color(low, high);
				if (origx == update_rect.X - 1) {
					BackgroundColors[idx] = high;
				} else if (origx == update_rect.Width + update_rect.X - 1) {
					BackgroundColors[idx] = low;
				} else {
					BackgroundColors[idx] = low;
					BackgroundColors[idx+1] = high;
				}
			}
		}
		iter = Map.Iterate();
	}
}

// FUNCTION: GAMEMD 0x00655050
Rect RadarClass::Cell_Radar_Rect(Cell const & cell)
{
	int cellx = cell.X;
	int celly = cell.Y;
	int x = cellx - celly + RadarX;
	int y = cellx + celly - RadarY;
	int width = 2;
	if (x == -1) {
		x = 0;
		width = 1;
	} else if (x == width * LocalRect.Width - 1) {
		width = 1;
	}
	return(Rect(x, y, width, 1));
}

// FUNCTION: GAMEMD 0x006550C0
Rect RadarClass::Cell_To_Radar_Pixel(Cell const & cell)
{
	int cellx = cell.X;
	int celly = cell.Y;
	int x = (cellx - celly + RadarX) * ZoomFactor + RadarRect.X;
	int y = (cellx + celly - RadarY) * ZoomFactor + RadarRect.Y;
	if (x == RadarRect.X - 1) x++;
	return(Rect(x, y, 1, 1));
}

// FUNCTION: GAMEMD 0x00655150
Cell RadarClass::Radar_Pixel_To_Cell(Point2D const& point)
{
	float x = (point.X / ZoomFactor) - RadarX;
	float y = (point.Y / ZoomFactor) + RadarY;

	Cell cell;
	cell.X = int(((x + y) / 2) + 0.5);
	cell.Y = int(((y - x) / 2) + 0.5);

	return(cell);
}

// FUNCTION: GAMEMD 0x006551C0
void RadarClass::Radar_Background(Cell const & cell)
{
	for (int i = BackgroundStack.Count() - 1; i >= 0; i--) {
		if (BackgroundStack[i] == cell) {
			return;
		}
	}
	BackgroundStack.Add(cell);
	IsToRedraw = true;
}

// FUNCTION: GAMEMD 0x00655250
void RadarClass::Plot_Radar_Background(void)
{
	Rect r(0, 0, 0, 0);
	for (int i = BackgroundStack.Count() - 1; i >= 0; i--) {

		Cell cell = BackgroundStack[i];
		if (In_Local_Radar(cell)) {
			Rect update_rect = Cell_Radar_Rect(cell);

			int x = update_rect.X;
			Rect bounds(0, 0, RadarCellWidth, RadarCellHeight);
			update_rect = Intersect(update_rect, bounds);

			if (update_rect.Is_Valid()) {
				RGBClass low(0, 0, 0);
				RGBClass high(0, 0, 0);

				CellClass * cptr = &Map[cell];
				int idx = update_rect.X + RadarCellWidth * update_rect.Y;
				cptr->Cell_Color(low, high);

				if (x == 0 && update_rect.Width == 1) {
					BackgroundColors[idx+1] = high;
				} else if (update_rect.Width == 1) {
					BackgroundColors[idx] = low;
				} else {
					BackgroundColors[idx] = low;
					BackgroundColors[idx+1] = high;
				}

				Rect radarcellrect(0, 0, RadarCellWidth, RadarCellHeight);
				Rect rr = Compute_Background(radarcellrect, update_rect, false);
				r = Union(r, rr);
			}
		}
	}

	BackgroundStack.Clear();
	CellRedrawRect = r;
}

// FUNCTION: GAMEMD 0x00655560
void RadarClass::Radar_Track(TechnoClass * techno, Point2D point)
{
	Rect surfacerect = RadarSurface->Get_Rect();

	if (!surfacerect.Is_Point_Within(point)) {
		if (techno->RTTI == RTTI_BUILDING) return;

		if (point.X < surfacerect.X) {
			point.X = surfacerect.X;
		}
		if (point.X >= surfacerect.X + surfacerect.Width) {
			point.X = surfacerect.X + surfacerect.Width - 1;
		}
		if (point.Y < surfacerect.Y) {
			point.Y = surfacerect.Y;
		}
		if (point.Y >= surfacerect.Y + surfacerect.Height) {
			point.Y = surfacerect.Y + surfacerect.Height - 1;
		}
		techno->RadarPos = point;
	}

	RADAR_HASH_TABLE::ObjectType track;
	track.Key.Position = point;
	track.Key.Object = techno;
	track.Value = techno;

	if (RadarTrackingTable->Add_Object(track, true)) {
		Radar_Pixel(point);
		IsToRedraw = true;
	}
}

// FUNCTION: GAMEMD 0x00655740
void RadarClass::Radar_Untrack(TechnoClass * techno, Point2D point)
{
	RADAR_HASH_TABLE::BucketType * bucket = &RadarTrackingTable->Buckets[RadarTrackingStruct(techno, point.X, point.Y).Hash()];
	RADAR_HASH_TABLE::ObjectType track;
	track.Key.Position = point;
	track.Key.Object = techno;
	track.Value = techno;
	if (bucket->Delete(track)) {
		Radar_Pixel(point);
		IsToRedraw = true;
	}
}

// FUNCTION: GAMEMD 0x006557F0
Point2D RadarClass::Coord_To_Radar_Pixel(Coord const & coord, bool clip)
{
	Point2D pt = coord;
	int x = (pt.X - pt.Y + (RadarX * CELL_LEPTON_W)) * ZoomFactor / CELL_LEPTON_W;
	int y = (pt.X + pt.Y - (RadarY * CELL_LEPTON_H)) * ZoomFactor / CELL_LEPTON_H;
	if (clip) {
		if (x < 0) {
			x = 0;
		}
		if (x >= RadarRect.Width) {
			x = RadarRect.Width - 1;
		}
		if (y < 0) {
			y = 0;
		}
		if (y >= RadarRect.Height) {
			y = RadarRect.Height - 1;
		}
	}
	return(Point2D(x, y));
}

// FUNCTION: GAMEMD 0x00655890
int RadarTrackingStruct::Hash_Old(RadarTrackingStruct const & s)
{
	return(((unsigned int)s.Object) + 251 * s.Position.X);
}

// FUNCTION: GAMEMD 0x006558B0
int RadarTrackingStruct::Hash2(RadarTrackingStruct const & s)
{
	return(s.Position.X + 251 * s.Position.Y);
}

// FUNCTION: GAMEMD 0x006558D0
void RadarClass::Init_Radar(void)
{
	RadarTrackingTable = new RADAR_HASH_TABLE(10, 256, RadarTrackingStruct::Hash2);
}

// FUNCTION: GAMEMD 0x00655990
void RadarClass::Reset_Radar(void)
{
	if (RadarTrackingTable != NULL) {
		delete RadarTrackingTable;
	}

	Init_Radar();
	Map.Set_Local_Dimensions(Map.LocalRect);
	Compute_Radar_Image();

	for (int i = 0; i < Technos.Count(); i++) {
		Technos[i]->IsRadarTracked = false;
	}
}

// FUNCTION: GAMEMD 0x00655A90
void RadarClass::Clear_Radar(void)
{
	if (RadarSurface != NULL) {
		delete RadarSurface;
		RadarSurface = NULL;
	}
	if (BackgroundSurface != NULL) {
		delete BackgroundSurface;
		BackgroundSurface = NULL;
	}
	if (BackgroundColors != NULL) {
		delete BackgroundColors;
		BackgroundColors = NULL;
	}
	if (RadarTrackingTable != NULL) {
		delete RadarTrackingTable;
		RadarTrackingTable = NULL;
	}
	if (PixelFlags != NULL) {
		delete [] PixelFlags;
		PixelFlags = NULL;
	}
}

// FUNCTION: GAMEMD 0x00655B20
void RadarClass::Post_Load_Radar_Fixup(void)
{
	RadarSurface = NULL;
	BackgroundSurface = NULL;
	BackgroundColors = NULL;
	RadarTrackingTable = NULL;
	PixelFlags = NULL;

	Init_Radar();

	Map.Set_Local_Dimensions(Map.LocalRect);
	Compute_Radar_Image();

	for (int i = 0; i < Technos.Count(); i++) {
		Technos[i]->IsRadarTracked = false;
	}
	if (RadarMode == RMODE_MOVIE) {
		RadarState = RSTATE_MOVIE_DONE;
		Radar_Activate(SuspendedRadarMode, false);
		Set_Frame_Rate_Limit(Rule->DetailMinFrameRateNormal);
	}
}

// FUNCTION: GAMEMD 0x00655C50
void RadarClass::Plot_Radar_Pixel(Point2D const & point)
{
	if (PlayerPtr == NULL || !RadarSurface->Get_Rect().Is_Point_Within(point)) {
		return;
	}

	Coord coord = Radar_Pixel_To_Cell(point);
	coord.Z = Map.Get_Height_GL(coord);
	bool shadow = MainWindow && Map.Is_Shrouded(coord);
	bool fog = MainWindow && Map.Is_Under_Fog(coord);

	int hash = (point.X - 5 * point.Y) & 0xFF;
	RADAR_HASH_TABLE::BucketType & bucket = RadarTrackingTable->Buckets[hash];
	int count = bucket.Count();
	RADAR_HASH_TABLE::ObjectType * entries = &bucket[0];
	TechnoClass * techno = NULL;
	for (int index = 0; index < count; ++index) {
		RadarTrackingStruct & track = entries[index].Key;
		TechnoClass * candidate = track.Object;
		if (track.Position != point) continue;
		if (shadow && !candidate->House->Is_Player_Control()) continue;
		if (candidate->Techno_Type_Class()->IsStealthy && !PlayerPtr->Is_Ally(candidate)) continue;
		if (candidate->Techno_Type_Class()->IsInsignificant && !candidate->Techno_Type_Class()->IsRadarVisible &&
		    (candidate->House == NULL || candidate->House->Class->IsMultiplayPassive)) continue;

		techno = candidate;
		break;
	}

	if (techno != NULL) {
		HouseClass * house = techno->House;
		if (techno->IsDisguised()) {
			house = techno->GetDisguiseHouse(false);
		}
		int color = house ? DSurface::Build_Hicolor_Pixel(house->RemapColorRGB) : Fetch_Scheme_By_Name("LightGrey", 1)->Bright;
		int flash = techno->RadarFlashTimer;
		if (flash > 0 && (flash - 1) / Rule->FlashFrameTime % 2 == 1 && techno->House == PlayerPtr) {
			RadarSurface->Put_Pixel(point, ~color);
		} else {
			RadarSurface->Put_Pixel(point, color);
		}
	} else if (fog) {
		RGBClass rgb = DSurface::Deconstruct_Hicolor_Pixel(BackgroundSurface->Get_Pixel(point));
		RadarSurface->Put_Pixel(point, DSurface::Build_Hicolor_Pixel(rgb.Get_Red() / 2, rgb.Get_Green() / 2, rgb.Get_Blue() / 2));
	} else if (!shadow) {
		RadarSurface->Put_Pixel(point, BackgroundSurface->Get_Pixel(point));
	} else {
		RadarSurface->Put_Pixel(point, 0);
	}

	LastDrawRect = Union(LastDrawRect, Rect(point, 1, 1) + RadarRect.Top_Left());
}

// FUNCTION: GAMEMD 0x00656150
void RadarClass::Render_Tracked_Objects(void)
{
	memset(PixelFlags, 0, RadarSurface->Get_Width() * RadarSurface->Get_Height() / 8 + 1);

	for (int b = 0; b < 256; b++) {

		RADAR_HASH_TABLE::BucketType & bucket = RadarTrackingTable->Buckets[b];

		int count = bucket.Count();

		RADAR_HASH_TABLE::ObjectType * ptr = &bucket[0];

		for (int t = 0; t < count; t++) {
			RadarTrackingStruct * track = &ptr[t].Key;
			TechnoClass * tech = track->Object;

			int id = track->Position.X + track->Position.Y * RadarSurface->Get_Width();
			int i = id >> 3;
			int bit = 1 << (id & 7);

			if ((PixelFlags[i] & bit) == 0) {
				PixelFlags[i] |= bit;

				ColorScheme * scheme = ColorSchemes[tech->House->Scheme];

				if (tech->IsDisguised()) {
					if (tech->GetDisguiseHouse(false) != NULL) {
						scheme = ColorSchemes[tech->GetDisguiseHouse(false)->Scheme];
					} else {
						scheme = Fetch_Scheme_By_Name("LightGrey", 1);
					}
				}

				int color = scheme->Bright;
				ConvertClass * drawer = scheme->Converter;
				if (drawer->Bytes_Per_Pixel() == 1) {
					unsigned char * translator = (unsigned char *)drawer->Get_Translate_Table();
					color = translator[color];
				} else {
					unsigned short * translator = (unsigned short *)drawer->Get_Translate_Table();
					color = translator[color];
				}

				RadarSurface->Put_Pixel(track->Position, color);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006562D0
void RadarClass::Radar_Pixel(Point2D const & point)
{
	if (point.X >= 0 && point.X < RadarSurface->Get_Width() && point.Y >= 0 && point.Y < RadarSurface->Get_Height()) {
		int id = point.X + point.Y * RadarSurface->Get_Width();
		int i = id >> 3;
		int bit = 1 << (id & 7);
		if ((PixelFlags[i] & bit) == 0) {
			PixelFlags[i] |= bit;
			PixelStack.Add(point);
			IsToRedraw = true;
		}
	}
}

// FUNCTION: GAMEMD 0x006563B0
void RadarClass::Compute_Foundations(void)
{
	int i;
	for (i = 0; i < BSIZE_COUNT; i++) {
		Foundation[i].Clear();

		int bwidth = BuildingTypeClass::SizeWidth[i];
		int bheight = BuildingTypeClass::SizeHeight[i];

		int zw;
		if (bwidth == 1) {
			zw = max(1.0, ZoomFactor + 0.5);
		} else {
			zw = max(2.0, bwidth * ZoomFactor + 0.5);
		}

		int zh;
		if (bheight == 1) {
			zh = max(1.0, ZoomFactor + 0.5);
		} else {
			zh = max(2.0, bheight * ZoomFactor + 0.5);
		}

		int fy = 0;
		int zs = zh + zw - 1;

		if (zs > 0) {
			int left_edge = 0;
			while (true) {
				int xbegin;
				if (fy < zh) {
					xbegin = left_edge;
				} else {
					xbegin = fy - 2 * zh + 2;
				}
				int xend;
				if (fy < zw) {
					xend = fy;
				} else {
					xend = 2 * zw - fy - 2;
				}
				int fx = xbegin;

				while (fx <= xend) {
					Foundation[i].Add(Point2D(fx, fy));
					++fx;
				}
				++fy;
				--left_edge;
				if (fy >= zs) {
					break;
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00656580
FOUNDATION_LIST const & RadarClass::Get_Foundation(BuildingTypeClass * btype)
{
	return(Foundation[btype->Size]);
}

// FUNCTION: GAMEMD 0x006565A0
void RadarClass::Radar_Cell(Cell const & cell)
{
	if (RadarSurface != NULL) {
		Rect r1 = Cell_Radar_Rect(cell);
		r1 = Intersect(r1, Rect(0, 0, RadarCellWidth, RadarCellHeight));
		int swidth = RadarSurface->Get_Width();
		int sheight = RadarSurface->Get_Height();

		if (r1.Is_Valid()) {

			int zx = (int)(r1.X * ZoomFactor);
			int startx = (zx - 1) & ((zx - 1 < 0) - 1);
			int width = min((int)((double)(r1.X + r1.Width) * ZoomFactor) + 1, swidth);

			int zy = (int)(r1.Y * ZoomFactor);
			int starty = (zy - 1) & ((zy - 1 < 0) - 1);
			int height = min((int)((double)(r1.Y + r1.Height) * ZoomFactor) + 1, sheight);

			for (int y = starty; y < height; y++) {
				for (int x = startx; x < width; x++) {
					Radar_Pixel(Point2D(x, y));
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00656750
void RadarClass::Resolve_Radar_Point(Point2D const & point, Cell & cell, ObjectClass *& object)
{
	Point2D pt = point - RadarRect.TopLeft;
	RadarTrackingStruct track;
	track.Position = pt;

	RADAR_HASH_TABLE::BucketType & bucket = RadarTrackingTable->Buckets[track.Hash()];
	int count = bucket.Count();
	object = NULL;
	for (int index = count - 1; index >= 0; --index) {
		RadarTrackingStruct entry = bucket[index].Key;
		if (entry == track) {
			object = entry.Object;
			break;
		}
	}

	if (object != NULL) {
		cell = object->Destination_Coord();
	} else {
		cell = Radar_Pixel_To_Cell(pt);
	}
}

// FUNCTION: GAMEMD 0x006568A0
HRESULT RadarClass::Load(IStream * stream)
{
	int i;

	HRESULT result = BASECLASS::Load(stream);
	if (SUCCEEDED(result)) {
		int count;
		result = stream->Read(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}

		MovieSound.Init();

		new (&PixelStack) FOUNDATION_LIST;

		for (i = 0; i < count; i++) {
			Point2D point;
			result = stream->Read(&point, sizeof(point), NULL);
			if (FAILED(result)) {
				return(result);
			}
			PixelStack.Add(point);
		}

		result = stream->Read(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}

		new (&BackgroundStack) DynamicVectorClass<Cell>;

		for (i = 0; i < count; i++) {
			Cell cell;
			result = stream->Read(&cell, sizeof(cell), NULL);
			if (FAILED(result)) {
				return(result);
			}
			BackgroundStack.Add(cell);
		}

		for (i = 0; i < BSIZE_COUNT; i++) {
			new (&Foundation[i]) FOUNDATION_LIST;
		}

		result = stream->Read(&RadarMode, sizeof(RadarMode), NULL);
		if (FAILED(result)) {
			return(result);
		}
		result = stream->Read(&RadarState, sizeof(RadarState), NULL);
		if (FAILED(result)) {
			return(result);
		}
		result = stream->Read(&SuspendedRadarMode, sizeof(SuspendedRadarMode), NULL);
		if (FAILED(result)) {
			return(result);
		}
		result = stream->Read(&TransmissionState, sizeof(TransmissionState), NULL);
		if (FAILED(result)) {
			return(result);
		}

		MovieSound.Init();
		result = S_OK;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x00656AC0
HRESULT RadarClass::Save(IStream * stream)
{
	int i;

	HRESULT result = BASECLASS::Save(stream);
	if (SUCCEEDED(result)) {
		int count = PixelStack.Count();
		result = stream->Write(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}

		for (i = 0; i < count; i++) {
			result = stream->Write(&PixelStack[i], sizeof(PixelStack[i]), NULL);
			if (FAILED(result)) {
				return(result);
			}
		}

		count = BackgroundStack.Count();
		result = stream->Write(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}

		for (i = 0; i < count; i++) {
			result = stream->Write(&BackgroundStack[i], sizeof(BackgroundStack[i]), NULL);
			if (FAILED(result)) {
				return(result);
			}
		}

		result = stream->Write(&RadarMode, sizeof(RadarMode), NULL);
		if (FAILED(result)) {
			return(result);
		}
		result = stream->Write(&RadarState, sizeof(RadarState), NULL);
		if (FAILED(result)) {
			return(result);
		}
		result = stream->Write(&SuspendedRadarMode, sizeof(SuspendedRadarMode), NULL);
		if (FAILED(result)) {
			return(result);
		}
		result = stream->Write(&TransmissionState, sizeof(TransmissionState), NULL);
		return(SUCCEEDED(result) ? S_OK : result);
	}
	return(result);
}

// FUNCTION: GAMEMD 0x00656BE0
void RadarClass::Set_Radar_State(bool on, bool sound)
{
	if (on == true) {
		if (RadarState == RSTATE_INACTIVE || RadarState == RSTATE_DEACTIVATING) {
			RadarState = RSTATE_ACTIVATING;
			MovieSound.EndLooping();
			if (sound) {
				VocType voc = Rule->RadarOn;
				VocClass::PlayGlobal(voc, 1.0f, AUDIO_PAN_CENTER);
			}
			DebugString("Radar: ACTIVATING\n");
		}
	} else {
		MovieSound.EndLooping();
		RadarState = RSTATE_DEACTIVATING;
		if (sound) {
			VocType voc = Rule->RadarOff;
			VocClass::PlayGlobal(voc, 1.0f, AUDIO_PAN_CENTER);
		}
		DebugString("Radar: DEACTIVING\n");
	}
}

// FUNCTION: GAMEMD 0x00656CA0
bool RadarClass::Is_Radar_Active(void)
{
	return(RadarState == RSTATE_ACTIVE);
}

// FUNCTION: GAMEMD 0x00656CB0
void RadarClass::Radar_Activate(int control, bool sound)
{
	if (Session.Type != GAME_NORMAL && PlayerPtr->IsDefeated && Session.MultiplayerObserver) {
		control = RMODE_TACTICAL;
	}
	if (RadarMode == control) {
		return;
	}
	if (RadarMode == RMODE_MOVIE || (RadarMode == RMODE_4 && control != RMODE_MOVIE)) {
		if (RadarState != RSTATE_MOVIE_DONE) {
			SuspendedRadarMode = control;
			return;
		}
	}
	switch (control) {
		case 0:
			Set_Radar_State(false, RadarMode == RMODE_TACTICAL);
			break;
		case 1:
			if ((RadarState == RSTATE_ACTIVE || RadarState == RSTATE_MOVIE_DONE) && Is_Radar_Existing() == true) {
				Queue_Next_Movie();
				break;
			}
			Set_Radar_State(Is_Radar_Existing(), sound);
			break;
		case 4:
			break;
		default:
			if (RadarState == RSTATE_ACTIVE || RadarState == RSTATE_MOVIE_DONE) {
				Queue_Next_Movie();
				break;
			}
			Set_Radar_State(true, false);
			break;
	}
	RadarMode = control;
}

// FUNCTION: GAMEMD 0x00656DC0
bool RadarClass::Is_Radar_Tactical(void)
{
	return(RadarMode == RMODE_TACTICAL && RadarState == RSTATE_ACTIVE);
}

// FUNCTION: GAMEMD 0x00656DE0
bool RadarClass::Is_Radar_Existing(void)
{
	return(DoesRadarExist);
}

// FUNCTION: GAMEMD 0x00656DF0
void RadarClass::Toggle_Radar(bool on)
{
	if (DoesRadarExist != on) {
		DoesRadarExist = on;
		char const * txt = on ? "on" : "off";
		DebugString("Radar: TacticalMap availability is %s\n", txt);
		if (RadarMode == RMODE_TACTICAL) {
			Set_Radar_State(on, true);
		} else {
			Radar_Activate(RMODE_TACTICAL, true);
		}
	}
}

// FUNCTION: GAMEMD 0x00656E50
bool RadarClass::Is_Player_Names(void)
{
	return(RadarMode == RMODE_PLAYER_NAMES && RadarState == RSTATE_ACTIVE);
}

// FUNCTION: GAMEMD 0x00656E70
bool RadarClass::Is_Playing_Movie(void)
{
	return(RadarMode == RMODE_MOVIE && RadarState == RSTATE_ACTIVE);
}

// FUNCTION: GAMEMD 0x00656E90
void RadarClass::Redraw_Radar(bool complete)
{
	IsToRedraw = true;
	FullRedraw = FullRedraw || complete;
}

void Flush_Speech(void);
int Add_Speech_Hold(void);
bool Is_Speech_Finished(int index);
void AudioStreamerFadeOutAllStreams(void);
int AudioStreamerAllFaded(void);
void Movie_Audio_Suspend(void);

// FUNCTION: GAMEMD 0x00656EC0
void RadarClass::Render_Radar(void)
{
	int i;
	Rect prev_rect = LastDrawRect;
	bool is_tactical = Is_Radar_Tactical();

	Cell center = Map[TacticalMap->Pixel_To_Cell(Point2D(TacticalRect.X + TacticalRect.Width / 2, TacticalRect.Y + TacticalRect.Height / 2))].Fetch_CellID();

	RadarViewRect = Cell_To_Radar_Pixel(center);
	RadarViewRect.Width = ((2 * TacticalRect.Width) / (ISO_TILE_PIXEL_W / ZoomFactor) + 1.0f);
	RadarViewRect.Height = ((2 * TacticalRect.Height) / (ISO_TILE_PIXEL_H / ZoomFactor));
	RadarViewRect -= Point2D(TacticalRect.Width / (ISO_TILE_PIXEL_W / ZoomFactor), (2 * TacticalRect.Height) / (ISO_TILE_PIXEL_H / ZoomFactor) * 0.5f);

	if (RadarViewRect.X < RadarRect.X) {
		RadarViewRect.X = RadarRect.X;
	} else {
		if (RadarViewRect.X + RadarViewRect.Width >= RadarRect.X + RadarRect.Width) {
			RadarViewRect.X = RadarRect.X - (RadarViewRect.Width - RadarRect.Width) - 1;
		}
	}

	if (RadarViewRect.Y < RadarRect.Y) {
		RadarViewRect.Y = RadarRect.Y;
	} else {
		if (RadarViewRect.Y + RadarViewRect.Height >= RadarRect.Y + RadarRect.Height) {
			RadarViewRect.Y = RadarRect.Y - (RadarViewRect.Height - RadarRect.Height) - 1;
		}
	}

	if (FullRedraw) {
		OldRadarViewRect = RadarViewRect;
	}

	if (IsToRedraw || OldRadarViewRect != RadarViewRect || !No_Radar_Events_Submitted() || PixelStack.Count() > 0 || BackgroundStack.Count() > 0 || BeaconManager.RadarBeaconPulsing()) {
		if (is_tactical) {
			IsToRedraw = false;
		}

		Plot_Radar_Background();

		bool moved = false;
		if (OldRadarViewRect != RadarViewRect) {
			Point2D pt;
			for (i = 0; i < OldRadarViewRect.Height; i++) {
				pt = Point2D(OldRadarViewRect.X, i + OldRadarViewRect.Y) - Point2D(RadarRect.X, RadarRect.Y);
				Radar_Pixel(pt);
				pt = Point2D(OldRadarViewRect.X + OldRadarViewRect.Width - 1, i + OldRadarViewRect.Y) - Point2D(RadarRect.X, RadarRect.Y);
				Radar_Pixel(pt);
			}
			for (i = 0; i < OldRadarViewRect.Width; i++) {
				pt = Point2D(i + OldRadarViewRect.X, OldRadarViewRect.Y) - Point2D(RadarRect.X, RadarRect.Y);
				Radar_Pixel(pt);
				pt = Point2D(i + OldRadarViewRect.X, OldRadarViewRect.Height + OldRadarViewRect.Y - 1) - Point2D(RadarRect.X, RadarRect.Y);
				Radar_Pixel(pt);
			}
			moved = true;
		}

		if (CellRedrawRect.Is_Valid()) {
			RadarSurface->Blit_From(CellRedrawRect, *BackgroundSurface, CellRedrawRect);
			LastDrawRect = Union(LastDrawRect, CellRedrawRect + RadarRect.TopLeft);

			for (int x = CellRedrawRect.X; x < CellRedrawRect.X + CellRedrawRect.Width; x++) {
				for (int y = CellRedrawRect.Y; y < CellRedrawRect.Y + CellRedrawRect.Height; y++) {
					Plot_Radar_Pixel(Point2D(x, y));
				}
			}
			CellRedrawRect = Rect(0, 0, 0, 0);
		}

		// Render all pixels in the "to redraw" stack.
		for (i = PixelStack.Count() - 1; i >= 0; i--) {
			Plot_Radar_Pixel(PixelStack[i]);
		}
		PixelStack.Clear();

		RadarEventClass::Draw_Events();
		BeaconManager.DrawRadar(RadarSurface, RadarSurface->Get_Rect());

		if (is_tactical) {
			if (FullRedraw) {
				ConvertClass * drawer = Get_Radar_Converter();
				LastDrawRect = RadarRect;
				Draw_Shape(*SidebarSurface, *drawer, (ShapeSet const *)RadarAnim, MAX_RADAR_FRAMES, Point2D(RadX, RadWidth), SidebarSurface->Get_Rect());
			}

			if (LastDrawRect.Is_Valid()) {
				SidebarSurface->Blit_From(LastDrawRect, *RadarSurface, LastDrawRect - Point2D(RadarRect.X, RadarRect.Y));
			}

			SidebarSurface->Draw_Rect(RadarViewRect, RadPHeight);
			Rect area = RadarRect;
			Rect rr(area.X - 1, area.Y - 1, area.Width + 2, area.Height + 2);
			SidebarSurface->Draw_Rect(rr, RadPHeight);
		}

		if (moved) {
			Rect const & inner = Union(OldRadarViewRect, LastDrawRect);
			LastDrawRect = Union(RadarViewRect, inner);
		}

		OldRadarViewRect = RadarViewRect;
		RadarEventClass::Remove_Finished();
	}

	if (PixelFlags != NULL) {
		memset(PixelFlags, 0, RadarSurface->Get_Height() * RadarSurface->Get_Width() / 8 + 1);
	}

	if (!is_tactical) {
		LastDrawRect = prev_rect;
	}
}

// FUNCTION: GAMEMD 0x006578F0
void RadarClass::Update_Transmission(void)
{
	switch (TransmissionState) {
		case TRANSMISSION_ANNOUNCE:
			Flush_Speech();
			VoxClass::PlayIndex(TransmissionVox, VOX_TYPE_STANDARD, VOX_PRIORITY_CRITICAL);
			Add_Speech_Hold();
			TransmissionState = TRANSMISSION_SPEAKING;
			break;
		case TRANSMISSION_SPEAKING:
			if (Is_Speech_Finished(TransmissionVox)) {
				if (IngameVQ.Count()) {
					AudioStreamerFadeOutAllStreams();
				}
				TransmissionState = TRANSMISSION_FADING;
			}
			break;
		case TRANSMISSION_FADING:
			if (IngameVQ.Count() == 0 || AudioStreamerAllFaded()) {
				if (IngameVQ.Count()) {
					Remove_Speech_Hold();
					Movie_Audio_Suspend();
				}
				Radar_Activate(RMODE_MOVIE, false);
				MovieSound.EndLooping();
				MovieSound.SetEvent((AudioEvent *)VocClass::PlayGlobal(Rule->MovieOn, 1.0f, AUDIO_PAN_CENTER), NULL);
				Set_Frame_Rate_Limit(Rule->DetailMinFrameRateMovie);
			}
			break;
	}
}

void Movie_Audio_Resume(void);
void __fastcall Hold_Scenario(int seconds);
void Release_Scenario(void);

// FUNCTION: GAMEMD 0x006579E0
void RadarClass::Play_Movie(void)
{
	MovieHandle * movie = NULL;
	bool hold = false;
	bool has = IngameVQ.Count() > 0;
	bool finished;

	if (!IsMoviePlaying && has) {
		Is_Speaking();
	}

	if (FullRedraw == true && !IsMoviePlaying) {
		ConvertClass * drawer = Get_Radar_Converter();
		Draw_Shape(*SidebarSurface, *drawer, (ShapeSet const *)RadarAnim, MAX_RADAR_FRAMES, Point2D(RadX, RadWidth), SidebarSurface->Get_Rect());
		LastDrawRect = Rect(RadX, RadWidth, SidebarWidth, 110);
		DebugString("Radar: Movie full redrawn\n");
	}

	if (has) {
		if (IngameVQ.Count() > 0 && (movie = IngameVQ[0]) != NULL) {
			if (movie->AdvanceFrame() == true) {
				LastDrawRect = Rect(RadX, RadWidth, SidebarWidth, 110);
			}
			finished = movie->FramesLeft();
			hold = movie->State;
		} else {
			finished = true;
		}
	} else {
		finished = false;
	}

	if (finished == true) {
		if (movie != NULL) {
			IngameVQ.Delete(movie);
			delete movie;
		}
		has = IngameVQ.Count() != 0;
		if (has) {
			DebugString("Radar: Next movie.\n");
			MovieSound.EndLooping();
			MovieSound.SetEvent((AudioEvent *)VocClass::PlayGlobal(Rule->MovieOn, 1.0f, AUDIO_PAN_CENTER), NULL);
			RadarState = RSTATE_NEXT_MOVIE;
			RadarAnimFrame = RADAR_ACTIVATED_FRAME;
		}
	}

	IsToRedraw = false;

	if (!has) {
		DebugString("Radar: Movie done.\n");
		RadarState = RSTATE_MOVIE_DONE;
		Radar_Activate(SuspendedRadarMode, false);
		Movie_Audio_Resume();
		hold = has;
		MovieSound.EndLooping();
		MovieSound.SetEvent((AudioEvent *)VocClass::PlayGlobal(Rule->MovieOff, 1.0f, AUDIO_PAN_CENTER), NULL);
		Set_Frame_Rate_Limit(Rule->DetailMinFrameRateNormal);
		IsToRedraw = true;
	}

	IsMoviePlaying = !finished;
	if (IsScenarioHeld != hold) {
		if (hold) {
			Hold_Scenario(0);
			IsScenarioHeld = true;
		} else {
			Release_Scenario();
			IsScenarioHeld = false;
		}
	}
}

// FUNCTION: GAMEMD 0x00657CE0
void RadarClass::Complete_Radar_Refresh(void)
{
	if (MainWindow == NULL) {
		RadarSurface->Blit_From(RadarSurface->Get_Rect(), *BackgroundSurface, BackgroundSurface->Get_Rect());
		Render_Tracked_Objects();
	} else {
		int width = RadarSurface->Get_Width();
		int height = RadarSurface->Get_Height();
		for (int y = 0; y < height; y++) {
			for (int x = 0; x < width; x++) {
				Plot_Radar_Pixel(Point2D(x, y));
			}
		}
	}
}

extern HouseClass * ObserverHouse;
int Player_Control_ID(int slot);
LRESULT Set_Check_Box_Variant(HWND window, bool allied);
namespace OwnerDraw
{
int Default_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
}
void Request_Alliance(int);
LRESULT Set_Check_Box_Skinned(HWND window, bool enabled);
static int DiplomacyNameIDs[MAX_PLAYERS] = {IDC_DIPLOMACY_PLAYER1, IDC_DIPLOMACY_PLAYER2, IDC_DIPLOMACY_PLAYER3, IDC_DIPLOMACY_PLAYER4, IDC_DIPLOMACY_PLAYER5, IDC_DIPLOMACY_PLAYER6, IDC_DIPLOMACY_PLAYER7, IDC_DIPLOMACY_PLAYER8};
static int DiplomacyKillsIDs[MAX_PLAYERS] = {IDC_DIPLOMACY_KILLS1, IDC_DIPLOMACY_KILLS2, IDC_DIPLOMACY_KILLS3, IDC_DIPLOMACY_KILLS4, IDC_DIPLOMACY_KILLS5, IDC_DIPLOMACY_KILLS6, IDC_DIPLOMACY_KILLS7, IDC_DIPLOMACY_KILLS8};
static int DiplomacyAllianceIDs[MAX_PLAYERS] = {-1, IDC_DIPLOMACY_ALLY2, IDC_DIPLOMACY_ALLY3, IDC_DIPLOMACY_ALLY4, IDC_DIPLOMACY_ALLY5, IDC_DIPLOMACY_ALLY6, IDC_DIPLOMACY_ALLY7, IDC_DIPLOMACY_ALLY8};
static int DiplomacyChatIDs[MAX_PLAYERS] = {-1, IDC_DIPLOMACY_CHAT2, IDC_DIPLOMACY_CHAT3, IDC_DIPLOMACY_CHAT4, IDC_DIPLOMACY_CHAT5, IDC_DIPLOMACY_CHAT6, IDC_DIPLOMACY_CHAT7, IDC_DIPLOMACY_CHAT8};

static inline void Clear_Diplomacy_Label(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	SendMessage(item, OD_SETTEXTW, 0, (LPARAM)L"");
}
static void Hide_Diplomacy_Control(HWND parent, int id)
{
	HWND control = GetDlgItem(parent, id);
	EnableWindow(control, FALSE);
	ShowWindow(control, SW_HIDE);
}
static int Find_Diplomacy_Control(int const (&controls)[MAX_PLAYERS], int id)
{
	for (int i = 0; i < ARRAY_SIZE(controls); ++i) {
		if (controls[i] == id) {
			return i;
		}
	}
	return -1;
}
static bool Is_Diplomacy_Control(int const (&controls)[MAX_PLAYERS], int id)
{
	for (int i = 0; i < ARRAY_SIZE(controls); ++i) {
		if (controls[i] == id) {
			return true;
		}
	}
	return false;
}
// FUNCTION: GAMEMD 0x00657DA0
BOOL CALLBACK Diplomacy_Dialog_Proc(HWND dialog, UINT message, WPARAM wparam, LPARAM lparam)
{
	int handled = OwnerDraw::Default_Dialog_Proc(dialog, message, wparam, lparam);
	if (handled) {
		return handled;
	}
	switch (message) {
	case OD_SUBCLASSED: {
		int slot;
		for (slot = 0; slot < ARRAY_SIZE(DiplomacyNameIDs); ++slot) {
			Clear_Diplomacy_Label(dialog, DiplomacyNameIDs[slot]);
			Clear_Diplomacy_Label(dialog, DiplomacyKillsIDs[slot]);
		}
		bool hasAllianceControls = false, hasChatControls = false;
		int count = Houses.Count();
		for (slot = 1; slot < ARRAY_SIZE(DiplomacyAllianceIDs); slot++) {
			int allianceID = DiplomacyAllianceIDs[slot];
			HWND allianceControl = GetDlgItem(dialog, allianceID);
			int chatID = DiplomacyChatIDs[slot];
			HWND chatControl = GetDlgItem(dialog, chatID);
			int houseIndex = slot;
			if (houseIndex == PlayerPtr->HeapID) {
				houseIndex = 0;
			}
			HouseClass * house;
			if (houseIndex < count && (house = Houses[houseIndex]) != NULL && house->Class->IsMultiplay) {
				if (!Rule->AlliesAllowed || ObserverHouse == PlayerPtr || Session.WOLWelcomeChoice == WOL_CHOICE_QUICK_COOP) {
					ShowWindow(allianceControl, SW_HIDE);
				} else {
					Set_Check_Box_Skinned(allianceControl, true);
					bool ally = PlayerPtr->Is_Ally(house);
					SendMessage(allianceControl, BM_SETCHECK, ally, 0);
					Set_Check_Box_Variant(allianceControl, house->Is_Ally(PlayerPtr));
					hasAllianceControls = true;
					if (Session.MultiplayerObserver || !house->Is_Human_Player()) {
						EnableWindow(allianceControl, FALSE);
					}
				}
				if (!house->Is_Human_Player()) {
					ShowWindow(chatControl, SW_HIDE);
				} else {
					if (!Session.MultiplayerObserver) {
						SendMessage(chatControl, BM_SETCHECK, Session.PlayerChatEnabled[houseIndex], 0);
					} else {
						SendMessage(chatControl, BM_SETCHECK, BST_CHECKED, 0);
						EnableWindow(chatControl, FALSE);
					}
					hasChatControls = true;
				}
			} else {
				Hide_Diplomacy_Control(dialog, Player_Control_ID(slot));
				Hide_Diplomacy_Control(dialog, DiplomacyNameIDs[slot]);
				EnableWindow(allianceControl, FALSE);
				ShowWindow(allianceControl, SW_HIDE);
				EnableWindow(chatControl, FALSE);
				ShowWindow(chatControl, SW_HIDE);
				Hide_Diplomacy_Control(dialog, DiplomacyKillsIDs[slot]);
			}
		}
		if (!hasAllianceControls) {
			HWND heading = GetDlgItem(dialog, IDC_DIPLOMACY_ALLIES_LABEL);
			ShowWindow(heading, SW_HIDE);
		}
		if (!hasChatControls) {
			HWND heading = GetDlgItem(dialog, IDC_DIPLOMACY_CHAT_LABEL);
			ShowWindow(heading, SW_HIDE);
		}
		HWND taunts = GetDlgItem(dialog, IDC_TAUNTS_ON);
		if (taunts) {
			if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
				ShowWindow(taunts, SW_SHOW);
				if (Session.Type == GAME_IPX) {
					SendMessage(taunts, BM_SETCHECK, Session.LANTaunts, 0);
				} else if (Session.Type == GAME_INTERNET) {
					SendMessage(taunts, BM_SETCHECK, Session.WOLTaunts, 0);
				}
			} else {
				ShowWindow(taunts, SW_HIDE);
			}
		}
		Map.Update_Diplomacy_Rows(dialog);
		if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
			HWND modeLabel = GetDlgItem(dialog, IDC_DIPLOMACY_GAME_MODE);
			SendMessage(modeLabel, OD_SETTEXTW, 0, (LPARAM)Session.MPGameMode->UIName.text());
		}
		HWND label = GetDlgItem(dialog, IDC_DIPLOMACY_SCENARIO);
		SendMessage(label, OD_SETTEXTW, 0, (LPARAM)Session.Options.ScenarioDescription);
		SetTimer(dialog, 0, 250, NULL);
		break;
	}
	case WM_TIMER:
		Map.Update_Diplomacy_Rows(dialog);
		InvalidateRect(dialog, NULL, TRUE);
		break;
	case WM_COMMAND: {
		HWND control = (HWND)lparam;
		int id = GetDlgCtrlID(control);
		if (id == IDC_RETURN) {
			if (HIWORD(wparam) == BN_CLICKED) {
				KillTimer(dialog, 0);
				*(int *)GetWindowLong(dialog, DWL_USER) = IDC_RETURN;
			}
		} else if (Is_Diplomacy_Control(DiplomacyAllianceIDs, id)) {
			int code = HIWORD(wparam);
			if (code == BST_CHECKED || code == BST_UNCHECKED) {
				int houseIndex = Find_Diplomacy_Control(DiplomacyAllianceIDs, id);
				if (houseIndex == PlayerPtr->HeapID) {
					houseIndex = 0;
				}
				if (code == BST_UNCHECKED) {
					SendMessage(control, BM_SETCHECK, BST_CHECKED, 0);
				} else if (code == BST_CHECKED) {
					SendMessage(control, BM_SETCHECK, BST_UNCHECKED, 0);
				}
				Request_Alliance(houseIndex);
			}
		} else if (Is_Diplomacy_Control(DiplomacyChatIDs, id)) {
			int code = HIWORD(wparam);
			if (code == BST_CHECKED || code == BST_UNCHECKED) {
				bool listen = HIWORD(wparam) == BST_CHECKED;
				int houseIndex = Find_Diplomacy_Control(DiplomacyChatIDs, id);
				if (houseIndex == PlayerPtr->HeapID) {
					houseIndex = 0;
				}
				Session.PlayerChatEnabled[houseIndex] = listen;
			}
		} else if (id == IDC_TAUNTS_ON) {
			int code = HIWORD(wparam);
			if (code == BST_CHECKED || code == BST_UNCHECKED) {
				if (Session.Type == GAME_IPX) {
					Session.LANTaunts = code == BST_CHECKED;
				} else if (Session.Type == GAME_INTERNET) {
					Session.WOLTaunts = code == BST_CHECKED;
				}
			}
		}
		break;
	}
	}
	return FALSE;
}

Surface * Country_Flag(int index);
void Set_Control_Image(HWND window, Surface * surface);


// FUNCTION: GAMEMD 0x00658330
void RadarClass::Update_Diplomacy_Row(HWND dialog, int index, HouseClass * house)
{
	int kills_id = DiplomacyKillsIDs[index];
	int name_id = DiplomacyNameIDs[index];
	wchar_t buffer[100];
	buffer[0] = 0;

	if (house && house->Class->IsMultiplay) {
		wcscpy(buffer, house->UIName);

		ColorScheme * scheme;
		if (house == ObserverHouse) {
			scheme = Fetch_Scheme_By_Name("LightGrey", 1);
		} else if (house->IsDefeated) {
			scheme = Fetch_Scheme_By_Name("Grey", 1);
		} else {
			scheme = ColorSchemes[house->Scheme];
		}
		RGBClass rgb = scheme->HSV;
		COLORREF color = RGB(rgb.Get_Red(), rgb.Get_Green(), rgb.Get_Blue());

		HWND name = GetDlgItem(dialog, name_id);
		SendMessage(name, OD_SETCOLOR, 0, color);
		SendMessage(name, OD_SETTEXTW, 0, (LPARAM)buffer);

		HWND flag = GetDlgItem(dialog, Player_Control_ID(index));
		Surface * surface = Country_Flag(house->Class->HeapID);
		if (house == ObserverHouse) {
			surface = Country_Flag(LOBBY_OBSERVER);
		}
		Set_Control_Image(flag, surface);

		if (DiplomacyAllianceIDs[index] != -1) {
			HWND alliance = GetDlgItem(dialog, DiplomacyAllianceIDs[index]);
			if (Session.MultiplayerObserver) {
				EnableWindow(alliance, FALSE);
			}
			if (house->IsDefeated) {
				ShowWindow(alliance, SW_HIDE);
			} else {
				bool ally = PlayerPtr->Is_Ally(house);
				SendMessage(alliance, BM_SETCHECK, ally, 0);
			}
			bool allied = house->Is_Ally(PlayerPtr);
			Set_Check_Box_Variant(alliance, allied);
		}

		if (house->IsGiverUpper) {
			int chat_id = DiplomacyChatIDs[index];
			HWND chat = GetDlgItem(dialog, chat_id);
			ShowWindow(chat, SW_HIDE);
		} else if (Session.MultiplayerObserver) {
			int chat_id = DiplomacyChatIDs[index];
			HWND chat = GetDlgItem(dialog, chat_id);
			SendMessage(chat, BM_SETCHECK, BST_CHECKED, 0);
			EnableWindow(chat, FALSE);
		}

		int total = 0;
		for (int i = 0; i < ARRAY_SIZE(house->UnitsKilled); i++) {
			total += house->UnitsKilled[i] + house->BuildingsKilled[i];
		}
		swprintf(buffer, L"%d", total);

		HWND kills = GetDlgItem(dialog, kills_id);
		SendMessage(kills, OD_SETCOLOR, 0, color);
		SendMessage(kills, OD_SETTEXTW, 0, (LPARAM)buffer);
	} else {
		HWND name = GetDlgItem(dialog, name_id);
		SendMessage(name, OD_SETTEXTW, 0, (LPARAM)buffer);
		HWND kills = GetDlgItem(dialog, kills_id);
		SendMessage(kills, OD_SETTEXTW, 0, (LPARAM)buffer);
	}
}

// FUNCTION: GAMEMD 0x00658640
void RadarClass::Update_Diplomacy_Rows(HWND dialog)
{
	int local = -1;
	int count = Houses.Count();
	for (int i = 0; i < count; i++) {
		HouseClass * house = Houses[i];
		if (house) {
			if (house->Is_Player_Control()) {
				local = i;
			} else if (house->Class->IsMultiplayPassive) {
				continue;
			}
			Update_Diplomacy_Row(dialog, i, house);
		}
	}
	HouseClass * player = Houses[local];
	HouseClass * first = Houses[0];
	Update_Diplomacy_Row(dialog, 0, player);
	Update_Diplomacy_Row(dialog, local, first);
}

namespace OwnerDraw { void Display_Dialog(HWND window); }
namespace OwnerDraw {
	HWND __fastcall Begin_Dialog(int resource, DLGPROC proc, int param);
	void __fastcall End_Dialog(HWND window);
	bool Dialog_Message_Handler(void);
}
extern bool IgnoreInput;

// FUNCTION: GAMEMD 0x006586D0
void RadarClass::Diplomacy_Dialog(void)
{
	int result;

	HWND dialog = OwnerDraw::Begin_Dialog(IDD_DIPLOMACY, Diplomacy_Dialog_Proc, 0);
	IgnoreInput = true;
	Keyboard->Clear();
	if (dialog) {
		SetWindowLong(dialog, DWL_USER, (LONG)&result);
		OwnerDraw::Display_Dialog(dialog);
		result = 0;
		while (true) {
			if (OwnerDraw::Dialog_Message_Handler()) {
				result = IDC_RETURN;
				break;
			}
			if (result) {
				break;
			}
		}
		OwnerDraw::End_Dialog(dialog);
	}
	Keyboard->Clear();
	IgnoreInput = Scen->IsInputLocked;
	Map.Flag_To_Redraw(GS_REDRAW_ALL);
}

// FUNCTION: GAMEMD 0x00658770
char const * RadarClass::Help_Text(int id)
{
	return(BASECLASS::Help_Text(id));
}

// SYNTHETIC: GAMEMD 0x00658780
// ??_GRTacticalClass@RadarClass@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x006587A0
// ??_GRadarClass@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x00658890
// ?Clear@?$DynamicVectorClass@U?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x006588C0
// ?ID@?$DynamicVectorClass@U?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@@UAEHPBU?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@Z
// TEMPLATE: GAMEMD 0x006588E0
// ?GetItem@?$VectorClass@U?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@@UBE?AU?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@H@Z
// TEMPLATE: GAMEMD 0x00658910
// ??8?$VectorClass@U?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x00658970
// ?Resize@?$VectorClass@U?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@@UAE_NHPBU?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@Z
// TEMPLATE: GAMEMD 0x00658A70
// ?Clear@?$VectorClass@U?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x00658AA0
// ?ID@?$VectorClass@U?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@@UAEHABU?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@Z
// TEMPLATE: GAMEMD 0x00658AF0
// ?ID@?$VectorClass@U?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@@UAEHPBU?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@Z
// TEMPLATE: GAMEMD 0x00658B10
// ?Resize@?$DynamicVectorClass@U?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@@UAE_NHPBU?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@Z
// TEMPLATE: GAMEMD 0x00658C20
// ?ID@?$DynamicVectorClass@U?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@@UAEHABU?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@Z
// SYNTHETIC: GAMEMD 0x00658C60
// ??_E?$DynamicVectorClass@U?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00658D10
// ??_G?$VectorClass@U?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x00658D60
// ??0?$VectorClass@VPoint2D@@@@QAE@HPBVPoint2D@@@Z
// TEMPLATE: GAMEMD 0x00658DE0
// ??0?$DynamicVectorClass@U?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@@QAE@IPBU?$HashObject@URadarTrackingStruct@@PAVTechnoClass@@@@@Z

void const * RadarClass::RadarAnim  = NULL;
