// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"

#include <stdlib.h>

#include "convert.h"
#include "dsurface.h"
#include "blitblit.h"
#include "vector.h"
#include <math.h>
#include "rlerle.h"
#include "hsv.h"

#include "palette.h"
#include "rgb.h"

// SYNTHETIC: GAMEMD 0x0048E680 SYMBOL
// _$E3

DynamicVectorClass<ConvertClass *> ConvertClass::Drawers;

// SYNTHETIC: GAMEMD 0x0048E6A0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x0048E6E0 SYMBOL
// _$E26

// FUNCTION: GAMEMD 0x0048E740
ConvertClass::ConvertClass(PaletteClass const & artpalette, PaletteClass const & screenpalette, Surface const & surface, int intensity_levels, bool quick_init) :
	BBP(surface.Bytes_Per_Pixel()),
	PlainBlitter(NULL),
	TransBlitter(NULL),
	ShadowBlitter(NULL),
	RemapBlitter(NULL),
	Translucent1Blitter(NULL),
	Translucent2Blitter(NULL),
	Translucent3Blitter(NULL),
	BlitPlainXlatZReadPtr(NULL),
	BlitTransXlatZReadPtr(NULL),
	BlitTransDarkenZReadPtr(NULL),
	BlitTransZRemapXlatZReadPtr(NULL),
	BlitTransLucent75ZReadPtr(NULL),
	BlitTransLucent50ZReadPtr(NULL),
	BlitTransLucent25ZReadPtr(NULL),
	BlitTransLucent75ZReadWarpPtr(NULL),
	BlitTransLucent50ZReadWarpPtr(NULL),
	BlitTransLucent25ZReadWarpPtr(NULL),
	BlitPlainXlatZReadWritePtr(NULL),
	BlitTransXlatZReadWritePtr(NULL),
	BlitTransDarkenZReadWritePtr(NULL),
	BlitTransZRemapXlatZReadWritePtr(NULL),
	BlitTransLucent75ZReadWritePtr(NULL),
	BlitTransLucent50ZReadWritePtr(NULL),
	BlitTransLucent25ZReadWritePtr(NULL),
	BlitPlainXlatAlphaPtr(NULL),
	BlitTransXlatAlphaPtr(NULL),
	BlitTransZRemapXlatAlphaPtr(NULL),
	BlitTransLucent75AlphaPtr(NULL),
	BlitTransLucent50AlphaPtr(NULL),
	BlitTransLucent25AlphaPtr(NULL),
	BlitTransXlatWriteAlphaPtr(NULL),
	BlitTransXlatMultWriteAlphaPtr(NULL),
	BlitTranslucentWriteAlphaPtr(NULL),
	BlitTranslucent50NonzeroAlphaPtr(NULL),
	BlitTranslucent50ZeroAlphaPtr(NULL),
	BlitPlainXlatAlphaZReadPtr(NULL),
	BlitTransXlatAlphaZReadPtr(NULL),
	BlitTransZRemapXlatAlphaZReadPtr(NULL),
	BlitTransLucent75AlphaZReadPtr(NULL),
	BlitTransLucent50AlphaZReadPtr(NULL),
	BlitTransLucent25AlphaZReadPtr(NULL),
	BlitTransLucent75AlphaZReadWarpPtr(NULL),
	BlitTransLucent50AlphaZReadWarpPtr(NULL),
	BlitTransLucent25AlphaZReadWarpPtr(NULL),
	BlitPlainXlatAlphaZReadWritePtr(NULL),
	BlitTransXlatAlphaZReadWritePtr(NULL),
	BlitTransZRemapXlatAlphaZReadWritePtr(NULL),
	BlitTransLucent75AlphaZReadWritePtr(NULL),
	BlitTransLucent50AlphaZReadWritePtr(NULL),
	BlitTransLucent25AlphaZReadWritePtr(NULL),
	RLETransBlitter(NULL),
	RLEShadowBlitter(NULL),
	RLERemapBlitter(NULL),
	RLETranslucent1Blitter(NULL),
	RLETranslucent2Blitter(NULL),
	RLETranslucent3Blitter(NULL),
	RLEBlitTransXlatZReadPtr(NULL),
	RLEBlitTransZRemapXlatZReadPtr(NULL),
	RLEBlitTransDarkenZReadPtr(NULL),
	RLEBlitTransLucent75ZReadPtr(NULL),
	RLEBlitTransLucent50ZReadPtr(NULL),
	RLEBlitTransLucent25ZReadPtr(NULL),
	RLEBlitTransLucent75ZReadWarpPtr(NULL),
	RLEBlitTransLucent50ZReadWarpPtr(NULL),
	RLEBlitTransLucent25ZReadWarpPtr(NULL),
	RLEBlitTransXlatZReadWritePtr(NULL),
	RLEBlitTransZRemapXlatZReadWritePtr(NULL),
	RLEBlitTransDarkenZReadWritePtr(NULL),
	RLEBlitTransLucent75ZReadWritePtr(NULL),
	RLEBlitTransLucent50ZReadWritePtr(NULL),
	RLEBlitTransLucent25ZReadWritePtr(NULL),
	RLEBlitTransXlatAlphaPtr(NULL),
	RLEBlitTransZRemapXlatAlphaPtr(NULL),
	RLEBlitTransLucent75AlphaPtr(NULL),
	RLEBlitTransLucent50AlphaPtr(NULL),
	RLEBlitTransLucent25AlphaPtr(NULL),
	RLEBlitTransXlatAlphaZReadPtr(NULL),
	RLEBlitTransZRemapXlatAlphaZReadPtr(NULL),
	RLEBlitTransLucent75AlphaZReadPtr(NULL),
	RLEBlitTransLucent50AlphaZReadPtr(NULL),
	RLEBlitTransLucent25AlphaZReadPtr(NULL),
	RLEBlitTransLucent75AlphaZReadWarpPtr(NULL),
	RLEBlitTransLucent50AlphaZReadWarpPtr(NULL),
	RLEBlitTransLucent25AlphaZReadWarpPtr(NULL),
	RLEBlitTransXlatAlphaZReadWritePtr(NULL),
	RLEBlitTransZRemapXlatAlphaZReadWritePtr(NULL),
	RLEBlitTransLucent75AlphaZReadWritePtr(NULL),
	RLEBlitTransLucent50AlphaZReadWritePtr(NULL),
	RLEBlitTransLucent25AlphaZReadWritePtr(NULL),
	IntensityLevels(intensity_levels),
	IntensityTranslator(NULL),
	Translator(NULL),
	ShadowTable(NULL),
	RemapTable(NULL)
{
	if (IntensityLevels < 1) {
		IntensityLevels = 1;
	}

	if (BBP == 1) {
		ShadowTable = new unsigned char [256];
		ShadowTable[0] = 0;
		for (int shadow = 1; shadow < 256; shadow++) {
			HSVClass hsv = artpalette[shadow];
			hsv.Set_Value((unsigned char)(hsv.Get_Value() / 2));
			ShadowTable[shadow] = (unsigned char)artpalette.Closest_Color(hsv);
		}

		IntensityTranslator = new unsigned char [256 * IntensityLevels];
		unsigned char * trans = (unsigned char *)IntensityTranslator;
		Translator = &trans[256 * ((IntensityLevels - 1) >> 1)];

		if (IntensityLevels == 1) {
			trans[0] = 0;
			trans++;
			for (int index = 1; index < 256; index++) {
				trans[0] = (unsigned char)screenpalette.Closest_Color(artpalette[index]);
				trans++;
			}
		} else {
			for (int t = 0; t <= IntensityLevels - 1; t++) {
				trans[0] = 0;
				trans++;
				for (int index = 1; index < 256; index++) {
					HSVClass hsv = artpalette[index];
					hsv.Set_Value((unsigned char)((t * hsv.Get_Value() * 2) / (IntensityLevels - 1)));
					trans[0] = (unsigned char)screenpalette.Closest_Color(hsv);
					trans++;
				}
			}
		}
	} else {
		IntensityTranslator = new unsigned short [256 * IntensityLevels];
		unsigned short * trans = (unsigned short *)IntensityTranslator;
		Translator = &trans[256 * ((IntensityLevels - 1) >> 1)];

		if (!quick_init) {
			((DSurface &)surface).Build_Remap_Table((unsigned short *)trans, IntensityLevels, artpalette);
		}

		HalfbrightMask = ((DSurface &)surface).Get_Halfbright_Mask();
		QuarterbrightMask = ((DSurface &)surface).Get_Quarterbright_Mask();
	}

	if (!quick_init) {
		Create_Blitters();
	}

	Drawers.Add(this);
}

// FUNCTION: GAMEMD 0x0048EBF0
void ConvertClass::Create_Blitters(void)
{
	typedef RLEBlitTransLucent25AlphaZReadWarp<unsigned short> RLEBlitTransLucent25AlphaZReadWarp16Bit;
	typedef RLEBlitTransLucent25ZReadWrite<unsigned short> RLEBlitTransLucent25ZReadWrite16Bit;
	typedef BlitTransZRemapXlatAlphaZReadWrite<unsigned short> BlitTransZRemapXlatAlphaZReadWrite16Bit;
	typedef BlitTransLucent25ZReadWarp<unsigned short> BlitTransLucent25ZReadWarp16Bit;
	typedef BlitTransLucent50<unsigned short> BlitTransLucent50_16Bit;
	typedef RLEBlitTransLucent50ZReadWrite<unsigned short> RLEBlitTransLucent50ZReadWrite16Bit;
	typedef RLEBlitTransLucent25Alpha<unsigned short> RLEBlitTransLucent25Alpha16Bit;
	typedef RLEBlitTransLucent50AlphaZReadWrite<unsigned short> RLEBlitTransLucent50AlphaZReadWrite16Bit;
	typedef RLEBlitTransXlatZReadWrite<unsigned short> RLEBlitTransXlatZReadWrite16Bit;
	typedef BlitTransLucent75ZReadWarp<unsigned short> BlitTransLucent75ZReadWarp16Bit;
	typedef RLEBlitTransZRemapXlatZRead<unsigned char> RLEBlitTransZRemapXlatZRead8Bit;
	typedef RLEBlitTransLucent25<unsigned short> RLEBlitTransLucent25_16Bit;
	typedef BlitTransXlatZRead<unsigned short> BlitTransXlatZRead16Bit;
	typedef RLEBlitTransZRemapXlatZReadWrite<unsigned char> RLEBlitTransZRemapXlatZReadWrite8Bit;
	typedef BlitTransLucent50ZReadWarp<unsigned short> BlitTransLucent50ZReadWarp16Bit;
	typedef BlitTransLucent75ZRead<unsigned short> BlitTransLucent75ZRead16Bit;
	typedef RLEBlitTransXlatZRead<unsigned char> RLEBlitTransXlatZRead8Bit;
	typedef BlitTransDarken<unsigned short> BlitTransDarken16Bit;
	typedef BlitTransXlat<unsigned short> BlitTransXlat16Bit;
	typedef BlitTransRemapXlat<unsigned char> BlitTransRemapXlat8Bit;
	typedef RLEBlitTransZRemapXlat<unsigned short> RLEBlitTransZRemapXlat16Bit;
	typedef RLEBlitTransXlatZReadWrite<unsigned char> RLEBlitTransXlatZReadWrite8Bit;
	typedef BlitTransLucent25<unsigned short> BlitTransLucent25_16Bit;
	typedef RLEBlitTransLucent75AlphaZRead<unsigned short> RLEBlitTransLucent75AlphaZRead16Bit;
	typedef RLEBlitTransLucent75AlphaZReadWrite<unsigned short> RLEBlitTransLucent75AlphaZReadWrite16Bit;
	typedef BlitTransZRemapXlatZRead<unsigned short> BlitTransZRemapXlatZRead16Bit;
	typedef RLEBlitTransLucent50Alpha<unsigned short> RLEBlitTransLucent50Alpha16Bit;
	typedef BlitPlainXlatZRead<unsigned short> BlitPlainXlatZRead16Bit;
	typedef RLEBlitTransZRemapXlatAlpha<unsigned short> RLEBlitTransZRemapXlatAlpha16Bit;
	typedef RLEBlitTransLucent25ZReadWarp<unsigned short> RLEBlitTransLucent25ZReadWarp16Bit;
	typedef RLEBlitTransLucent75Alpha<unsigned short> RLEBlitTransLucent75Alpha16Bit;
	typedef BlitTransZRemapXlat<unsigned char> BlitTransZRemapXlat8Bit;
	typedef BlitTransLucent25AlphaZRead<unsigned short> BlitTransLucent25AlphaZRead16Bit;
	typedef BlitTransZRemapXlatAlphaZRead<unsigned short> BlitTransZRemapXlatAlphaZRead16Bit;
	typedef RLEBlitTransLucent50AlphaZRead<unsigned short> RLEBlitTransLucent50AlphaZRead16Bit;
	typedef BlitTransDarkenZRead<unsigned short> BlitTransDarkenZRead16Bit;
	typedef RLEBlitTransXlat<unsigned char> RLEBlitTransXlat8Bit;
	typedef BlitTransLucent25ZReadWrite<unsigned short> BlitTransLucent25ZReadWrite16Bit;
	typedef BlitTransZRemapXlat<unsigned short> BlitTransZRemapXlat16Bit;
	typedef RLEBlitTransLucent50ZReadWarp<unsigned short> RLEBlitTransLucent50ZReadWarp16Bit;
	typedef BlitTransRemapDest<unsigned char> BlitTransRemapDest8Bit;
	typedef BlitTransZRemapXlatAlpha<unsigned short> BlitTransZRemapXlatAlpha16Bit;
	typedef BlitTransLucent50AlphaZReadWrite<unsigned short> BlitTransLucent50AlphaZReadWrite16Bit;
	typedef BlitTransLucent75AlphaZReadWarp<unsigned short> BlitTransLucent75AlphaZReadWarp16Bit;
	typedef BlitTransLucent75ZReadWrite<unsigned short> BlitTransLucent75ZReadWrite16Bit;
	typedef RLEBlitTransXlatAlpha<unsigned short> RLEBlitTransXlatAlpha16Bit;
	typedef BlitTranslucent50ZeroAlpha<unsigned short> BlitTranslucent50ZeroAlpha16Bit;
	typedef RLEBlitTransXlatAlphaZReadWrite<unsigned short> RLEBlitTransXlatAlphaZReadWrite16Bit;
	typedef BlitTransLucent75Alpha<unsigned short> BlitTransLucent75Alpha16Bit;
	typedef BlitTransLucent75AlphaZRead<unsigned short> BlitTransLucent75AlphaZRead16Bit;
	typedef BlitTransLucent25AlphaZReadWrite<unsigned short> BlitTransLucent25AlphaZReadWrite16Bit;
	typedef RLEBlitTransRemapDest<unsigned char> RLEBlitTransRemapDest8Bit;
	typedef BlitTransXlatAlphaZRead<unsigned short> BlitTransXlatAlphaZRead16Bit;
	typedef RLEBlitTransZRemapXlatZRead<unsigned short> RLEBlitTransZRemapXlatZRead16Bit;
	typedef BlitTransZRemapXlatZReadWrite<unsigned short> BlitTransZRemapXlatZReadWrite16Bit;
	typedef RLEBlitTransRemapXlat<unsigned char> RLEBlitTransRemapXlat8Bit;
	typedef BlitPlainXlatAlpha<unsigned short> BlitPlainXlatAlpha16Bit;
	typedef BlitTransLucent50AlphaZRead<unsigned short> BlitTransLucent50AlphaZRead16Bit;
	typedef RLEBlitTransRemapXlatZRead<unsigned char> RLEBlitTransRemapXlatZRead8Bit;
	typedef BlitTranslucentWriteAlpha<unsigned short> BlitTranslucentWriteAlpha16Bit;
	typedef RLEBlitTransZRemapXlatAlphaZRead<unsigned short> RLEBlitTransZRemapXlatAlphaZRead16Bit;
	typedef BlitTransXlat<unsigned char> BlitTransXlat8Bit;
	typedef RLEBlitTransZRemapXlatAlphaZReadWrite<unsigned short> RLEBlitTransZRemapXlatAlphaZReadWrite16Bit;
	typedef BlitPlainXlat<unsigned char> BlitPlainXlat8Bit;
	typedef RLEBlitTransXlat<unsigned short> RLEBlitTransXlat16Bit;
	typedef BlitTransXlatAlphaZReadWrite<unsigned short> BlitTransXlatAlphaZReadWrite16Bit;
	typedef RLEBlitTransLucent75<unsigned short> RLEBlitTransLucent75_16Bit;
	typedef RLEBlitTransXlatZRead<unsigned short> RLEBlitTransXlatZRead16Bit;
	typedef BlitTransLucent50ZReadWrite<unsigned short> BlitTransLucent50ZReadWrite16Bit;
	typedef BlitTransLucent75AlphaZReadWrite<unsigned short> BlitTransLucent75AlphaZReadWrite16Bit;
	typedef RLEBlitTransDarkenZReadWrite<unsigned short> RLEBlitTransDarkenZReadWrite16Bit;
	typedef RLEBlitTransRemapDestZRead<unsigned char> RLEBlitTransRemapDestZRead8Bit;
	typedef RLEBlitTransRemapXlatZReadWrite<unsigned char> RLEBlitTransRemapXlatZReadWrite8Bit;
	typedef BlitTransXlatAlpha<unsigned short> BlitTransXlatAlpha16Bit;
	typedef RLEBlitTransLucent75AlphaZReadWarp<unsigned short> RLEBlitTransLucent75AlphaZReadWarp16Bit;
	typedef BlitTransDarkenZReadWrite<unsigned short> BlitTransDarkenZReadWrite16Bit;
	typedef BlitTranslucent50NonzeroAlpha<unsigned short> BlitTranslucent50NonzeroAlpha16Bit;
	typedef BlitTransXlatZReadWrite<unsigned short> BlitTransXlatZReadWrite16Bit;
	typedef RLEBlitTransLucent75ZReadWarp<unsigned short> RLEBlitTransLucent75ZReadWarp16Bit;
	typedef BlitTransLucent25AlphaZReadWarp<unsigned short> BlitTransLucent25AlphaZReadWarp16Bit;
	typedef RLEBlitTransLucent25ZRead<unsigned short> RLEBlitTransLucent25ZRead16Bit;
	typedef BlitTransXlatMultWriteAlpha<unsigned short> BlitTransXlatMultWriteAlpha16Bit;
	typedef RLEBlitTransXlatAlphaZRead<unsigned short> RLEBlitTransXlatAlphaZRead16Bit;
	typedef BlitTransLucent25Alpha<unsigned short> BlitTransLucent25Alpha16Bit;
	typedef RLEBlitTransLucent50ZRead<unsigned short> RLEBlitTransLucent50ZRead16Bit;
	typedef RLEBlitTransZRemapXlat<unsigned char> RLEBlitTransZRemapXlat8Bit;
	typedef BlitTransLucent25ZRead<unsigned short> BlitTransLucent25ZRead16Bit;
	typedef RLEBlitTransLucent25AlphaZReadWrite<unsigned short> RLEBlitTransLucent25AlphaZReadWrite16Bit;
	typedef RLEBlitTransZRemapXlatZReadWrite<unsigned short> RLEBlitTransZRemapXlatZReadWrite16Bit;
	typedef RLEBlitTransLucent25AlphaZRead<unsigned short> RLEBlitTransLucent25AlphaZRead16Bit;
	typedef RLEBlitTransDarken<unsigned short> RLEBlitTransDarken16Bit;
	typedef BlitPlainXlatZReadWrite<unsigned short> BlitPlainXlatZReadWrite16Bit;
	typedef RLEBlitTransRemapDestZReadWrite<unsigned char> RLEBlitTransRemapDestZReadWrite8Bit;
	typedef BlitTransLucent50Alpha<unsigned short> BlitTransLucent50Alpha16Bit;
	typedef BlitTransXlatWriteAlpha<unsigned short> BlitTransXlatWriteAlpha16Bit;
	typedef BlitTransLucent75<unsigned short> BlitTransLucent75_16Bit;
	typedef RLEBlitTransLucent50AlphaZReadWarp<unsigned short> RLEBlitTransLucent50AlphaZReadWarp16Bit;
	typedef RLEBlitTransDarkenZRead<unsigned short> RLEBlitTransDarkenZRead16Bit;
	typedef BlitTransLucent50ZRead<unsigned short> BlitTransLucent50ZRead16Bit;
	typedef RLEBlitTransLucent50<unsigned short> RLEBlitTransLucent50_16Bit;
	typedef BlitTransLucent50AlphaZReadWarp<unsigned short> BlitTransLucent50AlphaZReadWarp16Bit;
	typedef RLEBlitTransLucent75ZReadWrite<unsigned short> RLEBlitTransLucent75ZReadWrite16Bit;
	typedef RLEBlitTransLucent75ZRead<unsigned short> RLEBlitTransLucent75ZRead16Bit;
	typedef BlitPlainXlat<unsigned short> BlitPlainXlat16Bit;

	if (BBP == 1) {
		PlainBlitter = new BlitPlainXlat8Bit((unsigned char const *)Translator);
		TransBlitter = new BlitTransXlat8Bit((unsigned char const *)Translator);
		RemapBlitter = new BlitTransZRemapXlat8Bit(&RemapTable, (unsigned char const *)Translator);
		ShadowBlitter = new BlitTransRemapDest8Bit(ShadowTable);
		Translucent1Blitter = new BlitTransRemapXlat8Bit(ShadowTable, (unsigned char const *)Translator);
		Translucent2Blitter = new BlitTransRemapXlat8Bit(ShadowTable, (unsigned char const *)Translator);
		Translucent3Blitter = new BlitTransRemapXlat8Bit(ShadowTable, (unsigned char const *)Translator);

		RLETransBlitter = new RLEBlitTransXlat8Bit((unsigned char const *)Translator);
		RLERemapBlitter = new RLEBlitTransZRemapXlat8Bit(&RemapTable, (unsigned char const *)Translator);
		RLEShadowBlitter = new RLEBlitTransRemapDest8Bit(ShadowTable);
		RLETranslucent1Blitter = new RLEBlitTransRemapXlat8Bit(ShadowTable, (unsigned char const *)Translator);
		RLETranslucent2Blitter = new RLEBlitTransRemapXlat8Bit(ShadowTable, (unsigned char const *)Translator);
		RLETranslucent3Blitter = new RLEBlitTransRemapXlat8Bit(ShadowTable, (unsigned char const *)Translator);

		RLEBlitTransXlatZReadPtr = new RLEBlitTransXlatZRead8Bit((unsigned char const *)Translator);
		RLEBlitTransZRemapXlatZReadPtr = new RLEBlitTransZRemapXlatZRead8Bit(&RemapTable, (unsigned char const*)Translator);
		RLEBlitTransDarkenZReadPtr = new RLEBlitTransRemapDestZRead8Bit(ShadowTable);
		RLEBlitTransLucent75ZReadPtr = new RLEBlitTransRemapXlatZRead8Bit(ShadowTable, (unsigned char const *)Translator);
		RLEBlitTransLucent50ZReadPtr = new RLEBlitTransRemapXlatZRead8Bit(ShadowTable, (unsigned char const *)Translator);
		RLEBlitTransLucent25ZReadPtr = new RLEBlitTransRemapXlatZRead8Bit(ShadowTable, (unsigned char const *)Translator);

		RLEBlitTransXlatZReadWritePtr = new RLEBlitTransXlatZReadWrite8Bit((unsigned char const *)Translator);
		RLEBlitTransZRemapXlatZReadWritePtr = new RLEBlitTransZRemapXlatZReadWrite8Bit(&RemapTable, (unsigned char const*)Translator);
		RLEBlitTransDarkenZReadWritePtr = new RLEBlitTransRemapDestZReadWrite8Bit(ShadowTable);
		RLEBlitTransLucent75ZReadWritePtr = new RLEBlitTransRemapXlatZReadWrite8Bit(ShadowTable, (unsigned char const *)Translator);
		RLEBlitTransLucent50ZReadWritePtr = new RLEBlitTransRemapXlatZReadWrite8Bit(ShadowTable, (unsigned char const *)Translator);
		RLEBlitTransLucent25ZReadWritePtr = new RLEBlitTransRemapXlatZReadWrite8Bit(ShadowTable, (unsigned char const *)Translator);

	} else {
		PlainBlitter = new BlitPlainXlat16Bit((unsigned short const *)Translator);
		TransBlitter = new BlitTransXlat16Bit((unsigned short const *)Translator);
		RemapBlitter = new BlitTransZRemapXlat16Bit(&RemapTable, (unsigned short const *)Translator);
		ShadowBlitter = new BlitTransDarken16Bit((unsigned short)HalfbrightMask);
		Translucent1Blitter = new BlitTransLucent75_16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);
		Translucent2Blitter = new BlitTransLucent50_16Bit((unsigned short const *)Translator, (unsigned short)HalfbrightMask);
		Translucent3Blitter = new BlitTransLucent25_16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);

		BlitPlainXlatZReadPtr = new BlitPlainXlatZRead16Bit((unsigned short const *)Translator);
		BlitTransXlatZReadPtr = new BlitTransXlatZRead16Bit((unsigned short const *)Translator);
		BlitTransZRemapXlatZReadPtr = new BlitTransZRemapXlatZRead16Bit(&RemapTable, (unsigned short const*)Translator);
		BlitTransDarkenZReadPtr = new BlitTransDarkenZRead16Bit((unsigned short)HalfbrightMask);
		BlitTransLucent75ZReadPtr = new BlitTransLucent75ZRead16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);
		BlitTransLucent50ZReadPtr = new BlitTransLucent50ZRead16Bit((unsigned short const *)Translator, (unsigned short)HalfbrightMask);
		BlitTransLucent25ZReadPtr = new BlitTransLucent25ZRead16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);
		BlitTransLucent75ZReadWarpPtr = new BlitTransLucent75ZReadWarp16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);
		BlitTransLucent50ZReadWarpPtr = new BlitTransLucent50ZReadWarp16Bit((unsigned short const *)Translator, (unsigned short)HalfbrightMask);
		BlitTransLucent25ZReadWarpPtr = new BlitTransLucent25ZReadWarp16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);

		BlitPlainXlatZReadWritePtr = new BlitPlainXlatZReadWrite16Bit((unsigned short const *)Translator);
		BlitTransXlatZReadWritePtr = new BlitTransXlatZReadWrite16Bit((unsigned short const *)Translator);
		BlitTransZRemapXlatZReadWritePtr = new BlitTransZRemapXlatZReadWrite16Bit(&RemapTable, (unsigned short const*)Translator);
		BlitTransDarkenZReadWritePtr = new BlitTransDarkenZReadWrite16Bit((unsigned short)HalfbrightMask);
		BlitTransLucent75ZReadWritePtr = new BlitTransLucent75ZReadWrite16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);
		BlitTransLucent50ZReadWritePtr = new BlitTransLucent50ZReadWrite16Bit((unsigned short const *)Translator, (unsigned short)HalfbrightMask);
		BlitTransLucent25ZReadWritePtr = new BlitTransLucent25ZReadWrite16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);

		BlitPlainXlatAlphaPtr = new BlitPlainXlatAlpha16Bit((unsigned short const *)IntensityTranslator, IntensityLevels);
		BlitTransXlatAlphaPtr = new BlitTransXlatAlpha16Bit((unsigned short const *)IntensityTranslator, IntensityLevels);
		BlitTransZRemapXlatAlphaPtr = new BlitTransZRemapXlatAlpha16Bit(&RemapTable, (unsigned short const *)IntensityTranslator, IntensityLevels);
		BlitTransLucent75AlphaPtr = new BlitTransLucent75Alpha16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);
		BlitTransLucent50AlphaPtr = new BlitTransLucent50Alpha16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)HalfbrightMask);
		BlitTransLucent25AlphaPtr = new BlitTransLucent25Alpha16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);

		BlitTransXlatWriteAlphaPtr = new BlitTransXlatWriteAlpha16Bit();
		BlitTransXlatMultWriteAlphaPtr = new BlitTransXlatMultWriteAlpha16Bit();
		BlitTranslucentWriteAlphaPtr = new BlitTranslucentWriteAlpha16Bit((unsigned short const *)IntensityTranslator);
		BlitTranslucent50NonzeroAlphaPtr = new BlitTranslucent50NonzeroAlpha16Bit((unsigned short const *)Translator, (unsigned short)HalfbrightMask);
		BlitTranslucent50ZeroAlphaPtr = new BlitTranslucent50ZeroAlpha16Bit((unsigned short const *)Translator, (unsigned short)HalfbrightMask);

		BlitPlainXlatAlphaZReadPtr = new BlitPlainXlatAlpha16Bit((unsigned short const *)IntensityTranslator, IntensityLevels);
		BlitTransXlatAlphaZReadPtr = new BlitTransXlatAlphaZRead16Bit((unsigned short const *)IntensityTranslator, IntensityLevels);
		BlitTransZRemapXlatAlphaZReadPtr = new BlitTransZRemapXlatAlphaZRead16Bit(&RemapTable, (unsigned short const *)IntensityTranslator, IntensityLevels);
		BlitTransLucent75AlphaZReadPtr = new BlitTransLucent75AlphaZRead16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);
		BlitTransLucent50AlphaZReadPtr = new BlitTransLucent50AlphaZRead16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)HalfbrightMask);
		BlitTransLucent25AlphaZReadPtr = new BlitTransLucent25AlphaZRead16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);
		BlitTransLucent75AlphaZReadWarpPtr = new BlitTransLucent75AlphaZReadWarp16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);
		BlitTransLucent50AlphaZReadWarpPtr = new BlitTransLucent50AlphaZReadWarp16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)HalfbrightMask);
		BlitTransLucent25AlphaZReadWarpPtr = new BlitTransLucent25AlphaZReadWarp16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);

		BlitPlainXlatAlphaZReadWritePtr = new BlitPlainXlatAlpha16Bit((unsigned short const *)IntensityTranslator, IntensityLevels);
		BlitTransXlatAlphaZReadWritePtr = new BlitTransXlatAlphaZReadWrite16Bit((unsigned short const *)IntensityTranslator, IntensityLevels);
		BlitTransZRemapXlatAlphaZReadWritePtr = new BlitTransZRemapXlatAlphaZReadWrite16Bit(&RemapTable, (unsigned short const *)IntensityTranslator, IntensityLevels);
		BlitTransLucent75AlphaZReadWritePtr = new BlitTransLucent75AlphaZReadWrite16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);
		BlitTransLucent50AlphaZReadWritePtr = new BlitTransLucent50AlphaZReadWrite16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)HalfbrightMask);
		BlitTransLucent25AlphaZReadWritePtr = new BlitTransLucent25AlphaZReadWrite16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);

		RLETransBlitter = new RLEBlitTransXlat16Bit((unsigned short const *)Translator);
		RLERemapBlitter = new RLEBlitTransZRemapXlat16Bit(&RemapTable, (unsigned short const *)Translator);
		RLEShadowBlitter = new RLEBlitTransDarken16Bit((unsigned short)HalfbrightMask);
		RLETranslucent1Blitter = new RLEBlitTransLucent75_16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);
		RLETranslucent2Blitter = new RLEBlitTransLucent50_16Bit((unsigned short const *)Translator, (unsigned short)HalfbrightMask);
		RLETranslucent3Blitter = new RLEBlitTransLucent25_16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);

		RLEBlitTransXlatZReadPtr = new RLEBlitTransXlatZRead16Bit((unsigned short const *)Translator);
		RLEBlitTransZRemapXlatZReadPtr = new RLEBlitTransZRemapXlatZRead16Bit(&RemapTable, (unsigned short const*)Translator);
		RLEBlitTransDarkenZReadPtr = new RLEBlitTransDarkenZRead16Bit((unsigned short)HalfbrightMask);
		RLEBlitTransLucent75ZReadPtr = new RLEBlitTransLucent75ZRead16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);
		RLEBlitTransLucent50ZReadPtr = new RLEBlitTransLucent50ZRead16Bit((unsigned short const *)Translator, (unsigned short)HalfbrightMask);
		RLEBlitTransLucent25ZReadPtr = new RLEBlitTransLucent25ZRead16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);
		RLEBlitTransLucent75ZReadWarpPtr = new RLEBlitTransLucent75ZReadWarp16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);
		RLEBlitTransLucent50ZReadWarpPtr = new RLEBlitTransLucent50ZReadWarp16Bit((unsigned short const *)Translator, (unsigned short)HalfbrightMask);
		RLEBlitTransLucent25ZReadWarpPtr = new RLEBlitTransLucent25ZReadWarp16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);

		RLEBlitTransXlatZReadWritePtr = new RLEBlitTransXlatZReadWrite16Bit((unsigned short const *)Translator);
		RLEBlitTransZRemapXlatZReadWritePtr = new RLEBlitTransZRemapXlatZReadWrite16Bit(&RemapTable, (unsigned short const*)Translator);
		RLEBlitTransDarkenZReadWritePtr = new RLEBlitTransDarkenZReadWrite16Bit((unsigned short)HalfbrightMask);
		RLEBlitTransLucent75ZReadWritePtr = new RLEBlitTransLucent75ZReadWrite16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);
		RLEBlitTransLucent50ZReadWritePtr = new RLEBlitTransLucent50ZReadWrite16Bit((unsigned short const *)Translator, (unsigned short)HalfbrightMask);
		RLEBlitTransLucent25ZReadWritePtr = new RLEBlitTransLucent25ZReadWrite16Bit((unsigned short const *)Translator, (unsigned short)QuarterbrightMask);

		RLEBlitTransXlatAlphaPtr = new RLEBlitTransXlatAlpha16Bit((unsigned short const *)IntensityTranslator, IntensityLevels);
		RLEBlitTransZRemapXlatAlphaPtr = new RLEBlitTransZRemapXlatAlpha16Bit(&RemapTable, (unsigned short const *)IntensityTranslator, IntensityLevels);
		RLEBlitTransLucent75AlphaPtr = new RLEBlitTransLucent75Alpha16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);
		RLEBlitTransLucent50AlphaPtr = new RLEBlitTransLucent50Alpha16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)HalfbrightMask);
		RLEBlitTransLucent25AlphaPtr = new RLEBlitTransLucent25Alpha16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);

		RLEBlitTransXlatAlphaZReadPtr = new RLEBlitTransXlatAlphaZRead16Bit((unsigned short const *)IntensityTranslator, IntensityLevels);
		RLEBlitTransZRemapXlatAlphaZReadPtr = new RLEBlitTransZRemapXlatAlphaZRead16Bit(&RemapTable, (unsigned short const *)IntensityTranslator, IntensityLevels);
		RLEBlitTransLucent75AlphaZReadPtr = new RLEBlitTransLucent75AlphaZRead16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);
		RLEBlitTransLucent50AlphaZReadPtr = new RLEBlitTransLucent50AlphaZRead16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)HalfbrightMask);
		RLEBlitTransLucent25AlphaZReadPtr = new RLEBlitTransLucent25AlphaZRead16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);
		RLEBlitTransLucent75AlphaZReadWarpPtr = new RLEBlitTransLucent75AlphaZReadWarp16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);
		RLEBlitTransLucent50AlphaZReadWarpPtr = new RLEBlitTransLucent50AlphaZReadWarp16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)HalfbrightMask);
		RLEBlitTransLucent25AlphaZReadWarpPtr = new RLEBlitTransLucent25AlphaZReadWarp16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);

		RLEBlitTransXlatAlphaZReadWritePtr = new RLEBlitTransXlatAlphaZReadWrite16Bit((unsigned short const *)IntensityTranslator, IntensityLevels);
		RLEBlitTransZRemapXlatAlphaZReadWritePtr = new RLEBlitTransZRemapXlatAlphaZReadWrite16Bit(&RemapTable, (unsigned short const *)IntensityTranslator, IntensityLevels);
		RLEBlitTransLucent75AlphaZReadWritePtr = new RLEBlitTransLucent75AlphaZReadWrite16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);
		RLEBlitTransLucent50AlphaZReadWritePtr = new RLEBlitTransLucent50AlphaZReadWrite16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)HalfbrightMask);
		RLEBlitTransLucent25AlphaZReadWritePtr = new RLEBlitTransLucent25AlphaZReadWrite16Bit((unsigned short const *)IntensityTranslator, IntensityLevels, (unsigned short)QuarterbrightMask);
	}
}

// FUNCTION: GAMEMD 0x00490400
// ConvertClass::~ConvertClass
// SYNTHETIC: GAMEMD 0x00491210
// ??_GConvertClass@@UAEPAXI@Z
ConvertClass::~ConvertClass(void)
{
	Destroy_Blitters();

	delete [] IntensityTranslator;
	IntensityTranslator = NULL;

	delete [] ShadowTable;
	ShadowTable = NULL;

	Drawers.Delete(this);
}

// FUNCTION: GAMEMD 0x00490490
void ConvertClass::Destroy_Blitters(void)
{
	delete PlainBlitter;
	PlainBlitter = NULL;

	delete TransBlitter;
	TransBlitter = NULL;

	delete ShadowBlitter;
	ShadowBlitter = NULL;

	delete RemapBlitter;
	RemapBlitter = NULL;

	delete Translucent1Blitter;
	Translucent1Blitter = NULL;

	delete Translucent2Blitter;
	Translucent2Blitter = NULL;

	delete Translucent3Blitter;
	Translucent3Blitter = NULL;

	delete BlitPlainXlatZReadPtr;
	BlitPlainXlatZReadPtr = NULL;

	delete BlitTransXlatZReadPtr;
	BlitTransXlatZReadPtr = NULL;

	delete BlitTransDarkenZReadPtr;
	BlitTransDarkenZReadPtr = NULL;

	delete BlitTransZRemapXlatZReadPtr;
	BlitTransZRemapXlatZReadPtr = NULL;

	delete BlitTransLucent75ZReadPtr;
	BlitTransLucent75ZReadPtr = NULL;

	delete BlitTransLucent50ZReadPtr;
	BlitTransLucent50ZReadPtr = NULL;

	delete BlitTransLucent25ZReadPtr;
	BlitTransLucent25ZReadPtr = NULL;

	delete BlitTransLucent75ZReadWarpPtr;
	BlitTransLucent75ZReadWarpPtr = NULL;

	delete BlitTransLucent50ZReadWarpPtr;
	BlitTransLucent50ZReadWarpPtr = NULL;

	delete BlitTransLucent25ZReadWarpPtr;
	BlitTransLucent25ZReadWarpPtr = NULL;

	delete BlitPlainXlatZReadWritePtr;
	BlitPlainXlatZReadWritePtr = NULL;

	delete BlitTransXlatZReadWritePtr;
	BlitTransXlatZReadWritePtr = NULL;

	delete BlitTransDarkenZReadWritePtr;
	BlitTransDarkenZReadWritePtr = NULL;

	delete BlitTransZRemapXlatZReadWritePtr;
	BlitTransZRemapXlatZReadWritePtr = NULL;

	delete BlitTransLucent75ZReadWritePtr;
	BlitTransLucent75ZReadWritePtr = NULL;

	delete BlitTransLucent50ZReadWritePtr;
	BlitTransLucent50ZReadWritePtr = NULL;

	delete BlitTransLucent25ZReadWritePtr;
	BlitTransLucent25ZReadWritePtr = NULL;

	delete BlitPlainXlatAlphaPtr;
	BlitPlainXlatAlphaPtr = NULL;

	delete BlitTransXlatAlphaPtr;
	BlitTransXlatAlphaPtr = NULL;

	delete BlitTransZRemapXlatAlphaPtr;
	BlitTransZRemapXlatAlphaPtr = NULL;

	delete BlitTransLucent75AlphaPtr;
	BlitTransLucent75AlphaPtr = NULL;

	delete BlitTransLucent50AlphaPtr;
	BlitTransLucent50AlphaPtr = NULL;

	delete BlitTransLucent25AlphaPtr;
	BlitTransLucent25AlphaPtr = NULL;

	delete BlitTranslucent50NonzeroAlphaPtr;
	BlitTranslucent50NonzeroAlphaPtr = NULL;

	delete BlitTranslucent50ZeroAlphaPtr;
	BlitTranslucent50ZeroAlphaPtr = NULL;

	delete BlitTransXlatWriteAlphaPtr;
	BlitTransXlatWriteAlphaPtr = NULL;

	delete BlitTransXlatMultWriteAlphaPtr;
	BlitTransXlatMultWriteAlphaPtr = NULL;

	delete BlitTranslucentWriteAlphaPtr;
	BlitTranslucentWriteAlphaPtr = NULL;

	delete BlitPlainXlatAlphaZReadPtr;
	BlitPlainXlatAlphaZReadPtr = NULL;

	delete BlitTransXlatAlphaZReadPtr;
	BlitTransXlatAlphaZReadPtr = NULL;

	delete BlitTransZRemapXlatAlphaZReadPtr;
	BlitTransZRemapXlatAlphaZReadPtr = NULL;

	delete BlitTransLucent75AlphaZReadPtr;
	BlitTransLucent75AlphaZReadPtr = NULL;

	delete BlitTransLucent50AlphaZReadPtr;
	BlitTransLucent50AlphaZReadPtr = NULL;

	delete BlitTransLucent25AlphaZReadPtr;
	BlitTransLucent25AlphaZReadPtr = NULL;

	delete BlitTransLucent75AlphaZReadWarpPtr;
	BlitTransLucent75AlphaZReadWarpPtr = NULL;

	delete BlitTransLucent50AlphaZReadWarpPtr;
	BlitTransLucent50AlphaZReadWarpPtr = NULL;

	delete BlitTransLucent25AlphaZReadWarpPtr;
	BlitTransLucent25AlphaZReadWarpPtr = NULL;

	delete BlitPlainXlatAlphaZReadWritePtr;
	BlitPlainXlatAlphaZReadWritePtr = NULL;

	delete BlitTransXlatAlphaZReadWritePtr;
	BlitTransXlatAlphaZReadWritePtr = NULL;

	delete BlitTransZRemapXlatAlphaZReadWritePtr;
	BlitTransZRemapXlatAlphaZReadWritePtr = NULL;

	delete BlitTransLucent75AlphaZReadWritePtr;
	BlitTransLucent75AlphaZReadWritePtr = NULL;

	delete BlitTransLucent50AlphaZReadWritePtr;
	BlitTransLucent50AlphaZReadWritePtr = NULL;

	delete BlitTransLucent25AlphaZReadWritePtr;
	BlitTransLucent25AlphaZReadWritePtr = NULL;

	delete RLETransBlitter;
	RLETransBlitter = NULL;

	delete RLEShadowBlitter;
	RLEShadowBlitter = NULL;

	delete RLERemapBlitter;
	RLERemapBlitter = NULL;

	delete RLETranslucent1Blitter;
	RLETranslucent1Blitter = NULL;

	delete RLETranslucent2Blitter;
	RLETranslucent2Blitter = NULL;

	delete RLETranslucent3Blitter;
	RLETranslucent3Blitter = NULL;

	delete RLEBlitTransXlatZReadPtr;
	RLEBlitTransXlatZReadPtr = NULL;

	delete RLEBlitTransZRemapXlatZReadPtr;
	RLEBlitTransZRemapXlatZReadPtr = NULL;

	delete RLEBlitTransDarkenZReadPtr;
	RLEBlitTransDarkenZReadPtr = NULL;

	delete RLEBlitTransLucent75ZReadPtr;
	RLEBlitTransLucent75ZReadPtr = NULL;

	delete RLEBlitTransLucent50ZReadPtr;
	RLEBlitTransLucent50ZReadPtr = NULL;

	delete RLEBlitTransLucent25ZReadPtr;
	RLEBlitTransLucent25ZReadPtr = NULL;

	delete RLEBlitTransLucent75ZReadWarpPtr;
	RLEBlitTransLucent75ZReadWarpPtr = NULL;

	delete RLEBlitTransLucent50ZReadWarpPtr;
	RLEBlitTransLucent50ZReadWarpPtr = NULL;

	delete RLEBlitTransLucent25ZReadWarpPtr;
	RLEBlitTransLucent25ZReadWarpPtr = NULL;

	delete RLEBlitTransXlatZReadWritePtr;
	RLEBlitTransXlatZReadWritePtr = NULL;

	delete RLEBlitTransZRemapXlatZReadWritePtr;
	RLEBlitTransZRemapXlatZReadWritePtr = NULL;

	delete RLEBlitTransDarkenZReadWritePtr;
	RLEBlitTransDarkenZReadWritePtr = NULL;

	delete RLEBlitTransLucent75ZReadWritePtr;
	RLEBlitTransLucent75ZReadWritePtr = NULL;

	delete RLEBlitTransLucent50ZReadWritePtr;
	RLEBlitTransLucent50ZReadWritePtr = NULL;

	delete RLEBlitTransLucent25ZReadWritePtr;
	RLEBlitTransLucent25ZReadWritePtr = NULL;

	delete RLEBlitTransXlatAlphaPtr;
	RLEBlitTransXlatAlphaPtr = NULL;

	delete RLEBlitTransZRemapXlatAlphaPtr;
	RLEBlitTransZRemapXlatAlphaPtr = NULL;

	delete RLEBlitTransLucent75AlphaPtr;
	RLEBlitTransLucent75AlphaPtr = NULL;

	delete RLEBlitTransLucent50AlphaPtr;
	RLEBlitTransLucent50AlphaPtr = NULL;

	delete RLEBlitTransLucent25AlphaPtr;
	RLEBlitTransLucent25AlphaPtr = NULL;

	delete RLEBlitTransXlatAlphaZReadPtr;
	RLEBlitTransXlatAlphaZReadPtr = NULL;

	delete RLEBlitTransZRemapXlatAlphaZReadPtr;
	RLEBlitTransZRemapXlatAlphaZReadPtr = NULL;

	delete RLEBlitTransLucent75AlphaZReadPtr;
	RLEBlitTransLucent75AlphaZReadPtr = NULL;

	delete RLEBlitTransLucent50AlphaZReadPtr;
	RLEBlitTransLucent50AlphaZReadPtr = NULL;

	delete RLEBlitTransLucent25AlphaZReadPtr;
	RLEBlitTransLucent25AlphaZReadPtr = NULL;

	delete RLEBlitTransLucent75AlphaZReadWarpPtr;
	RLEBlitTransLucent75AlphaZReadWarpPtr = NULL;

	delete RLEBlitTransLucent50AlphaZReadWarpPtr;
	RLEBlitTransLucent50AlphaZReadWarpPtr = NULL;

	delete RLEBlitTransLucent25AlphaZReadWarpPtr;
	RLEBlitTransLucent25AlphaZReadWarpPtr = NULL;

	delete RLEBlitTransXlatAlphaZReadWritePtr;
	RLEBlitTransXlatAlphaZReadWritePtr = NULL;

	delete RLEBlitTransZRemapXlatAlphaZReadWritePtr;
	RLEBlitTransZRemapXlatAlphaZReadWritePtr = NULL;

	delete RLEBlitTransLucent75AlphaZReadWritePtr;
	RLEBlitTransLucent75AlphaZReadWritePtr = NULL;

	delete RLEBlitTransLucent50AlphaZReadWritePtr;
	RLEBlitTransLucent50AlphaZReadWritePtr = NULL;

	delete RLEBlitTransLucent25AlphaZReadWritePtr;
	RLEBlitTransLucent25AlphaZReadWritePtr = NULL;
}
// FUNCTION: GAMEMD 0x00490B90
Blitter const * ConvertClass::Blitter_From_Flags(ShapeFlags_Type flags) const
{
	static ShapeFlags_Type z_read_flags = ShapeFlags_Type(SHAPE_ZREAD|SHAPE_ZGRAD);

	if (PlainBlitter == NULL) {
		((ConvertClass *)this)->Create_Blitters();
	}

	if (flags & SHAPE_REMAP) {

		if (flags & SHAPE_ZWRITE) {

			if (flags & SHAPE_ALPHA) {
				return(BlitTransZRemapXlatAlphaZReadWritePtr);
			}

			return(BlitTransZRemapXlatZReadWritePtr);
		}

		if (flags & z_read_flags) {

			if (flags & SHAPE_ALPHA) {
				return(BlitTransZRemapXlatAlphaZReadPtr);
			}

			return(BlitTransZRemapXlatZReadPtr);
		}

		if (flags & SHAPE_ALPHA) {
			return(BlitTransZRemapXlatAlphaPtr);
		}

		return(RemapBlitter);
	}

	switch (flags & (SHAPE_TRANSLUCENT25 | SHAPE_TRANSLUCENT50 | SHAPE_TRANSLUCENT75)) {
		case SHAPE_TRANSLUCENT25:

			if (flags & SHAPE_ZWRITE) {

				if (flags & SHAPE_ALPHA) {
					return(BlitTransLucent25AlphaZReadWritePtr);
				}

				return(BlitTransLucent25ZReadWritePtr);
			}

			if (flags & z_read_flags) {

				if (flags & SHAPE_PREDATOR) {

					if (flags & SHAPE_ALPHA) {
						return(BlitTransLucent25AlphaZReadWarpPtr);
					}

					return(BlitTransLucent25ZReadWarpPtr);
				}

				if (flags & SHAPE_ALPHA) {
					return(BlitTransLucent25AlphaZReadPtr);
				}

				return(BlitTransLucent25ZReadPtr);
			}

			if (flags & SHAPE_ALPHA) {
				return(BlitTransLucent25AlphaPtr);
			}

			return(Translucent3Blitter);

		case SHAPE_TRANSLUCENT50:

			if (flags & SHAPE_ZWRITE) {

				if (flags & SHAPE_ALPHA) {
					return(BlitTransLucent50AlphaZReadWritePtr);
				}

				return(BlitTransLucent50ZReadWritePtr);
			}

			if (flags & z_read_flags) {

				if (flags & SHAPE_PREDATOR) {

					if (flags & SHAPE_ALPHA) {
						return(BlitTransLucent50AlphaZReadWarpPtr);
					}

					return(BlitTransLucent50ZReadWarpPtr);
				}

				if (flags & SHAPE_ALPHA) {
					return(BlitTransLucent50AlphaZReadPtr);
				}

				return(BlitTransLucent50ZReadPtr);
			}

			if (flags & SHAPE_ALPHA) {
				return(BlitTransLucent50AlphaPtr);
			}

			if (flags & SHAPE_ZERO_ALPHA) {
				return(BlitTranslucent50ZeroAlphaPtr);
			}

			if (flags & SHAPE_NONZERO_ALPHA) {
				return(BlitTranslucent50NonzeroAlphaPtr);
			}

			return(Translucent2Blitter);

		case SHAPE_TRANSLUCENT75:

			if (flags & SHAPE_ZWRITE) {

				if (flags & SHAPE_ALPHA) {
					return(BlitTransLucent75AlphaZReadWritePtr);
				}

				return(BlitTransLucent75ZReadWritePtr);
			}

			if (flags & z_read_flags) {

				if (flags & SHAPE_PREDATOR) {

					if (flags & SHAPE_ALPHA) {
						return(BlitTransLucent75AlphaZReadWarpPtr);
					}

					return(BlitTransLucent75ZReadWarpPtr);
				}

				if (flags & SHAPE_ALPHA) {
					return(BlitTransLucent75AlphaZReadPtr);
				}

				return(BlitTransLucent75ZReadPtr);
			}

			if (flags & SHAPE_ALPHA) {
				return(BlitTransLucent75AlphaPtr);
			}

			return(Translucent1Blitter);
	}

	if (flags & SHAPE_DARKEN) {

		if (flags & SHAPE_ZWRITE) {
			return(BlitTransDarkenZReadWritePtr);
		}

		if (flags & z_read_flags) {
			return(BlitTransDarkenZReadPtr);
		}

		return(ShadowBlitter);
	}

	if (flags & SHAPE_NOTRANS) {

		if (flags & SHAPE_ZWRITE) {

			if (flags & SHAPE_ALPHA) {
				return(BlitTransXlatAlphaZReadWritePtr);
			}

			return(BlitTransXlatZReadWritePtr);
		}

		if (flags & z_read_flags) {

			if (flags & SHAPE_ALPHA) {
				return(BlitTransXlatAlphaZReadPtr);
			}

			return(BlitTransXlatZReadPtr);
		}

		if (flags & SHAPE_ALPHA) {
			return(BlitPlainXlatAlphaPtr);
		}

		return(PlainBlitter);
	}

	if (flags & SHAPE_ZWRITE) {

		if (flags & SHAPE_ALPHA) {
			return(BlitTransXlatAlphaZReadWritePtr);
		}

		return(BlitTransXlatZReadWritePtr);
	}

	if (flags & z_read_flags) {

		if (flags & SHAPE_ALPHA) {
			return(BlitTransXlatAlphaZReadPtr);
		}

		return(BlitTransXlatZReadPtr);
	}

	if (flags & SHAPE_ALPHA_WRITE) {
		return(BlitTransXlatWriteAlphaPtr);
	}

	if (flags & SHAPE_ALPHA_WRITE_MULT) {
		return(BlitTransXlatMultWriteAlphaPtr);
	}

	if (flags & SHAPE_ALPHA_BLEND) {
		return(BlitTranslucentWriteAlphaPtr);
	}

	if (flags & SHAPE_ALPHA) {
		return(BlitTransXlatAlphaPtr);
	}

	return(TransBlitter);
}

// FUNCTION: GAMEMD 0x00490E50
RLEBlitter const * ConvertClass::RLEBlitter_From_Flags(ShapeFlags_Type flags) const
{
	static ShapeFlags_Type z_read_flags = ShapeFlags_Type(SHAPE_ZREAD|SHAPE_ZGRAD);

	if (PlainBlitter == NULL) {
		((ConvertClass *)this)->Create_Blitters();
	}

	if (flags & SHAPE_REMAP) {

		if (flags & SHAPE_ZWRITE) {

			if (flags & SHAPE_ALPHA) {
				return(RLEBlitTransZRemapXlatAlphaZReadWritePtr);
			}

			return(RLEBlitTransZRemapXlatZReadWritePtr);
		}

		if (flags & z_read_flags) {

			if (flags & SHAPE_ALPHA) {
				return(RLEBlitTransZRemapXlatAlphaZReadPtr);
			}

			return(RLEBlitTransZRemapXlatZReadPtr);
		}

		if (flags & SHAPE_ALPHA) {
			return(RLEBlitTransZRemapXlatAlphaPtr);
		}

		return(RLERemapBlitter);
	}

	switch (flags & (SHAPE_TRANSLUCENT25 | SHAPE_TRANSLUCENT50 | SHAPE_TRANSLUCENT75)) {
		case SHAPE_TRANSLUCENT25:

			if (flags & SHAPE_ZWRITE) {

				if (flags & SHAPE_ALPHA) {
					return(RLEBlitTransLucent25AlphaZReadWritePtr);
				}

				return(RLEBlitTransLucent25ZReadWritePtr);
			}

			if (flags & z_read_flags) {
				if (flags & SHAPE_PREDATOR) {

					if (flags & SHAPE_ALPHA) {
						return(RLEBlitTransLucent25AlphaZReadWarpPtr);
					}

					return(RLEBlitTransLucent25ZReadWarpPtr);
				}

				if (flags & SHAPE_ALPHA) {
					return(RLEBlitTransLucent25AlphaZReadPtr);
				}

				return(RLEBlitTransLucent25ZReadPtr);
			}

			if (flags & SHAPE_ALPHA) {
				return(RLEBlitTransLucent25AlphaPtr);
			}

			return(RLETranslucent3Blitter);

		case SHAPE_TRANSLUCENT50:

			if (flags & SHAPE_ZWRITE) {

				if (flags & SHAPE_ALPHA) {
					return(RLEBlitTransLucent50AlphaZReadWritePtr);
				}

				return(RLEBlitTransLucent50ZReadWritePtr);
			}

			if (flags & z_read_flags) {

				if (flags & SHAPE_PREDATOR) {

					if (flags & SHAPE_ALPHA) {
						return(RLEBlitTransLucent50AlphaZReadWarpPtr);
					}

					return(RLEBlitTransLucent50ZReadWarpPtr);
				}

				if (flags & SHAPE_ALPHA) {
					return(RLEBlitTransLucent50AlphaZReadPtr);
				}

				return(RLEBlitTransLucent50ZReadPtr);
			}

			if (flags & SHAPE_ALPHA) {
				return(RLEBlitTransLucent50AlphaPtr);
			}

			return(RLETranslucent2Blitter);

		case SHAPE_TRANSLUCENT75:

			if (flags & SHAPE_ZWRITE) {

				if (flags & SHAPE_ALPHA) {
					return(RLEBlitTransLucent75AlphaZReadWritePtr);
				}

				return(RLEBlitTransLucent75ZReadWritePtr);
			}

			if (flags & z_read_flags) {

				if (flags & SHAPE_PREDATOR) {

					if (flags & SHAPE_ALPHA) {
						return(RLEBlitTransLucent75AlphaZReadWarpPtr);
					}

					return(RLEBlitTransLucent75ZReadWarpPtr);
				}

				if (flags & SHAPE_ALPHA) {
					return(RLEBlitTransLucent75AlphaZReadPtr);
				}

				return(RLEBlitTransLucent75ZReadPtr);
			}

			if (flags & SHAPE_ALPHA) {
				return(RLEBlitTransLucent75AlphaPtr);
			}

			return(RLETranslucent1Blitter);
	}

	if (flags & SHAPE_DARKEN) {

		if (flags & SHAPE_ZWRITE) {
			return(RLEBlitTransDarkenZReadWritePtr);
		}

		if (flags & z_read_flags) {
			return(RLEBlitTransDarkenZReadPtr);
		}

		return(RLEShadowBlitter);
	}

	// No plain RLE blitter is returned here: shapes drawn through this path must not
	// be RLE compressed.
	if (flags & SHAPE_NOTRANS) {

		if (flags & SHAPE_ZWRITE) {

			if (flags & SHAPE_ALPHA) {
				return(RLEBlitTransXlatAlphaZReadWritePtr);
			}

			return(RLEBlitTransXlatZReadWritePtr);
		}

		if (flags & z_read_flags) {

			if (flags & SHAPE_ALPHA) {
				return(RLEBlitTransXlatAlphaZReadPtr);
			}

			return(RLEBlitTransXlatZReadPtr);
		}

		if (flags & SHAPE_ALPHA) {
			return(RLEBlitTransXlatAlphaPtr);
		}

		return(RLETransBlitter);

	}

	if (flags & SHAPE_ZWRITE) {

		if (flags & SHAPE_ALPHA) {
			return(RLEBlitTransXlatAlphaZReadWritePtr);
		}

		return(RLEBlitTransXlatZReadWritePtr);
	}

	if (flags & z_read_flags) {

		if (flags & SHAPE_ALPHA) {
			return(RLEBlitTransXlatAlphaZReadPtr);
		}

		return(RLEBlitTransXlatZReadPtr);
	}

	if (flags & SHAPE_ALPHA) {
		return(RLEBlitTransXlatAlphaPtr);
	}

	return(RLETransBlitter);
}

// FUNCTION: GAMEMD 0x00491100
void ConvertClass::Reinitialize_Hicolor_Tables(int redleft, int redright, int greenleft, int greenright, int blueleft, int blueright)
{
	for (int i = 0; i < Drawers.Count(); i++) {
		ConvertClass * converter = Drawers[i];
		if (converter->Bytes_Per_Pixel() == 2) {
			unsigned short * table = (unsigned short *)converter->IntensityTranslator;
			for (int index = 0; index < 256; index++) {
				unsigned short color = table[index];

				RGBClass rgb;
				rgb.Set_Blue((color >> redright) << redleft);
				rgb.Set_Green((color >> greenright) << greenleft);
				rgb.Set_Red((color >> blueright) << blueleft);

				table[index] = DSurface::Build_Hicolor_Pixel(rgb.Get_Blue(), rgb.Get_Green(), rgb.Get_Red());
			}

			converter->HalfbrightMask = DSurface::Get_Halfbright_Mask();
			converter->QuarterbrightMask = DSurface::Get_Quarterbright_Mask();

			converter->Destroy_Blitters();
			converter->Create_Blitters();
		}
	}
}


// TEMPLATE: GAMEMD 0x004912B0
// ?BlitForward@?$BlitTransXlat@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00491300
// ?BlitBackward@?$BlitTransXlat@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00491330
// ?Blit_Copy_Tinted@?$BlitTransXlat@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00491360
// ?Blit_Move_Tinted@?$BlitTransXlat@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00491390
// ?Clear@?$DynamicVectorClass@PAVConvertClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x004913C0
// ?ID@?$DynamicVectorClass@PAVConvertClass@@@@UAEHPBQAVConvertClass@@@Z
// TEMPLATE: GAMEMD 0x004913E0
// ?GetItem@?$VectorClass@PAVConvertClass@@@@UBEPAVConvertClass@@H@Z

// TEMPLATE: GAMEMD 0x004913F0
// ?BlitForward@?$BlitPlainXlat@E@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00491430
// ?BlitBackward@?$BlitPlainXlat@E@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00491460
// ?Blit_Copy_Tinted@?$BlitPlainXlat@E@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00491490
// ?Blit_Move_Tinted@?$BlitPlainXlat@E@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x004914C0
// ?BlitForward@?$BlitTransXlat@E@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00491500
// ?BlitBackward@?$BlitTransXlat@E@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00491530
// ?Blit_Copy_Tinted@?$BlitTransXlat@E@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00491560
// ?Blit_Move_Tinted@?$BlitTransXlat@E@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00491590
// ?BlitForward@?$BlitTransZRemapXlat@E@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x004915E0
// ?BlitBackward@?$BlitTransZRemapXlat@E@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00491610
// ?Blit_Copy_Tinted@?$BlitTransZRemapXlat@E@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00491640
// ?Blit_Move_Tinted@?$BlitTransZRemapXlat@E@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00491670
// ?BlitForward@?$BlitTransRemapDest@E@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x004916B0
// ?BlitBackward@?$BlitTransRemapDest@E@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004916E0
// ?Blit_Copy_Tinted@?$BlitTransRemapDest@E@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00491710
// ?Blit_Move_Tinted@?$BlitTransRemapDest@E@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00491740
// ?BlitForward@?$BlitTransRemapXlat@E@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00491790
// ?BlitBackward@?$BlitTransRemapXlat@E@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004917C0
// ?Blit_Copy_Tinted@?$BlitTransRemapXlat@E@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x004917F0
// ?Blit_Move_Tinted@?$BlitTransRemapXlat@E@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00491820
// ?Blit@?$RLEBlitTransXlat@E@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x004918A0
// ?Blit_Copy_Tinted@?$RLEBlitTransXlat@E@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x004918E0
// ?Blit@?$RLEBlitTransZRemapXlat@E@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00491970
// ?Blit_Copy_Tinted@?$RLEBlitTransZRemapXlat@E@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x004919B0
// ?Blit@?$RLEBlitTransRemapDest@E@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00491A30
// ?Blit_Copy_Tinted@?$RLEBlitTransRemapDest@E@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00491A70
// ?Blit@?$RLEBlitTransRemapXlat@E@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00491B00
// ?Blit_Copy_Tinted@?$RLEBlitTransRemapXlat@E@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00491B40
// ?Blit@?$RLEBlitTransXlatZRead@E@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00491C10
// ?Blit_Copy_Tinted@?$RLEBlitTransXlatZRead@E@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00491C50
// ?Blit@?$RLEBlitTransZRemapXlatZRead@E@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00491D50
// ?Blit_Copy_Tinted@?$RLEBlitTransZRemapXlatZRead@E@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00491D90
// ?Blit@?$RLEBlitTransRemapDestZRead@E@@UBEXPAXPBXHHH00HH0@Z

// TEMPLATE: GAMEMD 0x00491E60
// ?Blit_Copy_Tinted@?$RLEBlitTransRemapDestZRead@E@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00491EA0
// ?Blit@?$RLEBlitTransRemapXlatZRead@E@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00491F90
// ?Blit_Copy_Tinted@?$RLEBlitTransRemapXlatZRead@E@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00491FD0
// ?Blit@?$RLEBlitTransXlatZReadWrite@E@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x004920C0
// ?Blit_Copy_Tinted@?$RLEBlitTransXlatZReadWrite@E@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00492100
// ?Blit@?$RLEBlitTransZRemapXlatZReadWrite@E@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00492210
// ?Blit_Copy_Tinted@?$RLEBlitTransZRemapXlatZReadWrite@E@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00492250
// ?Blit@?$RLEBlitTransRemapDestZReadWrite@E@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00492330
// ?Blit_Copy_Tinted@?$RLEBlitTransRemapDestZReadWrite@E@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00492370
// ?Blit@?$RLEBlitTransRemapXlatZReadWrite@E@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00492480
// ?Blit_Copy_Tinted@?$RLEBlitTransRemapXlatZReadWrite@E@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x004924C0
// ?BlitForward@?$BlitPlainXlat@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00492500
// ?BlitBackward@?$BlitPlainXlat@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00492530
// ?Blit_Copy_Tinted@?$BlitPlainXlat@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00492560
// ?Blit_Move_Tinted@?$BlitPlainXlat@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00492590
// ?BlitForward@?$BlitTransZRemapXlat@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x004925E0
// ?BlitBackward@?$BlitTransZRemapXlat@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00492610
// ?Blit_Copy_Tinted@?$BlitTransZRemapXlat@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00492640
// ?Blit_Move_Tinted@?$BlitTransZRemapXlat@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00492670
// ?BlitForward@?$BlitTransDarken@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x004926B0
// ?BlitBackward@?$BlitTransDarken@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004926E0
// ?Blit_Copy_Tinted@?$BlitTransDarken@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00492710
// ?Blit_Move_Tinted@?$BlitTransDarken@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00492740
// ?BlitForward@?$BlitTransLucent75@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x004927A0
// ?BlitBackward@?$BlitTransLucent75@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004927D0
// ?Blit_Copy_Tinted@?$BlitTransLucent75@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00492800
// ?Blit_Move_Tinted@?$BlitTransLucent75@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00492890
// ?BlitBackward@?$BlitTransLucent50@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004928C0
// ?Blit_Copy_Tinted@?$BlitTransLucent50@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x004928F0
// ?Blit_Move_Tinted@?$BlitTransLucent50@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00492920
// ?BlitForward@?$BlitTransLucent25@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00492980
// ?BlitBackward@?$BlitTransLucent25@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004929B0
// ?Blit_Copy_Tinted@?$BlitTransLucent25@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x004929E0
// ?Blit_Move_Tinted@?$BlitTransLucent25@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00492A10
// ?BlitForward@?$BlitPlainXlatZRead@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00492A70
// ?BlitBackward@?$BlitPlainXlatZRead@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00492AA0
// ?Blit_Copy_Tinted@?$BlitPlainXlatZRead@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00492AD0
// ?Blit_Move_Tinted@?$BlitPlainXlatZRead@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00492B00
// ?BlitForward@?$BlitTransXlatZRead@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00492B70
// ?BlitBackward@?$BlitTransXlatZRead@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00492BA0
// ?Blit_Copy_Tinted@?$BlitTransXlatZRead@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00492BD0
// ?Blit_Move_Tinted@?$BlitTransXlatZRead@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00492C00
// ?BlitForward@?$BlitTransZRemapXlatZRead@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00492C90
// ?BlitBackward@?$BlitTransZRemapXlatZRead@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00492CC0
// ?Blit_Copy_Tinted@?$BlitTransZRemapXlatZRead@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00492CF0
// ?Blit_Move_Tinted@?$BlitTransZRemapXlatZRead@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00492D20
// ?BlitForward@?$BlitTransDarkenZRead@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00492D80
// ?BlitBackward@?$BlitTransDarkenZRead@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00492DB0
// ?Blit_Copy_Tinted@?$BlitTransDarkenZRead@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00492DE0
// ?Blit_Move_Tinted@?$BlitTransDarkenZRead@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00492E10
// ?BlitForward@?$BlitTransLucent75ZRead@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00492EA0
// ?BlitBackward@?$BlitTransLucent75ZRead@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00492ED0
// ?Blit_Copy_Tinted@?$BlitTransLucent75ZRead@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00492F00
// ?Blit_Move_Tinted@?$BlitTransLucent75ZRead@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00492F30
// ?BlitForward@?$BlitTransLucent50ZRead@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00492FC0
// ?BlitBackward@?$BlitTransLucent50ZRead@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00492FF0
// ?Blit_Copy_Tinted@?$BlitTransLucent50ZRead@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00493020
// ?Blit_Move_Tinted@?$BlitTransLucent50ZRead@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00493050
// ?BlitForward@?$BlitTransLucent25ZRead@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x004930E0
// ?BlitBackward@?$BlitTransLucent25ZRead@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00493110
// ?Blit_Copy_Tinted@?$BlitTransLucent25ZRead@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00493140
// ?Blit_Move_Tinted@?$BlitTransLucent25ZRead@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00493170
// ?BlitForward@?$BlitTransLucent75ZReadWarp@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00493210
// ?BlitBackward@?$BlitTransLucent75ZReadWarp@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00493240
// ?Blit_Copy_Tinted@?$BlitTransLucent75ZReadWarp@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00493270
// ?Blit_Move_Tinted@?$BlitTransLucent75ZReadWarp@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x004932A0
// ?BlitForward@?$BlitTransLucent50ZReadWarp@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00493340
// ?BlitBackward@?$BlitTransLucent50ZReadWarp@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00493370
// ?Blit_Copy_Tinted@?$BlitTransLucent50ZReadWarp@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x004933A0
// ?Blit_Move_Tinted@?$BlitTransLucent50ZReadWarp@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x004933D0
// ?BlitForward@?$BlitTransLucent25ZReadWarp@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00493470
// ?BlitBackward@?$BlitTransLucent25ZReadWarp@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004934A0
// ?Blit_Copy_Tinted@?$BlitTransLucent25ZReadWarp@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x004934D0
// ?Blit_Move_Tinted@?$BlitTransLucent25ZReadWarp@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00493500
// ?BlitForward@?$BlitPlainXlatZReadWrite@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00493570
// ?BlitBackward@?$BlitPlainXlatZReadWrite@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004935A0
// ?Blit_Copy_Tinted@?$BlitPlainXlatZReadWrite@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x004935D0
// ?Blit_Move_Tinted@?$BlitPlainXlatZReadWrite@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00493600
// ?BlitForward@?$BlitTransXlatZReadWrite@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00493680
// ?BlitBackward@?$BlitTransXlatZReadWrite@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004936B0
// ?Blit_Copy_Tinted@?$BlitTransXlatZReadWrite@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x004936E0
// ?Blit_Move_Tinted@?$BlitTransXlatZReadWrite@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00493710
// ?BlitForward@?$BlitTransZRemapXlatZReadWrite@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x004937A0
// ?BlitBackward@?$BlitTransZRemapXlatZReadWrite@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004937D0
// ?Blit_Copy_Tinted@?$BlitTransZRemapXlatZReadWrite@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00493800
// ?Blit_Move_Tinted@?$BlitTransZRemapXlatZReadWrite@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00493830
// ?BlitForward@?$BlitTransDarkenZReadWrite@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x004938A0
// ?BlitBackward@?$BlitTransDarkenZReadWrite@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004938D0
// ?Blit_Copy_Tinted@?$BlitTransDarkenZReadWrite@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00493900
// ?Blit_Move_Tinted@?$BlitTransDarkenZReadWrite@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00493930
// ?BlitForward@?$BlitTransLucent75ZReadWrite@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x004939D0
// ?BlitBackward@?$BlitTransLucent75ZReadWrite@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00493A00
// ?Blit_Copy_Tinted@?$BlitTransLucent75ZReadWrite@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00493A30
// ?Blit_Move_Tinted@?$BlitTransLucent75ZReadWrite@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00493A60
// ?BlitForward@?$BlitTransLucent50ZReadWrite@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00493B00
// ?BlitBackward@?$BlitTransLucent50ZReadWrite@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00493B30
// ?Blit_Copy_Tinted@?$BlitTransLucent50ZReadWrite@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00493B60
// ?Blit_Move_Tinted@?$BlitTransLucent50ZReadWrite@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00493B90
// ?BlitForward@?$BlitTransLucent25ZReadWrite@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00493C30
// ?BlitBackward@?$BlitTransLucent25ZReadWrite@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00493C60
// ?Blit_Copy_Tinted@?$BlitTransLucent25ZReadWrite@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00493C90
// ?Blit_Move_Tinted@?$BlitTransLucent25ZReadWrite@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00493CC0
// ?BlitForward@?$BlitPlainXlatAlpha@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00493D60
// ?BlitBackward@?$BlitPlainXlatAlpha@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00493D90
// ?Blit_Copy_Tinted@?$BlitPlainXlatAlpha@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00493DC0
// ?Blit_Move_Tinted@?$BlitPlainXlatAlpha@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00493DF0
// ?BlitForward@?$BlitTransXlatAlpha@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00493EA0
// ?BlitBackward@?$BlitTransXlatAlpha@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00493ED0
// ?Blit_Copy_Tinted@?$BlitTransXlatAlpha@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00493F00
// ?Blit_Move_Tinted@?$BlitTransXlatAlpha@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00493F30
// ?BlitForward@?$BlitTransZRemapXlatAlpha@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00493FF0
// ?BlitBackward@?$BlitTransZRemapXlatAlpha@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00494020
// ?Blit_Copy_Tinted@?$BlitTransZRemapXlatAlpha@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00494050
// ?Blit_Move_Tinted@?$BlitTransZRemapXlatAlpha@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00494080
// ?BlitForward@?$BlitTransLucent75Alpha@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00494150
// ?BlitBackward@?$BlitTransLucent75Alpha@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00494180
// ?Blit_Copy_Tinted@?$BlitTransLucent75Alpha@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x004941B0
// ?Blit_Move_Tinted@?$BlitTransLucent75Alpha@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x004941E0
// ?BlitForward@?$BlitTransLucent50Alpha@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x004942A0
// ?BlitBackward@?$BlitTransLucent50Alpha@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004942D0
// ?Blit_Copy_Tinted@?$BlitTransLucent50Alpha@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00494300
// ?Blit_Move_Tinted@?$BlitTransLucent50Alpha@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00494330
// ?BlitForward@?$BlitTransLucent25Alpha@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00494400
// ?BlitBackward@?$BlitTransLucent25Alpha@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00494430
// ?Blit_Copy_Tinted@?$BlitTransLucent25Alpha@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00494460
// ?Blit_Move_Tinted@?$BlitTransLucent25Alpha@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00494490
// ?BlitForward@?$BlitTransXlatWriteAlpha@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00494500
// ?BlitBackward@?$BlitTransXlatWriteAlpha@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00494530
// ?Blit_Copy_Tinted@?$BlitTransXlatWriteAlpha@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00494560
// ?Blit_Move_Tinted@?$BlitTransXlatWriteAlpha@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00494590
// ?BlitForward@?$BlitTransXlatMultWriteAlpha@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00494600
// ?BlitBackward@?$BlitTransXlatMultWriteAlpha@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00494630
// ?Blit_Copy_Tinted@?$BlitTransXlatMultWriteAlpha@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00494660
// ?Blit_Move_Tinted@?$BlitTransXlatMultWriteAlpha@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00494690
// ?BlitForward@?$BlitTranslucentWriteAlpha@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00494890
// ?BlitBackward@?$BlitTranslucentWriteAlpha@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004948C0
// ?Blit_Copy_Tinted@?$BlitTranslucentWriteAlpha@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x004948F0
// ?Blit_Move_Tinted@?$BlitTranslucentWriteAlpha@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00494920
// ?BlitForward@?$BlitTranslucent50NonzeroAlpha@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x004949B0
// ?BlitBackward@?$BlitTranslucent50NonzeroAlpha@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004949E0
// ?Blit_Copy_Tinted@?$BlitTranslucent50NonzeroAlpha@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00494A10
// ?Blit_Move_Tinted@?$BlitTranslucent50NonzeroAlpha@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00494A40
// ?BlitForward@?$BlitTranslucent50ZeroAlpha@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00494AD0
// ?BlitBackward@?$BlitTranslucent50ZeroAlpha@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00494B00
// ?Blit_Copy_Tinted@?$BlitTranslucent50ZeroAlpha@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00494B30
// ?Blit_Move_Tinted@?$BlitTranslucent50ZeroAlpha@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00494B60
// ?BlitForward@?$BlitTransXlatAlphaZRead@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00494C40
// ?Blit_Copy_Tinted@?$BlitTransXlatAlphaZRead@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00494D20
// ?BlitBackward@?$BlitTransXlatAlphaZRead@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00494D50
// ?Blit_Move_Tinted@?$BlitTransXlatAlphaZRead@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00494D90
// ?BlitForward@?$BlitTransZRemapXlatAlphaZRead@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00494E90
// ?BlitBackward@?$BlitTransZRemapXlatAlphaZRead@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00494EC0
// ?Blit_Copy_Tinted@?$BlitTransZRemapXlatAlphaZRead@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00494EF0
// ?Blit_Move_Tinted@?$BlitTransZRemapXlatAlphaZRead@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00494F20
// ?BlitForward@?$BlitTransLucent75AlphaZRead@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00495030
// ?BlitBackward@?$BlitTransLucent75AlphaZRead@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00495060
// ?Blit_Copy_Tinted@?$BlitTransLucent75AlphaZRead@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00495090
// ?Blit_Move_Tinted@?$BlitTransLucent75AlphaZRead@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x004950C0
// ?BlitForward@?$BlitTransLucent50AlphaZRead@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x004951C0
// ?BlitBackward@?$BlitTransLucent50AlphaZRead@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004951F0
// ?Blit_Copy_Tinted@?$BlitTransLucent50AlphaZRead@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00495220
// ?Blit_Move_Tinted@?$BlitTransLucent50AlphaZRead@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00495250
// ?BlitForward@?$BlitTransLucent25AlphaZRead@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00495360
// ?BlitBackward@?$BlitTransLucent25AlphaZRead@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00495390
// ?Blit_Copy_Tinted@?$BlitTransLucent25AlphaZRead@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x004953C0
// ?Blit_Move_Tinted@?$BlitTransLucent25AlphaZRead@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x004953F0
// ?BlitForward@?$BlitTransLucent75AlphaZReadWarp@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00495500
// ?BlitBackward@?$BlitTransLucent75AlphaZReadWarp@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00495530
// ?Blit_Copy_Tinted@?$BlitTransLucent75AlphaZReadWarp@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00495560
// ?Blit_Move_Tinted@?$BlitTransLucent75AlphaZReadWarp@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00495590
// ?BlitForward@?$BlitTransLucent50AlphaZReadWarp@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x004956A0
// ?BlitBackward@?$BlitTransLucent50AlphaZReadWarp@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004956D0
// ?Blit_Copy_Tinted@?$BlitTransLucent50AlphaZReadWarp@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00495700
// ?Blit_Move_Tinted@?$BlitTransLucent50AlphaZReadWarp@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00495730
// ?BlitForward@?$BlitTransLucent25AlphaZReadWarp@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00495840
// ?BlitBackward@?$BlitTransLucent25AlphaZReadWarp@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00495870
// ?Blit_Copy_Tinted@?$BlitTransLucent25AlphaZReadWarp@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x004958A0
// ?Blit_Move_Tinted@?$BlitTransLucent25AlphaZReadWarp@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x004958D0
// ?BlitForward@?$BlitTransXlatAlphaZReadWrite@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x004959C0
// ?BlitBackward@?$BlitTransXlatAlphaZReadWrite@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x004959F0
// ?Blit_Copy_Tinted@?$BlitTransXlatAlphaZReadWrite@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00495A20
// ?Blit_Move_Tinted@?$BlitTransXlatAlphaZReadWrite@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00495A50
// ?BlitForward@?$BlitTransZRemapXlatAlphaZReadWrite@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00495B30
// ?BlitBackward@?$BlitTransZRemapXlatAlphaZReadWrite@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00495B60
// ?Blit_Copy_Tinted@?$BlitTransZRemapXlatAlphaZReadWrite@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00495B90
// ?Blit_Move_Tinted@?$BlitTransZRemapXlatAlphaZReadWrite@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00495BC0
// ?BlitForward@?$BlitTransLucent75AlphaZReadWrite@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00495CD0
// ?BlitBackward@?$BlitTransLucent75AlphaZReadWrite@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00495D00
// ?Blit_Copy_Tinted@?$BlitTransLucent75AlphaZReadWrite@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00495D30
// ?Blit_Move_Tinted@?$BlitTransLucent75AlphaZReadWrite@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00495D60
// ?BlitForward@?$BlitTransLucent50AlphaZReadWrite@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00495E70
// ?BlitBackward@?$BlitTransLucent50AlphaZReadWrite@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00495EA0
// ?Blit_Copy_Tinted@?$BlitTransLucent50AlphaZReadWrite@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00495ED0
// ?Blit_Move_Tinted@?$BlitTransLucent50AlphaZReadWrite@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x00495F00
// ?BlitForward@?$BlitTransLucent25AlphaZReadWrite@G@@UBEXPAXPBXHH00HH@Z
// TEMPLATE: GAMEMD 0x00496010
// ?BlitBackward@?$BlitTransLucent25AlphaZReadWrite@G@@UBEXPAXPBXHH00H@Z
// TEMPLATE: GAMEMD 0x00496040
// ?Blit_Copy_Tinted@?$BlitTransLucent25AlphaZReadWrite@G@@UBEXPAXPBXHH00HHG@Z
// TEMPLATE: GAMEMD 0x00496070
// ?Blit_Move_Tinted@?$BlitTransLucent25AlphaZReadWrite@G@@UBEXPAXPBXHH00HG@Z

// TEMPLATE: GAMEMD 0x004960A0
// ?Blit@?$RLEBlitTransXlat@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00496130
// ?Blit_Copy_Tinted@?$RLEBlitTransXlat@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00496170
// ?Blit@?$RLEBlitTransZRemapXlat@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00496210
// ?Blit_Copy_Tinted@?$RLEBlitTransZRemapXlat@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00496250
// ?Blit@?$RLEBlitTransDarken@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x004962D0
// ?Blit_Copy_Tinted@?$RLEBlitTransDarken@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00496310
// ?Blit@?$RLEBlitTransLucent75@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x004963B0
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent75@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x004963F0
// ?Blit@?$RLEBlitTransLucent50@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00496490
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent50@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x004964D0
// ?Blit@?$RLEBlitTransLucent25@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00496570
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent25@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x004965B0
// ?Blit@?$RLEBlitTransXlatZRead@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00496690
// ?Blit_Copy_Tinted@?$RLEBlitTransXlatZRead@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x004966D0
// ?Blit@?$RLEBlitTransZRemapXlatZRead@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x004967E0
// ?Blit_Copy_Tinted@?$RLEBlitTransZRemapXlatZRead@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00496820
// ?Blit@?$RLEBlitTransDarkenZRead@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x004968F0
// ?Blit_Copy_Tinted@?$RLEBlitTransDarkenZRead@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00496930
// ?Blit@?$RLEBlitTransLucent75ZRead@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00496A40
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent75ZRead@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00496A80
// ?Blit@?$RLEBlitTransLucent50ZRead@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00496B80
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent50ZRead@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00496BC0
// ?Blit@?$RLEBlitTransLucent25ZRead@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00496CD0
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent25ZRead@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00496D10
// ?Blit@?$RLEBlitTransLucent75ZReadWarp@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00496E20
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent75ZReadWarp@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00496E60
// ?Blit@?$RLEBlitTransLucent50ZReadWarp@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00496F70
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent50ZReadWarp@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00496FB0
// ?Blit@?$RLEBlitTransLucent25ZReadWarp@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x004970C0
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent25ZReadWarp@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00497100
// ?Blit@?$RLEBlitTransXlatZReadWrite@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x004971F0
// ?Blit_Copy_Tinted@?$RLEBlitTransXlatZReadWrite@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00497230
// ?Blit@?$RLEBlitTransZRemapXlatZReadWrite@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00497350
// ?Blit_Copy_Tinted@?$RLEBlitTransZRemapXlatZReadWrite@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00497390
// ?Blit@?$RLEBlitTransDarkenZReadWrite@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00497470
// ?Blit_Copy_Tinted@?$RLEBlitTransDarkenZReadWrite@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x004974B0
// ?Blit@?$RLEBlitTransLucent75ZReadWrite@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x004975D0
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent75ZReadWrite@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00497610
// ?Blit@?$RLEBlitTransLucent50ZReadWrite@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00497720
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent50ZReadWrite@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00497760
// ?Blit@?$RLEBlitTransLucent25ZReadWrite@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00497880
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent25ZReadWrite@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x004978C0
// ?Blit@?$RLEBlitTransXlatAlpha@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x004979D0
// ?Blit_Copy_Tinted@?$RLEBlitTransXlatAlpha@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00497A10
// ?Blit@?$RLEBlitTransZRemapXlatAlpha@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00497B40
// ?Blit_Copy_Tinted@?$RLEBlitTransZRemapXlatAlpha@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00497B80
// ?Blit@?$RLEBlitTransLucent75Alpha@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00497CB0
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent75Alpha@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00497CF0
// ?Blit@?$RLEBlitTransLucent50Alpha@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00497E20
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent50Alpha@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00497E60
// ?Blit@?$RLEBlitTransLucent25Alpha@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00497F90
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent25Alpha@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00497FD0
// ?Blit@?$RLEBlitTransXlatAlphaZRead@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00498150
// ?Blit_Copy_Tinted@?$RLEBlitTransXlatAlphaZRead@G@@UBEXPAXPBXHHH00HH0G@Z
// TEMPLATE: GAMEMD 0x004982E0
// ?Blit@?$RLEBlitTransZRemapXlatAlphaZRead@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00498490
// ?Blit_Copy_Tinted@?$RLEBlitTransZRemapXlatAlphaZRead@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x004984D0
// ?Blit@?$RLEBlitTransLucent75AlphaZRead@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00498690
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent75AlphaZRead@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x004986D0
// ?Blit@?$RLEBlitTransLucent50AlphaZRead@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00498880
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent50AlphaZRead@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x004988C0
// ?Blit@?$RLEBlitTransLucent25AlphaZRead@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00498A80
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent25AlphaZRead@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00498AC0
// ?Blit@?$RLEBlitTransLucent75AlphaZReadWarp@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00498C90
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent75AlphaZReadWarp@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00498CD0
// ?Blit@?$RLEBlitTransLucent50AlphaZReadWarp@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00498E90
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent50AlphaZReadWarp@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00498ED0
// ?Blit@?$RLEBlitTransLucent25AlphaZReadWarp@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x004990A0
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent25AlphaZReadWarp@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x004990E0
// ?Blit@?$RLEBlitTransXlatAlphaZReadWrite@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00499280
// ?Blit_Copy_Tinted@?$RLEBlitTransXlatAlphaZReadWrite@G@@UBEXPAXPBXHHH00HH0G@Z
// TEMPLATE: GAMEMD 0x00499430
// ?Blit@?$RLEBlitTransZRemapXlatAlphaZReadWrite@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00499610
// ?Blit_Copy_Tinted@?$RLEBlitTransZRemapXlatAlphaZReadWrite@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00499650
// ?Blit@?$RLEBlitTransLucent75AlphaZReadWrite@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00499820
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent75AlphaZReadWrite@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00499860
// ?Blit@?$RLEBlitTransLucent50AlphaZReadWrite@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00499A50
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent50AlphaZReadWrite@G@@UBEXPAXPBXHHH00HH0G@Z

// TEMPLATE: GAMEMD 0x00499A90
// ?Blit@?$RLEBlitTransLucent25AlphaZReadWrite@G@@UBEXPAXPBXHHH00HH0@Z
// TEMPLATE: GAMEMD 0x00499C60
// ?Blit_Copy_Tinted@?$RLEBlitTransLucent25AlphaZReadWrite@G@@UBEXPAXPBXHHH00HH0G@Z

// SYNTHETIC: GAMEMD 0x00499CA0
// ??_G?$BlitTransXlat@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499CC0
// ??_GBlitter@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499CE0
// ??_G?$BlitPlainXlat@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499D00
// ??_G?$BlitTransXlat@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499D20
// ??_G?$BlitTransZRemapXlat@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499D40
// ??_G?$BlitTransRemapDest@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499D60
// ??_G?$BlitTransRemapXlat@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499D80
// ??_G?$RLEBlitTransXlat@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499DA0
// ??_GRLEBlitter@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499DC0
// ??_G?$RLEBlitTransZRemapXlat@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499DE0
// ??_G?$RLEBlitTransRemapDest@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499E00
// ??_G?$RLEBlitTransRemapXlat@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499E20
// ??_G?$RLEBlitTransXlatZRead@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499E40
// ??_G?$RLEBlitTransZRemapXlatZRead@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499E60
// ??_G?$RLEBlitTransRemapDestZRead@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499E80
// ??_G?$RLEBlitTransRemapXlatZRead@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499EA0
// ??_G?$RLEBlitTransXlatZReadWrite@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499EC0
// ??_G?$RLEBlitTransZRemapXlatZReadWrite@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499EE0
// ??_G?$RLEBlitTransRemapDestZReadWrite@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499F00
// ??_G?$RLEBlitTransRemapXlatZReadWrite@E@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499F20
// ??_G?$BlitPlainXlat@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499F40
// ??_G?$BlitTransZRemapXlat@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499F60
// ??_G?$BlitTransDarken@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499F80
// ??_G?$BlitTransLucent75@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499FA0
// ??_G?$BlitTransLucent50@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499FC0
// ??_G?$BlitTransLucent25@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00499FE0
// ??_G?$BlitPlainXlatZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A000
// ??_G?$BlitTransXlatZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A020
// ??_G?$BlitTransZRemapXlatZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A040
// ??_G?$BlitTransDarkenZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A060
// ??_G?$BlitTransLucent75ZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A080
// ??_G?$BlitTransLucent50ZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A0A0
// ??_G?$BlitTransLucent25ZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A0C0
// ??_G?$BlitTransLucent75ZReadWarp@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A0E0
// ??_G?$BlitTransLucent50ZReadWarp@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A100
// ??_G?$BlitTransLucent25ZReadWarp@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A120
// ??_G?$BlitPlainXlatZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A140
// ??_G?$BlitTransXlatZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A160
// ??_G?$BlitTransZRemapXlatZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A180
// ??_G?$BlitTransDarkenZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A1A0
// ??_G?$BlitTransLucent75ZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A1C0
// ??_G?$BlitTransLucent50ZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A1E0
// ??_G?$BlitTransLucent25ZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A200
// ??_G?$BlitPlainXlatAlpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A240
// ??_G?$BlitTransXlatAlpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A280
// ??_G?$BlitTransZRemapXlatAlpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A2C0
// ??_G?$BlitTransLucent75Alpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A300
// ??_G?$BlitTransLucent50Alpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A340
// ??_G?$BlitTransLucent25Alpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A380
// ??_G?$BlitTransXlatWriteAlpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A3A0
// ??_G?$BlitTransXlatMultWriteAlpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A3C0
// ??_G?$BlitTranslucentWriteAlpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A3E0
// ??_G?$BlitTranslucent50NonzeroAlpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A400
// ??_G?$BlitTranslucent50ZeroAlpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A420
// ??_G?$BlitTransXlatAlphaZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A460
// ??_G?$BlitTransZRemapXlatAlphaZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A4A0
// ??_G?$BlitTransLucent75AlphaZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A4E0
// ??_G?$BlitTransLucent50AlphaZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A520
// ??_G?$BlitTransLucent25AlphaZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A560
// ??_G?$BlitTransLucent75AlphaZReadWarp@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A5A0
// ??_G?$BlitTransLucent50AlphaZReadWarp@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A5E0
// ??_G?$BlitTransLucent25AlphaZReadWarp@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A620
// ??_G?$BlitTransXlatAlphaZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A660
// ??_G?$BlitTransZRemapXlatAlphaZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A6A0
// ??_G?$BlitTransLucent75AlphaZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A6E0
// ??_G?$BlitTransLucent50AlphaZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A720
// ??_G?$BlitTransLucent25AlphaZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A760
// ??_G?$RLEBlitTransXlat@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A780
// ??_G?$RLEBlitTransZRemapXlat@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A7A0
// ??_G?$RLEBlitTransDarken@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A7C0
// ??_G?$RLEBlitTransLucent75@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A7E0
// ??_G?$RLEBlitTransLucent50@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A800
// ??_G?$RLEBlitTransLucent25@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A820
// ??_G?$RLEBlitTransXlatZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A840
// ??_G?$RLEBlitTransZRemapXlatZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A860
// ??_G?$RLEBlitTransDarkenZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A880
// ??_G?$RLEBlitTransLucent75ZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A8A0
// ??_G?$RLEBlitTransLucent50ZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A8C0
// ??_G?$RLEBlitTransLucent25ZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A8E0
// ??_G?$RLEBlitTransLucent75ZReadWarp@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A900
// ??_G?$RLEBlitTransLucent50ZReadWarp@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A920
// ??_G?$RLEBlitTransLucent25ZReadWarp@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A940
// ??_G?$RLEBlitTransXlatZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A960
// ??_G?$RLEBlitTransZRemapXlatZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A980
// ??_G?$RLEBlitTransDarkenZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A9A0
// ??_G?$RLEBlitTransLucent75ZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A9C0
// ??_G?$RLEBlitTransLucent50ZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049A9E0
// ??_G?$RLEBlitTransLucent25ZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049AA00
// ??_G?$RLEBlitTransXlatAlpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049AA40
// ??_G?$RLEBlitTransZRemapXlatAlpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049AA80
// ??_G?$RLEBlitTransLucent75Alpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049AAC0
// ??_G?$RLEBlitTransLucent50Alpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049AB00
// ??_G?$RLEBlitTransLucent25Alpha@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049AB40
// ??_G?$RLEBlitTransXlatAlphaZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049AB80
// ??_G?$RLEBlitTransZRemapXlatAlphaZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049ABC0
// ??_G?$RLEBlitTransLucent75AlphaZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049AC00
// ??_G?$RLEBlitTransLucent50AlphaZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049AC40
// ??_G?$RLEBlitTransLucent25AlphaZRead@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049AC80
// ??_G?$RLEBlitTransLucent75AlphaZReadWarp@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049ACC0
// ??_G?$RLEBlitTransLucent50AlphaZReadWarp@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049AD00
// ??_G?$RLEBlitTransLucent25AlphaZReadWarp@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049AD40
// ??_G?$RLEBlitTransXlatAlphaZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049AD80
// ??_G?$RLEBlitTransZRemapXlatAlphaZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049ADC0
// ??_G?$RLEBlitTransLucent75AlphaZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049AE00
// ??_G?$RLEBlitTransLucent50AlphaZReadWrite@G@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049AE40
// ??_G?$RLEBlitTransLucent25AlphaZReadWrite@G@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x0049AE80
// ??8?$VectorClass@PAVConvertClass@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x0049AEC0
// ?Resize@?$VectorClass@PAVConvertClass@@@@UAE_NHPBQAVConvertClass@@@Z

// TEMPLATE: GAMEMD 0x0049AF70
// ?Clear@?$VectorClass@PAVConvertClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x0049AFA0
// ?ID@?$VectorClass@PAVConvertClass@@@@UAEHABQAVConvertClass@@@Z

// TEMPLATE: GAMEMD 0x0049AFE0
// ?ID@?$VectorClass@PAVConvertClass@@@@UAEHPBQAVConvertClass@@@Z

// TEMPLATE: GAMEMD 0x0049B000
// ?Resize@?$DynamicVectorClass@PAVConvertClass@@@@UAE_NHPBQAVConvertClass@@@Z

// TEMPLATE: GAMEMD 0x0049B0B0
// ?ID@?$DynamicVectorClass@PAVConvertClass@@@@UAEHABQAVConvertClass@@@Z

// SYNTHETIC: GAMEMD 0x0049B0E0
// ??_G?$VectorClass@PAVConvertClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0049B130
// ??_G?$DynamicVectorClass@PAVConvertClass@@@@UAEPAXI@Z
