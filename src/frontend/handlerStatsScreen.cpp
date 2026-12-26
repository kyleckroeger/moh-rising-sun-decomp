// HandlerStatsScreen, the statistics screen: the special Pearl Harbor stats; see docs/Frontend.md.
// AI-assisted GR8E69 reconstruction. See docs/research/frontend-save-handlers.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "PackageHandlers.h"
#include "GameSettings.h"
#include "GameSettingsViews.h"
#include "PauseMenu.h"
#include <string.h>
#include <stdio.h>
#include "Shell.h"

void HandlerStatsScreen::CheckToSeeIfSpecialPearlStatsAreNeeded(bool useSelected) {
    specialPearlStats = 0;
    if (useSelected) {
        if (g_Shell.selectedLevel == 1 || g_Shell.selectedLevel == 11) specialPearlStats = 1;
    } else {
        SCoreGameSettings *core = g_GameSettings.profile;
        if (core->saveData.mission == 1 || core->saveData.mission == 5) {
            int level = core->saveData.level;
            if (level == 1 || level == 11) specialPearlStats = 1;
        }
    }
}

extern unsigned long sCUMULATIVE_STATS asm("sCUMULATIVE_STATS.3303");
extern int sCUMULATIVE_STATSGuard asm("_.tmp_0.3304");
extern unsigned long sPLAYER_STATS asm("sPLAYER_STATS.3305");
extern int sPLAYER_STATSGuard asm("_.tmp_1.3306");
extern unsigned long sOUTRO_STATS asm("sOUTRO_STATS.3307");
extern int sOUTRO_STATSGuard asm("_.tmp_2.3308");
extern unsigned long sSWITCH_TO_OUTRO asm("sSWITCH_TO_OUTRO.3309");
extern int sSWITCH_TO_OUTROGuard asm("_.tmp_3.3310");

int HandlerStatsScreen::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    if (!sCUMULATIVE_STATSGuard) {
        unsigned long id = FEHashUpper("Get Cumulative Stats");
        sCUMULATIVE_STATS = id;
        sCUMULATIVE_STATSGuard = 1;
    }
    if (!sPLAYER_STATSGuard) {
        unsigned long id = FEHashUpper("Update Player Stats");
        sPLAYER_STATS = id;
        sPLAYER_STATSGuard = 1;
    }
    if (!sOUTRO_STATSGuard) {
        unsigned long id = FEHashUpper("Update Player Stats Level Complete");
        sOUTRO_STATS = id;
        sOUTRO_STATSGuard = 1;
    }
    if (!sSWITCH_TO_OUTROGuard) {
        unsigned long id = FEHashUpper("Switch to Outro");
        sSWITCH_TO_OUTRO = id;
        sSWITCH_TO_OUTROGuard = 1;
    }

    if (event == sCUMULATIVE_STATS) {
        CheckToSeeIfSpecialPearlStatsAreNeeded(true);
        UpdatePlayerStats(package, true, false, true, false);
        SetObjectString(package, "Profile Name text", g_GameSettings.GetNameFromSettings(0));
        if (g_bCoopMultiplayer || g_Shell.inCoop)
            SetObjectString(package, "Profile2 Name text", g_GameSettings.GetNameFromSettings(1));
    } else if (event == sPLAYER_STATS) {
        CheckToSeeIfSpecialPearlStatsAreNeeded(false);
        UpdatePlayerStats(package, false, false, false, false);
    } else if (event == sOUTRO_STATS) {
        CheckToSeeIfSpecialPearlStatsAreNeeded(false);
        UpdatePlayerStats(package, false, true, false, true);
    } else if (event == sSWITCH_TO_OUTRO) {
        if (g_bCoopMultiplayer || g_bInMultiplayerMode)
            engine->QueueMessage(FEHashUpper("Load Coop Outro"), 0, package, (FEObject *)-3, 0);
        else
            engine->QueueMessage(FEHashUpper("Load Single Player Outro"), 0, package, (FEObject *)-3, 0);
    }
    return 0;
}

void HandlerStatsScreen::UpdatePlayerStats(FEPackage *screen, bool cumulative, bool complete, bool, bool) {
    SLevelStatsSummary stats;
    if (cumulative)
        stats = g_GameSettings.GetTotalStatsForLevel();
    else
        stats = g_GameSettings.GetLevelStats();

    char text[128];
    sprintf(text, "%d", stats.objectives);
    SetObjectString(screen, "Objectives Completed value", text);
    if (stats.bonusObjectives == 11) {
        SetScript(package, "Bonus Objectives Completed", "Invalid");
        SetObjectString(screen, "Bonus Objectives value", "");
    } else {
        SetScript(package, "Bonus Objectives Completed", "Show");
        sprintf(text, "%d", stats.bonusObjectives);
        SetObjectString(screen, "Bonus Objectives value", text);
    }

    sprintf(text, "%d", stats.shotsFired);
    SetObjectString(screen, "Shots Fired value", text);
    sprintf(text, "%d", stats.hits);
    SetObjectString(screen, "Hits value", text);
    if (specialPearlStats) {
        SetObjectString(package, "Accuracy value", "");
        SetObjectString(package, "Accuracy label", "");
        SetObjectString(package, "Hits value", "");
        SetObjectString(package, "Hits label", "");
        SetObjectString(package, "Shots Fired label", "");
        SetObjectString(package, "Shots Fired value", "");
        int language = GetCurrentLanguage();
        FEWideString *label = g_Shell.localizer->GetString("ENEMY_PLANES_SHOT_DOWN", language);
        SetObjectString(screen, "Enemies killed label", label);
    } else {
        unsigned int accuracy;
        if (stats.shotsFired) {
            accuracy = 100u * stats.hits / stats.shotsFired;
            if (accuracy > 100) accuracy = 100;
        } else accuracy = 0;
        sprintf(text, "%d%%", accuracy);
        SetObjectString(screen, "Accuracy value", text);
    }
    sprintf(text, "%d", stats.hitsTaken);
    SetObjectString(screen, "Hits Taken value", text);
    sprintf(text, "%d", stats.enemiesKilled);
    SetObjectString(screen, "Enemies Killed value", text);

    if (g_GameSettings.skuType == 3 || specialPearlStats) {
        SetObjectString(package, "Head value", "");
        SetObjectString(package, "Torso value", "");
        SetObjectString(package, "Groin value", "");
        SetObjectString(package, "Left Leg value", "");
        SetObjectString(package, "Left Arm value", "");
        SetObjectString(package, "Right Leg value", "");
        SetObjectString(package, "Right Arm value", "");
        SetObjectString(package, "Head Shots label", "");
        SetObjectString(package, "Torso Shots label", "");
        SetObjectString(package, "Groin Shots label", "");
        SetObjectString(package, "Left Leg Shots label", "");
        SetObjectString(package, "Left Arm Shots label", "");
        SetObjectString(package, "Right Leg Shots label", "");
        SetObjectString(package, "Right Arm Shots label", "");
    } else {
        sprintf(text, "%d", stats.shotLocation[0]);
        SetObjectString(screen, "Head value", text);
        sprintf(text, "%d", stats.shotLocation[1]);
        SetObjectString(screen, "Torso value", text);
        sprintf(text, "%d", stats.shotLocation[2]);
        SetObjectString(screen, "Groin value", text);
        sprintf(text, "%d", stats.shotLocation[3]);
        SetObjectString(screen, "Left Leg value", text);
        sprintf(text, "%d", stats.shotLocation[4]);
        SetObjectString(screen, "Left Arm value", text);
        sprintf(text, "%d", stats.shotLocation[5]);
        SetObjectString(screen, "Right Leg value", text);
        sprintf(text, "%d", stats.shotLocation[6]);
        SetObjectString(screen, "Right Arm value", text);
    }
    printf("Shotsfired:  %d", stats.shotsFired);
    printf(" Hits: %d", stats.hits);

    if (!(g_GameSettings.profile->field_32074 & 0x08000000) && complete) {
        PerformanceStars accuracyStars, hitsStars, bonusStars;
        int medal = g_GameSettings.CalculatePerformanceRating(accuracyStars, hitsStars, bonusStars);
        if (specialPearlStats) hitsStars = accuracyStars = NoStars;
        switch (accuracyStars) {
        case OneStar: SetScript(package, "Accuracy star", "Bronze Star"); break;
        case TwoStars: SetScript(package, "Accuracy star", "Silver Star"); break;
        case ThreeStars: SetScript(package, "Accuracy star", "Gold Star"); break;
        default: SetScript(package, "Accuracy star", "No Star"); break;
        }
        switch (hitsStars) {
        case OneStar: SetScript(package, "Hits star", "Bronze Star"); break;
        case TwoStars: SetScript(package, "Hits star", "Silver Star"); break;
        case ThreeStars: SetScript(package, "Hits star", "Gold Star"); break;
        default: SetScript(package, "Hits star", "No Star"); break;
        }
        switch (bonusStars) {
        case OneStar: SetScript(package, "Bonus star", "Bronze Star"); break;
        case TwoStars: SetScript(package, "Bonus star", "Silver Star"); break;
        case ThreeStars: SetScript(package, "Bonus star", "Gold Star"); break;
        default: SetScript(package, "Bonus star", "No Star"); break;
        }
        if (medal)
            SetScript(package, "Medal Awarded text", "Show");
        else
            SetScript(package, "Medal Awarded text", "Hide");
    }
}
