// MIX_getframe: ask a mixer channel's source for its current frame (-1 when it has no frame
// callback). MIX_getwetbuffer before it belongs to smixfx.c.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDMixer.h"

extern "C" int MIX_getframe(int channel) {
    SNDMIXVOICE* voice = &sndmix.voices[channel];
    int (*getframe)(void*) = voice->getframe;

    if (getframe)
        return getframe(voice->unpack);
    return -1;
}
