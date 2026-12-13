// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

void music_Cleanup();
extern "C" int SNDmastervol(int);

void UnloadLevelSoundModules() {
    if (g_bDisableSound) return;
    g_SoundMan.RemoveLevelStreamFile();
    music_Cleanup();
}

int SoundLoadBank(unsigned char *data) {
    if (g_bDisableSound) return -11;
    return g_SoundMan.GetBankManager().AddSoundBank(data);
}

int SoundSetMasterVolume(int level) {
    if (g_bDisableSound) return 0;
    if (level < 0) level = 0;
    if (level > 127) level = 127;
    return SNDmastervol(level);
}
