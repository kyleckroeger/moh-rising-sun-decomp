// AI-assisted GR8E69 reconstruction. See docs/research/frontend-profile-reset.md.
#include "GameSettingsViews.h"
#include <stdio.h>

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
