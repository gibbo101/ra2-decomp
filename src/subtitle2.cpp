// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "subparse.h"
#include "subtitle.h"
#include "straw.h"
#include "vector.h"
#include <cstddef>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "dbgprint.h"
wchar_t * __fastcall wcstrim(wchar_t * buffer);
void __stdcall Dispatch_Variable(wchar_t const * name, wchar_t * value, SubTitle * subtitle);

void __fastcall Parse_Position(wchar_t * value, SubTitle * subtitle);
void __fastcall Parse_Color(wchar_t * value, SubTitle * subtitle);
void __fastcall Parse_Text(wchar_t * value, SubTitle * subtitle);
void __fastcall Parse_Time(wchar_t * value, SubTitle * subtitle);
void __fastcall Parse_Duration(wchar_t * value, SubTitle * subtitle);

struct SubtitleVariable
{
	wchar_t const * Name;
	void (__fastcall * Handler)(wchar_t *, SubTitle *);
};

SubtitleVariable SubtitleVariables[] = {
	{ L"Time", Parse_Time },
	{ L"Duration", Parse_Duration },
	{ L"Position", Parse_Position },
	{ L"Color", Parse_Color },
	{ L"Text", Parse_Text },
	{ NULL, NULL },
};

// FUNCTION: GAMEMD 0x006C9EC0
SubTitleParserClass::SubTitleParserClass(Straw & input)
	:
	mInput(input),
	mLineNumber(0)
{
	wchar_t bom = 0;
	mInput.Get(&bom, sizeof(wchar_t));
	if (bom != 0xFEFF) {
		DebugString("Error: Subtitle control file is not unicode!\n");
	}
}

// FUNCTION: GAMEMD 0x006C9F00
SubTitleParserClass::~SubTitleParserClass(void)
{
}

// FUNCTION: GAMEMD 0x006C9F10
DynamicVectorClass<SubTitle *> * SubTitleParserClass::Get_Sub_Titles(char const * moviename)
{
	DynamicVectorClass<SubTitle *> * subtitles = NULL;

	if (Find_Movie_Entry(moviename) == true) {
		subtitles = new DynamicVectorClass<SubTitle *>;

		if (subtitles != NULL) {
			for (;;) {
				wchar_t * string = Get_Next_Line();

				if (string != NULL && wcslen(string) > 0) {
					if (string[0] == L'<' && string[wcslen(string) - 1] == L'>') {
						string++;
						string[wcslen(string) - 1] = 0;
						wcstrim(string);

						if (wcslen(string) == 0) {
							continue;
						}

						SubTitle * subtitle = new SubTitle();

						if (subtitle == NULL) {
							DebugString("***** Failed to create SubTitle!\n");
							break;
						}

						if (Parse_Sub_Title(string, subtitle) == true) {
							subtitles->Add(subtitle);
						} else {
							delete subtitle;
						}

						continue;
					}

					if (wcsnicmp(string, L"EndMovie", wcslen(L"EndMovie")) == 0) {
						break;
					}
				}
			}

			if (subtitles->Count() == 0) {
				delete subtitles;
				subtitles = NULL;
			}
		}
	}

	return subtitles;
}

// FUNCTION: GAMEMD 0x006CA1E0
bool SubTitleParserClass::Find_Movie_Entry(char const * moviename)
{
	wchar_t movie[32];
	mbstowcs(movie, moviename, ARRAY_SIZE(movie));
	wchar_t * line;
	while ((line = Get_Next_Line()) != NULL) {
		if (wcsnicmp(line, L"BeginMovie", wcslen(L"BeginMovie")) == 0) {
			wchar_t * name = wcschr(line, L' ');
			if (name) {
				wcstrim(name);
				if (wcsicmp(name, movie) == 0) {
					DebugString("Found movie entry %s\n", moviename);
					return true;
				}
			}
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x006CA310
bool SubTitleParserClass::Parse_Sub_Title(wchar_t * string, SubTitle * subtitle)
{
	for (;;) {
		wchar_t * separator = wcschr(string, L'=');

		if (separator == NULL) {
			DebugString("Error on line %d: syntax error\n", mLineNumber);
			return false;
		}

		*separator++ = 0;

		wchar_t * token = string;
		wcstrim(token);

		wchar_t * param = separator;
		wcstrim(param);

		if (param[0] == L'"') {
			param++;
			separator = wcschr(param, L'"');

			if (separator == NULL) {
				DebugString("Error on line %d: mismatched quotes\n", mLineNumber);
				return false;
			}

			*separator++ = 0;
			wcstrim(separator);

			if (*separator == L',') {
				separator++;
			}
			string = separator;
		} else {
			separator = wcspbrk(param, L", ");

			if (separator != NULL) {
				*separator++ = 0;
				string = separator;
			} else {
				string = L"";
			}
		}

		if (wcslen(token) == 0) {
			DebugString("Error on line %d: missing token\n", mLineNumber);
			return false;
		}

		Dispatch_Variable(token, param, subtitle);

		wcstrim(string);

		if (wcslen(string) == 0) {
			break;
		}
	}

	return true;
}

// FUNCTION: GAMEMD 0x006CA4A0
void __stdcall Dispatch_Variable(wchar_t const * name, wchar_t * value, SubTitle * subtitle)
{
	if (name != NULL && SubtitleVariables[0].Name != NULL) {
		SubtitleVariable * var = SubtitleVariables;
		SubtitleVariable * entry = var;
		while (entry->Name != NULL) {
			if (wcsicmp(var->Name, name) == 0) {
				var->Handler(value, subtitle);
				break;
			}
			entry++;
			var = entry;
		}
	}
}

// FUNCTION: GAMEMD 0x006CA940
inline bool __fastcall Read_Wide_Line(Straw * straw, wchar_t * buffer, int length)
{
	buffer[0] = 0;
	bool eof = false;
	int count = 0;

	while (count < length) {
		wchar_t c;
		if (straw->Get(&c, sizeof(c)) != sizeof(c)) {
			eof = true;
			break;
		}
		if (c == '\n') {
			break;
		}
		if (c != '\r') {
			buffer[count++] = c;
		}
	}
	buffer[count] = 0;
	return eof;
}

// FUNCTION: GAMEMD 0x006CA4F0
wchar_t * SubTitleParserClass::Get_Next_Line(void)
{
	bool eof = false;
	while (!eof) {
		eof = Read_Wide_Line(&mInput, mBuffer, ARRAY_SIZE(mBuffer));
		++mLineNumber;
		wchar_t * line = wcstrim(mBuffer);
		if (wcslen(line) > 0 && *line != L';') return line;
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x006CA5A0
unsigned long __fastcall Decode_Time_String(wchar_t * text)
{
	wchar_t buf[0xc];
	wchar_t * colon;

	wcsncpy(buf, text, ARRAY_SIZE(buf));
	buf[ARRAY_SIZE(buf) - 1] = 0;

	colon = wcschr(buf, L':');
	*colon = 0;
	unsigned long hours = wcstoul(buf, NULL, 10);

	wchar_t * minutes = colon + 1;
	colon = wcschr(minutes, L':');
	*colon = 0;
	unsigned long mins = wcstoul(minutes, NULL, 10);

	wchar_t * seconds = colon + 1;
	colon = wcschr(seconds, L':');
	*colon = 0;
	unsigned long secs = wcstoul(seconds, NULL, 10);

	wchar_t * frames = colon + 1;
	unsigned long hundredths = wcstoul(frames, NULL, 10);

	return (((hours * 60 + mins) * 60 + secs) * 60) + (hundredths * 60) / 100;
}

// FUNCTION: GAMEMD 0x006CA670
void __fastcall Parse_Time(wchar_t * value, SubTitle * subtitle)
{
	subtitle->Set_Display_Time(Decode_Time_String(value));
}

// FUNCTION: GAMEMD 0x006CA680
void __fastcall Parse_Duration(wchar_t * value, SubTitle * subtitle)
{
	unsigned long duration = Decode_Time_String(value);
	if (duration > 0) {
		subtitle->Set_Display_Duration(duration);
	}
}

struct SubtitleAlignment
{
	wchar_t const * Name;
	int Value;
};

SubtitleAlignment SubtitleAlignments[] = {
	{ L"Left", SubTitle::Left },
	{ L"Right", SubTitle::Right },
	{ L"Center", SubTitle::Center },
	{ NULL, SubTitle::Center },
};

// FUNCTION: GAMEMD 0x006CA6A0
void __fastcall Parse_Position(wchar_t * value, SubTitle * subtitle)
{
	wchar_t * colon = wcschr(value, L':');
	if (colon != NULL) {
		*colon = 0;
		subtitle->Set_Line_Position(wcstol(value, NULL, 0));
		value = colon + 1;
	}

	int alignment = SubTitle::Center;
	for (int i = 0; SubtitleAlignments[i].Name != NULL; i++) {
		if (wcsicmp(value, SubtitleAlignments[i].Name) == 0) {
			alignment = SubtitleAlignments[i].Value;
			break;
		}
	}
	subtitle->Set_Alignment((SubTitle::Alignment)alignment);
}

// FUNCTION: GAMEMD 0x006CA730
void __fastcall Parse_Color(wchar_t * value, SubTitle * subtitle)
{
	wchar_t * colon = wcschr(value, L':');
	*colon = 0;
	unsigned char red = (unsigned char)wcstoul(value, NULL, 10);

	wchar_t * next = colon + 1;
	colon = wcschr(next, L':');
	*colon = 0;
	unsigned char green = (unsigned char)wcstoul(next, NULL, 10);

	unsigned char blue = (unsigned char)wcstoul(colon + 1, NULL, 10);

	subtitle->Set_RGB_Color(red, green, blue);
}

// FUNCTION: GAMEMD 0x006CA7B0
void __fastcall Parse_Text(wchar_t * value, SubTitle * subtitle)
{
	subtitle->Set_Caption(value);
}

// TEMPLATE: GAMEMD 0x006CA7C0
// ?Clear@?$DynamicVectorClass@PAVSubTitle@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x006CA7F0
// ?ID@?$DynamicVectorClass@PAVSubTitle@@@@UAEHPBQAVSubTitle@@@Z
// TEMPLATE: GAMEMD 0x006CA810
// ?GetItem@?$VectorClass@PAVSubTitle@@@@UBEPAVSubTitle@@H@Z

// TEMPLATE: GAMEMD 0x006CA820
// ??8?$VectorClass@PAVSubTitle@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x006CA860
// ?Resize@?$DynamicVectorClass@PAVSubTitle@@@@UAE_NHPBQAVSubTitle@@@Z
// TEMPLATE: GAMEMD 0x006CA910
// ?ID@?$DynamicVectorClass@PAVSubTitle@@@@UAEHABQAVSubTitle@@@Z

// SYNTHETIC: GAMEMD 0x006CA9C0
// ??_G?$DynamicVectorClass@PAVSubTitle@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x006CAA10
// ?Resize@?$VectorClass@PAVSubTitle@@@@UAE_NHPBQAVSubTitle@@@Z
// TEMPLATE: GAMEMD 0x006CAAC0
// ?Clear@?$VectorClass@PAVSubTitle@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x006CAAF0
// ?ID@?$VectorClass@PAVSubTitle@@@@UAEHABQAVSubTitle@@@Z
// TEMPLATE: GAMEMD 0x006CAB30
// ?ID@?$VectorClass@PAVSubTitle@@@@UAEHPBQAVSubTitle@@@Z
// SYNTHETIC: GAMEMD 0x006CAB50
// ??_G?$VectorClass@PAVSubTitle@@@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x006CABA0
// ??0?$VectorClass@PAVSubTitle@@@@QAE@HPBQAVSubTitle@@@Z
