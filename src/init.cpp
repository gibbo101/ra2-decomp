// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "init.h"
#include "firewall.h"
#include "_bench.h"
#include "_command.h"
#include "_convert.h"
#include "_mixfile.h"
#include "_font.h"
#include "_keyboar.h"
#include "_logic.h"
#include "_map.h"
#include "ccfile.h"
#include "_palette.h"
#include "_pk.h"
#include "_rand.h"
#include "_rules.h"
#include "_script.h"
#include "_surface.h"
#include "_tactica.h"
#include "_theater.h"
#include "_timer.h"
#include "_tooltip.h"
#include "_voxel.h"
#include "abstract.h"
#include "addon.h"
#include "aircraft.h"
#include "airctype.h"
#include "alphashp.h"
#include "anim.h"
#include "bench.h"
#include "blight.h"
#include "building.h"
#include "builtype.h"
#include "bullet.h"
#include "bullettype.h"
#include "campaign.h"
#include "cctooltip.h"
#include "cd.h"
#include "cdcntrl.h"
#include "cell.h"
#include "_rect.h"
#include "command.h"
#include "conquer.h"
#include "data.h"
#include "dbgprint.h"
#include "dialog.h"
#include "draw.h"
#include "dsaudio.h"
#include "dsurface.h"
#include "egos.h"
#include "empulse.h"
#include "enviro.h"
#include "expand.h"
#include "factory.h"
#include "fog.h"
#include "gamedlg.h"
#include "getcpu.h"
#include "geometry.h"
#include "globals.h"
#include "goptions.h"
#include "houstype.h"
#include "incdec.h"
#include "infatype.h"
#include "ionblast.h"
#include "ipxmgr.h"
#include "keyboard.h"
#include "language\language.h"
#include "laser.h"
#include "linetrail.h"
#include "light.h"
#include "lightcon.h"
#include "loaddlg.h"
#include "logic.h"
#include "mainopt.h"
#include "mixfile.h"
#include "modemgst.h"
#include "modemhst.h"
#include "mono.h"
#include "movie.h"
#include "mplayer.h"
#include "msanim.h"
#include "msgbox.h"
#include "netdlg.h"
#include "netdlg2.h"
#include "newmenu.h"
#include "nulldlg.h"
#include "nullmgr.h"
#include "obscure.h"
#include "overlay.h"
#include "overtype.h"
#include "ovrlight.h"
#include "ownrdraw.h"
#include "partsys.h"
#include "pcx.h"
#include "queue.h"
#include "ramfile.h"
#include "revent.h"
#include "rndstraw.h"
#include "rules.h"
#include "scenario.h"
#include "scheme.h"
#include "script.h"
#include "side.h"
#include "skirmish.h"
#include "smudtype.h"
#include "stimer.h"
#include <atlbase.h>
#undef LoadString
#include "stringtable.h"
#include "tactical.h"
#include "tag.h"
#include "team.h"
#include "techno.h"
#include "terrain.h"
#include "theme.h"
#include "timer.h"
#include "tracker.h"
#include "trigger.h"
#include "tube.h"
#include "unit.h"
#include "unittype.h"
#include "vein.h"
#include "voc.h"
#include "volinfo.h"
#include "vox.h"
#include "vqoption.h"
#include "wave.h"
#include "waypoint.h"
#include "winstub.h"
#include "wonline.h"
#include "worlddom.h"
#include "wspipx.h"
#include "wsproto.h"
#include "wspudp.h"
#include "wwfont.h"
#include "bench.hh"
#include "scrnsel.hh"
#include <ctime>
#include <dos.h>

// SYNTHETIC: GAMEMD 0x0052B7A0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x0052B7C0 SYMBOL
// _$E9
// SYNTHETIC: GAMEMD 0x0052B7F0 SYMBOL
// _$E12
// SYNTHETIC: GAMEMD 0x0052B810 SYMBOL
// _$E15
// SYNTHETIC: GAMEMD 0x0052B830 SYMBOL
// _$E18
// SYNTHETIC: GAMEMD 0x0052B850 SYMBOL
// _$E21
// SYNTHETIC: GAMEMD 0x0052B870 SYMBOL
// _$E24
// SYNTHETIC: GAMEMD 0x0052B890 SYMBOL
// _$E27
// SYNTHETIC: GAMEMD 0x0052B8D0 SYMBOL
// _$E30
// SYNTHETIC: GAMEMD 0x0052B900 SYMBOL
// _$E33
// SYNTHETIC: GAMEMD 0x0052B930 SYMBOL
// _$E36
// SYNTHETIC: GAMEMD 0x0052B960 SYMBOL
// _$E39
// SYNTHETIC: GAMEMD 0x0052B970 SYMBOL
// _$E42


// SYNTHETIC: GAMEMD 0x0052B990 SYMBOL
// _$E45

extern int VideoModeWidth;
extern int VideoModeHeight;

// FUNCTION: GAMEMD 0x0052B9B0
void __fastcall FUN_0052B9B0(HWND dialog)
{
	HWND control = GetDlgItem(dialog, 0x71A);
	if (control) {
		int x = (VideoModeWidth <= 800) ? 0 : (VideoModeWidth - 800) / 2;
		int y = (VideoModeHeight <= 600) ? 0 : (VideoModeHeight - 600) / 2;
		SetWindowPos(control, NULL, x, y, -1, -1, SWP_NOSIZE | SWP_NOZORDER | SWP_NOREDRAW);
		SendMessage(control, 0x4E3, 1, 0);
		if (VideoModeWidth == 640) {
			SendMessage(control, 0x4E4, 0, (LPARAM)"Ra2ts_s");
		} else {
			SendMessage(control, 0x4E4, 0, (LPARAM)"Ra2ts_l");
		}
	}
}

void __cdecl DebugString(char const * format, ...);
extern unsigned char DAT_00A8E960;
void __fastcall Darken_Surface(Surface * surface, bool flag);
void __fastcall Read_Battle_INI(CCINIClass & ini);
void Play_Movie(char const * name, ThemeType theme, bool clrscrn_after, bool stretch, bool clrscrn_before, bool fullscreen);
int __fastcall Play_Taunt(char code);
#include "audtimer.h"
extern HINSTANCE ProgramInstance;
namespace Game {
	extern int Seed;
	extern unsigned char RecordingFlag;
	extern HINSTANCE hInstance;
	extern int ObserverMode;
}

void FUN_0052CB50(void);
void Init_Random(void);

#include "debugpage.h"
#include "playcd.h"
#include "voxdrsys.h"
#include "animtype.h"

DebugPage * __fastcall FUN_005BC450(int page);
void __fastcall FUN_0060D430(void);
void __fastcall Load_All_Art(void);
int __fastcall FUN_00406B10(int enable);
static ShapeSet const * Load_Mouse_Shapes(bool & allocated);
void __fastcall FUN_007510D0(INIClass & ini);
void __fastcall FUN_00753000(INIClass & ini);
void __fastcall Speech_Free_All(void);
void Init_Game_Modes(void);
namespace Game { extern bool bVideoBackBuffer; }
extern int AudioAllowed;
extern ShapeSet const * DAT_00B0BCF0;
extern bool DAT_00B0BCF4;

static bool Bootstrap(void);
static void Init_Mouse(void)
{
	DAT_00B0BCF0 = Load_Mouse_Shapes(DAT_00B0BCF4);
	if (DAT_00B0BCF0 != NULL) {
		MouseCursor->Hide_Mouse();
		Point2D point = Point2D(0, 0);
		MouseCursor->Set_Cursor(point, DAT_00B0BCF0, 0);
	}
	Map.Set_Default_Mouse(MOUSE_NORMAL, false);
	Call_Back();
}
static bool Init_CDROM_Access(void);


void __cdecl DebugStringNoPrefix(char const * text, ...);
bool Init_Secondary_Mixfiles(void);
void FUN_005312A0(void);
void Init_Campaigns(void);
bool Init_Bulk_Data(void);
bool Init_Rules(void);
unsigned __int64 DAT_00A8F788;
void Init_Commands(void);

// FUNCTION: GAMEMD 0x0052BA60
int Init_Game(int, char *[])
{
	DebugString("Init Game\n");
	Scen = new ScenarioClass;
	if (Scen == NULL) {
		DebugString("Failed to instantiate Scenario!\n");
		return -1;
	}
	Rules = new RulesClass;
	if (Rules == NULL) {
		DebugString("Failed to instantiate Rules!\n");
		return -1;
	}
	DebugString("Bootstrap.....");
	if (!Bootstrap()) {
		DebugStringNoPrefix(" ..Failed to bootstrap!\n");
		return -1;
	}
	DebugStringNoPrefix(" ...OK\n");
	DebugString("Init Mouse\n");
	Init_Mouse();
	DebugString("Init CDROM\n");
	if (!Init_CDROM_Access()) {
		DebugString("Failed to initialize CDROM access!\n");
		return 1;
	}
	DebugString("Init Secondary Mixfiles.....");
	if (!Init_Secondary_Mixfiles()) {
		DebugStringNoPrefix(" ...Failed!!!\n");
		return -1;
	}
	DebugStringNoPrefix(" ...OK\n");
	Play_Movie("EA_WWLOGO", THEME_NONE, 1, 1, 1, 0);
	FUN_005312A0();
	DebugString("Init Campaigns\n");
	Init_Campaigns();
	DebugString("Init Heaps\n");
	DebugString("Init Threads\n");
	DebugString("Reading Game Settings\n");
	Options.Load_Settings();
	DebugString("Init Anim System\n");
	Initialize_Options();
	Set_Option(0);
	DebugString("Init Color Remap Tables\n");
	GadgetClass::Set_Color_Scheme(DEFAULT_GADGET_SCHEME);
	DebugString("Creating TacticalMap\n");
	delete TacticalMap;
	TacticalMap = new Tactical;
	if (TacticalMap == NULL) {
		DebugString("Failed to create TacticalMap!\n");
		return -1;
	}
	LogicalSurface = HiddenSurface;

	DebugString("Reading SOUNDMD.INI\n");
	CCFileClass voc_file("SOUNDMD.INI");
	if (!voc_file.Is_Available()) {
		DebugString("Failed to find SOUNDMD.INI!\n");
		return -1;
	}
	CCINIClass voc_ini;
	if (!voc_ini.Load(voc_file, false, false)) {
		DebugString("Failed to load SOUNDMD.INI!\n");
		return -1;
	}
	Free_Vocs();
	FUN_007510D0(voc_ini);

	DebugString("Reading EVAMD.INI\n");
	CCFileClass eva_file("EVAMD.INI");
	if (!eva_file.Is_Available()) {
		DebugString("Failed to find EVAMD.INI!\n");
		return -1;
	}
	CCINIClass eva_ini;
	if (!eva_ini.Load(eva_file, false, false)) {
		DebugString("Failed to load EVAMD.INI!\n");
		return -1;
	}
	Speech_Free_All();
	FUN_00753000(eva_ini);

	DebugString("Reading THEMEMD.INI\n");
	CCFileClass theme_file("THEMEMD.INI");
	if (!theme_file.Is_Available()) {
		DebugString("Failed to find THEMEMD.INI!\n");
		return -1;
	}
	CCINIClass theme_ini;
	if (!theme_ini.Load(theme_file, false, false)) {
		DebugString("Failed to load THEMEMD.INI!\n");
		return -1;
	}
	Theme.Free_Themes();
	Theme.Init_Themes(theme_ini);
	Theme.Scan();

	DebugString("Init Bulk Data\n");
	if (!Init_Bulk_Data()) {
		return -1;
	}
	DebugString("Init Rules\n");
	if (!Init_Rules()) {
		DebugString("Failed to initialize Rules!\n");
		return -1;
	}
	Rules->Do_AnimTypes(*RuleINI);
	for (int anim = 0; anim < AnimTypes.Count(); ++anim) {
		AnimTypeClass *type = AnimTypes[anim];
		type->Read_INI(ArtINI);
	}
	Rules->Do_BuildingTypes(*RuleINI);
	for (int building = 0; building < BuildingTypes.Count(); ++building) {
		BuildingTypeClass *type = BuildingTypes[building];
		type->Read_INI(*RuleINI);
	}
	while (AudioGetTime() < DAT_00A8F788) {
	}
	FUN_0052CB50();
	Session.MaxPlayers = Rules->MaxPlayers;
	GadgetClass::Set_Color_Scheme(DEFAULT_GADGET_SCHEME);
	Session.GamesPlayed = 0;
	Session.NumScores = 0;
	Session.CurGame = 0;
	for (int i = 0; i < MAX_MULTI_NAMES; ++i) {
		Session.Score[i].Name[0] = 0;
		Session.Score[i].Wins = 0;
		for (int j = 0; j < MAX_MULTI_GAMES; ++j) {
			Session.Score[i].Kills[j] = -1;
			Session.Score[i].Lost[j] = -1;
			Session.Score[i].Built[j] = -1;
			Session.Score[i].Score[j] = -1;
		}
	}
	memset(Session.PlayerChatEnabled, true, sizeof(Session.PlayerChatEnabled));
	Init_Random();
	DebugString("Init Commands\n");
	Init_Commands();
	DebugString("Game Init Completed.\n");
	Init_Game_Modes();
	return 0;
}


// FUNCTION: GAMEMD 0x0052CB50
void FUN_0052CB50(void)
{
	if (Special.IsFromInstall) {
		Play_Movie("A00_F00E", THEME_NONE, 1, 1, 1, 0);
	}
	Darken_Surface(NULL, true);
	Call_Back();
}

// FUNCTION: GAMEMD 0x0052CB80
void FUN_0052CB80(void)
{
}

// FUNCTION: GAMEMD 0x0052CB90
void Init_Campaigns(void)
{
	bool found = false;
	WIN32_FIND_DATA fd;
	HANDLE handle = FindFirstFile("BATTLEMD*.INI", &fd);

	while (handle != INVALID_HANDLE_VALUE) {
		if ((fd.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_TEMPORARY)) == 0) {
			const char * name = &fd.cAlternateFileName[0];
			if (strlen(name) == 0) {
				name = &fd.cFileName[0];
			}

			CCFileClass file(name);
			CCINIClass * ini = new CCINIClass;
			ini->Load(file, false, false);

			if (stricmp(name, "BATTLEMD.INI") == 0) {
				found = true;
			}

			Read_Battle_INI(*ini);
			delete ini;
		}

		if (FindNextFile(handle, &fd) == 0) {
			break;
		}
	}

	if (handle != INVALID_HANDLE_VALUE) {
		FindClose(handle);
	}

	if (!found) {
		CCFileClass file("BATTLEMD.INI");
		CCINIClass * ini = new CCINIClass;

		if (ini != NULL) {
			ini->Load(file, false, false);
			Read_Battle_INI(*ini);
			delete ini;
		}
	}
}

BOOL CALLBACK Rules_Choice_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

// FUNCTION: GAMEMD 0x0052CD70
bool Init_Rules(void)
{
	DynamicVectorClass<CCINIClass *> rule_files;

	bool found = false;
	WIN32_FIND_DATA fd;
	HANDLE handle = FindFirstFile("RULEMD*.INI", &fd);

	while (handle != INVALID_HANDLE_VALUE) {
		if ((fd.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_TEMPORARY)) == 0) {
			const char * name = &fd.cAlternateFileName[0];
			if (*name == '\0') {
				name = &fd.cFileName[0];
			}

			CCFileClass file(name);
			CCINIClass * rule = new CCINIClass;
			rule->Load(file, false, false);

			if (stricmp(name, "RULESMD.INI") == 0) {
				found = true;
				rule_files.Add_Head(rule);
			} else {
				rule_files.Add(rule);
			}
		}

		if (FindNextFile(handle, &fd) == 0) {
			break;
		}
	}

	if (handle != INVALID_HANDLE_VALUE) {
		FindClose(handle);
	}

	if (!found) {
		CCFileClass file("RULESMD.INI");
		CCINIClass * rule = new CCINIClass;
		rule->Load(file, false, false);
		rule_files.Add_Head(rule);
	}

	if (rule_files.Count() <= 0) {
		return false;
	}

	CCFileClass art_file("ARTMD.INI");
	if (!ArtINI.Load(art_file, false, false)) {
		DebugString("Failed to load ARTMD.INI!\n");
		return false;
	}

	if (rule_files.Count() == 1) {
		RuleINI = rule_files[0];
	} else {
		int rules_choice = DialogBoxParam(ProgramInstance, MAKEINTRESOURCE(147), MainWindow, (DLGPROC)Rules_Choice_Dialog_Proc, (LPARAM)&rule_files);
		if (rules_choice == -1) {
			rules_choice = 0;
		}
		RuleINI = rule_files[rules_choice];
	}

	Rules->Color_Schemes(*RuleINI);
	Rules->Read_ColorAdd(*RuleINI);
	Rules->Do_Movies(ArtINI);
	Rules->Audio_Visual_Rules(*RuleINI);
	Rules->MPlayer(*RuleINI);

	Session.Options.Credits = Rules->MPMoney;
	Session.Options.UnitCount = Rules->MPUnitCount;
	BuildLevel = Rules->MPBuildLevel;
	Session.Options.GameSpeed = Rules->GameSpeed;
	Session.Options.AIDifficulty = (DiffType)Rules->AIDifficultyStruct;
	Session.Options.AIPlayers = Rules->AIPlayers;
	Session.Options.BridgeDestruction = Rules->IsMPBridgeDestruction;
	Session.Options.Bases = Rules->IsMPBasesOn;
	Session.Options.Goodies = Rules->IsMPCrates;
	Session.Options.CTF = Rules->IsMPCaptureTheFlag;
	Session.Options.HarvTruce = Rules->HarvesterTruce;
	Session.Options.CrapEngineers = Rules->MultiEngineer;
	Session.Options.AlliesAllowed = Rules->AlliesAllowed;
	Session.Options.ShortGame = Rules->ShortGame;
	Session.Options.SWAllowed = Rules->SuperWeaponsAllowed;
	Session.Options.BuildOffAlly = Rules->BuildOffAlly;
	Session.Options.FogOfWar = Rules->FogOfWar;
	Session.Options.MCVRedeploy = Rules->MCVRedeploys;

	CCFileClass lang_file("LANGRULE.INI");
	if (lang_file.Is_Available() == true) {
		CCINIClass lang_ini;
		if (lang_ini.Load(lang_file, true, false) > 1) {
			return false;
		}
		Rules->Addition(lang_ini);
	}

	for (int index = 0; index < rule_files.Count(); index++) {
		if (rule_files[index] != RuleINI) {
			delete rule_files[index];
		}
	}

	CCFileClass ai_file("AIMD.INI");
	AIINI.Load(ai_file, true, false);

	return true;
}

// FUNCTION: GAMEMD 0x0052D430
BOOL CALLBACK Rules_Choice_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	char buffer[128];

	switch (message) {
		case WM_INITDIALOG: {
			Center_Window_Within_Window(window);

			DynamicVectorClass<CCINIClass *> * rules;
			rules = (DynamicVectorClass<CCINIClass *> *)lparam;

			HWND list = GetDlgItem(window, IDC_RULES_LIST);

			for (int index = 0; index < rules->Count(); index++) {
				(*rules)[index]->Get_String("General", "Name", "", buffer, sizeof(buffer));
				ListBox_AddString(list, buffer);
			}
			ListBox_SetCurSel(list, 0);
		}
		break;

		case WM_HELP:
			On_WM_HELP(lparam);
			break;

		case WM_CONTEXTMENU:
			On_WM_CONTEXTMENU(wparam);
			break;

		case WM_MOVING:
			return(On_WM_MOVING(window, wparam, lparam));

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDCANCEL:
				case IDC_RULES_OK:
					if (HIWORD(wparam) == BN_CLICKED) {
						HWND list = GetDlgItem(window, IDC_RULES_LIST);
						EndDialog(window, ListBox_GetCurSel(list));
						DestroyWindow(window);
					}
					break;
			}
			break;
	}

	return(0);
}

// FUNCTION: GAMEMD 0x0052D5B0
BOOL CALLBACK Pick_Protocol_Dialog(HWND window, UINT message, WPARAM wparam, LPARAM           )
{
	switch (message) {
		case WM_COMMAND:
			switch ((int)wparam) {
				case IDCANCEL:
					EndDialog(window, 0);
					break;

				case IDC_PROTOCOL_IPX:
					EndDialog(window, 1);
					break;

				case IDC_PROTOCOL_UDP:
					EndDialog(window, 2);
					break;
			}
			break;
	}
	return(FALSE);
}

// FUNCTION: GAMEMD 0x0052D610
void FUN_0052D610(void)
{
}

// FUNCTION: GAMEMD 0x0052D620
void FUN_0052D620(void)
{
}

// FUNCTION: GAMEMD 0x0052D630
void FUN_0052D630(void)
{
}

namespace UI {
	int __fastcall StandardWndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
}

// FUNCTION: GAMEMD 0x0052D640
BOOL CALLBACK Single_Player_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}

	int * result = (int *)GetWindowLong(window, 8);
	switch (message) {
		case WM_PAINT:
			{
				HWND item = GetDlgItem(window, 0x71A);
				SendMessage(item, 0x4F0, 0, 0);
			}
			break;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x686:
					*result = 0x12;
					return(0);

				case 0x579:
					*result = 0xB;
					return(0);

				case 0x688:
					*result = 8;
					return(0);

				case 0x689:
					*result = 9;
					return(0);

				case 0x68A:
					*result = 10;
					return(0);
			}
			break;

		case 0x497: {
			HWND item = GetDlgItem(window, 0x689);
			if (item) {
				bool present = LoadOptionsClass().Files_Present();
				EnableWindow(item, present);
			}
			return(0);
		}
	}
	return(0);
}

// FUNCTION: GAMEMD 0x0052D790
BOOL CALLBACK FUN_0052D790(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}

	{
		int * result = (int *)GetWindowLong(window, 8);
		switch (message) {
			case WM_PAINT:
				{
					HWND item = GetDlgItem(window, 0x71A);
					SendMessage(item, 0x4F0, 0, 0);
				}
				break;

			case WM_COMMAND:
				switch (LOWORD(wparam)) {
					case 0x68D:
						*result = 0xD;
						break;

					case 0x68E:
						*result = 0xE;
						break;

					case 0x68F:
						*result = 0xF;
						break;

					case 0x686:
						*result = 0x12;
						break;
				}
				break;
		}
	}
	return(0);
}

extern int DAT_00825C80;

// FUNCTION: GAMEMD 0x0052D870
BOOL CALLBACK Movie_List_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	bool changed = false;
	HWND list = GetDlgItem(window, 0x744);
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}

	int * result = (int *)GetWindowLong(window, 8);
	switch (message) {
		case 0x497:
			if (list) {
				Options.Fill_Movie_List(list);
				if (SendMessage(list, LB_SETCURSEL, DAT_00825C80, 0) == -1) {
					SendMessage(list, LB_SETCURSEL, 0, 0);
				}
			} else if (result) {
				*result = -1;
				return(0);
			}
			break;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x686:
					if (result) {
						*result = -1;
					}
					break;

				case 0x744:
					if (HIWORD(wparam) == 0) {
						changed = true;
					}
					break;

				case 0x745:
					changed = true;
					break;
			}
			break;
	}

	if (list && changed) {
		int sel = SendMessage(list, LB_GETCURSEL, 0, 0);
		DAT_00825C80 = sel;
		if (sel != -1) {
			int data = SendMessage(list, LB_GETITEMDATA, sel, 0);
			if (data && result) {
				*result = data;
			}
		}
	}
	return(0);
}

struct CampaignPick {
	int Choice;
	bool Done;
};

extern const char * DAT_00822774[];
int DAT_00A8F7A8;
HWND DAT_00A8F7B0;
unsigned __int64 DAT_00A8F7A0;
extern int DAT_00825C20;
extern int DAT_00825C74;
extern int DAT_00825C78;
extern int DAT_00825C7C;
extern const char * DAT_00825C68;
extern const char * DAT_00825C6C;
extern const char * DAT_00825C70;
unsigned char DAT_00A8F7AD;
AudioController DAT_00A8F300;
extern unsigned char DAT_00ABCE08;

#include "ownertalk.h"

bool Load_Recording_Values(CCFileClass & file);
bool Save_Recording_Values(CCFileClass & file);

struct CheatEntryStruct {
	bool * State;
	const char * CheatString;
	const char * VersionSuffix;
	bool IsAllowedInMP;
};

extern CheatEntryStruct OriginalCheats[4];

#include "movieunlock.h"

namespace UI {
	HWND __fastcall BeginDialog(int id, DLGPROC proc, int extra);
	void __fastcall EndDialog(HWND window);
	bool __fastcall Updated(void);
}

BOOL CALLBACK Campaign_Choice_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
int Main_Menu(unsigned int timeout);
bool Start_Network_Session(void);
int __fastcall FUN_0077B2A0(bool returning);
void FUN_0072D9A0(void);
void FUN_0072DAA0(void);
int __fastcall FUN_0060D380(int resource, DLGPROC proc, bool focus);
void __fastcall FUN_0053F1F0(int value);
bool Skirmish_Mode_Dialog(void);
void __fastcall FUN_0078ABF0(bool a, wchar_t const * text);
void Planning_Reset_State(void);
void Show_Who_Was_Responsible(void);
extern unsigned char DAT_008A00A0;
extern int DAT_00825C84;

static void Cheat_Disable(void)
{
	for (int c = 0; c < 4; c++) {
		if (!OriginalCheats[c].IsAllowedInMP) {
			*OriginalCheats[c].State = false;
		}
	}
}

static CampaignType Choose_Campaign(void)
{
	CampaignPick pick;
	pick.Done = false;
	pick.Choice = -1;

	if (Campaigns.Count() == 0) {
		Init_Campaigns();
		if (Campaigns.Count() == 0) {
			return(CAMPAIGN_NONE);
		}
	}

	FUN_0072D9A0();
	DAT_00A8F300.Init();
	DAT_00A8F7A0 = 0;
	DAT_00A8F7A8 = 0;
	HWND dialog = UI::BeginDialog(0x94, Campaign_Choice_Dialog_Proc, 0);
	if (dialog != NULL) {
		SetWindowLong(dialog, DWL_USER, (LONG)&pick);
		Center_Window_Within_Window(dialog, MainWindow);
		OwnerDraw::Display_Dialog(dialog);
		while (!pick.Done && UI::Updated() != true) {
			if (DAT_00825C20 != -1 && DAT_00A8F7A0 < AudioGetTime()) {
				DAT_00A8F300.Stop();
				VocClass::PlayGlobal(DAT_00825C20, 1.0f, 0x2000, &DAT_00A8F300);
				DAT_00825C20 = -1;
			}
			if (SurfacesRestored) {
				SurfacesRestored = 0;
				Darken_Surface(NULL, true);
				Update_Visible_Surface(false, HiddenSurface);
			}
		}
		UI::EndDialog(dialog);
	}

	DAT_00A8F7A0 = AudioGetTime() + 3000;
	while (DAT_00A8F300.GetEvent() && DAT_00A8F7A0 > AudioGetTime()) {
		Call_Back();
	}
	FUN_0072DAA0();
	return((CampaignType)pick.Choice);
}

// FUNCTION: GAMEMD 0x0052D9A0
bool Select_Game(bool )
{
	bool gameloaded;
	int selection;
	bool process;

	Theme.Play_Song(Theme.From_Name("INTRO"));

restart:
	gameloaded = false;
	process = true;

	GameActive = true;
	PlayerPtr = NULL;
	DoList.Init();
	OutList.Init();
	Frame = 0;
	Scen->MissionTimer = 0;
	Scen->MissionTimer.Stop();
	Scen->CDifficulty = DIFF_NORMAL;
	Scen->Difficulty = DIFF_NORMAL;
	PlayerWins = false;
	PlayerLoses = false;
	PlayerRestarts = false;
	PlayerAborts = false;
	Session.MultiplayerObserver = false;
	Map.Set_Cursor_Shape(NULL);
	Map.PendingObjectPtr = 0;
	Map.PendingObject = 0;
	Map.PendingHouse = HOUSE_NONE;

	Session.ProcessTicks = 0;
	Session.ProcessFrames = 0;
	Session.DesiredFrameRate = 30;
	NewMaxAheadFrame1 = 0;
	NewMaxAheadFrame2 = 0;

	for (int i = 0; i < MAX_MULTI_GAMES; i++) {
		Session.Score[i].Kills[Session.CurGame] = -1;
	}

	Map.Set_Default_Mouse(MOUSE_NORMAL, false);

	if (ToolTips != NULL) {
		ToolTips->Activate(false);
	}

	if (Session.Type == GAME_NORMAL) {
		selection = 0x12;
	} else if (Session.Type == GAME_INTERNET) {
		selection = 0x11;
	} else {
		selection = 0x10;
	}

	if (!Debug_Map) {

		if (Session.Play && Session.RecordFile.Is_Available()) {
			if (Session.RecordFile.Open(FileClass::READ)) {
				Load_Recording_Values(Session.RecordFile);
				process = false;
				Theme.Stop(true);
			} else {
				Session.Play = false;
			}
		}

		while (process) {

			if (PacketTransport != NULL) {
				if (Session.ViaPacketRouter) {
					if (Ipx.LobbyChannel) {
						OwnerTalk.Send_Shutdown();
					}
					Session.ViaPacketRouter = false;
				}
				delete PacketTransport;
				PacketTransport = NULL;
				Start_Network_Session();
			}

			if (selection == 0x12 && !Debug_ForceScenario) {
				selection = Main_Menu(3600);
			}

			if (Debug_ForceScenario) {
				selection = 8;
			}

			if (selection != 7) {
				Theme.Play_Song(Theme.From_Name("INTRO"));
			}

			Call_Back();

			switch (selection) {

				case -1:
					if (Session.Attract && Session.RecordFile.Is_Available()) {
						Session.Play = true;

						if (Session.RecordFile.Open(FileClass::READ)) {
							Load_Recording_Values(Session.RecordFile);
							process = false;
							Theme.Stop(true);
						} else {
							Session.Play = false;
							selection = 0x12;
						}
					} else {
						selection = 0x12;
					}
					break;

				case 1:
					Game::ObserverMode = false;
					selection = FUN_0060D380(0x100, Single_Player_Dialog_Proc, true);
					break;

				case 2:
					selection = 0x10;
					Session.Type = GAME_INTERNET;
					FUN_0053F1F0(2);
					break;

				case 3:
					selection = 0x10;
					Session.Type = GAME_IPX;
					FUN_0053F1F0(1);
					break;

				case 4:
					selection = FUN_0060D380(0x101, FUN_0052D790, true);
					break;

				case 5:
					selection = 0x12;
					Main_Options_Dialog();
					break;

				case 6: {
					wchar_t const * text = StringTable::LoadString("GUI:ExitAreYouSure", NULL, "D:\\ra2mdpost\\Init.CPP", 0x9C6);
					wchar_t const * ok = StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\Init.CPP", 0x9C7);
					wchar_t const * cancel = StringTable::LoadString("GUI:Cancel", NULL, "D:\\ra2mdpost\\Init.CPP", 0x9C8);
					Darken_Surface(NULL, true);
					if (WWMessageBox().Process(text, ok, cancel, NULL) == 0) {
						selection = 7;
						Options.Save_Settings();
					} else {
						Darken_Surface(NULL, true);
						selection = 0x12;
					}
					break;
				}

				case 13:
					selection = 4;
					Play_Movie("RENEGADE.BIK", THEME_NONE, 1, 1, 1, 0);
					Darken_Surface(NULL, true);
					break;

				case 14: {
					MovieUnlockableInfo * movie = (MovieUnlockableInfo *)FUN_0060D380(0x129, Movie_List_Dialog_Proc, true);
					if (movie != (MovieUnlockableInfo *)-1 && movie != NULL) {
						if (CD().Force_Available((DiskID)movie->DiskRequired)) {
							Play_Movie(movie->Filename, THEME_NONE, 1, 1, 1, 0);
							Darken_Surface(NULL, true);
						}
					} else {
						selection = 4;
					}
					break;
				}

				case 15:
					selection = 4;
					Show_Who_Was_Responsible();
					Theme.Queue_Song(Theme.From_Name("INTRO"));
					Darken_Surface(NULL, true);
					break;

				case 7: {
					Theme.Stop(true);

					int timeout = (TickCount + 50 * TIMER_SECOND);

					while (Theme.Still_Playing() && Is_Speaking() && (timeout > TickCount)) {
						Call_Back();
					}

					Theme.Stop();

					if (!HicolorFlag) {
						Set_Palette(BlackPalette, FADE_PALETTE_SLOW);
					}

					return(false);
				}

				case 8:
					new (&Environment) EnvironmentClass;

					Scen->Campaign = Choose_Campaign();
					if (Scen->Campaign == CAMPAIGN_NONE) {
						process = true;
						selection = 1;
						break;
					}

					switch (Options.Difficulty) {
						case 0:
							Scen->CDifficulty = DIFF_HARD;
							Scen->Difficulty = DIFF_EASY;
							break;

						case 1:
							Scen->CDifficulty = DIFF_HARD;
							Scen->Difficulty = DIFF_NORMAL;
							break;

						case 2:
							Scen->CDifficulty = DIFF_NORMAL;
							Scen->Difficulty = DIFF_NORMAL;
							break;

						case 3:
							Scen->CDifficulty = DIFF_EASY;
							Scen->Difficulty = DIFF_NORMAL;
							break;

						case 4:
							Scen->CDifficulty = DIFF_EASY;
							Scen->Difficulty = DIFF_HARD;
							break;
					}

					Session.Type = GAME_NORMAL;
					process = false;
					break;

				case 9:
					ScenarioInit++;
					Init_Campaigns();
					ScenarioInit--;
					if (LoadOptionsClass().Load()) {
						process = false;
						gameloaded = true;
					} else {
						selection = 1;
					}
					break;

				case 10:
					selection = 1;
					break;

				case 11:
					Session.Type = GAME_SKIRMISH;

				case 0x10:
				case 0x11: {
					Session.Read_MultiPlayer_Settings();

					for (int house = 0; house < HouseTypes.Count(); house++) {
						HouseTypes[house]->Read_INI(*RuleINI);
					}

					Session.Suspended = 0;

					switch (Session.Type) {
						case GAME_NORMAL:
							selection = 0x12;
							continue;

						case GAME_SKIRMISH:
							if (!Skirmish_Mode_Dialog()) {
								Session.Type = GAME_NORMAL;
								selection = 1;
							}
							break;

						case GAME_NULL_MODEM:
						case GAME_MODEM:
							Cheat_Disable();
							Session.NetOpen = true;

							if (NullModem.Num_Connections()) {
								NullModem.Init_Send_Queue();

								if ((Session.Type == GAME_NULL_MODEM && Session.ModemType == MODEM_NULL_HOST) || (Session.Type == GAME_MODEM && Session.ModemType == MODEM_DIALER)) {
									if (!ModemHost().Dialog()) {
										Session.Type = GAME_NORMAL;
										selection = 0x12;
									}
								} else {
									if (ModemGuest().Dialog() == false) {
										Session.Type = GAME_NORMAL;
										selection = 0x12;
									}
								}
							} else {
								selection = 0x12;
								Session.Type = GAME_NORMAL;
								continue;
							}
							break;

						case GAME_INTERNET: {
							Cheat_Disable();
							DebugString("Init.cpp - GAME_INTERNET\n");
							memset(Session.PlayerFirewall, 0, sizeof(Session.PlayerFirewall));
							Session.unknown_3070 = 0;
							bool success = Start_Network_Session();
							int res = FUN_0077B2A0(selection == 0x11);
							selection = 0x10;
							Session.NetOpen = false;

							switch (res) {
								case -1:
									Theme.Stop(true);

									if (!HicolorFlag) {
										Set_Palette(BlackPalette, FADE_PALETTE_SLOW);
									}

									if (PacketTransport != NULL) {
										delete PacketTransport;
									}

									PacketTransport = NULL;
									return(false);

								case -2:
								case 0:
									if (PacketTransport != NULL) {
										delete PacketTransport;
									}

									PacketTransport = NULL;
									selection = 0x12;
									Session.Type = GAME_NORMAL;
									Theme.Play_Song(Theme.From_Name("INTRO"));
									break;

								case 1:
									DebugString("Return from WOL to play a %d player game\n", Session.Players.Count());
									if (success) {
										process = false;
										DAT_00825C84 = 2;
									} else {
										Session.Type = GAME_NORMAL;
										selection = 0x12;

										if (PacketTransport != NULL) {
											delete PacketTransport;
										}

										PacketTransport = NULL;
										DAT_00825C84 = -1;
									}
									break;

								case 2:
									if (PacketTransport != NULL) {
										delete PacketTransport;
									}

									PacketTransport = NULL;
									Session.Type = GAME_NORMAL;
									selection = 0xB;
									break;
							}
							break;
						}
					}

					switch (Session.Type) {
						case GAME_MODEM:
						case GAME_NULL_MODEM:
						case GAME_INTERNET:
						case GAME_SKIRMISH:
							process = false;
							break;

						case GAME_IPX:
							Cheat_Disable();
							Session.Read_MultiPlayer_Settings();

							if (PacketTransport != NULL) {
								delete PacketTransport;
								PacketTransport = NULL;
							}

							for (int house = 0; house < HouseTypes.Count(); house++) {
								HouseTypes[house]->Read_INI(*RuleINI);
							}

							Session.Type = GAME_IPX;
							Session.CommProtocol = COMM_PROTOCOL_MULTI_E_COMP;

							if (PacketTransport == NULL) {
								PacketTransport = new IPXInterfaceClass;
								PacketTransport->Init();

								Darken_Surface(NULL, true);

								if (Net2Init_Network() && Net2Remote_Connect()) {
									process = false;
								} else {
									Session.Type = GAME_NORMAL;
									selection = 0x12;

									if (PacketTransport != NULL) {
										delete PacketTransport;
									}

									PacketTransport = NULL;
								}
							}
							break;
					}
					break;
				}

				default:
					break;
			}
		}
	}

	if (Session.Type == GAME_INTERNET) {
		FUN_0078ABF0(true, StringTable::LoadString("TXT_AWAY_LOADING", NULL, "D:\\ra2mdpost\\Init.CPP", 0xBB1));
	}

	Keyboard->Clear();

	Init_Random();
	Planning_Reset_State();

	if (!gameloaded && !Session.LoadGame) {
		DebugString("About to load a %d player game.\n", Session.Players.Count());

		Hide_Mouse();

		if (selection != 8) {
			if (!HicolorFlag) {
				Set_Palette(BlackPalette, FADE_PALETTE_MEDIUM, Call_Back);
			}

			HiddenSurface->Fill(0);
			Update_Visible_Surface(true, HiddenSurface);
		}

		Show_Mouse();

		if (Session.Type == GAME_INTERNET) {
			for (int i = 0; i < MAX_PLAYERS; i++) {
				Session.LastPortProbeTime[i] = TickCount;
			}
		}

		if (Session.Type != GAME_NORMAL || Debug_ForceScenario || Session.Play) {
			if (!Start_Scenario(Scen->ScenarioName, true, CAMPAIGN_NONE)) {
				if (Debug_Map) {
					FUN_0078ABF0(false, L"");
					return(false);
				} else {
					goto restart;
				}
			}
		} else {
			if (!Start_Scenario(Campaigns[Scen->Campaign]->ScenarioName, true, Scen->Campaign)) {
				if (Debug_Map) {
					FUN_0078ABF0(false, L"");
					return(false);
				} else {
					goto restart;
				}
			}
		}

		if (Session.Record) {
			if (Session.RecordFile.Open(FileClass::WRITE)) {
				Save_Recording_Values(Session.RecordFile);
			} else {
				Session.Record = false;
			}
		}

		Special.IsFromInstall = false;
	}

	DebugString("IsTGrowth = %d\n", Special.IsTGrowth);
	DebugString("IsTSpread = %d\n", Special.IsTSpread);

	if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH && !Session.Play) {
		Session.Create_Connections();

		if (Session.Type == GAME_IPX) {
			Ipx.Set_Timing(MAX(TIMER_SECOND / 4, Ipx.Global_Response_Time() + 2), (unsigned int) -1, 10 * TIMER_SECOND, true);

			Ipx.Set_External_Timing(MAX(TIMER_SECOND, Ipx.Global_Response_Time() + 2), (unsigned int) -1, 10 * TIMER_SECOND);
		} else {
			if (Session.Type == GAME_INTERNET && Session.PrecalcDesiredFrameRate == 0) {
				Ipx.Set_Timing(MAX(TIMER_SECOND, Ipx.Global_Response_Time() + 2), (unsigned int) -1, 10 * TIMER_SECOND, true);
			}
		}
	}

	Call_Back();
	Hide_Mouse();

	if (!HicolorFlag) {
		Set_Palette(BlackPalette, FADE_PALETTE_MEDIUM, Call_Back);
	}

	HiddenSurface->Fill(0);
	Update_Visible_Surface(true, HiddenSurface);
	Show_Mouse();
	LogicalSurface = HiddenSurface;
	Map.Override_Mouse_Shape(MOUSE_NO_MOVE);
	Map.Revert_Mouse_Shape();

	if (!Debug_Map) {
		Map.Activate(1);
	}

	Map.Flag_To_Redraw();
	Call_Back();

	Hide_Mouse();
	FUN_0078ABF0(false, L"");

	return(true);
}

static inline HWND Child_At(HWND window, LPARAM lparam)
{
	POINT pt = { LOWORD(lparam), HIWORD(lparam) };
	RECT rect;
	GetWindowRect(window, &rect);
	pt.x -= rect.left;
	pt.y -= rect.top;
	return ChildWindowFromPointEx(window, pt, CWP_SKIPINVISIBLE);
}

// FUNCTION: GAMEMD 0x0052EC00
BOOL CALLBACK Campaign_Choice_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}

	switch (message) {
		case WM_HSCROLL:
			if ((HWND)lparam == GetDlgItem(window, 0x50F)) {
				const char * label = DAT_00822774[HIWORD(wparam)];
				HWND item = GetDlgItem(window, 0x670);
				SendMessage(item, 0x4B2, 0, (LPARAM)StringTable::LoadString(label, NULL, "D:\\ra2mdpost\\Init.CPP", 0x4E5));
				return(0);
			}
			break;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x686: {
					CampaignPick * pick = (CampaignPick *)GetWindowLong(window, 8);
					if (pick) {
						pick->Choice = -1;
						pick->Done = true;
						return(0);
					}
					break;
				}

				case 0x40E:
					if (HIWORD(wparam) == 0) {
						CampaignPick * pick = (CampaignPick *)GetWindowLong(window, 8);
						if (pick) {
							HWND list = GetDlgItem(window, 0x455);
							if (list) {
								pick->Choice = SendMessage(list, LB_GETCURSEL, 0, 0);
								pick->Done = true;
							}
						}
						HWND item = GetDlgItem(window, 0x50F);
						if (item) {
							Options.Difficulty = SendMessage(item, 0x400, 0, 0);
							return(0);
						}
					}
					break;
			}
			break;

		case WM_NCHITTEST:
			if (DAT_00A8F7B0 == NULL) {
				HWND child = Child_At(window, lparam);
				if (child) {
					int id = GetDlgCtrlID(child);
					if (DAT_00A8F7A8 != id) {
						SendDlgItemMessage(window, DAT_00A8F7A8, 0x4D5, 0, 0);
						SendDlgItemMessage(window, DAT_00A8F7A8, 0x4D4, 0, 0);
						DAT_00A8F7A0 = AudioGetTime() + 500;
						DAT_00825C20 = -1;
						DAT_00A8F7A8 = 0;
					}
					if (id == 0x6EA) {
						if (DAT_00A8F7A8 != id) {
							DAT_00825C20 = DAT_00825C78;
							SendDlgItemMessage(window, id, 0x4D3, 0, 0);
							DAT_00A8F7A8 = id;
						}
					} else if (id == 0x6EC) {
						if (DAT_00A8F7A8 != id) {
							DAT_00825C20 = DAT_00825C74;
							SendDlgItemMessage(window, id, 0x4D3, 0, 0);
							DAT_00A8F7A8 = id;
						}
					} else if (id == 0x6EB) {
						if (DAT_00A8F7A8 != id) {
							DAT_00825C20 = DAT_00825C7C;
						}
						SendDlgItemMessage(window, 0x6EB, 0x4D3, 0, 0);
						DAT_00A8F7A8 = 0x6EB;
					}
				} else if (DAT_00A8F7A8) {
					SendDlgItemMessage(window, DAT_00A8F7A8, 0x4D5, 0, 0);
					SendDlgItemMessage(window, DAT_00A8F7A8, 0x4D4, 0, 0);
				}
			}
			break;

		case WM_LBUTTONDOWN: {
			HWND child = Child_At(window, lparam);
			if (child) {
				int id = GetDlgCtrlID(child);
				if (id == 0x6EA || id == 0x6EC || id == 0x6EB) {
					VocClass::PlayGlobal(Rules->GUIMainButtonSound, 1.0f, 0x2000);
					DAT_00A8F7B0 = child;
					SetCapture(window);
				}
			}
			break;
		}

		case WM_LBUTTONUP: {
			HWND child = Child_At(window, lparam);
			if (child) {
				int id = GetDlgCtrlID(child);
				if (child == DAT_00A8F7B0) {
					CampaignPick * pick = (CampaignPick *)GetWindowLong(window, 8);
					if (pick) {
						if (id == 0x6EA) {
							pick->Choice = CampaignClass::From_Name(DAT_00825C68);
							pick->Done = true;
						} else if (id == 0x6EC) {
							pick->Choice = CampaignClass::From_Name(DAT_00825C6C);
							pick->Done = true;
						} else if (id == 0x6EB) {
							pick->Choice = CampaignClass::From_Name(DAT_00825C70);
							pick->Done = true;
						}
						if (pick->Done) {
							ScenarioClass::WasGameSaved = false;
							SendDlgItemMessage(window, DAT_00A8F7A8, 0x4D5, 0, 0);
							SendDlgItemMessage(window, DAT_00A8F7A8, 0x4D4, 0, 0);
							HWND item = GetDlgItem(window, 0x50F);
							if (item) {
								Options.Difficulty = SendMessage(item, 0x400, 0, 0);
							}
							if (DAT_00825C20 != -1) {
								DAT_00A8F300.Stop();
								VocClass::PlayGlobal(DAT_00825C20, 1.0f, 0x2000, &DAT_00A8F300);
								DAT_00825C20 = -1;
							}
						}
					}
				} else if (id == 0x6EA || id == 0x6EC || id == 0x6EB) {
					if (DAT_00A8F7A8) {
						SendDlgItemMessage(window, DAT_00A8F7A8, 0x4D5, 0, 0);
						SendDlgItemMessage(window, DAT_00A8F7A8, 0x4D4, 0, 0);
					}
					SendDlgItemMessage(window, id, 0x4D5, 0, 0);
					SendDlgItemMessage(window, id, 0x4D3, 0, 0);
					DAT_00A8F7A8 = id;
				} else if (DAT_00A8F7A8) {
					SendDlgItemMessage(window, DAT_00A8F7A8, 0x4D5, 0, 0);
					SendDlgItemMessage(window, DAT_00A8F7A8, 0x4D4, 0, 0);
					DAT_00A8F7A8 = 0;
				}
			} else if (DAT_00A8F7A8) {
				SendDlgItemMessage(window, DAT_00A8F7A8, 0x4D5, 0, 0);
				SendDlgItemMessage(window, DAT_00A8F7A8, 0x4D4, 0, 0);
				DAT_00A8F7A8 = 0;
			}
			if (GetCapture() == window) {
				ReleaseCapture();
			}
			DAT_00A8F7B0 = NULL;
			break;
		}

		case 0x497: {
			DAT_00825C74 = VocClass::FindIndex("SovietCampaignSelect");
			DAT_00825C78 = VocClass::FindIndex("AlliedCampaignSelect");
			DAT_00825C7C = VocClass::FindIndex("BootCampSelect");

			HWND list = GetDlgItem(window, 0x455);
			if (DAT_00A8F7AD) {
				if (list) {
					for (int index = 0; index < Campaigns.Count(); index++) {
						SendMessage(list, 0x4CD, 0, (LPARAM)Campaigns[index]->Description);
					}
					SendMessage(list, LB_SETCURSEL, 0, 0);
				}
			} else {
				ShowWindow(list, SW_HIDE);
				HWND ok = GetDlgItem(window, 0x40E);
				ShowWindow(ok, SW_HIDE);
				EnableWindow(ok, FALSE);
			}

			HWND icon = GetDlgItem(window, 0x7A7);
			if (icon) {
				SendMessage(icon, 0x4B2, 0, (LPARAM)StringTable::LoadString("STT:AlliedCampaignIcon", NULL, "D:\\ra2mdpost\\Init.CPP", 0x4A6));
			}
			icon = GetDlgItem(window, 0x7A8);
			if (icon) {
				SendMessage(icon, 0x4B2, 0, (LPARAM)StringTable::LoadString("STT:SovietCampaignIcon", NULL, "D:\\ra2mdpost\\Init.CPP", 0x4AB));
			}

			HWND item = GetDlgItem(window, 0x50F);
			if (item) {
				PostMessage(item, 0x4AC, 0, 0);
				PostMessage(item, 0x406, 1, 0x20000);
				PostMessage(item, 0x405, 1, Options.Difficulty);
			}

			SendDlgItemMessage(window, 0x6EA, 0x4D5, 0, 0);
			SendDlgItemMessage(window, 0x6EA, 0x4D4, 0, 0);
			SendDlgItemMessage(window, 0x6EC, 0x4D5, 0, 0);
			SendDlgItemMessage(window, 0x6EC, 0x4D4, 0, 0);
			SendDlgItemMessage(window, 0x6EB, 0x4D5, 0, 0);
			SendDlgItemMessage(window, 0x6EB, 0x4D4, 0, 0);

			item = GetDlgItem(window, 0x6EA);
			if (item) {
				PostMessage(item, 0x4D7, 0, (LPARAM)window);
			}
			item = GetDlgItem(window, 0x6EC);
			if (item) {
				PostMessage(item, 0x4D7, 0, (LPARAM)window);
				return(0);
			}
			break;
		}

		case 0x4D8:
			if (wparam == 0) {
				SendDlgItemMessage(window, DAT_00A8F7A8, 0x4D4, 0, 0);
				return(0);
			}
			break;
	}
	return(0);
}

extern CCINIClass SettingsINI;

// FUNCTION: GAMEMD 0x0052F3F0
bool Start_Network_Session(void)
{
	if (PacketTransport != NULL) {
		delete PacketTransport;
		PacketTransport = NULL;
	}

	for (int house = 0; house < HouseTypes.Count(); house++) {
		HouseTypes[house]->Read_INI(*RuleINI);
	}

	if (PacketTransport == NULL) {
		PacketTransport = new UDPInterfaceClass;
	}

	Session.CommProtocol = COMM_PROTOCOL_MULTI_E_COMP;
	PacketTransport->Open_Socket(0);
	Ipx.Set_Timing(30, (unsigned int)-1, 600, true);
	DebugString("About to initialise the network code\n");
	bool success = Init_Network();
	PacketTransport->Start_Listening();

	memset(Session.PlayerPorts, 0, sizeof(Session.PlayerPorts));
	Session.unknown_3078 = false;
	Session.unknown_306C = false;
	Session.PacketRouterPort = 0;
	Session.unknown_306E = 0;
	Session.unknown_308C = 0;
	Session.FallbackHost = -1;
	Session.RouterResponseTime = 20;
	Session.unknown_30A0 = 0;
	Session.unknown_30A4 = 0;
	Session.unknown_30A8 = -1;
	memset(Session.ConnectionPairs, 0, sizeof(Session.ConnectionPairs));
	memset(Session.ConnectionResults, -1, sizeof(Session.ConnectionResults));
	memset(Session.unknown_2E18, 0, sizeof(Session.unknown_2E18));
	memset(Session.PlayerPortBase, 0, sizeof(Session.PlayerPortBase));
	Session.NumConnectionPairs = 0;

	if (Session.ForcePortBase) {
		Session.PortBase = Session.ForcePortBase;
	} else if (Session.unknown_3018) {
		Session.PortBase += 7;
		if (Session.PortBase >= 1950) {
			Session.PortBase = 1250;
		}
		Session.unknown_3018 = false;
	}

	RawFileClass file("RA2MD.INI");
	SettingsINI.Put_Int("MultiPlayer", "PortBase", Session.PortBase, 0);
	SettingsINI.Put_Int("MultiPlayer", "PortPool", FirewallHelper.Port, 0);
	SettingsINI.Save(file, false);
	OwnerTalk.Reset();
	Session.NetOpen = true;
	return(success);
}

// FUNCTION: GAMEMD 0x0052F610
void Anim_Init(void)
{
	Initialize_Options();
	Set_Option(OPTION_PLAY_FROM_MIXFILE);
}

extern unsigned char DAT_00A8ED6B;
int AudioRecordingMode;
extern unsigned char DAT_0089E3A0;
namespace Game { extern unsigned char EnableMPSyncDebug; }
extern bool DAT_00A8EDDC;
extern int DAT_00B77E18;
extern unsigned char DAT_008175B0;
extern unsigned char DAT_0089F978;
extern bool DAT_00A8ED64;
void __fastcall FUN_00734F50(int value);
void __fastcall FUN_00734F80(int value);
void __fastcall FUN_007B2720(int value);

// FUNCTION: GAMEMD 0x0052F620
bool Parse_Command_Line(int argc, char * argv[])
{
	Special.Init();
	Debug_Map = false;

	for (int index = 1; index < argc; index++) {
		char * string = strupr(argv[index]);

		if (stricmp("-jabber", string) == 0) {
			FUN_00734F50(1);
			continue;
		}
		if (stricmp("-str", string) == 0) {
			FUN_00734F80(1);
			continue;
		}
		if (stricmp("-nostr", string) == 0) {
			FUN_00734F80(0);
			continue;
		}
		if (stricmp("-noaudio", string) == 0) {
			AudioAllowed = 0;
			continue;
		}
		if (stricmp("-record", string) == 0) {
			AudioRecordingMode = 1;
			continue;
		}
		if (stricmp("-play", string) == 0) {
			AudioRecordingMode = 2;
			continue;
		}

		if (stricmp("/?", string) == 0 || stricmp("-?", string) == 0 || stricmp("-h", string) == 0 || stricmp("/h", string) == 0) {
			_putws(StringTable::LoadString("TXT_OPTION_HELP_01", NULL, "D:\\ra2mdpost\\Init.CPP", 0xD56));
			_putws(StringTable::LoadString("TXT_OPTION_HELP_02", NULL, "D:\\ra2mdpost\\Init.CPP", 0xD57));
			_putws(StringTable::LoadString("TXT_OPTION_HELP_03", NULL, "D:\\ra2mdpost\\Init.CPP", 0xD58));
			_putws(StringTable::LoadString("TXT_OPTION_HELP_04", NULL, "D:\\ra2mdpost\\Init.CPP", 0xD59));
			_putws(StringTable::LoadString("TXT_OPTION_HELP_05", NULL, "D:\\ra2mdpost\\Init.CPP", 0xD5A));
			_putws(StringTable::LoadString("TXT_OPTION_HELP_06", NULL, "D:\\ra2mdpost\\Init.CPP", 0xD5B));
			return(false);
		}

		if (Obfuscate(string) == 0xD95C68A2) {
			Special.IsFromInstall = true;
			continue;
		}

		if (strstr(string, "-CD")) {
			CD::Override_Swap(true);
			CDFileClass::Set_Search_Drives(&string[3]);
			continue;
		}

		if (strstr(string, "-DESTNET")) {
			NetNumType net;
			NetNodeType node;

			int i = 0;
			char * p = strtok(string + 8, ".");
			while (p) {
				int x;
				sscanf(p, "%x", &x);
				if (i < 4) {
					net[i] = (char)x;
				} else {
					node[i-4] = (char)x;
				}
				i++;
				p = strtok(NULL, ".");
			}

			if (i >= 4) {
				Session.IsBridge = 1;
				memset(node, 0xff, 6);
				Session.BridgeNet = IPXAddressClass(net, node, 0);
			}
			continue;
		}

		if (strstr(string, "-SOCKET")) {
			unsigned short socket;
			socket = (unsigned short)(atoi(string + strlen("SOCKET")));
			socket += (unsigned short)0x4000;
			if (socket >= 0x4000 && socket < 0x8000) {
				Ipx.Set_Socket(socket);
			}
			continue;
		}

		FUN_007B2720(0);

		if (strstr(string, "-MPDEBUG")) {
			Game::EnableMPSyncDebug = true;
			Session.EnableMultiplayerDebug = true;
		}

		if (strstr(string, "-DROP=")) {
			FUN_007B2720((unsigned short)atoi(string + strlen("-DROP=")));
			continue;
		}

		if (strstr(string, "-SPEEDCONTROL")) {
			DAT_00A8EDDC = true;
		}
		if (strstr(string, "-DLINK1")) {
			DAT_00B77E18 = 1;
		}
		if (strstr(string, "-NETGEAR")) {
			DAT_00B77E18 = 2;
		}
		if (strstr(string, "-NOROUTER")) {
			Session.UsePacketRouter = false;
		}

		if (strstr(string, "-STEALTH")) {
			Session.NetStealth = true;
			continue;
		}
		if (strstr(string, "-MESSAGES")) {
			Session.NetProtect = false;
			continue;
		}
		if (strstr(string, "-ATTRACT")) {
			Session.Attract = true;
			continue;
		}

		if (isdigit(string[1])) {
			sscanf(string, "-%dX%d", &Options.ScreenWidth, &Options.ScreenHeight);
			continue;
		}
		if (strcmp(string, "-480") == 0) {
			Options.ScreenHeight = 480;
			continue;
		}
		if (strcmp(string, "-16") == 0) {
			HicolorFlag = true;
			continue;
		}
		if (stricmp(string, "-WIN") == 0) {
			WindowedMode = true;
			continue;
		}

		if (strnicmp(string, "-X", strlen("-O")) == 0) {
			string += strlen("-X");
			while (*string) {
				char code = *string++;
				switch (toupper(code)) {
					case 'Q':
						DAT_00A8ED64 = true;
						break;
					default:
						_putws(StringTable::LoadString("TXT_INVALID", NULL, "D:\\ra2mdpost\\Init.CPP", 0xE94));
						return(false);
				}
			}
			continue;
		}
	}
	return(true);
}

void __fastcall Fill_Surface_Rect(Surface * surface, Rect const * rect, bool flag);

extern RandomStraw CryptRandom;
int __fastcall FUN_0053E720(void);

extern int DAT_00A8ED98;
// FUNCTION: GAMEMD 0x0052FC20
void Init_Random(void)
{
	DebugString("Init random number\n");
	if (Session.LoadGame || Session.Play || FUN_0053E720()) {
		Scen->RandomNumber = Seed;
		NonCriticalRandomNumber = Seed;
		DebugString("Seed is %08x\n", Seed);
		return;
	}

	if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
		SYSTEMTIME t;
		GetSystemTime(&t);
		CryptRandom.Seed_Byte(t.wMilliseconds);
		CryptRandom.Seed_Bit(t.wSecond);
		CryptRandom.Seed_Bit(t.wSecond>>1);
		CryptRandom.Seed_Bit(t.wSecond>>2);
		CryptRandom.Seed_Bit(t.wSecond>>3);
		CryptRandom.Seed_Bit(t.wSecond>>4);
		CryptRandom.Seed_Bit(t.wMinute);
		CryptRandom.Seed_Bit(t.wMinute>>1);
		CryptRandom.Seed_Bit(t.wMinute>>2);
		CryptRandom.Seed_Bit(t.wMinute>>3);
		CryptRandom.Seed_Bit(t.wMinute>>4);
		CryptRandom.Seed_Bit(t.wHour);
		CryptRandom.Seed_Bit(t.wDay);
		CryptRandom.Seed_Bit(t.wDayOfWeek);
		CryptRandom.Seed_Bit(t.wMonth);
		CryptRandom.Seed_Bit(t.wYear);

		if (CustomSeed != 0) {
			Seed = CustomSeed;
		} else {
			CryptRandom.Get(&Seed, sizeof(Seed));
			Seed = GetTickCount();
		}
	}

	DebugString("Seed is %08x\n", Seed);
	Scen->RandomNumber = Seed;
	NonCriticalRandomNumber = Seed;
}

// FUNCTION: GAMEMD 0x0052FEC0
void __fastcall Darken_Surface(Surface * surface, bool flag)
{
	if (surface == NULL) {
		surface = HiddenSurface;
	}
	surface->Fill(0);
	int width = surface->Get_Width();
	int height = surface->Get_Height();
	Rect rect(0, 0, width, height);
	BSurface * image = new BSurface(width, height, 2);
	Fill_Surface_Rect(image, &rect, 0);
	surface->Blit_From(*image, false, true);
	delete image;
	if (flag) {
		Update_Visible_Surface(false, surface);
	}
}

// FUNCTION: GAMEMD 0x0052FF90
void Load_Title_Page(const char * name, bool visible)
{
	HiddenSurface->Fill(0);
	Load_Title_Screen(name, HiddenSurface, &CCPalette);
	if (visible)
		Update_Visible_Surface(true, HiddenSurface);
}

// FUNCTION: GAMEMD 0x0052FFD0
void Blank_Hidden_Surface(bool visible)
{
	HiddenSurface->Fill(0);
	if (visible)
		Update_Visible_Surface(true, HiddenSurface);
}

// FUNCTION: GAMEMD 0x00530000
bool Init_Expansion_Files(void)
{
	HANDLE handle;
	WIN32_FIND_DATA ff;
	MFCD * ptr;

	handle = FindFirstFile("ECACHE*.MIX", &ff);
	while (handle != INVALID_HANDLE_VALUE) {
		if ((ff.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_TEMPORARY)) == 0) {
			ptr = new MFCD(ff.cFileName, &FastKey);
			if (ptr != NULL) {
				ExpandMix.Add(ptr);
				ptr->Cache();
			}
		}
		if (FindNextFile(handle, &ff) == false) {
			break;
		}
	}
	if (handle != INVALID_HANDLE_VALUE) {
		FindClose(handle);
	}

	handle = FindFirstFile("ELOCAL*.MIX", &ff);
	while (handle != INVALID_HANDLE_VALUE) {
		if ((ff.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_TEMPORARY)) == 0) {
			ptr = new MFCD(ff.cFileName, &FastKey);
			if (ptr != NULL) {
				ExpandMix.Add(ptr);
			}
		}
		if (FindNextFile(handle, &ff) == false) {
			break;
		}
	}
	if (handle != INVALID_HANDLE_VALUE) {
		FindClose(handle);
	}
	return(true);
}

extern MFCD * DAT_00884DF8;
extern MFCD * DAT_00884DFC;
extern MFCD * DAT_00884E48;
extern MFCD * DAT_00884E4C;
extern MFCD * DAT_00884E50;
extern MFCD * DAT_00884E54;

// FUNCTION: GAMEMD 0x005301A0
bool Init_Bootstrap_Mixfiles(void)
{
	int index;
	char name[64];
	MFCD * expand;
	DiskID temp;

	temp = CD::Get_Required_Disk();
	CD::Set_Required_Disk(DISK_LOCAL);

	for (index = 99; index >= 0; index--) {
		sprintf(name, "EXPANDMD%02d.MIX", index);
		if (RawFileClass(name).Is_Available()) {
			expand = new MFCD(name, &FastKey);
			if (expand != NULL) {
				ExpandMix.Add(expand);
				DebugStringNoPrefix(" %s", name);
			}
		}
	}

	DAT_00884DF8 = new MFCD("RA2MD.MIX", &FastKey);
	if (DAT_00884DF8 == NULL) {
		return(false);
	}
	DAT_00884DFC = new MFCD("RA2.MIX", &FastKey);
	if (DAT_00884DFC == NULL) {
		return(false);
	}

	DebugStringNoPrefix(" CACHE.MIX");
	DAT_00884E48 = new MFCD("CACHEMD.MIX", &FastKey);
	if ((DAT_00884E48 == NULL) || (MFCD::Cache("CACHEMD.MIX") == false)) {
		return(false);
	}

	DebugStringNoPrefix(" CACHE.MIX");
	DAT_00884E4C = new MFCD("CACHE.MIX", &FastKey);
	if ((DAT_00884E4C == NULL) || (MFCD::Cache("CACHE.MIX") == false)) {
		return(false);
	}

	DebugStringNoPrefix(" CACHE.MIX");
	DAT_00884E50 = new MFCD("LOCALMD.MIX", &FastKey);
	if (DAT_00884E50 == NULL) {
		return(false);
	}
	DAT_00884E54 = new MFCD("LOCAL.MIX", &FastKey);
	if (DAT_00884E54 == NULL) {
		return(false);
	}

	DebugStringNoPrefix(" LOCAL.MIX");
	CD::Set_Required_Disk(temp);
	return(true);
}

extern MFCD * DAT_00884E38;
extern MFCD * DAT_00884E3C;
extern MFCD * DAT_00884E40;
extern MFCD * DAT_00884E44;
extern MFCD * DAT_00884E18;
extern MFCD * DAT_00884E14;
extern MFCD * DAT_00884E28;
extern MFCD * DAT_00884E24;
extern MFCD * DAT_00884E60;
extern MFCD * DAT_00884E64;
extern MFCD * DAT_00884DD8;
extern MFCD * DAT_0087E738;
extern MFCD * DAT_00884E2C;
extern DynamicVectorClass<MFCD *> ExpandSideMix;
extern DynamicVectorClass<MFCD *> MoviesMixList;

#include "filesystem.h"

unsigned char * FileSystem::GRFXTXT_PAL;
SHPStruct * FileSystem::GRFXTXT_SHP;
ConvertClass * FileSystem::GRFXTXT_Convert;

// FUNCTION: GAMEMD 0x00530460
bool Init_Secondary_Mixfiles(void)
{
	char name[260];
	int cd;

	if (CCFileClass("CONQMD.MIX").Is_Available()) {
		DAT_00884E38 = new MFCD("CONQMD.MIX", &FastKey);
	}
	DebugStringNoPrefix(" CONQMD.MIX");
	if (DAT_00884E38 == NULL) return false;

	if (DAT_00884E18 != NULL) {
		delete DAT_00884E18;
	}
	MFCD * mix = new MFCD("GENERMD.MIX", &FastKey);
	DAT_00884E18 = mix;
	mix->Cache();
	if (DAT_00884E14 != NULL) {
		delete DAT_00884E14;
	}
	DAT_00884E14 = new MFCD("GENERIC.MIX", &FastKey);
	DAT_00884E14->Cache();
	if (DAT_00884E28 != NULL) {
		delete DAT_00884E28;
	}
	DAT_00884E28 = new MFCD("ISOGENMD.MIX", &FastKey);
	if (DAT_00884E24 != NULL) {
		delete DAT_00884E24;
	}
	DAT_00884E24 = new MFCD("ISOGEN.MIX", &FastKey);

	if (CCFileClass("CONQUER.MIX").Is_Available()) {
		DAT_00884E3C = new MFCD("CONQUER.MIX", &FastKey);
	}
	DebugStringNoPrefix(" CONQUER.MIX");
	if (DAT_00884E3C == NULL) return false;
	if (CCFileClass("CAMEOMD.MIX").Is_Available()) {
		DAT_00884E40 = new MFCD("CAMEOMD.MIX", &FastKey);
	}
	DebugStringNoPrefix(" CAMEOMD.MIX");
	if (DAT_00884E40 == NULL) return false;
	if (CCFileClass("CAMEO.MIX").Is_Available()) {
		DAT_00884E44 = new MFCD("CAMEO.MIX", &FastKey);
	}
	DebugStringNoPrefix(" CAMEO.MIX");
	if (DAT_00884E44 == NULL) return false;

	cd = CD::Get_Current_Disk(60) + 1;
	if (CD::Is_Override_Swap() == true) {
		strcpy(name, "MAPSMD*.MIX");
		if (CDFileClass::Find_First_File(name) == true) {
			DebugStringNoPrefix(" %s", name);
			DAT_00884E60 = new MFCD(name, &FastKey);
			while (CDFileClass::Find_Next_File(name) == true) {
				DebugStringNoPrefix(" %s", name);
				MFCD * mix = new MFCD(name, &FastKey);
				if (mix != NULL) {
					ExpandSideMix.Add(mix);
				}
			}
			CDFileClass::Find_Close();
		} else {
			strcpy(name, "MAPS*.MIX");
			if (CDFileClass::Find_First_File(name) == true) {
				DebugStringNoPrefix(" %s", name);
				DAT_00884E64 = new MFCD(name, &FastKey);
				while (CDFileClass::Find_Next_File(name) == true) {
					DebugStringNoPrefix(" %s", name);
					MFCD * mix = new MFCD(name, &FastKey);
					if (mix != NULL) {
						ExpandSideMix.Add(mix);
					}
				}
				CDFileClass::Find_Close();
			}
		}
	} else {
		sprintf(name, "MAPSMD%02d.MIX", cd);
		if (CCFileClass(name).Is_Available()) {
			DAT_00884E60 = new MFCD(name, &FastKey);
		}
		DebugStringNoPrefix(" %s", name);
		sprintf(name, "MAPS%02d.MIX", cd);
		if (CCFileClass(name).Is_Available()) {
			DAT_00884E64 = new MFCD(name, &FastKey);
		}
		DebugStringNoPrefix(" %s", name);
	}
	if (DAT_00884E60 == NULL) return false;

	if (CCFileClass("MULTIMD.MIX").Is_Available()) {
		DAT_00884DD8 = new MFCD("MULTIMD.MIX", &FastKey);
	}
	DebugStringNoPrefix(" MULTIMD.MIX");
	if (DAT_00884DD8 == NULL) return false;

	if (CCFileClass("THEMEMD.MIX").Is_Available()) {
		DebugString("     Initializing ThemesMD.MIX\n");
		ScoresMix = new MFCD("THEMEMD.MIX", &FastKey);
	} else if (CCFileClass("THEME.MIX").Is_Available()) {
		DebugString("     Initializing Themes.MIX\n");
		ScoresMix = new MFCD("THEME.MIX", &FastKey);
	}
	DebugStringNoPrefix(" THEME.MIX");
	ScoresPresent = true;
	Theme.Scan();

	if (CD::Is_Override_Swap() == true) {
		strcpy(name, "MOVMD*.MIX");
		if (RawFileClass("MOVIES01.MIX").Is_Available()) {
			strcpy(name, "MOVIES*.MIX");
		}
		if (RawFileClass("MIXFILES\\MOVIES01.MIX").Is_Available()) {
			strcpy(name, "MIXFILES\\MOVIES*.MIX");
		}
		if (RawFileClass("MOVMD01.MIX").Is_Available()) {
			strcpy(name, "MOVMD*.MIX");
		}
		if (RawFileClass("MIXFILES\\MOVMD01.MIX").Is_Available()) {
			strcpy(name, "MIXFILES\\MOVMD*.MIX");
		}
		if (RawFileClass("MOVMD03.MIX").Is_Available()) {
			strcpy(name, "MOVMD*.MIX");
		}
		if (RawFileClass("MIXFILES\\MOVMD03.MIX").Is_Available()) {
			strcpy(name, "MIXFILES\\MOVMD*.MIX");
		}
		if (CDFileClass::Find_First_File(name) == true) {
			DebugStringNoPrefix(" %s", name);
			DAT_00884E2C = new MFCD(name, &FastKey);
			while (CDFileClass::Find_Next_File(name) == true) {
				DebugStringNoPrefix(" %s", name);
				MFCD * mix = new MFCD(name, &FastKey);
				if (mix != NULL) {
					MoviesMixList.Add(mix);
				}
			}
			CDFileClass::Find_Close();
		} else {
			strcpy(name, "MOVIES*.MIX");
			DebugStringNoPrefix(" %s", name);
			DAT_00884E2C = new MFCD(name, &FastKey);
			while (CDFileClass::Find_Next_File(name) == true) {
				DebugStringNoPrefix(" %s", name);
				MFCD * mix = new MFCD(name, &FastKey);
				if (mix != NULL) {
					MoviesMixList.Add(mix);
				}
			}
			CDFileClass::Find_Close();
		}
	} else {
		sprintf(name, "MOVMD%02d.MIX", cd);
		if (CCFileClass(name).Is_Available()) {
			DAT_00884E2C = new MFCD(name, &FastKey);
		} else {
			sprintf(name, "MOVIES%02d.MIX", cd);
			if (CCFileClass(name).Is_Available()) {
				DAT_00884E2C = new MFCD(name, &FastKey);
			}
		}
		DebugStringNoPrefix(" %s", name);
	}
	return DAT_00884E2C ? true : false;
}


extern VoxelDataStruct DropPodVoxel;

static bool Init_One_Time_Systems(void)
{
	Call_Back();

	Map.One_Time();
	Options.One_Time();
	Session.One_Time();
	ObjectTypeClass::One_Time();
	BuildingTypeClass::One_Time();
	ObjectTypeClass::One_Time();
	ObjectTypeClass::One_Time();
	ObjectTypeClass::One_Time();
	UnitTypeClass::One_Time();
	ObjectTypeClass::One_Time();
	ObjectTypeClass::One_Time();
	AircraftTypeClass::One_Time();
	HouseClass::One_Time();
	SpotLightClass::One_Time();
	IonBlastClass::One_Time();

	CCFileClass dropvxl("DPOD.VXL");
	DropPodVoxel.VoxLib = new VoxelLibrary(dropvxl);
	if (DropPodVoxel.VoxLib == NULL) {
		DebugString("Failed to create VoxLib!\n");
		return(false);
	}

	CCFileClass dropmot("DPOD.HVA");
	DropPodVoxel.MotLib = new MotionLibrary(dropmot);
	if (DropPodVoxel.MotLib == NULL) {
		DebugString("Failed to create MotLib!\n");
		return(false);
	}

	return(true);
}

#include "bitfont.h"




static ShapeSet const * Load_Mouse_Shapes(bool & allocated)
{
	return static_cast<ShapeSet const *>(FileSystem::LoadWholeFileEx("MOUSE.SHA", allocated));
}

// FUNCTION: GAMEMD 0x005312A0
void FUN_005312A0(void)
{
	CCFileClass file("GLSMD.PAL");
	PaletteClass * pal = NULL;
	SHPStruct * shp = NULL;
	ConvertClass * convert = NULL;

	if (file.Is_Available()) {
		pal = (PaletteClass *)Load_Alloc_Data(file);
		file.Close();
		for (int index = 0; index < 256; index++) {
			(*pal)[index] = RGBClass(
				(unsigned char)((*pal)[index].Get_Red() << 2),
				(unsigned char)((*pal)[index].Get_Green() << 2),
				(unsigned char)((*pal)[index].Get_Blue() << 2));
		}
		if (pal != NULL) {
			convert = new ConvertClass(*pal, GamePalette, *VisibleSurface, 1, false);
			if (convert != NULL) {
				shp = (SHPStruct *)FileSystem::LoadFile(VideoModeWidth == 640 ? "GLSSMD.SHP" : "GLSLMD.SHP", false);
			}
		}
	}

	RECT client;
	GetClientRect(MainWindow, &client);
	Rect bounds(0, 0, client.right - client.left, client.bottom - client.top);
	if (shp != NULL) {
		Point2D pt((bounds.Width - shp->Get_Width()) / 2, (bounds.Height - shp->Get_Height()) / 2);
		Draw_Shape(*HiddenSurface, *convert, (ShapeSet *)shp, 0, pt, bounds);
	}

	Point2D textpt;
	wchar_t const * text = StringTable::LoadString("TXT_COPYRIGHT", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1342);
	BitFont * font = Font_From_TPF((TextPrintType)0x16);
	textpt.X = 0;
	textpt.Y = bounds.Height - 40;
	if (font) {
		textpt.X = bounds.Width - font->String_Pixel_Width(text, 0) - 10;
	}
	Fancy_Text_Print_Wide(text, HiddenSurface, &bounds, &textpt, 0xFFFF, 0, (TextPrintType)0x16);

	text = StringTable::LoadString("GUI:WWBrand", NULL, "D:\\ra2mdpost\\Init.CPP", 0x134D);
	if (font) {
		textpt.X = bounds.Width - font->String_Pixel_Width(text, 0) - 10;
		textpt.Y = textpt.Y + font->field_1C + 3;
	}
	Fancy_Text_Print_Wide(text, HiddenSurface, &bounds, &textpt, 0xFFFF, 0, (TextPrintType)0x16);

	text = StringTable::LoadString("GUI:LoadingEx", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1357);
	textpt.X = 10;
	textpt.Y = 10;
	Fancy_Text_Print_Wide(text, HiddenSurface, &bounds, &textpt, 0xFFFF, 0, (TextPrintType)0x16);

	text = StringTable::LoadString("GUI:TradeMarkTop", NULL, "D:\\ra2mdpost\\Init.CPP", 0x135E);
	textpt.X = 10;
	textpt.Y = bounds.Height - 40;
	Fancy_Text_Print_Wide(text, HiddenSurface, &bounds, &textpt, 0xFFFF, 0, (TextPrintType)0x16);

	text = StringTable::LoadString("GUI:TradeMarkBottom", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1365);
	textpt.X = 10;
	textpt.Y = textpt.Y + font->field_1C + 3;
	Fancy_Text_Print_Wide(text, HiddenSurface, &bounds, &textpt, 0xFFFF, 0, (TextPrintType)0x16);

	Update_Visible_Surface(true, HiddenSurface);
	DAT_00A8F788 = AudioGetTime() + 5000;

	if (pal != NULL) {
		delete pal;
	}
	if (shp != NULL) {
		delete shp;
	}
	if (convert != NULL) {
		delete convert;
	}
}

// FUNCTION: GAMEMD 0x00531680
bool Init_Bulk_Data(void)
{
	if (DAT_00884E38 == NULL || !DAT_00884E38->Cache()) {
		return(false);
	}
	if (DAT_00884E3C == NULL || !DAT_00884E3C->Cache()) {
		return(false);
	}
	if (DAT_00884E40 == NULL || !DAT_00884E40->Cache()) {
		return(false);
	}
	if (DAT_00884E44 == NULL || !DAT_00884E44->Cache()) {
		return(false);
	}

	Call_Back();
	return(Init_One_Time_Systems());
}

extern int DAT_00A8EC90;

// FUNCTION: GAMEMD 0x005318C0
bool Save_Recording_Values(CCFileClass & file)
{
	DebugString("Saving recording values for scenario : %s\n", Scen->ScenarioName);
	file.Write(&BuildLevel, sizeof(BuildLevel));
	file.Write(&Seed, sizeof(Seed));
	file.Write(&Scen->Scenario, sizeof(Scen->Scenario));
	file.Write(Scen->ScenarioName, sizeof(Scen->ScenarioName));
	file.Write(&DAT_00A8EC90, sizeof(DAT_00A8EC90));
	file.Write(&Special, 4);
	file.Write(&Options, sizeof(OptionsClass));
	return(true);
}

// FUNCTION: GAMEMD 0x00531960
bool Load_Recording_Values(CCFileClass & file)
{
	file.Read(&BuildLevel, sizeof(BuildLevel));
	file.Read(&Seed, sizeof(Seed));
	file.Read(&Scen->Scenario, sizeof(Scen->Scenario));
	file.Read(Scen->ScenarioName, sizeof(Scen->ScenarioName));
	file.Read(&DAT_00A8EC90, sizeof(DAT_00A8EC90));
	file.Read(&Special, 4);
	file.Read(&Options, sizeof(OptionsClass));
	DebugString("Loaded recording values for scenario : %s\n", Scen->ScenarioName);
	return(true);
}

char DAT_00A8F314[128];
char DAT_00A8F4A0[128];
char DAT_00A8F420[128];
char DAT_00A8F520[128];
char DAT_00A8F394[128];

// FUNCTION: GAMEMD 0x00531A00
BOOL CALLBACK Version_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	HWND handle;
	int * res;
	char buffer[256];
	char build_date[128];
	char build_number[128];
	char build_by[128];
	int cpu_type;
	bool mmx;

	int rc = UI::StandardWndProc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}

	res = (int *)GetWindowLong(window, 8);

	switch (message) {
		case 0x497:
			handle = GetDlgItem(window, 0x5B5);
			SendMessage(handle, 0x4CD, 0, (LPARAM)StringTable::LoadString("TXT_SHORT_TITLE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1630));

			sprintf(buffer, "Version %s", Version_Name());
			SendMessage(handle, 0x4C8, 0, (LPARAM)buffer);

			sprintf(buffer, "Internal Version %s", VerNum.Version_Name());
			SendMessage(handle, 0x4C8, 0, (LPARAM)buffer);

			build_date[0] = 0;
			Build_Date_String(build_date, sizeof(build_date));
			sprintf(buffer, "Release Build: %s by %s - %s", Build_Number_String(build_number, sizeof(build_number)), Build_By_String(build_by, sizeof(build_by)), build_date);
			SendMessage(handle, 0x4C8, 0, (LPARAM)buffer);

			cpu_type = 5;
			mmx = false;
			SendMessage(handle, 0x4C8, 0, (LPARAM)DAT_00A8F314);
			SendMessage(handle, 0x4C8, 0, (LPARAM)DAT_00A8F4A0);
			SendMessage(handle, 0x4C8, 0, (LPARAM)DAT_00A8F420);
			SendMessage(handle, 0x4C8, 0, (LPARAM)DAT_00A8F520);
			SendMessage(handle, 0x4C8, 0, (LPARAM)DAT_00A8F394);
			Get_CPU_Type(cpu_type, mmx, NULL, 0);
			sprintf(buffer, "MMX %s, Vendor: %s", mmx ? "Yes" : "No", &VendorID);
			SendMessage(handle, 0x4C8, 0, (LPARAM)buffer);

			Get_Language_Version(buffer);
			SendMessage(handle, 0x4C8, 0, (LPARAM)buffer);
			break;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDCANCEL:
				case IDOK:
					*res = LOWORD(wparam);
					break;
			}
			break;
	}
	return(FALSE);
}


namespace UI {
	HWND __fastcall BeginDialog(int id, DLGPROC proc, int extra);
	void __fastcall EndDialog(HWND window);
}

// FUNCTION: GAMEMD 0x00531C30
void Version_Dialog(void)
{
	HWND dialog;
	int res = 0;

	dialog = UI::BeginDialog(0xD4, (DLGPROC)Version_Dialog_Proc, 0);
	if (dialog != NULL) {
		SetWindowLong(dialog, DWL_USER, (LONG)&res);
		OwnerDraw::Display_Dialog(dialog);

		while (res == 0) {
			if (UI::Updated() == true) {
				break;
			}
			Title_Screen_Restore();
		}
		UI::EndDialog(dialog);
	}
}

char DAT_00A8F7B8[32];
void __fastcall FUN_0052B9B0(HWND dialog);

static bool Cheat_Key_Process(char chr)
{
	if (!isalnum(chr) || chr == '~') {
		memset(DAT_00A8F7B8, 0, sizeof(DAT_00A8F7B8));
		return(false);
	}

	char tmp[2];
	tmp[0] = chr;
	tmp[1] = 0;
	DebugStringNoPrefix(tmp);

	int len = strlen(DAT_00A8F7B8);
	if (len >= (int)sizeof(DAT_00A8F7B8) - 1) {
		len = 0;
		DAT_00A8F7B8[0] = 0;
	}
	DAT_00A8F7B8[len] = toupper(chr);

	for (int c = 0; c < 4; c++) {
		if (strstr(DAT_00A8F7B8, OriginalCheats[c].CheatString) != NULL) {
			*OriginalCheats[c].State = !(*OriginalCheats[c].State);
			memset(DAT_00A8F7B8, 0, sizeof(DAT_00A8F7B8));
			return(true);
		}
	}
	return(false);
}

BOOL CALLBACK Main_Menu_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

// FUNCTION: GAMEMD 0x00531CC0
int Main_Menu(unsigned int timeout)
{
	HWND dialog;
	int retval = 0x12;

	CD::Set_Required_Disk(DISK_ANY);

	dialog = UI::BeginDialog(0xE2, (DLGPROC)Main_Menu_Dialog_Proc, 0);
	if (dialog != NULL) {
		SetWindowLong(dialog, DWL_USER, (LONG)&retval);
		Center_Window_Within_Window(dialog, MainWindow);
		OwnerDraw::Display_Dialog(dialog);
		SetFocus(MainWindow);

		FUN_0052B9B0(dialog);

		do {
			if (UI::Updated()) {
				retval = 7;
			}
			Title_Screen_Restore();

			if (Keyboard->Check()) {
				int input = Keyboard->Get();
				if ((input & 0x800) == 0) {
					if (Cheat_Key_Process((char)input) == true) {
						VocClass::PlayGlobal(Rules->OptionsChanged, 1.0f, 0x2000);
						Title_Screen_Restore(true);
					}
				}
			}
		} while (retval == 0x12);

		UI::EndDialog(dialog);

		SYSTEMTIME t;
		GetSystemTime(&t);
		CryptRandom.Seed_Byte(t.wMilliseconds);
	} else {
		retval = 7;
	}

	SetFocus(MainWindow);
	return(retval);
}

// FUNCTION: GAMEMD 0x00531F60
BOOL CALLBACK Main_Menu_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int * res;

	int rc = UI::StandardWndProc(window, message, wparam, lparam);
	if (rc) {
		return(rc);
	}

	res = (int *)GetWindowLong(window, DWL_USER);

	switch (message) {
		case 0x497: {
			HWND control = GetDlgItem(window, 0x71D);
			wchar_t text[128];
			swprintf(text, L"%s %s", StringTable::LoadString("GUI:Version", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1757), Narrow_To_Wide(VerNum.Version_Name()));
			SendMessage(control, 0x4B2, 0, (LPARAM)text);
		}
		break;
		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x683: *res = 1; break;
				case 0x684: *res = 2; break;
				case 0x578: *res = 3; break;
				case 0x686: *res = 4; break;
				case 0x55C: *res = 5; break;
				case 0x3EE: *res = 6; break;
			}
			break;
		case WM_PAINT:
			HWND item = GetDlgItem(window, 0x71A);
			SendMessage(item, 0x4F0, 0, 0);
			break;
	}
	return(FALSE);
}

// FUNCTION: GAMEMD 0x00532100
void Title_Screen_Restore(bool force)
{
	if (SurfacesRestored || force) {
		SurfacesRestored = false;
		Darken_Surface(NULL, true);
		Update_Visible_Surface(false, HiddenSurface);
	}
}

// FUNCTION: GAMEMD 0x00532130
void FUN_00532130(void)
{
}

// FUNCTION: GAMEMD 0x00532140
void FUN_00532140(void)
{
}

extern char DAT_00A8F5B4[];
wchar_t DAT_00A8F654[128];
bool ShowCursorCoordinates;
void __fastcall Group_Assign(int group);
void __fastcall FUN_007311C0(int group);
void __fastcall Group_Reselect(int group);
void __fastcall Group_Select_Members(int group);
void FUN_00730AF0(void);
void FUN_00730D60(void);
void FUN_00730EA0(void);
void FUN_00730F30(void);
void FUN_00730FE0(void);
void FUN_007315A0(void);
void FUN_007318F0(void);
void Delete_Command(void);
void Command_Beacon(void);
void __fastcall Command_Planning_Mode_On(bool flag);
void __fastcall Command_Planning_Mode_Off(bool flag);
void __fastcall FUN_00732280(bool flag);
void Type_Select_Key_Down(void);
void Type_Select_Key_Up(void);
void __fastcall FUN_00733380(bool redraw);
void __fastcall FUN_007336C0(bool redraw);
void FUN_00734120(void);
BuildingClass * FUN_007342A0(void);
BuildingClass * FUN_007342B0(void);
unsigned int __fastcall Compute_Name_CRC_W(wchar_t * name);
extern int DAT_00825C88;

class CreateTeamCommandClass : public CommandClass
{
	public:
		CreateTeamCommandClass(int team) : Team(team) {}

		virtual char const * Get_Unique_Name(void) const
		{
			sprintf(DAT_00A8F5B4, "TeamCreate_%d", Team);
			return DAT_00A8F5B4;
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			swprintf(DAT_00A8F654, StringTable::LoadString("TXT_CREATE_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1815), Team);
			return DAT_00A8F654;
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1817);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			swprintf(DAT_00A8F654, StringTable::LoadString("TXT_CREATE_TEAM_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1819), Team);
			return DAT_00A8F654;
		}
		virtual void Execute(int key) const
		{
			Group_Assign(Team);
		}

	private:
		int Team;
};

class SetStructureTabCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class View4CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class SetDefenseTabCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class SetView1CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class SetInfantryTabCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class CenterBaseCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class SetUnitTabCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class CenterREventCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class ToggleRepairCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class ToggleSellCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class View1CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class TypeSelectCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual bool PreventCombinationOverride(int key) const;
		virtual bool ExtraTriggerCondition(int key) const;
		virtual bool Unknown1C(int key) const;
		virtual void Execute(int key) const;
};

class HealthNavCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual bool PreventCombinationOverride(int key) const;
		virtual void Execute(int key) const;
};

class PlanningModeCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual bool PreventCombinationOverride(int key) const;
		virtual bool ExtraTriggerCondition(int key) const;
		virtual bool Unknown1C(int key) const;
		virtual void Execute(int key) const;
};

class AllianceCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class DeployCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class GuardCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class ScatterCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class View2CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class View3CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class FollowCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class VeterancyNavCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual bool PreventCombinationOverride(int key) const;
		virtual void Execute(int key) const;
};

class CenterViewCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class PrevObjectCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class OptionsCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class SetView2CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class BeaconPlacementCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class CombatantSelectCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual bool PreventCombinationOverride(int key) const;
		virtual void Execute(int key) const;
};

class MultiplayerDebugCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class MultiplayerSyncCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class SetView3CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class SetView4CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class StopCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class AllToCheerCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class SidebarUpCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class SidebarDownCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

class NextObjectCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const;
		virtual wchar_t const * Get_Display_Name(void) const;
		virtual wchar_t const * Get_Category(void) const;
		virtual wchar_t const * Get_Description(void) const;
		virtual void Execute(int key) const;
};

inline char const * SetStructureTabCommandClass::Get_Unique_Name(void) const
{
	return "StructureTab";
}

inline wchar_t const * SetStructureTabCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_STRUCTURE_TAB", NULL, "D:\\ra2mdpost\\Init.CPP", 0x182A);
}

inline wchar_t const * SetStructureTabCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x182C);
}

inline wchar_t const * SetStructureTabCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_STRUCTURE_TAB_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x182E);
}

inline void SetStructureTabCommandClass::Execute(int key) const
{
	if (Map.Column[0].FUN_006ABAC0()) {
		Map.SetTab(0);
		BuildingClass * building = FUN_007342A0();
		if (building != NULL) {
			PlayerPtr->Manual_Place(building->Who_Can_Build_Me(false, false), building);
		}
	}
}

inline char const * SetDefenseTabCommandClass::Get_Unique_Name(void) const
{
	return "DefenseTab";
}

inline wchar_t const * SetDefenseTabCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_DEFENSE_TAB", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1844);
}

inline wchar_t const * SetDefenseTabCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1846);
}

inline wchar_t const * SetDefenseTabCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_DEFENSE_TAB_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1848);
}

inline void SetDefenseTabCommandClass::Execute(int key) const
{
	if (Map.Column[1].FUN_006ABAC0()) {
		Map.SetTab(1);
		BuildingClass * building = FUN_007342B0();
		if (building != NULL) {
			PlayerPtr->Manual_Place(building->Who_Can_Build_Me(false, false), building);
		}
	}
}

inline char const * SetInfantryTabCommandClass::Get_Unique_Name(void) const
{
	return "InfantryTab";
}

inline wchar_t const * SetInfantryTabCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_INFANTRY_TAB", NULL, "D:\\ra2mdpost\\Init.CPP", 0x185E);
}

inline wchar_t const * SetInfantryTabCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1860);
}

inline wchar_t const * SetInfantryTabCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_INFANTRY_TAB_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1862);
}

inline void SetInfantryTabCommandClass::Execute(int key) const
{
	if (Map.Column[2].FUN_006ABAC0()) {
		Map.SetTab(2);
	}
}

inline char const * SetUnitTabCommandClass::Get_Unique_Name(void) const
{
	return "UnitTab";
}

inline wchar_t const * SetUnitTabCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_UNIT_TAB", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1873);
}

inline wchar_t const * SetUnitTabCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1875);
}

inline wchar_t const * SetUnitTabCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_UNIT_TAB_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1877);
}

inline void SetUnitTabCommandClass::Execute(int key) const
{
	if (Map.Column[3].FUN_006ABAC0()) {
		Map.SetTab(3);
	}
}

class SelectTeamCommandClass : public CommandClass
{
	public:
		SelectTeamCommandClass(int team) : Team(team) {}

		virtual char const * Get_Unique_Name(void) const
		{
			sprintf(DAT_00A8F5B4, "TeamSelect_%d", Team);
			return DAT_00A8F5B4;
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			swprintf(DAT_00A8F654, StringTable::LoadString("TXT_SELECT_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1894), Team);
			return DAT_00A8F654;
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1896);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			swprintf(DAT_00A8F654, StringTable::LoadString("TXT_SELECT_TEAM_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1898), Team);
			return DAT_00A8F654;
		}
		virtual void Execute(int key) const
		{
			FUN_007311C0(Team);
		}

	private:
		int Team;
};

class AddTeamCommandClass : public CommandClass
{
	public:
		AddTeamCommandClass(int team) : Team(team) {}

		virtual char const * Get_Unique_Name(void) const
		{
			sprintf(DAT_00A8F5B4, "TeamAddSelect_%d", Team);
			return DAT_00A8F5B4;
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			swprintf(DAT_00A8F654, StringTable::LoadString("TXT_ADD_SELECT_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x18B6), Team);
			return DAT_00A8F654;
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x18B8);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			swprintf(DAT_00A8F654, StringTable::LoadString("TXT_ADD_SELECT_TEAM_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x18BA), Team);
			return DAT_00A8F654;
		}
		virtual void Execute(int key) const
		{
			Group_Select_Members(Team);
		}

	private:
		int Team;
};

class CenterTeamCommandClass : public CommandClass
{
	public:
		CenterTeamCommandClass(int team) : Team(team) {}

		virtual char const * Get_Unique_Name(void) const
		{
			sprintf(DAT_00A8F5B4, "TeamCenter_%d", Team);
			return DAT_00A8F5B4;
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			swprintf(DAT_00A8F654, StringTable::LoadString("TXT_CENTER_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x18D9), Team);
			return DAT_00A8F654;
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x18DB);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			swprintf(DAT_00A8F654, StringTable::LoadString("TXT_CENTER_TEAM_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x18DD), Team);
			return DAT_00A8F654;
		}
		virtual void Execute(int key) const
		{
			Group_Reselect(Team);
		}

	private:
		int Team;
};

class TauntCommandClass : public CommandClass
{
	public:
		TauntCommandClass(int team) : Team(team) {}

		virtual char const * Get_Unique_Name(void) const
		{
			sprintf(DAT_00A8F5B4, "Taunt_%d", Team);
			return DAT_00A8F5B4;
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			swprintf(DAT_00A8F654, StringTable::LoadString("TXT_TAUNT_NUMBER", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1900), Team);
			return DAT_00A8F654;
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_TAUNT", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1905);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			swprintf(DAT_00A8F654, StringTable::LoadString("TXT_TAUNT_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1909), Team);
			return DAT_00A8F654;
		}
		virtual void Execute(int key) const
		{
			if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
				if (!Session.MultiplayerObserver) {
					int now = timeGetTime();
					if (DAT_00825C88 == -1 || now - DAT_00825C88 > 5000) {
						if ((Session.LANTaunts && Session.Type == GAME_IPX) || (Session.WOLTaunts && Session.Type == GAME_INTERNET)) {
							DAT_00825C88 = now;

							GlobalPacketType packet;
							packet.Command = NetCommandType(0x1D);
							strcpy(packet.Name, FUN_007350C0(Session.Players[0]->Name));
							packet.Taunt.Color = Session.PrefColor;
							packet.Taunt.NameCRC = Compute_Name_CRC_W(Session.GameName);
							unsigned char house = Session.Players[0]->Player.House << 4;
							packet.Taunt.ID = house ^ ((house ^ Team) & 0x0F);
							Play_Taunt(packet.Taunt.ID);

							packet.Taunt.Recipients = 0;
							int house_count = Houses.Count();
							for (int i = 0; i < house_count; i++) {
								HouseClass * house = Houses[i];
								if (house != NULL && house->Class->IsMultiplay && Session.PlayerChatEnabled[i]) {
									int count = Ipx.Num_Connections();
									for (int j = 0; j < count; j++) {
										int id = Ipx.Connection_ID(j);
										if (wcscmp(house->UIName, Ipx.Connection_Name(id)) == 0) {
											IPXAddressClass * address = Ipx.Connection_Address(id);
											if (Session.ViaPacketRouter) {
												packet.Taunt.Recipients |= OwnerTalk.Mask_From_ID(id);
											} else {
												Ipx.Send_Global_Message(&packet, sizeof(packet), 1, address);
												Ipx.Service();
											}
										}
									}
								}
							}

							if (Session.ViaPacketRouter && packet.Taunt.Recipients) {
								Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &Session.Players[0]->Address);
								Ipx.Service();
							}
						}
					}
				}
			}
		}

	private:
		int Team;
};

inline char const * NextObjectCommandClass::Get_Unique_Name(void) const
{
	return "NextObject";
}

inline wchar_t const * NextObjectCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_NEXT_OBJECT", NULL, "D:\\ra2mdpost\\Init.CPP", 0x197E);
}

inline wchar_t const * NextObjectCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1980);
}

inline wchar_t const * NextObjectCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_NEXT_OBJECT_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1982);
}

inline void NextObjectCommandClass::Execute(int key) const
{
	Map.Power_Mode_Control(0);
	Map.Waypoint_Mode_Control(0, false);
	Map.Repair_Mode_Control(0);
	Map.Sell_Mode_Control(0);
	ObjectClass * obj = Map.Next_Object(CurrentObject.Count() ? CurrentObject[0] : NULL);
	if (obj != NULL) {
		Unselect_All();
		obj->Select();
		Map.Center_Map();
		Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
	}
}

inline char const * PlanningModeCommandClass::Get_Unique_Name(void) const
{
	return "PlanningMode";
}

inline wchar_t const * PlanningModeCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("Cmnd:PlanningMode", NULL, "D:\\ra2mdpost\\Init.CPP", 0x19B4);
}

inline wchar_t const * PlanningModeCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_CONTROL", NULL, "D:\\ra2mdpost\\Init.CPP", 0x19B6);
}

inline wchar_t const * PlanningModeCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("Cmnd:PlanningModeDesc", NULL, "D:\\ra2mdpost\\Init.CPP", 0x19B8);
}

inline bool PlanningModeCommandClass::PreventCombinationOverride(int key) const
{
	return (key & WWKEY_SHIFT_BIT) || (key & WWKEY_CTRL_BIT) || (key & WWKEY_ALT_BIT);
}

inline bool PlanningModeCommandClass::ExtraTriggerCondition(int key) const
{
	return true;
}

inline bool PlanningModeCommandClass::Unknown1C(int key) const
{
	return !(key & WWKEY_RLS_BIT);
}

inline void PlanningModeCommandClass::Execute(int key) const
{
	if (key & WWKEY_RLS_BIT) {
		Command_Planning_Mode_Off(false);
	} else {
		Command_Planning_Mode_On(false);
	}
}

inline char const * CombatantSelectCommandClass::Get_Unique_Name(void) const
{
	return "CombatantSelect";
}

inline wchar_t const * CombatantSelectCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("Cmnd:CombatantSelect", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A08);
}

inline wchar_t const * CombatantSelectCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A0A);
}

inline wchar_t const * CombatantSelectCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("Cmnd:CombatantSelectDesc", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A0C);
}

inline bool CombatantSelectCommandClass::PreventCombinationOverride(int key) const
{
	return (key & WWKEY_SHIFT_BIT) != 0;
}

inline void CombatantSelectCommandClass::Execute(int key) const
{
	FUN_00732280((key & WWKEY_SHIFT_BIT) == 0);
}

inline char const * TypeSelectCommandClass::Get_Unique_Name(void) const
{
	return "TypeSelect";
}

inline wchar_t const * TypeSelectCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("Cmnd:TypeSelect", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A22);
}

inline wchar_t const * TypeSelectCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A24);
}

inline wchar_t const * TypeSelectCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("Cmnd:TypeSelectDesc", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A26);
}

inline bool TypeSelectCommandClass::PreventCombinationOverride(int key) const
{
	return (key & WWKEY_SHIFT_BIT) != 0;
}

inline bool TypeSelectCommandClass::ExtraTriggerCondition(int key) const
{
	return true;
}

inline bool TypeSelectCommandClass::Unknown1C(int key) const
{
	return !(key & WWKEY_RLS_BIT);
}

inline void TypeSelectCommandClass::Execute(int key) const
{
	if (key & WWKEY_RLS_BIT) {
		Type_Select_Key_Up();
	} else {
		Type_Select_Key_Down();
	}
}

inline char const * HealthNavCommandClass::Get_Unique_Name(void) const
{
	return "HealthNav";
}

inline wchar_t const * HealthNavCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("Cmnd:HealthNavigation", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A48);
}

inline wchar_t const * HealthNavCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A4A);
}

inline wchar_t const * HealthNavCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("Cmnd:HealthNavigationDesc", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A4C);
}

inline bool HealthNavCommandClass::PreventCombinationOverride(int key) const
{
	return (key & WWKEY_SHIFT_BIT) != 0;
}

inline void HealthNavCommandClass::Execute(int key) const
{
	FUN_00733380((key & WWKEY_SHIFT_BIT) == 0);
}

inline char const * VeterancyNavCommandClass::Get_Unique_Name(void) const
{
	return "VeterancyNav";
}

inline wchar_t const * VeterancyNavCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("Cmnd:VetNavigation", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A62);
}

inline wchar_t const * VeterancyNavCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A64);
}

inline wchar_t const * VeterancyNavCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("Cmnd:VetNavigationDesc", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A66);
}

inline bool VeterancyNavCommandClass::PreventCombinationOverride(int key) const
{
	return (key & WWKEY_SHIFT_BIT) != 0;
}

inline void VeterancyNavCommandClass::Execute(int key) const
{
	FUN_007336C0((key & WWKEY_SHIFT_BIT) == 0);
}

inline char const * PrevObjectCommandClass::Get_Unique_Name(void) const
{
	return "PreviousObject";
}

inline wchar_t const * PrevObjectCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_PREV_OBJECT", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1AA1);
}

inline wchar_t const * PrevObjectCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1AA3);
}

inline wchar_t const * PrevObjectCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_PREV_OBJECT_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1AA5);
}

inline void PrevObjectCommandClass::Execute(int key) const
{
	Map.Power_Mode_Control(0);
	Map.Waypoint_Mode_Control(0, false);
	Map.Repair_Mode_Control(0);
	Map.Sell_Mode_Control(0);
	ObjectClass * obj = Map.Prev_Object(CurrentObject.Count() ? CurrentObject[0] : NULL);
	if (obj != NULL) {
		Unselect_All();
		obj->Select();
		Map.Center_Map();
		Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
	}
}

inline char const * StopCommandClass::Get_Unique_Name(void) const
{
	return "StopObject";
}

inline wchar_t const * StopCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_STOP_OBJECT", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1ACA);
}

inline wchar_t const * StopCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_CONTROL", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1ACC);
}

inline wchar_t const * StopCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_STOP_OBJECT_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1ACE);
}

inline void StopCommandClass::Execute(int key) const
{
	FUN_00730EA0();
}

inline char const * AllToCheerCommandClass::Get_Unique_Name(void) const
{
	return "AllToCheer";
}

inline wchar_t const * AllToCheerCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("Cmnd:AllCheer", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1ADC);
}

inline wchar_t const * AllToCheerCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_CONTROL", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1ADE);
}

inline wchar_t const * AllToCheerCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("Cmnd:AllCheerDesc", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1AE0);
}

inline void AllToCheerCommandClass::Execute(int key) const
{
	FUN_00730F30();
}

inline char const * DeployCommandClass::Get_Unique_Name(void) const
{
	return "DeployObject";
}

inline wchar_t const * DeployCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_DEPLOY_OBJECT", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1AF7);
}

inline wchar_t const * DeployCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_CONTROL", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1AF9);
}

inline wchar_t const * DeployCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_DEPLOY_OBJECT_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1AFB);
}

inline void DeployCommandClass::Execute(int key) const
{
	FUN_00730AF0();
}

inline char const * GuardCommandClass::Get_Unique_Name(void) const
{
	return "GuardObject";
}

inline wchar_t const * GuardCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_GUARD", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B13);
}

inline wchar_t const * GuardCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_CONTROL", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B15);
}

inline wchar_t const * GuardCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_GUARD_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B17);
}

inline void GuardCommandClass::Execute(int key) const
{
	FUN_00730D60();
}

inline char const * ScatterCommandClass::Get_Unique_Name(void) const
{
	return "ScatterObject";
}

inline wchar_t const * ScatterCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_SCATTER", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B30);
}

inline wchar_t const * ScatterCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_CONTROL", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B32);
}

inline wchar_t const * ScatterCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_SCATTER_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B34);
}

inline void ScatterCommandClass::Execute(int key) const
{
	FUN_00730FE0();
}

inline char const * CenterViewCommandClass::Get_Unique_Name(void) const
{
	return "CenterView";
}

inline wchar_t const * CenterViewCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_CENTER_VIEW", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B4B);
}

inline wchar_t const * CenterViewCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B4D);
}

inline wchar_t const * CenterViewCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_CENTER_VIEW_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B4F);
}

inline void CenterViewCommandClass::Execute(int key) const
{
	if (CurrentObject.Count() > 0) {
		Map.Center_Map();
		Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
	}
}

inline char const * CenterBaseCommandClass::Get_Unique_Name(void) const
{
	return "CenterBase";
}

inline wchar_t const * CenterBaseCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_CENTER_BASE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B6A);
}

inline wchar_t const * CenterBaseCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B6C);
}

inline wchar_t const * CenterBaseCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_CENTER_BASE_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B6E);
}

inline void CenterBaseCommandClass::Execute(int key) const
{
	FUN_007315A0();
}

inline char const * AllianceCommandClass::Get_Unique_Name(void) const
{
	return "ToggleAlliance";
}

inline wchar_t const * AllianceCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_ALLIANCE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B85);
}

inline wchar_t const * AllianceCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_CONTROL", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B87);
}

inline wchar_t const * AllianceCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_ALLIANCE_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B89);
}

inline void AllianceCommandClass::Execute(int key) const
{
	FUN_007318F0();
}

inline char const * ToggleRepairCommandClass::Get_Unique_Name(void) const
{
	return "ToggleRepair";
}

inline wchar_t const * ToggleRepairCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_REPAIR_MODE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1BBF);
}

inline wchar_t const * ToggleRepairCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1BC1);
}

inline wchar_t const * ToggleRepairCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_REPAIR_MODE_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1BC3);
}

inline void ToggleRepairCommandClass::Execute(int key) const
{
	Map.Repair_Mode_Control(-1);
}

inline char const * ToggleSellCommandClass::Get_Unique_Name(void) const
{
	return "ToggleSell";
}

inline wchar_t const * ToggleSellCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_SELL_MODE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1BD9);
}

inline wchar_t const * ToggleSellCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1BDB);
}

inline wchar_t const * ToggleSellCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_SELL_MODE_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1BDD);
}

inline void ToggleSellCommandClass::Execute(int key) const
{
	Map.Sell_Mode_Control(-1);
}

inline char const * BeaconPlacementCommandClass::Get_Unique_Name(void) const
{
	return "PlaceBeacon";
}

inline wchar_t const * BeaconPlacementCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_PLACE_BEACON", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C04);
}

inline wchar_t const * BeaconPlacementCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C06);
}

inline wchar_t const * BeaconPlacementCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_PLACE_BEACON_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C08);
}

inline void BeaconPlacementCommandClass::Execute(int key) const
{
	if (Session.Type != GAME_NORMAL && Session.Type != 5) {
		Command_Beacon();
	}
}

inline char const * CenterREventCommandClass::Get_Unique_Name(void) const
{
	return "CenterOnRadarEvent";
}

inline wchar_t const * CenterREventCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_RADAR_EVENT", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C1B);
}

inline wchar_t const * CenterREventCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C1D);
}

inline wchar_t const * CenterREventCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_RADAR_EVENT_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C1F);
}

inline void CenterREventCommandClass::Execute(int key) const
{
	FUN_00734120();
}

inline char const * SidebarUpCommandClass::Get_Unique_Name(void) const
{
	return "SidebarUp";
}

inline wchar_t const * SidebarUpCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_SIDEBAR_UP", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C51);
}

inline wchar_t const * SidebarUpCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C53);
}

inline wchar_t const * SidebarUpCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_SIDEBAR_UP_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C55);
}

inline void SidebarUpCommandClass::Execute(int key) const
{
	Map.Scroll(true, -1);
}

inline char const * SidebarDownCommandClass::Get_Unique_Name(void) const
{
	return "SidebarDown";
}

inline wchar_t const * SidebarDownCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_SIDEBAR_DOWN", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1CDD);
}

inline wchar_t const * SidebarDownCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1CDF);
}

inline wchar_t const * SidebarDownCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_SIDEBAR_DOWN_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1CE1);
}

inline void SidebarDownCommandClass::Execute(int key) const
{
	Map.Scroll(false, -1);
}

inline char const * OptionsCommandClass::Get_Unique_Name(void) const
{
	return "Options";
}

inline wchar_t const * OptionsCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_OPTIONS", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1D6A);
}

inline wchar_t const * OptionsCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1D6C);
}

inline wchar_t const * OptionsCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_OPTIONS_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1D6E);
}

inline void OptionsCommandClass::Execute(int key) const
{
	Queue_Options();
}

inline char const * View1CommandClass::Get_Unique_Name(void) const
{
	return "View1";
}

inline wchar_t const * View1CommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_VIEW_BOOKMARK1", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E1B);
}

inline wchar_t const * View1CommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E1D);
}

inline wchar_t const * View1CommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_VIEW_BOOKMARK1_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E1F);
}

inline void View1CommandClass::Execute(int key) const
{
	Coord coord(Scen->Views[0]);
	coord.Z = Map.Get_Height_GL(coord);
	TacticalMap->Set_Tactical_Position(coord);
	if (Map.PendingObject) {
		Map.Set_Cursor_Pos();
	}
}

inline char const * View2CommandClass::Get_Unique_Name(void) const
{
	return "View2";
}

inline wchar_t const * View2CommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_VIEW_BOOKMARK2", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E3F);
}

inline wchar_t const * View2CommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E41);
}

inline wchar_t const * View2CommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_VIEW_BOOKMARK2_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E43);
}

inline void View2CommandClass::Execute(int key) const
{
	Coord coord(Scen->Views[1]);
	coord.Z = Map.Get_Height_GL(coord);
	TacticalMap->Set_Tactical_Position(coord);
	if (Map.PendingObject) {
		Map.Set_Cursor_Pos();
	}
}

inline char const * View3CommandClass::Get_Unique_Name(void) const
{
	return "View3";
}

inline wchar_t const * View3CommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_VIEW_BOOKMARK3", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E63);
}

inline wchar_t const * View3CommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E65);
}

inline wchar_t const * View3CommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_VIEW_BOOKMARK3_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E67);
}

inline void View3CommandClass::Execute(int key) const
{
	Coord coord(Scen->Views[2]);
	coord.Z = Map.Get_Height_GL(coord);
	TacticalMap->Set_Tactical_Position(coord);
	if (Map.PendingObject) {
		Map.Set_Cursor_Pos();
	}
}

inline char const * View4CommandClass::Get_Unique_Name(void) const
{
	return "View4";
}

inline wchar_t const * View4CommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_VIEW_BOOKMARK4", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E87);
}

inline wchar_t const * View4CommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E89);
}

inline wchar_t const * View4CommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_VIEW_BOOKMARK4_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E8B);
}

inline void View4CommandClass::Execute(int key) const
{
	Coord coord(Scen->Views[3]);
	coord.Z = Map.Get_Height_GL(coord);
	TacticalMap->Set_Tactical_Position(coord);
	if (Map.PendingObject) {
		Map.Set_Cursor_Pos();
	}
}

inline char const * SetView1CommandClass::Get_Unique_Name(void) const
{
	return "SetView1";
}

inline wchar_t const * SetView1CommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_SET_BOOKMARK1", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EAB);
}

inline wchar_t const * SetView1CommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EAD);
}

inline wchar_t const * SetView1CommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_SET_BOOKMARK1_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EAF);
}

inline void SetView1CommandClass::Execute(int key) const
{
	Point2D pixel = TacticalMap->Get_Relative_Tactical_Position();
	Scen->Views[0] = TacticalMap->Pixel_To_Cell(pixel);
}

inline char const * SetView2CommandClass::Get_Unique_Name(void) const
{
	return "SetView2";
}

inline wchar_t const * SetView2CommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_SET_BOOKMARK2", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EC6);
}

inline wchar_t const * SetView2CommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EC8);
}

inline wchar_t const * SetView2CommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_SET_BOOKMARK2_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1ECA);
}

inline void SetView2CommandClass::Execute(int key) const
{
	Point2D pixel = TacticalMap->Get_Relative_Tactical_Position();
	Scen->Views[1] = TacticalMap->Pixel_To_Cell(pixel);
}

inline char const * SetView3CommandClass::Get_Unique_Name(void) const
{
	return "SetView3";
}

inline wchar_t const * SetView3CommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_SET_BOOKMARK3", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EE1);
}

inline wchar_t const * SetView3CommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EE3);
}

inline wchar_t const * SetView3CommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_SET_BOOKMARK3_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EE5);
}

inline void SetView3CommandClass::Execute(int key) const
{
	Point2D pixel = TacticalMap->Get_Relative_Tactical_Position();
	Scen->Views[2] = TacticalMap->Pixel_To_Cell(pixel);
}

inline char const * SetView4CommandClass::Get_Unique_Name(void) const
{
	return "SetView4";
}

inline wchar_t const * SetView4CommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_SET_BOOKMARK4", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EFC);
}

inline wchar_t const * SetView4CommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EFE);
}

inline wchar_t const * SetView4CommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_SET_BOOKMARK4_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1F00);
}

inline void SetView4CommandClass::Execute(int key) const
{
	Point2D pixel = TacticalMap->Get_Relative_Tactical_Position();
	Scen->Views[3] = TacticalMap->Pixel_To_Cell(pixel);
}

inline char const * FollowCommandClass::Get_Unique_Name(void) const
{
	return "Follow";
}

inline wchar_t const * FollowCommandClass::Get_Display_Name(void) const
{
	return StringTable::LoadString("TXT_FOLLOW", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1F17);
}

inline wchar_t const * FollowCommandClass::Get_Category(void) const
{
	return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1F19);
}

inline wchar_t const * FollowCommandClass::Get_Description(void) const
{
	return StringTable::LoadString("TXT_FOLLOW_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1F1B);
}

inline void FollowCommandClass::Execute(int key) const
{
	if (CurrentObject.Count() != 0 && Map.Object_To_Follow() == NULL) {
		Map.Set_To_Follow(CurrentObject[0]);
	} else {
		Map.Break_Follow_Mode();
	}
}

inline char const * MultiplayerDebugCommandClass::Get_Unique_Name(void) const
{
	return "MultiplayerDebug";
}

inline wchar_t const * MultiplayerDebugCommandClass::Get_Category(void) const
{
	return L"Debug";
}

inline wchar_t const * MultiplayerDebugCommandClass::Get_Display_Name(void) const
{
	return L"Multiplayer debug info";
}

inline wchar_t const * MultiplayerDebugCommandClass::Get_Description(void) const
{
	return L"Turns multiplayer debug on or off.";
}

inline void MultiplayerDebugCommandClass::Execute(int key) const
{
	if (Session.EnableMultiplayerDebug) {
		Session.DrawMPDebugStats = !Session.DrawMPDebugStats;
	}
}

inline char const * MultiplayerSyncCommandClass::Get_Unique_Name(void) const
{
	return "ExtraSyncChecking";
}

inline wchar_t const * MultiplayerSyncCommandClass::Get_Category(void) const
{
	return L"Debug";
}

inline wchar_t const * MultiplayerSyncCommandClass::Get_Display_Name(void) const
{
	return L"Game sync logging";
}

inline wchar_t const * MultiplayerSyncCommandClass::Get_Description(void) const
{
	return L"Turns extra game sync logging on or off.";
}

inline void MultiplayerSyncCommandClass::Execute(int key) const
{
	Game::EnableMPSyncDebug = !Game::EnableMPSyncDebug;
	if (Game::EnableMPSyncDebug) {
		Session.Messages.Add_Message(NULL, 0, Narrow_To_Wide("Extra sync info ON"), 3, TextPrintType(0x4046), 0x96, false);
	} else {
		Session.Messages.Add_Message(NULL, 0, Narrow_To_Wide("Extra sync info OFF"), 3, TextPrintType(0x4046), 0x96, false);
	}
}

class ScreenCaptureCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "ScreenCapture";
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1F87);
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_SCRNCAP", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1F88);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_SCRNCAP_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1F89);
		}
		virtual void Execute(int key) const
		{
			RECT win_rect;
			
			if (GetClientRect(MainWindow, &win_rect)) {
			
				POINT upper_left;
				upper_left.x = win_rect.left;
				upper_left.y = win_rect.top;
			
				if (!ClientToScreen(MainWindow, &upper_left)) {
					return;
				}
			
				POINT lower_right;
				lower_right.x = win_rect.right;
				lower_right.y = win_rect.bottom;
			
				if (!ClientToScreen(MainWindow, &lower_right)) {
					return;
				}
			
				Rect dest_rect(upper_left.x, upper_left.y, win_rect.right + 1, win_rect.bottom + 1);
				dest_rect.Width = MIN(dest_rect.Width, HiddenSurface->Get_Width());
				dest_rect.Height = MIN(dest_rect.Height, HiddenSurface->Get_Height());
			
				Hide_Mouse();
			
				HiddenSurface->Blit_From(Rect(0, 0, HiddenSurface->Get_Width(), HiddenSurface->Get_Height()),
					*VisibleSurface, dest_rect);
			
				Show_Mouse();
			
				char fname[128];
				int index = -1;
			
				do {
					index++;
					sprintf(fname, "SCRN%04d.pcx", index);
				} while (CCFileClass(fname).Is_Available());
			
				CCFileClass file(fname);
				Write_PCX_File(file, *HiddenSurface, &GamePalette);
			}
		}
};

class PageUserCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "PageUser";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_PAGEUSER", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1D8B);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1D8D);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_PAGEUSER_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1D8F);
		}
		virtual void Execute(int key) const
		{
			if (Session.Type == 4) {
				Queue_PageUser();
			}
		}
};

class CursorPositionCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "CursorCheat";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("GUI:CursorCheat", NULL, "D:\\ra2mdpost\\Init.CPP", 0x2027);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("GUI:Debug", NULL, "D:\\ra2mdpost\\Init.CPP", 0x2028);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("DESC:CursorCheat", NULL, "D:\\ra2mdpost\\Init.CPP", 0x2029);
		}
		virtual void Execute(int key) const
		{
			ShowCursorCoordinates = !ShowCursorCoordinates;
		}
};

class DeleteCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "Delete";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("Cmnd:Delete", NULL, "D:\\ra2mdpost\\Init.CPP", 0x199F);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x19A1);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("Cmnd:DeleteDesc", NULL, "D:\\ra2mdpost\\Init.CPP", 0x19A3);
		}
		virtual void Execute(int key) const
		{
			Delete_Command();
		}
};

// FUNCTION: GAMEMD 0x00532150
void Init_Commands(void)
{
	if (Session.EnableMultiplayerDebug) {
		AllCommands.Add(new MultiplayerDebugCommandClass);
		AllCommands.Add(new MultiplayerSyncCommandClass);
	}

	AllCommands.Add(new FollowCommandClass);

	AllCommands.Add(new View1CommandClass);
	AllCommands.Add(new View2CommandClass);
	AllCommands.Add(new View3CommandClass);
	AllCommands.Add(new View4CommandClass);

	AllCommands.Add(new SetView1CommandClass);
	AllCommands.Add(new SetView2CommandClass);
	AllCommands.Add(new SetView3CommandClass);
	AllCommands.Add(new SetView4CommandClass);

	const CommandClass * optcmd = new OptionsCommandClass;
	AllCommands.Add(optcmd);

	AllCommands.Add(new SidebarUpCommandClass);
	AllCommands.Add(new SidebarDownCommandClass);

	const CommandClass * reventcmd = new CenterREventCommandClass;
	AllCommands.Add(reventcmd);

	AllCommands.Add(new BeaconPlacementCommandClass);
	AllCommands.Add(new ToggleSellCommandClass);
	AllCommands.Add(new ToggleRepairCommandClass);
	AllCommands.Add(new AllianceCommandClass);
	AllCommands.Add(new CenterBaseCommandClass);
	AllCommands.Add(new CenterViewCommandClass);
	AllCommands.Add(new ScatterCommandClass);
	AllCommands.Add(new GuardCommandClass);
	AllCommands.Add(new StopCommandClass);
	AllCommands.Add(new AllToCheerCommandClass);
	AllCommands.Add(new DeployCommandClass);
	AllCommands.Add(new PrevObjectCommandClass);
	AllCommands.Add(new NextObjectCommandClass);
	AllCommands.Add(new PlanningModeCommandClass);
	AllCommands.Add(new CombatantSelectCommandClass);
	AllCommands.Add(new TypeSelectCommandClass);
	AllCommands.Add(new HealthNavCommandClass);
	AllCommands.Add(new VeterancyNavCommandClass);
	AllCommands.Add(new SetStructureTabCommandClass);
	AllCommands.Add(new SetDefenseTabCommandClass);
	AllCommands.Add(new SetUnitTabCommandClass);
	AllCommands.Add(new SetInfantryTabCommandClass);

	AllCommands.Add(new CreateTeamCommandClass(1));
	AllCommands.Add(new CreateTeamCommandClass(2));
	AllCommands.Add(new CreateTeamCommandClass(3));
	AllCommands.Add(new CreateTeamCommandClass(4));
	AllCommands.Add(new CreateTeamCommandClass(5));
	AllCommands.Add(new CreateTeamCommandClass(6));
	AllCommands.Add(new CreateTeamCommandClass(7));
	AllCommands.Add(new CreateTeamCommandClass(8));
	AllCommands.Add(new CreateTeamCommandClass(9));
	AllCommands.Add(new CreateTeamCommandClass(10));

	AllCommands.Add(new SelectTeamCommandClass(1));
	AllCommands.Add(new SelectTeamCommandClass(2));
	AllCommands.Add(new SelectTeamCommandClass(3));
	AllCommands.Add(new SelectTeamCommandClass(4));
	AllCommands.Add(new SelectTeamCommandClass(5));
	AllCommands.Add(new SelectTeamCommandClass(6));
	AllCommands.Add(new SelectTeamCommandClass(7));
	AllCommands.Add(new SelectTeamCommandClass(8));
	AllCommands.Add(new SelectTeamCommandClass(9));
	AllCommands.Add(new SelectTeamCommandClass(10));

	AllCommands.Add(new AddTeamCommandClass(1));
	AllCommands.Add(new AddTeamCommandClass(2));
	AllCommands.Add(new AddTeamCommandClass(3));
	AllCommands.Add(new AddTeamCommandClass(4));
	AllCommands.Add(new AddTeamCommandClass(5));
	AllCommands.Add(new AddTeamCommandClass(6));
	AllCommands.Add(new AddTeamCommandClass(7));
	AllCommands.Add(new AddTeamCommandClass(8));
	AllCommands.Add(new AddTeamCommandClass(9));
	AllCommands.Add(new AddTeamCommandClass(10));

	AllCommands.Add(new CenterTeamCommandClass(1));
	AllCommands.Add(new CenterTeamCommandClass(2));
	AllCommands.Add(new CenterTeamCommandClass(3));
	AllCommands.Add(new CenterTeamCommandClass(4));
	AllCommands.Add(new CenterTeamCommandClass(5));
	AllCommands.Add(new CenterTeamCommandClass(6));
	AllCommands.Add(new CenterTeamCommandClass(7));
	AllCommands.Add(new CenterTeamCommandClass(8));
	AllCommands.Add(new CenterTeamCommandClass(9));
	AllCommands.Add(new CenterTeamCommandClass(10));

	AllCommands.Add(new TauntCommandClass(1));
	AllCommands.Add(new TauntCommandClass(2));
	AllCommands.Add(new TauntCommandClass(3));
	AllCommands.Add(new TauntCommandClass(4));
	AllCommands.Add(new TauntCommandClass(5));
	AllCommands.Add(new TauntCommandClass(6));
	AllCommands.Add(new TauntCommandClass(7));
	AllCommands.Add(new TauntCommandClass(8));

	AllCommands.Add(new ScreenCaptureCommandClass);
	AllCommands.Add(new PageUserCommandClass);
	AllCommands.Add(new CursorPositionCommandClass);

	const CommandClass * delcmd = new DeleteCommandClass;
	AllCommands.Add(delcmd);

	Init_Hotkeys();

	if (HotkeyCommands.Is_Present(KN_DELETE)) {
		HotkeyCommands.Remove_Index(KN_DELETE);
	}
	HotkeyCommands.Add_Index(KN_DELETE, delcmd);

	if (HotkeyCommands.Is_Present(KN_ESC)) {
		HotkeyCommands.Remove_Index(KN_ESC);
	}
	HotkeyCommands.Add_Index(KN_ESC, optcmd);

	if (HotkeyCommands.Is_Present(KN_SPACE)) {
		HotkeyCommands.Remove_Index(KN_SPACE);
	}
	HotkeyCommands.Add_Index(KN_SPACE, reventcmd);
}

// FUNCTION: GAMEMD 0x00533D20
bool Init_Hotkeys(void)
{
	CCINIClass ini;
	CCFileClass file("KEYBOARDMD.INI");

	if (ini.Load(file, false)) {

		HotkeyCommands.Clear();

		for (int index = 0; index < ini.Entry_Count("Hotkey"); index++) {
			const char *entry = ini.Get_Entry("Hotkey", index);
			int id = ini.Get_Int("Hotkey", entry, 0);
			const CommandClass *command = NULL;

			for (int cindex = 0; cindex < AllCommands.Count(); cindex++) {
				if (strcmp(AllCommands[cindex]->Get_Unique_Name(), entry) == 0) {
					command = AllCommands[cindex];
					break;
				}
			}

			if ((command != NULL) && (id != 0)) {
				HotkeyCommands.Add_Index(id, command);
			}
		}

		return(true);
	}

	DebugString("Unable to load KEYBOARDMD.INI\n");
	return(false);
}

// FUNCTION: GAMEMD 0x00533F50
void Execute_Command(char const * name)
{
	for (int command = 0; command < AllCommands.Count(); command++) {
		if (strcmp(AllCommands[command]->Get_Unique_Name(), name) == 0) {
			AllCommands[command]->Execute(0);
			break;
		}
	}
}

static inline int System_Memory_Flag(bool system_memory)
{
	if (system_memory) {
		return(1);
	}
	return(0);
}

// FUNCTION: GAMEMD 0x00533FD0
bool Allocate_Surfaces(const Rect & hidden_rect, const Rect & composite_rect, const Rect & tile_rect, const Rect & sidebar_rect, bool hidden_first)
{
	DebugString("Allocating new surfaces\n");

	if (AlternateSurface != NULL) {
		DebugString("Deleting AlternateSurface\n");
		delete AlternateSurface;
		AlternateSurface = NULL;
	}

	if (HiddenSurface != NULL) {
		DebugString("Deleting HiddenSurface\n");
		delete HiddenSurface;
		HiddenSurface = NULL;
	}

	if (CompositeSurface != NULL) {
		DebugString("Deleting CompositeSurface\n");
		delete CompositeSurface;
		CompositeSurface = NULL;
	}

	if (TileSurface != NULL) {
		DebugString("Deleting TileSurface\n");
		delete TileSurface;
		TileSurface = NULL;
	}

	if (SidebarSurface != NULL) {
		DebugString("Deleting SidebarSurface\n");
		delete SidebarSurface;
		SidebarSurface = NULL;
	}

	bool tile_in_system = !Game::bVideoBackBuffer;
	bool sidebar_in_system = !Options.AllowVRAMSidebar;

	if (hidden_first && hidden_rect.Is_Valid()) {
		HiddenSurface = new DSurface(hidden_rect.Width, hidden_rect.Height, false, false);
		HiddenSurface->Fill(0);

		DebugString("HiddenSurface (%dx%d) %s\n", hidden_rect.Width, hidden_rect.Height,
					((DSurface *)HiddenSurface)->In_Video_Ram() ? "VRAM" : "SYSTEM MEMORY");
	}

	if (composite_rect.Is_Valid()) {
		CompositeSurface = new DSurface(composite_rect.Width, composite_rect.Height, System_Memory_Flag(tile_in_system), true);
		CompositeSurface->Fill(0);

		DebugString("CompositeSurface (%dx%d) %s ENABLE_3D\n", composite_rect.Width, composite_rect.Height,
					CompositeSurface->In_Video_Ram() ? "VRAM" : "SYSTEM MEMORY");
	}

	if (tile_rect.Is_Valid()) {
		TileSurface = new DSurface(tile_rect.Width, tile_rect.Height, System_Memory_Flag(tile_in_system), true);
		TileSurface->Fill(0);

		DebugString("TileSurface (%dx%d) %s ENABLE_3D\n", tile_rect.Width, tile_rect.Height,
					((DSurface *)TileSurface)->In_Video_Ram() ? "VRAM" : "SYSTEM MEMORY");
	}

	if ((CompositeSurface != NULL) && (TileSurface != NULL)) {
		bool is_composite_surf_in_vram = CompositeSurface->In_Video_Ram();
		bool is_tile_surf_in_vram = ((DSurface *)TileSurface)->In_Video_Ram();

		if (is_composite_surf_in_vram ^ is_tile_surf_in_vram) {
			delete CompositeSurface;
			delete TileSurface;
			DebugString("Moving TileSurface and CompositeSurface into system memory\n");
			CompositeSurface = new DSurface(composite_rect.Width, composite_rect.Height, true, true);
			TileSurface = new DSurface(tile_rect.Width, tile_rect.Height, true, true);
		}
	}

	if (sidebar_rect.Is_Valid()) {
		SidebarSurface = new DSurface(sidebar_rect.Width, sidebar_rect.Height, System_Memory_Flag(sidebar_in_system), false);
		SidebarSurface->Fill(0);

		DebugString("SidebarSurface (%dx%d) %s\n", sidebar_rect.Width, sidebar_rect.Height,
					((DSurface *)SidebarSurface)->In_Video_Ram() ? "VRAM" : "SYSTEM MEMORY");
	}

	if (!hidden_first && hidden_rect.Is_Valid()) {
		HiddenSurface = new DSurface(hidden_rect.Width, hidden_rect.Height, false, false);
		HiddenSurface->Fill(0);

		DebugString("HiddenSurface (%dx%d) %s\n", hidden_rect.Width, hidden_rect.Height,
					((DSurface *)HiddenSurface)->In_Video_Ram() ? "VRAM" : "SYSTEM MEMORY");
	}

	if (hidden_rect.Is_Valid()) {
		AlternateSurface = new DSurface(hidden_rect.Width, hidden_rect.Height, true, false);
		AlternateSurface->Fill(0);

		DebugString("AlternateSurface (%dx%d) %s\n", hidden_rect.Width, hidden_rect.Height,
					((DSurface *)AlternateSurface)->In_Video_Ram() ? "VRAM" : "SYSTEM MEMORY");
	}

	return(true);
}

void __fastcall SHPUnloadAll(void);
void __fastcall FUN_004C29E0(void);

#include "beacon.h"

#include "abstype.h"
#include "airstrike.h"
#include "bomb.h"
#include "capmgr.h"
#include "disklaser.h"
#include "parasite.h"
#include "radsite.h"
#include "spawnmgr.h"
#include "temporal.h"

extern DynamicVectorClass<AbstractClass *> ObjectsToDeleteList;
class BeaconManagerClass;
extern BeaconManagerClass BeaconManager;

extern DynamicVectorClass<AirstrikeClass *> Airstrikes;
extern DynamicVectorClass<BombClass *> Bombs;

// FUNCTION: GAMEMD 0x00534450
void Delete_All_Objects(void)
{
	ScenarioInit++;
	ObjectsToDeleteList.Reset_Active();
	ObjectsToDeleteList.Clear();
	SHPUnloadAll();
	while (TargetTracker.Count()) {
		delete TargetTracker.Fetch_By_Position(0);
	}
	Process_Deferred_Deletion();
	while (Bullets.Count()) {
		Bullets[0]->Release();
	}
	Process_Deferred_Deletion();
	while (Objects.Count()) {
		delete Objects[0];
	}
	Process_Deferred_Deletion();
	while (Tags.Count()) {
		delete Tags[0];
	}
	Process_Deferred_Deletion();
	while (Triggers.Count()) {
		delete Triggers[0];
	}
	Process_Deferred_Deletion();
	while (Tubes.Count()) {
		delete Tubes[0];
	}
	Process_Deferred_Deletion();
	while (BuildingLights.Count()) {
		delete BuildingLights[0];
	}
	Process_Deferred_Deletion();
	while (Overlays.Count()) {
		delete Overlays[0];
	}
	Process_Deferred_Deletion();
	while (ParticleSystems.Count()) {
		delete ParticleSystems[0];
	}
	Process_Deferred_Deletion();
	while (Waves.Count()) {
		delete Waves[0];
	}
	Process_Deferred_Deletion();
	while (Factories.Count()) {
		delete Factories[0];
	}
	Process_Deferred_Deletion();
	while (Sides.Count()) {
		delete Sides[0];
	}
	Process_Deferred_Deletion();
	while (Teams.Count()) {
		delete Teams[0];
	}
	Process_Deferred_Deletion();
	while (Houses.Count()) {
		delete Houses[0];
	}
	Process_Deferred_Deletion();
	while (Anims.Count()) {
		delete Anims[0];
	}
	Process_Deferred_Deletion();
	while (Scripts.Count()) {
		delete Scripts[0];
	}
	Process_Deferred_Deletion();
	while (RadSites.Count()) {
		delete RadSites[0];
	}
	Process_Deferred_Deletion();
	while (LightSources.Count()) {
		delete LightSources[0];
	}
	Process_Deferred_Deletion();
	while (EMPulseClass::EMPulses.Count()) {
		delete EMPulseClass::EMPulses[0];
	}
	Process_Deferred_Deletion();
	while (CaptureManagers.Count()) {
		delete CaptureManagers[0];
	}
	Process_Deferred_Deletion();
	while (DiskLasers.Count()) {
		delete DiskLasers[0];
	}
	Process_Deferred_Deletion();
	while (Parasites.Count()) {
		delete Parasites[0];
	}
	Process_Deferred_Deletion();
	while (TemporalObjects.Count()) {
		delete TemporalObjects[0];
	}
	Process_Deferred_Deletion();
	while (Airstrikes.Count()) {
		delete Airstrikes[0];
	}
	Process_Deferred_Deletion();
	while (SpawnManagers.Count()) {
		delete SpawnManagers[0];
	}
	Process_Deferred_Deletion();
	while (Bombs.Count()) {
		delete Bombs[0];
	}
	Process_Deferred_Deletion();
	while (SpotLights.Count()) {
		delete SpotLights[0];
	}
	Process_Deferred_Deletion();
	while (FoggedObjectClass::FoggyObjects.Count()) {
		delete FoggedObjectClass::FoggyObjects[0];
	}
	Process_Deferred_Deletion();
	while (AlphaShapes.Count()) {
		delete AlphaShapes[0];
	}
	Process_Deferred_Deletion();
	while (Terrains.Count()) {
		delete Terrains[0];
	}
	Process_Deferred_Deletion();
	FUN_004C29E0();
	LineTrail::Delete_All();
	LaserDrawClass::All_Clear();
	while (AbstractTypes.Count()) {
		delete AbstractTypes[0];
	}
	Process_Deferred_Deletion();
	delete TacticalMap;
	TacticalMap = NULL;
	Map.MapClass::Free_Cells();
	Process_Deferred_Deletion();
	BeaconManager.Reset();
	ScenarioInit--;
}

extern MFCD * DAT_00884E0C;
extern MFCD * DAT_00884E08;
extern MFCD * DAT_00884E10;
extern MFCD * DAT_00884E20;
extern MFCD * DAT_00884E1C;
void __fastcall Set_Scheme_Table_Theater(TheaterType theater);

// FUNCTION: GAMEMD 0x005349C0
void __fastcall Init_Theater(TheaterType theater)
{
	struct {
		char fullname[16];
		char rootmd[16];
		char shortname[16];
		char palmd[16];
		char isofullname[16];
	} n;

	wsprintf(n.fullname, "%s.MIX", Theaters[theater].Root);
	wsprintf(n.isofullname, "%s.MIX", Theaters[theater].IsoRoot);
	wsprintf(n.shortname, "%s.MIX", Theaters[theater].Suffix);
	wsprintf(n.palmd, "%sMD.MIX", Theaters[theater].PaletteFileName);
	wsprintf(n.rootmd, "%sMD.MIX", Theaters[theater].Root);

	DebugString("Init theater %s\n", Theaters[theater].Name);

	Scen->Theater = theater;
	Session.Update_Progress(8);

	if (Scen->Theater != LastTheater) {
		if (DAT_00884E0C != NULL) {
			delete DAT_00884E0C;
		}
		DAT_00884E0C = NULL;
		if (Scen->Theater == THEATER_SNOW) {
			DAT_00884E0C = new MFCD(n.rootmd, &FastKey);
			DAT_00884E0C->Cache((Buffer const *)NULL);
		}

		if (DAT_00884E08 != NULL) {
			delete DAT_00884E08;
		}
		DAT_00884E08 = new MFCD(n.fullname, &FastKey);

		if (DAT_00884E10 != NULL) {
			delete DAT_00884E10;
		}
		DAT_00884E10 = new MFCD(n.shortname, &FastKey);
		DAT_00884E10->Cache((Buffer const *)NULL);

		DAT_00884E08->Cache((Buffer const *)NULL);
		Session.Update_Progress(6);

		if (DAT_00884E20 != NULL) {
			delete DAT_00884E20;
		}
		DAT_00884E20 = new MFCD(n.palmd, &FastKey);

		if (DAT_00884E1C != NULL) {
			delete DAT_00884E1C;
		}
		DAT_00884E1C = new MFCD(n.isofullname, &FastKey);

		Session.Update_Progress(12);

		wsprintf(n.fullname, "%s.PAL", Theaters[theater].Root);

		unsigned char * ptr = (unsigned char *)FileSystem::LoadFile(n.fullname, false);
		if (ptr != NULL) {
			for (int color = 0; color < 256; color++) {
				unsigned char r = (unsigned char)((*ptr++)<<2);
				unsigned char g = (unsigned char)((*ptr++)<<2);
				unsigned char b = (unsigned char)((*ptr++)<<2);
				GamePalette[color] = RGBClass(r, g, b);
			}
		} else {
			for (int color = 0; color < 256; color++) {
				GamePalette[color] = RGBClass(color, 255 - color, ((color << 2) & 0xff));
			}
		}

		OriginalPalette = GamePalette;

		wsprintf(n.fullname, "UNIT%s.PAL", Theaters[theater].Suffix);
		PaletteClass * unitpal = (PaletteClass *)FileSystem::LoadFile(n.fullname, false);

		Call_Back();

		if (unitpal != NULL) {
			SchemePalette = *unitpal;
		}

		for (int index = 0; index < 256; index++) {
			SchemePalette[index] = RGBClass(
				(unsigned char)(SchemePalette[index].Get_Red()<<2),
				(unsigned char)(SchemePalette[index].Get_Green()<<2),
				(unsigned char)(SchemePalette[index].Get_Blue()<<2));
		}

		int last_percent = 12;
		int prog_step = ColorSchemes.Count() / (25 - 12);
		for (int s = 0; s < ColorSchemes.Count(); s++) {
			ColorSchemes[s]->Build_Light_Converters(SchemePalette, GamePalette);
			int percent = (min(12 + (s / prog_step), 25));
			if (percent != last_percent) {
				Session.Update_Progress(percent);
				last_percent = percent;
			}
			Call_Back();
		}

		Set_Scheme_Table_Theater(theater);
		TechnoTypeClass::FUN_00717840();
		Session.Update_Progress(25);
	}
}

extern MFCD * DAT_00884E5C;
extern MFCD * DAT_00884E58;

// FUNCTION: GAMEMD 0x00534DE0
bool FUN_00534DE0(void)
{
	if (DAT_00884E5C != NULL) {
		DebugString("     Releasing %s\n", DAT_00884E5C->Filename);
		delete DAT_00884E5C;
		DAT_00884E5C = NULL;
	}
	if (DAT_00884E58 != NULL) {
		DebugString("     Releasing %s\n", DAT_00884E58->Filename);
		delete DAT_00884E58;
		DAT_00884E58 = NULL;
	}
	return(true);
}

// FUNCTION: GAMEMD 0x00534E50
bool FUN_00534E50(void)
{
	bool ready = DAT_00884E5C == NULL || FUN_00534DE0();
	ready = ready && (DAT_00884E58 == NULL || FUN_00534DE0());
	if (!ready) return(false);
	DAT_00884E58 = new MFCD("NTRLMD.MIX", &FastKey);
	if (DAT_00884E58 == NULL) return false;
	DebugStringNoPrefix("LOADED NTRLMD.MIX");
	DAT_00884E5C = new MFCD("NEUTRAL.MIX", &FastKey);
	if (DAT_00884E5C == NULL) return false;
	DebugStringNoPrefix("LOADED NEUTRAL.MIX");
	return true;
}

extern MFCD * DAT_00884E68;
extern MFCD * DAT_00884E70;
extern MFCD * DAT_00884E74;
extern MFCD * DAT_00884E78;
extern CCINIClass UIINI;
void Set_EVA_Index(int index);
void FUN_0072F350(void);
void __fastcall FUN_0072F440(int side);

#include "diskswap.h"

#include "cdfile.h"

// FUNCTION: GAMEMD 0x00534FA0
bool __fastcall Prep_For_Side(int side)
{
	char name[64];

	Set_EVA_Index(side);
	if (side == 2) {
		side = 1;
	}
	int disk = side;
	if (side == -1) {
		int cd = DiskSwap::Get_Disk_ID(CDFileClass::Get_CD_Drive(), 0x3C);
		if (cd != 0 && cd != 1) {
			DebugString("     FAILED!  This was not disk one or two!!!\n");
			return(false);
		}
		disk = cd;
	}
	DebugString("Preparing Mixfiles for Side %02d.\n", disk);

	if (DAT_00884E68 != NULL) {
		DebugString("     Releasing %s\n", DAT_00884E68->Filename);
		delete DAT_00884E68;
		DAT_00884E68 = NULL;
	}
	if (DAT_00884E74 != NULL) {
		DebugString("     Releasing %s\n", DAT_00884E74->Filename);
		delete DAT_00884E74;
		DAT_00884E74 = NULL;
	}
	if (DAT_00884E70 != NULL) {
		DebugString("     Releasing %s\n", DAT_00884E70->Filename);
		delete DAT_00884E70;
		DAT_00884E70 = NULL;
	}
	if (DAT_00884E78 != NULL) {
		DebugString("     Releasing %s\n", DAT_00884E78->Filename);
		delete DAT_00884E78;
		DAT_00884E78 = NULL;
	}

	sprintf(name, "SIDEC%02dMD.MIX", disk + 1);
	DebugString("     Initilizing %s\n", name);
	if (CCFileClass(name).Is_Available()) {
		DAT_00884E70 = new MFCD(name, &FastKey);
	}
	DAT_00884E70->Cache();

	sprintf(name, "SIDEC%02d.MIX", disk + 1);
	DebugString("     Initilizing %s\n", name);
	if (CCFileClass(name).Is_Available()) {
		DAT_00884E74 = new MFCD(name, &FastKey);
		if (DAT_00884E74 == NULL) {
			DebugString("     FAILED!\n");
			return(false);
		}
	}
	if (DAT_00884E74 == NULL) {
		DebugString("     FAILED!\n");
		return(false);
	}
	DAT_00884E74->Cache();

	sprintf(name, "SIDENC%02d.MIX", disk + 1);
	DebugString("     Initilizing %s\n", name);
	if (CCFileClass(name).Is_Available()) {
		DAT_00884E78 = new MFCD(name, &FastKey);
	}

	FUN_0072F350();
	FUN_0072F440(disk);

	CCFileClass uimd("UIMD.INI");
	if (UIINI.Load(uimd, false, false)) {
		Rules->Read_AdvancedCommandBar(UIINI, Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH);
		Map.TabClass::Init_For_House();
		return(true);
	}
	DebugString("Failed to load UIMD.INI!\n");
	return(false);
}

// FUNCTION: GAMEMD 0x005353D0
ObjectClass * __fastcall Best_Selected_Object(Cell const * cell, ObjectClass const * target)
{
	ObjectClass * best_obj = NULL;
	int best_value = -1;
	int best_distance = 0x7FFFFFFF;

	if (CurrentObject.Count() > 0) {
		for (int index = 0; index < CurrentObject.Count(); index++) {
			ObjectClass * obj = CurrentObject[index];
			int value = 0;

			if (obj->Is_Techno()) {
				value = 2;
				TechnoClass * tech = (TechnoClass *)obj;
				if (tech->Berzerk) {
					value = 0;
				} else if (tech->IsUnderEMP()) {
					value = 1;
				} else if (tech->Is_Weapon_Equipped()) {
					value = 3;
					if (tech->RTTI != RTTI_BUILDING) {
						value = 4;
						if (tech->Combat_Damage() > 0) {
							value = 5;
						}
					}
				}
			}

			if (value >= best_value) {
				int distance = 0x7FFFFFFF;
				bool has_cell = cell != NULL;
				if (has_cell || target != NULL) {
					Coord here = obj->Center_Coord();
					Coord there;
					if (has_cell) {
						there = cell->As_Coord(0);
					} else {
						there = target->Center_Coord();
					}
					distance = here.Distance_To(there);
				}
				if (value > best_value) {
					best_value = value;
					best_obj = obj;
					best_distance = distance;
				} else if (distance < best_distance) {
					best_obj = obj;
					best_distance = distance;
				}
			}
		}
	}
	return(best_obj);
}

// FUNCTION: GAMEMD 0x005355C0
ThemeType Fetch_Main_Menu_Theme(void)
{
	return(Theme.From_Name("INTRO"));
}

extern IDirectDraw * DirectDrawObject;
extern int DAT_00825C8C;
int FUN_004E6190(void);
int Get_RDTSC_CPU_Speed(void);
char const * Get_CPU_Type_Name(void);

// FUNCTION: GAMEMD 0x005355D0
int Get_Performance_Profile(void)
{
	if (DAT_00825C8C == -1) {
		DAT_00A8F394[0] = 0;
		DAT_00A8F314[0] = 0;
		DAT_00A8F4A0[0] = 0;
		DAT_00A8F420[0] = 0;
		DAT_00A8F520[0] = 0;

		int cpu_type = FUN_004E6190();
		int mhz = Get_RDTSC_CPU_Speed();
		int cpu_rating;
		int ram_rating;
		int vram_rating;
		cpu_rating = 5;
		switch (cpu_type) {
			case -1:
				break;
			case 3:
			case 5:
				cpu_rating = mhz / 100 + 1;
				break;
			case 4:
			case 7:
				cpu_rating = mhz / 100 + 2;
				break;
			case 6:
				cpu_rating = mhz / 100 + 3;
				break;
			default:
				cpu_rating = 1;
				break;
		}
		DebugString("Profile: CPU:%d (%dMhz %s)\n", cpu_rating, mhz, Get_CPU_Type_Name());
		sprintf(DAT_00A8F314, "CPU: %d Mhz %s", mhz, Get_CPU_Type_Name());

		MEMORYSTATUS memory;
		memory.dwLength = sizeof(memory);
		GlobalMemoryStatus(&memory);
		unsigned int ram = (memory.dwTotalPhys + 0xA0000) >> 20;
		ram_rating = 2;
		if (ram >= 64) {
			ram_rating = 5;
		}
		if (ram >= 128) {
			ram_rating += 2;
		}
		if (ram == 256) {
			ram_rating += 2;
		} else if (ram > 256) {
			ram_rating = 10;
		}
		DebugString("Profile: RAM:%d (%dMb)\n", ram_rating, ram);
		sprintf(DAT_00A8F4A0, "RAM reported: %d Mb", ram);

		unsigned int vram = 4;
		vram_rating = 5;
		if (DirectDrawObject != NULL) {
			DDCAPS_DX3 caps;
			caps.dwSize = 0x13C;
			if (DirectDrawObject->GetCaps((LPDDCAPS)&caps, NULL) == 0) {
				DWORD total = caps.dwVidMemTotal;
				if (total <= caps.dwVidMemFree) {
					total = caps.dwVidMemFree;
				}
				vram = (total + 0xFFFFF) >> 20;
			}
		}
		if (vram >= 32) {
			vram_rating = 10;
		} else if (vram >= 16) {
			vram_rating = 9;
		} else if (vram >= 8) {
			vram_rating = 7;
		} else if (vram >= 4) {
			vram_rating = 5;
		} else if (vram <= 2) {
			vram_rating = 3;
		}
		DebugString("Profile: VRAM:%d (%dMb)\n", vram_rating, vram);
		sprintf(DAT_00A8F420, "VRAM reported: %d Mb", vram);

		int blits = 0;
		int speed_rating = 5;
		if (TileSurface != NULL && ((DSurface *)TileSurface)->In_Video_Ram() && !((DSurface *)AlternateSurface)->In_Video_Ram()) {
			Rect area = TileSurface->Get_Rect();
			Rect other = AlternateSurface->Get_Rect();
			if (area.Width >= other.Width) {
				area.Width = other.Width;
			}
			if (area.Height >= other.Height) {
				area.Height = other.Height;
			}
			if (area.Width >= 480) {
				area.Width = 480;
			}
			if (area.Height >= 400) {
				area.Height = 400;
			}
			for (int pass = 0; pass < 4; pass++) {
				TileSurface->Blit_From(area, *AlternateSurface, area);
				AlternateSurface->Blit_From(area, *TileSurface, area);
				Sleep(0);
			}
			DWORD start = timeGetTime();
			if ((start & 0xFF000000) != 0xFF) {
				TileSurface->Blit_From(area, *AlternateSurface, area);
				AlternateSurface->Blit_From(area, *TileSurface, area);
				blits = 1;
				while (timeGetTime() - start <= 1000 && blits <= 5000) {
					TileSurface->Blit_From(area, *AlternateSurface, area);
					AlternateSurface->Blit_From(area, *TileSurface, area);
					blits++;
				}
				speed_rating = MAX(1, blits / 4);
			}
		}
		DebugString("Profile: VRAM speed:%d (%d blits per second)\n", speed_rating, blits * 2);
		sprintf(DAT_00A8F520, "%d blits per second\n", blits * 2);

		DAT_00825C8C = cpu_rating;
		if (DAT_00825C8C >= ram_rating) {
			DAT_00825C8C = ram_rating;
		}
		if (DAT_00825C8C >= vram_rating) {
			DAT_00825C8C = vram_rating;
		}
		if (DAT_00825C8C >= speed_rating) {
			DAT_00825C8C = speed_rating;
		}
		DebugString("Overall performance profile = %d\n", DAT_00825C8C);
		sprintf(DAT_00A8F394, "Profile: %d\n", DAT_00825C8C);
	}
	return(DAT_00825C8C);
}

// FUNCTION: GAMEMD 0x00535A60
// ??1CDFileClass@@UAE@XZ

// FUNCTION: GAMEMD 0x00535A70
// ??1CCFileClass@@UAE@XZ

// FUNCTION: GAMEMD 0x00535AA0
// INIClass::INIClass

// FUNCTION: GAMEMD 0x00535B30
// CCINIClass::CCINIClass

// FUNCTION: GAMEMD 0x00535BD0
// CommandClass::PreventCombinationOverride
// FUNCTION: GAMEMD 0x00535BE0
// CommandClass::ExtraTriggerCondition
// FUNCTION: GAMEMD 0x00535BF0
// CommandClass::Unknown1C
// FUNCTION: GAMEMD 0x00535C00
// CreateTeamCommandClass::CreateTeamCommandClass
// FUNCTION: GAMEMD 0x00535C20
// CreateTeamCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00535C40
// CreateTeamCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00535C70
// CreateTeamCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00535C90
// CreateTeamCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00535CC0
// CreateTeamCommandClass::Execute
// SYNTHETIC: GAMEMD 0x00535CD0
// ??_GCreateTeamCommandClass@@UAEPAXI@Z
// FUNCTION: GAMEMD 0x00535CF0
// CommandClass::Get_Display_Name
// SYNTHETIC: GAMEMD 0x00535D00
// ??_GCommandClass@@UAEPAXI@Z
// FUNCTION: GAMEMD 0x00535D20
// SetStructureTabCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00535D30
// SetStructureTabCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00535D50
// SetStructureTabCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00535D70
// SetStructureTabCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00535D90
// SetStructureTabCommandClass::Execute
// FUNCTION: GAMEMD 0x00535DE0
// SetDefenseTabCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00535DF0
// SetDefenseTabCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00535E10
// SetDefenseTabCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00535E30
// SetDefenseTabCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00535E50
// SetDefenseTabCommandClass::Execute
// FUNCTION: GAMEMD 0x00535EA0
// SetInfantryTabCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00535EB0
// SetInfantryTabCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00535ED0
// SetInfantryTabCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00535EF0
// SetInfantryTabCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00535F10
// SetInfantryTabCommandClass::Execute
// FUNCTION: GAMEMD 0x00535F30
// SetUnitTabCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00535F40
// SetUnitTabCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00535F60
// SetUnitTabCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00535F80
// SetUnitTabCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00535FA0
// SetUnitTabCommandClass::Execute
// FUNCTION: GAMEMD 0x00535FC0
// SelectTeamCommandClass::SelectTeamCommandClass
// FUNCTION: GAMEMD 0x00535FE0
// SelectTeamCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00536000
// SelectTeamCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536030
// SelectTeamCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536050
// SelectTeamCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536080
// SelectTeamCommandClass::Execute
// SYNTHETIC: GAMEMD 0x00536090
// ??_GSelectTeamCommandClass@@UAEPAXI@Z
// FUNCTION: GAMEMD 0x005360B0
// AddTeamCommandClass::AddTeamCommandClass
// FUNCTION: GAMEMD 0x005360D0
// AddTeamCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x005360F0
// AddTeamCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536120
// AddTeamCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536140
// AddTeamCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536170
// AddTeamCommandClass::Execute
// SYNTHETIC: GAMEMD 0x00536180
// ??_GAddTeamCommandClass@@UAEPAXI@Z
// FUNCTION: GAMEMD 0x005361A0
// CenterTeamCommandClass::CenterTeamCommandClass
// FUNCTION: GAMEMD 0x005361C0
// CenterTeamCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x005361E0
// CenterTeamCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536210
// CenterTeamCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536230
// CenterTeamCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536260
// CenterTeamCommandClass::Execute
// SYNTHETIC: GAMEMD 0x00536270
// ??_GCenterTeamCommandClass@@UAEPAXI@Z
// FUNCTION: GAMEMD 0x00536290
// TauntCommandClass::TauntCommandClass
// FUNCTION: GAMEMD 0x005362B0
// TauntCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x005362D0
// TauntCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536300
// TauntCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536320
// TauntCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536350
// TauntCommandClass::Execute
// SYNTHETIC: GAMEMD 0x00536580
// ??_GTauntCommandClass@@UAEPAXI@Z
// FUNCTION: GAMEMD 0x005365A0
// NextObjectCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x005365B0
// NextObjectCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x005365D0
// NextObjectCommandClass::Get_Category
// FUNCTION: GAMEMD 0x005365F0
// NextObjectCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536610
// NextObjectCommandClass::Execute
// FUNCTION: GAMEMD 0x005366A0
// PlanningModeCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x005366B0
// PlanningModeCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x005366D0
// PlanningModeCommandClass::Get_Category
// FUNCTION: GAMEMD 0x005366F0
// PlanningModeCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536710
// PlanningModeCommandClass::PreventCombinationOverride
// FUNCTION: GAMEMD 0x00536730
// PlanningModeCommandClass::ExtraTriggerCondition
// FUNCTION: GAMEMD 0x00536740
// PlanningModeCommandClass::Unknown1C
// FUNCTION: GAMEMD 0x00536750
// PlanningModeCommandClass::Execute
// FUNCTION: GAMEMD 0x00536770
// CombatantSelectCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00536780
// CombatantSelectCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x005367A0
// CombatantSelectCommandClass::Get_Category
// FUNCTION: GAMEMD 0x005367C0
// CombatantSelectCommandClass::Get_Description
// FUNCTION: GAMEMD 0x005367E0
// CombatantSelectCommandClass::PreventCombinationOverride
// FUNCTION: GAMEMD 0x005367F0
// CombatantSelectCommandClass::Execute
// FUNCTION: GAMEMD 0x00536810
// TypeSelectCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00536820
// TypeSelectCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536840
// TypeSelectCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536860
// TypeSelectCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536880
// TypeSelectCommandClass::PreventCombinationOverride
// FUNCTION: GAMEMD 0x00536890
// TypeSelectCommandClass::ExtraTriggerCondition
// FUNCTION: GAMEMD 0x005368A0
// TypeSelectCommandClass::Unknown1C
// FUNCTION: GAMEMD 0x005368B0
// TypeSelectCommandClass::Execute
// FUNCTION: GAMEMD 0x005368D0
// HealthNavCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x005368E0
// HealthNavCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536900
// HealthNavCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536920
// HealthNavCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536940
// HealthNavCommandClass::PreventCombinationOverride
// FUNCTION: GAMEMD 0x00536950
// HealthNavCommandClass::Execute
// FUNCTION: GAMEMD 0x00536970
// VeterancyNavCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00536980
// VeterancyNavCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x005369A0
// VeterancyNavCommandClass::Get_Category
// FUNCTION: GAMEMD 0x005369C0
// VeterancyNavCommandClass::Get_Description
// FUNCTION: GAMEMD 0x005369E0
// VeterancyNavCommandClass::PreventCombinationOverride
// FUNCTION: GAMEMD 0x005369F0
// VeterancyNavCommandClass::Execute
// FUNCTION: GAMEMD 0x00536A10
// PrevObjectCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00536A20
// PrevObjectCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536A40
// PrevObjectCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536A60
// PrevObjectCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536A80
// PrevObjectCommandClass::Execute
// FUNCTION: GAMEMD 0x00536B10
// StopCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00536B20
// StopCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536B40
// StopCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536B60
// StopCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536B80
// StopCommandClass::Execute
// FUNCTION: GAMEMD 0x00536B90
// AllToCheerCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00536BA0
// AllToCheerCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536BC0
// AllToCheerCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536BE0
// AllToCheerCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536C00
// AllToCheerCommandClass::Execute
// FUNCTION: GAMEMD 0x00536C10
// DeployCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00536C20
// DeployCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536C40
// DeployCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536C60
// DeployCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536C80
// DeployCommandClass::Execute
// FUNCTION: GAMEMD 0x00536C90
// GuardCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00536CA0
// GuardCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536CC0
// GuardCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536CE0
// GuardCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536D00
// GuardCommandClass::Execute
// FUNCTION: GAMEMD 0x00536D10
// ScatterCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00536D20
// ScatterCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536D40
// ScatterCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536D60
// ScatterCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536D80
// ScatterCommandClass::Execute
// FUNCTION: GAMEMD 0x00536D90
// CenterViewCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00536DA0
// CenterViewCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536DC0
// CenterViewCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536DE0
// CenterViewCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536E00
// CenterViewCommandClass::Execute
// FUNCTION: GAMEMD 0x00536E30
// CenterBaseCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00536E40
// CenterBaseCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536E60
// CenterBaseCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536E80
// CenterBaseCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536EA0
// CenterBaseCommandClass::Execute
// FUNCTION: GAMEMD 0x00536EB0
// AllianceCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00536EC0
// AllianceCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536EE0
// AllianceCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536F00
// AllianceCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536F20
// AllianceCommandClass::Execute
// FUNCTION: GAMEMD 0x00536F30
// ToggleRepairCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00536F40
// ToggleRepairCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536F60
// ToggleRepairCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00536F80
// ToggleRepairCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00536FA0
// ToggleRepairCommandClass::Execute
// FUNCTION: GAMEMD 0x00536FB0
// ToggleSellCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00536FC0
// ToggleSellCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00536FE0
// ToggleSellCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537000
// ToggleSellCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537020
// ToggleSellCommandClass::Execute
// FUNCTION: GAMEMD 0x00537030
// BeaconPlacementCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00537040
// BeaconPlacementCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00537060
// BeaconPlacementCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537080
// BeaconPlacementCommandClass::Get_Description
// FUNCTION: GAMEMD 0x005370A0
// BeaconPlacementCommandClass::Execute
// FUNCTION: GAMEMD 0x005370C0
// CenterREventCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x005370D0
// CenterREventCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x005370F0
// CenterREventCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537110
// CenterREventCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537130
// CenterREventCommandClass::Execute
// FUNCTION: GAMEMD 0x00537140
// SidebarUpCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00537150
// SidebarUpCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00537170
// SidebarUpCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537190
// SidebarUpCommandClass::Get_Description
// FUNCTION: GAMEMD 0x005371B0
// SidebarUpCommandClass::Execute
// FUNCTION: GAMEMD 0x005371D0
// SidebarDownCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x005371E0
// SidebarDownCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00537200
// SidebarDownCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537220
// SidebarDownCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537240
// SidebarDownCommandClass::Execute
// FUNCTION: GAMEMD 0x00537260
// OptionsCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00537270
// OptionsCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00537290
// OptionsCommandClass::Get_Category
// FUNCTION: GAMEMD 0x005372B0
// OptionsCommandClass::Get_Description
// FUNCTION: GAMEMD 0x005372D0
// OptionsCommandClass::Execute
// FUNCTION: GAMEMD 0x005372E0
// View1CommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x005372F0
// View1CommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00537310
// View1CommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537330
// View1CommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537350
// View1CommandClass::Execute
// FUNCTION: GAMEMD 0x005373D0
// View2CommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x005373E0
// View2CommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00537400
// View2CommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537420
// View2CommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537440
// View2CommandClass::Execute
// FUNCTION: GAMEMD 0x005374C0
// View3CommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x005374D0
// View3CommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x005374F0
// View3CommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537510
// View3CommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537530
// View3CommandClass::Execute
// FUNCTION: GAMEMD 0x005375B0
// View4CommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x005375C0
// View4CommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x005375E0
// View4CommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537600
// View4CommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537620
// View4CommandClass::Execute
// FUNCTION: GAMEMD 0x005376A0
// SetView1CommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x005376B0
// SetView1CommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x005376D0
// SetView1CommandClass::Get_Category
// FUNCTION: GAMEMD 0x005376F0
// SetView1CommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537710
// SetView1CommandClass::Execute
// FUNCTION: GAMEMD 0x00537760
// SetView2CommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00537770
// SetView2CommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00537790
// SetView2CommandClass::Get_Category
// FUNCTION: GAMEMD 0x005377B0
// SetView2CommandClass::Get_Description
// FUNCTION: GAMEMD 0x005377D0
// SetView2CommandClass::Execute
// FUNCTION: GAMEMD 0x00537820
// SetView3CommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00537830
// SetView3CommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00537850
// SetView3CommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537870
// SetView3CommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537890
// SetView3CommandClass::Execute
// FUNCTION: GAMEMD 0x005378E0
// SetView4CommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x005378F0
// SetView4CommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00537910
// SetView4CommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537930
// SetView4CommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537950
// SetView4CommandClass::Execute
// FUNCTION: GAMEMD 0x005379A0
// FollowCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x005379B0
// FollowCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x005379D0
// FollowCommandClass::Get_Category
// FUNCTION: GAMEMD 0x005379F0
// FollowCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537A10
// FollowCommandClass::Execute
// FUNCTION: GAMEMD 0x00537A50
// MultiplayerDebugCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00537A60
// MultiplayerDebugCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537A70
// MultiplayerDebugCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00537A80
// MultiplayerDebugCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537A90
// MultiplayerDebugCommandClass::Execute
// FUNCTION: GAMEMD 0x00537AB0
// MultiplayerSyncCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00537AC0
// MultiplayerSyncCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537AD0
// MultiplayerSyncCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00537AE0
// MultiplayerSyncCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537AF0
// MultiplayerSyncCommandClass::Execute
// FUNCTION: GAMEMD 0x00537B40
// ScreenCaptureCommandClass::ScreenCaptureCommandClass
// FUNCTION: GAMEMD 0x00537B50
// ScreenCaptureCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00537B60
// ScreenCaptureCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537B80
// ScreenCaptureCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00537BA0
// ScreenCaptureCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537BC0
// ScreenCaptureCommandClass::Execute
// FUNCTION: GAMEMD 0x00537DD0
// PageUserCommandClass::PageUserCommandClass
// FUNCTION: GAMEMD 0x00537DE0
// PageUserCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00537DF0
// PageUserCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00537E10
// PageUserCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537E30
// PageUserCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537E50
// PageUserCommandClass::Execute
// FUNCTION: GAMEMD 0x00537E70
// CursorPositionCommandClass::CursorPositionCommandClass
// FUNCTION: GAMEMD 0x00537E80
// CursorPositionCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00537E90
// CursorPositionCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00537EB0
// CursorPositionCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537ED0
// CursorPositionCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537EF0
// CursorPositionCommandClass::Execute
// FUNCTION: GAMEMD 0x00537F10
// DeleteCommandClass::DeleteCommandClass
// FUNCTION: GAMEMD 0x00537F20
// DeleteCommandClass::Get_Unique_Name
// FUNCTION: GAMEMD 0x00537F30
// DeleteCommandClass::Get_Display_Name
// FUNCTION: GAMEMD 0x00537F50
// DeleteCommandClass::Get_Category
// FUNCTION: GAMEMD 0x00537F70
// DeleteCommandClass::Get_Description
// FUNCTION: GAMEMD 0x00537F90
// DeleteCommandClass::Execute
// SYNTHETIC: GAMEMD 0x00537FA0
// ??_GMultiplayerDebugCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00537FC0
// ??_GMultiplayerSyncCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00537FE0
// ??_GFollowCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538000
// ??_GView1CommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538020
// ??_GView2CommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538040
// ??_GView3CommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538060
// ??_GView4CommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538080
// ??_GSetView1CommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005380A0
// ??_GSetView2CommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005380C0
// ??_GSetView3CommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005380E0
// ??_GSetView4CommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538100
// ??_GOptionsCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538120
// ??_GSidebarUpCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538140
// ??_GSidebarDownCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538160
// ??_GCenterREventCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538180
// ??_GBeaconPlacementCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005381A0
// ??_GToggleSellCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005381C0
// ??_GToggleRepairCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005381E0
// ??_GAllianceCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538200
// ??_GCenterBaseCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538220
// ??_GCenterViewCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538240
// ??_GScatterCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538260
// ??_GGuardCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538280
// ??_GStopCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005382A0
// ??_GAllToCheerCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005382C0
// ??_GDeployCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005382E0
// ??_GPrevObjectCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538300
// ??_GNextObjectCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538320
// ??_GPlanningModeCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538340
// ??_GCombatantSelectCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538360
// ??_GTypeSelectCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538380
// ??_GHealthNavCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005383A0
// ??_GVeterancyNavCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005383C0
// ??_GSetStructureTabCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005383E0
// ??_GSetDefenseTabCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538400
// ??_GSetUnitTabCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538420
// ??_GSetInfantryTabCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538440
// ??_GScreenCaptureCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538460
// ??_GPageUserCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538480
// ??_GCursorPositionCommandClass@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005384A0
// ??_GDeleteCommandClass@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x005384C0
// ?Clear@?$DynamicVectorClass@PAVCCINIClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x005384F0
// ?ID@?$DynamicVectorClass@PAVCCINIClass@@@@UAEHPBQAVCCINIClass@@@Z
// TEMPLATE: GAMEMD 0x00538510
// ?GetItem@?$VectorClass@PAVCCINIClass@@@@UBEPAVCCINIClass@@H@Z
// TEMPLATE: GAMEMD 0x00538520
// ??8?$VectorClass@PAVCCINIClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x00538560
// ?Resize@?$VectorClass@PAVCCINIClass@@@@UAE_NHPBQAVCCINIClass@@@Z
// TEMPLATE: GAMEMD 0x00538610
// ?Clear@?$VectorClass@PAVCCINIClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x00538640
// ?ID@?$VectorClass@PAVCCINIClass@@@@UAEHABQAVCCINIClass@@@Z
// TEMPLATE: GAMEMD 0x00538680
// ?ID@?$VectorClass@PAVCCINIClass@@@@UAEHPBQAVCCINIClass@@@Z
// TEMPLATE: GAMEMD 0x005386A0
// ?Resize@?$DynamicVectorClass@PAVCCINIClass@@@@UAE_NHPBQAVCCINIClass@@@Z
// TEMPLATE: GAMEMD 0x00538750
// ?ID@?$DynamicVectorClass@PAVCCINIClass@@@@UAEHABQAVCCINIClass@@@Z
// TEMPLATE: GAMEMD 0x00538780
// ?Add@?$DynamicVectorClass@PBVCommandClass@@@@QAE_NABQBVCommandClass@@@Z

// TEMPLATE: GAMEMD 0x005387D0
// ?Add_Index@?$IndexClass@HPBVCommandClass@@@@QAE_NABHABQBVCommandClass@@@Z
// TEMPLATE: GAMEMD 0x005388A0
// ?Remove_Index@?$IndexClass@HPBVCommandClass@@@@QAE_NABH@Z
// TEMPLATE: GAMEMD 0x00538980
// ?Is_Present@?$IndexClass@HPBVCommandClass@@@@QBE_NABH@Z
// SYNTHETIC: GAMEMD 0x00538A20
// ??_E?$rc_ptr@VWDTTerritory@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538A90
// ??_G?$VectorClass@PAVCCINIClass@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x00538AE0
// ??_G?$DynamicVectorClass@PAVCCINIClass@@@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x00538B30
// ??0?$VectorClass@PAVCCINIClass@@@@QAE@HPBQAVCCINIClass@@@Z
// TEMPLATE: GAMEMD 0x00538B80
// ?Increase_Table_Size@?$IndexClass@HPBVCommandClass@@@@AAE_NH@Z

#include "pk.h"




static bool Init_CDROM_Access(void)
{
	if (!CCFileClass::Is_There_Search_Drives()) {
		DebugString("Calling Force_CD_Available\n");
		if (!CD().Force_Available(DISK_ANY)) {
			DebugString("Failed to find disk (user cancel)!\n");
			return false;
		}
		int error;
		do {
			char path[10240];
			char drive[200];
			path[0] = 0;
			for (int i = 0; i < CDList.CDCount; ) {
				sprintf(drive, "%c:\\", CDList.CDDrives[i] + 'A');
				strcat(path, drive);
				++i;
				if (i < CDList.CDCount) strcat(path, ";");
			}
			error = CCFileClass::Set_Search_Drives(path);
			switch (error) {
			case 1:
				if (!CD::Force_Available()) {
					DebugString("Failed to find disk (user cancel)!\n");
					return false;
				}
			case 2:
				Set_Palette(GamePalette, 0, 0);
				if (WWMessageBox().Process(
					StringTable::LoadString("TXT_CD_DIALOG_1", 0, "D:\\ra2mdpost\\Init.CPP", 0x10b4),
					StringTable::LoadString("TXT_OK", 0, "D:\\ra2mdpost\\Init.CPP", 0x10b4),
					StringTable::LoadString("TXT_CANCEL", 0, "D:\\ra2mdpost\\Init.CPP", 0x10b4), 0, false) == 1) {
					DebugString("Failed to find disk (user cancel)!\n");
					return false;
				}
				break;
			default:
				if (!CD::Force_Available()) {
					DebugString("Failed to find disk (user cancel)!\n");
					return false;
				}
				break;
			}
		} while (error);
		CD::Set_Required_Disk(DISK_ANY);
	} else {
		DebugString("-CD parameter was specified. No CD init - all files must be local\n");
		CD::Set_Required_Disk(DISK_LOCAL);
	}
	return true;
}

static bool Bootstrap(void)
{
	int index;

	if (!HicolorFlag) {
		Set_Palette(BlackPalette, 0, 0);
	}

	if (CD::Is_Override_Swap() == true) {
		CD::Set_Required_Disk(DISK_LOCAL);
	}

	do {
		Keyboard->Check();
	} while (!GameInFocus);

	SurfacesRestored = false;
	FUN_005BC450(4)->Reset();

	if (!Init_Bootstrap_Mixfiles()) {
		DebugString("Failed to initialize bootstrap mixfiles!\n");
		return false;
	}

	BitText::Instance = new BitText;
	FUN_0060D430();
	Load_All_Art();
	FUN_00406B10(AudioAllowed);
	Keyboard->Clear();

	memmove(&SchemePalette[0], FileSystem::LoadFile("UNITSNO.PAL", false), sizeof(SchemePalette));
	for (index = 0; index < 256; index++) {
		SchemePalette[index] = RGBClass(
			(unsigned char)(SchemePalette[index].Get_Red() << 2),
			(unsigned char)(SchemePalette[index].Get_Green() << 2),
			(unsigned char)(SchemePalette[index].Get_Blue() << 2));
	}

	memmove(&GamePalette[0], FileSystem::LoadFile("TEMPERAT.PAL", false), sizeof(GamePalette));
	for (index = 0; index < 256; index++) {
		GamePalette[index] = RGBClass(
			(unsigned char)(GamePalette[index].Get_Red() << 2),
			(unsigned char)(GamePalette[index].Get_Green() << 2),
			(unsigned char)(GamePalette[index].Get_Blue() << 2));
	}
	OriginalPalette = GamePalette;
	CCPalette = GamePalette;
	WhitePalette[0] = BlackPalette[0];

	memmove(&WaypointPalette[0], FileSystem::LoadFile("WAYPOINT.PAL", false), sizeof(WaypointPalette));
	for (index = 0; index < 256; index++) {
		WaypointPalette[index] = RGBClass(
			(unsigned char)(WaypointPalette[index].Get_Red() << 2),
			(unsigned char)(WaypointPalette[index].Get_Green() << 2),
			(unsigned char)(WaypointPalette[index].Get_Blue() << 2));
	}

	CCFileClass vplfile("voxels.vpl");
	VoxelDrawSystem::Load_VPL_File(vplfile);
	for (int i = 0; i < 256; i++) {
		VoxelPalette[i] = RGBClass(VoxelRGBColors[i].Red, VoxelRGBColors[i].Green,
			VoxelRGBColors[i].Blue);
	}
	UseVoxelCache = true;
	Set_Voxel_Camera_Angle(DefaultCameraAngle);
	Set_Voxel_Light_Angle(DefaultLightAngle);
	VoxelDrawSystem::EnableLighting = 1;
	VoxelDrawSystem::EnableZBuffer = 0;
	Init_Voxel_Matrices();

	TerrainDrawer = new ConvertClass(GamePalette, GamePalette, *VisibleSurface, 0x35, false);

	PaletteClass pal;
	memmove(&pal[0], FileSystem::LoadFile("ANIM.PAL", false), sizeof(pal));
	for (index = 0; index < 256; index++) {
		pal[index] = RGBClass((unsigned char)(pal[index].Get_Red() << 2), (unsigned char)(pal[index].Get_Green() << 2),
			(unsigned char)(pal[index].Get_Blue() << 2));
	}
	AnimDrawer = new ConvertClass(pal, GamePalette, *VisibleSurface, 0x35, false);

	memmove(&pal[0], FileSystem::LoadFile("PALETTE.PAL", false), sizeof(pal));
	for (index = 0; index < 256; index++) {
		pal[index] = RGBClass((unsigned char)(pal[index].Get_Red() << 2), (unsigned char)(pal[index].Get_Green() << 2),
			(unsigned char)(pal[index].Get_Blue() << 2));
	}
	NormalDrawer = new ConvertClass(pal, GamePalette, *VisibleSurface, 0x35, false);

	memmove(&pal[0], FileSystem::LoadFile("UNITSNO.PAL", false), sizeof(pal));
	for (index = 0; index < 256; index++) {
		pal[index] = RGBClass((unsigned char)(pal[index].Get_Red() << 2), (unsigned char)(pal[index].Get_Green() << 2),
			(unsigned char)(pal[index].Get_Blue() << 2));
	}
	VoxelDrawer = new ConvertClass(pal, GamePalette, *VisibleSurface, 0x35, false);

	memmove(&pal[0], FileSystem::LoadFile("CAMEO.PAL", false), sizeof(pal));
	for (index = 0; index < 256; index++) {
		pal[index] = RGBClass((unsigned char)(pal[index].Get_Red() << 2), (unsigned char)(pal[index].Get_Green() << 2),
			(unsigned char)(pal[index].Get_Blue() << 2));
	}
	CameoDrawer = new ConvertClass(pal, GamePalette, *VisibleSurface, 0x35, false);

	memmove(&pal[0], FileSystem::LoadFile("MOUSEPAL.PAL", false), sizeof(pal));
	for (index = 0; index < 256; index++) {
		pal[index] = RGBClass((unsigned char)(pal[index].Get_Red() << 2), (unsigned char)(pal[index].Get_Green() << 2),
			(unsigned char)(pal[index].Get_Blue() << 2));
	}
	MouseDrawer = new ConvertClass(pal, GamePalette, *VisibleSurface, 1, false);

	TiberiumDrawer = VoxelDrawer;

	CCFileClass palfile("GRFXTXT.PAL");
	if (palfile.Is_Available()) {
		FileSystem::GRFXTXT_PAL = static_cast<unsigned char *>(Load_Alloc_Data(palfile));
		palfile.Close();
		for (index = 0; index < 256; index++) {
			(*(PaletteClass *)FileSystem::GRFXTXT_PAL)[index] = RGBClass(
				(unsigned char)((*(PaletteClass *)FileSystem::GRFXTXT_PAL)[index].Get_Red() << 2),
				(unsigned char)((*(PaletteClass *)FileSystem::GRFXTXT_PAL)[index].Get_Green() << 2),
				(unsigned char)((*(PaletteClass *)FileSystem::GRFXTXT_PAL)[index].Get_Blue() << 2));
		}
	}
	if (FileSystem::GRFXTXT_PAL != 0) {
		FileSystem::GRFXTXT_Convert = new ConvertClass(*(PaletteClass *)FileSystem::GRFXTXT_PAL,
			GamePalette, *VisibleSurface, 1, false);
	}

	CCFileClass shpfile("GRFXTXT.SHP");
	if (shpfile.Is_Available()) {
		FileSystem::GRFXTXT_SHP = static_cast<SHPStruct *>(Load_Alloc_Data(shpfile));
		shpfile.Close();
	}

	Init_Expansion_Files();
	return true;
}

bool NoExceptionHandler = false;

char DAT_00A8F5B4[128];



int DAT_00825C20 = -1;
CheatEntryStruct OriginalCheats[] = {
	{ &VisceroidsAsSnoBees, "PENGO", " PG", false },
	{ &Just4Fun, "THETEAM", NULL, false },
	{ &Options.AllowHiResModes, "HIRES", " RS", false },
	{ &Debug_IngameModeChange, "TOGGLE", NULL, true },
};
const char * DAT_00825C68 = "all1";
const char * DAT_00825C6C = "sov1";
const char * DAT_00825C70 = "tut1";
int DAT_00825C74 = -1;
int DAT_00825C78 = -1;
int DAT_00825C7C = -1;
int DAT_00825C80 = -1;
int DAT_00825C84 = -1;
int DAT_00825C88 = -1;
int DAT_00825C8C = -1;
