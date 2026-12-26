// AI-assisted GR8E69 reconstruction. See docs/research/frontend-profile-reset.md.
#include "GameSettingsViews.h"
#include "DefaultProfileName.h"

// Inferred inline helper.
static inline void ResetCheats(CShippingCheats &cheats) {
    cheats.invincible = false;
    cheats.unknown_10 = 0.0f;
    cheats.infiniteAmmo = false;
    cheats.unknown_8 = false;
    cheats.unknown_c = false;
    cheats.unknown_14 = false;
    cheats.unknown_18 = false;
    cheats.keepGrenadeSpeed = false;
    cheats.headShotsOnly = false;
    cheats.oneHitKills = false;
    cheats.oneShotKillsEnemies = false;
    cheats.unknown_2c = false;
    cheats.hugeArms = false;
    cheats.allReplayItems = false;
}
// Inferred inline helper.
static inline void ClearLevel(SPlayerLevelData &data, int initialLevel) {
    data.level = initialLevel;
    data.mission = 0;
    data.finished = 0;
    data.health = 0.0f;
}
void SPlayerProfile::TotalReset() {
    ResetCheats(g_cheats);

    device = 0xbad;
    volumeB = volumeA = 0.8f;
    if (OSGetSoundMode() == 0) soundMode = 2;
    else soundMode = 0;
    unknown_29 = 1;
    unknown_28 = 0;
    noVibration = 1;
    unknown_20 = 0.3f;
    unknown_24 = 0.5f;

    if (g_GameSettings.skuType == 1 && g_GameSettings.profile->language != 0)
        languageSelected = 1;
    else
        languageSelected = 0;
    prevMission = 1;
    unknown_66 = 0;
    currentSaveSlot = 0;
    prevLevel = 1;
    unknownBit1 = 0;
    unknownBit2 = 0;
    hudOption = 1;
    saveNamed = 0;
    unknownBit3 = 0;
    controllerSetting = 0;
    difficulty = 2;

    for (unsigned int i = 0; i < 20; ++i) saves[i].TotalReset();
    for (unsigned int i = 0; i < 11; ++i) {
        levelStats[i].Reset();
        coopLevelStats[i].Reset();
    }

    medals = 0;
    unlockedLevels = 0;
    coopPrevLevel = 1;
    unknown_c4e3a = 1;
    coopDifficulty = 2;
    filmCanisters[0] = 0;
    filmCanisters[1] = 0;
    unknown_c4e4 = 15;
    unknown_c4e3b = 1;
    replayItems = 0;
    unknown_c4e4a = 1;
    unknown_c4e4b = 0;
    cheats = 0;
    activeCheats = 0;
    unknown_bf65 = 0;
    coopMedals = 0;
    coopUnlockedLevels = 0;
    coopCheats = 0;
    unknown_c4e5 = 0;
    unknown_c4e6 = 20;
    unknown_c4e1 = 0;
    unknown_c4e2 = 15;

    for (int i = 0; i < 16; ++i) {
        for (int j = 16; j >= 0; --j) favorites[i][j] = 0;
    }
    strncpy(onlineName, defaultProfileName, 17);
    int initialLevel = 0;

    for (int i = 0; i < 22; ++i) ClearLevel(levelData[i], initialLevel);
}
