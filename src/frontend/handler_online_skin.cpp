// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
#include "PackageHandlers.h"
#include "GameSettings.h"
// Twelve-byte records in this file's private skinLock table; member names inferred.
struct FESkinLockEntry { int cheat, skin, team; };
extern FESkinLockEntry skinLock[];
extern int NumLockSkins;
int HandlerOnlineOptions::IsSkinUnlocked(int skin) {
    int team = 0;
    if (skin > 14) {
        team = 1;
        skin -= 15;
    }
    int unlocked = 1;
    for (int i = 0; i < NumLockSkins; ++i) {
        if (skinLock[i].skin == skin && skinLock[i].team == team) {
            unlocked = g_GameSettings.HasCheat(skinLock[i].cheat);
            break;
        }
    }
    return unlocked;
}
