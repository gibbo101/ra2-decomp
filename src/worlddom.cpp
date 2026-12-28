// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "misc.h"

#include "worlddom.h"

#include "_mixfile.h"
#include "_pk.h"
#include "_surface.h"
#include "addon.h"
#include "grphmenu.h"
#include "language\language.h"
#include "mapgen.h"
#include "mixfile.h"
#include "geometry.h"
#include "ownrdraw.h"
#include "tiprequest.h"
#include "pcx.h"
#include "rcptr.h"
#include "wdttour.h"
#include "wdtfaction.h"
#include "wonline.h"
#include "wstring.h"

#include <cmath>
#include "resources/resource_ids.h"
#include "wdtowner.hh"

// Where a world domination campaign takes place.
#define WDT_THEATER_NORTH_AMERICA	1
#define WDT_THEATER_EUROPE			2
#define WDT_THEATER_ASIA			3

enum WDTSetupStateType {
	WDT_SETUP_CANCELED,
	WDT_SETUP_CHOOSE_FACTION,
	WDT_SETUP_FACTION_MOVIE,
	WDT_SETUP_CHOOSE_THEATER,
	WDT_SETUP_CAMPAIGN,
	WDT_SETUP_FIND_MATCH,
	WDT_SETUP_DONE
};

namespace fastmath { double __cdecl sqrt(double x); double __cdecl tan(double x); double __cdecl atan(double x); }

// SYNTHETIC: GAMEMD 0x007AF090 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x007AF0B0 SYMBOL
// _$E13
// SYNTHETIC: GAMEMD 0x007AF0E0 SYMBOL
// _$E16
// SYNTHETIC: GAMEMD 0x007AF100 SYMBOL
// _$E19
// SYNTHETIC: GAMEMD 0x007AF120 SYMBOL
// _$E22
// SYNTHETIC: GAMEMD 0x007AF140 SYMBOL
// _$E25
// SYNTHETIC: GAMEMD 0x007AF160 SYMBOL
// _$E28
// SYNTHETIC: GAMEMD 0x007AF180 SYMBOL
// _$E31
// SYNTHETIC: GAMEMD 0x007AF1C0 SYMBOL
// _$E34
// SYNTHETIC: GAMEMD 0x007AF1F0 SYMBOL
// _$E37
// SYNTHETIC: GAMEMD 0x007AF220 SYMBOL
// _$E40
// SYNTHETIC: GAMEMD 0x007AF250 SYMBOL
// _$E43
// SYNTHETIC: GAMEMD 0x007AF260 SYMBOL
// _$E46
// SYNTHETIC: GAMEMD 0x007AF280 SYMBOL
// _$E49

// FUNCTION: GAMEMD 0x007AF2A0
Wstring & __fastcall WDT_Faction_Name(int side)
{
	static Wstring disabled("DIS");
	static Wstring all("ALL");
	static Wstring sov_name("SOV");

	switch (side) {
		case WDT_FACTION_DISPUTED: return disabled;
		case WDT_FACTION_ALLIED: return all;
		case WDT_FACTION_SOVIET: return sov_name;
		default: {
			static Wstring invalid("xx");
			return invalid;
		}
	}
}

// SYNTHETIC: GAMEMD 0x007AF390 SYMBOL
// _$E76
// SYNTHETIC: GAMEMD 0x007AF3A0 SYMBOL
// _$E75
// SYNTHETIC: GAMEMD 0x007AF3B0 SYMBOL
// _$E74
// SYNTHETIC: GAMEMD 0x007AF3C0 SYMBOL
// _$E73
// FUNCTION: GAMEMD 0x007AF3D0
Wstring & __fastcall WDT_Country_Name(int side)
{
	static Wstring na("NA");
	static Wstring eu("EU");
	static Wstring as_name("AS");

	switch (side) {
		case WDT_THEATER_NORTH_AMERICA: return na;
		case WDT_THEATER_EUROPE: return eu;
		case WDT_THEATER_ASIA: return as_name;
	}
	static Wstring invalid("XX");
	return invalid;
}

// SYNTHETIC: GAMEMD 0x007AF4C0 SYMBOL
// _$E81
// SYNTHETIC: GAMEMD 0x007AF4D0 SYMBOL
// _$E80
// SYNTHETIC: GAMEMD 0x007AF4E0 SYMBOL
// _$E79
// SYNTHETIC: GAMEMD 0x007AF4F0 SYMBOL
// _$E78
namespace WorldDominationTour {
	typedef Surface FactionImage;
	class FactionSelectDialogControl : public OwnerDraw::SimpleDialogControl {
	public:
		FactionSelectDialogControl(void);
		virtual ~FactionSelectDialogControl(void);
		int SelectedSide;
		FactionImage * NormalImage;
		FactionImage * AlliedImage;
		FactionImage * SovietImage;
		FactionImage * Current;
		void Update_Hover(HWND window, POINT * point);
		void Draw(int unused);
	};
}

// FUNCTION: GAMEMD 0x007AF500
WorldDominationTour::FactionSelectDialogControl::~FactionSelectDialogControl(void)
{
	delete NormalImage;
	delete AlliedImage;
	delete SovietImage;
}

// FUNCTION: GAMEMD 0x007AF540
void WorldDominationTour::FactionSelectDialogControl::Update_Hover(HWND window, POINT * point)
{
	if (F2()) {
		return;
	}
	Current = NormalImage;
	int side = 0;
	int x = point->x;
	bool side_two = (x >= 16 && x < 364 && point->y >= 20 && point->y < 136) ||
		(x >= 130 && x < 300 && point->y >= 100 && point->y < 216) ||
		(x >= 175 && x < 245 && point->y >= 216 && point->y < 262);
	if (!side_two) {
		if ((x >= 252 && x < 466 && point->y >= 180 && point->y < 382) ||
			(x >= 212 && x < 496 && point->y >= 262 && point->y < 422)) {
			side = WDT_FACTION_SOVIET;
			Current = SovietImage;
		}
	} else {
		side = WDT_FACTION_ALLIED;
		Current = AlliedImage;
	}
	if (SelectedSide != side) {
		SelectedSide = side;
		InvalidateRect(window, NULL, FALSE);
	}
}

// FUNCTION: GAMEMD 0x007AF640
void WorldDominationTour::FactionSelectDialogControl::Draw(int unused)
{
	if (AlternateSurface != NULL && Current != NULL) {
		Rect rect = Current->Get_Rect();
		AlternateSurface->Fill_Rect(rect, 0);
		AlternateSurface->Blit_From(rect, *Current, rect, false, true);
	}
}

void __fastcall Darken_Surface(Surface * surface, bool update);
int __fastcall Run_Dialog_Control(int resource, DLGPROC proc, OwnerDraw::DialogControl * control);
#include <stddef.h>
#include "stringtable.h"

void Slide_Pending_Dialog(HWND dialog);

// FUNCTION: GAMEMD 0x007AF6C0
BOOL CALLBACK Faction_Select_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == WM_INITDIALOG && lparam != 0) {
		SetWindowLong(window, DWL_USER, ((LONG *)lparam)[1]);
	}

	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc == 0) {
		WorldDominationTour::FactionSelectDialogControl * control = (WorldDominationTour::FactionSelectDialogControl *)GetWindowLong(window, DWL_USER);

		switch (message) {
			case WM_NCHITTEST: {
				POINT point;
				point.x = LOWORD(lparam);
				point.y = HIWORD(lparam);
				control->Update_Hover(window, &point);
				return FALSE;
			}

			case WM_DRAWITEM:
				OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
				return TRUE;

			case WM_PAINT:
				OwnerDraw::Draw_Dialog_Back(window);
				control->Draw(0);
				Slide_Pending_Dialog(window);
				ValidateRect(window, NULL);
				return TRUE;

			case WM_ERASEBKGND:
				return TRUE;

			case WM_COMMAND:
				if (LOWORD(wparam) == IDC_BACK) {
					control->F1(window, -1);
				}
				return FALSE;

			case OD_SUBCLASSED:
				return FALSE;

			case OD_GETITEMTIPTEXT: {
				TooltipRequest * request = (TooltipRequest *)lparam;
				if (request->Window == window) {
					wchar_t const * text;
					switch (control->SelectedSide) {
						case WDT_FACTION_ALLIED:
							text = StringTable::LoadString("WDT:FactionSelectAlliesToolTip", NULL, "D:\\ra2mdpost\\WorldDom.cpp", 0xb0);
							break;
						case WDT_FACTION_SOVIET:
							text = StringTable::LoadString("WDT:FactionSelectSovietToolTip", NULL, "D:\\ra2mdpost\\WorldDom.cpp", 0xb3);
							break;
						default:
							text = StringTable::LoadString("WDT:FactionSelectToolTip", NULL, "D:\\ra2mdpost\\WorldDom.cpp", 0xb6);
							break;
					}
					WideWstring tip(text);
					request->Text = tip;
				}
				return FALSE;
			}

			case WM_LBUTTONUP:
				if (control->SelectedSide != 0) {
					control->F1(window, 1);
				}
				return FALSE;
		}
		return FALSE;
	}
	return rc;
}

static inline void Load_Image(WorldDominationTour::FactionImage *& image, char const * name)
{
	CCFileClass file(name);
	image = Read_PCX_File(file);
}

// FUNCTION: GAMEMD 0x007AF970
int Do_WDT_Faction_Choice_Menu(void)
{
	Darken_Surface(NULL, true);
	WorldDominationTour::FactionSelectDialogControl control;
	Run_Dialog_Control(IDD_WDT_SELECT_FACTION, Faction_Select_Dialog_Proc, &control);
	return control.SelectedSide;
}

GraphicMenu * __fastcall Do_Graphic_Menu(Wstring const & ini, Wstring const & name);

// FUNCTION: GAMEMD 0x007AFAD0
int __fastcall WDT_Theater_Choice_Menu(int side)
{
	char buffer[128];
	Wstring const & faction = WDT_Faction_Name(side);
	sprintf(buffer, "TheaterChoice%sMenu", faction.c_str());
	GraphicMenu * gmenu = Do_Graphic_Menu("WDTChoiceMD.ini", buffer);
	if (gmenu == NULL) {
		return 0;
	}
	int rc = gmenu->Presentation();
	delete gmenu;
	switch (rc) {
		case 1: return WDT_THEATER_NORTH_AMERICA;
		case 2: return WDT_THEATER_EUROPE;
		case 3: return WDT_THEATER_ASIA;
	}
	return 0;
}


#include "goptions.h"

int ODMessageBox(const wchar_t * text, int type, bool (*callback)(void), bool large);
bool WOL_Wait_Callback(void);
bool Test_Display_Mode_Dialog(int width, int height);
bool Request_WDT_Cycle(void);
int Start_Quick_Match(void);
void Play_Movie(char const * name, ThemeType theme, bool clrscrn_after, bool stretch, bool clrscrn_before, bool fullscreen);
int WDTChosenSide;
int WDTChosenTheater;
extern int g_MaxPlayers;
rc_ptr<WorldDominationTour::Campaign> * __cdecl WDT_Get_New_Campaign(void);
rc_ptr<WorldDominationTour::Campaign> * __cdecl WDT_Get_Resumed_Campaign(void);

// FUNCTION: GAMEMD 0x007AFB90
int __fastcall WDT_Setup_Game(bool first_time)
{
	using namespace WorldDominationTour;

	if (VideoModeWidth > 640) {
		WideWstring query(StringTable::LoadString("WOL:WDTResolutionQuery", NULL, "D:\\ra2mdpost\\WorldDom.cpp", 0x181));
		if (ODMessageBox(query.get(), MB_YESNO, WOL_Wait_Callback, true) != IDYES) {
			return false;
		}
		if (!Test_Display_Mode_Dialog(640, 480)) {
			return false;
		}
		Options.ScreenWidth = 640;
		Options.ScreenHeight = 480;
		Options.Save_Settings();
	}

	MFCD * wdtmix = NULL;
	MFCD * wdtvoxmix = NULL;
	MFCD * localmix = NULL;

	if (CCFileClass("WDT.MIX").Is_Available()) {
		wdtmix = new MFCD("WDT.MIX", &FastKey);
	}
	if (CCFileClass("WDTVOX.MIX").Is_Available()) {
		wdtvoxmix = new MFCD("WDTVOX.MIX", &FastKey);
	}
	if (CCFileClass("Local.MIX").Is_Available()) {
		localmix = new MFCD("Local.MIX", &FastKey);
	}

	if (wdtmix != NULL && localmix != NULL) {
		int state = first_time ? WDT_SETUP_CAMPAIGN : WDT_SETUP_CHOOSE_FACTION;
		while (state != WDT_SETUP_CANCELED && state != WDT_SETUP_DONE) {
			switch (state) {
				case WDT_SETUP_CHOOSE_FACTION: {
					int side = Do_WDT_Faction_Choice_Menu();
					WDTChosenSide = side;
					state = side ? WDT_SETUP_CAMPAIGN : WDT_SETUP_CANCELED;
					break;
				}

				case WDT_SETUP_FACTION_MOVIE: {
					char name[128];
					sprintf(name, "WDTTheater%02.VQA", WDTChosenSide);
					if (CCFileClass(name).Is_Available()) {
						Play_Movie(name, THEME_NONE, false, true, false, false);
					}
					state = WDT_SETUP_CHOOSE_THEATER;
					break;
				}

				case WDT_SETUP_CHOOSE_THEATER:
					WDTChosenTheater = WDT_Theater_Choice_Menu(WDTChosenSide);
					state = WDTChosenTheater ? WDT_SETUP_CAMPAIGN : WDT_SETUP_CHOOSE_FACTION;
					break;

				case WDT_SETUP_CAMPAIGN:
					if (!Request_WDT_Cycle()) {
						state = WDT_SETUP_CANCELED;
					} else {
						rc_ptr<Campaign> campaign = *WDT_Get_New_Campaign();
						if (campaign.Get() == NULL) {
							return false;
						}
						campaign.Get()->Set_Faction(WDTChosenSide);
						if (campaign.Get()->Is_Different_Cycle()) {
							rc_ptr<Campaign> rcampaign = *WDT_Get_Resumed_Campaign();
							if (rcampaign.Get() != NULL && !rcampaign.Get()->Is_Different_Cycle()) {
								WDT_Review_Campaign(&rcampaign, WDTChosenTheater);
							}
						}
						Session.House = WDTChosenSide == WDT_FACTION_SOVIET;
						if (WDT_Select_Campaign(&campaign, WDTChosenTheater)) {
							g_MaxPlayers = 0;
							RandomMapGen.SeedData.Fixup_WDT_Settings();
							state = WDT_SETUP_FIND_MATCH;
						} else {
							state = WDT_SETUP_CHOOSE_FACTION;
						}
					}
					break;

				case WDT_SETUP_FIND_MATCH:
					if (Start_Quick_Match() == WONLINE_OK) {
						state = WDT_SETUP_DONE;
					} else {
						state = WDT_SETUP_CAMPAIGN;
					}
					break;
			}
		}

		delete wdtmix;
		delete localmix;
		delete wdtvoxmix;

		return state == WDT_SETUP_DONE;
	}

	delete wdtmix;
	delete localmix;
	delete wdtvoxmix;

	return (false);
}

// SYNTHETIC: GAMEMD 0x007B0090 SYMBOL
// _$E90
// SYNTHETIC: GAMEMD 0x007B00B0 SYMBOL
// _$E88
WDTPointer<char> g_WDTUnusedPointer1;

// SYNTHETIC: GAMEMD 0x007B00D0 SYMBOL
// _$E95
// SYNTHETIC: GAMEMD 0x007B00F0 SYMBOL
// _$E93
WDTPointer<char> g_WDTUnusedPointer2;

// SYNTHETIC: GAMEMD 0x007B0110 SYMBOL
// _$E100
// SYNTHETIC: GAMEMD 0x007B0130 SYMBOL
// _$E98
rc_ptr<WDTState> g_WDTNewState;

// SYNTHETIC: GAMEMD 0x007B0150 SYMBOL
// _$E105
// SYNTHETIC: GAMEMD 0x007B0170 SYMBOL
// _$E103
rc_ptr<WDTState> g_WDTResumedState;

// SYNTHETIC: GAMEMD 0x007B0190 SYMBOL
// _$E110
// SYNTHETIC: GAMEMD 0x007B01B0 SYMBOL
// _$E108
rc_ptr<WorldDominationTour::Campaign> g_WDTNewCampaign;

// SYNTHETIC: GAMEMD 0x007B01D0 SYMBOL
// _$E115
// SYNTHETIC: GAMEMD 0x007B01F0 SYMBOL
// _$E113
rc_ptr<WorldDominationTour::Campaign> g_WDTResumedCampaign;

rc_ptr<WorldDominationTour::CampaignProperties> __fastcall WDT_New_Campaign_Properties(rc_ptr<WDTState> const & state);
rc_ptr<WorldDominationTour::Campaign> __fastcall WDT_New_Campaign(Wstring const & name, rc_ptr<WorldDominationTour::CampaignProperties> const & props);

// FUNCTION: GAMEMD 0x007B0210
rc_ptr<WDTState> * __cdecl WDT_Get_New_State(void)
{
	return &g_WDTNewState;
}

// FUNCTION: GAMEMD 0x007B0220
void __fastcall WDT_Start_New_Campaign(rc_ptr<WDTState> const & state)
{
	g_WDTNewState = state;
	g_WDTNewCampaign = WDT_New_Campaign(g_NickName, WDT_New_Campaign_Properties(state));
}

// FUNCTION: GAMEMD 0x007B0290
rc_ptr<WDTState> * __cdecl WDT_Get_Resumed_State(void)
{
	return &g_WDTResumedState;
}

// FUNCTION: GAMEMD 0x007B02A0
void __fastcall WDT_Resume_Campaign(rc_ptr<WDTState> const & state)
{
	g_WDTResumedState = state;
	g_WDTResumedCampaign = WDT_New_Campaign(g_NickName, WDT_New_Campaign_Properties(state));
}

// FUNCTION: GAMEMD 0x007B0310
char * __cdecl WDT_Get_Unused_Pointer1(void)
{
	return(*g_WDTUnusedPointer1);
}

// FUNCTION: GAMEMD 0x007B0320
void __fastcall WDT_Set_Unused_Pointer1(char * state)
{
	g_WDTUnusedPointer1 = state;
}

// FUNCTION: GAMEMD 0x007B0340
char * __cdecl WDT_Get_Unused_Pointer2(void)
{
	return(*g_WDTUnusedPointer2);
}

// FUNCTION: GAMEMD 0x007B0350
void __fastcall WDT_Set_Unused_Pointer2(char * state)
{
	g_WDTUnusedPointer2 = state;
}

// FUNCTION: GAMEMD 0x007B0370
rc_ptr<WorldDominationTour::Campaign> * __cdecl WDT_Get_New_Campaign(void)
{
	return &g_WDTNewCampaign;
}

// FUNCTION: GAMEMD 0x007B0380
rc_ptr<WorldDominationTour::Campaign> * __cdecl WDT_Get_Resumed_Campaign(void)
{
	return &g_WDTResumedCampaign;
}

// FUNCTION: GAMEMD 0x007B0390
rc_ptr<WDTTerritory> __fastcall WDT_Get_Territory(int id)
{
	WorldDominationTour::CONFLICT_ITER it = (*WDT_Get_New_Campaign())->Get_Conflict_Iterator(id);
	return(it ? (*it)->Territory : rc_ptr<WDTTerritory>());
}

// FUNCTION: GAMEMD 0x007B0430
bool __cdecl WDT_Is_Allowed(void)
{
	return true;
}

// SYNTHETIC: GAMEMD 0x007B0440
// ??_GFactionSelectDialogControl@WorldDominationTour@@UAEPAXI@Z

// FUNCTION: GAMEMD 0x007B0490
inline WorldDominationTour::FactionSelectDialogControl::FactionSelectDialogControl(void)
	: SelectedSide(0), NormalImage(NULL), AlliedImage(NULL), SovietImage(NULL)
{
	if (NormalImage == NULL) {
		Load_Image(NormalImage, "WDTFSBSm.pcx");
	}
	if (AlliedImage == NULL) {
		Load_Image(AlliedImage, "WDTFSAsm.pcx");
	}
	if (SovietImage == NULL) {
		Load_Image(SovietImage, "WDTFSSsm.pcx");
	}
	Current = NormalImage;
}
