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

enum LoadScreenPaletteType {
	LOAD_PALETTE_NONE,
	LOAD_PALETTE_COUNTRY,
	LOAD_PALETTE_OBSERVER
};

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
RGBClass ShellButtonDisabledColor(72,0,0);

// SYNTHETIC: GAMEMD 0x0072A8E0 SYMBOL
// _$E73
RGBClass AlliedButtonDisabledColor(0,82,117);

// SYNTHETIC: GAMEMD 0x0072A900 SYMBOL
// _$E76
RGBClass SovietButtonDisabledColor(72,0,0);

// SYNTHETIC: GAMEMD 0x0072A920 SYMBOL
// _$E79
RGBClass YuriButtonDisabledColor(72,0,0);

// SYNTHETIC: GAMEMD 0x0072A940 SYMBOL
// _$E82
RGBClass TooltipColorAllied(164,210,255);

// SYNTHETIC: GAMEMD 0x0072A960 SYMBOL
// _$E85
RGBClass TooltipColorSoviet(255,255,0);

// SYNTHETIC: GAMEMD 0x0072A980 SYMBOL
// _$E88
RGBClass TooltipColorYuri(255,255,0);

// SYNTHETIC: GAMEMD 0x0072A9A0 SYMBOL
// _$E91
RGBClass TooltipColor(0,0,0);

// FUNCTION: GAMEMD 0x0072A9C0
Point2D __fastcall Rect_Top_Left(Rect const * rect)
{
	return Point2D(rect->X, rect->Y);
}

// FUNCTION: GAMEMD 0x0072A9D0
void __fastcall Assign_Point(Point2D * dest, Point2D const * src)
{
	*dest = *src;
}

// FUNCTION: GAMEMD 0x0072A9E0
void __fastcall Inset_Rect(Rect * rect, int amount)
{
	rect->X += amount;
	rect->Y += amount;
	rect->Width -= amount * 2;
	rect->Height -= amount * 2;
}

// FUNCTION: GAMEMD 0x0072AA10
void __fastcall Inset_Rect(Rect * rect, int dx, int dy)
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
bool Load_Neutral_Mix(void);
bool Release_Neutral_Mix(void);
void __fastcall Layout_Interface_Art(int width, int height);
void Free_Interface_Shapes(void);
void Free_Interface_Palettes(void);
void Free_Sidebar_Shapes(void);
void Free_Sidebar_Palettes(void);
void Free_Sidebar_Rects(void);
void Load_Interface_Shapes(void);
int SidePanelTileCount;
void Free_Popup_Dialog_Shapes(void);
void Free_Dialog_Palettes(void);
#include "goptions.h"
#include "sidebar.h"
#include "country.hh"
#include "side.hh"

extern GameOptionsClass Options;
char * RandomFlagPCX = "rani.pcx";
char * ObserverFlagPCX = "obsi.pcx";
char * AmericaFlagPCX = "usai.pcx";
char * KoreaFlagPCX = "japi.pcx";
char * FranceFlagPCX = "frai.pcx";
char * GermanyFlagPCX = "geri.pcx";
char * BritainFlagPCX = "gbri.pcx";
char * LibyaFlagPCX = "djbi.pcx";
char * IraqFlagPCX = "arbi.pcx";
char * CubaFlagPCX = "lati.pcx";
char * RussiaFlagPCX = "rusi.pcx";
char * YuriFlagPCX = "yrii.pcx";
char * GreenPingPCX = "pingg.pcx";
char * YellowPingPCX = "pingy.pcx";
char * RedPingPCX = "pingr.pcx";
char * AlliedScoreBar01PCX = "mpascrnlbar01.pcx";
char * AlliedScoreBar02PCX = "mpascrnlbar02.pcx";
char * AlliedScoreBar03PCX = "mpascrnlbar03.pcx";
char * AlliedScoreBar04PCX = "mpascrnlbar04.pcx";
char * AlliedScoreBar05PCX = "mpascrnlbar05.pcx";
char * AlliedScoreBar06PCX = "mpascrnlbar06.pcx";
char * AlliedScoreBar07PCX = "mpascrnlbar07.pcx";
char * AlliedScoreBar08PCX = "mpascrnlbar08.pcx";
char * AlliedScoreBar09PCX = "mpascrnlbar09.pcx";
char * AlliedScoreBar10PCX = "mpascrnlbar10.pcx";
char * SovietScoreBar01PCX = "mpsscrnlbar01.pcx";
char * SovietScoreBar02PCX = "mpsscrnlbar02.pcx";
char * SovietScoreBar03PCX = "mpsscrnlbar03.pcx";
char * SovietScoreBar04PCX = "mpsscrnlbar04.pcx";
char * SovietScoreBar05PCX = "mpsscrnlbar05.pcx";
char * SovietScoreBar06PCX = "mpsscrnlbar06.pcx";
char * SovietScoreBar07PCX = "mpsscrnlbar07.pcx";
char * SovietScoreBar08PCX = "mpsscrnlbar08.pcx";
char * SovietScoreBar09PCX = "mpsscrnlbar09.pcx";
char * SovietScoreBar10PCX = "mpsscrnlbar10.pcx";
char * YuriScoreBar01PCX = "mpyscrnlbar01.pcx";
char * YuriScoreBar02PCX = "mpyscrnlbar02.pcx";
char * YuriScoreBar03PCX = "mpyscrnlbar03.pcx";
char * YuriScoreBar04PCX = "mpyscrnlbar04.pcx";
char * YuriScoreBar05PCX = "mpyscrnlbar05.pcx";
char * YuriScoreBar06PCX = "mpyscrnlbar06.pcx";
char * YuriScoreBar07PCX = "mpyscrnlbar07.pcx";
char * YuriScoreBar08PCX = "mpyscrnlbar08.pcx";
char * YuriScoreBar09PCX = "mpyscrnlbar09.pcx";
char * YuriScoreBar10PCX = "mpyscrnlbar10.pcx";
char const * DialogNPAL = "DIALOGN.PAL";
char const * DialogYPAL = "DIALOGY.PAL";
char const * DialogPAL = "DIALOG.PAL";
char const * MainButtonPAL = "MAINBTTN.PAL";
char const * LoadScreenPAL = "LDSCRN.PAL";
char const * AlliedSideLoadScreenPAL = "LDSCRNA.PAL";
char const * SovietSideLoadScreenPAL = "LDSCRNS.PAL";
char const * YuriSideLoadScreenPAL = "LDSCRNS.PAL";
char const * LoadBarPAL = "SPLDBR.PAL";
char const * MultiplayerLoadScreenPAL = "MPLS.PAL";
char const * ObserverMultiplayerLoadScreenPAL = "MPLSOBS.PAL";
char const * AlliedScoreScreenPAL = "ASCORE.PAL";
char const * SovietScoreScreenPAL = "SSCORE.PAL";
char const * YuriScoreScreenPAL = "YSCORE.PAL";
char const * AlliedMultiplayerScoreScreenPAL = "MPASCRN.PAL";
char const * SovietMultiplayerScoreScreenPAL = "MPSSCRN.PAL";
char const * YuriMultiplayerScoreScreenPAL = "MPYSCRN.PAL";
char const * FSScreenPAL = "FSSCRN.PAL";
char const * ShellPAL = "SHELL.PAL";
char const * Shell2PAL = "SHELL2.PAL";
char const * SmallButtonAnimPAL = "SDBTNANM.PAL";
char const * SidebarPAL = "SIDEBAR.PAL";
char const * UIBackgroundPAL = "UIBKGD.PAL";
char const * YuriUIBackgroundPAL = "UIBKGDY.PAL";
char const * YuriRadarPAL = "RADARYURI.PAL";
char const * RadarPAL = "SIDEBAR.PAL";
char const * ObserverPAL = "OBSERVER.PAL";
char const * YuriFlagPAL = "YRII.PAL";
char const * AmericaMultiplayerLoadScreenPAL = "MPLSU.PAL";
char const * FranceMultiplayerLoadScreenPAL = "MPLSF.PAL";
char const * GermanyMultiplayerLoadScreenPAL = "MPLSG.PAL";
char const * IraqMultiplayerLoadScreenPAL = "MPLSI.PAL";
char const * KoreaMultiplayerLoadScreenPAL = "MPLSK.PAL";
char const * LibyaMultiplayerLoadScreenPAL = "MPLSL.PAL";
char const * RussiaMultiplayerLoadScreenPAL = "MPLSR.PAL";
char const * BritainMultiplayerLoadScreenPAL = "MPLSUK.PAL";
char const * CubaMultiplayerLoadScreenPAL = "MPLSC.PAL";
char const * YuriMultiplayerLoadScreenPAL = "MPYLS.PAL";
char const * LoadScreenTitleBar640SHP = "TTLBR640.SHP";
char const * LoadScreenTitleBarSHP = "TTLBR800.SHP";
char const * LoadScreenBar640SHP = "SPLDBRS.SHP";
char const * LoadScreenBarSHP = "SPLDBRL.SHP";
char const * PopupBackdropSHP = "PUDLGBGN.SHP";
char const * AlliedPopupBackdropSHP = "PUDLGBGA.SHP";
char const * SovietPopupBackdropSHP = "PUDLGBGS.SHP";
char const * YuriPopupBackdropSHP = "PUDLGBGY.SHP";
char const * CloseButtonSHP = "MNBTTN.SHP";
char const * AlliedScoreScreenBackdrop640SHP = "ASCRBKSM.SHP";
char const * AlliedScoreScreenBackdropSHP = "ASCRBKMD.SHP";
char const * AlliedScoreScreenTransition640SHP = "ASCRTSM.SHP";
char const * AlliedScoreScreenTransitionSHP = "ASCRTMD.SHP";
char const * AlliedScoreScreenAnim640SHP = "ASCRASM.SHP";
char const * AlliedScoreScreenAnimSHP = "ASCRAMD.SHP";
char const * SovietScoreScreenBackdrop640SHP = "SSCRBKSM.SHP";
char const * SovietScoreScreenBackdropSHP = "SSCRBKMD.SHP";
char const * SovietScoreScreenTransition640SHP = "SSCRTSM.SHP";
char const * SovietScoreScreenTransitionSHP = "SSCRTMD.SHP";
char const * SovietScoreScreenAnim640SHP = "SSCRASM.SHP";
char const * SovietScoreScreenAnimSHP = "SSCRAMD.SHP";
char const * YuriScoreScreenBackdrop640SHP = "SSCRBKSM.SHP";
char const * YuriScoreScreenBackdropSHP = "SYCRBKMD.SHP";
char const * YuriScoreScreenTransition640SHP = "SSCRTSM.SHP";
char const * YuriScoreScreenTransitionSHP = "SYCRTMD.SHP";
char const * YuriScoreScreenAnim640SHP = "SSCRASM.SHP";
char const * YuriScoreScreenAnimSHP = "SYCRAMD.SHP";
char const * AlliedMultiplayerScoreScreen640SHP = "MPASCRNS.SHP";
char const * AlliedMultiplayerScoreScreenSHP = "MPASCRNL.SHP";
char const * SovietMultiplayerScoreScreen640SHP = "MPSSCRNS.SHP";
char const * SovietMultiplayerScoreScreenSHP = "MPSSCRNL.SHP";
char const * YuriMultiplayerScoreScreen640SHP = "MPSSCRNS.SHP";
char const * YuriMultiplayerScoreScreenSHP = "MPYSCRNL.SHP";
char const * FSAllied640SHP = "FSASM.SHP";
char const * FSButtonCorner640SHP = "FSBCSM.SHP";
char const * FSButtonCornerSHP = "FSBCLG.SHP";
char const * FSSoviet640SHP = "FSSSM.SHP";
char const * FSSoviet2_640SHP = "FSSSM.SHP";
char const * FSSoviet2SHP = "FSSLG.SHP";
char const * FSBackdrop640SHP = "FSBKGDSM.SHP";
char const * SmallButtonAnimSHP = "SDBTNANM.SHP";
char const * SidePanelButtonSHP = "SDMPBTN.SHP";
char const * SidePanelTopTransitionSHP = "SDWRNTMP.SHP";
char const * MainScreen640SHP = "MNSCRNS.SHP";
char const * MainScreenSHP = "MNSCRNL.SHP";
char const * SidePanelTopSHP = "SDTP.SHP";
char const * SidePanelTileSHP = "SDBTNBKGD.SHP";
char const * SidePanelBottomSHP = "SDBTM.SHP";
char const * LowerScreen640SHP = "LWSCRNS.SHP";
char const * LowerScreenSHP = "LWSCRNL.SHP";
char const * SideButtonSHP = "SIDEBTTN.SHP";
char const * UIBackground640SHP = "BKGDSM.SHP";
char const * UIBackground800SHP = "BKGDMD.SHP";
char const * UIBackground1024SHP = "BKGDLG.SHP";
char const * CreditsTabSHP = "CREDITS.SHP";
char const * RadarFrameSHP = "TOP.SHP";
char const * RadarAnimSHP = "RADAR.SHP";
char const * Side1SHP = "SIDE1.SHP";
char const * Side2SHP = "SIDE2.SHP";
char const * Side2BSHP = "SIDE2B.SHP";
char const * Side3SHP = "SIDE3.SHP";
char const * SideAddonSHP = "ADDON.SHP";
char const * CommandBarSpacerSHP = "LSPACER.SHP";
char const * CommandBarThumbSHP = "LENDCAP.SHP";
char const * CommandBarTileSHP = "BTTNBKGD.SHP";
char const * CommandBarRightCapSHP = "RENDCAP.SHP";
char const * YuriUIBackground800SHP = "BKGDMDY.SHP";
char const * YuriUIBackground640SHP = "BKGDSMY.SHP";
char const * YuriUIBackground1024SHP = "BKGDLGY.SHP";
char const * YuriRadarAnimSHP = "RADARY.SHP";
char const * FSAlliedSHP = "FSALG.SHP";
char const * FSAlliedPAL = "FSALG.PAL";
char const * FSSovietSHP = "FSSLG.SHP";
char const * FSSovietPAL = "FSSLG.PAL";
char const * FSBackdropSHP = "FSBKGDLG.SHP";
char const * FSBackdropPAL = "FSBKGDLG.PAL";
char const * CustomizeBattleBackdropSHP = "MnScrnLCustomizeBattle.shp";
char const * CustomizeBattlePAL = "MnScrnLCustomizeBattle.PAL";
char const * CoopGameSetupBackdropSHP = "MnScrnLCoopGameSetup.shp";
char const * CoopGameSetupPAL = "MnScrnLCoopGameSetup.PAL";
char const * CustomMatchLobbyBackdropSHP = "MnScrnLCustomMatchLobby.shp";
char const * CustomMatchLobbyPAL = "MnScrnLCustomMatchLobby.pal";
char const * MyInformationBackdropSHP = "MnScrnLMyInformation.shp";
char const * MyInformationPAL = "MnScrnLMyInformation.PAL";
char const * MultiplaySelectionBackdropSHP = "MultiplaySelection.shp";
char const * MultiplaySelectionPAL = "MultiplaySelection.PAL";
char const * LoginScreenBackdropSHP = "LoginScreen.shp";
char const * LoginScreenPAL = "LoginScreen.PAL";
char const * RegistrationScreenBackdropSHP = "RegistrationScreen.shp";
char const * RegistrationScreenPAL = "RegistrationScreen.PAL";
char const * NewNickBackdropSHP = "NewNick2.shp";
char const * NewNickPAL = "NewNick2.PAL";
char const * BuddyListBackdropSHP = "BuddyList.shp";
char const * BuddyListPAL = "BuddyList.PAL";
char const * QuickMatchBackdropSHP = "quickmatch.shp";
char const * QuickMatchPAL = "quickmatch.PAL";
char const * AutoLoginQueryBackdropSHP = "AutoLoginQuery.shp";
char const * AutoLoginQueryPAL = "AutoLoginQuery.PAL";
char const * WOLOptionsBackdropSHP = "WOLOptions.shp";
char const * WOLOptionsPAL = "WOLOptions.PAL";
char const * WOLSoundOptionsBackdropSHP = "WOLSoundOptions.shp";
char const * WOLSoundOptionsPAL = "WOLSoundOptions.PAL";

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
SHPStruct * FSAlliedShape = NULL;

PaletteClass * ShellPalette = NULL;
ConvertClass * ShellConverter = NULL;
PaletteClass * Shell2Palette = NULL;
ConvertClass * Shell2Converter = NULL;
PaletteClass * SmallButtonAnimPalette = NULL;
ConvertClass * SmallButtonAnimConverter = NULL;

bool InterfaceArtLoaded = false;
PaletteClass * SidebarPalette = NULL;
ConvertClass * SidebarConverter = NULL;
PaletteClass * UIBackgroundPalette = NULL;
ConvertClass * UIBackgroundConverter = NULL;
PaletteClass * RadarPalette = NULL;
ConvertClass * RadarConverter = NULL;
PaletteClass * ObserverPalette = NULL;
ConvertClass * ObserverConverter = NULL;
PaletteClass * YuriFlagPalette = NULL;
ConvertClass * YuriFlagConverter = NULL;
bool SidebarArtLoaded = false;

Rect * SmallButtonAnimRect = NULL;
Rect * SidePanelButtonRect = NULL;
Rect * SidePanelTopTransitionRect = NULL;
Rect * MainScreenRect = NULL;
Rect * SidePanelTopRect = NULL;
Rect * SidePanelTileRect = NULL;
Rect * SidePanelBottomRect = NULL;
Rect * LowerScreenRect = NULL;

Rect * UIBackgroundRect = NULL;
Rect * CreditsTabRect = NULL;
Rect * RadarFrameRect = NULL;
Rect * RadarAnimRect = NULL;
Rect * RadarAreaRect = NULL;
Rect * Side1Rect = NULL;
Rect * Side2Rect = NULL;
Rect * Side3Rect = NULL;
Rect * SideAddonRect = NULL;
Rect * SideStripRect = NULL;
Rect * CommandBarRect = NULL;
Rect * CommandBarSpacerRect = NULL;
Rect * CommandBarThumbOpenRect = NULL;
Rect * CommandBarThumbClosedRect = NULL;
Rect * CommandBarTileRect = NULL;
Rect * CommandBarRightCapRect = NULL;

bool SideScoreScreenBackdropShapeAllocated = false;
bool SideScoreScreenTransitionShapeAllocated = false;
bool SideScoreScreenAnimShapeAllocated = false;
bool WaitCyloShapeAllocated = false;

PaletteClass * WaitCyloPalette = NULL;
ConvertClass * WaitCyloConverter = NULL;
bool WaitCyloArtLoaded = false;
bool MultiplayerScoreScreenBackdropShapeAllocated = false;

SHPStruct * PopupBackdropShape = NULL;
SHPStruct * AlliedPopupBackdropShape = NULL;
SHPStruct * SovietPopupBackdropShape = NULL;
SHPStruct * YuriPopupBackdropShape = NULL;

bool PopupBackdropShapeAllocated = false;
bool AlliedPopupBackdropShapeAllocated = false;
bool SovietPopupBackdropShapeAllocated = false;
bool YuriPopupBackdropShapeAllocated = false;
bool CloseButtonShapeAllocated = false;

bool SmallButtonAnimShapeAllocated = false;
bool SidePanelButtonShapeAllocated = false;
bool SidePanelTopTransitionShapeAllocated = false;
bool MainScreenShape640Allocated = false;
bool MainScreenShapeAllocated = false;
bool SidePanelTopShapeAllocated = false;
bool SidePanelTileShapeAllocated = false;
bool SidePanelBottomShapeAllocated = false;
bool LowerScreenShape640Allocated = false;
bool LowerScreenShapeAllocated = false;

bool SideButtonShapeAllocated = false;
bool UIBackgroundShape640Allocated = false;
bool UIBackgroundShape800Allocated = false;
bool UIBackgroundShape1024Allocated = false;
bool CreditsTabShapeAllocated = false;
bool RadarFrameShapeAllocated = false;
bool RadarAnimShapeAllocated = false;
bool Side1ShapeAllocated = false;
bool Side2ShapeAllocated = false;
bool Side2BShapeAllocated = false;
bool Side3ShapeAllocated = false;
bool SideAddonShapeAllocated = false;
bool CommandBarSpacerShapeAllocated = false;
bool CommandBarThumbShapeAllocated = false;
bool CommandBarTileShapeAllocated = false;
bool CommandBarRightCapShapeAllocated = false;

PaletteClass * FSAlliedPalette = NULL;
ConvertClass * FSAlliedConverter = NULL;
PaletteClass * FSSovietPalette = NULL;
ConvertClass * FSSovietConverter = NULL;
PaletteClass * FSBackdropPalette = NULL;
ConvertClass * FSBackdropConverter = NULL;

bool FSSovietShapeAllocated = false;
bool FSUnusedSovietShapeAllocated = false;
bool FSBackdropShapeAllocated = false;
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

int MultiplayerLoadScreenPaletteKind = LOAD_PALETTE_NONE;

namespace OwnerDraw { SHPStruct * SmallButtonAnimShape; }
SHPStruct * SidePanelButtonShape;
SHPStruct * SidePanelTopTransitionShape;
SHPStruct * MainScreenShape640;
SHPStruct * MainScreenShape;
SHPStruct * SidePanelTopShape;
SHPStruct * SidePanelTileShape;
SHPStruct * SidePanelBottomShape;
SHPStruct * LowerScreenShape640;
SHPStruct * LowerScreenShape;
void __fastcall Uncache_Shape(char const * name);


void Load_Popup_Dialog_Art(void);
void Load_Interface_Art(void);

// FUNCTION: GAMEMD 0x0072AA40
void Load_All_Art(void)
{
	Load_Popup_Dialog_Art();
	Load_Interface_Art();
}

void Free_Popup_Dialog_Art(void);
void Free_Interface_Art(void);
void Free_Sidebar_Art(void);

// FUNCTION: GAMEMD 0x0072AC40
void Free_All_Art(void)
{
	Free_Popup_Dialog_Art();
	Free_Interface_Art();
	Free_Sidebar_Art();
}

// FUNCTION: GAMEMD 0x0072AD20
Rect __fastcall Get_Title_Screen_Area(void)
{
	Rect rect = VisibleRect;
	rect.X = 0;
	rect.Y = 0;
	if (!Options.IsSidebarOnRight && !Debug_Map) {
		rect.X = SidebarClass::SIDE_WIDTH;
	}
	rect.Width -= SidebarClass::SIDE_WIDTH;
	rect.Height -= 32;
	return rect;
}

// FUNCTION: GAMEMD 0x0072AD90
Rect __fastcall Get_Tactical_Area(void)
{
	Rect r;
	r.Width = Options.ScreenWidth;
	r.X = 0;
	r.Y = 0;
	r.Height = Options.ScreenHeight;
	if (!Options.IsSidebarOnRight && !Debug_Map) {
		r.X = SidebarClass::SIDE_WIDTH;
	}
	r.Width -= SidebarClass::SIDE_WIDTH;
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

void Load_Popup_Dialog_Shapes(void);
void Load_Dialog_Palettes(void);

// FUNCTION: GAMEMD 0x0072AF10
void Load_Popup_Dialog_Art(void)
{
	Load_Popup_Dialog_Shapes();
	Load_Dialog_Palettes();
}

// FUNCTION: GAMEMD 0x0072AFD0
void Free_Popup_Dialog_Art(void)
{
	Free_Popup_Dialog_Shapes();
	Free_Dialog_Palettes();
}

// FUNCTION: GAMEMD 0x0072AFE0
PaletteClass * Get_Dialog_Palette(void)
{
	return DialogPalette;
}

// FUNCTION: GAMEMD 0x0072AFF0
ConvertClass * Get_Dialog_Converter(void)
{
	return DialogConverter;
}

// FUNCTION: GAMEMD 0x0072B000
PaletteClass * Get_Dialog_Y_Palette(void)
{
	return DialogYPalette;
}

// FUNCTION: GAMEMD 0x0072B010
ConvertClass * Get_Dialog_Y_Converter(void)
{
	return DialogYConverter;
}

// FUNCTION: GAMEMD 0x0072B020
PaletteClass * Get_Dialog_N_Palette(void)
{
	return DialogNPalette;
}

// FUNCTION: GAMEMD 0x0072B030
ConvertClass * Get_Dialog_N_Converter(void)
{
	return DialogNConverter;
}

// FUNCTION: GAMEMD 0x0072B040
PaletteClass * Get_Main_Button_Palette(void)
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
void Load_Popup_Dialog_Shapes(void)
{
	PopupBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(PopupBackdropSHP, PopupBackdropShapeAllocated);
	AlliedPopupBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(AlliedPopupBackdropSHP, AlliedPopupBackdropShapeAllocated);
	SovietPopupBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(SovietPopupBackdropSHP, SovietPopupBackdropShapeAllocated);
	YuriPopupBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(YuriPopupBackdropSHP, YuriPopupBackdropShapeAllocated);
	OwnerDraw::CloseButtonShape = (SHPStruct *)FileSystem::LoadWholeFileEx(CloseButtonSHP, CloseButtonShapeAllocated);
}

// FUNCTION: GAMEMD 0x0072B0D0
void Load_Dialog_Palettes(void)
{
	Load_Art_Palette(DialogPAL, &DialogPalette, &DialogConverter);
	Load_Art_Palette(DialogYPAL, &DialogYPalette, &DialogYConverter);
	Load_Art_Palette(DialogNPAL, &DialogNPalette, &DialogNConverter);
	Load_Art_Palette(MainButtonPAL, &MainButtonPalette, &MainButtonConverter);
}

// FUNCTION: GAMEMD 0x0072B130
void Free_Popup_Dialog_Shapes(void)
{
	if (PopupBackdropShapeAllocated) {
		if (PopupBackdropShape) {
			delete PopupBackdropShape;
		}
		PopupBackdropShapeAllocated = false;
	}
	PopupBackdropShape = NULL;
	if (AlliedPopupBackdropShapeAllocated) {
		if (AlliedPopupBackdropShape) {
			delete AlliedPopupBackdropShape;
		}
		AlliedPopupBackdropShapeAllocated = false;
	}
	AlliedPopupBackdropShape = NULL;
	if (SovietPopupBackdropShapeAllocated) {
		if (SovietPopupBackdropShape) {
			delete SovietPopupBackdropShape;
		}
		SovietPopupBackdropShapeAllocated = false;
	}
	SovietPopupBackdropShape = NULL;
	if (YuriPopupBackdropShapeAllocated) {
		if (YuriPopupBackdropShape) {
			delete YuriPopupBackdropShape;
		}
		YuriPopupBackdropShapeAllocated = false;
	}
	YuriPopupBackdropShape = NULL;
	if (CloseButtonShapeAllocated) {
		if (OwnerDraw::CloseButtonShape) {
			delete OwnerDraw::CloseButtonShape;
		}
		CloseButtonShapeAllocated = false;
	}
	OwnerDraw::CloseButtonShape = NULL;
}

// FUNCTION: GAMEMD 0x0072B230
void Free_Dialog_Palettes(void)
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
char const * __fastcall Get_Title_Bar_File(int width, int height, int side)
{
	char const * name = LoadScreenTitleBar640SHP;
	if (width != 640) {
		name = LoadScreenTitleBarSHP;
	}
	return name;
}

// FUNCTION: GAMEMD 0x0072B310
char const * __fastcall Get_Load_Bar_File(int width, int height, int side)
{
	char const * name = LoadScreenBar640SHP;
	if (width != 640) {
		name = LoadScreenBarSHP;
	}
	return name;
}

// FUNCTION: GAMEMD 0x0072B330
PaletteClass * Get_Load_Screen_Palette(void)
{
	return LoadScreenPalette;
}

// FUNCTION: GAMEMD 0x0072B340
ConvertClass * Get_Load_Screen_Converter(void)
{
	return LoadScreenConverter;
}

// FUNCTION: GAMEMD 0x0072B350
PaletteClass * Get_Side_Load_Screen_Palette(void)
{
	return SideLoadScreenPalette;
}

// FUNCTION: GAMEMD 0x0072B360
ConvertClass * Get_Side_Load_Screen_Converter(void)
{
	return SideLoadScreenConverter;
}

// FUNCTION: GAMEMD 0x0072B370
PaletteClass * Get_Load_Bar_Palette(void)
{
	return LoadBarPalette;
}

// FUNCTION: GAMEMD 0x0072B380
ConvertClass * Get_Load_Bar_Converter(void)
{
	return LoadBarConverter;
}

// FUNCTION: GAMEMD 0x0072B390
void __fastcall Load_Side_Load_Screen_Palette(char const * name)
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
void __fastcall Load_Loading_Screen_Palettes(int side)
{
	if (!LoadScreenConverter) {
		Load_Art_Palette(LoadScreenPAL, &LoadScreenPalette, &LoadScreenConverter);
	}
	if (!SideLoadScreenConverter) {
		if (side == SIDE_GDI) {
			Load_Art_Palette(AlliedSideLoadScreenPAL, &SideLoadScreenPalette, &SideLoadScreenConverter);
		} else if (side == SIDE_NOD) {
			Load_Art_Palette(SovietSideLoadScreenPAL, &SideLoadScreenPalette, &SideLoadScreenConverter);
		} else {
			Load_Art_Palette(YuriSideLoadScreenPAL, &SideLoadScreenPalette, &SideLoadScreenConverter);
		}
	}
	if (!LoadBarConverter) {
		Load_Art_Palette(LoadBarPAL, &LoadBarPalette, &LoadBarConverter);
	}
}

// FUNCTION: GAMEMD 0x0072B460
void Free_Loading_Screen_Palettes(void)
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
PaletteClass * Get_Multiplayer_Load_Screen_Palette(void)
{
	return MultiplayerLoadScreenPalette;
}

// FUNCTION: GAMEMD 0x0072B500
ConvertClass * Get_Multiplayer_Load_Screen_Converter(void)
{
	return MultiplayerLoadScreenConverter;
}

// FUNCTION: GAMEMD 0x0072B510
PaletteClass * Get_Coop_Load_Screen_Palette(void)
{
	return CoopLoadScreenPalette;
}

// FUNCTION: GAMEMD 0x0072B520
ConvertClass * Get_Coop_Load_Screen_Converter(void)
{
	return CoopLoadScreenConverter;
}

namespace Game { extern int ObserverMode; }

void Free_Multiplayer_Load_Screen_Palettes(void);

// FUNCTION: GAMEMD 0x0072B530
void __fastcall Load_Multiplayer_Load_Screen_Palette(int country)
{
	if (MultiplayerLoadScreenPaletteKind == LOAD_PALETTE_COUNTRY && Game::ObserverMode) {
		Free_Multiplayer_Load_Screen_Palettes();
	}
	if (MultiplayerLoadScreenPaletteKind == LOAD_PALETTE_OBSERVER && !Game::ObserverMode) {
		Free_Multiplayer_Load_Screen_Palettes();
	}
	if (!MultiplayerLoadScreenConverter) {
		MultiplayerLoadScreenPaletteKind = LOAD_PALETTE_NONE;
	} else if (MultiplayerLoadScreenPaletteKind != LOAD_PALETTE_NONE) {
		return;
	}
	if (Game::ObserverMode) {
		Load_Art_Palette(ObserverMultiplayerLoadScreenPAL, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		MultiplayerLoadScreenPaletteKind = LOAD_PALETTE_OBSERVER;
	} else {
		if (country == COUNTRY_AMERICA) {
			Load_Art_Palette(AmericaMultiplayerLoadScreenPAL, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == COUNTRY_KOREA) {
			Load_Art_Palette(KoreaMultiplayerLoadScreenPAL, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == COUNTRY_FRANCE) {
			Load_Art_Palette(FranceMultiplayerLoadScreenPAL, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == COUNTRY_GERMANY) {
			Load_Art_Palette(GermanyMultiplayerLoadScreenPAL, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == COUNTRY_BRITAIN) {
			Load_Art_Palette(BritainMultiplayerLoadScreenPAL, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == COUNTRY_LIBYA) {
			Load_Art_Palette(LibyaMultiplayerLoadScreenPAL, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == COUNTRY_IRAQ) {
			Load_Art_Palette(IraqMultiplayerLoadScreenPAL, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == COUNTRY_CUBA) {
			Load_Art_Palette(CubaMultiplayerLoadScreenPAL, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == COUNTRY_RUSSIA) {
			Load_Art_Palette(RussiaMultiplayerLoadScreenPAL, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		} else if (country == COUNTRY_YURI) {
			Load_Art_Palette(YuriMultiplayerLoadScreenPAL, &MultiplayerLoadScreenPalette, &MultiplayerLoadScreenConverter);
		}
		MultiplayerLoadScreenPaletteKind = LOAD_PALETTE_COUNTRY;
	}
}

// FUNCTION: GAMEMD 0x0072B820
void __fastcall Load_Coop_Load_Screen_Palette(char const * name)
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
void Free_Multiplayer_Load_Screen_Palettes(void)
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
		WOLSoundOptionsBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(WOLSoundOptionsBackdropSHP, WOLSoundOptionsShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072BA10
void Load_WOL_Sound_Options_Palette(void)
{
	Load_Art_Palette(WOLSoundOptionsPAL, &WOLSoundOptionsPalette, &WOLSoundOptionsConverter);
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
		WOLOptionsBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(WOLOptionsBackdropSHP, WOLOptionsShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072BBF0
void Load_WOL_Options_Palette(void)
{
	Load_Art_Palette(WOLOptionsPAL, &WOLOptionsPalette, &WOLOptionsConverter);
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
		AutoLoginQueryBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(AutoLoginQueryBackdropSHP, AutoLoginQueryShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072BDD0
void Load_Auto_Login_Query_Palette(void)
{
	Load_Art_Palette(AutoLoginQueryPAL, &AutoLoginQueryPalette, &AutoLoginQueryConverter);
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
		QuickMatchBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(QuickMatchBackdropSHP, QuickMatchShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072BFB0
void Load_Quick_Match_Palette(void)
{
	Load_Art_Palette(QuickMatchPAL, &QuickMatchPalette, &QuickMatchConverter);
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
		BuddyListBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(BuddyListBackdropSHP, BuddyListShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072C190
void Load_Buddy_List_Palette(void)
{
	Load_Art_Palette(BuddyListPAL, &BuddyListPalette, &BuddyListConverter);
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
		NewNickBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(NewNickBackdropSHP, NewNickShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072C370
void Load_New_Nick_Palette(void)
{
	Load_Art_Palette(NewNickPAL, &NewNickPalette, &NewNickConverter);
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
		RegistrationScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(RegistrationScreenBackdropSHP, RegistrationScreenShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072C550
void Load_Registration_Screen_Palette(void)
{
	Load_Art_Palette(RegistrationScreenPAL, &RegistrationScreenPalette, &RegistrationScreenConverter);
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
		LoginScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(LoginScreenBackdropSHP, LoginScreenShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072C730
void Load_Login_Screen_Palette(void)
{
	Load_Art_Palette(LoginScreenPAL, &LoginScreenPalette, &LoginScreenConverter);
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
		MultiplaySelectionBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(MultiplaySelectionBackdropSHP, MultiplaySelectionShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072C910
void Load_Multiplay_Selection_Palette(void)
{
	Load_Art_Palette(MultiplaySelectionPAL, &MultiplaySelectionPalette, &MultiplaySelectionConverter);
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
		MyInformationBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(MyInformationBackdropSHP, MyInformationShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072CAF0
void Load_My_Information_Palette(void)
{
	Load_Art_Palette(MyInformationPAL, &MyInformationPalette, &MyInformationConverter);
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
		CustomMatchLobbyBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(CustomMatchLobbyBackdropSHP, CustomMatchLobbyShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072CE90
void Load_Custom_Match_Lobby_Palette(void)
{
	Load_Art_Palette(CustomMatchLobbyPAL, &CustomMatchLobbyPalette, &CustomMatchLobbyConverter);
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
		CoopGameSetupBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(CoopGameSetupBackdropSHP, CoopGameSetupShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072D070
void Load_Coop_Game_Setup_Palette(void)
{
	Load_Art_Palette(CoopGameSetupPAL, &CoopGameSetupPalette, &CoopGameSetupConverter);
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
		CustomizeBattleBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(CustomizeBattleBackdropSHP, CustomizeBattleShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072D250
void Load_Customize_Battle_Palette(void)
{
	Load_Art_Palette(CustomizeBattlePAL, &CustomizeBattlePalette, &CustomizeBattleConverter);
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

SHPStruct * SideScoreScreenBackdropShape;
SHPStruct * SideScoreScreenTransitionShape;
SHPStruct * SideScoreScreenAnimShape;

void __fastcall Load_Side_Score_Screen_Shapes(int index);

// FUNCTION: GAMEMD 0x0072D300
void __fastcall Load_Side_Score_Screen_Art(int index)
{
	if (!SideScoreScreenLoaded) {
		Load_Side_Score_Screen_Shapes(index);
		char const * name;
		if (index == 0) {
			name = AlliedScoreScreenPAL;
		} else {
			name = SovietScoreScreenPAL;
			if (index != 1) {
				name = YuriScoreScreenPAL;
			}
		}
		Load_Art_Palette(name, &SideScoreScreenPalette, &SideScoreScreenConverter);
		SideScoreScreenLoaded = true;
	}
}

void Free_Side_Score_Screen_Shapes(void);
void Free_Side_Score_Screen_Palette(void);

// FUNCTION: GAMEMD 0x0072D350
void Free_Side_Score_Screen_Art(void)
{
	if (SideScoreScreenLoaded) {
		SideScoreScreenLoaded = false;
		Free_Side_Score_Screen_Shapes();
		Free_Side_Score_Screen_Palette();
	}
}

// FUNCTION: GAMEMD 0x0072D430
bool Is_Side_Score_Screen_Art_Loaded(void)
{
	return SideScoreScreenLoaded;
}

// FUNCTION: GAMEMD 0x0072D440
PaletteClass * Get_Side_Score_Screen_Palette(void)
{
	return SideScoreScreenPalette;
}

// FUNCTION: GAMEMD 0x0072D450
ConvertClass * Get_Side_Score_Screen_Converter(void)
{
	return SideScoreScreenConverter;
}

// FUNCTION: GAMEMD 0x0072D460
void __fastcall Load_Side_Score_Screen_Shapes(int index)
{
	if (index == 0) {
		if (VideoModeWidth == 0x280) {
			SideScoreScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(AlliedScoreScreenBackdrop640SHP, SideScoreScreenBackdropShapeAllocated);
			SideScoreScreenTransitionShape = (SHPStruct *)FileSystem::LoadWholeFileEx(AlliedScoreScreenTransition640SHP, SideScoreScreenTransitionShapeAllocated);
			SideScoreScreenAnimShape = (SHPStruct *)FileSystem::LoadWholeFileEx(AlliedScoreScreenAnim640SHP, SideScoreScreenAnimShapeAllocated);
		} else {
			SideScoreScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(AlliedScoreScreenBackdropSHP, SideScoreScreenBackdropShapeAllocated);
			SideScoreScreenTransitionShape = (SHPStruct *)FileSystem::LoadWholeFileEx(AlliedScoreScreenTransitionSHP, SideScoreScreenTransitionShapeAllocated);
			SideScoreScreenAnimShape = (SHPStruct *)FileSystem::LoadWholeFileEx(AlliedScoreScreenAnimSHP, SideScoreScreenAnimShapeAllocated);
		}
	} else if (index == 1) {
		if (VideoModeWidth == 0x280) {
			SideScoreScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(SovietScoreScreenBackdrop640SHP, SideScoreScreenBackdropShapeAllocated);
			SideScoreScreenTransitionShape = (SHPStruct *)FileSystem::LoadWholeFileEx(SovietScoreScreenTransition640SHP, SideScoreScreenTransitionShapeAllocated);
			SideScoreScreenAnimShape = (SHPStruct *)FileSystem::LoadWholeFileEx(SovietScoreScreenAnim640SHP, SideScoreScreenAnimShapeAllocated);
		} else {
			SideScoreScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(SovietScoreScreenBackdropSHP, SideScoreScreenBackdropShapeAllocated);
			SideScoreScreenTransitionShape = (SHPStruct *)FileSystem::LoadWholeFileEx(SovietScoreScreenTransitionSHP, SideScoreScreenTransitionShapeAllocated);
			SideScoreScreenAnimShape = (SHPStruct *)FileSystem::LoadWholeFileEx(SovietScoreScreenAnimSHP, SideScoreScreenAnimShapeAllocated);
		}
	} else {
		if (VideoModeWidth == 0x280) {
			SideScoreScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(YuriScoreScreenBackdrop640SHP, SideScoreScreenBackdropShapeAllocated);
			SideScoreScreenTransitionShape = (SHPStruct *)FileSystem::LoadWholeFileEx(YuriScoreScreenTransition640SHP, SideScoreScreenTransitionShapeAllocated);
			SideScoreScreenAnimShape = (SHPStruct *)FileSystem::LoadWholeFileEx(YuriScoreScreenAnim640SHP, SideScoreScreenAnimShapeAllocated);
		} else {
			SideScoreScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(YuriScoreScreenBackdropSHP, SideScoreScreenBackdropShapeAllocated);
			SideScoreScreenTransitionShape = (SHPStruct *)FileSystem::LoadWholeFileEx(YuriScoreScreenTransitionSHP, SideScoreScreenTransitionShapeAllocated);
			SideScoreScreenAnimShape = (SHPStruct *)FileSystem::LoadWholeFileEx(YuriScoreScreenAnimSHP, SideScoreScreenAnimShapeAllocated);
		}
	}
}

// FUNCTION: GAMEMD 0x0072D610
void __fastcall Load_Side_Score_Screen_Palette(int index)
{
	if (index == 0) {
		Load_Art_Palette(AlliedScoreScreenPAL, &SideScoreScreenPalette, &SideScoreScreenConverter);
	} else {
		Load_Art_Palette((index == 1) ? SovietScoreScreenPAL : YuriScoreScreenPAL, &SideScoreScreenPalette, &SideScoreScreenConverter);
	}
}

// FUNCTION: GAMEMD 0x0072D650
void Free_Side_Score_Screen_Shapes(void)
{
	if (SideScoreScreenBackdropShapeAllocated) {
		if (SideScoreScreenBackdropShape) {
			delete SideScoreScreenBackdropShape;
		}
		SideScoreScreenBackdropShapeAllocated = false;
	}
	SideScoreScreenBackdropShape = NULL;
	if (SideScoreScreenTransitionShapeAllocated) {
		if (SideScoreScreenTransitionShape) {
			delete SideScoreScreenTransitionShape;
		}
		SideScoreScreenTransitionShapeAllocated = false;
	}
	SideScoreScreenTransitionShape = NULL;
	if (SideScoreScreenAnimShapeAllocated) {
		if (SideScoreScreenAnimShape) {
			delete SideScoreScreenAnimShape;
		}
		SideScoreScreenAnimShapeAllocated = false;
	}
	SideScoreScreenAnimShape = NULL;
}

// FUNCTION: GAMEMD 0x0072D6F0
void Free_Side_Score_Screen_Palette(void)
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

SHPStruct * MultiplayerScoreScreenBackdropShape;

void __fastcall Load_Multiplayer_Score_Screen_Shape(int index);

// FUNCTION: GAMEMD 0x0072D730
void __fastcall Load_Multiplayer_Score_Screen_Art(int index)
{
	if (!MultiplayerScoreScreenLoaded) {
		Load_Multiplayer_Score_Screen_Shape(index);
		Load_Art_Palette(
			index == 0 ? AlliedMultiplayerScoreScreenPAL
					   : index == 1 ? SovietMultiplayerScoreScreenPAL : YuriMultiplayerScoreScreenPAL,
			&MultiplayerScoreScreenPalette,
			&MultiplayerScoreScreenConverter);
		MultiplayerScoreScreenLoaded = true;
	}
}

void Free_Multiplayer_Score_Screen_Shape(void);
void Free_Multiplayer_Score_Screen_Palette(void);

// FUNCTION: GAMEMD 0x0072D780
void Free_Multiplayer_Score_Screen_Art(void)
{
	if (MultiplayerScoreScreenLoaded) {
		MultiplayerScoreScreenLoaded = false;
		Free_Multiplayer_Score_Screen_Shape();
		Free_Multiplayer_Score_Screen_Palette();
	}
}

// FUNCTION: GAMEMD 0x0072D800
bool Is_Multiplayer_Score_Screen_Art_Loaded(void)
{
	return MultiplayerScoreScreenLoaded;
}

// FUNCTION: GAMEMD 0x0072D810
PaletteClass * Get_Multiplayer_Score_Screen_Palette(void)
{
	return MultiplayerScoreScreenPalette;
}

// FUNCTION: GAMEMD 0x0072D820
ConvertClass * Get_Multiplayer_Score_Screen_Converter(void)
{
	return MultiplayerScoreScreenConverter;
}

// FUNCTION: GAMEMD 0x0072D830
void __fastcall Load_Multiplayer_Score_Screen_Shape(int index)
{
	if (index == 0) {
		if (VideoModeWidth == 0x280) {
			MultiplayerScoreScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(
				AlliedMultiplayerScoreScreen640SHP, MultiplayerScoreScreenBackdropShapeAllocated);
			return;
		} else {
			MultiplayerScoreScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(
				AlliedMultiplayerScoreScreenSHP, MultiplayerScoreScreenBackdropShapeAllocated);
			return;
		}
	} else if (index == 1) {
		if (VideoModeWidth == 0x280) {
			MultiplayerScoreScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(
				SovietMultiplayerScoreScreen640SHP, MultiplayerScoreScreenBackdropShapeAllocated);
			return;
		} else {
			MultiplayerScoreScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(
				SovietMultiplayerScoreScreenSHP, MultiplayerScoreScreenBackdropShapeAllocated);
			return;
		}
	} else {
		if (VideoModeWidth == 0x280) {
			MultiplayerScoreScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(
				YuriMultiplayerScoreScreen640SHP, MultiplayerScoreScreenBackdropShapeAllocated);
			return;
		} else {
			MultiplayerScoreScreenBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(
				YuriMultiplayerScoreScreenSHP, MultiplayerScoreScreenBackdropShapeAllocated);
			return;
		}
	}
}

bool FSAlliedShapeAllocated;
SHPStruct * FSSovietShape;
SHPStruct * FSUnusedSovietShape;
SHPStruct * FSBackdropShape;

// FUNCTION: GAMEMD 0x0072D8D0
void __fastcall Load_Multiplayer_Score_Screen_Palette(int index)
{
	if (index == 0) {
		Load_Art_Palette(AlliedMultiplayerScoreScreenPAL, &MultiplayerScoreScreenPalette, &MultiplayerScoreScreenConverter);
	} else {
		Load_Art_Palette((index == 1) ? SovietMultiplayerScoreScreenPAL : YuriMultiplayerScoreScreenPAL, &MultiplayerScoreScreenPalette, &MultiplayerScoreScreenConverter);
	}
}

// FUNCTION: GAMEMD 0x0072D910
void Free_Multiplayer_Score_Screen_Shape(void)
{
	if (MultiplayerScoreScreenBackdropShapeAllocated) {
		if (MultiplayerScoreScreenBackdropShape) {
			delete MultiplayerScoreScreenBackdropShape;
		}
		MultiplayerScoreScreenBackdropShapeAllocated = false;
	}
	MultiplayerScoreScreenBackdropShape = NULL;
}

// FUNCTION: GAMEMD 0x0072D960
void Free_Multiplayer_Score_Screen_Palette(void)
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
void Load_Side_Animation_Art(void)
{
	Load_Side_Animation_Shapes();
	Load_Side_Animation_Palette();
}

void Free_Side_Animation_Shapes(void);
void Free_Side_Animation_Palette(void);

// FUNCTION: GAMEMD 0x0072DAA0
void Free_Side_Animation_Art(void)
{
	Free_Side_Animation_Shapes();
	Free_Side_Animation_Palette();
}

// FUNCTION: GAMEMD 0x0072DAB0
PaletteClass * Get_FS_Screen_Palette(void)
{
	return FSScreenPalette;
}

// FUNCTION: GAMEMD 0x0072DAC0
ConvertClass * Get_FS_Allied_Converter(void)
{
	return FSAlliedConverter;
}

// FUNCTION: GAMEMD 0x0072DAD0
ConvertClass * Get_FS_Soviet_Converter(void)
{
	return FSSovietConverter;
}

// FUNCTION: GAMEMD 0x0072DAE0
ConvertClass * Get_FS_Backdrop_Converter(void)
{
	return FSBackdropConverter;
}

// FUNCTION: GAMEMD 0x0072DAF0
ConvertClass * Get_FS_Screen_Converter(void)
{
	return FSScreenConverter;
}

// FUNCTION: GAMEMD 0x0072DB00
void Load_Side_Animation_Shapes(void)
{
	if (VideoModeWidth == 0x280) {
		FSAlliedShape = (SHPStruct *)FileSystem::LoadWholeFileEx(FSAllied640SHP, FSAlliedShapeAllocated);
		FSSovietShape = (SHPStruct *)FileSystem::LoadWholeFileEx(FSSoviet640SHP, FSSovietShapeAllocated);
		FSUnusedSovietShape = (SHPStruct *)FileSystem::LoadWholeFileEx(FSSoviet2_640SHP, FSUnusedSovietShapeAllocated);
		FSBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(FSBackdrop640SHP, FSBackdropShapeAllocated);
	} else {
		FSAlliedShape = (SHPStruct *)FileSystem::LoadWholeFileEx(FSAlliedSHP, FSAlliedShapeAllocated);
		FSSovietShape = (SHPStruct *)FileSystem::LoadWholeFileEx(FSSovietSHP, FSSovietShapeAllocated);
		FSUnusedSovietShape = (SHPStruct *)FileSystem::LoadWholeFileEx(FSSoviet2SHP, FSUnusedSovietShapeAllocated);
		FSBackdropShape = (SHPStruct *)FileSystem::LoadWholeFileEx(FSBackdropSHP, FSBackdropShapeAllocated);
	}
}

// FUNCTION: GAMEMD 0x0072DBC0
void Load_Side_Animation_Palette(void)
{
	Load_Art_Palette(FSScreenPAL, &FSScreenPalette, &FSScreenConverter);
	Load_Art_Palette(FSAlliedPAL, &FSAlliedPalette, &FSAlliedConverter);
	Load_Art_Palette(FSSovietPAL, &FSSovietPalette, &FSSovietConverter);
	Load_Art_Palette(FSBackdropPAL, &FSBackdropPalette, &FSBackdropConverter);
}

// FUNCTION: GAMEMD 0x0072DC20
void Free_Side_Animation_Shapes(void)
{
	if (FSAlliedShapeAllocated) {
		if (FSAlliedShape) {
			delete FSAlliedShape;
		}
		FSAlliedShapeAllocated = false;
	}
	FSAlliedShape = NULL;
	if (FSSovietShapeAllocated) {
		if (FSSovietShape) {
			delete FSSovietShape;
		}
		FSSovietShapeAllocated = false;
	}
	FSSovietShape = NULL;
	if (FSUnusedSovietShapeAllocated) {
		if (FSUnusedSovietShape) {
			delete FSUnusedSovietShape;
		}
		FSUnusedSovietShapeAllocated = false;
	}
	FSUnusedSovietShape = NULL;
	if (FSBackdropShapeAllocated) {
		if (FSBackdropShape) {
			delete FSBackdropShape;
		}
		FSBackdropShapeAllocated = false;
	}
	FSBackdropShape = NULL;
}

// FUNCTION: GAMEMD 0x0072DCF0
void Free_Side_Animation_Palette(void)
{
	if (FSAlliedPalette) {
		delete FSAlliedPalette;
		FSAlliedPalette = NULL;
	}
	if (FSAlliedConverter) {
		delete FSAlliedConverter;
		FSAlliedConverter = NULL;
	}
	if (FSSovietPalette) {
		delete FSSovietPalette;
		FSSovietPalette = NULL;
	}
	if (FSSovietConverter) {
		delete FSSovietConverter;
		FSSovietConverter = NULL;
	}
	if (FSBackdropPalette) {
		delete FSBackdropPalette;
		FSBackdropPalette = NULL;
	}
	if (FSBackdropConverter) {
		delete FSBackdropConverter;
		FSBackdropConverter = NULL;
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
	if (!InterfaceArtLoaded) {
		Load_Neutral_Mix();
		Load_Interface_Shapes();
		Load_Interface_Palettes();
		Layout_Interface_Art(VideoModeWidth, VideoModeHeight);
		InterfaceArtLoaded = true;
	}
}

void Free_Interface_Rects(void);

// FUNCTION: GAMEMD 0x0072DEF0
void Free_Interface_Art(void)
{
	if (InterfaceArtLoaded) {
		InterfaceArtLoaded = false;
		Free_Interface_Shapes();
		Free_Interface_Palettes();
		Free_Interface_Rects();
		Release_Neutral_Mix();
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
bool Is_Interface_Art_Loaded(void)
{
	return InterfaceArtLoaded;
}

// FUNCTION: GAMEMD 0x0072E270
PaletteClass * Get_Shell_Palette(void)
{
	return ShellPalette;
}

// FUNCTION: GAMEMD 0x0072E280
ConvertClass * Get_Shell_Converter(void)
{
	return ShellConverter;
}

// FUNCTION: GAMEMD 0x0072E290
PaletteClass * Get_Shell2_Palette(void)
{
	return Shell2Palette;
}

// FUNCTION: GAMEMD 0x0072E2A0
ConvertClass * Get_Shell2_Converter(void)
{
	return Shell2Converter;
}

// FUNCTION: GAMEMD 0x0072E2B0
PaletteClass * Get_Small_Button_Anim_Palette(void)
{
	return SmallButtonAnimPalette;
}

namespace OwnerDraw { ConvertClass * GetSmallButtonAnimConvert(void); }

// FUNCTION: GAMEMD 0x0072E2C0
ConvertClass * OwnerDraw::GetSmallButtonAnimConvert(void)
{
	return SmallButtonAnimConverter;
}

// FUNCTION: GAMEMD 0x0072E2D0
void __fastcall Draw_Interface_Borders(Surface * surface, Rect const * area)
{
	if (VideoModeWidth >= 1024) {
		int left = MainScreenRect->X;
		int right = SidePanelTopRect->X + SidePanelTopRect->Width;
		int top = MainScreenRect->Y;
		int bottom = LowerScreenRect->Y + LowerScreenRect->Height;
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
void __fastcall Draw_Interface_Frame(Surface * surface, Rect const * area, bool hide_button)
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
	pt.X = SidePanelTopRect->X;
	pt.Y = SidePanelTopRect->Y;
	Draw_Shape(*surface, *Get_Shell_Converter(), (ShapeSet const *)SidePanelTopShape, 0, pt, r, SHAPE_WIN_REL);
	int i = 0;
	pt.X = SidePanelTileRect->X;
	pt.Y = SidePanelTileRect->Y;
	if (SidePanelTileCount > 0) {
		do {
			Draw_Shape(*surface, *Get_Shell2_Converter(), (ShapeSet const *)SidePanelTileShape, 0, pt, r, SHAPE_WIN_REL);
			pt.Y += SidePanelTileRect->Height;
			i++;
		} while (i < SidePanelTileCount);
	}
	if (!hide_button) {
		i = 0;
		pt.X = SmallButtonAnimRect->X;
		pt.Y = SmallButtonAnimRect->Y;
		if (SidePanelTileCount > 0) {
			do {
				Draw_Shape(*surface, *OwnerDraw::GetSmallButtonAnimConvert(), (ShapeSet const *)OwnerDraw::SmallButtonAnimShape, 10, pt, r, SHAPE_WIN_REL);
				pt.Y += SmallButtonAnimRect->Height;
				i++;
			} while (i < SidePanelTileCount);
		}
	}
	pt.X = SidePanelBottomRect->X;
	pt.Y = SidePanelBottomRect->Y;
	Draw_Shape(*surface, *Get_Shell_Converter(), (ShapeSet const *)SidePanelBottomShape, 0, pt, r, SHAPE_WIN_REL);
	pt.X = LowerScreenRect->X;
	pt.Y = LowerScreenRect->Y;
	if (VideoModeWidth == 0x280) {
		Draw_Shape(*surface, *Get_Shell_Converter(), (ShapeSet const *)LowerScreenShape640, 0, pt, r, SHAPE_WIN_REL);
	} else {
		Draw_Shape(*surface, *Get_Shell_Converter(), (ShapeSet const *)LowerScreenShape, 0, pt, r, SHAPE_WIN_REL);
	}
}

// FUNCTION: GAMEMD 0x0072E730
void __fastcall Draw_Dialog_Backdrop(Surface * surface, Rect const * area, ConvertClass * convert, SHPStruct * shape800, SHPStruct * shape)
{
	Point2D pt(0, 0);
	Rect r = *area;
	if (r.Width > 0x320) {
		r.Width = (r.Width - 0x320) / 2 + 0x320;
	}
	if (r.Height > 0x258) {
		r.Height = (r.Height - 0x258) / 2 + 0x258;
	}
	pt.X = MainScreenRect->X;
	pt.Y = MainScreenRect->Y;
	if (VideoModeWidth == 0x280) {
		Draw_Shape(*surface, *convert, (ShapeSet const *)shape800, 0, pt, r, SHAPE_WIN_REL);
	} else {
		Draw_Shape(*surface, *convert, (ShapeSet const *)shape, 0, pt, r, SHAPE_WIN_REL);
	}
}

void __fastcall Draw_Interface_Frame(Surface * surface, Rect const * area, bool hide_button);

// FUNCTION: GAMEMD 0x0072E820
void __fastcall Fill_Surface_Rect(Surface * surface, Rect const * area, bool hide_button)
{
	Draw_Interface_Frame(surface, area, hide_button);
	Draw_Dialog_Backdrop(surface, area, ShellConverter, MainScreenShape640, MainScreenShape);
}

// FUNCTION: GAMEMD 0x0072E860
void __fastcall Draw_Side_Panel_Button(Surface * surface, Rect const * clip)
{
	Point2D pt(0, 0);
	pt.X = SidePanelButtonRect->X;
	pt.Y = SidePanelButtonRect->Y;
	Draw_Shape(*surface, *ShellConverter, (ShapeSet const *)SidePanelButtonShape, 0, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072E8C0
void __fastcall Draw_Side_Panel_Top(Surface * surface, Rect const * clip)
{
	Point2D pt(0, 0);
	pt.X = SidePanelTopRect->X;
	pt.Y = SidePanelTopRect->Y;
	Draw_Shape(*surface, *ShellConverter, (ShapeSet const *)SidePanelTopShape, 1, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072E920
void __fastcall Draw_Side_Score_Screen_Transition(Surface * surface, Rect const * clip)
{
	Rect const * position = MainScreenRect;
	Point2D pt(0, 0);
	int x = position->X;
	pt.X = x;
	pt.Y = position->Y;
	if (VideoModeWidth >= 800) {
		pt += Point2D(80, 0);
	}
	Draw_Shape(*surface, *SideScoreScreenConverter, (ShapeSet const *)SideScoreScreenTransitionShape, 0, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072E990
void __fastcall Draw_Side_Score_Screen_Backdrop(Surface * surface, Rect const * clip)
{
	Point2D pt(0, 0);
	pt.X = MainScreenRect->X;
	pt.Y = MainScreenRect->Y;
	Draw_Shape(*surface, *SideScoreScreenConverter, (ShapeSet const *)SideScoreScreenBackdropShape, 0, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072E9F0
void __fastcall Draw_Side_Score_Screen(Surface * surface, Rect const * clip)
{
	Draw_Interface_Borders(surface, clip);
	Draw_Interface_Frame(surface, clip, false);
	Draw_Side_Score_Screen_Backdrop(surface, clip);
}

// FUNCTION: GAMEMD 0x0072EA70
void __fastcall Draw_Multiplayer_Score_Screen_Backdrop(Surface * surface, Rect const * clip)
{
	Point2D pt(0, 0);
	pt.X = MainScreenRect->X;
	pt.Y = MainScreenRect->Y;
	Draw_Shape(*surface, *MultiplayerScoreScreenConverter, (ShapeSet const *)MultiplayerScoreScreenBackdropShape, 0, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072EAD0
void __fastcall Draw_Multiplayer_Score_Screen(Surface * surface, Rect const * clip)
{
	Draw_Interface_Borders(surface, clip);
	Draw_Interface_Frame(surface, clip, false);
	Draw_Multiplayer_Score_Screen_Backdrop(surface, clip);
}

// FUNCTION: GAMEMD 0x0072EB50
void Load_Interface_Shapes(void)
{
	OwnerDraw::SmallButtonAnimShape = (SHPStruct *)FileSystem::LoadWholeFileEx(SmallButtonAnimSHP, SmallButtonAnimShapeAllocated);
	SidePanelButtonShape = (SHPStruct *)FileSystem::LoadWholeFileEx(SidePanelButtonSHP, SidePanelButtonShapeAllocated);
	SidePanelTopTransitionShape = (SHPStruct *)FileSystem::LoadWholeFileEx(SidePanelTopTransitionSHP, SidePanelTopTransitionShapeAllocated);
	MainScreenShape640 = (SHPStruct *)FileSystem::LoadWholeFileEx(MainScreen640SHP, MainScreenShape640Allocated);
	MainScreenShape = (SHPStruct *)FileSystem::LoadWholeFileEx(MainScreenSHP, MainScreenShapeAllocated);
	SidePanelTopShape = (SHPStruct *)FileSystem::LoadWholeFileEx(SidePanelTopSHP, SidePanelTopShapeAllocated);
	SidePanelTileShape = (SHPStruct *)FileSystem::LoadWholeFileEx(SidePanelTileSHP, SidePanelTileShapeAllocated);
	SidePanelBottomShape = (SHPStruct *)FileSystem::LoadWholeFileEx(SidePanelBottomSHP, SidePanelBottomShapeAllocated);
	LowerScreenShape640 = (SHPStruct *)FileSystem::LoadWholeFileEx(LowerScreen640SHP, LowerScreenShape640Allocated);
	LowerScreenShape = (SHPStruct *)FileSystem::LoadWholeFileEx(LowerScreenSHP, LowerScreenShapeAllocated);
}

// FUNCTION: GAMEMD 0x0072EC30
void Load_Interface_Palettes(void)
{
	Load_Art_Palette(ShellPAL, &ShellPalette, &ShellConverter);
	Load_Art_Palette(Shell2PAL, &Shell2Palette, &Shell2Converter);
	Load_Art_Palette(SmallButtonAnimPAL, &SmallButtonAnimPalette, &SmallButtonAnimConverter);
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
		? MainScreenShape640->Get_Width() : MainScreenShape->Get_Width();
	int h = small_height
		? MainScreenShape640->Get_Height() : MainScreenShape->Get_Height();
	MainScreenRect = new Rect(left, top, w, h);

	int tw = SidePanelTopShape->Get_Width();
	int th = SidePanelTopShape->Get_Height();
	int x = right - tw;
	SidePanelTopRect = new Rect(x, top, tw, th);

	int wh = SidePanelTopTransitionShape->Get_Height();
	SidePanelTopTransitionRect = new Rect(x, top, tw, wh);

	int by = SidePanelTopRect->Height + top;
	int bh = SidePanelTileShape->Get_Height();
	SidePanelTileRect = new Rect(x, by, tw, bh);

	int aw = OwnerDraw::SmallButtonAnimShape->Get_Width();
	int ah = OwnerDraw::SmallButtonAnimShape->Get_Height();
	int ax = SidePanelTileRect->Width - aw + SidePanelTileRect->X;
	int ay = SidePanelTileRect->Y;
	SmallButtonAnimRect = new Rect(ax, ay, aw, ah);

	int mw = SidePanelButtonShape->Get_Width();
	int mh = SidePanelButtonShape->Get_Height();
	int my = SidePanelTileRect->Height + SidePanelTileRect->Y - mh;
	SidePanelButtonRect = new Rect(right - mw, my, mw, mh);

	SidePanelTileCount =
		(span - SidePanelTopRect->Height) / SidePanelTileRect->Height;
	int offset = SidePanelTileRect->Height * SidePanelTileCount;
	int used = SidePanelTopRect->Height + offset;
	int ly = SidePanelTileRect->Y + offset;
	int lw = SidePanelBottomShape->Get_Width();
	SidePanelBottomRect = new Rect(right - lw, ly, lw, span - used);

	int sw = small_width
		? LowerScreenShape640->Get_Width() : LowerScreenShape->Get_Width();
	int sh = small_height
		? LowerScreenShape640->Get_Height() : LowerScreenShape->Get_Height();
	LowerScreenRect = new Rect(left, bottom - sh, sw, sh);
}

// FUNCTION: GAMEMD 0x0072EF60
void Free_Interface_Shapes(void)
{
	if (SmallButtonAnimShapeAllocated) {
		if (OwnerDraw::SmallButtonAnimShape) {
			delete OwnerDraw::SmallButtonAnimShape;
		}
		SmallButtonAnimShapeAllocated = false;
	}
	OwnerDraw::SmallButtonAnimShape = NULL;
	if (SidePanelButtonShapeAllocated) {
		if (SidePanelButtonShape) {
			delete SidePanelButtonShape;
		}
		SidePanelButtonShapeAllocated = false;
	}
	SidePanelButtonShape = NULL;
	if (SidePanelTopTransitionShapeAllocated) {
		if (SidePanelTopTransitionShape) {
			delete SidePanelTopTransitionShape;
		}
		SidePanelTopTransitionShapeAllocated = false;
	}
	SidePanelTopTransitionShape = NULL;
	if (MainScreenShape640Allocated) {
		if (MainScreenShape640) {
			delete MainScreenShape640;
		}
		MainScreenShape640Allocated = false;
	}
	MainScreenShape640 = NULL;
	if (MainScreenShapeAllocated) {
		if (MainScreenShape) {
			delete MainScreenShape;
		}
		MainScreenShapeAllocated = false;
	}
	MainScreenShape = NULL;
	if (SidePanelTopShapeAllocated) {
		if (SidePanelTopShape) {
			delete SidePanelTopShape;
		}
		SidePanelTopShapeAllocated = false;
	}
	SidePanelTopShape = NULL;
	if (SidePanelTileShapeAllocated) {
		if (SidePanelTileShape) {
			delete SidePanelTileShape;
		}
		SidePanelTileShapeAllocated = false;
	}
	SidePanelTileShape = NULL;
	if (SidePanelBottomShapeAllocated) {
		if (SidePanelBottomShape) {
			delete SidePanelBottomShape;
		}
		SidePanelBottomShapeAllocated = false;
	}
	SidePanelBottomShape = NULL;
	if (LowerScreenShape640Allocated) {
		if (LowerScreenShape640) {
			delete LowerScreenShape640;
		}
		LowerScreenShape640Allocated = false;
	}
	LowerScreenShape640 = NULL;
	if (LowerScreenShapeAllocated) {
		if (LowerScreenShape) {
			delete LowerScreenShape;
		}
		LowerScreenShapeAllocated = false;
	}
	LowerScreenShape = NULL;
}

// FUNCTION: GAMEMD 0x0072F140
void Free_Interface_Palettes(void)
{
	if (ShellPalette) {
		delete ShellPalette;
		ShellPalette = NULL;
	}
	if (ShellConverter) {
		delete ShellConverter;
		ShellConverter = NULL;
	}
	if (Shell2Palette) {
		delete Shell2Palette;
		Shell2Palette = NULL;
	}
	if (Shell2Converter) {
		delete Shell2Converter;
		Shell2Converter = NULL;
	}
	if (SmallButtonAnimPalette) {
		delete SmallButtonAnimPalette;
		SmallButtonAnimPalette = NULL;
	}
	if (SmallButtonAnimConverter) {
		delete SmallButtonAnimConverter;
		SmallButtonAnimConverter = NULL;
	}
}

#include "scenario.h"
void __fastcall Layout_Sidebar_Art(int width, int height);
void Load_Sidebar_Shapes(void);
void Load_Sidebar_Palettes(void);

// FUNCTION: GAMEMD 0x0072F1D0
void Free_Interface_Rects(void)
{
	delete SmallButtonAnimRect;
	SmallButtonAnimRect = NULL;
	delete SidePanelButtonRect;
	SidePanelButtonRect = NULL;
	delete SidePanelTopTransitionRect;
	SidePanelTopTransitionRect = NULL;
	delete MainScreenRect;
	MainScreenRect = NULL;
	delete SidePanelTopRect;
	SidePanelTopRect = NULL;
	delete SidePanelTileRect;
	SidePanelTileRect = NULL;
	delete SidePanelBottomRect;
	SidePanelBottomRect = NULL;
	delete LowerScreenRect;
	LowerScreenRect = NULL;
}

// FUNCTION: GAMEMD 0x0072F270
void Load_Sidebar_Art(void)
{
	Load_Sidebar_Shapes();
	Load_Sidebar_Palettes();
	Layout_Sidebar_Art(Options.ScreenWidth, Options.ScreenHeight);
	SidebarArtLoaded = true;
}

// FUNCTION: GAMEMD 0x0072F330
void Free_Sidebar_Art(void)
{
	Free_Sidebar_Shapes();
	Free_Sidebar_Palettes();
	Free_Sidebar_Rects();
	SidebarArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072F350
void Reload_Sidebar_Art(void)
{
	Free_Sidebar_Art();
	Load_Sidebar_Art();
}

// FUNCTION: GAMEMD 0x0072F430
bool Is_Sidebar_Art_Loaded(void)
{
	return SidebarArtLoaded;
}

// FUNCTION: GAMEMD 0x0072F440
void __fastcall Select_Tooltip_Color(int index)
{
	if (index == 0) {
		TooltipColor = TooltipColorAllied;
	} else if (index == 1) {
		TooltipColor = TooltipColorSoviet;
	} else {
		TooltipColor = TooltipColorYuri;
	}
}

// FUNCTION: GAMEMD 0x0072F4A0
PaletteClass * Get_Sidebar_Palette(void)
{
	return SidebarPalette;
}

namespace OwnerDraw { ConvertClass * GetSideButtonConvert(void); }

// FUNCTION: GAMEMD 0x0072F4B0
ConvertClass * OwnerDraw::GetSideButtonConvert(void)
{
	return SidebarConverter;
}

// FUNCTION: GAMEMD 0x0072F4C0
PaletteClass * Get_Yuri_Flag_Palette(void)
{
	return YuriFlagPalette;
}

// FUNCTION: GAMEMD 0x0072F4D0
ConvertClass * Get_Yuri_Flag_Converter(void)
{
	return YuriFlagConverter;
}

// FUNCTION: GAMEMD 0x0072F4E0
PaletteClass * Get_Observer_Palette(void)
{
	return ObserverPalette;
}

// FUNCTION: GAMEMD 0x0072F4F0
ConvertClass * Get_Observer_Converter(void)
{
	return ObserverConverter;
}

// FUNCTION: GAMEMD 0x0072F500
PaletteClass * Get_Radar_Palette(void)
{
	return RadarPalette;
}

// FUNCTION: GAMEMD 0x0072F510
ConvertClass * Get_Radar_Converter(void)
{
	return RadarConverter;
}

// FUNCTION: GAMEMD 0x0072F520
PaletteClass * Get_UI_Background_Palette(void)
{
	return UIBackgroundPalette;
}

// FUNCTION: GAMEMD 0x0072F530
ConvertClass * Get_UI_Background_Converter(void)
{
	return UIBackgroundConverter;
}

SHPStruct * RadarFrameShape;
SHPStruct * Side2BShape;
SHPStruct * CommandBarSpacerShape;
SHPStruct * SideAddonShape;
SHPStruct * UIBackgroundShape1024;
SHPStruct * RadarAnimShape;
SHPStruct * Side1Shape;
SHPStruct * Side3Shape;
SHPStruct * CommandBarThumbShape;
SHPStruct * CommandBarTileShape;
SHPStruct * CommandBarRightCapShape;
SHPStruct * UIBackgroundShape800;
SHPStruct * UIBackgroundShape640;
SHPStruct * Side2Shape;
SHPStruct * CreditsTabShape;
namespace OwnerDraw { SHPStruct * SideButtonShape; }

extern Rect VisibleRect;
Rect __fastcall Get_Title_Screen_Area(void);
int Side2Count;
int CommandBarTileCount;

// FUNCTION: GAMEMD 0x0072F540
void __fastcall Draw_Sidebar_Art(Surface * surface, Rect const * area, bool command_bar_open)
{
	if (!SidebarArtLoaded) {
		Load_Sidebar_Art();
	}
	surface->Fill(0);
	Point2D pt(0, 0);
	pt.X = UIBackgroundRect->X;
	pt.Y = UIBackgroundRect->Y;
	if (VideoModeWidth == 0x280) {
		Draw_Shape(*surface, *Get_UI_Background_Converter(), (ShapeSet const *)UIBackgroundShape640, 0, pt, *area, SHAPE_WIN_REL);
	} else if (VideoModeWidth == 0x320) {
		Draw_Shape(*surface, *Get_UI_Background_Converter(), (ShapeSet const *)UIBackgroundShape800, 0, pt, *area, SHAPE_WIN_REL);
	} else {
		Draw_Shape(*surface, *Get_UI_Background_Converter(), (ShapeSet const *)UIBackgroundShape1024, 0, pt, *area, SHAPE_WIN_REL);
	}
	pt.X = CreditsTabRect->X;
	pt.Y = CreditsTabRect->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)CreditsTabShape, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = RadarFrameRect->X;
	pt.Y = RadarFrameRect->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)RadarFrameShape, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = RadarAnimRect->X;
	pt.Y = RadarAnimRect->Y;
	Draw_Shape(*surface, *Get_Radar_Converter(), (ShapeSet const *)RadarAnimShape, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = Side1Rect->X;
	pt.Y = Side1Rect->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)Side1Shape, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = Side2Rect->X;
	pt.Y = Side2Rect->Y;
	for (int i = 0; i < Side2Count; i++) {
		Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)Side2BShape, 0, pt, *area, SHAPE_WIN_REL);
		pt.Y += Side2Rect->Height;
	}
	pt.X = Side3Rect->X;
	pt.Y = Side3Rect->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)Side3Shape, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = SideAddonRect->X;
	pt.Y = SideAddonRect->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)SideAddonShape, 0, pt, *area, SHAPE_WIN_REL);
	Rect clip = *area;
	Rect vis = Get_Title_Screen_Area();
	clip.Width = vis.Width;
	pt.X = CommandBarSpacerRect->X;
	pt.Y = CommandBarSpacerRect->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)CommandBarSpacerShape, 0, pt, clip, SHAPE_WIN_REL);
	if (command_bar_open) {
		pt.X = CommandBarThumbOpenRect->X;
		pt.Y = CommandBarThumbOpenRect->Y;
		Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)CommandBarThumbShape, 2, pt, *area, SHAPE_WIN_REL);
		pt.X = CommandBarTileRect->X;
		pt.Y = CommandBarTileRect->Y;
		for (int j = 0; j < CommandBarTileCount; j++) {
			Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)CommandBarTileShape, 0, pt, *area, SHAPE_WIN_REL);
			pt.X += CommandBarTileRect->Width;
		}
	} else {
		pt.X = CommandBarThumbClosedRect->X;
		pt.Y = CommandBarThumbClosedRect->Y;
		Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)CommandBarThumbShape, 2, pt, *area, SHAPE_WIN_REL);
	}
	pt.X = CommandBarRightCapRect->X;
	pt.Y = CommandBarRightCapRect->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)CommandBarRightCapShape, 0, pt, *area, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072FA10
void Load_Sidebar_Shapes(void)
{
	if (Scen->PlayerSideIndex == SIDE_CIVILIAN) {
		RadarAnimShape = (SHPStruct *)FileSystem::LoadWholeFileEx(YuriRadarAnimSHP, RadarAnimShapeAllocated);
		UIBackgroundShape800 = (SHPStruct *)FileSystem::LoadWholeFileEx(YuriUIBackground800SHP, UIBackgroundShape800Allocated);
		UIBackgroundShape640 = (SHPStruct *)FileSystem::LoadWholeFileEx(YuriUIBackground640SHP, UIBackgroundShape640Allocated);
		UIBackgroundShape1024 = (SHPStruct *)FileSystem::LoadWholeFileEx(YuriUIBackground1024SHP, UIBackgroundShape1024Allocated);
	} else {
		RadarAnimShape = (SHPStruct *)FileSystem::LoadWholeFileEx(RadarAnimSHP, RadarAnimShapeAllocated);
		UIBackgroundShape800 = (SHPStruct *)FileSystem::LoadWholeFileEx(UIBackground800SHP, UIBackgroundShape800Allocated);
		UIBackgroundShape640 = (SHPStruct *)FileSystem::LoadWholeFileEx(UIBackground640SHP, UIBackgroundShape640Allocated);
		UIBackgroundShape1024 = (SHPStruct *)FileSystem::LoadWholeFileEx(UIBackground1024SHP, UIBackgroundShape1024Allocated);
	}
	OwnerDraw::SideButtonShape = (SHPStruct *)FileSystem::LoadWholeFileEx(SideButtonSHP, SideButtonShapeAllocated);
	CreditsTabShape = (SHPStruct *)FileSystem::LoadWholeFileEx(CreditsTabSHP, CreditsTabShapeAllocated);
	RadarFrameShape = (SHPStruct *)FileSystem::LoadWholeFileEx(RadarFrameSHP, RadarFrameShapeAllocated);
	Side1Shape = (SHPStruct *)FileSystem::LoadWholeFileEx(Side1SHP, Side1ShapeAllocated);
	Side2Shape = (SHPStruct *)FileSystem::LoadWholeFileEx(Side2SHP, Side2ShapeAllocated);
	Side2BShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Side2BSHP, Side2BShapeAllocated);
	Side3Shape = (SHPStruct *)FileSystem::LoadWholeFileEx(Side3SHP, Side3ShapeAllocated);
	SideAddonShape = (SHPStruct *)FileSystem::LoadWholeFileEx(SideAddonSHP, SideAddonShapeAllocated);
	CommandBarSpacerShape = (SHPStruct *)FileSystem::LoadWholeFileEx(CommandBarSpacerSHP, CommandBarSpacerShapeAllocated);
	CommandBarThumbShape = (SHPStruct *)FileSystem::LoadWholeFileEx(CommandBarThumbSHP, CommandBarThumbShapeAllocated);
	CommandBarTileShape = (SHPStruct *)FileSystem::LoadWholeFileEx(CommandBarTileSHP, CommandBarTileShapeAllocated);
	CommandBarRightCapShape = (SHPStruct *)FileSystem::LoadWholeFileEx(CommandBarRightCapSHP, CommandBarRightCapShapeAllocated);
}

// FUNCTION: GAMEMD 0x0072FBC0
void Load_Sidebar_Palettes(void)
{
	if (Scen->PlayerSideIndex == SIDE_CIVILIAN) {
		Load_Art_Palette(YuriUIBackgroundPAL, &UIBackgroundPalette, &UIBackgroundConverter);
		Load_Art_Palette(YuriRadarPAL, &RadarPalette, &RadarConverter);
	} else {
		Load_Art_Palette(RadarPAL, &RadarPalette, &RadarConverter);
		Load_Art_Palette(UIBackgroundPAL, &UIBackgroundPalette, &UIBackgroundConverter);
	}
	Load_Art_Palette(SidebarPAL, &SidebarPalette, &SidebarConverter);
	Load_Art_Palette(ObserverPAL, &ObserverPalette, &ObserverConverter);
	Load_Art_Palette(YuriFlagPAL, &YuriFlagPalette, &YuriFlagConverter);
}

extern int Side2Count;
extern int CommandBarTileCount;
int CommandBarThumbOpenX;
int CommandBarThumbClosedX;
int CommandBarThumbTravel;

// FUNCTION: GAMEMD 0x0072FC60
void __fastcall Layout_Sidebar_Art(int width, int height)
{
	int x0 = width;
	SHPStruct * shape;
	if (width == 0x280) {
		shape = UIBackgroundShape640;
	} else {
		shape = UIBackgroundShape800;
		if (width != 0x320) {
			shape = UIBackgroundShape1024;
		}
	}
	int w = shape->Width;
	int h = shape->Height;
	UIBackgroundRect = new Rect(0, 0, w, h);
	w = CreditsTabShape->Width;
	h = CreditsTabShape->Height;
	x0 -= w;
	CreditsTabRect = new Rect(x0, 0, w, h);
	int h2 = RadarFrameShape->Height;
	RadarFrameRect = new Rect(x0, h, w, h2);
	h += h2;
	h2 = RadarAnimShape->Height;
	RadarAnimRect = new Rect(x0, h, w, h2);
	h += h2;
	h2 = Side1Shape->Height;
	Side1Rect = new Rect(x0, h, w, h2);
	h += h2;
	h2 = Side2Shape->Height;
	Side2Rect = new Rect(x0, h, w, h2);
	h2 = Side3Shape->Height;
	Side3Rect = new Rect(x0, h, w, h2);
	h2 = SideAddonShape->Height;
	SideAddonRect = new Rect(x0, h, w, h2);
	Side2Count = (height - Side3Rect->Height - Side1Rect->Height - RadarAnimRect->Height - RadarFrameRect->Height - CreditsTabRect->Height) / Side2Rect->Height;
	h += Side2Rect->Height * Side2Count;
	Side3Rect->Y = h;
	SideAddonRect->Y = Side3Rect->Height + h;
	int bottom = height - 0x20;
	int bar = Get_Tactical_Area().Width;
	CommandBarRect = new Rect(0, bottom, bar, 0x20);
	w = CommandBarSpacerShape->Width;
	h = CommandBarSpacerShape->Height;
	CommandBarSpacerRect = new Rect(0, bottom, w, h);
	w = CommandBarThumbShape->Width;
	h = CommandBarThumbShape->Height;
	CommandBarThumbOpenRect = new Rect(0, bottom, w, h);
	CommandBarThumbClosedRect = new Rect(0, bottom, w, h);
	w = CommandBarTileShape->Width;
	h = CommandBarTileShape->Height;
	CommandBarTileRect = new Rect(0, bottom, w, h);
	w = CommandBarRightCapShape->Width;
	h = CommandBarRightCapShape->Height;
	CommandBarRightCapRect = new Rect(0, bottom, w, h);
	CommandBarTileCount = (width - CommandBarThumbOpenRect->Width - CreditsTabRect->Width - CommandBarRightCapRect->Width) / CommandBarTileRect->Width;
	int x = CreditsTabRect->X - CommandBarRightCapRect->Width;
	CommandBarRightCapRect->X = x;
	x -= CommandBarTileRect->Width * CommandBarTileCount;
	CommandBarTileRect->X = x;
	x -= CommandBarThumbOpenRect->Width;
	CommandBarThumbOpenRect->X = x;
	CommandBarThumbOpenX = x;
	x = CommandBarRightCapRect->X - CommandBarThumbClosedRect->Width;
	CommandBarThumbClosedRect->X = x;
	CommandBarThumbClosedX = x;
	CommandBarThumbTravel = CommandBarRightCapRect->X - CommandBarThumbOpenRect->Width - CommandBarThumbOpenRect->X;
	int rx = RadarFrameRect->X;
	int ry = RadarFrameRect->Y;
	int rw = RadarFrameRect->Width;
	int rh = RadarAnimRect->Height + RadarFrameRect->Height;
	RadarAreaRect = new Rect(rx, ry, rw, rh);
	rx = Side1Rect->X;
	ry = Side1Rect->Y;
	rw = Side1Rect->Width;
	rh = Side2Rect->Height * Side2Count + Side3Rect->Height + Side1Rect->Height;
	SideStripRect = new Rect(rx, ry, rw, rh);
}

// FUNCTION: GAMEMD 0x00730100
void Free_Sidebar_Shapes(void)
{
	if (SideButtonShapeAllocated) {
		if (OwnerDraw::SideButtonShape) {
			delete OwnerDraw::SideButtonShape;
		}
		SideButtonShapeAllocated = false;
	}
	OwnerDraw::SideButtonShape = NULL;
	if (UIBackgroundShape640Allocated) {
		if (UIBackgroundShape640) {
			delete UIBackgroundShape640;
		}
		UIBackgroundShape640Allocated = false;
	}
	UIBackgroundShape640 = NULL;
	if (UIBackgroundShape800Allocated) {
		if (UIBackgroundShape800) {
			delete UIBackgroundShape800;
		}
		UIBackgroundShape800Allocated = false;
	}
	UIBackgroundShape800 = NULL;
	if (UIBackgroundShape1024Allocated) {
		if (UIBackgroundShape1024) {
			delete UIBackgroundShape1024;
		}
		UIBackgroundShape1024Allocated = false;
	}
	UIBackgroundShape1024 = NULL;
	if (CreditsTabShapeAllocated) {
		if (CreditsTabShape) {
			delete CreditsTabShape;
		}
		CreditsTabShapeAllocated = false;
	}
	CreditsTabShape = NULL;
	if (RadarFrameShapeAllocated) {
		if (RadarFrameShape) {
			delete RadarFrameShape;
		}
		RadarFrameShapeAllocated = false;
	}
	RadarFrameShape = NULL;
	if (RadarAnimShapeAllocated) {
		if (RadarAnimShape) {
			delete RadarAnimShape;
		}
		RadarAnimShapeAllocated = false;
	}
	RadarAnimShape = NULL;
	if (Side1ShapeAllocated) {
		if (Side1Shape) {
			delete Side1Shape;
		}
		Side1ShapeAllocated = false;
	}
	Side1Shape = NULL;
	if (Side2ShapeAllocated) {
		if (Side2Shape) {
			delete Side2Shape;
		}
		Side2ShapeAllocated = false;
	}
	Side2Shape = NULL;
	if (Side2BShapeAllocated) {
		if (Side2BShape) {
			delete Side2BShape;
		}
		Side2BShapeAllocated = false;
	}
	Side2BShape = NULL;
	if (Side3ShapeAllocated) {
		if (Side3Shape) {
			delete Side3Shape;
		}
		Side3ShapeAllocated = false;
	}
	Side3Shape = NULL;
	if (SideAddonShapeAllocated) {
		if (SideAddonShape) {
			delete SideAddonShape;
		}
		SideAddonShapeAllocated = false;
	}
	SideAddonShape = NULL;
	if (CommandBarSpacerShapeAllocated) {
		if (CommandBarSpacerShape) {
			delete CommandBarSpacerShape;
		}
		CommandBarSpacerShapeAllocated = false;
	}
	CommandBarSpacerShape = NULL;
	if (CommandBarThumbShapeAllocated) {
		if (CommandBarThumbShape) {
			delete CommandBarThumbShape;
		}
		CommandBarThumbShapeAllocated = false;
	}
	CommandBarThumbShape = NULL;
	if (CommandBarTileShapeAllocated) {
		if (CommandBarTileShape) {
			delete CommandBarTileShape;
		}
		CommandBarTileShapeAllocated = false;
	}
	CommandBarTileShape = NULL;
	if (CommandBarRightCapShapeAllocated) {
		if (CommandBarRightCapShape) {
			delete CommandBarRightCapShape;
		}
		CommandBarRightCapShapeAllocated = false;
	}
	CommandBarRightCapShape = NULL;
}

// FUNCTION: GAMEMD 0x00730400
void Free_Sidebar_Palettes(void)
{
	if (YuriFlagPalette) {
		delete YuriFlagPalette;
		YuriFlagPalette = NULL;
	}
	Uncache_Shape(YuriFlagPAL);
	if (YuriFlagConverter) {
		delete YuriFlagConverter;
		YuriFlagConverter = NULL;
	}
	if (ObserverPalette) {
		delete ObserverPalette;
		ObserverPalette = NULL;
	}
	Uncache_Shape(ObserverPAL);
	if (ObserverConverter) {
		delete ObserverConverter;
		ObserverConverter = NULL;
	}
	if (RadarPalette) {
		delete RadarPalette;
		RadarPalette = NULL;
	}
	Uncache_Shape(RadarPAL);
	if (RadarConverter) {
		delete RadarConverter;
		RadarConverter = NULL;
	}
	if (SidebarPalette) {
		delete SidebarPalette;
		SidebarPalette = NULL;
	}
	Uncache_Shape(SidebarPAL);
	if (SidebarConverter) {
		delete SidebarConverter;
		SidebarConverter = NULL;
	}
	if (UIBackgroundPalette) {
		delete UIBackgroundPalette;
		UIBackgroundPalette = NULL;
	}
	Uncache_Shape(UIBackgroundPAL);
	if (UIBackgroundConverter) {
		delete UIBackgroundConverter;
		UIBackgroundConverter = NULL;
	}
}

// FUNCTION: GAMEMD 0x00730530
void Free_Sidebar_Rects(void)
{
	delete UIBackgroundRect;
	UIBackgroundRect = NULL;
	delete CreditsTabRect;
	CreditsTabRect = NULL;
	delete RadarFrameRect;
	RadarFrameRect = NULL;
	delete RadarAnimRect;
	RadarAnimRect = NULL;
	delete RadarAreaRect;
	RadarAreaRect = NULL;
	delete Side1Rect;
	Side1Rect = NULL;
	delete Side2Rect;
	Side2Rect = NULL;
	delete Side3Rect;
	Side3Rect = NULL;
	delete SideAddonRect;
	SideAddonRect = NULL;
	delete SideStripRect;
	SideStripRect = NULL;
	delete CommandBarRect;
	CommandBarRect = NULL;
	delete CommandBarSpacerRect;
	CommandBarSpacerRect = NULL;
	delete CommandBarThumbOpenRect;
	CommandBarThumbOpenRect = NULL;
	delete CommandBarThumbClosedRect;
	CommandBarThumbClosedRect = NULL;
	delete CommandBarTileRect;
	CommandBarTileRect = NULL;
	delete CommandBarRightCapRect;
	CommandBarRightCapRect = NULL;
}

// FUNCTION: GAMEMD 0x00730660
void Reload_Sidebar_Shapes(void)
{
	Free_Sidebar_Shapes();
	Load_Sidebar_Shapes();
}

// FUNCTION: GAMEMD 0x00730670
void Reload_Sidebar_Palettes(void)
{
	Free_Sidebar_Palettes();
	Load_Sidebar_Palettes();
}

// FUNCTION: GAMEMD 0x00730720
void __fastcall Relayout_Sidebar_Art(int width, int height)
{
	Free_Sidebar_Rects();
	Layout_Sidebar_Art(width, height);
}

// FUNCTION: GAMEMD 0x00730740
int Get_Screen_Width(void)
{
	return Options.ScreenWidth;
}

// FUNCTION: GAMEMD 0x00730750
int Get_Screen_Height(void)
{
	return Options.ScreenHeight;
}

extern Rect VisibleRect;
