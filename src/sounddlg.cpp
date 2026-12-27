// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "sounddlg.h"
#include "globals.h"
#include "init.h"
#include "goptions.h"
#include "ownrdraw.h"
#include "theme.h"
#include "winfix.h"
#include <math.h>
#include <wchar.h>

// SYNTHETIC: GAMEMD 0x006B6210 SYMBOL
// _$E2


#include "dbgprint.h"
#include "resources/resource_ids.h"
bool DialogInitialized = false;
extern int AudioDeviceAvailable(void);

namespace OwnerDraw {
	HWND __fastcall Begin_Dialog(int resource, DLGPROC proc, int param);
	void __fastcall End_Dialog(HWND window);
	bool Dialog_Message_Handler(void);
}

// FUNCTION: GAMEMD 0x006B6230
void SoundControlsClass::Dialog(void)
{
	int rc = -1;
	DebugString("SoundControls: GameSpeed = %d, ScrollRate = %d, Detail = %d\n", Options.GameSpeed, Options.ScrollRate, Options.DetailLevel);
	DialogInitialized = false;

	HWND dialog;
	if (!GameActive) {
		dialog = OwnerDraw::Begin_Dialog(IDD_SOUND_OPTIONS_DIALOG_LITE, Sound_Option_Dialog_Func, 0);
	} else {
		dialog = OwnerDraw::Begin_Dialog(IDD_SOUND_OPTIONS_DIALOG, Sound_Option_Dialog_Func, 0);
	}

	if (dialog) {
		SetWindowLong(dialog, DWL_USER, (LONG)&rc);
		OwnerDraw::Display_Dialog(dialog);
		while (rc == -1) {
			if (OwnerDraw::Dialog_Message_Handler() == true) {
				rc = 2;
			}
			if (!GameActive) {
				Title_Screen_Restore(false);
			}
		}
		OwnerDraw::End_Dialog(dialog);
	}

	DebugString("SoundControls: GameSpeed = %d, ScrollRate = %d, Detail = %d\n", Options.GameSpeed, Options.ScrollRate, Options.DetailLevel);
}

// FUNCTION: GAMEMD 0x006B6300
BOOL CALLBACK SoundControlsClass::Sound_Option_Dialog_Func(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	int rc = OwnerDraw::Default_Dialog_Proc(window, message, wparam, lparam);

	if (rc == 0) {
		switch (message) {
			case OD_SUBCLASSED: {
					DialogInitialized = false;
					int enabled = AudioDeviceAvailable();

					HWND track = GetDlgItem(window, IDC_MUSIC_VOLUME);
					if (track) {
						SendMessage(track, OD_TRACKSILENT, 0, 0);
						Slider_SetRange(track, 0, VOLUME_LEVELS);
						Slider_SetPos(track, (int)(Options.ScoreVolume * (double)VOLUME_LEVELS + 0.5));
						EnableWindow(track, enabled);
					}

					track = GetDlgItem(window, IDC_SOUND_VOLUME);
					if (track) {
						SendMessage(track, OD_TRACKSILENT, 0, 0);
						Slider_SetRange(track, 0, VOLUME_LEVELS);
						Slider_SetPos(track, (int)(Options.SoundVolume * (double)VOLUME_LEVELS + 0.5));
						EnableWindow(track, enabled);
					}

					track = GetDlgItem(window, IDC_VOICE_VOLUME);
					if (track) {
						SendMessage(track, OD_TRACKSILENT, 0, 0);
						Slider_SetRange(track, 0, VOLUME_LEVELS);
						Slider_SetPos(track, (int)(Options.VoiceVolume * (double)VOLUME_LEVELS + 0.5));
						EnableWindow(track, enabled);
					}

					if (GameActive) {
						HWND button = GetDlgItem(window, IDC_SOUND_SHUFFLE);
						if (button) {
							Button_SetCheck(button, Options.IsScoreShuffle ? BST_CHECKED : BST_UNCHECKED);
							EnableWindow(button, enabled);
						}

						button = GetDlgItem(window, IDC_SOUND_REPEAT);
						if (button) {
							Button_SetCheck(button, Options.IsScoreRepeat ? BST_CHECKED : BST_UNCHECKED);
							EnableWindow(button, enabled);
						}

						HWND list = GetDlgItem(window, IDC_SOUND_TRACKLIST);
						if (list) {
							int active_theme = 0;
							int visible_num = 1;

							ListBox_ResetContent(list);

							for (int index = THEME_FIRST; index < Theme.Max_Themes(); index++) {
								if (Theme.Is_Allowed((ThemeType)index)) {
									wchar_t buffer[100];
									int length = Theme.Track_Length((ThemeType)index);
									wchar_t const * fullname = Theme.Full_Name((ThemeType)index);

									swprintf(buffer, L"%02d - %s [%d:%02d]", visible_num, fullname, length / 60, length % 60);
									visible_num++;

									int row = SendMessage(list, OD_ADDSTRINGW, 0, (LPARAM)buffer);
									if (row != LB_ERR) {
										ListBox_SetItemData(list, row, index);
										if (Theme.What_Is_Playing() == index) {
											active_theme = row;
										}
									}
								}
							}

							ListBox_SetCurSel(list, active_theme);
							ListBox_SetTopIndex(list, active_theme);
							EnableWindow(list, enabled);
						}
					}

					DialogInitialized = true;
				}
				break;

			case WM_COMMAND:
				switch (LOWORD(wparam)) {
					case IDC_SOUND_SHUFFLE:
						Options.Set_Shuffle(Button_GetCheck((HWND)lparam) == BST_CHECKED);
						if (Button_GetCheck((HWND)lparam) == BST_CHECKED) {
							SendDlgItemMessage(window, IDC_SOUND_REPEAT, BM_SETCHECK, BST_UNCHECKED, 0);
							Options.Set_Repeat(false);
						}
						break;

					case IDC_SOUND_REPEAT:
						Options.Set_Repeat(Button_GetCheck((HWND)lparam) == BST_CHECKED);
						if (Button_GetCheck((HWND)lparam) == BST_CHECKED) {
							SendDlgItemMessage(window, IDC_SOUND_SHUFFLE, BM_SETCHECK, BST_UNCHECKED, 0);
							Options.Set_Shuffle(false);
						}
						break;

					case IDC_SOUND_STOP:
						if (HIWORD(wparam) == 0) {
							Theme.Stop(true);
							Theme.Queue_Song(THEME_QUIET);
							Options.InGameMusic = false;
						}
						break;

					case IDC_BACK:
						if (HIWORD(wparam) == 0) {
							HWND button = GetDlgItem(window, IDC_MUSIC_VOLUME);
							if (button) {
								Options.Set_Score_Volume(Slider_GetPos(button) / (double)VOLUME_LEVELS, false);
								if (Options.ScoreVolume == 0.0f) {
									Theme.Queue_Song(Theme.What_Is_Playing());
									Theme.Stop();
								}
							}
							button = GetDlgItem(window, IDC_SOUND_VOLUME);
							if (button) {
								Options.Set_Sound_Volume(Slider_GetPos(button) / (double)VOLUME_LEVELS, false);
							}
							button = GetDlgItem(window, IDC_VOICE_VOLUME);
							if (button) {
								Options.Set_Voice_Volume(Slider_GetPos(button) / (double)VOLUME_LEVELS, false);
							}
							int * res = (int *)GetWindowLong(window, DWL_USER);
							*res = IDOK;
						}
						break;

					case IDC_SOUND_PLAY:
						if (HIWORD(wparam) == 0) {
							HWND list = GetDlgItem(window, IDC_SOUND_TRACKLIST);
							if (list) {
								int row = ListBox_GetCurSel(list);
								if (row != LB_ERR) {
									ThemeType theme = (ThemeType)ListBox_GetItemData(list, row);
									Options.InGameMusic = true;
									if (Theme.What_Is_Playing() != theme) {
										Theme.Stop(true);
										Theme.Queue_Song(theme);
									}
								}
							}
						}
						break;
				}
				break;

			case WM_HSCROLL:
				if (DialogInitialized) {
					HWND track = (HWND)lparam;
					if (track == GetDlgItem(window, IDC_MUSIC_VOLUME)) {
						Options.Set_Score_Volume(Slider_GetPos(track) / (double)VOLUME_LEVELS, true);
					} else if (track == GetDlgItem(window, IDC_SOUND_VOLUME)) {
						Options.Set_Sound_Volume(Slider_GetPos(track) / (double)VOLUME_LEVELS, true);
					} else if (track == GetDlgItem(window, IDC_VOICE_VOLUME)) {
						Options.Set_Voice_Volume(Slider_GetPos(track) / (double)VOLUME_LEVELS, true);
					}
				}
				break;
		}
		return(FALSE);
	}

	return(rc);
}
