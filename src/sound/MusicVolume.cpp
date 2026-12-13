// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

extern "C" void PATH_volume(unsigned int, int);

int MUSIC_SetVolume(float volume) {
    if (!g_bDisableSound)
        PATH_volume(gMusicHandle, (signed char)(int)(volume * g_musicVolume * 100.0f));
    return 1;
}
