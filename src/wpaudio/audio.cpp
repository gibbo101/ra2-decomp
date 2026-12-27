// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#include "always.h"
#include "audplay.h"
#include "geometry.h"
#include "mixfile.h"
#include "ccfile.h"
#include "auddev.h"
#include "audformat.h"
#include "audtimer.h"
#include "audlevel.h"
#include "theme.h"

// SYNTHETIC: GAMEMD 0x00406920 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00406950 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00406970 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x00406990 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x004069B0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x004069D0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x004069F0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00406A30 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00406A60 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00406A90 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x00406AC0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x00406AD0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x00406AF0 SYMBOL
// _$E38

class PKey;
extern PKey FastKey;
extern AudioSystemMaster * AudioSystemDSD;

#include "audbag.h"
#include "chronoscreen.h"
void Call_Back(void);


int AudioSetUp(void);

int __fastcall AudioEventSetUp(AudioDevice * device, AudioIDXData * idx);
void AudioEventCloseDown(void);
void AudioServiceAllEvents(void);
void AudioKillAllEvents(void);
void AudioPauseAllEvents(void);
void AudioResumeAllEvents(void);
int AudioStreamerInit(void);
void Sound_Service(void);
void Sound_Pause_All(void);
void Sound_Resume_All(void);
int Speech_Init(void);
void Speech_Shutdown(void);
void Speak_AI(void);
int Aux_Stream_Init(void);
void Aux_Stream_Shutdown(void);
void Aux_Stream_Pause(void);
void Taunt_Resume(void);
int Theme_Suspend(void);
void Theme_Resume(void);
void __cdecl Process_Mouse_Unthreaded(void);
void AudioLoseFocus(void);
void AudioRegainFocus(void);

AudioIDXData * AudioIDX = NULL;
AudioDevice * AudioMainDevice = NULL;
int AudioEnabled = 0;
int AudioFocusLocks = 0;
MixFileClass * AudioMix = NULL;
MixFileClass * ScoresMix = NULL;
AudioAttribs AudioMasterData;
AudioAttribs AudioScoreData;
AudioAttribs AudioVoiceData;
AudioAttribs AudioSoundData;
AudioAttribs AudioCompData;
AudioAttribs AudioFadeData;
AudioAttribs AudioGroupData2;
AudioAttribs AudioGroupData1;
AudioAttribs * Audio_Global_Levels = NULL;
AudioAttribs * AudioVoiceAttribs = NULL;
AudioAttribs * AudioScoreAttribs = NULL;
AudioAttribs * AudioSoundAttribs = NULL;
AudioAttribs * AudioCompAttribs = NULL;
AudioAttribs * AudioGroupAttribs2 = NULL;
AudioAttribs * AudioFadeAttribs = NULL;
AudioAttribs * AudioGroupAttribs1 = NULL;
int AudioServiceBusy = 0;
TimeStamp AudioServiceLast = 0;

// FUNCTION: GAMEMD 0x00406B10
int __fastcall Audio_Init(int enable)
{
	InitAudioTimer();
	AudioAttribsInit(&AudioMasterData);
	Audio_Global_Levels = &AudioMasterData;
	AudioAttribsInit(&AudioScoreData);
	AudioScoreAttribs = &AudioScoreData;
	AudioAttribsInit(&AudioVoiceData);
	AudioVoiceAttribs = &AudioVoiceData;
	AudioAttribsInit(&AudioSoundData);
	AudioSoundAttribs = &AudioSoundData;
	AudioAttribsInit(&AudioCompData);
	AudioCompAttribs = &AudioCompData;
	AudioAttribsInit(&AudioFadeData);
	AudioFadeAttribs = &AudioFadeData;
	AudioAttribsInit(&AudioGroupData2);
	AudioGroupAttribs2 = &AudioGroupData2;
	AudioAttribsInit(&AudioGroupData1);
	AudioGroupAttribs1 = &AudioGroupData1;

	if (enable) {
		AudioSetUp();
		AudioLoadSystem(AudioSystemDSD);

		AudioFormat format;
		AudioFormatInit(&format);
		format.Rate = 0x5622;
		format.Compression = AUDIO_COMPRESS_NONE;
		format.Channels = 2;
		format.SampleWidth = 2;
		format.Flags = mAUDIO_FORMAT_PCM;
		AudioFormatUpdate(&format);

		AudioMainDevice = AudioOpenDevice(AUDIO_DEVICE_DEFAULT, &format);
		if (!AudioMainDevice || AudioDeviceCreateChannels(AudioMainDevice, 0x10) != 0x10) {
			enable = 0;
		} else {
			Audio_Global_Levels = &AudioMainDevice->Attribs;
			if (CCFileClass("AUDIOMD.MIX").Is_Available()) {
				AudioMix = new MixFileClass("AUDIOMD.MIX", &FastKey);
			} else {
				AudioMix = new MixFileClass("AUDIO.MIX", &FastKey);
			}
			AudioIDX = AudioIDXData::Create("audio", NULL);
			if (!AudioIDX) {
				enable = 0;
			}
		}
	}

	AudioStreamerInit();
	if (!AudioEventSetUp(AudioMainDevice, AudioIDX)) {
		enable = 0;
	}
	Speech_Init();
	Aux_Stream_Init();
	AudioEnabled = enable;
	return 1;
}

// FUNCTION: GAMEMD 0x00406D40
void Audio_Shutdown(void)
{
	if (AudioMainDevice) {
		AudioDeviceStopAllChannels(AudioMainDevice, AUDIO_CHANNEL_TYPE_STD);
	}
	AudioKillAllEvents();
	AudioStreamerStopAllStreams();
	Speech_Shutdown();
	Aux_Stream_Shutdown();
	AudioEventCloseDown();
	AudioStreamerDeinit();
	if (AudioIDX) {
		AudioIDX->Destroy();
		AudioIDX = NULL;
	}
	if (AudioMix) {
		delete AudioMix;
		AudioMix = NULL;
	}
	if (ScoresMix) {
		delete ScoresMix;
		ScoresMix = NULL;
	}
	if (AudioMainDevice) {
		AudioDeviceDestroy(AudioMainDevice);
		AudioMainDevice = NULL;
	}
	AudioCloseDown();
}

// FUNCTION: GAMEMD 0x00406DE0
int Audio_Open_Device(void)
{
	AudioFormat format;

	AudioLoadSystem(AudioSystemDSD);
	AudioFormatInit(&format);
	format.Rate = 0x5622;
	format.Compression = AUDIO_COMPRESS_NONE;
	format.Channels = 2;
	format.SampleWidth = 2;
	format.Flags = mAUDIO_FORMAT_PCM;
	AudioFormatUpdate(&format);

	AudioMainDevice = AudioOpenDevice(AUDIO_DEVICE_DEFAULT, &format);
	if (AudioMainDevice && AudioDeviceCreateChannels(AudioMainDevice, 0x10) == 0x10) {
		return 1;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x00406E60
void Audio_Close_Device(void)
{
	if (AudioMainDevice) {
		AudioDeviceDestroy(AudioMainDevice);
		AudioMainDevice = NULL;
	}
}

// FUNCTION: GAMEMD 0x00406E80
void Audio_Stop_Events(void)
{
	if (AudioMainDevice) {
		AudioDeviceStopAllChannels(AudioMainDevice, AUDIO_CHANNEL_TYPE_STD);
	}
	AudioKillAllEvents();
}

// FUNCTION: GAMEMD 0x00406EA0
void Audio_Pause_Channels(void)
{
	if (AudioMainDevice) {
		AudioDevicePauseAllChannels(AudioMainDevice, AUDIO_CHANNEL_TYPE_STD);
	}
	AudioPauseAllEvents();
	Sound_Pause_All();
}

// FUNCTION: GAMEMD 0x00406EC0
void Audio_Resume_Channels(void)
{
	Sound_Resume_All();
	AudioResumeAllEvents();
	if (AudioMainDevice) {
		AudioDeviceResumeAllChannels(AudioMainDevice, AUDIO_CHANNEL_TYPE_STD);
	}
}

// FUNCTION: GAMEMD 0x00406EE0
void Audio_Stop_All(void)
{
	if (AudioMainDevice) {
		AudioDeviceStopAllChannels(AudioMainDevice, AUDIO_CHANNEL_TYPE_STD);
	}
	AudioKillAllEvents();
	AudioStreamerStopAllStreams();
}

// FUNCTION: GAMEMD 0x00406F00
void Audio_Pause_All(void)
{
	if (!ChronoScreenEffect::Active()) {
		if (AudioMainDevice) {
			AudioDevicePauseAllChannels(AudioMainDevice, AUDIO_CHANNEL_TYPE_STD);
		}
		AudioPauseAllEvents();
		Sound_Pause_All();
	}
	Theme_Suspend();
	Aux_Stream_Pause();
}

// FUNCTION: GAMEMD 0x00406F40
void Audio_Resume_All(void)
{
	Taunt_Resume();
	Theme_Resume();
	Sound_Resume_All();
	AudioResumeAllEvents();
	if (AudioMainDevice) {
		AudioDeviceResumeAllChannels(AudioMainDevice, AUDIO_CHANNEL_TYPE_STD);
	}
}

// FUNCTION: GAMEMD 0x00406F70
void Audio_Update(void)
{
	if (!AudioServiceBusy && AudioMainDevice) {
		AudioServiceBusy = 1;
		TimeStamp now = AudioGetTime();
		if (now - AudioServiceLast > 33) {
			AudioServiceAllEvents();
			Sound_Service();
			Speak_AI();
			Theme.AI();
			Process_Mouse_Unthreaded();
			AudioServiceLast = now;
		}
		AudioServiceBusy = 0;
	}
}

// FUNCTION: GAMEMD 0x00407000
int AudioDeviceAvailable(void)
{
	return AudioMainDevice != NULL;
}

// FUNCTION: GAMEMD 0x00407010
AudioDevice * AudioGetDevice(void)
{
	return AudioMainDevice;
}

// FUNCTION: GAMEMD 0x00407020
void Audio_Focus_Lose(void)
{
	if (!AudioFocusLocks) {
		AudioLoseFocus();
	}
	AudioFocusLocks++;
}

// FUNCTION: GAMEMD 0x00407040
void Audio_Focus_Regain(void)
{
	if (AudioFocusLocks) {
		AudioFocusLocks--;
		if (!AudioFocusLocks) {
			AudioRegainFocus();
		}
	}
}

// FUNCTION: GAMEMD 0x00407060
void AudioLevelFull(AudioLevel * level)
{
	AudioLevelAdjust(level, AUDIO_LEVEL_MAX);
}

// FUNCTION: GAMEMD 0x00407070
void Audio_Level_Fade_To_Zero(AudioLevel * level)
{
	AudioLevelAdjust(level, 0);
}

// FUNCTION: GAMEMD 0x00407080
void AudioLevelFadeTo(AudioLevel * level, int newLevel)
{
	AudioLevelAdjust(level, newLevel);
}

// FUNCTION: GAMEMD 0x00407090
int __fastcall AudioLevelIsFading(AudioLevel * level)
{
	return level->level != level->newLevel;
}

// FUNCTION: GAMEMD 0x004070B0
void __fastcall AudioLevelWaitFade(AudioLevel * level)
{
	TimeStamp end = AudioGetTime() + level->duration;

	while (level->level != level->newLevel && AudioGetTime() < end) {
		Call_Back();
	}
}
