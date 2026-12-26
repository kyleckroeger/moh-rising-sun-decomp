// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "PackageHandlers.h"
#include "Shell.h"
#include "GameSettingsViews.h"

extern "C" int strcasecmp(const char *, const char *);
enum GcSwapDiscsMode { GcSwapDiscsMode0 = 0 };
int LevelExistsOnCurrentDisc(int, int);
int SwapDiscs(GcSwapDiscsMode);

HandlerLevelMenu::HandlerLevelMenu() { selection = -1; }

extern unsigned long sLaunchLevelMessage asm("sLaunchLevelMessage.3396");
extern int sLaunchLevelMessageGuard asm("_.tmp_0.3397");
extern unsigned long sPlayHistoricalMovie asm("sPlayHistoricalMovie.3398");
extern int sPlayHistoricalMovieGuard asm("_.tmp_1.3399");
extern unsigned long sPlayLetterFromHome asm("sPlayLetterFromHome.3400");
extern int sPlayLetterFromHomeGuard asm("_.tmp_2.3401");
extern unsigned long sPlayVeteranInterview asm("sPlayVeteranInterview.3402");
extern int sPlayVeteranInterviewGuard asm("_.tmp_3.3403");
extern unsigned long sPlayStoryboards asm("sPlayStoryboards.3404");
extern int sPlayStoryboardsGuard asm("_.tmp_4.3405");
extern unsigned long sSetupMenu asm("sSetupMenu.3406");
extern int sSetupMenuGuard asm("_.tmp_5.3407");
extern unsigned long sEnableInputs asm("sEnableInputs.3408");
extern int sEnableInputsGuard asm("_.tmp_6.3409");

int HandlerLevelMenu::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    if (!sLaunchLevelMessageGuard) {
        unsigned long id = FEHashUpper("Launch Level");
        sLaunchLevelMessage = id;
        sLaunchLevelMessageGuard = 1;
    }
    if (!sPlayHistoricalMovieGuard) {
        unsigned long id = FEHashUpper("Play Historical");
        sPlayHistoricalMovie = id;
        sPlayHistoricalMovieGuard = 1;
    }
    if (!sPlayLetterFromHomeGuard) {
        unsigned long id = FEHashUpper("Play Letter");
        sPlayLetterFromHome = id;
        sPlayLetterFromHomeGuard = 1;
    }
    if (!sPlayVeteranInterviewGuard) {
        unsigned long id = FEHashUpper("Play Veteran");
        sPlayVeteranInterview = id;
        sPlayVeteranInterviewGuard = 1;
    }
    if (!sPlayStoryboardsGuard) {
        unsigned long id = FEHashUpper("Play Animatic");
        sPlayStoryboards = id;
        sPlayStoryboardsGuard = 1;
    }
    if (!sSetupMenuGuard) {
        unsigned long id = FEHashUpper("Setup Level Menu");
        sSetupMenu = id;
        sSetupMenuGuard = 1;
    }
    if (!sEnableInputsGuard) {
        unsigned long id = FEHashUpper("Enable_All_Inputs");
        sEnableInputs = id;
        sEnableInputsGuard = 1;
    }
    if (event == sSetupMenu) {
        const char *name = package->name;
        if (!strcasecmp(name, "Level01.fng") || !strcasecmp(name, "CoopLevel01.fng")) selection = 1;
        else if (!strcasecmp(name, "Level11.fng") || !strcasecmp(name, "CoopLevel11.fng")) selection = 11;
        else if (!strcasecmp(name, "Level02.fng") || !strcasecmp(name, "CoopLevel02.fng")) selection = 2;
        else if (!strcasecmp(name, "Level03.fng") || !strcasecmp(name, "CoopLevel03.fng")) selection = 3;
        else if (!strcasecmp(name, "Level04.fng") || !strcasecmp(name, "CoopLevel04.fng")) selection = 4;
        else if (!strcasecmp(name, "Level05.fng") || !strcasecmp(name, "CoopLevel05.fng")) selection = 5;
        else if (!strcasecmp(name, "Level06.fng") || !strcasecmp(name, "CoopLevel06.fng")) selection = 6;
        else if (!strcasecmp(name, "Level07.fng") || !strcasecmp(name, "CoopLevel07.fng")) selection = 7;
        else if (!strcasecmp(name, "Level08.fng") || !strcasecmp(name, "CoopLevel08.fng")) selection = 8;
        else if (!strcasecmp(name, "Level09.fng") || !strcasecmp(name, "CoopLevel09.fng")) selection = 9;
        else if (!strcasecmp(name, "Level10.fng") || !strcasecmp(name, "CoopLevel10.fng")) selection = 10;

        if (g_Shell.inCoop || (g_GameFlow.levelIsShell && !g_GameSettings.WasLastGameSinglePlayer())) {
            g_GameSettings.SetNextMissionAndLevel(5, selection, 0);
            Set2ProfileNamesOnScreen();
        } else SetProfileNameOnScreen(0);
        SetScript(package, "Letter Button", "Hide");
        DisableButton(package, "Letter Button");
        SetScript(package, "Veteran Interview Button", "Hide");
        DisableButton(package, "Veteran Interview Button");
        SetScript(package, "Animatic Button", "Hide");
        DisableButton(package, "Animatic Button");
        SetScript(package, "Historical Movie", "Hide");
        DisableButton(package, "Historical Movie");
    } else if (event == sLaunchLevelMessage) {
        int failed = 0;
        if (g_Shell.inCoop) {
            if (!LevelExistsOnCurrentDisc(5, selection)) failed = SwapDiscs((GcSwapDiscsMode)1);
            if (!failed) {
                g_GameSettings.SetNextMissionAndLevel(5, selection, 0);
                MPSetup()->flags &= ~0x40000000;
                MPSetup()->flags |= 0x08000000;
                g_GameSettings.profile->unknown_3201c[2] = 5;
                g_GameSettings.profile->unknown_3201c[0] = 2;
                g_GameSettings.profile->unknown_321e5 = g_Shell.mpPlayerCount;
            } else engine->QueueMessage(sEnableInputs, 0, 0, (FEObject *)-2, 0);
        } else {
            if (!LevelExistsOnCurrentDisc(1, selection)) failed = SwapDiscs((GcSwapDiscsMode)1);
            if (!failed) {
                g_GameSettings.SetNextMissionAndLevel(1, selection, 0);
                MPSetup()->flags &= ~0x40000000;
                MPSetup()->flags &= ~0x08000000;
                g_GameSettings.profile->unknown_3201c[2] = 1;
                g_GameSettings.profile->unknown_321e4 = g_inputMgr.GetPortNum(g_Shell.GetIndexPadLastPressedAccept());
            } else engine->QueueMessage(sEnableInputs, 0, 0, (FEObject *)-2, 0);
        }
        if (!failed) g_GameFlow.startingMP = 1;
    } else if (event == sPlayHistoricalMovie) {
        if (selection == 11) g_Shell.PlayMovie((EMovieType)0, 1, true);
        else g_Shell.PlayMovie((EMovieType)0, selection, true);
    } else if (event == sPlayVeteranInterview) {
        if (selection == 11) g_Shell.PlayMovie((EMovieType)1, 1, true);
        else g_Shell.PlayMovie((EMovieType)1, selection, true);
    } else if (event == sPlayStoryboards) {
        if (selection == 11) g_Shell.PlayMovie((EMovieType)2, 1, true);
        else g_Shell.PlayMovie((EMovieType)2, selection, true);
    } else if (event == sPlayLetterFromHome) {
        if (selection == 11) g_Shell.PlayMovie((EMovieType)3, 1, true);
        else g_Shell.PlayMovie((EMovieType)3, selection, true);
    }
    return 0;
}
