// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "_mixfile.h"
#include "vector.h"

DynamicVectorClass<MFCD *> ExpandMix;
DynamicVectorClass<MFCD *> ExpandYROMix;
DynamicVectorClass<MFCD *> ExpandMapsMix;
DynamicVectorClass<MFCD *> MoviesMixLocal;

struct VirtualObject;

MFCD * MultiMDMix;
MFCD * MultiMix;

MFCD * GameMDMix = NULL;
MFCD * DAT_00884DFC = NULL;
MFCD * LanguageMix = NULL;
MFCD * LanguageMDMix = NULL;
MFCD * TheaterData = NULL;
MFCD * TheaterMDData = NULL;
MFCD * TheaterDat = NULL;
MFCD * GenericMix = NULL;
MFCD * GenericMDMix = NULL;
MFCD * IsometricTheaterData = NULL;
MFCD * IsometricTheaterMDData = NULL;
MFCD * IsoGenericMix = NULL;
MFCD * IsoGenericMDMix = NULL;
MFCD * MoviesMix = NULL;
VirtualObject * DAT_00884E30 = NULL;
MFCD * MainMix = NULL;
MFCD * ConquerMDMix = NULL;
MFCD * DAT_00884E3C = NULL;
MFCD * CameoMDMix = NULL;
MFCD * CameoMix = NULL;
MFCD * CacheMDMix = NULL;
MFCD * DAT_00884E4C = NULL;
MFCD * LocalMDMix = NULL;
MFCD * LocalMix = NULL;
MFCD * NeutralMDMix = NULL;
MFCD * NeutralMix = NULL;
MFCD * MapsMDMix = NULL;
MFCD * MapsMix = NULL;
MFCD * DAT_00884E68 = NULL;
VirtualObject * DAT_00884E6C = NULL;
MFCD * SideCMDMix = NULL;
MFCD * SideCMix = NULL;
MFCD * SideNCMix = NULL;

// SYNTHETIC: GAMEMD 0x0040D340 SYMBOL
// _$E4

// SYNTHETIC: GAMEMD 0x0040D380 SYMBOL
// _$E2

// SYNTHETIC: GAMEMD 0x0040D3C0 SYMBOL
// _$E9

// SYNTHETIC: GAMEMD 0x0040D400 SYMBOL
// _$E7

// SYNTHETIC: GAMEMD 0x0040D440 SYMBOL
// _$E14

// SYNTHETIC: GAMEMD 0x0040D480 SYMBOL
// _$E12

// SYNTHETIC: GAMEMD 0x0040D4C0 SYMBOL
// _$E19

// SYNTHETIC: GAMEMD 0x0040D500 SYMBOL
// _$E17

// TEMPLATE: GAMEMD 0x0040D540
// ?Clear@?$DynamicVectorClass@PAVMixFileClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x0040D570
// ?ID@?$DynamicVectorClass@PAVMixFileClass@@@@UAEHPBQAVMixFileClass@@@Z

// TEMPLATE: GAMEMD 0x0040D590
// ?GetItem@?$VectorClass@PAVMixFileClass@@@@UBEPAVMixFileClass@@H@Z

// TEMPLATE: GAMEMD 0x0040D5A0
// ??8?$VectorClass@PAVMixFileClass@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x0040D5E0
// ?Resize@?$VectorClass@PAVMixFileClass@@@@UAE_NHPBQAVMixFileClass@@@Z

// TEMPLATE: GAMEMD 0x0040D690
// ?Clear@?$VectorClass@PAVMixFileClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x0040D6C0
// ?ID@?$VectorClass@PAVMixFileClass@@@@UAEHABQAVMixFileClass@@@Z

// TEMPLATE: GAMEMD 0x0040D700
// ?ID@?$VectorClass@PAVMixFileClass@@@@UAEHPBQAVMixFileClass@@@Z

// TEMPLATE: GAMEMD 0x0040D720
// ?Resize@?$DynamicVectorClass@PAVMixFileClass@@@@UAE_NHPBQAVMixFileClass@@@Z

// TEMPLATE: GAMEMD 0x0040D7D0
// ?ID@?$DynamicVectorClass@PAVMixFileClass@@@@UAEHABQAVMixFileClass@@@Z

// SYNTHETIC: GAMEMD 0x0040D800
// ??_G?$VectorClass@PAVMixFileClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0040D850
// ??_G?$DynamicVectorClass@PAVMixFileClass@@@@UAEPAXI@Z
