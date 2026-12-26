// AI-assisted reconstruction of the GR8E69 resource selection shared by the
// weapon and bullet factories. See docs/research/frontline-gameplay.md.
#ifndef GAME_PARAMETER_FILE_H
#define GAME_PARAMETER_FILE_H
#include "GameSettings.h"
#include "ParticleDef.h"

extern int g_bInMultiplayerMode;
extern "C" void *DWI_alloc(const char *, int, int);
void DebugMsg(const char *, ...);
void TLT_CloseFile(void *);

static inline char *OpenParameterFile() {
    LevelFileContentsStruct_ *settings = TLT_FindNextResourceByType((TLTResourceID)25, 0);
    char *file;
    if (g_bInMultiplayerMode) {
        file = (char *)TLT_LoadFileFromLevelBigFile(settings->data[6]->text, 0);
    } else {
        switch (g_GameSettings.Get_currentDifficulty()) {
        case 2:
            file = (char *)TLT_LoadFileFromLevelBigFile(settings->data[4]->text, 0);
            break;
        case 3:
            file = (char *)TLT_LoadFileFromLevelBigFile(settings->data[5]->text, 0);
            break;
        default:
            DebugMsg("Unknown difficulty level.  Assuming Easy... \n");
        case 1:
            file = (char *)TLT_LoadFileFromLevelBigFile(settings->data[3]->text, 0);
            break;
        }
    }
    return file;
}
#endif
