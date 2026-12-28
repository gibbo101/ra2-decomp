// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "geometry.h"
#include "rect.h"
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include <windows.h>
#undef LoadString
#include "csf.h"

// The game's localised text, keyed by label; the source file and line of each lookup
// are passed for its error report.
class StringTable
{
	public:
		static CSFString * LastLoadedString;
		static int MaxLabelLen;
		static int LabelCount;
		static int ValueCount;
		static CSFLanguages Language;
		static int IsLoaded;
		static char * FileName;
		static CSFLabel * Labels;
		static wchar_t ** Values;
		static char ** ExtraValues;

		static wchar_t const * LoadString(char const * label, char ** extra, char const * file, int line);
		static int __fastcall LoadFile(char const * filename);
		static int __fastcall ReadFile(char const * filename);
		static CSFLanguage const * __fastcall GetLanguage(CSFLanguages language);
		static char const * __fastcall GetLanguageName(CSFLanguages language);
		static void Unload(void);
};

int StringTable::MaxLabelLen = 0;
int StrOption = 0;
char * StringTable::FileName = NULL;
int StringTable::LabelCount = 0;
int StringTable::ValueCount = 0;
CSFLabel * StringTable::Labels = NULL;
wchar_t ** StringTable::Values = NULL;
char ** StringTable::ExtraValues = NULL;
int StringTable::IsLoaded = 0;
int JabberOption = 0;
CSFString * StringTable::LastLoadedString = NULL;
void * StringChunkList = NULL;

char * __fastcall Wide_To_Narrow(wchar_t const * text);
wchar_t * __fastcall Narrow_To_Wide(char const * text);

// SYNTHETIC: GAMEMD 0x00734430 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00734460 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00734480 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x007344A0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x007344C0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x007344E0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x00734500 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00734540 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00734570 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x007345A0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x007345D0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x007345E0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x00734600 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x00734620 SYMBOL
// _$E41

CSFLanguage Languages[] = {
	{CSF_US, "US", "us", "e"},
	{CSF_UK, "UK", "uk", "e"},
	{CSF_GERMAN, "German", "ge", "g"},
	{CSF_FRENCH, "French", "fr", "f"},
	{CSF_SPANISH, "Spanish", "sp", "s"},
	{CSF_ITALIAN, "Italian", "it", "i"},
	{CSF_JAPANESE, "Japanese", "ja", "j"},
	{CSF_JABBERWOCKIE, "Jabberwockie", "jb", "e"},
	{CSF_KOREAN, "Korean", "ko", "k"},
	{CSF_CHINESE, "Chinese", "ch", "c"},
	{CSF_UNKNOWN, "Unknown", NULL, NULL},
};

// FUNCTION: GAMEMD 0x00734640
CSFLanguage const * __fastcall StringTable::GetLanguage(CSFLanguages language)
{
	for (CSFLanguage const * entry = Languages; entry->Index != CSF_UNKNOWN; entry++) {
		if (entry->Index == language) {
			return entry;
		}
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x00734670
char const * __fastcall StringTable::GetLanguageName(CSFLanguages language)
{
	CSFLanguage const * entry = GetLanguage(language);
	if (entry) {
		return entry->Name;
	}
	return "unknown";
}

#include "ccfile.h"
#include "session.h"
#include "mapgen.h"

#include "dbgprint.h"

static int Read_CSF_Header(char const * name)
{
	CCFileClass file(name);
	int ok = 0;
	if (file.Is_Available() && file.Open()) {
		CSFHeader header;
		if (file.Read(&header, sizeof(header)) == sizeof(header) && header.Signature == CSF_SIGNATURE) {
			StringTable::LabelCount = header.NumLabels;
			StringTable::ValueCount = header.NumValues;
			StringTable::Language = (CSFLanguages)((header.CSFVersion < 2) ? 0 : header.Language);
			ok = 1;
		}
		return ok;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007346A0
int __fastcall StringTable::LoadFile(char const * filename)
{
	static char csf_name[104];
	if (IsLoaded) {
		return 1;
	}
	if (!filename || !*filename) {
		return 0;
	}
	FileName = (char *)filename;
	IsLoaded = 1;
	MaxLabelLen = 0;
	strcpy(csf_name, filename);
	char * dot = strchr(csf_name, '.');
	if (dot) {
		*dot = '\0';
	}
	strcat(csf_name, ".csf");

	int ok = Read_CSF_Header(csf_name);
	if (!ok || !ValueCount || !LabelCount) {
		return 0;
	}

	Labels = new CSFLabel[LabelCount];
	if (!Labels) {
		return 0;
	}
	memset(Labels, 0, LabelCount * sizeof(CSFLabel));
	Values = new wchar_t *[ValueCount];
	if (!Values) {
		return 0;
	}
	memset(Values, 0, ValueCount * sizeof(wchar_t *));
	ExtraValues = new char *[ValueCount];
	if (!ExtraValues) {
		return 0;
	}
	memset(ExtraValues, 0, ValueCount * sizeof(char *));

	ReadFile(csf_name);
	qsort(Labels, LabelCount, sizeof(CSFLabel), (int (__cdecl *)(const void *, const void *))stricmp);
	DebugString("MaxLabelLen = %d\n", MaxLabelLen);
	DebugString("Language: %s\n", GetLanguageName(Language));
	Session.Load_Call_Wait_Strings();
	RandomMapGen.SeedData.Reload_Description();
	return 1;
}

// Three narrow buffers and one double-length wide buffer.
// Only the first and last are referenced.
char ReadBuffer[0x1000];
char UnusedTextBuffer1[0x1000];
char UnusedTextBuffer2[0x1000];
wchar_t WideTextBuffer[0x1000 * 2];

static void Decode_String(wchar_t *string)
{
	for (; *string != 0; string++) {
		*string = ~*string;
	}
}

// FUNCTION: GAMEMD 0x00734990
int __fastcall StringTable::ReadFile(char const *name)
{
	CCFileClass file(name);
	int string_index = 0;
	if (!file.Is_Available() || !file.Open()) {
		return 0;
	}
	CSFHeader header;
	if (file.Read(&header, sizeof(header)) != sizeof(header)) {
		return 0;
	}
	int id;
	int count;
	int length;
	int label = 0;
	while (file.Read(&id, sizeof(id)) == sizeof(id)) {
		if (id != CSF_LABEL_SIGNATURE) {
			return 0;
		}
		file.Read(&count, sizeof(count));
		file.Read(&length, sizeof(length));
		if (length != 0) {
			file.Read(ReadBuffer, length);
		}
		ReadBuffer[length] = 0;
		strcpy(Labels[label].Name, ReadBuffer);
		if (length > MaxLabelLen) {
			MaxLabelLen = length;
		}
		Labels[label].FirstValueIndex = string_index;
		Labels[label].NumValues = count;
		for (int index = 0; index < count; index++) {
			file.Read(&id, sizeof(id));
			if (id != CSF_VALUE_SIGNATURE && id != CSF_EXVALUE_SIGNATURE) {
				return 0;
			}
			file.Read(&length, sizeof(length));
			if (length != 0) {
				file.Read(WideTextBuffer, length * sizeof(wchar_t));
			}
			WideTextBuffer[length] = 0;
			Decode_String(WideTextBuffer);
			{
				wchar_t *in = WideTextBuffer;
				wchar_t previous = 0;
				int line_start = 1;
				wchar_t *out = WideTextBuffer;
				for (wchar_t c = *in++; c != 0; c = *in++) {
					if (c == ' ') {
						if (previous == c || line_start) {
							continue;
						}
					} else if (c == '\n' || c == '\t') {
						if (previous == ' ') {
							out--;
						}
						*out = c;
						line_start = 1;
						previous = c;
						out++;
						continue;
					}
					*out++ = c;
					previous = c;
					line_start = 0;
				}
				if (previous == ' ') {
					out--;
				}
				*out = 0;
			}
			Values[string_index + index] = (wchar_t *)::operator new((wcslen(WideTextBuffer) + 1) * sizeof(wchar_t));
			wcscpy(Values[string_index + index], WideTextBuffer);
			if (id == CSF_EXVALUE_SIGNATURE) {
				file.Read(&length, sizeof(length));
				if (length != 0) {
					file.Read(ReadBuffer, length);
				}
				ReadBuffer[length] = 0;
				if (length != 0) {
					ExtraValues[string_index + index] = (char *)::operator new(length + 1);
					strcpy(ExtraValues[string_index + index], ReadBuffer);
				}
			}
		}
		label++;
		string_index += count;
	}
	return 1;
}

// FUNCTION: GAMEMD 0x00734D30
void StringTable::Unload(void)
{
	void ** node;
	while ((node = (void **)StringChunkList) != NULL) {
		StringChunkList = *node;
		delete node;
	}
	StringChunkList = NULL;

	if (Values) {
		for (int i = 0; i < ValueCount; i++) {
			if (Values[i]) {
				delete Values[i];
			}
		}
		delete Values;
		Values = NULL;
	}
	if (ExtraValues) {
		for (int i = 0; i < ValueCount; i++) {
			if (ExtraValues[i]) {
				delete ExtraValues[i];
			}
		}
		delete ExtraValues;
		ExtraValues = NULL;
	}
	if (Labels) {
		delete Labels;
		Labels = NULL;
	}
	CSFString * string = LastLoadedString;
	while (string) {
		CSFString * previous = string->PreviousEntry;
		delete string;
		string = previous;
	}
	LastLoadedString = NULL;
	IsLoaded = 0;
}

// FUNCTION: GAMEMD 0x00734E30
int __fastcall Is_Narrow_Text(wchar_t const * text)
{
	while (*text) {
		if (*text++ > 0xFF) {
			return 0;
		}
	}
	return 1;
}

// FUNCTION: GAMEMD 0x00734E60
wchar_t const * StringTable::LoadString(char const * label, char ** extra, char const * file, int line)
{
	if (extra) {
		*extra = NULL;
	}
	if (!Labels) {
		return L"***FATAL*** String Manager failed to initilaized properly";
	}
	CSFLabel * found = (CSFLabel *)bsearch(label, Labels, LabelCount, sizeof(CSFLabel), (int (__cdecl *)(const void *, const void *))stricmp);
	if (found) {
		if (extra) {
			*extra = ExtraValues[found->FirstValueIndex];
		}
		return Values[found->FirstValueIndex];
	}
	CSFString * string = new CSFString;
	swprintf(string->Text, L"MISSING:\'%hs\'", label, file, line);
	DebugString("***NO_STRING*** '%s' -> file:%s line:%d\n", label, file, line);
	string->PreviousEntry = LastLoadedString;
	LastLoadedString = string;
	return string->Text;
}

// FUNCTION: GAMEMD 0x00734F20
int Is_Language_English(void)
{
	char const * letter = Languages[StringTable::Language].Letter;
	if (!letter) {
		return 1;
	}
	return stricmp(letter, "e") == 0;
}

// FUNCTION: GAMEMD 0x00734F50
void __fastcall Set_Jabber_Option(int value)
{
	if (JabberOption != value) {
		StringTable::Unload();
		JabberOption = value;
		StringTable::LoadFile(StringTable::FileName);
	}
}

// FUNCTION: GAMEMD 0x00734F80
void __fastcall Set_Str_Option(int value)
{
	if (StrOption != value) {
		StringTable::Unload();
		StrOption = value;
		StringTable::LoadFile(StringTable::FileName);
	}
}

// FUNCTION: GAMEMD 0x00734FB0
int Get_Jabber_Option(void)
{
	return JabberOption;
}

// FUNCTION: GAMEMD 0x00734FC0
int Get_Str_Option(void)
{
	return StrOption;
}

// FUNCTION: GAMEMD 0x00734FD0
int Is_String_Table_Loaded(void)
{
	return StringTable::IsLoaded;
}

// FUNCTION: GAMEMD 0x00734FE0
int __fastcall Wide_Message_Box(HWND window, wchar_t const * text, wchar_t const * caption, UINT type)
{
	char text_buffer[0x1400];
	char caption_buffer[0x800];
	WideCharToMultiByte(CP_ACP, 0, text, -1, text_buffer, sizeof(text_buffer), NULL, NULL);
	WideCharToMultiByte(CP_ACP, 0, caption, -1, caption_buffer, sizeof(caption_buffer), NULL, NULL);
	return MessageBoxA(window, text_buffer, caption_buffer, type);
}

// FUNCTION: GAMEMD 0x00735060
void __fastcall Char_To_Wide(wchar_t * dest, char const * src, int max)
{
	while (*src && max) {
		*dest++ = (unsigned char)*src++;
		if (max != -1) {
			max--;
		}
	}
	*dest = 0;
}

// FUNCTION: GAMEMD 0x00735090
void __fastcall WideToCharString(char * dest, wchar_t const * src, int max)
{
	while (*src && max) {
		*dest++ = (char)*src++;
		if (max != -1) {
			max--;
		}
	}
	*dest = 0;
}

char WideToNarrowTextBuffers[8][0x400];
wchar_t NarrowToWideTextBuffers[8][0x400];
int NarrowIndex = 0;
int WideIndex = 0;

// FUNCTION: GAMEMD 0x007350C0
char * __fastcall Wide_To_Narrow(wchar_t const * text)
{
	if (!text) {
		return NULL;
	}
	char * buffer = WideToNarrowTextBuffers[NarrowIndex];
	WideToCharString(buffer, text, sizeof(WideToNarrowTextBuffers[0]));
	buffer[sizeof(WideToNarrowTextBuffers[0]) - 1] = 0;
	NarrowIndex = (NarrowIndex + 1) & (ARRAY_SIZE(WideToNarrowTextBuffers) - 1);
	return buffer;
}

// FUNCTION: GAMEMD 0x00735120
wchar_t * __fastcall Narrow_To_Wide(char const * text)
{
	if (!text) {
		return NULL;
	}
	wchar_t * buffer = NarrowToWideTextBuffers[WideIndex];
	Char_To_Wide(buffer, text, ARRAY_SIZE(NarrowToWideTextBuffers[0]));
	buffer[ARRAY_SIZE(NarrowToWideTextBuffers[0]) - 1] = 0;
	WideIndex = (WideIndex + 1) & (ARRAY_SIZE(NarrowToWideTextBuffers) - 1);
	return buffer;
}

CSFLanguages StringTable::Language = CSF_UNKNOWN;
