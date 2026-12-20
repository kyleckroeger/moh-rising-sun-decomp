// AI-assisted GR8E69 reconstruction. See docs/research/frontend-profile-reset.md.
#include "GameSettingsViews.h"

void CGameSettings::Set_currentDifficulty(unsigned char level) {
    if (IsCoop()) {
        profile->profiles[profile->profileIndex[0]].coopDifficulty =
            profile->profiles[profile->profileIndex[1]].coopDifficulty = level;
    } else {
        profile->profiles[profile->profileIndex[0]].difficulty = level;
    }
}
