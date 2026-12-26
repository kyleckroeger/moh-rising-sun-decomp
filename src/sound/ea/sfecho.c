// The echo filter (sfecho.c): a delay line fed back into itself. SFILTER_modifyECHO sets the feedback gain from the
// first parameter (in 1/127 steps), and sizes a 16-byte-aligned delay buffer from the other two and clears it.
// AI-assisted GR8E69 reconstruction. See docs/research/ea-audio-service.md.
#include "SNDFilter.h"

int SFILTER_echo(void* p, int count, void* in, void* out, int) {
    int length;
    ECHOSTATE* state = (ECHOSTATE*)p;
    if (state->in[0]) {
        length = state->in[0]->process(state->in[0], count, out, in, state->port);
        if (length <= 0)
            return length;
    }
    float* source = (float*)in;
    float* dest = (float*)out;
    int left = count;
    while (left > 0) {
        if (state->position >= state->length)
            state->position = 0;
        length = state->length - state->position;
        if (length > left)
            length = left;
        float* delay = &state->buffer[state->position];
        float* input = source;
        float* output = dest;
        float* end = output + length;
        // Mixer blocks and the circular delay are sized in groups of four.
        while (output < end) {
            float samples[4];
            samples[0] = delay[0] * state->gain + input[0] + 1e-20f;
            samples[1] = delay[1] * state->gain + input[1] + 1e-20f;
            samples[2] = delay[2] * state->gain + input[2] + 1e-20f;
            samples[3] = delay[3] * state->gain + input[3] + 1e-20f;
            output[0] = samples[0] * state->negGain + delay[0];
            output[1] = samples[1] * state->negGain + delay[1];
            output[2] = samples[2] * state->negGain + delay[2];
            output[3] = samples[3] * state->negGain + delay[3];
            delay[0] = samples[0];
            delay[1] = samples[1];
            delay[2] = samples[2];
            delay[3] = samples[3];
            input += 4;
            output += 4;
            delay += 4;
        }
        left -= length;
        source += length;
        dest += length;
        state->position += length;
    }
    return count;
}

extern "C" void* memset(void*, int, unsigned long);
void SNDMEMI_free(void*);
void* SNDMEMI_allocz(int);
int SNDI_findmult16(int, int);

void SFILTER_echorestore(void* p) {
    ECHOSTATE* state = (ECHOSTATE*)p;
    if (state->memory) {
        SNDMEMI_free(state->memory);
        state->memory = 0;
        state->buffer = 0;
    }
}

int SFILTER_createECHO(ECHOSTATE* state) {
    state->in[0] = 0;
    state->in[1] = 0;
    state->out[0] = 0;
    state->out[1] = 0;
    state->unknown1b = 0;
    state->restore = SFILTER_echorestore;
    state->process = SFILTER_echo;
    state->memory = 0;
    state->buffer = 0;
    return 0;
}

void SFILTER_modifyECHO(ECHOSTATE* state, int* params) {
    int feedback = params[0] >> 1;
    int delay = params[1] >> 8;
    int rate = params[2] >> 8;
    SFILTER_echorestore(state);
    state->gain = (1.0f / 127.0f) * feedback;
    state->negGain = -state->gain;
    state->length = SNDI_findmult16(delay, rate);
    {
        int size = state->length * 4;
        state->memory = SNDMEMI_allocz(size + 16);
        state->buffer = (float*)(((int)state->memory + 15) & ~15);
        memset(state->buffer, 0, size);
    }
    state->position = 0;
}
