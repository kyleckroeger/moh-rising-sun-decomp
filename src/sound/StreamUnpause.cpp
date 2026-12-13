// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundEntryStream.h"

void SoundEntryStream::SetUnPauseVolumes(float gain) {
    if (fading) {
        SetVolume(fadeTarget * gain);
        SetPitch(pitch);
        fading = 0;
        if (stopAfterFade) {
            SNDstop(handle);
            SNDSTRM_purge(stream);
            stopAfterFade = 0;
            field_4c = 1;
        }
        fadeTarget = -1.0f;
    } else {
        SetVolume(volumeLimit * gain);
        SetPitch(pitch);
    }
    fading = 0;
}
