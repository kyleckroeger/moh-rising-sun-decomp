// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#ifdef DECOMP_COMPARE
#include "PackageHandlers.h"
#include "GameSettingsViews.h"
#include "handlers/MPMenuSetup.h"
#include "handlers/MPOptionLabels.h"
#include "handlers/MPPropertyLabels.h"

char *GetName(int);
void AddName(char *);
extern int validProNames;

int HandlerMPGameOptions::Init(const char *) {
    int pad = 0;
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

    if (g_GameFlow.levelIsShell && g_GameSettings.WasLastGameSinglePlayer()) {
        SPlayerProfile *profile = g_GameSettings.GetProfile(0);
        g_GameSettings.profile->players[0].scoreLimit = profile->unknown_c4e6;
        g_GameSettings.profile->players[0].unknown_0 = profile->unknown_c4e4;
        MPSetup()->teams = 0;
        g_GameSettings.profile->unknown_3201c[1] = profile->unknown_c4e3b;
        MPSetup()->friendlyFire = profile->unknown_c4e4b;
        validProNames = 0;
        int player = 0;
        for (pad = 0; pad < 4; ++pad) {
            int bit = 1 << pad;
            if (mask & bit) {
                AddName(g_GameSettings.GetProfile(player)->name);
                ++player;
            }
        }
        g_GameSettings.profile->players[0].unknown_2[0] = 0;
        player = 0;
        for (int slot = 0; slot < 8; ++slot) {
            for (pad = 0; pad < 4; ++pad) {
                int bit = 1 << pad;
                if (mask & bit) {
                    SPlayerProfile *selected = g_GameSettings.GetProfile(player);
                    g_GameSettings.profile->entries[player].data.bodyIndex = selected->unknown_c4e5 % 15;
                    if (selected->unknown_c4e5 >= 15)
                        g_GameSettings.profile->entries[player].data.restartIndex = 1;
                    else
                        g_GameSettings.profile->entries[player].data.restartIndex = 0;
                    strcpy(g_GameSettings.profile->entries[player].data.name, GetName(player));
                    mask &= ~bit;
                    ++player;
                    Slots()[slot].human = 1;
                    break;
                }
            }
            if (pad > 3) {
                if (slot < 2) {
                    ++MPSetup()->bots;
                    Slots()[slot].human = 0;
                    if (g_GameSettings.profile->entries[0].data.restartIndex) Slots()[slot].skin = 6;
                    else Slots()[slot].skin = 25;
                } else Slots()[slot].skin = -1;
            }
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
    if (!MPSetup()->timeLimit) MPSetup()->timeLimit = 15;
    SetOptionsProperties();
    return 0;
}
#endif
