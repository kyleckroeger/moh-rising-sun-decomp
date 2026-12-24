// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundGlobals.h"
#include "SoundGainPair.h"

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
                int last = pan[sndgs.channels - 1];
                int turn;
                turn = 65535, last -= turn;
                SNDI_equalpower(&gains, pan[0], last, angle);
                sndaztospkr[0][index] = SpeakerLevel(gains.sine);
                sndaztospkr[sndgs.channels - 1][index] = SpeakerLevel(gains.cosine);
            }
        } else if (angle >= pan[sndgs.channels - 1]) {
            int last = pan[sndgs.channels - 1];
            int turn;
            turn = 65535, last -= turn;
            angle -= turn;
            SNDI_equalpower(&gains, pan[0], last, angle);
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
