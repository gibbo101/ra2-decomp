// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "rect.h"
#include "dsurface.h"
#include "bitfont.h"
#include "rgb.h"

extern RGBClass WhiteColor;

inline RGBClass Int_To_RGB(int color)
{
	return RGBClass(
		(unsigned char)((unsigned short)color >> DSurface::RedRight) << DSurface::RedLeft,
		(unsigned char)((unsigned short)color >> DSurface::GreenRight) << DSurface::GreenLeft,
		(unsigned char)((unsigned short)color >> DSurface::BlueRight) << DSurface::BlueLeft);
}

inline int Align_Offset(int w, int width, int flags)
{
	int offset = 0;
	if (w > width) {
		if (flags & DT_CENTER) {
			offset = (w - width) / 2;
		} else if (flags & DT_RIGHT) {
			offset = w - width;
		}
	}
	return offset;
}

inline bool Draw_Line(BitFont * font, wchar_t const * & start, wchar_t const * end, int x, int y, int w, int width, int flags, int & index, int & xpos, int color, int count, int fade)
{
	xpos = x + Align_Offset(w, width, flags);
	while (start < end) {
		index++;
		int c = color;
		if (count) {
			if (index >= count) {
				c = -1;
			} else {
				int remain = count - index - 1;
				if (remain < fade) {
					RGBClass rgb = Int_To_RGB(color);
					rgb.Adjust((255 / fade) * (fade - remain), WhiteColor);
					c = DSurface::Build_Hicolor_Pixel(rgb);
				}
			}
		}
		if (c == -1) {
			return false;
		}
		xpos = font->Blit(*start++, xpos, y, c);
	}
	return true;
}

void Create_Font(void);
void Destroy_Font(void);
void __stdcall Release_Font(BitFont * font);

// SYNTHETIC: GAMEMD 0x00434AB0 SYMBOL
// _$E2

// FUNCTION: GAMEMD 0x00434AD0
BitText::BitText(void)
{
	Create_Font();
}

// FUNCTION: GAMEMD 0x00434B10
BitText::~BitText(void)
{
	Destroy_Font();
}

// FUNCTION: GAMEMD 0x00434B40
int BitText::PrintChar(BitFont * font, Surface * surface, unsigned short ch, int x, int y)
{
	int result = x;
	if (font) {
		font->Lock(surface);
		font->Set_Tab_Origin(x);
		result = font->Blit(ch, x, y, -1);
		font->UnLock(surface);
	}
	return result;
}

// FUNCTION: GAMEMD 0x00434B90
int BitText::Print(BitFont * font, Surface * surface, wchar_t const * text, int x, int y, int length, int reveal)
{
	int result = x;
	if (font) {
		font->Lock(surface);
		font->Set_Tab_Origin(x);
		result = font->Draw_String(text, x, y, length, reveal);
		font->UnLock(surface);
	}
	return result;
}

// FUNCTION: GAMEMD 0x00434BF0
int BitText::PrintBold(BitFont * font, Surface * surface, wchar_t const * text, int x, int y, int w)
{
	int result = 0;
	if (font) {
		if (font->IsBold) {
			font->Spacing = 2;
			font->Lock(surface);
			font->Set_Tab_Origin(x);
			font->Draw_String(text, x, y, w, 0);
			font->UnLock(surface);
			int x1 = x + 1;
			font->Lock(surface);
			font->Set_Tab_Origin(x1);
			result = font->Draw_String(text, x1, y, w, 0);
			font->UnLock(surface);
			font->Spacing = 1;
		} else {
			font->Lock(surface);
			font->Set_Tab_Origin(x);
			result = font->Draw_String(text, x, y, w, 0);
			font->UnLock(surface);
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x00434CD0
bool BitText::DrawText(BitFont * font, Surface * surface, wchar_t const * text, int x, int y, int w, int h, int alignment, int reveal, int fade)
{
	int width = 0;
	if (!font || !text) {
		return false;
	}

	font->Lock(surface);
	font->Set_Tab_Origin(x);

	wchar_t const * start = text;
	int height = 0;
	int savedwidth = 0;
	wchar_t const * saved = NULL;
	wchar_t prev = 0;
	int count = 0;
	int color = font->Color;
	int index = 0;
	int xpos;
	wchar_t ch;

	while ((ch = *text) != 0) {
		switch (ch) {
			case '\r':
			case '\n':
				if (prev != '\r') {
					if (!Draw_Line(font, start, text, x, y, w, width, alignment, index, xpos, color, reveal, fade)) {
						font->UnLock(surface);
						return true;
					}
					width = 0;
					count = 0;
					height += font->LineHeight;
					if (h && height >= h) {
						font->UnLock(surface);
						return true;
					}
					y += font->LineHeight;
				}
				start++;
				break;

			case '\t':
				width += font->TabWidth;
				width -= width % font->TabWidth;
				break;

			case ' ':
				savedwidth = width;
				saved = text;

			default:
				{
					unsigned char * bmp = font->GetCharacterBitmap(ch);
					if (!bmp && !(bmp = font->GetCharacterBitmap('?'))) {
						break;
					}
					count++;
					int cw = *bmp + font->Spacing;
					width += cw;
					if (w && width > w) {
						if (saved) {
							if (count > 1) {
								width = savedwidth;
								text = saved;
							}
						} else if (count > 1) {
							width -= cw;
							text--;
						}
						xpos = x + Align_Offset(w, width, alignment);
						while (start < text) {
							index++;
							int c = color;
							if (reveal) {
								if (index >= reveal) {
									c = -1;
								} else {
									int remain = reveal - index - 1;
									if (remain < fade) {
										RGBClass rgb = Int_To_RGB(color);
										rgb.Adjust((255 / fade) * (fade - remain), WhiteColor);
										c = DSurface::Build_Hicolor_Pixel(rgb);
									}
								}
							}
							if (c == -1) {
								font->UnLock(surface);
								return true;
							}
							xpos = font->Blit(*start++, xpos, y, c);
						}
						if (text == saved) {
							saved = NULL;
							start++;
						}
						width = 0;
						count = 0;
						height += font->LineHeight;
						if (h && height >= h) {
							font->UnLock(surface);
							return true;
						}
						y += font->LineHeight;
					}
				}
				break;
		}
		prev = ch;
		text++;
	}

	xpos = x + Align_Offset(w, width, alignment);
	while (start < text) {
		index++;
		int c = color;
		if (reveal) {
			if (index >= reveal) {
				c = -1;
			} else {
				int remain = reveal - index - 1;
				if (remain < fade) {
					RGBClass rgb = Int_To_RGB(color);
					rgb.Adjust((255 / fade) * (fade - remain), WhiteColor);
					c = DSurface::Build_Hicolor_Pixel(rgb);
				}
			}
		}
		if (c == -1) {
			font->UnLock(surface);
			return true;
		}
		xpos = font->Blit(*start++, xpos, y, c);
	}
	font->UnLock(surface);
	return true;
}

// FUNCTION: GAMEMD 0x00435340
bool BitText::DrawShadow(BitFont * font, Surface * surface, wchar_t const * text, int x, int y, int w, int h, int alignment, int reveal, int fade)
{
	if (!font) {
		return false;
	}
	font->Set_Tab_Origin(x);
	unsigned short c = font->ShadowColor;
	unsigned short old = font->SetColor(c);
	DrawText(font, surface, text, x + 1, y + 1, w, h, alignment, reveal, fade);
	font->SetColor(old);
	return DrawText(font, surface, text, x, y, w, h, alignment, reveal, fade);
}

// FUNCTION: GAMEMD 0x004353F0
bool BitText::DrawBold(BitFont * font, Surface * surface, wchar_t const * text, int x, int y, int w, int h, int alignment, int reveal, int fade)
{
	if (!font) {
		return false;
	}
	font->Set_Tab_Origin(x);
	bool result;
	if (font->IsBold) {
		font->Spacing = 2;
		DrawText(font, surface, text, x, y, w, h, alignment, reveal, fade);
		x++;
		result = DrawText(font, surface, text, x, y, w, h, alignment, reveal, fade);
		font->Spacing = 1;
	} else {
		result = DrawText(font, surface, text, x, y, w, h, alignment, reveal, fade);
	}
	return result;
}

// FUNCTION: GAMEMD 0x004354D0
void Create_Font(void)
{
	BitFont::Instance = new BitFont("GAME.FNT");
}

// FUNCTION: GAMEMD 0x00435500
void Destroy_Font(void)
{
	Release_Font(BitFont::Instance);
}

// FUNCTION: GAMEMD 0x00435530
void __stdcall Release_Font(BitFont * font)
{
	delete font;
	if (font == BitFont::Instance) {
		BitFont::Instance = NULL;
	}
}

BitFont * BitFont::Instance = NULL;

// SYNTHETIC: GAMEMD 0x00435560
// ??_GBitText@@UAEPAXI@Z

// FUNCTION: GAMEMD 0x004355B0
// ??0RGBClass@@QAE@EEE@Z

// FUNCTION: GAMEMD 0x004355D0
// ?Build_Hicolor_Pixel@DSurface@@SIHHHH@Z
