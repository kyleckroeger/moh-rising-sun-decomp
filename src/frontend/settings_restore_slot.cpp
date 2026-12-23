// AI-assisted reconstruction from GR8E69; see docs/research/frontend-popup-list.md.
#include "GameSettings.h"
void CGameSettings::RestoreSaveData(unsigned int slot, unsigned int player) {
    slotBackupSlot = slot;
    slotBackupPlayer = player;
    profile->saveData = levelStartData = GetProfile(player)->saves[slot];
    profile->levelStats = profile->saveData.stats;
    GetProfile(player)->currentSaveSlot = slot;
}
