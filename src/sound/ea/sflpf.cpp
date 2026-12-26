// The one-pole (RC) low-pass filter (sflpf.c). Field meanings beyond the code are not established.
// Adapted from the Frontline decompilation's src/ea/sflpf.c (CC0); see docs/research/frontline-batch.md.
#include "SNDFilter.h"

int SFILTER_lpfRC(void* filter, int count, void* source, void* destination, int) {
    LPFRCSTATE* state = static_cast<LPFRCSTATE*>(filter);
    if (state->in[0]) {
        int result = state->in[0]->process(state->in[0], count, destination, source, state->port);
        if (result <= 0)
            return result;
    }
    float* in = static_cast<float*>(source);
    float* out = static_cast<float*>(destination);
    float* values = &state->output;
    for (int i = 0; i < count; i++) {
        values[0] = values[0] * values[1] + values[2] * in[i];
        out[i] = values[0];
    }
    return count;
}

int SFILTER_createLPFRC(LPFRCSTATE* state) {
    state->in[0] = 0;
    state->in[1] = 0;
    state->out[0] = 0;
    state->out[1] = 0;
    state->unknown1b = 0;
    state->restore = 0;
    state->process = SFILTER_lpfRC;
    state->output = 0.0f;
    return 0;
}

void SFILTER_modifyLPFRC(LPFRCSTATE* state, int* parameters) {
    state->gain = 2.0f * parameters[0] / parameters[1];
    state->feedback = 1.0f - state->gain;
    state->gain = state->gain * (1.0f / 256.0f) * parameters[2];
    state->feedback = state->feedback * (1.0f / 256.0f) * parameters[2];
}
