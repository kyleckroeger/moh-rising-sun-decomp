// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

extern "C" int sprintf(char *, const char *, ...);
void TLT_ForceLoadFileNormalLocked(bool);
unsigned char *TLT_LoadFileNormal(const char *, int *, int);

void InitLevelSoundModules(int level, int variant) {
    char music[256], bank[256];
    int size;
    int musicVariant = variant;
    if (level == 2) variant = 1;
    TLT_ForceLoadFileNormalLocked(true);
    sprintf(music, "data\\%d\\%d_%d\\sound\\%d_%dM.mpf", level, level, musicVariant, level, musicVariant);
    g_pMpf = TLT_LoadFileNormal(music, &size, 0);
    sprintf(bank, "data\\%d\\%d_%d\\sound\\%d_%d.ubr", level, level, variant, level, variant);
    g_pUbr = TLT_LoadFileNormal(bank, &size, 0);
    TLT_ForceLoadFileNormalLocked(false);
}
