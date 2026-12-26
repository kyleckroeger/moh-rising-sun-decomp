// AI-assisted reconstruction from GR8E69 drivecheck.cpp: polling the disc drive, its error messages and changing discs.
// Function and variable names come from the symbol table; locals and DiscDriveState's names are inferred, the latter from
// the messages.
#include <stdio.h>
#include <dolphin/dvd.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXLighting.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXTev.h>
#include <dolphin/gx/GXTexture.h>
#include <dolphin/gx/GXTransform.h>
#include <dolphin/mtx.h>
#include <dolphin/os/OSFont.h>
#include "MohLoader.h"

enum DiscDriveState {
    DiscDriveOk,
    DiscDriveBusy,
    DiscDriveCoverOpen,
    DiscDriveNeedsDisc1,
    DiscDriveNeedsDisc2,
    DiscDriveReadError
};
struct DiscErrorMessage {
    const char *lines[4];
};

extern "C" {
unsigned char OSGetLanguage();
void VIWaitForRetrace();
}
void TEMP_DisplayMessage(const char *, const char *, const char *, const char *);
void DiscErrorCleared();
DiscDriveState CheckDiscDriveStatus();

DiscErrorMessage DiscErrorMsg_English[] = {
    {{"", "", "", ""}},
    {{"", "", "", ""}},
    {{"The Disc Cover is open.", "If you want to continue the game,", "please close the Disc Cover.", ""}},
    {{"Please insert the", "Medal of Honor\x99 Rising Sun", "Game Disc 1.", ""}},
    {{"Please insert the", "Medal of Honor\x99 Rising Sun", "Game Disc 2.", ""}},
    {{"The Game Disc could not be read.", "Please read the Nintendo GameCube\x99", "Instruction Booklet for more information.", ""}},
};
DiscErrorMessage DiscErrorMsg_French[] = {
    {{"", "", "", ""}},
    {{"", "", "", ""}},
    {{"Le couvercle est ouvert.", "Pour continuer \xe0 jouer,", "veuillez fermer le couvercle.", ""}},
    {{"Veuillez ins\xe9rez le", "disque 1 de", "Medal of Honor\x99 : Soleil Levant.", ""}},
    {{"Veuillez ins\xe9rez le", "disque 2 de", "Medal of Honor\x99 : Soleil Levant.", ""}},
    {{"La lecture du disque a \xe9" "chou\xe9.", "Veuillez vous r\xe9" "f\xe9rer au manuel", "d'instructions Nintendo GameCube\x99", "pour de plus amples informations."}},
};
DiscErrorMessage DiscErrorMsg_German[] = {
    {{"", "", "", ""}},
    {{"", "", "", ""}},
    {{"Der Disc-Deckel ist ge\xf6" "ffnet.", "Bitte den Disc-Deckel schlie\xdf" "en,", "um mit dem Spiel fortzufahren.", ""}},
    {{"Bitte die", "Medal of Honor\x99 Rising Sun", "Game Disc 1 einlegen.", ""}},
    {{"Bitte die", "Medal of Honor\x99 Rising Sun", "Game Disc 2 einlegen.", ""}},
    {{"Diese Game Disc kann nicht gelesen werden.", "Bitte lesen Sie die Bedienungsanleitung", "des Nintendo GameCube, um weitere", "Informationen zu erhalten."}},
};
DiscErrorMessage DiscErrorMsg_Spanish[] = {
    {{"", "", "", ""}},
    {{"", "", "", ""}},
    {{"La tapa est\xe1 abierta.", "Si quieres seguir jugando,", "debes cerrar la tapa.", ""}},
    {{"Coloca", "Medal of Honor\x99 Rising Sun", "Disco 1", ""}},
    {{"Coloca", "Medal of Honor\x99 Rising Sun", "Disco 2", ""}},
    {{"No se puede leer el disco.", "Consulta el manual de", "instrucciones de Nintendo GameCube\x99", "para obtener m\xe1s informaci\xf3n."}},
};
DiscErrorMessage DiscErrorMsg_Italian[] = {
    {{"", "", "", ""}},
    {{"", "", "", ""}},
    {{"Il coperchio del disco \xe8 aperto.", "Se vuoi continuare a giocare", "chiudi il coperchio del disco.", ""}},
    {{"Inserisci il", "disco di gioco 1 di", "Medal of Honor\x99 Rising Sun", ""}},
    {{"Inserisci il", "disco di gioco 2 di", "Medal of Honor\x99 Rising Sun", ""}},
    {{"Impossibile leggere il disco di gioco.", "Consulta il manuale d'istruzioni del", "NINTENDO GAMECUBE", "per ulteriori indicazioni."}},
};
DiscErrorMessage DiscErrorMsg_Dutch[] = {
    {{"", "", "", ""}},
    {{"", "", "", ""}},
    {{"De disc-deksel is open.", "Sluit de disc-deksel", "als je verder wilt spelen.", ""}},
    {{"Plaats", "spel-disc 1 van", "Medal of Honor\x99 Rising Sun", ""}},
    {{"Plaats", "spel-disc 2 van", "Medal of Honor\x99 Rising Sun", ""}},
    {{"De spel-disc kon niet worden gelezen.", "Lees de Nintendo GameCube\x99-", "handleiding voor meer informatie.", ""}},
};

// Each table has one four-line message per state.
#define SHOW(table) TEMP_DisplayMessage(table[state].lines[0], table[state].lines[1], table[state].lines[2], table[state].lines[3])
void DisplayMessage(DiscDriveState state) {
    switch ((signed char)OSGetLanguage()) {
    case 0:
        SHOW(DiscErrorMsg_English);
        break;
    case 3:
        SHOW(DiscErrorMsg_Spanish);
        break;
    case 4:
        SHOW(DiscErrorMsg_Italian);
        break;
    case 1:
        SHOW(DiscErrorMsg_German);
        break;
    case 2:
        SHOW(DiscErrorMsg_French);
        break;
    case 5:
        SHOW(DiscErrorMsg_Dutch);
        break;
    default:
        SHOW(DiscErrorMsg_English);
        break;
    }
}

int CheckDiscDriveSyncTask(int, int) {
    bool previous = false;
    bool current;
    bool settled;
    do {
        DiscDriveState state = CheckDiscDriveStatus();
        MohLoaderGc *loader = MohLoaderGc::InstanceGc();
        if (loader->IsResetConsoleRequested())
            loader->ResetConsole();
        settled = (unsigned int)state <= DiscDriveBusy;
        current = previous | !settled;
        VIWaitForRetrace();
        previous = current;
    } while (!settled);
    if (current)
        DiscErrorCleared();
    return 0;
}

DiscDriveState CheckDiscDriveStatus() {
    static DiscDriveState laststate = DiscDriveOk;
    DiscDriveState state;
    switch ((unsigned int)DVDGetDriveStatus()) {
    case 1:
    case 2:
    case 7:
    case 8:
        state = DiscDriveBusy;
        break;
    case 5:
        state = DiscDriveCoverOpen;
        break;
    case 4:
    case 6: {
        state = DiscDriveNeedsDisc1;
        if (DVDGetCurrentDiskID()->diskNumber == 1)
            state = DiscDriveNeedsDisc2;
        break;
    }
    case 11:
        state = DiscDriveReadError;
        break;
    case 0xffffffff:
        for (;;)
            ;
    case 0:
    case 9:
    case 10:
    default:
        state = DiscDriveOk;
        break;
    }
    if (state == DiscDriveBusy) {
        if ((unsigned int)(laststate - 3) <= 1)
            state = laststate;
    } else
        laststate = state;
    if ((unsigned int)state > 1)
        DisplayMessage(state);
    return state;
}

DiscDriveState CheckDiscChangeStatus() {
    DiscDriveState state;
    switch ((unsigned int)DVDGetDriveStatus()) {
    case 1:
    case 8:
        state = DiscDriveBusy;
        break;
    case 5:
        state = DiscDriveCoverOpen;
        break;
    case 2:
    case 4:
    case 6:
    case 7:
        state = DiscDriveNeedsDisc1;
        if (DVDGetCurrentDiskID()->diskNumber == 0)
            state = DiscDriveNeedsDisc2;
        break;
    case 11:
        state = DiscDriveReadError;
        break;
    case 0xffffffff:
        for (;;)
            ;
    case 0:
    case 9:
    case 10:
    default:
        state = DiscDriveOk;
        break;
    }
    if ((unsigned int)state > 1)
        DisplayMessage(state);
    return state;
}

// Reads the disc through drive errors.
int DVDSafeRead(DVDFileInfo *file, void *buffer, int length, int offset) {
    MohLoaderGc *loader = MohLoaderGc::InstanceGc();
    bool flag; // Each loop's own exit test.
    bool failed = false;
    do {
        int state = CheckDiscDriveStatus();
        flag = state == 0;
        failed |= (unsigned int)state > 1;
        if (loader->IsResetConsoleRequested())
            loader->ResetConsole();
    } while (!flag);
    do {
        if (failed) {
            DiscErrorCleared();
            failed = false;
        }
        DVDReadAsyncPrio(file, buffer, length, offset, 0, 2);
        do {
            if (loader->IsResetConsoleRequested())
                loader->ResetConsole();
            int status = DVDGetCommandBlockStatus(&file->cb);
            failed |= (unsigned int)CheckDiscDriveStatus() > 1;
            flag = false;
            if (status == 1)
                flag = failed == false;
        } while (flag);
        do {
            flag = CheckDiscDriveStatus() == 0;
            if (loader->IsResetConsoleRequested())
                loader->ResetConsole();
        } while (!flag);
        if (failed)
            DVDCancelAsync(&file->cb, 0);
    } while (failed);
    return length;
}

// The ROM font that DVD error messages are drawn with.
static OSFontHeader *g_pFontData = 0;
static void *g_pLastSheet = 0;
static short g_fontSize = 0;
static short g_fontSpace = 0;

// Loads the ROM font behind the error messages.
void InitRomFont() {
    g_pFontData = (OSFontHeader *)new char[OS_FONT_SIZE_ANSI];
    OSInitFont(g_pFontData);
    g_fontSize = g_pFontData->cellWidth * 16;
    g_fontSpace = -16;
}

// Drawing an error message with the ROM font is the SDK's DEMOPuts code with the z coordinate dropped.
// The graphics write port, and the SDK's GXVert.h helpers for it.
volatile short gGXFifoS16 __attribute__((address(0xcc008000)));
static inline void GXPosition3s16(short x, short y, short z) { gGXFifoS16 = x; gGXFifoS16 = y; gGXFifoS16 = z; }
static inline void GXTexCoord2s16(short s, short t) { gGXFifoS16 = s; gGXFifoS16 = t; }

static void LoadSheet(void *image, GXTexMapID texMapID) {
    if (g_pLastSheet == image)
        return;
    g_pLastSheet = image;
    GXTexObj texture;
    Mtx matrix;
    GXInitTexObj(&texture, image, g_pFontData->sheetWidth, g_pFontData->sheetHeight,
                 (GXTexFmt)g_pFontData->sheetFormat, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&texture, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTexObj(&texture, texMapID);
    PSMTXScale(matrix, 1.0f / g_pFontData->sheetWidth,
               1.0f / g_pFontData->sheetHeight, 1.0f);
    GXLoadTexMtxImm(matrix, GX_TEXMTX0, GX_MTX2x4);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
}

static void DrawFontChar(int x, int y, int xChar, int yChar) {
    short posLeft = x;
    short posRight = posLeft + g_fontSize;
    short posTop = y - g_pFontData->ascent * g_fontSize / g_pFontData->cellWidth;
    short posBottom = y + g_pFontData->descent * g_fontSize / g_pFontData->cellWidth;
    short texLeft = xChar;
    short texTop = yChar;
    short texRight = xChar + g_pFontData->cellWidth;
    short texBottom = yChar + g_pFontData->cellHeight;
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3s16(posLeft, posTop, 0);
    GXTexCoord2s16(texLeft, texTop);
    GXPosition3s16(posRight, posTop, 0);
    GXTexCoord2s16(texRight, texTop);
    GXPosition3s16(posRight, posBottom, 0);
    GXTexCoord2s16(texRight, texBottom);
    GXPosition3s16(posLeft, posBottom, 0);
    GXTexCoord2s16(texLeft, texBottom);
}

static int RFPuts(short x, short y, const char *string) {
    if (g_pFontData) {
        g_pLastSheet = 0;
        int width = 0;
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 4);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_S16, 0);
        x *= 16;
        y *= 16;
        while (*string) {
            if (*string == '\n') {
                width = 0;
                y += g_pFontData->leading * g_fontSize / g_pFontData->cellWidth;
                string++;
            } else {
                void *image;
                s32 xChar, yChar, charWidth;
                string = OSGetFontTexture(string, &image, &xChar, &yChar, &charWidth);
                LoadSheet(image, GX_TEXMAP0);
                DrawFontChar(x + width, y, xChar, yChar);
                width += g_fontSize * charWidth / g_pFontData->cellWidth + g_fontSpace;
            }
        }
        return (width + 15) / 16;
    }
    return 0;
}

static int GetRFTextWidth(const char *string) {
    if (g_pFontData) {
        int widest = 0;
        int width = 0;
        while (*string) {
            if (*string == '\n') {
                if (widest < width)
                    widest = width;
                width = 0;
            }
            s32 charWidth;
            string = OSGetFontWidth(string, &charWidth);
            width += g_fontSize * charWidth / g_pFontData->cellWidth + g_fontSpace;
        }
        if (widest < width)
            widest = width;
        return (widest + 15) / 16;
    }
    return 0;
}

void DrawMessage(int width, int y, const char *message) {
    GXSetNumTevStages(1);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    int x = (width - GetRFTextWidth(message)) / 2;
    int size = g_fontSize / 16;
    y += g_pFontData->leading * size / g_pFontData->cellWidth;
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
    RFPuts(x, y, message);
}

bool LevelExistsOnCurrentDisc(int mission, int stage) {
    char path[80];
    sprintf(path, "data/%d/%d_%d/comp.viv", mission, mission, stage);
    return DVDConvertPathToEntrynum(path) != -1;
}

#include "profile.h"
#include <map>
#include "GameSettings.h"
#include "GCPADStatus.h"

static DVDCommandBlock g_SwapDiskCommandBlock;

enum GcSwapDiscsMode { SwapInitial, SwapNext };
int SwapDiscs(GcSwapDiscsMode mode) {
    MohLoaderGc *loader = MohLoaderGc::InstanceGc();
    int disc = 1 - DVDGetCurrentDiskID()->diskNumber;
    const char *game;
    switch (g_GameSettings.skuType) {
    case 2: game = "GR8F"; break;
    case 0: game = "GR8E"; break;
    case 3: game = "GR8D"; break;
    case 1: game = "GR8P"; break;
    case 5: game = "GR8E"; break;
    case 7: game = "GR8E"; break;
    default: game = "GR8E"; break;
    }
    DVDDiskID id;
    DVDGenerateDiskID(&id, game, "69", disc, 0);
    while (!DVDChangeDiskAsync(&g_SwapDiskCommandBlock, &id, 0)) {
        if (loader->IsResetConsoleRequested())
            loader->ResetConsole();
    }
    int cancelled = 0;
    int status;
    do {
        status = CheckDiscChangeStatus();
        if (loader->IsResetConsoleRequested())
            loader->ResetConsole();
        VIWaitForRetrace();
        if (mode == SwapNext) {
            for (int i = 0; i < 4 && !cancelled; ++i) {
                GCPADStatus pad = *PAD_getdataptr(i);
                if (!pad.error && (pad.buttons & 0x200)) {
                    while (!DVDCancelAsync(&g_SwapDiskCommandBlock, 0)) {
                        if (loader->IsResetConsoleRequested())
                            loader->ResetConsole();
                    }
                    DiscErrorCleared();
                    cancelled = 1;
                }
            }
        }
    } while (status && !cancelled);
    printf("END SwapDiscs\n");
    return cancelled;
}
