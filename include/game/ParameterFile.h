// Declarations the weapon and bullet factories use to select and open their parameter file. Each has its
// own copy of the selection: the position of its warning in both string pools shows that no header holds it.
#ifndef GAME_PARAMETER_FILE_H
#define GAME_PARAMETER_FILE_H
#include "GameSettings.h"
#include "DebugMsg.h"
#include "ParticleDef.h"
#include "Toilet.h"

extern "C" void *DWI_alloc(const char *, int, int);
#endif
