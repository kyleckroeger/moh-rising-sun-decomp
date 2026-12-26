/* sclcptch.c: iSNDdetunetolinear converts a detune in cents to a linear pitch
   factor (4096 at no detune: whole octaves double or halve it, the remaining
   cents index the sndcents table). The wheel and its optional table supply
   signed samples centered on 64. AI-assisted update, see docs/Sound.md.
   sndcents is named by its symbol. */
#include "SNDGlobals.h"

extern "C" unsigned char sndcents[];

int iSNDdetunetolinear(int detune) {
    int scale = 4096;
    int index;

    while (detune >= 1200) {
        scale <<= 1;
        detune -= 1200;
    }
    while (detune <= -1200) {
        scale >>= 1;
        detune += 1200;
    }
    index = detune * 13981 >> 16;
    if (index < -255)
        index = -255;
    if (index < 0)
        scale = scale * (sndcents[index + 256] + 256) >> 9;
    else
        scale = scale * (sndcents[index] + 256) >> 8;
    return scale;
}

void iSNDcalcpitch(int voice) {
    SNDVOICEVIEW* entry = &sndgs.voices[voice];
    if (!entry->pitch) {
        int detune = entry->detune;
        if (entry->wheelRange) {
            int wheel;
            if (entry->wheelCurve)
                wheel = entry->wheelCurve[entry->pitchWheel];
            else
                wheel = entry->pitchWheel;
            detune += (wheel - 64) * (short)entry->wheelRange >> 6;
        }
        if (entry->pitchLfo)
            detune += (entry->pitchLfo[entry->pitchLfoPhase] - 64) * entry->pitchLfoDepth >> 6;
        entry->pitch = iSNDdetunetolinear(detune);
    }
    entry->outPitch = entry->pitch * entry->pitchMult >> 12;
}
