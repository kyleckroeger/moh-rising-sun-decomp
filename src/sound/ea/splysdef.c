// SNDplaysetdef: default play options.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDTypes.h"

extern "C" int SNDplaysetdef(SNDPLAYOPTS* opts) {
    opts->key = 60;
    opts->pitchMult = 4096;
    opts->timeMult = 4096;
    opts->unknown10 = 4096;
    opts->unknown12 = 0;
    opts->lowpass = 0xffff;
    opts->highpass = 0;
    opts->velocity = 127;
    opts->volume = 127;
    opts->dryLevel = 127;
    opts->pitchWheel = 64;
    opts->fxLevel = 127;
    opts->azimuth = 0;
    opts->elevation = 0;
    return 0;
}
