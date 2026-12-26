// Looping unpacker for 16-bit PCM held in memory.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDMixer.h"
#include "SNDUnpack.h"

int SFILTER_unpacklfgetframe(void* state) {
    return ((UNPACKLOOPSTATE*)state)->position;
}

int SFILTER_unpacklf(void* data, int count, void* unused, void* output, int channels) {
    UNPACKLOOPSTATE* state = (UNPACKLOOPSTATE*)data;
    int n;
    float* out = (float*)output;

    while (count > 0) {
        SNDMIX* mix = &sndmix;
        n = state->loopend - state->position + 1;
        if (count < n)
            n = count;
        if (state->convert)
            mix->decode16(n, (short*)(state->data + (state->position << 1)), out);
        state->position += n;
        out += n;
        count -= n;
        if (state->position > state->loopend)
            state->position = state->loopstart;
    }
    return 1;
}

void SFILTER_unpacklfinit(void* data, UNPACKINITPARAMS* params) {
    UNPACKLOOPSTATE* state = (UNPACKLOOPSTATE*)data;

    state->process = SFILTER_unpacklf;
    state->data = (char*)params->data;
    state->position = 0;
    state->loopstart = params->loopstart;
    state->loopend = params->loopend;
    state->convert = params->convert;
    params->getframe = SFILTER_unpacklfgetframe;
}
