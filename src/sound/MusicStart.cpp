// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

extern "C" int PATH_jump(unsigned int, int, signed char);

void MUSIC_Start(int level, int latency, int node) {
    if (g_bDisableSound || gMusicHandle < 0) return;
    MUSIC_SetLevel(level);
    MUSIC_SetLatency(latency);
    MUSIC_SetVolume(g_musicVolume);
    int result = PATH_jump(-1, node, 1);
    if (result < 0) err("PATH_jump Failed (%d)", result);
}
