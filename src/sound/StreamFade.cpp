// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SoundEntryStream.h"

#ifdef DECOMP_COMPARE
void SoundEntryStream::SetFade(float start, float end, bool stop) {
    fading = 1;
    fadeTarget = end;
    fadeStart = start;
    SetVolume(start);
    stopAfterFade = stop;
    field_cc = (fadeTarget - fadeStart) / (stopAfterFade ? fadeOutSteps : fadeInSteps);
}
#endif
