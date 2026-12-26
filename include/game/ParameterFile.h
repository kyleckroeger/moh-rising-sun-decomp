// Declarations the weapon and bullet factories use to select and open their parameter file. Each has its
// own copy of the selection: the position of its warning in both string pools shows that no header holds it.
#ifndef GAME_PARAMETER_FILE_H
#define GAME_PARAMETER_FILE_H
#include "GameSettings.h"
#include "ParticleDef.h"

extern int g_bInMultiplayerMode;
extern "C" void *DWI_alloc(const char *, int, int);
void DebugMsg(const char *, ...);
void TLT_CloseFile(void *);
#endif
