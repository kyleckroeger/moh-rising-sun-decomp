// EA's MicroTalk speech decoder to float samples (mtdecf.cpp). CMTBLKDecf, UTALKSTATE_CODA and the tables are named by
// the symbols.
// AI-assisted reconstruction from GR8E69. See docs/Sound.md and docs/research/audio-exact.md.
#include "SndMicroTalk.h"
#include <string.h>

namespace Snd {
static unsigned int bitmask[9] = {0, 1, 3, 7, 0xf, 0x1f, 0x3f, 0x7f, 0xff};
static float coeff_table[64] = {
    0.0f, -0.996776f, -0.990327f, -0.983879f, -0.977431f, -0.970982f, -0.964534f, -0.958085f,
    -0.951637f, -0.930754f, -0.90496f, -0.879167f, -0.853373f, -0.827579f, -0.801786f, -0.775992f,
    -0.750198f, -0.724405f, -0.698611f, -0.670635f, -0.619048f, -0.56746f, -0.515873f, -0.464286f,
    -0.412698f, -0.361111f, -0.309524f, -0.257937f, -0.206349f, -0.154762f, -0.103175f, -0.051587f,
    0.0f, 0.051587f, 0.103175f, 0.154762f, 0.206349f, 0.257937f, 0.309524f, 0.361111f,
    0.412698f, 0.464286f, 0.515873f, 0.56746f, 0.619048f, 0.670635f, 0.698611f, 0.724405f,
    0.750198f, 0.775992f, 0.801786f, 0.827579f, 0.853373f, 0.879167f, 0.90496f, 0.930754f,
    0.951637f, 0.958085f, 0.964534f, 0.970982f, 0.977431f, 0.983879f, 0.990327f, 0.996776f,
};
static unsigned char index_table[2][256] = {
    {
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 17,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 21,
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 18,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 25,
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 17,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 22,
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 18,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 0,
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 17,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 21,
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 18,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 26,
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 17,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 22,
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 18,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 2,
    },
    {
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 23,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 27,
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 24,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 1,
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 23,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 28,
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 24,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 3,
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 23,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 27,
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 24,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 1,
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 23,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 28,
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 24,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 3,
    },
};

/* a code of the residual: the table for the next one, its length in bits and its value */
struct DecodeEntry {
    int next;
    int length;
    float value;
};
static DecodeEntry decode_table[29] = {
    {1, 8, 0.0f}, {1, 7, 0.0f}, {0, 8, 0.0f}, {0, 7, 0.0f},
    {0, 2, 0.0f}, {0, 2, -1.0f}, {0, 2, 1.0f}, {0, 3, -1.0f},
    {0, 3, 1.0f}, {1, 4, -2.0f}, {1, 4, 2.0f}, {1, 3, -2.0f},
    {1, 3, 2.0f}, {1, 5, -3.0f}, {1, 5, 3.0f}, {1, 4, -3.0f},
    {1, 4, 3.0f}, {1, 6, -4.0f}, {1, 6, 4.0f}, {1, 5, -4.0f},
    {1, 5, 4.0f}, {1, 7, -5.0f}, {1, 7, 5.0f}, {1, 6, -5.0f},
    {1, 6, 5.0f}, {1, 8, -6.0f}, {1, 8, 6.0f}, {1, 7, -6.0f},
    {1, 7, 6.0f},
};

void *CMTBLKDecf::operator new(unsigned int size) {
    return CODANew(size);
}

void CMTBLKDecf::operator delete(void *p) {
    CODADelete(p);
}

static unsigned int getbits(UTALKSTATE_CODA *s, int n) {
    unsigned int v = s->bits & bitmask[n];
    s->bits >>= n;
    s->count -= n;
    if (s->count < 8) {
        s->bits |= *s->ptr << s->count;
        s->ptr++;
        s->count += 8;
    }
    return v;
}

void discardbits(UTALKSTATE_CODA *s, int n) {
    s->bits >>= n;
    s->count -= n;
    if (s->count < 8) {
        s->bits |= *s->ptr << s->count;
        s->ptr++;
        s->count += 8;
    }
}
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
static void interpolate(float *p) {
    for (int j = 0; j < 108; j += 2)
        p[j] = 0.59738594f * (p[j - 1] + p[j + 1]) + -0.11459156f * (p[j - 3] + p[j + 3]) + 0.018032679f * (p[j - 5] + p[j + 5]);
}

static void reftolpc(float* k, float* a) {
    float t[12];
    float h[12];
    float x;
    int i;
    int j;

    for (j = 10; j >= 0; j--)
        t[j + 1] = k[j];
    t[0] = 1.0f;
    for (i = 0; i < 12; i++) {
        x = -k[11] * t[11];
        for (j = 10; j >= 0; j--) {
            x -= k[j] * t[j];
            t[j + 1] = k[j] * x + t[j];
        }
        t[0] = x;
        h[i] = x;
        for (j = 0; j < i; j++)
            x -= a[j] * h[i - j - 1];
        a[i] = x;
    }
}

static void filter(UTALKSTATE_CODA * s, int offset, int blocks) {
    float lpc[12];
    float* out = &s->samples[offset];
    int i;

    reftolpc(s->a, lpc);
    for (i = 0; i < blocks; i++) {
        s->b[11] = out[0] + lpc[0] * s->b[0] + lpc[1] * s->b[1] + lpc[2] * s->b[2] + lpc[3] * s->b[3] + lpc[4] * s->b[4] + lpc[5] * s->b[5] + lpc[6] * s->b[6] + lpc[7] * s->b[7] + lpc[8] * s->b[8] + lpc[9] * s->b[9] + lpc[10] * s->b[10] + lpc[11] * s->b[11];
        out[0] = s->b[11];
        s->b[10] = out[1] + lpc[0] * s->b[11] + lpc[1] * s->b[0] + lpc[2] * s->b[1] + lpc[3] * s->b[2] + lpc[4] * s->b[3] + lpc[5] * s->b[4] + lpc[6] * s->b[5] + lpc[7] * s->b[6] + lpc[8] * s->b[7] + lpc[9] * s->b[8] + lpc[10] * s->b[9] + lpc[11] * s->b[10];
        out[1] = s->b[10];
        s->b[9] = out[2] + lpc[0] * s->b[10] + lpc[1] * s->b[11] + lpc[2] * s->b[0] + lpc[3] * s->b[1] + lpc[4] * s->b[2] + lpc[5] * s->b[3] + lpc[6] * s->b[4] + lpc[7] * s->b[5] + lpc[8] * s->b[6] + lpc[9] * s->b[7] + lpc[10] * s->b[8] + lpc[11] * s->b[9];
        out[2] = s->b[9];
        s->b[8] = out[3] + lpc[0] * s->b[9] + lpc[1] * s->b[10] + lpc[2] * s->b[11] + lpc[3] * s->b[0] + lpc[4] * s->b[1] + lpc[5] * s->b[2] + lpc[6] * s->b[3] + lpc[7] * s->b[4] + lpc[8] * s->b[5] + lpc[9] * s->b[6] + lpc[10] * s->b[7] + lpc[11] * s->b[8];
        out[3] = s->b[8];
        s->b[7] = out[4] + lpc[0] * s->b[8] + lpc[1] * s->b[9] + lpc[2] * s->b[10] + lpc[3] * s->b[11] + lpc[4] * s->b[0] + lpc[5] * s->b[1] + lpc[6] * s->b[2] + lpc[7] * s->b[3] + lpc[8] * s->b[4] + lpc[9] * s->b[5] + lpc[10] * s->b[6] + lpc[11] * s->b[7];
        out[4] = s->b[7];
        s->b[6] = out[5] + lpc[0] * s->b[7] + lpc[1] * s->b[8] + lpc[2] * s->b[9] + lpc[3] * s->b[10] + lpc[4] * s->b[11] + lpc[5] * s->b[0] + lpc[6] * s->b[1] + lpc[7] * s->b[2] + lpc[8] * s->b[3] + lpc[9] * s->b[4] + lpc[10] * s->b[5] + lpc[11] * s->b[6];
        out[5] = s->b[6];
        s->b[5] = out[6] + lpc[0] * s->b[6] + lpc[1] * s->b[7] + lpc[2] * s->b[8] + lpc[3] * s->b[9] + lpc[4] * s->b[10] + lpc[5] * s->b[11] + lpc[6] * s->b[0] + lpc[7] * s->b[1] + lpc[8] * s->b[2] + lpc[9] * s->b[3] + lpc[10] * s->b[4] + lpc[11] * s->b[5];
        out[6] = s->b[5];
        s->b[4] = out[7] + lpc[0] * s->b[5] + lpc[1] * s->b[6] + lpc[2] * s->b[7] + lpc[3] * s->b[8] + lpc[4] * s->b[9] + lpc[5] * s->b[10] + lpc[6] * s->b[11] + lpc[7] * s->b[0] + lpc[8] * s->b[1] + lpc[9] * s->b[2] + lpc[10] * s->b[3] + lpc[11] * s->b[4];
        out[7] = s->b[4];
        s->b[3] = out[8] + lpc[0] * s->b[4] + lpc[1] * s->b[5] + lpc[2] * s->b[6] + lpc[3] * s->b[7] + lpc[4] * s->b[8] + lpc[5] * s->b[9] + lpc[6] * s->b[10] + lpc[7] * s->b[11] + lpc[8] * s->b[0] + lpc[9] * s->b[1] + lpc[10] * s->b[2] + lpc[11] * s->b[3];
        out[8] = s->b[3];
        s->b[2] = out[9] + lpc[0] * s->b[3] + lpc[1] * s->b[4] + lpc[2] * s->b[5] + lpc[3] * s->b[6] + lpc[4] * s->b[7] + lpc[5] * s->b[8] + lpc[6] * s->b[9] + lpc[7] * s->b[10] + lpc[8] * s->b[11] + lpc[9] * s->b[0] + lpc[10] * s->b[1] + lpc[11] * s->b[2];
        out[9] = s->b[2];
        s->b[1] = out[10] + lpc[0] * s->b[2] + lpc[1] * s->b[3] + lpc[2] * s->b[4] + lpc[3] * s->b[5] + lpc[4] * s->b[6] + lpc[5] * s->b[7] + lpc[6] * s->b[8] + lpc[7] * s->b[9] + lpc[8] * s->b[10] + lpc[9] * s->b[11] + lpc[10] * s->b[0] + lpc[11] * s->b[1];
        out[10] = s->b[1];
        s->b[0] = out[11] + lpc[0] * s->b[1] + lpc[1] * s->b[2] + lpc[2] * s->b[3] + lpc[3] * s->b[4] + lpc[4] * s->b[5] + lpc[5] * s->b[6] + lpc[6] * s->b[7] + lpc[7] * s->b[8] + lpc[8] * s->b[9] + lpc[9] * s->b[10] + lpc[10] * s->b[11] + lpc[11] * s->b[0];
        out[11] = s->b[0];
        out += 12;
    }
}

void CMTBLKDecf::initmut(unsigned char *source, UTALKSTATE_CODA *s, int version) {
    s->ptr = ++source;
    s->count = 8;
    s->bits = source[-1];
    if (version) {
        s->firstBit = getbits(s, 1);
        s->shift = 32 - getbits(s, 4);
        s->table[0] = 8.0f * (float)(getbits(s, 4) + 1);
        float ratio = 1.04f + 0.001f * (float)getbits(s, 6);
        int i;
        for (i = 1; i < 64; i++)
            s->table[i] = s->table[i - 1] * ratio;
        for (i = 0; i < 12; i++) {
            s->a[i] = 0.0f;
            s->b[i] = 0.0f;
        }
        for (i = 0; i < 324; i++)
            s->c[i] = 0.0f;
    }
}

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
}

namespace Snd {
CMTBLKDecf::CMTBLKDecf() {
    available = 0;
    frames = 0;
    bytes = 0;
    headerSamples = 0;
    headerOffset = 0;
    version = 0;
    codecVersion = 1;
    hasHeader = 0;
}

int CMTBLKDecf::Feed(void *source, int size, int count) {
    if (!source || frames)
        return -1;
    frames = count;
    bytes = size;
    available = 0;
    data = (unsigned char *)source;
    if (codecVersion == 1) {
        if (*(unsigned char *)source == 0xee)
            hasHeader = 1;
        else
            hasHeader = 0;
        initmut((unsigned char *)source + 1, this, version);
    } else {
        initmut((unsigned char *)source, this, version);
    }
    return 0;
}

static inline void ReadShort(short &value, const unsigned char *source) {
    ((unsigned char *)&value)[0] = source[0];
    ((unsigned char *)&value)[1] = source[1];
}

int CMTBLKDecf::Decode(float **output, int count) {
    int ready = available;
    if (!frames)
        return 0;
    out = *output;
    int wanted = frames;
    if (wanted > count)
        wanted = count;
    int left = wanted;
    while (left > 0) {
        if (left < ready)
            ready = left;
        int size = ready * sizeof(float);
        memcpy(out, &samples[432 - available], size);
        left -= ready;
        out = (float *)((char *)out + size);
        available -= ready;
        if (left > 0) {
            decodemut(this);
            available = 432;
            ready = 432;
            if (codecVersion == 1) {
                unsigned char *p = data = ptr - 1;
                if (hasHeader) {
                    ReadShort(headerOffset, p);
                    ReadShort(headerSamples, p + 2);
                    unsigned char *next = data + headerSamples * 2;
                    data = next + 4;
                    ptr = next + 5;
                    float *history = &samples[headerOffset];
                    p += 4;
                    for (short i = 0; i < headerSamples; i++) {
                        short value;
                        ReadShort(value, p);
                        p += 2;
                        *history++ = (float)value;
                    }
                    hasHeader = 0;
                }
                if (*data == 0xee)
                    hasHeader = 1;
                this->count = 8;
                bits = *ptr;
                ptr++;
            }
        }
    }
    frames -= wanted;
    return wanted;
}

MTFSTATE CMTBLKDecf::GetState() {
    MTFSTATE state;
    state.bits = bits;
    state.version = version;
    state.available = available;
    return state;
}

void CMTBLKDecf::SetState(MTFSTATE *state, int) {
    bits = state->bits;
    version = state->version;
    available = state->available;
}

void CMTBLKDecf::SetCodecVersion(int value) {
    codecVersion = value;
}
}
