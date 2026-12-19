// AI-assisted adaptation of kyleckroeger's Frontline smixer.c (CC0).
// GR8E69 evidence and provenance in docs/research/frontline-mixer.md.
#include "SoundGlobals.h"
#include "SoundMixerSlice.h"

struct TIMESTRETCHSTATE;
void* SNDMEMI_allocz(int);
int SFILTER_timestretchinit(TIMESTRETCHSTATE*, unsigned char*, int);
extern "C" void SFILTER_add(void*, void*);

extern "C" void MIX_playinit(int index, int format, int memory, void* data, void* loopdata,
                             unsigned char* stretch, int channels, int length, int loopstart,
                             int loopend, int, int, int field24, int port) {
    SNDMIXVOICE* voice = &sndmix.voices[index];
    MIXUNPACKPARAMS params;
    int unpack;
    int mode;

    mode = 0;
    voice->filters = 0;
    voice->unpack = 0;
    voice->resample = 0;
    voice->lowpass = 0;
    voice->highpass = 0;
    voice->stretch = 0;
    params.convert = 1;
    params.getframe = 0;
    // Callers supply one of six formats, each with three source modes.
    unpack = -1;
    if (format == 7)
        unpack = 0;
    else if (format == 10)
        unpack = 1;
    else if (format == 4)
        unpack = 2;
    else if (format == 22)
        unpack = 3;
    else if (format == 16)
        unpack = 4;
    else if (format == 23)
        unpack = 5;
    if (memory == 1) {
        if (loopend > 0)
            mode = 1;
    } else if (memory == 0) {
        mode = 2;
    }
    if (sndmix.unpackInit[unpack][mode]) {
        voice->unpack = (MIXSTAGEVIEW*)SNDMEMI_allocz(sndmix.unpackSize[unpack][mode]);
        params.data = data;
        params.loopdata = loopdata;
        params.channels = channels;
        params.field24 = field24;
        params.length = length;
        params.loopstart = loopstart;
        params.loopend = loopend;
        params.voice = index;
        params.quality = sndgs.voicequality;
        voice->unpack->release = 0;
        voice->unpack->priority = 240;
        voice->unpack->port = port;
        sndmix.unpackInit[unpack][mode](voice->unpack, &params);
        voice->getframe = params.getframe;
        SFILTER_add(&voice->filters, voice->unpack);
    }
    if (stretch) {
        if (memory)
            index = -1;
        voice->stretch = (MIXSTAGEVIEW*)SNDMEMI_allocz(6184);
        voice->stretch->release = 0;
        voice->stretch->priority = 200;
        voice->stretch->port = port;
        SFILTER_timestretchinit((TIMESTRETCHSTATE*)voice->stretch, stretch, index);
        SFILTER_add(&voice->filters, voice->stretch);
    }
    voice->state = 1;
}
