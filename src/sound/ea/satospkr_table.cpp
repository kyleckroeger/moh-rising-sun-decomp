// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundGlobals.h"

#if defined(DECOMP_COMPARE)
struct SNDGAINPAIR {
    float sine;
    float cosine;
};

float SNDI_sin(float);
float SNDI_cos(float);

void SNDI_equalpower(SNDGAINPAIR* pair, int end, int start, int position) {
    float a = (float)end * (1.0f / 65535.0f) * 2.0f * 3.14159265f;
    float b = (float)start * (1.0f / 65535.0f) * 2.0f * 3.14159265f;
    float c = (float)position * (1.0f / 65535.0f) * 2.0f * 3.14159265f;
    float angle = (c - b) / (a - b) * 1.57079633f;
    pair->sine = SNDI_sin(angle);
    pair->cosine = SNDI_cos(angle);
}

extern unsigned char* sndaztospkr[6];
extern unsigned char* sndaztospkr_buf;
extern "C" void SNDSYS_entercritical();
extern "C" void SNDSYS_leavecritical();
void* SNDMEMI_allocz(int);

static inline int SpeakerLevel(float gain) {
    float level = gain * 65535.0f;
    int rounded;
    if (!(level < 0.0f))
        rounded = (int)(level + 0.5f);
    else
        rounded = (int)(level - 0.5f);
    return rounded >> 8;
}

void SNDI_precalcaztospkrvol() {
    SNDGAINPAIR gains;
    int i;
    SNDSYS_entercritical();
    sndaztospkr_buf = (unsigned char*)SNDMEMI_allocz(sndgs.channels * 256);
    SNDSYS_leavecritical();
    for (i = 0; i < sndgs.channels; ++i)
        sndaztospkr[i] = sndaztospkr_buf + i * 256;

    for (int index = 0; index < 256; ++index) {
        int angle = index << 8;
        if (sndgs.channels == 1) {
            sndaztospkr[0][index] = 127;
            continue;
        }
        for (i = 0; i < sndgs.channels; ++i)
            sndaztospkr[i][index] = 0;
        // Wrap between the last and first speakers at 65535, as in GR8E69.
        unsigned short* pan = sndgs.pan[sndgs.channels];
        if (angle <= pan[0]) {
            if (sndgs.channels > 4) {
                SNDI_equalpower(&gains, pan[0], pan[1], angle);
                sndaztospkr[0][index] = SpeakerLevel(gains.sine);
                sndaztospkr[1][index] = SpeakerLevel(gains.cosine);
            } else {
                int turn = 65535;
                SNDI_equalpower(&gains, pan[0], pan[sndgs.channels - 1] - turn, angle);
                sndaztospkr[0][index] = SpeakerLevel(gains.sine);
                sndaztospkr[sndgs.channels - 1][index] = SpeakerLevel(gains.cosine);
            }
        } else if (angle >= pan[sndgs.channels - 1]) {
            int turn = 65535;
            SNDI_equalpower(&gains, pan[0], pan[sndgs.channels - 1] - turn, angle - turn);
            sndaztospkr[0][index] = SpeakerLevel(gains.sine);
            sndaztospkr[sndgs.channels - 1][index] = SpeakerLevel(gains.cosine);
        } else {
            for (i = 0; i < sndgs.channels; ++i) {
                if (angle >= pan[i] && angle <= pan[i + 1]) {
                    SNDI_equalpower(&gains, pan[i], pan[i + 1], angle);
                    sndaztospkr[i][index] = SpeakerLevel(gains.sine);
                    sndaztospkr[i + 1][index] = SpeakerLevel(gains.cosine);
                }
            }
        }
    }
}
#endif
