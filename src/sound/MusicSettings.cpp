// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

extern "C" int PATH_control(unsigned int, unsigned int);
extern "C" int PATH_latency(unsigned int, int);

int MUSIC_SetLevel(int level) {
    if (!g_bDisableSound) {
        if (level >= 0) {
            if (level > 127) level = 127;
        } else level = 0;
        PATH_control(gMusicHandle, level);
    }
    return 1;
}

int MUSIC_SetLatency(int latency) {
    if (!g_bDisableSound) {
        if (latency >= 50) {
            if (latency > 5000) latency = 5000;
        } else latency = 50;
        PATH_latency(gMusicHandle, latency);
    }
    return 1;
}
