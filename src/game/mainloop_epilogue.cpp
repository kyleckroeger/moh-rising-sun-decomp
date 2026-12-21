// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "GameLoop.h"
#include "MovieLoad.h"
#include "GameSettings.h"
#include "WorldObject.h"
#include "PauseMenu.h"
#include "ShellManager.h"
#include "Objectives.h"
#include <string.h>

extern int g_bInMultiplayerMode;
void SoundQuickRestart();
void WaitScreen();
void TLT_LoadFileNormal_UnLock();
bool TLT_FileExists(const char *);

static const char mpOutro[] __attribute__((section(".rodata.outro"), aligned(4))) = "MPOutro.fng";
static const char outro[] __attribute__((section(".rodata.outro"), aligned(4))) = "Outro.fng";
static const float tick[] __attribute__((section(".rodata.step"), aligned(4))) = {1.0f};

static inline void PlayOutro(CGameSettings &config, bool credits) {
    char *movie = credits ? config.movies.creditsMovie : config.movies.outroMovie;
    if (!movie)
        return;
    char *extension = strrchr(movie, '.');
    if (extension)
        strcpy(extension, ".MAD");
    if (credits && !config.movies.creditsMovie[0])
        return;
    if (!TLT_FileExists(movie))
        return;
    CMoviePlayer player;
    SCoreGameSettings *settings = config.profile;
    if (settings->profiles[settings->profileIndex[0]].languageSelected)
        player.SetupSubtitle(false,
                             credits ? config.movies.creditsText : config.movies.outroText,
                             config.movies.movieFont,
                             config.movies.movieBack,
                             credits ? config.movies.creditsTime : config.movies.outroTime, settings->language);
    g_pWorld->ReleaseAll();
    int size = -1;
    void *heap = g_pWorld->Borrow(size);
    player.PlayMovie(heap, size, movie, MovieCallBack);
    g_pWorld->Return();
}

static inline void ShowOutro(bool multiplayer) {
    if (g_PauseScreen.paused)
        g_PauseScreen.UnpauseGame();
    do {
        g_Shell.Process(20);
        g_PauseScreen.Update(tick[0]);
    } while (g_PauseScreen.paused);
    g_PauseScreen.unknown_4 = 1;
    g_PauseScreen.DoGameloop(multiplayer ? mpOutro : outro);
}

void Gameloop_Level_Epilogue() {
    SoundQuickRestart();
    g_PauseScreen.unknown_14 = 0;
    for (int i = 0; i < 20; ++i)
        g_Shell.Process(20);
    WaitScreen();
    WaitScreen();
    WaitScreen();
    TLT_LoadFileNormal_UnLock();
    if (g_GameSettings.profile->saveData.levelWon && !g_GameFlow.startingMP) {
        if (!g_bInMultiplayerMode) {
            g_GameSettings.DoBeatTheLevelDuties(g_GameSettings.profile->saveData.level);
            PlayOutro(g_GameSettings, false);
            PlayOutro(g_GameSettings, true);
        }
        if (g_bInMultiplayerMode) {
            if (!g_PauseScreen.restartPending)
                ShowOutro(true);
        } else {
            ShowOutro(false);
        }
        g_Objectives.Reset();
    }
    g_PauseScreen.unknown_14 = 1;
}
