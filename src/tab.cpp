// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "_surface.h"
#include "rect.h"
#include "geometry.h"
#include "tab.h"
#include "shapebtn.h"
#include <string.h>
#include <stdio.h>
#include "shapeset.h"
#include "tooltip.h"
#include "xmouse.h"
#include "draw.h"
#include "dsurface.h"
#include "_map.h"
#include "_rules.h"
#include "rules.h"
#include "voc.h"
#include "_convert.h"

#include <cmath>
#include "noticeid.hh"
#include "audattr.h"

// Button numbers of the command bar.
enum {
	BUTTON_COUNT = 25,
	BUTTON_COMMAND_FIRST = 0xD6,
	BUTTON_THUMB_OPEN = 0xF0,
	BUTTON_THUMB_CLOSED
};

extern bool Debug_Map;

// SYNTHETIC: GAMEMD 0x006CF990 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x006CF9B0 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x006CF9E0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x006CFA00 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x006CFA20 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x006CFA40 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x006CFA60 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x006CFA80 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x006CFAC0 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x006CFAF0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x006CFB20 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x006CFB50 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x006CFB60 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x006CFB80 SYMBOL
// _$E41

struct CommandBarStatics {
	static ShapeButtonClass Buttons[BUTTON_COUNT];
	static ShapeButtonClass ButtonA;
	static ShapeButtonClass ButtonB;
};

// SYNTHETIC: GAMEMD 0x006CFBA0 SYMBOL
// _$E115
// SYNTHETIC: GAMEMD 0x006CFBD0 SYMBOL
// _$E112
ShapeButtonClass CommandBarStatics::Buttons[BUTTON_COUNT];

// SYNTHETIC: GAMEMD 0x006CFC00 SYMBOL
// _$E120
// SYNTHETIC: GAMEMD 0x006CFC20 SYMBOL
// _$E118
ShapeButtonClass CommandBarStatics::ButtonA;

// SYNTHETIC: GAMEMD 0x006CFC40 SYMBOL
// _$E125
// SYNTHETIC: GAMEMD 0x006CFC60 SYMBOL
// _$E123
ShapeButtonClass CommandBarStatics::ButtonB;

void * CommandButtonShapes[BUTTON_COUNT];
bool CommandButtonShapeAllocated[BUTTON_COUNT];
extern char const * CommandNames[11];
int NoAdvancedCommand = -1;
int CommandButtonSlots[BUTTON_COUNT];

// FUNCTION: GAMEMD 0x006CFC80
void __fastcall Free_Button_Shape(int index)
{
	if (CommandButtonShapeAllocated[index]) {
		delete CommandButtonShapes[index];
		CommandButtonShapeAllocated[index] = false;
	}
	CommandButtonShapes[index] = NULL;
}

// FUNCTION: GAMEMD 0x006CFCC0
int __fastcall Command_From_Name(char const * name)
{
	for (int i = 0; i < ARRAY_SIZE(CommandNames); i++) {
		if (strcmp(CommandNames[i], name) == 0) {
			return i;
		}
	}
	return NoAdvancedCommand;
}

// FUNCTION: GAMEMD 0x006CFD20
void __fastcall Set_Command_Position(int button, int slot)
{
	CommandButtonSlots[button] = slot;
}

// FUNCTION: GAMEMD 0x006CFD30
int TabClass::Get_Command_Position(int button)
{
	return CommandButtonSlots[button];
}

// FUNCTION: GAMEMD 0x006CFD40
ShapeButtonClass * TabClass::Get_Button(int button)
{
	int slot = CommandButtonSlots[button];
	if (slot < 0 || slot >= BUTTON_COUNT) {
		return NULL;
	}
	ShapeButtonClass * result = &CommandBarStatics::Buttons[slot];
	return result;
}

extern Rect * CommandBarTileRect;
extern Rect * CommandBarThumbOpenRect;
extern Rect * CommandBarThumbClosedRect;
extern Rect * CommandBarRightCapRect;
class SHPStruct;
extern SHPStruct * CommandBarThumbShape;
int SlotPitch;
int SlotTop;
int ButtonRows;
int ButtonsLeft;
int Team01CommandIndex;
int Team03CommandIndex;

struct FileSystem {
	static void * __fastcall LoadWholeFileEx(char const * name, bool & allocated);
};


bool __fastcall Is_Sidebar_Art_Loaded(void);

// FUNCTION: GAMEMD 0x006CFD60
Rect TabClass::Get_Button_Rect(int button)
{
	Rect r = *CommandBarTileRect;
	return Rect(CommandButtonSlots[button] * SlotPitch + r.X, SlotTop, r.Width, r.Height);
}

// FUNCTION: GAMEMD 0x006CFDB0
void __fastcall Set_Command_Count(int count)
{
	ButtonRows = count;
	int x = CommandBarRightCapRect->X - CommandBarTileRect->Width * count;
	int limit = CommandBarThumbOpenRect->X + CommandBarThumbOpenRect->Width;
	if (x > limit) {
		ButtonsLeft = x;
	} else {
		ButtonsLeft = limit;
	}
}

// FUNCTION: GAMEMD 0x006CFDF0
bool __fastcall Is_Team_Command(int value)
{
	return value >= Team01CommandIndex && value <= Team03CommandIndex;
}

// FUNCTION: GAMEMD 0x006CFE10
int __fastcall Team_Number(int value)
{
	return value - Team01CommandIndex + 1;
}

int AttackMoveCommandIndex;
int BeaconCommandIndex;
int CheerCommandIndex;
int DeployCommandIndex;
int GuardCommandIndex;
int PlanningModeCommandIndex;
int StopCommandIndex;
int Team02CommandIndex;
int TypeSelectCommandIndex;

void __fastcall Planning_Set_Sink(INoticeSink * sink);

// FUNCTION: GAMEMD 0x006CFE20
TabClass::TabClass(void) :
	FlasherTimer(0),
	MoneyFlashTimer(0),
	ThumbActive(true),
	IsToRedraw(true),
	IsCommandBarDrawn(true)
{
	AttackMoveCommandIndex = Command_From_Name("AttackMove");
	BeaconCommandIndex = Command_From_Name("Beacon");
	CheerCommandIndex = Command_From_Name("Cheer");
	DeployCommandIndex = Command_From_Name("Deploy");
	GuardCommandIndex = Command_From_Name("Guard");
	PlanningModeCommandIndex = Command_From_Name("PlanningMode");
	StopCommandIndex = Command_From_Name("Stop");
	Team01CommandIndex = Command_From_Name("Team01");
	Team02CommandIndex = Command_From_Name("Team02");
	Team03CommandIndex = Command_From_Name("Team03");
	TypeSelectCommandIndex = Command_From_Name("TypeSelect");
	Planning_Set_Sink(this);
}

// FUNCTION: GAMEMD 0x006D0260
void TabClass::One_Time(void)
{
	BASECLASS::One_Time();
}

// FUNCTION: GAMEMD 0x006D0270
void TabClass::DisposeOfArt(void)
{
	BASECLASS::DisposeOfArt();
	for (int i = 0; i < BUTTON_COUNT; i++) {
		Free_Button_Shape(i);
	}
}

#include "scenario.h"
extern Rect * CommandBarRect;
int ButtonWidth;
int ButtonHeight;
int SlotGap;
void __cdecl Load_Button_Shapes(void);
void __cdecl Setup_Thumb_Buttons(void);

// FUNCTION: GAMEMD 0x006D02B0
void TabClass::Init_For_House(void)
{
	BASECLASS::Init_For_House();
	Load_Button_Shapes();

	ButtonWidth = ((ShapeSet const *)CommandButtonShapes[0])->Get_Width();
	ButtonHeight = ((ShapeSet const *)CommandButtonShapes[0])->Get_Height();

	Rect r = *CommandBarTileRect;
	ButtonsLeft = CommandBarRightCapRect->X - ButtonRows * r.Width;
	int side = Scen->PlayerSideIndex;
	int yoff;
	if (side == SIDE_GDI) {
		yoff = 0;
	} else if (side == SIDE_NOD) {
		yoff = 0;
	} else {
		yoff = 0;
	}
	SlotTop = CommandBarRect->Y + yoff;
	SlotGap = r.Width - ButtonWidth;
	SlotPitch = SlotGap + ButtonWidth;
	Credits.Current = 0;
}

// FUNCTION: GAMEMD 0x006D03A0
void TabClass::Init_IO(void)
{
	BASECLASS::Init_IO();

	if (!Debug_Map && Is_Sidebar_Art_Loaded()) {
		Setup_Command_Buttons();
		Setup_Thumb_Buttons();
	}
}

// FUNCTION: GAMEMD 0x006D04A0
void TabClass::Add_Command_Buttons(void)
{
	for (int p = (int)CommandBarStatics::Buttons; p < (int)(CommandBarStatics::Buttons + BUTTON_COUNT); p += sizeof(ShapeButtonClass)) {
		((ShapeButtonClass *)p)->Zap();
		Add_A_Button(*(ShapeButtonClass *)p);
	}
}

// FUNCTION: GAMEMD 0x006D04D0
void TabClass::Remove_Command_Buttons(void)
{
	for (int p = (int)CommandBarStatics::Buttons; p < (int)(CommandBarStatics::Buttons + BUTTON_COUNT); p += sizeof(ShapeButtonClass)) {
		Remove_A_Button(*(ShapeButtonClass *)p);
	}
}

#include "_tooltip.h"
#include "cctooltip.h"

void __fastcall SetToolTip(ShapeButtonClass * button, char const * text);

// FUNCTION: GAMEMD 0x006D04F0
bool TabClass::Activate(int control)
{
	bool ok = BASECLASS::Activate(control);
	if (ok) {
		if (IsSidebarActive) {
			if (ThumbActive) {
				Show_Buttons();
			} else {
				Show_Thumb_Button();
			}
		} else if (ThumbActive) {
			Hide_Buttons();
		} else {
			Hide_Thumb_Button();
		}
		Flag_To_Redraw(GS_REDRAW_ALL);
	}
	return ok;
}



extern Rect * CommandBarRect;
extern const int TabBarHeight;
extern int AttackMoveCommandIndex;
extern int BeaconCommandIndex;
extern int CheerCommandIndex;
extern int DeployCommandIndex;
extern int GuardCommandIndex;
extern int PlanningModeCommandIndex;
extern int StopCommandIndex;
extern int Team01CommandIndex;
extern int Team03CommandIndex;
extern int TypeSelectCommandIndex;

void Attack_Move_Command(void);
void Command_Beacon(void);
void All_To_Cheer_Command(void);
void Deploy_Command(void);
void Guard_Command(void);
void __fastcall Command_Planning_Mode_On(bool button);
void __fastcall Command_Planning_Mode_Off(bool button);
void Stop_Command(void);
int __fastcall Group_Count(int group);
void __fastcall Group_Assign(int group);
bool __fastcall Group_Is_All_Selected(int group);
void __fastcall Group_Reselect(int group);
void __fastcall Group_Select(int group);
void __fastcall Type_Select_Command(void);
void __fastcall Group_Clear(int group);

#include "session.h"
#include "toggletp.hh"

// FUNCTION: GAMEMD 0x006D0680
void TabClass::AI(KeyNumType & input, Point2D const & xy)
{
	if (MoneyFlashTimer == 1) {
		IsToRedraw = true;
		Flag_To_Redraw();
	}

	Rect area(CommandBarRect->X, CommandBarRect->Y, TacticalRect.Width, TabBarHeight - 2);
	if (area.Is_Point_Within(xy)) {
		Map.Override_Mouse_Shape(MOUSE_NORMAL, false);
	}

	int key = input;
	if (key >= (BUTTON_COMMAND_FIRST | KN_BUTTON) && key < ((BUTTON_COMMAND_FIRST + BUTTON_COUNT) | KN_BUTTON)) {
		int command = (key & ~KN_BUTTON) - BUTTON_COMMAND_FIRST;
		if (command == AttackMoveCommandIndex) {
			Attack_Move_Command();
		} else if (command == BeaconCommandIndex) {
			Command_Beacon();
		} else if (command == CheerCommandIndex) {
			All_To_Cheer_Command();
		} else if (command == DeployCommandIndex) {
			Deploy_Command();
		} else if (command == GuardCommandIndex) {
			Guard_Command();
		} else if (command == PlanningModeCommandIndex) {
			if (Get_Button(PlanningModeCommandIndex)->IsOn) {
				Command_Planning_Mode_On(true);
			} else {
				Command_Planning_Mode_Off(true);
			}
		} else if (command == StopCommandIndex) {
			Stop_Command();
		} else if (Is_Team_Command(command)) {
			int group = Team_Number(command);
			if (Group_Count(group) == 0) {
				Group_Assign(group);
			} else if (Group_Is_All_Selected(group)) {
				Group_Reselect(group);
			} else {
				Group_Select(group);
			}
		} else if (command == TypeSelectCommandIndex) {
			Type_Select_Command();
		}
	} else if (key == (KN_BUTTON | BUTTON_THUMB_OPEN)) {
		VocClass::PlayGlobal(Rule->GUICloseSound, 1.0f, AUDIO_PAN_CENTER);
		Close_Thumb();
	} else if (key == (KN_BUTTON | BUTTON_THUMB_CLOSED)) {
		if (!Session.MultiplayerObserver) {
			VocClass::PlayGlobal(Rule->GUIOpenSound, 1.0f, AUDIO_PAN_CENTER);
			Open_Thumb();
		}
	} else if (key >= (WWKEY_UNK_BIT | KN_BUTTON | BUTTON_COMMAND_FIRST) && key < (WWKEY_UNK_BIT | KN_BUTTON | (BUTTON_COMMAND_FIRST + BUTTON_COUNT))) {
		int command = (key & ~(WWKEY_UNK_BIT | KN_BUTTON)) - BUTTON_COMMAND_FIRST;
		if (Is_Team_Command(command)) {
			Group_Clear(Team_Number(command));
		}
	}

	Credits.AI(false);
	BASECLASS::AI(input, xy);
}

// FUNCTION: GAMEMD 0x006D09C0
void __fastcall SetToolTip(ShapeButtonClass * button, char const * text)
{
	if (button) {
		ToolTip tip;
		tip.ID = button->ID;
		tip.Text = (int)text;
		tip.Region.X = button->X;
		tip.Region.Y = button->Y;
		tip.Region.Width = button->Width;
		tip.Region.Height = button->Height;
		ToolTips->Remove(tip.ID);
		ToolTips->Add(&tip);
	}
}

extern SHPStruct * CreditsTabShape;

extern SHPStruct * CommandBarSpacerShape;
extern SHPStruct * CommandBarTileShape;
extern SHPStruct * CommandBarRightCapShape;
extern int CommandBarTileCount;

// FUNCTION: GAMEMD 0x006D0A20
void TabClass::Draw_It(bool complete)
{
	static Point2D last_spot(0, 0);
	static bool mouse_inside = false;
	static Surface *drawn_on[4];
	static int drawn_count = 0;
	bool redraw = complete || IsToRedraw;
	if (!redraw) {
		for (int slot = 0; slot < BUTTON_COUNT; slot++) {
			ShapeButtonClass *button = Get_Button(slot);
			if (button != NULL && button->IsDrawn) {
				redraw = true;
				break;
			}
		}
	}
	if (redraw) {
		drawn_count = 0;
	} else {
		Point2D mouse = MouseCursor->Get_Mouse_Point();
		if (CommandBarRect->Is_Point_Within(mouse)) {
			mouse_inside = true;
			if (mouse.X != last_spot.X || mouse.Y != last_spot.Y)
				redraw = true;
		} else {
			if (mouse_inside)
				redraw = true;
			mouse_inside = false;
		}
		last_spot.X = mouse.X;
		last_spot.Y = mouse.Y;
		if (redraw) {
			drawn_count = 0;
		} else {
			bool drawn = false;
			for (int index = 0; index < drawn_count; index++) {
				if (drawn_on[index] == LogicalSurface) {
					drawn = true;
					break;
				}
			}
			if (!drawn)
				redraw = true;
		}
	}
	if (!Debug_Map) {
		Draw_Credits_Tab();
		Credits.Graphic_Logic(true);
		if (redraw) {
			Rect view = LogicalSurface->Get_Rect();
			Point2D where(0, 0);
			where.X = CommandBarRect->X;
			where.Y = CommandBarRect->Y;
			Rect narrow = view;
			narrow.Width = CommandBarRect->Width;
			Surface *surface = LogicalSurface;
			Draw_Shape(*surface, *SidebarDrawer, (ShapeSet const *)CommandBarSpacerShape, 0, where, narrow);
			if (ThumbActive) {
				where.X = CommandBarThumbOpenRect->X;
				where.Y = CommandBarThumbOpenRect->Y;
			} else {
				where.X = CommandBarThumbClosedRect->X;
				where.Y = CommandBarThumbClosedRect->Y;
			}
			Draw_Shape(*surface, *SidebarDrawer, (ShapeSet const *)CommandBarThumbShape, 0, where, view);
			if (ThumbActive) {
				where.X = CommandBarTileRect->X;
				where.Y = CommandBarRect->Y;
				for (int tile = 0; tile < CommandBarTileCount; tile++) {
					Draw_Shape(*surface, *SidebarDrawer, (ShapeSet const *)CommandBarTileShape, 0, where, view);
					where.X += CommandBarTileRect->Width;
				}
				for (int slot = 0; slot < BUTTON_COUNT; slot++) {
					ShapeButtonClass *button = Get_Button(slot);
					if (button != NULL && button->Get_Shape_Data() != NULL) {
						button->Draw_Me(true);
						button->IsDrawn = false;
					}
				}
			}
			where.X = CommandBarRightCapRect->X;
			Draw_Shape(*surface, *SidebarDrawer, (ShapeSet const *)CommandBarRightCapShape, 0, where, view);
			if (ThumbActive)
				CommandBarStatics::ButtonA.Draw_Me(true);
			else
				CommandBarStatics::ButtonB.Draw_Me(true);
			IsCommandBarDrawn = true;
			IsToRedraw = false;
			if (drawn_count < sizeof(drawn_on) / sizeof(drawn_on[0]))
				drawn_count++;
			for (int index = drawn_count - 2; index >= 0; index--)
				drawn_on[index + 1] = drawn_on[index];
			drawn_on[0] = surface;
		} else {
			IsCommandBarDrawn = false;
		}
	}
	SidebarClass::Draw_It(complete);
}

// SYNTHETIC: GAMEMD 0x006D0E50 SYMBOL
// _$E145

// FUNCTION: GAMEMD 0x006D0E60
void TabClass::Draw_Credits_Tab(void)
{
	ShapeSet const * shape = (ShapeSet const *)CreditsTabShape;
	Draw_Shape(*SidebarSurface, *SidebarDrawer, shape, 0, Point2D(0, 0), SidebarSurface->Get_Rect());
	SidebarClass::IsToBlitSidebar = true;
}

// FUNCTION: GAMEMD 0x006D0EC0
void TabClass::Flash_Money(void)
{
	IsToRedraw = true;
	Flag_To_Redraw();
	MoneyFlashTimer = 7;
}

// FUNCTION: GAMEMD 0x006D0F00
void TabClass::Redraw_Tab(void)
{
	IsToRedraw = true;
	Flag_To_Redraw();
}

// FUNCTION: GAMEMD 0x006D0F10
void __cdecl Load_Button_Shapes(void)
{
	bool loaded = false;
	for (int i = 0; i < ARRAY_SIZE(CommandButtonShapes); i++) {
		char name[256];
		sprintf(name, "Button%02d.SHP", i);
		CommandButtonShapes[i] = FileSystem::LoadWholeFileEx(name, loaded);
		CommandButtonShapeAllocated[i] = loaded;
	}
}

// FUNCTION: GAMEMD 0x006D0F70
void __cdecl Free_Button_Shapes(void)
{
	for (int i = 0; i < ARRAY_SIZE(CommandButtonShapeAllocated); i++) {
		if (CommandButtonShapeAllocated[i]) {
			delete CommandButtonShapes[i];
			CommandButtonShapeAllocated[i] = false;
		}
		CommandButtonShapes[i] = NULL;
	}
}

// FUNCTION: GAMEMD 0x006D0FB0
void __fastcall Init_Shape_Button(ShapeButtonClass * button, int id, int flags)
{
	button->ID = id;
	button->ShapeDrawer = SidebarDrawer;
	button->IsOn = false;
	button->IsToggleType = TOGGLE_NONE;
	button->Set_Flags(flags);
}

// FUNCTION: GAMEMD 0x006D0FD0
void TabClass::Setup_Command_Buttons(void)
{
	for (int p = (int)CommandBarStatics::Buttons; p < (int)(CommandBarStatics::Buttons + BUTTON_COUNT); p += sizeof(ShapeButtonClass)) {
		((ShapeButtonClass *)p)->ShapeButtonClass::Set_Shape(NULL, 0, 0);
	}

	Rect r = *CommandBarThumbClosedRect;
	int limit = r.X + r.Width;
	for (int i = 0; i < BUTTON_COUNT; i++) {
		ShapeButtonClass * button = Get_Button(i);
		if (button) {
			r = Get_Button_Rect(i);
			if (r.X + r.Width <= limit) {
				Init_Shape_Button(button, BUTTON_COMMAND_FIRST + i, GadgetClass::LEFTPRESS | GadgetClass::LEFTRELEASE);
				button->Set_Position(r.X, r.Y);
				button->Set_Shape((ShapeSet const *)CommandButtonShapes[i], 0, 0);
			}
		}
	}

	ShapeButtonClass * planning = Get_Button(PlanningModeCommandIndex);
	if (planning) {
		planning->IsToggleType = TOGGLE_ON_OFF;
		planning->ReflectButtonState = true;
	}

	for (int t = Team01CommandIndex; t <= Team03CommandIndex; t++) {
		ShapeButtonClass * button = Get_Button(t);
		if (button) {
			button->Set_Flags(GadgetClass::LEFTPRESS | GadgetClass::LEFTRELEASE | GadgetClass::RIGHTPRESS | GadgetClass::RIGHTRELEASE);
		}
	}
}

// FUNCTION: GAMEMD 0x006D1130
void __cdecl Setup_Thumb_Buttons(void)
{
	ShapeSet const * shape = (ShapeSet const *)CommandBarThumbShape;

	Init_Shape_Button(&CommandBarStatics::ButtonA, BUTTON_THUMB_OPEN, GadgetClass::LEFTPRESS | GadgetClass::LEFTRELEASE);
	Rect ra = *CommandBarThumbOpenRect;
	CommandBarStatics::ButtonA.Set_Position(ra.X, ra.Y);
	CommandBarStatics::ButtonA.Set_Shape(shape, 0, 0);

	Init_Shape_Button(&CommandBarStatics::ButtonB, BUTTON_THUMB_CLOSED, GadgetClass::LEFTPRESS | GadgetClass::LEFTRELEASE);
	Rect rb = *CommandBarThumbClosedRect;
	CommandBarStatics::ButtonB.Set_Position(rb.X, rb.Y);
	CommandBarStatics::ButtonB.Set_Shape(shape, 0, 0);
}

// FUNCTION: GAMEMD 0x006D1200
void TabClass::Show_Buttons(void)
{
	Add_Command_Buttons();
	Add_A_Button(CommandBarStatics::ButtonA);

	ShapeButtonClass * button = Get_Button(AttackMoveCommandIndex);
	SetToolTip(button, "Tip:AttackMove");
	button = Get_Button(BeaconCommandIndex);
	SetToolTip(button, "Tip:Beacon");
	button = Get_Button(CheerCommandIndex);
	SetToolTip(button, "Tip:Cheer");
	button = Get_Button(DeployCommandIndex);
	SetToolTip(button, "Tip:Deploy");
	button = Get_Button(GuardCommandIndex);
	SetToolTip(button, "Tip:Guard");
	button = Get_Button(PlanningModeCommandIndex);
	SetToolTip(button, "Tip:PlanningMode");
	button = Get_Button(StopCommandIndex);
	SetToolTip(button, "Tip:Stop");
	button = Get_Button(Team01CommandIndex);
	SetToolTip(button, "Tip:Team01");
	button = Get_Button(Team02CommandIndex);
	SetToolTip(button, "Tip:Team02");
	button = Get_Button(Team03CommandIndex);
	SetToolTip(button, "Tip:Team03");
	button = Get_Button(TypeSelectCommandIndex);
	SetToolTip(button, "Tip:TypeSelect");
	SetToolTip(&CommandBarStatics::ButtonA, "Tip:ThumbOpen");
}

// FUNCTION: GAMEMD 0x006D14F0
void TabClass::Hide_Buttons(void)
{
	Remove_Command_Buttons();
	Remove_A_Button(CommandBarStatics::ButtonA);
	for (int i = 0; i < BUTTON_COUNT; i++) {
		ShapeButtonClass * b = Get_Button(i);
		if (b) {
			ToolTips->Remove(b->ID);
		}
	}
	ToolTips->Remove(BUTTON_THUMB_OPEN);
}

// FUNCTION: GAMEMD 0x006D1570
void TabClass::Show_Thumb_Button(void)
{
	Add_A_Button(CommandBarStatics::ButtonB);
	SetToolTip(&CommandBarStatics::ButtonB, "Tip:ThumbClosed");
}

// FUNCTION: GAMEMD 0x006D15F0
void TabClass::Hide_Thumb_Button(void)
{
	Remove_A_Button(CommandBarStatics::ButtonB);
	ToolTips->Remove(BUTTON_THUMB_CLOSED);
}

// FUNCTION: GAMEMD 0x006D1610
void TabClass::Open_Thumb(void)
{
	if (!ThumbActive) {
		Hide_Thumb_Button();
		ThumbActive = true;
		Show_Buttons();
		IsToRedraw = true;
		Flag_To_Redraw();
	}
}

// FUNCTION: GAMEMD 0x006D1660
void TabClass::Close_Thumb(void)
{
	if (ThumbActive) {
		Hide_Buttons();
		ThumbActive = false;
		Show_Thumb_Button();
		IsToRedraw = true;
		Flag_To_Redraw();
	}
}



// FUNCTION: GAMEMD 0x006D1770
bool TabClass::Handle_Notification(DWORD message, DWORD extra)
{
	if (message == NOTICE_PLANNING_BEGIN) {
		ShapeButtonClass * b = Get_Button(PlanningModeCommandIndex);
		if (b && !b->IsOn) {
			b->Turn_On();
		}
		return true;
	}
	if (message == NOTICE_PLANNING_END) {
		ShapeButtonClass * b = Get_Button(PlanningModeCommandIndex);
		if (b && b->IsOn) {
			b->Turn_Off();
		}
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x006D1800
char const * TabClass::Help_Text(int id)
{
	return BASECLASS::Help_Text(id);
}

// FUNCTION: GAMEMD 0x006D1810
// ToolTip::ToolTip

char const * CommandNames[11] = {
	"Team01", "Team02", "Team03", "TypeSelect", "Deploy", "AttackMove", "Guard", "Beacon", "Stop", "PlanningMode", "Cheer"
};
