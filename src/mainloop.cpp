// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "mainloop.h"
#include "_bench.h"
#include "_command.h"
#include "_logic.h"
#include "_map.h"
#include "_palette.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "_timer.h"
#include "_xmouse.h"
#include "bench.h"
#include "cctooltip.h"
#include "_tooltip.h"
#include "command.h"
#include "conquer.h"
#include "data.h"
#include "debug.h"
#include "dialog.h"
#include "dsaudio.h"
#include "dsurface.h"
#include "fog.h"
#include "globals.h"
#include "goptions.h"
#include "internet.h"
#include "ipxmgr.h"
#include "language\language.h"
#include "logic.h"
#include "misc.h"
#include "mpscore.h"
#include "msgbox.h"
#include "msgloop.h"
#include "mstimer.h"
#include "netdlg.h"
#include "nullmgr.h"
#include "pcx.h"
#include "queue.h"
#include "rules.h"
#include "scenario.h"
#include "scheme.h"
#include "stats.h"
#include "stimer.h"
#include "surface.h"
#include "tactical.h"
#include "theme.h"
#include "timer.h"
#include "tracker.h"
#include "wonline.h"
#include "multiplayer.h"
#include "wsproto.h"
#include "bench.hh"
#include "special.hh"
#include "pagecmd.hh"

#include <math.h>
#include "geometry.h"

// Bits of ScrollKeys: the arrow keys held down.
#define SCROLL_UP		0x0001
#define SCROLL_DOWN		0x0010
#define SCROLL_LEFT		0x0100
#define SCROLL_RIGHT	0x1000

enum ChatTargetType {
	CHAT_TO_NOBODY,
	CHAT_TO_ENABLED,
	CHAT_TO_ALLIES,
	CHAT_TO_ALL
};

void __fastcall WideToCharString(char * dest, wchar_t const * src, int count);

// SYNTHETIC: GAMEMD 0x0055C9E0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x0055CA00 SYMBOL
// _$E9
// SYNTHETIC: GAMEMD 0x0055CA30 SYMBOL
// _$E12
// SYNTHETIC: GAMEMD 0x0055CA50 SYMBOL
// _$E15
// SYNTHETIC: GAMEMD 0x0055CA70 SYMBOL
// _$E18
// SYNTHETIC: GAMEMD 0x0055CA90 SYMBOL
// _$E21
// SYNTHETIC: GAMEMD 0x0055CAB0 SYMBOL
// _$E24
// SYNTHETIC: GAMEMD 0x0055CAD0 SYMBOL
// _$E27
// SYNTHETIC: GAMEMD 0x0055CB10 SYMBOL
// _$E30
// SYNTHETIC: GAMEMD 0x0055CB40 SYMBOL
// _$E33
// SYNTHETIC: GAMEMD 0x0055CB70 SYMBOL
// _$E36
// SYNTHETIC: GAMEMD 0x0055CBA0 SYMBOL
// _$E39
// SYNTHETIC: GAMEMD 0x0055CBB0 SYMBOL
// _$E42

int TeamEvent = 0;
int TeamNumber = 0;
int LastNetFrameTimer = 0;
bool ScenarioClass::WasGameSaved = false;
bool InMainLoop = false;

// SYNTHETIC: GAMEMD 0x0055CBD0 SYMBOL
// _$E45

// FUNCTION: GAMEMD 0x0055CBF0
bool Main_Loop_Flag(void)
{
	return InMainLoop;
}

// FUNCTION: GAMEMD 0x0055CC00
void Enter_Main_Loop(void)
{
	InMainLoop = true;
}

// FUNCTION: GAMEMD 0x0055CC10
void Leave_Main_Loop(void)
{
	InMainLoop = false;
}

// FUNCTION: GAMEMD 0x0055CC20
void Motion_Capture(void)
{
	if (Debug_MotionCapture) {
		static Surface ** _array = NULL;
		static int _sequence = 0;
		static int _seqsize = Rule->MovieTime * TICKS_PER_MINUTE;

		if (_array == NULL) {
			_array = new Surface * [_seqsize];
			memset(_array, '\0', _seqsize * sizeof(Surface*));
		}

		if (_array == NULL) {
			Debug_MotionCapture = false;
		}

		RECT client_rect;

		GetClientRect(MainWindow, &client_rect);

		POINT screen_pt;

		screen_pt.x = client_rect.left;
		screen_pt.y = client_rect.top;
		if (!ClientToScreen(MainWindow, &screen_pt)) {
			return;
		}

		POINT screen_pt2;
		screen_pt2.x = client_rect.right;
		screen_pt2.y = client_rect.bottom;
		if (!ClientToScreen(MainWindow, &screen_pt2)) {
			return;
		}

		Rect rect(screen_pt.x, screen_pt.y, client_rect.right, client_rect.bottom);

		if (Map.ScreenX != 0 || Map.ScreenY != 0) {
			if (Map.ScreenX > 0) {
				rect.X += Map.ScreenX;
				rect.Width -= Map.ScreenX;
			} else if (Map.ScreenX < 0) {
				rect.Width += Map.ScreenX;
			}
			if (Map.ScreenY > 0) {
				rect.Y += Map.ScreenY;
				rect.Height -= Map.ScreenY;
			} else if (Map.ScreenY < 0) {
				rect.Height += Map.ScreenY;
			}
		}

		if (_sequence < _seqsize) {
			if (_array[_sequence] == NULL) {
				_array[_sequence] = new BSurface(rect.Width, rect.Height, 2);
			}

			if (_array[_sequence] != NULL) {
				_array[_sequence]->Blit_From(Rect(0, 0, rect.Width, rect.Height), *VisibleSurface, rect);
			}
			_sequence++;

		} else {
			Debug_MotionCapture = false;

			DSurface temp_page(rect.Width, rect.Height);

			for (int index = 0; index < _sequence; index++) {
				char filename[30];
				sprintf(filename, "cap%04d.pcx", index);
				CCFileClass file(filename);
				temp_page.Blit_From(*_array[index], false, true);
				Write_PCX_File(file, temp_page, & GamePalette);
			}

			_sequence = 0;
		}
	}
}

#include "ownertalk.h"
extern void __cdecl DebugString(char const * format, ...);
void Send_Port_Unreachable(void);

// FUNCTION: GAMEMD 0x0055CF10
void Disconnect_Gracefully(void)
{
	DebugString("Disconnect_Gracefully\n");
	if (Session.Type == GAME_INTERNET && PacketTransport && Session.ViaPacketRouter) {
		if (Ipx.LobbyChannel) {
			OwnerTalk.Send_Shutdown();
			CDTimerClass<SystemTimerClass> timer(8 * TIMER_SECOND);
			while (timer()) {
				Call_Back();
				if (OwnerTalk.Wait_For_Router_Shutdown(10, false)) {
					break;
				}
			}
		}
		if (Session.MPGameMode == NULL || !Session.MPGameMode->IsCampaignMode()) {
			Send_Port_Unreachable();
		}
	}
}

void __fastcall Reload_Art_Set(void);
void __fastcall Send_Statistics_Packet(bool);
namespace CopyProtection { bool CheckProtectedData(void); }

static inline void Report_End_Game_Statistics(void)
{
	if (Session.Type == GAME_INTERNET && !GameStatisticsPacketSent) {
		if (WestwoodOnline_Tournament) {
			Session.SawGameCompletion = true;
		}
		Register_Game_End_Time();
		Send_Statistics_Packet(false);
	}
}

// FUNCTION: GAMEMD 0x0055CFD0
bool __fastcall Main_Loop_End(void)
{
	if ((Frame & 1023) == 0 && !CopyProtection::CheckProtectedData()) {
		OutList.Add(EventClass(PlayerPtr->HeapID, EventClass::DESTRUCT));
	}

	if (PlayerWins || PlayerLoses || PlayerRestarts || PlayerAborts) {
		++Session.Suspended;
		Lock_Scenario_Input();
		bool done = false;
		if (PlayerWins || PlayerLoses) {
			if (ToolTips != NULL) {
				ToolTips->Activate(false);
			}

			if (PlayerWins || PlayerLoses) {
				if (Session.MPGameMode != NULL && (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET)) {
					Session.MPGameMode->OnGameEnd(PlayerWins);
				}

				if (PlayerWins) {
					Report_End_Game_Statistics();
					PlayerLoses = false;
					PlayerWins = false;
					PlayerRestarts = false;
					PlayerAborts = false;
					Reload_Art_Set();
					Session.Pause();
					Do_Win();
					Session.Resume();
					InMainLoop = false;
					if (ToolTips != NULL) {
						ToolTips->Activate(Options.ToolTips);
					}
					done = true;
				} else if (PlayerLoses) {
					Report_End_Game_Statistics();
					PlayerWins = false;
					PlayerLoses = false;
					PlayerRestarts = false;
					PlayerAborts = false;
					Reload_Art_Set();
					Session.Pause();
					Do_Lose();
					Session.Resume();
					InMainLoop = false;
					if (ToolTips != NULL) {
						ToolTips->Activate(Options.ToolTips);
					}
					done = true;
				}
			}
		}

		if (!done) {
			if (PlayerRestarts) {
				PlayerWins = false;
				PlayerLoses = false;
				PlayerRestarts = false;
				PlayerAborts = false;
				Session.Pause();
				Do_Restart();
				Session.Resume();
				InMainLoop = false;
			} else if (PlayerAborts) {
				PlayerWins = false;
				PlayerLoses = false;
				PlayerRestarts = false;
				PlayerAborts = false;
				Reload_Art_Set();
				Session.Pause();
				Do_Abort();
				Session.Resume();
				InMainLoop = false;
				Disconnect_Gracefully();
			}
		}
		--Session.Suspended;
	}
	return(!GameActive);
}

extern bool IgnoreInput;
extern bool GameInFocus;
unsigned ScrollKeys = 0;
extern unsigned FramesThisSecond;
namespace FPSCounter {
extern unsigned CurrentFrameRate;
extern unsigned TotalFramesElapsed;
extern unsigned TotalTimeElapsed;
}

#include "saveload.h"
#include "cell.h"
#include "object.h"
#include "target.h"
#include "_keyboar.h"
extern bool SpeedControlEnabled;
int ScrollSpeed = 21;
float ScrollBoost = 2.5f;
extern int ScenarioInputUnlockFrame;
extern bool Debug_Trap_Check_Heap;
void Release_Scenario(void);
int AudioDeviceAvailable(void);
#include "chronoscreen.h"
void Planning_Free_Nodes(void);
void Planning_Update(void);

static inline void Do_Record_Playback()
{
	int count;
	int tgt;
	int i;
	Point2D coord;
	ObjectClass *obj;
	unsigned int sum;
	unsigned int sum2;
	unsigned int ltgt;

	if (Session.Record) {
		coord = TacticalMap->Get_Tactical_Position();
		Session.RecordFile.Write(&coord, sizeof(coord));

		count = CurrentObject.Count();
		Session.RecordFile.Write(&count, sizeof(count));

		sum = 0;
		for (i = 0; i < count; i++) {
			ltgt = TargetClass(CurrentObject[i]).Encode();
			sum += ltgt;
		}
		Session.RecordFile.Write(&sum, sizeof(sum));

		for (i = 0; i < count; i++) {
			tgt = TargetClass(CurrentObject[i]).Encode();
			Session.RecordFile.Write(&tgt, sizeof(tgt));
		}

		Session.RecordFile.Write(&TeamEvent, sizeof(TeamEvent));
		Session.RecordFile.Write(&TeamNumber, sizeof(TeamNumber));
		TeamEvent = 0;
		TeamNumber = 0;
	}

	if (Session.Play) {
		if (Session.RecordFile.Read(&coord, sizeof(coord)) == sizeof(coord)) {
			TacticalMap->Set_Tactical_Position(coord);
		}

		if (Session.RecordFile.Read(&count, sizeof(count)) == sizeof(count)) {
			sum = 0;
			for (i = 0; i < CurrentObject.Count(); i++) {
				ltgt = TargetClass(CurrentObject[i]).Encode();
				sum += ltgt;
			}

			Session.RecordFile.Read(&sum2, sizeof(sum2));
			if (sum2 != sum) {
				Unselect_All();
			}

			AllowVoice = true;

			for (i = 0; i < count; i++) {
				if (Session.RecordFile.Read(&tgt, sizeof(tgt)) == sizeof(tgt)) {
					TargetClass tmp;
					tmp.Decode(tgt);
					obj = tmp.As_Object();
					if (obj && (sum2 != sum)) {
						obj->Select();
						AllowVoice = false;
					}
				}
			}

			AllowVoice = true;
		}

		Session.RecordFile.Read(&TeamEvent, sizeof(TeamEvent));
		Session.RecordFile.Read(&TeamNumber, sizeof(TeamNumber));

		Map.Flag_To_Redraw();
		Map.Render();
	}
}

// FUNCTION: GAMEMD 0x0055D360
bool Main_Loop(void)
{
	KeyNumType input;
	int y;
	int x;

	if (!GameActive) {
		return !GameActive;
	}

	InMainLoop = true;

	while (!GameInFocus) {
		if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
			Sleep(500);
			Windows_Message_Handler();
		} else {
			Sleep(10);
			Windows_Message_Handler();
			break;
		}
	}

	if (Frame >= Session.TrapFrame) {
		Session.Trap_Object();
	}

	Session.ProcessTimer = timeGetTime();

	if (Session.TrapCheckHeap) {
		Debug_Trap_Check_Heap = true;
	}

	if (TacticalActive == true && AudioDeviceAvailable()) {
		ThemeType theme = Theme.What_Is_Playing();
		if (Options.InGameMusic) {
			if (theme == THEME_NONE) {
				Theme.Queue_Song(THEME_PICK_ANOTHER);
			}
		} else if (theme != THEME_QUIET) {
			Theme.Stop(true);
			Theme.Queue_Song(THEME_QUIET);
		}
	}

	if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH && Session.CommProtocol == COMM_PROTOCOL_MULTI_E_COMP) {
		if (Session.Play) {
			FrameTimer = 0;
		} else {
			if (Session.DesiredFrameRate == 0) {
				FrameTimer = 2;
				NetFrameTimer = 33;
			} else {
				FrameTimer = TIMER_SECOND / Session.DesiredFrameRate;
				NetFrameTimer = 1000 / Session.DesiredFrameRate;
			}
			LastNetFrameTimer = NetFrameTimer;

			int maxahead = Session.MaxAhead;
			int worst_latency = 0;
			if (Session.Type == GAME_INTERNET) {
				if (maxahead > 30) {
					for (int i = 0; i < Ipx.Num_Connections(); i++) {
						if (worst_latency <= Session.PlayerLatency[i]) {
							worst_latency = Session.PlayerLatency[i];
						}
					}
					if (worst_latency) {
						if (worst_latency >= maxahead / 4) {
							NetFrameTimer = NetFrameTimer + 10;
						}
						if (worst_latency >= maxahead / 2) {
							NetFrameTimer = NetFrameTimer + 10;
						}
						if (worst_latency >= (3 * maxahead) / 4) {
							NetFrameTimer = NetFrameTimer + 10;
						}
					}
				}
			}
		}
	} else if (Session.Type == GAME_NORMAL && !SpeedControlEnabled) {
		Options.GameSpeed = 2;
		FrameTimer = 2;
	} else {
		FrameTimer = Options.GameSpeed;
	}

	if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
		if (Scen->IsGamePaused && Scen->PauseTimer.Value() <= 0) {
			Scen->IsGamePaused = false;
			Release_Scenario();
		}
		if (Scen->HoldCount) {
			Windows_Message_Handler();
			Call_Back();
			ChronoScreenEffect::Update();
			TacticalMap->AI();
			Map.Render();
			Sync_Delay();
			InMainLoop = false;
			return !GameActive;
		}
	}

	if (!Session.Play) {
		if (SpecialDialog == SDLG_NONE && GameInFocus) {
			Map.Input(input, x, y);
			Keyboard_Process(input);
			if (Session.EnableMultiplayerDebug) {
				Multiplayer_Debug_Print(false);
			}
			if ((Frame & 7) == 7 && Session.Type == GAME_INTERNET) {
				Ipx.Store_Stats();
			}
			Update_Fogged_Objects();
			Map.Render();
		}
	}

	drag_select_aborted = false;

	if (Session.Record || Session.Play) {
		Do_Record_Playback();
	}

	DisplayClass::Layer[LAYER_GROUND].Sort();

	if (Session.Type == GAME_NORMAL && !ScenarioClass::WasGameSaved) {
		wchar_t description[56];
		char name[_MAX_PATH + 1];
		ScenarioClass::WasGameSaved = true;
		strcpy(name, Scen->ScenarioName);
		name[sizeof(name) - 1] = '\0';
		char *dot = strrchr(name, '.');
		if (dot != NULL) {
			*dot = '\0';
		}
		strcat(name, ".sav");
		swprintf(description, L"[%s]", Scen->UINameLoaded);
		Save_Game(name, description, false);
	}

	Logic.AI();

	int scroll = ScrollSpeed;
	if (Keyboard->Down(Options.KeySelect1) || Keyboard->Down(Options.KeySelect2)) {
		scroll = scroll * ScrollBoost;
	} else if (Keyboard->Down(Options.KeyForceAttack1) || Keyboard->Down(Options.KeyForceAttack2)) {
		scroll = Map.PlayRect.Width > Map.PlayRect.Height ? Map.PlayRect.Width : Map.PlayRect.Height;
		scroll <<= 8;
	}
	if (ScrollKeys & SCROLL_LEFT) {
		Map.Scroll_Map(FACING_W, scroll, true);
	}
	if (ScrollKeys & SCROLL_RIGHT) {
		Map.Scroll_Map(FACING_E, scroll, true);
	}
	if (ScrollKeys & SCROLL_UP) {
		Map.Scroll_Map(FACING_N, scroll, true);
	}
	if (ScrollKeys & SCROLL_DOWN) {
		Map.Scroll_Map(FACING_S, scroll, true);
	}

	Planning_Free_Nodes();
	Session.Messages.Manage();

	if ((Session.Type == GAME_IPX || Session.Type == GAME_INTERNET)
		&& Session.MPGameMode != NULL && !Session.MPGameMode->IsCooperative()) {
		CellClass *const &cell = Map.Array[(Map.PlayRect.Width + 5) * MAP_CELL_W + 7];
		if (cell && (cell->ShroudCounter != 1 || cell->IsMapped || cell->IsVisible)) {
			Scen->RandomNumber(0, 2);
		}
	}

	Session.ProcessTicks += min<int>(1000, timeGetTime() - Session.ProcessTimer);
	Session.ProcessFrames++;

	Queue_AI();
	Planning_Free_Nodes();
	Call_Back();

	if (!PlayerWins && !PlayerLoses && !PlayerRestarts && !PlayerAborts) {
		Frame++;
		if (ScenarioInputUnlockFrame != 0 && ScenarioInputUnlockFrame < Frame) {
			Unlock_Scenario_Input();
			ScenarioInputUnlockFrame = 0;
		}
		Sync_Delay();
		Process_Deferred_Deletion();
		Planning_Update();
		InMainLoop = false;
		return !GameActive;
	}

	InMainLoop = false;
	return true;
}

// FUNCTION: GAMEMD 0x0055DEE0
void Keyboard_Process(KeyNumType & input)
{
	Message_Input(input);
	if (input == KN_NONE) {
		return;
	}

	KeyNumType key = KeyNumType(input & ~KN_RLSE_BIT);
	KeyNumType plain = KeyNumType(key & ~(WWKEY_SHIFT_BIT|WWKEY_ALT_BIT|WWKEY_CTRL_BIT|WWKEY_VK_BIT));

	const CommandClass * cmd = HotkeyCommands[plain];
	if (cmd == NULL) {
		cmd = HotkeyCommands[key];
	} else if (!cmd->PreventCombinationOverride(key)) {
		cmd = HotkeyCommands[key];
	}

	if (cmd != NULL && (!IgnoreInput || wcsicmp(cmd->Get_Category(), L"Debug") == 0)) {
		if (cmd->ExtraTriggerCondition(input)) {
			cmd->Execute(input);
		}
		if (cmd->DiscardRepeats(input)) {
			int count = 0;
			int next = Keyboard->Check() & 0xFFFF;
			if (next == input) {
				do {
					Keyboard->Get();
					next = Keyboard->Check() & 0xFFFF;
					count++;
				} while (count < 10 && next == input);
			}
		}
		return;
	}

	if (plain == KN_ESC) {
		Queue_Options();
	} else if (plain == KN_TAB) {
		Map.Zoom_Mode_Control();
	} else if (plain == KN_LEFT) {
		ScrollKeys = (input & KN_RLSE_BIT) ? (ScrollKeys & ~SCROLL_LEFT) : (ScrollKeys | SCROLL_LEFT);
	} else if (plain == KN_RIGHT) {
		ScrollKeys = (input & KN_RLSE_BIT) ? (ScrollKeys & ~SCROLL_RIGHT) : (ScrollKeys | SCROLL_RIGHT);
	} else if (plain == KN_UP) {
		ScrollKeys = (input & KN_RLSE_BIT) ? (ScrollKeys & ~SCROLL_UP) : (ScrollKeys | SCROLL_UP);
	} else if (plain == KN_DOWN) {
		ScrollKeys = (input & KN_RLSE_BIT) ? (ScrollKeys & ~SCROLL_DOWN) : (ScrollKeys | SCROLL_DOWN);
	}
}

// FUNCTION: GAMEMD 0x0055E160
void Sync_Delay(void)
{
	SpareTicks += FrameTimer;

	if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH) {
		while (NetFrameTimer) {
			Call_Back();
			if (SpecialDialog == SDLG_NONE && GameInFocus == true) {
				KeyNumType input = KN_NONE;
				int x, y;
				if (NetFrameTimer > 10) {
					Map.Input(input, x, y);
					Keyboard_Process(input);
					TacticalMap->AI();
					Map.Render();
				} else {
					Sleep(0);
				}
				if (!NetFrameTimer()) {
					break;
				}
			}
			Sleep(0);
		}
	} else {
		if (FrameTimer) {
			Wait_Blit();
			while (FrameTimer) {
				Sleep(FrameTimer);
			}
		}
	}

	static CDTimerClass<SystemTimerClass> fps_timer;
	if (!fps_timer) {
		FPSCounter::CurrentFrameRate = FramesThisSecond;
		FramesThisSecond = 0;
		FPSCounter::TotalFramesElapsed += FPSCounter::CurrentFrameRate;
		FPSCounter::TotalTimeElapsed++;
		if (FPSCounter::TotalFramesElapsed > 0x7FFFFFFF) {
			FPSCounter::TotalFramesElapsed = 0;
			FPSCounter::TotalTimeElapsed = 0;
		}
		fps_timer = TIMER_SECOND;
	}
}

// SYNTHETIC: GAMEMD 0x0055E410 SYMBOL
// _$E146
extern unsigned LastEventDelay;

#include "_keyboar.h"
#include "houstype.h"
#include "dbgprint.h"
#include "beacon.h"
#include "txtlabel.h"
#include "ownertalk.h"
#include "stringtable.h"
extern BeaconManagerClass BeaconManager;
extern wchar_t IMEResultString[];
int ChatTarget = CHAT_TO_NOBODY;
extern char g_LastPagerName[];
char * __fastcall Wide_To_Narrow(wchar_t const * text);
wchar_t * __fastcall Narrow_To_Wide(char const * text);
int __fastcall Parse_Page_Command(wchar_t * text);
int __fastcall Parse_Online_Command(wchar_t * text);
int __fastcall Reply_To_Last_Pager(wchar_t * text);
unsigned int Compute_Name_CRC_W(wchar_t * name);

namespace OwnerDraw {
extern wchar_t IMECompositionString[];
extern int IMEComposing;
}

// FUNCTION: GAMEMD 0x0055E420
void Message_Input(KeyNumType &input)
{
	int rc;
	int i;
	int count;
	wchar_t name[16];
	wchar_t command[64];
	wchar_t command2[64];
	wchar_t edit[162];
	wchar_t message[224];
	wchar_t prefix[112];
	wchar_t rest[224];
	wchar_t txt[224];

	int len = wcslen(IMEResultString);
	if (len) {
		KeyNumType key = KN_NONE;
		for (int k = 0; k < len; k++) {
			Session.Messages.Input(key, IMEResultString[k]);
		}
		IMEResultString[0] = 0;
	}

	if (input == KN_NONE) {
		return;
	}

	if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH && !Session.Messages.Is_Edit()) {
		if (input & KN_BUTTON) {
			return;
		}
		int ascii = (unsigned char)Keyboard->To_ASCII(input);
		if (ascii == '\r' || ascii == '\\' || ascii == '\b') {
			txt[0] = 0;
			bool beacon = BeaconManager.FindSelected(PlayerPtr->HeapID) != NULL;
			if (beacon) {
				swprintf(txt, StringTable::LoadString("TXT_BEACON_MESSAGE", NULL, "D:\\ra2mdpost\\MainLoop.CPP", 1863));
			} else {
				swprintf(txt, StringTable::LoadString("TXT_FROM", NULL, "D:\\ra2mdpost\\MainLoop.CPP", 1865), PlayerPtr->UIName);
				if (ascii == '\r') {
					ChatTarget = CHAT_TO_ENABLED;
				} else if (ascii == '\\') {
					ChatTarget = CHAT_TO_ALL;
				} else if (ascii == '\b') {
					ChatTarget = CHAT_TO_ALLIES;
				}
			}
			input = KN_NONE;
			int color = Session.Color_Index_To_Scheme(Session.PrefColor);
			TextLabelClass *label = Session.Messages.Add_Edit(color, TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), txt, 0, beacon ? 10000 : -1);
			if (beacon) {
				if (label) {
					label->SkipDraw = true;
				}
				Session.Messages.EnableOverflow = false;
				wcscpy(name, Narrow_To_Wide("_"));
				BeaconManager.EditBeaconMessage(name, HOUSE_NONE, -1, false);
			} else {
				Session.Messages.EnableOverflow = true;
			}
			Map.Flag_To_Redraw();
			IMEResultString[0] = 0;
		}
	}

	KeyNumType copy_input = input;
	rc = Session.Messages.Input(input, 0);

	if (rc == 1 && Session.Type != GAME_NORMAL) {
		Map.Flag_To_Redraw();
	} else if (rc == 2 && Session.Type != GAME_NORMAL) {
		if (copy_input == KN_ESC) {
			Map.Flag_To_Redraw(GS_REDRAW_ALL);
			ChatTarget = CHAT_TO_NOBODY;
		} else {
			Map.Flag_To_Redraw();
		}
	}

	if ((BeaconManager.FindSelected(PlayerPtr->HeapID) && copy_input && rc == 1) || rc == 2 || rc == 4 || OwnerDraw::IMEComposing) {
		if (copy_input == KN_ESC) {
			BeaconManager.EditBeaconMessage(NULL, HOUSE_NONE, -1, true);
		} else {
			wcsncpy(edit, Session.Messages.Get_Edit_Buf(), ARRAY_SIZE(edit));
			edit[ARRAY_SIZE(edit) - 1] = 0;
			wcsncat(edit, OwnerDraw::IMECompositionString, ARRAY_SIZE(edit));
			edit[ARRAY_SIZE(edit) - 1] = 0;
			wcsncat(edit, Narrow_To_Wide("_"), ARRAY_SIZE(edit));
			edit[ARRAY_SIZE(edit) - 1] = 0;
			BeaconManager.EditBeaconMessage(edit, HOUSE_NONE, -1, false);
		}
	}

	if ((rc == 3 || rc == 4) && Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH) {
		if (Session.Type == GAME_NULL_MODEM || Session.Type == GAME_MODEM) {
			SerialPacketType *packet = (SerialPacketType *)NullModem.BuildBuf;
			if (rc == 3 || rc == 4) {
				packet->Command = SERIAL_MESSAGE;
			}
			::WideToCharString(packet->Name, Session.Players[0]->Name, -1);
			packet->ID = (char)Session.PrefColor;
			if (rc == 3) {
				wcscpy(packet->Message.Message, Session.Messages.Get_Edit_Buf());
			} else if (rc == 4) {
				wcscpy(packet->Message.Message, Session.Messages.Get_Overflow_Buf());
				Session.Messages.Clear_Overflow_Buf();
			}
			NullModem.Send_Message(NullModem.BuildBuf, sizeof(SerialPacketType), 1);
			if (rc == 3 || rc == 4) {
				wcscpy(Session.LastMessage, packet->Message.Message);
			}
		} else if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
			if (BeaconManager.FindSelected(PlayerPtr->HeapID)) {
				BeaconManager.EditBeaconMessage(Session.Messages.Get_Edit_Buf(), HOUSE_NONE, -1, true);
			} else {
				if (Session.Type == GAME_INTERNET) {
					if (rc == 3) {
						wcscpy(message, Session.Messages.Get_Edit_Buf());
					} else if (rc == 4) {
						wcscpy(message, Session.Messages.Get_Overflow_Buf());
					}
					int page = Parse_Page_Command(message);
					if (page) {
						if (page == PAGE_COMMAND_DONE) {
							int n = 0;
							wcscpy(command, StringTable::LoadString("TXT_PAGE_COMMAND", NULL, "D:\\ra2mdpost\\MainLoop.CPP", 2051));
							wchar_t *p = &message[wcslen(command)];
							while (*p != 0 && wcsncmp(p, L" ", 1) == 0) {
								p++;
							}
							while (*p != 0 && wcsncmp(p, L" ", 1) != 0 && n <= 10) {
								name[n++] = *p++;
							}
							name[n] = 0;
							while (*p != 0 && wcsncmp(p, L" ", 1) == 0) {
								p++;
							}
							if (wcslen(name) == 0) {
								Session.Messages.Add_Message(NULL, -1,
									StringTable::LoadString("TXT_NO_NAME_SPECIFIED", NULL, "D:\\ra2mdpost\\MainLoop.CPP", 2067),
									Session.Color_Index_To_Scheme(Session.PrefColor), TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), (int)(Rule->MessageDelay * TICKS_PER_MINUTE), false);
							} else if (wcslen(p) == 0) {
								Session.Messages.Add_Message(NULL, -1,
									StringTable::LoadString("TXT_CANT_SEND_BLANK_PAGE", NULL, "D:\\ra2mdpost\\MainLoop.CPP", 2072),
									Session.Color_Index_To_Scheme(Session.PrefColor), TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), (int)(Rule->MessageDelay * TICKS_PER_MINUTE), false);
							} else {
								swprintf(command2, L"%s > %s", Session.Players[0]->Name, name);
								Session.Messages.Add_Message(command2, Session.PrefColor, p,
									Session.Color_Index_To_Scheme(Session.PrefColor), TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), (int)(Rule->MessageDelay * TICKS_PER_MINUTE), false);
							}
							if (rc == 4) {
								wchar_t *buf = Session.Messages.Get_Edit_Buf();
								if (buf) {
									swprintf(prefix, StringTable::LoadString("TXT_FROM", NULL, "D:\\ra2mdpost\\MainLoop.CPP", 2091), PlayerPtr->UIName);
									swprintf(rest, L"%s%s %s", command, name, buf);
									Session.Messages.Remove_Edit();
									Session.Messages.Add_Edit(Session.PrefColor, TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), prefix, 0, -1);
									buf = Session.Messages.Get_Edit_Buf();
									if (buf) {
										wcscat(buf, rest);
									}
								}
							}
						}
						Session.Messages.Clear_Overflow_Buf();
						return;
					}
					if (Parse_Online_Command(message)) {
						Session.Messages.Clear_Overflow_Buf();
						return;
					}
					int reply = Reply_To_Last_Pager(message);
					if (reply) {
						if (reply == PAGE_COMMAND_DONE) {
							bool shortform = false;
							wcscpy(command, StringTable::LoadString("TXT_REPLY_COMMAND", NULL, "D:\\ra2mdpost\\MainLoop.CPP", 2121));
							wcscpy(command2, StringTable::LoadString("TXT_REPLY_COMMAND_SHORT", NULL, "D:\\ra2mdpost\\MainLoop.CPP", 2122));
							wchar_t *p;
							if (wcsncmp(message, command, wcslen(command)) == 0) {
								p = &message[wcslen(command)];
							} else {
								p = &message[wcslen(command2)];
								shortform = true;
							}
							while (*p != 0 && wcsncmp(p, L" ", 1) == 0) {
								p++;
							}
							swprintf(prefix, L"%s > %s", Session.Players[0]->Name, Narrow_To_Wide(g_LastPagerName));
							if (wcslen(Narrow_To_Wide(g_LastPagerName)) == 0) {
								Session.Messages.Add_Message(NULL, Session.PrefColor,
									StringTable::LoadString("TXT_NAME_NOT_SPECIFIED", NULL, "D:\\ra2mdpost\\MainLoop.CPP", 2136),
									Session.Color_Index_To_Scheme(Session.PrefColor), TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), (int)(Rule->MessageDelay * TICKS_PER_MINUTE), false);
							} else if (wcslen(p) > 0) {
								Session.Messages.Add_Message(prefix, Session.PrefColor, p,
									Session.Color_Index_To_Scheme(Session.PrefColor), TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), (int)(Rule->MessageDelay * TICKS_PER_MINUTE), false);
							} else {
								Session.Messages.Add_Message(NULL, Session.PrefColor,
									StringTable::LoadString("TXT_CANT_SEND_BLANK_PAGE", NULL, "D:\\ra2mdpost\\MainLoop.CPP", 2149),
									Session.Color_Index_To_Scheme(Session.PrefColor), TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), (int)(Rule->MessageDelay * TICKS_PER_MINUTE), false);
							}
							if (rc == 4) {
								wchar_t *buf = Session.Messages.Get_Edit_Buf();
								if (buf) {
									swprintf(edit, StringTable::LoadString("TXT_FROM", NULL, "D:\\ra2mdpost\\MainLoop.CPP", 2161), PlayerPtr->UIName);
									if (shortform) {
										swprintf(rest, L"%s %s", command2, buf);
									} else {
										swprintf(rest, L"%s %s", command, buf);
									}
									Session.Messages.Remove_Edit();
									Session.Messages.Add_Edit(Session.PrefColor, TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), edit, 0, -1);
									buf = Session.Messages.Get_Edit_Buf();
									if (buf) {
										wcscat(buf, rest);
									}
								}
							}
						}
						Session.Messages.Clear_Overflow_Buf();
						return;
					}
				}

				if (rc == 3 || rc == 4) {
					Session.GPacket.Command = NET_MESSAGE;
				}
				strcpy(Session.GPacket.Name, Wide_To_Narrow(Session.Players[0]->Name));
				Session.GPacket.Message.Color = Session.PrefColor;
				Session.GPacket.Message.NameCRC = Compute_Name_CRC_W(Session.GameName);
				Session.GPacket.Message.Recipients = 0;
				if (rc == 3) {
					wcscpy((wchar_t *)Session.GPacket.Message.Buf, Session.Messages.Get_Edit_Buf());
				} else if (rc == 4) {
					wcscpy((wchar_t *)Session.GPacket.Message.Buf, Session.Messages.Get_Overflow_Buf());
					Session.Messages.Clear_Overflow_Buf();
				}

				count = Houses.Count();
				if (Session.MultiplayerObserver && (ChatTarget == CHAT_TO_ENABLED || ChatTarget == CHAT_TO_ALLIES)) {
					for (i = 0; i < count; i++) {
						HouseClass *house = Houses[i];
						if (house && house->Class->IsMultiplay
							&& ((!Session.PlayerChatEnabled[i] && ChatTarget == CHAT_TO_ENABLED)
								|| (!Houses[Session.Players[0]->Player.ID]->Is_Ally(house) && ChatTarget == CHAT_TO_ALLIES))) {
							int scheme = GadgetClass::Get_Color_Scheme();
							Session.Messages.Add_Message(NULL, 0,
								StringTable::LoadString("TXT_OBSERVER_CANT_SEND", NULL, "D:\\ra2mdpost\\MainLoop.CPP", 2234),
								scheme, TPF_TEXT, (int)(Rule->MessageDelay * TICKS_PER_MINUTE), true);
							ChatTarget = CHAT_TO_NOBODY;
							break;
						}
					}
				}

				for (i = 0; i < count; i++) {
					HouseClass *house = Houses[i];
					if (house && house->Class->IsMultiplay
						&& ((Session.PlayerChatEnabled[i] && ChatTarget == CHAT_TO_ENABLED)
							|| (Houses[Session.Players[0]->Player.ID]->Is_Ally(house) && ChatTarget == CHAT_TO_ALLIES)
							|| ChatTarget == CHAT_TO_ALL)) {
						int connections = Ipx.Num_Connections();
						for (int j = 0; j < connections; j++) {
							int id = Ipx.Connection_ID(j);
							if (wcscmp(house->UIName, Ipx.Connection_Name(id)) == 0) {
								IPXAddressClass *address = Ipx.Connection_Address(id);
								if (Session.ViaPacketRouter) {
									Session.GPacket.Message.Recipients |= OwnerTalk.Mask_From_ID(id);
								} else {
									Ipx.Send_Global_Message(&Session.GPacket, sizeof(GlobalPacketType), 1, address, 0, 0);
									Ipx.Service();
								}
							}
						}
					}
				}

				if (Session.ViaPacketRouter && Session.GPacket.Message.Recipients) {
					DebugString("Sending chat, mask = %d\n", (unsigned char)Session.GPacket.Message.Recipients);
					Ipx.Send_Global_Message(&Session.GPacket, sizeof(GlobalPacketType), 1, &Session.Players[0]->Address, 0, 0);
					Ipx.Service();
				}

				wchar_t *from = Narrow_To_Wide(Session.GPacket.Name);
				Session.Messages.Add_Message(from, Session.GPacket.Message.Color,
					(wchar_t *)Session.GPacket.Message.Buf, Session.Color_Index_To_Scheme(Session.GPacket.Message.Color),
					TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), (int)(Rule->MessageDelay * TICKS_PER_MINUTE), false);
				wcscpy(Session.LastMessage, (wchar_t *)Session.GPacket.Message.Buf);
			}
		}
		Map.Flag_To_Redraw(GS_REDRAW_ALL);
	}

	if (rc == 3) {
		ChatTarget = CHAT_TO_NOBODY;
	}
}

// FUNCTION: GAMEMD 0x0055F1E0
void Multiplayer_Debug_Print(bool)
{
	wchar_t buffer[256];

	if (LastEventDelay != -1) {
		double seconds = (double)LastEventDelay * 0.001;
		Fancy_Text_Print_Wide(L"%.2f", CompositeSurface, &Rect(0, 0, 500, 15), &Point2D(100, 0), ColorSchemes[GadgetClass::Get_Color_Scheme()], 0x1F, TPF_6PT_GRAD, seconds, Scen->ScenarioName);
	}

	if (Session.DrawMPDebugStats && Session.Type != GAME_NORMAL && Session.Type != GAME_MODEM && Session.Type != GAME_NULL_MODEM) {
		Surface * surface = CompositeSurface;
		MouseCursor->Hide_Mouse();
		surface->Fill_Rect(Rect(0, 300, 639, 230), 0);

		swprintf(buffer, L"Frame : %d", Frame);
		Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(0, 302), Fetch_Scheme_By_Name("Grey"), TBLACK, TextPrintType(TPF_EFNT | TPF_NOSHADOW));

		swprintf(buffer, L"FPS : %d", FPSCounter::CurrentFrameRate);
		Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(0, 312), Fetch_Scheme_By_Name("Grey"), TBLACK, TextPrintType(TPF_EFNT | TPF_NOSHADOW));

		swprintf(buffer, L"MaxAhead : %d", Session.MaxAhead);
		Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(0, 322), Fetch_Scheme_By_Name("Grey"), TBLACK, TextPrintType(TPF_EFNT | TPF_NOSHADOW));

		swprintf(buffer, L"Resp Time : %d ms", (int)(Ipx.Response_Time() * 1000) / TIMER_SECOND);
		Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(0, 332), Fetch_Scheme_By_Name("Grey"), TBLACK, TextPrintType(TPF_EFNT | TPF_NOSHADOW));

		swprintf(buffer, L"Req fps : %d", Session.DesiredFrameRate);
		Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(0, 342), Fetch_Scheme_By_Name("Grey"), TBLACK, TextPrintType(TPF_EFNT | TPF_NOSHADOW));

		swprintf(buffer, L"Process : %d", Session.Players[0]->Player.ProcessTime);
		Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(0, 352), Fetch_Scheme_By_Name("Grey"), TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

		swprintf(buffer, L"Rout resp: %d", (unsigned)(Session.RouterResponseTime * 1000) / TIMER_SECOND);
		Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(0, 362), Fetch_Scheme_By_Name("Grey"), TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

		swprintf(buffer, L"NFT : %d", NetFrameTimer);
		Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(0, 372), Fetch_Scheme_By_Name("Grey"), TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

		swprintf(buffer, L"LNFT : %d", LastNetFrameTimer);
		Fancy_Text_Print_Wide(buffer, surface, &surface->Get_Rect(), &Point2D(0, 382), Fetch_Scheme_By_Name("Grey"), TBLACK, TextPrintType(TPF_EFNT|TPF_NOSHADOW));

		Ipx.Multiplayer_Debug_Print();
		MouseCursor->Show_Mouse();
	}
}

// FUNCTION: GAMEMD 0x0055F690
// xTargetClass::Decode

// TEMPLATE: GAMEMD 0x0055F6C0
// ?Is_Archive_Same@?$IndexClass@HPBVCommandClass@@@@ABE_NABH@Z

// TEMPLATE: GAMEMD 0x0055F6E0
// ?Search_For_Node@?$IndexClass@HPBVCommandClass@@@@ABEPBUNodeElement@1@ABH@Z
