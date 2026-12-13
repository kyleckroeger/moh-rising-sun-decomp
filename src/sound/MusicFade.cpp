// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

extern "C" void PATH_fade(unsigned int, int, int);

void MUSIC_Fade(float volume, int time) {
    if (!g_bDisableSound)
        PATH_fade(gMusicHandle, (int)(volume * g_musicVolume * 100.0f), time);
}
