// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

static unsigned char g_OneShotMem[471040];

void LoadOneShotSoundMem(int id, char *data) {
    if (g_bDisableSound || g_OneShotBankID == id) return;
    g_OneShotMemOffset = 0;
    g_OneShotBankHandle = g_SoundMan.GetBankManager().LoadAsyncSoundBank(id, data, OneShotMalloc);
    g_OneShotBankID = id;
    g_OneShotMemOffset = 0;
    g_OneShotLoadState = 2;
}

void *OneShotMalloc(int bytes) {
    void *result = g_OneShotMem + g_OneShotMemOffset;
    g_OneShotMemOffset += bytes;
    return result;
}
