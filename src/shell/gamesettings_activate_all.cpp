// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "GameSettingsViews.h"

void CGameSettings::ActivateCheatNamed_All() {
    for (int i = 0; i < 11; ++i) {
        int level = i + 1;
        SetPlayersFinishedLevelSuccessfully(1, level);
        UnlockLevel(level, false);
        AddMedal(level);
        profile->profiles[profile->profileIndex[0]].filmCanisters[0] |= 1 << level;
        profile->profiles[profile->profileIndex[0]].filmCanisters[1] |= 1 << level;
    }
    for (int cheat = 12; cheat <= 30; ++cheat) AddCheat(cheat);
}
