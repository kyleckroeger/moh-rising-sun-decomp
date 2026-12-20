// MIX_setpitch: set a mixer channel's pitch (at most 4.0 in 16.16), creating
// its resampling stage on first use. sndmix and sndgs layouts are not known;
// their fields are accessed through inferred offsets. RSFSTATE is named by the
// mangled symbols.
#include "SoundMixerView.h"
#include "SoundGlobals.h"
#include "SoundResampler.h"

void* SNDMEMI_allocz(int);
extern "C" void SFILTER_add(void*, void*);

extern "C" void MIX_setpitch(int channel, int pitch) {
    char* entry = (char*)sndmix.channels + channel * 96;
    int highquality = 0;

    if (pitch > 0x40000)
        pitch = 0x40000;
    if (!*(RSFSTATE**)(entry + 80)) {
        *(RSFSTATE**)(entry + 80) = (RSFSTATE*)SNDMEMI_allocz(60);
        if (sndmix.quality >= 50)
            highquality = 1;
        (*(RSFSTATE**)(entry + 80))->restore = 0;
        (*(RSFSTATE**)(entry + 80))->priority = 160;
        (*(RSFSTATE**)(entry + 80))->port = 0;
        SFILTER_rsfinit(*(RSFSTATE**)(entry + 80), sndgs.voicequality, highquality);
        SFILTER_add(entry + 64, *(RSFSTATE**)(entry + 80));
    }
    SFILTER_rsfsetpitch(*(RSFSTATE**)(entry + 80), pitch);
}
