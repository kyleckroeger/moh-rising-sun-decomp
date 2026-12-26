// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "PackageHandlers.h"
#include "GameSettings.h"
#include <stdio.h>

extern "C" int strcasecmp(const char *, const char *);
void SOUND_PauseAll(bool);
HandlerMovieMenu::HandlerMovieMenu() {
    char name[16];
    for (int i = 0; i < 11; i++) {
        sprintf(name, "button %.2d", i + 1);
        buttonHashes[i] = FEHashUpper(name);
    }
}

extern unsigned long sSETUP_MENU asm("sSETUP_MENU.3285");
extern int sSETUP_MENUGuard asm("_.tmp_0.3286");
extern unsigned long sPLAY_MOVIE asm("sPLAY_MOVIE.3287");
extern int sPLAY_MOVIEGuard asm("_.tmp_1.3288");
extern unsigned long sPLAY_ALL asm("sPLAY_ALL.3289");
extern int sPLAY_ALLGuard asm("_.tmp_2.3290");

int HandlerMovieMenu::HandleEvent(unsigned int event, FEObject *object, unsigned long) {
    if (!sSETUP_MENUGuard) {
        unsigned long id = FEHashUpper("Setup Menu");
        sSETUP_MENU = id;
        sSETUP_MENUGuard = 1;
    }
    if (!sPLAY_MOVIEGuard) {
        unsigned long id = FEHashUpper("Play Movie");
        sPLAY_MOVIE = id;
        sPLAY_MOVIEGuard = 1;
    }
    if (!sPLAY_ALLGuard) {
        unsigned long id = FEHashUpper("Play All");
        sPLAY_ALL = id;
        sPLAY_ALLGuard = 1;
    }
    unsigned int oldLanguage = g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].languageSelected;
    if (event == sSETUP_MENU) {
        SetProfileNameOnScreen(0);
        int any = 0;
        for (int i = 8; i >= 0; --i) available[i] = 0;
        const char *name = package->name;
        if (!strcasecmp(name, "Animatics.fng")) {
            movieType = (EMovieType)2;
            for (int i = 1; i <= 9; ++i) {
                if (g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].filmCanisters[1] & (1 << i)) {
                    any = 1;
                    available[i - 1] = 1;
                }
            }
        } else if (!strcasecmp(name, "VeteranInterviews.fng")) {
            movieType = (EMovieType)1;
            for (int i = 1; i <= 9; ++i) {
                if (g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].filmCanisters[0] & (1 << i)) {
                    any = 1;
                    available[i - 1] = 1;
                }
            }
        } else if (!strcasecmp(name, "HistoricalMovies.fng") || !strcasecmp(name, "LettersFromHome.fng")) {
            if (!strcasecmp(name, "HistoricalMovies.fng")) movieType = (EMovieType)0;
            else movieType = (EMovieType)3;
            for (int i = 1; i <= 9; ++i) {
                if (g_GameSettings.GetPlayersFinishedLevelSuccessfully(1, i)) {
                    any = 1;
                    available[i - 1] = 1;
                }
            }
        }
        if (!any) {
            for (int i = 0; i < 10; ++i) {
                SetScript(package, buttonHashes[i], "Hide");
                DisableButton(package, buttonHashes[i]);
            }
            SetScript(package, "No Movies text", "Show");
            EnableButton(package, "No Movies text");
            FEObject *button = package->FindObjectByName("No Movies text");
            package->SetCurrentButton(engine, button, true);
            SetScript(package, "Play All button", "Hide");
            DisableButton(package, "Play All button");
        } else {
            SetScript(package, "No Movies text", "Hide");
            DisableButton(package, "No Movies text");
            int selected = 0;
            for (int i = 0; i < 10; ++i) {
                if (displayFlags[i]) {
                    SetScript(package, buttonHashes[i], "Unhighlighted");
                    EnableButton(package, buttonHashes[i]);
                    if (!selected) {
                        FEObject *button = package->FindObjectByHash(buttonHashes[i]);
                        package->SetCurrentButton(engine, button, true);
                        selected = 1;
                    }
                } else {
                    SetScript(package, buttonHashes[i], "Disabled");
                    DisableButton(package, buttonHashes[i]);
                }
            }
            SetScript(package, "Play All button", "Show");
            EnableButton(package, "Play All button");
        }
    } else if (event == sPLAY_MOVIE) {
        int i;
        for (i = 0; i < 10; ++i) {
            if (object->hash == buttonHashes[i]) break;
        }
        if (i < 10) {
            if (g_GameSettings.profile->language && (unsigned int)movieType <= 2)
                g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].languageSelected = 1;
            g_Shell.PlayMovie(movieType, i + 1, true);
            g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].languageSelected = oldLanguage;
        }
    } else if (event == sPLAY_ALL) {
        SOUND_PauseAll(true);
        int i = 1;
        unsigned int enabled = 1;
        for (; i <= 9; ++i) {
            if (available[i - 1] && i != 6) {
                if (g_GameSettings.profile->language && (unsigned int)movieType <= 2)
                    g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].languageSelected = enabled;
                if (!g_Shell.PlayMovie(movieType, i, false)) break;
                g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].languageSelected = oldLanguage;
            }
        }
        SOUND_PauseAll(false);
    }
    return 0;
}
