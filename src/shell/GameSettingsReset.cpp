// GameSettingsReset.cpp: the first part of GameSettings.cpp, which says why the file is split. It has the names of the
// language directories and resets the statistics, the saved data and the settings.
// AI-assisted GR8E69 reconstruction. See docs/research/frontend-profile-reset.md.
#include "GameSettingsViews.h"
#include <stdio.h>

char *g_LanguageDir[] = {
    "ENGLISH", "ENGLISH", "SPANISH", "ITALIAN", "GERMAN", "FRENCH", "DUTCH", "SWEDISH", "DANISH", "KOREAN", "TCHINESE", "SCHINESE",
    "JAPANESE",
};

void SPlayerStats::Reset() {
    dirty = 0;
    enemiesKilled = 0;
    hits = 0;
    hitsTaken = 0;
    unknown_a = 0;
    objectives = 0;
    bonusObjectives = 0;
    shotLocation[0] = 0;
    shotLocation[3] = 0;
    shotLocation[6] = 0;
    shotLocation[4] = 0;
    shotLocation[1] = 0;
    shotLocation[5] = 0;
    shotLocation[2] = 0;
    for (int i = 0; i < 8; i++) {
        entries[i].value = 0;
        entries[i].count = 0;
    }
    shotsFired = 0;
    levelTimer = 0;
}
SSaveData::SSaveData()
    : level(0), mission(0), ambientTrack(-12), savePointID(0), levelWon(0), unknownBits(0), musicEvent(-1), oneShotBank(-1), unknown_144(0) {
    for (unsigned int i = 0; i < 4; i++) compartmentID[i] = i;
    TotalReset();
}
void SSaveData::TotalReset() {
    mission = 0;
    level = 0;
    LevelReset();
}
// SCRC_Ammo::Reset's statements, inlined here but called out of line by the constructor.
static inline void ClearAmmo(SCRC_Ammo &a) {
    a.weaponId = 0;
    a.ammoA = 0;
    a.selectable = 0;
    a.ammoB = 0;
}
void SSaveData::LevelReset() {
    savePointID = 0;
    levelWon = 0;
    unknownBits = 0;
    ambientTrack = -12;
    oneShotBank = -1;
    musicEvent = -1;
    for (unsigned int player = 0; player < 2; player++) {
        currentWeapon[player] = 0;
        health[player] = 0.0f;
        for (int i = 0; i < 8; i++) ClearAmmo(ammo[player][i]);
    }
    stats.Reset();
}

void SCoreGameSettings::TotalReset() {
    int one = 1;
    wasLastGameSinglePlayer = one;
    field_32074 &= ~0x40000000;
    unknown_3201c[0] = one;
    unknown_3201c[1] = one;
    for (int i = 0; i < 4; ++i)
        profileIndex[i] = i;
    teamScore[0] = teamScore[1] = 0;

    for (int i = 0; i < 4; ++i) {
        entries[i].data.restartIndex = 0;
        entries[i].data.bodyIndex = 0;
        entries[i].data.maxHealth = 100;
        entries[i].data.unknown_e[0] = 0;
        entries[i].data.unknown_e[1] = i;
        entries[i].bit8 = 0;
        entries[i].bit9 = 1;
        entries[i].bit10 = 0;
        entries[i].bit11 = 1;
        entries[i].bit12 = 1;
        entries[i].index = i;
        sprintf(entries[i].data.name, "Player %d", i + 1);
    }
    for (int i = 7; i >= 0; --i)
        (table_32140 + i)->unknown_1 = 0;
    for (unsigned int i = 0; i < 4; ++i)
        profiles[i].TotalReset();

    saveData.TotalReset();
    saveData.mission = 1;
    saveData.level = 16;
    unknown_321e4 = -1;
    unknown_321e6 = 0;
}

static inline void ResetStats(SDMStats *stats) {
    stats->unknown_0 = 0;
    stats->kills = 0;
    stats->deaths = 0;
    stats->score = 0;
    stats->teamKills = 0;
    stats->unknown_14 = 0;
}

void SCoreGameSettings::ResetDMStats() {
    for (int i = 0; i < 8; ++i)
        ResetStats(&dmStats[i]);
    teamScore[0] = teamScore[1] = 0;
}
