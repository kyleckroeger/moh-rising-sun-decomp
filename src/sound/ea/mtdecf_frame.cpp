// AI-assisted reconstruction from GR8E69. See docs/research/audio-exact.md.
#include "SndMicroTalk.h"
#include <string.h>

namespace Snd {
unsigned int getbits(UTALKSTATE_CODA *, int);
void filter(UTALKSTATE_CODA *, int, int);
void interpolate(float *);
extern float coeff_table[64];

void decodemut(UTALKSTATE_CODA *state) {
    float excitation[118];
    float delta[12];
    int i, j;
    int index = getbits(state, 6);
    int huffman = index < state->shift;
    delta[0] = (coeff_table[index] - state->a[0]) * 0.25f;
    for (i = 1; i < 4; ++i) {
        index = getbits(state, 6);
        delta[i] = (coeff_table[index] - state->a[i]) * 0.25f;
    }
    for (i = 4; i < 12; ++i) {
        index = getbits(state, 5);
        delta[i] = (coeff_table[index + 16] - state->a[i]) * 0.25f;
    }
    for (j = 0; j < 4; ++j) {
        int lag = (j + 2) * 108 - getbits(state, 8);
        float feedback = getbits(state, 4) * (1.0f / 15.0f);
        float gain = state->table[getbits(state, 6)];
        if (!state->firstBit) {
            readsamples(state, huffman, excitation + 5, 1);
        } else {
            int grid = getbits(state, 1);
            int sparse = getbits(state, 1);
            readsamples(state, huffman, &excitation[grid + 5], 2);
            if (sparse) {
                for (i = 0; i < 108; i += 2)
                    excitation[i + 6 - grid] = 0.0f;
            } else {
                for (i = 0; i < 5; ++i)
                    excitation[i] = 0.0f;
                for (i = 113; i < 118; ++i)
                    excitation[i] = 0.0f;
                interpolate(excitation + 6 - grid);
                gain *= 0.5f;
            }
        }
        int base = j * 108;
        for (i = 0; i < 108; ++i)
            state->samples[base + i] = feedback * state->history[lag + i] + gain * excitation[i + 5];
    }
    memcpy(state->c, &state->samples[108], sizeof(state->c));
    for (i = 0; i < 12; ++i)
        state->a[i] += delta[i];
    filter(state, 0, 1);
    for (i = 0; i < 12; ++i)
        state->a[i] += delta[i];
    filter(state, 12, 1);
    for (i = 0; i < 12; ++i)
        state->a[i] += delta[i];
    filter(state, 24, 1);
    for (i = 0; i < 12; ++i)
        state->a[i] += delta[i];
    filter(state, 36, 33);
}
} // namespace Snd
