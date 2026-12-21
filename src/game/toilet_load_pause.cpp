// AI-assisted GR8E69 reconstruction. See docs/Loading.md.
#include "GameSettings.h"
#include "Toilet.h"
#include <stdio.h>

extern char *szTLT_PauseFileName;
extern char *szTLT_MPPauseFileName;
extern char *szTLT_ShellFileName;
extern int g_bInMultiplayerMode;
bool TLT_LoadFile_Async_Load(char **, int *);
void TLT_LoadFile_Async_Start(const char *, int);

static int TLT_Load_StartPause() {
    char path[128];
    if (g_GameFlow.levelIsShell)
        sprintf(path, "%s", szTLT_ShellFileName);
    else
        sprintf(path, "%s", g_bInMultiplayerMode ? szTLT_MPPauseFileName : szTLT_PauseFileName);
    TLT_LoadFile_Async_Start(path, 0);
    return 1;
}

static int TLT_Load_WaitPause() {
    char *buffer;
    int size;
    if (!TLT_LoadFile_Async_Load(&buffer, &size)) {
        g_toilet.pauseBigFile = buffer;
        g_toilet.pauseBigFileSize = size;
        return 1;
    }
    return 0;
}
