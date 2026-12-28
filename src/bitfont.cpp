// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include <windows.h>
#include "bitfont.h"
#include "ccfile.h"
#include "surface.h"
#include "rgb.h"
#include <stdlib.h>
#include <string.h>

static inline void Reset_Defaults(BitFont * font)
{
	font->InternalPTR = NULL;
	font->Color = 0x7FFF;
	font->ShadowColor = 0x3555;
	font->TabWidth = 0x40;
	font->IsBold = true;
	font->IsClipped = true;
	font->Stride = 1;
	font->LineHeight = 1;
	font->TabOrigin = 0;
	font->pGraphBuffer = NULL;
	font->MissingChar = NULL;
	SetRect((RECT *)&font->Bounds, 0, 0, 0, 0);
	font->Spacing = 1;
}

// SYNTHETIC: GAMEMD 0x00433860 SYMBOL
// _$E8

// FUNCTION: GAMEMD 0x00433880
BitFont::BitFont(char const * filename)
{
	Reset_Defaults(this);
	InternalPTR = LoadInternalData(filename);
	if (InternalPTR) {
		Stride = InternalPTR->Stride;
		LineHeight = InternalPTR->Lines;
		Make_Missing_Char();
	} else {
		Reset_Defaults(this);
	}
}

// FUNCTION: GAMEMD 0x00433940
BitFont::~BitFont(void)
{
	if (MissingChar) free(MissingChar);
	if (InternalPTR) InternalPTR->Destroy();
}

struct FontShortHeaderType {
	int Magic;
	int FontWidth;
	int Stride;
	int FontHeight;
	int Lines;
	int Count;
	int SymbolDataSize;
};

struct FontRangeType {
	unsigned short Symbol;
	unsigned short Reserved;
	int First;
	int Last;
};

struct FontFileHeaderType {
	int Magic;
	int FontWidth;
	int Stride;
	int FontHeight;
	int Lines;
	int RangeCount;
	int SymbolDataSize;
	int RangeOffset;
	int BitmapOffset;
};

// FUNCTION: GAMEMD 0x00433990
BitFont::InternalData * BitFont::LoadInternalData(char const * filename)
{
	InternalData * data = NULL;
	FontShortHeaderType header;
	CCFileClass * file = new CCFileClass(filename);
	if (file != NULL) {
		if (file->Is_Available() && file->Open(FileClass::READ)) {
			data = new InternalData;
			if (data != NULL) {
				bool loaded = false;
				memset(data, 0, sizeof(InternalData));
				data->SymbolTable =
					(unsigned short *)operator new(0x10000 * sizeof(unsigned short));
				if (data->SymbolTable != NULL) {
					memset(data->SymbolTable, 0, 0x10000 * sizeof(unsigned short));
					if (file->Read(&header, sizeof(header)) == sizeof(header)) {
						bool valid = false;
						if (header.Magic == mmioFOURCC('f', 'o', 'n', 'T')) {
							data->FontHeight = header.FontHeight;
							data->Lines = header.Lines;
							data->Stride = header.Stride;
							data->FontWidth = header.FontWidth;
							data->SymbolDataSize = header.SymbolDataSize;
							data->Count = header.Count;
							if (file->Read(data->SymbolTable,
										   0x10000 * sizeof(unsigned short))
								== 0x10000 * sizeof(unsigned short)) {
								valid = true;
							}
						} else if (header.Magic == mmioFOURCC('F', 'o', 'N', 't')) {
							file->Seek(0, SEEK_SET);
							FontFileHeaderType fileheader;
							if (file->Read(&fileheader, sizeof(fileheader))
								== sizeof(fileheader)) {
								data->FontHeight = fileheader.FontHeight;
								data->Lines = fileheader.Lines;
								data->Stride = fileheader.Stride;
								data->FontWidth = fileheader.FontWidth;
								data->SymbolDataSize = fileheader.SymbolDataSize;
								FontRangeType * ranges = (FontRangeType *)malloc(
									fileheader.RangeCount * sizeof(FontRangeType));
								if (ranges != NULL) {
									file->Seek(fileheader.RangeOffset, SEEK_SET);
									if (file->Read(ranges,
												   fileheader.RangeCount * sizeof(FontRangeType))
										== fileheader.RangeCount * sizeof(FontRangeType)) {
										data->Count = 0;
										for (unsigned index = 0;
											 index < (unsigned)fileheader.RangeCount;
											 index++) {
											unsigned short symbol = ranges[index].Symbol;
											for (int character = ranges[index].First;
												 character <= ranges[index].Last;
												 character++, symbol++) {
												data->SymbolTable[character] = symbol + 1;
												data->Count++;
											}
										}
										free(ranges);
										file->Seek(fileheader.BitmapOffset, SEEK_SET);
										valid = true;
									}
								}
							}
						}
						if (valid) {
							int size = data->Count * data->SymbolDataSize;
							data->ValidSymbolCount = 0;
							for (int character = 0; character < 0x10000; character++) {
								if (data->SymbolTable[character]) {
									data->ValidSymbolCount++;
								}
							}
							data->Bitmaps = (char *)operator new(size);
							if (data->Bitmaps != NULL
								&& file->Read(data->Bitmaps, size) == size) {
								loaded = true;
							}
						}
					}
				}
				if (!loaded) {
					if (data->SymbolTable) {
						delete data->SymbolTable;
					}
					if (data->Bitmaps) {
						delete data->Bitmaps;
					}
					delete data;
					data = NULL;
				}
			}
		}
		delete file;
	}
	return data;
}

// FUNCTION: GAMEMD 0x00433C00
void BitFont::InternalData::Destroy(void)
{
	if (SymbolTable) delete SymbolTable;
	if (Bitmaps) delete Bitmaps;
	delete this;
}

// FUNCTION: GAMEMD 0x00433C30
bool BitFont::Load(char const * filename)
{
	InternalPTR = LoadInternalData(filename);
	if (InternalPTR) {
		Stride = InternalPTR->Stride;
		LineHeight = InternalPTR->Lines;
		Make_Missing_Char();
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00433C70
unsigned short BitFont::SetColor(unsigned short color)
{
	unsigned short old = Color;
	Color = color;
	return old;
}

// FUNCTION: GAMEMD 0x00433C80
unsigned short BitFont::SetShadowColor(unsigned short color)
{
	ShadowColor = color;
	return Color;
}

// FUNCTION: GAMEMD 0x00433C90
bool BitFont::SetClipMode(bool clipped)
{
	bool old = IsClipped;
	IsClipped = clipped;
	return old;
}

// FUNCTION: GAMEMD 0x00433CA0
void BitFont::SetBounds(LTRBStruct * bounds)
{
	if (bounds) {
		Bounds.Left = bounds->Left;
		Bounds.Top = bounds->Top;
		Bounds.Right = bounds->Right;
		Bounds.Bottom = bounds->Bottom;
	} else {
		Bounds.Bottom = 0;
		Bounds.Right = 0;
		Bounds.Top = 0;
		Bounds.Left = 0;
	}
}

// FUNCTION: GAMEMD 0x00433CE0
bool BitFont::Set_Bold(bool flag)
{
	bool old = IsBold;
	IsBold = flag;
	return old;
}

// FUNCTION: GAMEMD 0x00433CF0
bool BitFont::GetTextDimension(wchar_t const * text, int * width, int * height, int maxwidth)
{
	int break_width = 0;
	if (!InternalPTR || !text) {
		if (height) *height = 0;
		if (width) *width = 0;
		return false;
	}
	int max_line_width = 0;
	int line_width = 0;
	int line_height = LineHeight;
	int total_height = line_height;
	int count = 0;
	wchar_t const * break_text = NULL;
	unsigned short previous = 0;
	unsigned short ch = *text++;
	while (ch) {
		switch (ch) {
		case '\n':
		case '\r':
			if (previous != '\r') {
				line_width = 0;
				count = 0;
				total_height += line_height;
			}
			break;
		case '\t':
			line_width += TabWidth;
			line_width -= line_width % TabWidth;
			break;
		case ' ':
			break_text = text;
			break_width = max_line_width;
		default: {
			unsigned char * bitmap = GetCharacterBitmap(ch);
			if (!bitmap) bitmap = (unsigned char *)MissingChar;
			if (bitmap) {
				int char_width = *bitmap;
				++count;
				line_width += char_width + Spacing;
				if (maxwidth && line_width > maxwidth) {
					if (break_text) {
						if (count > 1) {
							text = break_text;
							max_line_width = break_width;
						}
					} else {
						if (count > 1) {
							line_width -= char_width + Spacing;
							--text;
						}
						if (line_width > max_line_width) max_line_width = line_width;
					}
					line_width = 0;
					count = 0;
					break_text = NULL;
					total_height += line_height;
				} else if (line_width > max_line_width) max_line_width = line_width;
			}
			break;
		}
		}
		previous = ch;
		ch = *text++;
	}
	if (width) *width = max_line_width;
	if (height) *height = total_height;
	return true;
}

// FUNCTION: GAMEMD 0x00433ED0
int BitFont::String_Pixel_Width(wchar_t const * text, int maxwidth)
{
	GetTextDimension(text, &maxwidth, NULL, maxwidth);
	return maxwidth;
}

// FUNCTION: GAMEMD 0x00433EF0
int BitFont::Bold_String_Pixel_Width(wchar_t const * text, int maxwidth)
{
	if (IsBold) {
		Spacing = 2;
		GetTextDimension(text, &maxwidth, NULL, maxwidth);
		Spacing = 1;
	} else {
		GetTextDimension(text, &maxwidth, NULL, maxwidth);
	}
	return maxwidth;
}

// FUNCTION: GAMEMD 0x00433F50
int BitFont::Chars_In_Width(wchar_t const * text, int maxwidth, int maxchars, int wrap)
{
	int width = 0;
	int count = 0;
	if (!InternalPTR || !text) return 0;
	{
		unsigned short ch = *text;
		while (ch) {
			switch (ch) {
				case '\t':
					width += TabWidth;
					width -= width % TabWidth;
					break;
				case '\n':
				case '\r':
					break;
				default: {
					unsigned char * bitmap = GetCharacterBitmap(ch);
					if (!bitmap) bitmap = (unsigned char *)MissingChar;
					if (bitmap) width += *bitmap + Spacing;
					break;
				}
			}
			++count;
			if (width > maxwidth) {
				--count;
				if (wrap && ch > ' ') {
					--text;
					int split = count;
					while (split && *text > ' ') {
						--split;
						--text;
					}
					if (split) count = split;
				}
				break;
			}
			if (maxchars && count == maxchars) break;
			if (wrap && (ch == '\r' || ch == '\n')) break;
			ch = *++text;
		}
	}
	return count;
}

// FUNCTION: GAMEMD 0x004340A0
bool BitFont::Bold_Text_Dimensions(wchar_t const * text, int * width, int * height, int maxwidth)
{
	if (IsBold) {
		Spacing = 2;
		bool r = GetTextDimension(text, width, height, maxwidth);
		Spacing = 1;
		return r;
	}
	return GetTextDimension(text, width, height, maxwidth);
}

// FUNCTION: GAMEMD 0x00434100
int BitFont::Set_Tab_Width(int x)
{
	int old = TabWidth;
	TabWidth = x;
	return old;
}

// FUNCTION: GAMEMD 0x00434110
void BitFont::Set_Tab_Origin(int x)
{
	TabOrigin = x;
}

#define BLIT_CLIPPED(mask) \
	if (cx >= clipL && cx <= clipR && (bits & (mask))) *d = color; \
	d++; cx++; w--;

#define BLIT_PLAIN(mask) \
	if (bits & (mask)) *d = color; \
	d++; w--;

// FUNCTION: GAMEMD 0x00434120
int BitFont::Blit(unsigned short ch, int x, int y, int override_color)
{
	if (ch == '\t') {
		x += TabWidth;
		return x - (x - TabOrigin) % TabWidth;
	}
	unsigned short color = Color;
	if (override_color != -1) color = override_color;
	unsigned char * glyph = GetCharacterBitmap(ch);
	if (!glyph) {
		glyph = (unsigned char *)Missing_Char(&color);
		if (!glyph) return x;
	}
	if (!pGraphBuffer) return x;
	unsigned char * data = glyph + 1;
	int width = *glyph;
	int height = InternalPTR->FontHeight;
	if (IsClipped) {
		LTRBStruct rect;
		LTRBStruct clipped;
		SetRect((RECT *)&rect, x, y, x + width - 1, y + height - 1);
		if (!Clip_Rect(&clipped, &rect, &Bounds)) return Spacing + width + x;
		if (rect.Left < clipped.Left || rect.Right > clipped.Right || rect.Top < clipped.Top || rect.Bottom > clipped.Bottom) {
			int skip = clipped.Top - rect.Top;
			int rows = clipped.Bottom - clipped.Top + 1;
			y += skip;
			data += Stride * skip;
			short * line = pGraphBuffer + (PitchDiv2 * y + x);
			int clipL = clipped.Left;
			int clipR = clipped.Right;
			while (rows--) {
				int w = width;
				int cx = x;
				short * d = line;
				unsigned char * p = data;
				do {
					unsigned char bits = *p++;
					if (bits == 0) {
						d += 8;
						w -= 8;
						cx += 8;
						continue;
					}
					BLIT_CLIPPED(0x80) if (w <= 0) break;
					BLIT_CLIPPED(0x40) if (w <= 0) break;
					BLIT_CLIPPED(0x20) if (w <= 0) break;
					BLIT_CLIPPED(0x10) if (w <= 0) break;
					BLIT_CLIPPED(8) if (w <= 0) break;
					BLIT_CLIPPED(4) if (w <= 0) break;
					BLIT_CLIPPED(2) if (w <= 0) break;
					BLIT_CLIPPED(1)
				} while (w > 0);
				data += Stride;
				line += PitchDiv2;
				y++;
			}
			return Spacing + width + x;
		}
	}
	short * line = pGraphBuffer + (PitchDiv2 * y + x);
	while (height--) {
		int w = width;
		unsigned char * p = data;
		short * d = line;
		do {
			unsigned char bits = *p++;
			if (bits == 0) {
				d += 8;
				w -= 8;
				continue;
			}
			BLIT_PLAIN(0x80) if (w <= 0) break;
			BLIT_PLAIN(0x40) if (w <= 0) break;
			BLIT_PLAIN(0x20) if (w <= 0) break;
			BLIT_PLAIN(0x10) if (w <= 0) break;
			BLIT_PLAIN(8) if (w <= 0) break;
			BLIT_PLAIN(4) if (w <= 0) break;
			BLIT_PLAIN(2) if (w <= 0) break;
			BLIT_PLAIN(1)
		} while (w > 0);
		data += Stride;
		line += PitchDiv2;
	}
	return Spacing + width + x;
}


#include "dsurface.h"

extern RGBClass WhiteColor;

// FUNCTION: GAMEMD 0x00434500
int BitFont::Draw_String(wchar_t const * text, int x, int y, int length, int reveal)
{
	int count = 0;
	unsigned short ch = *text++;
	unsigned short saved = Color;
	if (ch) {
		int t = reveal - 1;
		int ratio = (9 - reveal) * 31;
		while (ch) {
			if (reveal) {
				if (count >= reveal) {
					Color = saved;
					int width;
					GetTextDimension(text, &width, NULL, 0);
					return x + width;
				}
				if (t < 8) {
					unsigned char r = (saved >> DSurface::RedRight) << DSurface::RedLeft;
					unsigned char b = (saved >> DSurface::BlueRight) << DSurface::BlueLeft;
					unsigned char g = (saved >> DSurface::GreenRight) << DSurface::GreenLeft;
					RGBClass c = RGBClass(r, g, b);
					c.Adjust(ratio, WhiteColor);
					Color = (unsigned short)(((c.Get_Green() >> DSurface::GreenLeft) << DSurface::GreenRight)
						| ((c.Get_Blue() >> DSurface::BlueLeft) << DSurface::BlueRight)
						| ((c.Get_Red() >> DSurface::RedLeft) << DSurface::RedRight));
				}
				count++;
				ratio += 31;
				t--;
			}
			if (ch != '\r' && ch != '\n') {
				x = Blit(ch, x, y, -1);
			}
			if (length && --length == 0) break;
			ch = *text++;
		}
	}
	Color = saved;
	return x;
}

// FUNCTION: GAMEMD 0x004346C0
unsigned char * BitFont::GetCharacterBitmap(wchar_t ch)
{
	unsigned char * result = NULL;
	InternalData * data = InternalPTR;
	if (data) {
		int index = data->SymbolTable[ch];
		if (index) {
			result = (unsigned char *)(data->SymbolDataSize * (index - 1) + data->Bitmaps);
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x00434700
void BitFont::Make_Missing_Char(void)
{
	MissingChar = malloc(InternalPTR->FontHeight * InternalPTR->Stride + 2);
	if (InternalPTR) {
		unsigned char * src = GetCharacterBitmap('X');
		if (src) {
			*(unsigned char *)MissingChar = *src++;
			unsigned char * dst = (unsigned char *)MissingChar + 1;
			for (unsigned y = 0; y < (unsigned)InternalPTR->FontHeight; y++) {
				for (unsigned x = 0; x < (unsigned)InternalPTR->Stride; x++) {
					*dst++ = ~*src++;
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x00434790
void * BitFont::Missing_Char(unsigned short * color)
{
	if (color) *color ^= 0x5555;
	return MissingChar;
}

// FUNCTION: GAMEMD 0x004347B0
void BitFont::Widen_Space(void)
{
	if (InternalPTR) {
		LineHeight++;
		unsigned char * p = NULL;
		int index = InternalPTR->SymbolTable[' '];
		if (index) p = (unsigned char *)(InternalPTR->SymbolDataSize * (index - 1) + InternalPTR->Bitmaps);
		(*p)++;
	}
}

// FUNCTION: GAMEMD 0x004347E0
void BitFont::Set_Wide_Space(void)
{
	if (InternalPTR) {
		LineHeight++;
		unsigned char * space = NULL;
		int index = InternalPTR->SymbolTable[' '];
		if (index) space = (unsigned char *)(InternalPTR->SymbolDataSize * (index - 1) + InternalPTR->Bitmaps);
		unsigned char * dest = NULL;
		index = InternalPTR->SymbolTable[0x3000];
		if (index) dest = (unsigned char *)(InternalPTR->SymbolDataSize * (index - 1) + InternalPTR->Bitmaps);
		if (dest) {
			if (space) *dest = *space << 1;
			else *dest = (unsigned char)InternalPTR->FontWidth;
		}
	}
}

// FUNCTION: GAMEMD 0x00434840
bool BitFont::Clip_Rect(LTRBStruct * out, LTRBStruct * rect, LTRBStruct * bounds)
{
	if (rect->Top > bounds->Bottom || bounds->Top > rect->Bottom || rect->Left > bounds->Right || bounds->Left > rect->Right) {
		out->Left = 0;
		out->Top = 0;
		out->Right = -1;
		out->Bottom = -1;
		return false;
	}
	*out = *rect;
	if (out->Top < bounds->Top) out->Top = bounds->Top;
	if (out->Left < bounds->Left) out->Left = bounds->Left;
	if (out->Bottom > bounds->Bottom) out->Bottom = bounds->Bottom;
	if (out->Right > bounds->Right) out->Right = bounds->Right;
	return true;
}

// FUNCTION: GAMEMD 0x004348F0
void BitFont::Lock(Surface * surface)
{
	pGraphBuffer = (short *)surface->Lock(Point2D(0, 0));
	PitchDiv2 = (unsigned)surface->Stride() >> 1;
	LTRBStruct area;
	area.Left = 0;
	area.Top = 0;
	area.Right = surface->Get_Width() - 1;
	area.Bottom = surface->Get_Height() - 1;
	if (!(Bounds.Right | Bounds.Bottom | Bounds.Top | Bounds.Left)) {
		Bounds.Left = area.Left;
		Bounds.Top = area.Top;
		Bounds.Right = area.Right;
		Bounds.Bottom = area.Bottom;
	} else {
		Clip_Rect(&Bounds, &Bounds, &area);
	}
}

// FUNCTION: GAMEMD 0x00434990
void BitFont::UnLock(Surface * surface)
{
	surface->Unlock();
	pGraphBuffer = NULL;
	PitchDiv2 = 0;
}

// FUNCTION: GAMEMD 0x004349B0
int BitFont::Char_Pixel_Width(wchar_t ch)
{
	InternalData * data = InternalPTR;
	if (data) {
		int index = data->SymbolTable[ch];
		if (index) {
			unsigned char * bitmap = (unsigned char *)(data->SymbolDataSize * (index - 1) + data->Bitmaps);
			if (bitmap) return *bitmap;
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x004349F0
void BitFont::Init(void)
{
	InternalPTR = NULL;
	TabOrigin = 0;
	pGraphBuffer = NULL;
	MissingChar = NULL;
	Color = 0x7FFF;
	ShadowColor = 0x3555;
	TabWidth = 0x40;
	IsBold = true;
	IsClipped = true;
	Stride = 1;
	LineHeight = 1;
	SetRect((RECT *)&Bounds, 0, 0, 0, 0);
	Spacing = 1;
}

BitText * BitText::Instance;

// SYNTHETIC: GAMEMD 0x00434A40
// ??_GBitFont@@UAEPAXI@Z
