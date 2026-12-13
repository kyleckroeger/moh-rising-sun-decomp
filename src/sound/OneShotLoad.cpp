// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

#ifdef DECOMP_COMPARE
extern "C" int sprintf(char *, const char *, ...);
extern "C" char *strcpy(char *, const char *);

void LoadOneShotSound(int id, int level, int variant) {
    if (g_bDisableSound || g_OneShotBankID == id) return;
    char name[64];
    sprintf(name, "data\\%d\\%d_%d\\sound\\%d%dL%d.abk", level, level, variant, level, variant, id);
    if (g_OneShotLoadState == 1) {
        strcpy(g_OneShotBankPendingName, name);
        g_OneShotBankPendingID = id;
    } else {
        UnLoadOneShotSound();
        g_OneShotBankHandle = g_SoundMan.GetBankManager().LoadAsyncSoundBank(
            id, name, g_OneShotStreamBuf, sizeof(g_OneShotStreamBuf), OneShotMalloc);
        g_OneShotLoadState = 1;
        g_OneShotBankID = id;
        g_OneShotMemOffset = 0;
    }
}
#endif
