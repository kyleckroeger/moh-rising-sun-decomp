// AI-assisted adaptation of kyleckroeger's Frontline smixer.c (CC0).
// GR8E69 evidence and provenance in docs/research/frontline-mixer.md.
#include "SoundMixerSlice.h"

void MIXI_interpolateto0(float*, float*);
void MIXI_stop(int);
extern "C" void* memset(void*, int, unsigned long);

extern "C" void MIX_audioslice(void** out, int samples) {
    SNDMIXVOICE* voice;
    int i;
    int count;
    int ramp;
    int remaining;
    int channel;

    for (i = 0; i < 1; i++) {
        if (sndmix.effects[i] && sndmix.wetTotal[i] != 0.0f)
            MIXI_interpolateto0(&sndmix.wetTotal[i], sndfx.samples);
    }
    for (i = 0; i < sndmix.outputs; i++) {
        memset(sndmix.alignedMix[i], 0, samples * sizeof(float));
        if (sndmix.dryTotal[i] != 0.0f)
            MIXI_interpolateto0(&sndmix.dryTotal[i], sndmix.alignedMix[i]);
    }
    for (channel = 0; channel < sndmix.voiceCount; channel++) {
        voice = &sndmix.voices[channel];
        if (voice->state != 2)
            continue;
        if (voice->dirty) {
            ramp = SNDMIXI_volramp(voice);
            voice->dirty = 0;
            remaining = samples - ramp;
        } else {
            ramp = 0;
            remaining = samples;
        }
        if (!remaining)
            continue;
        count = voice->filters->process(voice->filters, remaining, sndmix.alignedWork[0], sndmix.alignedWork[1], 0);
        if (count < 0) {
            MIXI_stop(channel);
            continue;
        }
        if (!count)
            continue;
        voice->last = sndmix.alignedWork[1][count - 1];
        for (i = 0; i < sndmix.outputs; i++) {
            if (voice->targetDry[i])
                sndmix.scalemix(count, voice->targetDry[i], sndmix.alignedWork[1], sndmix.alignedMix[i] + ramp);
        }
        for (i = 0; i < 1; i++) {
            if (sndmix.effects[i] && voice->targetWet[i]) {
                sndmix.scalemix(count, voice->targetWet[i], sndmix.alignedWork[1], sndfx.samples + ramp);
                sndfx.calls = 0;
            }
        }
    }
    if (sndmix.effect)
        sndmix.effect(samples);
    for (i = 0; i < sndmix.outputs; i++) {
        if (sndmix.effectFilters[i]) {
            sndmix.effectFilters[i]->process(sndmix.effectFilters[i], samples, sndmix.alignedMix[i], sndmix.alignedWork[0], 0);
            sndmix.filters[i]->process(sndmix.filters[i], samples, sndmix.alignedWork[0], out[i], 0);
        } else {
            sndmix.filters[i]->process(sndmix.filters[i], samples, sndmix.alignedMix[i], out[i], 0);
        }
    }
}
