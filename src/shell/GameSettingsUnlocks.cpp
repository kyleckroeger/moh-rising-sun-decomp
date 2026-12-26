// GameSettingsUnlocks.cpp: a part of GameSettings.cpp, which says why the file is split. It has unlocked levels, medals,
// cheats and the difficulty.
// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "GameSettingsViews.h"

int CGameSettings::HasBeenUnlocked(int level) const {
    int mask = 1 << level;
    int unlocked;
    if (IsCoop()) unlocked = profile->profiles[profile->profileIndex[0]].coopUnlockedLevels;
    else unlocked = profile->profiles[profile->profileIndex[0]].unlockedLevels;
    if (unlocked & mask) return 1;
    return 0;
}
void CGameSettings::AddCheat(int cheat) {
    if (IsCoop()) {
        int mask = 1 << cheat;
        profile->profiles[profile->profileIndex[0]].coopCheats |= mask;
        profile->profiles[profile->profileIndex[1]].coopCheats |= mask;
    } else profile->profiles[profile->profileIndex[0]].cheats |= 1 << cheat;
}
void CGameSettings::UnlockLevel(int level, bool invert) {
    int coop = 0;
    if (IsCoop()) coop = 1;
    if (invert) coop ^= 1;
    if (coop) {
        profile->profiles[profile->profileIndex[0]].coopUnlockedLevels |= 1 << level;
        profile->profiles[profile->profileIndex[1]].coopUnlockedLevels |= profile->profiles[profile->profileIndex[0]].coopUnlockedLevels;
    } else profile->profiles[profile->profileIndex[0]].unlockedLevels |= 1 << level;
}

void CGameSettings::Set_currentDifficulty(unsigned char level) {
    if (IsCoop()) {
        profile->profiles[profile->profileIndex[0]].coopDifficulty =
            profile->profiles[profile->profileIndex[1]].coopDifficulty = level;
    } else {
        profile->profiles[profile->profileIndex[0]].difficulty = level;
    }
}

int CGameSettings::HasMedal(int medal) const {
    if (IsCoop()) return (profile->profiles[profile->profileIndex[0]].coopMedals >> medal) & 1;
    return (profile->profiles[profile->profileIndex[0]].medals >> medal) & 1;
}
int CGameSettings::HasCheat(int cheat) const {
    if (IsCoop()) return 0;
    return (profile->profiles[profile->profileIndex[0]].cheats >> cheat) & 1;
}
int CGameSettings::IsCheatActive(int cheat) const {
    if (IsCoop()) return 0;
    return (profile->profiles[profile->profileIndex[0]].activeCheats >> cheat) & 1;
}
void CGameSettings::ActivateCheat(int cheat, bool active) {
    if (IsCoop()) return;
    if (active) profile->profiles[profile->profileIndex[0]].activeCheats |= 1 << cheat;
    else profile->profiles[profile->profileIndex[0]].activeCheats &= ~(1 << cheat);
}
int CGameSettings::Get_currentDifficulty() const {
    if (IsCoop()) return profile->profiles[profile->profileIndex[0]].coopDifficulty;
    return profile->profiles[profile->profileIndex[0]].difficulty;
}
