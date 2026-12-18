/* sclcptch.c: iSNDdetunetolinear converts a detune in cents to a linear pitch
   factor (4096 at no detune: whole octaves double or halve it, the remaining
   cents index the sndcents table). The wheel and its optional table supply
   signed samples centered on 64. AI-assisted update, see docs/Sound.md.
   sndcents is named by its symbol. */
#include "SoundGlobals.h"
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
        if (entry->bend) {
            int wheel;
            if (entry->wheelTable)
                wheel = entry->wheelTable[entry->wheel];
            else
                wheel = entry->wheel;
            detune += (wheel - 64) * (short)entry->bend >> 6;
        }
        if (entry->lfoTable)
            detune += (entry->lfoTable[entry->lfo] - 64) * entry->lfoDepth >> 6;
        entry->pitch = iSNDdetunetolinear(detune);
    }
    entry->scaled = entry->pitch * entry->pitchrate >> 12;
}
