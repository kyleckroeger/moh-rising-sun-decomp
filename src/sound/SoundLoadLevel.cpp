// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

extern "C" int sprintf(char *, const char *, ...);
void music_Init(const char *, int);

void LoadLevelSoundModules(int level, int variant) {
    if (g_bDisableSound) return;
    char music[256], stream[256];
    sprintf(music, "data\\%d\\%d_%d\\sound\\main.mus", level, level, variant);
    music_Init(music, 0);
    g_SoundMan.InitLevel(g_pUbr, 0, level, variant);
    sprintf(stream, "data\\%d\\%d_%d\\sound\\%d%dStr.ast", level, level, variant, level, variant);
    g_SoundMan.LoadLevelStreamFile(stream);
    g_OneShotBankID = -1;
    g_OneShotLoadState = 2;
    g_OneShotMemOffset = 0;
    Moh3SoundEvent::InitStaticData();
    g_hAmbientTrack = -12;
    MusicPaused = false;
}
