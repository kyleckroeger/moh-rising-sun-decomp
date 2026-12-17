// AI-assisted reconstruction from GR8E69. See docs/GameLoop.md.
#include "GameLoop.h"
#include "GameSettings.h"
#include "ConfigFile.h"
#include <stdio.h>

void Gameloop_GetIntroMovieInfo(EPlayIntroMovie intro, char *movie, char *text, char *time) {
    *movie = 0;
    *text = 0;
    *time = 0;
    if (intro == LevelIntro) {
        CGameSettings &settings = g_GameSettings;
        sprintf(movie, "%s", settings.movies.introMovie);
        sprintf(text, "%s", settings.movies.introText);
        sprintf(time, "%s", settings.movies.introTime);
    } else {
        CConfigFile config("data\\game.cfg");
        if (config.SetSection("game")) {
            if (intro == LegalMovie) {
                config.AsString("legal_movie", movie, 64);
                config.AsString("legal_text", text, 64);
                config.AsString("legal_time", time, 64);
            } else {
                config.AsString("legal_intro_movie", movie, 64);
                config.AsString("legal_intro_text", text, 64);
                config.AsString("legal_intro_time", time, 64);
            }
        }
    }
}
