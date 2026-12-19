// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "ShellManager.h"
#include "Shell.h"
#include "GameSettings.h"
#include "MovieLoad.h"
#include <string.h>

int TLT_FileExists(const char *);
void SOUND_PauseAll(bool);

bool Shell_LoadLevelMovieCallback(CMoviePlayer *) {
    g_inputMgr.Update(1.0f);
    for (int i = 0; ; ++i) {
        CInputManager *input = &g_inputMgr;
        if (i >= (unsigned char)input->GetNumDevices())
            break;
        if (input->GetValue(i, 112) || input->GetValue(i, 119))
            return false;
    }
    return true;
}

bool ShellManager::PlayMovie(_ShellMoviePaths *paths, bool pause) {
    bool result = false;
    if (!g_GameSettings.CurrentLevelIsShell())
        return false;
    char *extension = strrchr(paths->movie, '.');
    if (extension)
        strcpy(extension, ".MAD");
    if (TLT_FileExists(paths->movie)) {
        if (pause)
            SOUND_PauseAll(true);
        CMoviePlayer player;
        SCoreGameSettings *settings = g_GameSettings.profile;
        // The demo has an additional SKU and language gate.
        if (settings->profiles[settings->profileIndex[0]].languageSelected &&
            (&movies.demo != paths || (g_GameSettings.skuType == 1 &&
                                      settings->language != 0 && settings->language != 1))) {
            player.SetupSubtitle(false, paths->text, movies.fontName, movies.backName, paths->time, settings->language);
        }
        result = player.PlayMovie(0, 0, paths->movie, Shell_LoadLevelMovieCallback);
        updateOnce = 1;
        if (pause)
            SOUND_PauseAll(false);
    }
    return result;
}
