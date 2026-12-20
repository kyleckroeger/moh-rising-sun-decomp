// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "GameSettingsViews.h"
#include "Shell.h"
#include "CameraShake.h"
extern CPlayerObject *g_pPlayers[];
void DebugMsg(const char *, ...);

// These are four-byte controller sequences, without terminators.
static const char codes[4][4] __attribute__((section(".rodata.codes"))) = {
    {3, 12, 64, 16}, {16, 16, 12, 12}, {3, 12, 3, 12}, {3, 16, 12, 64}
};

int CPauseMenu::CheckCheatCodes() {
    int recognized = 0;
    signed char code = (g_inputMgr.GetValue(0, 122) & 1)
                     | ((g_inputMgr.GetValue(0, 122) & 1) << 1)
                     | ((g_inputMgr.GetValue(0, 123) & 1) << 2)
                     | ((g_inputMgr.GetValue(0, 123) & 1) << 3)
                     | ((g_inputMgr.GetValue(0, 118) & 1) << 4)
                     | ((g_inputMgr.GetValue(0, 121) & 1) << 5)
                     | ((g_inputMgr.GetValue(0, 120) & 1) << 6)
                     | ((g_inputMgr.GetValue(0, 113) & 1) << 7);
    if (code && unknown_68 < 63) {
        history[unknown_68++] = code;
        history[unknown_68] = 0;
    }
    if (!strncmp(history, codes[0], 4)) {
        g_cheats.invincible = !g_cheats.invincible;
        DebugMsg("PlayerIsInvincible %s\n", g_cheats.invincible ? "ON" : "OFF");
        recognized = 1;
        if (g_cheats.invincible) {
            for (int i = 0; i < g_NumPlayers; ++i) g_pPlayers[i]->SetHealthMax();
        }
    } else if (!strncmp(history, codes[1], 4)) {
        if (CurrentRecordHasReplayItem(0)) g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].replayItems &= ~1;
        else g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].replayItems |= 1;
        DebugMsg("PlayerHasAllReplayItems %s\n", CurrentRecordHasReplayItem(0) ? "ON" : "OFF");
        recognized = 1;
    } else if (!strncmp(history, codes[2], 4)) {
        g_cheats.unknown_14 = !g_cheats.unknown_14;
        DebugMsg("BulletShield %s\n", g_cheats.unknown_14 ? "ON" : "OFF");
        recognized = 1;
    } else if (!strncmp(history, codes[3], 4)) {
        g_cheats.infiniteAmmo = !g_cheats.infiniteAmmo;
        DebugMsg("BulletShield %s\n", g_cheats.infiniteAmmo ? "ON" : "OFF");
        recognized = 1;
    }
    return recognized;
}
