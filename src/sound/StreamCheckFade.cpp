// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundEntryStream.h"

int SoundEntryStream::CheckFade() {
    if (fading == 1 && handle >= 0) {
        volume += field_cc;
        updates |= 1;
        if (!(field_cc <= 0.0f)) {
            if (!(volume < fadeTarget)) {
                fading = 0;
                volume = fadeTarget;
                fadeTarget = -1.0f;
            }
        } else if (!(volume > fadeTarget)) {
            fading = 0;
            volume = fadeTarget;
            updates |= 1;
            fadeTarget = -1.0f;
        }
    }
    if (stopAfterFade && !fading) {
        SNDstop(handle);
        SNDSTRM_purge(stream);
        field_4c = 1;
        stopAfterFade = 0;
        SetVolume(fadeTarget);
        fadeTarget = -1.0f;
        return 1;
    }
    return 0;
}
