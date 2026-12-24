// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "PackageHandlers.h"
#include "GameSettingsViews.h"
#include "handlers/MPMenuSetup.h"
#include "handlers/MPOptionLabels.h"
#include "handlers/MPPropertyLabels.h"

char *GetName(int);
void AddName(char *);
extern int validProNames;

// Player data starts eight bytes into the shared menu settings block.
static inline SMPPlayerData *PlayerData(int player) {
    return (SMPPlayerData *)((char *)MPSetup() + 8 + player * sizeof(MenuPlayer));
}

// Single-pass scopes preserve ProDG's register lifetimes for the controller
// bit, the human and bot assignments and the final menu refresh.
int HandlerMPGameOptions::Init(const char *) {
    int slot = 0;
    int pad;
    mBalanceOnce = 0;
    if (g_GameFlow.levelIsShell && !g_GameSettings.WasLastGameSinglePlayer()) {
        const unsigned char saved = g_GameSettings.profile->unknown_321e5;
        int maskBits = g_Shell.mpPlayerCount & ~15;
        g_Shell.mpPlayerCount = maskBits | saved;
        unsigned char count = 0;
        for (int i = 0; i < 4; ++i) {
            if ((signed char)saved & (1 << i)) ++count;
        }
        g_GameSettings.profile->unknown_3201c[0] = count;
    }
    int mask = g_Shell.mpPlayerCount;
    if (shell->inMultiplayer || (g_GameFlow.levelIsShell && !g_GameSettings.WasLastGameSinglePlayer()))
        package->controlMask = mask;

    bool inShell = g_GameFlow.levelIsShell;
    if (inShell && g_GameSettings.WasLastGameSinglePlayer()) {
        SPlayerProfile *profile = g_GameSettings.GetProfile(0);
        g_GameSettings.profile->players[0].scoreLimit = profile->unknown_c4e6;
        g_GameSettings.profile->players[0].unknown_0 = profile->unknown_c4e4;
        MPSetup()->teams = 0;
        g_GameSettings.profile->unknown_3201c[1] = profile->unknown_c4e3b;
        MPSetup()->friendlyFire = profile->unknown_c4e4b;
        validProNames = 0;
        int teamCount[2];
        teamCount[0] = teamCount[1] = 0;
        int player = 0;
        for (int index = 0; index < 4; ++index) {
            int bit = 1 << index;
            if (mask & bit) {
                AddName(g_GameSettings.GetProfile(player)->name);
                ++player;
            }
        }
        g_GameSettings.profile->players[0].unknown_2[0] = 0;
        player = 0;
        for (slot = 0; slot < 8; ++slot) {
            for (pad = 0; pad < 4; ++pad) {
                int bit;
                do {
                    bit = 1 << pad;
                } while (false);
                if (mask & bit) {
                    do {
                        SPlayerProfile *selected = g_GameSettings.GetProfile(player);
                        Players()[player].skin = selected->unknown_c4e5 % 15;
                        Players()[player].team = selected->unknown_c4e5 >= 15;
                        strcpy(PlayerData(player)->name, GetName(player));
                        ++player;
                        // The second team check survives the name copy. Only
                        // the comparison remains of this inferred tally.
                        if (selected->unknown_c4e5 >= 15)
                            ++teamCount[1];
                        else
                            ++teamCount[0];
                        mask &= ~(1 << pad);
                        Slots()[slot].human = 1;
                    } while (false);
                    break;
                }
            }
            do {
                if (pad > 3) {
                    if (slot < 2) {
                        ++MPSetup()->bots;
                        Slots()[slot].human = 0;
                        if (g_GameSettings.profile->entries[0].data.restartIndex)
                            Slots()[slot].skin = 6;
                        else
                            Slots()[slot].skin = 25;
                    } else {
                        Slots()[slot].skin = -1;
                    }
                }
            } while (false);
        }
        mapIndex = 1;
    } else {
        mapIndex = g_GameSettings.profile->unknown_3201c[3];
        MPSetup()->teams = (signed char)g_GameSettings.profile->unknown_321e6;
    }
    g_GameSettings.SetNextMissionAndLevel(2, mapIndex, 0);
    SetObjectListIndex((char *)lists.map, mapIndex);
    SetObjectListIndex((char *)lists.levelPics, mapIndex);
    SetObjectListIndex((char *)lists.weapons, g_GameSettings.profile->unknown_3201c[1]);
    SetObjectListIndex((char *)lists.family, g_GameSettings.profile->unknown_3201c[1]);
    SetScript(package, timeText.name, show.name);
    SetScript(package, killText.name, show.name);
    SetScript(package, "EliminationOffText", show.name);
    SetScript(package, "AlwaysRunOffText", show.name);
    if (g_GameSettings.profile->friendlyFire) SetScript(package, ffOn.name, show.name);
    else SetScript(package, ffOff.name, show.name);
    killLimit = (FEStringObject *)package->FindObjectByName(killText.name);
    timeLimit = (FEStringObject *)package->FindObjectByName(timeText.name);
    do {
        if (!MPSetup()->timeLimit)
            MPSetup()->timeLimit = 15;
        SetOptionsProperties();
    } while (false);
    return 0;
}
