// The mixer's rate converter (sfrsf.c). RSFSTATE and rsflc are named by the symbols; the state's members are inferred.
// Adapted from the Frontline decompilation's src/ea/sfrsf.c (CC0); see docs/research/audio-exact.md.
#include "SNDFilter.h"

void SFILTER_rsfsetpitch(RSFSTATE* state, int pitch) {
    state->pitch = pitch;
}

int SFILTER_rsf(void* filter, int count, void* buffer, void* scratch, int) {
    RSFSTATE* state = (RSFSTATE*)filter;
    float* in = (float*)buffer;
    float* out = (float*)scratch;
    float* last;
    int i;
    int got = count;

    if (state->pitch == 0x10000) {
        int need = count;
        if (!state->started) {
            need += 4 - state->lead;
        } else {
            for (i = 0; i < 4 - state->lead; i++)
                *out++ = state->history[i + state->lead];
        }
        if (state->in[0])
            got = state->in[0]->process(state->in[0], need, in, out, state->port);
        if (got <= 0) {
            if (!state->started)
                state->started = 1;
            state->history[0] = 0.0f;
            state->history[1] = 0.0f;
            state->history[2] = 0.0f;
            state->history[3] = 0.0f;
            return got;
        }
        if (!state->started) {
            state->started = 1;
            last = out + (count - state->lead);
        } else {
            last = out + (count - 4);
        }
        state->history[0] = last[0];
        state->history[1] = last[1];
        state->history[2] = last[2];
        state->history[3] = last[3];
        return count;
    } else {
        int need = (state->pitch * count + state->position) >> 16;
        if (!state->started) {
            need += 4 - state->lead;
            for (i = 0; i < state->lead; i++)
                *in++ = 0.0f;
        } else {
            in[0] = state->history[0];
            in[1] = state->history[1];
            in[2] = state->history[2];
            in[3] = state->history[3];
            in += 4;
        }
        if (need > 0 && state->in[0]) {
            got = state->in[0]->process(state->in[0], need, out, in, state->port);
            if (got <= 0) {
                if (!state->started)
                    state->started = 1;
                state->history[0] = 0.0f;
                state->history[1] = 0.0f;
                state->history[2] = 0.0f;
                state->history[3] = 0.0f;
                return got;
            }
        }
        if (state->started)
            in -= 4 - state->lead;
        else
            state->started = 1;
        unsigned int pitch = state->pitch;
        unsigned int fraction = state->position << 16;
        int whole = 0;
        state->interpolate(count, in, out, &whole, &fraction, pitch >> 16, (pitch & 0xffff) << 16);
        state->position = ((unsigned int)whole << 16) | (fraction >> 16);
        last = in + ((state->position >> 16) - state->lead);
        state->history[0] = last[0];
        state->history[1] = last[1];
        state->history[2] = last[2];
        state->history[3] = last[3];
        state->position = state->position & 0xffff;
        return count;
    }
}

extern "C" void rsflc(int count, float* in, float* out, int* index, unsigned int* fraction, int stephigh, unsigned int steplow);

void SFILTER_rsfinit(RSFSTATE* state, int, int custom) {
    state->process = SFILTER_rsf;
    state->restore = 0;
    state->position = 0;
    state->started = 0;
    state->lead = 0;
    if (custom == 0)
        state->interpolate = rsflc;
    for (int i = 0; i < 4; i++)
        state->history[i] = 0.0f;
}
