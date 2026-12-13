// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

extern "C" void PATH_stop(unsigned int);
extern "C" void PATH_pause(unsigned int, int);

void MUSIC_Stop() {
    if (!g_bDisableSound && gMusicHandle >= 0) PATH_stop(gMusicHandle);
}

bool MUSIC_Pause(bool pause) {
    if (g_bDisableSound || gMusicHandle < 0) return false;
    PATH_pause(-1, pause ? 1 : 0);
    MusicPaused = pause;
    return pause;
}
