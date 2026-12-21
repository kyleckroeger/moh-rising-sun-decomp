// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

static unsigned char g_OneShotStreamBuf[51200];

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
        void *buffer = g_OneShotStreamBuf;
        void *(*callback)(int) = OneShotMalloc;
        g_OneShotBankHandle = g_SoundMan.GetBankManager().LoadAsyncSoundBank(
            id, name, buffer, sizeof(g_OneShotStreamBuf), callback);
        g_OneShotLoadState = 1;
        g_OneShotBankID = id;
        g_OneShotMemOffset = 0;
    }
}
