// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundControls.h"

void SoundDisable(bool disabled) { g_bDisableSound = disabled; }
int IsSoundDisabled() { return g_bDisableSound; }

void SOUND_PauseAll(bool pause) {
    SOUND_SfxPause(pause);
    SOUND_StreamPause(pause);
    MUSIC_Pause(pause);
}

void SOUND_SfxPause(bool pause) {
    g_SoundMan.PauseBankSounds(pause);
    Moh3SoundEvent::Pause(pause);
}

void SOUND_StreamPause(bool pause) {
    gAmbientTrackEvent.Pause(pause);
}
