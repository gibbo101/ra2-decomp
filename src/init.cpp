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
#include "_rect.h"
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
#include "sidetab.hh"
#include "audpan.hh"
#include "wonlres.hh"
#include <ctime>
#include <dos.h>
#include "resources/resource_ids.h"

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
void __fastcall Show_Title_Movie(HWND dialog)
{
	HWND control = GetDlgItem(dialog, IDC_TITLE_MOVIE);
	if (control) {
		int x = (VideoModeWidth <= 800) ? 0 : (VideoModeWidth - 800) / 2;
		int y = (VideoModeHeight <= 600) ? 0 : (VideoModeHeight - 600) / 2;
		SetWindowPos(control, NULL, x, y, -1, -1, SWP_NOSIZE | SWP_NOZORDER | SWP_NOREDRAW);
		SendMessage(control, OD_LOOPMOVIE, TRUE, 0);
		if (VideoModeWidth == 640) {
			SendMessage(control, OD_PLAYMOVIE, 0, (LPARAM)"Ra2ts_s");
		} else {
			SendMessage(control, OD_PLAYMOVIE, 0, (LPARAM)"Ra2ts_l");
		}
	}
}

void __cdecl DebugString(char const * format, ...);
extern unsigned char DAT_00A8E960;
void __fastcall Darken_Surface(Surface * surface, bool update);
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

void Play_First_Run_Intro(void);
void Init_Random(void);

#include "debugpage.h"
#include "playcd.h"
#include "voxdrsys.h"
#include "animtype.h"

DebugPage * __fastcall Debug_Window_Get_Page(int page);
void __fastcall Init_Owner_Draw(void);
void __fastcall Load_All_Art(void);
int __fastcall Audio_Init(int enable);
static ShapeSet const * Load_Mouse_Shapes(bool & allocated);
void __fastcall Init_Vocs(INIClass & ini);
void __fastcall Init_Vox_List(INIClass & ini);
void __fastcall Speech_Free_All(void);
void Init_Game_Modes(void);
namespace Game { extern bool bVideoBackBuffer; }
extern int AudioAllowed;
extern ShapeSet const * StartupMouseShapes;
extern bool HasAllocatedMouseCursorShapes;

static bool Bootstrap(void);
static void Init_Mouse(void)
{
	StartupMouseShapes = Load_Mouse_Shapes(HasAllocatedMouseCursorShapes);
	if (StartupMouseShapes != NULL) {
		MouseCursor->Hide_Mouse();
		Point2D point = Point2D(0, 0);
		MouseCursor->Set_Cursor(point, StartupMouseShapes, 0);
	}
	Map.Set_Default_Mouse(MOUSE_NORMAL, false);
	Call_Back();
}
static bool Init_CDROM_Access(void);


void __cdecl DebugStringNoPrefix(char const * text, ...);
bool Init_Secondary_Mixfiles(void);
void Draw_Loading_Screen(void);
void Init_Campaigns(void);
bool Init_Bulk_Data(void);
bool Init_Rules(void);
unsigned __int64 TitlePageEndTime;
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
	Rule = new RulesClass;
	if (Rule == NULL) {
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
	Play_Movie("EA_WWLOGO", THEME_NONE, true, true, true, false);
	Draw_Loading_Screen();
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
	Init_Vocs(voc_ini);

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
	Init_Vox_List(eva_ini);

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
	Rule->Do_AnimTypes(*RuleINI);
	for (int anim = 0; anim < AnimTypes.Count(); ++anim) {
		AnimTypeClass *type = AnimTypes[anim];
		type->Read_INI(ArtINI);
	}
	Rule->Do_BuildingTypes(*RuleINI);
	for (int building = 0; building < BuildingTypes.Count(); ++building) {
		BuildingTypeClass *type = BuildingTypes[building];
		type->Read_INI(*RuleINI);
	}
	while (AudioGetTime() < TitlePageEndTime) {
	}
	Play_First_Run_Intro();
	Session.MaxPlayers = Rule->MaxPlayers;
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
void Play_First_Run_Intro(void)
{
	if (Special.IsFromInstall) {
		Play_Movie("A00_F00E", THEME_NONE, true, true, true, false);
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
		if ((fd.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_TEMPORARY)) == false) {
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
	DynamicVectorClass<CCINIClass *> Rules;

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
				Rules.Add_Head(rule);
			} else {
				Rules.Add(rule);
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
		Rules.Add_Head(rule);
	}

	if (Rules.Count() <= 0) {
		return false;
	}

	CCFileClass art_file("ARTMD.INI");
	if (!ArtINI.Load(art_file, false, false)) {
		DebugString("Failed to load ARTMD.INI!\n");
		return false;
	}

	if (Rules.Count() == 1) {
		RuleINI = Rules[0];
	} else {
		int rules_choice = DialogBoxParam(ProgramInstance, MAKEINTRESOURCE(IDD_RULES_CHOICE), MainWindow, (DLGPROC)Rules_Choice_Dialog_Proc, (LPARAM)&Rules);
		if (rules_choice == -1) {
			rules_choice = 0;
		}
		RuleINI = Rules[rules_choice];
	}

	Rule->Color_Schemes(*RuleINI);
	Rule->Read_ColorAdd(*RuleINI);
	Rule->Do_Movies(ArtINI);
	Rule->Audio_Visual_Rules(*RuleINI);
	Rule->MPlayer(*RuleINI);

	Session.Options.Credits = Rule->MPMoney;
	Session.Options.UnitCount = Rule->MPUnitCount;
	BuildLevel = Rule->MPBuildLevel;
	Session.Options.GameSpeed = Rule->GameSpeed;
	Session.Options.AIDifficulty = (DiffType)Rule->AIDifficultyStruct;
	Session.Options.AIPlayers = Rule->AIPlayers;
	Session.Options.BridgeDestruction = Rule->IsMPBridgeDestruction;
	Session.Options.Bases = Rule->IsMPBasesOn;
	Session.Options.Goodies = Rule->IsMPCrates;
	Session.Options.CTF = Rule->IsMPCaptureTheFlag;
	Session.Options.HarvTruce = Rule->HarvesterTruce;
	Session.Options.CrapEngineers = Rule->MultiEngineer;
	Session.Options.AlliesAllowed = Rule->AlliesAllowed;
	Session.Options.ShortGame = Rule->ShortGame;
	Session.Options.SWAllowed = Rule->SuperWeaponsAllowed;
	Session.Options.BuildOffAlly = Rule->BuildOffAlly;
	Session.Options.FogOfWar = Rule->FogOfWar;
	Session.Options.MCVRedeploy = Rule->MCVRedeploys;

	CCFileClass lang_file("LANGRULE.INI");
	if (lang_file.Is_Available() == true) {
		CCINIClass lang_ini;
		if (lang_ini.Load(lang_file, true, false) > 1) {
			return false;
		}
		Rule->Addition(lang_ini);
	}

	for (int index = 0; index < Rules.Count(); index++) {
		if (Rules[index] != RuleINI) {
			delete Rules[index];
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

namespace OwnerDraw {
	int __fastcall Default_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
}

// FUNCTION: GAMEMD 0x0052D640
BOOL CALLBACK Single_Player_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}

	int * result = (int *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case WM_PAINT:
			{
				HWND item = GetDlgItem(window, IDC_TITLE_MOVIE);
				SendMessage(item, OD_DRAWMOVIE, 0, 0);
			}
			break;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_BACK:
					*result = SEL_NONE;
					return(FALSE);

				case IDC_SKIRMISH:
					*result = SEL_SKIRMISH_GAME;
					return(FALSE);

				case IDC_NEW_CAMPAIGN:
					*result = SEL_CAMPAIGN_GAME;
					return(FALSE);

				case IDC_LOAD_SAVED_GAME:
					*result = SEL_LOAD_GAME;
					return(FALSE);

				case 0x68A:
					*result = SEL_SINGLE_PLAYER_AGAIN;
					return(FALSE);
			}
			break;

		case OD_SUBCLASSED: {
			HWND item = GetDlgItem(window, IDC_LOAD_SAVED_GAME);
			if (item) {
				bool present = LoadOptionsClass().Files_Present();
				EnableWindow(item, present);
			}
			return(FALSE);
		}
	}
	return(FALSE);
}

// FUNCTION: GAMEMD 0x0052D790
BOOL CALLBACK Extras_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}

	{
		int * result = (int *)GetWindowLong(window, DWL_USER);
		switch (message) {
			case WM_PAINT:
				{
					HWND item = GetDlgItem(window, IDC_TITLE_MOVIE);
					SendMessage(item, OD_DRAWMOVIE, 0, 0);
				}
				break;

			case WM_COMMAND:
				switch (LOWORD(wparam)) {
					case IDC_SNEAK_PEEKS:
						*result = SEL_SNEAK_PEEKS;
						break;

					case IDC_PLAY_MOVIES:
						*result = SEL_PLAY_MOVIES;
						break;

					case IDC_VIEW_CREDITS:
						*result = SEL_VIEW_CREDITS;
						break;

					case IDC_BACK:
						*result = SEL_NONE;
						break;
				}
				break;
		}
	}
	return(FALSE);
}

extern int LastMovieSelection;

// FUNCTION: GAMEMD 0x0052D870
BOOL CALLBACK Movie_List_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	bool changed = false;
	HWND list = GetDlgItem(window, IDC_MOVIE_LIST);
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}

	int * result = (int *)GetWindowLong(window, DWL_USER);
	switch (message) {
		case OD_SUBCLASSED:
			if (list) {
				Options.Fill_Movie_List(list);
				if (SendMessage(list, LB_SETCURSEL, LastMovieSelection, 0) == LB_ERR) {
					SendMessage(list, LB_SETCURSEL, 0, 0);
				}
			} else if (result) {
				*result = -1;
				return(FALSE);
			}
			break;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_BACK:
					if (result) {
						*result = -1;
					}
					break;

				case IDC_MOVIE_LIST:
					if (HIWORD(wparam) == BN_CLICKED) {
						changed = true;
					}
					break;

				case IDC_PLAY_MOVIE:
					changed = true;
					break;
			}
			break;
	}

	if (list && changed) {
		int sel = SendMessage(list, LB_GETCURSEL, 0, 0);
		LastMovieSelection = sel;
		if (sel != LB_ERR) {
			int data = SendMessage(list, LB_GETITEMDATA, sel, 0);
			if (data && result) {
				*result = data;
			}
		}
	}
	return(FALSE);
}

struct CampaignPick {
	int Choice;
	bool Done;
};

extern const char * Difficulty_Labels[];
int CampaignHoverID;
HWND CampaignPressedButton;
unsigned __int64 CampaignAudioTime;
extern int PendingSideVoc;
extern int SovietSelectVoc;
extern int AlliedSelectVoc;
extern int BootCampSelectVoc;
extern const char * CampaignAlliedStart;
extern const char * CampaignSovietStart;
extern const char * CampaignBootCampStart;
unsigned char UseCampaignList;
AudioController CampaignAudio;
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

extern CheatEntryStruct CheatEntries[4];

#include "movieunlock.h"

namespace OwnerDraw {
	HWND __fastcall Begin_Dialog(int id, DLGPROC proc, int extra);
	void __fastcall End_Dialog(HWND window);
	bool __fastcall Dialog_Message_Handler(void);
}

BOOL CALLBACK Campaign_Choice_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
int Main_Menu(unsigned int timeout);
bool Start_Network_Session(void);
int __fastcall Wonline_Main(bool returning);
void Load_Side_Animation_Art(void);
void Free_Side_Animation_Art(void);
int __fastcall Dialog_Box(int resource, DLGPROC proc, bool focus);
void __fastcall Set_Address_Protocol(int value);
bool Skirmish_Mode_Dialog(void);
void __fastcall Set_Chat_Auto_Reply(bool enabled, wchar_t const * text);
void Planning_Reset_State(void);
void Show_Who_Was_Responsible(void);
extern unsigned char DAT_008A00A0;
extern int SelectGameProtocol;

static void Cheat_Disable(void)
{
	for (int c = 0; c < ARRAY_SIZE(CheatEntries); c++) {
		if (!CheatEntries[c].IsAllowedInMP) {
			*CheatEntries[c].State = false;
		}
	}
}

static CampaignType Choose_Campaign(void)
{
	CampaignPick pick;
	pick.Done = false;
	pick.Choice = CAMPAIGN_NONE;

	if (Campaigns.Count() == 0) {
		Init_Campaigns();
		if (Campaigns.Count() == 0) {
			return(CAMPAIGN_NONE);
		}
	}

	Load_Side_Animation_Art();
	CampaignAudio.Init();
	CampaignAudioTime = 0;
	CampaignHoverID = 0;
	HWND dialog = OwnerDraw::Begin_Dialog(IDD_CAMPAIGN, Campaign_Choice_Dialog_Proc, 0);
	if (dialog != NULL) {
		SetWindowLong(dialog, DWL_USER, (LONG)&pick);
		Center_Window_Within_Window(dialog, MainWindow);
		OwnerDraw::Display_Dialog(dialog);
		while (!pick.Done && OwnerDraw::Dialog_Message_Handler() != true) {
			if (PendingSideVoc != VOC_NONE && CampaignAudioTime < AudioGetTime()) {
				CampaignAudio.Stop();
				VocClass::PlayGlobal(PendingSideVoc, 1.0f, AUDIO_PAN_CENTER, &CampaignAudio);
				PendingSideVoc = VOC_NONE;
			}
			if (SurfacesRestored) {
				SurfacesRestored = false;
				Darken_Surface(NULL, true);
				Update_Visible_Surface(false, HiddenSurface);
			}
		}
		OwnerDraw::End_Dialog(dialog);
	}

	CampaignAudioTime = AudioGetTime() + 3000;
	while (CampaignAudio.GetEvent() && CampaignAudioTime > AudioGetTime()) {
		Call_Back();
	}
	Free_Side_Animation_Art();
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
		selection = SEL_NONE;
	} else if (Session.Type == GAME_INTERNET) {
		selection = SEL_INTERNET_RETURN;
	} else {
		selection = SEL_MULTIPLAYER_GAME;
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

			if (selection == SEL_NONE && !Debug_ForceScenario) {
				selection = Main_Menu(ATTRACT_MODE_TIMEOUT);
			}

			if (Debug_ForceScenario) {
				selection = SEL_CAMPAIGN_GAME;
			}

			if (selection != SEL_EXIT) {
				Theme.Play_Song(Theme.From_Name("INTRO"));
			}

			Call_Back();

			switch (selection) {

				case SEL_TIMEOUT:
					if (Session.Attract && Session.RecordFile.Is_Available()) {
						Session.Play = true;

						if (Session.RecordFile.Open(FileClass::READ)) {
							Load_Recording_Values(Session.RecordFile);
							process = false;
							Theme.Stop(true);
						} else {
							Session.Play = false;
							selection = SEL_NONE;
						}
					} else {
						selection = SEL_NONE;
					}
					break;

				case SEL_SINGLE_PLAYER:
					Game::ObserverMode = false;
					selection = Dialog_Box(IDD_SINGLE_PLAYER, Single_Player_Dialog_Proc, true);
					break;

				case SEL_INTERNET:
					selection = SEL_MULTIPLAYER_GAME;
					Session.Type = GAME_INTERNET;
					Set_Address_Protocol(PROTOCOL_UDP);
					break;

				case SEL_NETWORK:
					selection = SEL_MULTIPLAYER_GAME;
					Session.Type = GAME_IPX;
					Set_Address_Protocol(PROTOCOL_IPX);
					break;

				case SEL_EXTRAS:
					selection = Dialog_Box(IDD_MOVIES_AND_CREDITS, Extras_Dialog_Proc, true);
					break;

				case SEL_OPTIONS:
					selection = SEL_NONE;
					Main_Options_Dialog();
					break;

				case SEL_CONFIRM_EXIT: {
					wchar_t const * text = StringTable::LoadString("GUI:ExitAreYouSure", NULL, "D:\\ra2mdpost\\Init.CPP", 0x9C6);
					wchar_t const * ok = StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\Init.CPP", 0x9C7);
					wchar_t const * cancel = StringTable::LoadString("GUI:Cancel", NULL, "D:\\ra2mdpost\\Init.CPP", 0x9C8);
					Darken_Surface(NULL, true);
					if (WWMessageBox().Process(text, ok, cancel, NULL) == 0) {
						selection = SEL_EXIT;
						Options.Save_Settings();
					} else {
						Darken_Surface(NULL, true);
						selection = SEL_NONE;
					}
					break;
				}

				case SEL_SNEAK_PEEKS:
					selection = SEL_EXTRAS;
					Play_Movie("RENEGADE.BIK", THEME_NONE, true, true, true, false);
					Darken_Surface(NULL, true);
					break;

				case SEL_PLAY_MOVIES: {
					MovieUnlockableInfo * movie = (MovieUnlockableInfo *)Dialog_Box(IDD_MOVIE_LIST, Movie_List_Dialog_Proc, true);
					if (movie != (MovieUnlockableInfo *)-1 && movie != NULL) {
						if (CD().Force_Available((DiskID)movie->DiskRequired)) {
							Play_Movie(movie->Filename, THEME_NONE, true, true, true, false);
							Darken_Surface(NULL, true);
						}
					} else {
						selection = SEL_EXTRAS;
					}
					break;
				}

				case SEL_VIEW_CREDITS:
					selection = SEL_EXTRAS;
					Show_Who_Was_Responsible();
					Theme.Queue_Song(Theme.From_Name("INTRO"));
					Darken_Surface(NULL, true);
					break;

				case SEL_EXIT: {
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

				case SEL_CAMPAIGN_GAME:
					new (&Environment) EnvironmentClass;

					Scen->Campaign = Choose_Campaign();
					if (Scen->Campaign == CAMPAIGN_NONE) {
						process = true;
						selection = SEL_SINGLE_PLAYER;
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

				case SEL_LOAD_GAME:
					ScenarioInit++;
					Init_Campaigns();
					ScenarioInit--;
					if (LoadOptionsClass().Load()) {
						process = false;
						gameloaded = true;
					} else {
						selection = SEL_SINGLE_PLAYER;
					}
					break;

				case SEL_SINGLE_PLAYER_AGAIN:
					selection = SEL_SINGLE_PLAYER;
					break;

				case SEL_SKIRMISH_GAME:
					Session.Type = GAME_SKIRMISH;

				case SEL_MULTIPLAYER_GAME:
				case SEL_INTERNET_RETURN: {
					Session.Read_MultiPlayer_Settings();

					for (int house = 0; house < HouseTypes.Count(); house++) {
						HouseTypes[house]->Read_INI(*RuleINI);
					}

					Session.Suspended = 0;

					switch (Session.Type) {
						case GAME_NORMAL:
							selection = SEL_NONE;
							continue;

						case GAME_SKIRMISH:
							if (!Skirmish_Mode_Dialog()) {
								Session.Type = GAME_NORMAL;
								selection = SEL_SINGLE_PLAYER;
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
										selection = SEL_NONE;
									}
								} else {
									if (ModemGuest().Dialog() == false) {
										Session.Type = GAME_NORMAL;
										selection = SEL_NONE;
									}
								}
							} else {
								selection = SEL_NONE;
								Session.Type = GAME_NORMAL;
								continue;
							}
							break;

						case GAME_INTERNET: {
							Cheat_Disable();
							DebugString("Init.cpp - GAME_INTERNET\n");
							memset(Session.PlayerFirewall, 0, sizeof(Session.PlayerFirewall));
							Session.RouterProbePort2 = 0;
							bool success = Start_Network_Session();
							int res = Wonline_Main(selection == SEL_INTERNET_RETURN);
							selection = SEL_MULTIPLAYER_GAME;
							Session.NetOpen = false;

							switch (res) {
								case WONLINE_DOWNLOAD_PATCH:
									Theme.Stop(true);

									if (!HicolorFlag) {
										Set_Palette(BlackPalette, FADE_PALETTE_SLOW);
									}

									if (PacketTransport != NULL) {
										delete PacketTransport;
									}

									PacketTransport = NULL;
									return(false);

								case WONLINE_UNAVAILABLE:
								case WONLINE_BACK:
									if (PacketTransport != NULL) {
										delete PacketTransport;
									}

									PacketTransport = NULL;
									selection = SEL_NONE;
									Session.Type = GAME_NORMAL;
									Theme.Play_Song(Theme.From_Name("INTRO"));
									break;

								case WONLINE_OK:
									DebugString("Return from WOL to play a %d player game\n", Session.Players.Count());
									if (success) {
										process = false;
										SelectGameProtocol = 2;
									} else {
										Session.Type = GAME_NORMAL;
										selection = SEL_NONE;

										if (PacketTransport != NULL) {
											delete PacketTransport;
										}

										PacketTransport = NULL;
										SelectGameProtocol = -1;
									}
									break;

								case WONLINE_SKIRMISH:
									if (PacketTransport != NULL) {
										delete PacketTransport;
									}

									PacketTransport = NULL;
									Session.Type = GAME_NORMAL;
									selection = SEL_SKIRMISH_GAME;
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
									selection = SEL_NONE;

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
		Set_Chat_Auto_Reply(true, StringTable::LoadString("TXT_AWAY_LOADING", NULL, "D:\\ra2mdpost\\Init.CPP", 0xBB1));
	}

	Keyboard->Clear();

	Init_Random();
	Planning_Reset_State();

	if (!gameloaded && !Session.LoadGame) {
		DebugString("About to load a %d player game.\n", Session.Players.Count());

		Hide_Mouse();

		if (selection != SEL_CAMPAIGN_GAME) {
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
					Set_Chat_Auto_Reply(false, L"");
					return(false);
				} else {
					goto restart;
				}
			}
		} else {
			if (!Start_Scenario(Campaigns[Scen->Campaign]->ScenarioName, true, Scen->Campaign)) {
				if (Debug_Map) {
					Set_Chat_Auto_Reply(false, L"");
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
	Set_Chat_Auto_Reply(false, L"");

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
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}

	switch (message) {
		case WM_HSCROLL:
			if ((HWND)lparam == GetDlgItem(window, IDC_DIFFICULTY_SLIDER)) {
				const char * label = Difficulty_Labels[HIWORD(wparam)];
				HWND item = GetDlgItem(window, IDC_DIFFICULTY_LABEL);
				SendMessage(item, OD_SETTEXTW, 0, (LPARAM)StringTable::LoadString(label, NULL, "D:\\ra2mdpost\\Init.CPP", 0x4E5));
				return(FALSE);
			}
			break;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_BACK: {
					CampaignPick * pick = (CampaignPick *)GetWindowLong(window, DWL_USER);
					if (pick) {
						pick->Choice = CAMPAIGN_NONE;
						pick->Done = true;
						return(FALSE);
					}
					break;
				}

				case IDC_CAMPAIGN_LOAD:
					if (HIWORD(wparam) == BN_CLICKED) {
						CampaignPick * pick = (CampaignPick *)GetWindowLong(window, DWL_USER);
						if (pick) {
							HWND list = GetDlgItem(window, IDC_LIST);
							if (list) {
								pick->Choice = SendMessage(list, LB_GETCURSEL, 0, 0);
								pick->Done = true;
							}
						}
						HWND item = GetDlgItem(window, IDC_DIFFICULTY_SLIDER);
						if (item) {
							Options.Difficulty = SendMessage(item, TBM_GETPOS, 0, 0);
							return(FALSE);
						}
					}
					break;
			}
			break;

		case WM_NCHITTEST:
			if (CampaignPressedButton == NULL) {
				HWND child = Child_At(window, lparam);
				if (child) {
					int id = GetDlgCtrlID(child);
					if (CampaignHoverID != id) {
						SendDlgItemMessage(window, CampaignHoverID, OD_SETFRAME, 0, 0);
						SendDlgItemMessage(window, CampaignHoverID, OD_STOPANIM, 0, 0);
						CampaignAudioTime = AudioGetTime() + 500;
						PendingSideVoc = VOC_NONE;
						CampaignHoverID = 0;
					}
					if (id == IDC_CAMPAIGN_ALLIED) {
						if (CampaignHoverID != id) {
							PendingSideVoc = AlliedSelectVoc;
							SendDlgItemMessage(window, id, OD_STARTANIM, 0, 0);
							CampaignHoverID = id;
						}
					} else if (id == IDC_CAMPAIGN_SOVIET) {
						if (CampaignHoverID != id) {
							PendingSideVoc = SovietSelectVoc;
							SendDlgItemMessage(window, id, OD_STARTANIM, 0, 0);
							CampaignHoverID = id;
						}
					} else if (id == IDC_CAMPAIGN_BOOT_CAMP) {
						if (CampaignHoverID != id) {
							PendingSideVoc = BootCampSelectVoc;
						}
						SendDlgItemMessage(window, IDC_CAMPAIGN_BOOT_CAMP, OD_STARTANIM, 0, 0);
						CampaignHoverID = IDC_CAMPAIGN_BOOT_CAMP;
					}
				} else if (CampaignHoverID) {
					SendDlgItemMessage(window, CampaignHoverID, OD_SETFRAME, 0, 0);
					SendDlgItemMessage(window, CampaignHoverID, OD_STOPANIM, 0, 0);
				}
			}
			break;

		case WM_LBUTTONDOWN: {
			HWND child = Child_At(window, lparam);
			if (child) {
				int id = GetDlgCtrlID(child);
				if (id == IDC_CAMPAIGN_ALLIED || id == IDC_CAMPAIGN_SOVIET || id == IDC_CAMPAIGN_BOOT_CAMP) {
					VocClass::PlayGlobal(Rule->GUIMainButtonSound, 1.0f, AUDIO_PAN_CENTER);
					CampaignPressedButton = child;
					SetCapture(window);
				}
			}
			break;
		}

		case WM_LBUTTONUP: {
			HWND child = Child_At(window, lparam);
			if (child) {
				int id = GetDlgCtrlID(child);
				if (child == CampaignPressedButton) {
					CampaignPick * pick = (CampaignPick *)GetWindowLong(window, DWL_USER);
					if (pick) {
						if (id == IDC_CAMPAIGN_ALLIED) {
							pick->Choice = CampaignClass::From_Name(CampaignAlliedStart);
							pick->Done = true;
						} else if (id == IDC_CAMPAIGN_SOVIET) {
							pick->Choice = CampaignClass::From_Name(CampaignSovietStart);
							pick->Done = true;
						} else if (id == IDC_CAMPAIGN_BOOT_CAMP) {
							pick->Choice = CampaignClass::From_Name(CampaignBootCampStart);
							pick->Done = true;
						}
						if (pick->Done) {
							ScenarioClass::WasGameSaved = false;
							SendDlgItemMessage(window, CampaignHoverID, OD_SETFRAME, 0, 0);
							SendDlgItemMessage(window, CampaignHoverID, OD_STOPANIM, 0, 0);
							HWND item = GetDlgItem(window, IDC_DIFFICULTY_SLIDER);
							if (item) {
								Options.Difficulty = SendMessage(item, TBM_GETPOS, 0, 0);
							}
							if (PendingSideVoc != VOC_NONE) {
								CampaignAudio.Stop();
								VocClass::PlayGlobal(PendingSideVoc, 1.0f, AUDIO_PAN_CENTER, &CampaignAudio);
								PendingSideVoc = VOC_NONE;
							}
						}
					}
				} else if (id == IDC_CAMPAIGN_ALLIED || id == IDC_CAMPAIGN_SOVIET || id == IDC_CAMPAIGN_BOOT_CAMP) {
					if (CampaignHoverID) {
						SendDlgItemMessage(window, CampaignHoverID, OD_SETFRAME, 0, 0);
						SendDlgItemMessage(window, CampaignHoverID, OD_STOPANIM, 0, 0);
					}
					SendDlgItemMessage(window, id, OD_SETFRAME, 0, 0);
					SendDlgItemMessage(window, id, OD_STARTANIM, 0, 0);
					CampaignHoverID = id;
				} else if (CampaignHoverID) {
					SendDlgItemMessage(window, CampaignHoverID, OD_SETFRAME, 0, 0);
					SendDlgItemMessage(window, CampaignHoverID, OD_STOPANIM, 0, 0);
					CampaignHoverID = 0;
				}
			} else if (CampaignHoverID) {
				SendDlgItemMessage(window, CampaignHoverID, OD_SETFRAME, 0, 0);
				SendDlgItemMessage(window, CampaignHoverID, OD_STOPANIM, 0, 0);
				CampaignHoverID = 0;
			}
			if (GetCapture() == window) {
				ReleaseCapture();
			}
			CampaignPressedButton = NULL;
			break;
		}

		case OD_SUBCLASSED: {
			SovietSelectVoc = VocClass::From_Name("SovietCampaignSelect");
			AlliedSelectVoc = VocClass::From_Name("AlliedCampaignSelect");
			BootCampSelectVoc = VocClass::From_Name("BootCampSelect");

			HWND list = GetDlgItem(window, IDC_LIST);
			if (UseCampaignList) {
				if (list) {
					for (int index = 0; index < Campaigns.Count(); index++) {
						SendMessage(list, OD_ADDSTRINGW, 0, (LPARAM)Campaigns[index]->Description);
					}
					SendMessage(list, LB_SETCURSEL, 0, 0);
				}
			} else {
				ShowWindow(list, SW_HIDE);
				HWND ok = GetDlgItem(window, IDC_CAMPAIGN_LOAD);
				ShowWindow(ok, SW_HIDE);
				EnableWindow(ok, FALSE);
			}

			HWND icon = GetDlgItem(window, IDC_CAMPAIGN_ALLIED_LABEL);
			if (icon) {
				SendMessage(icon, OD_SETTEXTW, 0, (LPARAM)StringTable::LoadString("STT:AlliedCampaignIcon", NULL, "D:\\ra2mdpost\\Init.CPP", 0x4A6));
			}
			icon = GetDlgItem(window, IDC_CAMPAIGN_SOVIET_LABEL);
			if (icon) {
				SendMessage(icon, OD_SETTEXTW, 0, (LPARAM)StringTable::LoadString("STT:SovietCampaignIcon", NULL, "D:\\ra2mdpost\\Init.CPP", 0x4AB));
			}

			HWND item = GetDlgItem(window, IDC_DIFFICULTY_SLIDER);
			if (item) {
				PostMessage(item, OD_TRACKNUMBERS, 0, 0);
				PostMessage(item, TBM_SETRANGE, TRUE, MAKELONG(0, 2));
				PostMessage(item, TBM_SETPOS, TRUE, Options.Difficulty);
			}

			SendDlgItemMessage(window, IDC_CAMPAIGN_ALLIED, OD_SETFRAME, 0, 0);
			SendDlgItemMessage(window, IDC_CAMPAIGN_ALLIED, OD_STOPANIM, 0, 0);
			SendDlgItemMessage(window, IDC_CAMPAIGN_SOVIET, OD_SETFRAME, 0, 0);
			SendDlgItemMessage(window, IDC_CAMPAIGN_SOVIET, OD_STOPANIM, 0, 0);
			SendDlgItemMessage(window, IDC_CAMPAIGN_BOOT_CAMP, OD_SETFRAME, 0, 0);
			SendDlgItemMessage(window, IDC_CAMPAIGN_BOOT_CAMP, OD_STOPANIM, 0, 0);

			item = GetDlgItem(window, IDC_CAMPAIGN_ALLIED);
			if (item) {
				PostMessage(item, OD_SETFRAMENOTIFY, 0, (LPARAM)window);
			}
			item = GetDlgItem(window, IDC_CAMPAIGN_SOVIET);
			if (item) {
				PostMessage(item, OD_SETFRAMENOTIFY, 0, (LPARAM)window);
				return(FALSE);
			}
			break;
		}

		case OD_FRAMENOTIFY:
			if (wparam == 0) {
				SendDlgItemMessage(window, CampaignHoverID, OD_STOPANIM, 0, 0);
				return(FALSE);
			}
			break;
	}
	return(FALSE);
}

extern CCINIClass ConfigINI;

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
	Ipx.Set_Timing(TIMER_SECOND / 2, (unsigned int)-1, 10 * TIMER_SECOND, true);
	DebugString("About to initialise the network code\n");
	bool success = Init_Network();
	PacketTransport->Start_Listening();

	memset(Session.PlayerPorts, 0, sizeof(Session.PlayerPorts));
	Session.IsExitQueued = false;
	Session.PortProbeDue = false;
	Session.PacketRouterPort = 0;
	Session.RouterProbePort = 0;
	Session.SlowestResponse = 0;
	Session.FallbackHost = -1;
	Session.RouterResponseTime = 20;
	Session.MasterChangeFrame = 0;
	Session.ExitEventFrame = 0;
	Session.ExitEventPlayer = -1;
	memset(Session.ConnectionPairs, 0, sizeof(Session.ConnectionPairs));
	memset(Session.ConnectionResults, -1, sizeof(Session.ConnectionResults));
	memset(Session.OtherPlayersMangledPorts, 0, sizeof(Session.OtherPlayersMangledPorts));
	memset(Session.PlayerPortBase, 0, sizeof(Session.PlayerPortBase));
	Session.NumConnectionPairs = 0;

	if (Session.ForcePortBase) {
		Session.PortBase = Session.ForcePortBase;
	} else if (Session.RotatePortBase) {
		Session.PortBase += 7;
		if (Session.PortBase >= 1950) {
			Session.PortBase = 1250;
		}
		Session.RotatePortBase = false;
	}

	RawFileClass file("RA2MD.INI");
	ConfigINI.Put_Int("MultiPlayer", "PortBase", Session.PortBase, 0);
	ConfigINI.Put_Int("MultiPlayer", "PortPool", FirewallHelper.Port, 0);
	ConfigINI.Save(file, false);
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
extern bool SpeedControlEnabled;
extern int g_CommandLineRouterMode;
extern unsigned char DAT_008175B0;
extern unsigned char DAT_0089F978;
extern bool Debug_Quiet;
void __fastcall Set_Jabber_Option(int value);
void __fastcall Set_Str_Option(int value);
void __fastcall Set_Packet_Loss_Percent(int value);

#define PARM_INSTALL		0xD95C68A2		// "FROMINSTALL"

// FUNCTION: GAMEMD 0x0052F620
bool Parse_Command_Line(int argc, char * argv[])
{
	Special.Init();
	Debug_Map = false;

	for (int index = 1; index < argc; index++) {
		char * string = strupr(argv[index]);

		if (stricmp("-jabber", string) == 0) {
			Set_Jabber_Option(1);
			continue;
		}
		if (stricmp("-str", string) == 0) {
			Set_Str_Option(1);
			continue;
		}
		if (stricmp("-nostr", string) == 0) {
			Set_Str_Option(0);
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

		if (Obfuscate(string) == PARM_INSTALL) {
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

		Set_Packet_Loss_Percent(0);

		if (strstr(string, "-MPDEBUG")) {
			Game::EnableMPSyncDebug = true;
			Session.EnableMultiplayerDebug = true;
		}

		if (strstr(string, "-DROP=")) {
			Set_Packet_Loss_Percent((unsigned short)atoi(string + strlen("-DROP=")));
			continue;
		}

		if (strstr(string, "-SPEEDCONTROL")) {
			SpeedControlEnabled = true;
		}
		if (strstr(string, "-DLINK1")) {
			g_CommandLineRouterMode = 1;
		}
		if (strstr(string, "-NETGEAR")) {
			g_CommandLineRouterMode = 2;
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
						Debug_Quiet = true;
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

void __fastcall Fill_Surface_Rect(Surface * surface, Rect const * rect, bool hide_button);

extern RandomStraw CryptRandom;
int __fastcall Get_Input_Record_Mode(void);

extern int CustomSeed;
// FUNCTION: GAMEMD 0x0052FC20
void Init_Random(void)
{
	DebugString("Init random number\n");
	if (Session.LoadGame || Session.Play || Get_Input_Record_Mode()) {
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
void __fastcall Darken_Surface(Surface * surface, bool update)
{
	if (surface == NULL) {
		surface = HiddenSurface;
	}
	surface->Fill(0);
	int width = surface->Get_Width();
	int height = surface->Get_Height();
	Rect rect(0, 0, width, height);
	BSurface * image = new BSurface(width, height, 2);
	Fill_Surface_Rect(image, &rect, false);
	surface->Blit_From(*image, false, true);
	delete image;
	if (update) {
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

extern MFCD * GameMDMix;
extern MFCD * GameMix;
extern MFCD * CacheMDMix;
extern MFCD * CacheMix;
extern MFCD * LocalMDMix;
extern MFCD * LocalMix;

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

	GameMDMix = new MFCD("RA2MD.MIX", &FastKey);
	if (GameMDMix == NULL) {
		return(false);
	}
	GameMix = new MFCD("RA2.MIX", &FastKey);
	if (GameMix == NULL) {
		return(false);
	}

	DebugStringNoPrefix(" CACHE.MIX");
	CacheMDMix = new MFCD("CACHEMD.MIX", &FastKey);
	if ((CacheMDMix == NULL) || (MFCD::Cache("CACHEMD.MIX") == false)) {
		return(false);
	}

	DebugStringNoPrefix(" CACHE.MIX");
	CacheMix = new MFCD("CACHE.MIX", &FastKey);
	if ((CacheMix == NULL) || (MFCD::Cache("CACHE.MIX") == false)) {
		return(false);
	}

	DebugStringNoPrefix(" CACHE.MIX");
	LocalMDMix = new MFCD("LOCALMD.MIX", &FastKey);
	if (LocalMDMix == NULL) {
		return(false);
	}
	LocalMix = new MFCD("LOCAL.MIX", &FastKey);
	if (LocalMix == NULL) {
		return(false);
	}

	DebugStringNoPrefix(" LOCAL.MIX");
	CD::Set_Required_Disk(temp);
	return(true);
}

extern MFCD * ConquerMDMix;
extern MFCD * ConquerMix;
extern MFCD * CameoMDMix;
extern MFCD * CameoMix;
extern MFCD * GenericMDMix;
extern MFCD * GenericMix;
extern MFCD * IsoGenericMDMix;
extern MFCD * IsoGenericMix;
extern MFCD * MapsMDMix;
extern MFCD * MapsMix;
extern MFCD * MultiMDMix;
extern MFCD * DAT_0087E738;
extern MFCD * MoviesMix;
extern DynamicVectorClass<MFCD *> ExpandMapsMix;
extern DynamicVectorClass<MFCD *> MoviesMixLocal;

#include "filesystem.h"

unsigned char * FileSystem::GRFXTXT_PAL;
SHPStruct * FileSystem::GRFXTXT_SHP;
ConvertClass * FileSystem::GRFXTXT_Convert;

// FUNCTION: GAMEMD 0x00530460
bool Init_Secondary_Mixfiles(void)
{
	char name[_MAX_PATH];
	int cd;

	if (CCFileClass("CONQMD.MIX").Is_Available()) {
		ConquerMDMix = new MFCD("CONQMD.MIX", &FastKey);
	}
	DebugStringNoPrefix(" CONQMD.MIX");
	if (ConquerMDMix == NULL) return false;

	if (GenericMDMix != NULL) {
		delete GenericMDMix;
	}
	MFCD * mix = new MFCD("GENERMD.MIX", &FastKey);
	GenericMDMix = mix;
	mix->Cache();
	if (GenericMix != NULL) {
		delete GenericMix;
	}
	GenericMix = new MFCD("GENERIC.MIX", &FastKey);
	GenericMix->Cache();
	if (IsoGenericMDMix != NULL) {
		delete IsoGenericMDMix;
	}
	IsoGenericMDMix = new MFCD("ISOGENMD.MIX", &FastKey);
	if (IsoGenericMix != NULL) {
		delete IsoGenericMix;
	}
	IsoGenericMix = new MFCD("ISOGEN.MIX", &FastKey);

	if (CCFileClass("CONQUER.MIX").Is_Available()) {
		ConquerMix = new MFCD("CONQUER.MIX", &FastKey);
	}
	DebugStringNoPrefix(" CONQUER.MIX");
	if (ConquerMix == NULL) return false;
	if (CCFileClass("CAMEOMD.MIX").Is_Available()) {
		CameoMDMix = new MFCD("CAMEOMD.MIX", &FastKey);
	}
	DebugStringNoPrefix(" CAMEOMD.MIX");
	if (CameoMDMix == NULL) return false;
	if (CCFileClass("CAMEO.MIX").Is_Available()) {
		CameoMix = new MFCD("CAMEO.MIX", &FastKey);
	}
	DebugStringNoPrefix(" CAMEO.MIX");
	if (CameoMix == NULL) return false;

	cd = CD::Get_Current_Disk(TIMER_SECOND) + 1;
	if (CD::Is_Override_Swap() == true) {
		strcpy(name, "MAPSMD*.MIX");
		if (CDFileClass::Find_First_File(name) == true) {
			DebugStringNoPrefix(" %s", name);
			MapsMDMix = new MFCD(name, &FastKey);
			while (CDFileClass::Find_Next_File(name) == true) {
				DebugStringNoPrefix(" %s", name);
				MFCD * mix = new MFCD(name, &FastKey);
				if (mix != NULL) {
					ExpandMapsMix.Add(mix);
				}
			}
			CDFileClass::Find_Close();
		} else {
			strcpy(name, "MAPS*.MIX");
			if (CDFileClass::Find_First_File(name) == true) {
				DebugStringNoPrefix(" %s", name);
				MapsMix = new MFCD(name, &FastKey);
				while (CDFileClass::Find_Next_File(name) == true) {
					DebugStringNoPrefix(" %s", name);
					MFCD * mix = new MFCD(name, &FastKey);
					if (mix != NULL) {
						ExpandMapsMix.Add(mix);
					}
				}
				CDFileClass::Find_Close();
			}
		}
	} else {
		sprintf(name, "MAPSMD%02d.MIX", cd);
		if (CCFileClass(name).Is_Available()) {
			MapsMDMix = new MFCD(name, &FastKey);
		}
		DebugStringNoPrefix(" %s", name);
		sprintf(name, "MAPS%02d.MIX", cd);
		if (CCFileClass(name).Is_Available()) {
			MapsMix = new MFCD(name, &FastKey);
		}
		DebugStringNoPrefix(" %s", name);
	}
	if (MapsMDMix == NULL) return false;

	if (CCFileClass("MULTIMD.MIX").Is_Available()) {
		MultiMDMix = new MFCD("MULTIMD.MIX", &FastKey);
	}
	DebugStringNoPrefix(" MULTIMD.MIX");
	if (MultiMDMix == NULL) return false;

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
			MoviesMix = new MFCD(name, &FastKey);
			while (CDFileClass::Find_Next_File(name) == true) {
				DebugStringNoPrefix(" %s", name);
				MFCD * mix = new MFCD(name, &FastKey);
				if (mix != NULL) {
					MoviesMixLocal.Add(mix);
				}
			}
			CDFileClass::Find_Close();
		} else {
			strcpy(name, "MOVIES*.MIX");
			DebugStringNoPrefix(" %s", name);
			MoviesMix = new MFCD(name, &FastKey);
			while (CDFileClass::Find_Next_File(name) == true) {
				DebugStringNoPrefix(" %s", name);
				MFCD * mix = new MFCD(name, &FastKey);
				if (mix != NULL) {
					MoviesMixLocal.Add(mix);
				}
			}
			CDFileClass::Find_Close();
		}
	} else {
		sprintf(name, "MOVMD%02d.MIX", cd);
		if (CCFileClass(name).Is_Available()) {
			MoviesMix = new MFCD(name, &FastKey);
		} else {
			sprintf(name, "MOVIES%02d.MIX", cd);
			if (CCFileClass(name).Is_Available()) {
				MoviesMix = new MFCD(name, &FastKey);
			}
		}
		DebugStringNoPrefix(" %s", name);
	}
	return MoviesMix ? true : false;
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
#include "ra2enums.h"




static ShapeSet const * Load_Mouse_Shapes(bool & allocated)
{
	return static_cast<ShapeSet const *>(FileSystem::LoadWholeFileEx("MOUSE.SHA", allocated));
}

// FUNCTION: GAMEMD 0x005312A0
void Draw_Loading_Screen(void)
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
	BitFont * font = Font_From_TPF(TPF_TEXT);
	textpt.X = 0;
	textpt.Y = bounds.Height - 40;
	if (font) {
		textpt.X = bounds.Width - font->String_Pixel_Width(text, 0) - 10;
	}
	Fancy_Text_Print_Wide(text, HiddenSurface, &bounds, &textpt, 0xFFFF, TBLACK, TPF_TEXT);

	text = StringTable::LoadString("GUI:WWBrand", NULL, "D:\\ra2mdpost\\Init.CPP", 0x134D);
	if (font) {
		textpt.X = bounds.Width - font->String_Pixel_Width(text, 0) - 10;
		textpt.Y = textpt.Y + font->LineHeight + 3;
	}
	Fancy_Text_Print_Wide(text, HiddenSurface, &bounds, &textpt, 0xFFFF, TBLACK, TPF_TEXT);

	text = StringTable::LoadString("GUI:LoadingEx", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1357);
	textpt.X = 10;
	textpt.Y = 10;
	Fancy_Text_Print_Wide(text, HiddenSurface, &bounds, &textpt, 0xFFFF, TBLACK, TPF_TEXT);

	text = StringTable::LoadString("GUI:TradeMarkTop", NULL, "D:\\ra2mdpost\\Init.CPP", 0x135E);
	textpt.X = 10;
	textpt.Y = bounds.Height - 40;
	Fancy_Text_Print_Wide(text, HiddenSurface, &bounds, &textpt, 0xFFFF, TBLACK, TPF_TEXT);

	text = StringTable::LoadString("GUI:TradeMarkBottom", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1365);
	textpt.X = 10;
	textpt.Y = textpt.Y + font->LineHeight + 3;
	Fancy_Text_Print_Wide(text, HiddenSurface, &bounds, &textpt, 0xFFFF, TBLACK, TPF_TEXT);

	Update_Visible_Surface(true, HiddenSurface);
	TitlePageEndTime = AudioGetTime() + 5000;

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
	if (ConquerMDMix == NULL || !ConquerMDMix->Cache()) {
		return(false);
	}
	if (ConquerMix == NULL || !ConquerMix->Cache()) {
		return(false);
	}
	if (CameoMDMix == NULL || !CameoMDMix->Cache()) {
		return(false);
	}
	if (CameoMix == NULL || !CameoMix->Cache()) {
		return(false);
	}

	Call_Back();
	return(Init_One_Time_Systems());
}

// FUNCTION: GAMEMD 0x005318C0
bool Save_Recording_Values(CCFileClass & file)
{
	DebugString("Saving recording values for scenario : %s\n", Scen->ScenarioName);
	file.Write(&BuildLevel, sizeof(BuildLevel));
	file.Write(&Seed, sizeof(Seed));
	file.Write(&Scen->Scenario, sizeof(Scen->Scenario));
	file.Write(Scen->ScenarioName, sizeof(Scen->ScenarioName));
	file.Write(&Whom, sizeof(Whom));
	file.Write(&Special, sizeof(SpecialClass));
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
	file.Read(&Whom, sizeof(Whom));
	file.Read(&Special, sizeof(SpecialClass));
	file.Read(&Options, sizeof(OptionsClass));
	DebugString("Loaded recording values for scenario : %s\n", Scen->ScenarioName);
	return(true);
}

char CPUInfo[128];
char RAMInfo[128];
char VRAMInfo[128];
char BlitInfo[128];
char ProfileInfo[128];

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

	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return rc;
	}

	res = (int *)GetWindowLong(window, DWL_USER);

	switch (message) {
		case OD_SUBCLASSED:
			handle = GetDlgItem(window, IDC_VERSION_INFO);
			SendMessage(handle, OD_ADDSTRINGW, 0, (LPARAM)StringTable::LoadString("TXT_SHORT_TITLE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1630));

			sprintf(buffer, "Version %s", Version_Name());
			SendMessage(handle, OD_ADDSTRING, 0, (LPARAM)buffer);

			sprintf(buffer, "Internal Version %s", VerNum.Version_Name());
			SendMessage(handle, OD_ADDSTRING, 0, (LPARAM)buffer);

			build_date[0] = 0;
			Build_Date_String(build_date, sizeof(build_date));
			sprintf(buffer, "Release Build: %s by %s - %s", Build_Number_String(build_number, sizeof(build_number)), Build_By_String(build_by, sizeof(build_by)), build_date);
			SendMessage(handle, OD_ADDSTRING, 0, (LPARAM)buffer);

			cpu_type = PROC_PENTIUM_PRO;
			mmx = false;
			SendMessage(handle, OD_ADDSTRING, 0, (LPARAM)CPUInfo);
			SendMessage(handle, OD_ADDSTRING, 0, (LPARAM)RAMInfo);
			SendMessage(handle, OD_ADDSTRING, 0, (LPARAM)VRAMInfo);
			SendMessage(handle, OD_ADDSTRING, 0, (LPARAM)BlitInfo);
			SendMessage(handle, OD_ADDSTRING, 0, (LPARAM)ProfileInfo);
			Get_CPU_Type(cpu_type, mmx, NULL, 0);
			sprintf(buffer, "MMX %s, Vendor: %s", mmx ? "Yes" : "No", &VendorID);
			SendMessage(handle, OD_ADDSTRING, 0, (LPARAM)buffer);

			Get_Language_Version(buffer);
			SendMessage(handle, OD_ADDSTRING, 0, (LPARAM)buffer);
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


namespace OwnerDraw {
	HWND __fastcall Begin_Dialog(int id, DLGPROC proc, int extra);
	void __fastcall End_Dialog(HWND window);
}

// FUNCTION: GAMEMD 0x00531C30
void Version_Dialog(void)
{
	HWND dialog;
	int res = 0;

	dialog = OwnerDraw::Begin_Dialog(IDD_VERSION, (DLGPROC)Version_Dialog_Proc, 0);
	if (dialog != NULL) {
		SetWindowLong(dialog, DWL_USER, (LONG)&res);
		OwnerDraw::Display_Dialog(dialog);

		while (res == 0) {
			if (OwnerDraw::Dialog_Message_Handler() == true) {
				break;
			}
			Title_Screen_Restore();
		}
		OwnerDraw::End_Dialog(dialog);
	}
}

char CheatInputBuffer[32];
void __fastcall Show_Title_Movie(HWND dialog);

static bool Cheat_Key_Process(char chr)
{
	if (!isalnum(chr) || chr == '~') {
		memset(CheatInputBuffer, 0, sizeof(CheatInputBuffer));
		return(false);
	}

	char tmp[2];
	tmp[0] = chr;
	tmp[1] = 0;
	DebugStringNoPrefix(tmp);

	int len = strlen(CheatInputBuffer);
	if (len >= (int)sizeof(CheatInputBuffer) - 1) {
		len = 0;
		CheatInputBuffer[0] = 0;
	}
	CheatInputBuffer[len] = toupper(chr);

	for (int c = 0; c < ARRAY_SIZE(CheatEntries); c++) {
		if (strstr(CheatInputBuffer, CheatEntries[c].CheatString) != NULL) {
			*CheatEntries[c].State = !(*CheatEntries[c].State);
			memset(CheatInputBuffer, 0, sizeof(CheatInputBuffer));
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
	int retval = SEL_NONE;

	CD::Set_Required_Disk(DISK_ANY);

	dialog = OwnerDraw::Begin_Dialog(IDD_MAIN_MENU, (DLGPROC)Main_Menu_Dialog_Proc, 0);
	if (dialog != NULL) {
		SetWindowLong(dialog, DWL_USER, (LONG)&retval);
		Center_Window_Within_Window(dialog, MainWindow);
		OwnerDraw::Display_Dialog(dialog);
		SetFocus(MainWindow);

		Show_Title_Movie(dialog);

		do {
			if (OwnerDraw::Dialog_Message_Handler()) {
				retval = SEL_EXIT;
			}
			Title_Screen_Restore();

			if (Keyboard->Check()) {
				int input = Keyboard->Get();
				if ((input & KN_RLSE_BIT) == 0) {
					if (Cheat_Key_Process((char)input) == true) {
						VocClass::PlayGlobal(Rule->OptionsChanged, 1.0f, AUDIO_PAN_CENTER);
						Title_Screen_Restore(true);
					}
				}
			}
		} while (retval == SEL_NONE);

		OwnerDraw::End_Dialog(dialog);

		SYSTEMTIME t;
		GetSystemTime(&t);
		CryptRandom.Seed_Byte(t.wMilliseconds);
	} else {
		retval = SEL_EXIT;
	}

	SetFocus(MainWindow);
	return(retval);
}

// FUNCTION: GAMEMD 0x00531F60
BOOL CALLBACK Main_Menu_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int * res;

	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);
	if (rc) {
		return(rc);
	}

	res = (int *)GetWindowLong(window, DWL_USER);

	switch (message) {
		case OD_SUBCLASSED: {
			HWND control = GetDlgItem(window, IDC_VERSION_TEXT);
			wchar_t text[128];
			swprintf(text, L"%s %s", StringTable::LoadString("GUI:Version", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1757), Narrow_To_Wide(VerNum.Version_Name()));
			SendMessage(control, OD_SETTEXTW, 0, (LPARAM)text);
		}
		break;
		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_SINGLE_PLAYER: *res = SEL_SINGLE_PLAYER; break;
				case IDC_WWONLINE: *res = SEL_INTERNET; break;
				case IDC_NETWORK: *res = SEL_NETWORK; break;
				case IDC_MOVIES_AND_CREDITS: *res = SEL_EXTRAS; break;
				case IDC_OPTIONS: *res = SEL_OPTIONS; break;
				case IDC_EXIT_GAME: *res = SEL_CONFIRM_EXIT; break;
			}
			break;
		case WM_PAINT:
			HWND item = GetDlgItem(window, IDC_TITLE_MOVIE);
			SendMessage(item, OD_DRAWMOVIE, 0, 0);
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
void Leave_Game_Hook(void)
{
}

// FUNCTION: GAMEMD 0x00532140
void FUN_00532140(void)
{
}

extern char _cmd_buffer[];
wchar_t _cmd_text[128];
bool ShowCursorCoordinates;
void __fastcall Group_Assign(int group);
void __fastcall Group_Select(int group);
void __fastcall Group_Reselect(int group);
void __fastcall Group_Select_Members(int group);
void Deploy_Command(void);
void Guard_Command(void);
void Stop_Command(void);
void All_To_Cheer_Command(void);
void Scatter_Command(void);
void Center_On_Base(void);
void Alliance_Command(void);
void Delete_Command(void);
void Command_Beacon(void);
void __fastcall Command_Planning_Mode_On(bool button);
void __fastcall Command_Planning_Mode_Off(bool button);
void __fastcall Combatant_Select_Command(bool clear);
void Type_Select_Key_Down(void);
void Type_Select_Key_Up(void);
void __fastcall Health_Nav_Command(bool redraw);
void __fastcall Veterancy_Nav_Command(bool redraw);
void Center_On_Radar_Event(void);
BuildingClass * Get_Structure_Tab_Object(void);
BuildingClass * Get_Defense_Tab_Object(void);
unsigned int __fastcall Compute_Name_CRC_W(wchar_t * name);
extern int LastTauntTime;

class CreateTeamCommandClass : public CommandClass
{
	public:
		CreateTeamCommandClass(int team) : Team(team) {}

		virtual char const * Get_Unique_Name(void) const
		{
			sprintf(_cmd_buffer, "TeamCreate_%d", Team);
			return _cmd_buffer;
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			swprintf(_cmd_text, StringTable::LoadString("TXT_CREATE_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1815), Team);
			return _cmd_text;
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1817);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			swprintf(_cmd_text, StringTable::LoadString("TXT_CREATE_TEAM_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1819), Team);
			return _cmd_text;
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
		virtual char const * Get_Unique_Name(void) const
		{
			return "StructureTab";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_STRUCTURE_TAB", NULL, "D:\\ra2mdpost\\Init.CPP", 0x182A);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x182C);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_STRUCTURE_TAB_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x182E);
		}
		virtual void Execute(int key) const
		{
			if (Map.Column[SIDEBAR_TAB_BUILDING].Has_Buildables()) {
				Map.SetTab(SIDEBAR_TAB_BUILDING);
				BuildingClass * building = Get_Structure_Tab_Object();
				if (building != NULL) {
					PlayerPtr->Manual_Place(building->Who_Can_Build_Me(false, false), building);
				}
			}
		}
};

class SetDefenseTabCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "DefenseTab";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_DEFENSE_TAB", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1844);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1846);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_DEFENSE_TAB_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1848);
		}
		virtual void Execute(int key) const
		{
			if (Map.Column[SIDEBAR_TAB_DEFENSE].Has_Buildables()) {
				Map.SetTab(SIDEBAR_TAB_DEFENSE);
				BuildingClass * building = Get_Defense_Tab_Object();
				if (building != NULL) {
					PlayerPtr->Manual_Place(building->Who_Can_Build_Me(false, false), building);
				}
			}
		}
};

class SetInfantryTabCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "InfantryTab";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_INFANTRY_TAB", NULL, "D:\\ra2mdpost\\Init.CPP", 0x185E);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1860);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_INFANTRY_TAB_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1862);
		}
		virtual void Execute(int key) const
		{
			if (Map.Column[SIDEBAR_TAB_INFANTRY].Has_Buildables()) {
				Map.SetTab(SIDEBAR_TAB_INFANTRY);
			}
		}
};

class SetUnitTabCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "UnitTab";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_UNIT_TAB", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1873);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1875);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_UNIT_TAB_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1877);
		}
		virtual void Execute(int key) const
		{
			if (Map.Column[SIDEBAR_TAB_UNIT].Has_Buildables()) {
				Map.SetTab(SIDEBAR_TAB_UNIT);
			}
		}
};

class SelectTeamCommandClass : public CommandClass
{
	public:
		SelectTeamCommandClass(int team) : Team(team) {}

		virtual char const * Get_Unique_Name(void) const
		{
			sprintf(_cmd_buffer, "TeamSelect_%d", Team);
			return _cmd_buffer;
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			swprintf(_cmd_text, StringTable::LoadString("TXT_SELECT_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1894), Team);
			return _cmd_text;
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1896);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			swprintf(_cmd_text, StringTable::LoadString("TXT_SELECT_TEAM_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1898), Team);
			return _cmd_text;
		}
		virtual void Execute(int key) const
		{
			Group_Select(Team);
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
			sprintf(_cmd_buffer, "TeamAddSelect_%d", Team);
			return _cmd_buffer;
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			swprintf(_cmd_text, StringTable::LoadString("TXT_ADD_SELECT_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x18B6), Team);
			return _cmd_text;
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x18B8);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			swprintf(_cmd_text, StringTable::LoadString("TXT_ADD_SELECT_TEAM_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x18BA), Team);
			return _cmd_text;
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
			sprintf(_cmd_buffer, "TeamCenter_%d", Team);
			return _cmd_buffer;
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			swprintf(_cmd_text, StringTable::LoadString("TXT_CENTER_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x18D9), Team);
			return _cmd_text;
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_TEAM", NULL, "D:\\ra2mdpost\\Init.CPP", 0x18DB);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			swprintf(_cmd_text, StringTable::LoadString("TXT_CENTER_TEAM_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x18DD), Team);
			return _cmd_text;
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
			sprintf(_cmd_buffer, "Taunt_%d", Team);
			return _cmd_buffer;
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			swprintf(_cmd_text, StringTable::LoadString("TXT_TAUNT_NUMBER", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1900), Team);
			return _cmd_text;
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_TAUNT", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1905);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			swprintf(_cmd_text, StringTable::LoadString("TXT_TAUNT_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1909), Team);
			return _cmd_text;
		}
		virtual void Execute(int key) const
		{
			if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
				if (!Session.MultiplayerObserver) {
					int now = timeGetTime();
					if (LastTauntTime == -1 || now - LastTauntTime > 5000) {
						if ((Session.LANTaunts && Session.Type == GAME_IPX) || (Session.WOLTaunts && Session.Type == GAME_INTERNET)) {
							LastTauntTime = now;

							GlobalPacketType packet;
							packet.Command = NET_TAUNT;
							strcpy(packet.Name, Wide_To_Narrow(Session.Players[0]->Name));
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

class NextObjectCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "NextObject";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_NEXT_OBJECT", NULL, "D:\\ra2mdpost\\Init.CPP", 0x197E);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1980);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_NEXT_OBJECT_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1982);
		}
		virtual void Execute(int key) const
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
};

class PlanningModeCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "PlanningMode";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("Cmnd:PlanningMode", NULL, "D:\\ra2mdpost\\Init.CPP", 0x19B4);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_CONTROL", NULL, "D:\\ra2mdpost\\Init.CPP", 0x19B6);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("Cmnd:PlanningModeDesc", NULL, "D:\\ra2mdpost\\Init.CPP", 0x19B8);
		}
		virtual bool PreventCombinationOverride(int key) const
		{
			return (key & WWKEY_SHIFT_BIT) || (key & WWKEY_CTRL_BIT) || (key & WWKEY_ALT_BIT);
		}
		virtual bool ExtraTriggerCondition(int key) const
		{
			return true;
		}
		virtual bool DiscardRepeats(int key) const
		{
			return !(key & WWKEY_RLS_BIT);
		}
		virtual void Execute(int key) const
		{
			if (key & WWKEY_RLS_BIT) {
				Command_Planning_Mode_Off(false);
			} else {
				Command_Planning_Mode_On(false);
			}
		}
};

class CombatantSelectCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "CombatantSelect";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("Cmnd:CombatantSelect", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A08);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A0A);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("Cmnd:CombatantSelectDesc", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A0C);
		}
		virtual bool PreventCombinationOverride(int key) const
		{
			return (key & WWKEY_SHIFT_BIT) != 0;
		}
		virtual void Execute(int key) const
		{
			Combatant_Select_Command((key & WWKEY_SHIFT_BIT) == 0);
		}
};

class TypeSelectCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "TypeSelect";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("Cmnd:TypeSelect", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A22);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A24);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("Cmnd:TypeSelectDesc", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A26);
		}
		virtual bool PreventCombinationOverride(int key) const
		{
			return (key & WWKEY_SHIFT_BIT) != 0;
		}
		virtual bool ExtraTriggerCondition(int key) const
		{
			return true;
		}
		virtual bool DiscardRepeats(int key) const
		{
			return !(key & WWKEY_RLS_BIT);
		}
		virtual void Execute(int key) const
		{
			if (key & WWKEY_RLS_BIT) {
				Type_Select_Key_Up();
			} else {
				Type_Select_Key_Down();
			}
		}
};

class HealthNavCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "HealthNav";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("Cmnd:HealthNavigation", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A48);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A4A);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("Cmnd:HealthNavigationDesc", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A4C);
		}
		virtual bool PreventCombinationOverride(int key) const
		{
			return (key & WWKEY_SHIFT_BIT) != 0;
		}
		virtual void Execute(int key) const
		{
			Health_Nav_Command((key & WWKEY_SHIFT_BIT) == 0);
		}
};

class VeterancyNavCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "VeterancyNav";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("Cmnd:VetNavigation", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A62);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A64);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("Cmnd:VetNavigationDesc", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1A66);
		}
		virtual bool PreventCombinationOverride(int key) const
		{
			return (key & WWKEY_SHIFT_BIT) != 0;
		}
		virtual void Execute(int key) const
		{
			Veterancy_Nav_Command((key & WWKEY_SHIFT_BIT) == 0);
		}
};

class PrevObjectCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "PreviousObject";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_PREV_OBJECT", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1AA1);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1AA3);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_PREV_OBJECT_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1AA5);
		}
		virtual void Execute(int key) const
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
};

class StopCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "StopObject";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_STOP_OBJECT", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1ACA);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_CONTROL", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1ACC);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_STOP_OBJECT_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1ACE);
		}
		virtual void Execute(int key) const
		{
			Stop_Command();
		}
};

class AllToCheerCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "AllToCheer";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("Cmnd:AllCheer", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1ADC);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_CONTROL", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1ADE);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("Cmnd:AllCheerDesc", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1AE0);
		}
		virtual void Execute(int key) const
		{
			All_To_Cheer_Command();
		}
};

class DeployCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "DeployObject";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_DEPLOY_OBJECT", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1AF7);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_CONTROL", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1AF9);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_DEPLOY_OBJECT_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1AFB);
		}
		virtual void Execute(int key) const
		{
			Deploy_Command();
		}
};

class GuardCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "GuardObject";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_GUARD", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B13);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_CONTROL", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B15);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_GUARD_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B17);
		}
		virtual void Execute(int key) const
		{
			Guard_Command();
		}
};

class ScatterCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "ScatterObject";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_SCATTER", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B30);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_CONTROL", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B32);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_SCATTER_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B34);
		}
		virtual void Execute(int key) const
		{
			Scatter_Command();
		}
};

class CenterViewCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "CenterView";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_CENTER_VIEW", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B4B);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B4D);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_CENTER_VIEW_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B4F);
		}
		virtual void Execute(int key) const
		{
			if (CurrentObject.Count() > 0) {
				Map.Center_Map();
				Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
			}
		}
};

class CenterBaseCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "CenterBase";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_CENTER_BASE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B6A);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_SELECTION", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B6C);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_CENTER_BASE_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B6E);
		}
		virtual void Execute(int key) const
		{
			Center_On_Base();
		}
};

class AllianceCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "ToggleAlliance";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_ALLIANCE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B85);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_CONTROL", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B87);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_ALLIANCE_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1B89);
		}
		virtual void Execute(int key) const
		{
			Alliance_Command();
		}
};

class ToggleRepairCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "ToggleRepair";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_REPAIR_MODE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1BBF);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1BC1);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_REPAIR_MODE_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1BC3);
		}
		virtual void Execute(int key) const
		{
			Map.Repair_Mode_Control(-1);
		}
};

class ToggleSellCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "ToggleSell";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_SELL_MODE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1BD9);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1BDB);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_SELL_MODE_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1BDD);
		}
		virtual void Execute(int key) const
		{
			Map.Sell_Mode_Control(-1);
		}
};

class BeaconPlacementCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "PlaceBeacon";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_PLACE_BEACON", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C04);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C06);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_PLACE_BEACON_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C08);
		}
		virtual void Execute(int key) const
		{
			if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH) {
				Command_Beacon();
			}
		}
};

class CenterREventCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "CenterOnRadarEvent";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_RADAR_EVENT", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C1B);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C1D);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_RADAR_EVENT_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C1F);
		}
		virtual void Execute(int key) const
		{
			Center_On_Radar_Event();
		}
};

class SidebarUpCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "SidebarUp";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_SIDEBAR_UP", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C51);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C53);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_SIDEBAR_UP_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1C55);
		}
		virtual void Execute(int key) const
		{
			Map.Scroll(true, -1);
		}
};

class SidebarDownCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "SidebarDown";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_SIDEBAR_DOWN", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1CDD);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1CDF);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_SIDEBAR_DOWN_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1CE1);
		}
		virtual void Execute(int key) const
		{
			Map.Scroll(false, -1);
		}
};

class OptionsCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "Options";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_OPTIONS", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1D6A);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1D6C);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_OPTIONS_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1D6E);
		}
		virtual void Execute(int key) const
		{
			Queue_Options();
		}
};

class View1CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "View1";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_VIEW_BOOKMARK1", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E1B);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E1D);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_VIEW_BOOKMARK1_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E1F);
		}
		virtual void Execute(int key) const
		{
			Coord coord(Scen->Views[0]);
			coord.Z = Map.Get_Height_GL(coord);
			TacticalMap->Set_Tactical_Position(coord);
			if (Map.PendingObject) {
				Map.Set_Cursor_Pos();
			}
		}
};

class View2CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "View2";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_VIEW_BOOKMARK2", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E3F);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E41);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_VIEW_BOOKMARK2_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E43);
		}
		virtual void Execute(int key) const
		{
			Coord coord(Scen->Views[1]);
			coord.Z = Map.Get_Height_GL(coord);
			TacticalMap->Set_Tactical_Position(coord);
			if (Map.PendingObject) {
				Map.Set_Cursor_Pos();
			}
		}
};

class View3CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "View3";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_VIEW_BOOKMARK3", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E63);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E65);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_VIEW_BOOKMARK3_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E67);
		}
		virtual void Execute(int key) const
		{
			Coord coord(Scen->Views[2]);
			coord.Z = Map.Get_Height_GL(coord);
			TacticalMap->Set_Tactical_Position(coord);
			if (Map.PendingObject) {
				Map.Set_Cursor_Pos();
			}
		}
};

class View4CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "View4";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_VIEW_BOOKMARK4", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E87);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E89);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_VIEW_BOOKMARK4_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1E8B);
		}
		virtual void Execute(int key) const
		{
			Coord coord(Scen->Views[3]);
			coord.Z = Map.Get_Height_GL(coord);
			TacticalMap->Set_Tactical_Position(coord);
			if (Map.PendingObject) {
				Map.Set_Cursor_Pos();
			}
		}
};

class SetView1CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "SetView1";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_SET_BOOKMARK1", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EAB);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EAD);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_SET_BOOKMARK1_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EAF);
		}
		virtual void Execute(int key) const
		{
			Point2D pixel = TacticalMap->Get_Relative_Tactical_Position();
			Scen->Views[0] = TacticalMap->Pixel_To_Cell(pixel);
		}
};

class SetView2CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "SetView2";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_SET_BOOKMARK2", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EC6);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EC8);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_SET_BOOKMARK2_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1ECA);
		}
		virtual void Execute(int key) const
		{
			Point2D pixel = TacticalMap->Get_Relative_Tactical_Position();
			Scen->Views[1] = TacticalMap->Pixel_To_Cell(pixel);
		}
};

class SetView3CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "SetView3";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_SET_BOOKMARK3", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EE1);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EE3);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_SET_BOOKMARK3_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EE5);
		}
		virtual void Execute(int key) const
		{
			Point2D pixel = TacticalMap->Get_Relative_Tactical_Position();
			Scen->Views[2] = TacticalMap->Pixel_To_Cell(pixel);
		}
};

class SetView4CommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "SetView4";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_SET_BOOKMARK4", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EFC);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1EFE);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_SET_BOOKMARK4_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1F00);
		}
		virtual void Execute(int key) const
		{
			Point2D pixel = TacticalMap->Get_Relative_Tactical_Position();
			Scen->Views[3] = TacticalMap->Pixel_To_Cell(pixel);
		}
};

class FollowCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "Follow";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return StringTable::LoadString("TXT_FOLLOW", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1F17);
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return StringTable::LoadString("TXT_INTERFACE", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1F19);
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return StringTable::LoadString("TXT_FOLLOW_DESC", NULL, "D:\\ra2mdpost\\Init.CPP", 0x1F1B);
		}
		virtual void Execute(int key) const
		{
			if (CurrentObject.Count() != 0 && Map.Object_To_Follow() == NULL) {
				Map.Set_To_Follow(CurrentObject[0]);
			} else {
				Map.Break_Follow_Mode();
			}
		}
};

class MultiplayerDebugCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "MultiplayerDebug";
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return L"Debug";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return L"Multiplayer debug info";
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return L"Turns multiplayer debug on or off.";
		}
		virtual void Execute(int key) const
		{
			if (Session.EnableMultiplayerDebug) {
				Session.DrawMPDebugStats = !Session.DrawMPDebugStats;
			}
		}
};

class MultiplayerSyncCommandClass : public CommandClass
{
	public:
		virtual char const * Get_Unique_Name(void) const
		{
			return "ExtraSyncChecking";
		}
		virtual wchar_t const * Get_Category(void) const
		{
			return L"Debug";
		}
		virtual wchar_t const * Get_Display_Name(void) const
		{
			return L"Game sync logging";
		}
		virtual wchar_t const * Get_Description(void) const
		{
			return L"Turns extra game sync logging on or off.";
		}
		virtual void Execute(int key) const
		{
			Game::EnableMPSyncDebug = !Game::EnableMPSyncDebug;
			if (Game::EnableMPSyncDebug) {
				Session.Messages.Add_Message(NULL, 0, Narrow_To_Wide("Extra sync info ON"), 3, TextPrintType(TPF_USE_GRAD_PAL|TPF_6PT_GRAD|TPF_FULLSHADOW), 0x96, false);
			} else {
				Session.Messages.Add_Message(NULL, 0, Narrow_To_Wide("Extra sync info OFF"), 3, TextPrintType(TPF_USE_GRAD_PAL|TPF_6PT_GRAD|TPF_FULLSHADOW), 0x96, false);
			}
		}
};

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
			if (Session.Type == GAME_INTERNET) {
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
void __fastcall Delete_All_Bolts(void);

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

extern DynamicVectorClass<AbstractClass *> ObjectsToDelete;
class BeaconManagerClass;
extern BeaconManagerClass BeaconManager;

extern DynamicVectorClass<AirstrikeClass *> Airstrikes;
extern DynamicVectorClass<BombClass *> AllBombObjects;

// FUNCTION: GAMEMD 0x00534450
void Delete_All_Objects(void)
{
	ScenarioInit++;
	ObjectsToDelete.Reset_Active();
	ObjectsToDelete.Clear();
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
	while (TrackedRadSites.Count()) {
		delete TrackedRadSites[0];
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
	while (CaptureManagerArray.Count()) {
		delete CaptureManagerArray[0];
	}
	Process_Deferred_Deletion();
	while (InGameDiskLasers.Count()) {
		delete InGameDiskLasers[0];
	}
	Process_Deferred_Deletion();
	while (LiveParasites.Count()) {
		delete LiveParasites[0];
	}
	Process_Deferred_Deletion();
	while (GameTemporalRegistry.Count()) {
		delete GameTemporalRegistry[0];
	}
	Process_Deferred_Deletion();
	while (Airstrikes.Count()) {
		delete Airstrikes[0];
	}
	Process_Deferred_Deletion();
	while (SpawnManagerList.Count()) {
		delete SpawnManagerList[0];
	}
	Process_Deferred_Deletion();
	while (AllBombObjects.Count()) {
		delete AllBombObjects[0];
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
	Delete_All_Bolts();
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

extern MFCD * TheaterMDData;
extern MFCD * TheaterData;
extern MFCD * TheaterDat;
extern MFCD * IsometricTheaterMDData;
extern MFCD * IsometricTheaterData;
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
		if (TheaterMDData != NULL) {
			delete TheaterMDData;
		}
		TheaterMDData = NULL;
		if (Scen->Theater == THEATER_SNOW) {
			TheaterMDData = new MFCD(n.rootmd, &FastKey);
			TheaterMDData->Cache((Buffer const *)NULL);
		}

		if (TheaterData != NULL) {
			delete TheaterData;
		}
		TheaterData = new MFCD(n.fullname, &FastKey);

		if (TheaterDat != NULL) {
			delete TheaterDat;
		}
		TheaterDat = new MFCD(n.shortname, &FastKey);
		TheaterDat->Cache((Buffer const *)NULL);

		TheaterData->Cache((Buffer const *)NULL);
		Session.Update_Progress(6);

		if (IsometricTheaterMDData != NULL) {
			delete IsometricTheaterMDData;
		}
		IsometricTheaterMDData = new MFCD(n.palmd, &FastKey);

		if (IsometricTheaterData != NULL) {
			delete IsometricTheaterData;
		}
		IsometricTheaterData = new MFCD(n.isofullname, &FastKey);

		Session.Update_Progress(12);

		wsprintf(n.fullname, "%s.PAL", Theaters[theater].Root);

		unsigned char * ptr = (unsigned char *)FileSystem::LoadFile(n.fullname, false);
		if (ptr != NULL) {
			for (int color = 0; color < PaletteClass::COLOR_COUNT; color++) {
				unsigned char r = (unsigned char)((*ptr++)<<2);
				unsigned char g = (unsigned char)((*ptr++)<<2);
				unsigned char b = (unsigned char)((*ptr++)<<2);
				GamePalette[color] = RGBClass(r, g, b);
			}
		} else {
			for (int color = 0; color < PaletteClass::COLOR_COUNT; color++) {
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
		TechnoTypeClass::Load_All_Palettes();
		Session.Update_Progress(25);
	}
}

extern MFCD * NeutralMix;
extern MFCD * NeutralMDMix;

// FUNCTION: GAMEMD 0x00534DE0
bool Release_Neutral_Mix(void)
{
	if (NeutralMix != NULL) {
		DebugString("     Releasing %s\n", NeutralMix->Filename);
		delete NeutralMix;
		NeutralMix = NULL;
	}
	if (NeutralMDMix != NULL) {
		DebugString("     Releasing %s\n", NeutralMDMix->Filename);
		delete NeutralMDMix;
		NeutralMDMix = NULL;
	}
	return(true);
}

// FUNCTION: GAMEMD 0x00534E50
bool Load_Neutral_Mix(void)
{
	bool ready = NeutralMix == NULL || Release_Neutral_Mix();
	ready = ready && (NeutralMDMix == NULL || Release_Neutral_Mix());
	if (!ready) return(false);
	NeutralMDMix = new MFCD("NTRLMD.MIX", &FastKey);
	if (NeutralMDMix == NULL) return false;
	DebugStringNoPrefix("LOADED NTRLMD.MIX");
	NeutralMix = new MFCD("NEUTRAL.MIX", &FastKey);
	if (NeutralMix == NULL) return false;
	DebugStringNoPrefix("LOADED NEUTRAL.MIX");
	return true;
}

extern MFCD * SideMix;
extern MFCD * SideCMDMix;
extern MFCD * SideCMix;
extern MFCD * SideNCMix;
extern CCINIClass UIMDINI;
void Set_EVA_Index(int index);
void Reload_Sidebar_Art(void);
void __fastcall Select_Tooltip_Color(int side);

#include "diskswap.h"

#include "cdfile.h"
#include "cpuclass.hh"

// FUNCTION: GAMEMD 0x00534FA0
bool __fastcall Prep_For_Side(int side)
{
	char name[64];

	Set_EVA_Index(side);
	if (side == SIDE_CIVILIAN) {
		side = SIDE_NOD;
	}
	int disk = side;
	if (side == SIDE_NONE) {
		int cd = DiskSwap::Get_Disk_ID(CDFileClass::Get_CD_Drive(), TIMER_SECOND);
		if (cd != DISK_GDI && cd != DISK_NOD) {
			DebugString("     FAILED!  This was not disk one or two!!!\n");
			return(false);
		}
		disk = cd;
	}
	DebugString("Preparing Mixfiles for Side %02d.\n", disk);

	if (SideMix != NULL) {
		DebugString("     Releasing %s\n", SideMix->Filename);
		delete SideMix;
		SideMix = NULL;
	}
	if (SideCMix != NULL) {
		DebugString("     Releasing %s\n", SideCMix->Filename);
		delete SideCMix;
		SideCMix = NULL;
	}
	if (SideCMDMix != NULL) {
		DebugString("     Releasing %s\n", SideCMDMix->Filename);
		delete SideCMDMix;
		SideCMDMix = NULL;
	}
	if (SideNCMix != NULL) {
		DebugString("     Releasing %s\n", SideNCMix->Filename);
		delete SideNCMix;
		SideNCMix = NULL;
	}

	sprintf(name, "SIDEC%02dMD.MIX", disk + 1);
	DebugString("     Initilizing %s\n", name);
	if (CCFileClass(name).Is_Available()) {
		SideCMDMix = new MFCD(name, &FastKey);
	}
	SideCMDMix->Cache();

	sprintf(name, "SIDEC%02d.MIX", disk + 1);
	DebugString("     Initilizing %s\n", name);
	if (CCFileClass(name).Is_Available()) {
		SideCMix = new MFCD(name, &FastKey);
		if (SideCMix == NULL) {
			DebugString("     FAILED!\n");
			return(false);
		}
	}
	if (SideCMix == NULL) {
		DebugString("     FAILED!\n");
		return(false);
	}
	SideCMix->Cache();

	sprintf(name, "SIDENC%02d.MIX", disk + 1);
	DebugString("     Initilizing %s\n", name);
	if (CCFileClass(name).Is_Available()) {
		SideNCMix = new MFCD(name, &FastKey);
	}

	Reload_Sidebar_Art();
	Select_Tooltip_Color(disk);

	CCFileClass uimd("UIMD.INI");
	if (UIMDINI.Load(uimd, false, false)) {
		Rule->Read_AdvancedCommandBar(UIMDINI, Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH);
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
	int best_distance = INT_MAX;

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
				int distance = INT_MAX;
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
extern int PerformanceProfile;
int Get_CPU_Class(void);
int Get_RDTSC_CPU_Speed(void);
char const * Get_CPU_Type_Name(void);

// FUNCTION: GAMEMD 0x005355D0
int Get_Performance_Profile(void)
{
	if (PerformanceProfile == -1) {
		ProfileInfo[0] = 0;
		CPUInfo[0] = 0;
		RAMInfo[0] = 0;
		VRAMInfo[0] = 0;
		BlitInfo[0] = 0;

		int cpu_type = Get_CPU_Class();
		int mhz = Get_RDTSC_CPU_Speed();
		int cpu_rating;
		int ram_rating;
		int vram_rating;
		cpu_rating = 5;
		switch (cpu_type) {
			case CPU_CLASS_UNKNOWN:
				break;
			case CPU_CLASS_PENTIUM_II:
			case CPU_CLASS_CELERON:
				cpu_rating = mhz / 100 + 1;
				break;
			case CPU_CLASS_PENTIUM_III:
			case CPU_CLASS_AMD:
				cpu_rating = mhz / 100 + 2;
				break;
			case CPU_CLASS_PENTIUM_4:
				cpu_rating = mhz / 100 + 3;
				break;
			default:
				cpu_rating = 1;
				break;
		}
		DebugString("Profile: CPU:%d (%dMhz %s)\n", cpu_rating, mhz, Get_CPU_Type_Name());
		sprintf(CPUInfo, "CPU: %d Mhz %s", mhz, Get_CPU_Type_Name());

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
		sprintf(RAMInfo, "RAM reported: %d Mb", ram);

		unsigned int vram = 4;
		vram_rating = 5;
		if (DirectDrawObject != NULL) {
			DDCAPS_DX3 caps;
			caps.dwSize = sizeof(caps);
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
		sprintf(VRAMInfo, "VRAM reported: %d Mb", vram);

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
		sprintf(BlitInfo, "%d blits per second\n", blits * 2);

		PerformanceProfile = cpu_rating;
		if (PerformanceProfile >= ram_rating) {
			PerformanceProfile = ram_rating;
		}
		if (PerformanceProfile >= vram_rating) {
			PerformanceProfile = vram_rating;
		}
		if (PerformanceProfile >= speed_rating) {
			PerformanceProfile = speed_rating;
		}
		DebugString("Overall performance profile = %d\n", PerformanceProfile);
		sprintf(ProfileInfo, "Profile: %d\n", PerformanceProfile);
	}
	return(PerformanceProfile);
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
// CommandClass::DiscardRepeats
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
// PlanningModeCommandClass::DiscardRepeats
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
// TypeSelectCommandClass::DiscardRepeats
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
#include "intensty.hh"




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
				Set_Palette(GamePalette, 0, NULL);
				if (WWMessageBox().Process(
					StringTable::LoadString("TXT_CD_DIALOG_1", NULL, "D:\\ra2mdpost\\Init.CPP", 0x10b4),
					StringTable::LoadString("TXT_OK", NULL, "D:\\ra2mdpost\\Init.CPP", 0x10b4),
					StringTable::LoadString("TXT_CANCEL", NULL, "D:\\ra2mdpost\\Init.CPP", 0x10b4), NULL, false) == 1) {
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
		Set_Palette(BlackPalette, 0, NULL);
	}

	if (CD::Is_Override_Swap() == true) {
		CD::Set_Required_Disk(DISK_LOCAL);
	}

	do {
		Keyboard->Check();
	} while (!GameInFocus);

	SurfacesRestored = false;
	Debug_Window_Get_Page(4)->Reset();

	if (!Init_Bootstrap_Mixfiles()) {
		DebugString("Failed to initialize bootstrap mixfiles!\n");
		return false;
	}

	BitText::Instance = new BitText;
	Init_Owner_Draw();
	Load_All_Art();
	Audio_Init(AudioAllowed);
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
	for (int i = 0; i < VOXEL_PALETTE_SIZE; i++) {
		VoxelPalette[i] = RGBClass(VoxelRGBColors[i].Red, VoxelRGBColors[i].Green,
			VoxelRGBColors[i].Blue);
	}
	UseVoxelCache = true;
	Set_Voxel_Camera_Angle(DefaultCameraAngle);
	Set_Voxel_Light_Angle(DefaultLightAngle);
	VoxelDrawSystem::EnableLighting = TRUE;
	VoxelDrawSystem::EnableZBuffer = FALSE;
	Init_Voxel_Matrices();

	TerrainDrawer = new ConvertClass(GamePalette, GamePalette, *VisibleSurface, DRAWER_INTENSITY_LEVELS, false);

	PaletteClass pal;
	memmove(&pal[0], FileSystem::LoadFile("ANIM.PAL", false), sizeof(pal));
	for (index = 0; index < 256; index++) {
		pal[index] = RGBClass((unsigned char)(pal[index].Get_Red() << 2), (unsigned char)(pal[index].Get_Green() << 2),
			(unsigned char)(pal[index].Get_Blue() << 2));
	}
	AnimDrawer = new ConvertClass(pal, GamePalette, *VisibleSurface, DRAWER_INTENSITY_LEVELS, false);

	memmove(&pal[0], FileSystem::LoadFile("PALETTE.PAL", false), sizeof(pal));
	for (index = 0; index < 256; index++) {
		pal[index] = RGBClass((unsigned char)(pal[index].Get_Red() << 2), (unsigned char)(pal[index].Get_Green() << 2),
			(unsigned char)(pal[index].Get_Blue() << 2));
	}
	NormalDrawer = new ConvertClass(pal, GamePalette, *VisibleSurface, DRAWER_INTENSITY_LEVELS, false);

	memmove(&pal[0], FileSystem::LoadFile("UNITSNO.PAL", false), sizeof(pal));
	for (index = 0; index < 256; index++) {
		pal[index] = RGBClass((unsigned char)(pal[index].Get_Red() << 2), (unsigned char)(pal[index].Get_Green() << 2),
			(unsigned char)(pal[index].Get_Blue() << 2));
	}
	VoxelDrawer = new ConvertClass(pal, GamePalette, *VisibleSurface, DRAWER_INTENSITY_LEVELS, false);

	memmove(&pal[0], FileSystem::LoadFile("CAMEO.PAL", false), sizeof(pal));
	for (index = 0; index < 256; index++) {
		pal[index] = RGBClass((unsigned char)(pal[index].Get_Red() << 2), (unsigned char)(pal[index].Get_Green() << 2),
			(unsigned char)(pal[index].Get_Blue() << 2));
	}
	CameoDrawer = new ConvertClass(pal, GamePalette, *VisibleSurface, DRAWER_INTENSITY_LEVELS, false);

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
	if (FileSystem::GRFXTXT_PAL != NULL) {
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

char _cmd_buffer[128];



int PendingSideVoc = VOC_NONE;
CheatEntryStruct CheatEntries[] = {
	{ &VisceroidsAsSnoBees, "PENGO", " PG", false },
	{ &Just4Fun, "THETEAM", NULL, false },
	{ &Options.AllowHiResModes, "HIRES", " RS", false },
	{ &Debug_IngameModeChange, "TOGGLE", NULL, true },
};
const char * CampaignAlliedStart = "all1";
const char * CampaignSovietStart = "sov1";
const char * CampaignBootCampStart = "tut1";
int SovietSelectVoc = VOC_NONE;
int AlliedSelectVoc = VOC_NONE;
int BootCampSelectVoc = VOC_NONE;
int LastMovieSelection = -1;
int SelectGameProtocol = -1;
int LastTauntTime = -1;
int PerformanceProfile = -1;
