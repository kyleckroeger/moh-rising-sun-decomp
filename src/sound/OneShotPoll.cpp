// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

// Private storage in the original sound.cpp, emitted by OneShotLoad.cpp.
extern unsigned char g_OneShotStreamBuf[51200];

void UpdateOneShotSoundStatus() {
    if (g_bDisableSound || g_OneShotLoadState != 1) return;
    int status = g_SoundMan.GetBankManager().GetAsyncLoadStatus();
    if (status == 2 || status == 0) {
        g_OneShotLoadState = 2;
        if (g_OneShotBankPendingID != -1) {
            UnLoadOneShotSound();
            char *name = g_OneShotBankPendingName;
            void *buffer = g_OneShotStreamBuf;
            void *(*callback)(int) = OneShotMalloc;
            g_OneShotBankHandle = g_SoundMan.GetBankManager().LoadAsyncSoundBank(
                g_OneShotBankPendingID, name, buffer, sizeof(g_OneShotStreamBuf), callback);
            g_OneShotLoadState = 1;
            g_OneShotBankID = g_OneShotBankPendingID;
            g_OneShotBankPendingID = -1;
            g_OneShotMemOffset = 0;
        }
    }
}
