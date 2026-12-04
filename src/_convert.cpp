// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "_convert.h"
#include "vector.h"

ConvertClass * CameoDrawer;
ConvertClass * VoxelDrawer;
ConvertClass * TerrainDrawer;
ConvertClass * TiberiumDrawer;
ConvertClass * AnimDrawer;
ConvertClass * NormalDrawer;
ConvertClass * MouseDrawer;
ConvertClass * SidebarDrawer;

// SYNTHETIC: GAMEMD 0x0040C1B0 SYMBOL
// _$E4
// SYNTHETIC: GAMEMD 0x0040C1F0 SYMBOL
// _$E2
DynamicVectorClass<LightConvertClass *> TileDrawers;

// TEMPLATE: GAMEMD 0x0040C230
// ?Clear@?$DynamicVectorClass@PAVLightConvertClass@@@@UAEXXZ
template class DynamicVectorClass<LightConvertClass *>;

// TEMPLATE: GAMEMD 0x0040C260
// ?ID@?$DynamicVectorClass@PAVLightConvertClass@@@@UAEHPBQAVLightConvertClass@@@Z

// TEMPLATE: GAMEMD 0x0040C280
// ?GetItem@?$VectorClass@PAVLightConvertClass@@@@UBEPAVLightConvertClass@@H@Z

// TEMPLATE: GAMEMD 0x0040C290
// ??8?$VectorClass@PAVLightConvertClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x0040C2D0
// ?Resize@?$VectorClass@PAVLightConvertClass@@@@UAE_NHPBQAVLightConvertClass@@@Z
// TEMPLATE: GAMEMD 0x0040C380
// ?Clear@?$VectorClass@PAVLightConvertClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x0040C3B0
// ?ID@?$VectorClass@PAVLightConvertClass@@@@UAEHABQAVLightConvertClass@@@Z
// TEMPLATE: GAMEMD 0x0040C3F0
// ?ID@?$VectorClass@PAVLightConvertClass@@@@UAEHPBQAVLightConvertClass@@@Z
template class VectorClass<LightConvertClass *>;

// TEMPLATE: GAMEMD 0x0040C410
// ?Resize@?$DynamicVectorClass@PAVLightConvertClass@@@@UAE_NHPBQAVLightConvertClass@@@Z
// TEMPLATE: GAMEMD 0x0040C4C0
// ?ID@?$DynamicVectorClass@PAVLightConvertClass@@@@UAEHABQAVLightConvertClass@@@Z

// SYNTHETIC: GAMEMD 0x0040C4F0
// ??_G?$VectorClass@PAVLightConvertClass@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x0040C540
// ??_G?$DynamicVectorClass@PAVLightConvertClass@@@@UAEPAXI@Z
