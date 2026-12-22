// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

class AudioEvent;
class VocEvent;

struct AudioController
{
	AudioEvent * Event;
	unsigned Stamp;
	VocEvent * EventType;
	void ** AudioIndex;
	unsigned Unused;

	void Init(void);
	void ReleaseSound(void);
	void Stop(void);
	void StopLooping(void);
	void End(void);
	void EndLooping(void);

	void __fastcall SetEvent(AudioEvent * event, VocEvent * type);
	AudioEvent * GetEvent(void);
	VocEvent * GetEventType(void);
	static void __fastcall AdjustAudioEventVolume(AudioEvent * event, unsigned volume);
	static void __fastcall AdjustAudioEventPanning(AudioEvent * event, unsigned panning);
	static VocEvent * __fastcall GetEventClass(AudioEvent * event);
};
