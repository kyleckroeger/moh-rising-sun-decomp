// AI-assisted reconstruction from GR8E69. See docs/research/audio-exact.md.
#include "SndMicroTalk.h"

namespace Snd {
unsigned int getbits(UTALKSTATE_CODA *, int);
struct DecodeEntry {
    int next;
    int length;
    float value;
};
extern unsigned char index_table[2][256];
extern DecodeEntry decode_table[29];

void readsamples(UTALKSTATE_CODA *state, int huffman, float *out, int step) {
    int i, j;
    if (huffman) {
        int row = 0;
        i = 0;
        while (i < 108) {
            int index = index_table[row][state->bits & 255];
            row = decode_table[index].next;
            discardbits(state, decode_table[index].length);
            if (index > 3) {
                out[i] = decode_table[index].value;
                i += step;
            } else if (index > 1) {
                int run = getbits(state, 6) + 7;
                if (i + step * run > 108)
                    run = (108 - i) / step;
                for (j = 0; j < run; ++j) {
                    out[i] = 0.0f;
                    i += step;
                }
            } else {
                j = 7;
                while (getbits(state, 1) == 1)
                    ++j;
                if (getbits(state, 1) == 1)
                    out[i] = j;
                else
                    out[i] = -j;
                i += step;
            }
        }
    } else {
        int end = 108;
        for (j = 0; j < end; j += step) {
            i = state->bits & 3;
            if (i == 1) {
                out[j] = -2.0f;
                discardbits(state, 2);
            } else if (i == 3) {
                out[j] = 2.0f;
                discardbits(state, 2);
            } else {
                out[j] = 0.0f;
                discardbits(state, 1);
            }
        }
    }
}
} // namespace Snd
