// AI-assisted adaptation of kyleckroeger's Frontline smixer.c (CC0).
// GR8E69 evidence and provenance in docs/research/frontline-mixer.md.
#include "SoundMixerSlice.h"

void MIXI_interpolatemix(float, float, float*, float*);

int SNDMIXI_volramp(SNDMIXVOICE* voice) {
    int i;

    if (voice->filters->process(voice->filters, 16, sndmix.alignedWork[0], sndmix.alignedWork[1], 0) <= 0) {
        for (i = 0; i < 1; i++)
            voice->wet[i] = voice->targetWet[i];
        for (i = 0; i < sndmix.outputs; i++)
            voice->dry[i] = voice->targetDry[i];
        return 0;
    }
    voice->last = sndmix.alignedWork[1][15];
    for (i = 0; i < 1; i++) {
        if (sndmix.effects[i]) {
            if (voice->wet[i] != voice->targetWet[i]) {
                MIXI_interpolatemix(voice->wet[i], voice->targetWet[i], sndmix.alignedWork[1], sndfx.samples);
                voice->wet[i] = voice->targetWet[i];
            } else if (0.0f != voice->targetWet[i]) {
                sndmix.scalemix(16, voice->targetWet[i], sndmix.alignedWork[1], sndfx.samples);
            }
        }
    }
    for (i = 0; i < sndmix.outputs; i++) {
        if (voice->dry[i] != voice->targetDry[i]) {
            MIXI_interpolatemix(voice->dry[i], voice->targetDry[i], sndmix.alignedWork[1], sndmix.alignedMix[i]);
            voice->dry[i] = voice->targetDry[i];
        } else if (0.0f != voice->targetDry[i]) {
            sndmix.scalemix(16, voice->targetDry[i], sndmix.alignedWork[1], sndmix.alignedMix[i]);
        }
    }
    return 16;
}
