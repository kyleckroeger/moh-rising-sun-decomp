// Scoped declarations shared by the CGameSettings source fragments; see docs/Frontend.md.
#ifndef GAME_GAME_SETTINGS_VIEWS_H
#define GAME_GAME_SETTINGS_VIEWS_H
#include "ConfigFile.h"
#include "GameSettings.h"
#include "MohLoader.h"
#include "ShellManager.h"
#include <stdio.h>
#include <string.h>
#include "SoundControls.h"

extern int g_bCoopMultiplayer;
extern int g_bInMultiplayerMode;
bool APlayerStartExistsForSavePoint(int);
extern int g_bTeamDM;
extern int g_NumPlayers;
extern "C" unsigned int OSGetSoundMode(void);
extern "C" void OSSetSoundMode(unsigned int);
struct KEYMAP { unsigned short key; unsigned short event; };
#include "PauseMenu.h"
// Absolute linker symbol: the loader's reservation for SCoreGameSettings.
extern char GameSettingReserve[];
extern "C" unsigned char OSGetLanguage(void);
#define IsCoop() (g_Shell.inCoop || g_bCoopMultiplayer)

#endif
