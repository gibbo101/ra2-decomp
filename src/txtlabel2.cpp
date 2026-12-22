// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "rect.h"
#include "geometry.h"
#include "rgb.h"
#include "msanim.h"
#include "convert.h"
#include "palette.h"
#include "ccfile.h"
#include "dsurface.h"
#include "_rect.h"
#include <math.h>

extern bool Debug_Map;

// SYNTHETIC: GAMEMD 0x0072A690 SYMBOL
// _$E2

// SYNTHETIC: GAMEMD 0x0072A6B0 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x0072A6E0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x0072A700 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x0072A720 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x0072A740 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x0072A760 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x0072A780 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x0072A7C0 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x0072A7F0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x0072A820 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x0072A850 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x0072A860 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x0072A880 SYMBOL
// _$E41

// SYNTHETIC: GAMEMD 0x0072A8A0 SYMBOL
// _$E67
RGBClass DAT_00B0FB4C(255,255,0);

// SYNTHETIC: GAMEMD 0x0072A8C0 SYMBOL
// _$E70
RGBClass DAT_00B0FA94(72,0,0);

// SYNTHETIC: GAMEMD 0x0072A8E0 SYMBOL
// _$E73
RGBClass DAT_00B0F9FC(0,82,117);

// SYNTHETIC: GAMEMD 0x0072A900 SYMBOL
// _$E76
RGBClass DAT_00B0FB14(72,0,0);

// SYNTHETIC: GAMEMD 0x0072A920 SYMBOL
// _$E79
RGBClass DAT_00B0FB19(72,0,0);

// SYNTHETIC: GAMEMD 0x0072A940 SYMBOL
// _$E82
RGBClass DAT_00B0F9D8(164,210,255);

// SYNTHETIC: GAMEMD 0x0072A960 SYMBOL
// _$E85
RGBClass DAT_00B0FB04(255,255,0);

// SYNTHETIC: GAMEMD 0x0072A980 SYMBOL
// _$E88
RGBClass DAT_00B0FAA0(255,255,0);

// SYNTHETIC: GAMEMD 0x0072A9A0 SYMBOL
// _$E91
RGBClass DAT_00B0FA1C(0,0,0);

// FUNCTION: GAMEMD 0x0072A9C0
Point2D __fastcall FUN_0072A9C0(Rect const * rect)
{
	return Point2D(rect->X, rect->Y);
}

// FUNCTION: GAMEMD 0x0072A9D0
void __fastcall Assign_Point(Point2D * dest, Point2D const * src)
{
	*dest = *src;
}

// FUNCTION: GAMEMD 0x0072A9E0
void __fastcall FUN_0072A9E0(Rect * rect, int amount)
{
	rect->X += amount;
	rect->Y += amount;
	rect->Width -= amount * 2;
	rect->Height -= amount * 2;
}

// FUNCTION: GAMEMD 0x0072AA10
void __fastcall FUN_0072AA10(Rect * rect, int dx, int dy)
{
	rect->X += dx;
	rect->Y += dy;
	rect->Width -= dx * 2;
	rect->Height -= dy * 2;
}

extern int VideoModeWidth;
extern int VideoModeHeight;

namespace OwnerDraw { SHPStruct * CloseButtonShape; }

void * Load_Alloc_Data(FileClass & file);
void __fastcall Load_Art_Palette(char const * name, PaletteClass ** palette, ConvertClass ** convert);
bool FUN_00534E50(void);
bool FUN_00534DE0(void);
void __fastcall Layout_Interface_Art(int width, int height);
void FUN_0072EF60(void);
void FUN_0072F140(void);
void FUN_00730100(void);
void FUN_00730400(void);
void Free_Sidebar_Rects(void);
void Load_Interface_Shapes(void);
int DAT_00B0FA20;
void FUN_0072B130(void);
void FUN_0072B230(void);
#include "goptions.h"
extern GameOptionsClass Options;
char * DAT_00844AE8 = "rani.pcx";
char * DAT_00844AEC = "obsi.pcx";
char * DAT_00844AF0 = "usai.pcx";
char * DAT_00844AF4 = "japi.pcx";
char * DAT_00844AF8 = "frai.pcx";
char * DAT_00844AFC = "geri.pcx";
char * DAT_00844B00 = "gbri.pcx";
char * DAT_00844B04 = "djbi.pcx";
char * DAT_00844B08 = "arbi.pcx";
char * DAT_00844B0C = "lati.pcx";
char * DAT_00844B10 = "rusi.pcx";
char * DAT_00844B14 = "yrii.pcx";
char * DAT_00844B18 = "pingg.pcx";
char * DAT_00844B1C = "pingy.pcx";
char * DAT_00844B20 = "pingr.pcx";
char * DAT_00844B24 = "mpascrnlbar01.pcx";
char * DAT_00844B28 = "mpascrnlbar02.pcx";
char * DAT_00844B2C = "mpascrnlbar03.pcx";
char * DAT_00844B30 = "mpascrnlbar04.pcx";
char * DAT_00844B34 = "mpascrnlbar05.pcx";
char * DAT_00844B38 = "mpascrnlbar06.pcx";
char * DAT_00844B3C = "mpascrnlbar07.pcx";
char * DAT_00844B40 = "mpascrnlbar08.pcx";
char * DAT_00844B44 = "mpascrnlbar09.pcx";
char * DAT_00844B48 = "mpascrnlbar10.pcx";
char * DAT_00844B4C = "mpsscrnlbar01.pcx";
char * DAT_00844B50 = "mpsscrnlbar02.pcx";
char * DAT_00844B54 = "mpsscrnlbar03.pcx";
char * DAT_00844B58 = "mpsscrnlbar04.pcx";
char * DAT_00844B5C = "mpsscrnlbar05.pcx";
char * DAT_00844B60 = "mpsscrnlbar06.pcx";
char * DAT_00844B64 = "mpsscrnlbar07.pcx";
char * DAT_00844B68 = "mpsscrnlbar08.pcx";
char * DAT_00844B6C = "mpsscrnlbar09.pcx";
char * DAT_00844B70 = "mpsscrnlbar10.pcx";
char * DAT_00844B74 = "mpyscrnlbar01.pcx";
char * DAT_00844B78 = "mpyscrnlbar02.pcx";
char * DAT_00844B7C = "mpyscrnlbar03.pcx";
char * DAT_00844B80 = "mpyscrnlbar04.pcx";
char * DAT_00844B84 = "mpyscrnlbar05.pcx";
char * DAT_00844B88 = "mpyscrnlbar06.pcx";
char * DAT_00844B8C = "mpyscrnlbar07.pcx";
char * DAT_00844B90 = "mpyscrnlbar08.pcx";
char * DAT_00844B94 = "mpyscrnlbar09.pcx";
char * DAT_00844B98 = "mpyscrnlbar10.pcx";
char const * DAT_00844B9C = "DIALOGN.PAL";
char const * DAT_00844BA0 = "DIALOGY.PAL";
char const * DAT_00844BA4 = "DIALOG.PAL";
char const * DAT_00844BA8 = "MAINBTTN.PAL";
char const * DAT_00844BAC = "LDSCRN.PAL";
char const * DAT_00844BB0 = "LDSCRNA.PAL";
char const * DAT_00844BB4 = "LDSCRNS.PAL";
char const * DAT_00844BB8 = "LDSCRNS.PAL";
char const * DAT_00844BBC = "SPLDBR.PAL";
char const * DAT_00844BC0 = "MPLS.PAL";
char const * DAT_00844BC4 = "MPLSOBS.PAL";
char const * DAT_00844BC8 = "ASCORE.PAL";
char const * DAT_00844BCC = "SSCORE.PAL";
char const * DAT_00844BD0 = "YSCORE.PAL";
char const * DAT_00844BD4 = "MPASCRN.PAL";
char const * DAT_00844BD8 = "MPSSCRN.PAL";
char const * DAT_00844BDC = "MPYSCRN.PAL";
char const * DAT_00844BE0 = "FSSCRN.PAL";
char const * DAT_00844BE4 = "SHELL.PAL";
char const * DAT_00844BE8 = "SHELL2.PAL";
char const * DAT_00844BEC = "SDBTNANM.PAL";
char const * DAT_00844BF0 = "SIDEBAR.PAL";
char const * DAT_00844BF4 = "UIBKGD.PAL";
char const * DAT_00844BF8 = "UIBKGDY.PAL";
char const * DAT_00844BFC = "RADARYURI.PAL";
char const * DAT_00844C00 = "SIDEBAR.PAL";
char const * DAT_00844C04 = "OBSERVER.PAL";
char const * DAT_00844C08 = "YRII.PAL";
char const * DAT_00844C0C = "MPLSU.PAL";
char const * DAT_00844C10 = "MPLSF.PAL";
char const * DAT_00844C14 = "MPLSG.PAL";
char const * DAT_00844C18 = "MPLSI.PAL";
char const * DAT_00844C1C = "MPLSK.PAL";
char const * DAT_00844C20 = "MPLSL.PAL";
char const * DAT_00844C24 = "MPLSR.PAL";
char const * DAT_00844C28 = "MPLSUK.PAL";
char const * DAT_00844C2C = "MPLSC.PAL";
char const * DAT_00844C30 = "MPYLS.PAL";
char const * DAT_00844C34 = "TTLBR640.SHP";
char const * DAT_00844C38 = "TTLBR800.SHP";
char const * DAT_00844C3C = "SPLDBRS.SHP";
char const * DAT_00844C40 = "SPLDBRL.SHP";
char const * DAT_00844C44 = "PUDLGBGN.SHP";
char const * DAT_00844C48 = "PUDLGBGA.SHP";
char const * DAT_00844C4C = "PUDLGBGS.SHP";
char const * DAT_00844C50 = "PUDLGBGY.SHP";
char const * DAT_00844C54 = "MNBTTN.SHP";
char const * DAT_00844C58 = "ASCRBKSM.SHP";
char const * DAT_00844C5C = "ASCRBKMD.SHP";
char const * DAT_00844C60 = "ASCRTSM.SHP";
char const * DAT_00844C64 = "ASCRTMD.SHP";
char const * DAT_00844C68 = "ASCRASM.SHP";
char const * DAT_00844C6C = "ASCRAMD.SHP";
char const * DAT_00844C70 = "SSCRBKSM.SHP";
char const * DAT_00844C74 = "SSCRBKMD.SHP";
char const * DAT_00844C78 = "SSCRTSM.SHP";
char const * DAT_00844C7C = "SSCRTMD.SHP";
char const * DAT_00844C80 = "SSCRASM.SHP";
char const * DAT_00844C84 = "SSCRAMD.SHP";
char const * DAT_00844C88 = "SSCRBKSM.SHP";
char const * DAT_00844C8C = "SYCRBKMD.SHP";
char const * DAT_00844C90 = "SSCRTSM.SHP";
char const * DAT_00844C94 = "SYCRTMD.SHP";
char const * DAT_00844C98 = "SSCRASM.SHP";
char const * DAT_00844C9C = "SYCRAMD.SHP";
char const * DAT_00844CA0 = "MPASCRNS.SHP";
char const * DAT_00844CA4 = "MPASCRNL.SHP";
char const * DAT_00844CA8 = "MPSSCRNS.SHP";
char const * DAT_00844CAC = "MPSSCRNL.SHP";
char const * DAT_00844CB0 = "MPSSCRNS.SHP";
char const * DAT_00844CB4 = "MPYSCRNL.SHP";
char const * DAT_00844CB8 = "FSASM.SHP";
char const * DAT_00844CBC = "FSBCSM.SHP";
char const * DAT_00844CC0 = "FSBCLG.SHP";
char const * DAT_00844CC4 = "FSSSM.SHP";
char const * DAT_00844CC8 = "FSSSM.SHP";
char const * DAT_00844CCC = "FSSLG.SHP";
char const * DAT_00844CD0 = "FSBKGDSM.SHP";
char const * DAT_00844CD4 = "SDBTNANM.SHP";
char const * DAT_00844CD8 = "SDMPBTN.SHP";
char const * DAT_00844CDC = "SDWRNTMP.SHP";
char const * DAT_00844CE0 = "MNSCRNS.SHP";
char const * DAT_00844CE4 = "MNSCRNL.SHP";
char const * DAT_00844CE8 = "SDTP.SHP";
char const * DAT_00844CEC = "SDBTNBKGD.SHP";
char const * DAT_00844CF0 = "SDBTM.SHP";
char const * DAT_00844CF4 = "LWSCRNS.SHP";
char const * DAT_00844CF8 = "LWSCRNL.SHP";
char const * DAT_00844CFC = "SIDEBTTN.SHP";
char const * DAT_00844D00 = "BKGDSM.SHP";
char const * DAT_00844D04 = "BKGDMD.SHP";
char const * DAT_00844D08 = "BKGDLG.SHP";
char const * DAT_00844D0C = "CREDITS.SHP";
char const * DAT_00844D10 = "TOP.SHP";
char const * DAT_00844D14 = "RADAR.SHP";
char const * DAT_00844D18 = "SIDE1.SHP";
char const * DAT_00844D1C = "SIDE2.SHP";
char const * DAT_00844D20 = "SIDE2B.SHP";
char const * DAT_00844D24 = "SIDE3.SHP";
char const * DAT_00844D28 = "ADDON.SHP";
char const * DAT_00844D2C = "LSPACER.SHP";
char const * DAT_00844D30 = "LENDCAP.SHP";
char const * DAT_00844D34 = "BTTNBKGD.SHP";
char const * DAT_00844D38 = "RENDCAP.SHP";
char const * DAT_00844D3C = "BKGDMDY.SHP";
char const * DAT_00844D40 = "BKGDSMY.SHP";
char const * DAT_00844D44 = "BKGDLGY.SHP";
char const * DAT_00844D48 = "RADARY.SHP";
char const * DAT_00844D4C = "FSALG.SHP";
char const * DAT_00844D50 = "FSALG.PAL";
char const * DAT_00844D54 = "FSSLG.SHP";
char const * DAT_00844D58 = "FSSLG.PAL";
char const * DAT_00844D5C = "FSBKGDLG.SHP";
char const * DAT_00844D60 = "FSBKGDLG.PAL";
char const * DAT_00844D64 = "MnScrnLCustomizeBattle.shp";
char const * DAT_00844D68 = "MnScrnLCustomizeBattle.PAL";
char const * DAT_00844D6C = "MnScrnLCoopGameSetup.shp";
char const * DAT_00844D70 = "MnScrnLCoopGameSetup.PAL";
char const * DAT_00844D74 = "MnScrnLCustomMatchLobby.shp";
char const * DAT_00844D78 = "MnScrnLCustomMatchLobby.pal";
char const * DAT_00844D7C = "MnScrnLMyInformation.shp";
char const * DAT_00844D80 = "MnScrnLMyInformation.PAL";
char const * DAT_00844D84 = "MultiplaySelection.shp";
char const * DAT_00844D88 = "MultiplaySelection.PAL";
char const * DAT_00844D8C = "LoginScreen.shp";
char const * DAT_00844D90 = "LoginScreen.PAL";
char const * DAT_00844D94 = "RegistrationScreen.shp";
char const * DAT_00844D98 = "RegistrationScreen.PAL";
char const * DAT_00844D9C = "NewNick2.shp";
char const * DAT_00844DA0 = "NewNick2.PAL";
char const * DAT_00844DA4 = "BuddyList.shp";
char const * DAT_00844DA8 = "BuddyList.PAL";
char const * DAT_00844DAC = "quickmatch.shp";
char const * DAT_00844DB0 = "quickmatch.PAL";
char const * DAT_00844DB4 = "AutoLoginQuery.shp";
char const * DAT_00844DB8 = "AutoLoginQuery.PAL";
char const * DAT_00844DBC = "WOLOptions.shp";
char const * DAT_00844DC0 = "WOLOptions.PAL";
char const * DAT_00844DC4 = "WOLSoundOptions.shp";
char const * DAT_00844DC8 = "WOLSoundOptions.PAL";

// Palette and converter pairs for the dialog and button interface art.

PaletteClass * DialogNPalette = NULL;
ConvertClass * DialogNConverter = NULL;
PaletteClass * DialogPalette = NULL;
ConvertClass * DialogConverter = NULL;
PaletteClass * DialogYPalette = NULL;
ConvertClass * DialogYConverter = NULL;
PaletteClass * MainButtonPalette = NULL;
ConvertClass * MainButtonConverter = NULL;

PaletteClass * LoadScreenPalette = NULL;
ConvertClass * LoadScreenConverter = NULL;
PaletteClass * SideLoadScreenPalette = NULL;
ConvertClass * SideLoadScreenConverter = NULL;
PaletteClass * LoadBarPalette = NULL;
ConvertClass * LoadBarConverter = NULL;
PaletteClass * MultiplayerLoadScreenPalette = NULL;
ConvertClass * MultiplayerLoadScreenConverter = NULL;

PaletteClass * CoopLoadScreenPalette = NULL;
ConvertClass * CoopLoadScreenConverter = NULL;
PaletteClass * SideScoreScreenPalette = NULL;
ConvertClass * SideScoreScreenConverter = NULL;
bool SideScoreScreenLoaded = false;

PaletteClass * MultiplayerScoreScreenPalette = NULL;
ConvertClass * MultiplayerScoreScreenConverter = NULL;
bool MultiplayerScoreScreenLoaded = false;

PaletteClass * FSScreenPalette = NULL;
ConvertClass * FSScreenConverter = NULL;
SHPStruct * FSAnimationShape = NULL;

PaletteClass * DAT_00B0FBC8 = NULL;
ConvertClass * DAT_00B0FBCC = NULL;
PaletteClass * DAT_00B0FBD0 = NULL;
ConvertClass * DAT_00B0FBD4 = NULL;
PaletteClass * DAT_00B0FBD8 = NULL;
ConvertClass * DAT_00B0FBDC = NULL;

bool DAT_00B0FBE0 = false;
PaletteClass * DAT_00B0FBE4 = NULL;
ConvertClass * DAT_00B0FBE8 = NULL;
PaletteClass * DAT_00B0FBEC = NULL;
ConvertClass * DAT_00B0FBF0 = NULL;
PaletteClass * DAT_00B0FBF4 = NULL;
ConvertClass * DAT_00B0FBF8 = NULL;
PaletteClass * DAT_00B0FBFC = NULL;
ConvertClass * DAT_00B0FC00 = NULL;
PaletteClass * DAT_00B0FC04 = NULL;
ConvertClass * DAT_00B0FC08 = NULL;
bool DAT_00B0FC0C = false;

Rect * DAT_00B0FC10 = NULL;
Rect * DAT_00B0FC14 = NULL;
Rect * DAT_00B0FC18 = NULL;
Rect * DAT_00B0FC1C = NULL;
Rect * DAT_00B0FC20 = NULL;
Rect * DAT_00B0FC24 = NULL;
Rect * DAT_00B0FC28 = NULL;
Rect * DAT_00B0FC2C = NULL;

Rect * DAT_00B0FC30 = NULL;
Rect * DAT_00B0FC34 = NULL;
Rect * DAT_00B0FC38 = NULL;
Rect * DAT_00B0FC3C = NULL;
Rect * DAT_00B0FC40 = NULL;
Rect * DAT_00B0FC44 = NULL;
Rect * DAT_00B0FC48 = NULL;
Rect * DAT_00B0FC4C = NULL;
Rect * DAT_00B0FC50 = NULL;
Rect * DAT_00B0FC54 = NULL;
Rect * DAT_00B0FC58 = NULL;
Rect * DAT_00B0FC5C = NULL;
Rect * DAT_00B0FC60 = NULL;
Rect * DAT_00B0FC64 = NULL;
Rect * DAT_00B0FC68 = NULL;
Rect * DAT_00B0FC6C = NULL;

bool DAT_00B0FC70 = false;
bool DAT_00B0FC71 = false;
bool DAT_00B0FC72 = false;
bool WaitCyloShapeAllocated = false;

PaletteClass * WaitCyloPalette = NULL;
ConvertClass * WaitCyloConverter = NULL;
bool WaitCyloArtLoaded = false;
bool DAT_00B0FC7D = false;

SHPStruct * DAT_00B0FC80 = NULL;
SHPStruct * DAT_00B0FC84 = NULL;
SHPStruct * DAT_00B0FC88 = NULL;
SHPStruct * DAT_00B0FC8C = NULL;

bool DAT_00B0FC90 = false;
bool DAT_00B0FC91 = false;
bool DAT_00B0FC92 = false;
bool DAT_00B0FC93 = false;
bool DAT_00B0FC94 = false;

bool DAT_00B0FC95 = false;
bool DAT_00B0FC96 = false;
bool DAT_00B0FC97 = false;
bool DAT_00B0FC98 = false;
bool DAT_00B0FC99 = false;
bool DAT_00B0FC9A = false;
bool DAT_00B0FC9B = false;
bool DAT_00B0FC9C = false;
bool DAT_00B0FC9D = false;
bool DAT_00B0FC9E = false;

bool DAT_00B0FC9F = false;
bool DAT_00B0FCA0 = false;
bool DAT_00B0FCA1 = false;
bool DAT_00B0FCA2 = false;
bool DAT_00B0FCA3 = false;
bool DAT_00B0FCA4 = false;
bool DAT_00B0FCA5 = false;
bool DAT_00B0FCA6 = false;
bool DAT_00B0FCA7 = false;
bool DAT_00B0FCA8 = false;
bool DAT_00B0FCA9 = false;
bool DAT_00B0FCAA = false;
bool DAT_00B0FCAB = false;
bool DAT_00B0FCAC = false;
bool DAT_00B0FCAD = false;
bool DAT_00B0FCAE = false;

PaletteClass * DAT_00B0FCB0 = NULL;
ConvertClass * DAT_00B0FCB4 = NULL;
PaletteClass * DAT_00B0FCB8 = NULL;
ConvertClass * DAT_00B0FCBC = NULL;
PaletteClass * DAT_00B0FCC0 = NULL;
ConvertClass * DAT_00B0FCC4 = NULL;

bool DAT_00B0FCCA = false;
bool DAT_00B0FCCB = false;
bool DAT_00B0FCCC = false;
bool CustomizeBattleShapeAllocated = false;
bool CustomizeBattleArtLoaded = false;
PaletteClass * CustomizeBattlePalette = NULL;
ConvertClass * CustomizeBattleConverter = NULL;

bool CoopGameSetupShapeAllocated = false;
bool CoopGameSetupArtLoaded = false;
PaletteClass * CoopGameSetupPalette = NULL;
ConvertClass * CoopGameSetupConverter = NULL;

bool CustomMatchLobbyShapeAllocated = false;
bool CustomMatchLobbyArtLoaded = false;
PaletteClass * CustomMatchLobbyPalette = NULL;
ConvertClass * CustomMatchLobbyConverter = NULL;

bool MyInformationShapeAllocated = false;
bool MyInformationArtLoaded = false;
PaletteClass * MyInformationPalette = NULL;
ConvertClass * MyInformationConverter = NULL;

bool MultiplaySelectionShapeAllocated = false;
bool MultiplaySelectionArtLoaded = false;
PaletteClass * MultiplaySelectionPalette = NULL;
ConvertClass * MultiplaySelectionConverter = NULL;

bool LoginScreenShapeAllocated = false;
bool LoginScreenArtLoaded = false;
PaletteClass * LoginScreenPalette = NULL;
ConvertClass * LoginScreenConverter = NULL;

bool RegistrationScreenShapeAllocated = false;
bool RegistrationScreenArtLoaded = false;
PaletteClass * RegistrationScreenPalette = NULL;
ConvertClass * RegistrationScreenConverter = NULL;

bool NewNickShapeAllocated = false;
bool NewNickArtLoaded = false;
PaletteClass * NewNickPalette = NULL;
ConvertClass * NewNickConverter = NULL;

bool BuddyListShapeAllocated = false;
bool BuddyListArtLoaded = false;
PaletteClass * BuddyListPalette = NULL;
ConvertClass * BuddyListConverter = NULL;

bool QuickMatchShapeAllocated = false;
bool QuickMatchArtLoaded = false;
PaletteClass * QuickMatchPalette = NULL;
ConvertClass * QuickMatchConverter = NULL;

bool AutoLoginQueryShapeAllocated = false;
bool AutoLoginQueryArtLoaded = false;
PaletteClass * AutoLoginQueryPalette = NULL;
ConvertClass * AutoLoginQueryConverter = NULL;

bool WOLOptionsShapeAllocated = false;
bool WOLOptionsArtLoaded = false;
PaletteClass * WOLOptionsPalette = NULL;
ConvertClass * WOLOptionsConverter = NULL;

bool WOLSoundOptionsShapeAllocated = false;
bool WOLSoundOptionsArtLoaded = false;
PaletteClass * WOLSoundOptionsPalette = NULL;
ConvertClass * WOLSoundOptionsConverter = NULL;

int DAT_00B0FD68 = 0;

namespace OwnerDraw { SHPStruct * SmallButtonAnimShape; }
SHPStruct * DAT_00B0F9DC;
SHPStruct * DAT_00B0FAC0;
SHPStruct * DAT_00B0FB50;
SHPStruct * DAT_00B0FA04;
SHPStruct * DAT_00B0FAF8;
SHPStruct * DAT_00B0FA74;
SHPStruct * DAT_00B0FA38;
SHPStruct * DAT_00B0FAE8;
SHPStruct * DAT_00B0FA54;
void __fastcall Uncache_Shape(char const * name);


void FUN_0072AF10(void);
void Load_Interface_Art(void);

// FUNCTION: GAMEMD 0x0072AA40
void Load_All_Art(void)
{
	FUN_0072AF10();
	Load_Interface_Art();
}

void FUN_0072AFD0(void);
void Free_Interface_Art(void);
void FUN_0072F330(void);

// FUNCTION: GAMEMD 0x0072AC40
void FUN_0072AC40(void)
{
	FUN_0072AFD0();
	Free_Interface_Art();
	FUN_0072F330();
}

// FUNCTION: GAMEMD 0x0072AD20
Rect __fastcall Get_Title_Screen_Area(void)
{
	Rect rect = VisibleRect;
	rect.X = 0;
	rect.Y = 0;
	if (!Options.IsSidebarOnRight && !Debug_Map) {
		rect.X = 168;
	}
	rect.Width -= 168;
	rect.Height -= 32;
	return rect;
}

// FUNCTION: GAMEMD 0x0072AD90
Rect __fastcall FUN_0072AD90(void)
{
	Rect r;
	r.Width = Options.ScreenWidth;
	r.X = 0;
	r.Y = 0;
	r.Height = Options.ScreenHeight;
	if (!Options.IsSidebarOnRight && !Debug_Map) {
		r.X = 0xa8;
	}
	r.Width -= 0xa8;
	r.Height -= 0x20;
	return r;
}

extern Surface * AlternateSurface;

// FUNCTION: GAMEMD 0x0072ADE0
void __fastcall Load_Art_Palette(char const * name, PaletteClass ** palette, ConvertClass ** convert)
{
	CCFileClass file(name);
	unsigned char const * data = (unsigned char const *)Load_Alloc_Data(file);
	if (data) {
		*palette = new PaletteClass;
		for (int index = 0; index < PaletteClass::COLOR_COUNT; index++) {
			int offset = index * 3;
			RGBClass color(data[offset] << 2, data[offset + 1] << 2, data[offset + 2] << 2);
			(**palette)[index] = color;
		}
		delete (void *)data;
		*convert = new ConvertClass(**palette, **palette, *AlternateSurface, 1, false);
	}
}

void FUN_0072B060(void);
void FUN_0072B0D0(void);

// FUNCTION: GAMEMD 0x0072AF10
void FUN_0072AF10(void)
{
	FUN_0072B060();
	FUN_0072B0D0();
}

// FUNCTION: GAMEMD 0x0072AFD0
void FUN_0072AFD0(void)
{
	FUN_0072B130();
	FUN_0072B230();
}

// FUNCTION: GAMEMD 0x0072AFE0
PaletteClass * FUN_0072AFE0(void)
{
	return DialogPalette;
}

// FUNCTION: GAMEMD 0x0072AFF0
ConvertClass * FUN_0072AFF0(void)
{
	return DialogConverter;
}

// FUNCTION: GAMEMD 0x0072B000
PaletteClass * FUN_0072B000(void)
{
	return DialogYPalette;
}

// FUNCTION: GAMEMD 0x0072B010
ConvertClass * FUN_0072B010(void)
{
	return DialogYConverter;
}

// FUNCTION: GAMEMD 0x0072B020
PaletteClass * FUN_0072B020(void)
{
	return DialogNPalette;
}

// FUNCTION: GAMEMD 0x0072B030
ConvertClass * FUN_0072B030(void)
{
	return DialogNConverter;
}

// FUNCTION: GAMEMD 0x0072B040
PaletteClass * FUN_0072B040(void)
{
	return MainButtonPalette;
}

namespace OwnerDraw {
// FUNCTION: GAMEMD 0x0072B050
// OwnerDraw::GetCloseButtonConvert
ConvertClass * GetCloseButtonConvert(void)
{
	return MainButtonConverter;
}
}

#include "filesystem.h"

// FUNCTION: GAMEMD 0x0072B060
void FUN_0072B060(void)
{
	DAT_00B0FC80 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C44, DAT_00B0FC90);
	DAT_00B0FC84 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C48, DAT_00B0FC91);
	DAT_00B0FC88 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C4C, DAT_00B0FC92);
	DAT_00B0FC8C = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C50, DAT_00B0FC93);
	OwnerDraw::CloseButtonShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C54, DAT_00B0FC94);
}

// FUNCTION: GAMEMD 0x0072B0D0
void FUN_0072B0D0(void)
{
	Load_Art_Palette(DAT_00844BA4, &DialogPalette, &DialogConverter);
	Load_Art_Palette(DAT_00844BA0, &DialogYPalette, &DialogYConverter);
	Load_Art_Palette(DAT_00844B9C, &DialogNPalette, &DialogNConverter);
	Load_Art_Palette(DAT_00844BA8, &MainButtonPalette, &MainButtonConverter);
}

// FUNCTION: GAMEMD 0x0072B130
void FUN_0072B130(void)
{
	if (DAT_00B0FC90) {
		if (DAT_00B0FC80) {
			delete DAT_00B0FC80;
		}
		DAT_00B0FC90 = false;
	}
	DAT_00B0FC80 = NULL;
	if (DAT_00B0FC91) {
		if (DAT_00B0FC84) {
			delete DAT_00B0FC84;
		}
		DAT_00B0FC91 = false;
	}
	DAT_00B0FC84 = NULL;
	if (DAT_00B0FC92) {
		if (DAT_00B0FC88) {
			delete DAT_00B0FC88;
		}
		DAT_00B0FC92 = false;
	}
	DAT_00B0FC88 = NULL;
	if (DAT_00B0FC93) {
		if (DAT_00B0FC8C) {
			delete DAT_00B0FC8C;
		}
		DAT_00B0FC93 = false;
	}
	DAT_00B0FC8C = NULL;
	if (DAT_00B0FC94) {
		if (OwnerDraw::CloseButtonShape) {
			delete OwnerDraw::CloseButtonShape;
		}
		DAT_00B0FC94 = false;
	}
	OwnerDraw::CloseButtonShape = NULL;
}

// FUNCTION: GAMEMD 0x0072B230
void FUN_0072B230(void)
{
	if (DialogYPalette) {
		delete DialogYPalette;
		DialogYPalette = NULL;
	}
	if (DialogYConverter) {
		delete [] DialogYConverter;
		DialogYConverter = NULL;
	}
	if (DialogPalette) {
		delete DialogPalette;
		DialogPalette = NULL;
	}
	if (DialogConverter) {
		delete [] DialogConverter;
		DialogConverter = NULL;
	}
	if (DialogNPalette) {
		delete DialogNPalette;
		DialogNPalette = NULL;
	}
	if (DialogNConverter) {
		delete [] DialogNConverter;
		DialogNConverter = NULL;
	}
	if (MainButtonPalette) {
		delete MainButtonPalette;
		MainButtonPalette = NULL;
	}
	if (MainButtonConverter) {
		delete [] MainButtonConverter;
		MainButtonConverter = NULL;
	}
}

// FUNCTION: GAMEMD 0x0072B2F0
char const * __fastcall FUN_0072B2F0(int width, int height, int side)
{
	char const * name = DAT_00844C34;
	if (width != 640) {
		name = DAT_00844C38;
	}
	return name;
}

// FUNCTION: GAMEMD 0x0072B310
char const * __fastcall FUN_0072B310(int width, int height, int side)
{
	char const * name = DAT_00844C3C;
	if (width != 640) {
		name = DAT_00844C40;
	}
	return name;
}

// FUNCTION: GAMEMD 0x0072B330
PaletteClass * FUN_0072B330(void)
{
	return LoadScreenPalette;
}

// FUNCTION: GAMEMD 0x0072B340
ConvertClass * FUN_0072B340(void)
{
	return LoadScreenConverter;
}

// FUNCTION: GAMEMD 0x0072B350
PaletteClass * FUN_0072B350(void)
{
	return SideLoadScreenPalette;
}

// FUNCTION: GAMEMD 0x0072B360
ConvertClass * FUN_0072B360(void)
{
	return SideLoadScreenConverter;
}

// FUNCTION: GAMEMD 0x0072B370
PaletteClass * FUN_0072B370(void)
{
	return LoadBarPalette;
}

// FUNCTION: GAMEMD 0x0072B380
ConvertClass * FUN_0072B380(void)
{
	return LoadBarConverter;
}

// FUNCTION: GAMEMD 0x0072B390
void __fastcall FUN_0072B390(char const * name)
{
	if (SideLoadScreenConverter) {
		delete SideLoadScreenConverter;
		SideLoadScreenConverter = NULL;
	}
	if (SideLoadScreenPalette) {
		delete SideLoadScreenPalette;
		SideLoadScreenPalette = NULL;
	}
	Load_Art_Palette(name, &SideLoadScreenPalette, &SideLoadScreenConverter);
}

// FUNCTION: GAMEMD 0x0072B3E0
void __fastcall FUN_0072B3E0(int side)
{
	if (!LoadScreenConverter) {
		Load_Art_Palette(DAT_00844BAC, &LoadScreenPalette, &LoadScreenConverter);
	}
	if (!SideLoadScreenConverter) {
		if (side == 0) {
			Load_Art_Palette(DAT_00844BB0, &SideLoadScreenPalette, &SideLoadScreenConverter);
		} else if (side == 1) {
			Load_Art_Palette(DAT_00844BB4, &SideLoadScreenPalette, &SideLoadScreenConverter);
		} else {
			Load_Art_Palette(DAT_00844BB8, &SideLoadScreenPalette, &SideLoadScreenConverter);
		}
	}
	if (!LoadBarConverter) {
		Load_Art_Palette(DAT_00844BBC, &LoadBarPalette, &LoadBarConverter);
	}
}

// FUNCTION: GAMEMD 0x0072B460
void FUN_0072B460(void)
{
	if (LoadScreenPalette) {
		delete LoadScreenPalette;
		LoadScreenPalette = NULL;
	}
	if (LoadScreenConverter) {
		delete LoadScreenConverter;
		LoadScreenConverter = NULL;
	}
	if (SideLoadScreenPalette) {
		delete SideLoadScreenPalette;
		SideLoadScreenPalette = NULL;
	}
	if (SideLoadScreenConverter) {
		delete SideLoadScreenConverter;
		SideLoadScreenConverter = NULL;
	}
	if (LoadBarPalette) {
		delete LoadBarPalette;
		LoadBarPalette = NULL;
	}
	if (LoadBarConverter) {
		delete LoadBarConverter;
		LoadBarConverter = NULL;
	}
}

// FUNCTION: GAMEMD 0x0072B4F0
PaletteClass * FUN_0072B4F0(void)
{
	return MultiplayerLoadScreenPalette;
}

// FUNCTION: GAMEMD 0x0072B500
ConvertClass * FUN_0072B500(void)
{
	return MultiplayerLoadScreenConverter;
}

// FUNCTION: GAMEMD 0x0072B510
PaletteClass * FUN_0072B510(void)
{
	return CoopLoadScreenPalette;
}

// FUNCTION: GAMEMD 0x0072B520
ConvertClass * FUN_0072B520(void)
{
	return CoopLoadScreenConverter;
}

namespace Game { extern int ObserverMode; }

void FUN_0072B870(void);

// FUNCTION: GAMEMD 0x0072B530
void __fastcall FUN_0072B530(int country)
{
	if (DAT_00B0FD68 == 1 && Game::ObserverMode) {
		FUN_0072B870();
	}
	if (DAT_00B0FD68 == 2 && !Game::ObserverMode) {
		FUN_0072B870();
		goto zero;
	}
	if (!MultiplayerLoadScreenConverter) {
zero:
		DAT_00B0FD68 = 0;
	} else if (DAT_00B0FD68 != 0) {
		return;
	}
	if (Game::ObserverMode) {
		Load_Art_Palette(DAT_00844BC4, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		DAT_00B0FD68 = 2;
	} else {
		if (country == 0) {
			Load_Art_Palette(DAT_00844C0C, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == 1) {
			Load_Art_Palette(DAT_00844C1C, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == 2) {
			Load_Art_Palette(DAT_00844C10, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == 3) {
			Load_Art_Palette(DAT_00844C14, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == 4) {
			Load_Art_Palette(DAT_00844C28, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == 5) {
			Load_Art_Palette(DAT_00844C20, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == 6) {
			Load_Art_Palette(DAT_00844C18, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == 7) {
			Load_Art_Palette(DAT_00844C2C, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == 8) {
			Load_Art_Palette(DAT_00844C24, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == 9) {
			Load_Art_Palette(DAT_00844C30, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		}
		DAT_00B0FD68 = 1;
	}
}

// FUNCTION: GAMEMD 0x0072B820
void __fastcall FUN_0072B820(char const * name)
{
	if (CoopLoadScreenConverter) {
		delete CoopLoadScreenConverter;
		CoopLoadScreenConverter = NULL;
	}
	if (CoopLoadScreenPalette) {
		delete CoopLoadScreenPalette;
		CoopLoadScreenPalette = NULL;
	}
	Load_Art_Palette(name, &CoopLoadScreenPalette, &CoopLoadScreenConverter);
}

// FUNCTION: GAMEMD 0x0072B870
void FUN_0072B870(void)
{
	if (CoopLoadScreenConverter) {
		delete CoopLoadScreenConverter;
		CoopLoadScreenConverter = NULL;
	}
	if (CoopLoadScreenPalette) {
		delete CoopLoadScreenPalette;
		CoopLoadScreenPalette = NULL;
	}
	if (MultiplayerLoadScreenPalette) {
		delete MultiplayerLoadScreenPalette;
		MultiplayerLoadScreenPalette = NULL;
	}
	if (MultiplayerLoadScreenConverter) {
		delete MultiplayerLoadScreenConverter;
		MultiplayerLoadScreenConverter = NULL;
	}
}

SHPStruct * WOLSoundOptionsBackdropShape;

void Load_WOL_Sound_Options_Shape(void);
void Load_WOL_Sound_Options_Palette(void);

// FUNCTION: GAMEMD 0x0072B8E0
void Load_WOL_Sound_Options_Art(void)
{
	if (!WOLSoundOptionsArtLoaded) {
		Load_WOL_Sound_Options_Shape();
		Load_WOL_Sound_Options_Palette();
		WOLSoundOptionsArtLoaded = true;
	}
}

void Free_WOL_Sound_Options_Shape(void);
void Free_WOL_Sound_Options_Palette(void);

// FUNCTION: GAMEMD 0x0072B930
void Free_WOL_Sound_Options_Art(void)
{
	if (WOLSoundOptionsArtLoaded) {
		Free_WOL_Sound_Options_Shape();
		Free_WOL_Sound_Options_Palette();
	}
	WOLSoundOptionsArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072B9B0
bool Is_WOL_Sound_Options_Art_Loaded(void)
{
	return WOLSoundOptionsArtLoaded;
}

// FUNCTION: GAMEMD 0x0072B9C0
PaletteClass * Get_WOL_Sound_Options_Palette(void)
{
	return WOLSoundOptionsPalette;
}

// FUNCTION: GAMEMD 0x0072B9D0
ConvertClass * Get_WOL_Sound_Options_Converter(void)
{
	return WOLSoundOptionsConverter;
}

// FUNCTION: GAMEMD 0x0072B9E0
void Load_WOL_Sound_Options_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		WOLSoundOptionsBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844DC4, WOLSoundOptionsShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072BA10
void Load_WOL_Sound_Options_Palette(void)
{
	Load_Art_Palette(DAT_00844DC8, &WOLSoundOptionsPalette, &WOLSoundOptionsConverter);
}

// FUNCTION: GAMEMD 0x0072BA30
void Free_WOL_Sound_Options_Shape(void)
{
	if (WOLSoundOptionsShapeAllocated) {
		if (WOLSoundOptionsBackdropShape) {
			delete WOLSoundOptionsBackdropShape;
		}
		WOLSoundOptionsShapeAllocated = false;
	}
	WOLSoundOptionsBackdropShape = NULL;
}

// FUNCTION: GAMEMD 0x0072BA80
void Free_WOL_Sound_Options_Palette(void)
{
	if (WOLSoundOptionsPalette) {
		delete WOLSoundOptionsPalette;
		WOLSoundOptionsPalette = NULL;
	}
	if (WOLSoundOptionsConverter) {
		delete WOLSoundOptionsConverter;
		WOLSoundOptionsConverter = NULL;
	}
}

SHPStruct * WOLOptionsBackdropShape;

void Load_WOL_Options_Shape(void);
void Load_WOL_Options_Palette(void);

// FUNCTION: GAMEMD 0x0072BAC0
void Load_WOL_Options_Art(void)
{
	if (!WOLOptionsArtLoaded) {
		Load_WOL_Options_Shape();
		Load_WOL_Options_Palette();
		WOLOptionsArtLoaded = true;
	}
}

void Free_WOL_Options_Shape(void);
void Free_WOL_Options_Palette(void);

// FUNCTION: GAMEMD 0x0072BB10
void Free_WOL_Options_Art(void)
{
	if (WOLOptionsArtLoaded) {
		Free_WOL_Options_Shape();
		Free_WOL_Options_Palette();
	}
	WOLOptionsArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072BB90
bool Is_WOL_Options_Art_Loaded(void)
{
	return WOLOptionsArtLoaded;
}

// FUNCTION: GAMEMD 0x0072BBA0
PaletteClass * Get_WOL_Options_Palette(void)
{
	return WOLOptionsPalette;
}

// FUNCTION: GAMEMD 0x0072BBB0
ConvertClass * Get_WOL_Options_Converter(void)
{
	return WOLOptionsConverter;
}

// FUNCTION: GAMEMD 0x0072BBC0
void Load_WOL_Options_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		WOLOptionsBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844DBC, WOLOptionsShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072BBF0
void Load_WOL_Options_Palette(void)
{
	Load_Art_Palette(DAT_00844DC0, &WOLOptionsPalette, &WOLOptionsConverter);
}

// FUNCTION: GAMEMD 0x0072BC10
void Free_WOL_Options_Shape(void)
{
	if (WOLOptionsShapeAllocated) {
		if (WOLOptionsBackdropShape) {
			delete WOLOptionsBackdropShape;
		}
		WOLOptionsShapeAllocated = false;
	}
	WOLOptionsBackdropShape = NULL;
}

// FUNCTION: GAMEMD 0x0072BC60
void Free_WOL_Options_Palette(void)
{
	if (WOLOptionsPalette) {
		delete WOLOptionsPalette;
		WOLOptionsPalette = NULL;
	}
	if (WOLOptionsConverter) {
		delete WOLOptionsConverter;
		WOLOptionsConverter = NULL;
	}
}

SHPStruct * AutoLoginQueryBackdropShape;

void Load_Auto_Login_Query_Shape(void);
void Load_Auto_Login_Query_Palette(void);

// FUNCTION: GAMEMD 0x0072BCA0
void Load_Auto_Login_Query_Art(void)
{
	if (!AutoLoginQueryArtLoaded) {
		Load_Auto_Login_Query_Shape();
		Load_Auto_Login_Query_Palette();
		AutoLoginQueryArtLoaded = true;
	}
}

void Free_Auto_Login_Query_Shape(void);
void Free_Auto_Login_Query_Palette(void);

// FUNCTION: GAMEMD 0x0072BCF0
void Free_Auto_Login_Query_Art(void)
{
	if (AutoLoginQueryArtLoaded) {
		Free_Auto_Login_Query_Shape();
		Free_Auto_Login_Query_Palette();
	}
	AutoLoginQueryArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072BD70
bool Is_Auto_Login_Query_Art_Loaded(void)
{
	return AutoLoginQueryArtLoaded;
}

// FUNCTION: GAMEMD 0x0072BD80
PaletteClass * Get_Auto_Login_Query_Palette(void)
{
	return AutoLoginQueryPalette;
}

// FUNCTION: GAMEMD 0x0072BD90
ConvertClass * Get_Auto_Login_Query_Converter(void)
{
	return AutoLoginQueryConverter;
}

// FUNCTION: GAMEMD 0x0072BDA0
void Load_Auto_Login_Query_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		AutoLoginQueryBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844DB4, AutoLoginQueryShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072BDD0
void Load_Auto_Login_Query_Palette(void)
{
	Load_Art_Palette(DAT_00844DB8, &AutoLoginQueryPalette, &AutoLoginQueryConverter);
}

// FUNCTION: GAMEMD 0x0072BDF0
void Free_Auto_Login_Query_Shape(void)
{
	if (AutoLoginQueryShapeAllocated) {
		if (AutoLoginQueryBackdropShape) {
			delete AutoLoginQueryBackdropShape;
		}
		AutoLoginQueryShapeAllocated = false;
	}
	AutoLoginQueryBackdropShape = NULL;
}

// FUNCTION: GAMEMD 0x0072BE40
void Free_Auto_Login_Query_Palette(void)
{
	if (AutoLoginQueryPalette) {
		delete AutoLoginQueryPalette;
		AutoLoginQueryPalette = NULL;
	}
	if (AutoLoginQueryConverter) {
		delete AutoLoginQueryConverter;
		AutoLoginQueryConverter = NULL;
	}
}

SHPStruct * QuickMatchBackdropShape;

void Load_Quick_Match_Shape(void);
void Load_Quick_Match_Palette(void);

// FUNCTION: GAMEMD 0x0072BE80
void Load_Quick_Match_Art(void)
{
	if (!QuickMatchArtLoaded) {
		Load_Quick_Match_Shape();
		Load_Quick_Match_Palette();
		QuickMatchArtLoaded = true;
	}
}

void Free_Quick_Match_Shape(void);
void Free_Quick_Match_Palette(void);

// FUNCTION: GAMEMD 0x0072BED0
void Free_Quick_Match_Art(void)
{
	if (QuickMatchArtLoaded) {
		Free_Quick_Match_Shape();
		Free_Quick_Match_Palette();
	}
	QuickMatchArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072BF50
bool Is_Quick_Match_Art_Loaded(void)
{
	return QuickMatchArtLoaded;
}

// FUNCTION: GAMEMD 0x0072BF60
PaletteClass * Get_Quick_Match_Palette(void)
{
	return QuickMatchPalette;
}

// FUNCTION: GAMEMD 0x0072BF70
ConvertClass * Get_Quick_Match_Converter(void)
{
	return QuickMatchConverter;
}

// FUNCTION: GAMEMD 0x0072BF80
void Load_Quick_Match_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		QuickMatchBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844DAC, QuickMatchShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072BFB0
void Load_Quick_Match_Palette(void)
{
	Load_Art_Palette(DAT_00844DB0, &QuickMatchPalette, &QuickMatchConverter);
}

// FUNCTION: GAMEMD 0x0072BFD0
void Free_Quick_Match_Shape(void)
{
	if (QuickMatchShapeAllocated) {
		if (QuickMatchBackdropShape) {
			delete QuickMatchBackdropShape;
		}
		QuickMatchShapeAllocated = false;
	}
	QuickMatchBackdropShape = NULL;
}

// FUNCTION: GAMEMD 0x0072C020
void Free_Quick_Match_Palette(void)
{
	if (QuickMatchPalette) {
		delete QuickMatchPalette;
		QuickMatchPalette = NULL;
	}
	if (QuickMatchConverter) {
		delete QuickMatchConverter;
		QuickMatchConverter = NULL;
	}
}

SHPStruct * BuddyListBackdropShape;

void Load_Buddy_List_Shape(void);
void Load_Buddy_List_Palette(void);

// FUNCTION: GAMEMD 0x0072C060
void Load_Buddy_List_Art(void)
{
	if (!BuddyListArtLoaded) {
		Load_Buddy_List_Shape();
		Load_Buddy_List_Palette();
		BuddyListArtLoaded = true;
	}
}

void Free_Buddy_List_Shape(void);
void Free_Buddy_List_Palette(void);

// FUNCTION: GAMEMD 0x0072C0B0
void Free_Buddy_List_Art(void)
{
	if (BuddyListArtLoaded) {
		Free_Buddy_List_Shape();
		Free_Buddy_List_Palette();
	}
	BuddyListArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072C130
bool Is_Buddy_List_Art_Loaded(void)
{
	return BuddyListArtLoaded;
}

// FUNCTION: GAMEMD 0x0072C140
PaletteClass * Get_Buddy_List_Palette(void)
{
	return BuddyListPalette;
}

// FUNCTION: GAMEMD 0x0072C150
ConvertClass * Get_Buddy_List_Converter(void)
{
	return BuddyListConverter;
}

// FUNCTION: GAMEMD 0x0072C160
void Load_Buddy_List_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		BuddyListBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844DA4, BuddyListShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072C190
void Load_Buddy_List_Palette(void)
{
	Load_Art_Palette(DAT_00844DA8, &BuddyListPalette, &BuddyListConverter);
}

// FUNCTION: GAMEMD 0x0072C1B0
void Free_Buddy_List_Shape(void)
{
	if (BuddyListShapeAllocated) {
		if (BuddyListBackdropShape) {
			delete BuddyListBackdropShape;
		}
		BuddyListShapeAllocated = false;
	}
	BuddyListBackdropShape = NULL;
}

// FUNCTION: GAMEMD 0x0072C200
void Free_Buddy_List_Palette(void)
{
	if (BuddyListPalette) {
		delete BuddyListPalette;
		BuddyListPalette = NULL;
	}
	if (BuddyListConverter) {
		delete BuddyListConverter;
		BuddyListConverter = NULL;
	}
}

SHPStruct * NewNickBackdropShape;

void Load_New_Nick_Shape(void);
void Load_New_Nick_Palette(void);

// FUNCTION: GAMEMD 0x0072C240
void Load_New_Nick_Art(void)
{
	if (!NewNickArtLoaded) {
		Load_New_Nick_Shape();
		Load_New_Nick_Palette();
		NewNickArtLoaded = true;
	}
}

void Free_New_Nick_Shape(void);
void Free_New_Nick_Palette(void);

// FUNCTION: GAMEMD 0x0072C290
void Free_New_Nick_Art(void)
{
	if (NewNickArtLoaded) {
		Free_New_Nick_Shape();
		Free_New_Nick_Palette();
	}
	NewNickArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072C310
bool Is_New_Nick_Art_Loaded(void)
{
	return NewNickArtLoaded;
}

// FUNCTION: GAMEMD 0x0072C320
PaletteClass * Get_New_Nick_Palette(void)
{
	return NewNickPalette;
}

// FUNCTION: GAMEMD 0x0072C330
ConvertClass * Get_New_Nick_Converter(void)
{
	return NewNickConverter;
}

// FUNCTION: GAMEMD 0x0072C340
void Load_New_Nick_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		NewNickBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D9C, NewNickShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072C370
void Load_New_Nick_Palette(void)
{
	Load_Art_Palette(DAT_00844DA0, &NewNickPalette, &NewNickConverter);
}

// FUNCTION: GAMEMD 0x0072C390
void Free_New_Nick_Shape(void)
{
	if (NewNickShapeAllocated) {
		if (NewNickBackdropShape) {
			delete NewNickBackdropShape;
		}
		NewNickShapeAllocated = false;
	}
	NewNickBackdropShape = NULL;
}

// FUNCTION: GAMEMD 0x0072C3E0
void Free_New_Nick_Palette(void)
{
	if (NewNickPalette) {
		delete NewNickPalette;
		NewNickPalette = NULL;
	}
	if (NewNickConverter) {
		delete NewNickConverter;
		NewNickConverter = NULL;
	}
}

SHPStruct * RegistrationScreenBackdropShape;

void Load_Registration_Screen_Shape(void);
void Load_Registration_Screen_Palette(void);

// FUNCTION: GAMEMD 0x0072C420
void Load_Registration_Screen_Art(void)
{
	if (!RegistrationScreenArtLoaded) {
		Load_Registration_Screen_Shape();
		Load_Registration_Screen_Palette();
		RegistrationScreenArtLoaded = true;
	}
}

void Free_Registration_Screen_Shape(void);
void Free_Registration_Screen_Palette(void);

// FUNCTION: GAMEMD 0x0072C470
void Free_Registration_Screen_Art(void)
{
	if (RegistrationScreenArtLoaded) {
		Free_Registration_Screen_Shape();
		Free_Registration_Screen_Palette();
	}
	RegistrationScreenArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072C4F0
bool Is_Registration_Screen_Art_Loaded(void)
{
	return RegistrationScreenArtLoaded;
}

// FUNCTION: GAMEMD 0x0072C500
PaletteClass * Get_Registration_Screen_Palette(void)
{
	return RegistrationScreenPalette;
}

// FUNCTION: GAMEMD 0x0072C510
ConvertClass * Get_Registration_Screen_Converter(void)
{
	return RegistrationScreenConverter;
}

// FUNCTION: GAMEMD 0x0072C520
void Load_Registration_Screen_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		RegistrationScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D94, RegistrationScreenShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072C550
void Load_Registration_Screen_Palette(void)
{
	Load_Art_Palette(DAT_00844D98, &RegistrationScreenPalette, &RegistrationScreenConverter);
}

// FUNCTION: GAMEMD 0x0072C570
void Free_Registration_Screen_Shape(void)
{
	if (RegistrationScreenShapeAllocated) {
		if (RegistrationScreenBackdropShape) {
			delete RegistrationScreenBackdropShape;
		}
		RegistrationScreenShapeAllocated = false;
	}
	RegistrationScreenBackdropShape = NULL;
}

// FUNCTION: GAMEMD 0x0072C5C0
void Free_Registration_Screen_Palette(void)
{
	if (RegistrationScreenPalette) {
		delete RegistrationScreenPalette;
		RegistrationScreenPalette = NULL;
	}
	if (RegistrationScreenConverter) {
		delete RegistrationScreenConverter;
		RegistrationScreenConverter = NULL;
	}
}

SHPStruct * LoginScreenBackdropShape;

void Load_Login_Screen_Shape(void);
void Load_Login_Screen_Palette(void);

// FUNCTION: GAMEMD 0x0072C600
void Load_Login_Screen_Art(void)
{
	if (!LoginScreenArtLoaded) {
		Load_Login_Screen_Shape();
		Load_Login_Screen_Palette();
		LoginScreenArtLoaded = true;
	}
}

void Free_Login_Screen_Shape(void);
void Free_Login_Screen_Palette(void);

// FUNCTION: GAMEMD 0x0072C650
void Free_Login_Screen_Art(void)
{
	if (LoginScreenArtLoaded) {
		Free_Login_Screen_Shape();
		Free_Login_Screen_Palette();
	}
	LoginScreenArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072C6D0
bool Is_Login_Screen_Art_Loaded(void)
{
	return LoginScreenArtLoaded;
}

// FUNCTION: GAMEMD 0x0072C6E0
PaletteClass * Get_Login_Screen_Palette(void)
{
	return LoginScreenPalette;
}

// FUNCTION: GAMEMD 0x0072C6F0
ConvertClass * Get_Login_Screen_Converter(void)
{
	return LoginScreenConverter;
}

// FUNCTION: GAMEMD 0x0072C700
void Load_Login_Screen_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		LoginScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D8C, LoginScreenShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072C730
void Load_Login_Screen_Palette(void)
{
	Load_Art_Palette(DAT_00844D90, &LoginScreenPalette, &LoginScreenConverter);
}

// FUNCTION: GAMEMD 0x0072C750
void Free_Login_Screen_Shape(void)
{
	if (LoginScreenShapeAllocated) {
		if (LoginScreenBackdropShape) {
			delete LoginScreenBackdropShape;
		}
		LoginScreenShapeAllocated = false;
	}
	LoginScreenBackdropShape = NULL;
}

// FUNCTION: GAMEMD 0x0072C7A0
void Free_Login_Screen_Palette(void)
{
	if (LoginScreenPalette) {
		delete LoginScreenPalette;
		LoginScreenPalette = NULL;
	}
	if (LoginScreenConverter) {
		delete LoginScreenConverter;
		LoginScreenConverter = NULL;
	}
}

SHPStruct * MultiplaySelectionBackdropShape;

void Load_Multiplay_Selection_Shape(void);
void Load_Multiplay_Selection_Palette(void);

// FUNCTION: GAMEMD 0x0072C7E0
void Load_Multiplay_Selection_Art(void)
{
	if (!MultiplaySelectionArtLoaded) {
		Load_Multiplay_Selection_Shape();
		Load_Multiplay_Selection_Palette();
		MultiplaySelectionArtLoaded = true;
	}
}

void Free_Multiplay_Selection_Shape(void);
void Free_Multiplay_Selection_Palette(void);

// FUNCTION: GAMEMD 0x0072C830
void Free_Multiplay_Selection_Art(void)
{
	if (MultiplaySelectionArtLoaded) {
		Free_Multiplay_Selection_Shape();
		Free_Multiplay_Selection_Palette();
	}
	MultiplaySelectionArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072C8B0
bool Is_Multiplay_Selection_Art_Loaded(void)
{
	return MultiplaySelectionArtLoaded;
}

// FUNCTION: GAMEMD 0x0072C8C0
PaletteClass * Get_Multiplay_Selection_Palette(void)
{
	return MultiplaySelectionPalette;
}

// FUNCTION: GAMEMD 0x0072C8D0
ConvertClass * Get_Multiplay_Selection_Converter(void)
{
	return MultiplaySelectionConverter;
}

// FUNCTION: GAMEMD 0x0072C8E0
void Load_Multiplay_Selection_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		MultiplaySelectionBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D84, MultiplaySelectionShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072C910
void Load_Multiplay_Selection_Palette(void)
{
	Load_Art_Palette(DAT_00844D88, &MultiplaySelectionPalette, &MultiplaySelectionConverter);
}

// FUNCTION: GAMEMD 0x0072C930
void Free_Multiplay_Selection_Shape(void)
{
	if (MultiplaySelectionShapeAllocated) {
		if (MultiplaySelectionBackdropShape) {
			delete MultiplaySelectionBackdropShape;
		}
		MultiplaySelectionShapeAllocated = false;
	}
	MultiplaySelectionBackdropShape = NULL;
}

// FUNCTION: GAMEMD 0x0072C980
void Free_Multiplay_Selection_Palette(void)
{
	if (MultiplaySelectionPalette) {
		delete MultiplaySelectionPalette;
		MultiplaySelectionPalette = NULL;
	}
	if (MultiplaySelectionConverter) {
		delete MultiplaySelectionConverter;
		MultiplaySelectionConverter = NULL;
	}
}

SHPStruct * MyInformationBackdropShape;

void Load_My_Information_Shape(void);
void Load_My_Information_Palette(void);

// FUNCTION: GAMEMD 0x0072C9C0
void Load_My_Information_Art(void)
{
	if (!MyInformationArtLoaded) {
		Load_My_Information_Shape();
		Load_My_Information_Palette();
		MyInformationArtLoaded = true;
	}
}

void Free_My_Information_Shape(void);
void Free_My_Information_Palette(void);

// FUNCTION: GAMEMD 0x0072CA10
void Free_My_Information_Art(void)
{
	if (MyInformationArtLoaded) {
		Free_My_Information_Shape();
		Free_My_Information_Palette();
	}
	MyInformationArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072CA90
bool Is_My_Information_Art_Loaded(void)
{
	return MyInformationArtLoaded;
}

// FUNCTION: GAMEMD 0x0072CAA0
PaletteClass * Get_My_Information_Palette(void)
{
	return MyInformationPalette;
}

// FUNCTION: GAMEMD 0x0072CAB0
ConvertClass * Get_My_Information_Converter(void)
{
	return MyInformationConverter;
}

// FUNCTION: GAMEMD 0x0072CAC0
void Load_My_Information_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		MyInformationBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D7C, MyInformationShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072CAF0
void Load_My_Information_Palette(void)
{
	Load_Art_Palette(DAT_00844D80, &MyInformationPalette, &MyInformationConverter);
}

// FUNCTION: GAMEMD 0x0072CB10
void Free_My_Information_Shape(void)
{
	if (MyInformationShapeAllocated) {
		if (MyInformationBackdropShape) {
			delete MyInformationBackdropShape;
		}
		MyInformationShapeAllocated = false;
	}
	MyInformationBackdropShape = NULL;
}

// FUNCTION: GAMEMD 0x0072CB60
void Free_My_Information_Palette(void)
{
	if (MyInformationPalette) {
		delete MyInformationPalette;
		MyInformationPalette = NULL;
	}
	if (MyInformationConverter) {
		delete MyInformationConverter;
		MyInformationConverter = NULL;
	}
}
SHPStruct * WaitCyloAnimShape;

void Load_Wait_Cylo_Shape(void);
void Load_Wait_Cylo_Palette(void);

// FUNCTION: GAMEMD 0x0072CBA0
void Load_Wait_Cylo_Art(void)
{
	if (!WaitCyloArtLoaded) {
		Load_Wait_Cylo_Shape();
		Load_Wait_Cylo_Palette();
		WaitCyloArtLoaded = true;
	}
}

void Free_Wait_Cylo_Shape(void);
void Free_Wait_Cylo_Palette(void);

// FUNCTION: GAMEMD 0x0072CBE0
void Free_Wait_Cylo_Art(void)
{
	if (WaitCyloArtLoaded) {
		Free_Wait_Cylo_Shape();
		Free_Wait_Cylo_Palette();
	}
	WaitCyloArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072CC60
bool Is_Wait_Cylo_Art_Loaded(void)
{
	return WaitCyloArtLoaded;
}

// FUNCTION: GAMEMD 0x0072CC70
PaletteClass * Get_Wait_Cylo_Palette(void)
{
	return WaitCyloPalette;
}

// FUNCTION: GAMEMD 0x0072CC80
ConvertClass * Get_Wait_Cylo_Converter(void)
{
	return WaitCyloConverter;
}

// FUNCTION: GAMEMD 0x0072CC90
void Load_Wait_Cylo_Shape(void)
{
	WaitCyloAnimShape = (SHPStruct *)FileSystem::LoadWholeFileEx("WAITCYLO.SHP", WaitCyloShapeAllocated);
}

// FUNCTION: GAMEMD 0x0072CCB0
void Load_Wait_Cylo_Palette(void)
{
	Load_Art_Palette("WAITCYLO.PAL", &WaitCyloPalette, &WaitCyloConverter);
}

// FUNCTION: GAMEMD 0x0072CCD0
void Free_Wait_Cylo_Shape(void)
{
	if (WaitCyloShapeAllocated) {
		if (WaitCyloAnimShape) {
			delete WaitCyloAnimShape;
		}
		WaitCyloShapeAllocated = false;
	}
	WaitCyloAnimShape = NULL;
}

// FUNCTION: GAMEMD 0x0072CD20
void Free_Wait_Cylo_Palette(void)
{
	if (WaitCyloPalette) {
		delete WaitCyloPalette;
		WaitCyloPalette = NULL;
	}
	if (WaitCyloConverter) {
		delete WaitCyloConverter;
		WaitCyloConverter = NULL;
	}
}
SHPStruct * CustomMatchLobbyBackdropShape;

void Load_Custom_Match_Lobby_Shape(void);
void Load_Custom_Match_Lobby_Palette(void);

// FUNCTION: GAMEMD 0x0072CD60
void Load_Custom_Match_Lobby_Art(void)
{
	if (!CustomMatchLobbyArtLoaded) {
		Load_Custom_Match_Lobby_Shape();
		Load_Custom_Match_Lobby_Palette();
		CustomMatchLobbyArtLoaded = true;
	}
}

void Free_Custom_Match_Lobby_Shape(void);
void Free_Custom_Match_Lobby_Palette(void);

// FUNCTION: GAMEMD 0x0072CDB0
void Free_Custom_Match_Lobby_Art(void)
{
	if (CustomMatchLobbyArtLoaded) {
		Free_Custom_Match_Lobby_Shape();
		Free_Custom_Match_Lobby_Palette();
	}
	CustomMatchLobbyArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072CE30
bool Is_Custom_Match_Lobby_Art_Loaded(void)
{
	return CustomMatchLobbyArtLoaded;
}

// FUNCTION: GAMEMD 0x0072CE40
PaletteClass * Get_Custom_Match_Lobby_Palette(void)
{
	return CustomMatchLobbyPalette;
}

// FUNCTION: GAMEMD 0x0072CE50
ConvertClass * Get_Custom_Match_Lobby_Converter(void)
{
	return CustomMatchLobbyConverter;
}

// FUNCTION: GAMEMD 0x0072CE60
void Load_Custom_Match_Lobby_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		CustomMatchLobbyBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D74, CustomMatchLobbyShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072CE90
void Load_Custom_Match_Lobby_Palette(void)
{
	Load_Art_Palette(DAT_00844D78, &CustomMatchLobbyPalette, &CustomMatchLobbyConverter);
}

// FUNCTION: GAMEMD 0x0072CEB0
void Free_Custom_Match_Lobby_Shape(void)
{
	if (CustomMatchLobbyShapeAllocated) {
		if (CustomMatchLobbyBackdropShape) {
			delete CustomMatchLobbyBackdropShape;
		}
		CustomMatchLobbyShapeAllocated = false;
	}
	CustomMatchLobbyBackdropShape = NULL;
}

// FUNCTION: GAMEMD 0x0072CF00
void Free_Custom_Match_Lobby_Palette(void)
{
	if (CustomMatchLobbyPalette) {
		delete CustomMatchLobbyPalette;
		CustomMatchLobbyPalette = NULL;
	}
	if (CustomMatchLobbyConverter) {
		delete CustomMatchLobbyConverter;
		CustomMatchLobbyConverter = NULL;
	}
}
SHPStruct * CoopGameSetupBackdropShape;

void Load_Coop_Game_Setup_Shape(void);
void Load_Coop_Game_Setup_Palette(void);

// FUNCTION: GAMEMD 0x0072CF40
void Load_Coop_Game_Setup_Art(void)
{
	if (!CoopGameSetupArtLoaded) {
		Load_Coop_Game_Setup_Shape();
		Load_Coop_Game_Setup_Palette();
		CoopGameSetupArtLoaded = true;
	}
}

void Free_Coop_Game_Setup_Shape(void);
void Free_Coop_Game_Setup_Palette(void);

// FUNCTION: GAMEMD 0x0072CF90
void Free_Coop_Game_Setup_Art(void)
{
	if (CoopGameSetupArtLoaded) {
		Free_Coop_Game_Setup_Shape();
		Free_Coop_Game_Setup_Palette();
	}
	CoopGameSetupArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072D010
bool Is_Coop_Game_Setup_Art_Loaded(void)
{
	return CoopGameSetupArtLoaded;
}

// FUNCTION: GAMEMD 0x0072D020
PaletteClass * Get_Coop_Game_Setup_Palette(void)
{
	return CoopGameSetupPalette;
}

// FUNCTION: GAMEMD 0x0072D030
ConvertClass * Get_Coop_Game_Setup_Converter(void)
{
	return CoopGameSetupConverter;
}

// FUNCTION: GAMEMD 0x0072D040
void Load_Coop_Game_Setup_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		CoopGameSetupBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D6C, CoopGameSetupShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072D070
void Load_Coop_Game_Setup_Palette(void)
{
	Load_Art_Palette(DAT_00844D70, &CoopGameSetupPalette, &CoopGameSetupConverter);
}

// FUNCTION: GAMEMD 0x0072D090
void Free_Coop_Game_Setup_Shape(void)
{
	if (CoopGameSetupShapeAllocated) {
		if (CoopGameSetupBackdropShape) {
			delete CoopGameSetupBackdropShape;
		}
		CoopGameSetupShapeAllocated = false;
	}
	CoopGameSetupBackdropShape = NULL;
}

// FUNCTION: GAMEMD 0x0072D0E0
void Free_Coop_Game_Setup_Palette(void)
{
	if (CoopGameSetupPalette) {
		delete CoopGameSetupPalette;
		CoopGameSetupPalette = NULL;
	}
	if (CoopGameSetupConverter) {
		delete CoopGameSetupConverter;
		CoopGameSetupConverter = NULL;
	}
}
SHPStruct * CustomizeBattleBackdropShape;

void Load_Customize_Battle_Shape(void);
void Load_Customize_Battle_Palette(void);

// FUNCTION: GAMEMD 0x0072D120
void Load_Customize_Battle_Art(void)
{
	if (!CustomizeBattleArtLoaded) {
		Load_Customize_Battle_Shape();
		Load_Customize_Battle_Palette();
		CustomizeBattleArtLoaded = true;
	}
}

void Free_Customize_Battle_Shape(void);
void Free_Customize_Battle_Palette(void);

// FUNCTION: GAMEMD 0x0072D170
void Free_Customize_Battle_Art(void)
{
	if (CustomizeBattleArtLoaded) {
		Free_Customize_Battle_Shape();
		Free_Customize_Battle_Palette();
	}
	CustomizeBattleArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072D1F0
bool Is_Customize_Battle_Art_Loaded(void)
{
	return CustomizeBattleArtLoaded;
}

// FUNCTION: GAMEMD 0x0072D200
PaletteClass * Get_Customize_Battle_Palette(void)
{
	return CustomizeBattlePalette;
}

// FUNCTION: GAMEMD 0x0072D210
ConvertClass * Get_Customize_Battle_Converter(void)
{
	return CustomizeBattleConverter;
}

// FUNCTION: GAMEMD 0x0072D220
void Load_Customize_Battle_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		CustomizeBattleBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D64, CustomizeBattleShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072D250
void Load_Customize_Battle_Palette(void)
{
	Load_Art_Palette(DAT_00844D68, &CustomizeBattlePalette, &CustomizeBattleConverter);
}

// FUNCTION: GAMEMD 0x0072D270
void Free_Customize_Battle_Shape(void)
{
	if (CustomizeBattleShapeAllocated) {
		if (CustomizeBattleBackdropShape) {
			delete CustomizeBattleBackdropShape;
		}
		CustomizeBattleShapeAllocated = false;
	}
	CustomizeBattleBackdropShape = NULL;
}

// FUNCTION: GAMEMD 0x0072D2C0
void Free_Customize_Battle_Palette(void)
{
	if (CustomizeBattlePalette) {
		delete CustomizeBattlePalette;
		CustomizeBattlePalette = NULL;
	}
	if (CustomizeBattleConverter) {
		delete CustomizeBattleConverter;
		CustomizeBattleConverter = NULL;
	}
}

SHPStruct * DAT_00B0FB34;
SHPStruct * DAT_00B0FB00;
SHPStruct * DAT_00B0FB30;

void __fastcall FUN_0072D460(int index);

// FUNCTION: GAMEMD 0x0072D300
void __fastcall FUN_0072D300(int index)
{
	if (!SideScoreScreenLoaded) {
		FUN_0072D460(index);
		char const * name;
		if (index == 0) {
			name = DAT_00844BC8;
		} else {
			name = DAT_00844BCC;
			if (index != 1) {
				name = DAT_00844BD0;
			}
		}
		Load_Art_Palette(name, &SideScoreScreenPalette, &SideScoreScreenConverter);
		SideScoreScreenLoaded = true;
	}
}

void FUN_0072D650(void);
void FUN_0072D6F0(void);

// FUNCTION: GAMEMD 0x0072D350
void FUN_0072D350(void)
{
	if (SideScoreScreenLoaded) {
		SideScoreScreenLoaded = false;
		FUN_0072D650();
		FUN_0072D6F0();
	}
}

// FUNCTION: GAMEMD 0x0072D430
bool FUN_0072D430(void)
{
	return SideScoreScreenLoaded;
}

// FUNCTION: GAMEMD 0x0072D440
PaletteClass * FUN_0072D440(void)
{
	return SideScoreScreenPalette;
}

// FUNCTION: GAMEMD 0x0072D450
ConvertClass * FUN_0072D450(void)
{
	return SideScoreScreenConverter;
}

// FUNCTION: GAMEMD 0x0072D460
void __fastcall FUN_0072D460(int index)
{
	if (index == 0) {
		if (VideoModeWidth == 0x280) {
			DAT_00B0FB34 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C58, DAT_00B0FC70);
			DAT_00B0FB00 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C60, DAT_00B0FC71);
			DAT_00B0FB30 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C68, DAT_00B0FC72);
		} else {
			DAT_00B0FB34 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C5C, DAT_00B0FC70);
			DAT_00B0FB00 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C64, DAT_00B0FC71);
			DAT_00B0FB30 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C6C, DAT_00B0FC72);
		}
	} else if (index == 1) {
		if (VideoModeWidth == 0x280) {
			DAT_00B0FB34 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C70, DAT_00B0FC70);
			DAT_00B0FB00 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C78, DAT_00B0FC71);
			DAT_00B0FB30 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C80, DAT_00B0FC72);
		} else {
			DAT_00B0FB34 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C74, DAT_00B0FC70);
			DAT_00B0FB00 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C7C, DAT_00B0FC71);
			DAT_00B0FB30 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C84, DAT_00B0FC72);
		}
	} else {
		if (VideoModeWidth == 0x280) {
			DAT_00B0FB34 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C88, DAT_00B0FC70);
			DAT_00B0FB00 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C90, DAT_00B0FC71);
			DAT_00B0FB30 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C98, DAT_00B0FC72);
		} else {
			DAT_00B0FB34 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C8C, DAT_00B0FC70);
			DAT_00B0FB00 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C94, DAT_00B0FC71);
			DAT_00B0FB30 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844C9C, DAT_00B0FC72);
		}
	}
}

// FUNCTION: GAMEMD 0x0072D610
void __fastcall FUN_0072D610(int index)
{
	if (index == 0) {
		Load_Art_Palette(DAT_00844BC8, &SideScoreScreenPalette, &SideScoreScreenConverter);
	} else {
		Load_Art_Palette((index == 1) ? DAT_00844BCC : DAT_00844BD0, &SideScoreScreenPalette, &SideScoreScreenConverter);
	}
}

// FUNCTION: GAMEMD 0x0072D650
void FUN_0072D650(void)
{
	if (DAT_00B0FC70) {
		if (DAT_00B0FB34) {
			delete DAT_00B0FB34;
		}
		DAT_00B0FC70 = false;
	}
	DAT_00B0FB34 = NULL;
	if (DAT_00B0FC71) {
		if (DAT_00B0FB00) {
			delete DAT_00B0FB00;
		}
		DAT_00B0FC71 = false;
	}
	DAT_00B0FB00 = NULL;
	if (DAT_00B0FC72) {
		if (DAT_00B0FB30) {
			delete DAT_00B0FB30;
		}
		DAT_00B0FC72 = false;
	}
	DAT_00B0FB30 = NULL;
}

// FUNCTION: GAMEMD 0x0072D6F0
void FUN_0072D6F0(void)
{
	if (SideScoreScreenPalette) {
		delete SideScoreScreenPalette;
		SideScoreScreenPalette = NULL;
	}
	if (SideScoreScreenConverter) {
		delete SideScoreScreenConverter;
		SideScoreScreenConverter = NULL;
	}
}

SHPStruct * DAT_00B0FB1C;

void __fastcall FUN_0072D830(int index);

// FUNCTION: GAMEMD 0x0072D730
void __fastcall FUN_0072D730(int index)
{
	if (!MultiplayerScoreScreenLoaded) {
		FUN_0072D830(index);
		Load_Art_Palette(
			index == 0 ? DAT_00844BD4
					   : index == 1 ? DAT_00844BD8 : DAT_00844BDC,
			&MultiplayerScoreScreenPalette,
			&MultiplayerScoreScreenConverter);
		MultiplayerScoreScreenLoaded = true;
	}
}

void FUN_0072D910(void);
void FUN_0072D960(void);

// FUNCTION: GAMEMD 0x0072D780
void FUN_0072D780(void)
{
	if (MultiplayerScoreScreenLoaded) {
		MultiplayerScoreScreenLoaded = false;
		FUN_0072D910();
		FUN_0072D960();
	}
}

// FUNCTION: GAMEMD 0x0072D800
bool FUN_0072D800(void)
{
	return MultiplayerScoreScreenLoaded;
}

// FUNCTION: GAMEMD 0x0072D810
PaletteClass * FUN_0072D810(void)
{
	return MultiplayerScoreScreenPalette;
}

// FUNCTION: GAMEMD 0x0072D820
ConvertClass * FUN_0072D820(void)
{
	return MultiplayerScoreScreenConverter;
}

// FUNCTION: GAMEMD 0x0072D830
void __fastcall FUN_0072D830(int index)
{
	if (index == 0) {
		if (VideoModeWidth == 0x280) {
			DAT_00B0FB1C = (SHPStruct *)FileSystem::LoadWholeFileEx(
				DAT_00844CA0, DAT_00B0FC7D);
			return;
		} else {
			DAT_00B0FB1C = (SHPStruct *)FileSystem::LoadWholeFileEx(
				DAT_00844CA4, DAT_00B0FC7D);
			return;
		}
	} else if (index == 1) {
		if (VideoModeWidth == 0x280) {
			DAT_00B0FB1C = (SHPStruct *)FileSystem::LoadWholeFileEx(
				DAT_00844CA8, DAT_00B0FC7D);
			return;
		} else {
			DAT_00B0FB1C = (SHPStruct *)FileSystem::LoadWholeFileEx(
				DAT_00844CAC, DAT_00B0FC7D);
			return;
		}
	} else {
		if (VideoModeWidth == 0x280) {
			DAT_00B0FB1C = (SHPStruct *)FileSystem::LoadWholeFileEx(
				DAT_00844CB0, DAT_00B0FC7D);
			return;
		} else {
			DAT_00B0FB1C = (SHPStruct *)FileSystem::LoadWholeFileEx(
				DAT_00844CB4, DAT_00B0FC7D);
			return;
		}
	}
}

bool DAT_00B0FCC8;
SHPStruct * DAT_00B0FB10;
SHPStruct * DAT_00B0F9F8;
SHPStruct * DAT_00B0FA6C;

// FUNCTION: GAMEMD 0x0072D8D0
void __fastcall FUN_0072D8D0(int index)
{
	if (index == 0) {
		Load_Art_Palette(DAT_00844BD4, &MultiplayerScoreScreenPalette, &MultiplayerScoreScreenConverter);
	} else {
		Load_Art_Palette((index == 1) ? DAT_00844BD8 : DAT_00844BDC, &MultiplayerScoreScreenPalette, &MultiplayerScoreScreenConverter);
	}
}

// FUNCTION: GAMEMD 0x0072D910
void FUN_0072D910(void)
{
	if (DAT_00B0FC7D) {
		if (DAT_00B0FB1C) {
			delete DAT_00B0FB1C;
		}
		DAT_00B0FC7D = false;
	}
	DAT_00B0FB1C = NULL;
}

// FUNCTION: GAMEMD 0x0072D960
void FUN_0072D960(void)
{
	if (MultiplayerScoreScreenPalette) {
		delete MultiplayerScoreScreenPalette;
		MultiplayerScoreScreenPalette = NULL;
	}
	if (MultiplayerScoreScreenConverter) {
		delete MultiplayerScoreScreenConverter;
		MultiplayerScoreScreenConverter = NULL;
	}
}

void Load_Side_Animation_Shapes(void);
void Load_Side_Animation_Palette(void);

// FUNCTION: GAMEMD 0x0072D9A0
void FUN_0072D9A0(void)
{
	Load_Side_Animation_Shapes();
	Load_Side_Animation_Palette();
}

void FUN_0072DC20(void);
void FUN_0072DCF0(void);

// FUNCTION: GAMEMD 0x0072DAA0
void FUN_0072DAA0(void)
{
	FUN_0072DC20();
	FUN_0072DCF0();
}

// FUNCTION: GAMEMD 0x0072DAB0
PaletteClass * FUN_0072DAB0(void)
{
	return FSScreenPalette;
}

// FUNCTION: GAMEMD 0x0072DAC0
ConvertClass * FUN_0072DAC0(void)
{
	return DAT_00B0FCB4;
}

// FUNCTION: GAMEMD 0x0072DAD0
ConvertClass * FUN_0072DAD0(void)
{
	return DAT_00B0FCBC;
}

// FUNCTION: GAMEMD 0x0072DAE0
ConvertClass * FUN_0072DAE0(void)
{
	return DAT_00B0FCC4;
}

// FUNCTION: GAMEMD 0x0072DAF0
ConvertClass * FUN_0072DAF0(void)
{
	return FSScreenConverter;
}

// FUNCTION: GAMEMD 0x0072DB00
void Load_Side_Animation_Shapes(void)
{
	if (VideoModeWidth == 0x280) {
		FSAnimationShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CB8, DAT_00B0FCC8);
		DAT_00B0FB10 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CC4, DAT_00B0FCCA);
		DAT_00B0F9F8 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CC8, DAT_00B0FCCB);
		DAT_00B0FA6C = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CD0, DAT_00B0FCCC);
	} else {
		FSAnimationShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D4C, DAT_00B0FCC8);
		DAT_00B0FB10 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D54, DAT_00B0FCCA);
		DAT_00B0F9F8 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CCC, DAT_00B0FCCB);
		DAT_00B0FA6C = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D5C, DAT_00B0FCCC);
	}
}

// FUNCTION: GAMEMD 0x0072DBC0
void Load_Side_Animation_Palette(void)
{
	Load_Art_Palette(DAT_00844BE0, &FSScreenPalette, &FSScreenConverter);
	Load_Art_Palette(DAT_00844D50, &DAT_00B0FCB0, &DAT_00B0FCB4);
	Load_Art_Palette(DAT_00844D58, &DAT_00B0FCB8, &DAT_00B0FCBC);
	Load_Art_Palette(DAT_00844D60, &DAT_00B0FCC0, &DAT_00B0FCC4);
}

// FUNCTION: GAMEMD 0x0072DC20
void FUN_0072DC20(void)
{
	if (DAT_00B0FCC8) {
		if (FSAnimationShape) {
			delete FSAnimationShape;
		}
		DAT_00B0FCC8 = false;
	}
	FSAnimationShape = NULL;
	if (DAT_00B0FCCA) {
		if (DAT_00B0FB10) {
			delete DAT_00B0FB10;
		}
		DAT_00B0FCCA = false;
	}
	DAT_00B0FB10 = NULL;
	if (DAT_00B0FCCB) {
		if (DAT_00B0F9F8) {
			delete DAT_00B0F9F8;
		}
		DAT_00B0FCCB = false;
	}
	DAT_00B0F9F8 = NULL;
	if (DAT_00B0FCCC) {
		if (DAT_00B0FA6C) {
			delete DAT_00B0FA6C;
		}
		DAT_00B0FCCC = false;
	}
	DAT_00B0FA6C = NULL;
}

// FUNCTION: GAMEMD 0x0072DCF0
void FUN_0072DCF0(void)
{
	if (DAT_00B0FCB0) {
		delete DAT_00B0FCB0;
		DAT_00B0FCB0 = NULL;
	}
	if (DAT_00B0FCB4) {
		delete DAT_00B0FCB4;
		DAT_00B0FCB4 = NULL;
	}
	if (DAT_00B0FCB8) {
		delete DAT_00B0FCB8;
		DAT_00B0FCB8 = NULL;
	}
	if (DAT_00B0FCBC) {
		delete DAT_00B0FCBC;
		DAT_00B0FCBC = NULL;
	}
	if (DAT_00B0FCC0) {
		delete DAT_00B0FCC0;
		DAT_00B0FCC0 = NULL;
	}
	if (DAT_00B0FCC4) {
		delete DAT_00B0FCC4;
		DAT_00B0FCC4 = NULL;
	}
	if (FSScreenPalette) {
		delete FSScreenPalette;
		FSScreenPalette = NULL;
	}
	if (FSScreenConverter) {
		delete FSScreenConverter;
		FSScreenConverter = NULL;
	}
}

void Load_Interface_Palettes(void);

// FUNCTION: GAMEMD 0x0072DDB0
void Load_Interface_Art(void)
{
	if (!DAT_00B0FBE0) {
		FUN_00534E50();
		Load_Interface_Shapes();
		Load_Interface_Palettes();
		Layout_Interface_Art(VideoModeWidth, VideoModeHeight);
		DAT_00B0FBE0 = true;
	}
}

void Free_Interface_Rects(void);

// FUNCTION: GAMEMD 0x0072DEF0
void Free_Interface_Art(void)
{
	if (DAT_00B0FBE0) {
		DAT_00B0FBE0 = false;
		FUN_0072EF60();
		FUN_0072F140();
		Free_Interface_Rects();
		FUN_00534DE0();
	}
}

// FUNCTION: GAMEMD 0x0072DFB0
void Reload_Art_Set(void)
{
	Free_Interface_Art();
	Load_Interface_Art();
}

// FUNCTION: GAMEMD 0x0072E1B0
void __fastcall Relayout_Interface_Art(int width, int height)
{
	Free_Interface_Rects();
	Layout_Interface_Art(width, height);
}

// FUNCTION: GAMEMD 0x0072E260
bool FUN_0072E260(void)
{
	return DAT_00B0FBE0;
}

// FUNCTION: GAMEMD 0x0072E270
PaletteClass * FUN_0072E270(void)
{
	return DAT_00B0FBC8;
}

// FUNCTION: GAMEMD 0x0072E280
ConvertClass * FUN_0072E280(void)
{
	return DAT_00B0FBCC;
}

// FUNCTION: GAMEMD 0x0072E290
PaletteClass * FUN_0072E290(void)
{
	return DAT_00B0FBD0;
}

// FUNCTION: GAMEMD 0x0072E2A0
ConvertClass * FUN_0072E2A0(void)
{
	return DAT_00B0FBD4;
}

// FUNCTION: GAMEMD 0x0072E2B0
PaletteClass * FUN_0072E2B0(void)
{
	return DAT_00B0FBD8;
}

namespace OwnerDraw { ConvertClass * GetSmallButtonAnimConvert(void); }

// FUNCTION: GAMEMD 0x0072E2C0
ConvertClass * OwnerDraw::GetSmallButtonAnimConvert(void)
{
	return DAT_00B0FBDC;
}

// FUNCTION: GAMEMD 0x0072E2D0
void __fastcall Draw_Interface_Borders(Surface * surface, Rect const * area)
{
	if (VideoModeWidth >= 1024) {
		int left = DAT_00B0FC1C->X;
		int right = DAT_00B0FC20->X + DAT_00B0FC20->Width;
		int top = DAT_00B0FC1C->Y;
		int bottom = DAT_00B0FC2C->Y + DAT_00B0FC2C->Height;
		Rect rect(0, 0, left, top);
		surface->Fill_Rect(rect, *area, 0);
		{
			Point2D position(left, 0);
			Point2D dimensions(800, top);
			*(Point2D *)&rect = position;
			((Point2D *)&rect)[1] = dimensions;
			surface->Fill_Rect(rect, *area, 0);
		}
		*(Point2D *)&rect = Point2D(right, 0);
		((Point2D *)&rect)[1] = Point2D(left, top);
		surface->Fill_Rect(rect, *area, 0);
		*(Point2D *)&rect = Point2D(right, top);
		((Point2D *)&rect)[1] = Point2D(left, 600);
		surface->Fill_Rect(rect, *area, 0);
		*(Point2D *)&rect = Point2D(right, bottom);
		((Point2D *)&rect)[1] = Point2D(left, 600);
		surface->Fill_Rect(rect, *area, 0);
		{
			Point2D position(left, bottom);
			Point2D dimensions(800, top);
			*(Point2D *)&rect = position;
			((Point2D *)&rect)[1] = dimensions;
			surface->Fill_Rect(rect, *area, 0);
		}
		*(Point2D *)&rect = Point2D(0, bottom);
		((Point2D *)&rect)[1] = Point2D(left, top);
		surface->Fill_Rect(rect, *area, 0);
		{
			Point2D position(0, top);
			Point2D dimensions(left, 600);
			*(Point2D *)&rect = position;
			((Point2D *)&rect)[1] = dimensions;
			surface->Fill_Rect(rect, *area, 0);
		}
	}
}

void __fastcall Draw_Interface_Borders(Surface * surface, Rect const * area);

#include "draw.h"

// FUNCTION: GAMEMD 0x0072E450
void __fastcall FUN_0072E450(Surface * surface, Rect const * area, bool flag)
{
	Load_Interface_Art();
	Draw_Interface_Borders(surface, area);
	Point2D pt(0, 0);
	Rect r = *area;
	if (r.Width > 0x320) {
		r.Width = (r.Width - 0x320) / 2 + 0x320;
	}
	if (r.Height > 0x258) {
		r.Height = (r.Height - 0x258) / 2 + 0x258;
	}
	pt.X = DAT_00B0FC20->X;
	pt.Y = DAT_00B0FC20->Y;
	Draw_Shape(*surface, *FUN_0072E280(), (ShapeSet const *)DAT_00B0FAF8, 0, pt, r, SHAPE_WIN_REL);
	int i = 0;
	pt.X = DAT_00B0FC24->X;
	pt.Y = DAT_00B0FC24->Y;
	if (DAT_00B0FA20 > 0) {
		do {
			Draw_Shape(*surface, *FUN_0072E2A0(), (ShapeSet const *)DAT_00B0FA74, 0, pt, r, SHAPE_WIN_REL);
			pt.Y += DAT_00B0FC24->Height;
			i++;
		} while (i < DAT_00B0FA20);
	}
	if (!flag) {
		i = 0;
		pt.X = DAT_00B0FC10->X;
		pt.Y = DAT_00B0FC10->Y;
		if (DAT_00B0FA20 > 0) {
			do {
				Draw_Shape(*surface, *OwnerDraw::GetSmallButtonAnimConvert(), (ShapeSet const *)OwnerDraw::SmallButtonAnimShape, 10, pt, r, SHAPE_WIN_REL);
				pt.Y += DAT_00B0FC10->Height;
				i++;
			} while (i < DAT_00B0FA20);
		}
	}
	pt.X = DAT_00B0FC28->X;
	pt.Y = DAT_00B0FC28->Y;
	Draw_Shape(*surface, *FUN_0072E280(), (ShapeSet const *)DAT_00B0FA38, 0, pt, r, SHAPE_WIN_REL);
	pt.X = DAT_00B0FC2C->X;
	pt.Y = DAT_00B0FC2C->Y;
	if (VideoModeWidth == 0x280) {
		Draw_Shape(*surface, *FUN_0072E280(), (ShapeSet const *)DAT_00B0FAE8, 0, pt, r, SHAPE_WIN_REL);
	} else {
		Draw_Shape(*surface, *FUN_0072E280(), (ShapeSet const *)DAT_00B0FA54, 0, pt, r, SHAPE_WIN_REL);
	}
}

// FUNCTION: GAMEMD 0x0072E730
void __fastcall FUN_0072E730(Surface * surface, Rect const * area, ConvertClass * convert, SHPStruct * shape800, SHPStruct * shape)
{
	Point2D pt(0, 0);
	Rect r = *area;
	if (r.Width > 0x320) {
		r.Width = (r.Width - 0x320) / 2 + 0x320;
	}
	if (r.Height > 0x258) {
		r.Height = (r.Height - 0x258) / 2 + 0x258;
	}
	pt.X = DAT_00B0FC1C->X;
	pt.Y = DAT_00B0FC1C->Y;
	if (VideoModeWidth == 0x280) {
		Draw_Shape(*surface, *convert, (ShapeSet const *)shape800, 0, pt, r, SHAPE_WIN_REL);
	} else {
		Draw_Shape(*surface, *convert, (ShapeSet const *)shape, 0, pt, r, SHAPE_WIN_REL);
	}
}

void __fastcall FUN_0072E450(Surface * surface, Rect const * area, bool flag);

// FUNCTION: GAMEMD 0x0072E820
void __fastcall Fill_Surface_Rect(Surface * surface, Rect const * area, bool flag)
{
	FUN_0072E450(surface, area, flag);
	FUN_0072E730(surface, area, DAT_00B0FBCC, DAT_00B0FB50, DAT_00B0FA04);
}

// FUNCTION: GAMEMD 0x0072E860
void __fastcall FUN_0072E860(Surface * surface, Rect const * clip)
{
	Point2D pt(0, 0);
	pt.X = DAT_00B0FC14->X;
	pt.Y = DAT_00B0FC14->Y;
	Draw_Shape(*surface, *DAT_00B0FBCC, (ShapeSet const *)DAT_00B0F9DC, 0, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072E8C0
void __fastcall FUN_0072E8C0(Surface * surface, Rect const * clip)
{
	Point2D pt(0, 0);
	pt.X = DAT_00B0FC20->X;
	pt.Y = DAT_00B0FC20->Y;
	Draw_Shape(*surface, *DAT_00B0FBCC, (ShapeSet const *)DAT_00B0FAF8, 1, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072E920
void __fastcall FUN_0072E920(Surface * surface, Rect const * clip)
{
	Rect const * position = DAT_00B0FC1C;
	Point2D pt(0, 0);
	int x = position->X;
	pt.X = x;
	pt.Y = position->Y;
	if (VideoModeWidth >= 800) {
		pt += Point2D(80, 0);
	}
	Draw_Shape(*surface, *SideScoreScreenConverter, (ShapeSet const *)DAT_00B0FB00, 0, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072E990
void __fastcall FUN_0072E990(Surface * surface, Rect const * clip)
{
	Point2D pt(0, 0);
	pt.X = DAT_00B0FC1C->X;
	pt.Y = DAT_00B0FC1C->Y;
	Draw_Shape(*surface, *SideScoreScreenConverter, (ShapeSet const *)DAT_00B0FB34, 0, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072E9F0
void __fastcall FUN_0072E9F0(Surface * surface, Rect const * clip)
{
	Draw_Interface_Borders(surface, clip);
	FUN_0072E450(surface, clip, false);
	FUN_0072E990(surface, clip);
}

// FUNCTION: GAMEMD 0x0072EA70
void __fastcall FUN_0072EA70(Surface * surface, Rect const * clip)
{
	Point2D pt(0, 0);
	pt.X = DAT_00B0FC1C->X;
	pt.Y = DAT_00B0FC1C->Y;
	Draw_Shape(*surface, *MultiplayerScoreScreenConverter, (ShapeSet const *)DAT_00B0FB1C, 0, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072EAD0
void __fastcall FUN_0072EAD0(Surface * surface, Rect const * clip)
{
	Draw_Interface_Borders(surface, clip);
	FUN_0072E450(surface, clip, false);
	FUN_0072EA70(surface, clip);
}

// FUNCTION: GAMEMD 0x0072EB50
void Load_Interface_Shapes(void)
{
	OwnerDraw::SmallButtonAnimShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CD4, DAT_00B0FC95);
	DAT_00B0F9DC = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CD8, DAT_00B0FC96);
	DAT_00B0FAC0 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CDC, DAT_00B0FC97);
	DAT_00B0FB50 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CE0, DAT_00B0FC98);
	DAT_00B0FA04 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CE4, DAT_00B0FC99);
	DAT_00B0FAF8 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CE8, DAT_00B0FC9A);
	DAT_00B0FA74 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CEC, DAT_00B0FC9B);
	DAT_00B0FA38 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CF0, DAT_00B0FC9C);
	DAT_00B0FAE8 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CF4, DAT_00B0FC9D);
	DAT_00B0FA54 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CF8, DAT_00B0FC9E);
}

// FUNCTION: GAMEMD 0x0072EC30
void Load_Interface_Palettes(void)
{
	Load_Art_Palette(DAT_00844BE4, &DAT_00B0FBC8, &DAT_00B0FBCC);
	Load_Art_Palette(DAT_00844BE8, &DAT_00B0FBD0, &DAT_00B0FBD4);
	Load_Art_Palette(DAT_00844BEC, &DAT_00B0FBD8, &DAT_00B0FBDC);
}

// FUNCTION: GAMEMD 0x0072EC70
void __fastcall Layout_Interface_Art(int width, int height)
{
	int left = 0;
	int right = width;
	if (width >= 1024) {
		left = (width - 800) / 2;
		right = width - left;
	}
	int top = 0;
	int bottom = height;
	int span = height;
	if (height >= 768) {
		top = (height - 600) / 2;
		bottom = height - top;
		span = height - top * 2;
	}
	bool small_width = width == 640;
	bool small_height = height == 480;

	int w = small_width
		? DAT_00B0FB50->Get_Width() : DAT_00B0FA04->Get_Width();
	int h = small_height
		? DAT_00B0FB50->Get_Height() : DAT_00B0FA04->Get_Height();
	DAT_00B0FC1C = new Rect(left, top, w, h);

	int tw = DAT_00B0FAF8->Get_Width();
	int th = DAT_00B0FAF8->Get_Height();
	int x = right - tw;
	DAT_00B0FC20 = new Rect(x, top, tw, th);

	int wh = DAT_00B0FAC0->Get_Height();
	DAT_00B0FC18 = new Rect(x, top, tw, wh);

	int by = DAT_00B0FC20->Height + top;
	int bh = DAT_00B0FA74->Get_Height();
	DAT_00B0FC24 = new Rect(x, by, tw, bh);

	int aw = OwnerDraw::SmallButtonAnimShape->Get_Width();
	int ah = OwnerDraw::SmallButtonAnimShape->Get_Height();
	int ax = DAT_00B0FC24->Width - aw + DAT_00B0FC24->X;
	int ay = DAT_00B0FC24->Y;
	DAT_00B0FC10 = new Rect(ax, ay, aw, ah);

	int mw = DAT_00B0F9DC->Get_Width();
	int mh = DAT_00B0F9DC->Get_Height();
	int my = DAT_00B0FC24->Height + DAT_00B0FC24->Y - mh;
	DAT_00B0FC14 = new Rect(right - mw, my, mw, mh);

	DAT_00B0FA20 =
		(span - DAT_00B0FC20->Height) / DAT_00B0FC24->Height;
	int offset = DAT_00B0FC24->Height * DAT_00B0FA20;
	int used = DAT_00B0FC20->Height + offset;
	int ly = DAT_00B0FC24->Y + offset;
	int lw = DAT_00B0FA38->Get_Width();
	DAT_00B0FC28 = new Rect(right - lw, ly, lw, span - used);

	int sw = small_width
		? DAT_00B0FAE8->Get_Width() : DAT_00B0FA54->Get_Width();
	int sh = small_height
		? DAT_00B0FAE8->Get_Height() : DAT_00B0FA54->Get_Height();
	DAT_00B0FC2C = new Rect(left, bottom - sh, sw, sh);
}

// FUNCTION: GAMEMD 0x0072EF60
void FUN_0072EF60(void)
{
	if (DAT_00B0FC95) {
		if (OwnerDraw::SmallButtonAnimShape) {
			delete OwnerDraw::SmallButtonAnimShape;
		}
		DAT_00B0FC95 = false;
	}
	OwnerDraw::SmallButtonAnimShape = NULL;
	if (DAT_00B0FC96) {
		if (DAT_00B0F9DC) {
			delete DAT_00B0F9DC;
		}
		DAT_00B0FC96 = false;
	}
	DAT_00B0F9DC = NULL;
	if (DAT_00B0FC97) {
		if (DAT_00B0FAC0) {
			delete DAT_00B0FAC0;
		}
		DAT_00B0FC97 = false;
	}
	DAT_00B0FAC0 = NULL;
	if (DAT_00B0FC98) {
		if (DAT_00B0FB50) {
			delete DAT_00B0FB50;
		}
		DAT_00B0FC98 = false;
	}
	DAT_00B0FB50 = NULL;
	if (DAT_00B0FC99) {
		if (DAT_00B0FA04) {
			delete DAT_00B0FA04;
		}
		DAT_00B0FC99 = false;
	}
	DAT_00B0FA04 = NULL;
	if (DAT_00B0FC9A) {
		if (DAT_00B0FAF8) {
			delete DAT_00B0FAF8;
		}
		DAT_00B0FC9A = false;
	}
	DAT_00B0FAF8 = NULL;
	if (DAT_00B0FC9B) {
		if (DAT_00B0FA74) {
			delete DAT_00B0FA74;
		}
		DAT_00B0FC9B = false;
	}
	DAT_00B0FA74 = NULL;
	if (DAT_00B0FC9C) {
		if (DAT_00B0FA38) {
			delete DAT_00B0FA38;
		}
		DAT_00B0FC9C = false;
	}
	DAT_00B0FA38 = NULL;
	if (DAT_00B0FC9D) {
		if (DAT_00B0FAE8) {
			delete DAT_00B0FAE8;
		}
		DAT_00B0FC9D = false;
	}
	DAT_00B0FAE8 = NULL;
	if (DAT_00B0FC9E) {
		if (DAT_00B0FA54) {
			delete DAT_00B0FA54;
		}
		DAT_00B0FC9E = false;
	}
	DAT_00B0FA54 = NULL;
}

// FUNCTION: GAMEMD 0x0072F140
void FUN_0072F140(void)
{
	if (DAT_00B0FBC8) {
		delete DAT_00B0FBC8;
		DAT_00B0FBC8 = NULL;
	}
	if (DAT_00B0FBCC) {
		delete DAT_00B0FBCC;
		DAT_00B0FBCC = NULL;
	}
	if (DAT_00B0FBD0) {
		delete DAT_00B0FBD0;
		DAT_00B0FBD0 = NULL;
	}
	if (DAT_00B0FBD4) {
		delete DAT_00B0FBD4;
		DAT_00B0FBD4 = NULL;
	}
	if (DAT_00B0FBD8) {
		delete DAT_00B0FBD8;
		DAT_00B0FBD8 = NULL;
	}
	if (DAT_00B0FBDC) {
		delete DAT_00B0FBDC;
		DAT_00B0FBDC = NULL;
	}
}

#include "scenario.h"
void __fastcall Layout_Sidebar_Art(int width, int height);
void FUN_0072FA10(void);
void FUN_0072FBC0(void);

// FUNCTION: GAMEMD 0x0072F1D0
void Free_Interface_Rects(void)
{
	delete DAT_00B0FC10;
	DAT_00B0FC10 = NULL;
	delete DAT_00B0FC14;
	DAT_00B0FC14 = NULL;
	delete DAT_00B0FC18;
	DAT_00B0FC18 = NULL;
	delete DAT_00B0FC1C;
	DAT_00B0FC1C = NULL;
	delete DAT_00B0FC20;
	DAT_00B0FC20 = NULL;
	delete DAT_00B0FC24;
	DAT_00B0FC24 = NULL;
	delete DAT_00B0FC28;
	DAT_00B0FC28 = NULL;
	delete DAT_00B0FC2C;
	DAT_00B0FC2C = NULL;
}

// FUNCTION: GAMEMD 0x0072F270
void FUN_0072F270(void)
{
	FUN_0072FA10();
	FUN_0072FBC0();
	Layout_Sidebar_Art(Options.ScreenWidth, Options.ScreenHeight);
	DAT_00B0FC0C = true;
}

// FUNCTION: GAMEMD 0x0072F330
void FUN_0072F330(void)
{
	FUN_00730100();
	FUN_00730400();
	Free_Sidebar_Rects();
	DAT_00B0FC0C = false;
}

// FUNCTION: GAMEMD 0x0072F350
void FUN_0072F350(void)
{
	FUN_0072F330();
	FUN_0072F270();
}

// FUNCTION: GAMEMD 0x0072F430
bool FUN_0072F430(void)
{
	return DAT_00B0FC0C;
}

// FUNCTION: GAMEMD 0x0072F440
void __fastcall FUN_0072F440(int index)
{
	if (index == 0) {
		DAT_00B0FA1C = DAT_00B0F9D8;
	} else if (index == 1) {
		DAT_00B0FA1C = DAT_00B0FB04;
	} else {
		DAT_00B0FA1C = DAT_00B0FAA0;
	}
}

// FUNCTION: GAMEMD 0x0072F4A0
PaletteClass * FUN_0072F4A0(void)
{
	return DAT_00B0FBE4;
}

namespace OwnerDraw { ConvertClass * GetSideButtonConvert(void); }

// FUNCTION: GAMEMD 0x0072F4B0
ConvertClass * OwnerDraw::GetSideButtonConvert(void)
{
	return DAT_00B0FBE8;
}

// FUNCTION: GAMEMD 0x0072F4C0
PaletteClass * FUN_0072F4C0(void)
{
	return DAT_00B0FC04;
}

// FUNCTION: GAMEMD 0x0072F4D0
ConvertClass * FUN_0072F4D0(void)
{
	return DAT_00B0FC08;
}

// FUNCTION: GAMEMD 0x0072F4E0
PaletteClass * FUN_0072F4E0(void)
{
	return DAT_00B0FBFC;
}

// FUNCTION: GAMEMD 0x0072F4F0
ConvertClass * FUN_0072F4F0(void)
{
	return DAT_00B0FC00;
}

// FUNCTION: GAMEMD 0x0072F500
PaletteClass * FUN_0072F500(void)
{
	return DAT_00B0FBF4;
}

// FUNCTION: GAMEMD 0x0072F510
ConvertClass * FUN_0072F510(void)
{
	return DAT_00B0FBF8;
}

// FUNCTION: GAMEMD 0x0072F520
PaletteClass * FUN_0072F520(void)
{
	return DAT_00B0FBEC;
}

// FUNCTION: GAMEMD 0x0072F530
ConvertClass * FUN_0072F530(void)
{
	return DAT_00B0FBF0;
}

SHPStruct * RadarFrameShape;
SHPStruct * DAT_00B0FA00;
SHPStruct * DAT_00B0FA3C;
SHPStruct * DAT_00B0FA48;
SHPStruct * DAT_00B0FA50;
SHPStruct * RadarAnimShape;
SHPStruct * DAT_00B0FA70;
SHPStruct * DAT_00B0FA8C;
SHPStruct * DAT_00B0FA90;
SHPStruct * DAT_00B0FAA8;
SHPStruct * DAT_00B0FABC;
SHPStruct * DAT_00B0FAC8;
SHPStruct * DAT_00B0FAD4;
SHPStruct * DAT_00B0FAFC;
SHPStruct * DAT_00B0FB08;
namespace OwnerDraw { SHPStruct * SideButtonShape; }

extern Rect VisibleRect;
Rect __fastcall Get_Title_Screen_Area(void);
int DAT_00B0FADC;
int DAT_00B0F9E4;

// FUNCTION: GAMEMD 0x0072F540
void __fastcall FUN_0072F540(Surface * surface, Rect const * area, bool flag)
{
	if (!DAT_00B0FC0C) {
		FUN_0072F270();
	}
	surface->Fill(0);
	Point2D pt(0, 0);
	pt.X = DAT_00B0FC30->X;
	pt.Y = DAT_00B0FC30->Y;
	if (VideoModeWidth == 0x280) {
		Draw_Shape(*surface, *FUN_0072F530(), (ShapeSet const *)DAT_00B0FAD4, 0, pt, *area, SHAPE_WIN_REL);
	} else if (VideoModeWidth == 0x320) {
		Draw_Shape(*surface, *FUN_0072F530(), (ShapeSet const *)DAT_00B0FAC8, 0, pt, *area, SHAPE_WIN_REL);
	} else {
		Draw_Shape(*surface, *FUN_0072F530(), (ShapeSet const *)DAT_00B0FA50, 0, pt, *area, SHAPE_WIN_REL);
	}
	pt.X = DAT_00B0FC34->X;
	pt.Y = DAT_00B0FC34->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FB08, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = DAT_00B0FC38->X;
	pt.Y = DAT_00B0FC38->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)RadarFrameShape, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = DAT_00B0FC3C->X;
	pt.Y = DAT_00B0FC3C->Y;
	Draw_Shape(*surface, *FUN_0072F510(), (ShapeSet const *)RadarAnimShape, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = DAT_00B0FC44->X;
	pt.Y = DAT_00B0FC44->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FA70, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = DAT_00B0FC48->X;
	pt.Y = DAT_00B0FC48->Y;
	for (int i = 0; i < DAT_00B0FADC; i++) {
		Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FA00, 0, pt, *area, SHAPE_WIN_REL);
		pt.Y += DAT_00B0FC48->Height;
	}
	pt.X = DAT_00B0FC4C->X;
	pt.Y = DAT_00B0FC4C->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FA8C, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = DAT_00B0FC50->X;
	pt.Y = DAT_00B0FC50->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FA48, 0, pt, *area, SHAPE_WIN_REL);
	Rect clip = *area;
	Rect vis = Get_Title_Screen_Area();
	clip.Width = vis.Width;
	pt.X = DAT_00B0FC5C->X;
	pt.Y = DAT_00B0FC5C->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FA3C, 0, pt, clip, SHAPE_WIN_REL);
	if (flag) {
		pt.X = DAT_00B0FC60->X;
		pt.Y = DAT_00B0FC60->Y;
		Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FA90, 2, pt, *area, SHAPE_WIN_REL);
		pt.X = DAT_00B0FC68->X;
		pt.Y = DAT_00B0FC68->Y;
		for (int j = 0; j < DAT_00B0F9E4; j++) {
			Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FAA8, 0, pt, *area, SHAPE_WIN_REL);
			pt.X += DAT_00B0FC68->Width;
		}
	} else {
		pt.X = DAT_00B0FC64->X;
		pt.Y = DAT_00B0FC64->Y;
		Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FA90, 2, pt, *area, SHAPE_WIN_REL);
	}
	pt.X = DAT_00B0FC6C->X;
	pt.Y = DAT_00B0FC6C->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FABC, 0, pt, *area, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072FA10
void FUN_0072FA10(void)
{
	if (Scen->PlayerSideIndex == 2) {
		RadarAnimShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D48, DAT_00B0FCA5);
		DAT_00B0FAC8 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D3C, DAT_00B0FCA1);
		DAT_00B0FAD4 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D40, DAT_00B0FCA0);
		DAT_00B0FA50 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D44, DAT_00B0FCA2);
	} else {
		RadarAnimShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D14, DAT_00B0FCA5);
		DAT_00B0FAC8 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D04, DAT_00B0FCA1);
		DAT_00B0FAD4 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D00, DAT_00B0FCA0);
		DAT_00B0FA50 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D08, DAT_00B0FCA2);
	}
	OwnerDraw::SideButtonShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844CFC, DAT_00B0FC9F);
	DAT_00B0FB08 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D0C, DAT_00B0FCA3);
	RadarFrameShape = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D10, DAT_00B0FCA4);
	DAT_00B0FA70 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D18, DAT_00B0FCA6);
	DAT_00B0FAFC = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D1C, DAT_00B0FCA7);
	DAT_00B0FA00 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D20, DAT_00B0FCA8);
	DAT_00B0FA8C = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D24, DAT_00B0FCA9);
	DAT_00B0FA48 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D28, DAT_00B0FCAA);
	DAT_00B0FA3C = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D2C, DAT_00B0FCAB);
	DAT_00B0FA90 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D30, DAT_00B0FCAC);
	DAT_00B0FAA8 = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D34, DAT_00B0FCAD);
	DAT_00B0FABC = (SHPStruct *)FileSystem::LoadWholeFileEx(DAT_00844D38, DAT_00B0FCAE);
}

// FUNCTION: GAMEMD 0x0072FBC0
void FUN_0072FBC0(void)
{
	if (Scen->PlayerSideIndex == 2) {
		Load_Art_Palette(DAT_00844BF8, &DAT_00B0FBEC, &DAT_00B0FBF0);
		Load_Art_Palette(DAT_00844BFC, &DAT_00B0FBF4, &DAT_00B0FBF8);
	} else {
		Load_Art_Palette(DAT_00844C00, &DAT_00B0FBF4, &DAT_00B0FBF8);
		Load_Art_Palette(DAT_00844BF4, &DAT_00B0FBEC, &DAT_00B0FBF0);
	}
	Load_Art_Palette(DAT_00844BF0, &DAT_00B0FBE4, &DAT_00B0FBE8);
	Load_Art_Palette(DAT_00844C04, &DAT_00B0FBFC, &DAT_00B0FC00);
	Load_Art_Palette(DAT_00844C08, &DAT_00B0FC04, &DAT_00B0FC08);
}

extern int DAT_00B0FADC;
extern int DAT_00B0F9E4;
int DAT_00B0FAD8;
int DAT_00B0FAA4;
int DAT_00B0FA78;

// FUNCTION: GAMEMD 0x0072FC60
void __fastcall Layout_Sidebar_Art(int width, int height)
{
	int x0 = width;
	SHPStruct * shape;
	if (width == 0x280) {
		shape = DAT_00B0FAD4;
	} else {
		shape = DAT_00B0FAC8;
		if (width != 0x320) {
			shape = DAT_00B0FA50;
		}
	}
	int w = shape->Width;
	int h = shape->Height;
	DAT_00B0FC30 = new Rect(0, 0, w, h);
	w = DAT_00B0FB08->Width;
	h = DAT_00B0FB08->Height;
	x0 -= w;
	DAT_00B0FC34 = new Rect(x0, 0, w, h);
	int h2 = RadarFrameShape->Height;
	DAT_00B0FC38 = new Rect(x0, h, w, h2);
	h += h2;
	h2 = RadarAnimShape->Height;
	DAT_00B0FC3C = new Rect(x0, h, w, h2);
	h += h2;
	h2 = DAT_00B0FA70->Height;
	DAT_00B0FC44 = new Rect(x0, h, w, h2);
	h += h2;
	h2 = DAT_00B0FAFC->Height;
	DAT_00B0FC48 = new Rect(x0, h, w, h2);
	h2 = DAT_00B0FA8C->Height;
	DAT_00B0FC4C = new Rect(x0, h, w, h2);
	h2 = DAT_00B0FA48->Height;
	DAT_00B0FC50 = new Rect(x0, h, w, h2);
	DAT_00B0FADC = (height - DAT_00B0FC4C->Height - DAT_00B0FC44->Height - DAT_00B0FC3C->Height - DAT_00B0FC38->Height - DAT_00B0FC34->Height) / DAT_00B0FC48->Height;
	h += DAT_00B0FC48->Height * DAT_00B0FADC;
	DAT_00B0FC4C->Y = h;
	DAT_00B0FC50->Y = DAT_00B0FC4C->Height + h;
	int bottom = height - 0x20;
	int bar = FUN_0072AD90().Width;
	DAT_00B0FC58 = new Rect(0, bottom, bar, 0x20);
	w = DAT_00B0FA3C->Width;
	h = DAT_00B0FA3C->Height;
	DAT_00B0FC5C = new Rect(0, bottom, w, h);
	w = DAT_00B0FA90->Width;
	h = DAT_00B0FA90->Height;
	DAT_00B0FC60 = new Rect(0, bottom, w, h);
	DAT_00B0FC64 = new Rect(0, bottom, w, h);
	w = DAT_00B0FAA8->Width;
	h = DAT_00B0FAA8->Height;
	DAT_00B0FC68 = new Rect(0, bottom, w, h);
	w = DAT_00B0FABC->Width;
	h = DAT_00B0FABC->Height;
	DAT_00B0FC6C = new Rect(0, bottom, w, h);
	DAT_00B0F9E4 = (width - DAT_00B0FC60->Width - DAT_00B0FC34->Width - DAT_00B0FC6C->Width) / DAT_00B0FC68->Width;
	int x = DAT_00B0FC34->X - DAT_00B0FC6C->Width;
	DAT_00B0FC6C->X = x;
	x -= DAT_00B0FC68->Width * DAT_00B0F9E4;
	DAT_00B0FC68->X = x;
	x -= DAT_00B0FC60->Width;
	DAT_00B0FC60->X = x;
	DAT_00B0FAD8 = x;
	x = DAT_00B0FC6C->X - DAT_00B0FC64->Width;
	DAT_00B0FC64->X = x;
	DAT_00B0FAA4 = x;
	DAT_00B0FA78 = DAT_00B0FC6C->X - DAT_00B0FC60->Width - DAT_00B0FC60->X;
	int rx = DAT_00B0FC38->X;
	int ry = DAT_00B0FC38->Y;
	int rw = DAT_00B0FC38->Width;
	int rh = DAT_00B0FC3C->Height + DAT_00B0FC38->Height;
	DAT_00B0FC40 = new Rect(rx, ry, rw, rh);
	rx = DAT_00B0FC44->X;
	ry = DAT_00B0FC44->Y;
	rw = DAT_00B0FC44->Width;
	rh = DAT_00B0FC48->Height * DAT_00B0FADC + DAT_00B0FC4C->Height + DAT_00B0FC44->Height;
	DAT_00B0FC54 = new Rect(rx, ry, rw, rh);
}

// FUNCTION: GAMEMD 0x00730100
void FUN_00730100(void)
{
	if (DAT_00B0FC9F) {
		if (OwnerDraw::SideButtonShape) {
			delete OwnerDraw::SideButtonShape;
		}
		DAT_00B0FC9F = false;
	}
	OwnerDraw::SideButtonShape = NULL;
	if (DAT_00B0FCA0) {
		if (DAT_00B0FAD4) {
			delete DAT_00B0FAD4;
		}
		DAT_00B0FCA0 = false;
	}
	DAT_00B0FAD4 = NULL;
	if (DAT_00B0FCA1) {
		if (DAT_00B0FAC8) {
			delete DAT_00B0FAC8;
		}
		DAT_00B0FCA1 = false;
	}
	DAT_00B0FAC8 = NULL;
	if (DAT_00B0FCA2) {
		if (DAT_00B0FA50) {
			delete DAT_00B0FA50;
		}
		DAT_00B0FCA2 = false;
	}
	DAT_00B0FA50 = NULL;
	if (DAT_00B0FCA3) {
		if (DAT_00B0FB08) {
			delete DAT_00B0FB08;
		}
		DAT_00B0FCA3 = false;
	}
	DAT_00B0FB08 = NULL;
	if (DAT_00B0FCA4) {
		if (RadarFrameShape) {
			delete RadarFrameShape;
		}
		DAT_00B0FCA4 = false;
	}
	RadarFrameShape = NULL;
	if (DAT_00B0FCA5) {
		if (RadarAnimShape) {
			delete RadarAnimShape;
		}
		DAT_00B0FCA5 = false;
	}
	RadarAnimShape = NULL;
	if (DAT_00B0FCA6) {
		if (DAT_00B0FA70) {
			delete DAT_00B0FA70;
		}
		DAT_00B0FCA6 = false;
	}
	DAT_00B0FA70 = NULL;
	if (DAT_00B0FCA7) {
		if (DAT_00B0FAFC) {
			delete DAT_00B0FAFC;
		}
		DAT_00B0FCA7 = false;
	}
	DAT_00B0FAFC = NULL;
	if (DAT_00B0FCA8) {
		if (DAT_00B0FA00) {
			delete DAT_00B0FA00;
		}
		DAT_00B0FCA8 = false;
	}
	DAT_00B0FA00 = NULL;
	if (DAT_00B0FCA9) {
		if (DAT_00B0FA8C) {
			delete DAT_00B0FA8C;
		}
		DAT_00B0FCA9 = false;
	}
	DAT_00B0FA8C = NULL;
	if (DAT_00B0FCAA) {
		if (DAT_00B0FA48) {
			delete DAT_00B0FA48;
		}
		DAT_00B0FCAA = false;
	}
	DAT_00B0FA48 = NULL;
	if (DAT_00B0FCAB) {
		if (DAT_00B0FA3C) {
			delete DAT_00B0FA3C;
		}
		DAT_00B0FCAB = false;
	}
	DAT_00B0FA3C = NULL;
	if (DAT_00B0FCAC) {
		if (DAT_00B0FA90) {
			delete DAT_00B0FA90;
		}
		DAT_00B0FCAC = false;
	}
	DAT_00B0FA90 = NULL;
	if (DAT_00B0FCAD) {
		if (DAT_00B0FAA8) {
			delete DAT_00B0FAA8;
		}
		DAT_00B0FCAD = false;
	}
	DAT_00B0FAA8 = NULL;
	if (DAT_00B0FCAE) {
		if (DAT_00B0FABC) {
			delete DAT_00B0FABC;
		}
		DAT_00B0FCAE = false;
	}
	DAT_00B0FABC = NULL;
}

// FUNCTION: GAMEMD 0x00730400
void FUN_00730400(void)
{
	if (DAT_00B0FC04) {
		delete DAT_00B0FC04;
		DAT_00B0FC04 = NULL;
	}
	Uncache_Shape(DAT_00844C08);
	if (DAT_00B0FC08) {
		delete DAT_00B0FC08;
		DAT_00B0FC08 = NULL;
	}
	if (DAT_00B0FBFC) {
		delete DAT_00B0FBFC;
		DAT_00B0FBFC = NULL;
	}
	Uncache_Shape(DAT_00844C04);
	if (DAT_00B0FC00) {
		delete DAT_00B0FC00;
		DAT_00B0FC00 = NULL;
	}
	if (DAT_00B0FBF4) {
		delete DAT_00B0FBF4;
		DAT_00B0FBF4 = NULL;
	}
	Uncache_Shape(DAT_00844C00);
	if (DAT_00B0FBF8) {
		delete DAT_00B0FBF8;
		DAT_00B0FBF8 = NULL;
	}
	if (DAT_00B0FBE4) {
		delete DAT_00B0FBE4;
		DAT_00B0FBE4 = NULL;
	}
	Uncache_Shape(DAT_00844BF0);
	if (DAT_00B0FBE8) {
		delete DAT_00B0FBE8;
		DAT_00B0FBE8 = NULL;
	}
	if (DAT_00B0FBEC) {
		delete DAT_00B0FBEC;
		DAT_00B0FBEC = NULL;
	}
	Uncache_Shape(DAT_00844BF4);
	if (DAT_00B0FBF0) {
		delete DAT_00B0FBF0;
		DAT_00B0FBF0 = NULL;
	}
}

// FUNCTION: GAMEMD 0x00730530
void Free_Sidebar_Rects(void)
{
	delete DAT_00B0FC30;
	DAT_00B0FC30 = NULL;
	delete DAT_00B0FC34;
	DAT_00B0FC34 = NULL;
	delete DAT_00B0FC38;
	DAT_00B0FC38 = NULL;
	delete DAT_00B0FC3C;
	DAT_00B0FC3C = NULL;
	delete DAT_00B0FC40;
	DAT_00B0FC40 = NULL;
	delete DAT_00B0FC44;
	DAT_00B0FC44 = NULL;
	delete DAT_00B0FC48;
	DAT_00B0FC48 = NULL;
	delete DAT_00B0FC4C;
	DAT_00B0FC4C = NULL;
	delete DAT_00B0FC50;
	DAT_00B0FC50 = NULL;
	delete DAT_00B0FC54;
	DAT_00B0FC54 = NULL;
	delete DAT_00B0FC58;
	DAT_00B0FC58 = NULL;
	delete DAT_00B0FC5C;
	DAT_00B0FC5C = NULL;
	delete DAT_00B0FC60;
	DAT_00B0FC60 = NULL;
	delete DAT_00B0FC64;
	DAT_00B0FC64 = NULL;
	delete DAT_00B0FC68;
	DAT_00B0FC68 = NULL;
	delete DAT_00B0FC6C;
	DAT_00B0FC6C = NULL;
}

// FUNCTION: GAMEMD 0x00730660
void FUN_00730660(void)
{
	FUN_00730100();
	FUN_0072FA10();
}

// FUNCTION: GAMEMD 0x00730670
void FUN_00730670(void)
{
	FUN_00730400();
	FUN_0072FBC0();
}

// FUNCTION: GAMEMD 0x00730720
void __fastcall Relayout_Sidebar_Art(int width, int height)
{
	Free_Sidebar_Rects();
	Layout_Sidebar_Art(width, height);
}

// FUNCTION: GAMEMD 0x00730740
int FUN_00730740(void)
{
	return Options.ScreenWidth;
}

// FUNCTION: GAMEMD 0x00730750
int FUN_00730750(void)
{
	return Options.ScreenHeight;
}

extern Rect VisibleRect;
