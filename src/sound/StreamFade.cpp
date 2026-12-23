// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundEntryStream.h"

void SoundEntryStream::SetFade(float start, float end, bool stop) {
    fading = 1;
    fadeTarget = end;
    fadeStart = start;
    SetVolume(start);
    stopAfterFade = stop;
    if (stopAfterFade)
        field_cc = (fadeTarget - fadeStart) / fadeOutSteps;
    else
        field_cc = (fadeTarget - fadeStart) / fadeInSteps;
}
