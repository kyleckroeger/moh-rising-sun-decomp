// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

void SoundSync() {
    if (!g_bDisableSound) UpdateOneShotSoundStatus();
}

void UnLoadOneShotSound() {
    if (g_bDisableSound || g_OneShotBankHandle == -1 || g_OneShotLoadState != 2) return;
    g_SoundMan.GetBankManager().RemoveSoundBank(g_OneShotBankHandle);
    g_OneShotBankID = -1;
    g_OneShotBankHandle = -1;
    g_OneShotLoadState = 0;
    g_OneShotMemOffset = 0;
}
