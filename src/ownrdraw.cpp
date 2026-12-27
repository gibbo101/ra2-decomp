// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "misc.h"
#include "ownrdraw.h"
#include "msanim.h"
#include "draw.h"
#include "movies.h"
#include "shapeset.h"

extern DynamicVectorClass<char const *> Movies;
void __cdecl DebugString(char const *, ...);

int DAT_00833650 = 72;
char const * DBAK6440_PCX_Filename = "dbak6440.pcx";
char const * RADTRANS_SHP_Filename = "RADTRANS.SHP";
char const * BTRANS_SHP_Filenames[] = {
	"BTRANSTP.SHP", "BTRANSMD.SHP", "BTRANSBT.SHP"
};
char const * MBTTN_SHP_Filenames[] = {
	"AMBTTN.SHP", "SMBTTN.SHP", "TMBTTN.SHP"
};
char const * SDWRNANM_SHP_Filename = "SDWRNANM.SHP";

namespace OwnerDraw {
	struct WinData {

		LPARAM userData;
		int scrollBarWidth;
		HWND ownerWindow;
		HWND attachedWindow;
		Surface *cachedSurface;
		Surface *image;
		Surface *altImage;
		int itemHeightSet;
		int paintDisabled;
		int toolTipsEnabled;

		wchar_t *text;
		int hasText;
		int asciiOnly;
		WinNode *nodes;
		int hasFocus;
		WideWstring *editText;
		int caretIndex;
		int scrollStart;
		int textLimit;
		int caretBlink;
		wchar_t *rejectChars;
		int styleFlags;
		MovieHandle *StaticMovieHandle;
		int StaticLoopMovie;
		MovieHandle *StaticMovieAuxHandle;
		BitFont *Font;
		int ControlType;
		int DialogID;
		int StaticDrawMode;
		ConvertClass *StaticShapeDrawer;
		SHPStruct *StaticShape;
		bool StaticOwnsShape;
		int StaticTextRevealCount;
		int StaticTextRevealDelay;
		int StaticTextRevealStep;
		int StaticColorAdjust;
		int StaticSoundIndex;
		int StaticFrameCount;
		int StaticCurrentFrame;
		int StaticLastFrameTick;
		int StaticFrameDelayMs;
		HWND StaticFrameNotifyHwnd;
		bool StaticAnimationRunning;
		int StaticTextFlags;
		int LayoutBand;
		bool StaticFillBackground;
		COLORREF StaticFillColor;
		bool skipDraw;
		bool HasOpenAnimation;
		bool HasFadeAnimation;
		bool Unknown_0BF;
		int TooltipVariant;
		bool ButtonTimerActive;
		bool ButtonAlternateFrame;
		int alpha;
		bool UseItemColorOverrides;
		bool disabled;
		int ComboBoxMaxVisibleDropItems;
		bool IsWaiting;
		bool HasTopPanelAnimation;
		bool HasButtonAnimation;
		bool HasMainScreenAnimation;
		bool HasScoreAnimation;
		unsigned char skinned;
		unsigned char variant;
		bool Unknown_0DB;
		int ExtraWidth;
		SHPStruct *DialogBackground;
		SHPStruct *DialogBackgroundEx;

		union {
			struct {
				ArrayList<int> *rowColors;
				ArrayList<int> *selStates;
				int topIndex;
				int curSel;
				ArrayList<ColumnData> *columns;
			} ListBox;

			struct {
				int result;
				int dragging;
				int range;
				int position;
				int upPressed;
				int downPressed;
				int keepCapture;
			} ScrollBar;

			struct {
				int result;
				int dragging;
				int range;
				int value;
				int minimum;
				int thumbPos;
				int step;
				int showNumbers;
				int clickSuppress;
			} TrackBar;

			struct {
				int reservedE8[3];
				HWND dropdown;
				int curSel;
				int reservedFC[5];
				int itemColors[50];
			} ComboBox;

			struct {
				char *text;
				COLORREF textColor;
			} Static;

			struct {
				int state;
			} Button;

			struct {
				int checkState;
			} CheckBox;

			struct {
				int reserved28;
				int reserved2C;
				int focusPending;
				int focusEnabled;
				int hadTabStop;
			} Edit;

			struct {
				int selection;
				int reserved2C;
				int scrollTop;
			} ComboDrop;

			struct {
				int itemState;
			} DrawItem;

			struct {
				int minimum;
				int maximum;
				int position;
			} ProgressBar;

			unsigned char _size[0x100];
		};

		HFONT font;
		int bkMode;
		COLORREF bkColor;
		COLORREF textColor;
		int field_138;
		int animState;

		WinData(void);
		WinData(WinData const & that);
		~WinData(void);
		WinData & operator=(WinData const & that);

		WinNode *Add_Node(int length);
		void Copy_Nodes(WinNode const *source);
		void Set_Text(wchar_t const * str);
		void Set_Text(char const *text);
		void Remove_Node(WinNode *node);
		void Remove_All_Nodes(void)
		{
			while (nodes != NULL) {
				Remove_Node(nodes);
			}
		}
	};

}

#include "tiprequest.h"
#include "_keyboar.h"
#include "_rules.h"
#include "abortdlg.hh"
#include "_surface.h"
#include "_xmouse.h"
#include "arraylist.h"
#include "bsurface.h"
#include "conquer.h"
#include "data.h"
#include "dbgprint.h"
#include "dict.h"
#include "dsurface.h"
#include "globals.h"
#include "goptions.h"
#include "hsv.h"
#include "keyboard.h"
#include "language\language.h"
#include "mainloop.h"
#include "mixfile.h"
#include "msgloop.h"
#include "rgb.h"
#include "rules.h"
#include "scenario.h"
#include "session.h"
#include "srfcache.h"
#include "swap.h"
#include "theme.h"
#include "voc.h"
#include "vox.h"
#include "windlg.h"
#include "wolopt.h"
#include "bitfont.h"
#include "geometry.h"
#include <commctrl.h>
#include <ctime>
#include <mbstring.h>
#include <sys\timeb.h>
#undef LoadString
#include "filesystem.h"

#include "stringtable.h"
#include "resources/resource_ids.h"
#include "textalgn.hh"
#include "audpan.hh"

// How a static control draws itself.
#define STATIC_DRAW_TEXT				0
#define STATIC_DRAW_TYPEWRITER			1
#define STATIC_DRAW_PCX					2
#define STATIC_DRAW_SHAPE				3
#define STATIC_DRAW_ANIMATED			4

// Which group of dialog buttons a control belongs to.
#define LAYOUT_BAND_NONE				0
#define LAYOUT_BAND_MENU_SIDEBAR		1
#define LAYOUT_BAND_GAME_SIDEBAR		2
#define LAYOUT_BAND_POPUP				3

// Layout of a dialog itself: a full screen menu, or a box over the menu.
#define DIALOG_BAND_MENU				1
#define DIALOG_BAND_POPUP				2

enum DialogControlType {
	CONTROL_BUTTON,
	CONTROL_EDIT,
	CONTROL_STATIC,
	CONTROL_COMBOBOX,
	CONTROL_LISTBOX,
	CONTROL_PROGRESS = 6,
	CONTROL_TRACKBAR,
	CONTROL_SCROLLBAR,
	CONTROL_HOTKEY,
	CONTROL_TAB,
	CONTROL_OTHER
};

// SYNTHETIC: GAMEMD 0x00600320 SYMBOL
// _$E2
int _mouse_counter;

bool Is_Owner_Draw_Message(unsigned int msg);
bool Is_Owner_Draw_Subset_Message(int type);

LRESULT CALLBACK Custom_Message_Box_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

MovieHandle *__fastcall OwnerDraw_InitMovieHandle(char const *, Surface *, Rect *);

namespace OwnerDraw {
void __fastcall Build_Hotkey_String(unsigned short key, wchar_t *buffer);
}
int __fastcall ODDrawTextBG(Surface *surface, wchar_t const *text, RECT *rect, BitFont *font, unsigned color, int flags);

void ODInitMasks(void);

int ODColorToHiColor(COLORREF color);

int WINAPI ODUpdateWindowRect(HWND window, RECT *rect);

BOOL CALLBACK ODAddWindowToList(HWND window, ArrayList<HWND> * list);

// SYNTHETIC: GAMEMD 0x00600340 SYMBOL
// _$E46
// SYNTHETIC: GAMEMD 0x00600370 SYMBOL
// _$E49
// SYNTHETIC: GAMEMD 0x00600390 SYMBOL
// _$E52
// SYNTHETIC: GAMEMD 0x006003B0 SYMBOL
// _$E55
// SYNTHETIC: GAMEMD 0x006003D0 SYMBOL
// _$E58
// SYNTHETIC: GAMEMD 0x006003F0 SYMBOL
// _$E61
// SYNTHETIC: GAMEMD 0x00600410 SYMBOL
// _$E64
// SYNTHETIC: GAMEMD 0x00600450 SYMBOL
// _$E67
// SYNTHETIC: GAMEMD 0x00600480 SYMBOL
// _$E70
// SYNTHETIC: GAMEMD 0x006004B0 SYMBOL
// _$E73
// SYNTHETIC: GAMEMD 0x006004E0 SYMBOL
// _$E76
// SYNTHETIC: GAMEMD 0x006004F0 SYMBOL
// _$E79
// SYNTHETIC: GAMEMD 0x00600510 SYMBOL
// _$E82

// SYNTHETIC: GAMEMD 0x00600530 SYMBOL
// _$E100
// SYNTHETIC: GAMEMD 0x00600550 SYMBOL
// _$E98
SurfaceCacheClass SurfaceCache;

namespace OwnerDraw {
	int ControlInsetPx;
	int ListSelectionFillColor;
	int DefaultBorderColor;
	int ScrollButtonBevelAlpha;
	int PrimaryTextColor;
	int AltComboTextColor;
	int ImeCompositionTextColor;
	int CaretColor;
	int UnusedMidGrayColor;
	int AltSelectionFillColor;
	int AltBorderColor;
	int BevelLightColor;
	int BevelShadowColor;
	int DisabledTextColor;
	int AltDisabledTextColor;
	int DisabledBorderColor;
	int AltDisabledBorderColor;
	int DisabledOverlayAlpha;
	int SelectedTabTextColor;
	int TooltipBackgroundColor;
	int UnusedDarkAccentColor;
}


// FUNCTION: GAMEMD 0x00600560
void OwnerDraw::Initialize(void)
{
	ControlInsetPx = 1;
	ScrollButtonBevelAlpha = 0x7f;
	PrimaryTextColor = 0xffff;
	AltComboTextColor = 0xeeeeee;
	ImeCompositionTextColor = 0x9f9f;
	CaretColor = 0xffffff;
	UnusedMidGrayColor = 0x808080;
	ListSelectionFillColor = 0xff;
	AltSelectionFillColor = 0x626262;
	DefaultBorderColor = 0xff;
	AltBorderColor = 0x929292;
	BevelLightColor = 0xc5bea7;
	BevelShadowColor = 0x807a68;
	DisabledTextColor = 0x9f;
	AltDisabledTextColor = 0x8f8f8f;
	DisabledBorderColor = 0x9f;
	AltDisabledBorderColor = 0x646464;
	DisabledOverlayAlpha = 0x60;
	SelectedTabTextColor = 0xaaaa;
	TooltipBackgroundColor = 0x221b0b;
	UnusedDarkAccentColor = 0x443716;
}

// FUNCTION: GAMEMD 0x00600630
OwnerDraw::CellData::CellData(void)
{
	type = CellData::INVALID;
	color = -1;
	surf = NULL;
	pingtime = -1;
}

// FUNCTION: GAMEMD 0x00600660
unsigned int Hash_HWND(HWND &key)
{
	return(*(unsigned int*)&key);
}

// FUNCTION: GAMEMD 0x00600670
unsigned int Hash_CtrlMsg(OwnerDraw::CtrlMsgData &key)
{
	return((unsigned int)((int)key.message * (int)key.window));
}

// FUNCTION: GAMEMD 0x00600680
bool OwnerDraw::CtrlMsgData::operator ==(CtrlMsgData const & that) const
{
	if (that.window == window && that.message == message){
		return(true);
	}
	return(false);
}

// SYNTHETIC: GAMEMD 0x006006B0 SYMBOL
// _$E105
// SYNTHETIC: GAMEMD 0x00600750 SYMBOL
// _$E103
namespace OwnerDraw { Dictionary<HWND, WNDPROC> OriginalWndProcs(Hash_HWND); }

// SYNTHETIC: GAMEMD 0x00600880 SYMBOL
// _$E110
// SYNTHETIC: GAMEMD 0x00600920 SYMBOL
// _$E108
namespace OwnerDraw { Dictionary<HWND, WNDPROC> CustomWndProcs(Hash_HWND); }

bool ODDrawEdgeGlow(Surface & surf, Point2D const & start, Point2D const & end, int color, int steps);

// SYNTHETIC: GAMEMD 0x00600A50 SYMBOL
// _$E115
namespace OwnerDraw { Dictionary<HWND, OwnerDraw::WinData> Dialogs(Hash_HWND); }

// SYNTHETIC: GAMEMD 0x00600AF0 SYMBOL
// _$E113
// FUNCTION: GAMEMD 0x00600C70
bool Focus_Next_Tab_Item(HWND window, bool previous)
{
	HWND parent = GetParent(window);
	HWND next = GetNextDlgTabItem(parent, window, previous);
	if (next != window) {
		SetFocus(next);
		return true;
	}
	return false;
}

inline bool Is_Quick_Control_A(int id)
{
	return id == IDC_SCORE_TITLE || id == IDC_SCORE_MESSAGE || id == IDC_SCORE_KILLS_LABEL || id == IDC_SCORE_HEADS_TAKEN || id == IDC_SCORE_PAR_TIME_LABEL || id == IDC_SCORE_PAR_TIME || id == IDC_SCORE_YOUR_TIME_LABEL || id == IDC_SCORE_YOUR_TIME;
}

inline bool Is_Quick_Control_B(int id)
{
	return id == IDC_PLAYER1 ||
		id == IDC_PLAYER2 ||
		id == IDC_MPSCORE_KILLS1 ||
		id == IDC_MPSCORE_KILLS2 ||
		id == IDC_MPSCORE_LOST1 ||
		id == IDC_MPSCORE_LOST2 ||
		id == IDC_MPSCORE_BUILT1 ||
		id == IDC_MPSCORE_BUILT2 ||
		id == IDC_MPSCORE_SCORE1 ||
		id == IDC_MPSCORE_SCORE2 ||
		id == IDC_END_FIRST_NAME ||
		id == IDC_END_SECOND_NAME ||
		id == IDC_END_FIRST_SCORE ||
		id == IDC_END_SECOND_SCORE;
}

inline bool Is_Quick_Control_D(int id)
{
	return id == IDC_MPSCORE_KILLS1 ||
		id == IDC_MPSCORE_KILLS2 ||
		id == IDC_MPSCORE_KILLS3 ||
		id == IDC_MPSCORE_KILLS4 ||
		id == IDC_MPSCORE_KILLS5 ||
		id == IDC_MPSCORE_KILLS6 ||
		id == IDC_MPSCORE_KILLS7 ||
		id == IDC_MPSCORE_KILLS8 ||
		id == IDC_MPSCORE_LOST1 ||
		id == IDC_MPSCORE_LOST2 ||
		id == IDC_MPSCORE_LOST3 ||
		id == IDC_MPSCORE_LOST4 ||
		id == IDC_MPSCORE_LOST5 ||
		id == IDC_MPSCORE_LOST6 ||
		id == IDC_MPSCORE_LOST7 ||
		id == IDC_MPSCORE_LOST8 ||
		id == IDC_MPSCORE_BUILT1 ||
		id == IDC_MPSCORE_BUILT2 ||
		id == IDC_MPSCORE_BUILT3 ||
		id == IDC_MPSCORE_BUILT4 ||
		id == IDC_MPSCORE_BUILT5 ||
		id == IDC_MPSCORE_BUILT6 ||
		id == IDC_MPSCORE_BUILT7 ||
		id == IDC_MPSCORE_BUILT8 ||
		id == IDC_MPSCORE_SCORE1 ||
		id == IDC_MPSCORE_SCORE2 ||
		id == IDC_MPSCORE_SCORE3 ||
		id == IDC_MPSCORE_SCORE4 ||
		id == IDC_MPSCORE_SCORE5 ||
		id == IDC_MPSCORE_SCORE6 ||
		id == IDC_MPSCORE_SCORE7 ||
		id == IDC_MPSCORE_SCORE8 ||
		id == IDC_CAMPAIGN_STATUS1 ||
		id == IDC_CAMPAIGN_STATUS2 ||
		id == IDC_CAMPAIGN_STATUS3 ||
		id == IDC_CAMPAIGN_STATUS4 ||
		id == IDC_CAMPAIGN_STATUS5 ||
		id == IDC_CAMPAIGN_STATUS6 ||
		id == IDC_CAMPAIGN_STATUS7 ||
		id == IDC_CAMPAIGN_STATUS8;
}

inline bool Has_Button_Animation(int type)
{
	return type == IDD_MPLAYER_HOST || type == IDD_MPLAYER_GUEST || type == IDD_SKIRMISH_GAME || type == IDD_WOL_GAMEOPT || type == IDD_WOL_GUEST || type == IDD_CAMPAIGN_SCORE;
}

inline bool Has_Top_Panel_Animation(int type)
{
	return Has_Button_Animation(type) || type == IDD_RANDOM_MAP || type == IDD_CHOOSE_MAP || type == IDD_WOL_CUSTOM_MATCH;
}

inline bool Has_Main_Screen_Animation(int type)
{
	return type == IDD_SINGLE_PLAYER_SCORE || type == IDD_CAMPAIGN_END_SCORE;
}

inline bool Has_Score_Animation(int type)
{
	return type == IDD_MPSCORE || type == IDD_CAMPAIGN_SCORE;
}

inline OwnerDraw::WinData *Get_Data(HWND window)
{
	OwnerDraw::WinData *data = NULL;
	if (!OwnerDraw::Dialogs.getPointer(window, &data)) {
		return NULL;
	}
	return data;
}

// FUNCTION: GAMEMD 0x00600CA0
int Text_Reveal_Delay(HWND dialog, HWND control)
{
	OwnerDraw::WinData *record = Get_Data(dialog);
	int kind = record != NULL ? record->DialogID : 0;
	int id = GetDlgCtrlID(control);
	bool general =
    (kind == IDD_BRIEFING || kind == IDD_CAMPAIGN || kind == IDD_OPT_KEYBOARD || kind == IDD_DIPLOMACY || kind == IDD_OPT_DISPLAY || kind == IDD_OPT_CTRL_GAME_MP || kind == IDD_OPT_CTRL_GAME_SP ||
	 kind == IDD_RANDOM_MAP || kind == IDD_MAIN_MENU || kind == IDD_OPT_MAIN || kind == IDD_MISSION_DELETE || kind == IDD_MISSION_LOAD || kind == IDD_MISSION_SAVE || kind == IDD_CAMPAIGN_END_SCORE ||
	 kind == IDD_MOVIES_AND_CREDITS || kind == IDD_MOVIE_LIST || kind == IDD_CAMPAIGN_SCORE || kind == IDD_OPT_IPX || kind == IDD_MPSCORE || kind == IDD_MPLAYER_HOST || kind == IDD_MPLAYER_GUEST ||
	 kind == IDD_MPLAYER_GAME_LIST || kind == IDD_OPT_CTRL_SP || kind == IDD_OPT_CTRL_MP || kind == IDD_OPT_CTRL_INTERNET || kind == IDD_CHOOSE_MAP || kind == IDD_SINGLE_PLAYER || kind == IDD_SKIRMISH_GAME ||
	 kind == IDD_SOUND_OPTIONS_DIALOG || kind == IDD_SOUND_OPTIONS_DIALOG_LITE || kind == IDD_SINGLE_PLAYER_SCORE || kind == IDD_WDT_SELECT_FACTION || kind == IDD_WOL_BEGINNICK || kind == IDD_WOL_BUDDY_LIST || kind == IDD_WOL_GAMEOPT ||
	 kind == IDD_WOL_GUEST || kind == IDD_WOL_LOGIN_LIMITED || kind == IDD_WOL_WELCOME_LIMITED || kind == IDD_WOL_MYINFO || kind == IDD_WOL_OPTIONS || kind == IDD_WOL_CUSTOM_MATCH || kind == IDD_WOL_LOGIN_SERVERS ||
	 kind == IDD_WOL_LOGIN_FULL || kind == IDD_WOL_MATCHING || kind == IDD_WOL_NEWNICK || kind == IDD_WOL_NEWNICK_CONSENT || kind == IDD_WOL_NEWNICK_NEWSLETTER || kind == IDD_WOL_WELCOME ||
	 kind == IDD_WOL_AUTOLOGIN) &&
    (id == IDC_DIALOG_TITLE);
	if (general) {
		return (0x1e);
	}
	bool dual_rail = (kind == IDD_MPLAYER_HOST || kind == IDD_MPLAYER_GUEST || kind == IDD_SKIRMISH_GAME || kind == IDD_WOL_GAMEOPT || kind == IDD_WOL_GUEST || kind == IDD_CAMPAIGN_SCORE) &&
                 (id == IDC_GAME_MODE_NAME || id == IDC_SCENARIONAME);
	if (dual_rail) {
		return (0x1e);
	}
	if ((kind == IDD_SINGLE_PLAYER_SCORE) || (kind == IDD_CAMPAIGN_END_SCORE)) {
		if (id != IDC_SCORE_MESSAGE) {
			if (id == IDC_SCORE_TITLE || id == IDC_SCORE_KILLS_LABEL || id == IDC_SCORE_HEADS_TAKEN || id == IDC_SCORE_PAR_TIME_LABEL || id == IDC_SCORE_PAR_TIME || id == IDC_SCORE_YOUR_TIME_LABEL || id == IDC_SCORE_YOUR_TIME ||
			    id == IDC_END_PLAYER_LABEL || id == IDC_END_KILLS_LABEL || id == IDC_END_LOSSES_LABEL || id == IDC_END_BUILT_LABEL || id == IDC_END_TOTAL_LABEL || id == IDC_CAMPAIGN_LABEL || id == IDC_CAMPAIGN_DIFFICULTY ||
			    id == IDC_MPSCORE_TIME || id == IDC_CAMPAIGN_NAME) {
				return 0x1e;
			}
			bool tall = id == IDC_PLAYER1 || id == IDC_PLAYER2 || id == IDC_MPSCORE_KILLS1 || id == IDC_MPSCORE_KILLS2 || id == IDC_MPSCORE_LOST1 || id == IDC_MPSCORE_LOST2 || id == IDC_MPSCORE_BUILT1 ||
            id == IDC_MPSCORE_BUILT2 || id == IDC_MPSCORE_SCORE1 || id == IDC_MPSCORE_SCORE2 || id == IDC_END_FIRST_NAME || id == IDC_END_SECOND_NAME || id == IDC_END_FIRST_SCORE || id == IDC_END_SECOND_SCORE;
			if (tall) {
				return (0x3c);
			}
		} else {
			return 0xf;
		}
	}
	if ((kind == IDD_MPSCORE) || (kind == IDD_CAMPAIGN_SCORE)) {
		if (id == IDC_MPSCORE_GAME || id == IDC_MPSCORE_TIME || id == IDC_CAMPAIGN_NAME || id == IDC_MPSCORE_MAP_NAME || id == IDC_CAMPAIGN_DIFFICULTY || id == IDC_SCORE_PLAYER_LABEL || id == IDC_SCORE_KILLS_LABEL ||
		    id == IDC_SCORE_LOSSES_LABEL || id == IDC_SCORE_BUILT_LABEL || id == IDC_SCORE_TOTAL_LABEL || id == IDC_STATUS || id == IDC_PLAYER1 || id == IDC_PLAYER2 || id == IDC_PLAYER3 ||
		    id == IDC_PLAYER4 || id == IDC_PLAYER5 || id == IDC_PLAYER6 || id == IDC_PLAYER7 || id == IDC_PLAYER8) {
			return 0x1e;
		}
		bool tall2 = id == IDC_MPSCORE_KILLS1 || id == IDC_MPSCORE_KILLS2 || id == IDC_MPSCORE_KILLS3 || id == IDC_MPSCORE_KILLS4 || id == IDC_MPSCORE_KILLS5 || id == IDC_MPSCORE_KILLS6 || id == IDC_MPSCORE_KILLS7 ||
             id == IDC_MPSCORE_KILLS8 || id == IDC_MPSCORE_LOST1 || id == IDC_MPSCORE_LOST2 || id == IDC_MPSCORE_LOST3 || id == IDC_MPSCORE_LOST4 || id == IDC_MPSCORE_LOST5 || id == IDC_MPSCORE_LOST6 ||
             id == IDC_MPSCORE_LOST7 || id == IDC_MPSCORE_LOST8 || id == IDC_MPSCORE_BUILT1 || id == IDC_MPSCORE_BUILT2 || id == IDC_MPSCORE_BUILT3 || id == IDC_MPSCORE_BUILT4 || id == IDC_MPSCORE_BUILT5 ||
             id == IDC_MPSCORE_BUILT6 || id == IDC_MPSCORE_BUILT7 || id == IDC_MPSCORE_BUILT8 || id == IDC_MPSCORE_SCORE1 || id == IDC_MPSCORE_SCORE2 || id == IDC_MPSCORE_SCORE3 || id == IDC_MPSCORE_SCORE4 ||
             id == IDC_MPSCORE_SCORE5 || id == IDC_MPSCORE_SCORE6 || id == IDC_MPSCORE_SCORE7 || id == IDC_MPSCORE_SCORE8 || id == IDC_CAMPAIGN_STATUS1 || id == IDC_CAMPAIGN_STATUS2 || id == IDC_CAMPAIGN_STATUS3 ||
             id == IDC_CAMPAIGN_STATUS4 || id == IDC_CAMPAIGN_STATUS5 || id == IDC_CAMPAIGN_STATUS6 || id == IDC_CAMPAIGN_STATUS7 || id == IDC_CAMPAIGN_STATUS8;
		if (tall2) {
			return (0x3c);
		}
	}
	if (Is_Owner_Draw_Message(kind) && id == IDC_TOOLTIP_TEXT) {
		return 0xf;
	}
	return 0xf;
}

// FUNCTION: GAMEMD 0x00601360
bool Is_Owner_Draw_Message(unsigned int msg)
{
	if (msg == IDD_BRIEFING ||
		msg == IDD_CAMPAIGN ||
		msg == IDD_MISSION_ABORT ||
		msg == IDD_OPT_KEYBOARD ||
		msg == IDD_DIPLOMACY ||
		msg == IDD_OPT_DISPLAY ||
		msg == IDD_OPT_CTRL_GAME_MP ||
		msg == IDD_OPT_CTRL_GAME_SP ||
		msg == IDD_RANDOM_MAP ||
		msg == IDD_MAIN_MENU ||
		msg == IDD_OPT_MAIN ||
		msg == IDD_MISSION_DELETE ||
		msg == IDD_MISSION_LOAD ||
		msg == IDD_MISSION_SAVE ||
		msg == IDD_MOVIES_AND_CREDITS ||
		msg == IDD_MOVIE_LIST ||
		msg == IDD_CAMPAIGN_END_SCORE ||
		msg == IDD_CAMPAIGN_SCORE ||
		msg == IDD_OPT_IPX ||
		msg == IDD_MPSCORE ||
		msg == IDD_MPLAYER_HOST ||
		msg == IDD_MPLAYER_GUEST ||
		msg == IDD_MPLAYER_GAME_LIST ||
		msg == IDD_OPT_CTRL_SP ||
		msg == IDD_OPT_CTRL_MP ||
		msg == IDD_OPT_CTRL_INTERNET ||
		msg == IDD_MPLAYER_DISCONNECT ||
		msg == IDD_CHOOSE_MAP ||
		msg == IDD_SINGLE_PLAYER ||
		msg == IDD_SKIRMISH_GAME ||
		msg == IDD_SOUND_OPTIONS_DIALOG ||
		msg == IDD_SOUND_OPTIONS_DIALOG_LITE ||
		msg == IDD_SINGLE_PLAYER_SCORE ||
		msg == IDD_WOL_MATCH_FOUND ||
		msg == IDD_WDT_SELECT_FACTION ||
		msg == IDD_WOL_ADD_BUDDY ||
		msg == IDD_WOL_ADD_BUDDY_QUERY ||
		msg == IDD_WOL_AUTOLOGIN ||
		msg == IDD_WOL_BEGINNICK ||
		msg == IDD_WOL_BUDDY_LIST ||
		msg == IDD_WOL_GAMEOPT ||
		msg == IDD_WOL_GUEST ||
		msg == IDD_WOL_LOGIN_LIMITED ||
		msg == IDD_WOL_WELCOME_LIMITED ||
		msg == IDD_WOL_CUSTOM_MATCH ||
		msg == IDD_WDT_LOCATION ||
		msg == IDD_WOL_LOGIN_SERVERS ||
		msg == IDD_WOL_LOGIN_FULL ||
		msg == IDD_WOL_MATCHING ||
		msg == IDD_WOL_MYINFO ||
		msg == IDD_WOL_NEWGAME ||
		msg == 0x124 ||
		msg == IDD_WOL_NEWNICK ||
		msg == IDD_WOL_NEWNICK_CONSENT ||
		msg == IDD_WOL_NEWNICK_NEWSLETTER ||
		msg == IDD_WOL_OPTIONS ||
		msg == IDD_WOL_PAGE_BUDDY ||
		msg == IDD_WOL_WELCOME) {
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x006015E0
int Text_Reveal_Step(HWND dialog, HWND control)
{
	OwnerDraw::WinData *data = NULL;
	int type;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		type = data->DialogID;
	} else {
		type = 0;
	}
	int id = GetDlgCtrlID(control);
	if ((type == IDD_BRIEFING ||
			type == IDD_CAMPAIGN ||
			type == IDD_OPT_KEYBOARD ||
			type == IDD_DIPLOMACY ||
			type == IDD_OPT_DISPLAY ||
			type == IDD_OPT_CTRL_GAME_MP ||
			type == IDD_OPT_CTRL_GAME_SP ||
			type == IDD_RANDOM_MAP ||
			type == IDD_MAIN_MENU ||
			type == IDD_OPT_MAIN ||
			type == IDD_MISSION_DELETE ||
			type == IDD_MISSION_LOAD ||
			type == IDD_MISSION_SAVE ||
			type == IDD_CAMPAIGN_END_SCORE ||
			type == IDD_MOVIES_AND_CREDITS ||
			type == IDD_MOVIE_LIST ||
			type == IDD_CAMPAIGN_SCORE ||
			type == IDD_OPT_IPX ||
			type == IDD_MPSCORE ||
			type == IDD_MPLAYER_HOST ||
			type == IDD_MPLAYER_GUEST ||
			type == IDD_MPLAYER_GAME_LIST ||
			type == IDD_OPT_CTRL_SP ||
			type == IDD_OPT_CTRL_MP ||
			type == IDD_OPT_CTRL_INTERNET ||
			type == IDD_CHOOSE_MAP ||
			type == IDD_SINGLE_PLAYER ||
			type == IDD_SKIRMISH_GAME ||
			type == IDD_SOUND_OPTIONS_DIALOG ||
			type == IDD_SOUND_OPTIONS_DIALOG_LITE ||
			type == IDD_SINGLE_PLAYER_SCORE ||
			type == IDD_WDT_SELECT_FACTION ||
			type == IDD_WOL_BEGINNICK ||
			type == IDD_WOL_BUDDY_LIST ||
			type == IDD_WOL_GAMEOPT ||
			type == IDD_WOL_GUEST ||
			type == IDD_WOL_LOGIN_LIMITED ||
			type == IDD_WOL_WELCOME_LIMITED ||
			type == IDD_WOL_MYINFO ||
			type == IDD_WOL_OPTIONS ||
			type == IDD_WOL_CUSTOM_MATCH ||
			type == IDD_WOL_LOGIN_SERVERS ||
			type == IDD_WOL_LOGIN_FULL ||
			type == IDD_WOL_MATCHING ||
			type == IDD_WOL_NEWNICK ||
			type == IDD_WOL_NEWNICK_CONSENT ||
			type == IDD_WOL_NEWNICK_NEWSLETTER ||
			type == IDD_WOL_WELCOME ||
			type == IDD_WOL_AUTOLOGIN) && id == IDC_DIALOG_TITLE) {
		return 1;
	}
	if ((type == IDD_MPLAYER_HOST ||
			type == IDD_MPLAYER_GUEST ||
			type == IDD_SKIRMISH_GAME ||
			type == IDD_WOL_GAMEOPT ||
			type == IDD_WOL_GUEST ||
			type == IDD_CAMPAIGN_SCORE) && (id == IDC_GAME_MODE_NAME ||
			id == IDC_SCENARIONAME)) {
		return 1;
	}
	if (type == IDD_SINGLE_PLAYER_SCORE || type == IDD_CAMPAIGN_END_SCORE) {
		if (id == IDC_SCORE_MESSAGE) {
			return 3;
		}
		if (id == IDC_SCORE_TITLE ||
			id == IDC_SCORE_KILLS_LABEL ||
			id == IDC_SCORE_HEADS_TAKEN ||
			id == IDC_SCORE_PAR_TIME_LABEL ||
			id == IDC_SCORE_PAR_TIME ||
			id == IDC_SCORE_YOUR_TIME_LABEL ||
			id == IDC_SCORE_YOUR_TIME ||
			id == IDC_CAMPAIGN_NAME ||
			id == IDC_CAMPAIGN_LABEL ||
			id == IDC_CAMPAIGN_DIFFICULTY ||
			id == IDC_MPSCORE_TIME ||
			id == IDC_END_PLAYER_LABEL ||
			id == IDC_END_KILLS_LABEL ||
			id == IDC_END_LOSSES_LABEL ||
			id == IDC_END_BUILT_LABEL ||
			id == IDC_END_TOTAL_LABEL ||
			id == IDC_END_FIRST_PLACE_LABEL ||
			id == IDC_END_SECOND_PLACE_LABEL ||
			id == IDC_PLAYER1 ||
			id == IDC_PLAYER2 ||
			id == IDC_MPSCORE_KILLS1 ||
			id == IDC_MPSCORE_KILLS2 ||
			id == IDC_MPSCORE_LOST1 ||
			id == IDC_MPSCORE_LOST2 ||
			id == IDC_MPSCORE_BUILT1 ||
			id == IDC_MPSCORE_BUILT2 ||
			id == IDC_MPSCORE_SCORE1 ||
			id == IDC_MPSCORE_SCORE2 ||
			id == IDC_END_FIRST_NAME ||
			id == IDC_END_SECOND_NAME ||
			id == IDC_END_FIRST_SCORE ||
			id == IDC_END_SECOND_SCORE) {
			return 1;
		}
	}
	if (type == IDD_MPSCORE || type == IDD_CAMPAIGN_SCORE) {
		if (id == IDC_MPSCORE_GAME ||
			id == IDC_MPSCORE_TIME ||
			id == IDC_CAMPAIGN_NAME ||
			id == IDC_MPSCORE_MAP_NAME ||
			id == IDC_CAMPAIGN_DIFFICULTY ||
			id == IDC_SCORE_PLAYER_LABEL ||
			id == IDC_SCORE_KILLS_LABEL ||
			id == IDC_SCORE_LOSSES_LABEL ||
			id == IDC_SCORE_BUILT_LABEL ||
			id == IDC_SCORE_TOTAL_LABEL ||
			id == IDC_STATUS ||
			id == IDC_PLAYER1 ||
			id == IDC_PLAYER2 ||
			id == IDC_PLAYER3 ||
			id == IDC_PLAYER4 ||
			id == IDC_PLAYER5 ||
			id == IDC_PLAYER6 ||
			id == IDC_PLAYER7 ||
			id == IDC_PLAYER8 ||
			id == IDC_MPSCORE_KILLS1 ||
			id == IDC_MPSCORE_KILLS2 ||
			id == IDC_MPSCORE_KILLS3 ||
			id == IDC_MPSCORE_KILLS4 ||
			id == IDC_MPSCORE_KILLS5 ||
			id == IDC_MPSCORE_KILLS6 ||
			id == IDC_MPSCORE_KILLS7 ||
			id == IDC_MPSCORE_KILLS8 ||
			id == IDC_MPSCORE_LOST1 ||
			id == IDC_MPSCORE_LOST2 ||
			id == IDC_MPSCORE_LOST3 ||
			id == IDC_MPSCORE_LOST4 ||
			id == IDC_MPSCORE_LOST5 ||
			id == IDC_MPSCORE_LOST6 ||
			id == IDC_MPSCORE_LOST7 ||
			id == IDC_MPSCORE_LOST8 ||
			id == IDC_MPSCORE_BUILT1 ||
			id == IDC_MPSCORE_BUILT2 ||
			id == IDC_MPSCORE_BUILT3 ||
			id == IDC_MPSCORE_BUILT4 ||
			id == IDC_MPSCORE_BUILT5 ||
			id == IDC_MPSCORE_BUILT6 ||
			id == IDC_MPSCORE_BUILT7 ||
			id == IDC_MPSCORE_BUILT8 ||
			id == IDC_MPSCORE_SCORE1 ||
			id == IDC_MPSCORE_SCORE2 ||
			id == IDC_MPSCORE_SCORE3 ||
			id == IDC_MPSCORE_SCORE4 ||
			id == IDC_MPSCORE_SCORE5 ||
			id == IDC_MPSCORE_SCORE6 ||
			id == IDC_MPSCORE_SCORE7 ||
			id == IDC_MPSCORE_SCORE8 ||
			id == IDC_CAMPAIGN_STATUS1 ||
			id == IDC_CAMPAIGN_STATUS2 ||
			id == IDC_CAMPAIGN_STATUS3 ||
			id == IDC_CAMPAIGN_STATUS4 ||
			id == IDC_CAMPAIGN_STATUS5 ||
			id == IDC_CAMPAIGN_STATUS6 ||
			id == IDC_CAMPAIGN_STATUS7 ||
			id == IDC_CAMPAIGN_STATUS8) {
			return 1;
		}
	}
	return (Is_Owner_Draw_Message(type) && id == IDC_TOOLTIP_TEXT) ? 3 : 1;
}

// FUNCTION: GAMEMD 0x00601D20
int Text_Reveal_Color_Length(HWND dialog, HWND control)
{
	OwnerDraw::WinData *data = NULL;
	int type;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		type = data->DialogID;
	} else {
		type = 0;
	}
	int id = GetDlgCtrlID(control);
	if ((type == IDD_BRIEFING ||
			type == IDD_CAMPAIGN ||
			type == IDD_OPT_KEYBOARD ||
			type == IDD_DIPLOMACY ||
			type == IDD_OPT_DISPLAY ||
			type == IDD_OPT_CTRL_GAME_MP ||
			type == IDD_OPT_CTRL_GAME_SP ||
			type == IDD_RANDOM_MAP ||
			type == IDD_MAIN_MENU ||
			type == IDD_OPT_MAIN ||
			type == IDD_MISSION_DELETE ||
			type == IDD_MISSION_LOAD ||
			type == IDD_MISSION_SAVE ||
			type == IDD_CAMPAIGN_END_SCORE ||
			type == IDD_MOVIES_AND_CREDITS ||
			type == IDD_MOVIE_LIST ||
			type == IDD_CAMPAIGN_SCORE ||
			type == IDD_OPT_IPX ||
			type == IDD_MPSCORE ||
			type == IDD_MPLAYER_HOST ||
			type == IDD_MPLAYER_GUEST ||
			type == IDD_MPLAYER_GAME_LIST ||
			type == IDD_OPT_CTRL_SP ||
			type == IDD_OPT_CTRL_MP ||
			type == IDD_OPT_CTRL_INTERNET ||
			type == IDD_CHOOSE_MAP ||
			type == IDD_SINGLE_PLAYER ||
			type == IDD_SKIRMISH_GAME ||
			type == IDD_SOUND_OPTIONS_DIALOG ||
			type == IDD_SOUND_OPTIONS_DIALOG_LITE ||
			type == IDD_SINGLE_PLAYER_SCORE ||
			type == IDD_WDT_SELECT_FACTION ||
			type == IDD_WOL_BEGINNICK ||
			type == IDD_WOL_BUDDY_LIST ||
			type == IDD_WOL_GAMEOPT ||
			type == IDD_WOL_GUEST ||
			type == IDD_WOL_LOGIN_LIMITED ||
			type == IDD_WOL_WELCOME_LIMITED ||
			type == IDD_WOL_MYINFO ||
			type == IDD_WOL_OPTIONS ||
			type == IDD_WOL_CUSTOM_MATCH ||
			type == IDD_WOL_LOGIN_SERVERS ||
			type == IDD_WOL_LOGIN_FULL ||
			type == IDD_WOL_MATCHING ||
			type == IDD_WOL_NEWNICK ||
			type == IDD_WOL_NEWNICK_CONSENT ||
			type == IDD_WOL_NEWNICK_NEWSLETTER ||
			type == IDD_WOL_WELCOME ||
			type == IDD_WOL_AUTOLOGIN) && id == IDC_DIALOG_TITLE) {
		return 8;
	}
	if ((type == IDD_MPLAYER_HOST ||
			type == IDD_MPLAYER_GUEST ||
			type == IDD_SKIRMISH_GAME ||
			type == IDD_WOL_GAMEOPT ||
			type == IDD_WOL_GUEST ||
			type == IDD_CAMPAIGN_SCORE) && (id == IDC_GAME_MODE_NAME ||
			id == IDC_SCENARIONAME)) {
		return 8;
	}
	if (type == IDD_SINGLE_PLAYER_SCORE || type == IDD_CAMPAIGN_END_SCORE) {
		if (id == IDC_SCORE_MESSAGE) {
			return 0x10;
		}
		if (id == IDC_SCORE_TITLE ||
			id == IDC_SCORE_KILLS_LABEL ||
			id == IDC_SCORE_HEADS_TAKEN ||
			id == IDC_SCORE_PAR_TIME_LABEL ||
			id == IDC_SCORE_PAR_TIME ||
			id == IDC_SCORE_YOUR_TIME_LABEL ||
			id == IDC_SCORE_YOUR_TIME ||
			id == IDC_CAMPAIGN_NAME ||
			id == IDC_CAMPAIGN_LABEL ||
			id == IDC_CAMPAIGN_DIFFICULTY ||
			id == IDC_MPSCORE_TIME) {
			return 8;
		}
		if (id == IDC_END_PLAYER_LABEL ||
			id == IDC_END_KILLS_LABEL ||
			id == IDC_END_LOSSES_LABEL ||
			id == IDC_END_BUILT_LABEL ||
			id == IDC_END_TOTAL_LABEL) {
			return 0x10;
		}
		if (Is_Quick_Control_B(id)) {
			return 0x20;
		}
	}
	if (type == IDD_MPSCORE || type == IDD_CAMPAIGN_SCORE) {
		if (id == IDC_MPSCORE_GAME ||
			id == IDC_MPSCORE_TIME ||
			id == IDC_CAMPAIGN_NAME ||
			id == IDC_MPSCORE_MAP_NAME ||
			id == IDC_CAMPAIGN_DIFFICULTY ||
			id == IDC_SCORE_PLAYER_LABEL ||
			id == IDC_SCORE_KILLS_LABEL ||
			id == IDC_SCORE_LOSSES_LABEL ||
			id == IDC_SCORE_BUILT_LABEL ||
			id == IDC_SCORE_TOTAL_LABEL ||
			id == IDC_STATUS ||
			id == IDC_PLAYER1 ||
			id == IDC_PLAYER2 ||
			id == IDC_PLAYER3 ||
			id == IDC_PLAYER4 ||
			id == IDC_PLAYER5 ||
			id == IDC_PLAYER6 ||
			id == IDC_PLAYER7 ||
			id == IDC_PLAYER8) {
			return 0x20;
		}
		if (Is_Quick_Control_D(id)) {
			return 0x40;
		}
	}
	if (Is_Owner_Draw_Message(type) && id == IDC_TOOLTIP_TEXT) {
		return 0x10;
	}
	return 8;
}

namespace OwnerDraw { int __fastcall GetDialogID(HWND dialog); }

// FUNCTION: GAMEMD 0x006023F0
int Typed_Char_Sound(HWND dialog, HWND control)
{
	int type = OwnerDraw::GetDialogID(dialog);
	int id = GetDlgCtrlID(control);
	return (Has_Main_Screen_Animation(type) && id == IDC_SCORE_MESSAGE) ? Rule->MessageCharTyped : -1;
}

inline bool Is_Local_Dialog_Type(int type)
{
	return type == IDD_BRIEFING || type == IDD_CAMPAIGN || type == IDD_OPT_KEYBOARD || type == IDD_DIPLOMACY || type == IDD_OPT_DISPLAY || type == IDD_OPT_CTRL_GAME_MP || type == IDD_OPT_CTRL_GAME_SP || type == IDD_RANDOM_MAP || type == IDD_MAIN_MENU || type == IDD_OPT_MAIN || type == IDD_MISSION_DELETE || type == IDD_MISSION_LOAD || type == IDD_MISSION_SAVE || type == IDD_CAMPAIGN_END_SCORE || type == IDD_MOVIES_AND_CREDITS || type == IDD_MOVIE_LIST || type == IDD_CAMPAIGN_SCORE || type == IDD_OPT_IPX || type == IDD_MPSCORE || type == IDD_MPLAYER_HOST || type == IDD_MPLAYER_GUEST || type == IDD_MPLAYER_GAME_LIST || type == IDD_OPT_CTRL_SP || type == IDD_OPT_CTRL_MP || type == IDD_OPT_CTRL_INTERNET || type == IDD_CHOOSE_MAP || type == IDD_SINGLE_PLAYER || type == IDD_SKIRMISH_GAME || type == IDD_SOUND_OPTIONS_DIALOG || type == IDD_SOUND_OPTIONS_DIALOG_LITE || type == IDD_SINGLE_PLAYER_SCORE;
}

inline bool Is_General_Dialog_Type(int type)
{
	return Is_Local_Dialog_Type(type) || Is_Owner_Draw_Subset_Message(type);
}

inline bool Is_Flag_Control_B(int type, int id)
{
	return Has_Button_Animation(type) && (id == IDC_GAME_MODE_NAME ||
			id == IDC_SCENARIONAME);
}

// FUNCTION: GAMEMD 0x00602490
bool Is_Text_Reveal_Control(HWND dialog, HWND control)
{
	OwnerDraw::WinData *data = NULL;
	int type;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		type = data->DialogID;
	} else {
		type = 0;
	}
	int id = GetDlgCtrlID(control);
	if (Is_General_Dialog_Type(type) && id == IDC_DIALOG_TITLE) {
		return true;
	}
	bool flag_control = Is_Flag_Control_B(type, id);
	if (flag_control) {
		return true;
	}
	if (Has_Main_Screen_Animation(type) && (Is_Quick_Control_A(id) ||
			id == IDC_CAMPAIGN_NAME ||
			id == IDC_CAMPAIGN_LABEL ||
			id == IDC_CAMPAIGN_DIFFICULTY ||
			id == IDC_MPSCORE_TIME ||
			id == IDC_END_FIRST_PLACE_LABEL ||
			id == IDC_END_SECOND_PLACE_LABEL ||
			id == IDC_END_PLAYER_LABEL ||
			id == IDC_END_KILLS_LABEL ||
			id == IDC_END_LOSSES_LABEL ||
			id == IDC_END_BUILT_LABEL ||
			id == IDC_END_TOTAL_LABEL ||
			(id == IDC_PLAYER1 ||
			 id == IDC_PLAYER2 ||
			 id == IDC_MPSCORE_KILLS1 ||
			 id == IDC_MPSCORE_KILLS2 ||
			 id == IDC_MPSCORE_LOST1 ||
			 id == IDC_MPSCORE_LOST2 ||
			 id == IDC_MPSCORE_BUILT1 ||
			 id == IDC_MPSCORE_BUILT2 ||
			 id == IDC_MPSCORE_SCORE1 ||
			 id == IDC_MPSCORE_SCORE2 ||
			 id == IDC_END_FIRST_NAME ||
			 id == IDC_END_SECOND_NAME ||
			 id == IDC_END_FIRST_SCORE ||
			 id == IDC_END_SECOND_SCORE))) {
		return true;
	}
	if (Has_Score_Animation(type) && (id == IDC_MPSCORE_GAME ||
			id == IDC_MPSCORE_TIME ||
			id == IDC_SCORE_PLAYER_LABEL ||
			id == IDC_SCORE_KILLS_LABEL ||
			id == IDC_SCORE_LOSSES_LABEL ||
			id == IDC_SCORE_BUILT_LABEL ||
			id == IDC_SCORE_TOTAL_LABEL ||
			id == IDC_STATUS ||
			id == IDC_PLAYER1 ||
			id == IDC_PLAYER2 ||
			id == IDC_PLAYER3 ||
			id == IDC_PLAYER4 ||
			id == IDC_PLAYER5 ||
			id == IDC_PLAYER6 ||
			id == IDC_PLAYER7 ||
			id == IDC_PLAYER8 ||
			id == IDC_MPSCORE_KILLS1 ||
			id == IDC_MPSCORE_KILLS2 ||
			id == IDC_MPSCORE_KILLS3 ||
			id == IDC_MPSCORE_KILLS4 ||
			id == IDC_MPSCORE_KILLS5 ||
			id == IDC_MPSCORE_KILLS6 ||
			id == IDC_MPSCORE_KILLS7 ||
			id == IDC_MPSCORE_KILLS8 ||
			id == IDC_MPSCORE_LOST1 ||
			id == IDC_MPSCORE_LOST2 ||
			id == IDC_MPSCORE_LOST3 ||
			id == IDC_MPSCORE_LOST4 ||
			id == IDC_MPSCORE_LOST5 ||
			id == IDC_MPSCORE_LOST6 ||
			id == IDC_MPSCORE_LOST7 ||
			id == IDC_MPSCORE_LOST8 ||
			id == IDC_MPSCORE_BUILT1 ||
			id == IDC_MPSCORE_BUILT2 ||
			id == IDC_MPSCORE_BUILT3 ||
			id == IDC_MPSCORE_BUILT4 ||
			id == IDC_MPSCORE_BUILT5 ||
			id == IDC_MPSCORE_BUILT6 ||
			id == IDC_MPSCORE_BUILT7 ||
			id == IDC_MPSCORE_BUILT8 ||
			id == IDC_MPSCORE_SCORE1 ||
			id == IDC_MPSCORE_SCORE2 ||
			id == IDC_MPSCORE_SCORE3 ||
			id == IDC_MPSCORE_SCORE4 ||
			id == IDC_MPSCORE_SCORE5 ||
			id == IDC_MPSCORE_SCORE6 ||
			id == IDC_MPSCORE_SCORE7 ||
			id == IDC_MPSCORE_SCORE8 ||
			id == IDC_CAMPAIGN_STATUS1 ||
			id == IDC_CAMPAIGN_STATUS2 ||
			id == IDC_CAMPAIGN_STATUS3 ||
			id == IDC_CAMPAIGN_STATUS4 ||
			id == IDC_CAMPAIGN_STATUS5 ||
			id == IDC_CAMPAIGN_STATUS6 ||
			id == IDC_CAMPAIGN_STATUS7 ||
			id == IDC_CAMPAIGN_STATUS8 ||
			id == IDC_CAMPAIGN_NAME ||
			id == IDC_CAMPAIGN_DIFFICULTY ||
			id == IDC_MPSCORE_MAP_NAME ||
			id == IDC_CAMPAIGN_LABEL)) {
		return true;
	}
	if (Is_Owner_Draw_Message(type) && id == IDC_TOOLTIP_TEXT && !Session.Is_In_Game()) {
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00602AE0
bool Is_Owner_Draw_Subset_Message(int type)
{
	return type == IDD_WDT_SELECT_FACTION ||
		type == IDD_WOL_BEGINNICK ||
		type == IDD_WOL_BUDDY_LIST ||
		type == IDD_WOL_GAMEOPT ||
		type == IDD_WOL_GUEST ||
		type == IDD_WOL_LOGIN_LIMITED ||
		type == IDD_WOL_WELCOME_LIMITED ||
		type == IDD_WOL_MYINFO ||
		type == IDD_WOL_OPTIONS ||
		type == IDD_WOL_CUSTOM_MATCH ||
		type == IDD_WOL_LOGIN_SERVERS ||
		type == IDD_WOL_LOGIN_FULL ||
		type == IDD_WOL_MATCHING ||
		type == IDD_WOL_NEWNICK ||
		type == IDD_WOL_NEWNICK_CONSENT ||
		type == IDD_WOL_NEWNICK_NEWSLETTER ||
		type == IDD_WOL_WELCOME ||
		type == IDD_WOL_AUTOLOGIN;
}

// FUNCTION: GAMEMD 0x00602B90
bool Is_Special_Control(HWND dialog, HWND control)
{
	OwnerDraw::WinData *data = NULL;
	int type;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		type = data->DialogID;
	} else {
		type = 0;
	}
	int id = GetDlgCtrlID(control);

	if (type == IDD_MPLAYER_HOST || type == IDD_MPLAYER_GUEST || type == IDD_WOL_GAMEOPT || type == IDD_WOL_GUEST || type == IDD_CAMPAIGN_SCORE) {
		if (id == IDC_READY1 ||
		id == IDC_READY2 ||
		id == IDC_READY3 ||
		id == IDC_READY4 ||
		id == IDC_READY5 ||
		id == IDC_READY6 ||
		id == IDC_READY7 ||
		id == IDC_READY8) {
			return true;
		}
	}
	if (type == IDD_SKIRMISH_GAME || type == IDD_MPLAYER_HOST || type == IDD_MPLAYER_GUEST || type == IDD_WOL_GAMEOPT || type == IDD_WOL_GUEST) {
		if (id == IDC_FLAG1 ||
		id == IDC_FLAG2 ||
		id == IDC_FLAG3 ||
		id == IDC_FLAG4 ||
		id == IDC_FLAG5 ||
		id == IDC_FLAG6 ||
		id == IDC_FLAG7 ||
		id == IDC_FLAG8) {
			return true;
		}
	}
	if (type == IDD_WOL_GAMEOPT || type == IDD_WOL_GUEST) {
		if (id == IDC_PING1 ||
		id == IDC_PING2 ||
		id == IDC_PING3 ||
		id == IDC_PING4 ||
		id == IDC_PING5 ||
		id == IDC_PING6 ||
		id == IDC_PING7 ||
		id == IDC_PING8) {
			return true;
		}
	}
	if (type == IDD_CAMPAIGN_SCORE) {
		if (id == 0x77f || id == IDC_FLAG2) {
			return true;
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00602D70
bool Is_Unused_Control(HWND dialog, HWND control)
{
	OwnerDraw::GetDialogID(dialog);
	GetDlgCtrlID(control);
	return false;
}

inline bool Is_Sidebar_Dialog(int type)
{
	return type == IDD_CAMPAIGN ||
		type == IDD_OPT_DISPLAY ||
		type == IDD_OPT_CTRL_GAME_SP ||
		type == IDD_MAIN_MENU ||
		type == IDD_OPT_MAIN ||
		type == IDD_MOVIES_AND_CREDITS ||
		type == IDD_MOVIE_LIST ||
		type == IDD_OPT_IPX ||
		type == IDD_MPLAYER_GAME_LIST ||
		type == IDD_SINGLE_PLAYER ||
		type == IDD_SOUND_OPTIONS_DIALOG_LITE ||
		type == IDD_WDT_SELECT_FACTION ||
		type == IDD_WOL_ADD_BUDDY_QUERY ||
		type == IDD_WOL_AUTOLOGIN ||
		type == IDD_WOL_BEGINNICK ||
		type == IDD_WOL_BUDDY_LIST ||
		type == IDD_WOL_LOGIN_LIMITED ||
		type == IDD_WOL_WELCOME_LIMITED ||
		type == IDD_WDT_LOCATION ||
		type == IDD_WOL_LOGIN_FULL ||
		type == IDD_WOL_MATCHING ||
		type == IDD_WOL_MYINFO ||
		type == IDD_WOL_NEWNICK ||
		type == IDD_WOL_NEWNICK_CONSENT ||
		type == IDD_WOL_NEWNICK_NEWSLETTER ||
		type == IDD_WOL_OPTIONS ||
		type == IDD_WOL_WELCOME ||
		type == IDD_MPSCORE ||
		type == IDD_CAMPAIGN_SCORE ||
		type == IDD_CAMPAIGN_END_SCORE;
}

// FUNCTION: GAMEMD 0x00602DD0
bool Is_Typed_Control(HWND dialog, HWND control)
{
	int type = OwnerDraw::GetDialogID(dialog);
	int id = GetDlgCtrlID(control);

	if (Is_Sidebar_Dialog(type) && id == IDC_TOP_PANEL_ANIMATION) {
		return true;
	}
	if (type == IDD_CAMPAIGN && (id == IDC_CAMPAIGN_ALLIED || id == IDC_CAMPAIGN_SOVIET || id == IDC_CAMPAIGN_BOOT_CAMP)) {
		return true;
	}
	if (type == IDD_SINGLE_PLAYER_SCORE && id == IDC_SCORE_MOVIE) {
		return true;
	}
	if (type == IDD_CAMPAIGN_END_SCORE && id == IDC_SCORE_MOVIE) {
		return true;
	}
	if (type == IDD_WOL_WAITING && id == IDC_WAIT_ANIMATION) {
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00602FE0
int Control_Slot_Count(HWND dialog, HWND control)
{
	OwnerDraw::WinData *data = NULL;

	OwnerDraw::Dialogs.getPointer(dialog, &data);
	GetDlgCtrlID(control);
	return 12;
}

inline OwnerDraw::WinData *Find_Data(HWND window)
{
	OwnerDraw::WinData *data = NULL;
	OwnerDraw::Dialogs.getPointer(window, &data);
	return data;
}


// FUNCTION: GAMEMD 0x00603040
int Control_Sound_Slot(HWND dialog, HWND control)
{
	OwnerDraw::WinData *data = Find_Data(dialog);
	int type = data ? data->DialogID : 0;
	int id = GetDlgCtrlID(control);

	if (Is_Sidebar_Dialog(type) && id == IDC_TOP_PANEL_ANIMATION) {
		return 0x25;
	}
	if (type == IDD_MPLAYER_HOST || type == IDD_MPLAYER_GUEST || type == IDD_WOL_GAMEOPT || type == IDD_WOL_GUEST || type == IDD_SKIRMISH_GAME || type == IDD_CAMPAIGN_SCORE) {
		if (id == IDC_GAME_MODE_NAME || id == IDC_SCENARIONAME) {
			return 0xe;
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x00603240
int Is_Typed_Control_Int(HWND dialog, HWND control)
{
	OwnerDraw::WinData *data = NULL;
	int type;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		type = data->DialogID;
	} else {
		type = 0;
	}
	int id = GetDlgCtrlID(control);

	if (type == IDD_CAMPAIGN ||
		type == IDD_OPT_DISPLAY ||
		type == IDD_OPT_CTRL_GAME_SP ||
		type == IDD_MAIN_MENU ||
		type == IDD_OPT_MAIN ||
		type == IDD_MOVIES_AND_CREDITS ||
		type == IDD_MOVIE_LIST ||
		type == IDD_OPT_IPX ||
		type == IDD_MPLAYER_GAME_LIST ||
		type == IDD_SINGLE_PLAYER ||
		type == IDD_SOUND_OPTIONS_DIALOG_LITE ||
		type == IDD_WDT_SELECT_FACTION ||
		type == IDD_WOL_ADD_BUDDY_QUERY ||
		type == IDD_WOL_AUTOLOGIN ||
		type == IDD_WOL_BEGINNICK ||
		type == IDD_WOL_BUDDY_LIST ||
		type == IDD_WOL_LOGIN_LIMITED ||
		type == IDD_WOL_WELCOME_LIMITED ||
		type == IDD_WDT_LOCATION ||
		type == IDD_WOL_LOGIN_FULL ||
		type == IDD_WOL_MATCHING ||
		type == IDD_WOL_MYINFO ||
		type == IDD_WOL_NEWNICK ||
		type == IDD_WOL_NEWNICK_CONSENT ||
		type == IDD_WOL_NEWNICK_NEWSLETTER ||
		type == IDD_WOL_OPTIONS ||
		type == IDD_WOL_WELCOME ||
		type == IDD_MPSCORE ||
		type == IDD_CAMPAIGN_SCORE ||
		type == IDD_CAMPAIGN_END_SCORE) {
		if (id == IDC_TOP_PANEL_ANIMATION) {
			return 1;
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x006033F0
int Control_Volume(HWND dialog, HWND control)
{
	OwnerDraw::WinData *data = NULL;
	int type;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		type = data->DialogID;
	} else {
		type = 0;
	}
	int id = GetDlgCtrlID(control);
	if ((type == IDD_CAMPAIGN ||
		type == IDD_OPT_DISPLAY ||
		type == IDD_OPT_CTRL_GAME_SP ||
		type == IDD_MAIN_MENU ||
		type == IDD_OPT_MAIN ||
		type == IDD_MOVIES_AND_CREDITS ||
		type == IDD_MOVIE_LIST ||
		type == IDD_OPT_IPX ||
		type == IDD_MPLAYER_GAME_LIST ||
		type == IDD_SINGLE_PLAYER ||
		type == IDD_SOUND_OPTIONS_DIALOG_LITE ||
		type == IDD_WDT_SELECT_FACTION ||
		type == IDD_WOL_ADD_BUDDY_QUERY ||
		type == IDD_WOL_AUTOLOGIN ||
		type == IDD_WOL_BEGINNICK ||
		type == IDD_WOL_BUDDY_LIST ||
		type == IDD_WOL_LOGIN_LIMITED ||
		type == IDD_WOL_WELCOME_LIMITED ||
		type == IDD_WDT_LOCATION ||
		type == IDD_WOL_LOGIN_FULL ||
		type == IDD_WOL_MATCHING ||
		type == IDD_WOL_MYINFO ||
		type == IDD_WOL_NEWNICK ||
		type == IDD_WOL_NEWNICK_CONSENT ||
		type == IDD_WOL_NEWNICK_NEWSLETTER ||
		type == IDD_WOL_OPTIONS ||
		type == IDD_WOL_WELCOME ||
		type == IDD_MPSCORE ||
		type == IDD_CAMPAIGN_SCORE ||
		type == IDD_CAMPAIGN_END_SCORE) && id == IDC_TOP_PANEL_ANIMATION) {
		return 100;
	}
	if (type == IDD_CAMPAIGN && id == IDC_CAMPAIGN_ALLIED) {
		return 100;
	}
	if (type == IDD_CAMPAIGN && id == IDC_CAMPAIGN_SOVIET) {
		return 100;
	}
	if (type == IDD_CAMPAIGN && id == IDC_CAMPAIGN_BOOT_CAMP) {
		return 100;
	}
	if (type == IDD_SINGLE_PLAYER_SCORE && id == IDC_SCORE_MOVIE) {
		return 100;
	}
	if (type == IDD_CAMPAIGN_END_SCORE && id == IDC_SCORE_MOVIE) {
		return 100;
	}
	if (type == IDD_WOL_WAITING && id == IDC_WAIT_ANIMATION) {
		return 50;
	}
	return 0;
}

ConvertClass *Get_Shell_Converter(void);
ConvertClass *Get_Shell2_Converter(void);
ConvertClass *Get_FS_Allied_Converter(void);
ConvertClass *Get_FS_Soviet_Converter(void);
ConvertClass *Get_Side_Score_Screen_Converter(void);
ConvertClass *Get_Wait_Cylo_Converter(void);

// FUNCTION: GAMEMD 0x006035F0
ConvertClass *Get_Static_Drawer(HWND dialog, HWND control)
{
	OwnerDraw::WinData *data = NULL;
	int type;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		type = data->DialogID;
	} else {
		type = 0;
	}
	int id = GetDlgCtrlID(control);
	ConvertClass *drawer = Get_Shell_Converter();

	if (type == IDD_CAMPAIGN ||
		type == IDD_OPT_DISPLAY ||
		type == IDD_OPT_CTRL_GAME_SP ||
		type == IDD_MAIN_MENU ||
		type == IDD_OPT_MAIN ||
		type == IDD_MOVIES_AND_CREDITS ||
		type == IDD_MOVIE_LIST ||
		type == IDD_OPT_IPX ||
		type == IDD_MPLAYER_GAME_LIST ||
		type == IDD_SINGLE_PLAYER ||
		type == IDD_SOUND_OPTIONS_DIALOG_LITE ||
		type == IDD_WDT_SELECT_FACTION ||
		type == IDD_WOL_ADD_BUDDY_QUERY ||
		type == IDD_WOL_AUTOLOGIN ||
		type == IDD_WOL_BEGINNICK ||
		type == IDD_WOL_BUDDY_LIST ||
		type == IDD_WOL_LOGIN_LIMITED ||
		type == IDD_WOL_WELCOME_LIMITED ||
		type == IDD_WDT_LOCATION ||
		type == IDD_WOL_LOGIN_FULL ||
		type == IDD_WOL_MATCHING ||
		type == IDD_WOL_MYINFO ||
		type == IDD_WOL_NEWNICK ||
		type == IDD_WOL_NEWNICK_CONSENT ||
		type == IDD_WOL_NEWNICK_NEWSLETTER ||
		type == IDD_WOL_OPTIONS ||
		type == IDD_WOL_WELCOME ||
		type == IDD_MPSCORE ||
		type == IDD_CAMPAIGN_SCORE ||
		type == IDD_CAMPAIGN_END_SCORE) {
		if (id == IDC_TOP_PANEL_ANIMATION) {
			drawer = Get_Shell2_Converter();
		}
	}
	if (type == IDD_CAMPAIGN) {
		if (id == IDC_CAMPAIGN_ALLIED) {
			return Get_FS_Allied_Converter();
		}
		if (id == IDC_CAMPAIGN_SOVIET) {
			return Get_FS_Soviet_Converter();
		}
	}
	if (type == IDD_SINGLE_PLAYER_SCORE) {
		if (id == IDC_SCORE_MOVIE) {
			return Get_Side_Score_Screen_Converter();
		}
		return drawer;
	}
	if (type == IDD_CAMPAIGN_END_SCORE) {
		if (id == IDC_SCORE_MOVIE) {
			return Get_Side_Score_Screen_Converter();
		}
		return drawer;
	}
	if (type == IDD_WOL_WAITING) {
		if (id == IDC_WAIT_ANIMATION) {
			return Get_Wait_Cylo_Converter();
		}
	}
	return drawer;
}

extern SHPStruct *FSAlliedShape;
extern SHPStruct *FSSovietShape;
extern SHPStruct *SideScoreScreenAnimShape;
extern SHPStruct *WaitCyloAnimShape;

// FUNCTION: GAMEMD 0x00603810
int Control_Image(HWND dialog, HWND control)
{
	OwnerDraw::WinData *data = NULL;
	OwnerDraw::Dialogs.getPointer(dialog, &data);
	GetDlgCtrlID(control);
	return 0;
}

// FUNCTION: GAMEMD 0x00603870
SHPStruct *Control_Animation_Shape(HWND dialog, HWND control, bool &allocated)
{
	OwnerDraw::WinData *data = NULL;
	int type;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		type = data->DialogID;
	} else {
		type = 0;
	}
	int id = GetDlgCtrlID(control);

	if (type == IDD_CAMPAIGN ||
		type == IDD_OPT_DISPLAY ||
		type == IDD_OPT_CTRL_GAME_SP ||
		type == IDD_MAIN_MENU ||
		type == IDD_OPT_MAIN ||
		type == IDD_MOVIES_AND_CREDITS ||
		type == IDD_MOVIE_LIST ||
		type == IDD_OPT_IPX ||
		type == IDD_MPLAYER_GAME_LIST ||
		type == IDD_SINGLE_PLAYER ||
		type == IDD_SOUND_OPTIONS_DIALOG_LITE ||
		type == IDD_WDT_SELECT_FACTION ||
		type == IDD_WOL_ADD_BUDDY_QUERY ||
		type == IDD_WOL_AUTOLOGIN ||
		type == IDD_WOL_BEGINNICK ||
		type == IDD_WOL_BUDDY_LIST ||
		type == IDD_WOL_LOGIN_LIMITED ||
		type == IDD_WOL_WELCOME_LIMITED ||
		type == IDD_WDT_LOCATION ||
		type == IDD_WOL_LOGIN_FULL ||
		type == IDD_WOL_MATCHING ||
		type == IDD_WOL_MYINFO ||
		type == IDD_WOL_NEWNICK ||
		type == IDD_WOL_NEWNICK_CONSENT ||
		type == IDD_WOL_NEWNICK_NEWSLETTER ||
		type == IDD_WOL_OPTIONS ||
		type == IDD_WOL_WELCOME ||
		type == IDD_MPSCORE ||
		type == IDD_CAMPAIGN_SCORE ||
		type == IDD_CAMPAIGN_END_SCORE) {
		if (id == IDC_TOP_PANEL_ANIMATION) {
			return (SHPStruct *)FileSystem::LoadWholeFileEx(SDWRNANM_SHP_Filename, allocated);
		}
	}
	if (type == IDD_CAMPAIGN) {
		if (id == IDC_CAMPAIGN_ALLIED) {
			return FSAlliedShape;
		}
		if (id == IDC_CAMPAIGN_SOVIET) {
			return FSSovietShape;
		}
	}
	if (type == IDD_SINGLE_PLAYER_SCORE) {
		if (id == IDC_SCORE_MOVIE) {
			return SideScoreScreenAnimShape;
		}
	}
	if (type == IDD_CAMPAIGN_END_SCORE) {
		if (id == IDC_SCORE_MOVIE) {
			return SideScoreScreenAnimShape;
		}
	}
	if (type == IDD_WOL_WAITING) {
		if (id == IDC_WAIT_ANIMATION) {
			return WaitCyloAnimShape;
		}
	}
	return NULL;
}

namespace OwnerDraw {
bool __fastcall Classify_Popup_Dialog(HWND dialog);
}

bool __fastcall Has_Dimmed_Background(HWND control);

// FUNCTION: GAMEMD 0x00603AA0
int Control_Alpha(HWND dialog, HWND control)
{
	return OwnerDraw::Classify_Popup_Dialog(dialog) && Has_Dimmed_Background(control) ? 0xc0 : 0;
}

// FUNCTION: GAMEMD 0x00603D30
void Set_Control_Image(HWND dialog, Surface *surface)
{
	OwnerDraw::WinData *data = NULL;
	HWND key = dialog;

	if (OwnerDraw::Dialogs.getPointer(key, &data) && data != NULL) {
		data->StaticDrawMode = STATIC_DRAW_PCX;
		data->image = surface;
		InvalidateRect(dialog, NULL, TRUE);
	}
}

// FUNCTION: GAMEMD 0x00603DB0
LRESULT Set_Check_Box_Skinned(HWND window, bool value)
{
	return SendMessage(window, OD_SETSKINNED, 0, value & 0xff);
}

// FUNCTION: GAMEMD 0x00603DD0
LRESULT Set_Check_Box_Variant(HWND window, bool value)
{
	return SendMessage(window, OD_SETVARIANT, 0, value & 0xff);
}

// FUNCTION: GAMEMD 0x00603DF0
bool Get_Check_Box_Variant(HWND window)
{
	return SendMessage(window, OD_GETVARIANT, 0, 0) ? true : false;
}

// FUNCTION: GAMEMD 0x00603E10
LRESULT Item_From_Point(HWND window, int low, int high)
{
	return SendMessage(window, OD_ITEMFROMPOINT, 0, MAKELONG(low, high));
}

// FUNCTION: GAMEMD 0x00603E40
void Set_Tooltip_Variant(HWND dialog, int value)
{
	OwnerDraw::WinData *data = NULL;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		data->TooltipVariant = value;
	}
}

// FUNCTION: GAMEMD 0x00603EA0
int Get_Tooltip_Variant(HWND dialog)
{
	OwnerDraw::WinData *data = NULL;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		return data->TooltipVariant;
	}
	return -1;
}

// FUNCTION: GAMEMD 0x00603F00
WideWstring Get_Item_Tip_Text(HWND window, HWND control, int index)
{
	TooltipRequest request;
	request.Window = control;
	request.Index = index;
	SendMessage(window, OD_GETITEMTIPTEXT, 0, (LPARAM)&request);
	return request.Text;
}

// FUNCTION: GAMEMD 0x00603F60
WideWstring Get_Control_Tip_Text(HWND window, HWND control)
{
	TooltipRequest request;
	request.Window = control;
	request.Index = -1;
	SendMessage(window, OD_GETITEMTIPTEXT, 0, (LPARAM)&request);
	return request.Text;
}

// FUNCTION: GAMEMD 0x00603FC0
WideWstring Get_Item_Tip_Text_At(HWND window, HWND control, WORD low, WORD high)
{
	int index = SendMessage(control, OD_ITEMFROMPOINT, 0, MAKELONG(low, high));
	WideWstring text = Get_Item_Tip_Text(window, control, index);
	return text;
}

namespace OwnerDraw {
char const * __fastcall GetTooltipStringLabel(HWND dialog, HWND control);
}
extern char HostComboStartLabel[];

// FUNCTION: GAMEMD 0x00604060
WideWstring Control_Tooltip(HWND window, HWND control)
{
	char const * label = OwnerDraw::GetTooltipStringLabel(window, control);
	if (label != NULL) {
		return WideWstring(StringTable::LoadString(label, NULL, "D:\\ra2mdpost\\ownrdraw.cpp", 0x7a5));
	}
	return WideWstring(L"");
}



extern RGBClass AlliedButtonDisabledColor;
extern RGBClass SovietButtonDisabledColor;
extern RGBClass YuriButtonDisabledColor;

namespace Game { extern int ObserverMode; }
static int PCXInitialized;

// FUNCTION: GAMEMD 0x006040B0
char const * __fastcall OwnerDraw::GetTooltipStringLabel(HWND window, HWND control)
{
	int type = OwnerDraw::GetDialogID(window);
	int id = GetDlgCtrlID(control);
	if (id == 0) return NULL;
	if (id == -1) return NULL;
	if (type == IDD_MAIN_MENU) {
		if (id == IDC_SINGLE_PLAYER) {
			return "STT:MainButtonSinglePlayer";
		}
		if (id == IDC_WWONLINE) {
			return "STT:MainButtonWWOnline";
		}
		if (id == IDC_NETWORK) {
			return "STT:MainButtonNetwork";
		}
		if (id == IDC_BACK) {
			return "STT:MainButtonMovies";
		}
		if (id == IDC_OPTIONS) {
			return "STT:MainButtonOptions";
		}
		if (id == IDC_YURI_WEB_SITE) {
			return "STT:MainButtonYuriWebSite";
		}
		if (id == IDC_EXIT_GAME) {
			return "STT:MainButtonExitGamemd";
		}
	}
	else if (type == IDD_SINGLE_PLAYER) {
		if (id == IDC_NEW_CAMPAIGN) {
			return "STT:SingleButtonNewCampaign";
		}
		if (id == IDC_LOAD_SAVED_GAME) {
			return "STT:SingleButtonLoadSavedGame";
		}
		if (id == IDC_SKIRMISH) {
			return "STT:SingleButtonSkirmish";
		}
		if (id == IDC_BACK) {
			return "STT:SingleButtonBack";
		}
	}
	else if (type == IDD_CAMPAIGN) {
		if (id == IDC_CAMPAIGN_ALLIED) {
			return "STT:AlliedCampaignIcon";
		}
		if (id == IDC_CAMPAIGN_BOOT_CAMP) {
			return "STT:CampaignAnimTutorial";
		}
		if (id == IDC_CAMPAIGN_SOVIET) {
			return "STT:SovietCampaignIcon";
		}
		if (id == IDC_DIFFICULTY_SLIDER) {
			return "STT:CampaignSliderDifficulty";
		}
		if (id == IDC_CAMPAIGN_LOAD) {
			return "STT:CampaignButtonLoad";
		}
		if (id == IDC_LIST) {
			return "STT:CampaignList";
		}
		if (id == IDC_BACK) {
			return "STT:CampaignButtonBack";
		}
	}
	else if (type == IDD_MISSION_LOAD) {
		if (id == IDC_MISSION_LOAD_LIST) {
			return "STT:LoadList";
		}
		if (id == IDC_MISSION_LOAD) {
			return "STT:LoadButtonLoad";
		}
		if (id == IDC_BACK) {
			return "STT:LoadButtonBack";
		}
	}
	else if (type == IDD_SKIRMISH_GAME) {
		if (id == IDC_PLAYER_NAME) {
			return "STT:SkirmishEditPlayer";
		}
		if (id == IDC_SKIRMISH_AI1 || id == IDC_SKIRMISH_AI2 || id == IDC_SKIRMISH_AI3 || id == IDC_SKIRMISH_AI4 || id == IDC_SKIRMISH_AI5 || id == IDC_SKIRMISH_AI6 || id == IDC_SKIRMISH_AI7) {
			return "STT:SkirmishComboAIPlayer";
		}
		if (id == IDC_FLAG1 || id == IDC_FLAG2 || id == IDC_FLAG3 || id == IDC_FLAG4 || id == IDC_FLAG5 || id == IDC_FLAG6 || id == IDC_FLAG7 || id == IDC_FLAG8) {
			return "STT:SkirmishPictureFlag";
		}
		if (id == IDC_SIDE1 || id == IDC_SIDE2 || id == IDC_SIDE3 || id == IDC_SIDE4 || id == IDC_SIDE5 || id == IDC_SIDE6 || id == IDC_SIDE7 || id == IDC_SIDE8) {
			return "STT:SkirmishComboCountry";
		}
		if (id == IDC_COLOR1 || id == IDC_COLOR2 || id == IDC_COLOR3 || id == IDC_COLOR4 || id == IDC_COLOR5 || id == IDC_COLOR6 || id == IDC_COLOR7 || id == IDC_COLOR8) {
			return "STT:SkirmishComboColor";
		}
		if (id == IDC_START1 || id == IDC_START2 || id == IDC_START3 || id == IDC_START4 || id == IDC_START5 || id == IDC_START6 || id == IDC_START7 || id == IDC_START8) {
			return HostComboStartLabel;
		}
		if (id == IDC_TEAM1 || id == IDC_TEAM2 || id == IDC_TEAM3 || id == IDC_TEAM4 || id == IDC_TEAM5 || id == IDC_TEAM6 || id == IDC_TEAM7 || id == IDC_TEAM8) {
			return "STT:HostComboTeam";
		}
		if (id == IDC_GAME_SPEED_SLIDER) {
			return "STT:SkirmishSliderSpeed";
		}
		if (id == IDC_SKIRMISH_CREDITS) {
			return "STT:SkirmishSliderCredits";
		}
		if (id == IDC_SKIRMISH_UNITCOUNT) {
			return "STT:SkirmishSliderUnit";
		}
		if (id == IDC_MULTIMAP) {
			return "STT:SkirmishButtonChooseMap";
		}
		if (id == IDC_MCV_REPACKS) {
			return "STT:SkirmishCBoxRedeploys";
		}
		if (id == IDC_SHORT_GAME) {
			return "STT:SkirmishCBoxShortGame";
		}
		if (id == IDC_SUPER_WEAPONS) {
			return "STT:SkirmishCBoxSWAllowed";
		}
		if (id == IDC_BUILD_OFF_ALLY) {
			return "STT:SkirmishCBoxBuildOffAlly";
		}
		if (id == IDC_CRATES_APPEAR) {
			return "STT:SkirmishCBoxCrates";
		}
		if (id == IDC_PREVIEW_FRAME) {
			return "STT:SkirmishMapThumbnail";
		}
		if (id == IDC_GAME_MODE_NAME) {
			return "STT:SkirmishLabelGameType";
		}
		if (id == IDC_SCENARIONAME) {
			return "STT:SkirmishLabelScenario";
		}
		if (id == IDC_START_GAME) {
			return "STT:SkirmishButtonStartGame";
		}
		if (id == IDC_CANCEL) {
			return "STT:SkirmishButtonBack";
		}
	}
	else if (type == IDD_MPLAYER_GAME_LIST) {
		if (id == IDC_YOURNAME) {
			return "STT:LobbyEditYourName";
		}
		if (id == IDC_USERS) {
			return "STT:LobbyListUsers";
		}
		if (id == IDC_GAMELIST) {
			return "STT:LobbyListGames";
		}
		if (id == IDC_PMESSAGES) {
			return "STT:LobbyEditOutput";
		}
		if (id == IDC_INPUT) {
			return "STT:LobbyEditInput";
		}
		if (id == IDC_MPLAYER_NEW) {
			return "STT:LobbyButtonNew";
		}
		if (id == IDC_MPLAYER_JOIN) {
			if (!Game::ObserverMode) {
				return "STT:LobbyButtonJoin";
			}
			return "STT:LobbyButtonObserve";
		}
		if (id == IDC_OBSERVER_CHECK) {
			return "STT:ObserverToggle";
		}
		if (id == IDC_MPLAYER_OBSERVE) {
			return "STT:LobbyButtonObserve";
		}
		if (id == IDC_CANCEL) {
			return "STT:LobbyButtonBack";
		}
	}
	else if (type == IDD_MPLAYER_HOST || type == IDD_WOL_GAMEOPT) {
		if (id == IDC_READY1 || id == IDC_READY2 || id == IDC_READY3 || id == IDC_READY4 || id == IDC_READY5 || id == IDC_READY6 || id == IDC_READY7 || id == IDC_READY8) {
			return "STT:HostPictureAcceptance";
		}
		if (id == IDC_PLAYER1 || id == IDC_PLAYER2 || id == IDC_PLAYER3 || id == IDC_PLAYER4 || id == IDC_PLAYER5 || id == IDC_PLAYER6 || id == IDC_PLAYER7 || id == IDC_PLAYER8) {
			return "STT:HostComboPlayer";
		}
		if (id == IDC_FLAG1 || id == IDC_FLAG2 || id == IDC_FLAG3 || id == IDC_FLAG4 || id == IDC_FLAG5 || id == IDC_FLAG6 || id == IDC_FLAG7 || id == IDC_FLAG8) {
			return "STT:HostPictureFlag";
		}
		if (id == IDC_SIDE1 || id == IDC_SIDE2 || id == IDC_SIDE3 || id == IDC_SIDE4 || id == IDC_SIDE5 || id == IDC_SIDE6 || id == IDC_SIDE7 || id == IDC_SIDE8) {
			return "STT:HostComboCountry";
		}
		if (id == IDC_COLOR1 || id == IDC_COLOR2 || id == IDC_COLOR3 || id == IDC_COLOR4 || id == IDC_COLOR5 || id == IDC_COLOR6 || id == IDC_COLOR7 || id == IDC_COLOR8) {
			return "STT:HostComboColor";
		}
		if (id == IDC_START1 || id == IDC_START2 || id == IDC_START3 || id == IDC_START4 || id == IDC_START5 || id == IDC_START6 || id == IDC_START7 || id == IDC_START8) {
			return HostComboStartLabel;
		}
		if (id == IDC_TEAM1 || id == IDC_TEAM2 || id == IDC_TEAM3 || id == IDC_TEAM4 || id == IDC_TEAM5 || id == IDC_TEAM6 || id == IDC_TEAM7 || id == IDC_TEAM8) {
			return "STT:HostComboTeam";
		}
		if (id == IDC_GAME_SPEED_SLIDER) {
			return "STT:HostSliderSpeed";
		}
		if (id == IDC_CREDITS) {
			return "STT:HostSliderCredits";
		}
		if (id == IDC_UNITCOUNT) {
			return "STT:HostSliderUnit";
		}
		if (id == IDC_REDEPLOY_MCV) {
			return "STT:HostCBoxRedeploys";
		}
		if (id == IDC_SHORT_GAME) {
			return "STT:HostCBoxShortGame";
		}
		if (id == IDC_SUPER_WEAPONS) {
			return "STT:HostCBoxSWAllowed";
		}
		if (id == IDC_BUILD_OFF_ALLY) {
			return "STT:HostCBoxBuildOffAlly";
		}
		if (id == IDC_CRATES) {
			return "STT:HostCBoxCrates";
		}
		if (id == IDC_PMESSAGES) {
			return "STT:HostEditOutput";
		}
		if (id == IDC_INPUT) {
			return "STT:HostEditInput";
		}
		if (id == IDC_PREVIEW_FRAME) {
			return "STT:HostMapThumbnail";
		}
		if (id == IDC_SCENARIONAME) {
			return "STT:HostLabelScenario";
		}
		if (id == IDC_GO) {
			return "STT:HostButtonGo";
		}
		if (id == IDC_MULTIMAP) {
			return "STT:HostButtonChooseMap";
		}
		if (id == IDCANCEL) {
			if (type == IDD_WOL_GAMEOPT) {
				return "STT:WOLNewGameCancel";
			}
			return "STT:HostButtonBack";
		}
		if (id == IDC_PAGE) {
			return "STT:WOLPageButton";
		}
		if (id == IDC_ACTION) {
			return "STT:EmoteButton";
		}
	}
	else if (type == IDD_MPLAYER_GUEST || type == IDD_WOL_GUEST) {
		if (id == IDC_READY1 || id == IDC_READY2 || id == IDC_READY3 || id == IDC_READY4 || id == IDC_READY5 || id == IDC_READY6 || id == IDC_READY7 || id == IDC_READY8) {
			return "STT:GuestPictureAcceptance";
		}
		if (id == IDC_PLAYER1 || id == IDC_PLAYER2 || id == IDC_PLAYER3 || id == IDC_PLAYER4 || id == IDC_PLAYER5 || id == IDC_PLAYER6 || id == IDC_PLAYER7 || id == IDC_PLAYER8) {
			return "STT:GuestComboPlayer";
		}
		if (id == IDC_FLAG1 || id == IDC_FLAG2 || id == IDC_FLAG3 || id == IDC_FLAG4 || id == IDC_FLAG5 || id == IDC_FLAG6 || id == IDC_FLAG7 || id == IDC_FLAG8) {
			return "STT:GuestPictureFlag";
		}
		if (id == IDC_SIDE1 || id == IDC_SIDE2 || id == IDC_SIDE3 || id == IDC_SIDE4 || id == IDC_SIDE5 || id == IDC_SIDE6 || id == IDC_SIDE7 || id == IDC_SIDE8) {
			return "STT:GuestComboCountry";
		}
		if (id == IDC_COLOR1 || id == IDC_COLOR2 || id == IDC_COLOR3 || id == IDC_COLOR4 || id == IDC_COLOR5 || id == IDC_COLOR6 || id == IDC_COLOR7 || id == IDC_COLOR8) {
			return "STT:GuestComboColor";
		}
		if (id == IDC_START1 || id == IDC_START2 || id == IDC_START3 || id == IDC_START4 || id == IDC_START5 || id == IDC_START6 || id == IDC_START7 || id == IDC_START8) {
			return "STT:GuestComboStart";
		}
		if (id == IDC_TEAM1 || id == IDC_TEAM2 || id == IDC_TEAM3 || id == IDC_TEAM4 || id == IDC_TEAM5 || id == IDC_TEAM6 || id == IDC_TEAM7 || id == IDC_TEAM8) {
			return "STT:GuestComboTeam";
		}
		if (id == IDC_GAME_SPEED_SLIDER) {
			return "STT:GuestSliderSpeed";
		}
		if (id == IDC_CREDITS) {
			return "STT:GuestSliderCredits";
		}
		if (id == IDC_UNITCOUNT) {
			return "STT:GuestSliderUnit";
		}
		if (id == IDC_REDEPLOY_MCV) {
			return "STT:GuestCBoxRedeploys";
		}
		if (id == IDC_SHORT_GAME) {
			return "STT:GuestCBoxShortGame";
		}
		if (id == IDC_SUPER_WEAPONS) {
			return "STT:GuestCBoxSWAllowed";
		}
		if (id == IDC_BUILD_OFF_ALLY) {
			return "STT:GuestCBoxBuildOffAlly";
		}
		if (id == IDC_CRATES) {
			return "STT:GuestCBoxCrates";
		}
		if (id == IDC_PMESSAGES) {
			return "STT:GuestEditOutput";
		}
		if (id == IDC_INPUT) {
			return "STT:GuestEditInput";
		}
		if (id == IDC_PREVIEW_FRAME) {
			return "STT:GuestMapThumbnail";
		}
		if (id == IDC_SCENARIONAME) {
			return "STT:GuestLabelScenario";
		}
		if (id == IDC_ACCEPT) {
			return "STT:GuestButtonAccept";
		}
		if (id == IDCANCEL) {
			if (type == IDD_WOL_GUEST) {
				return "STT:WOLNewGameCancel";
			}
			return "STT:GuestButtonBack";
		}
		if (id == IDC_PAGE) {
			return "STT:WOLPageButton";
		}
		if (id == IDC_ACTION) {
			return "STT:EmoteButton";
		}
	}
	else if (type == IDD_MOVIES_AND_CREDITS) {
		if (id == IDC_SNEAK_PEEKS) {
			return "STT:OptionsButtonSneak";
		}
		if (id == IDC_PLAY_MOVIES) {
			return "STT:OptionsButtonMovies";
		}
		if (id == IDC_VIEW_CREDITS) {
			return "STT:OptionsButtonCredits";
		}
		if (id == IDC_BACK) {
			return "STT:OptionsButtonBack";
		}
	}
	else if (type == IDD_MOVIE_LIST) {
		if (id == IDC_PLAY_MOVIE) {
			return "GUI:PlayMovie";
		}
		if (id == IDC_BACK) {
			return "STT:MsnDltButtonBack";
		}
		if (id == IDC_MOVIE_LIST) {
			return "GUI:SelectMovie";
		}
	}
	else if (type == IDD_OPT_MAIN) {
		if (id == IDC_OPTMAIN_KEYBOARD) {
			return "STT:MainOptButtonKeyboard";
		}
		if (id == IDC_OPTMAIN_NETWORK) {
			return "STT:MainOptButtonNetwork";
		}
		if (id == IDC_BACK) {
			return "STT:MainOptButtonBack";
		}
		if (id == IDC_STRETCH_MOVIES) {
			return "STT:MainOptCBoxStretch";
		}
		if (id == IDC_DETAIL_LEVEL_SLIDER) {
			return "STT:MainOptSliderVisual";
		}
		if (id == IDC_OPTMAIN_RESOLUTION) {
			return "STT:MainOptComboModes";
		}
		if (id == IDC_GAME_SPEED_SLIDER) {
			return "STT:MainOptSliderSpeed";
		}
		if (id == IDC_DIFFICULTY_SLIDER) {
			return "STT:MainOptSliderDifficulty";
		}
		if (id == IDC_TARGET_LINES) {
			return "STT:MainOptCBoxTargetLines";
		}
		if (id == IDC_SHOW_HIDDEN) {
			return "STT:MainOptCBoxHidden";
		}
		if (id == IDC_TOOLTIPS) {
			return "STT:MainOptCBoxTooltips";
		}
		if (id == IDC_SCROLL_SPEED_SLIDER) {
			return "STT:MainOptSliderScroll";
		}
		if (id == IDC_SCROLL_COASTING) {
			return "STT:MainOptCBoxScrollCoasting";
		}
		if (id == IDC_MUSIC_VOLUME) {
			return "STT:MainOptSliderMusic";
		}
		if (id == IDC_SOUND_VOLUME) {
			return "STT:MainOptSliderSound";
		}
		if (id == IDC_VOICE_VOLUME) {
			return "STT:MainOptSliderVoice";
		}
	}
	else if (type == IDD_OPT_IPX) {
		if (id == IDC_IPX_NETCARD) {
			return "STT:MultiOptComboCard";
		}
		if (id == IDC_IPX_SOCKET) {
			return "STT:MultiOptEditSocketNum";
		}
		if (id == IDC_IPX_DESTNET) {
			return "STT:MultiOptEditDestAddr";
		}
		if (id == IDC_IPX_FIREWALL) {
			return "STT:MultiOptSendDelay";
		}
		if (id == IDC_IPX_PORT) {
			return "STT:MultiOptPortNumber";
		}
		if (id == IDOK) {
			return "STT:MultiOptButtonOk";
		}
		if (id == IDCANCEL) {
			return "STT:MultiOptButtonCancel";
		}
	}
	else if (type == IDD_OPT_KEYBOARD) {
		if (id == IDC_KEY_CATEGORY) {
			return "STT:KeyboardComboCategory";
		}
		if (id == IDC_KEY_DESCRIPTION_BOX) {
			return "STT:KeyboardGroupDescription";
		}
		if (id == IDC_KEY_COMMANDS) {
			return "STT:KeyboardListCommands";
		}
		if (id == IDC_KEY_CURRENT_SHORTCUT) {
			return "STT:KeyboardLabelShortcut";
		}
		if (id == IDC_KEY_ERROR) {
			return "STT:KeyboardLabelError";
		}
		if (id == IDC_KEY_HOTKEY) {
			return "STT:KeyboardEditEntry";
		}
		if (id == IDC_KEY_ASSIGN) {
			return "STT:KeyboardButtonAssign";
		}
		if (id == IDC_KEY_ASSIGNED_TO) {
			return "STT:KeyboardLabelAssigned";
		}
		if (id == IDC_KEY_RESET_ALL) {
			return "STT:KeyboardButtonResetAll";
		}
		if (id == IDC_BACK) {
			return "STT:KeyboardButtonBack";
		}
	}
	else if (type == IDD_BRIEFING) {
		if (id == IDC_BRIEFING_TEXT) {
			return "STT:BriefingLabelContent";
		}
		if (id == IDC_RETURN) {
			return "STT:BriefingButtonReturn";
		}
	}
	else if (type == IDD_MISSION_ABORT) {
		if (id == IDC_GOPTIONS_LEAVE) {
			int action = Get_Tooltip_Variant((HWND)control);
			if (action == ABORT_SURRENDER) return "STT:ConfirmExitButtonLeaveEx";
			if (action == ABORT_LEAVE) return "STT:ConfirmExitButtonLeave";
			return "STT:Empty";
		}
		if (id == IDC_GOPTIONS_RESTART) {
			int action = Get_Tooltip_Variant((HWND)control);
			if (action == ABORT_OBSERVE) return "STT:ConfirmExitButtonObserve";
			if (action == ABORT_RESTART) return "STT:ConfirmExitButtonRestart";
			return "STT:Empty";
		}
		if (id == IDC_BACK) {
			return "STT:ConfirmExitButtonResume";
		}
	}
	else if (type == IDD_OPT_CONFIRM_MODE) {
		if (id == IDC_TRY_MODE_OK) {
			return "STT:ConfirmModeButtonOk";
		}
		if (id == IDC_TRY_MODE_CANCEL) {
			return "STT:ConfirmModeButtonCancel";
		}
	}
	else if (type == IDD_DIPLOMACY) {
		if (id == IDC_DIPLOMACY_PLAYER1 || id == IDC_DIPLOMACY_PLAYER2 || id == IDC_DIPLOMACY_PLAYER3 || id == IDC_DIPLOMACY_PLAYER4 || id == IDC_DIPLOMACY_PLAYER5 || id == IDC_DIPLOMACY_PLAYER6 || id == IDC_DIPLOMACY_PLAYER7 || id == IDC_DIPLOMACY_PLAYER8) {
			return "STT:DiplomacyLabelPlayer";
		}
		if (id == IDC_DIPLOMACY_ALLY2 || id == IDC_DIPLOMACY_ALLY3 || id == IDC_DIPLOMACY_ALLY4 || id == IDC_DIPLOMACY_ALLY5 || id == IDC_DIPLOMACY_ALLY6 || id == IDC_DIPLOMACY_ALLY7 || id == IDC_DIPLOMACY_ALLY8) {
			return "STT:DiplomacyCBoxAllies";
		}
		if (id == IDC_DIPLOMACY_CHAT2 || id == IDC_DIPLOMACY_CHAT3 || id == IDC_DIPLOMACY_CHAT4 || id == IDC_DIPLOMACY_CHAT5 || id == IDC_DIPLOMACY_CHAT6 || id == IDC_DIPLOMACY_CHAT7 || id == IDC_DIPLOMACY_CHAT8) {
			return "STT:DiplomacyCBoxListeners";
		}
		if (id == IDC_DIPLOMACY_KILLS1 || id == IDC_DIPLOMACY_KILLS2 || id == IDC_DIPLOMACY_KILLS3 || id == IDC_DIPLOMACY_KILLS4 || id == IDC_DIPLOMACY_KILLS5 || id == IDC_DIPLOMACY_KILLS6 || id == IDC_DIPLOMACY_KILLS7 || id == IDC_DIPLOMACY_KILLS8) {
			return "STT:DiplomacyCBoxKills";
		}
		if (id == IDC_RETURN) {
			return "STT:DiplomacyButtonReturn";
		}
		if (id == IDC_TAUNTS_ON) {
			return "STT:TauntsOn";
		}
	}
	else if (type == IDD_OPT_CTRL_GAME_MP) {
		if (id == IDC_GAME_SPEED_SLIDER) {
			return "STT:IGGameOptSliderSpeed";
		}
		if (id == IDC_SCROLL_SPEED_SLIDER) {
			return "STT:IGGameOptSliderScroll";
		}
		if (id == IDC_DETAIL_LEVEL_SLIDER) {
			return "STT:IGGameOptSliderVisual";
		}
		if (id == IDC_TOOLTIPS) {
			return "STT:IGGameOptCBoxTooltips";
		}
		if (id == IDC_TARGET_LINES) {
			return "STT:IGGameOptCBoxTargetLines";
		}
		if (id == IDC_SHOW_HIDDEN) {
			return "STT:IGGameOptCBoxHidden";
		}
		if (id == IDC_SCROLL_COASTING) {
			return "STT:IGGameOptCBoxScrollCoast";
		}
		if (id == IDC_OPT_SOUND_BTN) {
			return "STT:IGGameOptButtonSound";
		}
		if (id == IDC_OPT_KEYBOARD_BTN) {
			return "STT:IGGameOptButtonKeyboard";
		}
		if (id == IDC_BACK) {
			return "STT:IGGameOptButtonBack";
		}
	}
	else if (type == IDD_RANDOM_MAP) {
		if (id == IDC_MAPGEN_MAP_TYPE) {
			return "STT:GenerateCBoxEnvironment";
		}
		if (id == IDC_MAPGEN_TIME_OF_DAY) {
			return "STT:GenerateCBoxTime";
		}
		if (id == IDC_MAPGEN_THEATER) {
			return "STT:GenerateCBoxTheater";
		}
		if (id == IDC_MAPGEN_MAP_SIZE) {
			return "STT:GenerateCBoxMapSize";
		}
		if (id == IDC_MAPGEN_RESOURCES) {
			return "STT:GenerateCBoxResources";
		}
		if (id == IDC_MAPGEN_PLAYERS) {
			return "STT:GenerateSliderNumPlayers";
		}
		if (id == IDC_MAPGEN_SURPRISE) {
			return "STT:GenerateButtonSurprise";
		}
		if (id == IDC_MAPGEN_PREVIEW) {
			return "STT:GenerateButtonPreview";
		}
		if (id == IDC_MAPGEN_LOAD) {
			return "STT:GenerateButtonLoadMap";
		}
		if (id == IDC_MAPGEN_SAVE) {
			return "STT:GenerateButtonSaveMap";
		}
		if (id == IDC_MAPGEN_DELETE) {
			return "STT:GenerateButtonDeleteMap";
		}
		if (id == IDC_USE_MAP) {
			return "STT:GenerateButtonUseMap";
		}
		if (id == IDC_CANCEL) {
			return "STT:GenerateButtonCancel";
		}
	}
	else if (type == IDD_MISSION_DELETE) {
		if (id == IDC_MISSION_DELETE_LIST) {
			return "STT:MsnDltListMission";
		}
		if (id == IDC_MISSION_DELETE) {
			return "STT:MsnDltButtonDelete";
		}
		if (id == IDC_BACK) {
			return "STT:MsnDltButtonBack";
		}
	}
	else if (type == IDD_MISSION_SAVE) {
		if (id == IDC_MISSION_SAVE_LIST) {
			return "STT:MsnSaveListMission";
		}
		if (id == IDC_MISSION_SAVE_DESC) {
			return "STT:MsnSaveEditName";
		}
		if (id == IDC_MISSION_SAVE) {
			return "STT:MsnSaveButtonSave";
		}
		if (id == IDC_BACK) {
			return "STT:MsnSaveButtonBack";
		}
	}
	else if (type == IDD_MPSCORE) {
		if (id == IDC_MPSCORE_GAME) {
			return "STT:MPScoreLabelGame";
		}
		if (id == IDC_MPSCORE_TIME) {
			return "STT:MPScoreLabelTime";
		}
		if (id == IDC_PLAYER1 || id == IDC_PLAYER2 || id == IDC_PLAYER3 || id == IDC_PLAYER4 || id == IDC_PLAYER5 || id == IDC_PLAYER6 || id == IDC_PLAYER7 || id == IDC_PLAYER8) {
			return "STT:MPScoreLabelPlayer";
		}
		if (id == IDC_MPSCORE_KILLS1 || id == IDC_MPSCORE_KILLS2 || id == IDC_MPSCORE_KILLS3 || id == IDC_MPSCORE_KILLS4 || id == IDC_MPSCORE_KILLS5 || id == IDC_MPSCORE_KILLS6 || id == IDC_MPSCORE_KILLS7 || id == IDC_MPSCORE_KILLS8) {
			return "STT:MPScoreLabelKills";
		}
		if (id == IDC_MPSCORE_LOST1 || id == IDC_MPSCORE_LOST2 || id == IDC_MPSCORE_LOST3 || id == IDC_MPSCORE_LOST4 || id == IDC_MPSCORE_LOST5 || id == IDC_MPSCORE_LOST6 || id == IDC_MPSCORE_LOST7 || id == IDC_MPSCORE_LOST8) {
			return "STT:MPScoreLabelLosses";
		}
		if (id == IDC_MPSCORE_BUILT1 || id == IDC_MPSCORE_BUILT2 || id == IDC_MPSCORE_BUILT3 || id == IDC_MPSCORE_BUILT4 || id == IDC_MPSCORE_BUILT5 || id == IDC_MPSCORE_BUILT6 || id == IDC_MPSCORE_BUILT7 || id == IDC_MPSCORE_BUILT8) {
			return "STT:MPScoreLabelBuilt";
		}
		if (id == IDC_MPSCORE_SCORE1 || id == IDC_MPSCORE_SCORE2 || id == IDC_MPSCORE_SCORE3 || id == IDC_MPSCORE_SCORE4 || id == IDC_MPSCORE_SCORE5 || id == IDC_MPSCORE_SCORE6 || id == IDC_MPSCORE_SCORE7 || id == IDC_MPSCORE_SCORE8) {
			return "STT:MPScoreLabelScore";
		}
		if (id == IDC_MPSCORE_OK) {
			return "STT:MPScoreButtonContinue";
		}
	}
	else if (type == IDD_OPT_CTRL_SP) {
		if (id == IDC_GAME_CONTROLS) {
			return "STT:IGSingleOptButtonControls";
		}
		if (id == IDC_LOAD_GAME) {
			return "STT:IGSingleOptButtonLoad";
		}
		if (id == IDC_SAVE_GAME) {
			return "STT:IGSingleOptButtonSave";
		}
		if (id == IDC_DELETE_GAME) {
			return "STT:IGSingleOptButtonDelete";
		}
		if (id == IDC_ABORT_MISSION) {
			return "STT:IGSingleOptButtonAbort";
		}
		if (id == IDC_BACK) {
			return "STT:IGSingleOptButtonBack";
		}
	}
	else if (type == IDD_OPT_CTRL_MP) {
		if (id == IDC_GAME_CONTROLS) {
			return "STT:IGMultiOptButtonControls";
		}
		if (id == IDC_ABORT_MISSION) {
			return "STT:IGMultiOptButtonAbort";
		}
		if (id == IDC_BACK) {
			return "STT:IGMultiOptButtonResume";
		}
	}
	else if (type == IDD_MPLAYER_DISCONNECT) {
		if (id == IDC_DISCONNECT_PLAYER1 || id == IDC_DISCONNECT_PLAYER2 || id == IDC_DISCONNECT_PLAYER3 || id == IDC_DISCONNECT_PLAYER4 || id == IDC_DISCONNECT_PLAYER5 || id == IDC_DISCONNECT_PLAYER6 || id == IDC_DISCONNECT_PLAYER7 || id == IDC_DISCONNECT_PLAYER8) {
			return "STT:ReconnectButtonPlayer";
		}
		if (id == IDC_DISCONNECT_PLAYER1_BOX || id == IDC_DISCONNECT_PLAYER2_BOX || id == IDC_DISCONNECT_PLAYER3_BOX || id == IDC_DISCONNECT_PLAYER4_BOX || id == IDC_DISCONNECT_PLAYER5_BOX || id == IDC_DISCONNECT_PLAYER6_BOX || id == IDC_DISCONNECT_PLAYER7_BOX || id == IDC_DISCONNECT_PLAYER8_BOX) {
			return "STT:ReconnectProgressPlayer";
		}
		if (id == IDC_DISCONNECT_TIME_REMAINING) {
			return "STT:ReconnectLabelTime";
		}
		if (id == IDC_DISCONNECT_MESSAGES) {
			return "STT:ReconnectEditInfo";
		}
		if (id == IDCANCEL) {
			return "STT:ReconnectButtonLeaveGame";
		}
	}
	else if (type == IDD_CHOOSE_MAP) {
		if (id == IDC_GAME_MODE_LIST) {
			return "STT:ScenarioListGameType";
		}
		if (id == IDC_SELECTMAP_LIST) {
			return "STT:ScenarioListMaps";
		}
		if (id == IDC_PREVIEW_FRAME) {
			return "STT:ScenarioMapThumbnail";
		}
		if (id == IDC_USE_MAP) {
			return "STT:ScenarioButtonUseMap";
		}
		if (id == IDC_CREATE_RANDOM_MAP) {
			return "STT:ScenarioButtonRandom";
		}
		if (id == IDC_CANCEL) {
			return "STT:ScenarioButtonCancel";
		}
	}
	else if (type == IDD_SOUND_OPTIONS_DIALOG) {
		if (id == IDC_MUSIC_VOLUME) {
			return "STT:SoundOptSliderMusic";
		}
		if (id == IDC_SOUND_VOLUME) {
			return "STT:SoundOptSliderSound";
		}
		if (id == IDC_VOICE_VOLUME) {
			return "STT:SoundOptSliderVoice";
		}
		if (id == IDC_SOUND_TRACKLIST) {
			return "STT:SoundOptListScore";
		}
		if (id == IDC_SOUND_SHUFFLE) {
			return "STT:SoundOptCBoxShuffle";
		}
		if (id == IDC_SOUND_REPEAT) {
			return "STT:SoundOptCBoxRepeat";
		}
		if (id == IDC_SOUND_PLAY) {
			return "STT:SoundOptButtonPlay";
		}
		if (id == IDC_SOUND_STOP) {
			return "STT:SoundOptButtonStop";
		}
		if (id == IDC_BACK) {
			return "STT:SoundOptButtonBack";
		}
	}
	else if (type == IDD_SINGLE_PLAYER_SCORE) {
		if (id == IDC_SCORE_PAR_TIME) {
			return "STT:StandScoreParTime";
		}
		if (id == IDC_SCORE_YOUR_TIME) {
			return "STT:StandScoreYourTime";
		}
		if (id == IDC_SCORE_TITLE) {
			return "STT:StandScoreTitle";
		}
		if (id == IDC_SCORE_MESSAGE) {
			return "STT:StandScoreMessage";
		}
		if (id == IDC_SCORE_HEADS_TAKEN) {
			return "STT:StandScoreKills";
		}
		if (id == IDC_RETURN) {
			return "STT:StandScoreButtonReturn";
		}
	}
	else if (type == IDD_OPT_CTRL_INTERNET) {
		if (id == IDC_CONNECTION_SLIDER) {
			return "STT:OptionInternetLatency";
		}
		if (id == IDC_GAME_SPEED_SLIDER) {
			return "STT:OptionInternetSpeedSlider";
		}
		if (id == IDC_GAME_CONTROLS) {
			return "STT:OptionInternetGameControls";
		}
		if (id == IDC_ABORT_MISSION) {
			return "STT:OptionInternetAbortMission";
		}
		if (id == IDC_RESUME_MISSION) {
			return "STT:IGMultiOptButtonResume";
		}
	}
	else if (type == IDD_WOL_ADD_BUDDY_QUERY) {
		if (id == IDC_DO_NOT_ASK) {
			return "STT:WOLAddBuddyQueryDoNotAsk";
		}
		if (id == IDOK) {
			return "STT:WOLAddBuddyQueryYes";
		}
		if (id == IDCANCEL) {
			return "STT:WOLAddBuddyQueryNo";
		}
	}
	else if (type == IDD_WOL_AUTOLOGIN) {
		if (id == IDC_DO_NOT_ASK) {
			return "STT:WOLAutoLoginDoNotAsk";
		}
		if (id == IDOK) {
			return "STT:WOLAutoLoginYes";
		}
		if (id == IDCANCEL) {
			return "STT:WOLAutoLoginNo";
		}
	}
	else if (type == IDD_WOL_BUDDY_LIST) {
		if (id == IDC_BUDDY_LIST) {
			return "STT:WOLBuddyBuddyList";
		}
		if (id == IDC_PERSONA_WINS) {
			return "STT:WOLBuddyWins";
		}
		if (id == IDC_PERSONA_LOSSES) {
			return "STT:WOLBuddyLosses";
		}
		if (id == IDC_PERSONA_DISCONNECTS) {
			return "STT:WOLBuddyDisconnects";
		}
		if (id == IDC_PERSONA_RANK) {
			return "STT:WOLBuddyRank";
		}
		if (id == IDC_PERSONA_POINTS) {
			return "STT:WOLBuddyPoints";
		}
		if (id == IDC_CREATE_GAME) {
			return "STT:WOLBuddyCreateGame";
		}
		if (id == IDC_JOIN_GAME) {
			return "STT:WOLBuddyJoin";
		}
		if (id == IDC_OBSERVER_CHECK) {
			return "STT:ObserverToggle";
		}
		if (id == IDC_PAGE) {
			return "STT:WOLBuddyPage";
		}
		if (id == IDC_ADD_BUDDY) {
			return "STT:WOLBuddyAdd";
		}
		if (id == IDC_REMOVE_BUDDY) {
			return "STT:WOLBuddyRemove";
		}
		if (id == IDC_BUDDY_REFRESH) {
			return "STT:WOLBuddyRefresh";
		}
		if (id == IDC_BACK) {
			return "STT:WOLBuddyBack";
		}
	}
	else if (type == IDD_WOL_CUSTOM_MATCH) {
		if (id == IDC_REFCHAN) {
			return "STT:WOLLobbyRefreshChannels";
		}
		if (id == IDC_PMESSAGES) {
			return "STT:LobbyEditOutput";
		}
		if (id == IDC_INPUT) {
			return "STT:LobbyEditInput";
		}
		if (id == IDC_ACTION) {
			return "STT:EmoteButton";
		}
		if (id == IDC_CHANNELS) {
			return "STT:WOLLobbyChannelList";
		}
		if (id == IDC_CREATE_GAME) {
			return "STT:LobbyButtonNew";
		}
		if (id == IDC_JOIN_GAME) {
			if (!Game::ObserverMode) {
				return "STT:LobbyButtonJoin";
			}
			return "STT:LobbyButtonObserve";
		}
		if (id == IDC_OBSERVER_CHECK) {
			return "STT:ObserverToggle";
		}
		if (id == IDC_LOBBY_PLAYBUDDY) {
			return "STT:WOLBuddy";
		}
		if (id == IDC_CLAN) {
			return "STT:WOLClan";
		}
		if (id == IDC_TOURNAMENT) {
			return "STT:WOLTournament";
		}
		if (id == IDC_NEWS) {
			return "STT:WOLNews";
		}
		if (id == IDC_OPTIONBTN) {
			return "STT:WOLLobbyOptions";
		}
		if (id == IDC_BACK) {
			return "STT:WOLLobbyBack";
		}
		if (id == IDC_GAMESORT_GAMETYPE) {
			return "STT:WOLGamesortGametype";
		}
		if (id == IDC_GAMESORT_PASSWORD) {
			return "STT:WOLGamesortPassword";
		}
		if (id == IDC_GAMESORT_RESLOCK) {
			return "STT:WOLGamesortReslock";
		}
		if (id == IDC_GAMESORT_ALPHA) {
			return "STT:WOLGamesortAlpha";
		}
		if (id == IDC_GAMESORT_PING) {
			return "STT:WOLGamesortPing";
		}
		if (id == IDC_PLAYERSORT_ALPHA) {
			return "STT:WOLPlayersortAlpha";
		}
		if (id == IDC_PLAYERSORT_RANK) {
			return "STT:WOLPlayersortRank";
		}
		if (id == IDC_PLAYERSORT_CLAN) {
			return "STT:WOLPlayersortClan";
		}
		if (id == IDC_PAGE) {
			return "STT:WOLPageButton";
		}
	}
	else if (type == IDD_WDT_LOCATION) {
		if (id == IDC_LOCATION_LIST) {
			return "STT:WOLMyInformationLocale";
		}
		if (id == IDOK) {
			return "STT:WOLLocaleOK";
		}
		if (id == IDCANCEL) {
			return "STT:WOLLocaleCancel";
		}
	}
	else if (type == IDD_WOL_LOGIN_FULL) {
		if (id == IDC_NICKNAME) {
			return "STT:WOLLoginNickname";
		}
		if (id == IDC_WOL_PASSWORD) {
			return "STT:WOLLoginPassword";
		}
		if (id == IDC_REMEMBERACCOUNT) {
			return "STT:WOLLoginRemember";
		}
		if (id == IDC_LOGIN) {
			return "STT:WOLLoginLogin";
		}
		if (id == IDC_NEW_ACCOUNT) {
			return "STT:WOLNewAccount";
		}
		if (id == IDC_FORGETACCOUNT) {
			return "STT:WOLLoginForget";
		}
		if (id == IDC_BACK) {
			return "STT:WOLLoginBack";
		}
		if (id == IDC_MANAGE_ACCOUNT) {
			return "STT:WOLManageAccount";
		}
	}
	else if (type == IDD_WOL_LOGIN_LIMITED) {
		if (id == IDC_NICKNAME) {
			return "STT:IGRLogin";
		}
		if (id == IDC_WOL_PASSWORD) {
			return "STT:WOLLoginPassword";
		}
		if (id == IDC_LOGIN) {
			return "STT:WOLLoginLogin";
		}
		if (id == IDC_NEW_ACCOUNT) {
			return "STT:WOLNewAccount";
		}
		if (id == IDC_BACK) {
			return "STT:WOLLoginBack";
		}
		if (id == IDC_MANAGE_ACCOUNT) {
			return "STT:WOLManageAccount";
		}
		if (id == IDC_PERSONA_SERVER) {
			return "STT:WOLMyInformationServer";
		}
		if (id == IDC_PERSONA_LOCALE) {
			return "STT:WOLMyInformationLocale";
		}
		if (id == IDC_PERSONA_COUNTRY) {
			return "STT:WOLMyInformationCountry";
		}
		if (id == IDC_PERSONA_COLOR) {
			return "STT:WOLMyInformationColor";
		}
	}
	else if (type == IDD_WOL_MATCHING) {
		if (id == IDC_PMESSAGES) {
			return "STT:WOLMatchOutput";
		}
		if (id == IDC_CANCEL) {
			return (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == WOL_CHOICE_WORLD_DOMINATION) ? "WOL:WDTMatchBack" : "STT:WOLMatchCancel";
		}
	}
	else if (type == IDD_WOL_MYINFO) {
		if (id == IDC_NICKNAME) {
			return "STT:WOLMyInformationName";
		}
		if (id == IDC_PERSONA_SERVER) {
			return "STT:WOLMyInformationServer";
		}
		if (id == IDC_PERSONA_LOCALE) {
			return "STT:WOLMyInformationLocale";
		}
		if (id == IDC_PERSONA_COUNTRY) {
			return "STT:WOLMyInformationCountry";
		}
		if (id == IDC_PERSONA_COLOR) {
			return "STT:WOLMyInformationColor";
		}
		if (id == IDC_AUTOLOGIN) {
			return "STT:WOLMyInformationAutoLogin";
		}
		if (id == IDC_PERSONA_WINS) {
			return "STT:WOLMyInformationWins";
		}
		if (id == IDC_PERSONA_LOSSES) {
			return "STT:WOLMyInformationLosses";
		}
		if (id == IDC_PERSONA_DISCONNECTS) {
			return "STT:WOLMyInformationDisconnects";
		}
		if (id == IDC_PERSONA_RANK) {
			return "STT:WOLMyInformationRank";
		}
		if (id == IDC_PERSONA_POINTS) {
			return "STT:WOLMyInformationPoints";
		}
		if (id == IDC_INFO_PLAY_BUDDY) {
			return "STT:WOLBuddy";
		}
		if (id == IDC_CLAN) {
			return "STT:WOLClan";
		}
		if (id == IDC_TOURNAMENT) {
			return "STT:WOLTournament";
		}
		if (id == IDC_BACK) {
			return "STT:WOLMyInformationBack";
		}
		if (id == IDC_NEW_ACCOUNT) {
			return "STT:WOLNewAccount";
		}
		if (id == IDC_FORGETACCOUNT) {
			return "STT:WOLLoginForget";
		}
		if (id == IDC_MANAGE_ACCOUNT) {
			return "STT:WOLManageAccount";
		}
		if (id == IDC_PERSONA_MATCHRES) {
			return "STT:MatchSameRes";
		}
	}
	else if (type == IDD_WOL_NEWGAME) {
		if (id == IDC_NEWGAME_MAX_PLAYERS) {
			return "STT:WOLNewGameMaxPlayers";
		}
		if (id == IDC_WOL_PASSWORD) {
			return "STT:WOLNewGamePassword";
		}
		if (id == IDC_NEWGAME_TOURNAMENT) {
			return "STT:WOLNewGameTournament";
		}
		if (id == IDC_NEWGAME_BATTLECLAN) {
			return "STT:WOLNewGameClanTournament";
		}
		if (id == IDOK) {
			return "STT:WOLNewGameOK";
		}
		if (id == IDCANCEL) {
			return "STT:WOLNewGameCancel";
		}
		if (id == IDC_LIMITRES) {
			return "STT:WOLLimitScreenResolution";
		}
	}
	else if (type == IDD_WOL_OPTIONS) {
		if (id == IDC_PAGEME) {
			return "STT:WOLOptionsPage";
		}
		if (id == IDC_LANGFILT) {
			return "STT:WOLOptionsLanguageFilter";
		}
		if (id == IDC_FINDME) {
			return "STT:WOLOptionsFind";
		}
		if (id == IDC_MUSIC) {
			return "STT:WOLOptionsMusic";
		}
		if (id == IDC_LOBGAME) {
			return "STT:WOLOptionsShowAllInLobby";
		}
		if (id == IDOK) {
			return "STT:WOLOptionsOk";
		}
		if (id == IDC_SOUNDOPT) {
			return "STT:WOLOptionsSoundOptions";
		}
		if (id == IDCANCEL) {
			return "STT:WOLOptionsCancel";
		}
		if (id == IDC_OPTMAIN_RESOLUTION) {
			return "STT:MainOptComboModes";
		}
		if (id == IDC_FILTER_ASIAN) {
			return "STT:WOLOptionFilterAsian";
		}
		if (id == IDC_FILTER_NONASIAN) {
			return "STT:WOLOptionFilterNonAsian";
		}
		if (id == IDC_FILTER_CLAN) {
			return "STT:WOLOptionFilterClan";
		}
		if (id == IDC_FILTER_BUDDIES) {
			return "STT:WOLOptionFilterBuddies";
		}
	}
	else if (type == IDD_WOL_WELCOME) {
		if (id == IDC_PERSONA_WINS) {
			return "STT:WOLMyInformationWins";
		}
		if (id == IDC_PERSONA_LOSSES) {
			return "STT:WOLMyInformationLosses";
		}
		if (id == IDC_PERSONA_DISCONNECTS) {
			return "STT:WOLMyInformationDisconnects";
		}
		if (id == IDC_PERSONA_RANK) {
			return "STT:WOLMyInformationRank";
		}
		if (id == IDC_PERSONA_POINTS) {
			return "STT:WOLMyInformationPoints";
		}
		if (id == IDC_QUICK_MATCH) {
			return "STT:WOLWelcomeQuickMatch";
		}
		if (id == IDC_CUSTOM_MATCH) {
			return "STT:WOLWelcomeCustomMatch";
		}
		if (id == IDC_PLAY_BUDDY) {
			return "STT:WOLBuddy";
		}
		if (id == IDC_WELCOME_WDT) {
			return "STT:WOLWelcomeWDT";
		}
		if (id == IDC_MY_INFORMATION) {
			return "STT:WOLWelcomeMyInformation";
		}
		if (id == IDC_BACK) {
			return "STT:WOLWelcomeBack";
		}
		if (id == IDC_QUICK_COOP) {
			return "STT:QuickCoop";
		}
		if (id == IDC_PERSONA_UPDATED) {
			return "STT:WelcomeUpdate";
		}
		if (id == IDC_YURI_WEB_SITE) {
			return "STT:MainButtonYuriWebSite";
		}
	}
	else if (type == IDD_WOL_WELCOME_LIMITED) {
		if (id == IDC_QUICK_MATCH) {
			return "STT:WOLWelcomeQuickMatch";
		}
		if (id == IDC_CUSTOM_MATCH) {
			return "STT:WOLWelcomeCustomMatch";
		}
		if (id == IDC_PLAY_BUDDY) {
			return "STT:WOLBuddy";
		}
		if (id == IDC_WELCOME_WDT) {
			return "STT:WOLWelcomeWDT";
		}
		if (id == IDC_BACK) {
			return "STT:WOLWelcomeBack";
		}
		if (id == IDC_QUICK_COOP) {
			return "STT:QuickCoop";
		}
		if (id == IDC_YURI_WEB_SITE) {
			return "STT:MainButtonYuriWebSite";
		}
	}
	else if (type == IDD_WOL_BEGINNICK) {
		if (id == IDC_BMONTH) {
			return "STT:WOLBeginNickMonth";
		}
		if (id == IDC_BDAY) {
			return "STT:WOLBeginNickDay";
		}
		if (id == IDC_BYEAR) {
			return "STT:WOLBeginNickYear";
		}
		if (id == IDC_EMAIL) {
			return "STT:WOLBeginNickEmail";
		}
		if (id == IDC_NEWSLETTER || id == IDC_NEWSLETTER_TEXT) {
			return "STT:WOLBeginNickNewsletter";
		}
		if (id == IDOK) {
			return "STT:WOLBeginNickContinue";
		}
		if (id == IDC_PRIVACY) {
			return "STT:WOLBeginNickViewPrivacy";
		}
		if (id == IDCANCEL) {
			return "STT:WOLBeginNickCancel";
		}
	}
	else if (type == IDD_WOL_NEWNICK || type == IDD_WOL_NEWNICK_CONSENT || type == IDD_WOL_NEWNICK_NEWSLETTER) {
		if (id == IDOK) {
			return "STT:WOLNewNickOk";
		}
		if (id == IDCANCEL) {
			return "STT:WOLNewNickCancel";
		}
		if (id == IDC_NICKNAME) {
			return "STT:WOLNewNickNickname";
		}
		if (id == IDC_WOL_PASSWORD) {
			return "STT:WOLNewNickPassword";
		}
		if (id == IDC_VERIFY) {
			return "STT:WOLNewNickVerify";
		}
		if (id == IDC_CONSENT_PARENT_EMAIL) {
			return "STT:WOLNewNickParentEMail";
		}
		if (id == IDC_NEWSLETTER_CONSENT || id == IDC_SHARE_INFO_TEXT) {
			return "STT:WOLNewNickSellInfo";
		}
	}
	else if (type == IDD_WDT_SELECT_FACTION) {
		if (id == IDC_BACK) {
			return "WOL:WDTFactionBack";
		}
		return "WDT:FactionSelectToolTip";
	}
	else if (type == IDD_CAMPAIGN_SCORE) {
		if (id == IDC_CAMPAIGN_PLAYER1 || id == IDC_CAMPAIGN_PLAYER2) {
			return "STT:MPScoreLabelPlayer";
		}
		if (id == IDC_CAMPAIGN_KILLS1 || id == IDC_CAMPAIGN_KILLS2) {
			return "STT:MPScoreLabelKills";
		}
		if (id == IDC_CAMPAIGN_LOST1 || id == IDC_CAMPAIGN_LOST2) {
			return "STT:MPScoreLabelLosses";
		}
		if (id == IDC_CAMPAIGN_BUILT1 || id == IDC_CAMPAIGN_BUILT2) {
			return "STT:MPScoreLabelBuilt";
		}
		if (id == IDC_CAMPAIGN_SCORE1 || id == IDC_CAMPAIGN_SCORE2) {
			return "STT:MPScoreLabelScore";
		}
		if (id == IDC_CAMPAIGN_NAME) {
			return "STT:MPScoreLabelCampaignName";
		}
		if (id == IDC_MPSCORE_MAP_NAME) {
			return "STT:MPScoreLabelMapName";
		}
		if (id == IDC_CAMPAIGN_DIFFICULTY) {
			return "STT:MPScoreLabelDifficulty";
		}
		if (id == IDC_MPSCORE_OK) {
			return "STT:MPCampScoreContinue";
		}
		if (id == IDC_CANCEL) {
			return "STT:MPCampScoreQuit";
		}
		if (id == IDC_MPSCORE_TIME) {
			return "STT:MPScoreLabelTime";
		}
		if (id == IDC_PLAYER1 || id == IDC_PLAYER2) {
			return "STT:MPScoreLabelPlayer";
		}
		if (id == IDC_FLAG1 || id == IDC_FLAG2) {
			return "STT:HostPictureFlag";
		}
		if (id == IDC_SIDE1 || id == IDC_SIDE2) {
			return "STT:HostComboCountry";
		}
		if (id == IDC_COLOR1 || id == IDC_COLOR2) {
			return "STT:HostComboColor";
		}
		if (id == IDC_INPUT) {
			return "STT:HostEditInput";
		}
		if (id == IDC_PMESSAGES) {
			return "STT:HostEditOutput";
		}
	}
	else if (type == IDD_CAMPAIGN_END_SCORE) {
		if (id == IDC_CAMPAIGN_NAME) {
			return "STT:MPScoreLabelCampaignName";
		}
		if (id == IDC_CAMPAIGN_LABEL) {
			return "STT:MPCampEndCampaignNumber";
		}
		if (id == IDC_CAMPAIGN_DIFFICULTY) {
			return "STT:MPScoreLabelDifficulty";
		}
		if (id == IDC_MPSCORE_TIME) {
			return "STT:MPCampEndTime";
		}
		if (id == IDC_PLAYER1 || id == IDC_PLAYER2 || id == IDC_END_FIRST_NAME || id == IDC_END_SECOND_NAME) {
			return "STT:MPScoreLabelPlayer";
		}
		if (id == IDC_MPSCORE_KILLS1 || id == IDC_MPSCORE_KILLS2) {
			return "STT:MPScoreLabelKills";
		}
		if (id == IDC_MPSCORE_LOST1 || id == IDC_MPSCORE_LOST2) {
			return "STT:MPScoreLabelLosses";
		}
		if (id == IDC_MPSCORE_BUILT1 || id == IDC_MPSCORE_BUILT2) {
			return "STT:MPScoreLabelBuilt";
		}
		if (id == IDC_MPSCORE_SCORE1 || id == IDC_MPSCORE_SCORE2 || id == IDC_END_FIRST_SCORE || id == IDC_END_SECOND_SCORE) {
			return "STT:MPScoreLabelScore";
		}
		if (id == IDC_MPSCORE_OK) {
			return "STT:MPScoreButtonContinue";
		}
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x00606740
void Set_Skip_Draw(HWND dialog, bool value)
{
	OwnerDraw::WinData *data = NULL;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		data->skipDraw = value;
	}
}

// FUNCTION: GAMEMD 0x006067A0
char Get_Skip_Draw(HWND dialog)
{
	OwnerDraw::WinData *data = NULL;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		return data->skipDraw;
	}
	return false;
}

BOOL CALLBACK Hide_Slide_Control_Proc(HWND window, LPARAM lparam);

bool __fastcall Is_Sidebar_Control(HWND parent, HWND child);
bool Is_Bottom_Control(HWND dialog, HWND control);


inline bool Is_Plain_Control(HWND window)
{
	if ((GetWindowLong(window, GWL_STYLE) & BS_OWNERDRAW) == BS_OWNERDRAW) {
		HWND key = window;
		OwnerDraw::WinData *data = NULL;
		OwnerDraw::Dialogs.getPointer(key, &data);
		if (data != NULL && data->ControlType == CONTROL_BUTTON) {
			return true;
		}
	}
	return false;
}


// FUNCTION: GAMEMD 0x00606800
BOOL CALLBACK Hide_Slide_Control_Proc(HWND window, LPARAM lparam)
{
	HWND parent = GetParent(window);
	int type = OwnerDraw::GetDialogID(parent);
	int id = GetDlgCtrlID(window);
	bool value = lparam != 0;

	if ((Is_General_Dialog_Type(type) && id == IDC_DIALOG_TITLE) ||
		(Is_Owner_Draw_Message(type) && id == IDC_TOOLTIP_TEXT) ||
		((type == IDD_CAMPAIGN || type == IDD_OPT_DISPLAY || type == IDD_OPT_CTRL_GAME_SP || type == IDD_MAIN_MENU || type == IDD_OPT_MAIN || type == IDD_MOVIES_AND_CREDITS || type == IDD_MOVIE_LIST || type == IDD_OPT_IPX || type == IDD_MPLAYER_GAME_LIST || type == IDD_SINGLE_PLAYER || type == IDD_SOUND_OPTIONS_DIALOG_LITE || type == IDD_WDT_SELECT_FACTION || type == IDD_WOL_ADD_BUDDY_QUERY || type == IDD_WOL_AUTOLOGIN || type == IDD_WOL_BEGINNICK || type == IDD_WOL_BUDDY_LIST || type == IDD_WOL_LOGIN_LIMITED || type == IDD_WOL_WELCOME_LIMITED || type == IDD_WDT_LOCATION || type == IDD_WOL_LOGIN_FULL || type == IDD_WOL_MATCHING || type == IDD_WOL_MYINFO || type == IDD_WOL_NEWNICK || type == IDD_WOL_NEWNICK_CONSENT || type == IDD_WOL_NEWNICK_NEWSLETTER || type == IDD_WOL_OPTIONS || type == IDD_WOL_WELCOME || type == IDD_MPSCORE || type == IDD_CAMPAIGN_SCORE || type == IDD_CAMPAIGN_END_SCORE) && id == IDC_TOP_PANEL_ANIMATION) ||
		(Has_Top_Panel_Animation(type) && id == IDC_PREVIEW_FRAME) ||
		Is_Flag_Control_B(type, id) ||
		(Has_Main_Screen_Animation(type) && (id == IDC_SCORE_TITLE || id == IDC_SCORE_MESSAGE || id == IDC_SCORE_MOVIE || id == IDC_SCORE_PAR_TIME_LABEL || id == IDC_SCORE_PAR_TIME || id == IDC_SCORE_YOUR_TIME_LABEL || id == IDC_SCORE_YOUR_TIME || id == IDC_SCORE_KILLS_LABEL || id == IDC_SCORE_HEADS_TAKEN || id == IDC_CAMPAIGN_NAME || id == IDC_CAMPAIGN_LABEL || id == IDC_CAMPAIGN_DIFFICULTY || id == IDC_MPSCORE_TIME || id == IDC_END_FIRST_PLACE_LABEL || id == IDC_END_SECOND_PLACE_LABEL || id == IDC_END_PLAYER_LABEL || id == IDC_END_KILLS_LABEL || id == IDC_END_LOSSES_LABEL || id == IDC_END_BUILT_LABEL || id == IDC_END_TOTAL_LABEL || (
			id == IDC_PLAYER1 || id == IDC_PLAYER2 || id == IDC_MPSCORE_KILLS1 || id == IDC_MPSCORE_KILLS2 ||
			id == IDC_MPSCORE_LOST1 || id == IDC_MPSCORE_LOST2 || id == IDC_MPSCORE_BUILT1 || id == IDC_MPSCORE_BUILT2 ||
			id == IDC_MPSCORE_SCORE1 || id == IDC_MPSCORE_SCORE2 || id == IDC_END_FIRST_NAME || id == IDC_END_SECOND_NAME ||
			id == IDC_END_FIRST_SCORE || id == IDC_END_SECOND_SCORE))) ||
		(Has_Score_Animation(type) && (id == IDC_MPSCORE_GAME || id == IDC_MPSCORE_TIME || id == IDC_SCORE_PLAYER_LABEL || id == IDC_SCORE_KILLS_LABEL || id == IDC_SCORE_LOSSES_LABEL || id == IDC_SCORE_BUILT_LABEL || id == IDC_SCORE_TOTAL_LABEL || id == IDC_STATUS || id == IDC_PLAYER1 || id == IDC_PLAYER2 || id == IDC_PLAYER3 || id == IDC_PLAYER4 || id == IDC_PLAYER5 || id == IDC_PLAYER6 || id == IDC_PLAYER7 || id == IDC_PLAYER8 || (
			id == IDC_MPSCORE_KILLS1 || id == IDC_MPSCORE_KILLS2 || id == IDC_MPSCORE_KILLS3 || id == IDC_MPSCORE_KILLS4 ||
			id == IDC_MPSCORE_KILLS5 || id == IDC_MPSCORE_KILLS6 || id == IDC_MPSCORE_KILLS7 || id == IDC_MPSCORE_KILLS8 ||
			id == IDC_MPSCORE_LOST1 || id == IDC_MPSCORE_LOST2 || id == IDC_MPSCORE_LOST3 || id == IDC_MPSCORE_LOST4 ||
			id == IDC_MPSCORE_LOST5 || id == IDC_MPSCORE_LOST6 || id == IDC_MPSCORE_LOST7 || id == IDC_MPSCORE_LOST8 ||
			id == IDC_MPSCORE_BUILT1 || id == IDC_MPSCORE_BUILT2 || id == IDC_MPSCORE_BUILT3 || id == IDC_MPSCORE_BUILT4 ||
			id == IDC_MPSCORE_BUILT5 || id == IDC_MPSCORE_BUILT6 || id == IDC_MPSCORE_BUILT7 || id == IDC_MPSCORE_BUILT8 ||
			id == IDC_MPSCORE_SCORE1 || id == IDC_MPSCORE_SCORE2 || id == IDC_MPSCORE_SCORE3 || id == IDC_MPSCORE_SCORE4 ||
			id == IDC_MPSCORE_SCORE5 || id == IDC_MPSCORE_SCORE6 || id == IDC_MPSCORE_SCORE7 || id == IDC_MPSCORE_SCORE8 ||
			id == IDC_CAMPAIGN_STATUS1 || id == IDC_CAMPAIGN_STATUS2 || id == IDC_CAMPAIGN_STATUS3 || id == IDC_CAMPAIGN_STATUS4 ||
			id == IDC_CAMPAIGN_STATUS5 || id == IDC_CAMPAIGN_STATUS6 || id == IDC_CAMPAIGN_STATUS7 || id == IDC_CAMPAIGN_STATUS8) || id == IDC_CAMPAIGN_NAME || id == IDC_CAMPAIGN_DIFFICULTY || id == IDC_MPSCORE_MAP_NAME || id == IDC_CAMPAIGN_LABEL)) ||
		(Is_Plain_Control(window) && Is_Sidebar_Control(parent, window)) ||
		(Is_Plain_Control(window) && Is_Bottom_Control(parent, window))) {
		Set_Skip_Draw(window, value);
	}
	return TRUE;
}

// FUNCTION: GAMEMD 0x006071C0
BOOL Hide_Slide_Controls(HWND window)
{
	return EnumChildWindows(window, Hide_Slide_Control_Proc, TRUE);
}

// FUNCTION: GAMEMD 0x006071D0
BOOL Show_Slide_Controls(HWND window)
{
	return EnumChildWindows(window, Hide_Slide_Control_Proc, FALSE);
}

namespace OwnerDraw {
	extern SHPStruct *SmallButtonAnimShape;
	ConvertClass *GetSmallButtonAnimConvert(void);
	void __fastcall DrawCampaignMenuTransition(HWND dialog, bool reverse);
}
extern SHPStruct *SidePanelTopShape;
extern SHPStruct *SidePanelButtonShape;
extern SHPStruct *SidePanelTopTransitionShape;
extern SHPStruct *SideScoreScreenTransitionShape;
extern SHPStruct *SideScoreScreenBackdropShape;
extern int SidePanelTileCount;
extern Rect *SmallButtonAnimRect;
extern Rect *SidePanelButtonRect;
extern Rect *SidePanelTopTransitionRect;
extern Rect *MainScreenRect;
extern Rect *SidePanelTopRect;
Point2D __fastcall Rect_Top_Left(Rect const *rect);
void Audio_Update(void);
int Count_Sidebar_Controls(HWND window);
int Has_Bottom_Control(HWND window);
extern Rect *SidePanelBottomRect;
extern const int StandardResWidth;
// The phase of a frame piece that has not started to slide, and of one whose six frames are done.
#define SLIDE_NOT_STARTED	(-1)
#define SLIDE_FINISHED		(-2)

// A piece's slide phase at a step.
static inline int Slide_Phase(int delta)
{
	if (delta < 0) return SLIDE_NOT_STARTED;
	if (delta >= 6) return SLIDE_FINISHED;
	return delta;
}

// Slides the frame pieces in sequence and then notifies the dialog.
// FUNCTION: GAMEMD 0x006071E0
void __fastcall OwnerDraw::DrawCampaignMenuTransition(HWND dialog, bool reverse)
{
	OwnerDraw::WinData *record = Get_Data(dialog);
	bool animate_main_screen = record ? record->HasMainScreenAnimation : false;
	record = Get_Data(dialog);
	bool animate_buttons = record ? record->HasButtonAnimation : false;
	record = Get_Data(dialog);
	bool animate_top_panel = record ? record->HasTopPanelAnimation : false;

	ConvertClass *drawer = Get_Shell_Converter();
	ConvertClass *button_convert = OwnerDraw::GetSmallButtonAnimConvert();
	ShapeSet const *top_background_shape = (ShapeSet const *)SidePanelTopShape;
	ShapeSet const *button_shape = (ShapeSet const *)OwnerDraw::SmallButtonAnimShape;
	ShapeSet const *button_panel_shape = (ShapeSet const *)SidePanelButtonShape;
	ShapeSet const *top_panel_shape = (ShapeSet const *)SidePanelTopTransitionShape;
	ConvertClass *main_screen_convert = Get_Side_Score_Screen_Converter();
	ShapeSet const *main_screen_shape = (ShapeSet const *)SideScoreScreenTransitionShape;
	int count = SidePanelTileCount;
	Rect window = AlternateSurface->Get_Rect();
	Rect top_background = *SidePanelTopRect;
	Rect button_panel = *SidePanelButtonRect;
	Rect top_panel = *SidePanelTopTransitionRect;
	Rect button_row = *SmallButtonAnimRect;
	Rect main_screen = *MainScreenRect;

	RECT client;
	Get_Display_Rect(dialog, &client);
	RECT screen;
	GetWindowRect(dialog, &screen);
	int dx = screen.left - client.left;
	int dy = screen.top - client.top;

	int x = button_row.X;
	int y = button_row.Y;
	int width = button_row.Width;
	int height = button_row.Height * count;
	if (animate_top_panel) {
		x = top_panel.X;
		width = top_panel.Width;
		y = top_panel.Y;
		height += button_row.Y;
	}
	Rect from(x, y, width, height);
	Rect to = from;
	to.X += dx;
	to.Y += dy;
	Rect main_source = main_screen;
	Rect main_destination = main_source;
	main_destination.X += dx;
	main_destination.Y += dy;

	int dir = reverse ? -1 : 1;
	int button_frame = 5;
	if (reverse) button_frame = 10;
	int empty_row_frame = 11;
	if (reverse) empty_row_frame = 16;
	int button_panel_frame = 1;
	if (reverse) button_panel_frame = 6;
	int top_panel_frame = 0;
	if (reverse) top_panel_frame = 5;
	int main_screen_frame = 0;
	if (reverse) main_screen_frame = 5;

	int buttons = Count_Sidebar_Controls(dialog);
	int last = count - 1;
	int top = button_row.Y;
	if (animate_buttons) top += button_row.Height;
	bool any = Has_Bottom_Control(dialog);
	if (!any) last++;

	// One start step per piece: the button rows, then the button panel, top panel and main screen.
	const int pieces = count + 3;
	const int button_panel_index = pieces - 3;
	const int top_panel_index = pieces - 2;
	int *order = new int[pieces];
	const int main_screen_index = pieces - 1;
	int value = 1;
	for (int i = 0; i < top_panel_index; i++) {
		order[i] = value++;
	}
	order[main_screen_index] = 0;
	order[top_panel_index] = value + 1;
	order[button_panel_index] = 0;
	int steps;
	{
		int last_start = 0;
		for (int j = 0; j < pieces; ++j) {
			if (last_start <= order[j]) last_start = order[j];
		}
		steps = last_start + 6;
	}

	for (int step = 0; step < steps; step++) {
		if (animate_buttons) {
			Point2D point = Rect_Top_Left(&button_panel);
			int phase = Slide_Phase(step - order[button_panel_index]);
			if (phase == SLIDE_NOT_STARTED) {
				Draw_Shape(*AlternateSurface, *drawer, button_panel_shape, reverse ? 6 : 0, point, window, SHAPE_WIN_REL);
			} else if (phase == SLIDE_FINISHED) {
				if (!reverse) {
					Draw_Shape(*AlternateSurface, *drawer, button_panel_shape, 6, point, window, SHAPE_WIN_REL);
				}
			}
		}
		if (animate_top_panel) {
			Point2D point = Rect_Top_Left(&top_panel);
			int phase = Slide_Phase(step - order[top_panel_index]);
			if (phase == SLIDE_NOT_STARTED) {
				Draw_Shape(*AlternateSurface, *drawer, top_background_shape, !reverse, point, window, SHAPE_WIN_REL);
			} else if (phase == SLIDE_FINISHED) {
				Draw_Shape(*AlternateSurface, *drawer, top_background_shape, reverse ? 1 : 0, point, window, SHAPE_WIN_REL);
			} else {
				point = Rect_Top_Left(&top_background);
				Draw_Shape(*AlternateSurface, *drawer, top_background_shape, 1, point, window, SHAPE_WIN_REL);
				point = Rect_Top_Left(&top_panel);
				Draw_Shape(*AlternateSurface, *drawer, top_panel_shape, phase * dir + top_panel_frame, point, window, SHAPE_WIN_REL);
			}
		}
		if (animate_buttons) {
			Point2D point = Rect_Top_Left(&button_panel);
			int phase = Slide_Phase(step - order[button_panel_index]);
			if (phase == SLIDE_FINISHED) {
				if (reverse) {
					Draw_Shape(*AlternateSurface, *drawer, button_panel_shape, 0, point, window, SHAPE_WIN_REL);
				}
			} else {
				Draw_Shape(*AlternateSurface, *drawer, button_panel_shape, phase * dir + button_panel_frame, point, window, SHAPE_WIN_REL);
			}
		}
		int k;
		for (k = 0; k < buttons; k++) {
			Point2D point(button_row.X, k * button_row.Height + top);
			int phase = Slide_Phase(step - order[k]);
			if (phase == SLIDE_NOT_STARTED) {
				Draw_Shape(*AlternateSurface, *button_convert, button_shape, reverse ? 10 : 1, point, window, SHAPE_WIN_REL);
			} else if (phase == SLIDE_FINISHED) {
				Draw_Shape(*AlternateSurface, *button_convert, button_shape, reverse ? 1 : 10, point, window, SHAPE_WIN_REL);
			} else {
				Draw_Shape(*AlternateSurface, *button_convert, button_shape, phase * dir + button_frame, point, window, SHAPE_WIN_REL);
			}
		}
		for (k = buttons; k < last; k++) {
			Point2D point(button_row.X, k * button_row.Height + top);
			int phase = Slide_Phase(step - order[k]);
			if (phase == SLIDE_NOT_STARTED) {
				Draw_Shape(*AlternateSurface, *button_convert, button_shape, reverse ? 10 : 0, point, window, SHAPE_WIN_REL);
			} else if (phase == SLIDE_FINISHED) {
				Draw_Shape(*AlternateSurface, *button_convert, button_shape, reverse ? 0 : 10, point, window, SHAPE_WIN_REL);
			} else {
				Draw_Shape(*AlternateSurface, *button_convert, button_shape, phase * dir + empty_row_frame, point, window, SHAPE_WIN_REL);
			}
		}
		if (any) {
			Point2D point(button_row.X, SidePanelBottomRect->Y - button_row.Height);
			int phase = Slide_Phase(step - order[count - 1]);
			if (phase == SLIDE_NOT_STARTED) {
				Draw_Shape(*AlternateSurface, *button_convert, button_shape, reverse ? 10 : 1, point, window, SHAPE_WIN_REL);
			} else if (phase == SLIDE_FINISHED) {
				Draw_Shape(*AlternateSurface, *button_convert, button_shape, reverse ? 1 : 10, point, window, SHAPE_WIN_REL);
			} else {
				Draw_Shape(*AlternateSurface, *button_convert, button_shape, phase * dir + button_frame, point, window, SHAPE_WIN_REL);
			}
		}
		if (animate_main_screen) {
			Point2D point = Rect_Top_Left(&main_screen);
			int phase = Slide_Phase(step - order[main_screen_index]);
			if (phase == SLIDE_NOT_STARTED) {
				if (!reverse) {
					if (VideoModeWidth >= StandardResWidth) point.X += 0x50;
				}
				Draw_Shape(*AlternateSurface, *main_screen_convert, (reverse ? (ShapeSet const *)SideScoreScreenBackdropShape : main_screen_shape), 0, point, window, SHAPE_WIN_REL);
			} else if (phase == SLIDE_FINISHED) {
				if (reverse) {
					if (VideoModeWidth >= StandardResWidth) point.X += 0x50;
				}
				Draw_Shape(*AlternateSurface, *main_screen_convert, (reverse ? main_screen_shape : (ShapeSet const *)SideScoreScreenBackdropShape), 0, point, window, SHAPE_WIN_REL);
			} else {
				if (VideoModeWidth >= StandardResWidth) point.X += 0x50;
				Draw_Shape(*AlternateSurface, *main_screen_convert, main_screen_shape, phase * dir + main_screen_frame, point, window, SHAPE_WIN_REL);
			}
		}
		VisibleSurface->Lock();
		AlternateSurface->Lock();
		VisibleSurface->Blit_From(to, *AlternateSurface, from, false, true);
		if (animate_main_screen) {
			VisibleSurface->Blit_From(main_destination, *AlternateSurface, main_source, false, true);
		}
		AlternateSurface->Unlock();
		VisibleSurface->Unlock();
		Audio_Update();
		Sleep(30);
	}
	delete [] order;
	if (reverse) {
		VocClass::PlayGlobal(Rule->ShellButtonSlideSound, 1.0f, AUDIO_PAN_CENTER);
		while (MouseCursor->Get_Mouse_State()) {
			MouseCursor->Show_Mouse();
		}
		SendMessageA(dialog, OD_MOVEINDONE, 0, 0);
	} else {
		SendMessageA(dialog, OD_MOVEOUTDONE, 0, 0);
	}
}

// FUNCTION: GAMEMD 0x00607FD0
void Slide_Pending_Dialog(HWND dialog)
{
	OwnerDraw::WinData *data = Find_Data(dialog);
	if (data != NULL && data->HasFadeAnimation) {
		HWND item = GetDlgItem(dialog, IDC_TITLE_MOVIE);
		if (item != NULL) {
			SendMessage(item, OD_STOPMOVIE, 0, 0);
		}
		OwnerDraw::DrawCampaignMenuTransition(dialog, false);
		data->HasFadeAnimation = false;
	}
}

bool __fastcall Main_Loop_Flag(void);
void __fastcall Windows_Message_Handler(void);
bool __fastcall Is_Text_Reveal_Control(HWND parent, HWND child);
namespace OwnerDraw {
BOOL CALLBACK ClassifyLayoutBand(HWND window, LPARAM lparam);
BOOL CALLBACK ResetControlDrawModeAndTimerProc(HWND window, LPARAM lparam);
BOOL CALLBACK InitCompactDialogControlsProc(HWND window, LPARAM lparam);
}

// FUNCTION: GAMEMD 0x00608070
bool Play_Dialog_Move_Out(HWND dialog)
{
	if (Session.Is_In_Game()) {
		return false;
	}
	OwnerDraw::WinData *data = Get_Data(dialog);
	if (data == NULL) {
		return false;
	}
	bool armed = data->HasOpenAnimation && data->LayoutBand == DIALOG_BAND_MENU;
	bool visible = IsWindowVisible(dialog) != 0;
	if (!armed || !visible) {
		return false;
	}
	VocClass::PlayGlobal(Rule->GUIMoveOutSound, 1.0f, AUDIO_PAN_CENTER);
	bool wasEnabled = IsWindowEnabled(dialog) != 0;
	EnableWindow(dialog, FALSE);
	EnumChildWindows(dialog, Hide_Slide_Control_Proc, TRUE);
	data = Get_Data(dialog);
	if (data == NULL) {
		return false;
	}
	data->HasFadeAnimation = true;
	InvalidateRect(dialog, NULL, FALSE);
	DWORD start = GetTickCount();
	do {
		Windows_Message_Handler();
		if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH || Session.NetOpen || Session.Suspended) {
			Call_Back();
		} else if (!Main_Loop_Flag() && Main_Loop()) {
			break;
		}
		int done = data->HasFadeAnimation == false;
		if ((int)(GetTickCount() - start) > 5000 || done) {
			break;
		}
	} while (true);
	EnumChildWindows(dialog, Hide_Slide_Control_Proc, FALSE);
	EnableWindow(dialog, wasEnabled);
	return true;
}

// FUNCTION: GAMEMD 0x00608260
bool RunOpenAnimationIfNeeded(HWND dialog)
{
	OwnerDraw::WinData *data = NULL;

	if (Session.Is_In_Game()) {
		return false;
	}
	bool armed;
	{
		HWND key = dialog;
		if (!OwnerDraw::Dialogs.getPointer(key, &data) || data == NULL) {
			return false;
		}
		armed = data->HasOpenAnimation && data->LayoutBand == DIALOG_BAND_MENU;
	}
	bool visible = IsWindowVisible(dialog) != 0;
	if (!armed || !visible) {
		return false;
	}
	VocClass::PlayGlobal(Rule->GUIMoveInSound, 1.0f, AUDIO_PAN_CENTER);
	bool wasEnabled = IsWindowEnabled(dialog) != 0;
	EnableWindow(dialog, FALSE);
	EnumChildWindows(dialog, Hide_Slide_Control_Proc, TRUE);
	OwnerDraw::DrawCampaignMenuTransition(dialog, true);
	EnumChildWindows(dialog, Hide_Slide_Control_Proc, FALSE);
	EnableWindow(dialog, wasEnabled);
	InvalidateRect(dialog, NULL, FALSE);
	return true;
}

// FUNCTION: GAMEMD 0x00608380
void Enable_Dialog_Slide(HWND dialog)
{
	OwnerDraw::WinData *data = NULL;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		data->HasOpenAnimation = true;
	}
}

// FUNCTION: GAMEMD 0x006083E0
void Disable_Dialog_Slide(HWND dialog)
{
	OwnerDraw::WinData *data = NULL;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		data->HasOpenAnimation = false;
	}
}

// FUNCTION: GAMEMD 0x00608440
void Set_Dialog_Waiting(HWND dialog)
{
	OwnerDraw::WinData *data = NULL;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		data->IsWaiting = true;
	}
}

// FUNCTION: GAMEMD 0x006084A0
void Clear_Dialog_Waiting(HWND dialog)
{
	OwnerDraw::WinData *data = NULL;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		data->IsWaiting = false;
	}
}

extern const int LowResWidth;
extern const int StandardResWidth;
extern const int WideScreenThreshold;

inline int Get_Layout_Dialog_Type(HWND dialog)
{
	OwnerDraw::WinData *data = NULL;
	HWND key = dialog;

	OwnerDraw::Dialogs.getPointer(key, &data);
	if (data != NULL) {
		return data->DialogID;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x00608500
bool __fastcall Select_Control_Rect(HWND parent, HWND child, Rect *out)
{
	Rect *rect = NULL;
	int type;

	type = Get_Layout_Dialog_Type(parent);
	int id = GetDlgCtrlID(child);
	if (type == IDD_CAMPAIGN) {
		if (VideoModeWidth >= StandardResWidth) {
			if (id == IDC_CAMPAIGN_ALLIED) {
				rect = new Rect(0x8d, 0x3a, 0x15c, 0x88);
			} else if (id == IDC_CAMPAIGN_SOVIET) {
				rect = new Rect(0x8d, 0x16c, 0x15c, 0x88);
			} else if (id == IDC_DIFFICULTY_SLIDER) {
				rect = new Rect(0xb1, 0x109, 0x110, 0x16);
			} else if (id == IDC_CAMPAIGN_DIFFICULTY_TITLE) {
				rect = new Rect(0xb1, 0x123, 0x8d, 0x14);
			} else if (id == IDC_DIFFICULTY_LABEL) {
				rect = new Rect(0x135, 0x123, 0x8d, 0x14);
			} else if (id == IDC_CAMPAIGN_ALLIED_LABEL) {
				rect = new Rect(0xa, 0xc6, 0x262, 0x14);
			} else if (id == IDC_CAMPAIGN_SOVIET_LABEL) {
				rect = new Rect(0xa, 0x1f9, 0x262, 0x14);
			}
		}
	} else if (type == IDD_SINGLE_PLAYER_SCORE) {
		if (id == IDC_SCORE_MOVIE) {
			int side = Scen->PlayerSideIndex;
			if (VideoModeWidth >= StandardResWidth) {
				if (side == SIDE_GDI) {
					rect = new Rect(0x68, 0x8e, 0x1a8, 0xdc);
				} else if (side == SIDE_NOD) {
					rect = new Rect(0x67, 0x82, 0x1a8, 0xe6);
				} else {
					rect = new Rect(0x67, 0x82, 0x1a8, 0xe6);
				}
			} else {
				if (side == SIDE_GDI) {
					rect = new Rect(0x18, 0x8e, 0x1a8, 0xdc);
				} else if (side == SIDE_NOD) {
					rect = new Rect(0x17, 0x82, 0x1a8, 0xe6);
				} else {
					rect = new Rect(0x17, 0x82, 0x1a8, 0xe6);
				}
			}
		}
	} else if (type == IDD_CAMPAIGN_END_SCORE) {
		if (id == IDC_SCORE_MOVIE) {
			int side = Scen->PlayerSideIndex;
			if (VideoModeWidth >= StandardResWidth) {
				if (side == SIDE_GDI) {
					rect = new Rect(0x68, 0x8e, 0x1a8, 0xdc);
				} else if (side == SIDE_NOD) {
					rect = new Rect(0x67, 0x82, 0x1a8, 0xe6);
				} else {
					rect = new Rect(0x67, 0x82, 0x1a8, 0xe6);
				}
			} else {
				if (side == SIDE_GDI) {
					rect = new Rect(0x18, 0x8e, 0x1a8, 0xdc);
				} else if (side == SIDE_NOD) {
					rect = new Rect(0x17, 0x82, 0x1a8, 0xe6);
				} else {
					rect = new Rect(0x17, 0x82, 0x1a8, 0xe6);
				}
			}
		}
	} else if (type == IDD_MPLAYER_HOST) {
		if (id == IDC_CAMPAIGN_DESCRIPTION) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x34, 0x4e, 0x18c, 0x8f);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0x3c, 0x62, 0x21c, 0x8f);
			}
		} else if (id == IDC_CAMPAIGN_DIFFICULTY) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x6e, 0xd7, 0x10a, 0x15);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0xb4, 0xd7, 0x10a, 0x16);
			}
		} else if (id == IDC_DIFFICULTY_EASY) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x50, 0xbe, 0x4b, 0x14);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0xaa, 0xbe, 0x4b, 0x14);
			}
		} else if (id == IDC_DIFFICULTY_NORMAL) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0xe4, 0xbe, 0x4b, 0x14);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0x127, 0xbe, 0x4b, 0x14);
			}
		} else if (id == IDC_DIFFICULTY_HARD) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x15a, 0xbe, 0x4b, 0x14);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0x1ae, 0xbe, 0x4b, 0x14);
			}
		}
	} else if (type == IDD_MPLAYER_GUEST) {
		if (id == IDC_CAMPAIGN_DESCRIPTION) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x34, 0x4e, 0x18c, 0x8f);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0x3c, 0x62, 0x21c, 0x8f);
			}
		} else if (id == IDC_CAMPAIGN_DIFFICULTY) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x6e, 0xd7, 0x10a, 0x15);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0xb4, 0xd7, 0x10a, 0x16);
			}
		} else if (id == IDC_DIFFICULTY_EASY) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x50, 0xbe, 0x4b, 0x14);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0xaa, 0xbe, 0x4b, 0x14);
			}
		} else if (id == IDC_DIFFICULTY_NORMAL) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0xe4, 0xbe, 0x4b, 0x14);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0x127, 0xbe, 0x4b, 0x14);
			}
		} else if (id == IDC_DIFFICULTY_HARD) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x15a, 0xbe, 0x4b, 0x14);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0x1ae, 0xbe, 0x4b, 0x14);
			}
		}
	} else if (type == IDD_WOL_GAMEOPT) {
		if (id == IDC_CAMPAIGN_DESCRIPTION) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x34, 0x4e, 0x18c, 0x8f);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0x3c, 0x62, 0x21c, 0x8f);
			}
		} else if (id == IDC_CAMPAIGN_DIFFICULTY) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x6e, 0xd7, 0x10a, 0x16);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0xb4, 0xd7, 0x10a, 0x15);
			}
		} else if (id == IDC_DIFFICULTY_EASY) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x50, 0xbe, 0x4b, 0x14);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0xaa, 0xbe, 0x4b, 0x14);
			}
		} else if (id == IDC_DIFFICULTY_NORMAL) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0xe4, 0xbe, 0x4b, 0x14);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0x127, 0xbe, 0x4b, 0x14);
			}
		} else if (id == IDC_DIFFICULTY_HARD) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x15a, 0xbe, 0x4b, 0x14);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0x1ae, 0xbe, 0x4b, 0x14);
			}
		}
	} else if (type == IDD_WOL_GUEST) {
		if (id == IDC_CAMPAIGN_DESCRIPTION) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x34, 0x4e, 0x18c, 0x8f);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0x3c, 0x62, 0x21c, 0x8f);
			}
		} else if (id == IDC_CAMPAIGN_DIFFICULTY) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x6e, 0xd7, 0x10a, 0x15);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0xb4, 0xd7, 0x10a, 0x16);
			}
		} else if (id == IDC_DIFFICULTY_EASY) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x50, 0xbe, 0x4b, 0x14);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0xaa, 0xbe, 0x4b, 0x14);
			}
		} else if (id == IDC_DIFFICULTY_NORMAL) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0xe4, 0xbe, 0x4b, 0x14);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0x127, 0xbe, 0x4b, 0x14);
			}
		} else if (id == IDC_DIFFICULTY_HARD) {
			if (VideoModeWidth == LowResWidth) {
				rect = new Rect(0x15a, 0xbe, 0x4b, 0x14);
			} else if (VideoModeWidth == StandardResWidth || VideoModeWidth == WideScreenThreshold) {
				rect = new Rect(0x1ae, 0xbe, 0x4b, 0x14);
			}
		}
	}
	if (rect != NULL) {
		*out = *rect;
		delete rect;
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00608CD0
bool __fastcall Is_Sidebar_Control(HWND parent, HWND child)
{
	OwnerDraw::WinData *data = NULL;
	int type;

	if (OwnerDraw::Dialogs.getPointer(parent, &data) && data != NULL) {
		type = data->DialogID;
	} else {
		type = 0;
	}
	int id = GetDlgCtrlID(child);
	if ((type == IDD_BRIEFING ||
			type == IDD_CAMPAIGN ||
			type == IDD_OPT_KEYBOARD ||
			type == IDD_DIPLOMACY ||
			type == IDD_OPT_DISPLAY ||
			type == IDD_OPT_CTRL_GAME_MP ||
			type == IDD_OPT_CTRL_GAME_SP ||
			type == IDD_RANDOM_MAP ||
			type == IDD_MAIN_MENU ||
			type == IDD_OPT_MAIN ||
			type == IDD_MISSION_DELETE ||
			type == IDD_MISSION_LOAD ||
			type == IDD_MISSION_SAVE ||
			type == IDD_CAMPAIGN_END_SCORE ||
			type == IDD_MOVIES_AND_CREDITS ||
			type == IDD_MOVIE_LIST ||
			type == IDD_CAMPAIGN_SCORE ||
			type == IDD_OPT_IPX ||
			type == IDD_MPSCORE ||
			type == IDD_MPLAYER_HOST ||
			type == IDD_MPLAYER_GUEST ||
			type == IDD_MPLAYER_GAME_LIST ||
			type == IDD_OPT_CTRL_SP ||
			type == IDD_OPT_CTRL_MP ||
			type == IDD_OPT_CTRL_INTERNET ||
			type == IDD_CHOOSE_MAP ||
			type == IDD_SINGLE_PLAYER ||
			type == IDD_SKIRMISH_GAME ||
			type == IDD_SOUND_OPTIONS_DIALOG ||
			type == IDD_SOUND_OPTIONS_DIALOG_LITE ||
			type == IDD_SINGLE_PLAYER_SCORE ||
			type == IDD_WDT_SELECT_FACTION ||
			type == IDD_WOL_BEGINNICK ||
			type == IDD_WOL_BUDDY_LIST ||
			type == IDD_WOL_GAMEOPT ||
			type == IDD_WOL_GUEST ||
			type == IDD_WOL_LOGIN_LIMITED ||
			type == IDD_WOL_WELCOME_LIMITED ||
			type == IDD_WOL_MYINFO ||
			type == IDD_WOL_OPTIONS ||
			type == IDD_WOL_CUSTOM_MATCH ||
			type == IDD_WOL_LOGIN_SERVERS ||
			type == IDD_WOL_LOGIN_FULL ||
			type == IDD_WOL_MATCHING ||
			type == IDD_WOL_NEWNICK ||
			type == IDD_WOL_NEWNICK_CONSENT ||
			type == IDD_WOL_NEWNICK_NEWSLETTER ||
			type == IDD_WOL_WELCOME ||
			type == IDD_WOL_AUTOLOGIN) && id == IDC_DIALOG_TITLE) {
		return true;
	}
	if ((type == IDD_CAMPAIGN ||
			type == IDD_OPT_DISPLAY ||
			type == IDD_OPT_CTRL_GAME_SP ||
			type == IDD_MAIN_MENU ||
			type == IDD_OPT_MAIN ||
			type == IDD_MOVIES_AND_CREDITS ||
			type == IDD_MOVIE_LIST ||
			type == IDD_OPT_IPX ||
			type == IDD_MPLAYER_GAME_LIST ||
			type == IDD_SINGLE_PLAYER ||
			type == IDD_SOUND_OPTIONS_DIALOG_LITE ||
			type == IDD_WDT_SELECT_FACTION ||
			type == IDD_WOL_ADD_BUDDY_QUERY ||
			type == IDD_WOL_AUTOLOGIN ||
			type == IDD_WOL_BEGINNICK ||
			type == IDD_WOL_BUDDY_LIST ||
			type == IDD_WOL_LOGIN_LIMITED ||
			type == IDD_WOL_WELCOME_LIMITED ||
			type == IDD_WDT_LOCATION ||
			type == IDD_WOL_LOGIN_FULL ||
			type == IDD_WOL_MATCHING ||
			type == IDD_WOL_MYINFO ||
			type == IDD_WOL_NEWNICK ||
			type == IDD_WOL_NEWNICK_CONSENT ||
			type == IDD_WOL_NEWNICK_NEWSLETTER ||
			type == IDD_WOL_OPTIONS ||
			type == IDD_WOL_WELCOME ||
			type == IDD_MPSCORE ||
			type == IDD_CAMPAIGN_SCORE ||
			type == IDD_CAMPAIGN_END_SCORE) && id == IDC_TOP_PANEL_ANIMATION) {
		return true;
	}
	if ((type == IDD_MPLAYER_HOST ||
			type == IDD_MPLAYER_GUEST ||
			type == IDD_SKIRMISH_GAME ||
			type == IDD_WOL_GAMEOPT ||
			type == IDD_WOL_GUEST ||
			type == IDD_CAMPAIGN_SCORE ||
			type == IDD_RANDOM_MAP ||
			type == IDD_CHOOSE_MAP ||
			type == IDD_WOL_CUSTOM_MATCH) && id == IDC_PREVIEW_FRAME) {
		return true;
	}
	if (type == IDD_MAIN_MENU) {
		return id == IDC_BACK ||
			id == IDC_NETWORK ||
			id == IDC_OPTIONS ||
			id == IDC_SINGLE_PLAYER ||
			id == IDC_YURI_WEB_SITE ||
			id == IDC_WWONLINE;
	}
	if (type == IDD_MOVIES_AND_CREDITS) {
		return id == IDC_PLAY_MOVIES ||
			id == IDC_SNEAK_PEEKS ||
			id == IDC_VIEW_CREDITS;
	}
	if (type == IDD_MOVIE_LIST) {
		return id == IDC_PLAY_MOVIE;
	}
	if (type == IDD_SINGLE_PLAYER) {
		return id == IDC_LOAD_SAVED_GAME ||
			id == IDC_NEW_CAMPAIGN ||
			id == IDC_SKIRMISH;
	}
	if (type == IDD_CAMPAIGN) {
		return id == IDC_CAMPAIGN_LOAD;
	}
	if (type == IDD_MISSION_LOAD) {
		return id == IDC_MISSION_LOAD;
	}
	if (type == IDD_MISSION_SAVE) {
		return id == IDC_MISSION_SAVE;
	}
	if (type == IDD_MISSION_DELETE) {
		return id == IDC_MISSION_DELETE;
	}
	if (type == IDD_RANDOM_MAP) {
		return id == IDC_MAPGEN_DELETE ||
			id == IDC_MAPGEN_LOAD ||
			id == IDC_MAPGEN_SAVE ||
			id == IDC_USE_MAP;
	}
	if (type == IDD_SKIRMISH_GAME) {
		return id == IDC_GAME_MODE_NAME ||
			id == IDC_MULTIMAP ||
			id == IDC_SCENARIONAME ||
			id == IDC_START_GAME;
	}
	if (type == IDD_OPT_CTRL_SP) {
		return id == IDC_ABORT_MISSION ||
			id == IDC_GAME_CONTROLS ||
			id == IDC_LOAD_GAME ||
			id == IDC_SAVE_GAME ||
			id == IDC_DELETE_GAME;
	}
	if (type == IDD_OPT_CTRL_MP) {
		return id == IDC_ABORT_MISSION ||
			id == IDC_GAME_CONTROLS;
	}
	if (type == IDD_OPT_CTRL_GAME_MP) {
		return id == IDC_OPT_KEYBOARD_BTN ||
			id == IDC_OPT_SOUND_BTN;
	}
	if (type == IDD_OPT_MAIN) {
		return id == IDC_OPTMAIN_KEYBOARD ||
			id == IDC_OPTMAIN_NETWORK;
	}
	if (type == IDD_MSGBOX_LARGE) {
		return id == IDYES ||
			id == IDOK;
	}
	if (type == IDD_OPT_DISPLAY) {
		return id == IDC_DISPLAY_OK;
	}
	if (type == IDD_OPT_IPX) {
		return id == IDOK;
	}
	if (type == IDD_MPLAYER_HOST || type == IDD_WOL_GAMEOPT) {
		return id == IDC_GAME_MODE_NAME ||
			id == IDC_GO ||
			id == IDC_MULTIMAP ||
			id == IDC_SCENARIONAME ||
			id == IDC_PAGE;
	}
	if (type == IDD_MPLAYER_GUEST || type == IDD_WOL_GUEST) {
		return id == IDC_ACCEPT ||
			id == IDC_GAME_MODE_NAME ||
			id == IDC_SCENARIONAME ||
			id == IDC_PAGE;
	}
	if (type == IDD_MPLAYER_GAME_LIST) {
		return id == IDC_MPLAYER_JOIN ||
			id == IDC_MPLAYER_NEW ||
			id == IDC_MPLAYER_OBSERVE;
	}
	if (type == IDD_MISSION_ABORT) {
		return id == IDC_GOPTIONS_LEAVE ||
			id == IDC_GOPTIONS_RESTART ||
			id == 0x524;
	}
	if (type == IDD_CHOOSE_MAP) {
		return id == IDC_CREATE_RANDOM_MAP ||
			id == IDC_USE_MAP;
	}
	if (type == IDD_CAMPAIGN_SCORE) {
		return id == IDC_MPSCORE_OK ||
			id == IDC_GAME_MODE_NAME ||
			id == IDC_SCENARIONAME;
	}
	if (type == IDD_WOL_LOGIN_FULL || type == IDD_WOL_LOGIN_LIMITED) {
		return id == IDC_LOGIN ||
			id == IDC_MANAGE_ACCOUNT ||
			id == IDC_FORGETACCOUNT;
	}
	if (type == IDD_WOL_LOGIN_SERVERS) {
		return id == IDOK ||
			id == IDC_NEWNICK ||
			id == IDC_DELETE_NICK;
	}
	if (type == IDD_WOL_WELCOME || type == IDD_WOL_WELCOME_LIMITED) {
		return id == IDC_QUICK_MATCH ||
			id == IDC_CUSTOM_MATCH ||
			id == IDC_PLAY_BUDDY ||
			id == IDC_MY_INFORMATION ||
			id == IDC_QUICK_COOP ||
			id == IDC_YURI_WEB_SITE;
	}
	if (type == IDD_WOL_MYINFO) {
		return id == IDC_INFO_PLAY_BUDDY ||
			id == IDC_MANAGE_ACCOUNT ||
			id == IDC_FORGETACCOUNT ||
			id == IDC_CLAN ||
			id == IDC_TOURNAMENT;
	}
	if (type == IDD_WOL_CUSTOM_MATCH) {
		return id == IDC_OPTIONBTN ||
			id == IDC_CLAN ||
			id == IDC_TOURNAMENT ||
			id == IDC_NEWS ||
			id == IDC_LOBBY_PLAYBUDDY ||
			id == IDC_JOIN_GAME ||
			id == IDC_CREATE_GAME ||
			id == IDC_CHANNELS ||
			id == IDC_PAGE;
	}
	if (type == IDD_WOL_OPTIONS) {
		return id == IDOK ||
			id == IDC_SOUNDOPT;
	}
	if (type == IDD_WOL_BUDDY_LIST) {
		return id == IDC_CREATE_GAME ||
			id == IDC_JOIN_GAME ||
			id == IDC_PAGE ||
			id == IDC_ADD_BUDDY ||
			id == IDC_REMOVE_BUDDY;
	}
	if (type == IDD_OPT_CTRL_INTERNET) {
		return id == IDC_GAME_CONTROLS ||
			id == IDC_ABORT_MISSION;
	}
	if (type == IDD_WOL_ADD_BUDDY_QUERY) {
		return id == IDOK;
	}
	if (type == IDD_WOL_AUTOLOGIN) {
		return id == IDOK;
	}
	if (type == IDD_WOL_BEGINNICK) {
		return id == IDOK ||
			id == IDC_PRIVACY;
	}
	if (type == IDD_WDT_LOCATION) {
		return id == IDOK;
	}
	if (type == IDD_WOL_NEWNICK || type == IDD_WOL_NEWNICK_CONSENT || type == IDD_WOL_NEWNICK_NEWSLETTER) {
		return id == IDOK;
	}
	return false;
}

// FUNCTION: GAMEMD 0x006096A0
bool Is_Sidebar_Button(HWND parent, HWND child)
{
	if ((GetWindowLong(child, GWL_STYLE) & BS_OWNERDRAW) == BS_OWNERDRAW) {
		HWND key = child;
		OwnerDraw::WinData *data = NULL;
		OwnerDraw::Dialogs.getPointer(key, &data);
		if (data != NULL && data->ControlType == CONTROL_BUTTON) {
			return Is_Sidebar_Control(parent, child);
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00609730
bool Is_Bottom_Control(HWND dialog, HWND control)
{
	OwnerDraw::WinData *data = NULL;
	int type;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		type = data->DialogID;
	} else {
		type = 0;
	}
	int id = GetDlgCtrlID(control);
	if (type == IDD_MAIN_MENU) {
		return id == IDC_EXIT_GAME;
	}
	if (type == IDD_DIPLOMACY || type == IDD_BRIEFING || type == IDD_SINGLE_PLAYER_SCORE) {
		return id == IDC_RETURN;
	}
	if (type == IDD_MPSCORE || type == IDD_CAMPAIGN_END_SCORE) {
		return id == IDC_MPSCORE_OK;
	}
	if (type == IDD_CAMPAIGN || type == IDD_MISSION_ABORT || type == IDD_OPT_KEYBOARD || type == IDD_OPT_DISPLAY || type == IDD_OPT_CTRL_GAME_MP ||
		type == IDD_OPT_CTRL_GAME_SP || type == IDD_OPT_MAIN || type == IDD_MISSION_DELETE || type == IDD_MISSION_LOAD || type == IDD_MISSION_SAVE ||
		type == IDD_MOVIES_AND_CREDITS || type == IDD_MOVIE_LIST || type == IDD_OPT_CTRL_SP || type == IDD_OPT_CTRL_MP || type == IDD_SINGLE_PLAYER ||
		type == IDD_SOUND_OPTIONS_DIALOG || type == IDD_SOUND_OPTIONS_DIALOG_LITE || type == IDD_WDT_SELECT_FACTION || type == IDD_WOL_BUDDY_LIST || type == IDD_WOL_LOGIN_LIMITED ||
		type == IDD_WOL_WELCOME_LIMITED || type == IDD_WOL_CUSTOM_MATCH || type == IDD_WOL_LOGIN_SERVERS || type == IDD_WOL_LOGIN_FULL || type == IDD_WOL_MYINFO ||
		type == IDD_WOL_WELCOME) {
		return id == IDC_BACK;
	}
	if (type == IDD_SKIRMISH_GAME || type == IDD_RANDOM_MAP || type == IDD_CHOOSE_MAP || type == IDD_MPLAYER_GAME_LIST || type == IDD_WOL_MATCHING || type == IDD_CAMPAIGN_SCORE) {
		return id == IDC_CANCEL;
	}
	if (type == IDD_MPLAYER_HOST || type == IDD_MPLAYER_GUEST || type == IDD_MPLAYER_DISCONNECT || type == IDD_OPT_IPX || type == IDD_WOL_GAMEOPT ||
		type == IDD_WOL_GUEST || type == IDD_WOL_OPTIONS || type == IDD_WOL_BEGINNICK || type == IDD_WOL_NEWNICK || type == IDD_WOL_NEWNICK_CONSENT ||
		type == IDD_WOL_NEWNICK_NEWSLETTER || type == IDD_WOL_ADD_BUDDY_QUERY || type == IDD_WOL_AUTOLOGIN || type == IDD_WDT_LOCATION || type == IDD_MSGBOX_OK_CANCEL) {
		return id == IDCANCEL;
	}
	if (type == IDD_VERSION) {
		return id == IDOK;
	}
	if (type == IDD_MSGBOX_LARGE) {
		return id == IDNO;
	}
	if (type == IDD_OPT_CTRL_INTERNET) {
		return id == IDC_RESUME_MISSION;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00609AA0
bool Is_Bottom_Button(HWND parent, HWND child)
{
	if (Is_Plain_Control(child)) {
		return Is_Bottom_Control(parent, child);
	}
	return false;
}

// FUNCTION: GAMEMD 0x00609B30
bool Is_Hint_Line(HWND dialog, HWND control)
{
	OwnerDraw::WinData *data = Find_Data(dialog);
	int type = data ? data->DialogID : 0;
	int id = GetDlgCtrlID(control);
	if (Is_Owner_Draw_Message(type) && id == IDC_TOOLTIP_TEXT) {
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00609BC0
bool Is_Menu_Sidebar_Button(HWND parent, HWND child)
{
	if (Session.Is_In_Game()) {
		return false;
	}
	if (Is_Sidebar_Button(parent, child)) {
		return true;
	}
	if (Is_Plain_Control(child) && Is_Bottom_Control(parent, child)) {
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00609CF0
bool Is_Game_Sidebar_Button(HWND parent, HWND child)
{
	if (!Session.Is_In_Game()) {
		return false;
	}
	if (Is_Sidebar_Button(parent, child)) {
		return true;
	}
	if (Is_Plain_Control(child) && Is_Bottom_Control(parent, child)) {
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00609E20
bool Is_Popup_Button(HWND dialog, HWND control)
{
	OwnerDraw::WinData *data = NULL;
	int type;

	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		type = data->DialogID;
	} else {
		type = 0;
	}
	int id = GetDlgCtrlID(control);
	if (type == IDD_PROMPT) {
		return id == IDC_PROMPT_OK || id == IDC_CANCEL;
	}
	if (type == IDD_OPT_CONFIRM_MODE) {
		return id == IDC_TRY_MODE_OK || id == IDC_TRY_MODE_CANCEL;
	}
	if (type == IDD_OPT_KEYBOARD) {
		return id == IDC_KEY_ASSIGN || id == IDC_KEY_RESET_ALL;
	}
	if (type == IDD_RANDOM_MAP) {
		return id == IDC_MAPGEN_PREVIEW || id == IDC_MAPGEN_SURPRISE;
	}
	if (type == IDD_MSGBOX_1) {
		return id == IDC_CANCEL;
	}
	if (type == IDD_MSGBOX_3) {
		return id == IDC_MSGBOX_OK;
	}
	if (type == IDD_MSGBOX_2BUTTON) {
		return id == IDC_MSGBOX_OK || id == IDCANCEL;
	}
	if (type == IDD_MSGBOX_3BUTTON) {
		return id == IDC_MSGBOX_OK || id == IDC_MSGBOX_BTN3 || id == IDCANCEL;
	}
	if (type == IDD_MPLAYER_DISCONNECT) {
		return id == IDC_DISCONNECT_PLAYER1 || id == IDC_DISCONNECT_PLAYER2 || id == IDC_DISCONNECT_PLAYER3 || id == IDC_DISCONNECT_PLAYER4 || id == IDC_DISCONNECT_PLAYER5 || id == IDC_DISCONNECT_PLAYER6 || id == IDC_DISCONNECT_PLAYER7 || id == IDC_DISCONNECT_PLAYER8;
	}
	if (type == IDD_SOUND_OPTIONS_DIALOG) {
		return id == IDC_SOUND_PLAY || id == IDC_SOUND_STOP;
	}
	if (type == IDD_WOL_MATCH_FOUND) {
		return id == IDC_CANCEL;
	}
	if (type == IDD_WOL_ADD_BUDDY) {
		return id == IDC_ADD_BUDDY || id == IDC_BACK;
	}
	if (type == IDD_WOL_DOWNLOAD) {
		return id == IDCANCEL;
	}
	if (type == IDD_WOL_FINDPAGE) {
		return id == IDC_PAGE || id == IDCANCEL;
	}
	if (type == IDD_WOL_NEWGAME) {
		return id == IDOK || id == IDCANCEL;
	}
	if (type == IDD_WOL_PAGE_BUDDY) {
		return id == IDC_PAGE || id == IDC_BACK;
	}
	if (type == IDD_WOL_PASSWORD) {
		return id == IDOK || id == IDCANCEL;
	}
	if (type == IDD_WOL_PAGE_REPLY) {
		return id == IDC_PAGE || id == IDC_BACK;
	}
	if (type == IDD_WOL_WAITING) {
		return id == IDC_DISCON || id == IDC_CHECK_STATUS;
	}
	if (type == IDD_MSGBOX_3_SMALL) {
		return id == IDOK;
	}
	if (type == IDD_MSGBOX_OK_CANCEL) {
		return id == IDOK || id == IDCANCEL;
	}
	if (type == IDD_MSGBOX_YES_NO) {
		return id == IDYES || id == IDNO;
	}
	return false;
}

// FUNCTION: GAMEMD 0x0060A100
bool Is_Version_Text(HWND dialog, HWND control)
{
	OwnerDraw::WinData *data = Find_Data(dialog);
	int type = data ? data->DialogID : 0;
	int id = GetDlgCtrlID(control);
	if (type == IDD_MAIN_MENU) {
		return id == IDC_VERSION_TEXT;
	}
	return false;
}

int SidebarControlCount;
int BottomControlCount;

// FUNCTION: GAMEMD 0x0060A180
BOOL CALLBACK Count_Sidebar_Control_Proc(HWND window, LPARAM lparam)
{
	HWND parent = GetParent(window);
	OwnerDraw::WinData *data = NULL;

	if ((GetWindowLong(window, GWL_STYLE) & BS_OWNERDRAW) == BS_OWNERDRAW) {
		HWND key = window;
		if (OwnerDraw::Dialogs.getPointer(key, &data) && data != NULL && data->ControlType == CONTROL_BUTTON) {
			if (Is_Sidebar_Control(parent, window) && IsWindowVisible(window)) {
				SidebarControlCount++;
			}
		}
	}
	return TRUE;
}

// FUNCTION: GAMEMD 0x0060A230
int __fastcall Count_Sidebar_Controls(HWND dialog)
{
	SidebarControlCount = 0;
	EnumChildWindows(dialog, Count_Sidebar_Control_Proc, 0);
	return SidebarControlCount;
}

// FUNCTION: GAMEMD 0x0060A250
BOOL CALLBACK Count_Bottom_Control_Proc(HWND window, LPARAM lparam)
{
	HWND parent = GetParent(window);
	OwnerDraw::WinData *data = NULL;

	if ((GetWindowLong(window, GWL_STYLE) & BS_OWNERDRAW) == BS_OWNERDRAW) {
		HWND key = window;
		if (OwnerDraw::Dialogs.getPointer(key, &data) && data != NULL && data->ControlType == CONTROL_BUTTON) {
			if (Is_Bottom_Control(parent, window) && IsWindowVisible(window)) {
				BottomControlCount++;
			}
		}
	}
	return TRUE;
}

// FUNCTION: GAMEMD 0x0060A300
int __fastcall Has_Bottom_Control(HWND dialog)
{
	BottomControlCount = 0;
	EnumChildWindows(dialog, Count_Bottom_Control_Proc, 0);
	return BottomControlCount >= 1;
}

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0060A330
// OwnerDraw::ClassifyLayoutBand
BOOL CALLBACK ClassifyLayoutBand(HWND window, LPARAM lparam)
{
	WinData *data = Find_Data(window);
	if (data != NULL) {
		HWND parent = GetParent(window);
		if (Is_Menu_Sidebar_Button(parent, window)) {
			data->LayoutBand = LAYOUT_BAND_MENU_SIDEBAR;
			return TRUE;
		}
		if (Is_Game_Sidebar_Button(parent, window)) {
			data->LayoutBand = LAYOUT_BAND_GAME_SIDEBAR;
			return TRUE;
		}
		if (Is_Popup_Button(parent, window)) {
			data->LayoutBand = LAYOUT_BAND_POPUP;
		}
	}
	return TRUE;
}
}

// FUNCTION: GAMEMD 0x0060A5A0
void __fastcall Classify_Layout_Bands(HWND dialog)
{
	EnumChildWindows(dialog, OwnerDraw::ClassifyLayoutBand, 0);
}

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0060A5B0
// OwnerDraw::ResetControlDrawModeAndTimerProc
BOOL CALLBACK ResetControlDrawModeAndTimerProc(HWND window, LPARAM lparam)
{
	HWND parent = GetParent(window);
	WinData *data = Find_Data(window);
	if (data != NULL) {
		if (Is_Text_Reveal_Control(parent, window)) {
			data->StaticDrawMode = STATIC_DRAW_TYPEWRITER;
			data->StaticAnimationRunning = false;
			data->StaticTextRevealCount = 1;
			data->StaticTextRevealDelay = Text_Reveal_Delay(parent, window);
			data->StaticTextRevealStep = Text_Reveal_Step(parent, window);
			data->StaticColorAdjust = Text_Reveal_Color_Length(parent, window);
			data->StaticSoundIndex = Typed_Char_Sound(parent, window);
			return TRUE;
		}
		bool animated = false;
		bool known = true;
		if (Is_Special_Control(parent, window)) {
			data->StaticDrawMode = STATIC_DRAW_PCX;
		} else if (Is_Unused_Control(parent, window)) {
			data->StaticDrawMode = STATIC_DRAW_SHAPE;
		} else if (Is_Typed_Control(parent, window)) {
			animated = true;
			data->StaticDrawMode = STATIC_DRAW_ANIMATED;
		} else {
			known = false;
		}

		if (known) {
			if (!animated) {
				if (data->image == NULL) {
					data->image = (Surface *)Control_Image(parent, window);
				}
			} else {
				if (data->StaticShape == NULL) {
					bool allocated = false;
					ConvertClass *drawer = Get_Static_Drawer(parent, window);
					SHPStruct *shape = Control_Animation_Shape(parent, window, allocated);
					data->StaticShapeDrawer = drawer;
					data->StaticShape = shape;
					data->StaticOwnsShape = allocated;
				}
			}

			data->StaticCurrentFrame = 0;
			data->StaticLastFrameTick = GetTickCount();
			data->StaticFrameDelayMs = Is_Typed_Control_Int(parent, window);
		}

		if (data->StaticFrameDelayMs > 0) {
			SetTimer(window, 0, data->StaticFrameDelayMs, NULL);
			if (animated) {
				data->StaticAnimationRunning = true;
			}
		} else if (animated && data->StaticShape != NULL) {
			data->StaticFrameCount = data->StaticShape->Get_Count();
			data->StaticAnimationRunning = false;
			return TRUE;
		}
	}
	return TRUE;
}
}

// FUNCTION: GAMEMD 0x0060AA50
void __fastcall Init_Control_Animations(HWND dialog)
{
	EnumChildWindows(dialog, OwnerDraw::ResetControlDrawModeAndTimerProc, 0);
}

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0060AA60
// OwnerDraw::SendTransitionCompleteToCustomTextChildProc
BOOL CALLBACK SendTransitionCompleteToCustomTextChildProc(HWND window, LPARAM lparam)
{
	HWND parent = GetParent(window);
	if (Is_Text_Reveal_Control(parent, window)) {
		SendMessage(window, OD_STARTTEXTREVEAL, 0, 0);
	}
	return TRUE;
}
}

// FUNCTION: GAMEMD 0x0060AAA0
void __fastcall Start_Text_Reveals(HWND dialog)
{
	EnumChildWindows(dialog, OwnerDraw::SendTransitionCompleteToCustomTextChildProc, 0);
}

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0060AAB0
// OwnerDraw::InitCompactDialogControlsProc
BOOL CALLBACK InitCompactDialogControlsProc(HWND window, LPARAM lparam)
{
	HWND parent = GetParent(window);
	WinData *data = Find_Data(window);
	if (data != NULL) {
		data->ExtraWidth = Control_Sound_Slot(parent, window);
		data->alpha = Control_Alpha(parent, window);
	}
	return TRUE;
}
}

// FUNCTION: GAMEMD 0x0060AF40
void __fastcall Init_Compact_Dialog_Controls(HWND dialog)
{
	EnumChildWindows(dialog, OwnerDraw::InitCompactDialogControlsProc, 0);
}

extern const int StandardResWidth;
extern const int StandardResHeight;

inline int Centre_Y(int span, bool compact)
{
	int offset = 0;
	if (!compact) {
		int half = (span - StandardResHeight) / 2;
		offset = (((span - StandardResHeight) / 2) < 0) ? 0 : half;
	}
	return offset;
}

// FUNCTION: GAMEMD 0x0060AF50
void __fastcall Move_Control_To_Rect(HWND window, Rect *rect)
{
	HWND parent = GetParent(window);
	bool compact = Session.Is_In_Game();
	RECT frame;
	GetWindowRect(parent, &frame);
	int span = frame.right - frame.left;
	int dx = 0;
	if (!compact) {
		int hh = (span - StandardResWidth) / 2;
		dx = (((span - StandardResWidth) / 2) < 0) ? 0 : hh;
	}
	int spanY = frame.bottom - frame.top;
	int dy = 0;
	if (!compact) {
		int hv = (spanY - StandardResHeight) / 2;
		dy = (((spanY - StandardResHeight) / 2) < 0) ? 0 : hv;
	}
	MoveWindow(window, rect->X + dx, rect->Y + dy, rect->Width, rect->Height, FALSE);
	InvalidateRect(window, NULL, FALSE);
}

extern Rect *SidePanelBottomRect;
extern Rect *SideAddonRect;
extern const int SidebarWidth;

namespace OwnerDraw {
extern SHPStruct *SmallButtonAnimShape;
extern SHPStruct * SideButtonShape;
}
extern Rect *SidePanelTileRect;
extern Rect *Side3Rect;

extern Rect *Side2Rect;

// FUNCTION: GAMEMD 0x0060B000
void __fastcall Move_Sidebar_Button(HWND window, Point2D const &size)
{
	HWND parent = GetParent(window);
	bool compact = Session.Is_In_Game();
	RECT parent_rect;
	RECT rect;
	GetWindowRect(parent, &parent_rect);
	GetWindowRect(window, &rect);
	Rect area(parent_rect.left, parent_rect.top, parent_rect.right - parent_rect.left, parent_rect.bottom - parent_rect.top);
	int offset = 0;
	if (!compact) {
		offset = (area.Width - StandardResWidth) / 2;
		offset = offset < 0 ? 0 : offset;
	}
	int frameHeight = parent_rect.bottom - parent_rect.top;
	int shift = 0;
	if (!compact) {
		shift = Centre_Y(frameHeight, compact);
		shift -= Centre_Y(size.Y, compact);
	}
	int x;
	int y;
	int width;
	int height;
	if (compact) {
		width = OwnerDraw::SideButtonShape->Get_Width();
		height = OwnerDraw::SideButtonShape->Get_Height();
		Rect *strip = Side2Rect;
		x = parent_rect.right - offset - parent_rect.left - 147;
		HWND dialog = GetParent(window);
		RECT parent2;
		RECT rect2;
		GetWindowRect(dialog, &parent2);
		GetWindowRect(window, &rect2);
		int top = rect2.top - parent2.top;
		y = ((rect2.bottom - parent2.top - top) / 2 - 198 + top) / 44 * height + strip->Y;
	} else {
		width = OwnerDraw::SmallButtonAnimShape->Get_Width();
		height = OwnerDraw::SmallButtonAnimShape->Get_Height();
		Rect *strip = SidePanelTileRect;
		x = parent_rect.right - offset - parent_rect.left - 156;
		int top = strip->Y;
		int pos = rect.top - top - parent_rect.top + shift;
		int row = pos / strip->Height;
		int prod = strip->Height * row;
		int up = abs(strip->Height - pos + prod);
		int down = abs(pos - prod);
		y = (down < up ? row : row + 1) * strip->Height + top;
	}
	MoveWindow(window, x, y, width, height, FALSE);
}

static inline int Sidebar_Margin(HWND window, int width)
{
	OwnerDraw::WinData *data = Get_Data(window);
	if (data && data->ExtraWidth) {
		return data->ExtraWidth;
	}
	return (SidebarWidth - width) / 2;
}

// FUNCTION: GAMEMD 0x0060B1D0
void __fastcall Move_Sidebar_Control(HWND window, Point2D const &size)
{
	HWND parent = GetParent(window);
	bool compact = Session.Is_In_Game();
	RECT parent_rect;
	RECT rect;
	GetWindowRect(parent, &parent_rect);
	GetWindowRect(window, &rect);
	Rect area(parent_rect.left, parent_rect.top, parent_rect.right - parent_rect.left, parent_rect.bottom - parent_rect.top);
	int offset = 0;
	if (!compact) {
		int excess = (area.Width - StandardResWidth) / 2;
		offset = excess < 0 ? 0 : excess;
	}
	int frameHeight = parent_rect.bottom - parent_rect.top;
	int shift = 0;
	if (!compact) {
		shift = MAX(0, (frameHeight - StandardResHeight) / 2);
		shift -= MAX(0, (size.Y - StandardResHeight) / 2);
	}
	int width = rect.right - rect.left;
	int height = rect.bottom - rect.top;
	MoveWindow(window, parent_rect.right - Sidebar_Margin(window, width) - width - offset - parent_rect.left, rect.top - parent_rect.top + shift, width, height, FALSE);
}

// FUNCTION: GAMEMD 0x0060B350
void __fastcall Move_Bottom_Button(HWND window)
{
	HWND parent = GetParent(window);
	bool compact = Session.Is_In_Game();
	RECT frame;
	RECT own;
	GetWindowRect(parent, &frame);
	GetWindowRect(window, &own);
	int span = frame.right - frame.left;
	int dx = 0;
	if (!compact) {
		int half = (span - StandardResWidth) / 2;
		dx = (((span - StandardResWidth) / 2) < 0) ? 0 : half;
	}
	int w;
	int h;
	int x;
	int y;
	if (compact) {
		w = OwnerDraw::SideButtonShape->Get_Width();
		h = OwnerDraw::SideButtonShape->Get_Height();
		x = frame.right - dx - frame.left - 147;
		y = Side3Rect->Y - h;
	} else {
		w = OwnerDraw::SmallButtonAnimShape->Get_Width();
		h = OwnerDraw::SmallButtonAnimShape->Get_Height();
		x = frame.right - dx - frame.left - 156;
		int top = SidePanelTileRect->Y;
		int height = SidePanelTileRect->Height;
		y = top + ((SidePanelBottomRect->Y - top) / height - 1) * height;
	}
	MoveWindow(window, x, y, w, h, FALSE);
}

// FUNCTION: GAMEMD 0x0060B420
void __fastcall Move_Bottom_Control(HWND window)
{
	HWND parent = GetParent(window);
	bool compact = Session.Is_In_Game();
	RECT client;
	RECT own;
	GetClientRect(parent, &client);
	GetWindowRect(window, &own);
	int span = client.right - client.left;
	int dx = 0;
	if (!compact) {
		int hh = (span - StandardResWidth) / 2;
		dx = (((span - StandardResWidth) / 2) < 0) ? 0 : hh;
	}
	int w = own.right - own.left;
	int h = own.bottom - own.top;
	int half = Sidebar_Margin(window, w);
	int x = client.right - half - w - dx - client.left;
	MoveWindow(window, x, compact ? SideAddonRect->Y - h : SidePanelBottomRect->Y - h, w, h, FALSE);
}

// FUNCTION: GAMEMD 0x0060B550
void __fastcall Move_Hint_Line(HWND window)
{
	HWND parent = GetParent(window);
	bool compact = Session.Is_In_Game();
	RECT client;
	RECT own;
	GetClientRect(parent, &client);
	GetWindowRect(window, &own);
	int span = client.right - client.left;
	int dx = 0;
	if (!compact) {
		int hh = (span - StandardResWidth) / 2;
		dx = (((span - StandardResWidth) / 2) < 0) ? 0 : hh;
	}
	int spanY = client.bottom - client.top;
	int dy = 0;
	if (!compact) {
		int hv = (spanY - StandardResHeight) / 2;
		dy = (((spanY - StandardResHeight) / 2) < 0) ? 0 : hv;
	}
	int h = own.bottom - own.top;
	int w = own.right - own.left;
	MoveWindow(window, dx + client.left + 10, client.bottom - h - dy - 1, w, h, FALSE);
}

// FUNCTION: GAMEMD 0x0060B610
void __fastcall Move_Version_Text(HWND window)
{
	HWND parent = GetParent(window);
	bool compact = Session.Is_In_Game();
	RECT client;
	RECT own;
	GetClientRect(parent, &client);
	GetWindowRect(window, &own);
	int span = client.right - client.left;
	int dx = 0;
	if (!compact) {
		int hh = (span - StandardResWidth) / 2;
		dx = (((span - StandardResWidth) / 2) < 0) ? 0 : hh;
	}
	int w = own.right - own.left;
	int h = own.bottom - own.top;
	int half = Sidebar_Margin(window, w);
	int x = client.right - half - w - dx - client.left;
	MoveWindow(window, x, compact ? SideAddonRect->Height + SideAddonRect->Y - h : SidePanelBottomRect->Height + SidePanelBottomRect->Y - h, w, h, FALSE);
}

namespace OwnerDraw {
HWND CurrentDialogHwnd;
}

// FUNCTION: GAMEMD 0x0060B740
void __fastcall Keep_Control_Position(HWND window)
{
	HWND parent = GetParent(window);
	RECT frame;
	RECT own;
	GetWindowRect(parent, &frame);
	GetWindowRect(window, &own);
	MoveWindow(window, own.left - frame.left, own.top - frame.top, own.right - own.left, own.bottom - own.top, FALSE);
}

// FUNCTION: GAMEMD 0x0060B7A0
void __fastcall Centre_Control(HWND window)
{
	HWND parent = GetParent(window);
	if (Session.Is_In_Game()) {
		RECT own;
		RECT frame;
		GetWindowRect(window, &own);
		GetWindowRect(parent, &frame);
		int spanX = frame.right - frame.left;
		int dx = 0;
		if (spanX > StandardResWidth) {
			int half = (spanX - StandardResWidth) / 2;
			dx = (half < 0) ? 0 : half;
		} else if (spanX < StandardResWidth) {
			dx = (spanX - StandardResWidth) / 2;
		}
		int spanY = frame.bottom - frame.top;
		int dy = 0;
		if (spanY > StandardResHeight) {
			int half = (spanY - StandardResHeight) / 2;
			dy = (half < 0) ? 0 : half;
		} else if (spanY < StandardResHeight) {
			dy = (spanY - StandardResHeight) / 2;
		}
		int x = own.left + dx;
		int y = own.top + dy;
		int w = own.right - own.left;
		int h = own.bottom - own.top;
		if (x < 0) {
			x = 0;
		}
		if (y < 0) {
			y = 0;
		}
		MoveWindow(window, x, y, w, h, FALSE);
	}
}

// FUNCTION: GAMEMD 0x0060B880
bool __fastcall Is_Centred_Control(HWND dialog, HWND control)
{
	OwnerDraw::WinData *data = Find_Data(dialog);
	int type = data ? data->DialogID : 0;
	GetDlgCtrlID(control);
	if (type == IDD_MISSION_LOAD || type == IDD_MISSION_SAVE || type == IDD_OPT_CTRL_GAME_MP || type == IDD_OPT_CTRL_GAME_SP || type == IDD_MISSION_DELETE || type == IDD_SOUND_OPTIONS_DIALOG ||
		type == IDD_OPT_KEYBOARD || type == IDD_MISSION_ABORT || type == IDD_BRIEFING || type == IDD_DIPLOMACY || type == IDD_OPT_CTRL_INTERNET || type == IDD_MPLAYER_DISCONNECT) {
		return true;
	}
	return false;
}


extern const int LowResHeight;

inline bool Is_Multiplayer_Lobby(int type)
{
	return type == IDD_WOL_GAMEOPT || type == IDD_WOL_GUEST || type == IDD_WOL_CUSTOM_MATCH;
}

// FUNCTION: GAMEMD 0x0060B950
void __fastcall Adjust_Control_Position(HWND window)
{
	HWND parent = GetParent(window);
	RECT frame;
	RECT own;
	GetWindowRect(parent, &frame);
	GetWindowRect(window, &own);
	int x = own.left - frame.left;
	int y = own.top - frame.top;
	int w = own.right - own.left;
	int h = own.bottom - own.top;
	int type = OwnerDraw::GetDialogID(parent);
	int id = GetDlgCtrlID(window);
	int old_x = x;
	int old_y = y;
	int old_w = w;
	int old_h = h;
	if (Is_General_Dialog_Type(type) && id == IDC_DIALOG_TITLE) {
		if (Is_Local_Dialog_Type(type)) {
			if (Has_Top_Panel_Animation(type)) {
				if (!Session.Is_In_Game()) {
					y += 1;
				}
			} else {
				if (!Session.Is_In_Game()) {
					y += 7;
					h += 1;
				}
			}
		} else if (Is_Owner_Draw_Subset_Message(type)) {
			if (!Is_Multiplayer_Lobby(type)) {
				y += 2;
			}
		}
	} else if (type == IDD_SKIRMISH_GAME) {
		if (id == IDC_SKIRMISH_UNITCOUNT) {
			y -= 1;
		} else if (id == IDC_SHORT_GAME || id == IDC_MCV_REPACKS || id == IDC_CRATES_APPEAR || id == IDC_SUPER_WEAPONS) {
			x -= 1;
		} else if (id == IDC_PLAYER_NAME) {
			x += 1;
			w += 1;
		}
	} else if (type == IDD_MPLAYER_GAME_LIST) {
		if (id == IDC_INPUT) {
			w -= 1;
		}
	} else if (type == IDD_MPLAYER_HOST || type == IDD_MPLAYER_GUEST) {
		if (id == IDC_PMESSAGES) {
			w += 1;
		} else if (id == IDC_UNITCOUNT) {
			y -= 1;
		} else if (id == IDC_SHORT_GAME || id == IDC_REDEPLOY_MCV || id == IDC_CRATES || id == IDC_SUPER_WEAPONS) {
			x -= 1;
		} else if (id == IDC_CREDITS) {
			y -= 1;
		}
	} else if (type == IDD_SINGLE_PLAYER_SCORE) {
		if (Is_Quick_Control_A(id)) {
			if (VideoModeWidth >= StandardResWidth) {
				y += 10 - (StandardResHeight - LowResHeight) / 2;
			}
		}
	} else if (type == IDD_CAMPAIGN_END_SCORE) {
	} else if (type == IDD_MPSCORE) {
		if (id == IDC_MPSCORE_BAR3 || id == IDC_MPSCORE_BAR4 || id == IDC_MPSCORE_BAR2 || id == IDC_MPSCORE_BAR5) {
			y += 1;
		}
		if (id == IDC_MPSCORE_BAR7 || id == IDC_MPSCORE_BAR6 || id == IDC_MPSCORE_BAR8) {
			y += 2;
		}
		if (id == IDC_MPSCORE_GAME_BAR || id == IDC_MPSCORE_LABEL_BAR || id == IDC_MPSCORE_BAR1 || id == IDC_MPSCORE_BAR2 || id == IDC_MPSCORE_BAR3 || id == IDC_MPSCORE_BAR4 || id == IDC_MPSCORE_BAR5 || id == IDC_MPSCORE_BAR6 || id == IDC_MPSCORE_BAR7 || id == IDC_MPSCORE_BAR8) {
			x += 1;
		}
	} else if (type == IDD_WOL_CUSTOM_MATCH) {
		if (id == IDC_GAMESORT_PASSWORD) {
			x += 1;
		} else if (id == IDC_PMESSAGES) {
			w -= 1;
		}
	} else if (type == IDD_WOL_WELCOME) {
		if (id == IDC_ICON_BADGE_RANK2) {
			x += 1;
		}
	}
	if (type == IDD_SKIRMISH_GAME) {
		x += 0;
	}
	if (x != old_x || y != old_y || w != old_w || h != old_h) {
		MoveWindow(window, x, y, w, h, FALSE);
	}
}

// FUNCTION: GAMEMD 0x0060C0C0
BOOL CALLBACK Move_Child_For_Resolution(HWND window, LPARAM lparam)
{
	HWND parent = GetParent(window);
	if (OwnerDraw::CurrentDialogHwnd == parent) {
		Rect rect;
		rect.X = 0;
		rect.Y = 0;
		rect.Width = 0;
		rect.Height = 0;
		if (Select_Control_Rect(parent, window, &rect)) {
			Move_Control_To_Rect(window, &rect);
		} else if (Is_Sidebar_Button(parent, window)) {
			Move_Sidebar_Button(window, *(Point2D const *)lparam);
		} else if (Is_Sidebar_Control(parent, window)) {
			Move_Sidebar_Control(window, *(Point2D const *)lparam);
		} else if (Is_Bottom_Button(parent, window)) {
			Move_Bottom_Button(window);
		} else if (Is_Bottom_Control(parent, window)) {
			Move_Bottom_Control(window);
		} else if (Is_Hint_Line(parent, window)) {
			Move_Hint_Line(window);
		} else if (Is_Version_Text(parent, window)) {
			Move_Version_Text(window);
		} else if (Is_Centred_Control(parent, window)) {
			Centre_Control(window);
		} else {
			Keep_Control_Position(window);
		}
		Adjust_Control_Position(window);
	}
	return TRUE;
}

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0060C4A0
// OwnerDraw::UpdateControlPosition
void __fastcall UpdateControlPosition(HWND dialog, LPARAM lparam)
{
	MoveWindow(dialog, 0, 0, VideoModeWidth, VideoModeHeight, FALSE);
	OwnerDraw::CurrentDialogHwnd = dialog;
	EnumChildWindows(dialog, Move_Child_For_Resolution, lparam);
}
}

// FUNCTION: GAMEMD 0x0060C4E0
ConvertClass *__fastcall Control_Drawer(HWND dialog)
{
	OwnerDraw::WinData *data = NULL;
	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		return data->StaticShapeDrawer;
	}
	return NULL;
}

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0060C540
// OwnerDraw::Classify_Menu_Dialog
bool __fastcall Classify_Menu_Dialog(HWND dialog)
{
	OwnerDraw::WinData *data = Get_Data(dialog);
	if (data == NULL) {
		return false;
	}
	int type = data->DialogID;
	bool match = type == IDD_BRIEFING || type == IDD_CAMPAIGN || type == IDD_MISSION_ABORT || type == IDD_OPT_KEYBOARD || type == IDD_DIPLOMACY ||
		type == IDD_OPT_DISPLAY || type == IDD_OPT_CTRL_GAME_MP || type == IDD_OPT_CTRL_GAME_SP || type == IDD_RANDOM_MAP || type == IDD_OPT_MAIN ||
		type == IDD_MAIN_MENU || type == IDD_MISSION_DELETE || type == IDD_MISSION_LOAD || type == IDD_MISSION_SAVE || type == IDD_MOVIES_AND_CREDITS ||
		type == IDD_MOVIE_LIST || type == IDD_CAMPAIGN_SCORE || type == IDD_CAMPAIGN_END_SCORE || type == 0x10b || type == IDD_OPT_IPX ||
		type == IDD_MPSCORE || type == IDD_MPLAYER_HOST || type == IDD_MPLAYER_GUEST || type == IDD_MPLAYER_GAME_LIST || type == IDD_OPT_CTRL_SP ||
		type == IDD_OPT_CTRL_MP || type == IDD_OPT_CTRL_INTERNET || type == IDD_MPLAYER_DISCONNECT || type == IDD_CHOOSE_MAP || type == IDD_SINGLE_PLAYER ||
		type == IDD_SKIRMISH_GAME || type == IDD_SOUND_OPTIONS_DIALOG || type == IDD_SOUND_OPTIONS_DIALOG_LITE || type == IDD_SINGLE_PLAYER_SCORE || type == IDD_VERSION ||
		type == IDD_WDT_SELECT_FACTION || type == IDD_WOL_ADD_BUDDY_QUERY || type == IDD_WOL_AUTOLOGIN || type == IDD_WOL_BEGINNICK || type == IDD_WOL_BUDDY_LIST ||
		Is_Multiplayer_Lobby(type) || type == IDD_WDT_LOCATION || type == IDD_WOL_LOGIN_FULL ||
		type == IDD_WOL_LOGIN_LIMITED || type == IDD_WOL_WELCOME_LIMITED || type == IDD_WOL_MATCHING || type == IDD_WOL_MYINFO || type == IDD_WOL_NEWNICK ||
		type == IDD_WOL_NEWNICK_CONSENT || type == IDD_WOL_NEWNICK_NEWSLETTER || type == IDD_WOL_OPTIONS || type == IDD_WOL_WELCOME || type == IDD_MSGBOX_LARGE;
	if (match) {
		data->LayoutBand = DIALOG_BAND_MENU;
		data->HasOpenAnimation = true;
	}
	return match;
}
}

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0060C7D0
// OwnerDraw::Classify_Popup_Dialog
bool __fastcall Classify_Popup_Dialog(HWND dialog)
{
	OwnerDraw::WinData *data = Find_Data(dialog);
	if (data == NULL) {
		return false;
	}
	int type = data->DialogID;
	bool match = type == IDD_PROMPT || type == IDD_OPT_CONFIRM_MODE || type == IDD_MSGBOX_1 || type == IDD_MSGBOX_3 || type == IDD_MSGBOX_2BUTTON || type == IDD_MSGBOX_3BUTTON ||
		type == IDD_WOL_ADD_BUDDY || type == IDD_WOL_DOWNLOAD || type == IDD_WOL_FINDPAGE || type == IDD_WOL_MATCH_FOUND || type == IDD_WOL_NEWGAME || type == IDD_WOL_PAGE_BUDDY ||
		type == IDD_WOL_PASSWORD || type == IDD_WOL_PAGE_REPLY || type == IDD_WOL_WAITING || type == IDD_WOL_CONNECTING || type == IDD_MSGBOX_3_SMALL || type == IDD_MSGBOX_OK_CANCEL ||
		type == IDD_MSGBOX_YES_NO;
	if (match) {
		data->LayoutBand = DIALOG_BAND_POPUP;
	}
	return match;
}
}

// FUNCTION: GAMEMD 0x0060C8D0
unsigned char __fastcall Get_Button_Animation_Flag(HWND dialog)
{
	OwnerDraw::WinData *data = Get_Data(dialog);
	if (data != NULL) {
		return data->HasButtonAnimation;
	}
	return 0;
}

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0060C930
// OwnerDraw::UpdateButtonAnimationFlag
bool __fastcall UpdateButtonAnimationFlag(HWND dialog)
{
	OwnerDraw::WinData *data = Find_Data(dialog);
	if (data == NULL) {
		return false;
	}
	data->HasButtonAnimation = Has_Button_Animation(data->DialogID);
	return data->HasButtonAnimation;
}
}

// FUNCTION: GAMEMD 0x0060C9D0
void __fastcall Set_Button_Animation_Flag(HWND dialog)
{
	OwnerDraw::WinData *data = Get_Data(dialog);
	if (data != NULL) {
		data->HasButtonAnimation = true;
	}
}

// FUNCTION: GAMEMD 0x0060CA30
void __fastcall Clear_Button_Animation_Flag(HWND dialog)
{
	OwnerDraw::WinData *data = Get_Data(dialog);
	if (data != NULL) {
		data->HasButtonAnimation = false;
	}
}

// FUNCTION: GAMEMD 0x0060CA90
unsigned char __fastcall Get_Top_Panel_Animation_Flag(HWND dialog)
{
	OwnerDraw::WinData *data = Get_Data(dialog);
	if (data != NULL) {
		return data->HasTopPanelAnimation;
	}
	return 0;
}

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0060CAF0
// OwnerDraw::UpdateTopPanelAnimationFlag
bool __fastcall UpdateTopPanelAnimationFlag(HWND dialog)
{
	OwnerDraw::WinData *data = Find_Data(dialog);
	if (data == NULL) {
		return false;
	}
	int type = data->DialogID;
	data->HasTopPanelAnimation = Has_Top_Panel_Animation(type);
	return data->HasTopPanelAnimation;
}
}

// FUNCTION: GAMEMD 0x0060CBA0
void __fastcall Set_Top_Panel_Animation_Flag(HWND dialog)
{
	OwnerDraw::WinData *data = Get_Data(dialog);
	if (data != NULL) {
		data->HasTopPanelAnimation = true;
	}
}

// FUNCTION: GAMEMD 0x0060CC00
void __fastcall Clear_Top_Panel_Animation_Flag(HWND dialog)
{
	OwnerDraw::WinData *data = Get_Data(dialog);
	if (data != NULL) {
		data->HasTopPanelAnimation = false;
	}
}

// FUNCTION: GAMEMD 0x0060CC60
unsigned char __fastcall Get_Main_Screen_Animation_Flag(HWND dialog)
{
	OwnerDraw::WinData *data = NULL;
	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		return data->HasMainScreenAnimation;
	}
	return 0;
}

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0060CCC0
// OwnerDraw::UpdateMainScreenAnimationFlag
bool __fastcall UpdateMainScreenAnimationFlag(HWND dialog)
{
	OwnerDraw::WinData *data = Find_Data(dialog);
	if (data == NULL) {
		return false;
	}
	data->HasMainScreenAnimation = Has_Main_Screen_Animation(data->DialogID);
	return data->HasMainScreenAnimation;
}
}

// FUNCTION: GAMEMD 0x0060CD50
unsigned char __fastcall Get_Score_Animation_Flag(HWND dialog)
{
	OwnerDraw::WinData *data = Get_Data(dialog);
	if (data != NULL) {
		return data->HasScoreAnimation;
	}
	return 0;
}

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0060CDB0
// OwnerDraw::UpdateScoreAnimationFlag
bool __fastcall UpdateScoreAnimationFlag(HWND dialog)
{
	OwnerDraw::WinData *data = Find_Data(dialog);
	if (data == NULL) {
		return false;
	}
	data->HasScoreAnimation = Has_Score_Animation(data->DialogID);
	return data->HasScoreAnimation;
}
}

// FUNCTION: GAMEMD 0x0060CE40
SHPStruct *__fastcall Get_Dialog_Background(HWND dialog)
{
	OwnerDraw::WinData *data = NULL;
	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		return data->DialogBackground;
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x0060CEA0
SHPStruct *__fastcall Get_Dialog_Background_Ex(HWND dialog)
{
	OwnerDraw::WinData *data = NULL;
	if (OwnerDraw::Dialogs.getPointer(dialog, &data) && data != NULL) {
		return data->DialogBackgroundEx;
	}
	return NULL;
}

ConvertClass * __fastcall Get_WOL_Sound_Options_Converter(void);
ConvertClass * __fastcall Get_WOL_Options_Converter(void);
ConvertClass * __fastcall Get_Auto_Login_Query_Converter(void);
ConvertClass * __fastcall Get_Quick_Match_Converter(void);
ConvertClass * __fastcall Get_Buddy_List_Converter(void);
ConvertClass * __fastcall Get_New_Nick_Converter(void);
ConvertClass * __fastcall Get_Registration_Screen_Converter(void);
ConvertClass * __fastcall Get_Login_Screen_Converter(void);
ConvertClass * __fastcall Get_Multiplay_Selection_Converter(void);
ConvertClass * __fastcall Get_My_Information_Converter(void);
ConvertClass * __fastcall Get_Custom_Match_Lobby_Converter(void);
ConvertClass * __fastcall Get_Coop_Game_Setup_Converter(void);
ConvertClass * __fastcall Get_Customize_Battle_Converter(void);
ConvertClass * __fastcall Get_Multiplayer_Score_Screen_Converter(void);
ConvertClass * __fastcall Get_FS_Backdrop_Converter(void);
extern SHPStruct * MultiplaySelectionBackdropShape;
extern SHPStruct * MainScreenShape;
extern SHPStruct * CoopGameSetupBackdropShape;
extern SHPStruct * NewNickBackdropShape;
extern SHPStruct * BuddyListBackdropShape;
extern SHPStruct * MyInformationBackdropShape;
extern SHPStruct * RegistrationScreenBackdropShape;
extern SHPStruct * FSBackdropShape;
extern SHPStruct * AutoLoginQueryBackdropShape;
extern SHPStruct * QuickMatchBackdropShape;
extern SHPStruct * CustomMatchLobbyBackdropShape;
extern SHPStruct * CustomizeBattleBackdropShape;
extern SHPStruct * LoginScreenBackdropShape;
extern SHPStruct * MultiplayerScoreScreenBackdropShape;
extern SHPStruct * WOLOptionsBackdropShape;
extern SHPStruct *SideScoreScreenBackdropShape;
extern SHPStruct * MainScreenShape640;
extern SHPStruct * WOLSoundOptionsBackdropShape;

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0060CF00
// OwnerDraw::LoadNotInGameResources
void __fastcall LoadNotInGameResources(HWND dialog)
{
	OwnerDraw::WinData *data = Get_Data(dialog);
	if (data == NULL) {
		return;
	}
	int type = data->DialogID;
	if (type == IDD_CAMPAIGN) {
		data->StaticShapeDrawer = Get_FS_Backdrop_Converter();
		data->DialogBackground = FSBackdropShape;
		data->DialogBackgroundEx = FSBackdropShape;
	} else if (type == IDD_SINGLE_PLAYER_SCORE) {
		data->StaticShapeDrawer = Get_Side_Score_Screen_Converter();
		data->DialogBackground = SideScoreScreenBackdropShape;
		data->DialogBackgroundEx = SideScoreScreenBackdropShape;
	} else if (type == IDD_MPSCORE) {
		data->StaticShapeDrawer = Get_Multiplayer_Score_Screen_Converter();
		data->DialogBackground = MultiplayerScoreScreenBackdropShape;
		data->DialogBackgroundEx = MultiplayerScoreScreenBackdropShape;
	} else if (type == IDD_CAMPAIGN_SCORE) {
		data->StaticShapeDrawer = Get_Side_Score_Screen_Converter();
		data->DialogBackground = SideScoreScreenBackdropShape;
		data->DialogBackgroundEx = SideScoreScreenBackdropShape;
	} else if (type == IDD_CAMPAIGN_END_SCORE) {
		data->StaticShapeDrawer = Get_Side_Score_Screen_Converter();
		data->DialogBackground = SideScoreScreenBackdropShape;
		data->DialogBackgroundEx = SideScoreScreenBackdropShape;
	} else if (type == IDD_CHOOSE_MAP) {
		data->StaticShapeDrawer = Get_Customize_Battle_Converter();
		data->DialogBackground = MainScreenShape640;
		data->DialogBackgroundEx = CustomizeBattleBackdropShape;
	} else if (type == IDD_SKIRMISH_GAME || type == IDD_MPLAYER_HOST || type == IDD_MPLAYER_GUEST || type == IDD_WOL_GAMEOPT || type == IDD_WOL_GUEST) {
		data->StaticShapeDrawer = Get_Coop_Game_Setup_Converter();
		data->DialogBackground = MainScreenShape640;
		data->DialogBackgroundEx = CoopGameSetupBackdropShape;
	} else if (type == IDD_WOL_CUSTOM_MATCH) {
		data->StaticShapeDrawer = Get_Custom_Match_Lobby_Converter();
		data->DialogBackground = MainScreenShape640;
		data->DialogBackgroundEx = CustomMatchLobbyBackdropShape;
	} else if (type == IDD_WOL_MYINFO) {
		data->StaticShapeDrawer = Get_My_Information_Converter();
		data->DialogBackground = MainScreenShape640;
		data->DialogBackgroundEx = MyInformationBackdropShape;
	} else if (type == IDD_WOL_WELCOME || type == IDD_WOL_WELCOME_LIMITED) {
		data->StaticShapeDrawer = Get_Multiplay_Selection_Converter();
		data->DialogBackground = MainScreenShape640;
		data->DialogBackgroundEx = MultiplaySelectionBackdropShape;
	} else if (type == IDD_WOL_LOGIN_FULL || type == IDD_WOL_LOGIN_LIMITED) {
		data->StaticShapeDrawer = Get_Login_Screen_Converter();
		data->DialogBackground = MainScreenShape640;
		data->DialogBackgroundEx = LoginScreenBackdropShape;
	} else if (type == IDD_WOL_NEWNICK || type == IDD_WOL_NEWNICK_CONSENT || type == IDD_WOL_NEWNICK_NEWSLETTER) {
		data->StaticShapeDrawer = Get_Registration_Screen_Converter();
		data->DialogBackground = MainScreenShape640;
		data->DialogBackgroundEx = RegistrationScreenBackdropShape;
	} else if (type == IDD_WOL_BEGINNICK) {
		data->StaticShapeDrawer = Get_New_Nick_Converter();
		data->DialogBackground = MainScreenShape640;
		data->DialogBackgroundEx = NewNickBackdropShape;
	} else if (type == IDD_WOL_BUDDY_LIST) {
		data->StaticShapeDrawer = Get_Buddy_List_Converter();
		data->DialogBackground = MainScreenShape640;
		data->DialogBackgroundEx = BuddyListBackdropShape;
	} else if (type == IDD_WOL_MATCHING) {
		data->StaticShapeDrawer = Get_Quick_Match_Converter();
		data->DialogBackground = MainScreenShape640;
		data->DialogBackgroundEx = QuickMatchBackdropShape;
	} else if (type == IDD_WOL_AUTOLOGIN) {
		data->StaticShapeDrawer = Get_Auto_Login_Query_Converter();
		data->DialogBackground = MainScreenShape640;
		data->DialogBackgroundEx = AutoLoginQueryBackdropShape;
	} else if (type == IDD_WOL_OPTIONS) {
		data->StaticShapeDrawer = Get_WOL_Options_Converter();
		data->DialogBackground = MainScreenShape640;
		data->DialogBackgroundEx = WOLOptionsBackdropShape;
	} else if (type == IDD_SOUND_OPTIONS_DIALOG_LITE) {
		data->StaticShapeDrawer = Get_WOL_Sound_Options_Converter();
		data->DialogBackground = MainScreenShape640;
		data->DialogBackgroundEx = WOLSoundOptionsBackdropShape;
	} else {
		data->StaticShapeDrawer = Get_Shell_Converter();
		data->DialogBackground = MainScreenShape640;
		data->DialogBackgroundEx = MainScreenShape;
	}
}
}

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0060D2C0
// OwnerDraw::SetDialogID
void __fastcall SetDialogID(HWND dialog, int id)
{
	OwnerDraw::WinData *data = Find_Data(dialog);
	if (data != NULL) {
		data->DialogID = id;
	}
}
}

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0060D320
// OwnerDraw::GetDialogID
int __fastcall GetDialogID(HWND dialog)
{
	OwnerDraw::WinData *data = Find_Data(dialog);
	return data ? data->DialogID : 0;
}
}

void __fastcall Show_Title_Movie(HWND dialog);
namespace OwnerDraw {
	HWND __fastcall Begin_Dialog(int resource, DLGPROC proc, int param);
	void __fastcall End_Dialog(HWND window);
}

// FUNCTION: GAMEMD 0x0060D380
int __fastcall Dialog_Box(int resource, DLGPROC proc, bool focus)
{
	int result;
	HWND dialog = OwnerDraw::Begin_Dialog(resource, proc, 0);
	result = 0;
	if (dialog != NULL) {
		SetWindowLong(dialog, DWL_USER, (LONG)&result);
		ShowWindow(dialog, SW_SHOWNORMAL);
		SetForegroundWindow(dialog);
		Keyboard->Clear();
		if (focus) {
			Show_Title_Movie(dialog);
		}
		while (result == 0) {
			Windows_Message_Handler();
			if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH || Session.NetOpen || Session.Suspended) {
				Call_Back();
			} else if (!Main_Loop_Flag() && Main_Loop()) {
				break;
			}
		}
		OwnerDraw::End_Dialog(dialog);
	}
	return result;
}

// FUNCTION: GAMEMD 0x0060D430
void Init_Owner_Draw(void)
{
}

// FUNCTION: GAMEMD 0x0060D440
void Shutdown_Owner_Draw(void)
{
}

int ComboDropClassesRegistered;
namespace OwnerDraw { LRESULT CALLBACK ComboDropWinCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam); }
LRESULT CALLBACK NewEditDefaultHandler(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
namespace OwnerDraw { void Register_Control_Classes(void); }

// FUNCTION: GAMEMD 0x0060D450
// OwnerDraw::Register_Control_Classes
void OwnerDraw::Register_Control_Classes(void)
{
	if (ComboDropClassesRegistered == 1) {
		return;
	}
	ComboDropClassesRegistered = 1;
	WNDCLASS wc;
	memset(&wc, 0, sizeof(wc));
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = OwnerDraw::ComboDropWinCtrlProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = ProgramInstance;
	wc.hIcon = NULL;
	wc.hCursor = NULL;
	wc.hbrBackground = NULL;
	wc.lpszMenuName = "ComboDropWin";
	wc.lpszClassName = "ComboDropWin";
	RegisterClass(&wc);
	memset(&wc, 0, sizeof(wc));
	wc.style = CS_PARENTDC | CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = NewEditDefaultHandler;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = ProgramInstance;
	wc.hIcon = NULL;
	wc.hCursor = NULL;
	wc.hbrBackground = NULL;
	wc.lpszMenuName = NULL;
	wc.lpszClassName = "NewEdit";
	RegisterClass(&wc);
}

// FUNCTION: GAMEMD 0x0060D520
LRESULT CALLBACK NewEditDefaultHandler(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	return DefWindowProc(window, message, wparam, lparam);
}

namespace OwnerDraw {
void OD_Draw_Rect(Surface & surface, Rect const & rect, int offset, int color);
BOOL CALLBACK InitializeCtrl(HWND window, LPARAM lparam);
int CachedSurfaceCount = 0;
extern HWND ComboDropActiveParentHwnd;
extern HWND ComboDropActiveDropHwnd;
int __fastcall DrawWideText(Surface * surface, wchar_t const * text, LTRBStruct * rect, BitFont * font, unsigned color, int style, int unused1, int unused2, int reveal, int fade);
}

void __fastcall Inset_Rect(Rect * rect, int amount);
void __fastcall Remove_Audio_File_Window(HWND window);
BOOL CALLBACK ODRemoveFromDict(HWND window, LPARAM lparam);

HWND OwnerComboHandle;

inline int Get_Item_Text(HWND window, int index, wchar_t * buffer, int size)
{
	WNDPROC proc = NULL;
	OwnerDraw::OriginalWndProcs.getValue(window, proc);
	buffer[0] = 0;
	OwnerDraw::WinNode * item = (OwnerDraw::WinNode *)CallWindowProc(proc, window, LB_GETITEMDATA, index, 0);
	if (item == (OwnerDraw::WinNode *)LB_ERR || item == NULL) {
		item = (OwnerDraw::WinNode *)CallWindowProc(proc, window, CB_GETITEMDATA, index, 0);
	}
	if (item != (OwnerDraw::WinNode *)LB_ERR && item != NULL) {
		wcsncpy(buffer, item->text, size);
		buffer[size - 1] = 0;
		return(wcslen(buffer));
	}
	return(0);
}

// FUNCTION: GAMEMD 0x0060D540
LRESULT CALLBACK OwnerDraw::ComboDropWinCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	static HBRUSH solid_brush = CreateSolidBrush(0x306030);
	RECT rect;
	Get_Display_Rect(window, &rect);
	RECT client;
	GetClientRect(window, &client);
	Rect fill;
	RECT parent_rect;
	memset(&parent_rect, 0, sizeof(parent_rect));
	int scrollbar_width = 2 * OwnerDraw::ControlInsetPx + 18;
	int need_scrollbar = -1;
	int max_top = 0;
	HWND parent = NULL;
	if (OwnerComboHandle) {
		parent = GetParent(OwnerComboHandle);
	}
	OwnerDraw::WinData *parent_data = NULL;
	if (parent) {
		OwnerDraw::Dialogs.getPointer(parent, &parent_data);
		Get_Display_Rect(parent, &parent_rect);
	}
	OwnerDraw::ComboDropActiveParentHwnd = parent;
	OwnerDraw::ComboDropActiveDropHwnd = window;
	OwnerDraw::WinData *data = NULL;
	OwnerDraw::Dialogs.getPointer(window, &data);
	if (data == NULL) {
		DebugString("ComboBox dropdown windata = NULL\n");
	}
	OwnerDraw::WinData *master = NULL;
	if (OwnerComboHandle) {
		OwnerDraw::Dialogs.getPointer(OwnerComboHandle, &master);
	}
	if (message != CB_GETCOUNT && message != CB_GETITEMHEIGHT && message != WM_VSCROLL) {
		int item_count = SendMessageA(OwnerComboHandle, CB_GETCOUNT, 0, 0);
		int item_height = SendMessageA(OwnerComboHandle, CB_GETITEMHEIGHT, 0, 0);
		if (item_height <= 1) {
			item_height = 1;
		}
		need_scrollbar = item_count * item_height > client.bottom - client.top;
		max_top = item_count - (client.bottom - client.top) / item_height;
		if (data) {
			if ((unsigned int)data->attachedWindow > 1) {
				SCROLLINFO info;
				info.fMask = SIF_RANGE | SIF_POS;
				info.nMin = 0;
				info.nMax = max_top;
				info.nPos = data->ComboDrop.scrollTop;
				info.cbSize = sizeof(info);
				SendMessageA(data->attachedWindow, SBM_SETSCROLLINFO, 0, (LPARAM)&info);
			}
			if (data->attachedWindow) {
				BringWindowToTop(data->attachedWindow);
			}
		}
	}
	switch (message) {
	case WM_ERASEBKGND:
		return 0;
	case WM_CREATE: {
		SetCapture(window);
		OwnerComboHandle = *(HWND *)lparam;
		char buffer[100];
		sprintf(buffer, "Dropd=%p  Master=%p  Dlg=%p", window, OwnerComboHandle, GetParent(OwnerComboHandle));
		DebugString(buffer);
		SetTimer(window, 0, 20, NULL);
		return 0;
	}
	case WM_NCDESTROY:
		OwnerDraw::ComboDropActiveDropHwnd = NULL;
		OwnerDraw::ComboDropActiveParentHwnd = NULL;
		ReleaseCapture();
		KillTimer(window, 0);
		break;
	case WM_VSCROLL: {
		int top = SendMessageA(data->attachedWindow, SBM_GETPOS, 0, 0);
		if (top != SendMessageA(window, CB_GETTOPINDEX, 0, 0)) {
			SendMessageA(window, CB_SETTOPINDEX, top, 0);
		}
		break;
	}
	case WM_TIMER: {
		HWND capture = GetCapture();
		if (capture == window) {
			ReleaseCapture();
			Sleep(0);
			SetCapture(capture);
		}
		break;
	}
	case CB_GETTOPINDEX:
		if (data) {
			return data->ComboDrop.scrollTop;
		}
		break;
	case WM_MOUSEMOVE: {
		int x = lparam & 0xffff;
		int y = (unsigned int)lparam >> 16;
		int index = SendMessageA(window, OD_ITEMFROMPOINT, 0, (y << 16) | x);
		if (index != -1) {
			if (data->ComboDrop.selection != index) {
				InvalidateRect(window, NULL, FALSE);
			}
			data->ComboDrop.selection = index;
			HWND tip = GetDlgItem(parent, IDC_TOOLTIP_TEXT);
			if (tip) {
				WideWstring text;
				text = Get_Item_Tip_Text(parent, OwnerComboHandle, index);
				if (wcscmp((wchar_t const *)text.get(), L"")) {
					SendMessageA(tip, OD_SETTEXTW, 0, (LPARAM)text.text());
				} else {
					text = Get_Control_Tip_Text(parent, OwnerComboHandle);
					if (wcscmp((wchar_t const *)text.get(), L"")) {
						SendMessageA(tip, OD_SETTEXTW, 0, (LPARAM)text.text());
					}
				}
			}
		}
		return 0;
	}
	case CB_SETTOPINDEX: {
		int top = wparam;
		int item_count = SendMessageA(OwnerComboHandle, CB_GETCOUNT, 0, 0);
		int item_height = SendMessageA(OwnerComboHandle, CB_GETITEMHEIGHT, 0, 0);
		if (!item_count || !item_height) {
			break;
		}
		int visible = (client.bottom - client.top) / item_height;
		if (top < 0) {
			top = 0;
		}
		int limit = item_count - visible;
		if (limit > 0) {
			if (top > limit) {
				top = limit;
			}
		} else {
			top = 0;
		}
		if (top != data->ComboDrop.scrollTop) {
			data->ComboDrop.scrollTop = top;
			InvalidateRect(window, NULL, FALSE);
		}
		return 0;
	}
	case WM_LBUTTONDOWN:
	case WM_LBUTTONDBLCLK: {
		int x = LOWORD(lparam);
		int y = HIWORD(lparam);
		if (x > client.right && x < client.right + data->scrollBarWidth && y > 0 && y < client.bottom) {
			SendMessageA(data->attachedWindow, message, wparam, lparam);
			break;
		}
		VocClass::PlayGlobal(Rule->GUIComboCloseSound, 1.0f, AUDIO_PAN_CENTER, NULL);
		if (x >= 0 && y >= 0 && x <= client.right && y <= client.bottom) {
			int item_height = SendMessageA(OwnerComboHandle, CB_GETITEMHEIGHT, 0, 0);
			int item_count = SendMessageA(OwnerComboHandle, CB_GETCOUNT, 0, 0);
			int index = y / item_height;
			if (data) {
				index += data->ComboDrop.scrollTop;
			}
			int clamped = index < 0 ? 0 : index;
			int max_index = item_count - 1;
			if (max_index < clamped) {
				clamped = max_index;
			}
			SendMessageA(OwnerComboHandle, CB_SETCURSEL, clamped, 0);
			int id = GetWindowLongA(OwnerComboHandle, GWL_ID);
			if (need_scrollbar) {
				DestroyWindow(data->attachedWindow);
			}
			ReleaseCapture();
			SendMessageA(OwnerComboHandle, CB_SHOWDROPDOWN, FALSE, 0);
			PostMessageA(parent, WM_COMMAND, (id & 0xffff) | (CBN_SELCHANGE << 16), (LPARAM)OwnerComboHandle);
			return 0;
		}
		if (need_scrollbar) {
			DestroyWindow(data->attachedWindow);
		}
		ReleaseCapture();
		SendMessageA(OwnerComboHandle, CB_SHOWDROPDOWN, FALSE, 0);
		return 0;
	}
	case OD_ITEMFROMPOINT: {
		int x = lparam & 0xffff;
		int y = (unsigned int)lparam >> 16;
		int result = -1;
		if (x >= 0 && y >= 0 && x < client.right && y < client.bottom) {
			int item_height = SendMessageA(OwnerComboHandle, CB_GETITEMHEIGHT, 0, 0);
			int item_count = SendMessageA(OwnerComboHandle, CB_GETCOUNT, 0, 0);
			int index = y / item_height + data->ComboDrop.scrollTop;
			int clamped = index < 0 ? 0 : index;
			int max_index = item_count - 1;
			if (max_index < clamped) {
				clamped = max_index;
			}
			result = clamped;
		}
		return result;
	}
	case OD_GETOWNERCOMBO:
		return (LRESULT)OwnerComboHandle;
	case OD_DROPSUBCLASSED:
		data->ComboDrop.selection = SendMessageA(OwnerComboHandle, CB_GETCURSEL, 0, 0);
		return 0;
	case WM_PAINT: {
		BitFont *font = parent_data->Font;
		int item_count = SendMessageA(OwnerComboHandle, CB_GETCOUNT, 0, 0);
		int item_height = SendMessageA(OwnerComboHandle, CB_GETITEMHEIGHT, 0, 0);
		int client_height = client.bottom - client.top;
		Rect dest_rect(rect.left, rect.top, rect.right - rect.left, client_height);
		int selected = data->ComboDrop.selection;
		Rect src;
		src.X = rect.left - parent_rect.left;
		src.Y = rect.top - parent_rect.top;
		src.Width = client.right;
		src.Height = client.bottom;
		if (data->cachedSurface == NULL) {
			Rect dst(0, 0, client.right, client.bottom);
			BSurface *surface = new BSurface(client.right, client.bottom, 2);
			data->cachedSurface = surface;
			OwnerDraw::CachedSurfaceCount++;
			if (parent_data && parent_data->cachedSurface) {
				surface->Blit_From(dst, *parent_data->cachedSurface, src, false, true);
			}
			int total = client.right * client.bottom;
			unsigned short *pixels = (unsigned short *)surface->Lock();
			for (int i = 0; i < total; i++) {
				unsigned short pixel = pixels[i];
				pixels[i] = OD_Blend_Color(pixel, 0, data->alpha);
			}
			surface->Unlock();
		}
		{
			Rect from;
			from.X = 0;
			from.Y = 0;
			from.Width = dest_rect.Width;
			from.Height = dest_rect.Height;
			AlternateSurface->Blit_From(dest_rect, *data->cachedSurface, from, false, true);
		}
		Rect frame(dest_rect);
		int color = ODColorToHiColor(OwnerDraw::DefaultBorderColor);
		if (master && master->disabled) {
			color = ODColorToHiColor(OwnerDraw::AltBorderColor);
		}
		OwnerDraw::OD_Draw_Rect(*AlternateSurface, frame, 2, color);
		if (need_scrollbar && data && data->attachedWindow) {
			Rect outer(dest_rect);
			outer.Width += scrollbar_width;
			OwnerDraw::OD_Draw_Rect(*AlternateSurface, outer, 2, color);
		}
		int first = data->ComboDrop.scrollTop;
		Rect row;
		for (int index = first; index < item_count; index++) {
			row.X = rect.left;
			int width = rect.right - rect.left;
			row.Y = (index - first) * item_height + rect.top;
			if ((index - first) * item_height + item_height > client_height) {
				break;
			}
			wchar_t text[128];
			Get_Item_Text(OwnerComboHandle, index, text, ARRAY_SIZE(text));
			if (index == selected) {
				fill.X = row.X;
				fill.Y = row.Y;
				fill.Width = width;
				fill.Height = item_height;
				int fill_color;
				if (master ? master->disabled : false) {
					fill_color = ODColorToHiColor(OwnerDraw::AltSelectionFillColor);
				} else {
					fill_color = ODColorToHiColor(OwnerDraw::ListSelectionFillColor);
				}
				AlternateSurface->Fill_Rect(fill, fill_color);
			}
			RECT text_rect;
			text_rect.top = row.Y;
			text_rect.left = row.X + 3;
			text_rect.right = row.X + width;
			text_rect.bottom = row.Y + item_height;
			unsigned long text_color = OwnerDraw::PrimaryTextColor;
			if (master && master->disabled) {
				text_color = OwnerDraw::AltComboTextColor;
			}
			if (index < ARRAY_SIZE(master->ComboBox.itemColors) && master && master->ComboBox.itemColors[index] >= 0) {
				text_color = master->ComboBox.itemColors[index];
				if (master->UseItemColorOverrides) {
					Rect fill2;
					fill2.X = row.X;
					fill2.Y = row.Y;
					fill2.Width = width;
					fill2.Height = item_height;
					Inset_Rect(&fill2, 2);
					AlternateSurface->Fill_Rect(fill2, ODColorToHiColor(text_color));
				}
			}
			int max_width = client.right - 20;
			int length = wcslen(text);
			int text_width = font->String_Pixel_Width(text, 0);
			while (length && text_width > max_width) {
				length--;
				text[length] = 0;
				wcscat(text, L"...");
				text_width = font->String_Pixel_Width(text, 0);
			}
			OwnerDraw::DrawWideText(AlternateSurface, text, (LTRBStruct *)&text_rect, font, text_color, DT_VCENTER, 12, 0, 0, 0);
		}
		AlternateSurface->Lock();
		VisibleSurface->Lock();
		Rect screen(dest_rect);
		RECT window_rect;
		GetWindowRect(window, &window_rect);
		screen.X += window_rect.left - rect.left;
		screen.Y += window_rect.top - rect.top;
		VisibleSurface->Blit_From(screen, *AlternateSurface, dest_rect, false, true);
		VisibleSurface->Unlock();
		AlternateSurface->Unlock();
		ValidateRect(window, NULL);
		return 0;
	}
	case WM_DESTROY:
		Remove_Audio_File_Window(window);
		break;
	}
	if (need_scrollbar == 1) {
		if (data && !data->attachedWindow) {
			data->attachedWindow = (HWND)1;
			GetWindowLongA(window, GWL_ID);
			parent = GetParent(window);
			RECT parent_display;
			Get_Display_Rect(parent, &parent_display);
			RECT drop_display;
			Get_Display_Rect(window, &drop_display);
			int left = drop_display.left - parent_display.left;
			int top = drop_display.top - parent_display.top;
			bool alternate = false;
			int x = left - scrollbar_width + client.right;
			int y = top + client.top;
			int height = drop_display.bottom - drop_display.top;
			if (master) {
				alternate = master->disabled;
			}
			HWND scroll = CreateWindowExA(0, "Scrollbar", NULL, WS_CHILD | WS_VISIBLE | WS_TABSTOP | SBS_VERT, x, y, scrollbar_width, height, parent, NULL,
				ProgramInstance, NULL);
			data->attachedWindow = scroll;
			data->scrollBarWidth = scrollbar_width;
			OwnerDraw::InitializeCtrl(scroll, 0);
			OwnerDraw::WinData *scroll_data = NULL;
			OwnerDraw::Dialogs.getPointer(data->attachedWindow, &scroll_data);
			scroll_data->ownerWindow = window;
			scroll_data->disabled = data->disabled;
			SCROLLINFO info;
			info.nMax = max_top;
			info.fMask = SIF_RANGE | SIF_POS;
			info.nMin = 0;
			info.nPos = data->ComboDrop.scrollTop;
			info.cbSize = sizeof(info);
			SendMessageA(data->attachedWindow, SBM_SETSCROLLINFO, 0, (LPARAM)&info);
			SendMessageA(data->attachedWindow, OD_DRAWDISABLED, 0, alternate);
			SetWindowPos(window, NULL, 0, 0, drop_display.right - drop_display.left - scrollbar_width, drop_display.bottom - drop_display.top, SWP_NOMOVE);
			ShowWindow(data->attachedWindow, SW_SHOW);
			BringWindowToTop(data->attachedWindow);
			InvalidateRect(data->attachedWindow, NULL, FALSE);
			UpdateWindow(data->attachedWindow);
			SendMessageA(data->attachedWindow, OD_SETTOP, (WPARAM)data->attachedWindow, TRUE);
			SendMessageA(data->attachedWindow, OD_SETKEEPCAPTURE, 0, TRUE);
			RECT validate;
			validate.left = left;
			validate.top = top;
			validate.right = left + client.right + 1;
			validate.bottom = top + client.bottom + 1;
			ValidateRect(parent, &validate);
		}
	} else if (need_scrollbar == 0 && data && data->attachedWindow && !data->paintDisabled) {
		DestroyWindow(data->attachedWindow);
		ODRemoveFromDict(data->attachedWindow, 0);
		data->attachedWindow = NULL;
		data->scrollBarWidth = 0;
		SetWindowPos(window, NULL, 0, 0, client.right - client.left + scrollbar_width, client.bottom - client.top, SWP_NOMOVE);
		parent = GetParent(window);
		RECT validate_parent;
		Get_Display_Rect(parent, &validate_parent);
		RECT validate;
		validate.left = rect.left - validate_parent.left;
		validate.top = rect.top - validate_parent.top;
		validate.right = validate.left + client.right + scrollbar_width;
		validate.bottom = validate.top + client.bottom + 1;
		ValidateRect(parent, &validate);
	}
	return DefWindowProcA(window, message, wparam, lparam);
}

struct NewEditLink {
	const char *className;
	LONG style;
};

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0060F320
// OwnerDraw::ReplaceEditWithListboxProc
BOOL CALLBACK ReplaceEditWithListboxProc(HWND edit, LPARAM lparam)
{
	LONG style = GetWindowLong(edit, GWL_STYLE);
	SetWindowLong(edit, GWL_USERDATA, 0);
	if ((style & WS_VISIBLE) && !(style & WS_DISABLED)) {
		char name[128];
		GetClassName(edit, name, sizeof(name));
		if (strcmp(name, WC_EDIT) == 0) {
			HWND parent = GetParent(edit);
			RECT rect;
			RECT parent_rect;
			Get_Display_Rect(edit, &rect);
			Get_Display_Rect(parent, &parent_rect);
			int x = rect.left - parent_rect.left;
			int y = rect.top - parent_rect.top;
			DWORD flags = WS_CHILD | LBS_NOINTEGRALHEIGHT | LBS_OWNERDRAWFIXED;
			if (style & WS_TABSTOP) {
				flags = WS_CHILD | WS_TABSTOP | LBS_NOINTEGRALHEIGHT | LBS_OWNERDRAWFIXED;
			}
			HWND list = CreateWindowEx(0, WC_LISTBOX, NULL, flags, x, y, rect.right - rect.left, rect.bottom - rect.top, parent, NULL, ProgramInstance, NULL);
			NewEditLink *link = new NewEditLink;
			link->className = "NewEdit";
			link->style = GetWindowLong(edit, GWL_STYLE);
			SetWindowLong(list, GWL_USERDATA, (LONG)link);
			EnableWindow(edit, FALSE);
			ShowWindow(edit, SW_HIDE);
			EnableWindow(list, TRUE);
			ShowWindow(list, SW_SHOWNORMAL);
			LONG id = GetWindowLong(edit, GWL_ID);
			SetWindowLong(edit, GWL_ID, GetWindowLong(list, GWL_ID));
			SetWindowLong(list, GWL_ID, id);
		}
	}
	return TRUE;
}
}

namespace OwnerDraw {
BOOL CALLBACK SetUserData2(HWND window, LPARAM lparam);

// FUNCTION: GAMEMD 0x0060F4B0
// OwnerDraw::Subclass_Dialog
bool __fastcall Subclass_Dialog(HWND window, LPARAM lparam)
{
	OwnerDraw::Register_Control_Classes();
	CurrentDialogHwnd = window;
	EnumChildWindows(window, SetUserData2, 1);
	SetUserData2(window, 1);
	EnumChildWindows(window, OwnerDraw::ReplaceEditWithListboxProc, 1);
	EnumChildWindows(window, InitializeCtrl, lparam);
	InitializeCtrl(window, lparam);
	EnumChildWindows(window, SetUserData2, 0);
	SetUserData2(window, 0);
	return true;
}
}


void __fastcall Add_Audio_File_Window(HWND window);
void ODCacheImages(void);
namespace OwnerDraw {
LRESULT CALLBACK ScrollBarCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK ListBoxCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK ComboBoxCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK TrackBarCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK StaticCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK TextBoxCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK ButtonCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK AutoRadioButtonHandler(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK CtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

// FUNCTION: GAMEMD 0x0060F760
// OwnerDraw::SetUserData2
BOOL CALLBACK SetUserData2(HWND window, LPARAM lparam)
{
	WinData *data = NULL;
	if (!Dialogs.getPointer(window, &data)) {
		WinData temp;
		Dialogs.add(window, temp);
		Dialogs.getPointer(window, &data);
	}
	data->paintDisabled = lparam;
	return TRUE;
}


// FUNCTION: GAMEMD 0x0060F9A0
// OwnerDraw::InitializeCtrl
BOOL CALLBACK InitializeCtrl(HWND window, LPARAM lparam)
{
	char class_name[128];
	GetClassName(window, class_name, sizeof(class_name));
	LONG style = GetWindowLong(window, GWL_STYLE);
	RECT rect1;
	Get_Display_Rect(window, &rect1);
	RECT rect2;
	GetClientRect(window, &rect2);
	Add_Audio_File_Window(window);
	Initialize();
	if (!PCXInitialized) {
		ODInitMasks();
		ODCacheImages();
		PCXInitialized = 1;
	}
	WNDPROC customProc = NULL;
	int controlType = CONTROL_OTHER;
	NewEditLink *link = (NewEditLink *)GetWindowLong(window, GWL_USERDATA);
	if (link) {
		strcpy(class_name, link->className);
	}
	if (strcmp(class_name, WC_SCROLLBAR) == 0) {
		customProc = ScrollBarCtrlProc;
		controlType = CONTROL_SCROLLBAR;
	} else if (strcmp(class_name, WC_LISTBOX) == 0) {
		customProc = ListBoxCtrlProc;
		controlType = CONTROL_LISTBOX;
	} else if (strcmp(class_name, WC_COMBOBOX) == 0) {
		customProc = ComboBoxCtrlProc;
		controlType = CONTROL_COMBOBOX;
	} else if (strcmp(class_name, TRACKBAR_CLASS) == 0) {
		customProc = TrackBarCtrlProc;
		controlType = CONTROL_TRACKBAR;
	} else if (strcmp(class_name, PROGRESS_CLASS) == 0) {
		customProc = ProgressBarCtrlProc;
		controlType = CONTROL_PROGRESS;
	} else if (strcmp(class_name, "NewEdit") == 0) {
		customProc = NewEditHandler;
		controlType = CONTROL_EDIT;
	} else if (strcmp(class_name, WC_EDIT) == 0) {
		customProc = EditBoxCtrlProc;
		controlType = CONTROL_EDIT;
	} else if (strcmp(class_name, WC_STATIC) == 0) {
		customProc = StaticCtrlProc;
		controlType = CONTROL_STATIC;
	} else if (strcmp(class_name, WC_TABCONTROL) == 0) {
		customProc = TextBoxCtrlProc;
		controlType = CONTROL_TAB;
	} else if (strcmp(class_name, WC_BUTTON) == 0) {
		if ((style & BS_GROUPBOX) == BS_GROUPBOX) {
			customProc = GroupBoxCtrlProc;
			controlType = CONTROL_BUTTON;
		} else if ((style & BS_OWNERDRAW) == BS_OWNERDRAW) {
			customProc = ButtonCtrlProc;
			controlType = CONTROL_BUTTON;
		} else if ((style & BS_AUTOCHECKBOX) == BS_AUTOCHECKBOX) {
			customProc = CheckBoxCtrlProc;
			controlType = CONTROL_BUTTON;
		} else {
			if ((style & BS_AUTORADIOBUTTON) == BS_AUTORADIOBUTTON) {
				customProc = AutoRadioButtonHandler;
			}
			controlType = CONTROL_BUTTON;
		}
	} else if (strcmp(class_name, HOTKEY_CLASS) == 0) {
		customProc = HotkeyCtrlProc;
		controlType = CONTROL_HOTKEY;
	} else {
		customProc = DefaultCtrlProc;
	}
	WNDPROC originalProc = (WNDPROC)SetWindowLong(window, GWL_WNDPROC, (LONG)CtrlProc);
	if (!CustomWndProcs.contains(window)) {
		CustomWndProcs.add(window, customProc);
	}
	if (!OriginalWndProcs.contains(window)) {
		OriginalWndProcs.add(window, originalProc);
	}
	WinData *data = NULL;
	if (!Dialogs.getPointer(window, &data)) {
		WinData temp;
		Dialogs.add(window, temp);
		Dialogs.getPointer(window, &data);
	}
	data->userData = lparam;
	data->ControlType = controlType;
	if (link) {
		data->styleFlags = link->style;
	}
	WNDPROC proc = NULL;
	OriginalWndProcs.getValue(window, proc);
	char text[2048];
	text[0] = 0;
	CallWindowProc(proc, window, WM_GETTEXT, sizeof(text), (LPARAM)text);
	if (text[0]) {
		data->Set_Text(StringTable::LoadString(text, NULL, "D:\\ra2mdpost\\ownrdraw.cpp", 0x1ce0));
	} else {
		data->Set_Text((wchar_t const *)NULL);
	}
	data->hasText = 0;
	SendMessage(window, OD_SUBCLASSED, 0, 0);
	return TRUE;
}
}

int ODLastTooltipTime;
void __fastcall ODDrawBevelDarken(Rect const & rect, Surface & surface, int xpos, int ypos);
namespace OwnerDraw {
int __fastcall PrintTextFixedLength(unsigned color, BitFont * font, Rect const & rect, wchar_t const * text, int length, int x_alignment, int y_alignment, Surface * surface, int reveal);
}


// FUNCTION: GAMEMD 0x00610360
BOOL __fastcall ODCleanupDicts(HWND window)
{
	EnumChildWindows(window, ODRemoveFromDict, 0);
	ODRemoveFromDict(window, 0);
	return TRUE;
}

// FUNCTION: GAMEMD 0x00610570
BOOL CALLBACK ODRemoveFromDict(HWND window, LPARAM lparam)
{
	OwnerDraw::OriginalWndProcs.remove(window);
	OwnerDraw::Dialogs.remove(window);
	OwnerDraw::CustomWndProcs.remove(window);

	void *userdata = (void *)GetWindowLong(window, GWL_USERDATA);
	if (userdata != NULL) {
		delete userdata;
	}
	SetWindowLong(window, GWL_USERDATA, 0);
	Remove_Audio_File_Window(window);
	return TRUE;
}

union ODColorBits {
	struct {
		unsigned int red : 8;
		unsigned int green : 8;
		unsigned int blue : 8;
		unsigned int a : 8;
	};
	int v;
};

// SYNTHETIC: GAMEMD 0x006107A0 SYMBOL
// _$E119
OwnerDraw::Tooltip ODTooltip;

// FUNCTION: GAMEMD 0x006107E0
OwnerDraw::Tooltip::Tooltip(void)
{
	bounds.Set(0, 0, 0, 0);
	background = NULL;
	text[0] = L'\0';
	isActive = false;
	isHidden = false;
	window = (HWND)NULL;
}

// FUNCTION: GAMEMD 0x00610810
bool OwnerDraw::Start_Tooltip(Rect const & rect, wchar_t const * text, HWND window)
{
	OwnerDraw::End_Tooltip();

	ODLastTooltipTime = time(NULL);

	swprintf(ODTooltip.text, StringTable::LoadString("GUI:ToolTip", NULL, "D:\\ra2mdpost\\ownrdraw.cpp", 0x1d21));

	if (text != NULL) {
		wcscpy(ODTooltip.text, text);
	}

	ODTooltip.bounds = rect;
	ODTooltip.isActive = true;
	ODTooltip.window = window;

	return OwnerDraw::Show_Tooltip(true);
}

// FUNCTION: GAMEMD 0x00610950
// OwnerDraw::Show_Tooltip
bool OwnerDraw::Show_Tooltip(bool save_background)
{
	if (ODTooltip.isActive == false) {
		return false;
	}

	if (save_background) {
		if (ODTooltip.background != NULL) {
			delete ODTooltip.background;
		}
		ODTooltip.background = NULL;

		Surface * backgd = new BSurface(ODTooltip.bounds.Width, ODTooltip.bounds.Height, 2);
		ODTooltip.background = backgd;

		Rect drect(0, 0, ODTooltip.bounds.Width, ODTooltip.bounds.Height);
		backgd->Blit_From(drect, *VisibleSurface, ODTooltip.bounds, false, true);
	}

	ODTooltip.isHidden = false;

	Rect rect = ODTooltip.bounds;

	int color;
	if (OwnerDraw::TooltipBackgroundColor == -1) {
		color = -1;
	} else {
		ODColorBits *c = (ODColorBits *)&OwnerDraw::TooltipBackgroundColor;
		color = DSurface::Build_Hicolor_Pixel(c->red, c->green, c->blue);
	}

	VisibleSurface->Lock();
	VisibleSurface->Fill_Rect(rect, color);
	VisibleSurface->Unlock();

	ODDrawBevelDarken(rect, *VisibleSurface, 8, 4);

	OwnerDraw::PrintTextFixedLength(OwnerDraw::PrimaryTextColor, NULL, rect, ODTooltip.text, wcslen(ODTooltip.text), TEXT_ALIGN_CENTER, TEXT_ALIGN_CENTER, VisibleSurface, 0);
	rect.X += 1;
	rect.Y += 1;
	rect.Width -= 2;
	rect.Height -= 2;
	OwnerDraw::OD_Draw_Rect(*VisibleSurface, rect, 1, -1);

	return true;
}

// FUNCTION: GAMEMD 0x00610B50
// OwnerDraw::Hide_Tooltip
bool OwnerDraw::Hide_Tooltip(void)
{
	if (ODTooltip.isActive == false) {
		return false;
	}

	if (ODTooltip.isHidden == (int)true) {
		return false;
	}

	if (ODTooltip.background == NULL) {
		return false;
	}

	Rect drect = ODTooltip.bounds;
	Rect srect(0, 0, ODTooltip.bounds.Width, ODTooltip.bounds.Height);
	VisibleSurface->Blit_From(drect, *ODTooltip.background, srect, false, true);
	ODTooltip.isHidden = true;
	return true;
}

// FUNCTION: GAMEMD 0x00610BF0
bool OwnerDraw::End_Tooltip(void)
{
	if (ODTooltip.isActive == false) {
		return false;
	}

	OwnerDraw::Hide_Tooltip();

	if (ODTooltip.background != NULL) {
		delete ODTooltip.background;
	}
	ODTooltip.background = NULL;

	ODTooltip.isActive = false;
	ODTooltip.isHidden = false;
	return true;
}

unsigned short ODRComponentMask = 0;
unsigned short ODGComponentMask = 0;
unsigned short ODBComponentMask = 0;

namespace OwnerDraw {
HWND ComboDropActiveDropHwnd = NULL;
HWND ComboDropActiveParentHwnd = NULL;
int __fastcall ServiceIMEMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
int GetIMEResult(void);
void CancelIMEComposition(void);
void UpdateIMECompositionString(void);
}
void __fastcall WideToCharString(char * dest, wchar_t const * src, int count);
bool __fastcall Is_Web_Browser_Visible(void);

void __fastcall Inset_Rect(Rect * rect, int dx, int dy);

// FUNCTION: GAMEMD 0x00610CA0
LRESULT CALLBACK OwnerDraw::CtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	static bool was_in_focus = true;
	static LONG min_update_rect[2] = {0xFFFFFF, 0xFFFFFF};
	static POINT max_update_rect;
	static int num_rect_updates;
	static char in_programmatic_reorder;

	if (message == WM_SETCURSOR) {
		return(1);
	}

	if (OwnerDraw::ServiceIMEMessage(window, message, wparam, lparam)) {
		return(OwnerDraw::GetIMEResult());
	}

	WNDPROC specific_proc = NULL;
	OwnerDraw::CustomWndProcs.getValue(window, specific_proc);

	WNDPROC original_proc = NULL;
	OwnerDraw::OriginalWndProcs.getValue(window, original_proc);

	if (message == WM_SYSKEYUP && wparam == VK_TAB) {
		SendMessage(MainWindow, message, wparam, lparam);
	}

	LRESULT result = 0;
	BOOL show_tooltip = FALSE;
	BOOL call_proc = TRUE;
	int anim_state = 0;

	static Dictionary<CtrlMsgData, bool> ctrlmessages(Hash_CtrlMsg);

	CtrlMsgData key;
	key.window = window;
	key.message = message;

	RECT display_rect;
	Get_Display_Rect(window, &display_rect);
	RECT window_rect;
	GetWindowRect(window, &window_rect);
	int offset_x = window_rect.left - display_rect.left;
	int offset_y = window_rect.top - display_rect.top;

	bool mouse_over = false;

	static ArrayList<HWND> hwndarray;

	if (hwndarray.length() != 0) {
		HWND topwindow = NULL;
		hwndarray.getTail(topwindow);

		BOOL allow = FALSE;
		BOOL forward = FALSE;
		if (GetParent(window) == NULL) {
			allow = TRUE;
		}
		if (GetWindowLong(window, GWL_ID) <= 0) {
			allow = TRUE;
		}

		HWND parent = window;
		while (parent) {
			if (parent == topwindow) {
				allow = TRUE;
				break;
			}
			parent = GetParent(parent);
		}

		if (message < WM_MOUSEMOVE || message > WM_MBUTTONDBLCLK) {
			forward = TRUE;
		}
		if (message >= WM_NCMOUSEMOVE && message <= WM_NCMBUTTONDBLCLK) {
			forward = FALSE;
		}
		if (message >= WM_KEYFIRST && message <= WM_KEYLAST) {
			forward = FALSE;
		}
		if (message == WM_SYSKEYUP || message == WM_SYSKEYDOWN || message == WM_SYSCOMMAND || message == WM_SYSCHAR) {
			forward = TRUE;
		}
		if (message == OD_GETTIPTEXT || message == WM_TIMER || message == OD_GETCELLTIP) {
			forward = FALSE;
		}
		if (!allow && !forward) {
			return(0);
		}
	}

	if (ctrlmessages.contains(key)) {
		if (message != WM_COMMAND && message != WM_SYSKEYDOWN && message != WM_SYSKEYUP
			&& message != WM_SYSCOMMAND && message != WM_SYSCHAR) {
			return(0);
		}
	}

	ctrlmessages.remove(key);
	bool processing = true;
	ctrlmessages.add(key, processing);

	RECT client_rect;
	GetClientRect(window, &client_rect);
	RECT disp_rect;
	Get_Display_Rect(window, &disp_rect);

	bool is_paint = false;
	if (message == WM_PAINT) {
		is_paint = true;
		if (!GameInFocus) {
			ValidateRect(window, NULL);
			ctrlmessages.remove(key);
			return(0);
		}
	}

	if (GameInFocus == true && !was_in_focus) {
		InvalidateRect(MainWindow, NULL, FALSE);
	}
	was_in_focus = GameInFocus;

	RECT update_rect;
	if (is_paint) {
		++num_rect_updates;
		GetUpdateRect(window, &update_rect, FALSE);
		update_rect.left += disp_rect.left;
		update_rect.right += disp_rect.left;
		update_rect.top += disp_rect.top;
		update_rect.bottom += disp_rect.top;
	}

	WinData *data = Find_Data(window);

	if (message == OD_HASATTACHED) {
		result = (data && data->attachedWindow);
		call_proc = FALSE;
	} else if (message == OD_SAVEDC && data) {
		HDC hdc = (HDC)lparam;
		HGDIOBJ old = SelectObject(hdc, GetStockObject(SYSTEM_FONT));
		data->font = (HFONT)old;
		SelectObject(hdc, old);
		data->bkMode = GetBkMode(hdc);
		data->bkColor = GetBkColor(hdc);
		data->textColor = GetTextColor(hdc);
		result = 1;
		call_proc = FALSE;
	} else if (message == OD_RESTOREDC && data) {
		HDC hdc = (HDC)lparam;
		SelectObject(hdc, data->font);
		SetBkMode(hdc, data->bkMode);
		SetBkColor(hdc, data->bkColor);
		SetTextColor(hdc, data->textColor);
		result = 1;
		call_proc = FALSE;
	} else if (message == OD_DISABLEPAINT && data) {
		result = data->paintDisabled;
		data->paintDisabled = lparam;
		if (data->attachedWindow) {
			WinData *linkeddata = NULL;
			OwnerDraw::Dialogs.getPointer(data->attachedWindow, &linkeddata);
			if (linkeddata) {
				linkeddata->paintDisabled = lparam;
			}
		}
	} else if (message == OD_SETTOP) {
		HWND found = NULL;
		hwndarray.getTail(found);
		result = (LRESULT)found;

		HWND target = window;
		if (wparam) {
			target = (HWND)wparam;
		}

		for (int index = 0, scan = 0; index < hwndarray.length(); index++) {
			hwndarray.get(found, scan);
			if (found == target) {
				hwndarray.remove(scan);
			} else {
				scan++;
			}
		}

		if (lparam) {
			hwndarray.addTail(target);
			in_programmatic_reorder = 1;
			SetWindowPos(target, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
			in_programmatic_reorder = 0;
		}
		call_proc = FALSE;
	} else if (hwndarray.length() != 0 && message == WM_WINDOWPOSCHANGING) {
		if (in_programmatic_reorder != 1) {
			HWND found = NULL;
			for (int index = 0; index < hwndarray.length(); index++) {
				hwndarray.get(found, index);
				if (found == window) {
					WINDOWPOS *wp = (WINDOWPOS *)lparam;
					if (index == hwndarray.length() - 1 && wp->hwndInsertAfter && (wp->flags & SWP_NOZORDER) == 0) {
						wp->hwndInsertAfter = NULL;
						InvalidateRect(window, NULL, FALSE);
						result = 0;
					} else {
						wp->flags |= SWP_NOOWNERZORDER | SWP_NOZORDER;
						InvalidateRect(window, NULL, FALSE);
						result = 0;
					}
					call_proc = FALSE;
					break;
				}
			}
		}
	} else {
		if (hwndarray.length() != 0 && message == WM_DESTROY) {
			HWND found = NULL;
			for (int index = 0, scan = 0; index < hwndarray.length(); index++) {
				hwndarray.get(found, scan);
				if (found == window) {
					hwndarray.remove(scan);
				} else {
					scan++;
				}
			}
		}

		if (window == ODTooltip.window
			&& (message == WM_NCDESTROY || message == WM_SHOWWINDOW || message == WM_KILLFOCUS)) {
			OwnerDraw::End_Tooltip();
		}

		if (message == WM_ERASEBKGND) {
			result = 1;
			call_proc = FALSE;
		} else {
			if (message == WM_SETFOCUS) {
				if (specific_proc == OwnerDraw::ButtonCtrlProc || specific_proc == OwnerDraw::ListBoxCtrlProc) {
					SetFocus((HWND)wparam);
				}
				if (data && !data->hasFocus) {
					OwnerDraw::CancelIMEComposition();
					data->hasFocus = TRUE;
				}
			} else if (message == WM_KILLFOCUS) {
				data->hasFocus = FALSE;
			} else if (message == WM_SHOWWINDOW) {
				if (wparam == 0 && data) {
					data->animState = 0;
				}
			}

			if (data && message == OD_SETIMAGE) {
				result = (LRESULT)data->image;
				data->image = (Surface *)lparam;
				call_proc = FALSE;
			} else if (data && message == OD_SETALTIMAGE) {
				result = (LRESULT)data->altImage;
				data->altImage = (Surface *)lparam;
				call_proc = FALSE;
			} else if (data && message == OD_TOOLTIPS) {
				result = data->toolTipsEnabled;
				data->toolTipsEnabled = lparam;
				call_proc = FALSE;
			} else {
				if (data && data->toolTipsEnabled) {
					if (message == WM_TIMER || (message >= WM_MOUSEMOVE && message <= WM_MOUSELAST)) {
						Rect corner;
						GetWindowRect(window, (LPRECT)&corner);
						if (WindowFromPoint(*(POINT *)&corner) == window) {
							mouse_over = true;
						}
					}
				}

				if (message == WM_SETTEXT) {
					call_proc = FALSE;
				} else if (message == WM_GETTEXT) {
					call_proc = FALSE;
					result = 0;
				} else if (message == LB_GETTEXT) {
					call_proc = FALSE;
					result = 0;
				} else if (message == CB_ADDSTRING) {
					call_proc = FALSE;
					result = CB_ERR;
				} else if (message == CB_FINDSTRING) {
					call_proc = FALSE;
					result = CB_ERR;
				} else if (message == CB_FINDSTRINGEXACT) {
					call_proc = FALSE;
					result = CB_ERR;
				} else if (message == CB_SELECTSTRING) {
					call_proc = FALSE;
					result = CB_ERR;
				} else if (message == CB_INSERTSTRING) {
					call_proc = FALSE;
					result = CB_ERR;
				} else if (message == CB_GETLBTEXT) {
					call_proc = FALSE;
					result = CB_ERR;
				} else if (message == LB_ADDSTRING) {
					call_proc = FALSE;
					result = LB_ERR;
				} else if (message == LB_FINDSTRING) {
					call_proc = FALSE;
					result = LB_ERR;
				} else if (message == LB_FINDSTRINGEXACT) {
					call_proc = FALSE;
					result = LB_ERR;
				} else if (message == LB_SELECTSTRING) {
					call_proc = FALSE;
					result = LB_ERR;
				} else if (message == LB_INSERTSTRING) {
					call_proc = FALSE;
					result = LB_ERR;
				}

				if (data && message == OD_ISTEXTW) {
					call_proc = FALSE;
					result = (data->hasText == 0);
				} else if (data && message == OD_GETTEXT) {
					char *buffer = (char *)lparam;
					if (buffer) {
						*buffer = '\0';
						if (data->text) {
							::WideToCharString(buffer, data->text, wparam);
							if (wparam > 0) {
								buffer[wparam - 1] = '\0';
							}
						}
					}
				} else if (data && message == OD_GETTEXTW) {
					wchar_t *buffer = (wchar_t *)lparam;
					if (buffer) {
						*buffer = L'\0';
						if (data->text) {
							wcsncpy(buffer, data->text, wparam);
							if ((int)wparam > 0) {
								buffer[wparam - 1] = L'\0';
							}
						}
					}
				} else if (data && message == OD_SETREJECTCHARS) {
					data->rejectChars = (wchar_t *)lparam;
				} else if (data && message == OD_SETTEXT) {
					data->Set_Text((char const *)lparam);
					data->hasText = TRUE;
				} else if (data && message == OD_SETASCIIONLY) {
					result = data->asciiOnly;
					data->asciiOnly = wparam;
					call_proc = FALSE;
				} else if (data && message == OD_SETTEXTW) {
					wchar_t const *old_text = data->text;
					wchar_t const *new_text = (wchar_t const *)lparam;
					bool either = (old_text || new_text);
					bool added = (!old_text && new_text);
					bool removed = (old_text && !new_text);
					bool changed = added || removed || (either && wcscmp(old_text, new_text) != 0);
					data->Set_Text(new_text);
					data->hasText = FALSE;
					if (changed && data->StaticDrawMode == STATIC_DRAW_TYPEWRITER && data->StaticAnimationRunning) {
						KillTimer(window, 0);
						data->StaticAnimationRunning = false;
						SendMessage(window, OD_STARTTEXTREVEAL, 0, 0);
					}
				} else if (message == WM_MOUSEMOVE) {
					HWND parent = GetParent(window);
					HWND tip = GetDlgItem(parent, IDC_TOOLTIP_TEXT);
					if (tip) {
						WideWstring text;
						text = Get_Item_Tip_Text_At(parent, window, LOWORD(lparam), HIWORD(lparam));
						wchar_t const * empty = L"";
						if (!wcscmp(text.get(), empty)) {
							text = Get_Control_Tip_Text(parent, window);
							if (!wcscmp(text.get(), empty)) {
								text = Control_Tooltip(parent, window);
							}
						}
						SendMessage(tip, OD_SETTEXTW, 0, (LPARAM)text.text());
					}
				}

				if (is_paint && data) {
					if (data->paintDisabled) {
						ValidateRect(window, NULL);
						result = CallWindowProc(specific_proc, window, OD_REFRESHNOPAINT, wparam, lparam);
					} else {
						RECT intersect;
						RECT sibling_rect;
						RECT tooltip_rect;
						tooltip_rect.left = ODTooltip.bounds.X;
						tooltip_rect.top = ODTooltip.bounds.Y;
						tooltip_rect.right = ODTooltip.bounds.Width + ODTooltip.bounds.X + 1;
						tooltip_rect.bottom = ODTooltip.bounds.Height + ODTooltip.bounds.Y + 1;
						if (num_rect_updates == 1 && IntersectRect(&intersect, &disp_rect, &tooltip_rect)
							&& OwnerDraw::Hide_Tooltip()) {
							show_tooltip = TRUE;
						}

						if (min_update_rect[0] >= disp_rect.left) {
							min_update_rect[0] = disp_rect.left;
						}
						if (min_update_rect[1] >= disp_rect.top) {
							min_update_rect[1] = disp_rect.top;
						}
						if (max_update_rect.x <= disp_rect.right) {
							max_update_rect.x = disp_rect.right;
						}
						if (max_update_rect.y <= disp_rect.bottom) {
							max_update_rect.y = disp_rect.bottom;
						}

						HWND owner = window;
						while (owner) {
							if (GetWindowLong(owner, DWL_DLGPROC) != 0) {
								break;
							}
							owner = GetParent(owner);
						}

						WinData *ownerdata = NULL;
						if (owner) {
							OwnerDraw::Dialogs.getPointer(owner, &ownerdata);
						}

						if (owner != window) {
							if (ownerdata) {
								anim_state = ownerdata->animState;
							}
						} else if (ownerdata->animState < 1) {
							anim_state = 1;
						} else {
							anim_state = ownerdata->animState;
						}

						if (anim_state < 1) {
							ValidateRect(window, NULL);
							result = 1;
						} else {
							result = CallWindowProc(specific_proc, window, message, wparam, lparam);
							if (ownerdata) {
								ownerdata->animState = anim_state;
							}

							ArrayList<HWND> children;
							EnumChildWindows(window, (WNDENUMPROC)ODAddWindowToList, (LPARAM)&children);

							HWND child = NULL;
							HWND combo_owner = NULL;
							for (int index = 0; index < children.length(); index++) {
								children.get(child, index);

								WNDPROC childproc = NULL;
								OwnerDraw::OriginalWndProcs.getValue(child, childproc);

								if (childproc != (WNDPROC)OwnerDraw::ComboDropWinCtrlProc) {
									InvalidateRect(child, NULL, FALSE);
									UpdateWindow(child);
								} else {
									combo_owner = child;
								}
							}

							if (combo_owner) {
								InvalidateRect(combo_owner, NULL, FALSE);
								UpdateWindow(combo_owner);
							} else if (OwnerDraw::ComboDropActiveDropHwnd
								&& OwnerDraw::ComboDropActiveParentHwnd == owner) {
								RECT drop_rect;
								Get_Display_Rect(OwnerDraw::ComboDropActiveDropHwnd, &drop_rect);
								RECT overlap;
								if (IntersectRect(&overlap, &disp_rect, &drop_rect)) {
									InvalidateRect(OwnerDraw::ComboDropActiveDropHwnd, NULL, FALSE);
									UpdateWindow(OwnerDraw::ComboDropActiveDropHwnd);
								}
							}
						}

						HWND sibling = owner;
						if (anim_state > 0) {
							while (window == owner || num_rect_updates == 1) {
								if (sibling == NULL) {
									break;
								}
								sibling = GetWindow(sibling, GW_HWNDPREV);
								if (sibling == NULL) {
									break;
								}
								if (GetWindowLong(sibling, DWL_DLGPROC)) {
									Get_Display_Rect(sibling, &sibling_rect);
									if (IntersectRect(&intersect, &disp_rect, &sibling_rect)) {
										InvalidateRect(sibling, NULL, FALSE);
										UpdateWindow(sibling);
										break;
									}
								}
							}
						}
					}
					call_proc = FALSE;
				}
			}
		}
	}

	if (call_proc) {
		if (specific_proc) {
			result = CallWindowProc(specific_proc, window, message, wparam, lparam);
		}
	}

	if (message == WM_NCDESTROY) {
		On_WM_NCDESTROY(window);
		ODRemoveFromDict(window, 0);
	}

	ctrlmessages.remove(key);

	if (data && is_paint) {
		if (GetWindowLong(window, DWL_DLGPROC)) {
			if (num_rect_updates > 1) {
				data->animState = 2;
			}
		}

		if (--num_rect_updates == 0) {
			if (!data->paintDisabled && anim_state >= 1 && !Is_Web_Browser_Visible()) {

				Rect rect2(min_update_rect[0], min_update_rect[1], max_update_rect.x - min_update_rect[0], max_update_rect.y - min_update_rect[1]);
				Rect screen_rect;
				screen_rect = rect2;

				if (data->animState == 1) {
					data->animState = 2;
					if (GetWindowLong(window, DWL_DLGPROC) && RunOpenAnimationIfNeeded(window)) {
						data->animState = 3;
					}

					Rect whole_rect(min_update_rect[0], min_update_rect[1], max_update_rect.x - min_update_rect[0], max_update_rect.y - min_update_rect[1]);
					screen_rect = whole_rect;
					screen_rect.X += offset_x;
					screen_rect.Y += offset_y;
					VisibleSurface->Lock();
					AlternateSurface->Lock();
					VisibleSurface->Blit_From(screen_rect, *AlternateSurface, whole_rect, false, true);
					AlternateSurface->Unlock();
					VisibleSurface->Unlock();

					ArrayList<HWND> children;
					EnumChildWindows(window, (WNDENUMPROC)ODAddWindowToList, (LPARAM)&children);
					HWND child = NULL;
					for (int index = 0; index < children.length(); index++) {
						children.get(child, index);
						SendMessage(child, OD_ACTIVATE, 0, 0);
					}

				} else {
					screen_rect = rect2;
					screen_rect.X += offset_x;
					screen_rect.Y += offset_y;

					char class_name[128];
					GetClassName(window, class_name, sizeof(class_name));
					if (strcmp(class_name, WC_COMBOBOX) == 0) {
						Inset_Rect(&rect2, -1, -1);
						Inset_Rect(&screen_rect, -1, -1);
					}
					VisibleSurface->Lock();
					AlternateSurface->Lock();
					VisibleSurface->Blit_From(screen_rect, *AlternateSurface, rect2, false, true);
					AlternateSurface->Unlock();
					VisibleSurface->Unlock();
				}
			}

			min_update_rect[0] = 0xFFFFFF;
			min_update_rect[1] = 0xFFFFFF;
			max_update_rect.x = 0;
			max_update_rect.y = 0;
		}
	}

	if (show_tooltip) {
		OwnerDraw::Show_Tooltip(true);
	}

	if (message == WM_INITDIALOG) {
		result = 0;
	}
	return(result);
}

// SYNTHETIC: GAMEMD 0x00612910 SYMBOL
// _$E123
// SYNTHETIC: GAMEMD 0x00612930 SYMBOL
// _$E122
// FUNCTION: GAMEMD 0x00612A60
// OwnerDraw::DefaultCtrlProc
LRESULT CALLBACK OwnerDraw::DefaultCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	WNDPROC original = NULL;
	OwnerDraw::WinData *data = NULL;
	RECT display;
	RECT client;

	OwnerDraw::OriginalWndProcs.getValue(window, original);
	Get_Display_Rect(window, &display);
	GetClientRect(window, &client);
	OwnerDraw::Dialogs.getPointer(window, &data);

	if (message == WM_CTLCOLOREDIT) {
		SetTextColor((HDC)wparam, OwnerDraw::PrimaryTextColor);
		SetBkMode((HDC)wparam, TRANSPARENT);
		return (LRESULT)GetStockObject(NULL_BRUSH);
	}
	return CallWindowProc(original, window, message, wparam, lparam);
}

namespace OwnerDraw {
void __fastcall ODDrawGradientRect(Rect const & rect, Surface & surface, int color, int amount);
void __fastcall ODDrawDimmedBackground(Rect const & rect, HWND hWnd, int alpha);
}

void __fastcall ODFillRectTrans(Rect * rect, Surface * surface, unsigned short color, int alpha);
int __fastcall Edit_Text(HWND window, wchar_t *out, int size, int *cursor);
void __fastcall Draw_Edit_Text(Surface * surface, Rect * rect, wchar_t * text, int cursor, BitFont * font, unsigned color, int * scroll, int focused, int mask, int draw, int reveal);
namespace OwnerDraw {
void __fastcall OD_Draw_Rect(Surface & surface, Rect const & rect, int offset, int color);
}

namespace OwnerDraw {
extern SHPStruct * CloseButtonShape;
ConvertClass *GetSideButtonConvert(void);
ConvertClass *GetCloseButtonConvert(void);
}
extern RGBClass ShellButtonDisabledColor;

// FUNCTION: GAMEMD 0x00612B70
LRESULT CALLBACK OwnerDraw::ButtonCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	WNDPROC original = NULL;
	OwnerDraw::OriginalWndProcs.getValue(window, original);

	RECT drect;
	memset(&drect, 0, sizeof(drect));
	Get_Display_Rect(window, &drect);

	Rect origin;
	origin.X = drect.left;
	origin.Y = drect.top;
	origin.Width = drect.right - drect.left;
	origin.Height = drect.bottom - drect.top;

	RECT crect;
	memset(&crect, 0, sizeof(crect));
	GetClientRect(window, &crect);

	OwnerDraw::WinData *data = Find_Data(window);
	if (data == NULL) {
		return CallWindowProc(original, window, message, wparam, lparam);
	}

	int state = data->Button.state;
	LONG style = GetWindowLong(window, GWL_STYLE);

	switch (message) {
	case WM_TIMER:
		data->ButtonAlternateFrame = !data->ButtonAlternateFrame;
		InvalidateRect(window, NULL, TRUE);
		break;

	case OD_FLASHBUTTON: {
		OwnerDraw::Dialogs.getPointer(window, &data);
		bool on = lparam == 1;
		if (on && !data->ButtonTimerActive) {
			data->ButtonTimerActive = true;
			SetTimer(window, 0, 1000, NULL);
		} else if (!on && data->ButtonTimerActive) {
			data->ButtonTimerActive = false;
			data->ButtonAlternateFrame = false;
			KillTimer(window, 0);
			InvalidateRect(window, NULL, TRUE);
		}
		break;
	}

	case WM_LBUTTONDOWN:
	case WM_LBUTTONDBLCLK:
		if (data->skipDraw) {
			return 0;
		}
		VocClass::PlayGlobal(Rule->GUIMainButtonSound, 1.0f, AUDIO_PAN_CENTER);
		break;

	case WM_ACTIVATE:
	case WM_KILLFOCUS:
	case WM_MOUSEACTIVATE:
		return 0;

	case WM_PAINT: {
		if (data->skipDraw) {
			ValidateRect(window, NULL);
			return 0;
		}

		Rect rect = origin;
		unsigned color = OwnerDraw::PrimaryTextColor;
		Surface *image;

		if (data->cachedSurface == NULL) {
			Surface *surface = new BSurface(crect.right + 1, crect.bottom + 1, 2);
			data->cachedSurface = surface;
			OwnerDraw::CachedSurfaceCount++;

			Rect dest(0, 0, crect.right + 1, crect.bottom + 1);
			Rect src(drect.left, drect.top, crect.right + 1, crect.bottom + 1);

			surface->Blit_From(dest, *AlternateSurface, src);
		}

		if (data->LayoutBand != LAYOUT_BAND_NONE) {
			ConvertClass *convert = NULL;
			ShapeSet const *shape = NULL;
			int frame = 0;

			if (data->LayoutBand == LAYOUT_BAND_MENU_SIDEBAR) {
				convert = OwnerDraw::GetSmallButtonAnimConvert();
				shape = (ShapeSet const *)OwnerDraw::SmallButtonAnimShape;
				int f = 2;
				if (state & 1) {
					f = 4;
				} else if (data->ButtonAlternateFrame) {
					f = 3;
				}
				frame = f;
			} else if (data->LayoutBand == LAYOUT_BAND_GAME_SIDEBAR) {
				convert = OwnerDraw::GetSideButtonConvert();
				shape = (ShapeSet const *)OwnerDraw::SideButtonShape;
				int f = 0;
				if (state & 1) {
					f = 1;
				} else if (data->ButtonAlternateFrame) {
					f = 2;
				}
				frame = f;
			} else if (data->LayoutBand == LAYOUT_BAND_POPUP) {
				convert = OwnerDraw::GetCloseButtonConvert();
				shape = (ShapeSet const *)OwnerDraw::CloseButtonShape;
				int f = 0;
				if (state & 1) {
					f = 1;
				} else if (data->ButtonAlternateFrame) {
					f = 2;
				}
				frame = f;
			}

			if (style & WS_DISABLED) {
				int pixel;
				if (Session.Is_In_Game()) {
					int side = Scen->PlayerSideIndex;
					if (side == SIDE_GDI) {
						pixel = DSurface::Build_Hicolor_Pixel(AlliedButtonDisabledColor);
					} else if (side == SIDE_NOD) {
						pixel = DSurface::Build_Hicolor_Pixel(SovietButtonDisabledColor);
					} else {
						pixel = DSurface::Build_Hicolor_Pixel(YuriButtonDisabledColor);
					}
				} else {
					pixel = DSurface::Build_Hicolor_Pixel(ShellButtonDisabledColor);
				}
				RGBClass rgb = DSurface::Deconstruct_Hicolor_Pixel(pixel);
				color = PALETTERGB(rgb.Get_Red(), rgb.Get_Green(), rgb.Get_Blue());
			}

			Point2D point = Rect_Top_Left(&rect);
			Rect window_rect = AlternateSurface->Get_Rect();
			if (convert && shape) {
				Draw_Shape(*AlternateSurface, *convert, shape, frame, point, window_rect, SHAPE_WIN_REL);
			}

		} else if (data->image != NULL) {
			image = data->image;
			if ((state & 1) && data->altImage != NULL) {
				image = data->altImage;
			}

			Rect src = rect;
			src.X = 0;
			src.Y = 0;
			AlternateSurface->Blit_From(rect, *image, src);

		} else {
			static char _prev_state = 'u';

			char updown = 'u';
			if (state & 1) {
				updown = 'd';
			}
			if (style & WS_DISABLED) {
				updown = 'u';
			} else if (updown == 'd' && _prev_state == 'u') {
				VocClass::PlayGlobal(Rule->GenericClick, 1.0f, AUDIO_PAN_CENTER);
			}
			_prev_state = updown;

			int widths[2] = {7, 7};
			int margins[2] = {10, 10};
			int heights[2] = {24, 30};

			int index = 0;
			for (unsigned int i = 0; i < 2; i++) {
				if (heights[i] > rect.Height && i != 0) {
					break;
				}
				index = i;
			}

			int height = heights[index];
			int w = widths[index];
			int margin = margins[index];

			if (data->cachedSurface != NULL) {
				Rect cachesrc(0, 0, crect.right + 1, crect.bottom + 1);
				Rect cachedest(drect.left, drect.top, crect.right + 1, crect.bottom + 1);
				AlternateSurface->Blit_From(cachedest, *data->cachedSurface, cachesrc);
				InvalidateRect(window, NULL, FALSE);
			}

			origin.Y += (rect.Height - height) / 2;
			if (state & 1) {
				origin.Y += 2;
			}

			Rect destrect;
			Rect sourcerect;
			char buffer[40];

			sprintf(buffer, "b%c%c_li%d.pcx", updown, 'e', height);
			image = SurfaceCache.GetSurface(buffer);
			origin.Height = image->Get_Height();
			destrect = origin;
			destrect.Width = w;
			sourcerect.Y = 0;
			sourcerect.X = 0;
			destrect.Height = height;
			sourcerect.Width = w;
			sourcerect.Height = height;
			AlternateSurface->Blit_From(destrect, *image, sourcerect);

			sprintf(buffer, "b%c%c_mi%d.pcx", updown, 'e', height);
			image = SurfaceCache.GetSurface(buffer);
			Rect midrect = origin;
			midrect.X += w;
			midrect.Width -= margin;
			midrect.Height = image->Get_Height();
			SurfaceCache.Draw(midrect, *AlternateSurface, *image, 0, 0);

			sprintf(buffer, "b%c%c_ri%d.pcx", updown, 'e', height);
			image = SurfaceCache.GetSurface(buffer);
			destrect = origin;
			destrect.X += origin.Width - margin;
			destrect.Width = margin;
			destrect.Height = image->Get_Height();
			sourcerect.Height = destrect.Height;
			sourcerect.Y = 0;
			sourcerect.X = 0;
			sourcerect.Width = destrect.Width;
			AlternateSurface->Blit_From(destrect, *image, sourcerect);
		}

		if (data->image == NULL && data->text) {
			RECT client;
			GetClientRect(window, &client);

			Rect text_rect(
				origin.X,
				origin.Y + 1,
				origin.Width + origin.X - 2,
				origin.Height + origin.Y);
			if (state & 1) {
				text_rect.X += 2;
				text_rect.Y += 4;
			}
			OwnerDraw::DrawWideText(AlternateSurface, data->text, (LTRBStruct *)&text_rect, data->Font, color, DT_CENTER | DT_VCENTER, 0xc, 0, 0, 0);
		}

		if (data->LayoutBand == LAYOUT_BAND_NONE && (style & WS_DISABLED)) {
			ODFillRectTrans(&rect, AlternateSurface, 0, 128);
		}
		ValidateRect(window, NULL);
		return 0;
	}
	}

	return CallWindowProc(original, window, message, wparam, lparam);
}

// FUNCTION: GAMEMD 0x006137D0
// OwnerDraw::TextBoxCtrlProc
LRESULT CALLBACK OwnerDraw::TextBoxCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	static char string1[64];
	static wchar_t string2[256];

	LRESULT result = 0;
	WNDPROC proc = NULL;
	WinData * data = NULL;
	Dialogs.getPointer(window, &data);
	OriginalWndProcs.getValue(window, proc);

	if (message == WM_ERASEBKGND) {
		return(1);
	}

	if (message == WM_NCPAINT) {
		return(0);
	}

	if (message == OD_SUBCLASSED) {
		RECT rect;
		Get_Display_Rect(window, &rect);

		Surface * surf = SurfaceCache.GetSurface("tab_tlu.pcx");
		SendMessage(window, TCM_SETITEMSIZE, 0, MAKELPARAM(89, surf->Get_Height() - 1));

	}

	if (message == WM_PAINT) {
		RECT winrect;
		Get_Display_Rect(window, &winrect);

		TabCtrl_GetItemCount(window);

		RECT tabrect;
		TabCtrl_GetItemRect(window, 0, &tabrect);
		TabCtrl_GetItemRect(window, 0, &tabrect);

		winrect.top += (tabrect.bottom - tabrect.top) + 3;
		Rect dimrect;
		dimrect.X = winrect.left;
		dimrect.Y = winrect.top;
		dimrect.Width = winrect.right - winrect.left;
		dimrect.Height = winrect.bottom - winrect.top;

		ODDrawDimmedBackground(dimrect, window, 0);
		ValidateRect(window, NULL);

		dimrect.X = winrect.left;
		dimrect.Y = winrect.top;
		dimrect.Width = winrect.right - winrect.left;
		dimrect.Height = winrect.bottom - winrect.top;

		Surface * image = SurfaceCache.GetSurface("tab_fml.pcx");
		if (image) {
			image->Get_Height();
			int width = image->Get_Width();
			SurfaceCache.Draw(Rect(Point2D(winrect.left, winrect.top), width, winrect.bottom - winrect.top), *AlternateSurface, *image, 0, 0);
		}

		image = SurfaceCache.GetSurface("tab_fmr.pcx");
		if (image) {
			image->Get_Height();
			int width = image->Get_Width();
			SurfaceCache.Draw(Rect(winrect.right - width, winrect.top, width, winrect.bottom - winrect.top), *AlternateSurface, *image, 0, 0);
		}

		image = SurfaceCache.GetSurface("tab_ftm.pcx");
		if (image) {
			int height = image->Get_Height();
			image->Get_Width();
			SurfaceCache.Draw(Rect(Point2D(winrect.left, winrect.top), winrect.right - winrect.left, height), *AlternateSurface, *image, 0, 0);
		}

		image = SurfaceCache.GetSurface("tab_fbm.pcx");
		if (image) {
			int height = image->Get_Height();
			image->Get_Width();
			SurfaceCache.Draw(Rect(winrect.left, winrect.bottom - height, winrect.right - winrect.left, height), *AlternateSurface, *image, 0, 0);
		}

		image = SurfaceCache.GetSurface("tab_ftl.pcx");
		if (image) {
			int height = image->Get_Height();
			int width = image->Get_Width();
			AlternateSurface->Blit_From(Rect(Point2D(winrect.left, winrect.top), width, height), *image, Rect(0, 0, width, height));
		}

		image = SurfaceCache.GetSurface("tab_ftr.pcx");
		if (image) {
			int height = image->Get_Height();
			int width = image->Get_Width();
			AlternateSurface->Blit_From(Rect(winrect.right - width, winrect.top, width, height), *image, Rect(0, 0, width, height));
		}

		image = SurfaceCache.GetSurface("tab_fbl.pcx");
		if (image) {
			int height = image->Get_Height();
			int width = image->Get_Width();
			AlternateSurface->Blit_From(Rect(winrect.left, winrect.bottom - height, width, height), *image, Rect(0, 0, width, height));
		}

		image = SurfaceCache.GetSurface("tab_fbr.pcx");
		if (image) {
			int height = image->Get_Height();
			int width = image->Get_Width();
			AlternateSurface->Blit_From(Rect(Point2D(winrect.right - width, winrect.bottom - height), width, height), *image, Rect(0, 0, width, height));
		}

		int current = TabCtrl_GetCurSel(window);
		Get_Display_Rect(window, &winrect);
		int itab = current + 1;

		RECT itemrect;
		while (true) {
			int tab = itab;

			if (TabCtrl_GetItemRect(window, tab, &itemrect)) {
				TC_ITEM item;
				memset(&item, 0, sizeof(item));
				item.pszText = string1;
				item.cchTextMax = sizeof(string1);
				strcpy(string1, "Title");
				item.mask = TCIF_TEXT;
				TabCtrl_GetItem(window, tab, &item);

				char state = 'd';
				if (tab == current) {
					state = 'u';
				}

				dimrect.X = winrect.left + (itemrect.left - MIN(itemrect.left, 6));
				dimrect.Y = itemrect.top + winrect.top;
				dimrect.Width = itemrect.right + (MIN(itemrect.left, 6) - itemrect.left);
				dimrect.Height = itemrect.bottom - itemrect.top;

				char fname[80];
				Surface * tab_lu = SurfaceCache.GetSurface("tab_tlu.pcx");
				sprintf(fname, "tab_tm%c.pcx", state);
				image = SurfaceCache.GetSurface(fname);
				if (image) {
					int height = image->Get_Height();
					image->Get_Width();
					int width = dimrect.Width - 2 * tab_lu->Get_Width();
					int draw_y = dimrect.Y;
					int draw_x = dimrect.X + tab_lu->Get_Width();
					SurfaceCache.Draw(Rect(draw_x, draw_y, width, height), *AlternateSurface, *image, 0, 0);
				}

				sprintf(fname, "tab_tl%c.pcx", state);
				image = SurfaceCache.GetSurface(fname);
				if (image) {
					int height = image->Get_Height();
					int width = image->Get_Width();
					ODColorBits transparent;
					transparent.v = RGB(255, 0, 255);
					SurfaceCache.DrawTrans(Rect(Point2D(dimrect.X, dimrect.Y), width, height), *AlternateSurface, *image, DSurface::Build_Hicolor_Pixel(transparent.red, transparent.green, transparent.blue));
				}

				sprintf(fname, "tab_tr%c.pcx", state);
				image = SurfaceCache.GetSurface(fname);
				if (image) {
					int height = image->Get_Height();
					int width = image->Get_Width();
					Rect trrect;
					trrect.X = dimrect.X + dimrect.Width - width;
					trrect.Y = dimrect.Y;
					trrect.Width = width;
					trrect.Height = height;
					ODColorBits transparent;
					transparent.v = RGB(255, 0, 255);
					SurfaceCache.DrawTrans(trrect, *AlternateSurface, *image, DSurface::Build_Hicolor_Pixel(transparent.red, transparent.green, transparent.blue));
				}

				if (item.pszText) {
					strcpy(string1, item.pszText);
				}

				LTRBStruct text_rect;
				text_rect.Left = dimrect.X;
				text_rect.Right = dimrect.X + dimrect.Width;
				text_rect.Top = dimrect.Y + 6;
				text_rect.Bottom = dimrect.Y + dimrect.Height;

				COLORREF color = SelectedTabTextColor;
				if (itab == current) {
					color = PrimaryTextColor;
				}
				swprintf(string2, L"%hs", string1);
				DrawWideText(AlternateSurface, string2, &text_rect, data->Font, color, DT_CENTER | DT_VCENTER, 0xc, 0, 0, 0);

				ValidateRect(window, &itemrect);
				if (itab == current) {
					break;
				}

				itab++;
			} else {
				itab = 0;
			}
		}

		ValidateRect(window, NULL);
	} else if (proc) {
		result = CallWindowProc(proc, window, message, wparam, lparam);
	}
	return(result);
}

static inline int Copy_Wide_Text(wchar_t *dest, wchar_t const *source, unsigned int capacity)
{
	wcsncpy(dest, source, capacity);
	dest[capacity - 1] = 0;
	return wcslen(dest);
}

// FUNCTION: GAMEMD 0x00614190
// OwnerDraw::EditBoxCtrlProc
LRESULT CALLBACK OwnerDraw::EditBoxCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	WNDPROC proc = NULL;
	OwnerDraw::OriginalWndProcs.getValue(window, proc);

	OwnerDraw::WinData *data = Find_Data(window);
	if (data == NULL) {
		return CallWindowProc(proc, window, message, wparam, lparam);
	}

	if (GetFocus() == window && !data->Edit.focusEnabled) {
		data->Edit.focusPending = 1;
		SetFocus(MainWindow);
	}

	LONG style = GetWindowLong(window, GWL_STYLE);
	char class_name[32];
	char narrow[0x800];
	wchar_t wide[0x800];

	if ((message == WM_KEYUP || message == WM_KEYDOWN) && wparam == VK_TAB) {
		return(0);
	}

	if (message == OD_SUBCLASSED) {
		RECT window_rect;
		GetWindowRect(window, &window_rect);

		RECT client_rect;
		GetClientRect(window, &client_rect);

		RECT parent_rect;
		GetWindowRect(GetParent(window), &parent_rect);

		MoveWindow(window, window_rect.left - parent_rect.left + 1, window_rect.top - parent_rect.top + 1, client_rect.right - 2, client_rect.bottom - 2, FALSE);

		if (GetFocus() == window) {
			data->Edit.focusPending = 1;
			SetFocus(MainWindow);
		}

		if (style & WS_TABSTOP) {
			data->Edit.hadTabStop = 1;
			style &= ~WS_TABSTOP;
			SetWindowLong(window, GWL_STYLE, style);
		}
		return(0);
	}

	else if (message == WM_SETFOCUS) {
		SendMessage(window, EM_SETSEL, (WPARAM)-1, (LPARAM)-1);
		if (!data->Edit.focusEnabled) {
			PostMessage(window, OD_REFOCUS, 0, 0);
		}
		goto invalidate_and_default;
	}

	else if (message == OD_GETTEXT || message == OD_GETTEXTW || message == WM_GETTEXTLENGTH) {
		wide[0] = 0;
		Edit_Text(window, wide, ARRAY_SIZE(wide), NULL);
		if (message == WM_GETTEXTLENGTH) {
			return(wcslen(wide));
		}
		if (message == OD_GETTEXTW) {
			return Copy_Wide_Text((wchar_t *)lparam, wide, wparam);
		}
		::WideToCharString((char *)lparam, wide, wparam);
		((char *)lparam)[wparam - 1] = 0;
		return(strlen((char *)lparam));
	}

	else if (message == OD_SETTEXT || message == OD_SETTEXTW) {
		narrow[0] = 0;
		if (data->text != NULL) {
			WideCharToMultiByte(CP_ACP, 0, data->text, -1, narrow, sizeof(narrow), NULL, NULL);
		}
		return(CallWindowProc(proc, window, WM_SETTEXT, 0, (LPARAM)narrow));
	}

	else if (message == WM_CHAR) {
		if (wparam == VK_RETURN) {
			if (style & ES_MULTILINE) {
				WPARAM len = CallWindowProc(proc, window, WM_GETTEXTLENGTH, 0, 0) + 3;
				char * text = new char[len];
				CallWindowProc(proc, window, WM_GETTEXT, len, (LPARAM)text);
				strcat(text, "\r\n");
				CallWindowProc(proc, window, WM_SETTEXT, 0, (LPARAM)text);
				delete[] text;

				WPARAM command = MAKEWPARAM(GetWindowLong(window, GWL_ID), EN_MAXTEXT);
				SendMessage(GetParent(window), WM_COMMAND, command, (LPARAM)window);
				return(0);
			}
		} else if (wparam == VK_TAB) {
			HWND next = window;
			HWND parent = GetParent(next);
			HWND tab_item = GetNextDlgTabItem(parent, next, FALSE);
			if (tab_item != NULL) {
				next = tab_item;
			}
			SetFocus(next);
			return(0);
		}
		goto call_default;
	}

	else if (message == OD_ACTIVATE) {

		int focus_state = data->Edit.focusPending;
		data->Edit.focusEnabled = 1;
		if (focus_state) {
			SetFocus(window);
			data->Edit.focusPending = 0;
		}
		if (data->Edit.hadTabStop) {
			style |= WS_TABSTOP;
			SetWindowLong(window, GWL_STYLE, style);
		}
		return(0);
	}

	else {
		if (message == WM_PAINT || message == WM_ERASEBKGND) {
			RECT display_rect;
			Get_Display_Rect(window, &display_rect);

			GetClassName(GetParent(window), class_name, sizeof(class_name)/2);
			bool is_combo = strcmp(class_name, "ComboBox") == 0;

			RECT update_rect;
			if (message == WM_PAINT && GetUpdateRect(window, &update_rect, FALSE)) {
				update_rect.left += display_rect.left;
				update_rect.right += display_rect.left;
				update_rect.top += display_rect.top;
				update_rect.bottom += display_rect.top;
			}

			Rect draw_rect;
			draw_rect.X = display_rect.left;
			draw_rect.Y = display_rect.top;
			draw_rect.Width = display_rect.right - display_rect.left + 1;
			draw_rect.Height = display_rect.bottom - display_rect.top + 1;

			OwnerDraw::ODDrawDimmedBackground(draw_rect, window, data->alpha);
			if (!is_combo) {
				OwnerDraw::OD_Draw_Rect(*AlternateSurface, draw_rect, 2, -1);
			}

			static wchar_t _buffer[0x1400];
			int cursor = 0;
			Edit_Text(window, _buffer, ARRAY_SIZE(_buffer), &cursor);

			Rect text_rect;
			text_rect.X = display_rect.left;
			text_rect.Y = display_rect.top;
			text_rect.Width = display_rect.right - display_rect.left + 1;
			text_rect.Height = display_rect.bottom - display_rect.top + 1;

			LONG text_style = GetWindowLong(window, GWL_STYLE);
			Draw_Edit_Text(AlternateSurface, &text_rect, _buffer, cursor, data->Font, OwnerDraw::PrimaryTextColor, &data->scrollStart, data->hasFocus, (text_style & ES_PASSWORD) != 0, 0, 0);

			ValidateRect(window, NULL);
		}

		if (message == WM_CONTEXTMENU) {
			return(1);
		}

		if (message == WM_MOUSEMOVE) {
			return(1);
		}

		if (message == WM_KEYDOWN || message == WM_KEYUP || message == WM_SYSKEYDOWN || message == WM_SYSKEYUP || message == WM_SYSCHAR || message == WM_SYSDEADCHAR || message == WM_KILLFOCUS || message == WM_LBUTTONDOWN) {
		invalidate_and_default:
			GetClassName(GetParent(window), class_name, sizeof(class_name));
			if (strcmp(class_name, "ComboBox") == 0) {
				InvalidateRect(GetParent(window), NULL, FALSE);
			}
			InvalidateRect(window, NULL, FALSE);
		}

	call_default:
		return(CallWindowProc(proc, window, message, wparam, lparam));
	}
	return(0);
}

// FUNCTION: GAMEMD 0x006149B0
int __fastcall Edit_Text(HWND window, wchar_t *out, int size, int *cursor)
{
	WNDPROC proc = NULL;
	OwnerDraw::OriginalWndProcs.getValue(window, proc);
	char buffer[0x400];
	DWORD sel_start;
	DWORD sel_end;
	unsigned int sel = 0;
	buffer[0] = 0;
	CallWindowProc(proc, window, WM_GETTEXT, sizeof(buffer), (LPARAM)buffer);
	if (cursor) {
		sel = HIWORD(CallWindowProc(proc, window, EM_GETSEL, (WPARAM)&sel_start, (LPARAM)&sel_end));
	}
	out[0] = 0;
	MultiByteToWideChar(CP_ACP, 0, buffer, -1, out, size);
	if (cursor) {
		*cursor = _mbsnccnt((unsigned char *)buffer, sel);
	}
	if (size > 0) {
		out[size - 1] = 0;
	}
	int length = wcslen(out);
	wchar_t *clean = new wchar_t[length + 3];
	memset(clean, 0, (length + 3) * sizeof(wchar_t));
	int kept = 0;
	int i = 0;
	for (; i < length; ++i) {
		if (out[i] != L'\r' && out[i] != L'\n') {
			clean[kept++] = out[i];
		}
	}
	if (i != kept) {
		wcscat(clean, L"\r\n");
	}
	wcscpy(out, clean);
	delete clean;
	return wcslen(out);
}

int EditCaretHidden;
namespace OwnerDraw { wchar_t ConvertIMECharToWide(WPARAM, LPARAM); }

// FUNCTION: GAMEMD 0x00614B30
LRESULT CALLBACK OwnerDraw::NewEditHandler(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	WNDPROC proc = NULL;
	int changed = 0;
	int handled = 0;
	if (message == WM_GETDLGCODE) {
		return DLGC_WANTALLKEYS;
	}
	OriginalWndProcs.getValue(window, proc);
	WinData *data = NULL;
	Dialogs.getPointer(window, &data);
	HWND parent = GetParent(window);

	if ((message == WM_KEYUP || message == WM_KEYDOWN) && wparam == VK_TAB) {
		if (message == WM_KEYDOWN) {
			bool shift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
			SendMessage(parent, OD_TABPRESSED, shift, (LPARAM)window);
		}
		return 0;
	}
	if (message == OD_SUBCLASSED) {
		RECT window_rect;
		GetWindowRect(window, &window_rect);
		RECT client_rect;
		GetClientRect(window, &client_rect);
		RECT parent_rect;
		GetWindowRect(parent, &parent_rect);
		SetWindowPos(window, NULL, window_rect.left - parent_rect.left + 1,
		window_rect.top - parent_rect.top + 1, client_rect.right - 2,
		client_rect.bottom - 2, SWP_SHOWWINDOW);
		return 0;
	} else if (message == EM_LIMITTEXT) {
		data->textLimit = wparam;
		if (wparam) {
			data->editText->truncate(wparam);
		}
	} else if (message == OD_GETTEXT || message == OD_GETTEXTW || message == WM_GETTEXTLENGTH) {
		if (message == WM_GETTEXTLENGTH) {
			return data->editText->length();
		}
		WideWstring *query_text = data->editText;
		if (message == OD_GETTEXTW) {
			wcsncpy((wchar_t *)lparam, query_text->get(), wparam);
			((wchar_t *)lparam)[wparam - 1] = 0;
			return wcslen((wchar_t *)lparam);
		}
		WideToCharString((char *)lparam, query_text->get(), wparam);
		((char *)lparam)[wparam - 1] = 0;
		return strlen((char *)lparam);
	} else {
		if (message == OD_SETTEXT || message == OD_SETTEXTW) {
			data->editText->clear();
			data->caretIndex = 0;
			data->scrollStart = 0;
			if (data->text != NULL) {
				data->editText->set(data->text);
			}
			if (data->textLimit) {
				data->editText->truncate((unsigned int)data->textLimit);
			}
			data->caretIndex = data->editText->length();
		}
		if (message == WM_KEYDOWN) {
			if (wparam == VK_RETURN) {
				SendMessage(parent, OD_ENTERPRESSED, 0, (LPARAM)window);
				if (data->styleFlags & ES_MULTILINE) {
					*data->editText += L"\r\n";
					WPARAM command = MAKEWPARAM(GetWindowLong(window, GWL_ID), EN_MAXTEXT);
					SendMessage(parent, WM_COMMAND, command, (LPARAM)window);
				}
				return 0;
			}
		} else if (message == WM_SETFOCUS) {
			data->caretBlink = 0;
			SetTimer(window, 0, 1000, NULL);
		} else if (message == WM_KILLFOCUS) {
			KillTimer(window, 0);
		} else if (message == WM_TIMER) {
			data->caretBlink ^= 1;
			InvalidateRect(window, NULL, FALSE);
		} else {
			if (message == WM_PAINT || message == WM_ERASEBKGND) {
				RECT display_rect;
				Get_Display_Rect(window, &display_rect);
				char paint_class[80];
				GetClassName(parent, paint_class, sizeof(paint_class));
				bool is_combo = strcmp(paint_class, "ComboBox") == 0;
				RECT update_rect;
				if (message == WM_PAINT && GetUpdateRect(window, &update_rect, FALSE)) {
					update_rect.left += display_rect.left;
					update_rect.right += display_rect.left;
					update_rect.top += display_rect.top;
					update_rect.bottom += display_rect.top;
				}
				Rect draw_rect;
				draw_rect.X = display_rect.left;
				draw_rect.Y = display_rect.top;
				draw_rect.Width = display_rect.right - display_rect.left + 1;
				draw_rect.Height = display_rect.bottom - display_rect.top + 1;
				ODDrawDimmedBackground(draw_rect, window, data->alpha);
				if (!is_combo) {
					OD_Draw_Rect(*AlternateSurface, draw_rect, 2, -1);
				}
				display_rect.left += 2;
				Rect text_rect;
				text_rect.X = display_rect.left;
				text_rect.Y = display_rect.top;
				text_rect.Width = display_rect.right - display_rect.left + 1;
				text_rect.Height = display_rect.bottom - display_rect.top + 1;
				EditCaretHidden = data->caretBlink;
				Draw_Edit_Text(AlternateSurface, &text_rect, data->editText->get(),
				data->caretIndex, data->Font, PrimaryTextColor,
				&data->scrollStart, data->hasFocus,
				(data->styleFlags & ES_PASSWORD) != 0, 0, 0);
				ValidateRect(window, NULL);
			}
			if (message == WM_CONTEXTMENU) {
				return 1;
			}
			if (message == WM_MOUSEMOVE) {
				return 1;
			}
		}
		if (message == WM_KEYDOWN || message == WM_SETFOCUS || message == WM_KILLFOCUS ||
		message == WM_KEYUP || message == WM_SYSKEYDOWN || message == WM_SYSKEYUP ||
		message == WM_SYSCHAR || message == WM_SYSDEADCHAR || message == WM_LBUTTONDOWN) {
			char class_name[32];
			GetClassName(parent, class_name, sizeof(class_name));
			if (strcmp(class_name, "ComboBox") == 0) {
				InvalidateRect(parent, NULL, FALSE);
			}
			InvalidateRect(window, NULL, FALSE);
		}
		wchar_t ch = 0;
		if (message == WM_CHAR) {
			if (wparam > 31) {
				ch = (wchar_t)wparam;
			}
		} else if (message == WM_KEYDOWN) {
			switch (wparam) {
			case VK_DELETE:
				if (data->caretIndex < (int)data->editText->length()) {
					data->editText->remove(data->caretIndex, 1);
					changed = 1;
				}
				handled = 1;
				break;
			case VK_BACK:
				if (data->caretIndex > 0) {
					data->editText->remove(--data->caretIndex, 1);
					changed = 1;
				}
				handled = 1;
				break;
			case VK_LEFT:
				if (data->caretIndex > 0) {
					--data->caretIndex;
					return 0;
				}
				handled = 1;
				break;
			case VK_RIGHT:
				if (data->caretIndex < (int)data->editText->length()) {
					++data->caretIndex;
					return 0;
				}
				handled = 1;
				break;
			case VK_END:
				data->caretIndex = data->editText->length();
				return 0;
			case VK_HOME:
				data->caretIndex = 0;
				return 0;
			default:
				break;
			}
		} else if (message == WM_IME_CHAR) {
			ch = ConvertIMECharToWide(wparam, lparam);
			handled = 1;
		} else if (message == OD_INSERTCHAR) {
			ch = (wchar_t)wparam;
			handled = 1;
		}
		if (ch) {
			if ((!data->rejectChars || !wcschr(data->rejectChars, ch)) &&
			(!data->textLimit || (int)data->editText->length() < data->textLimit) &&
			ch > 31 && (!data->asciiOnly || ch < 256)) {
				data->editText->insert(ch, data->caretIndex++);
				changed = 1;
			}
			handled = 1;
		}
		if (changed) {
			int id = (unsigned short)GetWindowLong(window, GWL_ID);
			SendMessage(parent, WM_COMMAND, id | (EN_CHANGE << 16), (LPARAM)window);
			SendMessage(parent, WM_COMMAND, id | (EN_UPDATE << 16), (LPARAM)window);
		}
		if (handled) {
			return 0;
		}
	}
	return CallWindowProc(proc, window, message, wparam, lparam);
}


// Advances the movie a static control plays.
#define STATIC_MOVIE_TIMER	101

static inline void Stop_Static_Movie(OwnerDraw::WinData *data, HWND window)
{
	if (data->StaticMovieHandle != NULL) {
		delete data->StaticMovieHandle;
		data->StaticMovieHandle = NULL;
	}
	KillTimer(window, STATIC_MOVIE_TIMER);
	if (data->StaticMovieAuxHandle != NULL) {
		delete data->StaticMovieAuxHandle;
		data->StaticMovieAuxHandle = NULL;
	}
}

static inline void Play_Static_Movie(OwnerDraw::WinData *data, HWND window, char const *movieName)
{
	Stop_Static_Movie(data, window);
	RECT drect;
	Get_Display_Rect(window, &drect);
	data->StaticMovieHandle = OwnerDraw_InitMovieHandle(movieName, AlternateSurface, NULL);
	if (data->StaticMovieHandle != NULL) {
		data->StaticMovieHandle->SetPosition(drect.left, drect.top);
		MovieHandle *movie = data->StaticMovieHandle;
		MoveWindow(window, drect.left, drect.top, movie->Width, movie->Height, FALSE);
		SetTimer(window, STATIC_MOVIE_TIMER, 34, NULL);
	} else {
		KillTimer(window, STATIC_MOVIE_TIMER);
		if (data->StaticMovieAuxHandle != NULL) {
			delete data->StaticMovieAuxHandle;
			data->StaticMovieAuxHandle = NULL;
		}
	}
}

// FUNCTION: GAMEMD 0x006153E0
// OwnerDraw::StaticCtrlProc
LRESULT CALLBACK OwnerDraw::StaticCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	WinData *data = Find_Data(window);
	RECT text_rect;
	if (data == NULL) {
		return 0;
	}
	switch (message) {
	case WM_DESTROY: {
		if (data->cachedSurface != NULL) {
			delete data->cachedSurface;
			data->cachedSurface = NULL;
		}
		if (data->StaticOwnsShape) {
			delete [] (char *)data->StaticShape;
			data->StaticShape = NULL;
		}
		if (data->StaticDrawMode == STATIC_DRAW_TYPEWRITER) {
			if (data->StaticAnimationRunning) {
				KillTimer(window, 0);
			}
		} else if (data->StaticDrawMode == STATIC_DRAW_ANIMATED) {
			KillTimer(window, 0);
		}
		HWND const movieWindow = window;
		if (data->StaticMovieHandle != NULL) {
			delete data->StaticMovieHandle;
			data->StaticMovieHandle = NULL;
		}
		KillTimer(movieWindow, STATIC_MOVIE_TIMER);
		if (data->StaticMovieAuxHandle != NULL) {
			delete data->StaticMovieAuxHandle;
			data->StaticMovieAuxHandle = NULL;
		}
	}
	default:
		goto call_original;
	case WM_PAINT: {
		if (data->skipDraw) {
			ValidateRect(window, NULL);
			break;
		}
		if (data->StaticMovieHandle != NULL) {
			ValidateRect(window, NULL);
			break;
		}
		if (data->cachedSurface == NULL) {
			RECT drect;
			Get_Display_Rect(window, &drect);
			RECT crect;
			GetClientRect(window, &crect);
			BSurface *surf = new BSurface(crect.right + 1, crect.bottom + 1, 2);
			data->cachedSurface = surf;
			++CachedSurfaceCount;
			Rect dst_rect;
			dst_rect.X = 0;
			dst_rect.Y = 0;
			dst_rect.Width = crect.right + 1;
			dst_rect.Height = crect.bottom + 1;
			Rect src_rect;
			src_rect.X = drect.left;
			src_rect.Y = drect.top;
			src_rect.Width = crect.right + 1;
			src_rect.Height = crect.bottom + 1;
			surf->Blit_From(dst_rect, *AlternateSurface, src_rect);
		}
		Get_Display_Rect(window, &text_rect);
		if (data->StaticFillBackground) {
			Rect rect(text_rect.left, text_rect.top, text_rect.right - text_rect.left, text_rect.bottom - text_rect.top);
			AlternateSurface->Fill_Rect(rect, DSurface::Build_Hicolor_Pixel(GetRValue(data->StaticFillColor), (unsigned char)(data->StaticFillColor >> 8), GetBValue(data->StaticFillColor)));
		}
		bool text = data->StaticDrawMode == STATIC_DRAW_TEXT;
		bool typewriter = data->StaticDrawMode == STATIC_DRAW_TYPEWRITER;
		if (text || typewriter) {
			if (data->text != NULL && (text || (typewriter && data->StaticAnimationRunning))) {
				LONG style = GetWindowLong(window, GWL_STYLE);
				int draw_flags = 16;
				if (style & SS_CENTER) {
					draw_flags = 17;
				} else if (style & SS_RIGHT) {
					draw_flags = 18;
				}
				COLORREF color = data->Static.textColor;
				if (style & WS_DISABLED) {
					color = DisabledTextColor;
				}
				DrawWideText(AlternateSurface, data->text, (LTRBStruct *)&text_rect, data->Font, color, draw_flags, data->StaticTextFlags, 0, data->StaticTextRevealCount, data->StaticColorAdjust);
				if (data->StaticSoundIndex != VOC_NONE) {
					VocClass::PlayGlobal(data->StaticSoundIndex, 1.0f, AUDIO_PAN_CENTER, NULL);
				}
				if (typewriter) {
					int length = wcslen(data->text) + data->StaticColorAdjust + 1;
					if (data->StaticTextRevealCount < length) {
						data->StaticTextRevealCount += data->StaticTextRevealStep;
						if (data->StaticTextRevealCount >= length) {
							KillTimer(window, 0);
						}
					}
				}
			}
		} else {
			bool pcx = data->StaticDrawMode == STATIC_DRAW_PCX;
			bool shape = data->StaticDrawMode == STATIC_DRAW_SHAPE;
			bool animated = data->StaticDrawMode == STATIC_DRAW_ANIMATED;
			if (pcx || shape || animated) {
				int now = GetTickCount();
				if (now - data->StaticLastFrameTick > data->StaticFrameDelayMs) {
					Rect dst_rect(text_rect.left, text_rect.top, text_rect.right - text_rect.left, text_rect.bottom - text_rect.top);
					RECT crect;
					GetClientRect(window, &crect);
					Rect src_rect(crect.left, crect.top, crect.right - crect.left, crect.bottom - crect.top);
					AlternateSurface->Blit_From(dst_rect, *data->cachedSurface, src_rect);
					if (pcx) {
						Surface *image = data->image;
						if (image != NULL) {
							int width = image->Get_Width();
							int height = image->Get_Height();
							Rect rect = dst_rect;
							if (rect.Width > width) {
								rect.X += (rect.Width - width) / 2;
								rect.Width = width;
							}
							if (rect.Height > height) {
								rect.Y += (rect.Height - height) / 2;
								rect.Height = height;
							}
							SurfaceCache.DrawTrans(rect, *AlternateSurface, *image, DSurface::Build_Hicolor_Pixel(255, 0, 255));
						}
					} else if (shape || animated) {
						SHPStruct const *shapes = data->StaticShape;
						if (shapes != NULL) {
							ConvertClass *drawer = data->StaticShapeDrawer;
							int height = shapes->Get_Height();
							int width = shapes->Get_Width();
							Rect rect = dst_rect;
							if (rect.Width > width) {
								rect.X += (rect.Width - width) / 2;
								rect.Width = width;
							}
							if (rect.Height > height) {
								rect.Y += (rect.Height - height) / 2;
								rect.Height = height;
							}
							Point2D point(rect.X, rect.Y);
							Rect bounds = AlternateSurface->Get_Rect();
							int frame = data->StaticCurrentFrame;
							Draw_Shape(*AlternateSurface, *drawer, (ShapeSet const *)shapes, frame, point, bounds, SHAPE_WIN_REL);
							if (animated && data->StaticAnimationRunning) {
								if (++frame >= data->StaticFrameCount) {
									frame = 0;
								}
								data->StaticCurrentFrame = frame;
								if (data->StaticFrameNotifyHwnd != NULL) {
									SendMessage(data->StaticFrameNotifyHwnd, OD_FRAMENOTIFY, frame, (LPARAM)window);
								}
							}
						}
					}
				}
			}
		}
		ValidateRect(window, NULL);
		break;
	}

	case OD_STARTANIM:
		if (data->StaticShape != NULL && data->StaticDrawMode == STATIC_DRAW_ANIMATED && !data->StaticAnimationRunning) {
			data->StaticAnimationRunning = true;
			HWND parent = GetParent(window);
			int interval = Control_Volume(parent, window);
			SetTimer(window, 0, interval, NULL);
		}
		break;

	case OD_SETCOLOR:
		if ((COLORREF)lparam != data->Static.textColor) {
			InvalidateRect(window, NULL, FALSE);
		}
		if (lparam == -1) {
			data->Static.textColor = PrimaryTextColor;
		} else {
			data->Static.textColor = lparam;
		}
		break;

	case OD_SETFILLCOLOR:
		data->StaticFillBackground = true;
		data->StaticFillColor = lparam;
		break;

	case OD_SETTEXTW:
	case OD_SETTEXT: {
		Surface *cachedSurf = data->cachedSurface;
		if (cachedSurf != NULL) {
			Get_Display_Rect(window, &text_rect);
			RECT crect;
			GetClientRect(window, &crect);

			Rect src_rect(0, 0, crect.right + 1, crect.bottom + 1);
			Rect dst_rect(text_rect.left, text_rect.top, src_rect.Width, src_rect.Height);

			AlternateSurface->Blit_From(dst_rect, *cachedSurf, src_rect);
			InvalidateRect(window, NULL, FALSE);
		}
		return 1;
	}

	case OD_STOPANIM:
		if (data->StaticDrawMode == STATIC_DRAW_ANIMATED && data->StaticAnimationRunning) {
			KillTimer(window, 0);
			data->StaticAnimationRunning = false;
		}
		break;

	case OD_STARTTEXTREVEAL:
		if (data->StaticDrawMode == STATIC_DRAW_TYPEWRITER && !data->StaticAnimationRunning) {
			data->StaticAnimationRunning = true;
			data->StaticTextRevealCount = 1;
			SetTimer(window, 0, data->StaticTextRevealDelay, NULL);
			InvalidateRect(window, NULL, FALSE);
		}
		break;

	case OD_SETFRAME:
		if (data->StaticDrawMode == STATIC_DRAW_ANIMATED) {
			data->StaticCurrentFrame = lparam;
			InvalidateRect(window, NULL, TRUE);
		}
		break;

	case OD_GETFRAME: {
		int frame = -1;
		if (data->StaticDrawMode == STATIC_DRAW_ANIMATED) {
			frame = data->StaticCurrentFrame;
		}
		return frame;
	}

	case OD_SETFRAMENOTIFY:
		if (data->StaticDrawMode == STATIC_DRAW_ANIMATED) {
			data->StaticFrameNotifyHwnd = (HWND)lparam;
		}
		break;

	case OD_PLAYMOVIEINDEX:
		if ((int)wparam >= 0 && (int)wparam < Movies.Count()) {
			char const *movieName = Movies[(int)wparam];
			Play_Static_Movie(data, window, movieName);
		}
		break;

	case OD_PLAYMOVIE: {
		Play_Static_Movie(data, window, (char const *)lparam);
		break;
	}

	case OD_STOPMOVIE: {
		Stop_Static_Movie(data, window);
		break;
	}

	case OD_DRAWMOVIE:
		if (data->StaticMovieHandle != NULL) {
			data->StaticMovieHandle->Blit();
		}
		break;

	case OD_PAUSEMOVIE:
		if (data->StaticMovieHandle != NULL) {
			data->StaticMovieHandle->Pause(true);
		}
		break;

	case OD_RESUMEMOVIE:
		if (data->StaticMovieHandle != NULL) {
			data->StaticMovieHandle->Pause(false);
		}
		break;

	case OD_LOOPMOVIE:
		data->StaticLoopMovie = wparam;
		break;

	case WM_TIMER: {
		if (wparam == STATIC_MOVIE_TIMER) {
			if (data->StaticMovieHandle != NULL) {
				if (data->StaticMovieHandle->AdvanceFrame()) {
					InvalidateRect(window, NULL, FALSE);
				}
				if (data->StaticMovieHandle->FramesLeft()) {
					if (data->StaticLoopMovie) {
						data->StaticMovieHandle->SeekToFrame(1);
						DebugString("Looping movie\n");
					} else {
						Stop_Static_Movie(data, window);
					}
				}
			}
			break;
		}
		if (data->StaticDrawMode == STATIC_DRAW_TYPEWRITER) {
			InvalidateRect(window, NULL, TRUE);
			break;
		}
		bool animated = data->StaticDrawMode == STATIC_DRAW_ANIMATED;
		bool still = data->StaticDrawMode == STATIC_DRAW_PCX || data->StaticDrawMode == STATIC_DRAW_SHAPE;
		if (still || animated) {
			int now = GetTickCount();
			if (now - data->StaticLastFrameTick > data->StaticFrameDelayMs) {
				if (still || (animated && data->StaticAnimationRunning)) {
					InvalidateRect(window, NULL, TRUE);
					if (still) {
						KillTimer(window, 0);
						break;
					}
				}
				if (data->StaticFrameCount == 0) {
					KillTimer(window, 0);
					if (data->StaticShape != NULL) {
						data->StaticFrameCount = data->StaticShape->Get_Count();
						SetTimer(window, 0, data->StaticFrameCount, NULL);
					}
				}
			}
		}
		break;
	}

	case WM_MOVE:
	case WM_SIZE:
	case WM_WINDOWPOSCHANGED:
		delete data->cachedSurface;
		data->cachedSurface = NULL;
		InvalidateRect(window, NULL, FALSE);
		break;

	case OD_SUBCLASSED: {
		WNDPROC proc = NULL;
		OriginalWndProcs.getValue(window, proc);
		HWND parent = GetParent(window);
		data->StaticDrawMode = STATIC_DRAW_TEXT;
		data->StaticTextFlags = Control_Slot_Count(parent, window);
		data->Static.textColor = PrimaryTextColor;
		break;
	}


	}
	return 0;

call_original:
	WNDPROC proc = NULL;
	OriginalWndProcs.getValue(window, proc);
	return CallWindowProc(proc, window, message, wparam, lparam);
}

// FUNCTION: GAMEMD 0x006163A0
// OwnerDraw::CheckBoxCtrlProc
LRESULT CALLBACK OwnerDraw::CheckBoxCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	OwnerDraw::WinData *data = Find_Data(window);

	if (data != NULL) {
	switch (message) {
	case BM_GETCHECK:
		return data->CheckBox.checkState;

	case BM_SETCHECK:
		data->CheckBox.checkState = wparam;
		InvalidateRect(window, NULL, FALSE);
		return 0;

	case WM_PAINT:
		if (data->paintDisabled == 0) {
			RECT client;
			GetClientRect(window, &client);
			Rect drect;
			RECT disprect;
			RECT trect;
			Get_Display_Rect(window, &trect);
			Get_Display_Rect(window, &disprect);
			drect = Rect(disprect.left, disprect.top, disprect.right - disprect.left, disprect.bottom - disprect.top);
			drect.Width = 18;
			drect.Height = 18;
			int style = GetWindowLong(window, GWL_STYLE);
			bool checked = data->CheckBox.checkState == BST_CHECKED;
			unsigned char skinned = data->skinned;
			unsigned char variant = data->variant;
			char name[64];
			if (skinned) {
				if (checked) {
					if (variant) {
						strcpy(name, "cce_i.pcx");
					} else {
						strcpy(name, "cce_il.pcx");
					}
				} else {
					if (variant) {
						strcpy(name, "cce_ir.pcx");
					} else {
						strcpy(name, "cue_i.pcx");
					}
				}
			} else {
				char letter = 'u';
				if (checked) {
					letter = 'c';
				}
				sprintf(name, "c%ce_i.pcx", letter);
			}
			Surface *image = SurfaceCache.GetSurface(name, NULL);
			int image_height = image->Get_Height();
			Rect srect(0, 0, image->Get_Width(), image_height);
			AlternateSurface->Blit_From(drect, *image, srect, false, true);
			if (style & WS_DISABLED) {
				ODFillRectTrans(&drect, AlternateSurface, 0, OwnerDraw::DisabledOverlayAlpha);
			}
			trect.left += 26;
			if (data->text) {
				int color = OwnerDraw::PrimaryTextColor;
				if (style & WS_DISABLED) {
					color = OwnerDraw::DisabledTextColor;
				}
				OwnerDraw::DrawWideText(AlternateSurface, data->text, (LTRBStruct *)&trect, data->Font, color, DT_VCENTER, 0xc, 0, 0, 0);
			}
			ValidateRect(window, NULL);
			return 0;
		}
		break;

	case WM_LBUTTONDOWN:
	case WM_LBUTTONDBLCLK: {
		POINT pt;
		pt.x = LOWORD(lparam);
		pt.y = HIWORD(lparam);
		if (pt.x < 18 && pt.y < 18) {
			int checked = data->CheckBox.checkState != 1;
			data->CheckBox.checkState = checked;
			InvalidateRect(window, NULL, FALSE);
			VocClass::PlayGlobal(Rule->GUICheckboxSound, 1.0f, AUDIO_PAN_CENTER);
			HWND parent = GetParent(window);
			SendMessage(parent, WM_COMMAND, MAKEWPARAM(GetWindowLong(window, GWL_ID), checked), (LPARAM)window);
			return(0);
		} else {
			return(0);
		}
	}

	case OD_SUBCLASSED: {
		WNDPROC proc = NULL;
		OwnerDraw::OriginalWndProcs.getValue(window, proc);
		data->CheckBox.checkState = CallWindowProc(proc, window, BM_GETCHECK, 0, 0);
		break;
	}

	case OD_SETSKINNED: {
		unsigned char value = lparam != 0;
		unsigned char old = data->variant;
		data->skinned = value;
		if (old != value) {
			InvalidateRect(window, NULL, FALSE);
		}
		break;
	}

	case WM_SETFOCUS:
	case WM_KILLFOCUS:
		InvalidateRect(window, NULL, FALSE);
		break;

	case OD_SETVARIANT: {
		unsigned char value = lparam != 0;
		unsigned char old = data->variant;
		data->variant = value;
		if (old != value) {
			InvalidateRect(window, NULL, FALSE);
		}
		break;
	}

	case OD_GETVARIANT:
		return data->variant;
	}

	WNDPROC proc = NULL;
	OwnerDraw::OriginalWndProcs.getValue(window, proc);
	return CallWindowProc(proc, window, message, wparam, lparam);
	}
	return 0;
}


// FUNCTION: GAMEMD 0x00616980
// OwnerDraw::AutoRadioButtonHandler
LRESULT CALLBACK OwnerDraw::AutoRadioButtonHandler(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	OwnerDraw::WinData *data = Find_Data(window);

	RECT drect;
	memset(&drect, 0, sizeof(drect));
	Get_Display_Rect(window, &drect);

	Rect origin;
	origin.X = drect.left;
	origin.Y = drect.top;
	origin.Width = drect.right - drect.left;
	origin.Height = drect.bottom - drect.top;

	RECT crect;
	memset(&crect, 0, sizeof(crect));
	GetClientRect(window, &crect);

	int state = data->CheckBox.checkState;
	LONG style = GetWindowLong(window, GWL_STYLE);

	switch (message) {
	case WM_PAINT: {
		Rect rect = origin;
		unsigned color = OwnerDraw::PrimaryTextColor;
		Surface *image;

		if (data->cachedSurface == NULL) {
			Surface *surface = new BSurface(crect.right + 1, crect.bottom + 1, 2);
			data->cachedSurface = surface;
			OwnerDraw::CachedSurfaceCount++;

			Rect dest(0, 0, crect.right + 1, crect.bottom + 1);
			Rect src(drect.left, drect.top, crect.right + 1, crect.bottom + 1);

			surface->Blit_From(dest, *AlternateSurface, src);
		}

		if (data->image != NULL) {
			image = data->image;
			if ((state & 1) && data->altImage != NULL) {
				image = data->altImage;
			}

			Rect src = rect;
			src.X = 0;
			src.Y = 0;
			AlternateSurface->Blit_From(rect, *image, src);

		} else {
			char updown = 'u';
			if (state & 1) {
				updown = 'd';
			}
			if (style & WS_DISABLED) {
				updown = 'u';
			}

			int widths[2] = {7, 7};
			int margins[2] = {10, 10};
			int heights[2] = {24, 30};

			int index = 0;
			for (unsigned int i = 0; i < ARRAY_SIZE(heights); i++) {
				if (heights[i] > rect.Height && i != 0) {
					break;
				}
				index = i;
			}

			int height = heights[index];
			int w = widths[index];
			int margin = margins[index];

			if (data->cachedSurface != NULL) {
				Rect cachesrc(0, 0, crect.right + 1, crect.bottom + 1);
				Rect cachedest(drect.left, drect.top, crect.right + 1, crect.bottom + 1);
				AlternateSurface->Blit_From(cachedest, *data->cachedSurface, cachesrc);
				InvalidateRect(window, NULL, FALSE);
			}

			origin.Y += (rect.Height - height) / 2;
			if (state & 1) {
				origin.Y += 2;
			}

			Rect destrect;
			Rect sourcerect;
			char buffer[40];

			sprintf(buffer, "b%c%c_li%d.pcx", updown, 'e', height);
			image = SurfaceCache.GetSurface(buffer);
			origin.Height = image->Get_Height();
			destrect = origin;
			destrect.Width = w;
			sourcerect.Width = w;
			sourcerect.Y = 0;
			sourcerect.X = 0;
			destrect.Height = height;
			sourcerect.Height = height;
			AlternateSurface->Blit_From(destrect, *image, sourcerect);

			sprintf(buffer, "b%c%c_mi%d.pcx", updown, 'e', height);
			image = SurfaceCache.GetSurface(buffer);
			Rect midrect = origin;
			midrect.X += w;
			midrect.Width -= margin;
			midrect.Height = image->Get_Height();
			SurfaceCache.Draw(midrect, *AlternateSurface, *image, 0, 0);

			sprintf(buffer, "b%c%c_ri%d.pcx", updown, 'e', height);
			image = SurfaceCache.GetSurface(buffer);
			destrect = origin;
			destrect.X += origin.Width - margin;
			destrect.Width = margin;
			destrect.Height = image->Get_Height();
			sourcerect.Height = destrect.Height;
			sourcerect.Y = 0;
			sourcerect.X = 0;
			sourcerect.Width = destrect.Width;
			AlternateSurface->Blit_From(destrect, *image, sourcerect);
		}

		if (data->image == NULL && data->text) {
			RECT client;
			GetClientRect(window, &client);

			Rect text_rect(
				origin.X,
				origin.Y + 1,
				origin.Width + origin.X - 2,
				origin.Height + origin.Y - 2);
			if (state & 1) {
				text_rect.X += 2;
				text_rect.Y += 4;
			}
			OwnerDraw::DrawWideText(AlternateSurface, data->text, (LTRBStruct *)&text_rect, data->Font, color, DT_CENTER | DT_VCENTER, 0xc, 0, 0, 0);
		}

		if (style & WS_DISABLED) {
			ODFillRectTrans(&rect, AlternateSurface, 0, 128);
		}
		ValidateRect(window, NULL);
		return 0;
	}

	case BM_GETCHECK:
		return data->CheckBox.checkState;

	case BM_SETCHECK:
		data->CheckBox.checkState = wparam;
		InvalidateRect(window, NULL, TRUE);
		break;

	case WM_LBUTTONDOWN:
	case WM_LBUTTONDBLCLK:
		if (data->CheckBox.checkState == BST_UNCHECKED) {
			data->CheckBox.checkState = BST_CHECKED;
			InvalidateRect(window, NULL, TRUE);
			VocClass::PlayGlobal(Rule->GenericClick, 1.0f, AUDIO_PAN_CENTER);
			break;
		}
		return 0;

	case WM_LBUTTONUP: {
		LockWindowUpdate(GetParent(window));
		WNDPROC proc = NULL;
		OwnerDraw::OriginalWndProcs.getValue(window, proc);
		LRESULT result = CallWindowProc(proc, window, WM_LBUTTONUP, wparam, lparam);
		LockWindowUpdate(NULL);
		return result;
	}

	case OD_SUBCLASSED: {
		WNDPROC proc = NULL;
		OwnerDraw::OriginalWndProcs.getValue(window, proc);
		data->CheckBox.checkState = CallWindowProc(proc, window, BM_GETCHECK, 0, 0);
		break;
	}
	}

	WNDPROC proc = NULL;
	OwnerDraw::OriginalWndProcs.getValue(window, proc);
	return CallWindowProc(proc, window, message, wparam, lparam);
}

void ODDrawEdgeGlows(Surface & surface, Rect const & rect, BOOL raised, int count, int left_alpha, int top_alpha, int right_alpha, int bottom_alpha);
void ODDrawArrowBitmap(Surface * surface, Rect const & rect, BOOL upward, BOOL pressed, bool dark);

void __fastcall Char_To_Wide(wchar_t * dest, char const * source, int limit);
char * __fastcall Wide_To_Narrow(wchar_t const * text);
static inline WNDPROC Find_Original_Proc(HWND &window)
{
	WNDPROC proc = NULL;
	OwnerDraw::OriginalWndProcs.getValue(window, proc);
	return proc;
}

static inline int Line_Height(BitFont *font)
{
	return font->LineHeight;
}

// FUNCTION: GAMEMD 0x00617250
LRESULT CALLBACK OwnerDraw::ComboBoxCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	static wchar_t _buffer[256];
	LRESULT result = 0;
	int wide = 1;
	bool pass_on = true;
	WNDPROC proc = NULL;
	OwnerDraw::OriginalWndProcs.getValue(window, proc);

	RECT display_rect;
	Get_Display_Rect(window, &display_rect);
	RECT client_rect;
	GetClientRect(window, &client_rect);
	RECT window_rect;
	GetWindowRect(window, &window_rect);

	OwnerDraw::WinData *data = Find_Data(window);
	if (data == NULL) {
		return CallWindowProc(proc, window, message, wparam, lparam);
	}

	wchar_t converted[0x1400];
	switch (message) {
	case WM_DESTROY:
		SendMessage(window, CB_SHOWDROPDOWN, FALSE, 0);
		break;

	case CB_GETITEMDATA:
	case CB_SETITEMDATA:
	case LB_GETITEMDATA:
	case LB_SETITEMDATA: {
		result = CallWindowProc(proc, window, CB_GETITEMDATA, wparam, 0);
		pass_on = false;
		if (result != CB_ERR) {
			if (result == 0) {
				result = CB_ERR;
			} else {
				OwnerDraw::WinNode *item = (OwnerDraw::WinNode *)result;
				if (message == CB_GETITEMDATA || message == LB_GETITEMDATA) {
					result = item->id;
				} else {
					item->id = lparam;
				}
			}
		}
		break;
	}

	case CB_GETCURSEL:
		result = data->ComboBox.curSel;
		pass_on = false;
		break;

	case CB_SETCURSEL: {
		data->ComboBox.curSel = wparam;
		if (wparam != CB_ERR) {
			OwnerDraw::WinNode *item = (OwnerDraw::WinNode *)CallWindowProc(proc, window, CB_GETITEMDATA, wparam, 0);
			if (item != (OwnerDraw::WinNode *)CB_ERR && item != NULL) {
				if (item->data) {
					SendMessage(window, OD_SETTEXTW, 0, (LPARAM)item->text);
				} else {
					char buffer[128];
					::WideToCharString(buffer, item->text, -1);
					SendMessage(window, OD_SETTEXT, 0, (LPARAM)buffer);
				}
			}
		} else {
			SendMessage(window, OD_SETTEXT, 0, (LPARAM)"");
		}
		if ((GetWindowLong(window, GWL_STYLE) & CBS_DROPDOWNLIST) == CBS_DROPDOWN) {
			pass_on = false;
		}
		InvalidateRect(window, NULL, FALSE);
		break;
	}

	case CB_SHOWDROPDOWN: {
		result = 1;
		pass_on = false;
		if (wparam == 0) {
			if (data->ComboBox.dropdown != NULL) {
				ReleaseCapture();
				SendMessage(GetParent(window), OD_SETTOP, (WPARAM)data->ComboBox.dropdown, 0);

				HWND dropdown_window = data->ComboBox.dropdown;
				DestroyWindow(dropdown_window);

				OwnerDraw::WinData *dropdown_data = Find_Data(dropdown_window);
				if (dropdown_data != NULL && dropdown_data->cachedSurface != NULL) {
					delete dropdown_data->cachedSurface;
					dropdown_data->cachedSurface = NULL;
					OwnerDraw::CachedSurfaceCount--;
				}

				OwnerDraw::Dialogs.remove(dropdown_window);
				data->ComboBox.dropdown = NULL;
			}
			break;
		}

		if (data->ComboBox.dropdown != NULL) {
			break;
		}

		RECT parent_rect;
		Get_Display_Rect(GetParent(window), &parent_rect);

		RECT drop_rect;
		SendMessage(window, CB_GETDROPPEDCONTROLRECT, 0, (LPARAM)&drop_rect);
		if (drop_rect.bottom > parent_rect.bottom) {
			drop_rect.bottom = parent_rect.bottom;
		}

		int item_height = SendMessage(window, CB_GETITEMHEIGHT, 0, 0);
		int height = drop_rect.bottom - drop_rect.top;
		int visible = (height - 1) / item_height;
		int count = SendMessage(window, CB_GETCOUNT, 0, 0);
		if (count < 1) {
			count = 1;
		}
		if (data->ComboBoxMaxVisibleDropItems > 0) {
			if (count >= data->ComboBoxMaxVisibleDropItems) {
				count = data->ComboBoxMaxVisibleDropItems;
			}
			height = count * item_height + 1;
		} else if (visible > count) {
			height = count * item_height + 1;
		}

		if (display_rect.bottom + height > parent_rect.bottom) {
			height = parent_rect.bottom - display_rect.bottom;
			if (height < item_height) {
				height = parent_rect.bottom - display_rect.bottom;
			}
		}

		RECT parent_display;
		RECT combo_display;
		HWND parent = GetParent(window);
		Get_Display_Rect(parent, &parent_display);
		Get_Display_Rect(window, &combo_display);

		int x = combo_display.left - parent_display.left;
		int y = combo_display.top - parent_display.top;
		HWND dropdown_window = CreateWindowEx(
			0,
			"ComboDropWin",
			NULL,
			WS_CHILD,
			x,
			client_rect.bottom + y + 1,
			client_rect.right,
			height - height % item_height,
			GetParent(window),
			NULL,
			ProgramInstance,
			window);

		OwnerDraw::WinData *dropdown_data = NULL;
		if (!OwnerDraw::Dialogs.getPointer(dropdown_window, &dropdown_data)) {
			OwnerDraw::WinData tmp;
			OwnerDraw::Dialogs.add(dropdown_window, tmp);
		}

		Add_Audio_File_Window(dropdown_window);
		Add_Audio_File_Window(dropdown_window);
		SendMessage(dropdown_window, OD_DROPSUBCLASSED, 0, 0);
		SendMessage(GetParent(window), OD_SETTOP, (WPARAM)dropdown_window, 1);
		SetCapture(dropdown_window);
		ShowWindow(dropdown_window, SW_SHOWNORMAL);

		data->ComboBox.dropdown = dropdown_window;
		break;
	}

	case WM_COMMAND:
		if (HIWORD(wparam) == EN_CHANGE) {
			if ((GetWindowLong(window, GWL_STYLE) & CBS_DROPDOWNLIST) != CBS_DROPDOWNLIST) {
				SendMessage(GetParent(window), message, MAKEWPARAM(GetDlgCtrlID(window), CBN_EDITCHANGE), (LPARAM)window);
				pass_on = false;
			}
		}
		break;

	case WM_DELETEITEM: {
		DELETEITEMSTRUCT *item = (DELETEITEMSTRUCT *)lparam;
		data->Remove_Node((OwnerDraw::WinNode *)item->itemData);
		if (data->ComboBox.curSel == (int)item->itemID) {
			data->ComboBox.curSel = -1;
		}
		break;
	}

	case WM_LBUTTONDOWN:
	case WM_LBUTTONDBLCLK:
		VocClass::PlayGlobal(Rule->GUIComboOpenSound, 1.0f, AUDIO_PAN_CENTER);
		if ((unsigned short)LOWORD(lparam) > client_rect.right - 20) {
			BOOL show = (SendMessage(window, CB_GETDROPPEDSTATE, 0, 0) != 1);
			PostMessage(window, CB_SHOWDROPDOWN, show, 0);
		}
		result = 0;
		pass_on = false;
		break;

	case OD_ENTERPRESSED:
	case OD_TABPRESSED: {
		HWND parent = GetParent(window);
		SendMessage(parent, message, wparam, lparam);
		break;
	}

	case OD_COMBOFINDSTRING:
	case OD_COMBOFINDSTRINGEXACT:
	case OD_COMBOSELECTSTRING:
		Char_To_Wide(converted, (char const *)lparam, ARRAY_SIZE(converted));
		lparam = (LPARAM)converted;
		// Fall through to the wide-character search.

	case OD_COMBOFINDSTRINGW:
	case OD_COMBOFINDSTRINGEXACTW:
	case OD_COMBOSELECTSTRINGW: {
		int count = CallWindowProc(proc, window, CB_GETCOUNT, 0, 0);
		int found_it = 0;
		pass_on = false;
		if (count == CB_ERR) {
			break;
		}
		for (int i = wparam; i < count && !found_it; i++) {
			result = CallWindowProc(proc, window, CB_GETITEMDATA, i, 0);
			if (result != CB_ERR) {
				OwnerDraw::WinNode *item = (OwnerDraw::WinNode *)result;
				if (message == OD_COMBOFINDSTRINGEXACT || message == OD_COMBOFINDSTRINGEXACTW) {
					found_it = (wcsicmp((wchar_t const *)lparam, item->text) == 0);
				} else {
					found_it = (wcsnicmp((wchar_t const *)lparam, item->text, wcslen((wchar_t const *)lparam)) == 0);
				}
				result = i;
			}
		}
		if (!found_it) {
			result = CB_ERR;
		} else if (message == OD_COMBOSELECTSTRING || message == OD_COMBOSELECTSTRINGW) {
			result = CallWindowProc((WNDPROC)OwnerDraw::ComboBoxCtrlProc, window, CB_SETCURSEL, result, 0);
		}
		break;
	}

	case OD_COMBOINSERTSTRING:
	case OD_COMBOADDSTRING:
		wide = 0;

	case OD_COMBOINSERTSTRINGW:
	case OD_COMBOADDSTRINGW: {
		if (message == OD_COMBOADDSTRING || message == OD_COMBOADDSTRINGW) {
			if (!wide) {
				result = CallWindowProc(proc, window, CB_ADDSTRING, 0, lparam);
			} else {
				result = CallWindowProc(proc, window, CB_ADDSTRING, 0, (LPARAM)Wide_To_Narrow((wchar_t const *)lparam));
			}
		} else {
			if (!wide) {
				result = CallWindowProc(proc, window, CB_INSERTSTRING, wparam, lparam);
			} else {
				result = CallWindowProc(proc, window, CB_INSERTSTRING, wparam, (LPARAM)Wide_To_Narrow((wchar_t const *)lparam));
			}
		}
		pass_on = false;
		if (result == CB_ERR || result == CB_ERRSPACE) {
			break;
		}
		int index = result;
		int length;
		if (wide) {
			length = wcslen((wchar_t const *)lparam);
		} else {
			length = strlen((char const *)lparam);
		}
		OwnerDraw::WinNode *node = data->Add_Node(length);
		if (node != NULL) {
			node->data = wide;
			if (wide) {
				wcscpy(node->text, (wchar_t const *)lparam);
			} else {
				Char_To_Wide(node->text, (char const *)lparam, -1);
			}
			result = CallWindowProc(proc, window, CB_SETITEMDATA, index, (LPARAM)node);
			if (result != CB_ERR && result != CB_ERRSPACE) {
				result = index;
				break;
			}
		} else {
			result = CB_ERRSPACE;
		}
		CallWindowProc(proc, window, CB_DELETESTRING, index, 0);
		if (node != NULL) {
			data->Remove_Node(node);
		}
		break;
	}

	case WM_SETFOCUS:
	case WM_SETTEXT:
	case WM_GETTEXT:
	case WM_GETTEXTLENGTH:
	case CB_LIMITTEXT:
	case OD_SETTEXTW:
	case OD_GETTEXTW:
	case OD_SETTEXT:
	case OD_GETTEXT: {
		if ((GetWindowLong(window, GWL_STYLE) & CBS_DROPDOWNLIST) == CBS_DROPDOWNLIST) {
			break;
		}
		HWND child = GetWindow(window, GW_CHILD);
		while (child) {
			char class_name[16];
			GetClassName(child, class_name, sizeof(class_name));
			if (stricmp(class_name, "listbox") == 0) {
				if (message == WM_SETFOCUS) {
					SetFocus(child);
					result = 0;
				} else if (message == CB_LIMITTEXT) {
					result = SendMessage(child, EM_LIMITTEXT, wparam, lparam);
				} else {
					result = SendMessage(child, message, wparam, lparam);
				}
			}
			child = GetWindow(child, GW_HWNDNEXT);
		}
		pass_on = false;
		break;
	}

	case OD_COMBOGETTEXT:
		wide = 0;

	case CB_GETLBTEXTLEN:
	case OD_COMBOGETTEXTW:
	case OD_COMBOISTEXTW: {
		if (lparam != 0 && message != CB_GETLBTEXTLEN && message != OD_COMBOISTEXTW) {
			if (wide) {
				*(wchar_t *)lparam = 0;
			} else {
				*(char *)lparam = 0;
			}
		}
		pass_on = false;
		result = wparam;
		if (result != CB_ERR) {
			result = CallWindowProc(proc, window, CB_GETITEMDATA, wparam, 0);
			if (result != CB_ERR && result != 0) {
				OwnerDraw::WinNode *item = (OwnerDraw::WinNode *)result;
				if (message == OD_COMBOISTEXTW) {
					result = item->data;
				} else {
					result = wcslen(item->text);
					if (message == OD_COMBOGETTEXTW || message == OD_COMBOGETTEXT) {
						if (wide) {
							wcscpy((wchar_t *)lparam, item->text);
						} else {
							::WideToCharString((char *)lparam, item->text, -1);
						}
					}
				}
			}
		}
		if (result < 0) {
			result = 0;
		}
		break;
	}

	case WM_ERASEBKGND:
		result = 0;
		pass_on = false;
		break;

	case OD_SETCOLOR:
		if ((unsigned int)wparam <= 50) {
			data->ComboBox.itemColors[wparam] = lparam;
		}
		break;

	case OD_FILLITEMCOLORS:
		data->UseItemColorOverrides = (lparam == 1);
		break;

	case OD_DRAWDISABLED:
		data->disabled = (lparam == 1);
		break;

	case OD_SETMAXDROPITEMS:
		data->ComboBoxMaxVisibleDropItems = lparam;
		break;

	case OD_ITEMFROMPOINT: {
		HWND dropdown_window = data->ComboBox.dropdown;
		LRESULT drop_result = CB_ERR;
		if (dropdown_window != NULL) {
			RECT combo_window;
			RECT drop_window;
			GetWindowRect(window, &combo_window);
			GetWindowRect(dropdown_window, &drop_window);
			lparam = MAKELPARAM(combo_window.left - drop_window.left + lparam, HIWORD(lparam) - drop_window.top + combo_window.top);
			drop_result = SendMessage(dropdown_window, OD_ITEMFROMPOINT, 0, lparam);
		}
		return(drop_result);
	}

	case OD_SUBCLASSED: {
		if (!data->itemHeightSet || SendMessage(window, CB_GETITEMHEIGHT, 0, 0) != Line_Height(data->Font) + 6) {
			SendMessage(window, CB_SETITEMHEIGHT, (WPARAM)-1, Line_Height(data->Font) + 2);
			SendMessage(window, CB_SETITEMHEIGHT, 0, Line_Height(data->Font) + 6);
			data->itemHeightSet = 1;
		}
		data->ComboBox.curSel = -1;
		for (int i = 0; i < ARRAY_SIZE(data->ComboBox.itemColors); i++) {
			data->ComboBox.itemColors[i] = -1;
		}
		pass_on = false;
		break;
	}

	case WM_PAINT: {
		BitFont *font = data->Font;
		LRESULT dropped = SendMessage(window, CB_GETDROPPEDSTATE, 0, 0);
		RECT wrect;
		GetWindowRect(window, &wrect);
		RECT dropped_rect;
		SendMessage(window, CB_GETDROPPEDCONTROLRECT, 0, (LPARAM)&dropped_rect);

		dropped_rect.top += (display_rect.bottom - display_rect.top + 1);
		dropped_rect.bottom = dropped_rect.bottom + display_rect.top - display_rect.bottom - 1;

		Rect rect(display_rect.left, display_rect.top, display_rect.right - display_rect.left, 24);

		int width = display_rect.right - display_rect.left;
		int height = display_rect.bottom - display_rect.top;
		Rect dst_rect(0, 0, width, height);

		HWND parent = GetParent(window);
		OwnerDraw::WinData *parent_data = NULL;
		if (parent) {
			OwnerDraw::Dialogs.getPointer(parent, &parent_data);
		}

		RECT parent_rect;
		Get_Display_Rect(parent, &parent_rect);

		Rect src_rect = dst_rect;
		if (parent_data != NULL && parent_data->cachedSurface != NULL) {
			src_rect.X += display_rect.left - parent_rect.left;
			src_rect.Y += display_rect.top - parent_rect.top;
		}

		if (data->cachedSurface == NULL) {
			Surface *surface = new BSurface(width, height, 2);
			data->cachedSurface = surface;
			OwnerDraw::CachedSurfaceCount++;

			if (parent_data != NULL && parent_data->cachedSurface != NULL) {
				surface->Blit_From(dst_rect, *parent_data->cachedSurface, src_rect, false, true);
			}

			int total = width * height;
			unsigned short *surfptr = (unsigned short *)surface->Lock();
			if (total > 0) {
				for (int i = 0; i < total; ++i) {
					surfptr[i] = OD_Blend_Color(surfptr[i], 0, data->alpha);
				}
			}
			if (surfptr != NULL) {
				surface->Unlock();
			}
		}

		OwnerDraw::ODDrawDimmedBackground(rect, window, data->alpha);
		ODFillRectTrans(&rect, AlternateSurface, 0, data->alpha);

		LONG style = GetWindowLong(window, GWL_STYLE);
		int color;
		if (data->disabled) {
			color = ODColorToHiColor(OwnerDraw::AltBorderColor);
			if (style & WS_DISABLED) {
				color = ODColorToHiColor(OwnerDraw::AltDisabledBorderColor);
			}
		} else {
			color = ODColorToHiColor(OwnerDraw::DefaultBorderColor);
			if (style & WS_DISABLED) {
				color = ODColorToHiColor(OwnerDraw::DisabledBorderColor);
			}
		}
		OwnerDraw::OD_Draw_Rect(*AlternateSurface, rect, 2, color);

		Rect text_area = rect;
		text_area.Width = rect.Width - 20;

		Rect arrow_rect = rect;
		arrow_rect.X = display_rect.right - 19;
		arrow_rect.Y += 1;
		ODDrawArrowBitmap(AlternateSurface, arrow_rect, dropped, dropped, data->disabled == true);

		if (style & WS_DISABLED) {
			ODFillRectTrans(&rect, AlternateSurface, 0, data->alpha);
		}

		if ((style & 3) == 3) {
			int sel = CallWindowProc(proc, window, CB_GETCURSEL, 0, 0);
			HWND owner = window;
			WNDPROC item_proc = Find_Original_Proc(owner);
			_buffer[0] = 0;
			int item = CallWindowProc(item_proc, owner, LB_GETITEMDATA, sel, 0);
			if (item == LB_ERR || item == 0) {
				item = CallWindowProc(item_proc, owner, CB_GETITEMDATA, sel, 0);
			}
			if (item != CB_ERR && item != 0) {
				Copy_Wide_Text(_buffer, ((OwnerDraw::WinNode *)item)->text, ARRAY_SIZE(_buffer));
			}

			int text_color = OwnerDraw::PrimaryTextColor;
			if (data->disabled) {
				if (style & WS_DISABLED) {
					text_color = OwnerDraw::AltDisabledTextColor;
				} else {
					text_color = OwnerDraw::AltComboTextColor;
				}
			} else if (style & WS_DISABLED) {
				text_color = OwnerDraw::DisabledTextColor;
			}

			if (data->UseItemColorOverrides && sel >= 0 && sel < ARRAY_SIZE(data->ComboBox.itemColors) && data->ComboBox.itemColors[sel] >= 0) {
				Rect fill = text_area;
				Inset_Rect(&fill, 2);
				text_color = data->ComboBox.itemColors[sel];
				AlternateSurface->Fill_Rect(fill, ODColorToHiColor(text_color));
			}

			int max_width = client_rect.right - 20;
			int len = wcslen(_buffer);
			int text_width = font->String_Pixel_Width(_buffer, 0);
			while (len != 0 && text_width > max_width) {
				_buffer[--len] = 0;
				wcscat(_buffer, L"...");
				text_width = font->String_Pixel_Width(_buffer, 0);
			}

			RECT text_rect = display_rect;
			text_rect.left += 2;
			OwnerDraw::DrawWideText(AlternateSurface, _buffer, (LTRBStruct *)&text_rect, font, text_color, DT_VCENTER, 0xc, 0, 0, 0);
			ValidateRect(window, NULL);
			result = 0;
			pass_on = false;
			break;
		}

		ValidateRect(window, NULL);
		pass_on = false;
		break;
	}
	}

	if (pass_on) {
		WNDPROC original = Find_Original_Proc(window);
		result = CallWindowProc(original, window, message, wparam, lparam);
	}
	return(result);
}

// FUNCTION: GAMEMD 0x00618D40
LRESULT CALLBACK OwnerDraw::ListBoxCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	BOOL wide_messages = TRUE;
	WinData * data;
	WNDPROC previous = NULL;
	OriginalWndProcs.getValue(window, previous);
	HWND parent = GetParent(window);
	int needs_scrollbar = -1;
	int max_position = 0;
	bool call_default = true;
	LRESULT result = 0;

	data = Find_Data(window);
	if (data == NULL) return 0;

	int scrollbar_width = 2 * ControlInsetPx + 18;

	RECT client_rect;
	RECT display_rect;
	GetClientRect(window, &client_rect);
	Get_Display_Rect(window, &display_rect);
	Rect content_rect;
	client_rect.bottom -= 2 * ControlInsetPx;
	client_rect.right -= 2 * ControlInsetPx;
	display_rect.left += ControlInsetPx;
	display_rect.right -= ControlInsetPx;
	display_rect.top += ControlInsetPx;
	display_rect.bottom -= ControlInsetPx;
	content_rect.X = display_rect.left;
	content_rect.Y = display_rect.top;
	content_rect.Width = client_rect.right - client_rect.left;
	content_rect.Height = client_rect.bottom - client_rect.top;

	if (message != LB_GETCOUNT && message != LB_GETITEMHEIGHT && message != WM_VSCROLL) {
		int count = SendMessage(window, LB_GETCOUNT, 0, 0);
		int item_height = SendMessage(window, LB_GETITEMHEIGHT, 0, 0);
		if (item_height <= 1) {
			item_height = 1;
		}
		needs_scrollbar = (count * item_height > client_rect.bottom - client_rect.top);
		max_position = count - (client_rect.bottom - client_rect.top) / item_height;
		if ((unsigned int)data->attachedWindow > 1) {
			SCROLLINFO info;
			info.fMask = SIF_RANGE | SIF_POS;
			info.nMin = 0;
			info.nMax = max_position;
			info.nPos = data->ListBox.topIndex;
			info.cbSize = sizeof(SCROLLINFO);
			SendMessage(data->attachedWindow, SBM_SETSCROLLINFO, 0, (LPARAM)&info);
		}
	}

	int index;
	int height;
	ColumnData * column;
	wchar_t converted[0x1400];
	switch (message) {
		case OD_FINDSTRING:
		case OD_FINDSTRINGEXACT:
		case OD_SELECTSTRING:
			Char_To_Wide(converted, (char const *)lparam, ARRAY_SIZE(converted));
			lparam = (LPARAM)converted;
		case OD_FINDSTRINGW:
		case OD_FINDSTRINGEXACTW:
		case OD_SELECTSTRINGW: {
			call_default = false;
			int count = SendMessage(window, LB_GETCOUNT, 0, 0);
			BOOL found = FALSE;
			if (count == LB_ERR) break;
			for (index = (int)wparam; index < count; ++index) {
				if (found) break;
				result = CallWindowProc(previous, window, LB_GETITEMDATA, index, 0);
				if (result != LB_ERR) {
					WinNode * node = (WinNode *)result;
					if (message == OD_FINDSTRINGEXACT || message == OD_FINDSTRINGEXACTW) {
						found = (wcsicmp((wchar_t *)lparam, node->text) == 0);
					} else {
						found = (wcsnicmp((wchar_t *)lparam, node->text, wcslen((wchar_t *)lparam)) == 0);
					}
					result = index;
				}
			}
			if (!found) {
				result = LB_ERR;
			} else if (message == OD_SELECTSTRING) {
				result = SendMessage(window, LB_SETCURSEL, result, 0);
			}
			break;
		}

		case LB_SELITEMRANGE: {
			int first = LOWORD(lparam);
			int last = HIWORD(lparam);
			int count = SendMessageA(window, LB_GETCOUNT, 0, 0);
			if (first < 0 || last < 0 || last < first) {
				return(LB_ERR);
			}
			if (last >= count) {
				last = count - 1;
			}
			ArrayList<int> * selections = data->ListBox.selStates;
			if (!selections) {
				selections = new ArrayList<int>;
				data->ListBox.selStates = selections;
			}
			if (last >= selections->length()) {
				int clear = 0;
				int new_size = last + 1;
				selections->setSize(new_size, clear);
			}
			for (int row = first; row <= last; row++) {
				int selected = (int)wparam;
				selections->replace(selected, row);
			}
			parent = GetParent(window);
			SendMessage(parent, WM_COMMAND, MAKEWPARAM(GetWindowLong(window, GWL_ID), LBN_SELCHANGE), (LPARAM)window);
			return(0);
		}

		case OD_GETCELLTIP: {
			int count = SendMessage(window, LB_GETCOUNT, 0, 0);
			int item_height = SendMessage(window, LB_GETITEMHEIGHT, 0, 0);
			ArrayList<ColumnData> * columns = data->ListBox.columns;
			if (columns == NULL) return 0;
			int x = LOWORD(wparam);
			column = NULL;
			int best_x = 0;
			int best = -1;
			int row = HIWORD(wparam) / item_height + data->ListBox.topIndex;
			for (int col = 0; col < columns->length(); ++col) {
				columns->getPointer(&column, col);
				if (column->xPos <= x && column->xPos > best_x) {
					best = col;
					best_x = column->xPos;
				}
			}
			if (best == -1) return 0;
			if (row < 0 || row >= count) return 0;
			columns->getPointer(&column, best);
			if (column == NULL) return 0;
			CellData * cell = NULL;
			if (column->cells.getPointer(&cell, row) && cell != NULL && lparam != 0) {
				wcscpy((wchar_t *)lparam, cell->hint.get());
				if (!wcslen(cell->hint.get())) return 1;
			}
			return 0;
		}

		case OD_INSERTSTRING:
		case OD_ADDSTRING:
			wide_messages = FALSE;
		case OD_INSERTSTRINGW:
		case OD_ADDSTRINGW: {
			call_default = false;
			if (message == OD_ADDSTRING || message == OD_ADDSTRINGW) {
				if (!wide_messages) {
					result = CallWindowProc(previous, window, LB_ADDSTRING, 0, lparam);
				} else {
					result = CallWindowProc(previous, window, LB_ADDSTRING, 0, (LPARAM)Wide_To_Narrow((wchar_t *)lparam));
				}
			} else {
				if (!wide_messages) {
					result = CallWindowProc(previous, window, LB_INSERTSTRING, wparam, lparam);
				} else {
					result = CallWindowProc(previous, window, LB_INSERTSTRING, wparam, (LPARAM)Wide_To_Narrow((wchar_t *)lparam));
				}
			}
			if (result == LB_ERR || result == LB_ERRSPACE) break;
			{
				LRESULT position = result;
				int length;
				if (wide_messages) {
					length = wcslen((wchar_t *)lparam);
				} else {
					length = strlen((char *)lparam);
				}
				WinNode * node = data->Add_Node(length);
				if (node != NULL) {
					node->id = 0;
					node->data = wide_messages;
					if (wide_messages) {
						wcscpy(node->text, (wchar_t *)lparam);
					} else {
						Char_To_Wide(node->text, (char *)lparam, -1);
					}
					result = CallWindowProc(previous, window, LB_SETITEMDATA, position, (LPARAM)node);
				} else {
					result = LB_ERRSPACE;
				}
				if (result == LB_ERR || result == LB_ERRSPACE) {
					CallWindowProc(previous, window, LB_DELETESTRING, position, 0);
					if (node != NULL) {
						data->Remove_Node(node);
					}
				} else {
					result = position;
					if (message != OD_ADDSTRING && position != -1) {
						ArrayList<int> * row_colors = data->ListBox.rowColors;
						if (row_colors != NULL && row_colors->length() > position) {
							int color = -1;
							row_colors->add(color, position);
						}
						ArrayList<int> * sel_states = data->ListBox.selStates;
						if (sel_states != NULL && sel_states->length() > position) {
							int selected = 0;
							sel_states->add(selected, position);
						}
					}
					if (message == OD_ADDSTRING || position < 0) {
						position = SendMessage(window, LB_GETCOUNT, 0, 0);
					}
					ArrayList<ColumnData> * columns = data->ListBox.columns;
					CellData cell;
					if (columns != NULL) {
						ColumnData * column = NULL;
						int col = 0;
						for (; col < columns->length(); ++col) {
							columns->getPointer(&column, col);
							if (col == 0) {
								cell.type = CellData::PRIMARY;
							} else {
								cell.type = CellData::INVALID;
							}
							column->cells.add(cell, position);
						}
					}
				}
			}
			break;
		}

		case OD_ADDCOLUMN: {
			ArrayList<ColumnData> * columns = data->ListBox.columns;
			if (columns == NULL) {
				columns = new ArrayList<ColumnData>;
				data->ListBox.columns = columns;
			}
			column = NULL;
			int col = 0;
			while (col < columns->length()) {
				columns->getPointer(&column, col);
				if (column->xPos == lparam) {
					return(lparam);
				}
				col++;
			}
			ColumnData new_column;
			new_column.xPos = lparam;
			new_column.width = wparam;
			columns->addTail(new_column);
			return(lparam);
		}

		case WM_DELETEITEM:
			data->Remove_Node((WinNode *)((DELETEITEMSTRUCT *)lparam)->itemData);
			result = 1;
			break;

		case OD_REMOVECOLUMN: {
			ArrayList<ColumnData> * columns = data->ListBox.columns;
			if (columns == NULL) {
				return -1;
			}
			column = NULL;
			for (int col = 0; col < columns->length(); col++) {
				columns->getPointer(&column, col);
				if (column->xPos == lparam) {
					columns->remove(col);
					return(lparam);
				}
			}
			return(-1);
		}

		case OD_SETCELL: {
			ArrayList<ColumnData> * columns = data->ListBox.columns;
			if (columns == NULL) {
				return(-1);
			}
			int column_id = LOWORD(wparam);
			int row = HIWORD(wparam);
			column = NULL;
			int found = -1;
			for (int col = 0; col < columns->length(); col++) {
				columns->getPointer(&column, col);
				if (column->xPos == column_id) {
					found = col;
					break;
				}
			}
			if (found == -1) {
				return(-1);
			}
			if (row < 0 || row >= SendMessage(window, LB_GETCOUNT, 0, 0)) {
				return(-1);
			}
			CellData filler;
			if (found == 0) {
				filler.type = CellData::PRIMARY;
			}
			if (row >= column->cells.length()) {
				column->cells.setSize(row + 1, filler);
			}
			column->cells.replace(*(CellData *)lparam, row);
			return(column_id);
		}

		case OD_SUBCLASSED:
			data->ListBox.curSel = -1;
			height = data->Font->LineHeight;
			ListBox_SetItemHeight(window, -1, height + 2);
			break;

		case LB_GETITEMDATA:
		case LB_SETITEMDATA:

		case CB_GETITEMDATA:
		case CB_SETITEMDATA: {
			call_default = 0;
			result = CallWindowProc(previous, window, LB_GETITEMDATA, wparam, 0);
			if (result != LB_ERR) {
				if (result == 0) {
					result = LB_ERR;
				} else {
					WinNode * item = (WinNode *)result;
					if (message == LB_GETITEMDATA || message == CB_GETITEMDATA) {
						result = item->id;
					} else {
						item->id = lparam;
					}
				}
			}
			break;
		}

		case LB_SETTOPINDEX: {
			int index = (int)wparam;
			int count = SendMessage(window, LB_GETCOUNT, 0, 0);
			int item_height = SendMessage(window, LB_GETITEMHEIGHT, 0, 0);
			if (!count || !item_height) {
				break;
			}
			int visible = (client_rect.bottom - client_rect.top) / item_height;
			if (index < 0) {
				index = 0;
			}
			if (count - visible > 0) {
				if (index > count - visible) {
					index = count - visible;
				}
			} else {
				index = 0;
			}
			if (index != data->ListBox.topIndex) {
				data->ListBox.topIndex = index;
				InvalidateRect(window, NULL, FALSE);
			}
			return(0);
		}

		case LB_SETSEL: {
			index = (int)lparam;
			if (index < -1) {
				return(-1);
			}
			ArrayList<int> * sel_states = data->ListBox.selStates;
			if (sel_states == NULL) {
				sel_states = new ArrayList<int>;
				data->ListBox.selStates = sel_states;
			}
			if (index >= SendMessage(window, LB_GETCOUNT, 0, 0) - 1) {
				index = SendMessage(window, LB_GETCOUNT, 0, 0) - 1;
			}
			int last = MAX(index, SendMessage(window, LB_GETCOUNT, 0, 0) - 1);
			if (last >= sel_states->length()) {
				int unselected = 0;
				sel_states->setSize(last + 1, unselected);
			}
			if (index == -1) {
				for (int i = 0; i < sel_states->length(); i++) {
					int selected = (int)wparam;
					sel_states->replace(selected, i);
				}
			} else {
				int selected = (int)wparam;
				sel_states->replace(selected, index);
			}
			HWND owner = GetParent(window);
			SendMessage(owner, WM_COMMAND, MAKEWPARAM(GetWindowLong(window, GWL_ID), LBN_SELCHANGE), (LPARAM)window);
			InvalidateRect(window, NULL, FALSE);
			return(0);
		}

		case LB_GETTOPINDEX:
			return(data->ListBox.topIndex);

		case LB_GETSELCOUNT: {
			ArrayList<int> * sel_states = data->ListBox.selStates;
			if (sel_states == NULL) {
				return(0);
			}
			int count = sel_states->length();
			int selected = 0;
			int total = 0;
			for (int i = 0; i < count; i++) {
				sel_states->get(selected, i);
				if (selected) {
					total++;
				}
			}
			return(total);
		}

		case LB_GETSELITEMS: {
			ArrayList<int> * sel_states = data->ListBox.selStates;
			int selected = 0;
			int total = 0;
			if (sel_states == NULL) {
				return(0);
			}
			int * out = (int *)lparam;
			int max = (int)wparam;
			for (int i = 0; i < sel_states->length(); i++) {
				sel_states->get(selected, i);
				if (selected) {
					out[total++] = i;
				}
				if (total >= max) {
					break;
				}
			}
			return(total);
		}

		case LB_GETSEL: {
			int selected = 0;
			ArrayList<int> * sel_states = data->ListBox.selStates;
			if (sel_states == NULL) {
				return(0);
			}
			if ((int)wparam >= sel_states->length()) {
				return(0);
			}
			sel_states->get(selected, (int)wparam);
			return(selected);
		}

		case LB_SETCURSEL: {
			int index = (int)wparam;
			if ((int)wparam >= -1 && index < SendMessage(window, LB_GETCOUNT, 0, 0)) {
				if (data->ListBox.curSel != -1) {
					SendMessage(window, LB_SETSEL, 0, data->ListBox.curSel);
				}
				data->ListBox.curSel = index;
				if (index != -1) {
					SendMessage(window, LB_SETSEL, TRUE, index);
				}
			}
			HWND owner = GetParent(window);
			SendMessage(owner, WM_COMMAND, MAKEWPARAM(GetWindowLong(window, GWL_ID), LBN_SELCHANGE), (LPARAM)window);
			InvalidateRect(window, NULL, FALSE);
			return(0);
		}

		case LB_GETCURSEL:
			return(data->ListBox.curSel);

		case LB_GETITEMRECT: {
			int index = (int)wparam;
			if (index < data->ListBox.topIndex) {
				return(-1);
			}
			if (index >= SendMessage(window, LB_GETCOUNT, 0, 0)) {
				return(-1);
			}
			int item_height = SendMessage(window, LB_GETITEMHEIGHT, 0, 0);
			if (index - data->ListBox.topIndex > (client_rect.bottom - client_rect.top) / item_height) {
				return(-1);
			}
			RECT * out = (RECT *)lparam;
			int relative = index - data->ListBox.topIndex;
			out->top = relative * item_height;
			out->bottom = out->top + item_height;
			out->left = client_rect.left;
			out->right = client_rect.right - client_rect.left;
			return(0);
		}

		case WM_LBUTTONDBLCLK:
			PostMessage(parent, WM_COMMAND, MAKEWPARAM(GetWindowLong(window, GWL_ID), LBN_DBLCLK), (LPARAM)window);
			return(0);

		case WM_LBUTTONDOWN: {
			int top = SendMessage(window, LB_GETTOPINDEX, 0, 0);
			int item_height = SendMessage(window, LB_GETITEMHEIGHT, 0, 0);
			int index = top + (int)HIWORD(lparam) / item_height;
			if (index >= SendMessage(window, LB_GETCOUNT, 0, 0)) {
				return(0);
			}
			LONG style = GetWindowLong(window, GWL_STYLE);
			SetFocus(window);
			LRESULT paint_disabled = SendMessage(window, OD_DISABLEPAINT, 0, TRUE);
			if (style & LBS_MULTIPLESEL) {
				int select = (SendMessage(window, LB_GETSEL, index, 0) == 0);
				VocClass::PlayGlobal(Rule->GenericClick, 1.0f, AUDIO_PAN_CENTER, NULL);
				SendMessage(window, LB_SETSEL, select, index);
			} else if (!(style & LBS_NOSEL)) {
				VocClass::PlayGlobal(Rule->GenericClick, 1.0f, AUDIO_PAN_CENTER, NULL);
				SendMessage(window, LB_SETCURSEL, index, 0);
			}
			SendMessage(window, OD_DISABLEPAINT, 0, paint_disabled);
			InvalidateRect(window, NULL, FALSE);
			HWND owner = GetParent(window);
			SendMessage(owner, WM_COMMAND, MAKEWPARAM(GetWindowLong(window, GWL_ID), LBN_SELCHANGE), (LPARAM)window);
			return(0);
		}

		case WM_RBUTTONDOWN:
			if (GetWindowLong(window, GWL_STYLE) & LBS_MULTIPLESEL) {
				SendMessage(window, LB_SETSEL, 0, -1);
				SendMessage(window, LB_SETCURSEL, (WPARAM)-1, 0);
				HWND owner = GetParent(window);
				SendMessage(owner, WM_COMMAND, MAKEWPARAM(GetWindowLong(window, GWL_ID), LBN_SELCHANGE), (LPARAM)window);
				InvalidateRect(window, NULL, FALSE);
				return(0);
			}
			break;

		case OD_SETCOLOR: {
			ArrayList<int> * row_colors = data->ListBox.rowColors;
			if (row_colors == NULL) {
				row_colors = new ArrayList<int>;
				data->ListBox.rowColors = row_colors;
			}
			int index = (int)wparam;
			if (index >= row_colors->length()) {
				int blank = -1;
				row_colors->setSize(index + 1, blank);
			}
			int color = (int)lparam;
			row_colors->replace(color, index);
			InvalidateRect(window, NULL, FALSE);
			break;
		}

		case OD_GETTEXT:
		case OD_GETITEMTEXT:
			wide_messages = FALSE;
		case OD_GETTEXTW:
		case OD_GETITEMTEXTW:
		case OD_ISITEMTEXTW:
		case LB_GETTEXTLEN: {
			call_default = false;
			if (lparam && message != LB_GETTEXTLEN && message != OD_ISITEMTEXTW) {
				if (wide_messages) {
					*(wchar_t *)lparam = 0;
				} else {
					*(char *)lparam = 0;
				}
			}
			result = CallWindowProcA(previous, window, LB_GETITEMDATA, wparam, 0);
			if (result != LB_ERR && result != 0) {
				WinNode * node = (WinNode *)result;
				if (message == OD_ISITEMTEXTW) {
					result = node->data;
				} else {
					result = wcslen(node->text);
					if (message != LB_GETTEXTLEN) {
						if (wide_messages) {
							wcscpy((wchar_t *)lparam, node->text);
						} else {
							WideToCharString((char *)lparam, node->text, -1);
						}
					}
				}
			}
			if (result < 0) {
				result = 0;
			}
			break;
		}

		case OD_ITEMFROMPOINT: {
			int x = LOWORD(lparam);
			int y = HIWORD(lparam);
			index = -1;
			if (x >= 0 && y >= 0 && x < client_rect.right && y < client_rect.bottom) {
				int item_height = SendMessage(window, LB_GETITEMHEIGHT, 0, 0);
				int count = SendMessage(window, LB_GETCOUNT, 0, 0);
				index = y / item_height + data->ListBox.topIndex;
				if (index < 0 || index > count - 1) return -1;
			}
			return index;
		}

		case OD_GETATTACHED:
			return (LRESULT)data->attachedWindow;

		case WM_SIZE: {
			if ((int)data->attachedWindow > 1) {
				parent = GetParent(window);
				RECT parent_display;
				Get_Display_Rect(parent, &parent_display);
				Rect win_display;
				Get_Display_Rect(window, (LPRECT)&win_display);
				MoveWindow(data->attachedWindow, win_display.Width - parent_display.left, win_display.Y - parent_display.top, scrollbar_width, win_display.Height - win_display.Y, TRUE);
			}
			Surface * surface = data->cachedSurface;
			if (surface != NULL) {
				if ((unsigned short)lparam != surface->Get_Width() || HIWORD(lparam) != surface->Get_Height()) {
					On_WM_NCDESTROY(window);
				}
			}
			break;
		}

		case WM_SETFONT: {
			HDC dc = GetDC(window);
			TEXTMETRIC tm;
			GetTextMetrics(dc, &tm);
			ReleaseDC(window, dc);
			SendMessage(window, LB_SETITEMHEIGHT, (WPARAM)-1, (unsigned short)(LOWORD(tm.tmHeight) + 2));
			data->font = (HFONT)wparam;
			return(0);
		}

		case WM_ERASEBKGND:
			return(0);

		case WM_PAINT: {
			call_default = false;
			BitFont * font = data->Font;
			ODDrawDimmedBackground(content_rect, window, data->alpha);
			OD_Draw_Rect(*AlternateSurface, content_rect, 2, -1);
			int fill_color = ODColorToHiColor(ListSelectionFillColor);
			RECT update_rect;
			if (GetUpdateRect(window, &update_rect, FALSE)) {
				int count = SendMessage(window, LB_GETCOUNT, 0, 0);
				LONG style = GetWindowLong(window, GWL_STYLE);
				int index = SendMessage(window, LB_GETTOPINDEX, 0, 0);
				while (index < count) {
					RECT item_rect;
					if (SendMessage(window, LB_GETITEMRECT, index, (LPARAM)&item_rect) != -1) {
						if (client_rect.top + item_rect.bottom > client_rect.bottom) {
							break;
						}
						wchar_t string[512];
						Get_Item_Text(window, index, string, ARRAY_SIZE(string));
						ArrayList<ColumnData> * columns = data->ListBox.columns;
						if (columns != NULL) {
							if (SendMessage(window, LB_GETSEL, index, 0) > 0) {
								Rect fill;
								fill.X = item_rect.left + display_rect.left;
								fill.Y = item_rect.top + display_rect.top;
								fill.Width = item_rect.right - item_rect.left;
								fill.Height = item_rect.bottom - item_rect.top;
								AlternateSurface->Fill_Rect(fill, fill_color);
							}
							ColumnData * column = NULL;
							HDC dc = GetDC(window);
							for (int col = 0; col < columns->length(); ++col) {
								columns->getPointer(&column, col);
								CellData * cell;
								if (!column->cells.getPointer(&cell, index) || cell == NULL || cell->type == CellData::INVALID) {
									continue;
								}
								if (cell->type == CellData::TEXT || cell->type == CellData::PRIMARY) {
									Rect area((display_rect.left + item_rect.left) + column->xPos, item_rect.top + display_rect.top, item_rect.right - item_rect.left, item_rect.bottom - item_rect.top);
									if (cell->type == CellData::TEXT) {
										wcscpy(string, cell->string.get());
									} else if (cell->type == CellData::PRIMARY) {
										Get_Item_Text(window, index, string, ARRAY_SIZE(string));
									}
									int color = cell->color;
									if (color == -1) {
										color = PrimaryTextColor;
									}
									if (style & WS_DISABLED) {
										color = DisabledTextColor;
									}
									if (column->width) {
										area.Width = column->width;
									}
									int limit = area.Width;
									if (limit == 0) {
										limit = 0xffff;
									}
									int room = display_rect.right - limit - item_rect.left - display_rect.left - column->xPos;
									if (room < 0) limit += room;
									SendMessageA(window, OD_RESTOREDC, 0, (LPARAM)dc);
									Point2D dim;
									int length = wcslen(string);
									font->GetTextDimension(string, &dim.X, &dim.Y, 0);
									while (length && dim.X > limit) {
										length--;
										string[length] = 0;
										wcscat(string, L"...");
										font->GetTextDimension(string, &dim.X, &dim.Y, 0);
									}
									PrintTextFixedLength(color, font, area, string, wcslen(string), TEXT_ALIGN_START, TEXT_ALIGN_START, NULL, 0);
								} else if (cell->type == CellData::SURFACE) {
									if (cell->surf) {
										height = cell->surf->Get_Height();
										int width = cell->surf->Get_Width();
										Rect image(column->xPos + item_rect.left + display_rect.left, (item_rect.bottom - item_rect.top - height) / 2 + item_rect.top + display_rect.top, width, height);
										SurfaceCache.DrawTrans(image, *AlternateSurface, *cell->surf, DSurface::Build_Hicolor_Pixel(0xff, 0, 0xff));
									}
								} else if (cell->type == CellData::PING) {
									Rect bar;
									bar.X = column->xPos + item_rect.left + display_rect.left;
									bar.Y = item_rect.top + display_rect.top;
									bar.Width = 32;
									bar.Height = 12;
									int ping = cell->pingtime;
									int color;
									if (ping < 0) {
										color = DSurface::Build_Hicolor_Pixel(0, 0, 0xc0);
										ping = 1000;
									} else if (ping < 300) {
										color = DSurface::Build_Hicolor_Pixel(0, 0xc0, 0);
									} else if (ping < 500) {
										color = DSurface::Build_Hicolor_Pixel(0xc0, 0xc0, 0);
									} else {
										color = DSurface::Build_Hicolor_Pixel(0xc0, 0, 0);
									}
									ODDrawGradientRect(bar, *AlternateSurface, color, (ping << 16) / 1000);
								}
							}
							ReleaseDC(window, dc);
						} else {
							ArrayList<int> * row_colors = data->ListBox.rowColors;
							int text_color;
							int value;
							if (row_colors == NULL || !row_colors->get(value, index) || value == -1) {
								text_color = PrimaryTextColor;
							} else {
								text_color = value;
							}
							if ((style & WS_DISABLED) != 0) text_color = DisabledTextColor;
							if (SendMessage(window, LB_GETSEL, index, 0) > 0) {
								Rect fill;
								fill.X = item_rect.left + display_rect.left;
								fill.Y = item_rect.top + display_rect.top;
								fill.Width = item_rect.right - item_rect.left;
								fill.Height = item_rect.bottom - item_rect.top;
								AlternateSurface->Fill_Rect(fill, fill_color);
							}
							Rect text_rect;
							text_rect.X = item_rect.left + display_rect.left + 2;
							text_rect.Y = display_rect.top + item_rect.top;
							text_rect.Width = item_rect.right - item_rect.left;
							text_rect.Height = item_rect.bottom - item_rect.top;
							PrintTextFixedLength(text_color, font, text_rect, string, wcslen(string), TEXT_ALIGN_START, TEXT_ALIGN_START, NULL, 0);
						}
					}
					++index;
				}
				ValidateRect(window, &update_rect);
				if (data->attachedWindow != NULL) InvalidateRect(data->attachedWindow, NULL, FALSE);
			}
			break;
		}

		case WM_VSCROLL: {
			call_default = false;
			LRESULT position = SendMessage(data->attachedWindow, SBM_GETPOS, 0, 0);
			if (position != SendMessage(window, LB_GETTOPINDEX, 0, 0)) {
				SendMessage(window, LB_SETTOPINDEX, position, 0);
			}
			break;
		}

		case LB_DELETESTRING: {
			ArrayList<int> * list = data->ListBox.rowColors;
			if (list != NULL && list->length() > (int)wparam) {
				list->remove((int)wparam);
			}
			list = data->ListBox.selStates;
			if (list != NULL && list->length() > (int)wparam) {
				list->remove((int)wparam);
			}
			ArrayList<ColumnData> * columns = data->ListBox.columns;
			if (columns != NULL) {
				ColumnData * column = NULL;
				for (int col = 0; col < columns->length(); col++) {
					columns->getPointer(&column, col);
					column->cells.remove((int)wparam);
				}
			}
			break;
		}

		case WM_NCDESTROY:
		case LB_RESETCONTENT: {
			ArrayList<int> * list = data->ListBox.rowColors;
			delete list;
			list = data->ListBox.selStates;
			delete list;
			data->ListBox.rowColors = 0;
			data->ListBox.selStates = 0;
			data->ListBox.topIndex = 0;
			data->ListBox.curSel = -1;

			ArrayList<ColumnData> * columns = data->ListBox.columns;
			if (columns != NULL) {
				ColumnData * column = NULL;
				for (int col = 0; col < columns->length(); col++) {
					columns->getPointer(&column, col);
					column->cells.clear();
				}
			}

			if (message == WM_NCDESTROY) {
				delete columns;
				data->ListBox.columns = NULL;
			} else {
				HWND owner = GetParent(window);
				SendMessage(owner, WM_COMMAND, MAKEWPARAM(GetWindowLong(window, GWL_ID), LBN_SELCHANGE), (LPARAM)window);
			}
			break;
		}
	}

	if (needs_scrollbar == 1) {
		if (data->attachedWindow == NULL) {
			data->attachedWindow = (HWND)1;
			GetWindowLong(window, GWL_ID);
			parent = GetParent(window);
			RECT parent_display;
			RECT win_display;
			Get_Display_Rect(parent, &parent_display);
			Get_Display_Rect(window, &win_display);
			int x = win_display.left - parent_display.left;
			int y = win_display.top - parent_display.top;
			data->attachedWindow = CreateWindowEx(0, "Scrollbar", NULL, 0x50010001,
				x - scrollbar_width + client_rect.right + 1,
				y + client_rect.top,
				scrollbar_width, win_display.bottom - win_display.top,
				parent, NULL, ProgramInstance, NULL);
			data->scrollBarWidth = scrollbar_width;
			InitializeCtrl(data->attachedWindow, 0);

			WinData * sb_data = NULL;
			Dialogs.getPointer(data->attachedWindow, &sb_data);
			sb_data->ownerWindow = window;
			sb_data->disabled = false;

			SCROLLINFO info;
			info.nMax = max_position;
			info.fMask = SIF_RANGE | SIF_POS;
			info.nMin = 0;
			info.nPos = data->ListBox.topIndex;
			info.cbSize = sizeof(SCROLLINFO);
			SendMessage(data->attachedWindow, SBM_SETSCROLLINFO, 0, (LPARAM)&info);

			SetWindowPos(window, NULL, 0, 0, win_display.right - win_display.left - scrollbar_width, win_display.bottom - win_display.top, SWP_NOMOVE);
			ShowWindow(data->attachedWindow, SW_SHOW);
			BringWindowToTop(data->attachedWindow);
			InvalidateRect(data->attachedWindow, NULL, FALSE);
			UpdateWindow(data->attachedWindow);

			Rect validate_rect;
			validate_rect.X = x;
			validate_rect.Y = y;
			validate_rect.Width = x + client_rect.right + 1;
			validate_rect.Height = client_rect.bottom + y + 1;
			ValidateRect(parent, (const RECT *)&validate_rect);
		}
	} else if (needs_scrollbar == 0 && data->attachedWindow != NULL && !data->paintDisabled) {
		DestroyWindow(data->attachedWindow);
		ODRemoveFromDict(data->attachedWindow, 0);
		data->attachedWindow = NULL;
		data->scrollBarWidth = 0;
		SetWindowPos(window, NULL, 0, 0, client_rect.right - client_rect.left + ControlInsetPx + scrollbar_width + 1, client_rect.bottom - client_rect.top + 2 * ControlInsetPx, SWP_NOMOVE);
		parent = GetParent(window);
		RECT parent_display;
		Get_Display_Rect(parent, &parent_display);
		RECT validate_rect;
		int x = display_rect.left - parent_display.left;
		int y = display_rect.top - parent_display.top;
		validate_rect.left = x - 1;
		validate_rect.top = y - 1;
		validate_rect.right = x + client_rect.right + scrollbar_width;
		validate_rect.bottom = y + client_rect.bottom + 1;
		ValidateRect(parent, &validate_rect);
	}

	if (call_default) {
		result = CallWindowProc(previous, window, message, wparam, lparam);
	}

	if (message == WM_NCDESTROY) {
		ArrayList<int> * row_colors = data->ListBox.rowColors;
		delete row_colors;
		ArrayList<int> * sel_states = data->ListBox.selStates;
		delete sel_states;
	}

	return(result);
}

// FUNCTION: GAMEMD 0x0061C690
// OwnerDraw::ScrollBarCtrlProc
LRESULT CALLBACK OwnerDraw::ScrollBarCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	RECT client_rect;
	RECT display_rect;
	GetClientRect(window, &client_rect);
	Get_Display_Rect(window, &display_rect);

	client_rect.bottom -= 2 * OwnerDraw::ControlInsetPx;
	client_rect.right -= 2 * OwnerDraw::ControlInsetPx;

	display_rect.left += OwnerDraw::ControlInsetPx;
	display_rect.right -= OwnerDraw::ControlInsetPx;
	display_rect.top += OwnerDraw::ControlInsetPx;
	display_rect.bottom -= OwnerDraw::ControlInsetPx;

	OwnerDraw::WinData *data = Find_Data(window);
	if (data == NULL) {
		return 0;
	}

	bool keep_parent_capture = false;
	if (data->ScrollBar.keepCapture) {
		keep_parent_capture = true;
	}
	int message_result = data->ScrollBar.result;
	int dragging = data->ScrollBar.dragging;
	int range = data->ScrollBar.range;
	int position = data->ScrollBar.position;
	int up_pressed = data->ScrollBar.upPressed;
	int down_pressed = data->ScrollBar.downPressed;

	if (!range) {
		range = 100;
	}

	int grip_top = 0;
	int grip_bottom = 0;
	int scroll_code = 0;

	int width = client_rect.right - client_rect.left;
	int travel = client_rect.bottom - client_rect.top - 44;
	int grip_height = (int)((double)travel - log((double)(range + 1)) * (double)travel * 0.2);
	if (grip_height <= 14) {
		grip_height = 14;
	}

	travel -= grip_height;
	if (travel <= 1) {
		travel = 1;
	}

	if (message < WM_USER || message == OD_REFRESHNOPAINT) {
		if (!dragging) {
			grip_top = position * travel / range + client_rect.top + 22;
			grip_bottom = grip_top + grip_height;
		} else {
			POINT cursor;
			GetCursorPos(&cursor);
			ScreenToClient(window, &cursor);

			grip_top = cursor.y - grip_height / 2;
			if (grip_top < 22) {
				grip_top = 22;
			}

			if (client_rect.bottom - grip_height - 22 < grip_top) {
				grip_top = client_rect.bottom - grip_height - 22;
			}

			grip_bottom = grip_top + grip_height;
			scroll_code = SB_THUMBTRACK;
			position = range * (grip_top - 22) / travel;
		}
	}

	switch (message) {
		case SBM_GETPOS:
			return position;

		case SBM_SETPOS:
			if ((int)wparam <= range && (int)wparam > 0) {
				position = (int)wparam;
			}
			break;

		case SBM_SETRANGE:
			range = (int)lparam;
			if (position > range) {
				position = range;
			}
			break;

		case SBM_SETSCROLLINFO: {
			SCROLLINFO * info = (SCROLLINFO *)lparam;
			range = info->nMax;
			position = info->nPos;
			break;
		}

		case WM_NCHITTEST:
		case WM_GETDLGCODE: {
			WNDPROC proc = NULL;
			OwnerDraw::OriginalWndProcs.getValue(window, proc);
			return CallWindowProc(proc, window, message, wparam, lparam);
		}

		case WM_ERASEBKGND:
			return 0;

		case WM_PAINT: {
			if (data->skipDraw) {
				ValidateRect(window, NULL);
				break;
			}
			if (data->paintDisabled) {
				return 0;
			}

			Rect src_rect(0, 0, client_rect.right, client_rect.bottom);
			Rect full_rect(display_rect.left, display_rect.top, client_rect.right, client_rect.bottom);

			HWND parent = GetParent(window);
			OwnerDraw::WinData * parent_data = NULL;
			if (parent != NULL) {
				OwnerDraw::Dialogs.getPointer(parent, &parent_data);
			}

			RECT parent_display;
			Get_Display_Rect(parent, &parent_display);

			Rect source_rect = src_rect;
			if (parent_data != NULL && parent_data->cachedSurface != NULL) {
				source_rect.X = display_rect.left + source_rect.X - parent_display.left;
				source_rect.Y += display_rect.top - parent_display.top;
			}

			if (data->cachedSurface != NULL) {
				if (data->cachedSurface->Get_Width() != client_rect.right || data->cachedSurface->Get_Height() != client_rect.bottom) {
					delete data->cachedSurface;
					data->cachedSurface = NULL;
				}
			}

			if (data->cachedSurface == NULL) {
				Surface * background = new BSurface(client_rect.right, client_rect.bottom, 2);
				data->cachedSurface = background;
				OwnerDraw::CachedSurfaceCount++;

				if (parent_data != NULL && parent_data->cachedSurface != NULL) {
					background->Blit_From(src_rect, *parent_data->cachedSurface, source_rect);
				}

				int pixel_count = client_rect.right * client_rect.bottom;
				unsigned short * pixels = (unsigned short *)background->Lock();
				for (int i = 0; i < pixel_count; i++) {
					pixels[i] = OD_Blend_Color(pixels[i], 0xFFFF, data->alpha);
				}
				if (pixels != NULL) {
					background->Unlock();
				}
			}

			if (parent_data != NULL && parent_data->cachedSurface != NULL) {
				AlternateSurface->Blit_From(full_rect, *parent_data->cachedSurface, source_rect);
			}

			int color = ODColorToHiColor(OwnerDraw::DefaultBorderColor);
			if (data->disabled) {
				color = ODColorToHiColor(OwnerDraw::AltBorderColor);
			}
			OwnerDraw::OD_Draw_Rect(*AlternateSurface, full_rect, 2, color);

			Rect grip_rect(display_rect.left, grip_top + display_rect.top, client_rect.right, grip_bottom - grip_top);
			full_rect = grip_rect;
			src_rect = grip_rect;
			src_rect.X = 0;
			src_rect.Y = grip_top;

			Surface * grip_center;
			if (data->disabled) {
				grip_center = SurfaceCache.GetSurface("gsbgripm.pcx", NULL);
			} else {
				grip_center = SurfaceCache.GetSurface("sbgripm.pcx", NULL);
			}
			if (grip_center != NULL) {
				grip_rect.Width = grip_center->Get_Width();
			}
			SurfaceCache.Draw(grip_rect, *AlternateSurface, *grip_center, 0, 0);

			Rect grip_src(0, 0, grip_center->Get_Height(), grip_center->Get_Width());

			Surface * grip_top_surf;
			if (data->disabled) {
				grip_top_surf = SurfaceCache.GetSurface("gsbgript.pcx", NULL);
			} else {
				grip_top_surf = SurfaceCache.GetSurface("sbgript.pcx", NULL);
			}
			if (grip_top_surf != NULL) {
				full_rect.Height = grip_top_surf->Get_Height();
			}
			AlternateSurface->Blit_From(full_rect, *grip_top_surf, grip_src);

			Surface * grip_bottom_surf;
			if (data->disabled) {
				grip_bottom_surf = SurfaceCache.GetSurface("gsbgripb.pcx", NULL);
			} else {
				grip_bottom_surf = SurfaceCache.GetSurface("sbgripb.pcx", NULL);
			}
			if (grip_bottom_surf != NULL) {
				full_rect.Y = display_rect.top + grip_bottom - grip_bottom_surf->Get_Height();
			}
			AlternateSurface->Blit_From(full_rect, *grip_bottom_surf, grip_src);

			Rect up_rect(display_rect.left, display_rect.top, client_rect.right, 22);
			full_rect = up_rect;
			src_rect = up_rect;
			src_rect.X = 0;
			src_rect.Y = 0;
			AlternateSurface->Blit_From(full_rect, *data->cachedSurface, src_rect);
			ODDrawEdgeGlows(*AlternateSurface, up_rect, up_pressed == 0, 2, OwnerDraw::ScrollButtonBevelAlpha, OwnerDraw::ScrollButtonBevelAlpha, OwnerDraw::ScrollButtonBevelAlpha, OwnerDraw::ScrollButtonBevelAlpha);
			ODDrawArrowBitmap(AlternateSurface, up_rect, TRUE, up_pressed, data->disabled);

			Rect down_rect(display_rect.left, display_rect.bottom - 22, client_rect.right, 22);
			full_rect = down_rect;
			src_rect = down_rect;
			src_rect.X = 0;
			src_rect.Y = client_rect.bottom - 22;
			AlternateSurface->Blit_From(full_rect, *data->cachedSurface, src_rect);
			ODDrawEdgeGlows(*AlternateSurface, down_rect, down_pressed == 0, 2, OwnerDraw::ScrollButtonBevelAlpha, OwnerDraw::ScrollButtonBevelAlpha, OwnerDraw::ScrollButtonBevelAlpha, OwnerDraw::ScrollButtonBevelAlpha);
			ODDrawArrowBitmap(AlternateSurface, down_rect, FALSE, down_pressed, data->disabled);

			ValidateRect(window, NULL);
			break;
		}

		case WM_TIMER: {
			POINT cursor;
			GetCursorPos(&cursor);
			ScreenToClient(window, &cursor);

			up_pressed = 0;
			down_pressed = 0;

			if (message_result && cursor.x > client_rect.right - width) {
				if (cursor.y < 22) {
					if (!dragging) {
						up_pressed = 1;
					}
					if (position != 0) {
						scroll_code = SB_LINEUP;
						--position;
					}
				} else if (cursor.y > client_rect.bottom - 22) {
					if (!dragging) {
						down_pressed = 1;
					}
					if (position + 1 <= range) {
						scroll_code = SB_LINEDOWN;
						++position;
					}
				}
			}

			SetTimer(window, 0, 25, NULL);
			break;
		}

		case WM_MOUSEMOVE:
			if (dragging) {
				RECT rect = client_rect;
				rect.left = client_rect.right - width;
				InvalidateRect(window, &rect, FALSE);
			}

			if (wparam & MK_LBUTTON) {
				break;
			}

		case WM_LBUTTONUP:
			message_result = 0;
			dragging = 0;
			if (up_pressed || down_pressed) {
				InvalidateRect(window, NULL, FALSE);
			}
			up_pressed = 0;
			down_pressed = 0;
			KillTimer(window, 0);
			ReleaseCapture();
			if (keep_parent_capture) {
				SetCapture(data->ownerWindow);
			}
			scroll_code = SB_ENDSCROLL;
			break;

		case WM_LBUTTONDOWN:
		case WM_LBUTTONDBLCLK: {
			if (message == WM_LBUTTONDOWN) {
				message_result = 1;
				SetCapture(window);
				SetTimer(window, 0, 500, NULL);
			} else {
				message_result = 0;
				dragging = 0;
				KillTimer(window, 0);
				ReleaseCapture();
				if (keep_parent_capture) {
					SetCapture(data->ownerWindow);
				}
			}

			POINT click;
			click.x = LOWORD(lparam);
			click.y = HIWORD(lparam);
			int repeat = 1;
			if (message == WM_LBUTTONDBLCLK) {
				repeat = 2;
			}

			down_pressed = 0;
			up_pressed = 0;

			while (repeat > 0) {
				if (click.x > (client_rect.right - width)) {
					if (click.y < 22 && position) {
						up_pressed = 1;
						scroll_code = SB_LINEUP;
						--position;
					} else {
						bool skip_thumb_logic = false;
						if (click.y > client_rect.bottom - 22) {
							if (position + 1 <= range) {
								down_pressed = 1;
								scroll_code = SB_LINEDOWN;
								++position;
								skip_thumb_logic = true;
							}
						}

						if (!skip_thumb_logic) {
							if (click.y < grip_top || click.y >= grip_bottom) {
								grip_top = click.y - grip_height / 2;
								if (grip_top < 22) {
									grip_top = 22;
								}

								if (client_rect.bottom - grip_height - 22 < grip_top) {
									grip_top = client_rect.bottom - grip_height - 22;
								}

								grip_bottom = grip_top + grip_height;
								scroll_code = SB_THUMBTRACK;
								position = range * (grip_top - 22) / travel;
							} else if (message == WM_LBUTTONDOWN) {
								dragging = 1;
							}
						}
					}
				}
				--repeat;
			}
			break;
		}

		case OD_SETKEEPCAPTURE:
			data->ScrollBar.keepCapture = (lparam != 0);
			break;

		case OD_DRAWDISABLED:
			data->disabled = (lparam == 1);
			break;
	}

	int send_notify = 0;
	if (position != data->ScrollBar.position || range != data->ScrollBar.range) {
		if (data->ownerWindow != NULL) {
			send_notify = 1;
		}
	}

	data->ScrollBar.result = message_result;
	data->ScrollBar.dragging = dragging;
	data->ScrollBar.range = range;
	data->ScrollBar.position = position;
	data->ScrollBar.upPressed = up_pressed;
	data->ScrollBar.downPressed = down_pressed;

	if (send_notify) {
		SendMessage(data->ownerWindow, WM_VSCROLL, MAKEWPARAM(scroll_code, (unsigned short)position), (LPARAM)window);
		InvalidateRect(window, NULL, FALSE);
	}

	return 0;
}

// FUNCTION: GAMEMD 0x0061D6D0
// OwnerDraw::ProgressBarCtrlProc
LRESULT CALLBACK OwnerDraw::ProgressBarCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	RECT rect;
	Get_Display_Rect(window, &rect);

	OwnerDraw::WinData *data = Find_Data(window);
	if (data != NULL) {
		switch (message) {
		case OD_SUBCLASSED:
			data->ProgressBar.maximum = 100;
			break;

		case PBM_SETRANGE:
			data->ProgressBar.minimum = LOWORD(lparam);
			data->ProgressBar.maximum = HIWORD(lparam);
			break;

		case PBM_SETPOS: {
			int pos = (int)wparam;
			if (pos < data->ProgressBar.minimum) {
				pos = data->ProgressBar.minimum;
			}
			if (pos > data->ProgressBar.maximum) {
				pos = data->ProgressBar.maximum;
			}
			data->ProgressBar.position = pos;
			InvalidateRect(window, NULL, FALSE);
			break;
		}

		case WM_PAINT: {
			Rect sourcerect(0, 0, rect.right - rect.left + 1, rect.bottom - rect.top + 1);
			Rect destrect(rect.left, rect.top, rect.right - rect.left + 1, rect.bottom - rect.top + 1);

			if (data->cachedSurface == NULL) {
				Surface *surf = new BSurface(rect.right - rect.left + 1, rect.bottom - rect.top + 1, 2);
				data->cachedSurface = surf;
				OwnerDraw::CachedSurfaceCount++;
				surf->Blit_From(sourcerect, *AlternateSurface, destrect);
			}

			AlternateSurface->Blit_From(destrect, *data->cachedSurface, sourcerect);
			int pos = (data->ProgressBar.position << 16) / (data->ProgressBar.maximum - data->ProgressBar.minimum);
			int color = 0x000000FF;
			color = ODColorToHiColor(color);
			OwnerDraw::ODDrawGradientRect(destrect, *AlternateSurface, color, pos);
			ValidateRect(window, NULL);
			break;
		}
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x0061D950
// OwnerDraw::TrackBarCtrlProc
LRESULT CALLBACK OwnerDraw::TrackBarCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	bool play_click = true;

	RECT client_rect;
	RECT display_rect;
	GetClientRect(window, &client_rect);
	Get_Display_Rect(window, &display_rect);
	int number_width = 50;

	OwnerDraw::WinData *data = Find_Data(window);
	if (data == NULL) {
		return 0;
	}

	int message_result = data->TrackBar.result;
	int dragging = data->TrackBar.dragging;
	int range = data->TrackBar.range;
	int value = data->TrackBar.value;
	int minimum = data->TrackBar.minimum;
	int thumb_pos = data->TrackBar.thumbPos;
	int step = data->TrackBar.step;
	int show_numbers = data->TrackBar.showNumbers;

	if (!show_numbers) {
		number_width = 0;
	}

	int slider_width = client_rect.right - client_rect.left - number_width - 13;
	if (slider_width <= 1) {
		slider_width = 1;
	}

	if (!range) {
		WNDPROC proc = NULL;
		OwnerDraw::OriginalWndProcs.getValue(window, proc);

		int maximum = CallWindowProc(proc, window, TBM_GETRANGEMAX, 0, 0);
		minimum = CallWindowProc(proc, window, TBM_GETRANGEMIN, 0, 0);
		range = maximum - minimum;
		value = CallWindowProc(proc, window, TBM_GETPOS, 0, 0) - minimum;
		thumb_pos = value * slider_width / range;
		if (!range) {
			range = 100;
		}

		data->TrackBar.thumbPos = thumb_pos;
		data->TrackBar.range = range;
		data->TrackBar.value = value;
		data->TrackBar.minimum = minimum;
		data->TrackBar.step = step;
		data->TrackBar.showNumbers = show_numbers;
	}

	if (!step) {
		number_width = 50;
		step = 1;
		show_numbers = 1;
	}

	LONG grip_left;
	LONG grip_right;
	if (!dragging) {
		grip_left = client_rect.left + thumb_pos + 1;
		grip_right = grip_left + 12;
	} else {
		POINT point;
		GetCursorPos(&point);
		ScreenToClient(window, &point);

		int xpos = point.x - 6;
		if (xpos < 1) {
			xpos = 1;
		}
		if (client_rect.right - number_width - 12 < xpos) {
			xpos = client_rect.right - number_width - 12;
		}

		int idx = ((range + 1) * (xpos - 1)) / slider_width;
		if (idx >= range) {
			idx = range;
		}

		value = step * ((minimum + idx) / step) - minimum;
		thumb_pos = value * slider_width / range;
		grip_left = thumb_pos + 1;
		grip_right = grip_left + 12;
	}

	switch (message) {
		case WM_NCHITTEST:
		case WM_GETDLGCODE: {
			WNDPROC proc = NULL;
			OwnerDraw::OriginalWndProcs.getValue(window, proc);
			return CallWindowProc(proc, window, message, wparam, lparam);
		}

		case WM_ENABLE:
			InvalidateRect(window, NULL, FALSE);
			break;

		case WM_PAINT: {
			RECT paint_rect;
			Get_Display_Rect(window, &paint_rect);
			Rect disp_rect(paint_rect.left, paint_rect.top, paint_rect.right - paint_rect.left, paint_rect.bottom - paint_rect.top);
			LONG style = GetWindowLong(window, GWL_STYLE);

			if (data->cachedSurface == NULL) {
				RECT disp_copy;
				RECT client_copy;
				Get_Display_Rect(window, &disp_copy);
				GetClientRect(window, &client_copy);

				Surface *surf = new BSurface(client_copy.right + 1, client_copy.bottom + 1, 2);
				data->cachedSurface = surf;
				OwnerDraw::CachedSurfaceCount++;

				Rect src_rect(0, 0, client_copy.right + 1, client_copy.bottom + 1);
				Rect dst_rect(disp_copy.left, disp_copy.top, client_copy.right + 1, client_copy.bottom + 1);
				surf->Blit_From(src_rect, *AlternateSurface, dst_rect);
				ODFillRectTrans(&src_rect, surf, 0, data->alpha);
			}

			if (data->cachedSurface != NULL) {
				RECT disp_copy;
				RECT client_copy;
				Get_Display_Rect(window, &disp_copy);
				GetClientRect(window, &client_copy);

				Rect src_rect(0, 0, client_copy.right + 1, client_copy.bottom + 1);
				Rect dst_rect(disp_copy.left, disp_copy.top, client_copy.right + 1, client_copy.bottom + 1);
				AlternateSurface->Blit_From(dst_rect, *data->cachedSurface, src_rect);
			}

			if (show_numbers) {
				{
					Surface *center = SurfaceCache.GetSurface("trofm.pcx", NULL);
					Rect center_rect(disp_rect.X + disp_rect.Width - number_width + 1, disp_rect.Y - 1, number_width, center->Get_Height());
					SurfaceCache.Draw(center_rect, *AlternateSurface, *center, 0, 0);
				}
				{
					Surface *left = SurfaceCache.GetSurface("trofl.pcx", NULL);
					Rect left_dst(disp_rect.X + disp_rect.Width - number_width + 1, disp_rect.Y - 1, left->Get_Width(), left->Get_Height());
					Rect left_src = left_dst;
					left_src.Y = 0;
					left_src.X = 0;
					AlternateSurface->Blit_From(left_dst, *left, left_src);
				}
				{
					Surface *right = SurfaceCache.GetSurface("trofr.pcx", NULL);
					Rect right_dst(disp_rect.X + disp_rect.Width - right->Get_Width() + 1, disp_rect.Y - 1, right->Get_Width(), right->Get_Height());
					Rect right_src = right_dst;
					right_src.Y = 0;
					right_src.X = 0;

					AlternateSurface->Blit_From(right_dst, *right, right_src);
				}
			}

			Rect grip_rect(paint_rect.left + grip_left, paint_rect.top, grip_right - grip_left, paint_rect.bottom - paint_rect.top);
			Surface *grip = SurfaceCache.GetSurface("trakgrip.pcx", NULL);
			Rect grip_src;
			grip_src.X = 0;
			grip_src.Y = 0;
			grip_src.Width = grip->Get_Width();
			grip_src.Height = grip->Get_Height();
			AlternateSurface->Blit_From(grip_rect, *grip, grip_src);

			int disabled = style & WS_DISABLED;
			if (disabled) {
				ODFillRectTrans(&grip_rect, AlternateSurface, 0, OwnerDraw::DisabledOverlayAlpha);
			}

			int frame_color = ODColorToHiColor(OwnerDraw::DefaultBorderColor);
			if (disabled) {
				frame_color = ODColorToHiColor(OwnerDraw::DisabledBorderColor);
			}

			Rect frame_rect = disp_rect;
			frame_rect.Width = disp_rect.Width - number_width;
			OwnerDraw::OD_Draw_Rect(*AlternateSurface, frame_rect, 2, frame_color);

			Rect number_rect = disp_rect;
			int inset = (show_numbers != 0) + 1;
			number_rect.X = inset - number_width + disp_rect.Width + disp_rect.X;
			number_rect.Width = number_width - inset;
			OwnerDraw::OD_Draw_Rect(*AlternateSurface, number_rect, 2, frame_color);

			if (show_numbers) {
				wchar_t buffer[32];


				swprintf(buffer, L"%d", step * ((minimum + value) / step));

				int text_color = OwnerDraw::PrimaryTextColor;
				if (disabled) {
					text_color = OwnerDraw::DisabledTextColor;
				}

				RECT text_rect = paint_rect;
				text_rect.left = paint_rect.right - 49;
				OwnerDraw::DrawWideText(AlternateSurface, buffer, (LTRBStruct *)&text_rect, data->Font, text_color, DT_CENTER | DT_VCENTER, 0xc, 0, 0, 0);
			}

			ValidateRect(window, NULL);
			break;
		}

		case WM_ERASEBKGND:
			return 0;

		case WM_MOUSEMOVE:
			if (dragging) {
				RECT rect = client_rect;
				InvalidateRect(window, &rect, FALSE);
			}
			if (wparam & MK_LBUTTON) {
				break;
			}

		case WM_LBUTTONUP:
			message_result = 0;
			dragging = 0;
			ReleaseCapture();
			break;

		case WM_LBUTTONDOWN:
		case WM_LBUTTONDBLCLK: {
			if (message == WM_LBUTTONDOWN) {
				message_result = 1;
				SetCapture(window);
			} else {
				message_result = 0;
				ReleaseCapture();
			}

			int xpos = LOWORD(lparam);
			int ypos = HIWORD(lparam);
			if (ypos > client_rect.bottom - 18) {
				if (xpos >= grip_left && xpos < grip_right) {
					if (message == WM_LBUTTONDOWN) {
						dragging = 1;
					}
				} else {
					int x = xpos - 6;
					if (x < 1) {
						x = 1;
					}
					if (client_rect.right - number_width - 12 < x) {
						x = client_rect.right - number_width - 12;
					}


					int idx = ((range + 1) * (x - 1)) / slider_width;
					if (idx >= range) {
						idx = range;
					}

					value = step * ((minimum + idx) / step) - minimum;
					thumb_pos = value * slider_width / range;
				}
			}
			break;
		}

		case TBM_GETPOS:
			return step * ((minimum + value) / step);

		case TBM_SETPOS:
			if (lparam - minimum <= range && lparam - minimum >= 0) {
				value = lparam - minimum;
			}
			play_click = false;
			thumb_pos = value * slider_width / range;
			break;

		case TBM_SETRANGE: {
			minimum = LOWORD(lparam);
			int maximum = HIWORD(lparam);
			range = maximum - minimum;
			if (value > range) {
				value = range;
			}
			if (value < minimum) {
				value = minimum;
			}
			play_click = false;
			thumb_pos = value * slider_width / range;
			break;
		}

		case OD_SETTRACKSTEP:
			step = lparam;
			break;

		case OD_TRACKNUMBERS:
			show_numbers = lparam;
			break;

		case OD_TRACKSILENT:
			data->TrackBar.clickSuppress = (wparam == 0);
			break;
	}

	int changed = 0;
	if (value != data->TrackBar.value || range != data->TrackBar.range || minimum != data->TrackBar.minimum) {
		changed = 1;
	}

	data->TrackBar.result = message_result;
	data->TrackBar.dragging = dragging;
	data->TrackBar.thumbPos = thumb_pos;
	data->TrackBar.range = range;
	data->TrackBar.value = value;
	data->TrackBar.minimum = minimum;
	data->TrackBar.step = step;
	data->TrackBar.showNumbers = show_numbers;

	if (changed) {
		InvalidateRect(window, NULL, FALSE);

		HWND parent = GetParent(window);
		SendMessage(parent, WM_HSCROLL, MAKEWPARAM(TB_THUMBTRACK, value + minimum), (LPARAM)window);

		if (play_click == true && !data->TrackBar.clickSuppress) {
			VocClass::PlayGlobal(Rule->GenericClick, 1.0f, AUDIO_PAN_CENTER);
		}
	}

	return 0;
}



// FUNCTION: GAMEMD 0x0061E700
LRESULT CALLBACK OwnerDraw::GroupBoxCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int i;

	switch (message) {
	case WM_PAINT: {
		int spacing = 0;
		WinData *data = Find_Data(window);

		if (data != NULL) {
			wchar_t const *text = data->text ? data->text : L"";

			RECT area;
			Get_Display_Rect(window, &area);

			int width = area.right - area.left;
			int middle_y = data->Font->LineHeight / 2 + area.top;
			int text_width;
			int text_height;

			data->Font->GetTextDimension(text, &text_width, &text_height, width);

			Rect caption(area.left + 10, area.top, width, area.bottom - area.top);

			PrintTextFixedLength(PrimaryTextColor, NULL, caption, text, wcslen(text), TEXT_ALIGN_START, TEXT_ALIGN_START, AlternateSurface, 0);

			int shades[2] = {BevelLightColor, BevelShadowColor};
			int colors[2];
			colors[1] = ODColorToHiColor(shades[1]);
			colors[0] = ODColorToHiColor(shades[0]);
			i = 0;

			int middle_color = ((((shades[0] & 0xFF) + (shades[1] & 0xFF)) / 2) & 0xFF) +
			                   ((((shades[0] & 0xFF0000) + (shades[1] & 0xFF0000)) / 2) & 0xFF0000) +
			                   ((((shades[0] & 0xFF00) + (shades[1] & 0xFF00)) / 2) & 0xFF00);

			for (; i < ARRAY_SIZE(colors); i++) {
				int color = colors[i];

				if (wcslen(text) == 0) {
					AlternateSurface->Draw_Line(Point2D(area.left + i, middle_y + i),
					                            Point2D(area.right - i - 1, middle_y + i), color);
				} else {
					AlternateSurface->Draw_Line(Point2D(area.left + i, middle_y + i),
					                            Point2D(area.left + 8, middle_y + i), color);

					if (text_width)
						spacing = 12;

					AlternateSurface->Draw_Line(Point2D(area.left + text_width + spacing, middle_y + i),
					                            Point2D(area.right - i - 1, middle_y + i), color);
				}

				AlternateSurface->Draw_Line(Point2D(area.left + i, middle_y + i + 1),
				                            Point2D(area.left + i, area.bottom - i - 1), color);

				color = colors[1 - i];

				AlternateSurface->Draw_Line(Point2D(area.left + i, area.bottom - i - 1),
				                            Point2D(area.right - i - 1, area.bottom - i - 1), color);

				AlternateSurface->Draw_Line(Point2D(area.right - i - 1, middle_y + i),
				                            Point2D(area.right - i - 1, area.bottom - i - 2), color);

				color = ODColorToHiColor(middle_color);

				AlternateSurface->Put_Pixel(Point2D(area.right - i - 1, middle_y + i), color);

				AlternateSurface->Put_Pixel(Point2D(area.left + i, area.bottom - i - 1), color);
			}

			ValidateRect(window, NULL);
		}
	}
	case WM_NCPAINT:
		return 0;

	case WM_ERASEBKGND:
		return 1;
	}

	WNDPROC proc = Find_Original_Proc(window);
	return CallWindowProc(proc, window, message, wparam, lparam);
}

// FUNCTION: GAMEMD 0x0061ECA0
// OwnerDraw::HotkeyCtrlProc
LRESULT CALLBACK OwnerDraw::HotkeyCtrlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message) {
	case WM_PAINT: {
		RECT rect;
		Get_Display_Rect(window, &rect);
		Rect alt_rect(rect.left, rect.top, rect.right - rect.left + 1, rect.bottom - rect.top + 1);
		Rect win_rect(0, 0, alt_rect.Width, alt_rect.Height);
		OwnerDraw::WinData *data = Find_Data(window);
		if (data != NULL) {
			if (data->cachedSurface == NULL) {
				Surface *surf = new BSurface(alt_rect.Width, alt_rect.Height, 2);
				data->cachedSurface = surf;
				OwnerDraw::CachedSurfaceCount++;
				surf->Blit_From(win_rect, *AlternateSurface, alt_rect);
			}
			wchar_t text[64];
			int key = SendMessage(window, HKM_GETHOTKEY, 0, 0);
			OwnerDraw::Build_Hotkey_String(key, text);
			if (data->cachedSurface != NULL) {
				AlternateSurface->Blit_From(alt_rect, *data->cachedSurface, win_rect);
			}
			OwnerDraw::OD_Draw_Rect(*AlternateSurface, alt_rect, 2, -1);
			if (wcslen(text) > 0) {
				rect.left += 4;
				rect.top += 4;
				rect.right -= 4;
				rect.bottom -= 4;
				ODDrawTextBG(AlternateSurface, text, &rect, data->Font, OwnerDraw::PrimaryTextColor, DT_SINGLELINE | DT_VCENTER);
			}
			ValidateRect(window, NULL);
		}
		return 0;
	}

	case WM_ERASEBKGND:
		return 1;

	case WM_NCPAINT:
		return 0;
	}

	WNDPROC proc = NULL;
	OwnerDraw::OriginalWndProcs.getValue(window, proc);
	return CallWindowProc(proc, window, message, wparam, lparam);
}

// FUNCTION: GAMEMD 0x0061EF70
// OwnerDraw::Build_Hotkey_String
void __fastcall OwnerDraw::Build_Hotkey_String(unsigned short key, wchar_t *buffer)
{
	char key_name[32];
	char text[500];
	unsigned char modifier = key >> 8;

	text[0] = 0;
	buffer[0] = 0;
	if ((modifier & (WWKEY_RLS_BIT >> 8)) == 0) {
		UINT lparam;

		if (modifier & (WWKEY_ALT_BIT >> 8)) {
			lparam = (MapVirtualKey(VK_MENU, 0) << 16) | 0x2000001;
			GetKeyNameText(lparam, key_name, sizeof(key_name));
			strcat(text, key_name);
			strcat(text, "+");
		}
		if (modifier & (WWKEY_CTRL_BIT >> 8)) {
			lparam = (MapVirtualKey(VK_CONTROL, 0) << 16) | 0x2000001;
			GetKeyNameText(lparam, key_name, sizeof(key_name));
			strcat(text, key_name);
			strcat(text, "+");
		}
		if (modifier & (WWKEY_SHIFT_BIT >> 8)) {
			lparam = (MapVirtualKey(VK_SHIFT, 0) << 16) | 0x2000001;
			GetKeyNameText(lparam, key_name, sizeof(key_name));
			strcat(text, key_name);
			strcat(text, "+");
		}
		lparam = (MapVirtualKey(key & 0xff, 0) << 16) | 0x2000001;
		GetKeyNameText(lparam, key_name, sizeof(key_name));
		strcat(text, key_name);
		swprintf(buffer, L"%hs", text);
	}
}

// FUNCTION: GAMEMD 0x0061F190
void ODInitMasks(void)
{
	ODRComponentMask = 255;
	ODRComponentMask = ODRComponentMask >> DSurface::Get_Red_Left();
	ODRComponentMask <<= DSurface::Get_Red_Right();

	ODGComponentMask = 255;
	ODGComponentMask = ODGComponentMask >> DSurface::Get_Green_Left();
	ODGComponentMask <<= DSurface::Get_Green_Right();

	ODBComponentMask = 255;
	ODBComponentMask = ODBComponentMask >> DSurface::Get_Blue_Left();
	ODBComponentMask <<= DSurface::Get_Blue_Right();
}

// FUNCTION: GAMEMD 0x0061F210
void ODCacheImages(void)
{
	SurfaceCache.CachePCX(DBAK6440_PCX_Filename);
	SurfaceCache.CachePCX("gdii.pcx");
	SurfaceCache.CachePCX("nodi.pcx");
	SurfaceCache.CachePCX("rani.pcx");
	SurfaceCache.CachePCX("usai.pcx");
	SurfaceCache.CachePCX("japi.pcx");
	SurfaceCache.CachePCX("frai.pcx");
	SurfaceCache.CachePCX("geri.pcx");
	SurfaceCache.CachePCX("gbri.pcx");
	SurfaceCache.CachePCX("djbi.pcx");
	SurfaceCache.CachePCX("arbi.pcx");
	SurfaceCache.CachePCX("lati.pcx");
	SurfaceCache.CachePCX("rusi.pcx");
	SurfaceCache.CachePCX("obsi.pcx");
	SurfaceCache.CachePCX("yrii.pcx");
	SurfaceCache.CachePCX("arrow_uu.pcx");
	SurfaceCache.CachePCX("arrow_ud.pcx");
	SurfaceCache.CachePCX("arrow_du.pcx");
	SurfaceCache.CachePCX("arrow_dd.pcx");
	SurfaceCache.CachePCX("leftbar.pcx");
	SurfaceCache.CachePCX("rightbar.pcx");
	SurfaceCache.CachePCX("trakgrip.pcx");
	SurfaceCache.CachePCX("sbgript.pcx");
	SurfaceCache.CachePCX("sbgripm.pcx");
	SurfaceCache.CachePCX("sbgripb.pcx");
	SurfaceCache.CachePCX("gsbgript.pcx");
	SurfaceCache.CachePCX("gsbgripm.pcx");
	SurfaceCache.CachePCX("gsbgripb.pcx");
	SurfaceCache.CachePCX("bar_ll.pcx");
	SurfaceCache.CachePCX("bar_lr.pcx");
	SurfaceCache.CachePCX("bar_ul.pcx");
	SurfaceCache.CachePCX("bar_ur.pcx");
	SurfaceCache.CachePCX("dlgsysi.pcx", 1);
	SurfaceCache.CachePalettedPCX("dlgsysa.pcx");
	SurfaceCache.CachePCX("wouban.pcx");
	SurfaceCache.CachePCX("wodban.pcx");
	SurfaceCache.CachePCX("wouleave.pcx");
	SurfaceCache.CachePCX("wodleave.pcx");
	SurfaceCache.CachePCX("wousqlch.pcx");
	SurfaceCache.CachePCX("wodsqlch.pcx");
	SurfaceCache.CachePCX("woudcon.pcx");
	SurfaceCache.CachePCX("woddcon.pcx");
	SurfaceCache.CachePCX("woukick.pcx");
	SurfaceCache.CachePCX("wodkick.pcx");
	SurfaceCache.CachePCX("wouhelp.pcx");
	SurfaceCache.CachePCX("wodhelp.pcx");
	SurfaceCache.CachePCX("woufind.pcx");
	SurfaceCache.CachePCX("wodfind.pcx");
	SurfaceCache.CachePCX("wouopt.pcx");
	SurfaceCache.CachePCX("wodopt.pcx");
	SurfaceCache.CachePCX("woutrny.pcx");
	SurfaceCache.CachePCX("wodtrny.pcx");
	SurfaceCache.CachePCX("wouclan.pcx");
	SurfaceCache.CachePCX("wodclan.pcx");
	SurfaceCache.CachePCX("woufgame.pcx");
	SurfaceCache.CachePCX("wodfgame.pcx");
	SurfaceCache.CachePCX("wouact.pcx");
	SurfaceCache.CachePCX("wodact.pcx");
	SurfaceCache.CachePCX("wouref.pcx");
	SurfaceCache.CachePCX("wodref.pcx");
	SurfaceCache.CachePCX("tab_tlu.pcx");
	SurfaceCache.CachePCX("tab_tmu.pcx");
	SurfaceCache.CachePCX("tab_tru.pcx");
	SurfaceCache.CachePCX("tab_tld.pcx");
	SurfaceCache.CachePCX("tab_tmd.pcx");
	SurfaceCache.CachePCX("tab_trd.pcx");
	SurfaceCache.CachePCX("tab_ftl.pcx");
	SurfaceCache.CachePCX("tab_ftr.pcx");
	SurfaceCache.CachePCX("tab_ftm.pcx");
	SurfaceCache.CachePCX("tab_fbr.pcx");
	SurfaceCache.CachePCX("tab_fbl.pcx");
	SurfaceCache.CachePCX("tab_fbm.pcx");
	SurfaceCache.CachePCX("tab_fmr.pcx");
	SurfaceCache.CachePCX("tab_fml.pcx");
	SurfaceCache.CachePCX("woloper.pcx");
	SurfaceCache.CachePCX("wolsqlch.pcx");
	SurfaceCache.CachePCX("woltrny.pcx");
	SurfaceCache.CachePCX("woluser.pcx");
	SurfaceCache.CachePCX("wolvoice.pcx");
	SurfaceCache.CachePCX("wolpriv.pcx");
	SurfaceCache.CachePCX("wolacpt.pcx");
	SurfaceCache.CachePCX("wolhost.pcx");
	SurfaceCache.CachePCX("wolclan.pcx");
	SurfaceCache.CachePCX("wolob.pcx");
	SurfaceCache.CachePCX("wolnob.pcx");
	SurfaceCache.CachePCX("wolrslkob.pcx");
	SurfaceCache.CachePCX("wolrslknob.pcx");
	SurfaceCache.CachePCX("gt18.pcx");
	SurfaceCache.CachePCX("private.pcx");
	SurfaceCache.CachePCX("corporal.pcx");
	SurfaceCache.CachePCX("sergeant.pcx");
	SurfaceCache.CachePCX("lieutena.pcx");
	SurfaceCache.CachePCX("major.pcx");
	SurfaceCache.CachePCX("colonel.pcx");
	SurfaceCache.CachePCX("stargen.pcx");
	SurfaceCache.CachePCX("briggenr.pcx");
	SurfaceCache.CachePCX("general.pcx");
	SurfaceCache.CachePCX("comchief.pcx");
	SurfaceCache.CachePCX("cooperat.pcx");
	SurfaceCache.CachePCX("number0.pcx");
	SurfaceCache.CachePCX("number1.pcx");
	SurfaceCache.CachePCX("number2.pcx");
	SurfaceCache.CachePCX("number3.pcx");
	SurfaceCache.CachePCX("number4.pcx");
	SurfaceCache.CachePCX("number5.pcx");
	SurfaceCache.CachePCX("number6.pcx");
	SurfaceCache.CachePCX("number7.pcx");
	SurfaceCache.CachePCX("number8.pcx");
	SurfaceCache.CachePCX("number9.pcx");
	SurfaceCache.CachePCX("dnarrowp.pcx");
	SurfaceCache.CachePCX("uparrowp.pcx");
	SurfaceCache.CachePCX("dnarrowr.pcx");
	SurfaceCache.CachePCX("uparrowr.pcx");
	SurfaceCache.CachePCX("gdnarrowp.pcx");
	SurfaceCache.CachePCX("guparrowp.pcx");
	SurfaceCache.CachePCX("gdnarrowr.pcx");
	SurfaceCache.CachePCX("guparrowr.pcx");
	SurfaceCache.CachePCX("trofl.pcx");
	SurfaceCache.CachePCX("trofm.pcx");
	SurfaceCache.CachePCX("trofr.pcx");
	SurfaceCache.CachePCX("sb_psh_u.pcx");
	SurfaceCache.CachePCX("sb_psh_d.pcx");
	SurfaceCache.CachePCX("sb_rel_u.pcx");
	SurfaceCache.CachePCX("sb_rel_d.pcx");
	SurfaceCache.CachePCX("bst_chkd.pcx");
	SurfaceCache.CachePCX("bst_uchk.pcx");
	SurfaceCache.CachePCX("bst_chkg.pcx");
	SurfaceCache.CachePCX("bst_uckg.pcx");
	SurfaceCache.CachePCX("ccd_i.pcx");
	SurfaceCache.CachePCX("cce_i.pcx");
	SurfaceCache.CachePCX("cud_i.pcx");
	SurfaceCache.CachePCX("cue_i.pcx");
	SurfaceCache.CachePCX("cce_ir.pcx");
	SurfaceCache.CachePCX("cce_il.pcx");
	SurfaceCache.CachePCX("bue_li30.pcx");
	SurfaceCache.CachePCX("bue_mi30.pcx");
	SurfaceCache.CachePCX("bue_ri30.pcx");
	SurfaceCache.CachePCX("bde_li30.pcx");
	SurfaceCache.CachePCX("bde_mi30.pcx");
	SurfaceCache.CachePCX("bde_ri30.pcx");
	SurfaceCache.CachePCX("bud_li30.pcx");
	SurfaceCache.CachePCX("bud_mi30.pcx");
	SurfaceCache.CachePCX("bud_ri30.pcx");
	SurfaceCache.CachePCX("bue_li24.pcx");
	SurfaceCache.CachePCX("bue_mi24.pcx");
	SurfaceCache.CachePCX("bue_ri24.pcx");
	SurfaceCache.CachePCX("bde_li24.pcx");
	SurfaceCache.CachePCX("bde_mi24.pcx");
	SurfaceCache.CachePCX("bde_ri24.pcx");
	SurfaceCache.CachePCX("bud_li24.pcx");
	SurfaceCache.CachePCX("bud_mi24.pcx");
	SurfaceCache.CachePCX("bud_ri24.pcx");
	SurfaceCache.CachePCX("wolreslk.pcx");
	SurfaceCache.CachePCX("woluclan.pcx");
	SurfaceCache.CachePCX("woldclan.pcx");
	SurfaceCache.CachePCX("wolupriv.pcx");
	SurfaceCache.CachePCX("woldpriv.pcx");
	SurfaceCache.CachePCX("wolurslkob.pcx");
	SurfaceCache.CachePCX("woldrslkob.pcx");
	SurfaceCache.CachePCX("pingg.pcx");
	SurfaceCache.CachePCX("pingy.pcx");
	SurfaceCache.CachePCX("pingr.pcx");
	SurfaceCache.CachePCX("mpascrnlbar01.pcx");
	SurfaceCache.CachePCX("mpascrnlbar02.pcx");
	SurfaceCache.CachePCX("mpascrnlbar03.pcx");
	SurfaceCache.CachePCX("mpascrnlbar04.pcx");
	SurfaceCache.CachePCX("mpascrnlbar05.pcx");
	SurfaceCache.CachePCX("mpascrnlbar06.pcx");
	SurfaceCache.CachePCX("mpascrnlbar07.pcx");
	SurfaceCache.CachePCX("mpascrnlbar08.pcx");
	SurfaceCache.CachePCX("mpascrnlbar09.pcx");
	SurfaceCache.CachePCX("mpascrnlbar10.pcx");
	SurfaceCache.CachePCX("mpsscrnlbar01.pcx");
	SurfaceCache.CachePCX("mpsscrnlbar02.pcx");
	SurfaceCache.CachePCX("mpsscrnlbar03.pcx");
	SurfaceCache.CachePCX("mpsscrnlbar04.pcx");
	SurfaceCache.CachePCX("mpsscrnlbar05.pcx");
	SurfaceCache.CachePCX("mpsscrnlbar06.pcx");
	SurfaceCache.CachePCX("mpsscrnlbar07.pcx");
	SurfaceCache.CachePCX("mpsscrnlbar08.pcx");
	SurfaceCache.CachePCX("mpsscrnlbar09.pcx");
	SurfaceCache.CachePCX("mpsscrnlbar10.pcx");
	SurfaceCache.CachePCX("mpyscrnlbar01.pcx");
	SurfaceCache.CachePCX("mpyscrnlbar02.pcx");
	SurfaceCache.CachePCX("mpyscrnlbar03.pcx");
	SurfaceCache.CachePCX("mpyscrnlbar04.pcx");
	SurfaceCache.CachePCX("mpyscrnlbar05.pcx");
	SurfaceCache.CachePCX("mpyscrnlbar06.pcx");
	SurfaceCache.CachePCX("mpyscrnlbar07.pcx");
	SurfaceCache.CachePCX("mpyscrnlbar08.pcx");
	SurfaceCache.CachePCX("mpyscrnlbar09.pcx");
	SurfaceCache.CachePCX("mpyscrnlbar10.pcx");
}


// FUNCTION: GAMEMD 0x00620050
bool ODDrawEdgeGlow(Surface & surf, Point2D const & start, Point2D const & end, int color, int steps)
{
	Point2D startpoint = start;
	Point2D endpoint = end;

	if (startpoint.X > endpoint.X) {
		swap(startpoint, endpoint);
	}

	int bpp = surf.Bytes_Per_Pixel();
	void * buffer = surf.Lock(startpoint);
	if (buffer != NULL) {
		if (startpoint.Y == endpoint.Y) {
			if (bpp == 1) {
				memset(buffer, color, endpoint.X - startpoint.X + 1);
			} else {
				for (int i = 0; i <= endpoint.X - startpoint.X; i++) {
					*((unsigned short *)buffer + i) = OD_Blend_Color(*((unsigned short *)buffer + i), color, steps);
				}
			}
		} else if (startpoint.X == endpoint.X) {
			int pitch = startpoint.Y > endpoint.Y ? -surf.Stride() : surf.Stride();

			int dy = abs(endpoint.Y - startpoint.Y);
			for (int i = 0; i <= dy; i++) {
				if (bpp == 1) {
					*(unsigned char *)buffer = color;
				} else {
					*(unsigned short *)buffer = OD_Blend_Color(*(unsigned short *)buffer, color, steps);
				}
				buffer = (unsigned char *)buffer + pitch;
			}
		} else {
			int dx = endpoint.X - startpoint.X;
			int dy = endpoint.Y - startpoint.Y;
			int pitch = surf.Stride();
			if (dy < 0) {
				pitch = -pitch;
			}

			dy = abs(dy);
			int dx2 = 2 * dx;
			int dy2 = 2 * dy;

			if (dx > dy) {
				int delta = dy2 - dx;

				for (int i = 0; i < dx; i++) {
					if (bpp == 1) {
						*((unsigned char *)buffer + i) = color;
					} else {
						*((unsigned short *)buffer + i) = OD_Blend_Color(*((unsigned short *)buffer + i), color, steps);
					}

					if (delta > 0) {
						buffer = (unsigned char *)buffer + pitch;
						delta -= dx2;
					}

					delta += dy2;
				}
			} else {
				int delta = dx2 - dy;
				int k = 0;

				for (int i = 0; i < dy; i++) {
					if (bpp == 1) {
						*((unsigned char *)buffer + k) = color;
					} else {
						*((unsigned short *)buffer + k) = OD_Blend_Color(*((unsigned short *)buffer + k), color, steps);
					}

					if (delta > 0) {
						k++;
						delta -= dy2;
					}

					delta += dx2;
					buffer = (unsigned char *)buffer + pitch;
				}
			}
		}

		surf.Unlock();
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x006205D0
void ODDrawEdgeGlows(Surface & surface, Rect const & rect, BOOL raised, int count, int left_alpha, int top_alpha, int right_alpha, int bottom_alpha)
{
	int color2 = 0xFFFF;
	int color1 = 0;
	if (!raised) {
		color1 = 0xFFFF;
		color2 = 0;
	}
	for (int i = 0; i < count; i++) {
		Point2D end1;
		Point2D start1;
		Point2D end2;
		Point2D start2;
		Point2D end3;
		Point2D start3;
		Point2D end4;
		Point2D start4;
		end1.X = rect.Width - i + rect.X - 2;
		end1.Y = i + rect.Y;
		start1.Y = i + rect.Y;
		start1.X = i + rect.X;
		ODDrawEdgeGlow(surface, start1, end1, color2, top_alpha);
		end2.X = rect.Width - i + rect.X - 1;
		end2.Y = rect.Y - i + rect.Height - 1;
		start2.Y = end2.Y;
		start2.X = i + rect.X;
		ODDrawEdgeGlow(surface, start2, end2, color1, bottom_alpha);
		end3.X = rect.X + i;
		end3.Y = rect.Y - i + rect.Height - 1;
		start3.X = rect.X + i;
		start3.Y = rect.Y + i + 1;
		ODDrawEdgeGlow(surface, start3, end3, color2, left_alpha);
		end4.X = rect.X - i + rect.Width - 1;
		end4.Y = rect.Y - i + rect.Height - 2;
		start4.X = rect.X - i + rect.Width - 1;
		start4.Y = i + rect.Y;
		ODDrawEdgeGlow(surface, start4, end4, color1, right_alpha);
	}
}

// FUNCTION: GAMEMD 0x00620720
void ODDrawArrowBitmap(Surface * surface, Rect const & rect, BOOL upward, BOOL pressed, bool dark)
{
	if (surface != NULL) {
		char fname[32];
		Rect destrect;
		Rect srcrect;

		char state = 'r';
		if (pressed) {
			state = 'p';
		}

		if (upward) {
			sprintf(fname, "guparrow%c.pcx", state);
		} else {
			sprintf(fname, "gdnarrow%c.pcx", state);
		}

		Surface * arrow = SurfaceCache.GetSurface(&fname[dark == false], NULL);
		if (arrow != NULL) {
			destrect = rect;
			destrect.Width = arrow->Get_Width();
			destrect.Height = arrow->Get_Height();

			srcrect.Y = 0;
			srcrect.X = 0;
			srcrect.Width = arrow->Get_Width();
			srcrect.Height = arrow->Get_Height();

			surface->Blit_From(destrect, *arrow, srcrect);
		}
	}
}

// FUNCTION: GAMEMD 0x00620810
int ODColorToHiColor(COLORREF color)
{
	if (color == 0xFFFFFFFF) {
		return(0xFFFFFFFF);
	}
	union ColorChannels {
		struct { unsigned int red : 8; unsigned int green : 8; unsigned int blue : 8; unsigned int alpha : 8; } channels;
		int value;
	} packed;
	packed.value = color;
	return(DSurface::Build_Hicolor_Pixel(color & 0xff, packed.channels.green, (color >> 16) & 0xff));
}

// FUNCTION: GAMEMD 0x00620870
COLORREF ODPixelToPaletteColor(unsigned short pixel)
{
	RGBClass color = DSurface::Deconstruct_Hicolor_Pixel(pixel);
	return PALETTERGB(color.Get_Red(), color.Get_Green(), color.Get_Blue());
}

namespace OwnerDraw
{
// FUNCTION: GAMEMD 0x006208F0
// OwnerDraw::OD_Draw_Rect
void OD_Draw_Rect(Surface & surf, Rect const & rect, int offset, int color)
{
	if (color == -1) {
		color = ODColorToHiColor(DefaultBorderColor);
	}
	int shades[2] = { BevelLightColor, BevelShadowColor };
	int pixels[2] = { ODColorToHiColor(shades[0]), ODColorToHiColor(shades[1]) };
	Rect work = rect;
	work.X -= offset;
	work.Y -= offset;
	work.Width += 2 * offset;
	work.Height += 2 * offset;

	for (int i = 0; i < offset; i++) {
		Point2D end1;
		Point2D start1;
		Point2D end2;
		Point2D start2;
		Point2D end3;
		Point2D start3;
		Point2D end4;

		if (offset == 2) color = pixels[i];

		end1.X = work.Width - i + work.X - 2;
		end1.Y = i + work.Y;
		start1.X = i + work.X;
		start1.Y = i + work.Y;
		surf.Draw_Line(start1, end1, color);

		end3.X = work.X + i;
		end3.Y = work.Y - i + work.Height - 1;
		start3.X = end3.X;
		start3.Y = work.Y + i + 1;
		surf.Draw_Line(start3, end3, color);

		if (offset == 2) color = pixels[offset - 1 - i];

		end2.X = work.Width - i + work.X - 1;
		start2.X = i + work.X;
		end2.Y = work.Y - i + work.Height - 1;
		start2.Y = end2.Y;
		surf.Draw_Line(start2, end2, color);

		end4.X = work.X - i + work.Width - 1;
		end4.Y = work.Y - i + work.Height - 2;
		surf.Draw_Line(Point2D(end4.X, i + work.Y), end4, color);

		if (offset == 2) {
			int middle =
				((((shades[0] & 0xFF00) + (shades[1] & 0xFF00)) / 2) & 0xFF00)
				+ ((((shades[0] & 0xFF0000) + (shades[1] & 0xFF0000)) / 2) & 0xFF0000)
				+ ((((shades[0] & 0xFF) + (shades[1] & 0xFF)) / 2) & 0xFF);

			color = ODColorToHiColor(middle);
			surf.Put_Pixel(Point2D(work.Width - i + work.X - 1, work.Y + i), color);
			surf.Put_Pixel(Point2D(work.X + i, work.Y - i + work.Height - 1), color);
		}
	}
}
}


// FUNCTION: GAMEMD 0x00620CD0
void ODDrawButtonRect(Surface & surf, Rect const & rect, int offset)
{
	Rect work = rect;

	int color1 = DSurface::Build_Hicolor_Pixel(39, 248, 116);
	int color2 = DSurface::Build_Hicolor_Pixel(19, 123, 57);
	int color3 = DSurface::Build_Hicolor_Pixel(30, 186, 87);
	int color4 = DSurface::Build_Hicolor_Pixel(24, 153, 71);

	work.X += -1 - offset;
	work.Y += -1 - offset;
	work.Width += 2 * offset + 2;
	work.Height += 2 * offset + 2;

	for (int i = 0; i < offset; i++) {

		Point2D end1;
		Point2D start1;
		Point2D end4;
		Point2D start4;

		end1.X = work.Width - i + work.X - 2;
		start1.X = i + work.X;
		end1.Y = i + work.Y;
		start1.Y = i + work.Y;
		surf.Draw_Line(start1, end1, color1);

		surf.Draw_Line(Point2D(i + work.X, work.Y - i + work.Height - 1), Point2D(work.Width - i + work.X - 1, work.Y - i + work.Height - 1), color2);

		surf.Draw_Line(Point2D(work.X + i, work.Y + i + 1), Point2D(work.X + i, work.Y - i + work.Height - 1), color3);

		end4.Y = work.Y - i + work.Height - 2;
		end4.X = work.X - i + work.Width - 1;
		start4.X = end4.X;
		start4.Y = i + work.Y;
		surf.Draw_Line(start4, end4, color4);
	}
}

// FUNCTION: GAMEMD 0x00620F60
int __fastcall ODDrawTextBG(Surface *surface, wchar_t const *text, RECT *rect, BitFont *font, unsigned color, int flags)
{
	unsigned pixel = (GetRValue(color) >> DSurface::RedLeft << DSurface::RedRight)
		| (GetBValue(color) >> DSurface::BlueLeft << DSurface::BlueRight)
		| (GetGValue(color) >> DSurface::GreenLeft << DSurface::GreenRight);
	int x = rect->left;
	int y = rect->top;
	int width = rect->right - x;
	int height = rect->bottom - y;
	if (font == NULL) {
		font = BitFont::Instance;
	}
	font->SetClipMode(true);
	font->SetBounds((LTRBStruct *)rect);
	font->SetColor(pixel);
	BitText::Instance->DrawText(font, surface, text, x, y, width, height, DT_LEFT, 0, 0);
	return 0;
}


// FUNCTION: GAMEMD 0x00621040
// OwnerDraw::DrawWideText
int __fastcall OwnerDraw::DrawWideText(Surface * surface, wchar_t const * text, LTRBStruct * rect, BitFont * font, unsigned color, int style, int unused1, int unused2, int reveal, int fade)
{
	unsigned pixel = (GetRValue(color) >> DSurface::RedLeft << DSurface::RedRight)
		| (GetBValue(color) >> DSurface::BlueLeft << DSurface::BlueRight)
		| (GetGValue(color) >> DSurface::GreenLeft << DSurface::GreenRight);
	int x = rect->Left;
	int y = rect->Top;
	int width = rect->Right - rect->Left;
	int height = rect->Bottom - rect->Top;
	if (style & DT_VCENTER) {
		int tw;
		int th;
		font->GetTextDimension(text, &tw, &th, width);
		y += (height - th) / 2;
	}
	font->SetClipMode(true);
	font->SetBounds(rect);
	font->SetColor(pixel);
	BitText::Instance->DrawText(font, surface, text, x, y, width, height, style, reveal, fade);
	return 0;
}

// FUNCTION: GAMEMD 0x00621150
float ODCalcTextRemapFactor(int hue)
{
	float val = 1.0f;

	int arr[3];
	arr[0] = 43;
	arr[1] = 128;
	arr[2] = 213;

	for (int i = 0; i < 3; i++) {
		int value = arr[i];

		if (hue > value - 16 && hue <= value) {
			val = float(value - hue);
			val *= (1.0f / 16);
			val *= (60.0f / 100);
			val += (40.0f / 100);
		} else if (hue > value && hue <= value + 16) {
			val = float(hue - value);
			val *= (1.0f / 16);
			val *= (60.0f / 100);
			val += (40.0f / 100);
		}
	}
	return(val);
}

extern bool GameInFocus;

// FUNCTION: GAMEMD 0x006211D0
// OwnerDraw::PrintTextFixedLength
int __fastcall OwnerDraw::PrintTextFixedLength(unsigned color, BitFont * font, Rect const & rect, wchar_t const * text, int length, int x_alignment, int y_alignment, Surface * surface, int reveal)
{
	if (!GameInFocus) {
		return 0;
	}
	if (surface == NULL) {
		surface = AlternateSurface;
	}
	int pixel = DSurface::Build_Hicolor_Pixel(GetRValue(color), GetGValue(color), GetBValue(color));
	int x = rect.X;
	int y = rect.Y;
	int width = rect.Width;
	int height = rect.Height;
	if (font == NULL) {
		font = BitFont::Instance;
	}
	int tw;
	int th;
	font->GetTextDimension(text, &tw, &th, width);
	if (x_alignment == TEXT_ALIGN_CENTER) {
		x += (width - tw + 1) / 2;
	} else if (x_alignment == TEXT_ALIGN_CENTER_ON_START) {
		x += -((tw + 1) / 2);
	} else if (x_alignment == TEXT_ALIGN_BEFORE_START) {
		x += -1 - tw;
	} else if (x_alignment == TEXT_ALIGN_END) {
		x += width - tw - 1;
	}
	if (y_alignment == TEXT_ALIGN_CENTER) {
		y += (height - th + 1) / 2;
	} else if (y_alignment == TEXT_ALIGN_CENTER_ON_START) {
		y += -((th + 1) / 2);
	} else if (y_alignment == TEXT_ALIGN_BEFORE_START) {
		y += -1 - th;
	}
	LTRBStruct bounds;
	bounds.Left = rect.X;
	bounds.Top = rect.Y;
	bounds.Right = rect.X + width;
	bounds.Bottom = rect.Y + height;
	font->SetClipMode(true);
	font->SetBounds(&bounds);
	font->SetColor(pixel);
	return BitText::Instance->Print(font, surface, text, x, y, length, reveal) - x;
}

// FUNCTION: GAMEMD 0x006213A0
void OwnerDraw::Draw_Item(LPDRAWITEMSTRUCT drawit)
{
	if (VisibleSurface != NULL && AlternateSurface != NULL) {
		RECT rect1;
		Get_Display_Rect(drawit->hwndItem, &rect1);
		RECT rect2;
		GetClientRect(drawit->hwndItem, &rect2);

		if (GetWindowLong(drawit->hwndItem, GWL_STYLE) & WS_BORDER) {
			int x = GetSystemMetrics(SM_CXBORDER);
			int y = GetSystemMetrics(SM_CYBORDER);
			rect1.left += x;
			rect1.right -= x;
			rect1.top += y;
			rect1.bottom -= y;
		}

		if (drawit->CtlType == ODT_BUTTON) {
			WinData * data = NULL;
			HWND window = drawit->hwndItem;
			HWND key = window;
			if (Dialogs.getPointer(key, &data) && data != NULL) {
				data->DrawItem.itemState = drawit->itemState;
				InvalidateRect(window, &drawit->rcItem, FALSE);
				UpdateWindow(window);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006214B0
void __fastcall OwnerDraw::ODDrawDimmedBackground(Rect const & rect, HWND hWnd, int alpha)
{
	OwnerDraw::WinData * winData = NULL;
	OwnerDraw::WinData * parentWinData = NULL;

	OwnerDraw::Dialogs.getPointer(hWnd, &winData);

	RECT rcClient;
	GetClientRect(hWnd, &rcClient);

	RECT dispChild;
	Get_Display_Rect(hWnd, &dispChild);

	Surface * surface = winData->cachedSurface;
	if (!surface) {
		surface = new BSurface(rcClient.right + 1, rcClient.bottom + 1, 2);
		winData->cachedSurface = surface;
		OwnerDraw::CachedSurfaceCount++;

		Rect dstFull(0, 0, rcClient.right + 1, rcClient.bottom + 1);

		HWND parent = GetParent(hWnd);
		OwnerDraw::Dialogs.getPointer(parent, &parentWinData);

		Surface * parentSurf = parentWinData->cachedSurface;
		if (parentSurf) {
			RECT dispParent;
			Get_Display_Rect(parent, &dispParent);

			Rect srcRel;
			srcRel.X = dispChild.left - dispParent.left;
			srcRel.Y = dispChild.top - dispParent.top;
			srcRel.Width = dispChild.right - dispChild.left + 1;
			srcRel.Height = dispChild.bottom - dispChild.top + 1;

			surface->Blit_From(dstFull, *parentSurf, srcRel, false, true);
		} else {
			Surface * srcSurf = VisibleSurface;

			Rect srcAbs;
			srcAbs.X = dispChild.left;
			srcAbs.Y = dispChild.top;
			srcAbs.Width = dispChild.right - dispChild.left + 1;
			srcAbs.Height = dispChild.bottom - dispChild.top + 1;
			if (srcSurf) {
				surface->Blit_From(dstFull, *srcSurf, srcAbs, false, true);
			}
		}

		unsigned short * surfptr = (unsigned short *)surface->Lock();
		if (surfptr) {
			for (int i = 0; i < surface->Get_Width() * surface->Get_Height(); ++i) {
				surfptr[i] = OD_Blend_Color(surfptr[i], 0, alpha);
			}
			surface->Unlock();
		}
	}

	Rect src;
	src.X = rect.X;
	src.Y = rect.Y;
	src.Width = rect.Width;
	src.Height = rect.Height;
	src.X -= dispChild.left;
	src.Y -= dispChild.top;

	AlternateSurface->Blit_From(rect, *surface, src, false, true);
}

// FUNCTION: GAMEMD 0x006217E0
void __fastcall OwnerDraw::ODDrawGradientRect(Rect const & rect, Surface & surface, int color, int amount)
{
	int fade = 1;
	int run = (rect.Width * amount) >> 16;

	if (run < 0) return;
	if (run == 0) run = 1;

	unsigned short * surfptr = (unsigned short *)surface.Lock();
	if (!surfptr) return;

	for (int row = 0; row < rect.Height; row++) {
		int idx = rect.X + (rect.Y + row) * (surface.Stride() / 2);

		int q_div4 = rect.Height / 4;
		if (row == (q_div4 * 3)) {
			fade = 1;
		}
		if (row == q_div4) {
			fade = 0;
		}

		if (run > 0) {
			unsigned short * pixptr = &surfptr[idx];
			for (int i = 0; i < run; i++) {
				if (fade) {
					int alpha = (255 * (i + 1)) / rect.Width;
					*pixptr = OD_Blend_Color(*pixptr, color, alpha);
				} else {
					*pixptr = color;
				}
				pixptr++;
			}
		}
	}

	surface.Unlock();
}

// FUNCTION: GAMEMD 0x006219D0
void __fastcall ODDrawBevelDarken(Rect const &rect, Surface &surface, int xpos, int ypos)
{
	unsigned short *surfptr = (unsigned short *)surface.Lock();

	if (surfptr != NULL) {
		int stride = surface.Stride() / 2;
		int y;

		for (y = rect.Y; y < rect.Y + rect.Height; ++y) {
			int index = y * stride + rect.X;

			for (int x = rect.X; x < rect.X + xpos; ++x) {
				unsigned short px = surfptr[index];

				surfptr[index] = ((px >> 1) & ((ODRComponentMask >> 1) & (unsigned int)ODRComponentMask)) |
				                 ((px >> 1) & ((ODGComponentMask >> 1) & ODGComponentMask)) |
				                 ((px >> 1) & (ODBComponentMask >> 1));

				index++;
			}
		}

		for (y = rect.Y; y < rect.Y + ypos; ++y) {
			int index = y * stride + rect.X + xpos;

			for (int x = rect.X + xpos; x < rect.Width + rect.X; ++x) {
				unsigned short px = surfptr[index];

				surfptr[index] = ((px >> 1) & ((ODRComponentMask >> 1) & (unsigned int)ODRComponentMask)) |
				                 ((px >> 1) & ((ODGComponentMask >> 1) & ODGComponentMask)) |
				                 ((px >> 1) & (ODBComponentMask >> 1));

				index++;
			}
		}

		surface.Unlock();
	}
}

// FUNCTION: GAMEMD 0x00621B80
void __fastcall ODFillRectTrans(Rect * rect, Surface * surface, unsigned short color, int alpha)
{
	unsigned short * pixels = (unsigned short *)surface->Lock();
	if (pixels) {
		int stride = surface->Stride() / 2;
		for (int y = rect->Y; y < rect->Y + rect->Height; ++y) {
			int index = y * stride + rect->X;
			for (int x = rect->X; x < rect->X + rect->Width; ++x) {
				pixels[index] = OD_Blend_Color(pixels[index], color, alpha);
				++index;
			}
		}
		surface->Unlock();
	}
}

// FUNCTION: GAMEMD 0x00621D30
void ODDrawBitsStrand(Rect const & rect, Surface & surface)
{
	unsigned char paldata[768];
	Surface *img = SurfaceCache.GetSurface("bits_i.pcx", paldata);
	Surface *mask = SurfaceCache.GetSurface("bits_a.pcx", NULL);
	int index = 0;
	SurfaceCacheConvertPalette(paldata);
	Rect work = rect;
	int rnd;

	for (int x = 0; x < rect.Width; x += 10) {
		rnd = rand() % 8;
		work.Set(rect.X+x, rect.Y+1, 10, 12);
		SurfaceCache.DrawMasked(work, surface, *img, *mask, paldata, 0, 10 * rnd, 0);

		rnd = rand() % 8;
		work.Set(rect.X+x, rect.Y+rect.Height-16, 10, 12);
		SurfaceCache.DrawMasked(work, surface, *img, *mask, paldata, 0, 10 * rnd, 0);

		index++;

		if ((index % 6) == 0) {
			x += 10;
		}
	}
}

class ConvertClass;
namespace OwnerDraw { void Draw_Dialog_Back(HWND window); }
extern SHPStruct * PopupBackdropShape;
extern SHPStruct * AlliedPopupBackdropShape;
extern SHPStruct * SovietPopupBackdropShape;
extern SHPStruct * YuriPopupBackdropShape;
void __fastcall Draw_Sidebar_Art(Surface * surface, Rect const * rect, bool command_bar_open);
bool Is_Interface_Art_Loaded(void);
void __fastcall Draw_Interface_Frame(Surface * surface, Rect const * rect, bool hide_button);
void __fastcall Draw_Dialog_Backdrop(Surface * surface, Rect const * area, ConvertClass * convert, SHPStruct * shape800, SHPStruct * shape);
void __fastcall Draw_Side_Panel_Top(Surface * surface, Rect const * rect);
void __fastcall Draw_Side_Panel_Button(Surface * surface, Rect const * rect);
void __fastcall Draw_Side_Score_Screen_Transition(Surface * surface, Rect const * rect);
ConvertClass * Get_Dialog_Converter(void);
ConvertClass * Get_Dialog_Y_Converter(void);
ConvertClass * Get_Dialog_N_Converter(void);

// FUNCTION: GAMEMD 0x00621E90
void __fastcall OwnerDraw::Draw_Dialog_Back(HWND window)
{
	WinData * entry = Find_Data(window);
	if (entry == NULL) {
		return;
	}
	RECT rcClient;
	GetClientRect(window, &rcClient);

	RECT rcDisp;
	Get_Display_Rect(window, &rcDisp);

	Rect rFull;
	rFull.Set(rcDisp.left, rcDisp.top, rcDisp.right - rcDisp.left, rcDisp.bottom - rcDisp.top);
	if (rFull.Width <= rcClient.right) {
		rFull.Width = rcClient.right;
	}
	if (rFull.Height <= rcClient.bottom) {
		rFull.Height = rcClient.bottom;
	}

	if (entry->paintDisabled == 0) {
		Surface * surf = entry->cachedSurface;
		if (!surf) {
			surf = new BSurface(rcClient.right, rcClient.bottom, 2);
			entry->cachedSurface = surf;
			OwnerDraw::CachedSurfaceCount++;
		}

		int mode = entry->LayoutBand;
		if (mode == DIALOG_BAND_MENU) {
			if (Session.Is_In_Game()) {
				Draw_Sidebar_Art(surf, &rFull, false);
			} else if (Is_Interface_Art_Loaded()) {
				Draw_Interface_Frame(surf, &rFull, !entry->IsWaiting);

				ConvertClass *a = Control_Drawer(window);
				SHPStruct *b = Get_Dialog_Background(window);
				Draw_Dialog_Backdrop(surf, &rFull, a, b, Get_Dialog_Background_Ex(window));

				if (entry->HasTopPanelAnimation) {
					Draw_Side_Panel_Top(surf, &rFull);
				}
				if (entry->HasButtonAnimation) {
					Draw_Side_Panel_Button(surf, &rFull);
				}
				if (Get_Main_Screen_Animation_Flag(window)) {
					Draw_Side_Score_Screen_Transition(surf, &rFull);
				}
			}
		} else if (mode == DIALOG_BAND_POPUP) {
			Rect dst = rFull;
			dst.X = 0;
			dst.Y = 0;
			surf->Blit_From(dst, *AlternateSurface, rFull, false, true);

			SHPStruct * shape;
			ConvertClass * palette;
			if (Session.Is_In_Game()) {
				int theme = Scen->PlayerSideIndex;
				if (theme == SIDE_GDI) {
					shape = AlliedPopupBackdropShape;
					palette = Get_Dialog_Converter();
				} else if (theme == SIDE_NOD) {
					shape = SovietPopupBackdropShape;
					palette = Get_Dialog_Converter();
				} else {
					shape = YuriPopupBackdropShape;
					palette = Get_Dialog_Y_Converter();
				}
			} else {
				shape = PopupBackdropShape;
				palette = Get_Dialog_N_Converter();
			}
			Point2D position(0, 0);
			if (palette && shape) {
				Draw_Shape(*surf, *palette, (ShapeSet const *)shape, 0, position, dst, SHAPE_WIN_REL);
			}
		} else {
			Surface * back = SurfaceCache.GetSurface(DBAK6440_PCX_Filename, NULL);

			Rect dst = rFull;
			Rect src = rFull;
			dst.X -= rcDisp.left;
			dst.Y -= rcDisp.top;

			int width = back->Get_Width();
			int height = back->Get_Height();
			if (VideoModeWidth > width) {
				src.X += (VideoModeWidth - width) / -2;
			}
			if (VideoModeHeight > height) {
				src.Y += (VideoModeHeight - height) / -2;
			}
			surf->Blit_From(dst, *back, src, false, true);
		}

		if (surf) {
			Rect srcOnXs = rFull;
			srcOnXs.X -= rcDisp.left;
			srcOnXs.Y -= rcDisp.top;
			AlternateSurface->Blit_From(rFull, *surf, srcOnXs, false, true);
		}
	}
}

// FUNCTION: GAMEMD 0x006223C0
void On_WM_NCDESTROY(HWND window)
{
	OwnerDraw::WinData * data;
	if (OwnerDraw::Dialogs.getPointer(window, &data)) {
		if (data != NULL && data->cachedSurface != NULL) {
			delete data->cachedSurface;
			data->cachedSurface = NULL;
			OwnerDraw::CachedSurfaceCount--;
		}
	}
}

// FUNCTION: GAMEMD 0x00622440
int WINAPI ODUpdateWindowRect(HWND window, RECT *rect)
{
	InvalidateRect(window, rect, FALSE);
	UpdateWindow(window);
	return(1);
}

// FUNCTION: GAMEMD 0x00622470
BOOL CALLBACK ODAddWindowToList(HWND window, ArrayList<HWND> * list)
{
	if (list != NULL) {
		list->addTail(window);
	}
	return(TRUE);
}

// FUNCTION: GAMEMD 0x006225E0
int OwnerDraw::Capture_Mouse(void)
{
	if (MouseCursor != NULL) {
		if (MouseCursor->Is_Captured() == true) {
			MouseCursor->Release_Mouse();
		}
	}
	_mouse_counter++;
	return(_mouse_counter);
}

// FUNCTION: GAMEMD 0x00622610
int OwnerDraw::Release_Mouse(void)
{
	if (_mouse_counter > 0) {
		_mouse_counter--;
	}
	if (_mouse_counter == 0) {
		if (MouseCursor != NULL) {
			if (!MouseCursor->Is_Captured()) {
				MouseCursor->Capture_Mouse();
			}
		}
	}
	return(_mouse_counter);
}

void __fastcall Add_Modeless_Dialog(HWND dialog);

// FUNCTION: GAMEMD 0x00622650
HWND __fastcall OwnerDraw::Begin_Dialog(int resource, DLGPROC proc, int param)
{
	LPCDLGTEMPLATE templ = (LPCDLGTEMPLATE)Fetch_Resource((LPCSTR)(int)MAKEINTRESOURCE(resource), RT_DIALOG);
	if (templ == NULL) {
		return NULL;
	}

	int index = g_DialogCount;
	g_Dialogs[index].handle = NULL;
	g_Dialogs[index].id = 0;
	g_DialogCount++;

	struct {
		unsigned short id;
		int param;
	} init;
	init.id = (unsigned short)resource;
	init.param = param;

	HWND dialog = CreateDialogIndirectParam(ProgramInstance, templ, MainWindow, proc, (LPARAM)&init);
	if (dialog == NULL) {
		g_DialogCount--;
		return NULL;
	}

	g_Dialogs[index].handle = dialog;
	g_Dialogs[index].id = (int)MAKEINTRESOURCE(resource);

	Add_Modeless_Dialog(dialog);

	g_TopWindow = dialog;
	g_TopWindowID = (int)MAKEINTRESOURCE(resource);
	return dialog;
}

// FUNCTION: GAMEMD 0x00622720
void __fastcall OwnerDraw::End_Dialog(HWND window)
{
	Keyboard->Clear();
	Play_Dialog_Move_Out(window);
	DestroyWindow(window);

	for (int index = 0; index < g_DialogCount; index++) {
		if (g_Dialogs[index].handle == window) {
			memmove(&g_Dialogs[index], &g_Dialogs[index + 1], sizeof(WSDialogStruct) * (g_DialogCount - (index + 1)));

			g_Dialogs[g_DialogCount - 1].handle = NULL;
			g_Dialogs[g_DialogCount - 1].id = 0;

			--g_DialogCount;

			if (g_DialogCount > 0) {
				g_TopWindow = g_Dialogs[g_DialogCount - 1].handle;
				g_TopWindowID = g_Dialogs[g_DialogCount - 1].id;

				SetForegroundWindow(g_TopWindow);
				SetFocus(g_TopWindow);
			} else {
				g_TopWindow = NULL;
				g_TopWindowID = 0;

				SetForegroundWindow(MainWindow);
				SetFocus(MainWindow);
			}
			break;
		}
	}
}

// FUNCTION: GAMEMD 0x00622800
void OwnerDraw::Display_Dialog(HWND window)
{
	ShowWindow(window, SW_SHOWNORMAL);
	SetForegroundWindow(window);
	Keyboard->Clear();
}

namespace OwnerDraw {
BOOL CALLBACK SetUserData2(HWND window, LPARAM lparam);
BOOL CALLBACK InitializeCtrl(HWND window, LPARAM lparam);
BOOL CALLBACK ReplaceEditWithListboxProc(HWND edit, LPARAM lparam);
void __fastcall LoadNotInGameResources(HWND dialog);
}
void __fastcall Resize_Dialogs(HWND window);
void __fastcall Center_Window_Within_Window(HWND window);
extern const int LowResWidth;

extern const int LowResHeight;
namespace OwnerDraw { void __fastcall Show_Dialog(HWND window, int type); }

// FUNCTION: GAMEMD 0x00622820
// OwnerDraw::Show_Dialog
void __fastcall OwnerDraw::Show_Dialog(HWND window, int type)
{
	OwnerDraw::Subclass_Dialog(window, 0);
	Resize_Dialogs(window);
	OwnerDraw::SetDialogID(window, type);
	if (!Session.Is_In_Game()) {
		OwnerDraw::LoadNotInGameResources(window);
	}
	OwnerDraw::UpdateTopPanelAnimationFlag(window);
	OwnerDraw::UpdateButtonAnimationFlag(window);
	OwnerDraw::UpdateMainScreenAnimationFlag(window);
	OwnerDraw::UpdateScoreAnimationFlag(window);
	Init_Compact_Dialog_Controls(window);
	if (OwnerDraw::Classify_Menu_Dialog(window)) {
		int const layout[2] = { LowResWidth, LowResHeight };
		OwnerDraw::UpdateControlPosition(window, (LPARAM)layout);
	} else {
		OwnerDraw::Classify_Popup_Dialog(window);
	}
	Classify_Layout_Bands(window);
	Init_Control_Animations(window);
	Center_Window_Within_Window(window);
}


namespace OwnerDraw { int __fastcall Default_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam); }

// FUNCTION: GAMEMD 0x00622B50
int __fastcall OwnerDraw::Default_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message) {
		case WM_DESTROY:
			Remove_Modeless_Dialog(window);
			--_dialog_count;
			SetFocus(MainWindow);
			return 0;

		case WM_DRAWITEM:
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
			return 1;

		case WM_PAINT: {
			OwnerDraw::WinData *data = Get_Data(window);
			if (data != NULL) {
				if (data->skipDraw) {
					ValidateRect(window, NULL);
					return 1;
				}
				OwnerDraw::Draw_Dialog_Back(window);
				Slide_Pending_Dialog(window);
				ValidateRect(window, NULL);
			}
			return 0;
		}

		case WM_ERASEBKGND:
			return 1;

		case WM_INITDIALOG:
			++_dialog_count;
			if (lparam != 0) {
				OwnerDraw::Show_Dialog(window, *(unsigned short *)lparam);
			} else {
				OwnerDraw::Show_Dialog(window, 0);
			}
			SetFocus(window);
			return 0;

		case WM_CTLCOLORMSGBOX:
		case WM_CTLCOLOREDIT:
		case WM_CTLCOLORLISTBOX:
		case WM_CTLCOLORBTN:
		case WM_CTLCOLORDLG:
		case WM_CTLCOLORSCROLLBAR:
		case WM_CTLCOLORSTATIC:
			return (int)GetStockObject(BLACK_BRUSH);

		case WM_NCHITTEST: {
			HWND tip = GetDlgItem(window, IDC_TOOLTIP_TEXT);
			if (tip != NULL) {
				int x = LOWORD(lparam);
				int y = HIWORD(lparam);
				RECT rect;
				GetWindowRect(window, &rect);
				POINT pt;
				pt.x = x - rect.left;
				pt.y = y - rect.top;
				WideWstring text;
				HWND child = ChildWindowFromPointEx(window, pt, CWP_SKIPINVISIBLE);
				if (child != NULL) {
					text = Get_Item_Tip_Text_At(window, child, x, y);
					if (!wcscmp(text.get(), L"")) {
						text = Get_Control_Tip_Text(window, child);
						if (!wcscmp(text.get(), L"")) {
							text = Control_Tooltip(window, child);
						}
					}
				}
				SendMessage(tip, OD_SETTEXTW, 0, (LPARAM)text.text());
			}
			return 0;
		}

		case OD_SUBCLASSED:
			SendMessage(window, OD_SETTOP, (WPARAM)window, 1);
			return 0;

		case OD_MOVEINDONE:
			Start_Text_Reveals(window);
			return 0;
	}
	return 0;
}

namespace OwnerDraw { bool Dialog_Message_Handler(void); }

// FUNCTION: GAMEMD 0x00623120
// OwnerDraw::Dialog_Message_Handler
bool OwnerDraw::Dialog_Message_Handler(void)
{
	Windows_Message_Handler();
	if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH || Session.NetOpen || Session.Suspended) {
		Call_Back();
		return false;
	}
	if (!Main_Loop_Flag() && Main_Loop()) {
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00623170
int OwnerDraw::Move_Dialog(HWND window, int x, int y)
{
	int xpos;
	int ypos;

	RECT rect1;
	rect1.left = 0;
	rect1.top = 0;
	rect1.right = VideoModeWidth;
	rect1.bottom = VideoModeHeight;

	ClientToScreen(MainWindow, (LPPOINT)&rect1);
	ClientToScreen(MainWindow, (LPPOINT)&rect1.right);

	RECT rect2;
	GetWindowRect(window, &rect2);

	rect2.right -= rect2.left;
	rect2.bottom -= rect2.top;

	if (x == -1) {
		xpos = rect2.left - rect1.left;
	} else {
		xpos = x;
	}
	rect2.left = xpos;

	if (y == -1) {
		ypos = rect2.top - rect1.top;
	} else {
		ypos = y;
	}
	rect2.top = ypos;

	return(MoveWindow(window, rect2.left, rect2.top, rect2.right, rect2.bottom, FALSE));
}

namespace OwnerDraw { int __fastcall Default_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam); }

// FUNCTION: GAMEMD 0x00623230
HWND OwnerDraw::Custom_Message_Box(wchar_t const * btn1txt, wchar_t const * btn2txt, bool * cancelled)
{
	HWND dlg = OwnerDraw::Begin_Dialog(IDD_MSGBOX_1, (DLGPROC)Custom_Message_Box_Proc, 0);
	if (dlg != NULL) {
		SetWindowLong(dlg, 8, (LONG)cancelled);
		HWND label = GetDlgItem(dlg, IDC_MSGBOX_TEXT);
		SendMessage(label, OD_SETTEXTW, 0, (LPARAM)btn1txt);
		if (btn2txt) {
			HWND handle = GetDlgItem(dlg, IDC_CANCEL);
			SendMessage(handle, OD_SETTEXTW, 0, (LPARAM)btn2txt);
			EnableWindow(handle, TRUE);
			ShowWindow(handle, SW_SHOW);
		}
	}
	return dlg;
}

// FUNCTION: GAMEMD 0x006232B0
LRESULT CALLBACK Custom_Message_Box_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	LRESULT res = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (res == 0) {
		if (message == WM_COMMAND && wparam == IDC_CANCEL) {
			bool * cancelled = (bool *)GetWindowLong(window, DWL_USER);
			if (cancelled) {
				Keyboard->Put(KN_ESC);
				*cancelled = true;
			}
		}
		return 0;
	}
	return res;
}

// FUNCTION: GAMEMD 0x00623310
void OwnerDraw::Set_Custom_Message_Box_Text(HWND window, wchar_t const * text)
{
	HWND label = GetDlgItem(window, IDC_MSGBOX_TEXT);
	SendMessage(label, OD_SETTEXTW, 0, (LPARAM)text);
	UpdateWindow(window);
}

// FUNCTION: GAMEMD 0x00623340
OwnerDraw::WinData::WinData(void)
{
	memset(this, 0, sizeof(*this));
	ControlType = CONTROL_OTHER;
	Font = BitFont::Instance;
	editText = new WideWstring();
	caretIndex = 0;
	StaticLoopMovie = 0;
	StaticSoundIndex = VOC_NONE;
}

// FUNCTION: GAMEMD 0x006233A0
OwnerDraw::WinData::~WinData(void)
{
	Set_Text((wchar_t const *)NULL);
	while (nodes != NULL) {
		WinNode *node = nodes;
		Remove_Node(node);
	}
	delete editText;
}

// FUNCTION: GAMEMD 0x00623420
OwnerDraw::WinNode * OwnerDraw::WinData::Add_Node(int length)
{
	WinNode * node = (WinNode *)operator new(sizeof(WinNode) + (length + 1) * sizeof(wchar_t));
	if (node != NULL) {
		node->text = (wchar_t *)(node + 1);
		node->next = nodes;
		node->id = 0;
		nodes = node;
	}
	return node;
}

// FUNCTION: GAMEMD 0x00623460
void OwnerDraw::WinData::Remove_Node(WinNode * node)
{
	WinNode * prev = NULL;
	WinNode * cur = nodes;
	while (cur != NULL) {
		if (node == cur) {
			break;
		}
		prev = cur;
		cur = cur->next;
	}
	if (cur != NULL) {
		if (prev != NULL) {
			WinNode * next = cur->next;
			prev->next = next;
		} else {
			WinNode * next = cur->next;
			nodes = next;
		}
		delete cur;
	}
}

// FUNCTION: GAMEMD 0x006234B0
void OwnerDraw::WinData::Copy_Nodes(WinNode const * source)
{
	while (nodes != NULL) {
		Remove_Node(nodes);
	}
	while (source != NULL) {
		WinNode * node = Add_Node(wcslen(source->text));
		node->data = source->data;
		node->id = source->id;
		wcscpy(node->text, source->text);
		source = source->next;
	}
}

// FUNCTION: GAMEMD 0x00623560
void OwnerDraw::WinData::Set_Text(wchar_t const * str)
{
	if (text != NULL) {
		operator delete(text);
		text = NULL;
	}
	if (str != NULL && *str != 0) {
		text = (wchar_t *)operator new((wcslen(str) + 1) * sizeof(wchar_t));
		wcscpy(text, str);
	}
}

// FUNCTION: GAMEMD 0x006235B0
void OwnerDraw::WinData::Set_Text(char const * str)
{
	if (text != NULL) {
		operator delete(text);
		text = NULL;
	}
	if (str != NULL && *str != 0) {
		text = new wchar_t[strlen(str) + 1];
		swprintf(text, L"%hs", str);
	}
}

// FUNCTION: GAMEMD 0x00623610
OwnerDraw::WinData & OwnerDraw::WinData::operator=(WinData const & that)
{
	WinNode * old_nodes = nodes;
	wchar_t * old_text = text;
	WideWstring * old_edit = editText;
	if (this == &that) {
		return *this;
	}
	memcpy(this, &that, sizeof(*this));
	text = old_text;
	editText = old_edit;
	nodes = old_nodes;
	Set_Text(that.text);
	Copy_Nodes(that.nodes);
	return *this;
}

// FUNCTION: GAMEMD 0x00623730
OwnerDraw::WinData::WinData(WinData const & that)
{
	WinNode * old_nodes = nodes;
	wchar_t * old_text = text;
	WideWstring * old_edit = editText;
	memcpy(this, &that, sizeof(*this));
	editText = old_edit;
	text = old_text;
	nodes = old_nodes;
	Set_Text(that.text);
	Copy_Nodes(that.nodes);
}

// FUNCTION: GAMEMD 0x00623840
int __fastcall Clear_ComboBox(HWND list)
{
	int count = SendMessage(list, CB_GETCOUNT, 0, 0);
	while (count--) {
		SendMessage(list, CB_DELETESTRING, count, 0);
	}
	return 0;
}

int CALLBACK Prompt_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
namespace OwnerDraw { int __fastcall Default_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam); }

namespace OwnerDraw {
extern wchar_t IMECompositionString[];
extern int IMECompositionStringLength;
extern int IMECompositionCursorPos;
extern int IMEComposing;
}
extern int EditCaretHidden;

template<class T>
inline T Edit_Text_Maximum(T a, T b)
{
	return a < b ? b : a;
}

// FUNCTION: GAMEMD 0x00623880
void __fastcall Draw_Edit_Text(
	Surface *surface, Rect *rect, wchar_t *text, int caret,
	BitFont *font, unsigned int color, int *scroll, int ime,
	int password, int frame, int reveal)
{
	wchar_t buffer[0x800];
	int caret_x = -1;
	int composition_length = 0;
	int composing = 0;
	if (text == NULL) {
		text = L"";
	}
	int text_length = wcslen(text);
	if (caret < 0 || caret > text_length) {
		caret = 0;
	}
	if (ime) {
		OwnerDraw::UpdateIMECompositionString();
		composition_length = OwnerDraw::IMECompositionStringLength;
		composing = OwnerDraw::IMEComposing;
	}
	buffer[0] = 0;
	wcsncpy(buffer, text, ARRAY_SIZE(buffer));
	if (composition_length) {
		wcsncpy(&buffer[caret], OwnerDraw::IMECompositionString,
				ARRAY_SIZE(buffer) - caret);
		wcsncpy(&buffer[composition_length + caret], &text[caret],
				ARRAY_SIZE(buffer) - composition_length - caret);
	}
	buffer[ARRAY_SIZE(buffer) - 1] = 0;
	int length = wcslen(buffer);
	if (password && length > 0) {
		wchar_t *p = buffer;
		for (int i = length; i != 0; i--) {
			*p++ = '*';
		}
	}
	int cursor;
	if (composing || composition_length) {
		cursor = OwnerDraw::IMECompositionCursorPos + caret;
	} else {
		cursor = caret;
	}
	if (cursor < *scroll + 5) {
		if (cursor >= 5) {
			*scroll = cursor - 5;
		} else {
			*scroll = 0;
		}
	}
	while (*scroll < length) {
		if (font->Chars_In_Width(&buffer[*scroll],
							  rect->Width - 5, 0, 0) >= cursor - *scroll) {
			break;
		}
		(*scroll)++;
	}
	int before = caret - *scroll;
	int lead = Edit_Text_Maximum(before, 0);
	int composed = composition_length;
	if (before < 0) {
		before += composition_length;
		composed = Edit_Text_Maximum(before, 0);
	}
	int after = length - composition_length - caret;
	if (before < 0) {
		after += before;
	}
	if (after < 0) {
		after = 0;
	}
	text = &buffer[*scroll];
	if (frame) {
		Rect area(rect->X - 1, rect->Y - 1,
				  font->String_Pixel_Width(text, 0) + 5, rect->Height + 2);
		surface->Fill_Rect(area, 0);
	}
	if (lead) {
		int width = OwnerDraw::PrintTextFixedLength(
			color, font, *rect, text, lead, TEXT_ALIGN_START, TEXT_ALIGN_START, surface, reveal);
		rect->X += width;
		rect->Width -= width;
		if (rect->Width < 0) {
			rect->Width = 0;
		}
		text += lead;
	}
	if (composed) {
		cursor -= *scroll + lead;
		int rest;
		if (cursor < 0 || cursor > composed) {
			rest = -1;
		} else {
			rest = composed - cursor;
			composed -= rest;
		}
		if (composed > 0) {
			int width = OwnerDraw::PrintTextFixedLength(
				OwnerDraw::ImeCompositionTextColor, font, *rect,
				text, composed, TEXT_ALIGN_START, TEXT_ALIGN_START, surface, reveal);
			rect->X += width;
			rect->Width -= width;
			if (rect->Width < 0) {
				rect->Width = 0;
			}
			text += composed;
		}
		if (rest >= 0) {
			caret_x = rect->X;
			if (rest) {
				int width = OwnerDraw::PrintTextFixedLength(
					OwnerDraw::ImeCompositionTextColor, font, *rect,
					text, rest, TEXT_ALIGN_START, TEXT_ALIGN_START, surface, reveal);
				rect->X += width;
				rect->Width -= width;
				if (rect->Width < 0) {
					rect->Width = 0;
				}
				text += rest;
			}
		}
	} else {
		caret_x = rect->X;
	}
	if (after) {
		int width = OwnerDraw::PrintTextFixedLength(
			color, font, *rect, text, after, TEXT_ALIGN_START, TEXT_ALIGN_START, surface, reveal);
		rect->X += width;
		rect->Width -= width;
		if (rect->Width < 0) {
			rect->Width = 0;
		}
	}
	if (ime && caret_x > 0 && !EditCaretHidden) {
		ODDrawEdgeGlow(
			*surface, Point2D(caret_x, rect->Y),
			Point2D(caret_x, rect->Y + rect->Height - 2),
			OwnerDraw::CaretColor, 0xFF);
		ODDrawEdgeGlow(
			*surface, Point2D(caret_x + 1, rect->Y),
			Point2D(caret_x + 1, rect->Y + rect->Height - 2),
			OwnerDraw::CaretColor, 0xFF);
	}
	EditCaretHidden = 0;
}

// FUNCTION: GAMEMD 0x00623CD0
bool __fastcall Prompt_Dialog(wchar_t const * text)
{
	int result = -1;
	HWND dialog = OwnerDraw::Begin_Dialog(IDD_PROMPT, (DLGPROC)Prompt_Dialog_Proc, 0);
	if (dialog != NULL) {
		HWND item = GetDlgItem(dialog, IDC_MSGBOX_TEXT);
		SendMessage(item, OD_SETTEXTW, 0, (LPARAM)text);
		SetWindowLong(dialog, DWL_USER, (LONG)&result);
		ShowWindow(dialog, SW_SHOWNORMAL);
		SetForegroundWindow(dialog);
		Keyboard->Clear();
		while (result < 0) {
			Windows_Message_Handler();
			if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH && !Session.NetOpen && !Session.Suspended) {
				if (!Main_Loop_Flag() && Main_Loop()) {
					break;
				}
			}
		}
		OwnerDraw::End_Dialog(dialog);
	}
	return result == IDC_PROMPT_OK;
}

// FUNCTION: GAMEMD 0x00623DA0
int CALLBACK Prompt_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int handled = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (handled) {
		return handled;
	}
	int *result = (int *)GetWindowLong(window, DWL_USER);
	if (message == WM_COMMAND) {
		int id = LOWORD(wparam);
		if (id >= IDC_CANCEL && id <= IDC_PROMPT_OK) {
			*result = id;
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x00623E00
int __fastcall Clear_List_Box(HWND list)
{
	int count = SendMessage(list, LB_GETCOUNT, 0, 0);
	while (count--) {
		SendMessage(list, LB_DELETESTRING, count, 0);
	}
	return 0;
}

// FUNCTION: GAMEMD 0x00623E40
int __fastcall Get_Control_Text(HWND edit, Wstring * out)
{
	int length = SendMessage(edit, WM_GETTEXTLENGTH, 0, 0);
	if (length <= 0) {
		out->clear();
		return 0;
	}
	char * buffer = new char[length + 2];
	int result = SendMessage(edit, OD_GETTEXT, length + 1, (LPARAM)buffer);
	*out = buffer;
	delete[] buffer;
	return result;
}

// FUNCTION: GAMEMD 0x00623EA0
int __fastcall Get_Control_Wide_Text(HWND edit, WideWstring * out)
{
	int length = SendMessage(edit, WM_GETTEXTLENGTH, 0, 0);
	if (length <= 0) {
		out->clear();
		return 0;
	}
	wchar_t * buffer = new wchar_t[length + 2];
	int result = SendMessage(edit, OD_GETTEXTW, length + 1, (LPARAM)buffer);
	*out = buffer;
	delete[] buffer;
	return result;
}

// FUNCTION: GAMEMD 0x00623F00
int __fastcall Get_List_Item_Text(HWND list, int index, Wstring * out)
{
	int length = SendMessage(list, LB_GETTEXTLEN, index, 0);
	if (length <= 0) {
		out->clear();
	}
	char * buffer = new char[length + 2];
	int result = SendMessage(list, OD_GETITEMTEXT, index, (LPARAM)buffer);
	*out = buffer;
	delete[] buffer;
	return result;
}

// FUNCTION: GAMEMD 0x00623F60
int __fastcall Get_List_Item_Wide_Text(HWND list, int index, WideWstring * out)
{
	int length = SendMessage(list, LB_GETTEXTLEN, index, 0);
	if (length <= 0) {
		out->clear();
	}
	wchar_t * buffer = new wchar_t[length + 2];
	int result = SendMessage(list, OD_GETITEMTEXTW, index, (LPARAM)buffer);
	*out = buffer;
	delete[] buffer;
	return result;
}

// FUNCTION: GAMEMD 0x00623FC0
int __fastcall Get_Combo_Item_Text(HWND combo, int index, Wstring * out)
{
	int length = SendMessage(combo, CB_GETLBTEXTLEN, index, 0);
	if (length <= 0) {
		out->clear();
	}
	char * buffer = new char[length + 2];
	int result = SendMessage(combo, OD_COMBOGETTEXT, index, (LPARAM)buffer);
	*out = buffer;
	delete[] buffer;
	return result;
}

// FUNCTION: GAMEMD 0x00624020
int __fastcall Get_Combo_Item_Wide_Text(HWND combo, int index, WideWstring * out)
{
	int length = SendMessage(combo, CB_GETLBTEXTLEN, index, 0);
	if (length <= 0) {
		out->clear();
	}
	wchar_t * buffer = new wchar_t[length + 2];
	int result = SendMessage(combo, OD_COMBOGETTEXTW, index, (LPARAM)buffer);
	*out = buffer;
	delete[] buffer;
	return result;
}

// FUNCTION: GAMEMD 0x00624080
OwnerDraw::DialogControl::DialogControl(void)
{
}

// FUNCTION: GAMEMD 0x00624090
OwnerDraw::DialogControl::~DialogControl(void)
{
}

// FUNCTION: GAMEMD 0x006240A0
void CALLBACK Set_Dialog_Waiting_Proc(HWND dialog, int unused)
{
	OwnerDraw::WinData *data = Get_Data(dialog);
	if (data != NULL) {
		data->IsWaiting = true;
	}
}

// FUNCTION: GAMEMD 0x00624110
OwnerDraw::SimpleDialogControl::SimpleDialogControl(void)
	: Outcome(0), Closed(false)
{
}

// FUNCTION: GAMEMD 0x00624130
OwnerDraw::SimpleDialogControl::~SimpleDialogControl(void)
{
}

// FUNCTION: GAMEMD 0x00624140
void OwnerDraw::SimpleDialogControl::F1(HWND window, int value)
{
	Outcome = value;
	OwnerDraw::WinData *data = Get_Data(window);
	if (data != NULL) {
		data->IsWaiting = true;
	}
	Closed = true;
}

// FUNCTION: GAMEMD 0x006241C0
bool OwnerDraw::SimpleDialogControl::F2(void)
{
	return Closed;
}

// FUNCTION: GAMEMD 0x006241D0
int OwnerDraw::SimpleDialogControl::F3(void)
{
	return Outcome;
}

// FUNCTION: GAMEMD 0x006241E0
bool OwnerDraw::SimpleDialogControl::F4(void)
{
	return false;
}

void __fastcall Title_Screen_Restore(bool force);

// FUNCTION: GAMEMD 0x006241F0
int __fastcall Run_Dialog_Control(int resource, DLGPROC proc, OwnerDraw::DialogControl *control)
{
	HWND dialog = OwnerDraw::Begin_Dialog(resource, proc, (int)control);
	if (dialog == NULL) {
		control->F1(NULL, 0);
		return 0;
	}
	ShowWindow(dialog, SW_SHOWNORMAL);
	SetForegroundWindow(dialog);
	Keyboard->Clear();
	while (!control->F2() && !control->F4()) {
		Windows_Message_Handler();
		if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH || Session.NetOpen || Session.Suspended) {
			Call_Back();
		} else if (!Main_Loop_Flag() && Main_Loop()) {
			break;
		}
		Title_Screen_Restore(false);
	}
	OwnerDraw::End_Dialog(dialog);
	return control->F3();
}

// FUNCTION: GAMEMD 0x006242B0
bool __fastcall Has_Dimmed_Background(HWND control)
{
	HWND key = control;
	char name[128];
	GetClassName(control, name, sizeof(name));
	if (strcmp(name, WC_EDIT) == 0) {
		return true;
	}
	if (strcmp(name, "NewEdit") == 0) {
		return true;
	}
	if (strcmp(name, WC_LISTBOX) == 0) {
		OwnerDraw::WinData *data = NULL;
		if (OwnerDraw::Dialogs.getPointer(key, &data)) {
			return data->ControlType == CONTROL_EDIT;
		}
	}
	if (strcmp(name, WC_COMBOBOX) == 0) {
		return (GetWindowLong(key, GWL_STYLE) & CBS_DROPDOWNLIST) != CBS_DROPDOWNLIST;
	}
	return false;
}

// SYNTHETIC: GAMEMD 0x00624480
// ??_GWideWstring@@QAEPAXI@Z

// SYNTHETIC: GAMEMD 0x006244A0
// ??_GDialogControl@OwnerDraw@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x006244C0
// ??_GSimpleDialogControl@OwnerDraw@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x00624530
// ?add@?$Dictionary@PAUHWND__@@UWinData@OwnerDraw@@@@QAEDAAPAUHWND__@@AAUWinData@OwnerDraw@@@Z

// TEMPLATE: GAMEMD 0x00624760
// ?getPointer@?$Dictionary@PAUHWND__@@UWinData@OwnerDraw@@@@QAEDAAPAUHWND__@@PAPAUWinData@OwnerDraw@@@Z

// SYNTHETIC: GAMEMD 0x006247D0
// ??0CellData@OwnerDraw@@QAE@ABU01@@Z

// TEMPLATE: GAMEMD 0x00624810
// ?growVector@?$ArrayList@UCellData@OwnerDraw@@@@AAEDXZ

// TEMPLATE: GAMEMD 0x00624930
// ?getPointer@?$Dictionary@PAUHWND__@@P6GJPAU1@IIJ@Z@@QAEDAAPAUHWND__@@PAPAP6GJPAU2@IIJ@Z@Z

// TEMPLATE: GAMEMD 0x006249A0
// ?remove@?$Dictionary@PAUHWND__@@P6GJPAU1@IIJ@Z@@QAEDAAPAUHWND__@@AAP6GJPAU2@IIJ@Z@Z

// TEMPLATE: GAMEMD 0x00624BE0
// ?expand@?$Dictionary@PAUHWND__@@P6GJPAU1@IIJ@Z@@AAEXXZ

// TEMPLATE: GAMEMD 0x00624C80
// ?keyHash@?$Dictionary@PAUHWND__@@P6GJPAU1@IIJ@Z@@AAEIAAPAUHWND__@@@Z

// TEMPLATE: GAMEMD 0x00624CA0
// ?remove@?$Dictionary@PAUHWND__@@UWinData@OwnerDraw@@@@QAEDAAPAUHWND__@@AAUWinData@OwnerDraw@@@Z

// TEMPLATE: GAMEMD 0x00624FC0
// ?expand@?$Dictionary@PAUHWND__@@UWinData@OwnerDraw@@@@AAEXXZ

// TEMPLATE: GAMEMD 0x00625070
// ?keyHash@?$Dictionary@PAUHWND__@@UWinData@OwnerDraw@@@@AAEIAAPAUHWND__@@@Z

// TEMPLATE: GAMEMD 0x00625090
// ?remove@?$Dictionary@UCtrlMsgData@OwnerDraw@@_N@@QAEDAAUCtrlMsgData@OwnerDraw@@AA_N@Z

// TEMPLATE: GAMEMD 0x006252F0
// ?expand@?$Dictionary@UCtrlMsgData@OwnerDraw@@_N@@AAEXXZ

// TEMPLATE: GAMEMD 0x00625390
// ?keyHash@?$Dictionary@UCtrlMsgData@OwnerDraw@@_N@@AAEIAAUCtrlMsgData@OwnerDraw@@@Z

// TEMPLATE: GAMEMD 0x006253B0
// ?growVector@?$ArrayList@H@@AAEDXZ

// TEMPLATE: GAMEMD 0x00625440
// ?shrinkVector@?$ArrayList@H@@AAEDXZ

// TEMPLATE: GAMEMD 0x00625780
// ?shrink@?$Dictionary@PAUHWND__@@P6GJPAU1@IIJ@Z@@AAEXXZ

// TEMPLATE: GAMEMD 0x00625830
// ?shrink@?$Dictionary@PAUHWND__@@UWinData@OwnerDraw@@@@AAEXXZ

// SYNTHETIC: GAMEMD 0x006255F0
// ??0ColumnData@OwnerDraw@@QAE@AAU01@@Z

// TEMPLATE: GAMEMD 0x006258E0
// ?shrink@?$Dictionary@UCtrlMsgData@OwnerDraw@@_N@@AAEXXZ

// TEMPLATE: GAMEMD 0x00625990
// ?growVector@?$ArrayList@PAUHWND__@@@@AAEDXZ

// SYNTHETIC: GAMEMD 0x00625560
// ??_G?$DNode@PAUHWND__@@UWinData@OwnerDraw@@@@QAEPAXI@Z

// TEMPLATE: GAMEMD 0x006248A0
// ?shrinkVector@?$ArrayList@UCellData@OwnerDraw@@@@AAEDXZ

// SYNTHETIC: GAMEMD 0x00624460
// ??1CellData@OwnerDraw@@QAE@XZ

// TEMPLATE: GAMEMD 0x006244E0
// ?clear@?$ArrayList@UCellData@OwnerDraw@@@@QAEXXZ

// TEMPLATE: GAMEMD 0x006254D0
// ?shrinkVector@?$ArrayList@UColumnData@OwnerDraw@@@@AAEDXZ

// TEMPLATE: GAMEMD 0x00625A20
// ?growVector@?$ArrayList@UColumnData@OwnerDraw@@@@AAEDXZ

unsigned char DAT_00AC1BE0[192];
