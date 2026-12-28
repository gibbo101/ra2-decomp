// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "mouse.h"
#include "audplay.h"
#include "audattr.h"
#include "movie.h"
#include "_keyboar.h"
#include "_map.h"
#include "_rect.h"
#include "_surface.h"
#include "ccfile.h"
#include "dbgprint.h"
#include "dsurface.h"
#include "globals.h"
#include "goptions.h"
#include "gscreen.h"
#include "movies.h"
#include "session.h"
#include "vector.h"
#include "vqa.h"
#include "vq.hh"
#include "_xmouse.h"
#include "msglist.h"
#include <math.h>
#include "geometry.h"

// SYNTHETIC: GAMEMD 0x005BEAB0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x005BEAD0 SYMBOL
// _$E9
// SYNTHETIC: GAMEMD 0x005BEB00 SYMBOL
// _$E12
// SYNTHETIC: GAMEMD 0x005BEB20 SYMBOL
// _$E15
// SYNTHETIC: GAMEMD 0x005BEB40 SYMBOL
// _$E18
// SYNTHETIC: GAMEMD 0x005BEB60 SYMBOL
// _$E21
// SYNTHETIC: GAMEMD 0x005BEB80 SYMBOL
// _$E24
// SYNTHETIC: GAMEMD 0x005BEBA0 SYMBOL
// _$E27
// SYNTHETIC: GAMEMD 0x005BEBE0 SYMBOL
// _$E30
// SYNTHETIC: GAMEMD 0x005BEC10 SYMBOL
// _$E33
// SYNTHETIC: GAMEMD 0x005BEC40 SYMBOL
// _$E36
// SYNTHETIC: GAMEMD 0x005BEC70 SYMBOL
// _$E39
// SYNTHETIC: GAMEMD 0x005BEC80 SYMBOL
// _$E42

bool MovieStreamsSuspended;
extern AudioAttribs * AudioGroupAttribs1;
extern AudioAttribs * AudioGroupAttribs2;

void __cdecl DebugString(char const *, ...);
int Theme_Suspend(void);
void Audio_Pause_Channels(void);
void __fastcall AudioSetPrimaryFormat(int, int, int);
void AudioSetDeviceFormat(void);
void Audio_Resume_Channels(void);
void Theme_Resume(void);

void Movie_Audio_Resume(void);
void Movie_Audio_Suspend(void);
void __fastcall Ingame_Movie_Subtitle(void * data);

bool __fastcall Movie_Find_Movie_File(char const * name, char * out, bool unused);
MovieHandle * __fastcall OwnerDraw_InitMovieHandle(char const * name, Surface * surface, Rect * bounds);
void Play_Movie(char const * name, ThemeType theme, bool clrscrn_after, bool stretch, bool clrscrn_before, bool fullscreen);

// SYNTHETIC: GAMEMD 0x005BECA0 SYMBOL
// _$E45

// FUNCTION: GAMEMD 0x005BECC0
void Rebuild_Interpolated_Palette(unsigned char * interpal)
{
	for (int y=0; y<SIZE_OF_PALETTE - 1; y++) {
		for (int x=y+1; x<SIZE_OF_PALETTE; x++) {
			*(interpal + (y*SIZE_OF_PALETTE+x)) = *(interpal + (x*SIZE_OF_PALETTE+y));
		}
	}
}

// FUNCTION: GAMEMD 0x005BED20
void Play_Movie(char const * name, ThemeType theme, bool clrscrn_after, bool stretch, bool clrscrn_before)
{
	Play_Movie(name, theme, clrscrn_after, stretch, clrscrn_before, true);
}

// FUNCTION: GAMEMD 0x005BED40
void Play_Movie(char const * name, ThemeType theme, bool clrscrn_after, bool stretch, bool clrscrn_before, bool fullscreen)
{
	char buffer[256];
	if (!Movie_Find_Movie_File(name, buffer, true)) {
		return;
	}
	if (Session.Type != GAME_NORMAL) {
		return;
	}
	Keyboard->Clear();
	char * ext = strrchr(buffer, '.');
	if (ext != NULL && stricmp(ext, ".bik") == 0) {
		DebugString("Play_Movie() as Bink!\n");
		MouseCursor->Hide_Mouse();
		if (clrscrn_before) {
			HiddenSurface->Fill(0);
			Update_Visible_Surface(true, HiddenSurface);
		}
		BinkHandle bink(buffer);
		if (fullscreen == true) {
			bink.Flag = true;
		}
		Movie_Audio_Suspend();
		Audio_Pause_Channels();
		AudioSetPrimaryFormat(0xAC44, 0x10, 2);
		bink.Play();
		AudioSetDeviceFormat();
		Audio_Resume_Channels();
		Movie_Audio_Resume();
		if (clrscrn_after == true) {
			HiddenSurface->Fill(0);
			Update_Visible_Surface(true, HiddenSurface);
		}
		Keyboard->Clear();
		MouseCursor->Show_Mouse();
		Map.Flag_To_Redraw(GS_REDRAW_ALL);
		return;
	}

	Keyboard->Clear();
	VQHandle * vqa = Movie_Create(buffer, AlternateSurface, Rect(0,0,0,0), Rect(0,0,0,0), int(Options.VoiceVolume * 255.0), true);
	if (vqa != NULL) {
		if (vqa->VQA->Get_VQA_Width() < 320 && vqa->VQA->Get_VQA_Height() < 200) {
			Movie_Destroy(vqa);
			delete vqa;
			return;
		}
		bool dostretch = (stretch == true && Options.StretchMovies == true);
		if (DSurface::AllowStretchBlits == true && dostretch == true) {
			if (vqa->InitialRect.Width < VisibleRect.Width && vqa->InitialRect.Height < VisibleRect.Height) {
				float ratio = ((float)VisibleRect.Width / (float)vqa->InitialRect.Width);
				vqa->StretchRect.Width = VisibleRect.Width;
				vqa->StretchRect.Height = (int)(vqa->InitialRect.Height * ratio);
				vqa->StretchRect.X = 0;
				vqa->StretchRect.Y = (VisibleRect.Height - vqa->StretchRect.Height) / 2;
				DebugString("Stretching movie %dx%d -> %dx%d\n", vqa->InitialRect.Width, vqa->InitialRect.Height, vqa->StretchRect.Width, vqa->StretchRect.Height);
			}
		}
		MouseCursor->Hide_Mouse();
		if (clrscrn_before) {
			HiddenSurface->Fill(0);
			Update_Visible_Surface(true, HiddenSurface);
		}
		Movie_Audio_Suspend();
		Audio_Pause_Channels();
		AudioSetPrimaryFormat(0xAC44, 0x10, 2);
		Movie_Play(vqa, true, theme, false);
		AudioSetDeviceFormat();
		Audio_Resume_Channels();
		Movie_Audio_Resume();
		Movie_Destroy(vqa);
		delete vqa;
		if (clrscrn_after == true) {
			HiddenSurface->Fill(0);
			Update_Visible_Surface(true, HiddenSurface);
		}
		MouseCursor->Show_Mouse();
		Map.Flag_To_Redraw(GS_REDRAW_ALL);
		Keyboard->Clear();
	}
}

// FUNCTION: GAMEMD 0x005BF180
void __fastcall Play_Movie_Simple(char const * name)
{
	MovieHandle * movie = OwnerDraw_InitMovieHandle(name, HiddenSurface, NULL);
	if (movie != NULL) {
		HiddenSurface->Fill(0);
		Update_Visible_Surface(true, HiddenSurface);
		Keyboard->Clear();
		Movie_Audio_Suspend();
		movie->Stop();
		Movie_Audio_Resume();
		Keyboard->Clear();
		delete movie;
	}
}

// FUNCTION: GAMEMD 0x005BF260
void Play_Movie(VQType vq, ThemeType theme, bool clrscrn_after, bool stretch, bool clrscrn_before)
{
	if (vq >= 0 && vq < Movies.Count()) {
		bool active = TacticalActive;
		TacticalActive = false;
		Play_Movie(Movies[vq], THEME_NONE, clrscrn_after, stretch, clrscrn_before, false);
		TacticalActive = active;
	}
}

// FUNCTION: GAMEMD 0x005BF2B0
void __fastcall Play_Ingame_Movie(char const * name, bool loop)
{
	if (Session.Type == GAME_NORMAL) {
		MovieHandle * movie = OwnerDraw_InitMovieHandle(name, SidebarSurface, NULL);
		if (movie != NULL) {
			movie->SetPosition(Map.RadHeight - 3, Map.RadOffX - 1);
			movie->InitSubtitles(Ingame_Movie_Subtitle);
			movie->State = loop;
			IngameVQ.Add(movie);
		}
	}
}

#include "subtitle.h"

// FUNCTION: GAMEMD 0x005BF360
void __fastcall Ingame_Movie_Subtitle(void * data)
{
	if (data != NULL) {
		SubTitle * subtitle = (SubTitle *)data;
		Session.Messages.Add_Message(NULL, 0, subtitle->Get_Caption(), 0, TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW), subtitle->Get_Display_Duration(), false);
	}
}

// FUNCTION: GAMEMD 0x005BF390
void __fastcall Play_Ingame_Movie(VQType vq, bool loop)
{
	if (vq >= 0 && vq < Movies.Count()) {
		char const * name = Movies[vq];
		if (Session.Type == GAME_NORMAL) {
			MovieHandle * movie = OwnerDraw_InitMovieHandle(name, SidebarSurface, NULL);
			if (movie != NULL) {
				movie->SetPosition(Map.RadHeight - 3, Map.RadOffX - 1);
				movie->InitSubtitles(Ingame_Movie_Subtitle);
				movie->State = loop;
				IngameVQ.Add(movie);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005BF450
void Stop_Ingame_Movie(void)
{
	for (int i = 0; i < IngameVQ.Count(); i++) {
		if (IngameVQ[i] != NULL) {
			delete IngameVQ[i];
		}
	}
	IngameVQ.Clear();
	Movie_Audio_Resume();
}

// FUNCTION: GAMEMD 0x005BF500
void __fastcall Pause_Ingame_Movie(bool pause)
{
	if (IngameVQ.Count() > 0) {
		IngameVQ[0]->Pause(pause);
	}
}

// FUNCTION: GAMEMD 0x005BF520
bool Has_Ingame_Movies(void)
{
	return(IngameVQ.Count() > 0);
}

// FUNCTION: GAMEMD 0x005BF530
void Movie_Audio_Resume(void)
{
	if (MovieStreamsSuspended) {
		AudioStreamerUnlockAllStreams();
		AudioStreamerResumeAllStreams();
		AudioStreamerFadeInAllStreams();
		AudioLevelAdjust(&AudioGroupAttribs1->VolumeLevel, AUDIO_LEVEL_MAX);
		AudioLevelAdjust(&AudioGroupAttribs2->VolumeLevel, AUDIO_LEVEL_MAX);
		Theme_Resume();
		MovieStreamsSuspended = false;
	}
}

// FUNCTION: GAMEMD 0x005BF580
void Movie_Audio_Suspend(void)
{
	if (!MovieStreamsSuspended) {
		Theme_Suspend();
		AudioStreamerLockAllStreams();
		AudioStreamerPauseAllStreams();
		AudioLevelAdjust(&AudioGroupAttribs1->VolumeLevel, AUDIO_LEVEL_MAX / 2);
		AudioLevelAdjust(&AudioGroupAttribs2->VolumeLevel, AUDIO_LEVEL_MAX / 2);
		MovieStreamsSuspended = true;
	}
}
