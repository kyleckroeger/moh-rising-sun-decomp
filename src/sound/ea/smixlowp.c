// MIX_setlowpass: set a mixer channel's low-pass cutoff (a fraction of the sample rate), creating
// its RC filter stage on first use, or remove the stage for a cutoff of 1.0 or more.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDMixer.h"
#include "SNDGlobals.h"

void* SNDMEMI_allocz(int);
void SNDMEMI_free(void*);
void SFILTER_createLPFRC(LPFRCSTATE*);
void SFILTER_modifyLPFRC(LPFRCSTATE*, int*);

extern "C" void MIX_setlowpass(int channel, float cutoff) {
    SNDMIXVOICE* voice = &sndmix.voices[channel];

    if (!(cutoff >= 1.0f)) {
        int params[3];

        if (!voice->lowpass) {
            voice->lowpass = (LPFRCSTATE*)SNDMEMI_allocz(sizeof(LPFRCSTATE));
            voice->lowpass->restore = 0;
            voice->lowpass->priority = 40;
            voice->lowpass->port = 0;
            SFILTER_createLPFRC(voice->lowpass);
            SFILTER_add(&voice->filters, voice->lowpass);
        }
        params[1] = sndgs.opts.outputRate << 8;
        float frequency = cutoff * sndgs.opts.outputRate;
        int cut = (int)(!(frequency < 0.0f) ? frequency + 0.5f : frequency - 0.5f);
        params[0] = cut << 7;
        params[2] = 256;
        SFILTER_modifyLPFRC(voice->lowpass, params);
    } else if (voice->lowpass) {
        SFILTER_remove(&voice->filters, voice->lowpass);
        SNDMEMI_free(voice->lowpass);
        voice->lowpass = 0;
    }
}
