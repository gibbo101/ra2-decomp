// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "wdtcampaign.h"

namespace WorldDominationTour
{
	class Territory : public ReferenceCounted {
		public:
			Territory(int id, INIClass const & ini, Wstring const & section, Wstring const & fileprefix, Wstring const & labelprefix);
			virtual ~Territory(void);
			void FUN_0076FB90(Selection * engine, ConvertClass * drawer, Point2D const & pos);
			void FUN_0076FC50(Selection * engine, ConvertClass * drawer, Point2D const & pos);
			void Set_Highlight(bool active, Selection * engine);
			MSShapeAnim * Remove_Target_Anim(void);
			void Set_Target_Anim(MSShapeAnim * anim);
			void Set_Owner_State(int state, Selection * engine, bool wait);

		public:
			int ID;
			WideWstring Name;
			Point2D Target;
			Point2D Origin;
			Wstring FileName;
			MSOverlayAnim * OwnerAnim;
			MSOverlayAnim * HighlightAnim;
			MSShapeAnim * TargetAnim;
	};

	typedef DynamicVectorClass<rc_ptr<Territory> > TERR_LIST;
	typedef VectorCursor<rc_ptr<Territory>, TERR_LIST> TERR_ITER;

	rc_ptr<Territory> __fastcall FUN_0076F910(int id, INIClass const & ini, Wstring const & section, Wstring const & fileprefix, Wstring const & labelprefix);
	rc_ptr<Territory> __fastcall Find_Territory_By_ID(TERR_LIST * list, int id);

	class Map : public ReferenceCounted {
		public:
			struct AnimationPalette {
					AnimationPalette(Wstring const & name, ConvertClass * drawer);
					~AnimationPalette(void);

					Wstring Name;
					ConvertClass * Drawer;
			};

			typedef DynamicVectorClass<AnimationPalette *> PALETTE_LIST;

			Map(int id, int vq_anim, int faction);
			virtual ~Map(void);
			int Territory_At(Point2D const & point);
			bool Is_Over_Back(Point2D const & point);
			void Set_Back_Hot(Selection * selection, bool hovered);
			void Set_Back_Down(Selection * selection, bool hovered);
			void Load(INIClass const & ini, Selection * selection, bool value);
			void Start_Intro(Selection * selection, YRVoices * voices);
			rc_ptr<Territory> FUN_0076F000(int id);
			ConvertClass * Get_Drawer(Wstring const & name);
			MSShapeAnim * Load_Anim(INIClass const & ini, Wstring const & section, Wstring const & entry, ConvertClass * fallback);

		public:
			int ID;
			int VQAnim;
			int Faction;
			ConvertClass * OverlayDrawer;
			MSAnim * IntroAnim;
			MSAnim * BackgroundAnim;
			MSAnim * HelpBarAnim;
			Surface * MaskSurface;
			Wstring Name;
			TERR_LIST Territories;
			Point2D Origin;
			Point2D HelpBarOrigin;
			Rect CancelRect;
			MSOverlayAnim * CancelAnim;
			bool CancelActive;
			char Pad2[0x6c - 0x69];
			int CancelFrame;
			int CancelHoverFrame;
			bool CancelHovered;
			char Pad3[0x78 - 0x75];
			ConvertClass * CancelDrawer;
			Rect TextRect;
			Rect TooltipRect;
			Rect TitleRect;
			Rect BackTextRect;
			PALETTE_LIST Palettes;
	};

	class Centroid {
		public:
			Centroid(void);
			Centroid const & operator+=(Point2D const & pt);
			Point2D Center_Point(void) const;
			bool operator==(Centroid const & that) const;
			bool operator!=(Centroid const & that) const { return(!(*this == that)); }

		public:

			Point2D Position;

			int Count;
	};

	typedef VectorClass<Centroid> CENTROID_LIST;
	typedef VectorCursor<Centroid, CENTROID_LIST> CENTROID_ITER;

	typedef DynamicVectorClass<unsigned int> VOICEINDEX_LIST;

	class Voices
	{
		public:
			class Anim : public MSAnim {
				public:
					Anim(Voices *voices);
					virtual ~Anim(void);

					virtual void Set_Active(bool active);
					virtual void Pause(void);
					virtual void Resume(void);
					virtual bool Advance(Surface * surface, Rect & rect);
					virtual void Redraw(Surface * surface, Rect const * rect=NULL);
					virtual Rect Get_Rect(void) const;
					virtual bool Has_Finished(void) const;
					virtual void Restore(Rect const & rect);

				public:

					Voices * VoicePlayer;
			};

			class Sample {
				public:
					Sample(const char * name, int volume = 255);
					~Sample(void);

					bool Playing(void) const;
					void Start(void);
					void Stop(void);

				public:

					int Volume;

					int SoundHandle;

					void * File;

					bool Allocated;
			};

			struct VoiceCategory {
				public:
					VoiceCategory(void);
					void Set_Name(const char *name);
					bool Pick_Standard_Sound(int side, Outcome outcome, char * buffer, int bufsize);
					bool Pick_Emphasis_Sound(int side, Outcome outcome, char * buffer, int bufsize);
					void Read(INIClass const & ini, const char * section, int side);
					void Read_Voiceover(INIClass const & ini, const char * section, int side, Outcome outcome, const char * outcome_string);

				public:

					char Name[16];

					VOICEINDEX_LIST VoiceIndexes[OUTCOME_COUNT][2];
			};

			enum VoiceCategoryType {
				VOICECAT_OLD_CYCLE,
				VOICECAT_HISTORY,
				VOICECAT_STATUS,
				VOICECAT_TERRITORY,
				VOICECAT_GAME,
				VOICECAT_EVACUATE,
				VOICECAT_COUNT
			};

			enum StandaloneVoiceType {
				VOICE_STARTUP,
				VOICE_TERRITORY_SELECT,
				VOICE_COUNT
			};

			Voices(void) {}
			Voices(int side);
			~Voices(void);

			void Init(INIClass const & ini, const char * section);
			void Init_Standalone(INIClass const & ini, const char * section, StandaloneVoiceType voice, const char * voice_name);
			bool Pick_Standard_Voice(VoiceCategoryType category, Outcome outcome, char * buffer, int);
			bool Pick_Emphasis_Voice(VoiceCategoryType category, Outcome outcome, char * buffer, int);
			bool Pick_Standalone_Voice(StandaloneVoiceType voice, char * buffer, int);

			void Queue(VoiceCategoryType category, Outcome outcome, bool emphasis, bool count_queued, int delay);
			void Queue(StandaloneVoiceType voice, bool count_queued, int delay);
			void Advance(void);
			void Discard(void);
			void Cleanup(void);
			bool Playing(void);

		public:

			int Side;

			VoiceCategory VoiceCategories[VOICECAT_COUNT];

			VOICEINDEX_LIST StandaloneVoices[VOICE_COUNT];

			CDTimerClass<SystemTimerClass> Timer;

			bool IsIdle;

			int QueuedSampleCount;

			DynamicVectorClass<Sample *> QueuedSamples;
	};

	Wstring const * __fastcall FUN_007AF2A0(int faction);

	struct YRVoiceStream {
		void FUN_00407A90(void);
	};

	class YRVoices {
		public:
			class Anim : public MSAnim {
				public:
					Anim(YRVoices * voices);
					virtual ~Anim(void);

					virtual void Set_Active(bool active);
					virtual void Pause(void);
					virtual void Resume(void);
					virtual bool Advance(Surface * surface, Rect & rect);
					virtual void Redraw(Surface * surface, Rect const * rect=NULL);
					virtual Rect Get_Rect(void) const;
					virtual bool Has_Finished(void) const;
					virtual void Restore(Rect const & rect);

				public:

					YRVoices * VoicePlayer;
			};

			struct Category {
				Category(void);
				void Set_Name(Wstring const & name);
				void Read(INIClass const & ini, Wstring const & section, int side);
				bool Pick_Standard_Sound(int side, int outcome, Wstring & out);
				bool Pick_Emphasis_Sound(int side, int outcome, Wstring & out);
				void Read_Voiceover(INIClass const & ini, Wstring const & section, int side, int outcome, Wstring const & name);

				Wstring Name;
				VOICEINDEX_LIST VoiceIndexes[OUTCOME_COUNT][2];
			};

			YRVoices(int side);
			~YRVoices(void);
			void Init(INIClass const & ini, Wstring const & section);
			void Init_Standalone(INIClass const & ini, Wstring const & section, int voice, Wstring const & name);
			bool Pick_Standard_Voice(int category, int outcome, Wstring & out);
			bool Pick_Emphasis_Voice(int category, int outcome, Wstring & out);
			bool Pick_Standalone_Voice(int voice, Wstring & out);
			MSAnim * Create_Anim(void);
			void Queue(int voice, bool count_queued, int delay);
			void Queue(int category, int outcome, bool emphasis, bool count_queued, int delay);
			bool Playing(void);
			void Advance(void);
			void Discard(void);
			void Cleanup(void);

		public:
			int Side;
			Category Categories[6];
			VOICEINDEX_LIST StandaloneVoices[2];
			CDTimerClass<SystemTimerClass> Timer;
			bool IsIdle;
			int QueuedSampleCount;
			DynamicVectorClass<Wstring> QueuedSamples;
			YRVoiceStream * Stream;
	};

	rc_ptr<Map> __fastcall FUN_00767FB0(int map_id, int vq_anim, int faction);

	class YRTextAnim : public MSAnim {
		public:
			YRTextAnim(WideWstring const & text, Rect const & area, bool transient);
			virtual ~YRTextAnim(void);
			virtual bool Advance(Surface * surface, Rect & rect);
			virtual void Redraw(Surface * surface, Rect const * rect = NULL);
			virtual Rect Get_Rect(void) const;
			void FUN_005CD3C0(bool value);

		public:
			WideWstring Text;
			Rect Area;
			bool Transient;
			bool Drawn;
	};

	class Selection : public MSEngine {
		typedef DynamicVectorClass<MSSfxEntry *> SFX_LIST;
		typedef VectorCursor<MSSfxEntry *, SFX_LIST> SFX_ITER;

		public:
			Selection(rc_ptr<Campaign> const & campaign, int theater);
			~Selection(void);
			void Init_Voices(INIClass const & ini, Wstring const & name);
			void Init_Sounds(INIClass const & ini, Wstring const & name);
			void Init_Target(INIClass const & ini, Wstring const & name);
			void Update_Hovered_Territory(Point2D const & point);
			bool Select_Territory_At(Point2D const & point);
			bool Select_Territory(rc_ptr<Territory> const & territory);
			void Handle_Click(Point2D const & point, bool & selected);
			rc_ptr<Territory> Pick_Territory(void);

			void Add_Sfx_Entry(MSSfxEntry * entry) { if (entry != NULL) SfxEntries.Add(entry); }

			void Set_Text(WideWstring const & text, int start_delay);
			void Set_Tooltip(WideWstring const & text);
			void Play_SFX(Wstring const & name);
			void Set_Long_Description(void);
			void End(void);
			void Do_Target_Anim(rc_ptr<State> const & state, bool show_targets, bool silent);
			void Check_For_Breakout(void);
			void Remove_Target_Anims(void);
			void Remove_Target_Anims2(void);
			void On_Map_Enter(void);
			void On_Map_Leave(void);
			void On_Cancel_Enter(void);
			void On_Cancel_Leave(void);
			void Do_Target_Selection(int index);
			int Get_Outcome(int tick, bool & mega);
			bool Present_Ticks(int tick_from, int tick_to);
			void Presentation(int index);
			bool Present_History(int tick_from, int tick_to);
			void FUN_0076EBE0(Wstring const & name);
			void Start(void);

		public:
			rc_ptr<Campaign> TourCampaign;
			rc_ptr<Conflict> SelectedConflict;
			YRVoices VoicePlayer;
			int WinningThreshold;
			int LosingThreshold;
			int MegaWinningThreshold;
			int MegaLosingThreshold;
			bool Brokeout;
			Point2D LastPoint;
			int StartTick;
			int LastHoverZone;
			rc_ptr<Map> WorldMap;
			unsigned int HoveredTerritoryID;
			rc_ptr<Territory> MousedTerritory;
			ConvertClass * TargetDrawer;
			MSAnimEntry * ZoomingTarget;
			MSAnimEntry * ThrobbingTarget;
			int ThrobbingTargetDividingFrame;
			MSBitPrintAnim * TextAnim;
			MSBitPrintAnim * TooltipAnim;
			MSFont * Font;
			rc_ptr<State> CurrentState;
			Wstring ThemeName;
			SFX_LIST SfxEntries;
			int TextColor;
	};

	Territory * Find_Territory_By_ID(TERR_LIST & terr, int id);
	Voices::Anim * WDT_New_Voiced_Animation(Voices & voices);
	void Write_Map_INI(char const * map_name, char const * pcx1_file_name, char const * pcx2_file_name);
};

enum WDTStateRequestEnum {
	WDT_REQ_STATE_EVERYTHING = 3,
	WDT_REQ_STATE_LAST_CYCLE = 5,
};
