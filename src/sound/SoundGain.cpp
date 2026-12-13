// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

void SoundSetVolumes(float effects, float music) {
    if (g_bDisableSound) return;
    g_sfxVolume = effects;
    g_SoundMan.SetSfxVol(effects);
    g_musicVolume = music;
    g_SoundMan.SetMusicGain(music);
    MUSIC_SetVolume(music);
}
